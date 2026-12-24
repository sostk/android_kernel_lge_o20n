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


#ifndef __MODULE_CMD_DDPENC_H__
#define __MODULE_CMD_DDPENC_H__

#include "imc/adec_imc_cmd.h"

#define DDPENC_CMD_SET_PARAM                ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DDPENC, 0x01), DdpEncCmdSetParam)
#define DDPENC_CMD_SET_MD_TYPE              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DDPENC, 0x02), DdpEncCmdSetMDType)
#define DDPENC_CMD_SET_CH_LOCKING_MODE      ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DDPENC, 0x03), DdpEncCmdSetChLockingMode)
#define DDPENC_CMD_SET_ATMOS_LOCKING_MODE   ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DDPENC, 0x04), DdpEncCmdSetAtmosLockingMode)
#define DDPENC_CMD_SET_LEGACY_DDPLUS_OUT    ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DDPENC, 0x05), DdpEncCmdSetLegacyDDPOut)

// MS12 IC Certification
#define DDPENC_CMD_SET_OUTPUT_FORMAT        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DDPENC  , 0x81), DdpEncCmdSetOutputFormat)
#define DDPENC_CMD_SET_SKIP_FRAME           ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DDPENC  , 0x82), DdpEncCmdSetSkipFrame)


/**
 * Set DDP encoder parameter를 정의한 구조체.
 */
typedef struct _DdpEncCmdSetParam
{
    enum DDPENC_MODE
    {
        DDPENC_MODE_DD,         // AC3
        DDPENC_MODE_DDP,        // Enhanced AC3
    } enc_mode;       ///< 0 : AC3, 1 : Enhanced AC3
    unsigned int        inp_channel;    ///< Number of Channel
    unsigned int        acmod;          ///< Audio Coding Mode
    enum DDPENC_DDP_MODE
    {
        DDPENC_DDP_MODE_DDP,
        DDPENC_DDP_MODE_ATMOS,
    } ddp_mode;
} DdpEncCmdSetParam;

/**
 * Get DDP encoder parameter를 정의한 구조체.
 */
typedef struct _DdpEncCmdGetParam
{
    unsigned int        num_chan;       ///< Number of Channel
    unsigned int        samp_freq;      ///< Sampling Frequency
    unsigned int        frameSize;      ///< Frame Size
    unsigned int        pcm_width;      ///< Bit per Sampling
    unsigned int        acmod;          ///< Audio Coding Mode
}DdpEncCmdGetParam;

/**
 * Set Metadata Type을 정의한 구조체.
 */
typedef struct _DdpEncCmdSetMDType
{
    unsigned int        metadata_type;  ///< 0 : DD or DD+, 1 : AAC, 2: AC4, 3: MAT (not supported), 4: ETC (EXTERNAL_PCM)
}DdpEncCmdSetMDType;

/**
 * Set Encoder channel mode locking 5.1
 */
typedef struct _DdpEncCmdSetChLockingMode
{
    int ch_lock_mode;                                   ///< 0 = Auto: Channel mode is driven by the input channel mode (default).
                                                        ///< 1 = 5.1 Locked: Channel mode is always 5.1.
} DdpEncCmdSetChLockingMode;

/**
 * Set Encoder ATMOS locking mode
 */
typedef struct _DdpEncCmdSetAtmosLockingMode
{
    int atmos_lock_mode;                                ///< 0 = Auto: DD+ output is driven by the input ATMOS mode (default).
                                                        ///< 1 = ATMOS Locked: DD+ output is always ATMOS mode.
} DdpEncCmdSetAtmosLockingMode;

/**
 * Set Encoder legacy ddplus out mode
 */
typedef struct _DdpEncCmdSetLegacyDDPOut
{
    enum DDPENC_LEGACY_DDPOUT_MODE
    {
        DDPENC_LEGACY_DDPOUT_OFF = 0,
        DDPENC_LEGACY_DDPOUT_ON,
    } b_legacy_ddplus_out;          ///< 0: 5.1.2 o/p for non-legacy AVR, 1: 5.1 o/p for legacy AVR
} DdpEncCmdSetLegacyDDPOut;

/**
 * MS12 ic certification (Encoder output format)
 */
typedef struct _DdpEncCmdSetOutputFormat
{
    int format;                                         ///< 0 = IEC61937 Foramt (default).
                                                        ///< 1 = No Format(ES)
} DdpEncCmdSetOutputFormat;

/**
 * MS12 ic certification (Temporary)
 */
typedef struct _DdpEncCmdSetSkipFrame
{
    int skip;

} DdpEncCmdSetSkipFrame;
#endif // #ifndef __MODULE_CMD_DDPENC_H__

