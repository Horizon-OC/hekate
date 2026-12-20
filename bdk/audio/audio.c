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

/* Special thanks to CTCaer for his invaluable work on audio init */

/* All chapter names are from the alc5640 datasheet                             */
/* Even though Switch uses ALC5639, they are virtually identical                */
/* https://www.alldatasheet.com/datasheet-pdf/view/1132327/REALTEK/ALC5640.html */
#include <bdk.h>
#include "audio.h"

#include <string.h>

#define APE_ADMAIF_OFF   0x10000u   /* 0x702D0000 */
#define APE_AXBAR_OFF    0x10800u   /* 0x702D0800 */
#define APE_I2S1_OFF     0x11000u   /* 0x702D1000 */
#define APE_ADMA_OFF     0x22000u   /* 0x702E2000 */

#define ADMAIF_GLOBAL_ENABLE     (APE_ADMAIF_OFF + 0x700)
#define ADMAIF_GLOBAL_SOFT_RST   (APE_ADMAIF_OFF + 0x704)
#define ADMAIF_CH0_TX_ENABLE     (APE_ADMAIF_OFF + 0x300)
#define ADMAIF_CH0_TX_CIF_CTRL   (APE_ADMAIF_OFF + 0x320)
#define ADMAIF_CH0_TX_FIFO_CTRL  (APE_ADMAIF_OFF + 0x328)
#define ADMAIF_CH0_TX_FIFO_WRITE (APE_ADMAIF_OFF + 0x32C)
#define ADMAIF_TX_FIFO_CTRL_PIO  BIT(31)
#define ADMAIF_CH0_SOFT_RST      (APE_ADMAIF_OFF + 0x304)
#define ADMAIF_CH0_CIF_VAL       0x40113340u
#define ADMAIF_CH0_FIFO_VAL      0x00300700u

#define AXBAR_I2S1_RX           (APE_AXBAR_OFF + 0x40)
#define AXBAR_SRC_ADMAIF1       BIT(0)

#define APE_I2S1_ENABLE         (APE_I2S1_OFF + 0x80)

#define ADMA_GLOBAL_CMD         (APE_ADMA_OFF + 0xC00)
#define ADMA_GLOBAL_SOFT_RST    (APE_ADMA_OFF + 0xC04)
#define ADMA_GLOBAL_CH_EN       (APE_ADMA_OFF + 0xC08)

#define ADMA_CH0_CMD            (APE_ADMA_OFF + 0x00)  /* 1 = run, 0 = stop      */
#define ADMA_CH0_STATUS         (APE_ADMA_OFF + 0x0C)  /* bit0 = busy            */
#define ADMA_CH0_INT_STATUS     (APE_ADMA_OFF + 0x10)
#define ADMA_CH0_INT_CLEAR      (APE_ADMA_OFF + 0x1C)
#define ADMA_CH0_CFG_A          (APE_ADMA_OFF + 0x24)  /* (ch+1)<<28 | 0x4202   */
#define ADMA_CH0_CFG_B          (APE_ADMA_OFF + 0x28)  /* (nbuf-1)<<28 | 0x400001 */
#define ADMA_CH0_CFG_C          (APE_ADMA_OFF + 0x2C)  /* 0x300                  */
#define ADMA_CH0_SRC            (APE_ADMA_OFF + 0x34)  /* DRAM source address    */
#define ADMA_CH0_EN             (APE_ADMA_OFF + 0x3C)
#define ADMA_CH0_LEN            (APE_ADMA_OFF + 0x44)  /* ring half length, bytes */
#define ADMA_CH0_HALF           (APE_ADMA_OFF + 0x54)  /* bit0: half being played (0=A, 1=B) */

#define ADMA_CFG_A_VAL          0x00004202u
#define ADMA_CFG_B_VAL          0x00400001u
#define ADMA_CFG_C_VAL          0x00000300u
#define ADMA_CH0_INDEX          0u                      /* ch index used for CFG_A top nibble */
#define ADMA_HALF_BYTES         (AUDIO_STREAM_HALF_FRAMES * 4u) /* ~185ms */
#define ADMA_START_TIMEOUT_US   1000u
#define ADMA_DONE_TIMEOUT_US    100000u

#define RST_RATE_HZ     23437u
#define PLLA_OUT0_HZ    120000000u
#define PLLA_MISC2      0x5D8
#define PLLA_MISC2_EN_SDM  BIT(26)
#define AUD_MCLK_HZ     24000000u
#define PLLA_BASE_VAL   (BIT(30) | (0u << 20) | (50u << 8) | 2u)
#define PLLA_OUT_VAL    ((14u << 8) | BIT(1) | BIT(0))
#define I2S1_MASTER_CLKEN  BIT(28)
#define I2S1_CLK_SRC    ((0u << 29) | I2S1_MASTER_CLKEN | 0x9Eu)
#define I2S1_BCLK_HZ    (PLLA_OUT0_HZ / 80u)
#define I2S1_BITCNT     0x0000001Fu
#define CODEC_SPK_VOL   0x0404u 
#define CODEC_ADDA_CLK  0x3114u
#define I2S1_CTRL_MASTER   BIT(10)
#define I2S1_CTRL_VAL      0x10000403u

#define PMX_DAP1_FS     0x124u
#define PMX_DAP1_DIN    0x128u
#define PMX_DAP1_DOUT   0x12Cu
#define PMX_DAP1_SCLK   0x130u

#define CODEC_ADDR      0x1Cu

typedef struct {
    const char *name;
    u32 base;
    u32 axbar_rx;
    u32 clk_src;
    u32 pmx_fs, pmx_din, pmx_dout, pmx_sclk;
} i2s_port_t;

static const i2s_port_t kI2sPorts[] = {
    /* Realtel ALC5639 Audio IC*/
    { "I2S1/DAP1", APE_I2S1_OFF, AXBAR_I2S1_RX,  CLK_RST_CONTROLLER_CLK_SOURCE_I2S1, PMX_DAP1_FS, PMX_DAP1_DIN, PMX_DAP1_DOUT, PMX_DAP1_SCLK },
};

#undef I2S_CG
#undef I2S_CTRL
#define I2S_RX_ENABLE(b)     ((b) + 0x00)
#define I2S_RX_STATUS(b)     ((b) + 0x0C)
#define I2S_RX_CIF_CTRL(b)   ((b) + 0x20)
#define I2S_RX_CTRL(b)       ((b) + 0x24)
#define I2S_RX_SLOT_CTRL(b)  ((b) + 0x28)
#define I2S_ENABLE(b)        ((b) + 0x80)
#define I2S_SOFT_RESET(b)    ((b) + 0x84)
#define I2S_CG(b)            ((b) + 0x88)
#define I2S_CTRL(b)          ((b) + 0xA0)
#define I2S_TIMING(b)        ((b) + 0xA4)
#define I2S_SLOT_CTRL(b)     ((b) + 0xA8)

