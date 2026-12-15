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
#include "gui_bt_pair.h"
#include "../bluetooth/bt_keys.h"

#define SECOND_WAIT_MS 60000 /* for the other Joy-Con */

static bool service_enabled;
static bool dock_active;
static u32 service_retry_at, service_scan_at, service_connect_at, service_poll_at, popup_at;
static gui_bt_state_t service_last_state;
static u32 service_ready, service_try, popup_close_at;
static lv_task_t *service_task;
static lv_obj_t *pair_popup;
static lv_obj_t *menu_bg, *menu_box;
static lv_task_t *menu_task;
static char menu_text[256];

static void _service_stop(void);
static void service_tick(void *unused);
static void _menu_delete(void);

static const char *_pad_name(gui_bt_pad_t t)
{
    switch (t)
    {
    case BT_PAD_JOYCON_L: return "Left Joy-Con";
    case BT_PAD_JOYCON_R: return "Right Joy-Con";
    case BT_PAD_PRO:      return "Pro Controller";
    default:              return "Controller";
    }
}

static bool _link_ready(u32 i)
{
    return gui_bt_link_state(i) == BT_READY;
}

static u32 _ready_mask(void)
{
    u32 mask = 0;
    for (u32 i = 0; i < BT_LINK_MAX; i++)
        if (_link_ready(i))
            mask |= BIT(i);
    return mask;
}

/* The one Joy-Con connected while its partner is not, else unknown. */
static gui_bt_pad_t _lone_joycon(void)
{
    u32 mask = _ready_mask();
    if (mask != BIT(0) && mask != BIT(1))
        return BT_PAD_UNKNOWN;
    gui_bt_pad_t t = gui_bt_link_pad(mask >> 1)->type;
    return (t == BT_PAD_JOYCON_L || t == BT_PAD_JOYCON_R) ? t : BT_PAD_UNKNOWN;
}

static bool _link_busy(void)
{
    for (u32 i = 0; i < BT_LINK_MAX; i++)
        if (gui_bt_link_state(i) != BT_IDLE && !_link_ready(i))
            return true;
    return false;
}

static bool _linked(void)
{
    return _ready_mask() || _link_busy();
}

static void _popup_close(void)
{
    popup_close_at = 0;
    if (pair_popup)
    {
        lv_obj_del(pair_popup);
        pair_popup = NULL;
    }
    if (service_task)
    {
        lv_task_set_period(service_task, 5);
        lv_task_set_prio(service_task, LV_TASK_PRIO_HIGH);
    }
}

static void _popup_update(void)
{
    if (!pair_popup)
        return;

    gui_bt_state_t link = BT_IDLE;
    for (u32 i = 0; i < BT_LINK_MAX; i++)
        if (gui_bt_link_state(i) != BT_IDLE && !_link_ready(i))
            link = gui_bt_link_state(i);

    const char *state;
    switch (link)
    {
    case BT_CONNECTING: state = "Connecting..."; break;
    case BT_SECURING:   state = "Securing..."; break;
    case BT_CHANNELS:   state = "Setting Channels..."; break;
    case BT_SETUP:      state = "Pairing..."; break;
    default:
        if (gui_bt_state() == BT_FAILED)
            state = "Radio error";
        else if (_lone_joycon() == BT_PAD_JOYCON_L)
            state = "Waiting for the right Joy-Con...";
        else if (_lone_joycon() == BT_PAD_JOYCON_R)
            state = "Waiting for the left Joy-Con...";
        else
            state = "Searching...";
        break;
    }

    char text[96];
    s_printf(text, "#FF8000 Pair Controller#\n\n#C7EA46 %s#", state);
    lv_mbox_set_text(pair_popup, text);
}

