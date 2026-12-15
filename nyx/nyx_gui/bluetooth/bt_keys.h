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

#ifndef _BT_KEYS_H_
#define _BT_KEYS_H_

#include <utils/types.h>

u32 bt_keys_sync(void); // Returns how many attached Joy-Cons it took.
void bt_keys_load(void); // Stored keys and addresses, without asking the Joy-Cons.
void bt_keys_flush(void);

bool bt_keys_host(u8 *addr);
u8   bt_keys_type(const u8 *addr); /* 0: unknown */
bool bt_keys_get(const u8 *addr, u8 *key);
void bt_keys_add(const u8 *addr, const u8 *key, u8 type);
void bt_keys_flip(const u8 *addr);

#endif
