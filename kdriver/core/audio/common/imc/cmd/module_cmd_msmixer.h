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


#ifndef __MODULE_CMD_MSMIXER_H__
#define __MODULE_CMD_MSMIXER_H__

#include "imc/adec_imc_cmd.h"

#define MSMIXER_CMD_01  0x1
#define MSMIXER_CMD_02  0x2
#define MSMIXER_CMD_03  0x3
#define MSMIXER_CMD_04  0x4
#define MSMIXER_CMD_05  0x5
#define MSMIXER_CMD_06  0x6
#define MSMIXER_CMD_07  0x7
#define MSMIXER_CMD_08  0x8
#define MSMIXER_CMD_09  0x9
#define MSMIXER_CMD_10  0x10
#define MSMIXER_CMD_11  0x11
#define MSMIXER_CMD_12  0x12
#define MSMIXER_CMD_13  0x13
#define MSMIXER_CMD_14  0x14

#define MSMIX_CMD_SET_CONFIG                ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER, MSMIXER_CMD_01), MSMixCmdSetConfig)
#define MSMIX_CMD_SET_ENABLE                ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER, MSMIXER_CMD_02), MSMixCmdSetEnable)
#define MSMIX_CMD_SET_VOLUME                ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER, MSMIXER_CMD_03), MSMixCmdSetVolume)
#define MSMIX_CMD_SET_ACMOD                 ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER, MSMIXER_CMD_04), MSMixCmdSetAcmod)
#define MSMIX_CMD_SET_FADEINOUT             ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER, MSMIXER_CMD_05), MSMixCmdFader)
#define MSMIX_CMD_GET_FADEINOUT_STATUS      ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER, MSMIXER_CMD_06), MSMixCmdFadeInOutStatus)
#define MSMIX_CMD_SET_DDP_METADATA          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER, MSMIXER_CMD_07), MSMixCmdDdpMetadata)
#define MSMIX_CMD_SET_PES_METADATA          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER, MSMIXER_CMD_08), MSMixCmdPesMetadata)
#define MSMIX_CMD_SET_MIXING_TYPE           ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER, MSMIXER_CMD_09), MSMixCmdSetMixingType)
#define MSMIX_CMD_SET_MIXING_MODE           ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER, MSMIXER_CMD_10), MSMixCmdSetMixingMode)
#define MSMIX_CMD_SET_LFE_ENABLE            ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER, MSMIXER_CMD_11), MSMixCmdSetLfeEnable)
#define MSMIX_CMD_SET_LIMITER_ENABLE        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER, MSMIXER_CMD_12), MSMixCmdSetLimiterEnable)
#define MSMIX_CMD_SET_GEN_MUTE_SIGNAL       ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER, MSMIXER_CMD_13), MSMixCmdSetGenMuteSignal)
#define MSMIX_CMD_SET_PAUSE                 ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER, MSMIXER_CMD_14), MSMixCmdSetPause)


// MS12 IC Certification
#define MSMIXER_CMD_ICCERTI_80  0x80
#define MSMIXER_CMD_ICCERTI_81  0x81
#define MSMIXER_CMD_ICCERTI_82  0x82
#define MSMIXER_CMD_ICCERTI_83  0x83
#define MSMIXER_CMD_ICCERTI_84  0x84
#define MSMIXER_CMD_ICCERTI_87  0x87
#define MSMIXER_CMD_ICCERTI_8a  0x8a
#define MSMIXER_CMD_ICCERTI_8d  0x8d
#define MSMIXER_CMD_ICCERTI_8e  0x8e
#define MSMIXER_CMD_ICCERTI_90  0x90
#define MSMIXER_CMD_ICCERTI_91  0x91
#define MSMIXER_CMD_ICCERTI_92  0x92
#define MSMIXER_CMD_ICCERTI_93  0x93
#define MSMIXER_CMD_ICCERTI_94  0x94
#define MSMIXER_CMD_ICCERTI_95  0x95


