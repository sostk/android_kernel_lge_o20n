/*
    SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
    Copyright(c) 2019 by LG Electronics Inc.

    This program is free software; you can redistribute it and/or
    modify it under the terms of the GNU General Public License
    version 2 as published by the Free Software Foundation.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
    GNU General Public License for more details.
*/



/** @file
 *
 *  driver interface header for Mixed IP device. ( used only within kdriver )
 *  Mixed IP device will teach you how to make device driver with new platform.
 *
 *  @author     Jong-Sang Oh(jongsang.oh@lge.com)
 *  @version    1.0
 *  @date       2019.04.16
 *  note        Additional information.
 *
 *  @addtogroup lg1152_adec
 *  @{
 */

/*----------------------------------------------------------------------------------------
    Control Constants
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    File Inclusions
----------------------------------------------------------------------------------------*/
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/delay.h>
#include <linux/timer.h>
#include <asm/uaccess.h>
#include <asm/io.h>
#include "os_util.h"            //for alloc functions

#include "audio_cfg.h"
#include "audio_kapi.h"
#include "audio_drv.h"
#include "audio_drv_master.h"
#include "audio_imc_func.h"

#include "debug_util.h"
#include "audio_drv_hal_mixedIP.h"
#include "audio_drv_hal.h"
#include "hdmi_kapi.h"

#include "log.h"

logm_define (aud_mip, log_level_noti);
#define trace(fmt,args...)  logm_trace(aud_mip,fmt,##args)
#define debug(fmt,args...)  logm_debug(aud_mip,fmt,##args)
#define info(fmt,args...)   logm_info(aud_mip,fmt,##args)
#define noti(fmt,args...)   logm_noti(aud_mip,fmt,##args)
#define error(fmt,args...)  logm_error(aud_mip,fmt,##args)

/*----------------------------------------------------------------------------------------
    Constant Definitions
----------------------------------------------------------------------------------------*/
//define MUTE On/Off debug print
//#define ENABLE_MUTE_DEBUG

//450Mhz
/* define O20A0 DTO_A Clock Normal Value. */
#define O20A0_DTO_A_CLOCK_48KHZ             0x0DFB23B0
#define O20A0_DTO_A_CLOCK_44_1KHZ           0x0CD85597
#define O20A0_DTO_A_CLOCK_32KHZ             0x095217CB

/* define O20A0 DTO_A Clock Step Value. */
#define O20A0_DTO_A_CLOCK_STEP_48KHZ        0x1317
#define O20A0_DTO_A_CLOCK_STEP_44_1KHZ      0x1317
#define O20A0_DTO_A_CLOCK_STEP_32KHZ        0x1317

#define O20A0_FRPLL_CLOCK           0x2A1907
#define O20A0_FRPLL_CLOCK_STEP      80
#define O20A0_APLL_CLOCK            0x2A1907
#define O20A0_APLL_CLOCK_STEP       80

/*----------------------------------------------------------------------------------------
    Macro Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    Type Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    External Function Prototype Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    External Variables
----------------------------------------------------------------------------------------*/
//ADEC KDRV Structure
extern LX_AUD_KDRV_T g_AudKdrv;

/*----------------------------------------------------------------------------------------
    global Variables
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
    Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/
#define EARC_I2C_REG_BASE           0xC91E0000
#define EARC_I2C_REG_SIZE           0x1000
#define EARC_LINK_REG_BASE          0xC9114000
#define EARC_LINK_REG_SIZE          0x1000
#define EARC_INT_REG_BASE           0xC9115300
#define EARC_INT_REG_SIZE           0x1000
#define EARC_PHY_REG_BASE           0xC331A000
#define EARC_PHY_REG_SIZE           0x1000

static volatile UINT32 *earc_i2c_reg;
static volatile UINT32 *earc_link_reg;
static volatile UINT32 *earc_int_reg;
static volatile UINT32 *earc_phy_reg;

#define EARC_I2C_RD(offset)             *(volatile UINT32 *)((void *)earc_i2c_reg + offset)
#define EARC_I2C_WR(offset,value)       EARC_I2C_RD(offset) = (value)
#define EARC_LINK_RD(offset)             *(volatile UINT32 *)((void *)earc_link_reg + offset)
#define EARC_LINK_WR(offset,value)       EARC_LINK_RD(offset) = (value)
#define EARC_INT_RD(offset)             *(volatile UINT32 *)((void *)earc_int_reg + offset)
#define EARC_INT_WR(offset,value)       EARC_INT_RD(offset) = (value)
#define EARC_PHY_RD(offset)              *(volatile UINT32 *)((void *)earc_phy_reg + offset)
#define EARC_PHY_WR(offset,value)        EARC_PHY_RD(offset) = (value)

/*----------------------------------------------------------------------------------------
    Static Variables
----------------------------------------------------------------------------------------*/
//Current ADEC Clock Source Setting
static LX_AUD_CLOCK_SRC_T gAdecClockSource_O20A0 = LX_AUD_CLOCK_UNKNOWN;

//Current SRC Input Sampling Frequency Setting
static LX_AUD_SAMPLING_FREQ_T gAdecSrcFreq_O20A0 = LX_AUD_SAMPLING_FREQ_NONE;

//Current Speaker Sampling Frequency Setting
static LX_AUD_SAMPLING_FREQ_T gAdecSpeakerFreq_O20A0 = LX_AUD_SAMPLING_FREQ_NONE;
//Current SPDIF Sampling Frequency Setting
static LX_AUD_SAMPLING_FREQ_T gAdecSpdifFreq_O20A0 = LX_AUD_SAMPLING_FREQ_NONE;

//Current ARC Sampling Frequency Setting
static LX_AUD_SAMPLING_FREQ_T gAdecArcFreq_O20A0 = LX_AUD_SAMPLING_FREQ_NONE;

//Current Speaker DTO Rate Setting
static UINT32 gAdecSpeakerDtoRate_O20A0 = DTO_A_CLOCK_UNKNOWN;

//Current SPDIF DTO Rate Setting
static UINT32 gAdecSpdifDtoRate_O20A0 = DTO_A_CLOCK_UNKNOWN;

//Current ARC DTO Rate Setting
static UINT32 gAdecArcDtoRate_O20A0 = DTO_A_CLOCK_UNKNOWN;

//Current ADEC SPDIF Output Type
static LX_AUD_MASTER_SPDIF_OUTPUT_T gAdecSpdifOutput_O20A0 = LX_AUD_MASTER_SPDIF_PCM;

static BOOLEAN gAudMixedIpEarcOnOff = FALSE;
static UINT32 gEarcIec958csd0 = 0x00000000;
static UINT32 gEarcIec958csd1 = 0x00000000;
static UINT32 gEarcIec958csd4 = 0x00000000;
static UINT32 gEarcDmacConfig0 = 0x00008010;    // I2S 24bits, SPDIF IF(up to 8 ch)
static UINT32 gEarcDmacConfig1 = 0x00010001;    // phy differential driver enable, phy biphase clock enable
static UINT32 gEarcPllBpClk = 0x60;
static UINT32 gEarcOutputFormat = 0;
static UINT32 gEarcOutputSamplingFreq = 48000;
static UINT32 gEarcChannel = 2;
static UINT32 gEarcAcmod = 2;

static int audio_compressed_layout = 0; // 0:compressed layout A, 1:compressed layout B
module_param (audio_compressed_layout, int, 0644);

/*========================================================================================
    Implementation Group
========================================================================================*/
int MIXED_IP_AUDIO_IoremapRegisters (void)
{
    earc_i2c_reg = (volatile UINT32 *) ioremap (EARC_I2C_REG_BASE, EARC_I2C_REG_SIZE);
    if (!earc_i2c_reg)
    {
        error ("earc_i2c_reg is not ioremaped.\n");
        return -EIO;
    }

    earc_link_reg = (volatile UINT32 *) ioremap (EARC_LINK_REG_BASE, EARC_LINK_REG_SIZE);
    if (!earc_link_reg)
    {
        error ("earc_link_reg is not ioremaped.\n");
        return -EIO;
    }

    earc_int_reg = (volatile UINT32 *) ioremap (EARC_INT_REG_BASE, EARC_INT_REG_SIZE);
    if (!earc_int_reg)
    {
        error ("earc_int_reg is not ioremaped.\n");
        return -EIO;
    }

    earc_phy_reg = (volatile UINT32 *) ioremap (EARC_PHY_REG_BASE, EARC_PHY_REG_SIZE);
    if (!earc_phy_reg)
    {
        error ("earc_phy_reg is not ioremaped.\n");
        return -EIO;
    }

    AUD_KDRV_INFO ("Ioremap is complete for Registers.\n");
    return 0;
}

