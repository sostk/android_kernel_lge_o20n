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



/** @file	audio_kdrv_renderer.c
 *
 *  main driver implementation for  audio render device.
 *  audio render device will teach you how to make device driver with new platform.
 *
 *  author	wonchang.shin (wonchang.shin@lge.com)
 *  version	0.1
 *  date	2012.04.25
 *  note	Additional information.
 *
 *  @addtogroup lg1150_audio
 *  @{
 */

//#include <linux/spinlock.h>
//#include <linux/poll.h>

#include "base_drv.h"
#include "audio_cfg.h"
#include "hal.h"
#include "hal_mixedIP.h"
//#include "audio_drv.h"

//#include "buffer/adec_buf.h"
//#include "buffer/adec_buf_helper.h"

#include "audio_imc_func.h"
//#include "debug.h"
//#include "manager.h"
#include "decoder.h"
#include "renderer.h"
#include "master.h"

#include "log.h"

#define cb_trace(fmt,args...)	logm_trace(aud_render,fmt,##args)
#define cb_debug(fmt,args...)	logm_debug(aud_render,fmt,##args)
#define cb_info(fmt,args...)	logm_info(aud_render,fmt,##args)
#define cb_error(fmt,args...)	logm_error(aud_render,fmt,##args)

extern AUD_MASTER_INFO_T _gMasterInfo;

extern ADEC_LIPSYNC_REG_T *g_pADEC_LipsyncReg;  //ADEC H/W Reg. for Lip Sync Control with VDEC H/W Reg.
extern VDEC_LIPSYNC_REG_T *g_pVDEC_LipsyncReg;  //VDEC H/W Reg. for Lip Sync Control with ADEC H/W Reg.

extern struct mutex _renderer_lock;     // Master semaphore
#define AUD_REN_LOCK()			mutex_lock(&_renderer_lock)
#define AUD_REN_UNLOCK()		mutex_unlock(&_renderer_lock)

#ifndef SUPPORT_DTO_SPEAKER
extern SINT32 _AUDIO_SetCtrlSrc (AUD_RENDER_INFO_T * pRenInfo);
#endif
extern SINT32 _AUDIO_RenGetDecoderIndex (AUD_RENDER_INFO_T * pRenInfo, AUD_DEV_INFO_T * pDevInfo);
extern void _AUDIO_SetSRCFormat (struct aud_renderer_info *pRenInfo, UINT32 allocMod,
    UINT32 sampleFreq, UINT32 numOfChannel, UINT32 bitPerSample, UINT32 endianType,
    UINT32 signedType);
extern void _AUDIO_SetPcmcvtRunningMode (ADEC_MODULE_ID module, UINT32 mode);
extern BOOLEAN _AUDIO_IsMS12Codec (LX_AUD_CODEC_T codecType);
extern BOOLEAN _AUDIO_IsBlueToothOnOff (AUD_RENDER_INFO_T * pRenInfo);
extern BOOLEAN _AUDIO_IsDecDownmixOnOff (AUD_RENDER_INFO_T * pRenInfo);

extern SINT32 _AUDIO_StartRenderer (struct aud_renderer_info *info);
extern SINT32 _AUDIO_StopRenderer (struct aud_renderer_info *info);
extern SINT32 _AUDIO_FlushRenderer (struct aud_renderer_info *info);
extern SINT32 _AUDIO_SetBasetime (struct aud_renderer_info *info,
    LX_AUD_RENDER_PARAM_BASETIME_T * pParamBasetime);
extern void _AUDIO_SetRendererAfterLip (ADEC_MODULE_ID allocMod_INPUTCTRL, UINT32 numOfChannel);

