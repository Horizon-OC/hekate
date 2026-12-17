/*
 * Copyright (c) 2026 Souldbminer
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * LVGL on deko3d. LVGL's four draw primitives become instanced quads, which
 * are blended premultiplied into a render target that persists between
 * refreshes. At the end of a refresh the dirty parts are converted to straight
 * alpha and copied to NYX_FB2, where the software renderer would have put them.
 */

#include <string.h>
#include <setjmp.h>

#include <bdk.h>
#include <libs/lvgl/lvgl.h>
#include <libs/lvgl/lv_core/lv_vdb.h>
#include <libs/lvgl/lv_draw/lv_draw_vbasic.h>

#include "gui_gpu.h"
#include "../gfx/gfx.h"

#include <deko3d.h>

static const u8 ui_vsh[] = {
#include "ui_vsh.inc"
};
static const u8 ui_fsh[] = {
#include "ui_fsh.inc"
};
static const u8 ui_resolve_fsh[] = {
#include "ui_resolve_fsh.inc"
};
static const u8 frost_vsh[] = {
#include "frost_vsh.inc"
};
static const u8 frost_fsh[] = {
#include "frost_fsh.inc"
};

#define W 1280
#define H 720

#define MAX_QUADS   0x20000
#define MAX_BATCHES 512
#define MAX_RECTS   64
#define FROST_RECTS 32
#define FROST_QUADS (4 + FROST_RECTS)
#define FROST_FIRST (MAX_QUADS + MAX_RECTS)

#define PIXELS_SZ   0xC00000
#define QUADS_SZ    ((FROST_FIRST + FROST_QUADS) * sizeof(quad_t))
#define CMD_SZ      0x80000

// Offsets into data_mem.
#define DATA_IMAGE_DESC 0x000
#define DATA_SAMPLER    0x100

#define WAIT_NS 2000000000ll

enum { QUAD_FILL, QUAD_COVERAGE, QUAD_PIXELS };
// As in frost_fsh.glsl.
enum { FROST_BLUR_H, FROST_BLUR_V, FROST_COPY, FROST_ROUNDED };
// Image descriptors.
enum { IMG_TARGET, IMG_FRAME, IMG_HALF_A, IMG_HALF_B, IMG_QUARTER_A, IMG_QUARTER_B, IMG_COUNT };

// As in ui_vsh.glsl.
typedef struct _quad_t {
	u32 pos;
	u32 size;
	u32 color;
	u32 type;
	u32 data;
	u32 pad[3];
} quad_t;

typedef struct _batch_t {
	u32 first;
	u32 count;
	u32 replace; // Overwrites what's there instead of blending.
} batch_t;

static struct {
	bool active;
	bool broken;

	DkDevice   dev;
	DkQueue    queue;
	DkCmdBuf   cmd;
	DkMemBlock cmd_mem, code_mem, data_mem, image_mem, pixel_mem, quad_mem, frost_mem;
	DkShader   vsh, fsh, resolve_fsh, frost_vsh, frost_fsh;
	DkImage    images[IMG_COUNT];
	DkImage    resolved;
	u32 fb_va;
	struct { u32 addr, va; } maps[6]; // DRAM outside of the heap.

	quad_t *quads;
	u32    *pixels;
	u32 num_quads, num_words, num_batches, num_rects;
	batch_t   batches[MAX_BATCHES];
	lv_area_t rects[MAX_RECTS];
} ui;

static bool gpu_up;
static const char *stage = "";

static jmp_buf *gui_gpu_fatal_jmp;
static int gui_gpu_fatal_result;

// deko3d calls this on any error.
void dk_bdk_fatal(int result) {
	gui_gpu_fatal_result = result;
	longjmp(*gui_gpu_fatal_jmp, 1);
}

// Has to run while the GPU is still on.
static void _log_failure(void) {
	static char diag[768];
	static const gm20b_channel_t ch; // The UI's queue is channel 0.

	EPRINTFARGS("GPU UI: failed at %s, deko3d result %d", stage, gui_gpu_fatal_result);
	gm20b_get_diag(&ch, diag);
	gm20b_gr_get_diag(diag + strlen(diag));
	gfx_printf("%s", diag);
}