/* Write to audio codec register */
static void _codec_w(u32 reg, u16 val) {
    u8 buf[2] = { 
        (u8)(val >> 8), 
        (u8)(val & 0xFF),
    };
    i2c_send_buf_small(I2C_1, CODEC_ADDR, reg, buf, sizeof(buf));
}

/* read from audio codec register*/
static u16 _codec_r(u32 reg)
{
    u8 rb[2] = { 0, 0 };
    if (i2c_recv_buf_small(rb, 2, I2C_1, CODEC_ADDR, reg) != 0)
        return 0;
    return (u16)((rb[0] << 8) | rb[1]);
}

/* Write a bitand/or to a audio codec register */
static void _codec_rmw(u32 reg, u16 and_mask, u16 or_mask)
{
    _codec_w(reg, (u16)((_codec_r(reg) & and_mask) | or_mask));
}

/* Private Register */
/* Refer to 8.47 and 8.48 */
static void _codec_pr_w(u16 idx, u16 val) {
    _codec_w(0x6A, idx); /* MX-6Ah: Private Register Index, 8.47 */
    _codec_w(0x6C, val); /* MX-6Ch: Private Register Data,  8.48 */
}

/* Wait for a "soft reset", which disables/clears interupt and issues it to APE */
static bool _wait_soft_reset(u32 addr)
{
    for (u32 i = 0; i < 5; i++) {
        if (!(APE(addr) & BIT(0))) {
            return true;
        }
        /* not strictly needed, but good to have */
        msleep(1);
    }

    APE(addr) = 0;
    return !(APE(addr) & BIT(0));
}

static u32 _plla_vco = 0;

/* exact clock divider for common audio clock rates */
/* otherwise there will be a small % error on audio clocks, causing drift/bad pitch */
/* borrowed from L4T kernel */
static u32 _plla_set_family(u32 sample_rate) {
    // 11.025, 22.05, 44.1 and 88.2kHz
    bool standard_audio = !(sample_rate % 11025u);
    u32 vco_hz    = standard_audio ? 705600000u : 768000000u; // 19.2MHz * 36.75, * 40.
    u32 divn      = standard_audio ? 36u : 40u;
    u32 divm      = 2u;
    u32 pll_base  = (divn << 8) | divm;

    if (vco_hz == _plla_vco)
        return vco_hz;

    /* disable PLLA */
    CLOCK(CLK_RST_CONTROLLER_PLLA_BASE) &= ~BIT(30);
    usleep(2);
    /* set PLLA to our optimum base */
    CLOCK(CLK_RST_CONTROLLER_PLLA_BASE) = pll_base;
    if (standard_audio) {
        /* 36 + 1/2 + 2048 / 8192. */
        /* program SDM configuration to get the precise rate */
        u32 sdm_din = 2048u;
        CLOCK(CLK_RST_CONTROLLER_PLLA_MISC1) = (CLOCK(CLK_RST_CONTROLLER_PLLA_MISC1) & ~0xFFFFu) | sdm_din;
        CLOCK(PLLA_MISC2) |= PLLA_MISC2_EN_SDM;
    } else {
        /* don't program SDM if we don't know exactly what we are programming */
        CLOCK(PLLA_MISC2) &= ~PLLA_MISC2_EN_SDM;
    }
    
    usleep(2);

    /* re-enable PLLA after reprogram */
    CLOCK(CLK_RST_CONTROLLER_PLLA_BASE) = pll_base | BIT(30);

    /* wait until the PLL is re-locked*/
    for (u32 i = 0; i < 100; i++) {
        if (CLOCK(CLK_RST_CONTROLLER_PLLA_BASE) & BIT(27)) // Locked.
            break;
        usleep(10);
    }
    usleep(300);

    _plla_vco = vco_hz;
    return vco_hz;
}

static void _audio_clocks_setup(void) {
    _plla_vco = 0;
    /* disable PLLA , set it to the optimal value, and wait till it relocks */
    CLOCK(CLK_RST_CONTROLLER_PLLA_BASE) &= ~BIT(30);
    CLOCK(CLK_RST_CONTROLLER_PLLA_MISC) &= ~PLLA_BASE_IDDQ;
    usleep(5);
    CLOCK(CLK_RST_CONTROLLER_PLLA_BASE) = PLLA_BASE_VAL;
    usleep(2);
    CLOCK(CLK_RST_CONTROLLER_PLLA_OUT) = PLLA_OUT_VAL;
    u32 lock = 0;
    for (u32 i = 0; i < 100; i++) {
        if (CLOCK(CLK_RST_CONTROLLER_PLLA_BASE) & BIT(27)) { 
            lock = 1;
            break;
        }
        usleep(100);
    }

    (void)lock;

    /* EXTPERIPH1 -> AUD_MCLK: PLLP_OUT0 (408MHz), n=32 => 24MHz (1024 * 23437.5Hz). */
    /* configure external peripheral clocks for the Audio IC */
    /* reset the extperiph clock and clear any stray enable clocks */
    CLOCK(CLK_RST_CONTROLLER_RST_DEV_V_SET) = BIT(CLK_V_EXTPERIPH1);
    CLOCK(CLK_RST_CONTROLLER_CLK_ENB_V_CLR) = BIT(CLK_V_EXTPERIPH1);
    usleep(2);
    /* source the extperiph clock off PLLA */
    CLOCK(CLK_RST_CONTROLLER_CLK_SOURCE_EXTPERIPH1) = (2u << 29) | 0x20u;
    usleep(2);
    /* enable hda clocks and clear their reset */
    CLOCK(CLK_RST_CONTROLLER_CLK_ENB_V_SET) = BIT(CLK_V_EXTPERIPH1);
    usleep(2);
    CLOCK(CLK_RST_CONTROLLER_RST_DEV_V_CLR) = BIT(CLK_V_EXTPERIPH1);
    (void)CLOCK(CLK_RST_CONTROLLER_RST_DEV_V_SET);

    /* soft reset adma */
    APE(ADMA_GLOBAL_SOFT_RST) = 1;
    _wait_soft_reset(ADMA_GLOBAL_SOFT_RST);
    APE(ADMA_GLOBAL_CMD) = 1;
    APE(ADMAIF_GLOBAL_SOFT_RST) = 1;
    _wait_soft_reset(ADMAIF_GLOBAL_SOFT_RST);
    APE(ADMAIF_GLOBAL_ENABLE) = 1;

    /* set the adma configuration for tx */
    APE(ADMAIF_CH0_TX_CIF_CTRL) = 0x43113300;
    APE(ADMAIF_CH0_TX_FIFO_CTRL) = 0x02000300;

    /* set up AUD_MCLK pad drive strength */
    PMC(APBDEV_PMC_CLK_OUT_CNTRL) |= PMC_CLK_OUT_CNTRL_CLK1_SRC_SEL(OSC_CAR) | PMC_CLK_OUT_CNTRL_CLK1_FORCE_EN;
    PINMUX_AUX(PINMUX_AUX_AUD_MCLK) = PINMUX_PULL_NONE;
    APB_MISC(APB_MISC_GP_AUD_MCLK_CFGPADCTRL) = (APB_MISC(APB_MISC_GP_AUD_MCLK_CFGPADCTRL) & ~((0x1Fu << 20) | (0x1Fu << 12))) | (0x10u << 20) | (0x10u << 12);
}

