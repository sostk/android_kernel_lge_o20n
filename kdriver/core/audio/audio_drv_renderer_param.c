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

/** @file	audio_kdrv_renderer_param.c
 *
 *  main driver implementation for  audio render device.
 *  audio render device will teach you how to make device driver with new platform.
 *
 *  author	wonchang.shin (wonchang.shin@lge.com)
 *  version	0.1
 *  date		2015.03.13
 *  note		Additional information.
 *
 *  @addtogroup lg1150_audio
 *  @{
 */

#include "base_drv.h"
#include "audio_imc_func.h"
#include "audio_drv_manager.h"
#include "ipc_regs.h"

#include "buffer/adec_buf.h"
#include "audio_drv_renderer.h"
#include "audio_drv_decoder.h"
#include "audio_drv_master.h"
#include "audio_drv_capturer.h"
#include "audio_drv_hal.h"
#include "renderer_param.h"

#include "log.h"

#define par_trace(fmt,args...)	logm_trace(aud_render,fmt,##args)
#define par_debug(fmt,args...)	logm_debug(aud_render,fmt,##args)
#define par_info(fmt,args...)	logm_info(aud_render,fmt,##args)
#define par_noti(fmt,args...)	logm_noti(aud_render,fmt,##args)
#define par_error(fmt,args...)	logm_error(aud_render,fmt,##args)

extern struct mutex _renderer_lock;     // Master semaphore
#define AUD_REN_LOCK()			mutex_lock(&_renderer_lock)
#define AUD_REN_UNLOCK()		mutex_unlock(&_renderer_lock)

// Mixer
#define AUD_REN_PORT_ENABLE			0x1
#define AUD_REN_PORT_DISABLE			0x0

#define AUD_REN_NUM_OF_CHANNEL_OF_SRC_MIX	2       // channel of SRC output & MIX input
#define AUD_REN_BITS_PER_SAMPLE_OF_SRC_MIX	32      // bits per sample of SRC output & MIX input
#define AUD_REN_INIT_MUTE_LENGTH_MIX		5120    // initial mute delay 112ms(1024, 23ms) & MIX input

#define AUD_REN_DEFAULT_VOLUME			1024
#define AUD_REN_DEFULT_PORT			0xFF

// RTS operation mode
#define RTS_OP_MODE_CONTINUE			0       // Continuous mode (Control SRC). Default.
#define RTS_OP_MODE_SKIPPING			1       // Skipping mode (Flush Buffers).
#define RTS_OP_MODE_HYBRID			2       // Hybrid mode

#define RTS_THRESHOLD_SKIPPING			(384*60)        // 60ms: buffering level of RTS skipping mode
#define RTS_RECOVER_SKIPPING			(384*20)        // 20ms

#define RTS_THRESHOLD_UPPER			(384*40)        // (384*30)     // 30ms: 48KHz Stereo 32Bits base
#define RTS_RECOVER_UPPER			(384*20)        // (384*10)     // 10ms
#define RTS_THRESHOLD_LOWER			(384*0) // (384*1)      //  1ms
#define RTS_RECOVER_LOWER			(384*30)        // (384*20)     // 20ms

// RTS output frequency
#define RTS_FAST_FREQ				47875   // 47750
#define RTS_NORMAL_FREQ				48000
#define RTS_SLOW_FREQ				48000   // 48125                // 48250

// RTS thread priority
#define RTS_THREAD_PRIORITY			9

#define ALSA_MIXER_PORT_6     (DEV_DEC_NUM + 6)
#define ALSA_MIXER_PORT_7     (DEV_DEC_NUM + 7)

#define MPB_REN_NUM				    8
#define INPUTCTRL_VOLUME_MIN        3   // when main dB Volume is 0x0 and fine dB Volume is 0x0
#define SET_DEFAULT_ACMOD

#define GAIN_PLUS_8DB 0x141857E
#define GAIN_MINUS_8DB 0x032F52C

static int inputctrl_default_discard_count = 10;        // discard count 10 about 50ms
module_param (inputctrl_default_discard_count, int, 0644);

extern LX_AUD_MS12_VERSION_T gKdrvAudMS12Ver;
extern BOOLEAN gKdrvMS12Certi;

static BOOLEAN _gAudMix1PortEnable[MAX_IN_PORT] =
    { FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE };

BOOLEAN _gAudADMixPortEnable[DEV_REN_NUM_DEC_IN] = { FALSE, FALSE };

extern AUD_MASTER_PCM_RENDERING_INFO_T _gAudPcmRenderingInfo[DEV_DEC_NUM];
extern AUD_MIXER_CONNECT_INFO_T _gAudMixer1ConnectInfo[MAX_IN_PORT];;

extern AUD_DECODER_ID_T _gMainAudioIndex;
extern BOOLEAN gbIsOTTEnabled;

// Set Mixing Type to fix audio mute on playing non-MS12 codecs after playing MS12 codec with mono.
extern UINT32 _gSetSysMixMixingType;

extern UINT32 gSysMixEnableSysPort;     // TRUE when system input is enabled
extern ADEC_MODULE_ID gModADMixer;
extern ADEC_MODULE_ID gModSYSMixer;
extern ADEC_MODULE_ID gModPcmRen;
extern ADEC_MODULE_ID gModMixer1;
extern ADEC_MODULE_ID gModDap;
extern ADEC_MODULE_ID gModSE;
extern ADEC_MODULE_ID gModAISE;

extern bool gbUseNewModule;
extern bool gbUseDsp0NewModule;
extern bool gbUseDsp1NewModule;

extern struct aud_renderer_info *_AUDIO_GetRendererInfoIndex (int index);
extern struct aud_renderer_info *_AUDIO_GetRendererInfo (AUD_DEV_INFO_T * alloc_dev);
extern SINT32 AUDIO_RenBasetimeCb_SetLipsyncRegister (AUD_RENDER_INFO_T *
    pRenInfo, AUD_DEV_INFO_T * pDevInfo, LX_AUD_RENDER_PARAM_BASETIME_T * pParamBasetime);
extern SINT32 AUDIO_RenBasetimeCb (void *_param, SINT32 _paramLen, void *_cbParam);
extern void AUDIO_RegisterRenderEvent (struct aud_renderer_info *info);

extern AUD_SE_CONFIG gAudSeConfig;
extern LX_AUD_MASTER_DAP_VIRTUALIZER_MODE_T gDapVirtualizerMode;
extern UINT32 _gRenderCheckStartCount[DEV_REN_NUM];

extern BOOLEAN gbDisabledATMOSNoti;

int gAutoDisconDetectMode = 0;  // 0:PCM, 1:DC Value
module_param (gAutoDisconDetectMode, int, 0644);

AUD_RENDER_INPUT_CTRL_T _gInputCtrlInfo[NUM_OF_INPUTCTRL] = {
    /* *INDENT-OFF* */
    {
        .ui32InputCtrlVolume = AUD_INPUTCTRL_DEFAULT_VOLUME,
        .ui32InputCtrlMute = FALSE,
        .ui32InputCtrlDelay = AUD_INPUTCTRL_DEFAULT_DELAY,
        .ui32OutputMute = FALSE,
    },
    {
        .ui32InputCtrlVolume = AUD_INPUTCTRL_DEFAULT_VOLUME,
        .ui32InputCtrlMute = FALSE,
        .ui32InputCtrlDelay = AUD_INPUTCTRL_DEFAULT_DELAY,
        .ui32OutputMute = FALSE,
    },
    {
        .ui32InputCtrlVolume = AUD_INPUTCTRL_DEFAULT_VOLUME,
        .ui32InputCtrlMute = FALSE,
        .ui32InputCtrlDelay = AUD_INPUTCTRL_DEFAULT_DELAY,
        .ui32OutputMute = FALSE,
    },
    {
        .ui32InputCtrlVolume = AUD_INPUTCTRL_DEFAULT_VOLUME,
        .ui32InputCtrlMute = FALSE,
        .ui32InputCtrlDelay = AUD_INPUTCTRL_DEFAULT_DELAY,
        .ui32OutputMute = FALSE,
    },
    {
        .ui32InputCtrlVolume = AUD_INPUTCTRL_DEFAULT_VOLUME,
        .ui32InputCtrlMute = FALSE,
        .ui32InputCtrlDelay = AUD_INPUTCTRL_DEFAULT_DELAY,
        .ui32OutputMute = FALSE,
    },
    {
        .ui32InputCtrlVolume = AUD_INPUTCTRL_DEFAULT_VOLUME,
        .ui32InputCtrlMute = FALSE,
        .ui32InputCtrlDelay = AUD_INPUTCTRL_DEFAULT_DELAY,
        .ui32OutputMute = FALSE,
    },
    {
        .ui32InputCtrlVolume = AUD_INPUTCTRL_DEFAULT_VOLUME,
        .ui32InputCtrlMute = FALSE,
        .ui32InputCtrlDelay = AUD_INPUTCTRL_DEFAULT_DELAY,
        .ui32OutputMute = FALSE,
    },
    {
        .ui32InputCtrlVolume = AUD_INPUTCTRL_DEFAULT_VOLUME,
        .ui32InputCtrlMute = FALSE,
        .ui32InputCtrlDelay = AUD_INPUTCTRL_DEFAULT_DELAY,
        .ui32OutputMute = FALSE,
    },
    {
        .ui32InputCtrlVolume = AUD_INPUTCTRL_DEFAULT_VOLUME,
        .ui32InputCtrlMute = FALSE,
        .ui32InputCtrlDelay = AUD_INPUTCTRL_DEFAULT_DELAY,
        .ui32OutputMute = FALSE,
    },
    {
        .ui32InputCtrlVolume = AUD_INPUTCTRL_DEFAULT_VOLUME,
        .ui32InputCtrlMute = FALSE,
        .ui32InputCtrlDelay = AUD_INPUTCTRL_DEFAULT_DELAY,
        .ui32OutputMute = FALSE,
    },
    {
        .ui32InputCtrlVolume = AUD_INPUTCTRL_DEFAULT_VOLUME,
        .ui32InputCtrlMute = FALSE,
        .ui32InputCtrlDelay = AUD_INPUTCTRL_DEFAULT_DELAY,
        .ui32OutputMute = FALSE,
    },
    {
        .ui32InputCtrlVolume = AUD_INPUTCTRL_DEFAULT_VOLUME,
        .ui32InputCtrlMute = FALSE,
        .ui32InputCtrlDelay = AUD_INPUTCTRL_DEFAULT_DELAY,
        .ui32OutputMute = FALSE,
    },
    /* *INDENT-ON* */
};

BOOLEAN _AUDIO_GetDAPOnOff (void)
{
    return KDRV_AUDIO_GetDAPOnOff ();
}

BOOLEAN _AUDIO_IsMS12Codec (LX_AUD_CODEC_T codecType)
{
    if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V13)
    {
        if ((codecType == LX_AUD_CODEC_AC3) || (codecType == LX_AUD_CODEC_AAC) ||
            (codecType == LX_AUD_CODEC_AC4) || (codecType == LX_AUD_CODEC_EAC3_ATMOS) ||
            (codecType == LX_AUD_CODEC_AC4_ATMOS) || (codecType == LX_AUD_CODEC_MAT) ||
            (codecType == LX_AUD_CODEC_MPEG_H) || (codecType == LX_AUD_CODEC_OPUS))
            return TRUE;
        else
            return FALSE;
    }
    else
    {
        if ((codecType == LX_AUD_CODEC_AC3) || (codecType == LX_AUD_CODEC_AAC) ||
            (codecType == LX_AUD_CODEC_AC4) || (codecType == LX_AUD_CODEC_EAC3_ATMOS) ||
            (codecType == LX_AUD_CODEC_AC4_ATMOS) || (codecType == LX_AUD_CODEC_MAT) ||
            (codecType == LX_AUD_CODEC_MPEG_H) || (codecType == LX_AUD_CODEC_OPUS))
            return TRUE;
        else
            return FALSE;
    }
}

BOOLEAN _AUDIO_IsBlueToothOnOff (AUD_RENDER_INFO_T * pRenInfo)
{
    AUD_MASTER_INFO_T *pMasterInfo = KDRV_AUDIO_GetMasterInfo ();

    if ((pMasterInfo->soundBarStatus.ui32BlueToothOnOff == TRUE)
        && ((((pRenInfo->decCodecType == LX_AUD_CODEC_AAC)
                    || (pRenInfo->decCodecType == LX_AUD_CODEC_AC3)
                    || (pRenInfo->decCodecType == LX_AUD_CODEC_MP3))
                && ((pRenInfo->renderParam.input == LX_AUD_INPUT_TP0
                        || pRenInfo->renderParam.input == LX_AUD_INPUT_TP1)))
            || ((pRenInfo->decCodecType == LX_AUD_CODEC_PCM)
                && ((pRenInfo->renderParam.input >= LX_AUD_INPUT_HDMI0
                        && pRenInfo->renderParam.input <= LX_AUD_INPUT_HDMI3)))
            || (pRenInfo->renderParam.input == LX_AUD_INPUT_SIF)
            || (pRenInfo->renderParam.input == LX_AUD_INPUT_ADC)))
        return TRUE;
    else
        return FALSE;
}

BOOLEAN _AUDIO_IsDecDownmixOnOff (AUD_RENDER_INFO_T * pRenInfo)
{
    if ((KDRV_AUDIO_IsSetSEDownmix () == FALSE)
        && (((pRenInfo->decCodecType == LX_AUD_CODEC_PCM)
                && ((pRenInfo->renderParam.input >= LX_AUD_INPUT_HDMI0
                        && pRenInfo->renderParam.input <= LX_AUD_INPUT_HDMI3)))
            || (pRenInfo->renderParam.input == LX_AUD_INPUT_SIF)
            || (pRenInfo->renderParam.input == LX_AUD_INPUT_ADC)))
        return TRUE;
    else
        return FALSE;
}

SINT32 _AUDIO_RenGetDecoderIndex (struct aud_renderer_info * pRenInfo, AUD_DEV_INFO_T * pDevInfo)
{
    UINT32 i = 0;
    SINT32 decIndex = 0;

    AUD_DEV_INFO_T *connected_dev = NULL;

    for (i = 0; i < AUD_RENDER_CONNECT_NUM; i++)
    {
        if (pRenInfo->renderConnect[i].devType == LX_AUD_DEV_TYPE_DEC)
            connected_dev = pRenInfo->renderConnect[i].connect_dev;
    }

    if (pDevInfo->index == DEFAULT_DEV_INDEX)
    {
        if (!connected_dev)
        {
            AUD_KDRV_ERROR ("no connected dev\n");
            return DEFAULT_DEV_INDEX;
        }

        decIndex = connected_dev->index;
        if ((decIndex < 0) || (decIndex >= DEV_DEC_NUM))
        {
            AUD_KDRV_ERROR ("decIndex[%d] is not available. \n", decIndex);
            return DEFAULT_DEV_INDEX;
        }
    }
    else
        decIndex = pDevInfo->index;

    return decIndex;
}

ADEC_BUF_T *_AUDIO_GetRendererMonitorStructure (struct aud_renderer_info * pRenInfo,
    AUD_DEV_INFO_T * alloc_dev)
{
    return AUDIO_SearchBufferMonitor (alloc_dev, TRUE);
}

static void _AUDIO_EnableMixerPort (UINT32 port, BOOLEAN onOff, ADEC_MODULE_ID mixModule)
{
    MixCmdEnablePort mixEnable;

    mixEnable.port = port;

    if (onOff == ON)
        mixEnable.enable = AUD_REN_PORT_ENABLE;
    else
        mixEnable.enable = AUD_REN_PORT_DISABLE;

    AUDIO_IMC_SendCmdParam (MIX_CMD_ENABLE_PORT, mixModule, sizeof (MixCmdEnablePort), &mixEnable);
}

void _AUDIO_SetSRCFormat (struct aud_renderer_info *pRenInfo, UINT32 allocMod, UINT32 sampleFreq,
    UINT32 numOfChannel, UINT32 bitPerSample, UINT32 endianType, UINT32 signedType)
{
    PcmcvtCmdSetAllfmt srcSetFmt;
    PcmcvtCmdSetOverProtect srcSetOverProtect;

    if (sampleFreq == LX_AUD_SAMPLING_FREQ_NONE)
        srcSetFmt.InFs = LX_AUD_SAMPLING_FREQ_48_KHZ;
    else
        srcSetFmt.InFs = sampleFreq;
    srcSetFmt.InCh = numOfChannel;
    srcSetFmt.InFormat = bitPerSample;
    srcSetFmt.InEndian = endianType;    // 0 is little , 1 is big
    srcSetFmt.InSigned = signedType;    // 0 is signed , 1 is unsigned
    srcSetFmt.OutFs = LX_AUD_SAMPLING_FREQ_48_KHZ;
    srcSetFmt.OutCh = AUD_REN_NUM_OF_CHANNEL_OF_SRC_MIX;
    srcSetFmt.OutFormat = AUD_REN_BITS_PER_SAMPLE_OF_SRC_MIX;

    if (numOfChannel > 2)
    {
        PcmcvtCmdEnableBypass enablePcmcvtBypass;

        enablePcmcvtBypass.enable_bypass = FALSE;
        if ((pRenInfo->renderParam.input >= LX_AUD_INPUT_HDMI0
                && pRenInfo->renderParam.input <= LX_AUD_INPUT_HDMI3)
            && pRenInfo->decCodecType == LX_AUD_CODEC_PCM)
            enablePcmcvtBypass.acmod = 2;
        else
            enablePcmcvtBypass.acmod = pRenInfo->decChannelMode;
        AUDIO_IMC_SendCmdParam (PCMCVT_CMD_ENABLE_BYPASS, allocMod,
            sizeof (PcmcvtCmdEnableBypass), &enablePcmcvtBypass);
    }

    if (pRenInfo->decCodecType == LX_AUD_CODEC_OPUS)
        srcSetFmt.OutCh = 8;
    else if (pRenInfo->bPcmMultiChannel)
        srcSetFmt.OutCh = 8;

    AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_ALLFMT, allocMod, sizeof (PcmcvtCmdSetAllfmt),
        &srcSetFmt);

    srcSetOverProtect.over_protect = NOT_USE_OVERFLOW_PROTECTION;
    AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_OVERPROTECT, allocMod, sizeof (PcmcvtCmdSetOverProtect),
        &srcSetOverProtect);

    return;
}

