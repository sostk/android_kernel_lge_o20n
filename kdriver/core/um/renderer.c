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

#include <linux/spinlock.h>
#include <linux/poll.h>

#include "base_drv.h"
#include "audio_cfg.h"
#include "audio_drv.h"
#include "hal.h"

#include "buffer/adec_buf.h"
#include "buffer/adec_buf_helper.h"

#include "audio_imc_func.h"
#include "debug.h"
#include "manager.h"
#include "decoder.h"
#include "renderer.h"
#include "master.h"
#include "renderer_param.h"

#include "log.h"

logm_define (aud_render, log_level_noti);
#define ren_trace(fmt,args...)	logm_trace(aud_render,fmt,##args)
#define ren_debug(fmt,args...)	logm_debug(aud_render,fmt,##args)
#define ren_info(fmt,args...)	logm_info(aud_render,fmt,##args)
#define ren_noti(fmt,args...)	logm_noti(aud_render,fmt,##args)
#define ren_error(fmt,args...)	logm_error(aud_render,fmt,##args)
#define ren_error_gap(gap,fmt,args...)  ({   \
        static unsigned long long last_printed; \
        static unsigned int ignored; \
        unsigned long long current_ms = 0; \
        struct timeval current_tv; \
        do_gettimeofday (&current_tv); \
        current_ms = current_tv.tv_sec * 1000000UL + current_tv.tv_usec / 1000UL; \
        if (current_ms > (last_printed + gap)) { \
            logm_error(aud_render,"(ignored:%3d) "fmt, ignored, ##args); \
            last_printed = current_ms; \
            ignored = 0; \
        } else { \
            ignored++; \
        } \
    }) \

#define COUNT_MIN_CHECK_START		1
#define COUNT_MAX_CHECK_START		3

static LIST_HEAD (info_list);

extern AUD_MASTER_INFO_T _gMasterInfo;

extern ADEC_LIPSYNC_REG_T *g_pADEC_LipsyncReg;  //ADEC H/W Reg. for Lip Sync Control with VDEC H/W Reg.
extern AUD_RENDER_INPUT_CTRL_T _gInputCtrlInfo[NUM_OF_INPUTCTRL];
extern LX_AUD_KDRV_T g_AudKdrv;

UINT32 _gRenderCheckStartCount[DEV_REN_NUM] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

DEFINE_MUTEX (_renderer_lock);
#define AUD_REN_LOCK()			mutex_lock(&_renderer_lock)
#define AUD_REN_UNLOCK()		mutex_unlock(&_renderer_lock)

// Render Feed dump
extern struct mutex _gFeedDumpSema;
extern LX_AUD_FEED_DUMP_PARAMS_T gFeedDumpParams;
extern bool gbUseNewModule;

#ifdef CONNECT_PCMCVT_MIXER0
extern ADEC_MODULE_ID gModPcmcvtDAP;
#endif

// should not use spin lock in AUDIO_FeedRen, AUDIO_GetRenderedStatus.
// These functions use copy_from_user or copy_to_user.
// Because these functions conditionally go to sleep.

extern ADEC_BUF_T *_AUDIO_GetRendererWriteStructure (AUD_RENDER_INFO_T * pRenInfo,
    AUD_DEV_INFO_T * alloc_dev);
extern SINT32 _AUDIO_ConnectRenderer_Master (AUD_RENDER_INFO_T * pRenInfo,
    AUD_DEV_INFO_T * pRenDevInfo, AUD_DEV_INFO_T * connect_dev);
extern SINT32 _AUDIO_DisconnectRenderer_Master (AUD_RENDER_INFO_T * pRenInfo,
    AUD_DEV_INFO_T * alloc_dev, AUD_DEV_INFO_T * connect_dev);
extern SINT32 _AUDIO_ConnectRenderer (struct aud_renderer_info *info, AUD_DEV_INFO_T * connect_dev);
extern SINT32 AUDIO_ConnectRenderer (struct aud_renderer_info *info, AUD_DEV_INFO_T * connect_dev);
extern SINT32 _AUDIO_DisconnectRenderer (struct aud_renderer_info *info,
    AUD_DEV_INFO_T * connect_dev);
extern SINT32 AUDIO_DisconnectRenderer (struct aud_renderer_info *info,
    AUD_DEV_INFO_T * connect_dev);
extern SINT32 AUDIO_AutoConnectRenderer (struct aud_renderer_info *info);
extern SINT32 AUDIO_AutoDisconnectRenderer (struct aud_renderer_info *info);
extern ADEC_BUF_T *_AUDIO_GetRendererMonitorStructure (AUD_RENDER_INFO_T * pRenInfo,
    AUD_DEV_INFO_T * alloc_dev);
extern SINT32 AUDIO_RenDelayCb (void *_param, int _paramLen, void *_cbParam);
extern SINT32 AUDIO_RenBasetimeCb (void *_param, SINT32 _paramLen, void *_cbParam);
extern SINT32 AUDIO_RenMixerUnderflowCb (void *_param, SINT32 _paramLen, void *_cbParam);
extern void AUDIO_RegisterRenderEvent (AUD_RENDER_INFO_T * pRenInfo);

SINT32 _AUDIO_StartRenderer (struct aud_renderer_info *info)
{
    SINT32 retVal = RET_OK;

    LX_AUD_RENDER_PARAM_T *pRenParam = NULL;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    ADEC_MODULE_ID allocMod_SRC = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_SOLA = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
#ifdef CONNECT_PCMCVT_MIXER0
    LX_AUD_RENDER_RTS_PARAM_T *pRtsParam = NULL;
#endif

    pRenParam = &(info->renderParam);

    info->bStartCalled = TRUE;

    if (pRenParam->samplingFreq == LX_AUD_SAMPLING_FREQ_NONE)
    {
        AUD_KDRV_PRINT ("Sampling Frequency is not available.[%d]\n", alloc_dev->dev);
        return RET_OK;
    }
#ifndef MS12_RESTART_MIXER_RENDERER
    if (!gbUseNewModule)
    {
        // Start PCM Renderering
        if ((alloc_dev->index == _gMasterInfo.mainAudioIndex) && (info->status != AUD_STATUS_STOP))
        {
            KDRV_AUDIO_StopPcmRendering ();
            KDRV_AUDIO_FlushPcmRendering ();
            KDRV_AUDIO_StartPcmRendering ();
        }
    }
#endif
    // Start Input Control
    allocMod_INPUTCTRL = AUDIO_StartRenderer_InputCtrl (info, alloc_dev);
    if (allocMod_INPUTCTRL != ADEC_MODULE_NOT_DEF)
    {
        if (gbUseNewModule && AUDIO_RM_GetModuleCore (allocMod_INPUTCTRL) == ADEC_CORE_DSP0)
            AUDIO_IMC_SetParam (allocMod_INPUTCTRL, "block-module=false");
    }

    // Start SOLA
    if (pRenParam->bSetTrickMode == TRUE)
    {
        allocMod_SOLA = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_SOLA);
        if (allocMod_SOLA != ADEC_MODULE_NOT_DEF)
        {
            if ((info->status == AUD_STATUS_NONE) || (info->status == AUD_STATUS_FLUSH))
                AUDIO_IMC_SendCmd (ADEC_CMD_INIT, allocMod_SOLA);

            AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_SOLA);
        }
    }

    // Start SRC
    allocMod_SRC = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_PCMCVT);
    if (allocMod_SRC != ADEC_MODULE_NOT_DEF)
    {
        if ((pRenParam->input >= LX_AUD_INPUT_HDMI0) && (pRenParam->input <= LX_AUD_INPUT_HDMI3))
        {
            PcmcvtCmdSetOutFs setOutFs;

            setOutFs.OutFs = 48000;     // Init PCMCVT outFs after HDMI ES Discontinuity Error.
            AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_OUT_FS, allocMod_SRC, sizeof (PcmcvtCmdSetOutFs),
                &setOutFs);
        }

        if ((info->status == AUD_STATUS_NONE) || (info->status == AUD_STATUS_FLUSH))
            AUDIO_IMC_SendCmd (ADEC_CMD_INIT, allocMod_SRC);

        AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_SRC);
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, allocMod_SRC);
    }

    // set RTS mode
    if (info->rtsParam.bRTSOnOff == TRUE)
        AUDIO_StartRenderer_SetRTSMode (info, alloc_dev);

    // set nodelay mode
    if (pRenParam->lipsyncType == LX_AUD_RENDER_LIPSYNC_PCM)
        AUDIO_StartRenderer_NoDelay (info, alloc_dev);

#ifndef SUPPORT_DTO_SPEAKER
    // Start CTRLSRC
    AUDIO_IMC_Command (alloc_dev, ADEC_CMD_START, ADEC_MOD_TYPE_CTRLSRC);
#endif

#ifdef CONNECT_PCMCVT_MIXER0
    pRtsParam = &(info->rtsParam);
    if ((_AUDIO_IsMS12Codec (info->decCodecType) == TRUE) && (pRenParam->bSetTrickMode != TRUE)
        && (pRtsParam->bRTSOnOff != TRUE) && (_AUDIO_IsBlueToothOnOff (info) != TRUE)
        && (_AUDIO_IsDecDownmixOnOff (info) != TRUE) && ((pRenParam->input >= LX_AUD_INPUT_HDMI0)
            && (pRenParam->input <= LX_AUD_INPUT_HDMI3)))
    {
        AUD_MASTER_INFO_T *pMasterInfo = KDRV_AUDIO_GetMasterInfo ();

        if (pMasterInfo->outCtrlMod[LX_AUD_MASTER_OUTPUT_SPEAKER].ui32UseDAP == TRUE)
        {
            AUDIO_IMC_SendCmd (ADEC_CMD_START, ADEC_MODULE_CTRLSRC_DAP);
            info->bStartedCtrlSrcDAP = TRUE;
        }
    }
#endif

#ifdef SUPPORT_DTO_SPEAKER
    KDRV_AUDIO_SetInputClockSrc (alloc_dev->index,
        info->renderClockType == LX_AUD_RENDER_CLK_TYPE_GSTC_1);
#endif

    // Start BYPASS (ALSA)
    if (info->free_on_close && gbUseNewModule)
        AUDIO_IMC_Command (alloc_dev, ADEC_CMD_START, ADEC_MOD_TYPE_BYPASS);

    info->status = AUD_STATUS_START;

    _AUDIO_EnableMSMixer (info, TRUE);

    AUD_KDRV_PRINT ("renIndex\n");

    return retVal;
}

SINT32 _AUDIO_StopRenderer (struct aud_renderer_info * info)
{
    SINT32 retVal = RET_OK;
    LX_AUD_RENDER_PARAM_T *pRenParam = NULL;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;
    ADEC_MODULE_ID allocMod_SRC = ADEC_MODULE_NOT_DEF;

    pRenParam = &(info->renderParam);

    allocMod_SRC = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_PCMCVT);

    if (allocMod_SRC != ADEC_MODULE_NOT_DEF && info->status == AUD_STATUS_NONE)
        AUDIO_IMC_SendCmd (ADEC_CMD_INIT, allocMod_SRC);

    // Stop BYPASS (ALSA)
    if (info->free_on_close && gbUseNewModule)
        AUDIO_IMC_Command (alloc_dev, ADEC_CMD_STOP, ADEC_MOD_TYPE_BYPASS);

    if (gbUseNewModule)
    {
        ADEC_MODULE_ID allocMod_INPUTCTRL = AUDIO_RM_FindModuleType (alloc_dev,
            ADEC_MOD_TYPE_INPUTCTRL);

        if (allocMod_INPUTCTRL != ADEC_MODULE_NOT_DEF &&
            AUDIO_RM_GetModuleCore (allocMod_INPUTCTRL) == ADEC_CORE_DSP0)
            AUDIO_IMC_SetParam (allocMod_INPUTCTRL, "block-module=true");
    }

    // Stop SRC
    AUDIO_IMC_Command (alloc_dev, ADEC_CMD_STOP, ADEC_MOD_TYPE_PCMCVT);

    // Stop SOLA
    if (pRenParam->bSetTrickMode == TRUE)
        AUDIO_IMC_Command (alloc_dev, ADEC_CMD_STOP, ADEC_MOD_TYPE_SOLA);

    // Stop Input Control
    AUDIO_IMC_Command (alloc_dev, ADEC_CMD_STOP, ADEC_MOD_TYPE_INPUTCTRL);

    if (info->rtsParam.bRTSOnOff == TRUE)
        AUDIO_IMC_Command (alloc_dev, ADEC_CMD_STOP, ADEC_MOD_TYPE_RTS);

