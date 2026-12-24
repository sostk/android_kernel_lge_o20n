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
 *  @file adec_platform_tmpl.h
 *
 *
 *  @author     Jung, Kyung Soon (kyungsoon.jung@leg.com)
 *  @version    0.0.1
 *  @date       2012-03-19
 *  @note
 *  @see        http://www.lge.com
 *  @addtogroup ADEC
 *  @{
 */


/******************************************************************************
  Header File Guarder
 ******************************************************************************/
#ifndef __ADEC_PLATFORM_TMPL_H__
#define __ADEC_PLATFORM_TMPL_H__

#define ADEC_CACHE_WRITEBACK(__ADDR, __LEN)
#define ADEC_CACHE_INVALIDATE(__ADDR, __LEN)
// Get Current Time in melesecond scale
#define ADEC_GET_CURRENT_CLOCK()

#define ADEC_MUTEX(__MUTEX)
#define ADEC_MUTEX_INIT(__P_MUTEX)
#define ADEC_MUTEX_DECLARE(__MUTEX)
#define ADEC_MUTEX_LOCK(__P_MUTEX)
#define ADEC_MUTEX_RELEASE(__P_MUTEX)
#define ADEC_MUTEX_DESTROY(__P_MUTEX)

#define __STD_MALLOC(...)
#define __STD_FREE(...)
#define __STD_MEMCPY(...)
#define __STD_MEMSET(...)
#define __STD_MEMMOVE(...)
#define __STD_MEMCMP(...)

#define __ADEC_DBG(__INDEX,__FMT,...)
#define __ADEC_DBG_ERR(__INDEX,__FMT,...)
#define __ADEC_DBG_LOW(__INDEX,__FMT,...)
#define __ADEC_DBG_WARN(__INDEX,__FMT,...)

#define __ADEC_ASSERT(__COND, __ACTION)
#define __ADEC_ASSERT_STR(__COND, __ACTION, __STR,...)

#define ADEC_INLINE

#define __PRT64X

#define __ADEC_FILED_INIT(__FIELD,__VAL)

#define ADEC_SECT_IRAM0_TEXT
#define ADEC_SECT_IRAM1_TEXT
#define ADEC_SECT_IRAM0_TEXT_LOW
#define ADEC_SECT_IRAM1_TEXT_LOW
#define ADEC_SECT_DRAM_DATA
#define ADEC_SECT_DRAM_BSS
#define ADEC_SECT_DRAM_RONLY



#endif //__ADEC_PLATFORM_TMPL_H__
/** @} */