void _AUDIO_SetMixerConfig (UINT32 port, UINT32 fade_length, UINT32 wait_length,
    ADEC_MODULE_ID mixModule)
{
    ImcCmdFlushParam flushParam;
    MixCmdSetExt mixSetExt;

    if (gKdrvMS12Certi == TRUE)
    {
        if ((mixModule == gModADMixer) || (mixModule == gModSYSMixer))
            return;
    }

    if (port < DEV_DEC_NUM)
    {
        if (port == _gMainAudioIndex)
            port = 0;
        else
        {
            if (_gMainAudioIndex < DEV_DEC_NUM)
                port = 1;
        }
    }

    _AUDIO_EnableMixerPort (port, AUD_REN_PORT_DISABLE, mixModule);

    flushParam.num_of_port = 1;
    flushParam.port_list[0] = port;

    AUDIO_IMC_SendCmdParam (ADEC_CMD_FLUSH, mixModule, sizeof (ImcCmdFlushParam), &flushParam);

    mixSetExt.port = port;
    if ((port == ALSA_MIXER_PORT_6) || (port == ALSA_MIXER_PORT_7))
        mixSetExt.wait_length = MIX_WAIT_LENGTH_DEFAULT;
    else
        mixSetExt.wait_length = wait_length;

    if ((port == 0) || (port == 1) || (port == ALSA_MIXER_PORT_6) || (port == ALSA_MIXER_PORT_7))
        mixSetExt.initial_mute_length = 0;
    else
        mixSetExt.initial_mute_length = 1024;

    if (fade_length == FADE_LENGTH_0)
    {
        mixSetExt.enable_auto_fade_in = FADE_IN_OUT_DISABLE;
        mixSetExt.enable_auto_fade_out = FADE_IN_OUT_DISABLE;
        fade_length = FADE_LENGTH_DEFAULT;
    }
    else
    {
        mixSetExt.enable_auto_fade_in = FADE_IN_OUT_ENABLE_DEFAULT;
        mixSetExt.enable_auto_fade_out = FADE_IN_OUT_ENABLE_DEFAULT;
    }

    mixSetExt.fade_length_in_bit = fade_length;
    mixSetExt.init_delay_length = 0;

    AUDIO_IMC_SendCmdParam (MIX_CMD_SET_EXT, mixModule, sizeof (MixCmdSetExt), &mixSetExt);

    _AUDIO_EnableMixerPort (port, AUD_REN_PORT_ENABLE, mixModule);

    return;
}

void _AUDIO_SetPcmcvtRunningMode (ADEC_MODULE_ID module, UINT32 mode)
{
    PcmcvtCmdSetSrcRunningMode setRuningMode;

    setRuningMode.mode = mode;

    AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_SRC_RUNNING_MODE, module,
        sizeof (PcmcvtCmdSetSrcRunningMode), &setRuningMode);

    return;
}

void _AUDIO_SetCtrlSrcRunningMode (ADEC_MODULE_ID module, UINT32 mode)
{
    CtrlsrcCmdSetSrcrunningmode setRuningMode;

    setRuningMode.src_running_mode = mode;

    AUDIO_IMC_SendCmdParam (CTRLSRC_CMD_SET_SRCRUNNINGMODE, module,
        sizeof (CtrlsrcCmdSetSrcrunningmode), &setRuningMode);

    return;
}

SINT32 AUDIO_InitRendererParam (struct aud_renderer_info * info)
{
    SINT32 renIndex = 0;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    info->ui32AllocDev = alloc_dev->dev;
    info->status = AUD_STATUS_NONE;
    info->ui32Volume = AUD_REN_DEFAULT_VOLUME;
    info->ui32MixerPort = AUD_REN_DEFULT_PORT;
    info->bResetting = FALSE;
    info->bClosed = FALSE;
    info->renderParam.samplingFreq = LX_AUD_SAMPLING_FREQ_NONE;
    info->renderNodelay.ui32OnOff = FALSE;
    info->renderNodelay.ui32UThreshold = 0xFFFFFFFF;
    info->renderNodelay.ui32LThreshold = 0xFFFFFFFF;

    // the setting of RTS module
    info->rtsParam.bRTSOnOff = FALSE;
    info->rtsParam.opMode = RTS_OP_MODE_HYBRID;
    info->rtsParam.upperThreshold = RTS_THRESHOLD_UPPER;
    info->rtsParam.recoverUpper = RTS_RECOVER_UPPER;
    info->rtsParam.lowerThreshold = RTS_THRESHOLD_LOWER;
    info->rtsParam.recoverLower = RTS_RECOVER_LOWER;
    info->rtsParam.skippingThreshold = RTS_THRESHOLD_SKIPPING;
    info->rtsParam.recoverSkipping = RTS_RECOVER_SKIPPING;
    info->rtsParam.fastFreq = RTS_FAST_FREQ;
    info->rtsParam.normalFreq = RTS_NORMAL_FREQ;
    info->rtsParam.slowFreq = RTS_SLOW_FREQ;
    info->rtsParam.mixFadeLen = FADE_LENGTH_RTS;
    info->rtsParam.mixWaitLen = MIX_WAIT_LENGTH_RTS;
    info->rtsParam.priority = RTS_THREAD_PRIORITY;

    info->decChannelMode = 2;
    info->decInputChannel = 2;
    info->decLfeEnable = FALSE;
    info->decATMOS = OFF;
    info->bPresentStart = FALSE;
    _gRenderCheckStartCount[info->alloc_dev->index] = 0;

    AUD_KDRV_PRINT ("renIndex %x.\n", renIndex);

    return RET_OK;
}

SINT32 _AUDIO_SetProtectMode (struct aud_renderer_info * info, UINT32 bOnOff)
{
    LipsyncCmdSetProtectMode setProtectMode;
    ADEC_MODULE_ID moduleID = ADEC_MODULE_NOT_DEF;

    info->bProtectMode = bOnOff;

    setProtectMode.over_protect = bOnOff;

    moduleID = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
    if (moduleID != ADEC_MODULE_NOT_DEF)
        AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_PROTECTION, moduleID,
            sizeof (LipsyncCmdSetProtectMode), &setProtectMode);

    if ((info->alloc_dev->devType == LX_AUD_DEV_TYPE_ESREN)
        && ((info->renderParam.input >= LX_AUD_INPUT_HDMI0)
            && (info->renderParam.input <= LX_AUD_INPUT_HDMI3)))
    {
        if (info->status == AUD_STATUS_START)
        {
            if (bOnOff)
                KDRV_AUDIO_SetHDMIOutputDataDrop (info->alloc_dev->index, true, MOD_OUT_PORT (1));
            else
                KDRV_AUDIO_SetHDMIOutputDataDrop (info->alloc_dev->index, true, MOD_OUT_PORT (0));
        }
    }

    return RET_OK;
}

void _AUDIO_FlushMSMixer (struct aud_renderer_info *info);

void _AUDIO_UpdateDecInfo (LX_AUD_CODEC_T codecType, struct aud_renderer_info *pRenInfo,
    struct aud_decoder_info *pDecInfo)
{
    LX_AUD_RENDER_PARAM_T *pRenParam = NULL;

    if (pRenInfo == NULL || pDecInfo == NULL)
        return;

    pRenParam = &pRenInfo->renderParam;

    if (codecType == LX_AUD_CODEC_AC3)
    {
        pRenInfo->decChannelMode = pDecInfo->acmod;
        pRenInfo->decInputChannel = pDecInfo->decodedInfo.esInfo.ac3ESInfo.channelNum;

        if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20) //2017.06.27, TVPLAT-3176
        {
            if ((pDecInfo->decodedInfo.esInfo.ac3ESInfo.ATMOS == TRUE) &&
                (pDecInfo->decodedInfo.esInfo.ac3ESInfo.channelNum == 6
                    || pDecInfo->decodedInfo.esInfo.ac3ESInfo.channelNum == 8))
                pRenInfo->decATMOS = TRUE;
        }
        else
        {
            if ((pDecInfo->decodedInfo.esInfo.ac3ESInfo.ATMOS == TRUE) &&
                (pDecInfo->decodedInfo.esInfo.ac3ESInfo.channelNum != 8))
                pRenInfo->decATMOS = TRUE;
        }
    }
    else if (codecType == LX_AUD_CODEC_AC4)
    {
        pRenInfo->decChannelMode = pDecInfo->acmod;
        pRenInfo->decInputChannel = pDecInfo->decodedInfo.esInfo.ac3ESInfo.channelNum;

        //2017.07.17, QEVENTSIXT-40683
        if (pDecInfo->decodedInfo.esInfo.ac3ESInfo.ATMOS == TRUE)
            pRenInfo->decATMOS = TRUE;
    }
    else if (codecType == LX_AUD_CODEC_MAT)
    {
        pRenInfo->decChannelMode = pDecInfo->acmod;
        pRenInfo->decInputChannel = pDecInfo->decodedInfo.esInfo.ac3ESInfo.channelNum;

        if (pDecInfo->decodedInfo.esInfo.ac3ESInfo.ATMOS == TRUE)
            pRenInfo->decATMOS = TRUE;
    }
    else if (codecType == LX_AUD_CODEC_AAC)
    {
        pRenInfo->decChannelMode = pDecInfo->acmod;
        pRenInfo->decInputChannel = pDecInfo->decodedInfo.esInfo.heAAcEsInfo.channelNum;
    }
    else if (codecType == LX_AUD_CODEC_MPEG_H)
    {
        pRenInfo->decChannelMode = pDecInfo->acmod;
        pRenInfo->decInputChannel = pRenParam->ui32NumOfChannel;
    }
    else if (codecType == LX_AUD_CODEC_OPUS)
    {
        pRenInfo->decChannelMode = pDecInfo->acmod;
        pRenInfo->decInputChannel = pRenParam->ui32NumOfChannel;
    }
    else
    {
        pRenInfo->decChannelMode = 2;   // NonMS12 Codec's ACMOD is fixed to Stereo.
        pRenInfo->decInputChannel = pRenParam->ui32NumOfChannel;
    }

    AUD_KDRV_DEBUG ("CH_MODE:%d, LFE:%d, IN_CH:%d, isATMOS:%d.\n", pRenInfo->decChannelMode,
        pRenInfo->decLfeEnable, pRenInfo->decInputChannel, pRenInfo->decATMOS);
    return;
}

static void _AUDIO_EnableMSMixer_ADMIXER (struct aud_renderer_info *info, BOOLEAN bEnable)
{
    MSMixCmdSetConfig setMSMixConfig;
    ImcCmdFlushParam flushParam;
    LX_AUD_RENDER_PARAM_T *pRenParam = &(info->renderParam);
    LX_AUD_RENDER_RTS_PARAM_T *pRtsParam = &(info->rtsParam);
    LX_AUD_CODEC_T codecType = info->decCodecType;
    AUD_MASTER_INFO_T *pMasterInfo = KDRV_AUDIO_GetMasterInfo ();
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;
    UINT32 index = alloc_dev->index;
    MSMixCmdSetMixingType setMSMixMixingType;
    MSMixCmdSetLfeEnable setMSMixLfeEnable;
    UINT32 mixPort = 0;

    if (index < DEV_DEC_NUM)
    {
        if (_gMainAudioIndex == index)
            mixPort = 0;
        else
            mixPort = 1;
    }
    else
    {
        AUD_KDRV_DEBUG ("index(%d) is invalid.\n", index);
        return;
    }

    if ((bEnable == TRUE) && (_gInputCtrlInfo[index].ui32InputCtrlMute != TRUE)
        && (_gInputCtrlInfo[index].ui32InputCtrlVolume > INPUTCTRL_VOLUME_MIN)
        && (pMasterInfo->mixerInPortVolume[index] != 0) && (info->status == AUD_STATUS_START))
        bEnable = TRUE;
    else
        bEnable = FALSE;

    {
        struct aud_decoder_info *pDecInfo = NULL;

        pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (index);
        if (pDecInfo)
        {
            _AUDIO_UpdateDecInfo (codecType, info, pDecInfo);
            KDRV_AUDIO_UpdatePcmRenderingInfo (index, pRenParam->samplingFreq,
                info->decInputChannel, info->decChannelMode, info->decLfeEnable, info->decATMOS);
        }
    }

    if (!gbUseNewModule)
    {
        if ((_AUDIO_IsMS12Codec (codecType) == TRUE)
            && (pRtsParam->bRTSOnOff != TRUE) && (_AUDIO_IsBlueToothOnOff (info) != TRUE)
            && (_AUDIO_IsDecDownmixOnOff (info) != TRUE))
        {
            if (bEnable == TRUE && info->bProtectMode == TRUE)
            {
                AUDIO_IMC_Command (alloc_dev, ADEC_CMD_STOP, ADEC_MOD_TYPE_INPUTCTRL);
                _AUDIO_SetProtectMode (info, FALSE);
                if (info->status == AUD_STATUS_START)
                    AUDIO_IMC_Command (alloc_dev, ADEC_CMD_START, ADEC_MOD_TYPE_INPUTCTRL);
            }
            else if (bEnable == FALSE && info->bProtectMode == FALSE)
                _AUDIO_SetProtectMode (info, TRUE);
        }
    }

    setMSMixConfig.port = MOD_IN_PORT (mixPort);
    setMSMixConfig.enable = bEnable;
    setMSMixConfig.sampling_frequency = 48000;
    if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20)
        setMSMixConfig.num_of_channel = 8;
    else
        setMSMixConfig.num_of_channel = 6;

    setMSMixConfig.bit_per_sample = 32;

#ifdef SET_DEFAULT_ACMOD
    if ((bEnable == FALSE) && (_gMainAudioIndex == index))
        setMSMixConfig.acmod = 2;
    else if (bEnable == FALSE)
        setMSMixConfig.acmod = 0;
    else
