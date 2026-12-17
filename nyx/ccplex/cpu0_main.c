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

#include <display/nvdec.h>
#include <mem/heap.h>
#include <power/max7762x.h>
#include <soc/hw_init.h>

#include "cpu0_dfll.h"
#include "cpu0_host.h"
#include "cpu0_rt.h"

#define MBOX ((cpu0_mbox_t *)CPU0_MBOX_ADDR)

#define TTE_BLOCK   0x1ull
#define TTE_TABLE   0x3ull
#define TTE_ATTR(n) ((unsigned long long)(n) << 2)
#define TTE_INNER   (3ull << 8)  // Inner shareable.
#define TTE_AF      (1ull << 10)
#define TTE_XN      (1ull << 54)

#define BLOCK_SZ    0x200000ull  // 2MB.

enum { ATTR_DEVICE, ATTR_CACHED, ATTR_UNCACHED }; // As in MAIR.

unsigned long long cpu0_ttb_l1[4] __attribute__((aligned(64)));
static unsigned long long cpu0_ttb_l2[4][512] __attribute__((aligned(4096)));

static void _build_ttb(void)
{
    unsigned long long *l2 = &cpu0_ttb_l2[0][0];

    for (unsigned int i = 0; i < 4 * 512; i++)
    {
        unsigned long long base = i * BLOCK_SZ;
        unsigned long long tte  = base | TTE_BLOCK | TTE_AF;

        if (base >= 0xF5A00000ull || base == 0x40000000ull)
            tte |= TTE_ATTR(ATTR_UNCACHED) | TTE_INNER;
        else if (base >= 0x80000000ull)
            tte |= TTE_ATTR(ATTR_CACHED) | TTE_INNER;
        else
            tte |= TTE_ATTR(ATTR_DEVICE) | TTE_XN;

        l2[i] = tte;
    }

    for (unsigned int i = 0; i < 4; i++)
        cpu0_ttb_l1[i] = (unsigned long)&cpu0_ttb_l2[i][0] | TTE_TABLE;
}

static void _mmu_on(void)
{
    _build_ttb();
    dsb();

    clean_inval_dcache_all();
    __asm__ volatile("ic iallu" ::: "memory");
    dsb();
    isb();

    cpu0_mmu_enable(cpu0_ttb_l1);
}

void nyx_cpu0_main(void);
void hw_display_external_end(void);
void gui_gpu_ui_shutdown(void);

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

    nvdec_end();
    hw_display_external_end();
    gui_gpu_ui_shutdown();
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

    _mmu_on();
    MBOX->magic = CPU0_MBOX_MAGIC;
    _publish();

    heap_init((void *)CPU0_HEAP_ADDR);
    max7762x_cpu_pmic_version_set(MBOX->pmic_version);
    cpu0_dfll_enable();
    nyx_cpu0_main();
    _park();
}