#ifndef SUPPORT_DTO_SPEAKER
    // Stop CTRLSRC
    AUDIO_IMC_Command (alloc_dev, ADEC_CMD_STOP, ADEC_MOD_TYPE_CTRLSRC);
#endif

    if (pRenParam->lipsyncType == LX_AUD_RENDER_LIPSYNC_PCM)
        retVal = AUDIO_StopRenderer_ClearLipsyncRegister (info, alloc_dev);

#ifdef CONNECT_PCMCVT_MIXER0
    if (info->bStartedCtrlSrcDAP == TRUE)
    {
        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, ADEC_MODULE_CTRLSRC_DAP);
        info->bStartedCtrlSrcDAP = FALSE;
    }
#endif

    _AUDIO_EnableMSMixer (info, FALSE);

    info->status = AUD_STATUS_STOP;
    info->bStartCalled = FALSE;
    info->bPresentStart = FALSE;

    AUD_KDRV_PRINT ("renIndex\n");

    return retVal;
}

SINT32 _AUDIO_FlushRenderer (struct aud_renderer_info * info)
{
    SINT32 retVal = RET_OK;
    LX_AUD_RENDER_PARAM_T *pRenParam = NULL;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    ADEC_MODULE_ID allocMod_SRC = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_SOLA = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;

    pRenParam = &(info->renderParam);

    // Flush SRC
    allocMod_SRC = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_PCMCVT);
    if (allocMod_SRC != ADEC_MODULE_NOT_DEF)
    {
        AUD_MOD_INFO_T *mod_info = AUDIO_RM_GetModuleInfo (allocMod_SRC);
        AUD_STATUS_T prev_status = AUD_STATUS_NONE;

        if (mod_info != NULL)
            prev_status = mod_info->status;

        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, allocMod_SRC);
        AUDIO_IMC_Command (alloc_dev, ADEC_CMD_FLUSH, ADEC_MOD_TYPE_PCMCVT);
        if (prev_status == AUD_STATUS_START)
            AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_SRC);
    }

    // Flush SOLA
    allocMod_SOLA = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_SOLA);
    if (allocMod_SOLA != ADEC_MODULE_NOT_DEF)
    {
        AUD_MOD_INFO_T *mod_info = AUDIO_RM_GetModuleInfo (allocMod_SOLA);
        AUD_STATUS_T prev_status = AUD_STATUS_NONE;

        if (mod_info != NULL)
            prev_status = mod_info->status;

        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, allocMod_SOLA);
        AUDIO_IMC_Command (alloc_dev, ADEC_CMD_FLUSH, ADEC_MOD_TYPE_SOLA);
        if (prev_status == AUD_STATUS_START)
            AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_SOLA);
    }

    // Flush INPUTCTRL
    allocMod_INPUTCTRL = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
    if (allocMod_INPUTCTRL != ADEC_MODULE_NOT_DEF)
    {
        AUD_MOD_INFO_T *mod_info = AUDIO_RM_GetModuleInfo (allocMod_INPUTCTRL);
        AUD_STATUS_T prev_status = AUD_STATUS_NONE;

        if (mod_info != NULL)
            prev_status = mod_info->status;

        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, allocMod_INPUTCTRL);
        AUDIO_IMC_Command (alloc_dev, ADEC_CMD_FLUSH, ADEC_MOD_TYPE_INPUTCTRL);
        if (prev_status == AUD_STATUS_START)
            AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_INPUTCTRL);
    }

    info->status = AUD_STATUS_FLUSH;

    AUD_KDRV_PRINT ("renIndex\n");

    return retVal;
}

struct aud_renderer_info *_AUDIO_GetRendererInfo (AUD_DEV_INFO_T * alloc_dev)
{
    struct aud_renderer_info *info, *ret;

    ret = NULL;
    list_for_each_entry (info, &info_list, list)
    {
        if (info->alloc_dev && info->alloc_dev == alloc_dev)
        {
            ret = info;
            break;
        }
    }

    return ret;
}

static int write_to_render_bypass (struct aud_renderer_info *info, ADEC_BUF_T * buf,
    LX_AUD_RENDER_FEED_T * pRenFeed)
{
    SINT32 retVal = 0;

    /* (backward compatibility) write EOS */
    //Check buffer status
    if (!gbUseNewModule && pRenFeed->statusBuffer == LX_AUD_BUFFER_END)
    {
        //Set last buffer
        retVal = BufHelper_SetLast (buf);
        if (retVal < RET_OK)
        {
            ren_error ("Feed => BufHelper_SetLast(ret = %d, free = %d, cnt = %d)!!!\n",
                retVal, buf->get_free_size (buf), buf->get_au_cnt (buf));
            return RET_ERROR;
        }

        //Set a repeat function and variable for buffer init.
        if (pRenFeed->ui32RepeatNumber > 1)
        {
            info->bBufferRepeat = TRUE;

            (void) buf->set_repeat (pRenFeed->ui32RepeatNumber - 1, buf);
        }

        ren_info ("%s: set last(ret = %d, free = %d, cnt = %d)!!!\n", info->alloc_dev->name,
            retVal, buf->get_free_size (buf), buf->get_au_cnt (buf));
    }
    else
    {
        UINT64 ui64TS90kHzTick;
        ADEC_AU_INFO_T au_info = { };

        /* Check a Google TVP Path to use 90Khz gstc clock value. */
        if (pRenFeed->bUseGstcClock == FALSE)
        {
            ui64TS90kHzTick = pRenFeed->ui64TimeStamp;
            if (ui64TS90kHzTick != ULLONG_MAX)
            {
                ui64TS90kHzTick *= 9;
                do_div (ui64TS90kHzTick, 100000);       // = Xns * 90 000 / 1 000 000 000
            }
        }
        else
        {
            ui64TS90kHzTick = pRenFeed->ui64TimeStamp;
        }

        //Set NEW AUI au_info.
        au_info.size = (UINT64) pRenFeed->ui32BufferSize;
        au_info.timestamp = (UINT32) (ui64TS90kHzTick) & TIMESTAMP_MASK;        //28 bit
        au_info.first_module_gstc = AUDIO_ReadReg (LX_AUD_REG_GSTC_LOW);
        au_info.index = info->renderStatus.ui32FeededIndex;
        au_info.dataType = pRenFeed->dataType;

        ren_debug ("%s: insert_au:pts[%10d], dts[%10d], idx[%5d], size[%5u]\n",
            info->alloc_dev->name, au_info.timestamp, au_info.gstc, au_info.index, au_info.size);

        retVal = buf->insert_au (pRenFeed->pBuffer, pRenFeed->ui32BufferSize, &au_info, buf);
        if (retVal != RET_OK)
        {
            ren_error ("Feed => insert_au(ret = %d, cnt = %d, free = %d)!!!\n",
                retVal, buf->get_au_cnt (buf), buf->get_free_size (buf));
            return RET_ERROR;
        }
    }

#ifdef AUD_RENDER_TIME_STAMP
    info->ui64Timestamp[info->renderStatus.ui32FeededIndex % MPB_AUI_INDEX_COUNT] =
        pRenFeed->ui64TimeStamp;
#endif
    return retVal;
}

static int write_to_render (struct aud_renderer_info *info, ADEC_BUF_T * buf,
    LX_AUD_RENDER_FEED_T * pRenFeed)
{
    SINT32 retVal = 0;

    if (pRenFeed->ui32BufferSize > 0)
    {
        UINT64 ui64TS90kHzTick;
        ADEC_AU_INFO_T au_info = { };

        /* Check a Google TVP Path to use 90Khz gstc clock value. */
        if (pRenFeed->bUseGstcClock == FALSE)
        {
            ui64TS90kHzTick = pRenFeed->ui64TimeStamp;
            if (ui64TS90kHzTick != ULLONG_MAX)
            {
                do_div (ui64TS90kHzTick, 10);
                ui64TS90kHzTick *= 9;
                do_div (ui64TS90kHzTick, 10000);        // = Xns * 90 000 / 1 000 000 000
            }
        }
        else
        {
            ui64TS90kHzTick = pRenFeed->ui64TimeStamp;
        }

        //Set NEW AUI au_info.
        au_info.size = (UINT64) pRenFeed->ui32BufferSize;
        au_info.timestamp = (UINT32) (ui64TS90kHzTick) & TIMESTAMP_MASK;        //28 bit
        au_info.first_module_gstc = AUDIO_ReadReg (LX_AUD_REG_GSTC_LOW);
        au_info.index = info->renderStatus.ui32FeededIndex;
        au_info.dataType = pRenFeed->dataType;

        ren_debug ("%s: insert_au:pts[%10d], dts[%10d], idx[%5d], size[%5u]\n",
            info->alloc_dev->name, au_info.timestamp, au_info.gstc, au_info.index, au_info.size);

        retVal = buf->insert_au (pRenFeed->pBuffer, pRenFeed->ui32BufferSize, &au_info, buf);
        if (retVal != RET_OK)
        {
            ren_error ("Feed => insert_au(ret = %d, cnt = %d, free = %d)!!!\n",
                retVal, buf->get_au_cnt (buf), buf->get_free_size (buf));
            return RET_ERROR;
        }
    }

    //Check buffer status
    if (pRenFeed->statusBuffer == LX_AUD_BUFFER_END)
    {
        //Set last buffer
        retVal = BufHelper_SetLast (buf);
        if (retVal < RET_OK)
        {
            ren_error ("Feed => BufHelper_SetLast(ret = %d, free = %d, cnt = %d)!!!\n",
                retVal, buf->get_free_size (buf), buf->get_au_cnt (buf));
            return RET_ERROR;
        }

        //Set a repeat function and variable for buffer init.
        if (pRenFeed->ui32RepeatNumber > 1)
        {
            info->bBufferRepeat = TRUE;

            (void) buf->set_repeat (pRenFeed->ui32RepeatNumber - 1, buf);
        }

        ren_info ("%s: set last(ret = %d, free = %d, cnt = %d)!!!\n", info->alloc_dev->name,
            retVal, buf->get_free_size (buf), buf->get_au_cnt (buf));
    }

#ifdef AUD_RENDER_TIME_STAMP
    info->ui64Timestamp[info->renderStatus.ui32FeededIndex % MPB_AUI_INDEX_COUNT] =
        pRenFeed->ui64TimeStamp;
#endif
    info->renderStatus.ui32FeededIndex++;

    info->renderStatus.ui32FeededCount++;

    return RET_OK;
}

