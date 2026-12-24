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
 *  @file adec_module_def.h
 *
 *
 *  @author     Jung, Kyung Soon (kyungsoon.jung@leg.com)
 *  @version    0.0.1
 *  @date       2012-03-19
 *  @note
 *  @see        http://www.lge.com
 *  @addtogroup ADEC_COMMON
 *  @{
 */


/******************************************************************************
  Header File Guarder
 ******************************************************************************/
// This file should not use header guard
//#ifndef __ADEC_MODULE_DEF_H__
//#define __ADEC_MODULE_DEF_H__


/*-----------------------------------------------------------------------------
 * Should Define ADEC_MODULE_DEF(__MODULE_ID, \
 *                               __MODULE_NAME, \
 *                               __MODULE_TYPE,\
 *                               __LOCATION, \
 *                               __NUM_IN, \
 *                               __NUM_OUT,\
 *                               ...)
 *
 * Should Define __BUF_END
 -----------------------------------------------------------------------------*/
#ifndef ADEC_MODULE_DEF
#define ADEC_MODULE_DEF(...)
#endif
#ifndef __BUF_END
#define __BUF_END(...) ADEC_BUF_NOT_DEF
#endif

//             +--------------------------------------------------------------------------------------------------------
//             | Manager Module Definition
//             +------------------------+-----------+-----------------------+---------------+---------------------------
//             | ID                     | NAME      | TYPE                  | LOCATION      | BUFFERS
//             +------------------------+-----------+-----------------------+---------------+---------------------------
ADEC_MODULE_DEF(ADEC_MODULE_MAN_ARM,        "ARM MAN",      ADEC_MOD_TYPE_MANAGER,      ADEC_CORE_ARM,  0, 0, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_MAN_DSP0,       "DSP0_MAN",     ADEC_MOD_TYPE_MANAGER,      ADEC_CORE_DSP0, 0, 0, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_MAN_DSP1,       "DSP1_MAN",     ADEC_MOD_TYPE_MANAGER,      ADEC_CORE_DSP1, 0, 0, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_DBG_DSP0,       "DSP0_DBG",     ADEC_MOD_TYPE_MANAGER,      ADEC_CORE_DSP0, 0, 0, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_DBG_DSP1,       "DSP1_DBG",     ADEC_MOD_TYPE_MANAGER,      ADEC_CORE_DSP1, 0, 0, __BUF_END())

ADEC_MODULE_DEF(ADEC_MODULE_IMC_DSP0,       "IMC_DSP0",     ADEC_MOD_TYPE_MANAGER,      ADEC_CORE_DSP0, 0, 0, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_IMC_DSP1,       "IMC_DSP1",     ADEC_MOD_TYPE_MANAGER,      ADEC_CORE_DSP1, 0, 0, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_IMC_ARM,        "IMC_ARM",      ADEC_MOD_TYPE_MANAGER,      ADEC_CORE_ARM,  0, 0, __BUF_END())

ADEC_MODULE_DEF(ADEC_MODULE_BUF_MAN_ARM,    "BUF_MAN_ARM",  ADEC_MOD_TYPE_MANAGER,      ADEC_CORE_ARM,  0, 0, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_BUF_MAN_DSP0,   "BUF_MAN_DSP0", ADEC_MOD_TYPE_MANAGER,      ADEC_CORE_DSP0, 0, 0, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_BUF_MAN_DSP1,   "BUF_MAN_DSP1", ADEC_MOD_TYPE_MANAGER,      ADEC_CORE_DSP1, 0, 0, __BUF_END())

//             +--------------------------------------------------------------------------------------------------------
//             | Source Module Definition
//             +------------------------+-----------+-----------------------+---------------+---------------------------
//             | ID                     | NAME      | TYPE                  | LOCATION      | BUFFERS
//             +------------------------+-----------+-----------------------+---------------+---------------------------
ADEC_MODULE_DEF(ADEC_MODULE_TP_IN_0,        "TP_IN_0",      ADEC_MOD_TYPE_SOURCE,       ADEC_CORE_DSP0, 0, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_TP_IN_1,        "TP_IN_1",      ADEC_MOD_TYPE_SOURCE,       ADEC_CORE_DSP0, 0, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_SIF_IN,         "SIF_IN",       ADEC_MOD_TYPE_SOURCE,       ADEC_CORE_DSP0, 0, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_AAD_IN,         "AAD_IN",       ADEC_MOD_TYPE_SOURCE,       ADEC_CORE_DSP0, 0, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_HDMI_IN_0,      "HDMI_IN_0",    ADEC_MOD_TYPE_SOURCE,       ADEC_CORE_DSP0, 0, 2, ADEC_BUF_MULTI_SINK, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_HDMI_IN_1,      "HDMI_IN_1",    ADEC_MOD_TYPE_SOURCE,       ADEC_CORE_DSP0, 0, 2, ADEC_BUF_MULTI_SINK, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_ADC_IN,         "ADC_IN",       ADEC_MOD_TYPE_SOURCE,       ADEC_CORE_DSP0, 0, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_I2S_IN_0,       "I2S_IN_0",     ADEC_MOD_TYPE_SOURCE,       ADEC_CORE_DSP0, 0, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_I2S_IN_1,       "I2S_IN_1",     ADEC_MOD_TYPE_SOURCE,       ADEC_CORE_DSP0, 0, 1, ADEC_BUF_MULTI_SINK, __BUF_END())

//             +--------------------------------------------------------------------------------------------------------
//             | Reformatter Module Definition
//             +------------------------+-----------+-----------------------+---------------+---------------------------
//             | ID                     | NAME      | TYPE                  | LOCATION      | BUFFERS
//             +------------------------+-----------+-----------------------+---------------+---------------------------
ADEC_MODULE_DEF(ADEC_MODULE_REFORM_0,       "REFORM_0",     ADEC_MOD_TYPE_REFOMATTER,   ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_REFORM_1,       "REFORM_1",     ADEC_MOD_TYPE_REFOMATTER,   ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_REFORM_2,       "REFORM_2",     ADEC_MOD_TYPE_REFOMATTER,   ADEC_CORE_ARM,  1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_REFORM_3,       "REFORM_3",     ADEC_MOD_TYPE_REFOMATTER,   ADEC_CORE_ARM,  1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())

//             +--------------------------------------------------------------------------------------------------------
//             | Codec Module Definition
//             +------------------------+-----------+-----------------------+---------------+---------------------------
//             | ID                     | NAME      | TYPE                  | LOCATION      | BUFFERS
//             +------------------------+-----------+-----------------------+---------------+---------------------------
ADEC_MODULE_DEF(ADEC_MODULE_DEC_0,          "DEC_0",        ADEC_MOD_TYPE_DECODER,      ADEC_CORE_DSP0, 1, 2, ADEC_BUF_MULTI_SINK, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_DEC_1,          "DEC_1",        ADEC_MOD_TYPE_DECODER,      ADEC_CORE_DSP0, 1, 2, ADEC_BUF_MULTI_SINK, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_DEC_2,          "DEC_2",        ADEC_MOD_TYPE_DECODER,      ADEC_CORE_ARM,  1, 2, ADEC_BUF_MULTI_SINK, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_DEC_3,          "DEC_3",        ADEC_MOD_TYPE_DECODER,      ADEC_CORE_ARM,  1, 2, ADEC_BUF_MULTI_SINK, ADEC_BUF_MULTI_SINK, __BUF_END())

//             +--------------------------------------------------------------------------------------------------------
//             | Encoder Module Definition
//             +------------------------+-----------+-----------------------+---------------+---------------------------
//             | ID                     | NAME      | TYPE                  | LOCATION      | BUFFERS
//             +------------------------+-----------+-----------------------+---------------+---------------------------
ADEC_MODULE_DEF(ADEC_MODULE_ENC_0,          "ENC_0",        ADEC_MOD_TYPE_ENCODER,      ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_ENC_1,          "ENC_1",        ADEC_MOD_TYPE_ENCODER,      ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())

ADEC_MODULE_DEF(ADEC_MODULE_ENC_P0,         "ENC_P0",       ADEC_MOD_TYPE_ENCODER,      ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_MATENC_P0,      "MATENC_P0",    ADEC_MOD_TYPE_ENCODER,      ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_DTSENC_P0,      "DTSENC_P0",    ADEC_MOD_TYPE_ENCODER,      ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_AACENC_P0,      "AACENC_P0",    ADEC_MOD_TYPE_ENCODER,      ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())

//             +--------------------------------------------------------------------------------------------------------
//             | MS SRC Module Definition
//             +------------------------+-----------+-----------------------+---------------+---------------------------
//             | ID                     | NAME      | TYPE                  | LOCATION      | BUFFERS
//             +------------------------+-----------+-----------------------+---------------+---------------------------
ADEC_MODULE_DEF(ADEC_MODULE_MSSRC_D0,       "MSSRC_0",      ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_MSSRC_D1,       "MSSRC_1",      ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_MSSRC_D2,       "MSSRC_2",      ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())

//             +--------------------------------------------------------------------------------------------------------
//             | Renderer Module Definition
//             +------------------------+-----------+-----------------------+---------------+---------------------------
//             | ID                     | NAME      | TYPE                  | LOCATION      | BUFFERS
//             +------------------------+-----------+-----------------------+---------------+---------------------------
ADEC_MODULE_DEF(ADEC_MODULE_PCMREN_D0,      "PCMREN_D0",    ADEC_MOD_TYPE_RENDERER,     ADEC_CORE_DSP0, 1, 4, ADEC_BUF_MULTI_SINK, ADEC_BUF_MULTI_SINK, ADEC_BUF_MULTI_SINK, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMREN_P0,      "PCMREN_P0",    ADEC_MOD_TYPE_RENDERER,     ADEC_CORE_DSP1, 1, 4, ADEC_BUF_MULTI_SINK, ADEC_BUF_MULTI_SINK, ADEC_BUF_MULTI_SINK, ADEC_BUF_MULTI_SINK, __BUF_END())

//             +--------------------------------------------------------------------------------------------------------
//             | PCMCVT(pcm converter) Module Definition
//             +------------------------+-----------+-----------------------+---------------+---------------------------
//             | ID                     | NAME      | TYPE                  | LOCATION      | BUFFERS
//             +------------------------+-----------+-----------------------+---------------+---------------------------
//for dsp0
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_D0,      "PCMCVT_D0",    ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_D1,      "PCMCVT_D1",    ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_D2,      "PCMCVT_D2",    ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_D3,      "PCMCVT_D3",    ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_D4,      "PCMCVT_D4",    ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_D5,      "PCMCVT_D5",    ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_D6,      "PCMCVT_D6",    ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_D7,      "PCMCVT_D7",    ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_D8,      "PCMCVT_D8",    ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_D9,      "PCMCVT_D9",    ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_D10,     "PCMCVT_D10",   ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_D11,     "PCMCVT_D11",   ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())

