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
 *  @file adec_platform_arm.h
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
#ifndef __ADEC_PLATFORM_ARM_H__
#define __ADEC_PLATFORM_ARM_H__

#include "os/wrapper.h"

#if (ADEC_OPT_CODE == CODE_USER)
#include <stdio.h>
#include <stdlib.h>
#include <memory.h>
#else // #if (ADEC_OPT_CODE == CODE_USER)
#include <linux/slab.h>
#include <linux/workqueue.h>
#include <linux/spinlock.h>
#include <linux/delay.h>
#endif // #if (ADEC_OPT_CODE == CODE_USER)

#include "common/adec_config.h"
#include "common/adec_log.h"

#include "common/log.h"

#if (ADEC_OPT_CODE == CODE_USER)
#define ADEC_CACHE_WRITEBACK(__ADDR, __LEN)
#define ADEC_CACHE_INVALIDATE(__ADDR, __LEN)
#define ADEC_SLEEP_MS(x)                usleep(x)
#else // #if (ADEC_OPT_CODE == CODE_USER)
#define ADEC_CACHE_WRITEBACK(__ADDR, __LEN)     wmb()
#define ADEC_CACHE_INVALIDATE(__ADDR, __LEN)
#define ADEC_SLEEP_MS(x)                msleep(x)
#endif // #if (ADEC_OPT_CODE == CODE_USER)

#if (ADEC_OPT_CODE == CODE_USER)
#define ADEC_GET_CURRENT_CLOCK()                0
#define ADEC_MUTEX_DECLARE(__MUTEX)             aud_mutex_t __MUTEX = AUD_MUTEX_INITIALIZER(__MUTEX)
#define ADEC_MUTEX(__MUTEX)                     aud_mutex_t __MUTEX
#define ADEC_MUTEX_INIT(__P_MUTEX)              aud_mutex_init(__P_MUTEX)
#define ADEC_MUTEX_LOCK(__P_MUTEX)              aud_mutex_lock(__P_MUTEX)
#define ADEC_MUTEX_RELEASE(__P_MUTEX)           aud_mutex_unlock(__P_MUTEX)
#define ADEC_MUTEX_DESTROY(__P_MUTEX)           do{}while(0)
#else // #if (ADEC_OPT_CODE == CODE_USER)
// Get Current Time in melesecond scale
#define ADEC_GET_CURRENT_CLOCK()                (jiffies * 1000 / HZ)
#define ADEC_MUTEX(__MUTEX)                     struct mutex (__MUTEX)
#define ADEC_MUTEX_INIT(__P_MUTEX)              mutex_init(__P_MUTEX)
#define ADEC_MUTEX_DECLARE(__MUTEX)             DEFINE_MUTEX(__MUTEX)
#define ADEC_MUTEX_LOCK(__P_MUTEX)              mutex_lock(__P_MUTEX)
#define ADEC_MUTEX_RELEASE(__P_MUTEX)           mutex_unlock(__P_MUTEX)
#define ADEC_MUTEX_DESTROY(__P_MUTEX)           mutex_destroy(__P_MUTEX)
#endif // #if (ADEC_OPT_CODE == CODE_USER)

#define __ADEC_DBG(__INDEX,__FMT,...)           logm_debug(aud,__FMT,##__VA_ARGS__)
#define __ADEC_DBG_ERR(__INDEX,__FMT,...)       logm_error(aud,__FMT,##__VA_ARGS__)
#define __ADEC_DBG_LOW(__INDEX,__FMT,...)       logm_trace(aud,__FMT,##__VA_ARGS__)
#define __ADEC_DBG_WARN(__INDEX,__FMT,...)      logm_warning(aud,__FMT,##__VA_ARGS__)

#define __ADEC_ASSERT(__COND, __ACTION)         if((__COND)==0){ \
    logm_error(aud,"assert failed. (%s)\n", #__COND);__ACTION; \
}
#define __ADEC_ASSERT_STR(__COND, __ACTION, __STR,...)  if((__COND)==0){ \
    logm_error(aud,"assert failed. (%s), " __STR, #__COND,##__VA_ARGS__);__ACTION; \
}

#if (ADEC_OPT_CODE == CODE_USER)
#define __STD_MALLOC(__SIZE)            (malloc(__SIZE))
#define __STD_FREE                      free
#define __STD_MEMCPY                    memcpy
#define __STD_MEMSET                    memset
#define __STD_MEMMOVE                   memmove
#define __STD_MEMCMP                    memcmp
#define ADEC_IOREMAP(__ADDR, __SIZE)
#define ADEC_IOUNMAP(__ADDR)
#else // #if (ADEC_OPT_CODE == CODE_USER)
#define __STD_MALLOC(__SIZE)            (kmalloc(__SIZE, GFP_KERNEL))
#define __STD_FREE                      kfree
#define __STD_MEMCPY                    memcpy
#define __STD_MEMSET                    memset
#define __STD_MEMMOVE                   memmove
#define __STD_MEMCMP                    memcmp
#define ADEC_IOREMAP(__ADDR, __SIZE)    (vmap_phys((unsigned long)__ADDR, __SIZE))
#define ADEC_IOUNMAP(__ADDR)            vunmap_phys((void*)__ADDR)
#endif // #if (ADEC_OPT_CODE == CODE_USER)

#define ADEC_INLINE             inline

#define __PRT64X                "llX"

#define __ADEC_FILED_INIT(__FIELD,__VAL)    __FIELD = __VAL

#define ADEC_SECT_IRAM0_TEXT
#define ADEC_SECT_IRAM1_TEXT
#define ADEC_SECT_IRAM0_TEXT_LOW
#define ADEC_SECT_IRAM1_TEXT_LOW
#define ADEC_SECT_DRAM_DATA
#define ADEC_SECT_DRAM_BSS
#define ADEC_SECT_DRAM_RONLY

#endif //__ADEC_PLATFORM_ARM_H__
/** @} */
