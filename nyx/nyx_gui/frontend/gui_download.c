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
#include <libs/fatfs/ff.h>

#include "gui.h"
#include "gui_download.h"
#include "../wifi/wifi.h"
#include "../hos/hos.h"
#include "../inet/ftp.h"
#include "../inet/https.h"
#include "../inet/inet.h"
#include "../inet/unzip.h"

#define SHOWN_MAX 32
#define SAVED_MAX 16
#define SAVED_FILE "bootloader/cache/wifi_networks.bin"
#define SAVED_MAGIC 0x32464957 // "WIF2"
#define KS_SAVED 11

typedef struct
{
	char ssid[33];
	char psk[64];
} saved_net_t;

static lv_obj_t *_status, *_list, *_kb_ta, *_home, *_updates, *_ftp;
static lv_task_t *_ftp_task;
static bool _ftp_unmount;
// Shown in place of the networks once connected.
static lv_obj_t *_title, *_info, *_change_btn, *_files;
static bool _no_auto;
static lv_obj_t *_bar;
static u32 _scan_since;

// Below the status line. Negative hides it.
static void _progress(int percent)
{
	lv_obj_set_hidden(_bar, percent < 0);
	if (percent >= 0)
		lv_bar_set_value(_bar, MIN(percent, 100));
}

static void _scan_start(void *unused);
static lv_task_t *_scan_task, *_join_task, *_start_task, *_link_task, *_job_task;

// Copied out, as the next run clears the driver's list.
static wifi_net_t _nets[SHOWN_MAX];
static u32 _sel;
static char _psk[64];
static bool _used_saved, _ask_again;
static u32 _retries;
#define JOIN_RETRIES 2

// Tied to this console's fuses and to secrets out of CAL0, which takes its BIS
// keys to read. Code running on the console can still derive the same key.
static bool _saved_key_set(void)
{
	static u8 key[32];
	static bool derived;

	if (!derived)
	{
		struct
		{
			u32  fuses[11];
			u32  emmc_vendor;
			char serial[0x18];
			char battery_lot[0x1E];
			u8   wlan_mac[6];
			u8   bt_mac[6];
		} seed;

		if (emmc_initialize(false))
		{
			emmc_end();
			return false;
		}
		u32 vendor = emmc_storage.cid.manfid;
		emmc_end();

		bool mounted = sd_get_card_mounted();
		if (sd_mount())
			return false;
		int res = hos_dump_cal0();
		if (!mounted)
			sd_unmount();

		// 3 is a body hash mismatch, the fields are still there.
		if ((res && res != 3) || !cal0_buf)
			return false;

		nx_emmc_cal0_t *cal0 = (nx_emmc_cal0_t *)cal0_buf;

		memset(&seed, 0, sizeof(seed));
		u32 fuses[] = {
			FUSE(FUSE_CPU_SPEEDO_0_CALIB), FUSE(FUSE_CPU_SPEEDO_1_CALIB), FUSE(FUSE_CPU_SPEEDO_2_CALIB),
			FUSE(FUSE_SOC_SPEEDO_0_CALIB), FUSE(FUSE_SOC_SPEEDO_1_CALIB), FUSE(FUSE_SOC_SPEEDO_2_CALIB),
			fuse_read_dramid(false), FUSE(FUSE_OPT_WAFER_ID), FUSE(FUSE_OPT_FAB_CODE),
			FUSE(FUSE_OPT_LOT_CODE_0), FUSE(FUSE_OPT_LOT_CODE_1)
		};
		memcpy(seed.fuses, fuses, sizeof(fuses));
		seed.emmc_vendor = vendor;
		memcpy(seed.serial, cal0->serial_number, sizeof(seed.serial));
		memcpy(seed.battery_lot, cal0->battery_lot, sizeof(seed.battery_lot));
		memcpy(seed.wlan_mac, cal0->wlan_mac, sizeof(seed.wlan_mac));
		memcpy(seed.bt_mac, cal0->bd_mac, sizeof(seed.bt_mac));

		res = se_sha_hash_256_oneshot(key, &seed, sizeof(seed));
		memset(&seed, 0, sizeof(seed));
		if (res)
			return false;
		derived = true;
	}

	se_aes_key_set(KS_SAVED, key, SE_KEY_128_SIZE);

	return true;
}