#endif
        setMSMixConfig.acmod = info->decChannelMode;

    AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_CONFIG, gModADMixer, sizeof (MSMixCmdSetConfig),
        &setMSMixConfig);

    // TODO: check LFE info
    setMSMixLfeEnable.port = MOD_IN_PORT (mixPort);
    setMSMixLfeEnable.lfe_enable = info->decLfeEnable;

    AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_LFE_ENABLE, gModADMixer,
        sizeof (MSMixCmdSetLfeEnable), &setMSMixLfeEnable);

    if (bEnable == FALSE)
    {
        flushParam.num_of_port = 1;
        flushParam.port_list[0] = MOD_IN_PORT (mixPort);
        AUDIO_IMC_SendCmdParam (ADEC_CMD_FLUSH, gModADMixer, sizeof (ImcCmdFlushParam),
            &flushParam);
    }
    else
    {
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, gModADMixer);
    }

    _gAudADMixPortEnable[index] = bEnable;
    if ((_gAudADMixPortEnable[0] == TRUE) || (_gAudADMixPortEnable[1] == TRUE)
        || (gSysMixEnableSysPort == FALSE))
        setMSMixMixingType.mixingType = OFF;
    else
    {
        setMSMixMixingType.mixingType = ON;
#ifdef SET_DEFAULT_ACMOD
        setMSMixConfig.acmod = 2;
#else
        setMSMixConfig.acmod = _gAudPcmRenderingInfo[_gMainAudioIndex].acmod;
#endif
    }

    if (_gSetSysMixMixingType != setMSMixMixingType.mixingType)
        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_MIXING_TYPE, gModSYSMixer,
            sizeof (MSMixCmdSetMixingType), &setMSMixMixingType);

    if (setMSMixMixingType.mixingType == ON)
    {
        MSMixCmdSetLfeEnable setSysMixLfeEnable;

        setSysMixLfeEnable.port = MOD_IN_PORT (0);
        setSysMixLfeEnable.lfe_enable = 0;      // 0:FALSE
        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_LFE_ENABLE, gModSYSMixer,
            sizeof (MSMixCmdSetLfeEnable), &setSysMixLfeEnable);
    }

    setMSMixConfig.port = MOD_IN_PORT (0);
    if (_gMainAudioIndex < DEV_REN_NUM_DEC_IN)
    {
        if ((_gAudADMixPortEnable[0] == FALSE) && (_gAudADMixPortEnable[1] == FALSE)
            && (gSysMixEnableSysPort == TRUE))
            setMSMixConfig.enable = FALSE;
        else
            setMSMixConfig.enable = TRUE;
    }
    else
    {
        if (gSysMixEnableSysPort == TRUE)
            setMSMixConfig.enable = FALSE;
        else
            setMSMixConfig.enable = TRUE;
    }

    setMSMixConfig.sampling_frequency = 48000;
    if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20)
        setMSMixConfig.num_of_channel = 8;
    else
        setMSMixConfig.num_of_channel = 6;
    setMSMixConfig.bit_per_sample = 32;

    if ((_gAudADMixPortEnable[0] == TRUE) || (_gAudADMixPortEnable[1] == TRUE))
    {
        if (_gMainAudioIndex < DEV_REN_NUM_DEC_IN)
        {
#ifdef SET_DEFAULT_ACMOD
            if (_gAudADMixPortEnable[_gMainAudioIndex] == FALSE)
            {
                UINT32 subRenIndex = 0;
                UINT32 subAudioIndex = 0;
                struct aud_renderer_info *sub_info;

                if ((_gMainAudioIndex == index) && (alloc_dev->dev == LX_AUD_DEV_REN0))
                {
                    subRenIndex = 1;
                }
                else if ((_gMainAudioIndex == index) && (alloc_dev->dev == LX_AUD_DEV_REN1))
                {
                    subRenIndex = 0;
                }
                else if ((_gMainAudioIndex != index) && (alloc_dev->dev == LX_AUD_DEV_REN0))
                {
                    subRenIndex = 0;
                }
                else
                    subRenIndex = 1;

                if (_gMainAudioIndex == 0)
                    subAudioIndex = 1;
                else
                    subAudioIndex = 0;

                sub_info = _AUDIO_GetRendererInfoIndex (subRenIndex);

                if ((sub_info && sub_info->renderParam.input == LX_AUD_INPUT_SYSTEM_CLIP) &&
                    (_gAudADMixPortEnable[subAudioIndex] == TRUE))
                {
                    setMSMixConfig.acmod = 7;
                }
                else
                    setMSMixConfig.acmod = 2;
            }
            else
#endif
            {
                if (_gMainAudioIndex != index)
                    setMSMixConfig.acmod = _gAudPcmRenderingInfo[_gMainAudioIndex].acmod;

            }
            AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_CONFIG, gModSYSMixer,
                sizeof (MSMixCmdSetConfig), &setMSMixConfig);
        }
    }
    // If All Input Ports of ADMIXER are disconnected, acmod of SYSMIXER is setted with default(2).
    else
    {
#ifdef SET_DEFAULT_ACMOD
        setMSMixConfig.acmod = 2;
#else
        setMSMixConfig.acmod = _gAudPcmRenderingInfo[_gMainAudioIndex].acmod;
#endif
        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_CONFIG, gModSYSMixer,
            sizeof (MSMixCmdSetConfig), &setMSMixConfig);
    }

    // TODO: check LFE info
    if ((bEnable == TRUE) && (_gMainAudioIndex == index))
    {
        setMSMixLfeEnable.port = MOD_IN_PORT (0);

        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_LFE_ENABLE, gModSYSMixer,
            sizeof (MSMixCmdSetLfeEnable), &setMSMixLfeEnable);
    }
    else if ((bEnable == FALSE) && (_gMainAudioIndex == index))
    {
        setMSMixLfeEnable.port = MOD_IN_PORT (0);
        setMSMixLfeEnable.lfe_enable = info->decLfeEnable;

        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_LFE_ENABLE, gModSYSMixer,
            sizeof (MSMixCmdSetLfeEnable), &setMSMixLfeEnable);
    }
    if (!gbUseNewModule)
    {
        if ((_gAudADMixPortEnable[0] == FALSE) && (_gAudADMixPortEnable[1] == FALSE))
        {
            flushParam.num_of_port = 1;
            flushParam.port_list[0] = MOD_IN_PORT (0);
            AUDIO_IMC_SendCmdParam (ADEC_CMD_FLUSH, gModSYSMixer, sizeof (ImcCmdFlushParam),
                &flushParam);
        }
    }

    // if mixing type is changed, connect_metadata again to make changes applied.
    if (_gSetSysMixMixingType != setMSMixMixingType.mixingType)
    {
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, gModSYSMixer);
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, gModPcmRen);
    }
    _gSetSysMixMixingType = setMSMixMixingType.mixingType;

    if (!gbUseNewModule)
    {
        // Set DAP to match ac_mod with SYS_MIX.
        if ((_gMainAudioIndex == index) && (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20))
        {
            DapCmdSetChannel setDapChannel;

            setDapChannel.nChannelInBuf = 8;
            if (gDapVirtualizerMode == LX_AUD_MASTER_DAP_VIRTUALIZER_ON_2_0_2)
                setDapChannel.nChannelOutBuf = 4;
            else
                setDapChannel.nChannelOutBuf = 2;

            if (gbIsOTTEnabled == TRUE)
            {
                if (setMSMixConfig.acmod == DAP_ACMOD_5_1_2)
                    setDapChannel.ACModeInput = DAP_ACMOD_5_1_2;
                else
                    setDapChannel.ACModeInput = DAP_ACMOD_5_1;
            }
            else
                setDapChannel.ACModeInput = setMSMixConfig.acmod;

            // flush MS PATH
            _AUDIO_FlushMSMixer (info);

            AUDIO_IMC_SendCmdParam (DAP_CMD_SET_CHANNEL, gModDap, sizeof (DapCmdSetChannel),
                &setDapChannel);
        }
    }

    if (_gMainAudioIndex == index)
    {
        SeCmdSetInpChannelConfig setSeInpChannelConfig;

        setSeInpChannelConfig.num_input_channels = gAudSeConfig.in_ch;

        if (gbDisabledATMOSNoti == TRUE)
        {
            if (setMSMixConfig.acmod > 7)
                setSeInpChannelConfig.input_acmod = 7;
            else
                setSeInpChannelConfig.input_acmod = setMSMixConfig.acmod;
        }
        else
            setSeInpChannelConfig.input_acmod = setMSMixConfig.acmod;
        AUDIO_IMC_SendCmdParam (SE_CMD_SET_INP_CH_CONFIG, gModSE, sizeof (SeCmdSetInpChannelConfig),
            &setSeInpChannelConfig);

        gAudSeConfig.acmod = setSeInpChannelConfig.input_acmod;
    }

    if (_gMainAudioIndex == index)
        KDRV_AUDIO_SetAcmodPcmcvtPcmRen (setMSMixConfig.acmod);

    return;
}

static void _AUDIO_EnableMSMixer_MIXER_D2 (struct aud_renderer_info *info, BOOLEAN bEnable)
{
    MSMixCmdSetEnable setMSMixEnable;
    MixCmdEnablePort enableMixPort;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;
    UINT32 index = alloc_dev->index;
    UINT32 i = 0;
    MSMixCmdSetMixingType setMSMixMixingType;
    UINT32 mixPort = 0;

    if (index < DEV_DEC_NUM)
    {
        if (_gMainAudioIndex == index)
            mixPort = 0;
        else
            mixPort = 1;
    }
    else
        mixPort = index;

    if (bEnable == TRUE && _gAudMix1PortEnable[index] == FALSE)
    {
        ImcCmdFlushParam flushParam;

        flushParam.num_of_port = 1;
        flushParam.port_list[0] = MOD_IN_PORT (mixPort);
        AUDIO_IMC_SendCmdParam (ADEC_CMD_FLUSH, gModMixer1, sizeof (ImcCmdFlushParam), &flushParam);
    }

    enableMixPort.port = MOD_IN_PORT (mixPort);
    enableMixPort.enable = bEnable;
    AUDIO_IMC_SendCmdParam (MIX_CMD_ENABLE_PORT, gModMixer1, sizeof (MixCmdEnablePort),
        &enableMixPort);

    // Sleep until the end of the fade out.
    if (!gbUseNewModule)
    {
        if (bEnable == FALSE && _gAudMix1PortEnable[index] == TRUE)
            OS_MsecSleep (15);
    }

    _gAudMix1PortEnable[index] = bEnable;

    if (gKdrvMS12Certi == TRUE)
        setMSMixEnable.port = MOD_IN_PORT (1);
    else
        setMSMixEnable.port = MOD_IN_PORT (2);

    setMSMixEnable.enable = FALSE;

    for (i = 0; i < MAX_IN_PORT; i++)
    {
        if (_gAudMix1PortEnable[i] == TRUE)
        {
            setMSMixEnable.enable = TRUE;
            break;
        }
    }

    if ((_gAudADMixPortEnable[0] == TRUE) || (_gAudADMixPortEnable[1] == TRUE)
        || (gSysMixEnableSysPort == FALSE))
        setMSMixMixingType.mixingType = OFF;
    else
        setMSMixMixingType.mixingType = ON;

    if (_gSetSysMixMixingType != setMSMixMixingType.mixingType)
        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_MIXING_TYPE, gModSYSMixer,
            sizeof (MSMixCmdSetMixingType), &setMSMixMixingType);

    if (setMSMixMixingType.mixingType == ON)
    {
        MSMixCmdSetLfeEnable setSysMixLfeEnable;

        setSysMixLfeEnable.port = MOD_IN_PORT (0);
        setSysMixLfeEnable.lfe_enable = 0;      // 0:FALSE
        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_LFE_ENABLE, gModSYSMixer,
            sizeof (MSMixCmdSetLfeEnable), &setSysMixLfeEnable);
    }

    if (!gbUseNewModule && setMSMixEnable.enable == TRUE && gSysMixEnableSysPort == FALSE)
    {
        ImcCmdFlushParam flushParam;

        flushParam.num_of_port = 1;
        if (gKdrvMS12Certi == TRUE)
            flushParam.port_list[0] = MOD_IN_PORT (1);
        else
            flushParam.port_list[0] = MOD_IN_PORT (2);

        AUDIO_IMC_SendCmdParam (ADEC_CMD_FLUSH, gModSYSMixer, sizeof (ImcCmdFlushParam),
            &flushParam);
    }

    gSysMixEnableSysPort = setMSMixEnable.enable;

    if (!gbUseNewModule)
    {
        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_ENABLE, gModSYSMixer, sizeof (MSMixCmdSetEnable),
            &setMSMixEnable);

        setMSMixEnable.port = MOD_IN_PORT (0);
        if (_gMainAudioIndex < DEV_REN_NUM_DEC_IN)
        {
            if ((_gAudADMixPortEnable[0] == FALSE) && (_gAudADMixPortEnable[1] == FALSE)
                && (gSysMixEnableSysPort == TRUE))
                setMSMixEnable.enable = FALSE;
            else
                setMSMixEnable.enable = TRUE;
        }
        else
        {
            if (gSysMixEnableSysPort == TRUE)
                setMSMixEnable.enable = FALSE;
            else
                setMSMixEnable.enable = TRUE;
        }

        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_ENABLE, gModSYSMixer, sizeof (MSMixCmdSetEnable),
            &setMSMixEnable);

        if (setMSMixEnable.enable == FALSE)
        {
            MSMixCmdSetAcmod setMSMixAcmod;

            setMSMixAcmod.port = MOD_IN_PORT (0);
            setMSMixAcmod.acmod = 2;
            AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_ACMOD, gModSYSMixer, sizeof (MSMixCmdSetAcmod),
                &setMSMixAcmod);
        }
    }

    // if mixing type is changed, connect_metadata again to make changes applied.
    if (_gSetSysMixMixingType != setMSMixMixingType.mixingType)
    {
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, gModSYSMixer);
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, gModPcmRen);
    }
    _gSetSysMixMixingType = setMSMixMixingType.mixingType;

    if (!gbUseNewModule)
    {
        // Set Proetect Mode to fix sound discontinuity when changing Media and Music playing.
        if (bEnable == TRUE && info->bProtectMode == TRUE)
        {
            AUDIO_IMC_Command (alloc_dev, ADEC_CMD_STOP, ADEC_MOD_TYPE_INPUTCTRL);
            _AUDIO_SetProtectMode (info, FALSE);
            if (info->status == AUD_STATUS_START)
                AUDIO_IMC_Command (alloc_dev, ADEC_CMD_START, ADEC_MOD_TYPE_INPUTCTRL);
        }
        else if (bEnable == FALSE && info->bProtectMode == FALSE)
            _AUDIO_SetProtectMode (info, TRUE);
    }
    return;
}

void _AUDIO_EnableMSMixer (struct aud_renderer_info *info, BOOLEAN bEnable)
{
    LX_AUD_RENDER_PARAM_T *pRenParam = NULL;
    LX_AUD_RENDER_RTS_PARAM_T *pRtsParam = NULL;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    pRenParam = &(info->renderParam);
    pRtsParam = &(info->rtsParam);

    if (alloc_dev->devOutType != LX_AUD_DEV_OUT_PCM)
    {
        if ((info->alloc_dev->devType == LX_AUD_DEV_TYPE_ESREN)
            && ((info->renderParam.input >= LX_AUD_INPUT_HDMI0)
                && (info->renderParam.input <= LX_AUD_INPUT_HDMI3)))
        {
            if (info->status == AUD_STATUS_START)
            {
                if (info->bProtectMode)
                    KDRV_AUDIO_SetHDMIOutputDataDrop (info->alloc_dev->index, true,
                        MOD_OUT_PORT (1));
                else
                    KDRV_AUDIO_SetHDMIOutputDataDrop (info->alloc_dev->index, true,
                        MOD_OUT_PORT (0));
            }
        }

        AUD_KDRV_DEBUG ("devOutType[%d] is not PCM.\n", alloc_dev->devOutType);
        return;
    }

    if (alloc_dev->index >= DEV_DEC_NUM)
    {
        _AUDIO_EnableMSMixer_MIXER_D2 (info, bEnable);
    }
    else
    {
        if ((_AUDIO_IsMS12Codec (info->decCodecType) != TRUE)
            || (pRtsParam->bRTSOnOff == TRUE) || (_AUDIO_IsBlueToothOnOff (info) == TRUE)
            || (_AUDIO_IsDecDownmixOnOff (info) == TRUE))
        {
            if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20)
                _AUDIO_EnableMSMixer_MIXER_D2 (info, bEnable);
            else if (pRenParam->input == LX_AUD_INPUT_SYSTEM
                || pRenParam->input == LX_AUD_INPUT_SYSTEM_CLIP)
                _AUDIO_EnableMSMixer_MIXER_D2 (info, bEnable);
            else if (KDRV_AUDIO_GetWiSAOnOff () == TRUE)
                _AUDIO_EnableMSMixer_MIXER_D2 (info, bEnable);
            else
            {
                AUD_KDRV_DEBUG
                    ("codecType[%d] setTrickMode[%d] RTSOnOff[%d] enable[%d] are not MS12 path.\n",
                    info->decCodecType, pRenParam->bSetTrickMode, pRtsParam->bRTSOnOff, bEnable);
                return;
            }
        }
        else
        {
            _AUDIO_EnableMSMixer_ADMIXER (info, bEnable);
        }
    }

    AUD_KDRV_DEBUG ("_AUDIO_EnableMSMixer(%x, %d).\n", alloc_dev->dev, bEnable);

    return;
}

