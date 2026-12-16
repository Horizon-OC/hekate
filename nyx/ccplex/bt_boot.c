/*
 * Copyright (c) 2026 Baptiste. M.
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

/*
 * The radio's slow bring-up, run by the BPMP so CPU0 keeps drawing: reset,
 * firmware patch and setup. CPU0 has already powered it and clocked its UART,
 * and takes the UART over when this is done.
 */

#include <string.h>

#include <bdk.h>

#include "bt_boot.h"

#define GPH_OUT  0x12C
#define GPH_MCNF 0x18C
#define GPH_MOE  0x19C
#define GPH_MOUT 0x1AC
#define GPI_CNF  0x200
#define GPK_MCNF 0x288
#define GPK_MOE  0x298
#define PMX_PH1_WL_REG_ON PINMUX_AUX_WIFI_RST
#define GP_MWR(off, pins, hi) \
    (GPIO(off) = ((u32)(pins) << 8) | ((hi) ? (u32)(pins) : 0u))
#define BT_UART      UART_D
#define BT_UART_REGS ((volatile uart_t *)(UART_BASE + 0x300))
#define PMX_PH3_DEV_WAKE   0x1C0
#define PMX_PH4_BT_REG_ON  0x1C4
#define PMX_PH5_HOST_WAKE  0x1C8
#define PMX_PH7_BT_GPIO5   PINMUX_AUX_AP_WAKE_NFC      /* 0x1CC, NOT PH6 */
#define PMX_PK0_BT_GPIO2   (PINMUX_AUX_GPIO_PK3 - 0xC) /* 0x254 */
#define PMX_PK1_BT_GPIO3   (PINMUX_AUX_GPIO_PK3 - 0x8) /* 0x258 */
#define PMX_PK2_BT_GPIO4   (PINMUX_AUX_GPIO_PK3 - 0x4) /* 0x25C */
#define MSR_CTS  BIT(4)
#define FCR_TRIG16 (3u << 6)
#define FCR_TRIG8  (2u << 6)
#define BT_POR_MS     200
#define BT_RESET_MS   700
#define BT_FAST_BAUD  3000000
#define OP_SCAN_ENABLE      0x0C1A
#define OP_PAGE_SCAN_ACT    0x0C1C
#define OP_PAGE_SCAN_TYPE   0x0C47
#define OP_LINK_POLICY      0x080F
#define OP_SET_EVENT_MASK   0x0C01
#define OP_RESET            0x0C03
#define OP_INQUIRY_MODE     0x0C45
#define OP_SSP_MODE         0x0C56
#define OP_READ_BUFFER      0x1005
#define OP_READ_BDADDR      0x1009
#define OP_UPDATE_BAUD      0xFC18   /* Broadcom */
#define OP_MINIDRIVER       0xFC2E   /* Broadcom */
#define OP_WRITE_BDADDR     0xFC01   /* Broadcom */

#define TICK_US 1000

static void (*_service)(void);
static bt_boot_t *_job;
static u32 _ticked;

/* The BPMP's own duties go on while this waits. */
static void _tick(void)
{
	if (get_tmr_us() - _ticked >= TICK_US) {
		_service(); // Also drops the cache, so abort is seen.
		_ticked = get_tmr_us();
	}
}

static void _sleep(u32 ms)
{
	u32 start = get_tmr_ms();
	while (get_tmr_ms() - start <= ms)
		_tick();
}

static void _wl_reg_on_restore(void)
{
	if (_job->keep_wlan)
		return;

	PINMUX_AUX(PMX_PH1_WL_REG_ON) = PINMUX_INPUT_ENABLE | PINMUX_PULL_DOWN;
	GP_MWR(GPH_MOUT, GPIO_PIN_1, 1);
	GP_MWR(GPH_MCNF, GPIO_PIN_1, 1);
	GP_MWR(GPH_MOE,  GPIO_PIN_1, 1);
}

