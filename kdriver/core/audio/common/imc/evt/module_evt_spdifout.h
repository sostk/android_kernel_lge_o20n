/*
 * Copyright (c) 2017 by SIC Lab. LG Electronics Inc.
 *
 * This program or software including the accompanying associated documentation
 * (“Software”) is the proprietary software of LG Electronics Inc. and or its
 * licensors, and may only be used, duplicated, modified or distributed pursuant
 * to the terms and conditions of a separate written license agreement between you
 * and LG Electronics Inc. (“Authorized License”). Except as set forth in an
 * Authorized License, LG Electronics Inc. grants no license (express or implied),
 * rights to use, or waiver of any kind with respect to the Software, and LG
 * Electronics Inc. expressly reserves all rights in and to the Software and all
 * intellectual property therein. If you have no Authorized License, then you have
 * no rights to use the Software in any ways, and should immediately notify LG
 * Electronics Inc. and discontinue all use of the Software.
 *
 * Alternatively, this file may be used under the terms of the GNU
 * General Public License version 2.0 as published by the Free Software
 * Foundation and appearing in the file LICENSE.GPL included in the
 * packaging of this file.  Please review the following information to
 * ensure the GNU General Public License version 2.0 requirements will be
 * met: https://www.gnu.org/licenses/old-licenses/gpl-2.0.html
 */




/******************************************************************************
  Header File Guarder
 ******************************************************************************/
#ifndef __MODULE_EVT_SPDIF_H__
#define __MODULE_EVT_SPDIF_H__

#include "common/adec_media_type.h"
#include "imc/adec_imc_evt.h"


#define SPDIF_EVT_GET_FMT_FOR_SOUNDBAR      ADEC_EVT_MOD_ID(EVT_SPDIF_OUT, 0x00)
#define SPDIF_EVT_SYSTEM_DELAY              ADEC_EVT_MOD_ID(EVT_SPDIF_OUT, 0x01)

/**
* Get Format For SoundBar Event 정의한 구조체.
*/
typedef struct _SpdifEvtGetFmtForSoundbar
{
    unsigned int        id;                 //24bit
    unsigned int        data;               //16bit
    unsigned int        reserved;           //24bit
    unsigned int        checksum;           //8bit
}SpdifEvtGetFmtForSoundbar;

/**
* Spdif Master System Delay를 정의한 구조체.
*/
typedef struct _SpdifEvtMasterSystemDelay
{
   unsigned int         master_system_delay;
}SpdifEvtMasterSystemDelay;


#endif //__MODULE_EVT_SPDIF_H__

