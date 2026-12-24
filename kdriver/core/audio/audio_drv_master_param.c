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



/** @file	audio_kdrv_master.c
 *
 *  main driver implementation for  audio master device.
 *  audio master device will teach you how to make device driver with new platform.
 *
 *  author	wonchang.shin (wonchang.shin@lge.com)
 *  version	0.1
 *  date		2012.04.25
 *  note		Additional information.
 *
 *  @addtogroup lg1150_audio
 *	@{
 */

#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/vmalloc.h>
#include <linux/wait.h>

#include "audio_cfg.h"
#include "audio_drv_hal_mixedIP.h"
#include "audio_drv_hal.h"
#include "audio_imc_func.h"

#include "log.h"

#include "audio_drv_master.h"
#include "audio_drv_renderer.h"
#include "audio_drv_decoder.h"

#ifdef CHIP_NAME_o20
#include "chip/o20/audio_reg_o20.h"
#endif //#ifdef CHIP_NAME_o20

#ifdef CHIP_NAME_e60
#include "chip/e60/audio_reg_e60.h"
#endif //#ifdef CHIP_NAME_e60

#include "ipc_regs.h"

extern struct mutex _gMasterSema;       // Master semaphore

#define AUD_MAS_LOCK()			mutex_lock(&_gMasterSema)
#define AUD_MAS_UNLOCK()		mutex_unlock(&_gMasterSema)

#define par_trace(fmt,args...)	logm_trace(aud_master,fmt,##args)
#define par_debug(fmt,args...)	logm_debug(aud_master,fmt,##args)
#define par_info(fmt,args...)	logm_info(aud_master,fmt,##args)
#define par_noti(fmt,args...)	logm_noti(aud_master,fmt,##args)
#define par_error(fmt,args...)	logm_error(aud_master,fmt,##args)

#define	AUD_SE_ADDITIONAL_DELAY	    5
#define	DEFAULT_MASTER_DELAY		10

extern AUD_MASTER_INFO_T _gMasterInfo;
extern UINT32 _gCntConnectDDPEnc;
extern AUD_RENDER_INPUT_CTRL_T _gInputCtrlInfo[NUM_OF_INPUTCTRL];
extern AUD_DECODER_ID_T _gMainAudioIndex;
extern LX_AUD_SAMPLING_FREQ_T g_arcFrameRate;
extern LX_AUD_MS12_VERSION_T gKdrvAudMS12Ver;
extern BOOLEAN _gAudADMixPortEnable[DEV_DEC_NUM];
extern AUD_MASTER_PCM_RENDERING_INFO_T _gAudPcmRenderingInfo[DEV_DEC_NUM];
extern ADEC_MODULE_ID gAdecOutMod[LX_AUD_MASTER_OUTPUT_MAX];
extern ADEC_MODULE_ID gModADMixer;
extern ADEC_MODULE_ID gModSYSMixer;
extern ADEC_MODULE_ID gModPcmRen;
extern ADEC_MODULE_ID gModMixer1;
extern ADEC_MODULE_ID gModDDPEnc;
extern ADEC_MODULE_ID gModMixer0;
extern ADEC_MODULE_ID gModSE;
extern ADEC_MODULE_ID gModESOutCtrlSpdif;
extern ADEC_MODULE_ID gModESOutCtrlArc;
extern AUD_MIXER_CONNECT_INFO_T _gAudMixer0ConnectInfo[MAX_IN_PORT];
extern AUD_MIXER_CONNECT_INFO_T _gAudMixer1ConnectInfo[MAX_IN_PORT];
extern LX_AUD_KDRV_T g_AudKdrv;
extern volatile AUD_REG_T *g_pRealRegAud;
extern UINT32 gArcOutModeFormat;
extern ArcCmdSetOutmode gPrevArcOutMode;

LX_AUD_MASTER_IEC_OUT_ENCODED_T g_AudSpdifIecOutEncodedType = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;
LX_AUD_MASTER_IEC_OUT_T g_AudArcOutputType = LX_AUD_MASTER_IEC_OUT_PCM;
LX_AUD_MASTER_IEC_OUT_ENCODED_T g_AudArcIecOutEncodedType = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;

extern bool gbUseNewModule;
extern bool gbUseDsp0NewModule;
extern bool gbUseDsp1NewModule;

extern AUD_SE_CONFIG gAudSeConfig;

extern SINT32 _AUDIO_AddModuleMaster (AUD_DEV_INFO_T * alloc_dev, ADEC_MODULE_TYPE modType,
    ADEC_CORE_TYPE coreType, ADEC_MODULE_ID allocMod);

LX_AUD_MASTER_IEC_OUT_T g_AudSpdifOutputType = LX_AUD_MASTER_IEC_OUT_PCM;
LX_AUD_MASTER_SOUNDBAR_PARAM_T gSoundbarParam;
BOOLEAN gSoundBarPowerOnOff = OFF;
UINT32 gArcEsOutCtrlCh = 2;

ADEC_MODULE_ID gModPcmcvtARC = ADEC_MODULE_PCMCVT_ARC;

SINT32 AUDIO_SetVolume (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_VOLUME_T * pVolumeConfig)
{
    ADEC_MODULE_ID audioModule;
    OutctrlCmdSetGain setOutCtrlGain;

    if (pVolumeConfig->output >= LX_AUD_MASTER_OUTPUT_MAX)
    {
        AUD_KDRV_ERROR ("output is out of range!!!\n");
        return RET_ERROR;
    }

    audioModule = pMasterInfo->outCtrlMod[pVolumeConfig->output].module;
    setOutCtrlGain.GainEnable = 1;
    setOutCtrlGain.Gain = pVolumeConfig->ui32Volume;
    AUDIO_IMC_SendCmdParam (OUTCTRL_CMD_SET_GAIN, audioModule, sizeof (OutctrlCmdSetGain),
        &setOutCtrlGain);

    pMasterInfo->outCtrlMod[pVolumeConfig->output].ui32Volume = pVolumeConfig->ui32Volume;

    AUD_KDRV_PRINT ("AUDIO_SetVolume(Output:%d, Volume:0x%x)\n", pVolumeConfig->output,
        pVolumeConfig->ui32Volume);

    return RET_OK;
}

/**
 * Set Mute for output ports.
 * @see
*/
SINT32 AUDIO_SetMute (AUD_MASTER_INFO_T * pMasterInfo, LX_AUD_MASTER_CONFIG_MUTE_T * pMuteConfig)
{
    ADEC_MODULE_ID audioModule;
    OutctrlCmdSetMute setOutCtrlMute;
    EsoutctrlCmdSetMute setSpdifEsMute;

    if (pMuteConfig->output >= LX_AUD_MASTER_OUTPUT_MAX)
    {
        AUD_KDRV_ERROR ("output is out of range!!!\n");
        return RET_ERROR;
    }

    audioModule = pMasterInfo->outCtrlMod[pMuteConfig->output].module;
    setOutCtrlMute.Mute = pMuteConfig->ui32Mute;
    AUDIO_IMC_SendCmdParam (OUTCTRL_CMD_SET_MUTE, audioModule, sizeof (OutctrlCmdSetMute),
        &setOutCtrlMute);

    if (pMuteConfig->output == LX_AUD_MASTER_OUTPUT_SPDIF)
    {
        setSpdifEsMute.Mute = pMuteConfig->ui32Mute;
        AUDIO_IMC_SendCmdParam (ESOUTCTRL_CMD_SET_MUTE,
            gModESOutCtrlSpdif, sizeof (EsoutctrlCmdSetMute), &setSpdifEsMute);
    }
    else if (pMuteConfig->output == LX_AUD_MASTER_OUTPUT_ARC)
    {
        setSpdifEsMute.Mute = pMuteConfig->ui32Mute;
        AUDIO_IMC_SendCmdParam (ESOUTCTRL_CMD_SET_MUTE,
            gModESOutCtrlArc, sizeof (EsoutctrlCmdSetMute), &setSpdifEsMute);
    }
    pMasterInfo->outCtrlMod[pMuteConfig->output].ui32Mute = pMuteConfig->ui32Mute;

    AUD_KDRV_PRINT ("AUDIO_SetMute(Output:%d, Mute:%d)\n", pMuteConfig->output,
        pMuteConfig->ui32Mute);

    return RET_OK;
}


/**
 * Set Delay for output ports.
 * @see
*/
SINT32 AUDIO_SetDelay (AUD_MASTER_INFO_T * pMasterInfo, LX_AUD_MASTER_CONFIG_DELAY_T * pDelayConfig)
{
    ADEC_MODULE_ID audioModule;
    OutctrlCmdSetDelay setOutCtrlDelay = {.Fs = LX_AUD_SAMPLING_FREQ_48_KHZ };
    EsoutctrlCmdSetDelay setSpdifDelay = {.Fs = LX_AUD_SAMPLING_FREQ_48_KHZ,.Ch = 2 };

    if (pDelayConfig->output >= LX_AUD_MASTER_OUTPUT_MAX)
    {
        AUD_KDRV_ERROR ("output is out of range!!!\n");
        return RET_ERROR;
    }

    audioModule = pMasterInfo->outCtrlMod[pDelayConfig->output].module;
    setOutCtrlDelay.Delay = pDelayConfig->ui32Delay;
    setOutCtrlDelay.Fs = pMasterInfo->outCtrlMod[pDelayConfig->output].samplingFreq;
    AUDIO_IMC_SendCmdParam (OUTCTRL_CMD_SET_DELAY, audioModule, sizeof (OutctrlCmdSetDelay),
        &setOutCtrlDelay);

    if (pDelayConfig->output == LX_AUD_MASTER_OUTPUT_SPDIF)
    {
        setSpdifDelay.Delay = pDelayConfig->ui32Delay;
        setSpdifDelay.Fs = pMasterInfo->spdifSamplingFreq;
        AUDIO_IMC_SendCmdParam (ESOUTCTRL_CMD_SET_DELAY,
            gModESOutCtrlSpdif, sizeof (EsoutctrlCmdSetDelay), &setSpdifDelay);
    }
    else if (pDelayConfig->output == LX_AUD_MASTER_OUTPUT_ARC)
    {
        setSpdifDelay.Delay = pDelayConfig->ui32Delay;
        setSpdifDelay.Fs = g_arcFrameRate;
        setSpdifDelay.Ch = gArcEsOutCtrlCh;
        AUDIO_IMC_SendCmdParam (ESOUTCTRL_CMD_SET_DELAY,
            gModESOutCtrlArc, sizeof (EsoutctrlCmdSetDelay), &setSpdifDelay);
    }
    pMasterInfo->outCtrlMod[pDelayConfig->output].ui32Delay = pDelayConfig->ui32Delay;
    pMasterInfo->outCtrlMod[pDelayConfig->output].ui32AdjustDelay = OUTPUT_DELAY_ADJUST_NONE;

    AUD_KDRV_PRINT ("AUDIO_SetDelay(Output:%d, Delay:%d)\n", pDelayConfig->output,
        pDelayConfig->ui32Delay);

    return RET_OK;
}

