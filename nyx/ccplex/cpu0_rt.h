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

#ifndef CPU0_RT_H
#define CPU0_RT_H

#include "cpu0_mbox.h"

#define SCTLR_M   (1u << 0)
#define SCTLR_C   (1u << 2)
#define SCTLR_I   (1u << 12)

static unsigned int cpu0_ttb[4096] __attribute__((aligned(16384)));

static inline unsigned int rd_sctlr(void)
{
    unsigned int v;
    __asm__ volatile("mrc p15, 0, %0, c1, c0, 0" : "=r"(v));
    return v;
}

static inline void wr_sctlr(unsigned int v)
{
    __asm__ volatile("mcr p15, 0, %0, c1, c0, 0" :: "r"(v) : "memory");
}

static inline void dsb(void) { __asm__ volatile("dsb sy" ::: "memory"); }
static inline void isb(void) { __asm__ volatile("isb sy" ::: "memory"); }

static inline void dccmvac(unsigned int a)
{
    __asm__ volatile("mcr p15, 0, %0, c7, c10, 1" :: "r"(a) : "memory");
}

static inline void dccisw(unsigned int v)
{
    __asm__ volatile("mcr p15, 0, %0, c7, c14, 2" :: "r"(v) : "memory");
}

static inline void clean_range(unsigned int start, unsigned int len)
{
    for (unsigned int a = start & ~63u; a < start + len; a += 64)
        dccmvac(a);
    dsb();
}

static inline unsigned int ceil_log2(unsigned int v)
{
    unsigned int n = 0;
    while ((1u << n) < v)
        n++;
    return n;
}

static inline void clean_inval_dcache_all(void)
{
    unsigned int clidr;
    __asm__ volatile("mrc p15, 1, %0, c0, c0, 1" : "=r"(clidr));
    unsigned int loc = (clidr >> 24) & 7;

    for (unsigned int lvl = 0; lvl < loc; lvl++)
    {
        unsigned int ctype = (clidr >> (lvl * 3)) & 7;
        if (ctype < 2)
            continue;

        __asm__ volatile("mcr p15, 2, %0, c0, c0, 0" :: "r"(lvl << 1)); /* CSSELR */
        isb();

        unsigned int ccsidr;
        __asm__ volatile("mrc p15, 1, %0, c0, c0, 0" : "=r"(ccsidr));
        unsigned int line_log2 = (ccsidr & 7) + 4;
        unsigned int ways = ((ccsidr >> 3) & 0x3FF) + 1;
        unsigned int sets = ((ccsidr >> 13) & 0x7FFF) + 1;
        unsigned int way_shift = 32 - ceil_log2(ways);

        for (unsigned int set = 0; set < sets; set++)
            for (unsigned int way = 0; way < ways; way++)
                dccisw((way << way_shift) | (set << line_log2) | (lvl << 1));
    }
    dsb();
}

/* 1:1 map: DRAM cacheable, DMA-shared memory not cacheable, the rest device. */
static inline void build_ttb(void)
{
    for (unsigned int i = 0; i < 4096; i++)
    {
        unsigned int base = i << 20;
        if (i >= 0xF5Au || i == 0x400u)
            /* Framebuffers, USB buffers and IRAM: drivers hand these to DMA engines
             * without cache maintenance, so they are Normal non-cacheable. */
            cpu0_ttb[i] = base | 0x11C02u;
        else if (i >= 2048u)
            cpu0_ttb[i] = base | 0x11C0Eu;  /* Normal, WB WA, shareable, AP full */
        else
            cpu0_ttb[i] = base | 0x00C12u;  /* Device nGnRnE, XN                 */
    }
}

static inline void mmu_on(void)
{
    build_ttb();
    dsb();

    __asm__ volatile("mcr p15, 0, %0, c8, c7, 0" :: "r"(0) : "memory"); /* TLBIALL */
    __asm__ volatile("mcr p15, 0, %0, c7, c5, 0" :: "r"(0) : "memory"); /* ICIALLU */
    __asm__ volatile("mcr p15, 0, %0, c7, c5, 6" :: "r"(0) : "memory"); /* BPIALL  */
    clean_inval_dcache_all();
    isb();

    __asm__ volatile("mcr p15, 0, %0, c2, c0, 2" :: "r"(0)); /* TTBCR*/
    __asm__ volatile("mcr p15, 0, %0, c3, c0, 0" :: "r"(1)); /* DACR */
    __asm__ volatile("mcr p15, 0, %0, c2, c0, 0" :: "r"((unsigned int)cpu0_ttb | 0x09u)); /* TTBR0, WB WA */
    dsb();
    isb();

    wr_sctlr(rd_sctlr() | SCTLR_M | SCTLR_C | SCTLR_I);
    isb();
}

#define CPU0_TMR_TIMERUS_CNTR  0x60005010u

static inline unsigned int cpu0_time_us(void)
{
    return *(volatile unsigned int *)CPU0_TMR_TIMERUS_CNTR;
}

static inline cpu0_log_t *cpu0_log(void)
{
    return (cpu0_log_t *)CPU0_LOG_ADDR;
}

static inline void log_str(const char *s)
{
    cpu0_log_t *log = cpu0_log();
    unsigned int n = log->len;
    while (*s && n < CPU0_LOG_TEXT) {
        log->text[n++] = *s++;
    }

    log->len = n;
    clean_range(CPU0_LOG_ADDR, sizeof(unsigned int) + n);
}

static inline void log_hex(unsigned int v)
{
    char buf[11] = "0x00000000";
    for (int i = 0; i < 8; i++) {
        unsigned int d = (v >> ((7 - i) * 4)) & 0xF;
        buf[2 + i] = (char)(d < 10 ? '0' + d : 'a' + d - 10);
    }
    log_str(buf);
}

static inline void log_dec(unsigned int v)
{
    char buf[12];
    int i = 11;
    buf[i] = 0;
    do {
        buf[--i] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    log_str(&buf[i]);
}

#endif /* CPU0_RT_H */