SINT32 AUDIO_FeedRen (struct aud_renderer_info * info, LX_AUD_RENDER_FEED_T * pRenFeed)
{
    SINT32 retVal = 0;
    ADEC_BUF_T *pWriterStruct = NULL;
    AUD_MASTER_INFO_T *pMasterInfo = KDRV_AUDIO_GetMasterInfo ();

    // kernel driver drops feed data for DSP performance WEBOSMXPR-2539.
    if (info->rtsParam.bRTSOnOff == TRUE && (info->bProtectMode == TRUE
            || pMasterInfo->mixerInPortVolume[info->alloc_dev->index] == 0))
    {
        ren_info ("bRTSOnOff(%d) inputMute(%d)\n", info->rtsParam.bRTSOnOff,
            _gInputCtrlInfo[info->alloc_dev->index].ui32InputCtrlMute);
        return RET_OK;
    }

    if (gFeedDumpParams.enableFeedDump == TRUE && gFeedDumpParams.devType == LX_AUD_DEV_TYPE_REN)
    {
        mutex_lock (&_gFeedDumpSema);
        ren_debug ("Render Feed dump: gFeedDumpParams.enableFeedDump: %d\t index: %d\n",
            gFeedDumpParams.enableFeedDump, info->alloc_dev->index);
        if (info->alloc_dev->index == gFeedDumpParams.device)
        {
            if (gFeedDumpParams.feedWriteOffset + pRenFeed->ui32BufferSize <
                gFeedDumpParams.feedWriteSize)
            {
                if (copy_from_user (gFeedDumpParams.feedBuf + gFeedDumpParams.feedWriteOffset,
                        (void __user *) pRenFeed->pBuffer, pRenFeed->ui32BufferSize))
                {
                    mutex_unlock (&_gFeedDumpSema);
                    return RET_ERROR;
                }
                gFeedDumpParams.feedWriteOffset += pRenFeed->ui32BufferSize;
                ren_info
                    ("Render Feed dump: index: %d\t pRenFeed->ui32BufferSize: %d\t gFeedDumpParams.feedWriteOffset: %d\n",
                    info->alloc_dev->index, pRenFeed->ui32BufferSize,
                    gFeedDumpParams.feedWriteOffset);
            }
            else
            {
                ren_info
                    ("exceeded requested dump size: gFeedDumpParams.feedWriteOffset: %d\t, gFeedDumpParams.feedWriteSize: %d\n",
                    gFeedDumpParams.feedWriteOffset, gFeedDumpParams.feedWriteSize);
            }
        }
        mutex_unlock (&_gFeedDumpSema);
    }

    pWriterStruct = _AUDIO_GetRendererWriteStructure (info, info->alloc_dev);
    if (pWriterStruct == NULL)
    {
        ren_error ("Feed : pWriterStruct is NULL !!!\n");
        return RET_ERROR;
    }

    //Check a repeat number and buffer status to initialize audio buffer
    if (info->bBufferRepeat == TRUE)
    {
        //buffer init : buffer is not flushed if repeat is set previously.
        pWriterStruct->init (pWriterStruct);

        //Clear a buffer repeat variable.
        info->bBufferRepeat = FALSE;
    }

    if (pRenFeed->ui32BufferSize > 0 || pRenFeed->statusBuffer == LX_AUD_BUFFER_END)
    {
        UINT32 ui32FreeAuCount;

        ren_debug ("%s: Feed => Free:%d, Used:%d\n", info->alloc_dev->name,
            pWriterStruct->get_free_size (pWriterStruct),
            pWriterStruct->get_used_size (pWriterStruct));

        /* Compute free au count */
        ui32FreeAuCount =
            pWriterStruct->get_max_au (pWriterStruct) - pWriterStruct->get_au_cnt (pWriterStruct);

        /* Check buffer overflow and AUI overflow */
        if ((pWriterStruct->get_free_size (pWriterStruct) >= pRenFeed->ui32BufferSize)
            && (ui32FreeAuCount > 1))
        {
            retVal = write_to_render (info, pWriterStruct, pRenFeed);
            if (retVal != RET_OK)
            {
                return retVal;
            }
        }
        else
        {
            ren_error_gap (1000, "%s: Feed => free = %d, count = %d!!!\n", info->alloc_dev->name,
                pWriterStruct->get_free_size (pWriterStruct),
                pWriterStruct->get_au_cnt (pWriterStruct));
            return RET_ERROR;
        }
    }
    else
    {
        ren_error_gap (1000, "Feed => BufferSize = %u\n", pRenFeed->ui32BufferSize);
        return RET_ERROR;
    }

    ren_debug ("bufSize=%u, bufStatus=%d, TS=%llu\n",
        pRenFeed->ui32BufferSize, pRenFeed->statusBuffer, pRenFeed->ui64TimeStamp);

    return retVal;
}

/* returns
 * 0  : no space. should wait more
 * >0 : have enough space. can write data
 * <0 : error. should stop
 */
static int check_buffer (struct aud_renderer_info *info, ADEC_BUF_T * buf, unsigned int write_size)
{
    unsigned int free_au;
    unsigned int free_size;
    unsigned int max_size;

    /* Compute free au count */
    free_au = buf->get_max_au (buf) - buf->get_au_cnt (buf);
    free_size = buf->get_free_size (buf);
    ren_trace ("free au %d, size %d\n", free_au, free_size);

    if (free_au > 1 && free_size >= write_size)
        return 1;

    max_size = buf->get_max_size (buf);
    if (max_size <= write_size)
    {
        ren_error ("too big size. %d <= %d\n", max_size, write_size);
        return -EFBIG;
    }

    return 0;
}

SINT32 AUDIO_FeedRenBlocking (struct aud_renderer_info * info, LX_AUD_RENDER_FEED_T * pRenFeed)
{
    SINT32 retVal = 0;
    ADEC_BUF_T *pWriterStruct = NULL;
    struct aud_buf_cfg *buf_cfg;

    pWriterStruct = _AUDIO_GetRendererWriteStructure (info, info->alloc_dev);
    if (pWriterStruct == NULL)
    {
        AUD_KDRV_ERROR ("Feed : pWriterStruct is NULL !!!\n");
        return RET_ERROR;
    }

    //Check a repeat number and buffer status to initialize audio buffer
    if (info->bBufferRepeat == TRUE)
    {
        //buffer init : buffer is not flushed if repeat is set previously.
        pWriterStruct->init (pWriterStruct);

        //Clear a buffer repeat variable.
        info->bBufferRepeat = FALSE;
    }

    buf_cfg = pWriterStruct->parent;

    if (pRenFeed->ui32BufferSize == 0 && pRenFeed->statusBuffer != LX_AUD_BUFFER_END)
    {
        ren_error ("no data to feed\n");
        return -EINVAL;
    }

    retVal =
        wait_event_interruptible (info->alloc_dev->buf_wq, ! !check_buffer (info, pWriterStruct,
            pRenFeed->ui32BufferSize));
    if (retVal < 0)
    {
        ren_debug ("interrupted. %d\n", retVal);
        return retVal;
    }

    retVal = check_buffer (info, pWriterStruct, pRenFeed->ui32BufferSize);
    if (retVal < 0)
        return retVal;

    retVal = write_to_render (info, pWriterStruct, pRenFeed);

    ren_debug ("bufSize=%u, bufStatus=%d, TS=%llu\n",
        pRenFeed->ui32BufferSize, pRenFeed->statusBuffer, pRenFeed->ui64TimeStamp);

    return retVal;
}


SINT32 AUDIO_FeedRen_Bypass (struct aud_renderer_info * info, LX_AUD_RENDER_FEED_T * feed,
    BOOLEAN blocking)
{
    SINT32 retVal = 0;
    ADEC_BUF_T *pWriterStruct = NULL;

    if (!gbUseNewModule && feed->statusBuffer != LX_AUD_BUFFER_END)
        return 0;

    if (gFeedDumpParams.enableFeedDump == TRUE && gFeedDumpParams.devType == LX_AUD_DEV_TYPE_REN)
    {
        mutex_lock (&_gFeedDumpSema);
        ren_debug ("Render Feed dump: gFeedDumpParams.enableFeedDump: %d\t index: %d\n",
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
                ren_info
                    ("Render Feed dump: index: %d\t feed->ui32BufferSize: %d\t gFeedDumpParams.feedWriteOffset: %d\n",
                    info->alloc_dev->index, feed->ui32BufferSize, gFeedDumpParams.feedWriteOffset);
            }
            else
            {
                ren_info
                    ("exceeded requested dump size: gFeedDumpParams.feedWriteOffset: %d\t, gFeedDumpParams.feedWriteSize: %d\n",
                    gFeedDumpParams.feedWriteOffset, gFeedDumpParams.feedWriteSize);
            }
        }
        mutex_unlock (&_gFeedDumpSema);
    }

    pWriterStruct = _AUDIO_GetRendererWriteStructure (info, info->alloc_dev);
    if (pWriterStruct == NULL)
    {
        ren_error ("Feed : pWriterStruct is NULL !!!\n");
        return RET_ERROR;
    }

    //Check a repeat number and buffer status to initialize audio buffer
    if (info->bBufferRepeat == TRUE)
    {
        //buffer init : buffer is not flushed if repeat is set previously.
        pWriterStruct->init (pWriterStruct);

        //Clear a buffer repeat variable.
        info->bBufferRepeat = FALSE;
    }

    if (feed->ui32BufferSize == 0 && feed->statusBuffer != LX_AUD_BUFFER_END)
    {
        ren_error ("no data to feed\n");
        return -EINVAL;
    }

    if (blocking)
    {
        retVal =
            wait_event_interruptible (info->alloc_dev->buf_wq, ! !check_buffer (info, pWriterStruct,
                feed->ui32BufferSize));
        if (retVal < 0)
        {
            ren_debug ("interrupted. %d\n", retVal);
            return retVal;
        }

        retVal = check_buffer (info, pWriterStruct, feed->ui32BufferSize);
        if (retVal < 0)
            return retVal;
    }
    else
    {
        UINT32 ui32FreeAuCount;

        ren_debug ("%s: Feed => Free:%d, Used:%d\n", info->alloc_dev->name,
            pWriterStruct->get_free_size (pWriterStruct),
            pWriterStruct->get_used_size (pWriterStruct));

        /* Compute free au count */
        ui32FreeAuCount =
            pWriterStruct->get_max_au (pWriterStruct) - pWriterStruct->get_au_cnt (pWriterStruct);

        /* Check buffer overflow and AUI overflow */
        if ((pWriterStruct->get_free_size (pWriterStruct) < feed->ui32BufferSize)
            || (ui32FreeAuCount <= 1))
        {
            ren_debug ("%s: Feed => free = %d, count = %d!!!\n", info->alloc_dev->name,
                pWriterStruct->get_free_size (pWriterStruct),
                pWriterStruct->get_au_cnt (pWriterStruct));

            return RET_ERROR;
        }
    }

    retVal = write_to_render_bypass (info, pWriterStruct, feed);
    if (retVal != RET_OK)
    {
        return retVal;
    }

    ren_debug ("bufSize=%u, bufStatus=%d, TS=%llu\n",
        feed->ui32BufferSize, feed->statusBuffer, feed->ui64TimeStamp);

    return retVal;
}

static int AUDIO_FeedRen_Async (struct aud_renderer_info *info, LX_AUD_RENDER_FEED_T * pRenFeed)
{
    unsigned int moduleId = ADEC_MODULE_NOT_DEF;
    ADEC_BUF_T *pWriterStruct = NULL;

    pWriterStruct = _AUDIO_GetRendererWriteStructure (info, info->alloc_dev);
    if (pWriterStruct == NULL)
    {
        ren_error ("Feed : pWriterStruct is NULL !!!\n");
        return -EINVAL;
    }

    //Check a repeat number and buffer status to initialize audio buffer
    if (info->bBufferRepeat == TRUE)
    {
        //buffer init : buffer is not flushed if repeat is set previously.
        pWriterStruct->init (pWriterStruct);

        //Clear a buffer repeat variable.
        info->bBufferRepeat = FALSE;
    }

    if (pRenFeed->ui32BufferSize == 0 && pRenFeed->statusBuffer != LX_AUD_BUFFER_END)
    {
        ren_error ("no data to feed\n");
        return -EINVAL;
    }

    moduleId = ((struct aud_buf_cfg *) (pWriterStruct->parent))->mod_in;

    if (moduleId != ADEC_MODULE_NOT_DEF)
    {
        void *tmp = kmalloc (pRenFeed->ui32BufferSize, GFP_KERNEL);

        if (tmp == NULL)
        {
            AUD_KDRV_ERROR ("kmalloc failed. size=%u", pRenFeed->ui32BufferSize);
            return -ENOMEM;
        }

        if (copy_from_user (tmp, (void __user *) pRenFeed->pBuffer, pRenFeed->ui32BufferSize))
        {
            AUD_KDRV_ERROR ("copy_from_user (ui32BufferSize:%d) Err\n", pRenFeed->ui32BufferSize);
            kfree (tmp);
            return -EFAULT;
        }

        ren_info ("sending async event.. to %x\n", moduleId);
        AUDIO_IMC_SendCmdParam (ADEC_CMD_ASYNC_EVENT, moduleId, pRenFeed->ui32BufferSize, tmp);
        ren_info ("async event done %x\n", moduleId);

        kfree (tmp);
    }

    return 0;
}

