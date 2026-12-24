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

#include "common/link.h"
#include "common/adec_common.h"
#include "module/adec_module.h"
#include "adec_multi_sink_buf.h"
#include "adec_multi_sink_common.h"
#include "adec_common_buf.h"
#include "adec_buf_dbg.h"
#include "adec_buf_evt.h"

#include "common/log.h"

logm_define (multi_client, log_level_noti);

#define trace(fmt,args...)      logm_trace(multi_client,fmt,##args)
#define debug(fmt,args...)      logm_debug(multi_client,fmt,##args)
#define info(fmt,args...)       logm_info(multi_client,fmt,##args)
#define noti(fmt,args...)       logm_noti(multi_client,fmt,##args)
#define error(fmt,args...)      logm_error(multi_client,fmt,##args)


///////////////////////////////////////////////////////////////////////////////
// Macro Definition
///////////////////////////////////////////////////////////////////////////////

// Max number of client of the multi sink buffer
#define ADEC_CNST_BUF_MAX_CLIENT        8

// Update multi sink buffer status when flush.
// If the read operation is performed during ISR, this option is not recommended.
#define ADEC_OPT_BUF_MULTI_UPDATE_FLUSH 0
// Update multi sink buffer stuatus when write.
// If the write operation is performed during ISR, this option is not recommended.
#define ADEC_OPT_BUF_MULTI_UPDATE_WRITE 1
#if (ADEC_OPT_BUF_MULTI_UPDATE_FLUSH == 1)
#undef ADEC_OPT_BUF_MULTI_UPDATE_WRITE
#define ADEC_OPT_BUF_MULTI_UPDATE_WRITE 0
#endif
#if (ADEC_OPT_BUF_MULTI_UPDATE_FLUSH == 0 && ADEC_OPT_BUF_MULTI_UPDATE_WRITE == 0)
#error At least one of the MULTI_UPDATE_FLUSH and MULT_UPDATE_WRITE should be cativated
#endif


///////////////////////////////////////////////////////////////////////////////
// Type Definition
///////////////////////////////////////////////////////////////////////////////

typedef struct _ADEC_SINK_CLIENT_NODE_T
{
    void *client;
    int flushSize;
    int isAllocated;
} ADEC_SINK_CLIENT_NODE_T;

typedef struct _ADEC_MULTI_SINK_BUF_T
{
    ADEC_BUF_T super;
#if (ADEC_OPT_BUF_MULTI_UPDATE_WRITE == 1)
    int shuldFlush;
#endif
    int numberOfClient;
    ADEC_SINK_CLIENT_NODE_T client[ADEC_CNST_BUF_MAX_CLIENT];
    struct link client_link;

    struct _ADEC_COMMON_BUF_T common_buf[0];
} ADEC_MULTI_SINK_BUF_T;


///////////////////////////////////////////////////////////////////////////////
// Static variables
///////////////////////////////////////////////////////////////////////////////



///////////////////////////////////////////////////////////////////////////////
// Local Function Declaration
///////////////////////////////////////////////////////////////////////////////

static int MultiSinkBuf_Init (ADEC_BUF_T * buf);

static int MultiSinkBuf_Ref (ADEC_BUF_T * buf);

static int MultiSinkBuf_Unref (ADEC_BUF_T * buf);

static int /*ADEC_SECT_IRAM0_TEXT */ MultiSinkBuf_GetFreeSize (ADEC_BUF_T * buf);

static int MultiSinkBuf_GetPassSize (ADEC_BUF_T * buf);

static int /*ADEC_SECT_IRAM0_TEXT */ MultiSinkBuf_GetUsedSize (ADEC_BUF_T * buf);

static int MultiSinkBuf_GetAuCnt (ADEC_BUF_T * buf);

static int MultiSinkBuf_GetMaxSize (ADEC_BUF_T * buf);

static int MultiSinkBuf_GetMaxAu (ADEC_BUF_T * buf);

static int MultiSinkBuf_GetMaxAuLength (ADEC_BUF_T * buf);

static int MultiSinkBuf_CreateNewAu (ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf);

