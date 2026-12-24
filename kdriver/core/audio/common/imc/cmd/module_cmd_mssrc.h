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


#ifndef __MODULE_CMD_MSSRC_H__
#define __MODULE_CMD_MSSRC_H__

#include "imc/adec_imc_cmd.h"

#define MSSRC_CMD_SET_PARAM         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSSRC, 0x01), MsSrcCmdSetParam)
#define MSSRC_CMD_SET_DEC_CORE      ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSSRC, 0x02), MsSrcCmdSetDecCoreType)
#define MSSRC_CMD_SELECT_CH_MODE    ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSSRC, 0x03), MsSrcCmdSelectCHMode)

/**
 * Set MS SRC의 parameter를 정의한 구조체.
 */
typedef struct _MsSrcCmdSetParam
{
    unsigned int    sampling_rate;      ///< Sampling Rate
    unsigned int    channel;            ///< Number of channel
}MsSrcCmdSetParam;

/**
 * Set Decoder Core type
 */
typedef struct _MsSrcCmdSetDecCoreType
{
    unsigned int    dec_core_type;      ///< decoder core type: 1=ARM, 2=DSP0, 3=DSP1
}MsSrcCmdSetDecCoreType;

/**
 * Select channl mode
 */
typedef struct _MsSrcCmdSelectCHMode
{
    unsigned int    channel_mode;       ///< 0 : Not selected, 1 : Downmix channel, 2 : Multi channel
}MsSrcCmdSelectCHMode;

#endif // #ifndef __MODULE_CMD_MSSRC_H__

