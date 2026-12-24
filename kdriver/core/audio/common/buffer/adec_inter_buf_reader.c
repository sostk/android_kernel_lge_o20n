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
#include "adec_inter_buf_reader.h"
#include "adec_buf.h"
#include "adec_buf_dbg.h"
#include "adec_buf_reg_api.h"
#include "adec_buf_evt.h"

#include "common/log.h"

logm_define (buf_reader, log_level_noti);

#define trace(fmt,args...)      logm_trace(buf_reader,fmt,##args)
#define debug(fmt,args...)      logm_debug(buf_reader,fmt,##args)
#define info(fmt,args...)       logm_info(buf_reader,fmt,##args)
#define noti(fmt,args...)       logm_noti(buf_reader,fmt,##args)
#define error(fmt,args...)      logm_error(buf_reader,fmt,##args)

///////////////////////////////////////////////////////////////////////////////
// Type Definition
///////////////////////////////////////////////////////////////////////////////
typedef struct _ADEC_INTER_BUF_READER_T
{
    ADEC_BUF_T super;
    unsigned int cowork_module;
} ADEC_INTER_BUF_READER_T;



///////////////////////////////////////////////////////////////////////////////
// Static variables
///////////////////////////////////////////////////////////////////////////////



///////////////////////////////////////////////////////////////////////////////
// Global variables
///////////////////////////////////////////////////////////////////////////////



///////////////////////////////////////////////////////////////////////////////
// Local Function Declaration
///////////////////////////////////////////////////////////////////////////////

static int InterBufReader_Init (ADEC_BUF_T * buf);

static int InterBufReader_Ref (ADEC_BUF_T * buf);

static int InterBufReader_Unref (ADEC_BUF_T * buf);

#ifndef _HIFI4
static int InterBufReader_GetFreeSize (ADEC_BUF_T * buf)
/*ADEC_SECT_IRAM0_TEXT*/ ;

     static int InterBufReader_GetUsedSize (ADEC_BUF_T * buf)
/*ADEC_SECT_IRAM0_TEXT*/ ;
#else
static int InterBufReader_GetFreeSize (ADEC_BUF_T * buf);

static int InterBufReader_GetUsedSize (ADEC_BUF_T * buf);
#endif // #ifndef _HIFI4

static int InterBufReader_GetPassSize (ADEC_BUF_T * buf);

static int InterBufReader_GetAuCnt (ADEC_BUF_T * buf);

static int InterBufReader_GetMaxSize (ADEC_BUF_T * buf);

static int InterBufReader_GetMaxAu (ADEC_BUF_T * buf);

static int InterBufReader_GetMaxAuLength (ADEC_BUF_T * buf);

static int InterBufReader_CreateNewAu (ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf);

static int InterBufReader_WriteData (unsigned char *_src, int _length, ADEC_BUF_T * buf);

static int InterBufReader_FinishAu (ADEC_BUF_T * buf);

static int InterBufReader_InsertAu (unsigned char *_src,
    int _length, ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf);

static int InterBufReader_UpdateAu (ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf);

static int InterBufReader_GetAuInfo (int _index,
    _OUT_ int *_offset, _OUT_ ADEC_AU_INFO_T * _au_info, ADEC_BUF_T * buf);

static int InterBufReader_GetCurrentInfo (_OUT_ int *_offset,
    _OUT_ ADEC_AU_INFO_T * _au_info, ADEC_BUF_T * buf);

static int InterBufReader_ReadData (_OUT_ unsigned char **_dst,
    _IN_OUT_ int *_size, _OUT_ int *_au_in_data, ADEC_BUF_T * buf);

static int InterBufReader_FlushData (int _size, ADEC_BUF_T * buf);

static int InterBufReader_ReadAu (_OUT_ unsigned char **_dst,
    _OUT_ int *_size, _IN_OUT_ int *_au_cnt, ADEC_BUF_T * buf);

static int InterBufReader_SetRepeat (int _cnt, ADEC_BUF_T * buf);

static int InterBufReader_RequestData (ADEC_BUF_T * buf);

///////////////////////////////////////////////////////////////////////////////
// Implementation
///////////////////////////////////////////////////////////////////////////////
int InterBufReader_GetStructSize (void)
{
    return sizeof (ADEC_INTER_BUF_READER_T);
}

