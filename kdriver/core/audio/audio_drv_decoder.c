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



/** @file	audio_drv_decoder.c
 *
 *  main driver implementation for  audio decoder device.
 *  audio decoder device will teach you how to make device driver with new platform.
 *
 *  author	wonchang.shin (wonchang.shin@lge.com)
 *  version	0.1
 *  date	2012.04.25
 *  note	Additional information.
 *
 *  @addtogroup lg1150_audio
 *  @{
 */


#include <linux/mutex.h>
#include <linux/module.h>
#include <linux/poll.h>

#include "audio_cfg.h"
#include "audio_drv.h"

#include "audio_imc_func.h"
#include "hma_alloc.h"
#include "audio_buffer.h"
#include "common/adec_media_type.h"
#include "buffer/adec_buf_helper.h"

#include "audio_drv_hal.h"
#include "audio_drv_decoder.h"
#include "audio_drv_master.h"
#include "audio_drv_manager.h"
#include "audio_drv_renderer.h"
#include "aad/audio_aad_coredrv.h"

#include "log.h"

logm_define (aud_decoder, log_level_noti);
#define trace(fmt,args...)	logm_trace(aud_decoder,fmt,##args)
#define debug(fmt,args...)	logm_debug(aud_decoder,fmt,##args)
#define info(fmt,args...)	logm_info(aud_decoder,fmt,##args)
#define noti(fmt,args...)	logm_noti(aud_decoder,fmt,##args)
#define error(fmt,args...)	logm_error(aud_decoder,fmt,##args)

static DEFINE_MUTEX (_dec_lock);

#define AUD_DEC_LOCK()		mutex_lock(&_dec_lock)
#define AUD_DEC_UNLOCK()	mutex_unlock(&_dec_lock)

#ifdef USE_BUF_LOCK
#define AUD_DEC_BUF_LOCK()	mutex_lock(&_dec_lock)
#define AUD_DEC_BUF_UNLOCK()	mutex_unlock(&_dec_lock)
#else
#define AUD_DEC_BUF_LOCK()
#define AUD_DEC_BUF_UNLOCK()
#endif

// Feed dump
extern struct mutex _gFeedDumpSema;
extern LX_AUD_FEED_DUMP_PARAMS_T gFeedDumpParams;

static bool aud_use_reformatter = TRUE;
static bool gbUseSineGenModule = FALSE; // to insert sine gen module after decoder for audio test
module_param (aud_use_reformatter, bool, 0644);
module_param (gbUseSineGenModule, bool, 0644);
extern bool gbUseNewModule;
extern bool gbUseDsp0NewModule;

static LIST_HEAD (info_list);

extern SINT32 _AUDIO_SetDecoderParam_Decoder (struct aud_decoder_info *info);
extern SINT32 _AUDIO_SetDecoderParam_InsertDecoder (struct aud_decoder_info *info,
    LX_AUD_DECODER_PARAM_T * pDecParam);
extern ADEC_MODULE_ID _AUDIO_SetDecoderParam_Input (struct aud_decoder_info *info);
extern SINT32 _AUDIO_SetDecoderParam_InsertReform (struct aud_decoder_info *pDecInfo,
    LX_AUD_DECODER_PARAM_T * pDecParam);
extern SINT32 _AUDIO_SetDecoderParam_InsertSineGen (struct aud_decoder_info *info,
    LX_AUD_DECODER_PARAM_T * pDecParam);
extern SINT32 _AUDIO_SetDecoderParam_InsertInput (AUD_DEV_INFO_T * alloc_dev,
    LX_AUD_DECODER_PARAM_T * pDecParam, ADEC_MODULE_ID inputModule);
extern void _AUDIO_SetClockSource (struct aud_decoder_info *info,
    LX_AUD_DECODER_PARAM_T * pDecParam, ADEC_MODULE_ID inputModule);
extern void _AUDIO_RegisterDecoderEvent (struct aud_decoder_info *pDecInfo);
extern SINT32 _AUDIO_SetDecoderParamExt_Codec (struct aud_decoder_info *pDecInfo,
    LX_AUD_DECODER_PARAM_EXT_T * pDecParamExt);
extern LX_AUD_CODEC_T _AUDIO_ConvertCodecType (ADEC_MEDIA_TYPE mediaType);
extern ADEC_MEDIA_TYPE _AUDIO_ConvertMediaType (LX_AUD_CODEC_T codecType);


extern UINT32 g_DuringReset;

// For Main Decoder Index for Clock Setting and SPDIF ES Output
extern AUD_DECODER_ID_T _gMainAudioIndex;
extern LX_AUD_KDRV_T g_AudKdrv;

extern LX_AUD_MS12_VERSION_T gKdrvAudMS12Ver;
extern ADEC_MODULE_ID gModPcmRen;

// For force disable ATMOS Decoding Notification for Non-ATMOS Model.
extern BOOLEAN gbDisabledATMOSNoti;

// To support mpeg-h in only KOREA.
extern LX_AAD_INIT_TYPE_T g_eAudAadInitType;

#ifdef SUPPORT_MPEGH_UI_PARAM
/**
 * Set MPEGH UI Param.
 *
 * @param 	allocDev		[in] a allocated decoder device.
 * @param 	pUIParam		[in] MPEG-H 3D Audio UI Parameters.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlDecoder().
 */
SINT32 AUDIO_SetUIParam_MPEGH (struct aud_decoder_info *info, LX_AUD_DECODER_UI_PARAM_T * pUIParam)
{
    ADEC_MODULE_ID decModule;
    UINT8 *pSetUIParam = NULL;

    MpeghCmdSetUIParam setMpeghUIParam;

    if (pUIParam->pParam == NULL)
    {
        AUD_KDRV_ERROR ("pParams = %p, size = %d\n", pUIParam->pParam, pUIParam->ui32SizeOfParam);
        return RET_ERROR;
    }

    if (info->virtAddrMpeghUI == NULL)
    {
        AUD_KDRV_ERROR ("g_pui32MPEGHUIParamVirAddr = %p\n", info->virtAddrMpeghUI);
        return RET_ERROR;
    }

    if (pUIParam->ui32SizeOfParam > MPEGH_SIZE_OF_SET_UI)
    {
        AUD_KDRV_ERROR
            ("ui32SizeOfParam Err(ui32SizeOfParam = %d, sizeOfSetUI = %d)\n",
            pUIParam->ui32SizeOfParam, MPEGH_SIZE_OF_SET_UI);
        return RET_ERROR;
    }

    if (pUIParam->ui32SizeOfParam + info->offsetOfSetMpeghUI >= MPEGH_SIZE_OF_SET_UI)
        info->offsetOfSetMpeghUI = 0;

    pSetUIParam = ((UINT8 *) info->virtAddrMpeghUI + info->offsetOfSetMpeghUI);

    if (g_DuringReset != TRUE && g_AudKdrv.bSuspended != TRUE)
    {
        if (copy_from_user (pSetUIParam, pUIParam->pParam, pUIParam->ui32SizeOfParam))
        {
            AUD_KDRV_ERROR ("copy_from_user error!!!target(%p)source(%p)size(%d)\n", pSetUIParam,
                pUIParam->pParam, pUIParam->ui32SizeOfParam);
            return RET_ERROR;
        }
    }

    decModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_DECODER);
    if (decModule != ADEC_MODULE_NOT_DEF)
    {
        setMpeghUIParam.xmlsize = pUIParam->ui32SizeOfParam;
        setMpeghUIParam.pxml = ((UINT32) (info->physAddrMpeghUI) + info->offsetOfSetMpeghUI);
        AUDIO_IMC_SendCmdParam (MPEGH_CMD_SET_UI, decModule, sizeof (MpeghCmdSetUIParam),
            &setMpeghUIParam);
    }


    info->offsetOfSetMpeghUI += pUIParam->ui32SizeOfParam;

    AUD_KDRV_INFO ("SetUIParam(physAddr = %pap, paramSize = %d, offset = %d)\n",
        &info->physAddrMpeghUI, pUIParam->ui32SizeOfParam, info->offsetOfSetMpeghUI);

    return RET_OK;
}

/**
 * Get MPEGH UI Param.
 *
 * @param   allocDev        [in] a allocated decoder device.
 * @param   pUIParam        [in] MPEG-H 3D Audio UI Parameters.
 * @return  if succeeded - RET_OK, else - RET_ERROR.
 * @see     KDRV_AUDIO_IoctlDecoder().
 */
SINT32 AUDIO_GetUIParam_MPEGH (struct aud_decoder_info * info, LX_AUD_DECODER_UI_PARAM_T * pUIParam)
{
    UINT8 *pGetUIParam = NULL;

    if (pUIParam->pParam == NULL)
    {
        AUD_KDRV_ERROR ("pParams = %p, size = %d\n", pUIParam->pParam, pUIParam->ui32SizeOfParam);
        return RET_ERROR;
    }

    if (info->virtAddrMpeghUI == NULL)
    {
        AUD_KDRV_ERROR ("g_pui32MPEGHUIParamVirAddr = %p\n", info->virtAddrMpeghUI);
        return RET_ERROR;
    }

    if (pUIParam->ui32SizeOfParam > MPEGH_SIZE_OF_GET_UI)
    {
        AUD_KDRV_ERROR
            ("ui32SizeOfParam Err(ui32SizeOfParam = %d, sizeOfGetUI = %d)\n",
            pUIParam->ui32SizeOfParam, MPEGH_SIZE_OF_GET_UI);
        return RET_ERROR;
    }

    pGetUIParam = ((UINT8 *) info->virtAddrMpeghUI + MPEGH_SIZE_OF_SET_UI);
    pUIParam->ui32SizeOfParam = info->sizeOfGetMpeghUI;

    if (g_DuringReset != TRUE && g_AudKdrv.bSuspended != TRUE)
    {
        if (copy_to_user (pUIParam->pParam, pGetUIParam, info->sizeOfGetMpeghUI))
        {
            AUD_KDRV_ERROR ("copy_to_user error!!!target(%p)source(%p)size(%d)\n", pUIParam->pParam,
                pGetUIParam, info->sizeOfGetMpeghUI);
            return RET_ERROR;
        }
    }

    AUD_KDRV_INFO ("GetUIParam(paramSize = %d)\n", pUIParam->ui32SizeOfParam);

    return RET_OK;
}
#endif

/**
 * Init Decoder.
 *
 * @param 	allocDev		[in] a allocated decoder device.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		_AUDIO_DecErrorCb().
 */
SINT32 AUDIO_InitDecoder (struct aud_decoder_info * info)
{
    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    AUDIO_IMC_Command (info->alloc_dev, ADEC_CMD_INIT, ADEC_MOD_TYPE_DECODER);

    info->status = AUD_STATUS_INIT;
    AUD_DEC_UNLOCK ();

    return RET_OK;
}

/**
 * Start Decoder.
 *
 * @param 	allocDev		[in] a allocated decoder device.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlDecoder(), KDRV_AUDIO_RestartDecoder().
 */
static SINT32 _AUDIO_StartDecoder (struct aud_decoder_info *info)
{
    LX_AUD_DECODER_PARAM_T *pDecParam = NULL;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    pDecParam = &(info->decParam);

    if (pDecParam->input == LX_AUD_INPUT_SIF)
    {
        ADEC_MODULE_ID moduleId = ADEC_MODULE_NOT_DEF;

        moduleId = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_SOURCE);
        if (moduleId != ADEC_MODULE_NOT_DEF)
        {
            if (AUDIO_RM_GetCountCreation (moduleId) <= 2)
                AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, moduleId);
        }
        AUDIO_IMC_Command (alloc_dev, ADEC_CMD_FLUSH, ADEC_MOD_TYPE_DECODER);
    }

    // Start bypass
    AUDIO_IMC_Command (alloc_dev, ADEC_CMD_START, ADEC_MOD_TYPE_BYPASS);

    // Start decoder
    AUDIO_IMC_Command (alloc_dev, ADEC_CMD_START, ADEC_MOD_TYPE_DECODER);
    AUDIO_IMC_Command (alloc_dev, ADEC_CMD_CONNECT_METADATA, ADEC_MOD_TYPE_DECODER);

    // Start reformatter
    AUDIO_IMC_Command (alloc_dev, ADEC_CMD_START, ADEC_MOD_TYPE_REFOMATTER);

    // Start input
    AUDIO_IMC_Command (alloc_dev, ADEC_CMD_START, ADEC_MOD_TYPE_SOURCE);

    //update driver status.
    info->status = AUD_STATUS_START;
    info->bFlushing = FALSE;

    return RET_OK;
}

SINT32 AUDIO_StartDecoder (struct aud_decoder_info * info)
{
    SINT32 retVal;

    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    retVal = _AUDIO_StartDecoder (info);
    AUD_DEC_UNLOCK ();

    return RET_OK;
}

/**
 * Stop Decoder.
 *
 * @param 	allocDev		[in] a allocated decoder device.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlDecoder(), KDRV_AUDIO_ResetDecoder().
 */
static SINT32 _AUDIO_StopDecoder (struct aud_decoder_info *info)
{
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    if ((info->decParam.input != LX_AUD_INPUT_TP0) && (info->decParam.input != LX_AUD_INPUT_TP1))
    {
        ADEC_MODULE_ID moduleId = ADEC_MODULE_NOT_DEF;

        // Stop input
        moduleId = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_SOURCE);
        if (moduleId != ADEC_MODULE_NOT_DEF)
        {
            if (AUDIO_RM_GetCountCreation (moduleId) <= 1)
                AUDIO_IMC_SendCmd (ADEC_CMD_STOP, moduleId);
        }

        // Stop reformatter
        AUDIO_IMC_Command (alloc_dev, ADEC_CMD_STOP, ADEC_MOD_TYPE_REFOMATTER);
    }

    // Stop decoder
    AUDIO_IMC_Command (alloc_dev, ADEC_CMD_STOP, ADEC_MOD_TYPE_DECODER);

    // Stop bypass
    AUDIO_IMC_Command (alloc_dev, ADEC_CMD_STOP, ADEC_MOD_TYPE_BYPASS);

    info->status = AUD_STATUS_STOP;

    return RET_OK;
}

