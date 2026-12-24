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
 *  @file adec_common.h
 *
 *
 *  @author     Jung, Kyung Soon (kyungsoon.jung@leg.com)
 *  @version    0.0.1
 *  @date       2012-03-15
 *  @note
 *  @see        http://www.lge.com
 *  @addtogroup ADEC_COMMON
 *  @{
 */

/******************************************************************************
  Header File Guarder
 ******************************************************************************/

#ifndef __ADEC_COMMOON_H__
#define __ADEC_COMMOON_H__

#include "adec_config.h"
#include "adec_error.h"
#include "adec_mem_if.h"
#include "adec_debug.h"

#if (ADEC_OPT_CODE == CODE_DSP)
#include "common/adec_platform_xt.h"
#elif (ADEC_OPT_CODE == CODE_KERNEL || ADEC_OPT_CODE == CODE_USER)
#include "platform/adec_platform_arm.h"
#endif

#ifndef NULL
#define NULL ((void*)0)
#endif

#endif

/** @} */
