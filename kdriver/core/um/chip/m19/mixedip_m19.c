/*
  SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
  Copyright(c) 2013 by LG Electronics Inc.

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
 *  @author   Jong-Sang Oh(jongsang.oh@lge.com)
 *  @version  1.0
 *  @date   2016.03.02
 *  note    Additional information.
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
#include <asm/uaccess.h>
#include <asm/io.h>
#include "os_util.h"            //for alloc functions

#include "audio_cfg.h"
#include "audio_kapi.h"
#include "audio_drv.h"
#include "master.h"
#include "audio_imc_func.h"

#include "debug_util.h"
#include "hal_mixedIP.h"
#include "hal.h"


/*----------------------------------------------------------------------------------------
  Constant Definitions
----------------------------------------------------------------------------------------*/
#define M19_CTOP_SYN_REG_BASE   0xC930E000

//define MUTE On/Off debug print
//#define ENABLE_MUTE_DEBUG

//390Mhz(EMMC 195Mhz)
/* define M19B0 DTO_A Clock Normal Value. */
#define M19A0_DTO_A_CLOCK_48KHZ             0x1021C6B8
#define M19A0_DTO_A_CLOCK_44_1KHZ           0x0ED23B5F
#define M19A0_DTO_A_CLOCK_32KHZ             0x0AC12F25

/* define M19B0 DTO_A Clock Step Value. */
/* DTO Base clock : M16 : 351Mhz, M19 : 390Mhz ==> 351/390 = 0.900 */
#define M19A0_DTO_A_CLOCK_STEP_48KHZ        0x2FB8      //13574.22
#define M19A0_DTO_A_CLOCK_STEP_44_1KHZ      0x2FB8      //13574.22
#define M19A0_DTO_A_CLOCK_STEP_32KHZ        0x2FB8      //13574.22

// DTO Clock : 390Mhz, eARC DTO clock : 1008Mhz(wonhee.kim, 2018.04.23)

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
extern AUD_ARC_CLOCK_SRC_T gAudArcClockSrc;

/*----------------------------------------------------------------------------------------
  global Variables
----------------------------------------------------------------------------------------*/
UINT32 gDtoClockMultiply_M19A0 = 1;


/*----------------------------------------------------------------------------------------
  Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
  Static Variables
----------------------------------------------------------------------------------------*/
//Current ADEC Clock Source Setting
static LX_AUD_CLOCK_SRC_T gAdecClockSource_M19A0 = LX_AUD_CLOCK_UNKNOWN;

//Current SRC Input Sampling Frequency Setting
static LX_AUD_SAMPLING_FREQ_T gAdecSrcFreq_M19A0 = LX_AUD_SAMPLING_FREQ_NONE;

//Current SPDIF Sampling Frequency Setting
static LX_AUD_SAMPLING_FREQ_T gAdecSpdifFreq_M19A0 = LX_AUD_SAMPLING_FREQ_NONE;

//Current SPDIF Sampling Frequency Setting
static LX_AUD_SAMPLING_FREQ_T gAdecArcFreq_M19A0 = LX_AUD_SAMPLING_FREQ_NONE;

//Current SPDIF DTO Rate Setting
static UINT32 gAdecSpdifDtoRate_M19A0 = DTO_A_CLOCK_UNKNOWN;

//Current SPDIF DTO Rate Setting
static UINT32 gAdecArcDtoRate_M19A0 = DTO_A_CLOCK_UNKNOWN;

//Current ADEC SPDIF Output Type
static LX_AUD_MASTER_SPDIF_OUTPUT_T gAdecSpdifOutput_M19A0 = LX_AUD_MASTER_SPDIF_PCM;

//Current ATOP SYN Mapped Address
static volatile UINT32 *gAudATOPMappedAddr_M19A0 = NULL;

/*========================================================================================
  Implementation Group
========================================================================================*/
/**
 *  M19A0_ANALOG_ReadRegister
 *
 *  @parm UINT32 *
 *  @return int
*/
int M19A0_ANALOG_ReadRegister (UINT32 addr, UINT32 * pValue)
{
    if (gAudATOPMappedAddr_M19A0 == NULL)
        gAudATOPMappedAddr_M19A0 =
            (UINT32 *) ioremap (M19_CTOP_SYN_REG_BASE, sizeof (MIP_DIG_REG_M19_T));

    *pValue = ioread32 ((void *) gAudATOPMappedAddr_M19A0 + addr);

    return RET_OK;
}

/**
 *  M19A0_ANALOG_WriteRegister
 *
 *  @parm UINT32 *
 *  @return int
*/
int M19A0_ANALOG_WriteRegister (UINT32 addr, UINT32 value)
{
    if (gAudATOPMappedAddr_M19A0 == NULL)
        gAudATOPMappedAddr_M19A0 =
            (UINT32 *) ioremap (M19_CTOP_SYN_REG_BASE, sizeof (MIP_DIG_REG_M19_T));

    iowrite32 (value, (void *) gAudATOPMappedAddr_M19A0 + addr);

    return RET_OK;
}