/**
 * Initializes the clock and reset module register value.
 * @see ADEC_Init
*/
int MIXED_IP_AUDIO_InitClockRegisters (void)
{
    //Initialize clock registers.
    //clock setting for E-ARC block
    /*-----------------------------------------------------------------------------------------
        0xC34E_085C    frpll23 ''
    -----------------------------------------------------------------------------------------*/
    // reg_frpll_earc_pdb is not working, have to use frpll_earc_pdb_ctrl.
    CTOP_CTRL_O20Ax_RdFL (CTOP_LBM, crg_top00);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_LBM, crg_top00, frpll_earc_pdb_ctrl, 0);
    CTOP_CTRL_O20Ax_WrFL (CTOP_LBM, crg_top00);

    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, frpll23);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll23, reg_frpll_earc_out_div, 0x1FF);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll23, reg_frpll_earc_icp, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll23, reg_frpll_earc_fin_sel, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll23, reg_frpll_earc_dsm_limit, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll23, reg_frpll_earc_auto_freq, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll23, reg_frpll_earc_dsmon, 0x1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll23, reg_frpll_earc_pdb, 0x0);  //Analog & Digital power down
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll23, reg_frpll_earc_divint, 0x3E);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll23, reg_frpll_earc_wakeup_bypass, 0x1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll23, reg_frpll_earc_fout2_en, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll23, reg_frpll_earc_lpf_on, 0x1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll23, reg_frpll_earc_in_divsel, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll23, reg_frpll_earc_divider_update, 0x0);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, frpll23);

    /*-----------------------------------------------------------------------------------------
        0xC34E_0860    frpll24 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, frpll24);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll24, reg_frpll_earc_fcw, 0xCAAB8A);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll24, reg_frpll_earc_m, 0x1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll24, reg_frpll_earc_syncon, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll24, reg_frpll_earc_fout_en, 0x1);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, frpll24);

    /*-----------------------------------------------------------------------------------------
        0xC34E_0864    frpll25 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, frpll25);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll25, reg_frpll_earc_icp_g, 0x1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll25, reg_frpll_earc_in_divrstb, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll25, reg_frpll_earc_a, 0x3F);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll25, reg_frpll_earc_frequp, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll25, reg_frpll_earc_lock, 0x0);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, frpll25);

    //clock setting for APLL block
    /*-----------------------------------------------------------------------------------------
        0xC34E_0868    frpll26 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, frpll26);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll26, reg_frpll_aud_out_div, 0x104);     //divde 8 : 0x41, divde 16 : 0x104
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll26, reg_frpll_aud_icp, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll26, reg_frpll_aud_fin_sel, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll26, reg_frpll_aud_dsm_limit, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll26, reg_frpll_aud_auto_freq, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll26, reg_frpll_aud_dsmon, 0x1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll26, reg_frpll_aud_pdb, 0x0);   //Analog & Digital power down
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll26, reg_frpll_aud_divint, 0x3B);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll26, reg_frpll_aud_wakeup_bypass, 0x1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll26, reg_frpll_aud_fout2_en, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll26, reg_frpll_aud_lpf_on, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll26, reg_frpll_aud_in_divsel, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll26, reg_frpll_aud_divider_update, 0x0);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, frpll26);

    /*-----------------------------------------------------------------------------------------
        0xC34E_086C    frpll27 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, frpll27);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll27, reg_frpll_aud_fcw, 0x2A1907);      //12.288Mhz
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll27, reg_frpll_aud_m, 0x1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll27, reg_frpll_aud_syncon, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll27, reg_frpll_aud_fout_en, 0x1);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, frpll27);

    /*-----------------------------------------------------------------------------------------
        0xC34E_0870    frpll28 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, frpll28);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll28, reg_frpll_aud_icp_g, 0x1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll28, reg_frpll_aud_in_divrstb, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll28, reg_frpll_aud_a, 0x3F);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll28, reg_frpll_aud_frequp, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll28, reg_frpll_aud_lock, 0x0);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, frpll28);

    //clock DCO value setting for aad/btsc block
    /*-----------------------------------------------------------------------------------------
        0xC34E_0814    admd_mip5 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, admd_mip5);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip5, reg_admd_a_decm, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip5, reg_admd_apll_frequp, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip5, reg_admd_a_sel_clkinv, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip5, reg_admd_apll_lpf_on, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip5, reg_admd_a_bias_pdb, 0x0);       //AAD ADC BIAS power down (0: power down, 1: power on)
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip5, reg_admd_apll_outsel, 0x1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip5, reg_admd_a_pdb, 0x0);    //AAD ADC  power down (0: power down, 1: power on)
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip5, reg_admd_apll_icp_g, 0x1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip5, reg_admd_a_adc_refsel, 0x1);     //AAD ADC reference voltage selection to 1.2V (b0 -> b1)(2019.07.23), dooyeoun.kim
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip5, reg_admd_apll_autofreq, 0x1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip5, reg_admd_a_gc, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip5, reg_admd_apll_icp, 0x1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip5, reg_admd_a_adc_icon, 0x4);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip5, reg_admd_a_sel_sif, 0x1);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, admd_mip5);

    /*-----------------------------------------------------------------------------------------
        0xC34E_0818    admd_mip6 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, admd_mip6);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip6, reg_admd_apll_od_en, 0x1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip6, reg_admd_dpll_wakebypass, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip6, reg_admd_apll_lockf, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip6, reg_admd_apll_cken, 0x7);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip6, reg_admd_apll_insel, 0x1);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, admd_mip6);

    /*-----------------------------------------------------------------------------------------
        0xC34E_081C    admd_mip7 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, admd_mip7);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip7, reg_admd_apll_syncon, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip7, reg_admd_apll_lockc, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip7, reg_admd_apll_divint, 0x180);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip7, reg_admd_apll_odpost, 0x23);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, admd_mip7);

    /*-----------------------------------------------------------------------------------------
        0xC34E_0820    admd_mip8 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, admd_mip8);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip8, reg_admd_apll_pdb, 0x0); //AAD PLL power down (0: power down, 1: power on)
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip8, reg_admd_apll_m, 0x19);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, admd_mip8);

    /*-----------------------------------------------------------------------------------------
        0xC34E_0824    admd_mip9 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, admd_mip9);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip9, reg_admd_apll_odpre, 0x19);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, admd_mip9);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    //clock resetting for e-ARC/APLL/AAD_AFE block
    CTOP_CTRL_O20Ax_RdFL (CTOP_LBM, crg_top00);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_LBM, crg_top00, frpll_earc_pdb_ctrl, 1);
    CTOP_CTRL_O20Ax_WrFL (CTOP_LBM, crg_top00);

    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, frpll23);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll23, reg_frpll_earc_pdb, 0x1);  //Analog & Digital power down
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, frpll23);

    //delay 200ns before set syncon 1.
    udelay (MIXEDIP_RESET_DELAY_100US);

    // not to set pdb, set syncon 1.
    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, frpll24);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll24, reg_frpll_earc_syncon, 0x1);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, frpll24);

    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, frpll26);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll26, reg_frpll_aud_pdb, 0x1);   //Analog & Digital power down
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, frpll26);

    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, frpll23);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll23, reg_frpll_earc_divider_update, 0x1);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, frpll23);

    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, admd_mip5);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip5, reg_admd_a_bias_pdb, 0x1);       //AAD ADC BIAS power down (0: power down, 1: power on)
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip5, reg_admd_a_pdb, 0x1);    //AAD ADC  power down (0: power down, 1: power on)
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, admd_mip5);

    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, admd_mip8);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, admd_mip8, reg_admd_apll_pdb, 0x1); //AAD PLL power down (0: power down, 1: power on)
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, admd_mip8);

    //Setting Audio Clock Mux
    //Read clock mux reg.
    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc10);
    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc13);
    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc14);
    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc15);

    // Use A-PLL clock
    // AClk Mux : 0:AAD-PLL, 1:Audio-PLL, 2:HDMI0,    3:HDMI1 ,  4:HDMI2,  5:HDMI3,  6:HDMI4,
    //            7:A-DTO1,  8:A-DTO2,    9:A-DTO3,   10:A-DTO4,
    // AClk Div : 000:Bypass,100:1/2      101: 1/4, 110: 1/8, 111: 1/2   (100(bit2):Divide Enable)

    //audioclk_out : SPK
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc10, aclk_mux1_src, 0);        // 0:AAD-PLL
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc10, aclk_mux1_div, 0 + 4);    // 0:1/2, 4 : Enable

    //ADC : MixedIP
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc10, aclk_mux2_src, 1);        // 1:Audio-PLL
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc10, aclk_mux2_div, 0);        // 0:bypass

    //SPK(fs20clk)
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc10, aclk_mux3_src, 8);        // 8:A-DTO(A-DTO2)
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc10, aclk_mux3_div, 0 + 4);    // 0:1/2, 4 : Enable

    //SPDIF(fs21clk)
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc10, aclk_mux4_src, 7);        // 7:A-DTO(A-DTO1)
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc10, aclk_mux4_div, 0 + 4);    // 0:1/2, 4 : Enable

    //HP(fs25clk)
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc13, aclk_mux7_src, 8);        // 8:A-DTO(A-DTO2)
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc13, aclk_mux7_div, 0 + 4);    // 0:1/2, 4 : Enable

    //audioclk_out_sub : HP
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc13, aclk_mux8_src, 1);        // 1:A-PLL
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc13, aclk_mux8_div, 0 + 4);    // 0:1/2, 4 : Enable

    //DAC0(HP) : MixedIP
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc14, aclk_mux9_src, 8);        // 1:A-DTO(A-DTO2)
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc14, aclk_mux9_div, 0);        // 0:bypass

    //?? audclk_out_sub : HP(swrst_audclk_out2)
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc14, aclk_mux11_src, 0);       // 0:AAD-PLL
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc14, aclk_mux11_div, 0 + 4);   // 0:1/2, 4 : Enable

    //?? audclk_out : SPK (swrst_audclk_out_sub2)
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc14, aclk_mux12_src, 0);       // 0:AAD-PLL
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc14, aclk_mux12_div, 0 + 4);   // 0:1/2, 4 : Enable

    //ARC(fs22clk)
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc15, aclk_mux13_src, 9);       // 8:A-DTO(A-DTO3)
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc15, aclk_mux13_div, 0 + 4);   // 0:1/2, 4 : Enable

    //ARC(fs26clk)
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc15, aclk_mux14_src, 9);       // 9:A-DTO(A-DTO3)
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc15, aclk_mux14_div, 0 + 0);   // 0:1/2, 4 : Enable

    //Write clock mux reg.
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc10);
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc13);
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc14);
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc15);

    //Setting A-DTO 1 clock for CTOP Control.
    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc04);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc04, reg_adto1_add_value, O20A0_DTO_A_CLOCK_48KHZ);
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc04);

    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc05);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc05, reg_adto1_err_value, 0x0);
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc05);

    //Setting A-DTO 2 clock for CTOP Control.
    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc06);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc06, reg_adto2_add_value, O20A0_DTO_A_CLOCK_48KHZ);
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc06);

    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc07);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc07, reg_adto2_err_value, 0x0);
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc07);

    //Setting A-DTO 3 clock for CTOP Control.
    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc08);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc08, reg_adto3_add_value, O20A0_DTO_A_CLOCK_48KHZ);
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc08);

    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc09);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc09, reg_adto3_err_value, 0x0);
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc09);

    //Enable D-DTO clock for CTOP Control for toggle.
    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc18);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc18, sync_update_adto1, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc18, sync_update_adto2, 0x0);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc18, sync_update_adto3, 0x0);
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc18);

    //Enable D-DTO clock for CTOP Control for toggle.
    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc18);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc18, sync_update_adto1, 0x1);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc18, sync_update_adto2, 0x1);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc18, sync_update_adto3, 0x1);
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc18);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    //SW reset setting for mixed-IP block
    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc01);
    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc02);

    //Reset Audio Input Clcok.
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc01, swrst_auad, 0);

    //Reset AAD Input Clcok.
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_fs00, 0);

    //Reset Audio OUT2 Input Clcok.
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_audclk_out2, 0);

    //Reset ADC/A-DTO Input Clcok.
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_audclk_out_sub2, 0);        //SPK sub I2S clock
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_adto4, 1);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_adto3, 0);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_adto2, 0);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_adto1, 0);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_aclk_mux2, 0);

    //SW reset setting for Audio Clock block
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_audclk_out, 0);     //D-AMP I2S clock
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_aud_fs20clk, 0);    //SPK I2S clock
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_aud_fs21clk, 0);    //SPDIF clock
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_aud_fs22clk, 0);    //ARC clock
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_aud_fs23clk, 0);    //SRC 0 clock
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_aud_fs24clk, 0);    //SRC 1 clock
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_aud_fs25clk, 0);    //HP I2S clock
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_aud_fs26clk, 0);    //HP I2S clock
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_audclk_out_sub, 0); //HP DAC0 sub I2S clock
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_auda_f256fs_clk0, 0);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_f256fs_src, 0);     //0 : Normal, 1 : Soft_reset(AAD PLL클럭으로 부터 1/6 분주 클럭의 reset)

    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc01);
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc02);

    // LNE
    if (lx_chip_rev () < LX_CHIP_REV (O20, B0))
    {
        //LNE Clock change 480MHz: only O20 A0
        CTOP_CTRL_O20Ax_RdFL (ATG_SYN, crg_aud02);
        CTOP_CTRL_O20Ax_Wr01 (ATG_SYN, crg_aud02, reg_aud__aud_lne_axiclk_sel, 0x2);
        CTOP_CTRL_O20Ax_WrFL (ATG_SYN, crg_aud02);

        CTOP_CTRL_O20Ax_RdFL (ATG_SYN, crg_aud03);
        CTOP_CTRL_O20Ax_Wr01 (ATG_SYN, crg_aud03, reg_aud__aud_lneclk_sel, 0x2);
        CTOP_CTRL_O20Ax_WrFL (ATG_SYN, crg_aud03);
    }

    //Use A-DTO clock
#if 0                           //write direct value.
    static unsigned int *gMapped_address;       //For REG Access

#define REG_WRITE(address, data)   \
        gMapped_address=(UINT32 *)ioremap(address, sizeof(UINT32));\
    do{\
        if(gMapped_address == NULL) break;\
        *gMapped_address = data;\
        iounmap((void *)gMapped_address);\
    }while(0);\

#define REG_READ(address, data)   \
        gMapped_address = (UINT32 *)ioremap(address, sizeof(UINT32));\
    do{\
        if(gMapped_address == NULL) {data = 0; break;}\
        data = (unsigned int)*gMapped_address;\
        iounmap((void *)gMapped_address);\
    }while(0);\


    REG_WRITE (0xC9105068, 0x0FBA8826); // adto1 12.288MHz

    REG_WRITE (0xC9105090, 0x00000001); // adto1 update assert
    REG_WRITE (0xC9105090, 0x00000000); // adto1 update de-assert
    REG_WRITE (0xC9105094, 0x00000000); // adto_clk <- adto1_clk
    REG_WRITE (0xC910509C, 0x00000000); // hdmi_clk <- hdmi0_clk
    REG_WRITE (0xC910503C, 0x00000005); // fs20clk  <- 256Fs x1/4

    REG_WRITE (0xC9105040, 0x00000005); // fs21clk <- 256Fs x1/4
    REG_WRITE (0xC9105064, 0x00000005); // fs22clk <- 256Fs x1/4
    REG_WRITE (0xC9105044, 0x00000005); // fs23clk <- 256Fs x1/4
    REG_WRITE (0xC9105048, 0x00000005); // fs24clk <- 256Fs x1/4
    REG_WRITE (0xC910504C, 0x00000005); // fs25clk <- 256Fs x1/4

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    REG_WRITE (0xC910501C, 0x00000000); // auad swreset
    REG_WRITE (0xC9105020, 0x0000001E); // fs00 swreset
    REG_WRITE (0xC910502C, 0x00000000); // swreset fs20clk ~ fs25clk, audclk_out, audclk_out_sub

    AUD_KDRV_ERROR ("MIXED_IP_AUDIO_InitClockRegisters : A-DTO!!!\n");
#endif ////Use A-DTO clock

    // fix QEVENTTWEN-22666 HT-E6750W audio output late 30 ~ 60 sec. 0xc930e4a4의 [24,20,16,12] bit
    CTOP_CTRL_O20Ax_RdFL (CTOP_FMS, ioctrl_21);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_FMS, ioctrl_21, reg_pad_iec958out__ds0, 0x0);    // 0x1 24
    CTOP_CTRL_O20Ax_Wr01 (CTOP_FMS, ioctrl_21, reg_pad_iec958out__ds1, 0x1);    // 0x0 20
    CTOP_CTRL_O20Ax_Wr01 (CTOP_FMS, ioctrl_21, reg_pad_iec958out__ds2, 0x0);    // 0x0 16
    CTOP_CTRL_O20Ax_Wr01 (CTOP_FMS, ioctrl_21, reg_pad_iec958out__ds3, 0x1);    // 0x0 12
    CTOP_CTRL_O20Ax_WrFL (CTOP_FMS, ioctrl_21);

    {
        uint32_t earc_i2c_reset = 0;
        uint32_t earc_user_pdb = 0;

        // PHY i2c ON
        earc_i2c_reset = EARC_I2C_RD (0x34);
        if ((earc_i2c_reset & 0x00000111) != 0x00000111)
        {
            //EARC_I2C_WR (0x34, 0x00000000);     // i2c reset 0
            EARC_I2C_WR (0x34, 0x00000111);     // i2c reset 1

            info ("earc_i2c_reset : %x\n", earc_i2c_reset);
        }

        earc_user_pdb = EARC_PHY_RD (0x004);
        if (earc_user_pdb != 0x11)
        {
            EARC_PHY_WR (0x004, 0x00);  // USER_PDB, USER_APHY_DMAC_DRV_8PHASE_EN
            EARC_PHY_WR (0x004, 0x11);  // USER_PDB, USER_APHY_DMAC_DRV_8PHASE_EN

            info ("earc_user_pdb : %x\n", earc_user_pdb);
        }

        EARC_PHY_WR (0x038, 0x2f);      // USER_AUD_SPDIF_DATA_SEL(1:aoc 2:extern) USER_AUD_EXTERN_SPDIF_DATA_CTRL
        EARC_PHY_WR (0x03C, 0x2f);      // USER_AUD_I2S_DATA_SEL(1:aoc 2:extern) USER_AUD_EXTERN_I2S_DATA_CTRL
    }


    AUD_KDRV_MIP_DEBUG ("MIXED_IP_AUDIO_InitClockRegisters\n");
    return RET_OK;
}

/**
 * Resets the clock register value.
 * @see ADEC_Init
*/
int MIXED_IP_AUDIO_ResetClockRegisters (void)
{
    return RET_OK;
}

/**
 * Resets the AAD clock register value.
 * @see ADEC_Init
*/
int MIXED_IP_AUDIO_ResetAADClockRegisters (void)
{
    return RET_OK;
}

/**
 * Initializes the Mixed IP ADC, MIC ADC, DAC and HP module register value.
 * @see ADEC_DRV_InitModule
*/
int MIXED_IP_AUDIO_SetClockSource (LX_AUD_SAMPLING_FREQ_T ui32SrcFreq,
    LX_AUD_CLOCK_SRC_T ui8AdecClockSrc, LX_AUD_MASTER_SPDIF_OUTPUT_T spdifOutput)
{
    g_setClockSrc = ui8AdecClockSrc;

    (void) MIXED_IP_AUDIO_SetSpeakerSamplingFreq (g_setSpeakerFreq, DTO_A_CLOCK_CENTER_TAP_VALUE);
    (void) MIXED_IP_AUDIO_SetDTOIntSrc (LX_AUD_MASTER_OUTPUT_SPEAKER, ui8AdecClockSrc, spdifOutput);

    (void) MIXED_IP_AUDIO_SetSPDIFSamplingFreq (g_setSpdifFreq, DTO_A_CLOCK_CENTER_TAP_VALUE);
    (void) MIXED_IP_AUDIO_SetDTOIntSrc (LX_AUD_MASTER_OUTPUT_SPDIF, ui8AdecClockSrc, spdifOutput);

    (void) MIXED_IP_AUDIO_SetARCSamplingFreq (g_setArcFreq, DTO_A_CLOCK_CENTER_TAP_VALUE);
    (void) MIXED_IP_AUDIO_SetDTOIntSrc (LX_AUD_MASTER_OUTPUT_ARC, ui8AdecClockSrc, spdifOutput);

    //Save current SRC frequency
    gAdecSrcFreq_O20A0 = ui32SrcFreq;

    //Save current clock source
    gAdecClockSource_O20A0 = ui8AdecClockSrc;

    //Save current SPDIF Output
    gAdecSpdifOutput_O20A0 = spdifOutput;

    AUD_KDRV_MIP_DEBUG ("MIXED_IP_AUDIO_SetClockSource : %d\n", ui8AdecClockSrc);
    return RET_OK;
}

