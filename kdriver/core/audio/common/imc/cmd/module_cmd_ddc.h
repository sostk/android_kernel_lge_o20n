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


#ifndef __MODULE_CMD_DDC_H__
#define __MODULE_CMD_DDC_H__

#include "imc/adec_imc_cmd.h"

#define DDC_CMD_SET_PARAM       ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DDC, 0x00), DdcCmdSetParam)
#define DDC_CMD_SET_DEC_MODE    ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DDC, 0x01), DdcCmdSetDecMode)
#define DDC_CMD_DESTROY_LIB     ADEC_CMD_SIMP(ADEC_CMD_MOD_ID(CMD_DDC, 0x10))

// MS12 IC Certification
#define DDC_CMD_SET_ASSOCIATED_SUBSTREAM_SECTION            ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DDC, 0x80), DdcCmdSetAssociatedSubstreamSection)
#define DDC_CMD_SET_SUPRESS_ATMOSDEC                        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DDC, 0x81), DdcCmdSetSupressAtmosDec)
#define DDC_CMD_MAIN1_RAMP_GAIN                             ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DDC, 0x82), DdcCmdSetRampGain)
#define DDC_CMD_MAIN2_RAMP_GAIN                             ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DDC, 0x83), DdcCmdSetRampGain)
#define DDC_CMD_SET_OTT_DUAL_MAIN                           ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DDC, 0x84), DdcCmdSetDualMain)
#define DDC_CMD_SET_ATMOS_DETECTION                         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DDC, 0x85), DdcCmdSetAtmosDetection)
/**
 * Set parameter command를 정의한 구조체.
 */
typedef struct _DdcCmdSetParam
{
    unsigned int drc_mode;             ///< DRC mode               : 0 = Line mode(default),  1 = RF mode
    unsigned int downmix_mode;         ///< Downmix mode           : 0 = Lo/Ro(default),      1 = Lt/Rt
    unsigned int bypass_mode;          ///< Bypass mode            : 0 = DD(default), 1 = DD+
    unsigned int isSubDec;             ///< Sub Decoding           : 0 = Main Dec(SPDIF ES Support), 1 = Sub Dec(SPDIF ES Not Support)
    unsigned int isADMode;             ///< AD mode                : 0 = Off(default), 1 = On (DEC0, DEC1 must set)
    unsigned int isAtmosDec;           ///< ATMOS Dec mode         : 0 = Off(default), 1 = On (ATMOS Decoding)
    enum DDPDEC_LEGACY_DDPOUT_MODE
    {
        DDPDEC_LEGACY_DDPOUT_OFF = 0,
        DDPDEC_LEGACY_DDPOUT_ON,
    } b_legacy_ddplus_out;

#ifdef IC_CERTIFICATION
    unsigned int certi_param;          ///< IC Certification parameter
    unsigned int drc_cut_scl_factor;   ///< DRC Cut scale factor   : 0 ~ 100 (default)
    unsigned int drc_boost_scl_factor; ///< DRC Boost scale factor : 0 ~ 100 (default)
    unsigned int dual_mono_mode;       ///< Dual Mono mode         : 0 : Stereo(default), 1 : Left, 2 : Right
    unsigned int karaoke_mode;         ///< Karaoke mode           : 0 : GBL_NO_VOCALS, 1 : GBL_VOCAL1, 2 : GBL_VOCAL2, 3 : GBL_BOTH_VOCALS
    unsigned int audiocoding_mode;     ///< AudioCoding mode       : 2 : 2/0 L,R  7 : 3/2 L,C,R,Ls,Rs (default)
    unsigned int substream_id;         ///< Substream ID select    : 0 : Undefined(default), 1 : ID1, 2 : ID2, 3 : ID3
#endif // #ifdef IC_CERTIFICATION
} DdcCmdSetParam;

/**
 * Set Decode mode command를 정의한 구조체.
 */
typedef struct _DdcCmdSetDecMode
{
    unsigned int input_type;           ///< input type              : reference LX_AUD_INPUT_T
    unsigned int play_speed;           ///< play speed              : 0 or 1000=1.0X, 500=0.5X, 2000=2.0X, ...
    unsigned int reserved0;            ///< reserved
    unsigned int reserved1;            ///< reserved
} DdcCmdSetDecMode;

/*
 * MS12 IC Certification (Associated substream selection)
 */
typedef struct _DdcCmdSetAssociatedSubstreamSection
{
    int type;                                           ///1 - 3; No default
} DdcCmdSetAssociatedSubstreamSection;

typedef struct _DdcCmdSetSupressAtmosDec
{
    int enable;                                         ///default : 0
} DdcCmdSetSupressAtmosDec;

typedef struct _DdcCmdSetRampGain
{
    int attenuation;                                    ///< -96dB to 0dB
    int duration;                                       ///< 0msec ~ 60000msec
    int type;                                           ///< not used
} DdcCmdSetRampGain;

typedef struct _DdcCmdSetDualMain
{
    int enable;                                         ///default : 0
} DdcCmdSetDualMain;

//Set Atmos Detection Log (For IC Certification)
typedef struct _DdcCmdSetAtmosDetection
{
    int is_on;                                          ///0 = off (default)
                                                        ///1 = on
} DdcCmdSetAtmosDetection;
#endif // #ifndef __MODULE_CMD_DDC_H__

