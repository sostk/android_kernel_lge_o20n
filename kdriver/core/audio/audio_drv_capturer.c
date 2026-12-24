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



/** @file	audio_kdrv_capturer.c
 *
 *  main driver implementation for  audio capturer device.
 *  audio capturer device will teach you how to make device driver with new platform.
 *
 *  author	wonchang.shin (wonchang.shin@lge.com)
 *  version	0.1
 *  date		2012.04.25
 *  note		Additional information.
 *
 *  @addtogroup lg1150_audio
 *	@{
 */


#include <linux/mutex.h>

#include "audio_cfg.h"
#include "audio_drv_hal_mixedIP.h"
#include "audio_drv_hal.h"
#include "audio_drv.h"
#include "audio_buffer.h"
#include "audio_imc_func.h"

#include "buffer/adec_buf.h"

#include "audio_drv_master.h"
#include "audio_drv_manager.h"
#include "audio_drv_renderer.h"
#include "audio_drv_capturer.h"

#include "audio_kapi_capturer.h"

#include "log.h"

logm_define (aud_captur, log_level_noti);
#define trace(fmt,args...)	logm_trace(aud_captur,fmt,##args)
#define debug(fmt,args...)	logm_debug(aud_captur,fmt,##args)
#define info(fmt,args...)	logm_info(aud_captur,fmt,##args)
#define noti(fmt,args...)	logm_noti(aud_captur,fmt,##args)
#define error(fmt,args...)	logm_error(aud_captur,fmt,##args)

static DEFINE_MUTEX (_cap_lock);

#define AUD_PCM_1SEC		(48000*2*2*1)   ///< 1 second PCM audio data(48Khz * 16 bits * 2 channel * 1 second)
#define AUD_PCM_200MSEC		(AUD_PCM_1SEC/5)        ///< 200 mseconds PCM audio data

#define AUD_CAP_LOCK()		mutex_lock(&_cap_lock)
#define AUD_CAP_UNLOCK()	mutex_unlock(&_cap_lock)

#ifdef USE_BUF_LOCK
#define AUD_CAP_BUF_LOCK()	mutex_lock(&_cap_lock)
#define AUD_CAP_BUF_UNLOCK()	mutex_unlock(&_cap_lock)
#else
#define AUD_CAP_BUF_LOCK()
#define AUD_CAP_BUF_UNLOCK()
#endif

#define RET_OK_NO_AU_DATA	1       ///< success

extern LX_AUD_KDRV_T g_AudKdrv;
extern bool gbUseNewModule;
extern ADEC_MODULE_ID gModSE;
extern ADEC_MODULE_ID gModBTSE;

ADEC_MODULE_ID gModPcmcvtPcmRen = ADEC_MODULE_NOT_DEF;
int gAcmodPcmcvtPcmRen = 2;
int gInChPcmcvtPcmRen = 2;
int gOutChPcmcvtPcmRen = 2;

struct aud_capturer_info
{
    struct list_head list;

    LX_AUD_CAPTURE_PARAM_T capParam;
    AUD_CONNECT_T captureConnect;       // For Reset Recovery
    AUD_STATUS_T status;
    UINT32 ui32Volume;          // volume
    UINT32 outSamplingFreq;     // output sampling frequency for WiSA
    UINT32 bResetting;          // For Reset Recovery
    BOOLEAN bClosed;
    BOOLEAN free_on_close;      ///< used in alsa driver
    struct aud_dev_info *alloc_dev;
};

static LIST_HEAD (info_list);
static DEFINE_MUTEX (info_list_lock);

/**
 * open handler for audio Capture device
 *
 */
SINT32 KDRV_AUDIO_OpenCapture (struct inode *inode, struct file *filp)
{
    struct aud_capturer_info *info;

    info ("\n");

    filp->private_data = kcalloc (1, sizeof (struct aud_capturer_info), GFP_KERNEL);
    if (!filp->private_data)
    {
        error ("no mem\n");
        return -ENOMEM;
    }

    info = filp->private_data;
    info->alloc_dev = AUDIO_RM_AllocDev (LX_AUD_DEV_TYPE_CAP, DEFAULT_DEV_INDEX);
    if (!info->alloc_dev)
    {
        kfree (filp->private_data);
        error ("no capturer dev\n");
        return RET_ERROR;
    }
    info->ui32Volume = 0xFFFFFFFF;
    info->outSamplingFreq = LX_AUD_SAMPLING_FREQ_NONE;
    info->status = AUD_STATUS_NONE;
    info->bClosed = FALSE;

    mutex_lock (&info_list_lock);
    list_add (&info->list, &info_list);
    mutex_unlock (&info_list_lock);

    return 0;
}

struct aud_capturer_info *AUDIO_OpenCapture (struct aud_capturer_info *info)
{
    AUD_CAP_LOCK ();

    if (!info)
    {
        info = kcalloc (1, sizeof (struct aud_capturer_info), GFP_KERNEL);
        if (!info)
        {
            AUD_CAP_UNLOCK ();
            error ("no mem\n");
            return NULL;
        }
        mutex_lock (&info_list_lock);
        list_add (&info->list, &info_list);
        mutex_unlock (&info_list_lock);
        info->free_on_close = TRUE;
    }

    info->alloc_dev = AUDIO_RM_AllocDev (LX_AUD_DEV_TYPE_CAP, DEFAULT_DEV_INDEX);
    if (!info->alloc_dev)
    {
        if (info->free_on_close)
        {
            mutex_lock (&info_list_lock);
            list_del (&info->list);
            mutex_unlock (&info_list_lock);
            kfree (info);
        }
        AUD_CAP_UNLOCK ();
        error ("no capturer dev\n");
        return NULL;
    }
    info->ui32Volume = 0xFFFFFFFF;
    info->status = AUD_STATUS_NONE;
    info->bClosed = FALSE;

    AUD_CAP_UNLOCK ();

    return info;
}

/**
 * close handler for audio Capture device
 *
 */
SINT32 KDRV_AUDIO_CloseCapture (struct inode * inode, struct file * filp)
{
    struct aud_capturer_info *info = filp->private_data;

    info ("\n");

    if (info->alloc_dev)
    {
        AUDIO_CloseCapture (info);
    }
    if (info->alloc_dev)
    {
        AUDIO_RM_FreeDev (info->alloc_dev);
        info->alloc_dev = NULL;
    }

    mutex_lock (&info_list_lock);
    list_del (&info->list);
    mutex_unlock (&info_list_lock);

    kfree (filp->private_data);

    return 0;
}

int AUDIO_CloseCapture (struct aud_capturer_info *info)
{
    AUD_DEV_INFO_T *alloc_dev;
    ADEC_MODULE_ID allocMod_SRC = ADEC_MODULE_NOT_DEF;

    if (info->alloc_dev)
        AUDIO_IMC_RemoveAllEvent (info->alloc_dev);

    AUD_CAP_LOCK ();

    if (info->bClosed == TRUE)
    {
        AUD_KDRV_PRINT (" already closed. \n");
        AUD_CAP_UNLOCK ();
        return 0;
    }

    info ("free capturer %d\n", info->alloc_dev->index);

    alloc_dev = info->alloc_dev;

    if (alloc_dev)
        AUDIO_CM_DisconnectAllModules (alloc_dev);

    // Initialize SRC
    allocMod_SRC = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_PCMCVT);
    if (allocMod_SRC != ADEC_MODULE_NOT_DEF)
    {
        PcmcvtCmdSetGain srcSetGain;
        PcmcvtCmdSetOutSample srcOutSample;

        srcSetGain.GainEnable = 0;
        srcSetGain.Gain = 0xFFFFFFFF;
        AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_GAIN, allocMod_SRC,
            sizeof (PcmcvtCmdSetGain), &srcSetGain);

        info->ui32Volume = 0xFFFFFFFF;
        info->outSamplingFreq = LX_AUD_SAMPLING_FREQ_NONE;

        srcOutSample.samples = 256;
        AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_OUT_SAMPLE, allocMod_SRC,
            sizeof (PcmcvtCmdSetOutSample), &srcOutSample);
    }

    if (info->capParam.capInput == LX_AUD_CAPTURE_INPUT_PCMREN)
        gModPcmcvtPcmRen = ADEC_MODULE_NOT_DEF;

    AUDIO_RM_ReleaseDev (alloc_dev);
    info->bClosed = TRUE;

    if (info->free_on_close)
    {
        AUDIO_RM_FreeDev (info->alloc_dev);
        info->alloc_dev = NULL;

        mutex_lock (&info_list_lock);
        list_del (&info->list);
        mutex_unlock (&info_list_lock);

        kfree (info);
    }

    AUD_CAP_UNLOCK ();

    return 0;
}


/**
 * ioctl handler for audio Capture device.
 *
 *
 * note: if you have some critial data, you should protect them using semaphore or spin lock.
 */
