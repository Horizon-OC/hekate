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

#include <string.h>

#include <bdk.h>

#include "gui.h"
#include "gui_bgm.h"
#include "gui_wallpaper.h"
#include "../config.h"
#include "../video/video_player.h"
#include <libs/fatfs/ff.h>

/* ~15mins of 44.1khz stereo audio */
#define BGM_BUF_SZ (168 * SZ_1M)
#define BGM_CONV_SZ SZ_32K

#define BGM_CHUNK_SZ SZ_512K
#define BGM_CLEAR_SZ SZ_4M
#define BGM_LOAD_PERIOD  5
#define BGM_VIDEO_CHUNK  4800
#define BGM_DRIFT_MS     150

static s16* bgm_buf = NULL;
static u32 bgm_bytes = 0;
static u32 bgm_rate = 0;
static bool bgm_paused = false;
static bool bgm_held = false;
static u32 bgm_suspends = 0;
static u32 bgm_pos = 0;     // Where to go on from.
static u32 bgm_from = 0;    // Where the current output started,
static u32 bgm_started = 0; // and when.
static bool bgm_playing = false;
static bool bgm_video = false;     // The source is the wallpaper's audio track,
static bool bgm_video_run = false; // which only plays while the wallpaper does.
static bool bgm_player_on = false;
static u32 bgm_player_vol = 50;

// How much of the track has played since then, in ms. The output clock is a bit off.
static u32 _bgm_elapsed(u32 since)
{
	return (u64)(get_tmr_ms() - since) * audio_get_rate_ppm() / 1000000;
}

static u32 _bgm_volume()
{
	return bgm_player_on ? bgm_player_vol : n_cfg.bgm_volume;
}
static lv_task_t *bgm_wrap_task = NULL;
static lv_obj_t* bgm_vol_lbl = NULL;

static lv_task_t *load_task = NULL;
static FIL load_fp;
static bool load_open = false;
static bool load_unmount = false;
static char load_path[sizeof(((nyx_config *)0)->bgm_path)];
static wav_info_t load_wav;
static u32 load_file_size = 0;
static u32 load_frames = 0;
static u32 load_cleared = 0;
static u32 load_done = 0;

/*
 * A video's audio track that doesn't fit in the buffer is decoded as it plays:
 * the buffer becomes a ring that the output loops over, filled ahead of it. It
 * holds 48kHz, as anything else would be resampled once, when output starts.
 */
#define VS_RATE    48000
#define VS_RING    (VS_RATE * 128) // Frames.
#define VS_LEAD    (VS_RATE * 60)
#define VS_PREFILL (VS_RATE / 2)
#define VS_START_MS 400

static lv_task_t *vs_task = NULL;
static bool vs_filling = false; // Preparing to start at vs_from.
static bool vs_playing = false;
static u32 vs_from;     // Wallpaper time of the ring's first frame, in ms.
static u32 vs_started;
static u32 vs_length;   // One loop, in ms.
static u64 vs_loop;     // and in frames.
static u64 vs_loop_pos; // Of the next frame to write.
static u64 vs_written;
static u32 vs_step, vs_phase;
static s16 vs_prev[2], vs_cur[2];
static s16 vs_src[BGM_VIDEO_CHUNK * 2];
static u32 vs_src_count, vs_src_pos;
static bool vs_eof;

bool bgm_forced()
{
	return n_cfg.bgm_force && n_cfg.bgm_path[0];
}

bool bgm_clock_is_video()
{
	return bgm_video;
}

u32 bgm_clock_ppm()
{
	return bgm_video && (bgm_playing || vs_playing) ? audio_get_rate_ppm() : 1000000;
}

static void _vs_seek(u64 frame)
{
	vs_loop_pos = frame;
	vs_eof = video_audio_seek(frame * 1000 / VS_RATE) != 0;
	vs_src_count = vs_src_pos = 0;
	vs_phase = 2 << 16; // Two samples are needed to start.
	vs_prev[0] = vs_prev[1] = vs_cur[0] = vs_cur[1] = 0;
}

