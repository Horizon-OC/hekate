/*
 * Minimal Bluetooth Classic HID host for Nintendo controllers.
 * HCI over UART-D, L2CAP HID control/interrupt channels and SSP pairing.
 * One controller at a time; all operation is polled.
 */
#ifndef _BT_H_
#define _BT_H_

#include <utils/types.h>

#define BT_DEV_MAX 8

typedef enum {
    BT_OFF,
    BT_FAILED,
    BT_IDLE,
    BT_SCANNING,
    BT_NAMING,
    BT_CONNECTING,
    BT_SECURING,
    BT_CHANNELS,
    BT_SETUP,
    BT_READY,
} gui_bt_state_t;

typedef enum {
    BT_PAD_UNKNOWN,
    BT_PAD_JOYCON_L,
    BT_PAD_JOYCON_R,
    BT_PAD_PRO,
} gui_bt_pad_t;

typedef struct {
    u8 addr[6];
    u32 cod;
    s8 rssi;
    u8 psrm;
    u16 clock_off;
    char name[40];
    bool named;
} gui_bt_dev_t;

typedef struct {
    gui_bt_pad_t type;
    u32 buttons;
    u16 stick[4];
    u8 batt;
    u32 reports;
} gui_bt_pad_state_t;

bool gui_bt_open(void);
void gui_bt_close(void);
void gui_bt_poll(void);

void gui_bt_scan(void);
bool gui_bt_connect(u32 idx);

gui_bt_state_t gui_bt_state(void);
u32 gui_bt_dev_count(void);
const gui_bt_dev_t *gui_bt_dev(u32 idx);
int gui_bt_connected(void);
const gui_bt_pad_state_t *gui_bt_pad(void);

#endif