static void _bind(const DkShader *vertex, const DkShader *fragment) {
	DkRasterizerState raster;
	DkColorWriteState color_write;
	DkDepthStencilState depth;
	DkMultisampleState ms;
	dkRasterizerStateDefaults(&raster);
	dkColorWriteStateDefaults(&color_write);
	dkDepthStencilStateDefaults(&depth);
	dkMultisampleStateDefaults(&ms);
	raster.cullMode = DkFace_None;
	depth.depthTestEnable = 0;
	depth.depthWriteEnable = 0;
	dkCmdBufBindRasterizerState(ui.cmd, &raster);
	dkCmdBufBindColorWriteState(ui.cmd, &color_write);
	dkCmdBufBindDepthStencilState(ui.cmd, &depth);
	dkCmdBufBindMultisampleState(ui.cmd, &ms);

	const DkShader *shaders[] = { vertex, fragment };
	dkCmdBufBindShaders(ui.cmd, DkStageFlag_GraphicsMask, shaders, 2);

	DkVtxAttribState attribs[2];
	memset(attribs, 0, sizeof(attribs));
	for (u32 i = 0; i < 2; i++) {
		attribs[i].offset = i * 16;
		attribs[i].size   = DkVtxAttribSize_4x32;
		attribs[i].type   = DkVtxAttribType_Uint;
	}
	DkVtxBufferState buffer = { sizeof(quad_t), 1 };
	dkCmdBufBindVtxAttribState(ui.cmd, attribs, 2);
	dkCmdBufBindVtxBufferState(ui.cmd, &buffer, 1);
	dkCmdBufBindVtxBuffer(ui.cmd, 0, dkMemBlockGetGpuAddr(ui.quad_mem), QUADS_SZ);
}

static void _target_sized(DkImage *image, u32 width, u32 height) {
	DkImageView view;
	dkImageViewDefaults(&view, image);
	const DkImageView *targets[] = { &view };
	dkCmdBufBindRenderTargets(ui.cmd, targets, 1, NULL);

	DkViewport viewport = { 0, 0, width, height, 0, 1 };
	DkScissor scissor = { 0, 0, width, height };
	dkCmdBufSetViewports(ui.cmd, 0, &viewport, 1);
	dkCmdBufSetScissors(ui.cmd, 0, &scissor, 1);
}

static void _target(DkImage *image) {
	_target_sized(image, W, H);
}

static void _set_blend(bool enable) {
	DkColorState color;
	dkColorStateDefaults(&color);
	dkColorStateSetBlendEnable(&color, 0, enable);
	dkCmdBufBindColorState(ui.cmd, &color);
}

static void _submit_and_wait(void) {
	DkFence fence;
	dkQueueSubmitCommands(ui.queue, dkCmdBufFinishList(ui.cmd));
	dkQueueSignalFence(ui.queue, &fence, 1);
	dkQueueFlush(ui.queue);
	if (dkFenceWait(&fence, WAIT_NS) != DkResult_Success || dkQueueIsInErrorState(ui.queue)) {
		dk_bdk_fatal(DkResult_Fail);
	}
}

// Draws what's queued up, then resolves and copies out the given parts.
static void _execute(const lv_area_t *rects, u32 num_rects) {
	__asm__ volatile("dsb sy" ::: "memory");

	dkCmdBufClear(ui.cmd);
	dkCmdBufAddMemory(ui.cmd, ui.cmd_mem, 0, CMD_SZ);
	// The CPU has rewritten the quads and pixels.
	dkCmdBufBarrier(ui.cmd, DkBarrier_Full, DkInvalidateFlags_L2Cache);

	if (ui.num_batches) {
		_target(&ui.images[IMG_TARGET]);
		_bind(&ui.vsh, &ui.fsh);
		dkCmdBufBindStorageBuffer(ui.cmd, DkStage_Fragment, 0, dkMemBlockGetGpuAddr(ui.pixel_mem), PIXELS_SZ);

		DkBlendState blend;
		dkBlendStateDefaults(&blend);
		dkBlendStateSetFactors(&blend, DkBlendFactor_One, DkBlendFactor_InvSrcAlpha,
			DkBlendFactor_One, DkBlendFactor_InvSrcAlpha);
		dkCmdBufBindBlendStates(ui.cmd, 0, &blend, 1);

		for (u32 i = 0; i < ui.num_batches; i++) {
			const batch_t *b = &ui.batches[i];
			if (!i || b->replace != ui.batches[i - 1].replace) {
				_set_blend(!b->replace);
			}
			dkCmdBufDraw(ui.cmd, DkPrimitive_Triangles, 6, b->count, 0, b->first);
		}
	}

	if (num_rects) {
		for (u32 i = 0; i < num_rects; i++) {
			quad_t *q = &ui.quads[MAX_QUADS + i];
			q->pos  = rects[i].x1 | (rects[i].y1 << 16);
			q->size = (rects[i].x2 - rects[i].x1 + 1) | ((rects[i].y2 - rects[i].y1 + 1) << 16);
		}
		__asm__ volatile("dsb sy" ::: "memory");

		dkCmdBufBarrier(ui.cmd, DkBarrier_Fragments, DkInvalidateFlags_Image);
		_target(&ui.resolved);
		_bind(&ui.vsh, &ui.resolve_fsh);
		_set_blend(false);
		DkGpuAddr data = dkMemBlockGetGpuAddr(ui.data_mem);
		dkCmdBufBindImageDescriptorSet(ui.cmd, data + DATA_IMAGE_DESC, 1);
		dkCmdBufBindSamplerDescriptorSet(ui.cmd, data + DATA_SAMPLER, 1);
		dkCmdBufBindTexture(ui.cmd, DkStage_Fragment, 0, dkMakeTextureHandle(0, 0));
		dkCmdBufDraw(ui.cmd, DkPrimitive_Triangles, 6, num_rects, 0, MAX_QUADS);
		dkCmdBufBarrier(ui.cmd, DkBarrier_Full, DkInvalidateFlags_Image);

		DkImageView view;
		dkImageViewDefaults(&view, &ui.resolved);
		for (u32 i = 0; i < num_rects; i++) {
			const lv_area_t *r = &rects[i];
			DkImageRect rect = { r->x1, r->y1, 0, r->x2 - r->x1 + 1, r->y2 - r->y1 + 1, 1 };
			DkCopyBuf dst = { ui.fb_va + (r->y1 * W + r->x1) * 4, W * 4, 0 };
			dkCmdBufCopyImageToBuffer(ui.cmd, &view, &rect, &dst, 0);
		}
	}

	_submit_and_wait();

	ui.num_quads = ui.num_words = ui.num_batches = 0;
}

