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

#include <string.h>

#include <bdk.h>

#include "gm20b.h"
#include "gpu_regs.h"

#ifdef NYX_CPU0_IMAGE
void cpu0_dfll_i2c_hold(bool hold);
#else
static void cpu0_dfll_i2c_hold(bool hold) {}
#endif

#define ERISTA_GPU_UV           925000
#define ERISTA_MAX_KHZ          768000
// Boot voltage
#define MARIKO_GPU_UV           800000

#define CAR_PLLP_OUTC          0x67C
#define  PLLP_OUT5_RSTN_CLR    BIT(16)
#define  PLLP_OUT5_CLKEN       BIT(17)
#define  PLLP_OUT5_204MHZ      (2u << 24) // 408MHz * 2 / (n + 2).
#define  PLLP_OUT5_MASK        0xFF030000u

#define GPU_DEFAULT_KHZ        307200
#define GPU_STEP_KHZ           76800

// PMU idle counters
#define PMU_IDLE_MASK(i)       (0x10A504 + (i) * 0x10)
#define PMU_IDLE_COUNT(i)      (0x10A508 + (i) * 0x10)
#define PMU_IDLE_CTRL(i)       (0x10A50C + (i) * 0x10)
#define PMU_SLOT_BUSY          0
#define PMU_SLOT_CLK           7

#define PMC_GPU_RG_CNTRL       0x2D4
#define  GPU_RG_CLAMP          BIT(0)

// driver structs
#define OFS_PGD                0x00000
#define OFS_RUNLIST            0x50000
#define OFS_USERD(ch)          (0x51000 + (ch) * 0x200)
#define OFS_MMU_WR             0x52000
#define OFS_MMU_RD             0x53000
#define OFS_BAR1_INST          0x54000
#define OFS_FENCE(ch)          (0x55000 + (ch) * 0x100)
#define OFS_INST(ch)           (0x60000 + (ch) * 0x4000)
#define OFS_GPFIFO(ch)         (0x61000 + (ch) * 0x4000)
#define OFS_PGT                0x100000
#define OFS_HEAP               0x200000

#define HEAP_PAGES             ((GPU_MEM_SZ - OFS_HEAP) >> 12)
#define PAGE_CONT              0xFFFF

// low enough for USERD to be reachable through BAR1, which is 16MB.
#define GPU_VA_BASE            0x100000

// every page is 128mb
#define PDE_COUNT              4
#define PGT_SZ                 0x40000
#define VA_ALLOC_BASE          0x08000000
#define VA_ALLOC_END           (PDE_COUNT << 27)
#define VA_RANGES_MAX          512

#define PB_RING_WORDS          (0x40000 / 4)
#define FENCE_WORDS            5
#define GPFIFO_ENTRIES_LOG2    9
#define GPFIFO_ENTRIES         (1u << GPFIFO_ENTRIES_LOG2)

// volatile system memory
#define PTE_HI_SYSMEM          7

#define _phys(ofs)             (GPU_MEM_ADDR + (ofs))
#define _mem(ofs)              ((vu32 *)_phys(ofs))
#define _va(ofs)               (GPU_VA_BASE + (ofs))
#define _sync()                __asm__ volatile("dsb sy" ::: "memory")

typedef struct _gm20b_rail_t
{
	bool mariko;
	bool enabled;
	u8 addr;
	u8 enable_reg;
	u8 enable_mask;
	u8 saved_enable;
	u8 saved_volt;
	u8 saved_gpio;
	u8 saved_ame;
} gm20b_rail_t;

static struct
{
	bool powered;
	bool ready;
	u32  id;
	u32  saved_pllp_outc;
	u32  runlist;
	u32  engine;
	u32  bound; // Bitmask of channels on the runlist
	u32  used;  // Bitmask of open channels
	u16  pages[HEAP_PAGES]; // Length at the start of an allocation, 0 if free
	struct
	{
		u32 va;
		u32 size;
	} va[VA_RANGES_MAX]; // Sorted by address
	u32  va_count;
	gm20b_rail_t rail;
	u32  khz;
	u32  uv;
	int  temp;
} gpu;

static bool _wait(u32 reg, u32 mask, u32 val) {
	u32 start = get_tmr_ms();
	while ((GPU(reg) & mask) != val)
		if (get_tmr_ms() - start > 500)
			return false;
	return true;
}

static bool _i2c_read(u8 addr, u8 reg, u8 *val) {
	return !i2c_recv_buf_small(val, 1, I2C_5, addr, reg);
}

static bool _i2c_write(u8 addr, u8 reg, u8 val) {
	return !i2c_send_byte(I2C_5, addr, reg, val);
}

static int _rail_on(gm20b_rail_t *rail) {
	u8 val;

	memset(rail, 0, sizeof(*rail));
	rail->mariko = hw_get_chip_id() == GP_HIDREV_MAJOR_T210B01;

	if (rail->mariko) {
		rail->addr = !(FUSE(FUSE_RESERVED_ODM28_B01) & 1) ? MAX77812_PHASE31_CPU_I2C_ADDR : MAX77812_PHASE211_CPU_I2C_ADDR;
		rail->enable_reg  = MAX77812_REG_EN_CTRL;
		rail->enable_mask = MAX77812_EN_CTRL_EN_M1_MASK;

		if (!_i2c_read(rail->addr, rail->enable_reg, &rail->saved_enable) || !_i2c_read(rail->addr, MAX77812_REG_M1_VOUT, &rail->saved_volt)) {
			return GM20B_ERR_PMIC;
		}

		if (rail->saved_enable & rail->enable_mask) {
			return GM20B_ERR_RAIL_BUSY;
		}

		rail->enabled = true;
		if (!_i2c_write(rail->addr, MAX77812_REG_M1_VOUT, (MARIKO_GPU_UV - 250000) / 5000) || !_i2c_write(rail->addr, rail->enable_reg, rail->saved_enable | rail->enable_mask)) {
			return GM20B_ERR_PMIC;
		}
	} else {
		rail->addr = MAX77621_GPU_I2C_ADDR;
		rail->enable_reg  = MAX77621_REG_VOUT;
		rail->enable_mask = MAX77621_DVC_DVS_ENABLE_MASK;

		if (!_i2c_read(MAX77620_I2C_ADDR, MAX77620_REG_AME_GPIO, &rail->saved_ame) ||
			!_i2c_read(MAX77620_I2C_ADDR, MAX77620_REG_GPIO6, &rail->saved_gpio))
			return GM20B_ERR_PMIC;

		// GPIO6=Regulator EN
		rail->enabled = true;
		max77620_config_gpio(6, true);
		msleep(2);

		u8 code = MAX77621_DVC_DVS_ENABLE_MASK | ((ERISTA_GPU_UV - 606250) / 6250);
		if (!_i2c_write(rail->addr, MAX77621_REG_VOUT, code) || !_i2c_write(rail->addr, MAX77621_REG_VOUT_DVS, code)) {
			return GM20B_ERR_PMIC;
		}
	}

	msleep(5);

	if (!_i2c_read(rail->addr, rail->enable_reg, &val) || !(val & rail->enable_mask)) {
		return GM20B_ERR_RAIL;
	}

	return GM20B_OK;
}

