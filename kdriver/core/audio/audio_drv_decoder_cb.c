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



/** @file	audio_drv_decoder_cb.c
 *
 *  main driver implementation for  audio decoder device.
 *  audio decoder device will teach you how to make device driver with new platform.
 *
 *  author	wonchang.shin (wonchang.shin@lge.com)
 *  version	0.1
 *  date		2013.03.09
 *  note		Additional information.
 *
 *  @addtogroup lg1150_audio
 *	@{
 */

/*----------------------------------------------------------------------------------------
    File Inclusions
----------------------------------------------------------------------------------------*/
#include "audio_drv_hal_mixedIP.h"
#include "audio_drv_hal.h"

#include "audio_imc_func.h"
#include "common/adec_media_type.h"
#include "buffer/adec_buf_helper.h"

#include "audio_drv_decoder.h"
#include "audio_drv_master.h"
#include "audio_drv_renderer.h"

#include "log.h"

#define trace(fmt,args...)	logm_trace(aud_decoder,fmt,##args)
#define debug(fmt,args...)	logm_debug(aud_decoder,fmt,##args)
#define info(fmt,args...)	logm_info(aud_decoder,fmt,##args)
#define error(fmt,args...)	logm_error(aud_decoder,fmt,##args)

extern AUD_DECODER_ID_T _gMainAudioIndex;

extern LX_AUD_MS12_VERSION_T gKdrvAudMS12Ver;

extern UINT8 _AUDIO_SetChannelMode (DecEvtESDecInfoParam * pEsInfoParam,
    LX_AUD_DECODED_INFO_T * pDecodedInfo);
extern LX_AUD_CODEC_T _AUDIO_ConvertCodecType (ADEC_MEDIA_TYPE mediaType);

BOOLEAN g_bEnableDecErrorCb = TRUE;

// refer to LX_AUD_CODEC_T
static const char *decoder_codec_name[] = {
    "UNKNOWN",
    "PCM",
    "AC3",
    "AAC",
    "DRA",
    "MP3",
    "MPEG_H",
    "AC4",
    "WMA_PRO",
    "DTS_M6",
    "VORBIS",
    "AMR_WB",
    "AMR_NB",
    "ADPCM",
    "RA8",
    "FLAC",
    "OPUS",
    "AAC_ENC",
    "AC3_ENC",
    "MP3_ENC",
    "DTS_ENC",
    "MAT",
    "AAC_BYPASS",
    "AC3_IEC60958",
    "DTS_CD",
    "EAC3_ATMOS",
    "AC4_ATMOS",
    "DTS_HD",
    "DTS_EXPRESS",
    "DTS_HD_DTS",
    "AAC_ELD",
    "EAC3_IEC60958",
    "DTS_IEC60958",
    "DTS_HD_IEC60958",
    "AAC_IEC60958",
    "MAT_IEC60958",
    "undefined",
};

const char *_AUDIO_GetCodecName (ADEC_MEDIA_TYPE mediaType)
{
    if (mediaType >= ADEC_MEDIA_MAX)
        return decoder_codec_name[LX_AUD_CODEC_MAX - 1];
    else
        return decoder_codec_name[_AUDIO_ConvertCodecType (mediaType)];
}

/**
 * Notify AAC 5.1 Dual Decoding Case to disable PIP HP audio output.
 *
 * @param 	allocDev	[in] The allocated decoder index.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		.
 */
static SINT32 _AUDIO_NotifyAAC51DualDecoding (UINT32 allocDev)
{
    SINT32 decIndex = 0;
    BOOLEAN notiFlag = FALSE;
    struct aud_decoder_info *pDecInfo, *pDecInfo0, *pDecInfo1;
    int ch0, ch1;

    /* Check a audio decoder index. */
    decIndex = GET_DEC_INDEX (allocDev);
    if ((decIndex < 0) || (decIndex >= DEV_DEC_NUM))
    {
        AUD_KDRV_ERROR ("decoder index(%d) is invalid!!!\n", decIndex);
        return RET_ERROR;
    }

    pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (decIndex);
    pDecInfo0 = KDRV_AUDIO_GetDecoderInfoIndex (0);
    pDecInfo1 = KDRV_AUDIO_GetDecoderInfoIndex (1);
    ch0 = ch1 = 0;

    /* Check a audio dsp performance issue. */
    if ((pDecInfo0 != NULL && pDecInfo1 != NULL) && (pDecInfo0->decodedInfo.codecType == LX_AUD_CODEC_AAC) && (pDecInfo1->decodedInfo.codecType == LX_AUD_CODEC_AAC))   //AAC Dual Decoding.
    {
        ch0 = pDecInfo0->ui32ChannelNum;
        ch1 = pDecInfo1->ui32ChannelNum;

        /* Check a AD On status to disable above AD 2 channel audio. */
        if (pDecInfo != NULL && pDecInfo->decMode.bSetAD == FALSE)
        {
            /* Check a AAC 5.1 Dual Decoding to disable Sub 5.1 channel audio. */
            if ((pDecInfo0->ui32ChannelNum == 6) && (pDecInfo1->ui32ChannelNum == 6))   //AAC Dual 5.1CH
                notiFlag = TRUE;
        }
        else
        {
            /* Check a AD On status to disable above AD 2 channel audio. */
            if (pDecInfo0->ui32ChannelNum == 6 && pDecInfo1->ui32ChannelNum > 2)        //AAC AD above 2 CH
                notiFlag = TRUE;
            else if (pDecInfo1->ui32ChannelNum == 6 && pDecInfo0->ui32ChannelNum > 2)   //AAC AD above 2 CH
                notiFlag = TRUE;
        }
    }

    /* Check a AC4 5.1 dual or AD above 2 channel flag to stop sub audio decoding in app. level. */
    if (notiFlag == TRUE)
    {
        AUDIO_NotifyEvent_ (LX_AUD_DEV_DEC0, LX_AUD_EVENT_DEC_AAC51_DUAL);
        AUDIO_NotifyEvent_ (LX_AUD_DEV_DEC1, LX_AUD_EVENT_DEC_AAC51_DUAL);

        AUD_KDRV_INFO ("Dec Info(%x) : NotifyAAC51Dual(%d, %d), notiFlag = %d\n", allocDev,
            ch0, ch1, notiFlag);
    }

    AUD_KDRV_IMC_NOTI ("Dec Info(%x) : NotifyAAC51Dual(%d, %d), notiFlag = %d\n", allocDev,
        ch0, ch1, notiFlag);

    return RET_OK;
}