/**
 * Sets a PCM Clock frequency and Rate to sync with SPEAKER clock for SPEAKER output.
 * @see ADEC_DRV_InitModule
*/
int MIXED_IP_AUDIO_SetSpeakerSamplingFreq (LX_AUD_SAMPLING_FREQ_T ui32SamplingFreq,
    UINT32 ui32DtoRate)
{
    UINT32 dtoClockValue;

    /* Check a DTO_A Tap Max. and Min Value. */
    if (ui32DtoRate >= DTO_A_CLOCK_MAX_TAP_VALUE)
    {
        ui32DtoRate = DTO_A_CLOCK_MAX_TAP_VALUE;
    }
    else if (ui32DtoRate >= DTO_A_TABLE_HIGH_TO_LOW_VALUE)
    {
        /* Check a previous value to decrease speedly. */
        if (ui32DtoRate < gAdecSpeakerDtoRate_O20A0)
        {
            ui32DtoRate -= DTO_A_CLOCK_HIGH_TAP_VALUE;
            AUD_KDRV_INFO ("freq = %dHz, HIGH_TO_LOW rate = %d\n", ui32SamplingFreq, ui32DtoRate);
        }
        else
        {
            AUD_KDRV_INFO ("freq = %dHz, MAX rate = %d\n", ui32SamplingFreq, ui32DtoRate);
        }
    }
    else if (ui32DtoRate <= DTO_A_CLOCK_MIN_TAP_VALUE)
    {
        ui32DtoRate = DTO_A_CLOCK_MIN_TAP_VALUE;
    }
    else if (ui32DtoRate <= DTO_A_TABLE_LOW_TO_HIGH_VALUE)
    {
        /* Check a previous value to decrease speedly. */
        if (ui32DtoRate > gAdecSpeakerDtoRate_O20A0)
        {
            ui32DtoRate += DTO_A_CLOCK_LOW_TAP_VALUE;
            AUD_KDRV_INFO ("freq = %dHz, LOW_TO_HIGH rate = %d\n", ui32SamplingFreq, ui32DtoRate);
        }
        else
        {
            AUD_KDRV_INFO ("freq = %dHz, MIN rate = %d\n", ui32SamplingFreq, ui32DtoRate);
        }
    }
    else
    {
        //Set a SPEAKER DTO rate table and Rate for IPC.
        if (ui32DtoRate <= DTO_A_TABLE_MIN_VALUE)
        {
            AUD_KDRV_INFO ("freq = %dHz, MIN rate = %d\n", ui32SamplingFreq, ui32DtoRate);
        }
        else if (ui32DtoRate >= DTO_A_TABLE_MAX_VALUE)
        {
            AUD_KDRV_INFO ("freq = %dHz, MAX rate = %d\n", ui32SamplingFreq, ui32DtoRate);
        }
        else
        {
            AUD_KDRV_MIP_DEBUG ("freq = %dHz, Normal rate = %d\n", ui32SamplingFreq, ui32DtoRate);
        }
    }

    if (ui32SamplingFreq == LX_AUD_SAMPLING_FREQ_48_KHZ)
    {
        AUD_KDRV_PRINT ("48_KHZ\n");

        /* Compute a New DTO_A Clock Value for 48KHz. */
        dtoClockValue =
            O20A0_DTO_A_CLOCK_48KHZ + (ui32DtoRate -
            DTO_A_CLOCK_CENTER_TAP_VALUE) * O20A0_DTO_A_CLOCK_STEP_48KHZ;
    }
    else if (ui32SamplingFreq == LX_AUD_SAMPLING_FREQ_44_1KHZ)
    {
        AUD_KDRV_PRINT ("44_1KHZ\n");

        /* Compute a New DTO_A Clock Value for 44.1KHz. */
        dtoClockValue =
            O20A0_DTO_A_CLOCK_44_1KHZ + (ui32DtoRate -
            DTO_A_CLOCK_CENTER_TAP_VALUE) * O20A0_DTO_A_CLOCK_STEP_44_1KHZ;
    }
    else if (ui32SamplingFreq == LX_AUD_SAMPLING_FREQ_32_KHZ)
    {
        AUD_KDRV_PRINT ("32_KHZ\n");

        /* Compute a New DTO_A Clock Value for 32KHz. */
        dtoClockValue =
            O20A0_DTO_A_CLOCK_32KHZ + (ui32DtoRate -
            DTO_A_CLOCK_CENTER_TAP_VALUE) * O20A0_DTO_A_CLOCK_STEP_32KHZ;
    }
    else
    {
        AUD_KDRV_ERROR ("freq = %d\n", ui32SamplingFreq);

        /* Compute a New DTO_A Clock Value for 48KHz. */
        dtoClockValue =
            O20A0_DTO_A_CLOCK_48KHZ + (ui32DtoRate -
            DTO_A_CLOCK_CENTER_TAP_VALUE) * O20A0_DTO_A_CLOCK_STEP_48KHZ;
    }

    //Setting A-DTO 2 clock for CTOP Control.
    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc06);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc06, reg_adto2_add_value, dtoClockValue);
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc06);

    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc07);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc07, reg_adto2_err_value, 0x0);
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc07);

    //Enable D-DTO clock for CTOP Control for toggle.
    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc18);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc18, sync_update_adto2, 0x0);
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc18);

    //Enable D-DTO clock for CTOP Control for toggle.
    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc18);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc18, sync_update_adto2, 0x1);
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc18);

    //Send a IMC command for DTO setting
    if (g_AudKdrv.bInitDone == TRUE)
    {
        //Save current SPEAKER sampling frequency
        gAdecSpeakerFreq_O20A0 = ui32SamplingFreq;

        //Save current ARC DTO Rate
        gAdecSpeakerDtoRate_O20A0 = ui32DtoRate;
    }

    if (g_AudKdrv.bInitDone == TRUE)
        MIXED_IP_AUDIO_SetDTORate (LX_AUD_MASTER_OUTPUT_SPEAKER, ui32DtoRate,
            DTO_FORCE_CNT_NOT_CLEAR);

    AUD_KDRV_MIP_DEBUG ("freq = %dHz, rate = %d, dtoClockValue = 0x%X\n",
        ui32SamplingFreq, ui32DtoRate, dtoClockValue);

    return ui32DtoRate;
}

/**
 * Sets a PCM Clock frequency and Rate to sync with SPDIF clock for SPDIF output.
 * @see ADEC_DRV_InitModule
*/
int MIXED_IP_AUDIO_SetSPDIFSamplingFreq (LX_AUD_SAMPLING_FREQ_T ui32SamplingFreq,
    UINT32 ui32DtoRate)
{
    UINT32 dtoClockValue;

    /* Check a DTO_A Tap Max. and Min Value. */
    if (ui32DtoRate >= DTO_A_CLOCK_MAX_TAP_VALUE)
    {
        ui32DtoRate = DTO_A_CLOCK_MAX_TAP_VALUE;
    }
    else if (ui32DtoRate >= DTO_A_TABLE_HIGH_TO_LOW_VALUE)
    {
        /* Check a previous value to decrease speedly. */
        if (ui32DtoRate < gAdecSpdifDtoRate_O20A0)
        {
            ui32DtoRate -= DTO_A_CLOCK_HIGH_TAP_VALUE;
            AUD_KDRV_INFO ("freq = %dHz, HIGH_TO_LOW rate = %d\n", ui32SamplingFreq, ui32DtoRate);
        }
        else
        {
            AUD_KDRV_INFO ("freq = %dHz, MAX rate = %d\n", ui32SamplingFreq, ui32DtoRate);
        }
    }
    else if (ui32DtoRate <= DTO_A_CLOCK_MIN_TAP_VALUE)
    {
        ui32DtoRate = DTO_A_CLOCK_MIN_TAP_VALUE;
    }
    else if (ui32DtoRate <= DTO_A_TABLE_LOW_TO_HIGH_VALUE)
    {
        /* Check a previous value to decrease speedly. */
        if (ui32DtoRate > gAdecSpdifDtoRate_O20A0)
        {
            ui32DtoRate += DTO_A_CLOCK_LOW_TAP_VALUE;
            AUD_KDRV_INFO ("freq = %dHz, LOW_TO_HIGH rate = %d\n", ui32SamplingFreq, ui32DtoRate);
        }
        else
        {
            AUD_KDRV_INFO ("freq = %dHz, MIN rate = %d\n", ui32SamplingFreq, ui32DtoRate);
        }
    }
    else
    {
        //Set a SPDIF DTO rate table and Rate for IPC.
        if (ui32DtoRate <= DTO_A_TABLE_MIN_VALUE)
        {
            AUD_KDRV_INFO ("freq = %dHz, MIN rate = %d\n", ui32SamplingFreq, ui32DtoRate);
        }
        else if (ui32DtoRate >= DTO_A_TABLE_MAX_VALUE)
        {
            AUD_KDRV_INFO ("freq = %dHz, MAX rate = %d\n", ui32SamplingFreq, ui32DtoRate);
        }
        else
        {
            AUD_KDRV_MIP_DEBUG ("freq = %dHz, Normal rate = %d\n", ui32SamplingFreq, ui32DtoRate);
        }
    }

    if (ui32SamplingFreq == LX_AUD_SAMPLING_FREQ_48_KHZ)
    {
        AUD_KDRV_PRINT ("48_KHZ\n");

        /* Compute a New DTO_A Clock Value for 48KHz. */
        dtoClockValue =
            O20A0_DTO_A_CLOCK_48KHZ + (ui32DtoRate -
            DTO_A_CLOCK_CENTER_TAP_VALUE) * O20A0_DTO_A_CLOCK_STEP_48KHZ;
    }
    else if (ui32SamplingFreq == LX_AUD_SAMPLING_FREQ_44_1KHZ)
    {
        AUD_KDRV_PRINT ("44_1KHZ\n");

        /* Compute a New DTO_A Clock Value for 44.1KHz. */
        dtoClockValue =
            O20A0_DTO_A_CLOCK_44_1KHZ + (ui32DtoRate -
            DTO_A_CLOCK_CENTER_TAP_VALUE) * O20A0_DTO_A_CLOCK_STEP_44_1KHZ;
    }
    else if (ui32SamplingFreq == LX_AUD_SAMPLING_FREQ_32_KHZ)
    {
        AUD_KDRV_PRINT ("32_KHZ\n");

        /* Compute a New DTO_A Clock Value for 32KHz. */
        dtoClockValue =
            O20A0_DTO_A_CLOCK_32KHZ + (ui32DtoRate -
            DTO_A_CLOCK_CENTER_TAP_VALUE) * O20A0_DTO_A_CLOCK_STEP_32KHZ;
    }
    else
    {
        AUD_KDRV_ERROR ("freq = %d\n", ui32SamplingFreq);

        /* Compute a New DTO_A Clock Value for 48KHz. */
        dtoClockValue =
            O20A0_DTO_A_CLOCK_48KHZ + (ui32DtoRate -
            DTO_A_CLOCK_CENTER_TAP_VALUE) * O20A0_DTO_A_CLOCK_STEP_48KHZ;
    }

    //Setting A-DTO 1 clock for CTOP Control.
    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc04);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc04, reg_adto1_add_value, dtoClockValue);
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc04);

    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc05);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc05, reg_adto1_err_value, 0x0);
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc05);

    //Enable D-DTO clock for CTOP Control for toggle.
    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc18);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc18, sync_update_adto1, 0x0);
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc18);

    //Enable D-DTO clock for CTOP Control for toggle.
    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc18);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc18, sync_update_adto1, 0x1);
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc18);

    //Send a IMC command for DTO setting
    if (g_AudKdrv.bInitDone == TRUE)
    {
        //Save current SPDIF sampling frequency
        gAdecSpdifFreq_O20A0 = ui32SamplingFreq;

        //Save current SPDIF DTO Rate
        gAdecSpdifDtoRate_O20A0 = ui32DtoRate;
    }

    if (g_AudKdrv.bInitDone == TRUE)
        MIXED_IP_AUDIO_SetDTORate (LX_AUD_MASTER_OUTPUT_SPDIF, ui32DtoRate,
            DTO_FORCE_CNT_NOT_CLEAR);

    AUD_KDRV_MIP_DEBUG ("freq = %dHz, rate = %d, dtoClockValue = 0x%X\n",
        ui32SamplingFreq, ui32DtoRate, dtoClockValue);
    //AUD_KDRV_ERROR("MIXED_IP_AUDIO_SetSPDIFSamplingFreq : freq = %dHz, rate = %d, dtoClockValue = 0x%X\n", ui32SamplingFreq, ui32DtoRate, dtoClockValue);
    return ui32DtoRate;
}

struct frpll_fout_settings
{
    LX_AUD_SAMPLING_FREQ_T freq;
    UINT32 divint;
    UINT32 fcw;
    UINT32 out_div;
    UINT32 step;
    UINT32 icp;
    UINT32 icp_g;
};

static struct frpll_fout_settings frpll_fout_table[] = {
    /* *INDENT-OFF* */
    {LX_AUD_SAMPLING_FREQ_48_KHZ,   0x3E,   0xCAAB8A,   0x1FF,  0x55BB, 0xD, 0x0},
    {LX_AUD_SAMPLING_FREQ_44_1KHZ,  0x39,   0xB09A67,   0x1FF,  0x55BB, 0xB, 0x0},
    {LX_AUD_SAMPLING_FREQ_32_KHZ,   0x29,   0xDC725C,   0x1FF,  0x55BB, 0x7, 0x0},
    {LX_AUD_SAMPLING_FREQ_192_KHZ,  0x40,   0x639D5E,   0x83,   0x15FA, 0x5, 0x1},
    {LX_AUD_SAMPLING_FREQ_176_4KHZ, 0x40,   0x93964A,   0x8F,   0x17FE, 0xE, 0x0},
    {LX_AUD_SAMPLING_FREQ_128_KHZ,  0x40,   0x8D8EC9,   0xC5,   0x210D, 0xE, 0x0},
    {LX_AUD_SAMPLING_FREQ_96_KHZ,   0x40,   0xA2877E,   0x107,  0x2C20, 0xE, 0x0},
    {LX_AUD_SAMPLING_FREQ_88_2KHZ,  0x40,   0x93964A,   0x11E,  0x3027, 0xE, 0x0},
    {LX_AUD_SAMPLING_FREQ_64_KHZ,   0x40,   0xB78034,   0x18B,  0x4245, 0xE, 0x0},
    /* *INDENT-ON* */
};

struct frpll_fout_settings *_AUDIO_GetFrpllFoutSettings (LX_AUD_SAMPLING_FREQ_T samplingFreq)
{
    int i;