// The file is a random counter, then this under AES-CTR.
typedef struct
{
	u8 ctr[16];
	u32 magic;
	saved_net_t nets[SAVED_MAX];
} saved_file_t;

static saved_file_t _file __attribute__((aligned(64)));

static bool _saved_crypt(u32 size)
{
	if (!_saved_key_set())
		return false;

	u8 *body = (u8 *)&_file.magic;
	int res = se_aes_crypt_ctr(KS_SAVED, body, body, size, _file.ctr);
	se_aes_key_clear(KS_SAVED);

	return !res;
}

// Returns how many were read, newest first.
static u32 _saved_load(saved_net_t *saved)
{
	FIL fp;
	UINT br = 0;
	bool mounted = sd_get_card_mounted();

	if (sd_mount())
		return 0;

	if (!f_open(&fp, SAVED_FILE, FA_READ))
	{
		f_read(&fp, &_file, sizeof(_file), &br);
		f_close(&fp);
	}

	if (!mounted)
		sd_unmount();

	u32 head = OFFSET_OF(saved_file_t, nets);
	if (br < head || !_saved_crypt(br - sizeof(_file.ctr)) || _file.magic != SAVED_MAGIC)
		return 0;

	u32 count = (br - head) / sizeof(saved_net_t);
	memcpy(saved, _file.nets, count * sizeof(saved_net_t));
	for (u32 i = 0; i < count; i++)
		saved[i].ssid[32] = saved[i].psk[63] = 0;

	return count;
}

static bool _saved_find(const char *ssid, char *psk)
{
	saved_net_t saved[SAVED_MAX];
	u32 count = _saved_load(saved);

	for (u32 i = 0; i < count; i++)
	{
		if (!strcmp(saved[i].ssid, ssid))
		{
			strcpy(psk, saved[i].psk);
			return true;
		}
	}

	return false;
}

static void _saved_store(const char *ssid, const char *psk)
{
	saved_net_t saved[SAVED_MAX], out[SAVED_MAX];
	u32 count = _saved_load(saved);
	u32 n = 1;

	memset(out, 0, sizeof(out));
	strcpy(out[0].ssid, ssid);
	strcpy(out[0].psk, psk);
	for (u32 i = 0; i < count && n < SAVED_MAX; i++)
		if (strcmp(saved[i].ssid, ssid))
			out[n++] = saved[i];

	_file.magic = SAVED_MAGIC;
	memcpy(_file.nets, out, n * sizeof(saved_net_t));

	// A new counter every write, as CTR needs.
	static u8 rnd[16] __attribute__((aligned(64)));
	if (se_rng_pseudo(rnd, sizeof(rnd)))
		return;
	memcpy(_file.ctr, rnd, sizeof(_file.ctr));

	u32 size = OFFSET_OF(saved_file_t, nets) + n * sizeof(saved_net_t);
	if (!_saved_crypt(size - sizeof(_file.ctr)))
		return;

	FIL fp;
	UINT bw;
	bool mounted = sd_get_card_mounted();

	if (sd_mount())
		return;

	f_mkdir("bootloader/cache");
	if (!f_open(&fp, SAVED_FILE, FA_CREATE_ALWAYS | FA_WRITE))
	{
		f_write(&fp, &_file, size, &bw);
		f_close(&fp);
	}

	if (!mounted)
		sd_unmount();
}

static void _set_status(const char *state, const char *detail)
{
	char text[256];
	s_printf(text, "Status: %s%s%s", state, detail ? " - " : "", detail ? detail : "");
	lv_label_set_text(_status, text);
}

static const struct
{
	const char *label;
	const char *url;
	const char *files[2]; // Only these files of the release, or none for all.
} _sources[] = {
	{ SYMBOL_DOWNLOAD"  hekate+",     "https://api.github.com/repos/Horizon-OC/hekate/releases/latest" },
	{ SYMBOL_DOWNLOAD"  Atmosphere",  "https://api.github.com/repos/Atmosphere-NX/Atmosphere/releases/latest" },
	{ SYMBOL_DOWNLOAD"  Horizon OC",     "https://api.github.com/repos/Horizon-OC/Horizon-OC/releases/latest", { "dist.zip", "dist_ext.zip" } },
};

static u32 _source;
#define DOWNLOAD_DIR "bootloader/downloads"
#define ASSETS_MAX 16
#define ASSET_URL_MAX 512
#define RELEASE_MAX SZ_512K