static bool _flush_queued(void) {
	jmp_buf jmp;
	gui_gpu_fatal_jmp = &jmp;
	if (setjmp(jmp)) {
		_log_failure();
		ui.broken = true;
		return false;
	}

	stage = "draw (buffers full)";
	_execute(NULL, 0);
	return true;
}

// Space for a quad and 'words' words of pixels behind it.
static quad_t *_quad(u32 words, bool replace) {
	if (ui.broken || words > PIXELS_SZ / 4) {
		return NULL;
	}

	batch_t *b = ui.num_batches ? &ui.batches[ui.num_batches - 1] : NULL;
	bool new_batch = !b || b->replace != replace;
	if (ui.num_quads == MAX_QUADS || ui.num_words + words > PIXELS_SZ / 4 ||
		(new_batch && ui.num_batches == MAX_BATCHES)) {
		if (!_flush_queued()) {
			return NULL;
		}
		new_batch = true;
	}

	if (new_batch) {
		b = &ui.batches[ui.num_batches++];
		b->first   = ui.num_quads;
		b->count   = 0;
		b->replace = replace;
	}
	b->count++;

	quad_t *q = &ui.quads[ui.num_quads++];
	q->data = ui.num_words;
	ui.num_words += words;

	return q;
}

static bool _clip(lv_area_t *out, const lv_area_t *coords, const lv_area_t *mask) {
	static const lv_area_t screen = { 0, 0, W - 1, H - 1 };

	return lv_area_intersect(out, coords, mask) && lv_area_intersect(out, out, &screen);
}

static void _set_area(quad_t *q, const lv_area_t *a) {
	q->pos  = a->x1 | (a->y1 << 16);
	q->size = (a->x2 - a->x1 + 1) | ((a->y2 - a->y1 + 1) << 16);
}

static void _fill(const lv_area_t *coords, const lv_area_t *mask, lv_color_t color, lv_opa_t opa) {
	lv_area_t a;
	if (!_clip(&a, coords, mask)) {
		return;
	}

	quad_t *q = _quad(0, false);
	if (!q) {
		return;
	}

	_set_area(q, &a);
	q->color = (color.full & 0xFFFFFF) | (opa << 24);
	q->type  = QUAD_FILL;
}

static void _px(lv_coord_t x, lv_coord_t y, const lv_area_t *mask, lv_color_t color, lv_opa_t opa) {
	const lv_area_t a = { x, y, x, y };
	_fill(&a, mask, color, opa);
}

static void _letter(const lv_point_t *pos, const lv_area_t *mask, const lv_font_t *font, uint32_t letter,
	lv_color_t color, lv_opa_t opa) {
	u32 letter_w = lv_font_get_real_width(font, letter);
	u32 letter_h = lv_font_get_height(font);
	u32 bpp = lv_font_get_bpp(font, letter);
	if (bpp != 1 && bpp != 2 && bpp != 4 && bpp != 8) {
		return;
	}

	lv_coord_t pos_x = pos->x;
	if (lv_font_is_monospace(font, letter)) {
		pos_x += (lv_font_get_width(font, letter) - letter_w) / 2;
	}

	const u8 *bitmap = lv_font_get_bitmap(font, letter);
	if (!bitmap || !letter_w || !letter_h) {
		return;
	}

	lv_area_t a;
	const lv_area_t coords = { pos_x, pos->y, pos_x + letter_w - 1, pos->y + letter_h - 1 };
	if (!_clip(&a, &coords, mask)) {
		return;
	}

	u32 w = a.x2 - a.x1 + 1, h = a.y2 - a.y1 + 1;
	u32 words = (w * h + 3) / 4;
	quad_t *q = _quad(words, false);
	if (!q) {
		return;
	}

	_set_area(q, &a);
	q->color = color.full;
	q->type  = QUAD_COVERAGE;

	// Unpacked to a byte per pixel, with the opacity applied.
	u32 stride = (letter_w * bpp + 7) / 8;
	u32 max = (1 << bpp) - 1, scale = 255 / max;
	u32 *out = ui.pixels + q->data;
	u32 word = 0, n = 0;
	for (u32 row = 0; row < h; row++) {
		const u8 *src = bitmap + (a.y1 - pos->y + row) * stride;
		u32 bit = (a.x1 - pos_x) * bpp;
		for (u32 col = 0; col < w; col++, bit += bpp) {
			u32 v = ((src[bit >> 3] >> (8 - bpp - (bit & 7))) & max) * scale;
			if (opa != LV_OPA_COVER) {
				v = (v * opa) >> 8;
			}
			if (v <= LV_OPA_MIN) {
				v = 0;
			}

			word |= v << ((n & 3) * 8);
			if ((++n & 3) == 0) {
				*out++ = word;
				word = 0;
			}
		}
	}
	if (n & 3) {
		*out = word;
	}
}