    for (i = 0; i < sizeof (frpll_fout_table) / sizeof (frpll_fout_table[0]); i++)
    {
        if (frpll_fout_table[i].freq == samplingFreq)
            return &frpll_fout_table[i];
    }

    return &frpll_fout_table[0];
}

int MIXED_IP_AUDIO_SetARCSamplingFreq (LX_AUD_SAMPLING_FREQ_T ui32SamplingFreq, UINT32 ui32DtoRate)
{
    UINT32 dtoClockValue;
    struct frpll_fout_settings *pSettings = NULL;

    /* Check a DTO_A Tap Max. and Min Value. */
    if (ui32DtoRate >= DTO_A_CLOCK_MAX_TAP_VALUE)
    {
        ui32DtoRate = DTO_A_CLOCK_MAX_TAP_VALUE;
    }
    else if (ui32DtoRate >= DTO_A_TABLE_HIGH_TO_LOW_VALUE)
    {
        /* Check a previous value to decrease speedly. */
        if (ui32DtoRate < gAdecArcDtoRate_O20A0)
        {
            ui32DtoRate -= DTO_A_CLOCK_HIGH_TAP_VALUE;
            AUD_KDRV_INFO ("SetARCSamplingFreq_FRPLL : freq = %dHz, HIGH_TO_LOW rate = %d\n",
                ui32SamplingFreq, ui32DtoRate);
        }
        else
        {
            AUD_KDRV_INFO ("SetARCSamplingFreq_FRPLL : freq = %dHz, MAX rate = %d\n",
                ui32SamplingFreq, ui32DtoRate);
        }
    }
    else if (ui32DtoRate <= DTO_A_CLOCK_MIN_TAP_VALUE)
    {
        ui32DtoRate = DTO_A_CLOCK_MIN_TAP_VALUE;
    }
    else if (ui32DtoRate <= DTO_A_TABLE_LOW_TO_HIGH_VALUE)
    {
        /* Check a previous value to decrease speedly. */
        if (ui32DtoRate > gAdecArcDtoRate_O20A0)
        {
            ui32DtoRate += DTO_A_CLOCK_LOW_TAP_VALUE;
            AUD_KDRV_INFO ("SetARCSamplingFreq_FRPLL : freq = %dHz, LOW_TO_HIGH rate = %d\n",
                ui32SamplingFreq, ui32DtoRate);
        }
        else
        {
            AUD_KDRV_INFO ("SetARCSamplingFreq_FRPLL : freq = %dHz, MIN rate = %d\n",
                ui32SamplingFreq, ui32DtoRate);
        }
    }
    else
    {
        //Set a ARC DTO rate table and Rate for IPC.
        if (ui32DtoRate <= DTO_A_TABLE_MIN_VALUE)
        {
            AUD_KDRV_INFO ("SetARCSamplingFreq_FRPLL : freq = %dHz, MIN rate = %d\n",
                ui32SamplingFreq, ui32DtoRate);
        }
        else if (ui32DtoRate >= DTO_A_TABLE_MAX_VALUE)
        {
            AUD_KDRV_INFO ("SetARCSamplingFreq_FRPLL : freq = %dHz, MAX rate = %d\n",
                ui32SamplingFreq, ui32DtoRate);
        }
        else
        {
            AUD_KDRV_MIP_DEBUG ("SetARCSamplingFreq_FRPLL : freq = %dHz, Normal rate = %d\n",
                ui32SamplingFreq, ui32DtoRate);
        }
    }

    pSettings = _AUDIO_GetFrpllFoutSettings (ui32SamplingFreq);

    dtoClockValue = pSettings->fcw + (ui32DtoRate - DTO_A_CLOCK_CENTER_TAP_VALUE) * pSettings->step;

    //Setting Audio PLL clock for CTOP Control.
    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, frpll24);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll24, reg_frpll_earc_fcw, dtoClockValue);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, frpll24);

    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, frpll23);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll23, reg_frpll_earc_divider_update, 0x1);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, frpll23);

    //Send a IMC command for DTO setting
    if (g_AudKdrv.bInitDone == TRUE)
    {
        //Save current ARC sampling frequency
        gAdecArcFreq_O20A0 = ui32SamplingFreq;

        //Save current ARC DTO Rate
        gAdecArcDtoRate_O20A0 = ui32DtoRate;

        MIXED_IP_AUDIO_SetDTORate (LX_AUD_MASTER_OUTPUT_ARC, ui32DtoRate, DTO_FORCE_CNT_NOT_CLEAR);
    }

    AUD_KDRV_MIP_DEBUG ("SetArcSamplingFreq_FRPLL : freq = %dHz, rate = %d, dtoClockValue = 0x%X\n",
        ui32SamplingFreq, ui32DtoRate, dtoClockValue);

    return ui32DtoRate;
}

/* *INDENT-OFF* */
/**
 * Initializes the Mixed IP ADC, MIC ADC, DAC and HP module register value.
 * @see ADEC_DRV_InitModule
*/
int MIXED_IP_AUDIO_InitCodecRegisters (void)
{
    //Setting Mixed IP
    AUD_KDRV_MIP_DEBUG("MIXED_IP_ADEC_InitCodecRegisters : Start\n");

    //Set a ADC IP, DAC IP.(HP output).
    /*-----------------------------------------------------------------------------------------
        0xC34E_0804    acodec1 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, acodec1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auda_chop_freq_d2s, 0b10);     //Audio DAC Chopping Frequency Control (2:0.768MHz) (b01 -> b10)(2019.05.28)
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auad_ic_int1,       0b10);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auda_chop_en_d2s,   0b1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auda_pdb_dac,       0b0);      //Audio DAC Power Down Control (0: power down, 1: power on)
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auad_ic_pga,        0b10);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auda_chop_en_scf,   0b1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auda_chop_en,       0b1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auda_vcont_refp,    0b100);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auad_ic_quant,      0b10);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auda_chop_en_refp,  0b0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auad_ic_refp,       0b10);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auda_chop_freq_scf, 0b10);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auad_ic_int2,       0b10);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auda_chop_en_ref,   0b1);      //Audio DAC Chopping Enable(b0 -> b1)(2019.05.28)
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auda_pdb_clk,       0b0);      //Audio DAC Clockgen Power Down Control (0: power down, 1: power on)
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auad_ic_ref,        0b10);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auda_ic_scfr,       0b10);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auad_refp_pdb,      0b0);      //Test : Audio ADC REFP Power Down Control
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_aud_ccont,          0b10);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auad_pga_ref_pdb,   0b0);      //Audio ADC PGA REF buffer Power Down Control
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, acodec1);

    /*-----------------------------------------------------------------------------------------
        0xC34E_0808    acodec2 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, acodec2);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_auad_sel_refp,    0b10);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_auad_refp_ch_en,  0b0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_auda_ic_d2sr,     0b10);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_aud_ic_vbuf,      0b10);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_auad_ch2_sel,     0b0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_auad_chen_cmfb,   0b0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_aud_res,          0b100);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_auad_pga_chop_en, 0b1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_auad_en_ext,      0b0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_auad_chen_amp,    0b1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_auda_ic_scfl,     0b10);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_auad_en_int_pga,  0b0);     //Audio ADC PGA COMMON internal ref buffer connection (b1 -> b0)(2019.06.11)
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_aud_ft_mode,      0b0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_auad_sel_pga,     0b11);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_auad_refp_en,     0b0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_auda_ic_d2sl,     0b10);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_auda_ic_refpr,    0b10);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_auad_ch1_sel,     0b0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_aud_ic_vcom,      0b10);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_auad_adc_pdb,     0b0);     //Audio ADC DSM Power Down Control
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_auad_mclk_en,     0b1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_auad_d_inv_enb,   0b1);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, acodec2);

    /*-----------------------------------------------------------------------------------------
        0xC34E_080C    acodec3 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, acodec3);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec3, reg_auda_ic_refr,     0b10);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec3, reg_auad_en_ext_pga,  0b1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec3, reg_aud_cnt_rdiv,     0b1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec3, reg_aud_vcom_cont,    0b10);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec3, reg_reserve_in2,      0b0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec3, reg_auad_pga_gcont,   0b110);   //Audio ADC PGA Gain Control from 000 to 111 in 2.5dB step (b101 -> b110)(2019.06.11)
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec3, reg_auad_ref_chop_en, 0b1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec3, reg_auda_ic_refpl,    0b10);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec3, reg_auad_vcont_refp,  0b101);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec3, reg_aud_ic_bgr,       0b10);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec3, reg_auad_pga_pdb,     0b0);     //Audio ADC PGA Power Down Control
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec3, reg_auad_div_sel_sdm, 0b010);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec3, reg_auad_refn_en,     0b1);     //Audio ADC REFN Enable (0: external 1: internal VSS) (b0 -> b1)(2019.06.11)
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec3, reg_auda_ic_refl,     0b10);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec3, reg_aud_pdb_bias,     0b0);     //Audio Bias Power Down Control (0: power down, 1: power on)
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec3, reg_auad_ch_out_enb,  0b0);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, acodec3);

    /*-----------------------------------------------------------------------------------------
        0xC34E_0810    acodec4 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, acodec4);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec4, reg_reserve_in1,      0x0);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec4, reg_aud_sel_vref_out, 0x1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec4, reg_auad_sdm_chop_en, 0x1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec4, reg_auad_en_int,      0x1);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, acodec4);

    /*-----------------------------------------------------------------------------
        0xc9105a40L LG1152_AUDIO_17
    -----------------------------------------------------------------------------*/
    ACE_REG_O20Ax_RdFL(lg1152_audio_17);
    ACE_REG_O20Ax_Wr01(lg1152_audio_17, cont,    0x0);  // I2S format selection
    ACE_REG_O20Ax_Wr01(lg1152_audio_17, pol_con, 0x2);  // I2S polarity control
    ACE_REG_O20Ax_WrFL(lg1152_audio_17);

    /*-----------------------------------------------------------------------------
        0xc9105a44L LG1152_AUDIO_18
    -----------------------------------------------------------------------------*/
    ACE_REG_O20Ax_RdFL(lg1152_audio_18);
    ACE_REG_O20Ax_Wr01(lg1152_audio_18, twos_com,   1); // Audio ADC two's complement data stream
    ACE_REG_O20Ax_Wr01(lg1152_audio_18, dig_sel,  0x0); // 2bit digital filter out selection
    ACE_REG_O20Ax_Wr01(lg1152_audio_18, testl,      0); // Left channel(normal mode : low, test mode: high)
    ACE_REG_O20Ax_Wr01(lg1152_audio_18, testr,      0); // Right channel(normal mode : low, test mode: high)
    ACE_REG_O20Ax_Wr01(lg1152_audio_18, testinl,    0); // For test : Left channel
    ACE_REG_O20Ax_Wr01(lg1152_audio_18, testinr,    0); // For test : Right channel
    ACE_REG_O20Ax_WrFL(lg1152_audio_18);

    /*-----------------------------------------------------------------------------
        0xc9105a48L LG1152_AUDIO_19
    -----------------------------------------------------------------------------*/
    ACE_REG_O20Ax_RdFL(lg1152_audio_19);
    ACE_REG_O20Ax_Wr01(lg1152_audio_19, ladc_vol_con, 0x00);      // line adc volume control(youngjae83.jung, 2019-06-11)
    ACE_REG_O20Ax_WrFL(lg1152_audio_19);

    /*-----------------------------------------------------------------------------
        0xc9105a4cL LG1152_AUDIO_20
    -----------------------------------------------------------------------------*/
    ACE_REG_O20Ax_RdFL(lg1152_audio_20);
    ACE_REG_O20Ax_Wr01(lg1152_audio_20, ladc_rate_cont, 0x08);      // line adc volume change rate control
    ACE_REG_O20Ax_WrFL(lg1152_audio_20);

    /*-----------------------------------------------------------------------------
        0xc9105a50L LG1152_AUDIO_21
    -----------------------------------------------------------------------------*/
    ACE_REG_O20Ax_RdFL(lg1152_audio_21);
    ACE_REG_O20Ax_Wr01(lg1152_audio_21, ladc_rate_cont_mute, 0x8);  // line adc mute rate control
    ACE_REG_O20Ax_WrFL(lg1152_audio_21);

    /*-----------------------------------------------------------------------------
        0xc9105a54L LG1152_AUDIO_22
    -----------------------------------------------------------------------------*/
    ACE_REG_O20Ax_RdFL(lg1152_audio_22);
    ACE_REG_O20Ax_Wr01(lg1152_audio_22, ladc_mute_ena,  0x1);       // line adc mute control
    ACE_REG_O20Ax_WrFL(lg1152_audio_22);

    /*-----------------------------------------------------------------------------
        0xc9105a58L LG1152_AUDIO_23
    -----------------------------------------------------------------------------*/
    ACE_REG_O20Ax_RdFL(lg1152_audio_23);
    ACE_REG_O20Ax_Wr01(lg1152_audio_23, codec_loop_back,  0x0);     // line adc codec loop back test
    ACE_REG_O20Ax_WrFL(lg1152_audio_23);

    /*-----------------------------------------------------------------------------
        0xc9105a5cL LG1152_AUDIO_24
    -----------------------------------------------------------------------------*/
    ACE_REG_O20Ax_RdFL(lg1152_audio_24);
    ACE_REG_O20Ax_Wr01(lg1152_audio_24, f64fs_clk_sel,  0x0);       // clock selection (0: invert f64fs_clk , 1: f64fs_clk)
    ACE_REG_O20Ax_WrFL(lg1152_audio_24);

    /*-----------------------------------------------------------------------------
        0xC9208308L LG1152_AUDIO_03
    -----------------------------------------------------------------------------*/
    ACE_REG_O20Ax_RdFL(lg1152_audio_03);
    ACE_REG_O20Ax_Wr01(lg1152_audio_03, mutec,   0x3);  // For test
    ACE_REG_O20Ax_Wr01(lg1152_audio_03, dem0,    0x0);  // Initial 0
    ACE_REG_O20Ax_WrFL(lg1152_audio_03);

    /*-----------------------------------------------------------------------------
        0xC920830cL LG1152_AUDIO_04
    -----------------------------------------------------------------------------*/
    ACE_REG_O20Ax_RdFL(lg1152_audio_04);
    //ACE_REG_O20Ax_Wr01(lg1152_audio_04, dif0, 0x0);   // Initial 0
    ACE_REG_O20Ax_Wr01(lg1152_audio_04, dif0,   0x2);   // Initial 0 -> 2(vision.kim)
    ACE_REG_O20Ax_Wr01(lg1152_audio_04, dif1,   0x0);   // Initial 0 -> open
    ACE_REG_O20Ax_Wr01(lg1152_audio_04, test0,  0x0);   // For test
    ACE_REG_O20Ax_WrFL(lg1152_audio_04);

    /*-----------------------------------------------------------------------------
        0xC9208310L LG1152_AUDIO_05
    -----------------------------------------------------------------------------*/
    ACE_REG_O20Ax_RdFL(lg1152_audio_05);
    ACE_REG_O20Ax_Wr01(lg1152_audio_05, test1,         0x0);    // For test
    ACE_REG_O20Ax_Wr01(lg1152_audio_05, sgm_zero_sel,  0x0);    // Initial 0
    ACE_REG_O20Ax_Wr01(lg1152_audio_05, out_sel,       0x0);    // for selecting output bit
    ACE_REG_O20Ax_WrFL(lg1152_audio_05);

    /*-----------------------------------------------------------------------------
        0xC9208314L LG1152_AUDIO_06
    -----------------------------------------------------------------------------*/
    ACE_REG_O20Ax_RdFL(lg1152_audio_06);
    ACE_REG_O20Ax_Wr01(lg1152_audio_06, dac0_vol_con,   0x0);   // line dac ch0 volume control
    //ACE_REG_O20Ax_Wr01(lg1152_audio_06, dac0_vol_con, 0x3000);// Boost +12dB for Maximum Output Swing(sunsik.woo@lge.com, 2016-05-17)
    ACE_REG_O20Ax_WrFL(lg1152_audio_06);

    /*-----------------------------------------------------------------------------
        0xC9208318L LG1152_AUDIO_07
    -----------------------------------------------------------------------------*/
    ACE_REG_O20Ax_RdFL(lg1152_audio_07);
    ACE_REG_O20Ax_Wr01(lg1152_audio_07, dac0_rate_cont,  0x8);  // line dac ch0 volume change rate control
    ACE_REG_O20Ax_WrFL(lg1152_audio_07);

    /*-----------------------------------------------------------------------------
        0xC920831cL LG1152_AUDIO_08
    -----------------------------------------------------------------------------*/
    ACE_REG_O20Ax_RdFL(lg1152_audio_08);
    ACE_REG_O20Ax_Wr01(lg1152_audio_08, dac0_rate_cont_mute,  0x1); // line dac ch0 mute rate control
    ACE_REG_O20Ax_WrFL(lg1152_audio_08);

    /*-----------------------------------------------------------------------------
        0xC9208320L LG1152_AUDIO_09
    -----------------------------------------------------------------------------*/
    ACE_REG_O20Ax_RdFL(lg1152_audio_09);
    ACE_REG_O20Ax_Wr01(lg1152_audio_09, dac0_mute_ena,           1);    // line dac ch0 mute control
    ACE_REG_O20Ax_Wr01(lg1152_audio_09, dac0_pop_dc_on_control,  1);    // line dac ch0 soft starter start control
    ACE_REG_O20Ax_Wr01(lg1152_audio_09, dac0_dc_setup_byps,      0);    // line dac ch0 soft start rate control
    ACE_REG_O20Ax_WrFL(lg1152_audio_09);

    /*-----------------------------------------------------------------------------
        0xC9208324L LG1152_AUDIO_10
    -----------------------------------------------------------------------------*/
    ACE_REG_O20Ax_RdFL(lg1152_audio_10);
    ACE_REG_O20Ax_Wr01(lg1152_audio_10, dac0_pop_con_rate,  0x8);       // line dac ch0 gain control signal
    ACE_REG_O20Ax_WrFL(lg1152_audio_10);

    /*-----------------------------------------------------------------------------
        0xC920833cL LG1152_AUDIO_16
    -----------------------------------------------------------------------------*/
    ACE_REG_O20Ax_RdFL(lg1152_audio_16);
    ACE_REG_O20Ax_Wr01(lg1152_audio_16, dac_pop_invert,  1);    // dac pop invert
    ACE_REG_O20Ax_Wr01(lg1152_audio_16, dac_sclk_invert, 0);    // dac sclk invert
    ACE_REG_O20Ax_Wr01(lg1152_audio_16, dac_lrn_invert,  0);    // dac lrn invert
    ACE_REG_O20Ax_WrFL(lg1152_audio_16);

    /*-----------------------------------------------------------------------------
        0xC9208360L LG1152_AUDIO_25
    -----------------------------------------------------------------------------*/
    ACE_REG_O20Ax_RdFL(lg1152_audio_25);
    ACE_REG_O20Ax_Wr01(lg1152_audio_25, dac0_dc_setup_cont_from_rtop,  1);  // line dac ch0 soft start rate control
    ACE_REG_O20Ax_WrFL(lg1152_audio_25);


    //SW workaround code for DAC Mute Off using Volume Setting.(0x3FF -> 0x002 -> 0x001 -> 0x000), 2017.07.04
    ACE_REG_O20Ax_RdFL(lg1152_audio_09);
    ACE_REG_O20Ax_Wr01(lg1152_audio_09, dac0_mute_ena, 0);  // 1 bit : Line DAC CH0 Mute Control
    ACE_REG_O20Ax_WrFL(lg1152_audio_09);

    AUD_KDRV_MIP_DEBUG("MIXED_IP_ADEC_InitCodecRegisters : Done!!!\n");
    return RET_OK;
}
/* *INDENT-ON* */

