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

#if (ADEC_OPT_CODE == CODE_KERNEL)
#include <linux/uaccess.h>
#endif

#include "adec_common_buf.h"
#include "adec_buf_dbg.h"
#include "adec_buf.h"
#include "util/utils.h"

#define LOGM_FIXED_LEVEL        log_level_noti
#include "common/log.h"

logm_define (buf_com, log_level_noti);

#define trace(fmt,args...)      logm_trace(buf_com,fmt,##args)
#define debug(fmt,args...)      logm_debug(buf_com,fmt,##args)
#define info(fmt,args...)       logm_info(buf_com,fmt,##args)
#define noti(fmt,args...)       logm_noti(buf_com,fmt,##args)
#define error(fmt,args...)      logm_error(buf_com,fmt,##args)
#define gerror(gap,fmt,args...) logm_gap_error(buf_com,gap,fmt,##args)

#define ADEC_CNST_BUF_ALIGN_GUARD       4

#define UPDATE_INDEX(b,_INDEX)    b->adap->pfnInvalidate(b->commonBuf->indexTable + _INDEX, sizeof(ADEC_COM_BUF_AU_INFO_T),b)
#define WRITE_INDEX(b,_INDEX)     b->adap->pfnWriteback(b->commonBuf->indexTable + _INDEX, sizeof(ADEC_COM_BUF_AU_INFO_T),b)

///////////////////////////////////////////////////////////////////////////////
// Implementation
///////////////////////////////////////////////////////////////////////////////

int CommonBuffer_GetStructSize (int _indexCount)
{
    if (_indexCount <= 0)
    {
        _indexCount = 1;
    }
    return (sizeof (ADEC_COMMON_BUF_T) + sizeof (ADEC_COM_BUF_AU_INFO_T) * (_indexCount));
}

int CommonBuffer_GetStatusStructSize (void)
{
    return (sizeof (ADEC_COMMON_BUF_STATUS_T));
}

int CommonBuffer_Create (int _bufferSize, int _maxAuSize, int _indexCount, ADEC_BUF_T * buf)
{
    ADEC_BUF_ASSERT (_bufferSize >= _maxAuSize,
        NULL, NULL, ADEC_ERR_RANGE, "_bufferSize should be greater than _maxAuSize.\n");

    if (_indexCount == 0)
    {
        _indexCount = 1;
    }

    buf->commonBuf->maxSize = _bufferSize - _maxAuSize;
    buf->commonBuf->maxIndex = _indexCount;
    buf->commonBuf->accessSize = _maxAuSize;

    CommonBuffer_Init (buf);

    return ADEC_ERR_NONE;
}

int CommonBuffer_Create2 (int au_size, int au_count, ADEC_BUF_T * buf)
{
    buf->commonBuf->maxSize = au_size * au_count;
    buf->commonBuf->maxIndex = au_count;
    buf->commonBuf->accessSize = 0;

    CommonBuffer_Init (buf);

    return ADEC_ERR_NONE;
}

int CommonBuffer_Init (ADEC_BUF_T * buf)
{
    ADEC_BUF_ASSERT (buf->commonBuf != NULL,
        NULL, NULL, ADEC_ERR_NULL, "common_buf should not be null.\n");

    buf->status.writeOffset = 0;
    buf->status.readOffset = 0;
    buf->status.readIndex = 0;
    buf->status.writeIndex = 0;
    buf->status.indexAllocated = 0;
    buf->status.repeat_count = 0;

#if (ADEC_OPT_BUF_USE_REPEAT == 1)
    buf->commonBuf->repeatCnt = 0;
    buf->commonBuf->repeatStartOffset = 0;
    buf->commonBuf->repeatEndOffset = 0;
    buf->commonBuf->repeatLength = 0;
    buf->commonBuf->repeatStartIndex = 0;
    buf->commonBuf->repeatEndIndex = 0;
    buf->commonBuf->repeatIndexCnt = 0;
#endif

#if (ADEC_OPT_BUF_USE_REWIND == 1)
    buf->commonBuf->totalConsumed = 0;
    buf->commonBuf->totalIndex = 0;
#endif

    // Clear first au.
    ADEC_MEMSET (NULL, &buf->commonBuf->indexTable[0].base, 0, sizeof (ADEC_AU_INFO_T));
    buf->commonBuf->indexTable[0].bufOffset = 0;
    WRITE_INDEX (buf, 0);

    return ADEC_ERR_NONE;
}

int CommonBuffer_GetFreeSize (ADEC_BUF_T * buf)
{
    ADEC_COMMON_BUF_T *_buf = buf->commonBuf;
    ADEC_COMMON_BUF_STATUS_T *_status = &buf->status;

#if (ADEC_OPT_BUF_USE_REPEAT == 1)
    if (_buf->repeatCnt > 0)
        return 0;
#endif

    if ((_status->writeIndex + 1) % _buf->maxIndex == _status->readIndex)
        return 0;

    if (_status->readOffset <= _status->writeOffset)
        return _buf->maxSize - _status->writeOffset + _status->readOffset -
            ADEC_CNST_BUF_ALIGN_GUARD;
    else
        return _status->readOffset - _status->writeOffset - ADEC_CNST_BUF_ALIGN_GUARD;
}

int CommonBuffer_GetPassSize (ADEC_COMMON_BUF_STATUS_T * _status)
{
    int passed;

    passed = _status->passed;
    _status->passed = 0;

    return passed;
}

