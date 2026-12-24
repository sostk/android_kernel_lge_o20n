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

#ifndef __ADEC_IPC_INTERNAL_H__
#define __ADEC_IPC_INTERNAL_H__

#include "common/adec_config.h"
#include "common/adec_debug.h"

#define IPC_END_FLAG        0x00444E45

#define IPC_DBG_ERR(_FMT,...)   ADEC_DBG_ERR(ADEC_DBG_INDEX_IPC, _FMT, ##__VA_ARGS__)
#define IPC_DBG_LOW(_FMT,...)   ADEC_DBG_LOW(ADEC_DBG_INDEX_IPC, _FMT, ##__VA_ARGS__)
#define IPC_DBG(_FMT,...)       ADEC_DBG(ADEC_DBG_INDEX_IPC, _FMT, ##__VA_ARGS__)

#define ADEC_OPT_IPC_USE_ASSERT             1

#if defined(ADEC_OPT_IPC_USE_ASSERT) && (ADEC_OPT_IPC_USE_ASSERT == 1)
#define IPC_ASSERT          ADEC_ASSERT
#define IPC_ASSERT_STR      ADEC_ASSERT_STR
#else
#define IPC_ASSERT(...)
#define IPC_ASSERT_STR(...)
#endif

typedef struct _IpcInfo{
    IpcRegister          writeOffsetAddr;
    IpcRegister          readOffsetAddr;
    IpcSendIntFunc       interruptFunc;
    void                *interruptParam;
    void                *physicalAddr;
    void                *logicalAddr;
    unsigned int         syncWord;
    unsigned int         maxSize;
    IpcRole              role;
    IpcWraparoundAction  wraparoundAction;
    unsigned int         nextReadAddr;
}IpcInfo;



#endif
