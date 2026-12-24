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

#ifndef _ADEC_BUF_DBG_H_
#define _ADEC_BUF_DBG_H_


#include "common/adec_config.h"
#include "common/adec_debug.h"

struct _ADEC_BUF_T;
extern void BufDbg_AssertBreak(void);
extern void BufDbg_Dump(struct _ADEC_BUF_T *buf);

#define ADEC_OPT_BUF_USE_DEBUG         1

#if (ADEC_OPT_BUF_USE_DEBUG == 1)
    #define ADEC_BUF_PRINT(...)         ADEC_DBG(ADEC_DBG_INDEX_NOT_DEF,##__VA_ARGS__)
    #define ADEC_BUF_LOW(...)           ADEC_DBG_LOW(ADEC_DBG_INDEX_NOT_DEF,##__VA_ARGS__)
    #define ADEC_BUF_ERR(...)           ADEC_DBG_ERR(ADEC_DBG_INDEX_NOT_DEF,##__VA_ARGS__)
#else
    #define ADEC_BUF_PRINT(...)
    #define ADEC_BUF_LOW(...)
    #define ADEC_BUF_ERR(...)
#endif

#ifdef _XTENSA
#define ADEC_DUMP_BACKTRACE()   { \
                extern int dump_backtrace(unsigned long *sp); \
                dump_backtrace(NULL); \
            }
#define AUD_BUFDBG_SPIN()       while(1)
#else
#define ADEC_DUMP_BACKTRACE()   do{}while(0)
#define AUD_BUFDBG_SPIN()       do{}while(0)
#endif

#define ADEC_OPT_BUF_USE_ASSERT         1

#if (ADEC_OPT_ASSERT_ENABLE == 1 && ADEC_OPT_BUF_USE_ASSERT == 1)
    #ifdef _WIN32
        #ifdef _CUNIT
            #include "CUnit.h"
            #define _ADEC_BUF_ASSERT(_COND, buf, _STAT, _RETVAL, ...)  if((_COND) ==0){CU_FAIL_FATAL(#_COND); return _RETVAL;}
            #define ADEC_BUF_ASSERT(_COND, buf, _STAT, _RETVAL, ...)   if((_COND) ==0){CU_FAIL_FATAL(#_COND); return -_RETVAL;}
        #else
            #include <assert.h>
            #define _ADEC_BUF_ASSERT(_COND, buf, _STAT, _RETVAL, ...)  assert(_COND);
            #define ADEC_BUF_ASSERT(_COND, buf, _STAT, _RETVAL, ...)   assert(_COND);
        #endif
    #else
        #define _ADEC_BUF_ASSERT(_COND, buf, _STAT, _RETVAL, ...)  \
        if(!(_COND)){\
            BufDbg_AssertBreak();\
            ADEC_DBG_ERR(ADEC_DBG_INDEX_ASSERT,"Assert:"#_COND"\n");\
            ADEC_DBG_ERR(ADEC_DBG_INDEX_ASSERT,__VA_ARGS__);\
            BufDbg_Dump(buf);\
            ADEC_DUMP_BACKTRACE(); \
            AUD_BUFDBG_SPIN();\
            return _RETVAL;\
        }
        #define ADEC_BUF_ASSERT(_COND, buf, _STAT, _RETVAL, ...)   \
                _ADEC_BUF_ASSERT(_COND, buf, _STAT, -_RETVAL, __VA_ARGS__)
    #endif
#else
    #define _ADEC_BUF_ASSERT(...)
    #define ADEC_BUF_ASSERT(...)
#endif

#endif