void _AUDIO_FlushMSMixer (struct aud_renderer_info *info)
{
    LX_AUD_RENDER_PARAM_T *pRenParam = NULL;
    LX_AUD_RENDER_RTS_PARAM_T *pRtsParam = NULL;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;
    UINT32 index = alloc_dev->index;

    pRenParam = &(info->renderParam);
    pRtsParam = &(info->rtsParam);

    if (alloc_dev->devOutType != LX_AUD_DEV_OUT_PCM)
    {
        AUD_KDRV_DEBUG ("devOutType[%d] is not PCM.\n", alloc_dev->devOutType);
        return;
    }
    if (pRenParam->input != LX_AUD_INPUT_SYSTEM)
    {
        AUD_KDRV_DEBUG ("Input is not system port. So not flush\n");
        return;
    }

    if (index >= DEV_DEC_NUM)
    {
        AUD_KDRV_DEBUG ("This renderer(index=%u) is not decoder path\n", index);
        return;
    }
    if (index != _gMainAudioIndex)
    {
        AUD_KDRV_DEBUG ("This renderer(index=%u) is not main path\n", index);
        return;
    }
    if (gSysMixEnableSysPort == TRUE)
    {
        AUD_KDRV_DEBUG ("System sound path is connected. So not flush\n");
        return;
    }

    // DAP is not connected
    if (_AUDIO_GetDAPOnOff () == FALSE)
    {
        AUD_KDRV_DEBUG ("DAP module is not connected. So not flush\n");
        return;
    }

    if ((_AUDIO_IsMS12Codec (info->decCodecType) != TRUE)
        || (pRtsParam->bRTSOnOff == TRUE) || (_AUDIO_IsBlueToothOnOff (info) == TRUE)
        || (_AUDIO_IsDecDownmixOnOff (info) == TRUE))
    {
        AUD_KDRV_DEBUG ("This renderer is not connected with MS path\n");
        return;
    }
    else                        // flush AD_MIX, SYS_MIX, PCM_REN, DAP
    {
        ADEC_MODULE_ID allocMod_ADMixer = gModADMixer;
        ADEC_MODULE_ID allocMod_SYSMixer = gModSYSMixer;
        ADEC_MODULE_ID allocMod_PCMRenderer = gModPcmRen;
        ADEC_MODULE_ID allocMod_PostProcess = gModDap;
        ImcCmdFlushParam flushParam;
        ADEC_MODULE_ID allocMod_SE = gModSE;
        ADEC_MODULE_ID allocMod_Outspk = ADEC_MODULE_OUT_CTRL_SPK;

        // stop SYS_MIX, PCM_REN, DAP
        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, allocMod_ADMixer);
        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, allocMod_SYSMixer);
        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, allocMod_PCMRenderer);
        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, allocMod_PostProcess);
        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, allocMod_SE);
        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, allocMod_Outspk);

        // sync DSP0 and DSP1
        AUDIO_IMC_SendCmdParamSync (CM_CMD_SYNC, ADEC_MODULE_MAN_DSP0, 0, NULL);
        AUDIO_IMC_SendCmdParamSync (CM_CMD_SYNC, ADEC_MODULE_MAN_DSP1, 0, NULL);

        // flush
        memset (&flushParam, 0, sizeof (ImcCmdFlushParam));
        flushParam.num_of_port = 1;
        flushParam.port_list[0] = MOD_IN_PORT (0);
        AUDIO_IMC_SendCmdParam (ADEC_CMD_FLUSH, allocMod_ADMixer,
            sizeof (ImcCmdFlushParam), &flushParam);

        flushParam.port_list[0] = MOD_IN_PORT (3);      // flush internal buffer of AD_MIX
        AUDIO_IMC_SendCmdParam (ADEC_CMD_FLUSH, allocMod_ADMixer,
            sizeof (ImcCmdFlushParam), &flushParam);
        memset (&flushParam, 0, sizeof (ImcCmdFlushParam));
        flushParam.num_of_port = 1;
        flushParam.port_list[0] = MOD_IN_PORT (0);
        AUDIO_IMC_SendCmdParam (ADEC_CMD_FLUSH, allocMod_SYSMixer,
            sizeof (ImcCmdFlushParam), &flushParam);

        flushParam.port_list[0] = MOD_IN_PORT (3);      // flush internal buffer of SYS_MIX
        AUDIO_IMC_SendCmdParam (ADEC_CMD_FLUSH, allocMod_SYSMixer,
            sizeof (ImcCmdFlushParam), &flushParam);
        AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, allocMod_PCMRenderer);
        AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, allocMod_PostProcess);
        AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, allocMod_SE);
        AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, allocMod_Outspk);

        // connect metadata (flush metadata)
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, allocMod_PCMRenderer);
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, allocMod_SYSMixer);
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, allocMod_ADMixer);

        // init & start
        AUDIO_IMC_SendCmd (ADEC_CMD_INIT, allocMod_Outspk);
        AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_Outspk);
        AUDIO_IMC_SendCmd (ADEC_CMD_INIT, allocMod_SE);
        AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_SE);
        AUDIO_IMC_SendCmd (ADEC_CMD_INIT, allocMod_PostProcess);
        AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_PostProcess);
        AUDIO_IMC_SendCmd (ADEC_CMD_INIT, allocMod_PCMRenderer);
        AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_PCMRenderer);
        AUDIO_IMC_SendCmd (ADEC_CMD_INIT, allocMod_SYSMixer);
        AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_SYSMixer);
        AUDIO_IMC_SendCmd (ADEC_CMD_INIT, allocMod_ADMixer);
        AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_ADMixer);
    }

    AUD_KDRV_DEBUG ("%s: Flushed MS Path(index=%u)\n", __FUNCTION__, index);

    return;
}

UINT32 _AUDIO_GetMixerPort (UINT32 mixerPort)
{
    int index = mixerPort;
    int mixPort = 0;

    if (index < DEV_DEC_NUM)
    {
        if (index == _gMainAudioIndex)
            mixPort = 0;
        else
        {
            if (_gMainAudioIndex < DEV_DEC_NUM)
                mixPort = 1;
            else
                mixPort = index;
        }
    }
    else
        mixPort = index;

    return mixPort;
}

SINT32 _AUDIO_SetInputCtrlVolume (struct aud_renderer_info * info, UINT32 volume)
{
    BOOLEAN bEnableMixer = TRUE;
    ADEC_MODULE_ID inputCtrlModule;

    if (gbUseNewModule)
    {
        ADEC_MODULE_ID modGain;

        modGain = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_GAIN);
        if (modGain != ADEC_MODULE_NOT_DEF)
        {
            par_info ("gain:0x%x\n", volume);
            AUDIO_IMC_SetParam (modGain, "gain=%d", volume);
        }
    }

    inputCtrlModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
    if (inputCtrlModule != ADEC_MODULE_NOT_DEF)
    {
        InputctrlCmdSetGain setInputCtrlGain;

        setInputCtrlGain.GainEnable = TRUE;
        setInputCtrlGain.Gain = volume;
        AUDIO_IMC_SendCmdParam (INPUTCTRL_CMD_SET_GAIN, inputCtrlModule,
            sizeof (InputctrlCmdSetGain), &setInputCtrlGain);
    }

    // disable/enable ADMIXER.
    if (volume <= INPUTCTRL_VOLUME_MIN)
        bEnableMixer = FALSE;
    else
        bEnableMixer = TRUE;

    _AUDIO_EnableMSMixer (info, bEnableMixer);

    AUD_KDRV_PRINT ("vol %x \n", volume);

    return RET_OK;
}

SINT32 _AUDIO_SetInputCtrlDelay (struct aud_renderer_info * info, UINT32 delay)
{
    ADEC_MODULE_ID inputCtrlModule = ADEC_MODULE_NOT_DEF;

    if (gbUseNewModule && gbUseDsp0NewModule)
    {
        UINT32 mixerPort = _AUDIO_GetMixerPort (info->ui32MixerPort);
        par_debug ("port : %d->%d (main : %d), delay : %d\n", info->ui32MixerPort, mixerPort,
            _gMainAudioIndex, delay);

        KDRV_AUDIO_SetInputDelay (mixerPort, delay);
    }

    // short path로 input_ctrl이 dsp1에 연결이 될 때 delay 설정
    inputCtrlModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
    if (inputCtrlModule != ADEC_MODULE_NOT_DEF)
    {
        InputctrlCmdSetDelay setInputCtrlDelay = { };

        setInputCtrlDelay.delay = delay;
        AUDIO_IMC_SendCmdParam (INPUTCTRL_CMD_SET_DELAY, inputCtrlModule,
            sizeof (InputctrlCmdSetDelay), &setInputCtrlDelay);
    }

    if (info->alloc_dev->index == _gMainAudioIndex)
        KDRV_AUDIO_SetAllDelay ();

    info->ui32InputCtrlDelay = delay;

    AUD_KDRV_PRINT ("inputCtrl delay %x \n", delay);

    return RET_OK;
}

SINT32 _AUDIO_SetInputCtrlMute (struct aud_renderer_info * info, UINT32 mute)
{
    ADEC_MODULE_ID inputCtrlModule;
    BOOLEAN bEnableMixer = TRUE;

    if (gbUseNewModule)
    {
        ADEC_MODULE_ID modGain = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_GAIN);
        if (modGain != ADEC_MODULE_NOT_DEF)
        {
            par_info ("%s\n", (mute) ? "MUTE" : "UNMUTE");
            AUDIO_IMC_SetParam (modGain, "mute-input=%d", mute);
        }
    }

    inputCtrlModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
    if (inputCtrlModule != ADEC_MODULE_NOT_DEF)
    {
        InputctrlCmdSetMute setInputCtrlMute;

        setInputCtrlMute.Mute = mute;
        AUDIO_IMC_SendCmdParam (INPUTCTRL_CMD_SET_MUTE, inputCtrlModule,
            sizeof (InputctrlCmdSetMute), &setInputCtrlMute);
    }

    // disable/enable ADMIXER.
    if (mute == TRUE)
        bEnableMixer = FALSE;
    else
        bEnableMixer = TRUE;

    _AUDIO_EnableMSMixer (info, bEnableMixer);

    AUD_KDRV_PRINT ("mute %x \n", mute);

    return RET_OK;
}

SINT32 _AUDIO_SetOutputMute (struct aud_renderer_info * info, UINT32 mute)
{
    ADEC_MODULE_ID modGain;

    if (!gbUseNewModule)
        return RET_OK;

    modGain = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_GAIN);
    if (modGain != ADEC_MODULE_NOT_DEF)
    {
        par_info ("%s\n", (mute) ? "MUTE" : "UNMUTE");
        AUDIO_IMC_SetParam (modGain, "mute-output=%d", mute);
    }

    AUD_KDRV_PRINT ("mute %x \n", mute);

    return RET_OK;
}

SINT32 _AUDIO_SetBypassFader (struct aud_renderer_info * info, UINT32 bOnOff)
{
    ADEC_MODULE_ID inputCtrlModule = ADEC_MODULE_NOT_DEF;

    if (gbUseNewModule && gbUseDsp0NewModule)
    {
        UINT32 mixerPort = _AUDIO_GetMixerPort (info->ui32MixerPort);
        par_debug ("port : %d->%d (main : %d), bypass fader : %d\n", info->ui32MixerPort, mixerPort,
            _gMainAudioIndex, bOnOff);

        KDRV_AUDIO_SetBypassFader (mixerPort, bOnOff);
    }

    return RET_OK;
}

void AUDIO_StartRenderer_SetRTSMode (struct aud_renderer_info *pRenInfo, AUD_DEV_INFO_T * alloc_dev)
{
    LX_AUD_RENDER_PARAM_T *pRenParam = &(pRenInfo->renderParam);
    LX_AUD_RENDER_RTS_PARAM_T *pRTSParam;
    RtsCmdSetThreashold rtsThreshold;
    RtsCmdSetOutFreq rtsOutFreq;
    RtsCmdSetPortMultiplier rtsPortMultiplier;
    RtsCmdSetOperationMode rtsOperationMode;
    RtsCmdSetSkippingConfig rtsSkippingConfig;
    RtsCmdSetPriority rtsPriority;
    RtsCmdSetBufferingLevel rtsBufferingLevel;
    ADEC_MODULE_ID allocMod_RTS = ADEC_MODULE_NOT_DEF;

    allocMod_RTS = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_RTS);
    if (allocMod_RTS != ADEC_MODULE_NOT_DEF)
    {
        pRTSParam = &(pRenInfo->rtsParam);

        // set RTS threshold - continuous mode
        rtsThreshold.upper_th = pRTSParam->upperThreshold;
        rtsThreshold.lower_th = pRTSParam->lowerThreshold;
        rtsThreshold.recover_upper = pRTSParam->recoverUpper;
        rtsThreshold.recover_lower = pRTSParam->recoverLower;
        AUDIO_IMC_SendCmdParam (RTS_CMD_SET_THRESHOLD, allocMod_RTS, sizeof (RtsCmdSetThreashold),
            &rtsThreshold);

        // set RTS output frequency
        rtsOutFreq.fast_freq = pRTSParam->fastFreq;
        rtsOutFreq.normal_freq = pRTSParam->normalFreq;
        rtsOutFreq.slow_freq = pRTSParam->slowFreq;
        AUDIO_IMC_SendCmdParam (RTS_CMD_SET_OUT_FREQ, allocMod_RTS, sizeof (RtsCmdSetOutFreq),
            &rtsOutFreq);

        // set port multplier - only input port 0 (the input port of SRC module)
        rtsPortMultiplier.ref_port = MOD_REF_PORT (0);
        rtsPortMultiplier.numerator = 384000;   // 48000Hz * 2ch * 32bits
        rtsPortMultiplier.denominator =
            (UINT32) (pRenParam->samplingFreq * pRenParam->ui32NumOfChannel *
            (pRenParam->ui32BitPerSample >> 3));
        AUDIO_IMC_SendCmdParam (RTS_CMD_SET_PORT_MULTPLIER, allocMod_RTS,
            sizeof (RtsCmdSetPortMultiplier), &rtsPortMultiplier);

        // Set RTS threshold - skipping mode
        rtsSkippingConfig.skipping_threshold = pRTSParam->skippingThreshold;
        rtsSkippingConfig.skipping_recovery = pRTSParam->recoverSkipping;
        //rtsSkippingConfig.mixer_module_id             = ADEC_MODULE_MIX_0;
        //rtsSkippingConfig.mixer_port                  = MOD_IN_PORT(0);
        AUDIO_IMC_SendCmdParam (RTS_CMD_SET_SKIPPING_CONFIG, allocMod_RTS,
            sizeof (RtsCmdSetSkippingConfig), &rtsSkippingConfig);

        // Set RTS operation mode
        rtsOperationMode.op_mode = pRTSParam->opMode;
        AUDIO_IMC_SendCmdParam (RTS_CMD_SET_OPERATION_MODE, allocMod_RTS,
            sizeof (RtsCmdSetOperationMode), &rtsOperationMode);

        // Set RTS Buffering Level (R2R)
        rtsBufferingLevel.buffering_level = pRTSParam->buffering_level;
        AUDIO_IMC_SendCmdParam (RTS_CMD_SET_BUFFERING_LEVEL, allocMod_RTS,
            sizeof (RtsCmdSetBufferingLevel), &rtsBufferingLevel);

        // Set RTS thread priority
        rtsPriority.priority = pRTSParam->priority;
        AUDIO_IMC_SendCmdParam (RTS_CMD_SET_PRIORITY, allocMod_RTS,
            sizeof (RtsCmdSetPriority), &rtsPriority);

        // INIT & START
        //AUDIO_IMC_SendCmd(ADEC_CMD_INIT, allocMod_RTS);
        AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_RTS);
    }

    return;

}

void AUDIO_StartRenderer_NoDelay (struct aud_renderer_info *pRenInfo, AUD_DEV_INFO_T * alloc_dev)
{
    UINT32 allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
    LipsyncCmdSetNodelay setNodelayParam;
    LX_AUD_RENDER_PARAM_T *pRenParam = &(pRenInfo->renderParam);

    allocMod_INPUTCTRL = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
    if (allocMod_INPUTCTRL != ADEC_MODULE_NOT_DEF)
    {
        setNodelayParam.onoff = pRenInfo->renderNodelay.ui32OnOff;
        setNodelayParam.upperthreshold = pRenInfo->renderNodelay.ui32UThreshold;
        setNodelayParam.lowerthreshold = pRenInfo->renderNodelay.ui32LThreshold;
        setNodelayParam.prebyteper1sec =
            (UINT32) (pRenParam->samplingFreq * pRenParam->ui32NumOfChannel *
            (pRenParam->ui32BitPerSample >> 3));
        setNodelayParam.posbyteper1sec = 384000;

        AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_NODELAY, allocMod_INPUTCTRL,
            sizeof (LipsyncCmdSetNodelay), &setNodelayParam);
    }

    return;
}

ADEC_MODULE_ID AUDIO_StartRenderer_InputCtrl (struct aud_renderer_info * pRenInfo,
    AUD_DEV_INFO_T * alloc_dev)
{
    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
    LX_AUD_RENDER_PARAM_T *pRenParam = &(pRenInfo->renderParam);

    allocMod_INPUTCTRL = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
    if (allocMod_INPUTCTRL != ADEC_MODULE_NOT_DEF)
    {
        LipsyncCmdSetIdletime idleTime;

        // fix 1~2sec mute from pause to play in ATV timeshift mode.
        if ((pRenInfo->status == AUD_STATUS_STOP) &&
            ((pRenInfo->renderClockType == LX_AUD_RENDER_CLK_TYPE_PCR_M)
                || (pRenInfo->renderClockType == LX_AUD_RENDER_CLK_TYPE_PCR_A)))
            idleTime.msec = 300;
        else if (pRenInfo->renderClockType == LX_AUD_RENDER_CLK_TYPE_GSTC)
            idleTime.msec = 0;
        else
            idleTime.msec = 60;

        AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_IDLETIME, allocMod_INPUTCTRL,
            sizeof (LipsyncCmdSetIdletime), &idleTime);

        if (!gbUseNewModule)
        {
            // discard frame count to prevent HDMI delay.
            if ((pRenParam->input >= LX_AUD_INPUT_HDMI0) && (pRenParam->input <= LX_AUD_INPUT_HDMI3)
                && (pRenInfo->decCodecType != LX_AUD_CODEC_PCM))
            {
                InputctrlCmdDiscardFrameCount discardFrameCount;

                discardFrameCount.discard_count = inputctrl_default_discard_count;
                AUDIO_IMC_SendCmdParam (INPUTCTRL_CMD_DISCARD_FRAME_COUNT, allocMod_INPUTCTRL,
                    sizeof (InputctrlCmdDiscardFrameCount), &discardFrameCount);
            }
        }

        if (pRenInfo->trickMode == LX_AUD_TRICK_ONEFRAME_DECODE)
            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, allocMod_INPUTCTRL);
        else
        {
            if ((pRenInfo->status == AUD_STATUS_NONE) || (pRenInfo->status == AUD_STATUS_FLUSH))
                AUDIO_IMC_SendCmd (ADEC_CMD_INIT, allocMod_INPUTCTRL);

            AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_INPUTCTRL);
        }
    }

    return allocMod_INPUTCTRL;
}

SINT32 AUDIO_StopRenderer_ClearLipsyncRegister (struct aud_renderer_info * pRenInfo,
    AUD_DEV_INFO_T * pDevInfo)
{
    SINT32 decIndex = 0;

    if (pDevInfo == NULL)
    {
        AUD_KDRV_DEBUG ("pDevInfo is NULL.\n");
        return RET_ERROR;
    }

    decIndex = _AUDIO_RenGetDecoderIndex (pRenInfo, pDevInfo);
    if (decIndex == DEFAULT_DEV_INDEX)
    {
        AUD_KDRV_ERROR ("_AUDIO_RenGetDecoderIndex failed.\n");
        return RET_ERROR;
    }

    BASE_AVLIPSYNC_LOCK ();

    //Clear basetime IPC register value.
    AUDIO_RenSetBasetime_Ipc (decIndex, 0xFFFFFFFF, 0xFFFFFFFF, false);

    BASE_AVLIPSYNC_UNLOCK ();

    return RET_OK;
}