SINT32 AUDIO_StopDecoder (struct aud_decoder_info * info)
{
    SINT32 retVal;

    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    retVal = _AUDIO_StopDecoder (info);
    AUD_DEC_UNLOCK ();

    return retVal;
}

/**
 * Flush Decoder.
 *
 * @param 	allocDev		[in] a allocated decoder device.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlDecoder(), KDRV_AUDIO_ResetDecoder().
 */
static SINT32 _AUDIO_FlushDecoder (struct aud_decoder_info *info)
{
    ADEC_MODULE_ID moduleId = ADEC_MODULE_NOT_DEF;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    ADEC_MODULE_ID allocMod_REFORM = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_DEC = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_BYPASS = ADEC_MODULE_NOT_DEF;

    if ((info->decParam.input == LX_AUD_INPUT_TP0) || (info->decParam.input == LX_AUD_INPUT_TP1))
    {
        // Stop input
        moduleId = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_SOURCE);
        if (moduleId != ADEC_MODULE_NOT_DEF)
        {
            if (AUDIO_RM_GetCountCreation (moduleId) <= 1)
                AUDIO_IMC_SendCmd (ADEC_CMD_STOP, moduleId);
        }

        // Stop reformatter
        AUDIO_IMC_Command (alloc_dev, ADEC_CMD_STOP, ADEC_MOD_TYPE_REFOMATTER);
    }

    // Flush input
    moduleId = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_SOURCE);
    if (moduleId != ADEC_MODULE_NOT_DEF)
    {
        if (((info->decParam.input == LX_AUD_INPUT_SIF)
                && (AUDIO_RM_GetCountCreation (moduleId) <= 2))
            || (AUDIO_RM_GetCountCreation (moduleId) <= 1))
            AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, moduleId);
    }

    // Flush reformatter
    allocMod_REFORM = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_REFOMATTER);
    if (allocMod_REFORM != ADEC_MODULE_NOT_DEF)
    {
        AUD_MOD_INFO_T *mod_info = AUDIO_RM_GetModuleInfo (allocMod_REFORM);
        AUD_STATUS_T prev_status = AUD_STATUS_NONE;

        if (mod_info != NULL)
            prev_status = mod_info->status;

        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, allocMod_REFORM);
        AUDIO_IMC_Command (alloc_dev, ADEC_CMD_FLUSH, ADEC_MOD_TYPE_REFOMATTER);
        if (prev_status == AUD_STATUS_START)
            AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_REFORM);
    }

    // Flush decoder
    allocMod_DEC = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_DECODER);
    if (allocMod_DEC != ADEC_MODULE_NOT_DEF)
    {
        AUD_MOD_INFO_T *mod_info = AUDIO_RM_GetModuleInfo (allocMod_DEC);
        AUD_STATUS_T prev_status = AUD_STATUS_NONE;

        if (mod_info != NULL)
            prev_status = mod_info->status;

        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, allocMod_DEC);
        AUDIO_IMC_Command (alloc_dev, ADEC_CMD_FLUSH, ADEC_MOD_TYPE_DECODER);
        if (info->decParam.codecType != LX_AUD_CODEC_MPEG_H)
            AUDIO_IMC_SendCmd (ADEC_CMD_INIT, allocMod_DEC);
        if (prev_status == AUD_STATUS_START)
            AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_DEC);
        AUDIO_IMC_Command (alloc_dev, ADEC_CMD_CONNECT_METADATA, ADEC_MOD_TYPE_DECODER);
    }

    // Flush bypass
    allocMod_BYPASS = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_BYPASS);
    if (allocMod_BYPASS != ADEC_MODULE_NOT_DEF)
    {
        AUD_MOD_INFO_T *mod_info = AUDIO_RM_GetModuleInfo (allocMod_BYPASS);
        AUD_STATUS_T prev_status = AUD_STATUS_NONE;

        if (mod_info != NULL)
            prev_status = mod_info->status;

        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, allocMod_BYPASS);
        AUDIO_IMC_Command (alloc_dev, ADEC_CMD_FLUSH, ADEC_MOD_TYPE_BYPASS);
        if (prev_status == AUD_STATUS_START)
            AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_BYPASS);
    }

    AUDIO_IMC_SendCmdParamSync (CM_CMD_SYNC, ADEC_MODULE_MAN_DSP0, 0, NULL);

    return RET_OK;
}

static SINT32 _AUDIO_FlushInputModule (struct aud_decoder_info *info)
{
    ADEC_MODULE_ID moduleId = ADEC_MODULE_NOT_DEF;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    if ((info->decParam.input == LX_AUD_INPUT_TP0) || (info->decParam.input == LX_AUD_INPUT_TP1))
    {
        // Stop input
        moduleId = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_SOURCE);
        if (moduleId != ADEC_MODULE_NOT_DEF)
        {
            if (AUDIO_RM_GetCountCreation (moduleId) <= 1)
                AUDIO_IMC_SendCmd (ADEC_CMD_STOP, moduleId);
        }
    }

    // Flush input
    moduleId = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_SOURCE);
    if (moduleId != ADEC_MODULE_NOT_DEF)
    {
        if (((info->decParam.input == LX_AUD_INPUT_SIF)
                && (AUDIO_RM_GetCountCreation (moduleId) <= 2))
            || (AUDIO_RM_GetCountCreation (moduleId) <= 1))
            AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, moduleId);
    }

    AUDIO_IMC_SendCmdParamSync (CM_CMD_SYNC, ADEC_MODULE_MAN_DSP0, 0, NULL);

    return RET_OK;
}

SINT32 AUDIO_FlushDecoder (struct aud_decoder_info * info)
{
    SINT32 retVal;

    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    if (!(gbUseNewModule && gbUseDsp0NewModule))
    {
        // use flush command for legacy module only
        retVal = _AUDIO_FlushDecoder (info);
    }
    else
    {
        if ((info->decParam.input == LX_AUD_INPUT_TP0) || (info->decParam.input == LX_AUD_INPUT_TP1)
            || ((info->decParam.input >= LX_AUD_INPUT_HDMI0)
                && (info->decParam.input <= LX_AUD_INPUT_HDMI3)))
        {
            // use flush command for input module only
            retVal = _AUDIO_FlushInputModule (info);
        }
    }

    wake_up_all (&info->alloc_dev->buf_wq);

    AUD_DEC_UNLOCK ();

    return RET_OK;
}

/**
 * Set a Decoder Output Mode.
 *
 * @param 	allocDev		[in] a allocated decoder device.
 * @param 	outMode			[in] output mode.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlDecoder().
 */
SINT32 AUDIO_SetDecoderOutMode (struct aud_decoder_info * info, LX_AUD_DECODER_OUT_MODE_T outMode)
{
    ADEC_MODULE_ID moduleId = ADEC_MODULE_NOT_DEF;

    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    moduleId = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_DECODER);
    if (moduleId != ADEC_MODULE_NOT_DEF)
        AUDIO_IMC_SendCmdParam (ADEC_CMD_SET_OUTMODE, moduleId, sizeof (LX_AUD_DECODER_OUT_MODE_T),
            &outMode);

    info->decOutMode = outMode;

    AUD_KDRV_PRINT ("Output Mode[%p, %d] \n", info->alloc_dev, outMode);
    AUD_DEC_UNLOCK ();

    return RET_OK;
}

/**
 * Set decoder parameters.
 *
 * @param 	allocDev		[in] a allocated decoder device.
 * @param 	pDecParam		[in] parameters to set.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlDecoder(), KDRV_AUDIO_ResetDecoderParam().
 */
static SINT32 _AUDIO_SetDecoderParam (struct aud_decoder_info *info,
    LX_AUD_DECODER_PARAM_T * pDecParam)
{
    SINT32 decIndex = 0;
    SINT32 retVal = 0;
    ADEC_MODULE_ID inputModule = ADEC_MODULE_NOT_DEF;
    LX_AUD_DECODER_PARAM_T *pDecInfoParam = NULL;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    //Get a decoder index
    decIndex = alloc_dev->index;

    //Copy a decoder parameter to global value
    pDecInfoParam = &(info->decParam);
    memcpy (pDecInfoParam, pDecParam, sizeof (LX_AUD_DECODER_PARAM_T));

    if (g_AudKdrv.bSuspended != TRUE && g_DuringReset != TRUE)
    {
        if (pDecInfoParam->ui32LengthOfDSI > MAX_LENGTH_OF_DSI)
            pDecInfoParam->ui32LengthOfDSI = MAX_LENGTH_OF_DSI;

        if (pDecInfoParam->ui32LengthOfDSI != 0)
        {
            if (copy_from_user (info->DSI,
                    (void __user *) pDecParam->pDSIBuffer,
                    sizeof (UINT8) * pDecInfoParam->ui32LengthOfDSI))
            {
                AUD_KDRV_ERROR ("copy_from_user(ui32LengthOfDSI:%d) Err\n",
                    pDecInfoParam->ui32LengthOfDSI);
                return RET_ERROR;
            }

            pDecInfoParam->pDSIBuffer = info->DSI;
        }
    }

    // Check not supported codec
    if (pDecInfoParam->codecType == LX_AUD_CODEC_UNKNOWN
        || pDecInfoParam->codecType == LX_AUD_CODEC_ADPCM
        || pDecInfoParam->codecType == LX_AUD_CODEC_AC3_ENC)
    {
        AUD_KDRV_ERROR ("Not Supported Audio Codec.[%d] \n", pDecInfoParam->codecType);
        return RET_NOT_SUPPORTED;
    }

    // Set a codec parameters for audio input module.
    inputModule = _AUDIO_SetDecoderParam_Input (info);
    if (inputModule == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("input(%d) module is invalid!!!\n", inputModule);
        return RET_ERROR;
    }

    if ((pDecInfoParam->input != LX_AUD_INPUT_TP0 && pDecInfoParam->input != LX_AUD_INPUT_TP1))
    {
        if (aud_use_reformatter)
        {
            retVal = _AUDIO_SetDecoderParam_InsertReform (info, pDecInfoParam);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_InsertModuleLast(%d) failed!!!\n", retVal);
                return RET_ERROR;
            }
        }
    }

    retVal = _AUDIO_SetDecoderParam_InsertDecoder (info, pDecInfoParam);
    if (retVal != RET_OK)
    {
        AUD_KDRV_ERROR ("_AUDIO_SetDecoderParam_InsertDecoder(%d) module is invalid!!!\n", retVal);
        return RET_ERROR;
    }

    // added for audio test
    if (gbUseSineGenModule)
    {
        retVal = _AUDIO_SetDecoderParam_InsertSineGen (info, pDecInfoParam);

        if (retVal != RET_OK)
        {
            AUD_KDRV_ERROR ("_AUDIO_SetDecoderParam_InsertSigGen(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }
    }

    // Insert decoder module
    retVal = _AUDIO_SetDecoderParam_InsertInput (alloc_dev, pDecInfoParam, inputModule);
    if (retVal != RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_SetDecoderParam_InsertInput(%d) failed!!!\n", retVal);
        return RET_ERROR;
    }

    // set device output type
    if ((pDecInfoParam->codecType == LX_AUD_CODEC_AC3) ||
        (pDecInfoParam->codecType == LX_AUD_CODEC_AAC))
        alloc_dev->devOutType = LX_AUD_DEV_OUT_PCM_ES;
    else
        alloc_dev->devOutType = LX_AUD_DEV_OUT_PCM;

    // Set a clock setting for main decoder number
    _AUDIO_SetClockSource (info, pDecInfoParam, inputModule);

    AUD_KDRV_PRINT ("Dec %x, Input %d, Codec %d, Freq %d\n", decIndex,
        pDecInfoParam->input, pDecInfoParam->codecType, pDecInfoParam->samplingFreq);

    return RET_OK;
}

static SINT32 _AUDIO_SetDecoderParamOnly (struct aud_decoder_info *info,
    LX_AUD_DECODER_PARAM_T * pDecParam)
{
    SINT32 retVal = 0;
    ADEC_MODULE_ID inputModule = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID decoderModule = ADEC_MODULE_NOT_DEF;
    LX_AUD_DECODER_PARAM_T *pDecInfoParam = NULL;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    decoderModule = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_DECODER);
    if (decoderModule == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("decoder module is not alloced\n");
        return RET_ERROR;
    }

    //Copy a decoder parameter to global value
    pDecInfoParam = &(info->decParam);
    memcpy (pDecInfoParam, pDecParam, sizeof (LX_AUD_DECODER_PARAM_T));

    if (g_AudKdrv.bSuspended != TRUE && g_DuringReset != TRUE)
    {
        if (pDecInfoParam->ui32LengthOfDSI > MAX_LENGTH_OF_DSI)
            pDecInfoParam->ui32LengthOfDSI = MAX_LENGTH_OF_DSI;

        if (pDecInfoParam->ui32LengthOfDSI != 0)
        {
            if (copy_from_user (info->DSI,
                    (void __user *) pDecParam->pDSIBuffer,
                    sizeof (UINT8) * pDecInfoParam->ui32LengthOfDSI))
            {
                AUD_KDRV_ERROR ("copy_from_user(ui32LengthOfDSI:%d) Err\n",
                    pDecInfoParam->ui32LengthOfDSI);
                return RET_ERROR;
            }

            pDecInfoParam->pDSIBuffer = info->DSI;
        }
    }

    // Check not supported codec
    if (pDecInfoParam->codecType == LX_AUD_CODEC_UNKNOWN ||
        pDecInfoParam->codecType == LX_AUD_CODEC_ADPCM
        || pDecInfoParam->codecType == LX_AUD_CODEC_AC3_ENC)
    {
        AUD_KDRV_ERROR ("Not Supported Audio Codec.[%d] \n", pDecInfoParam->codecType);
        return RET_ERROR;
    }

    // Set a codec parameters for audio input module.
    inputModule = _AUDIO_SetDecoderParam_Input (info);
    if (inputModule == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("input(%d) module is invalid!!!\n", inputModule);
        return RET_ERROR;
    }

    retVal = _AUDIO_SetDecoderParam_Decoder (info);
    if (retVal != RET_OK)
    {
        AUD_KDRV_ERROR ("_AUDIO_SetDecoderParam_Decoder(%d) module is invalid!!!\n", retVal);
        return RET_ERROR;
    }

    // set device output type
    if ((pDecInfoParam->codecType == LX_AUD_CODEC_AC3) ||
        (pDecInfoParam->codecType == LX_AUD_CODEC_AAC))
        alloc_dev->devOutType = LX_AUD_DEV_OUT_PCM_ES;
    else
        alloc_dev->devOutType = LX_AUD_DEV_OUT_PCM;

    // Set a clock setting for main decoder number
    _AUDIO_SetClockSource (info, pDecInfoParam, inputModule);

    AUD_KDRV_PRINT ("Dec %x, Input %d, Codec %d, Freq %d\n", alloc_dev->index,
        pDecInfoParam->input, pDecInfoParam->codecType, pDecInfoParam->samplingFreq);

    return RET_OK;
}