static void _rail_off(gm20b_rail_t *rail) {
	u8 val;

	if (!rail->enabled) {
		return;
	}

	rail->enabled = false;

	if (rail->mariko) {
		if (!_i2c_read(rail->addr, rail->enable_reg, &val)) {
			return;
		}

		_i2c_write(rail->addr, rail->enable_reg, val & ~rail->enable_mask);
		msleep(2);
		_i2c_write(rail->addr, MAX77812_REG_M1_VOUT, rail->saved_volt);
	} else {
		if (_i2c_read(rail->addr, MAX77621_REG_VOUT, &val)) {
			_i2c_write(rail->addr, MAX77621_REG_VOUT, val & ~MAX77621_DVC_DVS_ENABLE_MASK);
		}

		if (_i2c_read(rail->addr, MAX77621_REG_VOUT_DVS, &val)) {
			_i2c_write(rail->addr, MAX77621_REG_VOUT_DVS, val & ~MAX77621_DVC_DVS_ENABLE_MASK);
		}

		_i2c_write(MAX77620_I2C_ADDR, MAX77620_REG_GPIO6, rail->saved_gpio);
		_i2c_write(MAX77620_I2C_ADDR, MAX77620_REG_AME_GPIO, rail->saved_ame);
	}
}

static void _power_off() {
	if (gpu.powered) {
		CLOCK(CLK_RST_CONTROLLER_RST_DEV_X_SET) = BIT(CLK_X_GPU);
		usleep(10);
		PMC(PMC_GPU_RG_CNTRL) = GPU_RG_CLAMP;
		(void)PMC(PMC_GPU_RG_CNTRL);
		usleep(10);
		CLOCK(CLK_RST_CONTROLLER_CLK_ENB_X_CLR) = BIT(CLK_X_GPU) | BIT(CLK_X_PLLG_REF);
		CLOCK(CAR_PLLP_OUTC) = gpu.saved_pllp_outc;
		gpu.powered = false;
	}

	cpu0_dfll_i2c_hold(true);
	_rail_off(&gpu.rail);
	cpu0_dfll_i2c_hold(false);
}

static int _power_on() {
	cpu0_dfll_i2c_hold(true);
	int res = _rail_on(&gpu.rail);
	cpu0_dfll_i2c_hold(false);
	if (res) {
		return res;
	}

	gpu.saved_pllp_outc = CLOCK(CAR_PLLP_OUTC);
	gpu.powered = true;

	CLOCK(CAR_PLLP_OUTC) = (gpu.saved_pllp_outc & ~PLLP_OUT5_MASK) | PLLP_OUT5_204MHZ;
	usleep(2);
	CLOCK(CAR_PLLP_OUTC) |= PLLP_OUT5_CLKEN | PLLP_OUT5_RSTN_CLR;
	CLOCK(CLK_RST_CONTROLLER_CLK_ENB_X_SET) = BIT(CLK_X_GPU) | BIT(CLK_X_PLLG_REF);
	usleep(10);

	CLOCK(CLK_RST_CONTROLLER_RST_DEV_X_SET) = BIT(CLK_X_GPU);
	usleep(10);

	PMC(PMC_GPU_RG_CNTRL) = 0;
	(void)PMC(PMC_GPU_RG_CNTRL);
	usleep(10);
	if (PMC(PMC_GPU_RG_CNTRL) & GPU_RG_CLAMP)
		return GM20B_ERR_CLAMP;

	// The GPU gets VPR and the WPR carveouts from the MC as it gets powered, so they must be set before that
	// FIXME: This may cause issues with booting Linux4Tegra, so look into that
	if (!(MC(MC_SECURITY_CARVEOUT2_CFG0) & SEC_CARVEOUT_CFG_LOCKED))
		mc_config_carveout_hos();

	CLOCK(CLK_RST_CONTROLLER_RST_DEV_X_CLR) = BIT(CLK_X_GPU);
	usleep(20);

	gpu.id = GPU(GPU_MC_BOOT_0);
	if (!gpu.id || gpu.id == 0xFFFFFFFF || (gpu.id >> 16) == 0xBADF)
		return GM20B_ERR_ID;

	return GM20B_OK;
}

static void _units_init() {
	GPU(GPU_MC_ENABLE) = 0xFFFFFFFF;
	(void)GPU(GPU_MC_ENABLE);
	usleep(20);

	GPU(GPU_TRIM_SYS_GPC2CLK_OUT) &= ~0x3F;
	GPU(GPU_MC_ENABLE) &= ~GPU_MC_ENABLE_PRIV_RING_ENABLED_F;
	usleep(30);
	GPU(GPU_MC_ENABLE) |= GPU_MC_ENABLE_PRIV_RING_ENABLED_F;
	GPU(GPU_PRI_RINGMASTER_COMMAND) = 4;
	GPU(GPU_PRI_RINGSTATION_SYS_DECODE_CONFIG) = 2;
	(void)GPU(GPU_PRI_RINGSTATION_SYS_DECODE_CONFIG);

	// Ring timeouts.
	GPU(0x122354) = 0x800;
	GPU(0x128328) = 0x800;
	GPU(0x124320) = 0x800;

	GPU(GPU_BUS_INTR_0) = 0xFFFFFFFF;
}

