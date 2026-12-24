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



/** @file	audio_drv_decoder_Param.c
 *
 *  main driver implementation for  audio decoder device.
 *  audio decoder device will teach you how to make device driver with new platform.
 *
 *  author	wonchang.shin (wonchang.shin@lge.com)
 *  version	0.1
 *  date		2012.04.25
 *  note		Additional information.
 *
 *  @addtogroup lg1150_audio
 *	@{
 */

/*----------------------------------------------------------------------------------------
    File Inclusions
----------------------------------------------------------------------------------------*/
#include "audio_drv_hal.h"
#include "audio_drv_hal_mixedIP.h"

#include "audio_imc_func.h"
#include "hma_alloc.h"
#include "common/adec_media_type.h"
#include "buffer/adec_buf_helper.h"

#include "audio_drv_decoder.h"
#include "audio_drv_master.h"
#include "audio_drv_renderer.h"

/* define WMA and WMAPro codec parameters */
/****************************************************************
*	Format Tag
*****************************************************************
*	0x0160: WMA version1
*	0x0161:	WMA v7, v8, v9 (WMA version2)
*	0x0162:	WMA Professional (WMA version3)
*	0x0163:	WMA Lossless
****************************************************************/

/****************************************************************
*	DSI (Decoder Specific Info) of WMA
*****************************************************************
*	WMA1
*	size: 4 bytes
*	Samples Per Block(2bytes) + Encode Options(2bytes)
*****************************************************************
*	WMA2
*	size: 10 bytes
*	Samples Per Block(4bytes) + Encode Options(2bytes) + Super Block Align(4bytes)
*****************************************************************
*	WMA3 - WMA Pro(v10, Lossless)
*	size: 18 bytes
*	Samples Per Block(2bytes) + Channel Mask(4bytes) + Advanced Encode Options2(8bytes) + Encode Option(2bytes) + Advanced Encode Option(2bytes)
*	// Valid Bits Per Sample(2bytes) + Channel Mask(4bytes) + reserved1(4bytes) + reserved2(4bytes) + Encode Options(2bytes) + reserved3(2bytes)
****************************************************************/
#define LENGTH_OF_DSI_FOR_WMA1			4
#define LENGTH_OF_DSI_FOR_WMA2			10
#define LENGTH_OF_DSI_FOR_WMA3			18

#define WMA1_FORMAT_TAG					0x160
#define WMA2_FORMAT_TAG					0x161
#define WMAPRO_FORMAT_TAG				0x162
#define WMALOSSLESS_FORMAT_TAG			0x163

#define ADEC_READ16_LE(buf)				(buf)[0] | ((UINT16)(buf)[1]<<8)
#define ADEC_READ24_LE(buf)				(buf)[0] | ((UINT32)(buf)[1]<<8) | ((UINT32)(buf)[2]<<16)
#define ADEC_READ32_LE(buf)				(buf)[0] | ((UINT32)(buf)[1]<<8) | ((UINT32)(buf)[2]<<16) | ((UINT32)(buf)[3]<<24)
#define ADEC_READ64_LE(buf)				ADEC_READ32_LE((buf)) | ((UINT64)ADEC_READ32_LE(&(buf)[4]))<<32

#define ADEC_READ16_BE(buf)				((UINT16)(buf)[0]<<8) | (buf)[1]
#define ADEC_READ24_BE(buf)				((UINT32)(buf)[0]<<16) | ((UINT32)(buf)[1]<<8) | (buf)[2]
#define ADEC_READ32_BE(buf)				((UINT32)(buf)[0]<<24) | ((UINT32)(buf)[1]<<16) | ((UINT32)(buf)[2]<<8) | (buf)[3]
#define ADEC_READ64_BE(buf)				(((UINT64)ADEC_READ32_BE((buf)))<<32) | ADEC_READ32_BE(&(buf)[4])

/* define RA8 codec parameters */
#define MIN_LENGTH_OF_DSI_FOR_RA8		8
#define MIN_LENGTH_OF_DSI_FOR_RA8_V13	16
#define RA8_MAJOR_V1					1
#define RA8_MINOR_V3					3

#define HDMI_IN_PCM_CHANNEL_2			2

extern LX_AUD_MS12_VERSION_T gKdrvAudMS12Ver;
extern BOOLEAN gKdrvMS12Certi;

extern UINT32 _gSetADMixMixingMode;
extern bool gbUseNewModule;
extern bool gbUseDsp0NewModule;
extern ADEC_MODULE_ID gModADMixer;
extern AUD_DECODER_ID_T _gMainAudioIndex;
extern BOOLEAN gbIsOTTEnabled;

UINT8 *strCodecTypeName[LX_AUD_CODEC_MAX] = {
    "UNKNOWN",                  ///< 0
    "PCM",                      ///< 1
    "AC3",                      ///< 2(AC3, E-AC3(DD+))
    "AAC",                      ///< 3(AAC, HE-AAC)
    "DRA",                      ///< 4
    "MP3",                      ///< 5
    "MPEG_H",                   ///< 6
    "AC4",                      ///< 7
    "WMA_PRO",                  ///< 8
    "DTS_M6",                   ///< 9
    "VORBIS",                   ///< 10(OGG)
    "AMR_WB",                   ///< 11
    "AMR_NB",                   ///< 12
    "ADPCM",                    ///< 13
    "RA8",                      ///< 14
    "FLAC",                     ///< 15
    "OPUS",                     ///< 16
    "AAC_ENC",                  ///< 17
    "AC3_ENC",                  ///< 18
    "MP3_ENC",                  ///< 19
    "AAC_BYPASS",               ///< 20 Virtual Codec Name
    "AC3_IEC60958",             ///< 21(AC3 HDMI, IEC60958), Virtual Codec Na
    "DTS_CD",                   ///< 22(DTS HDMI), Virtual Codec Name
    "EAC3_ATMOS",               ///< 23 EAC3 with ATMOS
    "AC4_ATMOS",                ///< 24 AC4 with ATMOS
};

LX_AUD_CODEC_T _AUDIO_ConvertCodecType (ADEC_MEDIA_TYPE mediaType)
{
    LX_AUD_CODEC_T codecType;

    switch (mediaType)
    {
        case ADEC_MEDIA_PCM:
            codecType = LX_AUD_CODEC_PCM;
            break;
        case ADEC_MEDIA_MS10_DDC:
            codecType = LX_AUD_CODEC_AC3;
            break;
        case ADEC_MEDIA_MS10_DDT:
            codecType = LX_AUD_CODEC_AAC;
            break;
        case ADEC_MEDIA_DRA:
            codecType = LX_AUD_CODEC_DRA;
            break;
        case ADEC_MEDIA_MP3:
            codecType = LX_AUD_CODEC_MP3;
            break;
        case ADEC_MEDIA_MPEG_H:
            codecType = LX_AUD_CODEC_MPEG_H;
            break;
        case ADEC_MEDIA_AC4:
            codecType = LX_AUD_CODEC_AC4;
            break;
        case ADEC_MEDIA_WMA_PRO:
            codecType = LX_AUD_CODEC_WMA_PRO;
            break;
        case ADEC_MEDIA_DTS_M6:
            codecType = LX_AUD_CODEC_DTS_M6;
            break;
        case ADEC_MEDIA_OGG:
            codecType = LX_AUD_CODEC_VORBIS;
            break;
        case ADEC_MEDIA_AMR_WB:
            codecType = LX_AUD_CODEC_AMR_WB;
            break;
        case ADEC_MEDIA_AMR_NB:
            codecType = LX_AUD_CODEC_AMR_NB;
            break;
        case ADEC_MEDIA_ADPCM:
            codecType = LX_AUD_CODEC_ADPCM;
            break;
        case ADEC_MEDIA_RA8:
            codecType = LX_AUD_CODEC_RA8;
            break;
        case ADEC_MEDIA_FLAC:
            codecType = LX_AUD_CODEC_FLAC;
            break;
        case ADEC_MEDIA_OPUS:
            codecType = LX_AUD_CODEC_OPUS;
            break;
        case ADEC_MEDIA_AAC_ENC:
            codecType = LX_AUD_CODEC_AAC_ENC;
            break;
        case ADEC_MEDIA_AC3_ENC:
            codecType = LX_AUD_CODEC_AC3_ENC;
            break;
        case ADEC_MEDIA_MP3_ENC:
            codecType = LX_AUD_CODEC_MP3_ENC;
            break;
        case ADEC_MEDIA_MAT:
            codecType = LX_AUD_CODEC_MAT;
            break;
        case ADEC_MEDIA_AACELD:
            codecType = LX_AUD_CODEC_AAC_ELD;
            break;
        default:
            codecType = LX_AUD_CODEC_PCM;
            break;
    }

    return codecType;
}

ADEC_MEDIA_TYPE _AUDIO_ConvertMediaType (LX_AUD_CODEC_T codecType)
{
    ADEC_MEDIA_TYPE mediaType;

    switch (codecType)
    {
        case LX_AUD_CODEC_PCM:
            mediaType = ADEC_MEDIA_PCM;
            break;
        case LX_AUD_CODEC_AC3:
            mediaType = ADEC_MEDIA_MS10_DDC;
            break;
        case LX_AUD_CODEC_AAC:
            mediaType = ADEC_MEDIA_MS10_DDT;
            break;
        case LX_AUD_CODEC_DRA:
            mediaType = ADEC_MEDIA_DRA;
            break;
        case LX_AUD_CODEC_MP3:
            mediaType = ADEC_MEDIA_MP3;
            break;
        case LX_AUD_CODEC_MPEG_H:
            mediaType = ADEC_MEDIA_MPEG_H;
            break;
        case LX_AUD_CODEC_AC4:
            mediaType = ADEC_MEDIA_AC4;
            break;
        case LX_AUD_CODEC_WMA_PRO:
            mediaType = ADEC_MEDIA_WMA_PRO;
            break;
        case LX_AUD_CODEC_DTS_M6:
            mediaType = ADEC_MEDIA_DTS_M6;
            break;
        case LX_AUD_CODEC_VORBIS:
            mediaType = ADEC_MEDIA_OGG;
            break;
        case LX_AUD_CODEC_AMR_WB:
            mediaType = ADEC_MEDIA_AMR_WB;
            break;
        case LX_AUD_CODEC_AMR_NB:
            mediaType = ADEC_MEDIA_AMR_NB;
            break;
        case LX_AUD_CODEC_ADPCM:
            mediaType = ADEC_MEDIA_ADPCM;
            break;
        case LX_AUD_CODEC_RA8:
            mediaType = ADEC_MEDIA_RA8;
            break;
        case LX_AUD_CODEC_FLAC:
            mediaType = ADEC_MEDIA_FLAC;
            break;
        case LX_AUD_CODEC_OPUS:
            mediaType = ADEC_MEDIA_OPUS;
            break;
        case LX_AUD_CODEC_AAC_ENC:
            mediaType = ADEC_MEDIA_AAC_ENC;
            break;
        case LX_AUD_CODEC_AC3_ENC:
            mediaType = ADEC_MEDIA_AC3_ENC;
            break;
        case LX_AUD_CODEC_MP3_ENC:
            mediaType = ADEC_MEDIA_MP3_ENC;
            break;
        case LX_AUD_CODEC_MAT:
            mediaType = ADEC_MEDIA_MAT;
            break;
        case LX_AUD_CODEC_AAC_ELD:
            mediaType = ADEC_MEDIA_AACELD;
            break;
        default:
            mediaType = ADEC_MEDIA_PCM;
            break;
    }

    return mediaType;
}

