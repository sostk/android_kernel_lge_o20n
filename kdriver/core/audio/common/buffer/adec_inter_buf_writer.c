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
#include "adec_inter_buf_writer.h"
#include "adec_buf.h"
#include "adec_buf_dbg.h"
#include "adec_buf_reg_api.h"
#include "adec_buf_evt.h"

#include "common/log.h"

logm_define (buf_writer, log_level_noti);

#define trace(fmt,args...)      logm_trace(buf_writer,fmt,##args)
#define debug(fmt,args...)      logm_debug(buf_writer,fmt,##args)
#define info(fmt,args...)       logm_info(buf_writer,fmt,##args)
#define noti(fmt,args...)       logm_noti(buf_writer,fmt,##args)
#define error(fmt,args...)      logm_error(buf_writer,fmt,##args)


///////////////////////////////////////////////////////////////////////////////
// Type Definition
///////////////////////////////////////////////////////////////////////////////

typedef struct _ADEC_INTER_BUF_WRITER_T
{
    ADEC_BUF_T super;
    unsigned int cowork_module;
} ADEC_INTER_BUF_WRITER_T;


///////////////////////////////////////////////////////////////////////////////
// Static variables
///////////////////////////////////////////////////////////////////////////////



///////////////////////////////////////////////////////////////////////////////
// Local Function Declaration
///////////////////////////////////////////////////////////////////////////////
static int InterBufWriter_Init (ADEC_BUF_T * buf);

static int InterBufWriter_Ref (ADEC_BUF_T * buf);

static int InterBufWriter_Unref (ADEC_BUF_T * buf);

#ifndef _HIFI4
static int InterBufWriter_GetFreeSize (ADEC_BUF_T * buf)
/*ADEC_SECT_IRAM0_TEXT*/ ;

     static int InterBufWriter_GetUsedSize (ADEC_BUF_T * buf)
/*ADEC_SECT_IRAM0_TEXT*/ ;
#else
static int InterBufWriter_GetFreeSize (ADEC_BUF_T * buf);

static int InterBufWriter_GetUsedSize (ADEC_BUF_T * buf);
#endif // #ifndef _HIFI4

static int InterBufWriter_GetPassSize (ADEC_BUF_T * buf);

static int InterBufWriter_GetAuCnt (ADEC_BUF_T * buf);

static int InterBufWriter_GetMaxSize (ADEC_BUF_T * buf);

static int InterBufWriter_GetMaxAu (ADEC_BUF_T * buf);

static int InterBufWriter_GetMaxAuLength (ADEC_BUF_T * buf);

static int InterBufWriter_CreateNewAu (ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf);

static int InterBufWriter_WriteData (unsigned char *_src, int _length, ADEC_BUF_T * buf);

static int InterBufWriter_WriteDataUser (unsigned char *_src, int _length, ADEC_BUF_T * buf);

static int InterBufWriter_FinishAu (ADEC_BUF_T * buf);

static int InterBufWriter_InsertAu (unsigned char *_src,
    int _length, ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf);

static int InterBufWriter_InsertAuUser (unsigned char *_src,
    int _length, ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf);

static int InterBufWriter_UpdateAu (ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf);

static int InterBufWriter_GetAuInfo (int index,
    _OUT_ int *_offset, _OUT_ ADEC_AU_INFO_T * _au_info, ADEC_BUF_T * buf);

static int InterBufWriter_GetCurrentInfo (_OUT_ int *_offset,
    _OUT_ ADEC_AU_INFO_T * _au_info, ADEC_BUF_T * buf);

static int InterBufWriter_ReadData (_OUT_ unsigned char **_dst,
    _IN_OUT_ int *_size, _OUT_ int *_au_in_data, ADEC_BUF_T * buf);

static int InterBufWriter_FlushData (int _size, ADEC_BUF_T * buf);

static int InterBufWriter_ReadAu (_OUT_ unsigned char **_dst,
    _OUT_ int *_size, _IN_OUT_ int *_au_cnt, ADEC_BUF_T * buf);

static int InterBufWriter_SetRepeat (int _cnt, ADEC_BUF_T * buf);

static int InterBufWriter_RequestData (ADEC_BUF_T * buf);

///////////////////////////////////////////////////////////////////////////////
// Global variables
///////////////////////////////////////////////////////////////////////////////



///////////////////////////////////////////////////////////////////////////////
// Implementation
///////////////////////////////////////////////////////////////////////////////
int InterBufWriter_GetStructSize (void)
{
    return sizeof (ADEC_INTER_BUF_WRITER_T);
}

