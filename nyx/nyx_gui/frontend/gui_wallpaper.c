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

#include <arm_neon.h>
#include <string.h>

#include <bdk.h>

#include "gui.h"
#include "gui_wallpaper.h"
#include <libs/fatfs/ff.h>
#include "cpu1.h"

/*
 * Two formats, both made by tools/make_wallpaper.py:
 *  .nxv: raw NV12 frames streamed from the card. Cheap to show, but big.
 *  .ivf: AV1, decoded on CPU1. Small, and held in memory.
 */
#define WP_AV1_PATH  "bootloader/res/wallpaper.ivf"
#define WP_PATH      "bootloader/res/wallpaper.nxv"
#define WP_MAGIC     0x5057584E // "NXWP".
#define WP_WIDTH     1280
#define WP_HEIGHT    720
#define WP_NV12_SZ   (WP_WIDTH * WP_HEIGHT * 3 / 2)
#define WP_STRIDE    ALIGN(WP_NV12_SZ, SZ_4K)
#define WP_HDR_SZ    SZ_4K
#define WP_SLOTS     (RAM_DISK_SZ / WP_STRIDE)

typedef struct _wp_header_t
{
	u32 magic;
	u32 version;
	u32 width;
	u32 height;
	u32 fps;
	u32 frame_count;
	u32 frame_stride;
} wp_header_t;

static lv_img_dsc_t wp_dsc;
static lv_task_t *load_task = NULL;
static lv_task_t *anim_task = NULL;
static FIL  wp_fp;
static bool wp_open = false;
static bool wp_active = false;
static bool wp_av1 = false;
static bool unmount_when_done = false;
static u32 *wp_rgb[2];
static u32 wp_back;

static u32 frame_count;
static u32 slot_count;
static u32 fps;
static u32 loaded;
static u32 play;
static u32 play_base;
static u32 start_ms;

static u8 *_slot(u32 seq)
{
	return (u8 *)RAM_DISK_ADDR + (seq % slot_count) * WP_STRIDE;
}

static bool _resident()
{
	return frame_count <= slot_count && loaded >= frame_count;
}

static void _convert(const u8 *nv12, u32 *out)
{
	const u8 *uv_plane = nv12 + WP_WIDTH * WP_HEIGHT;

	for (u32 row = 0; row < WP_HEIGHT; row++)
	{
		const u8 *y_src = nv12 + row * WP_WIDTH;
		const u8 *uv_src = uv_plane + (row / 2) * WP_WIDTH;
		u8 *dst = (u8 *)(out + row * WP_WIDTH);

		for (u32 x = 0; x < WP_WIDTH; x += 16, dst += 64)
		{
			uint8x16_t y = vld1q_u8(y_src + x);
			uint8x8x2_t uv = vld2_u8(uv_src + x);

			int16x8_t u = vreinterpretq_s16_u16(vsubl_u8(uv.val[0], vdup_n_u8(128)));
			int16x8_t v = vreinterpretq_s16_u16(vsubl_u8(uv.val[1], vdup_n_u8(128)));

			int16x8x2_t r_c = vzipq_s16(vmulq_n_s16(v, 115), vmulq_n_s16(v, 115));
			int16x8_t g_uv = vmlaq_n_s16(vmulq_n_s16(u, -14), v, -34);
			int16x8x2_t g_c = vzipq_s16(g_uv, g_uv);
			int16x8x2_t b_c = vzipq_s16(vmulq_n_s16(u, 135), vmulq_n_s16(u, 135));

			for (u32 half = 0; half < 2; half++)
			{
				uint8x8_t y8 = half ? vget_high_u8(y) : vget_low_u8(y);
				int16x8_t luma = vmulq_n_s16(vreinterpretq_s16_u16(vsubl_u8(y8, vdup_n_u8(16))), 74);

				uint8x8x4_t px;
				px.val[0] = vqshrun_n_s16(vqaddq_s16(luma, b_c.val[half]), 6);
				px.val[1] = vqshrun_n_s16(vqaddq_s16(luma, g_c.val[half]), 6);
				px.val[2] = vqshrun_n_s16(vqaddq_s16(luma, r_c.val[half]), 6);
				px.val[3] = vdup_n_u8(0xFF);
				vst4_u8(dst + half * 32, px);
			}
		}
	}
}