static void _vcodiv_set(u32 div)
{
	// linear divider operation.
	for (u32 i = 0; i < 2; i++) {
		GPU(GPU_TRIM_SYS_GPC2CLK_OUT) = (GPU(GPU_TRIM_SYS_GPC2CLK_OUT) & ~GPU_TRIM_SYS_GPC2CLK_OUT_VCODIV_MASK) | (div << GPU_TRIM_SYS_GPC2CLK_OUT_VCODIV_SHIFT);
	}

	(void)GPU(GPU_TRIM_SYS_GPC2CLK_OUT);
	usleep(2);
}

static int _pll_set(u32 khz) {
	// 38.4MHz * N / PL / 2
	u32 pl = 1;
	while (2 * khz * pl < 1300000) {
		pl++;
	}

	u32 n = 2 * khz * pl / 38400;

	_vcodiv_set(2);

	GPU(GPU_TRIM_SYS_SEL_VCO)    &= ~GPU_TRIM_SYS_SEL_VCO_GPC2CLK_OUT_MASK;
	GPU(GPU_TRIM_SYS_GPCPLL_CFG) &= ~GPU_TRIM_SYS_GPCPLL_CFG_ENABLE_MASK;
	(void)GPU(GPU_TRIM_SYS_GPCPLL_CFG);

	GPU(GPU_TRIM_SYS_GPCPLL_COEFF) = (1 << GPU_TRIM_SYS_GPCPLL_COEFF_MDIV_SHIFT) |
		(n << GPU_TRIM_SYS_GPCPLL_COEFF_NDIV_SHIFT) |
		(pl << GPU_TRIM_SYS_GPCPLL_COEFF_PLDIV_SHIFT);

	GPU(GPU_TRIM_SYS_GPCPLL_CFG) |= GPU_TRIM_SYS_GPCPLL_CFG_ENABLE_YES_F;
	(void)GPU(GPU_TRIM_SYS_GPCPLL_CFG);
	GPU(GPU_TRIM_SYS_GPCPLL_CFG) &= ~GPU_TRIM_SYS_GPCPLL_CFG_ENB_LCKDET_MASK;

	if (!_wait(GPU_TRIM_SYS_GPCPLL_CFG, GPU_TRIM_SYS_GPCPLL_CFG_PLL_LOCK_TRUE_F, GPU_TRIM_SYS_GPCPLL_CFG_PLL_LOCK_TRUE_F)) {
		return GM20B_ERR_PLL;
	}

	GPU(GPU_TRIM_SYS_SEL_VCO) |= GPU_TRIM_SYS_SEL_VCO_GPC2CLK_OUT_VCO_F;
	_vcodiv_set(0);
	gpu.khz = khz;

	return GM20B_OK;
}

static int _clock_init()
{
	GPU(GPU_TRIM_SYS_GPCPLL_CFG) &= ~GPU_TRIM_SYS_GPCPLL_CFG_IDDQ_MASK;
	(void)GPU(GPU_TRIM_SYS_GPCPLL_CFG);
	usleep(5);

	GPU(GPU_TRIM_SYS_GPC2CLK_OUT) |= GPU_TRIM_SYS_GPC2CLK_OUT_SDIV14_INDIV4_MODE_F;
	GPU(GPU_TRIM_SYS_BYPASSCTRL)  &= ~GPU_TRIM_SYS_BYPASSCTRL_GPCPLL_MASK;

	// RAM SVOP setting, if it's not fused.
	if (!(GPU(0x21944) & 3))
	{
		GPU(0x21944) |= 2;
		GPU(0x21948) |= 1;
	}

	// Disable idle slowdown.
	GPU(0x20160) &= ~0x003F0000;

	return _pll_set(GPU_DEFAULT_KHZ);
}

/* mariko cvb init stuff */
/* L4T Custom HiOPT table. free undervolt */
static const s32 mariko_cvb[][6] =
{
	{  480000,      0,    0,    0,     0,   0 }, //   76.8MHz
	{  480000,      0,    0,    0,     0,   0 }, //  153.6MHz
	{  480000,      0,    0,    0,     0,   0 }, //  230.4MHz
	{  738712,  -7304, -552,  119, -3750,  -2 }, //  307.2MHz
	{  758712,  -7304, -552,  119, -3750,  -2 }, //  384.0MHz
	{  778712,  -7304, -552,  119, -3750,  -2 }, //  460.8MHz
	{  798712,  -7304, -552,  119, -3750,  -2 }, //  537.6MHz
	{  818712,  -7304, -552,  119, -3750,  -2 }, //  614.4MHz
	{  838712,  -7304, -552,  119, -3750,  -2 }, //  691.2MHz
	{  880210,  -7955, -584,    0, -2849,  39 }, //  768.0MHz
	{  926398,  -8892, -602,  -60,  -384, -93 }, //  844.8MHz
	{  970060, -10108, -614, -179,  1508, -13 }, //  921.6MHz
	{ 1065665, -16075, -497, -179,  3213,   9 }, //  998.4MHz
	{ 1132576, -16093, -648,    0,  1077,  40 }, // 1075.2MHz
	{ 1180029, -14534, -830,    0,  1469, 110 }, // 1152.0MHz
	{ 1248293, -16383, -859,    0,  3722, 313 }, // 1228.8MHz
	{ 1286399, -17475, -867,    0,  3681, 559 }, // 1267.2MHz
};

#define MARIKO_VMIN_UV     590000
#define MARIKO_COLD_UV     800000 // below 20C (thermal trip). safety reason, to avoid condensation

static s32 _div_round(s32 value, s32 scale) {
	return (value + (value < 0 ? -scale : scale) / 2) / scale;
}

static s32 _cvb_at(const s32 *c, s32 speedo, s32 temp) {
	s32 uv = _div_round(c[2] * speedo, 100);
	uv = _div_round((uv + c[1]) * speedo, 100) + c[0];

	s32 t = _div_round(c[3] * speedo, 100) + c[4] + _div_round(c[5] * temp, 10);
	uv += _div_round(t * temp, 10);

	return (uv + 4999) / 5000 * 5000;
}

