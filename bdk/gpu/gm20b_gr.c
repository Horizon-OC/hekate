/*
 * GM20B graphics engine firmware bring-up
 *
 * Blob layouts and sequences are from nouveau's secboot and gf100 gr drivers.
 *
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

#include "gm20b.h"
#include "gm20b_gr.h"
#include "gpu_regs.h"

typedef struct _gm20b_blob_t {
	const void *data;
	u32 size;
} gm20b_blob_t;

typedef struct _gm20b_gr_fw_t {
	gm20b_blob_t acr_bl;
	gm20b_blob_t acr_ucode;
	gm20b_blob_t fecs_bl;
	gm20b_blob_t fecs_inst;
	gm20b_blob_t fecs_data;
	gm20b_blob_t fecs_sig;
	gm20b_blob_t gpccs_inst;
	gm20b_blob_t gpccs_data;
	gm20b_blob_t sw_nonctx;
	gm20b_blob_t sw_ctx;
	gm20b_blob_t sw_bundle;
	gm20b_blob_t sw_method;
} gm20b_gr_fw_t;

// From gm20b_fw.S.
#define FW_DECLARE(name) extern const u8 gm20b_fw_##name[], gm20b_fw_##name##_end[]
#define FW_BLOB(name)    { gm20b_fw_##name, (u32)(gm20b_fw_##name##_end - gm20b_fw_##name) }

FW_DECLARE(acr_bl);
FW_DECLARE(acr_ucode);
FW_DECLARE(fecs_bl);
FW_DECLARE(fecs_inst);
FW_DECLARE(fecs_data);
FW_DECLARE(fecs_sig);
FW_DECLARE(gpccs_inst);
FW_DECLARE(gpccs_data);
FW_DECLARE(sw_nonctx);
FW_DECLARE(sw_ctx);
FW_DECLARE(sw_bundle);
FW_DECLARE(sw_method);

#define PMU   0x10A000
#define FECS  0x409000
#define GPCCS 0x41A000

/* TODO: move these into a separate file */
#define FLCN_IRQSCLR     0x004
#define FLCN_IRQMCLR     0x014
#define FLCN_MAILBOX0    0x040
#define FLCN_ITFEN       0x048
#define FLCN_IDLESTATE   0x04C
#define FLCN_CPUCTL      0x100
#define  CPUCTL_START    BIT(1)
#define  CPUCTL_HALTED   BIT(4)
#define FLCN_BOOTVEC     0x104
#define FLCN_HWCFG       0x108
#define FLCN_DMACTL      0x10C
#define  DMACTL_SCRUBBING 6
#define FLCN_CPUCTL_ALIAS 0x130
#define FLCN_IMEMC       0x180
#define FLCN_IMEMD       0x184
#define FLCN_IMEMT       0x188
#define FLCN_DMEMC       0x1C0
#define FLCN_DMEMD       0x1C4
#define  MEMC_AINCW      BIT(24)
#define FLCN_SCTL        0x240
#define FLCN_INSTBLK     0x480
#define FLCN_SCP_CTL     0xC08
#define  SCP_CTL_DEBUG   BIT(20)
#define FLCN_TRANSCFG(i) (0xE00 + (i) * 4)

#define MC_ENABLE_PMU    BIT(13)

#define FECS_MAILBOX     0x409800
#define FECS_MAILBOX_CLR 0x409840
#define FECS_METHOD_DATA 0x409500
#define FECS_METHOD_PUSH 0x409504

#define FW_MAGIC         0x3B1D14F0
#define FALCON_ID_FECS   2

#define WPR_ALIGN        0x20000
#define LS_BLOB_SZ       0x20000

typedef struct _fw_bin_hdr_t {
	u32 magic;
	u32 version;
	u32 size;
	u32 header_offset;
	u32 data_offset;
	u32 data_size;
} fw_bin_hdr_t;

typedef struct _fw_bl_hdr_t {
	u32 start_tag;
	u32 dmem_load_off;
	u32 code_off;
	u32 code_size;
	u32 data_off;
	u32 data_size;
} fw_bl_hdr_t;

typedef struct _hs_hdr_t {
	u32 sig_dbg_offset;
	u32 sig_dbg_size;
	u32 sig_prod_offset;
	u32 sig_prod_size;
	u32 patch_loc;
	u32 patch_sig;
	u32 hdr_offset;
	u32 hdr_size;
} hs_hdr_t;

typedef struct _hs_load_hdr_t {
	u32 non_sec_code_off;
	u32 non_sec_code_size;
	u32 data_dma_base;
	u32 data_size;
	u32 num_apps;
	u32 sec_code_off;
	u32 sec_code_size;
} hs_load_hdr_t;

// What the bootloaders read from DMEM. Addresses are in 256B units.
typedef struct _flcn_bl_desc_t {
	u32 reserved[4];
	u32 signature[4];
	u32 ctx_dma;
	u32 code_dma_base;
	u32 non_sec_code_off;
	u32 non_sec_code_size;
	u32 sec_code_off;
	u32 sec_code_size;
	u32 code_entry_point;
	u32 data_dma_base;
	u32 data_size;
} flcn_bl_desc_t;

typedef struct _lsf_wpr_hdr_t {
	u32 falcon_id;
	u32 lsb_offset;
	u32 bootstrap_owner;
	u32 lazy_bootstrap;
	u32 status;
} lsf_wpr_hdr_t;