static char _assets[ASSETS_MAX][ASSET_URL_MAX];
static u32 _asset;

static void _place_status(void)
{
	// Everything shown once connected shares a place.
	lv_obj_t *above = lv_obj_get_hidden(_list) ? _home : _list;
	lv_obj_align(_status, above, LV_ALIGN_OUT_BOTTOM_LEFT, 0, LV_DPI / 4);
	lv_obj_align(_bar, _status, LV_ALIGN_OUT_BOTTOM_LEFT, 0, LV_DPI / 8);
}

static void _show_connected(bool connected)
{
	lv_obj_set_hidden(_list, connected);
	lv_obj_set_hidden(_title, !connected);
	lv_obj_set_hidden(_info, !connected);
	lv_obj_set_hidden(_home, !connected);
	lv_obj_set_hidden(_updates, true);
	lv_obj_set_hidden(_ftp, true);
	lv_obj_set_hidden(_change_btn, !connected);
	lv_obj_set_hidden(_files, true);
	_place_status();
}

static void _ftp_end(void)
{
	if (!_ftp_task)
		return;

	lv_task_del(_ftp_task);
	_ftp_task = NULL;
	ftp_stop();
	if (_ftp_unmount)
		sd_unmount();
}

static void _link_poll(void *unused)
{
	// Also answers ARP and pings when nothing else is using the link.
	if (wifi_link_up())
		inet_wait(NULL);

	if (!wifi_link_up() && lv_obj_get_hidden(_list))
	{
		_ftp_end();
		_show_connected(false);
		_set_status("Disconnected", "tap a network to reconnect");
	}
}

static lv_res_t _change_action(lv_obj_t *btn)
{
	if (_start_task || _scan_task || _join_task || _job_task)
		return LV_RES_OK;

	_ftp_end();
	if (_link_task)
		lv_task_del(_link_task);
	_link_task = NULL;
	inet_close();
	wifi_stop();

	lv_list_clean(_list);
	_show_connected(false);
	_set_status("Starting", NULL);

	// Otherwise it would go straight back to the saved one.
	_no_auto = true;
	_start_task = lv_task_create(_scan_start, 200, LV_TASK_PRIO_LOW, NULL);
	lv_task_once(_start_task);

	return LV_RES_OK;
}

static bool _idle(void)
{
	static u32 next;

	if ((s32)(get_tmr_ms() - next) >= 0)
	{
		manual_system_maintenance(true);
		next = get_tmr_ms() + 100;
		if (btn_read_vol() == (BTN_VOL_UP | BTN_VOL_DOWN))
			return false;
	}

	return true;
}

static const char *_asset_name(u32 i)
{
	static char name[ASSET_URL_MAX];
	const char *p = strrchr(_assets[i], '/');
	p = p ? p + 1 : _assets[i];

	char *out = name;
	for (; *p; p++)
	{
		int hi = -1, lo = -1;
		if (p[0] == '%' && p[1] && p[2])
		{
			static const char hex[] = "0123456789ABCDEF";
			const char *h = strchr(hex, p[1] >= 'a' ? p[1] - 32 : p[1]);
			const char *l = strchr(hex, p[2] >= 'a' ? p[2] - 32 : p[2]);
			hi = h ? h - hex : -1;
			lo = l ? l - hex : -1;
		}
		if (hi >= 0 && lo >= 0)
		{
			*out++ = hi << 4 | lo;
			p += 2;
		}
		else
			*out++ = *p;
	}
	*out = 0;

	return name;
}

typedef struct
{
	FIL fp;
	u32 got, shown_at;
} file_sink_t;

static bool _file_sink(void *ctx, const u8 *data, u32 len, u32 total)
{
	file_sink_t *out = ctx;
	UINT bw = 0;

	if (f_write(&out->fp, data, len, &bw) || bw != len)
		return false;
	out->got += len;

	if (get_tmr_ms() - out->shown_at > 250)
	{
		char text[64];
		if (total)
		{
			_progress((u64)out->got * 100 / total);
			s_printf(text, "Downloading... (%d/%dKB)", out->got >> 10, total >> 10);
		}
		else
			s_printf(text, "Downloading... (%dKB)", out->got >> 10);
		_set_status(text, NULL);
		out->shown_at = get_tmr_ms();
	}

	return true;
}

static char _zip_path[192];