long KDRV_AUDIO_IoctlCapture (struct file *filp, unsigned int cmd, unsigned long arg)
{
    SINT32 retVal = 0;
    SINT32 err = 0;
    struct aud_capturer_info *info = filp->private_data;

    /*
     * check if IOCTL command is valid or not.
     * - if magic value doesn't match, return error (-ENOTTY)
     * - if command is out of range, return error (-ENOTTY)
     *
     * note) -ENOTTY means "Inappropriate ioctl for device.
     */
    if (_IOC_TYPE (cmd) != AUD_CAP_IOC_MAGIC)
    {
        DBG_PRINT_WARNING ("invalid magic. magic=0x%02X\n", _IOC_TYPE (cmd));
        return -ENOTTY;
    }
    if (_IOC_NR (cmd) > AUD_CAP_IOC_MAXNR)
    {
        DBG_PRINT_WARNING ("out of ioctl command. cmd_idx=%d\n", _IOC_NR (cmd));
        return -ENOTTY;
    }

    /*
     * check if user memory is valid or not.
     * if memory can't be accessed from kernel, return error (-EFAULT)
     */
    if (_IOC_DIR (cmd) & _IOC_READ)
        err = !access_ok (VERIFY_WRITE, (void __user *) arg, _IOC_SIZE (cmd));
    else if (_IOC_DIR (cmd) & _IOC_WRITE)
        err = !access_ok (VERIFY_READ, (void __user *) arg, _IOC_SIZE (cmd));
    if (err)
    {
        DBG_PRINT_WARNING
            ("memory access error. cmd_idx=%d, rw=%c%c, memptr=%p\n",
            _IOC_NR (cmd), (_IOC_DIR (cmd) & _IOC_READ) ? 'r' : '-',
            (_IOC_DIR (cmd) & _IOC_WRITE) ? 'w' : '-', (void *) arg);
        return -EFAULT;
    }

    AUD_KDRV_TRACE ("cmd = %08X (cmd_idx=%d)\n", cmd, _IOC_NR (cmd));

    switch (cmd)
    {
        case AUD_CAP_IO_START:
        {
            AUD_KDRV_TRACE ("[AUD_CAP_IO_START] Called\n");
            AUDIO_StartCapturer (info);
            retVal = RET_OK;
            break;
        }

        case AUD_CAP_IO_STOP:
        {
            AUD_KDRV_TRACE ("[AUD_CAP_IO_STOP] Called\n");
            AUDIO_StopCapturer (info);
            retVal = RET_OK;
            break;
        }

        case AUD_CAP_IO_FLUSH:
        {
            AUD_KDRV_TRACE ("[AUD_CAP_IO_FLUSH] Called\n");
            AUDIO_FlushCapturer (info);
            retVal = RET_OK;
            break;
        }

        case AUD_CAP_IOW_SET_VOLUME:
        {
            UINT32 capVolume;

            AUD_KDRV_TRACE ("[AUD_CAP_IOW_SET_VOLUME] Called\n");

            if (copy_from_user (&capVolume, (void __user *) arg, sizeof (UINT32)))
                return RET_ERROR;

            retVal = AUDIO_SetCaptureVolume (info, capVolume);
            break;
        }

        case AUD_CAP_IOW_SET_PARAM:
        {
            LX_AUD_CAPTURE_PARAM_T capParam;

            AUD_KDRV_TRACE ("[AUD_CAP_IOW_SET_PARAM] Called\n");

            if (copy_from_user (&capParam, (void __user *) arg, sizeof (LX_AUD_CAPTURE_PARAM_T)))
                return RET_ERROR;

            retVal = AUDIO_SetCaptureParam (info, &capParam);
            break;
        }

        case AUD_CAP_IOR_GET_CAPTURED_INFO:
        {
            LX_AUD_CAPTURE_CAPTURED_INFO_T capInfo;

            AUD_KDRV_TRACE ("[AUD_CAP_IOR_GET_CAPTURED_INFO] Called\n");

            retVal = AUDIO_GetCapturedInfo (info, &capInfo);
            if (retVal != RET_OK)
                return RET_ERROR;

            if (copy_to_user ((void *) arg, (void *) &capInfo,
                    sizeof (LX_AUD_CAPTURE_CAPTURED_INFO_T)))
                return RET_ERROR;
            break;
        }

        case AUD_CAP_IOWR_GET_CAPTURED_DATA:
        {
            LX_AUD_CAPTURE_CAPTURED_DATA_T capData;

            AUD_KDRV_TRACE ("[AUD_CAP_IOWR_GET_CAPTURED_DATA] Called\n");

            if (copy_from_user (&capData, (void __user *) arg,
                    sizeof (LX_AUD_CAPTURE_CAPTURED_DATA_T)))
                return RET_ERROR;

            retVal = AUDIO_GetCapturedData (info, &capData);
            if (retVal != RET_OK)
                return RET_ERROR;

            if (copy_to_user ((void *) arg, (void *) &capData,
                    sizeof (LX_AUD_CAPTURE_CAPTURED_DATA_T)))
                return RET_ERROR;
            break;
        }

        case AUD_CAP_IOR_GET_KDRV_HANDLE:
        {
            AUD_KDRV_TRACE ("[AUD_CAP_IOW_GET_KDRV_HANDLE] Called\n");

            if (copy_to_user ((void *) arg, (void *) &(info->alloc_dev->dev), sizeof (UINT32)))
                return RET_ERROR;
            break;
        }

        case AUD_CAP_IOW_CONNECT:
        {
            UINT32 connectDev;
            AUD_DEV_INFO_T *connect_dev;

            AUD_KDRV_TRACE ("[AUD_CAP_IOW_CONNECT] Called\n");

            if (copy_from_user (&connectDev, (void __user *) arg, sizeof (UINT32)))
                return RET_ERROR;

            connect_dev = AUDIO_RM_GetDevInfo (connectDev);
            if (!connect_dev)
            {
                error ("null connect_dev from %x\n", connectDev);
                return RET_ERROR;
            }

            retVal = AUDIO_ConnectCapturer (info, connect_dev);
            break;
        }

        case AUD_CAP_IOW_DISCONNECT:
        {
            UINT32 disconnectDev;
            AUD_DEV_INFO_T *disconnect_dev;

            AUD_KDRV_TRACE ("[AUD_CAP_IOW_DISCONNECT] Called\n");

            if (copy_from_user (&disconnectDev, (void __user *) arg, sizeof (UINT32)))
                return RET_ERROR;

            disconnect_dev = AUDIO_RM_GetDevInfo (disconnectDev);
            if (!disconnect_dev)
            {
                error ("unknown disconnect dev. %d\n", disconnectDev);
                return RET_ERROR;
            }

            retVal = AUDIO_DisconnectCapturer (info, disconnect_dev);
            break;
        }

        case AUD_CAP_IO_CLOSE_DEVICE:
        {
            AUD_KDRV_TRACE ("[AUD_CAP_IO_CLOSE_DEVICE] Called\n");
            retVal = AUDIO_CloseCapture (info);
            break;
        }

        case AUD_CAP_IOW_SET_OUT_SAMPLING_FREQ:
        {
            UINT32 capSamplingFreq;

            AUD_KDRV_TRACE ("[AUD_CAP_IOW_SET_OUT_SAMPLING_FREQ] Called\n");

            if (copy_from_user (&capSamplingFreq, (void __user *) arg, sizeof (UINT32)))
                return RET_ERROR;

            retVal = AUDIO_SetCaptureOutSamplingFreq (info, capSamplingFreq);
            break;
        }

        default:
        {
            /* redundant check but it seems more readable */
            DBG_PRINT_ERROR ("Invalid IOCTL Call!!!\n");
            retVal = RET_INVALID_IOCTL;
            break;
        }
    }

    return retVal;
}

#ifdef CONFIG_COMPAT
long KDRV_AUDIO_CompatIoctlCapture (struct file *filp, unsigned int cmd, unsigned long arg)
{
    long ret;

    switch (cmd)
    {
        case AUD_CAP_IOWR_GET_CAPTURED_DATA:
        {
            LX_AUD_CAPTURE_CAPTURED_DATA_T arg_buf;

            ret =
                copy_from_user (&arg_buf, (void __user *) arg,
                sizeof (LX_AUD_CAPTURE_CAPTURED_DATA_T));
            if (ret)
            {
                return -EINVAL;
            }

            arg_buf.pBuffer = compat_ptr (arg_buf.compat_pBuffer);

            ret =
                copy_to_user ((void __user *) arg, &arg_buf,
                sizeof (LX_AUD_CAPTURE_CAPTURED_DATA_T));
            if (ret)
            {
                return -EINVAL;
            }

            break;
        }
        default:
            break;
    }

    ret = KDRV_AUDIO_IoctlCapture (filp, cmd, arg);

    return ret;
}
#endif

/**
 * Set SRC format.
 *
 * @param 	allocMod		[in] a allocated SRC module.
 * @param 	sampleFreq		[in] sampling frequency.
 * @param 	numOfChannel	[in] the number of channels.
 * @param 	bitPerSample	[in] the bit per a sample.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		AUDIO_ConnectCapturer()
 */
static void
_AUDIO_SetSRCFormatForCatupre (UINT32 allocMod,
    LX_AUD_PCM_FORMAT_T * pInPcmFormat, LX_AUD_PCM_FORMAT_T * pOutPcmFormat)
{
    PcmcvtCmdSetAllfmt srcSetFmt;
    PcmcvtCmdSetOverProtect srcOverProtect;
    PcmcvtCmdSetOutSample srcOutSample;
    PcmcvtCmdSetSrcRunningMode runMode;

    srcSetFmt.InFs = pInPcmFormat->samplingFreq;
    srcSetFmt.InCh = pInPcmFormat->ui32NumOfChannel;
    srcSetFmt.InFormat = pInPcmFormat->ui32BitPerSample;
    srcSetFmt.InEndian = pInPcmFormat->endianType;
    srcSetFmt.InSigned = pInPcmFormat->signedType;
    srcSetFmt.OutFs = pOutPcmFormat->samplingFreq;
    srcSetFmt.OutCh = pOutPcmFormat->ui32NumOfChannel;
    srcSetFmt.OutFormat = pOutPcmFormat->ui32BitPerSample;

    AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_ALLFMT, allocMod,
        sizeof (PcmcvtCmdSetAllfmt), &srcSetFmt);

    srcOverProtect.over_protect = USE_OVERFLOW_PROTECTION;
    AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_OVERPROTECT, allocMod,
        sizeof (PcmcvtCmdSetOverProtect), &srcOverProtect);

    if (pOutPcmFormat->samplingFreq == LX_AUD_SAMPLING_FREQ_16_KHZ)
    {
        srcOutSample.samples = 64;
        AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_OUT_SAMPLE, allocMod,
            sizeof (PcmcvtCmdSetOutSample), &srcOutSample);

        runMode.mode = 1;
        AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_SRC_RUNNING_MODE, allocMod,
            sizeof (PcmcvtCmdSetSrcRunningMode), &runMode);
    }
    else if (pOutPcmFormat->samplingFreq == LX_AUD_SAMPLING_FREQ_11_025KHZ)
    {
        srcOutSample.samples = 32;
        AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_OUT_SAMPLE, allocMod,
            sizeof (PcmcvtCmdSetOutSample), &srcOutSample);
    }

    return;
}

/**
 * Start Capturer.
 *
 * @param 	allocDev		[in] a allocated capture device.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_RestartCapturer()
 */
SINT32 AUDIO_StartCapturer (struct aud_capturer_info * info)
{
    UINT32 i;

    AUD_CAP_LOCK ();

    for (i = 0; i < info->alloc_dev->numMod; i++)
    {
        ADEC_MODULE_ID modId = ADEC_MODULE_NOT_DEF;

        if (info->alloc_dev->pModInfo[i] != NULL)
            modId = info->alloc_dev->pModInfo[i]->mod;

        if (modId != ADEC_MODULE_NOT_DEF
            && (modId < ADEC_MODULE_EXT_BUF_0 || modId > ADEC_MODULE_EXT_BUF_14))
        {
            AUDIO_IMC_SendCmd (ADEC_CMD_INIT, modId);
            AUDIO_IMC_SendCmd (ADEC_CMD_START, modId);
        }
    }

    info->status = AUD_STATUS_START;

    AUD_CAP_UNLOCK ();

    return RET_OK;
}

