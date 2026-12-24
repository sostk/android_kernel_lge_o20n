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

#ifndef __MODULE_CMD_CTRLSRC_H__
#define __MODULE_CMD_CTRLSRC_H__

#include "imc/adec_imc_cmd.h"

#define CTRLSRC_CMD_SET_SRC_MODULE          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_CTRL_SRC, 0x00), CtrlsrcCmdSetSrcModule)
#define CTRLSRC_CMD_SET_INTINFO             ADEC_CMD(ADEC_CMD_MOD_ID(CMD_CTRL_SRC, 0x01), CtrlsrcCmdSetIntInfo)
#define CTRLSRC_CMD_SET_SRCRUNNINGMODE      ADEC_CMD(ADEC_CMD_MOD_ID(CMD_CTRL_SRC, 0x02), CtrlsrcCmdSetSrcrunningmode)

/**
 * Set src module to control command를 정의한 구조체.
 */
typedef struct _CtrlsrcCmdSetSrcModule
{
    unsigned int        src_module_id;
}CtrlsrcCmdSetSrcModule;

/*typedef enum _INTCHECK_INDEX
{
    INTCHECK_INDEX_NOTDEF,
    INTCHECK_INDEX_PCM,
    INTCHECK_INDEX_PCMSUB,
    INTCHECK_INDEX_SPDIF,
    INTCHECK_INDEX_HWSRCI,
    INTCHECK_INDEX_HWSRCO,
    INTCHECK_INDEX_HDMI0IN,
    INTCHECK_INDEX_HDMI1IN,
    INTCHECK_INDEX_ADCIN,
    INTCHECK_INDEX_AADIN,
    INTCHECK_INDEX_FS23,
    INTCHECK_INDEX_FS24,
    INTCHECK_INDEX_MAX,
}INTCHECK_INDEX;
*/

/**
 * Set interrupt infomation command를 정의한 구조체.
 */
typedef struct _CtrlsrcCmdSetIntInfo
{
    unsigned int RefInt;
    unsigned int RefIntFs;
    unsigned int TarInt;
    unsigned int TarIntFs;
}CtrlsrcCmdSetIntInfo;

/**
 * Set src running mode command를 정의한 구조체.
 */
typedef struct _CtrlsrcCmdSetSrcrunningmode
{
    unsigned int    src_running_mode;       ///< 0 is default, 1 is fastmode ;
}CtrlsrcCmdSetSrcrunningmode;


#endif