/**
 * Notify AC4 5.1 Dual Decoding Case to disable Dual AC-4 audio output.
 *
 * @param 	allocDev	[in] The allocated decoder index.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		.
 */
static SINT32 _AUDIO_NotifyAC4DualDecoding (UINT32 allocDev)
{
    SINT32 decIndex = 0;
    BOOLEAN notiFlag = FALSE;
    struct aud_decoder_info *pDecInfo0, *pDecInfo1;
    int ch0, ch1;

    /* Check a audio decoder index. */
    decIndex = GET_DEC_INDEX (allocDev);
    if ((decIndex < 0) || (decIndex >= DEV_DEC_NUM))
    {
        AUD_KDRV_ERROR ("decoder index(%d) is invalid!!!\n", decIndex);
        return RET_ERROR;
    }

    pDecInfo0 = KDRV_AUDIO_GetDecoderInfoIndex (0);
    pDecInfo1 = KDRV_AUDIO_GetDecoderInfoIndex (1);
    ch0 = ch1 = 0;

    /* Check a audio dsp performance issue. */
    if ((pDecInfo0 != NULL && pDecInfo1 != NULL) && (pDecInfo0->decodedInfo.codecType == LX_AUD_CODEC_AC4) && (pDecInfo1->decodedInfo.codecType == LX_AUD_CODEC_AC4))   //AC4 Dual Decoding.
    {
        ch0 = pDecInfo0->ui32ChannelNum;
        ch1 = pDecInfo1->ui32ChannelNum;

        /* Check a AD On status to disable above AD 2 channel audio. */
        if (pDecInfo0->ui32ChannelNum >= 6 && pDecInfo1->ui32ChannelNum > 2)    //AC4 5.1 above 2 CH
            notiFlag = TRUE;
        else if (pDecInfo1->ui32ChannelNum >= 6 && pDecInfo0->ui32ChannelNum > 2)       //AC4 5.1 above 2 CH
            notiFlag = TRUE;
    }

    /* Check a AC4 5.1 dual or AD above 2 channel flag to stop sub audio decoding in app. level. */
    if (notiFlag == TRUE)
    {
        AUDIO_NotifyEvent_ (LX_AUD_DEV_DEC0, LX_AUD_EVENT_DEC_AC4_DUAL);
        AUDIO_NotifyEvent_ (LX_AUD_DEV_DEC1, LX_AUD_EVENT_DEC_AC4_DUAL);

        AUD_KDRV_INFO ("Dec Info(%x) : NotifyAC4DualDecoding(%d, %d), notiFlag = %d\n", allocDev,
            ch0, ch1, notiFlag);
    }

    AUD_KDRV_IMC_NOTI ("Dec Info(%x) : NotifyAC4DualDecoding(%d, %d), notiFlag = %d\n", allocDev,
        ch0, ch1, notiFlag);

    return RET_OK;
}

static BOOLEAN _AUDIO_DecodedInfoCb_AC3 (LX_AUD_DECODED_INFO_T * pDecodedInfo,
    DecEvtESDecInfoParam * pEsInfoParam, struct aud_decoder_info *pDecInfo)
{
    DecAC3EsInfo ac3EsInfo;
    BOOLEAN bEsInfoChanged = FALSE;

    pDecodedInfo->esInfo.ac3ESInfo.bitRate = pEsInfoParam->avg_bit_rate / (1000 * 32);
    pDecodedInfo->esInfo.ac3ESInfo.sampleRate = pEsInfoParam->sample_rate / 1000;

    memcpy (&ac3EsInfo, pEsInfoParam->es_info, sizeof (DecAC3EsInfo));

    if ((pDecodedInfo->esInfo.ac3ESInfo.EAC3 != ac3EsInfo.EAC3)
        || (pDecodedInfo->esInfo.ac3ESInfo.ATMOS != ac3EsInfo.ATMOS)
        || (pDecodedInfo->esInfo.ac3ESInfo.channelNum != ac3EsInfo.num_of_channel))
    {
        AUD_KDRV_INFO
            ("AC3 Es Info :: eac3 : %d, ATMOS : %d, channelNum : %d\n",
            ac3EsInfo.EAC3, ac3EsInfo.ATMOS, ac3EsInfo.num_of_channel);
        bEsInfoChanged = TRUE;
    }

    pDecodedInfo->esInfo.ac3ESInfo.EAC3 = ac3EsInfo.EAC3;
    //2017.07.17, QEVENTSIXT-40683
    pDecodedInfo->esInfo.ac3ESInfo.ATMOS = 0;
    pDecodedInfo->esInfo.ac3ESInfo.channelNum = ac3EsInfo.num_of_channel;

    //Set a detail audio codec type.
    if (ac3EsInfo.EAC3 == 0)
        pDecInfo->codecDetailType = LX_AUD_CODEC_DETAIL_AC3;
    else
        pDecInfo->codecDetailType = LX_AUD_CODEC_DETAIL_EAC3;

    if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20)     //2017.06.27, TVPLAT-3176
    {
        if ((ac3EsInfo.ATMOS == 1)
            && (ac3EsInfo.num_of_channel == 6 || ac3EsInfo.num_of_channel == 8))
        {
            //2017.07.17, QEVENTSIXT-40683
            pDecodedInfo->esInfo.ac3ESInfo.ATMOS = ac3EsInfo.ATMOS;

            pDecInfo->codecDetailType = LX_AUD_CODEC_DETAIL_ATMOS;
        }
    }
    else
    {
        if ((ac3EsInfo.ATMOS == 1) && (ac3EsInfo.num_of_channel != 8))
        {
            //2017.07.17, QEVENTSIXT-40683
            pDecodedInfo->esInfo.ac3ESInfo.ATMOS = ac3EsInfo.ATMOS;

            pDecInfo->codecDetailType = LX_AUD_CODEC_DETAIL_ATMOS;
        }
    }

    return bEsInfoChanged;
}