/**
 * Stop Capturer.
 *
 * @param 	allocDev		[in] a allocated capture device.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_ResetCapturer()
 */
SINT32 AUDIO_StopCapturer (struct aud_capturer_info * info)
{
    UINT32 i;

    AUD_CAP_LOCK ();

    for (i = 0; i < info->alloc_dev->numMod; i++)
    {
        ADEC_MODULE_ID modId = ADEC_MODULE_NOT_DEF;

        if (info->alloc_dev->pModInfo[i] != NULL)
            modId = info->alloc_dev->pModInfo[i]->mod;

        if (modId != ADEC_MODULE_NOT_DEF
            && (modId < ADEC_MODULE_EXT_BUF_0 || modId > ADEC_MODULE_EXT_BUF_14))
            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, modId);
    }

    info->status = AUD_STATUS_STOP;

    AUD_CAP_UNLOCK ();

    return RET_OK;
}

/**
 * callback function to update flush information.
 */
static SINT32 _AUDIO_FlushEventCb (void *_param, int _paramLen, void *_cbParam)
{
    struct aud_capturer_info *info = _cbParam;
    ADEC_BUF_T *pCapReader = NULL;

    if (!info->alloc_dev)
    {
        error ("no dev\n");
        return RET_ERROR;
    }

    info ("Cap(%d) received flush event\n", info->alloc_dev->dev);

    AUD_CAP_LOCK ();
    pCapReader = AUDIO_SearchBufferWriter (info->alloc_dev, FALSE);
    if (pCapReader == NULL)
    {
        AUD_KDRV_ERROR ("pCapReader is NULL.\n");
        AUD_CAP_UNLOCK ();
        return RET_ERROR;
    }
    AUD_CAP_UNLOCK ();

    AUD_CAP_BUF_LOCK ();
    pCapReader->flush_data (pCapReader->get_used_size (pCapReader), pCapReader);
    AUD_CAP_BUF_UNLOCK ();

    return RET_OK;
}

/**
 * Flush Capturer.
 *
 * @param 	allocDev		[in] a allocated capture device.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_ResetCapturer()
 */
SINT32 AUDIO_FlushCapturer (struct aud_capturer_info * info)
{
    UINT32 i;
    ADEC_BUF_T *pCapReader = NULL;

    AUD_CAP_LOCK ();

    for (i = 0; i < info->alloc_dev->numMod; i++)
    {
        ADEC_MODULE_ID modId = ADEC_MODULE_NOT_DEF;

        if (info->alloc_dev->pModInfo[i] != NULL)
            modId = info->alloc_dev->pModInfo[i]->mod;

        if (modId != ADEC_MODULE_NOT_DEF)
        {
            ImcCmdFlushParam flushParam;
            AUD_MOD_INFO_T *mod_info = AUDIO_RM_GetModuleInfo (modId);
            AUD_STATUS_T prev_status = AUD_STATUS_NONE;

            if (mod_info != NULL)
                prev_status = mod_info->status;

            memset (&flushParam, 0, sizeof (ImcCmdFlushParam));
            flushParam.num_of_port = 1;
            flushParam.port_list[0] = MOD_IN_PORT (0);

            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, modId);
            AUDIO_IMC_SendCmdParam (ADEC_CMD_FLUSH, modId, sizeof (ImcCmdFlushParam), &flushParam);
            if (prev_status == AUD_STATUS_START)
                AUDIO_IMC_SendCmd (ADEC_CMD_START, modId);
        }
    }

    // Buffer flush
    pCapReader = AUDIO_SearchBufferWriter (info->alloc_dev, FALSE);
    if (pCapReader == NULL)
    {
        AUD_KDRV_ERROR ("pCapReader is NULL.\n");
        goto flush_error;
    }

    AUD_CAP_UNLOCK ();

    AUD_CAP_BUF_LOCK ();
    pCapReader->flush_data (pCapReader->get_used_size (pCapReader), pCapReader);
    AUD_CAP_BUF_UNLOCK ();

    return RET_OK;

  flush_error:
    AUD_CAP_UNLOCK ();
    return RET_ERROR;
}

/**
 * Sets volume for capturer.
 * Controls the volume function.
 * @see
*/
SINT32 AUDIO_SetCaptureVolume (struct aud_capturer_info * info, UINT32 volume)
{
    ADEC_MODULE_ID allocMod_SRC = ADEC_MODULE_NOT_DEF;

    allocMod_SRC = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_PCMCVT);
    if (allocMod_SRC != ADEC_MODULE_NOT_DEF)
    {
        PcmcvtCmdSetGain srcSetGain;

        srcSetGain.GainEnable = 1;
        srcSetGain.Gain = volume;
        AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_GAIN, allocMod_SRC,
            sizeof (PcmcvtCmdSetGain), &srcSetGain);
    }

    info->ui32Volume = volume;

    AUD_KDRV_PRINT ("vol %x \n", volume);
    return RET_OK;
}

/**
 * Set sampling frequency for capturer.
 * Controls the sampling frequency function.
 * @see
*/
SINT32 AUDIO_SetCaptureOutSamplingFreq (struct aud_capturer_info * info, UINT32 samplingFreq)
{
    ADEC_MODULE_ID allocMod_SRC = ADEC_MODULE_NOT_DEF;

    allocMod_SRC = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_PCMCVT);
    if (allocMod_SRC != ADEC_MODULE_NOT_DEF)
    {
        PcmcvtCmdSetOutFs srcSetOutputFs;

        srcSetOutputFs.OutFs = samplingFreq;
        AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_OUT_FS, allocMod_SRC,
            sizeof (PcmcvtCmdSetOutFs), &srcSetOutputFs);
    }

    info->outSamplingFreq = samplingFreq;

    info ("samplingFreq %x \n", samplingFreq);
    return RET_OK;
}

SINT32 AUDIO_SetCaptureGenerateLFE (struct aud_capturer_info * info, bool on_off)
{
    ADEC_MODULE_ID allocMod_SRC = ADEC_MODULE_NOT_DEF;

    allocMod_SRC = AUDIO_RM_FindModuleType (info->alloc_dev, ADEC_MOD_TYPE_PCMCVT);
    if (allocMod_SRC != ADEC_MODULE_NOT_DEF)
    {
        PcmcvtCmdSetGenerateLFE setParam = { };

        setParam.b_generate_lfe = on_off;

        AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_GENERATE_LFE, allocMod_SRC,
            sizeof (PcmcvtCmdSetGenerateLFE), &setParam);
    }

    AUD_KDRV_PRINT ("generate LFE : %d \n", on_off);
    return RET_OK;
}

static SINT32
_AUDIO_ConnectCapturer_Encoder (struct aud_capturer_info *info, AUD_DEV_INFO_T * connect_dev)
{
    SINT32 retVal = RET_OK;

    ADEC_MODULE_ID outMod = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID inMod = ADEC_MODULE_NOT_DEF;

    outMod = AUDIO_CM_FindTailModule (connect_dev);
    if (outMod == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_FindTailModule(%p) failed. \n", connect_dev);
        return RET_ERROR;
    }

    inMod = AUDIO_CM_FindHeadModule (info->alloc_dev);
    if (inMod == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_FindHeadModule(%p) failed. \n", info->alloc_dev);
        return RET_ERROR;
    }

    retVal = AUDIO_CM_ConnectModules (info->alloc_dev, outMod, inMod, AUD_BUFFER_TYPE_CAPB);
    if (retVal < RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_ConnecModules(%d.%d) failed(%d)!!!\n", outMod, inMod, retVal);
        return RET_ERROR;
    }

    return RET_OK;
}