int CommonBuffer_GetUsedSize (ADEC_BUF_T * buf)
{
    ADEC_COMMON_BUF_T *_buf = buf->commonBuf;
    ADEC_COMMON_BUF_STATUS_T *_status = &buf->status;

    int usedSize;

    usedSize = _status->writeOffset - _status->readOffset;
    if (usedSize < 0)
        usedSize += _buf->maxSize;
    ADEC_BUF_ASSERT (usedSize <= _buf->maxSize && usedSize >= 0,
        buf, NULL, ADEC_ERR_DATA_CORRUPTED, "used size is invalid\n");

#if (ADEC_OPT_BUF_USE_REPEAT == 1)
    ADEC_BUF_ASSERT (_buf->repeatCnt >= 0 && _buf->repeatLength >= 0,
        buf, NULL, ADEC_ERR_DATA_CORRUPTED, "repeatCnt or repeatLength is smaller than 0\n");
    usedSize += (_buf->repeatCnt - _status->repeat_count) * _buf->repeatLength;
#endif
    return (int) usedSize;
}

int CommonBuffer_GetAuCnt (ADEC_BUF_T * buf)
{
    ADEC_COMMON_BUF_T *_buf = buf->commonBuf;
    ADEC_COMMON_BUF_STATUS_T *_status = &buf->status;

    int usedIndex;

    usedIndex = (int) (_status->writeIndex) - (int) (_status->readIndex);
    if (usedIndex < 0)
        usedIndex += _buf->maxIndex;

    return usedIndex;
}

int CommonBuffer_GetMaxSize (ADEC_BUF_T * buf)
{
    return buf->commonBuf->maxSize;
}

int CommonBuffer_GetMaxAu (ADEC_BUF_T * buf)
{
    return buf->commonBuf->maxIndex;
}

int CommonBuffer_GetMaxAuLength (ADEC_BUF_T * buf)
{
    return buf->commonBuf->accessSize;
}

static int _CommonBuffer_CreateNewAu (ADEC_AU_INFO_T * _au, ADEC_BUF_T * buf, unsigned int size)
{
    ADEC_COMMON_BUF_T *_buf = buf->commonBuf;
    ADEC_COMMON_BUF_STATUS_T *_status = &buf->status;

    int writeIndex, usedIndex;

#if (ADEC_OPT_BUF_USE_REPEAT == 1)
    if (_buf->repeatCnt > 0)
        return -ADEC_ERR_STATE;
#endif

    usedIndex = (int) (_status->writeIndex) - (int) (_status->readIndex);
    if (usedIndex < 0)
        usedIndex += _buf->maxIndex;
    usedIndex++;
    ADEC_BUF_ASSERT (usedIndex <= _buf->maxIndex && usedIndex >= 0,
        buf, NULL, ADEC_ERR_DATA_CORRUPTED, "Invalide used index cnt");
    if (usedIndex >= _buf->maxIndex)
    {
        //ADEC_DUMP_BACKTRACE();
        return -ADEC_ERR_OVERFLOW;
    }

    // check free size
    if (size > 0)
    {
        int maxSize, temp;
        int writeOffset, readOffset;

        /* get read/write offset */
        maxSize = _buf->maxSize;
        writeOffset = _status->writeOffset + _status->written;
        if (writeOffset >= maxSize)
            writeOffset -= maxSize;
        readOffset = _status->readOffset;

        /* check overflow */
        if (_status->readOffset <= _status->writeOffset)
        {
            temp = maxSize - writeOffset + readOffset - ADEC_CNST_BUF_ALIGN_GUARD;
        }
        else
        {
            temp = readOffset - writeOffset - ADEC_CNST_BUF_ALIGN_GUARD;
        }

        if (temp < size)
        {
            //error ("Buffer overflow. writing %d, free %d/%d\n", size, temp, _buf->maxSize);
            //ADEC_DUMP_BACKTRACE ();
            return -ADEC_ERR_OVERFLOW;
        }
    }

    if (_status->indexAllocated != 0)
    {
        CommonBuffer_FinishAu (buf);
    }

    writeIndex = (int) (_status->writeIndex);

    if (_au != NULL)
        ADEC_MEMCPY (NULL, &(_buf->indexTable[writeIndex].base), _au, sizeof (ADEC_AU_INFO_T));
    else
        ADEC_MEMSET (NULL, &(_buf->indexTable[writeIndex].base), 0, sizeof (ADEC_AU_INFO_T));

    _buf->indexTable[writeIndex].bufOffset = _status->writeOffset;
    _buf->indexTable[writeIndex].base.size = 0;
    _status->written = size;
    _status->indexAllocated = 1;
    debug ("base %p, create au, index %2d, buf offset %4d\n", buf->data,
        writeIndex, _status->writeOffset);

    return ADEC_ERR_NONE;
}

int CommonBuffer_CreateNewAu (ADEC_AU_INFO_T * _au, ADEC_BUF_T * buf)
{
    return _CommonBuffer_CreateNewAu (_au, buf, 0);
}

void *CommonBuffer_RequestMem (ADEC_AU_INFO_T * _au, ADEC_BUF_T * buf, unsigned int size)
{
    if (_CommonBuffer_CreateNewAu (_au, buf, size) < 0)
        return NULL;

    return buf->data + buf->commonBuf->accessSize + buf->status.writeOffset;
}