/**
 * Get Output Delay with adjust for output ports.
 * @see
*/
SINT32 AUDIO_GetOutputDelay (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_OUTPUT_DELAY_T * pDelayConfig)
{
    if (pDelayConfig == NULL)
    {
        AUD_KDRV_ERROR ("pDelayConfig is NULL\n");
        return RET_ERROR;
    }

    if (pDelayConfig->output >= LX_AUD_MASTER_OUTPUT_MAX)
    {
        AUD_KDRV_ERROR ("output is out of range!!!\n");
        return RET_ERROR;
    }

    pDelayConfig->ui32Delay = pMasterInfo->outCtrlMod[pDelayConfig->output].ui32Delay;
    pDelayConfig->ui32AdjustDelay = pMasterInfo->outCtrlMod[pDelayConfig->output].ui32AdjustDelay;

    AUD_KDRV_PRINT
        ("AUDIO_GetOutputDelay(Output:%d, Delay:%u, AdjustDelay:%u)\n",
        pDelayConfig->output, pDelayConfig->ui32Delay, pDelayConfig->ui32AdjustDelay);

    return RET_OK;
}

/**
 * Set Output Delay with adjust for output ports.
 * @see
*/
SINT32 AUDIO_SetOutputDelay (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_OUTPUT_DELAY_T * pDelayConfig)
{
    ADEC_MODULE_ID audioModule;
    OutctrlCmdSetDelay setOutCtrlDelay = {.Fs = LX_AUD_SAMPLING_FREQ_48_KHZ };
    EsoutctrlCmdSetDelay setSpdifDelay = {.Fs = LX_AUD_SAMPLING_FREQ_48_KHZ,.Ch = 2 };
    UINT32 outputDelay;

    if (pDelayConfig->output >= LX_AUD_MASTER_OUTPUT_MAX)
    {
        AUD_KDRV_ERROR ("output is out of range!!!\n");
        return RET_ERROR;
    }

    outputDelay = pDelayConfig->ui32Delay + pDelayConfig->ui32AdjustDelay;

    audioModule = pMasterInfo->outCtrlMod[pDelayConfig->output].module;
    setOutCtrlDelay.Delay = outputDelay;
    setOutCtrlDelay.Fs = pMasterInfo->outCtrlMod[pDelayConfig->output].samplingFreq;
    AUDIO_IMC_SendCmdParam (OUTCTRL_CMD_SET_DELAY, audioModule, sizeof (OutctrlCmdSetDelay),
        &setOutCtrlDelay);

    if (pDelayConfig->output == LX_AUD_MASTER_OUTPUT_SPDIF)
    {
        setSpdifDelay.Delay = outputDelay;
        setSpdifDelay.Fs = pMasterInfo->spdifSamplingFreq;
        AUDIO_IMC_SendCmdParam (ESOUTCTRL_CMD_SET_DELAY,
            gModESOutCtrlSpdif, sizeof (EsoutctrlCmdSetDelay), &setSpdifDelay);
    }
    else if (pDelayConfig->output == LX_AUD_MASTER_OUTPUT_ARC)
    {
        setSpdifDelay.Delay = outputDelay;
        setSpdifDelay.Fs = pMasterInfo->arcSamplingFreq;
        setSpdifDelay.Ch = gArcEsOutCtrlCh;
        AUDIO_IMC_SendCmdParam (ESOUTCTRL_CMD_SET_DELAY,
            gModESOutCtrlArc, sizeof (EsoutctrlCmdSetDelay), &setSpdifDelay);
    }
    pMasterInfo->outCtrlMod[pDelayConfig->output].ui32Delay = pDelayConfig->ui32Delay;
    pMasterInfo->outCtrlMod[pDelayConfig->output].ui32AdjustDelay = pDelayConfig->ui32AdjustDelay;

    AUD_KDRV_PRINT
        ("AUDIO_SetOutputDelay(Output:%d, Delay:%u, AdjustDelay:%u)\n",
        pDelayConfig->output, pDelayConfig->ui32Delay, pDelayConfig->ui32AdjustDelay);

    return RET_OK;
}

/**
 * Set balance for output ports.
 * @see
*/
SINT32 AUDIO_SetBalance (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_BALANCE_T * pBalanceConfig)
{
    ADEC_MODULE_ID audioModule;
    OutctrlCmdSetBalanced setOutCtrlBalanced;

    if (pBalanceConfig->output >= LX_AUD_MASTER_OUTPUT_MAX)
    {
        AUD_KDRV_ERROR ("output is out of range!!!\n");
        return RET_ERROR;
    }

    audioModule = pMasterInfo->outCtrlMod[pBalanceConfig->output].module;
    setOutCtrlBalanced.Balanced = pBalanceConfig->ui32Balance - 50;
    AUDIO_IMC_SendCmdParam (OUTCTRL_CMD_SET_BALANCED, audioModule, sizeof (OutctrlCmdSetBalanced),
        &setOutCtrlBalanced);

    pMasterInfo->outCtrlMod[pBalanceConfig->output].ui32Balance = pBalanceConfig->ui32Balance;

    AUD_KDRV_PRINT ("AUDIO_SetBalance(Output:%d, Balance:%d)\n", pBalanceConfig->output,
        pBalanceConfig->ui32Balance);

    return RET_OK;
}

/**
 * Set Volume for output ports.
 * @see
*/
SINT32 AUDIO_SetOutMode (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_OUT_MODE_T * pOutModeConfig)
{
    ADEC_MODULE_ID audioModule;
    OutctrlCmdSetPcmoutmode setPcmOutMode;

    if (pOutModeConfig->output >= LX_AUD_MASTER_OUTPUT_MAX)
    {
        AUD_KDRV_ERROR ("output is out of range!!!\n");
        return RET_ERROR;
    }

    audioModule = pMasterInfo->outCtrlMod[pOutModeConfig->output].module;
    setPcmOutMode.OutMode = pOutModeConfig->outMode;
    AUDIO_IMC_SendCmdParam (OUTCTRL_CMD_SET_PCMOUTMODE, audioModule,
        sizeof (OutctrlCmdSetPcmoutmode), &setPcmOutMode);

    pMasterInfo->outCtrlMod[pOutModeConfig->output].outMode = pOutModeConfig->outMode;

    AUD_KDRV_PRINT ("AUDIO_SetOutMode(Output:%d, OutMode:%d)\n", pOutModeConfig->output,
        pOutModeConfig->outMode);

    return RET_OK;
}

static void broadcast_renderer (void)
{
    int i;

    /* Check a render open status for EMP File Play Case. */
    for (i = 0; i < DEV_REN_NUM; i++)
    {
        struct aud_renderer_info *info;

        info = KDRV_AUDIO_GetRendererInfoIndex (i);
        if (!info)
            continue;
        if (!info->alloc_dev)
            continue;

        if (info->renderParam.input == LX_AUD_INPUT_SYSTEM)
        {
            AUDIO_NotifyEvent (info->alloc_dev, LX_AUD_EVENT_SPDIF_CHANGED);
        }
    }
}

static void broadcast_decoder (void)
{
    int i;

    /* Check a render open status for EMP File Play Case. */
    for (i = 0; i < DEV_DEC_NUM; i++)
    {
        struct aud_decoder_info *pDecInfo;

        pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (i);
        if (pDecInfo == NULL)
            continue;
        if (!pDecInfo->alloc_dev)
            continue;

        if (pDecInfo->decParam.input == LX_AUD_INPUT_SYSTEM)
        {
            AUDIO_NotifyEvent (pDecInfo->alloc_dev, LX_AUD_EVENT_SPDIF_CHANGED);
        }
    }
}

/**
 * Set SPDIF Output for output ports.
 * @see
*/
SINT32 AUDIO_SetSpdifOutput (LX_AUD_MASTER_CONFIG_SPDIF_OUTPUT_T * pSpdifOutputConfig)
{
    LX_AUD_MASTER_IEC_OUT_T prevSpdifOutputConfig;

    AUD_MAS_LOCK ();

    prevSpdifOutputConfig = g_AudSpdifOutputType;

    g_AudSpdifOutputType = pSpdifOutputConfig->spdifOutput;

    /* If SPDIF output type is changed, notify G-Streamer for ES only. */
    if (prevSpdifOutputConfig != g_AudSpdifOutputType)
        broadcast_renderer ();

    AUD_MAS_UNLOCK ();

    AUD_KDRV_PRINT ("AUDIO_SetSpdifOutput(%d)\n", pSpdifOutputConfig->spdifOutput);

    return RET_OK;
}

/**
 * Set SPDIF Output for output ports.
 * @see
*/
SINT32 AUDIO_GetSpdifOutput (LX_AUD_MASTER_CONFIG_SPDIF_OUTPUT_T * pSpdifOutputConfig)
{
    pSpdifOutputConfig->spdifOutput = g_AudSpdifOutputType;

    AUD_KDRV_PRINT ("AUDIO_GetSpdifOutput(%d)\n", pSpdifOutputConfig->spdifOutput);
    return RET_OK;
}

/**
 * Set IEC(SPDIF/ARC) Output for output ports.
 * @see
*/
SINT32 AUDIO_SetIecOutput (LX_AUD_MASTER_CONFIG_IEC_OUTPUT_T * pIecOutputConfig)
{
    DdpEncCmdSetChLockingMode setDdpEncChLockingMode;

    AUD_MAS_LOCK ();

    /* If SPDIF output type is changed, notify G-Streamer for ES only. */
    if (pIecOutputConfig->output == LX_AUD_MASTER_OUTPUT_SPDIF)
    {
        LX_AUD_MASTER_IEC_OUT_T prevAudSpdifOutputType;
        prevAudSpdifOutputType = g_AudSpdifOutputType;

        g_AudSpdifOutputType = pIecOutputConfig->iecOutput;

        if (prevAudSpdifOutputType != g_AudSpdifOutputType)
            broadcast_renderer ();
    }
    /* If ARC output type is changed, notify G-Streamer for ES only. */
    else if (pIecOutputConfig->output == LX_AUD_MASTER_OUTPUT_ARC)
    {
        LX_AUD_MASTER_IEC_OUT_T prevAudArcOutputType;
        prevAudArcOutputType = g_AudArcOutputType;

        g_AudArcOutputType = pIecOutputConfig->iecOutput;

        if (_gMasterInfo.earcOnOff || prevAudArcOutputType != g_AudArcOutputType)
            broadcast_renderer ();
    }

    if ((g_AudSpdifOutputType == LX_AUD_MASTER_IEC_OUT_FIXED_DD)
        || (g_AudArcOutputType == LX_AUD_MASTER_IEC_OUT_FIXED_DD)
        || (g_AudSpdifOutputType == LX_AUD_MASTER_IEC_OUT_FIXED_DDP)
        || (g_AudArcOutputType == LX_AUD_MASTER_IEC_OUT_FIXED_DDP))
    {
        setDdpEncChLockingMode.ch_lock_mode = 1;        // 5.1 Locked
        AUDIO_IMC_SendCmdParam (DDPENC_CMD_SET_CH_LOCKING_MODE, gModDDPEnc,
            sizeof (DdpEncCmdSetChLockingMode), &setDdpEncChLockingMode);
    }
    else
    {
        setDdpEncChLockingMode.ch_lock_mode = 0;        // Auto
        AUDIO_IMC_SendCmdParam (DDPENC_CMD_SET_CH_LOCKING_MODE, gModDDPEnc,
            sizeof (DdpEncCmdSetChLockingMode), &setDdpEncChLockingMode);
    }

    AUD_MAS_UNLOCK ();

    AUD_KDRV_PRINT ("AUDIO_SetIecOutput(output:%d, type:%d)\n", pIecOutputConfig->output,
        pIecOutputConfig->iecOutput);

    return RET_OK;
}

