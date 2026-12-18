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

#pragma GCC optimize("O3")

#include <string.h>
#include <arm_neon.h>

#include <bdk.h>
#include <libs/lvgl/lvgl.h>
#include <libs/lvgl/lv_core/lv_vdb.h>
#include <libs/lvgl/lv_draw/lv_draw_vbasic.h>

#include "gui_frost.h"
#include "gui_gpu.h"
#include "gui_wallpaper.h"

/*
 * Frosted glass. VIC draws the blurred wallpaper itself, under the UI: the CPU
 * only leaves the frosted parts see-through, with their tint.
 *
 * Popups also blur the UI under them. That runs on the CPU, on a copy shrunk by
 * FS_SCALE, and only when a popup is redrawn.
 */
#define FS_SCALE 2
#define FS_W     (1280 / FS_SCALE)
#define FS_H     (720 / FS_SCALE)
#define FS_PAD   8

static u32 *fs_tmp;

// Several popups can be open at once, each keeps a blur of what is under it.
#define CT_SLOTS 3

typedef struct
{
	u32 px[FS_W * FS_H + FS_PAD]; // Premultiplied color, alpha in the top byte.
	lv_area_t key;                // The popup's coordinates.
	lv_area_t area;               // The part of it on screen.
	u32 w, h;
	bool valid;
} ct_slot_t;

static ct_slot_t *ct;
static u32 ct_next;

static lv_area_t ct_redo;
static bool ct_redo_due;

static void _redo(void *unused)
{
	ct_redo_due = false;
	lv_inv_area(&ct_redo);
}

// Scratch rows.
static u32 sp_c[FS_W + FS_PAD];
static u32 up_c[FS_W * FS_SCALE + 2 * FS_SCALE + FS_PAD];
static u32 line[FS_W + 8 * FS_PAD];

static u32 fs_strength;

// VIC draws the frost. Off without a wallpaper layer.
static bool fs_active;

// VIC state: 0 not tried yet, 1 works, -1 failed.
static s32 fs_vic;

// Two tables, one with a gain just below 1 and one just above.
#define FS_TABLE_LO VIC_FILTER_ADDR
#define FS_TABLE_HI (VIC_FILTER_ADDR + 0x4000)

// The sum of the ten taps that VIC treats as 1.0.
static u32 fs_unity;

static u32 _isqrt(u32 v)
{
	u32 r = 0;
	while ((r + 1) * (r + 1) <= v)
		r++;

	return r;
}

static u32 _passes(void)
{
	return 1 + (MAX(fs_strength, 1) - 1) * 3;
}

static inline uint8x8_t _14641_half(uint8x8_t a, uint8x8_t b, uint8x8_t c, uint8x8_t d, uint8x8_t e)
{
	uint16x8_t s = vaddl_u8(a, e);
	s = vmlaq_n_u16(s, vaddl_u8(b, d), 4);
	s = vmlal_u8(s, c, vdup_n_u8(6));

	return vrshrn_n_u16(s, 4);
}

// (a + 4b + 6c + 4d + e) / 16, the same as two 1-2-1 passes in one.
static inline uint8x16_t _14641(uint8x16_t a, uint8x16_t b, uint8x16_t c, uint8x16_t d, uint8x16_t e)
{
	return vcombine_u8(
		_14641_half(vget_low_u8(a), vget_low_u8(b), vget_low_u8(c), vget_low_u8(d), vget_low_u8(e)),
		_14641_half(vget_high_u8(a), vget_high_u8(b), vget_high_u8(c), vget_high_u8(d), vget_high_u8(e)));
}

