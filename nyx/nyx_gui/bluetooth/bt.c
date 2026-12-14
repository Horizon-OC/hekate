/*
 * Copyright (c) 2026 Baptiste. M.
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
#include "bt.h"
#include "bt_keys.h"

#define GPH_OUT  0x12C
#define GPH_MCNF 0x18C
#define GPH_MOE  0x19C
#define GPH_MOUT 0x1AC
#define GPI_CNF  0x200
#define GPK_MCNF 0x288
#define GPK_MOE  0x298
#define PMX_PH1_WL_REG_ON PINMUX_AUX_WIFI_RST
#define GP_MWR(off, pins, hi) \
    (GPIO(off) = ((u32)(pins) << 8) | ((hi) ? (u32)(pins) : 0u))


#define BT_UART      UART_D
#define BT_UART_REGS ((volatile uart_t *)(UART_BASE + 0x300))

#define PMX_PH3_DEV_WAKE   0x1C0
#define PMX_PH4_BT_REG_ON  0x1C4
#define PMX_PH5_HOST_WAKE  0x1C8
#define PMX_PH7_BT_GPIO5   PINMUX_AUX_AP_WAKE_NFC      /* 0x1CC, NOT PH6 */
#define PMX_PK0_BT_GPIO2   (PINMUX_AUX_GPIO_PK3 - 0xC) /* 0x254 */
#define PMX_PK1_BT_GPIO3   (PINMUX_AUX_GPIO_PK3 - 0x8) /* 0x258 */
#define PMX_PK2_BT_GPIO4   (PINMUX_AUX_GPIO_PK3 - 0x4) /* 0x25C */

#define LSR_OVRF BIT(1)
#define LSR_PERR BIT(2)
#define LSR_FERR BIT(3)
#define LSR_BRK  BIT(4)
#define MSR_CTS  BIT(4)
#define FCR_TRIG16 (3u << 6)
#define FCR_TRIG8  (2u << 6)

#define BT_POR_MS     200
#define BT_RESET_MS   700
#define BT_FAST_BAUD  3000000

#define SCAN_LEN      0x08  /* inquiry length, x 1.28 s                    */
#define SCAN_GUARD_MS 13000
#define NAME_GUARD_MS 7000
#define CONN_GUARD_MS 12000 /* paging gives up by itself after 5.12 s      */
#define SEC_GUARD_MS  30000
#define CHAN_GUARD_MS 8000
#define SUB_RETRY_MS  300
#define SUB_TRIES     4
#define OPEN_WAIT_MS  1000 /* for a reconnecting pad to open its channels */

/* HCI opcodes. */
#define OP_INQUIRY          0x0401
#define OP_INQUIRY_CANCEL   0x0402
#define OP_CREATE_CONN      0x0405
#define OP_DISCONNECT       0x0406
#define OP_CREATE_CANCEL    0x0408
#define OP_REJECT_CONN      0x040A
#define OP_LINK_KEY_REPLY   0x040B
#define OP_LINK_KEY_NEG     0x040C
#define OP_PIN_NEG          0x040E
#define OP_AUTH_REQ         0x0411
#define OP_SET_ENCRYPT      0x0413
#define OP_NAME_REQ         0x0419
#define OP_READ_FLUSH_TO    0x0C27
#define OP_LINK_POLICY      0x080F
#define OP_LINK_POLICY_CONN 0x080D
#define OP_EXIT_SNIFF       0x0804
#define OP_ACCEPT_CONN      0x0409
#define OP_SCAN_ENABLE      0x0C1A
#define OP_PAGE_SCAN_ACT    0x0C1C
#define OP_PAGE_SCAN_TYPE   0x0C47
#define OP_QOS_SETUP        0x0807
#define OP_PKT_TYPE         0x040F
#define PKT_TYPES           0xFF1E
#define OP_READ_REMOTE_FEAT 0x041B
#define OP_READ_REMOTE_EXT  0x041C
#define OP_IO_CAP_REPLY     0x042B
#define OP_USER_CONF_REPLY  0x042C
#define OP_PASSKEY_NEG      0x042F
#define OP_SET_EVENT_MASK   0x0C01
#define OP_RESET            0x0C03
#define OP_INQUIRY_MODE     0x0C45
#define OP_SSP_MODE         0x0C56
#define OP_PIN_REPLY        0x040D
#define OP_READ_VERSION     0x1001
#define OP_READ_FEATURES    0x1003
#define OP_READ_BUFFER      0x1005
#define OP_READ_BDADDR      0x1009
#define OP_UPDATE_BAUD      0xFC18   /* Broadcom */
#define OP_MINIDRIVER       0xFC2E   /* Broadcom */

/* Broadcom's firmware patch, not part of Nyx: see thirdparty/bcm4356. */
#define PATCH_PATH          "bootloader/sys/BCM4356A3.hcd"
#define OP_WRITE_BDADDR     0xFC01   /* Broadcom */

/* L2CAP. */
#define PSM_HID_CTRL  0x0011
#define PSM_HID_INTR  0x0013
#define CID_SIGNAL    0x0001
#define CID_CTRL      0x0040   /* ours */
#define CID_INTR      0x0041

#define HID_RPT_FULL    0x30
#define HID_RPT_SUBCMD  0x21
#define HID_DATA_INPUT  0xA1
#define SUB_DEVICE_INFO 0x02
#define SUB_DATA_FORMAT 0x03
#define SUB_LEDS        0x30
static const u8 s_rumble_off[8] = { 0x00, 0x01, 0x40, 0x40, 0x00, 0x01, 0x40, 0x40 };

typedef struct {
    u16 psm, scid, dcid;
    bool conn, ours_ok, theirs_ok;
} chan_t;

static gui_bt_state_t s_state = BT_OFF; /* the radio; links have their own */
static u8 s_local[6];

static gui_bt_dev_t s_dev[BT_DEV_MAX];
static u32 s_dev_n;
static int s_pending = -1;       /* to connect once the scan has stopped    */
static u32 s_deadline;

typedef struct {
    gui_bt_state_t state;        /* BT_IDLE: free                           */
    gui_bt_dev_t dev;
    u16 handle;
    u32 outstanding;             /* ACL packets the radio still holds       */
    bool incoming;               /* a paired controller called us           */
    bool wait_ch;                /* for it to open the channels             */
    bool secure, paired, retried, redial;
    int blocked;                 /* the channel a security block stopped    */
    u32 deadline, open_at;
    u8 key[16];
    u8 key_addr[6];
    bool key_ok;
    chan_t ch[2];
    gui_bt_pad_state_t pad;
    u8 hid_pkt;
    u32 setup_step, setup_tries, setup_at;
    u32 l2_n, l2_need;
    u8 l2[1100];
} bt_link_t;

static bt_link_t s_link[BT_LINK_MAX];
static bt_link_t *L = &s_link[0]; /* the link being worked on */
static u8 s_sig_id = 1;


/* What gui_bt_open changed, to put back. */
static const struct { u32 id; u8 cfg; } s_rails[] = {
    { REGULATOR_LDO1, MAX77620_REG_LDO1_CFG },
    { REGULATOR_LDO7, MAX77620_REG_LDO7_CFG },
};
static u8 s_rail_saved[ARRAY_SIZE(s_rails)];
static u8 s_ame_saved, s_32k_saved;
static bool s_powered;
static bool s_slow, s_no_patch;

/* HCI command credits and a small queue for when there are none. */
#define CMDQ_N 16
static struct { u16 op; u8 len; u8 packet[24]; } s_cmdq[CMDQ_N];
static u32 s_cmdq_head, s_cmdq_n;
static u8 s_ncmd = 1;

/* The last Command Complete, for the synchronous set-up commands. */
static struct { u16 op; u8 status; u8 ret[16]; u32 seq; } s_cc;

/* ACL credits and a queue of L2CAP frames waiting for one. */
#define ACLQ_N 8
static struct { u16 handle, cid; u8 len; u8 d[64]; } s_aclq[ACLQ_N];
static u32 s_aclq_head, s_aclq_n;
static u32 s_acl_credits = 1;

/* The H4 reader. */
static struct {
    u8 type;          /* 0: waiting for a packet type                    */
    u32 hdr, need, n; /* header length, header+payload length, have      */
    u32 skip;         /* bytes of a vendor diagnostic packet to drop      */
    u8 buf[1100];
} s_rx;

static void _event(u8 code, const u8 *packet, u32 n);
static void _acl(const u8 *h, const u8 *d, u32 n);
static void _disconnect(void);
static void gui_bt_scan_stop(void);

/* ---- small helpers ------------------------------------------------------ */

static void _addr_str(char *out, const u8 *a)
{
    s_printf(out, "%02X:%02X:%02X:%02X:%02X:%02X",
             a[5], a[4], a[3], a[2], a[1], a[0]);
}