typedef struct _lsf_lsb_hdr_t {
	u8  signature[76];
	u32 ucode_off;
	u32 ucode_size;
	u32 data_size;
	u32 bl_code_size;
	u32 bl_imem_off;
	u32 bl_data_off;
	u32 bl_data_size;
	u32 app_code_off;
	u32 app_code_size;
	u32 app_data_off;
	u32 app_data_size;
	u32 flags;
} lsf_lsb_hdr_t;

// acr data offset
#define ACR_DESC_WPR_OFFSET  0x204
#define ACR_DESC_BLOB_SIZE   0x240
#define ACR_DESC_BLOB_BASE   0x248
#define ACR_DESC_END         0x260

static bool _wait(u32 reg, u32 mask, u32 val, u32 timeout_ms) {
	u32 start = get_tmr_ms();
	while ((GPU(reg) & mask) != val) {
		if (get_tmr_ms() - start > timeout_ms) {
			return false;
		}
	}
	return true;
}

static void _copy(void *dst, const void *src, u32 size) {
	vu32 *d = dst;
	const u8 *s = src;

	for (u32 i = 0; i < size; i += 4) {
		u32 word = 0;
		memcpy(&word, s + i, MIN(size - i, 4));
		d[i / 4] = word;
	}
}

static void _clear(void *dst, u32 size) {
	for (u32 i = 0; i < size / 4; i++) {
		((vu32 *)dst)[i] = 0;
	}
}

static const u8 *_payload(const gm20b_blob_t *blob) {
	const fw_bin_hdr_t *hdr = blob->data;

	if (!blob->data || blob->size < sizeof(*hdr) || hdr->magic != FW_MAGIC ||
		hdr->data_offset > blob->size || hdr->data_size > blob->size - hdr->data_offset ||
		hdr->header_offset > blob->size - sizeof(hs_hdr_t)) {
		return NULL;
	}

	return (const u8 *)blob->data + hdr->data_offset;
}

static void *_header(const gm20b_blob_t *blob) {
	return (u8 *)blob->data + ((const fw_bin_hdr_t *)blob->data)->header_offset;
}

static u32 _wpr_base() {
	return MC(MC_SECURITY_CARVEOUT2_BOM);
}

static int _build_ls_blob(const gm20b_gr_fw_t *fw, u8 *blob) {
	const u8 *bl = _payload(&fw->fecs_bl);
	if (!bl || !fw->fecs_inst.size || !fw->fecs_data.size || fw->fecs_sig.size < 76) {
		return GM20B_ERR_FW;
	}

	const fw_bl_hdr_t *blh = _header(&fw->fecs_bl);
	u32 bl_size    = ALIGN(blh->code_size, 256);
	u32 code_size  = ALIGN(fw->fecs_inst.size, 256);
	u32 data_size  = ALIGN(fw->fecs_data.size, 256);
	u32 image_size = bl_size + code_size + data_size;

	lsf_wpr_hdr_t wpr[2];
	memset(wpr, 0, sizeof(wpr));
	wpr[0].falcon_id  = FALCON_ID_FECS;
	wpr[0].lsb_offset = 256;
	wpr[0].status     = 1; // Copy.
	wpr[1].falcon_id  = 0xFFFFFFFF;

	lsf_lsb_hdr_t lsb;
	memset(&lsb, 0, sizeof(lsb));
	memcpy(lsb.signature, fw->fecs_sig.data, sizeof(lsb.signature));
	((u32 *)lsb.signature)[18] = FALCON_ID_FECS;
	lsb.ucode_off     = 0x1000;
	lsb.ucode_size    = bl_size + code_size;
	lsb.data_size     = data_size;
	lsb.bl_code_size  = bl_size;
	lsb.bl_imem_off   = blh->start_tag << 8;
	lsb.bl_data_off   = lsb.ucode_off + image_size;
	lsb.bl_data_size  = 256;
	lsb.app_code_off  = bl_size;
	lsb.app_code_size = code_size;
	lsb.app_data_off  = bl_size + code_size;
	lsb.app_data_size = data_size;

	if (lsb.bl_data_off + lsb.bl_data_size > LS_BLOB_SZ) {
		return GM20B_ERR_FW;
	}

	flcn_bl_desc_t desc;
	memset(&desc, 0, sizeof(desc));
	u32 app = _wpr_base() + lsb.ucode_off + bl_size;
	desc.code_dma_base     = app >> 8;
	desc.non_sec_code_size = code_size;
	desc.data_dma_base     = (app + code_size) >> 8;
	desc.data_size         = data_size;

	_clear(blob, LS_BLOB_SZ);
	_copy(blob, wpr, sizeof(wpr));
	_copy(blob + wpr[0].lsb_offset, &lsb, sizeof(lsb));
	_copy(blob + lsb.bl_data_off, &desc, sizeof(desc));
	_copy(blob + lsb.ucode_off, bl, blh->code_size);
	_copy(blob + lsb.ucode_off + bl_size, fw->fecs_inst.data, fw->fecs_inst.size);
	_copy(blob + lsb.ucode_off + bl_size + code_size, fw->fecs_data.data, fw->fecs_data.size);

	return GM20B_OK;
}