static void _AUDIO_SetDolbyDecoderParam_AC3 (struct aud_decoder_info *pDecInfo,
    ADEC_MODULE_ID decoderModule)
{
    DdcCmdSetParam ddcParam = { };
    AUD_MOD_INFO_T *pModInfo;
    AUD_STATUS_T prevStatus = AUD_STATUS_NONE;
    LX_AUD_DECODER_PARAM_EXT_T *pDecInfoParamExt = &(pDecInfo->decParamExt);

    ddcParam.drc_mode = pDecInfo->decMode.drc;  // LX_ADEC_DOLBY_LINE_MODE;     // ATSC = LX_ADEC_DOLBY_LINE_MODE, DVB = LX_ADEC_DOLBY_RF_MODE
    ddcParam.downmix_mode = pDecInfo->decMode.downmix;  // LX_ADEC_LTRT_MODE;           // DDC = LX_ADEC_LTRT_MODE, DDT = LX_ADEC_LORO_MODE

    ddcParam.bypass_mode = pDecInfoParamExt->param[0];  //Bypass mode : 0 = DD(default), 1 = DD+

    //To check sub decoding mode.
    ddcParam.isSubDec = (UINT32) pDecInfo->decMode.bSetSubDec;  //Sub Decoding mode for SPDIF ES Not Support(Main Dec(SPDIF ES Support).

    //Set a AD Mode for Implement a meta data processing and mix volume for overload.
    ddcParam.isADMode = (UINT32) pDecInfo->decMode.bSetAD;      // AD mode : 0 = Off(default), 1 = On(DEC0, DEC1 must set)

    // Enable to Decode ATMOS.
    if (gKdrvMS12Certi == TRUE)
    {
        if ((pDecInfo->decMode.bSetAD == ON) && (pDecInfo->decMode.bSetSubDec == ON))
            ddcParam.isAtmosDec = 0;
        else
            ddcParam.isAtmosDec = pDecInfoParamExt->param[4];
    }
    else
    {
        if (pDecInfo->decMode.bSetAD == OFF)
            ddcParam.isAtmosDec = pDecInfoParamExt->param[4];
        else
            ddcParam.isAtmosDec = 0;
    }

    if (KDRV_AUDIO_IseAC3AtmosEncodeOn ())
        ddcParam.b_legacy_ddplus_out = DDPDEC_LEGACY_DDPOUT_OFF;
    else
        ddcParam.b_legacy_ddplus_out = DDPDEC_LEGACY_DDPOUT_ON;

    pModInfo = AUDIO_RM_GetModuleInfo (decoderModule);

    if (!(gbUseNewModule && gbUseDsp0NewModule))
    {
        if (pModInfo->status == AUD_STATUS_START)
        {
            prevStatus = AUD_STATUS_START;
            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, decoderModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, decoderModule);
        }
    }

    AUDIO_IMC_SendCmdParam (DDC_CMD_SET_PARAM, decoderModule, sizeof (DdcCmdSetParam), &ddcParam);

    if (!(gbUseNewModule && gbUseDsp0NewModule))
    {
        if (prevStatus == AUD_STATUS_START)
        {
            AUDIO_IMC_SendCmd (ADEC_CMD_INIT, decoderModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_START, decoderModule);
        }
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, decoderModule);
    }
    if (pDecInfoParamExt->param[4] == ON)
        AUD_KDRV_INFO ("Atmos Decoding is Enabled.\n");

    AUD_KDRV_DEBUG ("MS10_DDC : bypass_mode(%d) isSubDec(%d), isADMode(%d)\n",
        ddcParam.bypass_mode, ddcParam.isSubDec, ddcParam.isADMode);
}

static void _AUDIO_SetDolbyDecoderParam_AC4 (struct aud_decoder_info *pDecInfo,
    ADEC_MODULE_ID decoderModule)
{
    Ac4CmdSetParam setAc4CmdParam = { };
    AUD_MOD_INFO_T *pModInfo;
    AUD_STATUS_T prevStatus = AUD_STATUS_NONE;
    bool isAtmosDecoding = false;

    if (pDecInfo->decMode.bSetAD == TRUE)
    {
        setAc4CmdParam.b_dual_input = AC4DEC_DUAL_INPUT_MODE;
    }
    else
    {
        setAc4CmdParam.b_dual_input = AC4DEC_SINGLE_INPUT_MODE;
    }

    if (pDecInfo->decMode.bSetSubDec == FALSE)
        setAc4CmdParam.b_main_instance = 1;
    else
        setAc4CmdParam.b_main_instance = 0;

    isAtmosDecoding = pDecInfo->decParamExt.param[4];

    if (KDRV_AUDIO_IseAC3AtmosEncodeOn () && isAtmosDecoding)
        setAc4CmdParam.b_legacy_ddplus_out = AC4DEC_LEGACY_DDPOUT_OFF;
    else
        setAc4CmdParam.b_legacy_ddplus_out = AC4DEC_LEGACY_DDPOUT_ON;

    pModInfo = AUDIO_RM_GetModuleInfo (decoderModule);

    if (!(gbUseNewModule && gbUseDsp0NewModule))
    {
        if (pModInfo->status == AUD_STATUS_START)
        {
            prevStatus = AUD_STATUS_START;
            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, decoderModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, decoderModule);
        }
    }

    AUDIO_IMC_SendCmdParam (AC4_CMD_SET_PARAM, decoderModule, sizeof (Ac4CmdSetParam),
        &setAc4CmdParam);

    if (!(gbUseNewModule && gbUseDsp0NewModule))
    {
        if (prevStatus == AUD_STATUS_START)
        {
            AUDIO_IMC_SendCmd (ADEC_CMD_INIT, decoderModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_START, decoderModule);
        }
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, decoderModule);
    }

    AUD_KDRV_DEBUG ("AC4 : Input(%d (single:0, dual:1)) bMainInstance(%d)\n",
        setAc4CmdParam.b_dual_input, setAc4CmdParam.b_main_instance);
}

static void _AUDIO_SetDecoderParam_Codec_PCM (struct aud_decoder_info *pDecInfo,
    LX_AUD_DECODER_PARAM_T * pDecParam, ADEC_MODULE_ID decoderModule)
{
    PcmDecCmdSetParam pcmDecParam;

    pcmDecParam.i_samp_freq = pDecParam->samplingFreq;

    //If PCM data is from memory, set a pcm decoding information from app.
    if (pDecParam->input == LX_AUD_INPUT_SYSTEM)
    {
        pcmDecParam.i_pcm_wd_sz = pDecParam->pcmInfo.ui32PcmBitsPerSample;
        pcmDecParam.i_num_chan = pDecParam->pcmInfo.ui32NumberOfChannel;
        pcmDecParam.i_endian = pDecParam->pcmInfo.ui32Endian;
        pcmDecParam.i_signed = pDecParam->pcmInfo.ui32Signed;
    }
    else if ((pDecParam->input >= LX_AUD_INPUT_HDMI0) && (pDecParam->input <= LX_AUD_INPUT_HDMI3))
    {
        // support multi channel pcm input
        pcmDecParam.i_pcm_wd_sz = pDecParam->pcmInfo.ui32PcmBitsPerSample;
        pcmDecParam.i_num_chan = pDecParam->pcmInfo.ui32NumberOfChannel;
        pcmDecParam.i_endian = LX_AUD_RENDER_LITTLE_ENDIAN;
        pcmDecParam.i_signed = LX_AUD_RENDER_SIGNED;
    }
    else
    {
        //This is a pre-defined value in audio DSP module.
        pcmDecParam.i_pcm_wd_sz = 32;
        pcmDecParam.i_num_chan = 2;
        pcmDecParam.i_endian = LX_AUD_RENDER_LITTLE_ENDIAN;
        pcmDecParam.i_signed = LX_AUD_RENDER_SIGNED;
    }

    pcmDecParam.i_input_type = pDecParam->input;

    AUDIO_IMC_SendCmdParam (PCMDEC_CMD_SET_PARAM, decoderModule, sizeof (PcmDecCmdSetParam),
        &pcmDecParam);

    return;
}

static void _AUDIO_SetDecoderParam_Codec_AC3 (struct aud_decoder_info *pDecInfo,
    LX_AUD_DECODER_PARAM_T * pDecParam, ADEC_MODULE_ID decoderModule)
{
    LX_AUD_DECODER_PARAM_EXT_T *pDecInfoParamExt = &(pDecInfo->decParamExt);

    DdcCmdSetDecMode ddcDecmode = { };

    _AUDIO_SetDolbyDecoderParam_AC3 (pDecInfo, decoderModule);

    {
        MSMixCmdSetMixingMode setMSMixMixingMode;

        //Mixing mode. 0 : Stringent mode, 1 : Lenient mode, 2 : Aggregate mode
        if (pDecInfo->decMode.bSetAD == ON)
            setMSMixMixingMode.mixingMode = 0;
        else
            setMSMixMixingMode.mixingMode = 2;

        if (_gSetADMixMixingMode != setMSMixMixingMode.mixingMode)
            AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_MIXING_MODE, gModADMixer,
                sizeof (MSMixCmdSetMixingMode), &setMSMixMixingMode);

        _gSetADMixMixingMode = setMSMixMixingMode.mixingMode;
    }

    // Set DDC Decoder Mode: input type, play speed
    ddcDecmode.input_type = pDecParam->input;
    ddcDecmode.play_speed = pDecInfoParamExt->param[3];
    ddcDecmode.reserved0 = 0;
    ddcDecmode.reserved1 = 0;

    AUDIO_IMC_SendCmdParam (DDC_CMD_SET_DEC_MODE, decoderModule, sizeof (DdcCmdSetDecMode),
        &ddcDecmode);
    AUD_KDRV_DEBUG ("MS10_DDC : input type(%d) play speed(%d)\n", ddcDecmode.input_type,
        ddcDecmode.play_speed);

    if (gbUseNewModule && gbUseDsp0NewModule)
    {
        AUDIO_IMC_SendCmdParam (ADEC_CMD_SET_INDEX, decoderModule, sizeof (ImcCmdSetIndex),
            &pDecInfo->alloc_dev->index);
    }
    return;
}