/**
 * Initializes the clock and reset module register value.
 * @see ADEC_Init
*/
int MIXED_IP_AUDIO_InitClockRegisters (void)
{
    //Initialize clock registers.
    //clock setting for APLL block
    /*-----------------------------------------------------------------------------------------
    0xC930_E428    ctop_bmc_r10 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, ctop_bmc_r10);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r10, apll_dco_lpf, 0x1);   // LPF cutoff frequency control pin.(Default=01)  00 : Fcutoff=24MHz   01 : Fcutoff=15.2MHz  11 : Fcutoff=8.8 MHz
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r10, apll_dco_test, 0);    // DCO ROM test pin
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r10, apll_dco_fcw, 0x46500);       // Frequency control word (Fin: 162MHz, Fout: 18.432MHz)
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, ctop_bmc_r10);

    /*-----------------------------------------------------------------------------------------
    0xC930_E42C    ctop_bmc_r11 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, ctop_bmc_r11);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_dco_rstb, 0);    // DCO Power down pin
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_rstb, 0);        // Digital Part Reset
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_pdb, 0); // Analog & digital block power down pin
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_dco_g, 0x3);     // DAC output swing control pin(Default = 011)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_od, 0x3);        // Divde 16 : Value of output divider(low for Audio PLL application)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_ci, 0x4);        // Icp Control for CP
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_test, 0x3);      // DCO Bypass Signal
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_cpc, 0); // Charge Pump Selection
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_cont, 1);        // Loop Filter Selection
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, ctop_bmc_r11);

    //clock DCO value setting for aad/btsc block
    /*-----------------------------------------------------------------------------------------
    0xC930_E468    aad_afe_00 ''
    -----------------------------------------------------------------------------------------*/
    //AAD_ADC_SEL_REF[1:0] = 00  :  1.0V
    //AAD_ADC_SEL_REF[1:0] = 01  :  1.2V
    //AAD_ADC_SEL_REF[1:0] = 10  :  1.4V
    //AAD_ADC_SEL_REF[1:0] = 11  :  1.6V
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, aad_afe_00);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_00, aad_adc_selref, 0x2);   // ADC reference voltage range selection
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_00, aad_adc_pdb, 0);        // Power Down mode
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_00, aad_adcclk_test, 0);    // SPLL clock output or ADC clock input test mode (test:1, normal:0)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_00, aad_adc_ibias_res, 0x5);        // ADC bias current control(don't use BIAS)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_00, aad_adc_rvs, 0);        // ADC output data direction change
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_00, aad_adc_rot, 0x0);      // ADC output data circular shifting
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, aad_afe_00);

    /*-----------------------------------------------------------------------------------------
    0xC930_E46C    aad_afe_01 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, aad_afe_01);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_01, aad_pll_ci, 0x4);       // ADC reference voltage range selection
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_01, aad_pll_pdb, 0);        // Power Down mode
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_01, aad_pll_rstb, 0);       // SPLL Clock Outout
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_01, aad_pll_test, 0x3);     // ADC bias current control
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, aad_afe_01);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    //clock resetting for APLL/AAD_AFE block
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, ctop_bmc_r11);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_pdb, 0); // Analog & digital block power down pin
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, ctop_bmc_r11);

    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, aad_afe_00);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_00, aad_adc_pdb, 0);        // Power Down mode
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, aad_afe_00);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, ctop_bmc_r11);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_rstb, 0);        // Digital Part Reset
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, ctop_bmc_r11);

    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, aad_afe_01);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_01, aad_pll_pdb, 0);        // Power Down mode
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, aad_afe_01);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, ctop_bmc_r11);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_dco_rstb, 0);    // DCO Power down pin
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, ctop_bmc_r11);

    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, aad_afe_01);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_01, aad_pll_rstb, 0);       // SPLL Clock Outout
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, aad_afe_01);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    //clock resetting for APLL/AAD_AFE block
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, ctop_bmc_r11);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_dco_rstb, 1);    // DCO Power down pin
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, ctop_bmc_r11);

    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, aad_afe_01);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_01, aad_pll_rstb, 1);       // SPLL Clock Outout
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, aad_afe_01);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, ctop_bmc_r11);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_rstb, 1);        // Digital Part Reset
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, ctop_bmc_r11);

    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, aad_afe_01);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_01, aad_pll_pdb, 1);        // Power Down mode
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, aad_afe_01);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, ctop_bmc_r11);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_pdb, 1); // Analog & digital block power down pin
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, ctop_bmc_r11);

    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, aad_afe_00);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_00, aad_adc_pdb, 1);        // Power Down mode
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, aad_afe_00);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    //clock resetting for AAD_AFE block
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, aad_afe_01);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_01, aad_pll_rstb, 0);       // SPLL Clock Outout
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, aad_afe_01);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, aad_afe_01);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_01, aad_pll_rstb, 1);       // SPLL Clock Outout
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_01, aad_pll_pdb, 1);        // Power Down mode
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, aad_afe_01);

    //Select a ABB SIF input
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, aad_afe_00);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_00, aad_adc_selsif, 0x1);   // AAD input selection (0: from internal DAC, 1: from external SIF)
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, aad_afe_00);

    //Setting Audio Clock Mux
    //Read clock mux reg.
    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr02);
    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr03);
    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr04);
    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr05);

    // Use A-PLL clock
    // AClk Mux : 0:AAD-PLL, 1:Audio-PLL, 2:HDMI0,    3:HDMI1 ,  4:HDMI2,  5:HDMI3,
    //            6:A-DTO1,  7:A-DTO2,    8:A-DTO3,   9:A-DTO4,
    // AClk Div : 000:Bypass,100:1/2      101: 1/4, 110: 1/8, 111: 1/2   (100(bit2):Divide Enable)

    //audioclk_out : SPK
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr02, aclk_mux1_src, 0);        // 0:AAD-PLL
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr02, aclk_mux1_div, 0 + 4);    // 0:1/2, 4 : Enable

    //ADC : MixedIP
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr02, aclk_mux2_src, 1);        // 1:Audio-PLL
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr02, aclk_mux2_div, 0);        // 0:bypass

    //SPK(fs20clk)
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr02, aclk_mux3_src, 1);        // 1:Audio-PLL
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr02, aclk_mux3_div, 0 + 4);    // 0:1/2, 4 : Enable

    //SPDIF(fs21clk)
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr02, aclk_mux4_src, 6);        // 6:A-DTO(A-DTO1)
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr02, aclk_mux4_div, 0 + 4);    // 0:1/2, 4 : Enable

    //HP(fs25clk)
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr03, aclk_mux7_src, 1);        // 1:A-PLL
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr03, aclk_mux7_div, 0 + 4);    // 0:1/2, 4 : Enable

    //audioclk_out_sub : HP
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr03, aclk_mux8_src, 1);        // 1:A-PLL
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr03, aclk_mux8_div, 0 + 4);    // 0:1/2, 4 : Enable

    //DAC0(HP) : MixedIP
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr04, aclk_mux9_src, 1);        // 1:A-PLL
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr04, aclk_mux9_div, 0);        // 0:bypass

    //?? audclk_out_sub : HP(swrst_audclk_out2)
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr04, aclk_mux11_src, 0);       // 0:AAD-PLL
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr04, aclk_mux11_div, 0 + 4);   // 0:1/2, 4 : Enable

    //?? audclk_out : SPK (swrst_audclk_out_sub2)
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr04, aclk_mux12_src, 0);       // 0:AAD-PLL
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr04, aclk_mux12_div, 0 + 4);   // 0:1/2, 4 : Enable

    //ARC(fs22clk)
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr05, aclk_mux13_src, 7);       // 7:A-DTO(A-DTO2)
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr05, aclk_mux13_div, 0 + 4);   // 0:1/2, 4 : Enable

    //Write clock mux reg.
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr02);
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr03);
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr04);
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr05);

    //Setting A-DTO 1 clock for CTOP Control.
    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr06);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr06, adto1_add_value, M19A0_DTO_A_CLOCK_48KHZ);
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr06);

    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr07);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr07, adto1_err_value, 0x0);
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr07);

    //Setting A-DTO 2 clock for CTOP Control.
    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr08);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr08, adto2_add_value, M19A0_DTO_A_CLOCK_48KHZ);
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr08);

    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr09);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr09, adto2_err_value, 0x0);
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr09);

    //Enable D-DTO clock for CTOP Control for toggle.
    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr07);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr07, sync_update_adto1, 0x0);
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr07);

    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr09);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr09, sync_update_adto2, 0x0);
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr09);

    //Enable D-DTO clock for CTOP Control for toggle.
    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr07);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr07, sync_update_adto1, 0x1);
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr07);

    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr09);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr09, sync_update_adto2, 0x1);
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr09);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    //SW reset setting for mixed-IP block
    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr01);

    //Reset Audio Input Clcok.
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_auad, 0);

    //Reset AAD Input Clcok.
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_fs00, 0);

    //Reset Audio OUT2 Input Clcok.
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_audclk_out2, 0);

    //Reset ADC/A-DTO Input Clcok.
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_audclk_out_sub2, 0);        //SPK sub I2S clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_adto4, 1);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_adto3, 1);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_adto2, 0);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_adto1, 0);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_aclk_mux2, 0);

    //SW reset setting for Audio Clock block
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_audclk_out, 0);     //D-AMP I2S clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_aud_fs20clk, 0);    //SPK I2S clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_aud_fs21clk, 0);    //SPDIF clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_aud_fs22clk, 0);    //ARC clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_aud_fs23clk, 1);    //SRC 0 clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_aud_fs24clk, 1);    //SRC 1 clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_aud_fs25clk, 0);    //HP I2S clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_audclk_out_sub, 0); //HP DAC0 sub I2S clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_auda_f256fs_clk0, 0);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_f256fs_src, 0);     //0 : Normal, 1 : Soft_reset(AAD PLL클럭으로 부터 1/6 분주 클럭의 reset)

    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr01);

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

    AUD_KDRV_MIP_DEBUG ("MIXED_IP_AUDIO_InitClockRegisters\n");
    return RET_OK;
}

/**
 * Resets the clock register value.
 * @see ADEC_Init
*/
int MIXED_IP_AUDIO_ResetClockRegisters (void)
{
    //clock resetting for APLL block
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, ctop_bmc_r11);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_pdb, 0); // Analog & digital block power down pin
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, ctop_bmc_r11);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, ctop_bmc_r11);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_rstb, 0);        // Digital Part Reset
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, ctop_bmc_r11);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, ctop_bmc_r11);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_dco_rstb, 0);    // DCO Power down pin
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, ctop_bmc_r11);

    //SW reset setting for mixed-IP block
    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr01);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_auad, 1);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_fs00, 1);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_audclk_out2, 1);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_audclk_out_sub2, 1);        //SPK sub I2S clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_adto2, 1);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_adto1, 1);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_aclk_mux2, 1);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_audclk_out, 1);     //D-AMP I2S clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_aud_fs20clk, 1);    //SPK I2S clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_aud_fs21clk, 1);    //SPDIF clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_aud_fs22clk, 1);    //ARC clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_aud_fs25clk, 1);    //HP I2S clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_audclk_out_sub, 1); //HP DAC0 sub I2S clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_auda_f256fs_clk0, 1);
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr01);

    //add delay for clock setting
    udelay (MIXEDIP_RESET_DELAY_100US * 2);

    //clock resetting for APLL block
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, ctop_bmc_r11);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_dco_rstb, 1);    // DCO Power down pin
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, ctop_bmc_r11);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, ctop_bmc_r11);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_rstb, 1);        // Digital Part Reset
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, ctop_bmc_r11);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, ctop_bmc_r11);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_pdb, 1); // Analog & digital block power down pin
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, ctop_bmc_r11);

    //SW reset setting for mixed-IP block
    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr01);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_auad, 0);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_fs00, 0);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_audclk_out2, 0);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_audclk_out_sub2, 0);        //SPK sub I2S clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_adto2, 0);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_adto1, 0);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_aclk_mux2, 0);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_audclk_out, 0);     //D-AMP I2S clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_aud_fs20clk, 0);    //SPK I2S clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_aud_fs21clk, 0);    //SPDIF clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_aud_fs22clk, 0);    //ARC clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_aud_fs25clk, 0);    //HP I2S clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_audclk_out_sub, 0); //HP DAC0 sub I2S clock
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_auda_f256fs_clk0, 0);
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr01);

    AUD_KDRV_ERROR ("MIXED_IP_AUDIO_ResetClockRegisters\n");
    return RET_OK;
}

