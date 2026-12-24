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



/** @file	audio_kdrv_encoder.c
 *
 *  main driver implementation for  audio encoder device.
 *  audio encoder device will teach you how to make device driver with new platform.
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
#include <linux/module.h>

#include "audio_cfg.h"
#include "audio_drv.h"
#include "audio_kapi_encoder.h"

#include "buffer/adec_buf_helper.h"

#include "audio_imc_func.h"

#include "decoder.h"
#include "master.h"
#include "manager.h"
#include "encoder.h"

#include "log.h"

logm_define (aud_encoder, log_level_noti);
#define trace(fmt,args...)	logm_trace(aud_encoder,fmt,##args)
#define debug(fmt,args...)	logm_debug(aud_encoder,fmt,##args)
#define info(fmt,args...)	logm_info(aud_encoder,fmt,##args)
#define error(fmt,args...)	logm_error(aud_encoder,fmt,##args)

#define AUD_ENC_NUM_OF_CHANNEL_OF_SRC_ENC	2       // channel of SRC output & ENC input
#define AUD_ENC_BITS_PER_SAMPLE_OF_SRC_ENC	32      // bits per sample of SRC output & ENC input

#define AUD_ENC_DEFAULT_BITRATE				72000   // Default Bitrate

#define COUNT_MIN_CHECK_START				1
#define COUNT_MAX_CHECK_START				25

static DEFINE_MUTEX (_gpEncSema);

#define AUD_ENC_LOCK()			mutex_lock(&_gpEncSema)
#define AUD_ENC_UNLOCK()		mutex_unlock(&_gpEncSema)


extern LX_AUD_CODEC_T KDRV_AUDIO_ConvertCodecType (ADEC_MEDIA_TYPE mediType);
extern ADEC_MEDIA_TYPE KDRV_AUDIO_ConvertMediaType (LX_AUD_CODEC_T codecType);

static UINT32 _gEncoderCheckStartCount[DEV_ENC_NUM] = { 0, 0 };

static LIST_HEAD (info_list);
static DEFINE_MUTEX (info_list_lock);

/**
 * initialize for audio encoder device
 *
 */
static SINT32 _AUDIO_InitEncoderParam (struct aud_encoder_info *info, AUD_DEV_INFO_T * alloc_dev)
{

    AUD_ENC_LOCK ();

    memset (&(info->encoderConnect), 0, sizeof (AUD_CONNECT_T));

    info->samplingFreq = LX_AUD_SAMPLING_FREQ_NONE;
    info->ui32NumOfChannel = AUD_ENC_NUM_OF_CHANNEL_OF_SRC_ENC;
    info->ui32BitPerSample = AUD_ENC_BITS_PER_SAMPLE_OF_SRC_ENC;
    info->ui32Volume = 0xFFFFFFFF;
    info->ui32ChannelMode = 0;  //Stereo

    info->ui32AllocDev = alloc_dev->dev;
    info->alloc_dev = alloc_dev;
    info->status = AUD_STATUS_NONE;
    info->bDecInfoStarted = FALSE;
    info->bResetting = FALSE;
    info->bClosed = FALSE;

    AUD_ENC_UNLOCK ();

    return RET_OK;
}

/**
 * Set a SRC format for audio encoder device
 *
 */
static void _AUDIO_SetSRCEncoder (UINT32 allocMod, UINT32 sampleFreq, UINT32 numOfChannel,
    UINT32 bitPerSample)
{
    PcmcvtCmdSetAllfmt srcSetFmt;
    PcmcvtCmdSetOverProtect srcSetOverProtect;

    //Set a SRC format for encoder input buffer
    srcSetFmt.InFs = sampleFreq;
    srcSetFmt.InCh = numOfChannel;
    srcSetFmt.InFormat = bitPerSample;
    srcSetFmt.InEndian = 0;     // 0 is little , 1 is big
    srcSetFmt.InSigned = 0;     // 0 is signed , 1 is unsigned
    srcSetFmt.OutFs = LX_AUD_SAMPLING_FREQ_48_KHZ;
    srcSetFmt.OutCh = AUD_ENC_NUM_OF_CHANNEL_OF_SRC_ENC;
    srcSetFmt.OutFormat = AUD_ENC_BITS_PER_SAMPLE_OF_SRC_ENC;

    (void) AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_ALLFMT, allocMod, sizeof (PcmcvtCmdSetAllfmt),
        &srcSetFmt);

    //Set a overflow protection mode in SRC module to avoid dsp not running if encoder buffer is overflow case.
    srcSetOverProtect.over_protect = USE_OVERFLOW_PROTECTION;

    (void) AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_OVERPROTECT, allocMod,
        sizeof (PcmcvtCmdSetOverProtect), &srcSetOverProtect);
    return;
}

/**
 * Set a audio encoder channel mode from decoded information.
 *
 * @param 	pEsInfoParam	[in] decoder ES info from decoder.
 * @return 	Channel Mode(0 : Stereo, 1 : Dual Mono).
 * @see		_AUDIO_DecodedInfoCb().
 */
static UINT8 _AUDIO_SetEncoderChMode (DecEvtESDecInfoParam * pEsInfoParam)
{
    UINT8 channelMode;

    LX_AUD_CODEC_T adecFormat;

    //Set a codec type.
    adecFormat = KDRV_AUDIO_ConvertCodecType (pEsInfoParam->media_type);

    //Set a default audio stereo channel number.
    channelMode = 0;

    //Set a dual mono channel mode for TP codec only
    if (adecFormat == LX_AUD_CODEC_AC3)
    {
        switch (pEsInfoParam->channel_mode)
        {
            case MS10DDC_CHANNELMODE_DUAL_MONO:
                channelMode = 1;
                break;

            default:
                channelMode = 0;
                break;
        }
    }
    else if (adecFormat == LX_AUD_CODEC_AAC)
    {
        switch (pEsInfoParam->channel_mode)
        {
            case MS10DDT_CHANNELMODE_DUAL_MONO:
                channelMode = 1;
                break;

            default:
                channelMode = 0;
                break;
        }
    }
    else if (adecFormat == LX_AUD_CODEC_MP3)
    {
        switch (pEsInfoParam->channel_mode)
        {
            case MP3DEC_CHANNELMODE_DUAL_MONO:
                channelMode = 1;
                break;

            default:
                channelMode = 0;
                break;
        }
    }

    return channelMode;
}

