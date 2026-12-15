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

#ifndef _NVDEC_H_
#define _NVDEC_H_

#include <utils/types.h>

typedef enum _nvdec_res_t
{
	NVDEC_OK = 0,
	NVDEC_ERR_FW,    // Not a falcon image.
	NVDEC_ERR_POWER,
	NVDEC_ERR_SCRUB, // Falcon memories never got ready.
	NVDEC_ERR_DMA,
	NVDEC_ERR_BOOT,  // Falcon did not go idle, or halted.
} nvdec_res_t;

// fw is the whole nvdec.bin, 256 byte aligned. It must stay valid until nvdec_end.
nvdec_res_t nvdec_init(const u8 *fw, u32 size);
void nvdec_end();

// Sends a class method to the running firmware.
void nvdec_method(u32 method, u32 data);

u32 nvdec_cpuctl();
u32 nvdec_idlestate();

#endif
