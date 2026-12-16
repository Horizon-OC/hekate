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
// how fast audio runs compared to set rate. 1000000 = exact.
u32  audio_get_rate_ppm(void);

#define AUDIO_STREAM_HALF_FRAMES 8192u
bool audio_stream_start(void);
bool audio_stream_ready(void);
u32  audio_stream_put(const s16 *samples, u32 frames);
void audio_stream_stop(void);

bool audio_bgm_start(const s16 *pcm, u32 bytes, u32 sample_rate);
void audio_bgm_stop(void);

void audio_set_digital_volume(u32 pct);

/* Mute all audio outputs. */
void audio_mute_all(void);
void audio_unmute_all(void);
void audio_codec_w(u8 reg, u16 val);

typedef enum {
    AUDIO_OUTPUT_SPEAKERS = 0,
    AUDIO_OUTPUT_HEADPHONES = 1
} audio_output_t;

/* Another output (DisplayPort) taking over from I2S. */
typedef struct {
    bool (*start)(const void *buf, u32 bytes, u32 rate); /* loops buf */
    void (*stop)(void);
    u32  (*position)(void);                              /* bytes into buf */
} audio_ext_t;

/* NULL switches back. */
void audio_set_external(const audio_ext_t *ext);

/* Switch the audio output between speaker/headphone jack */
void audio_switch_output(audio_output_t out);

#endif /* BDK_AUDIO_H */