static int InterBufWriter_CreateFromCommonBufferInternal (ADEC_PROCESSOR_ADAP_IF_T * _adapIf,
    struct _ADEC_COMMON_BUF_T *_commonBufferStruct,
    void *data_buffer,
    unsigned int cowork_module, struct aimc *aimc, struct _ADEC_BUF_T *_struct, int _from_user)
{
    ADEC_INTER_BUF_WRITER_T *intBuf;

    ADEC_BUF_ASSERT (_adapIf != NULL, NULL, NULL, ADEC_ERR_NULL, "adap should not be null.\n");
    ADEC_BUF_ASSERT (_commonBufferStruct != NULL,
        NULL, NULL, ADEC_ERR_NULL, "common buffer should not be null.\n");
    ADEC_BUF_ASSERT (_struct != NULL, NULL, NULL, ADEC_ERR_NULL, "struct should not be null.\n");

    intBuf = (ADEC_INTER_BUF_WRITER_T *) _struct;
    ADEC_MEMSET (NULL, intBuf, 0, sizeof (*intBuf));

    intBuf->super.create_new_au = InterBufWriter_CreateNewAu;
    intBuf->super.flush_data = InterBufWriter_FlushData;
    intBuf->super.get_au_cnt = InterBufWriter_GetAuCnt;
    intBuf->super.get_au_info = InterBufWriter_GetAuInfo;
    intBuf->super.get_current_info = InterBufWriter_GetCurrentInfo;
    intBuf->super.get_free_size = InterBufWriter_GetFreeSize;
    intBuf->super.get_pass_size = InterBufWriter_GetPassSize;
    intBuf->super.get_max_au = InterBufWriter_GetMaxAu;
    intBuf->super.get_max_au_length = InterBufWriter_GetMaxAuLength;
    intBuf->super.get_max_size = InterBufWriter_GetMaxSize;
    intBuf->super.get_used_size = InterBufWriter_GetUsedSize;
    intBuf->super.init = InterBufWriter_Init;
    intBuf->super.read_au = InterBufWriter_ReadAu;
    intBuf->super.read_data = InterBufWriter_ReadData;
    intBuf->super.update_au = InterBufWriter_UpdateAu;
    if (_from_user)
    {
        intBuf->super.insert_au = InterBufWriter_InsertAuUser;
        intBuf->super.write_data = InterBufWriter_WriteDataUser;
    }
    else
    {
        intBuf->super.insert_au = InterBufWriter_InsertAu;
        intBuf->super.write_data = InterBufWriter_WriteData;
    }
    intBuf->super.finish_au = InterBufWriter_FinishAu;

#if (ADEC_OPT_BUF_USE_REPEAT == 1)
    intBuf->super.set_repeat = InterBufWriter_SetRepeat;
#endif
    intBuf->super.request_data = InterBufWriter_RequestData;

    intBuf->super.ref = InterBufWriter_Ref;
    intBuf->super.unref = InterBufWriter_Unref;

    intBuf->super.buf_type = INTER_BUF_WRITER_TYPE;

    ADEC_MUTEX_INIT (&intBuf->super.ref_count_mutex);
    ADEC_MUTEX_INIT (&intBuf->super.lock);
    intBuf->super.ref_count = 1;

    intBuf->super.commonBuf = _commonBufferStruct;
    intBuf->super.data = data_buffer, intBuf->super.adap = _adapIf;
    intBuf->super.aimc = aimc;
    intBuf->cowork_module = cowork_module;

    InterBufWriter_Init (&intBuf->super);

    return ADEC_ERR_NONE;
}

int InterBufWriter_CreateFromCommonBuffer (ADEC_PROCESSOR_ADAP_IF_T * _adapIf,
    struct _ADEC_COMMON_BUF_T *_commonBufferStruct,
    void *data_buffer, unsigned int cowork_module, struct aimc *aimc, struct _ADEC_BUF_T *_struct)
{
    return InterBufWriter_CreateFromCommonBufferInternal (_adapIf, _commonBufferStruct, data_buffer,
        cowork_module, aimc, _struct, 0);
}

int InterBufWriter_CreateFromCommonBufferUser (ADEC_PROCESSOR_ADAP_IF_T * _adapIf,
    struct _ADEC_COMMON_BUF_T *_commonBufferStruct,
    void *data_buffer, unsigned int cowork_module, struct aimc *aimc, struct _ADEC_BUF_T *_struct)
{
    return InterBufWriter_CreateFromCommonBufferInternal (_adapIf, _commonBufferStruct, data_buffer,
        cowork_module, aimc, _struct, 1);
}