static void _popup_open(void)
{
    if (pair_popup || menu_bg)
        return;

    /* The pairing menu owns the top layer so nothing can cover it. */
    pair_popup = lv_mbox_create(lv_layer_top(), NULL);
    lv_mbox_set_recolor_text(pair_popup, true);
    lv_obj_set_width(pair_popup, LV_HOR_RES / 3);
    lv_obj_align(pair_popup, NULL, LV_ALIGN_IN_TOP_RIGHT, -LV_DPI / 4, LV_DPI / 2);
    lv_obj_set_top(pair_popup, true);
    popup_at = 0;
    _popup_update();
    if (service_task)
    {
        lv_task_set_period(service_task, 5);
        lv_task_set_prio(service_task, LV_TASK_PRIO_HIGH);
    }
}

static void _notify_paired(u32 i)
{
    const gui_bt_pad_state_t *pad = gui_bt_link_pad(i);
    const gui_bt_dev_t *dev = gui_bt_link_dev(i);
    char text[256];

    s_printf(text, "#FF8000 Controller paired#\n\n#96FF00 %s#",
        dev->name[0] ? dev->name : _pad_name(pad->type));

    lv_obj_t *mbox = lv_mbox_create(lv_layer_top(), NULL);
    lv_mbox_set_recolor_text(mbox, true);
    lv_mbox_set_text(mbox, text);
    lv_obj_set_width(mbox, LV_HOR_RES / 3);
    lv_obj_align(mbox, NULL, LV_ALIGN_IN_TOP_RIGHT, -LV_DPI / 4, LV_DPI / 2);
    lv_obj_set_top(mbox, true);
    lv_mbox_start_auto_close(mbox, 2500);
}

void gui_bt_pair_poll(void)
{
    gui_bt_state_t s = gui_bt_state();
    if (s == BT_OFF || s == BT_FAILED)
        return;

    u32 now = get_tmr_us();
    if ((u32)(now - service_poll_at) < 5000)
        return;
    service_poll_at = now;
    gui_bt_poll();
}

static void _service_stop(void)
{
    service_enabled = false;
    service_last_state = BT_OFF;
    service_poll_at = 0;
    service_ready = 0;
    dock_active = false;
    _popup_close();
    if (service_task)
    {
        lv_task_del(service_task);
        service_task = NULL;
    }
    gui_bt_close();
    bt_keys_flush();
}

void gui_bt_pair_service(void)
{
    gui_bt_pair_poll();

    if (!service_enabled)
        return;

    u32 now = get_tmr_ms();
    gui_bt_state_t s = gui_bt_state();

    if (pair_popup && (u32)(now - popup_at) >= 250)
    {
        popup_at = now;
        _popup_update();
    }

    bool wanted = dock_active || menu_bg;

    /* Outside the dock and the menu, only keep an existing controller link
     * alive. Otherwise shut the radio down so nothing runs in the background. */
    if (!wanted && !_linked())
    {
        _service_stop();
        return;
    }

    if (gui_bt_opening() || s == BT_OFF || s == BT_FAILED)
    {
        if (!gui_bt_opening())
        {
            if (!wanted || (s32)(now - service_retry_at) < 0)
                return;
            bt_keys_load();
        }

        int res = gui_bt_open();
        if (res > 0)
        {
            service_scan_at = now;
            service_connect_at = now;
            service_try = 0;
            service_ready = 0;
            service_last_state = BT_IDLE;
        }
        else if (res < 0)
            service_retry_at = now + 10000;
        return;
    }

    u32 ready = _ready_mask();
    if (ready != service_ready)
    {
        u32 gained = ready & ~service_ready;
        service_ready = ready;
        for (u32 i = 0; i < BT_LINK_MAX; i++)
            if (gained & BIT(i))
                _notify_paired(i);

        if (gained)
        {
            if (pair_popup && _lone_joycon() != BT_PAD_UNKNOWN)
            {
                popup_close_at = now + SECOND_WAIT_MS;
                service_scan_at = now;
            }
            else
                _popup_close();
            bt_keys_flush();
        }
        else if (!ready && dock_active)
        {
            _popup_open();
            popup_close_at = 0;
            service_scan_at = now;
        }
    }

    if (popup_close_at && (s32)(now - popup_close_at) >= 0 && !_link_busy())
        _popup_close();

    if (s != service_last_state)
    {
        if ((service_last_state == BT_SCANNING || service_last_state == BT_NAMING) && s == BT_IDLE)
        {
            if (!gui_bt_dev_count())
                service_scan_at = now + (pair_popup || menu_bg ? 0 : 5000);
        }
        service_last_state = s;
    }

    /* Search for a first controller, or with the popup up for a partner. */
    gui_bt_pad_t lone = _lone_joycon();
    bool asking = pair_popup || menu_bg; /* the user is watching */
    bool search = !ready || (asking && lone != BT_PAD_UNKNOWN);
    bool radio = s == BT_IDLE || s == BT_SCANNING || s == BT_NAMING;
    if (!wanted || !search || !radio || _link_busy())
        return;

    if (service_try < gui_bt_dev_count())
    {
        if ((s32)(now - service_connect_at) < 0)
            return;
        u32 i = service_try++;
        const gui_bt_dev_t *d = gui_bt_dev(i);
        if (gui_bt_linked(d->addr) ||
            (lone == BT_PAD_JOYCON_L && strstr(d->name, "(L)")) ||
            (lone == BT_PAD_JOYCON_R && strstr(d->name, "(R)")))
            return;
        if (gui_bt_connect(i))
            service_connect_at = now + 1000;
    }
    else if (s == BT_IDLE && (s32)(now - service_scan_at) >= 0)
    {
        gui_bt_scan();
        service_try = 0;
        service_scan_at = now + (asking ? 1000 : 12000);
    }
}

