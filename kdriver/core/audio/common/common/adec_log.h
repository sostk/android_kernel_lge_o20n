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

#ifndef __ADEC_LOG_H__
#define __ADEC_LOG_H__

#include "common/adec_debug.h"

#define LOG_IMC_LOW(...)        ADEC_DBG_LOW(ADEC_DBG_INDEX_IMC, ##__VA_ARGS__)
#define LOG_IMC_DBG(...)        ADEC_DBG(ADEC_DBG_INDEX_IMC, ##__VA_ARGS__)
#define LOG_IMC_WARN(...)       ADEC_DBG_WARN(ADEC_DBG_INDEX_IMC, ##__VA_ARGS__)
#define LOG_IMC_ERR(...)        ADEC_DBG_ERR(ADEC_DBG_INDEX_IMC, ##__VA_ARGS__)

#define LOG_LIP_LOW(...)        ADEC_DBG_LOW(ADEC_DBG_INDEX_LIP, ##__VA_ARGS__)
#define LOG_LIP_DBG(...)        ADEC_DBG(ADEC_DBG_INDEX_LIP, ##__VA_ARGS__)
#define LOG_LIP_WARN(...)       ADEC_DBG_WARN(ADEC_DBG_INDEX_LIP, ##__VA_ARGS__)
#define LOG_LIP_ERR(...)        ADEC_DBG_ERR(ADEC_DBG_INDEX_LIP, ##__VA_ARGS__)

#define LOG_SE_LOW(...)         ADEC_DBG_LOW(ADEC_DBG_INDEX_SE, ##__VA_ARGS__)
#define LOG_SE_DBG(...)         ADEC_DBG(ADEC_DBG_INDEX_SE, ##__VA_ARGS__)
#define LOG_SE_WARN(...)        ADEC_DBG_WARN(ADEC_DBG_INDEX_SE, ##__VA_ARGS__)
#define LOG_SE_ERR(...)         ADEC_DBG_ERR(ADEC_DBG_INDEX_SE, ##__VA_ARGS__)

#define LOG_PCMCVT_LOW(...)     ADEC_DBG_LOW(ADEC_DBG_INDEX_SRC, ##__VA_ARGS__)
#define LOG_PCMCVT_DBG(...)         ADEC_DBG(ADEC_DBG_INDEX_SRC, ##__VA_ARGS__)
#define LOG_PCMCVT_WARN(...)        ADEC_DBG_WARN(ADEC_DBG_INDEX_SRC, ##__VA_ARGS__)
#define LOG_PCMCVT_ERR(...)         ADEC_DBG_ERR(ADEC_DBG_INDEX_SRC, ##__VA_ARGS__)

#define LOG_INPUTCTRL_LOW(...)  ADEC_DBG_LOW(ADEC_DBG_INDEX_INPUTCTRL, ##__VA_ARGS__)
#define LOG_INPUTCTRL_DBG(...)  ADEC_DBG(ADEC_DBG_INDEX_INPUTCTRL, ##__VA_ARGS__)
#define LOG_INPUTCTRL_WARN(...) ADEC_DBG_WARN(ADEC_DBG_INDEX_INPUTCTRL, ##__VA_ARGS__)
#define LOG_INPUTCTRL_ERR(...)  ADEC_DBG_ERR(ADEC_DBG_INDEX_INPUTCTRL, ##__VA_ARGS__)

#define LOG_OUTCTRL_LOW(...)    ADEC_DBG_LOW(ADEC_DBG_INDEX_OUTCTRL, ##__VA_ARGS__)
#define LOG_OUTCTRL_DBG(...)    ADEC_DBG(ADEC_DBG_INDEX_OUTCTRL, ##__VA_ARGS__)
#define LOG_OUTCTRL_WARN(...)   ADEC_DBG_WARN(ADEC_DBG_INDEX_OUTCTRL, ##__VA_ARGS__)
#define LOG_OUTCTRL_ERR(...)    ADEC_DBG_ERR(ADEC_DBG_INDEX_OUTCTRL, ##__VA_ARGS__)

#define LOG_MAN_LOW(...)        ADEC_DBG_LOW(ADEC_DBG_INDEX_MANAGER, ##__VA_ARGS__)
#define LOG_MAN_DBG(...)        ADEC_DBG(ADEC_DBG_INDEX_MANAGER, ##__VA_ARGS__)
#define LOG_MAN_WARN(...)       ADEC_DBG_WARN(ADEC_DBG_INDEX_MANAGER, ##__VA_ARGS__)
#define LOG_MAN_ERR(...)        ADEC_DBG_ERR(ADEC_DBG_INDEX_MANAGER, ##__VA_ARGS__)

#define LOG_DEC_LOW(...)        ADEC_DBG_LOW(ADEC_DBG_INDEX_DEC, ##__VA_ARGS__)
#define LOG_DEC_DBG(...)        ADEC_DBG(ADEC_DBG_INDEX_DEC, ##__VA_ARGS__)
#define LOG_DEC_WARN(...)       ADEC_DBG_WARN(ADEC_DBG_INDEX_DEC, ##__VA_ARGS__)
#define LOG_DEC_ERR(...)        ADEC_DBG_ERR(ADEC_DBG_INDEX_DEC, ##__VA_ARGS__)

