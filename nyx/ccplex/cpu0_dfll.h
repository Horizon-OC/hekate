/*
 * Copyright (c) 2026 Souldbminer and Lightos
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

#ifndef CPU0_DFLL_H
#define CPU0_DFLL_H

void cpu0_dfll_enable(void);

void cpu0_dfll_tick(void);

unsigned int cpu0_dfll_cpu_mv(void);

/*
 * MHz. Erista: 612, 1020, 1581, 1785. Mariko: 1020, 1785, 1963, 2193, 2397.
 * Anything else is 1020.
 */
void cpu0_dfll_set_mhz(unsigned int mhz);

void cpu0_dfll_disable(void);

#endif /* CPU0_DFLL_H */
