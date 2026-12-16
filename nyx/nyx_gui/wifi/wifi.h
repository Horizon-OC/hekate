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

/*
 * The CYW4356's WLAN side, on PCIe. The driver (ported from HWTest-RCM) runs
 * on a stack of its own: each wifi_poll() lets it go on until it next waits.
 */

#ifndef WIFI_H
#define WIFI_H

#include <utils/types.h>

typedef struct
{
	char ssid[33];
	s16 rssi;
	u8 channel;
	bool secured;
} wifi_net_t;

// Reads the firmware if it hasn't yet, which blocks, then starts a scan.
// Returns why it couldn't, or NULL.
const char *wifi_scan_start(void);

// Joins and gets an address. psk is empty for an open network.
const char *wifi_join_start(const char *ssid, const char *psk);

// 0 while it runs, 1 once done, -1 if it failed.
int wifi_poll(void);
const char *wifi_why(void);
const char *wifi_stage(void); // What a join is busy with.
u32 wifi_progress(void);      // And how far along it is, in percent.
u32 wifi_ip(void);            // 0 if it got none.
bool wifi_online(void);       // The ping came back.
const char *wifi_net_why(void);

u32 wifi_count(void);
void wifi_get(u32 i, wifi_net_t *net);

// Once connected with an address. Frames are whole ethernet frames.
void wifi_pump(void);
bool wifi_link_up(void);
int  wifi_rx(u8 *buf, u32 max);          // Its length, 0 if there is none.
int  wifi_tx(const u8 *frame, u32 len);  // -1 if it can't go right now.
void wifi_addrs(u32 *ip, u32 *mask, u32 *gw, u32 *dns, u8 *mac); // Host order.

void wifi_stop(void);
bool wifi_active(void); // Its rails must stay on.

#endif