// One five tap pass with its taps 'd' pixels apart, horizontal then vertical.
// Vectors may run past a row; the next row overwrites that and the buffers
// are padded at the end.
static void _pass(u32 *a, u32 *b, u32 w, u32 h, u32 d)
{
	u32 bytes = w * 4, pad = 2 * d, step = 4 * d;

	for (u32 j = 0; j < h; j++)
	{
		// Padding on each side, copies of the edge.
		u32 *row = a + j * w;
		for (u32 k = 0; k < pad; k++)
			line[k] = row[0];
		memcpy(line + pad, row, bytes);
		for (u32 k = w + pad; k < w + 2 * pad + 4; k++)
			line[k] = row[w - 1];

		const u8 *l = (const u8 *)line;
		u8 *out = (u8 *)(b + j * w);
		for (u32 i = 0; i < bytes; i += 16)
			vst1q_u8(out + i, _14641(vld1q_u8(l + i), vld1q_u8(l + i + step), vld1q_u8(l + i + 2 * step),
				vld1q_u8(l + i + 3 * step), vld1q_u8(l + i + 4 * step)));
	}

	for (s32 j = 0; j < (s32)h; j++)
	{
		s32 last = h - 1, far = 2 * d;
		const u8 *p2 = (const u8 *)(b + MAX(j - far, 0) * w);
		const u8 *p1 = (const u8 *)(b + MAX(j - (s32)d, 0) * w);
		const u8 *c  = (const u8 *)(b + j * w);
		const u8 *n1 = (const u8 *)(b + MIN(j + (s32)d, last) * w);
		const u8 *n2 = (const u8 *)(b + MIN(j + far, last) * w);
		u8 *out = (u8 *)(a + j * w);

		for (u32 i = 0; i < bytes; i += 16)
			vst1q_u8(out + i, _14641(vld1q_u8(p2 + i), vld1q_u8(p1 + i), vld1q_u8(c + i),
				vld1q_u8(n1 + i), vld1q_u8(n2 + i)));
	}
}

// Blurs the w x h image 'a' in place, 'b' is scratch.
static void _blur(u32 *a, u32 *b, u32 w, u32 h)
{
	// A pass with spacing d spreads by d * d, and they add up. Growing the
	// spacing reaches a wide blur in a handful of passes.
	u32 left = 2 * _passes();

	for (u32 d = 1; d * d <= left; d++)
	{
		_pass(a, b, w, h, d);
		left -= d * d;
	}

	while (left)
	{
		u32 d = _isqrt(left);
		_pass(a, b, w, h, d);
		left -= d * d;
	}
}

// Small pixels lo..hi of row 'a' blended toward row 'b' by wy / 256 (a
// multiple of 2), stored one place to the right in 'sp' with edge copies.
static void _prep(u32 *sp, const u32 *a, const u32 *b, u32 wy, u32 n, s32 lo, s32 hi)
{
	if (lo < 0)
		lo = 0;
	if (hi > (s32)n - 1)
		hi = n - 1;

	u32 from = lo * 4, to = (hi + 1) * 4;

	if (!wy)
		memcpy(sp + 1 + lo, a + lo, to - from);
	else
	{
		s16 k = wy >> 1;
		for (u32 i = from; i < to; i += 8)
		{
			uint8x8_t va = vld1_u8((const u8 *)a + i);
			uint8x8_t vb = vld1_u8((const u8 *)b + i);
			int16x8_t d = vreinterpretq_s16_u16(vsubl_u8(vb, va));
			d = vshrq_n_s16(vmulq_n_s16(d, k), 7);
			int16x8_t s = vaddq_s16(vreinterpretq_s16_u16(vmovl_u8(va)), d);
			vst1_u8((u8 *)(sp + 1) + i, vqmovun_s16(s));
		}
	}

	if (!lo)
		sp[0] = sp[1];
	if (hi == (s32)n - 1)
		sp[n + 1] = sp[n + 2] = sp[n];
}

// Grows 'groups' groups of eight pixels, the first starting at 2 * m0 + 1: a
// small pixel, then its average with the next one, and so on.
static void _up(u32 *dst, const u32 *sp, s32 m0, u32 groups)
{
	const u32 *src = sp + m0 + 1;
	u8 *out = (u8 *)dst;

	for (u32 g = 0; g < groups; g++, src += 4, out += 32)
	{
		uint8x16_t a = vld1q_u8((const u8 *)src);
		uint8x16_t half = vrhaddq_u8(a, vld1q_u8((const u8 *)(src + 1)));
		uint32x4x2_t z = vzipq_u32(vreinterpretq_u32_u8(a), vreinterpretq_u32_u8(half));
		vst1q_u8(out, vreinterpretq_u8_u32(z.val[0]));
		vst1q_u8(out + 16, vreinterpretq_u8_u32(z.val[1]));
	}
}

