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

#ifndef __MODULE_CMD_TP_H__
#define __MODULE_CMD_TP_H__

#include "imc/adec_imc_cmd.h"

#define TP_CMD_SET_PARAM        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_TP, 0x00), TpCmdSetParam)
#define TP_CMD_DATA_DROP        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_TP, 0x01), TpCmdDataDrop)



/**
  * TP Module Parameter 구조체.
  * codec_type : PES decoder codec type
  *                    - ADEC_MEDIA_MS10_DDC = 2,
  *                    - ADEC_MEDIA_MS10_DDT = 3,
  *                    - ADEC_MEDIA_DRA      = 4,
  *                    - ADEC_MEDIA_MP3      = 5,
  * interval : TP Timer Interval
  *              - Normal : 0x2000 (default)
  *              - MHEG : 0x200
  * interrupt_type : TP Interrupt Processing Type
  *                      - INT_TYPE_TP =  1 : TP Interrupt
  *                      - INT_TYPE_TIMER = 2 : Timer Interrupt (Default)
  */
typedef struct _TpCmdSetParam
{
    unsigned int codec_type;                ///< PES decoder codec type
    unsigned int interrupt_type;            ///< TP Interrupt Type
    unsigned int interval;                  ///< TP Timer Interval
} TpCmdSetParam;

typedef struct _TpCmdDataDrop
{
    bool drop;
} TpCmdDataDrop;

#endif // #ifndef __MODULE_CMD_TP_H__

