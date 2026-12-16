/*
 * Copyright (c) 2026 Baptiste. M.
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

#ifndef BT_BOOT_H
#define BT_BOOT_H

#include <utils/types.h>

enum { BT_BOOT_OK, BT_BOOT_FAILED, BT_BOOT_BAD_PATCH, BT_BOOT_TOO_FAST };

typedef struct
{
	// CPU0.
	volatile u32 seq; // A new one starts it.
	volatile u32 abort;
	u32 hcd, hcd_size; // The firmware patch, 0 for none.
	u32 slow, has_host;
	u8 host[6];
	u32 keep_wlan; // Wi-Fi is up: its reset line stays.
	u8 pad0[64 - 8 * 4 - 4];
	// BPMP.
	volatile u32 done; // seq once over.
	u32 result, acl_credits;
	u8 local[6];
	u8 pad1[64 - 3 * 4 - 6];
} bt_boot_t;

void bt_boot_run(bt_boot_t *job, void (*service)(void));

#endif