static void _pads_park(void)
{
	PINMUX_AUX(PMX_PH5_HOST_WAKE) =
		PINMUX_INPUT_ENABLE | PINMUX_TRISTATE | PINMUX_PULL_NONE;
	GP_MWR(GPH_MCNF, GPIO_PIN_5, 1);
	GP_MWR(GPH_MOE,  GPIO_PIN_5, 0);

	PINMUX_AUX(PMX_PH3_DEV_WAKE) = PINMUX_INPUT_ENABLE | PINMUX_PULL_DOWN;
	GP_MWR(GPH_MOUT, GPIO_PIN_3, 0);
	GP_MWR(GPH_MCNF, GPIO_PIN_3, 1);
	GP_MWR(GPH_MOE,  GPIO_PIN_3, 1);

	PINMUX_AUX(PMX_PH7_BT_GPIO5) = PINMUX_INPUT_ENABLE | PINMUX_PULL_NONE;
	GP_MWR(GPH_MOUT, GPIO_PIN_7, 0);
	GP_MWR(GPH_MCNF, GPIO_PIN_7, 1);
	GP_MWR(GPH_MOE,  GPIO_PIN_7, 1);

	PINMUX_AUX(PMX_PK0_BT_GPIO2) = 2 | PINMUX_INPUT_ENABLE | PINMUX_PULL_DOWN;
	PINMUX_AUX(PMX_PK1_BT_GPIO3) = 2 | PINMUX_INPUT_ENABLE | PINMUX_PULL_DOWN;
	PINMUX_AUX(PMX_PK2_BT_GPIO4) = 2 | PINMUX_INPUT_ENABLE | PINMUX_PULL_NONE;
	GP_MWR(GPK_MCNF, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2, 1);
	GP_MWR(GPK_MOE,  GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2, 0);

	PINMUX_AUX(PMX_PH4_BT_REG_ON) = PINMUX_INPUT_ENABLE | PINMUX_PULL_DOWN;
	GP_MWR(GPH_MOUT, GPIO_PIN_4, 0);
	GP_MWR(GPH_MCNF, GPIO_PIN_4, 1);
	GP_MWR(GPH_MOE,  GPIO_PIN_4, 1);

	if (_job->keep_wlan)
		return;

	PINMUX_AUX(PMX_PH1_WL_REG_ON) = PINMUX_INPUT_ENABLE | PINMUX_PULL_DOWN;
	GP_MWR(GPH_MOUT, GPIO_PIN_1, 0);
	GP_MWR(GPH_MCNF, GPIO_PIN_1, 1);
	GP_MWR(GPH_MOE,  GPIO_PIN_1, 1);
}

static void _uart_pads(u32 rx_pull)
{
	PINMUX_AUX(PINMUX_AUX_UARTX_TX(BT_UART))  = PINMUX_PULL_NONE;
	PINMUX_AUX(PINMUX_AUX_UARTX_RX(BT_UART))  =
		PINMUX_INPUT_ENABLE | PINMUX_TRISTATE | rx_pull;
	PINMUX_AUX(PINMUX_AUX_UARTX_RTS(BT_UART)) = PINMUX_PULL_NONE;
	PINMUX_AUX(PINMUX_AUX_UARTX_CTS(BT_UART)) =
		PINMUX_INPUT_ENABLE | PINMUX_TRISTATE | PINMUX_PULL_UP;
	GPIO(GPI_CNF) &= ~(GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7);
	(void)GPIO(GPI_CNF);
}

static void _uart_cfg(u32 baud, u32 mcr)
{
	volatile uart_t *u = BT_UART_REGS;
	u32 div = clock_uart_use_src_div(BT_UART, baud)
				? ((8 * baud + 408000000) / (16 * baud)) : 1;

	u->UART_IER_DLAB = 0;
	u->UART_LCR      = UART_LCR_DLAB | UART_LCR_WORD_LENGTH_8;
	u->UART_THR_DLAB = (u8)div;
	u->UART_IER_DLAB = (u8)(div >> 8);
	u->UART_LCR      = UART_LCR_WORD_LENGTH_8;   /* 8N1, as H4 wants */
	(void)u->UART_SPR;

	u->UART_IIR_FCR = UART_IIR_FCR_EN_FIFO;
	(void)u->UART_SPR;
	usleep(20);
	u->UART_MCR = 0;
	usleep(96);
	u->UART_IIR_FCR = FCR_TRIG16 | UART_IIR_FCR_EN_FIFO |
					  UART_IIR_FCR_TX_CLR | UART_IIR_FCR_RX_CLR;
	u->UART_MCR = mcr;
	(void)u->UART_SPR;
	usleep(200);
}