int AUDIO_RenSetUpdatedWork (struct aud_renderer_info *info, struct work_struct *work)
{
    ADEC_BUF_T *pWriterStruct;
    struct aud_buf_cfg *buf_cfg;

    pWriterStruct = _AUDIO_GetRendererWriteStructure (info, info->alloc_dev);
    if (pWriterStruct == NULL)
    {
        ren_error ("no pWriterStruct\n");
        return -EIO;
    }

    buf_cfg = pWriterStruct->parent;
    buf_cfg->updated_work = work;

    return 0;
}

/**
 * Start for renderer.
 * @see
*/
SINT32 AUDIO_StartRenderer (struct aud_renderer_info * info)
{
    SINT32 retVal = RET_OK;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    retVal = _AUDIO_StartRenderer (info);
    AUD_REN_UNLOCK ();

    return retVal;
}

SINT32 AUDIO_StopRenderer (struct aud_renderer_info * info)
{
    SINT32 retVal = RET_OK;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    retVal = _AUDIO_StopRenderer (info);
    AUD_REN_UNLOCK ();

    return retVal;
}

SINT32 AUDIO_FlushRenderer (struct aud_renderer_info * info)
{
    SINT32 retVal = RET_OK;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    retVal = _AUDIO_FlushRenderer (info);
    AUD_REN_UNLOCK ();

    return retVal;
}

/**
 * open handler for audio render device
 *
 */
struct aud_renderer_info *AUDIO_OpenRenderer (struct aud_renderer_info *info, UINT32 devIndex,
    bool es_ren)
{
    LX_AUD_DEV_TYPE_T type;

    AUD_REN_LOCK ();
    if (!info)
    {
        ren_info ("alloc & open %d\n", devIndex);

        /* add to the list */
        info = kcalloc (1, sizeof (struct aud_renderer_info), GFP_KERNEL);
        if (!info)
        {
            AUD_REN_UNLOCK ();
            ren_error ("no mem\n");
            return NULL;
        }
        list_add (&info->list, &info_list);
        info->free_on_close = TRUE;
    }
    else
        ren_info ("open %d\n", devIndex);

    if (es_ren)
        type = LX_AUD_DEV_TYPE_ESREN;
    else
        type = LX_AUD_DEV_TYPE_REN;

    info->alloc_dev = AUDIO_RM_AllocDev (type, devIndex);
    if (!info->alloc_dev)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_AllocDev(%d) failed.\n", LX_AUD_DEV_TYPE_REN);
        if (info->free_on_close)
        {
            list_del (&info->list);
            kfree (info);
        }
        AUD_REN_UNLOCK ();
        return NULL;
    }

    AUDIO_InitRendererParam (info);

    AUD_KDRV_DEBUG ("AUDIO_OpenRenderer : alloc %d.\n", info->alloc_dev->dev);
    AUD_REN_UNLOCK ();

    return info;
}

/**
 * Function for Close Renderer.
 * Close Renderer temporary.
 * @see
*/
SINT32 AUDIO_CloseRenderer (struct aud_renderer_info * info)
{
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    if (info->bClosed == TRUE)
    {
        AUD_KDRV_PRINT (" decIndex[%d] is already closed. \n", info->ui32AllocDev);
        return RET_OK;
    }

    if (alloc_dev)
        AUDIO_IMC_RemoveAllEvent (alloc_dev);

    // move to avoid deadlock with workqueue.
    AUD_REN_LOCK ();

    ren_info ("\n");
    if (!alloc_dev)
        ren_error ("no dev\n");
    else
    {
        AUDIO_CM_DisconnectAllModules (alloc_dev);

        AUDIO_RM_ReleaseDev (alloc_dev);

        //Clear a render resource.
        info->bClosed = TRUE;
        info->ui32AllocDev = 0;

        AUDIO_RM_FreeDev (info->alloc_dev);
        info->alloc_dev = NULL;
    }

    if (info->free_on_close)
    {
        list_del (&info->list);
        kfree (info);
    }

    AUD_KDRV_DEBUG ("AUDIO_CloseRenderer : alloc\n");
    AUD_REN_UNLOCK ();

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
SINT32 AUDIO_GetRenderDelay (AUD_DEV_INFO_T * alloc_dev, UINT32 * pDelay)
{
    ADEC_MODULE_ID modInputCtrl = ADEC_MODULE_NOT_DEF;
    struct aud_renderer_info *info;

    *pDelay = 40;

    AUD_REN_LOCK ();
    info = _AUDIO_GetRendererInfo (alloc_dev);
    AUD_REN_UNLOCK ();
    if (!info)
    {
        ren_error ("unknown dev\n");
        return RET_ERROR;
    }

    if (info->renderParam.lipsyncType == LX_AUD_RENDER_LIPSYNC_ES)
    {
        AUD_KDRV_ERROR ("ES is not supported!!!\n");
        return RET_ERROR;
    }

    // Find module
    modInputCtrl = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
    if (modInputCtrl != ADEC_MODULE_NOT_DEF)
    {
        AUDIO_IMC_SendCmdParam (INPUTCTRL_CMD_GET_SYSTEMDELAY, modInputCtrl, 0, NULL);
        AUDIO_IMC_RegisterEvent (alloc_dev, info, AUDIO_RenDelayCb,
            modInputCtrl, INPUTCTRL_EVT_SYSTEM_DELAY, IMC_ACTION_ONCE, 1);
    }

    OS_MsecSleep (30);

    *pDelay = info->ui32Delay;  // Normal

    AUD_KDRV_PRINT ("Device() Delay(%d)\n", *pDelay);

    return RET_OK;
}

/**
 * Get renderer delay.
 *
 * @param 	allocDev		[in] a allocated renderer device.
 * @param 	pPresentedPTS	[out] Presented PTS.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlDecoder().
 */
SINT32 AUDIO_GetPresentedPTS (struct aud_renderer_info * info, UINT32 * pPresentedPTS)
{
    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    if (pPresentedPTS == NULL)
    {
        AUD_KDRV_ERROR ("pPresentedPTS is NULL !!!\n");
        AUD_REN_UNLOCK ();
        return RET_ERROR;
    }

    //Get a Ease Volume
    if (info->alloc_dev->index == 0)
        *pPresentedPTS = AUDIO_ReadReg (LX_AUD_REG_PRESENTED_PTS0);
    else if (info->alloc_dev->index == 1)
        *pPresentedPTS = AUDIO_ReadReg (LX_AUD_REG_PRESENTED_PTS1);
    else if (info->alloc_dev->index == 2)
        *pPresentedPTS = AUDIO_ReadReg (LX_AUD_REG_PRESENTED_PTS2);
    else
        *pPresentedPTS = AUDIO_ReadReg (LX_AUD_REG_PRESENTED_PTS3);

    AUD_KDRV_PRINT ("Device(%d) PresentedPTS(%d)\n", info->alloc_dev->dev, *pPresentedPTS);
    AUD_REN_UNLOCK ();

    return RET_OK;
}

static SINT32 AUDIO_SetPlayToPts (struct aud_renderer_info *info, UINT32 pts)
{
    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    allocMod_INPUTCTRL = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
    if (allocMod_INPUTCTRL != ADEC_MODULE_NOT_DEF)
    {
        LipsyncCmdPlayto setPlayTo;

        setPlayTo.time_stamp = pts;
        AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_PLAYTO, allocMod_INPUTCTRL, sizeof (LipsyncCmdPlayto),
            &setPlayTo);
    }

    AUD_KDRV_PRINT ("AUDIO_SetPlayToPts(allocDev(%d), PlayToPTS(%10d)\n", info->alloc_dev->dev,
        pts);
    AUD_REN_UNLOCK ();

    return RET_OK;
}

/**
 * Get renderer started or not.
 *
 * @param 	allocDev		[in] a allocated decoder device.
 * @param 	pStarted		[out] started or not.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		AUDIO_GetStartInfo().
 */
SINT32 AUDIO_GetRenStartInfo (AUD_DEV_INFO_T * alloc_dev, UINT32 * pStarted)
{
    struct aud_renderer_info *info = _AUDIO_GetRendererInfo (alloc_dev);

    if (pStarted == NULL)
    {
        AUD_KDRV_ERROR ("pStarted is NULL !!!\n");
        return RET_ERROR;
    }

    if (!info)
    {
        ren_error ("no renderer\n");
        return RET_ERROR;
    }

    if (info->status == AUD_STATUS_START)
        *pStarted = TRUE;
    else
        *pStarted = FALSE;

    return RET_OK;
}

/**
 * save media information for Renderer.
 * @see
 */
static SINT32 AUDIO_SaveRenMediaInfo (struct aud_renderer_info *info,
    LX_AUD_REN_MEDIA_INFO_T * pMediaInfo)
{
    memcpy (&info->renMediaInfo, pMediaInfo, sizeof (LX_AUD_REN_MEDIA_INFO_T));

    AUD_KDRV_PRINT ("Preroll : %d, Current State : %d.\n", pMediaInfo->preroll,
        pMediaInfo->currentState);

    return RET_OK;
}

/**
 * Set Events mask
 *
 */
static SINT32 AUDIO_SetRenEventMask (struct aud_renderer_info *info,
    LX_AUD_EVENT_MSG_T * pEventMask)
{
    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    mutex_lock (&info->alloc_dev->event_lock);

    info->alloc_dev->event_mask = *pEventMask;
    info->alloc_dev->event_msg = 0;

    mutex_unlock (&info->alloc_dev->event_lock);
    AUD_REN_UNLOCK ();

    return RET_OK;
}

/**
 * Get Events
 *
 */
static SINT32 AUDIO_GetRenEventMsg (struct aud_renderer_info *info, LX_AUD_EVENT_MSG_T * pEventMsg)
{
    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    mutex_lock (&info->alloc_dev->event_lock);

    *pEventMsg = info->alloc_dev->event_msg;
    info->alloc_dev->event_msg = 0;

    mutex_unlock (&info->alloc_dev->event_lock);
    AUD_REN_UNLOCK ();

    return RET_OK;
}

SINT32 AUDIO_SetRendererGapInfo (struct aud_renderer_info * info, LX_AUD_GAP_INFO_T * pGapInfo)
{
    ADEC_MODULE_ID inputCtrlModule;
    ImcCmdSetGapInfo setGapInfo;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }
#if 0
    if (gbUseNewModule)
    {
        ADEC_MODULE_ID modLipsync =
            AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_LIPSYNC);
        if (modLipsync != ADEC_MODULE_NOT_DEF)
        {
            // Send IMC Command
            AUDIO_IMC_SetParam (modLipsync, "start-pts=%d\\end-pts=%d", pGapInfo->start_pts,
                pGapInfo->end_pts);
        }
    }
#endif
    inputCtrlModule = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
    if (inputCtrlModule != ADEC_MODULE_NOT_DEF)
    {
        // Send IMC Command
        setGapInfo.start_pts = pGapInfo->start_pts;
        setGapInfo.end_pts = pGapInfo->end_pts;

        ren_noti ("start_pts: %lld, end_pts: %lld\n", setGapInfo.start_pts, setGapInfo.end_pts);

        AUDIO_IMC_SendCmdParam (ADEC_CMD_SET_GAP_INFO, inputCtrlModule, sizeof (ImcCmdSetGapInfo),
            &setGapInfo);
    }

    AUD_REN_UNLOCK ();

    return RET_OK;
}

/**
 * open handler for audio render device
 *
 */
SINT32 KDRV_AUDIO_OpenRenderer (struct inode * inode, struct file * filp)
{
    struct aud_renderer_info *info;

    ren_info ("\n");

    filp->private_data = kcalloc (1, sizeof (struct aud_renderer_info), GFP_KERNEL);
    info = filp->private_data;
    if (!info)
    {
        ren_error ("no mem\n");
        return -ENOMEM;
    }

    /* add to the list */
    AUD_REN_LOCK ();
    list_add (&info->list, &info_list);
    AUD_REN_UNLOCK ();

    return RET_OK;
}

