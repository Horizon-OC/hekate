/*
 * Copyright (c) Souldbminer, Lightos and Horizon OC Contributors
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

/* ported from HOC*/

#include "mariko_mtc_oc.h"

static inline uint32_t u32_max(uint32_t a, uint32_t b) {
    return a > b ? a : b; 
}

static uint32_t oc_floor(double x) {
    return (uint32_t)x;
}

static uint32_t oc_ceil(double x) {
    uint32_t i = (uint32_t)x;
    return (double)i < x ? i + 1 : i;
}

void MarikoScaleTimingTable(EmcDvfsTimingTable *table, uint32_t rate_khz) {
#define OC_REG(PARAM, VALUE)                        \
    do {                                            \
        const uint32_t v_ = (VALUE);                \
        table->burst_regs.PARAM             = v_;   \
        table->shadow_regs_ca_train.PARAM   = v_;   \
        table->shadow_regs_rdwr_train.PARAM = v_;   \
    } while (0)

    table->rate_khz = rate_khz;

    const double tck = 1000000.0 / rate_khz;

    const uint32_t steps  = rate_khz <= 1866000 ? 2 : 3;
    const uint32_t rl     = 28 + 4 * steps;
    const uint32_t wl     = 12 + 2 * steps;
    const double   tck_lat = 1000000.0 / (steps == 2 ? 1866000 : 2133000);
    const uint32_t odt_lon = steps == 2 ? 6 : 8;

    const uint32_t tRCD = 18, tRPpb = 18, tRAS = 42;
    const uint32_t tRC = tRAS + tRPpb, tRPab = tRPpb + 3;
    const double   tRRD = 7.5;
    const uint32_t tFAW = 30, tRFCpb = 140, tRFCab = 280;
    const double   tXSR = tRFCab + 7.5;

    const double   round_trip = 1.109 + 0.5 + 3.5;
    const uint32_t tR2P  = oc_ceil(7.5 / tck_lat);
    const uint32_t tR2W  = rl + 8 + oc_ceil(round_trip / tck + 0.25) - oc_floor(1.5 / tck) - odt_lon;
    const uint32_t tRTM  = oc_floor(10.0 + rl + 3.502 / tck) + oc_floor(7.489 / tck);
    const uint32_t tRATM = oc_ceil((tRTM - 10.0) + rl * 0.426);
    const uint32_t rdv   = rl + oc_ceil(round_trip / tck) + 16;
    const uint32_t qpop  = rdv - 14;

    uint32_t derate_steps = oc_floor(tck * 1000.0 * 0.85 / 3.0);
    if (derate_steps > 96) {
        derate_steps = 96;
    }
    const uint32_t quse_extra  = oc_ceil((round_trip - derate_steps * 3.0 / 1000.0) / tck);
    const uint32_t eye_margin  = oc_ceil(round_trip / tck) - quse_extra;
    const uint32_t t_quse      = oc_floor((1.109 + 0.5 + 0.94) / tck);
    const uint32_t quse        = t_quse + rl + 1 + eye_margin - 2;
    const uint32_t einput_lat  = oc_ceil(10.0 / tck);
    const uint32_t einput      = quse - einput_lat;
    const uint32_t quse_width  = quse_extra - t_quse + 4;
    const uint32_t einput_dur  = einput_lat + quse_width + 4;
    const uint32_t qrst_dur    = oc_ceil(1.4 / tck + 3.5);
    const int      qrst_low_s  = (int)(einput - qrst_dur - 2);
    const uint32_t qrst_low    = qrst_low_s > 0 ? qrst_low_s : 0;
    const uint32_t qrst        = (qrst_dur << 16) | (qrst_low & 0xFFFF);
    const uint32_t ibdly       = (1u << 28) | ((quse - qrst_dur - 2) & 0xFF);
    uint32_t qsafe_min = qrst_low * rdv;
    if (qsafe_min > 2 * qrst_dur)
        qsafe_min = 2 * qrst_dur;
    const uint32_t qsafe = einput_dur + 3 + u32_max(qsafe_min, einput);
    const uint32_t rext  = rate_khz <= 1633000 ? 0x17 : rate_khz <= 1766000 ? 0x18 :
                           rate_khz <= 1866000 ? 0x1A : rate_khz <= 1966000 ? 0x19 : 0x1A;

    uint32_t nWR = oc_ceil(18 / tck_lat);
    nWR += nWR % 2;
    const uint32_t tW2R  = wl + 1 + u32_max(nWR - tR2P, oc_ceil(10 / tck));
    const uint32_t tW2P  = oc_ceil(wl * 1.7303) * 2 - 5;
    const uint32_t tWTM  = oc_ceil(wl + (7.570 / tck + 8.753));
    const uint32_t tWATM = tWTM + oc_floor(wl / 0.816) * 2 - 4;
    const uint32_t obdly = (1u << 28) | (wl - oc_floor(126.0 / oc_ceil(tck + 8.601)));

    uint32_t refresh = oc_ceil(3900 / tck) - 0x40;
    if (refresh > 0xFFFF)
        refresh = 0xFFFF;
    uint32_t trefbw = refresh + 0x40;
    if (trefbw > 0x3FFF)
        trefbw = 0x3FFF;

    const double   rd_ns    = rl + 2.7 / tck;
    const uint32_t tWTPDEN  = oc_ceil(1.8 / tck + (rd_ns > tW2P ? rd_ns : tW2P) + 8);
    const uint32_t pdex2rw  = oc_ceil(oc_ceil(12.335 - tck) + 7.430 / tck - oc_ceil(tck * 11.361));
    const double   clkstop  = 8.488 / tck;
    const uint32_t tCLKSTOP = oc_floor(clkstop < 23.0 ? clkstop : 23.0) + 8;
    const double   pdex2mrr = tRCD + tck * 3 + 10;

    OC_REG(emc_cfg, 0xF3200000);
    OC_REG(emc_rd_rcd, oc_ceil(tRCD / tck));
    OC_REG(emc_wr_rcd, oc_ceil(tRCD / tck));
    OC_REG(emc_rc, oc_ceil(tRC / tck) < 0xB9 ? oc_ceil(tRC / tck) : 0xB9);
    OC_REG(emc_ras, oc_ceil(tRAS / tck) < 0x7F ? oc_ceil(tRAS / tck) : 0x7F);
    OC_REG(emc_rrd, oc_ceil(tRRD / tck));
    OC_REG(emc_rfcpb, oc_ceil(tRFCpb / tck));
    OC_REG(emc_rfc, oc_ceil(tRFCab / tck));
    OC_REG(emc_rp, oc_ceil(tRPpb / tck));
    OC_REG(emc_txsr, oc_ceil(tXSR / tck) < 0x3FE ? oc_ceil(tXSR / tck) : 0x3FE);
    OC_REG(emc_txsrdll, oc_ceil(tXSR / tck) < 0x3FE ? oc_ceil(tXSR / tck) : 0x3FE);
    OC_REG(emc_tfaw, oc_ceil(tFAW / tck));
    OC_REG(emc_trpab, oc_ceil(tRPab / tck) < 0x3F ? oc_ceil(tRPab / tck) : 0x3F);
    OC_REG(emc_tckesr, oc_ceil(15.0 / tck));
    OC_REG(emc_tcke, oc_ceil(7.425 / tck) + 2);
    OC_REG(emc_tpd, oc_ceil(7.5 / tck));
    OC_REG(emc_tclkstop, tCLKSTOP);
    OC_REG(emc_r2p, tR2P);
    OC_REG(emc_r2w, tR2W);
    OC_REG(emc_trtm, tRTM);
    OC_REG(emc_tratm, tRATM);
    OC_REG(emc_w2p, tW2P);
    OC_REG(emc_w2r, tW2R);
    OC_REG(emc_twtm, tWTM);
    OC_REG(emc_twatm, tWATM);
    OC_REG(emc_rext, rext);
    OC_REG(emc_wext, 0x16);
    OC_REG(emc_refresh, refresh);
    OC_REG(emc_pre_refresh_req_cnt, refresh / 4);
    OC_REG(emc_trefbw, trefbw);
    OC_REG(emc_dyn_self_ref_control,
           (oc_floor(7605.0 / tck) + 260) | (table->burst_regs.emc_dyn_self_ref_control & 0xFFFF0000));
    OC_REG(emc_pdex2wr, pdex2rw);
    OC_REG(emc_pdex2rd, pdex2rw);
    OC_REG(emc_pchg2pden, oc_ceil(1.763 / tck));
    OC_REG(emc_ar2pden, oc_ceil(1.75 / tck));
    OC_REG(emc_pdex2cke, oc_ceil(1.05 / tck));
    OC_REG(emc_act2pden, oc_ceil(14.0 / tck));
    OC_REG(emc_cke2pden, oc_ceil(8.499 / tck));
    OC_REG(emc_pdex2mrr, oc_ceil(pdex2mrr / tck));
    OC_REG(emc_rw2pden, tWTPDEN);
    OC_REG(emc_einput, einput);
    OC_REG(emc_einput_duration, einput_dur);
    OC_REG(emc_obdly, obdly);
    OC_REG(emc_ibdly, ibdly);
    OC_REG(emc_wdv_mask, wl);
    OC_REG(emc_quse_width, quse_width);
    OC_REG(emc_quse, quse);
    OC_REG(emc_wdv, wl);
    OC_REG(emc_wsv, wl - 2);
    OC_REG(emc_wev, wl - 4);
    OC_REG(emc_qrst, qrst);
    OC_REG(emc_tr_qrst, qrst);
    OC_REG(emc_qsafe, qsafe);
    OC_REG(emc_tr_qsafe, qsafe);
    OC_REG(emc_tr_qpop, qpop);
    OC_REG(emc_qpop, qpop);
    OC_REG(emc_rdv, rdv);
    OC_REG(emc_tr_rdv_mask, rdv + 2);
    OC_REG(emc_rdv_early, rdv - 2);
    OC_REG(emc_rdv_early_mask, rdv);
    OC_REG(emc_rdv_mask, rdv + 2);
    OC_REG(emc_tr_rdv, rdv);
    OC_REG(emc_cmd_brlshft_2, 0x24);
    OC_REG(emc_cmd_brlshft_3, 0x24);

    const uint32_t mc_rcd = oc_ceil(oc_ceil(tRCD / tck) / 4.0) - 2;
    const uint32_t mc_rp  = oc_ceil(oc_ceil(tRPpb / tck) / 4.0) - 1;
    const uint32_t mc_rc  = oc_ceil(oc_ceil(tRC / tck) / 4.0) - 1;
    const uint32_t mc_rap = oc_ceil(tR2P / 4.0);
    const uint32_t mc_wap = oc_ceil(tW2P / 4.0) + 2;
    const uint32_t mc_r2w = oc_ceil(tR2W / 4.0) + 1;
    const uint32_t mc_w2r = oc_ceil(tW2R / 4.0) + 1;

    table->burst_mc_regs.mc_emem_arb_cfg            = (uint32_t)(rate_khz / 33300.0 / 4.0);
    table->burst_mc_regs.mc_emem_arb_timing_rcd     = mc_rcd;
    table->burst_mc_regs.mc_emem_arb_timing_rp      = mc_rp;
    table->burst_mc_regs.mc_emem_arb_timing_rc      = mc_rc;
    table->burst_mc_regs.mc_emem_arb_timing_ras     = oc_ceil(oc_ceil(tRAS / tck) / 4.0) - 2;
    table->burst_mc_regs.mc_emem_arb_timing_faw     = oc_ceil(oc_ceil(tFAW / tck) / 4.0) - 1;
    table->burst_mc_regs.mc_emem_arb_timing_rrd     = oc_ceil(oc_ceil(tRRD / tck) / 4.0) - 1;
    table->burst_mc_regs.mc_emem_arb_timing_rfcpb   = oc_ceil(oc_ceil(tRFCpb / tck) / 4.0) - 1;
    table->burst_mc_regs.mc_emem_arb_timing_rap2pre = mc_rap;
    table->burst_mc_regs.mc_emem_arb_timing_wap2pre = mc_wap;
    if (table->burst_mc_regs.mc_emem_arb_timing_r2r > 1)
        table->burst_mc_regs.mc_emem_arb_timing_r2r = rext / 4 + 1;
    if (table->burst_mc_regs.mc_emem_arb_timing_w2w > 1)
        table->burst_mc_regs.mc_emem_arb_timing_w2w = oc_ceil(0x16 / 4.0) + 1;
    table->burst_mc_regs.mc_emem_arb_timing_r2w = mc_r2w;
    table->burst_mc_regs.mc_emem_arb_timing_w2r = mc_w2r;
    table->burst_mc_regs.mc_emem_arb_da_turns   = (((mc_r2w / 2) & 0xFF) << 16) | (((mc_w2r / 2) & 0xFF) << 24);
    table->burst_mc_regs.mc_emem_arb_da_covers  =
        (mc_rc / 2) | ((((mc_rap + mc_rp + mc_rcd) / 2) & 0xFF) << 8) | ((((mc_wap + mc_rp + mc_rcd) / 2) & 0xFF) << 16);
    table->burst_mc_regs.mc_emem_arb_misc0 =
        (7u << 28) | (0x13u << 21) | (oc_ceil(7.5 / tck) << 16) | (oc_ceil(22.5 / tck) << 8) | (mc_rc + 1);

    const uint32_t mhz = rate_khz / 1000;
    const uint32_t a1 = (0x32000 / mhz) & 0xFF;
    const uint32_t a2 = (0x9C40  / mhz) & 0xFF;
    const uint32_t a3 = (0xB540  / mhz) & 0xFF;
    const uint32_t a4 = (0x9600  / mhz) & 0xFF;
    const uint32_t a5 = (0x8980  / mhz) & 0xFF;

#define OC_LA_HIGH(REG)     table->la_scale_regs.REG = (table->la_scale_regs.REG & 0xFF00FFFF) | (a1 << 16)
#define OC_LA_BOTH(REG, LO) table->la_scale_regs.REG = (LO) | (table->la_scale_regs.REG & 0xFF00FF00) | (a1 << 16)
#define OC_LA_LOW(REG, LO)  table->la_scale_regs.REG = (table->la_scale_regs.REG & 0xFFFFFF00) | (LO)

    table->la_scale_regs.mc_mll_mpcorer_ptsa_rate = 0x115;
    table->la_scale_regs.mc_ftop_ptsa_rate        = rate_khz >= 2133000 ? 0x1F : 0x1B;
    table->la_scale_regs.mc_ptsa_grant_decrement  = 0x17FF;

    OC_LA_HIGH(mc_latency_allowance_xusb_0);
    OC_LA_HIGH(mc_latency_allowance_xusb_1);
    OC_LA_HIGH(mc_latency_allowance_tsec_0);
    OC_LA_HIGH(mc_latency_allowance_sdmmcaa_0);
    OC_LA_HIGH(mc_latency_allowance_sdmmcab_0);
    OC_LA_HIGH(mc_latency_allowance_sdmmc_0);
    OC_LA_HIGH(mc_latency_allowance_sdmmca_0);
    OC_LA_HIGH(mc_latency_allowance_ppcs_1);
    OC_LA_HIGH(mc_latency_allowance_nvdec_0);
    OC_LA_HIGH(mc_latency_allowance_mpcore_0);
    OC_LA_HIGH(mc_latency_allowance_avpc_0);
    OC_LA_BOTH(mc_latency_allowance_isp2_1, a1);
    OC_LA_BOTH(mc_latency_allowance_gpu_0, a2);
    OC_LA_BOTH(mc_latency_allowance_gpu2_0, a2);
    OC_LA_BOTH(mc_latency_allowance_vic_0, a3);
    OC_LA_BOTH(mc_latency_allowance_nvenc_0, a4);
    OC_LA_LOW(mc_latency_allowance_hc_0, a5);
    OC_LA_LOW(mc_latency_allowance_hc_1, a1);
    OC_LA_LOW(mc_latency_allowance_vi2_0, a1);

    uint32_t rl_index = steps == 2 ? 6 : 7;
    uint32_t wl_index = steps == 2 ? 6 : 7;
    table->emc_mrw2  = (table->emc_mrw2 & ~0xFFu) | rl_index | (wl_index << 3);
    table->emc_mrw   = (table->emc_mrw & ~0x70u) | 0x40;
    table->emc_cfg_2 = 0x11083D;

    table->dram_timings.t_rp  = 18;
    table->dram_timings.t_rfc = 280;
    table->dram_timings.rl    = rl;

    const uint32_t divm_half = (rate_khz / 19200) & 0xFF;
    const bool half_step = (rate_khz - 38400 * (rate_khz / 38400)) > (rate_khz - 19200 * divm_half) &&
                           (int)(((double)rate_khz / 19200 - divm_half - 0.5) * 8192.0) != 0;
    const uint32_t divm = half_step + 1;
    const double   step = 38400.0 / divm;
    const uint32_t divn = (uint32_t)(rate_khz / step) & 0xFF;
    const int      frac = (int)((rate_khz / step - divn - 0.5) * 8192.0);

    table->pllmb_divm = divm;
    table->pllmb_divn = divn;

    table->pllm_ss_cfg   &= 0xBFFFFFFF;
    table->pllmb_ss_cfg  &= 0xBFFFFFFF;
    table->pllm_ss_ctrl2  = (table->pllm_ss_ctrl2 & 0xFFFF0000) | (frac & 0xFFFF);
    table->pllmb_ss_ctrl2 = table->pllm_ss_ctrl2;

#undef OC_REG
#undef OC_LA_HIGH
#undef OC_LA_BOTH
#undef OC_LA_LOW
}
