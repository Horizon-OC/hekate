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

#ifndef _GUI_BGM_H_
#define _GUI_BGM_H_

#include <bdk.h>
#include <libs/fatfs/ff.h>
#include <libs/lvgl/lvgl.h>

typedef struct _wav_info_t
{
	u16 channels;
	u16 bits;
	u32 sample_rate;
	u32 data_offset;
	u32 data_size;
} wav_info_t;

const char *wav_parse(FIL *fp, wav_info_t *info);

const char *bgm_set(const char *path);
bool bgm_is_current(const char *path);
void bgm_remove();

void bgm_boot_start();
bool bgm_forced(); // The music takes the place of any video's sound.

// A wallpaper with sound takes the place of the music.
bool bgm_video_start(u32 rate, u32 length_ms);
void bgm_video_sync(bool playing, u32 ms);
void bgm_video_stop();
bool bgm_clock_is_video();

// While the player owns the audio, music stays off and its volume applies.
// Speed of the clock a video with sound has to run at, 1000000 = real time.
u32 bgm_clock_ppm();
void bgm_player(bool on);
void bgm_player_no_audio(); // Plays the music, for a video without sound.
u32  bgm_get_volume();
void bgm_set_volume(u32 pct); // The one volume, for everything that makes sound.

void bgm_pause();
void bgm_resume();
void bgm_hold(bool hold); // For output changes, on top of pause.
// For menus that need the audio out of the way. Nests, pair every true with a false.
void bgm_suspend(bool suspend);

lv_res_t bgm_volume_dialog(lv_obj_t *btn);

#endif