static BOOLEAN _AUDIO_DecodedInfoCb_AC4 (LX_AUD_DECODED_INFO_T * pDecodedInfo,
    DecEvtESDecInfoParam * pEsInfoParam, struct aud_decoder_info *pDecInfo)
{
    DecAC4EsInfo ac4EsInfo;
    BOOLEAN bEsInfoChanged = FALSE;

    pDecodedInfo->esInfo.ac3ESInfo.bitRate = pEsInfoParam->avg_bit_rate / (1000 * 32);
    pDecodedInfo->esInfo.ac3ESInfo.sampleRate = pEsInfoParam->sample_rate / 1000;

    memcpy (&ac4EsInfo, pEsInfoParam->es_info, sizeof (DecAC4EsInfo));

    if ((pDecodedInfo->esInfo.ac3ESInfo.channelNum != ac4EsInfo.num_of_channel)
        || (pDecodedInfo->esInfo.ac3ESInfo.ATMOS != ac4EsInfo.ATMOS))
    {
        AUD_KDRV_INFO ("AC4 Es Info :: ATMOS : %d, channelNum : %d\n", ac4EsInfo.ATMOS,
            ac4EsInfo.num_of_channel);
        bEsInfoChanged = TRUE;
    }

    //2017.07.17, QEVENTSIXT-40683
    pDecodedInfo->esInfo.ac3ESInfo.ATMOS = 0;
    pDecodedInfo->esInfo.ac3ESInfo.channelNum = ac4EsInfo.num_of_channel;

    //Set a detail audio codec type.
    if (ac4EsInfo.ATMOS == 1)
    {
        //2017.07.17, QEVENTSIXT-40683
        pDecodedInfo->esInfo.ac3ESInfo.ATMOS = ac4EsInfo.ATMOS;

        pDecInfo->codecDetailType = LX_AUD_CODEC_DETAIL_ATMOS;
    }
    else
    {
        pDecInfo->codecDetailType = LX_AUD_CODEC_DETAIL_AC4;
    }

    //Check a AC4 5.1 dual decoding case.
    (void) _AUDIO_NotifyAC4DualDecoding (pDecInfo->ui32AllocDev);

    return bEsInfoChanged;
}

static void _AUDIO_DecodedInfoCb_MAT (LX_AUD_DECODED_INFO_T * pDecodedInfo,
    DecEvtESDecInfoParam * pEsInfoParam, struct aud_decoder_info *pDecInfo)
{
    DecMATEsInfo matEsInfo;

    pDecodedInfo->esInfo.ac3ESInfo.bitRate = pEsInfoParam->avg_bit_rate / (1000 * 32);
    pDecodedInfo->esInfo.ac3ESInfo.sampleRate = pEsInfoParam->sample_rate / 1000;

    memcpy (&matEsInfo, pEsInfoParam->es_info, sizeof (DecMATEsInfo));

    if ((pDecodedInfo->esInfo.ac3ESInfo.channelNum != matEsInfo.num_of_channel)
        || (pDecodedInfo->esInfo.ac3ESInfo.ATMOS != matEsInfo.ATMOS))
    {
        AUD_KDRV_INFO ("MAT Es Info :: DTHD : %d, ATMOS : %d, channelNum : %d\n", matEsInfo.DTHD,
            matEsInfo.ATMOS, matEsInfo.num_of_channel);
    }

    pDecodedInfo->esInfo.ac3ESInfo.ATMOS = matEsInfo.ATMOS;
    pDecodedInfo->esInfo.ac3ESInfo.channelNum = matEsInfo.num_of_channel;

    //Set a detail audio codec type.
    if (matEsInfo.DTHD == 1 && matEsInfo.ATMOS == 1)
        pDecInfo->codecDetailType = LX_AUD_CODEC_DETAIL_TRUE_HD_ATMOS;
    else if (matEsInfo.DTHD == 1 && matEsInfo.ATMOS == 0)
        pDecInfo->codecDetailType = LX_AUD_CODEC_DETAIL_TRUE_HD;
    else if (matEsInfo.DTHD == 0 && matEsInfo.ATMOS == 1)
        pDecInfo->codecDetailType = LX_AUD_CODEC_DETAIL_MAT_ATMOS;
    else
        pDecInfo->codecDetailType = LX_AUD_CODEC_DETAIL_MAT;

    return;
}

static void _AUDIO_DecodedInfoCb_AAC (LX_AUD_DECODED_INFO_T * pDecodedInfo,
    DecEvtESDecInfoParam * pEsInfoParam, struct aud_decoder_info *pDecInfo)
{
    DecHEAACEsInfo heaacEsInfo;

    memcpy (&heaacEsInfo, pEsInfoParam->es_info, sizeof (DecHEAACEsInfo));

    if ((pDecodedInfo->esInfo.heAAcEsInfo.version != heaacEsInfo.version)
        || (pDecodedInfo->esInfo.heAAcEsInfo.transmissionformat !=
            heaacEsInfo.transmissionformat)
        || (pDecodedInfo->esInfo.heAAcEsInfo.channelNum != heaacEsInfo.num_of_channel))
    {
        AUD_KDRV_INFO
            ("AAC Es Info :: version : %d, transmissionformat : %d, channelNum : %d\n",
            heaacEsInfo.version, heaacEsInfo.transmissionformat, heaacEsInfo.num_of_channel);
    }

    pDecodedInfo->esInfo.heAAcEsInfo.version = heaacEsInfo.version;
    pDecodedInfo->esInfo.heAAcEsInfo.transmissionformat = heaacEsInfo.transmissionformat;

    pDecodedInfo->esInfo.heAAcEsInfo.channelNum = heaacEsInfo.num_of_channel;

    //Set a detail audio codec type.
    if (heaacEsInfo.version == 0)
        pDecInfo->codecDetailType = LX_AUD_CODEC_DETAIL_AAC;
    else if (heaacEsInfo.version == 1)
        pDecInfo->codecDetailType = LX_AUD_CODEC_DETAIL_HEAACV1;
    else
        pDecInfo->codecDetailType = LX_AUD_CODEC_DETAIL_HEAACV2;

    //Check a chip revision
    if (lx_chip () == LX_CHIP_L18F)
    {
        //Check a AAC 5.1 dual decoding case.
        (void) _AUDIO_NotifyAAC51DualDecoding (pDecInfo->ui32AllocDev);
    }

    return;
}

