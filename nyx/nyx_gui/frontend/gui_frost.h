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

/* Takes a blurred copy of a wallpaper frame (1280x720 ARGB) for frosted
 * panels to draw. Returns false if there is no frame. */
bool gui_frost_capture(u32 frame);

/* For the display path: the layer to composite under the UI instead of the
 * wallpaper 'frame'. While a frosted object covers the screen that is a blur
 * of it, and its size is stored. Otherwise it's the frame itself. */
u32 gui_frost_backdrop(u32 frame, u32 *width, u32 *height);

/* TEMPORARY: average time of one backdrop blur since the last call, 0 if there
 * was none. */
u32 gui_frost_blur_us(void);

/* Before the wallpaper layer goes away. */
void gui_frost_backdrop_off(void);

/* Strength 0 - 10, 0 is off. Starts or stops following the wallpaper. */
void gui_frost_set_strength(u32 strength);

/* Opacity of the tint over the blur for the current strength. */
u8 gui_frost_tint_opa(void);

/* Current wallpaper frame, or 0. */
u32 gui_wallpaper_frame(void);

#endif
