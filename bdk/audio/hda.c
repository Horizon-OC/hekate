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

#include <memory_map.h>
#include <soc/clock.h>
#include <soc/timer.h>
#include <soc/t210.h>

#include "hda.h"

#define HDA_CTRL_BASE 0x70030000u

/* Tegra wrapper. */
#define HDA_IPFS_FPCI_BAR0 0x080
#define HDA_IPFS_CONFIG    0x180
#define HDA_IPFS_INTR_MASK 0x188
#define HDA_CFG_CMD        0x1004
#define HDA_CFG_BAR0       0x1010

/* Azalia registers (+0x8000) */
#define AZ_GCAP      0x00
#define AZ_GCTL      0x08
#define AZ_STATESTS  0x0E
#define AZ_CORBLBASE 0x40
#define AZ_CORBUBASE 0x44
#define AZ_CORBWP    0x48
#define AZ_CORBRP    0x4A
#define AZ_CORBCTL   0x4C
#define AZ_CORBSIZE  0x4E
#define AZ_RIRBLBASE 0x50
#define AZ_RIRBUBASE 0x54
#define AZ_RIRBWP    0x58
#define AZ_RINTCNT   0x5A
#define AZ_RIRBCTL   0x5C
#define AZ_RIRBSTS   0x5D
#define AZ_RIRBSIZE  0x5E

#define SD_CTL    0x00
#define SD_CTL_B2 0x02
#define SD_STS    0x03
#define SD_LPIB   0x04
#define SD_CBL    0x08
#define SD_LVI    0x0C
#define SD_FMT    0x12
#define SD_BDPL   0x18
#define SD_BDPU   0x1C

#define CAR_CLK_SOURCE_HDA2CODEC 0x3E4
#define CAR_CLK_SOURCE_HDA       0x428
#define CAR_CLK_SOURCE_MAUD      0x6D4

/* Uncached DRAM. */
#define CORB ((vu32 *)(HDA_RING_ADDR + 0x000))
#define RIRB ((vu32 *)(HDA_RING_ADDR + 0x400))
#define BDL  ((vu32 *)(HDA_RING_ADDR + 0xC00))

#define STREAM_TAG   1u
#define MAX_WIDGETS  8

static bool _ready;
static u32  _codec, _afg, _sd;
static u32  _corb_wp, _rirb_rp;
static u8   _dac[MAX_WIDGETS], _pin[MAX_WIDGETS];
static u32  _dacs, _pins;

static u32 _r32(u32 off) { return *(vu32 *)(HDA_CTRL_BASE + (off & ~3u)); }
static void _w32(u32 off, u32 val) { *(vu32 *)(HDA_CTRL_BASE + (off & ~3u)) = val; }

static u32 _az_r32(u32 reg) { return _r32(0x8000 + reg); }
static void _az_w32(u32 reg, u32 val) { _w32(0x8000 + reg, val); }
static u32 _az_r16(u32 reg) { return (_az_r32(reg) >> ((reg & 3) * 8)) & 0xFFFF; }
static u32 _az_r8(u32 reg) { return (_az_r32(reg) >> ((reg & 3) * 8)) & 0xFF; }

static void _az_rmw(u32 reg, u32 mask, u32 val)
{
	u32 shift = (reg & 3) * 8;
	_az_w32(reg, (_az_r32(reg) & ~(mask << shift)) | (val << shift));
}

static void _az_w16(u32 reg, u32 val) { _az_rmw(reg, 0xFFFF, val); }
static void _az_w8(u32 reg, u32 val) { _az_rmw(reg, 0xFF, val); }

static bool _az_wait8(u32 reg, u32 mask, u32 want)
{
	u32 start = get_tmr_us();
	while ((_az_r8(reg) & mask) != want)
		if (get_tmr_us() - start > 10000)
			return false;

	return true;
}