static void _vs_decode(u32 frames)
{
	while (frames--)
	{
		if (vs_loop_pos >= vs_loop)
			_vs_seek(0);

		while (!vs_eof && vs_phase >= 0x10000)
		{
			if (vs_src_pos == vs_src_count)
			{
				vs_src_pos = 0;
				vs_src_count = video_audio_read(vs_src, BGM_VIDEO_CHUNK);
				if (!vs_src_count)
				{
					// Silence up to where the picture loops.
					vs_eof = true;
					break;
				}
			}

			vs_prev[0] = vs_cur[0];
			vs_prev[1] = vs_cur[1];
			vs_cur[0] = vs_src[vs_src_pos * 2];
			vs_cur[1] = vs_src[vs_src_pos * 2 + 1];
			vs_src_pos++;
			vs_phase -= 0x10000;
		}

		s16 *out = bgm_buf + (u32)(vs_written % VS_RING) * 2;
		for (u32 c = 0; c < 2; c++)
			out[c] = vs_eof ? 0 : vs_prev[c] + (((s32)vs_cur[c] - vs_prev[c]) * (s32)(vs_phase >> 2) >> 14);

		if (!vs_eof)
			vs_phase += vs_step;
		vs_written++;
		vs_loop_pos++;
	}
}

static u64 _vs_played()
{
	return vs_playing ? (u64)_bgm_elapsed(vs_started) * VS_RATE / 1000 : 0;
}

static void _vs_step_task(void *unused)
{
	if ((!vs_filling && !vs_playing) || !gui_wallpaper_readable())
		return;

	if (vs_written >= _vs_played() + (vs_playing ? VS_LEAD : VS_PREFILL))
		return;

	_vs_decode(BGM_VIDEO_CHUNK);
	bpmp_mmu_maintenance(BPMP_MMU_MAINT_CLEAN_WAY, false);
}

static void _vs_halt()
{
	if (vs_playing)
	{
		audio_bgm_stop();
		audio_set_digital_volume(100);
	}

	vs_playing = false;
	vs_filling = false;
}

static void _vs_sync(u32 ms)
{
	if (vs_playing)
	{
		u32 at = vs_from + _bgm_elapsed(vs_started);
		u32 off = at > ms ? at - ms : ms - at;
		if (off < BGM_DRIFT_MS && _vs_played() < vs_written)
			return;

		_vs_halt();
	}

	if (!gui_wallpaper_readable())
		return;

	// Start a little ahead, so there is time to seek and decode.
	// The clock can also go back, when the picture gives up on catching up.
	if (!vs_filling || ms > vs_from + BGM_DRIFT_MS || vs_from > ms + VS_START_MS)
	{
		vs_from = ms + VS_START_MS;
		vs_written = 0;
		_vs_seek((u64)(vs_from % vs_length) * VS_RATE / 1000);
		vs_filling = true;
		return;
	}

	if (ms < vs_from || vs_written < VS_PREFILL)
		return;

	audio_set_digital_volume(_bgm_volume());
	vs_filling = false;
	vs_playing = audio_bgm_start(bgm_buf, VS_RING * 4, VS_RATE);
	vs_started = get_tmr_ms();
}

const char *wav_parse(FIL *fp, wav_info_t *info)
{
	char id[4];
	u32  size;
	UINT br;
	u16  format = 0;

	memset(info, 0, sizeof(wav_info_t));

	if (f_read(fp, id, 4, &br) != FR_OK || br != 4 || memcmp(id, "RIFF", 4))
		return "Not a RIFF file.";
	f_read(fp, &size, 4, &br);
	if (f_read(fp, id, 4, &br) != FR_OK || br != 4 || memcmp(id, "WAVE", 4))
		return "Not a WAVE file.";

	while (true)
	{
		if (f_read(fp, id, 4, &br) != FR_OK || br != 4)
			break;
		if (f_read(fp, &size, 4, &br) != FR_OK || br != 4)
			break;

		u32 start = f_tell(fp);
		if (!memcmp(id, "fmt ", 4))
		{
			u32 byte_rate;
			u16 block_align;
			f_read(fp, &format, 2, &br);
			f_read(fp, &info->channels, 2, &br);
			f_read(fp, &info->sample_rate, 4, &br);
			f_read(fp, &byte_rate, 4, &br);
			f_read(fp, &block_align, 2, &br);
			f_read(fp, &info->bits, 2, &br);
		}
		else if (!memcmp(id, "data", 4))
		{
			info->data_offset = start;
			info->data_size = size;
		}

		if (size > f_size(fp) - start)
			break;
		f_lseek(fp, start + size + (size & 1));
	}

	if (format != 1 || (info->bits != 8 && info->bits != 16) || info->channels == 0 || info->channels > 2 ||
		!info->sample_rate || !info->data_size)
		return "Unsupported WAV format.";

	f_lseek(fp, info->data_offset);

	return NULL;
}