/* ---- the pins and the power-up (probe_bt.c's first arm) ------------------ */

static void _uart_cfg(u32 baud, u32 mcr)
{
    volatile uart_t *u = BT_UART_REGS;
    u32 div = clock_uart_use_src_div(BT_UART, baud)
                ? ((8 * baud + 408000000) / (16 * baud)) : 1;

    u->UART_IER_DLAB = 0;
    u->UART_LCR      = UART_LCR_DLAB | UART_LCR_WORD_LENGTH_8;
    u->UART_THR_DLAB = (u8)div;
    u->UART_IER_DLAB = (u8)(div >> 8);
    u->UART_LCR      = UART_LCR_WORD_LENGTH_8;   /* 8N1, as H4 wants */
    (void)u->UART_SPR;

    u->UART_IIR_FCR = UART_IIR_FCR_EN_FIFO;
    (void)u->UART_SPR;
    usleep(20);
    u->UART_MCR = 0;
    usleep(96);
    u->UART_IIR_FCR = FCR_TRIG16 | UART_IIR_FCR_EN_FIFO |
                      UART_IIR_FCR_TX_CLR | UART_IIR_FCR_RX_CLR;
    u->UART_MCR = mcr;
    (void)u->UART_SPR;
    usleep(200);
}

/* Clear the FIFOs, with the receive trigger set in the same write: a
 * change of trigger resets the FIFO anyway. */
static void _uart_flush(u32 trig)
{
    volatile uart_t *u = BT_UART_REGS;
    u->UART_IIR_FCR = trig | UART_IIR_FCR_EN_FIFO |
                      UART_IIR_FCR_RX_CLR | UART_IIR_FCR_TX_CLR;
    (void)u->UART_SPR;
    usleep(100);
    for (u32 n = 0; (u->UART_LSR & UART_LSR_RDR) && n < 512; n++)
        (void)u->UART_THR_DLAB;
    (void)u->UART_LSR;
}

/* The straps parked for a UART transport and both REG_ON pins low: see
 * bt_pads_park() in probe_bt.c for why each pin is set the way it is. */
static void _pads_park(void)
{
    PINMUX_AUX(PMX_PH5_HOST_WAKE) =
        PINMUX_INPUT_ENABLE | PINMUX_TRISTATE | PINMUX_PULL_NONE;
    GP_MWR(GPH_MCNF, GPIO_PIN_5, 1);
    GP_MWR(GPH_MOE,  GPIO_PIN_5, 0);

    PINMUX_AUX(PMX_PH3_DEV_WAKE) = PINMUX_INPUT_ENABLE | PINMUX_PULL_DOWN;
    GP_MWR(GPH_MOUT, GPIO_PIN_3, 0);
    GP_MWR(GPH_MCNF, GPIO_PIN_3, 1);
    GP_MWR(GPH_MOE,  GPIO_PIN_3, 1);

    PINMUX_AUX(PMX_PH7_BT_GPIO5) = PINMUX_INPUT_ENABLE | PINMUX_PULL_NONE;
    GP_MWR(GPH_MOUT, GPIO_PIN_7, 0);
    GP_MWR(GPH_MCNF, GPIO_PIN_7, 1);
    GP_MWR(GPH_MOE,  GPIO_PIN_7, 1);

    PINMUX_AUX(PMX_PK0_BT_GPIO2) = 2 | PINMUX_INPUT_ENABLE | PINMUX_PULL_DOWN;
    PINMUX_AUX(PMX_PK1_BT_GPIO3) = 2 | PINMUX_INPUT_ENABLE | PINMUX_PULL_DOWN;
    PINMUX_AUX(PMX_PK2_BT_GPIO4) = 2 | PINMUX_INPUT_ENABLE | PINMUX_PULL_NONE;
    GP_MWR(GPK_MCNF, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2, 1);
    GP_MWR(GPK_MOE,  GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2, 0);

    PINMUX_AUX(PMX_PH4_BT_REG_ON) = PINMUX_INPUT_ENABLE | PINMUX_PULL_DOWN;
    GP_MWR(GPH_MOUT, GPIO_PIN_4, 0);
    GP_MWR(GPH_MCNF, GPIO_PIN_4, 1);
    GP_MWR(GPH_MOE,  GPIO_PIN_4, 1);

    PINMUX_AUX(PMX_PH1_WL_REG_ON) = PINMUX_INPUT_ENABLE | PINMUX_PULL_DOWN;
    GP_MWR(GPH_MOUT, GPIO_PIN_1, 0);
    GP_MWR(GPH_MCNF, GPIO_PIN_1, 1);
    GP_MWR(GPH_MOE,  GPIO_PIN_1, 1);
}

static void _uart_pads(u32 rx_pull)
{
    PINMUX_AUX(PINMUX_AUX_UARTX_TX(BT_UART))  = PINMUX_PULL_NONE;
    PINMUX_AUX(PINMUX_AUX_UARTX_RX(BT_UART))  =
        PINMUX_INPUT_ENABLE | PINMUX_TRISTATE | rx_pull;
    PINMUX_AUX(PINMUX_AUX_UARTX_RTS(BT_UART)) = PINMUX_PULL_NONE;
    PINMUX_AUX(PINMUX_AUX_UARTX_CTS(BT_UART)) =
        PINMUX_INPUT_ENABLE | PINMUX_TRISTATE | PINMUX_PULL_UP;
    GPIO(GPI_CNF) &= ~(GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7);
    (void)GPIO(GPI_CNF);
}

/* WL_REG_ON back high, where the vendor GPIO hog leaves it: Wi-Fi is not
 * left dark while the screen is open. BT_REG_ON keeps the shared
 * regulators up on its own. */
static void _wl_reg_on_restore(void)
{
    PINMUX_AUX(PMX_PH1_WL_REG_ON) = PINMUX_INPUT_ENABLE | PINMUX_PULL_DOWN;
    GP_MWR(GPH_MOUT, GPIO_PIN_1, 1);
    GP_MWR(GPH_MCNF, GPIO_PIN_1, 1);
    GP_MWR(GPH_MOE,  GPIO_PIN_1, 1);
}

static void _power_up(void)
{
    for (u32 i = 0; i < ARRAY_SIZE(s_rails); i++) {
        s_rail_saved[i] = i2c_recv_byte(I2C_5, MAX77620_I2C_ADDR, s_rails[i].cfg);
        max7762x_regulator_enable(s_rails[i].id, true);
        msleep(5);
    }
    /* The radio's 32 kHz sleep clock, as the probe sets it. */
    s_ame_saved = i2c_recv_byte(I2C_5, MAX77620_I2C_ADDR, MAX77620_REG_AME_GPIO);
    if (!(s_ame_saved & BIT(4)))
        i2c_send_byte(I2C_5, MAX77620_I2C_ADDR, MAX77620_REG_AME_GPIO,
                      s_ame_saved | BIT(4));
    s_32k_saved = i2c_recv_byte(I2C_5, MAX77620_I2C_ADDR, MAX77620_REG_CNFG1_32K);
    if (!(s_32k_saved & MAX77620_CNFG1_32K_OUT0_EN))
        i2c_send_byte(I2C_5, MAX77620_I2C_ADDR, MAX77620_REG_CNFG1_32K,
                      s_32k_saved | MAX77620_CNFG1_32K_OUT0_EN);
    msleep(10);
    s_powered = true;

    clock_enable_uart(BT_UART);

    /* The cold power-on reset. */
    _pads_park();
    _uart_pads(PINMUX_PULL_DOWN);
    _uart_cfg(115200, 0);
    msleep(20);
    GP_MWR(GPH_MOUT, GPIO_PIN_4, 1);
    (void)GPIO(GPH_OUT);
    msleep(BT_POR_MS);
    _wl_reg_on_restore();

    _uart_pads(PINMUX_PULL_UP);
    usleep(2000);
    _uart_flush(FCR_TRIG16);
    uart_set_mode(BT_UART, UART_MCR_RTS);
    usleep(200);
    volatile uart_t *u = BT_UART_REGS;
    for (u32 i = 0; i < 500 && !(u->UART_MSR & MSR_CTS); i++)
        usleep(1000);
}

static void _power_down(void)
{
    if (!s_powered)
        return;
    /* BT_REG_ON first, then the UART: dropping RTS while the radio is
     * still powered could leave it holding a packet mid-send. */
    GP_MWR(GPH_MOUT, GPIO_PIN_4, 0);
    (void)GPIO(GPH_OUT);
    BT_UART_REGS->UART_MCR = 0;
    for (u32 i = 0; i < ARRAY_SIZE(s_rails); i++)
        i2c_send_byte(I2C_5, MAX77620_I2C_ADDR, s_rails[i].cfg, s_rail_saved[i]);
    i2c_send_byte(I2C_5, MAX77620_I2C_ADDR, MAX77620_REG_AME_GPIO, s_ame_saved);
    i2c_send_byte(I2C_5, MAX77620_I2C_ADDR, MAX77620_REG_CNFG1_32K, s_32k_saved);
    s_powered = false;
}