static u32 _dvfs_uv(u32 khz, int temp) {
	/* if you own an erista, get a mariko */
	if (!gpu.rail.mariko) {
		return ERISTA_GPU_UV;
	}

	static const s8 thermtrip[] = { 20, 30, 50, 70, 90 };
	const s32* cvb = mariko_cvb[(khz + GPU_STEP_KHZ / 2) / GPU_STEP_KHZ - 1];
	s32 speedo = FUSE(FUSE_CPU_SPEEDO_2_CALIB);

	s32 uv;
	if (temp < thermtrip[0]) {
		uv = MAX(_cvb_at(cvb, speedo, thermtrip[0]), MARIKO_COLD_UV);
	} else {
		u32 i = 0;
		while (i + 1 < ARRAY_SIZE(thermtrip) && temp >= thermtrip[i + 1])
			i++;

		uv = _cvb_at(cvb, speedo, thermtrip[i]);
		if (i + 1 < ARRAY_SIZE(thermtrip)) {
			uv = MAX(uv, _cvb_at(cvb, speedo, thermtrip[i + 1]));
		}
	}

	return MAX(uv, MARIKO_VMIN_UV);
}

static int _set_uv(u32 uv)
{
	if (uv == gpu.uv)
		return GM20B_OK;

	/* we don't bother on erista */
	if (!gpu.rail.mariko)
		return GM20B_OK;

	cpu0_dfll_i2c_hold(true);
	bool ok = _i2c_write(gpu.rail.addr, MAX77812_REG_M1_VOUT, (uv - 250000) / 5000);
	cpu0_dfll_i2c_hold(false);

	if (!ok) {
		return GM20B_ERR_PMIC;
	}

	if (uv > gpu.uv) {
		usleep(500);
	}

	gpu.uv = uv;

	return GM20B_OK;
}

int gm20b_set_clock(u32 khz) {
	if (!gpu.ready) {
		return GM20B_ERR_NOT_READY;
	}

	u32 max = gpu.rail.mariko ? ARRAY_SIZE(mariko_cvb) * GPU_STEP_KHZ - GPU_STEP_KHZ / 2 : ERISTA_MAX_KHZ;
	u32 step = (MIN(khz, max) + GPU_STEP_KHZ / 2) / GPU_STEP_KHZ;
	step = MIN(MAX(step, 1), ARRAY_SIZE(mariko_cvb));

	khz = MIN(step * GPU_STEP_KHZ, max);
	if (khz == gpu.khz)
		return GM20B_OK;

	u32 uv = _dvfs_uv(khz, gpu.temp);
	int res;

	// prevent hangs
	if (khz > gpu.khz) {
		res = _set_uv(MAX(uv, gpu.uv));
		if (res)
			return res;
	}

	res = _pll_set(khz);
	if (res) {
		return res;
	}

	return _set_uv(uv);
}

void gm20b_dvfs_update(int temp_c) {
	if (!gpu.ready) {
		return;
	}

	gpu.temp = temp_c;
	_set_uv(_dvfs_uv(gpu.khz, temp_c));
}

static vu32 *_pte(u32 va) {
	return _mem(OFS_PGT + (va >> 27) * PGT_SZ) + ((va >> 12) & 0x7FFF) * 2;
}

static void _tlb_invalidate() {
	_sync();
	GPU(GPU_FB_MMU_INVALIDATE_PDB) = _phys(OFS_PGD) >> 8;
	GPU(GPU_FB_MMU_INVALIDATE)     = GPU_FB_MMU_INVALIDATE_TRIGGER_TRUE_F | GPU_FB_MMU_INVALIDATE_ALL_VA_TRUE_F;
	_wait(GPU_FB_MMU_CTRL, 0x8000, 0x8000);
}

static void _mmu_init() {
	memset((void *)GPU_MEM_ADDR, 0, OFS_HEAP);

	// Tables of 4KB pages.
	for (u32 i = 0; i < PDE_COUNT; i++) {
		_mem(OFS_PGD)[i * 2 + 1] = 1 | (_phys(OFS_PGT + i * PGT_SZ) >> 8);
	}

	for (u32 i = 0; i < GPU_MEM_SZ >> 12; i++) {
		vu32 *pte = _pte(GPU_VA_BASE + (i << 12));
		pte[0] = 1 | (_phys(i << 12) >> 8);
		pte[1] = PTE_HI_SYSMEM;
	}

	// BAR1 shares the address space.
	_mem(OFS_BAR1_INST)[GPU_RAM_IN_PAGE_DIR_BASE_LO_W] = _phys(OFS_PGD);
	_mem(OFS_BAR1_INST)[GPU_RAM_IN_ADR_LIMIT_LO_W]     = 0xFFFFFFFF;
	_sync();

	GPU(GPU_FB_MMU_CTRL) &= ~GPU_FB_MMU_CTRL_VM_PG_SIZE_64KB_F;
	GPU(GPU_FB_MMU_DEBUG_WR) = _phys(OFS_MMU_WR) >> 8;
	GPU(GPU_FB_MMU_DEBUG_RD) = _phys(OFS_MMU_RD) >> 8;
	GPU(GPU_BUS_BAR1_BLOCK)  = GPU_BUS_BAR1_BLOCK_MODE_VIRTUAL_F | (_phys(OFS_BAR1_INST) >> 12);
}

// copy engine runlist
static void _find_ce(){
	u32 type = ~0u, runl = 0, engn = 0;

	gpu.runlist = 0;
	gpu.engine  = 0;

	for (u32 i = 0; i < 64; i++) {
		u32 data = GPU(GPU_TOP_DEVICE_INFO(i));
		switch (data & 3) {
			case 0: {
				continue;
			}
			case 2: {
				if (data & 0x20) {
					engn = (data >> 26) & 0xF;
				}
				if (data & 0x10) {
					runl = (data >> 21) & 0xF;
				}
				break;
			}
			case 3: {
				type = (data & 0x7FFFFFFC) >> 2;
				break;
			}
		}

		if (data & BIT(31)) {
			continue;
		}

		if ((type >= 1 && type <= 3) || type == 0x13) {
			gpu.runlist = runl;
			gpu.engine  = engn;
			return;
		}

		type = ~0u;
	}
}