int InterBufReader_CreateFromCommonBuffer (ADEC_PROCESSOR_ADAP_IF_T * _adapIf,
    ADEC_COMMON_BUF_T * _commonBufferStruct,
    void *data_buffer, unsigned int cowork_module, struct aimc *aimc, ADEC_BUF_T * _struct)
{
    ADEC_INTER_BUF_READER_T *intBuf;

    ADEC_BUF_ASSERT (_adapIf != NULL, NULL, NULL, ADEC_ERR_NULL, "adap should not be null.\n");
    ADEC_BUF_ASSERT (_commonBufferStruct != NULL,
        NULL, NULL, ADEC_ERR_NULL, "common buffer should not be null.\n");
    ADEC_BUF_ASSERT (_struct != NULL, NULL, NULL, ADEC_ERR_NULL, "struct should not be null.\n");

    intBuf = (ADEC_INTER_BUF_READER_T *) _struct;
    ADEC_MEMSET (NULL, intBuf, 0, sizeof (*intBuf));

    intBuf->super.create_new_au = InterBufReader_CreateNewAu;
    intBuf->super.flush_data = InterBufReader_FlushData;
    intBuf->super.get_au_cnt = InterBufReader_GetAuCnt;
    intBuf->super.get_au_info = InterBufReader_GetAuInfo;
    intBuf->super.get_current_info = InterBufReader_GetCurrentInfo;
    intBuf->super.get_free_size = InterBufReader_GetFreeSize;
    intBuf->super.get_pass_size = InterBufReader_GetPassSize;
    intBuf->super.get_max_au = InterBufReader_GetMaxAu;
    intBuf->super.get_max_au_length = InterBufReader_GetMaxAuLength;
    intBuf->super.get_max_size = InterBufReader_GetMaxSize;
    intBuf->super.get_used_size = InterBufReader_GetUsedSize;
    intBuf->super.init = InterBufReader_Init;
    intBuf->super.insert_au = InterBufReader_InsertAu;
    intBuf->super.read_au = InterBufReader_ReadAu;
    intBuf->super.read_data = InterBufReader_ReadData;
    intBuf->super.update_au = InterBufReader_UpdateAu;
    intBuf->super.write_data = InterBufReader_WriteData;
    intBuf->super.finish_au = InterBufReader_FinishAu;

#if (ADEC_OPT_BUF_USE_REPEAT == 1)
    intBuf->super.set_repeat = InterBufReader_SetRepeat;
#endif
    intBuf->super.request_data = InterBufReader_RequestData;

    intBuf->super.ref = InterBufReader_Ref;
    intBuf->super.unref = InterBufReader_Unref;

    intBuf->super.buf_type = INTER_BUF_READER_TYPE;

    ADEC_MUTEX_INIT (&intBuf->super.ref_count_mutex);
    ADEC_MUTEX_INIT (&intBuf->super.lock);
    intBuf->super.ref_count = 1;

    intBuf->super.commonBuf = _commonBufferStruct;
    intBuf->super.boundary_buf = ADEC_MALLOC (NULL, _commonBufferStruct->accessSize, void);
    intBuf->super.data = data_buffer;
    intBuf->super.adap = _adapIf;

    intBuf->super.status.readOffset = 0;
    intBuf->super.status.readIndex = 0;
    intBuf->super.aimc = aimc;
    intBuf->cowork_module = cowork_module;

    WRITE_READ_INDEX ();
    WRITE_READ_OFFSET ();

    return ADEC_ERR_NONE;
}

ADEC_RESULT InterBufReader_UpdateStatus (ADEC_BUF_T * buf, ADEC_COMMON_BUF_STATUS_T * status)
{
    ADEC_RESULT result = ADEC_ERR_NONE;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    debug ("buf %x, update write index %d -> %d, offset %d -> %d\n",
        buf->offset,
        buf->status.writeIndex, status->writeIndex, buf->status.writeOffset, status->writeOffset);

    buf->status.writeIndex = status->writeIndex;
    buf->status.writeOffset = status->writeOffset;
    buf->status.indexAllocated = status->indexAllocated;

    return result;
}