/* ---- H4 out --------------------------------------------------------------- */

static bool _tx(const u8 *b, u32 n)
{
    volatile uart_t *u = BT_UART_REGS;
    for (u32 i = 0; i < n; i++) {
        u32 spin = 20000;   /* 20 ms a byte: the radio held its RTS up */
        while (!(u->UART_LSR & UART_LSR_THRE)) {
            if (!--spin) {
                return false;
            }
            usleep(1);
        }
        u->UART_THR_DLAB = b[i];
    }
    return true;
}

static void _cmd_now(u16 op, const u8 *packet, u32 len)
{
    u8 h[4] = { 0x01, op & 0xFF, op >> 8, len };
    _tx(h, 4);
    if (len)
        _tx(packet, len);
    if (s_ncmd)
        s_ncmd--;
}

static void _cmd(u16 op, const void *packet, u32 len)
{
    if (s_ncmd && !s_cmdq_n) {
        _cmd_now(op, packet, len);
        return;
    }
    if (s_cmdq_n == CMDQ_N || len > sizeof(s_cmdq[0].packet)) {
        return;
    }
    u32 i = (s_cmdq_head + s_cmdq_n++) % CMDQ_N;
    s_cmdq[i].op = op;
    s_cmdq[i].len = len;
    memcpy(s_cmdq[i].packet, packet, len);
}

static void _cmd_kick(void)
{
    while (s_ncmd && s_cmdq_n) {
        u32 i = s_cmdq_head;
        s_cmdq_head = (s_cmdq_head + 1) % CMDQ_N;
        s_cmdq_n--;
        _cmd_now(s_cmdq[i].op, s_cmdq[i].packet, s_cmdq[i].len);
    }
}

static void _cmd_addr(u16 op, const u8 *addr)
{
    _cmd(op, addr, 6);
}

static void _cmd_handle(u16 op, u8 extra, bool with_extra)
{
    u8 packet[3] = { L->handle & 0xFF, L->handle >> 8, extra };
    _cmd(op, packet, with_extra ? 3 : 2);
}

static bt_link_t *_link_by_handle(u16 handle)
{
    for (u32 i = 0; i < BT_LINK_MAX; i++)
        if (s_link[i].state != BT_IDLE && s_link[i].handle == handle)
            return &s_link[i];
    return NULL;
}

static bt_link_t *_link_by_addr(const u8 *addr)
{
    for (u32 i = 0; i < BT_LINK_MAX; i++)
        if (s_link[i].state != BT_IDLE && !memcmp(s_link[i].dev.addr, addr, 6))
            return &s_link[i];
    return NULL;
}

static bt_link_t *_link_free(void)
{
    for (u32 i = 0; i < BT_LINK_MAX; i++)
        if (s_link[i].state == BT_IDLE)
            return &s_link[i];
    return NULL;
}

static bool _link_connecting(void)
{
    for (u32 i = 0; i < BT_LINK_MAX; i++)
        if (s_link[i].state == BT_CONNECTING)
            return true;
    return false;
}

static void _l2cap_now(u16 handle, u16 cid, const u8 *d, u32 n)
{
    u16 hf = (handle & 0x0FFF) | 0x2000;   /* first, flushable */
    u8 h[9] = { 0x02, hf & 0xFF, hf >> 8, (n + 4) & 0xFF, (n + 4) >> 8,
                n & 0xFF, n >> 8, cid & 0xFF, cid >> 8 };
    _tx(h, sizeof(h));
    _tx(d, n);
    if (s_acl_credits)
        s_acl_credits--;
    bt_link_t *l = _link_by_handle(handle);
    if (l)
        l->outstanding++;
}

static void _l2cap_send(u16 cid, const u8 *d, u32 n)
{
    if (L->handle == 0xFFFF)
        return;
    if (s_acl_credits && !s_aclq_n) {
        _l2cap_now(L->handle, cid, d, n);
        return;
    }
    if (s_aclq_n == ACLQ_N || n > sizeof(s_aclq[0].d))
        return;   /* a report: the next one replaces it */
    u32 i = (s_aclq_head + s_aclq_n++) % ACLQ_N;
    s_aclq[i].handle = L->handle;
    s_aclq[i].cid = cid;
    s_aclq[i].len = n;
    memcpy(s_aclq[i].d, d, n);
}

static void _acl_kick(void)
{
    while (s_acl_credits && s_aclq_n) {
        u32 i = s_aclq_head;
        s_aclq_head = (s_aclq_head + 1) % ACLQ_N;
        s_aclq_n--;
        if (_link_by_handle(s_aclq[i].handle))
            _l2cap_now(s_aclq[i].handle, s_aclq[i].cid, s_aclq[i].d, s_aclq[i].len);
    }
}

/* ---- H4 in ------------------------------------------------------------------ */

/* Length-driven, as probe_bt.c's reader: Broadcom parts send packet types
 * H4 does not define, and the LM diagnostic one (0x07) is 63 bytes with no
 * length field, which can hold anything, so nothing is ever found by
 * scanning for a type byte. */
static void _rx_byte(u8 b)
{
    if (s_rx.skip) {
        s_rx.skip--;
        return;
    }
    if (!s_rx.type) {
        switch (b) {
        case 0x04: s_rx.hdr = 2; break;   /* event: code, length        */
        case 0x02: s_rx.hdr = 4; break;   /* ACL: handle, length (16)   */
        case 0x03: s_rx.hdr = 3; break;   /* SCO: handle, length (8)    */
        case 0x07: s_rx.skip = 63; return;
        case 0x00: case 0x31: case 0x34: return;
        default:   return;  /* lost sync: wait for a type */
        }
        s_rx.type = b;
        s_rx.n = 0;
        s_rx.need = 0;
        return;
    }
    if (s_rx.n < sizeof(s_rx.buf))
        s_rx.buf[s_rx.n] = b;
    s_rx.n++;
    if (!s_rx.need && s_rx.n == s_rx.hdr) {
        u32 plen = s_rx.type == 0x04 ? s_rx.buf[1]
                 : s_rx.type == 0x02 ? (u32)(s_rx.buf[2] | s_rx.buf[3] << 8)
                 : s_rx.buf[2];
        s_rx.need = s_rx.hdr + plen;
    }
    if (s_rx.need && s_rx.n >= s_rx.need) {
        u8 type = s_rx.type;
        s_rx.type = 0;
        if (s_rx.n > sizeof(s_rx.buf)) {
            return;
        }
        if (type == 0x04)
            _event(s_rx.buf[0], s_rx.buf + 2, s_rx.buf[1]);
        else if (type == 0x02)
            _acl(s_rx.buf, s_rx.buf + 4, s_rx.n - 4);
    }
}

/* Read until the line is quiet or max_us elapsed. */
/* Line-idle timeout before a burst is considered finished. */
#define RX_IDLE_US 200


static void _rx_pump(u32 max_us)
{
    volatile uart_t *u = BT_UART_REGS;
    u32 t0 = get_tmr_us(), last = t0;
    bool got = false;
    for (;;) {
        u32 lsr = u->UART_LSR;
        u32 now = get_tmr_us();
        if (lsr & UART_LSR_RDR) {
            _rx_byte(u->UART_THR_DLAB & 0xFF);
            last = now;
            got = true;
        } else if (!got || now - last >= RX_IDLE_US) {
            /* Nothing was waiting: return immediately instead of idling.
             * The next poll is soon enough for the stateful H4 parser. */
            break;
        }
        if (now - t0 >= max_us)
            break;
    }
}

/* A set-up command and its Command Complete, waited for. */
static bool _cmd_sync(u16 op, const void *packet, u32 len, u32 ms)
{
    u32 seq = s_cc.seq;
    s_ncmd = 1;
    _cmd_now(op, packet, len);
    u32 end = get_tmr_ms() + ms;
    while ((s32)(end - get_tmr_ms()) > 0) {
        _rx_pump(2000);
        if (s_cc.seq != seq && s_cc.op == op)
            return s_cc.status == 0;
    }
    return false;
}

/* ---- devices ---------------------------------------------------------------- */

static int _dev_find(const u8 *addr)
{
    for (u32 i = 0; i < s_dev_n; i++)
        if (!memcmp(s_dev[i].addr, addr, 6))
            return i;
    return -1;
}

static gui_bt_pad_t _type_from_name(const char *n)
{
    if (strstr(n, "(L)"))
        return BT_PAD_JOYCON_L;
    if (strstr(n, "(R)"))
        return BT_PAD_JOYCON_R;
    if (strstr(n, "Pro Controller"))
        return BT_PAD_PRO;
    return BT_PAD_UNKNOWN;
}