/**
 * close handler for audio render device
*
 */
SINT32 KDRV_AUDIO_CloseRenderer (struct inode * inode, struct file * filp)
{
    SINT32 retVal = 0;
    struct aud_renderer_info *info = filp->private_data;

    ren_info ("\n");

    if (info->alloc_dev)
    {
        retVal = AUDIO_CloseRenderer (info);
        if (retVal != RET_OK)
            AUD_KDRV_PRINT ("AUDIO_CloseRenderer() failed or already closed.\n");
    }

    AUD_REN_LOCK ();
    list_del (&info->list);
    kfree (info);
    AUD_REN_UNLOCK ();

    return retVal;
}

struct aud_renderer_info *kcontrol_renderer_open (int index)
{
    struct aud_renderer_info *renderer_info;
    renderer_info = kcalloc (1, sizeof (struct aud_renderer_info), GFP_KERNEL);

    if (!renderer_info)
    {
        AUD_KDRV_ERROR ("no mem\n");
        return NULL;
    }
    /* add to list */
    AUD_REN_LOCK ();
    list_add (&renderer_info->list, &info_list);
    AUD_REN_UNLOCK ();

    AUD_KDRV_INFO ("kcontrol_renderer_open\n");
    return renderer_info;
}

SINT32 kcontrol_renderer_close (struct aud_renderer_info * renderer_info)
{
    AUD_REN_LOCK ();
    if (renderer_info->alloc_dev)
    {
        AUDIO_RM_FreeDev (renderer_info->alloc_dev);
        renderer_info->alloc_dev = NULL;
    }

    list_del (&renderer_info->list);
    kfree (renderer_info);
    AUD_REN_UNLOCK ();

    AUD_KDRV_INFO ("kcontrol_renderer_close\n");
    return 0;
}

union ioctl_args
{
    LX_AUD_RENDER_PARAM_T renParam;
    LX_AUD_RENDER_FEED_T renFeed;
    LX_AUD_RENDER_PARAM_LIPSYNC_T paramLipsync;
    UINT32 bOnOff;
    LX_AUD_RENDER_PARAM_BASETIME_T paramBasetime;
    LX_AUD_RENDER_PARAM_CLOCKTYPE_T paramClockType;
    UINT32 connectDev;
    UINT32 disconnectDev;
    UINT32 dev;
    LX_AUD_RENDERED_STATUS_T renderedStatus;
    LX_AUD_RENDER_RTS_PARAM_T rtsParam;
    UINT32 trickSpeed;
    LX_AUD_RENDER_PARAM_NODELAY_T paramNodelay;
    LX_AUD_DEV_INDEX_CTX_T devIndexCtx;
    UINT32 volume;
    UINT32 mute;
    UINT32 delay;
    UINT32 presentedPTS;
    LX_AUD_RENDER_CH_VOLUME_T chVol;
    LX_AUD_RENDER_CONFIG_LIPSYNC_T configLipsync;
    UINT32 pts;
    LX_AUD_RENDER_EASE_VOLUME_T easeVolume;
    UINT32 easeVolumeGet;
    LX_AUD_REN_MEDIA_INFO_T mediaInfo;
    LX_AUD_EVENT_MSG_T eventMask;
    LX_AUD_EVENT_MSG_T eventMsg;
    UINT32 acmod;
    LX_AUD_GAP_INFO_T gapInfo;
};

static long do_ioctl (struct aud_renderer_info *info, unsigned int cmd, union ioctl_args *args,
    unsigned long arg)
{
    long ret = 0;

    /* check valid info->alloc_dev */
    switch (cmd)
    {
        case AUD_REN_IOW_SET_RTS_PARAM:
        case AUD_REN_IOW_SET_NODELAYPARAM:
        case AUD_REN_IOW_SET_INDEX_CTX:
        case AUD_REN_IOW_SET_INDEX_CTX_ES:
        case AUD_REN_IOW_SAVE_MEDIA_INFO:
        case AUD_REN_IOW_SET_EVENT_MASK:
        case AUD_REN_IOR_GET_EVENT_MSG:
            /* allow NULL alloc_dev */
            break;

        default:
            if (!info->alloc_dev)
            {
                ren_error ("no dev\n");
                return -EIO;
            }
            break;
    }

    AUD_KDRV_TRACE ("cmd = %08X (cmd_idx=%d) allocDev = %d\n", cmd, _IOC_NR (cmd),
        info->alloc_dev ? info->alloc_dev->dev : -1);

    switch (cmd)
    {
        case AUD_REN_IOW_SET_PARAM:
            ret = AUDIO_SetRendererParam (info, &args->renParam);
            break;

        case AUD_REN_IO_START:
            ret = AUDIO_StartRenderer (info);
            break;

        case AUD_REN_IO_STOP:
            ret = AUDIO_StopRenderer (info);
            break;

        case AUD_REN_IO_FLUSH:
            ret = AUDIO_FlushRenderer (info);
            break;

        case AUD_REN_IOW_FEED:
            ret = AUDIO_FeedRen (info, &args->renFeed);
            break;

        case AUD_REN_IOW_FEED_BLOCKING:
            ret = AUDIO_FeedRenBlocking (info, &args->renFeed);
            break;

        case AUD_REN_IOW_FEED_BYPASS:
            ret = AUDIO_FeedRen_Bypass (info, &args->renFeed, FALSE);
            break;

        case AUD_REN_IOW_FEED_BYPASS_BLOCKING:
            ret = AUDIO_FeedRen_Bypass (info, &args->renFeed, TRUE);
            break;

        case AUD_REN_IOW_FEED_ASYNC:
            ret = AUDIO_FeedRen_Async (info, &args->renFeed);
            break;

        case AUD_REN_IOW_SET_LIPSYNCPARAM:
            ret = AUDIO_SetLipsync (info, &args->paramLipsync);
            break;

        case AUD_REN_IOW_ENABLE_LIPSYNC:
            ret = AUDIO_EnableLipsync (info, args->bOnOff);
            break;

        case AUD_REN_IOW_SET_BASETIME:
            ret = AUDIO_SetBasetime (info, &args->paramBasetime);
            break;

        case AUD_REN_IOW_SET_CLOCKTYPE:
            ret = AUDIO_SetClockType (info, args->paramClockType.clocktype);
            break;

        case AUD_REN_IOW_CONNECT:
            if (!args->connectDev)
            {
                ret = AUDIO_AutoConnectRenderer (info);
                AUD_KDRV_INFO ("Auto connect\n");
            }
            else
            {
                AUD_DEV_INFO_T *connect_dev;

                connect_dev = AUDIO_RM_GetDevInfo (args->connectDev);
                if (!connect_dev)
                {
                    ren_error ("unknown dev. %x\n", args->connectDev);
                    return RET_ERROR;
                }

                AUD_KDRV_TRACE ("[AUD_REN_IOW_CONNECT] Called\n");
                ret = AUDIO_ConnectRenderer (info, connect_dev);
            }
            break;

        case AUD_REN_IOW_DISCONNECT:
            if (!args->disconnectDev)
            {
                ret = AUDIO_AutoDisconnectRenderer (info);
                AUD_KDRV_INFO ("Auto disconnect\n");
            }
            else
            {
                AUD_DEV_INFO_T *disconnect_dev;

                disconnect_dev = AUDIO_RM_GetDevInfo (args->disconnectDev);
                if (!disconnect_dev)
                {
                    ren_error ("unknown dev. %x\n", args->disconnectDev);
                    return RET_ERROR;
                }

                AUD_KDRV_TRACE ("[AUD_REN_IOW_DISCONNECT] Called\n");
                ret = AUDIO_DisconnectRenderer (info, disconnect_dev);
            }
            break;

        case AUD_REN_IOR_GET_KDRV_HANDLE:
            args->dev = info->alloc_dev->dev;
            ret = 0;
            break;

        case AUD_REN_IO_CLOSE_DEVICE:
            ret = AUDIO_CloseRenderer (info);
            break;

        case AUD_REN_IOR_GET_STATUS:
            ret = AUDIO_GetRenderedStatus (info, &args->renderedStatus);
            break;

        case AUD_REN_IOR_GET_UNLOCKED_STATUS:
            ret = AUDIO_GetUnlockedRenderedStatus (info, &args->renderedStatus);
            break;

        case AUD_REN_IOW_SET_RTS_PARAM:
            ret = AUDIO_SetRTSParam (info, &args->rtsParam);
            break;

        case AUD_REN_IOW_TRICK_PLAY:
            ret = AUDIO_SetTrickPlayMode (info, args->trickSpeed);
            break;

        case AUD_REN_IOW_SET_NODELAYPARAM:
            ret = AUDIO_SetNodelayParam (info, &args->paramNodelay);
            break;

        case AUD_REN_IOW_SET_PROTECT_MODE:
            ret = AUDIO_SetProtectMode (info, args->bOnOff);
            break;

        case AUD_REN_IOW_SET_INDEX_CTX:
        case AUD_REN_IOW_SET_INDEX_CTX_ES:
            ren_debug ("id %d, es %d\n", args->devIndexCtx.ui32Index,
                cmd == AUD_REN_IOW_SET_INDEX_CTX_ES);

            ret = 0;
            if (!AUDIO_OpenRenderer (info, args->devIndexCtx.ui32Index,
                    cmd == AUD_REN_IOW_SET_INDEX_CTX_ES))
            {
                ren_error ("AUDIO_OpenRenderer(%d) failed.\n", args->devIndexCtx.ui32Index);
                ret = -EINVAL;
            }
            break;

        case AUD_REN_IOW_SET_INPUTCTRL_VOLUME:
            ret = AUDIO_SetInputCtrlVolume (info, args->volume);
            break;

        case AUD_REN_IOW_SET_INPUTCTRL_MUTE:
            ret = AUDIO_SetInputCtrlMute (info, args->mute);
            break;

        case AUD_REN_IOW_SET_INPUTCTRL_DELAY:
            ret = AUDIO_SetInputCtrlDelay (info, args->delay);
            break;

        case AUD_REN_IOR_GET_PRESENTED_PTS:
            ret = AUDIO_GetPresentedPTS (info, &args->presentedPTS);
            break;

        case AUD_REN_IOW_SET_CH_VOLUME:
            ret = AUDIO_SetChannelVolume (info, &args->chVol);
            break;

        case AUD_REN_IOW_SET_LIPSYNC_CONFIG:
            ret = AUDIO_SetLipsyncConfig (info, &args->configLipsync);
            break;

        case AUD_REN_IOW_SET_PLAY_TO_PTS:
            ret = AUDIO_SetPlayToPts (info, args->pts);
            break;

        case AUD_REN_IOW_SET_EASE_VOLUME:
            ret = AUDIO_SetEaseVolume (info, args->easeVolume.ui32Volume,
                args->easeVolume.ui32Duration, args->easeVolume.ui32EaseType);
            break;

        case AUD_REN_IOR_GET_EASE_VOLUME:
            ret = AUDIO_GetEaseVolume (info, &args->easeVolumeGet);
            break;

        case AUD_REN_IOW_SAVE_MEDIA_INFO:
            ret = AUDIO_SaveRenMediaInfo (info, &args->mediaInfo);
            break;

        case AUD_REN_IOW_SET_EVENT_MASK:
            ret = AUDIO_SetRenEventMask (info, &args->eventMask);
            break;

        case AUD_REN_IOR_GET_EVENT_MSG:
            ret = AUDIO_GetRenEventMsg (info, &args->eventMsg);
            break;

        case AUD_REN_IOW_SET_MIXER_ACMOD:
            ret = AUDIO_SetMixerAcmod (info, &args->acmod);
            break;

        case AUD_REN_IOW_SET_GAP_INFO:
            ret = AUDIO_SetRendererGapInfo (info, &args->gapInfo);
            break;

        default:
            /* redundant check but it seems more readable */
            ren_error ("Invalid IOCTL Call!!! %x\n", cmd);
            ret = RET_INVALID_IOCTL;
            break;
    }

    return ret;
}

/**
 * ioctl handler for audio render device.
 *
 *
 * note: if you have some critial data, you should protect them using semaphore or spin lock.
 */
