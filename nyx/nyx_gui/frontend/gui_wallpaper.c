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
#include "gui_frost.h"
#include <libs/fatfs/ff.h>
#include "cpu1.h"
#include "../video/video_player.h"

/*
 * Kinds of wallpaper:
 *  .nxv: raw NV12 frames streamed from the card (tools/make_wallpaper.py).
 *  .ivf with AV1: decoded on CPU1 by dav1d.
 *  Anything else: decoded on NVDEC through FFmpeg.
 * All but .nxv are held in memory.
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

static void _wallpaper_anim(void *params)
{
	if (held)
		return;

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

/*
 * VIC's color matrix. How it scales the coefficients and the offsets, and which
 * plane and color each row and column mean, is measured on flat test images.
 */
#define YUV_R_SHIFT 8

static s32 yuv_coeff[3][4];
static s32 yuv_state; // 0 not tried yet, 1 works, -1 failed.
static bool yuv_nv12; // NVDEC's frames. VIC needs its own matrix for them.

// Converts a flat 1280x64 image and returns a pixel of it.
static bool _yuv_probe(const s32 coeff[3][4], u8 y, u8 u, u8 v, u32 *pixel)
{
	u8 *src = (u8 *)WP_BACKDROP_ADDR;
	vu32 *dst = (vu32 *)(WP_BACKDROP_ADDR + 0x40000);

	memset(src, y, 1280 * 64);
	if (yuv_nv12) {
		// Flat colors look the same in block linear, U and V still alternate.
		for (u32 i = 0; i < 1280 * 32; i += 2) {
			src[0x20000 + i] = u;
			src[0x20000 + i + 1] = v;
		}
	} else {
		memset(src + 0x20000, u, 768 * 32);
		memset(src + 0x30000, v, 768 * 32);
	}
	dst[32 * 1280 + 640] = 0x00ABCDEF;
	__asm__ volatile("dsb sy" ::: "memory");

	if (vic_resize_begin())
		return false;
	int res = yuv_nv12 ?
		vic_nv12_to_rgb((u32)src, (u32)src + 0x20000, 1280, 64, 1280, 64, (u32)dst, 1280, 64, coeff, YUV_R_SHIFT) :
		vic_yuv_to_rgb((u32)src, (u32)src + 0x20000, (u32)src + 0x30000, 768, (u32)dst, 1280, 64, coeff, YUV_R_SHIFT);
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

static bool _yuv_to_rgb(const u8 *yuv, u32 *rgb)
{
	if (!yuv_state)
		yuv_state = _yuv_calibrate() ? 1 : -1;

	if (yuv_state < 0 || vic_resize_begin())
		return false;

	int res = vic_yuv_to_rgb((u32)yuv, (u32)yuv + CPU1_U_OFFSET, (u32)yuv + CPU1_V_OFFSET, CPU1_CHROMA_PITCH,
		(u32)rgb, WP_WIDTH, WP_HEIGHT, yuv_coeff, YUV_R_SHIFT);
	res |= vic_resize_end();

	return !res;
}

static void _av1_anim(void *params)
{
	if (held)
		return;

	u32 now = get_tmr_ms();

	// The frames need VIC to become pictures.
	if (!gui_vic_ready()) {
		start_ms = now;
		return;
	}

	u32 head = cpu1_decoder_frames();
	u32 next = play_base + (u64)(now - start_ms) * fps / 1000;

	if (next >= head) {
		// Keep the schedule, so a late frame is shown as soon as it arrives.
		// Only give it up when far behind.
		if (next >= head + 8) {
			play_base = head - 1;
			start_ms = now;
		}
		next = head - 1;
	}

	if (next == play) {
		gui_wallpaper_sync();
		cpu1_decoder_release(play);
		return;
	}
	u32 prev = play;
	play = next;

	u32 *frame = wp_rgb[wp_back];
	if (!_yuv_to_rgb(cpu1_decoder_frame(play), frame)) {
		cpu1_decoder_release(prev);
		return;
	}
	wp_back ^= 1;
	wp_dsc.data = (u8 *)frame;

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

static void _av1_init(u32 size);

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
	if (held)
		return;

	u32 now = get_tmr_ms();

	// The frames need VIC to become pictures. Also pause while covered.
	if (!gui_vic_ready() || (wp_active && _wallpaper_hidden())) {
		start_ms = now - (u64)play * 1000 / fps;
		return;
	}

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
		video_close();
		return;
	}

	wp_back ^= 1;
	wp_dsc.data = (u8 *)frame;

	if (!gui_wallpaper_layer(wp_dsc.data))
		lv_obj_invalidate(lv_scr_act());
}