SINT32 AUDIO_RenDecInfoCb_PCM (AUD_RENDER_INFO_T * pRenInfo,
    DecEvtESDecInfoParam * pEsInfoParam, AUD_DEV_INFO_T * alloc_dev)
{
    UINT32 allocMod_SRC = ADEC_MODULE_NOT_DEF;
    LX_AUD_RENDER_PARAM_T *pRenParam;
    LX_AUD_RENDER_RTS_PARAM_T *pRtsParam = NULL;
    LX_AUD_CODEC_T codecType = LX_AUD_CODEC_UNKNOWN;
    UINT32 decInputChannel = 2;
    UINT32 decLfeEnable = FALSE;

    if (alloc_dev == NULL)
    {
        AUD_KDRV_ERROR ("AUDIO_GetDevInfo failed.\n");
        return RET_ERROR;
    }

    /* Sanity Check. */
    if (pRenInfo == NULL)
    {
        AUD_KDRV_ERROR ("pRenInfo is NULL.\n");
        return RET_ERROR;
    }

    pRenParam = &(pRenInfo->renderParam);
    pRtsParam = &(pRenInfo->rtsParam);
    codecType = pRenInfo->decCodecType;

    allocMod_SRC = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_PCMCVT);
    if (allocMod_SRC != ADEC_MODULE_NOT_DEF)
    {
        UINT32 bIsATMOS = FALSE;

        if ((_AUDIO_IsMS12Codec (codecType) == TRUE) && (pRenParam->bSetTrickMode != TRUE)
            && (pRtsParam->bRTSOnOff != TRUE) && (_AUDIO_IsBlueToothOnOff (pRenInfo) != TRUE)
            && (_AUDIO_IsDecDownmixOnOff (pRenInfo) != TRUE))
        {
            if ((pEsInfoParam->media_type == ADEC_MEDIA_MS10_DDC)
                || (pEsInfoParam->media_type == ADEC_MEDIA_AC4)
                || (pEsInfoParam->media_type == ADEC_MEDIA_MAT))
            {
                DecAC3EsInfo *pAc3EsInfo = NULL;

                pAc3EsInfo = (DecAC3EsInfo *) (&(pEsInfoParam->es_info[0]));

                if (pEsInfoParam->media_type == ADEC_MEDIA_MS10_DDC)    //2017.06.27, TVPLAT-3176
                {
                    if ((pAc3EsInfo->ATMOS == TRUE) && (pAc3EsInfo->num_of_channel == 6
                            || pAc3EsInfo->num_of_channel == 8))
                        bIsATMOS = pAc3EsInfo->ATMOS;
                }
                else if (pEsInfoParam->media_type == ADEC_MEDIA_AC4)    //2017.06.27, TVPLAT-3176
                {
                    //2017.07.17, QEVENTSIXT-40683
                    if (pAc3EsInfo->ATMOS == TRUE)
                        bIsATMOS = pAc3EsInfo->ATMOS;
                }
                else if (pEsInfoParam->media_type == ADEC_MEDIA_MAT)    //2017.06.27, TVPLAT-3176
                {
                    if (pAc3EsInfo->ATMOS == TRUE)
                        bIsATMOS = pAc3EsInfo->ATMOS;
                }
                else
                {
                    if ((pAc3EsInfo->ATMOS == TRUE) && (pAc3EsInfo->num_of_channel != 8))
                        bIsATMOS = pAc3EsInfo->ATMOS;
                }

                decInputChannel = pAc3EsInfo->num_of_channel;
            }
            else if (pEsInfoParam->media_type == ADEC_MEDIA_MS10_DDT)
            {
                DecHEAACEsInfo *pHEAACEsInfo = NULL;

                pHEAACEsInfo = (DecHEAACEsInfo *) (&(pEsInfoParam->es_info[0]));
                decInputChannel = pHEAACEsInfo->num_of_channel;
            }
            else if (pEsInfoParam->media_type == ADEC_MEDIA_MPEG_H)
            {
                decInputChannel = pEsInfoParam->num_of_channel;
            }

            if ((pRenParam->samplingFreq != pEsInfoParam->sample_rate) ||
                (pRenParam->ui32NumOfChannel != pEsInfoParam->num_of_channel) ||
                (pRenInfo->decChannelMode != pEsInfoParam->channel_mode)
                || (pRenInfo->decATMOS != bIsATMOS))
            {
                KDRV_AUDIO_UpdatePcmRenderingInfo (alloc_dev->index,
                    pEsInfoParam->sample_rate, decInputChannel,
                    pEsInfoParam->channel_mode, decLfeEnable, bIsATMOS);

                //Update a render information by decoder information.
                pRenInfo->decChannelMode = pEsInfoParam->channel_mode;
                pRenInfo->decLfeEnable = decLfeEnable;
                pRenInfo->decATMOS = bIsATMOS;
            }

            if (pRenParam->ui32NumOfChannel != pEsInfoParam->num_of_channel)
            {
                ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
                LipsyncCmdSetChannel setLipChannel;

                allocMod_INPUTCTRL = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
                if (allocMod_INPUTCTRL != ADEC_MODULE_NOT_DEF)
                {
                    setLipChannel.channels = pEsInfoParam->num_of_channel;
                    AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_CHANNEL,
                        allocMod_INPUTCTRL, sizeof (LipsyncCmdSetChannel), &setLipChannel);

                    _AUDIO_SetRendererAfterLip (allocMod_INPUTCTRL, pEsInfoParam->num_of_channel);
                }
            }

            if (pRenParam->samplingFreq != pEsInfoParam->sample_rate)
            {
                MsSrcCmdSetParam setMsSrcParam;

                if (pEsInfoParam->sample_rate == LX_AUD_SAMPLING_FREQ_NONE)
                    setMsSrcParam.sampling_rate = LX_AUD_SAMPLING_FREQ_48_KHZ;
                else
                    setMsSrcParam.sampling_rate = pEsInfoParam->sample_rate;

                setMsSrcParam.channel = 8;

                AUDIO_IMC_SendCmdParam (MSSRC_CMD_SET_PARAM, allocMod_SRC,
                    sizeof (MsSrcCmdSetParam), &setMsSrcParam);
            }
        }
        else
        {
            //Set a SRC config if any value is changed.
            if ((pRenParam->samplingFreq != pEsInfoParam->sample_rate) ||
                (pRenParam->ui32NumOfChannel != pEsInfoParam->num_of_channel) ||
                (pRenParam->ui32BitPerSample != pEsInfoParam->bit_per_sample) ||
                (pRenParam->endianType != pEsInfoParam->input_endian) ||
                (pRenParam->signedType != pEsInfoParam->input_signed) ||
                (pRenInfo->decChannelMode != pEsInfoParam->channel_mode))
            {
                // if it is not MS12 Codec, set default 2ch, stereo, 48Khz.
                KDRV_AUDIO_UpdatePcmRenderingInfo (alloc_dev->index,
                    pEsInfoParam->sample_rate, 2, 2, FALSE, FALSE);

                pRenInfo->decChannelMode = pEsInfoParam->channel_mode;
                _AUDIO_SetSRCFormat (pRenInfo, allocMod_SRC, pEsInfoParam->sample_rate,
                    pEsInfoParam->num_of_channel, pEsInfoParam->bit_per_sample,
                    pEsInfoParam->input_endian, pEsInfoParam->input_signed);
            }
        }
    }

    /* Set a SPDIF sampling frequency and DSP SPDIF module to set Fs. */
    // Set a clock setting for main decoder number
    if ((pRenParam->samplingFreq != pEsInfoParam->sample_rate)
        && (alloc_dev->index == _gMasterInfo.mainAudioIndex))
    {
        AUD_MASTER_INFO_T *pMasterInfo = KDRV_AUDIO_GetMasterInfo ();
        struct aud_decoder_info *pDecInfo;
        LX_AUD_SAMPLING_FREQ_T inputSamplingFreq = LX_AUD_SAMPLING_FREQ_NONE;

        pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (alloc_dev->index);
        if (pDecInfo == NULL)
        {
            AUD_KDRV_ERROR ("GetDecoderInfo[%d]\n", alloc_dev->index);
            return RET_ERROR;
        }

        if (pDecInfo->decParam.input == LX_AUD_INPUT_SYSTEM)
        {
            if (pDecInfo->decParam.codecType == LX_AUD_CODEC_AC3
                && (pDecInfo->decodedInfo.esInfo.ac3ESInfo.EAC3 == 1
                    || pDecInfo->decodedInfo.esInfo.ac3ESInfo.ATMOS == 1))
                inputSamplingFreq = pDecInfo->decodedInfo.samplingFreq * OVERCLOCK_SUPPORT_DDP;
            else
                inputSamplingFreq = pDecInfo->decodedInfo.samplingFreq;
        }
        else if ((pDecInfo->decParam.input >= LX_AUD_INPUT_HDMI0)
            && (pDecInfo->decParam.input <= LX_AUD_INPUT_HDMI3))
            inputSamplingFreq = pDecInfo->hdmiInputClock;
        else
        {
            if (pDecInfo->decParam.codecType == LX_AUD_CODEC_AC3
                && (pDecInfo->decParamExt.param[1] == LX_AUD_CODEC_DETAIL_EAC3
                    || pDecInfo->decParamExt.param[1] == LX_AUD_CODEC_DETAIL_ATMOS))
            {
                if (pDecInfo->decodedInfo.samplingFreq == 0)
                    inputSamplingFreq = LX_AUD_SAMPLING_FREQ_192_KHZ;
                else
                    inputSamplingFreq = pDecInfo->decodedInfo.samplingFreq * OVERCLOCK_SUPPORT_DDP;
            }
            else
            {
                if (pDecInfo->decodedInfo.samplingFreq == 0)
                    inputSamplingFreq = LX_AUD_SAMPLING_FREQ_48_KHZ;
                else
                    inputSamplingFreq = pDecInfo->decodedInfo.samplingFreq;
            }
        }

        if (pMasterInfo->spdifOutputFormat == LX_AUD_MASTER_IEC_OUT_PCM)
        {
            KDRV_AUDIO_UpdateSpdifSamplingFreq (inputSamplingFreq, pEsInfoParam->sample_rate,
                LX_AUD_MASTER_SPDIF_PCM);
        }

        if (pMasterInfo->arcOutputFormat == LX_AUD_MASTER_IEC_OUT_PCM)
        {
            KDRV_AUDIO_UpdateArcSamplingFreq (inputSamplingFreq, pEsInfoParam->sample_rate,
                LX_AUD_MASTER_SPDIF_PCM);
        }
#ifdef SUPPORT_DTO_SPEAKER
        KDRV_AUDIO_UpdateSpeakerSamplingFreq (inputSamplingFreq, pEsInfoParam->sample_rate,
            LX_AUD_MASTER_SPDIF_PCM);
#endif
    }

    return RET_OK;
}

