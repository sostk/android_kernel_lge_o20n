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

#ifndef __ADEC_IPC_DBG_H__
#define __ADEC_IPC_DBG_H__

#include <stdarg.h>

/* not used */
typedef enum _IPC_DEBUG_TYPE{
    IPC_DEBUG_LOW = 0,
    IPC_DEBUG_NORMAL,
    IPC_DEBUG_INFO,
    IPC_DEBUG_WARN,
    IPC_DEBUG_ERROR,
}IPC_DEBUG_TYPE;

#include "common/adec_error.h"


#define AUD_IPCM_FLAG_CONTINUE		(1<<0)	// bind this string to next string
#define AUD_IPCM_FLAG_DROPPED		(1<<1)	// one ore more previous message dropped
typedef void (*PFN_IpcDbgPrint)(unsigned int _timeStamp, unsigned int flags,
        unsigned int strlen /* strlen(str) + 1(tailing zero) */, const char *str);


ADEC_RESULT IPC_WriteDebug(void* _ipc,
                           int _sendIntrrupt,
                           int _module,
                           IPC_DEBUG_TYPE _type,
                           const char* _fmt,
                           ...)
                           __attribute__((format (printf,5,6)));

ADEC_RESULT IPC_WriteDebugV (void* ipc,
    int _sendIntrrupt, int _module, IPC_DEBUG_TYPE _type, const char *_fmt, va_list ap);
void AUD_IPCM_Write (void *_ipc, void *data, int size /* exclude tailing zero */);

ADEC_RESULT IPC_ReadDebug(void* _ipc,
                          PFN_IpcDbgPrint _print_func);




#endif

/** @} */