static void _i2s_port_setup(const i2s_port_t *p, u32 clk_src_val) {
    /* set up pinmux drive for i2c port*/
    PINMUX_AUX(p->pmx_fs)   = PINMUX_DRIVE_4X | PINMUX_PULL_DOWN;
    PINMUX_AUX(p->pmx_sclk) = PINMUX_DRIVE_4X | PINMUX_PULL_DOWN;
    PINMUX_AUX(p->pmx_dout) = PINMUX_DRIVE_4X | PINMUX_PULL_DOWN;
    PINMUX_AUX(p->pmx_din)  = PINMUX_DRIVE_4X | PINMUX_INPUT_ENABLE |
                              PINMUX_TRISTATE | PINMUX_PULL_DOWN;
    
    /* set ip i2s clock source*/
    CLOCK(p->clk_src) = clk_src_val;
    usleep(2);

    /* set up i2s and soft reset it */
    APE(I2S_CG(p->base)) = 0;
    APE(I2S_CTRL(p->base)) = I2S1_CTRL_MASTER | (I2S1_CTRL_VAL & 0x7u);
    _wait_soft_reset(I2S_SOFT_RESET(p->base));

    APE(p->base + 0x04u) = 1;
    _wait_soft_reset(p->base + 0x04u);

    /* set up i2s control and timing */
    APE(I2S_ENABLE(p->base)) = 1;
    APE(I2S_CTRL(p->base)) = I2S1_CTRL_VAL;
    APE(I2S_TIMING(p->base)) = I2S1_BITCNT;
    APE(I2S_RX_CTRL(p->base)) = 0x00000100;
    APE(I2S_SLOT_CTRL(p->base)) = 0;

    APE(I2S_RX_SLOT_CTRL(p->base)) = 0x00000000;
    APE(I2S_RX_CIF_CTRL(p->base)) = 0x03113300;

    /* set up axbar rx */
    APE(p->axbar_rx + 0x200u) = 0;
    APE(p->axbar_rx + 0x400u) = 0;
    APE(p->axbar_rx) = AXBAR_SRC_ADMAIF1;

    /* enable i2s */
    APE(I2S_RX_ENABLE(p->base)) = 1;
}

typedef struct {
    u8  pr;
    u8  reg;
    u16 val;
} codec_reg_t;

/* write a table of registers to a private or nonprivate part of the Audio IC */
static void _codec_write_table(const codec_reg_t *tbl, u32 count) {
    for (u32 i = 0; i < count; i++) {
        if (tbl[i].pr) {
            _codec_pr_w(tbl[i].reg, tbl[i].val);
        } else {
            _codec_w(tbl[i].reg, tbl[i].val);
        }
    }
}

/* EQ values for proper speaker sound. */

/* Icosa/Iowa */
static const codec_reg_t kEqDefault[] = {
    { 1, 0xA0, 0xED87 }, { 1, 0xA1, 0x0000 }, { 1, 0xAE, 0x1C10 }, { 1, 0xAF, 0x01F4 },
    { 1, 0xB0, 0x1FB4 }, { 1, 0xB1, 0x004B }, { 1, 0xB2, 0x1FB4 }, { 1, 0xB3, 0x0800 },
    { 1, 0xB4, 0x0800 },
    { 0, 0xB1, 0x00C1 }, { 0, 0xB0, 0x6041 }, { 0, 0xB5, 0x1F80 }, { 0, 0xB6, 0x0480 },
    { 0, 0xB4, 0x6B30 },
};

/* Hoag */
static const codec_reg_t kEqHoag[] = {
    { 1, 0xA0, 0x0893 }, { 1, 0xA1, 0x0000 }, { 1, 0xAE, 0x1C10 }, { 1, 0xAF, 0x01F4 },
    { 1, 0xB0, 0x1FB4 }, { 1, 0xB1, 0x004B }, { 1, 0xB2, 0x1FB4 }, { 1, 0xB3, 0x0800 },
    { 1, 0xB4, 0x0800 },
    { 0, 0xB1, 0x00C1 }, { 0, 0xB0, 0x6041 }, { 0, 0xB5, 0x1F80 }, { 0, 0xB6, 0x0480 },
    { 0, 0xB4, 0x6B30 },
};

/* Aula */
static const codec_reg_t kEqAula[] = {
    { 1, 0xA0, 0xE3F0 }, { 1, 0xA1, 0x0000 }, { 1, 0xAE, 0x1E88 }, { 1, 0xAF, 0x03EA },
    { 1, 0xB0, 0x1FE2 }, { 1, 0xB1, 0x001E }, { 1, 0xB2, 0x1FE2 }, { 1, 0xB3, 0x0800 },
    { 1, 0xB4, 0x066E },
    { 0, 0xB1, 0x00E1 }, { 0, 0xB0, 0x6061 }, { 0, 0xB5, 0x1F00 }, { 0, 0xB6, 0x0480 },
    { 0, 0xB4, 0x2B30 },
};