static int MultiSinkBuf_WriteData (unsigned char *_src, int _length, ADEC_BUF_T * buf);

static int MultiSinkBuf_FinishAu (ADEC_BUF_T * buf);

static int MultiSinkBuf_InsertAu (unsigned char *_src,
    int _length, ADEC_AU_INFO_T * info, ADEC_BUF_T * buf);

static int MultiSinkBuf_UpdateAu (ADEC_AU_INFO_T * info, ADEC_BUF_T * buf);

static int MultiSinkBuf_GetAuInfo (int index,
    _OUT_ int *_offset, _OUT_ ADEC_AU_INFO_T * _au_info, ADEC_BUF_T * buf);

static int MultiSinkBuf_GetCurrentInfo (_OUT_ int *_offset,
    _OUT_ ADEC_AU_INFO_T * _au_info, ADEC_BUF_T * buf);

static int MultiSinkBuf_ReadData (_OUT_ unsigned char **_dst,
    _IN_OUT_ int *_size, _OUT_ int *_au_in_data, ADEC_BUF_T * buf);

static int MultiSinkBuf_FlushData (int _size, ADEC_BUF_T * buf);

static int MultiSinkBuf_ReadAu (_OUT_ unsigned char **_dst,
    _OUT_ int *_size, _IN_OUT_ int *_au_cnt, ADEC_BUF_T * buf);

static int MultiSinkBuf_SetRepeat (int _cnt, ADEC_BUF_T * buf);

static int MultiSinkBuf_RequestData (ADEC_BUF_T * buf);

///////////////////////////////////////////////////////////////////////////////
// Global variables
///////////////////////////////////////////////////////////////////////////////



///////////////////////////////////////////////////////////////////////////////
// Implementation
///////////////////////////////////////////////////////////////////////////////

int MultiSinkBuf_GetStructSize (int _indexCount)
{
    return sizeof (ADEC_MULTI_SINK_BUF_T) + CommonBuffer_GetStructSize (_indexCount);
}

int MultiSinkBuf_Create (unsigned char *_baseAddr,
    int _bufferSize, int _maxAuSize, int _indexCount, ADEC_MULTI_SINK_BUF_T * multiBuf)
{
    int result;

    ADEC_BUF_ASSERT (multiBuf != NULL, NULL, NULL, ADEC_ERR_NULL, "multiBuf shuld not be null\n");
    ADEC_BUF_ASSERT (_baseAddr != NULL,
        NULL, NULL, ADEC_ERR_NULL, "_baseAddr should not be null.\n");

    ADEC_MEMSET (NULL, multiBuf, 0, sizeof (ADEC_MULTI_SINK_BUF_T));

    multiBuf->super.commonBuf = multiBuf->common_buf;
    multiBuf->super.data = _baseAddr;
    multiBuf->super.adap = DEFAULT_PROCESSOR_ADAP;
    result = CommonBuffer_Create (_bufferSize, _maxAuSize, _indexCount, &multiBuf->super);

    if (result != ADEC_ERR_NONE)
    {
        return result;
    }

    multiBuf->super.create_new_au = MultiSinkBuf_CreateNewAu;
    multiBuf->super.flush_data = MultiSinkBuf_FlushData;
    multiBuf->super.get_au_cnt = MultiSinkBuf_GetAuCnt;
    multiBuf->super.get_au_info = MultiSinkBuf_GetAuInfo;
    multiBuf->super.get_current_info = MultiSinkBuf_GetCurrentInfo;
    multiBuf->super.get_free_size = MultiSinkBuf_GetFreeSize;
    multiBuf->super.get_pass_size = MultiSinkBuf_GetPassSize;
    multiBuf->super.get_max_au = MultiSinkBuf_GetMaxAu;
    multiBuf->super.get_max_au_length = MultiSinkBuf_GetMaxAuLength;
    multiBuf->super.get_max_size = MultiSinkBuf_GetMaxSize;
    multiBuf->super.get_used_size = MultiSinkBuf_GetUsedSize;
    multiBuf->super.init = MultiSinkBuf_Init;
    multiBuf->super.insert_au = MultiSinkBuf_InsertAu;
    multiBuf->super.read_au = MultiSinkBuf_ReadAu;
    multiBuf->super.read_data = MultiSinkBuf_ReadData;
    multiBuf->super.update_au = MultiSinkBuf_UpdateAu;
    multiBuf->super.write_data = MultiSinkBuf_WriteData;
    multiBuf->super.finish_au = MultiSinkBuf_FinishAu;

#if (ADEC_OPT_BUF_USE_REPEAT == 1)
    multiBuf->super.set_repeat = MultiSinkBuf_SetRepeat;
#endif
    multiBuf->super.request_data = MultiSinkBuf_RequestData;

    multiBuf->super.ref = MultiSinkBuf_Ref;
    multiBuf->super.unref = MultiSinkBuf_Unref;

    multiBuf->super.buf_type = MULTI_SINK_BUF_TYPE;

    ADEC_MUTEX_INIT (&multiBuf->super.ref_count_mutex);
    ADEC_MUTEX_INIT (&multiBuf->super.lock);
    multiBuf->super.ref_count = 1;

    multiBuf->numberOfClient = 0;
    link_init (&multiBuf->client_link);

    return ADEC_ERR_NONE;
}

