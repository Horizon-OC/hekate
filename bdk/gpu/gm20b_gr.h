/*
 * GM20B graphics engine firmware bring-up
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

#ifndef _GM20B_GR_H_
#define _GM20B_GR_H_

#include <utils/types.h>

#include "gm20b.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _gm20b_gr_info_t
{
	u32 ctx_size;
	u32 zcull_size;
	u32 pm_size;
} gm20b_gr_info_t;

/* authenticates signed fecs microcode and does other hwinit */
int gm20b_gr_init(gm20b_gr_info_t *info);

// gives channel a gfx context
int gm20b_gr_channel_init(gm20b_channel_t *ch);

u32 gm20b_gr_tpcs();

// Writes a description of the GR and FECS state. buf must be at least 320 bytes
void gm20b_gr_get_diag(char *buf);

#ifdef __cplusplus
}
#endif

#endif
