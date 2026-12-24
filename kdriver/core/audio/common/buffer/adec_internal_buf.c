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
#include "adec_internal_buf.h"
#include "adec_common_buf.h"
#include "adec_buf.h"
#include "adec_buf_dbg.h"
#include "adec_buf_evt.h"

#include "common/log.h"

logm_define (buf_internal, log_level_noti);

#define trace(fmt,args...)      logm_trace(buf_internal,fmt,##args)
#define debug(fmt,args...)      logm_debug(buf_internal,fmt,##args)
#define info(fmt,args...)       logm_info(buf_internal,fmt,##args)
#define noti(fmt,args...)       logm_noti(buf_internal,fmt,##args)
#define error(fmt,args...)      logm_error(buf_internal,fmt,##args)


///////////////////////////////////////////////////////////////////////////////
// Macro Definition
///////////////////////////////////////////////////////////////////////////////

#ifndef NULL
#define NULL 0
#endif

///////////////////////////////////////////////////////////////////////////////
// Type Definition
///////////////////////////////////////////////////////////////////////////////
typedef struct _ADEC_INTERNAL_BUFFER_T
{
    ADEC_BUF_T super;

    struct _ADEC_COMMON_BUF_T common_buf[0];
} ADEC_INTERNAL_BUFFER_T;




///////////////////////////////////////////////////////////////////////////////
// Static variables
///////////////////////////////////////////////////////////////////////////////



///////////////////////////////////////////////////////////////////////////////
// Global variables
///////////////////////////////////////////////////////////////////////////////



///////////////////////////////////////////////////////////////////////////////
// Local Function Declaration
///////////////////////////////////////////////////////////////////////////////

static int InternalBuffer_Init (ADEC_BUF_T * _buf);

static int InternalBuffer_Ref (ADEC_BUF_T * _buf);

static int InternalBuffer_Unref (ADEC_BUF_T * _buf);

static int ADEC_SECT_IRAM0_TEXT InternalBuffer_GetFreeSize (ADEC_BUF_T * _buf);

static int InternalBuffer_GetPassSize (ADEC_BUF_T * _buf);

static int ADEC_SECT_IRAM0_TEXT InternalBuffer_GetUsedSize (ADEC_BUF_T * _buf);

static int InternalBuffer_GetAuCnt (ADEC_BUF_T * _buf);

static int InternalBuffer_GetMaxSize (ADEC_BUF_T * _buf);

static int InternalBuffer_GetMaxAu (ADEC_BUF_T * _buf);

static int InternalBuffer_GetMaxAuLength (ADEC_BUF_T * _buf);

static int InternalBuffer_CreateNewAu (ADEC_AU_INFO_T * _info, ADEC_BUF_T * _buf);

static int InternalBuffer_WriteData (unsigned char *_src, int _length, ADEC_BUF_T * _buf);

static int InternalBuffer_FinishAu (ADEC_BUF_T * _buf);

static int InternalBuffer_InsertAu (unsigned char *_src,
    int _length, ADEC_AU_INFO_T * info, ADEC_BUF_T * _buf);

static int InternalBuffer_UpdateAu (ADEC_AU_INFO_T * info, ADEC_BUF_T * _buf);

static int InternalBuffer_GetAuInfo (int index,
    _OUT_ int *_offset, _OUT_ ADEC_AU_INFO_T * _au_info, ADEC_BUF_T * _buf);

static int InternalBuffer_GetCurrentInfo (_OUT_ int *_offset,
    _OUT_ ADEC_AU_INFO_T * _au_info, ADEC_BUF_T * _buf);

static int InternalBuffer_ReadData (_OUT_ unsigned char **_dst,
    _IN_OUT_ int *_size, _OUT_ int *_au_in_data, ADEC_BUF_T * _buf);

static int InternalBuffer_FlushData (int _size, ADEC_BUF_T * _buf);

static int InternalBuffer_ReadAu (_OUT_ unsigned char **_dst,
    _OUT_ int *_size, _IN_OUT_ int *_au_cnt, ADEC_BUF_T * _buf);

static int InternalBuffer_SetRepeat (int _cnt, ADEC_BUF_T * _buf);

static int InternalBuffer_RequestData (ADEC_BUF_T * _buf);

///////////////////////////////////////////////////////////////////////////////
// Implementation
///////////////////////////////////////////////////////////////////////////////
int InternalBuffer_GetStructSize (int _indexCount)
{
    return (sizeof (ADEC_INTERNAL_BUFFER_T) + CommonBuffer_GetStructSize (_indexCount));
}