static bool _open()
{
	if (f_open(&wp_fp, WP_PATH, FA_READ) != FR_OK)
		return false;

	wp_open = true;
	return true;
}

static bool _load_next()
{
	u32 offset = WP_HDR_SZ + (loaded % frame_count) * WP_STRIDE;

	if (sd_mount())
		return false;

	if (!wp_open || f_lseek(&wp_fp, offset) != FR_OK)
	{
		if (!_open() || f_lseek(&wp_fp, offset) != FR_OK)
			return false;
	}

	UINT done = 0;
	if (f_read(&wp_fp, _slot(loaded), WP_NV12_SZ, &done) != FR_OK || done != WP_NV12_SZ)
		return false;

	loaded++;
	return true;
}

static void _load_end()
{
	if (load_task)
		lv_task_del(load_task);
	load_task = NULL;

	if (wp_open)
		f_close(&wp_fp);
	wp_open = false;

	if (unmount_when_done)
		sd_unmount();
}

static void _wallpaper_load(void *params)
{
	if (loaded >= play + slot_count)
		return;

	if (!_load_next())
	{
		if (!_resident() && anim_task)
		{
			lv_task_del(anim_task);
			anim_task = NULL;
		}
		_load_end();
		return;
	}

	if (_resident())
		_load_end();
}

static bool _wallpaper_hidden()
{
	lv_obj_t *scr = lv_scr_act();

	for (lv_obj_t *obj = lv_obj_get_child(scr, NULL); obj; obj = lv_obj_get_child(scr, obj)) {
		lv_obj_type_t type;
		lv_obj_get_type(obj, &type);

		if (type.type[0] && !strcmp(type.type[0], "lv_win") &&
			lv_win_get_style(obj, LV_WIN_STYLE_BG)->body.opa != LV_OPA_TRANSP)
			return true;
	}

	return false;
}

static void _wallpaper_anim(void *params)
{
	u32 now = get_tmr_ms();
	u32 next = play_base + (u64)(now - start_ms) * fps / 1000;

	if (!_resident() && next >= loaded) {
		if (!loaded)
			return;
		next = loaded - 1;
		play_base = next;
		start_ms = now;
	}

	if (next == play)
		return;
	play = next;

	if (_wallpaper_hidden())
		return;

	u32 *frame = wp_rgb[wp_back];
	wp_back ^= 1;

	_convert(_slot(play), frame);
	wp_dsc.data = (u8 *)frame;

	if (!gui_wallpaper_layer(frame))
		lv_obj_invalidate(lv_scr_act());
}

static void _show(const u8 *data)
{
	wp_dsc.header.always_zero = 0;
	wp_dsc.header.w  = WP_WIDTH;
	wp_dsc.header.h  = WP_HEIGHT;
	wp_dsc.header.cf = LV_IMG_CF_TRUE_COLOR;
	wp_dsc.data_size = WP_WIDTH * WP_HEIGHT * 4;
	wp_dsc.data      = data;
	hekate_bg = &wp_dsc;
	wp_active = true;
}

static void _av1_anim(void *params)
{
	u32 now = get_tmr_ms();
	u32 head = cpu1_decoder_frames();
	u32 next = play_base + (u64)(now - start_ms) * fps / 1000;

	if (next >= head) {
		next = head - 1;
		play_base = next;
		start_ms = now;
	}

	if (next == play) {
		gui_wallpaper_sync();
		cpu1_decoder_release(play);
		return;
	}
	u32 prev = play;
	play = next;

	wp_dsc.data = cpu1_decoder_frame(play);

	if (!gui_wallpaper_layer(wp_dsc.data) && !_wallpaper_hidden())
		lv_obj_invalidate(lv_scr_act());

	cpu1_decoder_release(prev);
}