int MultiSinkBuf_RegsterClient (ADEC_BUF_T * client_buf, ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_BUF_T *multiBuf;
    ADEC_SINK_CLIENT_NODE_T *node = NULL;
    int clientLoop;
    int emptyIndex = -1;
    int result;
    int flushSize;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    multiBuf = (ADEC_MULTI_SINK_BUF_T *) buf;

    if (multiBuf->numberOfClient > ADEC_CNST_BUF_MAX_CLIENT)
    {
        return -ADEC_ERR_OUT_OF_RESOURCE;
    }


    for (clientLoop = 0; clientLoop < ADEC_CNST_BUF_MAX_CLIENT; clientLoop++)
    {
        if (multiBuf->client[clientLoop].isAllocated == 0)
        {
            emptyIndex = clientLoop;
            node = &multiBuf->client[emptyIndex];
            break;
        }
    }

    ADEC_BUF_ASSERT (node != NULL && emptyIndex != -1,
        NULL, NULL, ADEC_ERR_GENERAL, "Fail to find empty node.\n");

    ADEC_BUF_ASSERT (emptyIndex < ADEC_CNST_BUF_MAX_CLIENT,
        NULL, NULL, ADEC_ERR_GENERAL, "Unexpected index value.\n");

    result = _Private_MultiSinkClient_SetMain (emptyIndex, &multiBuf->super, client_buf);
    if (result != ADEC_ERR_NONE)
    {
        return result;
    }

    result = _Private_MultiSinkClient_Init (multiBuf->super.status.writeOffset,
        multiBuf->super.status.writeIndex, client_buf);

    if (result != ADEC_ERR_NONE)
    {
        return result;
    }

    result = _Private_MultiSinkClient_UpdateStatus (&multiBuf->super.status, client_buf);

    if (result != ADEC_ERR_NONE)
    {
        return result;
    }

    flushSize = CommonBuffer_GetUsedSize (&multiBuf->super);

    ADEC_BUF_ASSERT (flushSize >= 0,
        buf, NULL, ADEC_ERR_DATA_CORRUPTED, "flushSize is not acceptable\n");


    node->client = client_buf;
    node->flushSize = flushSize;
    node->isAllocated = 1;
    multiBuf->numberOfClient++;
#if (ADEC_OPT_BUF_USE_REPEAT == 1)
    multiBuf->shuldFlush = 1;
#endif

    /* add client_link */
    link_init (&client_buf->output.link);
    link_add_tail (&multiBuf->client_link, &client_buf->output.link);

    return multiBuf->numberOfClient;
}

