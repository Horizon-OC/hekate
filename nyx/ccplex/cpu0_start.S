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
    mrc     p15, 0, r0, c0, c0, 5       @ MPIDR
    and     r0, r0, #0xFF
    cmp     r0, #0
    bne     park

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
