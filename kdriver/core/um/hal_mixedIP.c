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
 *  Linux proc interface for audio device.
 *  audio device will teach you how to make device driver with new platform.
 *
 *  author	wonchang.shin (wonchang.shin@lge.com)
 *  version	0.1
 *  date		2012.05.03
 *  note		Additional information.
 *
 *  @addtogroup lg1150_audio
 *	@{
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
#include <linux/cdev.h>
#include <linux/rmap.h>
#include <linux/syscalls.h>
#include <linux/fcntl.h>

#include <asm/uaccess.h>
#include "proc_util.h"
#include "debug_util.h"

#include "base_types.h"
#include "base_device.h"

#include "os_util.h"

#include "audio_kapi_master.h"
#include "audio_cfg.h"
#include "audio_drv.h"

#include "hal.h"
#include "hal_mixedIP.h"

#include "audio_buffer.h"
#include "audio_imc_func.h"
#include "common/adec_common_version.h"


/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/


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
extern LX_AUD_KDRV_T g_AudKdrv;


/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/
LX_AUD_CLOCK_SRC_T g_setClockSrc = LX_AUD_CLOCK_UNKNOWN;
LX_AUD_CLOCK_SRC_T g_setSpdifClockSrc = LX_AUD_CLOCK_UNKNOWN;
LX_AUD_CLOCK_SRC_T g_setArcClockSrc = LX_AUD_CLOCK_UNKNOWN;
#ifdef SUPPORT_DTO_SPEAKER
LX_AUD_CLOCK_SRC_T g_setSpeakerClockSrc = LX_AUD_CLOCK_UNKNOWN;
#endif

UINT32 g_setSpdifDtoRate = DTO_A_CLOCK_CENTER_TAP_VALUE;
UINT32 g_setArcDtoRate = DTO_A_CLOCK_CENTER_TAP_VALUE;
#ifdef SUPPORT_DTO_SPEAKER
UINT32 g_setSpeakerDtoRate = DTO_A_CLOCK_CENTER_TAP_VALUE;
#endif

LX_AUD_SAMPLING_FREQ_T g_setSpeakerFreq = LX_AUD_SAMPLING_FREQ_48_KHZ;
LX_AUD_SAMPLING_FREQ_T g_setSpdifFreq = LX_AUD_SAMPLING_FREQ_48_KHZ;
LX_AUD_SAMPLING_FREQ_T g_setArcFreq = LX_AUD_SAMPLING_FREQ_48_KHZ;

#ifdef CHIP_NAME_m19
AUD_ARC_CLOCK_SRC_T gAudArcClockSrc = AUD_ARC_CLOCK_SRC_DTO;
#endif

/*----------------------------------------------------------------------------------------
	Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/
static void MIXED_IP_AUDIO_StartDTO (LX_AUD_MASTER_OUTPUT_T output, DTO_INT_NUM refInt);


/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/


/*========================================================================================
	Implementation Group
========================================================================================*/
/**
 * Set Reference Clock for SPDIF & ARC, EARC.
 * @see ADEC_L9_InitModule
*/
int MIXED_IP_AUDIO_SetOutputClockSource (LX_AUD_MASTER_OUTPUT_T output, LX_AUD_CLOCK_SRC_T clockSrc)
{
    int ret = RET_OK;

    if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
        g_setSpdifClockSrc = clockSrc;
    else if (output == LX_AUD_MASTER_OUTPUT_ARC)
        g_setArcClockSrc = clockSrc;
#ifdef SUPPORT_DTO_SPEAKER
    else if (output == LX_AUD_MASTER_OUTPUT_SPEAKER || output == LX_AUD_MASTER_OUTPUT_HP)
        g_setSpeakerClockSrc = clockSrc;
#endif

    return ret;
}

/**
 * Get Reference Clock for SPDIF & ARC, EARC.
 * @see ADEC_L9_InitModule
*/
LX_AUD_CLOCK_SRC_T MIXED_IP_AUDIO_GetOutputClockSource (LX_AUD_MASTER_OUTPUT_T output)
{
    LX_AUD_CLOCK_SRC_T clockSrc = LX_AUD_CLOCK_UNKNOWN;

    if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
        clockSrc = g_setSpdifClockSrc;
    else if (output == LX_AUD_MASTER_OUTPUT_ARC)
        clockSrc = g_setArcClockSrc;
#ifdef SUPPORT_DTO_SPEAKER
    else if (output == LX_AUD_MASTER_OUTPUT_SPEAKER || output == LX_AUD_MASTER_OUTPUT_HP)
        clockSrc = g_setSpeakerClockSrc;
#endif

    return clockSrc;
}

/**
 * Get input Clock.
 * @see ADEC_L9_InitModule
*/
LX_AUD_CLOCK_SRC_T MIXED_IP_AUDIO_GetClockSource (void)
{
    LX_AUD_CLOCK_SRC_T clockSrc = LX_AUD_CLOCK_UNKNOWN;

    clockSrc = g_setClockSrc;

    return clockSrc;
}

UINT32 MIXED_IP_AUDIO_GetDTORate (LX_AUD_MASTER_OUTPUT_T output)
{
    UINT32 dtoRate = DTO_A_CLOCK_CENTER_TAP_VALUE;

    if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
        dtoRate = g_setSpdifDtoRate;
    else
#ifdef SUPPORT_DTO_SPEAKER
    if (output == LX_AUD_MASTER_OUTPUT_SPEAKER || output == LX_AUD_MASTER_OUTPUT_HP)
        dtoRate = g_setSpeakerDtoRate;
    else
#endif
        dtoRate = g_setArcDtoRate;

    AUD_KDRV_MIP_DEBUG ("MIXED_IP_AUDIO_GetDTORate(output:%d, dtoRate:%d).\n", output, dtoRate);

    return dtoRate;
}

void MIXED_IP_AUDIO_SetDTORate (LX_AUD_MASTER_OUTPUT_T output, UINT32 dtoRate, UINT32 forceCntClear)
{
    DtoCtrlCmdSetDtorate setDtoRate;
    ADEC_MODULE_ID modDTO;

    /* Set a DTO Rate Value for IPC. */
    setDtoRate.dtorate = (UINT32) dtoRate;
    setDtoRate.force_cnt_clear = (UINT32) forceCntClear;
    if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
    {
        modDTO = ADEC_MODULE_DTO_0;
        g_setSpdifDtoRate = dtoRate;
    }
    else
#ifdef SUPPORT_DTO_SPEAKER
    if (output == LX_AUD_MASTER_OUTPUT_SPEAKER || output == LX_AUD_MASTER_OUTPUT_HP)
    {
        modDTO = ADEC_MODULE_DTO_1;
        g_setSpeakerDtoRate = dtoRate;
    }
    else
#endif
    {
        modDTO = ADEC_MODULE_DTO_2;
        g_setArcDtoRate = dtoRate;
    }

    AUDIO_IMC_SendCmdParam (DTOCTRL_CMD_SET_DTORATE, modDTO, sizeof (DtoCtrlCmdSetDtorate),
        &setDtoRate);

    AUD_KDRV_MIP_DEBUG ("MIXED_IP_AUDIO_SetDTORate(output:%d, dtoRate:%d, forceCntClear:%d)\n",
        output, dtoRate, forceCntClear);

    return;
}

/**
 * Sets DTO Interrupt Source.
 * @see
*/
void MIXED_IP_AUDIO_SetDTOIntSrc (LX_AUD_MASTER_OUTPUT_T output,
    LX_AUD_CLOCK_SRC_T clockSrc, LX_AUD_MASTER_SPDIF_OUTPUT_T spdifOutput)
{
    DtoCtrlCmdSetIntNum setIntSrc;
    ADEC_MODULE_ID modDTO;

    if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
    {
        modDTO = ADEC_MODULE_DTO_0;
        setIntSrc.TarInt = DTO_INT_NUM_SPDIF;
    }
    else
#ifdef SUPPORT_DTO_SPEAKER
    if (output == LX_AUD_MASTER_OUTPUT_SPEAKER || output == LX_AUD_MASTER_OUTPUT_HP)
    {
        modDTO = ADEC_MODULE_DTO_1;
        setIntSrc.TarInt = DTO_INT_NUM_PCMSUB;  // PCMSUB is always activated.
    }
    else
#endif
    {
        modDTO = ADEC_MODULE_DTO_2;
        setIntSrc.TarInt = DTO_INT_NUM_ARC;
    }

#ifdef SUPPORT_DTO_SPEAKER
    if (clockSrc == LX_AUD_CLOCK_ATV)
    {
        setIntSrc.RefInt = DTO_INT_NUM_AADIN;
    }
    else if (clockSrc == LX_AUD_CLOCK_ADC)
    {
        setIntSrc.RefInt = DTO_INT_NUM_ADCIN;
    }
    else if (clockSrc == LX_AUD_CLOCK_HDMI)
    {
        setIntSrc.RefInt = DTO_INT_NUM_HDMIIN0;
    }
    else if (clockSrc == LX_AUD_CLOCK_DTV0)
    {
        setIntSrc.RefInt = DTO_INT_NUM_NONE;
        setIntSrc.RefClkSrc = DTO_REF_CLK_SRC_PCR0;
    }
    else if (clockSrc == LX_AUD_CLOCK_DTV1)
    {
        setIntSrc.RefInt = DTO_INT_NUM_NONE;
        setIntSrc.RefClkSrc = DTO_REF_CLK_SRC_PCR1;
    }
    else if (clockSrc == LX_AUD_CLOCK_GSTC1)
    {
        setIntSrc.RefInt = DTO_INT_NUM_NONE;
        setIntSrc.RefClkSrc = DTO_REF_CLK_SRC_GSTC1;
    }
    else
    {
        setIntSrc.RefInt = DTO_INT_NUM_NONE;
        setIntSrc.RefClkSrc = DTO_REF_CLK_SRC_GSTC0;
    }
#else
    if (clockSrc == LX_AUD_CLOCK_HDMI && spdifOutput == LX_AUD_MASTER_SPDIF_ES)
        setIntSrc.RefInt = AUD_INT_HDMIIN0;
    else
        setIntSrc.RefInt = DTO_INT_NUM_PCMSUB;  // reference clock changes AUD_INT_PCM for speaker to AUD_INT_PCMSUB for HP.
#endif

    AUDIO_IMC_SendCmdParam (DTOCTRL_CMD_SET_INTNUM, modDTO, sizeof (DtoCtrlCmdSetIntNum),
        &setIntSrc);

    MIXED_IP_AUDIO_SetDTORate (output, DTO_A_CLOCK_CENTER_TAP_VALUE, DTO_FORCE_CNT_CLEAR);

    MIXED_IP_AUDIO_StartDTO (output, setIntSrc.RefInt);

    AUD_KDRV_MIP_DEBUG ("MIXED_IP_AUDIO_SetDTOIntSrc(src:%d, output:%d)\n", clockSrc, spdifOutput);

    return;
}

/**
 * Set DTO Int Sampling Frequency
 * @see
*/
void MIXED_IP_AUDIO_SetDTOIntSamplingFreq (LX_AUD_MASTER_OUTPUT_T output,
    LX_AUD_CLOCK_SRC_T clockSrc, UINT32 spdifOutput,
    LX_AUD_SAMPLING_FREQ_T refSamplingFreq, LX_AUD_SAMPLING_FREQ_T targetSamplingFreq)
{
    DtoCtrlCmdSetIntFs setDtoIntFs;
    ADEC_MODULE_ID modDTO;

    if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
        modDTO = ADEC_MODULE_DTO_0;
    else
#ifdef SUPPORT_DTO_SPEAKER
    if (output == LX_AUD_MASTER_OUTPUT_SPEAKER || output == LX_AUD_MASTER_OUTPUT_HP)
        modDTO = ADEC_MODULE_DTO_1;
    else
#endif
        modDTO = ADEC_MODULE_DTO_2;

    setDtoIntFs.RefIntFs = refSamplingFreq;
    if (output == LX_AUD_MASTER_OUTPUT_SPEAKER || output == LX_AUD_MASTER_OUTPUT_HP)
        setDtoIntFs.TarIntFs = LX_AUD_SAMPLING_FREQ_48_KHZ;     // PCMSUB's Fs is always 48KHz.
    else
        setDtoIntFs.TarIntFs = targetSamplingFreq;

    AUDIO_IMC_SendCmdParam (DTOCTRL_CMD_SET_INTFS, modDTO, sizeof (DtoCtrlCmdSetIntFs),
        &setDtoIntFs);

    AUD_KDRV_MIP_DEBUG
        ("MIXED_IP_AUDIO_SetDTOIntSamplingFreq(output:%d, src:%d, rfreq:%d, tfreq:%d)\n",
        output, clockSrc, refSamplingFreq, targetSamplingFreq);
    return;
}

/**
 * Start DTO.
 * @see
*/
static void MIXED_IP_AUDIO_StartDTO (LX_AUD_MASTER_OUTPUT_T output, DTO_INT_NUM refInt)
{
    ADEC_MODULE_ID modDTO;

    if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
        modDTO = ADEC_MODULE_DTO_0;
    else
#ifdef SUPPORT_DTO_SPEAKER
    if (output == LX_AUD_MASTER_OUTPUT_SPEAKER || output == LX_AUD_MASTER_OUTPUT_HP)
        modDTO = ADEC_MODULE_DTO_1;
    else
#endif
        modDTO = ADEC_MODULE_DTO_2;

    AUDIO_IMC_SendCmd (ADEC_CMD_STOP, modDTO);

#ifdef CHIP_NAME_m19
    if (output != LX_AUD_MASTER_OUTPUT_ARC || gAudArcClockSrc != AUD_ARC_CLOCK_SRC_APLL
        || refInt != DTO_INT_NUM_PCMSUB)
#else
    if (refInt != DTO_INT_NUM_PCMSUB)
#endif
        AUDIO_IMC_SendCmd (ADEC_CMD_START, modDTO);

    return;
}

/**
 * Get Speaker Frequency.
 * @see
*/
LX_AUD_SAMPLING_FREQ_T MIXED_IP_AUDIO_GetSpeakerFreq (void)
{
    return g_setSpeakerFreq;
}