static void _clocks_enable(void)
{
	CLOCK(CLK_RST_CONTROLLER_RST_DEV_V_SET) = BIT(CLK_V_HDA) | BIT(CLK_V_HDA2CODEC_2X);
	CLOCK(CLK_RST_CONTROLLER_RST_DEV_W_SET) = BIT(CLK_W_HDA2HDMICODEC);

	// PLLP: 51, 48 and 102 MHz.
	CLOCK(CAR_CLK_SOURCE_HDA)       = 14;
	CLOCK(CAR_CLK_SOURCE_HDA2CODEC) = 15;
	CLOCK(CAR_CLK_SOURCE_MAUD)      = 6;

	CLOCK(CLK_RST_CONTROLLER_CLK_ENB_V_SET) = BIT(CLK_V_HDA) | BIT(CLK_V_HDA2CODEC_2X);
	CLOCK(CLK_RST_CONTROLLER_CLK_ENB_W_SET) = BIT(CLK_W_HDA2HDMICODEC);
	CLOCK(CLK_RST_CONTROLLER_CLK_ENB_Y_SET) = BIT(CLK_Y_MAUD);
	usleep(10);

	CLOCK(CLK_RST_CONTROLLER_RST_DEV_V_CLR) = BIT(CLK_V_HDA) | BIT(CLK_V_HDA2CODEC_2X);
	CLOCK(CLK_RST_CONTROLLER_RST_DEV_W_CLR) = BIT(CLK_W_HDA2HDMICODEC);
	(void)CLOCK(CLK_RST_CONTROLLER_RST_DEV_W_SET);
	usleep(10);
}

static void _clocks_disable(void)
{
	CLOCK(CLK_RST_CONTROLLER_RST_DEV_V_SET) = BIT(CLK_V_HDA) | BIT(CLK_V_HDA2CODEC_2X);
	CLOCK(CLK_RST_CONTROLLER_RST_DEV_W_SET) = BIT(CLK_W_HDA2HDMICODEC);
	CLOCK(CLK_RST_CONTROLLER_CLK_ENB_V_CLR) = BIT(CLK_V_HDA) | BIT(CLK_V_HDA2CODEC_2X);
	CLOCK(CLK_RST_CONTROLLER_CLK_ENB_W_CLR) = BIT(CLK_W_HDA2HDMICODEC);
	CLOCK(CLK_RST_CONTROLLER_CLK_ENB_Y_CLR) = BIT(CLK_Y_MAUD);
}

static bool _verb(u32 nid, u32 verb, u32 *resp)
{
	_corb_wp = (_corb_wp + 1) & 0xFF;
	CORB[_corb_wp] = (_codec << 28) | (nid << 20) | verb;
	__asm__ volatile("dsb sy" ::: "memory");
	_az_w16(AZ_CORBWP, _corb_wp);

	u32 start = get_tmr_us();
	while (get_tmr_us() - start < 10000)
	{
		if ((_az_r16(AZ_RIRBWP) & 0xFF) == _rirb_rp)
			continue;

		_rirb_rp = (_rirb_rp + 1) & 0xFF;
		u32 val = RIRB[_rirb_rp * 2];
		u32 ex  = RIRB[_rirb_rp * 2 + 1];
		_az_w8(AZ_RIRBSTS, 5);

		if (ex & BIT(4)) // Unsolicited.
			continue;

		if (resp)
			*resp = val;

		return true;
	}

	return false;
}

static void _cmd(u32 nid, u32 verb, u32 payload)
{
	_verb(nid, (verb << 8) | payload, NULL);
}

static u32 _param(u32 nid, u32 param)
{
	u32 val = 0;
	_verb(nid, 0xF0000 | param, &val);

	return val;
}