long KDRV_AUDIO_IoctlRenderer (struct file *filp, unsigned int cmd, unsigned long arg)
{
    union ioctl_args args;
    struct aud_renderer_info *info = filp->private_data;
    long ret;

    /* copy input data from user layer */
    if (_IOC_DIR (cmd) & _IOC_WRITE)
    {
        ret = copy_from_user (&args, (void *) arg, _IOC_SIZE (cmd));
        if (ret)
        {
            ren_error ("copy_from_user() failed. cmd %x, arg %lx\n", cmd, arg);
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
            ren_error ("copy_from_user() failed. cmd %x, arg %lx\n", cmd, arg);
            return -EFAULT;
        }
    }

    return ret;
}

#ifdef CONFIG_COMPAT
long KDRV_AUDIO_CompatIoctlRenderer (struct file *filp, unsigned int cmd, unsigned long arg)
{
    long ret;

    switch (cmd)
    {
        default:
            break;
    }

    ret = KDRV_AUDIO_IoctlRenderer (filp, cmd, arg);

    return ret;
}
#endif

void KDRV_AUDIO_ResetRenderer (void)
{
    struct aud_renderer_info *info = NULL;

    list_for_each_entry (info, &info_list, list)
    {
        AUD_DEV_INFO_T *alloc_dev;
        SINT32 j = 0;

        AUD_REN_LOCK ();
        if (!info->alloc_dev)
        {
            AUD_REN_UNLOCK ();
            AUD_KDRV_DEBUG ("allocDev\n");
            continue;
        }

        if (info->renderParam.input == LX_AUD_INPUT_SYSTEM && g_AudKdrv.bSuspended != TRUE)
        {
            AUD_REN_UNLOCK ();
            continue;
        }

        alloc_dev = info->alloc_dev;
        info->bResetting = TRUE;

        _AUDIO_StopRenderer (info);
        _AUDIO_FlushRenderer (info);

        for (j = 0; j < info->ui32ConnectNum; j++)
        {
            _AUDIO_DisconnectRenderer (info, info->renderConnect[j].connect_dev);
        }

        AUDIO_CM_DisconnectAllModules (alloc_dev);

        for (j = (alloc_dev->numMod - 1); j >= 0; j--)
        {
            SINT32 retVal = RET_OK;
            ADEC_MODULE_ID modId = ADEC_MODULE_NOT_DEF;

            if (alloc_dev->pModInfo[j] != NULL)
                modId = alloc_dev->pModInfo[j]->mod;

            if (modId == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_DEBUG ("modId is not defined.\n");
                continue;
            }

            retVal = AUDIO_RM_RemoveModule (alloc_dev, modId);
            if (retVal < RET_OK)
            {
                AUD_KDRV_DEBUG ("AUDIO_RM_RemoveModule(%x, %d) failed(%d)!!!\n", alloc_dev->dev,
                    modId, retVal);
                continue;
            }

            AUDIO_RM_FreeModule (modId);
        }

        info->status = AUD_STATUS_NONE;
        AUD_REN_UNLOCK ();

        // to avoid deadlock between AUD_REN_LOCK() and AUDIO_IMC_WQ_LOCK()
        AUDIO_IMC_RemoveAllEvent (alloc_dev);
    }
}

void KDRV_AUDIO_ResetRendererParam (void)
{
    struct aud_renderer_info *info;
    LX_AUD_RENDER_PARAM_T *pRenParam = NULL;

    list_for_each_entry (info, &info_list, list)
    {
        SINT32 j = 0;

        AUD_REN_LOCK ();
        if (!info->alloc_dev)
        {
            ren_info ("no alloc_dev\n");
            AUD_REN_UNLOCK ();
            continue;
        }

        ren_info ("reset param for %s\n", info->alloc_dev->name);
        if (info->renderParam.input == LX_AUD_INPUT_SYSTEM && g_AudKdrv.bSuspended != TRUE)
        {
            ren_info ("continue..\n");
            AUD_REN_UNLOCK ();
            continue;
        }

        pRenParam = &(info->renderParam);
        _AUDIO_SetRendererParam (info, pRenParam);
        for (j = 0; j < info->ui32ConnectNum; j++)
        {
            _AUDIO_ConnectRenderer (info, info->renderConnect[j].connect_dev);
        }

        _AUDIO_SetInputCtrlDelay (info, info->ui32InputCtrlDelay);
        _AUDIO_SetLipsync (info, &(info->renderLipsync));
        _AUDIO_SetClockType (info, info->renderClockType);
        _AUDIO_SetBasetime (info, &(info->renderBasetime));
        _AUDIO_EnableLipsync (info, info->bLipsyncOnOff);
        _AUDIO_SetTrickPlayMode (info, info->trickSpeed);
        AUD_REN_UNLOCK ();

        for (j = 0; j < info->ui32ConnectNum; j++)
        {
            if ((info->renderConnect[j].devType == LX_AUD_DEV_TYPE_DEC) &&
                (pRenParam->lipsyncType == LX_AUD_RENDER_LIPSYNC_PCM))
            {
                AUDIO_RegisterRenderEvent (info);
            }
        }
    }

}

void KDRV_AUDIO_RestartRenderer (void)
{
    struct aud_renderer_info *info = NULL;

    AUD_REN_LOCK ();
    list_for_each_entry (info, &info_list, list)
    {
        if (!info->alloc_dev)
            continue;

        if (info->renderParam.input != LX_AUD_INPUT_SYSTEM || g_AudKdrv.bSuspended == TRUE)
            _AUDIO_StartRenderer (info);

        info->bResetting = FALSE;
    }
    AUD_REN_UNLOCK ();
}

/**
 * Function for Get Renderer Information.
 */
struct aud_renderer_info *KDRV_AUDIO_GetRendererInfo (AUD_DEV_INFO_T * alloc_dev)
{
    struct aud_renderer_info *ret;

    ret = NULL;
    AUD_REN_LOCK ();
    ret = _AUDIO_GetRendererInfo (alloc_dev);
    AUD_REN_UNLOCK ();

    return ret;
}

struct aud_renderer_info *_AUDIO_GetRendererInfoIndex (int index)
{
    struct aud_renderer_info *info, *ret;

    ret = NULL;
    list_for_each_entry (info, &info_list, list)
    {
        if (info->alloc_dev && info->alloc_dev->index == index)
        {
            ret = info;
            break;
        }
    }

    return ret;
}

struct aud_renderer_info *KDRV_AUDIO_GetRendererInfoIndex (int index)
{
    struct aud_renderer_info *ret;

    ret = NULL;
    AUD_REN_LOCK ();
    ret = _AUDIO_GetRendererInfoIndex (index);
    AUD_REN_UNLOCK ();

    return ret;
}

ADEC_CORE_TYPE KDRV_AUDIO_GetRendererCore (struct aud_dev_info * alloc_dev)
{
    if (alloc_dev == NULL)
        return ADEC_CORE_NOT_DEF;

    if (alloc_dev->index < MAX_DEV_INDEX)
        return ADEC_CORE_DSP0;
    else
        return ADEC_CORE_DSP1;
}

AUD_RENDER_INPUT_CTRL_T *KDRV_AUDIO_GetInputCtrl (unsigned int index)
{
    if (index >= ARRAY_SIZE (_gInputCtrlInfo))
    {
        AUD_KDRV_ERROR ("index[%d] is not available.\n", index);
        return NULL;
    }

    return _gInputCtrlInfo + index;
}

void KDRV_AUDIO_UpdateRendererDecInfo (UINT32 index)
{
    struct aud_renderer_info *pRenInfo = NULL;
    struct aud_decoder_info *pDecInfo = NULL;
    AUD_DEV_INFO_T *pDecDevInfo = NULL;

    AUD_REN_LOCK ();
    pRenInfo = _AUDIO_GetRendererInfoIndex (index);
    AUD_REN_UNLOCK ();
    if (pRenInfo == NULL)
    {
        AUD_KDRV_DEBUG ("Check pRenInfo[%p] \n", pRenInfo);
        return;
    }

    pDecDevInfo = AUDIO_RM_GetDeviceIndex (index, LX_AUD_DEV_TYPE_DEC, LX_AUD_DEV_OUT_NONE);
    if (pDecDevInfo == NULL)
    {
        AUD_KDRV_DEBUG ("Check pDecDevInfo[%p] \n", pDecDevInfo);
        return;
    }

    pDecInfo = KDRV_AUDIO_GetDecoderInfo (pDecDevInfo);
    if (pDecInfo == NULL)
    {
        AUD_KDRV_DEBUG ("Check pDecInfo[%p] \n", pDecInfo);
        return;
    }

    _AUDIO_UpdateDecInfo (pDecInfo->decParam.codecType, pRenInfo, pDecInfo);
    return;
}

/**
 * Get a decoded Information from renderer driver.
 */
SINT32 KDRV_AUDIO_GetRenderDecodedInfo (LX_AUD_GET_DECODED_INFO_T * pDecodedInfo)
{
    struct aud_renderer_info *info, *retInfo;
    LX_AUD_RENDER_PARAM_T *pRenderParam;

    AUD_REN_LOCK ();
    retInfo = NULL;
    list_for_each_entry (info, &info_list, list)
    {
        if (info->alloc_dev && info->alloc_dev->index == pDecodedInfo->ui32DecoderNum)
        {
            retInfo = info;
            break;
        }
    }

    if (retInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_ERROR;
    }

    pRenderParam = &(info->renderParam);
    pDecodedInfo->codecType = LX_AUD_CODEC_PCM;
    pDecodedInfo->samplingFreq = pRenderParam->samplingFreq;
    pDecodedInfo->ui32NumOfChannel = pRenderParam->ui32NumOfChannel;
    pDecodedInfo->ui32BitPerSample = pRenderParam->ui32BitPerSample;
    pDecodedInfo->ui32AllocDev = info->ui32AllocDev;
    AUD_REN_UNLOCK ();

    return RET_OK;
}

/**
 * Redemand Decoded Notification.
 */
void KDRV_AUDIO_RedemandDecodedNotiRenderer (void)
{
    ADEC_MODULE_ID tempModuleId = ADEC_MODULE_NOT_DEF;
    struct aud_renderer_info *info;

    AUD_REN_LOCK ();
    list_for_each_entry (info, &info_list, list)
    {
        UINT32 j = 0;

        if (!info->alloc_dev)
            continue;

        /* Set a decoder notification to get a decoder information. */
        if ((info->status == AUD_STATUS_START) || (info->bStartCalled == FALSE))
            continue;

        for (j = 0; j < AUD_RENDER_CONNECT_NUM; j++)
        {
            if (info->renderConnect[j].devType == LX_AUD_DEV_TYPE_DEC)
            {
                AUD_DEV_INFO_T *connect_dev;
                ADEC_MODULE_ID moduleId = ADEC_MODULE_NOT_DEF;
                UINT32 tempCheckStartCount = 0;

                connect_dev = info->renderConnect[j].connect_dev;
                moduleId = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_DECODER);
                if (moduleId == ADEC_MODULE_NOT_DEF)
                {
                    AUD_KDRV_DEBUG ("AUDIO_RM_FindModuleType(%d) failed\n", connect_dev->dev);
                    continue;
                }

                tempCheckStartCount = _gRenderCheckStartCount[info->alloc_dev->index]++;

                if ((tempCheckStartCount > COUNT_MIN_CHECK_START)
                    && (tempCheckStartCount <= COUNT_MAX_CHECK_START))
                {
                    if (moduleId != tempModuleId)
                    {
                        (void) AUDIO_IMC_SendCmd (ADEC_CMD_GET_DECINFO, moduleId);
                        tempModuleId = moduleId;

                        AUD_KDRV_DEBUG ("Renderer : ADEC_CMD_GET_DECINFO.\n");
                    }
                }
            }
        }
    }
    AUD_REN_UNLOCK ();
}

