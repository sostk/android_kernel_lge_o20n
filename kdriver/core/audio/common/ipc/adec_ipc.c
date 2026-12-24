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
 *  @file adec_ipc.c
 *
 *
 *  @author     Jung, Kyung Soon (kyungsoon.jung@leg.com)
 *  @version    0.0.1
 *  @date       2012-03-15
 *  @note
 *  @see        http://www.lge.com
 *  @addtogroup ADEC_COMMON
 *  @{
 */

#include "common/adec_common.h"
#include "common/adec_reg_api.h"

#include "ipc/adec_ipc.h"
#include "ipc/adec_ipc_internal.h"

#include "common/log.h"

logm_define (com_ipc, log_level_noti);
#define trace(fmt,args...)	logm_trace(com_ipc,fmt,##args)
#define debug(fmt,args...)	logm_debug(com_ipc,fmt,##args)
#define info(fmt,args...)	logm_info(com_ipc,fmt,##args)
#define noti(fmt,args...)	logm_noti(com_ipc,fmt,##args)
#define error(fmt,args...)	logm_error(com_ipc,fmt,##args)

static void *IPC_MEM_MOD = NULL;

static ADEC_MUTEX_DECLARE (gIpcGlobalMutex);

#if 1
#define IPC_LOCK()      ADEC_MUTEX_LOCK(&gIpcGlobalMutex)
#define IPC_RELEASE()   ADEC_MUTEX_RELEASE(&gIpcGlobalMutex)
#else
#define IPC_LOCK()
#define IPC_RELEASE()
#endif


int IPC_GetStructSize ()
{
    return sizeof (IpcInfo);
}

ADEC_RESULT IPC_Init (void *_ipc,
    IpcRegister _writeAddr,
    IpcRegister _readAddr,
    unsigned int _syncWord,
    unsigned int _memSize, void *_physicalAddr, void *_logicalAddr, IpcRole _ipcRole)
{
    IpcInfo *ipc;

    IPC_ASSERT_STR (_ipc != NULL, return ADEC_ERR_NULL, "_ipc should not be null\n");

    ipc = (IpcInfo *) _ipc;

    ipc->writeOffsetAddr = _writeAddr;
    ipc->readOffsetAddr = _readAddr;
    ipc->syncWord = _syncWord;
    ipc->maxSize = _memSize;
    ipc->physicalAddr = _physicalAddr;
    ipc->logicalAddr = _logicalAddr;
    ipc->role = _ipcRole;
    ipc->interruptFunc = NULL;
    ipc->interruptParam = NULL;

    return ADEC_ERR_NONE;
}

ADEC_RESULT IPC_ClearRegister (void *_ipc, int _force)
{
    IpcInfo *ipc;
    unsigned int readOffset;
    unsigned int writeOffset;

    IPC_ASSERT_STR (_ipc != NULL, return ADEC_ERR_NULL, "_ipc should not be null\n");

    ipc = (IpcInfo *) _ipc;

    writeOffset = ADEC_ReadRegister (ipc->writeOffsetAddr);
    readOffset = ADEC_ReadRegister (ipc->readOffsetAddr);

    if (writeOffset != readOffset && _force == 0)
    {
        return ADEC_ERR_GENERAL;
    }

    ADEC_WriteRegister (ipc->writeOffsetAddr, 0);
    ADEC_WriteRegister (ipc->readOffsetAddr, 0);

    return ADEC_ERR_NONE;
}

enum
{
    VALIDATE_CNT = 100,
};


ADEC_RESULT IPC_WriteCommand (void *_ipc, IpcHeader * _ipcHeader, void *_param, int _sendIntrrupt)
{
    IpcInfo *ipc;
    unsigned int *startAddr;
    unsigned int *ipcStartAddr;
    unsigned int writeOffset;
    unsigned int readOffset;
    int cnt;

    // sizeof(unsigned int) is eqaul to 4
    // One is for sync byte
    // Another is for ignoring alignment
    /* For New Defense Code for IPC ERROR */
    unsigned int tmpBuffer[(ADEC_CNST_IPC_MAX_SIZE >> 2) + 2];

    int freeSize;
    int cmdLength;

    IPC_ASSERT_STR (_ipc != NULL && _ipcHeader != NULL,
        return ADEC_ERR_NULL, "_ipc & _ipcHeader should not be null\n");

    ipc = (IpcInfo *) _ipc;

    if (IPC_ROLE_WRITER != ipc->role)
    {
        return ADEC_ERR_PERMISSION;
    }

    IPC_LOCK ();

    writeOffset = ADEC_ReadRegister (ipc->writeOffsetAddr);
    readOffset = ADEC_ReadRegister (ipc->readOffsetAddr);

    if (writeOffset < readOffset)
    {
        freeSize = (int) readOffset - (int) writeOffset;
    }
    else
    {
        freeSize = (int) (ipc->maxSize) - (int) writeOffset + (int) readOffset;
    }

    cmdLength = 4;              // sync word
    cmdLength += sizeof (IpcHeader);
    cmdLength += (_ipcHeader->paramLength + 3) & ~3;

    if (cmdLength >= freeSize)
    {
        info ("ipc overflow. length %d, free %d, r/w %d/%d\n", cmdLength, freeSize, readOffset,
            writeOffset);
        IPC_RELEASE ();
        return ADEC_ERR_OVERFLOW;
    }

    if (cmdLength > ADEC_CNST_IPC_MAX_SIZE)
    {
        error ("big param length. %d\n", cmdLength);
        IPC_RELEASE ();
        return ADEC_ERR_RANGE;
    }

    startAddr = (unsigned int *) ipc->logicalAddr;

    IPC_ASSERT (writeOffset < ipc->maxSize, IPC_RELEASE (); return ADEC_ERR_DATA_CORRUPTED);

    if (writeOffset + (unsigned int) cmdLength >= ipc->maxSize)
    {
        if (readOffset <= (unsigned int) cmdLength)
        {
            IPC_RELEASE ();
            return ADEC_ERR_OVERFLOW;
        }
        ipcStartAddr = &startAddr[writeOffset >> 2];
        ipcStartAddr[0] = IPC_END_FLAG;
        ADEC_CACHE_WRITEBACK (ipcStartAddr, 4);
        writeOffset = 0;
    }

    ipcStartAddr = &startAddr[writeOffset >> 2];

    /* Start of the New Defense Code for IPC Write Error(DDR Access Error). 2013.12.26.
       _ipc ==> tmpBuffer ==> ipcStartAddr(startAddr)
     */
    // Build IPC block
    tmpBuffer[0] = ipc->syncWord;
    ADEC_MEMCPY (IPC_MEM_MOD, tmpBuffer + 1, _ipcHeader, sizeof (IpcHeader));
    cnt = 1 + (sizeof (IpcHeader) >> 2);
    if (_ipcHeader->paramLength > 0)
    {
        IPC_ASSERT (_param != NULL, IPC_RELEASE (); return ADEC_ERR_NULL;);
        ADEC_MEMCPY (IPC_MEM_MOD, tmpBuffer + cnt, _param, _ipcHeader->paramLength);
        cnt += (_ipcHeader->paramLength + 3) >> 2;
    }
    IPC_ASSERT (cmdLength == (cnt << 2),;);

    // Copy IPC to memory
    ADEC_MEMCPY (IPC_MEM_MOD, ipcStartAddr, tmpBuffer, cmdLength);
    ADEC_CACHE_WRITEBACK (ipcStartAddr, cmdLength);

    writeOffset += cmdLength;
    ADEC_WriteRegister (ipc->writeOffsetAddr, writeOffset);

    if (_sendIntrrupt && ipc->interruptFunc)
    {
        ipc->interruptFunc (ipc->interruptParam);
    }

    IPC_RELEASE ();
    return ADEC_ERR_NONE;
}


ADEC_RESULT IPC_SetInterrupt (void *_ipc, IpcSendIntFunc _func, void *_param)
{
    IpcInfo *ipc;

    IPC_ASSERT_STR (_ipc != NULL, return ADEC_ERR_NULL, "_ipc should not be null\n");

    ipc = (IpcInfo *) _ipc;

    ipc->interruptFunc = _func;
    ipc->interruptParam = _param;

    return ADEC_ERR_NONE;
}

ADEC_RESULT IPC_ReadHeaderAddr (IpcInfo * ipc, IpcHeader ** _ipcHeader)
{
    IpcHeader *param;
    unsigned int *readPosition;
    unsigned int *endPosition;
    unsigned int writeOffset;
    unsigned int readOffset;
    int usedSize;
    int i, isValid;             /* For New Defense Code for IPC ERROR */


    IPC_ASSERT_STR (ipc != NULL && _ipcHeader != NULL,
        return ADEC_ERR_NULL, "_ipc & _ipcHeader should not be null\n");

    if (IPC_ROLE_READER != ipc->role)
    {
        return ADEC_ERR_PERMISSION;
    }

    writeOffset = ADEC_ReadRegister (ipc->writeOffsetAddr);
    readOffset = ADEC_ReadRegister (ipc->readOffsetAddr);

    if (writeOffset < readOffset)
    {
        usedSize = (int) (ipc->maxSize) - (int) readOffset + (int) writeOffset;
    }
    else
    {
        usedSize = (int) writeOffset - (int) readOffset;
    }

    IPC_ASSERT_STR (usedSize >= 0,
        return ADEC_ERR_DATA_CORRUPTED, "usedSize cannot be smaller than 0\n");

    if (usedSize == 0)
    {
        return ADEC_ERR_UNDERFLOW;
    }

    readPosition = &(((unsigned int *) ipc->logicalAddr)[readOffset >> 2]);
    endPosition = &(((unsigned int *) ipc->logicalAddr)[ipc->maxSize >> 2]);

    ADEC_CACHE_INVALIDATE (readPosition, 4);

    if (*readPosition != ipc->syncWord)
    {
        if (*readPosition == IPC_END_FLAG)
        {
            readOffset = 0;
            if (ipc->wraparoundAction == IPC_WRAPAROUND_REGARD_AS_ERROR)
            {
                ADEC_WriteRegister (ipc->readOffsetAddr, readOffset);
                return ADEC_ERR_WRAPAROUND;
            }
            usedSize = (int) (writeOffset);
            readPosition = (unsigned int *) ipc->logicalAddr;
            ADEC_CACHE_INVALIDATE ((void *) readPosition, 4);
        }
        while (*readPosition != ipc->syncWord && usedSize > 0)
        {
            ADEC_DBG_ERR (ADEC_DBG_INDEX_IPC, "lost sync. %d, %p = 0x%x\n",
                readOffset, readPosition, *readPosition);

            readPosition++;
            usedSize -= 4;
            readOffset += 4;
            if (readPosition >= endPosition)
            {
                IPC_DBG_LOW ("Wrap-around detected during finding sync\n");
                readPosition = &(((unsigned int *) ipc->logicalAddr)[0]);
            }
            ADEC_CACHE_INVALIDATE ((void *) readPosition, 4);
        }
    }

    if (usedSize == 0)
    {
        ADEC_WriteRegister (ipc->readOffsetAddr, readOffset);
        readOffset = ADEC_ReadRegister (ipc->readOffsetAddr);
        IPC_DBG_ERR ("Fail to find sync at [WO:%d][RO:%d][SIZE:%d]\n",
            writeOffset, readOffset, ipc->maxSize);
        // Try to recover IPC
        ADEC_WriteRegister (ipc->readOffsetAddr, writeOffset);
        return ADEC_ERR_DATA_CORRUPTED;
    }

    IPC_ASSERT_STR (*readPosition == ipc->syncWord, return ADEC_ERR_GENERAL;,
        "If reach to this code, Threre has to be sync word at read position\n");

    readPosition++;
    readOffset += 4;

    param = (IpcHeader *) readPosition;
    ADEC_CACHE_INVALIDATE ((void *) param, sizeof (*param));

    /* Start of the New Defense Code for IPC Read Error(DDR Access Error). 2013.12.26. */
    for (i = 0, isValid = 0; i < VALIDATE_CNT; i++)
    {
        if (param->paramLength < ADEC_CNST_IPC_MAX_SIZE)
        {
            unsigned int nextOffset;
            unsigned int *nextPosition;

            nextOffset = readOffset;
            nextOffset += sizeof (IpcHeader);
            nextOffset += (param->paramLength + 3) & ~3;

            // Validate next packet
            if (nextOffset == writeOffset)
            {
                isValid = 1;
                break;
            }
            nextPosition = &(((unsigned int *) ipc->logicalAddr)[nextOffset >> 2]);

            ADEC_CACHE_INVALIDATE ((void *) nextPosition, sizeof (*nextPosition) * 4);
            if (*nextPosition == ipc->syncWord || *nextPosition == IPC_END_FLAG)
            {
                isValid = 1;
                break;
            }

            // If fail to validate, break;
            ADEC_DBG_ERR (ADEC_DBG_INDEX_IPC, "Broken next IPC around %d : %08X %08X %08X %08X",
                nextOffset, nextPosition[0], nextPosition[1], nextPosition[2], nextPosition[3]);
            break;

        }
        ADEC_DBG_ERR (ADEC_DBG_INDEX_IPC, "IPC Reading ERR [CMD:%d][param_len:%d][offset:%d]\n",
            param->cmd, param->paramLength, readOffset);
        ADEC_CACHE_INVALIDATE ((void *) param, ADEC_CNST_IPC_MAX_SIZE);
        ADEC_SLEEP_MS (1);
    }

    if (isValid == 0)
    {
        ADEC_DBG_ERR (ADEC_DBG_INDEX_IPC, "Fail to validate IPC\n");
        // Try to recover IPC
        ADEC_WriteRegister (ipc->readOffsetAddr, writeOffset);
        return ADEC_ERR_CORRUPTED;
    }
    /* End of the New Defense Code for IPC Read Error(DDR Access Error) */

    *_ipcHeader = param;

    ipc->nextReadAddr = readOffset;
    ipc->nextReadAddr += sizeof (IpcHeader);
    ipc->nextReadAddr += (param->paramLength + 3) & ~3;
    ADEC_CACHE_INVALIDATE ((void *) param->param, param->paramLength);

    return ADEC_ERR_NONE;
}

ADEC_RESULT IPC_ReadHeaderDone (IpcInfo * ipc)
{
    ADEC_WriteRegister (ipc->readOffsetAddr, ipc->nextReadAddr);

    return ADEC_ERR_NONE;
}

ADEC_RESULT IPC_ReadCommand (void *_ipc, IpcHeader ** _ipcHeader, unsigned int *_paramLength)
{
    ADEC_RESULT res;

    res = IPC_ReadHeaderAddr (_ipc, _ipcHeader);
    if (res == ADEC_ERR_NONE)
    {
        *_paramLength = (*_ipcHeader)->paramLength;
        IPC_ReadHeaderDone (_ipc);
    }

    return res;
}

ADEC_RESULT IPC_UnreadCommand (void *_ipc, unsigned int _paramLength)
{
    unsigned int *unreadPosition;
    unsigned int writeOffset;
    unsigned int readOffset;
    int unreadOffset;
    IpcInfo *ipc;

    IPC_ASSERT_STR (_ipc != NULL, return ADEC_ERR_NULL, "_ipc should not be null\n");

    ipc = (IpcInfo *) _ipc;

    if (IPC_ROLE_READER != ipc->role)
    {
        return ADEC_ERR_PERMISSION;
    }

    writeOffset = ADEC_ReadRegister (ipc->writeOffsetAddr);
    readOffset = ADEC_ReadRegister (ipc->readOffsetAddr);
    unreadOffset = (int) readOffset - (int) (sizeof (IpcHeader) + _paramLength + 4);

    if (readOffset <= writeOffset)
    {
        if (unreadOffset < 0)
        {
            unsigned int *word = &(((unsigned int *) ipc->logicalAddr)[(ipc->maxSize >> 2) - 1]);       //last word
            while (*word != IPC_END_FLAG && (void *) ipc->logicalAddr < (void *) word)
            {
                --word;
            }

            if (*word != IPC_END_FLAG)
            {
                //underflow more likely to be happened than data corruption.
                ADEC_DBG_ERR (ADEC_DBG_INDEX_IPC,
                    "failed to find END FLAG while wrap-around happens\n");
                return ADEC_ERR_UNDERFLOW;
            }

            readOffset = (void *) word - (void *) ipc->logicalAddr;
            unreadOffset = readOffset - (sizeof (IpcHeader) + _paramLength + 4);

            if (unreadOffset <= writeOffset)
            {
                ADEC_DBG_ERR (ADEC_DBG_INDEX_IPC, "unread offset also bigger than write offset\n");
                return ADEC_ERR_OVERFLOW;
            }
        }
    }
    else if (writeOffset < readOffset)
    {
        if (unreadOffset <= writeOffset)
        {
            ADEC_DBG_ERR (ADEC_DBG_INDEX_IPC, "unread offset also bigger than write offset\n");
            return ADEC_ERR_OVERFLOW;
        }
    }

    unreadPosition = &(((unsigned int *) ipc->logicalAddr)[unreadOffset >> 2]);
    ADEC_CACHE_INVALIDATE (unreadPosition, ADEC_CNST_IPC_CACHE_SIZE);

    if (*unreadPosition != ipc->syncWord)
    {
        ADEC_DBG_ERR (ADEC_DBG_INDEX_IPC, "unread result is not valid");
        return ADEC_ERR_DATA_CORRUPTED;
    }

    ADEC_WriteRegister (ipc->readOffsetAddr, unreadOffset);
    return ADEC_ERR_NONE;
}

int IPC_CheckHasIpc (void *_ipc)
{
    if (IPC_GetUsedSize (_ipc) > 0)
    {
        return 1;
    }

    return 0;
}

int IPC_GetUsedSize (void *_ipc)
{
    IpcInfo *ipc;
    unsigned int writeOffset;
    unsigned int readOffset;
    int usedSize;

    ipc = (IpcInfo *) _ipc;

    IPC_ASSERT_STR (_ipc != NULL, return -ADEC_ERR_NULL, "_ipc should not be null\n");

    writeOffset = ADEC_ReadRegister (ipc->writeOffsetAddr);
    readOffset = ADEC_ReadRegister (ipc->readOffsetAddr);

    if (writeOffset < readOffset)
    {
        usedSize = (int) (ipc->maxSize) - (int) readOffset + (int) writeOffset;
    }
    else
    {
        usedSize = (int) writeOffset - (int) readOffset;
    }

    return usedSize;
}

int IPC_GetFreeSize (void *_ipc)
{
    IpcInfo *ipc;
    unsigned int writeOffset;
    unsigned int readOffset;

    int freeSize;

    IPC_ASSERT_STR (_ipc != NULL, return -ADEC_ERR_NULL, "_ipc should not be null\n");

    ipc = (IpcInfo *) _ipc;

    writeOffset = ADEC_ReadRegister (ipc->writeOffsetAddr);
    readOffset = ADEC_ReadRegister (ipc->readOffsetAddr);

    if (writeOffset < readOffset)
    {
        freeSize = (int) readOffset - (int) writeOffset;
    }
    else
    {
        freeSize = (int) (ipc->maxSize) - (int) writeOffset + (int) readOffset;
    }

    return freeSize;
}

ADEC_RESULT IPC_SetWraparoundAction (void *_ipc, IpcWraparoundAction _wraparoundAction)
{
    IpcInfo *ipc;

    IPC_ASSERT_STR (_ipc != NULL, return ADEC_ERR_NULL;, "_ipc should not be null\n");

    ipc = (IpcInfo *) _ipc;

    IPC_ASSERT (_wraparoundAction == IPC_WRAPAROUND_CONTINUE
        || _wraparoundAction == IPC_WRAPAROUND_REGARD_AS_ERROR, return ADEC_ERR_RANGE;);

    ipc->wraparoundAction = _wraparoundAction;

    return ADEC_ERR_NONE;
}

void IPC_SetIpcMemMode (void *_memmode)
{
    IPC_MEM_MOD = _memmode;
}

/** @} */