static void _codec_scan(void)
{
	u32 sub = _param(0, 4);
	u32 nid = (sub >> 16) & 0xFF;

	_afg = 0;
	_dacs = _pins = 0;
	for (u32 end = nid + (sub & 0xFF); nid < end; nid++)
		if ((_param(nid, 5) & 0xFF) == 1)
			_afg = nid;

	if (!_afg)
		return;

	_cmd(_afg, 0x705, 0); // D0.

	sub = _param(_afg, 4);
	nid = (sub >> 16) & 0xFF;
	for (u32 end = nid + (sub & 0xFF); nid < end; nid++)
	{
		u32 type = (_param(nid, 9) >> 20) & 0xF;
		if (type == 0 && _dacs < MAX_WIDGETS)
			_dac[_dacs++] = nid;
		else if (type == 4 && _pins < MAX_WIDGETS)
			_pin[_pins++] = nid;
	}
}

int hda_init(void)
{
	if (_ready)
		return 0;

	_clocks_enable();

	_w32(HDA_IPFS_CONFIG, _r32(HDA_IPFS_CONFIG) | 1); // EN_FPCI.
	u32 cmd = _r32(HDA_CFG_CMD) & ~BIT(10);
	_w32(HDA_CFG_CMD, cmd | BIT(8) | BIT(2) | BIT(1) | BIT(0));
	_w32(HDA_CFG_BAR0, 0xFFFFFFFF);
	_w32(HDA_CFG_BAR0, BIT(14));
	_w32(HDA_IPFS_FPCI_BAR0, 0x40);
	_w32(HDA_IPFS_INTR_MASK, _r32(HDA_IPFS_INTR_MASK) | BIT(16));

	int res = 1;

	// Link reset.
	_az_w32(AZ_GCTL, _az_r32(AZ_GCTL) & ~1u);
	if (!_az_wait8(AZ_GCTL, 1, 0))
		goto fail;
	usleep(500);
	_az_w32(AZ_GCTL, _az_r32(AZ_GCTL) | 1);
	res = 2;
	if (!_az_wait8(AZ_GCTL, 1, 1))
		goto fail;

	u32 sts = 0;
	u32 start = get_tmr_us();
	while (!(sts = _az_r16(AZ_STATESTS)) && get_tmr_us() - start < 20000)
		;
	res = 3;
	if (!sts)
		goto fail;
	for (_codec = 0; !(sts & BIT(_codec)); _codec++)
		;

	memset((void *)HDA_RING_ADDR, 0, 0x1000);
	_az_w8(AZ_CORBCTL, 0);
	_az_w8(AZ_RIRBCTL, 0);
	_az_w8(AZ_CORBSIZE, 2);
	_az_w8(AZ_RIRBSIZE, 2);
	_az_w32(AZ_CORBLBASE, (u32)CORB);
	_az_w32(AZ_CORBUBASE, 0);
	_az_w32(AZ_RIRBLBASE, (u32)RIRB);
	_az_w32(AZ_RIRBUBASE, 0);
	_az_w16(AZ_CORBWP, 0);
	_az_w16(AZ_CORBRP, 0x8000);
	usleep(10);
	_az_w16(AZ_CORBRP, 0);
	_az_w16(AZ_RIRBWP, 0x8000);
	_az_w16(AZ_RINTCNT, 1);
	_az_w8(AZ_CORBCTL, 2);
	_az_w8(AZ_RIRBCTL, 2);
	_corb_wp = _rirb_rp = 0;

	_sd = 0x80 + 0x20 * ((_az_r16(AZ_GCAP) >> 8) & 0xF);

	_codec_scan();

	res = 4;
	if (!_dacs || !_pins)
		goto fail;

	_ready = true;

	return 0;

fail:
	_clocks_disable();

	return res;
}

void hda_stop(void)
{
	if (!_ready)
		return;

	_az_w8(_sd + SD_CTL, _az_r8(_sd + SD_CTL) & ~BIT(1));
	_az_wait8(_sd + SD_CTL, BIT(1), 0);
}

