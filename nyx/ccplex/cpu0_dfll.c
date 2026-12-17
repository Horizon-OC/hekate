/*
 * Copyright (c) 2026 Souldbminer and Lightos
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

/* based of pcv*/
#include <soc/clock.h>
#include <soc/fuse.h>
#include <soc/hw_init.h>
#include <soc/i2c.h>
#include <soc/t210.h>
#include <soc/timer.h>
#include <thermal/tmp451.h>
#include <power/max7762x.h>
#include <power/max77812.h>
#include <utils/types.h>
#include <utils/util.h>

#include "cpu0_dfll.h"

#define CALIBRATE_MS     (5 * 60 * 1000)
#define CALIBRATE_DELTA  200 /* 2 C, in 0.01 C. */
#define TRIP_HYSTERESIS  2
#define CALIBRATE_FREQ_DELTA_KHZ 20000
#define CALIBRATE_VMAX_MARGIN_UV 10000

#define DFLL(off)              (*(vu32 *)(0x70110000 + (off)))

#define DFLL_CTRL              0x000
#define CTRL_DISABLE               0
#define CTRL_OPEN_LOOP             1
#define CTRL_CLOSED_LOOP           2
#define DFLL_CONFIG            0x004
#define DFLL_PARAMS            0x008
#define DFLL_TUNE0             0x00C
#define DFLL_TUNE1             0x010
#define DFLL_FREQ_REQ          0x014
#define FREQ_REQ_VALID         BIT(7)
#define FREQ_REQ_SCALE(s)      ((s) << 8)
#define FREQ_REQ_FORCE(f)      (((f) & 0xFFF) << 16)
#define FREQ_REQ_FORCE_ENABLE  BIT(28)
#define DFLL_SCALE_RAMP        0x018
#define DFLL_DROOP_CTRL        0x01C
#define DFLL_OUTPUT_CFG        0x020
#define OUTPUT_CFG_I2C_ENABLE  BIT(30)
#define DFLL_OUTPUT_FORCE      0x024
#define OUTPUT_FORCE_ENABLE    BIT(6)
#define DFLL_MONITOR_CTRL      0x028
#define MONITOR_FREQ           6
#define DFLL_MONITOR_DATA      0x02C
#define MONITOR_DATA_NEW       BIT(16)
#define DFLL_I2C_CFG           0x040
#define DFLL_I2C_VDD_REG_ADDR  0x044
#define DFLL_I2C_STATUS        0x048
#define I2C_STATUS_PENDING     BIT(0)
#define DFLL_INTR_STS          0x05C
#define DFLL_INTR_EN           0x060
#define DFLL_CC4_HVC           0x074
#define DFLL_I2C_CLK_DIVISOR   0x16C
#define DFLL_OUTPUT_LUT        0x200

#define CAR_DFLL_BASE           0x2F4 /* Bit0 - DVCO RESET */
#define CAR_CLK_SOURCE_DFLL_REF 0x62C
#define CAR_CLK_SOURCE_DFLL_SOC 0x630
#define DFLL_SRC_PLLP_51MHZ        14 /* PLLP (408 MHz) / 8. */

#define CCLK_BURST_RUN_PLLX    0x20008888
#define CCLK_BURST_RUN_DFLL    0x2000FFFF

#define DFLL_REF_HZ            51000000u
#define DFLL_STEP_KHZ          25500u /* ref / 2. */
#define DFLL_SAMPLE_US         80u    /* 12.5 kHz */
#define DFLL_LUT_SIZE          33

typedef struct {
	u32 khz;
	int c0, c1, c2; /* uV = c0 + (c1 + c2 * speedo / 100) * speedo / 100 */
} cvb_t;

typedef struct {
	u32 temp;
	u32 floor_uv;
	u32 cap_uv;
} thermal_t;

typedef struct {
	const cvb_t *cvb;
	u32 cvb_count;
	const thermal_t *thermal;
	u32 thermal_count;

	u32 rail_offset_uv, rail_step_uv;
	u32 max_uv; 
	u32 boot_uv;
	u32 high_uv;
	u32 high_margin_uv;

	u32 regulator;
	u32 i2c_addr;      /* 7-bit. */
	u32 i2c_reg;
	u32 reg_fixed_bits;
	u32 settle_us;
	bool cap_at_request;

	u32 tune0, tune1;
	u32 tune0_high, tune1_high;
	u32 calib_max_khz;
} chip_t;

