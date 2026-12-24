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
#include "adec_multi_sink_client.h"
#include "adec_multi_sink_common.h"
#include "adec_common_buf.h"
#include "adec_buf_dbg.h"
#include "adec_buf_evt.h"

#include "common/log.h"

logm_define (buf_multc, log_level_noti);

#define trace(fmt,args...)      logm_trace(buf_multc,fmt,##args)
#define debug(fmt,args...)      logm_debug(buf_multc,fmt,##args)
#define info(fmt,args...)       logm_info(buf_multc,fmt,##args)
#define noti(fmt,args...)       logm_noti(buf_multc,fmt,##args)
#define error(fmt,args...)      logm_error(buf_multc,fmt,##args)

///////////////////////////////////////////////////////////////////////////////
// Macro Definition
///////////////////////////////////////////////////////////////////////////////




///////////////////////////////////////////////////////////////////////////////
// Type Definition
///////////////////////////////////////////////////////////////////////////////

typedef struct _ADEC_MULTI_SINK_CLIENT_T
{
    ADEC_BUF_T super;
    int clentIndex;
    void *mainBuf;
} ADEC_MULTI_SINK_CLIENT_T;


///////////////////////////////////////////////////////////////////////////////
// Static variables
///////////////////////////////////////////////////////////////////////////////



///////////////////////////////////////////////////////////////////////////////
// Local Function Declaration
///////////////////////////////////////////////////////////////////////////////

static int MultiSinkClient_Init (ADEC_BUF_T * buf);

static int MultiSinkClient_Ref (ADEC_BUF_T * buf);

static int MultiSinkClient_Unref (ADEC_BUF_T * buf);

static int /*ADEC_SECT_IRAM0_TEXT */ MultiSinkClient_GetFreeSize (ADEC_BUF_T * buf);

static int MultiSinkClient_GetPassSize (ADEC_BUF_T * buf);

static int /*ADEC_SECT_IRAM0_TEXT */ MultiSinkClient_GetUsedSize (ADEC_BUF_T * buf);

static int MultiSinkClient_GetAuCnt (ADEC_BUF_T * buf);

static int MultiSinkClient_GetMaxSize (ADEC_BUF_T * buf);

static int MultiSinkClient_GetMaxAu (ADEC_BUF_T * buf);

static int MultiSinkClient_GetMaxAuLength (ADEC_BUF_T * buf);

static int MultiSinkClient_CreateNewAu (ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf);

static int MultiSinkClient_WriteData (unsigned char *_src, int _length, ADEC_BUF_T * buf);

static int MultiSinkClient_FinishAu (ADEC_BUF_T * buf);

static int MultiSinkClient_InsertAu (unsigned char *_src,
    int _length, ADEC_AU_INFO_T * info, ADEC_BUF_T * buf);

static int MultiSinkClient_UpdateAu (ADEC_AU_INFO_T * info, ADEC_BUF_T * buf);

static int MultiSinkClient_GetAuInfo (int index,
    _OUT_ int *_offset, _OUT_ ADEC_AU_INFO_T * _au_info, ADEC_BUF_T * buf);

static int MultiSinkClient_GetCurrentInfo (_OUT_ int *_offset,
    _OUT_ ADEC_AU_INFO_T * _au_info, ADEC_BUF_T * buf);

static int MultiSinkClient_ReadData (_OUT_ unsigned char **_dst,
    _IN_OUT_ int *_size, _OUT_ int *_au_in_data, ADEC_BUF_T * buf);

static int MultiSinkClient_FlushData (int _size, ADEC_BUF_T * buf);

static int MultiSinkClient_ReadAu (_OUT_ unsigned char **_dst,
    _OUT_ int *_size, _IN_OUT_ int *_au_cnt, ADEC_BUF_T * buf);

static int MultiSinkClient_SetRepeat (int _cnt, ADEC_BUF_T * buf);

static int MultiSinkClient_RequestData (ADEC_BUF_T * buf);

///////////////////////////////////////////////////////////////////////////////
// Global variables
///////////////////////////////////////////////////////////////////////////////



///////////////////////////////////////////////////////////////////////////////
// Implementation
///////////////////////////////////////////////////////////////////////////////

int MultiSinkClient_GetStructSize ()
{
    return sizeof (ADEC_MULTI_SINK_CLIENT_T);
}

