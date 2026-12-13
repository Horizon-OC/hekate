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

#include <mem/heap.h>
#include <soc/hw_init.h>

#include "cpu0_dfll.h"
#include "cpu0_host.h"
#include "cpu0_rt.h"
#include "cpu1.h"

#define MBOX ((cpu0_mbox_t *)CPU0_MBOX_ADDR)

void nyx_cpu0_main(void);
void hw_display_external_end(void);

static void _publish(void)
{
    clean_range(CPU0_MBOX_ADDR, sizeof(cpu0_mbox_t));
}

static void __attribute__((noreturn)) _park(void)
{
    for (;;)
        __asm__ volatile("wfe");
}

void nyx_cpu0_request(u32 req, u32 arg)
{
    MBOX->stopping = 1;
    _publish();

    cpu1_decoder_stop();
    hw_display_external_end();
    cpu0_dfll_disable();
    hw_deinit_devices();

    clean_inval_dcache_all();
    MBOX->req_arg = arg;
    MBOX->req = req;
    _publish();
    _park();
}

void nyx_cpu0_power(u32 state)
{
    nyx_cpu0_request(CPU0_REQ_POWER, state);
}

void __attribute__((noreturn)) cpu0_fault(unsigned int kind, unsigned int status, unsigned int addr, unsigned int pc)
{
    if (MBOX->state == CPU0_MBOX_FAULT)
        _park();

    MBOX->fault_kind = kind;
    MBOX->fault_status = status;
    MBOX->fault_addr = addr;
    MBOX->fault_pc = pc;
    MBOX->state = CPU0_MBOX_FAULT;
    _publish();

    log_str("cpu0: EXCEPTION kind ");
    log_dec(kind);
    log_str(" status ");
    log_hex(status);
    log_str(" addr ");
    log_hex(addr);
    log_str(" pc ");
    log_hex(pc);
    log_str("\n");
    _park();
}

void cpu0_main(void)
{

    mmu_on();
    wr_sctlr(rd_sctlr() | (1u << 11));
    isb();
    MBOX->magic = CPU0_MBOX_MAGIC;
    _publish();

    heap_init((void *)CPU0_HEAP_ADDR);
    cpu0_dfll_enable();
    nyx_cpu0_main();
    _park();
}
