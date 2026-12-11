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

#ifndef BDK_AUDIO_H
#define BDK_AUDIO_H

#include <utils/types.h>

void audio_init(void);
void audio_deinit(void);
void audio_set_sample_rate(u32 rate);

/* Play a buffer of interleaved 16-bit stereo PCM */
bool audio_play_pcm(const s16 *samples, u32 frames);

/* Mute all audio outputs. */
void audio_mute_all(void);
void audio_unmute_all(void);
void audio_codec_w(u8 reg, u16 val);

typedef enum {
    AUDIO_OUTPUT_SPEAKERS = 0,
    AUDIO_OUTPUT_HEADPHONES = 1
} audio_output_t;

/* Switch the audio output between speaker/headphone jack */
void audio_switch_output(audio_output_t out);

#endif /* BDK_AUDIO_H */
