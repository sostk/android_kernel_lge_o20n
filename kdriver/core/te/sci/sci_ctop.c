/*
 * SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 * Copyright(c) 2013 by LG Electronics Inc.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

/** @file
 *
 *  main driver core implementation for sci device.
 *	sci device will teach you how to make device driver with new platform.
 *
 *  author		Yeonju Lee (yeonju.lee@lge.com)
 *  version		1.0
 *  date		2016.05.23
 *  note		Additional information.
 */

#include "sys_regs.h"	//for CTOP CTRL Reg. map
#include "sci_impl.h"
#include "os_util.h"	//for lx_chip

static u32 clock;

u32 sci_ctop_get_clock(void)
{
	return clock;
}

void sci_ctop_select_smartcard(void)
{
	u32 chip = lx_chip();

	log_noti("%s", __func__);

	/* disable jtag and select smart card */
	if (0) {
	}
#ifdef INCLUDE_O22_CHIP_KDRV
	else if (chip == LX_CHIP_O22) {

		CTOP_CTRL_O22Ax_RdFL(FUNC_IOMUX_CVI, pad_cvi69);
		CTOP_CTRL_O22Ax_Wr01(FUNC_IOMUX_CVI, pad_cvi69,
				     reg_pad_sc_clk_out_mux_sel, 3);
		CTOP_CTRL_O22Ax_Wr01(FUNC_IOMUX_CVI, pad_cvi69,
				     reg_pad_sc_data_mux_sel, 2);
		CTOP_CTRL_O22Ax_Wr01(FUNC_IOMUX_CVI, pad_cvi69,
				     reg_pad_sc_detect_mux_sel, 2);
		CTOP_CTRL_O22Ax_Wr01(FUNC_IOMUX_CVI, pad_cvi69,
				     reg_pad_sc_rst_mux_sel, 2);
		CTOP_CTRL_O22Ax_WrFL(FUNC_IOMUX_CVI, pad_cvi69);

		CTOP_CTRL_O22Ax_RdFL(FUNC_IOMUX_CVI, pad_cvi70);
		CTOP_CTRL_O22Ax_Wr01(FUNC_IOMUX_CVI, pad_cvi70,
				     reg_pad_sc_vcc_sel_mux_sel, 2);
		CTOP_CTRL_O22Ax_Wr01(FUNC_IOMUX_CVI, pad_cvi70,
				     reg_pad_sc_vccen_mux_sel, 2);
		CTOP_CTRL_O22Ax_WrFL(FUNC_IOMUX_CVI, pad_cvi70);
	}
#endif
#ifdef INCLUDE_E60_CHIP_KDRV
	else if (chip == LX_CHIP_E60) {

		// TODO: CHECK
		CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_FMS, crg_fms014);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_FMS, crg_fms014,
				     reg_pad_sc_clk_out_mux_sel, 3); // 2:sc_clk_out, 3:sc_ext_clk
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_FMS, crg_fms014,
				     reg_pad_sc_data_mux_sel, 2);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_FMS, crg_fms014,
				     reg_pad_sc_rst_mux_sel, 2);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_FMS, crg_fms014,
				     reg_pad_sc_vcc_sel_mux_sel, 2);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_FMS, crg_fms014,
				     reg_pad_sc_vccen_mux_sel, 2);
		CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_FMS, crg_fms014);
	}
#endif
#ifdef INCLUDE_O20_CHIP_KDRV
	else if (chip == LX_CHIP_O20) {
		// need to confirm !
		CTOP_CTRL_O20Ax_RdFL(CTOP_ND0, enable01);
		CTOP_CTRL_O20Ax_Wr01(CTOP_ND0, enable01, reg_sc_clk_sel, 1);/* SC_EXT_CLK select */
		CTOP_CTRL_O20Ax_Wr01(CTOP_ND0, enable01, reg_jtag0_disable, 1);
		CTOP_CTRL_O20Ax_WrFL(CTOP_ND0, enable01);

		CTOP_CTRL_O20Ax_RdFL(CTOP_FME1, iomux_disable01);
		CTOP_CTRL_O20Ax_Wr01(CTOP_FME1, iomux_disable01,
				     reg_jtag2_disable, 1);
		CTOP_CTRL_O20Ax_WrFL(CTOP_FME1, iomux_disable01);
	}