static inline void _axis(s32 pos, u32 max, u32 *i0, u32 *i1, u32 *w)
{
	// Small pixel centers are at FS_SCALE * i + FS_SCALE / 2.
	s32 f = pos * (256 / FS_SCALE) - 128;
	u32 a = 0, wt = 0;
	if (f > 0)
	{
		a = f >> 8;
		wt = f & 255;
	}
	u32 b = a + 1;
	if (b >= max)
		b = a = max - 1;
	*i0 = a;
	*i1 = b;
	*w = wt;
}

static bool _clip(const lv_area_t *coords, const lv_area_t *mask, lv_area_t *area, lv_vdb_t **vdb)
{
	lv_area_t clip;

	*vdb = lv_vdb_get();
	if (!*vdb)
		return false;

	return lv_area_intersect(&clip, coords, mask) && lv_area_intersect(area, &clip, &(*vdb)->area);
}

static inline void _span(const lv_area_t *coords, uint16_t radius, lv_coord_t y, const lv_area_t *area,
	lv_coord_t *xs, lv_coord_t *xe)
{
	lv_coord_t inset = 0;

	if (radius)
	{
		lv_coord_t d = MIN(y - coords->y1, coords->y2 - y);
		if (d < radius)
		{
			lv_coord_t r = radius;
			inset = r - (lv_coord_t)_isqrt(r * r - (r - d) * (r - d));
		}
	}

	*xs = MAX(area->x1, coords->x1 + inset);
	*xe = MIN(area->x2, coords->x2 - inset);
}

// Group range covering the pixels xs..xe, with x counted from the image origin.
static inline void _groups(s32 xs, s32 xe, s32 *m0, u32 *groups, s32 *skip)
{
	*m0 = (xs - 1) >> 1;
	*groups = ((xe - (2 * *m0 + 1)) >> 3) + 1;
	*skip = xs - (2 * *m0 + 1);
}

// Premultiplied to straight alpha, for pixels that VIC blends.
static void _store_straight(lv_color_t *dst, const u32 *src, u32 count)
{
	static u32 recip[256];
	if (!recip[255])
		for (u32 a = 1; a < 256; a++)
			recip[a] = (255 << 16) / a;

	for (u32 i = 0; i < count; i++)
	{
		u32 c = src[i], a = c >> 24, k = recip[a];
		u32 r = MIN((((c >> 16) & 0xFF) * k) >> 16, 255);
		u32 g = MIN((((c >> 8) & 0xFF) * k) >> 16, 255);
		u32 b = MIN(((c & 0xFF) * k) >> 16, 255);

		dst[i].full = (a << 24) | (r << 16) | (g << 8) | b;
	}
}