static SINT32
_AUDIO_ConnectCapturer_Master (struct aud_capturer_info *info, AUD_DEV_INFO_T * connect_dev)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID outMod = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID inMod = ADEC_MODULE_NOT_DEF;
    LX_AUD_CAPTURE_PARAM_T *pCapInfoParam = &info->capParam;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    if (pCapInfoParam->capInput == LX_AUD_CAPTURE_INPUT_MIXER)
    {
        //mix end capture
        outMod = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_MIXER);
        if (outMod == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_FindModuleType[%d] failed. \n", ADEC_MOD_TYPE_MIXER);
            return RET_ERROR;
        }
    }
    else if (pCapInfoParam->capInput == LX_AUD_CAPTURE_INPUT_PCMREN)
    {
        //mix end capture
        outMod = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_RENDERER);
        if (outMod == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_FindModuleType[%d] failed. \n", ADEC_MOD_TYPE_RENDERER);
            return RET_ERROR;
        }
    }
    else if (pCapInfoParam->capInput == LX_AUD_CAPTURE_INPUT_SE)
    {
        //se end capture
        outMod = gModSE;
    }
    else if (pCapInfoParam->capInput == LX_AUD_CAPTURE_INPUT_BTSE)
    {
        //mixer end capture
        outMod = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_MIXER);
        if (outMod == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_FindModuleType[%d] failed. \n", ADEC_MOD_TYPE_SE);
            return RET_ERROR;
        }
        inMod = gModBTSE;
        retVal = AUDIO_CM_ConnectModules (info->alloc_dev, outMod, inMod, AUD_BUFFER_TYPE_NONE);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_ConnecModules(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }
        AUDIO_IMC_SendCmd (ADEC_CMD_INIT, inMod);
        AUDIO_IMC_SendCmd (ADEC_CMD_START, inMod);
        outMod = gModBTSE;
    }
    else
        return RET_ERROR;

    if (pCapInfoParam->capInput == LX_AUD_CAPTURE_INPUT_MIXER)
    {
        ADEC_MODULE_ID allocMod;
        BypassCmdSetMode bypassMode;
        SINT32 retVal = RET_OK;

        allocMod =
            AUDIO_RM_AllocModule (ADEC_MOD_TYPE_BYPASS, ADEC_CORE_DSP1, ADEC_MODULE_BYPASS_P0);
        if (allocMod == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", ADEC_MOD_TYPE_BYPASS);
            return RET_ERROR;
        }

        // Set a default lip sync on and buffer overflow disable mode
        bypassMode.mode = AU_BASED_MODE;
        bypassMode.over_protect = NO_OVERFLOW_PROTECTION;
        AUDIO_IMC_SendCmdParam (BYPASS_CMD_SET_MODE, allocMod, sizeof (BypassCmdSetMode),
            &bypassMode);

        retVal = AUDIO_CM_InsertModuleFirst (alloc_dev, allocMod, AUD_BUFFER_TYPE_CAPB);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleFirst(%p, %d) failed(%d)!!!\n",
                alloc_dev, allocMod, retVal);
            return RET_ERROR;
        }
    }

    // get DSP1 PCMCVT 10, 11 for capture.
    inMod = AUDIO_RM_AllocModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP1, ADEC_MODULE_PCMCVT_P10);
    if (inMod == ADEC_MODULE_NOT_DEF)
        inMod = AUDIO_RM_AllocModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP1, ADEC_MODULE_PCMCVT_P11);

    if (inMod == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_AllocModule failed. \n");
        return RET_ERROR;
    }

    retVal = AUDIO_CM_InsertModuleFirst (alloc_dev, inMod, AUD_BUFFER_TYPE_CAPB);
    if (retVal < RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleFirst(%p, %d) failed(%d)!!!\n",
            alloc_dev, inMod, retVal);
        return RET_ERROR;
    }

    //Set PCM format to SRC
    _AUDIO_SetSRCFormatForCatupre (inMod, &(pCapInfoParam->inPcmFormat),
        &(pCapInfoParam->outPcmFormat));

    if (pCapInfoParam->capInput == LX_AUD_CAPTURE_INPUT_PCMREN)
    {
        PcmcvtCmdEnableBypass enablePcmcvtBypass;

        retVal = AUDIO_CM_ConnectModulePort (info->alloc_dev, outMod, MOD_OUT_PORT (3), inMod,
            MOD_IN_PORT (0));
        gModPcmcvtPcmRen = inMod;
        gInChPcmcvtPcmRen = pCapInfoParam->inPcmFormat.ui32NumOfChannel;
        gOutChPcmcvtPcmRen = pCapInfoParam->outPcmFormat.ui32NumOfChannel;

        if (gInChPcmcvtPcmRen == 6 && gOutChPcmcvtPcmRen == 6)
        {
            enablePcmcvtBypass.enable_bypass = TRUE;
            enablePcmcvtBypass.acmod = 7;
            AUDIO_IMC_SendCmdParam (PCMCVT_CMD_ENABLE_BYPASS, gModPcmcvtPcmRen,
                sizeof (PcmcvtCmdEnableBypass), &enablePcmcvtBypass);
        }
        else if (gInChPcmcvtPcmRen == 6 && gOutChPcmcvtPcmRen == 2)
        {
            enablePcmcvtBypass.enable_bypass = FALSE;
            enablePcmcvtBypass.acmod = gAcmodPcmcvtPcmRen;
            AUDIO_IMC_SendCmdParam (PCMCVT_CMD_ENABLE_BYPASS, gModPcmcvtPcmRen,
                sizeof (PcmcvtCmdEnableBypass), &enablePcmcvtBypass);
        }
    }
    else
        retVal = AUDIO_CM_ConnectModules (info->alloc_dev, outMod, inMod, AUD_BUFFER_TYPE_NONE);

    if (retVal < RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_ConnecModules(%d) failed!!!\n", retVal);
        return RET_ERROR;
    }

    return RET_OK;
}

static SINT32
_AUDIO_ConnectCapturer_AACBypass (struct aud_capturer_info *info, AUD_DEV_INFO_T * connect_dev)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID outMod = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID inMod = ADEC_MODULE_NOT_DEF;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    //BYPASS_ES_DSP0 module
    outMod = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_BYPASS);
    if (outMod == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_FindModuleType(%p) failed. \n", connect_dev);
        return RET_ERROR;
    }

    //cap module
    inMod = AUDIO_CM_FindHeadModule (alloc_dev);
    if (inMod == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_FindHeadModule[%p] failed. \n", alloc_dev);
        return RET_ERROR;
    }

    retVal = AUDIO_CM_ConnectModules (info->alloc_dev, outMod, inMod, AUD_BUFFER_TYPE_CAPB);
    if (retVal < RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_ConnecModules(%d,%d) failed(%d)!!!\n", outMod, inMod, retVal);
        return RET_ERROR;
    }

    return RET_OK;
}

static SINT32
_AUDIO_ConnectCapturer_Decoder (struct aud_capturer_info *info, AUD_DEV_INFO_T * connect_dev)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID outMod = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID inMod = ADEC_MODULE_NOT_DEF;
    LX_AUD_CAPTURE_PARAM_T *pCapInfoParam = &info->capParam;
    BypassCmdSetMode bypassMode;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    outMod = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_DECODER);
    if (outMod == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_FindModuleType[%d] failed. \n", connect_dev->dev);
        return RET_ERROR;
    }

    if ((pCapInfoParam->capInput == LX_AUD_CAPTURE_INPUT_DECODER_ES)
        || (pCapInfoParam->outPcmFormat.samplingFreq == LX_AUD_SAMPLING_FREQ_NONE))
    {
        if (gbUseNewModule == FALSE)
        {
            // get Bypass DSP0 in DEC device
            inMod =
                AUDIO_RM_AllocModule (ADEC_MOD_TYPE_BYPASS, AUDIO_RM_GetModuleCore (outMod),
                ADEC_MODULE_NOT_DEF);
            if (inMod == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed.\n", ADEC_MOD_TYPE_BYPASS);
                return RET_ERROR;
            }

            // Set a default lip sync on and buffer overflow disable mode
            bypassMode.mode = AU_BASED_MODE;
            bypassMode.over_protect = NO_OVERFLOW_PROTECTION;
            AUDIO_IMC_SendCmdParam (BYPASS_CMD_SET_MODE, inMod, sizeof (BypassCmdSetMode),
                &bypassMode);
        }
    }
    else
    {
        // get DSP0 PCMCVT 10, 11 for capture.
        inMod = AUDIO_RM_AllocModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP0, ADEC_MODULE_PCMCVT_D10);
        if (inMod == ADEC_MODULE_NOT_DEF)
        {
            inMod =
                AUDIO_RM_AllocModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP0, ADEC_MODULE_PCMCVT_D11);
            if (inMod == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed. \n", ADEC_MOD_TYPE_PCMCVT);
                return RET_ERROR;
            }
        }
        //Send a IMC command - Set PCM format
        _AUDIO_SetSRCFormatForCatupre (inMod, &(pCapInfoParam->inPcmFormat),
            &(pCapInfoParam->outPcmFormat));
    }

    if (gbUseNewModule == FALSE)
    {
        retVal = AUDIO_CM_InsertModuleFirst (alloc_dev, inMod, AUD_BUFFER_TYPE_CAPB);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleFirst(%p,%d) failed(%d)!!!\n", alloc_dev, inMod,
                retVal);
            return RET_ERROR;
        }
    }

    inMod = AUDIO_CM_FindHeadModule (info->alloc_dev);

    retVal = AUDIO_CM_ConnectModules (info->alloc_dev, outMod, inMod, AUD_BUFFER_TYPE_NONE);
    if (retVal < RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_ConnecModules(%p,%d) failed(%d)!!!\n", alloc_dev, inMod, retVal);
        return RET_ERROR;
    }

    // register named event
    AUDIO_IMC_RegisterNamedEvent (alloc_dev, info, _AUDIO_FlushEventCb, outMod, "flush",
        IMC_ACTION_ONCE);

    return RET_OK;
}

static SINT32
_AUDIO_ConnectCapturer_ES (struct aud_capturer_info *info, AUD_DEV_INFO_T * connect_dev)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID modId = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID bypassMod = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID decMod = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID capMod = ADEC_MODULE_NOT_DEF;
    BypassCmdSetMode bypassMode;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    //dec module
    decMod = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_DECODER);
    if (decMod == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_FindModuleType[%d] failed. \n", connect_dev->dev);
        return RET_ERROR;
    }

    //BYPASS_ES_DSP0 module
    if (gbUseNewModule == FALSE)
    {
        bypassMod = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_BYPASS);
        if (bypassMod == ADEC_MODULE_NOT_DEF)
        {
            ADEC_CORE_TYPE coreType = ADEC_CORE_NOT_DEF;

            coreType = AUDIO_RM_GetModuleCore (decMod);
            bypassMod = AUDIO_RM_AllocModule (ADEC_MOD_TYPE_BYPASS, coreType, ADEC_MODULE_NOT_DEF);

            if (bypassMod == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_ERROR ("AUDIO_RM_AllocModule(%d.%d.%d) failed.\n",
                    ADEC_MOD_TYPE_BYPASS, modId, coreType);
                return RET_ERROR;
            }
            bypassMode.mode = AU_BASED_MODE;
            bypassMode.over_protect = NO_OVERFLOW_PROTECTION;
            AUDIO_IMC_SendCmdParam (BYPASS_CMD_SET_MODE, bypassMod,
                sizeof (BypassCmdSetMode), &bypassMode);

            // connect bypass - capture
            retVal = AUDIO_CM_InsertModuleFirst (alloc_dev, bypassMod, AUD_BUFFER_TYPE_CAPB);
            if (retVal < RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleFirst(%p,%d) failed(%d)!!!\n",
                    alloc_dev, bypassMod, retVal);
                return RET_ERROR;
            }
        }
    }

    capMod = AUDIO_CM_FindHeadModule (info->alloc_dev);

    // connect dec - cap
    retVal =
        AUDIO_CM_ConnectModulePort (alloc_dev, decMod, MOD_OUT_PORT (1), capMod, MOD_IN_PORT (0));
    if (retVal < RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_ConnecModules(%d,%d) failed(%d)!!!\n", decMod, capMod, retVal);
        return RET_ERROR;
    }

    AUD_KDRV_ERROR ("Connect Capture [DEC(1) - (0)BYPASS - CAP]");

    return RET_OK;
}

/**
 * Connect other device to Capturer.
 *
 * @param 	allocDev		[in] a allocated capture device.
 * @param 	connectDev		[in] Device to connect.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlCapture(), KDRV_AUDIO_ResetCapturerParam().
 */