void _AUDIO_SetRendererParam_ConnectIndexOutput (ADEC_MODULE_ID modInputCtrl)
{
    AUD_MOD_INFO_T *pInModInfo = NULL;
    AUD_MOD_INFO_T *pOutModInfo = NULL;
    ADEC_MODULE_ID inMod = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID outMod = modInputCtrl;
    UINT32 inPort, outPort;
    SINT32 retVal;

    pOutModInfo = AUDIO_RM_GetModuleInfo (outMod);
    if (pOutModInfo == NULL)
    {
        AUD_KDRV_ERROR ("pOutModInfo is NULL.\n");
        return;
    }

    for (outPort = 0; outPort < MAX_OUT_PORT_CONNECT; outPort++)
    {
        if (pOutModInfo->outPort[outPort].mod != ADEC_MODULE_NOT_DEF)
        {
            inMod = pOutModInfo->outPort[outPort].mod;
            pInModInfo = AUDIO_RM_GetModuleInfo (inMod);
            if (pInModInfo == NULL)
            {
                AUD_KDRV_ERROR ("pInModInfo is NULL.\n");
                return;
            }

            for (inPort = 0; inPort < MAX_IN_PORT; inPort++)
            {
                if (pInModInfo->inPort[inPort].mod == outMod)
                {
                    retVal = AUDIO_CM_Connect (inMod, inPort, outMod, MOD_OUT_PORT (outPort));
                    if (retVal != 0)
                    {
                        AUD_KDRV_ERROR
                            ("AUDIO_IMC_Connect(in:%d.0x%x out:%d.0x%x) failed(%d)!!!\n", inMod,
                            inPort, outMod, outPort, retVal);
                    }

                    AUD_KDRV_NOTI
                        ("AUDIO_IMC_Connect(in:%d.0x%x out:%d.0x%x) successed%d)!!!\n", inMod,
                        inPort, outMod, outPort, retVal);
                    break;
                }
            }
        }
    }

    return;
}

static ADEC_MODULE_ID _AUDIO_SetRendererParam_PCMCVT (struct aud_renderer_info *pRenInfo,
    AUD_DEV_INFO_T * pRenDevInfo);

SINT32 _AUDIO_SetRendererParam_ES (struct aud_renderer_info *pRenInfo, AUD_DEV_INFO_T * pRenDevInfo)
{
    SINT32 retVal = RET_OK;

    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_PCMCVT = ADEC_MODULE_NOT_DEF;
    LipsyncCmdSetDatatype setLipsyncDataType;
    LipsyncCmdSetProtectMode setProtectMode;

    if (pRenInfo->bPcmMultiChannel)
    {
        allocMod_PCMCVT = AUDIO_RM_FindModuleType (pRenDevInfo, ADEC_MOD_TYPE_PCMCVT);
        if (allocMod_PCMCVT == ADEC_MODULE_NOT_DEF)
        {
            if (gbUseNewModule && gbUseDsp1NewModule)
            {
                allocMod_PCMCVT =
                    AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP1, "pcmcvt");
            }
            else
            {
                allocMod_PCMCVT = ADEC_MODULE_PCMCVT_P14;
                allocMod_PCMCVT = AUDIO_RM_AllocModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP1,
                    allocMod_PCMCVT);
            }
            if (allocMod_PCMCVT == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", ADEC_MOD_TYPE_PCMCVT);
                return RET_ERROR;
            }

            retVal = AUDIO_CM_InsertModuleLast (pRenDevInfo, allocMod_PCMCVT, AUD_BUFFER_TYPE_NONE);
            if (retVal < RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", retVal);
                return RET_ERROR;
            }
        }

        _AUDIO_SetRendererParam_PCMCVT (pRenInfo, pRenDevInfo);
    }

    allocMod_INPUTCTRL = AUDIO_RM_FindModuleType (pRenDevInfo, ADEC_MOD_TYPE_INPUTCTRL);
    if (allocMod_INPUTCTRL == ADEC_MODULE_NOT_DEF)
    {
        if (gbUseNewModule && gbUseDsp1NewModule)
        {
            allocMod_INPUTCTRL =
                AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_INPUTCTRL, ADEC_CORE_DSP1, "lipsync");
        }
        else
        {
            if ((pRenDevInfo->index == 0) || (pRenDevInfo->index == 1))
            {
                allocMod_INPUTCTRL = ADEC_MODULE_ES_INPUTCTRL + pRenDevInfo->index;
                allocMod_INPUTCTRL =
                    AUDIO_RM_AllocModule (ADEC_MOD_TYPE_INPUTCTRL, ADEC_CORE_DSP1,
                    allocMod_INPUTCTRL);
            }
            else
            {
                allocMod_INPUTCTRL =
                    AUDIO_RM_AllocModule (ADEC_MOD_TYPE_INPUTCTRL, ADEC_CORE_DSP1,
                    ADEC_MODULE_NOT_DEF);
            }
        }
        if (allocMod_INPUTCTRL == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", ADEC_MOD_TYPE_INPUTCTRL);
            return RET_ERROR;
        }

        retVal = AUDIO_CM_InsertModuleLast (pRenDevInfo, allocMod_INPUTCTRL, AUD_BUFFER_TYPE_NONE);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }
    }

    _AUDIO_SetRendererParam_ConnectIndexOutput (allocMod_INPUTCTRL);

    setLipsyncDataType.datatype = LIPSYNC_DATATYPE_ES;
    AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_DATATYPE, allocMod_INPUTCTRL,
        sizeof (LipsyncCmdSetDatatype), &setLipsyncDataType);

    setProtectMode.over_protect = pRenInfo->bProtectMode;
    AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_PROTECTION, allocMod_INPUTCTRL,
        sizeof (LipsyncCmdSetProtectMode), &setProtectMode);

    pRenDevInfo->devOutType = LX_AUD_DEV_OUT_ES;

    return RET_OK;
}

SINT32 _AUDIO_InsertNamedModuleLastRender (struct aud_renderer_info * pRenInfo,
    ADEC_MODULE_TYPE modType, const char *pModName)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID allocMod;
    if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20
        && (_AUDIO_GetDAPOnOff () == TRUE
            || pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM
            || pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM_CLIP))
    {
        allocMod = AUDIO_RM_AllocNamedModule (modType, ADEC_CORE_DSP0, pModName);
    }
    else
    {
        if (pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM
            || pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM_CLIP)
            allocMod = AUDIO_RM_AllocNamedModule (modType, ADEC_CORE_DSP0, pModName);
        else if ((_AUDIO_IsBlueToothOnOff (pRenInfo) == TRUE)
            || (_AUDIO_IsDecDownmixOnOff (pRenInfo) == TRUE))
            allocMod = AUDIO_RM_AllocNamedModule (modType, ADEC_CORE_DSP1, pModName);
        else
            allocMod = AUDIO_RM_AllocNamedModule (modType, ADEC_CORE_DSP0, pModName);
    }

    if (allocMod == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_AllocNamedModule(%d,\"%s\") failed \n", modType, pModName);
        return RET_ERROR;
    }

    retVal = AUDIO_CM_InsertModuleLast (pRenInfo->alloc_dev, allocMod, AUD_BUFFER_TYPE_NONE);
    if (retVal < RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d,\"%s\") failed. %d\n", modType, pModName,
            retVal);
        return RET_ERROR;
    }

    return retVal;
}

static SINT32 _AUDIO_InsertModuleLastRender (struct aud_renderer_info *pRenInfo,
    ADEC_MODULE_TYPE modType, ADEC_MODULE_ID allocMod)
{
    SINT32 retVal = RET_OK;

    if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20
        && (_AUDIO_GetDAPOnOff () == TRUE
            || pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM
            || pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM_CLIP))
    {
        allocMod = AUDIO_RM_AllocModule (modType, ADEC_CORE_DSP0, allocMod);
    }
    else
    {
        if (pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM
            || pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM_CLIP)
            allocMod = AUDIO_RM_AllocModule (modType, ADEC_CORE_DSP0, allocMod);
        else if ((_AUDIO_IsBlueToothOnOff (pRenInfo) == TRUE)
            || (_AUDIO_IsDecDownmixOnOff (pRenInfo) == TRUE))
            allocMod = AUDIO_RM_AllocModule (modType, ADEC_CORE_DSP1, allocMod);
        else
            allocMod = AUDIO_RM_AllocModule (modType, ADEC_CORE_DSP0, allocMod);
    }

    if (allocMod == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", modType);
        return RET_ERROR;
    }

    retVal = AUDIO_CM_InsertModuleLast (pRenInfo->alloc_dev, allocMod, AUD_BUFFER_TYPE_NONE);
    if (retVal < RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", retVal);
        return RET_ERROR;
    }

    return retVal;
}

static ADEC_MODULE_ID _AUDIO_SetRendererParam_PCMCVT (struct aud_renderer_info *pRenInfo,
    AUD_DEV_INFO_T * pRenDevInfo)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID allocMod_SRC = ADEC_MODULE_NOT_DEF;
    LX_AUD_RENDER_PARAM_T *pRenParam = &(pRenInfo->renderParam);

    allocMod_SRC = AUDIO_RM_FindModuleType (pRenDevInfo, ADEC_MOD_TYPE_PCMCVT);
    if (allocMod_SRC == ADEC_MODULE_NOT_DEF)
    {
        if (!gbUseNewModule)
        {
            if (pRenDevInfo->index < MAX_DEV_INDEX)
            {
                if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20
                    && (_AUDIO_GetDAPOnOff () == TRUE
                        || pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM
                        || pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM_CLIP))
                {
                    allocMod_SRC = ADEC_MODULE_PCMCVT_D0 + pRenDevInfo->index;
                }
                else
                {
                    if (pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM
                        || pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM_CLIP)
                        allocMod_SRC = ADEC_MODULE_PCMCVT_D0 + pRenDevInfo->index;
                    else if ((_AUDIO_IsBlueToothOnOff (pRenInfo) == TRUE)
                        || (_AUDIO_IsDecDownmixOnOff (pRenInfo) == TRUE))
                        allocMod_SRC = ADEC_MODULE_PCMCVT_P0 + pRenDevInfo->index;
                    else
                        allocMod_SRC = ADEC_MODULE_PCMCVT_D0 + pRenDevInfo->index;
                }
            }
            else
                allocMod_SRC = ADEC_MODULE_NOT_DEF;

            retVal = _AUDIO_InsertModuleLastRender (pRenInfo, ADEC_MOD_TYPE_PCMCVT, allocMod_SRC);
            if (retVal < RET_OK)
            {
                AUD_KDRV_ERROR ("_AUDIO_InsertModuleLastRender(%d) failed!!!\n", retVal);
                return ADEC_MODULE_NOT_DEF;
            }
        }
        else
        {
            if (pRenDevInfo->index < MAX_DEV_INDEX)
            {
                if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20
                    && (_AUDIO_GetDAPOnOff () == TRUE
                        || pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM
                        || pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM_CLIP))
                {
                    if (gbUseDsp0NewModule)
                        allocMod_SRC =
                            AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP0,
                            "pcmcvt");
                    else
                    {
                        allocMod_SRC = ADEC_MODULE_PCMCVT_D0 + pRenDevInfo->index;
                        allocMod_SRC =
                            AUDIO_RM_AllocModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP0,
                            allocMod_SRC);
                    }
                }
                else
                {
                    if (pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM
                        || pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM_CLIP)
                        if (gbUseDsp0NewModule)
                            allocMod_SRC =
                                AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP0,
                                "pcmcvt");
                        else
                        {
                            allocMod_SRC = ADEC_MODULE_PCMCVT_D0 + pRenDevInfo->index;
                            allocMod_SRC =
                                AUDIO_RM_AllocModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP0,
                                allocMod_SRC);
                        }
                    else if ((_AUDIO_IsBlueToothOnOff (pRenInfo) == TRUE)
                        || (_AUDIO_IsDecDownmixOnOff (pRenInfo) == TRUE))
                    {
                        if (gbUseDsp1NewModule)
                            allocMod_SRC =
                                AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP1,
                                "pcmcvt");
                        else
                        {
                            allocMod_SRC = ADEC_MODULE_PCMCVT_P0 + pRenDevInfo->index;
                            allocMod_SRC =
                                AUDIO_RM_AllocModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP1,
                                allocMod_SRC);
                        }
                    }
                    else
                    {
                        if (gbUseDsp0NewModule)
                            allocMod_SRC =
                                AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP0,
                                "pcmcvt");
                        else
                        {
                            allocMod_SRC = ADEC_MODULE_PCMCVT_D0 + pRenDevInfo->index;
                            allocMod_SRC =
                                AUDIO_RM_AllocModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP0,
                                allocMod_SRC);
                        }
                    }
                }
            }
            else
            {
                if (gbUseDsp1NewModule)
                    allocMod_SRC =
                        AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP1, "pcmcvt");
                else
                {
                    allocMod_SRC = ADEC_MODULE_PCMCVT_P0 + pRenDevInfo->index;
                    allocMod_SRC =
                        AUDIO_RM_AllocModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP1, allocMod_SRC);
                }
            }

            retVal =
                AUDIO_CM_InsertModuleLast (pRenInfo->alloc_dev, allocMod_SRC, AUD_BUFFER_TYPE_NONE);
            if (retVal < RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", retVal);
                return ADEC_MODULE_NOT_DEF;
            }
        }

    }

    _AUDIO_SetSRCFormat (pRenInfo, allocMod_SRC, pRenParam->samplingFreq,
        pRenParam->ui32NumOfChannel, pRenParam->ui32BitPerSample, pRenParam->endianType,
        pRenParam->signedType);

    if (pRenInfo->renderParam.bSetMainRen)
        _AUDIO_SetPcmcvtRunningMode (allocMod_SRC, 1);
    else
        _AUDIO_SetPcmcvtRunningMode (allocMod_SRC, 0);

    return allocMod_SRC;
}