static bool _bgm_read(FIL *fp, const wav_info_t *wav, s16 *out, u32 frames)
{
	UINT br;
	u32 frame_size = wav->channels * (wav->bits / 8);

	if (wav->bits == 16 && wav->channels == 2)
		return f_read(fp, out, frames * 4, &br) == FR_OK && br == frames * 4;

	u8 *conv = malloc(BGM_CONV_SZ);
	bool ok = true;

	while (frames && ok)
	{
		u32 num = MIN(frames, BGM_CONV_SZ / frame_size);
		ok = f_read(fp, conv, num * frame_size, &br) == FR_OK && br == num * frame_size;

		for (u32 i = 0; ok && i < num; i++)
		{
			for (u32 ch = 0; ch < 2; ch++)
			{
				u32 src = i * wav->channels + (wav->channels == 2 ? ch : 0);
				*out++ = wav->bits == 16 ? ((s16 *)conv)[src] : (s16)((conv[src] - 128) << 8);
			}
		}
		frames -= num;
	}

	free(conv);

	return ok;
}

static void _bgm_halt()
{
	_vs_halt();

	if (bgm_playing)
	{
		u32 played = (u64)_bgm_elapsed(bgm_started) * bgm_rate / 1000 * 4 % bgm_bytes;
		bgm_pos = (bgm_from + played) % bgm_bytes;
		bgm_playing = false;
	}

	if (bgm_wrap_task)
	{
		lv_task_del(bgm_wrap_task);
		bgm_wrap_task = NULL;
	}

	audio_bgm_stop();

	audio_set_digital_volume(100);
}

static void _bgm_play();

static void _bgm_wrap(void *unused)
{
	_bgm_halt();
	bgm_pos = 0;
	_bgm_play();
}

static void _bgm_play()
{
	if (!bgm_bytes || bgm_paused || bgm_held || bgm_suspends || (bgm_video && !bgm_video_run))
		return;

	audio_set_digital_volume(_bgm_volume());

	// HDA wants 128 byte alignment, and something left to play.
	bgm_from = bgm_pos & ~127;
	if (bgm_from + 4096 > bgm_bytes)
		bgm_from = 0;

	u32 rest = bgm_bytes - bgm_from;
	bgm_playing = audio_bgm_start(bgm_buf + bgm_from / 2, rest, bgm_rate);
	bgm_started = get_tmr_ms();

	if (bgm_playing && bgm_from)
		bgm_wrap_task = lv_task_create(_bgm_wrap, (u64)(rest / 4) * 1000 / bgm_rate * 1000000 / audio_get_rate_ppm(), LV_TASK_PRIO_HIGH, NULL);
}

static void _bgm_load_stop()
{
	if (!load_task)
		return;

	lv_task_del(load_task);
	load_task = NULL;

	if (bgm_video)
	{
		video_audio_close();
		return;
	}

	if (load_open)
		f_close(&load_fp);
	load_open = false;

	if (load_unmount)
		sd_unmount();
}