static const thermal_t thermal_erista[] = {
	{  0, 950000, 1132000 },
	{  0, 950000, 1235000 },
	{ 15, 825000, 1235000 },
	{ 60, 825000, 1170000 },
	{ 80, 825000, 1132000 },
};

static const thermal_t thermal_mariko[] = {
	{  0, 800000, 1120000 },
	{  0, 800000, 1120000 },
	{ 20, 620000, 1120000 },
	{ 70, 620000, 1120000 },
};

/* used to calculate LUT */
static const cvb_t cvb_erista[] = {
	{  204000,  721094, 0, 0 },
	{  306000,  754040, 0, 0 }, 
	{  408000,  786986, 0, 0 },
	{  510000,  819932, 0, 0 }, 
	{  612000,  852878, 0, 0 }, 
	{  714000,  885824, 0, 0 },
	{  816000,  918770, 0, 0 }, 
	{  918000,  951716, 0, 0 }, 
	{ 1020000,  984662, 0, 0 },
	{ 1122000, 1017608, 0, 0 }, 
	{ 1224000, 1050554, 0, 0 }, 
	{ 1326000, 1083500, 0, 0 },
	{ 1428000, 1116446, 0, 0 }, 
	{ 1581000, 1130000, 0, 0 }, 
	{ 1683000, 1168000, 0, 0 },
	{ 1785000, 1227500, 0, 0 },
};

static const cvb_t cvb_mariko[] = {
	{  204000,  721589, -12695, 27 }, 
	{  306000,  747134, -14195, 27 }, 
	{  408000,  776324, -15705, 27 },
	{  510000,  809160, -17205, 27 }, 
	{  612000,  845641, -18715, 27 }, 
	{  714000,  885768, -20215, 27 },
	{  816000,  929540, -21725, 27 }, 
	{  918000,  976958, -23225, 27 }, 
	{ 1020000, 1028021, -24725, 27 },
	{ 1122000, 1082730, -26235, 27 }, 
	{ 1224000, 1141084, -27735, 27 }, 
	{ 1326000, 1203084, -29245, 27 },
	{ 1428000, 1268729, -30745, 27 }, 
	{ 1581000, 1374032, -33005, 27 }, 
	{ 1683000, 1448791, -34505, 27 },
	{ 1785000, 1527196, -36015, 27 }, 
	{ 1887000, 1609246, -37515, 27 }, 
	{ 1963500, 1675751, -38635, 27 },
	{ 2091000, 1716501, -39395, 27 },
	{ 2193000, 1775132, -40505, 27 },
	{ 2295000, 1866287, -42005, 27 },
	{ 2397000, 1961107, -43506, 27 },
};

static chip_t chip;
static bool dfll_active;
static u32 target_khz = 1020000;
static u32 speedo;
static u32 dvco_min_khz;
static u32 dvco_floor_khz[2]; /* 0: cold 1: warm*/
static u32 calibrated_ms;
static int calibrated_temp; /* 0.01 C, 0: unknown. */
static u32 thermal_idx;
static bool high_tune;

static u32 lut_min_code, lut_max_code, lut_step, lut_top;

static void _flush(void) {
	(void)DFLL(DFLL_CTRL);
	__asm__ __volatile__("dsb st" ::: "memory");
}

static int _div_round(int x, int d) {
	return (x > 0 ? x + d / 2 : x - d / 2) / d;
}

static u32 _cvb_uv(const cvb_t *e) {
	int v = _div_round(e->c2 * (int)speedo, 100);
	v = _div_round((v + e->c1) * (int)speedo, 100);
	return v + e->c0;
}

static u32 _rate_uv(u32 khz) {
	for (u32 i = 0; i < chip.cvb_count; i++)
		if (chip.cvb[i].khz >= khz)
			return _cvb_uv(&chip.cvb[i]);

	return _cvb_uv(&chip.cvb[chip.cvb_count - 1]);
}

