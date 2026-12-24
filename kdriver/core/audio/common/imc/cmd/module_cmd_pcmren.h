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


#ifndef __MODULE_CMD_PCMREN_H__
#define __MODULE_CMD_PCMREN_H__

#include "imc/adec_imc_cmd.h"

#define PCMREN_CMD_01       0x1
#define PCMREN_CMD_02       0x2
#define PCMREN_CMD_03       0x3
#define PCMREN_CMD_04       0x4
#define PCMREN_CMD_05       0x5
#define PCMREN_CMD_06       0x6
#define PCMREN_CMD_07       0x7
#define PCMREN_CMD_08       0x8
#define PCMREN_CMD_09       0x9
#define PCMREN_CMD_10       0x10

#define PCMREN_CMD_SET_PARAM            ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMREN, PCMREN_CMD_01), PcmRenCmdSetParam)
#define PCMREN_CMD_SET_CHANNEL_CONFIG   ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMREN, PCMREN_CMD_02), PcmRenCmdSetChannelConfig)
#define PCMREN_CMD_SET_MODE_DRC_DMX     ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMREN, PCMREN_CMD_03), PcmRenCmdSetModeDrcDmx)
#define PCMREN_CMD_SET_MD_TYPE          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMREN, PCMREN_CMD_04), PcmRenCmdSetMDType)
#define PCMREN_CMD_GET_MD_TYPE          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMREN, PCMREN_CMD_05), PcmRenCmdSetMDType)
#define PCMREN_CMD_SET_ARC_ATMOS_OUT    ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMREN, PCMREN_CMD_06), PcmRenCmdSetArcAtmosOut)
#define PCMREN_CMD_SET_DOWNMIX_MCRAW    ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMREN, PCMREN_CMD_07), PcmRenCmdSetDownmixMcRaw)
#define PCMREN_CMD_SET_INIT_NODE        ADEC_CMD_SIMP(ADEC_CMD_MOD_ID(CMD_PCMREN, PCMREN_CMD_08))
#define PCMREN_CMD_GET_DOWNMIX_MODE     ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMREN, PCMREN_CMD_09), PcmRenCmdSetDownmixMode)
#define PCMREN_CMD_SET_GAPLESS_MODE     ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMREN, PCMREN_CMD_10), PcmRenCmdSetGaplessMode)


// MS12 IC Certification
#define PCMREN_CMD_ICCERTI_80   0x80
#define PCMREN_CMD_ICCERTI_81   0x81
#define PCMREN_CMD_ICCERTI_82   0x82
#define PCMREN_CMD_ICCERTI_83   0x83
#define PCMREN_CMD_ICCERTI_84   0x84
#define PCMREN_CMD_ICCERTI_85   0x85
#define PCMREN_CMD_ICCERTI_86   0x86
#define PCMREN_CMD_ICCERTI_87   0x87
#define PCMREN_CMD_ICCERTI_88   0x88
#define PCMREN_CMD_ICCERTI_89   0x89
#define PCMREN_CMD_ICCERTI_90   0x90

#define PCMREN_CMD_SET_SCALE_FACTOR_FOR_BOOST              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMREN, PCMREN_CMD_ICCERTI_80), PcmRenCmdSetScaleFactorForBoost)
#define PCMREN_CMD_SET_SCALE_FACTOR_FOR_BOOST_2CH_MIX      ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMREN, PCMREN_CMD_ICCERTI_81), PcmRenCmdSetScaleFactorForBoost2chMix)
#define PCMREN_CMD_SET_SCALE_FACTOR_FOR_CUT_VALUE          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMREN, PCMREN_CMD_ICCERTI_82), PcmRenCmdSetScaleFactorForCutValue)
#define PCMREN_CMD_SET_SCALE_FACTOR_FOR_CUT_VALUE_2CH_MIX  ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMREN, PCMREN_CMD_ICCERTI_83), PcmRenCmdSetScaleFactorForCutValue2chMix)
#define PCMREN_CMD_SET_DOWNMIX_MODE                        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMREN, PCMREN_CMD_ICCERTI_84), PcmRenCmdSetDownmixMode)
#define PCMREN_CMD_SET_DRC_MODE                            ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMREN, PCMREN_CMD_ICCERTI_85), PcmRenCmdSetDrcMode)
#define PCMREN_CMD_SET_DUAL_MODE_REPRODUCTION_MODE         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMREN, PCMREN_CMD_ICCERTI_86), PcmRenCmdSetDualModeReproductionMode)
#define PCMREN_CMD_SET_OUTPUT_MODE                         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMREN, PCMREN_CMD_ICCERTI_87), PcmRenCmdSetOutputMode)
#define PCMREN_CMD_SET_DAP_LEVELER                         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMREN, PCMREN_CMD_ICCERTI_88), PcmRenCmdSetDapLeveler)
#define PCMREN_CMD_SET_DAP_DRC                             ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMREN, PCMREN_CMD_ICCERTI_89), PcmRenCmdSetDapDrc)
#define PCMREN_CMD_SET_ENC_MODE                            ADEC_CMD(ADEC_CMD_MOD_ID(CMD_PCMREN, PCMREN_CMD_ICCERTI_90), PcmRenCmdSetEncMode)
/**
 * Set PCMRENDERER parameter를 정의한 구조체.
 */
typedef struct _PcmRenCmdSetParam
{
    unsigned int        inp_channel;    ///< Input Number of channel
    unsigned int        out_channel;    ///< Output Number of channel
    unsigned int        drc_mode;       ///< Specify drc mode, 0: line, 1: RF (default: 0)
    unsigned int        dmx_mode;       ///< Specify downmix mode, 0: Lt/Rt, 1: Lo/Ro, 2: ARIB (default: 0)
}PcmRenCmdSetParam;