ADEC_RESULT InterBufWriter_UpdateStatus (ADEC_BUF_T * buf, ADEC_COMMON_BUF_STATUS_T * status)
{
    ADEC_RESULT result = ADEC_ERR_NONE;
    ADEC_INTER_BUF_WRITER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_WRITER_T *) buf;
    debug ("buf %x, update  read index %d -> %d, offset %d -> %d\n",
        intBuf->super.offset,
        intBuf->super.status.readIndex, status->readIndex,
        intBuf->super.status.readOffset, status->readOffset);

    intBuf->super.status.readIndex = status->readIndex;
    intBuf->super.status.readOffset = status->readOffset;

    return result;
}

static int InterBufWriter_Init (ADEC_BUF_T * buf)
{
    int result;
    ADEC_INTER_BUF_WRITER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_WRITER_T *) buf;

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_Init (&intBuf->super);

    WRITE_WRITE_INDEX ();
    WRITE_READ_INDEX ();
    WRITE_WRITE_OFFSET ();
    WRITE_READ_OFFSET ();
    WRITE_IS_ALLOCATED ();
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufWriter_Ref (ADEC_BUF_T * buf)
{
    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    return CommonBuffer_Ref (buf);
}

static int InterBufWriter_Unref (ADEC_BUF_T * buf)
{
    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    return CommonBuffer_Unref (buf);
}

