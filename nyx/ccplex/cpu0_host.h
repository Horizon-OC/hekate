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

#ifndef _CPU0_HOST_H_
#define _CPU0_HOST_H_

#include <utils/types.h>

#include "cpu0_mbox.h"

#ifdef NYX_CPU0_IMAGE
void nyx_cpu0_request(u32 req, u32 arg) __attribute__((noreturn));
#else
void cpu0_host_run() __attribute__((noreturn));
#endif

#endif