/**
 * Start the Mixed IP ADC, MIC ADC, DAC and HP module to mute off.(only upper L8 B0 Chip)
 * @see ADEC_DRV_InitModule
*/
int MIXED_IP_AUDIO_StartCodec (void)
{
    //Set a ADC for Power On.
    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, acodec1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auad_pga_ref_pdb, 0x1);        //Audio ADC PGA REF buffer Power Down Control
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auda_pdb_dac, 0x1);    //Audio Bias Power Down Control (0: power down, 1: power on)
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec1, reg_auda_pdb_clk, 0x1);    //Audio Bias Power Down Control (0: power down, 1: power on)
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, acodec1);

    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, acodec2);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_auad_adc_pdb, 0x1);    //Audio ADC DSM Power Down Control
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, acodec2);

    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, acodec3);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec3, reg_auad_pga_pdb, 0x1);    //Audio ADC PGA Power Down Control
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec3, reg_aud_pdb_bias, 0x1);    //Audio Bias Power Down Control (0: power down, 1: power on)
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, acodec3);


    //add delay for clock setting
    udelay (MIXEDIP_RESET_DELAY_100US * 2);

    //SW workaround code for DAC Mute Off using Volume Setting.(0x3FF -> 0x002 -> 0x001 -> 0x000), 2017.07.04
    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc02);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_auda_f256fs_clk0, 1);       //audio codec : dac 0
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc02);

    //add delay for clock setting
    udelay (MIXEDIP_RESET_DELAY_100US * 2);

    ACE_REG_O20Ax_RdFL (lg1152_audio_06);
    ACE_REG_O20Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x3FF);  // 14 bit : Line DAC CH1 Volume Control
    ACE_REG_O20Ax_WrFL (lg1152_audio_06);

    //add delay for clock setting
    udelay (MIXEDIP_RESET_DELAY_100US * 2);

    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc02);
    CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_auda_f256fs_clk0, 0);       //audio codec : dac 0
    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc02);

    //add delay for clock setting
    udelay (MIXEDIP_RESET_DELAY_100US * 2);

    ACE_REG_O20Ax_RdFL (lg1152_audio_06);
    ACE_REG_O20Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x004);  // 14 bit : Line DAC CH1 Volume Control
    ACE_REG_O20Ax_WrFL (lg1152_audio_06);

    //add delay for clock setting
    udelay (MIXEDIP_RESET_DELAY_100US * 2);

    ACE_REG_O20Ax_RdFL (lg1152_audio_06);
    ACE_REG_O20Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x003);  // 14 bit : Line DAC CH1 Volume Control
    ACE_REG_O20Ax_WrFL (lg1152_audio_06);

    //add delay for clock setting
    udelay (MIXEDIP_RESET_DELAY_100US * 2);

    ACE_REG_O20Ax_RdFL (lg1152_audio_06);
    ACE_REG_O20Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x002);  // 14 bit : Line DAC CH1 Volume Control
    ACE_REG_O20Ax_WrFL (lg1152_audio_06);

    //add delay for clock setting
    udelay (MIXEDIP_RESET_DELAY_100US * 2);

    ACE_REG_O20Ax_RdFL (lg1152_audio_06);
    ACE_REG_O20Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x001);  // 14 bit : Line DAC CH1 Volume Control
    ACE_REG_O20Ax_WrFL (lg1152_audio_06);

    //add delay for clock setting
    udelay (MIXEDIP_RESET_DELAY_100US * 2);

    ACE_REG_O20Ax_RdFL (lg1152_audio_06);
    ACE_REG_O20Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x000);  // 14 bit : Line DAC CH1 Volume Control
    ACE_REG_O20Ax_WrFL (lg1152_audio_06);

    AUD_KDRV_MIP_DEBUG ("HPDRV : Mute Off\n");

    return RET_OK;
}

/**
 * Sets a ADC port number for ADEC I2S input.
 * @see ADEC_DRV_SetSource
*/
int MIXED_IP_AUDIO_SetADCPortNumber (UINT8 ui8PortNum)
{
//O20 ADC Port number is only 1.
    if (ui8PortNum == 1)
    {
        ACE_REG_O20Ax_RdFL (lg1152_audio_22);
        ACE_REG_O20Ax_Wr01 (lg1152_audio_22, ladc_mute_ena, 1);
        ACE_REG_O20Ax_WrFL (lg1152_audio_22);

        /* Wait for pop-noise supression */
        udelay (MIXEDIP_RESET_DELAY_100US);

        CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc01);
        CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc01, swrst_auad, 1);
        CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc01);

        udelay (MIXEDIP_RESET_DELAY_100US);

        /* Set a ADC port number */
        CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, acodec2);
        CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, acodec2, reg_auad_ch2_sel, ui8PortNum + 1);     // Audio ADC Channel Selection
        CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, acodec2);

        //workaround for not to mute off command(volume change) : 2013.02.02
        ACE_REG_O20Ax_RdFL (lg1152_audio_19);
        ACE_REG_O20Ax_Wr01 (lg1152_audio_19, ladc_vol_con, 0x01);       // line adc volume control(youngjae83.jung, 2019-06-11)
        ACE_REG_O20Ax_WrFL (lg1152_audio_19);

        udelay (MIXEDIP_RESET_DELAY_100US);

        CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc01);
        CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc01, swrst_auad, 0);
        CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc01);

        udelay (MIXEDIP_RESET_DELAY_100US);

        ACE_REG_O20Ax_RdFL (lg1152_audio_22);
        ACE_REG_O20Ax_Wr01 (lg1152_audio_22, ladc_mute_ena, 0);
        ACE_REG_O20Ax_WrFL (lg1152_audio_22);

        /* To protect mute off timing : 2013.02.04 */
        usleep_range (MIXEDIP_RESET_DELAY_30000US, MIXEDIP_RESET_DELAY_31000US);        /* 30ms ~ 31ms */

        //workaround for not to mute off command(volume change) : 2013.02.02
        ACE_REG_O20Ax_RdFL (lg1152_audio_19);
        ACE_REG_O20Ax_Wr01 (lg1152_audio_19, ladc_vol_con, 0x00);       // line adc volume control(youngjae83.jung, 2019-06-11)
        ACE_REG_O20Ax_WrFL (lg1152_audio_19);
    }
    else
    {
//To Protect Hum Noise, ADC output is muted if ADC Port Number is not 1.
        ACE_REG_O20Ax_RdFL (lg1152_audio_22);
        ACE_REG_O20Ax_Wr01 (lg1152_audio_22, ladc_mute_ena, 1);
        ACE_REG_O20Ax_WrFL (lg1152_audio_22);

        AUD_KDRV_INFO ("MIXED_IP_AUDIO_SetADCPortNumber : ADC Mute ON(ADC Port = %d)\n",
            ui8PortNum);
        return RET_ERROR;
    }

    AUD_KDRV_MIP_DEBUG ("MIXED_IP_AUDIO_SetADCPortNumber : ADC Port = %d\n", ui8PortNum);
    return RET_OK;
}

/**
 * Sets the volume of DAC output.
 * @see ADEC_DRV_SetDACOutVolume
*/
int MIXED_IP_AUDIO_SetDACOutVolume (LX_AUD_DAC_VOL_T stDACOutVol)
{
    //Set a HeadPhone DAC volume
    if (stDACOutVol.portNum & LX_AUD_OUTPUT_DAC2)
    {
        ACE_REG_O20Ax_RdFL (lg1152_audio_06);
        ACE_REG_O20Ax_Wr01 (lg1152_audio_06, dac0_vol_con, stDACOutVol.hwVolume);       // 14 bit : Line DAC CH1 Volume Control
        ACE_REG_O20Ax_WrFL (lg1152_audio_06);

        AUD_KDRV_MIP_DEBUG ("SetDACOutVolume : HPDRV(dac0 = 0x%X)\n", stDACOutVol.hwVolume);
    }

    AUD_KDRV_MIP_DEBUG ("MIXED_IP_AUDIO_SetDACOutVolume : Port = %d, Volume = 0x%X\n",
        stDACOutVol.portNum, stDACOutVol.hwVolume);
    return RET_OK;
}

/**
 * Sets the mute of DAC output.
 * @see ADEC_DRV_SetOutputPortMute
*/
int MIXED_IP_AUDIO_SetDACOutMute (LX_AUD_OUTPUT_PORT_MUTE_T stOutPortMute)
{
    //Set a HeadPhone DAC mute
    if (stOutPortMute.portNum & LX_AUD_OUTPUT_DAC2)
    {
        //mute
        if (stOutPortMute.bHwOnOff == TRUE)
        {
            ACE_REG_O20Ax_RdFL (lg1152_audio_09);
            ACE_REG_O20Ax_Wr01 (lg1152_audio_09, dac0_mute_ena, 1);     // 1 bit : Line DAC CH0 Mute Control
            ACE_REG_O20Ax_WrFL (lg1152_audio_09);

            //add delay for clock setting
            udelay (MIXEDIP_RESET_DELAY_100US * 2);

            CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc02);
            CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_auda_f256fs_clk0, 1);       //audio codec : dac 0
            CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc02);

            //add delay for clock setting
            udelay (MIXEDIP_RESET_DELAY_100US * 2);

            ACE_REG_O20Ax_RdFL (lg1152_audio_09);
            ACE_REG_O20Ax_Wr01 (lg1152_audio_09, dac0_mute_ena, 0);     // 1 bit : Line DAC CH0 Mute Control
            ACE_REG_O20Ax_WrFL (lg1152_audio_09);

            AUD_KDRV_MIP_DEBUG ("HPDRV : Mute On\n");

#ifdef ENABLE_MUTE_DEBUG
            AUD_KDRV_ERROR ("HPDRV : Mute On\n");