SINT32 AUDIO_ConnectCapturer (struct aud_capturer_info * info, AUD_DEV_INFO_T * connect_dev)
{
    SINT32 retVal = RET_OK;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    AUD_CAP_LOCK ();

    if (connect_dev->devType == LX_AUD_DEV_TYPE_ENC)
        retVal = _AUDIO_ConnectCapturer_Encoder (info, connect_dev);
    else if (connect_dev->devType == LX_AUD_DEV_TYPE_MAS)
        retVal = _AUDIO_ConnectCapturer_Master (info, connect_dev);
    else if (connect_dev->devType == LX_AUD_DEV_TYPE_DEC)
    {
        LX_AUD_CAPTURE_PARAM_T *pCapInfoParam = &info->capParam;

        if (pCapInfoParam->capInput == LX_AUD_CAPTURE_INPUT_DECODER_ES)
        {
            if (pCapInfoParam->codecType == LX_AUD_CODEC_AAC_BYPASS)
                retVal = _AUDIO_ConnectCapturer_AACBypass (info, connect_dev);
            else
                retVal = _AUDIO_ConnectCapturer_ES (info, connect_dev);
        }
        else
        {
            retVal = _AUDIO_ConnectCapturer_Decoder (info, connect_dev);
        }
    }

    if (retVal < RET_OK)
    {
        AUD_CAP_UNLOCK ();
        return RET_ERROR;
    }

    info->captureConnect.connect_dev = connect_dev;

    AUD_CAP_UNLOCK ();

    AUD_KDRV_PRINT ("AUDIO_ConnectCapturer : A%p, C%p\n", alloc_dev, connect_dev);

    return retVal;
}

static ADEC_MODULE_ID
_AUDIO_DisconnectCapturer_FindDisconnectDevOutMod (struct aud_capturer_info
    *info, AUD_DEV_INFO_T * pDisconnectDevInfo)
{
    ADEC_MODULE_ID outMod = ADEC_MODULE_NOT_DEF;
    LX_AUD_CAPTURE_PARAM_T *pCapInfoParam = &info->capParam;

    if (pDisconnectDevInfo->devType == LX_AUD_DEV_TYPE_ENC)
        outMod = AUDIO_RM_FindModuleType (pDisconnectDevInfo, ADEC_MOD_TYPE_ENCODER);
    else if (pDisconnectDevInfo->devType == LX_AUD_DEV_TYPE_MAS)
    {
        if (pCapInfoParam->capInput == LX_AUD_CAPTURE_INPUT_MIXER)
            outMod = AUDIO_RM_FindModuleType (pDisconnectDevInfo, ADEC_MOD_TYPE_MIXER);
        else if (pCapInfoParam->capInput == LX_AUD_CAPTURE_INPUT_PCMREN)
            outMod = AUDIO_RM_FindModuleType (pDisconnectDevInfo, ADEC_MOD_TYPE_MIXER);
        else if (pCapInfoParam->capInput == LX_AUD_CAPTURE_INPUT_SE)
            outMod = gModSE;
        else if (pCapInfoParam->capInput == LX_AUD_CAPTURE_INPUT_BTSE)
        {
            ADEC_MODULE_ID inMod = gModBTSE;
            SINT32 retVal = RET_OK;

            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, inMod);
            AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, inMod);

            outMod = AUDIO_RM_FindModuleType (pDisconnectDevInfo, ADEC_MOD_TYPE_MIXER);
            retVal = AUDIO_CM_DisconnectModules (outMod, inMod);
            if (retVal < RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d, %d) failed(%d)!!!\n",
                    outMod, inMod, retVal);
                return outMod;
            }
            outMod = inMod;
        }

    }
    else if (pDisconnectDevInfo->devType == LX_AUD_DEV_TYPE_DEC &&
        pCapInfoParam->capInput == LX_AUD_CAPTURE_INPUT_DECODER_ES
        && pCapInfoParam->codecType == LX_AUD_CODEC_AAC_BYPASS)
        outMod = AUDIO_RM_FindModuleType (pDisconnectDevInfo, ADEC_MOD_TYPE_BYPASS);
    else
        outMod = AUDIO_RM_FindModuleType (pDisconnectDevInfo, ADEC_MOD_TYPE_DECODER);

    return outMod;
}

/**
 * Disconnect Capture device From Other Device.
 *
 * @param 	allocDev		[in] a allocated capture device.
 * @param 	connectDev		[in] Device to connect.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlCapture(), KDRV_AUDIO_ResetCapturer().
 */
SINT32 AUDIO_DisconnectCapturer (struct aud_capturer_info * info, AUD_DEV_INFO_T * disconnect_dev)
{
    SINT32 retVal = RET_OK;

    ADEC_MODULE_ID outMod = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID inMod = ADEC_MODULE_NOT_DEF;

    AUD_CAP_LOCK ();

    outMod = _AUDIO_DisconnectCapturer_FindDisconnectDevOutMod (info, disconnect_dev);
    if (outMod == ADEC_MODULE_NOT_DEF)
    {
        AUD_CAP_UNLOCK ();
        AUD_KDRV_ERROR ("AUDIO_RM_FindModuleType(%d) failed.\n", disconnect_dev->dev);
        return RET_ERROR;
    }

    inMod = AUDIO_CM_FindHeadModule (info->alloc_dev);
    if (inMod == ADEC_MODULE_NOT_DEF)
    {
        AUD_CAP_UNLOCK ();
        AUD_KDRV_ERROR ("AUDIO_CM_FindHeadModule(%p) failed.\n", info->alloc_dev);
        return RET_ERROR;
    }

    retVal = AUDIO_CM_DisconnectModules (outMod, inMod);
    if (retVal < RET_OK)
    {
        AUD_CAP_UNLOCK ();
        AUD_KDRV_ERROR ("AUDIO_CM_iDisconnectModules(%p,%d) failed(%d)!!!\n",
            info->alloc_dev, inMod, retVal);
        return RET_ERROR;
    }

    AUD_CAP_UNLOCK ();

    return retVal;
}

static SINT32 _AUDIO_SetOutputType (struct aud_capturer_info *info)
{
    LX_AUD_CAPTURE_PARAM_T *pCapInfoParam = &info->capParam;

    if ((pCapInfoParam->capInput == LX_AUD_CAPTURE_INPUT_ENCODER)
        || (pCapInfoParam->capInput == LX_AUD_CAPTURE_INPUT_DECODER_ES))
        info->alloc_dev->devOutType = LX_AUD_DEV_OUT_ES;
    else
        info->alloc_dev->devOutType = LX_AUD_DEV_OUT_PCM;

    return RET_OK;
}

static SINT32
_AUDIO_InsertModuleLastCapture (AUD_DEV_INFO_T * alloc_dev,
    ADEC_MODULE_TYPE modType, ADEC_MODULE_ID allocMod)
{
    SINT32 retVal = RET_OK;

    allocMod = AUDIO_RM_AllocModule (modType, ADEC_CORE_ARM, allocMod);
    if (allocMod == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", modType);
        return RET_ERROR;
    }

    retVal = AUDIO_CM_InsertModuleLast (alloc_dev, allocMod, AUD_BUFFER_TYPE_CAPB);
    if (retVal < RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", retVal);
        return RET_ERROR;
    }

    return RET_OK;
}


static SINT32 _AUDIO_SetCaptureParam_I2S (struct aud_capturer_info *info)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID modBuf = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID modI2sIn = ADEC_MODULE_I2S_IN_0;
    ADEC_MODULE_ID modPcmCvt = ADEC_MODULE_NOT_DEF;
    I2sCmdSetFmt setI2sFmt;
    I2sCmdSetChMask setChMask;
    LX_AUD_CAPTURE_PARAM_T *pCapInfoParam = &info->capParam;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    modBuf = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_EXT_BUF);
    if (modBuf == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_FindModuleType(%p,%d) failed.\n", alloc_dev,
            ADEC_MOD_TYPE_EXT_BUF);
        return RET_ERROR;
    }

    // set Input I2S Port
    setChMask.ch_mask = pCapInfoParam->ui32InputI2SMask;

    modI2sIn = AUDIO_RM_AllocModule (ADEC_MOD_TYPE_SOURCE, ADEC_CORE_DSP0, modI2sIn);
    if (modI2sIn == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_AllocModule(%p,%d) failed.\n", alloc_dev, modI2sIn);
        return RET_ERROR;
    }

    // set format of EXT I2S
    setI2sFmt.format = 0;
    setI2sFmt.resolution = 3;
    setI2sFmt.sck_polarity_control = 0;
    setI2sFmt.lrck_polarity_control = 0;
    AUDIO_IMC_SendCmdParam (I2S_CMD_SET_FMT, modI2sIn, sizeof (I2sCmdSetFmt), &setI2sFmt);

    AUDIO_IMC_SendCmdParam (I2S_CMD_SET_CH_MASK, modI2sIn, sizeof (I2sCmdSetChMask), &setChMask);

    // get DSP0 PCMCVT 10, 11 for capture.
    modPcmCvt = AUDIO_RM_AllocModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP0, ADEC_MODULE_PCMCVT_D10);
    if (modPcmCvt == ADEC_MODULE_NOT_DEF)
    {
        modPcmCvt =
            AUDIO_RM_AllocModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP0, ADEC_MODULE_PCMCVT_D11);
        if (modPcmCvt == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed. \n", ADEC_MOD_TYPE_PCMCVT);
            return RET_ERROR;
        }
    }

    //Send a IMC command - Set PCM format
    _AUDIO_SetSRCFormatForCatupre (modPcmCvt, &(pCapInfoParam->inPcmFormat),
        &(pCapInfoParam->outPcmFormat));

    retVal = AUDIO_CM_InsertModuleFirst (alloc_dev, modPcmCvt, AUD_BUFFER_TYPE_CAPB);
    if (retVal < RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleFirst(%p,%d) failed(%d)!!!\n",
            alloc_dev, modPcmCvt, retVal);
        return RET_ERROR;
    }

    retVal = AUDIO_RM_AddModule (alloc_dev, modI2sIn);
    if (retVal < RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_AddModule(%d) failed(%d)!!!\n", modI2sIn, retVal);
        return RET_ERROR;
    }

    retVal = AUDIO_CM_ConnectModules (alloc_dev, modI2sIn, modPcmCvt, AUD_BUFFER_TYPE_NONE);
    if (retVal < RET_OK)
    {
        AUDIO_RM_RemoveModule (alloc_dev, modI2sIn);
        AUD_KDRV_ERROR ("AUDIO_ConnecModules(%d,%d) failed(%d)!!!\n", modI2sIn, modPcmCvt, retVal);
        return RET_ERROR;
    }

    return RET_OK;
}

