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



/** @file audio_drv_capturer.h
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

#ifndef _AUDIO_DRV_CAPTURER_H_
#define _AUDIO_DRV_CAPTURER_H_

#include <linux/kernel.h>

struct aud_capturer_info;

int KDRV_AUDIO_CapturerInit (void);

int KDRV_AUDIO_OpenCapture (struct inode *inode, struct file *filp);
int KDRV_AUDIO_CloseCapture (struct inode *inode, struct file *filp);
long KDRV_AUDIO_IoctlCapture (struct file *filp, unsigned int cmd, unsigned long arg);
#ifdef CONFIG_COMPAT
long KDRV_AUDIO_CompatIoctlCapture (struct file *filp, unsigned int cmd, unsigned long arg);
#endif
ssize_t KDRV_AUDIO_ReadCapture (struct file *filp, char __user *data, size_t size, loff_t *off);
unsigned int KDRV_AUDIO_PollCapture (struct file *filp, struct poll_table_struct *pt);

void KDRV_AUDIO_ResetCapturer(void);
void KDRV_AUDIO_ResetCapturerParam(void);
void KDRV_AUDIO_RestartCapturer(void);

void KDRV_AUDIO_SetAcmodPcmcvtPcmRen (int acmod);

struct aud_capturer_info *AUDIO_OpenCapture (struct aud_capturer_info *info);
SINT32 AUDIO_CloseCapture (struct aud_capturer_info *info);
SINT32 AUDIO_ConnectCapturer (struct aud_capturer_info *info, AUD_DEV_INFO_T * connect_dev);
SINT32 AUDIO_DisconnectCapturer (struct aud_capturer_info *info, AUD_DEV_INFO_T * disconnect_dev);
SINT32 AUDIO_SetCaptureParam (struct aud_capturer_info *info, void *param);
SINT32 AUDIO_GetCapturedInfo (struct aud_capturer_info *info, void *param);
SINT32 AUDIO_GetCapturedFirstAuInfo (struct aud_capturer_info *info, void *param);
SINT32 AUDIO_GetCapturedData (struct aud_capturer_info *info, void *param);
SINT32 AUDIO_CapSetUpdatedWork (struct aud_capturer_info *info, struct work_struct *work);
SINT32 AUDIO_StartCapturer (struct aud_capturer_info *info);
SINT32 AUDIO_StopCapturer (struct aud_capturer_info *info);
SINT32 AUDIO_FlushCapturer (struct aud_capturer_info *info);
SINT32 AUDIO_SetCaptureVolume (struct aud_capturer_info *info, UINT32 volume);
SINT32 AUDIO_SetCaptureOutSamplingFreq (struct aud_capturer_info *info, UINT32 samplingFreq);
SINT32 AUDIO_SetCaptureGenerateLFE (struct aud_capturer_info *info, bool on_off);


#endif /* _AUDIO_DRV_CAPTURER_H_ */

