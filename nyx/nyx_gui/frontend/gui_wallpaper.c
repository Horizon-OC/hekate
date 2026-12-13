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
static bool unmount_when_done = false;
static u32 *wp_rgb = NULL;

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

static void _convert(const u8 *nv12)
{
	const u8 *uv_plane = nv12 + WP_WIDTH * WP_HEIGHT;

	for (u32 row = 0; row < WP_HEIGHT; row++)
	{
		const u8 *y_src = nv12 + row * WP_WIDTH;
		const u8 *uv_src = uv_plane + (row / 2) * WP_WIDTH;
		u8 *dst = (u8 *)(wp_rgb + row * WP_WIDTH);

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

	_convert(_slot(play));
	lv_obj_invalidate(lv_scr_act());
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

	wp_rgb = malloc(WP_WIDTH * WP_HEIGHT * 4);
	_convert(_slot(0));

	wp_dsc.header.always_zero = 0;
	wp_dsc.header.w  = WP_WIDTH;
	wp_dsc.header.h  = WP_HEIGHT;
	wp_dsc.header.cf = LV_IMG_CF_TRUE_COLOR; // Opaque: drawn with plain copies.
	wp_dsc.data_size = WP_WIDTH * WP_HEIGHT * 4;
	wp_dsc.data      = (u8 *)wp_rgb;
	hekate_bg = &wp_dsc;
	wp_active = true;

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
	if (!anim_task)
		return;

	loaded = play = play_base = 0;
	start_ms = get_tmr_ms();

	if (!load_task)
		load_task = lv_task_create(_wallpaper_load, 5, LV_TASK_PRIO_LOW, NULL);
}