#endif
#ifdef INCLUDE_M19_CHIP_KDRV
	else if (chip == LX_CHIP_M19) {
		CTOP_CTRL_M19Ax_RdFL(CTOP_AUD, ctop_aud_r17);
		CTOP_CTRL_M19Ax_Wr01(CTOP_AUD, ctop_aud_r17, reg_sc_clk_sel, 1);
		CTOP_CTRL_M19Ax_WrFL(CTOP_AUD, ctop_aud_r17);

		CTOP_CTRL_M19Ax_RdFL(CTOP_AUD, ctop_aud_r20);
		CTOP_CTRL_M19Ax_Wr01(CTOP_AUD, ctop_aud_r20, reg_jtag2_disable,
				     1);
		CTOP_CTRL_M19Ax_WrFL(CTOP_AUD, ctop_aud_r20);

		CTOP_CTRL_M19Ax_RdFL(CTOP_FMS, ctop_fms_r06);
		CTOP_CTRL_M19Ax_Wr01(CTOP_FMS, ctop_fms_r06, reg_jtag0_disable,
				     1);
		CTOP_CTRL_M19Ax_WrFL(CTOP_FMS, ctop_fms_r06);
		/* i_sdio_en is spec out. confirmed from byeongkuk.kim */
	}
#endif
#ifdef INCLUDE_O18_CHIP_KDRV
	else if (chip == LX_CHIP_O18) {
		CTOP_CTRL_O18A0_RdFL(CTOP_ME1, ctr00);
		CTOP_CTRL_O18A0_Wr01(CTOP_ME1, ctr00, i_sc_clk_sel, 1);
		CTOP_CTRL_O18A0_Wr01(CTOP_ME1, ctr00, jtag0_disable, 1);
		CTOP_CTRL_O18A0_Wr01(CTOP_ME1, ctr00, i_sdio_en, 0);
		CTOP_CTRL_O18A0_WrFL(CTOP_ME1, ctr00);
	}
#endif
	else {
		panic("Not supported chip!!![0x%x]\n", chip);
	}
}

/* to support 3 tuner */
void sci_ctop_external_inputmode(void)
{
	u32 chip = lx_chip();
	if (0) {
	}
#ifdef INCLUDE_O22_CHIP_KDRV
	else if (chip == LX_CHIP_O22) {
	}
#endif
#ifdef INCLUDE_E60_CHIP_KDRV
	else if (chip == LX_CHIP_E60) {
	}
#endif
#ifdef INCLUDE_O20_CHIP_KDRV
	else if (chip == LX_CHIP_O20) {
	}
#endif
#ifdef INCLUDE_M19_CHIP_KDRV
	else if (chip == LX_CHIP_M19) {
		/* M19 doesn't support 3tuner */
	}
#endif
#ifdef INCLUDE_O18_CHIP_KDRV
	else if (chip == LX_CHIP_O18) {
		CTOP_CTRL_O18A0_RdFL(CTRL_TIV, crg_tiv06);
		CTOP_CTRL_O18A0_Wr01(CTRL_TIV, crg_tiv06, j3_tuner_clk_sel, 1);
		CTOP_CTRL_O18A0_Wr01(CTRL_TIV, crg_tiv06, j3_tuner_int_sel, 1);
		CTOP_CTRL_O18A0_Wr01(CTRL_TIV, crg_tiv06, j3_tuner_sop_sel, 1);
		CTOP_CTRL_O18A0_Wr01(CTRL_TIV, crg_tiv06, j3_tuner_data_sel, 1);
		CTOP_CTRL_O18A0_WrFL(CTRL_TIV, crg_tiv06);
	}
#endif
	else {
		panic("Not supported chip!!![0x%x]\n", chip);
	}
}

