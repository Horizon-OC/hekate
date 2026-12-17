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

#ifndef _GM20B_CE_H_
#define _GM20B_CE_H_

#include <gpu/gm20b.h>

/* Queues a pitch linear copy of height lines of width bytes */
int gm20b_ce_copy(gm20b_channel_t *ch, void *dst, u32 dst_pitch,
	const void *src, u32 src_pitch, u32 width, u32 height);

#endif
