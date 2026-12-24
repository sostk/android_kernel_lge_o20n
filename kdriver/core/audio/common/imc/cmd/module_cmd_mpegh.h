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


#ifndef __MODULE_CMD_MPEGH_H__
#define __MODULE_CMD_MPEGH_H__

#include "imc/adec_imc_cmd.h"

#define MPEGH_CMD_SET_UI       			ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MPEGH, 0x00), MpeghCmdSetUIParam)	//3100 0008
#define MPEGH_CMD_GET_UI       			ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MPEGH, 0x01), MpeghCmdGetUIParam)	//3101 0008

#ifdef MPEG_H_VERIFICATION
#define MPEGH_CMD_SET_TARGET_LAYOUT		ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MPEGH, 0x02), MpeghCmdSetTargetLayout)	//3102 0004
#endif //MPEG_H_VERIFICATION

/**
* Set parameters command를 정의한 구조체.
*/
typedef struct _MpeghCmdSetUIParam
{
    unsigned int        pxml;
    int 		        xmlsize;
} MpeghCmdSetUIParam;

typedef struct _MpeghCmdGetUIParam
{
    unsigned int        pxml;
    int					xmlsize;
    int					xmlmaxsize;
} MpeghCmdGetUIParam;

#ifdef MPEG_H_VERIFICATION
typedef struct	_MpeghCmdSetTargetLayout
{
	int targetLayout;

} MpeghCmdSetTargetLayout;
#endif //MPEG_H_VERIFICATION

#endif // #ifndef __MODULE_CMD_MPEGH_H__

