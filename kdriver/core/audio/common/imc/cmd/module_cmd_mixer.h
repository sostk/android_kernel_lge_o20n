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

#ifndef __MODULE_CMD_MIXER_H__
#define __MODULE_CMD_MIXER_H__

#include "imc/adec_imc_cmd.h"


#define MIX_CMD_ENABLE_PORT             ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MIXER, 0x00), MixCmdEnablePort)
#define MIX_CMD_SET_CONFIG              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MIXER, 0x01), MixCmdSetConfig)
#define MIX_CMD_SET_EXT                 ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MIXER, 0x02), MixCmdSetExt)
#define MIX_CMD_SET_FORMAT              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MIXER, 0x03), MixCmdSetFormat)
#define MIX_CMD_SET_GAIN                ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MIXER, 0x04), MixCmdSetGain)
#define MIX_CMD_SET_WAIT_LENGTH         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MIXER, 0x05), MixCmdSetWaitLength)
#define MIX_CMD_SET_MUTE_LENGTH         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MIXER, 0x06), MixCmdSetMuteLength)
#define MIX_CMD_SET_FADE_CFG            ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MIXER, 0x07), MixCmdSetFadeCfg)
#define MIX_CMD_SET_INIT_DELAY          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MIXER, 0x08), MixCmdSetInitDelay)
#define MIX_CMD_SET_REF_WAIT_LENGTH     ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MIXER, 0x09), MixCmdSetRefWaitLength)
#define MIX_CMD_SET_GEN_MUTE_SIGNAL     ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MIXER, 0x10), MixCmdSetGenMuteSignal)

/**
* Enable or disable the mixer port를 정의한 구조체.
*/
typedef struct _MixCmdEnablePort
{
    unsigned int        port;
    unsigned int        enable;                 ///< if 0, disable. otherwise, enable.
}MixCmdEnablePort;

/**
* Configurate mixer port를 정의한 구조체.
*/
typedef struct _MixCmdSetConfig
{
    unsigned int        port;
    unsigned int        num_of_channel;         ///< currently mono or stereo is only supported.
    unsigned int        bit_per_sample;         ///< 16 Bit, 32 Bit
    unsigned int        gain;                   ///< 1024 is 0dB
}MixCmdSetConfig;

/**
* Configurate extra mixer property를 정의한 구조체.
*/
typedef struct _MixCmdSetExt
{
    unsigned int        port;
    unsigned int        wait_length;
    unsigned int        initial_mute_length;
    unsigned int        enable_auto_fade_in;
    unsigned int        enable_auto_fade_out;
    unsigned int        fade_length_in_bit;     ///< if 9, the fade length will be 512samples
    unsigned int        init_delay_length;      ///< num of samples. if 48, the delay length is 1ms.
}MixCmdSetExt;


/**
* Partial configurable command(format)를 정의한 구조체.
*/
typedef struct _MixCmdSetFormat
{
    unsigned int        port;
    unsigned int        num_of_channel;         ///< currently mono or stereo is only supported.
    unsigned int        bit_per_sample;         ///< 16 Bit, 32 Bit
}MixCmdSetFormat;

/**
* Partial configurable command(gain)를 정의한 구조체.
*/
typedef struct _MixCmdSetGain
{
    unsigned int        port;
    unsigned int        gain;                   ///< 1024 is 0dB
}MixCmdSetGain;

/**
* Partial configurable command(wait length)를 정의한 구조체.
*/
typedef struct _MixCmdSetWaitLength
{
    unsigned int        port;
    unsigned int        wait_length;
}MixCmdSetWaitLength;

/**
* Partial configurable command(reference wait length)를 정의한 구조체.
*/
typedef struct _MixCmdSetRefWaitLength
{
    int        wait_length;
}MixCmdSetRefWaitLength;

/**
* Partial configurable command(mute length)를 정의한 구조체.
*/
typedef struct _MixCmdSetMuteLength
{
    unsigned int        port;
    unsigned int        mute_length;
}MixCmdSetMuteLength;

/**
* Partial configurable command(fade in/out config)를 정의한 구조체.
*/
typedef struct _MixCmdSetFadeCfg
{
    unsigned int        port;
    unsigned int        enable_auto_fade_in;
    unsigned int        enable_auto_fade_out;
    unsigned int        fade_length_in_bit;
}MixCmdSetFadeCfg;

/**
* Partial configurable command(initial delay)를 정의한 구조체.
*/
typedef struct _MixCmdSetInitDelay
{
    unsigned int        port;
    unsigned int        init_delay_length;
}MixCmdSetInitDelay;

/**
* 모든 입력이 없는 경우 Mute data를 Generate 할지 처리를 보류할지를 지정하기 위한 구조체.
*/
typedef struct _MixCmdSetGenMuteSignal {
    unsigned int enable_mute_signal_generation;
}MixCmdSetGenMuteSignal;
#endif