/* equalization setup */
static void _codec_eq_setup(void)
{
    const codec_reg_t *eq = kEqDefault;
    u32 hw_type = fuse_read_hw_type();

    /* grab the appropriate table based on fuse type*/
    if (hw_type == FUSE_NX_HW_TYPE_HOAG) {
        eq = kEqHoag;
    } else if (hw_type == FUSE_NX_HW_TYPE_AULA) {
        eq = kEqAula;
    } else {
        eq = kEqDefault;
        /* TODO: Test on Icosa/iowa more */
        /* taken fom L4T */
        static const u16 kBandPass[] = {
            0xC5E9, 0x1A98, 0x1D2C, 0xC882, 0x1C10, 0x01F4,   /* 0xA2..0xA7 */
            0xE904, 0x1C10, 0x01F4, 0xE904, 0x1C10, 0x01F4,   /* 0xA8..0xAD */
        };
        for (u32 i = 0; i < sizeof(kBandPass) / sizeof(kBandPass[0]); i++) {
            _codec_pr_w(0xA2 + i, kBandPass[i]);
        }
    }

    /* write the obtained EQ settings */
    _codec_write_table(eq, sizeof(kEqDefault) / sizeof(kEqDefault[0]));
}

/* set up playback of codec */
static void _codec_playback_setup(bool use_bclk_pll)
{
    /* reset all registers */
    _codec_w(0x00, 0x0000);
    msleep(2);
    /* undocumented magic... thanks realtek */
    _codec_pr_w(0x77, 0x9F00);
    /* set up power management control */
    _codec_w(0x63, 0xA810);
    msleep(50);
    _codec_w(0x63, 0xA810 | 0x4008);
    msleep(10);

    /* init table of commands to send to codec */
    static const codec_reg_t codecInitTable[] = {
        { 1, 0x1B, 0x0200 }, { 0, 0xFA, 0x3E01 }, { 0, 0x73, 0x8814 },
        { 1, 0x1D, 0x0347 }, { 1, 0x3D, 0x3600 }, { 1, 0x12, 0x0AA8 },
        { 1, 0x14, 0x8AAA }, { 1, 0x20, 0x6110 }, { 1, 0x21, 0xE0E0 }, { 1, 0x23, 0x1804 },
        { 0, 0x70, 0x8000 }, { 0, 0x71, 0x8000 }, { 0, 0xBD, 0x4000 },
        { 0, 0xBE, 0x8000 }, { 0, 0xC0, 0x8400 }, { 0, 0xC2, 0x0004 },
        { 0, 0xBB, 0x0000 }, { 0, 0xFB, 0x0000 }, { 0, 0x8D, 0xA800 },
        { 0, 0x8C, 0x0328 }, { 0, 0x46, 0x0036 }, { 0, 0x47, 0x0036 },
        { 0, 0x01, 0x8484 }, { 0, 0x4A, 0x0004 }, { 0, 0x48, 0xE800 },
        { 0, 0x49, 0x2800 }, { 0, 0x19, 0x0000 }, { 0, 0x4E, 0x0000 },
        { 0, 0x51, 0x0000 }, { 0, 0x4F, 0x01FE }, { 0, 0x52, 0x01FE },
        { 0, 0x02, 0xC8C8 }, { 0, 0x45, 0xC000 }, { 0, 0x2A, 0x1414 },
        { 1, 0x90, 0x2000 }, { 1, 0x91, 0x1000 }, { 0, 0x8F, 0x1100 },
        { 0, 0x90, 0x0646 }, { 1, 0x37, 0xFC00 }, { 0, 0x91, 0x0C00 },
        { 0, 0x0D, 0x5000 }, { 0, 0x0E, 0x0000 }, { 0, 0x3C, 0x007F },
        { 0, 0x3E, 0x007F }, { 0, 0x27, 0x3060 }, { 0, 0x93, 0x3800 },
        { 0, 0x2F, 0x2000 }, { 0, 0x1C, 0x1F80 }, { 0, 0xD3, 0x2A20 },
        { 0, 0x61, 0x8001 }, { 0, 0x62, 0x0000 }, { 0, 0x64, 0x0000 },
        { 0, 0x65, 0x3000 }, { 0, 0x66, 0xC000 },
    };

    _codec_write_table(codecInitTable, sizeof(codecInitTable) / sizeof(codecInitTable[0]));

    _codec_rmw(0xFA, (u16)~0x0800u, 0x0000);
    _codec_w(0x73, CODEC_ADDA_CLK);

    if (use_bclk_pll) {
        _codec_rmw(0x64, 0xFFFF, 0x0200);
        _codec_w(0x81, 0x0B04);
        _codec_w(0x82, 0x0800);
        _codec_w(0x80, 0x1000);
        msleep(10);
        _codec_w(0x80, 0x5000);
        msleep(2);
    } else {
        _codec_w(0x80, 0x0000);
    }

    _codec_rmw(0x61, 0xFFFF, 0x1800);
    msleep(10);
    _codec_w(0x01, 0xC8C8);

    _codec_w(0x90, 0x0646);
    _codec_pr_w(0x37, 0xFC00);
    _codec_rmw(0x8E, 0xFFFF, 0x0004);
    _codec_rmw(0x8E, 0xFFFF, 0x0020);
    _codec_rmw(0x8E, (u16)~0x0020, 0x0300);
    _codec_rmw(0x02, 0xFFFF, 0x8080);
    msleep(30);
    _codec_rmw(0x8E, 0x7CFF, 0x0000);
    _codec_w(0x91, 0x0C00);
    _codec_rmw(0x65, 0x3FFF, 0x0000);
    _codec_rmw(0x66, 0xF3FF, 0x0000);
    _codec_rmw(0x63, 0xFF1F, 0x0000);
    _codec_rmw(0x8E, 0xFF66, 0x0080);
    _codec_w(0x8F, 0x1100);
    _codec_rmw(0x61, 0xFFFF, 0x0001);
    _codec_rmw(0x65, 0xFFFF, 0x3000);
    _codec_rmw(0x66, 0xFFFF, 0xC000);
    /* Keep outputs muted during setup to avoid pop/crackle. */
    _codec_w(0x01, 0xC8C8);
    _codec_w(0x02, 0xC8C8);
    _codec_w(0x19, 0xAFAF);

    _codec_eq_setup();

    _codec_rmw(0x63, 0xFFFF, 0x00E0);
    _codec_rmw(0x65, 0xFFFF, 0xC000);
    _codec_rmw(0x66, 0xFFFF, 0x0C00);

    _codec_rmw(0x45, (u16)~0x4000u, 0x0000);
    _codec_rmw(0x4D, (u16)~0x0001u, 0x0000);
    _codec_rmw(0x50, (u16)~0x0001u, 0x0000);

    _codec_pr_w(0x0024, 0x0200);
    _codec_w(0x8F, 0x3100);
    _codec_w(0x8E, 0x0009);
    _codec_w(0x63, 0xA8D0);
    _codec_w(0x63, 0xA8F0);
    // msleep(10);
    _codec_w(0x63, 0xE8F8);
    _codec_w(0x8F, 0x1140);
    _codec_w(0x91, 0x0E00);
    _codec_w(0x90, 0x0737);
    _codec_pr_w(0x0037, 0x1C00);
    _codec_w(0x8E, 0x001D);
    _codec_pr_w(0x0024, 0x0400);
    _codec_rmw(0x8E, (u16)~0x0004u, 0x0000);
}