static void _map(const lv_area_t *coords, const lv_area_t *mask, const uint8_t *map, lv_opa_t opa,
	u32 chroma_key, u32 alpha_byte, lv_color_t recolor, lv_opa_t recolor_opa, u32 punch) {
	lv_area_t a;
	if (!_clip(&a, coords, mask)) {
		return;
	}

	if (punch) {
		quad_t *q = _quad(0, true);
		if (!q) {
			return;
		}

		_set_area(q, &a);
		q->color = 0;
		q->type  = QUAD_FILL;
		return;
	}

	u32 w = a.x2 - a.x1 + 1, h = a.y2 - a.y1 + 1;
	quad_t *q = _quad(w * h, false);
	if (!q) {
		return;
	}

	_set_area(q, &a);
	q->color = 0;
	q->type  = QUAD_PIXELS;

	u32 map_w = lv_area_get_width(coords);
	const u32 *src = (const u32 *)map + (a.y1 - coords->y1) * map_w + (a.x1 - coords->x1);
	u32 *out = ui.pixels + q->data;

	if (!chroma_key && !alpha_byte && recolor_opa == LV_OPA_TRANSP) {
		u32 alpha = (u32)opa << 24;
		for (u32 row = 0; row < h; row++, src += map_w) {
			for (u32 col = 0; col < w; col++) {
				*out++ = (src[col] & 0xFFFFFF) | alpha;
			}
		}
		return;
	}

	const lv_color_t key = LV_COLOR_TRANSP;
	for (u32 row = 0; row < h; row++, src += map_w) {
		for (u32 col = 0; col < w; col++) {
			lv_color_t px;
			px.full = src[col];

			u32 alpha = opa;
			if (alpha_byte) {
				u32 px_opa = px.full >> 24;
				if (px_opa != LV_OPA_COVER) {
					alpha = (px_opa * opa) >> 8;
				}
				if (alpha <= LV_OPA_MIN) {
					alpha = 0;
				}
			} else {
				px.full |= 0xFF000000;
			}

			if (chroma_key && px.full == key.full) {
				alpha = 0;
			} else if (recolor_opa != LV_OPA_TRANSP) {
				px = lv_color_mix(recolor, px, recolor_opa);
			}

			*out++ = (px.full & 0xFFFFFF) | (alpha << 24);
		}
	}
}

static void _store(lv_coord_t x, lv_coord_t y, lv_coord_t w, const lv_color_t *src) {
	if (w <= 0 || x < 0 || y < 0 || x + w > W || y >= H) {
		return;
	}

	quad_t *q = _quad(src ? w : 0, true);
	if (!q) {
		return;
	}

	const lv_area_t a = { x, y, x + w - 1, y };
	_set_area(q, &a);
	q->color = 0;
	q->type  = src ? QUAD_PIXELS : QUAD_FILL;
	if (src) {
		memcpy(ui.pixels + q->data, src, w * 4);
	}
}

static void _read(const lv_area_t *area) {
	if (ui.broken) {
		return;
	}

	jmp_buf jmp;
	gui_gpu_fatal_jmp = &jmp;
	if (setjmp(jmp)) {
		_log_failure();
		ui.broken = true;
		return;
	}

	stage = "frost readback";
	gui_wallpaper_sync();
	_execute(area, 1);

	lv_vdb_t *vdb = lv_vdb_get();
	u32 vw = lv_area_get_width(&vdb->area);
	u32 w = lv_area_get_width(area);
	for (lv_coord_t y = area->y1; y <= area->y2; y++) {
		memcpy(vdb->buf + (y - vdb->area.y1) * vw + (area->x1 - vdb->area.x1),
			(u32 *)NYX_FB2_ADDRESS + y * W + area->x1, w * 4);
	}
}

// GPU address of uncached DRAM outside of the heap. Mappings are kept.
static u32 _map_dram(u32 addr) {
	for (u32 i = 0; i < ARRAY_SIZE(ui.maps); i++) {
		if (ui.maps[i].va && ui.maps[i].addr == addr) {
			return ui.maps[i].va;
		}
		if (ui.maps[i].va) {
			continue;
		}

		u32 va = gm20b_va_alloc(NYX_FB_SZ, 0x1000);
		if (!va) {
			return 0;
		}
		if (gm20b_va_map_phys(va, (void *)addr, NYX_FB_SZ, 0)) {
			gm20b_va_free(va);
			return 0;
		}

		ui.maps[i].addr = addr;
		ui.maps[i].va   = va;
		return va;
	}

	return 0;
}

