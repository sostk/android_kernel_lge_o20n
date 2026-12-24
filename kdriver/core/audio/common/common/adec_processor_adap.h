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

#ifndef _ADEC_PROCESSOR_ADAP_H_
#define _ADEC_PROCESSOR_ADAP_H_

struct _ADEC_BUF_T;
typedef unsigned char* (*PFN_ADEC_ADDR_TRANSLATOR)(unsigned char* _addr, struct _ADEC_BUF_T *buf);
typedef void (*PFN_ADEC_CACHE_CONTROL)(void* _addr, unsigned int _length, struct _ADEC_BUF_T *buf);

typedef struct _ADEC_PROCESSOR_ADAP_IF_T
{
    PFN_ADEC_CACHE_CONTROL      pfnInvalidate;
    PFN_ADEC_CACHE_CONTROL      pfnWriteback;
    PFN_ADEC_ADDR_TRANSLATOR    pfnAddrTrans;
}ADEC_PROCESSOR_ADAP_IF_T;

extern ADEC_PROCESSOR_ADAP_IF_T* DEFAULT_PROCESSOR_ADAP;

#endif