/**
 * Resets the AAD clock register value.
 * @see ADEC_Init
*/
int MIXED_IP_AUDIO_ResetAADClockRegisters (void)
{
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, aad_afe_00);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_00, aad_adc_pdb, 0);        // Power Down mode
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, aad_afe_00);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, aad_afe_01);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_01, aad_pll_pdb, 0);        // Power Down mode
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, aad_afe_01);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, aad_afe_01);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_01, aad_pll_rstb, 0);       // SPLL Clock Outout
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, aad_afe_01);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, aad_afe_01);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_01, aad_pll_rstb, 1);       // SPLL Clock Outout
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, aad_afe_01);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, aad_afe_01);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_01, aad_pll_pdb, 1);        // Power Down mode
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, aad_afe_01);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, aad_afe_00);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_00, aad_adc_pdb, 1);        // Power Down mode
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, aad_afe_00);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    //clock resetting for AAD_AFE block
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, aad_afe_01);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_01, aad_pll_rstb, 0);       // SPLL Clock Outout
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, aad_afe_01);

    //delay before sw reset control
    udelay (MIXEDIP_RESET_DELAY_100US);

    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, aad_afe_01);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_01, aad_pll_rstb, 1);       // SPLL Clock Outout
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, aad_afe_01, aad_pll_pdb, 1);        // Power Down mode
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, aad_afe_01);

    AUD_KDRV_ERROR ("MIXED_IP_AUDIO_ResetAADClockRegisters\n");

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

    //Check previous clock source
    if (g_AudKdrv.bInitDone == TRUE && gAdecSrcFreq_M19A0 == ui32SrcFreq
        && gAdecClockSource_M19A0 == ui8AdecClockSrc && gAdecSpdifOutput_M19A0 == spdifOutput)
    {
        AUD_KDRV_MIP_DEBUG ("MIXED_IP_AUDIO_SetClockSource : same freq = %d, src = %d\n",
            ui32SrcFreq, ui8AdecClockSrc);
        return RET_OK;
    }

    //Set default SPDIF sampling frequency to 48Khz
    (void) MIXED_IP_AUDIO_SetSPDIFSamplingFreq (LX_AUD_SAMPLING_FREQ_48_KHZ,
        gAdecSpdifDtoRate_M19A0);
    (void) MIXED_IP_AUDIO_SetARCSamplingFreq (LX_AUD_SAMPLING_FREQ_48_KHZ, gAdecArcDtoRate_M19A0);

    //Save current SRC frequency
    gAdecSrcFreq_M19A0 = ui32SrcFreq;

    //Save current clock source
    gAdecClockSource_M19A0 = ui8AdecClockSrc;

    //Save current SPDIF Output
    gAdecSpdifOutput_M19A0 = spdifOutput;

    AUD_KDRV_MIP_DEBUG ("MIXED_IP_AUDIO_SetClockSource : %d\n", ui8AdecClockSrc);
    return RET_OK;
}

/**
 * Sets a PCM Clock frequency and Rate to sync with SPDIF clock for SPDIF output.
 * @see ADEC_DRV_InitModule
*/
int MIXED_IP_AUDIO_SetSPDIFSamplingFreq (LX_AUD_SAMPLING_FREQ_T ui32SamplingFreq, UINT32 dtoRate)
{
    UINT32 dtoClockValue;

    /* Check a DTO_A Tap Max. and Min Value. */
    if (dtoRate >= DTO_A_CLOCK_MAX_TAP_VALUE)
    {
        dtoRate = DTO_A_CLOCK_MAX_TAP_VALUE;
    }
    else if (dtoRate >= DTO_A_TABLE_HIGH_TO_LOW_VALUE)
    {
        /* Check a previous value to decrease speedly. */
        if (dtoRate < gAdecSpdifDtoRate_M19A0)
        {
            dtoRate -= DTO_A_CLOCK_HIGH_TAP_VALUE;
            AUD_KDRV_INFO
                ("MIXED_IP_AUDIO_SetSPDIFSamplingFreq : freq = %dHz, HIGH_TO_LOW rate = %d\n",
                ui32SamplingFreq, dtoRate);
        }
        else
        {
            AUD_KDRV_INFO ("MIXED_IP_AUDIO_SetSPDIFSamplingFreq : freq = %dHz, MAX rate = %d\n",
                ui32SamplingFreq, dtoRate);
        }
    }
    else if (dtoRate <= DTO_A_CLOCK_MIN_TAP_VALUE)
    {
        dtoRate = DTO_A_CLOCK_MIN_TAP_VALUE;
    }
    else if (dtoRate <= DTO_A_TABLE_LOW_TO_HIGH_VALUE)
    {
        /* Check a previous value to decrease speedly. */
        if (dtoRate > gAdecSpdifDtoRate_M19A0)
        {
            dtoRate += DTO_A_CLOCK_LOW_TAP_VALUE;
            AUD_KDRV_INFO
                ("MIXED_IP_AUDIO_SetSPDIFSamplingFreq : freq = %dHz, LOW_TO_HIGH rate = %d\n",
                ui32SamplingFreq, dtoRate);
        }
        else
        {
            AUD_KDRV_INFO ("MIXED_IP_AUDIO_SetSPDIFSamplingFreq : freq = %dHz, MIN rate = %d\n",
                ui32SamplingFreq, dtoRate);
        }
    }
    else
    {
        //Set a SPDIF DTO rate table and Rate for IPC.
        if (dtoRate <= DTO_A_TABLE_MIN_VALUE)
        {
            AUD_KDRV_INFO ("MIXED_IP_AUDIO_SetSPDIFSamplingFreq : freq = %dHz, MIN rate = %d\n",
                ui32SamplingFreq, dtoRate);
        }
        else if (dtoRate >= DTO_A_TABLE_MAX_VALUE)
        {
            AUD_KDRV_INFO ("MIXED_IP_AUDIO_SetSPDIFSamplingFreq : freq = %dHz, MAX rate = %d\n",
                ui32SamplingFreq, dtoRate);
        }
        else
        {
            AUD_KDRV_MIP_DEBUG
                ("MIXED_IP_AUDIO_SetSPDIFSamplingFreq : freq = %dHz, Normal rate = %d\n",
                ui32SamplingFreq, dtoRate);
        }
    }

    if (ui32SamplingFreq == LX_AUD_SAMPLING_FREQ_48_KHZ)
    {
        AUD_KDRV_PRINT ("48_KHZ\n");

        /* Compute a New DTO_A Clock Value for 48KHz. */
        dtoClockValue =
            M19A0_DTO_A_CLOCK_48KHZ + (dtoRate -
            DTO_A_CLOCK_CENTER_TAP_VALUE) * M19A0_DTO_A_CLOCK_STEP_48KHZ;
    }
    else if (ui32SamplingFreq == LX_AUD_SAMPLING_FREQ_44_1KHZ)
    {
        AUD_KDRV_PRINT ("44_1KHZ\n");

        /* Compute a New DTO_A Clock Value for 44.1KHz. */
        dtoClockValue =
            M19A0_DTO_A_CLOCK_44_1KHZ + (dtoRate -
            DTO_A_CLOCK_CENTER_TAP_VALUE) * M19A0_DTO_A_CLOCK_STEP_44_1KHZ;
    }
    else if (ui32SamplingFreq == LX_AUD_SAMPLING_FREQ_32_KHZ)
    {
        AUD_KDRV_PRINT ("32_KHZ\n");

        /* Compute a New DTO_A Clock Value for 32KHz. */
        dtoClockValue =
            M19A0_DTO_A_CLOCK_32KHZ + (dtoRate -
            DTO_A_CLOCK_CENTER_TAP_VALUE) * M19A0_DTO_A_CLOCK_STEP_32KHZ;
    }
    else
    {
        AUD_KDRV_ERROR ("SetSPDIFSamplingFreq : freq = %d\n", ui32SamplingFreq);

        /* Compute a New DTO_A Clock Value for 48KHz. */
        dtoClockValue =
            M19A0_DTO_A_CLOCK_48KHZ + (dtoRate -
            DTO_A_CLOCK_CENTER_TAP_VALUE) * M19A0_DTO_A_CLOCK_STEP_48KHZ;
    }

    //Setting A-DTO 1 clock for CTOP Control.
    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr06);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr06, adto1_add_value, dtoClockValue);
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr06);

    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr07);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr07, adto1_err_value, 0x0);
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr07);

    //Enable D-DTO clock for CTOP Control for toggle.
    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr07);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr07, sync_update_adto1, 0x0);
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr07);

    //Enable D-DTO clock for CTOP Control for toggle.
    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr07);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr07, sync_update_adto1, 0x1);
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr07);

    //Send a IMC command for DTO setting
    if (g_AudKdrv.bInitDone == TRUE)
    {
        //Save current SPDIF sampling frequency
        gAdecSpdifFreq_M19A0 = ui32SamplingFreq;

        //Save current SPDIF DTO Rate
        gAdecSpdifDtoRate_M19A0 = dtoRate;
    }

    if (g_AudKdrv.bInitDone == TRUE)
        MIXED_IP_AUDIO_SetDTORate (LX_AUD_MASTER_OUTPUT_SPDIF, dtoRate, DTO_FORCE_CNT_NOT_CLEAR);

    AUD_KDRV_MIP_DEBUG
        ("MIXED_IP_AUDIO_SetSPDIFSamplingFreq : freq = %dHz, rate = %d, dtoClockValue = 0x%X\n",
        ui32SamplingFreq, dtoRate, dtoClockValue);
    //AUD_KDRV_ERROR("MIXED_IP_AUDIO_SetSPDIFSamplingFreq : freq = %dHz, rate = %d, dtoClockValue = 0x%X\n", ui32SamplingFreq, dtoRate, dtoClockValue);
    return dtoRate;
}