/**
 * open handler for audio encoder device
 *
 */
SINT32 KDRV_AUDIO_OpenEncoder (struct inode * inode, struct file * filp)
{
    UINT32 nMajor;
    UINT32 nMinor;
    struct aud_encoder_info *info;
    AUD_DEV_INFO_T *alloc_dev;
    LX_AUD_DEV_TYPE_T devType = LX_AUD_DEV_TYPE_NONE;

    info ("\n");

    nMajor = imajor (inode);
    nMinor = iminor (inode);

    filp->private_data = kcalloc (1, sizeof (struct aud_encoder_info), GFP_KERNEL);
    if (!filp->private_data)
    {
        error ("no mem\n");
        return -ENOMEM;
    }
    info = (struct aud_encoder_info *) filp->private_data;

    /* add to list */
    mutex_lock (&info_list_lock);
    list_add (&info->list, &info_list);
    mutex_unlock (&info_list_lock);


    /* Set device */
    devType = DEV_TYPE_BASE + nMinor;

    alloc_dev = AUDIO_RM_AllocDev (devType, DEFAULT_DEV_INDEX);
    if (!alloc_dev)
    {
        AUD_KDRV_ERROR ("%s.%d] devType[%d] is not available \n", __F__, __L__, devType);
        kfree (filp->private_data);
        return RET_ERROR;
    }

    info->alloc_dev = alloc_dev;
    info->alloc_dev->devType = devType;

    //Initialze a audio encoder module.
    _AUDIO_InitEncoderParam (info, alloc_dev);

    AUD_KDRV_PRINT ("%s.%d] Open Encoder device file (%d:%d)\n", __F__, __L__, nMajor, nMinor);

    return RET_OK;
}

struct aud_encoder_info *AUDIO_OpenEncoder (struct aud_encoder_info *info)
{
    AUD_ENC_LOCK ();

    if (!info)
    {
        info = kcalloc (1, sizeof (struct aud_encoder_info), GFP_KERNEL);
        if (!info)
        {
            AUD_ENC_UNLOCK ();
            error ("no mem\n");
            return NULL;
        }
        mutex_lock (&info_list_lock);
        list_add (&info->list, &info_list);
        mutex_unlock (&info_list_lock);
        info->free_on_close = TRUE;
    }

    info->alloc_dev = AUDIO_RM_AllocDev (LX_AUD_DEV_TYPE_ENC, DEFAULT_DEV_INDEX);
    if (!info->alloc_dev)
    {
        if (info->free_on_close)
        {
            mutex_lock (&info_list_lock);
            list_del (&info->list);
            mutex_unlock (&info_list_lock);
            kfree (info);
        }
        AUD_ENC_UNLOCK ();
        error ("no encoder dev\n");
        return NULL;
    }

    AUD_ENC_UNLOCK ();

    //Initialze a audio encoder module.
    _AUDIO_InitEncoderParam (info, info->alloc_dev);

    return info;
}

/**
 * close handler for audio encoder device
 *
 */
SINT32 KDRV_AUDIO_CloseEncoder (struct inode * inode, struct file * filp)
{
    SINT32 retVal = 0;
    UINT32 nMajor = imajor (inode);
    UINT32 nMinor = iminor (inode);
    struct aud_encoder_info *info = filp->private_data;

    if (info->alloc_dev)
    {
        retVal = AUDIO_CloseEncoder (info);
        if (retVal != RET_OK)
            AUD_KDRV_PRINT ("%s.%d: AUDIO_CloseEncoder() failed or already closed.\n", __F__,
                __L__);

        AUDIO_RM_FreeDev (info->alloc_dev);
        info->alloc_dev = NULL;
    }

    mutex_lock (&info_list_lock);
    list_del (&info->list);
    mutex_unlock (&info_list_lock);

    kfree (info);

    AUD_KDRV_PRINT ("%s.%d] Close Encoder device file  (%d:%d)\n", __F__, __L__, nMajor, nMinor);
    return retVal;
}

/**
 * ioctl handler for audio encoder device.
 *
 *
 * note: if you have some critial data, you should protect them using semaphore or spin lock.
 */