static bool _ape_wait_bit0(u32 addr, bool want_set, u32 timeout_us) {
    u32 deadline = get_tmr_us() + timeout_us;
    while (!!(APE(addr) & BIT(0)) != want_set) {
        if ((s32)(deadline - get_tmr_us()) <= 0)
            return false;
    }
    return true;
}

#define ADMA_HALF_SAMPLES   (ADMA_HALF_BYTES / 2u) /* s16 per half */

static s16 _adma_ring[2u * ADMA_HALF_SAMPLES] __attribute__((aligned(128)));

static const audio_ext_t *_ext = NULL;
static u32 _rate = 48000;
static u32 _rate_ppm = 1000000;
static const void *_bgm_src = NULL;
static u32 _bgm_len = 0;
static bool _stream_running = false;
static bool _bgm_running = false;
static u32  _stream_next = 0;

static void _admaif_tx_stop(void);

#define EXT_RATE 48000u

static u32 _rs_phase = 0;
static u32 _rs_fill = 0;
static s16 _rs_prev[2];
static s16 *_rs_buf = NULL;

static bool _ext_resample(void)
{
    return _ext && _rate != 32000u && _rate != 44100u && _rate != EXT_RATE;
}

static bool _adma_ch0_stop(void)
{
    APE(ADMA_CH0_CMD) = 0;
    if (APE(ADMA_CH0_INT_STATUS) & BIT(0))
        APE(ADMA_CH0_INT_CLEAR) = 1;
    return _ape_wait_bit0(ADMA_CH0_STATUS, false, ADMA_DONE_TIMEOUT_US);
}

static bool _adma_ch0_arm(u32 src, u32 len, u32 nbuf)
{
    APE(I2S_RX_ENABLE(kI2sPorts[0].base)) = 1;
    if (!_ape_wait_bit0(I2S_RX_STATUS(kI2sPorts[0].base), true, ADMA_START_TIMEOUT_US))
        return false;

    if (!_ape_wait_bit0(ADMA_CH0_STATUS, false, ADMA_START_TIMEOUT_US)) {
        APE(ADMA_GLOBAL_SOFT_RST) = 1;
        _wait_soft_reset(ADMA_GLOBAL_SOFT_RST);
        APE(ADMA_GLOBAL_CMD) = 1;
        if (!_ape_wait_bit0(ADMA_CH0_STATUS, false, ADMA_DONE_TIMEOUT_US))
            return false;
    }

    APE(ADMA_CH0_LEN)      = len;
    APE(ADMA_CH0_CFG_A)    = ADMA_CFG_A_VAL | ((ADMA_CH0_INDEX + 1u) << 28);
    APE(ADMA_CH0_SRC)      = src;
    APE(ADMA_CH0_EN)       = 0;
    APE(ADMA_CH0_CFG_B)    = ADMA_CFG_B_VAL | ((nbuf - 1u) << 28);
    APE(ADMA_CH0_CFG_C)    = ADMA_CFG_C_VAL;
    APE(ADMA_GLOBAL_CH_EN) = 0;
    APE(ADMA_CH0_CMD)      = 1;                         /* GO */
    APE(ADMA_GLOBAL_CH_EN) = 7;
    return true;
}

static void _audio_wait_vblank(u32 timeout_us) {
    u32 deadline = get_tmr_us() + timeout_us;
    DISPLAY_A(DC_CMD_INT_STATUS) = DC_CMD_INT_V_BLANK_INT;
    while (!(DISPLAY_A(DC_CMD_INT_STATUS) & DC_CMD_INT_V_BLANK_INT)) {
        if ((s32)(deadline - get_tmr_us()) <= 0)
            return;
    }
}

/* Set up ADMAIF ch0 and loop ADMA over `nbuf` buffers of `len` bytes at `src`. */
static bool _stream_begin(const void *src, u32 len, u32 nbuf)
{
    if (_ext) {
        bpmp_mmu_maintenance(BPMP_MMU_MAINT_CLEAN_WAY, false);
        return _ext->start(src, len * nbuf, _ext_resample() ? EXT_RATE : _rate);
    }

    APE(ADMAIF_CH0_TX_ENABLE) = 0;
    APE(ADMAIF_CH0_SOFT_RST) = 1;

    {
        u32 deadline = get_tmr_us() + 1000u;
        while (APE(ADMAIF_CH0_SOFT_RST) != 0) {
            if ((s32)(deadline - get_tmr_us()) <= 0)
                break;
        }
    }

    APE(ADMAIF_CH0_TX_CIF_CTRL)  = ADMAIF_CH0_CIF_VAL;
    APE(ADMAIF_CH0_TX_FIFO_CTRL) = ADMAIF_CH0_FIFO_VAL & ~ADMAIF_TX_FIFO_CTRL_PIO;
    APE(AXBAR_I2S1_RX) = AXBAR_SRC_ADMAIF1;
    APE(ADMAIF_CH0_TX_ENABLE) = 1;

    bpmp_mmu_maintenance(BPMP_MMU_MAINT_CLEAN_WAY, false);   /* flush before DMA reads it */

    _audio_wait_vblank(20000u);

    if (!_adma_ch0_arm((u32)src, len, nbuf)) {
        _admaif_tx_stop();
        return false;
    }
    return true;
}

bool audio_stream_start(void) {
    if (_stream_running)
        return true;

    audio_bgm_stop();

    memset(_adma_ring, 0, sizeof(_adma_ring));
    _rs_phase = 0;
    _rs_fill = 0;
    _rs_prev[0] = _rs_prev[1] = 0;
    if (!_stream_begin(_adma_ring, ADMA_HALF_BYTES, 2u))
        return false;

    _stream_next = 0;
    _stream_running = true;
    return true;
}

bool audio_stream_ready(void) {
    if (!_stream_running)
        return false;

    u32 half = _ext ? (_ext->position() >= ADMA_HALF_BYTES) : (APE(ADMA_CH0_HALF) & 1u);
    return half != _stream_next;
}

