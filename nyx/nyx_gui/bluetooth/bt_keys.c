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

#include <bdk.h>
#include <string.h>
#include <libs/fatfs/ff.h>

#include "bt.h"
#include "bt_keys.h"
#include "../hos/hos.h"

#define BT_KEYS_PATH    "bootloader/cache/wifibt.bin"
#define BT_KEYS_MAGIC   0x54424657 /* "WFBT" */
#define BT_KEYS_VERSION 1
#define BT_KEYS_PADS    8

#define PAD_USED    BIT(0)
#define PAD_FLIPPED BIT(1) /* send the key in reverse */

typedef struct {
    u8 addr[6];
    u8 key[16];
    u8 type;
    u8 flags;
} bt_keys_pad_t;

typedef struct {
    u32 magic;
    u32 version;
    u8  bt_mac[6];   /* as in CAL0 */
    u8  wlan_mac[6];
    bt_keys_pad_t pad[BT_KEYS_PADS];
} bt_keys_t;

static bt_keys_t s_keys;
static bool s_loaded, s_dirty, s_cal0_read;

static bool _is_zero(const u8 *p, u32 n)
{
    while (n--)
        if (*p++)
            return false;
    return true;
}

static void _reverse(u8 *dst, const u8 *src, u32 n)
{
    for (u32 i = 0; i < n; i++)
        dst[i] = src[n - 1 - i];
}

static void _load(void)
{
    if (s_loaded)
        return;

    bool mounted = sd_get_card_mounted();
    if (!mounted && sd_mount())
        return;

    u32 size = 0;
    bt_keys_t *file = sd_file_read(BT_KEYS_PATH, &size);
    if (file && size == sizeof(s_keys) &&
        file->magic == BT_KEYS_MAGIC && file->version == BT_KEYS_VERSION)
        memcpy(&s_keys, file, sizeof(s_keys));
    else
    {
        memset(&s_keys, 0, sizeof(s_keys));
        s_keys.magic = BT_KEYS_MAGIC;
        s_keys.version = BT_KEYS_VERSION;
    }
    free(file);
    s_loaded = true;

    if (!mounted)
        sd_unmount();
}

void bt_keys_flush(void)
{
    if (!s_loaded || !s_dirty)
        return;

    bool mounted = sd_get_card_mounted();
    if (!mounted && sd_mount())
        return;

    f_mkdir("bootloader");
    f_mkdir("bootloader/cache");
    if (!sd_save_to_file(&s_keys, sizeof(s_keys), BT_KEYS_PATH))
        s_dirty = false;

    if (!mounted)
        sd_unmount();
}

static void _read_cal0(void)
{
    if (s_cal0_read)
        return;
    s_cal0_read = true;

    int res = hos_dump_cal0();
    if ((res && res != 3) || !cal0_buf)
        return;

    nx_emmc_cal0_t *cal0 = (nx_emmc_cal0_t *)cal0_buf;
    if (_is_zero(cal0->bd_mac, 6))
        return;

    memcpy(s_keys.bt_mac, cal0->bd_mac, 6);
    memcpy(s_keys.wlan_mac, cal0->wlan_mac, 6);
    s_dirty = true;
}

static bt_keys_pad_t *_find(const u8 *addr)
{
    for (u32 i = 0; i < BT_KEYS_PADS; i++)
        if ((s_keys.pad[i].flags & PAD_USED) && !memcmp(s_keys.pad[i].addr, addr, 6))
            return &s_keys.pad[i];
    return NULL;
}

static void _add_joycon(const jc_bt_conn_t *jc)
{
    u8 addr[6], key[16];
    _reverse(addr, jc->mac, 6);
    _reverse(key, jc->ltk, 16);
    bt_keys_add(addr, key, jc->type & (BT_PAD_JOYCON_L | BT_PAD_JOYCON_R));
}

void bt_keys_load(void)
{
    _load();
    if (!s_loaded)
        return;

    /* The console's address, from CAL0 the first time only. */
    if (_is_zero(s_keys.bt_mac, 6))
        _read_cal0();
    bt_keys_flush();
}

u32 bt_keys_sync(void)
{
    _load();
    if (!s_loaded)
        return 0;

    bool hos_l = false, hos_r = false;
    jc_gamepad_rpt_t *rpt = NULL;
    if (jc_get_attached_mask())
        rpt = jc_get_bt_pairing_info(&hos_l, &hos_r);

    hos_l = rpt && hos_l && rpt->bt_conn_l.type && !_is_zero(rpt->bt_conn_l.ltk, 16);
    hos_r = rpt && hos_r && rpt->bt_conn_r.type && !_is_zero(rpt->bt_conn_r.ltk, 16);

    /* guard against different SDCard */
    if (_is_zero(s_keys.bt_mac, 6) ||
        (hos_l && memcmp(rpt->bt_conn_l.host_mac, s_keys.bt_mac, 6)) ||
        (hos_r && memcmp(rpt->bt_conn_r.host_mac, s_keys.bt_mac, 6)))
        _read_cal0();

    if (hos_l && !memcmp(rpt->bt_conn_l.host_mac, s_keys.bt_mac, 6))
        _add_joycon(&rpt->bt_conn_l);
    if (hos_r && !memcmp(rpt->bt_conn_r.host_mac, s_keys.bt_mac, 6))
        _add_joycon(&rpt->bt_conn_r);

    bt_keys_flush();

    return (hos_l && !memcmp(rpt->bt_conn_l.host_mac, s_keys.bt_mac, 6)) +
           (hos_r && !memcmp(rpt->bt_conn_r.host_mac, s_keys.bt_mac, 6));
}

bool bt_keys_host(u8 *addr)
{
    if (!s_loaded || _is_zero(s_keys.bt_mac, 6))
        return false;
    _reverse(addr, s_keys.bt_mac, 6);
    return true;
}

u8 bt_keys_type(const u8 *addr)
{
    bt_keys_pad_t *p = _find(addr);
    return p ? p->type : 0;
}

bool bt_keys_get(const u8 *addr, u8 *key)
{
    bt_keys_pad_t *p = _find(addr);
    if (!p)
        return false;

    if (p->flags & PAD_FLIPPED)
        _reverse(key, p->key, 16);
    else
        memcpy(key, p->key, 16);
    return true;
}

void bt_keys_add(const u8 *addr, const u8 *key, u8 type)
{
    bt_keys_pad_t *p = _find(addr);
    if (p && p->type == type && !memcmp(p->key, key, 16))
        return;

    for (u32 i = 0; !p && i < BT_KEYS_PADS; i++)
        if (!(s_keys.pad[i].flags & PAD_USED))
            p = &s_keys.pad[i];

    if (!p)
    {
        /* Full: drop the oldest. */
        memmove(&s_keys.pad[0], &s_keys.pad[1], sizeof(s_keys.pad[0]) * (BT_KEYS_PADS - 1));
        p = &s_keys.pad[BT_KEYS_PADS - 1];
    }

    memcpy(p->addr, addr, 6);
    memcpy(p->key, key, 16);
    p->type = type;
    p->flags = PAD_USED;
    s_dirty = true;
}

void bt_keys_flip(const u8 *addr)
{
    bt_keys_pad_t *p = _find(addr);
    if (p)
    {
        p->flags ^= PAD_FLIPPED;
        s_dirty = true;
    }
}