// Takes a blurred copy of what is already drawn in 'coords'.
static bool _content_capture(const lv_area_t *coords, lv_vdb_t *vdb, ct_slot_t *slot)
{
	lv_area_t a = *coords;

	if (a.x1 < 0) a.x1 = 0;
	if (a.y1 < 0) a.y1 = 0;
	if (a.x2 > 1279) a.x2 = 1279;
	if (a.y2 > 719) a.y2 = 719;

	// The whole popup must be inside the buffer being drawn.
	if (a.x1 < vdb->area.x1 || a.x2 > vdb->area.x2 || a.y1 < vdb->area.y1 || a.y2 > vdb->area.y2)
		return false;

	s32 w = a.x2 - a.x1 + 1, h = a.y2 - a.y1 + 1;
	s32 sw = (w + FS_SCALE - 1) / FS_SCALE, sh = (h + FS_SCALE - 1) / FS_SCALE;
	lv_coord_t vw = lv_area_get_width(&vdb->area);

	if (lv_draw_hw)
		lv_draw_hw->read(&a);

	static const u8 pick[8] = { 3, 3, 3, 3, 7, 7, 7, 7 };
	static const u8 amask[16] = { 0, 0, 0, 0xFF, 0, 0, 0, 0xFF, 0, 0, 0, 0xFF, 0, 0, 0, 0xFF };
	uint8x8_t idx = vld1_u8(pick);
	uint8x16_t am = vld1q_u8(amask);

	for (s32 j = 0; j < sh; j++)
	{
		s32 y0 = MIN(j * 2, h - 1);
		s32 y1 = MIN(j * 2 + 1, h - 1);
		const u32 *r0 = (const u32 *)vdb->buf + (a.y1 + y0 - vdb->area.y1) * vw + (a.x1 - vdb->area.x1);
		const u32 *r1 = (const u32 *)vdb->buf + (a.y1 + y1 - vdb->area.y1) * vw + (a.x1 - vdb->area.x1);
		u32 *out = slot->px + j * sw;
		s32 i = 0;

		// Four blocks at a time while all eight pixels are inside the popup.
		for (; i * 2 + 8 <= w; i += 4)
		{
			uint32x4x2_t p = vld2q_u32((const uint32_t *)(r0 + i * 2));
			uint32x4x2_t q = vld2q_u32((const uint32_t *)(r1 + i * 2));
			uint8x16_t v[4] = {
				vreinterpretq_u8_u32(p.val[0]), vreinterpretq_u8_u32(p.val[1]),
				vreinterpretq_u8_u32(q.val[0]), vreinterpretq_u8_u32(q.val[1])
			};

			// Premultiply: c * (a + 1) / 256, the alpha byte keeps its own value.
			for (u32 k = 0; k < 4; k++)
			{
				uint8x8_t l = vget_low_u8(v[k]), hgh = vget_high_u8(v[k]);
				uint8x8_t al = vtbl1_u8(l, idx), ah = vtbl1_u8(hgh, idx);
				uint8x8_t pl = vshrn_n_u16(vaddw_u8(vmull_u8(l, al), l), 8);
				uint8x8_t ph = vshrn_n_u16(vaddw_u8(vmull_u8(hgh, ah), hgh), 8);
				v[k] = vbslq_u8(am, v[k], vcombine_u8(pl, ph));
			}

			uint8x16_t avg = vhaddq_u8(vrhaddq_u8(v[0], v[1]), vrhaddq_u8(v[2], v[3]));
			vst1q_u8((u8 *)(out + i), avg);
		}

		// The rest, clamped to the popup's edge.
		for (; i < sw; i++)
		{
			u32 rb = 0, g = 0, al = 0;
			for (u32 s = 0; s < 4; s++)
			{
				s32 x = MIN(i * 2 + (s & 1), w - 1);
				u32 px = (s >> 1) ? r1[x] : r0[x];
				u32 alpha = px >> 24;
				u32 f = alpha + 1;
				rb += (((px & 0x00FF00FF) * f) >> 8) & 0x00FF00FF;
				g  += (((px & 0x0000FF00) * f) >> 8) & 0x0000FF00;
				al += alpha;
			}
			out[i] = ((rb >> 2) & 0x00FF00FF) | ((g >> 2) & 0x0000FF00) | ((al >> 2) << 24);
		}
	}

	_blur(slot->px, fs_tmp, sw, sh);

	slot->key = *coords;
	slot->area = a;
	slot->w = sw;
	slot->h = sh;
	slot->valid = true;

	return true;
}

static bool _see_through(void)
{
	return fs_active && gui_wallpaper_frame();
}

// VIC shows the blur where a panel is, so it's cleared here.
static void _fill_hole(const lv_area_t *coords, const lv_area_t *mask, uint16_t radius)
{
	lv_area_t area;
	lv_vdb_t *vdb;

	if (!_clip(coords, mask, &area, &vdb))
		return;

	lv_coord_t vw = lv_area_get_width(&vdb->area);

	for (lv_coord_t y = area.y1; y <= area.y2; y++)
	{
		lv_coord_t xs, xe;
		_span(coords, radius, y, &area, &xs, &xe);
		if (xe < xs)
			continue;

		if (lv_draw_hw)
			lv_draw_hw->store(xs, y, xe - xs + 1, NULL);
		else
			memset(vdb->buf + (u32)(y - vdb->area.y1) * vw + (xs - vdb->area.x1), 0, (xe - xs + 1) * sizeof(lv_color_t));
	}
}

static ct_slot_t *_slot_find(const lv_area_t *coords)
{
	for (u32 i = 0; i < CT_SLOTS; i++)
		if (ct[i].valid && !memcmp(&ct[i].key, coords, sizeof(lv_area_t)))
			return &ct[i];

	return NULL;
}

