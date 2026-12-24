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

#ifndef __MODULE_CMD_AISOUND_H__
#define __MODULE_CMD_AISOUND_H__

#include "imc/adec_imc_cmd.h"

#define AISOUND_CMD_SET_INP_CH_CONFIG      ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AISOUND, 0x00), AisoundCmdSetInpChConfig)
#define AISOUND_CMD_SET_MODE               ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AISOUND, 0x01), AisoundCmdSetMode)
#define AISOUND_CMD_SET_PARAM              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AISOUND, 0x02), AisoundCmdFuncParam)
#define AISOUND_CMD_GET_PARAM              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AISOUND, 0x03), AisoundCmdFuncParam)
#define AISOUND_CMD_SET_ADDR_BASE_PARAM    ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AISOUND, 0x04), AisoundCmdSetBaseAddr)
#define AISOUND_CMD_SET_NUM_INP_CH         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AISOUND, 0x05), AisoundCmdSetNumInpCh)
#define AISOUND_CMD_SET_INP_ACMODE         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AISOUND, 0x06), AisoundCmdSetInpAcmode)
#define AISOUND_CMD_SET_MODEL              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AISOUND, 0x07), AisoundCmdSetModel)
#define AISOUND_CMD_SET_WEIGHT             ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AISOUND, 0x08), AisoundCmdSetWeight)

// debug
#define AISOUND_CMD_SET_SELECT_OUT_CH      ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AISOUND, 0xf0), AisoundCmdSetSelectOutCh)

/**
* Set mode command를 정의한 구조체.
*/
typedef struct _AisoundCmdSetMode{
    unsigned int func_mode;
} AisoundCmdSetMode;

/**
* Set parameter command를 정의한 구조체.
*/
typedef struct _AisoundCmdFuncParam{
    unsigned int func_num;                    ///< fn number
    unsigned int data_option;                ///< PARAMUPDATEMODE 0 : init_only, 1 : variables, 2 : all
} AisoundCmdFuncParam;

/**
 * Set Input Audio Coding Mode
 */
typedef struct _AisoundCmdSetInpChConfig
{
    int num_channels;
    int acmode;
} AisoundCmdSetInpChConfig;

/**
 * Set Input Audio Coding Mode
 */
typedef struct _AisoundCmdSetNumInpCh
{
    int num_channels;
} AisoundCmdSetNumInpCh;

/**
 * Set Input Audio Coding Mode
 */
typedef struct _AisoundCmdSetInpAcmode
{
    int acmode;
} AisoundCmdSetInpAcmode;

/**
 * Set Pointer of base parameters
 */
typedef struct _AisoundCmdSetBaseAddr
{
    unsigned int addr;
} AisoundCmdSetBaseAddr;

typedef struct _AisoundCmdSetSelectOutCh
{
    int ch_idx;
} AisoundCmdSetSelectOutCh;

enum AISOUND_CMD_GENERATION_FLAG
{
    AISOUND_CMD_GEN1_FLAG = 0x01,
    AISOUND_CMD_GEN2_FLAG = 0x02,
};

/**
 * Set Model
 */
typedef struct _AisoundCmdSetModel
{
    unsigned int gen_flags;
    unsigned int addr;
    unsigned int size;
} AisoundCmdSetModel;

/**
 * Set weight
 */
typedef struct _AisoundCmdSetWeight
{
    unsigned int gen_flags;
    unsigned int addr;
    unsigned int size;
} AisoundCmdSetWeight;

#endif // __MODULE_CMD_AISOUND_H__
