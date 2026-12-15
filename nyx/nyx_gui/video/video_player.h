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

#ifndef _VIDEO_PLAYER_H_
#define _VIDEO_PLAYER_H_

#include <stdint.h>

typedef struct _video_frame_t
{
	const uint8_t *y;
	const uint8_t *uv;
	uint32_t width;
	uint32_t height;
	uint32_t pitch;
	uint32_t surface_height;
} video_frame_t;

int video_open(const uint8_t *data, uint32_t size, uint32_t *fps);

int video_next(video_frame_t *out);

void video_close(void);

#endif