u32 audio_stream_put(const s16 *samples, u32 frames) {
    if (!samples || frames == 0 || !audio_stream_ready()) {
        return 0;
    }

    u32 n;
    s16 *half = &_adma_ring[_stream_next * ADMA_HALF_SAMPLES];
    if (_ext_resample()) {
        u32 step = (u32)(((u64)_rate << 16) / EXT_RATE);
        u32 out = _rs_fill;
        n = 0;
        while (n < frames && out < AUDIO_STREAM_HALF_FRAMES) {
            const s16 *cur = &samples[n * 2u];
            while (out < AUDIO_STREAM_HALF_FRAMES && _rs_phase < 0x10000u) {
                for (u32 c = 0; c < 2; c++)
                    half[out * 2u + c] = (s16)(_rs_prev[c] + (((s32)cur[c] - _rs_prev[c]) * (s32)(_rs_phase >> 6) >> 10));
                out++;
                _rs_phase += step;
            }
            if (_rs_phase < 0x10000u)
                break;
            _rs_phase -= 0x10000u;
            _rs_prev[0] = cur[0];
            _rs_prev[1] = cur[1];
            n++;
        }
        if (out < AUDIO_STREAM_HALF_FRAMES) {
            _rs_fill = out;
            bpmp_mmu_maintenance(BPMP_MMU_MAINT_CLEAN_WAY, false);
            return n;
        }
        _rs_fill = 0;
    } else {
        n = MIN(frames, AUDIO_STREAM_HALF_FRAMES);
        memcpy(half, samples, n * 4u);
        memset(half + n * 2u, 0, (AUDIO_STREAM_HALF_FRAMES - n) * 4u);
    }
    bpmp_mmu_maintenance(BPMP_MMU_MAINT_CLEAN_WAY, false);

    _stream_next ^= 1u;
    return n;
}

void audio_stream_stop(void) {
    if (_stream_running) {
        _stream_running = false;
        _adma_ch0_stop();
        APE(ADMA_GLOBAL_CH_EN) = 0;
    }
    audio_mute_all();
}

static void _admaif_tx_stop(void) {
    _bgm_running = false;
    if (_ext)
        _ext->stop();
    if (!(APE(ADMAIF_CH0_TX_ENABLE) & 1)) {
        return;
    }

    _adma_ch0_stop();
    msleep(10);
    APE(ADMAIF_CH0_TX_ENABLE) = 0;
    APE(ADMAIF_CH0_TX_FIFO_CTRL) &= ~ADMAIF_TX_FIFO_CTRL_PIO;
}

void audio_mute_all(void) {
    _codec_rmw(0x02, 0xFFFF, 0x8080);
    _codec_rmw(0x01, 0xFFFF, 0x8080);
    _admaif_tx_stop();
}

static void _codec_hp_on(void)
{
    _codec_rmw(0x01, 0xFFFF, 0x8080);  /* mute SPOLP/SPORP                    */
    _codec_rmw(0x61, 0xFFFE, 0x0000);  /* PWR_DIG1: drop bit0                 */
    _codec_rmw(0x65, 0xCFFF, 0x0000);  /* PWR_MIXER: drop SPKMIX L/R          */
    _codec_rmw(0x66, 0x3FFF, 0x0000);  /* PWR_VOL: drop SPKVOL L/R            */
    _codec_w(0x8F, 0x3100);            /* DEPOP_M2                            */
    _codec_w(0x8E, 0x0009);            /* DEPOP_M1                            */
    _codec_rmw(0x63, 0xFFFF, 0x00E0);  /* PWR_ANLG1: HP_L|HP_R|HA             */
    _codec_rmw(0x8E, 0xFFFF, 0x0014);  /* DEPOP_M1 += bit4|bit2               */
    _codec_rmw(0x65, 0xFFFF, 0xC000);  /* PWR_MIXER: OUT MIXL/R power         */
    _codec_rmw(0x66, 0xFFFF, 0x0C00);  /* PWR_VOL: HPOVOL L/R power           */
    _codec_w(0x91, 0x0E00);            /* CHARGE_PUMP high-voltage            */
    _codec_w(0xB1, 0x0000);            /* EQ_CTRL2                            */
    _codec_w(0xB0, 0x6000);            /* EQ_CTRL1                            */
    _codec_w(0xB4, 0x2206);            /* DRC_AGC_1                           */
    _codec_w(0x90, 0x0737);            /* DEPOP_M3                            */
    _codec_pr_w(0x37, 0xFC00);         /* private 0x37                        */
    _codec_rmw(0x8E, 0xFFFF, 0x8000);  /* DEPOP_M1 += bit15                   */
    _codec_rmw(0x8E, 0xFFFF, 0x0040);  /* DEPOP_M1 += bit6                    */
    _codec_rmw(0x8E, 0xFCBF, 0x0000);  /* DEPOP_M1 keep-mask 0xFCBF           */
    _codec_rmw(0x8E, 0xFFFF, 0x0300);  /* DEPOP_M1 += bits9:8                 */
    _codec_rmw(0x02, 0x7F7F, 0x0000);  /* HP_VOL: unmute L/R                  */
    msleep(100);
    _codec_rmw(0x8E, 0xFCFB, 0x0000);  /* DEPOP_M1 keep-mask 0xFCFB           */
    _codec_w(0x02, 0x0000);            /* HP_VOL 0 dB, unmuted                */
    _codec_w(0x19, 0xAFAF);            /* DAC1_DIG_VOL 0 dB                   */
}
static bool _audio_initialized = false;

void audio_init(void)
{
    if (_audio_initialized)
        return;

    /* Enable codec LDO1 via PZ4. */
    PINMUX_AUX(PINMUX_AUX_GPIO_PZ4) = PINMUX_INPUT_ENABLE | PINMUX_PULL_DOWN;
    gpio_config(GPIO_PORT_Z, GPIO_PIN_4, GPIO_MODE_GPIO);
    gpio_direction_output(GPIO_PORT_Z, GPIO_PIN_4, GPIO_HIGH);
    msleep(400);

    /* Pad rail + DAS routing. */
    PMC(APBDEV_PMC_PWR_DET)     |= BIT(18);
    PMC(APBDEV_PMC_PWR_DET_VAL) &= ~BIT(18);
    usleep(130);
    PMC(APBDEV_PMC_NO_IOPOWER)  &= ~PMC_NO_IOPOWER_AUDIO_HV;
    APB_MISC(0xC00u) = BIT(31);
    APB_MISC(0xC40u) = 0;

    /* Ungate AUD power partition. */
    pmc_domain_pwrgate_set(POWER_RAIL_AUD, 1);

    /* Enable APE/AHUB/I2S clocks. */
    CLOCK(CLK_RST_CONTROLLER_CLK_ENB_Y_SET) = BIT(CLK_Y_APE);
    CLOCK(CLK_RST_CONTROLLER_CLK_ENB_V_SET) = BIT(CLK_V_AHUB) | BIT(CLK_V_APB2APE) |
                                               BIT(CLK_V_I2S4) | BIT(CLK_V_I2S5);
    CLOCK(CLK_RST_CONTROLLER_CLK_ENB_L_SET) = BIT(CLK_L_I2S1) | BIT(CLK_L_I2S2) |
                                               BIT(CLK_L_I2S3) | BIT(CLK_L_SPDIF);
    usleep(2);
    CLOCK(CLK_RST_CONTROLLER_RST_DEV_Y_CLR) = BIT(CLK_Y_APE);
    usleep(10);

    _audio_clocks_setup();

    _i2s_port_setup(&kI2sPorts[0], I2S1_CLK_SRC);
    _codec_playback_setup(false);
    audio_mute_all();

    _audio_initialized = true;
}