/**
 * Get IEC(SPDIF/ARC/EARC) Output for output ports.
 * @see
*/
SINT32 AUDIO_GetIecOutput (LX_AUD_MASTER_CONFIG_IEC_OUTPUT_T * pIecOutputConfig)
{
    if (pIecOutputConfig->output == LX_AUD_MASTER_OUTPUT_SPDIF)
    {
        pIecOutputConfig->iecOutput = g_AudSpdifOutputType;
    }
    else if (pIecOutputConfig->output == LX_AUD_MASTER_OUTPUT_ARC)
    {
        pIecOutputConfig->iecOutput = g_AudArcOutputType;
    }

    AUD_KDRV_PRINT ("AUDIO_GetIecOutput(output:%d, type:%d)\n", pIecOutputConfig->output,
        pIecOutputConfig->iecOutput);

    return RET_OK;
}

/**
 * Set SPDIF SCMS for output ports.
 * @see
*/
SINT32 AUDIO_SetSpdifScms (AUD_MASTER_INFO_T * pMasterInfo, LX_AUD_MASTER_SPDIF_SCMS_T spdifScms)
{
    SpdifCmdSetScms setSpdifScms;

    AUD_MAS_LOCK ();

    setSpdifScms.scms_type = spdifScms;
    AUDIO_IMC_SendCmdParam (SPDIF_CMD_SET_SCMS, gAdecOutMod[LX_AUD_MASTER_OUTPUT_SPDIF],
        sizeof (SpdifCmdSetScms), &setSpdifScms);

    pMasterInfo->spdifScms = spdifScms;

    AUD_MAS_UNLOCK ();

    AUD_KDRV_PRINT ("AUDIO_SetSpdifScms(%d)\n", spdifScms);
    return RET_OK;
}

/**
 * Set On or Off for SPDIF Output Light.
 * @see
*/
SINT32 AUDIO_SetSpdifOnOff (AUD_MASTER_INFO_T * pMasterInfo, UINT32 bOnOff)
{
    SpdifCmdSetLight setSpdifLight;

    AUD_MAS_LOCK ();

    setSpdifLight.onoff = bOnOff;
    AUDIO_IMC_SendCmdParam (SPDIF_CMD_SET_LIGHT, gAdecOutMod[LX_AUD_MASTER_OUTPUT_SPDIF],
        sizeof (SpdifCmdSetLight), &setSpdifLight);

    OS_MsecSleep (30);

    (void) AUDIO_EnableSPDIFOutput (bOnOff);

    pMasterInfo->spdifOnOff = bOnOff;

    AUD_MAS_UNLOCK ();

    AUD_KDRV_PRINT ("AUDIO_SetSpdifOnOff(%d)\n", bOnOff);
    return RET_OK;
}

/**
 * Set SPDIF Category Code.
 * @see
*/
SINT32 AUDIO_SetSpdifCategoryCode (AUD_MASTER_INFO_T * pMasterInfo, UINT32 categoryCode)
{
    SpdifCmdSetCategoryCode setSpdifCategoryCode;

    AUD_MAS_LOCK ();

    setSpdifCategoryCode.category_code = categoryCode;
    AUDIO_IMC_SendCmdParam (SPDIF_CMD_SET_CATEGORY_CODE, gAdecOutMod[LX_AUD_MASTER_OUTPUT_SPDIF],
        sizeof (SpdifCmdSetCategoryCode), &setSpdifCategoryCode);

    pMasterInfo->spdifCategoryCode = categoryCode;

    AUD_MAS_UNLOCK ();

    AUD_KDRV_PRINT ("AUDIO_SetSpdifCategoryCode(%d)\n", categoryCode);
    return RET_OK;
}

/**
 * Set ARC SCMS for output ports.
 * @see
*/
SINT32 AUDIO_SetArcScms (AUD_MASTER_INFO_T * pMasterInfo, LX_AUD_MASTER_ARC_SCMS_T arcScms)
{
    ArcCmdSetScms setArcScms;

    AUD_MAS_LOCK ();

    setArcScms.scms_type = arcScms;
    AUDIO_IMC_SendCmdParam (ARC_CMD_SET_SCMS, gAdecOutMod[LX_AUD_MASTER_OUTPUT_ARC],
        sizeof (ArcCmdSetScms), &setArcScms);
#ifdef HAVE_EARC
    MIXED_IP_AUDIO_SetEarcScms (arcScms);
#endif
    pMasterInfo->arcScms = arcScms;

    AUD_MAS_UNLOCK ();

    AUD_KDRV_PRINT ("AUDIO_SetArcScms(%d)\n", arcScms);
    return RET_OK;
}

/**
 * Set ARC Category Code.
 * @see
*/
SINT32 AUDIO_SetArcCategoryCode (AUD_MASTER_INFO_T * pMasterInfo, UINT32 categoryCode)
{
    ArcCmdSetCategoryCode setArcCategoryCode;

    AUD_MAS_LOCK ();

    setArcCategoryCode.category_code = categoryCode;
    AUDIO_IMC_SendCmdParam (ARC_CMD_SET_CATEGORY_CODE, gAdecOutMod[LX_AUD_MASTER_OUTPUT_ARC],
        sizeof (ArcCmdSetCategoryCode), &setArcCategoryCode);
#ifdef HAVE_EARC
    MIXED_IP_AUDIO_SetEarcCategoryCode (categoryCode);
#endif
    pMasterInfo->arcCategoryCode = categoryCode;

    AUD_MAS_UNLOCK ();

    AUD_KDRV_PRINT ("AUDIO_SetArcCategoryCode(%d)\n", categoryCode);
    return RET_OK;
}

/**
 * Set bass for output ports.
 * @see
*/
SINT32 AUDIO_SetBass (LX_AUD_MASTER_CONFIG_BASS_T * pBassConfig)
{
    AUD_KDRV_PRINT ("AUDIO_SetBass(%d) : Not Supported!!!\n", pBassConfig->ui32Bass);
    return RET_OK;
}

/**
 * Set treble for output ports.
 * @see
*/
SINT32 AUDIO_SetTreble (LX_AUD_MASTER_CONFIG_TREBLE_T * pTrebleConfig)
{
    AUD_KDRV_PRINT ("AUDIO_SetTreble(%d) : Not Supported!!!\n", pTrebleConfig->ui32Treble);
    return RET_OK;
}

/**
 * Set input port.
 * @see
*/
SINT32 AUDIO_SetADCInputPort (UINT32 adcInputPort)
{
#ifndef _AUDIO_FPGA_TEST
    //Set ADC Input port for Mixed IP Module
    (void) MIXED_IP_AUDIO_SetADCPortNumber (adcInputPort);
#endif

    AUD_KDRV_PRINT ("AUDIO_SetADCInputPort(%d)\n", adcInputPort);
    return RET_OK;
}

/**
 * Set Volume for DAC Port.
 * @see
*/
SINT32 AUDIO_SetDacVolume (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_DAC_VOLUME_T * pDacVolumeConfig)
{
#ifndef _AUDIO_FPGA_TEST
    LX_AUD_DAC_VOL_T dacVol;

    dacVol.portNum = pDacVolumeConfig->dacPort;
    dacVol.hwVolume = (UINT16) pDacVolumeConfig->ui32Volume;
    dacVol.mode = LX_AUD_DAC_MIXEDIP;
    dacVol.swVolume = 0;        //not used now
    dacVol.scartGain = 0;       //not used now

    MIXED_IP_AUDIO_SetDACOutVolume (dacVol);

    AUD_KDRV_PRINT ("AUDIO_SetDacVolume(port:%d, volume:%d)\n", dacVol.portNum, dacVol.hwVolume);
#endif

    return RET_OK;
}

/**
 * Set Volume for DAC Port.
 * @see
*/
SINT32 AUDIO_SetDacMute (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_DAC_MUTE_T * pDacMuteConfig)
{
#ifndef _AUDIO_FPGA_TEST
    LX_AUD_OUTPUT_PORT_MUTE_T dacMute;

    dacMute.portNum = pDacMuteConfig->dacPort;
    dacMute.bHwOnOff = (BOOLEAN) pDacMuteConfig->ui32Mute;
    dacMute.mode = pDacMuteConfig->mode;
    dacMute.bSwOnOff = 0;       //not used now

    MIXED_IP_AUDIO_SetDACOutMute (dacMute);

    AUD_KDRV_PRINT ("AUDIO_SetDacVolume(port:%d, mute:%d, mode:%d)\n", dacMute.portNum,
        dacMute.bHwOnOff, dacMute.mode);
#endif

    return RET_OK;
}

/**
 * Set input volume for index.
 * @see
*/
SINT32 AUDIO_SetInputVolume (UINT32 index, UINT32 volume)
{
    if (index >= MAX_DEV_INDEX)
    {
        AUD_KDRV_ERROR ("index(%d) is invalid.\n", index);
        return RET_ERROR;
    }

    /* Update global value before module connect. */
    _gInputCtrlInfo[index].ui32InputCtrlVolume = volume;

    AUD_KDRV_PRINT ("dev:%d, volume:%x\n", index, volume);

    KDRV_AUDIO_SetInputCtrlVolume (index, volume);

    return RET_OK;
}

/**
 * Set ease volume for index.
 * @see
*/
SINT32 AUDIO_SetIndexEaseVolume (UINT32 index, UINT32 volume, UINT32 duration, UINT32 easeType)
{
    if (index >= MAX_DEV_INDEX)
    {
        AUD_KDRV_ERROR ("index(%d) is invalid.\n", index);
        return RET_ERROR;
    }

    AUD_KDRV_PRINT ("index:%d, volume:%x, duration:%d, type:%d.\n", index, volume, duration,
        easeType);

    KDRV_AUDIO_SetEaseVolume (index, volume, duration, easeType);

    return RET_OK;
}

/**
 * Set input mute for index.
 * @see
*/
SINT32 AUDIO_SetInputMute (UINT32 index, UINT32 mute, LX_AUD_DEV_OUT_TYPE_T outType)
{
    /* Update global value before module connect. */
    if (outType == LX_AUD_DEV_OUT_PCM)
    {
        if (index >= MAX_DEV_INDEX)
        {
            AUD_KDRV_ERROR ("index(%d) is invalid.\n", index);
            return RET_ERROR;
        }

        _gInputCtrlInfo[index].ui32InputCtrlMute = mute;
    }
    else
    {
        UINT32 indexInputCtrl = 0;

        indexInputCtrl = index + MAX_DEV_INDEX;
        if (indexInputCtrl >= NUM_OF_INPUTCTRL)
        {
            AUD_KDRV_ERROR ("index(%d) is invalid.\n", index);
            return RET_ERROR;
        }

        _gInputCtrlInfo[indexInputCtrl].ui32InputCtrlMute = mute;
    }

    AUD_KDRV_PRINT ("dev:%d, mute:%x, type:%d\n", index, mute, outType);

    KDRV_AUDIO_SetInputCtrlMute (index, mute, outType);

    return RET_OK;
}