static int _build_hs_blob(const gm20b_gr_fw_t *fw, u8 *blob, const u8 *ls_blob, flcn_bl_desc_t *desc) {
	const u8 *data = _payload(&fw->acr_ucode);
	if (!data) {
		return GM20B_ERR_FW;
	}

	const fw_bin_hdr_t *bin = fw->acr_ucode.data;
	const hs_hdr_t *hs = _header(&fw->acr_ucode);
	if (hs->hdr_offset > fw->acr_ucode.size - sizeof(hs_load_hdr_t)) {
		return GM20B_ERR_FW;
	}
	const hs_load_hdr_t *load = (const void *)((const u8 *)fw->acr_ucode.data + hs->hdr_offset);

	bool debug = GPU(PMU + FLCN_SCP_CTL) & SCP_CTL_DEBUG;
	u32 sig_offset = debug ? hs->sig_dbg_offset : hs->sig_prod_offset;
	u32 sig_size   = debug ? hs->sig_dbg_size   : hs->sig_prod_size;

	if (sig_offset + hs->patch_sig + sig_size > fw->acr_ucode.size ||
		hs->patch_loc + sig_size > bin->data_size ||
		load->data_dma_base + ACR_DESC_END > bin->data_size) {
		return GM20B_ERR_FW;
	}

	_clear(blob, ALIGN(bin->data_size, 256));
	_copy(blob, data, bin->data_size);
	_copy(blob + hs->patch_loc, (const u8 *)fw->acr_ucode.data + sig_offset + hs->patch_sig, sig_size);

	vu32 *acr = (vu32 *)(blob + load->data_dma_base);
	acr[ACR_DESC_WPR_OFFSET / 4]    = 0;
	acr[ACR_DESC_BLOB_SIZE / 4]     = LS_BLOB_SZ;
	acr[ACR_DESC_BLOB_BASE / 4]     = (u32)ls_blob;
	acr[ACR_DESC_BLOB_BASE / 4 + 1] = 0;

	u32 va = gm20b_mem_va(blob);
	memset(desc, 0, sizeof(*desc));
	desc->ctx_dma           = 1; // Virtual.
	desc->code_dma_base     = va >> 8;
	desc->non_sec_code_off  = load->non_sec_code_off;
	desc->non_sec_code_size = load->non_sec_code_size;
	desc->sec_code_off      = load->sec_code_off;
	desc->sec_code_size     = load->sec_code_size;
	desc->data_dma_base     = (va + load->data_dma_base) >> 8;
	desc->data_size         = load->data_size;

	return GM20B_OK;
}

static int _pmu_reset() {
	GPU(PMU + FLCN_IRQMCLR) = 0xFF;
	_wait(PMU + FLCN_IDLESTATE, 0xFFFF, 0, 10);

	GPU(GPU_MC_ENABLE) &= ~MC_ENABLE_PMU;
	(void)GPU(GPU_MC_ENABLE);
	usleep(20);
	GPU(GPU_MC_ENABLE) |= MC_ENABLE_PMU;
	(void)GPU(GPU_MC_ENABLE);
	usleep(20);

	if (!_wait(PMU + FLCN_DMACTL, DMACTL_SCRUBBING, 0, 100) ||
		!_wait(PMU + FLCN_IDLESTATE, 0xFFFF, 0, 100)) {
		return GM20B_ERR_ACR;
	}

	return GM20B_OK;
}

static int _acr_run(const gm20b_gr_fw_t *fw, const flcn_bl_desc_t *desc, void *inst) {
	const u8 *payload = _payload(&fw->acr_bl);
	if (!payload) {
		return GM20B_ERR_FW;
	}
	const fw_bl_hdr_t *blh = _header(&fw->acr_bl);

	int res = _pmu_reset();
	if (res) {
		return res;
	}

	GPU(PMU + FLCN_TRANSCFG(0)) = 4; // Ucode.
	GPU(PMU + FLCN_TRANSCFG(1)) = 0; // Virtual.
	GPU(PMU + FLCN_TRANSCFG(2)) = 4; // Physical: vidmem,
	GPU(PMU + FLCN_TRANSCFG(3)) = 5; // coherent sysmem,
	GPU(PMU + FLCN_TRANSCFG(4)) = 6; // non-coherent sysmem.

	_clear(inst, 0x1000);
	((vu32 *)inst)[GPU_RAM_IN_PAGE_DIR_BASE_LO_W] = gm20b_mem_pdb();
	((vu32 *)inst)[GPU_RAM_IN_ADR_LIMIT_LO_W]     = 0xFFFFFFFF;
	__asm__ volatile("dsb sy" ::: "memory");

	GPU(GPU_FB_MMU_INVALIDATE_PDB) = gm20b_mem_pdb() >> 8;
	GPU(GPU_FB_MMU_INVALIDATE)     = GPU_FB_MMU_INVALIDATE_TRIGGER_TRUE_F | GPU_FB_MMU_INVALIDATE_ALL_VA_TRUE_F;
	_wait(GPU_FB_MMU_CTRL, 0x8000, 0x8000, 100);

	GPU(PMU + FLCN_ITFEN)  |= 1;
	GPU(PMU + FLCN_INSTBLK) = ((u32)inst >> 12) | (3u << 28) | BIT(30);
	GPU(PMU + FLCN_BOOTVEC) = blh->start_tag << 8;

	const u32 *bl_data = (const u32 *)(payload + blh->data_off);
	GPU(PMU + FLCN_DMEMC) = MEMC_AINCW;
	for (u32 i = 0; i < blh->data_size / 4; i++) {
		GPU(PMU + FLCN_DMEMD) = bl_data[i];
	}

	GPU(PMU + FLCN_DMEMC) = blh->dmem_load_off | MEMC_AINCW;
	for (u32 i = 0; i < sizeof(*desc) / 4; i++) {
		GPU(PMU + FLCN_DMEMD) = ((const u32 *)desc)[i];
	}

	const u32 *bl_code = (const u32 *)(payload + blh->code_off);
	u32 code_size = ALIGN(blh->code_size, 256);
	u32 blk = (GPU(PMU + FLCN_HWCFG) & 0x1FF) - (code_size >> 8);
	u32 tag = blh->start_tag;
	GPU(PMU + FLCN_IMEMC) = ((blk & 0xFF) << 8) | MEMC_AINCW;
	for (u32 i = 0; i < code_size / 4; i++) {
		if (!(i & 0x3F)) {
			GPU(PMU + FLCN_IMEMT) = tag++;
		}
		GPU(PMU + FLCN_IMEMD) = bl_code[i];
	}
	GPU(PMU + FLCN_IMEMT) = 0;

	// The ACR replaces this with 0 on success.
	GPU(PMU + FLCN_MAILBOX0) = 0xDEADA5A5;
	GPU(PMU + FLCN_CPUCTL)   = CPUCTL_START;

	bool halted = _wait(PMU + FLCN_CPUCTL, CPUCTL_HALTED, CPUCTL_HALTED, 1000);
	u32 mailbox = GPU(PMU + FLCN_MAILBOX0);

	if (!halted || mailbox) {
		return GM20B_ERR_ACR;
	}

	GPU(PMU + FLCN_IRQSCLR) = BIT(4);

	return GM20B_OK;
}

