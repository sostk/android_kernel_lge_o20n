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

#include <linux/module.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <sound/soc.h>
#include <sound/pcm_params.h>

#include "os_util.h"
#include "base_device.h"
#include "debug_util.h"

#include "audio_drv.h"
#include "hal.h"
#include "decoder.h"
#include "renderer.h"
#include "master.h"
#include "linux/linuxtv-ext-ver.h"
#include "linux/alsa-ext/alsa-ext-adec.h"
#include "linux/alsa-ext/alsa-ext-hdmi.h"
#include "linux/alsa-ext/alsa-ext-adc.h"
#include "alsa_decoder.h"
#include "alsa_support_sndout.h"
#include "alsa_debug.h"
#include "log.h"
#include "hdmi_kapi.h"

logm_define (alsa_dec, log_level_info);
#define trace(fmt,args...)  logm_trace(alsa_dec,fmt,##args)
#define debug(fmt,args...)  logm_debug(alsa_dec,fmt,##args)
#define info(fmt,args...)   logm_info(alsa_dec,fmt,##args)
#define noti(fmt,args...)   logm_noti(alsa_dec,fmt,##args)
#define warn(fmt,args...)   logm_warning(alsa_dec,fmt,##args)
#define error(fmt,args...)  logm_error(alsa_dec,fmt,##args)

#define ALSA_ADEC_INT_MAX (0x7FFFFFFF)

#define ALSA_HDMI_IN_MAX (4)
#define ALSA_ADC_IN_MAX (0xFF)

#define ALSA_GROUP_INDEX_MAX    (0x20)

ALSA_DECODER_INFO_T decoder_info[ALSA_ADEC_MAX];
ALSA_RENDERER_INFO_T renderer_info[ALSA_ADEC_MAX];
ALSA_RENDERER_INFO_T es_renderer_info[ALSA_ADEC_MAX];
bool alsa_decoder_ad_on_off;

static int alsa_decoder_count;
static int alsa_mixer_count;

static int ottmode_enable;
static int atmos_locking_enable;

static int atmos_decoding_enable = TRUE;

static int main_audio_index = -1;
static ALSA_ADC_INFO_T adc_info = { 0, ALSA_ADC_IN_MAX, 1 };

static LX_HDMI_AUDIO_TYPE_T lx_hdmi_audio_type[ALSA_HDMI_IN_MAX] = { };

extern AUD_MASTER_INFO_T _gMasterInfo;
extern void adjust_input_ad_gain (int index, bool prev_ad_on, bool ad_on);

extern int AUDIO_OpenDecoder (struct aud_decoder_info *info, UINT32 devIndex);
extern int AUDIO_CloseDecoder (struct aud_decoder_info *info);
extern SINT32 AUDIO_SetDecoderParam (struct aud_decoder_info *info,
    LX_AUD_DECODER_PARAM_T * pDecParam);
extern struct aud_decoder_info *kcontrol_decoder_open (int index);
extern struct aud_renderer_info *kcontrol_renderer_open (int index);
extern SINT32 kcontrol_decoder_close (struct aud_decoder_info *decoder_info);
extern SINT32 kcontrol_renderer_close (struct aud_renderer_info *renderer_info);
extern SINT32 AUDIO_SetTrickPlayMode (struct aud_renderer_info *info, UINT32 trickSpeed);
extern SINT32 AUDIO_SetADCInputPort (UINT32 adcInputPort);
extern SINT32 AUDIO_SetLipsyncConfig (struct aud_renderer_info *info,
    LX_AUD_RENDER_CONFIG_LIPSYNC_T * pConfigLipsync);
extern SINT32 AUDIO_EnableLipsync (struct aud_renderer_info *info, UINT32 bOnOff);
extern SINT32 AUDIO_SetDolbyOTTMode (LX_AUD_MASTER_DOLBY_OTT_MODE_T * setOTTMode);
extern SINT32 AUDIO_SetProtectMode (struct aud_renderer_info *info, UINT32 bOnOff);

#ifdef INCLUDE_KDRV_HDMI20
#ifdef HAVE_EARC
extern int KDRV_HDMI21_HAL_Rx_GetAudioInfo (UINT8 port, LX_HDMI_AUDIO_INFO_T * pHdmiAudioInfo,
    int size);
extern int KDRV_HDMI21_HAL_Rx_GetAudioCopyInfo (UINT8 port, LX_HDMI_AUDIO_COPY_T * pHdmiCopyInfo,
    int size);
extern int KDRV_HDMI21_HAL_Rx_Set_AudioMute (UINT8 port, LX_HDMI_MUTE_CTRL_T * pMuteCtrl, int size);
extern int KDRV_HDMI21_HAL_Rx_GetAudioACRInfo (UINT8 port,
    LX_HDMI_AUDIO_INFO_ACR_T * pHdmiAudioInfoAcr, int size);
#else
extern int KDRV_HDMI20_HAL_Rx_GetAudioInfo (UINT8 port, LX_HDMI_AUDIO_INFO_T * pHdmiAudioInfo,
    int size);
extern int KDRV_HDMI20_HAL_Rx_GetAudioCopyInfo (UINT8 port, LX_HDMI_AUDIO_COPY_T * pHdmiCopyInfo,
    int size);
extern int KDRV_HDMI20_HAL_Rx_Set_AudioMute (UINT8 port, LX_HDMI_MUTE_CTRL_T * pMuteCtrl, int size);
extern int KDRV_HDMI20_HAL_Rx_GetAudioAcrInfo (UINT8 port,
    LX_HDMI_AUDIO_INFO_ACR_T * pHdmiAudioInfoAcr, int size);
#endif
#endif

static int hdmi_get_audioinfo (UINT8 port, LX_HDMI_AUDIO_INFO_T * pHdmiAudioInfo, int size)
{
#ifdef INCLUDE_KDRV_HDMI20
#ifdef HAVE_EARC
    return KDRV_HDMI21_HAL_Rx_GetAudioInfo (port, pHdmiAudioInfo, size);
#else
    return KDRV_HDMI20_HAL_Rx_GetAudioInfo (port, pHdmiAudioInfo, size);
#endif
#else
    return 0;
#endif
}

static int hdmi_get_audiocopyinfo (UINT8 port, LX_HDMI_AUDIO_COPY_T * pHdmiCopyInfo, int size)
{
#ifdef INCLUDE_KDRV_HDMI20
#ifdef HAVE_EARC
    return KDRV_HDMI21_HAL_Rx_GetAudioCopyInfo (port, pHdmiCopyInfo, size);
#else
    return KDRV_HDMI20_HAL_Rx_GetAudioCopyInfo (port, pHdmiCopyInfo, size);
#endif
#else
    return 0;
#endif
}

static int hdmi_set_audiomute (UINT8 port, LX_HDMI_MUTE_CTRL_T * pMuteCtrl, int size)
{
#ifdef INCLUDE_KDRV_HDMI20
#ifdef HAVE_EARC
    return KDRV_HDMI21_HAL_Rx_Set_AudioMute (port, pMuteCtrl, size);
#else
    return KDRV_HDMI20_HAL_Rx_Set_AudioMute (port, pMuteCtrl, size);
#endif
#else
    return 0;
#endif
}

static int hdmi_get_audioacrinfo (UINT8 port, LX_HDMI_AUDIO_INFO_ACR_T * pHdmiAudioInfoAcr,
    int size)
{
#ifdef INCLUDE_KDRV_HDMI20
#ifdef HAVE_EARC
    return KDRV_HDMI21_HAL_Rx_GetAudioACRInfo (port, pHdmiAudioInfoAcr, size);
#else
    return KDRV_HDMI20_HAL_Rx_GetAudioAcrInfo (port, pHdmiAudioInfoAcr, size);
#endif
#else
    return 0;
#endif
}

static LX_AUD_CODEC_T decoder_convert_codec (adec_src_codec_ext_type_t codec)
{
    LX_AUD_CODEC_T lx_codec;

    switch (codec)
    {
        case ADEC_SRC_CODEC_PCM:
        case ADEC_SRC_CODEC_SIF:
        case ADEC_SRC_CODEC_SIF_BTSC:
        case ADEC_SRC_CODEC_SIF_A2:
            lx_codec = LX_AUD_CODEC_PCM;
            break;

        case ADEC_SRC_CODEC_AC3:
        case ADEC_SRC_CODEC_EAC3:
        case ADEC_SRC_CODEC_EAC3_ATMOS:
            lx_codec = LX_AUD_CODEC_AC3;
            break;

        case ADEC_SRC_CODEC_AC4:
        case ADEC_SRC_CODEC_AC4_ATMOS:
            lx_codec = LX_AUD_CODEC_AC4;
            break;

        case ADEC_SRC_CODEC_MAT:
        case ADEC_SRC_CODEC_MAT_ATMOS:
        case ADEC_SRC_CODEC_TRUEHD:
        case ADEC_SRC_CODEC_TRUEHD_ATMOS:
            lx_codec = LX_AUD_CODEC_MAT;
            break;

        case ADEC_SRC_CODEC_AAC:
        case ADEC_SRC_CODEC_HEAAC:
            lx_codec = LX_AUD_CODEC_AAC;
            break;

        case ADEC_SRC_CODEC_MPEG:
            lx_codec = LX_AUD_CODEC_MP3;
            break;

        case ADEC_SRC_CODEC_MPEG_H:
            lx_codec = LX_AUD_CODEC_MPEG_H;
            break;

        case ADEC_SRC_CODEC_DRA:
            lx_codec = LX_AUD_CODEC_DRA;
            break;

        case ADEC_SRC_CODEC_DTS:
        case ADEC_SRC_CODEC_DTS_HD_MA:
        case ADEC_SRC_CODEC_DTS_EXPRESS:
        case ADEC_SRC_CODEC_DTS_CD:
            lx_codec = LX_AUD_CODEC_UNKNOWN;
            break;

        default:
            lx_codec = LX_AUD_CODEC_AC3;
            break;
    }

    return lx_codec;
}

static adec_src_codec_ext_type_t decoder_convert_lxcodec (int index)
{
    adec_src_codec_ext_type_t codec;

    ALSA_DECODER_INFO_T *dec = NULL;

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];

    if (!dec->is_open)
    {
        error ("can not find audio decoder.\n");
        return -1;
    }

    if (dec->dec_info == NULL)
    {
        error ("dec_info is null.\n");
        return -1;
    }

    switch (dec->dec_info->decodedInfo.codecType)
    {
        case LX_AUD_CODEC_PCM:
            if (dec->codec != ADEC_SRC_CODEC_PCM)
                codec = dec->codec;
            else
                codec = ADEC_SRC_CODEC_PCM;
            break;

        case LX_AUD_CODEC_AC3:
            if (dec->dec_info->codecDetailType == LX_AUD_CODEC_DETAIL_ATMOS)
                codec = ADEC_SRC_CODEC_EAC3_ATMOS;
            else if (dec->dec_info->codecDetailType == LX_AUD_CODEC_DETAIL_EAC3)
                codec = ADEC_SRC_CODEC_EAC3;
            else
                codec = ADEC_SRC_CODEC_AC3;
            break;

        case LX_AUD_CODEC_AC4:
            if (dec->dec_info->codecDetailType == LX_AUD_CODEC_DETAIL_ATMOS)
                codec = ADEC_SRC_CODEC_AC4_ATMOS;
            else
                codec = ADEC_SRC_CODEC_AC4;
            break;

        case LX_AUD_CODEC_MAT:
            if (dec->dec_info->codecDetailType == LX_AUD_CODEC_DETAIL_TRUE_HD_ATMOS)
                codec = ADEC_SRC_CODEC_TRUEHD_ATMOS;
            else if (dec->dec_info->codecDetailType == LX_AUD_CODEC_DETAIL_MAT_ATMOS)
                codec = ADEC_SRC_CODEC_MAT_ATMOS;
            else if (dec->dec_info->codecDetailType == LX_AUD_CODEC_DETAIL_TRUE_HD)
                codec = ADEC_SRC_CODEC_TRUEHD;
            else
                codec = ADEC_SRC_CODEC_MAT;
            break;

        case LX_AUD_CODEC_AAC:
            if (dec->dec_info->codecDetailType == LX_AUD_CODEC_DETAIL_AAC)
                codec = ADEC_SRC_CODEC_AAC;
            else
                codec = ADEC_SRC_CODEC_HEAAC;
            break;

        case LX_AUD_CODEC_MP3:
            codec = ADEC_SRC_CODEC_MPEG;
            break;

        case LX_AUD_CODEC_MPEG_H:
            codec = ADEC_SRC_CODEC_MPEG_H;
            break;

        case LX_AUD_CODEC_DRA:
            codec = ADEC_SRC_CODEC_DRA;
            break;

        default:
            codec = ADEC_SRC_CODEC_UNKNOWN;
            break;
    }

    return codec;
}

static LX_AUD_INPUT_T decoder_convert_input (adec_src_port_index_ext_type_t input)
{
    LX_AUD_INPUT_T lx_input;

    switch (input)
    {
        case ADEC_SRC_ATP0:
            lx_input = LX_AUD_INPUT_TP0;
            break;
        case ADEC_SRC_ATP1:
            lx_input = LX_AUD_INPUT_TP1;
            break;
        case ADEC_SRC_ADC:
            lx_input = LX_AUD_INPUT_ADC;
            break;
        case ADEC_SRC_AAD:
            lx_input = LX_AUD_INPUT_SIF;
            break;
        case ADEC_SRC_HDMI_PORT0:
        case ADEC_SRC_HDMI_DEFAULT:
            lx_input = LX_AUD_INPUT_HDMI0;
            break;
        case ADEC_SRC_HDMI_PORT1:
            lx_input = LX_AUD_INPUT_HDMI1;
            break;
        case ADEC_SRC_HDMI_PORT2:
            lx_input = LX_AUD_INPUT_HDMI2;
            break;
        case ADEC_SRC_HDMI_PORT3:
            lx_input = LX_AUD_INPUT_HDMI3;
            break;
        default:
            lx_input = LX_AUD_INPUT_NONE;
            break;
    }

    return lx_input;
}