void hda_deinit(void)
{
	if (!_ready)
		return;

	hda_stop();
	_az_w8(AZ_CORBCTL, 0);
	_az_w8(AZ_RIRBCTL, 0);
	_az_w32(AZ_GCTL, _az_r32(AZ_GCTL) & ~1u);
	_az_wait8(AZ_GCTL, 1, 0);
	_clocks_disable();
	_ready = false;
}

static u32 _format(u32 rate)
{
	static const struct { u32 rate; u16 fmt; } formats[] = {
		{  8000, 0x0511 }, { 11025, 0x4311 }, { 12000, 0x0311 }, { 16000, 0x0211 },
		{ 22050, 0x4111 }, { 24000, 0x0111 }, { 32000, 0x0A11 }, { 44100, 0x4011 },
		{ 48000, 0x0011 }, { 88200, 0x4811 }, { 96000, 0x0811 },
	};

	for (u32 i = 0; i < ARRAY_SIZE(formats); i++)
		if (formats[i].rate == rate)
			return formats[i].fmt;

	return 0x0011;
}

static void _codec_setup(u32 fmt)
{
	// DisplayPort audio infoframe
	static const u8 infoframe[] = { 0x84, 0x1B, 0x11 << 2, 0x01, 0, 0, 0, 0 };

	for (u32 i = 0; i < _dacs; i++)
	{
		u32 nid = _dac[i];
		_cmd(nid, 0x705, 0);                 // D0.
		_verb(nid, 0x20000 | fmt, NULL);     // Format.
		_cmd(nid, 0x706, STREAM_TAG << 4);   // Stream and channel.
		_cmd(nid, 0x72D, 1);                 // 2 channels.
		_cmd(nid, 0x70D, 1);                 // Digital enable.
	}

	for (u32 i = 0; i < _pins; i++)
	{
		u32 nid = _pin[i];
		_cmd(nid, 0x705, 0);
		_cmd(nid, 0x707, 0x40);              // Output enable.
		_verb(nid, 0x3B000, NULL);           // Unmute.

		_cmd(nid, 0x730, 0);                 // Infoframe index.
		for (u32 j = 0; j < sizeof(infoframe); j++)
			_cmd(nid, 0x731, infoframe[j]);
		_cmd(nid, 0x730, 0);
		_cmd(nid, 0x732, 0xC0);              // Send it.
	}
}

bool hda_play(const void *buf, u32 bytes, u32 rate)
{
	bytes &= ~127u;

	u32 split = (bytes / 2) & ~127u;
	if (!_ready || !split || ((u32)buf & 127))
		return false;

	hda_stop();

	// Stream reset.
	_az_w8(_sd + SD_CTL, 1);
	if (!_az_wait8(_sd + SD_CTL, 1, 1))
		return false;
	_az_w8(_sd + SD_CTL, 0);
	if (!_az_wait8(_sd + SD_CTL, 1, 0))
		return false;

	// The list needs at least two entries.
	BDL[0] = (u32)buf;
	BDL[1] = 0;
	BDL[2] = split;
	BDL[3] = 0;
	BDL[4] = (u32)buf + split;
	BDL[5] = 0;
	BDL[6] = bytes - split;
	BDL[7] = 0;
	__asm__ volatile("dsb sy" ::: "memory");

	u32 fmt = _format(rate);
	_codec_setup(fmt);

	_az_w8(_sd + SD_CTL_B2, STREAM_TAG << 4);
	_az_w32(_sd + SD_CBL, bytes);
	_az_w16(_sd + SD_LVI, 1);
	_az_w16(_sd + SD_FMT, fmt);
	_az_w32(_sd + SD_BDPL, (u32)BDL);
	_az_w32(_sd + SD_BDPU, 0);
	_az_w8(_sd + SD_STS, 0x1C);
	_az_w8(_sd + SD_CTL, BIT(1)); // Run.

	return true;
}

u32 hda_position(void)
{
	return _ready ? _az_r32(_sd + SD_LPIB) : 0;
}
