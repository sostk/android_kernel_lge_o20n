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

#ifndef _ADEC_INTER_BUF_WRITER_H_
#define _ADEC_INTER_BUF_WRITER_H_

#include "adec_common_buf.h"

#ifdef __cplusplus
extern "C" {
#endif

int InterBufWriter_GetStructSize(void);

struct _ADEC_BUF_T;
struct _ADEC_COMMON_BUF_T;
struct aimc;
int InterBufWriter_CreateFromCommonBuffer(
    ADEC_PROCESSOR_ADAP_IF_T* _adapIf,
    struct _ADEC_COMMON_BUF_T* _commonBufferStruct,
    void *data_buffer,
    unsigned int cowork_module,
    struct aimc *aimc,
    struct _ADEC_BUF_T* _struct);
int InterBufWriter_CreateFromCommonBufferUser(
    ADEC_PROCESSOR_ADAP_IF_T* _adapIf,
    struct _ADEC_COMMON_BUF_T* _commonBufferStruct,
    void *data_buffer,
    unsigned int cowork_module,
    struct aimc *aimc,
    struct _ADEC_BUF_T* _struct);

ADEC_RESULT InterBufWriter_UpdateStatus(struct _ADEC_BUF_T* buf, ADEC_COMMON_BUF_STATUS_T *status);
#define InterBufWriter_GetStatus(buf)   (&((ADEC_BUF_T*)(buf))->status)

#ifdef __cplusplus
}
#endif

#endif