/**
 * Set input delay for index.
 * @see
*/
SINT32 AUDIO_SetInputDelay (UINT32 index, UINT32 delay, LX_AUD_DEV_OUT_TYPE_T outType)
{
    UINT32 indexInputCtrl = 0;

    /* Update global value before module connect. */
    if (outType == LX_AUD_DEV_OUT_PCM)
    {
        if (index >= MAX_DEV_INDEX)
        {
            AUD_KDRV_ERROR ("index(%d) is invalid.\n", index);
            return RET_ERROR;
        }

        _gInputCtrlInfo[index].ui32InputCtrlDelay = delay;
    }
    else                        //if(outType == LX_AUD_DEV_OUT_ES)
    {
        indexInputCtrl = index + MAX_DEV_INDEX;
        if (indexInputCtrl >= NUM_OF_INPUTCTRL)
        {
            AUD_KDRV_ERROR ("index(%d) is invalid.\n", index);
            return RET_ERROR;
        }

        _gInputCtrlInfo[indexInputCtrl].ui32InputCtrlDelay = delay;
    }

    AUD_KDRV_PRINT ("dev:%d, delay:%d, type:%d\n", index, delay, outType);

    KDRV_AUDIO_SetInputCtrlDelay (index, delay, outType);

    return RET_OK;
}

/**
 * Get input volume for index.
 * @see
*/
UINT32 AUDIO_GetInputDelay (UINT32 index)
{
    UINT32 delay = 0;

    if (index >= MAX_DEV_INDEX)
    {
        AUD_KDRV_ERROR ("index(%d) is invalid.\n", index);
        return delay;
    }

    delay = _gInputCtrlInfo[index].ui32InputCtrlDelay;

    AUD_KDRV_PRINT ("index:%d, delay:%x\n", index, delay);

    return delay;
}


/**
 * Get renderer delay.
 *
 * @param 	index			[in] device index.
 * @param 	devType			[in] device type.
 * @param 	pDelay			[out] total delay ms.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlDecoder().
 */
SINT32 AUDIO_GetIndexDelay (LX_AUD_GET_INDEX_DELAY_T * pGetIndexDelay)
{
    SINT32 retVal = RET_OK;
    UINT32 delay = 0;
    BOOLEAN lipsyncOnOff = FALSE;
    AUD_DEV_INFO_T *dev_info;

    // initial Setting
    pGetIndexDelay->ui32Delay = 40;     // DEFAULT_DELAY
    pGetIndexDelay->bLipsyncOnOff = 0;  // OFF

    dev_info =
        AUDIO_RM_GetDeviceIndex (pGetIndexDelay->ui32Index, pGetIndexDelay->devType,
        LX_AUD_DEV_OUT_PCM);
    if (!dev_info)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_GetDeviceIndex(%d) failed!!!\n", retVal);
        return RET_ERROR;
    }

    retVal = AUDIO_GetRenderDelay (dev_info, &delay);
    retVal |= AUDIO_GetLipsyncOnOff (dev_info, &lipsyncOnOff);

    pGetIndexDelay->ui32Delay = delay;
    pGetIndexDelay->bLipsyncOnOff = lipsyncOnOff;

    return retVal;
}

SINT32 _SetEarcOnOff (AUD_MASTER_INFO_T * pMasterInfo, BOOLEAN bOnOff)
{
    BOOLEAN prevEarcOnOff;

    prevEarcOnOff = pMasterInfo->earcOnOff;

    pMasterInfo->earcOnOff = bOnOff;

    // TO DO for EARC Output.
//    if (prevEarcOnOff != pMasterInfo->earcOnOff)
    {
        AUD_MOD_INFO_T *pModInfo;
        AUD_STATUS_T prevStatus = AUD_STATUS_NONE;

        pModInfo = AUDIO_RM_GetModuleInfo (ADEC_MODULE_OUT_ARC);

        if (pModInfo->status == AUD_STATUS_START)
        {
            prevStatus = AUD_STATUS_START;
            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, ADEC_MODULE_OUT_ARC);
            AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, ADEC_MODULE_OUT_ARC);
        }

        {
            ArcCmdSetOutmode setArcOutMode = { };
            memset (&setArcOutMode, 0, sizeof (ArcCmdSetOutmode));

            if (pMasterInfo->arcOutputFormat == LX_AUD_MASTER_IEC_OUT_ES)
            {
                setArcOutMode.out_format = gArcOutModeFormat;
                setArcOutMode.Fs = g_arcFrameRate;
                MIXED_IP_AUDIO_SetArcFreq (g_arcFrameRate);
            }
            else
            {
                setArcOutMode.out_format = LX_AUD_MASTER_IEC_OUT_PCM;
                setArcOutMode.Fs = LX_AUD_SAMPLING_FREQ_48_KHZ;
                MIXED_IP_AUDIO_SetArcFreq (LX_AUD_SAMPLING_FREQ_48_KHZ);
            }


            if (bOnOff == ON)
                setArcOutMode.out_port = 2;     // EARC_SPDIF
            else
                setArcOutMode.out_port = 0;     // ARC

            memcpy (&gPrevArcOutMode, &setArcOutMode, sizeof (ArcCmdSetOutmode));

            AUDIO_IMC_SendCmdParam (ARC_CMD_SET_OUTFORMAT, gAdecOutMod[LX_AUD_MASTER_OUTPUT_ARC],
                sizeof (ArcCmdSetOutmode), &setArcOutMode);
        }

        if (prevStatus == AUD_STATUS_START)
        {
            AUDIO_IMC_SendCmd (ADEC_CMD_INIT, ADEC_MODULE_OUT_ARC);
            AUDIO_IMC_SendCmd (ADEC_CMD_START, ADEC_MODULE_OUT_ARC);
        }

#ifdef HAVE_EARC
        MIXED_IP_AUDIO_SetEarcOnOff (bOnOff);
#endif
    }

    AUD_KDRV_DEBUG ("AUDIO_SetEarcOnOff(earcOnOff : %d)\n", bOnOff);
    return RET_OK;
}

/**
 * Set EARC Output or ARC Output.
 * @see
*/
SINT32 AUDIO_SetEarcOnOff (AUD_MASTER_INFO_T * pMasterInfo, BOOLEAN bOnOff)
{
    AUD_MAS_LOCK ();

    _SetEarcOnOff (pMasterInfo, bOnOff);

    AUD_MAS_UNLOCK ();

    return RET_OK;
}

/**
 * Enable ARC Receiver.
 * @see
*/
SINT32 AUDIO_EnableArcReceiver (AUD_MASTER_INFO_T * pMasterInfo, BOOLEAN bOnOff)
{
    BOOLEAN prevArcStatus;

    prevArcStatus = pMasterInfo->arcOnOff;

    pMasterInfo->arcOnOff = bOnOff;

    /* If ARC is On, Notify appication layer. */
    if (prevArcStatus != pMasterInfo->arcOnOff)
        broadcast_renderer ();

    AUD_KDRV_DEBUG ("AUDIO_EnableArcReceiver(arcOnOff : %d)\n", bOnOff);
    return RET_OK;
}

/**
 * Enable SoundBar or Wireless SoundBar.
 * @see
*/
SINT32 AUDIO_EnableSoundBar (AUD_MASTER_INFO_T * pMasterInfo, LX_AUD_MASTER_SOUNDBAR_T bOnOff)
{
    LX_AUD_MASTER_SOUNDBAR_T prevSoundbarStatus;

    /* If sound bar is off, SPDIF ID Data is cleared. DDI does not call AUDIO_SetSoundBarParam function. */
    if ((bOnOff.ui32SoundBarOnOff == FALSE
            && pMasterInfo->soundBarStatus.ui32SoundBarOnOff == TRUE)
        || (bOnOff.ui32SoundFrameOnOff == FALSE
            && pMasterInfo->soundBarStatus.ui32SoundFrameOnOff == TRUE))
    {
        AUDIO_IMC_SendCmd (SPDIF_CMD_CLEAR_FMT_FOR_SOUNDBAR,
            gAdecOutMod[LX_AUD_MASTER_OUTPUT_SPDIF]);
        memset (&gSoundbarParam, 0, sizeof (LX_AUD_MASTER_SOUNDBAR_PARAM_T));
    }

    prevSoundbarStatus.ui32SoundBarOnOff = pMasterInfo->soundBarStatus.ui32SoundBarOnOff;
    prevSoundbarStatus.ui32SoundFrameOnOff = pMasterInfo->soundBarStatus.ui32SoundFrameOnOff;
    prevSoundbarStatus.ui32WisaSpkOnOff = pMasterInfo->soundBarStatus.ui32WisaSpkOnOff;
    prevSoundbarStatus.ui32BlueToothOnOff = pMasterInfo->soundBarStatus.ui32BlueToothOnOff;
    prevSoundbarStatus.ui32BTSurroundOnOff = pMasterInfo->soundBarStatus.ui32BTSurroundOnOff;

    pMasterInfo->soundBarStatus.ui32SoundBarOnOff = bOnOff.ui32SoundBarOnOff;
    pMasterInfo->soundBarStatus.ui32SoundFrameOnOff = bOnOff.ui32SoundFrameOnOff;
    pMasterInfo->soundBarStatus.ui32WisaSpkOnOff = bOnOff.ui32WisaSpkOnOff;
    pMasterInfo->soundBarStatus.ui32BlueToothOnOff = bOnOff.ui32BlueToothOnOff;
    pMasterInfo->soundBarStatus.ui32BTSurroundOnOff = bOnOff.ui32BTSurroundOnOff;

    /* If sound bar is off, SPDIF ID Data is cleared. DDI does not call AUDIO_SetSoundBarParam function. */
    if ((prevSoundbarStatus.ui32SoundBarOnOff !=
            pMasterInfo->soundBarStatus.ui32SoundBarOnOff)
        || (prevSoundbarStatus.ui32SoundFrameOnOff !=
            pMasterInfo->soundBarStatus.ui32SoundFrameOnOff)
        || (prevSoundbarStatus.ui32WisaSpkOnOff != pMasterInfo->soundBarStatus.ui32WisaSpkOnOff)
        || (prevSoundbarStatus.ui32BlueToothOnOff !=
            pMasterInfo->soundBarStatus.ui32BlueToothOnOff)
        || (prevSoundbarStatus.ui32BTSurroundOnOff !=
            pMasterInfo->soundBarStatus.ui32BTSurroundOnOff))
    {
        broadcast_renderer ();
    }

    AUD_KDRV_DEBUG
        ("AUDIO_EnableSoundBar(soundbar : %d, soundframe : %d, wisa : %d, BT : %d, SE_BT : %d)\n",
        bOnOff.ui32SoundBarOnOff, bOnOff.ui32SoundFrameOnOff,
        bOnOff.ui32WisaSpkOnOff, bOnOff.ui32BlueToothOnOff, bOnOff.ui32BTSurroundOnOff);
    return RET_OK;
}

/**
 * Sound Bar Status Callback function.
 * @param 	_param			[out] parameters.
 * @param 	_paramLen		[out] length of parameters.
 * @param 	_cbParam		[in] callback parameters.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		AUDIO_SetSoundBarParam
 */
