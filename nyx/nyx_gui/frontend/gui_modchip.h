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

#ifndef _GUI_MODCHIP_H_
#define _GUI_MODCHIP_H_

#include <libs/lvgl/lvgl.h>

/* Picofly modchip window: firmware info, update and rollback, chip reset,
 * SD loader backup. Protocol from modchip-toolbox (RP2040 over eMMC BOOT0). */
lv_res_t create_win_modchip(lv_obj_t *btn);

#endif