static void _AUDIO_SetDecoderParam_Codec_AC4 (struct aud_decoder_info *pDecInfo,
    LX_AUD_DECODER_PARAM_T * pDecParam, ADEC_MODULE_ID decoderModule)
{
    AUD_MASTER_INFO_T *pMasterInfo = KDRV_AUDIO_GetMasterInfo ();
    Ac4CmdSetFirstLanguage setAc4FirstLang;
    Ac4CmdSetSecondLanguage setAc4SecondLang;
    Ac4CmdSetADType setAc4ADType;
    Ac4CmdSetADEnable setAc4ADEnable;
    Ac4CmdSetPrioritizeADType setAc4PrioritizeADType;
    Ac4CmdSetDEGain setAc4DEGain = { };
    AC4CmdSetPresGroupIndex setAc4GroupIndex = { };

    // Set Presentation Group Index.
    setAc4GroupIndex.index = pDecInfo->presGroupIndex;
    AUDIO_IMC_SendCmdParam (AC4_CMD_SET_PRESENTATION_GROUP_IDX, decoderModule,
        sizeof (AC4CmdSetPresGroupIndex), &setAc4GroupIndex);

    // Set Presentation First Langauge.
    setAc4FirstLang.firstlanguage = pDecInfo->firstLang.lang;
    setAc4FirstLang.iso_type = pDecInfo->firstLang.isoType;
    AUDIO_IMC_SendCmdParam (AC4_CMD_SET_FIRST_LANGUAGE, decoderModule,
        sizeof (Ac4CmdSetFirstLanguage), &setAc4FirstLang);

    // Set Presentation Second Langauge.
    setAc4SecondLang.secondlanguage = pDecInfo->secondLang.lang;
    setAc4SecondLang.iso_type = pDecInfo->secondLang.isoType;
    AUDIO_IMC_SendCmdParam (AC4_CMD_SET_SECOND_LANGUAGE, decoderModule,
        sizeof (Ac4CmdSetSecondLanguage), &setAc4SecondLang);

    // Set AD Type
    setAc4ADType.ad_type = pDecInfo->adType;
    AUDIO_IMC_SendCmdParam (AC4_CMD_SET_AD_TYPE, decoderModule, sizeof (Ac4CmdSetADType),
        &setAc4ADType);

    // AD Enable
    setAc4ADEnable.ad_enable = pDecInfo->adEnable;
    AUDIO_IMC_SendCmdParam (AC4_CMD_SET_AD_ENABLE, decoderModule, sizeof (Ac4CmdSetADEnable),
        &setAc4ADEnable);

    _AUDIO_SetDolbyDecoderParam_AC4 (pDecInfo, decoderModule);

    // Enable Prioritize AD Type
    setAc4PrioritizeADType.prior_adtype = pDecInfo->priorAdType;
    AUDIO_IMC_SendCmdParam (AC4_CMD_SET_PRIOR_AD_TYPE, decoderModule,
        sizeof (Ac4CmdSetPrioritizeADType), &setAc4PrioritizeADType);

    //Mixing mode. 0 : Stringent mode, 1 : Lenient mode, 2 : Aggregate mode
    {
        MSMixCmdSetMixingMode setMSMixMixingMode = { };

        if (pDecInfo->decMode.bSetAD == ON)
            setMSMixMixingMode.mixingMode = 0;
        else
            setMSMixMixingMode.mixingMode = 2;

        if (_gSetADMixMixingMode != setMSMixMixingMode.mixingMode)
            AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_MIXING_MODE, gModADMixer,
                sizeof (MSMixCmdSetMixingMode), &setMSMixMixingMode);

        _gSetADMixMixingMode = setMSMixMixingMode.mixingMode;
    }

    // Set Dialog Enhancer Gain
    setAc4DEGain.de_gain = pMasterInfo->deGain;
    AUDIO_IMC_SendCmdParam (AC4_CMD_SET_DE_GAIN, decoderModule, sizeof (Ac4CmdSetDEGain),
        &setAc4DEGain);

    return;
}

static void _AUDIO_SetDecoderParam_Codec_AAC (struct aud_decoder_info *pDecInfo,
    LX_AUD_DECODER_PARAM_T * pDecParam, ADEC_MODULE_ID decoderModule)
{
    DdtCmdSetParam ddtParam = { };
    DdtCmdSetDecMode ddtDecMode = { };
    LX_AUD_DECODER_PARAM_EXT_T *pDecInfoParamExt = &(pDecInfo->decParamExt);
    MSMixCmdSetMixingMode setMSMixMixingMode = { };
    DdtCmdSetDefaultDialnorm setDefaultDialnorm = { };

    ddtParam.drc_mode = pDecInfo->decMode.drc;  // LX_ADEC_DOLBY_LINE_MODE;     // ATSC = LX_ADEC_DOLBY_LINE_MODE, DVB = LX_ADEC_DOLBY_RF_MODE
    ddtParam.downmix_mode = pDecInfo->decMode.downmix;  // LX_ADEC_LORO_MODE;           // DDC = LX_ADEC_LTRT_MODE, DDT = LX_ADEC_LORO_MODE

    //To check sub decoding mode.
    ddtParam.isSubDec = (UINT32) pDecInfo->decMode.bSetSubDec;  //Sub Decoding mode for SPDIF ES Not Support(Main Dec(SPDIF ES Support).

    //Set a AD Mode for Implement a meta data processing and mix volume for overload.
    ddtParam.isADMode = (UINT32) pDecInfo->decMode.bSetAD;      // AD mode : 0 = Off(default), 1 = On(DEC0, DEC1 must set)

    //Mixing mode. 0 : Stringent mode, 1 : Lenient mode, 2 : Aggregate mode
    if (ddtParam.isADMode == ON)
        setMSMixMixingMode.mixingMode = 0;
    else
        setMSMixMixingMode.mixingMode = 2;

    if (_gSetADMixMixingMode != setMSMixMixingMode.mixingMode)
        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_MIXING_MODE, gModADMixer,
            sizeof (MSMixCmdSetMixingMode), &setMSMixMixingMode);

    _gSetADMixMixingMode = setMSMixMixingMode.mixingMode;

    //Set a SPDIF AAC ES Bypass mode
    ddtParam.iec_fmt = (UINT32) pDecInfo->decMode.aacBypass;

    //Set Transcoding
    ddtParam.transcoding = pDecInfoParamExt->param[0];  // 0 = Enable(default), 1 = Disable

    //ms12 2.4 default
    ddtParam.max_num_chan_to_decode = 6;

    AUDIO_IMC_SendCmdParam (DDT_CMD_SET_PARAM, decoderModule, sizeof (DdtCmdSetParam), &ddtParam);

    AUD_KDRV_DEBUG
        ("MS10_DDT(isSubDec %d, iec_fmt %d, isADMode %d, transcoding %d)\n",
        ddtParam.isSubDec, ddtParam.iec_fmt, ddtParam.isADMode, ddtParam.transcoding);

    // Set DDT Decoder Mode: input type, play speed
    ddtDecMode.input_type = pDecParam->input;
    ddtDecMode.play_speed = pDecInfoParamExt->param[1];
    ddtDecMode.reserved0 = 0;
    ddtDecMode.reserved1 = 0;

    AUDIO_IMC_SendCmdParam (DDT_CMD_SET_DEC_MODE, decoderModule, sizeof (DdtCmdSetDecMode),
        &ddtDecMode);
    AUD_KDRV_DEBUG ("MS10_DDT : input type(%d) play speed(%d)\n", ddtDecMode.input_type,
        ddtDecMode.play_speed);

    if (pDecInfo->default_prl)
    {
        setDefaultDialnorm.dialnorm_value = pDecInfo->default_prl * 4;  //calc dBFS value

        AUDIO_IMC_SendCmdParam (DDT_CMD_SET_DEFAULT_DIALNORM, decoderModule,
            sizeof (DdtCmdSetDefaultDialnorm), &setDefaultDialnorm);
    }

    return;
}

static void _AUDIO_SetDecoderParam_Codec_MP3 (struct aud_decoder_info *pDecInfo,
    LX_AUD_DECODER_PARAM_T * pDecParam, ADEC_MODULE_ID decoderModule)
{
    Mp3CmdSetParam mp3Param;

    if (pDecParam->input == LX_AUD_INPUT_SYSTEM)
    {
        mp3Param.drc_mode = 0;
        mp3Param.isSubDec = 0;
        mp3Param.isADMode = 0;
    }
    else
    {
        mp3Param.drc_mode = (UINT32) pDecInfo->decMode.drc;
        mp3Param.isSubDec = (UINT32) pDecInfo->decMode.bSetSubDec;
        mp3Param.isADMode = (UINT32) pDecInfo->decMode.bSetAD;  // AD mode : 0 = Off(default), 1 = On(DEC0, DEC1 must set)
    }

    AUDIO_IMC_SendCmdParam (MP3_CMD_SET_PARAM, decoderModule, sizeof (Mp3CmdSetParam), &mp3Param);
    AUD_KDRV_DEBUG ("MP3(isSubDec %d, isADMode %d)\n", mp3Param.isSubDec, mp3Param.isADMode);

    return;
}

/**
 * Set parameters for WMAPRO.
 *
 * @param 	moduleId		[in] a allocated module.
 * @param 	pDecParam		[in] parameters to set.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		AUDIO_SetDecoderParam().
 */
