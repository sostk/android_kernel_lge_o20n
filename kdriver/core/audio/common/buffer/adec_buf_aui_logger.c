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
#include "adec_buf_aui_logger.h"

typedef struct _LoggerAui
{
    ADEC_AU_INFO_T base;
    unsigned int is_complete;
    long long data_start;
    long long data_end;
} LoggerAui;

typedef struct _AuiLogger
{
    long long total_data_length;
    long long current_data_length;
    int aui_write_index;
    int aui_read_index;
    int aui_max_size;
    int is_allocated;
    LoggerAui aui_table[1];
} AuiLogger;

int AuiLogger_GetStructSize (int _aui_cnt)
{
    return ((_aui_cnt - 1) * sizeof (LoggerAui) + sizeof (AuiLogger));
}

int AuiLogger_CreateAuiLogger (int _aui_cnt, void *_logger)
{
    AuiLogger *logger;
    int struct_size;

    ADEC_ASSERT (_logger != NULL, return -ADEC_ERR_NULL;);

    struct_size = AuiLogger_GetStructSize (_aui_cnt);
    ADEC_MEMSET (NULL, _logger, 0, struct_size);

    logger = (AuiLogger *) _logger;

    logger->aui_max_size = _aui_cnt;

    return ADEC_ERR_NONE;
}

int AuiLogger_Init (void *_logger)
{
    AuiLogger *logger;

    ADEC_ASSERT (_logger != NULL, return -ADEC_ERR_NULL;);

    logger = (AuiLogger *) _logger;

    logger->aui_read_index = 0;
    logger->aui_write_index = 0;
    logger->total_data_length = 0;
    logger->current_data_length = 0;
    logger->is_allocated = 0;

    return ADEC_ERR_NONE;
}

static ADEC_INLINE int _AuiLogger_GetAuiCount (AuiLogger * _logger)
{
    int aui_cnt;
    aui_cnt = _logger->aui_write_index - _logger->aui_read_index + _logger->is_allocated;
    if (aui_cnt < 0)
    {
        aui_cnt += _logger->aui_max_size;
    }

    return aui_cnt;
}

int AuiLogger_GetAuiCount (void *_logger)
{
    AuiLogger *logger;

    ADEC_ASSERT (_logger != NULL, return -ADEC_ERR_NULL;);

    logger = (AuiLogger *) _logger;


    return _AuiLogger_GetAuiCount (logger);
}

int AuiLogger_InsertAui (void *_logger, ADEC_AU_INFO_T * _aui, int _offset)
{
    AuiLogger *logger;
    LoggerAui *cur;
    int aui_cnt;
    int write_index;

    ADEC_ASSERT (_logger != NULL, return -ADEC_ERR_NULL;);

    logger = (AuiLogger *) _logger;

    aui_cnt = _AuiLogger_GetAuiCount (logger);

    if (aui_cnt >= logger->aui_max_size)
    {
        return -ADEC_ERR_OUT_OF_RESOURCE;
    }

    write_index = logger->aui_write_index;

    if (logger->is_allocated)
    {
        cur = &logger->aui_table[write_index];
        cur->is_complete = 1;
        cur->data_end += _offset;
        ADEC_ASSERT (cur->data_end >= cur->data_start, return -ADEC_ERR_GENERAL);

        write_index = (write_index + 1) % logger->aui_max_size;
    }

    cur = &logger->aui_table[write_index];
    cur->data_start = logger->total_data_length + _offset;
    cur->data_end = logger->total_data_length;
    cur->is_complete = 0;
    ADEC_MEMCPY (NULL, &cur->base, _aui, sizeof (ADEC_AU_INFO_T));

    logger->aui_write_index = write_index;
    logger->is_allocated = 1;

    return ADEC_ERR_NONE;
}

int AuiLogger_AppendData (void *_logger, int _data_length)
{
    AuiLogger *logger;

    ADEC_ASSERT (_logger != NULL, return -ADEC_ERR_NULL;);
    ADEC_ASSERT (_data_length >= 0, return -ADEC_ERR_RANGE;);

    logger = (AuiLogger *) _logger;

    if (logger->is_allocated == 0)
    {
        return -ADEC_ERR_NOT_DEFINED;
    }

    logger->total_data_length += _data_length;
    logger->aui_table[logger->aui_write_index].data_end += _data_length;

    return ADEC_ERR_NONE;
}