SINT32 AUDIO_RenDecInfoCb_ES (LX_AUD_RENDER_PARAM_T * pRenParam,
    DecEvtESDecInfoParam * pEsInfoParam, AUD_DEV_INFO_T * alloc_dev)
{
    UINT32 allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
    LipsyncCmdSetFs setEsLipsyncFs;
    DecAC3EsInfo ac3EsInfo = { 0 };
    LX_AUD_SAMPLING_FREQ_T inputSamplingFreq = LX_AUD_SAMPLING_FREQ_NONE;
    LX_AUD_SAMPLING_FREQ_T outputSamplingFreq = LX_AUD_SAMPLING_FREQ_NONE;

    //Set a sampling frequency for SPDIF ES config if any value is changed.
    if (pRenParam->samplingFreq != pEsInfoParam->sample_rate)
    {
        struct aud_decoder_info *pDecInfo;

        if (alloc_dev == NULL)
        {
            AUD_KDRV_ERROR ("AUDIO_GetDevInfo failed.\n");
            return RET_ERROR;
        }

        pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (alloc_dev->index);
        if (pDecInfo == NULL)
        {
            AUD_KDRV_ERROR ("GetDecoderInfo[%d]\n", alloc_dev->index);
            return RET_ERROR;
        }

        if (pDecInfo->decParam.input == LX_AUD_INPUT_SYSTEM)
        {
            if (pDecInfo->decParam.codecType == LX_AUD_CODEC_AC3
                && (pDecInfo->decodedInfo.esInfo.ac3ESInfo.EAC3 == 1
                    || pDecInfo->decodedInfo.esInfo.ac3ESInfo.ATMOS == 1))
                inputSamplingFreq = pDecInfo->decodedInfo.samplingFreq * OVERCLOCK_SUPPORT_DDP;
            else
                inputSamplingFreq = pDecInfo->decodedInfo.samplingFreq;
        }
        else if ((pDecInfo->decParam.input >= LX_AUD_INPUT_HDMI0)
            && (pDecInfo->decParam.input <= LX_AUD_INPUT_HDMI3))
            inputSamplingFreq = pDecInfo->hdmiInputClock;
        else
        {
            if (pDecInfo->decParam.codecType == LX_AUD_CODEC_AC3
                && (pDecInfo->decParamExt.param[1] == LX_AUD_CODEC_DETAIL_EAC3
                    || pDecInfo->decParamExt.param[1] == LX_AUD_CODEC_DETAIL_ATMOS))
            {
                if (pDecInfo->decodedInfo.samplingFreq == 0)
                    inputSamplingFreq = LX_AUD_SAMPLING_FREQ_192_KHZ;
                else
                    inputSamplingFreq = pDecInfo->decodedInfo.samplingFreq * OVERCLOCK_SUPPORT_DDP;
            }
            else
            {
                if (pDecInfo->decodedInfo.samplingFreq == 0)
                    inputSamplingFreq = LX_AUD_SAMPLING_FREQ_48_KHZ;
                else
                    inputSamplingFreq = pDecInfo->decodedInfo.samplingFreq;
            }
        }

        allocMod_INPUTCTRL = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
        if (allocMod_INPUTCTRL == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("ModuleType[%d] is not available.\n", ADEC_MOD_TYPE_INPUTCTRL);
            return RET_ERROR;
        }

        /* Set a current value */
        setEsLipsyncFs.Fs = inputSamplingFreq;

        /* If lipsync type is ES, set a sampling frequency seeting to compute delay */
        AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_FS, allocMod_INPUTCTRL, sizeof (LipsyncCmdSetFs),
            &setEsLipsyncFs);

        if (alloc_dev->index == _gMasterInfo.mainAudioIndex)
        {
            AUD_MASTER_INFO_T *pMasterInfo = KDRV_AUDIO_GetMasterInfo ();

            /* Set a SPDIF sampling frequency and DSP SPDIF module to set Fs. */
            outputSamplingFreq = inputSamplingFreq;

            if ((pMasterInfo->spdifOutputFormat == LX_AUD_MASTER_IEC_OUT_BYPASS) ||
                (pMasterInfo->spdifOutputFormat == LX_AUD_MASTER_IEC_OUT_BYPASS_DDP))
            {
                KDRV_AUDIO_UpdateSpdifSamplingFreq (inputSamplingFreq, outputSamplingFreq,
                    LX_AUD_MASTER_SPDIF_ES);
            }

            if ((pMasterInfo->arcOutputFormat == LX_AUD_MASTER_IEC_OUT_BYPASS) ||
                (pMasterInfo->arcOutputFormat == LX_AUD_MASTER_IEC_OUT_BYPASS_DDP))
            {
#ifdef CHIP_NAME_m19
                if (pMasterInfo->earcOnOff == ON)
                    MIXED_IP_AUDIO_SetArcClockSrc (AUD_ARC_CLOCK_SRC_FRPLL);
                else if (outputSamplingFreq == LX_AUD_SAMPLING_FREQ_192_KHZ)
                    MIXED_IP_AUDIO_SetArcClockSrc (AUD_ARC_CLOCK_SRC_APLL);
                else
                    MIXED_IP_AUDIO_SetArcClockSrc (AUD_ARC_CLOCK_SRC_DTO);
#endif
                if (pMasterInfo->earcOnOff == OFF)
                {
                    MIXED_IP_AUDIO_SetArcFreq (outputSamplingFreq);
                    KDRV_AUDIO_UpdateArcSamplingFreq (inputSamplingFreq, outputSamplingFreq,
                        LX_AUD_MASTER_SPDIF_ES);
                }
            }

            //Check a E-AC3 Audio Format.
            if (pEsInfoParam->media_type == ADEC_MEDIA_AC3)
                memcpy (&ac3EsInfo, pEsInfoParam->es_info, sizeof (DecAC3EsInfo));
        }
    }

    return RET_OK;
}