#define LOG_ENC_LOW(...)        ADEC_DBG_LOW(ADEC_DBG_INDEX_ENC, ##__VA_ARGS__)
#define LOG_ENC_DBG(...)        ADEC_DBG(ADEC_DBG_INDEX_ENC, ##__VA_ARGS__)
#define LOG_ENC_WARN(...)       ADEC_DBG_WARN(ADEC_DBG_INDEX_ENC, ##__VA_ARGS__)
#define LOG_ENC_ERR(...)        ADEC_DBG_ERR(ADEC_DBG_INDEX_ENC, ##__VA_ARGS__)

#define LOG_REFORM_LOW(...)     ADEC_DBG_LOW(ADEC_DBG_INDEX_REFORMATTER, ##__VA_ARGS__)
#define LOG_REFORM_DBG(...)     ADEC_DBG(ADEC_DBG_INDEX_REFORMATTER, ##__VA_ARGS__)
#define LOG_REFORM_WARN(...)    ADEC_DBG_WARN(ADEC_DBG_INDEX_REFORMATTER, ##__VA_ARGS__)
#define LOG_REFORM_ERR(...)     ADEC_DBG_ERR(ADEC_DBG_INDEX_REFORMATTER, ##__VA_ARGS__)

#define LOG_PDEC_LOW(...)       ADEC_DBG_LOW(ADEC_DBG_INDEX_PDEC, ##__VA_ARGS__)
#define LOG_PDEC_DBG(...)       ADEC_DBG(ADEC_DBG_INDEX_PDEC, ##__VA_ARGS__)
#define LOG_PDEC_WARN(...)      ADEC_DBG_WARN(ADEC_DBG_INDEX_PDEC, ##__VA_ARGS__)
#define LOG_PDEC_ERR(...)       ADEC_DBG_ERR(ADEC_DBG_INDEX_PDEC, ##__VA_ARGS__)

#define LOG_INP_LOW(...)        ADEC_DBG_LOW(ADEC_DBG_INDEX_INPUT, ##__VA_ARGS__)
#define LOG_INP_DBG(...)        ADEC_DBG(ADEC_DBG_INDEX_INPUT, ##__VA_ARGS__)
#define LOG_INP_WARN(...)       ADEC_DBG_WARN(ADEC_DBG_INDEX_INPUT, ##__VA_ARGS__)
#define LOG_INP_ERR(...)        ADEC_DBG_ERR(ADEC_DBG_INDEX_INPUT, ##__VA_ARGS__)

#define LOG_AAD_LOW(...)        ADEC_DBG_LOW(ADEC_DBG_INDEX_AAD, ##__VA_ARGS__)
#define LOG_AAD_DBG(...)        ADEC_DBG(ADEC_DBG_INDEX_AAD, ##__VA_ARGS__)
#define LOG_AAD_WARN(...)       ADEC_DBG_WARN(ADEC_DBG_INDEX_AAD, ##__VA_ARGS__)
#define LOG_AAD_ERR(...)        ADEC_DBG_ERR(ADEC_DBG_INDEX_AAD, ##__VA_ARGS__)

#define LOG_BUFMOR_LOW(...)     ADEC_DBG_LOW(ADEC_DBG_INDEX_BUF_MOR, ##__VA_ARGS__)
#define LOG_BUFMOR_DBG(...)     ADEC_DBG(ADEC_DBG_INDEX_BUF_MOR, ##__VA_ARGS__)
#define LOG_BUFMOR_WARN(...)    ADEC_DBG_WARN(ADEC_DBG_INDEX_BUF_MOR, ##__VA_ARGS__)
#define LOG_BUFMOR_ERR(...)     ADEC_DBG_ERR(ADEC_DBG_INDEX_BUF_MOR, ##__VA_ARGS__)

#define LOG_PROF_LOW(...)       ADEC_DBG_LOW(ADEC_DBG_INDEX_PROFILER, ##__VA_ARGS__)
#define LOG_PROF_DBG(...)       ADEC_DBG(ADEC_DBG_INDEX_PROFILER, ##__VA_ARGS__)
#define LOG_PROF_WARN(...)      ADEC_DBG_WARN(ADEC_DBG_INDEX_PROFILER, ##__VA_ARGS__)
#define LOG_PROF_ERR(...)       ADEC_DBG_ERR(ADEC_DBG_INDEX_PROFILER, ##__VA_ARGS__)