static SINT32 _AUDIO_SetDecoderParam_Codec_WMAPRO (ADEC_MODULE_ID moduleId,
    LX_AUD_DECODER_PARAM_T * pDecParam)
{
    UINT32 wmaFormatTag = pDecParam->wmaproInfo.ui32WmaFormatTag;
    UINT32 blockAlign = pDecParam->wmaproInfo.ui32BlockAlign;
    UINT32 avgByteRate = pDecParam->wmaproInfo.ui32AvgBytesPerSec;
    UINT32 lengthOfDSI = pDecParam->ui32LengthOfDSI;
    UINT32 channelMask = 0;
    UINT32 advEncodeOpt2 = 0;
    UINT16 encodeOpt = 0;
    UINT16 advEncodeOpt = 0;
    UINT8 *pDSIBuffer = (UINT8 *) pDecParam->pDSIBuffer;
    WmaCmdSetParam wmaParam;

    if (pDSIBuffer == NULL)
    {
        AUD_KDRV_ERROR ("pDSIBuffer is NULL\n");
        return RET_ERROR;
    }

    wmaParam.samp_freq = pDecParam->samplingFreq;
    wmaParam.num_chan = pDecParam->wmaproInfo.ui32NumberOfChannel;
    wmaParam.bits_per_sampS = pDecParam->wmaproInfo.ui32PcmBitsPerSample;
    wmaParam.fmt_tag = wmaFormatTag;
    wmaParam.blk_align = blockAlign;
    wmaParam.avg_byterate = avgByteRate;

    if ((wmaFormatTag == WMAPRO_FORMAT_TAG) || (wmaFormatTag == WMALOSSLESS_FORMAT_TAG))
    {
        //Check Sanity
        if (lengthOfDSI != LENGTH_OF_DSI_FOR_WMA3)
        {
            AUD_KDRV_ERROR ("DSI length(%d) is less than WMA3 info\n", lengthOfDSI);
            return RET_ERROR;
        }

        //Get a parameters from DSI buffer.
        channelMask = ADEC_READ32_LE (pDSIBuffer + 2);
        advEncodeOpt2 = ADEC_READ32_LE (pDSIBuffer + 6);
        encodeOpt = ADEC_READ16_LE (pDSIBuffer + 14);
        advEncodeOpt = ADEC_READ16_LE (pDSIBuffer + 16);
    }
    else if (wmaFormatTag == WMA2_FORMAT_TAG)
    {
        if (lengthOfDSI != LENGTH_OF_DSI_FOR_WMA2)
        {
            AUD_KDRV_ERROR ("DSI length(%d) is less than WMA2 info\n", lengthOfDSI);
            return RET_ERROR;
        }

        //Get a parameters from DSI buffer.
        encodeOpt = ADEC_READ16_LE (pDSIBuffer + 4);

        //encodeOpt size is 6 bits.(2014.04.10)
        encodeOpt = encodeOpt & 0x3F;
    }
    else                        // WMA1
    {
        if (lengthOfDSI != LENGTH_OF_DSI_FOR_WMA1)
        {
            AUD_KDRV_ERROR ("DSI length(%d) is less than WMA1 info\n", lengthOfDSI);
            return RET_ERROR;
        }

        //Get a parameters from DSI buffer.
        encodeOpt = ADEC_READ16_LE (pDSIBuffer + 2);
    }

    wmaParam.encode_opt = encodeOpt;
    wmaParam.ch_mask = channelMask;
    wmaParam.adv_encode_opt = advEncodeOpt;
    wmaParam.adv_encode_opt2 = advEncodeOpt2;

    AUDIO_IMC_SendCmdParam (WMA_CMD_SET_PARAM, moduleId, sizeof (WmaCmdSetParam), &wmaParam);

    AUD_KDRV_DEBUG_TMP
        ("WMA Info: freq=%u, ch#=%u, width=%u, tag=0x%X, align=%u, encodeOpt=0x%08X, avgByteRate=%u, chMask=0x%08X, advEncodeOpt=0x%08X, advEncodeOpt2=0x%08X\n",
        wmaParam.samp_freq, wmaParam.num_chan, wmaParam.bits_per_sampS,
        wmaParam.fmt_tag, wmaParam.blk_align, wmaParam.encode_opt,
        wmaParam.avg_byterate, wmaParam.ch_mask, wmaParam.adv_encode_opt, wmaParam.adv_encode_opt2);

    return RET_OK;
}

static SINT32 _AUDIO_SetDecoderParam_Codec_AAC_BYPASS (struct aud_decoder_info *pDecInfo,
    LX_AUD_DECODER_PARAM_T * pDecParam)
{
    ADEC_MODULE_ID decoderModule = ADEC_MODULE_NOT_DEF;
    BypassCmdSetMode bypassParam;

    //Get a decoder module from allocated module.
    decoderModule = AUDIO_RM_FindModuleType (pDecInfo->alloc_dev, ADEC_MOD_TYPE_BYPASS);
    if (decoderModule == ADEC_MODULE_NOT_DEF)
    {
        decoderModule =
            AUDIO_RM_AllocModule (ADEC_MOD_TYPE_BYPASS,
            AUDIO_RM_GetCoreType (ADEC_MOD_TYPE_DECODER), ADEC_MODULE_NOT_DEF);
        if (decoderModule == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", decoderModule);
            return RET_ERROR;
        }
    }

    bypassParam.mode = AU_BASED_MODE;
    bypassParam.over_protect = ENABLE_OVERFLOW_PROTECTION;
    (void) AUDIO_IMC_SendCmdParam (BYPASS_CMD_SET_MODE, decoderModule, sizeof (BypassCmdSetMode),
        &bypassParam);

    return RET_OK;
}

static void _AUDIO_SetDecoderParam_Codec_FLAC (struct aud_decoder_info *pDecInfo,
    LX_AUD_DECODER_PARAM_T * pDecParam, ADEC_MODULE_ID decoderModule)
{
    FlacCmdSetParam flacParam;

    flacParam.channel = pDecInfo->decParamExt.param[0];

    AUDIO_IMC_SendCmdParam (FLAC_CMD_SET_PARAM, decoderModule, sizeof (FlacCmdSetParam),
        &flacParam);

    AUD_KDRV_DEBUG ("FLAC(channel %d)\n", flacParam.channel);

    return;
}

static void _AUDIO_SetDecoderParam_Codec_OPUS (struct aud_decoder_info *pDecInfo,
    LX_AUD_DECODER_PARAM_T * pDecParam, ADEC_MODULE_ID decoderModule)
{
    OpusCmdSetParam opusParam;

    opusParam.samplerate = pDecParam->samplingFreq;
    opusParam.channel = pDecInfo->decParamExt.param[0];
    opusParam.b_output_mode = OPUSDEC_FIXED_6CH_16BIT;

    AUDIO_IMC_SendCmdParam (OPUS_CMD_SET_PARAM, decoderModule, sizeof (OpusCmdSetParam),
        &opusParam);

    AUD_KDRV_DEBUG ("Opus(samplerate:%d, channel:%d)\n", opusParam.samplerate, opusParam.channel);

    return;
}

#ifdef SUPPORT_MPEGH_UI_PARAM
static void _AUDIO_SetDecoderParam_Codec_MPEGH (struct aud_decoder_info *pDecInfo,
    LX_AUD_DECODER_PARAM_T * pDecParam, ADEC_MODULE_ID decoderModule)
{
    MpeghCmdGetUIParam getMpeghUIParam;

    if (pDecInfo->physAddrMpeghUI == 0)
    {
        pDecInfo->physAddrMpeghUI =
            hma_alloc ("audio_buffer", (MPEGH_SIZE_OF_SET_UI + MPEGH_SIZE_OF_GET_UI), 0x1000);
        if (pDecInfo->physAddrMpeghUI == 0)
        {
            AUD_KDRV_ERROR ("physAddrMpeghUI is null.\n");
            return;
        }
    }

    pDecInfo->virtAddrMpeghUI =
        vmap_phys (pDecInfo->physAddrMpeghUI, (MPEGH_SIZE_OF_SET_UI + MPEGH_SIZE_OF_GET_UI));
    if (pDecInfo->virtAddrMpeghUI == NULL)
    {
        hma_free ("audio_buffer", pDecInfo->physAddrMpeghUI);
        AUD_KDRV_ERROR ("virtAddrMpeghUI is null.\n");
        return;
    }

    getMpeghUIParam.pxml = ((UINT32) (pDecInfo->physAddrMpeghUI) + MPEGH_SIZE_OF_SET_UI);
    getMpeghUIParam.xmlmaxsize = MPEGH_SIZE_OF_GET_UI;

    AUDIO_IMC_SendCmdParam (MPEGH_CMD_GET_UI, decoderModule, sizeof (MpeghCmdGetUIParam),
        &getMpeghUIParam);

    AUD_KDRV_INFO ("MPEGH(physAddr 0x%pap, pxml 0x%x, size %d)\n", &pDecInfo->physAddrMpeghUI,
        getMpeghUIParam.pxml, getMpeghUIParam.xmlmaxsize);

    return;
}
#endif

/**
 * Set parameters for AAC-ELD.
 *
 * @param 	moduleId		[in] a allocated module.
 * @param 	pDecParam		[in] parameters to set.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		AUDIO_SetDecoderParam().
 */
static SINT32 _AUDIO_SetDecoderParam_Codec_AACELD (ADEC_MODULE_ID moduleId,
    LX_AUD_DECODER_PARAM_T * pDecParam)
{
    UINT32 lengthOfDSI = pDecParam->ui32LengthOfDSI;
    UINT8 *pDSIBuffer = (UINT8 *) pDecParam->pDSIBuffer;
    AacEldCmdSetParam setAacEldParam;

    if (pDSIBuffer == NULL)
    {
        AUD_KDRV_ERROR ("pDSIBuffer is NULL, length is %d.\n", lengthOfDSI);
        return RET_ERROR;
    }

    setAacEldParam.asc_length = lengthOfDSI;
    memcpy (&(setAacEldParam.asc_data[0]), pDSIBuffer, sizeof (lengthOfDSI));
    AUDIO_IMC_SendCmdParam (AACELD_CMD_SET_PARAM, moduleId, sizeof (AacEldCmdSetParam),
        &setAacEldParam);

    AUD_KDRV_NOTI ("AACELD asc_length(%d), aac_data(0x%x, 0x%x)\n", setAacEldParam.asc_length,
        setAacEldParam.asc_data[0], setAacEldParam.asc_data[1]);

    return RET_OK;
}

static void _AUDIO_CreateDecoderModule (ADEC_MODULE_ID decoderModule,
    LX_AUD_DECODER_PARAM_T * pDecParam)
{
    ADEC_MODULE_ID managerModule = ADEC_MODULE_NOT_DEF;
    CmCmdCreateModule createModule;

    managerModule = AUDIO_RM_GetManagerModule (decoderModule);
    if (managerModule != ADEC_MODULE_NOT_DEF)
    {
        /* Check a audio codec type. */
        if (pDecParam->codecType > LX_AUD_CODEC_MAX)
        {
            AUD_KDRV_ERROR ("%d is not supported codec\n", pDecParam->codecType);
            return;
        }

        createModule.module_id = decoderModule;
        createModule.module_param.codec_param.media_type =
            _AUDIO_ConvertMediaType (pDecParam->codecType);

        AUDIO_IMC_SendCmdParam (CM_CMD_CREATE_MODULE, managerModule, sizeof (CmCmdCreateModule),
            &createModule);
    }

    return;
}

/**
 * Set codec parameters for audio decoder.
 *
 * @param 	allocDev		[in] a allocated decoder device.
 * @param 	pDecParam		[in] parameters to set.
 * @return 	decoder module.
 * @see		AUDIO_SetDecoderParam().
 */