// Draws area of a w x h image.
static void _frost_draw(u32 *next, DkImage *dst, u32 w, u32 h, const lv_area_t *area,
	u32 src, u32 mode, u32 param) {
	quad_t *q = &ui.quads[*next];
	q->pos    = area->x1 | (area->y1 << 16);
	q->size   = (area->x2 - area->x1 + 1) | ((area->y2 - area->y1 + 1) << 16);
	q->color  = param;
	q->type   = mode;
	q->pad[0] = w | (h << 16);

	_target_sized(dst, w, h);
	dkCmdBufBindTexture(ui.cmd, DkStage_Fragment, 0, dkMakeTextureHandle(src, 1));
	dkCmdBufDraw(ui.cmd, DkPrimitive_Triangles, 6, 1, 0, (*next)++);
	dkCmdBufBarrier(ui.cmd, DkBarrier_Full, DkInvalidateFlags_Image);
}

// Halves 'area' of src into dst.
static void _frost_downscale(u32 src, u32 dst, const lv_area_t *area) {
	DkImageView from, to;
	dkImageViewDefaults(&from, &ui.images[src]);
	dkImageViewDefaults(&to, &ui.images[dst]);
	u32 w = area->x2 - area->x1 + 1, h = area->y2 - area->y1 + 1;
	DkImageRect from_rect = { area->x1, area->y1, 0, w, h, 1 };
	DkImageRect to_rect   = { area->x1 / 2, area->y1 / 2, 0, w / 2, h / 2, 1 };
	dkCmdBufBlitImage(ui.cmd, &from, &from_rect, &to, &to_rect, DkBlitFlag_FilterLinear, 0);
	dkCmdBufBarrier(ui.cmd, DkBarrier_Full, DkInvalidateFlags_Image);
}

