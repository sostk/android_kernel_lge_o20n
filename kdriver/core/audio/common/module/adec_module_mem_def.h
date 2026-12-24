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
 *      @file adec_module_mem_def.h
 *
 *
 *      @author         Jung, Kyung Soon (kyungsoon.jung@leg.com)
 *      @version        0.0.1
 *      @date           2012-03-19
 *      @note
 *      @see            http://www.lge.com
 *      @addtogroup ADEC_COMMON
 *      @{
 */


/******************************************************************************
  Header File Guarder
 ******************************************************************************/
// This file should not use header guard
//#ifndef __ADEC_MODULE_MEM_DEF_H__
//#define __ADEC_MODULE_MEM_DEF_H__


/*-----------------------------------------------------------------------------
 * Should Define ADEC_MODULE_MEM_DEF(__MODULE_ID, \
 *                                   __IO_TYPE, \
 *                                   __BUF_SIZE, \
 *                                   __ACCESS_SIZE, \
 *                                   __AU_COUNT, \
 *                                   __DEF_BUF_SIZE, \
 *                                   __DEF_ACCESS_SIZE, \
 *                                   __DEF_AU_COUNT)
 *
 -----------------------------------------------------------------------------*/
#include "module/memory_def0_old.h"
#include "module/memory_def1_old.h"

#define MEM_MAP_SIN_GEN_BUF_SIZE                0x40000
#define MEM_MAP_SIN_GEN_MIN_ACCESS_SIZE         (256 * 4) //mono
#define MEM_MAP_SIN_GEN_MAX_ACCESS_SIZE         MEM_MAP_SIN_GEN_MIN_ACCESS_SIZE * 8
#define MEM_MAP_SIN_GEN_OUT_AU_CNT              ((MEM_MAP_SIN_GEN_BUF_SIZE/MEM_MAP_SIN_GEN_MIN_ACCESS_SIZE) + 2)

#define MEM_MAP_PCM_OUT_BUF_SIZE                0x40000
#define MEM_MAP_PCM_OUT_MIN_ACCESS_SIZE         (256 * 2 * 4) //stereo
#define MEM_MAP_PCM_OUT_MAX_ACCESS_SIZE         MEM_MAP_PCM_OUT_MIN_ACCESS_SIZE
#define MEM_MAP_PCM_OUT_OUT_AU_CNT              ((MEM_MAP_PCM_OUT_BUF_SIZE/MEM_MAP_PCM_OUT_MIN_ACCESS_SIZE) + 2)

#ifndef ADEC_MODULE_MEM_DEF
#define ADEC_MODULE_MEM_DEF(...)
#endif

#define MEM_SIZE_IS_NOT_DEF     0

//                 +---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//                 | Manager Module Memory Definition
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//                 | ID                        | IO TYPE             | BUF SIZE                    | ACCESS SIZE                        | AU SIZE                   | DEFAULT BUF SIZE                | DEFAULT ACCESS SIZE                | DEFAULT AU SIZE
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
ADEC_MODULE_MEM_DEF(ADEC_MODULE_MAN_ARM,        ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_MAN_DSP0,       ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_MAN_DSP1,       ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_DBG_DSP0,       ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_DBG_DSP1,       ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

ADEC_MODULE_MEM_DEF(ADEC_MODULE_IMC_DSP0,       ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_IMC_DSP1,       ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_IMC_ARM,        ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

ADEC_MODULE_MEM_DEF(ADEC_MODULE_BUF_MAN_ARM,    ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_BUF_MAN_DSP0,   ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_BUF_MAN_DSP1,   ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

//                 +---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//                 | Source Module Memory Definition
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//                 | ID                        | IO TYPE             | BUF SIZE                    | ACCESS SIZE                        | AU SIZE                   | DEFAULT BUF SIZE                | DEFAULT ACCESS SIZE                | DEFAULT AU SIZE
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
ADEC_MODULE_MEM_DEF(ADEC_MODULE_TP_IN_0,        ADEC_BUF_IO_INTERNAL, MEM_MAP_TP_OUT_BUF_SIZE,      MEM_MAP_TP_OUT_MAX_ACCESS_SIZE,      MEM_MAP_TP_OUT_AU_CNT,      MEM_MAP_TP_IN_BUF_SIZE,           MEM_MAP_TP_IN_MAX_ACCESS_SIZE,       MEM_MAP_TP_IN_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_TP_IN_1,        ADEC_BUF_IO_INTERNAL, MEM_MAP_TP_OUT_BUF_SIZE,      MEM_MAP_TP_OUT_MAX_ACCESS_SIZE,      MEM_MAP_TP_OUT_AU_CNT,      MEM_MAP_TP_IN_BUF_SIZE,           MEM_MAP_TP_IN_MAX_ACCESS_SIZE,       MEM_MAP_TP_IN_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_SIF_IN,         ADEC_BUF_IO_INTERNAL, MEM_MAP_SAI_OUT_BUF_SIZE,     MEM_MAP_SAI_OUT_MAX_ACCESS_SIZE,     MEM_MAP_SAI_OUT_AU_CNT,     MEM_MAP_SAI_IN_BUF_SIZE,          MEM_MAP_SAI_IN_MAX_ACCESS_SIZE,      MEM_MAP_SAI_IN_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_AAD_IN,         ADEC_BUF_IO_INTERNAL, MEM_MAP_AAD_OUT_BUF_SIZE,     MEM_MAP_AAD_OUT_MAX_ACCESS_SIZE,     MEM_MAP_AAD_OUT_AU_CNT,     MEM_MAP_AAD_IN_BUF_SIZE,          MEM_MAP_AAD_IN_MAX_ACCESS_SIZE,      MEM_MAP_AAD_IN_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_HDMI_IN_0,      ADEC_BUF_IO_NOT_DEF,  MEM_MAP_HDMI_OUT_BUF_SIZE,    MEM_MAP_HDMI_OUT_MAX_ACCESS_SIZE,    MEM_MAP_HDMI_OUT_AU_CNT,    MEM_MAP_HDMI_IN_BUF_SIZE,         MEM_MAP_HDMI_IN_MAX_ACCESS_SIZE,     MEM_MAP_HDMI_IN_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_HDMI_IN_1,      ADEC_BUF_IO_NOT_DEF,  MEM_MAP_HDMI_OUT_BUF_SIZE,    MEM_MAP_HDMI_OUT_MAX_ACCESS_SIZE,    MEM_MAP_HDMI_OUT_AU_CNT,    MEM_MAP_HDMI_IN_BUF_SIZE,         MEM_MAP_HDMI_IN_MAX_ACCESS_SIZE,     MEM_MAP_HDMI_IN_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_ADC_IN,         ADEC_BUF_IO_INTERNAL, MEM_MAP_SAI_OUT_BUF_SIZE,     MEM_MAP_SAI_OUT_MAX_ACCESS_SIZE,     MEM_MAP_SAI_OUT_AU_CNT,     MEM_MAP_SAI_IN_BUF_SIZE,          MEM_MAP_SAI_IN_MAX_ACCESS_SIZE,      MEM_MAP_SAI_IN_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_I2S_IN_0,       ADEC_BUF_IO_INTERNAL, MEM_MAP_SAI_OUT_BUF_SIZE_2X,  MEM_MAP_SAI_OUT_MAX_ACCESS_SIZE_2X,  MEM_MAP_SAI_OUT_AU_CNT_2X,  MEM_MAP_SAI_IN_BUF_SIZE_4X,       MEM_MAP_SAI_IN_MAX_ACCESS_SIZE_4X,   MEM_MAP_SAI_IN_AU_CNT_4X)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_I2S_IN_1,       ADEC_BUF_IO_INTERNAL, MEM_MAP_SAI_OUT_BUF_SIZE_2X,  MEM_MAP_SAI_OUT_MAX_ACCESS_SIZE_2X,  MEM_MAP_SAI_OUT_AU_CNT_2X,  MEM_MAP_SAI_IN_BUF_SIZE_4X,       MEM_MAP_SAI_IN_MAX_ACCESS_SIZE_4X,   MEM_MAP_SAI_IN_AU_CNT_4X)

//                 +---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//                 | Reformatter Module Memory Definition
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//                 | ID                        | IO TYPE             | BUF SIZE                    | ACCESS SIZE                        | AU SIZE                   | DEFAULT BUF SIZE                | DEFAULT ACCESS SIZE                | DEFAULT AU SIZE
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
ADEC_MODULE_MEM_DEF(ADEC_MODULE_REFORM_0,       ADEC_BUF_IO_OUTPUT,   MEM_MAP_REFORM_OUT_BUF_SIZE,  MEM_MAP_REFORM_OUT_MAX_ACCESS_SIZE,  MEM_MAP_REFORM_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_REFORM_1,       ADEC_BUF_IO_OUTPUT,   MEM_MAP_REFORM_OUT_BUF_SIZE,  MEM_MAP_REFORM_OUT_MAX_ACCESS_SIZE,  MEM_MAP_REFORM_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_REFORM_2,       ADEC_BUF_IO_OUTPUT,   MEM_MAP_REFORM_OUT_BUF_SIZE,  MEM_MAP_REFORM_OUT_MAX_ACCESS_SIZE,  MEM_MAP_REFORM_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_REFORM_3,       ADEC_BUF_IO_OUTPUT,   MEM_MAP_REFORM_OUT_BUF_SIZE,  MEM_MAP_REFORM_OUT_MAX_ACCESS_SIZE,  MEM_MAP_REFORM_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

//                 +---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//                 | Codec Module Memory Definition
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//                 | ID                        | IO TYPE             | BUF SIZE                    | ACCESS SIZE                        | AU SIZE                   | DEFAULT BUF SIZE                | DEFAULT ACCESS SIZE                | DEFAULT AU SIZE
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
ADEC_MODULE_MEM_DEF(ADEC_MODULE_DEC_0,          ADEC_BUF_IO_OUTPUT,   MEM_MAP_DEC_PCM_OUT_BUF_SIZE, MEM_MAP_DEC_PCM_OUT_MAX_ACCESS_SIZE, MEM_MAP_DEC_PCM_OUT_AU_CNT, MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_DEC_1,          ADEC_BUF_IO_OUTPUT,   MEM_MAP_DEC_PCM_OUT_BUF_SIZE, MEM_MAP_DEC_PCM_OUT_MAX_ACCESS_SIZE, MEM_MAP_DEC_PCM_OUT_AU_CNT, MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_DEC_2,          ADEC_BUF_IO_OUTPUT,   MEM_MAP_DEC_PCM_OUT_BUF_SIZE, MEM_MAP_DEC_PCM_OUT_MAX_ACCESS_SIZE, MEM_MAP_DEC_PCM_OUT_AU_CNT, MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_DEC_3,          ADEC_BUF_IO_OUTPUT,   MEM_MAP_DEC_PCM_OUT_BUF_SIZE, MEM_MAP_DEC_PCM_OUT_MAX_ACCESS_SIZE, MEM_MAP_DEC_PCM_OUT_AU_CNT, MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

//                 +---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//                 | Encoder Module Memory Definition
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//                 | ID                        | IO TYPE             | BUF SIZE                    | ACCESS SIZE                        | AU SIZE                   | DEFAULT BUF SIZE                | DEFAULT ACCESS SIZE                | DEFAULT AU SIZE
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
ADEC_MODULE_MEM_DEF(ADEC_MODULE_ENC_0,          ADEC_BUF_IO_OUTPUT,   MEM_MAP_ENC_ES_OUT_BUF_SIZE,  MEM_MAP_ENC_ES_OUT_MAX_ACCESS_SIZE,  MEM_MAP_ENC_ES_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_ENC_1,          ADEC_BUF_IO_OUTPUT,   MEM_MAP_ENC_ES_OUT_BUF_SIZE,  MEM_MAP_ENC_ES_OUT_MAX_ACCESS_SIZE,  MEM_MAP_ENC_ES_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

ADEC_MODULE_MEM_DEF(ADEC_MODULE_ENC_P0,         ADEC_BUF_IO_OUTPUT,   MEM_MAP_ENC_ES_OUT_BUF_SIZE,  MEM_MAP_ENC_ES_OUT_MAX_ACCESS_SIZE,  MEM_MAP_ENC_ES_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_MATENC_P0,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_UDC_ES_OUT_BUF_SIZE,  MEM_MAP_UDC_ES_OUT_MAX_ACCESS_SIZE,  MEM_MAP_UDC_ES_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_DTSENC_P0,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_ENC_ES_OUT_BUF_SIZE,  MEM_MAP_ENC_ES_OUT_MAX_ACCESS_SIZE,  MEM_MAP_ENC_ES_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_AACENC_P0,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_ENC_ES_OUT_BUF_SIZE,  MEM_MAP_ENC_ES_OUT_MAX_ACCESS_SIZE,  MEM_MAP_ENC_ES_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

//                 +---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//                 | MS Mixer Module Memory Definition
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//                 | ID                        | IO TYPE             | BUF SIZE                    | ACCESS SIZE                        | AU SIZE                   | DEFAULT BUF SIZE                | DEFAULT ACCESS SIZE                | DEFAULT AU SIZE
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
ADEC_MODULE_MEM_DEF(ADEC_MODULE_MSSRC_D0,       ADEC_BUF_IO_OUTPUT,   MEM_MAP_DEC_PCM_OUT_BUF_SIZE, MEM_MAP_DEC_PCM_OUT_MAX_ACCESS_SIZE, MEM_MAP_DEC_PCM_OUT_AU_CNT, MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_MSSRC_D1,       ADEC_BUF_IO_OUTPUT,   MEM_MAP_DEC_PCM_OUT_BUF_SIZE, MEM_MAP_DEC_PCM_OUT_MAX_ACCESS_SIZE, MEM_MAP_DEC_PCM_OUT_AU_CNT, MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_MSSRC_D2,       ADEC_BUF_IO_OUTPUT,   MEM_MAP_DEC_PCM_OUT_BUF_SIZE, MEM_MAP_DEC_PCM_OUT_MAX_ACCESS_SIZE, MEM_MAP_DEC_PCM_OUT_AU_CNT, MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

//                 +---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//                 | Renderer Module Memory Definition
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//                 | ID                        | IO TYPE             | BUF SIZE                    | ACCESS SIZE                        | AU SIZE                   | DEFAULT BUF SIZE                | DEFAULT ACCESS SIZE                | DEFAULT AU SIZE
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMREN_D0,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_DEC_PCM_OUT_BUF_SIZE, MEM_MAP_DEC_PCM_OUT_MAX_ACCESS_SIZE, MEM_MAP_DEC_PCM_OUT_AU_CNT, MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMREN_P0,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCM_REN_OUT_BUF_SIZE, MEM_MAP_PCM_REN_OUT_MAX_ACCESS_SIZE, MEM_MAP_PCM_REN_OUT_AU_CNT, MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

//                 +---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//                 | PCMCVT(pcm converter) Module Memory Definition
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//                 | ID                        | IO TYPE             | BUF SIZE                    | ACCESS SIZE                        | AU SIZE                   | DEFAULT BUF SIZE                | DEFAULT ACCESS SIZE                | DEFAULT AU SIZE
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//for dsp0
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_D0,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_256_PCM_OUT_BUF_SIZE, MEM_MAP_256_PCM_OUT_MAX_ACCESS_SIZE, MEM_MAP_256_PCM_OUT_AU_CNT, MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_D1,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_256_PCM_OUT_BUF_SIZE, MEM_MAP_256_PCM_OUT_MAX_ACCESS_SIZE, MEM_MAP_256_PCM_OUT_AU_CNT, MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_D2,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_OUT_BUF_SIZE,  MEM_MAP_PCMCVT_OUT_MAX_ACCESS_SIZE,  MEM_MAP_PCMCVT_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_D3,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_OUT_BUF_SIZE,  MEM_MAP_PCMCVT_OUT_MAX_ACCESS_SIZE,  MEM_MAP_PCMCVT_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_D4,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_BUF_SIZE,      MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_D5,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_BUF_SIZE,      MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_D6,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_BUF_SIZE,      MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_D7,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_BUF_SIZE,      MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_D8,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_BUF_SIZE,      MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_D9,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_BUF_SIZE,      MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_D10,     ADEC_BUF_IO_OUTPUT,   MEM_MAP_256_PCM_OUT_BUF_SIZE, MEM_MAP_256_PCM_OUT_MAX_ACCESS_SIZE, MEM_MAP_256_PCM_OUT_AU_CNT, MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_D11,     ADEC_BUF_IO_OUTPUT,   MEM_MAP_256_PCM_OUT_BUF_SIZE, MEM_MAP_256_PCM_OUT_MAX_ACCESS_SIZE, MEM_MAP_256_PCM_OUT_AU_CNT, MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

//for dsp1
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_P0,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_BUF_SIZE,      MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_P1,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_BUF_SIZE,      MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_P2,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_BUF_SIZE,      MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_P3,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_BUF_SIZE,      MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_P4,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_BUF_SIZE,      MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_P5,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_BUF_SIZE,      MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_P6,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_BUF_SIZE,      MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_P7,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_BUF_SIZE,      MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_P8,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_BUF_SIZE,      MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_P9,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_BUF_SIZE,      MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_P10,     ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_BUF_SIZE,      MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_P11,     ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_BUF_SIZE,      MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_P12,     ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_BUF_SIZE,      MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_P13,     ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_BUF_SIZE,      MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_P14,     ADEC_BUF_IO_OUTPUT,   MEM_MAP_PCMCVT_BUF_SIZE,      MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

//                 +---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//                 | SOLA Module Memory Definition
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//                 | ID                        | IO TYPE             | BUF SIZE                    | ACCESS SIZE                        | AU SIZE                   | DEFAULT BUF SIZE                | DEFAULT ACCESS SIZE                | DEFAULT AU SIZE
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
ADEC_MODULE_MEM_DEF(ADEC_MODULE_SOLA_D0,        ADEC_BUF_IO_OUTPUT,   MEM_MAP_256_PCM_OUT_BUF_SIZE, MEM_MAP_256_PCM_OUT_MAX_ACCESS_SIZE, MEM_MAP_256_PCM_OUT_AU_CNT, MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_SOLA_D1,        ADEC_BUF_IO_OUTPUT,   MEM_MAP_256_PCM_OUT_BUF_SIZE, MEM_MAP_256_PCM_OUT_MAX_ACCESS_SIZE, MEM_MAP_256_PCM_OUT_AU_CNT, MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_SOLA_P0,        ADEC_BUF_IO_OUTPUT,   MEM_MAP_SOLA_BUF_SIZE,        MEM_MAP_SOLA_ACCESS_SIZE,            MEM_MAP_SOLA_AU_CNT,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_SOLA_P1,        ADEC_BUF_IO_OUTPUT,   MEM_MAP_SOLA_BUF_SIZE,        MEM_MAP_SOLA_ACCESS_SIZE,            MEM_MAP_SOLA_AU_CNT,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

//                 +---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//                 | Input Control Module Memory Definition
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//                 | ID                        | IO TYPE             | BUF SIZE                    | ACCESS SIZE                        | AU SIZE                   | DEFAULT BUF SIZE                | DEFAULT ACCESS SIZE                | DEFAULT AU SIZE
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//for dsp0
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_D0,   ADEC_BUF_IO_DELAY,    MEM_MAP_BEFORE_MIXER_BUF_SIZE, MEM_MAP_BEFORE_MIXER_MAX_ACCESS_SIZE, MEM_MAP_BEFORE_MIXER_AU_CNT, MEM_MAP_INPUTDELAY_8CH_BUF_SIZE,   MEM_MAP_256_PCM_OUT_MAX_ACCESS_SIZE, MEM_MAP_INPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_D1,   ADEC_BUF_IO_DELAY,    MEM_MAP_BEFORE_MIXER_BUF_SIZE, MEM_MAP_BEFORE_MIXER_MAX_ACCESS_SIZE, MEM_MAP_BEFORE_MIXER_AU_CNT, MEM_MAP_INPUTDELAY_8CH_BUF_SIZE,   MEM_MAP_256_PCM_OUT_MAX_ACCESS_SIZE, MEM_MAP_INPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_D2,   ADEC_BUF_IO_OUTPUT,   MEM_MAP_INPUTCTRL_BUF_SIZE,   MEM_MAP_INPUTCTRL_ACCESS_SIZE,       MEM_MAP_INPUTCTRL_AU_CNT,   MEM_MAP_INPUTDELAY_BUF_SIZE,          MEM_MAP_INPUTDELAY_ACCESS_SIZE,      MEM_MAP_INPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_D3,   ADEC_BUF_IO_OUTPUT,   MEM_MAP_INPUTCTRL_BUF_SIZE,   MEM_MAP_INPUTCTRL_ACCESS_SIZE,       MEM_MAP_INPUTCTRL_AU_CNT,   MEM_MAP_INPUTDELAY_BUF_SIZE,          MEM_MAP_INPUTDELAY_ACCESS_SIZE,      MEM_MAP_INPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_D4,   ADEC_BUF_IO_OUTPUT,   MEM_MAP_INPUTCTRL_BUF_SIZE,   MEM_MAP_INPUTCTRL_ACCESS_SIZE,       MEM_MAP_INPUTCTRL_AU_CNT,   MEM_MAP_INPUTDELAY_BUF_SIZE,          MEM_MAP_INPUTDELAY_ACCESS_SIZE,      MEM_MAP_INPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_D5,   ADEC_BUF_IO_OUTPUT,   MEM_MAP_INPUTCTRL_BUF_SIZE,   MEM_MAP_INPUTCTRL_ACCESS_SIZE,       MEM_MAP_INPUTCTRL_AU_CNT,   MEM_MAP_INPUTDELAY_BUF_SIZE,          MEM_MAP_INPUTDELAY_ACCESS_SIZE,      MEM_MAP_INPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_D6,   ADEC_BUF_IO_OUTPUT,   MEM_MAP_INPUTCTRL_BUF_SIZE,   MEM_MAP_INPUTCTRL_ACCESS_SIZE,       MEM_MAP_INPUTCTRL_AU_CNT,   MEM_MAP_INPUTDELAY_BUF_SIZE,          MEM_MAP_INPUTDELAY_ACCESS_SIZE,      MEM_MAP_INPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_D7,   ADEC_BUF_IO_OUTPUT,   MEM_MAP_INPUTCTRL_BUF_SIZE,   MEM_MAP_INPUTCTRL_ACCESS_SIZE,       MEM_MAP_INPUTCTRL_AU_CNT,   MEM_MAP_INPUTDELAY_BUF_SIZE,          MEM_MAP_INPUTDELAY_ACCESS_SIZE,      MEM_MAP_INPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_D8,   ADEC_BUF_IO_OUTPUT,   MEM_MAP_INPUTCTRL_BUF_SIZE,   MEM_MAP_INPUTCTRL_ACCESS_SIZE,       MEM_MAP_INPUTCTRL_AU_CNT,   MEM_MAP_INPUTDELAY_BUF_SIZE,          MEM_MAP_INPUTDELAY_ACCESS_SIZE,      MEM_MAP_INPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_D9,   ADEC_BUF_IO_OUTPUT,   MEM_MAP_INPUTCTRL_BUF_SIZE,   MEM_MAP_INPUTCTRL_ACCESS_SIZE,       MEM_MAP_INPUTCTRL_AU_CNT,   MEM_MAP_INPUTDELAY_BUF_SIZE,          MEM_MAP_INPUTDELAY_ACCESS_SIZE,      MEM_MAP_INPUTDELAY_AU_CNT)

//for dsp1
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_0,    ADEC_BUF_IO_DELAY,    MEM_MAP_INPUTCTRL_BUF_SIZE,   MEM_MAP_INPUTCTRL_ACCESS_SIZE,       MEM_MAP_INPUTCTRL_AU_CNT,   MEM_MAP_INPUTDELAY_BUF_SIZE,          MEM_MAP_INPUTDELAY_ACCESS_SIZE,      MEM_MAP_INPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_1,    ADEC_BUF_IO_DELAY,    MEM_MAP_INPUTCTRL_BUF_SIZE,   MEM_MAP_INPUTCTRL_ACCESS_SIZE,       MEM_MAP_INPUTCTRL_AU_CNT,   MEM_MAP_INPUTDELAY_BUF_SIZE,          MEM_MAP_INPUTDELAY_ACCESS_SIZE,      MEM_MAP_INPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_2,    ADEC_BUF_IO_OUTPUT,   MEM_MAP_INPUTCTRL_BUF_SIZE,   MEM_MAP_INPUTCTRL_ACCESS_SIZE,       MEM_MAP_INPUTCTRL_AU_CNT,   MEM_MAP_INPUTDELAY_BUF_SIZE,          MEM_MAP_INPUTDELAY_ACCESS_SIZE,      MEM_MAP_INPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_3,    ADEC_BUF_IO_OUTPUT,   MEM_MAP_INPUTCTRL_BUF_SIZE,   MEM_MAP_INPUTCTRL_ACCESS_SIZE,       MEM_MAP_INPUTCTRL_AU_CNT,   MEM_MAP_INPUTDELAY_BUF_SIZE,          MEM_MAP_INPUTDELAY_ACCESS_SIZE,      MEM_MAP_INPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_4,    ADEC_BUF_IO_OUTPUT,   MEM_MAP_INPUTCTRL_BUF_SIZE,   MEM_MAP_INPUTCTRL_ACCESS_SIZE,       MEM_MAP_INPUTCTRL_AU_CNT,   MEM_MAP_INPUTDELAY_BUF_SIZE,          MEM_MAP_INPUTDELAY_ACCESS_SIZE,      MEM_MAP_INPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_5,    ADEC_BUF_IO_OUTPUT,   MEM_MAP_INPUTCTRL_BUF_SIZE,   MEM_MAP_INPUTCTRL_ACCESS_SIZE,       MEM_MAP_INPUTCTRL_AU_CNT,   MEM_MAP_INPUTDELAY_BUF_SIZE,          MEM_MAP_INPUTDELAY_ACCESS_SIZE,      MEM_MAP_INPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_6,    ADEC_BUF_IO_OUTPUT,   MEM_MAP_INPUTCTRL_BUF_SIZE,   MEM_MAP_INPUTCTRL_ACCESS_SIZE,       MEM_MAP_INPUTCTRL_AU_CNT,   MEM_MAP_INPUTDELAY_BUF_SIZE,          MEM_MAP_INPUTDELAY_ACCESS_SIZE,      MEM_MAP_INPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_7,    ADEC_BUF_IO_OUTPUT,   MEM_MAP_INPUTCTRL_BUF_SIZE,   MEM_MAP_INPUTCTRL_ACCESS_SIZE,       MEM_MAP_INPUTCTRL_AU_CNT,   MEM_MAP_INPUTDELAY_BUF_SIZE,          MEM_MAP_INPUTDELAY_ACCESS_SIZE,      MEM_MAP_INPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_8,    ADEC_BUF_IO_OUTPUT,   MEM_MAP_INPUTCTRL_BUF_SIZE,   MEM_MAP_INPUTCTRL_ACCESS_SIZE,       MEM_MAP_INPUTCTRL_AU_CNT,   MEM_MAP_INPUTDELAY_BUF_SIZE,          MEM_MAP_INPUTDELAY_ACCESS_SIZE,      MEM_MAP_INPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_9,    ADEC_BUF_IO_OUTPUT,   MEM_MAP_INPUTCTRL_BUF_SIZE,   MEM_MAP_INPUTCTRL_ACCESS_SIZE,       MEM_MAP_INPUTCTRL_AU_CNT,   MEM_MAP_INPUTDELAY_BUF_SIZE,          MEM_MAP_INPUTDELAY_ACCESS_SIZE,      MEM_MAP_INPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_10,   ADEC_BUF_IO_DELAY,    MEM_MAP_INPUTCTRL_BUF_SIZE,   MEM_MAP_INPUTCTRL_ACCESS_SIZE,       MEM_MAP_INPUTCTRL_AU_CNT,   MEM_MAP_ES_INPUTDELAY_BUF_SIZE,       MEM_MAP_ES_INPUTDELAY_ACCESS_SIZE,   MEM_MAP_INPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_INPUTCTRL_11,   ADEC_BUF_IO_DELAY,    MEM_MAP_INPUTCTRL_BUF_SIZE,   MEM_MAP_INPUTCTRL_ACCESS_SIZE,       MEM_MAP_INPUTCTRL_AU_CNT,   MEM_MAP_ES_INPUTDELAY_BUF_SIZE,       MEM_MAP_ES_INPUTDELAY_ACCESS_SIZE,   MEM_MAP_INPUTDELAY_AU_CNT)

//                 +---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//                 | Mixer Module Memory Definition
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//                 | ID                        | IO TYPE             | BUF SIZE                    | ACCESS SIZE                        | AU SIZE                   | DEFAULT BUF SIZE                | DEFAULT ACCESS SIZE                | DEFAULT AU SIZE
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
// for dsp0
ADEC_MODULE_MEM_DEF(ADEC_MODULE_MIX_D0,         ADEC_BUF_IO_OUTPUT,   MEM_MAP_BEFORE_MIXER_BUF_SIZE, MEM_MAP_BEFORE_MIXER_MAX_ACCESS_SIZE, MEM_MAP_BEFORE_MIXER_AU_CNT, MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_MIX_D1,         ADEC_BUF_IO_OUTPUT,   MEM_MAP_256_PCM_OUT_BUF_SIZE, MEM_MAP_256_PCM_OUT_MAX_ACCESS_SIZE, MEM_MAP_256_PCM_OUT_AU_CNT, MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_MIX_D2,         ADEC_BUF_IO_OUTPUT,   MEM_MAP_MIX_BUF_SIZE,         MEM_MAP_MIX_ACCESS_SIZE,             MEM_MAP_MIX_AU_CNT,         MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

// for dsp1
ADEC_MODULE_MEM_DEF(ADEC_MODULE_MIX_0,          ADEC_BUF_IO_OUTPUT,   MEM_MAP_MIX_BUF_SIZE,         MEM_MAP_MIX_ACCESS_SIZE,             MEM_MAP_MIX_AU_CNT,         MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_MIX_1,          ADEC_BUF_IO_OUTPUT,   MEM_MAP_MIX_BUF_SIZE,         MEM_MAP_MIX_ACCESS_SIZE,             MEM_MAP_MIX_AU_CNT,         MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

//                 +---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//                 | SE(Sound Engine) Module Memory Definition
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//                 | ID                        | IO TYPE             | BUF SIZE                    | ACCESS SIZE                        | AU SIZE                   | DEFAULT BUF SIZE                | DEFAULT ACCESS SIZE                | DEFAULT AU SIZE
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
ADEC_MODULE_MEM_DEF(ADEC_MODULE_SE,             ADEC_BUF_IO_OUTPUT,   MEM_MAP_SE_BUF_SIZE,          MEM_MAP_SE_ACCESS_SIZE,              MEM_MAP_SE_AU_CNT,          MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_SE_0,           ADEC_BUF_IO_OUTPUT,   MEM_MAP_SE_BUF_SIZE,          MEM_MAP_SE_ACCESS_SIZE,              MEM_MAP_SE_AU_CNT,          MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_SE_1,           ADEC_BUF_IO_OUTPUT,   MEM_MAP_SE_BUF_SIZE,          MEM_MAP_SE_ACCESS_SIZE,              MEM_MAP_SE_AU_CNT,          MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

//                 +---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//                 | DAP(Dolby Audio Processing) Module Memory Definition
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//                 | ID                        | IO TYPE             | BUF SIZE                    | ACCESS SIZE                        | AU SIZE                   | DEFAULT BUF SIZE                | DEFAULT ACCESS SIZE                | DEFAULT AU SIZE
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
ADEC_MODULE_MEM_DEF(ADEC_MODULE_DAP,            ADEC_BUF_IO_OUTPUT,   MEM_MAP_DAP_BUF_SIZE,         MEM_MAP_DAP_ACCESS_SIZE,             MEM_MAP_DAP_AU_CNT,         MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

//                 +---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//                 | DTS VirtualX Module Memory Definition
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//                 | ID                        | IO TYPE             | BUF SIZE                    | ACCESS SIZE                        | AU SIZE                   | DEFAULT BUF SIZE                | DEFAULT ACCESS SIZE                | DEFAULT AU SIZE
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
ADEC_MODULE_MEM_DEF(ADEC_MODULE_DTSVIRTUALX,    ADEC_BUF_IO_OUTPUT,   MEM_MAP_DTSVIRTUALX_BUF_SIZE, MEM_MAP_DTSVIRTUALX_ACCESS_SIZE,     MEM_MAP_DTSVIRTUALX_AU_CNT, MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

//                 +---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//                 | Output Ctrl Module Memory Definition
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//                 | ID                        | IO TYPE             | BUF SIZE                    | ACCESS SIZE                        | AU SIZE                   | DEFAULT BUF SIZE                | DEFAULT ACCESS SIZE                | DEFAULT AU SIZE
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
ADEC_MODULE_MEM_DEF(ADEC_MODULE_OUT_CTRL_SPK,   ADEC_BUF_IO_DELAY,    (MEM_MAP_SPK_OUTCTRL_BUF_SIZE*2), MEM_MAP_SPK_OUTCTRL_ACCESS_SIZE,     MEM_MAP_SPK_OUTCTRL_AU_CNT, MEM_MAP_SPK_OUTPUTDELAY_BUF_SIZE, MEM_MAP_SPK_OUTPUTDELAY_ACCESS_SIZE, MEM_MAP_SPK_OUTPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_OUT_CTRL_HP,    ADEC_BUF_IO_DELAY,    MEM_MAP_OUTCTRL_BUF_SIZE,     MEM_MAP_OUTCTRL_ACCESS_SIZE,         MEM_MAP_OUTCTRL_AU_CNT,     MEM_MAP_OUTPUTDELAY_BUF_SIZE,     MEM_MAP_OUTPUTDELAY_ACCESS_SIZE,     MEM_MAP_OUTPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_OUT_CTRL_IEC,   ADEC_BUF_IO_DELAY,    MEM_MAP_OUTCTRL_BUF_SIZE,     MEM_MAP_OUTCTRL_ACCESS_SIZE,         MEM_MAP_OUTCTRL_AU_CNT,     MEM_MAP_OUTPUTDELAY_BUF_SIZE,     MEM_MAP_OUTPUTDELAY_ACCESS_SIZE,     MEM_MAP_OUTPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_OUT_CTRL_ARC,   ADEC_BUF_IO_DELAY,    MEM_MAP_OUTCTRL_BUF_SIZE,     MEM_MAP_OUTCTRL_ACCESS_SIZE,         MEM_MAP_OUTCTRL_AU_CNT,     MEM_MAP_OUTPUTDELAY_BUF_SIZE,     MEM_MAP_OUTPUTDELAY_ACCESS_SIZE,     MEM_MAP_OUTPUTDELAY_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_ESOUT_CTRL_IEC, ADEC_BUF_IO_DELAY, (MEM_MAP_ES_OUTCTRL_BUF_SIZE*1), MEM_MAP_ES_OUTCTRL_ACCESS_SIZE,      MEM_MAP_ES_OUTCTRL_AU_CNT,  MEM_MAP_ES_SPDIF_OUTDLY_BUF_SIZE, MEM_MAP_ES_OUTPUTDELAY_ACCESS_SIZE,  475)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_ESOUT_CTRL_ARC, ADEC_BUF_IO_DELAY, (MEM_MAP_ES_OUTCTRL_BUF_SIZE*16), MEM_MAP_ES_OUTCTRL_ACCESS_SIZE,      (MEM_MAP_ES_OUTCTRL_AU_CNT*16),  MEM_MAP_ES_ARC_OUTDLY_BUF_SIZE,   MEM_MAP_ES_OUTPUTDELAY_ACCESS_SIZE,  1600)
// ESOUT_CTRL_IEC (DELAY_BUF_AU_CNT): (Max) 500(msec) * 48(KHz) * 2(Channel) * 4(BPS) / 2(ES_DATA_SIZE = PCM / 2) / 256(AU_SIZE) = 375
// ESOUT_CTRL_ARC (DELAY_BUF_AU_CNT): (Max) 500(msec) * 48(KHz) * 2(Channel) * 4(BPS) / 2(ES_DATA_SIZE = PCM / 2) * 4(DDP = DD * 4) / 256(AU_SIZE) = 1500

ADEC_MODULE_MEM_DEF(ADEC_MODULE_DTO_0,          ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_DTO_1,          ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_DTO_2,          ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_DTO_3,          ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

ADEC_MODULE_MEM_DEF(ADEC_MODULE_CTRLSRC_D0,     ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_CTRLSRC_D1,     ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_CTRLSRC_P0,     ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_CTRLSRC_P1,     ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_CTRLSRC_P2,     ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_CTRLSRC_P3,     ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

//                 +---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//                 | RTS Module Memory Definition
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//                 | ID                        | IO TYPE             | BUF SIZE                    | ACCESS SIZE                        | AU SIZE                   | DEFAULT BUF SIZE                | DEFAULT ACCESS SIZE                | DEFAULT AU SIZE
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
ADEC_MODULE_MEM_DEF(ADEC_MODULE_RTS_D0,         ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_RTS_D1,         ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_RTS_0,          ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_RTS_1,          ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

//                 +---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//                 | Sink Module Memory Definition
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//                 | ID                        | IO TYPE             | BUF SIZE                    | ACCESS SIZE                        | AU SIZE                   | DEFAULT BUF SIZE                | DEFAULT ACCESS SIZE                | DEFAULT AU SIZE
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
ADEC_MODULE_MEM_DEF(ADEC_MODULE_OUT_PCM,        ADEC_BUF_IO_INPUT,    0x40000,                      MEM_DEFAULT_MAX_ACCESS_SIZE,         4,                          MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_OUT_PCMSUB,     ADEC_BUF_IO_INPUT,    0x40000,                      MEM_DEFAULT_MAX_ACCESS_SIZE,         4,                          MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_OUT_SPDIF,      ADEC_BUF_IO_INPUT,    0x40000,                      MEM_DEFAULT_MAX_ACCESS_SIZE,         4,                          MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_OUT_ARC,        ADEC_BUF_IO_INPUT,    0x40000,                      MEM_DEFAULT_MAX_ACCESS_SIZE,         4,                          MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_FS23TIMER,      ADEC_BUF_IO_NOT_DEF,  MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

// For test. DSP0 PCM/SPDIF out.
ADEC_MODULE_MEM_DEF(ADEC_MODULE_OUT_PCM_0,      ADEC_BUF_IO_INPUT,    MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_OUT_SPDIF_0,    ADEC_BUF_IO_INPUT,    MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

//                 +---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//                 | BYPASS Module Memory Definition
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//                 | ID                        | IO TYPE             | BUF SIZE                    | ACCESS SIZE                        | AU SIZE                   | DEFAULT BUF SIZE                | DEFAULT ACCESS SIZE                | DEFAULT AU SIZE
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
ADEC_MODULE_MEM_DEF(ADEC_MODULE_BYPASS_D0,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_BYPASS_OUT_BUF_SIZE,  MEM_MAP_BYPASS_OUT_MAX_ACCESS_SIZE,  MEM_MAP_BYPASS_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_BYPASS_D1,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_BYPASS_OUT_BUF_SIZE,  MEM_MAP_BYPASS_OUT_MAX_ACCESS_SIZE,  MEM_MAP_BYPASS_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_BYPASS_D2,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_BYPASS_OUT_BUF_SIZE,  MEM_MAP_BYPASS_OUT_MAX_ACCESS_SIZE,  MEM_MAP_BYPASS_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_BYPASS_D3,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_BYPASS_OUT_BUF_SIZE,  MEM_MAP_BYPASS_OUT_MAX_ACCESS_SIZE,  MEM_MAP_BYPASS_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_BYPASS_D4,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_BYPASS_OUT_BUF_SIZE,  MEM_MAP_BYPASS_OUT_MAX_ACCESS_SIZE,  MEM_MAP_BYPASS_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_BYPASS_D5,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_BYPASS_OUT_BUF_SIZE,  MEM_MAP_BYPASS_OUT_MAX_ACCESS_SIZE,  MEM_MAP_BYPASS_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_BYPASS_D6,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_BYPASS_OUT_BUF_SIZE,  MEM_MAP_BYPASS_OUT_MAX_ACCESS_SIZE,  MEM_MAP_BYPASS_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_BYPASS_D7,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_BYPASS_OUT_BUF_SIZE,  MEM_MAP_BYPASS_OUT_MAX_ACCESS_SIZE,  MEM_MAP_BYPASS_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

ADEC_MODULE_MEM_DEF(ADEC_MODULE_BYPASS_P0,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_DEF_BUF_SIZE,         MEM_MAP_DEF_ACCESS_SIZE,             MEM_MAP_DEF_AU_CNT,         MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_BYPASS_P1,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_DEF_BUF_SIZE,         MEM_MAP_DEF_ACCESS_SIZE,             MEM_MAP_DEF_AU_CNT,         MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

//                 +---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//                 | External Buffer Module Memory Definition
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//                 | ID                        | IO TYPE             | BUF SIZE                    | ACCESS SIZE                        | AU SIZE                   | DEFAULT BUF SIZE                | DEFAULT ACCESS SIZE                | DEFAULT AU SIZE
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
ADEC_MODULE_MEM_DEF(ADEC_MODULE_EXT_BUF_0,      ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_EXT_BUF_1,      ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_EXT_BUF_2,      ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_EXT_BUF_3,      ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_EXT_BUF_4,      ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_EXT_BUF_5,      ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_EXT_BUF_6,      ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_EXT_BUF_7,      ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_EXT_BUF_8,      ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_EXT_BUF_9,      ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_EXT_BUF_10,     ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_EXT_BUF_11,     ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_EXT_BUF_12,     ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_EXT_BUF_13,     ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_EXT_BUF_14,     ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

ADEC_MODULE_MEM_DEF(ADEC_MODULE_BYPASS_TEST,    ADEC_BUF_IO_OUTPUT,   MEM_MAP_BYPASS_OUT_BUF_SIZE,  MEM_MAP_BYPASS_OUT_MAX_ACCESS_SIZE,  MEM_MAP_BYPASS_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCMCVT_TEST,    ADEC_BUF_IO_OUTPUT,   (MEM_MAP_PCMCVT_BUF_SIZE*4),  MEM_MAP_PCMCVT_ACCESS_SIZE,          MEM_MAP_PCMCVT_AU_CNT,      MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_SIN_GEN,        ADEC_BUF_IO_OUTPUT,   MEM_MAP_SIN_GEN_BUF_SIZE,     MEM_MAP_SIN_GEN_MAX_ACCESS_SIZE,     MEM_MAP_SIN_GEN_OUT_AU_CNT, MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_PCM_OUT,        ADEC_BUF_IO_DELAY,    MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_MAP_PCM_OUT_BUF_SIZE,         MEM_MAP_PCM_OUT_MAX_ACCESS_SIZE,     MEM_MAP_PCM_OUT_OUT_AU_CNT)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_FILE_DUMP,      ADEC_BUF_IO_INPUT,    MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

//                 +---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//                 | GLUE Module Memory Definition
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//                 | ID                        | IO TYPE             | BUF SIZE                    | ACCESS SIZE                        | AU SIZE                   | DEFAULT BUF SIZE                | DEFAULT ACCESS SIZE                | DEFAULT AU SIZE
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
ADEC_MODULE_MEM_DEF(ADEC_MODULE_GLUE_D0,        ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_GLUE_D1,        ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_GLUE_D2,        ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_GLUE_D3,        ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_GLUE_D4,        ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_GLUE_D5,        ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_GLUE_D6,        ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_GLUE_D7,        ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

ADEC_MODULE_MEM_DEF(ADEC_MODULE_GLUE_P0,        ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_GLUE_P1,        ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_GLUE_P2,        ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_GLUE_P3,        ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_GLUE_P4,        ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_GLUE_P5,        ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_GLUE_P6,        ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_GLUE_P7,        ADEC_BUF_IO_OUTPUT,   MEM_SIZE_IS_NOT_DEF,          MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF,        MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)

//                 +---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//                 | AISOUND Module Memory Definition
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
//                 | ID                        | IO TYPE             | BUF SIZE                    | ACCESS SIZE                        | AU SIZE                   | DEFAULT BUF SIZE                | DEFAULT ACCESS SIZE                | DEFAULT AU SIZE
//                 +---------------------------+---------------------+-----------------------------+------------------------------------+------------------------------------------------------------------------------------------------------------------------------------
ADEC_MODULE_MEM_DEF(ADEC_MODULE_AISOUND,        ADEC_BUF_IO_OUTPUT,   MEM_MAP_AISOUND_BUF_SIZE,     MEM_MAP_AISOUND_ACCESS_SIZE,         MEM_MAP_AISOUND_AU_CNT,     MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
ADEC_MODULE_MEM_DEF(ADEC_MODULE_MATENC_P1,      ADEC_BUF_IO_OUTPUT,   MEM_MAP_UDC_ES_OUT_BUF_SIZE,  MEM_MAP_UDC_ES_OUT_MAX_ACCESS_SIZE,  MEM_MAP_UDC_ES_OUT_AU_CNT,  MEM_SIZE_IS_NOT_DEF,              MEM_SIZE_IS_NOT_DEF,                 MEM_SIZE_IS_NOT_DEF)
//#endif //__ADEC_MODULE_MEM_DEF_H__
/** @} */