SINT32 AUDIO_SetDecoderParam (struct aud_decoder_info * info, LX_AUD_DECODER_PARAM_T * pDecParam)
{
    ADEC_MODULE_ID decoderModule = ADEC_MODULE_NOT_DEF;
    SINT32 retVal = 0;

    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    // check if decoder is alloced already
    decoderModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_DECODER);
    if (decoderModule == ADEC_MODULE_NOT_DEF)
    {
        retVal = _AUDIO_SetDecoderParam (info, pDecParam);
    }
    else
    {
        retVal = _AUDIO_SetDecoderParamOnly (info, pDecParam);
    }

    if (pDecParam->input != LX_AUD_INPUT_SYSTEM)
        retVal = RET_OK;

    AUD_DEC_UNLOCK ();

    //Register a decoder event
    if (decoderModule == ADEC_MODULE_NOT_DEF)
        _AUDIO_RegisterDecoderEvent (info);

    return retVal;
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
 * Set decoder mode.
 *
 * @param 	allocDev		[in] a allocated decoder device.
 * @param 	pDecMode		[in] decoder mode.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlDecoder().
 */
static SINT32 _AUDIO_SetDecoderMode (struct aud_decoder_info *info,
    LX_AUD_DECODER_MODE_T * pDecMode)
{
    memcpy (&info->decMode, pDecMode, sizeof (*pDecMode));

    {
        PcmRenCmdSetModeDrcDmx setPcmRenModeDrcDmx;

        if (info->alloc_dev->index == _gMainAudioIndex)
        {
            setPcmRenModeDrcDmx.drc_mode = info->decMode.drc;
            setPcmRenModeDrcDmx.dmx_mode = AUDIO_ConvertDownMixMode (info->decMode.downmix);

            AUDIO_IMC_SendCmdParam (PCMREN_CMD_SET_MODE_DRC_DMX,
                gModPcmRen, sizeof (PcmRenCmdSetModeDrcDmx), &setPcmRenModeDrcDmx);

            AUD_KDRV_DEBUG ("MS12_PCMREN: drc_mode(%d), downmix_mode(%d)\n",
                setPcmRenModeDrcDmx.drc_mode, setPcmRenModeDrcDmx.dmx_mode);
        }
    }

    AUD_KDRV_PRINT ("AUDIO_SetDecoderMode(%d %d %d %d %d %d)\n",
        info->decMode.drc, info->decMode.downmix,
        info->decMode.aacBypass, info->decMode.tpTimerInterval, info->decMode.bSetAD,
        info->decMode.bSetSubDec);

    return RET_OK;
}

SINT32 AUDIO_SetDecoderMode (struct aud_decoder_info * info, LX_AUD_DECODER_MODE_T * pDecMode)
{
    SINT32 retVal;

    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    retVal = _AUDIO_SetDecoderMode (info, pDecMode);
    AUD_DEC_UNLOCK ();

    return retVal;
}

inline static unsigned int convertTo90kHzTick (UINT64 ui64TimeStamp, BOOLEAN bUseGstcClock)
{
    UINT64 ui64TS90kHzTick;

    /* Check a Google TVP Path to use 90Khz gstc clock value. */
    if (bUseGstcClock == FALSE)
    {
        ui64TS90kHzTick = ui64TimeStamp;
        if (ui64TS90kHzTick != ULLONG_MAX)
        {
            do_div (ui64TS90kHzTick, 10);
            ui64TS90kHzTick *= 9;
            do_div (ui64TS90kHzTick, 10000);    // = Xns * 90 000 / 1 000 000 000
        }
    }
    else
    {
        ui64TS90kHzTick = ui64TimeStamp;
    }

    return (UINT32) (ui64TS90kHzTick) & 0x0FFFFFFF;     //28 bit
}

static int write_to_codec_bypass (struct aud_decoder_info *info, ADEC_BUF_T * buf,
    LX_AUD_DECODER_FEED_T * feed)
{
    int ret = RET_OK;

    /* (backward compatibility) write EOS */
    if (!(gbUseNewModule && gbUseDsp0NewModule) && feed->statusBuffer == LX_AUD_BUFFER_END)
    {
        //Set last buffer
        ret = BufHelper_SetLast (buf);
        if (ret != RET_OK)
        {
            error ("EOS failed. ret = %d, free = %d, cnt = %d\n", ret, buf->get_free_size (buf),
                buf->get_au_cnt (buf));
            return -EIO;
        }

        info ("EOS. ret = %d, free = %d, cnt = %d\n", ret, buf->get_free_size (buf),
            buf->get_au_cnt (buf));
    }
    else
    {
        ADEC_AU_INFO_T au_info = { };

        //Set NEW AUI au_info.
        au_info.size = (UINT64) feed->ui32BufferSize;
        au_info.timestamp = convertTo90kHzTick (feed->ui64TimeStamp, feed->bUseGstcClock);
        au_info.first_module_gstc = AUDIO_ReadReg (LX_AUD_REG_GSTC_LOW);
        au_info.index = info->decodedStatus.ui32FeededIndex;
        au_info.timestamp64 = feed->ui64TimeStamp;
        au_info.dataType = feed->dataType;

        debug ("insert_au:pts[%10d], dts[%10d], idx[%5d], size[%5u] timeStamp[%llu]\n",
            au_info.timestamp, au_info.gstc, au_info.index, au_info.size, au_info.timestamp64);

        ret = buf->insert_au (feed->pBuffer, feed->ui32BufferSize, &au_info, buf);
        if (ret != RET_OK)
        {
            error ("Feed => insert_au(ret = %d, cnt = %d, free = %d)!!!\n", ret,
                buf->get_au_cnt (buf), buf->get_free_size (buf));
            return -EIO;
        }
    }

    info->ui64Timestamp[info->decodedStatus.ui32FeededIndex % CPB_AUI_INDEX_COUNT] =
        feed->ui64TimeStamp;

    return ret;
}

static int write_to_codec (struct aud_decoder_info *info, ADEC_BUF_T * buf,
    LX_AUD_DECODER_FEED_T * feed)
{
    int ret = RET_OK;

    /* write data */
    if (feed->ui32BufferSize > 0)
    {
        ADEC_AU_INFO_T au_info = { };

        //Set NEW AUI au_info.
        au_info.size = (UINT64) feed->ui32BufferSize;
        au_info.timestamp = convertTo90kHzTick (feed->ui64TimeStamp, feed->bUseGstcClock);
        au_info.first_module_gstc = AUDIO_ReadReg (LX_AUD_REG_GSTC_LOW);
        au_info.index = info->decodedStatus.ui32FeededIndex;
        au_info.timestamp64 = feed->ui64TimeStamp;
        //au_info.dataType = feed->dataType;

        debug ("insert_au:pts[%10d], dts[%10d], idx[%5d], size[%5u] timeStamp[%llu]\n",
            au_info.timestamp, au_info.gstc, au_info.index, au_info.size, au_info.timestamp64);

        ret = buf->insert_au (feed->pBuffer, feed->ui32BufferSize, &au_info, buf);
        if (ret != RET_OK)
        {
            error ("Feed => insert_au(ret = %d, cnt = %d, free = %d)!!!\n", ret,
                buf->get_au_cnt (buf), buf->get_free_size (buf));
            return -EIO;
        }
    }

    /* write EOS */
    if (feed->statusBuffer == LX_AUD_BUFFER_END)
    {
        //Set last buffer
        ret = BufHelper_SetLast (buf);
        if (ret != RET_OK)
        {
            error ("EOS failed. ret = %d, free = %d, cnt = %d\n", ret, buf->get_free_size (buf),
                buf->get_au_cnt (buf));
            return -EIO;
        }

        info ("EOS. ret = %d, free = %d, cnt = %d\n", ret, buf->get_free_size (buf),
            buf->get_au_cnt (buf));
    }

    info->ui64Timestamp[info->decodedStatus.ui32FeededIndex % CPB_AUI_INDEX_COUNT] =
        feed->ui64TimeStamp;
    info->decodedStatus.ui32FeededIndex++;

    return 0;
}

 /**
 * Send async event to reformatter
 *
 * @param 	allocDev		[in] a allocated decoder device.
 * @param 	feed    		[in] Feeding Data (async event).
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlDecoder().
 */
static SINT32 AUDIO_FeedDec_Async (struct aud_decoder_info *info, LX_AUD_DECODER_FEED_T * feed)
{
    unsigned int moduleId = ADEC_MODULE_NOT_DEF;
    ADEC_BUF_T *pWriterStruct = NULL;

    if (info->alloc_dev == NULL)
    {
        return RET_OK;
    }

    pWriterStruct = AUDIO_SearchBufferWriter (info->alloc_dev, TRUE);
    if (pWriterStruct == NULL)
    {
        AUD_KDRV_ERROR ("Feed : pWriterStruct is NULL !!!\n");
        return -EINVAL;
    }

    moduleId = ((struct aud_buf_cfg *) (pWriterStruct->parent))->mod_in;

    if (moduleId != ADEC_MODULE_NOT_DEF)
    {
        void *tmp = kmalloc (feed->ui32BufferSize, GFP_KERNEL);

        if (tmp == NULL)
        {
            AUD_KDRV_ERROR ("kmalloc failed. size=%u", feed->ui32BufferSize);
            return -ENOMEM;
        }

        if (copy_from_user (tmp, (void __user *) feed->pBuffer, feed->ui32BufferSize))
        {
            AUD_KDRV_ERROR ("copy_from_user (ui32BufferSize:%d) Err\n", feed->ui32BufferSize);
            kfree (tmp);
            return -EFAULT;
        }

        info ("sending async event.. to %x\n", moduleId);
        AUDIO_IMC_SendCmdParam (ADEC_CMD_ASYNC_EVENT, moduleId, feed->ui32BufferSize, tmp);
        info ("async event done %x\n", moduleId);

        kfree (tmp);
    }

    return RET_OK;
}


/* returns
 * 0  : no space. should wait more
 * >0 : have enough space. can write data
 * <0 : error. should stop
 */
static int check_buffer (struct aud_decoder_info *info, ADEC_BUF_T * buf, unsigned int write_size)
{
    unsigned int free_au;
    unsigned int free_size;
    unsigned int max_size;
    unsigned int used_au;
    unsigned int max_au;

    used_au = buf->get_au_cnt (buf);
    max_au = buf->get_max_au (buf);

    /* Compute free au count */
    free_au = max_au - used_au;
    free_size = buf->get_free_size (buf);
    trace ("free au %d, size %d\n", free_au, free_size);

    if (info->bFlushing || info->bClosed)
    {
        info ("bFlushing=%d, bClosed=%d\n", info->bFlushing, info->bClosed);
        return -1;
    }

    max_size = buf->get_max_size (buf);

    if (free_size >= write_size)
    {
        info ("dc=%d, au %d/%d, buffer %d/%d, size=%d\n", info->decodedCount,
            used_au, max_au, max_size - free_size, max_size, write_size);

        if (info->decodedCount == 0)
            return 1;
        if (free_au > 1)
            return 1;
    }

    if (max_size <= write_size)
    {
        error ("too big size. %d <= %d\n", max_size, write_size);
        return -EFBIG;
    }

    info ("no space\n");

    return 0;
}