long KDRV_AUDIO_IoctlEncoder (struct file *filp, unsigned int cmd, unsigned long arg)
{
    SINT32 retVal = 0;
    SINT32 err = 0;

    struct aud_encoder_info *info = filp->private_data;

    /*
     * check if IOCTL command is valid or not.
     * - if magic value doesn't match, return error (-ENOTTY)
     * - if command is out of range, return error (-ENOTTY)
     *
     * note) -ENOTTY means "Inappropriate ioctl for device.
     */
    if (_IOC_TYPE (cmd) != AUD_ENC_IOC_MAGIC)
    {
        DBG_PRINT_WARNING ("invalid magic. magic=0x%02X\n", _IOC_TYPE (cmd));
        return -ENOTTY;
    }
    if (_IOC_NR (cmd) > AUD_ENC_IOC_MAXNR)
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
        case AUD_ENC_IO_START:
        {
            AUD_KDRV_TRACE ("%s.%d: [AUD_ENC_IOW_START] Called\n", __F__, __L__);
            retVal = AUDIO_StartEncoder (info);
            break;
        }

        case AUD_ENC_IO_STOP:
        {
            AUD_KDRV_TRACE ("%s.%d: [AUD_ENC_IOW_STOP] Called\n", __F__, __L__);
            retVal = AUDIO_StopEncoder (info);
            break;
        }

        case AUD_ENC_IO_FLUSH:
        {
            AUD_KDRV_TRACE ("%s.%d: [AUD_ENC_IOW_FLUSH] Called\n", __F__, __L__);
            retVal = AUDIO_FlushEncoder (info);
            break;
        }

        case AUD_ENC_IOW_SET_PARAM:
        {
            LX_AUD_ENCODER_PARAM_T encParam;

            AUD_KDRV_TRACE ("AUD_ENC_IOW_SET_PARAM_CODING\n");

            if (copy_from_user (&encParam, (void __user *) arg, sizeof (LX_AUD_ENCODER_PARAM_T)))
                return RET_ERROR;

            retVal = AUDIO_SetEncoderParam (info, &encParam);
            break;
        }

        case AUD_ENC_IOR_GET_KDRV_HANDLE:
        {
            AUD_KDRV_TRACE ("%s.%d: [AUD_ENC_IOW_GET_KDRV_HANDLE] Called\n", __F__, __L__);

            if (!info->alloc_dev)
            {
                error ("no dev yet\n");
                return RET_ERROR;
            }

            if (copy_to_user ((void *) arg, (void *) &(info->alloc_dev->dev), sizeof (UINT32)))
                return RET_ERROR;
            break;
        }

        case AUD_ENC_IOW_CONNECT:
        {
            UINT32 connectDev;
            AUD_DEV_INFO_T *connect_dev;

            AUD_KDRV_TRACE ("%s.%d: [AUD_ENC_IOW_CONNECT] Called\n", __F__, __L__);

            if (copy_from_user (&connectDev, (void __user *) arg, sizeof (UINT32)))
                return RET_ERROR;

            connect_dev = AUDIO_RM_GetDevInfo (connectDev);
            if (!connect_dev)
            {
                error ("unknown connect dev. %x\n", connectDev);
                return RET_ERROR;
            }

            retVal = AUDIO_ConnectEncoder (info, connect_dev);
            break;
        }

        case AUD_ENC_IOW_DISCONNECT:
        {
            UINT32 disconnectDev;
            AUD_DEV_INFO_T *disconnect_dev;

            AUD_KDRV_TRACE ("%s.%d: [AUD_ENC_IOW_DISCONNECT] Called\n", __F__, __L__);

            if (copy_from_user (&disconnectDev, (void __user *) arg, sizeof (UINT32)))
                return RET_ERROR;

            disconnect_dev = AUDIO_RM_GetDevInfo (disconnectDev);
            if (!disconnect_dev)
            {
                error ("wrong disconnect dev. %x\n", disconnectDev);
                return RET_ERROR;
            }

            retVal = AUDIO_DisconnectEncoder (info, disconnect_dev);
            break;
        }

        case AUD_ENC_IO_CLOSE_DEVICE:
        {
            AUD_KDRV_TRACE ("%s.%d: [AUD_ENC_IO_CLOSE_DEVICE] Called\n", __F__, __L__);
            if (info->alloc_dev)
                retVal = AUDIO_CloseEncoder (info);
            break;
        }

        default:
        {
            /* redundant check but it seems more readable */
            AUD_KDRV_ERROR ("Invalid IOCTL Call!!!\n");
            retVal = RET_INVALID_IOCTL;
            break;
        }
    }

    return retVal;
}

#ifdef CONFIG_COMPAT
long KDRV_AUDIO_CompatIoctlEncoder (struct file *filp, unsigned int cmd, unsigned long arg)
{
    long ret;

    ret = KDRV_AUDIO_IoctlEncoder (filp, cmd, arg);

    return ret;
}
#endif