static void _uart_flush(u32 trig)
{
	volatile uart_t *u = BT_UART_REGS;
	u->UART_IIR_FCR = trig | UART_IIR_FCR_EN_FIFO |
					  UART_IIR_FCR_RX_CLR | UART_IIR_FCR_TX_CLR;
	(void)u->UART_SPR;
	usleep(100);
	for (u32 n = 0; (u->UART_LSR & UART_LSR_RDR) && n < 512; n++)
		(void)u->UART_THR_DLAB;
	(void)u->UART_LSR;
}

static bool _tx(const u8 *b, u32 n)
{
	volatile uart_t *u = BT_UART_REGS;

	for (u32 i = 0; i < n; i++) {
		u32 spin = 20000; // 20 ms a byte: the radio held its RTS up.
		while (!(u->UART_LSR & UART_LSR_THRE)) {
			if (!--spin)
				return false;
			usleep(1);
		}
		u->UART_THR_DLAB = b[i];
	}

	return true;
}

static bool _rx(u8 *b, u32 n, u32 end)
{
	volatile uart_t *u = BT_UART_REGS;

	for (u32 i = 0; i < n; i++) {
		while (!(u->UART_LSR & UART_LSR_RDR)) {
			if (_job->abort || (s32)(end - get_tmr_ms()) <= 0)
				return false;
			_tick();
		}
		b[i] = u->UART_THR_DLAB;
	}

	return true;
}

/* A command and its Command Complete. ret gets 16 bytes of what follows the status. */
static bool _cmd(u16 op, const void *data, u32 len, u32 ms, u8 *ret)
{
	u8 h[4] = { 0x01, op & 0xFF, op >> 8, len };
	u8 p[260];

	if (_job->abort || !_tx(h, sizeof(h)) || !_tx(data, len))
		return false;

	u32 end = get_tmr_ms() + ms;
	while (_rx(p, 1, end)) {
		if (p[0] == 0x02) {
			// Data: handle, length, then bytes of no use here.
			if (!_rx(p, 4, end))
				break;
			for (u32 left = p[2] | p[3] << 8; left; left--)
				if (!_rx(p, 1, end))
					return false;
			continue;
		}
		if (p[0] != 0x04)
			continue;

		u8 e[2];
		if (!_rx(e, sizeof(e), end) || !_rx(p, e[1], end))
			break;

		if (e[0] == 0x0E && e[1] >= 3 && (p[1] | p[2] << 8) == op) {
			if (ret) {
				memset(ret, 0, 16);
				if (e[1] > 4)
					memcpy(ret, p + 4, MIN(e[1] - 4, 16));
			}
			return e[1] < 4 || !p[3];
		}
		if (e[0] == 0x0F && e[1] >= 4 && (p[2] | p[3] << 8) == op && p[0])
			break;
	}

	return false;
}

static void _flow_control(void)
{
	uart_set_mode(BT_UART, UART_MCR_RTS_EN | UART_MCR_CTS_EN);
}

static bool _baud_up(void)
{
	static const u8 rate[6] = { 0, 0, BT_FAST_BAUD & 0xFF, (BT_FAST_BAUD >> 8) & 0xFF,
								(BT_FAST_BAUD >> 16) & 0xFF, 0 };
	if (!_cmd(OP_UPDATE_BAUD, rate, sizeof(rate), 500, NULL))
		return false;
	_sleep(5);
	_uart_cfg(BT_FAST_BAUD, 0);
	_uart_flush(FCR_TRIG8);
	_flow_control();
	return true;
}

/* 0: none, 1: loaded, -1: left half loaded. */
static int _patch_load(const u8 *hcd, u32 size)
{
	if (!hcd || !_cmd(OP_MINIDRIVER, NULL, 0, 500, NULL))
		return 0;
	_sleep(50);

	int res = 1;
	for (u32 o = 0; o + 3 <= size && o + 3 + hcd[o + 2] <= size; o += 3 + hcd[o + 2]) {
		if (!_cmd(hcd[o] | hcd[o + 1] << 8, hcd + o + 3, hcd[o + 2], 1000, NULL)) {
			res = -1;
			break;
		}
	}
	_sleep(250);

	return res;
}