#define MSMIX_CMD_SET_APP_SOUND_INPUT_CH_CONFIG         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER , MSMIXER_CMD_ICCERTI_80), MSMixCmdSetAppSoundInputChConfig)
#define MSMIX_CMD_SET_SYS_SOUND_INPUT_CH_CONFIG         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER , MSMIXER_CMD_ICCERTI_81), MSMixCmdSetSysSoundInputChConfig)
#define MSMIX_CMD_SET_LFE_PRESENT_APP_INPUT             ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER , MSMIXER_CMD_ICCERTI_82), MSMixCmdSetLFEPresentAppInput)
#define MSMIX_CMD_SET_LFE_PRESENT_SYS_INPUT             ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER , MSMIXER_CMD_ICCERTI_83), MSMixCmdSetLFEPresentSysInput)
#define MSMIX_CMD_SET_MIXER_GAIN_FOR_APP                ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER , MSMIXER_CMD_ICCERTI_84), MSMixCmdFaderData)
#define MSMIX_CMD_SET_MIXER_GAIN_FOR_PRIMARY_IN         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER , MSMIXER_CMD_ICCERTI_87), MSMixCmdFaderData)
#define MSMIX_CMD_SET_MIXER_GAIN_FOR_SYS                ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER , MSMIXER_CMD_ICCERTI_8a), MSMixCmdFaderData)
#define MSMIX_CMD_SET_ASSOCIATED_AUDIO_MIXING           ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER , MSMIXER_CMD_ICCERTI_8d), MSMixCmdSetAssociatedAudioMixing)
#define MSMIX_CMD_SYS_APP_AUDIO_MIXING                  ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER , MSMIXER_CMD_ICCERTI_8e), MSMixCmdSysAppAudioMixing)
#define MSMIX_CMD_MAIN1_MIX_GAIN                        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER , MSMIXER_CMD_ICCERTI_90), MSMixCmdFaderData)
#define MSMIX_CMD_MIXING_BALANCE                        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER , MSMIXER_CMD_ICCERTI_91), MSMixCmdSetMixingBalance)
#define MSMIX_CMD_MAIN2_MIX_GAIN                        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER , MSMIXER_CMD_ICCERTI_92), MSMixCmdFaderData)
#define MSMIX_CMD_SET_UI_SOUND_INPUT_CH_CONFIG          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER , MSMIXER_CMD_ICCERTI_93), MSMixCmdSetUISoundInputChConfig)
#define MSMIX_CMD_SET_LFE_PRESENT_UI_INPUT              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER , MSMIXER_CMD_ICCERTI_94), MSMixCmdSetLFEPresentUIInput)
#define MSMIX_CMD_UI_MIX_GAIN                           ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MSMIXER , MSMIXER_CMD_ICCERTI_95), MSMixCmdFaderData)

/**
 * Port를 정의한 Enumeration.
 */
typedef enum _MSMIXER_PORT
{
    MSMIXER_PORT_MAIN = 0,                      ///< Port 0
    MSMIXER_PORT_ASSO,                          ///< Port 1
    MSMIXER_PORT_SYS,                           ///< Port 2
    MSMIXER_PORT_MAX,
} MSMIXER_PORT;


/**
 * Configurate mixer port를 정의한 구조체.
 */
typedef struct _MSMixCmdSetConfig
{
    unsigned int        port;                   ///< Number of port
    unsigned int        enable;                 ///< 0 : Disable, 1 : Enable
    unsigned int        sampling_frequency;     ///< Sampling Frequency
    unsigned int        num_of_channel;         ///< currently mono or stereo is only supported.
    unsigned int        bit_per_sample;         ///< 16 Bit, 32 Bit
    unsigned int        acmod;                  ///< Audio coding mode
}MSMixCmdSetConfig;

/**
 * Port별 set volume을 정의한 구조체.
 */
typedef struct _MSMixCmdSetVolume
{
    unsigned int        port;                   ///< Number of port
    unsigned int        volume;                 ///< Volume value
}MSMixCmdSetVolume;

/**
 * Port별 set enable을 정의한 구조체.
 */
typedef struct _MSMixCmdSetEable
{
    unsigned int        port;                   ///< Number of port
    unsigned int        enable;                 ///< 0 : Disable, 1 : Enable
}MSMixCmdSetEnable;

/**
 * Port별 set acmod을 정의한 구조체.
 */
typedef struct _MSMixCmdSetAcmod
{
    unsigned int        port;                   ///< Number of port
    unsigned int        acmod;                  ///< Audio coding mode
}MSMixCmdSetAcmod;

/**
 * DDP Metadata를 정의한 구조체.
 */
typedef struct _MSMixCmdDdpMetadata{
    unsigned int        extpgmscl;              ///< External program scale factor (6 bits)                                  0 to 63
    unsigned int        extpgmlscl;             ///< Pan mean direction index (8 bits)                                       0 to 239
    unsigned int        extpgmcscl;             ///< External program left scale factor (4 bits)                             -1 to 15
    unsigned int        extpgmrscl;             ///< External program center scale factor (4 bits)                           -1 to 15
    unsigned int        extpgmlsscl;            ///< External program right scale factor (4 bits)                            -1 to 15
    unsigned int        extpgmrsscl;            ///< External program left surround scale factor (4 bits)                    -1 to 15
    unsigned int        extpgmaux1scl;          ///< External program right surround scale factor (4 bits)                   -1 to 15
    unsigned int        extpgmaux2scl;          ///< External program left auxiliary surround channel scale factor (4 bits)  -1 to 15
    unsigned int        extpgmlfescl;           ///< External program left auxiliary surround channel scale factor (4 bits)  -1 to 15
    unsigned int        dmixscl;                ///< External program LFE scale factor (4 bits)                              -1 to 15
    unsigned int        panmean;                ///< Downmix scale factor (4 bits)                                           -1 to 15
}MSMixCmdDdpMetadata;