SINT32 AUDIO_RenDecInfoCb (void *_param, SINT32 _paramLen, void *_cbParam)
{
    DecEvtESDecInfoParam *pEsInfoParam = (DecEvtESDecInfoParam *) _param;

    AUD_RENDER_INFO_T *info = (AUD_RENDER_INFO_T *) _cbParam;
    LX_AUD_RENDER_PARAM_T *pRenParam = &(info->renderParam);
    AUD_STATUS_T prevStatus = AUD_STATUS_NONE;

    AUD_REN_LOCK ();

    if (_paramLen != sizeof (DecEvtESDecInfoParam))
    {
        AUD_REN_UNLOCK ();
        AUD_KDRV_ERROR ("Ren Info(%x) : Param Length Error[Expected:%zd][Input:%d]\n",
            info->alloc_dev->dev, sizeof (DecEvtESDecInfoParam), _paramLen);
        return RET_ERROR;
    }

    if (!info->alloc_dev)
    {
        AUD_REN_UNLOCK ();
        cb_error ("no dev\n");
        return RET_ERROR;
    }

    if (pEsInfoParam->sample_rate == LX_AUD_SAMPLING_FREQ_NONE)
    {
        AUD_REN_UNLOCK ();
        AUD_KDRV_ERROR ("Ren Info(%x) : Sampling Frequency Error[%d]\n", info->alloc_dev->dev,
            pEsInfoParam->sample_rate);
        return RET_ERROR;
    }

    prevStatus = info->status;

    // Restart when sampling frequency changes.
    if ((prevStatus == AUD_STATUS_START) && (pRenParam->samplingFreq != pEsInfoParam->sample_rate))
    {
        if (_gMasterInfo.ms12Certi == FALSE)
            _AUDIO_StopRenderer (info);
    }

    if (pRenParam->lipsyncType == LX_AUD_RENDER_LIPSYNC_PCM)
    {
        if (AUDIO_RenDecInfoCb_PCM (info, pEsInfoParam, info->alloc_dev) != RET_OK)
        {
            AUD_REN_UNLOCK ();
            return RET_ERROR;
        }
    }
    else
    {
        if (AUDIO_RenDecInfoCb_ES (pRenParam, pEsInfoParam, info->alloc_dev) != RET_OK)
        {
            AUD_REN_UNLOCK ();
            return RET_ERROR;
        }
    }

    // Restart when sampling frequency changes.
    if ((prevStatus == AUD_STATUS_START) && (pRenParam->samplingFreq != pEsInfoParam->sample_rate))
    {
        if (_gMasterInfo.ms12Certi == FALSE)
        {
            _AUDIO_FlushRenderer (info);
            _AUDIO_StartRenderer (info);
        }
    }

    if ((pRenParam->samplingFreq == pEsInfoParam->sample_rate) &&
        (pRenParam->ui32BitPerSample == pEsInfoParam->bit_per_sample) &&
        (pRenParam->ui32NumOfChannel == pEsInfoParam->num_of_channel) &&
        (pRenParam->endianType == pEsInfoParam->input_endian)
        && (pRenParam->signedType == pEsInfoParam->input_signed))
    {
        AUD_REN_UNLOCK ();
        AUD_KDRV_IMC_NOTI ("Ren Info(%x) : the same with Param.\n", info->alloc_dev->dev);
        return RET_OK;
    }

    //Update a render information by decoder information.
    pRenParam->ui32NumOfChannel = pEsInfoParam->num_of_channel;
    pRenParam->ui32BitPerSample = pEsInfoParam->bit_per_sample;
    pRenParam->samplingFreq = pEsInfoParam->sample_rate;
    pRenParam->endianType = pEsInfoParam->input_endian;
    pRenParam->signedType = pEsInfoParam->input_signed;

    //Set a CTRLSRC config if any value is changed.
#ifndef SUPPORT_DTO_SPEAKER
    if (pRenParam->lipsyncType == LX_AUD_RENDER_LIPSYNC_PCM)
    {
        if ((pRenParam->input == LX_AUD_INPUT_SIF) ||
            (pRenParam->input >= LX_AUD_INPUT_HDMI0 && pRenParam->input <= LX_AUD_INPUT_HDMI3))
            _AUDIO_SetCtrlSrc (info);
    }
#endif

    //Starts a render by decoder information.
    if ((info->status != AUD_STATUS_START) && (info->bStartCalled == TRUE))
    {
        // flush for no-lipsync inputs.
        if ((pRenParam->input == LX_AUD_INPUT_SIF) ||
            (pRenParam->input == LX_AUD_INPUT_ADC) ||
            (pRenParam->input >= LX_AUD_INPUT_HDMI0 && pRenParam->input <= LX_AUD_INPUT_HDMI3))
            _AUDIO_FlushRenderer (info);

        _AUDIO_StartRenderer (info);
    }

    AUD_KDRV_IMC_NOTI
        ("Ren Info(%x) : Fs(%d), Ch(%d), Bs(%d), En(%d), Si(%d)\n", info->alloc_dev->dev,
        pRenParam->samplingFreq, pRenParam->ui32NumOfChannel,
        pRenParam->ui32BitPerSample, pRenParam->endianType, pRenParam->signedType);

    AUD_REN_UNLOCK ();

    return RET_OK;
}

