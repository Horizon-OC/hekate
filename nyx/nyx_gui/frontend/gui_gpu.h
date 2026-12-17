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

#ifndef _GUI_GPU_H_
#define _GUI_GPU_H_

#include <utils/types.h>
#include <libs/lvgl/lvgl.h>

void gui_gpu_ui_start(void);
void gui_gpu_ui_shutdown(void);
u32 gui_gpu_ui_active(void);
void gui_gpu_ui_dirty(s32 x1, s32 y1, s32 x2, s32 y2);
u32 gui_gpu_ui_present(void);

u32 gui_gpu_ui_frost(u32 frame, u32 out, const lv_area_t *areas, const lv_area_t *coords,
	const u16 *radii, u32 count, u32 strength);

void gui_wallpaper_sync(void);


#endif