static ADEC_MODULE_ID _AUDIO_SetRendererParam_INPUTCTRL (struct aud_renderer_info *pRenInfo,
    AUD_DEV_INFO_T * pRenDevInfo)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
    LipsyncCmdSetDatatype setLipsyncDataType;
    LipsyncCmdSetProtectMode setProtectMode;
    InputctrlCmdSetGainWithType setGainWithType;

    allocMod_INPUTCTRL = AUDIO_RM_FindModuleType (pRenDevInfo, ADEC_MOD_TYPE_INPUTCTRL);
    if (allocMod_INPUTCTRL == ADEC_MODULE_NOT_DEF)
    {
        if (!gbUseNewModule)
        {
            if (pRenDevInfo->index < MAX_DEV_INDEX)
            {
                if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20
                    && (_AUDIO_GetDAPOnOff () == TRUE
                        || pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM
                        || pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM_CLIP))
                {
                    if (pRenDevInfo->devType == LX_AUD_DEV_TYPE_ESREN)
                        allocMod_INPUTCTRL = ADEC_MODULE_ES_INPUTCTRL + pRenDevInfo->index;
                    else
                        allocMod_INPUTCTRL = ADEC_MODULE_INPUTCTRL_D0 + pRenDevInfo->index;
                }
                else
                {
                    if (pRenDevInfo->index < DEV_DEC_NUM)
                    {
                        if (pRenDevInfo->devType == LX_AUD_DEV_TYPE_ESREN)
                            allocMod_INPUTCTRL = ADEC_MODULE_ES_INPUTCTRL + pRenDevInfo->index;
                        else
                        {
                            if (pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM
                                || pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM_CLIP)
                                allocMod_INPUTCTRL = ADEC_MODULE_INPUTCTRL_D0 + pRenDevInfo->index;
                            else if ((_AUDIO_IsBlueToothOnOff (pRenInfo) == TRUE)
                                || (_AUDIO_IsDecDownmixOnOff (pRenInfo) == TRUE))
                                allocMod_INPUTCTRL = ADEC_MODULE_INPUTCTRL_0 + pRenDevInfo->index;
                            else
                                allocMod_INPUTCTRL = ADEC_MODULE_INPUTCTRL_D0 + pRenDevInfo->index;
                        }
                    }
                    else
                    {
                        allocMod_INPUTCTRL = ADEC_MODULE_INPUTCTRL_D0 + pRenDevInfo->index;
                    }
                }
            }
            else
                allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;

            retVal =
                _AUDIO_InsertModuleLastRender (pRenInfo, ADEC_MOD_TYPE_INPUTCTRL,
                allocMod_INPUTCTRL);
        }
        else
        {
            if (pRenDevInfo->index < MAX_DEV_INDEX)
            {
                if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20
                    && (_AUDIO_GetDAPOnOff () == TRUE
                        || pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM
                        || pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM_CLIP))
                {
                    if (pRenDevInfo->devType == LX_AUD_DEV_TYPE_ESREN)
                    {
                        if (gbUseDsp1NewModule)
                            allocMod_INPUTCTRL =
                                AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_INPUTCTRL, ADEC_CORE_DSP1,
                                "lipsync");
                        else
                        {
                            allocMod_INPUTCTRL = ADEC_MODULE_ES_INPUTCTRL + pRenDevInfo->index;
                            allocMod_INPUTCTRL =
                                AUDIO_RM_AllocModule (ADEC_MOD_TYPE_INPUTCTRL, ADEC_CORE_DSP1,
                                allocMod_INPUTCTRL);
                        }
                    }
                    else
                    {
                        if (gbUseDsp0NewModule)
                            allocMod_INPUTCTRL =
                                AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_INPUTCTRL, ADEC_CORE_DSP0,
                                "lipsync");
                        else
                        {
                            allocMod_INPUTCTRL = ADEC_MODULE_INPUTCTRL_D0 + pRenDevInfo->index;
                            allocMod_INPUTCTRL =
                                AUDIO_RM_AllocModule (ADEC_MOD_TYPE_INPUTCTRL, ADEC_CORE_DSP0,
                                allocMod_INPUTCTRL);
                        }
                    }
                }
                else
                {
                    if (pRenDevInfo->index < DEV_DEC_NUM)
                    {
                        if (pRenDevInfo->devType == LX_AUD_DEV_TYPE_ESREN)
                        {
                            if (gbUseDsp1NewModule)
                                allocMod_INPUTCTRL =
                                    AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_INPUTCTRL,
                                    ADEC_CORE_DSP1, "lipsync");
                            else
                            {
                                allocMod_INPUTCTRL = ADEC_MODULE_ES_INPUTCTRL + pRenDevInfo->index;
                                allocMod_INPUTCTRL =
                                    AUDIO_RM_AllocModule (ADEC_MOD_TYPE_INPUTCTRL, ADEC_CORE_DSP1,
                                    allocMod_INPUTCTRL);
                            }
                        }
                        else
                        {
                            if (pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM
                                || pRenInfo->renderParam.input == LX_AUD_INPUT_SYSTEM_CLIP)
                            {
                                if (gbUseDsp0NewModule)
                                    allocMod_INPUTCTRL =
                                        AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_INPUTCTRL,
                                        ADEC_CORE_DSP0, "lipsync");
                                else
                                {
                                    allocMod_INPUTCTRL =
                                        ADEC_MODULE_INPUTCTRL_D0 + pRenDevInfo->index;
                                    allocMod_INPUTCTRL =
                                        AUDIO_RM_AllocModule (ADEC_MOD_TYPE_INPUTCTRL,
                                        ADEC_CORE_DSP0, allocMod_INPUTCTRL);
                                }
                            }
                            else if ((_AUDIO_IsBlueToothOnOff (pRenInfo) == TRUE)
                                || (_AUDIO_IsDecDownmixOnOff (pRenInfo) == TRUE))
                            {
                                if (gbUseDsp1NewModule)
                                    allocMod_INPUTCTRL =
                                        AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_INPUTCTRL,
                                        ADEC_CORE_DSP1, "lipsync");
                                else
                                {
                                    allocMod_INPUTCTRL =
                                        ADEC_MODULE_INPUTCTRL_0 + pRenDevInfo->index;
                                    allocMod_INPUTCTRL =
                                        AUDIO_RM_AllocModule (ADEC_MOD_TYPE_INPUTCTRL,
                                        ADEC_CORE_DSP1, allocMod_INPUTCTRL);
                                }
                            }
                            else
                            {
                                if (gbUseDsp0NewModule)
                                    allocMod_INPUTCTRL =
                                        AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_INPUTCTRL,
                                        ADEC_CORE_DSP0, "lipsync");
                                else
                                {
                                    allocMod_INPUTCTRL =
                                        ADEC_MODULE_INPUTCTRL_D0 + pRenDevInfo->index;
                                    allocMod_INPUTCTRL =
                                        AUDIO_RM_AllocModule (ADEC_MOD_TYPE_INPUTCTRL,
                                        ADEC_CORE_DSP0, allocMod_INPUTCTRL);
                                }
                            }
                        }
                    }
                    else
                    {
                        if (gbUseDsp0NewModule)
                            allocMod_INPUTCTRL =
                                AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_INPUTCTRL, ADEC_CORE_DSP0,
                                "lipsync");
                        else
                        {
                            allocMod_INPUTCTRL = ADEC_MODULE_INPUTCTRL_D0 + pRenDevInfo->index;
                            allocMod_INPUTCTRL =
                                AUDIO_RM_AllocModule (ADEC_MOD_TYPE_INPUTCTRL, ADEC_CORE_DSP0,
                                allocMod_INPUTCTRL);
                        }
                    }
                }
            }
            else
            {
                if (gbUseDsp1NewModule)
                    allocMod_INPUTCTRL =
                        AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_INPUTCTRL, ADEC_CORE_DSP1,
                        "lipsync");
                else
                {
                    allocMod_INPUTCTRL = ADEC_MODULE_INPUTCTRL_0 + pRenDevInfo->index;
                    allocMod_INPUTCTRL =
                        AUDIO_RM_AllocModule (ADEC_MOD_TYPE_INPUTCTRL, ADEC_CORE_DSP1,
                        allocMod_INPUTCTRL);
                }
            }
            retVal =
                AUDIO_CM_InsertModuleLast (pRenInfo->alloc_dev, allocMod_INPUTCTRL,
                AUD_BUFFER_TYPE_NONE);
        }
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", retVal);
            return ADEC_MODULE_NOT_DEF;
        }
    }

    if (pRenDevInfo->devType == LX_AUD_DEV_TYPE_ESREN)
    {
        setLipsyncDataType.datatype = LIPSYNC_DATATYPE_ES;
        AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_DATATYPE, allocMod_INPUTCTRL,
            sizeof (LipsyncCmdSetDatatype), &setLipsyncDataType);

        setProtectMode.over_protect = LIPSYNC_ENABLE_OVERFLOW_PROTECTION;
        AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_PROTECTION, allocMod_INPUTCTRL,
            sizeof (LipsyncCmdSetProtectMode), &setProtectMode);
    }
    else
    {
        InputctrlCmdSetAutoTest setAutoTest;

        setAutoTest.test_mode = (unsigned int) gAutoDisconDetectMode;
        AUDIO_IMC_SendCmdParam (INPUTCTRL_CMD_SET_AUTOTEST,
            allocMod_INPUTCTRL, sizeof (InputctrlCmdSetAutoTest), &setAutoTest);

        setLipsyncDataType.datatype = LIPSYNC_DATATYPE_PCM;
        AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_DATATYPE, allocMod_INPUTCTRL,
            sizeof (LipsyncCmdSetDatatype), &setLipsyncDataType);

        // initialize ease volume
        setGainWithType.LeftGain = setGainWithType.RightGain = AUD_REN_GAIN_0DB;
        setGainWithType.GainEnable = TRUE;
        setGainWithType.FadeEnable = TRUE;
        setGainWithType.Type = LX_AUD_EASE_LINEAR;
        setGainWithType.FadeTime_In_ms = 0;
        AUDIO_IMC_SendCmdParam (INPUTCTRL_CMD_SET_GAIN_WITH_TYPE,
            allocMod_INPUTCTRL, sizeof (InputctrlCmdSetGainWithType), &setGainWithType);
    }

    return allocMod_INPUTCTRL;
}

static ADEC_MODULE_ID _AUDIO_SetRendererParam_GAIN (struct aud_renderer_info *pRenInfo,
    AUD_DEV_INFO_T * pRenDevInfo, ADEC_MODULE_ID allocMod_INPUTCTRL)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID allocMod_GAIN = ADEC_MODULE_NOT_DEF;

    if (gbUseNewModule && AUDIO_RM_GetModuleCore (allocMod_INPUTCTRL) == ADEC_CORE_DSP0)
    {
        allocMod_GAIN = AUDIO_RM_FindModuleType (pRenDevInfo, ADEC_MOD_TYPE_GAIN);
        if (allocMod_GAIN == ADEC_MODULE_NOT_DEF)
        {
            allocMod_GAIN = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_GAIN, ADEC_CORE_DSP0, "gain");
            if (allocMod_GAIN == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", ADEC_MOD_TYPE_GAIN);
                return RET_ERROR;
            }
        }

        retVal =
            AUDIO_CM_InsertModuleLast (pRenInfo->alloc_dev, allocMod_GAIN, AUD_BUFFER_TYPE_NONE);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", retVal);
            return ADEC_MODULE_NOT_DEF;
        }
        par_info ("Connect gain to lipsync.\n");
    }
    return allocMod_GAIN;
}

SINT32 _AUDIO_SetRendererParam_PCM (struct aud_renderer_info * pRenInfo,
    AUD_DEV_INFO_T * pRenDevInfo)
{
    SINT32 retVal = RET_OK;

    ADEC_MODULE_ID allocMod_SRC = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_SOLA = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocLastMod = ADEC_MODULE_NOT_DEF;
    LX_AUD_RENDER_PARAM_T *pRenParam = &(pRenInfo->renderParam);

    allocMod_SRC = _AUDIO_SetRendererParam_PCMCVT (pRenInfo, pRenDevInfo);
    if (allocMod_SRC == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("_AUDIO_SetRendererParam_PCMCVT(%d) failed!!!\n", ADEC_MOD_TYPE_PCMCVT);
        return RET_ERROR;
    }

    if (pRenParam->bSetTrickMode == TRUE)
    {
        allocMod_SOLA = AUDIO_RM_FindModuleType (pRenDevInfo, ADEC_MOD_TYPE_SOLA);
        if (allocMod_SOLA == ADEC_MODULE_NOT_DEF)
        {
            if (gbUseNewModule)
            {
                ADEC_CORE_TYPE coreType;
                coreType = AUDIO_RM_GetModuleCore (allocMod_SRC);
                if ((coreType == ADEC_CORE_DSP0 && gbUseDsp0NewModule)
                    || (coreType == ADEC_CORE_DSP1 && gbUseDsp1NewModule))
                    retVal =
                        _AUDIO_InsertNamedModuleLastRender (pRenInfo, ADEC_MOD_TYPE_SOLA, "sola");
                else
                    retVal =
                        _AUDIO_InsertModuleLastRender (pRenInfo, ADEC_MOD_TYPE_SOLA,
                        ADEC_MODULE_NOT_DEF);
            }
            else
                retVal =
                    _AUDIO_InsertModuleLastRender (pRenInfo, ADEC_MOD_TYPE_SOLA,
                    ADEC_MODULE_NOT_DEF);

            if (retVal < RET_OK)
            {
                AUD_KDRV_ERROR ("_AUDIO_InsertModuleLastRender(%d) failed!!!\n", retVal);
                return RET_ERROR;
            }
        }
    }

    allocMod_INPUTCTRL = _AUDIO_SetRendererParam_INPUTCTRL (pRenInfo, pRenDevInfo);
    if (allocMod_INPUTCTRL == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("_AUDIO_SetRendererParam_INPUTCTRL(%d) failed!!!\n", allocMod_INPUTCTRL);
        return RET_ERROR;
    }

    if (gbUseNewModule &&
        !gbUseDsp1NewModule &&
        AUDIO_RM_GetManagerModule (allocMod_INPUTCTRL) == ADEC_MODULE_MAN_DSP0)
    {
        ADEC_MODULE_ID allocMod_GAIN =
            _AUDIO_SetRendererParam_GAIN (pRenInfo, pRenDevInfo, allocMod_INPUTCTRL);
        if (allocMod_GAIN == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("_AUDIO_SetRendererParam_GAIN(%d) failed!!!\n", allocMod_GAIN);
            return RET_ERROR;
        }
    }

    allocLastMod = AUDIO_CM_FindTailModule (pRenDevInfo);
    if (allocLastMod == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_FindTailModule(%d) failed!!!\n", pRenDevInfo->dev);
        return RET_ERROR;
    }

    _AUDIO_SetRendererParam_ConnectIndexOutput (allocLastMod);

    if (_AUDIO_IsMS12Codec (pRenInfo->decCodecType) == TRUE)
    {
        PcmcvtCmdEnableBypass enablePcmcvtBypass;

        enablePcmcvtBypass.enable_bypass = TRUE;
        enablePcmcvtBypass.acmod = pRenInfo->decChannelMode;
        AUDIO_IMC_SendCmdParam (PCMCVT_CMD_ENABLE_BYPASS, allocMod_SRC,
            sizeof (PcmcvtCmdEnableBypass), &enablePcmcvtBypass);
    }

    pRenDevInfo->devOutType = LX_AUD_DEV_OUT_PCM;

    return RET_OK;
}

void _AUDIO_SetRendererAfterLip (ADEC_MODULE_ID allocMod_INPUTCTRL, UINT32 numOfChannel)
{
    if (!gbUseNewModule)
    {
        LipsyncCmdSetBufAfterLip setLipBufAfterLip;
        UINT32 countOfModules = 0;

        setLipBufAfterLip.module_list[countOfModules].module_id = gModADMixer;
        setLipBufAfterLip.module_list[countOfModules].module_port = MOD_OUT_PORT (0);
        setLipBufAfterLip.module_list[countOfModules].channels = numOfChannel;
        countOfModules++;

        setLipBufAfterLip.module_list[countOfModules].module_id = gModSYSMixer;
        setLipBufAfterLip.module_list[countOfModules].module_port = MOD_OUT_PORT (0);
        setLipBufAfterLip.module_list[countOfModules].channels = numOfChannel;
        countOfModules++;

        setLipBufAfterLip.module_list[countOfModules].module_id = gModPcmRen;
        setLipBufAfterLip.module_list[countOfModules].module_port = MOD_OUT_PORT (0);
        setLipBufAfterLip.module_list[countOfModules].channels = 2;
        countOfModules++;

        setLipBufAfterLip.num_of_modules = countOfModules;
        AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_BUFAFTERLIP, allocMod_INPUTCTRL,
            sizeof (LipsyncCmdSetBufAfterLip), &setLipBufAfterLip);
    }

    return;
}

/**
 * Sets Basetime Parameters for Clock.
 * Controls the AV Lipsync function.
 * @see
*/
SINT32 _AUDIO_SetBasetime (struct aud_renderer_info * info,
    LX_AUD_RENDER_PARAM_BASETIME_T * pParamBasetime)
{
    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    LipsyncCmdSetBase basetime;

    if (pParamBasetime == NULL)
    {
        AUD_KDRV_ERROR ("pParamBasetime is NULL\n");
        return RET_ERROR;
    }

    allocMod_INPUTCTRL = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
    if (allocMod_INPUTCTRL == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_FindModuleType[%d.%d] failed \n", alloc_dev->dev,
            ADEC_MOD_TYPE_INPUTCTRL);
        return RET_ERROR;
    }

    basetime.clockbase = (UINT32) (pParamBasetime->ui64ClockBaseTime & TIMESTAMP_MASK);
    basetime.streambase = (UINT32) (pParamBasetime->ui64StreamBaseTime & TIMESTAMP_MASK);

    // Change timestamp mask for NO PCR Mode
    if ((info->renderClockType == LX_AUD_RENDER_CLK_TYPE_NO_PCR)
        || (info->renderClockType == LX_AUD_RENDER_CLK_TYPE_MASTER))
    {
        basetime.clockbase = (UINT32) (pParamBasetime->ui64ClockBaseTime & TIMESTAMP_MASK_NO_PCR);
        basetime.streambase = (UINT32) (pParamBasetime->ui64StreamBaseTime & TIMESTAMP_MASK_NO_PCR);
        AUD_KDRV_NOTI ("Set Basetime(%d) : Bst(%10d), Bct(%10d)\n", alloc_dev->dev,
            basetime.streambase, basetime.clockbase);
    }

    AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_BASE, allocMod_INPUTCTRL, sizeof (LipsyncCmdSetBase),
        &basetime);

    info->renderBasetime.ui64ClockBaseTime = basetime.clockbase;
    info->renderBasetime.ui64StreamBaseTime = basetime.streambase;

    AUD_KDRV_PRINT ("basetime - stream(%10d), clock(%10d)\n", basetime.streambase,
        basetime.clockbase);

    return RET_OK;
}

SINT32 AUDIO_SetBasetime (struct aud_renderer_info * info,
    LX_AUD_RENDER_PARAM_BASETIME_T * pParamBasetime)
{
    SINT32 retVal = RET_OK;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    retVal = _AUDIO_SetBasetime (info, pParamBasetime);
    AUD_REN_UNLOCK ();

    return retVal;
}

SINT32 _AUDIO_SetEaseVolume (struct aud_renderer_info * info, UINT32 volume, UINT32 duration,
    LX_AUD_EASE_TYPE_T easeType)
{
    ADEC_MODULE_ID inputCtrlModule;

    if (gbUseNewModule)
    {
        ADEC_MODULE_ID modGain = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_GAIN);
        if (modGain != ADEC_MODULE_NOT_DEF)
        {
            par_info ("ease Volume:%d duration:%d type:%d\n", volume, duration, easeType);
            AUDIO_IMC_SetParam (modGain, "target-gain=%d\\fadetime-ms=%d\\fade-type=%d",
                volume, duration, easeType - 1);
        }
    }

    inputCtrlModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
    if (inputCtrlModule != ADEC_MODULE_NOT_DEF)
    {
        InputctrlCmdSetGainWithType setGainWithType;

        setGainWithType.LeftGain = setGainWithType.RightGain = volume;
        setGainWithType.GainEnable = TRUE;
        setGainWithType.FadeEnable = TRUE;
        setGainWithType.Type = easeType;
        setGainWithType.FadeTime_In_ms = duration;
        AUDIO_IMC_SendCmdParam (INPUTCTRL_CMD_SET_GAIN_WITH_TYPE,
            inputCtrlModule, sizeof (InputctrlCmdSetGainWithType), &setGainWithType);
    }

    AUD_KDRV_PRINT ("vol %x \n", volume);

    return RET_OK;
}