static void _AUDIO_DecodedInfoCb_MP3 (LX_AUD_DECODED_INFO_T * pDecodedInfo,
    DecEvtESDecInfoParam * pEsInfoParam, struct aud_decoder_info *pDecInfo)
{
    DecMPEGEsInfo mpegEsInfo;

    pDecodedInfo->esInfo.mpegESInfo.bitRate = pEsInfoParam->avg_bit_rate / (1000 * 32);
    pDecodedInfo->esInfo.mpegESInfo.sampleRate = pEsInfoParam->sample_rate / 1000;
    pDecodedInfo->esInfo.mpegESInfo.channelNum = pDecInfo->ui32ChannelNum;

    memcpy (&mpegEsInfo, pEsInfoParam->es_info, sizeof (DecMPEGEsInfo));
    pDecodedInfo->esInfo.mpegESInfo.layer = mpegEsInfo.layer;

    return;
}

/**
 * callback function to update Decoded ES inforamtion.
 * @see		_AUDIO_RegisterDecoderEvent().
 */
static SINT32 _AUDIO_DecodedInfoCb (void *_param, int _paramLen, void *_cbParam)
{
    DecEvtESDecInfoParam *pEsInfoParam = (DecEvtESDecInfoParam *) _param;
    struct aud_decoder_info *pDecInfo = _cbParam;
    LX_AUD_DECODED_INFO_T *pDecodedInfo = &(pDecInfo->decodedInfo);
    LX_AUD_DEV_T allocDev = pDecInfo->ui32AllocDev;

    LX_AUD_DECODER_AUDIO_MODE_T prevAudioMode;  ///< Audio Mode refer to LX_AUD_DECODER_AUDIO_MODE_T
    BOOLEAN bNotifyEvent = FALSE;
    BOOLEAN bEsInfoChanged = FALSE;

    if (_paramLen != sizeof (DecEvtESDecInfoParam))
    {
        AUD_KDRV_ERROR ("Dec Es Info : Param Length Error[Expected:%zd][Input:%d]\n",
            sizeof (DecEvtESDecInfoParam), _paramLen);
        return RET_ERROR;
    }

    if (pDecInfo->alloc_dev == NULL)
    {
        AUD_KDRV_ERROR ("DecInfo alloc_dev is NULL\n");
        return RET_ERROR;
    }

    //Set a audio codec type.
    pDecodedInfo->esInfo.adecFormat = _AUDIO_ConvertCodecType (pEsInfoParam->media_type);

    //Save a previous audio mode.
    prevAudioMode = pDecodedInfo->esInfo.audioMode;

    //Set a audio channel mode and audio mode.
    pDecInfo->ui32ChannelNum = _AUDIO_SetChannelMode (pEsInfoParam, pDecodedInfo);

    //Set a decoded information notification for LMF play case.(2014-12-29)
    //Add a dual mono channel mode for DLNA and Hikari VoD Service in JP Model.(2015-10-05)
    if ((pDecInfo->alloc_dev->devType == LX_AUD_DEV_TYPE_DEC)
        && (pDecInfo->decParam.input == LX_AUD_INPUT_SYSTEM))
    {
        /* Do not send event if average bit rate is changed. */
        if ((pDecodedInfo->codecType !=
                _AUDIO_ConvertCodecType (pEsInfoParam->media_type))
            || (pDecodedInfo->samplingFreq != pEsInfoParam->sample_rate)
            || (pDecodedInfo->ui32NumOfChannel != pEsInfoParam->num_of_channel)
            || (pDecodedInfo->ui32BitPerSample != pEsInfoParam->bit_per_sample)
            || (pDecodedInfo->esInfo.audioMode != prevAudioMode)
            || (pDecInfo->acmod != pEsInfoParam->channel_mode))
        {
            bNotifyEvent = TRUE;
        }
    }

    if ((pDecodedInfo->codecType != _AUDIO_ConvertCodecType (pEsInfoParam->media_type))
        || (pDecodedInfo->samplingFreq != pEsInfoParam->sample_rate)
        || (pDecodedInfo->ui32NumOfChannel != pEsInfoParam->num_of_channel)
        || (pDecodedInfo->ui32BitPerSample != pEsInfoParam->bit_per_sample)
        || (pDecodedInfo->esInfo.audioMode != prevAudioMode))
    {
        AUD_KDRV_INFO
            ("Dec Info(%x) : Type(%s(%d)), Fs(%d), Ch(%d), Cm(%d), PAm(%d)\n",
            allocDev, _AUDIO_GetCodecName (pEsInfoParam->media_type), pEsInfoParam->media_type,
            pEsInfoParam->sample_rate, pEsInfoParam->num_of_channel, pEsInfoParam->channel_mode,
            prevAudioMode);
    }

    //Update a additional decoded info.
    pDecodedInfo->codecType = _AUDIO_ConvertCodecType (pEsInfoParam->media_type);

    //Set a audio SPDIF ES Available.
    if ((pDecodedInfo->codecType == LX_AUD_CODEC_AC3) ||
        (pDecodedInfo->codecType == LX_AUD_CODEC_AC4) ||
        (pDecodedInfo->codecType == LX_AUD_CODEC_AAC))
    {
        pDecInfo->bSpdifESAvail = TRUE;
    }
    else
        pDecInfo->bSpdifESAvail = FALSE;

    //Copy a additional decoded es info for app.
    if (pDecodedInfo->esInfo.adecFormat == LX_AUD_CODEC_AC3)
        bEsInfoChanged = _AUDIO_DecodedInfoCb_AC3 (pDecodedInfo, pEsInfoParam, pDecInfo);
    else if (pDecodedInfo->esInfo.adecFormat == LX_AUD_CODEC_MP3)
        _AUDIO_DecodedInfoCb_MP3 (pDecodedInfo, pEsInfoParam, pDecInfo);
    else if (pDecodedInfo->esInfo.adecFormat == LX_AUD_CODEC_AAC)
        _AUDIO_DecodedInfoCb_AAC (pDecodedInfo, pEsInfoParam, pDecInfo);
    else if (pDecodedInfo->esInfo.adecFormat == LX_AUD_CODEC_AC4)
        bEsInfoChanged = _AUDIO_DecodedInfoCb_AC4 (pDecodedInfo, pEsInfoParam, pDecInfo);
    else if (pDecodedInfo->esInfo.adecFormat == LX_AUD_CODEC_MAT)
        _AUDIO_DecodedInfoCb_MAT (pDecodedInfo, pEsInfoParam, pDecInfo);

    if (bEsInfoChanged == TRUE)
        bNotifyEvent = TRUE;

    pDecodedInfo->ui32AvgBitRate = pEsInfoParam->avg_bit_rate;
    pDecodedInfo->ui32NumOfChannel = pEsInfoParam->num_of_channel;
    pDecodedInfo->ui32BitPerSample = pEsInfoParam->bit_per_sample;
    pDecInfo->acmod = pEsInfoParam->channel_mode;
    pDecodedInfo->samplingFreq = pEsInfoParam->sample_rate;

    if (bNotifyEvent == TRUE && pDecInfo->alloc_dev)
    {
        pDecInfo->decodedCount++;
        AUDIO_NotifyEvent (pDecInfo->alloc_dev, LX_AUD_EVENT_DEC_DECODED_INFO);
    }

    AUD_KDRV_IMC_NOTI
        ("Dec Info(%x) : Type(%s(%d)), Fs(%d), Ch(%d), Cm(%d), PAm(%d)\n", allocDev,
        _AUDIO_GetCodecName (pEsInfoParam->media_type), pEsInfoParam->media_type,
        pEsInfoParam->sample_rate, pEsInfoParam->num_of_channel, pEsInfoParam->channel_mode,
        prevAudioMode);

    return RET_OK;
}