int MultiSinkClient_Create (void *_struct)
{
    ADEC_MULTI_SINK_CLIENT_T *client;

    ADEC_BUF_ASSERT (_struct != NULL, NULL, NULL, ADEC_ERR_NULL, "_struct shuld not be null\n");

    client = (ADEC_MULTI_SINK_CLIENT_T *) _struct;

    //TODO : Buffer별 Mem Mode 설정.
    ADEC_MEMSET (NULL, client, 0, sizeof (ADEC_MULTI_SINK_CLIENT_T));

    client->super.create_new_au = MultiSinkClient_CreateNewAu;
    client->super.flush_data = MultiSinkClient_FlushData;
    client->super.get_au_cnt = MultiSinkClient_GetAuCnt;
    client->super.get_au_info = MultiSinkClient_GetAuInfo;
    client->super.get_current_info = MultiSinkClient_GetCurrentInfo;
    client->super.get_free_size = MultiSinkClient_GetFreeSize;
    client->super.get_pass_size = MultiSinkClient_GetPassSize;
    client->super.get_max_au = MultiSinkClient_GetMaxAu;
    client->super.get_max_au_length = MultiSinkClient_GetMaxAuLength;
    client->super.get_max_size = MultiSinkClient_GetMaxSize;
    client->super.get_used_size = MultiSinkClient_GetUsedSize;
    client->super.init = MultiSinkClient_Init;
    client->super.insert_au = MultiSinkClient_InsertAu;
    client->super.read_au = MultiSinkClient_ReadAu;
    client->super.read_data = MultiSinkClient_ReadData;
    client->super.update_au = MultiSinkClient_UpdateAu;
    client->super.write_data = MultiSinkClient_WriteData;
    client->super.finish_au = MultiSinkClient_FinishAu;

#if (ADEC_OPT_BUF_USE_REPEAT == 1)
    client->super.set_repeat = MultiSinkClient_SetRepeat;
#endif
    client->super.request_data = MultiSinkClient_RequestData;

    client->super.ref = MultiSinkClient_Ref;
    client->super.unref = MultiSinkClient_Unref;

    client->super.buf_type = MULTI_SINK_BUF_CLIENT_TYPE;

    ADEC_MUTEX_INIT (&client->super.ref_count_mutex);
    ADEC_MUTEX_INIT (&client->super.lock);
    client->super.ref_count = 1;

    client->clentIndex = -1;
    client->mainBuf = NULL;
    client->super.status.readOffset = 0;
    client->super.status.readIndex = 0;

    debug ("client created. client %p\n", client);

    return ADEC_ERR_NONE;
}

int MultiSinkClient_IsRegistered (void *_struct)
{
    ADEC_MULTI_SINK_CLIENT_T *client;

    client = (ADEC_MULTI_SINK_CLIENT_T *) _struct;

    ADEC_BUF_ASSERT (_struct != NULL, NULL, NULL, ADEC_ERR_NULL, "_strcut should not be null.\n");

    if (client->clentIndex == -1)
    {
        ADEC_BUF_ASSERT (client->mainBuf == NULL && client->super.commonBuf == NULL,
            NULL,
            NULL,
            ADEC_ERR_DATA_CORRUPTED,
            "Both of the mainBuf and mainInfo should be NULL in this case\n");
        return 0;
    }

    return 1;

}

void *MultiSinkClient_GetMainBuf (ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_CLIENT_T *client;

    client = (ADEC_MULTI_SINK_CLIENT_T *) buf;

    _ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, NULL, "buf should not be null.\n");

    return client->mainBuf;
}

static int MultiSinkClient_Init (ADEC_BUF_T * buf)
{
    ADEC_BUF_ERR ("Init operation is not permitted with client\n");
    return -ADEC_ERR_PERMISSION;
}

static int MultiSinkClient_Ref (ADEC_BUF_T * buf)
{
    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    debug ("ref client %p\n", buf);
    return CommonBuffer_Ref (buf);
}

static int MultiSinkClient_Unref (ADEC_BUF_T * buf)
{
    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    debug ("unref client %p\n", buf);
    return CommonBuffer_Unref (buf);
}

