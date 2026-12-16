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

#ifndef _GUI_WALLPAPER_H_
#define _GUI_WALLPAPER_H_

void wallpaper_init();

bool wallpaper_active();

bool gui_wallpaper_layer(const void *frame);

void gui_wallpaper_sync(void);
void gui_vic_prepare(void);
void gui_wallpaper_hold(bool hold);

// For a wallpaper that is read from the SD card as it plays. Block it while
// something else owns the card.
void gui_wallpaper_sd_block(bool block);
bool gui_wallpaper_readable();

/* True once VIC can be used. */
bool gui_vic_ready(void);

#endif
