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

static bool service_enabled;
static bool dock_active;
static u32 service_retry_at, service_scan_at, service_connect_at, service_poll_at, popup_at;
static gui_bt_state_t service_last_state;
static lv_task_t *service_task;
static lv_obj_t *pair_popup;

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

static void _popup_close(void)
{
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

    const char *state;
    switch (gui_bt_state())
    {
    case BT_READY:      state = "Paired"; break;
    case BT_FAILED:     state = "Radio error"; break;
    case BT_CONNECTING: state = "Connecting..."; break;
    case BT_SECURING:   state = "Securing..."; break;
    case BT_CHANNELS:   state = "Setting Channels..."; break;
    case BT_SETUP:      state = "Pairing..."; break;
    default:            state = "Searching..."; break;
    }

    char text[96];
    s_printf(text, "#FF8000 Pair Controller#\n\n#C7EA46 %s#", state);
    lv_mbox_set_text(pair_popup, text);
}

static void _popup_open(void)
{
    if (pair_popup)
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

static void _notify_paired(void)
{
    const gui_bt_pad_state_t *pad = gui_bt_pad();
    const gui_bt_dev_t *dev = gui_bt_connected() >= 0 ? gui_bt_dev(gui_bt_connected()) : NULL;
    char text[256];

    s_printf(text, "#FF8000 Controller paired#\n\n#96FF00 %s#",
        dev && dev->name[0] ? dev->name : _pad_name(pad->type));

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
    dock_active = false;
    _popup_close();
    if (service_task)
    {
        lv_task_del(service_task);
        service_task = NULL;
    }
    gui_bt_close();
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

    /* Outside the dock, only keep an existing controller link alive.
     * Otherwise shut the radio down so nothing runs in the background. */
    if (!dock_active && gui_bt_connected() < 0 && !gui_bt_pair_active())
    {
        _service_stop();
        return;
    }

    if (s == BT_OFF || s == BT_FAILED)
    {
        if (!dock_active)
            return;
        if ((s32)(now - service_retry_at) >= 0)
        {
            if (gui_bt_open())
            {
                service_scan_at = now;
                service_connect_at = now;
                service_last_state = BT_IDLE;
            }
            else
                service_retry_at = now + 10000;
        }
        return;
    }

    if (s != service_last_state)
    {
        if ((service_last_state == BT_SCANNING || service_last_state == BT_NAMING) && s == BT_IDLE)
        {
            if (gui_bt_dev_count())
                service_connect_at = now;
            else
                service_scan_at = now + (pair_popup ? 500 : 5000);
        }
        else if (s == BT_READY && service_last_state != BT_READY)
        {
            _popup_close();
            _notify_paired();
        }
        else if (service_last_state == BT_READY && s != BT_READY)
        {
            if (dock_active)
            {
                _popup_open();
                service_scan_at = now + 1000;
            }
        }
        service_last_state = s;
    }

    if (dock_active && s == BT_IDLE && gui_bt_connected() < 0)
    {
        if (gui_bt_dev_count() && (s32)(now - service_connect_at) >= 0)
        {
            if (gui_bt_connect(0))
                service_connect_at = now + (pair_popup ? 2000 : 6000);
        }
        else if (!gui_bt_dev_count() && (s32)(now - service_scan_at) >= 0)
        {
            gui_bt_scan();
            service_scan_at = now + (pair_popup ? 1000 : 12000);
        }
    }
}

static void service_tick(void *unused)
{
    (void)unused;
    gui_bt_pair_service();
}

void gui_bt_pair_dock_start(void)
{
    dock_active = true;
    service_enabled = true;
    service_retry_at = 0;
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

void gui_bt_pair_show(void)
{
    if (!gui_bt_pair_active())
        _popup_open();
}

void gui_bt_pair_dock_stop(void)
{
    dock_active = false;
    _popup_close();

    if (gui_bt_connected() < 0 && !gui_bt_pair_active())
        _service_stop();
}

void gui_bt_pair_shutdown(void)
{
    _service_stop();
}

bool gui_bt_pair_waiting(void)
{
    return dock_active && pair_popup && !gui_bt_pair_active();
}

bool gui_bt_pair_active(void)
{
    return gui_bt_state() == BT_READY && gui_bt_connected() >= 0 && gui_bt_pad()->reports != 0;
}

jc_gamepad_rpt_t *gui_bt_pair_merge(jc_gamepad_rpt_t *wired)
{
    static jc_gamepad_rpt_t merged;
    const gui_bt_pad_state_t *p = gui_bt_pad();

    if (!gui_bt_pair_active())
        return wired;

    if (wired) {
        memcpy(&merged, wired, sizeof(merged));
    } else {
        memset(&merged, 0, sizeof(merged));
        merged.lstick_x = merged.lstick_y = merged.rstick_x = merged.rstick_y = 0x800;
    }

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

    return &merged;
}