static u32 _code(u32 uv) {
	return (uv - chip.rail_offset_uv + chip.rail_step_uv - 1) / chip.rail_step_uv;
}

static u32 _lut_code(u32 output) {
	return MIN(lut_min_code + output * lut_step, lut_max_code);
}

static u32 _output_for_uv(u32 uv) {
	u32 code = _code(uv);
	if (code <= lut_min_code)
		return 0;

	return MIN((code - lut_min_code + lut_step - 1) / lut_step, lut_top);
}

static u32 _cap_output(void) {
	u32 code = (chip.thermal[thermal_idx].cap_uv - chip.rail_offset_uv) / chip.rail_step_uv;
	if (code >= lut_max_code)
		return lut_top;

	return (code - lut_min_code) / lut_step;
}

static u32 _out_min(void) {
	u32 out = _output_for_uv(chip.thermal[thermal_idx].floor_uv);

	return high_tune ? MAX(out, _output_for_uv(chip.high_uv)) : out;
}

static u32 _safe_output(void) {
	return _output_for_uv(chip.thermal[0].floor_uv) + 1;
}

static bool _select_chip(void) {
	speedo = FUSE(FUSE_CPU_SPEEDO_0_CALIB);
	if (speedo < 1000 || speedo > 3000)
		return false;

	if (hw_get_chip_id() == GP_HIDREV_MAJOR_T210)
	{
		chip.cvb            = cvb_erista;
		chip.cvb_count      = ARRAY_SIZE(cvb_erista);
		chip.thermal        = thermal_erista;
		chip.thermal_count  = ARRAY_SIZE(thermal_erista);
		chip.rail_offset_uv = 606250;
		chip.rail_step_uv   = 6250;
		chip.max_uv         = 1235000;
		chip.boot_uv        = 950000;
		chip.high_uv        = 0;
		chip.high_margin_uv = 0;
		chip.regulator      = REGULATOR_CPU0; /* MAX77621. */
		chip.i2c_addr       = MAX77621_CPU_I2C_ADDR;
		chip.i2c_reg        = MAX77621_REG_VOUT_DVS;
		chip.reg_fixed_bits = BIT(7);         /* Output enable. */
		chip.settle_us      = 100;
		chip.cap_at_request = true;
		chip.tune0          = 0xFFEAD0FF;
		chip.tune1          = speedo >= 2119 ? 0x25501D0 : 0x20091D9;
		chip.tune0_high     = 0; /* No high range. */
		chip.tune1_high     = 0;
		chip.calib_max_khz  = 0;
	}
	else
	{
		chip.cvb            = cvb_mariko;
		chip.cvb_count      = ARRAY_SIZE(cvb_mariko);
		chip.thermal        = thermal_mariko;
		chip.thermal_count  = ARRAY_SIZE(thermal_mariko);
		chip.rail_offset_uv = 250000;
		chip.rail_step_uv   = 5000;
		chip.max_uv         = 1120000;
		chip.boot_uv        = 800000;
		chip.high_uv        = 850000;
		chip.high_margin_uv = 38000;
		chip.regulator      = REGULATOR_CPU1; /* MAX77812, rail M4. */
		/* NOTE: Retail will never use High Power */
		chip.i2c_addr       = !(FUSE(FUSE_RESERVED_ODM28_B01) & 1) ? MAX77812_PHASE31_CPU_I2C_ADDR : MAX77812_PHASE211_CPU_I2C_ADDR;
		chip.i2c_reg        = MAX77812_REG_M4_VOUT;
		chip.reg_fixed_bits = 0;
		chip.settle_us      = 120;
		chip.cap_at_request = false;
		chip.tune0          = 0xFFCF;
		chip.tune1          = 0x12207FF;
		chip.tune0_high     = 0xFFDF;
		chip.tune1_high     = 0x27707FF;
		chip.calib_max_khz  = 3238500;
	}

	u32 ceil_uv = MAX(_rate_uv(target_khz), chip.thermal[0].floor_uv) + 50000;
	ceil_uv = MIN(ceil_uv, chip.max_uv);

	lut_min_code = _code(chip.thermal[chip.thermal_count - 1].floor_uv);
	lut_max_code = _code(ceil_uv);

	if (chip.rail_offset_uv + lut_max_code * chip.rail_step_uv > chip.max_uv) {
		lut_max_code--;
	}

	lut_step = (lut_max_code - lut_min_code + DFLL_LUT_SIZE - 2) / (DFLL_LUT_SIZE - 1);
	lut_top  = (lut_max_code - lut_min_code + lut_step - 1) / lut_step;

	return true;
}