static SINT32 _AUDIO_EncDecodedInfoCb (void *_param, int _paramLen, void *_cbParam)
{
    UINT32 channelMode = 0;

    AUD_DEV_INFO_T *alloc_dev;
    ADEC_MODULE_ID allocMod_SRC = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocModule_ENC = ADEC_MODULE_NOT_DEF;

    DecEvtESDecInfoParam *pDecInfoParam = (DecEvtESDecInfoParam *) _param;
    struct aud_encoder_info *pEncoderInfo = _cbParam;

    alloc_dev = pEncoderInfo->alloc_dev;
    if (!alloc_dev)
    {
        error ("no dev\n");
        return RET_ERROR;
    }

    // Print For Debug
    if (_paramLen != sizeof (DecEvtESDecInfoParam))
    {
        AUD_KDRV_ERROR ("Enc Info : Param Length Error[Expected:%zd][Input:%d]\n",
            sizeof (DecEvtESDecInfoParam), _paramLen);
        return RET_ERROR;
    }

    //Update a encoder information by decoder information.
    pEncoderInfo->bDecInfoStarted = TRUE;

    // Set SRC config
    allocMod_SRC = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_PCMCVT);
    if (allocMod_SRC == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("%s.%d] AUDIO_RM_FindModuleType is not found \n", __F__, __L__);
        return RET_ERROR;
    }

    //Check a previous information if changed now.
    if ((pEncoderInfo->samplingFreq != pDecInfoParam->sample_rate)
        || (pEncoderInfo->ui32NumOfChannel != pDecInfoParam->num_of_channel)
        || (pEncoderInfo->ui32BitPerSample != pDecInfoParam->bit_per_sample))
    {
        _AUDIO_SetSRCEncoder (allocMod_SRC, pDecInfoParam->sample_rate,
            pDecInfoParam->num_of_channel, pDecInfoParam->bit_per_sample);
    }

    //Set a AAC ENC Config
    allocModule_ENC = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_ENCODER);
    if (allocModule_ENC == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("%s.%d] AUDIO_RM_FindModuleType is not found \n", __F__, __L__);
        return RET_ERROR;
    }

    //Set Encoder Params
    if (pEncoderInfo->encoderParam.codecType == LX_AUD_CODEC_AAC_ENC)
    {
        AacEncCmdSetParam aacEncSetParam;

        //Get a Channel Mode for decoder information.
        channelMode = _AUDIO_SetEncoderChMode (pDecInfoParam);

        //Check a previous channel mode for audio encoder.
        if (pEncoderInfo->ui32ChannelMode != channelMode)
        {
            //From SRC parameters for encoder
            aacEncSetParam.i_samp_freq = LX_AUD_SAMPLING_FREQ_48_KHZ;
            aacEncSetParam.i_pcm_wd_sz = AUD_ENC_BITS_PER_SAMPLE_OF_SRC_ENC;
            aacEncSetParam.i_num_chan = AUD_ENC_NUM_OF_CHANNEL_OF_SRC_ENC;

            //Input Output Bitrate(72KBps to reduce feeding rate.)
            aacEncSetParam.i_bitrate = AUD_ENC_DEFAULT_BITRATE;

            //Encode Parameter(Channel mode => 0 : stereo(default), 1 : dual-mono)
            aacEncSetParam.i_ch_mode = channelMode;

            //Update a global value.
            pEncoderInfo->ui32ChannelMode = channelMode;

            //Checks a encoder start status.
            if (pEncoderInfo->status != AUD_STATUS_START)
            {
                AUDIO_IMC_SendCmdParam (AACENC_CMD_SET_PARAM, allocModule_ENC,
                    sizeof (AacEncCmdSetParam), &aacEncSetParam);

                AUD_KDRV_DEBUG ("[%s] mod(%x), Fs(%d) Bs(%d) Ch(%d) Br(%d)\n",
                    __F__, allocModule_ENC, aacEncSetParam.i_samp_freq,
                    aacEncSetParam.i_pcm_wd_sz, aacEncSetParam.i_num_chan,
                    aacEncSetParam.i_bitrate);
            }
            else
            {
                //Restarts a Audio Encoder to set channel mode if channel mode is changed.
                (void) AUDIO_IMC_SendCmd (ADEC_CMD_STOP, allocModule_ENC);
                (void) AUDIO_IMC_SendCmdParam (AACENC_CMD_SET_PARAM,
                    allocModule_ENC, sizeof (AacEncCmdSetParam), &aacEncSetParam);
                (void) AUDIO_IMC_SendCmd (ADEC_CMD_INIT, allocModule_ENC);
                (void) AUDIO_IMC_SendCmd (ADEC_CMD_START, allocModule_ENC);

                AUD_KDRV_DEBUG ("[%s] AENC Restarted!!! => Cm(%d)\n", __F__, channelMode);
            }
        }
    }
    else
    {
        AUD_KDRV_ERROR ("[%s] This codec(%d) is not supported.\n", __F__,
            pEncoderInfo->encoderParam.codecType);
    }

    //Update a encoder information by decoder information.
    pEncoderInfo->samplingFreq = pDecInfoParam->sample_rate;
    pEncoderInfo->ui32NumOfChannel = pDecInfoParam->num_of_channel;
    pEncoderInfo->ui32BitPerSample = pDecInfoParam->bit_per_sample;

    //Starts a encoder by decoder information.
    if (pEncoderInfo->status != AUD_STATUS_START)
        AUDIO_StartEncoder (pEncoderInfo);

    AUD_KDRV_DEBUG ("Enc Info(%d) : Fs(%d), Ch(%d), Bs(%d), Cm(%d)\n",
        alloc_dev->dev, pEncoderInfo->samplingFreq, pEncoderInfo->ui32NumOfChannel,
        pEncoderInfo->ui32BitPerSample, channelMode);

    return RET_OK;
}

/**
 * Start Encoder.
 *
 * @param 	allocDev		[in] a allocated encoder device.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlEncoder(), KDRV_AUDIO_RestartEncoder()
 */
SINT32 AUDIO_StartEncoder (struct aud_encoder_info * info)
{
    SINT32 retVal = RET_OK;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    LX_AUD_DEV_TYPE_T devType;
    ADEC_MODULE_ID moduleId = ADEC_MODULE_NOT_DEF;

    AUD_ENC_LOCK ();

    /* Check a decoder information for encoder module. */
    if (info->bDecInfoStarted == FALSE)
    {
        /* Get a connected audio decoder information. */
        devType = info->encoderConnect.devType;
        if (devType != LX_AUD_DEV_TYPE_DEC)
        {
            AUD_ENC_UNLOCK ();
            AUD_KDRV_ERROR ("%s.%d] Audio devType is not decoder.\n", __F__, __L__);
            return RET_ERROR;
        }

        moduleId =
            AUDIO_RM_FindModuleType (info->encoderConnect.connect_dev, ADEC_MOD_TYPE_DECODER);
        if (moduleId == ADEC_MODULE_NOT_DEF)
        {
            AUD_ENC_UNLOCK ();
            AUD_KDRV_ERROR ("%s.%d: audio module is Unknown\n", __F__, __L__);
            return RET_ERROR;
        }

        /* Set a decoder notification to get a decoder information. */
        retVal = AUDIO_IMC_SendCmd (ADEC_CMD_GET_DECINFO, moduleId);

        AUD_ENC_UNLOCK ();
        AUD_KDRV_PRINT ("Send GET_DECINFO CMD [%d] \n", moduleId);
        return retVal;
    }

    // Start src
    moduleId = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_PCMCVT);
    if (moduleId != ADEC_MODULE_NOT_DEF)
    {
        AUDIO_IMC_SendCmd (ADEC_CMD_INIT, moduleId);
        AUDIO_IMC_SendCmd (ADEC_CMD_START, moduleId);
    }

    // Start encoder
    moduleId = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_ENCODER);
    if (moduleId != ADEC_MODULE_NOT_DEF)
    {
        AUDIO_IMC_SendCmd (ADEC_CMD_INIT, moduleId);
        AUDIO_IMC_SendCmd (ADEC_CMD_START, moduleId);
    }

    info->status = AUD_STATUS_START;

    AUD_ENC_UNLOCK ();

    return retVal;
}

/**
 * Stop Encoder.
 *
 * @param 	allocDev		[in] a allocated encoder device.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlEncoder(), KDRV_AUDIO_ResetEncoder()
 */