static LX_AUD_TRICK_MODE_T decoder_convert_trickmode (adec_trick_mode_ext_type_t trick)
{
    LX_AUD_TRICK_MODE_T lx_trick;

    switch (trick)
    {
        case ADEC_TRICK_NONE:
        case ADEC_TRICK_PAUSE:
        case ADEC_TRICK_NORMAL_PLAY:
        case ADEC_TRICK_SLOW_MOTION_OP25X:
        case ADEC_TRICK_SLOW_MOTION_OP50X:
        case ADEC_TRICK_SLOW_MOTION_OP80X:
        case ADEC_TRICK_FAST_FORWARD_1P20X:
        case ADEC_TRICK_FAST_FORWARD_1P50X:
        case ADEC_TRICK_FAST_FORWARD_2P00X:
            lx_trick = trick;
            break;
        default:
            lx_trick = LX_AUD_TRICK_NONE;
    }

    return lx_trick;
}

static LX_AUD_CODEC_T decoder_convert_hdmi_codec (LX_HDMI_AUDIO_TYPE_T codec)
{
    LX_AUD_CODEC_T lx_codec;

    switch (codec)
    {
        case LX_HDMI_AUDIO_AC3_IEC60958:
        case LX_HDMI_AUDIO_UNKNOWN_AC3:
            lx_codec = LX_AUD_CODEC_AC3_IEC60958;
            break;
        case LX_HDMI_AUDIO_EAC3_IEC60958:
        case LX_HDMI_AUDIO_UNKNOWN_EAC3:
            lx_codec = LX_AUD_CODEC_EAC3_IEC60958;
            break;
        case LX_HDMI_AUDIO_UNKNOWN_AAC:
            lx_codec = LX_AUD_CODEC_AAC_IEC60958;
            break;
        case LX_HDMI_AUDIO_UNKNOWN_MAT:
            lx_codec = LX_AUD_CODEC_MAT_IEC60958;
            break;
        default:
            lx_codec = LX_AUD_CODEC_UNKNOWN;
            break;
    }

    return lx_codec;
}

#ifdef INCLUDE_KDRV_HDMI20
static ahdmi_type_ext_type_t decoder_convert_hdmi_audiomode (LX_HDMI_AUDIO_TYPE_T lx_hdmi)
{
    ahdmi_type_ext_type_t hdmi;

    switch (lx_hdmi)
    {
        case LX_HDMI_AUDIO_DVI:
            hdmi = AHDMI_DVI;
            break;

        case LX_HDMI_AUDIO_NO_AUDIO:
            hdmi = AHDMI_NO_AUDIO;
            break;

        case LX_HDMI_AUDIO_PCM:
            hdmi = AHDMI_PCM;
            break;

        case LX_HDMI_AUDIO_AC3:
        case LX_HDMI_AUDIO_UNKNOWN_AC3:
            hdmi = AHDMI_AC3;
            break;

        case LX_HDMI_AUDIO_EAC3:
        case LX_HDMI_AUDIO_UNKNOWN_EAC3:
            hdmi = AHDMI_EAC3;
            break;

        case LX_HDMI_AUDIO_MAT:
        case LX_HDMI_AUDIO_UNKNOWN_MAT:
            hdmi = AHDMI_MAT;
            break;

        case LX_HDMI_AUDIO_DTS:
        case LX_HDMI_AUDIO_DTS_HD:
        case LX_HDMI_AUDIO_DTS_HD_HRA:
        case LX_HDMI_AUDIO_DTS_HD_MA:
        case LX_HDMI_AUDIO_DTS_EXPRESS:
        case LX_HDMI_AUDIO_DTS_CD:
            hdmi = AHDMI_DTS;
            break;

        case LX_HDMI_AUDIO_UNKNOWN_DTS:
        case LX_HDMI_AUDIO_UNKNOWN_DTS_HD:
        case LX_HDMI_AUDIO_UNKNOWN_DTS_HD_HRA:
            hdmi = AHDMI_PCM;
            break;

        case LX_HDMI_AUDIO_AAC:
        case LX_HDMI_AUDIO_UNKNOWN_AAC:
            hdmi = AHDMI_AAC;
            break;

        case LX_HDMI_AUDIO_MPEG:
        case LX_HDMI_AUDIO_UNKNOWN_MPEG:
            hdmi = AHDMI_MPEG;
            break;

        case LX_HDMI_AUDIO_DEFAULT:
        default:
            hdmi = AHDMI_UNKNOWN;
    }

    return hdmi;
}
#endif

static int decoder_is_exist_es_output (int index)
{
    ALSA_DECODER_INFO_T *dec = NULL;

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return FALSE;
    }

    dec = &decoder_info[index];

    if (dec->input >= ADEC_SRC_HDMI_PORT0 && dec->input <= ADEC_SRC_HDMI_PORT3)
    {
        return TRUE;
    }

    switch (dec->codec)
    {
        case ADEC_SRC_CODEC_AC3:
        case ADEC_SRC_CODEC_EAC3:
        case ADEC_SRC_CODEC_EAC3_ATMOS:
        case ADEC_SRC_CODEC_AC4:
        case ADEC_SRC_CODEC_AC4_ATMOS:
        case ADEC_SRC_CODEC_MAT:
        case ADEC_SRC_CODEC_MAT_ATMOS:
        case ADEC_SRC_CODEC_TRUEHD:
        case ADEC_SRC_CODEC_TRUEHD_ATMOS:
        case ADEC_SRC_CODEC_AAC:
            return TRUE;
        default:
            break;
    }

    return FALSE;
}

static LX_AUD_DECODER_MODE_T decoder_adjust_drc_dmx (int index)
{
    ALSA_DECODER_INFO_T *dec = NULL;

    LX_AUD_DECODER_MODE_T dec_mode;
    LX_AUD_DECODER_MODE_T dec_mode_adjust;
    LX_AUD_INPUT_T lx_input;
    LX_AUD_CODEC_T lx_codec;

    adec_src_codec_ext_type_t codec;

    dec_mode_adjust.drc = LX_AUD_DECODER_DRC_LINE;
    dec_mode_adjust.downmix = LX_AUD_DECODER_DOWNMIX_LORO;

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return dec_mode_adjust;
    }

    dec = &decoder_info[index];
    codec = dec->codec;
    lx_input = decoder_convert_input (dec->input);
    lx_codec = decoder_convert_codec (dec->codec);

    memcpy (&dec_mode, &dec->dec_mode, sizeof (dec->dec_mode));

    if (codec == ADEC_SRC_CODEC_AC3 ||
        codec == ADEC_SRC_CODEC_AAC || codec == ADEC_SRC_CODEC_HEAAC ||
        codec == ADEC_SRC_CODEC_EAC3 || codec == ADEC_SRC_CODEC_EAC3_ATMOS ||
        codec == ADEC_SRC_CODEC_AC4 || codec == ADEC_SRC_CODEC_AC4_ATMOS)
    {
        dec_mode_adjust.drc = dec_mode.drc;
        dec_mode_adjust.downmix = dec_mode.downmix;
    }

    if (lx_input >= LX_AUD_INPUT_HDMI0 && lx_input <= LX_AUD_INPUT_HDMI3)
    {
        if (dec_mode.drc == LX_AUD_DECODER_DRC_RF)
        {
            dec_mode_adjust.drc = LX_AUD_DECODER_DRC_LINE;
            noti ("HDMI DRC Mode is chaged to LINE. (%s -> %s)\n",
                alsa_debug_get_name (LX_AUD_DECODER_DRC_T, dec_mode.drc),
                alsa_debug_get_name (LX_AUD_DECODER_DRC_T, dec_mode_adjust.drc));
        }

        if (codec == ADEC_SRC_CODEC_AC3 ||
            codec == ADEC_SRC_CODEC_EAC3 || codec == ADEC_SRC_CODEC_EAC3_ATMOS ||
            codec == ADEC_SRC_CODEC_MAT || codec == ADEC_SRC_CODEC_MAT_ATMOS ||
            codec == ADEC_SRC_CODEC_TRUEHD || codec == ADEC_SRC_CODEC_TRUEHD_ATMOS)
        {
            if (dec_mode.downmix == LX_AUD_DECODER_DOWNMIX_LORO)
            {
                dec_mode_adjust.downmix = LX_AUD_DECODER_DOWNMIX_LTRT;
                noti ("HDMI Downmix Mode is chaged to LTRT. (%s -> %s)\n",
                    alsa_debug_get_name (LX_AUD_DECODER_DOWNMIX_T, dec_mode.downmix),
                    alsa_debug_get_name (LX_AUD_DECODER_DOWNMIX_T, dec_mode_adjust.downmix));
            }
        }
        else if (codec == ADEC_SRC_CODEC_AAC || codec == ADEC_SRC_CODEC_HEAAC)
        {
            if (dec_mode.downmix == LX_AUD_DECODER_DOWNMIX_LTRT)
            {
                dec_mode_adjust.downmix = LX_AUD_DECODER_DOWNMIX_LORO;
                noti ("HDMI Downmix Mode is chaged to LORO. (%s -> %s)\n",
                    alsa_debug_get_name (LX_AUD_DECODER_DOWNMIX_T, dec_mode.downmix),
                    alsa_debug_get_name (LX_AUD_DECODER_DOWNMIX_T, dec_mode_adjust.downmix));
            }
        }
    }

    return dec_mode_adjust;
}

static int decoder_config (int index)
{
    ALSA_DECODER_INFO_T *dec = NULL;
    ALSA_RENDERER_INFO_T *ren = NULL;
    ALSA_RENDERER_INFO_T *es_ren = NULL;

    LX_AUD_DECODER_PARAM_T dec_param;
    LX_AUD_DECODER_PARAM_EXT_T dec_param_ext = { 0, };
    LX_AUD_RENDER_PARAM_T ren_param;
    LX_AUD_DECODER_MODE_T dec_mode;

    adec_src_codec_ext_type_t codec;

    LX_AUD_INPUT_T lx_input;
    LX_AUD_CODEC_T lx_codec;

    LX_AUD_RENDER_CONFIG_LIPSYNC_T lip_param = {
        .ui32OnOff = 1,
        .clockType = LX_AUD_RENDER_CLK_TYPE_PCR_M,
        .ui32Lbound = 32,
        .ui32Ubound = 32,
        .ui32Offset = 150,
        .ui32Freerunlbound = 5000,
        .ui32Freerunubound = 5000
    };

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];
    ren = &renderer_info[index];
    es_ren = &es_renderer_info[index];

    codec = dec->codec;
    dec_param_ext.codecType = decoder_convert_codec (codec);
#if 0
    if (codec == ADEC_SRC_CODEC_AAC || codec == ADEC_SRC_CODEC_HEAAC)
    {
        dec_param_ext.ui32NumOfParam = 2;

        dec_param_ext.param[0] = 1;     // Transcoding (0: Enable, 1: Disable)
        dec_param_ext.param[1] = 1;     // Play Speed (Disable Meta Data)

        AUDIO_SetDecoderParamExt (dec->dec_info, &dec_param_ext);

    }
