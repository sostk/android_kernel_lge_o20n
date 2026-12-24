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
 *  @file module_evt_tp.h
 *
 *
 *  @author     Jung, Kyung Soon (kyungsoon.jung@leg.com)
 *  @version    0.0.1
 *  @date       2012-07-20
 *  @note
 *  @see        http://www.lge.com
 *  @addtogroup ADEC
 *  @{
 */


/******************************************************************************
  Header File Guarder
 ******************************************************************************/
#ifndef __MODULE_EVT_TP_H__
#define __MODULE_EVT_TP_H__

#include "common/adec_media_type.h"
#include "imc/adec_imc_evt.h"


#define TP_EVT_PDEC_ERROR       ADEC_EVT_MOD_ID(EVT_TP, 0x00)
#define TP_EVT_PCR_ERROR        ADEC_EVT_MOD_ID(EVT_TP, 0x01)
#define TP_EVT_ES_EXIST_INFO    ADEC_EVT_MOD_ID(EVT_TP, 0x02)


/**
* PDEC error Event를 정의한 구조체.
*/
typedef struct _TpEvtPdecErrorParam
{
    unsigned int        media_type;         ///< ADEC_MEDIA_TYPE
    unsigned int        error_type;         ///< 0 : non-fatal, 1 : fatal error
}TpEvtPdecErrorParam;

/**
* PCR error Event를 정의한 구조체.
*/
typedef struct _TpEvtPcrErrorParam
{
    unsigned int        pcr_error;          ///< 0 : normal, 1 : free run
}TpEvtPcrErrorParam;

/**
* ES exist Event를 정의한 구조체.
*/
typedef struct _TpEvtESExistInfoParam
{
    unsigned int        es_exist;
}TpEvtESExistInfoParam;


#endif // #ifndef __MODULE_EVT_TP_H__
/** @} */

