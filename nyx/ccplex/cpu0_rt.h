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

static inline void dsb(void) { __asm__ volatile("dsb sy" ::: "memory"); }
static inline void isb(void) { __asm__ volatile("isb" ::: "memory"); }

static inline void clean_range(unsigned int start, unsigned int len)
{
    for (unsigned long a = start & ~63u; a < (unsigned long)start + len; a += 64)
        __asm__ volatile("dc cvac, %0" :: "r"(a) : "memory");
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
    unsigned long clidr;
    __asm__ volatile("mrs %0, clidr_el1" : "=r"(clidr));
    unsigned int loc = (clidr >> 24) & 7;

    for (unsigned int lvl = 0; lvl < loc; lvl++)
    {
        unsigned int ctype = (clidr >> (lvl * 3)) & 7;
        if (ctype < 2)
            continue;

        __asm__ volatile("msr csselr_el1, %0" :: "r"((unsigned long)(lvl << 1)));
        isb();

        unsigned long ccsidr;
        __asm__ volatile("mrs %0, ccsidr_el1" : "=r"(ccsidr));
        unsigned int line_log2 = (ccsidr & 7) + 4;
        unsigned int ways = ((ccsidr >> 3) & 0x3FF) + 1;
        unsigned int sets = ((ccsidr >> 13) & 0x7FFF) + 1;
        unsigned int way_shift = 32 - ceil_log2(ways);

        for (unsigned int set = 0; set < sets; set++)
            for (unsigned int way = 0; way < ways; way++)
            {
                unsigned long sw = (way << way_shift) | (set << line_log2) | (lvl << 1);
                __asm__ volatile("dc cisw, %0" :: "r"(sw) : "memory");
            }
    }
    dsb();
}

extern unsigned long long cpu0_ttb_l1[4];

void cpu0_mmu_enable(const unsigned long long *l1); // cpu0_start.S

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
