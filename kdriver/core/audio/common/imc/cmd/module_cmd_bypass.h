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

#ifndef __MODULE_CMD_BYPASS_H__
#define __MODULE_CMD_BYPASS_H__

#include "imc/adec_imc_cmd.h"

// ENUM
/**
 * BYPASS Module의 mode를 정의한 구조체.
 */
typedef enum _BYPASS_OP_MODE
{
    BYPASS_OP_BASED_BYTE,       ///< Byte 단위로 동작.
    BYPASS_OP_BASED_AU,         ///< AUI 단위로 동작.
    BYPASS_OP_BASED_ASPOSSIBLE, ///< 가능한 모든 data
}BYPASS_OP_MODE;

/**
 * Bypass module 의 protection mode 를 정의한 구조체
 */
typedef enum _BYPASS_OVER_PROTECT
{
    BYPASS_DISABLE_OVERFLOW_PROTECTION,       ///< disable overflow protection.
    BYPASS_ENABLE_OVERFLOW_PROTECTION,         ///< enable overflow protection.
}BYPASS_OVER_PROTECT;

// CMD
#define BYPASS_CMD_SET_MODE         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_BYPASS, 0x00), BypassCmdSetMode)
#define BYPASS_CMD_SET_TRANSBYTE    ADEC_CMD(ADEC_CMD_MOD_ID(CMD_BYPASS, 0x01), BypassCmdSetTransbyte)
#define BYPASS_CMD_SET_TRANSAUI     ADEC_CMD(ADEC_CMD_MOD_ID(CMD_BYPASS, 0x02), BypassCmdSetTransAui)   // For Debugging.
#define BYPASS_CMD_SET_MAX_OUTBUF   ADEC_CMD(ADEC_CMD_MOD_ID(CMD_BYPASS, 0x03), unsigned int)

/**
 * Set mode command를 정의한 구조체.
 */
typedef struct _BypassCmdSetMode
{
    // 0 - Byte Based Mode
    // 1 - AU Based Mode
    BYPASS_OP_MODE      mode;               ///< Bypass mode

    // 0 - No Overflow Protection
    // 1 - Enable Overflow Protection
    BYPASS_OVER_PROTECT over_protect;       ///< Overflow protection
}BypassCmdSetMode;

/**
 * Set mode command를 정의한 구조체.
 */
typedef struct _BypassCmdSetTransbyte
{
    unsigned int        bytes;              ///< bypass transfer bytes on 'byte based mode'
}BypassCmdSetTransbyte;

/**
 * Set AUI 전송 mode command를 정의한 구조체.
 */
typedef struct _BypassCmdSetTransAui
{
    unsigned int        trans_aui;          ///< 0 : Data, 1 : AUI
}BypassCmdSetTransAui;

#endif