#define LOG_NOT_DEF_LOW(...)    ADEC_DBG_LOW(ADEC_DBG_INDEX_NOT_DEF, ##__VA_ARGS__)
#define LOG_NOT_DEF_DBG(...)    ADEC_DBG(ADEC_DBG_INDEX_NOT_DEF, ##__VA_ARGS__)
#define LOG_NOT_DEF_WARN(...)   ADEC_DBG_WARN(ADEC_DBG_INDEX_NOT_DEF, ##__VA_ARGS__)
#define LOG_NOT_DEF_ERR(...)    ADEC_DBG_ERR(ADEC_DBG_INDEX_NOT_DEF, ##__VA_ARGS__)

#define LOG_MODULEMOR_LOW(...)  ADEC_DBG_LOW(ADEC_DBG_INDEX_MODULE_MOR, ##__VA_ARGS__)
#define LOG_MODULEMOR_DBG(...)  ADEC_DBG(ADEC_DBG_INDEX_MODULE_MOR, ##__VA_ARGS__)
#define LOG_MODULEMOR_WARN(...) ADEC_DBG_WARN(ADEC_DBG_INDEX_MODULE_MOR, ##__VA_ARGS__)
#define LOG_MODULEMOR_ERR(...)  ADEC_DBG_ERR(ADEC_DBG_INDEX_MODULE_MOR, ##__VA_ARGS__)

#define LOG_DTORATE_LOW(...)    ADEC_DBG_LOW(ADEC_DBG_INDEX_DTORATE, ##__VA_ARGS__)
#define LOG_DTORATE_DBG(...)    ADEC_DBG(ADEC_DBG_INDEX_DTORATE, ##__VA_ARGS__)
#define LOG_DTORATE_WARN(...)   ADEC_DBG_WARN(ADEC_DBG_INDEX_DTORATE, ##__VA_ARGS__)
#define LOG_DTORATE_ERR(...)    ADEC_DBG_ERR(ADEC_DBG_INDEX_DTORATE, ##__VA_ARGS__)

#define LOG_SOLA_LOW(...)       ADEC_DBG_LOW(ADEC_DBG_INDEX_SOLA, ##__VA_ARGS__)
#define LOG_SOLA_DBG(...)       ADEC_DBG(ADEC_DBG_INDEX_SOLA, ##__VA_ARGS__)
#define LOG_SOLA_WARN(...)      ADEC_DBG_WARN(ADEC_DBG_INDEX_SOLA, ##__VA_ARGS__)
#define LOG_SOLA_ERR(...)       ADEC_DBG_ERR(ADEC_DBG_INDEX_SOLA, ##__VA_ARGS__)

#define LOG_CTRLSRC_LOW(...)    ADEC_DBG_LOW(ADEC_DBG_INDEX_CTRLSRC, ##__VA_ARGS__)
#define LOG_CTRLSRC_DBG(...)    ADEC_DBG(ADEC_DBG_INDEX_CTRLSRC, ##__VA_ARGS__)
#define LOG_CTRLSRC_WARN(...)   ADEC_DBG_WARN(ADEC_DBG_INDEX_CTRLSRC, ##__VA_ARGS__)
#define LOG_CTRLSRC_ERR(...)    ADEC_DBG_ERR(ADEC_DBG_INDEX_CTRLSRC, ##__VA_ARGS__)

#define LOG_NOTI_LOW(...)       ADEC_DBG_LOW(ADEC_DBG_INDEX_NOTI, ##__VA_ARGS__)
#define LOG_NOTI_DBG(...)       ADEC_DBG(ADEC_DBG_INDEX_NOTI, ##__VA_ARGS__)
#define LOG_NOTI_WARN(...)      ADEC_DBG_WARN(ADEC_DBG_INDEX_NOTI, ##__VA_ARGS__)
#define LOG_NOTI_ERR(...)       ADEC_DBG_ERR(ADEC_DBG_INDEX_NOTI, ##__VA_ARGS__)

#define LOG_ETC_LOW(...)        ADEC_DBG_LOW(ADEC_DBG_INDEX_ETC, ##__VA_ARGS__)
#define LOG_ETC_DBG(...)        ADEC_DBG(ADEC_DBG_INDEX_ETC, ##__VA_ARGS__)
#define LOG_ETC_WARN(...)       ADEC_DBG_WARN(ADEC_DBG_INDEX_ETC, ##__VA_ARGS__)
#define LOG_ETC_ERR(...)        ADEC_DBG_ERR(ADEC_DBG_INDEX_ETC, ##__VA_ARGS__)

#define LOG_CMD_TIME_LOW(...)   ADEC_DBG_LOW(ADEC_DBG_INDEX_CMD_TIME, ##__VA_ARGS__)
#define LOG_CMD_TIME_DBG(...)   ADEC_DBG(ADEC_DBG_INDEX_CMD_TIME, ##__VA_ARGS__)
#define LOG_CMD_TIME_WARN(...)  ADEC_DBG_WARN(ADEC_DBG_INDEX_CMD_TIME, ##__VA_ARGS__)
#define LOG_CMD_TIME_ERR(...)   ADEC_DBG_ERR(ADEC_DBG_INDEX_CMD_TIME, ##__VA_ARGS__)


#endif