SINT32 _AUDIO_MstSoundBarStatusCb (void *_param, int _paramLen, void *_cbParam)
{
    SpdifEvtGetFmtForSoundbar *pSoundBarStatus = (SpdifEvtGetFmtForSoundbar *) _param;
    AUD_MASTER_INFO_T *pMasterInfo = (AUD_MASTER_INFO_T *) _cbParam;

    pMasterInfo->soundBarStatus.ui32SubFrameID = pSoundBarStatus->id;
    pMasterInfo->soundBarStatus.ui32SubFrameData = pSoundBarStatus->data;
    pMasterInfo->soundBarStatus.ui32SubFrameCheckSum = pSoundBarStatus->checksum;

    pMasterInfo->soundBarStatus.ui32SubFrameData |= (pSoundBarStatus->reserved << 16);

    // Print For Debug
    if (_paramLen != sizeof (SpdifEvtGetFmtForSoundbar))
    {
        AUD_KDRV_ERROR
            ("SoundBar Status : Param Length Error[Expected:%zd][Input:%d]\n",
            sizeof (SpdifEvtGetFmtForSoundbar), _paramLen);
        return RET_ERROR;
    }

    AUD_KDRV_IMC_NOTI
        ("SoundBar Status : id(0x%x), data(0x%x), res(0x%x), CS(0x%x)\n",
        pSoundBarStatus->id, pSoundBarStatus->data, pSoundBarStatus->reserved,
        pSoundBarStatus->checksum);
    AUD_KDRV_DEBUG ("SoundBar Status : ui32SubFrameData(0x%x)\n",
        pMasterInfo->soundBarStatus.ui32SubFrameData);
    return RET_OK;
}

/**
 * Set SoundBar ID and Data.
 * @see
*/
SINT32 AUDIO_SetSoundBarParam (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_SOUNDBAR_PARAM_T * pSoundbarParam)
{
    SpdifCmdSetFmtForSoundbar setSoundbarFormat;

    AUDIO_IMC_RegisterEvent (pMasterInfo->alloc_dev, pMasterInfo,
        _AUDIO_MstSoundBarStatusCb, gAdecOutMod[LX_AUD_MASTER_OUTPUT_SPDIF],
        SPDIF_EVT_GET_FMT_FOR_SOUNDBAR, IMC_ACTION_ONCE, 1);

    setSoundbarFormat.id = pSoundbarParam->ui32ID;
    if (g_AudKdrv.bSuspended == TRUE)
    {
        setSoundbarFormat.mute = OFF;
        pSoundbarParam->ui32Data &= ~(0x1 << 7);
    }
    else
        setSoundbarFormat.mute = (pSoundbarParam->ui32Data >> 7) & 0x1;
    setSoundbarFormat.volume = pSoundbarParam->ui32Data & 0x7F;
    AUDIO_IMC_SendCmdParam (SPDIF_CMD_SET_FMT_FOR_SOUNDBAR,
        gAdecOutMod[LX_AUD_MASTER_OUTPUT_SPDIF], sizeof (SpdifCmdSetFmtForSoundbar),
        &setSoundbarFormat);

    memcpy (&gSoundbarParam, pSoundbarParam, sizeof (LX_AUD_MASTER_SOUNDBAR_PARAM_T));

    AUD_KDRV_PRINT ("AUDIO_SetSoundBarParam(mute:%d vol:%d)\n", setSoundbarFormat.mute,
        setSoundbarFormat.volume);

    return RET_OK;
}

/**
 * Set SoundBar Power On/Off.
 * @see
*/
SINT32 AUDIO_SetSoundBarPower (AUD_MASTER_INFO_T * pMasterInfo, UINT32 bOnOff)
{
    SpdifCmdOnoffSoundbar setSoundBarPower;

    AUDIO_IMC_RegisterEvent (pMasterInfo->alloc_dev, pMasterInfo,
        _AUDIO_MstSoundBarStatusCb, gAdecOutMod[LX_AUD_MASTER_OUTPUT_SPDIF],
        SPDIF_EVT_GET_FMT_FOR_SOUNDBAR, IMC_ACTION_ONCE, 1);

    setSoundBarPower.onoff = bOnOff;

    AUDIO_IMC_SendCmdParam (SPDIF_CMD_ONOFF_SOUNDBAR, gAdecOutMod[LX_AUD_MASTER_OUTPUT_SPDIF],
        sizeof (SpdifCmdOnoffSoundbar), &setSoundBarPower);

    gSoundBarPowerOnOff = bOnOff;

    AUD_KDRV_PRINT ("AUDIO_SetSoundBarPower(onOff : %d)\n", bOnOff);

    return RET_OK;
}

/**
 * Set SoundBar Command.
 * @see
*/
SINT32 AUDIO_SetSoundBarCmd (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_SOUNDBAR_CMD_T * pSoundbarCmd)
{
    SpdifCmdSetEqbypassForSoundbar setSoundBarEqBypass;
    SpdifCmdSetWooferlevelForSoundbar setSoundBarWooferLevel;
    SpdifCmdSetWirelessresetForSoundbar setSoundBarWirelessReset;

    AUDIO_IMC_RegisterEvent (pMasterInfo->alloc_dev, pMasterInfo,
        _AUDIO_MstSoundBarStatusCb, gAdecOutMod[LX_AUD_MASTER_OUTPUT_SPDIF],
        SPDIF_EVT_GET_FMT_FOR_SOUNDBAR, IMC_ACTION_ONCE, 1);

    /* Set a Soundbar Command Mode */
    if (pSoundbarCmd->cmdMode == LX_AUD_MASTER_SB_CMD_AUTO_VOLUME)
    {
        setSoundBarEqBypass.onoff = pSoundbarCmd->ui32CmdParam & 0x1;
        AUDIO_IMC_SendCmdParam (SPDIF_CMD_SET_EQBYPASS_FOR_SOUNDBAR,
            gAdecOutMod[LX_AUD_MASTER_OUTPUT_SPDIF], sizeof (SpdifCmdSetEqbypassForSoundbar),
            &setSoundBarEqBypass);
    }
    else if (pSoundbarCmd->cmdMode == LX_AUD_MASTER_SB_CMD_WOOFER_LEVEL)
    {
        setSoundBarWooferLevel.level = pSoundbarCmd->ui32CmdParam & 0xF;
        AUDIO_IMC_SendCmdParam (SPDIF_CMD_SET_WOOFERLEVEL_FOR_SOUNDBAR,
            gAdecOutMod[LX_AUD_MASTER_OUTPUT_SPDIF], sizeof (SpdifCmdSetWooferlevelForSoundbar),
            &setSoundBarWooferLevel);
    }
    else if (pSoundbarCmd->cmdMode == LX_AUD_MASTER_SB_CMD_WIRELESS_RESET)
    {
        setSoundBarWirelessReset.reset = pSoundbarCmd->ui32CmdParam & 0x1;
        AUDIO_IMC_SendCmdParam (SPDIF_CMD_SET_WIRELESSRESET_FOR_SOUNDBAR,
            gAdecOutMod[LX_AUD_MASTER_OUTPUT_SPDIF], sizeof (SpdifCmdSetWirelessresetForSoundbar),
            &setSoundBarWirelessReset);
    }
    else
    {
        AUD_KDRV_ERROR ("(cmd : %d, param : %d)\n", pSoundbarCmd->cmdMode,
            pSoundbarCmd->ui32CmdParam);
        return RET_ERROR;
    }

    AUD_KDRV_DEBUG ("(cmd : %d, param : %d)\n", pSoundbarCmd->cmdMode, pSoundbarCmd->ui32CmdParam);

    return RET_OK;
}

/**
 * Get SoundBar Status.
 * @see
*/
SINT32 AUDIO_GetSoundBarStatus (LX_AUD_MASTER_SOUNDBAR_STATUS_T * pSoundbarStatus)
{
    memcpy (pSoundbarStatus, &(_gMasterInfo.soundBarStatus),
        sizeof (LX_AUD_MASTER_SOUNDBAR_STATUS_T));

    AUD_KDRV_PRINT ("AUDIO_GetSoundBarStatus(%x %x %x)\n",
        pSoundbarStatus->ui32SubFrameID, pSoundbarStatus->ui32SubFrameData,
        pSoundbarStatus->ui32SubFrameCheckSum);
    return RET_OK;
}

/**
 * Set Main Decoder Index for SPDIF ES Output.
 * @see
*/
SINT32 AUDIO_SetMainDecoderIndex (UINT32 mainDecoderIdx)
{
    BOOLEAN bMainDecoderIndexChanged = FALSE;

    /* If SPDIF output type is changed, notify G-Streamer for ES only. */
    if (_gMainAudioIndex != mainDecoderIdx)
    {
#ifdef USE_DESTROY_DECLIB
        KDRV_AUDIO_DestroyDecLib ();
#endif
        bMainDecoderIndexChanged = TRUE;
    }

    _gMainAudioIndex = mainDecoderIdx;

    if (bMainDecoderIndexChanged)
    {
        broadcast_renderer ();
        broadcast_decoder ();
    }

    AUD_KDRV_DEBUG ("AUDIO_SetMainDecoderIndex(%d)\n", mainDecoderIdx);
    return RET_OK;
}

/**
 * Get Main Decoder Index for SPDIF ES Output.
 * @see KDRV_AUDIO_IoctlDecoder
*/
SINT32 AUDIO_GetMainDecoderIndex (UINT32 * pMainDecoderIdx)
{
    //Sanity check
    if (pMainDecoderIdx == NULL)
        return RET_ERROR;

    //Copy main decoder index.
    *pMainDecoderIdx = _gMainAudioIndex;

    AUD_KDRV_DEBUG ("AUDIO_GetMainDecoderIndex(%d)\n", *pMainDecoderIdx);
    return RET_OK;
}

/**
 * Set Delay for Mixer Port.
 * @see
*/
SINT32 AUDIO_SetMixerVolume (LX_AUD_MASTER_CONFIG_MIXER_VOLUME_T * pMixerVolumeConfig)
{
    ADEC_MODULE_ID audioModule;
    ADEC_MODULE_ID admixModule = gModADMixer;
    MSMixCmdSetVolume setMSMixVolume;
    UINT32 mixPort = 0;
    MixCmdSetGain setMixGain;
    UINT32 preMixVolume = 0;

    if (pMixerVolumeConfig->mixer > LX_AUD_MASTER_MIXER_MAX)
    {
        AUD_KDRV_ERROR ("mixer[%d] is out of range!!!\n", pMixerVolumeConfig->mixer);
        return RET_ERROR;
    }

    if (pMixerVolumeConfig->ui32Port >= MAX_IN_PORT)
    {
        AUD_KDRV_ERROR ("mixer input port[%d] is out of range!!!\n", pMixerVolumeConfig->ui32Port);
        return RET_ERROR;
    }

    audioModule = pMixerVolumeConfig->mixer + gModMixer0;

    if (gbUseNewModule)
    {
        bool gainMute = (pMixerVolumeConfig->ui32Volume < 10);

        _gInputCtrlInfo[pMixerVolumeConfig->ui32Port].ui32OutputMute = gainMute;
        KDRV_AUDIO_SetOutputMute (pMixerVolumeConfig->ui32Port, gainMute);
    }

    if (pMixerVolumeConfig->ui32Port < DEV_DEC_NUM)
    {
        preMixVolume = _gMasterInfo.mixerInPortVolume[pMixerVolumeConfig->ui32Port];
        if (_gMainAudioIndex == pMixerVolumeConfig->ui32Port)
            mixPort = 0;
        else
        {
            if (_gMainAudioIndex < DEV_DEC_NUM)
                mixPort = 1;
            else
                mixPort = pMixerVolumeConfig->ui32Port;
        }

        setMixGain.port = mixPort;
        setMixGain.gain = pMixerVolumeConfig->ui32Volume;
        AUDIO_IMC_SendCmdParam (MIX_CMD_SET_GAIN, audioModule, sizeof (MixCmdSetGain), &setMixGain);
        AUDIO_IMC_SendCmdParam (MIX_CMD_SET_GAIN, gModMixer1, sizeof (MixCmdSetGain), &setMixGain);
        AUD_KDRV_DEBUG ("AUDIO_SetMixerVolume(port:%d, gain:%d)\n", setMixGain.port,
            setMixGain.gain);

        setMSMixVolume.port = mixPort;
        setMSMixVolume.volume = pMixerVolumeConfig->ui32Volume;
        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_VOLUME, admixModule, sizeof (setMSMixVolume),
            &setMSMixVolume);
    }
    else
    {
        setMixGain.port = pMixerVolumeConfig->ui32Port;
        setMixGain.gain = pMixerVolumeConfig->ui32Volume;
        AUDIO_IMC_SendCmdParam (MIX_CMD_SET_GAIN, gModMixer1, sizeof (MixCmdSetGain), &setMixGain);
        AUD_KDRV_DEBUG ("AUDIO_SetMixerVolume(port:%d, gain:%d)\n", setMixGain.port,
            setMixGain.gain);
    }

    _gMasterInfo.mixerInPortVolume[pMixerVolumeConfig->ui32Port] = pMixerVolumeConfig->ui32Volume;

    if (_gMasterInfo.mixerInPortVolume[pMixerVolumeConfig->ui32Port] == 0)
        KDRV_AUDIO_EnableMSMixer (pMixerVolumeConfig->ui32Port, FALSE);
    else if ((preMixVolume == 0)
        && (_gMasterInfo.mixerInPortVolume[pMixerVolumeConfig->ui32Port] != 0))
        KDRV_AUDIO_EnableMSMixer (pMixerVolumeConfig->ui32Port, TRUE);

    return RET_OK;
}