static void _setup(void)
{
	clock_enable_cl_dvfs();
	CLOCK(CAR_CLK_SOURCE_DFLL_REF) = DFLL_SRC_PLLP_51MHZ;
	CLOCK(CAR_CLK_SOURCE_DFLL_SOC) = DFLL_SRC_PLLP_51MHZ;

	usleep(10);
	CLOCK(CAR_DFLL_BASE) = 0;
	(void)CLOCK(CAR_DFLL_BASE);
	usleep(2);

	DFLL(DFLL_OUTPUT_CFG) = 0;
	_flush();

	DFLL(DFLL_OUTPUT_CFG)   = (_safe_output() << 24) | (lut_top << 16) | (_out_min() << 8);
	DFLL(DFLL_CC4_HVC)      = 0;
	DFLL(DFLL_OUTPUT_FORCE) = 0;
	DFLL(DFLL_INTR_EN)      = 0;
	DFLL(DFLL_INTR_STS)     = 3;

	for (u32 i = 0; i < DFLL_LUT_SIZE; i++) {
		DFLL(DFLL_OUTPUT_LUT + i * 4) = chip.reg_fixed_bits | _lut_code(MIN(i, lut_top));
	}

	DFLL(DFLL_I2C_CFG)          = BIT(20) | (7 << 12) | (chip.i2c_addr << 1);
	DFLL(DFLL_I2C_VDD_REG_ADDR) = chip.i2c_reg;
	DFLL(DFLL_I2C_CLK_DIVISOR)  = ((6 - 1) << 16) | 1;

	/* Control loop. */
	DFLL(DFLL_CTRL)         = CTRL_DISABLE;
	DFLL(DFLL_CONFIG)       = 128;                  /* ref / (32 * 12.5 kHz). */
	DFLL(DFLL_PARAMS)       = (5 << 16) | 2;        /* cf, cg. */
	DFLL(DFLL_TUNE0)        = chip.tune0;
	DFLL(DFLL_TUNE1)        = chip.tune1;
	DFLL(DFLL_DROOP_CTRL)   = 0x0F00;
	DFLL(DFLL_FREQ_REQ)     = 0;
	DFLL(DFLL_SCALE_RAMP)   = 0;
	DFLL(DFLL_MONITOR_CTRL) = MONITOR_FREQ;

	_flush();
}

static void _set_mode(u32 mode) {
	DFLL(DFLL_CTRL) = mode;
	DFLL(DFLL_CC4_HVC) = (DFLL(DFLL_CC4_HVC) & ~3) | BIT(8) | 1;

	_flush();
}

static void _request_for(u32 dvco_min_khz, u32 *freq, u32 *scale) {
	u32 khz = target_khz;

	*scale = 255;
	if (khz < dvco_min_khz) {
		*scale = (khz * 256 + dvco_min_khz / 2) / dvco_min_khz - 1;
		khz = dvco_min_khz;
	}

	*freq = khz / DFLL_STEP_KHZ;
}