static SINT32 AUDIO_FeedCodec (struct aud_decoder_info *info, LX_AUD_DECODER_FEED_T * feed,
    BOOLEAN bypass, BOOLEAN blockable)
{
    int ret;
    int max_size;
    ADEC_BUF_T *buf = NULL;

    if (gFeedDumpParams.enableFeedDump == TRUE && gFeedDumpParams.devType == LX_AUD_DEV_TYPE_DEC)
    {
        mutex_lock (&_gFeedDumpSema);
        debug ("Decoder Feed dump: gFeedDumpParams.enableFeedDump: %d\t index: %d\n",
            gFeedDumpParams.enableFeedDump, info->alloc_dev->index);
        if (info->alloc_dev->index == gFeedDumpParams.device)
        {
            if (gFeedDumpParams.feedWriteOffset + feed->ui32BufferSize <
                gFeedDumpParams.feedWriteSize)
            {
                if (copy_from_user (gFeedDumpParams.feedBuf + gFeedDumpParams.feedWriteOffset,
                        (void __user *) feed->pBuffer, feed->ui32BufferSize))
                {
                    mutex_unlock (&_gFeedDumpSema);
                    return RET_ERROR;
                }
                gFeedDumpParams.feedWriteOffset += feed->ui32BufferSize;
                info ("Decoder Feed dump: index: %d\t feed->ui32BufferSize: %d\t gFeedDumpParams.feedWriteOffset: %d\n", info->alloc_dev->index, feed->ui32BufferSize, gFeedDumpParams.feedWriteOffset);
            }
            else
            {
                info ("exceeded requested dump size: gFeedDumpParams.feedWriteOffset: %d\t, gFeedDumpParams.feedWriteSize: %d\n", gFeedDumpParams.feedWriteOffset, gFeedDumpParams.feedWriteSize);
            }
        }
        mutex_unlock (&_gFeedDumpSema);
    }

    AUD_DEC_BUF_LOCK ();

    if (info->alloc_dev == NULL)
    {
        AUD_DEC_BUF_UNLOCK ();
        return RET_OK;
    }

    buf = AUDIO_SearchBufferWriter (info->alloc_dev, TRUE);
    if (buf == NULL)
    {
        AUD_DEC_BUF_UNLOCK ();
        error ("Feed : buf is NULL !!!\n");
        return -EIO;
    }

    max_size = buf->get_max_size (buf);
    if (max_size <= feed->ui32BufferSize)
    {
        error ("too big size. %d <= %d\n", max_size, feed->ui32BufferSize);
        return -EFBIG;
    }

    //Check a repeat number and buffer status to initialize audio buffer
    if (info->bBufferRepeat == TRUE)
    {
        //buffer init : buffer is not flushed if repeat is set previously.
        buf->init (buf);

        //Clear a buffer repeat variable.
        info->bBufferRepeat = FALSE;
    }

    if (feed->ui32BufferSize == 0 && feed->statusBuffer != LX_AUD_BUFFER_END)
    {
        AUD_DEC_BUF_UNLOCK ();
        error ("no data to feed\n");
        return -EINVAL;
    }

    if (blockable)
    {
        AUD_DEC_BUF_UNLOCK ();
        ret =
            wait_event_interruptible (info->alloc_dev->buf_wq, ! !check_buffer (info, buf,
                feed->ui32BufferSize));
        if (ret < 0)
        {
            debug ("interrupted. %d\n", ret);
            return -EINTR;
        }
        AUD_DEC_BUF_LOCK ();
    }
    else
    {
        ret = check_buffer (info, buf, feed->ui32BufferSize);
        if (ret <= 0)
        {
            AUD_DEC_BUF_UNLOCK ();

            if (ret == -1)
            {
                // flush or close: return immediately
                return RET_OK;
            }

            info->overflowCount++;

            // no space
            AUD_KDRV_DEC_FEED ("Feed => free = %d, count = %d!!!\n", buf->get_free_size (buf),
                buf->get_au_cnt (buf));

            return RET_ERROR;
        }
    }


    if (bypass)
    {
        ret = write_to_codec_bypass (info, buf, feed);
    }
    else
    {
        ret = write_to_codec (info, buf, feed);

        /* set repeat count */
        if (feed->statusBuffer == LX_AUD_BUFFER_END && feed->ui32RepeatNumber > 1)
        {
            info->bBufferRepeat = TRUE;

            info ("repeat %d\n", feed->ui32RepeatNumber);
            (void) buf->set_repeat (feed->ui32RepeatNumber - 1, buf);
        }
    }
    AUD_DEC_BUF_UNLOCK ();

    debug ("bufSize=%u, bufStatus=%d, TS=%llu\n",
        feed->ui32BufferSize, feed->statusBuffer, feed->ui64TimeStamp);

    return ret;
}

/**
 * Feed data.
 *
 * @param 	allocDev		[in] a allocated decoder device.
 * @param 	pDecFeed		[in] Feeding Data.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlDecoder().
 */
SINT32 AUDIO_FeedDec (struct aud_decoder_info * info, LX_AUD_DECODER_FEED_T * feed)
{
    // non-Bypass, non-blockable
    return AUDIO_FeedCodec (info, feed, FALSE, FALSE);
}

/**
 * Feed data.
 *
 * @param   allocDev        [in] a allocated decoder device.
 * @param   pDecFeed        [in] Feeding Data.
 * @return  if succeeded - RET_OK, else - RET_ERROR.
 * @see     KDRV_AUDIO_IoctlDecoder().
 */
static SINT32 AUDIO_FeedDec_Bypass (struct aud_decoder_info *info, LX_AUD_DECODER_FEED_T * feed)
{
    if (!(gbUseNewModule && gbUseDsp0NewModule) && feed->statusBuffer != LX_AUD_BUFFER_END)
        return 0;

    // Bypass, non-blockable
    return AUDIO_FeedCodec (info, feed, TRUE, FALSE);
}

/**
 * Feed data. blockable
 *
 * @param   allocDev        [in] a allocated decoder device.
 * @param   pDecFeed        [in] Feeding Data.
 * @return  if succeeded - RET_OK, else - RET_ERROR.
 * @see     KDRV_AUDIO_IoctlDecoder().
 */
static SINT32 AUDIO_FeedDecBlocking (struct aud_decoder_info *info, LX_AUD_DECODER_FEED_T * feed)
{
    // non-bypass, blockable
    return AUDIO_FeedCodec (info, feed, FALSE, TRUE);
}

/**
 * Feed data. bypass, blockable
 *
 * @param   allocDev        [in] a allocated decoder device.
 * @param   pDecFeed        [in] Feeding Data.
 * @return  if succeeded - RET_OK, else - RET_ERROR.
 * @see     KDRV_AUDIO_IoctlDecoder().
 */
static SINT32 AUDIO_FeedDec_BypassBlocking (struct aud_decoder_info *info,
    LX_AUD_DECODER_FEED_T * feed)
{
    // bypass, blockable
    return AUDIO_FeedCodec (info, feed, TRUE, TRUE);
}

/**
 * Get decodable information.
 *
 * @param 	allocDev		[in] a allocated decoder device.
 * @param 	pIsDecodable	[in] is input stream decodable or not.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlDecoder().
 */
static SINT32 AUDIO_IsDecodable (struct aud_decoder_info *info, UINT32 * pIsDecodable)
{
    *pIsDecodable = info->decIsDecodable;

    AUD_KDRV_PRINT ("Device(%d) isDecodable(%d).\n", info->alloc_dev->index, *pIsDecodable);

    return RET_OK;
}

/**
 * Get decoded status.
 *
 * @param 	allocDev		[in] a allocated decoder device.
 * @param 	pDecodedStatus	[in] decoded status.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlDecoder().
 */
SINT32 AUDIO_GetDecodedStatus (struct aud_decoder_info * info,
    LX_AUD_DECODED_STATUS_T * pDecodedStatus)
{
    AUD_DEC_BUF_LOCK ();

    if (info->alloc_dev == NULL)
    {
        AUD_DEC_BUF_UNLOCK ();
        return RET_OK;
    }

    if (info->decParam.input == LX_AUD_INPUT_SYSTEM)
    {
        ADEC_BUF_T *pWriterStruct = NULL;

        pWriterStruct = AUDIO_SearchBufferMonitor (info->alloc_dev, TRUE);
        if (pWriterStruct == NULL)
        {
            AUD_DEC_BUF_UNLOCK ();
            AUD_KDRV_ERROR ("pWriterStruct is NULL !!!\n");
            return RET_ERROR;
        }

        //Get a buffer info. from buffer interface
        info->decodedStatus.ui32MaxMemSize = pWriterStruct->get_max_size (pWriterStruct);
        info->decodedStatus.ui32FreeMemSize = pWriterStruct->get_free_size (pWriterStruct);
        info->decodedStatus.ui32MaxAuiSize = pWriterStruct->get_max_au (pWriterStruct);
        info->decodedStatus.ui32FreeAuiSize =
            pWriterStruct->get_max_au (pWriterStruct) - pWriterStruct->get_au_cnt (pWriterStruct) -
            1;
    }
    else if (info->decParam.input == LX_AUD_INPUT_TP0)
    {
        UINT32 ui32BufStatus = 0;

        //Check a TPM Buffer status
        ui32BufStatus = AUDIO_ReadReg (LX_AUD_REG_TPM_BUFSIZE);

        //Get a buffer info. from buffer interface
        info->decodedStatus.ui32MaxMemSize = (ui32BufStatus >> 16) << 8;
        info->decodedStatus.ui32FreeMemSize = (ui32BufStatus & 0xFFFF) << 8;
    }
    else if (info->decParam.input == LX_AUD_INPUT_TP1)
    {
        UINT32 ui32BufStatus = 0;

        //Check a TPA Buffer status
        ui32BufStatus = AUDIO_ReadReg (LX_AUD_REG_TPA_BUFSIZE);

        //Get a buffer info. from buffer interface
        info->decodedStatus.ui32MaxMemSize = (ui32BufStatus >> 16) << 8;
        info->decodedStatus.ui32FreeMemSize = (ui32BufStatus & 0xFFFF) << 8;
    }

    memcpy (pDecodedStatus, &(info->decodedStatus), sizeof (LX_AUD_DECODED_STATUS_T));

    AUD_DEC_BUF_UNLOCK ();
    //AUD_KDRV_PRINT ("Device(%d)\n", info->alloc_dev->index);
    return RET_OK;
}

/**
 * Get decoder started or not.
 *
 * @param 	allocDev		[in] a allocated decoder device.
 * @param 	pStarted		[out] started or not.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		AUDIO_GetStartInfo().
 */
SINT32 AUDIO_GetDecStartInfo (AUD_DEV_INFO_T * alloc_dev, UINT32 * pStarted)
{
    struct aud_decoder_info *pDecInfo = NULL;

    pDecInfo = KDRV_AUDIO_GetDecoderInfo (alloc_dev);
    if (!pDecInfo)
    {
        error ("no dec info\n");
        return 0;
    }

    if (pDecInfo->status == AUD_STATUS_START)
        *pStarted = TRUE;
    else
        *pStarted = FALSE;

    return RET_OK;
}

/**
 * Close decoder.
 *
 * @param 	audDev		[in] a allocated decoder device information.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlDecoder().
 */
SINT32 AUDIO_CloseDecoder (struct aud_decoder_info * info)
{
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    if (info->bClosed == TRUE)
    {
        AUD_KDRV_PRINT ("decIndex[%d] is already closed. \n", alloc_dev->index);
        return RET_OK;
    }

    AUDIO_IMC_RemoveAllEvent (alloc_dev);

    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    wake_up_all (&alloc_dev->buf_wq);

    // Disconnect header module to input module
    if (info->decParam.input != LX_AUD_INPUT_SYSTEM)
    {
        ADEC_MODULE_ID inputModule = ADEC_MODULE_NOT_DEF;
        ADEC_MODULE_ID headModule = ADEC_MODULE_NOT_DEF;

        inputModule = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_SOURCE);
        headModule = AUDIO_CM_FindHeadModule (alloc_dev);

        if ((inputModule != ADEC_MODULE_NOT_DEF) && (headModule != ADEC_MODULE_NOT_DEF))
        {
            SINT32 retVal = RET_OK;

            retVal = AUDIO_CM_DisconnectModules (inputModule, headModule);
            if (retVal != RET_OK)
            {
                AUD_DEC_UNLOCK ();
                AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d.%d) failed. \n", inputModule,
                    headModule);
                return retVal;
            }
        }
    }

    AUDIO_CM_DisconnectAllModules (alloc_dev);
    AUDIO_RM_ReleaseDev (alloc_dev);

    if (info->virtAddrMpeghUI)
        vunmap_phys (info->virtAddrMpeghUI);

    if (info->physAddrMpeghUI)
        hma_free ("audio_buffer", info->physAddrMpeghUI);

    //Clear a decoder resource.
    info->bClosed = TRUE;
    info->ui32AllocDev = 0;

    AUD_KDRV_PRINT ("Close Device.\n");
    AUD_DEC_UNLOCK ();

    return RET_OK;
}

SINT32 AUDIO_SetDecoderParamExt (struct aud_decoder_info * info,
    LX_AUD_DECODER_PARAM_EXT_T * pDecParamExt)
{
    AUD_DEC_LOCK ();

    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    if (pDecParamExt->codecType >= LX_AUD_CODEC_MAX)
    {
        AUD_KDRV_ERROR ("codecType is invalid !!!\n");
        AUD_DEC_UNLOCK ();
        return RET_INVALID_PARAMS;
    }

    if ((pDecParamExt->codecType == LX_AUD_CODEC_AAC) ||
        (pDecParamExt->codecType == LX_AUD_CODEC_AC3) ||
        (pDecParamExt->codecType == LX_AUD_CODEC_AC4) ||
        (pDecParamExt->codecType == LX_AUD_CODEC_FLAC) ||
        (pDecParamExt->codecType == LX_AUD_CODEC_OPUS))
    {
        _AUDIO_SetDecoderParamExt_Codec (info, pDecParamExt);
    }
    else
    {
        AUD_KDRV_ERROR ("%d is not supported !!!\n", pDecParamExt->codecType);
        AUD_DEC_UNLOCK ();
        return RET_ERROR;
    }

    AUD_DEC_UNLOCK ();

    return RET_OK;
}