static void _falcon_load(u32 base, const gm20b_blob_t *code, const gm20b_blob_t *data) {
	GPU(base + FLCN_DMEMC) = MEMC_AINCW;
	for (u32 i = 0; i < data->size / 4; i++) {
		GPU(base + FLCN_DMEMD) = ((const u32 *)data->data)[i];
	}

	GPU(base + FLCN_IMEMC) = MEMC_AINCW;
	u32 words = ALIGN(code->size, 256) / 4;
	for (u32 i = 0; i < words; i++) {
		if (!(i & 0x3F)) {
			GPU(base + FLCN_IMEMT) = i >> 6;
		}

		u32 word = 0;
		if (i * 4 < code->size) {
			memcpy(&word, (const u8 *)code->data + i * 4, MIN(code->size - i * 4, 4));
		}
		GPU(base + FLCN_IMEMD) = word;
	}
}

static bool _fecs_method(u32 method, u32 data, u32 *reply) {
	GPU(FECS_MAILBOX_CLR) = 0xFFFFFFFF;
	GPU(FECS_METHOD_DATA) = data;
	GPU(FECS_METHOD_PUSH) = method;

	if (!reply) {
		return true;
	}

	u32 start = get_tmr_ms();
	while (!(*reply = GPU(FECS_MAILBOX))) {
		if (get_tmr_ms() - start > 2000) {
			return false;
		}
	}

	return true;
}

#define GPC0(r)     (0x500000 + (r))
#define TPC0(t, r)  (0x504000 + (t) * 0x800 + (r))
#define PPC0(r)     (0x503000 + (r))

enum { BUF_BUNDLE, BUF_PAGEPOOL, BUF_ATTRIB, BUF_COUNT, BUF_NONE = BUF_COUNT };

#define BUNDLE_SZ            0x1800
#define BUNDLE_FIFO_DEPTH    0x182
#define BUNDLE_TOKEN_LIMIT   0x1C0
#define PAGEPOOL_SZ          0x8000
#define ATTRIB_NR_MAX        0x600
#define ATTRIB_NR            0x400
#define ALPHA_NR_MAX         0xC00
#define ALPHA_NR             0x800

typedef struct _ctx_reg_t {
	u32 addr;
	u32 data;
	u8  shift;
	u8  buffer;
} ctx_reg_t;

static struct {
	u32  tpcs;
	u32  ppc_mask;
	u32  ppc_tpcs;
	u32  ctx_size;
	u32 *golden;
	ctx_reg_t regs[64];
	u32  reg_count;
	u32  buf_va[BUF_COUNT];
} gr;

static u32 _buf_size(u32 buf) {
	switch (buf) {
	case BUF_BUNDLE:   return BUNDLE_SZ;
	case BUF_PAGEPOOL: return PAGEPOOL_SZ;
	default:           return 0x20 * (ATTRIB_NR_MAX + ALPHA_NR_MAX) * gr.tpcs;
	}
}

static bool _alloc_buffers(u32 *va, void **mem) {
	for (u32 i = 0; i < BUF_COUNT; i++) {
		void *buf = gm20b_mem_alloc(_buf_size(i));
		if (!buf) {
			return false;
		}
		if (mem) {
			mem[i] = buf;
		}
		_clear(buf, _buf_size(i));
		va[i] = gm20b_mem_va(buf);
	}

	return true;
}

static void _ctx_ref(u32 addr, u32 data, u32 shift, u32 buffer) {
	if (gr.reg_count < ARRAY_SIZE(gr.regs)) {
		gr.regs[gr.reg_count++] = (ctx_reg_t){ addr, data, shift, buffer };
	}

	if (buffer != BUF_NONE) {
		data |= gr.buf_va[buffer] >> shift;
	}
	GPU(addr) = data;
}

static void _ctx_wr(u32 addr, u32 data) {
	_ctx_ref(addr, data, 0, BUF_NONE);
}

static void _mask(u32 reg, u32 mask, u32 val) {
	GPU(reg) = (GPU(reg) & ~mask) | val;
}

static void _gr_idle() {
	u32 start = get_tmr_ms();
	do {
		(void)GPU(0x400700);
		if (!(GPU(0x2640) & 0x8000) && !(GPU(0x40060C) & 1)) {
			return;
		}
	} while (get_tmr_ms() - start < 2000);
}