/**
 * Set Mute for MS12 Mixer Port.
 * @see
*/
SINT32 AUDIO_SetMixerMute (LX_AUD_MASTER_CONFIG_MIXER_MUTE_T * pMixerMuteConfig)
{
    ADEC_MODULE_ID admixModule = gModADMixer;
    MSMixCmdFader setMSMixFader;
    UINT32 mixPort = 0;

    if ((pMixerMuteConfig->ui32EaseType == LX_AUD_EASE_NONE)
        || (pMixerMuteConfig->ui32EaseType >= LX_AUD_EASE_MAX))
    {
        AUD_KDRV_ERROR ("easeType[%d] is out of range!!!\n", pMixerMuteConfig->ui32EaseType);
        return RET_ERROR;
    }

    if (pMixerMuteConfig->ui32Port < DEV_DEC_NUM)
    {
        if (_gMainAudioIndex == pMixerMuteConfig->ui32Port)
            mixPort = 0;
        else
        {
            if (_gMainAudioIndex < DEV_DEC_NUM)
                mixPort = 1;
            else
                mixPort = pMixerMuteConfig->ui32Port;
        }

        setMSMixFader.port = mixPort;
        setMSMixFader.fader.attenuation = (pMixerMuteConfig->ui32Mute == ON) ? -96 : 0;
        setMSMixFader.fader.duration = pMixerMuteConfig->ui32Duration;
        setMSMixFader.fader.type = pMixerMuteConfig->ui32EaseType - 1;
        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_FADEINOUT, admixModule, sizeof (MSMixCmdFadeInOut),
            &setMSMixFader);

        _gMasterInfo.msmixerInPortMute[pMixerMuteConfig->ui32Port] = pMixerMuteConfig->ui32Mute;

        AUD_KDRV_DEBUG
            ("AUDIO_SetMixerMute(port:%d, Mute:%d, Duration:%d, easeType:%d)\n",
            setMSMixFader.port, setMSMixFader.fader.attenuation, setMSMixFader.fader.duration,
            setMSMixFader.fader.type);
    }

    return RET_OK;
}

void AUDIO_DisableADMixerMainPort (UINT32 mainAudioIndex)
{
    UINT32 subAudioIndex = 0;
    AUD_DEV_INFO_T *master_dev;

    master_dev = AUDIO_RM_GetDevInfo (LX_AUD_DEV_MAS0);
    if (!master_dev)
    {
        par_error ("no master\n");
        return;
    }

    KDRV_AUDIO_DisconnectRenderer_Master (mainAudioIndex, master_dev);
    for (subAudioIndex = 0; subAudioIndex < DEV_DEC_NUM; subAudioIndex++)
    {
        if (subAudioIndex == mainAudioIndex)
            continue;

        KDRV_AUDIO_DisconnectRenderer_Master (subAudioIndex, master_dev);
    }

    return;
}

void AUDIO_EnableADMixerMainPort (UINT32 mainAudioIndex)
{
    LX_AUD_MASTER_CONFIG_MIXER_VOLUME_T mixerVolumeConfig;
    LX_AUD_MASTER_CONFIG_MIXER_MUTE_T mixerMuteConfig;
    UINT32 subAudioIndex = 0;
    AUD_DEV_INFO_T *master_dev;

    master_dev = AUDIO_RM_GetDevInfo (LX_AUD_DEV_MAS0);
    if (!master_dev)
    {
        par_error ("no master\n");
        return;
    }

    for (subAudioIndex = 0; subAudioIndex < DEV_DEC_NUM; subAudioIndex++)
    {
        if (subAudioIndex == mainAudioIndex)
            continue;

        KDRV_AUDIO_ConnectRenderer_Master (subAudioIndex, master_dev);
    }
    KDRV_AUDIO_ConnectRenderer_Master (mainAudioIndex, master_dev);

    for (subAudioIndex = 0; subAudioIndex < DEV_DEC_NUM; subAudioIndex++)
    {
        if (subAudioIndex == mainAudioIndex)
            continue;

        mixerMuteConfig.ui32Port = subAudioIndex;
        mixerMuteConfig.ui32Mute = _gMasterInfo.msmixerInPortMute[subAudioIndex];
        mixerMuteConfig.ui32Duration = 6;
        mixerMuteConfig.ui32EaseType = LX_AUD_EASE_LINEAR;
        AUDIO_SetMixerMute (&mixerMuteConfig);

        mixerVolumeConfig.mixer = LX_AUD_MASTER_MIXER_0;
        mixerVolumeConfig.ui32Port = subAudioIndex;
        mixerVolumeConfig.ui32Volume = _gMasterInfo.mixerInPortVolume[subAudioIndex];
        AUDIO_SetMixerVolume (&mixerVolumeConfig);
    }

    if (mainAudioIndex < DEV_DEC_NUM)
    {
        mixerMuteConfig.ui32Port = mainAudioIndex;
        mixerMuteConfig.ui32Mute = _gMasterInfo.msmixerInPortMute[mainAudioIndex];
        mixerMuteConfig.ui32Duration = 6;
        mixerMuteConfig.ui32EaseType = LX_AUD_EASE_LINEAR;
        AUDIO_SetMixerMute (&mixerMuteConfig);
    }

    mixerVolumeConfig.mixer = LX_AUD_MASTER_MIXER_0;
    mixerVolumeConfig.ui32Port = mainAudioIndex;
    mixerVolumeConfig.ui32Volume = _gMasterInfo.mixerInPortVolume[mainAudioIndex];
    AUDIO_SetMixerVolume (&mixerVolumeConfig);

    return;
}

/**
 * Set Main Audio Index for SPDIF ES Output.
 * @see
*/
SINT32 AUDIO_SetMainAudioIndex (UINT32 mainAudioIndex)
{
    BOOLEAN bMainAudioIndexChanged = FALSE;
    UINT32 preMainAudioIndex = 0;
    MSMixCmdSetAcmod setMSMixAcmod;

    /* If SPDIF output type is changed, notify G-Streamer for ES only. */
    if (_gMainAudioIndex != mainAudioIndex)
    {
#ifdef USE_DESTROY_DECLIB
        KDRV_AUDIO_DestroyDecLib ();
#endif
        bMainAudioIndexChanged = TRUE;


        if (mainAudioIndex < DEV_DEC_NUM)
        {
            setMSMixAcmod.port = 0;
            if (_gAudADMixPortEnable[mainAudioIndex] == TRUE)
                setMSMixAcmod.acmod = _gAudPcmRenderingInfo[mainAudioIndex].acmod;
            else
                setMSMixAcmod.acmod = 2;
            AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_ACMOD, gModADMixer,
                sizeof (MSMixCmdSetAcmod), &setMSMixAcmod);
            AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_ACMOD, gModSYSMixer,
                sizeof (MSMixCmdSetAcmod), &setMSMixAcmod);
        }
        else
        {
            setMSMixAcmod.port = 0;
            setMSMixAcmod.acmod = 2;
            AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_ACMOD, gModSYSMixer,
                sizeof (MSMixCmdSetAcmod), &setMSMixAcmod);
        }
    }

    preMainAudioIndex = _gMainAudioIndex;
    if (mainAudioIndex < DEV_DEC_NUM && mainAudioIndex != preMainAudioIndex)
    {
        AUDIO_DisableADMixerMainPort (preMainAudioIndex);
        _gMainAudioIndex = mainAudioIndex;
        AUDIO_EnableADMixerMainPort (mainAudioIndex);
    }
    else if ((mainAudioIndex >= DEV_DEC_NUM) && (preMainAudioIndex < DEV_DEC_NUM))
    {
        AUDIO_DisableADMixerMainPort (preMainAudioIndex);
        _gMainAudioIndex = mainAudioIndex;
        AUDIO_EnableADMixerMainPort (mainAudioIndex);
    }
    else
        _gMainAudioIndex = mainAudioIndex;

    if (bMainAudioIndexChanged)
    {
        broadcast_renderer ();
        broadcast_decoder ();
    }

    // if mainAudioIndex is over DEV_DEC_NUM, set default 2ch, stereo, 48Khz.
    if (_gMainAudioIndex >= DEV_DEC_NUM)
    {
        KDRV_AUDIO_UpdatePcmRenderingInfo (_gMainAudioIndex, LX_AUD_SAMPLING_FREQ_48_KHZ, 2, 2,
            FALSE, FALSE);
    }

    KDRV_AUDIO_SetInputClockSrc (_gMainAudioIndex, FALSE);

    AUD_KDRV_DEBUG ("AUDIO_SetMainAudioIndex(%d)\n", mainAudioIndex);
    return RET_OK;
}

/**
 * Get Main Audio Index for SPDIF ES Output.
 * @see KDRV_AUDIO_IoctlDecoder
*/
SINT32 AUDIO_GetMainAudioIndex (UINT32 * pMainAudioIndex)
{
    //Sanity check
    if (pMainAudioIndex == NULL)
        return RET_ERROR;

    //Copy main audio index.
    *pMainAudioIndex = _gMainAudioIndex;

    AUD_KDRV_DEBUG ("AUDIO_GetMainAudioIndex(%d)\n", *pMainAudioIndex);
    return RET_OK;
}

/**
 * Set the number of I2S for multichannel speakers.
 * @see KDRV_AUDIO_IoctlMaster
 */