/**
 * Sets a PCM Clock frequency and Rate to sync with ARC clock for ARC output.
 * @see ADEC_DRV_InitModule
*/
int MIXED_IP_AUDIO_SetARCSamplingFreq_DTO (LX_AUD_SAMPLING_FREQ_T ui32SamplingFreq, UINT32 dtoRate)
{
    UINT32 dtoClockValue;

    /* Check a DTO_A Tap Max. and Min Value. */
    if (dtoRate >= DTO_A_CLOCK_MAX_TAP_VALUE)
    {
        dtoRate = DTO_A_CLOCK_MAX_TAP_VALUE;
    }
    else if (dtoRate >= DTO_A_TABLE_HIGH_TO_LOW_VALUE)
    {
        /* Check a previous value to decrease speedly. */
        if (dtoRate < gAdecArcDtoRate_M19A0)
        {
            dtoRate -= DTO_A_CLOCK_HIGH_TAP_VALUE;
            AUD_KDRV_INFO
                ("MIXED_IP_AUDIO_SetSPDIFSamplingFreq : freq = %dHz, HIGH_TO_LOW rate = %d\n",
                ui32SamplingFreq, dtoRate);
        }
        else
        {
            AUD_KDRV_INFO ("MIXED_IP_AUDIO_SetSPDIFSamplingFreq : freq = %dHz, MAX rate = %d\n",
                ui32SamplingFreq, dtoRate);
        }
    }
    else if (dtoRate <= DTO_A_CLOCK_MIN_TAP_VALUE)
    {
        dtoRate = DTO_A_CLOCK_MIN_TAP_VALUE;
    }
    else if (dtoRate <= DTO_A_TABLE_LOW_TO_HIGH_VALUE)
    {
        /* Check a previous value to decrease speedly. */
        if (dtoRate > gAdecArcDtoRate_M19A0)
        {
            dtoRate += DTO_A_CLOCK_LOW_TAP_VALUE;
            AUD_KDRV_INFO
                ("MIXED_IP_AUDIO_SetSPDIFSamplingFreq : freq = %dHz, LOW_TO_HIGH rate = %d\n",
                ui32SamplingFreq, dtoRate);
        }
        else
        {
            AUD_KDRV_INFO ("MIXED_IP_AUDIO_SetSPDIFSamplingFreq : freq = %dHz, MIN rate = %d\n",
                ui32SamplingFreq, dtoRate);
        }
    }
    else
    {
        //Set a SPDIF DTO rate table and Rate for IPC.
        if (dtoRate <= DTO_A_TABLE_MIN_VALUE)
        {
            AUD_KDRV_INFO ("MIXED_IP_AUDIO_SetSPDIFSamplingFreq : freq = %dHz, MIN rate = %d\n",
                ui32SamplingFreq, dtoRate);
        }
        else if (dtoRate >= DTO_A_TABLE_MAX_VALUE)
        {
            AUD_KDRV_INFO ("MIXED_IP_AUDIO_SetSPDIFSamplingFreq : freq = %dHz, MAX rate = %d\n",
                ui32SamplingFreq, dtoRate);
        }
        else
        {
            AUD_KDRV_MIP_DEBUG
                ("MIXED_IP_AUDIO_SetSPDIFSamplingFreq : freq = %dHz, Normal rate = %d\n",
                ui32SamplingFreq, dtoRate);
        }
    }

    if (ui32SamplingFreq == LX_AUD_SAMPLING_FREQ_48_KHZ)
    {
        AUD_KDRV_PRINT ("48_KHZ\n");

        /* Compute a New DTO_A Clock Value for 48KHz. */
        dtoClockValue =
            M19A0_DTO_A_CLOCK_48KHZ * gDtoClockMultiply_M19A0 + (dtoRate -
            DTO_A_CLOCK_CENTER_TAP_VALUE) * M19A0_DTO_A_CLOCK_STEP_48KHZ;
    }
    else if (ui32SamplingFreq == LX_AUD_SAMPLING_FREQ_44_1KHZ)
    {
        AUD_KDRV_PRINT ("44_1KHZ\n");

        /* Compute a New DTO_A Clock Value for 44.1KHz. */
        dtoClockValue =
            M19A0_DTO_A_CLOCK_44_1KHZ * gDtoClockMultiply_M19A0 + (dtoRate -
            DTO_A_CLOCK_CENTER_TAP_VALUE) * M19A0_DTO_A_CLOCK_STEP_44_1KHZ;
    }
    else if (ui32SamplingFreq == LX_AUD_SAMPLING_FREQ_32_KHZ)
    {
        AUD_KDRV_PRINT ("32_KHZ\n");

        /* Compute a New DTO_A Clock Value for 32KHz. */
        dtoClockValue =
            M19A0_DTO_A_CLOCK_32KHZ * gDtoClockMultiply_M19A0 + (dtoRate -
            DTO_A_CLOCK_CENTER_TAP_VALUE) * M19A0_DTO_A_CLOCK_STEP_32KHZ;
    }
    else
    {
        AUD_KDRV_ERROR ("SetSPDIFSamplingFreq : freq = %d\n", ui32SamplingFreq);

        /* Compute a New DTO_A Clock Value for 48KHz. */
        dtoClockValue =
            M19A0_DTO_A_CLOCK_48KHZ * gDtoClockMultiply_M19A0 + (dtoRate -
            DTO_A_CLOCK_CENTER_TAP_VALUE) * M19A0_DTO_A_CLOCK_STEP_48KHZ;
    }

    //Setting A-DTO 2 clock for CTOP Control.
    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr08);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr08, adto2_add_value, dtoClockValue);
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr08);

    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr09);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr09, adto2_err_value, 0x0);
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr09);

    //Enable D-DTO clock for CTOP Control for toggle.
    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr09);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr09, sync_update_adto2, 0x0);
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr09);

    //Enable D-DTO clock for CTOP Control for toggle.
    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr09);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr09, sync_update_adto2, 0x1);
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr09);

    //Send a IMC command for DTO setting
    if (g_AudKdrv.bInitDone == TRUE)
    {
        //Save current SPDIF sampling frequency
        gAdecArcFreq_M19A0 = ui32SamplingFreq;

        //Save current ARC DTO Rate
        gAdecArcDtoRate_M19A0 = dtoRate;
    }

    if (g_AudKdrv.bInitDone == TRUE)
        MIXED_IP_AUDIO_SetDTORate (LX_AUD_MASTER_OUTPUT_SPDIF, dtoRate, DTO_FORCE_CNT_NOT_CLEAR);

    AUD_KDRV_MIP_DEBUG
        ("MIXED_IP_AUDIO_SetArcSamplingFreq_DTO : freq = %dHz, rate = %d, dtoClockValue = 0x%X\n",
        ui32SamplingFreq, dtoRate, dtoClockValue);
    return dtoRate;
}

#define M19A0_APLL_CLOCK            0x46500
#define M19A0_APLL_CLOCK_STEP       2