SINT32 AUDIO_StopEncoder (struct aud_encoder_info * info)
{
    SINT32 retVal = RET_OK;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;
    ADEC_MODULE_ID moduleId = ADEC_MODULE_NOT_DEF;

    AUD_ENC_LOCK ();

    // Stop encoder
    moduleId = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_ENCODER);
    if (moduleId != ADEC_MODULE_NOT_DEF)
    {
        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, moduleId);
    }

    // Stop src
    moduleId = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_PCMCVT);
    if (moduleId != ADEC_MODULE_NOT_DEF)
    {
        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, moduleId);
    }

    info->status = AUD_STATUS_STOP;

    AUD_ENC_UNLOCK ();

    return retVal;
}

/**
 * Flush Encoder.
 *
 * @param 	allocDev		[in] a allocated encoder device.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlEncoder(), KDRV_AUDIO_ResetEncoder()
 */
SINT32 AUDIO_FlushEncoder (struct aud_encoder_info * info)
{
    SINT32 retVal = RET_OK;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    ImcCmdFlushParam flushParam;
    ADEC_MODULE_ID moduleId = ADEC_MODULE_NOT_DEF;

    AUD_ENC_LOCK ();

    memset (&flushParam, 0, sizeof (ImcCmdFlushParam));
    flushParam.num_of_port = 1;
    flushParam.port_list[0] = MOD_IN_PORT (0);

    // Flush encoder
    moduleId = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_ENCODER);
    if (moduleId != ADEC_MODULE_NOT_DEF)
    {
        AUDIO_IMC_SendCmdParam (ADEC_CMD_FLUSH, moduleId, sizeof (ImcCmdFlushParam), &flushParam);
        AUD_KDRV_PRINT ("ADEC_CMD_FLUSH [%s] \n", ModuleList_GetModuleName (moduleId));
    }

    // Flush src
    moduleId = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_PCMCVT);
    if (moduleId != ADEC_MODULE_NOT_DEF)
    {
        AUDIO_IMC_SendCmdParam (ADEC_CMD_FLUSH, moduleId, sizeof (ImcCmdFlushParam), &flushParam);
        AUD_KDRV_PRINT ("ADEC_CMD_FLUSH [%s] \n", ModuleList_GetModuleName (moduleId));
    }

    AUD_ENC_UNLOCK ();

    return retVal;
}

/**
 * Connect other device to Encoder.
 *
 * @param 	allocDev		[in] a allocated encoder device.
 * @param 	connectDev		[in] Device to connect.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlEncoder(), KDRV_AUDIO_ResetEncoderParam()
*/
SINT32 AUDIO_ConnectEncoder (struct aud_encoder_info * info, AUD_DEV_INFO_T * pConnectDevInfo)
{
    SINT32 retVal = 0;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    ADEC_MODULE_ID connectMod = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_SRC = ADEC_MODULE_NOT_DEF;
    AUD_BUFFER_TYPE_T bufferType = AUD_BUFFER_TYPE_NONE;
    ADEC_CORE_TYPE coreType = ADEC_CORE_NOT_DEF;

    PcmcvtCmdSetGain srcSetGain;

    if (pConnectDevInfo == NULL || alloc_dev == NULL)
    {
        AUD_KDRV_DEBUG ("%s.%d] Check pConnectDevInfo[%p] alloc_dev[%p] \n", __F__, __L__,
            pConnectDevInfo, alloc_dev);
        return RET_ERROR;
    }

    AUD_ENC_LOCK ();

    if (pConnectDevInfo->devType == LX_AUD_DEV_TYPE_DEC)
    {
        connectMod = AUDIO_RM_FindModuleType (pConnectDevInfo, ADEC_MOD_TYPE_DECODER);
        if (connectMod == ADEC_MODULE_NOT_DEF)
        {
            AUD_ENC_UNLOCK ();
            AUD_KDRV_RMD ("%s.%d] AUDIO_RM_FindModuleType failed.\n", __F__, __L__);
            return RET_ERROR;
        }

        bufferType = AUD_BUFFER_TYPE_NONE;
        coreType = ADEC_CORE_DSP0;
    }
    else if (pConnectDevInfo->devType == LX_AUD_DEV_TYPE_MAS)
    {
        connectMod = AUDIO_RM_FindModuleType (pConnectDevInfo, ADEC_MOD_TYPE_MIXER);
        if (connectMod == ADEC_MODULE_NOT_DEF)
        {
            AUD_ENC_UNLOCK ();
            AUD_KDRV_RMD ("%s.%d] AUDIO_RM_FindModuleType failed.\n", __F__, __L__);
            return RET_ERROR;
        }

        bufferType = AUD_BUFFER_TYPE_ENC;
        coreType = ADEC_CORE_DSP1;
    }
    else
    {
        AUD_ENC_UNLOCK ();
        AUD_KDRV_RMD ("%s.%d] devType(%d) is not supported.\n", __F__, __L__,
            pConnectDevInfo->devType);
        return RET_ERROR;
    }

    /* Allocate a SRC Module for Encoder */
    if (coreType == ADEC_CORE_DSP0)
    {
        allocMod_SRC =
            AUDIO_RM_AllocModule (ADEC_MOD_TYPE_PCMCVT, coreType, ADEC_MODULE_PCMCVT_D10);
        if (allocMod_SRC == ADEC_MODULE_NOT_DEF)
        {
            allocMod_SRC =
                AUDIO_RM_AllocModule (ADEC_MOD_TYPE_PCMCVT, coreType, ADEC_MODULE_PCMCVT_D11);
            if (allocMod_SRC == ADEC_MODULE_NOT_DEF)
            {
                AUD_ENC_UNLOCK ();
                AUD_KDRV_ERROR ("%s.%d] AUDIO_RM_AllocModule[%d] failed. \n", __F__, __L__,
                    ADEC_MOD_TYPE_PCMCVT);
                return RET_ERROR;
            }
        }
    }
    else
    {
        allocMod_SRC = AUDIO_RM_AllocModule (ADEC_MOD_TYPE_PCMCVT, coreType, ADEC_MODULE_NOT_DEF);
        if (allocMod_SRC == ADEC_MODULE_NOT_DEF)
        {
            AUD_ENC_UNLOCK ();
            AUD_KDRV_ERROR ("%s.%d] AUDIO_RM_AllocModule[%d] failed. \n", __F__, __L__,
                ADEC_MOD_TYPE_PCMCVT);
            return RET_ERROR;
        }
    }

    /* Set a default SRC format for encoder */
    _AUDIO_SetSRCEncoder (allocMod_SRC, LX_AUD_SAMPLING_FREQ_48_KHZ,
        AUD_ENC_NUM_OF_CHANNEL_OF_SRC_ENC, AUD_ENC_BITS_PER_SAMPLE_OF_SRC_ENC);


    /* Set a SRC_DEC gain. */
    srcSetGain.GainEnable = 1;
    srcSetGain.Gain = info->ui32Volume;
    AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_GAIN, allocMod_SRC, sizeof (PcmcvtCmdSetGain),
        &srcSetGain);

    /* Allocate a Encoder SRC to Encoder Module */
    retVal = AUDIO_CM_InsertModuleFirst (info->alloc_dev, allocMod_SRC, bufferType);
    if (retVal != RET_OK)
    {
        AUD_ENC_UNLOCK ();
        AUD_KDRV_ERROR ("%s.%d] AUDIO_CM_InsertModuleLast(%d) failed!!!\n", __F__, __L__, retVal);
        return RET_ERROR;
    }

    retVal = AUDIO_CM_ConnectModules (alloc_dev, connectMod, allocMod_SRC, AUD_BUFFER_TYPE_NONE);
    if (retVal != RET_OK)
    {
        AUD_ENC_UNLOCK ();
        AUD_KDRV_ERROR ("%s.%d] AUDIO_CM_ConnectModules(%d) failed!!!\n", __F__, __L__, retVal);
        return RET_ERROR;
    }

    if (pConnectDevInfo->devType == LX_AUD_DEV_TYPE_DEC)
    {
        if (IS_NEW_MODULE (connectMod))
            AUDIO_IMC_RegisterNamedEvent (alloc_dev, info,
                _AUDIO_EncDecodedInfoCb, connectMod, "dec_info", IMC_ACTION_REPEAT);
        else
            AUDIO_IMC_RegisterEvent (alloc_dev, info,
                _AUDIO_EncDecodedInfoCb, connectMod, DEC_EVT_ES_DEC_INFO, IMC_ACTION_REPEAT, 1);
    }

    //Send a IMC command - INIT & START
    AUDIO_IMC_SendCmd (ADEC_CMD_INIT, allocMod_SRC);
    AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_SRC);

    if (info->bResetting == FALSE)
    {
        info->encoderConnect.devType = pConnectDevInfo->devType;
        info->encoderConnect.connect_dev = pConnectDevInfo;
    }

    AUD_ENC_UNLOCK ();

    AUD_KDRV_PRINT ("%s.%d] ConnectEncoder : Fs(%d), Ch(%d), Bs(%d)\n", __F__,
        __L__, info->samplingFreq, info->ui32NumOfChannel, info->ui32BitPerSample);
    return RET_OK;
}