SINT32 AUDIO_SetI2SNumber (AUD_MASTER_INFO_T * pMasterInfo, UINT32 number)
{
    SeCmdSetOutCh setSeOutCh = { };
    OutctrlCmdSetChannel setOutctrlCh = { };

#if 0                           //Speaker I2S Configuration
    2 ch 4 ch 7.1 ch
        L / R DACLRCH DACLRCH DACLRCH Lh / Rh DACSLRCH DACSLRCH->SUB (Height) Lr / Rr / C /
        Lf DACRLRCH, DACCLFCH->Rear, Center
#endif
#ifndef _AUDIO_FPGA_TEST
        //Check a 4 CH(I2S = 2)
    if (number == 2)
    {
        //Check a chip revision
        if (lx_chip_rev () >= LX_CHIP_REV (O18, A0))
        {
            //O18 Support : I2S => 2 EA, Default Enabled.
            ;
        }
        else
        {
            AUD_KDRV_ERROR ("<<< LX_CHIP_REV => Unknown(0x%X)\n", lx_chip_rev ());
        }
    }

#ifdef CHIP_NAME_e60
    MIXED_IP_AUDIO_SetI2SNumber (number);
#endif

#endif //#ifndef _AUDIO_FPGA_TEST

    // Set Sound Engine
    setSeOutCh.ch = DEFAULT_I2S_CH * number;
    AUDIO_IMC_SendCmdParam (SE_CMD_SET_OUTCH, gModSE, sizeof (SeCmdSetOutCh), &setSeOutCh);
    gAudSeConfig.out_ch = setSeOutCh.ch;

    // Set Output Control for Speaker
    setOutctrlCh.Ch = DEFAULT_I2S_CH * number;
    AUDIO_IMC_SendCmdParam (OUTCTRL_CMD_SET_CHANNEL,
        _gMasterInfo.outCtrlMod[LX_AUD_MASTER_OUTPUT_SPEAKER].module, sizeof (OutctrlCmdSetChannel),
        &setOutctrlCh);

    // Set Output for Speaker
    if (IS_OLD_MODULE (gAdecOutMod[LX_AUD_MASTER_OUTPUT_SPEAKER]))
    {
        PcmoutCmdSetSpkch setPcmoutSpkCh;

        setPcmoutSpkCh.channel = DEFAULT_I2S_CH * number;
        AUDIO_IMC_SendCmdParam (PCMOUT_CMD_SET_SPKCH, gAdecOutMod[LX_AUD_MASTER_OUTPUT_SPEAKER],
            sizeof (PcmoutCmdSetSpkch), &setPcmoutSpkCh);
    }
    else
        AUDIO_IMC_SetParam (gAdecOutMod[LX_AUD_MASTER_OUTPUT_SPEAKER], "output-channels=%d",
            DEFAULT_I2S_CH * number);

    if (gAudSeConfig.out_ch == 4)
        // ARC output for Q-Symphony.
    {
        SINT32 retVal = RET_OK;
        ADEC_MODULE_ID modPcmcvtARC = ADEC_MODULE_PCMCVT_ARC;
        PcmcvtCmdSetAllfmt setPcmcvtAllfmt = { };
        struct aud_dev_info *alloc_dev = pMasterInfo->alloc_dev;

        if (gbUseNewModule && gbUseDsp1NewModule)
        {
            modPcmcvtARC =
                AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP1, "pcmcvt");
            retVal = AUDIO_RM_AddModule (alloc_dev, modPcmcvtARC);
        }
        else
            retVal =
                _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP1,
                modPcmcvtARC);

        if (retVal < RET_OK)
            AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev,
                modPcmcvtARC);
        else
            gModPcmcvtARC = modPcmcvtARC;

        setPcmcvtAllfmt.InFs = LX_AUD_SAMPLING_FREQ_48_KHZ;
        setPcmcvtAllfmt.InCh = 4;
        setPcmcvtAllfmt.InFormat = 32;
        setPcmcvtAllfmt.InEndian = 0;
        setPcmcvtAllfmt.InSigned = 0;
        setPcmcvtAllfmt.OutFs = LX_AUD_SAMPLING_FREQ_48_KHZ;
        setPcmcvtAllfmt.OutCh = 2;
        setPcmcvtAllfmt.OutFormat = 32;

        AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_ALLFMT, modPcmcvtARC, sizeof (PcmcvtCmdSetAllfmt),
            &setPcmcvtAllfmt);
    }

    pMasterInfo->ui32I2SNum = number;

    AUD_KDRV_DEBUG ("(number = %d)\n", number);

    return RET_OK;
}

/**
 * Set the number of I2S for multichannel speakers.
 * @see KDRV_AUDIO_IoctlMaster
 */
SINT32 AUDIO_SetSpeakerFreq (AUD_MASTER_INFO_T * pMasterInfo, LX_AUD_SAMPLING_FREQ_T samplingFreq)
{
    SINT32 retVal = RET_OK;

    SeCmdSetInOutFs setInOutFs;
    PcmoutCmdSetSpkfs setSpkFs;

#ifndef _AUDIO_FPGA_TEST
    retVal = MIXED_IP_AUDIO_SetSpeakerFreq (samplingFreq);
#endif
    if (retVal != RET_OK)
        return retVal;

    setInOutFs.in_fs = LX_AUD_SAMPLING_FREQ_48_KHZ;
    setInOutFs.out_fs = samplingFreq;
    AUDIO_IMC_SendCmdParam (SE_CMD_SET_INOUTFS, gModSE, sizeof (SeCmdSetInOutFs), &setInOutFs);

    setSpkFs.fs = samplingFreq;
    AUDIO_IMC_SendCmdParam (PCMOUT_CMD_SET_SPKFS, gAdecOutMod[LX_AUD_MASTER_OUTPUT_SPEAKER],
        sizeof (PcmoutCmdSetSpkfs), &setSpkFs);

    pMasterInfo->outCtrlMod[LX_AUD_MASTER_OUTPUT_SPEAKER].samplingFreq = samplingFreq;

    AUD_KDRV_INFO ("Speaker Fs : %d\n", samplingFreq);

    return retVal;
}

/**
 * Set Speaker Output for output ports.
 * @see
*/
SINT32 AUDIO_SetSpeakerOutput (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_SPK_OUTPUT_T * pSpkOutputConfig)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID audioModule;

    if (pSpkOutputConfig->spkOutput == LX_AUD_MASTER_SPK_PCM)
    {
        audioModule = gAdecOutMod[LX_AUD_MASTER_OUTPUT_SPEAKER];
        //retVal = AUDIO_IMC_SendCmd (ADEC_CMD_START, audioModule);
    }
    else if (pSpkOutputConfig->spkOutput == LX_AUD_MASTER_SPK_PCM_0)
    {
        audioModule = ADEC_MODULE_OUT_PCM;
        retVal = AUDIO_IMC_SendCmd (ADEC_CMD_STOP, audioModule);
    }
    else
    {
        audioModule = ADEC_MODULE_OUT_PCM;
        retVal = AUDIO_IMC_SendCmd (ADEC_CMD_STOP, audioModule);
    }

    /* Set a I2S number and Speaker Output Frequency. */
    (void) AUDIO_SetI2SNumber (pMasterInfo, pSpkOutputConfig->ui32I2SNum);
    (void) AUDIO_SetSpeakerFreq (pMasterInfo, pSpkOutputConfig->samplingFreq);

    AUD_KDRV_PRINT ("AUDIO_SetSpeakerOutput(%d)\n", pSpkOutputConfig->spkOutput);
    return retVal;
}

/**
 * Set the Frequency of the SPDIF output.
 * @see KDRV_AUDIO_IoctlMaster
 */
SINT32 AUDIO_SetSpdifFreq (AUD_MASTER_INFO_T * pMasterInfo, LX_AUD_SAMPLING_FREQ_T samplingFreq)
{
    SINT32 retVal = RET_OK;

    SpdifCmdSetOutmode setSpdifOutmode;

#ifndef _AUDIO_FPGA_TEST
    retVal = MIXED_IP_AUDIO_SetSpdifFreq (samplingFreq);
#endif
    if (retVal != RET_OK)
        return retVal;

    setSpdifOutmode.out_format = LX_AUD_MASTER_SPDIF_PCM;
    setSpdifOutmode.Fs = samplingFreq;
    AUDIO_IMC_SendCmdParam (SPDIF_CMD_SET_OUTFORMAT, gAdecOutMod[LX_AUD_MASTER_OUTPUT_SPDIF],
        sizeof (SpdifCmdSetOutmode), &setSpdifOutmode);

    pMasterInfo->outCtrlMod[LX_AUD_MASTER_OUTPUT_SPDIF].samplingFreq = samplingFreq;

    AUD_KDRV_INFO ("Spdif Fs : %d\n", samplingFreq);

    return retVal;
}

/**
 * Set IEC output encoded type.
 * @see
*/
SINT32 AUDIO_SetIecOutEncodedType (LX_AUD_MASTER_OUTPUT_T output,
    LX_AUD_MASTER_IEC_OUT_ENCODED_T iecOutEncodedType)
{
    if (iecOutEncodedType >= LX_AUD_MASTER_IEC_OUT_ENCODED_MAX)
    {
        AUD_KDRV_ERROR ("iecOutEncodedType(%d) is invalid.\n", iecOutEncodedType);
        return RET_ERROR;
    }

    AUD_MAS_LOCK ();

    if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
        g_AudSpdifIecOutEncodedType = iecOutEncodedType;
    else if (output == LX_AUD_MASTER_OUTPUT_ARC)
        g_AudArcIecOutEncodedType = iecOutEncodedType;
    else
    {
        AUD_MAS_UNLOCK ();
        AUD_KDRV_ERROR ("output(%d) is invalid.\n", output);
        return RET_ERROR;
    }

    AUD_MAS_UNLOCK ();

    par_noti ("output(%d) EncodedType(%d) .\n", output, iecOutEncodedType);
    return RET_OK;
}

/**
 * convert LX_AUD_DECODER_DOWNMIX_T to PcmRenCmdSetModeDrcDmx
 * @see AUDIO_SetDrcDownmixMode
 */
static UINT32 AUDIO_ConvertDownMixMode (LX_AUD_DECODER_DOWNMIX_T downmixMode)
{
    if (downmixMode == LX_AUD_DECODER_DOWNMIX_LORO)
        return 1;               // 1: Lo/Ro
    else if (downmixMode == LX_AUD_DECODER_DOWNMIX_LTRT)
        return 0;               // 0: Lt/Rt
    else if (downmixMode == LX_AUD_DECODER_DOWNMIX_ARIB)
        return 2;               // 2: ARIB
    else
        return 0;               // 0: default
}

/**
 * Set DRC Mode and Downmix Mode.
 * Set Audio Decoder Mode
 * if MS12Codec, Set Saved DRC, DOWNMIX,
 * else if NonMS12Codec, Set Default Value DRC_LINE, DOWNMIX_LORO
 * @see
 */
