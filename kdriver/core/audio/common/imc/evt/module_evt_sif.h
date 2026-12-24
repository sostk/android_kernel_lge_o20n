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
 *  @file module_evt_sif.h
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
#ifndef __MODULE_EVT_SIF_H__
#define __MODULE_EVT_SIF_H__

#include "common/adec_media_type.h"
#include "imc/adec_imc_evt.h"


/* HISTORY :: Unstable SIF Sampling Rate Detection Event 처리 코드 추가. 2013.09.03. */
#define SIF_EVT_UNSTABLE_FREQ_IN_SIF      ADEC_EVT_MOD_ID(EVT_SIF, 0x00)
#define SIF_EVT_INPUT_DATA_ERROR          ADEC_EVT_MOD_ID(EVT_SIF, 0x01)


/**
  * Unstable SIF Sampling Rate Detection Event 처리를 위한 구조체.
  */
typedef struct _SifEvtUnstableFreq
{
    unsigned int    frequency;      /**< SIF Sampling Rate */
}SifEvtUnstableFreq;

/**
  * Input Data Error Detection Event 처리를 위한 구조체.
  */
typedef struct _SifEvtInputError
{
    unsigned int    error;          /**< SIF Input Data Error */
                                    /**< 0 : Normal, 1 : 0x7FFF, 2 : 0x8000 */
}SifEvtInputError;


#endif // #ifndef __MODULE_EVT_SIF_H__
/** @} */