SINT32 _AUDIO_SetDecoderParam_Codec (struct aud_decoder_info * pDecInfo,
    LX_AUD_DECODER_PARAM_T * pDecParam, ADEC_MODULE_ID decoderModule)
{
    LX_AUD_DECODER_OUT_MODE_T outMode = LX_AUD_DECODER_OUT_LR;

    //Set a param of PCM decoder
    if (pDecParam->codecType == LX_AUD_CODEC_PCM)
        _AUDIO_SetDecoderParam_Codec_PCM (pDecInfo, pDecParam, decoderModule);
    //Set a param of DDC decoder
    else if (pDecParam->codecType == LX_AUD_CODEC_AC3)
        _AUDIO_SetDecoderParam_Codec_AC3 (pDecInfo, pDecParam, decoderModule);
    //Set a param of AC4 decoder
    else if (pDecParam->codecType == LX_AUD_CODEC_AC4)
        _AUDIO_SetDecoderParam_Codec_AC4 (pDecInfo, pDecParam, decoderModule);
    // set param of MP3 decoder
    else if (pDecParam->codecType == LX_AUD_CODEC_MP3)
        _AUDIO_SetDecoderParam_Codec_MP3 (pDecInfo, pDecParam, decoderModule);
    // set param of DDT decoder
    else if (pDecParam->codecType == LX_AUD_CODEC_AAC)
        _AUDIO_SetDecoderParam_Codec_AAC (pDecInfo, pDecParam, decoderModule);
    // set param of WMA
    else if (pDecParam->codecType == LX_AUD_CODEC_WMA_PRO)
    {
        if (_AUDIO_SetDecoderParam_Codec_WMAPRO (decoderModule, pDecParam) == RET_ERROR)
            return RET_ERROR;
    }
    else if (pDecParam->codecType == LX_AUD_CODEC_FLAC)
        _AUDIO_SetDecoderParam_Codec_FLAC (pDecInfo, pDecParam, decoderModule);
    else if (pDecParam->codecType == LX_AUD_CODEC_OPUS)
        _AUDIO_SetDecoderParam_Codec_OPUS (pDecInfo, pDecParam, decoderModule);
#ifdef SUPPORT_MPEGH_UI_PARAM
    else if (pDecParam->codecType == LX_AUD_CODEC_MPEG_H)
        _AUDIO_SetDecoderParam_Codec_MPEGH (pDecInfo, pDecParam, decoderModule);
#endif
    else if (pDecParam->codecType == LX_AUD_CODEC_AAC_ELD)
    {
        if (_AUDIO_SetDecoderParam_Codec_AACELD (decoderModule, pDecParam) == RET_ERROR)
            return RET_ERROR;
    }

    /* Set a default decoder output mode for memory */
    outMode = pDecInfo->decOutMode;
    (void) AUDIO_IMC_SendCmdParam (ADEC_CMD_SET_OUTMODE, decoderModule,
        sizeof (LX_AUD_DECODER_OUT_MODE_T), &outMode);

    return RET_OK;
}

const char *_AUDIO_GetDecoderModuleName (struct aud_decoder_info *info,
    LX_AUD_DECODER_PARAM_T * pDecParam)
{
    const char *decoder_name = NULL;

    if (pDecParam->codecType == LX_AUD_CODEC_PCM)
        decoder_name = "dec_pcm";
    else if (pDecParam->codecType == LX_AUD_CODEC_AC3)
        decoder_name = "dec_ddp";
    else if (pDecParam->codecType == LX_AUD_CODEC_AAC)
        decoder_name = "dec_heaac";
    else if (pDecParam->codecType == LX_AUD_CODEC_DRA)
        decoder_name = "dec_dra";
    else if (pDecParam->codecType == LX_AUD_CODEC_MP3)
        decoder_name = "dec_mp3";
    else if (pDecParam->codecType == LX_AUD_CODEC_MPEG_H)
        decoder_name = "dec_mpegh";
    else if (pDecParam->codecType == LX_AUD_CODEC_AC4)
        decoder_name = "dec_ac4";
    else if (pDecParam->codecType == LX_AUD_CODEC_WMA_PRO)
        decoder_name = "dec_wma";
    else if (pDecParam->codecType == LX_AUD_CODEC_VORBIS)
        decoder_name = "dec_ogg";
    else if (pDecParam->codecType == LX_AUD_CODEC_AMR_NB)
        decoder_name = "dec_amrnb";
    else if (pDecParam->codecType == LX_AUD_CODEC_AMR_WB)
        decoder_name = "dec_amrwb";
    else if (pDecParam->codecType == LX_AUD_CODEC_FLAC)
        decoder_name = "dec_flac";
    else if (pDecParam->codecType == LX_AUD_CODEC_OPUS)
        decoder_name = "dec_opus";
    else if (pDecParam->codecType == LX_AUD_CODEC_MAT)
        decoder_name = "dec_mat";

    return decoder_name;
}

static ADEC_MODULE_ID _AUDIO_GetDecoderModule (struct aud_decoder_info *info)
{
    ADEC_MODULE_ID decoderModule = ADEC_MODULE_NOT_DEF;

    decoderModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_DECODER);
    if (decoderModule == ADEC_MODULE_NOT_DEF)
    {
        AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

        if (alloc_dev->index < DEV_DEC_NUM)
            decoderModule = ADEC_MODULE_DEC_0 + alloc_dev->index;
        else
            decoderModule = ADEC_MODULE_NOT_DEF;

        decoderModule =
            AUDIO_RM_AllocModule (ADEC_MOD_TYPE_DECODER, ADEC_CORE_NOT_DEF, decoderModule);
    }

    return decoderModule;
}

SINT32 _AUDIO_SetDecoderParam_Decoder (struct aud_decoder_info * info)
{
    ADEC_MODULE_ID decoderModule = ADEC_MODULE_NOT_DEF;
    LX_AUD_DECODER_PARAM_T *pDecParam = NULL;
    LX_AUD_DECODER_PARAM_EXT_T *pDecInfoParamExt = NULL;

    decoderModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_DECODER);
    if (decoderModule == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("decoder module is not alloced\n");
        return RET_ERROR;
    }

    pDecParam = &(info->decParam);
    pDecInfoParamExt = &(info->decParamExt);

    if (pDecParam->codecType == LX_AUD_CODEC_AAC_BYPASS)
        return _AUDIO_SetDecoderParam_Codec_AAC_BYPASS (info, pDecParam);

    if (_AUDIO_SetDecoderParam_Codec (info, pDecParam, decoderModule) == RET_ERROR)
    {
        AUD_KDRV_ERROR ("_AUDIO_SetDecoderParam_Codec(%d) failed!!!\n", decoderModule);
        return RET_ERROR;
    }

    if (info->status == AUD_STATUS_START)
        (void) AUDIO_IMC_SendCmd (ADEC_CMD_STOP, decoderModule);

    (void) AUDIO_IMC_SendCmd (ADEC_CMD_INIT, decoderModule);

    if (info->status == AUD_STATUS_START)
        (void) AUDIO_IMC_SendCmd (ADEC_CMD_START, decoderModule);

    AUDIO_IMC_Command (info->alloc_dev, ADEC_CMD_CONNECT_METADATA, ADEC_MOD_TYPE_DECODER);

    AUD_KDRV_PRINT ("decoderModule = %d\n", decoderModule);
    return RET_OK;
}

/**
 * Set codec parameters for audio decoder.
 *
 * @param 	allocDev		[in] a allocated decoder device.
 * @param 	pDecParam		[in] parameters to set.
 * @return 	decoder module.
 * @see		AUDIO_SetDecoderParam().
 */
SINT32 _AUDIO_SetDecoderParam_InsertDecoder (struct aud_decoder_info * info,
    LX_AUD_DECODER_PARAM_T * pDecParam)
{
    ADEC_MODULE_ID decoderModule = ADEC_MODULE_NOT_DEF;

    LX_AUD_DECODER_PARAM_EXT_T *pDecInfoParamExt = NULL;

    pDecInfoParamExt = &(info->decParamExt);

    if (pDecParam->codecType == LX_AUD_CODEC_AAC_BYPASS)
        return _AUDIO_SetDecoderParam_Codec_AAC_BYPASS (info, pDecParam);

    //Get a decoder module from allocated module.
    if (gbUseNewModule && gbUseDsp0NewModule)
    {
        const char *decoder_name = _AUDIO_GetDecoderModuleName (info, pDecParam);

        if (decoder_name != NULL)
        {
            decoderModule =
                AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_DECODER, ADEC_CORE_NOT_DEF, decoder_name);
            if (decoderModule != ADEC_MODULE_NOT_DEF)
                AUDIO_IMC_SetParam (decoderModule, "thread-priority=-4");
        }
        else
            decoderModule =
                AUDIO_RM_AllocModule (ADEC_MOD_TYPE_DECODER, ADEC_CORE_NOT_DEF, decoderModule);
    }
    else
        decoderModule = _AUDIO_GetDecoderModule (info);

    //Create Decoder module before connect
    if (IS_OLD_MODULE (decoderModule))
        _AUDIO_CreateDecoderModule (decoderModule, pDecParam);

    if (_AUDIO_SetDecoderParam_Codec (info, pDecParam, decoderModule) == RET_ERROR)
    {
        AUD_KDRV_ERROR ("_AUDIO_SetDecoderParam_Codec(%d) failed!!!\n", decoderModule);
        return RET_ERROR;
    }

    //Send a IMC command - INIT : This command is only called when decoder codec is created once.
    (void) AUDIO_IMC_SendCmd (ADEC_CMD_INIT, decoderModule);

    // Insert decoder module
    if (AUDIO_CM_InsertModuleLast (info->alloc_dev, decoderModule, AUD_BUFFER_TYPE_NONE) != RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", decoderModule);
        return RET_ERROR;
    }

    AUD_KDRV_PRINT ("decoderModule = %d\n", decoderModule);
    return RET_OK;
}

static void _AUDIO_SetDecoderParam_Input_TP (ADEC_MODULE_ID inputModule,
    struct aud_decoder_info *pDecInfo, LX_AUD_DECODER_PARAM_T * pDecParam)
{
    TpCmdSetParam tpSetParam;

    tpSetParam.codec_type = _AUDIO_ConvertMediaType (pDecParam->codecType);

    //Set interrupt_type : TP Processing Type
    //TP Interrupt
    tpSetParam.interval = 0;
    tpSetParam.interrupt_type = 1;

    AUDIO_IMC_SendCmdParam (TP_CMD_SET_PARAM, inputModule, sizeof (TpCmdSetParam), &tpSetParam);

    return;
}

static void _AUDIO_SetDecoderParam_Input_ADC (ADEC_MODULE_ID inputModule)
{
    AdcCmdSetFmt adcSetFmt;

    adcSetFmt.format = 0;
    adcSetFmt.resolution = 3;

    //Set I2S and 24 bit mode for I2S input : H13 ACE bug is fixed.
    adcSetFmt.sck_polarity_control = 0; //24 bit(0x03)

    adcSetFmt.lrck_polarity_control = 0;
    AUDIO_IMC_SendCmdParam (ADC_CMD_SET_FMT, inputModule, sizeof (AdcCmdSetFmt), &adcSetFmt);

    return;
}

static void _AUDIO_SetDecoderParam_Input_HDMI (ADEC_MODULE_ID inputModule,
    struct aud_decoder_info *pDecInfo, LX_AUD_DECODER_PARAM_T * pDecParam)
{
    HdmiCmdSetFmt hdmiSetFmt;
    HdmiCmdSetMode hdmiSetMode;

    hdmiSetFmt.format = 0;
    hdmiSetFmt.resolution = 3;
    hdmiSetFmt.sck_polarity_control = 0;
    hdmiSetFmt.lrck_polarity_control = 0;
    AUDIO_IMC_SendCmdParam (HDMI_CMD_SET_FMT, inputModule, sizeof (HdmiCmdSetFmt), &hdmiSetFmt);

