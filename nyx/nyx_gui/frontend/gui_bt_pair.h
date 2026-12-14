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

#ifndef GUI_BT_PAIR_H
#define GUI_BT_PAIR_H
#include "gui.h"
#include <input/joycon.h>
#include "../bluetooth/bt.h"

void gui_bt_pair_shutdown(void);
bool gui_bt_pair_active(void);
bool gui_bt_pair_waiting(void);
void gui_bt_pair_poll(void);
void gui_bt_pair_service(void);
void gui_bt_pair_dock_start(void);
void gui_bt_pair_dock_stop(void);
void gui_bt_pair_show(void);
void gui_bt_pair_menu_toggle(void);
void gui_bt_pair_sync_keys(void);
jc_gamepad_rpt_t *gui_bt_pair_merge(jc_gamepad_rpt_t *wired);

#endif