static void _fifo_init()
{
	GPU(GPU_MC_ENABLE_PB) = 0xFFFFFFFF;
	u32 pbdmas = GPU(GPU_MC_ENABLE_PB);

	for (u32 i = 0; pbdmas & BIT(i); i++) {
		GPU(GPU_PBDMA_INTR_STALL(i)) &= ~0x10000100;
		GPU(GPU_PBDMA_INTR_0(i))    = 0xFFFFFFFF;
		GPU(GPU_PBDMA_INTR_EN_0(i)) = 0xFFFFFEFF;
		GPU(GPU_PBDMA_INTR_1(i))    = 0xFFFFFFFF;
		GPU(GPU_PBDMA_INTR_EN_1(i)) = 0xFFFFFFFF;
	}

	// Binding a channel fails unless host knows where USERD is
	GPU(GPU_FIFO_BAR1_BASE) = GPU_FIFO_BAR1_BASE_VALID_TRUE_F | (_va(OFS_USERD(0)) >> 12);

	// Everything is polled.
	GPU(GPU_FIFO_INTR_EN_0) = 0;
	GPU(GPU_FIFO_INTR_0)    = 0xFFFFFFFF;

	_find_ce();
}

int gm20b_init() {
	if (gpu.ready) {
		return GM20B_OK;
	}

	int res = _power_on();
	if (res) {
		_power_off();
		return res;
	}

	gpu.uv   = gpu.rail.mariko ? MARIKO_GPU_UV : ERISTA_GPU_UV;
	gpu.temp = 0; // boot voltage until we read temps

	_units_init();

	res = _clock_init();
	if (res) {
		_power_off();
		return res;
	}

	_mmu_init();
	_fifo_init();

	memset(gpu.pages, 0, sizeof(gpu.pages));
	gpu.va_count = 0;
	gpu.bound = 0;
	gpu.used  = 0;
	gpu.ready = true;

	return GM20B_OK;
}

void gm20b_deinit() {
	gpu.ready = false;
	_power_off();
}

u32 gm20b_get_id() {
	return gpu.id;
}

u32 gm20b_get_clock_khz() {
	if (!gpu.ready) {
		return 0;
	}

	u32 coeff = GPU(GPU_TRIM_SYS_GPCPLL_COEFF);
	u32 m  = coeff & GPU_TRIM_SYS_GPCPLL_COEFF_MDIV_MASK;
	u32 n  = (coeff & GPU_TRIM_SYS_GPCPLL_COEFF_NDIV_MASK) >> GPU_TRIM_SYS_GPCPLL_COEFF_NDIV_SHIFT;
	u32 pl = (coeff & GPU_TRIM_SYS_GPCPLL_COEFF_PLDIV_MASK) >> GPU_TRIM_SYS_GPCPLL_COEFF_PLDIV_SHIFT;
	if (!m || !pl) {
		return 0;
	}

	return 38400 * n / (m * pl) / 2;
}

u32 gm20b_get_mv() {
	if (!gpu.ready) {
		return 0;
	}

	return gpu.uv / 1000;
}

u32 gm20b_get_load() {
	if (!gpu.ready) {
		return 0;
	}

	u32 busy  = GPU(PMU_IDLE_COUNT(PMU_SLOT_BUSY)) & 0x7FFFFFFF;
	u32 total = GPU(PMU_IDLE_COUNT(PMU_SLOT_CLK)) & 0x7FFFFFFF;

	GPU(PMU_IDLE_MASK(PMU_SLOT_BUSY))  = 0x00200001; // GR and CE.
	GPU(PMU_IDLE_CTRL(PMU_SLOT_BUSY))  = 2;
	GPU(PMU_IDLE_CTRL(PMU_SLOT_CLK))   = 3;
	GPU(PMU_IDLE_COUNT(PMU_SLOT_BUSY)) = 0x80000000;
	GPU(PMU_IDLE_COUNT(PMU_SLOT_CLK))  = 0x80000000;

	if (!total) {
		return 0;
	}

	return MIN((u64)busy * 1000 / total, 1000);
}

const char *gm20b_strerror(int err)
{
	switch (err)
	{
	case GM20B_OK:             return "SUCESS";
	case GM20B_ERR_PMIC:       return "PMIC access failed";
	case GM20B_ERR_RAIL_BUSY:  return "GPU rail is already on";
	case GM20B_ERR_RAIL:       return "GPU rail did not turn on";
	case GM20B_ERR_CLAMP:      return "GPU clamp did not release";
	case GM20B_ERR_ID:         return "GPU does not respond";
	case GM20B_ERR_PLL:        return "GPCPLL did not lock";
	case GM20B_ERR_NOT_READY:  return "GPU is not initialized";
	case GM20B_ERR_PARAM:      return "invalid parameter";
	case GM20B_ERR_NO_CHANNEL: return "out of channels";
	case GM20B_ERR_RUNLIST:    return "runlist update timed out";
	case GM20B_ERR_PREEMPT:    return "channel preempt timed out";
	case GM20B_ERR_TIMEOUT:    return "fence timed out";
	case GM20B_ERR_FW:         return "invalid firmware";
	case GM20B_ERR_ACR:        return "secure boot failed";
	case GM20B_ERR_FECS:       return "FECS did not respond";
	case GM20B_ERR_GR:         return "graphics context setup failed";
	case GM20B_ERR_FAULT:      return "GPU fault or graphics error";
	default:                   return "unknown error";
	}
}

void *gm20b_mem_alloc_aligned(u32 size, u32 align) {
	if (!gpu.ready || !size || size > GPU_MEM_SZ || (align & (align - 1))) {
		return NULL;
	}

	u32 count = (size + 0xFFF) >> 12;
	u32 step  = align > 0x1000 ? align >> 12 : 1;

	// First fit
	for (u32 start = 0; start + count <= HEAP_PAGES; start += step) {
		u32 i = 0;
		while (i < count && !gpu.pages[start + i]) {
			i++;
		}

		if (i != count) {
			continue;
		}

		gpu.pages[start] = count;
		for (i = 1; i < count; i++) {
			gpu.pages[start + i] = PAGE_CONT;
		}

		return (void *)_phys(OFS_HEAP + (start << 12));
	}

	return NULL;
}

void *gm20b_mem_alloc(u32 size) {
	return gm20b_mem_alloc_aligned(size, 0x1000);
}

void gm20b_mem_free(void *ptr) {
	u32 ofs = (u32)ptr - _phys(OFS_HEAP);
	u32 start = ofs >> 12;
	if (!ptr || !gpu.ready || (ofs & 0xFFF) || start >= HEAP_PAGES) {
		return;
	}

	u32 count = gpu.pages[start];
	if (!count || count == PAGE_CONT) {
		return;
	}

	for (u32 i = 0; i < count; i++) {
		gpu.pages[start + i] = 0;
	}
}