// The whole file, at WP_FILE_ADDR. Returns its size, 0 if it cannot be used.
static u32 _read_whole(const char *path)
{
	u32 size = 0;
	UINT done = 0;

	if (f_open(&wp_fp, path, FA_READ) != FR_OK)
		return 0;

	u32 length = f_size(&wp_fp);
	if (length > 32 && length <= WP_FILE_SZ &&
		f_read(&wp_fp, (u8 *)WP_FILE_ADDR, length, &done) == FR_OK && done == length)
		size = length;
	f_close(&wp_fp);

	return size;
}

static void _video_init()
{
	static const char *paths[] = {
		WP_AV1_PATH, "bootloader/res/wallpaper.mp4", "bootloader/res/wallpaper.mkv",
		"bootloader/res/wallpaper.webm", "bootloader/res/wallpaper.mov", "bootloader/res/wallpaper.avi",
	};

	bool mounted = sd_get_card_mounted();
	if (sd_mount())
		return;

	u32 size = 0;
	for (u32 i = 0; !size && i < ARRAY_SIZE(paths); i++)
		size = _read_whole(paths[i]);

	u8 *file = (u8 *)WP_FILE_ADDR;
	bool av1 = size && !memcmp(file, "DKIF", 4) && !memcmp(file + 8, "AV01", 4);

	if (av1)
		_av1_init(size);

	bool open = size && !av1 && !video_open(file, size, &fps);

	if (!mounted)
		sd_unmount();

	if (!open)
		return;

	play = 0;
	wp_av1 = true;
	yuv_nv12 = true;

	wp_rgb[0] = (u32 *)WP_RGB_ADDR;
	wp_rgb[1] = (u32 *)(WP_RGB_ADDR + WP_WIDTH * WP_HEIGHT * 4);
	gui_vic_prepare();
	if (!_video_frame(wp_rgb[0])) {
		video_close();
		return;
	}
	wp_back = 1;
	_show((u8 *)wp_rgb[0]);

	start_ms = get_tmr_ms();
	anim_task = lv_task_create(_video_anim, 5, LV_TASK_PRIO_MID, NULL);
}

static void _av1_init(u32 size)
{
	u8 *file = (u8 *)WP_FILE_ADDR;

	if (!(fps = _ivf_fps(file)) || !cpu1_decoder_start(file, size))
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

	wp_rgb[0] = (u32 *)WP_RGB_ADDR;
	wp_rgb[1] = (u32 *)(WP_RGB_ADDR + WP_WIDTH * WP_HEIGHT * 4);
	gui_vic_prepare();
	if (!_yuv_to_rgb(cpu1_decoder_frame(0), wp_rgb[0]))
		memset(wp_rgb[0], 0, WP_WIDTH * WP_HEIGHT * 4);
	wp_back = 1;
	_show((u8 *)wp_rgb[0]);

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
		_video_init();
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

	wp_rgb[0] = (u32 *)WP_FRAMES_ADDR;
	wp_rgb[1] = (u32 *)(WP_FRAMES_ADDR + WP_WIDTH * WP_HEIGHT * 4);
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
	// The memory of the decoded wallpapers is not shared with the BIS cache.
	if (wp_av1 || !anim_task)
		return;

	loaded = play = play_base = 0;
	start_ms = get_tmr_ms();

	if (!load_task)
		load_task = lv_task_create(_wallpaper_load, 5, LV_TASK_PRIO_LOW, NULL);
}
