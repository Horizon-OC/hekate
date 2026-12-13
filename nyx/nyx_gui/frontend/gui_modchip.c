/*
 * Copyright (c) 2026 Souldbminer
 * Picofly protocol from modchip-toolbox (HWFLY, DefenderOfHyrule)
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

#include <stdlib.h>
#include <string.h>

#include <bdk.h>

#include "gui.h"
#include "gui_modchip.h"

#define MC_CMD_SECTOR      1
#define MC_CMD_WORDS       64
#define MC_OP_TRAIN_RESET  0x515205C5U
#define MC_OP_FW           0x6DB92148U
#define MC_FW_SECTOR       0x1F80
#define MC_DESC_SECTOR     0x1FFF
#define MC_DESC_SIG        0x9CABE959U
#define MC_SDLOADER_SIZE   65536
#define MC_SDLOADER_FILE   "picofly_sdloader.bin"
#define MC_ARG_ROLLBACK    0xFFFFFFFFU
#define MC_FW_MAX_SIZE     ((MC_DESC_SECTOR - MC_FW_SECTOR) * 512)

typedef struct {
	u32 signature;
	u32 fw_major;
	u32 fw_minor;
	u32 sdloader_hash;
	u32 firmware_hash;
	u32 fuse_count;
	u32 bct_sub_fingerprint;
} mc_descriptor_t;

typedef enum {
	MC_OP_NONE,
	MC_UPDATE,
	MC_ROLLBACK,
	MC_RESET,
	MC_SD_RESTORE,
} mc_op_t;

static mc_op_t pending_op;

static void _msg(const char *text)
{
	lv_obj_t *dark_bg = lv_obj_create(lv_scr_act(), NULL);
	lv_obj_set_style(dark_bg, &mbox_darken);
	lv_obj_set_size(dark_bg, LV_HOR_RES, LV_VER_RES);

	static const char *mbox_btn_map[] = { "\251", "\222OK", "\251", "" };
	lv_obj_t *mbox = lv_mbox_create(dark_bg, NULL);
	lv_mbox_set_recolor_text(mbox, true);
	lv_mbox_set_text(mbox, text);
	lv_mbox_add_btns(mbox, mbox_btn_map, nyx_mbox_action);
	lv_obj_set_width(mbox, LV_HOR_RES / 9 * 5);
	lv_obj_align(mbox, NULL, LV_ALIGN_CENTER, 0, 0);
	lv_obj_set_top(mbox, true);
}

static int _boot0_open(void) {
	if (emmc_initialize(false))
		return 1;

	if (emmc_set_partition(EMMC_BOOT0)) {
		emmc_end();
		return 1;
	}

	return 0;
}

static int _write_cmd(u32 opcode, u32 arg0, u32 arg1)
{
	u32 *cmd = (u32 *)calloc(MC_CMD_WORDS, sizeof(u32));
	if (!cmd)
		return 1;

	cmd[0] = opcode;
	cmd[1] = arg0;
	cmd[2] = arg1;

	int res = sdmmc_storage_write(&emmc_storage, MC_CMD_SECTOR, 1, cmd);
	free(cmd);

	return res;
}

static int _write_sectors(u32 sector, const void *data, u32 count)
{
	const u8 *src = (const u8 *)data;

	while (count)
	{
		u32 chunk = MIN(count, 64);
		if (sdmmc_storage_write(&emmc_storage, sector, chunk, (void *)src))
			return 1;

		sector += chunk;
		src += chunk * 512;
		count -= chunk;
	}

	return 0;
}

static bool _read_descriptor(mc_descriptor_t *desc)
{
	u8 *buf = (u8 *)malloc(512);
	bool valid = false;

	if (!_boot0_open())
	{
		if (!sdmmc_storage_read(&emmc_storage, MC_DESC_SECTOR, 1, buf))
		{
			memcpy(desc, buf, sizeof(*desc));
			valid = desc->signature == MC_DESC_SIG;
		}
		emmc_end();
	}

	free(buf);

	return valid;
}

static int _update_firmware(void)
{
	if (sd_mount())
		return 1;

	u32 size = 0;
	u8 *fw = (u8 *)sd_file_read("update.bin", &size);
	sd_unmount();

	if (!fw)
		return 2;

	if (size < 8 || size > MC_FW_MAX_SIZE)
	{
		free(fw);
		return 3;
	}

	u32 sectors = (size + 511) / 512;
	u8 *padded = (u8 *)malloc(sectors * 512);
	if (!padded)
	{
		free(fw);
		return 4;
	}

	memset(padded, 0xFF, sectors * 512);
	memcpy(padded, fw, size);
	free(fw);

	int res = 5;
	if (!_boot0_open())
	{
		if (!_write_sectors(MC_FW_SECTOR, padded, sectors) && !_write_cmd(MC_OP_FW, MC_FW_SECTOR, sectors))
			res = 0;
		emmc_end();
	}

	free(padded);

	return res;
}

static int _simple_cmd(u32 opcode, u32 arg0, u32 arg1)
{
	if (_boot0_open())
		return 1;

	int res = _write_cmd(opcode, arg0, arg1) ? 2 : 0;
	emmc_end();

	return res;
}

static int _sdloader_restore(void)
{
	if (sd_mount())
		return 1;

	u32 size = 0;
	u8 *buf = (u8 *)sd_file_read(MC_SDLOADER_FILE, &size);
	sd_unmount();

	if (!buf)
		return 2;

	if (size != MC_SDLOADER_SIZE)
	{
		free(buf);
		return 3;
	}

	int res = 4;
	if (!_boot0_open())
	{
		if (!_write_sectors(MC_FW_SECTOR, buf, MC_SDLOADER_SIZE / 512))
			res = 0;
		emmc_end();
	}

	free(buf);

	return res;
}

static const char *_sd_error(int res)
{
	switch (res)
	{
	case 1:  return "#FFDD00 Failed to init or write the SD card!#";
	case 2:  return "#FFDD00 File not found on the SD card!#";
	case 3:  return "#FFDD00 The file has an unusable size!#";
	default: return "#FFDD00 Operation failed!#";
	}
}

static void _run(mc_op_t op)
{
	char buf[256];
	int res;

	switch (op)
	{
	case MC_UPDATE:
		res = _update_firmware();
		if (res == 2)
			_msg("#FFDD00 update.bin was not found in the root of the SD card!#");
		else if (res == 3)
		{
			s_printf(buf, "#FFDD00 update.bin has an unusable size!#\nIt must be at most %d bytes.", MC_FW_MAX_SIZE);
			_msg(buf);
		}
		else if (res)
			_msg(res == 5 ? "#FFDD00 Failed to write the modchip!#" : _sd_error(res));
		else
			_msg("#C7EA46 Firmware sent to the modchip!#\n\nReboot the console to let it finish the update.");
		break;

	case MC_ROLLBACK:
		res = _simple_cmd(MC_OP_FW, MC_ARG_ROLLBACK, MC_ARG_ROLLBACK);
		if (res)
			_msg(res == 1 ? "#FFDD00 Failed to open the eMMC boot partition!#" : "#FFDD00 Failed to write the modchip command!#");
		else
			_msg("#C7EA46 Rollback requested!#\n\nReboot the console to let the modchip finish it.");
		break;

	case MC_RESET:
		res = _simple_cmd(MC_OP_TRAIN_RESET, 0, 0);
		if (res)
			_msg(res == 1 ? "#FFDD00 Failed to open the eMMC boot partition!#" : "#FFDD00 Failed to write the modchip command!#");
		else
			_msg("#C7EA46 Modchip reset requested!#\n\nIt clears its training data and retrains on the next boot.");
		break;

	case MC_SD_RESTORE:
		res = _sdloader_restore();
		if (res)
			_msg(res == 4 ? "#FFDD00 Failed to write the modchip!#" : _sd_error(res));
		else
			_msg("#C7EA46 SD loader restored!#");
		break;

	default:
		break;
	}
}

static lv_res_t _confirm_action(lv_obj_t *btns, const char *txt)
{
	lv_obj_t *mbox = lv_mbox_get_from_btn(btns);
	lv_obj_t *dark_bg = lv_obj_get_parent(mbox);

	bool go = !strcmp(txt, "Continue");
	lv_obj_del(dark_bg);

	if (go)
		_run(pending_op);
	pending_op = MC_OP_NONE;

	return LV_RES_INV;
}

static void _confirm(mc_op_t op, const char *text)
{
	// Safety check.
	if (op == MC_UPDATE || op == MC_ROLLBACK)
		if (!nyx_emmc_check_battery_enough())
			return;

	pending_op = op;

	lv_obj_t *dark_bg = lv_obj_create(lv_scr_act(), NULL);
	lv_obj_set_style(dark_bg, &mbox_darken);
	lv_obj_set_size(dark_bg, LV_HOR_RES, LV_VER_RES);

	static const char *mbox_btn_map[] = { "\222Continue", "\222Cancel", "" };
	lv_obj_t *mbox = lv_mbox_create(dark_bg, NULL);
	lv_mbox_set_recolor_text(mbox, true);
	lv_obj_set_width(mbox, LV_HOR_RES / 9 * 5);
	lv_mbox_set_text(mbox, text);
	lv_mbox_add_btns(mbox, mbox_btn_map, _confirm_action);
	lv_obj_align(mbox, NULL, LV_ALIGN_CENTER, 0, 0);
	lv_obj_set_top(mbox, true);
}

static lv_res_t _action_update(lv_obj_t *btn)
{
	_confirm(MC_UPDATE,
		"#FF8000 Update modchip firmware#\n\n"
		"Flashes #C7EA46 update.bin# from the root of the SD card.\n"
		"#FFDD00 Do not power off until the console has rebooted.#");

	return LV_RES_OK;
}

static lv_res_t _action_rollback(lv_obj_t *btn)
{
	_confirm(MC_ROLLBACK,
		"#FF8000 Roll back modchip firmware#\n\n"
		"The modchip returns to its previous firmware on the next boot.");

	return LV_RES_OK;
}

static lv_res_t _action_reset(lv_obj_t *btn)
{
	_confirm(MC_RESET,
		"#FF8000 Reset modchip#\n\n"
		"Clears its training data. The next boot takes longer\nwhile it retrains.");

	return LV_RES_OK;
}

static lv_res_t _action_sd_restore(lv_obj_t *btn)
{
	_confirm(MC_SD_RESTORE, "#FF8000 Restore SD loader#\n\nWrites #C7EA46 " MC_SDLOADER_FILE "# from the SD card to the modchip.");

	return LV_RES_OK;
}

static lv_obj_t *_button(lv_obj_t *parent, lv_obj_t *below, const char *text, lv_action_t action, lv_coord_t gap)
{
	lv_obj_t *btn = lv_btn_create(parent, NULL);
	lv_btn_set_fit(btn, true, true);
	lv_obj_t *label = lv_label_create(btn, NULL);
	lv_label_set_static_text(label, text);
	lv_obj_align(btn, below, LV_ALIGN_OUT_BOTTOM_LEFT, 0, gap);
	lv_btn_set_action(btn, LV_BTN_ACTION_CLICK, action);

	return btn;
}

static lv_obj_t *_hint(lv_obj_t *parent, lv_obj_t *below, const char *text)
{
	lv_obj_t *label = lv_label_create(parent, NULL);
	lv_label_set_recolor(label, true);
	lv_label_set_static_text(label, text);
	lv_obj_set_style(label, &hint_small_style);
	lv_obj_align(label, below, LV_ALIGN_OUT_BOTTOM_LEFT, 0, LV_DPI / 3);

	return label;
}

static lv_obj_t *_container(lv_obj_t *win, lv_style_t *style, const char *title, lv_obj_t **line)
{
	lv_obj_t *cont = lv_cont_create(win, NULL);
	lv_cont_set_style(cont, style);
	lv_cont_set_fit(cont, false, true);
	lv_obj_set_width(cont, (LV_HOR_RES / 9) * 4);
	lv_obj_set_click(cont, false);
	lv_cont_set_layout(cont, LV_LAYOUT_OFF);

	lv_obj_t *sep = lv_label_create(cont, NULL);
	lv_label_set_static_text(sep, "");

	lv_obj_t *label = lv_label_create(cont, NULL);
	lv_label_set_static_text(label, title);
	lv_obj_set_style(label, lv_theme_get_current()->label.prim);
	lv_obj_align(label, sep, LV_ALIGN_OUT_BOTTOM_LEFT, LV_DPI / 4, -(LV_DPI / 2));

	*line = lv_line_create(cont, NULL);
	static const lv_point_t line_pp[] = { {0, 0}, { LV_HOR_RES - (LV_DPI - (LV_DPI / 4)) * 2, 0} };
	lv_line_set_points(*line, line_pp, 2);
	lv_line_set_style(*line, lv_theme_get_current()->line.decor);
	lv_obj_align(*line, label, LV_ALIGN_OUT_BOTTOM_LEFT, -(LV_DPI / 4), LV_DPI / 8);

	return cont;
}

lv_res_t create_win_modchip(lv_obj_t *btn)
{
	lv_obj_t *win = nyx_create_standard_window(SYMBOL_CHIP"  Modchip", NULL);

	static lv_style_t h_style;
	lv_style_copy(&h_style, &lv_style_transp);
	h_style.body.padding.inner = 0;
	h_style.body.padding.hor = LV_DPI - (LV_DPI / 4);
	h_style.body.padding.ver = LV_DPI / 9;

	mc_descriptor_t desc;
	bool valid = _read_descriptor(&desc);

	// Firmware container.
	lv_obj_t *line;
	lv_obj_t *h1 = _container(win, &h_style, "Firmware", &line);

	lv_obj_t *info = lv_label_create(h1, NULL);
	lv_label_set_recolor(info, true);
	if (valid)
	{
		char *txt = (char *)malloc(512);
		s_printf(txt,
			"#00DDFF Version:# %d.%d\n"
			"#00DDFF Firmware CRC:# %08X\n"
			"#00DDFF SD loader CRC:# %08X\n"
			"#00DDFF Fuse count:# %d\n"
			"#00DDFF BCT fingerprint:# %08X",
			desc.fw_major, desc.fw_minor, desc.firmware_hash, desc.sdloader_hash,
			desc.fuse_count, desc.bct_sub_fingerprint);
		lv_label_set_text(info, txt);
		free(txt);
	}
	else
		lv_label_set_static_text(info,
			"#FFDD00 No Picofly descriptor found.#\n");
	lv_obj_align(info, line, LV_ALIGN_OUT_BOTTOM_LEFT, LV_DPI / 4, LV_DPI / 4);

	lv_obj_t *btn1 = _button(h1, info, SYMBOL_UPLOAD"  Update Firmware", _action_update, LV_DPI / 3);
	lv_obj_t *hint = _hint(h1, btn1,
		"Applies #C7EA46 update.bin# from the root of the SD card.\n"
		"#FF8000 The new firmware is applied on the next boot.#");

	lv_obj_t *btn2 = _button(h1, hint, SYMBOL_DOWNLOAD"  Roll Back Firmware", _action_rollback, LV_DPI / 2);
	_hint(h1, btn2, "Returns the modchip to its previous firmware on the next boot.");

	// Maintenance container.
	lv_obj_t *h2 = _container(win, &h_style, "Maintenance", &line);
	lv_obj_align(h2, h1, LV_ALIGN_OUT_RIGHT_TOP, LV_DPI * 17 / 29, 0);

	lv_obj_t *anchor = lv_label_create(h2, NULL);
	lv_label_set_static_text(anchor, "");
	lv_obj_align(anchor, line, LV_ALIGN_OUT_BOTTOM_LEFT, LV_DPI / 4, LV_DPI / 4);

	lv_obj_t *btn3 = _button(h2, anchor, SYMBOL_REFRESH"  Reset Modchip", _action_reset, 0);
	hint = _hint(h2, btn3,
		"Clears the training data of the modchip. The chip will retrain\n"
		"on it's next boot. #C7EA46 Use this when boots are inconsistent.#");

	lv_obj_t *btn4 = _button(h2, hint, SYMBOL_SD"  Restore SD Loader", _action_sd_restore, LV_DPI / 2);
	_hint(h2, btn4, "Writes #C7EA46 picofly_sdloader.bin# from the SD card to the modchip.");

	return LV_RES_OK;
}