/**
 * callback function to update decodable inforamtion.
 * @see		_AUDIO_RegisterDecoderEvent().
 */
static SINT32 _AUDIO_TpIsDecodableCb (void *_param, int _paramLen, void *_cbParam)
{
    struct aud_decoder_info *pDecInfo = _cbParam;
    TpEvtESExistInfoParam *pEsExistInfo = (TpEvtESExistInfoParam *) _param;
    UINT32 *pIsDecodable = &(pDecInfo->decIsDecodable);

    if (_paramLen != sizeof (TpEvtESExistInfoParam))
    {
        AUD_KDRV_ERROR ("Decodable : Param Length Error[Expected:%zd][Input:%d]\n",
            sizeof (TpEvtESExistInfoParam), _paramLen);
        return RET_ERROR;
    }

    if (pDecInfo->ui32AllocDev < LX_AUD_DEV_DEC0 || pDecInfo->ui32AllocDev > LX_AUD_DEV_DEC1)
    {
        AUD_KDRV_ERROR ("Check Decodable : ui32AllocDev [%x]\n", pDecInfo->ui32AllocDev);
        return RET_ERROR;
    }

    *pIsDecodable = pEsExistInfo->es_exist;

    AUD_KDRV_IMC_NOTI ("Dec Decodable(%x) : %d\n", pDecInfo->ui32AllocDev, pEsExistInfo->es_exist);
    return RET_OK;
}

/**
 * callback function to notificate Decoder error inforamtion.
 * @see		_AUDIO_RegisterDecoderEvent().
 */
static SINT32 _AUDIO_DecErrorCb (void *_param, int _paramLen, void *_cbParam)
{
    DecEvtDecErrorParam *pErrorParam = (DecEvtDecErrorParam *) _param;
    struct aud_decoder_info *info = _cbParam;

    if (_paramLen != sizeof (DecEvtDecErrorParam))
    {
        AUD_KDRV_ERROR ("Dec Error : Param Length Error[Expected:%zd][Input:%d]\n",
            sizeof (DecEvtDecErrorParam), _paramLen);
        return RET_ERROR;
    }

    if (!info->alloc_dev)
    {
        error ("no dev\n");
        return RET_ERROR;
    }

    if (g_bEnableDecErrorCb == TRUE)
    {
        if (pErrorParam->error_type == 1 || pErrorParam->error_type == 2)       // fatal decoding error(1), Sampling rate º¯°æ½Ã Error 2
        {
            if (info->decParam.codecType == LX_AUD_CODEC_DRA)
            {
                KDRV_AUDIO_StopRenderer (info->alloc_dev->index, LX_AUD_DEV_OUT_PCM);
                AUDIO_StopDecoder (info);

                KDRV_AUDIO_FlushRenderer (info->alloc_dev->index, LX_AUD_DEV_OUT_PCM);
                AUDIO_FlushDecoder (info);

                AUDIO_InitDecoder (info);
                KDRV_AUDIO_StartRenderer (info->alloc_dev->index, LX_AUD_DEV_OUT_PCM);
                AUDIO_StartDecoder (info);
            }
            else
            {
                AUDIO_StopDecoder (info);

                if (info->decParam.input != LX_AUD_INPUT_SYSTEM)
                {
                    AUDIO_FlushDecoder (info);
                }

                AUDIO_InitDecoder (info);
                AUDIO_StartDecoder (info);
            }
        }
    }

    AUDIO_NotifyEvent (info->alloc_dev, LX_AUD_EVENT_DEC_ERROR);

    AUD_KDRV_IMC_NOTI ("Dec Error(%x) : Type(%s(%d)), Err(%d)\n", info->alloc_dev->dev,
        _AUDIO_GetCodecName (pErrorParam->media_type), pErrorParam->media_type,
        pErrorParam->error_type);
    return RET_OK;
}

/**
 * callback function to notificate TP input error inforamtion.
 * @see		_AUDIO_RegisterDecoderEvent().
 */