static int CommonBuffer_CopyToBuffer (unsigned char *_dest, unsigned char *_src, int _length,
    int _from_user)
{
    if (_from_user)
    {
#if (ADEC_OPT_CODE != CODE_KERNEL)
        error ("BUG: DSP shouldn't use this option!!!\n");
        return -ADEC_ERR_GENERAL;
#else
        //Copy a ES data from user memory buffer to kernel memory.
        if (copy_from_user (_dest, _src, _length))
        {
            error ("copy_from_user error!!!\n");
            return -ADEC_ERR_GENERAL;
        }
#endif
    }
    else
    {
        ADEC_MEMCPY (NULL, _dest, _src, _length);
    }

    return ADEC_ERR_NONE;
}

static int written_all;

int common_written_and_reset (void)
{
    noti ("written %d\n", written_all);
    written_all = 0;
    return 0;
}

static int CommonBuffer_WriteDataInternal (unsigned char *_src,
    int _length, ADEC_BUF_T * buf, int _from_user)
{
    ADEC_COMMON_BUF_T *_buf = buf->commonBuf;
    ADEC_COMMON_BUF_STATUS_T *_status = &buf->status;

    unsigned char *bufferStart;
    int maxSize, temp;
    int writeOffset, readOffset;

#if (ADEC_OPT_BUF_USE_REPEAT == 1)
    if (_buf->repeatCnt > 0)
        return -ADEC_ERR_STATE;
#endif

    // Create new au if no au is created.
    if (_status->indexAllocated == 0)
    {
        int ret;
#if 0
        error ("base %p, write data without au, size %d\n", buf->data, _length);
        ADEC_DUMP_BACKTRACE ();
#endif
        ret = CommonBuffer_CreateNewAu (NULL, buf);
        if (ret != 0)
        {
            error ("Cannot create new AU\n");
            return ret;
        }
    }

    /* get read/write offset */
    maxSize = _buf->maxSize;
    writeOffset = _status->writeOffset + _status->written;
    if (writeOffset >= maxSize)
        writeOffset -= maxSize;
    readOffset = _status->readOffset;

    /* check overflow */
    if (_status->readOffset <= _status->writeOffset)
    {
        temp = maxSize - writeOffset + readOffset - ADEC_CNST_BUF_ALIGN_GUARD;
    }
    else
    {
        temp = readOffset - writeOffset - ADEC_CNST_BUF_ALIGN_GUARD;
    }
    if (temp < _length)
    {
        error ("Buffer overflow. writing %d, free %d/%d\n", _length, temp, _buf->maxSize);
        ADEC_DUMP_BACKTRACE ();
        return -ADEC_ERR_OVERFLOW;
    }

    debug ("base %p, write data. write index %2d, offset %4d, written %d, size %d\n",
        buf->data, _status->writeIndex, _status->writeOffset, _status->written, _length);

    bufferStart = buf->data + buf->commonBuf->accessSize;

    if (writeOffset + _length < maxSize)
    {
        if (_src)
            CommonBuffer_CopyToBuffer (bufferStart + writeOffset, _src, _length, _from_user);
        else
            memset (bufferStart + writeOffset, 0, _length);
        buf->adap->pfnWriteback (bufferStart + writeOffset, _length, buf);
    }
    else
    {
        int boundaryWriteCnt, remainWriteCnt;

        // Buffer boundary condition
        boundaryWriteCnt = maxSize - writeOffset;
        remainWriteCnt = _length - boundaryWriteCnt;
        // Write data into buffer boundary.
        if (_src)
            CommonBuffer_CopyToBuffer (bufferStart + writeOffset, _src, boundaryWriteCnt,
                _from_user);
        else
            memset (bufferStart + writeOffset, 0, boundaryWriteCnt);
        buf->adap->pfnWriteback (bufferStart + writeOffset, boundaryWriteCnt, buf);

        // Write remain data into buffer start.
        if (_src)
            CommonBuffer_CopyToBuffer (bufferStart, _src + boundaryWriteCnt, remainWriteCnt,
                _from_user);
        else
            memset (bufferStart, 0, remainWriteCnt);
        buf->adap->pfnWriteback (bufferStart, remainWriteCnt, buf);
    }

    _status->written += _length;
    written_all += _length;

    return ADEC_ERR_NONE;
}

int CommonBuffer_WriteData (unsigned char *_src, int _length, ADEC_BUF_T * buf)
{
    return CommonBuffer_WriteDataInternal (_src, _length, buf, 0);
}

int CommonBuffer_WriteDataUser (unsigned char *_src, int _length, ADEC_BUF_T * buf)
{
    return CommonBuffer_WriteDataInternal (_src, _length, buf, 1);
}

#if (ADEC_OPT_CODE == CODE_DSP)
#include <stdbool.h>

#include "adec_multi_sink_buf.h"

static int print_count;
static int data_count;
static int silence_noise = 0x10000;

static bool do_check_beep;

static const struct audutil_opt debug_opts[] = {
    audutil_define_opt (int, print_count),
    audutil_define_opt (int, data_count),
    audutil_define_opt (int, silence_noise),
    audutil_define_opt (bool, do_check_beep),
    {},
};

