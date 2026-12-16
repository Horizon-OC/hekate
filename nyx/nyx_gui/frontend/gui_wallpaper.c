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

#include <string.h>

#include <bdk.h>

#include "gui.h"
#include "../config.h"
#include "gui_wallpaper.h"
#include "gui_frost.h"
#include "gui_bgm.h"
#include <libs/fatfs/ff.h>
#include "../video/video_player.h"

/*
 * The wallpaper is a video decoded on NVDEC through FFmpeg, held in memory.
 */
#define WP_WIDTH     1280
#define WP_HEIGHT    720

static lv_img_dsc_t wp_dsc;
static lv_task_t *anim_task = NULL;
static FIL  wp_fp;
static bool wp_active = false;
static u32 *wp_rgb[2];
static u32 wp_back;

static u32 fps;
static u32 play;
static u32 start_ms;

static bool _wallpaper_hidden()
{
	lv_obj_t *scr = lv_scr_act();

	for (lv_obj_t *obj = lv_obj_get_child(scr, NULL); obj; obj = lv_obj_get_child(scr, obj)) {
		lv_obj_type_t type;
		lv_obj_get_type(obj, &type);

		if (!type.type[0] || strcmp(type.type[0], "lv_win"))
			continue;

		// Frosted glass still shows the wallpaper, blurred.
		lv_style_t *style = lv_win_get_style(obj, LV_WIN_STYLE_BG);
		if (style->body.opa != LV_OPA_TRANSP && !(style->frost && gui_frost_ready()))
			return true;
	}

	return false;
}

static bool held;
static u32 held_at;

