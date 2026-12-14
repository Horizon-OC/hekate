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

#ifndef CPU0_MBOX_H
#define CPU0_MBOX_H

#include <memory_map.h>

#define CPU0_LOG_TEXT    2048u

#define CPU0_MBOX_MAGIC  0x30555043u  /* 'CPU0' */
#define CPU0_MBOX_FAULT  0x544C4146u  /* 'FALT' */

#define CPU0_REQ_CHAINLOAD 1u         /* payload address BPMP jumps to */
#define CPU0_REQ_POWER     2u         /* power_state_t                 */

typedef struct {
    volatile unsigned int len;        /* bytes of text written so far          */
    char text[CPU0_LOG_TEXT];
} cpu0_log_t;

typedef struct {
    volatile unsigned int magic;
    volatile unsigned int state;        /* CPU0_MBOX_FAULT after an exception  */
    volatile unsigned int fault_kind;   /* 1 undef, 2 prefetch, 3 data, 4 other */
    volatile unsigned int fault_status; /* DFSR or IFSR                        */
    volatile unsigned int fault_addr;   /* DFAR or IFAR                        */
    volatile unsigned int fault_pc;
    volatile unsigned int req;          /* CPU0_REQ_*, CPU0 stops after it     */
    volatile unsigned int req_arg;
    volatile unsigned int stopping;     /* set once shutdown has begun         */
    volatile unsigned int pmic_version; /* CPU PMIC revision, read by the BPMP */
} cpu0_mbox_t;

#endif /* CPU0_MBOX_H */