int debug_buf (int argc, char **argv)
{
    const struct audutil_opt *opt;

    opt = audutil_set_opts (debug_opts, argv + 1);
    if (opt)
    {
        if (opt->type == opt_bool)
            logm_message ("%s %s\n", opt->name, *(bool *) opt->ptr ? "on" : "off");
        else if (opt->type == opt_int)
            logm_message ("%s %d\n", opt->name, *(int *) opt->ptr);

        return 0;
    }

    if (argv[1] && !strcmp (argv[1], "dump_auinfo") && argv[2])
    {
        ADEC_BUF_T *buf;
        int i;

        buf = (void *) strtoul (argv[2], NULL, 0);
        logm_message ("dump buf. %p\n", buf);
        for (i = 0;; i++)
        {
            int ret;
            int offs;
            ADEC_AU_INFO_T auinfo;

            offs = 0;
            memset (&auinfo, 0, sizeof (auinfo));

            ret = buf->get_au_info (i, &offs, &auinfo, buf);
            if (ret < 0)
                break;

            logm_message
                ("%2d. offs %d, size %d, ts %d, ts64 %lld, gstc %d, index %d, flags 0x%x, type %s\n",
                i, offs, auinfo.size, auinfo.timestamp, auinfo.timestamp64, auinfo.gstc,
                auinfo.index, auinfo.flags,
                auinfo.dataType == AUDIO_DATA_TYPE_PCM ? "pcm" : auinfo.dataType ==
                AUDIO_DATA_TYPE_ES ? "es" : auinfo.dataType ==
                AUDIO_DATA_TYPE_META ? "md" : auinfo.dataType ==
                AUDIO_DATA_TYPE_EVENT ? "event" : "unknown");
        }

        logm_message ("done.\n");
    }

    logm_message ("unknown..\n");
    return 0;
}

static int check_beep (ADEC_BUF_T * buf, ADEC_AU_INFO_T * au)
{
    int i;
    void *start;
    bool have_sig;
#define SAMPLES_TO_CHECK        (8*8)
    char desc[64 + 9 * SAMPLES_TO_CHECK], *p;

    /* donot need to check internal buffer */
    if (buf->privbuf.module || !buf->input.module)
        return 0;

    if (au->dataType != 0)
        return 0;

    /* module connection string */
    p = desc;
    p += sprintf (p, "%22s -> ", buf->input.module->module_name);

    if (buf->buf_type == MULTI_SINK_BUF_TYPE)
    {
        struct link *clients;

        clients = MultiSinkBuf_GetClientLink (buf);
        if (clients)
        {
            AdecModuleLink *client = link_first (AdecModuleLink, link, clients);

            p += sprintf (p, "%22s", client->module ? client->module->module_name : "<no module>");
        }
        else
            p += sprintf (p, "???");
    }
    else if (buf->output.module)
        p += sprintf (p, "%22s", buf->output.module->module_name);
    else if (buf->output.ext_addr)
        p += sprintf (p, "          ext_%08x", buf->output.ext_addr);
    else
        p += sprintf (p, "             <unknown>");

    /* check data */
    start = buf->data + buf->commonBuf->accessSize;
    have_sig = false;
    for (i = 0; i < SAMPLES_TO_CHECK; i++)
    {
        int *data;
        int wr;

        wr = buf->status.writeOffset + i * 4;
        if (wr >= buf->commonBuf->maxSize)
            wr -= buf->commonBuf->maxSize;

        data = start + wr;

        if (i < data_count)
            p += sprintf (p, " %08x", *data);

        if (*data < -silence_noise || *data > silence_noise)
        {
            have_sig = true;
            break;
        }
    }

    if (print_count)
    {
        print_count--;
        logm_message ("%s signal. %s\n", buf->flags & ADEC_BUF_FLAG_HAVE_SIG ? "have" : "  no",
            desc);
    }

    if (buf->flags & ADEC_BUF_FLAG_HAVE_SIG)
    {
        if (!have_sig)
        {
            logm_message ("  no signal. %s, buf%p\n", desc, buf);
            buf->flags &= ~ADEC_BUF_FLAG_HAVE_SIG;
        }
    }
    else
    {
        if (have_sig)
        {
            logm_message ("have signal. %s, buf%p\n", desc, buf);
            buf->flags |= ADEC_BUF_FLAG_HAVE_SIG;
        }
    }

    return 0;
}
#else
#define do_check_beep   0
#define check_beep(buf, au) do{}while(0)
#endif

int CommonBuffer_FinishAu (ADEC_BUF_T * buf)
{
    ADEC_COMMON_BUF_T *_buf = buf->commonBuf;
    ADEC_COMMON_BUF_STATUS_T *_status = &buf->status;

    int writeIndex;
    int writeOffset;

    writeIndex = (int) (_status->writeIndex);
    writeOffset = _status->writeOffset;

    /* update offset */
    if (_status->indexAllocated == 0)
    {
        error ("no au created\n");
        return -ADEC_ERR_OVERFLOW;
    }

    if (do_check_beep)
    {
        ADEC_AU_INFO_T au;
        ADEC_MEMCPY (NULL, &au, &(_buf->indexTable[writeIndex].base), sizeof (ADEC_AU_INFO_T));
        check_beep (buf, &au);
    }

    writeOffset += _status->written;
    if (writeOffset >= _buf->maxSize)
        writeOffset -= _buf->maxSize;
    debug ("base %p, finish AU. write offset %4d -> %4d, index %2d -> %2d\n",
        buf->data,
        _status->writeOffset, writeOffset, _status->writeIndex, (writeIndex + 1) % _buf->maxIndex);

    /* update index */
    _buf->indexTable[writeIndex].base.size = _status->written;
    WRITE_INDEX (buf, writeIndex);

    writeIndex = (writeIndex + 1) % _buf->maxIndex;

    /* update status */
    _status->writeOffset = writeOffset;
    _status->writeIndex = writeIndex;
    _status->indexAllocated = 0;
    _status->written = 0;

    return ADEC_ERR_NONE;
}