u32 gui_gpu_ui_frost(u32 frame, u32 out, const lv_area_t *areas, const lv_area_t *coords,
	const u16 *radii, u32 count, u32 strength) {
	if (!ui.active || ui.broken || !strength || strength > 10 || !count || count > FROST_RECTS ||
		(frame & 0xFFF)) {
		return 0;
	}

	u32 src_va = _map_dram(frame);
	u32 out_va = _map_dram(out);
	if (!src_va || !out_va) {
		return 0;
	}

	jmp_buf jmp;
	gui_gpu_fatal_jmp = &jmp;
	if (setjmp(jmp)) {
		_log_failure();
		ui.broken = true;
		return 0;
	}
	stage = "frost";

	// VIC may still be reading the previous one.
	gui_wallpaper_sync();
	__asm__ volatile("dsb sy" ::: "memory");

	dkCmdBufClear(ui.cmd);
	dkCmdBufAddMemory(ui.cmd, ui.cmd_mem, 0, CMD_SZ);
	dkCmdBufBarrier(ui.cmd, DkBarrier_Full, DkInvalidateFlags_L2Cache);

	// Sigma in full resolution pixels, * 10. Close to what VIC does.
	static const u8 sigma[11] = { 0, 41, 57, 81, 100, 115, 128, 141, 162, 172, 182 };

	// Only what the blur under the areas reads, aligned for the downscales.
	lv_area_t box = areas[0];
	for (u32 i = 1; i < count; i++) {
		box.x1 = MIN(box.x1, areas[i].x1);
		box.y1 = MIN(box.y1, areas[i].y1);
		box.x2 = MAX(box.x2, areas[i].x2);
		box.y2 = MAX(box.y2, areas[i].y2);
	}
	s32 margin = sigma[strength] / 4 + 8;
	box.x1 = MAX(box.x1 - margin, 0) & ~3;
	box.y1 = MAX(box.y1 - margin, 0) & ~3;
	box.x2 = MIN((box.x2 + margin) | 3, W - 1);
	box.y2 = MIN((box.y2 + margin) | 3, H - 1);

	dkCmdBufCopyBuffer(ui.cmd, src_va, out_va, NYX_FB_SZ);

	DkImageView view;
	dkImageViewDefaults(&view, &ui.images[IMG_FRAME]);
	DkImageRect rect = { box.x1, box.y1, 0, box.x2 - box.x1 + 1, box.y2 - box.y1 + 1, 1 };
	DkCopyBuf from = { src_va + (box.y1 * W + box.x1) * 4, W * 4, 0 };
	dkCmdBufCopyBufferToImage(ui.cmd, &from, &view, &rect, 0);
	dkCmdBufBarrier(ui.cmd, DkBarrier_Full, DkInvalidateFlags_Image);

	u32 scale = 2, a = IMG_HALF_A, b = IMG_HALF_B;
	lv_area_t small = { box.x1 / 2, box.y1 / 2, box.x2 / 2, box.y2 / 2 };
	_frost_downscale(IMG_FRAME, IMG_HALF_A, &box);
	if (strength > 2) {
		scale = 4;
		a = IMG_QUARTER_A;
		b = IMG_QUARTER_B;
		_frost_downscale(IMG_HALF_A, IMG_QUARTER_A, &small);
		small = (lv_area_t){ box.x1 / 4, box.y1 / 4, box.x2 / 4, box.y2 / 4 };
	}
	u32 w = W / scale, h = H / scale;
	u32 param = sigma[strength] * 256 / (10 * scale);

	DkGpuAddr data = dkMemBlockGetGpuAddr(ui.data_mem);
	_bind(&ui.frost_vsh, &ui.frost_fsh);
	dkCmdBufBindImageDescriptorSet(ui.cmd, data + DATA_IMAGE_DESC, IMG_COUNT);
	dkCmdBufBindSamplerDescriptorSet(ui.cmd, data + DATA_SAMPLER, 2);
	_set_blend(false);

	u32 next = FROST_FIRST;
	_frost_draw(&next, &ui.images[b], w, h, &small, a, FROST_BLUR_H, param);
	_frost_draw(&next, &ui.images[a], w, h, &small, b, FROST_BLUR_V, param);

	DkBlendState blend;
	dkBlendStateDefaults(&blend);
	dkBlendStateSetFactors(&blend, DkBlendFactor_SrcAlpha, DkBlendFactor_InvSrcAlpha,
		DkBlendFactor_One, DkBlendFactor_InvSrcAlpha);
	dkCmdBufBindBlendStates(ui.cmd, 0, &blend, 1);
	_set_blend(true);

	for (u32 i = 0; i < count; i++) {
		quad_t *q = &ui.quads[next + i];
		q->pos    = areas[i].x1 | (areas[i].y1 << 16);
		q->size   = (areas[i].x2 - areas[i].x1 + 1) | ((areas[i].y2 - areas[i].y1 + 1) << 16);
		q->color  = radii[i];
		q->type   = FROST_ROUNDED;
		q->pad[0] = W | (H << 16);
		q->pad[1] = (coords[i].x1 & 0xFFFF) | ((u32)coords[i].y1 << 16);
		q->pad[2] = (coords[i].x2 - coords[i].x1 + 1) | ((coords[i].y2 - coords[i].y1 + 1) << 16);
	}
	__asm__ volatile("dsb sy" ::: "memory");

	// Over the uploaded frame.
	_target(&ui.images[IMG_FRAME]);
	dkCmdBufBindTexture(ui.cmd, DkStage_Fragment, 0, dkMakeTextureHandle(a, 1));
	dkCmdBufDraw(ui.cmd, DkPrimitive_Triangles, 6, count, 0, next);
	dkCmdBufBarrier(ui.cmd, DkBarrier_Full, DkInvalidateFlags_Image);

	for (u32 i = 0; i < count; i++) {
		const lv_area_t *r = &areas[i];
		DkImageRect part = { r->x1, r->y1, 0, r->x2 - r->x1 + 1, r->y2 - r->y1 + 1, 1 };
		DkCopyBuf to = { out_va + (r->y1 * W + r->x1) * 4, W * 4, 0 };
		dkCmdBufCopyImageToBuffer(ui.cmd, &view, &part, &to, 0);
	}

	_submit_and_wait();

	return 1;
}

static const lv_draw_hw_t hooks = {
	.px     = _px,
	.fill   = _fill,
	.letter = _letter,
	.map    = _map,
	.store  = _store,
	.read   = _read,
};

static DkMemBlock _memblock(u32 size, u32 flags) {
	DkMemBlockMaker maker;
	dkMemBlockMakerDefaults(&maker, ui.dev, ALIGN(size, DK_MEMBLOCK_ALIGNMENT));
	maker.flags = flags;
	return dkMemBlockCreate(&maker);
}

static void _load_shader(DkShader *shader, u32 offset, const u8 *dksh, u32 size) {
	memcpy((u8 *)dkMemBlockGetCpuAddr(ui.code_mem) + offset, dksh, size);

	DkShaderMaker maker;
	dkShaderMakerDefaults(&maker, ui.code_mem, offset);
	dkShaderInitialize(shader, &maker);
}

