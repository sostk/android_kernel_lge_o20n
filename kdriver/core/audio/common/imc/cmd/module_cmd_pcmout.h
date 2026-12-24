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

#ifndef __MODULE_CMD_PCMOUT_H__
#define __MODULE_CMD_PCMOUT_H__

#include "imc/adec_imc_cmd.h"


#define PCMOUT_CMD_SET_SPKCH                ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMOUT, 0x00), PcmoutCmdSetSpkch)
#define PCMOUT_CMD_SET_TEST_DBG             ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMOUT, 0x01), PcmoutCmdSetTestDbg)
#define PCMOUT_CMD_GET_MASTERSYSTEMDELAY    ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMOUT, 0x02), PcmoutCmdGetMasterSD)
#define PCMOUT_CMD_SET_SPKFS                ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMOUT, 0x03), PcmoutCmdSetSpkfs)

/**
* Set speaker channel command를 정의한 구조체.
*/
typedef struct _PcmoutCmdSetSpkch
{
    unsigned int channel;           ///< 2, 4
}PcmoutCmdSetSpkch;

/**
* Set test debug command를 정의한 구조체.
*/
typedef struct _PcmoutCmdSetTestDbg
{
    unsigned int index;             ///< 0 : original, 1: 200ms tic 2: pcmout print
}PcmoutCmdSetTestDbg;

/**
* Set master SD command를 정의한 구조체.
*/
typedef struct _PcmoutCmdGetMasterSD
{
    unsigned int module_id;         ///< The module ID
}PcmoutCmdGetMasterSD;

/**
* Set speaker Fs command를 정의한 구조체.
*/
typedef struct _PcmoutCmdSetSpkfs
{
    unsigned int fs;            ///< 48000, 96000
}PcmoutCmdSetSpkfs;

#endif // #ifndef __MODULE_CMD_SPDIF_H__