static void _name_set(gui_bt_dev_t *d, const u8 *s, u32 max)
{
    u32 n = 0;
    for (; n < max && n < sizeof(d->name) - 1 && s[n]; n++)
        d->name[n] = (s[n] >= 0x20 && s[n] < 0x7F) ? s[n] : '?';
    d->name[n] = 0;
}

/* Class of device major Peripheral (0x05) that is not a keyboard or a
 * mouse (bits 6-7): Joy-Cons and the Pro Controller are 0x002508 (gamepad),
 * and a licensed pad may say joystick or nothing more. */
static bool _cod_is_pad(u32 cod)
{
    return ((cod >> 8) & 0x1F) == 0x05 && !(cod & 0xC0);
}

static void _dev_add(const u8 *addr, u8 psrm, u32 cod, u16 clk, s8 rssi,
                     const u8 *eir, u32 eir_n)
{
    if (!_cod_is_pad(cod)) {
        /* Said once per search, so a pad this misses can be told apart. */
        if (((cod >> 8) & 0x1F) == 0x05 && _dev_find(addr) < 0) {
            char a[20], buf[64];
            _addr_str(a, addr);
            s_printf(buf, "skipped %s, class %06X (keyboard or mouse)", a, cod);
        }
        return;
    }
    int i = _dev_find(addr);
    if (i < 0) {
        if (s_dev_n == BT_DEV_MAX)
            return;
        i = s_dev_n++;
        memset(&s_dev[i], 0, sizeof(s_dev[i]));
        memcpy(s_dev[i].addr, addr, 6);
        char a[20], buf[64];
        _addr_str(a, addr);
        s_printf(buf, "found %s, class %06X", a, cod);
    }
    gui_bt_dev_t *d = &s_dev[i];
    d->psrm = psrm;
    d->cod = cod;
    d->clock_off = clk;
    d->rssi = rssi;
    /* An extended inquiry result may carry the name already. */
    for (u32 o = 0; eir && o + 1 < eir_n && eir[o]; o += eir[o] + 1) {
        u8 l = eir[o], t = eir[o + 1];
        if ((t == 0x09 || t == 0x08) && l > 1 && o + 1 + l <= eir_n) {
            _name_set(d, eir + o + 2, l - 1);
            d->named = true;
        }
    }
}

/* Inquiry results come in parallel arrays: every address, then every
 * repetition mode, and so on (Core 5.x Vol 4 Part E 7.7.2 and 7.7.33). */
static void _inquiry_result(const u8 *packet, u32 n, bool with_rssi)
{
    if (n < 1)
        return;
    /* 14 bytes a response either way: address 6, repetition mode 1,
     * reserved 2 (or 1, then RSSI 1 at the end), class 3, clock offset 2. */
    u32 k = packet[0];
    if (n < 1 + k * 14)
        return;
    const u8 *addr = packet + 1;
    const u8 *psrm = addr + 6 * k;
    const u8 *res  = psrm + k;
    const u8 *cod  = res + (with_rssi ? 1 : 2) * k;
    const u8 *clk  = cod + 3 * k;
    const u8 *rssi = clk + 2 * k;
    for (u32 i = 0; i < k; i++)
        _dev_add(addr + 6 * i, psrm[i],
                 cod[3 * i] | cod[3 * i + 1] << 8 | cod[3 * i + 2] << 16,
                 clk[2 * i] | clk[2 * i + 1] << 8,
                 with_rssi ? (s8)rssi[i] : 0, NULL, 0);
}

static void _name_next(void);
static void _connect_now(const gui_bt_dev_t *dev);
static void _connect_idx(u32 idx);

static void _go_idle(void)
{
    s_state = BT_IDLE;
    if (s_pending >= 0) {
        u32 idx = s_pending;
        s_pending = -1;
        _connect_idx(idx);
    }
}

static void _name_next(void)
{
    if (s_pending >= 0) {
        _go_idle();
        return;
    }
    for (u32 i = 0; i < s_dev_n; i++) {
        gui_bt_dev_t *d = &s_dev[i];
        if (d->named)
            continue;
        d->named = true;
        u8 packet[10];
        memcpy(packet, d->addr, 6);
        packet[6] = d->psrm;
        packet[7] = 0;
        packet[8] = d->clock_off & 0xFF;
        packet[9] = (d->clock_off >> 8) | 0x80;   /* the offset is valid */
        _cmd(OP_NAME_REQ, packet, sizeof(packet));
        s_state = BT_NAMING;
        s_deadline = get_tmr_ms() + NAME_GUARD_MS;
        return;
    }
    _go_idle();
}

/* ---- L2CAP --------------------------------------------------------------------- */

static void _sig(u8 code, u8 id, const u8 *d, u16 n)
{
    u8 b[64];
    if (n > sizeof(b) - 4)
        return;
    b[0] = code;
    b[1] = id;
    b[2] = n & 0xFF;
    b[3] = n >> 8;
    memcpy(b + 4, d, n);
    _l2cap_send(CID_SIGNAL, b, 4 + n);
}

static void _ch_open(int i)
{
    chan_t *c = &L->ch[i];
    c->conn = c->ours_ok = c->theirs_ok = false;
    u8 d[4] = { c->psm & 0xFF, c->psm >> 8, c->scid & 0xFF, c->scid >> 8 };
    _sig(0x02, s_sig_id++, d, sizeof(d));
    L->state = BT_CHANNELS;
    L->deadline = get_tmr_ms() + CHAN_GUARD_MS;
}

static void _ch_config(int i)
{
    /* No options: the default MTU, 672, holds any report. (With the MTU
     * said out loud, as BlueZ says it, a Joy-Con on the console answered
     * nothing more, where it had configured the channel without it.) */
    u8 d[4] = { L->ch[i].dcid & 0xFF, L->ch[i].dcid >> 8, 0, 0 };
    _sig(0x04, s_sig_id++, d, sizeof(d));
}

/* Output report 0x01 at the full length its report descriptor gives it,
 * 48 bytes after the id: a HID device may drop a report of any other
 * length (on the console, short ones were never answered). */
#define OUT_REPORT_LEN 49

/* On the input channel as HID DATA, as HOS sends it, or on the control
 * channel as SET_REPORT, which the controller has to answer at once with a
 * HANDSHAKE: proof, either way, that what is sent reaches it. */
static void _subcmd(u8 cmd, const u8 *arg, u32 n, bool control)
{
    u8 b[1 + OUT_REPORT_LEN];
    if (n > 8)
        n = 8;
    memset(b, 0, sizeof(b));
    b[0] = control ? 0x52 : 0xA2;   /* SET_REPORT / DATA, type output */
    b[1] = 0x01;                 /* output report: rumble + subcommand */
    b[2] = L->hid_pkt++ & 0x0F;
    memcpy(b + 3, s_rumble_off, 8);
    b[11] = cmd;
    if (n)
        memcpy(b + 12, arg, n);
    _l2cap_send(L->ch[control ? 0 : 1].dcid, b, sizeof(b));
}

static void _setup_send(void)
{
    static const u8 full = HID_RPT_FULL;
    u8 led = L == &s_link[0] ? 0x01 : 0x02;   /* the player light */
    bool control = L->setup_tries >= 2;       /* the last two tries */
    switch (L->setup_step) {
    case 0: _subcmd(SUB_DATA_FORMAT, &full, 1, control); break;
    case 1: _subcmd(SUB_DEVICE_INFO, NULL, 0, control); break;
    case 2: _subcmd(SUB_LEDS, &led, 1, control); break;
    }
    L->setup_at = get_tmr_ms();
}

static void _setup_next(void)
{
    L->setup_tries = 0;
    if (++L->setup_step >= 3) {
        L->state = BT_READY;
        return;
    }
    _setup_send();
}

static bool _ch_ready(int i)
{
    chan_t *c = &L->ch[i];
    return c->conn && c->ours_ok && c->theirs_ok;
}

static void _ch_check(int i)
{
    if (!_ch_ready(i) || L->state == BT_SETUP || L->state == BT_READY)
        return;
    if (!_ch_ready(0) || !_ch_ready(1)) {
        if (i == 0 && !L->wait_ch && !L->ch[1].conn)
            _ch_open(1);
        return;
    }
    L->state = BT_SETUP;
    L->wait_ch = false;
    L->setup_step = 0;
    L->setup_tries = 0;
    _setup_send();
}

static int _ch_by_scid(u16 cid)
{
    for (int i = 0; i < 2; i++)
        if (L->ch[i].scid == cid)
            return i;
    return -1;
}

static void _secure(void);