static void _request(u32 dvco_min_khz) {
	u32 freq, scale;
	_request_for(dvco_min_khz, &freq, &scale);

	/* limits for this particular request. */
	u32 top = _cap_output();
	u32 min = _out_min();
	u32 safe = _safe_output();
	u32 cap = chip.cap_at_request ? MIN(_output_for_uv(_rate_uv(freq * DFLL_STEP_KHZ)), top) : top;
	u32 out = cap > min + 3 ? cap - 2 : min + 1;

	if (out == safe) {
		out++;
	}

	u32 out_max = MAX(MAX(cap, out + 1), safe + 1);
	if (high_tune) {
		out_max = MAX(out_max, MAX(_output_for_uv(chip.high_uv + chip.high_margin_uv), min + 2));
	}
	
	out_max = MIN(out_max, lut_top);

	DFLL(DFLL_OUTPUT_CFG) = (DFLL(DFLL_OUTPUT_CFG) & ~((0x3F << 16) | (0x3F << 8))) | (out_max << 16) | (min << 8);
	/* CC4 idle will hold this */
	DFLL(DFLL_CC4_HVC) = (DFLL(DFLL_CC4_HVC) & ~(0x3F << 2)) | (min << 2);
	_flush();

	/* starting point */
	int force = ((int)out - (int)safe) * 128 / 2;

	u32 req = (DFLL(DFLL_FREQ_REQ) & FREQ_REQ_FORCE_ENABLE) | FREQ_REQ_FORCE((u32)force) | FREQ_REQ_SCALE(scale) | FREQ_REQ_VALID | freq;
	DFLL(DFLL_FREQ_REQ) = req;
	req = DFLL(DFLL_FREQ_REQ);
	__asm__ __volatile__("dsb st" ::: "memory");

	if (!(req & FREQ_REQ_FORCE_ENABLE)) {
		usleep(1);
		DFLL(DFLL_FREQ_REQ) = req | FREQ_REQ_FORCE_ENABLE;
		_flush();
	}
}

static u32 _calibrate(void) {
	const u32 min = _out_min();

	DFLL(DFLL_OUTPUT_FORCE) = min;
	_flush();
	DFLL(DFLL_OUTPUT_FORCE) = OUTPUT_FORCE_ENABLE | min;
	_flush();
	usleep(2 * DFLL_SAMPLE_US);

	u32 sum = 0;
	u32 samples = 0;
	bool settled = false;

	for (u32 attempt = 0; attempt < 32 && samples < 10; attempt++) {
		u32 data = 0;

		/* fresh samples for taking */
		for (u32 n = 0; n < 2; n++)
			for (u32 t = 0; t < 10 * DFLL_SAMPLE_US; t++)
			{
				data = DFLL(DFLL_MONITOR_DATA);
				if (data & MONITOR_DATA_NEW)
					break;
				usleep(1);
			}

		int count = data & 0xFFFF;
		int delta = count - (int)(DFLL(DFLL_MONITOR_DATA) & 0xFFFF);
		u32 status = DFLL(DFLL_I2C_STATUS);

		if (!count || delta > 2 || delta < -2 || (status & I2C_STATUS_PENDING) || ((status >> 1) & 0x3F) != min) {
			usleep(DFLL_SAMPLE_US);
			continue;
		}

		if (!settled) {
			usleep(chip.settle_us);
			settled = true;
			continue;
		}

		sum += count;
		samples++;
	}

	DFLL(DFLL_OUTPUT_FORCE) = 0;
	_flush();
	_set_mode(CTRL_OPEN_LOOP);
	_set_mode(CTRL_CLOSED_LOOP);
	usleep(1000);

	if (!samples)
		return 0;

	/* round to the request steps*/
	u32 avg_khz = sum * (DFLL_REF_HZ / 4 / 1000) / samples;
	return (avg_khz + DFLL_STEP_KHZ / 2) / DFLL_STEP_KHZ * DFLL_STEP_KHZ;
}

static int _soc_temp(void) {
	u32 raw = tmp451_get_soc_temp(false);
	u32 deg = raw >> 8;

	return !deg || deg > 120 ? 0 : (int)(deg * 100 + (raw & 0xFF));
}