static void _bgm_load_step(void *params)
{
	if (bgm_paused || bgm_suspends)
		return;

	u32 total = load_frames * 4;
	if (load_cleared < total)
	{
		u32 size = MIN(total - load_cleared, BGM_CLEAR_SZ);
		memset((u8 *)bgm_buf + load_cleared, 0, size);
		load_cleared += size;

		return;
	}

	u32 pos = load_wav.data_offset + load_done * load_wav.channels * (load_wav.bits / 8);
	u32 frames = MIN(load_frames - load_done, BGM_CHUNK_SZ / 4);

	bool ok = !sd_mount();

	if (ok && (!load_open || f_lseek(&load_fp, pos) != FR_OK))
	{
		load_open = f_open(&load_fp, load_path, FA_READ) == FR_OK;
		ok = load_open && f_size(&load_fp) == load_file_size && f_lseek(&load_fp, pos) == FR_OK;
	}

	ok = ok && _bgm_read(&load_fp, &load_wav, bgm_buf + load_done * 2, frames);

	if (ok)
	{
		bpmp_mmu_maintenance(BPMP_MMU_MAINT_CLEAN_WAY, false);

		bool first = !load_done;
		load_done += frames;

		if (first)
		{
			bgm_bytes = total;
			bgm_rate = load_wav.sample_rate;
			_bgm_play();
		}

		if (load_done < load_frames)
			return;
	}
	else
	{
		_bgm_halt();
		bgm_bytes = 0;
	}

	_bgm_load_stop();
}

static void _bgm_video_step(void *params)
{
	u32 total = load_frames * 4;
	if (load_cleared < total)
	{
		u32 size = MIN(total - load_cleared, BGM_CLEAR_SZ);
		memset((u8 *)bgm_buf + load_cleared, 0, size);
		load_cleared += size;

		return;
	}

	if (!gui_wallpaper_readable())
		return;

	u32 frames = MIN(load_frames - load_done, BGM_VIDEO_CHUNK);
	u32 got = video_audio_read(bgm_buf + load_done * 2, frames);
	load_done += got;

	bpmp_mmu_maintenance(BPMP_MMU_MAINT_CLEAN_WAY, false);

	bool end = !got || load_done >= load_frames;

	// Decoding is far faster than playback, so a second of lead is plenty.
	// A track shorter than the picture ends in the cleared silence.
	if (!bgm_bytes && (end || load_done >= load_wav.sample_rate))
		bgm_bytes = total;

	if (end)
		_bgm_load_stop();
}

bool bgm_video_start(u32 rate, u32 length_ms)
{
	u64 frames = (u64)length_ms * rate / 1000;
	if (!frames)
	{
		video_audio_close();
		return false;
	}

	if (!bgm_buf)
		bgm_buf = (s16 *)ALIGN((u32)malloc(BGM_BUF_SZ + 128), 128); // HDA alignment.

	bgm_video = true;
	bgm_video_run = false;
	bgm_bytes = 0;
	bgm_pos = 0;
	bgm_rate = rate;
	if (frames > BGM_BUF_SZ / 4)
	{
		vs_length = length_ms;
		vs_loop = (u64)length_ms * VS_RATE / 1000;
		vs_step = ((u64)rate << 16) / VS_RATE;
		vs_task = lv_task_create(_vs_step_task, BGM_LOAD_PERIOD, LV_TASK_PRIO_LOW, NULL);

		return true;
	}

	load_wav.sample_rate = rate;
	load_frames = frames;
	load_done = 0;
	load_cleared = 0;
	load_task = lv_task_create(_bgm_video_step, BGM_LOAD_PERIOD, LV_TASK_PRIO_LOW, NULL);

	return true;
}

void bgm_video_sync(bool playing, u32 ms)
{
	if (!bgm_video)
		return;

	bgm_video_run = playing;
	if (!playing)
	{
		if (bgm_playing || vs_playing || vs_filling)
			_bgm_halt();
		return;
	}

	if (bgm_paused || bgm_held || bgm_suspends)
		return;

	if (vs_task)
	{
		_vs_sync(ms);
		return;
	}

	if (!bgm_bytes)
		return;

	u32 want = (u64)ms * bgm_rate / 1000 * 4 % bgm_bytes;
	if (bgm_playing)
	{
		u32 now = (bgm_from + (u64)_bgm_elapsed(bgm_started) * bgm_rate / 1000 * 4) % bgm_bytes;
		u32 off = now > want ? now - want : want - now;
		off = MIN(off, bgm_bytes - off); // Either way around the loop.
		if (off < bgm_rate * 4 / 1000 * BGM_DRIFT_MS)
			return;

		_bgm_halt();
	}

	bgm_pos = want;
	_bgm_play();
}