static int MultiSinkClient_GetFreeSize (ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_CLIENT_T *client;
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    client = (ADEC_MULTI_SINK_CLIENT_T *) buf;

    ADEC_BUF_ASSERT (client->mainBuf != NULL && client->super.commonBuf != NULL,
        NULL, NULL, ADEC_ERR_NOT_READY, "This client is not registered yet\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_GetFreeSize (&client->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int MultiSinkClient_GetPassSize (ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_CLIENT_T *client;
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    client = (ADEC_MULTI_SINK_CLIENT_T *) buf;

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_GetPassSize (&client->super.status);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int MultiSinkClient_GetUsedSize (ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_CLIENT_T *client;
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    client = (ADEC_MULTI_SINK_CLIENT_T *) buf;

    ADEC_BUF_ASSERT (client->mainBuf != NULL && client->super.commonBuf != NULL,
        buf,
        NULL,
        ADEC_ERR_NOT_READY,
        "This client is not registered yet. %p, %d\n", client->mainBuf, client->clentIndex);

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_GetUsedSize (&client->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int MultiSinkClient_GetAuCnt (ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_CLIENT_T *client;
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    client = (ADEC_MULTI_SINK_CLIENT_T *) buf;

    ADEC_BUF_ASSERT (client->mainBuf != NULL && client->super.commonBuf != NULL,
        NULL, NULL, ADEC_ERR_NOT_READY, "This client is not registered yet\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_GetAuCnt (&client->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int MultiSinkClient_GetMaxSize (ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_CLIENT_T *client;
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    client = (ADEC_MULTI_SINK_CLIENT_T *) buf;

    ADEC_BUF_ASSERT (client->mainBuf != NULL && client->super.commonBuf != NULL,
        NULL, NULL, ADEC_ERR_NOT_READY, "This client is not registered yet\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_GetMaxSize (&client->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int MultiSinkClient_GetMaxAu (ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_CLIENT_T *client;
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    client = (ADEC_MULTI_SINK_CLIENT_T *) buf;

    ADEC_BUF_ASSERT (client->mainBuf != NULL && client->super.commonBuf != NULL,
        NULL, NULL, ADEC_ERR_NOT_READY, "This client is not registered yet\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_GetMaxAu (&client->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int MultiSinkClient_GetMaxAuLength (ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_CLIENT_T *client;
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    client = (ADEC_MULTI_SINK_CLIENT_T *) buf;

    ADEC_BUF_ASSERT (client->mainBuf != NULL && client->super.commonBuf != NULL,
        NULL, NULL, ADEC_ERR_NOT_READY, "This client is not registered yet\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_GetMaxAuLength (&client->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int MultiSinkClient_CreateNewAu (ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf)
{
    ADEC_BUF_ERR ("Write operation is not permitted with client\n");
    return -ADEC_ERR_PERMISSION;
}

static int MultiSinkClient_WriteData (unsigned char *_src, int _length, ADEC_BUF_T * buf)
{
    ADEC_BUF_ERR ("Write operation is not permitted with client\n");
    return -ADEC_ERR_PERMISSION;
}

static int MultiSinkClient_FinishAu (ADEC_BUF_T * buf)
{
    ADEC_BUF_ERR ("Write operation is not permitted with client\n");
    return -ADEC_ERR_PERMISSION;
}

static int MultiSinkClient_InsertAu (unsigned char *_src,
    int _length, ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf)
{
    ADEC_BUF_ERR ("Write operation is not permitted with client\n");
    return -ADEC_ERR_PERMISSION;
}

static int MultiSinkClient_UpdateAu (ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf)
{
    ADEC_BUF_ERR ("Write operation is not permitted with client\n");
    return -ADEC_ERR_PERMISSION;
}

static int MultiSinkClient_GetAuInfo (int _index,
    _OUT_ int *_offset, _OUT_ ADEC_AU_INFO_T * _au_info, ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_CLIENT_T *client;
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    client = (ADEC_MULTI_SINK_CLIENT_T *) buf;

    ADEC_BUF_ASSERT (client->mainBuf != NULL && client->super.commonBuf != NULL,
        NULL, NULL, ADEC_ERR_NOT_READY, "This client is not registered yet\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_GetAuInfo (_index, _offset, _au_info, &client->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int MultiSinkClient_GetCurrentInfo (_OUT_ int *_offset,
    _OUT_ ADEC_AU_INFO_T * _au_info, ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_CLIENT_T *client;
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    client = (ADEC_MULTI_SINK_CLIENT_T *) buf;

    ADEC_BUF_ASSERT (client->mainBuf != NULL && client->super.commonBuf != NULL,
        NULL, NULL, ADEC_ERR_NOT_READY, "This client is not registered yet\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_GetAuInfo (0, _offset, _au_info, &client->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int MultiSinkClient_ReadData (_OUT_ unsigned char **_dst,
    _IN_OUT_ int *_size, _OUT_ int *_au_in_data, ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_CLIENT_T *client;
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    client = (ADEC_MULTI_SINK_CLIENT_T *) buf;

    ADEC_BUF_ASSERT (client->mainBuf != NULL && client->super.commonBuf != NULL,
        NULL, NULL, ADEC_ERR_NOT_READY, "This client is not registered yet\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_ReadData (_dst, _size, _au_in_data, &client->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int MultiSinkClient_FlushData (int _size, ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_CLIENT_T *client;
    int result;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    client = (ADEC_MULTI_SINK_CLIENT_T *) buf;

    ADEC_BUF_ASSERT (client->mainBuf != NULL && client->super.commonBuf != NULL,
        buf, NULL, ADEC_ERR_NOT_READY, "This client is not registered yet\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_FlushData (&_size, &client->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    if (result != ADEC_ERR_NONE)
    {
        return result;
    }

    result = _Private_MultiSinkBuf_Flush (_size, client->clentIndex, client->mainBuf);

    if (result == ADEC_ERR_NONE)
        BufEvt_Notify (buf, BM_EVT_READ);

    return result;
}

static int MultiSinkClient_ReadAu (_OUT_ unsigned char **_dst,
    _OUT_ int *_size, _IN_OUT_ int *_au_cnt, ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_CLIENT_T *client;
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    client = (ADEC_MULTI_SINK_CLIENT_T *) buf;

    ADEC_BUF_ASSERT (client->mainBuf != NULL && client->super.commonBuf != NULL,
        NULL, NULL, ADEC_ERR_NOT_READY, "This client is not registered yet\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_ReadAu (_dst, _size, _au_cnt, &client->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int MultiSinkClient_SetRepeat (int _cnt, ADEC_BUF_T * buf)
{
    ADEC_BUF_ERR ("Currently repeat is not supported in multi-sink buf\n");
    return -ADEC_ERR_NOT_SUPPORT;
}

static int MultiSinkClient_RequestData (ADEC_BUF_T * buf)
{
    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    BufEvt_Notify ((ADEC_BUF_T *) buf, BM_EVT_READ);

    return ADEC_ERR_NONE;
}

int _Private_MultiSinkClient_Init (int _readOffset, int _readIndex, void *_client)
{
    ADEC_MULTI_SINK_CLIENT_T *client;

    ADEC_BUF_ASSERT (_client != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    client = (ADEC_MULTI_SINK_CLIENT_T *) _client;

    ADEC_MUTEX_LOCK (&client->super.lock);
    client->super.status.readOffset = _readOffset;
    client->super.status.readIndex = _readIndex;
    ADEC_MUTEX_RELEASE (&client->super.lock);

    return ADEC_ERR_NONE;
}

int _Private_MultiSinkClient_SetMain (int _clientIndex, ADEC_BUF_T * buf, void *_client)
{
    ADEC_MULTI_SINK_CLIENT_T *client;

    ADEC_BUF_ASSERT (_client != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    client = (ADEC_MULTI_SINK_CLIENT_T *) _client;

    debug ("set main. main %p, client %p\n", buf, client);
    client->mainBuf = buf;
    client->clentIndex = _clientIndex;
    client->super.commonBuf = buf->commonBuf;
    client->super.data = buf->data;
    client->super.adap = buf->adap;

    return ADEC_ERR_NONE;
}

int _Private_MultiSinkClient_Detach (ADEC_BUF_T * client_buf)
{
    ADEC_MULTI_SINK_CLIENT_T *client;

    ADEC_BUF_ASSERT (client_buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    client = (ADEC_MULTI_SINK_CLIENT_T *) client_buf;

    debug ("detach main. client %p\n", client);
    client->clentIndex = -1;
    client->mainBuf = NULL;
    client->super.commonBuf = NULL;

    return ADEC_ERR_NONE;
}

int _Private_MultiSinkClient_UpdateStatus (ADEC_COMMON_BUF_STATUS_T * _status,
    ADEC_BUF_T * client_buf)
{
    ADEC_MULTI_SINK_CLIENT_T *client;

    ADEC_BUF_ASSERT (client_buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    client = (ADEC_MULTI_SINK_CLIENT_T *) client_buf;
    ADEC_MUTEX_LOCK (&client_buf->lock);
    client->super.status.indexAllocated = _status->indexAllocated;
    client->super.status.writeIndex = _status->writeIndex;
    client->super.status.writeOffset = _status->writeOffset;
    ADEC_MUTEX_RELEASE (&client_buf->lock);

    return ADEC_ERR_NONE;
}

#if (ADEC_OPT_CODE == CODE_KERNEL)
EXPORT_SYMBOL (MultiSinkClient_GetStructSize);
EXPORT_SYMBOL (MultiSinkClient_Create);
#endif