static int CommonBuffer_InsertAuInternal (unsigned char *_src,
    int _length, ADEC_AU_INFO_T * _au, ADEC_BUF_T * buf, int _from_user)
{
    ADEC_COMMON_BUF_STATUS_T *_status = &buf->status;

    int result;

    debug ("base %p, au %d-%d, data %d-%d, indexalloc %d, written %d\n", buf->data,
        _status->readIndex, _status->writeIndex,
        _status->readOffset, _status->writeOffset, _status->indexAllocated, _status->written);
    result = CommonBuffer_CreateNewAu (_au, buf);
    if (result != ADEC_ERR_NONE)
    {
        debug ("Fail to create au\n");
        return result;
    }

    result = CommonBuffer_WriteDataInternal (_src, _length, buf, _from_user);
    if (result != ADEC_ERR_NONE)
    {
        _status->indexAllocated = 0;
        error ("Fail to write data\n");
        return result;
    }

    CommonBuffer_FinishAu (buf);
    debug ("base %p, au %d-%d, data %d-%d, indexalloc %d, written %d\n", buf->data,
        _status->readIndex, _status->writeIndex,
        _status->readOffset, _status->writeOffset, _status->indexAllocated, _status->written);

    return ADEC_ERR_NONE;
}

int CommonBuffer_InsertAu (unsigned char *_src, int _length, ADEC_AU_INFO_T * _au, ADEC_BUF_T * buf)
{
    return CommonBuffer_InsertAuInternal (_src, _length, _au, buf, 0);
}

int CommonBuffer_InsertAuUser (unsigned char *_src,
    int _length, ADEC_AU_INFO_T * _au, ADEC_BUF_T * buf)
{
    return CommonBuffer_InsertAuInternal (_src, _length, _au, buf, 1);
}

int CommonBuffer_UpdateAu (ADEC_AU_INFO_T * _au, ADEC_BUF_T * buf)
{
    ADEC_COMMON_BUF_T *_buf = buf->commonBuf;
    ADEC_COMMON_BUF_STATUS_T *_status = &buf->status;

    if (_status->indexAllocated == 0)
        return -ADEC_ERR_GENERAL;

    debug ("base %p, update au, index %d\n", buf->data, _status->writeIndex);
    UPDATE_INDEX (buf, _status->writeIndex);
    ADEC_MEMCPY (NULL, &_buf->indexTable[_status->writeIndex], _au, sizeof (ADEC_AU_INFO_T));
    WRITE_INDEX (buf, _status->writeIndex);

    return ADEC_ERR_NONE;
}

int CommonBuffer_GetAuInfo (int _index,
    _OUT_ int *_offset, _OUT_ ADEC_AU_INFO_T * _au, ADEC_BUF_T * buf)
{
    ADEC_COMMON_BUF_T *_buf = buf->commonBuf;
    ADEC_COMMON_BUF_STATUS_T *_status = &buf->status;

    int offset;
    int index, indexCnt;

    ADEC_BUF_ASSERT (_au != NULL, NULL, NULL, ADEC_ERR_NULL, "_au_info should not be null.\n");

    if (_status->writeIndex >= _status->readIndex)
        indexCnt = (int) (_status->writeIndex) - (int) (_status->readIndex);
    else
        indexCnt = _buf->maxIndex - (int) (_status->readIndex) + (int) (_status->writeIndex);

    if (_index >= 0)
    {
        if (indexCnt <= _index)
            return -ADEC_ERR_RANGE;
    }
    else
    {
        if (indexCnt < -_index)
            return -ADEC_ERR_RANGE;
        _index = indexCnt + _index;
    }

    index = (int) (_status->readIndex);
    UPDATE_INDEX (buf, index);

    offset = _buf->indexTable[index].bufOffset - _status->readOffset;
    if (_status->readOffset < _buf->indexTable[index].bufOffset)
        offset = _buf->indexTable[index].bufOffset - _status->readOffset - _buf->maxSize;
    if (_buf->maxSize < _buf->indexTable[index].base.size)
        ADEC_BUF_ASSERT (_status->readIndex == _status->writeIndex,
            buf, NULL, ADEC_ERR_DATA_CORRUPTED,
            "The case, au size is greater than max buf size, is allowed if and only if au is not used\n");

    while (_index > 0)
    {
        offset += _buf->indexTable[index].base.size;
        _index--;
        index = (index + 1) % _buf->maxIndex;
        UPDATE_INDEX (buf, index);
    }

    debug ("base %p, get au, index %d\n", buf->data, index);
    if (_offset)
        *_offset = (int) offset;
    ADEC_MEMCPY (NULL, _au, &(_buf->indexTable[index].base), sizeof (ADEC_AU_INFO_T));

    return ADEC_ERR_NONE;
}

int CommonBuffer_GetCurrentInfo (_OUT_ int *_offset,
    _OUT_ ADEC_AU_INFO_T * _au_info, ADEC_BUF_T * buf)
{
    return CommonBuffer_GetAuInfo (0, _offset, _au_info, buf);
}

