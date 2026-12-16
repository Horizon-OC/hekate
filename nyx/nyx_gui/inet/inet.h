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

/* TCP over the Wi-Fi link: lwIP, polled. Calls block, pumping the link. */

#ifndef INET_H
#define INET_H

#include <utils/types.h>

// Called over and over while something waits. False cancels it.
typedef bool (*inet_idle_t)(void);

unsigned int inet_rand(void);

// Today's date as yyyymmdd, or 0 if the clock is obviously not set.
u32 inet_date(void);

// NULL once connected, otherwise why not. One connection at a time.
const char *inet_connect(const char *host, u16 port, inet_idle_t idle);
void inet_close(void);

// Neither blocks. The count, -1 if nothing moved, -2 if the connection is gone.
// inet_recv() returns 0 once the other side has closed and all of it was read.
int inet_send(const void *data, u32 len);
int inet_recv(void *data, u32 len);

// Services the link and calls idle. NULL, or why waiting should stop.
const char *inet_wait(inet_idle_t idle);
// Brings the interface up, for listening. inet_connect() does this itself.
bool inet_up(void);
// Forgets everything from the previous connection. For a new join.
void inet_reset(void);

#endif