static bool _recalibrate(void) {
	calibrated_ms = get_tmr_ms();
	calibrated_temp = _soc_temp();

	u32 measured = _calibrate();
	if (!measured) {
		_request(dvco_min_khz); /* something went wrong, use safe*/
		return false;
	}

	u32 cal_min = dvco_min_khz > 8 * DFLL_STEP_KHZ + 204000 ? dvco_min_khz - 8 * DFLL_STEP_KHZ : 204000;
	u32 cal_max = chip.calib_max_khz ? chip.calib_max_khz : MIN(dvco_min_khz + 32 * DFLL_STEP_KHZ, chip.cvb[chip.cvb_count - 1].khz);

	dvco_min_khz = MIN(MAX(measured, cal_min), cal_max);
	dvco_floor_khz[chip.thermal[thermal_idx].floor_uv < chip.thermal[0].floor_uv] = dvco_min_khz;
	_request(dvco_min_khz);

	return true;
}

static u32 _estimate_dvco_min(void) {
	u32 uv = high_tune ? chip.high_uv + chip.high_margin_uv : chip.thermal[thermal_idx].floor_uv;
	u32 khz = chip.cvb[0].khz;

	for (u32 i = 0; i < chip.cvb_count && _cvb_uv(&chip.cvb[i]) <= uv; i++) {
		khz = chip.cvb[i].khz;
	}

	return (khz + DFLL_STEP_KHZ - 1) / DFLL_STEP_KHZ * DFLL_STEP_KHZ;
}

void cpu0_dfll_i2c_hold(bool hold) {
	if (!dfll_active)
		return;

	if (hold) {
		DFLL(DFLL_OUTPUT_CFG) &= ~OUTPUT_CFG_I2C_ENABLE;
		_flush();
		for (u32 i = 0; i < 500 && (DFLL(DFLL_I2C_STATUS) & I2C_STATUS_PENDING); i++)
			usleep(2);
	} else {
		DFLL(DFLL_OUTPUT_CFG) |= OUTPUT_CFG_I2C_ENABLE;
		_flush();
	}
}

static u32 _rail_uv(void) {
	if (hw_get_chip_id() == GP_HIDREV_MAJOR_T210) {
		u32 reg  = dfll_active ? MAX77621_REG_VOUT_DVS : MAX77621_REG_VOUT;
		u32 code = i2c_recv_byte(I2C_5, MAX77621_CPU_I2C_ADDR, reg) & MAX77621_DVC_DVS_VOLT_MASK;
		return 606250 + code * 6250;
	}

	u32 addr = !(FUSE(FUSE_RESERVED_ODM28_B01) & 1) ? MAX77812_PHASE31_CPU_I2C_ADDR : MAX77812_PHASE211_CPU_I2C_ADDR;
	return 250000 + i2c_recv_byte(I2C_5, addr, MAX77812_REG_M4_VOUT) * 5000;
}

static bool _enter_high_tune(void) {
	for (u32 i = 0; i < 100; i++) {
		/* Ask the regulator: the DFLL's own record can be from before a restart. */
		if (_rail_uv() >= chip.high_uv) {
			usleep(chip.settle_us);

			DFLL(DFLL_TUNE0) = chip.tune0_high;
			DFLL(DFLL_TUNE1) = chip.tune1_high;
			_flush();
			return true;
		}
		usleep(100);
	}

	return false;
}

void cpu0_dfll_enable(void) {
	if (dfll_active || !_select_chip())
		return;

	thermal_idx = 0;
	high_tune = chip.high_uv && _rate_uv(target_khz) >= chip.high_uv;
	dvco_floor_khz[0] = 0;
	dvco_floor_khz[1] = 0;
	dvco_min_khz = _estimate_dvco_min();

	_setup();

	u32 freq, scale;
	_request_for(dvco_min_khz, &freq, &scale);
	DFLL(DFLL_FREQ_REQ) = FREQ_REQ_SCALE(scale);
	_set_mode(CTRL_OPEN_LOOP);
	usleep(2);

	CLOCK(CLK_RST_CONTROLLER_CCLK_BURST_POLICY) = CCLK_BURST_RUN_DFLL;
	(void)CLOCK(CLK_RST_CONTROLLER_CCLK_BURST_POLICY);
	dfll_active = true;

	_request(dvco_min_khz);
	DFLL(DFLL_OUTPUT_CFG) |= OUTPUT_CFG_I2C_ENABLE;
	_flush();
	_set_mode(CTRL_CLOSED_LOOP);
	_request(dvco_min_khz);

	if ((high_tune && !_enter_high_tune()) || !_recalibrate()) {
		cpu0_dfll_disable();
	}
}