static int _gr_regs_init() {
	if ((GPU(0x409604) & 0x1F) != 1) {
		return GM20B_ERR_GR;
	}

	gr.tpcs     = GPU(GPC0(0x2608)) & 0xFF;
	gr.ppc_mask = GPU(GPC0(0xC30)) & 0xFF;
	gr.ppc_tpcs = 0;
	for (u32 i = 0; i < 8; i++) {
		gr.ppc_tpcs += (gr.ppc_mask >> i) & 1;
	}

	if (!gr.tpcs || gr.tpcs > 4 || !gr.ppc_tpcs) {
		return GM20B_ERR_GR;
	}

	// LTC. No compression tags.
	GPU(0x17E27C) = 1;
	GPU(0x17E278) = 0;
	_mask(0x17E264, 2, (GPU(0x100C80) & 1) ? 0 : 2);

	_mask(0x503018, 1, 1);

	// Zcull.
	u32 map = 0;
	for (u32 i = 0; i < gr.tpcs; i++) {
		map |= i << (i * 4);
	}
	GPU(0x418980) = map;
	GPU(0x418984) = 0;
	GPU(0x418988) = 0;
	GPU(0x41898C) = 0;

	u32 magic = (0x00800000 + gr.tpcs - 1) / gr.tpcs;
	GPU(GPC0(0x914)) = (1 << 8) | gr.tpcs;
	GPU(GPC0(0x910)) = 0x00040000 | gr.tpcs;
	GPU(GPC0(0x918)) = magic;
	GPU(0x41BFD4)    = magic;

	u32 fbps = GPU(0x120074);
	_mask(0x408850, 0xF, fbps);
	_mask(0x408958, 0xF, fbps);

	GPU(0x400500) = 0x00010001; // FIFO access.
	GPU(0x400100) = 0xFFFFFFFF;
	GPU(0x40013C) = 0xFFFFFFFF;
	GPU(0x409C24) = 0x000F0000;
	GPU(0x404000) = 0xC0000000;
	GPU(0x404600) = 0xC0000000;
	GPU(0x419E44) = 0x00DFFFFE;
	GPU(0x419E4C) = 0x00000005;
	GPU(0x419D0C) = 0x2;
	GPU(0x41AC94) = ((1 << gr.tpcs) - 1) << 16;

	GPU(0x400108) = 0xFFFFFFFF;
	GPU(0x400138) = 0xFFFFFFFF;
	GPU(0x400118) = 0xFFFFFFFF;
	GPU(0x400130) = 0xFFFFFFFF;
	GPU(0x40011C) = 0xFFFFFFFF;
	GPU(0x400134) = 0xFFFFFFFF;

	return GM20B_OK;
}

static void _ctx_attrib() {
	_ctx_ref(0x418810, 0x80000000, 12, BUF_ATTRIB);
	_ctx_ref(0x419848, 0x10000000, 12, BUF_ATTRIB);
	_ctx_ref(0x419C2C, 0x10000000, 12, BUF_ATTRIB);
	_ctx_wr(0x405830, (ATTRIB_NR << 16) | ALPHA_NR);
	_ctx_wr(0x4064C4, ((ALPHA_NR / 4) << 16) | 0xFFFF);

	// GM20B has a single PPC.
	u32 bs = ATTRIB_NR * gr.tpcs;
	_ctx_wr(PPC0(0xC0), bs);
	_ctx_wr(PPC0(0xF4), 0);
	_ctx_wr(PPC0(0xE4), ALPHA_NR * gr.tpcs);
	_ctx_wr(PPC0(0xF8), ATTRIB_NR_MAX * gr.tpcs);
	_ctx_wr(0x418EA0, ((bs / 3) << 16) | bs);
}

static void _ctx_pagepool() {
	_ctx_ref(0x40800C, 0x00000000, 8, BUF_PAGEPOOL);
	_ctx_wr(0x408010, 0x80000000);
	_ctx_ref(0x419004, 0x00000000, 8, BUF_PAGEPOOL);
	_ctx_wr(0x419008, 0x00000000);
	_ctx_wr(0x4064CC, 0x80000000);
	_ctx_wr(0x418E30, 0x80000000);
}

static void _ctx_bundle() {
	u32 state_limit = MIN(BUNDLE_FIFO_DEPTH, BUNDLE_SZ / 0x20);

	_ctx_ref(0x408004, 0x00000000, 8, BUF_BUNDLE);
	_ctx_wr(0x408008, 0x80000000 | (BUNDLE_SZ >> 8));
	_ctx_ref(0x418E24, 0x00000000, 8, BUF_BUNDLE);
	_ctx_wr(0x418E28, 0x80000000 | (BUNDLE_SZ >> 8));
	_ctx_wr(0x4064C8, (state_limit << 16) | BUNDLE_TOKEN_LIMIT);
}

