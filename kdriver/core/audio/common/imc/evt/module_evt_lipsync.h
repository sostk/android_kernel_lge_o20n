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
#ifndef __MODULE_EVT_LIPSYNC_H__
#define __MODULE_EVT_LIPSYNC_H__

#include "common/adec_media_type.h"
#include "imc/adec_imc_evt.h"


#define LIPSYNC_EVT_NOPCR_BASELINE          ADEC_EVT_MOD_ID(EVT_LIPSYNC, 0x00)
#define LIPSYNC_EVT_PRESENT_END             ADEC_EVT_MOD_ID(EVT_LIPSYNC, 0x01)
#define LIPSYNC_EVT_UNDERFLOW               ADEC_EVT_MOD_ID(EVT_LIPSYNC, 0x02)
#define LIPSYNC_EVT_PRESENTINDEX            ADEC_EVT_MOD_ID(EVT_LIPSYNC, 0x03)
#define LIPSYNC_EVT_FIRST_OUTPUT            ADEC_EVT_MOD_ID(EVT_LIPSYNC, 0x04)
/**
* No PCR Base Line Event 정의한 구조체.
*/
typedef struct _LipsyncEvtNopcrBaseline
{
    unsigned int        baseST;             ///< steam time
    unsigned int        baseCT;             ///< clock time
}LipsyncEvtNopcrBaseline;

/**
* Present End Event 정의한 구조체.
*/
typedef struct _LipsyncEvtPresentEnd
{
    unsigned int        remain_ms;
}LipsyncEvtPresentEnd;

/**
* Underflow Event 정의한 구조체.
*/
typedef struct _LipsyncEvtUnderflow
{
    unsigned int        tmp;
}LipsyncEvtUnderflow;

/**
* Present Index Event 정의한 구조체.
*/
typedef struct _LipsyncEvtPresentIndex
{
    unsigned int        index;              // Presented Index
    unsigned int        timestamp;          // PTS
}LipsyncEvtPresentIndex;
/**
* First Output Event 정의한 구조체.
*/
typedef struct _LipsyncEvtFirstOutput
{
    unsigned int        pts;
}LipsyncEvtFirstOutput;

#endif //__MODULE_EVT_SPDIF_H__