SINT32 AUDIO_SetDecoderPresentFirstLang (struct aud_decoder_info * info,
    LX_AUD_DEC_SET_LANG_CODE_T * pLangCode)
{
    ADEC_MODULE_ID decoderModule = ADEC_MODULE_NOT_DEF;

    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    if ((pLangCode->isoType < LX_AUD_LANG_CODE_ISO639_1)
        || (pLangCode->isoType > LX_AUD_LANG_CODE_ISO639_2))
    {
        AUD_KDRV_ERROR ("langCodeType is invalid !!!\n");
        AUD_DEC_UNLOCK ();
        return RET_INVALID_PARAMS;
    }

    decoderModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_DECODER);
    if (decoderModule != ADEC_MODULE_NOT_DEF)
    {
        Ac4CmdSetFirstLanguage setAc4FirstLang;

        setAc4FirstLang.firstlanguage = pLangCode->lang;
        setAc4FirstLang.iso_type = pLangCode->isoType;
        AUDIO_IMC_SendCmdParam (AC4_CMD_SET_FIRST_LANGUAGE, decoderModule,
            sizeof (Ac4CmdSetFirstLanguage), &setAc4FirstLang);
    }

    info->firstLang.lang = pLangCode->lang;
    info->firstLang.isoType = pLangCode->isoType;
    AUD_DEC_UNLOCK ();

    return RET_OK;
}

SINT32 AUDIO_SetDecoderPresentSecondLang (struct aud_decoder_info * info,
    LX_AUD_DEC_SET_LANG_CODE_T * pLangCode)
{
    ADEC_MODULE_ID decoderModule = ADEC_MODULE_NOT_DEF;

    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    if ((pLangCode->isoType < LX_AUD_LANG_CODE_ISO639_1)
        || (pLangCode->isoType > LX_AUD_LANG_CODE_ISO639_2))
    {
        AUD_DEC_UNLOCK ();
        AUD_KDRV_ERROR ("isoType is invalid !!!\n");
        return RET_INVALID_PARAMS;
    }

    decoderModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_DECODER);
    if (decoderModule != ADEC_MODULE_NOT_DEF)
    {
        Ac4CmdSetSecondLanguage setAc4SecondLang;

        setAc4SecondLang.secondlanguage = pLangCode->lang;
        setAc4SecondLang.iso_type = pLangCode->isoType;
        AUDIO_IMC_SendCmdParam (AC4_CMD_SET_SECOND_LANGUAGE, decoderModule,
            sizeof (Ac4CmdSetSecondLanguage), &setAc4SecondLang);
    }

    info->secondLang.lang = pLangCode->lang;
    info->secondLang.isoType = pLangCode->isoType;
    AUD_DEC_UNLOCK ();

    return RET_OK;
}

SINT32 AUDIO_SetDecoderAdType (struct aud_decoder_info * info, LX_AUD_DEC_SET_AD_TYPE_T * pAdType)
{
    ADEC_MODULE_ID decoderModule = ADEC_MODULE_NOT_DEF;

    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    decoderModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_DECODER);
    if (decoderModule != ADEC_MODULE_NOT_DEF)
    {
        Ac4CmdSetADType setAc4ADType;

        setAc4ADType.ad_type = pAdType->adType;
        AUDIO_IMC_SendCmdParam (AC4_CMD_SET_AD_TYPE, decoderModule, sizeof (Ac4CmdSetADType),
            &setAc4ADType);
    }

    info->adType = pAdType->adType;
    AUD_DEC_UNLOCK ();

    return RET_OK;
}

SINT32 AUDIO_SetDecoderAdEnable (struct aud_decoder_info * info,
    LX_AUD_DEC_SET_AD_ENABLE_T * pAdEnable)
{
    ADEC_MODULE_ID decoderModule = ADEC_MODULE_NOT_DEF;

    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    decoderModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_DECODER);
    if (decoderModule != ADEC_MODULE_NOT_DEF)
    {
        Ac4CmdSetADEnable setAc4ADEnable;
        Ac4CmdSetParam setAc4CmdParam = { };

        setAc4ADEnable.ad_enable = pAdEnable->adEnable;
        AUDIO_IMC_SendCmdParam (AC4_CMD_SET_AD_ENABLE, decoderModule, sizeof (Ac4CmdSetADEnable),
            &setAc4ADEnable);

        if (info->decMode.bSetAD == TRUE)
        {
            setAc4CmdParam.b_dual_input = AC4DEC_DUAL_INPUT_MODE;
        }
        else
        {
            setAc4CmdParam.b_dual_input = AC4DEC_SINGLE_INPUT_MODE;
        }

        if (info->decMode.bSetSubDec == FALSE)
            setAc4CmdParam.b_main_instance = 1;
        else
            setAc4CmdParam.b_main_instance = 0;

        AUDIO_IMC_SendCmdParam (AC4_CMD_SET_PARAM, decoderModule, sizeof (Ac4CmdSetParam),
            &setAc4CmdParam);
    }

    info->adEnable = pAdEnable->adEnable;
    AUD_DEC_UNLOCK ();

    return RET_OK;
}

SINT32 AUDIO_SetDecoderPriorAdType (struct aud_decoder_info * info,
    LX_AUD_DEC_SET_PRIOR_AD_TYPE_T * pPriorAdType)
{
    ADEC_MODULE_ID decoderModule = ADEC_MODULE_NOT_DEF;

    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    decoderModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_DECODER);
    if (decoderModule != ADEC_MODULE_NOT_DEF)
    {
        Ac4CmdSetPrioritizeADType setAc4PrioritizeADType;

        setAc4PrioritizeADType.prior_adtype = pPriorAdType->priorAdType;
        AUDIO_IMC_SendCmdParam (AC4_CMD_SET_PRIOR_AD_TYPE, decoderModule,
            sizeof (Ac4CmdSetPrioritizeADType), &setAc4PrioritizeADType);
    }

    info->priorAdType = pPriorAdType->priorAdType;
    AUD_DEC_UNLOCK ();

    return RET_OK;
}

SINT32 KDRV_AUDIO_SetDecoderDeGain (LX_AUD_SET_DE_GAIN_T * pDeGain)
{
    AUD_DEV_INFO_T *alloc_dev;
    ADEC_MODULE_ID decoderModule = ADEC_MODULE_NOT_DEF;

    AUD_DEC_LOCK ();
    alloc_dev = AUDIO_RM_GetDeviceIndex (pDeGain->index, LX_AUD_DEV_TYPE_DEC, LX_AUD_DEV_OUT_NONE);
    if (!alloc_dev)
    {
        AUD_DEC_UNLOCK ();
        AUD_KDRV_DEBUG_TMP ("decoder index(%d) is invalid!!!\n", pDeGain->index);
        return RET_ERROR;
    }

    decoderModule = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_DECODER);
    if (decoderModule != ADEC_MODULE_NOT_DEF)
    {
        Ac4CmdSetDEGain setAc4DEGain;

        setAc4DEGain.de_gain = pDeGain->deGain;
        AUDIO_IMC_SendCmdParam (AC4_CMD_SET_DE_GAIN, decoderModule, sizeof (Ac4CmdSetDEGain),
            &setAc4DEGain);
    }
    AUD_DEC_UNLOCK ();

    return RET_OK;
}

SINT32 AUDIO_SetDecoderPresentGroupIndex (struct aud_decoder_info * info, UINT32 group_index)
{
    ADEC_MODULE_ID decoderModule = ADEC_MODULE_NOT_DEF;

    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    decoderModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_DECODER);
    if (decoderModule != ADEC_MODULE_NOT_DEF)
    {
        AC4CmdSetPresGroupIndex setAc4GroupIndex;

        setAc4GroupIndex.index = group_index;
        AUDIO_IMC_SendCmdParam (AC4_CMD_SET_PRESENTATION_GROUP_IDX, decoderModule,
            sizeof (AC4CmdSetPresGroupIndex), &setAc4GroupIndex);
    }
    info->presGroupIndex = group_index;
    AUD_DEC_UNLOCK ();

    return RET_OK;
}

SINT32 AUDIO_SetDecoderDialogEnhanceGain (struct aud_decoder_info * info, UINT32 deGain)
{
    ADEC_MODULE_ID decoderModule = ADEC_MODULE_NOT_DEF;

    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    noti ("deGain: %d\n", deGain);
    decoderModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_DECODER);
    if (decoderModule != ADEC_MODULE_NOT_DEF)
    {
        Ac4CmdSetDEGain setAc4DEGain;

        setAc4DEGain.de_gain = deGain;
        AUDIO_IMC_SendCmdParam (AC4_CMD_SET_DE_GAIN, decoderModule, sizeof (Ac4CmdSetDEGain),
            &setAc4DEGain);
    }
    AUD_DEC_UNLOCK ();

    return RET_OK;
}

/**
 * save media information for Decoder.
 * @see KDRV_AUDIO_IoctlDecoder
*/
SINT32 AUDIO_SaveDecMediaInfo (struct aud_decoder_info * info, LX_AUD_DEC_MEDIA_INFO_T * pMediaInfo)
{
    memcpy (&info->decMediaInfo, pMediaInfo, sizeof (LX_AUD_DEC_MEDIA_INFO_T));

    AUD_KDRV_PRINT ("Current State : %d.\n", info->decMediaInfo.currentState);

    return RET_OK;
}

int AUDIO_OpenDecoder (struct aud_decoder_info *info, UINT32 devIndex)
{
    AUD_DEV_INFO_T *alloc_dev;

    info ("index %d\n", devIndex);
    alloc_dev = AUDIO_RM_AllocDev (LX_AUD_DEV_TYPE_DEC, devIndex);
    if (!alloc_dev)
    {
        error ("cannot allocate dec %d\n", devIndex);
        return -EIO;
    }

    //Clears a all decoder information.
    memset (&info->decParam, 0, sizeof (LX_AUD_DECODER_PARAM_T));
    memset (&info->decParamExt, 0, sizeof (LX_AUD_DECODER_PARAM_EXT_T));
    memset (&info->decMode, 0, sizeof (LX_AUD_DECODER_MODE_T));
    memset (&info->decodedInfo, 0, sizeof (LX_AUD_DECODED_INFO_T));
    memset (&info->decodedStatus, 0, sizeof (LX_AUD_DECODED_STATUS_T));
    memset (&info->ui64Timestamp, 0, sizeof (UINT64) * CPB_AUI_INDEX_COUNT);

    info->ui32AllocDev = alloc_dev->dev;
    info->alloc_dev = alloc_dev;
    info->status = AUD_STATUS_NONE;
    info->bClosed = FALSE;
    info->bResetting = FALSE;
    info->decIsDecodable = FALSE;
    info->ui32ChannelNum = 0;
    info->bSpdifESAvail = FALSE;
    info->codecDetailType = LX_AUD_CODEC_DETAIL_NONE;
    info->decOutMode = LX_AUD_DECODER_OUT_LR;
    info->bFlushing = FALSE;

    // initialize decoder mode
    info->decMode.drc = LX_AUD_DECODER_DRC_LINE;
    info->decMode.downmix = LX_AUD_DECODER_DOWNMIX_LORO;
    info->decMode.aacBypass = LX_AUD_DECODER_AAC_BYPASS_OFF;
    info->decMode.tpTimerInterval = 0x2000;

    // initialize decoded information
    info->decodedInfo.samplingFreq = LX_AUD_SAMPLING_FREQ_NONE;
    info->decodedInfo.ui32BitPerSample = 0;
    info->decodedInfo.esInfo.adecFormat = LX_AUD_CODEC_UNKNOWN;
    info->decodedInfo.esInfo.audioMode = LX_AUD_DECODER_MODE_UNKNOWN;

    // to fix AAD decoder not working
    info->ui32SifInputError = 0;

    // initialize ad type for ac4
    info->adType = LX_AUD_AD_TYPE_VI;

    // initialize hdmi output data drop
    info->hdmiOutputDataDropOnOff = true;
    info->hdmiOutputDataDropPort = MOD_OUT_PORT (1);

    return 0;
}

/**
 * open handler for audio decoder device
 *
 */
SINT32 KDRV_AUDIO_OpenDecoder (struct inode * inode, struct file * filp)
{
    struct aud_decoder_info *info;
    info ("\n");

    filp->private_data = kcalloc (1, sizeof (struct aud_decoder_info), GFP_KERNEL);
    if (!filp->private_data)
    {
        error ("no mem\n");
        return -ENOMEM;
    }
    info = filp->private_data;

    /* add to list */
    AUD_DEC_LOCK ();
    list_add (&info->list, &info_list);
    AUD_DEC_UNLOCK ();

    return 0;
}

/**
 * close handler for audio decoder device
 *
 */
SINT32 KDRV_AUDIO_CloseDecoder (struct inode * inode, struct file * filp)
{
    SINT32 retVal = 0;
    struct aud_decoder_info *info = filp->private_data;

    if (info->alloc_dev)
    {
        info ("close decoder %x\n", info->alloc_dev->dev);

        if (info->status == AUD_STATUS_START)
        {
            retVal = AUDIO_StopDecoder (info);
            if (retVal != RET_OK)
                AUD_KDRV_PRINT ("AUDIO_StopDecoder() failed.\n");

            retVal = AUDIO_FlushDecoder (info);
            if (retVal != RET_OK)
                AUD_KDRV_PRINT ("AUDIO_FlushDecoder() failed.\n");
        }

        retVal = AUDIO_CloseDecoder (info);
        if (retVal != RET_OK)
            AUD_KDRV_PRINT ("AUDIO_CloseDecoder() failed or already closed.\n");
    }
    else
        info ("no decoder\n");

    /* remove from the list */
    AUD_DEC_LOCK ();
    if (info->alloc_dev)
    {
        AUDIO_RM_FreeDev (info->alloc_dev);
        info->alloc_dev = NULL;
    }

    list_del (&info->list);
    kfree (info);
    AUD_DEC_UNLOCK ();

    return retVal;
}

