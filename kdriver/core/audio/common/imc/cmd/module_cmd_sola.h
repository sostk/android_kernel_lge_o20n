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

#ifndef __MODULE_CMD_SOLA_H__
#define __MODULE_CMD_SOLA_H__

#include "imc/adec_imc_cmd.h"

#define SOLA_CMD_SET_RATE                   ADEC_CMD(ADEC_CMD_MOD_ID(CMD_SOLA, 0x00), SolaCmdSetRate)
#define SOLA_CMD_SET_NUMBER_OF_CHANNEL      ADEC_CMD(ADEC_CMD_MOD_ID(CMD_SOLA, 0x01), SolaCmdSetNumChannel)


// If is a cmd for fine speed rate from ctrlsrc. It is called internally. (WSOLA_CMD_SET_FINE_SPEED_RATE)
#define WSOLA_CMD_SET_FINE_SPEED_RATE        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_SOLA, 0x010), WsolaCmdSetFineSpeedRate)
#define WSOLA_CMD_SET_RTS_SPEED_RATE         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_SOLA, 0x011), WsolaCmdSetRtsSpeedRate)


/**
* Set rate command를 정의한 구조체.
*/
typedef struct _SolaCmdSetRate
{
    unsigned int InSample;
    unsigned int OutSample;
}SolaCmdSetRate;

typedef struct _SolaCmdSetNumChannel
{
    unsigned int numChannel;        ///< the number of channel
} SolaCmdSetNumChannel;


typedef struct _WsolaCmdSetFineSpeedRate
{
    unsigned int originalFs;
    unsigned int targetFs;
}WsolaCmdSetFineSpeedRate;

typedef struct _WsolaCmdSetRtsSpeedRate
{
    unsigned int inFs;
    unsigned int outFs;
}WsolaCmdSetRtsSpeedRate;

#endif
