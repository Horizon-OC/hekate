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

#ifndef _GUI_FROST_H_
#define _GUI_FROST_H_

#include <bdk.h>
#include <libs/lvgl/lvgl.h>

/* True if a panel made now can be frosted: it's on, and there is a wallpaper
 * layer for VIC to blur. */
bool gui_frost_ready(void);

/* For the display path: the layer to composite under the UI instead of the
 * wallpaper 'frame', with blur where the UI is frosted. Stores its size. */
u32 gui_frost_backdrop(u32 frame, u32 *width, u32 *height);

/* Before the wallpaper layer goes away. */
void gui_frost_backdrop_off(void);

/* Strength 0 - 10, 0 is off. Starts or stops following the wallpaper. */
void gui_frost_set_strength(u32 strength);

/* Opacity of the tint over the blur for the current strength. */
void gui_frost_suspend(bool suspend);
u8 gui_frost_tint_opa(void);

/* Current wallpaper frame, or 0. */
u32 gui_wallpaper_frame(void);

#endif
