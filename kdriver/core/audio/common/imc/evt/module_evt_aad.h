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


/**
 *  @file module_evt_aad.h
 *
 *
 *  @author     Park, Chong Gun (jake.park@leg.com)
 *  @version    0.0.1
 *  @date       2013-09-03
 *  @note
 *  @see        http://www.lge.com
 *  @addtogroup ADEC
 *  @{
 */

/******************************************************************************
  Header File Guarder
 ******************************************************************************/
#ifndef __MODULE_EVT_AAD_H__
#define __MODULE_EVT_AAD_H__

#include "imc/adec_imc_evt.h"


#define AAD_EVT_DONE_BAND_SEARCH          ADEC_EVT_MOD_ID(EVT_AAD, 0x00)

/**
* System Select의 종류를 정의한 enum.
*/
typedef enum _AAD_SYSTEM_SELECT
{
    AAD_SYSTEM_BG_A2        = 0x0,
    AAD_SYSTEM_BG_FMM_NICAM = 0x1,
    AAD_SYSTEM_L_AMM_NICAM  = 0x2,
    AAD_SYSTEM_I_FMM_NICAM  = 0x3,
    AAD_SYSTEM_DK1_FMS      = 0x4,
    AAD_SYSTEM_DK2_FMS      = 0x5,
    AAD_SYSTEM_DK3_FMS      = 0x6,
    AAD_SYSTEM_DK_FMM_NICAM = 0x7,
    AAD_SYSTEM_MN_A2        = 0x8,
    AAD_SYSTEM_MN_BTSC      = 0xA,
    AAD_SYSTEM_UNKNOWN      = 0xF,
} AAD_SYSTEM_SELECT;


/**
* Band Detection Event 처리를 위한 구조체.
*/
typedef struct _AadEvtResultSystem
{
    unsigned int    system ;        ///< 0x0 : BG A2, 0x1 : BG FM-Mono/NICAM, 0x2 : L FM-Mono/NICAM, 0x3 : I FM-Mono/NICAM
                                    ///< 0x4 : DK1 FM-Stereo, 0x5 : DK2 FM-Stereo, 0x6 : DK3 FM-Stereo, 0x7 : DK  FM-Mono/NICAM
                                    ///< 0x8 : MN A2, 0xA : MN BTSC, 0xF : Unknown System
}AadEvtResultSystem;

#endif // #ifndef __MODULE_EVT_AAD_H__
/** @} */