static void service_tick(void *unused)
{
    (void)unused;
    gui_bt_pair_service();
}

static void _service_start(u32 delay)
{
    service_enabled = true;
    service_retry_at = get_tmr_ms() + delay;
    service_scan_at = 0;
    service_connect_at = 0;

    if (!service_task)
        service_task = lv_task_create(service_tick, 1, LV_TASK_PRIO_HIGHEST, NULL);
    else
    {
        lv_task_set_period(service_task, 1);
        lv_task_set_prio(service_task, LV_TASK_PRIO_HIGHEST);
    }
}

static void _menu_update(void *unused)
{
    (void)unused;
    if (!menu_box)
        return;

    char text[256];
    strcpy(text, "#FF8000 Controllers#\n");

    for (u32 i = 0; i < BT_LINK_MAX; i++)
    {
        const char *name = "#808080 Empty#";
        const char *state = "";
        gui_bt_state_t link = gui_bt_link_state(i);
        if (link != BT_IDLE)
        {
            const gui_bt_dev_t *dev = gui_bt_link_dev(i);
            name = dev->name[0] ? dev->name : _pad_name(gui_bt_link_pad(i)->type);
            state = link == BT_READY ? " - #96FF00 Connected#" : " - #FFDD00 Connecting...#";
        }
        s_printf(text + strlen(text), "\n%d. %s%s", i + 1, name, state);
    }
    strcat(text, "\n\nHold the #C7EA46 sync button# to pair a controller.");

    if (!strcmp(text, menu_text))
        return;
    strcpy(menu_text, text);

    lv_mbox_set_text(menu_box, text);
    lv_obj_align(menu_box, NULL, LV_ALIGN_CENTER, 0, 0);
}

static void _menu_delete(void)
{
    if (menu_task)
    {
        lv_task_del(menu_task);
        menu_task = NULL;
    }
    if (menu_bg)
    {
        lv_obj_del(menu_bg);
        menu_bg = NULL;
        menu_box = NULL;
    }
}

static void _menu_close(void)
{
    _menu_delete();

    if (!dock_active && !_linked())
        _service_stop();
}

/* Takes over the pairing the console stored in the attached Joy-Cons. */
static void _pair_attached(void)
{
    u32 added = bt_keys_sync();

    lv_obj_t *mbox = lv_mbox_create(lv_layer_top(), NULL);
    lv_mbox_set_recolor_text(mbox, true);
    lv_mbox_set_text(mbox, added ? "#96FF00 Controllers paired#"
                                 : "#FFDD00 Failed to sync#\n3rd party controller?");
    lv_obj_set_width(mbox, LV_HOR_RES / 3);
    lv_obj_align(mbox, NULL, LV_ALIGN_IN_TOP_RIGHT, -LV_DPI / 4, LV_DPI / 2);
    lv_obj_set_top(mbox, true);
    lv_mbox_start_auto_close(mbox, 2500);
}

