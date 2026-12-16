/*
 * Copyright (c) 2026 Souldbminer
 * The power-up sequence is HWTest-RCM's probe_wifi.c,
 * Copyright (c) 2026 Baptiste. M.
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

#include "wifi.h"
#include "wifi_mbox.h"
#include "wlanfw.h"
#include "wlanfw_parse.h"

#define SCAN_MS    12000
#define LIMIT_MS   60000
#define STACK_SZ   0x10000

#define GPH_OUT  0x12C
#define GPH_MCNF 0x18C
#define GPH_MOE  0x19C
#define GPH_MOUT 0x1AC
#define GP_MWR(off, pins, hi) (GPIO(off) = ((u32)(pins) << 8) | ((hi) ? (u32)(pins) : 0u))

#define PMX_PEX_L1_RST_N    0x44
#define PMX_PEX_L1_CLKREQ_N 0x48

#define PADCTL_ELPG_PROGRAM  0x024
#define  ELPG_VCORE_DOWN     BIT(31)
#define  ELPG_CLAMP_EN_EARLY BIT(30)
#define  ELPG_CLAMP_EN       BIT(29)
#define PADCTL_USB3_PAD_MUX  0x028
#define PADCTL_FORCE_PCIE_IDDQ_DIS_ALL  (0x1Fu << 1)
#define PADCTL_UPHY_MISC_PAD_CTL_2(n)   (0x464u + (n) * 0x40u)
#define  UPHY_MISC_TX_IDDQ        BIT(0)
#define  UPHY_MISC_TX_IDDQ_OVRD   BIT(1)
#define  UPHY_MISC_RX_IDDQ        BIT(8)
#define  UPHY_MISC_RX_IDDQ_OVRD   BIT(9)
#define  UPHY_MISC_TX_PWR_OVRD    BIT(24)
#define  UPHY_MISC_RX_PWR_OVRD    BIT(25)
#define  PADCTL_PCIE_LANE_SHIFT(n)  (12 + (n) * 2)
#define  PADCTL_LANE_FUNC_PCIE_X1 0
#define  PADCTL_LANE_FUNC_PCIE_X4 3
#define PADCTL_UPHY_MISC_PAD_PX_CTL8(x) (0x47C + (x) * 0x40)
#define  UPHY_CFG_ADDR(x)   (((x) & 0xFF) << 16)
#define  UPHY_CFG_WDATA(x)  ((x) & 0xFFFF)
#define  UPHY_CFG_RESET     BIT(27)
#define  UPHY_CFG_WS        BIT(24)

#define PLLE_AUX_CML_ENABLE  BIT(0)
#define PLLE_AUX_CML_BIT1    BIT(1)
#define CLK_RST_PLLP_MISC1           0x680
#define  PLLP_MISC1_HSIO_EN          BIT(29)
#define  PLLP_MISC1_XUSB_EN          BIT(28)
#define CLK_RST_PEX_SATA_USB_RX_BYP  0x6D0
#define  UPHY_MGMT_DIV_MASK          0xFFu
#define  UPHY_MGMT_CLK_EN            BIT(8)
#define  UPHY_MGMT_DIV_102MHZ        6

#define PMC_DPD_SAMPLE_REG   0x20
#define PMC_REMOVE_CLAMP_REG 0x34
#define PMC_IO_DPD_REQ_REG   0x1B8
#define  PMC_IO_DPD_OFF      BIT(30)
#define PMC_IO_DPD_STAT_REG  0x1BC
#define PMC_SEL_DPD_TIM_REG  0x1C8
#define PMC_IO_DPD_PEX_MASK  (BIT(4) | BIT(5) | BIT(6))

void wifi_co_switch(void **save_sp, void *new_sp);
void wifi_drv_run(void);
int  wifi_drv_rx(u8 *buf, u32 max);
int  wifi_drv_tx(const u8 *frame, u32 len);
bool wifi_drv_link_up(void);

#define W ((wifi_mbox_t *)WIFI_MBOX_ADDR)

static u8 _stack[STACK_SZ] __attribute__((aligned(16)));
static void *_co_sp, *_main_sp;
static bool _inside, _running, _powered;
static int _result;
static u32 _started;
static const char *_why = "";
static wlanfw_t _fw;

// Called by the driver whenever it waits.
void wifi_yield(void)
{
	if (_inside)
		wifi_co_switch(&_co_sp, _main_sp);
}

static void _sleep(u32 ms)
{
	u32 start = get_tmr_ms();
	while (get_tmr_ms() - start <= ms)
		wifi_yield();
}

static void _wl_pin(u32 pin, u32 level)
{
	PINMUX_AUX(pin == GPIO_PIN_0 ? PINMUX_AUX_WIFI_EN : PINMUX_AUX_WIFI_RST) =
		PINMUX_INPUT_ENABLE | PINMUX_PULL_DOWN;
	GP_MWR(GPH_MOUT, pin, level);
	GP_MWR(GPH_MCNF, pin, 1);
	GP_MWR(GPH_MOE,  pin, 1);
	(void)GPIO(GPH_OUT);
}

static void _lane_func(u32 lane, u32 func)
{
	u32 v = XUSB_PADCTL(PADCTL_USB3_PAD_MUX);
	v &= ~(3u << PADCTL_PCIE_LANE_SHIFT(lane));
	v |=  (func & 3u) << PADCTL_PCIE_LANE_SHIFT(lane);
	XUSB_PADCTL(PADCTL_USB3_PAD_MUX) = v;
}

static void _io_pads_wake(void)
{
	if (!(PMC(PMC_IO_DPD_STAT_REG) & PMC_IO_DPD_PEX_MASK))
		return;

	PMC(PMC_DPD_SAMPLE_REG) = 1;
	PMC(PMC_SEL_DPD_TIM_REG) = 0x1F;
	PMC(PMC_IO_DPD_REQ_REG) = PMC_IO_DPD_OFF | PMC_IO_DPD_PEX_MASK;
	u32 start = get_tmr_ms();
	while ((PMC(PMC_IO_DPD_STAT_REG) & PMC_IO_DPD_PEX_MASK) && get_tmr_ms() - start < 250)
		usleep(50);
	PMC(PMC_DPD_SAMPLE_REG) = 0;
}

static bool _padctl_ungate(bool b01)
{
	if (b01) {
		CLOCK(CLK_RST_PLLP_MISC1) |= PLLP_MISC1_HSIO_EN | PLLP_MISC1_XUSB_EN;
		usleep(2);
		u32 mgmt = (CLOCK(CLK_RST_PEX_SATA_USB_RX_BYP) & ~UPHY_MGMT_DIV_MASK) | UPHY_MGMT_DIV_102MHZ;
		CLOCK(CLK_RST_PEX_SATA_USB_RX_BYP) = mgmt;
		CLOCK(CLK_RST_PEX_SATA_USB_RX_BYP) = mgmt | UPHY_MGMT_CLK_EN;
		usleep(2);
	}

	CLOCK(CLK_RST_CONTROLLER_RST_DEV_W_CLR) = BIT(CLK_W_XUSB_PADCTL);
	(void)CLOCK(CLK_RST_CONTROLLER_RST_DEVICES_W);
	usleep(10);
	if ((CLOCK(CLK_RST_CONTROLLER_RST_DEVICES_W) >> CLK_W_XUSB_PADCTL) & 1)
		return false;

	u32 v = XUSB_PADCTL(PADCTL_ELPG_PROGRAM);
	v &= ~ELPG_CLAMP_EN;
	XUSB_PADCTL(PADCTL_ELPG_PROGRAM) = v;
	usleep(100);
	v &= ~ELPG_CLAMP_EN_EARLY;
	XUSB_PADCTL(PADCTL_ELPG_PROGRAM) = v;
	usleep(100);
	v &= ~ELPG_VCORE_DOWN;
	XUSB_PADCTL(PADCTL_ELPG_PROGRAM) = v;
	CLOCK(CLK_RST_CONTROLLER_RST_DEV_Y_CLR) = BIT(CLK_Y_PEX_USB_UPHY);

	return true;
}

static bool _partition_up(void)
{
	if (pmc_domain_pwrgate_set(POWER_RAIL_PCIE, ENABLE))
		return false;
	CLOCK(CLK_RST_CONTROLLER_CLK_ENB_U_SET) = BIT(CLK_U_PCIE);
	usleep(10);
	PMC(PMC_REMOVE_CLAMP_REG) = BIT(4); // The VDEC bit is PCIE's.
	usleep(10);
	CLOCK(CLK_RST_CONTROLLER_RST_DEV_U_CLR) = BIT(CLK_U_PCIE);
	return true;
}

// Rails, the radio's reset, clocks, pads and lanes. The rest is the driver's.
static bool _power_up(void)
{
	bool b01 = hw_get_chip_id() == GP_HIDREV_MAJOR_T210B01;
	_powered = true;

	max7762x_regulator_set_voltage(REGULATOR_LDO1, 1050000);
	max7762x_regulator_enable(REGULATOR_LDO1, true);
	max7762x_regulator_set_voltage(REGULATOR_LDO7, 1050000);
	max7762x_regulator_enable(REGULATOR_LDO7, true);
	_sleep(5);

	PINMUX_AUX(PMX_PEX_L1_RST_N) &= ~(PINMUX_PARKED | PINMUX_TRISTATE | 3u);
	PINMUX_AUX(PMX_PEX_L1_CLKREQ_N) =
		(PINMUX_AUX(PMX_PEX_L1_CLKREQ_N) & ~(PINMUX_PARKED | 3u)) | PINMUX_TRISTATE;

	// Cold power cycle of the WLAN section. PH0 is its enable.
	_wl_pin(GPIO_PIN_0, 0);
	_wl_pin(GPIO_PIN_1, 0);
	_sleep(20);
	GP_MWR(GPH_MOUT, GPIO_PIN_0, 1);
	(void)GPIO(GPH_OUT);
	u32 reg_on = get_tmr_ms();
	_sleep(10);
	GP_MWR(GPH_MOUT, GPIO_PIN_1, 1);
	(void)GPIO(GPH_OUT);

	_io_pads_wake();

	CLOCK(CLK_RST_CONTROLLER_RST_DEV_U_SET) = BIT(CLK_U_PCIE) | BIT(CLK_U_AFI) | BIT(CLK_U_PCIEXCLK);
	if (!_partition_up())
		return false;
	CLOCK(CLK_RST_CONTROLLER_RST_DEV_U_CLR) = BIT(CLK_U_AFI);
	CLOCK(CLK_RST_CONTROLLER_CLK_ENB_U_SET) = BIT(CLK_U_AFI);
	CLOCK(CLK_RST_CONTROLLER_PLLE_AUX) =
		(CLOCK(CLK_RST_CONTROLLER_PLLE_AUX) | PLLE_AUX_CML_ENABLE) & ~PLLE_AUX_CML_BIT1;

	// A powergate cycle, as U-Boot does.
	CLOCK(CLK_RST_CONTROLLER_RST_DEV_U_SET) = BIT(CLK_U_PCIE) | BIT(CLK_U_AFI) | BIT(CLK_U_PCIEXCLK);
	pmc_domain_pwrgate_set(POWER_RAIL_PCIE, DISABLE);
	usleep(10);
	if (!_partition_up())
		return false;
	CLOCK(CLK_RST_CONTROLLER_RST_DEV_U_CLR) = BIT(CLK_U_AFI);
	CLOCK(CLK_RST_CONTROLLER_CLK_ENB_U_SET) = BIT(CLK_U_AFI);

	if (!_padctl_ungate(b01))
		return false;

	XUSB_PADCTL(PADCTL_USB3_PAD_MUX) |= PADCTL_FORCE_PCIE_IDDQ_DIS_ALL;
	for (u32 l = 0; l <= 4; l++) {
		u32 r = PADCTL_UPHY_MISC_PAD_CTL_2(l);
		XUSB_PADCTL(r) |= UPHY_MISC_TX_PWR_OVRD | UPHY_MISC_RX_PWR_OVRD;
		XUSB_PADCTL(r) |= UPHY_MISC_TX_IDDQ | UPHY_MISC_RX_IDDQ;
		XUSB_PADCTL(r) |= UPHY_MISC_TX_IDDQ_OVRD | UPHY_MISC_RX_IDDQ_OVRD;
	}
	_lane_func(0, PADCTL_LANE_FUNC_PCIE_X1);
	for (u32 l = 1; l <= 4; l++)
		_lane_func(l, PADCTL_LANE_FUNC_PCIE_X4);
	XUSB_PADCTL(PADCTL_USB3_PAD_MUX) = 0x817FC1FEu;
	for (u32 l = 0; l <= 4; l++) {
		u32 r = PADCTL_UPHY_MISC_PAD_CTL_2(l);
		XUSB_PADCTL(r) &= ~(UPHY_MISC_TX_PWR_OVRD | UPHY_MISC_RX_PWR_OVRD);
		XUSB_PADCTL(r) &= ~(UPHY_MISC_TX_IDDQ_OVRD | UPHY_MISC_RX_IDDQ_OVRD);
		if (b01)
			XUSB_PADCTL(PADCTL_UPHY_MISC_PAD_PX_CTL8(l)) =
				UPHY_CFG_ADDR(0x97) | UPHY_CFG_WDATA(0x0080) | UPHY_CFG_RESET | UPHY_CFG_WS;
	}

	// 57 ms from power-on before the chip is talked to.
	while (get_tmr_ms() - reg_on < 58)
		wifi_yield();

	return true;
}

static void __attribute__((noreturn)) _entry(void)
{
	if (_power_up())
		wifi_drv_run(); // Reports through W->done and never comes back.

	_why = "PCIe power-up failed";
	_result = -1;
	while (true)
		wifi_yield();
}

static const char *_load_firmware(void)
{
	static char why[96];

	if (!_fw.fw) {
		bool mounted = sd_get_card_mounted();
		if (sd_mount())
			return "No SD card";
		int res = wlanfw_extract(&_fw, why, sizeof(why), NULL);
		if (!mounted)
			sd_unmount();
		if (res) {
			memset(&_fw, 0, sizeof(_fw));
			return why;
		}
	}

	u32 nvram = wlanfw_nvram_binary(_fw.nvram, _fw.nvram_len, (u8 *)WIFI_NVRAM_ADDR, WIFI_NVRAM_MAX);
	if (!nvram || _fw.fw_len > WIFI_FW_MAX)
		return "Unusable firmware";

	memcpy((void *)WIFI_FW_ADDR, _fw.fw, _fw.fw_len);
	memset(W, 0, sizeof(wifi_mbox_t));
	W->fw_len = _fw.fw_len;
	W->nvram_len = nvram;
	W->scan_time_ms = SCAN_MS;
	W->in_magic = WIFI_MBOX_MAGIC;

	return NULL;
}

static const char *_start(const char *ssid, const char *psk)
{
	wifi_stop();

	const char *err = _load_firmware();
	if (err)
		return err;

	if (ssid) {
		W->join_req = 1;
		strncpy((char *)W->join_ssid, ssid, sizeof(W->join_ssid) - 1);
		strncpy((char *)W->join_psk, psk, sizeof(W->join_psk) - 1);
	}

	// x19-x30 and d8-d15, as wifi_co_switch() restores them.
	u64 *frame = (u64 *)(_stack + STACK_SZ) - 20;
	memset(frame, 0, 20 * sizeof(u64));
	frame[11] = (u64)(uptr)_entry;
	_co_sp = frame;

	_result = 0;
	_why = "";
	_started = get_tmr_ms();
	_running = true;

	return NULL;
}

const char *wifi_scan_start(void) { return _start(NULL, NULL); }

const char *wifi_join_start(const char *ssid, const char *psk) { return _start(ssid, psk); }

const char *wifi_stage(void)
{
	switch (W->step)
	{
	case WIFI_ST_JOIN:   return "Connecting";
	case WIFI_ST_LINKED:
	case WIFI_ST_4WAY:   return "Securing";
	case WIFI_ST_NET:    return "Getting an address";
	default:             return "Starting";
	}
}

u32 wifi_progress(void)
{
	switch (W->step)
	{
	case WIFI_ST_JOIN:   return 55;
	case WIFI_ST_LINKED: return 65;
	case WIFI_ST_4WAY:   return 75;
	case WIFI_ST_NET:    return 88;
	case WIFI_ST_DONE:   return 100;
	default:             return MIN(W->step * 3, 50);
	}
}

u32 wifi_ip(void) { return _powered ? W->ip_addr : 0; }

bool wifi_online(void) { return _powered && W->net_step == WIFI_NET_REACHED; }

const char *wifi_net_why(void) { return (const char *)W->net_why; }

int wifi_poll(void)
{
	if (!_running)
		return _result;

	_inside = true;
	wifi_co_switch(&_main_sp, _co_sp);
	_inside = false;

	if (W->done == WIFI_MBOX_DONE) {
		_why = (const char *)W->why;
		_result = W->result == WIFI_OK ? 1 : -1;
	} else if (!_result && get_tmr_ms() - _started > LIMIT_MS) {
		_why = "Timed out";
		_result = -1;
	}

	if (_result)
		_running = false; // Its stack is left where it was.

	return _result;
}

const char *wifi_why(void) { return _why; }

void wifi_pump(void)
{
	if (!_powered || _result != 1)
		return;

	_inside = true;
	wifi_co_switch(&_main_sp, _co_sp);
	_inside = false;
}

bool wifi_link_up(void) { return _powered && _result == 1 && wifi_drv_link_up(); }

int wifi_rx(u8 *buf, u32 max) { return wifi_link_up() ? wifi_drv_rx(buf, max) : 0; }

int wifi_tx(const u8 *frame, u32 len) { return wifi_link_up() ? wifi_drv_tx(frame, len) : -1; }

void wifi_addrs(u32 *ip, u32 *mask, u32 *gw, u32 *dns, u8 *mac)
{
	*ip   = W->ip_addr;
	*mask = W->ip_mask;
	*gw   = W->ip_gw;
	*dns  = W->ip_dns;
	memcpy(mac, (const void *)W->mac, 6);
}

u32 wifi_count(void) { return _powered ? MIN(W->nbss, WIFI_BSS_MAX) : 0; }

void wifi_get(u32 i, wifi_net_t *net)
{
	const wifi_bss_t *bss = (const wifi_bss_t *)&W->bss[i];

	memcpy(net->ssid, bss->ssid, sizeof(net->ssid) - 1);
	net->ssid[sizeof(net->ssid) - 1] = 0;
	net->rssi    = bss->rssi;
	net->channel = bss->channel;
	net->secured = bss->flags & 1;
}

// The driver is abandoned wherever it was, then everything goes off.
void wifi_stop(void)
{
	_running = false;
	_result = 0;

	if (!_powered)
		return;

	_wl_pin(GPIO_PIN_1, 0);
	_wl_pin(GPIO_PIN_0, 0);

	CLOCK(CLK_RST_CONTROLLER_RST_DEV_U_SET) = BIT(CLK_U_PCIE) | BIT(CLK_U_AFI) | BIT(CLK_U_PCIEXCLK);
	CLOCK(CLK_RST_CONTROLLER_CLK_ENB_U_CLR) = BIT(CLK_U_PCIE) | BIT(CLK_U_AFI);
	pmc_domain_pwrgate_set(POWER_RAIL_PCIE, DISABLE);
	_powered = false;
}

bool wifi_active(void) { return _powered; }
