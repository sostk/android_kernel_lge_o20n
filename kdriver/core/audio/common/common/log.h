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

#include "common/aud_config.h"

#if (ADEC_OPT_CODE==CODE_DSP)
#include "common/logm_xt.h"
extern int dump_backtrace(unsigned long *sp);
#define log_backtrace()                 dump_backtrace(NULL)
#elif (ADEC_OPT_CODE==CODE_KERNEL)
//#include "log_kmsg.h"
#include "logm.h"
#define log_backtrace()                 do{}while(0)
#else
#include "common/logm_user.h"
#endif

#define logonce_backtrace(f,a...)      do{ \
    static int done; \
    if (!done) \
    { \
        logm_message(f,##a); \
        log_backtrace(); \
        done = 1; \
    } \
} while(0)