#endif
        }
        else                    //un-mute
        {
            //SW workaround code for DAC Mute Off using Volume Setting.(0x3FF -> 0x002 -> 0x001 -> 0x000), 2017.07.04
            CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc02);
            CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_auda_f256fs_clk0, 1);       //audio codec : dac 0
            CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc02);

            //add delay for clock setting
            udelay (MIXEDIP_RESET_DELAY_100US * 2);

            ACE_REG_O20Ax_RdFL (lg1152_audio_06);
            ACE_REG_O20Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x3FF);  // 14 bit : Line DAC CH1 Volume Control
            ACE_REG_O20Ax_WrFL (lg1152_audio_06);

            //add delay for clock setting
            udelay (MIXEDIP_RESET_DELAY_100US * 2);

            CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc02);
            CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc02, swrst_auda_f256fs_clk0, 0);       //audio codec : dac 0
            CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc02);

            //add delay for clock setting
            udelay (MIXEDIP_RESET_DELAY_100US * 2);

            ACE_REG_O20Ax_RdFL (lg1152_audio_06);
            ACE_REG_O20Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x004);  // 14 bit : Line DAC CH1 Volume Control
            ACE_REG_O20Ax_WrFL (lg1152_audio_06);

            //add delay for clock setting
            udelay (MIXEDIP_RESET_DELAY_100US * 2);

            ACE_REG_O20Ax_RdFL (lg1152_audio_06);
            ACE_REG_O20Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x003);  // 14 bit : Line DAC CH1 Volume Control
            ACE_REG_O20Ax_WrFL (lg1152_audio_06);

            //add delay for clock setting
            udelay (MIXEDIP_RESET_DELAY_100US * 2);

            ACE_REG_O20Ax_RdFL (lg1152_audio_06);
            ACE_REG_O20Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x002);  // 14 bit : Line DAC CH1 Volume Control
            ACE_REG_O20Ax_WrFL (lg1152_audio_06);

            //add delay for clock setting
            udelay (MIXEDIP_RESET_DELAY_100US * 2);

            ACE_REG_O20Ax_RdFL (lg1152_audio_06);
            ACE_REG_O20Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x001);  // 14 bit : Line DAC CH1 Volume Control
            ACE_REG_O20Ax_WrFL (lg1152_audio_06);

            //add delay for clock setting
            udelay (MIXEDIP_RESET_DELAY_100US * 2);

            ACE_REG_O20Ax_RdFL (lg1152_audio_06);
            ACE_REG_O20Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x000);  // 14 bit : Line DAC CH1 Volume Control
            ACE_REG_O20Ax_WrFL (lg1152_audio_06);

            AUD_KDRV_MIP_DEBUG ("HPDRV : Mute Off\n");

#ifdef ENABLE_MUTE_DEBUG
            AUD_KDRV_ERROR ("HPDRV : Mute Off\n");
#endif
        }
    }

    AUD_KDRV_MIP_DEBUG ("MIXED_IP_AUDIO_SetDACOutMute : Port = %d, mute = 0x%X\n",
        stOutPortMute.portNum, stOutPortMute.bHwOnOff);
    return RET_OK;
}

/**
 * Sets the Speaker Output Frequency.
 * @see
*/
int MIXED_IP_AUDIO_SetSpeakerFreq (LX_AUD_SAMPLING_FREQ_T samplingFreq)
{
    //SPK(fs20clk)
    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc10);

    if (samplingFreq == LX_AUD_SAMPLING_FREQ_96_KHZ)
        CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc10, aclk_mux3_div, 0);    // 0:bypass
    else
        CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc10, aclk_mux3_div, 0 + 4);        // 0:1/2, 4 : Enable

    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc10);

    g_setSpeakerFreq = samplingFreq;

    AUD_KDRV_INFO ("MIXED_IP_AUDIO_SetSpeakerFreq : %d\n", samplingFreq);
    return RET_OK;
}

/**
 * Sets the SPDIF Output Frequency.
 * @see
*/
int MIXED_IP_AUDIO_SetSpdifFreq (LX_AUD_SAMPLING_FREQ_T samplingFreq)
{
    //SPDIF(fs21clk)
    CTOP_CTRL_O20Ax_RdFL (BMC_SYN, crg_bmc10);

    if (samplingFreq == LX_AUD_SAMPLING_FREQ_96_KHZ)
        CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc10, aclk_mux4_div, 0);    // 0:bypass
    else
        CTOP_CTRL_O20Ax_Wr01 (BMC_SYN, crg_bmc10, aclk_mux4_div, 0 + 4);        // 0:1/2, 4 : Enable

    CTOP_CTRL_O20Ax_WrFL (BMC_SYN, crg_bmc10);

    g_setSpdifFreq = samplingFreq;

    AUD_KDRV_INFO ("MIXED_IP_AUDIO_SetSpdifFreq : %d\n", samplingFreq);
    return RET_OK;
}

/** @} */

/**
 * Sets the ARC Output Frequency.
 * @see
*/
int MIXED_IP_AUDIO_SetArcFreq (LX_AUD_SAMPLING_FREQ_T samplingFreq)
{
    UINT32 earc_pll_bp_clk = 0;
    struct frpll_fout_settings *pSettings = NULL;

    pSettings = _AUDIO_GetFrpllFoutSettings (samplingFreq);

    //ARC(fs26clk)
    CTOP_CTRL_O20Ax_RdFL (CTOP_LBM, crg_top00);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_LBM, crg_top00, frpll_earc_pdb_ctrl, 0);
    CTOP_CTRL_O20Ax_WrFL (CTOP_LBM, crg_top00);

    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, frpll23);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll23, reg_frpll_earc_out_div, pSettings->out_div);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll23, reg_frpll_earc_icp, pSettings->icp);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll23, reg_frpll_earc_pdb, 0x1);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll23, reg_frpll_earc_divint, pSettings->divint);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, frpll23);

    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, frpll25);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll25, reg_frpll_earc_icp_g, pSettings->icp_g);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, frpll25);

    udelay (MIXEDIP_RESET_DELAY_100US);

    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, frpll24);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll24, reg_frpll_earc_fcw, pSettings->fcw);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll24, reg_frpll_earc_syncon, 0x1);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, frpll24);

    CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, frpll23);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_BMC, frpll23, reg_frpll_earc_divider_update, 0x1);
    CTOP_CTRL_O20Ax_WrFL (CTOP_BMC, frpll23);

    CTOP_CTRL_O20Ax_RdFL (CTOP_LBM, crg_top00);
    CTOP_CTRL_O20Ax_Wr01 (CTOP_LBM, crg_top00, frpll_earc_pdb_ctrl, 1);
    CTOP_CTRL_O20Ax_WrFL (CTOP_LBM, crg_top00);

    earc_pll_bp_clk = EARC_PHY_RD (0x030);
    earc_pll_bp_clk &= ~(0xF << 4);
    if (samplingFreq == LX_AUD_SAMPLING_FREQ_32_KHZ)
        earc_pll_bp_clk |= (0x0 << 4);
    else if (samplingFreq == LX_AUD_SAMPLING_FREQ_64_KHZ)
        earc_pll_bp_clk |= (0x1 << 4);
    else if (samplingFreq == LX_AUD_SAMPLING_FREQ_128_KHZ)
        earc_pll_bp_clk |= (0x2 << 4);
    else if (samplingFreq == LX_AUD_SAMPLING_FREQ_44_1KHZ)
        earc_pll_bp_clk |= (0x3 << 4);
    else if (samplingFreq == LX_AUD_SAMPLING_FREQ_88_2KHZ)
        earc_pll_bp_clk |= (0x4 << 4);
    else if (samplingFreq == LX_AUD_SAMPLING_FREQ_176_4KHZ)
        earc_pll_bp_clk |= (0x5 << 4);
    else if (samplingFreq == LX_AUD_SAMPLING_FREQ_48_KHZ)
        earc_pll_bp_clk |= (0x6 << 4);
    else if (samplingFreq == LX_AUD_SAMPLING_FREQ_96_KHZ)
        earc_pll_bp_clk |= (0x7 << 4);
    else if (samplingFreq == LX_AUD_SAMPLING_FREQ_192_KHZ)
        earc_pll_bp_clk |= (0x8 << 4);
    else
    {
        earc_pll_bp_clk |= (0x6 << 4);
        samplingFreq = LX_AUD_SAMPLING_FREQ_48_KHZ;
    }
    EARC_PHY_WR (0x030, earc_pll_bp_clk);
    gEarcPllBpClk = earc_pll_bp_clk;

    MIXED_IP_AUDIO_SetEarcOnOff (gAudMixedIpEarcOnOff);

    AUD_KDRV_INFO ("samplingFreq(%d) divint(%x) fcw(%x) outdiv(%x)\n", samplingFreq,
        pSettings->divint, pSettings->fcw, pSettings->out_div);

    {
        CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, frpll23);
        CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, frpll24);
        CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, frpll25);

        AUD_KDRV_MIP_DEBUG ("0x085c(0x%x), 0x0860(0x%x), 0x0864(0x%x)\n",
            CTOP_CTRL_O20Ax_Rd (CTOP_BMC, frpll23), CTOP_CTRL_O20Ax_Rd (CTOP_BMC, frpll24),
            CTOP_CTRL_O20Ax_Rd (CTOP_BMC, frpll25));
    }

    g_setArcFreq = samplingFreq;

    //Setting A-DTO 2 clock for CTOP Control.
    MIXED_IP_AUDIO_SetARCSamplingFreq (samplingFreq, DTO_A_CLOCK_CENTER_TAP_VALUE);

    AUD_KDRV_INFO ("MIXED_IP_AUDIO_SetArcFreq : %d\n", samplingFreq);
    return RET_OK;
}

static void _AUDIO_MonitorEarcLock (void)
{
    int frpll_lock = 0, earc_phy_lock = 0;
    signed long jiffies_start = jiffies;

    do
    {
        CTOP_CTRL_O20Ax_RdFL (CTOP_BMC, frpll25);
        CTOP_CTRL_O20Ax_Rd01 (CTOP_BMC, frpll25, reg_frpll_earc_lock, frpll_lock);
        earc_phy_lock = EARC_PHY_RD (0x05C);
        earc_phy_lock &= 0x10;
        if (frpll_lock && !earc_phy_lock)
        {
            EARC_PHY_WR (0x054, 0x12);  // BPCLOCK_EN low
            udelay (200);
            EARC_PHY_WR (0x054, 0x10);  // BPCLOCK_EN link control
            udelay (100);
        }
        else
        {
            if (frpll_lock && earc_phy_lock)
                break;
        }
    }
    while (jiffies_to_msecs (jiffies - jiffies_start) < 100);

    if (!frpll_lock || !earc_phy_lock)
        error ("frpll_lock:%x, earc_phy_lock:%x\n", frpll_lock, earc_phy_lock);
    else
        info ("frpll_lock:%x, earc_phy_lock:%x\n", frpll_lock, earc_phy_lock);
}

static void _AUDIO_SendingDifferentialSignal (unsigned long arg)
{
    EARC_PHY_WR (0x05C, 0x00);  // MONITOR_DMAC_BIPHASE_CLK_UP USER_DMAC_DRV_EN_FORCE : 0 : controlled by link
    AUD_KDRV_MIP_DEBUG ("Start Sending.\n");
}

static DEFINE_TIMER (_gHoldingTimer, _AUDIO_SendingDifferentialSignal, 0, 0);

static void _AUDIO_HoldingDifferentialSignal (void)
{
    /* holding time more than 100ms */
    EARC_PHY_WR (0x05C, 0x02);  // MONITOR_DMAC_BIPHASE_CLK_UP USER_DMAC_DRV_EN_FORCE : 2 : force to low

    mod_timer (&_gHoldingTimer, jiffies + msecs_to_jiffies (150));
    AUD_KDRV_MIP_DEBUG ("Stop Sending.\n");
}