#endif
    if (dec_param_ext.codecType == LX_AUD_CODEC_AC3 || dec_param_ext.codecType == LX_AUD_CODEC_AC4)
    {
        dec_param_ext.ui32NumOfParam = 5;

        dec_param_ext.param[0] = 0;     // Disable DD+ Bypass

        if (codec == ADEC_SRC_CODEC_AC3)
            dec_param_ext.param[1] = LX_AUD_CODEC_DETAIL_AC3;
        else if (codec == ADEC_SRC_CODEC_EAC3)
            dec_param_ext.param[1] = LX_AUD_CODEC_DETAIL_EAC3;
        else if (codec == ADEC_SRC_CODEC_AC4)
            dec_param_ext.param[1] = LX_AUD_CODEC_DETAIL_AC4;
        else if (codec == ADEC_SRC_CODEC_EAC3_ATMOS || codec == ADEC_SRC_CODEC_AC4_ATMOS)
            dec_param_ext.param[1] = LX_AUD_CODEC_DETAIL_ATMOS;
        else
            dec_param_ext.param[1] = LX_AUD_CODEC_DETAIL_NONE;

        dec_param_ext.param[2] = dec_param.samplingFreq;        // Sampling Freq
        // if (wireless sound bar is enabled)
        //      dec_param[3] = 1;
        dec_param_ext.param[3] = 0;     // Play Speed (Disable Meta Data)

        if (codec == ADEC_SRC_CODEC_AC3)
            dec_param_ext.param[4] = FALSE;     // Disable Atmos Decoding (DD input)
        else
            dec_param_ext.param[4] = atmos_decoding_enable;     // Atmos Decoding (0: Disable, 1: Enable)

        AUDIO_SetDecoderParamExt (dec->dec_info, &dec_param_ext);
    }

    lx_input = decoder_convert_input (dec->input);
    lx_codec = decoder_convert_codec (dec->codec);

    memcpy (&dec_param, &dec->dec_info->decParam, sizeof (dec_param));
    memcpy (&ren_param, &ren->ren_info->renderParam, sizeof (ren_param));

    dec_param.codecType = lx_codec;
    dec_param.input = lx_input;

    if (lx_codec == LX_AUD_CODEC_PCM)
    {
        dec_param.pcmInfo.ui32NumberOfChannel = 2;
        dec_param.pcmInfo.ui32PcmBitsPerSample = 32;
        dec_param.samplingFreq = LX_AUD_SAMPLING_FREQ_48_KHZ;

        ren_param.ui32NumOfChannel = 2;
        ren_param.ui32BitPerSample = 32;
        ren_param.samplingFreq = LX_AUD_SAMPLING_FREQ_NONE;
    }

    if (lx_input >= LX_AUD_INPUT_HDMI0 && lx_input <= LX_AUD_INPUT_HDMI3)
    {
        LX_HDMI_MUTE_CTRL_T hdmiMute;
        LX_HDMI_AUDIO_INFO_T hdmiAudioInfo;
        unsigned int ch = 0;
        unsigned int freq = 0;

        hdmiMute.linkNumber = lx_input - LX_AUD_INPUT_HDMI0;

        hdmiMute.bVideoMute = FALSE;
        hdmiMute.bAudioMute = FALSE;
        hdmiMute.eMode = LX_HDMI_AUDIO_MUTE;
        hdmi_set_audiomute (hdmiMute.linkNumber, &hdmiMute, sizeof (LX_HDMI_MUTE_CTRL_T));

        hdmiAudioInfo.linkNumber = lx_input - LX_AUD_INPUT_HDMI0;
        hdmi_get_audioinfo (hdmiAudioInfo.linkNumber, &hdmiAudioInfo,
            sizeof (LX_HDMI_AUDIO_INFO_T));

        // HDMI Input Clock Setting
        dec->dec_info->hdmiInputClock = (LX_AUD_SAMPLING_FREQ_T) hdmiAudioInfo.samplingFreq;
        ch = hdmiAudioInfo.countOfChannel;
        freq = hdmiAudioInfo.samplingFreq;

        if (lx_codec == LX_AUD_CODEC_PCM)
        {
            if (ch == 2 || ch == 4 || ch == 6 || ch == 8)
                dec_param.pcmInfo.ui32NumberOfChannel = ch;
            else if (ch == 3 || ch == 5 || ch == 7)
                dec_param.pcmInfo.ui32NumberOfChannel = ch + 1;
            else
                dec_param.pcmInfo.ui32NumberOfChannel = 2;

            if (freq == 0)
                dec_param.samplingFreq = LX_HDMI_SAMPLING_FREQ_48_KHZ;
            else
                dec_param.samplingFreq = (LX_AUD_SAMPLING_FREQ_T) hdmiAudioInfo.samplingFreq;

            ren_param.ui32NumOfChannel = dec_param.pcmInfo.ui32NumberOfChannel;
            ren_param.samplingFreq = dec_param.samplingFreq;
        }
        else
        {
            if (hdmiAudioInfo.audioType >= LX_HDMI_AUDIO_AC3_IEC60958
                && hdmiAudioInfo.audioType <= LX_HDMI_AUDIO_UNKNOWN_DTS_HD_HRA)
            {
                dec_param.codecType = decoder_convert_hdmi_codec (hdmiAudioInfo.audioType);
            }
        }

        noti ("decoder_codec %s link %d freq %d channel %d (%d) hdmi_codec_info %s.\n",
            alsa_debug_get_name (LX_AUD_CODEC_T, lx_codec), lx_input - LX_AUD_INPUT_HDMI0,
            hdmiAudioInfo.samplingFreq, ch, dec_param.pcmInfo.ui32NumberOfChannel,
            alsa_debug_get_name (LX_HDMI_AUDIO_TYPE_T, hdmiAudioInfo.audioType));
    }
    else if (lx_input == LX_AUD_INPUT_ADC)
    {
        noti ("adc_port_index %d.\n", adc_info.adc_port_index);
        AUDIO_SetADCInputPort (adc_info.adc_port_index);
    }

    memcpy (&dec_mode, &dec->dec_mode, sizeof (dec->dec_mode));

    dec->is_main_dec = (main_audio_index == index);

    dec_mode.aacBypass = TRUE;
    dec_mode.bSetAD = alsa_decoder_ad_on_off;
    if (alsa_decoder_ad_on_off)
        dec_mode.bSetSubDec = !(dec->is_main_dec);
    else
        dec_mode.bSetSubDec = FALSE;

    {
        LX_AUD_DECODER_MODE_T dec_mode_adjust;

        dec_mode_adjust = decoder_adjust_drc_dmx (index);
        dec_mode.drc = dec_mode_adjust.drc;
        dec_mode.downmix = dec_mode_adjust.downmix;

        AUDIO_SetDecoderMode (dec->dec_info, &dec_mode);
    }

    if (dec->dualmono_mode != ADEC_DUALMONO_MODE_LR)
    {
        AUDIO_SetDecoderOutMode (dec->dec_info, dec->dualmono_mode);
    }

    if (lx_codec == LX_AUD_CODEC_AC4)
    {
        LX_AUD_DEC_SET_LANG_CODE_T setLangCode;
        LX_AUD_DEC_SET_AD_ENABLE_T setAdEnable;
        LX_AUD_DEC_SET_AD_TYPE_T setAdType;
        LX_AUD_DEC_SET_PRIOR_AD_TYPE_T setPriorAdType;
        LX_AUD_SET_DE_GAIN_T deGain;

        setLangCode.isoType = dec->first_lang.iso_type;
        setLangCode.lang = dec->first_lang.lang;
        AUDIO_SetDecoderPresentFirstLang (dec->dec_info, &setLangCode);

        setLangCode.isoType = dec->second_lang.iso_type;
        setLangCode.lang = dec->second_lang.lang;
        AUDIO_SetDecoderPresentSecondLang (dec->dec_info, &setLangCode);

        setAdEnable.adEnable = dec->ac4_ad_on_off;
        AUDIO_SetDecoderAdEnable (dec->dec_info, &setAdEnable);

        setAdType.adType = dec->ad_type;
        AUDIO_SetDecoderAdType (dec->dec_info, &setAdType);

        setPriorAdType.priorAdType = dec->prio_ad_type;
        AUDIO_SetDecoderPriorAdType (dec->dec_info, &setPriorAdType);

        AUDIO_SetDecoderPresentGroupIndex (dec->dec_info, dec->ac4_group_index);

        deGain.index = index;
        deGain.deGain = dec->dialog_gain;
        AUDIO_SetDeGain (&deGain);
    }

    ren_param.lipsyncType = LX_AUD_RENDER_LIPSYNC_PCM;
    ren_param.input = lx_input;

    AUDIO_SetDecoderParam (dec->dec_info, &dec_param);
    AUDIO_SetRendererParam (ren->ren_info, &ren_param);

    AUDIO_ConnectRenderer (ren->ren_info, dec->dec_info->alloc_dev);
    AUDIO_ConnectRenderer (ren->ren_info, _gMasterInfo.alloc_dev);

    if (ren->ren_info->renderParam.input == LX_AUD_INPUT_TP0)
        lip_param.clockType = LX_AUD_RENDER_CLK_TYPE_PCR_M;
    else if (ren->ren_info->renderParam.input == LX_AUD_INPUT_TP1)
        lip_param.clockType = LX_AUD_RENDER_CLK_TYPE_PCR_A;
    else
        lip_param.clockType = LX_AUD_RENDER_CLK_TYPE_GSTC;

    lip_param.ui32OnOff = ren->sync;
    AUDIO_SetLipsyncConfig (ren->ren_info, &lip_param);

    if (es_ren->ren_info)
    {
        ren_param.lipsyncType = LX_AUD_RENDER_LIPSYNC_ES;
        AUDIO_SetRendererParam (es_ren->ren_info, &ren_param);

        AUDIO_ConnectRenderer (es_ren->ren_info, dec->dec_info->alloc_dev);

        AUDIO_SetLipsyncConfig (es_ren->ren_info, &lip_param);

        AUDIO_SetProtectMode (es_ren->ren_info, TRUE);
    }

    return 0;
}

int decoder_start (int index)
{
    ALSA_DECODER_INFO_T *dec = NULL;
    ALSA_RENDERER_INFO_T *ren = NULL;
    ALSA_RENDERER_INFO_T *es_ren = NULL;

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];
    ren = &renderer_info[index];
    es_ren = &es_renderer_info[index];

    if (dec->input == ADEC_SRC_UNKNOWN)
    {
        error ("audio decoder is not connected to input, index %d.\n", index);
        return -1;
    }

    if (decoder_convert_input (dec->input) == LX_AUD_INPUT_NONE)
    {
        error ("unknown input, index %d input %d.\n", index, dec->input);
        return -1;
    }

    if (dec->codec == ADEC_SRC_CODEC_UNKNOWN)
    {
        error ("audio decoder codec is not setted, index %d.\n", index);
        return -1;
    }

    if (dec->is_started)
    {
        error ("audio decoder is already started, index %d.\n", index);
        return -1;
    }

    if (dec->dec_info == NULL)
    {
        dec->dec_info = kcontrol_decoder_open (index);
        AUDIO_OpenDecoder (dec->dec_info, index);
    }

    if (ren->ren_info == NULL)
    {
        ren->ren_info = kcontrol_renderer_open (index);
        AUDIO_OpenRenderer (ren->ren_info, index, 0);
    }

    if (decoder_is_exist_es_output (index))
    {
        es_ren->ren_info = kcontrol_renderer_open (index);
        AUDIO_OpenRenderer (es_ren->ren_info, index, 1);
    }

    decoder_config (index);

    sndout_connect_output (index);

    AUDIO_StartDecoder (dec->dec_info);
    AUDIO_StartRenderer (ren->ren_info);

    if (es_ren->ren_info)
        AUDIO_StartRenderer (es_ren->ren_info);

    dec->is_started = TRUE;

    info ("decoder_start index %d.\n", index);

    return 0;
}

int decoder_stop (int index)
{
    ALSA_DECODER_INFO_T *dec = NULL;
    ALSA_RENDERER_INFO_T *ren = NULL;
    ALSA_RENDERER_INFO_T *es_ren = NULL;

    dec = &decoder_info[index];
    ren = &renderer_info[index];
    es_ren = &es_renderer_info[index];

    if (!dec->is_started)
    {
        info ("audio decoder is not started");
        return -1;
    }

    if (dec->dec_info != NULL && (dec->codec == ADEC_SRC_CODEC_AC4
            || dec->codec == ADEC_SRC_CODEC_AC4_ATMOS))
    {
        AUDIO_SetDecoderPresentGroupIndex (dec->dec_info, ALSA_GROUP_INDEX_MAX);
    }

    AUDIO_StopRenderer (ren->ren_info);
    AUDIO_StopDecoder (dec->dec_info);

    AUDIO_FlushRenderer (ren->ren_info);
    AUDIO_FlushDecoder (dec->dec_info);

    AUDIO_DisconnectRenderer (ren->ren_info, dec->dec_info->alloc_dev);
    AUDIO_DisconnectRenderer (ren->ren_info, _gMasterInfo.alloc_dev);

    if (es_ren->ren_info)
    {
        AUDIO_StopRenderer (es_ren->ren_info);

        AUDIO_FlushRenderer (es_ren->ren_info);

        AUDIO_DisconnectRenderer (es_ren->ren_info, dec->dec_info->alloc_dev);
    }

    AUDIO_CloseDecoder (dec->dec_info);
    kcontrol_decoder_close (dec->dec_info);

    AUDIO_CloseRenderer (ren->ren_info);
    kcontrol_renderer_close (ren->ren_info);

    if (es_ren->ren_info)
    {
        AUDIO_CloseRenderer (es_ren->ren_info);
        kcontrol_renderer_close (es_ren->ren_info);
    }

    dec->dec_info = NULL;
    ren->ren_info = NULL;
    es_ren->ren_info = NULL;

    dec->is_started = FALSE;

    info ("decoder_stop index %d.\n", index);

    return 0;
}

int decoder_enable_atmos_decoding (int enable)
{
    int index = main_audio_index;
    ALSA_DECODER_INFO_T *dec = NULL;

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }
    dec = &decoder_info[index];

    if (!dec->is_open)
    {
        error ("can not find audio decoder.\n");
        return -1;
    }

    atmos_decoding_enable = enable;

    if (!enable)
    {
        if (dec->dec_info != NULL)
        {
            if (dec->dec_info->codecDetailType == LX_AUD_CODEC_DETAIL_ATMOS)
            {
                if (dec->is_started)
                {
                    decoder_stop (index);
                    decoder_start (index);
                }
            }
        }
    }

    info ("decoder_enable_atmos_decoding %d, main_audio %d.\n", enable, index);

    return 0;
}

int decoder_set_main_audio_index (int index)
{
    int i;

    ALSA_DECODER_INFO_T *dec = NULL;

    if (main_audio_index != index)
    {
        main_audio_index = index;

        for (i = 0; i < ALSA_ADEC_MAX; i++)
        {
            dec = &decoder_info[i];

            if (i == index)
            {
                dec->is_main_dec = TRUE;

                if (dec->dec_info != NULL)
                {
                    LX_AUD_DECODER_MODE_T dec_mode = { };
                    LX_AUD_DECODER_MODE_T dec_mode_adjust = { };

                    dec_mode_adjust = decoder_adjust_drc_dmx (index);
                    dec_mode.drc = dec_mode_adjust.drc;
                    dec_mode.downmix = dec_mode_adjust.downmix;

                    AUDIO_SetDecoderMode (dec->dec_info, &dec_mode);
                    if (dec->tp_drop)
                    {
                        AUDIO_SetTPOutputDataDrop (dec->dec_info, FALSE);
                        dec->tp_drop = FALSE;
                    }
                }
            }
            else
            {
                dec->is_main_dec = FALSE;
                if (dec->dec_info != NULL && !alsa_decoder_ad_on_off)
                {
                    AUDIO_SetTPOutputDataDrop (dec->dec_info, TRUE);
                    dec->tp_drop = TRUE;
                }
            }
        }
    }

    return 0;
}

int decoder_config_output (int index, int protect_mode)
{
    ALSA_RENDERER_INFO_T *es_ren = NULL;

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }
    es_ren = &es_renderer_info[index];

    if (es_ren->ren_info)
    {
        AUDIO_SetProtectMode (es_ren->ren_info, protect_mode);
    }

    return 0;
}

static void decoder_init (int index)
{
    ALSA_DECODER_INFO_T *dec = NULL;
    ALSA_RENDERER_INFO_T *ren = NULL;
    ALSA_RENDERER_INFO_T *es_ren = NULL;

    dec = &decoder_info[index];
    ren = &renderer_info[index];
    es_ren = &es_renderer_info[index];

    memset (dec, 0x0, sizeof (ALSA_DECODER_INFO_T));
    memset (ren, 0x0, sizeof (ALSA_RENDERER_INFO_T));
    memset (es_ren, 0x0, sizeof (ALSA_RENDERER_INFO_T));

    dec->is_open = FALSE;
    dec->is_main_dec = FALSE;
    dec->input = ADEC_SRC_UNKNOWN;
    dec->prev_input = ADEC_SRC_UNKNOWN;
    dec->codec = ADEC_SRC_CODEC_UNKNOWN;
    dec->first_lang.iso_type = ADEC_AC4_LANG_CODE_ISO639_1;
    dec->first_lang.lang = 0x0;
    dec->second_lang.iso_type = ADEC_AC4_LANG_CODE_ISO639_1;
    dec->second_lang.lang = 0x0;
    dec->ad_type = ADEC_AC4_AD_TYPE_VI;
    dec->prio_ad_type = FALSE;
    dec->dialog_gain = 0x0;
    dec->dualmono_mode = ADEC_DUALMONO_MODE_LR;
    dec->dec_mode.drc = ADEC_DOLBY_LINE_MODE;
    dec->dec_mode.downmix = ADEC_LORO_MODE;

    ren->sync = FALSE;
    ren->trick = ADEC_TRICK_NONE;
}