static void _signal(const u8 *d, u32 n)
{
    /* One frame may carry several commands. */
    while (n >= 4) {
        u8 code = d[0], id = d[1];
        u32 len = d[2] | d[3] << 8;
        const u8 *packet = d + 4;
        if (len > n - 4)
            return;
        switch (code) {
        case 0x02: { /* Connection Request: the controller opens one */
            if (len < 4)
                break;
            u16 psm = packet[0] | packet[1] << 8, rcid = packet[2] | packet[3] << 8;
            int i = psm == PSM_HID_CTRL ? 0 : psm == PSM_HID_INTR ? 1 : -1;
            u8 r[8] = { 0, 0, rcid & 0xFF, rcid >> 8, 0, 0, 0, 0 };
            if (i < 0) {
                r[4] = 0x02;   /* PSM not supported */
                _sig(0x03, id, r, sizeof(r));
                break;
            }
            L->ch[i].dcid = rcid;
            L->ch[i].conn = true;
            L->ch[i].ours_ok = L->ch[i].theirs_ok = false;
            r[0] = L->ch[i].scid & 0xFF;
            r[1] = L->ch[i].scid >> 8;
            _sig(0x03, id, r, sizeof(r));
            _ch_config(i);
            break;
        }
        case 0x03: { /* Connection Response */
            if (len < 8)
                break;
            u16 dcid = packet[0] | packet[1] << 8, scid = packet[2] | packet[3] << 8;
            u16 res = packet[4] | packet[5] << 8;
            int i = _ch_by_scid(scid);
            if (i < 0)
                break;
            if (res == 0) {
                L->ch[i].dcid = dcid;
                L->ch[i].conn = true;
                _ch_config(i);
            } else if (res == 1) {
                /* pending: the answer comes later */
            } else if (res == 3 && !L->secure) {
                L->blocked = i;
                _secure();
            } else {
                char buf[64];
                s_printf(buf, "The %s channel was refused (%d)",
                         i ? "input" : "control", res);
                _disconnect();
            }
            break;
        }
        case 0x04: { /* Configuration Request: accept theirs */
            if (len < 4)
                break;
            u16 dcid = packet[0] | packet[1] << 8;
            int i = _ch_by_scid(dcid);
            if (i < 0)
                break;
            /* Accepted, with their MTU echoed when they gave one, as BlueZ
             * answers. */
            u8 r[10] = { L->ch[i].dcid & 0xFF, L->ch[i].dcid >> 8, 0, 0, 0, 0 };
            u32 rn = 6;
            for (u32 o = 4; o + 1 < len; o += 2 + packet[o + 1]) {
                if ((packet[o] & 0x7F) == 0x01 && packet[o + 1] == 2 && o + 3 < len) {
                    r[6] = 0x01;
                    r[7] = 0x02;
                    r[8] = packet[o + 2];
                    r[9] = packet[o + 3];
                    rn = 10;
                }
            }
            _sig(0x05, id, r, rn);
            L->ch[i].theirs_ok = true;
            _ch_check(i);
            break;
        }
        case 0x05: { /* Configuration Response */
            if (len < 6)
                break;
            u16 scid = packet[0] | packet[1] << 8, res = packet[4] | packet[5] << 8;
            int i = _ch_by_scid(scid);
            if (i < 0)
                break;
            if (res == 0) {
                L->ch[i].ours_ok = true;
                _ch_check(i);
            } else {
                _disconnect();
            }
            break;
        }
        case 0x06: { /* Disconnection Request */
            if (len < 4)
                break;
            _sig(0x07, id, packet, 4);
            int i = _ch_by_scid(packet[0] | packet[1] << 8);
            if (i >= 0) {
                L->ch[i].conn = false;
                _disconnect();
            }
            break;
        }
        case 0x08: /* Echo Request */
            _sig(0x09, id, packet, len);
            break;
        case 0x09: { /* Echo Response */
            char buf[48];
            s_printf(buf, "echo answered, %d bytes", len);
            break;
        }
        case 0x0A: { /* Information Request: nothing extended */
            if (len < 2)
                break;
            u16 type = packet[0] | packet[1] << 8;
            u8 r[12] = { packet[0], packet[1], 0, 0 };
            if (type == 2) {          /* extended features: none */
                _sig(0x0B, id, r, 8);
            } else if (type == 3) {   /* fixed channels: signalling */
                r[4] = 0x02;
                _sig(0x0B, id, r, 12);
            } else {
                r[2] = 1;             /* not supported */
                _sig(0x0B, id, r, 4);
            }
            break;
        }
        case 0x01: { /* Command Reject */
            char buf[48];
            s_printf(buf, "l2cap command rejected (%d)", len >= 2 ? packet[0] : -1);
            break;
        }
        default:
            break;
        }
        d += 4 + len;
        n -= 4 + len;
    }
}

/* ---- the controller's reports ------------------------------------------------- */

static void _report(const u8 *r, u32 n)
{
    if (n < 12)
        return;
    u8 id = r[0];
    if (id != HID_RPT_FULL && id != HID_RPT_SUBCMD)
        return;
    L->pad.buttons = r[3] | r[4] << 8 | r[5] << 16;
    L->pad.stick[0] = r[6] | (r[7] & 0x0F) << 8;
    L->pad.stick[1] = (r[7] >> 4) | r[8] << 4;
    L->pad.stick[2] = r[9] | (r[10] & 0x0F) << 8;
    L->pad.stick[3] = (r[10] >> 4) | r[11] << 4;
    L->pad.batt = (r[2] >> 4) & 0x0E;
    if (id == HID_RPT_FULL)
        L->pad.reports++;

    /* What it is, whenever it says: a first answer can come after the
     * set-up has moved on, and the view follows the type. */
    if (id == HID_RPT_SUBCMD && n >= 18 && r[14] == SUB_DEVICE_INFO &&
        r[17] >= 1 && r[17] <= 3) {
        L->pad.type = (gui_bt_pad_t)r[17];
        if (L->paired)
            bt_keys_add(L->key_addr, L->key, r[17]);
    }
    if (id == HID_RPT_SUBCMD && n >= 15 && L->state == BT_SETUP) {
        u8 sub = r[14];
        static const u8 want[] = { SUB_DATA_FORMAT, SUB_DEVICE_INFO, SUB_LEDS };
        if (L->setup_step < 3 && sub == want[L->setup_step])
            _setup_next();
    }
}

static void _l2cap(u16 cid, const u8 *d, u32 n)
{
    if (cid == CID_SIGNAL) {
        _signal(d, n);
        return;
    }
    /* HID DATA input report. */
    if (cid == L->ch[1].scid && n >= 2 && d[0] == HID_DATA_INPUT)
        _report(d + 1, n - 1);
}

static void _acl(const u8 *h, const u8 *d, u32 n)
{
    u16 hf = h[0] | h[1] << 8;
    bt_link_t *l = _link_by_handle(hf & 0x0FFF);
    if (!l)
        return;
    L = l;
    u8 pb = (hf >> 12) & 3;
    if (pb != 1) {                /* a start: the L2CAP header is here */
        if (n < 4)
            return;
        L->l2_need = 4 + (d[0] | d[1] << 8);
        L->l2_n = 0;
        if (L->l2_need > sizeof(L->l2)) {
            L->l2_need = 0;
            return;
        }
    }
    if (!L->l2_need)
        return;
    u32 take = n;
    if (L->l2_n + take > L->l2_need)
        take = L->l2_need - L->l2_n;
    memcpy(L->l2 + L->l2_n, d, take);
    L->l2_n += take;
    if (L->l2_n == L->l2_need) {
        L->l2_need = 0;
        _l2cap(L->l2[2] | L->l2[3] << 8, L->l2 + 4, L->l2_n - 4);
    }
}

/* ---- HCI events ------------------------------------------------------------ */

static void _secure(void)
{
    L->state = BT_SECURING;
    L->deadline = get_tmr_ms() + SEC_GUARD_MS;
    _cmd_handle(OP_AUTH_REQ, 0, false);
}

/* Frees the current link; the radio and the other link carry on. */
static void _link_down(void)
{
    u16 handle = L->handle;
    s_acl_credits += L->outstanding;
    L->outstanding = 0;
    L->handle = 0xFFFF;
    L->state = BT_IDLE;
    L->ch[0].conn = L->ch[1].conn = false;
    L->wait_ch = false;
    L->l2_need = 0;

    u32 n = s_aclq_n;
    s_aclq_n = 0;
    for (u32 i = 0; i < n; i++) {
        u32 from = (s_aclq_head + i) % ACLQ_N;
        if (s_aclq[from].handle != handle)
            s_aclq[(s_aclq_head + s_aclq_n++) % ACLQ_N] = s_aclq[from];
    }
    _acl_kick();
}

