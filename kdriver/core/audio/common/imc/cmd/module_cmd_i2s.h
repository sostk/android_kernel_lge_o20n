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


#ifndef __MODULE_CMD_I2S_H__
#define __MODULE_CMD_I2S_H__

#include "imc/adec_imc_cmd.h"

#define I2S_CMD_SET_GAIN            ADEC_CMD(ADEC_CMD_MOD_ID(CMD_I2S, 0x00), I2sCmdSetGain)
#define I2S_CMD_SET_FMT             ADEC_CMD(ADEC_CMD_MOD_ID(CMD_I2S, 0x01), I2sCmdSetFmt)
#define I2S_CMD_SET_CH_MASK         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_I2S, 0x02), I2sCmdSetChMask)

/**
 * Set Gain command를 정의한 구조체.
 */
typedef struct _I2sCmdSetGain
{
    unsigned int gain;                      ///<
}I2sCmdSetGain;

/**
 * Set Format command를 정의한 구조체.
 */
typedef struct _I2sCmdSetFmt
{
    // SAI_PCM_FMT_I2S = 0,
    // SAI_PCM_FMT_LJ = 1,
    // SAI_PCM_FMT_RJ = 2,
    unsigned int format;                    ///<

    // SAI_PCM_RES_16BIT = 0,
    // SAI_PCM_RES_18BIT = 1,
    // SAI_PCM_RES_20BIT = 2,
    // SAI_PCM_RES_24BIT = 3,
    unsigned int resolution;                ///<

    //0 : normal
    //1 : invert
    unsigned int sck_polarity_control;      ///<

    //0 : left channel data on LRCK = '0'
    //1 : left channel data on LRCK = '1'
    unsigned int lrck_polarity_control;     ///<
}I2sCmdSetFmt;

/**
 * Set Channel Mask command를 정의한 구조체.
 */
typedef struct _I2sCmdSetChMask
{
    unsigned int ch_mask;                   ///< 0x1: pcmi*lrch0(default), 0x2: pcmi*lrch1, 0x4: pcmi*lrch2, 0x8: pcmi*lrch3
}I2sCmdSetChMask;

#endif