static void _create(void) {
	const u32 data_flags = DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached;

	stage = "device";
	DkDeviceMaker dev_maker;
	dkDeviceMakerDefaults(&dev_maker);
	dev_maker.flags = DkDeviceFlags_DepthMinusOneToOne | DkDeviceFlags_OriginUpperLeft;
	ui.dev = dkDeviceCreate(&dev_maker);

	stage = "queue";
	DkQueueMaker queue_maker;
	dkQueueMakerDefaults(&queue_maker, ui.dev);
	queue_maker.flags = DkQueueFlags_Graphics | DkQueueFlags_DisableZcull;
	ui.queue = dkQueueCreate(&queue_maker);
	stage = "queue init commands";
	dkQueueWaitIdle(ui.queue);

	stage = "memory";
	ui.cmd_mem = _memblock(CMD_SZ, data_flags);
	DkCmdBufMaker cmd_maker;
	dkCmdBufMakerDefaults(&cmd_maker, ui.dev);
	ui.cmd = dkCmdBufCreate(&cmd_maker);

	ui.data_mem  = _memblock(0x1000, data_flags);
	ui.quad_mem  = _memblock(QUADS_SZ, data_flags);
	ui.pixel_mem = _memblock(PIXELS_SZ, data_flags);
	ui.quads  = dkMemBlockGetCpuAddr(ui.quad_mem);
	ui.pixels = dkMemBlockGetCpuAddr(ui.pixel_mem);

	stage = "shaders";
	u32 fsh_offset = ALIGN(sizeof(ui_vsh), 0x100);
	u32 resolve_offset = ALIGN(fsh_offset + sizeof(ui_fsh), 0x100);
	u32 frost_vsh_offset = ALIGN(resolve_offset + sizeof(ui_resolve_fsh), 0x100);
	u32 frost_fsh_offset = ALIGN(frost_vsh_offset + sizeof(frost_vsh), 0x100);
	ui.code_mem = _memblock(frost_fsh_offset + sizeof(frost_fsh) + DK_SHADER_CODE_UNUSABLE_SIZE,
		data_flags | DkMemBlockFlags_Code);
	_load_shader(&ui.vsh, 0, ui_vsh, sizeof(ui_vsh));
	_load_shader(&ui.fsh, fsh_offset, ui_fsh, sizeof(ui_fsh));
	_load_shader(&ui.resolve_fsh, resolve_offset, ui_resolve_fsh, sizeof(ui_resolve_fsh));
	_load_shader(&ui.frost_vsh, frost_vsh_offset, frost_vsh, sizeof(frost_vsh));
	_load_shader(&ui.frost_fsh, frost_fsh_offset, frost_fsh, sizeof(frost_fsh));

	stage = "images";
	DkImageLayout layout;
	DkImageLayoutMaker layout_maker;
	dkImageLayoutMakerDefaults(&layout_maker, ui.dev);
	layout_maker.flags = DkImageFlags_UsageRender | DkImageFlags_Usage2DEngine;
	layout_maker.format = DkImageFormat_BGRA8_Unorm;
	layout_maker.dimensions[0] = W;
	layout_maker.dimensions[1] = H;
	dkImageLayoutInitialize(&layout, &layout_maker);

	u32 second = ALIGN((u32)dkImageLayoutGetSize(&layout), 0x10000);
	ui.image_mem = _memblock(second + dkImageLayoutGetSize(&layout),
		DkMemBlockFlags_GpuCached | DkMemBlockFlags_Image);
	dkImageInitialize(&ui.images[IMG_TARGET], &layout, ui.image_mem, 0);
	dkImageInitialize(&ui.resolved, &layout, ui.image_mem, second);

	// The frame and what it's blurred in, for frosted glass.
	static const u8 divide[IMG_COUNT] = { 0, 1, 2, 2, 4, 4 };
	DkImageLayout layouts[IMG_COUNT];
	u32 offsets[IMG_COUNT], frost_size = 0;
	for (u32 i = IMG_FRAME; i < IMG_COUNT; i++) {
		layout_maker.dimensions[0] = W / divide[i];
		layout_maker.dimensions[1] = H / divide[i];
		dkImageLayoutInitialize(&layouts[i], &layout_maker);
		offsets[i] = frost_size;
		frost_size = ALIGN(frost_size + (u32)dkImageLayoutGetSize(&layouts[i]), 0x10000);
	}
	ui.frost_mem = _memblock(frost_size, DkMemBlockFlags_GpuCached | DkMemBlockFlags_Image);
	for (u32 i = IMG_FRAME; i < IMG_COUNT; i++) {
		dkImageInitialize(&ui.images[i], &layouts[i], ui.frost_mem, offsets[i]);
	}

	u8 *data = dkMemBlockGetCpuAddr(ui.data_mem);
	DkImageView view;
	for (u32 i = 0; i < IMG_COUNT; i++) {
		dkImageViewDefaults(&view, &ui.images[i]);
		DkImageDescriptor image_desc;
		dkImageDescriptorInitialize(&image_desc, &view, 0, 0);
		memcpy(data + DATA_IMAGE_DESC + i * sizeof(image_desc), &image_desc, sizeof(image_desc));
	}

	// Nearest, then linear.
	for (u32 i = 0; i < 2; i++) {
		DkSampler sampler;
		dkSamplerDefaults(&sampler);
		if (i) {
			sampler.minFilter = DkFilter_Linear;
			sampler.magFilter = DkFilter_Linear;
			sampler.wrapMode[0] = DkWrapMode_ClampToEdge;
			sampler.wrapMode[1] = DkWrapMode_ClampToEdge;
		}
		DkSamplerDescriptor sampler_desc;
		dkSamplerDescriptorInitialize(&sampler_desc, &sampler);
		memcpy(data + DATA_SAMPLER + i * sizeof(sampler_desc), &sampler_desc, sizeof(sampler_desc));
	}

	stage = "framebuffer mapping";
	// The display buffer is outside of the GPU heap, so it's mapped by hand.
	ui.fb_va = gm20b_va_alloc(NYX_FB_SZ, 0x1000);
	if (!ui.fb_va || gm20b_va_map_phys(ui.fb_va, (void *)NYX_FB2_ADDRESS, NYX_FB_SZ, 0)) {
		dk_bdk_fatal(DkResult_OutOfMemory);
	}

	stage = "first clear";
	dkCmdBufClear(ui.cmd);
	dkCmdBufAddMemory(ui.cmd, ui.cmd_mem, 0, CMD_SZ);
	_target(&ui.images[IMG_TARGET]);
	dkCmdBufClearColorFloat(ui.cmd, 0, 0xF, 0, 0, 0, 0);
	_submit_and_wait();
}