static void _links_reset(void)
{
    for (u32 i = 0; i < BT_LINK_MAX; i++) {
        L = &s_link[i];
        memset(L, 0, sizeof(*L));
        L->state = BT_IDLE;
        L->handle = 0xFFFF;
        L->blocked = -1;
        L->ch[0] = (chan_t){ PSM_HID_CTRL, CID_CTRL };
        L->ch[1] = (chan_t){ PSM_HID_INTR, CID_INTR };
    }
    L = &s_link[0];
    s_cmdq_n = s_aclq_n = 0;
}

static void _link_start(const gui_bt_dev_t *d, bool incoming)
{
    L->dev = *d;
    L->state = BT_CONNECTING;
    L->deadline = get_tmr_ms() + CONN_GUARD_MS;
    L->handle = 0xFFFF;
    L->incoming = incoming;
    L->wait_ch = false;
    L->secure = L->paired = false;
    L->blocked = -1;
    L->ch[0].conn = L->ch[1].conn = false;
    memset(&L->pad, 0, sizeof(L->pad));
    L->pad.type = incoming ? (gui_bt_pad_t)bt_keys_type(d->addr) : _type_from_name(d->name);
}

/* A paired controller pages us instead of answering an inquiry. */
static void _connect_request(const u8 *addr, u8 link_type)
{
    u8 r[7];
    memcpy(r, addr, 6);

    u8 type = bt_keys_type(addr);
    bt_link_t *l = _link_free();
    if (link_type != 1 || !type || !l || _link_by_addr(addr) || _link_connecting()) {
        r[6] = 0x0F;   /* unacceptable BD_ADDR */
        _cmd(OP_REJECT_CONN, r, 7);
        return;
    }

    gui_bt_dev_t d = { 0 };
    memcpy(d.addr, addr, 6);
    d.named = true;
    const char *name = type == BT_PAD_JOYCON_L ? "Joy-Con (L)" :
                       type == BT_PAD_JOYCON_R ? "Joy-Con (R)" : "Pro Controller";
    _name_set(&d, (const u8 *)name, sizeof(d.name));

    s_pending = -1;
    if (s_state == BT_SCANNING)
        _cmd(OP_INQUIRY_CANCEL, NULL, 0);
    s_state = BT_IDLE;

    L = l;
    L->retried = L->redial = false;
    _link_start(&d, true);
    r[6] = 0x00;       /* we are the central */
    _cmd(OP_ACCEPT_CONN, r, 7);
}

static void _event(u8 code, const u8 *packet, u32 n)
{
    char buf[96];
    switch (code) {
    case 0x0E: /* Command Complete: ncmd, opcode, status, return */
        if (n < 3)
            break;
        s_ncmd = packet[0];
        s_cc.op = packet[1] | packet[2] << 8;
        s_cc.status = n > 3 ? packet[3] : 0;
        memset(s_cc.ret, 0, sizeof(s_cc.ret));
        if (n > 4)
            memcpy(s_cc.ret, packet + 4, MIN(n - 4, sizeof(s_cc.ret)));
        s_cc.seq++;
        if (s_cc.op == OP_INQUIRY_CANCEL && s_state == BT_SCANNING)
            _name_next();
        _cmd_kick();
        break;

    case 0x0F: { /* Command Status: status, ncmd, opcode */
        if (n < 4)
            break;
        u8 st = packet[0];
        u16 op = packet[2] | packet[3] << 8;
        s_ncmd = packet[1];
        if (st) {
            if (op == OP_INQUIRY) {
                s_state = BT_IDLE;
            } else if (op == OP_CREATE_CONN) {
                for (u32 i = 0; i < BT_LINK_MAX; i++)
                    if (s_link[i].state == BT_CONNECTING && !s_link[i].incoming)
                        s_link[i].state = BT_IDLE;
            } else if (op == OP_NAME_REQ) {
                _name_next();
            } else if (op == OP_AUTH_REQ) {
                /* A reconnecting pad may be authenticating already. */
                for (u32 i = 0; i < BT_LINK_MAX; i++)
                    if (s_link[i].state == BT_SECURING && !s_link[i].incoming) {
                        L = &s_link[i];
                        _disconnect();
                    }
            } else {
                s_printf(buf, "command %04X refused (0x%02X)", op, st);
            }
        }
        _cmd_kick();
        break;
    }

    case 0x13: { /* Number Of Completed Packets: k, k handles, k counts */
        u32 k = n ? packet[0] : 0;
        for (u32 i = 0; i < k && 1 + 2 * k + 2 * i + 1 < n; i++) {
            u32 handle = (packet[1 + 2 * i] | packet[2 + 2 * i] << 8) & 0x0FFF;
            u32 done = packet[1 + 2 * k + 2 * i] | packet[1 + 2 * k + 2 * i + 1] << 8;
            bt_link_t *l = _link_by_handle(handle);
            if (!l)
                continue;     /* given back when the link went down */
            l->outstanding -= MIN(done, l->outstanding);
            s_acl_credits += done;
        }
        _acl_kick();
        break;
    }

    case 0x02: /* Inquiry Result */
        _inquiry_result(packet, n, false);
        break;
    case 0x22: /* Inquiry Result with RSSI */
        _inquiry_result(packet, n, true);
        break;
    case 0x2F: /* Extended Inquiry Result: one, then 240 bytes of EIR */
        if (n >= 15)
            _dev_add(packet + 1, packet[7], packet[9] | packet[10] << 8 | packet[11] << 16,
                     packet[12] | packet[13] << 8, (s8)packet[14], packet + 15, n - 15);
        break;
    case 0x01: /* Inquiry Complete */
        if (s_state == BT_SCANNING)
            _name_next();
        break;

    case 0x07: { /* Remote Name Request Complete: status, addr, name */
        if (n >= 7) {
            int i = _dev_find(packet + 1);
            if (i >= 0 && !packet[0])
                _name_set(&s_dev[i], packet + 7, n - 7);
            if (i >= 0) {
                s_printf(buf, "name of device %d: %s", i,
                         packet[0] ? "(no answer)" : s_dev[i].name);
            }
        }
        if (s_state == BT_NAMING)
            _name_next();
        break;
    }

    case 0x03: { /* Connection Complete: status, handle, addr, link, enc */
        if (n < 11)
            break;
        bt_link_t *l = _link_by_addr(packet + 3);
        if (!l || l->state != BT_CONNECTING)
            break;
        L = l;
        if (packet[0]) {
            L->state = BT_IDLE;
            break;
        }
        L->handle = (packet[1] | packet[2] << 8) & 0x0FFF;
        L->l2_need = 0;
        s_printf(buf, "connected, handle %03X", L->handle);
        /* What it supports (in the trace), then pairing before anything
         * is opened, as BlueZ pairs a controller first: on the console a
         * Switch controller hung up on an HID channel asked for before. */
        _cmd_handle(OP_READ_REMOTE_FEAT, 0, false);
        _cmd_handle(OP_READ_REMOTE_EXT, 1, true);
        /* Whether a packet the radio counts as done may have been dropped
         * (a flush timeout other than 0, which is never). */
        _cmd_handle(OP_READ_FLUSH_TO, 0, false);
        /* And said again on the link itself, in case the connection's
         * types did not carry over to the controller's own use. */
        {
            u8 t[4] = { L->handle & 0xFF, L->handle >> 8, PKT_TYPES & 0xFF, PKT_TYPES >> 8 };
            _cmd(OP_PKT_TYPE, t, sizeof(t));
        }
        /* Poll often: basic-rate full reports need several slots. */
        {
            u8 q[20] = { L->handle & 0xFF, L->handle >> 8, 0, 0x02,
                         0x40, 0x1F, 0, 0,          /* token rate 8000 B/s */
                         0, 0, 0, 0,                /* peak: unspecified   */
                         0xC4, 0x09, 0, 0,          /* latency 2500 us     */
                         0xFF, 0xFF, 0xFF, 0xFF };  /* delay variation any */
            _cmd(OP_QOS_SETUP, q, sizeof(q));
        }
        _secure();
        break;
    }

    case 0x04: /* Connection Request: addr, class, link type */
        if (n >= 10)
            _connect_request(packet, packet[9]);
        break;

    case 0x05: { /* Disconnection Complete: status, handle, reason */
        if (n < 4)
            break;
        bt_link_t *l = _link_by_handle((packet[1] | packet[2] << 8) & 0x0FFF);
        if (!l)
            break;
        L = l;
        u8 reason = packet[3];
        if (reason == 0x05 && L->incoming && L->state == BT_SECURING)
            bt_keys_flip(L->dev.addr);
        if (L->state == BT_SECURING) {
            s_printf(buf, "disconnected while pairing, reason %02X", reason);
        }
        bool redial = L->redial;
        _link_down();
        if (redial) {
            /* A pairing failed on the first try: a fresh link for the
             * second, as a controller may refuse to start again on one
             * that just failed. */
            L->redial = false;
            _connect_now(&L->dev);
        }
        break;
    }

    case 0x17: { /* Link Key Request: addr */
        if (n < 6)
            break;
        bt_link_t *l = _link_by_addr(packet);
        u8 r[22];
        memcpy(r, packet, 6);
        bool have = false;
        /* A pad found by inquiry is in sync mode and wants a new pairing,
         * so the cached key is only for those calling us. */
        if (l && l->incoming)
            have = bt_keys_get(packet, r + 6);
        else if (l && l->key_ok && !memcmp(packet, l->key_addr, 6)) {
            memcpy(r + 6, l->key, 16);
            have = true;
        }
        if (have)
            _cmd(OP_LINK_KEY_REPLY, r, sizeof(r));
        else
            _cmd_addr(OP_LINK_KEY_NEG, packet);
        break;
    }

    case 0x31: { /* IO Capability Request: addr */
        if (n < 6)
            break;
        u8 r[9];
        memcpy(r, packet, 6);
        r[6] = 0x03;               /* NoInputNoOutput: "just works" */
        r[7] = 0x00;               /* no OOB data */
        r[8] = 0x04;               /* general bonding, no MITM, as BlueZ */
        _cmd(OP_IO_CAP_REPLY, r, sizeof(r));
        break;
    }
    case 0x32: /* IO Capability Response: addr, io, oob, auth */
        if (n >= 9) {
            s_printf(buf, "its io capability %d, oob %d, auth %02X", packet[6], packet[7], packet[8]);
        }
        break;
    case 0x33: /* User Confirmation Request: addr, value */
        if (n >= 6) {
            _cmd_addr(OP_USER_CONF_REPLY, packet);
        }
        break;
    case 0x34: /* User Passkey Request: we have no keyboard */
        if (n >= 6) {
            _cmd_addr(OP_PASSKEY_NEG, packet);
        }
        break;
    case 0x16: /* PIN Code Request: legacy pairing */
        if (n >= 6) {
            /* Not Simple Pairing: the old way, with a PIN. 0000 is the
             * one a device without a keypad is most often built with. */
            u8 r[23] = { 0 };
            memcpy(r, packet, 6);
            r[6] = 4;
            memcpy(r + 7, "0000", 4);
            _cmd(OP_PIN_REPLY, r, sizeof(r));
        }
        break;
    case 0x36: /* Simple Pairing Complete: status, addr */
        if (n >= 1) {
            s_printf(buf, "simple pairing complete, status %02X", packet[0]);
        }
        break;
    case 0x18: { /* Link Key Notification: addr, key, type */
        bt_link_t *l = n >= 22 ? _link_by_addr(packet) : NULL;
        if (l) {
            memcpy(l->key_addr, packet, 6);
            memcpy(l->key, packet + 6, 16);
            l->key_ok = true;
            l->paired = true;
            bt_keys_add(packet, packet + 6, l->pad.type ? l->pad.type : BT_PAD_PRO);
            s_printf(buf, "link key received, type %d", n > 22 ? packet[22] : -1);
        }
        break;
    }

    case 0x06: { /* Authentication Complete: status, handle */
        if (n < 3)
            break;
        bt_link_t *l = _link_by_handle((packet[1] | packet[2] << 8) & 0x0FFF);
        if (!l || l->state != BT_SECURING)
            break;
        L = l;
        s_printf(buf, "authentication complete, status %02X", packet[0]);
        if (!packet[0]) {
            _cmd_handle(OP_SET_ENCRYPT, 0x01, true);
        } else if (L->incoming) {
            if (packet[0] == 0x05)       /* wrong key: try the other order */
                bt_keys_flip(L->dev.addr);
            if (packet[0] != 0x23 && packet[0] != 0x2A) { /* not a collision */
                L->state = BT_CHANNELS;
                L->deadline = get_tmr_ms() + CHAN_GUARD_MS;
                _disconnect();
            }
        } else {
            if (!L->retried)
                L->retried = L->redial = true;
            _disconnect();
        }
        break;
    }

    case 0x08: { /* Encryption Change: status, handle, on */
        if (n < 4)
            break;
        bt_link_t *l = _link_by_handle((packet[1] | packet[2] << 8) & 0x0FFF);
        if (!l || l->state != BT_SECURING)
            break;
        L = l;
        if (packet[0] || !packet[3]) {
            _disconnect();
            break;
        }
        L->secure = true;
        if (L->incoming) {
            L->wait_ch = true;
            L->state = BT_CHANNELS;
            L->open_at = get_tmr_ms() + OPEN_WAIT_MS;
            L->deadline = get_tmr_ms() + CHAN_GUARD_MS;
        } else {
            _ch_open(L->blocked >= 0 ? L->blocked : 0);
            L->blocked = -1;
        }
        break;
    }

    case 0x14: { /* Mode Change: status, handle, mode, interval */
        if (n < 6 || packet[0] || packet[3] != 2)
            break;
        bt_link_t *l = _link_by_handle((packet[1] | packet[2] << 8) & 0x0FFF);
        if (!l)
            break;
        L = l;
        /* Wake it and disable sniff on this link. */
        s_printf(buf, "it went to sniff mode (every %d slots): back to active",
                 packet[4] | packet[5] << 8);
        u8 pol[4] = { L->handle & 0xFF, L->handle >> 8, 0x01, 0x00 };
        _cmd(OP_LINK_POLICY_CONN, pol, sizeof(pol));
        _cmd_handle(OP_EXIT_SNIFF, 0, false);
        break;
    }

    case 0x10: /* Hardware Error */
        s_printf(buf, "The radio reported a hardware error (0x%02X)",
                 n ? packet[0] : 0);
        _links_reset();
        s_state = BT_IDLE;
        break;

    default:
        break;
    }
}