static SINT32 _AUDIO_TpErrorCb (void *_param, int _paramLen, void *_cbParam)
{

    TpEvtPdecErrorParam *pErrorParam = (TpEvtPdecErrorParam *) _param;
    struct aud_decoder_info *info = _cbParam;

    if (_paramLen != sizeof (TpEvtPdecErrorParam))
    {
        AUD_KDRV_ERROR ("TP Error : Param Length Error[Expected:%zd][Input:%d]\n",
            sizeof (TpEvtPdecErrorParam), _paramLen);
        return RET_ERROR;
    }

    if (!info->alloc_dev)
    {
        error ("no dev\n");
        return RET_ERROR;
    }

    if (pErrorParam->error_type == 1)   // fatal error
    {
        AUDIO_StopDecoder (info);
        AUDIO_FlushDecoder (info);
        AUDIO_InitDecoder (info);
        AUDIO_StartDecoder (info);
    }

    AUDIO_NotifyEvent (info->alloc_dev, LX_AUD_EVENT_DEC_ERROR);

    AUD_KDRV_IMC_NOTI ("TP Error(%x) : Type(%s(%d)), Err(%d)\n", info->alloc_dev->dev,
        _AUDIO_GetCodecName (pErrorParam->media_type), pErrorParam->media_type,
        pErrorParam->error_type);
    return RET_OK;
}

/**
 * callback function to notificate SIF input frequency error inforamtion.
 * @see		_AUDIO_RegisterDecoderEvent().
 */
static SINT32 _AUDIO_SifFreqErrorCb (void *_param, int _paramLen, void *_cbParam)
{
    SifEvtUnstableFreq *pErrorParam = (SifEvtUnstableFreq *) _param;
    struct aud_decoder_info *pDecInfo = _cbParam;
    AUD_DEV_INFO_T *alloc_dev;
    UINT32 allocDev = pDecInfo->ui32AllocDev;
    UINT32 ui32ResetCount = 0;

    if (_paramLen != sizeof (SifEvtUnstableFreq))
    {
        AUD_KDRV_ERROR ("IF Error : Param Length Error[Expected:%zd][Input:%d]\n",
            sizeof (SifEvtUnstableFreq), _paramLen);
        return RET_ERROR;
    }

    if (pDecInfo->ui32AllocDev < LX_AUD_DEV_DEC0 || pDecInfo->ui32AllocDev > LX_AUD_DEV_DEC1)
    {
        AUD_KDRV_ERROR ("Check CB ui32AllocDev [%d][%x]\n", pDecInfo->ui32AllocDev,
            pDecInfo->ui32AllocDev);
        return RET_ERROR;
    }

    /* Get a decoder number for allocated decoder. */
    alloc_dev = pDecInfo->alloc_dev;
    if (alloc_dev == NULL)
    {
        AUD_KDRV_ERROR ("AUDIO_GetDevInfo(%x) failed.\n", allocDev);
        return RET_ERROR;
    }

    // Check a main decoder number
    if (alloc_dev->index != _gMainAudioIndex)
    {
        AUD_KDRV_IMC_NOTI ("SIF Error : index(%d), main(%d)\n", alloc_dev->index, _gMainAudioIndex);
        return RET_OK;
    }

#ifndef _AUDIO_FPGA_TEST
    //Resets a AAD clock registers.
    (void) MIXED_IP_AUDIO_ResetAADClockRegisters ();
#endif

    //Update DSP1 Clock Reset Counter for debug
    ui32ResetCount = AUDIO_ReadReg (LX_AUD_REG_DEBUG_DSP1_RESET);
    (void) AUDIO_WriteReg (LX_AUD_REG_DEBUG_DSP1_RESET, ui32ResetCount + 0x10000);
    AUD_KDRV_NOTI ("AAD ClockFreq(%d) not changed(count = 0x%X)\n", pErrorParam->frequency,
        ui32ResetCount + 0x10000);

    AUD_KDRV_IMC_NOTI ("SIF Error(%x) : Freq(%d)\n", allocDev, pErrorParam->frequency);
    return RET_OK;
}

/**
 * callback function to update decoded status.
 * @see		_AUDIO_RegisterDecoderEvent().
 */
static SINT32 _AUDIO_DecStatusCb (void *_param, int _paramLen, void *_cbParam)
{
    DecEvtDecIndexParam *pDecIndexParam = (DecEvtDecIndexParam *) _param;
    struct aud_decoder_info *pDecInfo = _cbParam;

    if (_paramLen != sizeof (DecEvtDecIndexParam))
    {
        AUD_KDRV_ERROR ("Dec Index Param : Param Length Error[Expected:%zd][Input:%d]\n",
            sizeof (DecEvtDecIndexParam), _paramLen);
        return RET_ERROR;
    }

    //Copy a additional decoded info.
    pDecInfo->decodedStatus.ui32DecodedIndex = pDecIndexParam->index;
    pDecInfo->decodedStatus.ui64Timestamp =
        pDecInfo->ui64Timestamp[pDecIndexParam->index % CPB_AUI_INDEX_COUNT];

    // Print For Debug
    AUD_KDRV_IMC_NOTI ("Dec(%x) : Idx(%5d), Ts(%10d)\n", pDecInfo->ui32AllocDev,
        pDecIndexParam->index, pDecIndexParam->timestamp);
    return RET_OK;
}

/**
 * callback function to update decoded end.
 * @see		_AUDIO_RegisterDecoderEvent().
 */
static SINT32 _AUDIO_DecodedEndCb (void *_param, int _paramLen, void *_cbParam)
{
    struct aud_decoder_info *pDecInfo = _cbParam;

    if (!pDecInfo->alloc_dev)
    {
        error ("no dev\n");
        return RET_ERROR;
    }

    AUDIO_NotifyEvent (pDecInfo->alloc_dev, LX_AUD_EVENT_DECODED_END);

    AUD_KDRV_IMC_NOTI ("Dec(%x) Decoded End\n", pDecInfo->alloc_dev->dev);
    return RET_OK;
}

#ifdef SUPPORT_MPEGH_UI_PARAM
/**
 * callback function to notificate MPEG_H XML UI inforamtion.
 * @see     _AUDIO_RegisterDecoderEvent().
 */
