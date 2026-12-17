/*
 * GM20B (Tegra X1/X1+ GPU) driver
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

#ifndef _GM20B_H_
#define _GM20B_H_

#include <utils/types.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GM20B_CHANNELS_MAX 4
#define GM20B_INFLIGHT_MAX 64

// uncompressed memory kinds
#define GM20B_KIND_PITCH      0x00
#define GM20B_KIND_Z16        0x01
#define GM20B_KIND_Z24S8      0x11
#define GM20B_KIND_ZF32       0x7B
#define GM20B_KIND_ZF32_X24S8 0xC3
#define GM20B_KIND_GENERIC    0xFE // Block linear color.

// Pushbuffer method header
#define GM20B_MTHD(subc, mthd, count) (0x20000000u | ((count) << 16) | ((subc) << 13) | ((mthd) >> 2))

enum
{
	GM20B_OK = 0,
	GM20B_ERR_PMIC,
	GM20B_ERR_RAIL_BUSY,
	GM20B_ERR_RAIL,
	GM20B_ERR_CLAMP,
	GM20B_ERR_ID,
	GM20B_ERR_PLL,
	GM20B_ERR_NOT_READY,
	GM20B_ERR_PARAM,
	GM20B_ERR_NO_CHANNEL,
	GM20B_ERR_RUNLIST,
	GM20B_ERR_PREEMPT,
	GM20B_ERR_TIMEOUT,
	GM20B_ERR_FW,
	GM20B_ERR_ACR,
	GM20B_ERR_FECS,
	GM20B_ERR_GR,
	GM20B_ERR_FAULT,
};

typedef struct _gm20b_channel_t
{
	u32  id;
	u32  gp_put;
	u32  seq;     // Fence of the last submission.
	u32 *pb;      // Pushbuffer ring.
	u32  pb_put;  // In words.
	u32  open;    // Not bool
	u32  bound;
	struct
	{
		u32 pb_end;
		u32 gp_end;
	} slots[GM20B_INFLIGHT_MAX];
	// Engine state owned by the channel, released on close.
	void *engine_mem[5];
	int (*engine_release)(struct _gm20b_channel_t *ch);
} gm20b_channel_t;

// Don't fetch these until everything before them has been processed
#define GM20B_CMD_NO_PREFETCH BIT(0)

// Commands that are already in GPU memory.
typedef struct _gm20b_cmd_t
{
	u32 va;
	u32 words;
	u32 flags;
} gm20b_cmd_t;

// Note: locks the MC's VPR and GPU carveouts to the HOS layout until reboot.
//       Maybe linux4switch will work, but don't rely on it
int  gm20b_init();
void gm20b_deinit();
u32  gm20b_get_id();
u32  gm20b_get_clock_khz(); // 0 if the GPU is off
u32  gm20b_get_mv();
// Sets the closest step of the DVFS table, and the voltage it needs. The GPU must be idle.
int  gm20b_set_clock(u32 khz);
// Adjusts the voltage to the temperature. Call every now and then
void gm20b_dvfs_update(int temp_c);
u32  gm20b_get_load(); // In 0.1% steps, averaged since the last call
const char *gm20b_strerror(int err);

/*
 * PITCH LINEAR uncached memory
 * Everything is freed by gm20b_deinit()
 */
void *gm20b_mem_alloc(u32 size);
void *gm20b_mem_alloc_aligned(u32 size, u32 align);
void  gm20b_mem_free(void *ptr);
u32   gm20b_mem_va(const void *ptr);
u32   gm20b_mem_valid(const void *ptr, u32 size);
u32   gm20b_mem_free_size();

// Physical address of the page directory
u32   gm20b_mem_pdb();

// Writes back the GPU's L2,
void  gm20b_mem_flush();

// Address space for mapping memory again, in 4kb pages
u32  gm20b_va_alloc(u32 size, u32 align);
void gm20b_va_free(u32 va);
int  gm20b_va_map(u32 va, const void *mem, u32 size, u32 kind);
// Same, for uncached DRAM outside of the heap.
int   gm20b_va_map_phys(u32 va, const void *mem, u32 size, u32 kind);
int  gm20b_va_unmap(u32 va, u32 size);

int  gm20b_channel_open(gm20b_channel_t *ch);

// instance block
void *gm20b_channel_inst(const gm20b_channel_t *ch);
int  gm20b_channel_close(gm20b_channel_t *ch);

int  gm20b_channel_submit(gm20b_channel_t *ch, const u32 *words, u32 count);
int  gm20b_channel_submit_cmds(gm20b_channel_t *ch, const gm20b_cmd_t *cmds, u32 count);
u32  gm20b_channel_done(const gm20b_channel_t *ch, u32 seq);
int  gm20b_channel_wait_fence(gm20b_channel_t *ch, u32 seq, u32 timeout_us);
// Waits for everything submitted
int  gm20b_channel_wait(gm20b_channel_t *ch, u32 timeout_us);
// Submits a fence
int  gm20b_channel_nop(gm20b_channel_t *ch);

// Writes a description of the FIFO and fault state
void gm20b_get_diag(const gm20b_channel_t *ch, char *buf);

#ifdef __cplusplus
}
#endif

#endif