SINT32 AUDIO_RenBasetimeCb_SetLipsyncRegister (AUD_RENDER_INFO_T *
    pRenInfo, AUD_DEV_INFO_T * pDevInfo, LX_AUD_RENDER_PARAM_BASETIME_T * pParamBasetime)
{
    SINT32 decIndex = 0;
    UINT32 aud_first_basetime_valid;

    decIndex = _AUDIO_RenGetDecoderIndex (pRenInfo, pDevInfo);
    if (decIndex == DEFAULT_DEV_INDEX)
    {
        AUD_KDRV_ERROR ("_AUDIO_RenGetDecoderIndex failed.\n");
        return RET_ERROR;
    }

    BASE_AVLIPSYNC_LOCK ();

    if (pRenInfo->renderClockType == LX_AUD_RENDER_CLK_TYPE_NO_PCR)
    {
        if (decIndex == 0)
        {
            if (g_pVDEC_LipsyncReg->first_basetime_valid & 0x00000001)
            {
                pParamBasetime->ui64ClockBaseTime = (UINT64) (g_pVDEC_LipsyncReg->vdec_dec0_cbt);
                pParamBasetime->ui64StreamBaseTime = (UINT64) (g_pVDEC_LipsyncReg->vdec_dec0_sbt);
            }
        }
        else if (decIndex == 1)
        {
            if (g_pVDEC_LipsyncReg->first_basetime_valid & 0x00000002)
            {
                pParamBasetime->ui64ClockBaseTime = (UINT64) (g_pVDEC_LipsyncReg->vdec_dec1_cbt);
                pParamBasetime->ui64StreamBaseTime = (UINT64) (g_pVDEC_LipsyncReg->vdec_dec1_sbt);
            }
        }
        else if (decIndex == 2)
        {
            if (g_pVDEC_LipsyncReg->first_basetime_valid & 0x00000004)
            {
                pParamBasetime->ui64ClockBaseTime = (UINT64) (g_pVDEC_LipsyncReg->vdec_dec2_cbt);
                pParamBasetime->ui64StreamBaseTime = (UINT64) (g_pVDEC_LipsyncReg->vdec_dec2_sbt);
            }
        }
        else
        {
            if (g_pVDEC_LipsyncReg->first_basetime_valid & 0x00000008)
            {
                pParamBasetime->ui64ClockBaseTime = (UINT64) (g_pVDEC_LipsyncReg->vdec_dec3_cbt);
                pParamBasetime->ui64StreamBaseTime = (UINT64) (g_pVDEC_LipsyncReg->vdec_dec3_sbt);
            }
        }
    }

    //Write ADEC CBT and SBT Reg.
    if (decIndex == 0)
    {
        aud_first_basetime_valid = g_pADEC_LipsyncReg->aud_first_basetime_valid;
        g_pADEC_LipsyncReg->aud_first_basetime_valid = aud_first_basetime_valid | 0x00000001;

        g_pADEC_LipsyncReg->aud_dec00_cbt = (UINT32) (pParamBasetime->ui64ClockBaseTime);
        g_pADEC_LipsyncReg->aud_dec00_sbt = (UINT32) (pParamBasetime->ui64StreamBaseTime);
    }
    else if (decIndex == 1)
    {
        aud_first_basetime_valid = g_pADEC_LipsyncReg->aud_first_basetime_valid;
        g_pADEC_LipsyncReg->aud_first_basetime_valid = aud_first_basetime_valid | 0x00000002;

        g_pADEC_LipsyncReg->aud_dec01_cbt = (UINT32) (pParamBasetime->ui64ClockBaseTime);
        g_pADEC_LipsyncReg->aud_dec01_sbt = (UINT32) (pParamBasetime->ui64StreamBaseTime);
    }
    else if (decIndex == 2)
    {
        aud_first_basetime_valid = g_pADEC_LipsyncReg->aud_first_basetime_valid;
        g_pADEC_LipsyncReg->aud_first_basetime_valid = aud_first_basetime_valid | 0x00000004;

        g_pADEC_LipsyncReg->aud_dec02_cbt = (UINT32) (pParamBasetime->ui64ClockBaseTime);
        g_pADEC_LipsyncReg->aud_dec02_sbt = (UINT32) (pParamBasetime->ui64StreamBaseTime);
    }
    else
    {
        aud_first_basetime_valid = g_pADEC_LipsyncReg->aud_first_basetime_valid;
        g_pADEC_LipsyncReg->aud_first_basetime_valid = aud_first_basetime_valid | 0x00000008;

        g_pADEC_LipsyncReg->aud_dec03_cbt = (UINT32) (pParamBasetime->ui64ClockBaseTime);
        g_pADEC_LipsyncReg->aud_dec03_sbt = (UINT32) (pParamBasetime->ui64StreamBaseTime);
    }

    BASE_AVLIPSYNC_UNLOCK ();

    return RET_OK;
}