/**
 * Set PCMRENDERER Channel Config를 정의한 구조체.
 */
typedef struct _PcmRenCmdSetChannelConfig
{
    unsigned int        inp_channel;    ///< Input Number of channel
    unsigned int        out_channel;    ///< Output Number of channel
}PcmRenCmdSetChannelConfig;

/**
 * Set PCMRENDERER DRC & Downmix Mode를 정의한 구조체.
 */
typedef struct _PcmRenCmdSetModeDrcDmx
{
    unsigned int        drc_mode;       ///< Specify drc mode, 0: line, 1: RF (default: 0)
    unsigned int        dmx_mode;       ///< Specify downmix mode, 0: Lt/Rt, 1: Lo/Ro, 2: ARIB (default: 0)
}PcmRenCmdSetModeDrcDmx;

/**
 * Set Metadata Type을 정의한 구조체.
 */
typedef struct _PcmRenCmdSetMDType
{
    unsigned int        metadata_type;  ///< 0 : DD or DD+, 1 : AAC, 2: AC4, 3: MAT (not supported), 4: ETC (EXTERNAL_PCM)
}PcmRenCmdSetMDType;

/**
 * Set ARC ATMOS Output MODE 을 정의한 구조체.
 */
typedef struct _PcmRenCmdSetArcAtmosOut
{
    unsigned int        atmos_out;      ///< 0 : nonAtmos, 1 : Atmos
}PcmRenCmdSetArcAtmosOut;

/**
 * Set Downmix of MC-Raw output from 8ch to 6ch.
 */
typedef struct _PcmRenCmdSetDownmixMcRaw
{
    unsigned int        modeDownmixMcRaw;      ///< 0 : 8ch, 1 : downmix to 6ch
}PcmRenCmdSetDownmixMcRaw;

/**
 * Set gap-less acmod transition mode(Dual main & MAT input).
 */
typedef struct _PcmRenCmdSetGaplessMode
{
    unsigned int        gapless_mode;          ///< 0 : OFF, 1 : ON
}PcmRenCmdSetGaplessMode;

/**
 * MS12 IC Certification (Scale factor for incoming DRC boost value)
 */
typedef struct _PcmRenCmdSetScaleFactorForBoost
{
    int scale_factor;                                   ///0 - 100; Default = 100
}PcmRenCmdSetScaleFactorForBoost;

/**
 * MS12 IC Certification (Scale factor for incoming DRC boost value for 2-channel downmix)
 */
typedef struct _PcmRenCmdSetScaleFactorForBoost2chMix
{
    int scale_factor;                                   ///0 - 100; Default = 100
}PcmRenCmdSetScaleFactorForBoost2chMix;

/**
 * MS12 IC Certification (Scale factor for incoming DRC cut value)
 */
typedef struct _PcmRenCmdSetScaleFactorForCutValue
{
    int scale_factor;                                   ///0 - 100; Default = 100
}PcmRenCmdSetScaleFactorForCutValue;

/**
 * MS12 IC Certification (Scale factor for incoming DRC cut value for 2-channel downmix)
 */
typedef struct _PcmRenCmdSetScaleFactorForCutValue2chMix
{
    int scale_factor;                                   ///0 - 100; Default = 100
}PcmRenCmdSetScaleFactorForCutValue2chMix;

/**
 * MS12 IC Certification (Downmix modes)
 */
typedef struct _PcmRenCmdSetDownmixMode
{
    int mix_mode;                                       ///0 = Lt/Rt (Default)
                                                        ///1 = Lo/Ro
                                                        ///[he-aac] 2 = ARIB
}PcmRenCmdSetDownmixMode;

/**
 * MS12 IC Certification (DRC modes (for downmixed output))
 */
typedef struct _PcmRenCmdSetDrcMode
{
    int drc_mode;                                       ///0 = Line (Default)
                                                        ///1 = RF
}PcmRenCmdSetDrcMode;

/**
 * MS12 IC Certification (Dual-mono reproduction mode)
 */
typedef struct _PcmRenCmdSetDualModeReproductionMode
{
    int reproduction_mode;                              ///0 = Stereo (Default);
                                                        ///1 = Left / first channel;
                                                        ///2 = Right / second channel
}PcmRenCmdSetDualModeReproductionMode;

/**
 * MS12 IC Certification (Output mode)
 */
typedef struct _PcmRenCmdSetOutputMode
{
    int output_mode;                                    ///0 = RAW
                                                        ///1 = MC1
}PcmRenCmdSetOutputMode;

/**
 * MS12 IC Certification (DAP Leveler, It controls PCMREN and DAP.)
 */
typedef struct _PcmRenCmdSetDapLeveler
{
    int payloadSize;                                   ///< number of payload (bytes)
    int bEnable;
    int amount;
    int ignore;
}PcmRenCmdSetDapLeveler;

/**
 * MS12 IC Certification (DRC mode for DAP output)
 */
typedef struct _PcmRenCmdSetDapDrc
{
    int modeCompression;                              ///< 0: Line, 1: RF
}PcmRenCmdSetDapDrc;

typedef struct _PcmRenCmdSetEncMode
{
    int enc_mode;                                   // 0 is dd 1 is ddp
}PcmRenCmdSetEncMode;
#endif // #ifndef __MODULE_CMD_PCMREN_H__