struct aud_decoder_info *kcontrol_decoder_open (int index)
{
    struct aud_decoder_info *decoder_info;
    decoder_info = kcalloc (1, sizeof (struct aud_decoder_info), GFP_KERNEL);

    if (!decoder_info)
    {
        AUD_KDRV_ERROR ("no mem\n");
        return NULL;
    }
    /* add to list */
    AUD_DEC_LOCK ();
    list_add (&decoder_info->list, &info_list);
    AUD_DEC_UNLOCK ();

    AUD_KDRV_INFO ("kcontrol_decoder_open\n");
    return decoder_info;
}

SINT32 kcontrol_decoder_close (struct aud_decoder_info * decoder_info)
{
    AUD_DEC_LOCK ();
    if (decoder_info->alloc_dev)
    {
        AUDIO_RM_FreeDev (decoder_info->alloc_dev);
        decoder_info->alloc_dev = NULL;
    }

    list_del (&decoder_info->list);
    kfree (decoder_info);
    AUD_DEC_UNLOCK ();

    AUD_KDRV_INFO ("kcontrol_decoder_close\n");
    return 0;
}

/**
 * Get Decoder ES Information.
 *
 * @see AUDIO_GetDecoderEsInfo()
 */
static SINT32 AUDIO_GetDecoderEsInfo (struct aud_decoder_info *info,
    LX_AUD_DECODER_GET_ES_INFO_T * pGetEsInfo)
{
    if (pGetEsInfo == NULL)
    {
        AUD_KDRV_ERROR ("AUDIO_GetDecoderEsInfo is NULL!!!\n");
        return RET_ERROR;
    }

    pGetEsInfo->acmod = info->acmod;

    return RET_OK;
}

/**
 * Get Events
 *
 */
static SINT32 AUDIO_SetDecoderEventMask (struct aud_decoder_info *info,
    LX_AUD_EVENT_MSG_T * pEventMask)
{
    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    mutex_lock (&info->alloc_dev->event_lock);

    info->alloc_dev->event_mask = *pEventMask;
    info->alloc_dev->event_msg = 0;

    mutex_unlock (&info->alloc_dev->event_lock);
    AUD_DEC_UNLOCK ();

    return RET_OK;
}

/**
 * Get Events
 *
 */
static SINT32 AUDIO_GetDecoderEventMsg (struct aud_decoder_info *info,
    LX_AUD_EVENT_MSG_T * pEventMsg)
{
    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    mutex_lock (&info->alloc_dev->event_lock);

    *pEventMsg = info->alloc_dev->event_msg;
    info->alloc_dev->event_msg = 0;

    mutex_unlock (&info->alloc_dev->event_lock);
    AUD_DEC_UNLOCK ();

    return RET_OK;
}

/**
 * Get MS12 Version
 *
 */
static SINT32 AUDIO_GetMS12Version (struct aud_decoder_info *info, UINT32 * pMs12Version)
{
    *pMs12Version = gKdrvAudMS12Ver;

    return RET_OK;
}

/**
 * Get Encoder status
 *
 */
static SINT32 AUDIO_IsOpenEncoder (struct aud_decoder_info *info, UINT32 * pIsOpenEncoder)
{
    AUD_DEV_INFO_T *pEncDevInfo = NULL;

    pEncDevInfo = AUDIO_RM_GetDevInfo (LX_AUD_DEV_ENC0);

    if (pEncDevInfo)
        *pIsOpenEncoder = TRUE;
    else
    {
        pEncDevInfo = AUDIO_RM_GetDevInfo (LX_AUD_DEV_ENC1);

        if (pEncDevInfo)
            *pIsOpenEncoder = TRUE;
        else
            *pIsOpenEncoder = FALSE;
    }

    return RET_OK;
}

static SINT32 AUDIO_SetDecoderBasetime (struct aud_decoder_info *info, UINT64 basetime)
{
    ADEC_MODULE_ID decoderModule = ADEC_MODULE_NOT_DEF;

    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    decoderModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_DECODER);
    if (decoderModule != ADEC_MODULE_NOT_DEF)
    {
        ImcCmdSetBasetime setBasetime;

        setBasetime.basetime = basetime;
        AUDIO_IMC_SendCmdParam (ADEC_CMD_SET_BASETIME, decoderModule,
            sizeof (ImcCmdSetBasetime), &setBasetime);
    }

    AUD_DEC_UNLOCK ();

    return RET_OK;
}

SINT32 AUDIO_SetDecoderGapInfo (struct aud_decoder_info * info, LX_AUD_GAP_INFO_T * pGapInfo)
{
    ADEC_MODULE_ID decoderModule = ADEC_MODULE_NOT_DEF;

    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    decoderModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_DECODER);
    if (decoderModule != ADEC_MODULE_NOT_DEF)
    {
        // Send IMC Command
        ImcCmdSetGapInfo setGapInfo;

        setGapInfo.start_pts = pGapInfo->start_pts;
        setGapInfo.end_pts = pGapInfo->end_pts;

        noti ("start_pts: %lld, end_pts: %lld\n", setGapInfo.start_pts, setGapInfo.end_pts);

        AUDIO_IMC_SendCmdParam (ADEC_CMD_SET_GAP_INFO, decoderModule, sizeof (ImcCmdSetGapInfo),
            &setGapInfo);
    }

    AUD_DEC_UNLOCK ();

    return RET_OK;
}

/**
 * Set default PRL. dialnorm.
 */
SINT32 AUDIO_SetDefaultPrl (struct aud_decoder_info * info, UINT32 default_prl)
{
    ADEC_MODULE_ID decoderModule = ADEC_MODULE_NOT_DEF;

    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    decoderModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_DECODER);

    if (decoderModule != ADEC_MODULE_NOT_DEF)
    {
        DdtCmdSetDefaultDialnorm setDefaultDialnorm = { };

        setDefaultDialnorm.dialnorm_value = default_prl * 4;    //calc dBFS value

        AUDIO_IMC_SendCmdParam (DDT_CMD_SET_DEFAULT_DIALNORM, decoderModule,
            sizeof (DdtCmdSetDefaultDialnorm), &setDefaultDialnorm);

        info ("default prl:%d (%d dBFS)\n", default_prl, setDefaultDialnorm.dialnorm_value);
    }
    info->default_prl = default_prl;
    AUD_DEC_UNLOCK ();

    return RET_OK;
}

/**
 * Set Dolby DRC Mode.
 */
SINT32 AUDIO_SetDolbyDrcMode (struct aud_decoder_info * info, UINT32 drc_mode)
{
    ADEC_MODULE_ID decoderModule = ADEC_MODULE_NOT_DEF;

    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    decoderModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_DECODER);

    if (decoderModule != ADEC_MODULE_NOT_DEF)
    {
        AUDIO_IMC_SetParam (decoderModule, "drc-mode=%d", drc_mode);
        info ("Dolby DRC Mode:%d \n", drc_mode);
    }
    info->dolby_drc_mode = drc_mode;
    AUD_DEC_UNLOCK ();

    return RET_OK;
}

union ioctl_args
{
    UINT32 isStartFlush;
    LX_AUD_DECODER_OUT_MODE_T decOutMode;
    LX_AUD_DECODER_FEED_T decFeedData;
    LX_AUD_DECODER_PARAM_T decParam;
    UINT32 dev_id;
    LX_AUD_DECODED_INFO_T decodedInfo;
    UINT32 isDecodable;
    LX_AUD_DECODER_MODE_T decMode;
    LX_AUD_DECODED_STATUS_T decodedStatus;
    LX_AUD_DEV_INDEX_CTX_T devIndexCtx;
    LX_AUD_DECODER_PARAM_EXT_T setParamExt;
    LX_AUD_DEC_MEDIA_INFO_T mediaInfo;
    LX_AUD_DECODER_UI_PARAM_T setUIParam;
    LX_AUD_DECODER_UI_PARAM_T getUIParam;
    LX_AUD_DECODER_GET_ES_INFO_T getEsInfo;
    LX_AUD_DEC_SET_LANG_CODE_T setLangCode;
    LX_AUD_DEC_SET_AD_TYPE_T setAdType;
    LX_AUD_DEC_SET_AD_ENABLE_T setAdEnable;
    LX_AUD_DEC_SET_PRIOR_AD_TYPE_T setPriorAdType;
    UINT32 groupIndex;
    UINT32 deGain;
    LX_AUD_EVENT_MSG_T eventMsg;
    UINT32 ms12Version;
    UINT32 isOpenEncoder;
    UINT64 basetime;
    LX_AUD_SAMPLING_FREQ_T setHdmiInputClock;
    LX_AUD_GAP_INFO_T gapInfo;
    UINT32 default_prl;
    UINT32 dolby_drc_mode;
};

static long do_ioctl (struct aud_decoder_info *info, unsigned int cmd, union ioctl_args *args,
    unsigned long arg)
{
    int ret = 0;

    trace ("cmd = %08x (cmd_idx=%d)\n", cmd, _IOC_NR (cmd));

    if (cmd == AUD_DEC_IOW_SET_INDEX_CTX || cmd == AUD_DEC_IOR_GET_INFO)
    {
        if (cmd == AUD_DEC_IOW_SET_INDEX_CTX && info->alloc_dev)
        {
            error ("already allocated device for AUD_DEC_IOW_SET_INDEX_CTX\n");
            return -EINVAL;
        }
    }
    else
    {
        /* we need info->info_dev */
        if (!info->alloc_dev)
        {
            error ("device is not allocated for %x command\n", cmd);
            return -EINVAL;
        }
    }

    switch (cmd)
    {
        case AUD_DEC_IO_START:
            ret = AUDIO_StartDecoder (info);
            break;

        case AUD_DEC_IO_STOP:
            ret = AUDIO_StopDecoder (info);
            break;

        case AUD_DEC_IOW_FLUSH:
            if (args->isStartFlush)
                info->bFlushing = TRUE;
            ret = AUDIO_FlushDecoder (info);
            if (!args->isStartFlush)
                info->bFlushing = FALSE;
            break;

        case AUD_DEC_IOW_SET_OUT_MODE:
            ret = AUDIO_SetDecoderOutMode (info, args->decOutMode);
            break;

        case AUD_DEC_IOW_FEED:
            ret = AUDIO_FeedDec (info, &args->decFeedData);
            break;

        case AUD_DEC_IOW_FEED_BLOCKING:
            ret = AUDIO_FeedDecBlocking (info, &args->decFeedData);
            break;

        case AUD_DEC_IOW_FEED_BYPASS:
            ret = AUDIO_FeedDec_Bypass (info, &args->decFeedData);
            break;

        case AUD_DEC_IOW_FEED_ASYNC:
            ret = AUDIO_FeedDec_Async (info, &args->decFeedData);
            break;

        case AUD_DEC_IOW_FEED_BYPASS_BLOCKING:
            ret = AUDIO_FeedDec_BypassBlocking (info, &args->decFeedData);
            break;

        case AUD_DEC_IOW_SET_PARAM:
            ret = AUDIO_SetDecoderParam (info, &args->decParam);
            break;

        case AUD_DEC_IOW_SET_PARAM_EXT:
            ret = AUDIO_SetDecoderParamExt (info, &args->setParamExt);
            break;

        case AUD_DEC_IOW_GET_KDRV_HANDLE:
            args->dev_id = info->alloc_dev->dev;
            break;

        case AUD_DEC_IOR_GET_INFO:
            args->decodedInfo = info->decodedInfo;

            // For force disable ATMOS Decoding Notification for Non-ATMOS Model.
            if (gbDisabledATMOSNoti == TRUE)
            {
                if (args->decodedInfo.esInfo.ac3ESInfo.ATMOS == 1)
                    args->decodedInfo.esInfo.ac3ESInfo.ATMOS = 0;

                AUD_KDRV_DEBUG ("ATMOS(%d), gbDisabledATMOSNoti(%d)\n",
                    args->decodedInfo.esInfo.ac3ESInfo.ATMOS, gbDisabledATMOSNoti);
            }
            break;

        case AUD_DEC_IOR_IS_DECODABLE:
            AUDIO_IsDecodable (info, &args->isDecodable);
            break;

        case AUD_DEC_IO_CLOSE_DEVICE:
            ret = AUDIO_CloseDecoder (info);
            break;

        case AUD_DEC_IOW_SET_MODE:
            ret = AUDIO_SetDecoderMode (info, &args->decMode);
            break;

        case AUD_DEC_IOR_GET_STATUS:
            AUDIO_GetDecodedStatus (info, &args->decodedStatus);
            break;

        case AUD_DEC_IOW_SET_INDEX_CTX:
            ret = AUDIO_OpenDecoder (info, args->devIndexCtx.ui32Index);
            if (ret < 0)
            {
                AUD_KDRV_ERROR ("AUDIO_OpenDecoder[%d] is not available \n",
                    args->devIndexCtx.ui32Index);
                return ret;
            }
            break;

        case AUD_DEC_IOW_SAVE_MEDIA_INFO:
            ret = AUDIO_SaveDecMediaInfo (info, &args->mediaInfo);
            break;

#ifdef SUPPORT_MPEGH_UI_PARAM
        case AUD_DEC_IOW_SET_UI_PARAM:
            ret = AUDIO_SetUIParam_MPEGH (info, &args->setUIParam);
            break;

        case AUD_DEC_IOR_GET_UI_PARAM:
            ret = AUDIO_GetUIParam_MPEGH (info, &args->getUIParam);
            break;
#endif

        case AUD_DEC_IOR_GET_ES_INFO:
            ret = AUDIO_GetDecoderEsInfo (info, &args->getEsInfo);
            break;

        case AUD_DEC_IOW_SET_FIRST_LANG_CODE:
            ret = AUDIO_SetDecoderPresentFirstLang (info, &args->setLangCode);
            break;

        case AUD_DEC_IOW_SET_SECOND_LANG_CODE:
            ret = AUDIO_SetDecoderPresentSecondLang (info, &args->setLangCode);
            break;

        case AUD_DEC_IOW_SET_AD_TYPE:
            ret = AUDIO_SetDecoderAdType (info, &args->setAdType);
            break;

        case AUD_DEC_IOW_SET_AD_ENABLE:
            ret = AUDIO_SetDecoderAdEnable (info, &args->setAdEnable);
            break;

        case AUD_DEC_IOW_SET_PRIOR_AD_TYPE:
            ret = AUDIO_SetDecoderPriorAdType (info, &args->setPriorAdType);
            break;

        case AUD_DEC_IOW_SET_PRESENT_GROUP_INDEX:
            ret = AUDIO_SetDecoderPresentGroupIndex (info, args->groupIndex);
            break;
        case AUD_DEC_IOW_SET_DIALOG_ENHANCE_GAIN:
            ret = AUDIO_SetDecoderDialogEnhanceGain (info, args->deGain);
            break;

        case AUD_DEC_IOW_SET_EVENT_MASK:
            ret = AUDIO_SetDecoderEventMask (info, &args->eventMsg);
            break;

        case AUD_DEC_IOR_GET_EVENT_MSG:
            ret = AUDIO_GetDecoderEventMsg (info, &args->eventMsg);
            break;

        case AUD_DEC_IOR_GET_MS12_VERSION:
            ret = AUDIO_GetMS12Version (info, &args->ms12Version);
            break;

        case AUD_DEC_IOR_IS_OPEN_ENCODER:
            ret = AUDIO_IsOpenEncoder (info, &args->isOpenEncoder);
            break;

        case AUD_DEC_IOW_SET_BASETIME:
            ret = AUDIO_SetDecoderBasetime (info, args->basetime);
            break;

        case AUD_DEC_IOW_SET_HDMI_INPUT_CLOCK:
            info->hdmiInputClock = args->setHdmiInputClock;
            debug ("hdmi input clock %d\n", info->hdmiInputClock);
            break;

        case AUD_DEC_IOW_SET_GAP_INFO:
            ret = AUDIO_SetDecoderGapInfo (info, &args->gapInfo);
            break;

        case AUD_DEC_IOW_SET_PRL:
            ret = AUDIO_SetDefaultPrl (info, args->default_prl);
            break;

        case AUD_DEC_IOW_SET_DOLBY_DRC_MODE:
            ret = AUDIO_SetDolbyDrcMode (info, args->dolby_drc_mode);
            break;

        default:
            /* redundant check but it seems more readable */
            error ("unknown ioctl. %x\n", cmd);
            ret = -ENOIOCTLCMD;
            break;
    }

    return ret;
}