static int InterBufWriter_GetFreeSize (ADEC_BUF_T * buf)
{
    int result;
    ADEC_INTER_BUF_WRITER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_WRITER_T *) buf;

    READ_WRITE_OFFSET ();
    READ_READ_OFFSET ();

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_GetFreeSize (&intBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufWriter_GetPassSize (ADEC_BUF_T * buf)
{
    return 0;
}

static int InterBufWriter_GetUsedSize (ADEC_BUF_T * buf)
{
    int result;
    ADEC_INTER_BUF_WRITER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_WRITER_T *) buf;

    READ_WRITE_OFFSET ();
    READ_READ_OFFSET ();

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_GetUsedSize (&intBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufWriter_GetAuCnt (ADEC_BUF_T * buf)
{
    int result;
    ADEC_INTER_BUF_WRITER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_WRITER_T *) buf;

    READ_WRITE_INDEX ();
    READ_READ_INDEX ();
    READ_IS_ALLOCATED ();

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_GetAuCnt (&intBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufWriter_GetMaxSize (ADEC_BUF_T * buf)
{
    int result;
    ADEC_INTER_BUF_WRITER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_WRITER_T *) buf;

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_GetMaxSize (&intBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufWriter_GetMaxAu (ADEC_BUF_T * buf)
{
    int result;
    ADEC_INTER_BUF_WRITER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_WRITER_T *) buf;

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_GetMaxAu (&intBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufWriter_GetMaxAuLength (ADEC_BUF_T * buf)
{
    int result;
    ADEC_INTER_BUF_WRITER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_WRITER_T *) buf;

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_GetMaxAuLength (&intBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufWriter_CreateNewAu (ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf)
{
    int result;
    ADEC_INTER_BUF_WRITER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_WRITER_T *) buf;

    ADEC_MUTEX_LOCK (&buf->lock);
    READ_WRITE_INDEX ();
    READ_READ_INDEX ();
    READ_WRITE_OFFSET ();
    READ_IS_ALLOCATED ();

    result = CommonBuffer_CreateNewAu (_info, &intBuf->super);

    WRITE_WRITE_INDEX ();
    WRITE_IS_ALLOCATED ();
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufWriter_WriteDataInternal (unsigned char *_src,
    int _length, ADEC_BUF_T * buf, int _from_user)
{
    int result;
    ADEC_INTER_BUF_WRITER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_WRITER_T *) buf;

    //ADEC_MUTEX_LOCK (&buf->lock);
    READ_WRITE_INDEX ();
    READ_READ_INDEX ();
    READ_IS_ALLOCATED ();
    READ_WRITE_OFFSET ();
    READ_READ_OFFSET ();

    if (_from_user)
    {
        result = CommonBuffer_WriteDataUser (_src, _length, &intBuf->super);
    }
    else
    {
        result = CommonBuffer_WriteData (_src, _length, &intBuf->super);
    }

    WRITE_WRITE_INDEX ();
    WRITE_IS_ALLOCATED ();
    WRITE_WRITE_OFFSET ();
    //ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufWriter_WriteData (unsigned char *_src, int _length, ADEC_BUF_T * buf)
{
    return InterBufWriter_WriteDataInternal (_src, _length, buf, 0);
}

static int InterBufWriter_WriteDataUser (unsigned char *_src, int _length, ADEC_BUF_T * buf)
{
    return InterBufWriter_WriteDataInternal (_src, _length, buf, 1);
}

static int InterBufWriter_FinishAu (ADEC_BUF_T * buf)
{
    int result;
    ADEC_INTER_BUF_WRITER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_WRITER_T *) buf;

    ADEC_MUTEX_LOCK (&buf->lock);
    READ_WRITE_INDEX ();
    READ_READ_INDEX ();
    READ_WRITE_OFFSET ();
    READ_IS_ALLOCATED ();

    result = CommonBuffer_FinishAu (&intBuf->super);

    WRITE_WRITE_INDEX ();
    WRITE_IS_ALLOCATED ();
    ADEC_MUTEX_RELEASE (&buf->lock);

    ashbuf_notify_write (intBuf->super.aimc, buf, intBuf->cowork_module);

    return result;
}

static int InterBufWriter_InsertAuInternal (unsigned char *_src,
    int _length, ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf, int _from_user)
{
    int result;
    ADEC_INTER_BUF_WRITER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_WRITER_T *) buf;

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_CreateNewAu (_info, &intBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);
    if (result != ADEC_ERR_NONE)
    {
        debug ("Fail to create au\n");
        return result;
    }

    if (_from_user)
    {
        result = CommonBuffer_WriteDataUser (_src, _length, &intBuf->super);
    }
    else
    {
        result = CommonBuffer_WriteData (_src, _length, &intBuf->super);
    }
    if (result != ADEC_ERR_NONE)
    {
        intBuf->super.status.indexAllocated = 0;
        error ("Fail to write data\n");
        return result;
    }

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_FinishAu (&intBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    ashbuf_notify_write (intBuf->super.aimc, buf, intBuf->cowork_module);

    return result;
}

static int InterBufWriter_InsertAu (unsigned char *_src,
    int _length, ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf)
{
    return InterBufWriter_InsertAuInternal (_src, _length, _info, buf, 0);
}

static int InterBufWriter_InsertAuUser (unsigned char *_src,
    int _length, ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf)
{
    return InterBufWriter_InsertAuInternal (_src, _length, _info, buf, 1);
}

static int InterBufWriter_UpdateAu (ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf)
{
    int result;
    ADEC_INTER_BUF_WRITER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_WRITER_T *) buf;

    ADEC_MUTEX_LOCK (&buf->lock);
    READ_READ_INDEX ();
    READ_IS_ALLOCATED ();

    result = CommonBuffer_UpdateAu (_info, &intBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufWriter_GetAuInfo (int _index,
    _OUT_ int *_offset, _OUT_ ADEC_AU_INFO_T * _au_info, ADEC_BUF_T * buf)
{
    return -ADEC_ERR_PERMISSION;
}

static int InterBufWriter_GetCurrentInfo (_OUT_ int *_offset,
    _OUT_ ADEC_AU_INFO_T * _au_info, ADEC_BUF_T * buf)
{
    return -ADEC_ERR_PERMISSION;
}

static int InterBufWriter_ReadData (_OUT_ unsigned char **_dst,
    _IN_OUT_ int *_size, _OUT_ int *_au_in_data, ADEC_BUF_T * buf)
{
    return -ADEC_ERR_PERMISSION;
}

static int InterBufWriter_FlushData (int _size, ADEC_BUF_T * buf)
{
    return -ADEC_ERR_PERMISSION;
}

static int InterBufWriter_ReadAu (_OUT_ unsigned char **_dst,
    _OUT_ int *_size, _IN_OUT_ int *_au_cnt, ADEC_BUF_T * buf)
{
    return -ADEC_ERR_PERMISSION;
}

static int InterBufWriter_SetRepeat (int _cnt, ADEC_BUF_T * buf)
{
    int result;
    ADEC_INTER_BUF_WRITER_T *intBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    intBuf = (ADEC_INTER_BUF_WRITER_T *) buf;

    ADEC_MUTEX_LOCK (&buf->lock);
    READ_READ_INDEX ();
    READ_WRITE_INDEX ();
    READ_WRITE_OFFSET ();
    READ_READ_OFFSET ();

    result = CommonBuffer_SetRepeat (_cnt, &intBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return result;
}

static int InterBufWriter_RequestData (ADEC_BUF_T * buf)
{
    return -ADEC_ERR_PERMISSION;
}

#if (ADEC_OPT_CODE == CODE_KERNEL)
EXPORT_SYMBOL (InterBufWriter_CreateFromCommonBuffer);
EXPORT_SYMBOL (InterBufWriter_GetStructSize);
#endif