u32 gm20b_mem_free_size() {
	u32 count = 0;
	for (u32 i = 0; i < HEAP_PAGES; i++) {
		count += !gpu.pages[i];
	}

	return count << 12;
}

u32 gm20b_mem_va(const void *ptr) {
	return _va((u32)ptr - GPU_MEM_ADDR);
}

u32 gm20b_mem_valid(const void *ptr, u32 size) {
	u32 ofs = (u32)ptr - _phys(OFS_HEAP);
	if (!size || ofs >= HEAP_PAGES << 12 || size > (HEAP_PAGES << 12) - ofs) {
		return false;
	}

	for (u32 i = ofs >> 12; i <= (ofs + size - 1) >> 12; i++) {
		if (!gpu.pages[i]) {
			return false;
		}
	}

	return true;
}

u32 gm20b_va_alloc(u32 size, u32 align) {
	if (!gpu.ready || !size || size > VA_ALLOC_END - VA_ALLOC_BASE || (align & (align - 1)) || gpu.va_count == VA_RANGES_MAX) {
		return 0;
	}

	size  = ALIGN(size, 0x1000);
	align = MAX(align, 0x1000);

	u32 va = ALIGN(VA_ALLOC_BASE, align);
	u32 i = 0;
	for (; i < gpu.va_count; i++) {
		if (va + size <= gpu.va[i].va) {
			break;
		}
		va = ALIGN(gpu.va[i].va + gpu.va[i].size, align);
	}

	if (va > VA_ALLOC_END || size > VA_ALLOC_END - va) {
		return 0;
	}

	for (u32 j = gpu.va_count; j > i; j--) {
		gpu.va[j] = gpu.va[j - 1];
	}

	gpu.va[i].va   = va;
	gpu.va[i].size = size;
	gpu.va_count++;

	return va;
}

static bool _va_owned(u32 va, u32 size) {
	for (u32 i = 0; i < gpu.va_count; i++) {
		if (va >= gpu.va[i].va && va - gpu.va[i].va < gpu.va[i].size) {
			return size <= gpu.va[i].size - (va - gpu.va[i].va);
		}
	}

	return false;
}

int gm20b_va_map(u32 va, const void *mem, u32 size, u32 kind) {
	if (!gm20b_mem_valid(mem, ALIGN(size, 0x1000))) {
		return GM20B_ERR_PARAM;
	}

	return gm20b_va_map_phys(va, mem, size, kind);
}

int gm20b_va_map_phys(u32 va, const void *mem, u32 size, u32 kind) {
	size = ALIGN(size, 0x1000);
	if (!gpu.ready || !size || (va & 0xFFF) || ((u32)mem & 0xFFF) || kind > 0xFF || !_va_owned(va, size)) {
		return GM20B_ERR_PARAM;
	}

	for (u32 ofs = 0; ofs < size; ofs += 0x1000)
	{
		vu32 *pte = _pte(va + ofs);
		pte[0] = 1 | (((u32)mem + ofs) >> 8);
		pte[1] = PTE_HI_SYSMEM | (kind << 4);
	}
	_tlb_invalidate();

	return GM20B_OK;
}

int gm20b_va_unmap(u32 va, u32 size)
{
	size = ALIGN(size, 0x1000);
	if (!gpu.ready || (va & 0xFFF) || !_va_owned(va, size))
		return GM20B_ERR_PARAM;

	gm20b_mem_flush();

	for (u32 ofs = 0; ofs < size; ofs += 0x1000) {
		vu32 *pte = _pte(va + ofs);
		pte[0] = 0;
		pte[1] = 0;
	}

	_tlb_invalidate();

	return GM20B_OK;
}

void gm20b_va_free(u32 va)
{
	for (u32 i = 0; i < gpu.va_count; i++) {
		if (gpu.va[i].va != va) {
			continue;
		}

		gm20b_va_unmap(va, gpu.va[i].size);
		gpu.va_count--;
		for (; i < gpu.va_count; i++) {
			gpu.va[i] = gpu.va[i + 1];
		}

		return;
	}
}

void gm20b_mem_flush() {
	GPU(GPU_FLUSH_L2_FLUSH_DIRTY) = 1;
	_wait(GPU_FLUSH_L2_FLUSH_DIRTY, 3, 0);
}

u32 gm20b_mem_pdb() {
	return _phys(OFS_PGD);
}

static int _runlist_commit() {
	u32 count = 0;
	for (u32 i = 0; i < GM20B_CHANNELS_MAX; i++) {
		if (!(gpu.bound & BIT(i))) {
			continue;
		}
		_mem(OFS_RUNLIST)[count * 2 + 0] = i;
		_mem(OFS_RUNLIST)[count * 2 + 1] = 0;
		count++;
	}
	_sync();

	GPU(GPU_FIFO_RUNLIST_BASE) = (_phys(OFS_RUNLIST) >> 12) | GPU_FIFO_RUNLIST_BASE_TARGET_SYS_MEM_NCOH_F;
	GPU(GPU_FIFO_RUNLIST)      = (gpu.runlist << 20) | count;

	if (!_wait(GPU_FIFO_ENG_RUNLIST(gpu.runlist), GPU_FIFO_ENG_RUNLIST_PENDING_TRUE_F, 0)) {
		return GM20B_ERR_RUNLIST;
	}

	return GM20B_OK;
}