/**
 * ioctl handler for audio decoder device.
 *
 *
 * note: if you have some critial data, you should protect them using semaphore or spin lock.
 */
long KDRV_AUDIO_IoctlDecoder (struct file *filp, unsigned int cmd, unsigned long arg)
{
    union ioctl_args args;
    struct aud_decoder_info *info = filp->private_data;
    int ret;

    /* copy input data from user layer */
    if (_IOC_DIR (cmd) & _IOC_WRITE)
    {
        ret = copy_from_user (&args, (void *) arg, _IOC_SIZE (cmd));
        if (ret)
        {
            error ("copy_from_user() failed. cmd %x, arg %lx\n", cmd, arg);
            return -EFAULT;
        }
    }

    ret = do_ioctl (info, cmd, &args, arg);

    if (ret >= 0 && _IOC_DIR (cmd) & _IOC_READ)
    {
        int r;

        r = copy_to_user ((void *) arg, &args, _IOC_SIZE (cmd));
        if (r)
        {
            error ("copy_from_user() failed. cmd %x, arg %lx\n", cmd, arg);
            return -EFAULT;
        }
    }

    return ret;
}

#ifdef CONFIG_COMPAT
long KDRV_AUDIO_CompatIoctlDecoder (struct file *filp, unsigned int cmd, unsigned long arg)
{
    long ret;

    switch (cmd)
    {
        case AUD_DEC_IOW_FEED:
        {
            LX_AUD_DECODER_FEED_T arg_buf;

            ret = copy_from_user (&arg_buf, (void __user *) arg, sizeof (LX_AUD_DECODER_FEED_T));
            if (ret)
            {
                return -EINVAL;
            }

            arg_buf.pBuffer = compat_ptr (arg_buf.compat_pBuffer);

            ret = copy_to_user ((void __user *) arg, &arg_buf, sizeof (LX_AUD_DECODER_FEED_T));
            if (ret)
            {
                return -EINVAL;
            }

            break;
        }
        case AUD_DEC_IOW_SET_PARAM:
        {
            LX_AUD_DECODER_PARAM_T arg_buf;

            ret = copy_from_user (&arg_buf, (void __user *) arg, sizeof (LX_AUD_DECODER_PARAM_T));
            if (ret)
            {
                return -EINVAL;
            }

            arg_buf.pDSIBuffer = compat_ptr (arg_buf.compat_pDSIBuffer);

            ret = copy_to_user ((void __user *) arg, &arg_buf, sizeof (LX_AUD_DECODER_PARAM_T));
            if (ret)
            {
                return -EINVAL;
            }

            break;
        }
        case AUD_DEC_IOW_SET_UI_PARAM:
        case AUD_DEC_IOR_GET_UI_PARAM:
        {
            LX_AUD_DECODER_UI_PARAM_T arg_buf;

            ret = copy_from_user (&arg_buf, (void __user *) arg,
                sizeof (LX_AUD_DECODER_UI_PARAM_T));
            if (ret)
            {
                return -EINVAL;
            }

            arg_buf.pParam = compat_ptr (arg_buf.compat_pParam);

            ret = copy_to_user ((void __user *) arg, &arg_buf, sizeof (LX_AUD_DECODER_UI_PARAM_T));
            if (ret)
            {
                return -EINVAL;
            }

            break;
        }

        default:
            break;
    }

    ret = KDRV_AUDIO_IoctlDecoder (filp, cmd, arg);

    return ret;
}
#endif

/**
 * Reset decoder device.
 *
 * @see		AUDIO_Restart().
 */
void KDRV_AUDIO_ResetDecoder (void)
{
    struct aud_decoder_info *info;

    list_for_each_entry (info, &info_list, list)
    {
        AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

        AUD_DEC_LOCK ();
        if (!alloc_dev)
        {
            AUD_DEC_UNLOCK ();
            AUD_KDRV_DEBUG ("allocDev\n");
            continue;
        }

        if (info->decParam.input != LX_AUD_INPUT_SYSTEM || g_AudKdrv.bSuspended == TRUE)
        {
            int j;
            int ret;

            info->bResetting = TRUE;

            _AUDIO_StopDecoder (info);
            _AUDIO_FlushDecoder (info);

            AUDIO_CM_DisconnectAllModules (alloc_dev);
            for (j = (alloc_dev->numMod - 1); j >= 0; j--)
            {
                ADEC_MODULE_ID modId = ADEC_MODULE_NOT_DEF;

                if (alloc_dev->pModInfo[j] != NULL)
                    modId = alloc_dev->pModInfo[j]->mod;

                if (modId == ADEC_MODULE_NOT_DEF)
                    continue;

                ret = AUDIO_RM_RemoveModule (alloc_dev, modId);
                if (ret < RET_OK)
                    continue;

                AUDIO_RM_FreeModule (modId);
            }
        }
        AUD_DEC_UNLOCK ();
        AUDIO_IMC_RemoveAllEvent (alloc_dev);
    }
}

/**
 * Reset decoder parameters.
 *
 * @see		AUDIO_Restart().
 */
void KDRV_AUDIO_ResetDecoderParam (void)
{
    struct aud_decoder_info *info;

    list_for_each_entry (info, &info_list, list)
    {
        AUD_DEC_LOCK ();
        if (!info->alloc_dev)
        {
            AUD_DEC_UNLOCK ();
            AUD_KDRV_DEBUG ("allocDev\n");
            continue;
        }

        if (info->decParam.input != LX_AUD_INPUT_SYSTEM || g_AudKdrv.bSuspended == TRUE)
        {
            LX_AUD_DECODER_PARAM_T *pDecInfoParam = NULL;

            pDecInfoParam = &(info->decParam);
            _AUDIO_SetDecoderMode (info, &(info->decMode));
            _AUDIO_SetDecoderParam (info, pDecInfoParam);
        }
        AUD_DEC_UNLOCK ();
        _AUDIO_RegisterDecoderEvent (info);
        if (info->decParam.input >= LX_AUD_INPUT_HDMI0
            && info->decParam.input <= LX_AUD_INPUT_HDMI3)
        {
            HdmiCmdSetDataDrop setHdmiDataDrop = { 0, };
            ADEC_MODULE_ID inputModule;

            inputModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_SOURCE);

            setHdmiDataDrop.data_drop = info->hdmiOutputDataDropOnOff;
            setHdmiDataDrop.output_port = info->hdmiOutputDataDropPort;
            AUDIO_IMC_SendCmdParam (HDMI_CMD_SET_DATA_DROP, inputModule,
                sizeof (HdmiCmdSetDataDrop), &setHdmiDataDrop);
        }
    }
}

/**
 * Restart decoder.
 *
 * @see		AUDIO_Restart().
 */
void KDRV_AUDIO_RestartDecoder (void)
{
    struct aud_decoder_info *info;

    list_for_each_entry (info, &info_list, list)
    {
        AUD_DEC_LOCK ();
        if (!info->alloc_dev)
        {
            AUD_DEC_UNLOCK ();
            AUD_KDRV_DEBUG ("allocDev\n");
            continue;
        }

        if (info->decParam.input != LX_AUD_INPUT_SYSTEM || g_AudKdrv.bSuspended == TRUE)
        {
            _AUDIO_StartDecoder (info);

            info->bResetting = FALSE;
        }
        AUD_DEC_UNLOCK ();
    }
}

/**
 * Get a decoder Information.
 */
struct aud_decoder_info *KDRV_AUDIO_GetDecoderInfo (AUD_DEV_INFO_T * alloc_dev)
{
    struct aud_decoder_info *info, *ret;

    ret = NULL;
    AUD_DEC_LOCK ();
    list_for_each_entry (info, &info_list, list)
    {
        if (info->alloc_dev && info->alloc_dev == alloc_dev)
        {
            ret = info;
            break;
        }
    }
    AUD_DEC_UNLOCK ();

    return ret;
}

/**
 * Get a decoder Information from decoder index.
 */
struct aud_decoder_info *KDRV_AUDIO_GetDecoderInfoIndex (int index)
{
    struct aud_decoder_info *info = NULL;

    AUD_DEC_LOCK ();
    list_for_each_entry (info, &info_list, list)
    {
        if (info->alloc_dev && info->alloc_dev->index == index)
        {
            AUD_DEC_UNLOCK ();
            return info;
        }
    }
    AUD_DEC_UNLOCK ();

    return NULL;
}

/**
 * Get a decoded Information for debug.
 */
SINT32 KDRV_AUDIO_GetDecodedInfo (LX_AUD_GET_DECODED_INFO_T * pDecodedInfo)
{
    struct aud_decoder_info *pDecInfo;

    pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (pDecodedInfo->ui32DecoderNum);
    if (pDecInfo == NULL)
    {
        //error ("no decoder instance for %d\n", pDecodedInfo->ui32DecoderNum);
        return -EINVAL;
    }

    //Copy a decoded info. from global saved value from decoder callback info.
    pDecodedInfo->codecType = pDecInfo->decodedInfo.codecType;
    pDecodedInfo->samplingFreq = pDecInfo->decodedInfo.samplingFreq;
    pDecodedInfo->ui32AvgBitRate = pDecInfo->decodedInfo.ui32AvgBitRate;
    pDecodedInfo->ui32NumOfChannel = pDecInfo->decodedInfo.ui32NumOfChannel;
    pDecodedInfo->ui32BitPerSample = pDecInfo->decodedInfo.ui32BitPerSample;

    //Copy a decoder info. from global saved value.
    pDecodedInfo->ui32AllocDev = pDecInfo->ui32AllocDev;
    pDecodedInfo->input = pDecInfo->decParam.input;
    pDecodedInfo->ui32IsDecodable = pDecInfo->decIsDecodable;
    pDecodedInfo->ui32ChannelNum = pDecInfo->ui32ChannelNum;
    pDecodedInfo->bSpdifESAvail = pDecInfo->bSpdifESAvail;
    pDecodedInfo->codecDetailType = pDecInfo->codecDetailType;

    // For force disable ATMOS Decoding Notification for Non-ATMOS Model.
    if (gbDisabledATMOSNoti == TRUE)
    {
        if ((pDecodedInfo->codecType == LX_AUD_CODEC_AC3)
            && (pDecodedInfo->codecDetailType == LX_AUD_CODEC_DETAIL_ATMOS))
            pDecodedInfo->codecDetailType = LX_AUD_CODEC_DETAIL_EAC3;
        else if ((pDecodedInfo->codecType == LX_AUD_CODEC_AC4)
            && (pDecodedInfo->codecDetailType == LX_AUD_CODEC_DETAIL_ATMOS))
            pDecodedInfo->codecDetailType = LX_AUD_CODEC_DETAIL_AC4;
        else if ((pDecodedInfo->codecType == LX_AUD_CODEC_MAT)
            && (pDecodedInfo->codecDetailType == LX_AUD_CODEC_DETAIL_MAT_ATMOS))
            pDecodedInfo->codecDetailType = LX_AUD_CODEC_DETAIL_MAT;
        else if ((pDecodedInfo->codecType == LX_AUD_CODEC_MAT)
            && (pDecodedInfo->codecDetailType == LX_AUD_CODEC_DETAIL_TRUE_HD_ATMOS))
            pDecodedInfo->codecDetailType = LX_AUD_CODEC_DETAIL_TRUE_HD;

        AUD_KDRV_DEBUG ("codecDetailType(%d), gbDisabledATMOSNoti(%d)\n",
            pDecodedInfo->codecDetailType, gbDisabledATMOSNoti);
    }

    return RET_OK;
}


