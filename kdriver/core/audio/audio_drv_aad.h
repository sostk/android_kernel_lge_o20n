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



/** @file audio_drv_aad.h
 *
 *  driver interface header for audio device. ( used only within kdriver )
 *  audio device will teach you how to make device driver with new platform.
 *
 *  @author wonchang.shin (wonchang.shin@lge.com)
 *  @version    0.1
 *  @date       2015.12.17
 *
 *  @addtogroup lg1150_audio
 *  @{
 */

#ifndef _AUDIO_DRV_AAD_H_
#define _AUDIO_DRV_AAD_H_

#include "aad_kapi.h"
#include "audio_kapi_aad.h"

#include "audio_drv_manager.h"

#define SIF_AAD_ATSC_A2_ALL_MASK    (LX_AAD_ATSC_SELECT | LX_AAD_KOREA_A2_SELECT)
#define SIF_AAD_BTSC_ALL_MASK       (LX_AAD_BTSC_SELECT | LX_AAD_BTSC_BR_SELECT | LX_AAD_BTSC_US_SELECT)

/**
 * SIF AUDIO Device Information.
 */
typedef struct
{
    LX_AUD_DEV_T                allocDev;
    BOOLEAN                     connected;

    LX_AAD_SIF_SOUNDSYSTEM_T    detectsoundsystem;
    LX_AAD_SIF_SOUNDSYSTEM_T    detectedsoundsystem;
    SINT32                      band_strength;

    LX_AAD_COUNTRY_EXT_TYPE_T   countryext;
    LX_AAD_SIF_SOUNDSYSTEM_T    soundsystem;

    LX_AAD_SIF_STANDARD_T       setsoundstandard;
    LX_AAD_SIF_STANDARD_T       getsoundstandard;

    LX_ATV_AUDIO_MODE_GET_T     getaudiomode;
    LX_ATV_AUDIO_MODE_SET_T     setaudiomode;

    SINT32                      sifstatus;

    SINT32                      hdevlevel;
    SINT32                      a2thdlevel;

    struct aud_dev_info         *alloc_dev;
} SIF_DEVICE_T;

/**
 * Analog Audio Decoder Information.
 */
typedef struct
{
    UINT32                          ui32AllocDev;
    AUD_STATUS_T                    status;
    UINT32                          bClosed;
    UINT32                          bResetting;

    UINT32                          ui32DetectedSystem;
    UINT32                          bSetNicamSystem;

    struct aud_dev_info             *alloc_dev;
} AUD_AAD_INFO_T;

SINT32  KDRV_AUDIO_OpenAad(struct inode *inode, struct file *filp);
SINT32  KDRV_AUDIO_CloseAad(struct inode *inode, struct file *filp);
long    KDRV_AUDIO_IoctlAad(struct file *filp, unsigned int cmd, unsigned long arg);
#ifdef CONFIG_COMPAT
long    KDRV_AUDIO_CompatIoctlAad(struct file *filp, unsigned int cmd, unsigned long arg);
#endif

void KDRV_AUDIO_ResetAad(void);
void KDRV_AUDIO_ResetAadParam(void);
void KDRV_AUDIO_RestartAad(void);

#endif /* _AUDIO_DRV_AAD_H_ */