static void _draw_slot(const ct_slot_t *slot, const lv_area_t *coords, const lv_area_t *clip,
	uint16_t radius, lv_vdb_t *vdb)
{
	lv_area_t area;
	if (!lv_area_intersect(&area, clip, &slot->area))
		return;

	lv_coord_t vw = lv_area_get_width(&vdb->area);
	u32 sw = slot->w, sh = slot->h;

	for (lv_coord_t y = area.y1; y <= area.y2; y++)
	{
		lv_coord_t xs, xe;
		_span(coords, radius, y, &area, &xs, &xe);
		if (xe < xs)
			continue;

		s32 mc, skip_c;
		u32 groups_c;
		_groups(xs - slot->area.x1, xe - slot->area.x1, &mc, &groups_c, &skip_c);

		u32 c0, c1, cy;
		_axis(y - slot->area.y1, sh, &c0, &c1, &cy);
		_prep(sp_c, slot->px + c0 * sw, slot->px + c1 * sw, cy, sw, mc, mc + 4 * groups_c);
		_up(up_c, sp_c, mc, groups_c);

		if (lv_draw_hw)
		{
			static lv_color_t row[1280];
			_store_straight(row, up_c + skip_c, xe - xs + 1);
			lv_draw_hw->store(xs, y, xe - xs + 1, row);
		}
		else
			_store_straight(vdb->buf + (u32)(y - vdb->area.y1) * vw + (xs - vdb->area.x1), up_c + skip_c, xe - xs + 1);
	}
}

// Blurred content under the popup. Where it is see-through, VIC's blur shows.
static void _fill_content(const lv_area_t *coords, const lv_area_t *mask, uint16_t radius)
{
	lv_area_t area;
	lv_vdb_t *vdb;

	if (!_clip(coords, mask, &area, &vdb))
		return;

	// A redraw of the whole popup takes a new copy. Partial ones reuse it.
	ct_slot_t *slot = _slot_find(coords);

	if (!_content_capture(coords, vdb, slot ? slot : &ct[ct_next]))
	{
		if (!slot)
		{
			if (!ct_redo_due)
			{
				ct_redo = *coords;
				ct_redo_due = true;
				lv_task_once(lv_task_create(_redo, 0, LV_TASK_PRIO_HIGH, NULL));
			}
			_fill_hole(coords, mask, radius);
			return;
		}
	}
	else if (!slot)
	{
		slot = &ct[ct_next];
		ct_next = (ct_next + 1) % CT_SLOTS;
	}

	_draw_slot(slot, coords, &area, radius, vdb);
}

static lv_obj_t *_popup(void)
{
	extern lv_obj_t *lv_refr_drawing;

	if (!lv_refr_drawing)
		return NULL;

	for (lv_obj_t *obj = lv_obj_get_parent(lv_refr_drawing); obj; obj = lv_obj_get_parent(obj))
	{
		lv_style_t *style = lv_obj_get_style(obj);
		if (style && style->frost == 2)
			return obj;
	}

	return NULL;
}

static void _fill(const lv_area_t *coords, const lv_area_t *mask, uint16_t radius, uint8_t mode)
{
	if (!_see_through())
		return;

	if (mode == 2)
	{
		_fill_content(coords, mask, radius);
		return;
	}

	lv_obj_t *popup = _popup();
	if (!popup)
	{
		_fill_hole(coords, mask, radius);
		return;
	}

	// In a popup, the glass shows what is behind the popup, without its tint.
	lv_area_t pc, area;
	lv_vdb_t *vdb;
	lv_obj_get_coords(popup, &pc);
	ct_slot_t *slot = _slot_find(&pc);
	if (slot && _clip(coords, mask, &area, &vdb))
		_draw_slot(slot, coords, &area, radius, vdb);
}

// Every entry the same, so it doesn't matter which one VIC picks.
static void _fill_table(u32 addr, u32 coeff)
{
	u32 word = coeff | (coeff << 10) | (coeff << 20);
	vu32 *table = (vu32 *)addr;

	for (u32 i = 0; i < VIC_FILTER_WORDS; i++)
		table[i] = word;
}

/* Filters a step from 0x60 to 0xA0 to see that the 10 tap filter works and how
 * VIC scales the coefficients. */