/**
 * Gets Basetime Parameters for Clock.
 * Controls the AV Lipsync function.
 * @see
*/
SINT32 KDRV_AUDIO_M16Bx_GetBasetime (UINT32 index, UINT32 * pClockBaseTime,
    UINT32 * pStreamBaseTime)
{
    if (pClockBaseTime == NULL || pStreamBaseTime == NULL)
    {
        AUD_KDRV_ERROR ("pClockBaseTime or pStreamBaseTime is NULL.\n");
        return RET_ERROR;
    }

    if (index >= DEV_DEC_NUM)
    {
        AUD_KDRV_ERROR ("index is not available[%d].\n", index);
        return RET_ERROR;
    }

    //Read ADEC CBT and SBT Reg.
#if 1
    if (index == 0)
    {
        *pClockBaseTime = g_pADEC_LipsyncReg->aud_dec00_cbt;
        *pStreamBaseTime = g_pADEC_LipsyncReg->aud_dec00_sbt;
    }
    else
    {
        *pClockBaseTime = g_pADEC_LipsyncReg->aud_dec01_cbt;
        *pStreamBaseTime = g_pADEC_LipsyncReg->aud_dec01_sbt;
    }
#else //To be added for 4 decoder.(#define ENABLE_ADEC_NUM_4)
    if (index == 0)
    {
        *pClockBaseTime = g_pADEC_LipsyncReg->aud_dec00_cbt;
        *pStreamBaseTime = g_pADEC_LipsyncReg->aud_dec00_sbt;
    }
    else if (index == 1)
    {
        *pClockBaseTime = g_pADEC_LipsyncReg->aud_dec01_cbt;
        *pStreamBaseTime = g_pADEC_LipsyncReg->aud_dec01_sbt;
    }
    else if (index == 2)
    {
        *pClockBaseTime = g_pADEC_LipsyncReg->aud_dec02_cbt;
        *pStreamBaseTime = g_pADEC_LipsyncReg->aud_dec02_sbt;
    }
    else
    {
        *pClockBaseTime = g_pADEC_LipsyncReg->aud_dec03_cbt;
        *pStreamBaseTime = g_pADEC_LipsyncReg->aud_dec03_sbt;
    }
#endif

    AUD_KDRV_NOTI ("basetime(%d) - stream(%10d), clock(%10d)\n", index, *pStreamBaseTime,
        *pClockBaseTime);

    return RET_OK;
}

/**
 * Sets Basetime Parameters for Clock.
 * Controls the AV Lipsync function.
 * @see
*/
SINT32 KDRV_AUDIO_SetBasetime (UINT32 index, LX_AUD_RENDER_PARAM_BASETIME_T * pParamBasetime)
{
    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;

    LipsyncCmdSetBase basetime;

    if (pParamBasetime == NULL)
    {
        AUD_KDRV_ERROR ("pParamBasetime is NULL\n");
        return RET_ERROR;
    }

    if (index >= DEV_DEC_NUM)
    {
        AUD_KDRV_ERROR ("index is not available[%d].\n", index);
        return RET_ERROR;
    }

    basetime.clockbase = (UINT32) (pParamBasetime->ui64ClockBaseTime & TIMESTAMP_MASK_NO_PCR);
    basetime.streambase = (UINT32) (pParamBasetime->ui64StreamBaseTime & TIMESTAMP_MASK_NO_PCR);

    allocMod_INPUTCTRL = ADEC_MODULE_INPUTCTRL_0 + index;
    AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_BASE, allocMod_INPUTCTRL, sizeof (LipsyncCmdSetBase),
        &basetime);

    allocMod_INPUTCTRL = ADEC_MODULE_ES_INPUTCTRL + index;
    AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_BASE, allocMod_INPUTCTRL, sizeof (LipsyncCmdSetBase),
        &basetime);

    AUD_KDRV_NOTI ("basetime(%d) - stream(%10d), clock(%10d)\n", index, basetime.streambase,
        basetime.clockbase);

    return RET_OK;
}

/**
 * Sets PlayToPts for One Frame Decoding.
 * Controls the AV Lipsync function.
 * @see
*/
SINT32 KDRV_AUDIO_SetPlayToPts (UINT32 index, UINT32 pts)
{
    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
    AUD_DEV_INFO_T *devRenEs;
    LipsyncCmdPlayto setPlayTo;

    if (index >= DEV_DEC_NUM)
    {
        int i;

        for (i = 0; i < DEV_DEC_NUM; i++)
        {
            struct aud_renderer_info *info;

            AUD_REN_LOCK ();
            info = _AUDIO_GetRendererInfoIndex (i);
            AUD_REN_UNLOCK ();

            if (info && info->trickSpeed == 1000)
            {
                index = i;
                break;
            }
        }
        if (i == DEV_DEC_NUM)
        {
            AUD_KDRV_ERROR ("all dev are not one frame decode[%d].\n", index);
            return RET_ERROR;
        }
    }

    setPlayTo.time_stamp = pts;

    allocMod_INPUTCTRL = ADEC_MODULE_INPUTCTRL_0 + index;
    AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_PLAYTO, allocMod_INPUTCTRL, sizeof (LipsyncCmdPlayto),
        &setPlayTo);

    // play to pts for es
    devRenEs = AUDIO_RM_GetDeviceIndex (index, LX_AUD_DEV_TYPE_REN, LX_AUD_DEV_OUT_ES);
    if (devRenEs && devRenEs->used == TRUE)
    {
        allocMod_INPUTCTRL = ADEC_MODULE_ES_INPUTCTRL + index;
        AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_PLAYTO, allocMod_INPUTCTRL, sizeof (LipsyncCmdPlayto),
            &setPlayTo);
    }

    AUD_KDRV_NOTI ("ADEC(%d) Play To PTS(%10d)\n", index, setPlayTo.time_stamp);

    return RET_OK;
}


SINT32 KDRV_AUDIO_BufferInitRen (struct aud_renderer_info * info)
{
    ADEC_BUF_T *pWriterStruct = NULL;

    pWriterStruct = _AUDIO_GetRendererWriteStructure (info, info->alloc_dev);
    if (pWriterStruct == NULL)
    {
        AUD_KDRV_ERROR ("Feed : pWriterStruct is NULL !!!\n");
        return RET_ERROR;
    }

    //buffer init : buffer is not flushed if repeat is set previously.
    pWriterStruct->init (pWriterStruct);

    return RET_OK;
}

void KDRV_AUDIO_EnableMSMixer (UINT32 index, BOOLEAN bEnable)
{
    struct aud_renderer_info *info;
    AUD_DEV_INFO_T *alloc_dev;

    AUD_REN_LOCK ();
    alloc_dev = AUDIO_RM_GetDeviceIndex (index, LX_AUD_DEV_TYPE_REN, LX_AUD_DEV_OUT_PCM);
    if (!alloc_dev)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    list_for_each_entry (info, &info_list, list)
    {
        if (info->alloc_dev && info->alloc_dev == alloc_dev)
        {
            _AUDIO_EnableMSMixer (info, bEnable);
            AUD_REN_UNLOCK ();
            return;
        }
    }
    ren_error ("unknown alloc_dev. %p\n", alloc_dev);
    AUD_REN_UNLOCK ();
}

