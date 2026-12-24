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

#ifndef __BUFFER_MONITOR_H__
#define __BUFFER_MONITOR_H__

#include "common/adec_common.h"
#include "buffer/adec_buf.h"
#include "module/adec_module_list.h"

ADEC_RESULT BufMonitor_Init(void);

ADEC_RESULT BufMonitor_Finalize(void);

ADEC_RESULT BufMonitor_AddBuffer(ADEC_MODULE_ID _module_id,
                                 int _port,
                                 ADEC_BUF_T *_buf,
                                 const char *_buf_name);
ADEC_RESULT BufMonitor_AddBufferRef(ADEC_MODULE_ID _module_id,
                                    int _port,
                                    ADEC_BUF_T *_buf,
                                    const char *_buf_name);

ADEC_RESULT BufMonitor_AddRemoteBuffer(ADEC_BUF_T* _buf,
        unsigned int _base_addr,
        int _location);

ADEC_RESULT BufMonitor_RemoveBuffer(ADEC_MODULE_ID _module_id, int _port);

ADEC_RESULT BufMonitor_RemoveBufferUnref(ADEC_MODULE_ID _module_id, int _port);
#define BufMonitor_RemoveBufferEx(m,p) BufMonitor_RemoveBufferUnref(m,p)

ADEC_RESULT BufMonitor_AddBufferRemote(unsigned int _base_addr, int _location);

ADEC_RESULT BufMonitor_RemoveBufferRemote(unsigned int _base_addr, int _location);

void BufMonitor_Lock(void);

void BufMonitor_Unlock(void);

ADEC_BUF_T* BufMonitor_SearchBufferByBase(unsigned int _base_addr, void **_start, unsigned int* _location);

void* BufMonitor_SearchIndexByBase(unsigned int _base_addr, void **_start, int* _location);

ADEC_BUF_T* BufMonitor_SearchBufferByInstance(ADEC_BUF_T* _buf, void **_start, unsigned int* _location);

int BufMonitor_GetAttachedModuleCount(void *_idx);

ADEC_MODULE_ID BufMonitor_GetAttachedModule(void *_idx, int _index, int *_port);

ADEC_RESULT BufMonitor_Report(void);

ADEC_RESULT BufMonitor_ReportIndex(void);

#endif
