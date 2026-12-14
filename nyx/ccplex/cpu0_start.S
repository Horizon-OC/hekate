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

#define CPUECTLR_EL1    S3_1_C15_C2_1
#define SMPEN           (1 << 6)

#define SCTLR_M         (1 << 0)
#define SCTLR_A         (1 << 1)
#define SCTLR_C         (1 << 2)
#define SCTLR_I         (1 << 12)
#define SCTLR_WXN       (1 << 19)

#define MAIR_VALUE      0x0044FF00
#define TCR_VALUE       0x80813520

    .section .text.entry, "ax"
    .global _start
_start:
    mrs     x0, CPUECTLR_EL1
    orr     x0, x0, #SMPEN              // Coherency, before any caching.
    msr     CPUECTLR_EL1, x0
    isb

    msr     cptr_el3, xzr               // No FP/NEON traps.
    ldr     x0, =cpu0_vectors
    msr     vbar_el3, x0
    isb

    mrs     x0, mpidr_el1
    and     x0, x0, #0xFF
    cbnz    x0, secondary_start

    ldr     x0, =CPU0_STACK_TOP
    mov     sp, x0

    ldr     x0, =__bss_start
    ldr     x1, =__bss_end
1:  cmp     x0, x1
    b.hs    2f
    str     xzr, [x0], #8
    b       1b
2:
    bl      cpu0_main

park:
    wfe
    b       park

secondary_start:
    mov     x19, x0                     // Core number.

    tlbi    alle3
    ic      iallu
    dsb     sy
    isb

    ldr     x0, =cpu0_ttb_l1
    bl      cpu0_mmu_enable

    ldr     x0, =CPU1_STACK_TOP
    cmp     x19, #1
    b.eq    3f
    ldr     x0, =WP_STACK_ADDR          // CPU2 and CPU3: 2MB each.
    sub     x1, x19, #1
    add     x0, x0, x1, lsl #21
3:  mov     sp, x0

    mov     w0, w19
    bl      secondary_main
    b       park

/* void cpu0_mmu_enable(const u64 *table). Uses no stack. */
    .section .text.cpu0_mmu_enable, "ax"
    .global cpu0_mmu_enable
cpu0_mmu_enable:
    ldr     x1, =MAIR_VALUE
    msr     mair_el3, x1
    ldr     x1, =TCR_VALUE
    msr     tcr_el3, x1
    msr     ttbr0_el3, x0
    isb
    tlbi    alle3
    dsb     sy
    isb

    mrs     x1, sctlr_el3
    mov     x2, #(SCTLR_M | SCTLR_C | SCTLR_I)
    orr     x1, x1, x2
    bic     x1, x1, #SCTLR_A
    bic     x1, x1, #SCTLR_WXN
    msr     sctlr_el3, x1
    isb
    ret

    .section .text.cpu1_offline, "ax"
    .global cpu1_offline
cpu1_offline:
    mrs     x0, sctlr_el3
    bic     x0, x0, #SCTLR_C            // D-cache off.
    msr     sctlr_el3, x0
    isb

    msr     csselr_el1, xzr             // L1 data.
    isb
    mrs     x0, ccsidr_el1
    and     w1, w0, #7
    add     w1, w1, #4                  // Set shift.
    ubfx    w2, w0, #3, #10             // Ways - 1.
    ubfx    w3, w0, #13, #15            // Sets - 1.
    clz     w4, w2                      // Way shift.
1:  mov     w5, w2
2:  lsl     w6, w5, w4
    lsl     w7, w3, w1
    orr     w6, w6, w7
    dc      cisw, x6
    subs    w5, w5, #1
    b.ge    2b
    subs    w3, w3, #1
    b.ge    1b
    dsb     sy
    clrex

    mrs     x0, CPUECTLR_EL1
    bic     x0, x0, #SMPEN
    msr     CPUECTLR_EL1, x0
    isb
    dsb     sy
3:  wfi
    b       3b

/* cpu0_fault(kind, ESR, fault address, PC) */
    .macro  fault_entry kind
    .balign 128
    mov     w0, #\kind
    b       fault_common
    .endm

    .section .text.cpu0_vectors, "ax"
    .balign 2048
    .global cpu0_vectors
cpu0_vectors:
    .rept   4                           // Sync, IRQ, FIQ and SError, four times.
    fault_entry 0
    fault_entry 4
    fault_entry 4
    fault_entry 4
    .endr

fault_common:
    mrs     x1, esr_el3
    mrs     x2, far_el3
    mrs     x3, elr_el3
    cbnz    w0, 2f
    lsr     w4, w1, #26                 // Exception class.
    mov     w0, #1
    cbz     w4, 2f
    mov     w0, #2
    and     w5, w4, #0x3E
    cmp     w5, #0x20
    b.eq    2f
    mov     w0, #3
    cmp     w5, #0x24
    b.eq    2f
    mov     w0, #4
2:  b       cpu0_fault

    .ltorg