static void _codec_fade_out(void) {
    u32 volume = _codec_r(0x19) & 0xFF;

    while (volume) {
        volume = volume > 16u ? volume - 16u : 0u;
        _codec_w(0x19, (u16)((volume << 8) | volume));
        msleep(2);
    }
}

static void _codec_power_down(void) {
    _codec_rmw(0x90, (u16)~0x0777u, 0x0646);    /* DEPOP_M3 */
    _codec_pr_w(0x37, 0xFC00);
    _codec_rmw(0x8E, 0xFFFF, 0x0004);           /* DEPOP_M1 */
    _codec_rmw(0x8E, 0xFFFF, 0x0020);
    _codec_rmw(0x8E, 0xFFFF, 0x0320);
    msleep(35);
    _codec_rmw(0x8E, (u16)~0x8300u, 0x0000);
    _codec_w(0x91, 0x0C00);

    _codec_rmw(0x61, (u16)~0x0001u, 0x0000);
    _codec_rmw(0x65, (u16)~0x3000u, 0x0000);
    _codec_rmw(0x66, (u16)~0xC000u, 0x0000);
    msleep(10);

    _codec_rmw(0x8E, (u16)~0x0019u, 0x0040);    /* headphone amp off */
    _codec_w(0x8F, 0x1100);
    _codec_w(0x61, 0x0000);                     /* PWR_DIG1: DACs, I2S */
    _codec_w(0x62, 0x0000);                     /* PWR_DIG2 */
    _codec_w(0x65, 0x0000);                     /* PWR_MIXER */
    _codec_w(0x66, 0x0000);                     /* PWR_VOL  */
    msleep(10);
    _codec_w(0x63, 0x0000);                     /* PWR_ANLG1: bias */
    _codec_w(0x64, 0x0000);                     /* PWR_ANLG2: PLL  */
}

void audio_deinit(void)
{
    if (!_audio_initialized)
        return;

    _codec_fade_out();
    audio_stream_stop();
    msleep(10);

    _codec_power_down();
    _codec_w(0x00, 0x0000); /* Software reset. */

    /* Codec LDO1 off. */
    gpio_write(GPIO_PORT_Z, GPIO_PIN_4, GPIO_LOW);

    APE(I2S_RX_ENABLE(kI2sPorts[0].base)) = 0;
    APE(I2S_ENABLE(kI2sPorts[0].base)) = 0;
    APE(ADMAIF_GLOBAL_ENABLE) = 0;

    clock_disable_extperiph1();

    _audio_initialized = false;
}

void audio_unmute_all(void)
{
    if (_ext) // Keep the speakers quiet.
        return;

    _codec_w(0x01, CODEC_SPK_VOL);
    _codec_w(0x02, 0x0000);
}

void audio_codec_w(u8 reg, u16 val)
{
    _codec_w(reg, val);
}

void audio_switch_output(audio_output_t out)
{
    if (out == AUDIO_OUTPUT_HEADPHONES) {
        /* enable and unmute headphones*/
        _codec_w(0x01, 0xC8C8); /* mute speakers */
        _codec_hp_on();
        _codec_w(0x02, 0x0000); /* unmute headphones */
    } else {
        _codec_w(0x02, 0xC8C8);           /* mute headphones */
        _codec_rmw(0x61, 0xFFFF, 0x0001); /* class-D amp power */
        _codec_rmw(0x65, 0xFFFF, 0x3000); /* SPKMIX power */
        _codec_rmw(0x66, 0xFFFF, 0xC000); /* SPKVOL power */
        _codec_eq_setup();                /* turn eq off with headphones */
        _codec_w(0x01, CODEC_SPK_VOL);    /* unmute speakers */
    }
}

static void _codec_set_pll_from_bclk(u32 bclk_hz, u32 sysclk_hz)
{
    if (!bclk_hz || !sysclk_hz)
        return;

    u32 k = (100000000u / sysclk_hz);
    if (k < 2)
        k = 2;
    k -= 2;
    if (k > 0x1Fu)
        k = 0x1Fu;

    bool found = false;
    u32 n = 0;
    u32 m = 0;
    bool bypass = false;

    for (u32 n_t = 0; n_t <= 0x1FFu && !found; n_t++) {
        u32 in_t = bclk_hz / (k + 2u);
        u32 pll_out = sysclk_hz / (n_t + 2u);
        if (!in_t || !pll_out)
            continue;
        if (in_t == pll_out) {
            bypass = true;
            n = n_t;
            found = true;
            break;
        }
        for (u32 m_t = 0; m_t <= 0xFu; m_t++) {
            u32 out_t = in_t / (m_t + 2u);
            if (out_t == pll_out) {
                bypass = false;
                n = n_t;
                m = m_t;
                found = true;
                break;
            }
        }
    }

    if (!found)
        return;

    /* Power on PLL (PWR_ANLG2 bit 9). */
    _codec_rmw(0x64, 0xFFFF, (u16)(1u << 9));

    /* Select PLL1 source = BCLK1 */
    _codec_rmw(0x80, (u16)~((3u << 14) | (3u << 12)), (u16)((1u << 14) | (1u << 12)));
    /* PLL_CTRL1: N[15:7], K[4:0]. */
    _codec_w(0x81, (u16)((n << 7) | (k & 0x1Fu)));
    /* PLL_CTRL2: M[15:12], M_BP[11]. */
    _codec_w(0x82, (u16)((bypass ? 0u : m) << 12) | (u16)(bypass ? (1u << 11) : 0u));
    /* Enable PLL. */
    _codec_rmw(0x80, 0xFFFF, 0x1000);
    msleep(10);
    _codec_rmw(0x80, 0xFFFF, 0x5000);
}