static bool _baud_up(void)
{
    static const u8 rate[6] = { 0, 0, BT_FAST_BAUD & 0xFF, (BT_FAST_BAUD >> 8) & 0xFF,
                                (BT_FAST_BAUD >> 16) & 0xFF, 0 };
    if (!_cmd_sync(OP_UPDATE_BAUD, rate, sizeof(rate), 500))
        return false;
    msleep(5);
    _uart_cfg(BT_FAST_BAUD, 0);
    _uart_flush(FCR_TRIG8);
    uart_set_mode(BT_UART, UART_MCR_RTS_EN | UART_MCR_CTS_EN);
    return true;
}

static int _patch_load(void)
{
    if (s_no_patch)
        return 0;

    bool mounted = sd_get_card_mounted();
    if (!mounted && sd_mount())
        return 0;
    u32 size = 0;
    u8 *hcd = sd_file_read(PATCH_PATH, &size);
    if (!mounted)
        sd_unmount();

    int res = 0;
    if (hcd && _cmd_sync(OP_MINIDRIVER, NULL, 0, 500)) {
        msleep(50);
        res = 1;
        u32 o = 0;
        for (; o + 3 <= size && o + 3 + hcd[o + 2] <= size; o += 3 + hcd[o + 2]) {
            u16 op = hcd[o] | hcd[o + 1] << 8;
            if (!_cmd_sync(op, hcd + o + 3, hcd[o + 2], 1000)) {
                res = -1;
                break;
            }
        }
        msleep(250);
    }
    free(hcd);
    return res;
}