    if (pDecParam->codecType == LX_AUD_CODEC_PCM)
    {
        if (pDecParam->pcmInfo.ui32NumberOfChannel != HDMI_IN_PCM_CHANNEL_2)
        {
            HdmiCmdSetChannel hdmiSetChannel;

            hdmiSetChannel.channel_num = pDecParam->pcmInfo.ui32NumberOfChannel;
            AUDIO_IMC_SendCmdParam (HDMI_CMD_SET_CHANNEL, inputModule, sizeof (HdmiCmdSetChannel),
                &hdmiSetChannel);
        }

        hdmiSetMode.mode = 0;

        //Set a default detail audio codec type for PCM audio codec.
        pDecInfo->codecDetailType = LX_AUD_CODEC_DETAIL_PCM;
    }
    else if (pDecParam->codecType == LX_AUD_CODEC_AC3_IEC60958
        || pDecParam->codecType == LX_AUD_CODEC_EAC3_IEC60958
        || pDecParam->codecType == LX_AUD_CODEC_AAC_IEC60958
        || pDecParam->codecType == LX_AUD_CODEC_MAT_IEC60958)
    {
        //Set a default detail audio codec type.
        if (pDecParam->codecType == LX_AUD_CODEC_AC3_IEC60958
            || pDecParam->codecType == LX_AUD_CODEC_EAC3_IEC60958)
        {
            hdmiSetMode.mode = 6;
            pDecParam->codecType = LX_AUD_CODEC_AC3;
        }
        else if (pDecParam->codecType == LX_AUD_CODEC_AAC_IEC60958)
        {
            hdmiSetMode.mode = 6;
            pDecParam->codecType = LX_AUD_CODEC_AAC;
        }
        else                    //LX_AUD_CODEC_MAT_IEC60958
        {
            hdmiSetMode.mode = 7;
            pDecParam->codecType = LX_AUD_CODEC_MAT;

            //Do not Set a default detail audio codec type for MAT audio codec.
            //pDecInfo->codecDetailType = LX_AUD_CODEC_DETAIL_MAT;
        }
    }
    else if (pDecParam->codecType == LX_AUD_CODEC_MAT)
    {
        hdmiSetMode.mode = 4;

        //Do not Set a default detail audio codec type for MAT audio codec.
        //pDecInfo->codecDetailType = LX_AUD_CODEC_DETAIL_MAT;
    }
    else
    {
        hdmiSetMode.mode = 1;
    }

    if (pDecParam->input >= LX_AUD_INPUT_HDMI0)
        hdmiSetMode.port = pDecParam->input - LX_AUD_INPUT_HDMI0;
    else
        hdmiSetMode.port = 0;

    // Set HDMI format (0 : I2S, 1 : SPDIF)
    hdmiSetMode.format = 0;     // 2016-10-27 to fix noise.

    AUDIO_IMC_SendCmdParam (HDMI_CMD_SET_MODE, inputModule, sizeof (hdmiSetMode), &hdmiSetMode);

#ifdef CHIP_NAME_m19
#ifdef DISABLE_HBR_HDMI0_PORT
    {
        HdmiCmdSetHdmi0HbrMode setHdmi0HbrMode;

        if (hdmiSetMode.port == 0)
        {
            setHdmi0HbrMode.hdmi0_hbr_mode = 0;

            AUDIO_IMC_SendCmdParam (HDMI_CMD_SET_HDMI0_HBR_MODE, inputModule,
                sizeof (HdmiCmdSetHdmi0HbrMode), &setHdmi0HbrMode);
        }
    }
#endif
#endif
    return;
}

static ADEC_MODULE_ID _AUDIO_GetInputModule (AUD_DEV_INFO_T * alloc_dev,
    LX_AUD_DECODER_PARAM_T * pDecParam)
{
    ADEC_MODULE_ID inputModule = ADEC_MODULE_NOT_DEF;

    if (pDecParam->input == LX_AUD_INPUT_SYSTEM)
    {
        // if already alloceated, return it.
        inputModule = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_EXT_BUF);
        if (inputModule == ADEC_MODULE_NOT_DEF)
            inputModule =
                AUDIO_RM_AllocModule (ADEC_MOD_TYPE_EXT_BUF, ADEC_CORE_ARM, ADEC_MODULE_NOT_DEF);
    }
    else
    {
        // if already alloceated, return it.
        inputModule = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_SOURCE);
        if (inputModule == ADEC_MODULE_NOT_DEF)
        {
            inputModule = AUDIO_RM_GetModuleInputType (pDecParam->input);
            if (inputModule == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_ERROR ("Input[%d] is not available \n", pDecParam->input);
                return ADEC_MODULE_NOT_DEF;
            }

            inputModule = AUDIO_RM_AllocModule (ADEC_MOD_TYPE_SOURCE, ADEC_CORE_DSP0, inputModule);
        }
    }

    return inputModule;
}

/**
 * Set input parameters for audio decoder.
 *
 * @param 	allocDev		[in] a allocated decoder device.
 * @param 	pDecParam		[in] parameters to set.
 * @return 	input module.
 * @see		AUDIO_SetDecoderParam().
 */
ADEC_MODULE_ID _AUDIO_SetDecoderParam_Input (struct aud_decoder_info * info)
{
    ADEC_MODULE_ID inputModule = ADEC_MODULE_NOT_DEF;
    LX_AUD_DECODER_PARAM_T *pDecParam = &(info->decParam);

    //Get a input module from audio source
    inputModule = _AUDIO_GetInputModule (info->alloc_dev, pDecParam);
    if (inputModule == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("_AUDIO_GetInputModule[%d] failed \n", inputModule);
        return ADEC_MODULE_NOT_DEF;
    }

    //Set a input parameter for each audio input port.
    if (pDecParam->input == LX_AUD_INPUT_TP0 || pDecParam->input == LX_AUD_INPUT_TP1)
        _AUDIO_SetDecoderParam_Input_TP (inputModule, info, pDecParam);
    else if (pDecParam->input == LX_AUD_INPUT_ADC)
        _AUDIO_SetDecoderParam_Input_ADC (inputModule);
    else if ((pDecParam->input >= LX_AUD_INPUT_HDMI0) && (pDecParam->input <= LX_AUD_INPUT_HDMI3))
        _AUDIO_SetDecoderParam_Input_HDMI (inputModule, info, pDecParam);

    AUD_KDRV_PRINT ("inputModule = %d\n", inputModule);

    return inputModule;
}

SINT32 _AUDIO_SetDecoderParam_InsertReform (struct aud_decoder_info * info,
    LX_AUD_DECODER_PARAM_T * pDecParam)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID reformModule = ADEC_MODULE_NOT_DEF;
    LX_AUD_DECODER_PARAM_EXT_T *pDecInfoParamExt = NULL;

    ReformCmdSetParam setReformatterParam;
    pDecInfoParamExt = &(info->decParamExt);

    // Insert reformatter module
    if (pDecParam->codecType == LX_AUD_CODEC_AC3 ||
        pDecParam->codecType == LX_AUD_CODEC_AC4 ||
        (pDecParam->codecType == LX_AUD_CODEC_AAC && pDecInfoParamExt->param[2] == 0) ||
        pDecParam->codecType == LX_AUD_CODEC_DRA ||
        pDecParam->codecType == LX_AUD_CODEC_MP3 || pDecParam->codecType == LX_AUD_CODEC_OPUS)
    {
        reformModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_REFOMATTER);
        if (reformModule == ADEC_MODULE_NOT_DEF)
        {
            if (gbUseNewModule && gbUseDsp0NewModule)
            {
                if (pDecParam->codecType == LX_AUD_CODEC_AAC)
                    reformModule =
                        AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_REFOMATTER,
                        ADEC_CORE_NOT_DEF, "reform_ddt");
                else if (pDecParam->codecType == LX_AUD_CODEC_MP3)
                    reformModule =
                        AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_REFOMATTER,
                        ADEC_CORE_NOT_DEF, "reform_mp3");
                else if (pDecParam->codecType == LX_AUD_CODEC_AC3)
                    reformModule =
                        AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_REFOMATTER,
                        ADEC_CORE_NOT_DEF, "reform_ddc");
                else if (pDecParam->codecType == LX_AUD_CODEC_DRA)
                    reformModule =
                        AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_REFOMATTER,
                        ADEC_CORE_NOT_DEF, "reform_dra");
                else if (pDecParam->codecType == LX_AUD_CODEC_OPUS)
                    reformModule =
                        AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_REFOMATTER,
                        ADEC_CORE_NOT_DEF, "reform_opus");
                else if (pDecParam->codecType == LX_AUD_CODEC_AC4)
                    reformModule =
                        AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_REFOMATTER,
                        ADEC_CORE_NOT_DEF, "reform_ac4");
            }
            else
                reformModule =
                    AUDIO_RM_AllocModule (ADEC_MOD_TYPE_REFOMATTER, ADEC_CORE_NOT_DEF,
                    ADEC_MODULE_NOT_DEF);

            if (reformModule != ADEC_MODULE_NOT_DEF)
            {
                retVal =
                    AUDIO_CM_InsertModuleLast (info->alloc_dev, reformModule, AUD_BUFFER_TYPE_NONE);
                if (retVal < RET_OK)
                {
                    AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", retVal);
                    return RET_ERROR;
                }
            }
            else
            {
                AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", ADEC_MOD_TYPE_REFOMATTER);
                return RET_ERROR;
            }
        }

        // reformatter setting
        if (IS_OLD_MODULE (reformModule))
        {
            setReformatterParam.codec_type = _AUDIO_ConvertMediaType (pDecParam->codecType);
            AUDIO_IMC_SendCmdParam (REFORM_CMD_SET_PARAM, reformModule,
                sizeof (setReformatterParam), &setReformatterParam);
        }
    }

    return RET_OK;
}

SINT32 _AUDIO_SetDecoderParam_InsertSineGen (struct aud_decoder_info * info,
    LX_AUD_DECODER_PARAM_T * pDecParam)
{
    ADEC_MODULE_ID sineGenModule = ADEC_MODULE_NOT_DEF;

    sineGenModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_BYPASS);
    if (sineGenModule == ADEC_MODULE_NOT_DEF)
    {
        if (gbUseNewModule && gbUseDsp0NewModule)
        {
            sineGenModule =
                AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_BYPASS, ADEC_CORE_DSP0, "sinegen");
        }
        else
            return RET_OK;
    }

    // insert sinegen module
    if (AUDIO_CM_InsertModuleLast (info->alloc_dev, sineGenModule, AUD_BUFFER_TYPE_NONE) != RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", sineGenModule);
        return RET_ERROR;
    }

    AUD_KDRV_INFO ("sineGenModule = %d\n", sineGenModule);

    return RET_OK;
}