int gm20b_channel_open(gm20b_channel_t *ch) {
	if (!gpu.ready) {
		return GM20B_ERR_NOT_READY;
	}

	u32 id = 0;
	while (id < GM20B_CHANNELS_MAX && (gpu.used & BIT(id))) {
		id++;
	}

	if (id == GM20B_CHANNELS_MAX) {
		return GM20B_ERR_NO_CHANNEL;
	}

	ch->pb = gm20b_mem_alloc(PB_RING_WORDS * 4);
	if (!ch->pb) {
		return GM20B_ERR_PARAM;
	}

	memset((void *)_phys(OFS_INST(id)), 0, 0x4000);
	memset((void *)_phys(OFS_USERD(id)), 0, 0x200);
	_mem(OFS_FENCE(id))[0] = 0;

	vu32 *inst = _mem(OFS_INST(id));
	inst[GPU_RAM_FC_USERD_W]              = _phys(OFS_USERD(id));
	inst[GPU_RAM_FC_SIGNATURE_W]          = 0x0000FACE;
	inst[GPU_RAM_FC_ACQUIRE_W]            = 0xFFFFF902;
	inst[GPU_RAM_FC_GP_BASE_W]            = _va(OFS_GPFIFO(id));
	inst[GPU_RAM_FC_GP_BASE_HI_W]         = GPFIFO_ENTRIES_LOG2 << 16;
	inst[GPU_RAM_FC_PB_HEADER_W]          = 0x20400000;
	inst[GPU_RAM_FC_SUBDEVICE_W]          = 0x30000001;
	inst[GPU_RAM_FC_FORMATS_W]            = 0x00000100;
	inst[GPU_RAM_FC_TARGET_W]             = 0x0000001F;
	inst[0x2E]                            = 0xF8000000;
	inst[GPU_RAM_FC_CHID_W]               = id;
	inst[GPU_RAM_FC_RUNLIST_TIMESLICE_W]  = 0x10003080;
	inst[0x3F]                            = 0x10000010; // PB timeslice.
	inst[GPU_RAM_IN_PAGE_DIR_BASE_LO_W]   = _phys(OFS_PGD);
	inst[GPU_RAM_IN_ADR_LIMIT_LO_W]       = 0xFFFFFFFF;
	inst[GPU_RAM_IN_ADR_LIMIT_HI_W]       = 0x000000FF;
	_sync();

	ch->id     = id;
	ch->gp_put = 0;
	ch->pb_put = 0;
	ch->seq    = 0;
	memset(ch->slots, 0, sizeof(ch->slots));
	memset(ch->engine_mem, 0, sizeof(ch->engine_mem));
	ch->engine_release = NULL;
	ch->open   = true;
	ch->bound  = false;
	gpu.used  |= BIT(id);

	return GM20B_OK;
}

void *gm20b_channel_inst(const gm20b_channel_t *ch) {
	return (void *)_phys(OFS_INST(ch->id));
}

static int _channel_bind(gm20b_channel_t *ch) {
	_tlb_invalidate();

	GPU(GPU_CCSR_CHANNEL(ch->id))      = (GPU(GPU_CCSR_CHANNEL(ch->id)) & ~0x000F0000) | (gpu.runlist << 16);
	GPU(GPU_CCSR_CHANNEL_INST(ch->id)) = GPU_CCSR_CHANNEL_INST_BIND_TRUE_F | (_phys(OFS_INST(ch->id)) >> 12);
	GPU(GPU_CCSR_CHANNEL(ch->id))     |= GPU_CCSR_CHANNEL_ENABLE_SET_TRUE_F;

	ch->bound  = true;
	gpu.bound |= BIT(ch->id);

	int res = _runlist_commit();
	GPU(GPU_CCSR_CHANNEL(ch->id)) |= GPU_CCSR_CHANNEL_ENABLE_SET_TRUE_F;

	return res;
}

int gm20b_channel_close(gm20b_channel_t *ch) {
	if (!gpu.ready || !ch->open) {
		return GM20B_ERR_PARAM;
	}

	int res = GM20B_OK;
	if (ch->bound) {
		GPU(GPU_CCSR_CHANNEL(ch->id)) |= GPU_CCSR_CHANNEL_ENABLE_CLR_TRUE_F;
		GPU(GPU_FIFO_PREEMPT) = ch->id;
		if (!_wait(GPU_FIFO_PREEMPT, GPU_FIFO_PREEMPT_PENDING_TRUE_F, 0))
			res = GM20B_ERR_PREEMPT;

		gpu.bound &= ~BIT(ch->id);
		int commit = _runlist_commit();
		if (!res) {
			res = commit;
		}
	}

	if (!res && ch->engine_release) {
		res = ch->engine_release(ch);
	}
	ch->engine_release = NULL;

	if (ch->bound) {
		GPU(GPU_CCSR_CHANNEL_INST(ch->id)) = 0;
	}

	gm20b_mem_free(ch->pb);
	ch->pb = NULL;

	gpu.used &= ~BIT(ch->id);
	ch->open  = false;
	ch->bound = false;

	return res;
}

u32 gm20b_channel_done(const gm20b_channel_t *ch, u32 seq) {
	return (s32)(_mem(OFS_FENCE(ch->id))[0] - seq) >= 0;
}

int gm20b_channel_wait_fence(gm20b_channel_t *ch, u32 seq, u32 timeout_us) {
	u32 start = get_tmr_us();
	while (!gm20b_channel_done(ch, seq)) {
		if (GPU(GPU_FIFO_INTR_MMU_FAULT_ID) || (GPU(0x400100) & 0x00300030)) {
			return GM20B_ERR_FAULT;
		}
		if (get_tmr_us() - start > timeout_us) {
			return GM20B_ERR_TIMEOUT;
		}
	}

	return GM20B_OK;
}

int gm20b_channel_wait(gm20b_channel_t *ch, u32 timeout_us) {
	return gm20b_channel_wait_fence(ch, ch->seq, timeout_us);
}

static int _pb_reserve(const gm20b_channel_t *ch, u32 words) {
	u32 done = _mem(OFS_FENCE(ch->id))[0];
	u32 put  = ch->pb_put;

	if (done == ch->seq) {
		return put + words <= PB_RING_WORDS ? (int)put : 0;
	}

	u32 tail = done ? ch->slots[done % GM20B_INFLIGHT_MAX].pb_end : 0;
	if (put >= tail) {
		if (put + words <= PB_RING_WORDS) {
			return put;
		}
		return words < tail ? 0 : -1;
	}

	return put + words < tail ? (int)put : -1;
}

static void _gp_push(gm20b_channel_t *ch, u32 va, u32 words, u32 flags) {
	_mem(OFS_GPFIFO(ch->id))[ch->gp_put * 2 + 0] = va;
	_mem(OFS_GPFIFO(ch->id))[ch->gp_put * 2 + 1] = (words << 10) | (flags & GM20B_CMD_NO_PREFETCH ? BIT(31) : 0);
	ch->gp_put = (ch->gp_put + 1) & (GPFIFO_ENTRIES - 1);
}