bool gui_bt_open(void)
{
    if (s_state != BT_OFF && s_state != BT_FAILED)
        return true;
    memset(&s_rx, 0, sizeof(s_rx));
    s_dev_n = 0;
    s_pending = -1;

    s_ncmd = 1;
    s_acl_credits = 1;
    _links_reset();

    _power_up();

    bool ok = false;
    for (u32 t = 0; t < 3 && !ok; t++)
        ok = _cmd_sync(OP_RESET, NULL, 0, BT_RESET_MS);
    if (!ok) {
        _power_down();
        s_state = BT_FAILED;
        return false;
    }

    msleep(100);

    _uart_flush(FCR_TRIG8);
    uart_set_mode(BT_UART, UART_MCR_RTS_EN | UART_MCR_CTS_EN);

    bool fast = !s_slow && _baud_up();

    int patched = _patch_load();
    if (patched < 0) {
        /* Half loaded: start over without it. */
        s_no_patch = true;
        _power_down();
        s_state = BT_FAILED;
        return false;
    }
    if (patched) {
        /* It restarted, at the slow rate. */
        _uart_cfg(115200, 0);
        _uart_flush(FCR_TRIG8);
        uart_set_mode(BT_UART, UART_MCR_RTS_EN | UART_MCR_CTS_EN);
        if (!_cmd_sync(OP_RESET, NULL, 0, BT_RESET_MS)) {
            s_no_patch = true;
            _power_down();
            s_state = BT_FAILED;
            return false;
        }
        msleep(100);
        fast = !s_slow && _baud_up();
    }

    /* The console's own address, so controllers paired in HOS call us. */
    u8 host[6];
    if (bt_keys_host(host))
        _cmd_sync(OP_WRITE_BDADDR, host, sizeof(host), 500);

    if (_cmd_sync(OP_READ_BDADDR, NULL, 0, 500))
        memcpy(s_local, s_cc.ret, 6);
    else if (fast) {
        s_slow = true;
        _power_down();
        s_state = BT_FAILED;
        return false;
    }
    if (_cmd_sync(OP_READ_BUFFER, NULL, 0, 500)) {
        s_acl_credits = s_cc.ret[3] | s_cc.ret[4] << 8;
        if (!s_acl_credits)
            s_acl_credits = 1;
    }
    char a[20], buf[96];
    if (_cmd_sync(OP_READ_VERSION, NULL, 0, 500)) {
        s_printf(buf, "firmware: HCI %d rev %04X, LMP %d sub %04X, maker %04X",
                 s_cc.ret[0], s_cc.ret[1] | s_cc.ret[2] << 8, s_cc.ret[3],
                 s_cc.ret[6] | s_cc.ret[7] << 8, s_cc.ret[4] | s_cc.ret[5] << 8);
    }
    if (_cmd_sync(OP_READ_FEATURES, NULL, 0, 500)) {
        s_printf(buf, "simple pairing in the radio: %s",
                 (s_cc.ret[6] & 0x08) ? "yes" : "NO");
    }

    static const u8 mask[8] = { 0xFF, 0xFF, 0xFB, 0xFF, 0x07, 0xF8, 0xBF, 0x1D };
    static const u8 one = 1;
    static const u8 page_scan = 0x02;
    static const u8 page_activity[4] = { 0x00, 0x01, 0x12, 0x00 };
    /* Allow role switch and sniff. */
    static const u8 policy[2] = { 0x05, 0x00 };
    static const struct { u16 op; const u8 *packet; u8 n; const char *what; } init[] = {
        { OP_SET_EVENT_MASK, mask, 8, "the event mask" },
        { OP_SSP_MODE,       &one, 1, "simple pairing" },
        { OP_INQUIRY_MODE,   &one, 1, "inquiry with RSSI" },
        { OP_LINK_POLICY,    policy, 2, "the default link policy" },
        { OP_PAGE_SCAN_ACT,  page_activity, 4, "the page scan timing" },
        { OP_PAGE_SCAN_TYPE, &one, 1, "interlaced page scan" },
        { OP_SCAN_ENABLE,    &page_scan, 1, "page scan" },
    };
    for (u32 i = 0; i < ARRAY_SIZE(init); i++) {
        if (!_cmd_sync(init[i].op, init[i].packet, init[i].n, 500)) {
            s_printf(buf, "the radio refused %s (status %02X)", init[i].what,
                     s_cc.op == init[i].op ? s_cc.status : 0xFF);
        }
    }
    s_ncmd = 1;

    _addr_str(a, s_local);
    s_printf(buf, "radio up, address %s, %d ACL buffers", a, s_acl_credits);

    s_state = BT_IDLE;
    return true;
}

void gui_bt_close(void)
{
    if (s_state == BT_OFF)
        return;
    if (s_powered && s_state != BT_FAILED) {
        if (s_state == BT_SCANNING)
            _cmd(OP_INQUIRY_CANCEL, NULL, 0);
        for (u32 i = 0; i < BT_LINK_MAX; i++) {
            L = &s_link[i];
            if (L->state != BT_IDLE)
                _disconnect();
        }
        u32 end = get_tmr_ms() + 500;
        while ((s_link[0].handle != 0xFFFF || s_link[1].handle != 0xFFFF) &&
               (s32)(end - get_tmr_ms()) > 0)
            _rx_pump(2000);
    }
    _power_down();
    _links_reset();
    s_state = BT_OFF;
}

static void _link_poll(u32 now)
{
    switch (L->state) {
    case BT_CONNECTING:
        if ((s32)(now - L->deadline) > 0) {
            _cmd_addr(OP_CREATE_CANCEL, L->dev.addr);
            L->state = BT_IDLE;
        }
        break;
    case BT_SECURING:
    case BT_CHANNELS:
        if (L->wait_ch && L->state == BT_CHANNELS && (s32)(now - L->open_at) > 0) {
            L->wait_ch = false;
            if (!L->ch[0].conn)
                _ch_open(0);
            else if (!L->ch[1].conn)
                _ch_open(1);
        }
        if ((s32)(now - L->deadline) > 0) {
            L->deadline = now + 2000;
            _disconnect();
        }
        break;
    case BT_SETUP:
        if ((s32)(now - L->setup_at) >= SUB_RETRY_MS) {
            if (++L->setup_tries >= SUB_TRIES) {
                /* No answer to this one: go on, reports may come anyway. */
                _setup_next();
            } else {
                _setup_send();
            }
        }
        break;
    default:
        break;
    }
}

void gui_bt_poll(void)
{
    if (s_state == BT_OFF || s_state == BT_FAILED)
        return;
    _rx_pump(8000);     /* at most 8 ms of every poll */

    u32 now = get_tmr_ms();
    if ((s_state == BT_SCANNING || s_state == BT_NAMING) && (s32)(now - s_deadline) > 0)
        _name_next();

    for (u32 i = 0; i < BT_LINK_MAX; i++) {
        L = &s_link[i];
        _link_poll(now);
    }
}

void gui_bt_scan(void)
{
    if (s_state != BT_IDLE)
        return;
    s_dev_n = 0;
    u8 inquiry[5] = { 0x33, 0x8B, 0x9E, SCAN_LEN, 0x00 };   /* GIAC, 10.24 s */
    _cmd(OP_INQUIRY, inquiry, sizeof(inquiry));
    s_state = BT_SCANNING;
    s_deadline = get_tmr_ms() + SCAN_GUARD_MS;
}

static void gui_bt_scan_stop(void)
{
    if (s_state == BT_SCANNING)
        _cmd(OP_INQUIRY_CANCEL, NULL, 0);
}

static void _connect_now(const gui_bt_dev_t *dev)
{
    gui_bt_dev_t d = *dev;   /* it may be the link's own */
    _link_start(&d, false);
    u8 params[13];
    memcpy(params, d.addr, 6);
    /* Basic rate packet types only. */
    params[6] = PKT_TYPES & 0xFF;
    params[7] = PKT_TYPES >> 8;
    params[8] = d.psrm;
    params[9] = 0;
    params[10] = d.clock_off & 0xFF;
    params[11] = (d.clock_off >> 8) | 0x80;
    params[12] = 0x01;                /* it may take the master role */
    _cmd(OP_CREATE_CONN, params, sizeof(params));
}

static void _connect_idx(u32 idx)
{
    bt_link_t *l = _link_free();
    if (!l || idx >= s_dev_n || _link_by_addr(s_dev[idx].addr) || _link_connecting())
        return;
    L = l;
    L->retried = L->redial = false;
    _connect_now(&s_dev[idx]);
}

bool gui_bt_connect(u32 idx)
{
    if (idx >= s_dev_n || !_link_free() || _link_by_addr(s_dev[idx].addr) || _link_connecting())
        return false;
    if (s_state == BT_SCANNING) {
        s_pending = idx;
        gui_bt_scan_stop();
        return true;
    }
    if (s_state == BT_NAMING) {
        s_pending = idx;     /* once the name request in flight answers */
        return true;
    }
    if (s_state != BT_IDLE)
        return false;
    _connect_idx(idx);
    return true;
}

static void _disconnect(void)
{
    if (L->state == BT_CONNECTING) {
        _cmd_addr(OP_CREATE_CANCEL, L->dev.addr);
        L->state = BT_IDLE;
        return;
    }
    if (L->handle != 0xFFFF) {
        u8 r[3] = { L->handle & 0xFF, L->handle >> 8, 0x13 };
        _cmd(OP_DISCONNECT, r, 3);
    }
}

gui_bt_state_t gui_bt_state(void)        { return s_state; }
u32 gui_bt_dev_count(void)               { return s_dev_n; }
const gui_bt_dev_t *gui_bt_dev(u32 idx)  { return idx < s_dev_n ? &s_dev[idx] : NULL; }
bool gui_bt_linked(const u8 *addr)       { return _link_by_addr(addr) != NULL; }
gui_bt_state_t gui_bt_link_state(u32 i)  { return i < BT_LINK_MAX && s_state != BT_OFF ? s_link[i].state : BT_IDLE; }
const gui_bt_dev_t *gui_bt_link_dev(u32 i)       { return &s_link[i].dev; }
const gui_bt_pad_state_t *gui_bt_link_pad(u32 i) { return &s_link[i].pad; }
