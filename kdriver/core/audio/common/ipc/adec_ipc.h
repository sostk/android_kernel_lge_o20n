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


/** @file adec_ipc.h
 *  Header file for ADEC IPC
 *  This file defines basic interface of IPC.
 *
 *  @author     Jung, Kyungsoon(kyungsoon.jung@lge.com)
 *  @version    0.1
 *  @date       2012-03-08
 *  @see        http://www.lge.com
 *  @addtogroup ADEC_COMMON
 *  @{
 */

/******************************************************************************
    Header File Guarder
******************************************************************************/
#ifndef __ADEC_IPC_H__
#define __ADEC_IPC_H__

#include "common/adec_common.h"

/******************************************************************************
 * Control Contants
 ******************************************************************************/

/******************************************************************************
 * File Inclusions
 ******************************************************************************/

/******************************************************************************
 * Constant Definitions
 ******************************************************************************/
#define ADEC_CNST_IPC_MAX_SIZE              0x1000
#define ADEC_CNST_IPC_MAX_PARAM_SIZE        (ADEC_CNST_IPC_MAX_SIZE - sizeof(IpcHeader) - 4)
#define ADEC_CNST_IPC_MAX_PARAM_CNT         ((ADEC_CNST_IPC_MAX_SIZE - sizeof(IpcHeader) - 4)>>2)
#define ADEC_CNST_IPC_CACHE_SIZE            64
#define ADEC_CNST_IPC_CACHE_MASK            (~0x3f)


/******************************************************************************
 * Macro Definitions
 ******************************************************************************/

/******************************************************************************
 * Type Definitions
 ******************************************************************************/

typedef void* IpcRegister;

typedef enum _IpcRole{
    IPC_ROLE_WRITER,
    IPC_ROLE_READER,
    IPC_ROLE_DBG_WRITER,
    IPC_ROLE_DBG_READER,
}IpcRole;

typedef enum _IpcWraparoundAction{
    IPC_WRAPAROUND_CONTINUE,
    IPC_WRAPAROUND_REGARD_AS_ERROR,
}IpcWraparoundAction;

typedef struct _IpcSenderInfo
{
    unsigned int    identifier;
    unsigned int    sender;
}IpcSenderInfo;

typedef struct _IpcTargetInfo
{
    union
    {
    unsigned int    action;
    unsigned int    actionFlag;
    };
    unsigned int    optionFlag;
    unsigned int    target;
}IpcTargetInfo;

typedef struct _IpcHeader{
    unsigned int    cmd;
    IpcSenderInfo   senderInfo;
    IpcTargetInfo   targetInfo;
    unsigned int    extField;
    unsigned int    paramLength;
    unsigned char   param[0];
}IpcHeader;

typedef void (*IpcSendIntFunc)(void* _param);


/******************************************************************************
    Function Definitions
******************************************************************************/
/**
 * Retrieve the size of the IPC struct.
 * The value this function returns should be used for allocating memory.
 * IPC module never allocates memory by itself.
 *
 * @return if greater than 0 - size of the IPC structure
 * @return otherwise Error with error code
 */
int IPC_GetStructSize(void);

ADEC_RESULT IPC_Init(
    void* _ipc,
    IpcRegister _writeAddr,
    IpcRegister _readAddr,
    unsigned int _syncWord,
    unsigned int _memSize,
    void* _physicalAddr,
    void* _logicalAddr,
    IpcRole _ipcRole);

ADEC_RESULT IPC_ClearRegister(void* _ipc, int _force);

ADEC_RESULT IPC_WriteCommand(
    void* _ipc,
    IpcHeader* _ipcHeader,
    void* _param,
    int _sendIntrrupt);

ADEC_RESULT IPC_SetInterrupt(
    void* _ipc,
    IpcSendIntFunc _func,
    void* _param);

struct _IpcInfo;
ADEC_RESULT IPC_ReadHeaderAddr(
    struct _IpcInfo* _ipc,
    IpcHeader** _ipcHeader);
ADEC_RESULT IPC_ReadHeaderDone(struct _IpcInfo* ipc);

ADEC_RESULT IPC_ReadCommand(
    void* _ipc,
    IpcHeader** _ipcParam,
    unsigned int* _paramLength);

ADEC_RESULT IPC_UnreadCommand(
    void* _ipc,
    unsigned int _paramLength);

int IPC_CheckHasIpc(void* _ipc);

int IPC_GetUsedSize(void* _ipc);

int IPC_GetFreeSize(void* _ipc);

void IPC_SetIpcMemMode(void* _memmode);

ADEC_RESULT IPC_SetWraparoundAction(void* _ipc, IpcWraparoundAction _wraparoundAction);

#endif

/** @} */