void MIXED_IP_AUDIO_SetEarcOnOff (BOOLEAN bOnOff)
{
    {
        UINT32 earc_i2c_reset = 0;

        // PHY i2c ON
        earc_i2c_reset = EARC_I2C_RD (0x34);
        if ((earc_i2c_reset & 0x00000111) != 0x00000111)
        {
            //EARC_I2C_WR (0x34, 0x00000000);     // i2c reset 0
            EARC_I2C_WR (0x34, 0x00000111);     // i2c reset 1

            udelay (MIXEDIP_RESET_DELAY_100US);

            AUD_KDRV_DEBUG ("earc_i2c_reset : %x\n", earc_i2c_reset);
        }
    }

    if (bOnOff == ON)
    {
        if (lx_chip_rev () >= LX_CHIP_REV (O20, B0))
            EARC_PHY_WR (0x008, 0x43);  // DMAC Driver Current Control (default : 0x43)
        else
            EARC_PHY_WR (0x008, 0x63);  // DMAC Driver Current Control (default : 0x43)

        EARC_PHY_WR (0x06C, 0x00);
        //EARC_PHY_WR (0x05C, 0x02);      // MONITOR_DMAC_BIPHASE_CLK_UP USER_DMAC_DRV_EN_FORCE /
        _AUDIO_HoldingDifferentialSignal ();
        EARC_PHY_WR (0x004, 0x11);
        EARC_PHY_WR (0x04C, 0x00);
        //EARC_PHY_WR (0x010, 0xC5);      // ODT(ARC MODE), PLL_AUTO_RSTB_OFF,PLL_RSTB
        EARC_PHY_WR (0x014, 0x00);
        EARC_PHY_WR (0x030, gEarcPllBpClk);

        EARC_PHY_WR (0x0B4, 0x12);
        EARC_PHY_WR (0x0B8, 0x11);
        EARC_PHY_WR (0x0BC, 0x00);
        EARC_PHY_WR (0x0C0, 0x1F);
        EARC_PHY_WR (0x0C4, 0x0F);
        EARC_PHY_WR (0x0C8, 0x00);
        EARC_PHY_WR (0x0CC, 0xBF);
        EARC_PHY_WR (0x0D0, 0x00);
        EARC_PHY_WR (0x0D4, 0x00);
        EARC_PHY_WR (0x0D8, 0x80);
        EARC_PHY_WR (0x0DC, 0x18);
        EARC_PHY_WR (0x0E0, 0x00);
        EARC_PHY_WR (0x0E4, 0x00);
        EARC_PHY_WR (0x0E8, 0x80);
        EARC_PHY_WR (0x0EC, 0x0E);
        EARC_PHY_WR (0x0F0, 0x00);
        EARC_PHY_WR (0x0F4, 0x80);
        EARC_PHY_WR (0x0F8, 0x00);
        EARC_PHY_WR (0x0FC, 0x00);
        EARC_PHY_WR (0x100, 0x80);
        EARC_PHY_WR (0x104, 0x01);
        EARC_PHY_WR (0x108, 0x00);
        EARC_PHY_WR (0x10C, 0x80);
        EARC_PHY_WR (0x110, 0x02);
        EARC_PHY_WR (0x114, 0x00);
        EARC_PHY_WR (0x118, 0x80);
        EARC_PHY_WR (0x11C, 0x03);
        EARC_PHY_WR (0x120, 0x00);
        EARC_PHY_WR (0x124, 0x80);
        EARC_PHY_WR (0x128, 0x04);
        EARC_PHY_WR (0x12C, 0x00);
        EARC_PHY_WR (0x130, 0x80);
        EARC_PHY_WR (0x134, 0x05);
        EARC_PHY_WR (0x138, 0x00);
        EARC_PHY_WR (0x13C, 0x80);
        EARC_PHY_WR (0x140, 0x06);
        EARC_PHY_WR (0x144, 0x00);
        EARC_PHY_WR (0x148, 0x80);
        EARC_PHY_WR (0x14C, 0x07);
        EARC_PHY_WR (0x140, 0x06);
        EARC_PHY_WR (0x150, 0x03);      // DMAC Slew Control
        //EARC_PHY_WR (0x05C, 0x00);      // MONITOR_DMAC_BIPHASE_CLK_UP USER_DMAC_DRV_EN_FORCE /

        EARC_LINK_WR (0x010, gEarcIec958csd0);

        EARC_LINK_WR (0x014, gEarcIec958csd1);
        EARC_LINK_WR (0x018, 0x00000000);
        EARC_LINK_WR (0x01C, 0x00000000);
        EARC_LINK_WR (0x020, gEarcIec958csd4);
        EARC_LINK_WR (0x024, 0x00000000);

        EARC_LINK_WR (0x004, gEarcDmacConfig0);
        EARC_LINK_WR (0x008, gEarcDmacConfig1);
        EARC_LINK_WR (0x00C, 0x00000000);       // dmac audio data off fifo reset ??
        EARC_LINK_WR (0x00C, 0x00000001);

        //EARC_PHY_WR (0x010, 0xC5);       // ODT(ARC MODE), PLL_AUTO_RSTB_OFF,PLL_RSTB
        //EARC_PHY_WR (0x040, 0x01);
    }
    else
    {
        EARC_LINK_WR (0x010, gEarcIec958csd0);
        EARC_LINK_WR (0x024, 0x00000000);
        EARC_LINK_WR (0x004, gEarcDmacConfig0);
        EARC_LINK_WR (0x008, gEarcDmacConfig1);
        EARC_LINK_WR (0x00C, 0x00000000);       // dmac audio data en

        EARC_PHY_WR (0x008, 0x43);      // DMAC Driver Current Control (default : 0x43)
        //EARC_PHY_WR (0x010, 0xB1);       // ODT(ARC MODE), PLL_AUTO_RSTB_OFF,PLL_RSTB
        //EARC_PHY_WR (0x040, 0x02);       // USER_EARC_ARC_SEL(0:earc 2:arc)
    }

    {
        EARC_PHY_WR (0x034, 0x01);      // USER_HDMI_AUD_CLK_SEL(1:extern)
        EARC_PHY_WR (0x038, 0x2f);      // USER_AUD_SPDIF_DATA_SEL(1:aoc 2:extern) USER_AUD_EXTERN_SPDIF_DATA_CTRL
        EARC_PHY_WR (0x03C, 0x2f);      // USER_AUD_I2S_DATA_SEL(1:aoc 2:extern) USER_AUD_EXTERN_I2S_DATA_CTRL

        EARC_PHY_WR (0x050, 0x00);      // USER_DMAC_BP_MODE USER_DMAC_FEM_IN_SE
        //EARC_PHY_WR (0x054, 0x10);      // USER_DMAC_FEM_MODE  USER_DMAC_BIPHASE_PHY_CLK_EN_FORCE
        EARC_PHY_WR (0x058, 0x30);      // USER_DMAC_PHY_CLK_UP_WAIT  USER_DMAC_BIPHASE_PHY_CLK_UP_FORCE

        _AUDIO_MonitorEarcLock ();
    }
    // Clear eARC TX Interrupt Register.
#if 0                           // setted by hdmi21_rx.
    {
        UINT32 earcIntMask = 0;

        earcIntMask = EARC_INT_RD (0x004);

        if (bOnOff == ON)
            earcIntMask |= 0x7;
        else
            earcIntMask &= ~(0x7);

        EARC_INT_WR (0x004, earcIntMask);
    }
#endif
    gAudMixedIpEarcOnOff = bOnOff;

    AUD_KDRV_INFO ("eARC On/Off : %d\n", bOnOff);

    return;
}

void MIXED_IP_AUDIO_SetEarcScms (UINT32 scms)
{
    UINT32 iec958csd0;

    iec958csd0 = gEarcIec958csd0;

    // bit 2 : CP-bit
    // bit 15 : L-bit
    if (scms == 0)              //copy free
    {
        iec958csd0 |= (0x1 << 2);       // set bit 2 (CP)
        iec958csd0 &= ~(0x1 << 15);     // clear bit 15 (L)
    }
    else if (scms == 2)         //copy once
    {
        iec958csd0 &= ~(0x1 << 2);      // clear bit 2
        iec958csd0 &= ~(0x1 << 15);     // clear bit 15 (L)
    }
    else if (scms == 3 || scms == 1)    //copy no more copy never
    {
        iec958csd0 &= ~(0x1 << 2);      // clear bit 2
        iec958csd0 |= (0x1 << 15);      // set bit 15 (L)
    }

    EARC_LINK_WR (0x010, iec958csd0);
    EARC_LINK_WR (0x024, 0x0);

    gEarcIec958csd0 = iec958csd0;

    AUD_KDRV_MIP_DEBUG ("eARC SCMS : 0x%x\n", scms);
}

void MIXED_IP_AUDIO_SetEarcCategoryCode (UINT32 categoryCode)
{
    UINT32 iec958csd0;

    iec958csd0 = gEarcIec958csd0;
    iec958csd0 &= ~(0xFF << 8);
    iec958csd0 |= ((categoryCode & 0xFF) << 8);
    EARC_LINK_WR (0x010, iec958csd0);
    EARC_LINK_WR (0x024, 0x0);
    gEarcIec958csd0 = iec958csd0;

    AUD_KDRV_MIP_DEBUG ("eARC CategoryCode : 0x%x\n", categoryCode);
}

static UINT32 _AUDIO_GetDmacSamplingBit (UINT32 samplingFreq)
{
    UINT32 sampling_bit = 0;

    switch (samplingFreq)
    {
        case 32000:
            sampling_bit = 0x0;
            break;
        case 44100:
            sampling_bit = 0x1;
            break;
        case 48000:
            sampling_bit = 0x2;
            break;
        case 64000:
            sampling_bit = 0x3;
            break;
        case 88200:
            sampling_bit = 0x8;
            break;
        case 96000:
            sampling_bit = 0x9;
            break;
        case 128000:
            sampling_bit = 0xa;
            break;
        case 176400:
            sampling_bit = 0xb;
            break;
        case 192000:
            sampling_bit = 0xc;
            break;
        default:
            sampling_bit = 0x2;
            break;
    }

    return sampling_bit;
}

/*
   refer to HDMISpecification2.1-final.pdf
   9.2 Supported Audio Rates
   Table 9-2:Allowed Values for channel status bit 24 to 27, 30, and 31
*/
static UINT32 _AUDIO_GetIec958Csd0SamplingBit (UINT32 samplingFreq)
{
    UINT32 sampling_bit = 0;

    if (audio_compressed_layout == 1)
        samplingFreq *= 4;
    else
    {
        if ((gEarcChannel == 8) || (gEarcChannel == 6))
            samplingFreq *= 4;
    }

    switch (samplingFreq)
    {
        case 32000:
            sampling_bit = 0x3;
            break;
        case 64000:
            sampling_bit = 0xb;
            break;
        case 128000:
            sampling_bit = 0x8b;
            break;
        case 256000:
            sampling_bit = 0x4b;
            break;
        case 512000:
            sampling_bit = 0xcb;
            break;
        case 1024000:
            sampling_bit = 0xc5;
            break;
        case 22050:
            sampling_bit = 0x4;
            break;
        case 44100:
            sampling_bit = 0x0;
            break;
        case 88200:
            sampling_bit = 0x8;
            break;
        case 176400:
            sampling_bit = 0xc;
            break;
        case 352800:
            sampling_bit = 0xd;
            break;
        case 705600:
            sampling_bit = 0x8d;
            break;
        case 1411200:
            sampling_bit = 0x4d;
            break;
        case 24000:
            sampling_bit = 0x6;
            break;
        case 48000:
            sampling_bit = 0x2;
            break;
        case 96000:
            sampling_bit = 0xa;
            break;
        case 192000:
            sampling_bit = 0xe;
            break;
        case 384000:
            sampling_bit = 0x5;
            break;
        case 768000:
            sampling_bit = 0x9;
            break;
        case 1536000:
            sampling_bit = 0x45;
            break;
        default:
            sampling_bit = 0x2;
            break;
    }

    return sampling_bit;
}

static void _AUDIO_SetEarcEsMode (UINT32 samplingFreq)
{
    UINT32 sampling_bit = 0;
    UINT32 iec958csd0 = 0;
    UINT32 iec958csd1 = 0;
    UINT32 iec958csd4 = 0;
    UINT32 earc_dmac_config0 = 0;
    UINT32 earc_dmac_config1 = 0;
#if 0
    UINT32 earc_pll_bp_clk = 0;
#endif
    // Disable eARC TX DMAC audio datapath.
    EARC_LINK_WR (0x00C, 0x0);

    // Config eARC TX DMAC audio mode
    earc_dmac_config0 = gEarcDmacConfig0;
    earc_dmac_config0 |= 1 << 28;
    //earc_dmac_config0 |= 1 << 25;
    //earc_dmac_config0 |= 1 << 24;
    //earc_dmac_config0 |= 1 << 20;
    //earc_dmac_config0 |= 1 << 16;
    earc_dmac_config0 &= ~(1 << 8);     // EARCTX_DMAC_AUDIO_SOURCE_LAYOUT_QST
    if ((gEarcChannel == 8) || (gEarcChannel == 6))
        earc_dmac_config0 |= (1 << 8);  // 0:2-channel, 1:8-Channel
    earc_dmac_config0 &= ~(7);  // EARCTX_DMAC_AUDIO_MODE_QST   0:2-channel L-PCM, 6:Compressed Layout A, 7:Compressed Layout B
    if (audio_compressed_layout == 1)
    {
        earc_dmac_config0 |= 1 << 8;    // audio source layout 0 : 2-channel, 1 : 8-channel
        earc_dmac_config0 |= 7; // compressed layout B
    }
    else
        earc_dmac_config0 |= 6; // compressed layout A
    EARC_LINK_WR (0x004, earc_dmac_config0);
    gEarcDmacConfig0 = earc_dmac_config0;

    earc_dmac_config1 = gEarcDmacConfig1;
    earc_dmac_config1 &= ~(0xF << 8);
    sampling_bit = _AUDIO_GetDmacSamplingBit (samplingFreq);
    earc_dmac_config1 |= (sampling_bit << 8);
    earc_dmac_config1 &= ~(0x1);        // EARCTX_DMAC_PHY_BIPHASE_CLK_EN 0: disable
    EARC_LINK_WR (0x008, earc_dmac_config1);
    earc_dmac_config1 |= 0x1;   // EARCTX_DMAC_PHY_BIPHASE_CLK_EN 1:enable
    EARC_LINK_WR (0x008, earc_dmac_config1);
    gEarcDmacConfig1 = earc_dmac_config1;

    iec958csd0 = gEarcIec958csd0;
    iec958csd0 |= (0x1 << 1);   // 0:pcm, 1:es
    iec958csd0 &= ~(0x7 << 3);
    iec958csd0 &= ~(0xF << 20);
    iec958csd0 &= ~(0xCF << 24);        // 24-27, 30, 31
    sampling_bit = _AUDIO_GetIec958Csd0SamplingBit (samplingFreq);
    iec958csd0 |= sampling_bit << 24;
    EARC_LINK_WR (0x010, iec958csd0);
    gEarcIec958csd0 = iec958csd0;

    // compressed layout A/B
    iec958csd1 = gEarcIec958csd1;
    iec958csd1 &= ~(0xF << 12); // 0: compressed layout A, 7:compressed layout B
    if (audio_compressed_layout == 1)
        iec958csd1 |= 0x7 << 12;        // 0: compressed layout A, 7:compressed layout B
    EARC_LINK_WR (0x014, iec958csd1);
    gEarcIec958csd1 = iec958csd1;

    iec958csd4 = gEarcIec958csd4;
    iec958csd4 &= ~(0xFF << 8);
    EARC_LINK_WR (0x020, iec958csd4);
    gEarcIec958csd4 = iec958csd4;

    EARC_LINK_WR (0x024, 0x0);

#if 0
    earc_pll_bp_clk = EARC_PHY_RD (0x030);
    if (audio_compressed_layout == 1)
    {
        earc_pll_bp_clk |= 0x1; // 0:2-channel , 1:8-channel
    }
    EARC_PHY_WR (0x030, earc_pll_bp_clk);
    gEarcPllBpClk = earc_pll_bp_clk;
#endif
    // Enable eARC TX DMAC audio datapath.
    EARC_LINK_WR (0x00C, 0x1);
}