void KDRV_AUDIO_ConnectRenderer_Master (UINT32 index, AUD_DEV_INFO_T * connect_dev)
{
    AUD_RENDER_INFO_T *pRenInfo = NULL;
    AUD_DEV_INFO_T *alloc_dev;
    LX_AUD_RENDER_RTS_PARAM_T *pRtsParam = NULL;

    AUD_REN_LOCK ();

    alloc_dev = AUDIO_RM_GetDeviceIndex (index, LX_AUD_DEV_TYPE_REN, LX_AUD_DEV_OUT_PCM);
    if (!alloc_dev)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    pRenInfo = _AUDIO_GetRendererInfo (alloc_dev);
    if (pRenInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    _AUDIO_ConnectRenderer_Master (pRenInfo, alloc_dev, connect_dev);
    _AUDIO_EnableMSMixer (pRenInfo, TRUE);

    if (pRenInfo->status == AUD_STATUS_START)
    {
        // Stop PCMCVT, INPUTCTRL when running
        pRtsParam = &(pRenInfo->rtsParam);
        if ((pRtsParam->bRTSOnOff == TRUE) && index >= DEV_DEC_NUM)
        {
            AUDIO_IMC_Command (alloc_dev, ADEC_CMD_STOP, ADEC_MOD_TYPE_PCMCVT);
            AUDIO_IMC_Command (alloc_dev, ADEC_CMD_STOP, ADEC_MOD_TYPE_INPUTCTRL);
        }
        AUDIO_IMC_Command (alloc_dev, ADEC_CMD_INIT, ADEC_MOD_TYPE_PCMCVT);
        AUDIO_IMC_Command (alloc_dev, ADEC_CMD_INIT, ADEC_MOD_TYPE_INPUTCTRL);
        AUDIO_IMC_Command (alloc_dev, ADEC_CMD_START, ADEC_MOD_TYPE_PCMCVT);
        AUDIO_IMC_Command (alloc_dev, ADEC_CMD_CONNECT_METADATA, ADEC_MOD_TYPE_PCMCVT);
        AUDIO_IMC_Command (alloc_dev, ADEC_CMD_START, ADEC_MOD_TYPE_INPUTCTRL);
    }
    AUD_REN_UNLOCK ();
}

void KDRV_AUDIO_DisconnectRenderer_Master (UINT32 index, AUD_DEV_INFO_T * connect_dev)
{
    AUD_RENDER_INFO_T *pRenInfo = NULL;
    AUD_DEV_INFO_T *alloc_dev;
    LX_AUD_RENDER_RTS_PARAM_T *pRtsParam = NULL;

    AUD_REN_LOCK ();

    alloc_dev = AUDIO_RM_GetDeviceIndex (index, LX_AUD_DEV_TYPE_REN, LX_AUD_DEV_OUT_PCM);
    if (!alloc_dev)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    pRenInfo = _AUDIO_GetRendererInfo (alloc_dev);
    if (pRenInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    if (pRenInfo->status == AUD_STATUS_START)
    {
        // Do not stop PCMCVT when RTS SW decoding
        pRtsParam = &(pRenInfo->rtsParam);
        if ((pRtsParam->bRTSOnOff == TRUE) && index >= DEV_DEC_NUM)
        {
            AUD_KDRV_PRINT ("Not stopping PCMCVT, INPUTCTRL (RTS SW decoding)\n");
        }
        else
        {
            AUDIO_IMC_Command (alloc_dev, ADEC_CMD_STOP, ADEC_MOD_TYPE_PCMCVT);
            AUDIO_IMC_Command (alloc_dev, ADEC_CMD_STOP, ADEC_MOD_TYPE_INPUTCTRL);
        }
    }

    _AUDIO_EnableMSMixer (pRenInfo, FALSE);
    _AUDIO_DisconnectRenderer_Master (pRenInfo, alloc_dev, connect_dev);
    AUD_REN_UNLOCK ();
}

#ifdef CONNECT_PCMCVT_MIXER0
void KDRV_AUDIO_StartCtrlSrcDAP (UINT32 index)
{
    AUD_RENDER_INFO_T *pRenInfo = NULL;
    LX_AUD_RENDER_PARAM_T *pRenParam = NULL;
    LX_AUD_RENDER_RTS_PARAM_T *pRtsParam = NULL;
    AUD_DEV_INFO_T *pAllocDevInfo = NULL;

    AUD_REN_LOCK ();
    pAllocDevInfo = AUDIO_RM_GetDeviceIndex (index, LX_AUD_DEV_TYPE_REN, LX_AUD_DEV_OUT_PCM);
    if (pAllocDevInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    pRenInfo = _AUDIO_GetRendererInfo (pAllocDevInfo);
    if (pRenInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    pRenParam = &(pRenInfo->renderParam);
    pRtsParam = &(pRenInfo->rtsParam);

    if ((_AUDIO_IsMS12Codec (pRenInfo->decCodecType) == TRUE) && (pRenParam->bSetTrickMode != TRUE)
        && (pRtsParam->bRTSOnOff != TRUE) && (_AUDIO_IsBlueToothOnOff (pRenInfo) != TRUE)
        && (_AUDIO_IsDecDownmixOnOff (pRenInfo) != TRUE)
        && ((pRenParam->input >= LX_AUD_INPUT_HDMI0) && (pRenParam->input <= LX_AUD_INPUT_HDMI3))
        && (pRenInfo->bStartedCtrlSrcDAP == FALSE))
    {
        struct aud_decoder_info *pDecInfo = NULL;
        AUD_DEV_INFO_T *pConnectDevInfo = NULL;
        UINT32 i = 0;
        ADEC_MODULE_ID modInput = ADEC_MODULE_NOT_DEF;
        CtrlsrcCmdSetSrcModule setSrcModule;
        CtrlsrcCmdSetIntInfo setIntInfo;

        setSrcModule.src_module_id = gModPcmcvtDAP;
        AUDIO_IMC_SendCmdParam (CTRLSRC_CMD_SET_SRC_MODULE, ADEC_MODULE_CTRLSRC_DAP,
            sizeof (CtrlsrcCmdSetSrcModule), &setSrcModule);

        for (i = 0; i < pRenInfo->ui32ConnectNum; i++)
        {
            if (pRenInfo->renderConnect[i].devType == LX_AUD_DEV_TYPE_DEC)
                pConnectDevInfo = pRenInfo->renderConnect[i].connect_dev;
        }

        if (pConnectDevInfo == NULL)
        {
            AUD_KDRV_ERROR ("Check pConnectDevInfo[%p] \n", pConnectDevInfo);
            AUD_REN_UNLOCK ();
            return;
        }

        modInput = AUDIO_RM_FindModuleType (pConnectDevInfo, ADEC_MOD_TYPE_SOURCE);
        if (modInput != ADEC_MODULE_NOT_DEF)
        {
            if (modInput == ADEC_MODULE_HDMI_IN_1)
                setIntInfo.RefInt = AUD_INT_HDMIIN1;
            else
                setIntInfo.RefInt = AUD_INT_HDMIIN0;
        }
        else
            setIntInfo.RefInt = AUD_INT_HDMIIN0;

        pDecInfo = KDRV_AUDIO_GetDecoderInfo (pConnectDevInfo);
        if (pDecInfo == NULL)
        {
            AUD_KDRV_ERROR ("Check pDecInfo[%p] \n", pDecInfo);
            AUD_REN_UNLOCK ();
            return;
        }

        setIntInfo.RefIntFs = pDecInfo->hdmiInputClock;

        // change AUD_INT_PCM(speaker) to AUD_INT_PCMSUB(HP)
        setIntInfo.TarInt = AUD_INT_PCMSUB;
        setIntInfo.TarIntFs = LX_AUD_SAMPLING_FREQ_48_KHZ;      // MIXED_IP_AUDIO_GetSpeakerFreq ()

        AUDIO_IMC_SendCmdParam (CTRLSRC_CMD_SET_INTINFO, ADEC_MODULE_CTRLSRC_DAP,
            sizeof (CtrlsrcCmdSetIntInfo), &setIntInfo);
        AUDIO_IMC_SendCmd (ADEC_CMD_START, ADEC_MODULE_CTRLSRC_DAP);
        pRenInfo->bStartedCtrlSrcDAP = TRUE;
    }
    AUD_REN_UNLOCK ();
}

void KDRV_AUDIO_StopCtrlSrcDAP (UINT32 index)
{
    AUD_RENDER_INFO_T *pRenInfo = NULL;
    AUD_DEV_INFO_T *pAllocDevInfo = NULL;

    AUD_REN_LOCK ();
    pAllocDevInfo = AUDIO_RM_GetDeviceIndex (index, LX_AUD_DEV_TYPE_REN, LX_AUD_DEV_OUT_PCM);
    if (pAllocDevInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    pRenInfo = _AUDIO_GetRendererInfo (pAllocDevInfo);
    if (pRenInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    if (pRenInfo->bStartedCtrlSrcDAP == TRUE)
    {
        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, ADEC_MODULE_CTRLSRC_DAP);
        pRenInfo->bStartedCtrlSrcDAP = FALSE;
    }
    AUD_REN_UNLOCK ();
}
#endif

void KDRV_AUDIO_StopRenderer (UINT32 index, LX_AUD_DEV_OUT_TYPE_T devOutType)
{
    AUD_RENDER_INFO_T *pRenInfo = NULL;
    AUD_DEV_INFO_T *pAllocDevInfo = NULL;

    AUD_REN_LOCK ();
    pAllocDevInfo = AUDIO_RM_GetDeviceIndex (index, LX_AUD_DEV_TYPE_REN, devOutType);
    if (pAllocDevInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    pRenInfo = _AUDIO_GetRendererInfo (pAllocDevInfo);
    if (pRenInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    _AUDIO_StopRenderer (pRenInfo);
    AUD_REN_UNLOCK ();
}

void KDRV_AUDIO_FlushRenderer (UINT32 index, LX_AUD_DEV_OUT_TYPE_T devOutType)
{
    AUD_RENDER_INFO_T *pRenInfo = NULL;
    AUD_DEV_INFO_T *pAllocDevInfo = NULL;

    AUD_REN_LOCK ();
    pAllocDevInfo = AUDIO_RM_GetDeviceIndex (index, LX_AUD_DEV_TYPE_REN, devOutType);
    if (pAllocDevInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    pRenInfo = _AUDIO_GetRendererInfo (pAllocDevInfo);
    if (pRenInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    _AUDIO_FlushRenderer (pRenInfo);
    AUD_REN_UNLOCK ();
}

void KDRV_AUDIO_StartRenderer (UINT32 index, LX_AUD_DEV_OUT_TYPE_T devOutType)
{
    AUD_RENDER_INFO_T *pRenInfo = NULL;
    AUD_DEV_INFO_T *pAllocDevInfo = NULL;

    AUD_REN_LOCK ();
    pAllocDevInfo = AUDIO_RM_GetDeviceIndex (index, LX_AUD_DEV_TYPE_REN, devOutType);
    if (pAllocDevInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    pRenInfo = _AUDIO_GetRendererInfo (pAllocDevInfo);
    if (pRenInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    _AUDIO_StartRenderer (pRenInfo);
    AUD_REN_UNLOCK ();
}

void KDRV_AUDIO_SetInputCtrlVolume (UINT32 index, UINT32 volume)
{
    AUD_RENDER_INFO_T *pRenInfo = NULL;
    AUD_DEV_INFO_T *pAllocDevInfo = NULL;

    AUD_REN_LOCK ();
    pAllocDevInfo = AUDIO_RM_GetDeviceIndex (index, LX_AUD_DEV_TYPE_REN, LX_AUD_DEV_OUT_PCM);
    if (pAllocDevInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    pRenInfo = _AUDIO_GetRendererInfo (pAllocDevInfo);
    if (pRenInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    _AUDIO_SetInputCtrlVolume (pRenInfo, volume);
    AUD_REN_UNLOCK ();
}

void KDRV_AUDIO_SetInputCtrlVolumeWithDb (UINT32 index, UINT32 volume, SINT32 dbVolume)
{
    AUD_RENDER_INFO_T *pRenInfo = NULL;
    AUD_DEV_INFO_T *pAllocDevInfo = NULL;

    AUD_REN_LOCK ();
    pAllocDevInfo = AUDIO_RM_GetDeviceIndex (index, LX_AUD_DEV_TYPE_REN, LX_AUD_DEV_OUT_PCM);
    if (pAllocDevInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    pRenInfo = _AUDIO_GetRendererInfo (pAllocDevInfo);
    if (pRenInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    _AUDIO_SetInputCtrlVolumeWithDb (pRenInfo, volume, dbVolume);
    AUD_REN_UNLOCK ();
}

void KDRV_AUDIO_SetEaseVolume (UINT32 index, UINT32 volume, UINT32 duration, UINT32 easeType)
{
    AUD_RENDER_INFO_T *pRenInfo = NULL;
    AUD_DEV_INFO_T *pAllocDevInfo = NULL;

    AUD_REN_LOCK ();
    pAllocDevInfo = AUDIO_RM_GetDeviceIndex (index, LX_AUD_DEV_TYPE_REN, LX_AUD_DEV_OUT_PCM);
    if (pAllocDevInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    pRenInfo = _AUDIO_GetRendererInfo (pAllocDevInfo);
    if (pRenInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    _AUDIO_SetEaseVolume (pRenInfo, volume, duration, easeType);
    AUD_REN_UNLOCK ();
}

void KDRV_AUDIO_SetOutputMute (UINT32 index, UINT32 mute)
{
    AUD_RENDER_INFO_T *pRenInfo = NULL;
    AUD_DEV_INFO_T *pAllocDevInfo = NULL;

    AUD_REN_LOCK ();
    pAllocDevInfo = AUDIO_RM_GetDeviceIndex (index, LX_AUD_DEV_TYPE_REN, LX_AUD_DEV_OUT_PCM);
    if (pAllocDevInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    pRenInfo = _AUDIO_GetRendererInfo (pAllocDevInfo);
    if (pRenInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    _AUDIO_SetOutputMute (pRenInfo, mute);
    AUD_REN_UNLOCK ();
}

void KDRV_AUDIO_SetInputCtrlMute (UINT32 index, UINT32 mute, LX_AUD_DEV_OUT_TYPE_T devOutType)
{
    AUD_RENDER_INFO_T *pRenInfo = NULL;
    AUD_DEV_INFO_T *pAllocDevInfo = NULL;

    AUD_REN_LOCK ();
    pAllocDevInfo = AUDIO_RM_GetDeviceIndex (index, LX_AUD_DEV_TYPE_REN, devOutType);
    if (pAllocDevInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    pRenInfo = _AUDIO_GetRendererInfo (pAllocDevInfo);
    if (pRenInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    _AUDIO_SetInputCtrlMute (pRenInfo, mute);
    AUD_REN_UNLOCK ();
}

void KDRV_AUDIO_SetInputCtrlDelay (UINT32 index, UINT32 delay, LX_AUD_DEV_OUT_TYPE_T devOutType)
{
    AUD_RENDER_INFO_T *pRenInfo = NULL;
    AUD_DEV_INFO_T *pAllocDevInfo = NULL;

    AUD_REN_LOCK ();
    pAllocDevInfo = AUDIO_RM_GetDeviceIndex (index, LX_AUD_DEV_TYPE_REN, devOutType);
    if (pAllocDevInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    pRenInfo = _AUDIO_GetRendererInfo (pAllocDevInfo);
    if (pRenInfo == NULL)
    {
        AUD_REN_UNLOCK ();
        return;
    }

    _AUDIO_SetInputCtrlDelay (pRenInfo, delay);
    AUD_REN_UNLOCK ();
}

unsigned int KDRV_AUDIO_PollRenderer (struct file *filp, struct poll_table_struct *pt)
{
    struct aud_renderer_info *info = filp->private_data;
    unsigned int ret = 0;
    ADEC_BUF_T *buf;
    struct aud_buf_cfg *buf_cfg;

    if (!info->alloc_dev)
    {
        ren_error ("no dev\n");
        return POLLERR;
    }

    /* poll event */
    poll_wait (filp, &info->alloc_dev->event_wq, pt);
    if (info->alloc_dev->event_msg)
        ret |= POLLIN | POLLRDNORM;

    /* poll buffer */
    poll_wait (filp, &info->alloc_dev->buf_wq, pt);
    AUD_REN_LOCK ();
    buf = _AUDIO_GetRendererWriteStructure (info, info->alloc_dev);

    buf_cfg = buf ? buf->parent : NULL;
    if (buf_cfg)
    {
        unsigned int free_au;

        free_au = buf->get_max_au (buf) - buf->get_au_cnt (buf);
        if (free_au > 1)
            ret |= POLLOUT | POLLWRNORM;
    }
    AUD_REN_UNLOCK ();

    return ret;
}

EXPORT_SYMBOL (KDRV_AUDIO_M16Bx_GetBasetime);
EXPORT_SYMBOL (KDRV_AUDIO_SetBasetime);
EXPORT_SYMBOL (KDRV_AUDIO_SetPlayToPts);