int MIXED_IP_AUDIO_SetARCSamplingFreq_APLL (LX_AUD_SAMPLING_FREQ_T ui32SamplingFreq, UINT32 dtoRate)
{
    UINT32 dtoClockValue;

    /* Check a DTO_A Tap Max. and Min Value. */
    if (dtoRate >= DTO_A_CLOCK_MAX_TAP_VALUE)
    {
        dtoRate = DTO_A_CLOCK_MAX_TAP_VALUE;
    }
    else if (dtoRate >= DTO_A_TABLE_HIGH_TO_LOW_VALUE)
    {
        /* Check a previous value to decrease speedly. */
        if (dtoRate < gAdecArcDtoRate_M19A0)
        {
            dtoRate -= DTO_A_CLOCK_HIGH_TAP_VALUE;
            AUD_KDRV_INFO ("SetSPDIFSamplingFreq_APLL : freq = %dHz, HIGH_TO_LOW rate = %d\n",
                ui32SamplingFreq, dtoRate);
        }
        else
        {
            AUD_KDRV_INFO ("SetSPDIFSamplingFreq_APLL : freq = %dHz, MAX rate = %d\n",
                ui32SamplingFreq, dtoRate);
        }
    }
    else if (dtoRate <= DTO_A_CLOCK_MIN_TAP_VALUE)
    {
        dtoRate = DTO_A_CLOCK_MIN_TAP_VALUE;
    }
    else if (dtoRate <= DTO_A_TABLE_LOW_TO_HIGH_VALUE)
    {
        /* Check a previous value to decrease speedly. */
        if (dtoRate > gAdecArcDtoRate_M19A0)
        {
            dtoRate += DTO_A_CLOCK_LOW_TAP_VALUE;
            AUD_KDRV_INFO ("SetSPDIFSamplingFreq_APLL : freq = %dHz, LOW_TO_HIGH rate = %d\n",
                ui32SamplingFreq, dtoRate);
        }
        else
        {
            AUD_KDRV_INFO ("SetSPDIFSamplingFreq_APLL : freq = %dHz, MIN rate = %d\n",
                ui32SamplingFreq, dtoRate);
        }
    }
    else
    {
        //Set a SPDIF DTO rate table and Rate for IPC.
        if (dtoRate <= DTO_A_TABLE_MIN_VALUE)
        {
            AUD_KDRV_INFO ("SetSPDIFSamplingFreq_APLL : freq = %dHz, MIN rate = %d\n",
                ui32SamplingFreq, dtoRate);
        }
        else if (dtoRate >= DTO_A_TABLE_MAX_VALUE)
        {
            AUD_KDRV_INFO ("SetSPDIFSamplingFreq_APLL : freq = %dHz, MAX rate = %d\n",
                ui32SamplingFreq, dtoRate);
        }
        else
        {
            AUD_KDRV_MIP_DEBUG ("SetSPDIFSamplingFreq_APLL : freq = %dHz, Normal rate = %d\n",
                ui32SamplingFreq, dtoRate);
        }
    }

    dtoClockValue =
        M19A0_APLL_CLOCK + (DTO_A_CLOCK_CENTER_TAP_VALUE - dtoRate) * M19A0_APLL_CLOCK_STEP;

    //Setting Audio PLL clock for CTOP Control.
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, ctop_bmc_r10);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r10, apll_dco_fcw, dtoClockValue);
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, ctop_bmc_r10);

    //Send a IMC command for DTO setting
    if (g_AudKdrv.bInitDone == TRUE)
    {
        //Save current SPDIF sampling frequency
        gAdecArcFreq_M19A0 = ui32SamplingFreq;

        //Save current ARC DTO Rate
        gAdecArcDtoRate_M19A0 = dtoRate;
    }

    AUD_KDRV_MIP_DEBUG ("SetArcSamplingFreq_APLL : freq = %dHz, rate = %d, dtoClockValue = 0x%X\n",
        ui32SamplingFreq, dtoRate, dtoClockValue);
    return dtoRate;
}

int MIXED_IP_AUDIO_SetARCSamplingFreq (LX_AUD_SAMPLING_FREQ_T ui32SamplingFreq, UINT32 dtoRate)
{
    if (gAudArcClockSrc == AUD_ARC_CLOCK_SRC_DTO)
        MIXED_IP_AUDIO_SetARCSamplingFreq_DTO (ui32SamplingFreq, dtoRate);
    else
        MIXED_IP_AUDIO_SetARCSamplingFreq_APLL (ui32SamplingFreq, dtoRate);

    if (g_AudKdrv.bInitDone == TRUE)
        MIXED_IP_AUDIO_SetDTORate (LX_AUD_MASTER_OUTPUT_ARC, dtoRate, DTO_FORCE_CNT_NOT_CLEAR);

    return dtoRate;
}