SINT32 AUDIO_RenBasetimeCb (void *_param, SINT32 _paramLen, void *_cbParam)
{
    SINT32 retVal = RET_OK;

    LipsyncEvtNopcrBaseline *pBasetime = (LipsyncEvtNopcrBaseline *) _param;
    struct aud_renderer_info *info = (AUD_RENDER_INFO_T *) _cbParam;
    AUD_DEV_INFO_T *alloc_dev;

    LX_AUD_RENDER_PARAM_BASETIME_T basetimeParam;

    AUD_REN_LOCK ();

    if (_paramLen != sizeof (LipsyncEvtNopcrBaseline))
    {
        AUD_REN_UNLOCK ();
        AUD_KDRV_ERROR
            ("Ren Basetime : Param Length Error : [Expected:%zd][Input:%d]\n",
            sizeof (LipsyncEvtNopcrBaseline), _paramLen);
        return RET_ERROR;
    }

    alloc_dev = info->alloc_dev;
    if (alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        AUD_KDRV_DEBUG ("pDevInfo is NULL.\n");
        return DEFAULT_DEV_INDEX;
    }

    basetimeParam.ui64ClockBaseTime = (UINT64) (pBasetime->baseCT);
    basetimeParam.ui64StreamBaseTime = (UINT64) (pBasetime->baseST);

    retVal = AUDIO_RenBasetimeCb_SetLipsyncRegister (info, alloc_dev, &basetimeParam);
    if (retVal != RET_OK)
    {
        AUD_REN_UNLOCK ();
        AUD_KDRV_ERROR ("AUDIO_RenBasetimeCb_SetLipsyncRegister failed.\n");
        return RET_ERROR;
    }

    _AUDIO_SetBasetime (info, &basetimeParam);

#if 0
    /* FIXME
     * ES renderer 에 대해 basetime 설정하는 방법 구현 필요
     * */
    if (info->renderClockType == LX_AUD_RENDER_CLK_TYPE_MASTER)
    {
        AUD_DEV_INFO_T *devRenEs;

        // set basetime for es.
        devRenEs =
            AUDIO_GetDeviceIndex (alloc_dev->index, LX_AUD_DEV_TYPE_ESREN, LX_AUD_DEV_OUT_ES);
        if (devRenEs)
            AUDIO_SetBasetime (devRenEs, &basetimeParam);
    }
#endif
    AUD_KDRV_IMC_NOTI ("Ren Basetime(%d) : Bst(0x%08X), Bct(0x%08X)\n", alloc_dev->dev,
        pBasetime->baseST, pBasetime->baseCT);

    AUD_REN_UNLOCK ();

    return retVal;
}

