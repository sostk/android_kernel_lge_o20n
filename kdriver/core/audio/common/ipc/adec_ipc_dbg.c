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

#include "common/adec_common.h"
#include "common/adec_reg_api.h"

#include "ipc/adec_ipc_dbg.h"
#include "ipc/adec_ipc.h"
#include "ipc/adec_ipc_internal.h"

#define IPC_DBG_MAX_STRING_LENGTH   (ADEC_CNST_IPC_MAX_PARAM_SIZE - 4)

#define DEBUG_END		(('E'<<0) | ('N'<<8) | ('D'<<16) | ('M'<<24))
#define DEBUG_SYNC		(('D'<<0) | ('B'<<8) | ('G'<<16) | ('M'<<24))

#define AUD_ALIGN(n,a)		(((n)+((a)-1))&~((unsigned)((a)-1)))

struct ipcmessage_head
{
    unsigned int sync;          // DEBUG_SYNC
    unsigned int size;          // strlen (str) + 1(tailing zero)
    unsigned int timestamp;     // timestamp when message written

    unsigned char flag;         // AUD_IPCM_FLAG_*
    unsigned char level;        // enum _IPC_DEBUG_TYPE
    unsigned char module;       // legacy module id. enum _ADEC_MODULE_ID
    unsigned char dummy;

    char str[0];                // message. zero terminated
} __attribute__ ((packed));

#if (ADEC_OPT_CODE == CODE_DSP)
#include <string.h>
#include <stdbool.h>
#include <stdarg.h>

#include "common/adec_hal.h"

static ADEC_MUTEX_DECLARE (lock);

static ADEC_RESULT write_message (IpcInfo * ipc, struct ipcmessage_head *ipc_data,
    unsigned int ipc_size)
{
    static bool dropped;
    unsigned int *startAddr;
    unsigned int *ipcStartAddr;
    unsigned int writeOffset;
    unsigned int readOffset;
    int freeSize;

    IPC_ASSERT_STR (ipc != NULL, return ADEC_ERR_NULL, "ipc should not be null\n");

    if (IPC_ROLE_DBG_WRITER != ipc->role)
    {
        return ADEC_ERR_PERMISSION;
    }

    writeOffset = ADEC_ReadRegister (ipc->writeOffsetAddr);
    readOffset = ADEC_ReadRegister (ipc->readOffsetAddr);

    IPC_ASSERT (writeOffset < ipc->maxSize, return ADEC_ERR_DATA_CORRUPTED;);
    IPC_ASSERT (readOffset < ipc->maxSize, return ADEC_ERR_DATA_CORRUPTED;);

    if (writeOffset < readOffset)
        freeSize = (int) readOffset - (int) writeOffset;
    else
        freeSize = (int) (ipc->maxSize) - (int) writeOffset + (int) readOffset;

    if (ipc_size >= freeSize)
    {
        dropped = true;
        return ADEC_ERR_OVERFLOW;
    }

    startAddr = (unsigned int *) ipc->logicalAddr;

    IPC_ASSERT (writeOffset < ipc->maxSize, return ADEC_ERR_DATA_CORRUPTED);

    if (writeOffset + ipc_size + 4 >= ipc->maxSize)
    {
        if (readOffset <= ipc_size)
        {
            dropped = true;
            return ADEC_ERR_OVERFLOW;
        }
        ipcStartAddr = &startAddr[writeOffset >> 2];

        ipcStartAddr[0] = DEBUG_END;
        ADEC_CACHE_WRITEBACK (ipcStartAddr, 4);
        writeOffset = 0;
    }

    if (dropped)
    {
        ipc_data->flag |= AUD_IPCM_FLAG_DROPPED;
        dropped = false;
    }

    ipcStartAddr = &startAddr[writeOffset >> 2];

    /* write header and message */
    ADEC_MEMCPY (NULL, ipcStartAddr, ipc_data, ipc_size);
    writeOffset += ipc_size;

    /* writeback cache and update register */
    ADEC_CACHE_WRITEBACK (ipcStartAddr, ipc_size);
    IPC_ASSERT (writeOffset < ipc->maxSize, return ADEC_ERR_DATA_CORRUPTED;);
    ADEC_WriteRegister (ipc->writeOffsetAddr, writeOffset);

    if (ipc->interruptFunc)
    {
        ipc->interruptFunc (ipc->interruptParam);
    }

    return ADEC_ERR_NONE;
}

static bool use_printf;

int aud_ipcmessage_printf (void)
{
    use_printf = true;
    return 0;
}

int aud_ipcmessage_ipc (void)
{
    use_printf = false;
    return 0;
}

