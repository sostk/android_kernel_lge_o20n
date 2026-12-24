/*
 * Copyright (c) 2017 by SIC Lab. LG Electronics Inc.
 *
 * This program or software including the accompanying associated documentation
 * (?úSoftware?? is the proprietary software of LG Electronics Inc. and or its
 * licensors, and may only be used, duplicated, modified or distributed pursuant
 * to the terms and conditions of a separate written license agreement between you
 * and LG Electronics Inc. (?úAuthorized License??. Except as set forth in an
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


#ifndef __MODULE_CMD_MATENC_H__
#define __MODULE_CMD_MATENC_H__

#include "imc/adec_imc_cmd.h"

#define MATENC_CMD_SET_PARAM                ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MATENC, 0x01), MatEncCmdSetParam)
#define MATENC_CMD_SET_MD_TYPE              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MATENC, 0x02), MatEncCmdSetMDType)
#define MATENC_CMD_SET_CH_LOCKING_MODE      ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MATENC, 0x03), MatEncCmdSetChLockingMode)
#define MATENC_CMD_SET_ATMOS_LOCKING_MODE   ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MATENC, 0x04), MatEncCmdSetAtmosLockingMode)

// MS12 IC Certification
#define MATENC_CMD_SET_OUTPUT_FORMAT        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MATENC, 0x81), MatEncCmdSetOutputFormat)
#define MATENC_CMD_SET_SKIP_FRAME           ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MATENC, 0x82), MatEncCmdSetSkipFrame)


/**
 * Set MAT encoder parameterÎ•??ïÏùò??Íµ¨Ï°∞Ï≤?
 */
typedef struct _MatEncCmdSetParam
{
    unsigned int        enc_mode;       ///< 0 : AC3, 1 : Enhanced AC3
    unsigned int        inp_channel;    ///< Number of Channel
    unsigned int        acmod;          ///< Audio Coding Mode
    unsigned int        mat_mode;       ///< 0 : MAT, 1 : ATMOS
} MatEncCmdSetParam;

/**
 * Get MAT encoder parameterÎ•??ïÏùò??Íµ¨Ï°∞Ï≤?
 */
typedef struct _MatEncCmdGetParam
{
    unsigned int        num_chan;       ///< Number of Channel
    unsigned int        samp_freq;      ///< Sampling Frequency
    unsigned int        frameSize;      ///< Frame Size
    unsigned int        pcm_width;      ///< Bit per Sampling
    unsigned int        acmod;          ///< Audio Coding Mode
}MatEncCmdGetParam;

/**
 * Set Metadata Type???ïÏùò??Íµ¨Ï°∞Ï≤?
 */
typedef struct _MatEncCmdSetMDType
{
    unsigned int        metadata_type;  ///< 0 : DD or DD+, 1 : AAC, 2: AC4, 3: MAT (not supported), 4: ETC (EXTERNAL_PCM)
}MatEncCmdSetMDType;

/**
 * Set Encoder channel mode locking 5.1
 */
typedef struct _MatEncCmdSetChLockingMode
{
    int ch_lock_mode;                                   ///< 0 = Auto: Channel mode is driven by the input channel mode (default).
                                                        ///< 1 = 5.1 Locked: Channel mode is always 5.1.
} MatEncCmdSetChLockingMode;

/**
 * Set Encoder ATMOS locking mode
 */
typedef struct _MatEncCmdSetAtmosLockingMode
{
    int atmos_lock_mode;                                ///< 0 = Auto: DD+ output is driven by the input ATMOS mode (default).
                                                        ///< 1 = ATMOS Locked: DD+ output is always ATMOS mode.
} MatEncCmdSetAtmosLockingMode;

/**
 * MS12 ic certification (Encoder output format)
 */
typedef struct _MatEncCmdSetOutputFormat
{
    int format;                                         ///< 0 = IEC61937 Foramt (default).
                                                        ///< 1 = No Format(ES)
} MatEncCmdSetOutputFormat;

/**
 * MS12 ic certification (Temporary)
 */
typedef struct _MatEncCmdSetSkipFrame
{
    int skip;

} MatEncCmdSetSkipFrame;

#endif // #ifndef __MODULE_CMD_MATENC_H__