static u32 _bring_up(void)
{
	u8 ret[16];

	_sleep(20); // For the rails.

	// The cold power-on reset.
	_pads_park();
	_uart_pads(PINMUX_PULL_DOWN);
	_uart_cfg(115200, 0);
	_sleep(20);
	GP_MWR(GPH_MOUT, GPIO_PIN_4, 1);
	(void)GPIO(GPH_OUT);
	_sleep(BT_POR_MS);
	_wl_reg_on_restore();

	_uart_pads(PINMUX_PULL_UP);
	usleep(2000);
	_uart_flush(FCR_TRIG16);
	uart_set_mode(BT_UART, UART_MCR_RTS);
	usleep(200);
	volatile uart_t *u = BT_UART_REGS;
	for (u32 i = 0; i < 500 && !(u->UART_MSR & MSR_CTS); i++)
		_sleep(1);

	bool ok = false;
	for (u32 i = 0; i < 3 && !ok; i++)
		ok = _cmd(OP_RESET, NULL, 0, BT_RESET_MS, NULL);
	if (!ok)
		return BT_BOOT_FAILED;
	_sleep(100);

	_uart_flush(FCR_TRIG8);
	_flow_control();
	bool fast = !_job->slow && _baud_up();

	int patched = _patch_load((const u8 *)_job->hcd, _job->hcd_size);
	if (patched < 0)
		return BT_BOOT_BAD_PATCH;
	if (patched) {
		// It restarted, at the slow rate.
		_uart_cfg(115200, 0);
		_uart_flush(FCR_TRIG8);
		_flow_control();
		if (!_cmd(OP_RESET, NULL, 0, BT_RESET_MS, NULL))
			return BT_BOOT_BAD_PATCH;
		_sleep(100);
		fast = !_job->slow && _baud_up();
	}

	// The console's own address, so controllers paired in HOS call us.
	if (_job->has_host)
		_cmd(OP_WRITE_BDADDR, (const void *)_job->host, 6, 500, NULL);

	if (_cmd(OP_READ_BDADDR, NULL, 0, 500, ret))
		memcpy((void *)_job->local, ret, 6);
	else if (fast)
		return BT_BOOT_TOO_FAST;

	_job->acl_credits = 1;
	if (_cmd(OP_READ_BUFFER, NULL, 0, 500, ret) && (ret[3] | ret[4] << 8))
		_job->acl_credits = ret[3] | ret[4] << 8;

	static const u8 mask[8] = { 0xFF, 0xFF, 0xFB, 0xFF, 0x07, 0xF8, 0xBF, 0x1D };
	static const u8 one = 1;
	static const u8 page_scan = 0x02;
	static const u8 page_activity[4] = { 0x00, 0x01, 0x12, 0x00 };
	// Allow role switch and sniff.
	static const u8 policy[2] = { 0x05, 0x00 };
	static const struct { u16 op; const u8 *packet; u8 n; } init[] = {
		{ OP_SET_EVENT_MASK, mask, 8 },
		{ OP_SSP_MODE,       &one, 1 },
		{ OP_INQUIRY_MODE,   &one, 1 },
		{ OP_LINK_POLICY,    policy, 2 },
		{ OP_PAGE_SCAN_ACT,  page_activity, 4 },
		{ OP_PAGE_SCAN_TYPE, &one, 1 },
		{ OP_SCAN_ENABLE,    &page_scan, 1 },
	};
	for (u32 i = 0; i < ARRAY_SIZE(init); i++)
		_cmd(init[i].op, init[i].packet, init[i].n, 500, NULL);

	return _job->abort ? BT_BOOT_FAILED : BT_BOOT_OK;
}

void bt_boot_run(bt_boot_t *job, void (*service)(void))
{
	_job = job;
	_service = service;
	_ticked = get_tmr_us();

	u32 seq = job->seq;
	job->result = _bring_up();
	job->done = seq;
	bpmp_mmu_maintenance(BPMP_MMU_MAINT_CLEAN_WAY, false);
}