/**
 * Initializes the Mixed IP ADC, MIC ADC, DAC and HP module register value.
 * @see ADEC_DRV_InitModule
*/
int MIXED_IP_AUDIO_InitCodecRegisters (void)
{
    //Setting Mixed IP
    AUD_KDRV_MIP_DEBUG ("MIXED_IP_AUDIO_InitCodecRegisters : Start\n");

    //Set a ADC IP.
    /*-----------------------------------------------------------------------------------------
    0xC930_E470    acodec_00 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, acodec_00);
    //CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_00, auad_gcont, 0x3);  // Audio ADC PGA Gain Control from 000 to 111 in 2.5dB step
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_00, auad_gcont, 0x6);        // Input to Output Gain 0dB Setting(minsang2.park, 2016-05-16)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_00, auad_div_sel, 0x6);      // Audio ADC Chopping Frequency Control
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_00, auad_ch_sel, 0x2);       // Audio ADC Channel Selection
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, acodec_00);

    /*-----------------------------------------------------------------------------------------
    0xC930_E474    acodec_01 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, acodec_01);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_01, auad_ccont, 0x2);        // Audio ADC Global Current Control
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_01, auad_c_comp, 0x1);       // Audio ADC Comparator Current Control
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_01, auad_c_int1, 0x0);       // Audio ADC 1st Integrator Current Control
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_01, auad_c_int2, 0x1);       // Audio ADC 2nd/3rd Integrator Current Control
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_01, auad_c_pga, 0x0);        // Audio ADC PGA Current Control
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, acodec_01);

    /*-----------------------------------------------------------------------------------------
    0xC930_E478    acodec_02 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, acodec_02);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_02, auad_chop_enb, 1);       // Audio ADC Chopping Enable
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_02, auad_pga_pdb, 0);        // Audio ADC PGA Power Down Control
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_02, auad_bias_pdb, 0);       // Audio ADC BIAS Power Down Control
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_02, auad_adc_pdb, 0);        // Audio ADC DSM Power Down Control
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_02, auad_mux_pdb, 0);        // Audio ADC MUX Power Down Control
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, acodec_02);

    /*-----------------------------------------------------------------------------------------
    0xC930_E484    acodec_05 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, acodec_05);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_05, auad_pga_ref_pdb, 0);    // Audio ADC MUX Power Down Control (0: power down, 1: power on)
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, acodec_05);

    /*-----------------------------------------------------------------------------
                 0xc9105a40L LG1152_AUDIO_17
    -----------------------------------------------------------------------------*/
    ACE_REG_M19Ax_RdFL (lg1152_audio_17);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_17, cont, 0x0);    // I2S format selection
    ACE_REG_M19Ax_Wr01 (lg1152_audio_17, pol_con, 0x2); // I2S polarity control
    ACE_REG_M19Ax_WrFL (lg1152_audio_17);

    /*-----------------------------------------------------------------------------
                 0xc9105a44L LG1152_AUDIO_18
    -----------------------------------------------------------------------------*/
    ACE_REG_M19Ax_RdFL (lg1152_audio_18);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_18, twos_com, 1);  // Audio ADC two's complement data stream
    ACE_REG_M19Ax_Wr01 (lg1152_audio_18, dig_sel, 0x0); // 2bit digital filter out selection
    ACE_REG_M19Ax_Wr01 (lg1152_audio_18, testl, 0);     // Left channel(normal mode : low, test mode: high)
    ACE_REG_M19Ax_Wr01 (lg1152_audio_18, testr, 0);     // Right channel(normal mode : low, test mode: high)
    ACE_REG_M19Ax_Wr01 (lg1152_audio_18, testinl, 0);   // For test : Left channel
    ACE_REG_M19Ax_Wr01 (lg1152_audio_18, testinr, 0);   // For test : Right channel
    ACE_REG_M19Ax_WrFL (lg1152_audio_18);

    /*-----------------------------------------------------------------------------
                 0xc9105a48L LG1152_AUDIO_19
    -----------------------------------------------------------------------------*/
    ACE_REG_M19Ax_RdFL (lg1152_audio_19);
    //ACE_REG_M19Ax_Wr01(lg1152_audio_19, ladc_vol_con, 0x00);    // line adc volume control
    ACE_REG_M19Ax_Wr01 (lg1152_audio_19, ladc_vol_con, 0x01);   // Input to Output Gain 0dB Setting(minsang2.park, 2016-05-16)
    ACE_REG_M19Ax_WrFL (lg1152_audio_19);

    /*-----------------------------------------------------------------------------
                 0xc9105a4cL LG1152_AUDIO_20
    -----------------------------------------------------------------------------*/
    ACE_REG_M19Ax_RdFL (lg1152_audio_20);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_20, ladc_rate_cont, 0x08); // line adc volume change rate control
    ACE_REG_M19Ax_WrFL (lg1152_audio_20);

    /*-----------------------------------------------------------------------------
                 0xc9105a50L LG1152_AUDIO_21
    -----------------------------------------------------------------------------*/
    ACE_REG_M19Ax_RdFL (lg1152_audio_21);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_21, ladc_rate_cont_mute, 0x8);     // line adc mute rate control
    ACE_REG_M19Ax_WrFL (lg1152_audio_21);

    /*-----------------------------------------------------------------------------
                 0xc9105a54L LG1152_AUDIO_22
    -----------------------------------------------------------------------------*/
    ACE_REG_M19Ax_RdFL (lg1152_audio_22);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_22, ladc_mute_ena, 0x1);   // line adc mute control
    ACE_REG_M19Ax_WrFL (lg1152_audio_22);

    /*-----------------------------------------------------------------------------
                 0xc9105a58L LG1152_AUDIO_23
    -----------------------------------------------------------------------------*/
    ACE_REG_M19Ax_RdFL (lg1152_audio_23);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_23, codec_loop_back, 0x0); // line adc codec loop back test
    ACE_REG_M19Ax_WrFL (lg1152_audio_23);

    /*-----------------------------------------------------------------------------
                 0xc9105a5cL LG1152_AUDIO_24
    -----------------------------------------------------------------------------*/
    ACE_REG_M19Ax_RdFL (lg1152_audio_24);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_24, f64fs_clk_sel, 0x0);   // clock selection (0: invert f64fs_clk , 1: f64fs_clk)
    ACE_REG_M19Ax_WrFL (lg1152_audio_24);

    //Set a DAC IP.(HP output)
    /*-----------------------------------------------------------------------------------------
    0xC930_E47C    acodec_03 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, acodec_03);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_03, auda_ic_iref, 0x02);     // Audio IREF Current Control(0:0.5 1:0.8 2:1 3:1.3)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_03, auda_ic_vcom, 0x02);     // Audio VCOM Current Control(0:0.5 1:0.8 2:1 3:1.3)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_03, auda_pdb_clk, 0);        // Audio DAC Clockgen Power Down Control (0: power down, 1: power on)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_03, auda_pdb_dac, 0);        // Audio DAC Power Down Control (0: power down, 1: power on)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_03, auda_ft_mode, 0);        // Audio DAC FT Mode Control
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_03, auda_sel_vref_out, 1);   // Audio DAC VREF OUT Selection
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_03, auda_pdb_bias, 0);       // Audio DAC Bias Circuit Power Down Control (0: power down, 1: power on)
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, acodec_03);

    /*-----------------------------------------------------------------------------------------
    0xC930_E480    acodec_04 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, acodec_04);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_04, auda_ic_vbuf, 0x02);     // Audio VBUF Current Control(0:0.5 1:0.8 2:1 3:1.3)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_04, auda_ic_bgr, 0x02);      // Audio BGR Current Control(0:0.5 1:0.8 2:1 3:1.3)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_04, auda_cnt_rdiv, 0x01);    // Audio RDIV Value control(0:40k, 1:20k)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_04, auda_chop_vbuf_en, 0x00);        // Audio VBUF Chopping Enable(0 : chop off 1: chop on)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_04, auda_ccont, 0x02);       // Audio Main Block Current Control
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_04, auda_vcont_refp, 0x04);  // Audio DAC Positive Reference Voltage value control(0 : 2.44V ~ 8 : 3.05V)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_04, auda_ic_scf, 0x02);      // Audio DAC SCF Current Control(0:0.5 1:0.8 2:1 3:1.3)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_04, auda_ic_ref, 0x02);      // Audio DAC REF Current Control(0:0.5 1:0.8 2:1 3:1.3)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_04, auda_ic_refp, 0x02);     // Audio DAC REFP Current Control(0:0.5 1:0.8 2:1 3:1.3)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_04, auda_ic_d2s, 0x02);      // Audio DAC  D2S Current Control(0:0.5 1:0.8 2:1 3:1.3)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_04, auda_chop_refp_en, 0x00);        // Audio DAC Positive Reference Voltage Chopping Enable (0: chop off, 1: chop on)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_04, auda_chop_freq, 0x01);   // Audio DAC Chopping Frequency Control (0: 3.072MHz, 1: 1.536MHz, 2:0.768MHz, 3:0.384MH)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_04, auda_chop_en, 0x01);     // Audio DAC Chopping Enable (0: chop off, 1: chop on)
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, acodec_04);

    /*-----------------------------------------------------------------------------------------
    0xC930_E484    acodec_05 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, acodec_05);
    //CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_05, auad_pga_ref_pdb,0x00); // Audio ADC MUX Power Down Control (0: power down, 1: power on)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_05, auda_vcom_cont, 0x02);   // Audio VCOM Value(0:1.52V, 1:1.57V, 2:1.62V, 3:1.67V)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_05, auda_res, 0x04); // Audio Biasblock Current control
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, acodec_05);

    /*-----------------------------------------------------------------------------
                 0xc9105a08L LG1152_AUDIO_03
    -----------------------------------------------------------------------------*/
    ACE_REG_M19Ax_RdFL (lg1152_audio_03);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_03, mutec, 0x3);   // For test
    ACE_REG_M19Ax_Wr01 (lg1152_audio_03, dem0, 0x0);    // Initial 0
    ACE_REG_M19Ax_WrFL (lg1152_audio_03);

    /*-----------------------------------------------------------------------------
                 0xc9105a0cL LG1152_AUDIO_04
    -----------------------------------------------------------------------------*/
    ACE_REG_M19Ax_RdFL (lg1152_audio_04);
    //ACE_REG_M19Ax_Wr01(lg1152_audio_04, dif0, 0x0); // Initial 0
    ACE_REG_M19Ax_Wr01 (lg1152_audio_04, dif0, 0x2);    // Initial 0 -> 2(vision.kim)
    ACE_REG_M19Ax_Wr01 (lg1152_audio_04, dif1, 0x0);    // Initial 0 -> open
    ACE_REG_M19Ax_Wr01 (lg1152_audio_04, test0, 0x0);   // For test
    ACE_REG_M19Ax_WrFL (lg1152_audio_04);

    /*-----------------------------------------------------------------------------
                 0xc9105a10L LG1152_AUDIO_05
    -----------------------------------------------------------------------------*/
    ACE_REG_M19Ax_RdFL (lg1152_audio_05);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_05, test1, 0x0);   // For test
    ACE_REG_M19Ax_Wr01 (lg1152_audio_05, sgm_zero_sel, 0x0);    // Initial 0
    ACE_REG_M19Ax_Wr01 (lg1152_audio_05, out_sel, 0x0); // for selecting output bit
    ACE_REG_M19Ax_WrFL (lg1152_audio_05);

    /*-----------------------------------------------------------------------------
                 0xc9105a14L LG1152_AUDIO_06
    -----------------------------------------------------------------------------*/
    ACE_REG_M19Ax_RdFL (lg1152_audio_06);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x0);    // line dac ch0 volume control
    //ACE_REG_M19Ax_Wr01(lg1152_audio_06, dac0_vol_con, 0x3000);// Boost +12dB for Maximum Output Swing(sunsik.woo@lge.com, 2016-05-17)
    ACE_REG_M19Ax_WrFL (lg1152_audio_06);

    /*-----------------------------------------------------------------------------
                 0xc9105a18L LG1152_AUDIO_07
    -----------------------------------------------------------------------------*/
    ACE_REG_M19Ax_RdFL (lg1152_audio_07);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_07, dac0_rate_cont, 0x8);  // line dac ch0 volume change rate control
    ACE_REG_M19Ax_WrFL (lg1152_audio_07);

    /*-----------------------------------------------------------------------------
                 0xc9105a1cL LG1152_AUDIO_08
    -----------------------------------------------------------------------------*/
    ACE_REG_M19Ax_RdFL (lg1152_audio_08);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_08, dac0_rate_cont_mute, 0x1);     // line dac ch0 mute rate control
    ACE_REG_M19Ax_WrFL (lg1152_audio_08);

    /*-----------------------------------------------------------------------------
                 0xc9105a20L LG1152_AUDIO_09
    -----------------------------------------------------------------------------*/
    ACE_REG_M19Ax_RdFL (lg1152_audio_09);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_09, dac0_mute_ena, 1);     // line dac ch0 mute control
    ACE_REG_M19Ax_Wr01 (lg1152_audio_09, dac0_pop_dc_on_control, 1);    // line dac ch0 soft starter start control
    ACE_REG_M19Ax_Wr01 (lg1152_audio_09, dac0_dc_setup_byps, 0);        // line dac ch0 soft start rate control
    ACE_REG_M19Ax_WrFL (lg1152_audio_09);

    /*-----------------------------------------------------------------------------
                 0xc9105a24L LG1152_AUDIO_10
    -----------------------------------------------------------------------------*/
    ACE_REG_M19Ax_RdFL (lg1152_audio_10);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_10, dac0_pop_con_rate, 0x8);       // line dac ch0 gain control signal
    ACE_REG_M19Ax_WrFL (lg1152_audio_10);

    /*-----------------------------------------------------------------------------
                 0xc9105a3cL LG1152_AUDIO_16
    -----------------------------------------------------------------------------*/
    ACE_REG_M19Ax_RdFL (lg1152_audio_16);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_16, dac_pop_invert, 1);    // dac pop invert
    ACE_REG_M19Ax_Wr01 (lg1152_audio_16, dac_sclk_invert, 0);   // dac sclk invert
    ACE_REG_M19Ax_Wr01 (lg1152_audio_16, dac_lrn_invert, 0);    // dac lrn invert
    ACE_REG_M19Ax_WrFL (lg1152_audio_16);

    /*-----------------------------------------------------------------------------
                 0xc9105a60L LG1152_AUDIO_25
    -----------------------------------------------------------------------------*/
    ACE_REG_M19Ax_RdFL (lg1152_audio_25);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_25, dac0_dc_setup_cont_from_rtop, 1);      // line dac ch0 soft start rate control
    ACE_REG_M19Ax_WrFL (lg1152_audio_25);


    //SW workaround code for DAC Mute Off using Volume Setting.(0x3FF -> 0x002 -> 0x001 -> 0x000), 2017.07.04
    ACE_REG_M19Ax_RdFL (lg1152_audio_09);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_09, dac0_mute_ena, 0);     // 1 bit : Line DAC CH0 Mute Control
    ACE_REG_M19Ax_WrFL (lg1152_audio_09);

    AUD_KDRV_MIP_DEBUG ("MIXED_IP_AUDIO_InitCodecRegisters : Done!!!\n");
    return RET_OK;
}