/**
 * PES Metadata를 정의한 구조체.
 */
typedef struct _MSMixCmdPesMetadata{
    unsigned int        fade_byte;              ///< Fade of main program sound. (0 - no fade, 255 - full fade)  0 to 255
    unsigned int        gain_byte_center;       ///< Boost of the main program center                            -128 to 127
    unsigned int        gain_byte_front;        ///< Boost of the main program front                             -128 to 127
    unsigned int        gain_byte_surround;     ///< Boost of the main program surround                          -128 to 127
    unsigned int        pan_byte;               ///< Central forward presentation of the audio description       0 to 255
}MSMixCmdPesMetadata;

/**
 * Fade In/Out의 데이터 타입을 정의한 구조체.
 */
typedef struct _FADER_CONFIG{
    int                 attenuation;            ///< -96dB to 0dB
    int                 duration;               ///< 0msec ~ 60000msec
    unsigned int        type;                   ///< 0 : Linear, 1 : Incubic, 2 : Outcubic
}FADER_CONFIG;

/**
 * Fade In/Out을 정의한 구조체.
 */
typedef struct _MSMixCmdFader{
    unsigned int        port;                   ///< Number of port
    FADER_CONFIG        fader;
}MSMixCmdFader;

/**
 * Fade In/Out을 정의한 구조체.
 */
typedef struct _MSMixCmdFaderData{
    FADER_CONFIG        fader;
}MSMixCmdFaderData;

/**
 * Fade In/Out Status를 정의한 구조체.
 */
typedef struct _MSMixCmdFadeInOutStatus{
    unsigned int        port;                   ///< Number of port
    unsigned int        status;                 ///< FadeInOut Status
}MSMixCmdFadeInOutStatus;

/**
 * Mixer 의 Mixing Mode 를 정의
 */
typedef struct _MSMixCmdSetMixingMode{
    unsigned int        mixingMode;         //0:stringent, 1:Lenient, 2:Aggregate
}MSMixCmdSetMixingMode;

/**
 * Mixer 의 Mixing Type 을 정의
 */
typedef struct _MSMixCmdSetMixingType{
    unsigned int        mixingType;         //0:Main + System data, 1:System data only
}MSMixCmdSetMixingType;

/**
 * Port별 set lfe enable 을 정의한 구조체.
 */
typedef struct _MSMixCmdSetLfeEnable
{
    unsigned int        port;                   ///< Number of port
    unsigned int        lfe_enable;             ///< Audio coding mode
}MSMixCmdSetLfeEnable;

typedef struct _MSMixCmdSetLimiterEnable{
    unsigned int        limiter_enable;         //0: disable, 1: enable
}MSMixCmdSetLimiterEnable;


/**
 * MS12 IC Certification (Channel configuration of Application Sounds input)
 */
typedef struct _MSMixCmdSetAppSoundInputChConfig
{
    int ch_config;                                      ///0 = reserved
                                                        ///1 = 1/0 (C)
                                                        ///2 = 2/0 (L, R)
                                                        ///3 = 3/0 (L, R, C)
                                                        ///4 = 2/1 (L, R, l)
                                                        ///5 = 3/1 (L, R, C, l)
                                                        ///6 = 2/2 (L, R, l, r)
                                                        ///7 = 3/2 (L, R, C, l, r) (default)
                                                        ///21 = 3/2/2 (L, C, R, l, r, Lrs, Rrs)
}MSMixCmdSetAppSoundInputChConfig;

/**
 * MS12 IC Certification (Channel configuration of System Sounds input)
 */
typedef struct _MSMixCmdSetSysSoundInputChConfig
{
    int ch_config;                                      ///0 = reserved
                                                        ///1 = 1/0 (C)
                                                        ///2 = 2/0 (L, R) (default)
                                                        ///3 = 3/0 (L, R, C)
                                                        ///4 = 2/1 (L, R, l)
                                                        ///5 = 3/1 (L, R, C, l)
                                                        ///6 = 2/2 (L, R, l, r)
                                                        ///7 = 3/2 (L, R, C, l, r)
                                                        ///21 = 3/2/2 (L, C, R, l, r, Lrs, Rrs)
}MSMixCmdSetSysSoundInputChConfig;

/**
 * MS12 IC Certification (Channel configuration of UI Sounds input)
 */