#ifdef USE_DESTROY_DECLIB
/**
 * Set if use reformatter or not for debug.
 *
 * @see	AUDIO_SetUseReformatter().
 */
void KDRV_AUDIO_DestroyDecLib (void)
{
    struct aud_decoder_info *pDecInfo0, *pDecInfo1;
    SINT32 retVal0, retVal1;

    pDecInfo0 = KDRV_AUDIO_GetDecoderInfoIndex (0);
    pDecInfo1 = KDRV_AUDIO_GetDecoderInfoIndex (1);

    if (pDecInfo0 == NULL || pDecInfo1 == NULL)
        return;

    if (((pDecInfo0->decParam.codecType == LX_AUD_CODEC_AC3) &&
            (pDecInfo1->decParam.codecType == LX_AUD_CODEC_AC3)) ||
        ((pDecInfo0->decParam.codecType == LX_AUD_CODEC_AAC)
            && (pDecInfo1->decParam.codecType == LX_AUD_CODEC_AAC)))
    {
        AUD_DEC_LOCK ();
        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, ADEC_MODULE_DEC_0);
        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, ADEC_MODULE_DEC_1);
        if (pDecInfo0->decParam.codecType == LX_AUD_CODEC_AAC)
        {
            AUDIO_IMC_SendCmd (DDT_CMD_DESTROY_LIB, ADEC_MODULE_DEC_0);
            AUDIO_IMC_SendCmd (DDT_CMD_DESTROY_LIB, ADEC_MODULE_DEC_1);
        }
        else
        {
            AUDIO_IMC_SendCmd (DDC_CMD_DESTROY_LIB, ADEC_MODULE_DEC_0);
            AUDIO_IMC_SendCmd (DDC_CMD_DESTROY_LIB, ADEC_MODULE_DEC_1);
        }

        AUD_KDRV_PRINT ("DestroyDecLib : Dec0 Codec(%d), Dec1 Codec(%d).\n",
            pDecInfo0->decParam.codecType, pDecInfo1->decParam.codecType);
        AUD_DEC_UNLOCK ();
    }


    return;
}
#endif

/**
 * Get Decoder SPDIF Bypass Mode.
 *
 * @see _AUDIO_SetDecoderParam_Codec_AC3()
 */
BOOLEAN KDRV_AUDIO_GetDecoderSpdifBypass (UINT32 index)
{
    BOOLEAN bOnOff = OFF;
    struct aud_decoder_info *pDecInfo;

    pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (index);
    if (pDecInfo == NULL)
    {
        error ("no dec info for %d\n", index);
        return OFF;
    }

    if (pDecInfo->decParamExt.codecType == LX_AUD_CODEC_AC3)
        bOnOff = pDecInfo->decParamExt.param[0];
    else
        bOnOff = OFF;

    return bOnOff;
}

unsigned int KDRV_AUDIO_PollDecoder (struct file *filp, struct poll_table_struct *pt)
{
    struct aud_decoder_info *info = filp->private_data;
    unsigned int ret = 0;
    ADEC_BUF_T *buf;
    struct aud_buf_cfg *buf_cfg;

    AUD_DEC_LOCK ();
    if (!info->alloc_dev)
    {
        AUD_DEC_UNLOCK ();
        error ("no dev\n");
        return POLLERR;
    }

    /* poll event */
    poll_wait (filp, &info->alloc_dev->event_wq, pt);
    if (info->alloc_dev->event_msg)
        ret |= POLLIN | POLLRDNORM;

    /* poll buffer */
    poll_wait (filp, &info->alloc_dev->buf_wq, pt);
    buf = AUDIO_SearchBufferMonitor (info->alloc_dev, TRUE);
    if (buf)
    {
        trace ("buf %p\n", buf);
        buf_cfg = buf->parent;
    }
    else
    {
        error ("no buffer for %s\n", info->alloc_dev->name);
        buf_cfg = NULL;
    }

    if (buf_cfg)
    {
        unsigned int free_au;

        free_au = buf->get_max_au (buf) - buf->get_au_cnt (buf);
        if (free_au > 1)
            ret |= POLLOUT | POLLWRNORM;
        trace ("au %d/%d, ret 0x%x\n", buf->get_au_cnt (buf), buf->get_max_au (buf), ret);
    }
    else
        error ("no monitor buffer cfg for %s\n", info->alloc_dev->name);

    AUD_DEC_UNLOCK ();
    return ret;
}

int KDRV_AUDIO_DecoderInit (void)
{
    return 0;
}

#ifdef SUPPORT_MPEGH_UI_PARAM
SINT32 KDRV_AUDIO_SetUIParam_MPEGH (UINT32 index, LX_AUD_DECODER_UI_PARAM_T * pUIParam)
{
    UINT32 ret = RET_OK;
    struct aud_decoder_info *info;

    info = KDRV_AUDIO_GetDecoderInfoIndex (index);
    if (info == NULL)
    {
        AUD_KDRV_ERROR ("no dec info for %d\n", index);
        return RET_ERROR;
    }

    ret = AUDIO_SetUIParam_MPEGH (info, pUIParam);

    return RET_OK;
}

SINT32 KDRV_AUDIO_GetUIParam_MPEGH (UINT32 index, LX_AUD_DECODER_UI_PARAM_T * pUIParam)
{
    UINT32 ret = RET_OK;
    struct aud_decoder_info *info;

    info = KDRV_AUDIO_GetDecoderInfoIndex (index);
    if (info == NULL)
    {
        AUD_KDRV_ERROR ("no dec info for %d\n", index);
        return RET_ERROR;
    }

    ret = AUDIO_GetUIParam_MPEGH (info, pUIParam);

    return ret;
}

SINT32 KDRV_AUDIO_BufferInitDec (struct aud_decoder_info * info)
{
    ADEC_BUF_T *pWriterStruct = NULL;

    pWriterStruct = AUDIO_SearchBufferWriter (info->alloc_dev, TRUE);
    if (pWriterStruct == NULL)
    {
        AUD_KDRV_ERROR ("Feed : pWriterStruct is NULL !!!\n");
        return RET_ERROR;
    }

    //buffer init : buffer is not flushed if repeat is set previously.
    pWriterStruct->init (pWriterStruct);

    return RET_OK;
}

SINT32 AUDIO_DecSetUpdatedWork (struct aud_decoder_info * info, struct work_struct * work)
{
    ADEC_BUF_T *pWriterStruct;
    struct aud_buf_cfg *buf_cfg;

    pWriterStruct = AUDIO_SearchBufferWriter (info->alloc_dev, TRUE);
    if (pWriterStruct == NULL)
    {
        error ("no pWriterStruct\n");
        return -EIO;
    }

    buf_cfg = pWriterStruct->parent;
    buf_cfg->updated_work = work;

    return 0;
}

#endif

SINT32 KDRV_AUDIO_SetInputClockSrc (UINT32 index, BOOLEAN useWallClock)
{
    struct aud_decoder_info *info;
    ADEC_MODULE_ID inputModule;

    info = KDRV_AUDIO_GetDecoderInfoIndex (index);
    if (info == NULL)
    {
        AUD_KDRV_ERROR ("no dec info for %d\n", index);
        return RET_ERROR;
    }

    inputModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_SOURCE);

    if (useWallClock)
    {
        info->decParam.useWallClock = TRUE;
    }

    _AUDIO_SetClockSource (info, &(info->decParam), inputModule);

    info ("index %d\n", index);

    return RET_OK;
}

LX_AUD_CODEC_T KDRV_AUDIO_ConvertCodecType (ADEC_MEDIA_TYPE mediaType)
{
    return _AUDIO_ConvertCodecType (mediaType);
}

ADEC_MEDIA_TYPE KDRV_AUDIO_ConvertMediaType (LX_AUD_CODEC_T codecType)
{
    return _AUDIO_ConvertMediaType (codecType);
}

void AUDIO_SetTPOutputDataDrop (struct aud_decoder_info *info, BOOLEAN on_off)
{
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    if ((info->decParam.input == LX_AUD_INPUT_TP0) || (info->decParam.input == LX_AUD_INPUT_TP1))
    {
        ADEC_MODULE_ID module_id = ADEC_MODULE_NOT_DEF;

        module_id = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_SOURCE);

        if (module_id != ADEC_MODULE_NOT_DEF)
        {
            TpCmdDataDrop param = { };
            param.drop = on_off;

            AUDIO_IMC_SendCmdParam (TP_CMD_DATA_DROP, module_id, sizeof (TpCmdDataDrop), &param);

            if (on_off == FALSE)
            {
                AUD_MOD_INFO_T *mod_info = NULL;
                AUD_STATUS_T prev_status = AUD_STATUS_NONE;

                mod_info = AUDIO_RM_GetModuleInfo (module_id);
                if (mod_info != NULL)
                    prev_status = mod_info->status;

                if (prev_status == AUD_STATUS_START)
                {
                    AUDIO_IMC_SendCmd (ADEC_CMD_STOP, module_id);
                    AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, module_id);
                    AUDIO_IMC_SendCmd (ADEC_CMD_START, module_id);
                }
            }

        }
    }
}

void KDRV_AUDIO_SetHDMIOutputDataDrop (UINT32 index, BOOLEAN bOnOff, int outputPort)
{
    struct aud_decoder_info *info;
    ADEC_MODULE_ID inputModule;
    HdmiCmdSetDataDrop setHdmiDataDrop = { 0, };

    info = KDRV_AUDIO_GetDecoderInfoIndex (index);
    if (info)
    {
        if (info->hdmiOutputDataDropOnOff != bOnOff || info->hdmiOutputDataDropPort != outputPort)
        {
            AUD_MOD_INFO_T *mod_info = NULL;
            AUD_STATUS_T prev_status = AUD_STATUS_NONE;

            inputModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_SOURCE);
            mod_info = AUDIO_RM_GetModuleInfo (inputModule);
            if (mod_info != NULL)
                prev_status = mod_info->status;

            setHdmiDataDrop.data_drop = bOnOff;
            setHdmiDataDrop.output_port = outputPort;
            AUDIO_IMC_SendCmdParam (HDMI_CMD_SET_DATA_DROP, inputModule,
                sizeof (HdmiCmdSetDataDrop), &setHdmiDataDrop);

            if (prev_status == AUD_STATUS_START)
            {
                AUDIO_IMC_SendCmd (ADEC_CMD_STOP, inputModule);
                AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, inputModule);
                AUDIO_IMC_SendCmd (ADEC_CMD_START, inputModule);
            }

            info->hdmiOutputDataDropOnOff = bOnOff;
            info->hdmiOutputDataDropPort = outputPort;

            noti ("dropOnOff : %d, outputPort : %d\n", bOnOff, outputPort);
        }
    }

    return;
}

extern void _AUDIO_SetDolbyDecoderParam (struct aud_decoder_info *pDecInfo);
void KDRV_AUDIO_SetDolbyDecoderParam (void)
{
    struct aud_decoder_info *info = NULL;

    AUD_DEC_LOCK ();
    list_for_each_entry (info, &info_list, list)
    {
        _AUDIO_SetDolbyDecoderParam (info);
    }
    AUD_DEC_UNLOCK ();
}

void AUDIO_SetDecoderAssociateAudioVolume (struct aud_decoder_info *info, int mix_balance)
{
    ADEC_MODULE_ID decoderModule = ADEC_MODULE_NOT_DEF;

    AUD_DEC_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_DEC_UNLOCK ();
        return RET_OK;
    }

    decoderModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_DECODER);
    if (decoderModule != ADEC_MODULE_NOT_DEF)
    {
        AC4CmdSetUserBalMixing setParam;

        setParam.mix_ratio = mix_balance;
        AUDIO_IMC_SendCmdParam (AC4_CMD_SET_USER_BALANCE_FOR_MAIN_ASSO_MIXING, decoderModule,
            sizeof (AC4CmdSetUserBalMixing), &setParam);
    }
    AUD_DEC_UNLOCK ();

    return RET_OK;
}

void AUDIO_GetInputOverflowCount (int index, unsigned int *pOverflowCount)
{
    SINT32 ret = RET_OK;
    struct aud_decoder_info *info;
    ADEC_MODULE_ID inputModule;

    AUD_DEC_LOCK ();

    if (pOverflowCount == NULL)
    {
        error ("pOverflowCount is NULL !!!\n");
        AUD_DEC_UNLOCK ();
        return;
    }

    AUD_DEC_UNLOCK ();
    info = KDRV_AUDIO_GetDecoderInfoIndex (index);
    AUD_DEC_LOCK ();
    if (info == NULL)
    {
        error ("no dev(index = %d)\n", index);
        AUD_DEC_UNLOCK ();
        return;
    }

    if (info->decParam.input == LX_AUD_INPUT_SYSTEM)
        *pOverflowCount = info->overflowCount;
    else
    {
        inputModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_SOURCE);
        if (inputModule != ADEC_MODULE_NOT_DEF)
        {
            ret = AUDIO_IMC_GetProperty (inputModule, "overflow-count", pOverflowCount);
            if (ret < 0)
                error ("error in getParam from input module(%d)\n", inputModule);
        }
        else
            error ("no module(index = %d, module = %d)\n", index, inputModule);
    }

    AUD_DEC_UNLOCK ();
    return;
}

/** @} */