static void _ctx_floorsweep() {
	for (u32 t = 0; t < gr.tpcs; t++) {
		GPU(TPC0(t, 0x698))     = t;
		GPU(GPC0(0xC10 + t * 4)) = t;
		GPU(TPC0(t, 0x088))     = t;
	}

	GPU(0x406028) = gr.tpcs;
	GPU(0x405870) = gr.tpcs;

	// TPC to GPC maps. There's one GPC, unused slots are 7.
	u32 data[6] = {0};
	for (u32 t = gr.tpcs; t < 32; t++) {
		data[t / 6] |= 7u << ((t % 6) * 5);
	}

	u32 shift = 0, ntpcv = gr.tpcs;
	while (!(ntpcv & BIT(4))) {
		ntpcv <<= 1;
		shift++;
	}

	u32 data2[2];
	data2[0] = (ntpcv << 16) | (shift << 21) | (((1 << 5) % ntpcv) << 24);
	data2[1] = 0;
	for (u32 i = 1; i < 7; i++) {
		data2[1] |= ((1 << (i + 5)) % ntpcv) << ((i - 1) * 5);
	}

	u32 head = (gr.tpcs << 8) | 1; // Screen tile row offset is 1.
	GPU(0x418BB8) = head;
	GPU(0x41BFD0) = head | data2[0];
	GPU(0x41BFE4) = data2[1];
	GPU(0x4078BC) = head;
	for (u32 i = 0; i < 6; i++) {
		GPU(0x418B08 + i * 4) = data[i];
		GPU(0x41BF00 + i * 4) = data[i];
		GPU(0x40780C + i * 4) = data[i];
	}

	for (u32 i = 0; i < 8; i++) {
		GPU(0x4064D0 + i * 4) = 0;
	}

	GPU(0x405B00) = (gr.tpcs << 8) | 1;
	GPU(0x408908) = GPU(0x410108) | 0x80000000;
	GPU(0x4041C4) = (1 << gr.tpcs) - 1;

	u32 dist = 0, gpcs = 0;
	for (u32 i = 0; i < gr.tpcs; i++) {
		dist |= i << (i * 8);
		gpcs |= i << (i * 8);
	}
	GPU(0x405B60) = dist;
	GPU(0x405BA0) = gpcs;
}

// deko3d context. TODO: RE how Nintendo creates these
static void _ctx_deko3d() {
	static const u32 regs[][3] = {
		{ 0x418800, 0x00000001, 0x00000001 },
		{ 0x419A08, 0x00000010, 0x00000000 },
		{ 0x419F78, 0x00000008, 0x00000000 },
		{ 0x404468, 0x3FFFFFFF, 0x07FFFFFF },
		{ 0x419A04, 0x00000001, 0x00000001 },
		{ 0x419A04, 0x00000002, 0x00000002 },
		{ 0x418800, 0x01800000, 0x00000000 },
		{ 0x418E40, 0x0000000F, 0x00000007 },
		{ 0x418E58, 0x0000FFFF, 0x00000842 },
		{ 0x418E40, 0x000000F0, 0x00000070 },
		{ 0x418E58, 0xFFFF0000, 0x04F10000 },
		{ 0x418E40, 0x00000F00, 0x00000700 },
		{ 0x418E5C, 0x0000FFFF, 0x00000053 },
		{ 0x418E40, 0x0000F000, 0x00007000 },
		{ 0x418E5C, 0xFFFF0000, 0x00E90000 },
		{ 0x418E40, 0x000F0000, 0x00070000 },
		{ 0x418E60, 0x0000FFFF, 0x000000EA },
		{ 0x418E40, 0x00F00000, 0x00700000 },
		{ 0x418E60, 0xFFFF0000, 0x00EB0000 },
		{ 0x418E40, 0x0F000000, 0x07000000 },
		{ 0x418E64, 0x0000FFFF, 0x00000208 },
		{ 0x418E40, 0xF0000000, 0x70000000 },
		{ 0x418E64, 0xFFFF0000, 0x02090000 },
		{ 0x418E44, 0x0000000F, 0x00000007 },
		{ 0x418E68, 0x0000FFFF, 0x0000020A },
		{ 0x418E44, 0x000000F0, 0x00000070 },
		{ 0x418E68, 0xFFFF0000, 0x020B0000 },
		{ 0x418E44, 0x00000F00, 0x00000700 },
		{ 0x418E6C, 0x0000FFFF, 0x00000644 },

		// SetShaderExceptions = 0
		{ 0x419E44, 0xFFFFFFFF, 0x00000000 },
		{ 0x419E4C, 0xFFFFFFFF, 0x00000000 },
	};

	for (u32 i = 0; i < ARRAY_SIZE(regs); i++) {
		_mask(regs[i][0], regs[i][1], regs[i][2]);
	}
}

static int _ctx_defaults(const gm20b_gr_fw_t *fw) {
	const u32 *ctx = fw->sw_ctx.data; // Address, index, value.
	for (u32 i = 0; i < fw->sw_ctx.size / 12; i++) {
		GPU(ctx[i * 3]) = ctx[i * 3 + 2];
	}

	_gr_idle();

	u32 idle_timeout = GPU(0x404154);
	GPU(0x404154) = 0;

	_ctx_attrib();

	_mask(0x418C6C, 0x00000001, 0x00000001);
	_mask(0x41980C, 0x00000010, 0x00000010);
	_mask(0x41BE08, 0x00000004, 0x00000004);
	_mask(0x4064C0, 0x80000000, 0x80000000);
	_mask(0x405800, 0x08000000, 0x08000000);
	_mask(0x419C00, 0x00000008, 0x00000008);

	_ctx_floorsweep();

	_gr_idle();
	GPU(0x404154) = idle_timeout;
	_gr_idle();

	const u32 *mthd = fw->sw_method.data; // Method and class, value.
	for (u32 i = 0; i < fw->sw_method.size / 8; i++) {
		GPU(0x40448C) = mthd[i * 2 + 1];
		GPU(0x404488) = 0x80000000 | mthd[i * 2];
	}

	_gr_idle();

	const u32 *bundle = fw->sw_bundle.data; // Address, value.
	GPU(0x400208) = 0x80000000;
	for (u32 i = 0; i < fw->sw_bundle.size / 8; i++) {
		u32 addr = bundle[i * 2];
		if (!i || bundle[i * 2 + 1] != bundle[i * 2 - 1]) {
			GPU(0x400204) = bundle[i * 2 + 1];
		}

		GPU(0x400200) = addr;
		if ((addr & 0xFFFF) == 0xE100) {
			_gr_idle();
		}
		if (!_wait(0x400700, 4, 0, 2000)) {
			GPU(0x400208) = 0;
			return GM20B_ERR_GR;
		}
	}
	GPU(0x400208) = 0;

	_ctx_pagepool();
	_ctx_bundle();
	_ctx_deko3d();

	return GM20B_OK;
}