SINT32 AUDIO_SetDrcDownmixMode (void)
{
    SINT32 retVal = RET_OK;

    PcmRenCmdSetModeDrcDmx setPcmRenModeDrcDmx;
    LX_AUD_CODEC_T codecType = LX_AUD_CODEC_UNKNOWN;
    AUD_DEV_INFO_T *dev_info;

    setPcmRenModeDrcDmx.drc_mode = LX_AUD_DRC_LINE;
    setPcmRenModeDrcDmx.dmx_mode = AUDIO_ConvertDownMixMode (LX_AUD_DOWNMIX_LORO);

    dev_info = AUDIO_RM_GetDeviceIndex (_gMainAudioIndex, LX_AUD_DEV_TYPE_DEC, LX_AUD_DEV_OUT_PCM);
    if (dev_info)
    {
        struct aud_decoder_info *pDecInfo = NULL;

        pDecInfo = KDRV_AUDIO_GetDecoderInfo (dev_info);
        if (pDecInfo == NULL)
        {
            AUD_KDRV_ERROR ("KDRV_AUDIO_GetDecoderInfo() returned NULL!!!\n");
            return RET_ERROR;
        }

        codecType = pDecInfo->decParam.codecType;
        if (((codecType == LX_AUD_CODEC_AC3) || (codecType == LX_AUD_CODEC_AAC)
                || (codecType == LX_AUD_CODEC_AC4)
                || (codecType == LX_AUD_CODEC_EAC3_ATMOS) || (codecType == LX_AUD_CODEC_AC4_ATMOS)))
        {
            setPcmRenModeDrcDmx.drc_mode = pDecInfo->decMode.drc;
            setPcmRenModeDrcDmx.dmx_mode = AUDIO_ConvertDownMixMode (pDecInfo->decMode.downmix);
        }
    }

    AUDIO_IMC_SendCmdParam (PCMREN_CMD_SET_MODE_DRC_DMX,
        gModPcmRen, sizeof (PcmRenCmdSetModeDrcDmx), &setPcmRenModeDrcDmx);

    AUD_KDRV_DEBUG ("MS12_PCMREN: drc_mode(%d), downmix_mode(%d)\n", setPcmRenModeDrcDmx.drc_mode,
        setPcmRenModeDrcDmx.dmx_mode);

    return retVal;
}

/**
 * Get System Delay Callback function.
 * @param 	_param			[out] parameters.
 * @param 	_paramLen		[out] length of parameters.
 * @param 	_cbParam		[in] callback parameters.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		AUDIO_SetRendererParam
 */
static SINT32 _AUDIO_SystemDelayCb (void *_param, SINT32 _paramLen, void *_cbParam)
{
    LX_AUD_DEV_T allocDev = LX_AUD_DEV_MAS0;

    OutctrlEvtMasterSystemDelay *pSystemDelay = (OutctrlEvtMasterSystemDelay *) _param;

    AUD_MASTER_INFO_T *pMasterInfo = (AUD_MASTER_INFO_T *) _cbParam;

    if (_param != NULL)
    {
        allocDev = pMasterInfo->ui32AllocDev;

        pMasterInfo->ui32Delay = pSystemDelay->master_system_delay;
    }

    AUD_KDRV_IMC_NOTI ("Master System Delay : %d.\n", pSystemDelay->master_system_delay);
    return RET_OK;
}

/**
 * Get renderer delay.
 *
 * @param 	allocDev		[in] a allocated renderer device.
 * @param 	pDelay			[out] total delay ms.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlDecoder().
 */
SINT32 AUDIO_GetMasterDelay (AUD_MASTER_INFO_T * pMasterInfo, UINT32 allocDev, UINT32 * pDelay)
{
    if (pDelay == NULL)
    {
        AUD_KDRV_ERROR ("pDecodedStatus is NULL !!!\n");
        return RET_ERROR;
    }

    pMasterInfo->ui32Delay = DEFAULT_MASTER_DELAY;      // default delay 10ms

    AUDIO_IMC_RegisterEvent (pMasterInfo->alloc_dev, pMasterInfo, _AUDIO_SystemDelayCb,
        _gMasterInfo.outCtrlMod[LX_AUD_MASTER_OUTPUT_SPEAKER].module, OUTCTRL_EVT_SYSTEM_DELAY,
        IMC_ACTION_ONCE, 1);

    AUDIO_IMC_SendCmd (OUTCTRL_CMD_GET_MASTERSYSTEMDELAY,
        _gMasterInfo.outCtrlMod[LX_AUD_MASTER_OUTPUT_SPEAKER].module);

    OS_MsecSleep (30);

    *pDelay = pMasterInfo->ui32Delay;

    AUD_KDRV_PRINT ("Delay(%d)\n", *pDelay);

    return RET_OK;
}

/**
 * Set a audio event type.
 * @see KDRV_AUDIO_PollMaster
 */
SINT32 AUDIO_SetEvent (LX_AUD_EVENT_TYPE_T * pEvent)
{
    struct aud_dev_info *alloc_dev;

    /* Set a audio device. */
    alloc_dev = AUDIO_RM_GetDevInfo (pEvent->allocDev);

    /* Check a audio device for callback function. */
    if (!alloc_dev)
    {
        par_error ("unknown device. %x\n", pEvent->allocDev);
        return RET_ERROR;
    }

    mutex_lock (&alloc_dev->event_lock);
    //Set a audio SET event type for next event.
    alloc_dev->event_mask = pEvent->eventMsg;

    //Reset a audio GET event type for next event.
    alloc_dev->event_msg = LX_AUD_EVENT_MASK_NONE;
    mutex_unlock (&alloc_dev->event_lock);

    AUD_KDRV_DEBUG ("(allocDev = %d, event = 0x%X)\n", pEvent->allocDev, pEvent->eventMsg);
    return RET_OK;
}

/**
 * Get a audio event type.
 * @see KDRV_AUDIO_PollMaster
 */
SINT32 AUDIO_GetEvent (LX_AUD_EVENT_TYPE_T * pEvent)
{
    LX_AUD_EVENT_MSG_T eventMsg;
    struct aud_dev_info *dev;

    /* Set a audio device. */
    eventMsg = pEvent->eventMsg;
    dev = AUDIO_RM_GetDevInfo (pEvent->allocDev);

    /* Check a audio device for callback function. */
    if (!dev)
    {
        par_error ("unknown dev. %x\n", pEvent->allocDev);
        return RET_ERROR;
    }

    mutex_lock (&dev->event_lock);

    //Check if a allocated device and event message is set.
    if (dev->event_msg)
    {
        //Set a event for notificaton.
        pEvent->allocDev = dev->dev;
        pEvent->eventMsg = dev->event_msg;

        //Reset a audio GET event type for next event.
        dev->event_msg = 0;
    }
    else
    {
        //Set a event for notificaton.
        pEvent->allocDev = LX_AUD_DEV_NONE;
        pEvent->eventMsg = LX_AUD_EVENT_MASK_NONE;
    }

    mutex_unlock (&dev->event_lock);

    if (pEvent->eventMsg)
        AUD_KDRV_DEBUG ("AUDIO_GetEvent(allocDev = %d, event(%d) = 0x%X)\n", dev->dev,
            pEvent->allocDev, pEvent->eventMsg);
    else
        AUD_KDRV_ISR_DEBUG ("AUDIO_GetEvent(allocDev = %d, event(%d) = 0x%X)\n", dev->dev,
            pEvent->allocDev, pEvent->eventMsg);
    return RET_OK;
}

/**
 * Get a decoded Information for debug.
 *
 * @see	AUDIO_GetDecodedInfo().
 */
void AUDIO_GetAudioInfo (LX_AUD_GET_DECODED_INFO_T * pDecInfo)
{
    SINT32 retVal = RET_OK;

    retVal = KDRV_AUDIO_GetDecodedInfo (pDecInfo);
    if (retVal == RET_OK)
        return;

    /* Get a allocated device number from index. */
    KDRV_AUDIO_GetRenderDecodedInfo (pDecInfo);

    return;
}

/**
 * Get input interrupt count.
 * main audio DTV, gstcc.
 * main audio HDMI, hdmi_in_count.
 * @see
*/
void AUDIO_GetInputIntCount (LX_AUD_INPUT_INT_COUNT_T * pInputIntCount)
{
    struct aud_decoder_info *pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (_gMainAudioIndex);

    if (pInputIntCount == NULL)
        return;

    if (pDecInfo == NULL)
        return;

    pInputIntCount->ui32InputIntCount = 0;
    pInputIntCount->ui32UnitClockCount = 0;

    if (pDecInfo->decParam.input == LX_AUD_INPUT_TP0)
    {
        pInputIntCount->ui32InputIntCount = g_pRealRegAud->tpmstc24a;
        pInputIntCount->ui32UnitClockCount = 90000;
    }
    else if (pDecInfo->decParam.input == LX_AUD_INPUT_TP1)
    {
        pInputIntCount->ui32InputIntCount = g_pRealRegAud->tpastc24a;
        pInputIntCount->ui32UnitClockCount = 90000;
    }
    else if (pDecInfo->decParam.input >= LX_AUD_INPUT_HDMI0
        && pDecInfo->decParam.input <= LX_AUD_INPUT_HDMI3)
    {
        if (pDecInfo->inputInt == AUD_INT_HDMIIN1)
            pInputIntCount->ui32InputIntCount = (AUD_IPCREG (HDMI1_IN_CNT) * 32);       // 32 frames per 1 interrupt.
        else                    // if (pDecInfo->inputInt == AUD_INT_HDMIIN0)
            pInputIntCount->ui32InputIntCount = (AUD_IPCREG (HDMI0_IN_CNT) * 32);
        pInputIntCount->ui32UnitClockCount = pDecInfo->hdmiInputClock;
    }

    AUD_KDRV_PRINT ("input int count:%d, unit clock count:%x\n", pInputIntCount->ui32InputIntCount,
        pInputIntCount->ui32UnitClockCount);

    return;
}

void AUDIO_GetOutputUnderflowCount (LX_AUD_MASTER_OUTPUT_T output, unsigned int *pUnderflowCount)
{
    SINT32 ret = RET_OK;
    ADEC_MODULE_ID audioModule = ADEC_MODULE_NOT_DEF;

    if (output >= LX_AUD_MASTER_OUTPUT_MAX)
    {
        par_error ("output is out of range!!!\n");
        return;
    }

    if (pUnderflowCount == NULL)
    {
        par_error ("pUnderflowCount is NULL !!!\n");
        return;
    }

    audioModule = gAdecOutMod[output];
    ret = AUDIO_IMC_GetProperty (audioModule, "underflow-count", pUnderflowCount);
    if (ret < 0)
        par_error ("error in getParam from output module(%d)\n", audioModule);

    AUD_KDRV_PRINT ("AUDIO_GetOutputUnderflowCount(Output:%d, Underflow:%d)\n", output,
        *pUnderflowCount);
    return;
}

void AUDIO_GetPcmrenUnderflowCount (unsigned int *pUnderflowCount)
{
    SINT32 ret = RET_OK;
    ADEC_MODULE_ID audioModule = ADEC_MODULE_PCMREN_P0;

    if (pUnderflowCount == NULL)
    {
        par_error ("pUnderflowCount is NULL !!!\n");
        return;
    }

    ret = AUDIO_IMC_GetProperty (audioModule, "mute-count", pUnderflowCount);
    if (ret < 0)
        par_error ("error in getParam from pcmren module(%d)\n", audioModule);

    AUD_KDRV_PRINT ("AUDIO_GetPcmrenUnderflowCount(Underflow:%d)\n", *pUnderflowCount);
    return;
}

SINT32 AUDIO_SetBypassFader (UINT32 bOnOff)
{
    AUD_KDRV_PRINT ("bypass fader : %d\n", bOnOff);

    KDRV_AUDIO_SetRenBypassFader (bOnOff);

    return RET_OK;
}
