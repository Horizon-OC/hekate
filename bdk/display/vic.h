/*
 * VIC driver for Tegra X1
 *
 * Copyright (c) 2018-2019 CTCaer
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

#ifndef _VIC_H_
#define _VIC_H_

#include <utils/types.h>

#define VIC_THI_SLCG_OVERRIDE_LOW_A 0x8C

typedef enum _vic_rotation_t
{
	VIC_ROTATION_0   = 0,
	VIC_ROTATION_90  = 1,
	VIC_ROTATION_180 = 2,
	VIC_ROTATION_270 = 3,
} vic_rotation_t;

typedef enum _vic_pix_format_t
{
	VIC_PIX_FORMAT_L8       =  1, //  8-bit LUT.
	VIC_PIX_FORMAT_X1B5G5R5 = 21, // 16-bit XBGR.
	VIC_PIX_FORMAT_B5G5R5X1 = 23, // 16-bit BGRX.

	VIC_PIX_FORMAT_A8B8G8R8 = 31, // 32-bit ABGR.
	VIC_PIX_FORMAT_A8R8G8B8 = 32, // 32-bit ARGB.
	VIC_PIX_FORMAT_B8G8R8A8 = 33, // 32-bit BGRA.
	VIC_PIX_FORMAT_R8G8B8A8 = 34, // 32-bit RGBA.

	VIC_PIX_FORMAT_X8B8G8R8 = 35, // 32-bit XBGR.
	VIC_PIX_FORMAT_X8R8G8B8 = 36, // 32-bit XRGB.
	VIC_PIX_FORMAT_B8G8R8X8 = 37, // 32-bit BGRX.
	VIC_PIX_FORMAT_R8G8B8X8 = 38, // 32-bit RGBX.
} vic_pix_format_t;

typedef struct _vic_surface_t
{
	u32 src_buf;
	u32 dst_buf;
	u32 width;
	u32 height;
	u32 pix_fmt;
	u32 rotation;
} vic_surface_t;

void vic_set_surface(const vic_surface_t *sfc);
void vic_set_target(u32 dst_buf);
void vic_set_sources(u32 ui_buf, u32 bg_buf, u32 bg_w, u32 bg_h);
int  vic_wait_idle();
int  vic_compose();
#define VIC_FILTER_WORDS (520 * 4) // Size of a filter coefficient table.

int  vic_resize_begin();
int  vic_resize(u32 src, u32 src_w, u32 src_h, u32 dst, u32 dst_w, u32 dst_h, u32 filter);
int  vic_nv12_to_rgb_rect(u32 y, u32 uv, u32 pitch, u32 surface_h, u32 src_w, u32 src_h, u32 dst, u32 dst_w, u32 dst_h,
	u32 rect_x, u32 rect_y, u32 rect_w, u32 rect_h, const s32 coeff[3][4], u32 r_shift);
int  vic_blit(u32 src, u32 src_w, u32 src_h, u32 dst, u32 dst_w, u32 dst_h, u32 x, u32 y, u32 w, u32 h);
int  vic_yuv_to_rgb(u32 y, u32 u, u32 v, u32 chroma_pitch, u32 dst, u32 width, u32 height, const s32 coeff[3][4], u32 r_shift);
// NV12 in block linear layout with 2 GOBs per block, scaled to dst_w x dst_h.
int  vic_nv12_to_rgb(u32 y, u32 uv, u32 pitch, u32 surface_h, u32 src_w, u32 src_h, u32 dst, u32 dst_w, u32 dst_h,
	const s32 coeff[3][4], u32 r_shift);
int  vic_resize_end();
int  vic_wait_idle_poll(void (*service)(void));
int  vic_compose_poll(void (*service)(void));
int  vic_init();
void vic_end();

#endif
