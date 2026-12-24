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


#ifndef __MODULE_CMD_MP3_H__
#define __MODULE_CMD_MP3_H__

#include "imc/adec_imc_cmd.h"

#define MP3_CMD_SET_PARAM       ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MP3, 0x00), Mp3CmdSetParam)

/**
* Set parameters command를 정의한 구조체.
*/
typedef struct _Mp3CmdSetParam
{
    unsigned int     drc_mode;         ///< DRC mode               : 0 = Line mode(default),  1 = RF mode
    unsigned int     isSubDec;         ///< Sub Decoding           : 0 = Main Dec, 1 = Sub Dec
    unsigned int     isADMode;         ///< AD mode                : 0 = Off(default), 1 = On (DEC0, DEC1 must set)
} Mp3CmdSetParam;

#endif // #ifndef __MODULE_CMD_MP3_H__

