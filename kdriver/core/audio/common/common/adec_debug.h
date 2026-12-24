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
 *  @file adec_debug.h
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
#ifndef __ADEC_DEBUG_H__
#define __ADEC_DEBUG_H__

#include "adec_common.h"
#include "adec_debug_index.h"

#define ADEC_OPT_DBG_ENABLE                 1
#define ADEC_OPT_DBG_LOW_ENABLE             1
#define ADEC_OPT_DBG_ERROR_ENABLE           1
#define ADEC_OPT_DBG_WARNING_ENABLE         1
#define ADEC_OPT_DBG_ASSERT_ENABLE          0
#define ADEC_OPT_ASSERT_ENABLE              1


#if (ADEC_OPT_DBG_ENABLE == 1)
#define ADEC_DBG            __ADEC_DBG
#else
#define ADEC_DBG(...)
#endif

#if (ADEC_OPT_DBG_ERROR_ENABLE == 1)
#define ADEC_DBG_ERR        __ADEC_DBG_ERR
#else
#define ADEC_DBG_ERR(...)
#endif

#if (ADEC_OPT_DBG_LOW_ENABLE == 1)
#define ADEC_DBG_LOW        __ADEC_DBG_LOW
#else
#define ADEC_DBG_LOW(...)
#endif

#if (ADEC_OPT_DBG_ASSERT_ENABLE == 1)
/* F/W ASSERT 검증을 위해 임시추가. Tenslica 이외(ARM, WIN) 사용금지. */
#define ADEC_DBG_ASSERT         __ADEC_DBG_ASSERT
#define ADEC_DBG_ASSERT_STR     __ADEC_DBG_ASSERT_STR
#else
#define ADEC_DBG_ASSERT(...)
#define ADEC_DBG_ASSERT_STR(...)
#endif

#if (ADEC_OPT_ASSERT_ENABLE == 1)
#define ADEC_ASSERT         __ADEC_ASSERT
#define ADEC_ASSERT_STR     __ADEC_ASSERT_STR
#else
#define ADEC_ASSERT(...)
#define ADEC_ASSERT_STR(...)
#endif

#if (ADEC_OPT_DBG_WARNING_ENABLE == 1)
#define ADEC_DBG_WARN       __ADEC_DBG_WARN
#else
#define ADEC_DBG_WARN(...)
#endif



#endif //__ADEC_DEBUG_H__
/** @} */
