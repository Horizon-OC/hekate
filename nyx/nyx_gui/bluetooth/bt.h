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

#ifndef _BT_H_
#define _BT_H_

#include <utils/types.h>

#define BT_DEV_MAX 8
#define BT_LINK_MAX 2

typedef enum {
    BT_OFF,
    BT_FAILED,
    BT_IDLE,
    BT_SCANNING,
    BT_NAMING,
    BT_CONNECTING,
    BT_SECURING,
    BT_CHANNELS,
    BT_SETUP,
    BT_READY,
} gui_bt_state_t;

typedef enum {
    BT_PAD_UNKNOWN,
    BT_PAD_JOYCON_L,
    BT_PAD_JOYCON_R,
    BT_PAD_PRO,
} gui_bt_pad_t;

typedef struct {
    u8 addr[6];
    u32 cod;
    s8 rssi;
    u8 psrm;
    u16 clock_off;
    char name[40];
    bool named;
} gui_bt_dev_t;

typedef struct {
    gui_bt_pad_t type;
    u32 buttons;
    u16 stick[4];
    u8 batt;
    u32 reports;
} gui_bt_pad_state_t;

// The BPMP does the slow part. Never blocks for long: call it until it returns 1 (up) or -1 (failed).
int gui_bt_open(void);
bool gui_bt_opening(void);
void gui_bt_close(void);
void gui_bt_poll(void);

void gui_bt_scan(void);
bool gui_bt_connect(u32 idx);

gui_bt_state_t gui_bt_state(void);
u32 gui_bt_dev_count(void);
const gui_bt_dev_t *gui_bt_dev(u32 idx);

bool gui_bt_linked(const u8 *addr);
gui_bt_state_t gui_bt_link_state(u32 i);
const gui_bt_dev_t *gui_bt_link_dev(u32 i);
const gui_bt_pad_state_t *gui_bt_link_pad(u32 i);

#endif