typedef struct _MSMixCmdSetUISoundInputChConfig
{
    int ch_config;                                      ///0 = reserved
                                                        ///1 = 1/0 (C)
                                                        ///2 = 2/0 (L, R)
                                                        ///3 = 3/0 (L, R, C)
                                                        ///4 = 2/1 (L, R, l)
                                                        ///5 = 3/1 (L, R, C, l)
                                                        ///6 = 2/2 (L, R, l, r)
                                                        ///7 = 3/2 (L, R, C, l, r) (default)
}MSMixCmdSetUISoundInputChConfig;

/**
 * MS12 IC Certification (LFE present in Application Sounds input)
 */
typedef struct _MSMixCmdSetLFEPresentAppInput
{
    int is_on;                                          ///0 = off
                                                        ///1 = on (default)
}MSMixCmdSetLFEPresentAppInput;

/**
 * MS12 IC Certification (LFE present in System Sounds input)
 */
typedef struct _MSMixCmdSetLFEPresentSysInput
{
    int is_on;                                          ///0 = off (default)
                                                        ///1 = on
}MSMixCmdSetLFEPresentSysInput;

/**
 * MS12 IC Certification (LFE present in UI Sounds input)
 */
typedef struct _MSMixCmdSetLFEPresentUIInput
{
    int is_on;                                          ///0 = off
                                                        ///1 = on (default)
}MSMixCmdSetLFEPresentUIInput;

/**
 * MS12 IC Certification (Associated audio mixing)
 */
typedef struct _MSMixCmdSetAssociatedAudioMixing
{
    int is_on;                                          ///0 = off
                                                        ///1 = on (default)
}MSMixCmdSetAssociatedAudioMixing;

/**
 * MS12 IC Certification (System / Application audio mixing)
 */
typedef struct _MSMixCmdSysAppAudioMixing
{
    int is_on;                                          ///0 = off
                                                        ///1 = on (default)
}MSMixCmdSysAppAudioMixing;

/**
 * MS12 IC Certification (User control values for mixing main and associated audio (-xu))
 */
typedef struct _MSMixCmdSetMixingBalance
{
    int gain;                                          ///< Range: -32 (mute assoc) to 32 (mute main) in steps of 1 (dB)
}MSMixCmdSetMixingBalance;

/* absolute data types for backward compatible */
typedef struct _MSMixGetFadeInOut{
    int                 attenuation;            ///< -96dB to 0dB
    int                 duration;               ///< 0msec ~ 60000msec
    unsigned int        type;                   ///< 0 : Linear, 1 : Incubic, 2 : Outcubic
}MSMixGetFadeInOut;

typedef struct _MSMixCmdFadeInOut{
    unsigned int        port;                   ///< Number of port
    int                 attenuation;            ///< -96dB to 0dB
    int                 duration;               ///< 0msec ~ 60000msec
    unsigned int        type;                   ///< 0 : Linear, 1 : Incubic, 2 : Outcubic
}MSMixCmdFadeInOut;

typedef struct _MSMixCmdSetMixerGainForApp
{
    int target_gain;                                    ///target gain at end of ramp in dB (range: -96..0)
    int duration;                                       ///duration of ramp in milliseconds (range: 0..60000)
    int mix_type;                                       ///shape of the ramp (0: linear, 1: in cube, 2: out cube)
}MSMixCmdSetMixerGainForApp;

typedef struct _MSMixCmdSetMixerGainForPrimaryIn
{
    int target_gain;                                    ///target gain at end of ramp in dB (range: -96..0)
    int duration;                                       ///duration of ramp in milliseconds (range: 0..60000)
    int mix_type;                                       ///shape of the ramp (0: linear, 1: in cube, 2: out cube)
}MSMixCmdSetMixerGainForPrimaryIn;

typedef struct _MSMixCmdSetMixerGainForSys
{
    int target_gain;                                    ///target gain at end of ramp in dB (range: -96..0)
    int duration;                                       ///duration of ramp in milliseconds (range: 0..60000)
    int mix_type;                                       ///shape of the ramp (0: linear, 1: in cube, 2: out cube)
}MSMixCmdSetMixerGainForSys;

typedef struct _MSMixCmdSetMainMixGain
{
    int target_gain;
    int duration;
    int mix_type;
}MSMixCmdSetMainMixGain;

typedef struct _MSMixCmdSetGenMuteSignal
{
    unsigned int enable_mute_signal_generation;
}MSMixCmdSetGenMuteSignal;

typedef struct _MSMixCmdSetPause
{
    unsigned int pause;                         ///< 0 : Resume, 1 : Pause
}MSMixCmdSetPause;
#endif // #ifndef __MODULE_CMD_MSMIXER_H__