SINT32 _AUDIO_SetDecoderParam_InsertInput (AUD_DEV_INFO_T * alloc_dev,
    LX_AUD_DECODER_PARAM_T * pDecParam, ADEC_MODULE_ID inputModule)
{
    ADEC_MODULE_ID headModule = ADEC_MODULE_NOT_DEF;
    AUD_BUFFER_TYPE_T bufType = AUD_BUFFER_TYPE_NONE;
    ADEC_BUF_T *pWriterStruct = NULL;

    SINT32 retVal = RET_ERROR;

    // Connect input module to decoder module
    if (pDecParam->input == LX_AUD_INPUT_SYSTEM)
    {
        bufType = AUD_BUFFER_TYPE_CPB;
        retVal = AUDIO_CM_InsertModuleFirst (alloc_dev, inputModule, bufType);
        if (retVal != RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleFirst(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }

        pWriterStruct = AUDIO_SearchBufferWriter (alloc_dev, TRUE);
        if (pWriterStruct == NULL)
        {
            AUD_KDRV_ERROR ("Feed : pWriterStruct is NULL !!!\n");
            return RET_ERROR;
        }

        pWriterStruct->init (pWriterStruct);
    }
    else
    {
        headModule = AUDIO_CM_FindHeadModule (alloc_dev);
        if (headModule == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("headModule(%d) module is invalid!!!\n", headModule);
            return RET_ERROR;
        }

        retVal = AUDIO_RM_AddModule (alloc_dev, inputModule);
        if (retVal != RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_AddModule(%d) failed(%d)!!!\n", inputModule, retVal);
            return RET_ERROR;
        }

        retVal = AUDIO_CM_ConnectModules (alloc_dev, inputModule, headModule, bufType);
        if (retVal != RET_OK)
        {
            AUDIO_RM_RemoveModule (alloc_dev, inputModule);
            AUD_KDRV_ERROR ("AUDIO_CM_ConnectModules(%d.%d) failed(%d)!!!\n", inputModule,
                headModule, retVal);
            return RET_ERROR;
        }
    }

    return RET_OK;
}

void _AUDIO_SetClockSource (struct aud_decoder_info *info, LX_AUD_DECODER_PARAM_T * pDecParam,
    ADEC_MODULE_ID inputModule)
{
    LX_AUD_CLOCK_SRC_T ui8AdecClockSrc = LX_AUD_CLOCK_DTV0;
    LX_AUD_MASTER_IEC_OUT_T spdifOutput = LX_AUD_MASTER_IEC_OUT_PCM;
    AUD_INT_T interrupt = AUD_INT_NOTDEF;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    if (pDecParam->input == LX_AUD_INPUT_SIF)
    {
        //Set a SPDIF main audio source, SPDIF output type and DTO interrupt source.
        ui8AdecClockSrc = LX_AUD_CLOCK_ATV;
        spdifOutput = LX_AUD_MASTER_IEC_OUT_PCM;
        interrupt = AUD_INT_PCM;
    }
    else if ((pDecParam->input >= LX_AUD_INPUT_HDMI0 && pDecParam->input <= LX_AUD_INPUT_HDMI3))
    {
        //Set a SPDIF main audio source, SPDIF output type and DTO interrupt source.
        if (pDecParam->codecType != LX_AUD_CODEC_PCM)
            spdifOutput = LX_AUD_MASTER_IEC_OUT_ES;
        else
            spdifOutput = LX_AUD_MASTER_IEC_OUT_PCM;

        if (inputModule == ADEC_MODULE_HDMI_IN_0)
        {
            ui8AdecClockSrc = LX_AUD_CLOCK_HDMI0;
            interrupt = AUD_INT_HDMIIN0;
        }
        else
        {
            ui8AdecClockSrc = LX_AUD_CLOCK_HDMI1;
            interrupt = AUD_INT_HDMIIN1;
        }
    }
    else if (pDecParam->input == LX_AUD_INPUT_ADC)
    {
        //Set a SPDIF main audio source, SPDIF output type and DTO interrupt source.
        ui8AdecClockSrc = LX_AUD_CLOCK_ADC;
        spdifOutput = LX_AUD_MASTER_IEC_OUT_PCM;
        interrupt = AUD_INT_PCM;
    }
    else if ((pDecParam->input == LX_AUD_INPUT_TP0) || (pDecParam->input == LX_AUD_INPUT_TP1))
    {
        ui8AdecClockSrc =
            (pDecParam->input == LX_AUD_INPUT_TP0) ? LX_AUD_CLOCK_DTV0 : LX_AUD_CLOCK_DTV1;
        spdifOutput = LX_AUD_MASTER_IEC_OUT_ES;
        interrupt = AUD_INT_PCM;
    }
    else
    {
        ui8AdecClockSrc = (pDecParam->useWallClock) ? LX_AUD_CLOCK_GSTC1 : LX_AUD_CLOCK_GSTC0;
        spdifOutput = LX_AUD_MASTER_IEC_OUT_ES;
        interrupt = AUD_INT_PCM;
    }

    info->inputClockSrc = ui8AdecClockSrc;
    info->inputInt = interrupt;

#ifndef _AUDIO_FPGA_TEST
    //Set default PCM frequency to 48Khz and main audio clock source and SPDIF default output to DSP
    if (alloc_dev->index == _gMainAudioIndex)
    {
        (void) MIXED_IP_AUDIO_SetClockSource (LX_AUD_SAMPLING_FREQ_48_KHZ, ui8AdecClockSrc,
            spdifOutput);
    }
#endif

    AUD_KDRV_DEBUG ("index(%d) main index(%d) input(%d) clock source(%d)\n", alloc_dev->index,
        _gMainAudioIndex, pDecParam->input, info->inputClockSrc);

    return;
}

static UINT8 _AUDIO_SetChannelMode_PCM (DecEvtESDecInfoParam * pEsInfoParam,
    LX_AUD_DECODED_INFO_T * pDecodedInfo)
{
    UINT8 channelNum = 0;

    switch (pEsInfoParam->channel_mode)
    {
        case PCMDEC_CHANNELMODE_1CH:
            channelNum = 1;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MONO;
            break;

        case PCMDEC_CHANNELMODE_2CH:
            channelNum = 2;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_STEREO;
            break;

        case PCMDEC_CHANNELMODE_3CH:
            channelNum = 3;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        case PCMDEC_CHANNELMODE_4CH:
            channelNum = 4;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        case PCMDEC_CHANNELMODE_5CH:
            channelNum = 5;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        case PCMDEC_CHANNELMODE_6CH:
            channelNum = 6;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        default:
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_UNKNOWN;
            break;
    }

    return channelNum;
}

static UINT8 _AUDIO_SetChannelMode_AC3 (DecEvtESDecInfoParam * pEsInfoParam,
    LX_AUD_DECODED_INFO_T * pDecodedInfo)
{
    UINT8 channelNum = 0;

    switch (pEsInfoParam->channel_mode)
    {
        case MS10DDC_CHANNELMODE_DUAL_MONO:
            channelNum = 2;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_DUAL_MONO;
            break;

        case MS10DDC_CHANNELMODE_MONO_CENTER:
            channelNum = 1;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MONO;
            break;

        case MS10DDC_CHANNELMODE_STEREO:
            channelNum = 2;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_STEREO;
            break;

        case MS10DDC_CHANNELMODE_3_0_CHANNEL:
        case MS10DDC_CHANNELMODE_2_1_CHANNEL:
            channelNum = 3;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        case MS10DDC_CHANNELMODE_3_1_CHANNEL:
        case MS10DDC_CHANNELMODE_2_2_CHANNEL:
            channelNum = 4;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        case MS10DDC_CHANNELMODE_3_2_CHANNEL:
            channelNum = 6;     //5.1ch
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        default:
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_UNKNOWN;
            break;
    }

    return channelNum;
}

static UINT8 _AUDIO_SetChannelMode_DRA (DecEvtESDecInfoParam * pEsInfoParam,
    LX_AUD_DECODED_INFO_T * pDecodedInfo)
{
    UINT8 channelNum = 0;

    switch (pEsInfoParam->channel_mode)
    {
        case DRADEC_CHANNELMODE_1_0_CHANNEL:
            channelNum = 1;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_CH_MODE_MONO;
            break;

        case DRADEC_CHANNELMODE_1_1_CHANNEL:
            channelNum = 2;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_CH_MODE_MONO;
            break;

        case DRADEC_CHANNELMODE_2_0_CHANNEL:
            channelNum = 2;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_CH_MODE_STEREO;
            break;

        case DRADEC_CHANNELMODE_2_1_CHANNEL:
            channelNum = 3;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_CH_MODE_2_1_FL_FR_LFE;
            break;

        case DRADEC_CHANNELMODE_3_0_CHANNEL:
            channelNum = 3;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_CH_MODE_3_0_FL_FR_RC;
            break;

        case DRADEC_CHANNELMODE_3_1_CHANNEL:
            channelNum = 4;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_CH_MODE_3_1_FL_FR_RC_LFE;
            break;

        case DRADEC_CHANNELMODE_4_0_CHANNEL:
            channelNum = 4;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_CH_MODE_4_0_FL_FR_RL_RR;
            break;

        case DRADEC_CHANNELMODE_4_1_CHANNEL:
            channelNum = 5;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_CH_MODE_4_1_FL_FR_RL_RR_LFE;
            break;

        case DRADEC_CHANNELMODE_5_0_CHANNEL:
            channelNum = 5;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_CH_MODE_5_0_FL_FR_FC_RL_RR;
            break;

        case DRADEC_CHANNELMODE_5_1_CHANNEL:
            channelNum = 6;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_CH_MODE_5_1_FL_FR_FC_RL_RR_LFE;
            break;

        default:
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_UNKNOWN;
            break;
    }

    return channelNum;
}

static UINT8 _AUDIO_SetChannelMode_MP3 (DecEvtESDecInfoParam * pEsInfoParam,
    LX_AUD_DECODED_INFO_T * pDecodedInfo)
{
    UINT8 channelNum = 0;

    switch (pEsInfoParam->channel_mode)
    {
        case MP3DEC_CHANNELMODE_STEREO:
            channelNum = 2;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_STEREO;
            break;

        case MP3DEC_CHANNELMODE_JOINT_STEREO:
            channelNum = 2;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_JOINT_STEREO;
            break;

        case MP3DEC_CHANNELMODE_DUAL_MONO:
            channelNum = 2;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_DUAL_MONO;
            break;

        case MP3DEC_CHANNELMODE_MONO:
            channelNum = 1;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MONO;
            break;

        default:
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_UNKNOWN;
            break;
    }

    return channelNum;
}

static UINT8 _AUDIO_SetChannelMode_WMAPRO (DecEvtESDecInfoParam * pEsInfoParam,
    LX_AUD_DECODED_INFO_T * pDecodedInfo)
{
    UINT8 channelNum = 0;

    switch (pEsInfoParam->channel_mode)
    {
        case WMADEC_CHANNELMODE_STEREO:
            channelNum = 2;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_STEREO;
            break;

        case WMADEC_CHANNELMODE_MONO:
            channelNum = 1;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MONO;
            break;

        case WMADEC_CHANNELMODE_THREE:
            channelNum = 3;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        case WMADEC_CHANNELMODE_BACK:
        case WMADEC_CHANNELMODE_QUAD:
            channelNum = 4;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        case WMADEC_CHANNELMODE_5:
            channelNum = 5;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        case WMADEC_CHANNELMODE_5DOT1:
            channelNum = 6;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        case WMADEC_CHANNELMODE_6DOT1:
            channelNum = 7;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        case WMADEC_CHANNELMODE_7DOT1:
            channelNum = 8;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        default:
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_UNKNOWN;
            break;
    }

    return channelNum;
}

static UINT8 _AUDIO_SetChannelMode_VORBIS (DecEvtESDecInfoParam * pEsInfoParam,
    LX_AUD_DECODED_INFO_T * pDecodedInfo)
{
    UINT8 channelNum = 0;

    switch (pEsInfoParam->channel_mode)
    {
        case OGGDEC_CHANNELMODE_1CH:
            channelNum = 1;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MONO;
            break;

        case OGGDEC_CHANNELMODE_2CH:
            channelNum = 2;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_STEREO;
            break;

        default:
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_UNKNOWN;
            break;
    }

    return channelNum;
}

static UINT8 _AUDIO_SetChannelMode_AMR_WB (DecEvtESDecInfoParam * pEsInfoParam,
    LX_AUD_DECODED_INFO_T * pDecodedInfo)
{
    UINT8 channelNum = 0;

    switch (pEsInfoParam->channel_mode)
    {
        case AMRWBDEC_CHANNELMODE_MONO:
            channelNum = 1;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MONO;
            break;

        default:
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_UNKNOWN;
            break;
    }

    return channelNum;
}

static UINT8 _AUDIO_SetChannelMode_AMR_NB (DecEvtESDecInfoParam * pEsInfoParam,
    LX_AUD_DECODED_INFO_T * pDecodedInfo)
{
    UINT8 channelNum = 0;

    switch (pEsInfoParam->channel_mode)
    {
        case AMRNBDEC_CHANNELMODE_MONO:
            channelNum = 1;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MONO;
            break;

        default:
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_UNKNOWN;
            break;
    }

    return channelNum;
}

static UINT8 _AUDIO_SetChannelMode_FLAC (DecEvtESDecInfoParam * pEsInfoParam,
    LX_AUD_DECODED_INFO_T * pDecodedInfo)
{
    UINT8 channelNum = 0;

    switch (pEsInfoParam->channel_mode)
    {
        case FLACDEC_CHANNELMODE_1CH:
            channelNum = 1;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MONO;
            break;

        case FLACDEC_CHANNELMODE_2CH:
            channelNum = 2;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_STEREO;
            break;

        case FLACDEC_CHANNELMODE_3CH:
            channelNum = 3;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        case FLACDEC_CHANNELMODE_4CH:
            channelNum = 4;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        case FLACDEC_CHANNELMODE_5CH:
            channelNum = 5;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        case FLACDEC_CHANNELMODE_6CH:
            channelNum = 6;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        case FLACDEC_CHANNELMODE_7CH:
            channelNum = 7;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        case FLACDEC_CHANNELMODE_8CH:
            channelNum = 8;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        default:
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_UNKNOWN;
            break;
    }

    return channelNum;
}

static UINT8 _AUDIO_SetChannelMode_AAC_For_MS10 (DecEvtESDecInfoParam * pEsInfoParam,
    LX_AUD_DECODED_INFO_T * pDecodedInfo)
{
    UINT8 channelNum = 0;

    switch (pEsInfoParam->channel_mode)
    {
        case _MS10DDT_CHANNELMODE_MONO:
            channelNum = 1;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MONO;
            break;

        case _MS10DDT_CHANNELMODE_PARAMETRIC_STEREO:
        case _MS10DDT_CHANNELMODE_STEREO:
            channelNum = 2;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_STEREO;
            break;

        case _MS10DDT_CHANNELMODE_DUAL_CHANNEL:
            channelNum = 2;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_DUAL_MONO;
            break;

        case _MS10DDT_CHANNELMODE_3_CHANNEL_FRONT:
        case _MS10DDT_CHANNELMODE_3_CHANNEL_SURR:
        case _MS10DDT_CHANNELMODE_2_1_STEREO:
            channelNum = 3;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        case _MS10DDT_CHANNELMODE_4_CHANNEL_2SURR:
        case _MS10DDT_CHANNELMODE_4_CHANNEL_1SURR:
        case _MS10DDT_CHANNELMODE_3_1_CHANNEL_FRONT:
        case _MS10DDT_CHANNELMODE_3_1_CHANNEL_SURR:
            channelNum = 4;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        case _MS10DDT_CHANNELMODE_5_CHANNEL:
        case _MS10DDT_CHANNELMODE_4_1_CHANNEL_2SURR:
        case _MS10DDT_CHANNELMODE_4_1_CHANNEL_1SURR:
            channelNum = 5;
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        case _MS10DDT_CHANNELMODE_5_1_CHANNEL:
            channelNum = 6;     //AAC 5.1 Ch. -> Not support for dual decoding.
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_MULTI;
            break;

        default:
            pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_UNKNOWN;
            break;
    }

    return channelNum;
}

/**
 * Set a audio channel mode from decoded information.
 *
 * @param 	pEsInfoParam	[in] decoder ES info from decoder.
 * @param 	pDecodedInfo	[in] decoded ES info for notity.
 * @return 	Channel Number.
 * @see		_AUDIO_DecodedInfoCb().
 */
UINT8 _AUDIO_SetChannelMode (DecEvtESDecInfoParam * pEsInfoParam,
    LX_AUD_DECODED_INFO_T * pDecodedInfo)
{
    UINT8 channelNum = 2;

    LX_AUD_CODEC_T adecFormat;

    adecFormat = _AUDIO_ConvertCodecType (pEsInfoParam->media_type);

    //Set a default audio channel number and mode.
    pDecodedInfo->esInfo.audioMode = LX_AUD_DECODER_MODE_STEREO;

    if (adecFormat == LX_AUD_CODEC_PCM)
        channelNum = _AUDIO_SetChannelMode_PCM (pEsInfoParam, pDecodedInfo);
    else if (adecFormat == LX_AUD_CODEC_AC3 || adecFormat == LX_AUD_CODEC_AAC
        || adecFormat == LX_AUD_CODEC_AC4)
    {
        //Check a chip revision and AAC Audio Codec.
        if (lx_chip () == LX_CHIP_L18F && adecFormat == LX_AUD_CODEC_AAC)
            channelNum = _AUDIO_SetChannelMode_AAC_For_MS10 (pEsInfoParam, pDecodedInfo);
        else
            channelNum = _AUDIO_SetChannelMode_AC3 (pEsInfoParam, pDecodedInfo);
    }
    else if (adecFormat == LX_AUD_CODEC_DRA)
        channelNum = _AUDIO_SetChannelMode_DRA (pEsInfoParam, pDecodedInfo);
    else if (adecFormat == LX_AUD_CODEC_MP3)
        channelNum = _AUDIO_SetChannelMode_MP3 (pEsInfoParam, pDecodedInfo);
    else if (adecFormat == LX_AUD_CODEC_WMA_PRO)
        channelNum = _AUDIO_SetChannelMode_WMAPRO (pEsInfoParam, pDecodedInfo);
    else if (adecFormat == LX_AUD_CODEC_VORBIS)
        channelNum = _AUDIO_SetChannelMode_VORBIS (pEsInfoParam, pDecodedInfo);
    else if (adecFormat == LX_AUD_CODEC_AMR_WB)
        channelNum = _AUDIO_SetChannelMode_AMR_WB (pEsInfoParam, pDecodedInfo);
    else if (adecFormat == LX_AUD_CODEC_AMR_NB)
        channelNum = _AUDIO_SetChannelMode_AMR_NB (pEsInfoParam, pDecodedInfo);
    else if (adecFormat == LX_AUD_CODEC_FLAC)
        channelNum = _AUDIO_SetChannelMode_FLAC (pEsInfoParam, pDecodedInfo);

    return channelNum;
}

SINT32 _AUDIO_SetDecoderParamExt_Codec (struct aud_decoder_info * pDecInfo,
    LX_AUD_DECODER_PARAM_EXT_T * pDecParamExt)
{
    SINT32 decIndex = 0;
    UINT32 i = 0;
    LX_AUD_DECODER_PARAM_EXT_T *pDecInfoParamExt = NULL;
    AUD_DEV_INFO_T *alloc_dev = pDecInfo->alloc_dev;

    decIndex = alloc_dev->index;
    if ((decIndex < 0) || (decIndex >= DEV_DEC_NUM))
    {
        AUD_KDRV_DEBUG_TMP ("decoder index(%d) is invalid!!!\n", decIndex);
        return RET_ERROR;
    }

    if (pDecParamExt->ui32NumOfParam > NUM_OF_CODEC_MAX_INFO)
    {
        AUD_KDRV_NOTI ("numOfParam(%d) is invalid!!!\n", pDecParamExt->ui32NumOfParam);
        return RET_INVALID_PARAMS;
    }

    pDecInfoParamExt = &pDecInfo->decParamExt;

    pDecInfoParamExt->codecType = pDecParamExt->codecType;
    pDecInfoParamExt->ui32NumOfParam = pDecParamExt->ui32NumOfParam;
    for (i = 0; i < pDecParamExt->ui32NumOfParam; i++)
    {
        pDecInfoParamExt->param[i] = pDecParamExt->param[i];
        AUD_KDRV_DEBUG ("%s(param[%d] %d)\n", strCodecTypeName[pDecInfoParamExt->codecType], i,
            pDecInfoParamExt->param[i]);
    }

    // Set isDecATMOS
    {
        LX_AUD_DECODED_INFO_T *pDecodedInfo = &(pDecInfo->decodedInfo);

        if ((pDecParamExt->codecType == LX_AUD_CODEC_AC3
                || pDecParamExt->codecType == LX_AUD_CODEC_AC4)
            && (pDecodedInfo->esInfo.ac3ESInfo.ATMOS == TRUE))
        {
            ADEC_MODULE_ID decoderModule = ADEC_MODULE_NOT_DEF;

            decoderModule = AUDIO_RM_FindModuleType (pDecInfo->alloc_dev, ADEC_MOD_TYPE_DECODER);
            if (decoderModule != ADEC_MODULE_NOT_DEF)
            {
                if (pDecParamExt->codecType == LX_AUD_CODEC_AC3)
                    _AUDIO_SetDolbyDecoderParam_AC3 (pDecInfo, decoderModule);
                else
                    _AUDIO_SetDolbyDecoderParam_AC4 (pDecInfo, decoderModule);
            }
        }
    }

    return RET_OK;
}

void _AUDIO_SetDolbyDecoderParam (struct aud_decoder_info *pDecInfo)
{
    LX_AUD_DECODER_PARAM_T *pDecParam = &(pDecInfo->decParam);
    ADEC_MODULE_ID decoderModule = ADEC_MODULE_NOT_DEF;

    decoderModule = AUDIO_RM_FindModuleType (pDecInfo->alloc_dev, ADEC_MOD_TYPE_DECODER);

    if (decoderModule != ADEC_MODULE_NOT_DEF)
    {
        if (pDecParam->codecType == LX_AUD_CODEC_AC3)
            _AUDIO_SetDolbyDecoderParam_AC3 (pDecInfo, decoderModule);
        else if (pDecParam->codecType == LX_AUD_CODEC_AC4)
            _AUDIO_SetDolbyDecoderParam_AC4 (pDecInfo, decoderModule);
    }
}
