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

#include <soc/bpmp.h>
#include <soc/ccplex.h>
#include <soc/irq.h>
#include <mem/mariko_mtc.h>
#include <mem/minerva.h>

#include "cpu0_rt.h"

void cpu0_dcache_clean(u32 start, u32 len) {
    clean_range(start, len);
}

void cpu0_dcache_inval(u32 start, u32 len) {
    for (unsigned long a = start; a < (unsigned long)start + len; a += 64)
        __asm__ volatile("dc ivac, %0" :: "r"(a) : "memory");
    dsb();
}

void bpmp_mmu_maintenance(u32 op, bool force)
{
    (void)op;
    (void)force;
    clean_inval_dcache_all();
}

void bpmp_usleep(u32 us)
{
    unsigned int start = cpu0_time_us();
    while ((unsigned int)(cpu0_time_us() - start) < us)
        ;
}

void bpmp_halt(void)
{
    for (;;)
        __asm__ volatile("wfi");
}

void bpmp_mmu_enable(void) {}
void bpmp_mmu_disable(void) {}

void bpmp_clk_rate_get() {}
void bpmp_clk_rate_relaxed(bool enable)
{
    (void)enable;
}
void bpmp_clk_rate_set(bpmp_freq_t fid)
{
    (void)fid;
}

void ccplex_boot_cpu0(u32 entry, bool lock)
{
    (void)entry;
    (void)lock;
}
void ccplex_boot_cpu0_a32(u32 entry, bool lock)
{
    (void)entry;
    (void)lock;
}
void ccplex_powergate_cpu0()
{
}

void irq_wait_event(u32 irq)
{
    (void)irq;
    log_str("cpu0: irq_wait_event is not supported on CPU0\n");
}

void MarikoTrainMemory(bool *out_did_training)
{
    if (out_did_training)
        *out_did_training = false;
}

int minerva_init(minerva_str_t *mtc_str)
{
    (void)mtc_str;
    return 0;
}
void minerva_deinit() {}
void minerva_change_freq(minerva_freq_t freq)
{
    (void)freq;
}
void minerva_periodic_training() {}

void __attribute__((noreturn)) abort(void)
{
    log_str("cpu0: abort\n");
    for (;;)
        __asm__ volatile("wfe");
}