static bool _gpu_start(void) {
	if (gpu_up) {
		return true;
	}

	gm20b_gr_info_t info;
	int res = gm20b_init();
	if (res) {
		EPRINTFARGS("GPU UI: gm20b_init: %s (%d)", gm20b_strerror(res), res);
		gm20b_deinit();
		return false;
	}

	res = gm20b_gr_init(&info);
	if (res) {
		static char diag[384];
		EPRINTFARGS("GPU UI: gm20b_gr_init: %s (%d)", gm20b_strerror(res), res);
		gm20b_gr_get_diag(diag);
		gfx_printf("%s", diag);
		gm20b_deinit();
		return false;
	}

	gpu_up = true;
	return true;
}

static void _gpu_stop(void) {
	lv_draw_hw = NULL;
	ui.active = false;
	gm20b_deinit();
	gpu_up = false;
}

static void _ui_start(void) {
	if (ui.active || !_gpu_start()) {
		return;
	}

	memset(&ui, 0, sizeof(ui));
	gui_gpu_fatal_result = 0;

	jmp_buf jmp;
	gui_gpu_fatal_jmp = &jmp;
	if (setjmp(jmp)) {
		_log_failure();
		_gpu_stop();
		return;
	}

	_create();

	ui.active  = true;
	lv_draw_hw = &hooks;
	if (lv_scr_act()) {
		lv_obj_invalidate(lv_scr_act());
	}
}

static void _ui_stop(void) {
	if (!ui.active) {
		return;
	}

	lv_draw_hw = NULL;
	ui.active = false;

	jmp_buf jmp;
	gui_gpu_fatal_jmp = &jmp;
	if (setjmp(jmp)) {
		_log_failure();
		_gpu_stop();
		return;
	}

	stage = "teardown";
	dkQueueDestroy(ui.queue);
	dkCmdBufDestroy(ui.cmd);
	gm20b_va_free(ui.fb_va);
	for (u32 i = 0; i < ARRAY_SIZE(ui.maps); i++) {
		if (ui.maps[i].va) {
			gm20b_va_free(ui.maps[i].va);
		}
	}
	dkMemBlockDestroy(ui.frost_mem);
	dkMemBlockDestroy(ui.cmd_mem);
	dkMemBlockDestroy(ui.code_mem);
	dkMemBlockDestroy(ui.data_mem);
	dkMemBlockDestroy(ui.image_mem);
	dkMemBlockDestroy(ui.pixel_mem);
	dkMemBlockDestroy(ui.quad_mem);
	dkDeviceDestroy(ui.dev);
}

void gui_gpu_ui_start(void) {
	_ui_start();
}

u32 gui_gpu_ui_active(void) {
	return ui.active;
}

void gui_gpu_ui_dirty(s32 x1, s32 y1, s32 x2, s32 y2) {
	const lv_area_t a = { x1, y1, x2, y2 };

	if (ui.num_rects < MAX_RECTS) {
		ui.rects[ui.num_rects++] = a;
		return;
	}

	lv_area_t *last = &ui.rects[MAX_RECTS - 1];
	last->x1 = MIN(last->x1, a.x1);
	last->y1 = MIN(last->y1, a.y1);
	last->x2 = MAX(last->x2, a.x2);
	last->y2 = MAX(last->y2, a.y2);
}

static void _redraw(void *unused) {
	lv_obj_invalidate(lv_scr_act());
}

u32 gui_gpu_ui_present(void) {
	if (!ui.broken) {
		jmp_buf jmp;
		gui_gpu_fatal_jmp = &jmp;
		if (!setjmp(jmp)) {
			stage = "frame";
			_execute(ui.rects, ui.num_rects);
			ui.num_rects = 0;
			return true;
		}
		_log_failure();
	}

	// Carry on with the software renderer.
	_gpu_stop();
	lv_task_once(lv_task_create(_redraw, 0, LV_TASK_PRIO_HIGH, NULL));
	return false;
}

void gui_gpu_ui_shutdown(void) {
	lv_draw_hw = NULL;
	ui.active = false;
	if (gpu_up) {
		_gpu_stop();
	}
}