/**
 * callback function to update delay.
 * @see		AUDIO_RegisterRenderEvent().
 */
SINT32 AUDIO_RenDelayCb (void *_param, int _paramLen, void *_cbParam)
{
    InputctrlEvtSystemDelay *pSystemDelay;
    AUD_RENDER_INFO_T *pRenInfo = NULL;

    AUD_REN_LOCK ();

    pSystemDelay = (InputctrlEvtSystemDelay *) _param;
    pRenInfo = (AUD_RENDER_INFO_T *) _cbParam;

    if (_paramLen != sizeof (InputctrlEvtSystemDelay))
    {
        AUD_REN_UNLOCK ();
        AUD_KDRV_ERROR ("REN Error : Param Length Error[Expected:%zd][Input:%d]\n",
            sizeof (InputctrlEvtSystemDelay), _paramLen);
        return RET_ERROR;
    }

    if (pRenInfo != NULL)
    {
        AUD_KDRV_IMC_NOTI ("totalDelay(%d), inputCtrlDelay(%d) \n ",
            pSystemDelay->total_system_delay, pSystemDelay->inputctrl_delay);

        pRenInfo->ui32Delay = pSystemDelay->total_system_delay;
    }

    AUD_REN_UNLOCK ();

    return RET_OK;
}

/**
 * Tone Detect Callback function.
 * @param 	_param			[out] parameters.
 * @param 	_paramLen		[out] length of parameters.
 * @param 	_cbParam		[in] callback parameters.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		AUDIO_SetRendererParam
 */
SINT32 AUDIO_RenToneDetectCb (void *_param, SINT32 _paramLen, void *_cbParam)
{
    SrcEvtDetectTone *pToneDetect = (SrcEvtDetectTone *) _param;
    struct aud_renderer_info *pRenInfo = _cbParam;
    struct aud_dev_info *dev;

    dev = pRenInfo->alloc_dev;

    if (!dev)
    {
        AUD_KDRV_ERROR ("no dev\n");
        return RET_ERROR;
    }

    if (pToneDetect->istone == 1)
        AUDIO_NotifyEvent (dev, LX_AUD_EVENT_1KHZ_TONE_ON);
    else
        AUDIO_NotifyEvent (dev, LX_AUD_EVENT_1KHZ_TONE_OFF);

    AUD_KDRV_IMC_NOTI ("Ren(%d) isTone : %x.\n", dev->dev, pToneDetect->istone);
    return RET_OK;
}

/**
 * callback function to update rendered status.
 * @see		_AUDIO_RegisterRenderEvent().
 */
SINT32 AUDIO_RenStatusCb (void *_param, int _paramLen, void *_cbParam)
{
    LipsyncEvtPresentIndex *pRenIndexParam;
    struct aud_renderer_info *pRenInfo = NULL;

    pRenIndexParam = (LipsyncEvtPresentIndex *) _param;
    pRenInfo = _cbParam;

    if (_paramLen != sizeof (DecEvtDecIndexParam))
    {
        AUD_KDRV_ERROR ("Dec Index Param : Param Length Error[Expected:%zd][Input:%d]\n",
            sizeof (DecEvtDecIndexParam), _paramLen);
        return RET_ERROR;
    }

    //Copy a additional decoded info.
    pRenInfo->renderStatus.ui32RenderedIndex = pRenIndexParam->index;

#ifdef AUD_RENDER_TIME_STAMP
    pRenInfo->renderStatus.ui64Timestamp =
        pRenInfo->ui64Timestamp[pRenIndexParam->index % MPB_AUI_INDEX_COUNT];
#endif

    AUD_KDRV_IMC_NOTI ("Ren(%d) : Idx(%5d), Ts(%10d)\n", pRenInfo->ui32AllocDev,
        pRenIndexParam->index, pRenIndexParam->timestamp);
    return RET_OK;
}

/**
 * Present Start Callback function.
 * @param 	_param			[out] parameters.
 * @param 	_paramLen		[out] length of parameters.
 * @param 	_cbParam		[in] callback parameters.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		AUDIO_SetRendererParam
 */
SINT32 AUDIO_RenPresentStartCb (void *_param, SINT32 _paramLen, void *_cbParam)
{
    LipsyncEvtFirstOutput *pPresentStart = (LipsyncEvtFirstOutput *) _param;
    struct aud_renderer_info *pRenInfo = _cbParam;
    struct aud_dev_info *dev = pRenInfo->alloc_dev;

    if (!dev)
    {
        AUD_KDRV_ERROR ("no dev\n");
        return RET_ERROR;
    }

    AUDIO_NotifyEvent (dev, LX_AUD_EVENT_PRESENT_START);
    if (pRenInfo->bPresentStart == FALSE)
    {
        AUD_KDRV_INFO ("Ren Info(%x) : pts(%d ms)\n", dev->dev, pPresentStart->pts / 90);

        pRenInfo->bPresentStart = TRUE;
    }

    return RET_OK;
}

