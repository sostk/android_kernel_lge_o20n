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

#ifndef __MODULE_CMD_INPUTCTRL_H__
#define __MODULE_CMD_INPUTCTRL_H__

#include "imc/adec_imc_cmd.h"

#define INPUTCTRL_CMD_SET_DELAY             ADEC_CMD(ADEC_CMD_MOD_ID(CMD_INPUT_CTRL, 0x01), InputctrlCmdSetDelay)
#define INPUTCTRL_CMD_SET_GAIN              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_INPUT_CTRL, 0x02), InputctrlCmdSetGain)
#define INPUTCTRL_CMD_SET_MUTE              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_INPUT_CTRL, 0x03), InputctrlCmdSetMute)
#define INPUTCTRL_CMD_SET_CH_GAIN           ADEC_CMD(ADEC_CMD_MOD_ID(CMD_INPUT_CTRL, 0x04), InputctrlCmdSetChGain)
#define INPUTCTRL_CMD_DISCARD_FRAME_COUNT   ADEC_CMD(ADEC_CMD_MOD_ID(CMD_INPUT_CTRL, 0x05), InputctrlCmdDiscardFrameCount)

#define INPUTCTRL_CMD_GET_SYSTEMDELAY       ADEC_CMD_SIMP(ADEC_CMD_MOD_ID(CMD_INPUT_CTRL, 0x10))
#define INPUTCTRL_CMD_SET_GAIN_WITH_TYPE    ADEC_CMD(ADEC_CMD_MOD_ID(CMD_INPUT_CTRL, 0x11), InputctrlCmdSetGainWithType)

#define INPUTCTRL_CMD_SET_BYPASS            ADEC_CMD(ADEC_CMD_MOD_ID(CMD_INPUT_CTRL, 0x12), InputctrlCmdSetBypass)
#define INPUTCTRL_CMD_SET_AUTOTEST          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_INPUT_CTRL, 0x99), InputctrlCmdSetAutoTest)

/**
 * Set delay를 정의한 구조체.
 */
typedef struct _InputctrlCmdSetDelay{
    unsigned int delay;
}InputctrlCmdSetDelay;

/**
 * Set gain를 정의한 구조체.
 */
typedef struct _InputctrlCmdSetGain{
    unsigned int Gain;
    unsigned int GainEnable;
}InputctrlCmdSetGain;


/**
 * Set gain를 정의한 구조체.
 */
typedef struct _InputctrlCmdSetGainWithType{
    unsigned int LeftGain;
    unsigned int RightGain;
    unsigned int GainEnable;
    unsigned int FadeEnable;
    unsigned int Type;              // 0: Linear, 1: InCubic, 2: OutCubic
    unsigned int  FadeTime_In_ms;
}InputctrlCmdSetGainWithType;

/**
 * Set lip-sync mute를 정의한 구조체.
 */
typedef struct _InputctrlCmdSetMute{
    unsigned int Mute;                  ///< 0 is mute off, 1 is mute on
}InputctrlCmdSetMute;

/**
 * Set lip-sync channel별 gain를 정의한 구조체.
 */
typedef struct _InputctrlCmdSetChGain{
    unsigned int LeftGain;
    unsigned int RightGain;
}InputctrlCmdSetChGain;

/**
 * Set bypass mode를 정의한 구조체.
 */
typedef struct _InputctrlCmdSetBypass
{
    unsigned int bypass_mode;           ///< 0 : off, 1 : on.
}InputctrlCmdSetBypass;

/**
 * Discard Frame count를 정의한 구조체.
 */
typedef struct _InputctrlCmdDiscardFrameCount
{
    int discard_count;                  ///< count 1 : 256 samples
}InputctrlCmdDiscardFrameCount;

typedef struct _InputctrlCmdSetAutoTest
{
    unsigned int test_mode;             ///< 0 : PCM, 1 : DC Value(0x1FFFFFFF)
}InputctrlCmdSetAutoTest;

#endif