//for dsp1
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_P0,      "PCMCVT_P0",    ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_P1,      "PCMCVT_P1",    ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_P2,      "PCMCVT_P2",    ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_P3,      "PCMCVT_P3",    ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_P4,      "PCMCVT_P4",    ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_P5,      "PCMCVT_P5",    ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_P6,      "PCMCVT_P6",    ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_P7,      "PCMCVT_P7",    ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_P8,      "PCMCVT_P8",    ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_P9,      "PCMCVT_P9",    ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_P10,     "PCMCVT_P10",   ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_P11,     "PCMCVT_P11",   ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_P12,     "PCMCVT_P12",   ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_P13,     "PCMCVT_P13",   ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_P14,     "PCMCVT_P14",   ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())

//             +--------------------------------------------------------------------------------------------------------
//             | SOLA Module Definition
//             +------------------------+-----------+-----------------------+---------------+---------------------------
//             | ID                     | NAME      | TYPE                  | LOCATION      | BUFFERS
//             +------------------------+-----------+-----------------------+---------------+---------------------------
ADEC_MODULE_DEF(ADEC_MODULE_SOLA_D0,        "SOLA_D0",      ADEC_MOD_TYPE_SOLA,         ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_SOLA_D1,        "SOLA_D1",      ADEC_MOD_TYPE_SOLA,         ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_SOLA_P0,        "SOLA_P0",      ADEC_MOD_TYPE_SOLA,         ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_SOLA_P1,        "SOLA_P1",      ADEC_MOD_TYPE_SOLA,         ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())

