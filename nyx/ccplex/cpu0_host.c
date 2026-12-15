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

#include <string.h>

#include <bdk.h>
#include <mem/mariko_mtc.h>

#include "cpu0_host.h"
#include "bt_boot.h"
#include "../nyx_gui/config.h"
#include "../nyx_gui/gfx/gfx.h"

#define CPU0_START_MS 3000u
#define CPU0_STOP_MS  5000u

extern const u8 cpu0_blob_start[];
extern const u8 cpu0_blob_end[];

static u32 _log_sent;

static void _log_flush()
{
#ifdef DEBUG_UART_PORT
	volatile cpu0_log_t *lg = (volatile cpu0_log_t *)CPU0_LOG_ADDR;
	u32 len = lg->len;
	if (len > CPU0_LOG_TEXT)
		len = CPU0_LOG_TEXT;

	while (_log_sent < len)
	{
		u8 chunk[64];
		u32 n = 0;
		while (_log_sent < len && n < sizeof(chunk))
			chunk[n++] = (u8)lg->text[_log_sent++];
		uart_send(DEBUG_UART_PORT, chunk, n);
	}
#endif
}

static void __attribute__((noreturn)) _fail(const char *why)
{
	ccplex_powergate_cpu0();
	bpmp_mmu_maintenance(BPMP_MMU_MAINT_INVALID_WAY, false);
	_log_flush();

	volatile cpu0_mbox_t *mb = (volatile cpu0_mbox_t *)CPU0_MBOX_ADDR;

	gfx_init_ctxt((u32 *)IPL_FB_ADDRESS, 720, 1280, 720);
	gfx_con_init();
	display_init_window_a_pitch();
	display_backlight_brightness(150, 1000);

	EPRINTFARGS("%s", why);
	if (mb->state == CPU0_MBOX_FAULT)
		EPRINTFARGS("Kind %d\nStatus  %08x\nAddress %08x\nPC      %08x",
			mb->fault_kind, mb->fault_status, mb->fault_addr, mb->fault_pc);
	gfx_printf("\nPress ant button to power off.\n");

	btn_wait();
	power_set_state(POWER_OFF);

	while (true)
		bpmp_halt();
}

static void _handle_request(u32 req, u32 arg)
{
	ccplex_powergate_cpu0();
	bpmp_mmu_maintenance(BPMP_MMU_MAINT_INVALID_WAY, false);
	_log_flush();

	if (req == CPU0_REQ_CHAINLOAD)
	{
		RestoreMemoryClockRateMariko();
		hw_deinit(false);

		void (*payload_ptr)() = (void *)arg;
		(*payload_ptr)();
	}
	else if (req == CPU0_REQ_POWER)
		power_set_state((power_state_t)arg);

	_fail("Bad CPU0->BPMP request");
}

static u32 _start, _trained, _stopping;

static void _service()
{
	volatile cpu0_mbox_t *mb = (volatile cpu0_mbox_t *)CPU0_MBOX_ADDR;

	bpmp_mmu_maintenance(BPMP_MMU_MAINT_INVALID_WAY, false);
	_log_flush();

	if (mb->state == CPU0_MBOX_FAULT)
		_fail("CPU0 FAULT!");

	if (mb->req)
		_handle_request(mb->req, mb->req_arg);

	u32 now = get_tmr_ms();
	if (mb->stopping && !_stopping)
		_stopping = now;
	if (_stopping && now - _stopping > CPU0_STOP_MS)
		_fail("Failed to shut down");

	if (!mb->magic && now - _start > CPU0_START_MS)
		_fail("CPU0 did not start!");

	if (now - _trained >= EMC_PERIODIC_TRAIN_MS) {
		minerva_periodic_training();
		MarikoPeriodicTraining();
		_trained = now;
	}
}

void cpu0_host_run()
{
	volatile cpu0_mbox_t *mb = (volatile cpu0_mbox_t *)CPU0_MBOX_ADDR;
	u32 size = cpu0_blob_end - cpu0_blob_start;

	bt_boot_t *bt = (bt_boot_t *)CPU0_BT_ADDR;

	memset((void *)mb, 0, sizeof(cpu0_mbox_t));
	memset(bt, 0, sizeof(bt_boot_t));
	memset((void *)CPU0_LOG_ADDR, 0, sizeof(cpu0_log_t));
	_log_sent = 0;
	// Read before CPU0 starts CL-DVFS on the PMIC's bus. this is needed as otherwise a race will occur between CL-DVFS and UI
	mb->pmic_version = max7762x_cpu_pmic_version();
	memcpy((void *)CPU0_IMG_BASE, cpu0_blob_start, size);
	bpmp_mmu_maintenance(BPMP_MMU_MAINT_CLEAN_WAY, false);

	ccplex_boot_cpu0(CPU0_IMG_BASE, false); // AArch64.

	_start = get_tmr_ms();
	_trained = _start;
	_stopping = 0;

	while (true)
	{
		_service();

		if (bt->seq != bt->done)
			bt_boot_run(bt, _service);

		usleep(1000);
	}
}