static int InterBufReader_Init (ADEC_BUF_T * buf)
{
    int result = ADEC_ERR_NONE;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    READ_WRITE_INDEX ();
    READ_WRITE_OFFSET ();

    buf->status.readIndex = buf->status.writeIndex;
    buf->status.readOffset = buf->status.writeOffset;

    //WRITE_WRITE_INDEX();
    WRITE_READ_INDEX ();
    //WRITE_WRITE_OFFSET();
    WRITE_READ_OFFSET ();
    //WRITE_IS_ALLOCATED();
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufReader_Ref (ADEC_BUF_T * buf)
{
    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    return CommonBuffer_Ref (buf);
}

static int InterBufReader_Unref (ADEC_BUF_T * buf)
{
    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    return CommonBuffer_Unref (buf);
}

static int InterBufReader_GetFreeSize (ADEC_BUF_T * buf)
{
    int result;
    ADEC_INTER_BUF_READER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_READER_T *) buf;

    READ_WRITE_OFFSET ();
    READ_READ_OFFSET ();

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_GetFreeSize (&intBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufReader_GetPassSize (ADEC_BUF_T * buf)
{
    int result;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_GetPassSize (&buf->status);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufReader_GetUsedSize (ADEC_BUF_T * buf)
{
    int result;
    ADEC_INTER_BUF_READER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_READER_T *) buf;

    READ_WRITE_OFFSET ();
    READ_READ_OFFSET ();

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_GetUsedSize (&intBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufReader_GetAuCnt (ADEC_BUF_T * buf)
{
    int result;
    ADEC_INTER_BUF_READER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_READER_T *) buf;

    READ_WRITE_INDEX ();
    READ_READ_INDEX ();
    READ_IS_ALLOCATED ();

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_GetAuCnt (&intBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufReader_GetMaxSize (ADEC_BUF_T * buf)
{
    int result;
    ADEC_INTER_BUF_READER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_READER_T *) buf;

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_GetMaxSize (&intBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufReader_GetMaxAu (ADEC_BUF_T * buf)
{
    int result;
    ADEC_INTER_BUF_READER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_READER_T *) buf;

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_GetMaxAu (&intBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufReader_GetMaxAuLength (ADEC_BUF_T * buf)
{
    int result;
    ADEC_INTER_BUF_READER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_READER_T *) buf;

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_GetMaxAuLength (&intBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufReader_CreateNewAu (ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf)
{
    return -ADEC_ERR_PERMISSION;
}

static int InterBufReader_WriteData (unsigned char *_src, int _length, ADEC_BUF_T * buf)
{
    return -ADEC_ERR_PERMISSION;
}

static int InterBufReader_FinishAu (ADEC_BUF_T * buf)
{
    return -ADEC_ERR_PERMISSION;
}

static int InterBufReader_InsertAu (unsigned char *_src,
    int _length, ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf)
{
    return -ADEC_ERR_PERMISSION;
}

static int InterBufReader_UpdateAu (ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf)
{
    return -ADEC_ERR_PERMISSION;
}

static int InterBufReader_GetAuInfo (int _index,
    _OUT_ int *_offset, _OUT_ ADEC_AU_INFO_T * _au_info, ADEC_BUF_T * buf)
{
    int result;
    ADEC_INTER_BUF_READER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_READER_T *) buf;

    READ_READ_INDEX ();
    READ_WRITE_INDEX ();
    READ_IS_ALLOCATED ();

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_GetAuInfo (_index, _offset, _au_info, &intBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufReader_GetCurrentInfo (_OUT_ int *_offset,
    _OUT_ ADEC_AU_INFO_T * _au_info, ADEC_BUF_T * buf)
{
    int result;
    ADEC_INTER_BUF_READER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_READER_T *) buf;

    READ_READ_INDEX ();
    READ_WRITE_INDEX ();
    READ_IS_ALLOCATED ();

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_GetCurrentInfo (_offset, _au_info, &intBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufReader_ReadData (_OUT_ unsigned char **_dst,
    _IN_OUT_ int *_size, _OUT_ int *_au_in_data, ADEC_BUF_T * buf)
{
    int result;
    ADEC_INTER_BUF_READER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_READER_T *) buf;

    READ_WRITE_INDEX ();
    READ_READ_INDEX ();
    READ_IS_ALLOCATED ();
    READ_WRITE_OFFSET ();
    READ_READ_OFFSET ();

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_ReadData (_dst, _size, _au_in_data, &intBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufReader_FlushData (int _size, ADEC_BUF_T * buf)
{
    int result;
    int previousRepeat;
    ADEC_INTER_BUF_READER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_READER_T *) buf;

    ADEC_MUTEX_LOCK (&buf->lock);
    READ_WRITE_INDEX ();
    READ_READ_INDEX ();
    READ_IS_ALLOCATED ();
    READ_WRITE_OFFSET ();
    READ_READ_OFFSET ();

#if (ADEC_OPT_BUF_USE_REPEAT == 1)
    previousRepeat = intBuf->super.commonBuf->repeatCnt;
#endif

    result = CommonBuffer_FlushData (&_size, &intBuf->super);

    WRITE_READ_INDEX ();
    WRITE_READ_OFFSET ();

#if (ADEC_OPT_BUF_USE_REPEAT == 1)
    if (previousRepeat != intBuf->super.commonBuf->repeatCnt)
    {
        WRITE_WRITE_INDEX ();
        WRITE_WRITE_OFFSET ();
    }
#endif
    ADEC_MUTEX_RELEASE (&buf->lock);

    ashbuf_notify_read (intBuf->super.aimc, buf, intBuf->cowork_module);

    return result;
}

static int InterBufReader_ReadAu (_OUT_ unsigned char **_dst,
    _OUT_ int *_size, _IN_OUT_ int *_au_cnt, ADEC_BUF_T * buf)
{
    int result;
    ADEC_INTER_BUF_READER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_READER_T *) buf;

    ADEC_MUTEX_LOCK (&buf->lock);
    READ_WRITE_INDEX ();
    READ_READ_INDEX ();
    READ_IS_ALLOCATED ();
    READ_WRITE_OFFSET ();
    READ_READ_OFFSET ();

    result = CommonBuffer_ReadAu (_dst, _size, _au_cnt, &intBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufReader_SetRepeat (int _cnt, ADEC_BUF_T * buf)
{
    return -ADEC_ERR_PERMISSION;
}

static int InterBufReader_RequestData (ADEC_BUF_T * buf)
{
    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    return ADEC_ERR_NONE;
}

#if (ADEC_OPT_CODE == CODE_KERNEL)
EXPORT_SYMBOL (InterBufReader_GetStructSize);
EXPORT_SYMBOL (InterBufReader_CreateFromCommonBuffer);
#endif