static ADEC_RESULT AUD_IPCM_WriteDebug (void *_ipc, int _module, IPC_DEBUG_TYPE _type, void *data,
    int size /* exclude tailing zero */ )
{
    struct
    {
        struct ipcmessage_head header;
        char str[IPC_DBG_MAX_STRING_LENGTH + 4];
    } __attribute__ ((packed)) ipc_data;
    IpcInfo *ipc = _ipc;
    int i;
    ADEC_RESULT result = ADEC_ERR_NONE;

    if (use_printf)
    {
        extern ssize_t write (int fd, const void *buf, size_t count);
        write (1, data, size - 1);
        return ADEC_ERR_NONE;
    }

    memset (&ipc_data.header, 0, sizeof (ipc_data.header));
    ipc_data.header.sync = DEBUG_SYNC;
    ipc_data.header.timestamp = HAL_GetCurrentStc ();
    ipc_data.header.module = _module;
    ipc_data.header.level = _type;

    for (i = 0; i < size;)
    {
        int copy_size;
        int aligned_size;

        copy_size = size - i;
        if (copy_size > IPC_DBG_MAX_STRING_LENGTH)
        {
            copy_size = IPC_DBG_MAX_STRING_LENGTH;
            ipc_data.header.flag |= AUD_IPCM_FLAG_CONTINUE;
        }
        else
            ipc_data.header.flag &= ~AUD_IPCM_FLAG_CONTINUE;

        memcpy (ipc_data.str, data + i, copy_size);
        ipc_data.str[copy_size] = '\0';
        ipc_data.header.size = copy_size + 1;

        aligned_size = sizeof (ipc_data.header) + AUD_ALIGN (copy_size + 1, 4);
        result = write_message (ipc, &ipc_data.header, aligned_size);
        i += copy_size;
    }

    return result;
}

ADEC_RESULT IPC_WriteDebugV (void *_ipc,
    int _sendIntrrupt, int _module, IPC_DEBUG_TYPE _type, const char *_fmt, va_list ap)
{
    static char *str_buf;
    static int str_buf_size;
    int size;
    ADEC_RESULT result;

    if (!_fmt)
        return ADEC_ERR_NULL;

    if (use_printf || !_ipc)
    {
        vprintf (_fmt, ap);
        return ADEC_ERR_NONE;
    }

    ADEC_MUTEX_LOCK (&lock);
    if (str_buf == NULL && str_buf_size == 0)
    {
        str_buf = malloc (ADEC_CNST_IPC_MAX_PARAM_SIZE);
        if (str_buf == NULL)
        {
            ADEC_MUTEX_RELEASE (&lock);
            return ADEC_ERR_NOT_ENOUGH_MEM;
        }

        str_buf_size = ADEC_CNST_IPC_MAX_PARAM_SIZE;
    }

    while (true)
    {
        char *tmp = NULL;
        size = vsnprintf (str_buf, str_buf_size, _fmt, ap);

        if (size < str_buf_size)
        {
            result = AUD_IPCM_WriteDebug (_ipc, _module, _type, str_buf, size);
            break;
        }

        tmp = realloc (str_buf, str_buf_size + ADEC_CNST_IPC_MAX_PARAM_SIZE);
        if (tmp == NULL)
        {
            fprintf (stderr, "%s.%d: no more memory. size %d\n", __func__, __LINE__,
                str_buf_size + ADEC_CNST_IPC_MAX_PARAM_SIZE);
            result = ADEC_ERR_NOT_ENOUGH_MEM;
            break;
        }

        str_buf = tmp;
        str_buf_size += ADEC_CNST_IPC_MAX_PARAM_SIZE;
    }
    ADEC_MUTEX_RELEASE (&lock);

    return result;
}

void AUD_IPCM_Write (void *_ipc, void *data, int size /* exclude tailing zero */ )
{
    ADEC_MUTEX_LOCK (&lock);
    AUD_IPCM_WriteDebug (_ipc, 0, 0, data, size);
    ADEC_MUTEX_RELEASE (&lock);
}
#else
ADEC_RESULT IPC_WriteDebugV (void *_ipc,
    int _sendIntrrupt, int _module, IPC_DEBUG_TYPE _type, const char *_fmt, va_list ap)
{
    vprintk (_fmt, ap);
    return ADEC_ERR_NONE;
}
#endif

ADEC_RESULT IPC_WriteDebug (void *_ipc,
    int _sendIntrrupt, int _module, IPC_DEBUG_TYPE _type, const char *_fmt, ...)
{
    ADEC_RESULT result;
    va_list args;

    va_start (args, _fmt);
    result = IPC_WriteDebugV (_ipc, _sendIntrrupt, _module, _type, _fmt, args);
    va_end (args);

    return result;
}