static SINT32 _AUDIO_SetCaptureParam_Module (struct aud_capturer_info *info)
{
    SINT32 retVal = RET_OK;
    ADEC_CORE_TYPE coreType = ADEC_CORE_NOT_DEF;
    LX_AUD_CAPTURE_PARAM_T *pCapInfoParam = &info->capParam;
    ADEC_MODULE_ID modBuf = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID modId = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID modBypass = ADEC_MODULE_NOT_DEF;
    BypassCmdSetMode bypassMode;
    UINT32 outPort = 0;
    UINT32 inPort = 0;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    modBuf = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_EXT_BUF);
    if (modBuf == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_FindModuleType(%p,%d) failed.\n", alloc_dev,
            ADEC_MOD_TYPE_EXT_BUF);
        return RET_ERROR;
    }

    outPort = pCapInfoParam->capInput >> 16;

    if (outPort <= 0xF)
    {
        modId = pCapInfoParam->capInput & 0xFFF;
        coreType = AUDIO_RM_GetModuleCore (modId);
        if (coreType == ADEC_CORE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_GetModuleCore(%d) failed.\n", modId);
            return RET_ERROR;
        }

        modBypass = AUDIO_RM_AllocModule (ADEC_MOD_TYPE_BYPASS, coreType, ADEC_MODULE_NOT_DEF);
        if (modBypass == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_AllocModule(%d.%d.%d) failed.\n",
                ADEC_MOD_TYPE_BYPASS, modId, coreType);
            return RET_ERROR;
        }

        // Set a default lip sync on and buffer overflow disable mode
        bypassMode.mode = AU_BASED_MODE;
        bypassMode.over_protect = NO_OVERFLOW_PROTECTION;
        AUDIO_IMC_SendCmdParam (BYPASS_CMD_SET_MODE, modBypass, sizeof (BypassCmdSetMode),
            &bypassMode);

        retVal = AUDIO_CM_InsertModuleFirst (alloc_dev, modBypass, AUD_BUFFER_TYPE_CAPB);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleFirst(%p,%d) failed(%d)!!!\n",
                alloc_dev, modBypass, retVal);
            return RET_ERROR;
        }

        retVal =
            AUDIO_CM_ForceConnectModulePort (alloc_dev, modId, MOD_OUT_PORT (outPort), modBypass,
            MOD_IN_PORT (inPort));
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR
                ("AUDIO_CM_ForceConnectModulePort(%d, %d, %d, %d) failed(%d)!!!\n",
                modId, outPort, modBypass, inPort, retVal);
            return RET_ERROR;
        }
    }
    else
    {
        modId = pCapInfoParam->capInput & 0x0FFFFFFF;
        outPort = 0;

        retVal =
            AUDIO_CM_ForceConnectModulePort (alloc_dev, modId, MOD_OUT_PORT (outPort), modBuf,
            MOD_IN_PORT (inPort));
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR
                ("AUDIO_CM_ForceConnectModulePort(%d, %d, %d, %d) failed(%d)!!!\n",
                modId, outPort, modBuf, inPort, retVal);
            return RET_ERROR;
        }
    }


    return RET_OK;
}

/**
 * Set Capturer Parameter.
 *
 * @param 	allocDev		[in] a allocated capture device.
 * @param 	pcapParam		[in] param to set.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlCapture(), KDRV_AUDIO_ResetCapturerParam().
 */
SINT32 AUDIO_SetCaptureParam (struct aud_capturer_info * info, void *param)
{
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;
    SINT32 retVal = 0;
    LX_AUD_CAPTURE_PARAM_T *pCapParam = (LX_AUD_CAPTURE_PARAM_T *) param;
    LX_AUD_CAPTURE_PARAM_T *pCapInfoParam = NULL;

    AUD_CAP_LOCK ();

    //Update inout sampling frequency from speaker output frequency.
    if (pCapParam->capInput == LX_AUD_CAPTURE_INPUT_I2S
        || pCapParam->capInput == LX_AUD_CAPTURE_INPUT_SE)
    {
        pCapParam->inPcmFormat.samplingFreq = MIXED_IP_AUDIO_GetSpeakerFreq ();
        AUD_KDRV_DEBUG ("capInput[%d], samplingFreq = %d\n",
            pCapParam->capInput, pCapParam->inPcmFormat.samplingFreq);
    }

    pCapInfoParam = &info->capParam;

    retVal = _AUDIO_InsertModuleLastCapture (alloc_dev, ADEC_MOD_TYPE_EXT_BUF, ADEC_MODULE_NOT_DEF);
    if (retVal != RET_OK)
    {
        AUD_CAP_UNLOCK ();
        return RET_ERROR;
    }

    memcpy (pCapInfoParam, pCapParam, sizeof (LX_AUD_CAPTURE_PARAM_T));

    if (pCapInfoParam->capInput == LX_AUD_CAPTURE_INPUT_I2S)
    {
        retVal = _AUDIO_SetCaptureParam_I2S (info);
        if (retVal < RET_OK)
        {
            AUD_CAP_UNLOCK ();
            return RET_ERROR;
        }
    }
    else if (pCapInfoParam->capInput >= LX_AUD_CAPTURE_INPUT_MAX)
    {
        retVal = _AUDIO_SetCaptureParam_Module (info);
        if (retVal < RET_OK)
        {
            AUD_CAP_UNLOCK ();
            return RET_ERROR;
        }
    }

    // set device output type
    retVal = _AUDIO_SetOutputType (info);
    if (retVal < RET_OK)
    {
        AUD_CAP_UNLOCK ();
        return RET_ERROR;
    }

    AUD_CAP_UNLOCK ();

    return RET_OK;
}

static SINT32 _AUDIO_GetCapturedInfo_CopyAuInfo (LX_AUD_AU_INFO_T * pDest, ADEC_AU_INFO_T * pSrc)
{
    if (pDest == NULL || pSrc == NULL)
        return RET_ERROR;

    pDest->ui64Size = pSrc->size;
    pDest->ui32TimeStamp = pSrc->timestamp;
    pDest->ui64TimeStamp = pSrc->timestamp64;
    pDest->ui32Gstc = pSrc->gstc;
    pDest->ui32Index = pSrc->index;
    pDest->ui32Error = pSrc->flags;
    pDest->ui32discontinuity = ! !(pSrc->flags & AUI_FLAG_DISCONTINUITY);
    pDest->ui32LastAu = ! !(pSrc->flags & AUI_FLAG_LAST_AU);
    pDest->ui32FirstModuleGstc = pSrc->first_module_gstc;
    pDest->dataType = pSrc->dataType;

    return RET_OK;
}


static SINT32
_AUDIO_GetCapturedInfo_GetAuInfo (LX_AUD_AU_INFO_T * pAuInfo,
    SINT32 * pAuCount, SINT32 * pAuOffset, ADEC_BUF_T * pCapReader)
{
    SINT32 retVal = RET_OK;
    SINT32 auCount = 0;
    SINT32 auOffset = 0;
    ADEC_AU_INFO_T adecAuInfo = { };

    //Read a AUI Count info.
    auCount = pCapReader->get_au_cnt (pCapReader);
    if (auCount < 1)
    {
        AUD_KDRV_PRINT ("get_au_cnt(auCount = %d)\n", auCount);
        return RET_OK;
    }

    //Read a current AUI info.
    retVal = pCapReader->get_au_info (0, &auOffset, &adecAuInfo, pCapReader);
    if (retVal != RET_OK)
    {
        AUD_KDRV_ERROR ("get_au_info(ret = %d)\n", retVal);
        return retVal;
    }

    retVal = _AUDIO_GetCapturedInfo_CopyAuInfo (pAuInfo, &adecAuInfo);

    if (pAuInfo->ui64Size == 0 && pAuInfo->ui32LastAu == 1)
    {
        if (auCount > 1)
        {
            retVal = pCapReader->get_au_info (1, &auOffset, &adecAuInfo, pCapReader);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("get_au_info(ret = %d)\n", retVal);
                return retVal;
            }
            retVal = _AUDIO_GetCapturedInfo_CopyAuInfo (pAuInfo, &adecAuInfo);
        }
        else
        {
            AUD_KDRV_PRINT ("get_au_cnt(auCount = %d)\n", auCount);
            return RET_OK;
        }
    }

    if (((UINT32) pAuInfo->ui64Size + auOffset) == 0)
    {
        if (auCount > 1)
        {
            retVal = pCapReader->get_au_info (1, &auOffset, &adecAuInfo, pCapReader);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("get_au_info(ret = %d)\n", retVal);
                return retVal;
            }
            retVal = _AUDIO_GetCapturedInfo_CopyAuInfo (pAuInfo, &adecAuInfo);
        }
        else
        {
            AUD_KDRV_PRINT ("get_au_cnt(auCount = %d)\n", auCount);
            return RET_OK;
        }
    }

    *pAuCount = auCount;
    *pAuOffset = auOffset;

    return RET_OK;
}

/**
 * Get Captured information.
 *
 * @param 	allocDev		[in] a allocated capture device.
 * @param 	pCapInfo		[in] captured information.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlCapture(), KDRV_AUDIO_ResetCapturerParam().
 */
SINT32 AUDIO_GetCapturedInfo (struct aud_capturer_info * info, void *param)
{
    SINT32 retVal = RET_OK;
    SINT32 usedSize = 0;
    SINT32 freeSize = 0;
    SINT32 auCount = 0;
    SINT32 auOffset = 0;

    ADEC_BUF_T *pCapReader = NULL;
    LX_AUD_CAPTURE_CAPTURED_INFO_T *pCapInfo = (LX_AUD_CAPTURE_CAPTURED_INFO_T *) param;
    LX_AUD_AU_INFO_T auInfo;

    AUD_CAP_BUF_LOCK ();

    //Set a default value
    pCapInfo->ui32WriteIndex = 0;
    pCapInfo->ui32SizeOfAu = 0;
    pCapInfo->ui32RemainIndex = 0;
    pCapInfo->ui32UsedSize = 0;
    pCapInfo->ui32FreeSize = 0;
    pCapInfo->ui32LastAu = 0;
    pCapInfo->dataType = LX_AUD_DATA_PCM;

    //Assign a PCM buffer
    pCapReader = AUDIO_SearchBufferMonitor (info->alloc_dev, FALSE);
    if (pCapReader == NULL)
    {
        AUD_CAP_BUF_UNLOCK ();
        return RET_ERROR;
    }

    //Read a used PCM buffer size
    usedSize = pCapReader->get_used_size (pCapReader);
    freeSize = pCapReader->get_free_size (pCapReader);

    //Check a current buffer size
    if (usedSize <= 0)
    {
        pCapInfo->ui32UsedSize = usedSize;
        pCapInfo->ui32FreeSize = freeSize;
        AUD_CAP_BUF_UNLOCK ();
        AUD_KDRV_PRINT ("used size = %d, free size = %d\n", usedSize, freeSize);
        return RET_OK;
    }

    retVal = _AUDIO_GetCapturedInfo_GetAuInfo (&auInfo, &auCount, &auOffset, pCapReader);
    if (retVal != RET_OK)
    {
        AUD_CAP_BUF_UNLOCK ();
        return retVal;
    }

    //Check a current offset for AAC encoder
    if (info->capParam.codecType == LX_AUD_CODEC_AAC_ENC)
    {
        if (auInfo.ui64Size + auOffset <= 0)
        {
            AUD_CAP_BUF_UNLOCK ();
            AUD_KDRV_ERROR ("AAC_ENC auInfo.size = %llu, auOffset = %d\n",
                auInfo.ui64Size, auOffset);
            return RET_ERROR;
        }
    }

    //Set a current AU index and size of AU
    pCapInfo->ui32WriteIndex = (UINT32) auInfo.ui32Index;
    pCapInfo->ui32SizeOfAu = (UINT32) (auInfo.ui64Size + auOffset);
    pCapInfo->ui32RemainIndex = (UINT32) auCount;
    pCapInfo->ui32UsedSize = usedSize;
    pCapInfo->ui32FreeSize = freeSize;
    pCapInfo->ui32LastAu = auInfo.ui32LastAu;
    pCapInfo->dataType = auInfo.dataType;
    pCapInfo->ui64TimeStamp = auInfo.ui64TimeStamp;

    AUD_CAP_BUF_UNLOCK ();
    AUD_KDRV_CAP ("wr idx = %d, size = %d, ui64TimeStamp = %llu\n",
        pCapInfo->ui32WriteIndex, pCapInfo->ui32SizeOfAu, pCapInfo->ui64TimeStamp);

    return RET_OK;
}