/**
 * Start the Mixed IP ADC, MIC ADC, DAC and HP module to mute off.(only upper L8 B0 Chip)
 * @see ADEC_DRV_InitModule
*/
int MIXED_IP_AUDIO_StartCodec (void)
{
    //Set a ADC for Power On.
    /*-----------------------------------------------------------------------------------------
    0xC930_E478    acodec_02 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, acodec_02);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_02, auad_pga_pdb, 1);        // Audio ADC PGA Power Down Control
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_02, auad_bias_pdb, 1);       // Audio ADC BIAS Power Down Control
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_02, auad_adc_pdb, 1);        // Audio ADC DSM Power Down Control
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_02, auad_mux_pdb, 1);        // Audio ADC MUX Power Down Control
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, acodec_02);

    /*-----------------------------------------------------------------------------------------
    0xC930_E484    acodec_05 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, acodec_05);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_05, auad_pga_ref_pdb, 1);    // Audio ADC MUX Power Down Control (0: power down, 1: power on)
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, acodec_05);

    //Set a DAC IP(HP output) for Power On.
    /*-----------------------------------------------------------------------------------------
    0xC930_E47C    acodec_03 ''
    -----------------------------------------------------------------------------------------*/
    CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, acodec_03);
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_03, auda_pdb_clk, 1);        // Audio DAC Clockgen Power Down Control (0: power down, 1: power on)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_03, auda_pdb_dac, 1);        // Audio DAC Power Down Control (0: power down, 1: power on)
    CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_03, auda_pdb_bias, 1);       // Audio DAC Bias Circuit Power Down Control (0: power down, 1: power on)
    CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, acodec_03);

    //add delay for clock setting
    udelay (MIXEDIP_RESET_DELAY_100US * 2);

    //SW workaround code for DAC Mute Off using Volume Setting.(0x3FF -> 0x002 -> 0x001 -> 0x000), 2017.07.04
    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr01);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_auda_f256fs_clk0, 1);       //audio codec : dac 0
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr01);

    //add delay for clock setting
    udelay (MIXEDIP_RESET_DELAY_100US * 2);

    ACE_REG_M19Ax_RdFL (lg1152_audio_06);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x3FF);  // 14 bit : Line DAC CH1 Volume Control
    ACE_REG_M19Ax_WrFL (lg1152_audio_06);

    //add delay for clock setting
    udelay (MIXEDIP_RESET_DELAY_100US * 2);

    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr01);
    CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_auda_f256fs_clk0, 0);       //audio codec : dac 0
    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr01);

    //add delay for clock setting
    udelay (MIXEDIP_RESET_DELAY_100US * 2);

    ACE_REG_M19Ax_RdFL (lg1152_audio_06);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x004);  // 14 bit : Line DAC CH1 Volume Control
    ACE_REG_M19Ax_WrFL (lg1152_audio_06);

    //add delay for clock setting
    udelay (MIXEDIP_RESET_DELAY_100US * 2);

    ACE_REG_M19Ax_RdFL (lg1152_audio_06);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x003);  // 14 bit : Line DAC CH1 Volume Control
    ACE_REG_M19Ax_WrFL (lg1152_audio_06);

    //add delay for clock setting
    udelay (MIXEDIP_RESET_DELAY_100US * 2);

    ACE_REG_M19Ax_RdFL (lg1152_audio_06);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x002);  // 14 bit : Line DAC CH1 Volume Control
    ACE_REG_M19Ax_WrFL (lg1152_audio_06);

    //add delay for clock setting
    udelay (MIXEDIP_RESET_DELAY_100US * 2);

    ACE_REG_M19Ax_RdFL (lg1152_audio_06);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x001);  // 14 bit : Line DAC CH1 Volume Control
    ACE_REG_M19Ax_WrFL (lg1152_audio_06);

    //add delay for clock setting
    udelay (MIXEDIP_RESET_DELAY_100US * 2);

    ACE_REG_M19Ax_RdFL (lg1152_audio_06);
    ACE_REG_M19Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x000);  // 14 bit : Line DAC CH1 Volume Control
    ACE_REG_M19Ax_WrFL (lg1152_audio_06);

    AUD_KDRV_MIP_DEBUG ("HPDRV : Mute Off\n");

    return RET_OK;
}

/**
 * Sets a ADC port number for ADEC I2S input.
 * @see ADEC_DRV_SetSource
*/
int MIXED_IP_AUDIO_SetADCPortNumber (UINT8 ui8PortNum)
{
    if (ui8PortNum < 3)
    {
        ACE_REG_M19Ax_RdFL (lg1152_audio_22);
        ACE_REG_M19Ax_Wr01 (lg1152_audio_22, ladc_mute_ena, 1);
        ACE_REG_M19Ax_WrFL (lg1152_audio_22);

        /* Wait for pop-noise supression */
        udelay (MIXEDIP_RESET_DELAY_100US);

        CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr01);
        CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_auad, 1);
        CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr01);

        udelay (MIXEDIP_RESET_DELAY_100US);

        /* Set a ADC port number */
        CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, acodec_00);
        CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, acodec_00, auad_ch_sel, ui8PortNum + 1);        // Audio ADC Channel Selection
        CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, acodec_00);

        //workaround for not to mute off command(volume change) : 2013.02.02
        ACE_REG_M19Ax_RdFL (lg1152_audio_19);
        ACE_REG_M19Ax_Wr01 (lg1152_audio_19, ladc_vol_con, 0x02);       // line adc volume control
        ACE_REG_M19Ax_WrFL (lg1152_audio_19);

        udelay (MIXEDIP_RESET_DELAY_100US);

        CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr01);
        CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_auad, 0);
        CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr01);

        udelay (MIXEDIP_RESET_DELAY_100US);

        ACE_REG_M19Ax_RdFL (lg1152_audio_22);
        ACE_REG_M19Ax_Wr01 (lg1152_audio_22, ladc_mute_ena, 0);
        ACE_REG_M19Ax_WrFL (lg1152_audio_22);

        /* To protect mute off timing : 2013.02.04 */
        usleep_range (MIXEDIP_RESET_DELAY_30000US, MIXEDIP_RESET_DELAY_31000US);        /* 30ms ~ 31ms */

        //workaround for not to mute off command(volume change) : 2013.02.02
        ACE_REG_M19Ax_RdFL (lg1152_audio_19);
        ACE_REG_M19Ax_Wr01 (lg1152_audio_19, ladc_vol_con, 0x01);       // Input to Output Gain 0dB Setting(minsang2.park, 2016-05-16)
        ACE_REG_M19Ax_WrFL (lg1152_audio_19);
    }
    else
    {
        AUD_KDRV_ERROR ("MIXED_IP_AUDIO_SetADCPortNumber : ADC Port = %d(Not Supported.)\n",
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
        ACE_REG_M19Ax_RdFL (lg1152_audio_06);
        ACE_REG_M19Ax_Wr01 (lg1152_audio_06, dac0_vol_con, stDACOutVol.hwVolume);       // 14 bit : Line DAC CH1 Volume Control
        ACE_REG_M19Ax_WrFL (lg1152_audio_06);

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
            ACE_REG_M19Ax_RdFL (lg1152_audio_09);
            ACE_REG_M19Ax_Wr01 (lg1152_audio_09, dac0_mute_ena, 1);     // 1 bit : Line DAC CH0 Mute Control
            ACE_REG_M19Ax_WrFL (lg1152_audio_09);

            //add delay for clock setting
            udelay (MIXEDIP_RESET_DELAY_100US * 2);

            CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr01);
            CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_auda_f256fs_clk0, 1);       //audio codec : dac 0
            CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr01);

            //add delay for clock setting
            udelay (MIXEDIP_RESET_DELAY_100US * 2);

            ACE_REG_M19Ax_RdFL (lg1152_audio_09);
            ACE_REG_M19Ax_Wr01 (lg1152_audio_09, dac0_mute_ena, 0);     // 1 bit : Line DAC CH0 Mute Control
            ACE_REG_M19Ax_WrFL (lg1152_audio_09);

            AUD_KDRV_MIP_DEBUG ("HPDRV : Mute On\n");