int CommonBuffer_ReadData (_OUT_ unsigned char **_dst,
    _IN_OUT_ int *_size, _OUT_ int *_au_in_data, ADEC_BUF_T * buf)
{
    ADEC_COMMON_BUF_T *_buf = buf->commonBuf;
    ADEC_COMMON_BUF_STATUS_T *_status = &buf->status;

    unsigned char *bufferStart;
    int usedSize;

    ADEC_BUF_ASSERT (_dst != NULL, NULL, NULL, ADEC_ERR_NULL, "_dst should not be null.\n");
    ADEC_BUF_ASSERT (_size != NULL, NULL, NULL, ADEC_ERR_NULL, "_size should not be null.\n");

    if (*_size == 0)
        return ADEC_ERR_NONE;

    debug ("base %p, au %d-%d, data %d-%d, indexalloc %d, written %d\n", buf->data,
        _status->readIndex, _status->writeIndex,
        _status->readOffset, _status->writeOffset, _status->indexAllocated, _status->written);
    if (_status->readIndex == _status->writeIndex)
    {
        return -ADEC_ERR_UNDERFLOW;
    }

    usedSize = _status->writeOffset - _status->readOffset;
    if (usedSize < 0)
        usedSize += _buf->maxSize;

    ADEC_BUF_ASSERT (usedSize <= _buf->maxSize,
        buf, NULL, ADEC_ERR_DATA_CORRUPTED, "used size exceed max size of the buffer\n");
    ADEC_BUF_ASSERT (usedSize >= 0,
        buf, NULL, ADEC_ERR_DATA_CORRUPTED, "usedSize is smaller than 0.\n");

    debug ("base %p, read data, index %2d, size %d(%d)\n", buf->data,
        _status->readIndex, usedSize, *_size);
    if (*_size > usedSize)
        *_size = usedSize;

    ADEC_BUF_ASSERT (_status->readOffset <= _buf->maxSize,
        buf, NULL, ADEC_ERR_DATA_CORRUPTED, "Current readPtr is greater than bufferEnd.\n");

    // Check Buffer start position is located at the boundary.
    if (_status->readOffset + *_size > _buf->maxSize)
    {
        if (buf->boundary_buf)
        {
            if (*_size > _buf->accessSize)
            {
                info ("boundary. limit size %d to %d. max %d\n", *_size, _buf->accessSize,
                    _buf->maxSize);
                *_size = _buf->accessSize;
            }
        }
        else
        {
            int boundary_size;

            boundary_size = _buf->maxSize - _status->readOffset;
            if (boundary_size > _buf->accessSize)
            {
                info ("boundary. limit size %d to %d. max %d\n", *_size, boundary_size,
                    _buf->maxSize);
                *_size = boundary_size;
            }
        }
    }

    bufferStart = buf->data + buf->commonBuf->accessSize;

    if (_status->readOffset + *_size > _buf->maxSize)
    {
        int size1, size2;

        size1 = _buf->maxSize - _status->readOffset;
        size2 = *_size - size1;

        // Buffer start position is located at the boundary.
        // Mirroring data position
        ADEC_BUF_ASSERT (size1 <= _buf->accessSize,
            buf, NULL, ADEC_ERR_GENERAL,
            "Mirroring Data size is too big, boundary protection is broken\n");

        buf->adap->pfnInvalidate (bufferStart, size2, buf);
        buf->adap->pfnInvalidate (bufferStart + _status->readOffset, size1, buf);
        if (buf->boundary_buf)
        {
            *_dst = buf->boundary_buf;
            ADEC_MEMCPY (NULL, buf->boundary_buf, bufferStart + _status->readOffset, size1);
            ADEC_MEMCPY (NULL, buf->boundary_buf + size1, bufferStart, size2);
        }
        else
        {
            *_dst = bufferStart - size1;
            ADEC_MEMCPY (NULL, *_dst, bufferStart + _status->readOffset, size1);
        }
    }
    else
    {
        // Normal case
        *_dst = bufferStart + _status->readOffset;
        buf->adap->pfnInvalidate (*_dst, *_size, buf);
    }

    return ADEC_ERR_NONE;
}

