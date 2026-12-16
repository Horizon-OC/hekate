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
	uint32_t index; // Frame number in the file.
} video_frame_t;

// fps is in thousandths of a frame per second.

// Returns the bytes read, or -1.
typedef int (*video_read_t)(void *buf, uint64_t offset, uint32_t len);

int video_open(const uint8_t *data, uint32_t size, uint32_t *fps);

// Same, for a file that isn't in memory.
int video_open_stream(video_read_t read, uint64_t size, uint32_t *fps);

int video_next(video_frame_t *out);

// Frames in the open video, 0 if unknown.
uint32_t video_frames(void);

// Goes to the keyframe at or before the given frame.
int video_seek(uint32_t frame);

void video_close(void);

// The audio track of the open video, as interleaved stereo s16.
// length_ms is how long one loop of the picture takes at the given fps.
int video_audio_open(uint32_t fps, uint32_t *rate, uint32_t *length_ms);

// Returns the frames written, 0 at the end.
uint32_t video_audio_read(int16_t *out, uint32_t max);

// The next read starts at this point of the track.
int video_audio_seek(uint64_t ms);

void video_audio_close(void);

#endif