#ifdef ENABLE_MUTE_DEBUG
            AUD_KDRV_ERROR ("HPDRV : Mute On\n");
#endif
        }
        else                    //un-mute
        {
            //SW workaround code for DAC Mute Off using Volume Setting.(0x3FF -> 0x002 -> 0x001 -> 0x000), 2017.07.04
            CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr01);
            CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_auda_f256fs_clk0, 1);       //audio codec : dac 0
            CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr01);

            //add delay for clock setting
            udelay (MIXEDIP_RESET_DELAY_100US * 2);

            ACE_REG_M19Ax_RdFL (lg1152_audio_06);
            ACE_REG_M19Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x3FF);  // 14 bit : Line DAC CH1 Volume Control
            ACE_REG_M19Ax_WrFL (lg1152_audio_06);

            //add delay for clock setting
            udelay (MIXEDIP_RESET_DELAY_100US * 2);

            CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr01);
            CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr01, swrst_auda_f256fs_clk0, 0);       //audio codec : dac 0
            CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr01);

            //add delay for clock setting
            udelay (MIXEDIP_RESET_DELAY_100US * 2);

            ACE_REG_M19Ax_RdFL (lg1152_audio_06);
            ACE_REG_M19Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x004);  // 14 bit : Line DAC CH1 Volume Control
            ACE_REG_M19Ax_WrFL (lg1152_audio_06);

            //add delay for clock setting
            udelay (MIXEDIP_RESET_DELAY_100US * 2);

            ACE_REG_M19Ax_RdFL (lg1152_audio_06);
            ACE_REG_M19Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x003);  // 14 bit : Line DAC CH1 Volume Control
            ACE_REG_M19Ax_WrFL (lg1152_audio_06);

            //add delay for clock setting
            udelay (MIXEDIP_RESET_DELAY_100US * 2);

            ACE_REG_M19Ax_RdFL (lg1152_audio_06);
            ACE_REG_M19Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x002);  // 14 bit : Line DAC CH1 Volume Control
            ACE_REG_M19Ax_WrFL (lg1152_audio_06);

            //add delay for clock setting
            udelay (MIXEDIP_RESET_DELAY_100US * 2);

            ACE_REG_M19Ax_RdFL (lg1152_audio_06);
            ACE_REG_M19Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x001);  // 14 bit : Line DAC CH1 Volume Control
            ACE_REG_M19Ax_WrFL (lg1152_audio_06);

            //add delay for clock setting
            udelay (MIXEDIP_RESET_DELAY_100US * 2);

            ACE_REG_M19Ax_RdFL (lg1152_audio_06);
            ACE_REG_M19Ax_Wr01 (lg1152_audio_06, dac0_vol_con, 0x000);  // 14 bit : Line DAC CH1 Volume Control
            ACE_REG_M19Ax_WrFL (lg1152_audio_06);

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
    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr02);

    if (samplingFreq == LX_AUD_SAMPLING_FREQ_96_KHZ)
        CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr02, aclk_mux3_div, 0);    // 0:bypass
    else
        CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr02, aclk_mux3_div, 0 + 4);        // 0:1/2, 4 : Enable

    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr02);

    g_setSpeakerFreq = samplingFreq;

    AUD_KDRV_MIP_DEBUG ("MIXED_IP_AUDIO_SetSpeakerFreq : %d\n", samplingFreq);
    return RET_OK;
}

/**
 * Sets the SPDIF Output Frequency.
 * @see
*/
int MIXED_IP_AUDIO_SetSpdifFreq (LX_AUD_SAMPLING_FREQ_T samplingFreq)
{
    //SPDIF(fs21clk)
    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr02);

    if (samplingFreq == LX_AUD_SAMPLING_FREQ_96_KHZ)
        CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr02, aclk_mux4_div, 0);    // 0:bypass
    else
        CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr02, aclk_mux4_div, 0 + 4);        // 0:1/2, 4 : Enable

    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr02);

    g_setSpdifFreq = samplingFreq;

    AUD_KDRV_MIP_DEBUG ("MIXED_IP_AUDIO_SetSpdifFreq : %d\n", samplingFreq);
    return RET_OK;
}

/** @} */

/**
 * Sets the ARC Output Frequency.
 * @see
*/
int MIXED_IP_AUDIO_SetArcFreq (LX_AUD_SAMPLING_FREQ_T samplingFreq)
{
    //ARC(fs22clk)
    CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr05);

    if (samplingFreq > LX_AUD_SAMPLING_FREQ_96_KHZ)     // support DOLBY ATMOS
    {
        CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr05, aclk_mux13_div, 0);   // 0:bypass
        gDtoClockMultiply_M19A0 = 2;
    }
    else if (samplingFreq == LX_AUD_SAMPLING_FREQ_96_KHZ)
    {
        CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr05, aclk_mux13_div, 0);   // 0:bypass
        gDtoClockMultiply_M19A0 = 1;
    }
    else
    {
        CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr05, aclk_mux13_div, 0 + 4);       // 0:1/2, 4 : Enable
        gDtoClockMultiply_M19A0 = 1;
    }

    CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr05);

    g_setArcFreq = samplingFreq;

    AUD_KDRV_MIP_DEBUG ("MIXED_IP_AUDIO_SetArcFreq : %d\n", samplingFreq);
    return RET_OK;
}

void MIXED_IP_AUDIO_SetArcClockSrc (AUD_ARC_CLOCK_SRC_T arcClockSrc)
{
    if (arcClockSrc == AUD_ARC_CLOCK_SRC_APLL)
    {
        CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr05);
        CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr05, aclk_mux13_src, 1);   // 1:A-PLL
        CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr05);

        CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, ctop_bmc_r11);
        CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_od, 0x2);    // Divde 8 : Value of output divider(low for Audio PLL application)
        CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, ctop_bmc_r11);

        // Audio PLL이 2배가 되었으므로 SPEAKER, HP은 1/2배로 낮춤.
        CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr02);
        CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr03);
        CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr02, aclk_mux3_div, 1 + 4);        // 0 : bypass 4 : 1/2 5 : 1/4
        CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr03, aclk_mux7_div, 1 + 4);        // 0 : bypass 4 : 1/2 5 : 1/4
        CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr02);
        CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr03);
    }
    else
    {
        CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr05);
        CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr05, aclk_mux13_src, 7);   // 7:A-DTO(A-DTO2)
        CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr05);

        CTOP_CTRL_M19Ax_RdFL (CTOP_BMC, ctop_bmc_r11);
        CTOP_CTRL_M19Ax_Wr01 (CTOP_BMC, ctop_bmc_r11, apll_od, 0x3);    // Divde 16 : Value of output divider(low for Audio PLL application)
        CTOP_CTRL_M19Ax_WrFL (CTOP_BMC, ctop_bmc_r11);

        CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr02);
        CTOP_CTRL_M19Ax_RdFL (BMC_SYN, bmc_ctr03);
        CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr02, aclk_mux3_div, 0 + 4);        // 0 : bypass 4 : 1/2 5 : 1/4
        CTOP_CTRL_M19Ax_Wr01 (BMC_SYN, bmc_ctr03, aclk_mux7_div, 0 + 4);        // 0 : bypass 4 : 1/2 5 : 1/4
        CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr02);
        CTOP_CTRL_M19Ax_WrFL (BMC_SYN, bmc_ctr03);
    }

    //Setting A-DTO 2 clock for CTOP Control.
    MIXED_IP_AUDIO_SetARCSamplingFreq (gAdecArcFreq_M19A0, DTO_A_CLOCK_CENTER_TAP_VALUE);

    gAudArcClockSrc = arcClockSrc;

    AUD_KDRV_MIP_DEBUG ("Audio ARC Clock Source : %d\n", gAudArcClockSrc);
    return;
}

/** @} */