void audio_set_sample_rate(u32 rate)
{
    if (rate == 0)
        rate = RST_RATE_HZ;

    _rate = rate;

    /* MCLK = 1024 * rate from PLLP_OUT0 (408MHz). out = 408MHz*2/(n+2) */
    u32 mclk = rate * 1024u;
    u32 mdiv = 408000000u / mclk;
    if (mdiv < 2)
        mdiv = 2;
    u32 mn = (mdiv - 1) * 2;
    if (mn > 0xFFu)
        mn = 0xFFu;

    /* Configure EXTPERIPH1 (MCLK). */
    CLOCK(CLK_RST_CONTROLLER_RST_DEV_V_SET) = BIT(CLK_V_EXTPERIPH1);
    CLOCK(CLK_RST_CONTROLLER_CLK_ENB_V_CLR) = BIT(CLK_V_EXTPERIPH1);
    usleep(2);
    CLOCK(CLK_RST_CONTROLLER_CLK_SOURCE_EXTPERIPH1) = (2u << 29) | mn;
    usleep(2);
    CLOCK(CLK_RST_CONTROLLER_CLK_ENB_V_SET) = BIT(CLK_V_EXTPERIPH1);
    usleep(2);
    CLOCK(CLK_RST_CONTROLLER_RST_DEV_V_CLR) = BIT(CLK_V_EXTPERIPH1);
    (void)CLOCK(CLK_RST_CONTROLLER_RST_DEV_V_SET);

    u32 bclk = rate * 64u;
    u64 best_err = ~0ull;
    u32 out_div = 16, i2s_div = 80;
    CLOCK(CLK_RST_CONTROLLER_PLLA_OUT) = PLLA_OUT0_CLKEN;
    u64 target = (u64)_plla_set_family(rate) * 4u;

    for (u32 o = 14; o <= 40; o++) {
        u32 i = (u32)((target / ((u64)o * bclk) + 1u) & ~1ull);
        i = MIN(MAX(i, 4u), 256u);
        u64 got = (u64)o * i * bclk;
        u64 err = got > target ? got - target : target - got;
        /* Compared as a fraction of the product. */
        if (best_err == ~0ull || err * out_div * i2s_div < best_err * o * i) {
            best_err = err;
            out_div = o;
            i2s_div = i;
        }
    }
    u32 bn = i2s_div - 2u;

    CLOCK(CLK_RST_CONTROLLER_PLLA_OUT) = ((out_div - 2u) << 8) | PLLA_OUT0_CLKEN;
    usleep(2);
    CLOCK(CLK_RST_CONTROLLER_PLLA_OUT) = ((out_div - 2u) << 8) | PLLA_OUT0_CLKEN | PLLA_OUT0_RSTN_CLR;
    usleep(2);

    /* Reinit I2S1 at the requested BCLK */
    _i2s_port_setup(&kI2sPorts[0], (0u << 29) | I2S1_MASTER_CLKEN | bn);

    /* Lock codec sysclk to actual BCLK  */
    u32 bclk_actual = (u32)(target / (out_div * i2s_div));
    u32 sysclk = bclk_actual * 4u;
    _rate_ppm = (u32)(target * 1000000u / ((u64)out_div * i2s_div * bclk));
    _codec_set_pll_from_bclk(bclk_actual, sysclk);

    /* sysclk = 256*fs, 64fs BCLK, 16-bit I2S1. */
    _codec_rmw(0x73, (u16)~((1u << 15) | (7u << 12)), (u16)(0u << 12));
    _codec_rmw(0x70, (u16)~0x000Cu, 0x0000); /* I2S1 data length = 16-bit */
}

static bool _bgm_begin(void)
{
    const void *src = _bgm_src;
    u32 len = _bgm_len;

    if (_rs_buf) {
        free(_rs_buf);
        _rs_buf = NULL;
    }

    if (_ext_resample()) {
        u32 frames = _bgm_len / 4u;
        u32 ofr = (u32)((u64)frames * EXT_RATE / _rate) & ~31u;
        u8 *raw = ofr ? (u8 *)malloc(ofr * 4u + 128u) : NULL;
        if (raw) {
            _rs_buf = (s16 *)raw;
            s16 *dst = (s16 *)ALIGN((u32)raw, 128);
            const s16 *in = (const s16 *)_bgm_src;
            u32 step = (u32)(((u64)_rate << 16) / EXT_RATE);
            u64 pos = 0;
            for (u32 i = 0; i < ofr; i++, pos += step) {
                u32 a = (u32)(pos >> 16), f = (u32)pos & 0xFFFFu;
                u32 b = (a + 1 < frames) ? a + 1 : a;
                if (a >= frames)
                    a = b = frames - 1;
                for (u32 c = 0; c < 2; c++)
                    dst[i * 2u + c] = (s16)(in[a * 2u + c] + (((s32)in[b * 2u + c] - in[a * 2u + c]) * (s32)(f >> 6) >> 10));
            }
            src = dst;
            len = ofr * 4u;
        }
    }

    return _stream_begin(src, len, 1u);
}

u32 audio_get_rate_ppm(void)
{
    return _ext ? 1000000u : _rate_ppm;
}

bool audio_bgm_start(const s16 *pcm, u32 bytes, u32 sample_rate) {
    if (!_audio_initialized || !pcm || bytes < 4u)
        return false;

    audio_stream_stop();
    audio_set_sample_rate(sample_rate);
    audio_unmute_all();

    _bgm_src = pcm;
    _bgm_len = bytes & ~3u;
    _bgm_running = _bgm_begin();
    return _bgm_running;
}

void audio_bgm_stop(void) {
    if (_bgm_running)
        audio_mute_all();
}

void audio_set_external(const audio_ext_t *ext) {
    bool bgm = _bgm_running, stream = _stream_running;

    if (!_audio_initialized || _ext == ext) {
        _ext = ext;
        return;
    }

    audio_mute_all(); /* Stops the current output. */
    _ext = ext;

    if (stream) {
        _stream_next = 0;
        memset(_adma_ring, 0, sizeof(_adma_ring));
        _stream_begin(_adma_ring, ADMA_HALF_BYTES, 2u);
    } else if (bgm) {
        _bgm_running = _bgm_begin();
    }

    if (bgm || stream)
        audio_unmute_all();
}

void audio_set_digital_volume(u32 pct) {
    u32 v = pct ? 0xAFu - (100u - MIN(pct, 100u)) : 0u;

    if (_audio_initialized)
        _codec_w(0x19, (u16)((v << 8) | v));
}