/**
 * Disconnect other device to Encoder.
 * @see
*/
SINT32 AUDIO_DisconnectEncoder (struct aud_encoder_info * info, AUD_DEV_INFO_T * disconnect_dev)
{
    SINT32 retVal = 0;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    ADEC_MODULE_ID disconnectMod = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_SRC = ADEC_MODULE_NOT_DEF;

    AUD_ENC_LOCK ();

    if (!alloc_dev || !disconnect_dev)
    {
        AUD_ENC_UNLOCK ();
        error ("%p, %p\n", alloc_dev, disconnect_dev);
        return RET_ERROR;
    }

    if (disconnect_dev->devType == LX_AUD_DEV_TYPE_DEC)
    {
        /* Find a BYPASS module in connected decoder module. */
        disconnectMod = AUDIO_RM_FindModuleType (disconnect_dev, ADEC_MOD_TYPE_DECODER);
        if (disconnectMod == ADEC_MODULE_NOT_DEF)
        {
            AUD_ENC_UNLOCK ();
            AUD_KDRV_RMD ("%s.%d] AUDIO_ConnectEncoder : No Valid Connection Trial\n", __F__,
                __L__);
            return RET_ERROR;
        }
    }
    else if (disconnect_dev->devType == LX_AUD_DEV_TYPE_MAS)
    {
        disconnectMod = AUDIO_RM_FindModuleType (disconnect_dev, ADEC_MOD_TYPE_MIXER);
        if (disconnectMod == ADEC_MODULE_NOT_DEF)
        {
            AUD_ENC_UNLOCK ();
            AUD_KDRV_RMD ("%s.%d] AUDIO_ConnectEncoder : No Valid Connection Trial\n", __F__,
                __L__);
            return RET_ERROR;
        }
    }
    else
    {
        AUD_ENC_UNLOCK ();
        AUD_KDRV_RMD ("No Valid Disconnection Trial\n");
        return RET_ERROR;
    }

    allocMod_SRC = AUDIO_CM_FindHeadModule (alloc_dev);
    if (allocMod_SRC == ADEC_MODULE_NOT_DEF)
    {
        AUD_ENC_UNLOCK ();
        AUD_KDRV_ERROR ("%s.%d] AUDIO_CM_FindHeadModule is failed!!!\n", __F__, __L__);
        return RET_ERROR;
    }

    retVal = AUDIO_CM_DisconnectModules (disconnectMod, allocMod_SRC);
    if (retVal != 0)
    {
        AUD_ENC_UNLOCK ();
        AUD_KDRV_ERROR ("%s.%d] AUDIO_CM_DisconnectModules(%d) is failed!!!\n", __F__, __L__,
            retVal);
        return RET_ERROR;
    }

    AUD_ENC_UNLOCK ();
    return RET_OK;
}

