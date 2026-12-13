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

#ifndef CPU1_H
#define CPU1_H

#include <utils/types.h>

#define CPU1_FRAME_W     1280
#define CPU1_FRAME_H     720
#define CPU1_FRAME_SZ    (CPU1_FRAME_W * CPU1_FRAME_H * 4)
#define CPU1_FRAME_SLOTS 4

bool cpu1_decoder_start(const u8 *ivf, u32 size);

void cpu1_decoder_stop();

u32 cpu1_decoder_frames();

bool cpu1_decoder_failed();

const u8 *cpu1_decoder_frame(u32 seq);

void cpu1_decoder_release(u32 seq);

#endif