/**
 * Set ease volume for Netflix fade volume control.
 * Controls the volume function.
 * @see
*/
SINT32 AUDIO_SetEaseVolume (struct aud_renderer_info * info, UINT32 volume, UINT32 duration,
    LX_AUD_EASE_TYPE_T easeType)
{
    SINT32 retVal = RET_OK;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    retVal = _AUDIO_SetEaseVolume (info, volume, duration, easeType);
    AUD_REN_UNLOCK ();

    return RET_OK;
}

SINT32 _AUDIO_GetEaseVolume (struct aud_renderer_info * info, UINT32 * pEaseVolume)
{
    if (info->alloc_dev == NULL)
    {
        return RET_OK;
    }

    if (pEaseVolume == NULL)
    {
        AUD_KDRV_ERROR ("pEaseVolume is NULL !!!\n");
        return RET_ERROR;
    }

    if (gbUseNewModule && gbUseDsp0NewModule)
    {
        ADEC_MODULE_ID modGain = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_GAIN);
        if (modGain != ADEC_MODULE_NOT_DEF)
        {
            int ret, ease_volume = 0;
            ret = AUDIO_IMC_GetProperty (modGain, "final-gain", &ease_volume);
            if (ret < 0)
            {
                par_error ("error in getParam from gain (ret:%d)\n", ret);
                ease_volume = 0;
            }
            par_info ("ease Volume:%d\n", ease_volume);
            *pEaseVolume = ease_volume;
        }
    }
    else
    {
        //Get a Ease Volume
        if (info->alloc_dev->index == 0)
            *pEaseVolume = AUDIO_ReadReg (LX_AUD_REG_INPUTCTRL0_GAIN);
        else if (info->alloc_dev->index == 1)
            *pEaseVolume = AUDIO_ReadReg (LX_AUD_REG_INPUTCTRL1_GAIN);
        else if (info->alloc_dev->index == 2)
            *pEaseVolume = AUDIO_ReadReg (LX_AUD_REG_INPUTCTRL2_GAIN);
        else
            *pEaseVolume = AUDIO_ReadReg (LX_AUD_REG_INPUTCTRL3_GAIN);
    }

    AUD_KDRV_PRINT ("Device(%x) easeVolume(0x%X)\n", info->alloc_dev->dev, *pEaseVolume);

    return RET_OK;
}

SINT32 AUDIO_GetEaseVolume (struct aud_renderer_info * info, UINT32 * pEaseVolume)
{
    SINT32 ret = RET_OK;

    AUD_REN_LOCK ();
    ret = _AUDIO_GetEaseVolume (info, pEaseVolume);
    AUD_REN_UNLOCK ();

    return ret;
}

/**
 * Sets volume for input control.
 * Controls the volume function.
 * @see
*/
SINT32 AUDIO_SetInputCtrlVolume (struct aud_renderer_info * info, UINT32 volume)
{
    SINT32 retVal = RET_OK;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    retVal = _AUDIO_SetInputCtrlVolume (info, volume);
    AUD_REN_UNLOCK ();

    return retVal;
}

/**
 * Sets volume with dB for input control.
 * Controls the volume function.
 * @see
*/
SINT32 AUDIO_SetInputCtrlVolumeWithDb (struct aud_renderer_info * info, UINT32 volume,
    SINT32 dbVolume)
{
    SINT32 retVal = RET_OK;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    retVal = _AUDIO_SetInputCtrlVolume (info, volume);
    AUD_REN_UNLOCK ();

    return retVal;
}

/**
 * Sets mute for input control.
 * Controls the mute function.
 * @see
*/
SINT32 AUDIO_SetInputCtrlMute (struct aud_renderer_info * info, UINT32 mute)
{
    SINT32 retVal = RET_OK;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }
    retVal = _AUDIO_SetInputCtrlMute (info, mute);
    AUD_REN_UNLOCK ();

    return retVal;
}

/**
 * Sets delay for input control.
 * Controls the delay function.
 * @see
*/
SINT32 AUDIO_SetInputCtrlDelay (struct aud_renderer_info * info, UINT32 delay)
{
    SINT32 retVal = RET_OK;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    retVal = _AUDIO_SetInputCtrlDelay (info, delay);
    AUD_REN_UNLOCK ();

    return retVal;
}

/**
 * Sets the AV Lipsync mechanism.
 * Controls the lipsync function manually.
 * @see
*/
SINT32 _AUDIO_SetLipsync (struct aud_renderer_info * info,
    LX_AUD_RENDER_PARAM_LIPSYNC_T * pParamLipsync)
{
    LipsyncCmdSetBound setLipsyncBound;
    LipsyncCmdSetFs setEsLipsyncFs;

    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
    LX_AUD_RENDER_PARAM_T *pRenParam = NULL;
    LX_AUD_RENDER_PARAM_LIPSYNC_T *pRenLipsync = NULL;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    if (pParamLipsync == NULL)
    {
        AUD_KDRV_ERROR ("pParamLipsync is NULL\n");
        return RET_ERROR;
    }

    pRenParam = &info->renderParam;
    pRenLipsync = &info->renderLipsync;

    allocMod_INPUTCTRL = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
    if (allocMod_INPUTCTRL == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_FindModuleType[%d] failed \n", ADEC_MOD_TYPE_INPUTCTRL);
        return RET_ERROR;
    }

    setLipsyncBound.ubound = pParamLipsync->ui32Ubound;
    setLipsyncBound.lbound = pParamLipsync->ui32Lbound;
    setLipsyncBound.offset = pParamLipsync->ui32Offset;
    setLipsyncBound.freerunubound = pParamLipsync->ui32Freerunubound;
    setLipsyncBound.freerunlbound = pParamLipsync->ui32Freerunlbound;
    AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_BOUND, allocMod_INPUTCTRL, sizeof (LipsyncCmdSetBound),
        &setLipsyncBound);

    /* If lipsync type is ES, set a sampling frequency seeting to compute delay */
    if (pRenParam->lipsyncType == LX_AUD_RENDER_LIPSYNC_ES)
    {
        struct aud_decoder_info *pDecInfo;

        pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (alloc_dev->index);
        if (pDecInfo == NULL)
        {
            AUD_KDRV_ERROR ("GetDecoderInfoIndex[%d]\n", alloc_dev->index);
            return RET_ERROR;
        }

        /* Set a default value */
        if (KDRV_AUDIO_GetDecoderSpdifBypass (alloc_dev->index))
        {
            if (pDecInfo->decParamExt.param[2] != LX_AUD_SAMPLING_FREQ_NONE)
                setEsLipsyncFs.Fs = pDecInfo->decParamExt.param[2];
            else
                setEsLipsyncFs.Fs = pDecInfo->decodedInfo.samplingFreq * OVERCLOCK_SUPPORT_DDP;
        }
        else
        {
            if (pRenParam->samplingFreq != LX_AUD_SAMPLING_FREQ_NONE)
                setEsLipsyncFs.Fs = pRenParam->samplingFreq;
            else
                setEsLipsyncFs.Fs = LX_AUD_SAMPLING_FREQ_48_KHZ;
        }

        AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_FS, allocMod_INPUTCTRL, sizeof (LipsyncCmdSetFs),
            &setEsLipsyncFs);
    }

    // save lipsync param
    pRenLipsync->ui32Ubound = pParamLipsync->ui32Ubound;
    pRenLipsync->ui32Lbound = pParamLipsync->ui32Lbound;
    pRenLipsync->ui32Offset = pParamLipsync->ui32Offset;
    pRenLipsync->ui32Freerunubound = pParamLipsync->ui32Freerunubound;
    pRenLipsync->ui32Freerunlbound = pParamLipsync->ui32Freerunlbound;

    return RET_OK;
}

SINT32 AUDIO_SetLipsync (struct aud_renderer_info * info,
    LX_AUD_RENDER_PARAM_LIPSYNC_T * pParamLipsync)
{
    SINT32 retVal = RET_OK;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    retVal = _AUDIO_SetLipsync (info, pParamLipsync);
    AUD_REN_UNLOCK ();

    return retVal;
}

/**
 * Get the AV Lipsync On Off.
 * @see
*/
SINT32 AUDIO_GetLipsyncOnOff (AUD_DEV_INFO_T * alloc_dev, BOOLEAN * pLipsyncOnOff)
{
    struct aud_renderer_info *info;

    info = _AUDIO_GetRendererInfo (alloc_dev);
    if (!info)
    {
        par_error ("no renderer info.\n");
        return RET_OK;
    }

    *pLipsyncOnOff = info->bLipsyncOnOff;

    return RET_OK;
}

/**
 * Sets the AV Lipsync mechanism.
 * Controls the lipsync function manually.
 * @see
*/
SINT32 _AUDIO_EnableLipsync (struct aud_renderer_info * info, UINT32 bOnOff)
{
#ifndef _AUDIO_FPGA_TEST
    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
    LipsyncCmdSetOnoff setLipsyncOnOff = { 0, };
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    allocMod_INPUTCTRL = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
    if (allocMod_INPUTCTRL != ADEC_MODULE_NOT_DEF)
    {
        setLipsyncOnOff.onoff = bOnOff;
        AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_ONOFF, allocMod_INPUTCTRL,
            sizeof (LipsyncCmdSetOnoff), &setLipsyncOnOff);
    }
    info->bLipsyncOnOff = bOnOff;

    AUD_KDRV_PRINT ("AUDIO_EnableLipsync(%s)\n", (bOnOff == TRUE ? "On" : "Off"));
#endif
    return RET_OK;
}

SINT32 AUDIO_EnableLipsync (struct aud_renderer_info * info, UINT32 bOnOff)
{
    SINT32 retVal = 0;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    retVal = _AUDIO_EnableLipsync (info, bOnOff);
    AUD_REN_UNLOCK ();

    return retVal;
}

/**
 * Sets Clock Type Parameters for lipcync.
 * Controls the AV Lipsync function.
 * @see
*/
SINT32 _AUDIO_SetClockType (struct aud_renderer_info * info, LX_AUD_RENDER_CLK_TYPE_T clockType)
{
    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
    LipsyncCmdSetclocktype setLipsyncClockType;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    allocMod_INPUTCTRL = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
    if (allocMod_INPUTCTRL == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_FindModuleType[%d] failed \n", ADEC_MOD_TYPE_INPUTCTRL);
        return RET_ERROR;
    }

    setLipsyncClockType.clocktype = clockType;
    AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_CLOCKTYPE, allocMod_INPUTCTRL,
        sizeof (LipsyncCmdSetclocktype), &setLipsyncClockType);

    // Register Basetime
    if ((clockType == LX_AUD_RENDER_CLK_TYPE_NO_PCR)
        || (clockType == LX_AUD_RENDER_CLK_TYPE_MASTER))
    {
        if (IS_NEW_MODULE (allocMod_INPUTCTRL))
        {
            AUDIO_IMC_RegisterNamedEvent (alloc_dev, info,
                AUDIO_RenBasetimeCb, allocMod_INPUTCTRL, "adec_master_info", IMC_ACTION_REPEAT);
        }
        else
        {
            AUDIO_IMC_RegisterEvent (alloc_dev, info, AUDIO_RenBasetimeCb, allocMod_INPUTCTRL,
                LIPSYNC_EVT_NOPCR_BASELINE, IMC_ACTION_REPEAT, 1);
        }
    }

    info->renderClockType = clockType;

    AUD_KDRV_PRINT ("Dev %x, clocktype %d\n", alloc_dev->dev, clockType);

    return RET_OK;
}

SINT32 AUDIO_SetClockType (struct aud_renderer_info * info, LX_AUD_RENDER_CLK_TYPE_T clockType)
{
    SINT32 retVal = RET_OK;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    retVal = _AUDIO_SetClockType (info, clockType);
    AUD_REN_UNLOCK ();

    return retVal;
}

static SINT32 _AUDIO_SetLipsyncConfig (struct aud_renderer_info *info,
    LX_AUD_RENDER_CONFIG_LIPSYNC_T * pConfigLipsync)
{
    LX_AUD_RENDER_PARAM_LIPSYNC_T paramLipsync;

    if (pConfigLipsync == NULL)
    {
        AUD_KDRV_ERROR ("pConfigLipsync is NULL\n");
        return RET_ERROR;
    }

    if (_AUDIO_SetClockType (info, pConfigLipsync->clockType) != RET_OK)
        return RET_ERROR;

    paramLipsync.ui32Lbound = pConfigLipsync->ui32Lbound;
    paramLipsync.ui32Ubound = pConfigLipsync->ui32Ubound;
    paramLipsync.ui32Offset = pConfigLipsync->ui32Offset;
    paramLipsync.ui32Freerunlbound = pConfigLipsync->ui32Freerunlbound;
    paramLipsync.ui32Freerunubound = pConfigLipsync->ui32Freerunubound;

    if (_AUDIO_SetLipsync (info, &paramLipsync) != RET_OK)
        return RET_ERROR;

    if (_AUDIO_EnableLipsync (info, pConfigLipsync->ui32OnOff) != RET_OK)
        return RET_ERROR;

    return RET_OK;
}

SINT32 AUDIO_SetLipsyncConfig (struct aud_renderer_info * info,
    LX_AUD_RENDER_CONFIG_LIPSYNC_T * pConfigLipsync)
{
    SINT32 retVal = RET_OK;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    retVal = _AUDIO_SetLipsyncConfig (info, pConfigLipsync);
    AUD_REN_UNLOCK ();

    return retVal;
}

/**
 * Sets Codec Parameters for Renderer.
 * Controls the Renderer Codec Param function.
 * @see
*/
SINT32 _AUDIO_SetRendererParam (struct aud_renderer_info * info,
    LX_AUD_RENDER_PARAM_T * pParamCodec)
{
    SINT32 retVal = 0;
    LX_AUD_RENDER_PARAM_T *pRenParam = NULL;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    pRenParam = &(info->renderParam);

    /* Copy a renderer param to global variable. */
    if (pRenParam != pParamCodec)
        memcpy (pRenParam, pParamCodec, sizeof (*pRenParam));

    if (pRenParam->lipsyncType == LX_AUD_RENDER_LIPSYNC_ES)
    {
        retVal = _AUDIO_SetRendererParam_ES (info, alloc_dev);

        if (alloc_dev->index < DEV_DEC_NUM)
        {
            _AUDIO_SetInputCtrlMute (info,
                _gInputCtrlInfo[alloc_dev->index + MAX_DEV_INDEX].ui32InputCtrlMute);
            _AUDIO_SetInputCtrlDelay (info,
                _gInputCtrlInfo[alloc_dev->index + MAX_DEV_INDEX].ui32InputCtrlDelay);
        }
    }

    AUD_KDRV_PRINT ("Dev %x, InFs %d, InBs %d\n", alloc_dev->dev, pParamCodec->samplingFreq,
        pParamCodec->ui32BitPerSample);

    return retVal;
}

SINT32 AUDIO_SetRendererParam (struct aud_renderer_info * info, LX_AUD_RENDER_PARAM_T * pParamCodec)
{
    SINT32 retVal = 0;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    retVal = _AUDIO_SetRendererParam (info, pParamCodec);
    AUD_REN_UNLOCK ();

    return retVal;
}

SINT32 AUDIO_GetRenderedStatus (struct aud_renderer_info * info,
    LX_AUD_RENDERED_STATUS_T * pRenderedStatus)
{
    ADEC_BUF_T *pWriterStruct = NULL;
    LX_AUD_RENDERED_STATUS_T *pRenderStatus = NULL;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    // get buffer
    pWriterStruct = _AUDIO_GetRendererMonitorStructure (info, alloc_dev);
    if (pWriterStruct == NULL)
    {
        AUD_KDRV_DEBUG ("_AUDIO_GetRendererWriteStructure(%d) failed !!!\n", alloc_dev->dev);
        AUD_REN_UNLOCK ();
        return RET_ERROR;
    }

    //Get a buffer info. from buffer interface
    pRenderStatus = &info->renderStatus;

    pRenderStatus->ui32MaxMemSize = pWriterStruct->get_max_size (pWriterStruct);
    pRenderStatus->ui32FreeMemSize = pWriterStruct->get_free_size (pWriterStruct);
    pRenderStatus->ui32MaxAuiSize = pWriterStruct->get_max_au (pWriterStruct);
    pRenderStatus->ui32FreeAuiSize =
        pWriterStruct->get_max_au (pWriterStruct) - pWriterStruct->get_au_cnt (pWriterStruct) - 1;

    memcpy (pRenderedStatus, pRenderStatus, sizeof (LX_AUD_RENDERED_STATUS_T));

    AUD_KDRV_PRINT ("AUDIO_GetRenderedStatus()\n");
    AUD_REN_UNLOCK ();

    return RET_OK;
}

