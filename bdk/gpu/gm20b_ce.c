/*
 * GM20B copy engine
 *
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

#include <bdk.h>

#include "gm20b_ce.h"

// MAXWELL_DMA_COPY_A.
#define CE_CLASS                  0xB0B5
#define CE_SUBC                   4

#define CE_SET_OBJECT             0x000
#define CE_LAUNCH_DMA             0x300
#define  LAUNCH_NON_PIPELINED     (2 << 0)
#define  LAUNCH_FLUSH             BIT(2)
#define  LAUNCH_SRC_PITCH         BIT(7)
#define  LAUNCH_DST_PITCH         BIT(8)
#define  LAUNCH_MULTI_LINE        BIT(9)
#define CE_OFFSET_IN_UPPER        0x400

int gm20b_ce_copy(gm20b_channel_t *ch, void *dst, u32 dst_pitch, const void *src, u32 src_pitch, u32 width, u32 height) {
	/* validate inputs */
	if(!width || !height || width > dst_pitch || width > src_pitch) {
		return GM20B_ERR_PARAM;
	}

	if (!gm20b_mem_valid(dst, dst_pitch * (height - 1) + width) || !gm20b_mem_valid(src, src_pitch * (height - 1) + width)) {
		return GM20B_ERR_PARAM;
	}

	const u32 words[] = {
		GM20B_MTHD(CE_SUBC, CE_SET_OBJECT, 1), CE_CLASS,
		GM20B_MTHD(CE_SUBC, CE_OFFSET_IN_UPPER, 8),
			0, gm20b_mem_va(src),
			0, gm20b_mem_va(dst),
			src_pitch, dst_pitch, width, height,
		GM20B_MTHD(CE_SUBC, CE_LAUNCH_DMA, 1),
			LAUNCH_NON_PIPELINED | LAUNCH_FLUSH |
			LAUNCH_SRC_PITCH | LAUNCH_DST_PITCH | LAUNCH_MULTI_LINE,
	};

	return gm20b_channel_submit(ch, words, ARRAY_SIZE(words));
}
