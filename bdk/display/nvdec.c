/*
 * NVDEC falcon boot for Tegra X1.
 *
 * Copyright (c) 2015, NVIDIA Corporation.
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

#include "nvdec.h"
#include <soc/clock.h>
#include <soc/pmc.h>
#include <soc/t210.h>
#include <soc/timer.h>

#ifdef NYX_CPU0_IMAGE
void cpu0_dcache_clean(u32 start, u32 len);
#else
#include <soc/bpmp.h>
#endif

#define THI_METHOD0         0x40
#define THI_METHOD1         0x44
#define FALCON_IRQMSET      0x1010
#define FALCON_IRQDEST      0x101C
#define FALCON_ITFEN        0x1048
#define  ITFEN_CTXEN        BIT(0)
#define  ITFEN_MTHDEN       BIT(1)
#define FALCON_IDLESTATE    0x104C
#define FALCON_CPUCTL       0x1100
#define  CPUCTL_STARTCPU    BIT(1)
#define  CPUCTL_HALTED      BIT(4)
#define FALCON_BOOTVEC      0x1104
#define FALCON_DMACTL       0x110C
#define  DMACTL_SCRUBBING   (BIT(1) | BIT(2))
#define FALCON_DMATRFBASE   0x1110
#define FALCON_DMATRFMOFFS  0x1114
#define FALCON_DMATRFCMD    0x1118
#define  DMATRFCMD_FULL     BIT(0)
#define  DMATRFCMD_IDLE     BIT(1)
#define  DMATRFCMD_IMEM     BIT(4)
#define  DMATRFCMD_SIZE_256B (6 << 8)
#define  DMATRFCMD_DMACTX(n) ((n) << 12)
#define FALCON_DMATRFFBOFFS 0x111C

#define PMC_REMOVE_CLAMPING 0x34

#define FW_MAGIC 0x10DE

typedef struct _fw_bin_hdr_t
{
	u32 magic;
	u32 version;
	u32 size;
	u32 os_hdr_offset;
	u32 os_data_offset;
	u32 os_size;
} fw_bin_hdr_t;

typedef struct _fw_os_hdr_t
{
	u32 code_offset;
	u32 code_size;
	u32 data_offset;
	u32 data_size;
} fw_os_hdr_t;

static bool nvdec_powered;

// Waits for (reg & mask) == value.
static bool _wait(u32 reg, u32 mask, u32 value)
{
	u32 start = get_tmr_us();

	while ((NVDEC(reg) & mask) != value)
		if (get_tmr_us() - start > 100000)
			return false;

	return true;
}

static bool _copy(u32 src_offset, u32 size, u32 cmd)
{
	for (u32 offset = 0; offset < size; offset += 256)
	{
		if (!_wait(FALCON_DMATRFCMD, DMATRFCMD_FULL, 0))
			return false;

		NVDEC(FALCON_DMATRFMOFFS)  = offset;
		NVDEC(FALCON_DMATRFFBOFFS) = src_offset + offset;
		NVDEC(FALCON_DMATRFCMD)    = cmd | DMATRFCMD_SIZE_256B | DMATRFCMD_DMACTX(1);
	}

	return true;
}

nvdec_res_t nvdec_init(const u8 *fw, u32 size)
{
	const fw_bin_hdr_t *bin = (const fw_bin_hdr_t *)fw;

	if (((u32)(uptr)fw & 0xFF) || size < sizeof(*bin) || bin->magic != FW_MAGIC || bin->version != 1 ||
		bin->size > size || bin->os_hdr_offset > size - sizeof(fw_os_hdr_t) || bin->os_data_offset >= size ||
		(bin->os_data_offset & 0xFF))
		return NVDEC_ERR_FW;

	const fw_os_hdr_t *os = (const fw_os_hdr_t *)(fw + bin->os_hdr_offset);
	u32 data_size = size - bin->os_data_offset;

	if (os->code_offset > data_size || os->code_size > data_size - os->code_offset ||
		os->data_offset > data_size || os->data_size > data_size - os->data_offset)
		return NVDEC_ERR_FW;

#ifdef NYX_CPU0_IMAGE
	cpu0_dcache_clean((u32)(uptr)fw, size);
#else
	bpmp_mmu_maintenance(BPMP_MMU_MAINT_CLEAN_WAY, false);
#endif

	// Power the partition up with the engine held in reset.
	clock_disable_nvdec();
	if (pmc_domain_pwrgate_set(POWER_RAIL_NVDEC, ENABLE))
		return NVDEC_ERR_POWER;
	nvdec_powered = true;
	usleep(10);
	PMC(PMC_REMOVE_CLAMPING) = BIT(POWER_RAIL_NVDEC);
	usleep(10);
	clock_enable_nvdec();
	usleep(20);

	if (!_wait(FALCON_DMACTL, DMACTL_SCRUBBING, 0))
		return NVDEC_ERR_SCRUB;

	NVDEC(FALCON_DMACTL)     = 0;
	NVDEC(FALCON_DMATRFBASE) = (u32)(uptr)(fw + bin->os_data_offset) >> 8;

	if (!_copy(os->data_offset, os->data_size, 0) ||
		!_copy(os->code_offset, os->code_size, DMATRFCMD_IMEM) ||
		!_wait(FALCON_DMATRFCMD, DMATRFCMD_IDLE, DMATRFCMD_IDLE))
		return NVDEC_ERR_DMA;

	NVDEC(FALCON_IRQMSET) = 0xFFF2; // EXT, SWGEN1/0, EXTERR, HALT, WDTMR.
	NVDEC(FALCON_IRQDEST) = 0xFFF0;
	NVDEC(FALCON_ITFEN)   = ITFEN_MTHDEN | ITFEN_CTXEN;
	NVDEC(FALCON_BOOTVEC) = 0;
	NVDEC(FALCON_CPUCTL)  = CPUCTL_STARTCPU;

	if (!_wait(FALCON_IDLESTATE, 0xFFFFFFFF, 0) || (NVDEC(FALCON_CPUCTL) & CPUCTL_HALTED))
		return NVDEC_ERR_BOOT;

	return NVDEC_OK;
}

void nvdec_method(u32 method, u32 data)
{
	NVDEC(THI_METHOD0) = method >> 2;
	NVDEC(THI_METHOD1) = data;
}

void nvdec_end()
{
	if (!nvdec_powered)
		return;

	clock_disable_nvdec();
	pmc_domain_pwrgate_set(POWER_RAIL_NVDEC, DISABLE);
	nvdec_powered = false;
}

u32 nvdec_cpuctl()
{
	return nvdec_powered ? NVDEC(FALCON_CPUCTL) : 0;
}

u32 nvdec_idlestate()
{
	return nvdec_powered ? NVDEC(FALCON_IDLESTATE) : 0;
}