static void *InternalBuffer_RequestMem (ADEC_AU_INFO_T * _info, unsigned int size, ADEC_BUF_T * buf)
{
    void *result;

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_RequestMem (_info, buf, size);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int _InternalBuffer_CreateBuffer (unsigned char *_baseAddr,
    int actualBufSize, int _maxAuSize, int _indexCount, ADEC_INTERNAL_BUFFER_T * intBuf, int new)
{
    int result;

    ADEC_BUF_ASSERT (_baseAddr != NULL && intBuf != NULL,
        NULL, NULL, ADEC_ERR_NULL, "_baseAddr && intBuf should not be null.\n");

    ADEC_MEMSET (NULL, intBuf, 0, sizeof (*intBuf));

    if (actualBufSize < 0)
    {
        return -ADEC_ERR_RANGE;
    }

    intBuf->super.commonBuf = intBuf->common_buf;
    intBuf->super.data = _baseAddr;
    intBuf->super.adap = DEFAULT_PROCESSOR_ADAP;
    if (new)
    {
        result = CommonBuffer_Create2 (_maxAuSize, _indexCount, &intBuf->super);
    }
    else
    {
        result = CommonBuffer_Create (actualBufSize, _maxAuSize, _indexCount, &intBuf->super);
    }
    if (result != ADEC_ERR_NONE)
    {
        return result;
    }

    intBuf->super.create_new_au = InternalBuffer_CreateNewAu;
    intBuf->super.request_mem = InternalBuffer_RequestMem;
    intBuf->super.flush_data = InternalBuffer_FlushData;
    intBuf->super.get_au_cnt = InternalBuffer_GetAuCnt;
    intBuf->super.get_au_info = InternalBuffer_GetAuInfo;
    intBuf->super.get_current_info = InternalBuffer_GetCurrentInfo;
    intBuf->super.get_free_size = InternalBuffer_GetFreeSize;
    intBuf->super.get_pass_size = InternalBuffer_GetPassSize;
    intBuf->super.get_max_au = InternalBuffer_GetMaxAu;
    intBuf->super.get_max_au_length = InternalBuffer_GetMaxAuLength;
    intBuf->super.get_max_size = InternalBuffer_GetMaxSize;
    intBuf->super.get_used_size = InternalBuffer_GetUsedSize;
    intBuf->super.init = InternalBuffer_Init;
    intBuf->super.insert_au = InternalBuffer_InsertAu;
    intBuf->super.read_au = InternalBuffer_ReadAu;
    intBuf->super.read_data = InternalBuffer_ReadData;
    intBuf->super.update_au = InternalBuffer_UpdateAu;
    intBuf->super.write_data = InternalBuffer_WriteData;
    intBuf->super.finish_au = InternalBuffer_FinishAu;

#if (ADEC_OPT_BUF_USE_REPEAT == 1)
    intBuf->super.set_repeat = InternalBuffer_SetRepeat;
#endif
    intBuf->super.request_data = InternalBuffer_RequestData;

    intBuf->super.ref = InternalBuffer_Ref;
    intBuf->super.unref = InternalBuffer_Unref;

    intBuf->super.buf_type = INTERNAL_BUF_TYPE;

    ADEC_MUTEX_INIT (&intBuf->super.ref_count_mutex);
    ADEC_MUTEX_INIT (&intBuf->super.lock);
    intBuf->super.ref_count = 1;

    return ADEC_ERR_NONE;
}

int InternalBuffer_CreateBuffer (unsigned char *_baseAddr,
    int _bufferSize, int _maxAuSize, int _indexCount, ADEC_BUF_T * intBuf)
{
    return _InternalBuffer_CreateBuffer (_baseAddr, _bufferSize, _maxAuSize, _indexCount,
        (void *) intBuf, 0);
}

ADEC_BUF_T *InternalBuffer_CreateBuffer2 (int au_size, int au_count)
{
    ADEC_INTERNAL_BUFFER_T *int_buf;
    int mem_size;
    int buf_offs;

    buf_offs = InternalBuffer_GetStructSize (au_count);
    mem_size = buf_offs;
    mem_size += au_size * au_count;

    int_buf = ADEC_MALLOC (NULL, mem_size, ADEC_INTERNAL_BUFFER_T);
    if (!int_buf)
    {
        error ("no mem for buf. %d\n", mem_size);
        return NULL;
    }

    if (_InternalBuffer_CreateBuffer ((void *) int_buf + buf_offs,
            0, au_size, au_count, int_buf, 1) < 0)
    {
        error ("buffer init failed\n");
        return NULL;
    }

    return &int_buf->super;
}

static int InternalBuffer_Init (ADEC_BUF_T * buf)
{
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_Init (buf);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int InternalBuffer_Ref (ADEC_BUF_T * buf)
{
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ret = CommonBuffer_Ref (buf);

    return ret;
}

static int InternalBuffer_Unref (ADEC_BUF_T * buf)
{
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ret = CommonBuffer_Unref (buf);

    return ret;
}

static int InternalBuffer_GetFreeSize (ADEC_BUF_T * buf)
{
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_GetFreeSize (buf);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int InternalBuffer_GetPassSize (ADEC_BUF_T * buf)
{
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_GetPassSize (&buf->status);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int InternalBuffer_GetUsedSize (ADEC_BUF_T * buf)
{
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_GetUsedSize (buf);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int InternalBuffer_GetAuCnt (ADEC_BUF_T * buf)
{
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_GetAuCnt (buf);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int InternalBuffer_GetMaxSize (ADEC_BUF_T * buf)
{
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_GetMaxSize (buf);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int InternalBuffer_GetMaxAu (ADEC_BUF_T * buf)
{
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_GetMaxAu (buf);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int InternalBuffer_GetMaxAuLength (ADEC_BUF_T * buf)
{
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_GetMaxAuLength (buf);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int InternalBuffer_CreateNewAu (ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf)
{
    int result;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_CreateNewAu (_info, buf);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InternalBuffer_WriteData (unsigned char *_src, int _length, ADEC_BUF_T * buf)
{
    int result;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    result = CommonBuffer_WriteData (_src, _length, buf);

    return result;
}

static int InternalBuffer_FinishAu (ADEC_BUF_T * buf)
{
    int result;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_FinishAu (buf);
    ADEC_MUTEX_RELEASE (&buf->lock);

    BufEvt_Notify (buf, BM_EVT_WRITE);

    return result;
}

static int InternalBuffer_InsertAu (unsigned char *_src,
    int _length, ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf)
{
    int result;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_CreateNewAu (_info, buf);
    ADEC_MUTEX_RELEASE (&buf->lock);
    if (result != ADEC_ERR_NONE)
    {
        debug ("Fail to create au\n");
        return result;
    }

    result = CommonBuffer_WriteData (_src, _length, buf);
    if (result != ADEC_ERR_NONE)
    {
        buf->status.indexAllocated = 0;
        error ("Fail to write data\n");
        return result;
    }

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_FinishAu (buf);
    ADEC_MUTEX_RELEASE (&buf->lock);

    BufEvt_Notify (buf, BM_EVT_WRITE);

    return result;
}

static int InternalBuffer_UpdateAu (ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf)
{
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_UpdateAu (_info, buf);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int InternalBuffer_GetAuInfo (int _index,
    _OUT_ int *_offset, _OUT_ ADEC_AU_INFO_T * _au_info, ADEC_BUF_T * buf)
{
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_GetAuInfo (_index, _offset, _au_info, buf);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int InternalBuffer_GetCurrentInfo (_OUT_ int *_offset,
    _OUT_ ADEC_AU_INFO_T * _au_info, ADEC_BUF_T * buf)
{
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_GetAuInfo (0, _offset, _au_info, buf);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int InternalBuffer_ReadData (_OUT_ unsigned char **_dst,
    _IN_OUT_ int *_size, _OUT_ int *_au_in_data, ADEC_BUF_T * buf)
{
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_ReadData (_dst, _size, _au_in_data, buf);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int InternalBuffer_FlushData (int _size, ADEC_BUF_T * buf)
{
    int result;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_FlushData (&_size, buf);
    ADEC_MUTEX_RELEASE (&buf->lock);

    if (result == ADEC_ERR_NONE)
        BufEvt_Notify (buf, BM_EVT_READ);

    return result;
}

static int InternalBuffer_ReadAu (_OUT_ unsigned char **_dst,
    _OUT_ int *_size, _IN_OUT_ int *_au_cnt, ADEC_BUF_T * buf)
{
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_ReadAu (_dst, _size, _au_cnt, buf);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int InternalBuffer_SetRepeat (int _cnt, ADEC_BUF_T * buf)
{
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_SetRepeat (_cnt, buf);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int InternalBuffer_RequestData (ADEC_BUF_T * buf)
{
    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    BufEvt_Notify ((ADEC_BUF_T *) buf, BM_EVT_READ);

    return ADEC_ERR_NONE;
}

#if (ADEC_OPT_CODE == CODE_KERNEL)
EXPORT_SYMBOL (InternalBuffer_CreateBuffer);
EXPORT_SYMBOL (InternalBuffer_GetStructSize);
#endif