static bool _install_progress(u32 done, u32 total, bool can_cancel)
{
	static u32 next;

	if ((s32)(get_tmr_ms() - next) >= 0)
	{
		_set_status(can_cancel ? "Extracting..." : "Installing...", NULL);
		if (total)
			_progress((u64)done * 100 / total);
		next = get_tmr_ms() + 200;
	}

	return _idle() || !can_cancel;
}

static void _install_job(void *unused)
{
	_job_task = NULL;

	bool mounted = sd_get_card_mounted();
	if (sd_mount())
	{
		_set_status("Install failed", "no SD card");
		return;
	}

	_progress(0);
	const char *err = unzip_install(_zip_path, _install_progress);
	_progress(-1);

	if (!mounted)
		sd_unmount();

	if (err)
		_set_status("Install failed", err);
	else
		_set_status("Installed", NULL);
}

static lv_res_t _install_action(lv_obj_t *btns, const char *txt)
{
	u32 idx = lv_btnm_get_pressed(btns);

	lv_obj_t *dark_bg = lv_obj_get_parent(lv_obj_get_parent(btns));
	lv_obj_del(dark_bg);

	if (!idx && !_job_task)
	{
		_job_task = lv_task_create(_install_job, 50, LV_TASK_PRIO_LOW, NULL);
		lv_task_once(_job_task);
	}

	return LV_RES_INV;
}

static void _ask_install(void)
{
	lv_obj_t *dark_bg = lv_obj_create(lv_scr_act(), NULL);
	lv_obj_set_style(dark_bg, &mbox_darken);
	lv_obj_set_size(dark_bg, LV_HOR_RES, LV_VER_RES);

	static const char *btn_map[] = { "Install", "Not now", "" };
	lv_obj_t *mbox = lv_mbox_create(dark_bg, NULL);
	lv_obj_set_width(mbox, LV_HOR_RES / 9 * 6);

	lv_mbox_set_text(mbox, "Would you like to install this file?\nIt may overwrite files on the SD card");
	lv_mbox_add_btns(mbox, btn_map, _install_action);
	lv_obj_align(mbox, NULL, LV_ALIGN_CENTER, 0, 0);
	lv_obj_set_top(mbox, true);
}

static void _download_job(void *unused)
{
	_job_task = NULL;

	const char *name = _asset_name(_asset);
	if (!name[0] || name[0] == '.' || strlen(name) > 120 || strchr(name, '/') || strchr(name, '\\') || strchr(name, ':'))
	{
		_set_status("Download failed", "unusable file name");
		return;
	}

	bool mounted = sd_get_card_mounted();
	if (sd_mount())
	{
		_set_status("Download failed", "no SD card");
		return;
	}

	char path[192], part[200];
	s_printf(path, DOWNLOAD_DIR"/%s", name);
	s_printf(part, "%s.part", path);
	f_mkdir(DOWNLOAD_DIR);

	file_sink_t out;
	out.got = out.shown_at = 0;
	const char *err = "could not create the file";
	if (!f_open(&out.fp, part, FA_CREATE_ALWAYS | FA_WRITE))
	{
		_progress(0);
		err = https_get(_assets[_asset], _file_sink, &out, _idle);
		_progress(-1);
		if (f_close(&out.fp) && !err)
			err = "could not finish the file";

		if (!err)
		{
			f_unlink(path);
			if (f_rename(part, path))
				err = "could not rename the file";
		}
		if (err)
			f_unlink(part);
	}

	if (!mounted)
		sd_unmount();

	if (err)
	{
		_set_status("Download failed", err);
		return;
	}

	_set_status("Saved to "DOWNLOAD_DIR, name);

	u32 len = strlen(name);
	if (len > 4 && !strcmp(name + len - 4, ".zip"))
	{
		strcpy(_zip_path, path);
		_ask_install();
	}
}

static lv_res_t _asset_action(lv_obj_t *btn)
{
	if (_job_task)
		return LV_RES_OK;

	_asset = lv_obj_get_free_num(btn);
	_set_status("Connecting to the server", NULL);
	_job_task = lv_task_create(_download_job, 50, LV_TASK_PRIO_LOW, NULL);
	lv_task_once(_job_task);

	return LV_RES_OK;
}

typedef struct
{
	char *buf;
	u32 len;
} text_sink_t;

