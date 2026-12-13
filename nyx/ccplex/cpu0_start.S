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

#include <memory_map.h>

    .syntax unified
    .arm
    .section .text.entry, "ax"
    .global _start
_start:
    mrrc    p15, 1, r0, r1, c15         @ CPUECTLR
    orr     r0, r0, #(1 << 6)           @ SMPEN: coherency, before any caching
    mcrr    p15, 1, r0, r1, c15
    isb

    mrc     p15, 0, r0, c0, c0, 5       @ MPIDR
    and     r0, r0, #0xFF
    cmp     r0, #0
    bne     secondary_start

    ldr     r0, =cpu0_vectors           @ VBAR: exceptions use our table
    mcr     p15, 0, r0, c12, c0, 0

    ldr     sp, =CPU0_STACK_TOP

    @ enable NEON
    mrc     p15, 0, r0, c1, c0, 2       @ CPACR
    orr     r0, r0, #(0xF << 20)        @ full access to cp10, cp11
    mcr     p15, 0, r0, c1, c0, 2
    isb
    mov     r0, #(1 << 30)              @ FPEXC.EN
    vmsr    fpexc, r0

    ldr     r0, =__bss_start
    ldr     r1, =__bss_end
    mov     r2, #0
1:  cmp     r0, r1
    bhs     2f
    str     r2, [r0], #4
    b       1b
2:
    bl      cpu0_main

park:
    wfe
    b       park

secondary_start:
    mov     r6, r0                      @ core number
    ldr     r0, =cpu0_vectors
    mcr     p15, 0, r0, c12, c0, 0

    mov     r0, #0
    mcr     p15, 0, r0, c8, c7, 0       @ TLBIALL
    mcr     p15, 0, r0, c7, c5, 0       @ ICIALLU
    mcr     p15, 0, r0, c7, c5, 6       @ BPIALL
    mcr     p15, 0, r0, c2, c0, 2       @ TTBCR
    mov     r0, #1
    mcr     p15, 0, r0, c3, c0, 0       @ DACR
    ldr     r0, =cpu1_ttbr0
    ldr     r0, [r0]
    mcr     p15, 0, r0, c2, c0, 0       @ TTBR0
    dsb
    isb

    mrc     p15, 0, r0, c1, c0, 0       @ SCTLR: MMU, D-cache, I-cache, branch prediction
    orr     r0, r0, #(1 << 0)
    orr     r0, r0, #(1 << 2)
    orr     r0, r0, #(1 << 11)
    orr     r0, r0, #(1 << 12)
    mcr     p15, 0, r0, c1, c0, 0
    isb

    cmp     r6, #1
    ldreq   sp, =CPU1_STACK_TOP
    ldrne   sp, =WP_STACK_ADDR          @ CPU2 and CPU3: 2MB each
    subne   r0, r6, #1
    addne   sp, sp, r0, lsl #21

    mrc     p15, 0, r0, c1, c0, 2       @ CPACR
    orr     r0, r0, #(0xF << 20)
    mcr     p15, 0, r0, c1, c0, 2
    isb
    mov     r0, #(1 << 30)              @ FPEXC.EN
    vmsr    fpexc, r0

    mov     r0, r6
    bl      secondary_main
    b       park

    .global cpu1_offline
cpu1_offline:
    mrc     p15, 0, r0, c1, c0, 0       @ SCTLR
    bic     r0, r0, #(1 << 2)           @ D-cache off
    mcr     p15, 0, r0, c1, c0, 0
    isb

    mov     r0, #0
    mcr     p15, 2, r0, c0, c0, 0       @ CSSELR: L1 data
    isb
    mrc     p15, 1, r0, c0, c0, 0       @ CCSIDR
    and     r1, r0, #7
    add     r1, r1, #4                  @ set shift
    ubfx    r2, r0, #3, #10             @ ways - 1
    ubfx    r3, r0, #13, #15            @ sets - 1
    clz     r4, r2                      @ way shift
1:  mov     r5, r2
2:  lsl     r6, r5, r4
    orr     r6, r6, r3, lsl r1
    mcr     p15, 0, r6, c7, c14, 2      @ DCCISW
    subs    r5, r5, #1
    bge     2b
    subs    r3, r3, #1
    bge     1b
    dsb
    clrex

    mrrc    p15, 1, r0, r1, c15         @ CPUECTLR
    bic     r0, r0, #(1 << 6)           @ SMPEN off
    mcrr    p15, 1, r0, r1, c15
    isb
    dsb
3:  wfi
    b       3b

    .balign 32
    .global cpu0_vectors
cpu0_vectors:
    b       park                        @ reset, not used
    b       vec_undef
    b       vec_swi
    b       vec_pabt
    b       vec_dabt
    b       vec_other                   @ reserved
    b       vec_other                   @ IRQ
    b       vec_other                   @ FIQ

vec_undef:
    mov     r0, #1
    mov     r1, #0                      @ no fault status for undefined
    mov     r2, #0
    mov     r3, lr
    b       cpu0_fault

vec_swi:
    mov     r0, #4
    mov     r1, #0
    mov     r2, #0
    mov     r3, lr
    b       cpu0_fault

vec_pabt:
    mov     r0, #2
    mrc     p15, 0, r1, c5, c0, 1       @ IFSR
    mrc     p15, 0, r2, c6, c0, 2       @ IFAR
    mov     r3, lr
    b       cpu0_fault

vec_dabt:
    mov     r0, #3
    mrc     p15, 0, r1, c5, c0, 0       @ DFSR
    mrc     p15, 0, r2, c6, c0, 0       @ DFAR
    mov     r3, lr
    b       cpu0_fault

vec_other:
    mov     r0, #4
    mov     r1, #0
    mov     r2, #0
    mov     r3, lr
    b       cpu0_fault

    .ltorg