int MultiSinkBuf_UnregisterClient (ADEC_BUF_T * client_buf, ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_BUF_T *multiBuf;
    ADEC_SINK_CLIENT_NODE_T *node;
    int clientLoop;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    multiBuf = (ADEC_MULTI_SINK_BUF_T *) buf;

    ADEC_BUF_ASSERT (multiBuf->numberOfClient < ADEC_CNST_BUF_MAX_CLIENT,
        NULL, NULL, ADEC_ERR_OUT_OF_RESOURCE, "The number of clients exeed maximum of these\n");


    for (clientLoop = 0; clientLoop < ADEC_CNST_BUF_MAX_CLIENT; clientLoop++)
    {
        node = &multiBuf->client[clientLoop];
        if (node->isAllocated != 0 && node->client == client_buf)
        {
#if (ADEC_OPT_BUF_MULTI_UPDATE_WRITE == 1)
            multiBuf->shuldFlush = 1;
#endif
            _Private_MultiSinkClient_Detach (client_buf);
            node->isAllocated = 0;
            node->client = NULL;
            node->flushSize = 0;
            multiBuf->numberOfClient--;

            link_del (&client_buf->output.link);
            return multiBuf->numberOfClient;
        }
    }

    error ("unknown client. %p\n", client_buf);
    return -ADEC_ERR_NOT_FOUND;
}

struct link *MultiSinkBuf_GetClientLink (ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_BUF_T *multiBuf;

    _ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, NULL, "buf should not be null.\n");

    multiBuf = (ADEC_MULTI_SINK_BUF_T *) buf;

    return &multiBuf->client_link;
}

int MultiSinkBuf_GetNumberOfClient (ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_BUF_T *multiBuf;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    multiBuf = (ADEC_MULTI_SINK_BUF_T *) buf;

    return multiBuf->numberOfClient;
}

void *MultiSinkBuf_GetNextClient (ADEC_BUF_T * buf, int *start)
{
    ADEC_MULTI_SINK_BUF_T *multiBuf;
    ADEC_SINK_CLIENT_NODE_T *node;
    int clientLoop, loopStart = 0;

    _ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, NULL, "buf should not be null.\n");

    multiBuf = (ADEC_MULTI_SINK_BUF_T *) buf;

    _ADEC_BUF_ASSERT (multiBuf->numberOfClient < ADEC_CNST_BUF_MAX_CLIENT,
        NULL, NULL, NULL, "The number of clients exeed maximum of these\n");

    loopStart = *start;

    for (clientLoop = loopStart; clientLoop < ADEC_CNST_BUF_MAX_CLIENT; clientLoop++)
    {
        node = &multiBuf->client[clientLoop];
        if (node->isAllocated != 0)
        {
            *start = clientLoop + 1;
            return node->client;
        }
    }

    return NULL;
}