static bool _text_sink(void *ctx, const u8 *data, u32 len, u32 total)
{
	text_sink_t *out = ctx;

	if (out->len + len >= RELEASE_MAX)
		return false;
	memcpy(out->buf + out->len, data, len);
	out->len += len;
	out->buf[out->len] = 0;

	return true;
}

static lv_res_t _home_back_action(lv_obj_t *btn)
{
	if (_job_task)
		return LV_RES_OK;

	_ftp_end();
	lv_obj_set_hidden(_ftp, true);
	lv_obj_set_hidden(_updates, true);
	lv_obj_set_hidden(_home, false);
	lv_label_set_text(_status, "");

	return LV_RES_OK;
}

static lv_res_t _download_action(lv_obj_t *btn)
{
	lv_obj_set_hidden(_home, true);
	lv_obj_set_hidden(_updates, false);
	lv_label_set_text(_status, "");

	return LV_RES_OK;
}

static void _ftp_poll(void *unused)
{
	ftp_poll();
}

static lv_res_t _ftp_action(lv_obj_t *btn)
{
	if (_job_task || _ftp_task)
		return LV_RES_OK;

	_ftp_unmount = !sd_get_card_mounted();
	if (sd_mount())
	{
		_set_status("FTP failed", "no SD card");
		return LV_RES_OK;
	}

	const char *err = ftp_start();
	if (err)
	{
		if (_ftp_unmount)
			sd_unmount();
		_set_status("FTP failed", err);
		return LV_RES_OK;
	}
	_ftp_task = lv_task_create(_ftp_poll, 1, LV_TASK_PRIO_MID, NULL);

	u32 ip = wifi_ip();
	char text[128];
	s_printf(text, "ftp://%d.%d.%d.%d:%d",
		ip >> 24, (ip >> 16) & 0xFF, (ip >> 8) & 0xFF, ip & 0xFF, FTP_PORT);
	_set_status(text, NULL);

	lv_obj_set_hidden(_home, true);
	lv_obj_set_hidden(_ftp, false);

	return LV_RES_OK;
}

static lv_res_t _back_action(lv_obj_t *btn)
{
	if (_job_task)
		return LV_RES_OK;

	lv_obj_set_hidden(_files, true);
	lv_obj_set_hidden(_updates, false);
	lv_label_set_text(_status, "");

	return LV_RES_OK;
}

static void _updates_job(void *unused)
{
	_job_task = NULL;

	text_sink_t out = { malloc(RELEASE_MAX), 0 };
	out.buf[0] = 0;

	const char *err = https_get(_sources[_source].url, _text_sink, &out, _idle);
	if (err)
	{
		if (!strcmp(err, "Server answered HTTP 404"))
			_set_status("No release has been published yet", NULL);
		else
			_set_status("Update check failed", err);
		free(out.buf);
		return;
	}

	static const char key[] = "\"browser_download_url\"";
	u32 count = 0;
	lv_list_clean(_files);
	lv_list_add(_files, NULL, SYMBOL_LEFT"  Back", _back_action);
	for (char *p = out.buf; count < ASSETS_MAX && (p = strstr(p, key)); )
	{
		p += sizeof(key) - 1;
		while (*p == ' ' || *p == ':')
			p++;
		if (*p != '"')
			continue;
		char *end = strchr(++p, '"');
		if (!end)
			break;
		if (end - p < ASSET_URL_MAX)
		{
			memcpy(_assets[count], p, end - p);
			_assets[count][end - p] = 0;
			const char *const *only = _sources[_source].files;
			if (only[0] && strcmp(_asset_name(count), only[0]) && strcmp(_asset_name(count), only[1]))
			{
				p = end;
				continue;
			}
			lv_obj_t *btn = lv_list_add(_files, NULL, _asset_name(count), _asset_action);
			lv_obj_set_free_num(btn, count);
			count++;
		}
		p = end;
	}
	free(out.buf);

	lv_obj_set_hidden(_files, !count);
	lv_obj_set_hidden(_updates, count);
	_set_status(count ? "Tap a file to download it" : "The latest release has no files", NULL);
}

static lv_res_t _updates_action(lv_obj_t *btn)
{
	if (_job_task || _join_task)
		return LV_RES_OK;

	_source = lv_obj_get_free_num(btn);
	_set_status("Checking for updates", NULL);
	_job_task = lv_task_create(_updates_job, 50, LV_TASK_PRIO_LOW, NULL);
	lv_task_once(_job_task);

	return LV_RES_OK;
}