int CommonBuffer_FlushData (int *_size, ADEC_BUF_T * buf)
{
    ADEC_COMMON_BUF_T *_buf = buf->commonBuf;
    ADEC_COMMON_BUF_STATUS_T *_status = &buf->status;

    int index, indexCnt, totalIndex;
    int size, usedSize, flushSize;

#if (ADEC_OPT_BUF_USE_REPEAT == 1)
    ADEC_COM_BUF_AU_INFO_T *curAu;
    int indexLoop;
    int rewindSize;
#endif

    if (_status->readIndex == _status->writeIndex)
    {
        if (*_size)
            return -ADEC_ERR_UNDERFLOW;
        return ADEC_ERR_NONE;
    }

    usedSize = _status->writeOffset - _status->readOffset;
    if (usedSize < 0)
        usedSize += _buf->maxSize;
    debug ("base %p, flush data, used size %d, flushing %d\n", buf->data, usedSize, *_size);
    flushSize = *_size;
    if (usedSize <= flushSize)
    {
#if (ADEC_OPT_BUF_USE_REPEAT == 1)
        if (_status->repeat_count < _buf->repeatCnt)
        {
            rewindSize = _buf->repeatLength;
            for (indexLoop = _buf->repeatIndexCnt - 1; indexLoop >= 0; indexLoop--)
            {
                ADEC_BUF_ASSERT (rewindSize >= 0,
                    buf, NULL, ADEC_ERR_DATA_CORRUPTED, "rewindSize is samller than 0\n");
                UPDATE_INDEX (buf, indexLoop);
                curAu = _buf->indexTable + ((_buf->repeatStartIndex + indexLoop) % _buf->maxIndex);

                ADEC_BUF_ASSERT ((rewindSize == 0 && curAu->base.size == 0) || rewindSize != 0,
                    buf, NULL, ADEC_ERR_DATA_CORRUPTED, "rewindSzie 0 but au size is not 0.\n");

                if (curAu->base.size > rewindSize)
                    rewindSize = 0;
                else
                    rewindSize -= (int) curAu->base.size;
                //WRITE_INDEX(buf, indexLoop);
            }
            ADEC_BUF_ASSERT (indexLoop == -1 && rewindSize == 0,
                buf, NULL, ADEC_ERR_DATA_CORRUPTED, "Index table is broken during rewind.\n");

            _status->readIndex = _buf->repeatStartIndex;
            _status->writeIndex = _buf->repeatEndIndex;
            _status->readOffset = _buf->repeatStartOffset;
            _status->writeOffset = _buf->repeatEndOffset;
            _status->repeat_count++;
            debug ("repeatCnt: %d/%d", _status->repeat_count, _buf->repeatCnt);

            return ADEC_ERR_NONE;
        }
#endif
        flushSize = usedSize;
    }

    if (flushSize < 0)
    {
        *_size = 0;
        return ADEC_ERR_NONE;
    }

    index = (int) (_status->readIndex);
    ADEC_BUF_ASSERT (_status->readOffset <= _buf->maxSize,
        buf, NULL, ADEC_ERR_DATA_CORRUPTED, "Current readPtr is greater than bufferEnd.\n");
    UPDATE_INDEX (buf, index);

    if (_buf->indexTable[index].bufOffset <= _status->readOffset &&
        _status->readOffset <=
        _buf->indexTable[index].bufOffset + _buf->indexTable[index].base.size)
    {
    }
    else if (_buf->indexTable[index].bufOffset <= _status->readOffset + _buf->maxSize &&
        _status->readOffset + _buf->maxSize <=
        _buf->indexTable[index].bufOffset + _buf->indexTable[index].base.size)
    {
    }
    else
    {
        error ("index table corrupted.\n");
        error ("status r/w offset %d/%d, r/w index %d/%d, max size %d, max index %d\n",
            _status->readOffset, _status->writeOffset,
            _status->readIndex, _status->writeIndex, _buf->maxSize, _buf->maxIndex);
        error ("indextable buf offset %d, size %d\n",
            _buf->indexTable[index].bufOffset, _buf->indexTable[index].base.size);
        error ("reset buffer status\n");

        _status->readOffset = _status->writeOffset;
        _status->readIndex = _status->writeIndex;

        return -ADEC_ERR_CORRUPTED;
    }

    size = _buf->indexTable[index].base.size +
        _buf->indexTable[index].bufOffset - _status->readOffset;
    if (size >= _buf->maxSize)
        size -= _buf->maxSize;

    indexCnt = 0;
    if (_status->writeIndex >= _status->readIndex)
        totalIndex = (int) (_status->writeIndex) - (int) (_status->readIndex);
    else
        totalIndex = _buf->maxIndex - (int) (_status->readIndex) + (int) (_status->writeIndex);

    while (size <= flushSize && totalIndex > indexCnt)
    {
        if (size < 0)
        {
            error ("Indextable corrupted. WO : %d. RO : %d. WI : %d. RI : %d. IO : %d.\n",
                _status->writeOffset, _status->readOffset, _status->writeIndex, _status->readIndex,
                _buf->indexTable[index].bufOffset);
            break;
        }

        /* go to next AU index */
        indexCnt++;
        index = (index + 1) % _buf->maxIndex;
        UPDATE_INDEX (buf, index);

        /* check the new AU is valid */
        if ((int) (_status->writeIndex) == index)
        {
            ADEC_BUF_ASSERT (size == flushSize,
                buf, NULL, ADEC_ERR_DATA_CORRUPTED,
                "In this case the size(%d) should be equal to flushSize(%d)\n", size, flushSize);
            break;
        }

        ADEC_BUF_ASSERT (index < _buf->maxIndex, buf, NULL, ADEC_ERR_DATA_CORRUPTED, "index err\n");
        ADEC_BUF_ASSERT (_buf->indexTable[index].base.size < _buf->maxSize,
            buf, NULL, ADEC_ERR_DATA_CORRUPTED,
            "The case, au size is greater than max buf size, is allowed if and only if au is not used\n");
        if (size == flushSize && (int) _buf->indexTable[index].base.size == 0)
            // We may get EOS AU. Break;
            break;
        size += (int) _buf->indexTable[index].base.size;
    }
    _status->readIndex = (short) index;
    ADEC_BUF_ASSERT (_status->readIndex < _buf->maxIndex,
        buf, NULL, ADEC_ERR_DATA_CORRUPTED, "index err\r");

    _status->readOffset += flushSize;
    if (_status->readOffset >= _buf->maxSize)
        _status->readOffset = _status->readOffset - _buf->maxSize;

    *_size = flushSize;
    _status->passed += flushSize;

    return ADEC_ERR_NONE;
}