static void _bgm_reset()
{
	_bgm_load_stop();
	_bgm_halt();
	if (vs_task)
	{
		lv_task_del(vs_task);
		vs_task = NULL;
		video_audio_close();
	}
	bgm_video = false;
	bgm_bytes = 0;
	bgm_pos = 0;
}

void bgm_video_stop()
{
	if (!bgm_video)
		return;

	_bgm_reset();
	bgm_boot_start();
}

void bgm_player(bool on)
{
	_bgm_reset();
	bgm_player_on = on;
}

static const char *_bgm_load_start(const char *path);

void bgm_player_no_audio()
{
	if (bgm_player_on && !bgm_video && n_cfg.bgm_path[0])
		_bgm_load_start(n_cfg.bgm_path);
}

u32 bgm_player_volume()
{
	return bgm_player_vol;
}

void bgm_player_set_volume(u32 pct)
{
	bgm_player_vol = MIN(pct, 100);
	if (bgm_player_on && (bgm_playing || vs_playing))
		audio_set_digital_volume(bgm_player_vol);
}

static const char *_bgm_load_start(const char *path)
{
	if (strlen(path) >= sizeof(load_path))
		return "Path is too long.";

	bool sd_mounted = sd_get_card_mounted();

	if (sd_mount())
		return "Failed to init SD!";

	const char *err = NULL;
	wav_info_t wav;
	u32 frames = 0;
	u32 file_size = 0;
	FIL *fp = malloc(sizeof(FIL));

	if (f_open(fp, path, FA_READ) != FR_OK)
		err = "Failed to open file.";
	else
	{
		err = wav_parse(fp, &wav);
		if (!err)
		{
			file_size = f_size(fp);
			frames = MIN(wav.data_size, file_size - wav.data_offset) / (wav.channels * (wav.bits / 8));

			if (!frames)
				err = "Empty WAV file.";
			else if (frames > BGM_BUF_SZ / 4)
				err = "Too long for background music (15 minutes max).";
		}

		f_close(fp);
	}

	free(fp);

	if (!sd_mounted)
		sd_unmount();

	if (err)
		return err;

	_bgm_load_stop();
	_bgm_halt();
	bgm_bytes = 0;
	bgm_pos = 0;

	if (!bgm_buf)
		bgm_buf = (s16 *)ALIGN((u32)malloc(BGM_BUF_SZ + 128), 128); // HDA alignment.

	strcpy(load_path, path);
	load_wav = wav;
	load_file_size = file_size;
	load_frames = frames;
	load_done = 0;
	load_cleared = 0;
	load_unmount = !sd_get_card_mounted();
	load_task = lv_task_create(_bgm_load_step, BGM_LOAD_PERIOD, LV_TASK_PRIO_LOW, NULL);

	return NULL;
}

void bgm_pause()
{
	bgm_paused = true;
	_bgm_halt();
}

void bgm_resume()
{
	bgm_paused = false;
	_bgm_play();
}

void bgm_hold(bool hold)
{
	if (bgm_held == hold)
		return;

	bgm_held = hold;
	if (hold)
		_bgm_halt();
	else
		_bgm_play();
}

void bgm_suspend(bool suspend)
{
	if (suspend)
	{
		if (!bgm_suspends++)
			_bgm_halt();
	}
	else if (bgm_suspends && !--bgm_suspends)
		_bgm_play();
}

const char *bgm_set(const char *path)
{
	// While the wallpaper has sound, the music is only remembered.
	const char *err = bgm_video ? NULL : _bgm_load_start(path);
	if (err)
		return err;

	strcpy(n_cfg.bgm_path, path);
	create_nyx_config_entry(false);

	if (bgm_video && bgm_forced())
		wallpaper_audio_update();

	return NULL;
}

bool bgm_is_current(const char *path)
{
	return !strcmp(n_cfg.bgm_path, path);
}

