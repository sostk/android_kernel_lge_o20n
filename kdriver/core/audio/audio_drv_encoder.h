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



/** @file audio_drv_encoder.h
 *
 *  driver interface header for audio device. ( used only within kdriver )
 *  audio device will teach you how to make device driver with new platform.
 *
 *  @author wonchang.shin (wonchang.shin@lge.com)
 *  @version    0.1
 *  @date       2012.04.25
 *
 *  @addtogroup lg1150_audio
 *  @{
 */

#ifndef _AUDIO_DRV_ENCODER_H_
#define _AUDIO_DRV_ENCODER_H_

#include <linux/kernel.h>

#include "audio_kapi_encoder.h"

/**
 * AUDIO Encoder Information.
 */
struct aud_encoder_info
{
    struct list_head list;

    UINT32 ui32AllocDev;
    LX_AUD_ENCODER_PARAM_T encoderParam;

    LX_AUD_SAMPLING_FREQ_T samplingFreq;        ///< Audio Sampling Frequency Info.
    UINT32 ui32NumOfChannel;    ///< The number of channnel of PCM
    UINT32 ui32BitPerSample;    ///< The bit per sample of PCM data
    UINT32 ui32Volume;          ///< The volume for DEC SRC
    UINT32 ui32ChannelMode;     ///< The channel mode for AENC Module.
    AUD_STATUS_T status;
    UINT32 bDecInfoStarted;
    UINT32 bClosed;
    UINT32 bResetting;          // For Reset Recovery
    AUD_CONNECT_T encoderConnect;       // For Reset Recovery
    BOOLEAN free_on_close;      // used by alsa driver
    struct aud_dev_info *alloc_dev;
};

SINT32  KDRV_AUDIO_OpenEncoder(struct inode *inode, struct file *filp);
SINT32  KDRV_AUDIO_CloseEncoder(struct inode *inode, struct file *filp);
long KDRV_AUDIO_IoctlEncoder(struct file *filp, unsigned int cmd, unsigned long arg);
#ifdef CONFIG_COMPAT
long KDRV_AUDIO_CompatIoctlEncoder(struct file *filp, unsigned int cmd, unsigned long arg);
#endif

struct aud_encoder_info *AUDIO_OpenEncoder (struct aud_encoder_info *info);
SINT32 AUDIO_CloseEncoder (struct aud_encoder_info *info);
SINT32 AUDIO_StartEncoder (struct aud_encoder_info *info);
SINT32 AUDIO_StopEncoder (struct aud_encoder_info *info);
SINT32 AUDIO_FlushEncoder (struct aud_encoder_info *info);
SINT32 AUDIO_ConnectEncoder (struct aud_encoder_info *info, AUD_DEV_INFO_T * connect_dev);
SINT32 AUDIO_DisconnectEncoder (struct aud_encoder_info *info, AUD_DEV_INFO_T * disconnect_dev);
SINT32 AUDIO_SetEncoderParam (struct aud_encoder_info *info, LX_AUD_ENCODER_PARAM_T *pParam);

void    KDRV_AUDIO_ResetEncoder(void);
void    KDRV_AUDIO_ResetEncoderParam(void);
void    KDRV_AUDIO_RestartEncoder(void);
void    KDRV_AUDIO_RedemandDecodedNotiEncoder(void);

#endif /* _AUDIO_DRV_ENCODER_H_ */