ADEC_RESULT IPC_ReadDebug (void *_ipc, PFN_IpcDbgPrint _print_func)
{
    IpcInfo *ipc;
    struct ipcmessage_head *header;
    unsigned int *readPosition;
    unsigned int writeOffset;
    unsigned int readOffset;
    int usedSize;

    IPC_ASSERT_STR (_ipc != NULL, return ADEC_ERR_NULL, "_ipc should not be null\n");

    ipc = (IpcInfo *) _ipc;

    if (IPC_ROLE_DBG_READER != ipc->role)
    {
        IPC_DBG_ERR ("Wrong Defined IPC Role : [Expected %d] - [Real %d]\n", IPC_ROLE_DBG_READER,
            ipc->role);
        return ADEC_ERR_PERMISSION;
    }

    writeOffset = ADEC_ReadRegister (ipc->writeOffsetAddr);
    readOffset = ADEC_ReadRegister (ipc->readOffsetAddr);

    IPC_ASSERT (writeOffset < ipc->maxSize, return ADEC_ERR_DATA_CORRUPTED;);
    IPC_ASSERT (readOffset < ipc->maxSize, return ADEC_ERR_DATA_CORRUPTED;);

    if (writeOffset < readOffset)
    {
        usedSize = (int) (ipc->maxSize) - (int) readOffset + (int) writeOffset;
    }
    else
    {
        usedSize = (int) writeOffset - (int) readOffset;
    }

    IPC_ASSERT_STR (usedSize >= 0,
        return ADEC_ERR_DATA_CORRUPTED,
        "usedSize cannot be smaller than 0 - [used %d][wo %d][ro %d][max %d]\n",
        usedSize, writeOffset, readOffset, ipc->maxSize);

    if (usedSize == 0)
    {
        return ADEC_ERR_UNDERFLOW;
    }

    readPosition = &(((unsigned int *) ipc->logicalAddr)[readOffset >> 2]);

    ADEC_CACHE_INVALIDATE (readPosition, sizeof (unsigned int));
    if (*readPosition != DEBUG_SYNC)
    {
        unsigned int *endPosition;

        if (*readPosition != DEBUG_END)
        {
            IPC_DBG_ERR ("Sync fail (wo = %d, ro = %d). Try to find sync.\n", writeOffset,
                readOffset);
        }

        endPosition = &(((unsigned int *) ipc->logicalAddr)[ipc->maxSize >> 2]);
        // Find Sync
        while (*readPosition != DEBUG_SYNC && usedSize > 0)
        {
            if (*readPosition == DEBUG_END || readPosition >= endPosition)
            {
                usedSize = (int) writeOffset;
                readOffset = 0;
            }
            else
            {
                usedSize -= 4;
                readOffset += 4;
            }

            readPosition = &(((unsigned int *) ipc->logicalAddr)[readOffset >> 2]);
            ADEC_CACHE_INVALIDATE (readPosition, sizeof (unsigned int));
        }
    }

    if (usedSize == 0)
    {
        IPC_ASSERT (readOffset < ipc->maxSize, return ADEC_ERR_DATA_CORRUPTED;);
        ADEC_WriteRegister (ipc->readOffsetAddr, readOffset);
        IPC_DBG_ERR ("Fail to find sync : 0x%08X\n", DEBUG_SYNC);
        return ADEC_ERR_DATA_CORRUPTED;
    }

    IPC_ASSERT_STR (*readPosition == DEBUG_SYNC, return ADEC_ERR_GENERAL;,
        "If reach to this code, Threre has to be sync word at read position\n");

    ADEC_CACHE_INVALIDATE (readPosition, sizeof (*header));
    header = (struct ipcmessage_head *) readPosition;

    if (_print_func)
    {
        ADEC_CACHE_INVALIDATE (header->str, header->size);

        _print_func (header->timestamp, header->flag, header->size, header->str);
    }

    readOffset += sizeof (*header) + AUD_ALIGN (header->size, 4);

    IPC_ASSERT_STR (readOffset < ipc->maxSize,
        ADEC_WriteRegister (ipc->readOffsetAddr, writeOffset);
        return ADEC_ERR_DATA_CORRUPTED;, "readOffset : %08X    writeOffset : %08X\n", readOffset,
        writeOffset);
    ADEC_WriteRegister (ipc->readOffsetAddr, readOffset);
    return ADEC_ERR_NONE;
}



/** @} */
