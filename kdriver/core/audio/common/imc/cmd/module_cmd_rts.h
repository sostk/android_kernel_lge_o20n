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

#ifndef __MODULE_CMD_RTS_H__
#define __MODULE_CMD_RTS_H__

#include "imc/adec_imc_cmd.h"
#include "module/adec_module_list.h"


#define RTS_CMD_SET_THRESHOLD                   ADEC_CMD(ADEC_CMD_MOD_ID(CMD_RTS, 0x00), RtsCmdSetThreashold)
#define RTS_CMD_SET_SRC_MODULE                  ADEC_CMD(ADEC_CMD_MOD_ID(CMD_RTS, 0x01), RtsCmdSetSrcModule)
#define RTS_CMD_SET_OUT_FREQ                    ADEC_CMD(ADEC_CMD_MOD_ID(CMD_RTS, 0x02), RtsCmdSetOutFreq)
#define RTS_CMD_SET_PORT_MULTPLIER              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_RTS, 0x03), RtsCmdSetPortMultiplier)

#define RTS_CMD_SET_OPERATION_MODE              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_RTS, 0x10), RtsCmdSetOperationMode)
#define RTS_CMD_SET_SKIPPING_CONFIG             ADEC_CMD(ADEC_CMD_MOD_ID(CMD_RTS, 0x11), RtsCmdSetSkippingConfig)
#define RTS_CMD_SET_PRIORITY                    ADEC_CMD(ADEC_CMD_MOD_ID(CMD_RTS, 0x12), RtsCmdSetPriority)

#define RTS_CMD_SET_BUFFERING_LEVEL             ADEC_CMD(ADEC_CMD_MOD_ID(CMD_RTS, 0x13), RtsCmdSetBufferingLevel)

/**
* Set threshold command를 정의한 구조체.
*/
typedef struct _RtsCmdSetThreshold
{
    unsigned int        upper_th;
    unsigned int        lower_th;
    unsigned int        recover_upper;
    unsigned int        recover_lower;
}RtsCmdSetThreashold;


/**
* Set src module command를 정의한 구조체.
*/
typedef struct _RtsCmdSetSrcModule
{
    unsigned int        src_module_id;
}RtsCmdSetSrcModule;


/**
* Set output frequency command를 정의한 구조체.
*/
typedef struct _RtsCmdSetOutFreq
{
    unsigned int        fast_freq;      ///< Default 47750    (192/191)
    unsigned int        normal_freq;    ///< Default 48000
    unsigned int        slow_freq;      ///< Default 48250    (192/193)
}RtsCmdSetOutFreq;

// fast freq < normal freq < slow freq


/**
* Set port rational multiplier command를 정의한 구조체.
*/
typedef struct _RtsCmdSetPortMultiplier
{
    unsigned int        ref_port;
    unsigned int        numerator;
    unsigned int        denominator;
}RtsCmdSetPortMultiplier;

// Optional command to estimate the buffering time more exactly.
// [estimated buf time] = [buf size] * [numerator] / [denominator];
// ex1) the input source is 16bit mono 24khz pcm
// numerator = 2 * 2 * 48, denominator = 24  => num = 8, denom = 1
// ex2) the input soruce is 44.1khz 32bit stereo pcm
// numerator = 48, denominator = 44.1 => num = 160, denom = 147


/**
* Set operation mode command를 정의한 구조체.
*/
typedef struct _RtsCmdSetOperationMode
{
    unsigned int        op_mode;
    // op_mode : 0 => Continuous mode (Control SRC). Default.
    // op_mode : 1 => Skipping mode (Flush Buffers).
    // op_mode : 2 => Hybrid mode
}RtsCmdSetOperationMode;


/**
* Set operation mode command를 정의한 구조체.
*/
typedef struct _RtsCmdSetSkippingConfig
{
    unsigned int        skipping_threshold;
    unsigned int        skipping_recovery;
    ADEC_MODULE_ID      mixer_module_id;        ///< Currently not used. Reserved for preventing pop-up noise.
    int                 mixer_port;             ///< Currently not used. Reserved for preventing pop-up noise.
}RtsCmdSetSkippingConfig;


/**
* Set buffering level command를 정의한 구조체.
*/
typedef struct _RtsCmdSetBufferingLevel
{
    unsigned int        buffering_level;
}RtsCmdSetBufferingLevel;


/**
* Set priority를 정의한 구조체.
*/
typedef struct _RtsCmdSetPriority
{
    unsigned int        priority;
}RtsCmdSetPriority;


#endif
