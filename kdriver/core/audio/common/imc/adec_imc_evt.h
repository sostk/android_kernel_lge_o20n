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



/**
 *  @file adec_imc_evt.h
 *
 *
 *  @author     Jung, Kyung Soon (kyungsoon.jung@leg.com)
 *  @version    0.0.1
 *  @date       2012-07-20
 *  @note
 *  @see        http://www.lge.com
 *  @addtogroup ADEC
 *  @{
 */


/******************************************************************************
  Header File Guarder
 ******************************************************************************/
#ifndef __ADEC_IMC_EVT_H__
#define __ADEC_IMC_EVT_H__

#include "common/adec_config.h"

#define ADEC_EVT_MOD_ID(_MOD_ID, _NUM)  (((_NUM) & 0xFF) | ((_MOD_ID&0xFF)<<8))

/**
 * IMC_EVT 관련 codec module의 numbering을 정의한 ENUM.
 */
typedef enum _EVT_CODEC_MODULE_ID{
    EVT_CODEC               = 0xA0,
    EVT_PCMDEC              = 0xA1,
    EVT_DDC                 = 0xA2,
    EVT_DDT                 = 0xA3,
    EVT_DRA                 = 0xA4,
    EVT_MP3                 = 0xA5,
    EVT_WMA                 = 0xA6,
    EVT_DTS                 = 0xA7,
    EVT_DTS_M6              = 0xA8,
    EVT_OGG                 = 0xA9,
    EVT_AMRWB               = 0xAA,
    EVT_AMRNB               = 0xAB,
    EVT_RA8                 = 0xAC,
    EVT_FLAC                = 0xAD,
    EVT_AACENC              = 0xAE,
    EVT_AC3ENC              = 0xAF,
    EVT_DTSENC              = 0xB0,
    EVT_CODEC_MAX           = 0xBF,
}EVT_CODEC_MODULE_ID;

/**
 * IMC_EVT 관련 codec module의 numbering을 정의한 ENUM.
 */
typedef enum _EVT_GENERAL_MODULE_ID{
    EVT_SIF                 = 0xC0,
    EVT_AAD                 = 0xC1,
    EVT_ADC                 = 0xC2,
    EVT_HDMI                = 0xC3,
    EVT_I2S                 = 0xC4,
    EVT_TP                  = 0xC5,
    EVT_REFORM              = 0xC6,
    EVT_BYPASS              = 0xC7,
    EVT_PCMCVT              = 0xC8,
    EVT_SOLA                = 0xC9,
    EVT_LIPSYNC             = 0xCA,
    EVT_INPUT_CTRL          = 0xCB,
    EVT_MIXER               = 0xCC,
    EVT_SE                  = 0xCD,
    EVT_OUT_CTRL            = 0xCE,
    EVT_ES_OUT_CTRL         = 0xCF,
    EVT_PCMOUT              = 0xD0,
    EVT_SPDIF_OUT           = 0xD1,
    EVT_CTRL_SRC            = 0xD2,
    EVT_DTO_CTRL            = 0xD3,
    EVT_RTS                 = 0xD4,
    EVT_TIMER               = 0xD5,
    EVT_DEBUG               = 0xD6,
    EVT_GENERAL_MAX         = 0xFF,
}EVT_GENERAL_MODULE_ID;

#define ADEC_EVT_OVERFLOW           0x0100      ///< for notification overflow of output buffer
#define ADEC_EVT_UNDERFLOW          0x0101      ///< for notification underflow of input buffer

#define ADEC_EVT_DSP_DN_DONE        0x0200      ///< for notification DSP download done
#define ADEC_EVT_DSP_ALIVE          0x0201      ///< for notification DSP alived

#endif //__ADEC_IMC_EVT_H__
/** @} */