SINT32 AUDIO_SetEncoderParam (struct aud_encoder_info * info, LX_AUD_ENCODER_PARAM_T * pParam)
{
    SINT32 retVal = 0;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    ADEC_MODULE_ID managerModule = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_ENC = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_SRC = ADEC_MODULE_NOT_DEF;

    CmCmdCreateModule createModule;

    if (pParam == NULL)
    {
        AUD_KDRV_ERROR ("%s.%d: pParam is NULL.\n", __F__, __L__);
        return RET_ERROR;
    }
    if (alloc_dev == NULL)
    {
        AUD_KDRV_ERROR ("%s.%d:alloc_dev is NULL.\n", __F__, __L__);
        return RET_ERROR;
    }


    AUD_ENC_LOCK ();

    allocMod_ENC = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_ENCODER);
    if (allocMod_ENC == ADEC_MODULE_NOT_DEF)
    {
        /* Allocate a Encoder Module */
        allocMod_ENC = AUDIO_RM_AllocModule (ADEC_MOD_TYPE_ENCODER, ADEC_CORE_DSP0, allocMod_ENC);
        if (allocMod_ENC == ADEC_MODULE_NOT_DEF)
        {
            AUD_ENC_UNLOCK ();
            AUD_KDRV_ERROR ("%s.%d] AUDIO_RM_AllocModule[%d] is failed. \n", __F__, __L__,
                ADEC_MOD_TYPE_ENCODER);
            return RET_ERROR;
        }

        /* Get a Manager Module for Encoder */
        managerModule = AUDIO_RM_GetManagerModule (allocMod_ENC);
        if (managerModule != ADEC_MODULE_NOT_DEF)
        {
            createModule.module_id = allocMod_ENC;
            createModule.module_param.codec_param.media_type =
                KDRV_AUDIO_ConvertMediaType (pParam->codecType);

            AUDIO_IMC_SendCmdParam (CM_CMD_CREATE_MODULE, managerModule, sizeof (CmCmdCreateModule),
                &createModule);

            AUD_KDRV_PRINT ("%s.%d: CM_CMD_CREATE_MODULE, ENC : 0x%x : %d\n",
                __F__, __L__, createModule.module_id,
                createModule.module_param.codec_param.media_type);
        }
        retVal = AUDIO_CM_InsertModuleLast (alloc_dev, allocMod_ENC, AUD_BUFFER_TYPE_NONE);
        if (retVal != 0)
        {
            AUD_ENC_UNLOCK ();
            AUD_KDRV_ERROR ("%s.%d] AUDIO_CM_InsertModuleLast(%d) is failed!!!\n", __F__, __L__,
                retVal);
            return RET_ERROR;
        }
    }

    //Copy a encoder parameters : bitrate only
    memcpy (&(info->encoderParam), pParam, sizeof (LX_AUD_ENCODER_PARAM_T));

    //Set Encoder and SRC Params
    if (pParam->codecType == LX_AUD_CODEC_AAC_ENC)
    {
        AacEncCmdSetParam aacEncSetParam;

        //From SRC parameters for encoder
        aacEncSetParam.i_samp_freq = LX_AUD_SAMPLING_FREQ_48_KHZ;
        aacEncSetParam.i_pcm_wd_sz = AUD_ENC_BITS_PER_SAMPLE_OF_SRC_ENC;
        aacEncSetParam.i_num_chan = AUD_ENC_NUM_OF_CHANNEL_OF_SRC_ENC;

        // Input Output Bitrate
        //aacEncSetParam.i_bitrate   = _gEncoderInfo[encIndex].encoderParam.bitRate;
        aacEncSetParam.i_bitrate = AUD_ENC_DEFAULT_BITRATE;

        //Encode Parameter(Channel mode => 0 : stereo(default), 1 : dual-mono)
        aacEncSetParam.i_ch_mode = 0;

        //Update a global value.
        info->ui32ChannelMode = 0;      //Stereo

        AUDIO_IMC_SendCmdParam (AACENC_CMD_SET_PARAM, allocMod_ENC, sizeof (AacEncCmdSetParam),
            &aacEncSetParam);

        AUD_KDRV_PRINT ("%s.%d] mod(%x), Fs(%d) Bs(%d) Ch(%d) Br(%d)\n", __F__,
            __L__, allocMod_ENC, aacEncSetParam.i_samp_freq,
            aacEncSetParam.i_pcm_wd_sz, aacEncSetParam.i_num_chan, aacEncSetParam.i_bitrate);
    }
    else
    {
        AUD_KDRV_ERROR ("%s.%d] This codecType(%d) is not supported.\n", __F__, __L__,
            pParam->codecType);
        return RET_ERROR;
    }

    /* Set a SRC_DEC gain. */
    allocMod_SRC = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_PCMCVT);
    if (allocMod_SRC != ADEC_MODULE_NOT_DEF)
    {
        PcmcvtCmdSetGain srcSetGain;

        srcSetGain.GainEnable = 1;
        srcSetGain.Gain = pParam->ui32Volume;
        AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_GAIN, allocMod_SRC, sizeof (PcmcvtCmdSetGain),
            &srcSetGain);
    }

    info->ui32Volume = pParam->ui32Volume;

    alloc_dev->devOutType = LX_AUD_DEV_OUT_ES;

    AUD_ENC_UNLOCK ();

    AUD_KDRV_DEBUG ("bitRate[%d], volume[0x%X]", pParam->bitRate, pParam->ui32Volume);

    return RET_OK;
}