static bool _vic_calibrate(void)
{
	vu32 *src = (vu32 *)WP_SMALL_ADDR;
	vu32 *dst = (vu32 *)WP_BLUR_ADDR;
	u32 coeff = 26, left = 0, edge = 0;

	for (u32 y = 0; y < 64; y++)
		for (u32 x = 0; x < 64; x++)
			src[y * 64 + x] = x < 32 ? 0x60606060 : 0xA0A0A0A0;

	for (u32 attempt = 0; attempt < 4; attempt++)
	{
		_fill_table(FS_TABLE_LO, coeff);
		dst[32 * 64 + 4] = dst[32 * 64 + 31] = 0;
		__asm__ volatile("dsb sy" ::: "memory");

		if (vic_resize_begin())
			return false;
		int res = vic_resize(WP_SMALL_ADDR, 64, 64, WP_BLUR_ADDR, 64, 64, FS_TABLE_LO);
		if (vic_resize_end() || res)
			return false;

		left = dst[32 * 64 + 4] & 0xFF;
		edge = dst[32 * 64 + 31] & 0xFF;

		// Aim for a result that isn't clipped or too coarse.
		if (left >= 48 && left <= 144)
			break;

		coeff = left ? MIN(MAX(coeff * 96 / left, 1), 511) : MIN(coeff * 4, 511);
	}

	// The pixel next to the step must have picked up the bright side.
	if (left < 48 || left > 144 || edge < left + 8)
		return false;

	// The scale is a power of two, snap the measurement to it.
	u32 measured = coeff * 10 * 96 / left;
	fs_unity = 64;
	while (fs_unity < 4096 && measured > fs_unity * 3 / 2)
		fs_unity *= 2;

	_fill_table(FS_TABLE_LO, MIN(fs_unity / 10, 511));
	_fill_table(FS_TABLE_HI, MIN(fs_unity / 10 + 1, 511));
	__asm__ volatile("dsb sy" ::: "memory");

	return true;
}

// How each strength is built. 1 and 2 are passes at full resolution, 3 to 6 at
// half, and 7 to 10 end at a quarter, with some passes at half first. A pass at
// half the size is as wide as four at the larger one.
static const struct { u8 full, half, quarter; } fs_levels[11] = {
	{ 0, 0, 0 },
	{ 2, 0, 0 }, { 4, 0, 0 },
	{ 0, 2, 0 }, { 0, 3, 0 }, { 0, 4, 0 }, { 0, 5, 0 },
	{ 0, 2, 1 }, { 0, 0, 2 }, { 0, 1, 2 }, { 0, 2, 2 }
};

static const u32 fs_buf[2]      = { WP_SMALL_ADDR, WP_BLUR_ADDR };
static const u32 fs_full_buf[2] = { WP_BLUR_FULL_ADDR, WP_BLUR_FULL2_ADDR };

static int _vic_pass(u32 src, u32 dst, u32 w, u32 h, u32 *gain)
{
	// Keep the total brightness gain close to 1.
	u32 up = *gain < 4096;
	*gain = *gain * ((fs_unity / 10 + up) * 10) / fs_unity;

	return vic_resize(src, w, h, dst, w, h, up ? FS_TABLE_HI : FS_TABLE_LO);
}

// Runs 'passes' 10 tap passes on buffer 'cur' and returns where the result is.
static int _vic_passes(u32 *cur, u32 w, u32 h, u32 passes, u32 *gain)
{
	int res = 0;

	for (u32 i = 0; i < passes && !res; i++)
	{
		res = _vic_pass(fs_buf[*cur], fs_buf[*cur ^ 1], w, h, gain);
		*cur ^= 1;
	}

	return res;
}

// The frosted areas on screen.
#define FS_RECTS 32

static lv_area_t fs_rects[FS_RECTS];
static lv_area_t fs_coords[FS_RECTS]; // Unclipped, for the corners.
static u16 fs_radius[FS_RECTS];
static u32 fs_rect_count;
static bool fs_covered; // One of them is the whole screen.

// The children of parent, from 'from' on. All of them if from is NULL.
static void _collect(lv_obj_t *parent, lv_obj_t *from, const lv_area_t *clip)
{
	lv_obj_t *obj = NULL;
	bool started = !from;

	while ((obj = lv_obj_get_child(parent, obj)))
	{
		if (obj == from)
			started = true;
		if (!started)
			continue;

		if (lv_obj_get_hidden(obj) || lv_obj_get_opa_scale(obj) < LV_OPA_MIN)
			continue;

		lv_area_t coords, area;
		lv_obj_get_coords(obj, &coords);
		if (!lv_area_intersect(&area, &coords, clip))
			continue;

		lv_style_t *style = lv_obj_get_style(obj);
		if (!style || !style->frost)
		{
			_collect(obj, NULL, &area);
			continue;
		}

		// What is inside a frosted object is covered by it.
		bool inside = false;
		for (u32 i = 0; i < fs_rect_count && !inside; i++)
			inside = area.x1 >= fs_rects[i].x1 && area.y1 >= fs_rects[i].y1 &&
					 area.x2 <= fs_rects[i].x2 && area.y2 <= fs_rects[i].y2;

		if (!inside && fs_rect_count < FS_RECTS)
		{
			lv_coord_t max_r = MIN(lv_area_get_width(&coords), lv_area_get_height(&coords)) / 2;
			fs_radius[fs_rect_count] = MIN(style->body.radius, max_r);
			fs_coords[fs_rect_count] = coords;
			fs_rects[fs_rect_count++] = area;
		}

		if (area.x1 <= 0 && area.y1 <= 0 && area.x2 >= 1279 && area.y2 >= 719)
			fs_covered = true;
	}
}