//             +--------------------------------------------------------------------------------------------------------
//             | Input Control Module Definition
//             +------------------------+-----------+-----------------------+---------------+---------------------------
//             | ID                     | NAME      | TYPE                  | LOCATION      | BUFFERS
//             +------------------------+-----------+-----------------------+---------------+---------------------------
// for dsp0
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_D0,   "INCTRL_D0",    ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_D1,   "INCTRL_D1",    ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_D2,   "INCTRL_D2",    ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_D3,   "INCTRL_D3",    ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_D4,   "INCTRL_D4",    ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_D5,   "INCTRL_D5",    ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_D6,   "INCTRL_D6",    ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_D7,   "INCTRL_D7",    ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_D8,   "INCTRL_D8",    ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_D9,   "INCTRL_D9",    ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())

// for dsp1
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_0,    "INCTRL_0",     ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_1,    "INCTRL_1",     ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_2,    "INCTRL_2",     ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_3,    "INCTRL_3",     ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_4,    "INCTRL_4",     ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_5,    "INCTRL_5",     ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_6,    "INCTRL_6",     ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_7,    "INCTRL_7",     ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_8,    "INCTRL_8",     ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_9,    "INCTRL_9",     ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_10,   "INCTRL_10",    ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_INPUTCTRL_11,   "INCTRL_11",    ADEC_MOD_TYPE_INPUTCTRL,    ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())