static SINT32 _AUDIO_MpeghXmlUiInfoCb (void *_param, int _paramLen, void *_cbParam)
{
    struct aud_decoder_info *pDecInfo = _cbParam;
    LX_AUD_DEV_T allocDev = pDecInfo->ui32AllocDev;
    DecMPEGHUIInfo *pMpeghUiInfo = (DecMPEGHUIInfo *) _param;

    if (_paramLen != sizeof (DecMPEGHUIInfo))
    {
        AUD_KDRV_ERROR ("MPEG UI Info : Param Length Error[Expected:%zd][Input:%d]\n",
            sizeof (DecMPEGHUIInfo), _paramLen);
        return RET_ERROR;
    }

    if (pMpeghUiInfo->xmlsize < MPEGH_SIZE_OF_GET_UI)
        pDecInfo->sizeOfGetMpeghUI = pMpeghUiInfo->xmlsize;
    else
        pDecInfo->sizeOfGetMpeghUI = MPEGH_SIZE_OF_GET_UI;

    if (!pDecInfo->alloc_dev)
    {
        error ("no dev\n");
        return RET_ERROR;
    }

    AUDIO_NotifyEvent (pDecInfo->alloc_dev, LX_AUD_EVENT_DEC_MPEGH_UI);

    AUD_KDRV_IMC_NOTI ("Dev(%x) : xmlsize(%d)\n", allocDev, pMpeghUiInfo->xmlsize);

    return RET_OK;
}
#endif //#ifdef SUPPORT_MPEGH_UI_PARAM

/**
 * callback function to update hdmi pcm format.
 * @see		_AUDIO_RegisterDecoderEvent().
 */
static SINT32 _AUDIO_HdmiPcmFormatCb (void *_param, int _paramLen, void *_cbParam)
{
    struct aud_decoder_info *info = _cbParam;
    HdmiEvtPCMFormatParam *pPcmFormatParam = (HdmiEvtPCMFormatParam *) _param;
    AUD_DEV_INFO_T *alloc_dev;

    alloc_dev = info->alloc_dev;
    if (!alloc_dev)
    {
        error ("no dev\n");
        return RET_ERROR;
    }

    //Set a detail audio codec type.
    if (pPcmFormatParam->format == 0 && info->status == AUD_STATUS_START)       // 0 : PCM
    {
        AUD_KDRV_INFO ("Dev(%x) : codecType(%d), format(%d)\n",
            alloc_dev->dev, info->decParam.codecType, pPcmFormatParam->format);

        info->codecDetailType = LX_AUD_CODEC_DETAIL_PCM;

        if (info->decParam.codecType != LX_AUD_CODEC_PCM)
        {
            info->codecDetailType = LX_AUD_CODEC_DETAIL_PC_VALID_PCM;

            KDRV_AUDIO_StopRenderer (alloc_dev->index, LX_AUD_DEV_OUT_PCM);
            AUDIO_StopDecoder (info);
            KDRV_AUDIO_FlushRenderer (alloc_dev->index, LX_AUD_DEV_OUT_PCM);
            AUDIO_FlushDecoder (info);

            KDRV_AUDIO_StopRenderer (alloc_dev->index, LX_AUD_DEV_OUT_ES);
            KDRV_AUDIO_FlushRenderer (alloc_dev->index, LX_AUD_DEV_OUT_ES);
        }
    }

    AUD_KDRV_IMC_NOTI ("Dev(%x) : codecDetailType(%d)\n", alloc_dev->dev, info->codecDetailType);

    return RET_OK;
}

/**
 * callback function to update hdmi es discontinuity.
 * @see		_AUDIO_RegisterDecoderEvent().
 */
static SINT32 _AUDIO_HdmiEsDiscontinuityCb (void *_param, int _paramLen, void *_cbParam)
{
    struct aud_decoder_info *info = _cbParam;
    HdmiEvtESDiscontinuityParam *pEsDiscontinuityParam = (HdmiEvtESDiscontinuityParam *) _param;
    AUD_DEV_INFO_T *alloc_dev;

    alloc_dev = info->alloc_dev;
    if (!alloc_dev)
    {
        error ("no dev\n");
        return RET_ERROR;
    }

    //Set a detail audio codec type.
    if (pEsDiscontinuityParam->discontinuity == 1)      // 0 : Normal, 1 : Discontinuity
    {
        KDRV_AUDIO_StopRenderer (alloc_dev->index, LX_AUD_DEV_OUT_PCM);
        AUDIO_StopDecoder (info);

        KDRV_AUDIO_FlushRenderer (alloc_dev->index, LX_AUD_DEV_OUT_PCM);
        AUDIO_FlushDecoder (info);

        KDRV_AUDIO_StopRenderer (alloc_dev->index, LX_AUD_DEV_OUT_ES);
        KDRV_AUDIO_FlushRenderer (alloc_dev->index, LX_AUD_DEV_OUT_ES);
        KDRV_AUDIO_StartRenderer (alloc_dev->index, LX_AUD_DEV_OUT_ES);

        AUDIO_InitDecoder (info);
        KDRV_AUDIO_StartRenderer (alloc_dev->index, LX_AUD_DEV_OUT_PCM);
        AUDIO_StartDecoder (info);
    }

    AUD_KDRV_IMC_NOTI ("Dev(%x) : discontinuity(%d)\n", alloc_dev->dev,
        pEsDiscontinuityParam->discontinuity);
    return RET_OK;
}

/**
 * callback function to notificate request data feeding.
 * @see		_AUDIO_RegisterDecoderEvent().
 */
static SINT32 _AUDIO_DecRequestDataCb (void *_param, int _paramLen, void *_cbParam)
{
    struct aud_decoder_info *pDecInfo = _cbParam;

    if (!pDecInfo->alloc_dev)
    {
        error ("no dev\n");
        return RET_ERROR;
    }

    AUDIO_NotifyEvent (pDecInfo->alloc_dev, LX_AUD_EVENT_DEC_REQ_DATA);

    AUD_KDRV_IMC_NOTI ("Dec(%x) Request Data Feeding\n", pDecInfo->alloc_dev->dev);

    return RET_OK;
}

/**
 * callback function to notificate request data feeding.
 * @see     _AUDIO_RegisterDecoderEvent().
 */