static int _golden_generate(const gm20b_gr_fw_t *fw) {
	u32 size = ALIGN(gr.ctx_size, 0x1000);
	u32 *ctx  = gm20b_mem_alloc(size);
	u32 *inst = gm20b_mem_alloc(0x1000);
	gr.golden = gm20b_mem_alloc(size);
	if (!ctx || !inst || !gr.golden || !_alloc_buffers(gr.buf_va, NULL)) {
		return GM20B_ERR_GR;
	}

	_clear(ctx, size);
	_clear(inst, 0x1000);
	inst[GPU_RAM_IN_PAGE_DIR_BASE_LO_W] = gm20b_mem_pdb();
	inst[GPU_RAM_IN_ADR_LIMIT_LO_W]     = 0xFFFFFFFF;
	inst[GPU_RAM_IN_ADR_LIMIT_HI_W]     = 0xFF;
	inst[0x210 / 4] = gm20b_mem_va(ctx) | 4;
	__asm__ volatile("dsb sy" ::: "memory");

	GPU(FECS_MAILBOX_CLR) = 0x30;
	GPU(FECS_METHOD_DATA) = 0x80000000 | ((u32)inst >> 12);
	GPU(FECS_METHOD_PUSH) = 3; // Bind.
	if (!_wait(FECS_MAILBOX, 0x10, 0x10, 2000)) {
		return GM20B_ERR_FECS;
	}

	((vu32 *)ctx)[0x1C / 4] = 1;
	((vu32 *)ctx)[0x20 / 4] = 0;
	((vu32 *)ctx)[0x28 / 4] = 0;
	((vu32 *)ctx)[0x2C / 4] = 0;
	__asm__ volatile("dsb sy" ::: "memory");

	gr.reg_count = 0;
	int res = _ctx_defaults(fw);
	if (res) {
		return res;
	}

	GPU(0x409B04) &= ~0x80000000;
	GPU(FECS) = 0x100;
	if (!_wait(0x409B00, 0x80000000, 0, 2000)) {
		return GM20B_ERR_FECS;
	}

	GPU(GPU_FLUSH_L2_FLUSH_DIRTY) = 1;
	_wait(GPU_FLUSH_L2_FLUSH_DIRTY, 3, 0, 500);

	u32 used = 0;
	for (u32 i = 0; i < gr.ctx_size / 4; i++) {
		u32 word = ((vu32 *)ctx)[i];
		((vu32 *)gr.golden)[i] = word;
		used += word != 0;
	}

	return used > 64 ? GM20B_OK : GM20B_ERR_GR;
}

u32 gm20b_gr_tpcs() {
	return gr.tpcs;
}

static void _channel_free(gm20b_channel_t *ch) {
	for (u32 i = 0; i < ARRAY_SIZE(ch->engine_mem); i++) {
		gm20b_mem_free(ch->engine_mem[i]);
		ch->engine_mem[i] = NULL;
	}
}

static int _channel_release(gm20b_channel_t *ch) {
	u32 cur = GPU(0x409B00);
	if ((cur & 0x80000000) && (cur & 0x0FFFFFFF) == (u32)gm20b_channel_inst(ch) >> 12) {
		GPU(0x409B04) &= ~0x80000000;
		GPU(FECS) = 0x100;
		if (!_wait(0x409B00, 0x80000000, 0, 2000)) {
			return GM20B_ERR_FECS;
		}
	}

	// Dirty L2 lines would otherwise land on whoever gets the pages next.
	gm20b_mem_flush();
	_channel_free(ch);

	return GM20B_OK;
}

int gm20b_gr_channel_init(gm20b_channel_t *ch) {
	if (!gr.golden || !ch->open || ch->bound || ch->engine_release) {
		return GM20B_ERR_PARAM;
	}

	u32 size = ALIGN(gr.ctx_size, 0x1000);
	vu32 *ctx  = gm20b_mem_alloc(size);
	vu32 *regs = gm20b_mem_alloc(0x1000);
	ch->engine_mem[0] = (void *)ctx;
	ch->engine_mem[1] = (void *)regs;
	u32 va[BUF_COUNT];
	if (!ctx || !regs || !_alloc_buffers(va, &ch->engine_mem[2])) {
		_channel_free(ch);
		return GM20B_ERR_GR;
	}
	ch->engine_release = _channel_release;

	for (u32 i = 0; i < gr.reg_count; i++) {
		const ctx_reg_t *r = &gr.regs[i];
		regs[i * 2 + 0] = r->addr;
		regs[i * 2 + 1] = r->buffer == BUF_NONE ? r->data : r->data | (va[r->buffer] >> r->shift);
	}

	for (u32 i = 0; i < gr.ctx_size / 4; i++) {
		ctx[i] = ((vu32 *)gr.golden)[i];
	}

	ctx[0xF4 / 4] = 0;
	ctx[0xF8 / 4] = 0;
	ctx[0x10 / 4] = gr.reg_count;
	ctx[0x14 / 4] = gm20b_mem_va((void *)regs);
	ctx[0x18 / 4] = 0;
	ctx[0x1C / 4] = 1;
	ctx[0x20 / 4] = 0;
	ctx[0x28 / 4] = 0;
	ctx[0x2C / 4] = 0;

	vu32 *inst = gm20b_channel_inst(ch);
	inst[0x210 / 4] = gm20b_mem_va((void *)ctx) | 4;
	inst[0x214 / 4] = 0;
	__asm__ volatile("dsb sy" ::: "memory");

	return GM20B_OK;
}