static void _join_poll(void *unused)
{
	int res = wifi_poll();
	if (!res)
	{
		static const char *last;
		const char *stage = wifi_stage();
		if (stage != last)
			_set_status(stage, _nets[_sel].ssid);
		last = stage;
		_progress(wifi_progress());
		return;
	}

	u32 ip = wifi_ip();

	// One lost frame fails a handshake or DHCP, so it gets another go.
	if ((res < 0 || !ip) && _retries < JOIN_RETRIES && !strstr(wifi_why(), "wrong passphrase"))
	{
		_retries++;
		if (!wifi_join_start(_nets[_sel].ssid, _psk))
		{
			_set_status("Retrying", _nets[_sel].ssid);
			_progress(0);
			return;
		}
	}

	lv_task_del(_join_task);
	_join_task = NULL;
	_progress(-1);

	// Keep the password only once it has worked. A saved one that didn't is asked for again.
	_ask_again = res < 0 && _used_saved;
	if (res > 0 && _psk[0] && !_used_saved)
		_saved_store(_nets[_sel].ssid, _psk);

	if (res < 0)
	{
		_set_status("Not connected", wifi_why());
		wifi_stop();
	}
	else if (!ip)
		_set_status("No address", wifi_net_why());
	else
	{
		char text[96];
		s_printf(text, "Connected to %s", _nets[_sel].ssid);
		lv_label_set_text(_title, text);
		s_printf(text, "IP %d.%d.%d.%d    %s", ip >> 24, (ip >> 16) & 0xFF, (ip >> 8) & 0xFF, ip & 0xFF,
			wifi_online() ? "Internet available" : "No reply from the internet");
		lv_label_set_text(_info, text);

		inet_reset();
		inet_up();
		_show_connected(true);
		lv_label_set_text(_status, "");
		if (!_link_task)
			_link_task = lv_task_create(_link_poll, 50, LV_TASK_PRIO_MID, NULL);
	}
}

static void _join(const char *psk, bool saved)
{
	strcpy(_psk, psk);
	_used_saved = saved;
	_ask_again = false;
	_retries = 0;

	const char *err = wifi_join_start(_nets[_sel].ssid, psk);
	if (err)
	{
		_set_status("Not connected", err);
		return;
	}

	_set_status("Connecting", _nets[_sel].ssid);
	_progress(0);
	_join_task = lv_task_create(_join_poll, 1, LV_TASK_PRIO_MID, NULL);
}

static void _kb_delete(lv_obj_t *kb)
{
	lv_obj_del(lv_obj_get_parent(kb));
	lv_obj_set_hidden(status_bar.bar_bg, false);
}

static lv_res_t _kb_ok_action(lv_obj_t *kb)
{
	char psk[64];
	strncpy(psk, lv_ta_get_text(_kb_ta), sizeof(psk) - 1);
	psk[sizeof(psk) - 1] = 0;

	if (strlen(psk) < 8)
		return LV_RES_OK; // WPA needs 8 or more; keep typing.

	_kb_delete(kb);
	_join(psk, false);

	return LV_RES_INV;
}

static lv_res_t _kb_close_action(lv_obj_t *kb)
{
	_kb_delete(kb);

	return LV_RES_INV;
}