SINT32 _AUDIO_GetCapturedData_FlushBuffer (ADEC_BUF_T * pCapReader)
{
    SINT32 retVal = RET_OK;
    SINT32 usedSize = 0;

    //Read a used CAP(ES/PCM) buffer size
    usedSize = pCapReader->get_used_size (pCapReader);

    //Check a remain data size.
    if (usedSize > AUD_PCM_200MSEC)
    {
        //Flush a current AUI and AU data
        retVal = pCapReader->flush_data (usedSize - AUD_PCM_200MSEC, pCapReader);
        if (retVal != RET_OK)
        {
            AUD_KDRV_ERROR ("flush_data(ret = %d)\n", retVal);
            return RET_ERROR;
        }
        else
        {
            AUD_KDRV_PRINT ("flush_data(ret = %d)\n", retVal);
            return RET_OK;
        }
    }
    else
    {
        AUD_KDRV_DEBUG ("flush_data(used = %d)(ret = %d)\n", usedSize, retVal);
        return RET_OK;
    }

    return RET_OK;
}

SINT32
_AUDIO_GetCapturedData_GetAuInfo (struct aud_capturer_info * info,
    LX_AUD_CAPTURE_CAPTURED_DATA_T * pCapData, ADEC_BUF_T * pCapReader)
{
    SINT32 retVal = RET_OK;
    SINT32 auOffset = 0;
    SINT32 auCount = 0;
    ADEC_AU_INFO_T adecAuInfo = { };

    auCount = pCapReader->get_au_cnt (pCapReader);
    if (auCount <= 0)
    {
        AUD_KDRV_PRINT ("No AU Data\n");
        return RET_OK_NO_AU_DATA;
    }

    //Read a current AUI info.
    retVal = pCapReader->get_au_info (0, &auOffset, &adecAuInfo, pCapReader);
    if (retVal != RET_OK)
    {
        AUD_KDRV_ERROR ("get_au_info(ret = %d)\n", retVal);
        return retVal;
    }

    retVal = _AUDIO_GetCapturedInfo_CopyAuInfo (&pCapData->auInfo, &adecAuInfo);

    if (pCapData->auInfo.ui64Size == 0 && pCapData->auInfo.ui32LastAu == 1)
    {
        retVal = pCapReader->get_au_info (1, &auOffset, &adecAuInfo, pCapReader);
        if (retVal != RET_OK)
        {
            AUD_KDRV_ERROR ("get_au_info(ret = %d)\n", retVal);
            return retVal;
        }
        retVal = _AUDIO_GetCapturedInfo_CopyAuInfo (&pCapData->auInfo, &adecAuInfo);
    }

    if (((UINT32) pCapData->auInfo.ui64Size + auOffset) == 0)
    {
        retVal = pCapReader->get_au_info (1, &auOffset, &adecAuInfo, pCapReader);
        if (retVal != RET_OK)
        {
            AUD_KDRV_ERROR ("get_au_info(ret = %d)\n", retVal);
            return retVal;
        }
        retVal = _AUDIO_GetCapturedInfo_CopyAuInfo (&pCapData->auInfo, &adecAuInfo);
    }

    pCapData->ui32RemainIndex = (UINT32) auCount;
    pCapData->ui32UsedSize = pCapReader->get_used_size (pCapReader);;
    pCapData->ui32FreeSize = pCapReader->get_free_size (pCapReader);;

    //Check a AU read size and used size for AAC encoder
    if (info->capParam.codecType == LX_AUD_CODEC_AAC_ENC)
    {
        if (pCapData->ui32BufSize != (UINT32) pCapData->auInfo.ui64Size)
        {
            AUD_KDRV_ERROR
                ("AAC_ENC bufSize error(buf = %d, auSize = %d, used = %d)\n",
                pCapData->ui32BufSize, (UINT32) pCapData->auInfo.ui64Size, pCapData->ui32UsedSize);

            return RET_ERROR;
        }
    }
    else                        //LX_AUD_CODEC_PCM
    {
        if (pCapData->ui32BufSize > (UINT32) pCapData->ui32UsedSize)
        {
            AUD_KDRV_ERROR
                ("PCM bufSize error(buf = %d, auSize = %d, used = %d)\n",
                pCapData->ui32BufSize, (UINT32) pCapData->auInfo.ui64Size, pCapData->ui32UsedSize);

            return RET_ERROR;
        }
    }

    return RET_OK;
}

SINT32
_AUDIO_GetCapturedData_ReadData (struct aud_capturer_info * info,
    LX_AUD_CAPTURE_CAPTURED_DATA_T * pCapData, ADEC_BUF_T * pCapReader)
{
    SINT32 retVal = RET_OK;
    SINT32 auReadSize = 0;
    UINT8 *pDataBuf = NULL;

    //Compute a AU read offset and size
    auReadSize = (SINT32) pCapData->ui32BufSize;

    //Read a AU PCM data from buffer
    retVal = pCapReader->read_data (&pDataBuf, &auReadSize, NULL, pCapReader);
    if (retVal != RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_GetCapturedData : read_data(ret = %d)\n", retVal);
        return retVal;
    }

    //Check a AU read size for AAC encoder : This code must be check if PCM data has error.
    if (info->capParam.codecType == LX_AUD_CODEC_AAC_ENC)
    {
        if (auReadSize != (SINT32) pCapData->ui32BufSize)
        {
            pCapData->auInfo.ui64Size = (UINT64) auReadSize;

            AUD_KDRV_ERROR ("read size error(%d)\n", auReadSize);
            return RET_ERROR;
        }
    }

    //Check a copy size for allocated memory from user space memory.
    if (auReadSize <= (SINT32) pCapData->ui32BufSize)
    {
        //Copy a from AU ES data from buffer to user memory
        if (copy_to_user ((void *) pCapData->pBuffer, (void *) pDataBuf, auReadSize))
        {
            AUD_KDRV_ERROR ("AUDIO_GetCapturedData : copy_to_user error!!!\n");
            return RET_ERROR;
        }
    }
    else
    {
        AUD_KDRV_ERROR ("read size error(%d > %d)\n", auReadSize, pCapData->ui32BufSize);
        return RET_ERROR;
    }

    if (pCapData->ui32BufSize != auReadSize)
        AUD_KDRV_DEBUG ("uiSize = %d, RdSize = %d\n", pCapData->ui32BufSize, auReadSize);

    //Copy a memory copied size
    pCapData->auInfo.ui64Size = (UINT64) auReadSize;

    //Flush a current AUI and AU data
    retVal = pCapReader->flush_data (auReadSize, pCapReader);
    if (retVal != RET_OK)
    {
        AUD_KDRV_ERROR ("flush_data(ret = %d)\n", retVal);
        return retVal;
    }

    return RET_OK;
}

SINT32 AUDIO_GetCapturedFirstAuInfo (struct aud_capturer_info * info, void *param)
{
    SINT32 retVal = RET_OK;
    LX_AUD_AU_INFO_T *pAuInfo = (LX_AUD_AU_INFO_T *) param;
    ADEC_AU_INFO_T adecAuInfo = { };
    ADEC_BUF_T *pCapReader = NULL;
    SINT32 auCount = 0;
    SINT32 auOffset = 0;

    if (info == NULL || pAuInfo == NULL)
    {
        noti ("param is NULL\n");
        return RET_ERROR;
    }

    AUD_CAP_BUF_LOCK ();

    pCapReader = AUDIO_SearchBufferWriter (info->alloc_dev, FALSE);
    if (pCapReader == NULL)
    {
        AUD_CAP_BUF_UNLOCK ();
        error ("\n");
        return RET_ERROR;
    }

    auCount = pCapReader->get_au_cnt (pCapReader);
    if (auCount <= 0)
    {
        AUD_CAP_BUF_UNLOCK ();
        info ("No AU Data\n");
        return RET_ERROR;
    }

    retVal = pCapReader->get_au_info (0, &auOffset, &adecAuInfo, pCapReader);
    if (retVal != RET_OK)
    {
        AUD_CAP_BUF_UNLOCK ();
        noti ("get_au_info(ret = %d)\n", retVal);
        return RET_ERROR;
    }

    if (adecAuInfo.size == 0 && (adecAuInfo.flags & AUI_FLAG_LAST_AU))
    {
        retVal = pCapReader->get_au_info (1, &auOffset, &adecAuInfo, pCapReader);
        if (retVal != RET_OK)
        {
            AUD_CAP_BUF_UNLOCK ();
            noti ("get_au_info(1, ret = %d)\n", retVal);
            return RET_ERROR;
        }
    }

    if (((UINT32) adecAuInfo.size + auOffset) == 0)
    {
        retVal = pCapReader->get_au_info (1, &auOffset, &adecAuInfo, pCapReader);
        if (retVal != RET_OK)
        {
            AUD_CAP_BUF_UNLOCK ();
            noti ("get_au_info(1, ret = %d)\n", retVal);
            return RET_ERROR;
        }
    }

    // copy AU info
    pAuInfo->ui64Size = adecAuInfo.size;
    pAuInfo->ui32TimeStamp = adecAuInfo.timestamp;
    pAuInfo->ui64TimeStamp = adecAuInfo.timestamp64;
    pAuInfo->ui32Gstc = adecAuInfo.gstc;
    pAuInfo->ui32Index = adecAuInfo.index;
    pAuInfo->ui32Error = adecAuInfo.flags;
    pAuInfo->ui32discontinuity = ! !(adecAuInfo.flags & AUI_FLAG_DISCONTINUITY);
    pAuInfo->ui32LastAu = ! !(adecAuInfo.flags & AUI_FLAG_LAST_AU);
    pAuInfo->ui32FirstModuleGstc = adecAuInfo.first_module_gstc;
    pAuInfo->dataType = adecAuInfo.dataType;

    AUD_CAP_BUF_UNLOCK ();
    return RET_OK;
}