static SINT32 _AUDIO_DecFlushDone (void *_param, int _paramLen, void *_cbParam)
{
    struct aud_decoder_info *info = (struct aud_decoder_info *) _cbParam;

    if (!info->alloc_dev)
    {
        error ("no dev\n");
        return RET_ERROR;
    }

    if (info->alloc_dev)
    {
        AUDIO_NotifyEvent (info->alloc_dev, LX_AUD_EVENT_FLUSH_DONE);
    }

    AUD_KDRV_INFO ("Dec(%x) Received Flush Done Event\n", info->alloc_dev->dev);

    return RET_OK;
}

/**
 * Register Event.
 *
 * @param 	allocDev		[in] a allocated decoder device.
 * @return 	void.
 * @see		AUDIO_SetDecoderParam().
 */
void _AUDIO_RegisterDecoderEvent (struct aud_decoder_info *info)
{
    struct aud_dev_info *alloc_dev = info->alloc_dev;
    ADEC_MODULE_ID allocMod_Dec = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_Source = ADEC_MODULE_NOT_DEF;

    // Decoder Modules are needed to initialize
    allocMod_Dec = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_DECODER);
    if (allocMod_Dec != ADEC_MODULE_NOT_DEF)
    {
        if (IS_NEW_MODULE (allocMod_Dec))
        {
            AUDIO_IMC_RegisterNamedEvent (alloc_dev, info,
                _AUDIO_DecodedInfoCb, allocMod_Dec, "dec_info", IMC_ACTION_REPEAT);
            AUDIO_IMC_RegisterNamedEvent (alloc_dev, info, _AUDIO_DecErrorCb, allocMod_Dec,
                "dec_error", IMC_ACTION_REPEAT);
            AUDIO_IMC_RegisterNamedEvent (alloc_dev, info, _AUDIO_DecFlushDone,
                allocMod_Dec, "flush_done", IMC_ACTION_REPEAT);

            if (info->decParam.input == LX_AUD_INPUT_SYSTEM)
            {
                AUDIO_IMC_RegisterNamedEvent (alloc_dev, info,
                    _AUDIO_DecStatusCb, allocMod_Dec, "dec_index", IMC_ACTION_REPEAT);
                AUDIO_IMC_RegisterNamedEvent (alloc_dev, info, _AUDIO_DecodedEndCb, allocMod_Dec,
                    "last", IMC_ACTION_REPEAT);
            }

#ifdef SUPPORT_MPEGH_UI_PARAM
            if (info->decParam.codecType == LX_AUD_CODEC_MPEG_H)
                AUDIO_IMC_RegisterNamedEvent (alloc_dev, info,
                    _AUDIO_MpeghXmlUiInfoCb, allocMod_Dec, "xml_info", IMC_ACTION_REPEAT);
#endif
            AUDIO_IMC_RegisterNamedEvent (alloc_dev, info,
                _AUDIO_DecRequestDataCb, allocMod_Dec, "req_data", IMC_ACTION_REPEAT);
        }
        else
        {
            AUDIO_IMC_RegisterEvent (alloc_dev, info,
                _AUDIO_DecodedInfoCb, allocMod_Dec, DEC_EVT_ES_DEC_INFO, IMC_ACTION_REPEAT, 1);
            AUDIO_IMC_RegisterEvent (alloc_dev, info, _AUDIO_DecErrorCb, allocMod_Dec,
                DEC_EVT_DEC_ERROR, IMC_ACTION_REPEAT, 1);

            if (info->decParam.input == LX_AUD_INPUT_SYSTEM)
            {
                AUDIO_IMC_RegisterEvent (alloc_dev, info,
                    _AUDIO_DecStatusCb, allocMod_Dec, DEC_EVT_DECODED_INDEX, IMC_ACTION_REPEAT,
                    100);
                AUDIO_IMC_RegisterEvent (alloc_dev, info, _AUDIO_DecodedEndCb, allocMod_Dec,
                    DEC_EVT_DECODED_END, IMC_ACTION_REPEAT, 1);
            }

#ifdef SUPPORT_MPEGH_UI_PARAM
            if (info->decParam.codecType == LX_AUD_CODEC_MPEG_H)
                AUDIO_IMC_RegisterEvent (alloc_dev, info,
                    _AUDIO_MpeghXmlUiInfoCb, allocMod_Dec, DEC_EVT_MPEGH_XML_UI_INFO,
                    IMC_ACTION_REPEAT, 1);
#endif
            AUDIO_IMC_RegisterEvent (alloc_dev, info,
                _AUDIO_DecRequestDataCb, allocMod_Dec, DEC_EVT_REQ_DATA, IMC_ACTION_REPEAT, 1);
        }
    }

    allocMod_Source = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_SOURCE);
    if (allocMod_Source != ADEC_MODULE_NOT_DEF)
    {
        if ((info->decParam.input == LX_AUD_INPUT_TP0)
            || (info->decParam.input == LX_AUD_INPUT_TP1))
        {
            AUDIO_IMC_RegisterEvent (alloc_dev, info,
                _AUDIO_TpErrorCb, allocMod_Source, TP_EVT_PDEC_ERROR, IMC_ACTION_REPEAT, 1);
            AUDIO_IMC_RegisterEvent (alloc_dev, info, _AUDIO_TpIsDecodableCb,
                allocMod_Source, TP_EVT_ES_EXIST_INFO, IMC_ACTION_REPEAT, 1);
        }
        else if (info->decParam.input == LX_AUD_INPUT_SIF)
        {
            AUDIO_IMC_RegisterEvent (alloc_dev, info,
                _AUDIO_SifFreqErrorCb, allocMod_Source, SIF_EVT_UNSTABLE_FREQ_IN_SIF,
                IMC_ACTION_REPEAT, 1);
        }
        else if ((info->decParam.input >= LX_AUD_INPUT_HDMI0)
            && (info->decParam.input <= LX_AUD_INPUT_HDMI3))
        {
            AUDIO_IMC_RegisterEvent (alloc_dev, info,
                _AUDIO_HdmiPcmFormatCb, allocMod_Source, HDMI_EVT_PCM_FORMAT, IMC_ACTION_REPEAT, 1);

            AUDIO_IMC_RegisterEvent (alloc_dev, info, _AUDIO_HdmiEsDiscontinuityCb,
                allocMod_Source, HDMI_EVT_ES_DISCONTINUITY, IMC_ACTION_REPEAT, 1);
        }
    }

    return;
}