void sci_ctop_set_clock(void)
{
	u32 chip = lx_chip();

	log_noti("%s", __func__);

	if (0) {
	}
#ifdef INCLUDE_O22_CHIP_KDRV
	else if (chip == LX_CHIP_O22) {
		CTOP_CTRL_O22Ax_RdFL(BND_CTRL_BMC, bnd_bmc_r33);
		CTOP_CTRL_O22Ax_Wr01(BND_CTRL_BMC, bnd_bmc_r33,
				     reg_sc_ext_sel, 0);
		CTOP_CTRL_O22Ax_Wr01(BND_CTRL_BMC, bnd_bmc_r33,
				     reg_f27_18_sel, 0);
		CTOP_CTRL_O22Ax_Wr01(BND_CTRL_BMC, bnd_bmc_r33,
				     reg_f50_sel, 0);
		CTOP_CTRL_O22Ax_Wr01(BND_CTRL_BMC, bnd_bmc_r33,
				     reg_f200_sel, 1);
		CTOP_CTRL_O22Ax_WrFL(BND_CTRL_BMC, bnd_bmc_r33);
		clock = 4000;
	}
#endif
#ifdef INCLUDE_E60_CHIP_KDRV
	else if (chip == LX_CHIP_E60) {
		// TODO: FIXME
		CTOP_CTRL_E60Ax_RdFL(CTOP_SYN_DBB, dbb_syn_control1);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_DBB, dbb_syn_control1,
				     reg_sc_ext_sel, 0);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_DBB, dbb_syn_control1,
				     reg_f27_18_sel, 0);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_DBB, dbb_syn_control1,
				     reg_f50_sel, 0);
		CTOP_CTRL_E60Ax_Wr01(CTOP_SYN_DBB, dbb_syn_control1,
				     reg_f200_sel, 1);
		CTOP_CTRL_E60Ax_WrFL(CTOP_SYN_DBB, dbb_syn_control1);

		clock = 4000;
	}
#endif
#ifdef INCLUDE_O20_CHIP_KDRV
	else if (chip == LX_CHIP_O20) {
		CTOP_CTRL_O20Ax_RdFL(CTOP_LBM, crg_top04);
		CTOP_CTRL_O20Ax_Wr01(CTOP_LBM, crg_top04, f24_sel, 0);	/* 0:50MHz clock source selection*/
		CTOP_CTRL_O20Ax_Wr01(CTOP_LBM, crg_top04, f27_18_sel, 0); /* use when f24_sel=1 */
		CTOP_CTRL_O20Ax_Wr01(CTOP_LBM, crg_top04, sc_ext_sel, 3); /* 1/12 of original */
		CTOP_CTRL_O20Ax_WrFL(CTOP_LBM, crg_top04);

		clock = 4167;	/* 50000/12 */
	}
#endif
#ifdef INCLUDE_M19_CHIP_KDRV
	else if (chip == LX_CHIP_M19) {
		CTOP_CTRL_M19Ax_RdFL(CTOP_GFX, ctop_gfx_r16);
		CTOP_CTRL_M19Ax_Wr01(CTOP_GFX, ctop_gfx_r16, f27_18_sel, 0);
		CTOP_CTRL_M19Ax_Wr01(CTOP_GFX, ctop_gfx_r16, f24_sel, 0);
		CTOP_CTRL_M19Ax_Wr01(CTOP_GFX, ctop_gfx_r16, sc_ext_sel, 3);
		CTOP_CTRL_M19Ax_WrFL(CTOP_GFX, ctop_gfx_r16);

		clock = 4000;
	}
#endif
#ifdef INCLUDE_O18_CHIP_KDRV
	else if (chip == LX_CHIP_O18) {
		CTOP_CTRL_O18A0_RdFL(CTOP_TIVG, ctr03);
		CTOP_CTRL_O18A0_Wr01(CTOP_TIVG, ctr03, f27_18_sel, 0);
		CTOP_CTRL_O18A0_Wr01(CTOP_TIVG, ctr03, f24_sel, 0);
		CTOP_CTRL_O18A0_Wr01(CTOP_TIVG, ctr03, sc_ext_sel, 3);
		CTOP_CTRL_O18A0_WrFL(CTOP_TIVG, ctr03);

		clock = 4000;
	}
#endif
	else {
		panic("Not supported chip!!![0x%x]\n", chip);
	}
}