static int _submit(gm20b_channel_t *ch, const u32 *words, u32 count, const gm20b_cmd_t *cmds, u32 num_cmds) {
	u32 pb_words = count + FENCE_WORDS;
	u32 entries  = num_cmds + 1;

	// Wait for a fence slot, GPFIFO entries and pushbuffer space.
	int ofs;
	u32 start = get_tmr_us();
	for (;;) {
		u32 done    = _mem(OFS_FENCE(ch->id))[0];
		u32 gp_tail = done == ch->seq ? ch->gp_put : done ? ch->slots[done % GM20B_INFLIGHT_MAX].gp_end : 0;
		u32 gp_free = (gp_tail - ch->gp_put - 1) & (GPFIFO_ENTRIES - 1);

		ofs = _pb_reserve(ch, pb_words);
		if (ch->seq - done < GM20B_INFLIGHT_MAX - 1 && gp_free >= entries && ofs >= 0)
			break;

		if (GPU(GPU_FIFO_INTR_MMU_FAULT_ID) || (GPU(0x400100) & 0x00300030)) {
			return GM20B_ERR_FAULT;
		}
		if (get_tmr_us() - start > 2000000) {
			return GM20B_ERR_TIMEOUT;
		}
	}

	vu32 *pb = (vu32 *)ch->pb + ofs;
	for (u32 i = 0; i < count; i++) {
		pb[i] = words[i];
	}

	// Semaphore release
	u32 seq = ch->seq + 1;
	pb[count + 0] = GM20B_MTHD(0, 0x10, 4);
	pb[count + 1] = 0;
	pb[count + 2] = _va(OFS_FENCE(ch->id));
	pb[count + 3] = seq;
	pb[count + 4] = 0x01000002;

	for (u32 i = 0; i < num_cmds; i++) {
		_gp_push(ch, cmds[i].va, cmds[i].words, cmds[i].flags);
	}
	_gp_push(ch, gm20b_mem_va(ch->pb) + ofs * 4, pb_words, 0);

	ch->pb_put = ofs + pb_words;
	ch->slots[seq % GM20B_INFLIGHT_MAX].pb_end = ch->pb_put;
	ch->slots[seq % GM20B_INFLIGHT_MAX].gp_end = ch->gp_put;
	ch->seq = seq;
	_sync();

	u32 put = OFS_USERD(ch->id) + GPU_RAM_USERD_GP_PUT_W * 4;
	if (ch->bound) {
		*(vu32 *)(GPU_USER_BASE + _va(put)) = ch->gp_put;
		_sync();
		return GM20B_OK;
	}

	_mem(put)[0] = ch->gp_put;
	_sync();

	return _channel_bind(ch);
}

int gm20b_channel_submit(gm20b_channel_t *ch, const u32 *words, u32 count) {
	if (!gpu.ready) {
		return GM20B_ERR_NOT_READY;
	}
	if (!ch->open || !count || count > PB_RING_WORDS / 2) {
		return GM20B_ERR_PARAM;
	}

	return _submit(ch, words, count, NULL, 0);
}

int gm20b_channel_submit_cmds(gm20b_channel_t *ch, const gm20b_cmd_t *cmds, u32 count) {
	if (!gpu.ready) {
		return GM20B_ERR_NOT_READY;
	}
	if (!ch->open || !count || count > GPFIFO_ENTRIES - 2) {
		return GM20B_ERR_PARAM;
	}

	for (u32 i = 0; i < count; i++) {
		if (!cmds[i].words || cmds[i].words >= BIT(21) || (cmds[i].va & 3)) {
			return GM20B_ERR_PARAM;
		}
	}

	return _submit(ch, NULL, 0, cmds, count);
}

int gm20b_channel_nop(gm20b_channel_t *ch) {
	if (!gpu.ready) {
		return GM20B_ERR_NOT_READY;
	}
	if (!ch->open) {
		return GM20B_ERR_PARAM;
	}

	return _submit(ch, NULL, 0, NULL, 0);
}

void gm20b_get_diag(const gm20b_channel_t *ch, char *buf)
{
	if (!gpu.powered) {
		strcpy(buf, "GPU is off\n");
		return;
	}

	// Push out anything stuck in L2
	GPU(GPU_FLUSH_L2_FLUSH_DIRTY) = 1;
	_wait(GPU_FLUSH_L2_FLUSH_DIRTY, 3, 0);

	s_printf(buf, "fence %X/%X GET %X PUT %X chan %08X\n",
		_mem(OFS_FENCE(ch->id))[0], ch->seq,
		_mem(OFS_USERD(ch->id))[GPU_RAM_USERD_GP_GET_W], _mem(OFS_USERD(ch->id))[GPU_RAM_USERD_GP_PUT_W],
		GPU(GPU_CCSR_CHANNEL(ch->id)));
	s_printf(buf + strlen(buf), "fifo %08X bind %X sched %X chsw %X\nrunl %08X eng %08X\n",
		GPU(GPU_FIFO_INTR_0), GPU(GPU_FIFO_INTR_BIND_ERROR), GPU(GPU_FIFO_INTR_SCHED_ERROR), GPU(GPU_FIFO_INTR_CHSW_ERROR),
		GPU(GPU_FIFO_ENG_RUNLIST(gpu.runlist)), GPU(GPU_FIFO_ENGINE_STATUS(gpu.engine)));
	s_printf(buf + strlen(buf), "pbdma %08X hce %08X mthd %08X %08X ch %X\n",
		GPU(GPU_PBDMA_INTR_0(0)), GPU(GPU_PBDMA_INTR_1(0)),
		GPU(GPU_PBDMA_METHOD0(0)), GPU(GPU_PBDMA_DATA0(0)), GPU(GPU_PBDMA_CHANNEL(0)));

	u32 faults = GPU(GPU_FIFO_INTR_MMU_FAULT_ID);
	s_printf(buf + strlen(buf), "faults %08X\n", faults);
	for (u32 unit = 0, shown = 0; unit < 32 && shown < 3; unit++)
	{
		if (!(faults & BIT(unit)))
			continue;
		s_printf(buf + strlen(buf), " unit %X inst %08X va %X:%08X info %08X\n", unit,
			GPU(GPU_FIFO_INTR_MMU_FAULT_INST(unit)), GPU(GPU_FIFO_INTR_MMU_FAULT_HI(unit)),
			GPU(GPU_FIFO_INTR_MMU_FAULT_LO(unit)), GPU(GPU_FIFO_INTR_MMU_FAULT_INFO(unit)));
		shown++;
	}
}
