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

#ifndef _ADEC_MULTI_SINK_BUF_H_
#define _ADEC_MULTI_SINK_BUF_H_

#ifdef __cplusplus
extern "C" {
#endif

int MultiSinkBuf_GetStructSize(int _indexCount);

struct _ADEC_MULTI_SINK_BUF_T;
int MultiSinkBuf_Create(
    unsigned char* _baseAddr,
    int _bufferSize,
    int _maxAuSize,
    int _indexCount,
    struct _ADEC_MULTI_SINK_BUF_T* multiBuf);

struct _ADEC_BUF_T;
int MultiSinkBuf_RegsterClient(
    struct _ADEC_BUF_T *client_buf,
    struct _ADEC_BUF_T *buf);

int MultiSinkBuf_UnregisterClient(
    struct _ADEC_BUF_T *client_buf,
    struct _ADEC_BUF_T *buf);

struct link *MultiSinkBuf_GetClientLink(struct _ADEC_BUF_T *buf);
int MultiSinkBuf_GetNumberOfClient(struct _ADEC_BUF_T *buf);

void* MultiSinkBuf_GetNextClient(struct _ADEC_BUF_T *buf, int* start);

void *MultiSinkBuf_GetBaseAddress(struct _ADEC_BUF_T *buf);

#ifdef __cplusplus
}
#endif


#endif