// Laid out as the file manager's.
static void _open_keyboard(void)
{
	lv_obj_set_hidden(status_bar.bar_bg, true);

	lv_obj_t *dark_bg = lv_obj_create(lv_scr_act(), NULL);
	lv_obj_set_style(dark_bg, &mbox_darken);
	lv_obj_set_size(dark_bg, LV_HOR_RES, LV_VER_RES);

	lv_obj_t *cont = lv_cont_create(dark_bg, NULL);
	lv_cont_set_fit(cont, false, true);
	lv_obj_set_width(cont, LV_HOR_RES * 7 / 10);

	char title[64];
	s_printf(title, SYMBOL_KEY"  Password for %s:", _nets[_sel].ssid);
	lv_obj_t *lbl = lv_label_create(cont, NULL);
	lv_label_set_text(lbl, title);
	lv_obj_align(lbl, NULL, LV_ALIGN_IN_TOP_LEFT, LV_DPI / 8, LV_DPI / 8);

	_kb_ta = lv_ta_create(cont, NULL);
	lv_ta_set_one_line(_kb_ta, true);
	lv_ta_set_cursor_type(_kb_ta, LV_CURSOR_LINE);
	lv_ta_set_max_length(_kb_ta, 63);
	lv_ta_set_text(_kb_ta, "");
	lv_ta_set_pwd_mode(_kb_ta, true);
	lv_obj_set_width(_kb_ta, LV_HOR_RES * 6 / 10);
	lv_obj_align(_kb_ta, lbl, LV_ALIGN_OUT_BOTTOM_LEFT, 0, LV_DPI / 8);

	lv_obj_t *kb = lv_kb_create(dark_bg, NULL);
	lv_kb_set_ta(kb, _kb_ta);
	lv_kb_set_mode(kb, LV_KB_MODE_TEXT);
	lv_kb_set_cursor_manage(kb, true);
	lv_kb_set_ok_action(kb, _kb_ok_action);
	lv_kb_set_hide_action(kb, _kb_close_action);
	lv_obj_set_size(kb, LV_HOR_RES, LV_VER_RES * 2 / 5);
	lv_obj_align(kb, NULL, LV_ALIGN_IN_BOTTOM_MID, 0, 0);

	lv_obj_align(cont, kb, LV_ALIGN_OUT_TOP_MID, 0, -LV_DPI / 4);
	lv_obj_set_top(cont, true);
}

static lv_res_t _network_action(lv_obj_t *btn)
{
	// One run at a time.
	if (_start_task || _scan_task || _join_task || _job_task)
		return LV_RES_OK;

	u32 prev = _sel;
	_sel = lv_obj_get_free_num(btn);
	if (!_nets[_sel].ssid[0])
		return LV_RES_OK;

	char psk[64];
	if (!_nets[_sel].secured)
		_join("", false);
	else if (!(_ask_again && prev == _sel) && _saved_find(_nets[_sel].ssid, psk))
		_join(psk, true);
	else
		_open_keyboard();

	return LV_RES_OK;
}

// The most recently saved network that is in range.
static void _autoconnect(u32 shown)
{
	saved_net_t saved[SAVED_MAX];
	u32 count = _saved_load(saved);

	for (u32 i = 0; i < count; i++)
	{
		for (u32 n = 0; n < shown; n++)
		{
			if (_nets[n].secured && !strcmp(saved[i].ssid, _nets[n].ssid))
			{
				_sel = n;
				_join(saved[i].psk, true);
				return;
			}
		}
	}
}

static void _show_networks(void)
{
	u32 count = MIN(wifi_count(), SHOWN_MAX);

	lv_list_clean(_list);
	for (u32 i = 0; i < count; i++)
	{
		wifi_get(i, &_nets[i]);
		wifi_net_t net = _nets[i];

		char line[96];
		s_printf(line, "%s   (%d dBm, ch %d%s)", net.ssid[0] ? net.ssid : "<hidden>", net.rssi,
			net.channel, net.secured ? "" : ", open");
		lv_obj_t *btn = lv_list_add(_list, NULL, line, _network_action);
		lv_obj_set_free_num(btn, i);
	}

	char text[48];
	s_printf(text, "%d networks found", wifi_count());
	_set_status("Not connected", text);

	if (!_no_auto)
		_autoconnect(count);
	_no_auto = false;
}

static void _scan_poll(void *unused)
{
	int res = wifi_poll();
	if (!res)
	{
		// A scan takes a fixed time, so this is by the clock.
		_progress(MIN((get_tmr_ms() - _scan_since) / 130, 95));
		return;
	}

	lv_task_del(_scan_task);
	_scan_task = NULL;
	_progress(-1);

	if (res > 0)
		_show_networks();
	else
		_set_status("Scan failed", wifi_why());
}

// A task of its own, so the message is on screen while the firmware is read.
static void _scan_start(void *unused)
{
	_start_task = NULL;

	const char *err = wifi_scan_start();
	if (err)
		_set_status("Off", err);
	else
	{
		_set_status("Scanning", NULL);
		_scan_since = get_tmr_ms();
		_scan_task = lv_task_create(_scan_poll, 1, LV_TASK_PRIO_MID, NULL);
	}
}