static void _AUDIO_SetEarcPcmMode (UINT32 samplingFreq)
{
    UINT32 sampling_bit = 0;
    UINT32 iec958csd0 = 0;
    UINT32 iec958csd1 = 0;
    UINT32 earc_dmac_config0 = 0;
    UINT32 earc_dmac_config1 = 0;
#if 0
    UINT32 earc_pll_bp_clk = 0;
#endif
    // Disable eARC TX DMAC audio datapath.
    EARC_LINK_WR (0x00C, 0x0);

    // Config eARC TX DMAC audio mode
    earc_dmac_config0 = gEarcDmacConfig0;
    earc_dmac_config0 &= ~(1 << 28);    // EARCTX_DMAC_ECC_CUV_SWAP_QST
    //earc_dmac_config0 &= ~(1 << 25);  // EARCTX_DMAC_ECC_OUTPUT_BITORDER_QST
    //earc_dmac_config0 &= ~(1 << 24);  // EARCTX_DMAC_ECC_CALC_BITORDER_QST
    //earc_dmac_config0 &= ~(3 << 20);  // EARCTX_DMAC_COMP_B_VBIT_OVR_VALUE_QST
    //earc_dmac_config0 &= ~(1 << 16);    // EARCTX_DMAC_I2S_BPCUV_EN_QST
    earc_dmac_config0 &= ~(1 << 8);     // EARCTX_DMAC_AUDIO_SOURCE_LAYOUT_QST
    if ((gEarcChannel == 8) || (gEarcChannel == 6))
        earc_dmac_config0 |= (1 << 8);  // 0:2-channel, 1:8-Channel
    earc_dmac_config0 &= ~(7);  // EARCTX_DMAC_AUDIO_MODE_QST   0:2-channel L-PCM, 6:Compressed Layout A, 7:Compressed Layout B
    if ((gEarcChannel == 8) || (gEarcChannel == 6))
        earc_dmac_config0 |= (1);       // 0:2-channel, 1:8-Channel
    EARC_LINK_WR (0x004, earc_dmac_config0);
    gEarcDmacConfig0 = earc_dmac_config0;

    earc_dmac_config1 = gEarcDmacConfig1;
    earc_dmac_config1 &= ~(0xF << 8);
    sampling_bit = _AUDIO_GetDmacSamplingBit (samplingFreq);
    earc_dmac_config1 |= (sampling_bit << 8);
    earc_dmac_config1 &= ~(0x1);        // EARCTX_DMAC_PHY_BIPHASE_CLK_EN 0: disable
    EARC_LINK_WR (0x008, earc_dmac_config1);
    earc_dmac_config1 |= 0x1;   // EARCTX_DMAC_PHY_BIPHASE_CLK_EN 1:enable
    EARC_LINK_WR (0x008, earc_dmac_config1);
    gEarcDmacConfig1 = earc_dmac_config1;

    iec958csd0 = gEarcIec958csd0;
    iec958csd0 &= ~(0x7 << 3);
    if ((gEarcChannel == 8) || (gEarcChannel == 6))
        iec958csd0 |= (0x4 << 3);
    iec958csd0 &= ~(0xF << 20);
    if ((gEarcChannel == 8) || (gEarcChannel == 6))
    {
        if ((gEarcAcmod == 0) || (gEarcAcmod == 2))
            iec958csd0 |= (0x2 << 20);
        else if (gEarcAcmod == 7)
            iec958csd0 |= (0x6 << 20);
        else
            iec958csd0 |= (0x8 << 20);
    }
    else
        iec958csd0 |= (0x2 << 20);
    iec958csd0 &= ~(0x1 << 1);
    iec958csd0 &= ~(0xCF << 24);        // 24-27, 30, 31
    sampling_bit = _AUDIO_GetIec958Csd0SamplingBit (samplingFreq);
    iec958csd0 |= sampling_bit << 24;   // set bit 0-3(24-27 bit0011000)
    EARC_LINK_WR (0x010, iec958csd0);
    gEarcIec958csd0 = iec958csd0;

    // compressed layout A/B
    iec958csd1 = gEarcIec958csd1;
    iec958csd1 &= ~(0xF << 12); // 0: compressed layout A, 7:compressed layout B
    if ((gEarcChannel == 8) || (gEarcChannel == 6))
        iec958csd1 |= (0x7 << 12);      // 0x0: 0x2, 7:8, 0xB:16, 0x3:32
    else if (gEarcChannel == 16)
        iec958csd1 |= (0xB << 12);      // 0x0: 0x2, 7:8, 0xB:16, 0x3:32
    else if (gEarcChannel == 32)
        iec958csd1 |= (0x3 << 12);      // 0x0: 0x2, 7:8, 0xB:16, 0x3:32
    EARC_LINK_WR (0x014, iec958csd1);
    EARC_LINK_WR (0x024, 0x0);
    gEarcIec958csd1 = iec958csd1;
#if 0
    earc_pll_bp_clk = EARC_PHY_RD (0x030);
    earc_pll_bp_clk &= ~(0x1);  // 0:2-channel , 1:8-channel
    EARC_PHY_WR (0x030, earc_pll_bp_clk);
    gEarcPllBpClk = earc_pll_bp_clk;
#endif
    // Enable eARC TX DMAC audio datapath.
    EARC_LINK_WR (0x00C, 0x1);
}

void MIXED_IP_AUDIO_SetEarcOutputFormat (LX_AUD_MASTER_IEC_OUT_T outputFormat,
    LX_AUD_SAMPLING_FREQ_T samplingFreq)
{
    gEarcOutputFormat = outputFormat;
    gEarcOutputSamplingFreq = samplingFreq;

    if (outputFormat == LX_AUD_MASTER_IEC_OUT_PCM)
        _AUDIO_SetEarcPcmMode (samplingFreq);
    else
        _AUDIO_SetEarcEsMode (samplingFreq);

    _AUDIO_MonitorEarcLock ();

    AUD_KDRV_INFO ("eARC Output Format : %d, %d\n", outputFormat, samplingFreq);
}

void MIXED_IP_AUDIO_SetEarcMute (BOOLEAN bOnOff)
{
    UINT32 iec958csd4 = 0;

    // Assert Channel Status Mute bit.
    iec958csd4 = gEarcIec958csd4;
    if (bOnOff)
        iec958csd4 |= 1 << 18;
    else
        iec958csd4 &= ~(1 << 18);

    EARC_LINK_WR (0x020, iec958csd4);
    gEarcIec958csd4 = iec958csd4;
    EARC_LINK_WR (0x024, 0);

    AUD_KDRV_MIP_DEBUG ("eARC Mute : %d\n", bOnOff);
}

void MIXED_IP_AUDIO_SetEarcAudioMode (UINT32 audioMode)
{
    UINT32 iec958csd1 = 0;
    UINT32 earc_dmac_config0 = 0;

    // Config eARC TX DMAC audio mode
    earc_dmac_config0 = gEarcDmacConfig0;
    earc_dmac_config0 &= ~(7);  // EARCTX_DMAC_AUDIO_MODE_QST   0:2-channel L-PCM, 6:Compressed Layout A, 7:Compressed Layout B
    earc_dmac_config0 |= audioMode;
    EARC_LINK_WR (0x004, earc_dmac_config0);
    gEarcDmacConfig0 = earc_dmac_config0;

    // compressed layout A/B
    iec958csd1 = gEarcIec958csd1;
    iec958csd1 &= ~(0xF << 12); // 0: compressed layout A, 7:compressed layout B
    if (audioMode == 7)
        iec958csd1 |= (0x7 << 12);      // 0: compressed layout A, 7:compressed layout B
    EARC_LINK_WR (0x014, iec958csd1);
    gEarcIec958csd1 = iec958csd1;

    EARC_LINK_WR (0x024, 0x0);

    _AUDIO_MonitorEarcLock ();

    AUD_KDRV_MIP_DEBUG ("eARC config : am(%d)\n", audioMode);
}

void MIXED_IP_AUDIO_SetEarcChannel (UINT32 channel, UINT32 acmod)
{
    UINT32 iec958csd0 = 0;
    UINT32 iec958csd1 = 0;
    UINT32 iec958csd4 = 0;
    UINT32 earc_dmac_config0 = 0;
    UINT32 earc_dmac_config1 = 0;
    UINT32 earc_pll_bp_clk = 0;
    UINT32 sampling_bit = 0;

    gEarcChannel = channel;
    gEarcAcmod = acmod;

    // Config eARC TX DMAC audio mode
    earc_dmac_config0 = gEarcDmacConfig0;
    earc_dmac_config0 &= ~(1 << 8);     // EARCTX_DMAC_AUDIO_SOURCE_LAYOUT_QST
    if ((channel == 8) || (channel == 6))
        earc_dmac_config0 |= (1 << 8);  // 0:2-channel, 1:8-Channel
    earc_dmac_config0 &= ~(0x7);        // EARCTX_DMAC_AUDIO_MODE_QST
    if (gEarcOutputFormat == 0)
    {
        if ((channel == 8) || (channel == 6))
            earc_dmac_config0 |= (1);   // 0:2-channel, 1:8-Channel
    }
    else
    {
        if (audio_compressed_layout == 1)
        {
            earc_dmac_config0 |= 1 << 8;        // audio source layout 0 : 2-channel, 1 : 8-channel
            earc_dmac_config0 |= 7;     // compressed layout B
        }
        else
            earc_dmac_config0 |= 6;     // compressed layout A
    }
    EARC_LINK_WR (0x004, earc_dmac_config0);
    gEarcDmacConfig0 = earc_dmac_config0;

    earc_dmac_config1 = gEarcDmacConfig1;
    earc_dmac_config1 &= ~(0xf << 12);
    if ((channel == 8) || (channel == 6))
    {
        if ((acmod == 0) || (acmod == 2))
            earc_dmac_config1 |= (0x0 << 12);   // 0:2, 2:6, 3:8, 4:12, 5:16, 6:32
        if (acmod == 7)
            earc_dmac_config1 |= (0x2 << 12);   // 0:2, 2:6, 3:8, 4:12, 5:16, 6:32
        else
            earc_dmac_config1 |= (0x3 << 12);   // 0:2, 2:6, 3:8, 4:12, 5:16, 6:32
    }
    earc_dmac_config1 &= ~(0x1);        // EARCTX_DMAC_PHY_BIPHASE_CLK_EN 0: disable
    EARC_LINK_WR (0x008, earc_dmac_config1);
    earc_dmac_config1 |= 0x1;   // EARCTX_DMAC_PHY_BIPHASE_CLK_EN 1:enable
    EARC_LINK_WR (0x008, earc_dmac_config1);
    gEarcDmacConfig1 = earc_dmac_config1;

    iec958csd0 = gEarcIec958csd0;
    iec958csd0 &= ~(0x7 << 3);
    if (gEarcOutputFormat == 0)
    {
        if ((channel == 8) || (channel == 6))
            iec958csd0 |= (0x4 << 3);
    }
    iec958csd0 &= ~(0xF << 20);
    if (gEarcOutputFormat == 0)
    {
        if ((channel == 8) || (channel == 6))
        {
            if ((acmod == 0) || (acmod == 2))
                iec958csd0 |= (0x2 << 20);
            else if (acmod == 7)
                iec958csd0 |= (0x6 << 20);
            else
                iec958csd0 |= (0x8 << 20);
        }
        else
            iec958csd0 |= (0x2 << 20);
    }
    iec958csd0 &= ~(0xCF << 24);        // 24-27, 30, 31
    sampling_bit = _AUDIO_GetIec958Csd0SamplingBit (gEarcOutputSamplingFreq);
    iec958csd0 |= sampling_bit << 24;   // set bit 0-3(24-27 bit0011000)
    EARC_LINK_WR (0x010, iec958csd0);
    gEarcIec958csd0 = iec958csd0;
    iec958csd1 = gEarcIec958csd1;
    iec958csd1 &= ~(0xF << 12);
    if (gEarcOutputFormat == 0)
    {
        if ((channel == 8) || (channel == 6))
            iec958csd1 |= (0x7 << 12);  // 0x0: 0x2, 7:8, 0xB:16, 0x3:32
        else if (channel == 16)
            iec958csd1 |= (0xB << 12);  // 0x0: 0x2, 7:8, 0xB:16, 0x3:32
        else if (channel == 32)
            iec958csd1 |= (0x3 << 12);  // 0x0: 0x2, 7:8, 0xB:16, 0x3:32
    }
    else
    {
        if (audio_compressed_layout == 1)
            iec958csd1 |= (0x7 << 12);  // 0: compressed layout A, 7:compressed layout B
    }
    EARC_LINK_WR (0x014, iec958csd1);
    gEarcIec958csd1 = iec958csd1;
    iec958csd4 = gEarcIec958csd4;
    iec958csd4 &= ~(0xFF << 8);
    if (gEarcOutputFormat == 0)
    {
        if ((channel == 8) || (channel == 6))
        {
            if ((acmod == 0) || (acmod == 2))
                iec958csd4 |= (0x0 << 8);
            else if (acmod == 7)
                iec958csd4 |= (0x0B << 8);
            else
                iec958csd4 |= (0x13 << 8);
        }
    }
    EARC_LINK_WR (0x020, iec958csd4);
    gEarcIec958csd4 = iec958csd4;
    EARC_LINK_WR (0x024, 0x0);

    earc_pll_bp_clk = EARC_PHY_RD (0x030);
    earc_pll_bp_clk &= ~(0x1);  // 0:2-channel , 1:8-channel
    if ((channel == 8) || (channel == 6))
        earc_pll_bp_clk |= 0x1; // 0:2-channel , 1:8-channel
    EARC_PHY_WR (0x030, earc_pll_bp_clk);
    gEarcPllBpClk = earc_pll_bp_clk;

    _AUDIO_MonitorEarcLock ();

    AUD_KDRV_INFO ("eARC channel : (ch)%d, acmod :%d\n", channel, acmod);
    AUD_KDRV_MIP_DEBUG ("eARC dmac config: %08x, %08x\n", earc_dmac_config0, earc_dmac_config1);
}

void MIXED_IP_AUDIO_SetEarcChannelStatus (LX_HDMI_AUDIO_INFO_CHANNEL_STATUS_T * pChannelStatus)
{
    UINT32 iec958csd0 = 0;
    UINT32 iec958csd1 = 0;
#if 0
    UINT32 channel = 0;
    UINT32 i = 0;
#endif
    if (pChannelStatus == NULL)
        AUD_KDRV_ERROR ("pChannelStatus is NULL.\n");
#if 0
    iec958csd0 = gEarcIec958csd0;
    gEarcIec958csd0 = iec958csd0;
    iec958csd0 = pChannelStatus->subpacket[0][0];
    EARC_LINK_WR (0x010, iec958csd0);

    iec958csd1 = gEarcIec958csd1;
    gEarcIec958csd1 = iec958csd1;
    iec958csd1 = pChannelStatus->subpacket[0][1];
    EARC_LINK_WR (0x014, iec958csd1);

    for (i = 0; i < 8; i++)
    {
        if (pChannelStatus->subpacket[i][0])
        {
            AUD_KDRV_NOTI ("subpagetest(%d, 0x%08x)\n", i, pChannelStatus->subpacket[i][0]);
            channel++;
        }
    }
#endif
    AUD_KDRV_MIP_DEBUG ("eARC channel status: %08x, %08x\n", iec958csd0, iec958csd1);
}

static void _AUDIO_EnableDmac (unsigned long arg)
{
    // Enable eARC TX DMAC audio datapath.
    // only when earc on.
    if (gAudMixedIpEarcOnOff)
    {
        EARC_LINK_WR (0x00C, 0x1);
        AUD_KDRV_MIP_DEBUG ("Enable DMAC.\n");
    }
}

static DEFINE_TIMER (_gEnableDmacTimer, _AUDIO_EnableDmac, 0, 0);

void MIXED_IP_AUDIO_ClearEarcInterrupt (UINT32 intStatus)
{
    if (intStatus & 0x2)
    {
        // Disable eARC TX DMAC audio datapath.
        EARC_LINK_WR (0x00C, 0x0);

        // Enable eARC TX DMAC audio datapath.
        mod_timer (&_gEnableDmacTimer, jiffies + msecs_to_jiffies (1));
    }
    AUD_KDRV_MIP_DEBUG ("eARC Int status: %08x\n", intStatus);
}

/** @} */