//             +--------------------------------------------------------------------------------------------------------
//             | Mixer Module Definition
//             +------------------------+-----------+-----------------------+---------------+---------------------------
//             | ID                     | NAME      | TYPE                  | LOCATION      | BUFFERS
//             +------------------------+-----------+-----------------------+---------------+---------------------------
// for dsp0
ADEC_MODULE_DEF(ADEC_MODULE_MIX_D0,         "AD_MIX",       ADEC_MOD_TYPE_MIXER,        ADEC_CORE_DSP0,  3, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_MIX_D1,         "SYS_MIX",      ADEC_MOD_TYPE_MIXER,        ADEC_CORE_DSP0,  3, 2, ADEC_BUF_MULTI_SINK, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_MIX_D2,         "MIX_D2",       ADEC_MOD_TYPE_MIXER,        ADEC_CORE_DSP0, 10, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
// for dsp1
ADEC_MODULE_DEF(ADEC_MODULE_MIX_0,          "MIX_0",        ADEC_MOD_TYPE_MIXER,        ADEC_CORE_DSP1, 10, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_MIX_1,          "MIX_1",        ADEC_MOD_TYPE_MIXER,        ADEC_CORE_DSP1, 10, 1, ADEC_BUF_MULTI_SINK, __BUF_END())

//             +--------------------------------------------------------------------------------------------------------
//             | SE(Sound Engine) Module Definition
//             +------------------------+-----------+-----------------------+---------------+---------------------------
//             | ID                     | NAME      | TYPE                  | LOCATION      | BUFFERS
//             +------------------------+-----------+-----------------------+---------------+---------------------------
ADEC_MODULE_DEF(ADEC_MODULE_SE,             "SE",           ADEC_MOD_TYPE_SE,           ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_SE_0,           "SE_0",         ADEC_MOD_TYPE_SE,           ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_SE_1,           "SE_1",         ADEC_MOD_TYPE_SE,           ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())


//             +--------------------------------------------------------------------------------------------------------
//             | DAP(Dolby Audio Processing) Module Definition
//             +------------------------+-----------+-----------------------+---------------+---------------------------
//             | ID                     | NAME      | TYPE                  | LOCATION      | BUFFERS
//             +------------------------+-----------+-----------------------+---------------+---------------------------
ADEC_MODULE_DEF(ADEC_MODULE_DAP,            "DAP",          ADEC_MOD_TYPE_DAP,          ADEC_CORE_DSP1, 1, 2, ADEC_BUF_MULTI_SINK, __BUF_END())

//             +--------------------------------------------------------------------------------------------------------
//             | DTS VIrtualX Module Definition
//             +------------------------+-----------+-----------------------+---------------+---------------------------
//             | ID                     | NAME      | TYPE                  | LOCATION      | BUFFERS
//             +------------------------+-----------+-----------------------+---------------+---------------------------
ADEC_MODULE_DEF(ADEC_MODULE_DTSVIRTUALX,    "DTSVIRTUALX",  ADEC_MOD_TYPE_DTSVIRTUALX,  ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())

//             +--------------------------------------------------------------------------------------------------------
//             | Output Ctrl Module Definition
//             +------------------------+-----------+-----------------------+---------------+---------------------------
//             | ID                     | NAME      | TYPE                  | LOCATION      | BUFFERS
//             +------------------------+-----------+-----------------------+---------------+---------------------------
ADEC_MODULE_DEF(ADEC_MODULE_OUT_CTRL_SPK,   "OUT_SPK",      ADEC_MOD_TYPE_OUTCTRL,      ADEC_CORE_DSP1, 1, 2, ADEC_BUF_MULTI_SINK, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_OUT_CTRL_HP,    "OUT_HP",       ADEC_MOD_TYPE_OUTCTRL,      ADEC_CORE_DSP1, 1, 2, ADEC_BUF_MULTI_SINK, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_OUT_CTRL_IEC,   "OUT_IEC",      ADEC_MOD_TYPE_OUTCTRL,      ADEC_CORE_DSP1, 1, 2, ADEC_BUF_MULTI_SINK, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_OUT_CTRL_ARC,   "OUT_ARC",      ADEC_MOD_TYPE_OUTCTRL,      ADEC_CORE_DSP1, 1, 2, ADEC_BUF_MULTI_SINK, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_ESOUT_CTRL_IEC, "OUTES_IEC",    ADEC_MOD_TYPE_ESOUTCTRL,    ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_ESOUT_CTRL_ARC, "OUTES_ARC",    ADEC_MOD_TYPE_ESOUTCTRL,    ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())

ADEC_MODULE_DEF(ADEC_MODULE_DTO_0,          "DTO_0",        ADEC_MOD_TYPE_DTOCTRL,      ADEC_CORE_DSP1, 0, 0, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_DTO_1,          "DTO_1",        ADEC_MOD_TYPE_DTOCTRL,      ADEC_CORE_DSP1, 0, 0, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_DTO_2,          "DTO_2",        ADEC_MOD_TYPE_DTOCTRL,      ADEC_CORE_DSP1, 0, 0, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_DTO_3,          "DTO_3",        ADEC_MOD_TYPE_DTOCTRL,      ADEC_CORE_DSP1, 0, 0, __BUF_END())

ADEC_MODULE_DEF(ADEC_MODULE_CTRLSRC_D0,     "CTRLSRC_D0",   ADEC_MOD_TYPE_CTRLSRC,      ADEC_CORE_DSP0, 0, 0, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_CTRLSRC_D1,     "CTRLSRC_D1",   ADEC_MOD_TYPE_CTRLSRC,      ADEC_CORE_DSP0, 0, 0, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_CTRLSRC_P0,     "CTRLSRC_P0",   ADEC_MOD_TYPE_CTRLSRC,      ADEC_CORE_DSP1, 0, 0, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_CTRLSRC_P1,     "CTRLSRC_P1",   ADEC_MOD_TYPE_CTRLSRC,      ADEC_CORE_DSP1, 0, 0, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_CTRLSRC_P2,     "CTRLSRC_P2",   ADEC_MOD_TYPE_CTRLSRC,      ADEC_CORE_DSP1, 0, 0, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_CTRLSRC_P3,     "CTRLSRC_P3",   ADEC_MOD_TYPE_CTRLSRC,      ADEC_CORE_DSP1, 0, 0, __BUF_END())

//             +--------------------------------------------------------------------------------------------------------
//             | RTS Module Definition
//             +------------------------+-----------+-----------------------+---------------+---------------------------
//             | ID                     | NAME      | TYPE                  | LOCATION      | BUFFERS
//             +------------------------+-----------+-----------------------+---------------+---------------------------
ADEC_MODULE_DEF(ADEC_MODULE_RTS_D0,         "RTS_D0",       ADEC_MOD_TYPE_RTS,          ADEC_CORE_DSP0, 0, 0, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_RTS_D1,         "RTS_D1",       ADEC_MOD_TYPE_RTS,          ADEC_CORE_DSP0, 0, 0, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_RTS_0,          "RTS_0",        ADEC_MOD_TYPE_RTS,          ADEC_CORE_DSP1, 0, 0, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_RTS_1,          "RTS_1",        ADEC_MOD_TYPE_RTS,          ADEC_CORE_DSP1, 0, 0, __BUF_END())

//             +--------------------------------------------------------------------------------------------------------
//             | Sink Module Definition
//             +------------------------+-----------+-----------------------+---------------+---------------------------
//             | ID                     | NAME      | TYPE                  | LOCATION      | BUFFERS
//             +------------------------+-----------+-----------------------+---------------+---------------------------
ADEC_MODULE_DEF(ADEC_MODULE_OUT_PCM,        "PCM",          ADEC_MOD_TYPE_SINK,         ADEC_CORE_DSP1, 2, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_OUT_PCMSUB,     "PCMSUB",       ADEC_MOD_TYPE_SINK,         ADEC_CORE_DSP1, 2, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_OUT_SPDIF,      "SPDIF",        ADEC_MOD_TYPE_SINK,         ADEC_CORE_DSP1, 2, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_OUT_ARC,        "ARC",          ADEC_MOD_TYPE_SINK,         ADEC_CORE_DSP1, 2, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_FS23TIMER,      "FS23TIMER",    ADEC_MOD_TYPE_SINK,         ADEC_CORE_DSP1, 0, 0, __BUF_END())

// For test. DSP0 PCM/SPDIF out.
ADEC_MODULE_DEF(ADEC_MODULE_OUT_PCM_0,      "PCM_0",        ADEC_MOD_TYPE_SINK,         ADEC_CORE_DSP0, 3, 0, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_OUT_SPDIF_0,    "SPDIF_0",      ADEC_MOD_TYPE_SINK,         ADEC_CORE_DSP0, 1, 0, __BUF_END())


//             +--------------------------------------------------------------------------------------------------------
//             | BYPASS Module Definition
//             +------------------------+-----------+-----------------------+---------------+---------------------------
//             | ID                     | NAME      | TYPE                  | LOCATION      | BUFFERS
//             +------------------------+-----------+-----------------------+---------------+---------------------------
ADEC_MODULE_DEF(ADEC_MODULE_BYPASS_D0,      "BYPASS_D0",    ADEC_MOD_TYPE_BYPASS,       ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_BYPASS_D1,      "BYPASS_D1",    ADEC_MOD_TYPE_BYPASS,       ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_BYPASS_D2,      "BYPASS_D2",    ADEC_MOD_TYPE_BYPASS,       ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_BYPASS_D3,      "BYPASS_D3",    ADEC_MOD_TYPE_BYPASS,       ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_BYPASS_D4,      "BYPASS_D4",    ADEC_MOD_TYPE_BYPASS,       ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_BYPASS_D5,      "BYPASS_D5",    ADEC_MOD_TYPE_BYPASS,       ADEC_CORE_DSP0, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_BYPASS_D6,      "BYPASS_D6",    ADEC_MOD_TYPE_BYPASS,       ADEC_CORE_ARM,  1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_BYPASS_D7,      "BYPASS_D7",    ADEC_MOD_TYPE_BYPASS,       ADEC_CORE_ARM,  1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())

ADEC_MODULE_DEF(ADEC_MODULE_BYPASS_P0,      "BYPASS_P0",    ADEC_MOD_TYPE_BYPASS,       ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_BYPASS_P1,      "BYPASS_P1",    ADEC_MOD_TYPE_BYPASS,       ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())


//             +--------------------------------------------------------------------------------------------------------
//             | External Buffer Module Definition
//             +------------------------+-----------+-----------------------+---------------+---------------------------
//             | ID                     | NAME      | TYPE                  | LOCATION      | BUFFERS
//             +------------------------+-----------+-----------------------+---------------+---------------------------
ADEC_MODULE_DEF(ADEC_MODULE_EXT_BUF_0,      "EXT_BUF_0",    ADEC_MOD_TYPE_EXT_BUF,      ADEC_CORE_ARM,  1, 1, ADEC_BUF_INTRA, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_EXT_BUF_1,      "EXT_BUF_1",    ADEC_MOD_TYPE_EXT_BUF,      ADEC_CORE_ARM,  1, 1, ADEC_BUF_INTRA, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_EXT_BUF_2,      "EXT_BUF_2",    ADEC_MOD_TYPE_EXT_BUF,      ADEC_CORE_ARM,  1, 1, ADEC_BUF_INTRA, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_EXT_BUF_3,      "EXT_BUF_3",    ADEC_MOD_TYPE_EXT_BUF,      ADEC_CORE_ARM,  1, 1, ADEC_BUF_INTRA, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_EXT_BUF_4,      "EXT_BUF_4",    ADEC_MOD_TYPE_EXT_BUF,      ADEC_CORE_ARM,  1, 1, ADEC_BUF_INTRA, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_EXT_BUF_5,      "EXT_BUF_5",    ADEC_MOD_TYPE_EXT_BUF,      ADEC_CORE_ARM,  1, 1, ADEC_BUF_INTRA, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_EXT_BUF_6,      "EXT_BUF_6",    ADEC_MOD_TYPE_EXT_BUF,      ADEC_CORE_ARM,  1, 1, ADEC_BUF_INTRA, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_EXT_BUF_7,      "EXT_BUF_7",    ADEC_MOD_TYPE_EXT_BUF,      ADEC_CORE_ARM,  1, 1, ADEC_BUF_INTRA, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_EXT_BUF_8,      "EXT_BUF_8",    ADEC_MOD_TYPE_EXT_BUF,      ADEC_CORE_ARM,  1, 1, ADEC_BUF_INTRA, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_EXT_BUF_9,      "EXT_BUF_9",    ADEC_MOD_TYPE_EXT_BUF,      ADEC_CORE_ARM,  1, 1, ADEC_BUF_INTRA, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_EXT_BUF_10,     "EXT_BUF_10",   ADEC_MOD_TYPE_EXT_BUF,      ADEC_CORE_ARM,  1, 1, ADEC_BUF_INTRA, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_EXT_BUF_11,     "EXT_BUF_11",   ADEC_MOD_TYPE_EXT_BUF,      ADEC_CORE_ARM,  1, 1, ADEC_BUF_INTRA, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_EXT_BUF_12,     "EXT_BUF_12",   ADEC_MOD_TYPE_EXT_BUF,      ADEC_CORE_ARM,  1, 1, ADEC_BUF_INTRA, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_EXT_BUF_13,     "EXT_BUF_13",   ADEC_MOD_TYPE_EXT_BUF,      ADEC_CORE_ARM,  1, 1, ADEC_BUF_INTRA, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_EXT_BUF_14,     "EXT_BUF_14",   ADEC_MOD_TYPE_EXT_BUF,      ADEC_CORE_ARM,  1, 1, ADEC_BUF_INTRA, __BUF_END())


ADEC_MODULE_DEF(ADEC_MODULE_BYPASS_TEST,    "BYPASS_T",     ADEC_MOD_TYPE_BYPASS,       ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCMCVT_TEST,    "PCMCVT_T",     ADEC_MOD_TYPE_PCMCVT,       ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_SIN_GEN,        "SIN_GEN",      ADEC_MOD_TYPE_SOURCE,       ADEC_CORE_DSP1, 0, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_PCM_OUT,        "PCM_OUT",      ADEC_MOD_TYPE_SINK,         ADEC_CORE_DSP1, 1, 0, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_FILE_DUMP,      "FILE_DUMP",    ADEC_MOD_TYPE_SINK,         ADEC_CORE_DSP1, 1, 0, __BUF_END())

//             +--------------------------------------------------------------------------------------------------------
//             | Glue Module Definition
//             +------------------------+-----------+-----------------------+---------------+---------------------------
//             | ID                     | NAME      | TYPE                  | LOCATION      | BUFFERS
//             +------------------------+-----------+-----------------------+---------------+---------------------------
ADEC_MODULE_DEF(ADEC_MODULE_GLUE_D0,      "GLUE_D0",    ADEC_MOD_TYPE_GLUE,      ADEC_CORE_DSP0,  1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_GLUE_D1,      "GLUE_D1",    ADEC_MOD_TYPE_GLUE,      ADEC_CORE_DSP0,  1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_GLUE_D2,      "GLUE_D2",    ADEC_MOD_TYPE_GLUE,      ADEC_CORE_DSP0,  1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_GLUE_D3,      "GLUE_D3",    ADEC_MOD_TYPE_GLUE,      ADEC_CORE_DSP0,  1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_GLUE_D4,      "GLUE_D4",    ADEC_MOD_TYPE_GLUE,      ADEC_CORE_DSP0,  1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_GLUE_D5,      "GLUE_D5",    ADEC_MOD_TYPE_GLUE,      ADEC_CORE_DSP0,  1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_GLUE_D6,      "GLUE_D6",    ADEC_MOD_TYPE_GLUE,      ADEC_CORE_DSP0,  1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_GLUE_D7,      "GLUE_D7",    ADEC_MOD_TYPE_GLUE,      ADEC_CORE_DSP0,  1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())

ADEC_MODULE_DEF(ADEC_MODULE_GLUE_P0,      "GLUE_P0",    ADEC_MOD_TYPE_GLUE,      ADEC_CORE_DSP1,  1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_GLUE_P1,      "GLUE_P1",    ADEC_MOD_TYPE_GLUE,      ADEC_CORE_DSP1,  1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_GLUE_P2,      "GLUE_P2",    ADEC_MOD_TYPE_GLUE,      ADEC_CORE_DSP1,  1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_GLUE_P3,      "GLUE_P3",    ADEC_MOD_TYPE_GLUE,      ADEC_CORE_DSP1,  1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_GLUE_P4,      "GLUE_P4",    ADEC_MOD_TYPE_GLUE,      ADEC_CORE_DSP1,  1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_GLUE_P5,      "GLUE_P5",    ADEC_MOD_TYPE_GLUE,      ADEC_CORE_DSP1,  1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_GLUE_P6,      "GLUE_P6",    ADEC_MOD_TYPE_GLUE,      ADEC_CORE_DSP1,  1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_GLUE_P7,      "GLUE_P7",    ADEC_MOD_TYPE_GLUE,      ADEC_CORE_DSP1,  1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())

//             +-------------------------------------------------------------------------------------------------------------------------------
//             | AIsound Module Definition
//             +----------------------+--------------+---------------------------+-------------------+-----------------------------------------
//             | ID                   | NAME         | TYPE                      | LOCATION          | BUFFERS
//             +----------------------+--------------+---------------------------+-------------------+-----------------------------------------
ADEC_MODULE_DEF(ADEC_MODULE_AISOUND   ,     "AISOUND",      ADEC_MOD_TYPE_AISOUND,      ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())
ADEC_MODULE_DEF(ADEC_MODULE_MATENC_P1,      "MATENC_P1",    ADEC_MOD_TYPE_ENCODER,      ADEC_CORE_DSP1, 1, 1, ADEC_BUF_MULTI_SINK, __BUF_END())

//#endif //__ADEC_MODULE_DEF_H__
/** @} */