static u32 _ivf_fps(const u8 *hdr)
{
	if (memcmp(hdr, "DKIF", 4) || memcmp(hdr + 8, "AV01", 4))
		return 0;
	if ((hdr[12] | hdr[13] << 8) != WP_WIDTH || (hdr[14] | hdr[15] << 8) != WP_HEIGHT)
		return 0;

	u32 rate  = hdr[16] | hdr[17] << 8 | hdr[18] << 16 | (u32)hdr[19] << 24;
	u32 scale = hdr[20] | hdr[21] << 8 | hdr[22] << 16 | (u32)hdr[23] << 24;
	if (!scale)
		return 0;

	u32 value = (rate + scale / 2) / scale;
	return value <= 60 ? value : 0;
}

static void _av1_init()
{
	bool mounted = sd_get_card_mounted();
	if (sd_mount())
		return;

	u8 *file = (u8 *)WP_FILE_ADDR;
	u32 size = 0;
	UINT done = 0;
	bool ok = false;

	if (f_open(&wp_fp, WP_AV1_PATH, FA_READ) == FR_OK) {
		size = f_size(&wp_fp);
		ok = size > 32 && size <= WP_FILE_SZ && f_read(&wp_fp, file, size, &done) == FR_OK && done == size;
		f_close(&wp_fp);
	}

	if (!mounted)
		sd_unmount();

	if (!ok || !(fps = _ivf_fps(file)) || !cpu1_decoder_start(file, size))
		return;

	u32 deadline = get_tmr_ms() + 2000;
	while (!cpu1_decoder_frames()) {
		if (cpu1_decoder_failed() || (s32)(deadline - get_tmr_ms()) <= 0) {
			cpu1_decoder_stop();
			return;
		}
	}

	wp_av1 = true;
	play = play_base = 0;
	_show(cpu1_decoder_frame(0));

	start_ms = get_tmr_ms();
	anim_task = lv_task_create(_av1_anim, 5, LV_TASK_PRIO_MID, NULL);
}

void wallpaper_init()
{
	bool mounted = sd_get_card_mounted();
	if (sd_mount())
		return;

	unmount_when_done = !mounted;

	wp_header_t hdr;
	UINT done = 0;
	if (!_open() || f_read(&wp_fp, &hdr, sizeof(hdr), &done) != FR_OK || done != sizeof(hdr) ||
		hdr.magic != WP_MAGIC || hdr.version != 1 || hdr.width != WP_WIDTH || hdr.height != WP_HEIGHT ||
		hdr.frame_stride != WP_STRIDE || !hdr.frame_count || !hdr.fps || hdr.fps > 60 ||
		(u64)WP_HDR_SZ + (u64)(hdr.frame_count - 1) * WP_STRIDE + WP_NV12_SZ > f_size(&wp_fp))
	{
		_load_end();
		_av1_init();
		return;
	}

	frame_count = hdr.frame_count;
	slot_count  = MIN(hdr.frame_count, WP_SLOTS);
	fps         = hdr.fps;
	loaded = play = play_base = 0;

	// The first frame is needed now, the main menu styles itself around it.
	if (!_load_next())
	{
		_load_end();
		return;
	}

	// VIC needs 256 byte aligned surfaces.
	u32 rgb = ALIGN((u32)malloc(WP_WIDTH * WP_HEIGHT * 4 * 2 + 0x100), 0x100);
	wp_rgb[0] = (u32 *)rgb;
	wp_rgb[1] = (u32 *)(rgb + WP_WIDTH * WP_HEIGHT * 4);
	wp_back = 1;
	_convert(_slot(0), wp_rgb[0]);

	_show((u8 *)wp_rgb[0]);

	if (frame_count == 1)
	{
		_load_end();
		return;
	}

	start_ms = get_tmr_ms();
	load_task = lv_task_create(_wallpaper_load, 5, LV_TASK_PRIO_LOW, NULL);
	anim_task = lv_task_create(_wallpaper_anim, 5, LV_TASK_PRIO_MID, NULL);
}

bool wallpaper_active()
{
	return wp_active;
}

void wallpaper_reload()
{
	// The AV1 wallpaper's memory is not shared with the BIS cache.
	if (wp_av1 || !anim_task)
		return;

	loaded = play = play_base = 0;
	start_ms = get_tmr_ms();

	if (!load_task)
		load_task = lv_task_create(_wallpaper_load, 5, LV_TASK_PRIO_LOW, NULL);
}