void gm20b_gr_get_diag(char *buf) {
	s_printf(buf, "gr intr %08X status %08X trap %08X data %08X\nexc %08X class %08X\nfecs intr %08X mbox %08X ctxsw %08X eng %08X\n",
		GPU(0x400100), GPU(0x400700), GPU(0x400704), GPU(0x400708),
		GPU(0x400108), GPU(0x400110),
		GPU(0x409C18), GPU(FECS_MAILBOX), GPU(0x409B00), GPU(0x2640));
}

int gm20b_gr_init(gm20b_gr_info_t *info) {
	const gm20b_gr_fw_t blobs = {
		FW_BLOB(acr_bl), FW_BLOB(acr_ucode),
		FW_BLOB(fecs_bl), FW_BLOB(fecs_inst), FW_BLOB(fecs_data), FW_BLOB(fecs_sig),
		FW_BLOB(gpccs_inst), FW_BLOB(gpccs_data),
		FW_BLOB(sw_nonctx), FW_BLOB(sw_ctx), FW_BLOB(sw_bundle), FW_BLOB(sw_method)
	};
	const gm20b_gr_fw_t *fw = &blobs;

	u8 *mem = gm20b_mem_alloc(WPR_ALIGN + LS_BLOB_SZ);
	if (!mem) {
		return GM20B_ERR_NOT_READY;
	}
	u8 *ls_blob = (u8 *)ALIGN((u32)mem, WPR_ALIGN);

	const fw_bin_hdr_t *acr_bin = fw->acr_ucode.data;
	if (!_payload(&fw->acr_ucode)) {
		return GM20B_ERR_FW;
	}
	u8 *hs_blob = gm20b_mem_alloc(ALIGN(acr_bin->data_size, 256));
	void *inst  = gm20b_mem_alloc(0x1000);
	if (!hs_blob || !inst) {
		return GM20B_ERR_NOT_READY;
	}

	int res = _build_ls_blob(fw, ls_blob);
	if (res) {
		return res;
	}

	flcn_bl_desc_t desc;
	res = _build_hs_blob(fw, hs_blob, ls_blob, &desc);
	if (res) {
		return res;
	}

	res = _acr_run(fw, &desc, inst);
	if (res) {
		return res;
	}

	GPU(0x40802C) = 1; // Clear SCC RAM.
	const u32 *nonctx = fw->sw_nonctx.data;
	for (u32 i = 0; i < fw->sw_nonctx.size / 8; i++) {
		GPU(nonctx[i * 2]) = nonctx[i * 2 + 1];
	}

	if (!_wait(FECS + FLCN_DMACTL, DMACTL_SCRUBBING, 0, 2000) ||
		!_wait(GPCCS + FLCN_DMACTL, DMACTL_SCRUBBING, 0, 2000)) {
		return GM20B_ERR_FECS;
	}

	GPU(0x418880) = GPU(0x100C80) & 0xF000187F;
	GPU(0x418890) = 0;
	GPU(0x418894) = 0;
	GPU(0x4188B0) = GPU(0x100CC4);
	GPU(0x4188B4) = GPU(0x100CC8);
	GPU(0x4188B8) = GPU(0x100CCC);
	GPU(0x4188AC) = GPU(0x100800);

	res = _gr_regs_init();
	if (res) {
		return res;
	}

	GPU(0x260) &= ~1;
	_falcon_load(GPCCS, &fw->gpccs_inst, &fw->gpccs_data);
	GPU(0x260) |= 1;

	GPU(FECS_MAILBOX_CLR)     = 0xFFFFFFFF;
	GPU(GPCCS + FLCN_DMACTL)  = 0;
	GPU(FECS + FLCN_DMACTL)   = 0;
	GPU(GPCCS + FLCN_CPUCTL)  = CPUCTL_START;
	GPU(FECS + FLCN_CPUCTL_ALIAS) = CPUCTL_START;

	if (!_wait(FECS_MAILBOX, 1, 1, 2000)) {
		return GM20B_ERR_FECS;
	}

	_fecs_method(0x21, 0x7FFFFFFF, NULL); // Watchdog timeout.

	if (!_fecs_method(0x10, 0, &info->ctx_size)) {
		return GM20B_ERR_FECS;
	}
	if (!_fecs_method(0x16, 0, &info->zcull_size)) {
		return GM20B_ERR_FECS;
	}
	if (!_fecs_method(0x25, 0, &info->pm_size)) {
		return GM20B_ERR_FECS;
	}

	static const u32 setup[][2] = { { 0x30, 0 }, { 0x31, 0xB00095C8 }, { 0x32, 0x00080420 } };
	for (u32 i = 0; i < ARRAY_SIZE(setup); i++) {
		if (setup[i][1]) {
			GPU(0x409810) = setup[i][1];
		}
		GPU(FECS_MAILBOX)     = 0;
		GPU(FECS_METHOD_DATA) = 1;
		GPU(FECS_METHOD_PUSH) = setup[i][0];

		u32 start = get_tmr_ms();
		while (!GPU(FECS_MAILBOX)) {
			if (get_tmr_ms() - start > 2000) {
				return GM20B_ERR_FECS;
			}
		}
	}
	GPU(0x409614) = 0x070;
	GPU(0x409614) = 0x770;
	GPU(0x40802C) = 1;

	gr.ctx_size = info->ctx_size;
	gr.golden   = NULL;
	res = _golden_generate(fw);
	if (res) {
		gr.golden = NULL;
	}

	return res;
}