static u32 _thermal_index(int centi) {
	u32 temp = centi / 100;

	if (!temp) {
		return 0;
	}

	u32 idx = 0;
	for (u32 i = 1; i < chip.thermal_count; i++) {
		if (temp >= chip.thermal[i].temp + (i > thermal_idx ? TRIP_HYSTERESIS : 0)) {
			idx = i;
		}
	}

	return idx;
}

static bool _off_target(void) {
	int delta_khz = (int)(clock_get_dev_freq(CLK_PTO_CCLK_G_DIV2) * 2) - (int)target_khz;
	if (delta_khz <= CALIBRATE_FREQ_DELTA_KHZ && delta_khz >= -CALIBRATE_FREQ_DELTA_KHZ)
		return false;

	u32 max_output = (DFLL(DFLL_OUTPUT_CFG) >> 16) & 0x3F;
	u32 vmax_uv = chip.rail_offset_uv + _lut_code(max_output) * chip.rail_step_uv;

	return _rail_uv() <= vmax_uv - CALIBRATE_VMAX_MARGIN_UV;
}

void cpu0_dfll_tick(void) {
	if (!dfll_active)
		return;

	int temp = _soc_temp();
	u32 idx = _thermal_index(temp);
	if (idx != thermal_idx) {
		const thermal_t *old = &chip.thermal[thermal_idx];
		bool changed = old->floor_uv != chip.thermal[idx].floor_uv || old->cap_uv != chip.thermal[idx].cap_uv;
		thermal_idx = idx;

		if (changed) {
			u32 known = dvco_floor_khz[chip.thermal[idx].floor_uv < chip.thermal[0].floor_uv];
			dvco_min_khz = known ? known : _estimate_dvco_min();
			_request(dvco_min_khz);
		}
	}

	int delta = temp && calibrated_temp ? temp - calibrated_temp : 0;
	if (delta >= CALIBRATE_DELTA || delta <= -CALIBRATE_DELTA || get_tmr_ms() - calibrated_ms >= CALIBRATE_MS || _off_target())
		_recalibrate();
}

unsigned int cpu0_dfll_cpu_mv(void) {
	return _rail_uv() / 1000;
}

void cpu0_dfll_set_mhz(unsigned int mhz) {
	bool erista = hw_get_chip_id() == GP_HIDREV_MAJOR_T210;
	bool valid = erista ? (mhz == 612 || mhz == 1581 || mhz == 1785) :
						  (mhz == 1785 || mhz == 1963 || mhz == 2193 || mhz == 2397);
	u32 khz = valid ? mhz * 1000 : 1020000;

	if (valid && mhz == 1963)
		khz = 1963500;

	if (khz == target_khz && dfll_active)
		return;

	cpu0_dfll_disable();
	target_khz = khz;
	cpu0_dfll_enable();
}

void cpu0_dfll_disable(void) {
	if (!dfll_active)
		return;

	DFLL(DFLL_TUNE0) = chip.tune0;
	DFLL(DFLL_TUNE1) = chip.tune1;
	_flush();

	DFLL(DFLL_OUTPUT_CFG) &= ~OUTPUT_CFG_I2C_ENABLE;
	_flush();
	for (u32 i = 0; i < 500 && (DFLL(DFLL_I2C_STATUS) & I2C_STATUS_PENDING); i++)
		usleep(2);

	max7762x_regulator_set_voltage(chip.regulator, chip.boot_uv);

	CLOCK(CLK_RST_CONTROLLER_CCLK_BURST_POLICY) = CCLK_BURST_RUN_PLLX;
	(void)CLOCK(CLK_RST_CONTROLLER_CCLK_BURST_POLICY);
	usleep(10);

	DFLL(DFLL_CTRL) = CTRL_DISABLE;
	DFLL(DFLL_CC4_HVC) &= ~(BIT(8) | 3);
	DFLL(DFLL_FREQ_REQ) &= ~FREQ_REQ_VALID;
	_flush();

	high_tune = false;
	dfll_active = false;
}