SINT32 AUDIO_CloseEncoder (struct aud_encoder_info * info)
{
    SINT32 retVal = 0;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    ADEC_MODULE_ID allocModule_SRC = ADEC_MODULE_NOT_DEF;

    PcmcvtCmdSetGain srcSetGain;

    if (info->bClosed == TRUE)
    {
        AUD_KDRV_PRINT (" decIndex[%d] is already closed. \n", info->ui32AllocDev);
        return RET_OK;
    }

    AUDIO_IMC_RemoveAllEvent (alloc_dev);

    AUD_ENC_LOCK ();

    retVal = AUDIO_CM_DisconnectAllModules (alloc_dev);
    if (retVal == RET_ERROR)
    {
        AUD_KDRV_ERROR ("%s.%d] AUDIO_CM_DisconnectAllModules is failed in dev[%d] \n", __F__,
            __L__, alloc_dev->dev);
    }

    allocModule_SRC = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_PCMCVT);
    if (allocModule_SRC != ADEC_MODULE_NOT_DEF)
    {
        srcSetGain.GainEnable = 0;
        srcSetGain.Gain = 0xFFFFFFFF;

        AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_GAIN, allocModule_SRC, sizeof (PcmcvtCmdSetGain),
            &srcSetGain);

        info->ui32Volume = 0xFFFFFFFF;
    }
    AUDIO_RM_ReleaseDev (alloc_dev);

    //Clear a encoder resource.
    info->bClosed = TRUE;
    info->ui32AllocDev = 0;

    // when ATV Encoding is stopped, Start Decoding ATMOS.
    AUDIO_NotifyEvent_ (LX_AUD_DEV_DEC0, LX_AUD_EVENT_DEC_DECODED_INFO);
    AUDIO_NotifyEvent_ (LX_AUD_DEV_DEC1, LX_AUD_EVENT_DEC_DECODED_INFO);

    if (info->free_on_close)
    {
        AUDIO_RM_FreeDev (info->alloc_dev);
        info->alloc_dev = NULL;

        mutex_lock (&info_list_lock);
        list_del (&info->list);
        mutex_unlock (&info_list_lock);

        kfree (info);
    }

    AUD_ENC_UNLOCK ();

    AUD_KDRV_PRINT ("%s.%d] Close Device.\n", __F__, __L__);
    return RET_OK;
}

void KDRV_AUDIO_ResetEncoder (void)
{
    struct aud_encoder_info *info;

    SINT32 retVal = RET_OK;
    SINT32 j = 0;

    mutex_lock (&info_list_lock);

    list_for_each_entry (info, &info_list, list)
    {
        AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;
        if (!alloc_dev)
            continue;

        info->bResetting = TRUE;

        AUDIO_StopEncoder (info);
        AUDIO_FlushEncoder (info);

        AUDIO_DisconnectEncoder (info, info->encoderConnect.connect_dev);

        AUDIO_CM_DisconnectAllModules (alloc_dev);
        for (j = (alloc_dev->numMod - 1); j >= 0; j--)
        {
            ADEC_MODULE_ID modId = ADEC_MODULE_NOT_DEF;

            if (alloc_dev->pModInfo[j] != NULL)
                modId = alloc_dev->pModInfo[j]->mod;

            if (modId == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_DEBUG ("%s.%d] modId[%x] is NULL.\n", __F__, __L__, alloc_dev->dev);
                continue;
            }

            retVal = AUDIO_RM_RemoveModule (alloc_dev, modId);
            if (retVal < RET_OK)
            {
                AUD_KDRV_DEBUG
                    ("%s.%d] AUDIO_RM_RemoveModule(%x, %d) is failed(%d)!!!\n", __F__, __L__,
                    alloc_dev->dev, modId, retVal);
                continue;
            }

            AUDIO_RM_FreeModule (modId);
        }
    }
    mutex_unlock (&info_list_lock);
}

void KDRV_AUDIO_ResetEncoderParam (void)
{
    struct aud_encoder_info *info;

    mutex_lock (&info_list_lock);
    list_for_each_entry (info, &info_list, list)
    {
        LX_AUD_ENCODER_PARAM_T *pEncInfoParam = NULL;
        if (!info->alloc_dev)
        {
            AUD_KDRV_DEBUG ("%s.%d] allocDev\n", __F__, __L__);
            continue;
        }

        pEncInfoParam = &(info->encoderParam);
        AUDIO_SetEncoderParam (info, pEncInfoParam);
        AUDIO_ConnectEncoder (info, info->encoderConnect.connect_dev);
    }
    mutex_unlock (&info_list_lock);
}

void KDRV_AUDIO_RestartEncoder (void)
{
    struct aud_encoder_info *info;

    mutex_lock (&info_list_lock);
    list_for_each_entry (info, &info_list, list)
    {
        if (!info->alloc_dev)
        {
            AUD_KDRV_DEBUG ("%s.%d] allocDev\n", __F__, __L__);
            continue;
        }

        AUDIO_StartEncoder (info);
        info->bResetting = FALSE;
    }
    mutex_unlock (&info_list_lock);
}

/**
 * Redemand Decoded Notification.
 * @see
*/
void KDRV_AUDIO_RedemandDecodedNotiEncoder (void)
{
    UINT32 tempCheckStartCount = 0;
    UINT32 allocDev;
    SINT32 i = 0;
    ADEC_MODULE_ID moduleId = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID tempModuleId = ADEC_MODULE_NOT_DEF;

    struct aud_encoder_info *info;

    mutex_lock (&info_list_lock);
    list_for_each_entry (info, &info_list, list)
    {
        allocDev = info->ui32AllocDev;
        if (allocDev < LX_AUD_DEV_ENC0 || allocDev > LX_AUD_DEV_ENC1)
        {
            continue;
        }

        /* Set a decoder notification to get a decoder information. */
        if (info->status != AUD_STATUS_START)
        {
            if (info->encoderConnect.devType == LX_AUD_DEV_TYPE_DEC)
            {
                moduleId =
                    AUDIO_RM_FindModuleType (info->encoderConnect.connect_dev,
                    ADEC_MOD_TYPE_DECODER);
                if (moduleId == ADEC_MODULE_NOT_DEF)
                {
                    AUD_KDRV_DEBUG ("%s.%d: audio module is Unknown\n", __F__, __L__);
                    continue;
                }

                tempCheckStartCount = _gEncoderCheckStartCount[i]++;

                if ((tempCheckStartCount > COUNT_MIN_CHECK_START)
                    && (tempCheckStartCount <= COUNT_MAX_CHECK_START))
                {
                    if (moduleId != tempModuleId)
                    {
                        (void) AUDIO_IMC_SendCmd (ADEC_CMD_GET_DECINFO, moduleId);
                        tempModuleId = moduleId;

                        AUD_KDRV_DEBUG ("%s.%d] ADEC_CMD_GET_DECINFO.\n", __F__, __L__);
                    }
                }
            }
        }
    }
    mutex_unlock (&info_list_lock);
}