static int decoder_open_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_ADEC_MAX * 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_open_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;

    memset (ucontrol->value.integer.value, 0x0, sizeof (int) * ALSA_ADEC_MAX * 2);

    for (index = 0; index < ALSA_ADEC_MAX; index++)
    {
        ucontrol->value.integer.value[index * 2] = index;

        dec = &decoder_info[index];

        if (dec->is_open)
            ucontrol->value.integer.value[index * 2 + 1] = TRUE;
    }

    for (index = 0; index < ALSA_ADEC_MAX * 2; index++)
    {
        debug ("decoder_open_get param[%d]: %ld.\n", index, ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_open (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;
    ALSA_RENDERER_INFO_T *ren = NULL;

    index = ucontrol->value.integer.value[0];

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];
    ren = &renderer_info[index];

    if (dec->is_open)
    {
        error ("decoder_open failed. already used index %d.\n", index);
        return -1;
    }

    decoder_init (index);

    dec->dec_info = kcontrol_decoder_open (index);
    ren->ren_info = kcontrol_renderer_open (index);

    if (dec->dec_info == NULL || ren->ren_info == NULL)
    {
        error ("no mem.\n");
        return -1;
    }

    AUDIO_RestartLock (__func__, __LINE__);

    AUDIO_OpenDecoder (dec->dec_info, index);
    AUDIO_OpenRenderer (ren->ren_info, index, 0);

    AUDIO_RestartUnlock (__func__, __LINE__);

    dec->is_open = TRUE;

    info ("decoder_open index %d.\n", index);

    return 0;
}

static int decoder_close_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_ADEC_MAX * 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_close_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;

    memset (ucontrol->value.integer.value, 0x0, sizeof (int) * ALSA_ADEC_MAX * 2);

    for (index = 0; index < ALSA_ADEC_MAX; index++)
    {
        ucontrol->value.integer.value[index * 2] = index;

        dec = &decoder_info[index];

        if (!dec->is_open)
            ucontrol->value.integer.value[index * 2 + 1] = TRUE;
    }

    for (index = 0; index < ALSA_ADEC_MAX * 2; index++)
    {
        debug ("decoder_close_get param[%d]: %ld.\n", index, ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_close (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;
    ALSA_RENDERER_INFO_T *ren = NULL;
    ALSA_RENDERER_INFO_T *es_ren = NULL;

    index = ucontrol->value.integer.value[0];

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];
    ren = &renderer_info[index];
    es_ren = &es_renderer_info[index];

    if (!dec->is_open)
    {
        error ("can not find audio decoder.\n");
        return -1;
    }

    AUDIO_RestartLock (__func__, __LINE__);

    if (dec->dec_info != NULL)
    {
        AUDIO_StopDecoder (dec->dec_info);
        AUDIO_FlushDecoder (dec->dec_info);
    }

    if (ren->ren_info != NULL)
    {
        AUDIO_StopRenderer (ren->ren_info);
        AUDIO_FlushRenderer (ren->ren_info);
        if (dec->dec_info != NULL)
        {
            AUDIO_DisconnectRenderer (ren->ren_info, dec->dec_info->alloc_dev);
            AUDIO_DisconnectRenderer (ren->ren_info, _gMasterInfo.alloc_dev);
        }
    }

    if (es_ren->ren_info != NULL)
    {
        AUDIO_StopRenderer (es_ren->ren_info);
        AUDIO_FlushRenderer (es_ren->ren_info);
        if (dec->dec_info != NULL)
        {
            AUDIO_DisconnectRenderer (es_ren->ren_info, dec->dec_info->alloc_dev);
        }
    }

    if (dec->dec_info != NULL)
    {
        AUDIO_CloseDecoder (dec->dec_info);
        kcontrol_decoder_close (dec->dec_info);
    }

    if (ren->ren_info != NULL)
    {
        AUDIO_CloseRenderer (ren->ren_info);
        kcontrol_renderer_close (ren->ren_info);
    }

    if (es_ren->ren_info)
    {
        AUDIO_CloseRenderer (es_ren->ren_info);
        kcontrol_renderer_close (es_ren->ren_info);
    }

    dec->dec_info = NULL;
    ren->ren_info = NULL;
    es_ren->ren_info = NULL;

    AUDIO_RestartUnlock (__func__, __LINE__);

    memset (dec, 0x0, sizeof (ALSA_DECODER_INFO_T));
    memset (ren, 0x0, sizeof (ALSA_RENDERER_INFO_T));
    memset (es_ren, 0x0, sizeof (ALSA_RENDERER_INFO_T));

    info ("decoder_close index %d.\n", index);

    return 0;
}

static int decoder_connect_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_ADEC_MAX * 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_connect_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;

    memset (ucontrol->value.integer.value, 0x0, sizeof (int) * ALSA_ADEC_MAX * 2);

    for (index = 0; index < ALSA_ADEC_MAX; index++)
    {
        ucontrol->value.integer.value[index * 2] = index;

        dec = &decoder_info[index];

        if (dec->is_open && dec->input != ADEC_SRC_UNKNOWN)
            ucontrol->value.integer.value[index * 2 + 1] = dec->input;
    }

    for (index = 0; index < ALSA_ADEC_MAX * 2; index++)
    {
        debug ("decoder_connect_get param[%d]: %ld.\n", index,
            ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_connect (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;
    ALSA_RENDERER_INFO_T *ren = NULL;
    adec_src_port_index_ext_type_t input = ADEC_SRC_UNKNOWN;

    index = ucontrol->value.integer.value[0];
    input = ucontrol->value.integer.value[1];

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];
    ren = &renderer_info[index];

    if (!dec->is_open)
    {
        error ("can not find audio decoder.\n");
        return -1;
    }

    if (dec->input != ADEC_SRC_UNKNOWN)
    {
        error ("audio decoder is already connected to input, index %d input %d.\n", index,
            dec->input);
        return -1;
    }

    dec->input = input;

    dec->dec_info->decParam.input = decoder_convert_input (input);
    ren->ren_info->renderParam.input = decoder_convert_input (input);

    info ("decoder_connect index %d input %s.\n", index,
        alsa_debug_get_name (adec_src_port_index_ext_type_t, input));

    return 0;
}

static int decoder_disconnect_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_ADEC_MAX * 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_disconnect_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;

    memset (ucontrol->value.integer.value, 0x0, sizeof (int) * ALSA_ADEC_MAX * 2);

    for (index = 0; index < ALSA_ADEC_MAX; index++)
    {
        ucontrol->value.integer.value[index * 2] = index;

        dec = &decoder_info[index];

        if (dec->is_open && dec->input == ADEC_SRC_UNKNOWN)
            ucontrol->value.integer.value[index * 2 + 1] = TRUE;
    }

    for (index = 0; index < ALSA_ADEC_MAX * 2; index++)
    {
        debug ("decoder_open_get param[%d]: %ld.\n", index, ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_disconnect (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;
    ALSA_RENDERER_INFO_T *ren = NULL;

    index = ucontrol->value.integer.value[0];

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];
    ren = &renderer_info[index];

    if (!dec->is_open)
    {
        error ("can not find audio decoder.\n");
        return -1;
    }

    if (dec->input == ADEC_SRC_UNKNOWN)
    {
        error ("audio decoder is not connected to input, index %d.\n", index);
        return -1;
    }

    dec->prev_input = dec->input;
    dec->input = ADEC_SRC_UNKNOWN;

    info ("decoder_disconnect index %d.\n", index);

    return 0;
}

static int decoder_codec_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_ADEC_MAX * 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_codec_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;

    memset (ucontrol->value.integer.value, 0x0, sizeof (int) * ALSA_ADEC_MAX * 2);

    for (index = 0; index < ALSA_ADEC_MAX; index++)
    {
        ucontrol->value.integer.value[index * 2] = index;

        dec = &decoder_info[index];

        if (dec->is_open && dec->codec != ADEC_SRC_CODEC_UNKNOWN)
            ucontrol->value.integer.value[index * 2 + 1] = dec->codec;
    }

    for (index = 0; index < ALSA_ADEC_MAX * 2; index++)
    {
        debug ("decoder_codec_get param[%d]: %ld.\n", index, ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_codec (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;
    ALSA_RENDERER_INFO_T *ren = NULL;
    adec_src_codec_ext_type_t codec = ADEC_SRC_CODEC_UNKNOWN;

    index = ucontrol->value.integer.value[0];
    codec = ucontrol->value.integer.value[1];

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];
    ren = &renderer_info[index];

    if (!dec->is_open)
    {
        error ("can not find audio decoder.\n");
        return -1;
    }
    if (codec >= ADEC_SRC_CODEC_DTS && codec <= ADEC_SRC_CODEC_DTS_CD)
    {
        error ("codec(%d) is not suppported\n", codec);
        dec->codec = ADEC_SRC_CODEC_UNKNOWN;
        return -1;
    }

    dec->codec = codec;

    info ("decoder_codec index %d codec %s.\n", index,
        alsa_debug_get_name (adec_src_codec_ext_type_t, codec));

    return 0;
}

static int decoder_start_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_ADEC_MAX * 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_start_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;

    memset (ucontrol->value.integer.value, 0x0, sizeof (int) * ALSA_ADEC_MAX * 2);

    for (index = 0; index < ALSA_ADEC_MAX; index++)
    {
        ucontrol->value.integer.value[index * 2] = index;

        dec = &decoder_info[index];

        if (dec->is_open && dec->is_started)
            ucontrol->value.integer.value[index * 2 + 1] = TRUE;
    }

    for (index = 0; index < ALSA_ADEC_MAX * 2; index++)
    {
        debug ("decoder_start_get param[%d]: %ld.\n", index, ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_start_put (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int ret = 0;
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;
    ALSA_RENDERER_INFO_T *ren = NULL;

    index = ucontrol->value.integer.value[0];

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];
    ren = &renderer_info[index];

    if (!dec->is_open)
    {
        error ("can not find audio decoder.\n");
        return -1;
    }

    AUDIO_RestartLock (__func__, __LINE__);

    ret = decoder_start (index);

    AUDIO_RestartUnlock (__func__, __LINE__);

    info ("decoder_start index %d.\n", index);

    return ret;
}

static int decoder_stop_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_ADEC_MAX * 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_stop_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;

    memset (ucontrol->value.integer.value, 0x0, sizeof (int) * ALSA_ADEC_MAX * 2);

    for (index = 0; index < ALSA_ADEC_MAX; index++)
    {
        ucontrol->value.integer.value[index * 2] = index;

        dec = &decoder_info[index];

        if (dec->is_open && !dec->is_started)
            ucontrol->value.integer.value[index * 2 + 1] = TRUE;
    }

    for (index = 0; index < ALSA_ADEC_MAX * 2; index++)
    {
        debug ("decoder_stop_get param[%d]: %ld.\n", index, ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_stop_put (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;
    ALSA_RENDERER_INFO_T *ren = NULL;
    ALSA_RENDERER_INFO_T *es_ren = NULL;

    index = ucontrol->value.integer.value[0];

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];
    ren = &renderer_info[index];
    es_ren = &es_renderer_info[index];

    if (!dec->is_open)
    {
        error ("can not find audio decoder.\n");
        return -1;
    }

    if (!dec->is_started)
    {
        error ("audio decoder is not started.\n");
        return -1;
    }

    AUDIO_RestartLock (__func__, __LINE__);

    decoder_stop (index);

    AUDIO_RestartUnlock (__func__, __LINE__);

    noti ("decoder_stop_put index %d.\n", index);

    return 0;
}

static int decoder_capacity_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_capacity_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;

    ucontrol->value.integer.value[0] = ALSA_ADEC_MAX;   // ADEC
    ucontrol->value.integer.value[1] = ALSA_AMIXER_MAX; // AMIXER

    for (index = 0; index < 2; index++)
    {
        debug ("decoder_capacity_get param[%d]: %ld.\n", index,
            ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_user_capacity_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_user_capacity_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;

    ucontrol->value.integer.value[0] = alsa_decoder_count;      // ADEC
    ucontrol->value.integer.value[1] = alsa_mixer_count;        // AMIXER

    for (index = 0; index < 2; index++)
    {
        debug ("decoder_user_capacity_get param[%d]: %ld.\n", index,
            ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_user_capacity (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int decoder_count;
    int mixer_count;

    decoder_count = ucontrol->value.integer.value[0];
    mixer_count = ucontrol->value.integer.value[1];

    if (!(decoder_count >= 0 && decoder_count <= ALSA_ADEC_MAX))
    {
        error ("invalid user max capacity, decoder count %d.\n", decoder_count);
        return -1;
    }

    if (!(mixer_count >= 0 && mixer_count <= ALSA_AMIXER_MAX))
    {
        error ("invalid user max capacity, mixer count %d.\n", mixer_count);
        return -1;
    }

    alsa_decoder_count = decoder_count;
    alsa_mixer_count = mixer_count;

    info ("decoder_user_capacity adec %d amixer %d.\n", decoder_count, mixer_count);

    return 0;
}

static int decoder_syncmode_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_ADEC_MAX * 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_syncmode_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index = 0;
    ALSA_DECODER_INFO_T *dec = NULL;
    ALSA_RENDERER_INFO_T *ren = NULL;

    memset (ucontrol->value.integer.value, 0x0, sizeof (int) * ALSA_ADEC_MAX * 2);

    for (index = 0; index < ALSA_ADEC_MAX; index++)
    {
        ucontrol->value.integer.value[index * 2] = index;

        dec = &decoder_info[index];
        if (dec->is_open)
        {
            ren = &renderer_info[index];
            ucontrol->value.integer.value[index * 2 + 1] = ren->sync;
        }
    }

    for (index = 0; index < ALSA_ADEC_MAX * 2; index++)
    {
        debug ("decoder_syncmode_get param[%d]: %ld.\n", index,
            ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_syncmode (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;
    ALSA_RENDERER_INFO_T *ren = NULL;
    ALSA_RENDERER_INFO_T *es_ren = NULL;
    int on_off;

    index = ucontrol->value.integer.value[0];
    on_off = ucontrol->value.integer.value[1];

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];

    if (!dec->is_open)
    {
        error ("can not find audio decoder.\n");
        return -1;
    }

    if (!(on_off >= 0 && on_off <= 1))
    {
        error ("invalid sync mode, %d.\n", on_off);
        return -1;
    }

    ren = &renderer_info[index];

    if (ren->ren_info != NULL)
        AUDIO_EnableLipsync (ren->ren_info, on_off);

    es_ren = &es_renderer_info[index];

    if (es_ren->ren_info != NULL)
        AUDIO_EnableLipsync (es_ren->ren_info, on_off);

    ren->sync = on_off;

    info ("decoder_syncmode index %d on_off %d.\n", index, on_off);

    return 0;
}

static int decoder_trickmode_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_ADEC_MAX * 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_trickmode_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index = 0;
    ALSA_DECODER_INFO_T *dec = NULL;
    ALSA_RENDERER_INFO_T *ren = NULL;

    memset (ucontrol->value.integer.value, 0x0, sizeof (int) * ALSA_ADEC_MAX * 2);

    for (index = 0; index < ALSA_ADEC_MAX; index++)
    {
        ucontrol->value.integer.value[index * 2] = index;

        dec = &decoder_info[index];
        if (dec->is_open)
        {
            ren = &renderer_info[index];
            ucontrol->value.integer.value[index * 2 + 1] = ren->trick;
        }
    }

    for (index = 0; index < ALSA_ADEC_MAX * 2; index++)
    {
        debug ("decoder_trickmode_get param[%d]: %ld.\n", index,
            ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_trickmode (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;
    ALSA_RENDERER_INFO_T *ren = NULL;
    adec_trick_mode_ext_type_t trick_mode = ADEC_TRICK_NONE;

    index = ucontrol->value.integer.value[0];
    trick_mode = ucontrol->value.integer.value[1];

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];

    if (!dec->is_open)
    {
        error ("can not find audio decoder.\n");
        return -1;
    }

    if (!(trick_mode >= ADEC_TRICK_NONE && trick_mode <= ADEC_TRICK_FAST_FORWARD_2P00X))
    {
        error ("invalid trick mode, %d.\n", trick_mode);
        return -1;
    }

    ren = &renderer_info[index];

    if (ren->ren_info != NULL)
    {
        AUDIO_SetTrickPlayMode (ren->ren_info, decoder_convert_trickmode (trick_mode));
    }

    ren->trick = trick_mode;

    info ("decoder_trickmode index %d trick_speed %s.\n", index,
        alsa_debug_get_name (adec_trick_mode_ext_type_t, trick_mode));

    return 0;
}

static int decoder_hdmi_audiomode_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = AHDMI_UNKNOWN;
    uinfo->value.integer.max = AHDMI_NO_AUDIO;
    return 0;
}

static int decoder_hdmi_audiomode_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
#ifdef INCLUDE_KDRV_HDMI20
    int index = 0;
    ahdmi_type_ext_type_t hdmi_mode;
    LX_HDMI_AUDIO_INFO_T lx_hdmi_mode;

    int i;
    ALSA_DECODER_INFO_T *dec = NULL;
    LX_AUD_INPUT_T lx_input;
    LX_AUD_CODEC_DETAIL_T lx_codec_info;

    index = kcontrol->private_value;

    if (index >= ALSA_HDMI_IN_MAX)
    {
        error ("invalid audio HDMI index, index %d.\n", index);
        return -1;
    }

    hdmi_get_audioinfo (index, &lx_hdmi_mode, sizeof (LX_HDMI_AUDIO_INFO_T));

    hdmi_mode = decoder_convert_hdmi_audiomode (lx_hdmi_mode.audioType);

    if (lx_hdmi_mode.audioType >= LX_HDMI_AUDIO_AC3_IEC60958
        && lx_hdmi_mode.audioType <= LX_HDMI_AUDIO_UNKNOWN_DTS_HD_HRA)
    {
        for (i = 0; i < ALSA_ADEC_MAX; i++)
        {
            dec = &decoder_info[i];

            lx_input = decoder_convert_input (dec->input);
            if (dec->is_started &&
                (lx_input >= LX_AUD_INPUT_HDMI0 && lx_input <= LX_AUD_INPUT_HDMI3))
            {
                if (index == (lx_input - LX_AUD_INPUT_HDMI0))
                {
                    lx_codec_info = dec->dec_info->codecDetailType;
                    if (lx_codec_info == LX_AUD_CODEC_DETAIL_PCM
                        || lx_codec_info == LX_AUD_CODEC_DETAIL_PC_VALID_PCM)
                    {
                        hdmi_mode = AHDMI_PCM;
                        break;
                    }
                }
            }
        }
    }

    if (lx_hdmi_audio_type[index] != lx_hdmi_mode.audioType)
    {
        noti ("hdmi audio type changed, hdmi port %d type %s -> %s.\n",
            index, alsa_debug_get_name (LX_HDMI_AUDIO_TYPE_T, lx_hdmi_audio_type[index]),
            alsa_debug_get_name (LX_HDMI_AUDIO_TYPE_T, lx_hdmi_mode.audioType));

        lx_hdmi_audio_type[index] = lx_hdmi_mode.audioType;
    }

    ucontrol->value.integer.value[0] = hdmi_mode;

    debug ("decoder_hdmi_audiomode_get_param[%d]: %s, hdmi_audio_type %s.\n", index,
        alsa_debug_get_name (ahdmi_type_ext_type_t, hdmi_mode),
        alsa_debug_get_name (LX_HDMI_AUDIO_TYPE_T, lx_hdmi_mode.audioType));
#endif

    return 0;
}

static int decoder_hdmi_copyprotectioninfo_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = AHDMI_COPY_FREE;
    uinfo->value.integer.max = AHDMI_COPY_NEVER;
    return 0;
}

static int decoder_hdmi_copyprotectioninfo_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index = 0;
    LX_HDMI_AUDIO_COPY_T hdmi_copyinfo;

    index = kcontrol->private_value;

    if (index >= ALSA_HDMI_IN_MAX)
    {
        error ("invalid audio HDMI index, index %d.\n", index);
        return -1;
    }

    hdmi_get_audiocopyinfo (index, &hdmi_copyinfo, sizeof (LX_HDMI_AUDIO_COPY_T));

    ucontrol->value.integer.value[0] = hdmi_copyinfo;

    debug ("decoder_hdmi_copyprotectioninfo_get_param[%d]: %ld.\n", index,
        ucontrol->value.integer.value[index]);

    return 0;
}

static int decoder_adecinfo_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 21;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_adecinfo_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index, loop;
    ALSA_DECODER_INFO_T *dec = NULL;

    index = kcontrol->private_value;

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];

    if (dec->is_open == FALSE)
    {
        error ("audio decoder is not opened.\n");
        return -1;
    }

    for (loop = 0; loop < 22; loop++)
    {
        ucontrol->value.integer.value[loop] = 0;
    }

    // UINT32 adec_index (ADEC)
    ucontrol->value.integer.value[0] = index;

    // adec_src_codec_ext_type_t adec_decoding_type, what user set (ADEC)
    ucontrol->value.integer.value[2] = dec->codec;

    // adec_src_port_index_ext_type_t curAdecInputPort (ADEC)
    ucontrol->value.integer.value[5] = dec->input;

    // adec_src_port_index_ext_type_t prevAdecInputPort (ADEC)
    ucontrol->value.integer.value[6] = dec->prev_input;

    // adec_tp_mode_ext_type_t audioMode (TP) - set to default value
    ucontrol->value.integer.value[9] = LX_AUD_DECODER_MODE_UNKNOWN;

    if (dec->dec_info != NULL)
    {
        // BOOL bAdecStart (ADEC)
        ucontrol->value.integer.value[1] =
            (dec->dec_info->status == AUD_STATUS_START) ? TRUE : FALSE;

        if ((dec->input >= ADEC_SRC_HDMI_PORT0 && dec->input <= ADEC_SRC_HDMI_DEFAULT)
            && (dec->codec == ADEC_SRC_CODEC_PCM))
        {
            ucontrol->value.integer.value[3] = ADEC_SRC_CODEC_PCM;
            ucontrol->value.integer.value[4] = ADEC_SRC_CODEC_PCM;
        }
        else
        {
            // adec_src_codec_ext_type_t curAdecFormat, actual current codec info by driver (ADEC)
            if (atmos_decoding_enable == TRUE)
                ucontrol->value.integer.value[3] = decoder_convert_lxcodec (index);
            else
                ucontrol->value.integer.value[3] = dec->codec;

            // adec_src_codec_ext_type_t srcAdecFormat, actual source codec info by driver (ADEC)
            ucontrol->value.integer.value[4] = decoder_convert_lxcodec (index);
        }
        // adec_dualmono_mode_ext_type_t curAdecDualMonoMode (ADEC)
        ucontrol->value.integer.value[7] = dec->dec_info->decOutMode;

        // IsEsExist (TP)
        ucontrol->value.integer.value[8] = dec->dec_info->decIsDecodable;

        // adec_tp_mode_ext_type_t audioMode (TP)
        ucontrol->value.integer.value[9] = dec->dec_info->decodedInfo.esInfo.audioMode;

        // UINT32 heaac_version (TP heaac)
        ucontrol->value.integer.value[10] = dec->dec_info->decodedInfo.esInfo.heAAcEsInfo.version;

        // UINT32 heaac_tranmissionformat (TP heaac)
        ucontrol->value.integer.value[11] =
            dec->dec_info->decodedInfo.esInfo.heAAcEsInfo.transmissionformat;

        // UINT32 heaac_channelNum (TP heaac)
        ucontrol->value.integer.value[12] =
            dec->dec_info->decodedInfo.esInfo.heAAcEsInfo.channelNum;

        // UINT32 mpeg_bitrate (TP mpeg)
        ucontrol->value.integer.value[13] =
            dec->dec_info->decodedInfo.esInfo.mpegESInfo.bitRate * 32;

        // UINT32 mpeg_sampleRate (TP mpeg)
        ucontrol->value.integer.value[14] = dec->dec_info->decodedInfo.esInfo.mpegESInfo.sampleRate;

        // UINT32 mpeg_layer (TP mpeg)
        ucontrol->value.integer.value[15] = dec->dec_info->decodedInfo.esInfo.mpegESInfo.layer;

        // UINT32 mpeg_channelNum (TP mpeg)
        ucontrol->value.integer.value[16] = dec->dec_info->decodedInfo.esInfo.mpegESInfo.channelNum;

        // UINT32 ac3_bitrate (TP ac3)
        ucontrol->value.integer.value[17] =
            dec->dec_info->decodedInfo.esInfo.ac3ESInfo.bitRate * 32;

        // UINT32 ac3_sampleRate (TP ac3)
        ucontrol->value.integer.value[18] = dec->dec_info->decodedInfo.esInfo.ac3ESInfo.sampleRate;

        // UINT32 ac3_channelnum (TP ac3)
        ucontrol->value.integer.value[19] = dec->dec_info->decodedInfo.esInfo.ac3ESInfo.channelNum;

        // UINT32 ac3_EAC3 (TP ac3)
        ucontrol->value.integer.value[20] = dec->dec_info->decodedInfo.esInfo.ac3ESInfo.EAC3;
    }

    for (index = 0; index < 21; index++)
    {
        trace ("decoder_info_get param[%d]: %ld.\n", index, ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_adecinfo (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;

    index = kcontrol->private_value;

    info ("decoder_adecinfo index %d.\n", index);

    return 0;
}

static int decoder_drcmode_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_ADEC_MAX * 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_drcmode_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;

    memset (ucontrol->value.integer.value, 0x0, sizeof (int) * ALSA_ADEC_MAX * 2);

    for (index = 0; index < ALSA_ADEC_MAX; index++)
    {
        ucontrol->value.integer.value[index * 2] = index;

        dec = &decoder_info[index];

        if (dec->is_open)
            ucontrol->value.integer.value[index * 2 + 1] = dec->dec_mode.drc;
    }

    for (index = 0; index < ALSA_ADEC_MAX * 2; index++)
    {
        debug ("decoder_drcmode_get param[%d]: %ld.\n", index,
            ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_drcmode (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;
    adec_dolbydrc_mode_ext_type_t drc;

    index = ucontrol->value.integer.value[0];
    drc = ucontrol->value.integer.value[1];

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];

    if (!dec->is_open)
    {
        error ("can not find audio decoder.\n");
        return -1;
    }

    if (!(drc >= ADEC_DOLBY_LINE_MODE && drc <= ADEC_DOLBY_DRC_OFF))
    {
        error ("invalid dolby drc mode, %s.\n", alsa_debug_get_name (adec_dolbydrc_mode_ext_type_t,
                drc));
        return -1;
    }

    dec->dec_mode.drc = drc;

    if (dec->dec_info != NULL)
    {
        LX_AUD_DECODER_MODE_T dec_mode;
        LX_AUD_DECODER_MODE_T dec_mode_adjust;

        memcpy (&dec_mode, &dec->dec_mode, sizeof (dec->dec_mode));

        dec_mode_adjust = decoder_adjust_drc_dmx (index);

        dec_mode.drc = dec_mode_adjust.drc;
        dec_mode.downmix = dec_mode_adjust.downmix;
        AUDIO_SetDecoderMode (dec->dec_info, &dec_mode);
    }

    info ("decoder_drcmode index %d dolby_drcmode %s.\n", index,
        alsa_debug_get_name (adec_dolbydrc_mode_ext_type_t, drc));

    return 0;
}

static int decoder_dmxmode_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_ADEC_MAX * 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_dmxmode_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;

    memset (ucontrol->value.integer.value, 0x0, sizeof (int) * ALSA_ADEC_MAX * 2);

    for (index = 0; index < ALSA_ADEC_MAX; index++)
    {
        ucontrol->value.integer.value[index * 2] = index;

        dec = &decoder_info[index];

        if (dec->is_open)
            ucontrol->value.integer.value[index * 2 + 1] = dec->dec_mode.downmix;
    }

    for (index = 0; index < ALSA_ADEC_MAX * 2; index++)
    {
        debug ("decoder_dmxmode_get param[%d]: %ld.\n", index,
            ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_dmxmode (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;
    adec_downmix_mode_ext_type_t downmix_mode;

    index = ucontrol->value.integer.value[0];
    downmix_mode = ucontrol->value.integer.value[1];

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];

    if (!dec->is_open)
    {
        error ("can not find audio decoder.\n");
        return -1;
    }

    if (!(downmix_mode >= ADEC_LORO_MODE && downmix_mode <= ADEC_LTRT_MODE))
    {
        error ("invalid downmix mode, %d.\n", downmix_mode);
        return -1;
    }

    dec->dec_mode.downmix = downmix_mode;

    if (dec->dec_info != NULL)
    {
        LX_AUD_DECODER_MODE_T dec_mode;
        LX_AUD_DECODER_MODE_T dec_mode_adjust;

        memcpy (&dec_mode, &dec->dec_mode, sizeof (dec->dec_mode));

        dec_mode_adjust = decoder_adjust_drc_dmx (index);

        dec_mode.drc = dec_mode_adjust.drc;
        dec_mode.downmix = dec_mode_adjust.downmix;
        AUDIO_SetDecoderMode (dec->dec_info, &dec_mode);
    }

    info ("decoder_dmxmode index %d downmix_mode %s.\n", index,
        alsa_debug_get_name (adec_downmix_mode_ext_type_t, downmix_mode));

    return 0;
}

static int decoder_ac4_first_language_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_ADEC_MAX * 3;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_ac4_first_language_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;

    memset (ucontrol->value.integer.value, 0x0, sizeof (int) * ALSA_ADEC_MAX * 3);

    for (index = 0; index < ALSA_ADEC_MAX; index++)
    {
        ucontrol->value.integer.value[index * 3] = index;

        dec = &decoder_info[index];

        if (dec->is_open)
        {
            ucontrol->value.integer.value[index * 3 + 1] = dec->first_lang.iso_type;
            ucontrol->value.integer.value[index * 3 + 2] = dec->first_lang.lang;
        }
    }

    for (index = 0; index < ALSA_ADEC_MAX * 3; index++)
    {
        debug ("decoder_ac4_first_language_get param[%d]: %ld.\n", index,
            ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_ac4_first_language (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;
    adec_ac4_lang_code_ext_type_t iso_type;
    int first_lang;

    index = ucontrol->value.integer.value[0];
    iso_type = ucontrol->value.integer.value[1];
    first_lang = ucontrol->value.integer.value[2];

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];

    if (!dec->is_open)
    {
        error ("can not find audio decoder.\n");
        return -1;
    }

    if (!(dec->codec == ADEC_SRC_CODEC_AC4 || dec->codec == ADEC_SRC_CODEC_AC4_ATMOS))
    {
        error ("audio decoder codec is not AC4.\n");
        return -1;
    }

    if (!(iso_type >= ADEC_AC4_LANG_CODE_ISO639_1 && iso_type <= ADEC_AC4_LANG_CODE_ISO639_2))
    {
        error ("invalid iso type, %d.\n", iso_type);
        return -1;
    }

    if (dec->dec_info != NULL)
    {
        LX_AUD_DEC_SET_LANG_CODE_T dec_param;

        dec_param.lang = first_lang;
        dec_param.isoType = iso_type;

        AUDIO_SetDecoderPresentFirstLang (dec->dec_info, &dec_param);
    }

    dec->first_lang.iso_type = iso_type;
    dec->first_lang.lang = first_lang;

    info ("decoder_ac4_first_language index %d, type %s, first_lang %s.\n", index,
        alsa_debug_get_name (adec_ac4_lang_code_ext_type_t, iso_type),
        alsa_debug_get_ac4_lang_name (first_lang));

    return 0;
}

static int decoder_ac4_second_language_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_ADEC_MAX * 3;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_ac4_second_language_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;

    memset (ucontrol->value.integer.value, 0x0, sizeof (int) * ALSA_ADEC_MAX * 3);

    for (index = 0; index < ALSA_ADEC_MAX; index++)
    {
        ucontrol->value.integer.value[index * 3] = index;

        dec = &decoder_info[index];

        if (dec->is_open)
        {
            ucontrol->value.integer.value[index * 3 + 1] = dec->second_lang.iso_type;
            ucontrol->value.integer.value[index * 3 + 2] = dec->second_lang.lang;
        }
    }

    for (index = 0; index < ALSA_ADEC_MAX * 3; index++)
    {
        debug ("decoder_ac4_second_language_get param[%d]: %ld.\n", index,
            ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_ac4_second_language (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;
    adec_ac4_lang_code_ext_type_t iso_type;
    int second_lang;

    index = ucontrol->value.integer.value[0];
    iso_type = ucontrol->value.integer.value[1];
    second_lang = ucontrol->value.integer.value[2];

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];

    if (!dec->is_open)
    {
        error ("can not find audio decoder.\n");
        return -1;
    }

    if (!(dec->codec == ADEC_SRC_CODEC_AC4 || dec->codec == ADEC_SRC_CODEC_AC4_ATMOS))
    {
        error ("audio decoder codec is not AC4.\n");
        return -1;
    }

    if (!(iso_type >= ADEC_AC4_LANG_CODE_ISO639_1 && iso_type <= ADEC_AC4_LANG_CODE_ISO639_2))
    {
        error ("invalid iso type, %d.\n", iso_type);
        return -1;
    }

    if (dec->dec_info != NULL)
    {
        LX_AUD_DEC_SET_LANG_CODE_T dec_param;

        dec_param.lang = second_lang;
        dec_param.isoType = iso_type;

        AUDIO_SetDecoderPresentSecondLang (dec->dec_info, &dec_param);
    }

    dec->second_lang.iso_type = iso_type;
    dec->second_lang.lang = second_lang;

    info ("decoder_ac4_second_language index %d, type %s, second_lang %s.\n", index,
        alsa_debug_get_name (adec_ac4_lang_code_ext_type_t, iso_type),
        alsa_debug_get_ac4_lang_name (second_lang));

    return 0;
}

static int decoder_ac4_adtype_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_ADEC_MAX * 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_ac4_adtype_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;

    memset (ucontrol->value.integer.value, 0x0, sizeof (int) * ALSA_ADEC_MAX * 2);

    for (index = 0; index < ALSA_ADEC_MAX; index++)
    {
        ucontrol->value.integer.value[index * 2] = index;

        dec = &decoder_info[index];

        if (dec->is_open)
            ucontrol->value.integer.value[index * 2 + 1] = dec->ad_type;
    }

    for (index = 0; index < ALSA_ADEC_MAX * 2; index++)
    {
        debug ("decoder_ac4_adtype_get param[%d]: %ld.\n", index,
            ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_ac4_adtype (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;
    adec_ac4_ad_ext_type_t ad_type;

    index = ucontrol->value.integer.value[0];
    ad_type = ucontrol->value.integer.value[1];

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];

    if (!dec->is_open)
    {
        error ("can not find audio decoder.\n");
        return -1;
    }

    if (!(dec->codec == ADEC_SRC_CODEC_AC4 || dec->codec == ADEC_SRC_CODEC_AC4_ATMOS))
    {
        error ("audio decoder codec is not AC4.\n");
        return -1;
    }

    if (!(ad_type >= ADEC_AC4_AD_TYPE_NONE && ad_type <= ADEC_AC4_AD_TYPE_VO))
    {
        error ("invalid ad type, %d.\n", ad_type);
        return -1;
    }

    if (dec->dec_info != NULL)
    {
        LX_AUD_DEC_SET_AD_TYPE_T dec_param;

        dec_param.adType = ad_type;

        AUDIO_SetDecoderAdType (dec->dec_info, &dec_param);
    }

    dec->ad_type = ad_type;

    info ("decoder_ac4_adtype index %d adtype %s.\n", index,
        alsa_debug_get_name (adec_ac4_ad_ext_type_t, ad_type));

    return 0;
}

static int decoder_ac4_prioritize_adtype_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_ADEC_MAX * 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_ac4_prioritize_adtype_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;

    memset (ucontrol->value.integer.value, 0x0, sizeof (int) * ALSA_ADEC_MAX * 2);

    for (index = 0; index < ALSA_ADEC_MAX; index++)
    {
        ucontrol->value.integer.value[index * 2] = index;

        dec = &decoder_info[index];

        if (dec->is_open)
            ucontrol->value.integer.value[index * 2 + 1] = dec->prio_ad_type;
    }

    for (index = 0; index < ALSA_ADEC_MAX * 2; index++)
    {
        debug ("decoder_ac4_prioritize_adtype_get param[%d]: %ld.\n", index,
            ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_ac4_prioritize_adtype (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;
    int prio_ad_type;

    index = ucontrol->value.integer.value[0];
    prio_ad_type = ucontrol->value.integer.value[1];

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];

    if (!dec->is_open)
    {
        error ("can not find audio decoder.\n");
        return -1;
    }

    if (!(dec->codec == ADEC_SRC_CODEC_AC4 || dec->codec == ADEC_SRC_CODEC_AC4_ATMOS))
    {
        error ("audio decoder codec is not AC4.\n");
        return -1;
    }

    if (!(prio_ad_type == TRUE || prio_ad_type == FALSE))
    {
        error ("invalid parameter %d.\n", prio_ad_type);
        return -1;
    }

    if (dec->dec_info != NULL)
    {
        LX_AUD_DEC_SET_PRIOR_AD_TYPE_T dec_param;

        dec_param.priorAdType = prio_ad_type;

        AUDIO_SetDecoderPriorAdType (dec->dec_info, &dec_param);
    }

    dec->prio_ad_type = prio_ad_type;

    info ("decoder_ac4_prioritize_adtype index %d prio_ad_type %d.\n", index, prio_ad_type);

    return 0;
}

static int decoder_tp_audio_description_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_tp_audio_description_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;

    ucontrol->value.integer.value[0] = !main_audio_index;
    ucontrol->value.integer.value[1] = alsa_decoder_ad_on_off;

    for (index = 0; index < 2; index++)
    {
        debug ("decoder_tp_audio_description_get param[%d]: %ld.\n", index,
            ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_tp_audio_description (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int main_dec_index, sub_dec_index;
    bool on_off;

    sub_dec_index = ucontrol->value.integer.value[0];
    on_off = ucontrol->value.integer.value[1];

    if (sub_dec_index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", sub_dec_index);
        return -1;
    }

    if (!decoder_info[0].is_open)
    {
        error ("decoder is not opened, index 0. \n");
        return -1;
    }

    if (!decoder_info[1].is_open)
    {
        error ("decoder is not opened, index 1. \n");
        return -1;
    }

    adjust_input_ad_gain (sub_dec_index, alsa_decoder_ad_on_off, on_off);

    alsa_decoder_ad_on_off = on_off;

    main_dec_index = !sub_dec_index;
    decoder_set_main_audio_index (main_dec_index);

    info ("decoder_tp_audio_description on_off %d audio_description_index: %d (main_audio_index: %d).\n", on_off, sub_dec_index, main_dec_index);

    return 0;
}

static int decoder_tp_outputmode_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_ADEC_MAX * 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_tp_outputmode_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;

    memset (ucontrol->value.integer.value, 0x0, sizeof (int) * ALSA_ADEC_MAX * 2);

    for (index = 0; index < ALSA_ADEC_MAX; index++)
    {
        ucontrol->value.integer.value[index * 2] = index;

        dec = &decoder_info[index];

        if (dec->is_open)
            ucontrol->value.integer.value[index * 2 + 1] = dec->dualmono_mode;
    }

    for (index = 0; index < ALSA_ADEC_MAX * 2; index++)
    {
        debug ("decoder_tp_outputmode_get param[%d]: %ld.\n", index,
            ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_tp_outputmode (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;
    adec_dualmono_mode_ext_type_t dualmono_mode;

    index = ucontrol->value.integer.value[0];
    dualmono_mode = ucontrol->value.integer.value[1];

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];

    if (!dec->is_open)
    {
        error ("can not find audio decoder.\n");
        return -1;
    }

    if (!(dualmono_mode >= ADEC_DUALMONO_MODE_LR && dualmono_mode <= ADEC_DUALMONO_MODE_MIX))
    {
        error ("invalid dualmono mode, %d.\n", dualmono_mode);
        return -1;
    }

    dec = &decoder_info[index];

    if (dec->dec_info != NULL)
    {
        AUDIO_SetDecoderOutMode (dec->dec_info, dualmono_mode);
    }

    dec->dualmono_mode = dualmono_mode;

    info ("decoder_tp_outputmode index %d dualmono_mode %s.\n", index,
        alsa_debug_get_name (adec_dualmono_mode_ext_type_t, dualmono_mode));

    return 0;
}

static int decoder_tp_audio_pts_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_tp_audio_pts_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_RENDERER_INFO_T *ren = NULL;
    unsigned int pts;

    index = kcontrol->private_value;

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    ren = &renderer_info[index];

    if (ren->ren_info == NULL)
    {
        error ("can not find audio renderer, index %d.\n", index);
        return -1;
    }

    if (ren->ren_info->status != AUD_STATUS_START)
    {
        error ("audio renderer is not started.\n");
        return -1;
    }

    AUDIO_GetPresentedPTS (ren->ren_info, &pts);

    ucontrol->value.integer.value[0] = index;
    ucontrol->value.integer.value[1] = pts;

    for (index = 0; index < 2; index++)
    {
        debug ("decoder_tp_audio_pts_get param[%d]: %ld.\n", index,
            ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_tp_audio_pts (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;

    index = kcontrol->private_value;

    info ("decoder_tp_audio_pts index %d.\n", index);

    return 0;
}

static int decoder_ac4_dialog_enhance_gain_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_ADEC_MAX * 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_ac4_dialog_enhance_gain_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;

    memset (ucontrol->value.integer.value, 0x0, sizeof (int) * ALSA_ADEC_MAX * 2);

    for (index = 0; index < ALSA_ADEC_MAX; index++)
    {
        ucontrol->value.integer.value[index * 2] = index;

        dec = &decoder_info[index];

        if (dec->is_open)
        {
            ucontrol->value.integer.value[index * 2 + 1] = dec->dialog_gain;
        }
    }

    for (index = 0; index < ALSA_ADEC_MAX * 2; index++)
    {
        debug ("decoder_ac4_dialog_enhance_gain_get param[%d]: %ld.\n", index,
            ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_ac4_dialog_enhance_gain (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;
    int gain;

    index = ucontrol->value.integer.value[0];
    gain = ucontrol->value.integer.value[1];

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];

    {
        LX_AUD_SET_DE_GAIN_T dec_param;

        dec_param.index = index;
        dec_param.deGain = gain;

        AUDIO_SetDeGain (&dec_param);
    }

    dec->dialog_gain = gain;

    info ("decoder_ac4_dialog_enhance_gain index %d, gain %d.\n", index, gain);

    return 0;
}

static int decoder_dolby_ottmode_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_dolby_ottmode_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;

    ucontrol->value.integer.value[0] = ottmode_enable;
    ucontrol->value.integer.value[1] = atmos_locking_enable;

    for (index = 0; index < ALSA_ADEC_MAX * 2; index++)
    {
        debug ("decoder_dolby_ottmode_get param[%d]: %ld.\n", index,
            ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_dolby_ottmode (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int ret;
    int ott_enable;
    int locking_enable;

    ott_enable = ucontrol->value.integer.value[0];
    locking_enable = ucontrol->value.integer.value[1];

    if (ottmode_enable == ott_enable && locking_enable == atmos_locking_enable)
    {
        info ("same dolby ottmode bOTTEnable %d, ATMOSLockingEnable %d.\n",
            ott_enable, atmos_locking_enable);
        return 0;
    }

    {
        LX_AUD_MASTER_DOLBY_OTT_MODE_T dec_param;

        dec_param.bIsOTTEnable = ott_enable;
        dec_param.bIsATMOSLockingEnable = locking_enable;

        ret = AUDIO_SetDolbyOTTMode (&dec_param);
    }

    if (ret < 0)
    {
        error ("invalid dolby ottmode, ott_enable: %d, locking_enable: %d.\n", ott_enable,
            locking_enable);
        return -1;
    }

    ottmode_enable = ott_enable;
    atmos_locking_enable = locking_enable;

    info ("decoder_dolby_ottmode bOTTEnable %d, ATMOSLockingEnable %d.\n", ott_enable,
        atmos_locking_enable);

    return 0;
}

static int decoder_tp_buffer_status_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_tp_buffer_status_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;
    LX_AUD_DECODED_STATUS_T buffer_status;

    index = kcontrol->private_value;

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];

    if (!dec->is_open)
    {
        error ("can not find audio decoder, index %d.\n", index);
        return -1;
    }
#if 0
    if (!(dec->input == ADEC_SRC_ATP0 || dec->input == ADEC_SRC_ATP1))
    {
        error ("decoder input is not TP, input %d.\n", dec->input);
        return -1;
    }
#endif
    memset (&buffer_status, 0x0, sizeof (LX_AUD_DECODED_STATUS_T));

    if (dec->dec_info)
    {
        AUDIO_GetDecodedStatus (dec->dec_info, &buffer_status);
    }

    if (buffer_status.ui32MaxMemSize == 0 && buffer_status.ui32FreeMemSize == 0)
    {
        ucontrol->value.integer.value[0] = 0x3A000;     // Max: 232KB
        ucontrol->value.integer.value[1] = 0x38000;     // Free: 224KB
    }
    else
    {
        ucontrol->value.integer.value[0] = buffer_status.ui32MaxMemSize;
        ucontrol->value.integer.value[1] = buffer_status.ui32FreeMemSize;
    }

    for (index = 0; index < 2; index++)
    {
        debug ("decoder_tp_buffer_status_get param[%d]: %ld.\n", index,
            ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_tp_buffer_status (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;

    index = kcontrol->private_value;

    info ("decoder_tp_buffer_status index %d.\n", index);

    return 0;
}

static int adc_open_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADC_IN_MAX;
    return 0;
}

static int adc_open_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    ucontrol->value.integer.value[0] = adc_info.is_opened;

    info ("adc_open_get %d.\n", adc_info.is_opened);
    return 0;
}

static int adc_open (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    if (adc_info.is_closed == 0)
    {
        error ("adc state is error(%d).\n", adc_info.is_closed);
        return -1;
    }

    adc_info.is_opened = 1;
    adc_info.is_closed = 0;

    info ("adc_open %d.\n", adc_info.is_opened);
    return 0;
}

static int adc_close_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADC_IN_MAX;
    return 0;
}

static int adc_close_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    ucontrol->value.integer.value[0] = adc_info.is_closed;

    info ("adc_close_get %d.\n", adc_info.is_closed);
    return 0;
}

static int adc_close (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    if (adc_info.is_opened == 0)
    {
        error ("adc state is error(%d %d).\n", adc_info.is_opened, adc_info.adc_port_index);
        return -1;
    }

    adc_info.is_closed = 1;
    adc_info.is_opened = 0;
    adc_info.adc_port_index = ALSA_ADC_IN_MAX;

    info ("adc_close %d.\n", adc_info.is_closed);
    return 0;
}

static int adc_connect_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADC_IN_MAX;
    return 0;
}

static int adc_connect_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    ucontrol->value.integer.value[0] = adc_info.adc_port_index;

    info ("adc_connect_get %d.\n", adc_info.adc_port_index);
    return 0;
}

static int adc_connect (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    if (adc_info.is_opened == 0 || adc_info.adc_port_index != ALSA_ADC_IN_MAX)
    {
        error ("adc state is error(%d %d).\n", adc_info.is_opened, adc_info.adc_port_index);
        return -1;
    }

    adc_info.adc_port_index = ucontrol->value.integer.value[0];

    AUDIO_SetADCInputPort (adc_info.adc_port_index);

    info ("adc_connect %d.\n", adc_info.adc_port_index);
    return 0;
}

static int adc_disconnect_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADC_IN_MAX;
    return 0;
}

static int adc_disconnect_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    if (adc_info.is_opened == 0)
    {
        error ("adc state is error(%d).\n", adc_info.is_opened);
        return -1;
    }

    if (adc_info.adc_port_index == ALSA_ADC_IN_MAX)
        ucontrol->value.integer.value[0] = 1;
    else
        ucontrol->value.integer.value[0] = 0;

    info ("adc_disconnect_get %d.\n", adc_info.adc_port_index);
    return 0;
}

static int adc_disconnect (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    if (adc_info.is_opened == 0 || adc_info.adc_port_index == ALSA_ADC_IN_MAX)
    {
        error ("adc state is error(%d %d).\n", adc_info.is_opened, adc_info.adc_port_index);
        return -1;
    }

    adc_info.adc_port_index = ALSA_ADC_IN_MAX;

    info ("adc_disconnect %d.\n", adc_info.adc_port_index);

    return 0;
}

static int decoder_ac4_presentation_group_index_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_ADEC_MAX * 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_ac4_presentation_group_index_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;

    memset (ucontrol->value.integer.value, 0x0, sizeof (int) * ALSA_ADEC_MAX * 2);

    for (index = 0; index < ALSA_ADEC_MAX; index++)
    {
        ucontrol->value.integer.value[index * 2] = index;

        dec = &decoder_info[index];

        if (dec->is_open)
            ucontrol->value.integer.value[index * 2 + 1] = dec->ac4_group_index;
    }

    for (index = 0; index < ALSA_ADEC_MAX * 2; index++)
    {
        debug ("decoder_ac4_presentation_group_index_get param[%d]: %ld.\n", index,
            ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_ac4_presentation_group_index (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;
    int group_index;
    ALSA_DECODER_INFO_T *dec = NULL;

    index = ucontrol->value.integer.value[0];
    group_index = ucontrol->value.integer.value[1];

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];

    if (!dec->is_open)
    {
        error ("can not find audio decoder.\n");
        return -1;
    }

    if (!(dec->codec == ADEC_SRC_CODEC_AC4 || dec->codec == ADEC_SRC_CODEC_AC4_ATMOS))
    {
        error ("audio decoder codec is not AC4.\n");
        return -1;
    }

    if (group_index < 0 || group_index > ALSA_GROUP_INDEX_MAX)
    {
        error ("invalid group index, %d.\n", group_index);
        return -1;
    }

    if (dec->dec_info != NULL)
    {
        AUDIO_SetDecoderPresentGroupIndex (dec->dec_info, group_index);
    }

    dec->ac4_group_index = group_index;

    info ("decoder_ac4_presentation_group_index index %d, group_index %d.\n", index, group_index);

    return 0;
}

static int decoder_ac4_auto_admixing_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_ADEC_MAX * 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_ADEC_INT_MAX;
    return 0;
}

static int decoder_ac4_auto_admixing_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;
    ALSA_DECODER_INFO_T *dec = NULL;

    memset (ucontrol->value.integer.value, 0x0, sizeof (int) * ALSA_ADEC_MAX * 2);

    for (index = 0; index < ALSA_ADEC_MAX; index++)
    {
        ucontrol->value.integer.value[index * 2] = index;

        dec = &decoder_info[index];

        if (dec->is_open)
            ucontrol->value.integer.value[index * 2 + 1] = dec->ac4_ad_on_off;
    }

    for (index = 0; index < ALSA_ADEC_MAX * 2; index++)
    {
        debug ("decoder_ac4_auto_admixing_get param[%d]: %ld.\n", index,
            ucontrol->value.integer.value[index]);
    }

    return 0;
}

static int decoder_ac4_auto_admixing (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int index;
    int on_off;
    LX_AUD_DEC_SET_AD_ENABLE_T setAdEnable;
    ALSA_DECODER_INFO_T *dec = NULL;

    index = ucontrol->value.integer.value[0];
    on_off = ucontrol->value.integer.value[1];

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];

    if (!dec->is_open)
    {
        error ("can not find audio decoder.\n");
        return -1;
    }

    if (!(dec->codec == ADEC_SRC_CODEC_AC4 || dec->codec == ADEC_SRC_CODEC_AC4_ATMOS))
    {
        error ("audio decoder codec is not AC4.\n");
        return -1;
    }

    if ((on_off == TRUE) && (dec->ad_type == ADEC_AC4_AD_TYPE_NONE))
    {
        error ("ac4 ad type is not setted.\n");
        return -1;
    }

    if (dec->dec_info != NULL)
    {
        setAdEnable.adEnable = on_off;
        AUDIO_SetDecoderAdEnable (dec->dec_info, &setAdEnable);
    }

    dec->ac4_ad_on_off = on_off;

    info ("decoder_ac4_auto_admixing index %d, on_off %d.\n", index, on_off);

    return 0;
}

static const struct snd_kcontrol_new decoder_controls[] = {
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_OPEN,
            .info = decoder_open_info,
            .get = decoder_open_get,
            .put = decoder_open,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_CLOSE,
            .info = decoder_close_info,
            .get = decoder_close_get,
            .put = decoder_close,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_CONNECT,
            .info = decoder_connect_info,
            .get = decoder_connect_get,
            .put = decoder_connect,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_DISCONNECT,
            .info = decoder_disconnect_info,
            .get = decoder_disconnect_get,
            .put = decoder_disconnect,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_CODEC,
            .info = decoder_codec_info,
            .get = decoder_codec_get,
            .put = decoder_codec,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_START,
            .info = decoder_start_info,
            .get = decoder_start_get,
            .put = decoder_start_put,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_STOP,
            .info = decoder_stop_info,
            .get = decoder_stop_get,
            .put = decoder_stop_put,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_MAXCAPACITY,
            .info = decoder_capacity_info,
            .get = decoder_capacity_get,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_USERMAXCAPACITY,
            .info = decoder_user_capacity_info,
            .get = decoder_user_capacity_get,
            .put = decoder_user_capacity,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = AHDMI_PORT0_AUDIOMODE,
            .info = decoder_hdmi_audiomode_info,
            .get = decoder_hdmi_audiomode_get,
            .private_value = 0,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = AHDMI_PORT1_AUDIOMODE,
            .info = decoder_hdmi_audiomode_info,
            .get = decoder_hdmi_audiomode_get,
            .private_value = 1,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = AHDMI_PORT2_AUDIOMODE,
            .info = decoder_hdmi_audiomode_info,
            .get = decoder_hdmi_audiomode_get,
            .private_value = 2,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = AHDMI_PORT3_AUDIOMODE,
            .info = decoder_hdmi_audiomode_info,
            .get = decoder_hdmi_audiomode_get,
            .private_value = 3,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = AHDMI_PORT0_COPYPROTECTIONINFO,
            .info = decoder_hdmi_copyprotectioninfo_info,
            .get = decoder_hdmi_copyprotectioninfo_get,
            .private_value = 0,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = AHDMI_PORT1_COPYPROTECTIONINFO,
            .info = decoder_hdmi_copyprotectioninfo_info,
            .get = decoder_hdmi_copyprotectioninfo_get,
            .private_value = 1,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = AHDMI_PORT2_COPYPROTECTIONINFO,
            .info = decoder_hdmi_copyprotectioninfo_info,
            .get = decoder_hdmi_copyprotectioninfo_get,
            .private_value = 2,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = AHDMI_PORT3_COPYPROTECTIONINFO,
            .info = decoder_hdmi_copyprotectioninfo_info,
            .get = decoder_hdmi_copyprotectioninfo_get,
            .private_value = 3,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC0_INFO,
            .info = decoder_adecinfo_info,
            .get = decoder_adecinfo_get,
            .put = decoder_adecinfo,
            .private_value = 0,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC1_INFO,
            .info = decoder_adecinfo_info,
            .get = decoder_adecinfo_get,
            .put = decoder_adecinfo,
            .private_value = 1,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC2_INFO,
            .info = decoder_adecinfo_info,
            .get = decoder_adecinfo_get,
            .put = decoder_adecinfo,
            .private_value = 2,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC3_INFO,
            .info = decoder_adecinfo_info,
            .get = decoder_adecinfo_get,
            .put = decoder_adecinfo,
            .private_value = 3,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_DOLBYDRCMODE,
            .info = decoder_drcmode_info,
            .get = decoder_drcmode_get,
            .put = decoder_drcmode,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_DOWNMIXMODE,
            .info = decoder_dmxmode_info,
            .get = decoder_dmxmode_get,
            .put = decoder_dmxmode,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_AC4_AUTO1STLANG,
            .info = decoder_ac4_first_language_info,
            .get = decoder_ac4_first_language_get,
            .put = decoder_ac4_first_language,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_AC4_AUTO2NDLANG,
            .info = decoder_ac4_second_language_info,
            .get = decoder_ac4_second_language_get,
            .put = decoder_ac4_second_language,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_AC4_AUTO_ADTYPE,
            .info = decoder_ac4_adtype_info,
            .get = decoder_ac4_adtype_get,
            .put = decoder_ac4_adtype,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_AC4_AUTO_PRIORITIZE_ADTYPE,
            .info = decoder_ac4_prioritize_adtype_info,
            .get = decoder_ac4_prioritize_adtype_get,
            .put = decoder_ac4_prioritize_adtype,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_TP_AUDIODESCRIPTION,
            .info = decoder_tp_audio_description_info,
            .get = decoder_tp_audio_description_get,
            .put = decoder_tp_audio_description,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_TP_DECODER_OUTPUTMODE,
            .info = decoder_tp_outputmode_info,
            .get = decoder_tp_outputmode_get,
            .put = decoder_tp_outputmode,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC0_TP_PTS,
            .info = decoder_tp_audio_pts_info,
            .get = decoder_tp_audio_pts_get,
            .put = decoder_tp_audio_pts,
            .private_value = 0,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC1_TP_PTS,
            .info = decoder_tp_audio_pts_info,
            .get = decoder_tp_audio_pts_get,
            .put = decoder_tp_audio_pts,
            .private_value = 1,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC2_TP_PTS,
            .info = decoder_tp_audio_pts_info,
            .get = decoder_tp_audio_pts_get,
            .put = decoder_tp_audio_pts,
            .private_value = 2,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC3_TP_PTS,
            .info = decoder_tp_audio_pts_info,
            .get = decoder_tp_audio_pts_get,
            .put = decoder_tp_audio_pts,
            .private_value = 3,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_AC4_DIALOGENHANCEGAIN,
            .info = decoder_ac4_dialog_enhance_gain_info,
            .get = decoder_ac4_dialog_enhance_gain_get,
            .put = decoder_ac4_dialog_enhance_gain,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_DOLBY_OTTMODE,
            .info = decoder_dolby_ottmode_info,
            .get = decoder_dolby_ottmode_get,
            .put = decoder_dolby_ottmode,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC0_TP_BUFFERSTATUS,
            .info = decoder_tp_buffer_status_info,
            .get = decoder_tp_buffer_status_get,
            .put = decoder_tp_buffer_status,
            .private_value = 0,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC1_TP_BUFFERSTATUS,
            .info = decoder_tp_buffer_status_info,
            .get = decoder_tp_buffer_status_get,
            .put = decoder_tp_buffer_status,
            .private_value = 1,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC2_TP_BUFFERSTATUS,
            .info = decoder_tp_buffer_status_info,
            .get = decoder_tp_buffer_status_get,
            .put = decoder_tp_buffer_status,
            .private_value = 2,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC3_TP_BUFFERSTATUS,
            .info = decoder_tp_buffer_status_info,
            .get = decoder_tp_buffer_status_get,
            .put = decoder_tp_buffer_status,
            .private_value = 3,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_AC4_PRES_GROUP_IDX,
            .info = decoder_ac4_presentation_group_index_info,
            .get = decoder_ac4_presentation_group_index_get,
            .put = decoder_ac4_presentation_group_index,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_AC4_AUTO_ADMIXING,
            .info = decoder_ac4_auto_admixing_info,
            .get = decoder_ac4_auto_admixing_get,
            .put = decoder_ac4_auto_admixing,
        },
};

static const struct snd_kcontrol_new renderer_controls[] = {
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_SYNCMODE,
            .info = decoder_syncmode_info,
            .get = decoder_syncmode_get,
            .put = decoder_syncmode,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADEC_TRICKMODE,
            .info = decoder_trickmode_info,
            .get = decoder_trickmode_get,
            .put = decoder_trickmode,
        },

};

static const struct snd_kcontrol_new adc_controls[] = {
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADC_OPEN,
            .info = adc_open_info,
            .get = adc_open_get,
            .put = adc_open,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADC_CLOSE,
            .info = adc_close_info,
            .get = adc_close_get,
            .put = adc_close,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADC_CONNECT,
            .info = adc_connect_info,
            .get = adc_connect_get,
            .put = adc_connect,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = ADC_DISCONNECT,
            .info = adc_disconnect_info,
            .get = adc_disconnect_get,
            .put = adc_disconnect,
        },
};

static int _proc_adec_status_show (struct seq_file *m, void *data)
{
    int index = 0;
    ALSA_DECODER_INFO_T *dec = NULL;
    ALSA_RENDERER_INFO_T *ren = NULL;
    adec_src_port_index_ext_type_t inputPort = ADEC_SRC_UNKNOWN;
    int isStarted = 0;
    adec_src_codec_ext_type_t usercodec = ADEC_SRC_CODEC_UNKNOWN;
    adec_src_codec_ext_type_t curCodec = ADEC_SRC_CODEC_UNKNOWN;
    adec_src_codec_ext_type_t srcCodec = ADEC_SRC_CODEC_UNKNOWN;
    unsigned int srcBitRate = 0;
    unsigned int srcSamplingRate = 0;
    unsigned int srcChannel = 0;
    unsigned int outputChannel = 0;
    unsigned int pts = 0;
    int firstLang = 0;
    adec_dolbydrc_mode_ext_type_t drc = ADEC_DOLBY_LINE_MODE;
    adec_downmix_mode_ext_type_t downmix = ADEC_LORO_MODE;
    int sync = 0;
    adec_trick_mode_ext_type_t trick = ADEC_TRICK_NONE;
    adec_dualmono_mode_ext_type_t dualmono = ADEC_DUALMONO_MODE_LR;
    int gain = 0, mute = 0, delay = 0;
    int ease_gain = 0, ease_duration = 0;
    bool ad = false;

    index = *(int *) m->private;

    if (index >= ALSA_ADEC_MAX)
    {
        error ("invalid audio decoder index, index %d.\n", index);
        return -1;
    }

    dec = &decoder_info[index];
    ren = &renderer_info[index];

    if (dec->is_open)
    {
        inputPort = dec->input;
        if (inputPort < ADEC_SRC_UNKNOWN || inputPort > ADEC_SRC_HDMI_DEFAULT)
            inputPort = ADEC_SRC_UNKNOWN;

        isStarted = dec->is_started;

        usercodec = dec->codec;
        if (dec->dec_info != NULL)
        {
            srcCodec = decoder_convert_lxcodec (index);
            if (atmos_decoding_enable == TRUE)
                curCodec = decoder_convert_lxcodec (index);
            else
                curCodec = dec->codec;

            srcBitRate = dec->dec_info->decodedInfo.ui32AvgBitRate;
            srcSamplingRate = dec->dec_info->decodedInfo.samplingFreq;
            srcChannel = dec->dec_info->ui32ChannelNum;
            outputChannel = dec->dec_info->decodedInfo.ui32NumOfChannel;
        }
        firstLang = dec->first_lang.lang;
        drc = dec->dec_mode.drc;
        downmix = dec->dec_mode.downmix;
        sync = ren->sync;
        trick = ren->trick;
        dualmono = dec->dualmono_mode;

        if (ren->ren_info != NULL)
        {
            if (ren->ren_info->status == AUD_STATUS_START)
                AUDIO_GetPresentedPTS (ren->ren_info, &pts);
        }
    }
    if (sndout_get_input_info (index, &gain, &mute, &delay) < 0)
    {
        error ("sndout_get_input_info(index=%d) err\n", index);
    }
    if (sndout_get_gain_duration_info (index, &ease_gain, &ease_duration) < 0)
    {
        error ("sndout_get_gain_duration_info(index=%d) err\n", index);
    }
    ad = alsa_decoder_ad_on_off;

    seq_printf (m, "version=linuxtv-ext-header ver.%d.%d.%d (submissions/%d)\n",
        LINUXTV_EXT_VER_MAJOR, LINUXTV_EXT_VER_MINOR, LINUXTV_EXT_VER_PATCH,
        LINUXTV_EXT_VER_SUBMISSION);
    seq_printf (m, "AdecPortNum=%d\n", index);
    seq_printf (m, "Open=%d\n", dec->is_open);
    seq_printf (m, "Connect=%s\n", alsa_debug_get_name (adec_src_port_index_ext_type_t, inputPort));
    seq_printf (m, "Start=%d\n", isStarted);
    seq_printf (m, "UserCodec=%s\n", alsa_debug_get_name (adec_src_codec_ext_type_t, usercodec));
    seq_printf (m, "CurCodec=%s\n", alsa_debug_get_name (adec_src_codec_ext_type_t, curCodec));
    seq_printf (m, "SrcCodec=%s\n", alsa_debug_get_name (adec_src_codec_ext_type_t, srcCodec));
    seq_printf (m, "SrcBitrate=%d\n", srcBitRate);
    seq_printf (m, "SrcSamplingRate=%d\n", srcSamplingRate);
    seq_printf (m, "SrcChannel=%d\n", srcChannel);
    seq_printf (m, "OutputCodec=%s\n", "PCM");
    seq_printf (m, "OutputChannel=%d\n", outputChannel);
    seq_printf (m, "PTS=%u\n", pts);
    seq_printf (m, "Language=%d\n", firstLang); // TODO: convert int to ascii
    seq_printf (m, "DolbyDRCMode=%s\n", alsa_debug_get_name (adec_dolbydrc_mode_ext_type_t, drc));
    seq_printf (m, "DownmixMode=%s\n", alsa_debug_get_name (adec_downmix_mode_ext_type_t, downmix));
    seq_printf (m, "SyncMode=%d\n", sync);
    seq_printf (m, "TrickMode=%s\n", alsa_debug_get_name (adec_trick_mode_ext_type_t, trick));
    seq_printf (m, "DualmonoMode=%s\n", alsa_debug_get_name (adec_dualmono_mode_ext_type_t,
            dualmono));
    seq_printf (m, "Gain=0x%X\n", gain);
    seq_printf (m, "Mute=%d\n", mute);
    seq_printf (m, "Delay=%d\n", delay);
    seq_printf (m, "Audio Description=%d\n", ad);
    seq_printf (m, "EaseGain=%d\n", ease_gain);
    seq_printf (m, "EaseDuration=%d\n", ease_duration);

    return 0;
}

static int _proc_adec_status_open (struct inode *inode, struct file *file)
{
    int ret;

    ret = single_open (file, _proc_adec_status_show, PDE_DATA (inode));
    if (ret < 0)
        return ret;

    return ret;
}

static struct file_operations _proc_adec_status_fops = {
    .open = _proc_adec_status_open,
    .read = seq_read,
    .llseek = seq_lseek,
    .release = single_release,
};

static int _proc_hdmi_status_show (struct seq_file *m, void *data)
{
    int index = main_audio_index;
    int hdmi_link_index = 0;
    int connected = 0;
    int existAudioData = 0;
    const char *codecName = "UNKNOWN";
    int samplingRate = 0;
    int n_param = 0;
    int cts_param = 0;

    if (index >= 0 && index < ALSA_ADEC_MAX)
    {
        ALSA_DECODER_INFO_T *dec = NULL;
        LX_HDMI_AUDIO_INFO_T hdmiAudioInfo;
        LX_HDMI_AUDIO_INFO_ACR_T hdmiAudioInfoAcr;
        int ret;

        dec = &decoder_info[index];

        if (dec->is_open && (dec->input >= ADEC_SRC_HDMI_PORT0
                && dec->input <= ADEC_SRC_HDMI_DEFAULT))
        {
            connected = 1;

            hdmi_link_index = dec->input - ADEC_SRC_HDMI_PORT0;

            ret =
                hdmi_get_audioinfo (hdmi_link_index, &hdmiAudioInfo, sizeof (LX_HDMI_AUDIO_INFO_T));
            if (ret == RET_OK)
            {
                LX_HDMI_AUDIO_TYPE_T codec = hdmiAudioInfo.audioType;

                if (codec != LX_HDMI_AUDIO_DVI && codec != LX_HDMI_AUDIO_NO_AUDIO
                    && codec != LX_HDMI_AUDIO_DEFAULT)
                {
                    existAudioData = 1;
                }

                codecName = alsa_debug_get_name (LX_HDMI_AUDIO_TYPE_T, hdmiAudioInfo.audioType);

                samplingRate = hdmiAudioInfo.samplingFreq;
            }

            ret =
                hdmi_get_audioacrinfo (hdmi_link_index, &hdmiAudioInfoAcr,
                sizeof (LX_HDMI_AUDIO_INFO_ACR_T));
            if (ret == RET_OK)
            {
                n_param = hdmiAudioInfoAcr.n_param;
                cts_param = hdmiAudioInfoAcr.cts_param;
            }
        }
    }
    else
    {
        debug ("deocder is not opend or not connected with HDMI\n");
    }

    seq_printf (m, "version=linuxtv-ext-header ver.%d.%d.%d (submissions/%d)\n",
        LINUXTV_EXT_VER_MAJOR, LINUXTV_EXT_VER_MINOR, LINUXTV_EXT_VER_PATCH,
        LINUXTV_EXT_VER_SUBMISSION);
    seq_printf (m, "HDMIConnected=%d\n", connected);
    seq_printf (m, "AudioData=%d\n", existAudioData);
    seq_printf (m, "Codec=%s\n", codecName);
    seq_printf (m, "SamplingRate=%d\n", samplingRate);
    seq_printf (m, "N=%d\n", n_param);
    seq_printf (m, "CTS=%d\n", cts_param);

    return 0;
}

static int _proc_hdmi_status_open (struct inode *inode, struct file *file)
{
    int ret;

    ret = single_open (file, _proc_hdmi_status_show, NULL);
    if (ret < 0)
        return ret;

    return ret;
}

static struct file_operations _proc_hdmi_status_fops = {
    .open = _proc_hdmi_status_open,
    .read = seq_read,
    .llseek = seq_lseek,
    .release = single_release,
};

extern struct proc_dir_entry *aproc_seetv;
static int decoder_index[2] = { 0, 1 };

int register_decoder_kcontrols (struct snd_soc_card *card)
{
    int ret = 0;

    ret = snd_soc_add_card_controls (card, decoder_controls, ARRAY_SIZE (decoder_controls));

    if (ret != RET_OK)
    {
        error ("add control is failed (ret %d)\n", ret);
        return ret;
    }

    ret = snd_soc_add_card_controls (card, renderer_controls, ARRAY_SIZE (renderer_controls));

    if (ret != RET_OK)
    {
        error ("add control is failed (ret %d)\n", ret);
        return ret;
    }

    ret = snd_soc_add_card_controls (card, adc_controls, ARRAY_SIZE (adc_controls));

    if (ret != RET_OK)
    {
        error ("add control is failed (ret %d)\n", ret);
        return ret;
    }

    // create proc node for debug status
    proc_create_data ("adec.p0", 0440, aproc_seetv, &_proc_adec_status_fops, &decoder_index[0]);
    proc_create_data ("adec.p1", 0440, aproc_seetv, &_proc_adec_status_fops, &decoder_index[1]);
    proc_create_data ("hdmi", 0440, aproc_seetv, &_proc_hdmi_status_fops, NULL);

    info ("completed \n");
    return ret;
}