void gui_wallpaper_hold(bool hold)
{
	if (held == hold)
		return;

	held = hold;
	if (hold)
		held_at = get_tmr_ms();
	else
		start_ms += get_tmr_ms() - held_at;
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

/*
 * VIC's color matrix. How it scales the coefficients and the offsets, and which
 * plane and color each row and column mean, is measured on flat test images.
 */
#define YUV_R_SHIFT 8

static s32 yuv_coeff[3][4];
static s32 yuv_state; // 0 not tried yet, 1 works, -1 failed.

// Converts a flat 1280x64 image and returns a pixel of it.
static bool _yuv_probe(const s32 coeff[3][4], u8 y, u8 u, u8 v, u32 *pixel)
{
	u8 *src = (u8 *)WP_BACKDROP_ADDR;
	vu32 *dst = (vu32 *)(WP_BACKDROP_ADDR + 0x40000);

	memset(src, y, 1280 * 64);
	// Flat colors look the same in block linear, U and V still alternate.
	for (u32 i = 0; i < 1280 * 32; i += 2) {
		src[0x20000 + i] = u;
		src[0x20000 + i + 1] = v;
	}
	dst[32 * 1280 + 640] = 0x00ABCDEF;
	__asm__ volatile("dsb sy" ::: "memory");

	if (vic_resize_begin())
		return false;
	int res = vic_nv12_to_rgb((u32)src, (u32)src + 0x20000, 1280, 64, 1280, 64, (u32)dst, 1280, 64, coeff, YUV_R_SHIFT);
	if (vic_resize_end() || res)
		return false;

	*pixel = dst[32 * 1280 + 640];

	return *pixel != 0x00ABCDEF;
}

// The strongest of the three color bytes of a pixel.
static u32 _yuv_strongest(u32 pixel, u32 *index)
{
	u32 value = 0;

	for (u32 i = 0; i < 3; i++) {
		u32 byte = (pixel >> (i * 8)) & 0xFF;
		if (byte >= value) {
			value = byte;
			*index = i;
		}
	}

	return value;
}

// The power of two nearest to num / den, as its exponent.
static s32 _log2_ratio(u32 num, u32 den)
{
	s32 exp = 0;
	while (num * 2 > den * 3) {
		den *= 2;
		exp++;
	}
	while (num * 3 < den * 2) {
		num *= 2;
		exp--;
	}

	return exp;
}

static bool _yuv_calibrate()
{
	u32 byte_of_row[3], value[3], pixel;
	s32 coeff[3][4];
	u32 x = 256;

	// Row r alone takes column r + 1: it shows which color byte the row is.
	for (u32 attempt = 0;; attempt++) {
		bool again = false;

		for (u32 r = 0; r < 3; r++) {
			memset(coeff, 0, sizeof(coeff));
			coeff[r][(r + 1) % 3] = x;
			if (!_yuv_probe(coeff, 200, 100, 50, &pixel))
				return false;
			value[r] = _yuv_strongest(pixel, &byte_of_row[r]);
			if (value[r] >= 250 || value[r] < 8)
				again = true;
		}

		if (!again)
			break;
		if (attempt >= 8)
			return false;

		bool high = value[0] >= 250 || value[1] >= 250 || value[2] >= 250;
		x = high ? x / 4 : x * 4;
		if (!x || x > 0x40000)
			return false;
	}

	// The test planes are 200, 100 and 50, so their order tells them apart.
	u32 plane_of_col[3];
	for (u32 r = 0; r < 3; r++) {
		u32 above = 0;
		for (u32 other = 0; other < 3; other++)
			above += value[other] > value[r];
		plane_of_col[(r + 1) % 3] = above;
	}
	u32 largest = MAX(value[0], MAX(value[1], value[2]));

	// out = in * coefficient * 2^gain.
	s32 gain = _log2_ratio(largest, 200 * x);

	// out = offset * 2^offs.
	s32 offs = 0, offset = 0;
	u32 index, out = 0;
	for (u32 bit = 4; bit <= 18; bit++) {
		memset(coeff, 0, sizeof(coeff));
		offset = 1 << bit;
		coeff[0][3] = coeff[1][3] = coeff[2][3] = offset;
		if (!_yuv_probe(coeff, 0, 0, 0, &pixel))
			return false;
		out = _yuv_strongest(pixel, &index);
		if (out >= 24 && out <= 224)
			break;
	}
	if (out < 24 || out > 224)
		return false;
	offs = _log2_ratio(out, offset);

	// BT.709 limited range, per color byte (blue, green, red) and plane (Y, U, V), x64.
	static const s32 bt709[3][3] = { { 74, 135, 0 }, { 74, -14, -34 }, { 74, 0, 115 } };

	for (u32 r = 0; r < 3; r++) {
		u32 byte = byte_of_row[r];
		for (u32 col = 0; col < 3; col++) {
			s32 want = bt709[byte][plane_of_col[col]]; // out / in, x64.
			s32 shift = -6 - gain;
			yuv_coeff[r][col] = shift >= 0 ? want * (1 << shift) : want / (1 << -shift);
		}

		s32 bias = (-bt709[byte][0] * 16 - (bt709[byte][1] + bt709[byte][2]) * 128) / 64;
		yuv_coeff[r][3] = offs <= 0 ? bias * (1 << -offs) : bias / (1 << offs);
	}

	// Check the result on a color.
	if (!_yuv_probe(yuv_coeff, 125, 90, 200, &pixel))
		return false;

	s32 luma = 74 * (125 - 16);
	s32 want[3] = { (luma + 135 * (90 - 128)) / 64, (luma - 14 * (90 - 128) - 34 * (200 - 128)) / 64,
		(luma + 115 * (200 - 128)) / 64 };

	for (u32 i = 0; i < 3; i++) {
		s32 expect = MIN(MAX(want[i], 0), 255);
		s32 got = (pixel >> (i * 8)) & 0xFF;
		if (got - expect > 8 || expect - got > 8)
			return false;
	}

	return true;
}

// Decodes the next frame of the video into a picture.
static bool _video_frame(u32 *rgb)
{
	video_frame_t video;
	if (video_next(&video))
		return false;

	if (!yuv_state)
		yuv_state = _yuv_calibrate() ? 1 : -1;

	if (yuv_state < 0 || vic_resize_begin())
		return false;

	int res = vic_nv12_to_rgb((u32)video.y, (u32)video.uv, video.pitch, video.surface_height,
		video.width, video.height, (u32)rgb, WP_WIDTH, WP_HEIGHT, yuv_coeff, YUV_R_SHIFT);
	res |= vic_resize_end();

	return !res;
}

static void _video_anim(void *params)
{
	if (held || !gui_wallpaper_readable()) {
		if (!held)
			start_ms = get_tmr_ms() - (u64)play * 1000 / fps;
		bgm_video_sync(false, 0);
		return;
	}

	u32 now = get_tmr_ms();

	// The frames need VIC to become pictures. Also pause while covered.
	if (!gui_vic_ready() || (wp_active && _wallpaper_hidden())) {
		start_ms = now - (u64)play * 1000 / fps;
		bgm_video_sync(false, 0);
		return;
	}

	bgm_video_sync(true, now - start_ms);

	u32 due = (u64)(now - start_ms) * fps / 1000;
	if (due <= play)
		return;

	// Every frame is decoded, so a late one is caught up with a step at a time.
	// Far behind, the schedule is given up.
	if (due > play + 8)
		start_ms = now - (u64)(play + 1) * 1000 / fps;
	play++;

	u32 *frame = wp_rgb[wp_back];

	if (!_video_frame(frame)) {
		// The last good picture stays.
		lv_task_del(anim_task);
		anim_task = NULL;
		bgm_video_stop();
		video_close();
		return;
	}

	wp_back ^= 1;
	wp_dsc.data = (u8 *)frame;

	if (!gui_wallpaper_layer(wp_dsc.data))
		lv_obj_invalidate(lv_scr_act());
}

/*
 * A file that fits is held whole at WP_FILE_ADDR. A larger one is read as it
 * plays, and that memory caches chunks of it for the picture and the audio.
 */
#define WP_CHUNK_SZ SZ_1M
#define WP_CHUNKS   16

static bool streaming;
static u32 sd_blocks;
static struct {
	u64 offset;
	u32 length; // 0 if unused.
	u32 used;
} chunks[WP_CHUNKS];
static u32 chunk_clock;

void gui_wallpaper_sd_block(bool block)
{
	sd_blocks += block ? 1 : -1;
}

bool gui_wallpaper_readable()
{
	return !streaming || (!sd_blocks && sd_get_card_initialized());
}

static int _chunk_load(u64 offset)
{
	u32 slot = 0;
	for (u32 i = 1; i < WP_CHUNKS; i++)
		if (chunks[i].used < chunks[slot].used)
			slot = i;

	if (!gui_wallpaper_readable())
		return -1;

	bool mounted = sd_get_card_mounted();
	if (sd_mount())
		return -1;

	UINT done = 0;
	chunks[slot].length = 0;
	if (f_open(&wp_fp, n_cfg.wallpaper_path, FA_READ) == FR_OK) {
		if (f_lseek(&wp_fp, offset) == FR_OK &&
			f_read(&wp_fp, (u8 *)WP_FILE_ADDR + slot * WP_CHUNK_SZ, WP_CHUNK_SZ, &done) == FR_OK) {
			chunks[slot].offset = offset;
			chunks[slot].length = done;
		}
		f_close(&wp_fp);
	}

	if (!mounted)
		sd_unmount();

	return chunks[slot].length ? (int)slot : -1;
}

static int _stream_read(void *buf, uint64_t offset, uint32_t len)
{
	u64 base = offset & ~(u64)(WP_CHUNK_SZ - 1);
	u32 skip = offset - base;

	int slot = -1;
	for (u32 i = 0; i < WP_CHUNKS && slot < 0; i++)
		if (chunks[i].length && chunks[i].offset == base)
			slot = i;

	if (slot < 0)
		slot = _chunk_load(base);
	if (slot < 0 || skip >= chunks[slot].length)
		return -1;

	chunks[slot].used = ++chunk_clock;

	// Short reads are fine, FFmpeg asks again for the rest.
	len = MIN(len, chunks[slot].length - skip);
	memcpy(buf, (u8 *)WP_FILE_ADDR + slot * WP_CHUNK_SZ + skip, len);

	return len;
}

static bool _open_file(const char *path)
{
	if (f_open(&wp_fp, path, FA_READ) != FR_OK)
		return false;

	u64 length = f_size(&wp_fp);
	bool whole = length <= WP_FILE_SZ;
	bool ok = length > 32;

	UINT done = 0;
	if (ok && whole)
		ok = f_read(&wp_fp, (u8 *)WP_FILE_ADDR, length, &done) == FR_OK && done == length;
	f_close(&wp_fp);

	if (!ok)
		return false;

	if (whole)
		return !video_open((u8 *)WP_FILE_ADDR, length, &fps);

	streaming = true;
	return !video_open_stream(_stream_read, length, &fps);
}

static void _video_init()
{
	if (!n_cfg.wallpaper_path[0])
		return;

	bool mounted = sd_get_card_mounted();
	if (sd_mount())
		return;

	bool open = _open_file(n_cfg.wallpaper_path);

	if (!mounted)
		sd_unmount();

	if (!open)
		return;

	play = 0;

	wp_rgb[0] = (u32 *)WP_RGB_ADDR;
	wp_rgb[1] = (u32 *)(WP_RGB_ADDR + WP_WIDTH * WP_HEIGHT * 4);
	gui_vic_prepare();
	if (!_video_frame(wp_rgb[0])) {
		video_close();
		return;
	}
	wp_back = 1;
	_show((u8 *)wp_rgb[0]);

	u32 rate, length_ms;
	if (!video_audio_open(fps, &rate, &length_ms))
		bgm_video_start(rate, length_ms);

	start_ms = get_tmr_ms();
	anim_task = lv_task_create(_video_anim, 5, LV_TASK_PRIO_MID, NULL);
}

void wallpaper_init()
{
	_video_init();
}

bool wallpaper_active()
{
	return wp_active;
}