static lv_res_t _menu_action(lv_obj_t *btns, const char *txt)
{
    (void)btns;
    if (strstr(txt, "Pair"))
    {
        _pair_attached();
        return LV_RES_OK;
    }
    _menu_close();
    return LV_RES_INV;
}

void gui_bt_pair_menu_toggle(void)
{
    if (menu_bg)
    {
        _menu_close();
        return;
    }

    _popup_close();

    menu_bg = lv_obj_create(lv_scr_act(), NULL);
    lv_obj_set_style(menu_bg, &mbox_darken);
    lv_obj_set_size(menu_bg, LV_HOR_RES, LV_VER_RES);

    static const char *buttons[] = { "\224Pair connected controllers", "\222Close", "" };
    menu_box = lv_mbox_create(menu_bg, NULL);
    lv_mbox_set_recolor_text(menu_box, true);
    lv_obj_set_width(menu_box, LV_HOR_RES / 2);
    lv_mbox_set_text(menu_box, "#FF8000 Controllers#");
    lv_mbox_add_btns(menu_box, buttons, _menu_action);
    lv_obj_set_top(menu_box, true);
    menu_text[0] = 0;
    _menu_update(NULL);
    menu_task = lv_task_create(_menu_update, 250, LV_TASK_PRIO_MID, NULL);

    if (gui_bt_state() == BT_OFF || gui_bt_state() == BT_FAILED)
        _service_start(300);
}

void gui_bt_pair_dock_start(void)
{
    dock_active = true;
    _service_start(0);
}

void gui_bt_pair_show(void)
{
    if (!gui_bt_pair_active())
        _popup_open();
}

void gui_bt_pair_dock_stop(void)
{
    dock_active = false;
    _popup_close();

    if (!menu_bg && !_linked())
        _service_stop();
}

void gui_bt_pair_shutdown(void)
{
    _menu_delete();
    _service_stop();
}

bool gui_bt_pair_waiting(void)
{
    return dock_active && pair_popup && !gui_bt_pair_active();
}

bool gui_bt_pair_active(void)
{
    for (u32 i = 0; i < BT_LINK_MAX; i++)
        if (_link_ready(i) && gui_bt_link_pad(i)->reports)
            return true;
    return false;
}

jc_gamepad_rpt_t *gui_bt_pair_merge(jc_gamepad_rpt_t *wired)
{
    static jc_gamepad_rpt_t merged;

    if (!gui_bt_pair_active())
        return wired;

    if (wired) {
        memcpy(&merged, wired, sizeof(merged));
    } else {
        memset(&merged, 0, sizeof(merged));
        merged.lstick_x = merged.lstick_y = merged.rstick_x = merged.rstick_y = 0x800;
    }

    for (u32 i = 0; i < BT_LINK_MAX; i++) {
        const gui_bt_pad_state_t *p = gui_bt_link_pad(i);
        if (!_link_ready(i) || !p->reports)
            continue;

        merged.buttons |= p->buttons;

        if (p->type == BT_PAD_PRO) {
            merged.conn_l = merged.conn_r = true;
            merged.lstick_x = p->stick[0];
            merged.lstick_y = p->stick[1];
            merged.rstick_x = p->stick[2];
            merged.rstick_y = p->stick[3];
            merged.batt_info_l = merged.batt_info_r = p->batt;
        }
        else if (p->type == BT_PAD_JOYCON_R) {
            merged.conn_r = true;
            merged.rstick_x = p->stick[2];
            merged.rstick_y = p->stick[3];
            merged.batt_info_r = p->batt;
        }
        else {
            merged.conn_l = true;
            merged.lstick_x = p->stick[0];
            merged.lstick_y = p->stick[1];
            merged.batt_info_l = p->batt;
        }
    }

    return &merged;
}