// While a video plays it covers the screen. Only what is above its layer is visible.
static lv_obj_t *_video_layer(lv_obj_t *scr)
{
	if (!gui_wallpaper_playing())
		return NULL;

	lv_obj_t *top = NULL;
	for (lv_obj_t *obj = NULL; (obj = lv_obj_get_child(scr, obj));)
		if (!lv_obj_get_hidden(obj) && lv_obj_get_width(obj) == LV_HOR_RES && lv_obj_get_height(obj) == LV_VER_RES)
			top = obj;

	return top;
}

static void _collect_rects(void)
{
	static const lv_area_t screen = { 0, 0, 1279, 719 };
	lv_obj_t *scr = lv_scr_act();

	fs_rect_count = 0;
	fs_covered = false;
	_collect(scr, _video_layer(scr), &screen);
	_collect(lv_layer_top(), NULL, &screen);
}

// VIC pastes rectangles. Puts the frame back where the corners are cut off.
static void _round_corners(u32 frame)
{
	for (u32 i = 0; i < fs_rect_count; i++)
	{
		const lv_area_t *a = &fs_rects[i], *c = &fs_coords[i];
		lv_coord_t r = fs_radius[i];

		for (lv_coord_t y = a->y1; y <= a->y2; y++)
		{
			if (MIN(y - c->y1, c->y2 - y) >= r)
				continue;

			lv_coord_t xs, xe;
			_span(c, r, y, a, &xs, &xe);

			for (lv_coord_t x = a->x1; x <= a->x2; x++)
			{
				if (x >= xs && x <= xe)
				{
					x = xe;
					continue;
				}

				bool covered = false;
				for (u32 k = 0; k < fs_rect_count && !covered; k++)
				{
					if (k == i || y < fs_rects[k].y1 || y > fs_rects[k].y2)
						continue;

					lv_coord_t os, oe;
					_span(&fs_coords[k], fs_radius[k], y, &fs_rects[k], &os, &oe);
					covered = x >= os && x <= oe;
				}

				if (!covered)
					((u32 *)WP_BACKDROP_ADDR)[y * 1280 + x] = ((const u32 *)frame)[y * 1280 + x];
			}
		}
	}

	__asm__ volatile("dsb sy" ::: "memory");
}

/* Shrinks and blurs a frame with VIC. Unless the whole screen is frosted, it
 * then pastes the blur into a copy of the frame where the frosted areas are.
 * Returns the layer to show and its size, or 0. */
static u32 _vic_render(u32 frame, u32 *out_w, u32 *out_h)
{
	if (vic_resize_begin())
		return 0;

	u32 full = fs_levels[fs_strength].full, low_passes = fs_levels[fs_strength].quarter;
	u32 cur = 0, w = FS_W, h = FS_H, gain = 4096, out;
	int res = 0;

	if (full)
	{
		// The first pass reads the frame itself.
		w = 1280;
		h = 720;
		out = frame;
		for (u32 i = 0; i < full && !res; i++)
		{
			res = _vic_pass(out, fs_full_buf[i & 1], w, h, &gain);
			out = fs_full_buf[i & 1];
		}
	}
	else
	{
		res = vic_resize(frame, 1280, 720, fs_buf[0], w, h, 0);
		if (!res)
			res = _vic_passes(&cur, w, h, fs_levels[fs_strength].half, &gain);

		if (!res && low_passes)
		{
			res = vic_resize(fs_buf[cur], w, h, fs_buf[cur ^ 1], w / 2, h / 2, 0);
			cur ^= 1;
			w /= 2;
			h /= 2;

			if (!res)
				res = _vic_passes(&cur, w, h, low_passes, &gain);
		}

		out = fs_buf[cur];
	}

	if (!res && !fs_covered)
	{
		res = vic_resize(frame, 1280, 720, WP_BACKDROP_ADDR, 1280, 720, 0);

		for (u32 i = 0; i < fs_rect_count && !res; i++)
		{
			const lv_area_t *a = &fs_rects[i];
			res = vic_blit(out, w, h, WP_BACKDROP_ADDR, 1280, 720,
				a->x1, a->y1, lv_area_get_width(a), lv_area_get_height(a));
		}

		if (!res)
			_round_corners(frame);

		out = WP_BACKDROP_ADDR;
		w = 1280;
		h = 720;
	}

	res |= vic_resize_end();

	if (res)
		return 0;

	*out_w = w;
	*out_h = h;

	return out;
}