static lv_res_t _close(lv_obj_t *btn)
{
	if (_start_task)
		lv_task_del(_start_task);
	if (_scan_task)
		lv_task_del(_scan_task);
	if (_join_task)
		lv_task_del(_join_task);
	if (_link_task)
		lv_task_del(_link_task);
	if (_job_task)
		lv_task_del(_job_task);
	_ftp_end();
	_start_task = _scan_task = _join_task = _link_task = _job_task = NULL;
	_no_auto = false;
	inet_close();
	wifi_stop();

	return nyx_win_close_action(btn);
}

lv_res_t download_open(lv_obj_t *btn)
{
	lv_obj_t *win = nyx_create_standard_window(SYMBOL_DOWNLOAD"  Network", _close);

	_list = lv_list_create(win, NULL);
	lv_obj_set_size(_list, LV_HOR_RES * 80 / 100, LV_VER_RES * 56 / 100);

	// The window has no layout of its own, so both are placed by hand.
	lv_obj_align(_list, NULL, LV_ALIGN_IN_TOP_MID, 0, 0);

	_bar = lv_bar_create(win, NULL);
	lv_obj_set_size(_bar, LV_HOR_RES * 80 / 100, LV_DPI / 5);
	lv_bar_set_range(_bar, 0, 100);
	lv_obj_set_hidden(_bar, true);

	_status = lv_label_create(win, NULL);
	_set_status("Starting", NULL);
	lv_obj_align(_status, _list, LV_ALIGN_OUT_BOTTOM_LEFT, 0, LV_DPI / 4);

	_title = lv_label_create(win, NULL);
	lv_label_set_text(_title, "Connected");
	lv_obj_align(_title, _list, LV_ALIGN_IN_TOP_LEFT, 0, LV_DPI / 8);

	_info = lv_label_create(win, NULL);
	lv_label_set_text(_info, "IP");
	lv_obj_align(_info, _title, LV_ALIGN_OUT_BOTTOM_LEFT, 0, LV_DPI / 8);

	_home = lv_list_create(win, NULL);
	lv_obj_set_size(_home, LV_HOR_RES * 80 / 100, LV_VER_RES * 42 / 100);
	lv_obj_align(_home, _info, LV_ALIGN_OUT_BOTTOM_LEFT, 0, LV_DPI / 4);
	lv_list_add(_home, NULL, SYMBOL_DOWNLOAD"  Download", _download_action);
	lv_list_add(_home, NULL, SYMBOL_UPLOAD"  FTP", _ftp_action);

	_ftp = lv_list_create(win, NULL);
	lv_obj_set_size(_ftp, LV_HOR_RES * 80 / 100, LV_VER_RES * 42 / 100);
	lv_obj_align(_ftp, _info, LV_ALIGN_OUT_BOTTOM_LEFT, 0, LV_DPI / 4);
	lv_list_add(_ftp, NULL, SYMBOL_LEFT"  Stop", _home_back_action);

	_updates = lv_list_create(win, NULL);
	lv_obj_set_size(_updates, LV_HOR_RES * 80 / 100, LV_VER_RES * 42 / 100);
	lv_obj_align(_updates, _info, LV_ALIGN_OUT_BOTTOM_LEFT, 0, LV_DPI / 4);
	lv_list_add(_updates, NULL, SYMBOL_LEFT"  Back", _home_back_action);
	for (u32 i = 0; i < ARRAY_SIZE(_sources); i++)
		lv_obj_set_free_num(lv_list_add(_updates, NULL, _sources[i].label, _updates_action), i);

	_change_btn = lv_btn_create(win, NULL);
	lv_btn_set_fit(_change_btn, true, true);
	lv_label_set_static_text(lv_label_create(_change_btn, NULL), SYMBOL_REFRESH"  Change network");
	lv_btn_set_action(_change_btn, LV_BTN_ACTION_CLICK, _change_action);
	lv_obj_align(_change_btn, _list, LV_ALIGN_IN_TOP_RIGHT, 0, 0);

	_files = lv_list_create(win, NULL);
	lv_obj_set_size(_files, LV_HOR_RES * 80 / 100, LV_VER_RES * 42 / 100);
	lv_obj_align(_files, _info, LV_ALIGN_OUT_BOTTOM_LEFT, 0, LV_DPI / 4);

	_show_connected(false);

	_start_task = lv_task_create(_scan_start, 200, LV_TASK_PRIO_LOW, NULL);
	lv_task_once(_start_task);

	return LV_RES_OK;
}