/**
 * Present End Callback function.
 * @param 	_param			[out] parameters.
 * @param 	_paramLen		[out] length of parameters.
 * @param 	_cbParam		[in] callback parameters.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		AUDIO_SetRendererParam
 */
SINT32 AUDIO_RenPresentEndCb (void *_param, SINT32 _paramLen, void *_cbParam)
{
    LipsyncEvtPresentEnd *pPresentEnd = (LipsyncEvtPresentEnd *) _param;
    struct aud_renderer_info *pRenInfo = _cbParam;
    struct aud_dev_info *dev = pRenInfo->alloc_dev;

    if (!dev)
    {
        AUD_KDRV_ERROR ("no dev\n");
        return RET_ERROR;
    }

    if (_gMasterInfo.ms12Certi == TRUE)
    {
        MSMixCmdSetEnable setMSMixEnable;
        UINT32 index = dev->index;

        if (index == UI_SOUND_INDEX || index == SYSTEM_SOUND_INDEX)
            setMSMixEnable.port = MOD_IN_PORT (2);
        else
            setMSMixEnable.port = MOD_IN_PORT (1);

        setMSMixEnable.enable = FALSE;

        if (index == UI_SOUND_INDEX)
            AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_ENABLE, ADEC_MODULE_MIX_D0,
                sizeof (MSMixCmdSetEnable), &setMSMixEnable);
        else
            AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_ENABLE, ADEC_MODULE_MIX_D1,
                sizeof (MSMixCmdSetEnable), &setMSMixEnable);
    }

    //Set a Present End Flag.
    pRenInfo->renderStatus.bPresentEnd = TRUE;

    AUDIO_NotifyEvent (dev, LX_AUD_EVENT_PRESENT_END);

    AUD_KDRV_IMC_NOTI ("Ren(%d) PresentEnd : remain %d ms\n", dev->dev, pPresentEnd->remain_ms);
    return RET_OK;
}

/**
 * Flush Done Callback function.
 * @param   _param          [out] parameters.
 * @param   _paramLen       [out] length of parameters.
 * @param   _cbParam        [in] callback parameters.
 * @return  if succeeded - RET_OK, else - RET_ERROR.
 * @see     AUDIO_SetRendererParam
 */
SINT32 AUDIO_RenFlushDoneCb (void *_param, SINT32 _paramLen, void *_cbParam)
{
    struct aud_renderer_info *info = (struct aud_renderer_info *) _cbParam;

    if (!info->alloc_dev)
    {
        AUD_KDRV_ERROR ("no dev\n");
        return RET_ERROR;
    }

    AUDIO_NotifyEvent (info->alloc_dev, LX_AUD_EVENT_FLUSH_DONE);
    AUD_KDRV_IMC_NOTI ("Ren(%d) FlushDone\n", info->alloc_dev->dev);

    return RET_OK;
}

void AUDIO_RegisterRenderEvent (struct aud_renderer_info *info)
{
    LX_AUD_RENDER_PARAM_T *pRenParam = &(info->renderParam);
    ADEC_MODULE_ID allocMod_SRC = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
    struct aud_dev_info *alloc_dev = info->alloc_dev;

    // Register Tone Detect
    if ((pRenParam->bSetMainRen == TRUE) &&
        ((pRenParam->input == LX_AUD_INPUT_ADC) ||
            (pRenParam->input >= LX_AUD_INPUT_HDMI0 && pRenParam->input <= LX_AUD_INPUT_HDMI3)))
    {
        allocMod_SRC = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_PCMCVT);
        if (allocMod_SRC != ADEC_MODULE_NOT_DEF)
            AUDIO_IMC_RegisterEvent (info->alloc_dev, info,
                AUDIO_RenToneDetectCb, allocMod_SRC, SRC_EVT_DETECT_TONE, IMC_ACTION_REPEAT, 1);
    }

    allocMod_INPUTCTRL = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
    if (allocMod_INPUTCTRL != ADEC_MODULE_NOT_DEF)
    {
        // Register Present End
        AUDIO_IMC_RegisterEvent (info->alloc_dev, info,
            AUDIO_RenPresentEndCb, allocMod_INPUTCTRL, LIPSYNC_EVT_PRESENT_END,
            IMC_ACTION_REPEAT, 1);

        if (IS_NEW_MODULE (allocMod_INPUTCTRL))
        {
            AUDIO_IMC_RegisterNamedEvent (alloc_dev, info, AUDIO_RenPresentEndCb,
                allocMod_INPUTCTRL, "last", IMC_ACTION_REPEAT);

            AUDIO_IMC_RegisterNamedEvent (alloc_dev, info, AUDIO_RenFlushDoneCb,
                allocMod_INPUTCTRL, "flush_done", IMC_ACTION_REPEAT);
        }

        // Register Decoding Index
        if ((pRenParam->input == LX_AUD_INPUT_SYSTEM)
            || (pRenParam->input == LX_AUD_INPUT_SYSTEM_CLIP))
        {
            AUDIO_IMC_RegisterEvent (info->alloc_dev, info,
                AUDIO_RenStatusCb, allocMod_INPUTCTRL, LIPSYNC_EVT_PRESENTINDEX,
                IMC_ACTION_REPEAT, 100);
            AUDIO_IMC_RegisterEvent (info->alloc_dev, info, AUDIO_RenPresentStartCb,
                allocMod_INPUTCTRL, LIPSYNC_EVT_FIRST_OUTPUT, IMC_ACTION_REPEAT, 1);
        }
    }

    return;
}
