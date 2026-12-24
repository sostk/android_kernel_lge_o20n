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
 *  @file adec_imc_debug.h
 *
 *
 *  @author     Jung, Kyung Soon (kyungsoon.jung@leg.com)
 *  @version    0.0.1
 *  @date       2012-03-28
 *  @note
 *  @see        http://www.lge.com
 *  @addtogroup ADEC
 *  @{
 */


/******************************************************************************
  Header File Guarder
 ******************************************************************************/
#ifndef __ADEC_IMC_DEBUG_H__
#define __ADEC_IMC_DEBUG_H__

#include "common/adec_debug.h"
#include "common/adec_debug_index.h"

#ifndef _XTENSA
#define IMC_PLATFORM_NAME           "ARM"
#define IMC_DBG(__FMT,...)          ADEC_DBG(ADEC_DBG_INDEX_IMC,__FMT,##__VA_ARGS__)
#define IMC_DBG_LOW(__FMT,...)      ADEC_DBG_LOW(ADEC_DBG_INDEX_IMC,__FMT,##__VA_ARGS__)
#define IMC_DBG_TRACE(__FMT,...)    ADEC_DBG_TRACE(ADEC_DBG_INDEX_IMC,__FMT,##__VA_ARGS__)
#define IMC_DBG_ERR(__FMT,...)      ADEC_DBG_ERR(ADEC_DBG_INDEX_IMC,__FMT,##__VA_ARGS__)
#ifdef _WIN32
#define NOTI_DBG(__FMT,...)         ADEC_DBG_ERR(ADEC_DBG_INDEX_NOTI,__FMT,##__VA_ARGS__)
#define NOTI_DBG_LOW(__FMT,...)     ADEC_DBG_ERR(ADEC_DBG_INDEX_NOTI,__FMT,##__VA_ARGS__)
#define NOTI_DBG_TRACE(__FMT,...)   ADEC_DBG_ERR(ADEC_DBG_INDEX_NOTI,__FMT,##__VA_ARGS__)
#define NOTI_DBG_ERR(__FMT,...)     ADEC_DBG_ERR(ADEC_DBG_INDEX_NOTI,__FMT,##__VA_ARGS__)
#else
#include "audio_drv.h"
#define NOTI_DBG(__FMT,...)         AUD_KDRV_MIP_I2C(__FMT,##__VA_ARGS__)
#define NOTI_DBG_LOW(__FMT,...)     AUD_KDRV_MIP_I2C(__FMT,##__VA_ARGS__)
#define NOTI_DBG_TRACE(__FMT,...)   AUD_KDRV_MIP_I2C(__FMT,##__VA_ARGS__)
#define NOTI_DBG_ERR(__FMT,...)     AUD_KDRV_MIP_I2C(__FMT,##__VA_ARGS__)
#endif

#else
#define IMC_PLATFORM_NAME           "DSP"
#define IMC_DBG(__FMT,...)          LOG_IMC_DBG(__FMT,##__VA_ARGS__)
#define IMC_DBG_LOW(__FMT,...)      LOG_IMC_LOW(__FMT,##__VA_ARGS__)
#define IMC_DBG_TRACE(__FMT,...)    LOG_IMC_LOW(__FMT,##__VA_ARGS__)
#define IMC_DBG_ERR(__FMT,...)      LOG_IMC_ERR(__FMT,##__VA_ARGS__)
#define NOTI_DBG(__FMT,...)         LOG_NOTI_DBG(__FMT,##__VA_ARGS__)
#define NOTI_DBG_LOW(__FMT,...)     LOG_NOTI_LOW(__FMT,##__VA_ARGS__)
#define NOTI_DBG_TRACE(__FMT,...)   LOG_NOTI_LOW(__FMT,##__VA_ARGS__)
#define NOTI_DBG_ERR(__FMT,...)     LOG_NOTI_ERR(__FMT,##__VA_ARGS__)

#endif





#endif //__ADEC_IMC_DEBUG_H__
/** @} */