int CommonBuffer_ReadAu (_OUT_ unsigned char **_dst,
    _OUT_ int *_size, _IN_OUT_ int *_au_cnt, ADEC_BUF_T * buf)
{
    ADEC_COMMON_BUF_T *_buf = buf->commonBuf;
    ADEC_COMMON_BUF_STATUS_T *_status = &buf->status;

    int auSize;
    unsigned char *bufferStart;
    int size, index, indexCnt, usedIndex;

    ADEC_BUF_ASSERT (_dst != NULL && _size != NULL, NULL, NULL,
        ADEC_ERR_NULL, "Some arguments, should not be null, are null.\n");

    if ((_status->readIndex == _status->writeIndex) || _status->readOffset == _status->writeOffset)
    {
        ADEC_BUF_ASSERT ((_status->readIndex == _status->writeIndex) &&
            _status->readOffset == _status->writeOffset,
            buf, NULL, ADEC_ERR_DATA_CORRUPTED,
            "if usedIndex or usedSize is 0, then both of them should be 0.\n");
        return -ADEC_ERR_UNDERFLOW;
    }

    usedIndex = (int) (_status->writeIndex) - (int) (_status->readIndex);
    if (usedIndex < 0)
        usedIndex += _buf->maxIndex;
    if (*_au_cnt > usedIndex)
        *_au_cnt = usedIndex;

    index = (int) (_status->readIndex);
    ADEC_BUF_ASSERT (_status->readOffset <= _buf->maxSize,
        buf, NULL, ADEC_ERR_DATA_CORRUPTED, "Current readPtr is greater than bufferEnd.\n");

    auSize = _buf->indexTable[index].base.size;
    if (auSize < _buf->maxSize)
    {
        size = (int) auSize + _buf->indexTable[index].bufOffset - _status->readOffset;
        if (size > _buf->maxSize)
            size -= _buf->maxSize;

        for (indexCnt = 0; indexCnt < *_au_cnt; indexCnt++)
        {
            ADEC_BUF_ASSERT (_buf->indexTable[index].base.size <= _buf->maxSize,
                buf, NULL, ADEC_ERR_DATA_CORRUPTED,
                "The case, au size is greater than max buf size, is allowed if and only if au is not used\n");
            size += (int) _buf->indexTable[(index + indexCnt) % _buf->maxIndex].base.size;
        }
    }
    else
    {
        ADEC_BUF_ASSERT (_status->readIndex == _status->writeIndex,
            buf, NULL, ADEC_ERR_GENERAL,
            "Currently, maximum size of a AU is should be smller than buffer max size\n");
        if (_status->readOffset <= _status->writeOffset)
            size = _status->writeOffset - _status->readOffset;
        else
            size = _buf->maxSize - _status->readOffset + _status->writeOffset;
    }

    bufferStart = buf->data + buf->commonBuf->accessSize;
    if (_status->readOffset > _buf->maxSize - _buf->accessSize)
    {
        // Buffer start position is located at the boundary.
        ADEC_BUF_ASSERT (_status->readOffset + *_size - _buf->maxSize < _buf->accessSize,
            buf, NULL, ADEC_ERR_GENERAL, "access size too big, boundary protection is broken\n");
        // Mirroring data position
        *_dst = bufferStart - (_buf->maxSize - _status->readOffset);
    }
    else
    {
        // Normal case
        *_dst = bufferStart + _status->readOffset;
    }

    *_size = size;
    buf->adap->pfnInvalidate (*_dst, *_size, buf);

    return ADEC_ERR_NONE;
}


int CommonBuffer_SetRepeat (_OUT_ int _cnt, ADEC_BUF_T * buf)
{
    ADEC_COMMON_BUF_T *_buf = buf->commonBuf;
    ADEC_COMMON_BUF_STATUS_T *_status = &buf->status;

#if (ADEC_OPT_BUF_USE_REPEAT == 1)
    if (_buf->repeatCnt > 0)
    {
        _buf->repeatCnt += _cnt;
        return ADEC_ERR_NONE;
    }

    _buf->repeatCnt = _cnt;
    _buf->repeatEndIndex = (int) _status->writeIndex;
    _buf->repeatEndOffset = _status->writeOffset;
    if (_status->readIndex <= _status->writeIndex)
        _buf->repeatIndexCnt = (int) _status->writeIndex - (int) _status->readIndex;
    else
        _buf->repeatIndexCnt =
            _buf->maxIndex - (int) _status->readIndex + (int) _status->writeIndex;
    if (_status->readOffset <= _status->writeOffset)
        _buf->repeatLength = _status->writeOffset - _status->readOffset;
    else
        _buf->repeatLength = _buf->maxSize - _status->readOffset + _status->writeOffset;
    _buf->repeatStartIndex = (int) _status->readIndex;
    _buf->repeatStartOffset = _status->readOffset;
    return ADEC_ERR_NONE;
#else
    return -ADEC_ERR_NOT_IMPLMENTED;
#endif
}

int CommonBuffer_Ref (ADEC_BUF_T * _buf)
{
    ADEC_MUTEX_LOCK (&_buf->ref_count_mutex);
    _buf->ref_count++;
    ADEC_MUTEX_RELEASE (&_buf->ref_count_mutex);

    return ADEC_ERR_NONE;
}

/* returns
 * decreased reference. 0 means the buffer have been deleted.
 */
int CommonBuffer_Unref (ADEC_BUF_T * _buf)
{
    int ref;

    ADEC_MUTEX_LOCK (&_buf->ref_count_mutex);
    _buf->ref_count--;
    ref = _buf->ref_count;
    if (!ref)
    {
        if (_buf->boundary_buf)
            ADEC_FREE (NULL, _buf->boundary_buf);

        ADEC_MUTEX_RELEASE (&_buf->ref_count_mutex);
        ADEC_MUTEX_DESTROY (&_buf->ref_count_mutex);
        ADEC_FREE (NULL, _buf);
        return 0;
    }
    ADEC_MUTEX_RELEASE (&_buf->ref_count_mutex);

    return ref;
}

#if (ADEC_OPT_CODE == CODE_KERNEL)
EXPORT_SYMBOL (CommonBuffer_GetStructSize);
#endif