/**
 * Get Captured data.
 *
 * @param 	allocDev		[in] a allocated capture device.
 * @param 	pCapData		[in] captured data.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlCapture().
 */
SINT32 AUDIO_GetCapturedData (struct aud_capturer_info * info, void *param)
{
    SINT32 retVal = RET_OK;
    LX_AUD_CAPTURE_CAPTURED_DATA_T *pCapData = (LX_AUD_CAPTURE_CAPTURED_DATA_T *) param;

    ADEC_BUF_T *pCapReader = NULL;

    //Sanity check
    if ((pCapData->pBuffer == NULL) && (pCapData->ui32BufSize != 0))
    {
        AUD_KDRV_ERROR ("error!!!(pBuffer = %p, bufSize = %d)\n",
            pCapData->pBuffer, pCapData->ui32BufSize);
        return RET_ERROR;
    }

    AUD_CAP_BUF_LOCK ();

    pCapReader = AUDIO_SearchBufferWriter (info->alloc_dev, FALSE);
    if (pCapReader == NULL)
    {
        AUD_CAP_BUF_UNLOCK ();
        error ("\n");
        return RET_ERROR;
    }

    //flush buffer
    if ((pCapData->pBuffer == NULL) || (pCapData->ui32BufSize == 0))
    {
        retVal = _AUDIO_GetCapturedData_FlushBuffer (pCapReader);
        if (retVal != RET_OK)
        {
            AUD_CAP_BUF_UNLOCK ();
            error ("\n");
            return RET_ERROR;
        }
        else
        {
            AUD_CAP_BUF_UNLOCK ();
            return RET_OK;
        }
    }

    retVal = _AUDIO_GetCapturedData_GetAuInfo (info, pCapData, pCapReader);
    if (retVal < RET_OK)
    {
        AUD_CAP_BUF_UNLOCK ();
        error ("\n");
        return retVal;
    }
    else if (retVal == RET_OK_NO_AU_DATA)
    {
        AUD_CAP_BUF_UNLOCK ();
        return RET_OK;
    }

    retVal = _AUDIO_GetCapturedData_ReadData (info, pCapData, pCapReader);
    if (retVal != RET_OK)
    {
        AUD_CAP_BUF_UNLOCK ();
        AUD_KDRV_ERROR ("_AUDIO_GetCapturedData_ReadData(ret = %d)\n", retVal);
        return retVal;
    }

    AUD_CAP_BUF_UNLOCK ();
    AUD_KDRV_CAP ("auReadSize = %d\n", (UINT32) (pCapData->auInfo.ui64Size));
    return RET_OK;
}

SINT32 AUDIO_CapSetUpdatedWork (struct aud_capturer_info * info, struct work_struct * work)
{
    ADEC_BUF_T *pCapReader = NULL;
    struct aud_buf_cfg *buf_cfg;

    pCapReader = AUDIO_SearchBufferMonitor (info->alloc_dev, FALSE);
    if (pCapReader == NULL)
    {
        return RET_ERROR;
    }

    buf_cfg = pCapReader->parent;
    buf_cfg->updated_work = work;

    return 0;
}

/**
 * Reset Capture device.
 *
 * @see		AUDIO_Restart().
 */
void KDRV_AUDIO_ResetCapturer (void)
{
    struct aud_capturer_info *info;

    mutex_lock (&info_list_lock);
    list_for_each_entry (info, &info_list, list)
    {
        if (info->capParam.capInput != LX_AUD_CAPTURE_INPUT_DECODER_PCM
            || g_AudKdrv.bSuspended == TRUE)
        {
            AUD_DEV_INFO_T *alloc_dev;
            int j;

            alloc_dev = info->alloc_dev;
            if (!alloc_dev)
            {
                AUD_KDRV_DEBUG ("allocDev\n");
                continue;
            }

            info->bResetting = TRUE;

            AUDIO_StopCapturer (info);
            AUDIO_FlushCapturer (info);

            if (info->captureConnect.connect_dev)
                AUDIO_DisconnectCapturer (info, info->captureConnect.connect_dev);

            AUDIO_CM_DisconnectAllModules (alloc_dev);

            for (j = (alloc_dev->numMod - 1); j >= 0; j--)
            {
                ADEC_MODULE_ID modId = ADEC_MODULE_NOT_DEF;
                SINT32 retVal = RET_OK;

                if (info->alloc_dev->pModInfo[j] != NULL)
                    modId = info->alloc_dev->pModInfo[j]->mod;

                if (modId == ADEC_MODULE_NOT_DEF)
                {
                    AUD_KDRV_DEBUG ("modId is not defined.\n");
                    continue;
                }

                retVal = AUDIO_RM_RemoveModule (alloc_dev, modId);
                if (retVal < RET_OK)
                {
                    AUD_KDRV_DEBUG ("AUDIO_RM_RemoveModule(%p, %d) failed(%d)!!!\n",
                        alloc_dev, modId, retVal);
                    continue;
                }

                AUDIO_RM_FreeModule (modId);
            }
        }
    }
    mutex_unlock (&info_list_lock);
}

/**
 * Reset Capture parameters.
 *
 * @see		AUDIO_Restart().
 */
void KDRV_AUDIO_ResetCapturerParam (void)
{
    struct aud_capturer_info *info;

    mutex_lock (&info_list_lock);
    list_for_each_entry (info, &info_list, list)
    {
        if (info->capParam.capInput != LX_AUD_CAPTURE_INPUT_DECODER_PCM
            || g_AudKdrv.bSuspended == TRUE)
        {
            if (!info->alloc_dev)
                continue;
            if (!info->captureConnect.connect_dev)
                continue;

            AUDIO_SetCaptureParam (info, &info->capParam);
            if (info->ui32Volume != 0xFFFFFFFF)
                AUDIO_SetCaptureVolume (info, info->ui32Volume);
            if (info->outSamplingFreq != LX_AUD_SAMPLING_FREQ_NONE)
                AUDIO_SetCaptureOutSamplingFreq (info, info->outSamplingFreq);

            AUDIO_ConnectCapturer (info, info->captureConnect.connect_dev);
        }
    }
    mutex_unlock (&info_list_lock);
}

/**
 * Restart Capture.
 *
 * @see		AUDIO_Restart().
 */
void KDRV_AUDIO_RestartCapturer (void)
{
    struct aud_capturer_info *info;

    mutex_lock (&info_list_lock);
    list_for_each_entry (info, &info_list, list)
    {
        if (info->capParam.capInput != LX_AUD_CAPTURE_INPUT_DECODER_PCM
            || g_AudKdrv.bSuspended == TRUE)
        {
            if (!info->alloc_dev)
                continue;

            AUDIO_StartCapturer (info);

            info->bResetting = FALSE;
        }
    }
    mutex_unlock (&info_list_lock);
}

ssize_t KDRV_AUDIO_ReadCapture (struct file *filp, char __user * data, size_t size, loff_t * off)
{
    return 0;
}

unsigned int KDRV_AUDIO_PollCapture (struct file *filp, struct poll_table_struct *pt)
{
    struct aud_capturer_info *info = filp->private_data;
    unsigned int ret = 0;
    ADEC_BUF_T *buf;
    struct aud_buf_cfg *buf_cfg;

    /* poll event */
    poll_wait (filp, &info->alloc_dev->event_wq, pt);
    if (info->alloc_dev->event_msg)
        ret |= POLLIN | POLLRDNORM;

    /* poll buffer */
    poll_wait (filp, &info->alloc_dev->buf_wq, pt);
    AUD_CAP_LOCK ();
    buf = AUDIO_SearchBufferMonitor (info->alloc_dev, FALSE);
    buf_cfg = buf ? buf->parent : NULL;
    if (buf_cfg)
    {
        if (buf->get_used_size (buf) > 0)
            ret |= POLLIN | POLLRDNORM;
    }
    AUD_CAP_UNLOCK ();

    return ret;
}

int KDRV_AUDIO_CapturerInit (void)
{
    return 0;
}

void KDRV_AUDIO_SetAcmodPcmcvtPcmRen (int acmod)
{
    PcmcvtCmdEnableBypass enablePcmcvtBypass = { };

    AUD_CAP_LOCK ();

    if (acmod > 7)
        gAcmodPcmcvtPcmRen = 7;
    else
        gAcmodPcmcvtPcmRen = acmod;

    if (gModPcmcvtPcmRen != ADEC_MODULE_NOT_DEF)
    {
        if (gInChPcmcvtPcmRen == 6 && gOutChPcmcvtPcmRen == 6)
        {
            enablePcmcvtBypass.enable_bypass = TRUE;
            enablePcmcvtBypass.acmod = 7;
            AUDIO_IMC_SendCmdParam (PCMCVT_CMD_ENABLE_BYPASS, gModPcmcvtPcmRen,
                sizeof (PcmcvtCmdEnableBypass), &enablePcmcvtBypass);
        }
        else if (gInChPcmcvtPcmRen == 6 && gOutChPcmcvtPcmRen == 2)
        {
            enablePcmcvtBypass.enable_bypass = FALSE;
            enablePcmcvtBypass.acmod = gAcmodPcmcvtPcmRen;
            AUDIO_IMC_SendCmdParam (PCMCVT_CMD_ENABLE_BYPASS, gModPcmcvtPcmRen,
                sizeof (PcmcvtCmdEnableBypass), &enablePcmcvtBypass);
        }
    }
    AUD_CAP_UNLOCK ();
    info ("Acmod : %d, InCh : %d, OutCh : %d\n", gAcmodPcmcvtPcmRen, gInChPcmcvtPcmRen,
        gOutChPcmcvtPcmRen);
}