static int MultiSinkBuf_Init (ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_BUF_T *multiBuf;
    ADEC_COMMON_BUF_STATUS_T *status;
    ADEC_SINK_CLIENT_NODE_T *client;
    int result;
    int clientLoop;
    int readOffset;
    int readIndex;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    multiBuf = (ADEC_MULTI_SINK_BUF_T *) buf;

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_Init (&multiBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    if (result != ADEC_ERR_NONE)
    {
        return result;
    }

    readOffset = multiBuf->super.status.readOffset;
    readIndex = (int) (multiBuf->super.status.readIndex);
    status = &multiBuf->super.status;
    for (clientLoop = 0; clientLoop < ADEC_CNST_BUF_MAX_CLIENT; clientLoop++)
    {
        client = &multiBuf->client[clientLoop];
        if (client->isAllocated != 0)
        {
            _Private_MultiSinkClient_Init (readOffset, readIndex, client->client);
            _Private_MultiSinkClient_UpdateStatus (status, client->client);
        }
    }

    return ADEC_ERR_NONE;
}

static int MultiSinkBuf_Ref (ADEC_BUF_T * buf)
{
    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    return CommonBuffer_Ref (buf);
}

static int MultiSinkBuf_Unref (ADEC_BUF_T * buf)
{
    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    return CommonBuffer_Unref (buf);
}

static int _MultiSinkBuf_ClientFlush (ADEC_MULTI_SINK_BUF_T * _multiBuf)
{
    ADEC_SINK_CLIENT_NODE_T *client;
    int result;
    int clientLoop;
    int minClientSize = 0x7FFFFFFF;

    _multiBuf->shuldFlush = 0;

    if (_multiBuf->numberOfClient == 0)
    {
        minClientSize = CommonBuffer_GetUsedSize (&_multiBuf->super);
    }
    else
    {
        for (clientLoop = 0; clientLoop < ADEC_CNST_BUF_MAX_CLIENT; clientLoop++)
        {
            client = &_multiBuf->client[clientLoop];
            if (client->isAllocated != 0 && minClientSize > client->flushSize)
            {
                minClientSize = client->flushSize;
            }
        }
    }

    if (minClientSize > 0 && minClientSize != 0x7FFFFFFF)
    {
        result = CommonBuffer_FlushData (&minClientSize, &_multiBuf->super);

        if (result != ADEC_ERR_NONE)
        {
            return result;
        }


        for (clientLoop = 0; clientLoop < ADEC_CNST_BUF_MAX_CLIENT; clientLoop++)
        {
            client = &_multiBuf->client[clientLoop];
            if (client->isAllocated != 0)
            {
                client->flushSize -= minClientSize;
                ADEC_BUF_ASSERT (client->flushSize >= 0,
                    &_multiBuf->super,
                    NULL, ADEC_ERR_DATA_CORRUPTED, "flushSize is not acceptable\n");
            }
        }
    }

    return ADEC_ERR_NONE;
}

static int MultiSinkBuf_GetFreeSize (ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_BUF_T *multiBuf;
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    multiBuf = (ADEC_MULTI_SINK_BUF_T *) buf;
    ADEC_MUTEX_LOCK (&buf->lock);

#if (ADEC_OPT_BUF_MULTI_UPDATE_WRITE == 1)
    if (multiBuf->shuldFlush == 1)
    {
        int result;
        result = _MultiSinkBuf_ClientFlush (multiBuf);
        if (result < ADEC_ERR_NONE)
        {
            ADEC_MUTEX_RELEASE (&buf->lock);
            return result;
        }
    }
#endif

    ret = CommonBuffer_GetFreeSize (&multiBuf->super);

    ADEC_MUTEX_RELEASE (&buf->lock);
    return ret;
}

static int MultiSinkBuf_GetPassSize (ADEC_BUF_T * buf)
{
    return 0;
}

static int MultiSinkBuf_GetUsedSize (ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_BUF_T *multiBuf;
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    multiBuf = (ADEC_MULTI_SINK_BUF_T *) buf;
    ADEC_MUTEX_LOCK (&buf->lock);

#if (ADEC_OPT_BUF_MULTI_UPDATE_WRITE == 1)
    if (multiBuf->shuldFlush == 1)
    {
        int result;
        result = _MultiSinkBuf_ClientFlush (multiBuf);
        if (result < ADEC_ERR_NONE)
        {
            ADEC_MUTEX_RELEASE (&buf->lock);
            return result;
        }
    }
#endif

    ret = CommonBuffer_GetUsedSize (&multiBuf->super);

    ADEC_MUTEX_RELEASE (&buf->lock);
    return ret;
}

static int MultiSinkBuf_GetAuCnt (ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_BUF_T *multiBuf;
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    multiBuf = (ADEC_MULTI_SINK_BUF_T *) buf;
    ADEC_MUTEX_LOCK (&buf->lock);

#if (ADEC_OPT_BUF_MULTI_UPDATE_WRITE == 1)
    if (multiBuf->shuldFlush == 1)
    {
        int result;
        result = _MultiSinkBuf_ClientFlush (multiBuf);
        if (result < ADEC_ERR_NONE)
        {
            ADEC_MUTEX_RELEASE (&buf->lock);
            return result;
        }
    }
#endif

    ret = CommonBuffer_GetAuCnt (&multiBuf->super);

    ADEC_MUTEX_RELEASE (&buf->lock);
    return ret;
}

static int MultiSinkBuf_GetMaxSize (ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_BUF_T *multiBuf;
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    multiBuf = (ADEC_MULTI_SINK_BUF_T *) buf;
    ADEC_MUTEX_LOCK (&buf->lock);

    ret = CommonBuffer_GetMaxSize (&multiBuf->super);

    ADEC_MUTEX_RELEASE (&buf->lock);
    return ret;
}

static int MultiSinkBuf_GetMaxAu (ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_BUF_T *multiBuf;
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    multiBuf = (ADEC_MULTI_SINK_BUF_T *) buf;
    ADEC_MUTEX_LOCK (&buf->lock);

    ret = CommonBuffer_GetMaxAu (&multiBuf->super);

    ADEC_MUTEX_RELEASE (&buf->lock);
    return ret;
}

static int MultiSinkBuf_GetMaxAuLength (ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_BUF_T *multiBuf;
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    multiBuf = (ADEC_MULTI_SINK_BUF_T *) buf;
    ADEC_MUTEX_LOCK (&buf->lock);

    ret = CommonBuffer_GetMaxAuLength (&multiBuf->super);

    ADEC_MUTEX_RELEASE (&buf->lock);
    return ret;
}

static int MultiSinkBuf_CreateNewAu (ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_BUF_T *multiBuf;
    ADEC_COMMON_BUF_STATUS_T *status;
    ADEC_SINK_CLIENT_NODE_T *client;
    int result;
    int clientLoop;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    multiBuf = (ADEC_MULTI_SINK_BUF_T *) buf;
    status = &multiBuf->super.status;
    ADEC_MUTEX_LOCK (&buf->lock);

#if (ADEC_OPT_BUF_MULTI_UPDATE_WRITE == 1)
    if (multiBuf->shuldFlush == 1)
    {
        result = _MultiSinkBuf_ClientFlush (multiBuf);
        if (result < ADEC_ERR_NONE)
        {
            ADEC_MUTEX_RELEASE (&buf->lock);
            return result;
        }
    }
#endif

    result = CommonBuffer_CreateNewAu (_info, &multiBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    BufEvt_Notify (buf, BM_EVT_WRITE);

    if (result != ADEC_ERR_NONE)
    {
        return result;
    }

    for (clientLoop = 0; clientLoop < ADEC_CNST_BUF_MAX_CLIENT; clientLoop++)
    {
        client = &multiBuf->client[clientLoop];
        if (client->isAllocated != 0)
        {
            _Private_MultiSinkClient_UpdateStatus (status, client->client);
        }
    }

    return ADEC_ERR_NONE;
}

static int MultiSinkBuf_WriteData (unsigned char *_src, int _length, ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_BUF_T *multiBuf;
    int result;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    multiBuf = (ADEC_MULTI_SINK_BUF_T *) buf;

#if (ADEC_OPT_BUF_MULTI_UPDATE_WRITE == 1)
    ADEC_MUTEX_LOCK (&buf->lock);
    if (multiBuf->shuldFlush == 1)
    {
        result = _MultiSinkBuf_ClientFlush (multiBuf);
        if (result < ADEC_ERR_NONE)
        {
            ADEC_MUTEX_RELEASE (&buf->lock);
            return result;
        }
    }
    ADEC_MUTEX_RELEASE (&buf->lock);
#endif

    result = CommonBuffer_WriteData (_src, _length, &multiBuf->super);

    if (result != ADEC_ERR_NONE)
    {
        return result;
    }

    return ADEC_ERR_NONE;
}

static int MultiSinkBuf_FinishAu (ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_BUF_T *multiBuf;
    ADEC_COMMON_BUF_STATUS_T *status;
    ADEC_SINK_CLIENT_NODE_T *client;
    int result;
    int clientLoop;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    multiBuf = (ADEC_MULTI_SINK_BUF_T *) buf;
    status = &multiBuf->super.status;
    ADEC_MUTEX_LOCK (&buf->lock);

#if (ADEC_OPT_BUF_MULTI_UPDATE_WRITE == 1)
    if (multiBuf->shuldFlush == 1)
    {
        result = _MultiSinkBuf_ClientFlush (multiBuf);
        if (result < ADEC_ERR_NONE)
        {
            ADEC_MUTEX_RELEASE (&buf->lock);
            return result;
        }
    }
#endif

    result = CommonBuffer_FinishAu (&multiBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    if (result != ADEC_ERR_NONE)
    {
        return result;
    }

    for (clientLoop = 0; clientLoop < ADEC_CNST_BUF_MAX_CLIENT; clientLoop++)
    {
        client = &multiBuf->client[clientLoop];
        if (client->isAllocated != 0)
        {
            _Private_MultiSinkClient_UpdateStatus (status, client->client);
        }
    }

    BufEvt_Notify (buf, BM_EVT_WRITE);

    return ADEC_ERR_NONE;
}

static int MultiSinkBuf_InsertAu (unsigned char *_src,
    int _length, ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_BUF_T *multiBuf;
    ADEC_COMMON_BUF_STATUS_T *status;
    ADEC_SINK_CLIENT_NODE_T *client;
    int result;
    int clientLoop;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    multiBuf = (ADEC_MULTI_SINK_BUF_T *) buf;
    status = &multiBuf->super.status;

#if (ADEC_OPT_BUF_MULTI_UPDATE_WRITE == 1)
    ADEC_MUTEX_LOCK (&buf->lock);
    if (multiBuf->shuldFlush == 1)
    {
        result = _MultiSinkBuf_ClientFlush (multiBuf);
        if (result < ADEC_ERR_NONE)
        {
            ADEC_MUTEX_RELEASE (&buf->lock);
            return result;
        }
    }
    ADEC_MUTEX_RELEASE (&buf->lock);
#endif

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_CreateNewAu (_info, &multiBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);
    if (result != ADEC_ERR_NONE)
    {
        debug ("Fail to create au\n");
        return result;
    }

    result = CommonBuffer_WriteData (_src, _length, &multiBuf->super);
    if (result != ADEC_ERR_NONE)
    {
        status->indexAllocated = 0;
        error ("Fail to write data\n");
        return result;
    }

    ADEC_MUTEX_LOCK (&buf->lock);
    result = CommonBuffer_FinishAu (&multiBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    for (clientLoop = 0; clientLoop < ADEC_CNST_BUF_MAX_CLIENT; clientLoop++)
    {
        client = &multiBuf->client[clientLoop];
        if (client->isAllocated != 0)
        {
            _Private_MultiSinkClient_UpdateStatus (status, client->client);
        }
    }

    BufEvt_Notify (buf, BM_EVT_WRITE);

    return result;
}

static int MultiSinkBuf_UpdateAu (ADEC_AU_INFO_T * _info, ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_BUF_T *multiBuf;
    int ret;

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");

    multiBuf = (ADEC_MULTI_SINK_BUF_T *) buf;

    ADEC_MUTEX_LOCK (&buf->lock);
    ret = CommonBuffer_UpdateAu (_info, &multiBuf->super);
    ADEC_MUTEX_RELEASE (&buf->lock);

    return ret;
}

static int MultiSinkBuf_GetAuInfo (int _index,
    _OUT_ int *_offset, _OUT_ ADEC_AU_INFO_T * _au_info, ADEC_BUF_T * buf)
{
    ADEC_BUF_ERR ("Read operation is not permitted with main buf\n");
    return -ADEC_ERR_PERMISSION;
}

static int MultiSinkBuf_GetCurrentInfo (_OUT_ int *_offset,
    _OUT_ ADEC_AU_INFO_T * _au_info, ADEC_BUF_T * buf)
{
    ADEC_BUF_ERR ("Read operation is not permitted with main buf\n");
    return -ADEC_ERR_PERMISSION;
}

static int MultiSinkBuf_ReadData (_OUT_ unsigned char **_dst,
    _IN_OUT_ int *_size, _OUT_ int *_au_in_data, ADEC_BUF_T * buf)
{
    ADEC_BUF_ERR ("Read operation is not permitted with main buf\n");
    return -ADEC_ERR_PERMISSION;
}

static int MultiSinkBuf_FlushData (int _size, ADEC_BUF_T * buf)
{
    ADEC_BUF_ERR ("Read operation is not permitted with main buf\n");
    return -ADEC_ERR_PERMISSION;
}

static int MultiSinkBuf_ReadAu (_OUT_ unsigned char **_dst,
    _OUT_ int *_size, _IN_OUT_ int *_au_cnt, ADEC_BUF_T * buf)
{
    ADEC_BUF_ERR ("Read operation is not permitted with main buf\n");
    return -ADEC_ERR_PERMISSION;
}

static int MultiSinkBuf_SetRepeat (int _cnt, ADEC_BUF_T * buf)
{
    ADEC_BUF_ERR ("Currently repeat is not supported in multi-sink buf\n");
    return -ADEC_ERR_NOT_SUPPORT;
}

static int MultiSinkBuf_RequestData (ADEC_BUF_T * buf)
{
    ADEC_BUF_ERR ("Currently request is not supported in multi-sink buf\n");
    return -ADEC_ERR_NOT_SUPPORT;
}

int _Private_MultiSinkBuf_Flush (int _flushingSize, int _clientIndex, ADEC_BUF_T * buf)
{
    ADEC_MULTI_SINK_BUF_T *multiBuf;
    ADEC_SINK_CLIENT_NODE_T *client;
    int result = ADEC_ERR_NONE;

#if (ADEC_OPT_BUF_MULTI_UPDATE_FLUSH == 1)
    int clientLoop;
    int minClientSize;
#endif

    ADEC_BUF_ASSERT (buf != NULL, NULL, NULL, ADEC_ERR_NULL, "buf should not be null.\n");
    ADEC_BUF_ASSERT (_clientIndex < ADEC_CNST_BUF_MAX_CLIENT,
        NULL, NULL, ADEC_ERR_RANGE, "_clientIndex is greater than max client count.\n");

    multiBuf = (ADEC_MULTI_SINK_BUF_T *) buf;

    client = &multiBuf->client[_clientIndex];

    ADEC_BUF_ASSERT (client->client != NULL && client->isAllocated != 0,
        NULL, NULL, ADEC_ERR_DATA_CORRUPTED, "The client, _clientIndex indicates, is empty.\n");

    ADEC_MUTEX_LOCK (&buf->lock);
    client->flushSize += _flushingSize;

#if (ADEC_OPT_BUF_MULTI_UPDATE_FLUSH == 1)
    minClientSize = 0x7FFFFFFF;

    for (clientLoop = 0; clientLoop < ADEC_CNST_BUF_MAX_CLIENT; clientLoop++)
    {
        client = &multiBuf->client[clientLoop];
        if (client->isAllocated != 0 && minClientSize > client->flushSize)
        {
            minClientSize = client->flushSize;
        }
    }

    if (minClientSize > 0 && minClientSize != 0x7FFFFFFF)
    {
        result = CommonBuffer_FlushData (&minClientSize, &multiBuf->super);

        if (result == ADEC_ERR_NONE)
        {
            for (clientLoop = 0; clientLoop < ADEC_CNST_BUF_MAX_CLIENT; clientLoop++)
            {
                client = &multiBuf->client[clientLoop];
                if (client->isAllocated != 0)
                {
                    client->flushSize -= minClientSize;
                    if (client->flushSize < 0)
                    {
                        error ("Oops\n");
                        result = ADEC_ERR_DATA_CORRUPTED;
                    }
                }
            }
        }
    }
#else
#if (ADEC_OPT_BUF_MULTI_UPDATE_WRITE == 1)
    multiBuf->shuldFlush = 1;
#endif
    result = ADEC_ERR_NONE;
#endif

    ADEC_MUTEX_RELEASE (&buf->lock);
    return result;
}

#if (ADEC_OPT_CODE == CODE_KERNEL)
EXPORT_SYMBOL (MultiSinkBuf_Create);
EXPORT_SYMBOL (MultiSinkBuf_RegsterClient);
EXPORT_SYMBOL (MultiSinkBuf_UnregisterClient);
EXPORT_SYMBOL (MultiSinkBuf_GetNumberOfClient);
EXPORT_SYMBOL (MultiSinkBuf_GetStructSize);
#endif