// What the current layer was made from.
static u32 fs_done_frame, fs_done_key, fs_done_addr, fs_done_w, fs_done_h;

u32 gui_frost_backdrop(u32 frame, u32 *width, u32 *height)
{
	if (!frame || !_see_through())
		return frame;

	_collect_rects();
	if (!fs_rect_count)
		return frame;

	u32 key = fs_covered ? 1 : fs_rect_count << 1;
	if (!fs_covered)
		for (u32 i = 0; i < fs_rect_count; i++)
			key = key * 31 + ((fs_rects[i].x1 << 16) ^ fs_rects[i].y1) * 7 + ((fs_rects[i].x2 << 16) ^ fs_rects[i].y2) + fs_radius[i];

	if (frame != fs_done_frame || key != fs_done_key)
	{
		// Buttons and panels on the GPU. VIC does the whole screen, or everything without a GPU.
		if (!fs_covered && gui_gpu_ui_frost(frame, WP_BACKDROP_ADDR, fs_rects, fs_coords, fs_radius,
			fs_rect_count, fs_strength))
		{
			fs_done_addr = WP_BACKDROP_ADDR;
			fs_done_w = 1280;
			fs_done_h = 720;
		}
		else
			fs_done_addr = _vic_render(frame, &fs_done_w, &fs_done_h);

		if (!fs_done_addr)
		{
			fs_done_frame = 0;
			return frame;
		}

		fs_done_frame = frame;
		fs_done_key = key;
	}

	*width = fs_done_w;
	*height = fs_done_h;

	return fs_done_addr;
}

static void _set_active(bool on)
{
	fs_active = on;
	fs_done_frame = 0;

	for (u32 i = 0; i < CT_SLOTS; i++)
		ct[i].valid = false;

	lv_obj_invalidate(lv_scr_act());
}

void gui_frost_backdrop_off(void)
{
	if (fs_active)
		_set_active(false);
}

bool gui_frost_ready(void)
{
	return fs_strength && fs_vic >= 0 && gui_wallpaper_frame();
}

static void _tick(void *unused)
{
	bool on = fs_strength && gui_wallpaper_frame();

	if (on && !fs_vic)
		fs_vic = _vic_calibrate() ? 1 : -1;

	on = on && fs_vic > 0;
	if (on != fs_active)
		_set_active(on);
}

void gui_frost_set_strength(u32 strength)
{
	fs_strength = MIN(strength, 10);
	fs_done_frame = 0;

	if (fs_strength && !fs_tmp)
	{
		fs_tmp = (u32 *)malloc((FS_W * FS_H + FS_PAD) * sizeof(u32));
		ct     = (ct_slot_t *)calloc(CT_SLOTS, sizeof(ct_slot_t));
	}

	// Without the buffers there is no frost.
	if (!fs_tmp || !ct)
	{
		fs_strength = 0;
		return;
	}

	for (u32 i = 0; i < CT_SLOTS; i++)
		ct[i].valid = false;

	extern void (*lv_draw_frost_cb)(const lv_area_t *, const lv_area_t *, uint16_t, uint8_t);
	lv_draw_frost_cb = _fill;

	static lv_task_t *task;
	if (!fs_strength)
		fs_active = false;
	else if (!task)
		task = lv_task_create(_tick, 1, LV_TASK_PRIO_LOW, NULL);
}

u8 gui_frost_tint_opa(void)
{
	return 25 + fs_strength * 20;
}