SINT32 AUDIO_GetUnlockedRenderedStatus (struct aud_renderer_info * info,
    LX_AUD_RENDERED_STATUS_T * pRenderedStatus)
{
    ADEC_BUF_T *pWriterStruct = NULL;
    LX_AUD_RENDERED_STATUS_T *pRenderStatus = NULL;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    if (info->alloc_dev == NULL)
    {
        return RET_OK;
    }

    // get buffer
    pWriterStruct = _AUDIO_GetRendererMonitorStructure (info, alloc_dev);
    if (pWriterStruct == NULL)
    {
        AUD_KDRV_DEBUG ("_AUDIO_GetRendererWriteStructure(%d) failed !!!\n", alloc_dev->dev);
        return RET_ERROR;
    }

    //Get a buffer info. from buffer interface
    pRenderStatus = &info->renderStatus;

    pRenderStatus->ui32MaxMemSize = pWriterStruct->get_max_size (pWriterStruct);
    pRenderStatus->ui32FreeMemSize = pWriterStruct->get_free_size (pWriterStruct);
    pRenderStatus->ui32MaxAuiSize = pWriterStruct->get_max_au (pWriterStruct);
    pRenderStatus->ui32FreeAuiSize =
        pWriterStruct->get_max_au (pWriterStruct) - pWriterStruct->get_au_cnt (pWriterStruct) - 1;

    memcpy (pRenderedStatus, pRenderStatus, sizeof (LX_AUD_RENDERED_STATUS_T));

    AUD_KDRV_PRINT ("AUDIO_GetUnlockedRenderedStatus()\n");

    return RET_OK;
}

/**
 * Sets parameters for RTS.
 * Controls RTS module.
 * @see
*/
SINT32 AUDIO_SetRTSParam (struct aud_renderer_info * info, LX_AUD_RENDER_RTS_PARAM_T * pRTSParam)
{
    LX_AUD_RENDER_RTS_PARAM_T *pRenRtsParam = NULL;

    pRenRtsParam = &info->rtsParam;

    // save the setting of RTS module
    pRenRtsParam->bRTSOnOff = pRTSParam->bRTSOnOff;
    pRenRtsParam->opMode = pRTSParam->opMode;
    pRenRtsParam->upperThreshold = pRTSParam->upperThreshold;
    pRenRtsParam->recoverUpper = pRTSParam->recoverUpper;
    pRenRtsParam->lowerThreshold = pRTSParam->lowerThreshold;
    pRenRtsParam->recoverLower = pRTSParam->recoverLower;
    pRenRtsParam->skippingThreshold = pRTSParam->skippingThreshold;
    pRenRtsParam->recoverSkipping = pRTSParam->recoverSkipping;
    pRenRtsParam->fastFreq = pRTSParam->fastFreq;
    pRenRtsParam->normalFreq = pRTSParam->normalFreq;
    pRenRtsParam->slowFreq = pRTSParam->slowFreq;
    pRenRtsParam->mixFadeLen = pRTSParam->mixFadeLen;
    pRenRtsParam->mixWaitLen = pRTSParam->mixWaitLen;
    pRenRtsParam->buffering_level = pRTSParam->buffering_level;
    pRenRtsParam->priority = pRTSParam->priority;

    AUD_KDRV_PRINT
        ("Set RTS: On/Off(%s), opMode(%u) upThres(%u), recoverU(%u), lowThres(%u), recoverL(%u), skipThres(%u), recoverS(%u), fast(%u), normal(%u), slow(%u), fadeLen(%u), waitLen(%u), buffering-level(%u) priority(%u)\n",
        pRTSParam->bRTSOnOff == TRUE ? "On" : "Off", pRTSParam->opMode,
        pRTSParam->upperThreshold, pRTSParam->recoverUpper,
        pRTSParam->lowerThreshold, pRTSParam->recoverLower,
        pRTSParam->skippingThreshold, pRTSParam->recoverSkipping,
        pRTSParam->fastFreq, pRTSParam->normalFreq, pRTSParam->slowFreq, pRTSParam->mixFadeLen,
        pRTSParam->mixWaitLen, pRTSParam->buffering_level, pRTSParam->priority);

    return RET_OK;
}

/**
 * Sets the Audio Trick Play mechanism.
 * Controls the Renderer Play Speed.
 * @see
*/
SINT32 _AUDIO_SetTrickPlayMode (struct aud_renderer_info * info, UINT32 trickSpeed)
{
    ADEC_MODULE_ID solaModule;
    ADEC_MODULE_ID lipModule;
    UINT32 inSample = 0;
    SolaCmdSetRate solaParam = { 0, };
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    solaParam.OutSample = 1000;

    // trick speed adjust ex) 2x: InSample = 2000
    if (trickSpeed > 2000 || trickSpeed <= 0)
    {
        solaParam.InSample = 1000;
    }
    else if (trickSpeed < LX_AUD_TRICK_MAX)
    {
        // backward compatability code for HAL_AUDIO
        switch (trickSpeed)
        {
            case LX_AUD_TRICK_PAUSE:
            case LX_AUD_TRICK_NORMAL_PLAY:
            case LX_AUD_TRICK_ONEFRAME_DECODE:
                inSample = 1000;
                break;
            case LX_AUD_TRICK_SLOW_MOTION_0P25X:
                inSample = 250;
                break;
            case LX_AUD_TRICK_SLOW_MOTION_0P50X:
                inSample = 500;
                break;
            case LX_AUD_TRICK_SLOW_MOTION_0P80X:
                inSample = 800;
                break;
            case LX_AUD_TRICK_FAST_FOWARD_1P20X:
                inSample = 1200;
                break;
            case LX_AUD_TRICK_FAST_FOWARD_1P50X:
                inSample = 1500;
                break;
            case LX_AUD_TRICK_FAST_FOWARD_2P00X:
                inSample = 2000;
                break;
            default:
                inSample = 1000;
                break;
        }
        solaParam.InSample = inSample;
    }
    else
    {
        solaParam.InSample = trickSpeed;
    }

    // Get SOLA module
    solaModule = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_SOLA);
    if (solaModule != ADEC_MODULE_NOT_DEF)
        AUDIO_IMC_SendCmdParam (SOLA_CMD_SET_RATE, solaModule, sizeof (SolaCmdSetRate), &solaParam);

    // Get LIP module
    lipModule = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
    if (lipModule != ADEC_MODULE_NOT_DEF)
    {
        LipsyncCmdSetRate lipRate;

        lipRate.in = solaParam.InSample;
        lipRate.out = solaParam.OutSample;
        AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_RATE, lipModule, sizeof (LipsyncCmdSetRate),
            &lipRate);

        // one frame decode checked & normal play speed
        if (info->trickSpeed == 0 && trickSpeed == 1000)
            AUDIO_IMC_SendCmd (ADEC_CMD_START, lipModule);
    }

    if (inSample != 0)
        info->trickSpeed = inSample;
    else
        info->trickSpeed = trickSpeed;

    AUD_KDRV_PRINT ("trickSpeed(%d) InSample(%d) OutSample(%d)\n", trickSpeed,
        solaParam.InSample, solaParam.OutSample);

    return RET_OK;
}

SINT32 AUDIO_SetTrickPlayMode (struct aud_renderer_info * info, UINT32 trickSpeed)
{
    SINT32 retVal = RET_OK;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    retVal = _AUDIO_SetTrickPlayMode (info, trickSpeed);
    AUD_REN_UNLOCK ();

    return retVal;
}

/**
 * Sets channel volume for input control.
 * Controls the volume function.
 * @see
*/
SINT32 AUDIO_SetChannelVolume (struct aud_renderer_info * info, LX_AUD_RENDER_CH_VOLUME_T * pChVol)
{
    ADEC_MODULE_ID inputCtrlModule = ADEC_MODULE_INPUTCTRL_0;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    inputCtrlModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
    if (inputCtrlModule != ADEC_MODULE_NOT_DEF)
    {
        InputctrlCmdSetChGain setInputCtrlChGain;

        setInputCtrlChGain.LeftGain = pChVol->ui32LeftVol;
        setInputCtrlChGain.RightGain = pChVol->ui32RightVol;
        AUDIO_IMC_SendCmdParam (INPUTCTRL_CMD_SET_CH_GAIN, inputCtrlModule,
            sizeof (InputctrlCmdSetChGain), &setInputCtrlChGain);
    }

    info->ui32LeftVolume = pChVol->ui32LeftVol;
    info->ui32RightVolume = pChVol->ui32RightVol;

    AUD_KDRV_PRINT ("left(%x), right(%x) \n", pChVol->ui32LeftVol, pChVol->ui32RightVol);
    AUD_REN_UNLOCK ();

    return RET_OK;
}

/**
 * Set nodelay mode.
 *
 * @param 	allocDev		[in] renderer device.
 * @param 	pParamNodelay	[in] nodelay param to set.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see
 */
SINT32 AUDIO_SetNodelayParam (struct aud_renderer_info * info,
    LX_AUD_RENDER_PARAM_NODELAY_T * pParamNodelay)
{
    LX_AUD_RENDER_PARAM_NODELAY_T *pRenNoDelay = NULL;

    pRenNoDelay = &info->renderNodelay;
    pRenNoDelay->ui32OnOff = pParamNodelay->ui32OnOff;
    pRenNoDelay->ui32UThreshold = pParamNodelay->ui32UThreshold;
    pRenNoDelay->ui32LThreshold = pParamNodelay->ui32LThreshold;

    return RET_OK;
}

/**
 * Set protection mode.
 *
 * @param      allocDev					[in] renderer device.
 * @param      onOff					[in] protection mode on/off.
 * @return     if succeeded - RET_OK, else - RET_ERROR.
 * @see
 */
SINT32 AUDIO_SetProtectMode (struct aud_renderer_info * info, UINT32 bOnOff)
{
    SINT32 retVal = RET_OK;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    retVal = _AUDIO_SetProtectMode (info, bOnOff);
    AUD_REN_UNLOCK ();

    return retVal;
}

/**
 * Set Mixer acmod
 *
 */
SINT32 AUDIO_SetMixerAcmod (struct aud_renderer_info * info, UINT32 * pAcmod)
{
    ADEC_MODULE_ID allocMod_ADMixer = gModADMixer;
    ADEC_MODULE_ID allocMod_SYSMixer = gModSYSMixer;
    ADEC_MODULE_ID allocMod_PCMRenderer = gModPcmRen;

    if (gbUseNewModule)
        return RET_OK;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    KDRV_AUDIO_UpdatePcmRenderingInfo (info->alloc_dev->index,
        info->renderParam.samplingFreq, info->decInputChannel, *pAcmod, info->decLfeEnable,
        info->decATMOS);

    info->decChannelMode = *pAcmod;

    AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, allocMod_PCMRenderer);
    AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, allocMod_SYSMixer);
    AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, allocMod_ADMixer);

    AUD_KDRV_PRINT ("AUDIO_SetMixerAcmod(%d)\n", *pAcmod);
    AUD_REN_UNLOCK ();

    return RET_OK;
}

int AUDIO_GetRtsQueueInfo (struct aud_renderer_info *info,
    LX_AUD_RENDER_RTS_QUEUE_INFO_T * pRtsQueueInfo)
{
    SINT32 ret = RET_OK;
    int queued_byte = 0;
    int queue_max_length = 0;
    int stride_shift = 0;
    ADEC_MODULE_ID modRts = ADEC_MODULE_NOT_DEF;

    AUD_REN_LOCK ();

    if (info->alloc_dev == NULL)
    {
        par_error ("no dev\n");
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    if (pRtsQueueInfo == NULL)
    {
        par_error ("pRtsQueuedByte is NULL !!!\n");
        AUD_REN_UNLOCK ();
        return -EINVAL;
    }

    modRts = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_RTS);
    if (modRts != ADEC_MODULE_NOT_DEF)
    {
        ret = AUDIO_IMC_GetProperty (modRts, "queued-byte", &queued_byte);
        if (ret < 0)
        {
            par_error ("error in getParam from rts (ret:%d)\n", ret);
            queued_byte = 0;
        }

        ret |= AUDIO_IMC_GetProperty (modRts, "max-length", &queue_max_length);
        if (ret < 0)
        {
            par_error ("error in getParam from rts (ret:%d)\n", ret);
            queue_max_length = 0;
        }

        ret |= AUDIO_IMC_GetProperty (modRts, "stride-shift", &stride_shift);
        if (ret < 0)
        {
            par_error ("error in getParam from rts (ret:%d)\n", ret);
            stride_shift = 0;
        }
        par_info ("RTS max-length :%d\n", queue_max_length);
        par_info ("RTS queued-byte :%d\n", queued_byte);
        par_info ("RTS stride-shift :%d\n", stride_shift);

        pRtsQueueInfo->ui32QueueMax = queue_max_length << stride_shift;
        pRtsQueueInfo->ui32QueuedByte = queued_byte;
    }

    par_info ("Device(%p) RTS Queue Max(0x%X)  QueuedByte(0x%X)\n", info->alloc_dev,
        pRtsQueueInfo->ui32QueueMax, pRtsQueueInfo->ui32QueuedByte);

    AUD_REN_UNLOCK ();

    return ret;
}

void AUDIO_GetLipSyncInfo (int index, LX_AUD_RENDER_LIPSYNC_INFO_T * pLipSyncInfo)
{
    SINT32 ret = RET_OK;
    struct aud_renderer_info *info;
    ADEC_MODULE_ID modLipSync = ADEC_MODULE_NOT_DEF;
    unsigned int debug_skip_count = 0;
    unsigned int debug_repeat_count = 0;
    unsigned int debug_discontinuity_count = 0;
    unsigned int debug_free_run_count = 0;

    AUD_REN_LOCK ();

    if (pLipSyncInfo == NULL)
    {
        par_error ("pLipSyncInfo is NULL !!!\n");
        AUD_REN_UNLOCK ();
        return;
    }

    info = _AUDIO_GetRendererInfoIndex (index);
    if (info == NULL)
    {
        par_error ("no dev(index = %d)\n", index);
        AUD_REN_UNLOCK ();
        return;
    }

    modLipSync = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
    if (modLipSync != ADEC_MODULE_NOT_DEF)
    {
        ret = AUDIO_IMC_GetProperty (modLipSync, "debug-skip-count", &debug_skip_count);
        if (ret < 0)
            par_error ("error in getParam from lipsync (ret:%d)\n", ret);

        ret |= AUDIO_IMC_GetProperty (modLipSync, "debug-repeat-count", &debug_repeat_count);
        if (ret < 0)
            par_error ("error in getParam from lipsync (ret:%d)\n", ret);

        ret |=
            AUDIO_IMC_GetProperty (modLipSync, "debug-discontinuity-count",
            &debug_discontinuity_count);
        if (ret < 0)
            par_error ("error in getParam from lipsync (ret:%d)\n", ret);

        ret |= AUDIO_IMC_GetProperty (modLipSync, "debug-free-run-count", &debug_free_run_count);
        if (ret < 0)
            par_error ("error in getParam from lipsync (ret:%d)\n", ret);

        par_info ("LipSync debug_skip_count :%d\n", debug_skip_count);
        par_info ("LipSync debug_repeat_count :%d\n", debug_repeat_count);
        par_info ("LipSync debug_discontinuity_count :%d\n", debug_discontinuity_count);
        par_info ("LipSync debug_free_run_count :%d\n", debug_free_run_count);

        pLipSyncInfo->ui32SkipCount = debug_skip_count;
        pLipSyncInfo->ui32RepeatCount = debug_repeat_count;
        pLipSyncInfo->ui32DiscontinuityCount = debug_discontinuity_count;
        pLipSyncInfo->ui32FreeRunCount = debug_free_run_count;
    }
    else
        par_error ("no module(index = %d, module = %d)\n", index, modLipSync);

    AUD_REN_UNLOCK ();
    return;
}

void AUDIO_GetFaderUnderflowInfo (int index, unsigned int *pUnderflowCount)
{
    SINT32 ret = RET_OK;
    ADEC_MODULE_ID modFader = ADEC_MODULE_NOT_DEF;

    AUD_REN_LOCK ();

    if (pUnderflowCount == NULL)
    {
        par_error ("pUnderflowCount is NULL !!!\n");
        AUD_REN_UNLOCK ();
        return;
    }

    if (index > MAX_IN_PORT)
    {
        par_error ("max input index(%d)is error !!!\n", index);
        AUD_REN_UNLOCK ();
        return;
    }

    if (index == _gMainAudioIndex)
        modFader = _gAudMixer1ConnectInfo[0].modFader;
    else
        modFader = _gAudMixer1ConnectInfo[1].modFader;

    if (modFader != ADEC_MODULE_NOT_DEF)
    {
        ret = AUDIO_IMC_GetProperty (modFader, "underflow-count", pUnderflowCount);
        if (ret < 0)
            par_error ("error in getParam from fader (ret:%d)\n", ret);

        par_info ("Fader underflow_count :%d\n", *pUnderflowCount);
    }
    else
        par_error ("no module(index = %d, module = %d)\n", index, modFader);

    AUD_REN_UNLOCK ();
    return;
}

SINT32 AUDIO_SetPcmMultiChannel (struct aud_renderer_info * info, UINT32 multi_ch)
{
    AUD_REN_LOCK ();

    if (info->alloc_dev == NULL)
    {
        par_error ("no dev\n");
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    info->bPcmMultiChannel = multi_ch;

    par_noti ("Set Pcm Multi Channel(devType %d, bPcmMultiChannel %d)\n", info->alloc_dev->devType,
        info->bPcmMultiChannel);

    AUD_REN_UNLOCK ();
}