void bgm_remove()
{
	if (!bgm_video)
	{
		_bgm_load_stop();
		_bgm_halt();
		bgm_bytes = 0;
		bgm_pos = 0;
	}
	n_cfg.bgm_path[0] = 0;
	create_nyx_config_entry(false);

	if (n_cfg.bgm_force)
		wallpaper_audio_update();
}

void bgm_boot_start()
{
	if (n_cfg.bgm_path[0] && !bgm_video && !bgm_player_on)
		_bgm_load_start(n_cfg.bgm_path);
}

static void _bgm_update_vol_label()
{
	char txt[32];
	s_printf(txt, "Volume: %d%%", n_cfg.bgm_volume);
	lv_label_set_text(bgm_vol_lbl, txt);
}

static lv_res_t _bgm_slider_action(lv_obj_t *slider)
{
	n_cfg.bgm_volume = lv_slider_get_value(slider);
	if (bgm_bytes || vs_playing)
		audio_set_digital_volume(_bgm_volume());
	_bgm_update_vol_label();

	return LV_RES_OK;
}

static lv_res_t _bgm_force_action(lv_obj_t *btn)
{
	n_cfg.bgm_force = !n_cfg.bgm_force;
	lv_label_set_text(lv_obj_get_child(btn, NULL),
		n_cfg.bgm_force ? "Force Background Music: #00FFC9 ON#" : "Force Background Music: OFF");
	wallpaper_audio_update();

	return LV_RES_OK;
}

static lv_res_t _bgm_dialog_action(lv_obj_t *btns, const char *txt)
{
	if (lv_btnm_get_pressed(btns) == 0)
		bgm_remove();
	else
		create_nyx_config_entry(false);

	return nyx_mbox_action(btns, txt);
}

lv_res_t bgm_volume_dialog(lv_obj_t *btn)
{
	lv_obj_t *dark_bg = lv_obj_create(lv_scr_act(), NULL);
	lv_obj_set_style(dark_bg, &mbox_darken);
	lv_obj_set_size(dark_bg, LV_HOR_RES, LV_VER_RES);

	static const char *mbox_btn_map[] = { "\221Remove Music", "\221Close", "" };
	lv_obj_t *mbox = lv_mbox_create(dark_bg, NULL);
	lv_mbox_set_recolor_text(mbox, true);
	lv_obj_set_width(mbox, LV_HOR_RES / 2);

	char *text = malloc(sizeof(n_cfg.bgm_path) + 192);
	s_printf(text, "#C7EA46 Background music#%s\n%s\n\n#888888 Long press WAV to set.#",
		load_task ? " (loading)" : "",
		bgm_video ? "Playing the wallpaper's audio" : n_cfg.bgm_path[0] ? n_cfg.bgm_path : "Disabled");
	lv_mbox_set_text(mbox, text);
	free(text);

	bgm_vol_lbl = lv_label_create(mbox, NULL);
	_bgm_update_vol_label();

	lv_obj_t *slider = lv_slider_create(mbox, NULL);
	lv_obj_set_size(slider, LV_HOR_RES / 3, LV_DPI / 3);
	lv_slider_set_range(slider, 0, 100);
	lv_slider_set_value(slider, n_cfg.bgm_volume);
	lv_slider_set_action(slider, _bgm_slider_action);

	lv_obj_t *force_btn = lv_btn_create(mbox, NULL);
	lv_btn_set_fit(force_btn, true, true);
	lv_obj_t *force_lbl = lv_label_create(force_btn, NULL);
	lv_label_set_recolor(force_lbl, true);
	lv_label_set_text(force_lbl, n_cfg.bgm_force ? "Force Background Music: #00FFC9 ON#" : "Force Background Music: OFF");
	lv_btn_set_action(force_btn, LV_BTN_ACTION_CLICK, _bgm_force_action);

	lv_mbox_add_btns(mbox, mbox_btn_map, _bgm_dialog_action);

	lv_obj_align(mbox, NULL, LV_ALIGN_CENTER, 0, 0);
	lv_obj_set_top(mbox, true);

	return LV_RES_OK;
}