int AuiLogger_FlushData (void *_logger, int _data_length)
{
    AuiLogger *logger;
    LoggerAui *cur;
    long long buf_offset;
    int aui_cnt;
    int buf_size;
    int read_index;
    int max_cnt;

    ADEC_ASSERT (_logger != NULL, return -ADEC_ERR_NULL;);
    ADEC_ASSERT (_data_length >= 0, return -ADEC_ERR_RANGE;);

    logger = (AuiLogger *) _logger;

    aui_cnt = _AuiLogger_GetAuiCount (logger);

    if (aui_cnt <= 0)
    {
        return -ADEC_ERR_GENERAL;
    }

    buf_size = (int) (logger->total_data_length - logger->current_data_length);
    ADEC_ASSERT (buf_size > 0, return -ADEC_ERR_GENERAL;);

    if (buf_size < _data_length)
    {
        _data_length = buf_size;
    }

    read_index = logger->aui_read_index;
    max_cnt = logger->aui_max_size;

    buf_offset = logger->current_data_length + _data_length;

#if 0
    while (remain_size >= 0)
    {
        cur = &logger->aui_table[read_index];
        ADEC_ASSERT (cur->data_end >= logger->current_data_length, return -ADEC_ERR_GENERAL;);
        if (cur->data_start < logger->current_data_length)
        {
            au_size = (int) (cur->data_end - logger->current_data_length);
        }
        else
        {
            au_size = (int) (cur->data_end - cur->data_start);
        }

        remain_size -= au_size;

        if (remain_size >= 0)
        {
            read_index = (read_index + 1) % max_cnt;
            ADEC_ASSERT (aui_cnt > 1, return -ADEC_ERR_GENERAL;);
            aui_cnt--;
        }
    }
#else
    while (logger->aui_table[read_index].data_end <= buf_offset)
    {
        cur = &logger->aui_table[read_index];
        if (cur->data_end == buf_offset)
        {
            if (cur->is_complete == 0)
            {
                break;
            }
        }
        ADEC_ASSERT (cur->is_complete == 1,;);
        read_index = (read_index + 1) % max_cnt;
    }
#endif

    logger->aui_read_index = read_index;
    logger->current_data_length += _data_length;

    return _data_length;
}

int AuiLogger_GetCurrentAui (void *_logger, _OUT_ ADEC_AU_INFO_T * _aui, _OUT_ int *_offset)
{
    AuiLogger *logger;
    LoggerAui *cur;

    ADEC_ASSERT (_logger != NULL, return -ADEC_ERR_NULL;);
    ADEC_ASSERT (_aui != NULL, return -ADEC_ERR_NULL;);
    ADEC_ASSERT (_offset != NULL, return -ADEC_ERR_NULL;);

    logger = (AuiLogger *) _logger;

    if (logger->is_allocated == 0)
    {
        ADEC_ASSERT (logger->aui_read_index == logger->aui_write_index, return -ADEC_ERR_GENERAL;);
    }

    cur = &logger->aui_table[logger->aui_read_index];
    *_offset = (int) (cur->data_start - logger->current_data_length);
    ADEC_MEMCPY (NULL, _aui, &cur->base, sizeof (ADEC_AU_INFO_T));

    return ADEC_ERR_NONE;
}

int AuiLogger_GetAui (void *_logger, int index, _OUT_ ADEC_AU_INFO_T * _aui, _OUT_ int *_offset)
{
    AuiLogger *logger = (AuiLogger *) _logger;
    LoggerAui *target;
    int aui_cnt;
    int target_aui;

    ADEC_ASSERT (_logger != NULL, return -ADEC_ERR_NULL;);
    ADEC_ASSERT (_aui != NULL, return -ADEC_ERR_NULL;);
    ADEC_ASSERT (_offset != NULL, return -ADEC_ERR_NULL;);

    logger = (AuiLogger *) _logger;

    if (logger->is_allocated == 0)
    {
        ADEC_ASSERT (logger->aui_read_index == logger->aui_write_index, return -ADEC_ERR_GENERAL;);
    }

    aui_cnt = _AuiLogger_GetAuiCount ((AuiLogger *) _logger);

    if (index < 0)
    {
        if (aui_cnt < -index)
        {
            return -ADEC_ERR_RANGE;
        }
        target_aui = logger->aui_read_index + index + logger->is_allocated;

        if (target_aui < 0)
        {
            target_aui += logger->aui_max_size;
        }
    }
    else
    {
        if (aui_cnt <= index)
        {
            return -ADEC_ERR_RANGE;
        }
        target_aui = logger->aui_read_index + index;

        if (target_aui >= logger->aui_max_size)
        {
            target_aui = 0;
        }
    }

    target = &logger->aui_table[target_aui];
    *_offset = (int) (target->data_start - logger->current_data_length);
    ADEC_MEMCPY (NULL, _aui, &target->base, sizeof (ADEC_AU_INFO_T));

    return ADEC_ERR_NONE;
}

unsigned int AuiLogger_GetRemainSize (void *_logger)
{
    AuiLogger *logger = (AuiLogger *) _logger;

    return (unsigned int) (logger->total_data_length - logger->current_data_length);
}
