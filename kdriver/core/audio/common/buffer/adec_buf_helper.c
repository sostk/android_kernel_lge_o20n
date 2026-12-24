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
#include "common/adec_log.h"
#include "adec_buf_helper.h"
#include "adec_buf_dbg.h"
#include "adec_common_buf.h"
#include "buffer/adec_inter_buf_reader.h"
#include "buffer/adec_inter_buf_writer.h"
#include "buffer/adec_internal_buf.h"
#include "buffer/adec_multi_sink_buf.h"
#include "buffer/adec_multi_sink_client.h"

int BufHelper_IsLast (void *_buf)
{
    ADEC_AU_INFO_T auInfo;
    ADEC_BUF_T *buf;
    int result;
    int offset;

    ADEC_BUF_ASSERT (_buf != NULL, NULL, NULL, ADEC_ERR_NULL, "_buf should not be null\n");

    buf = (ADEC_BUF_T *) _buf;

    result = buf->get_au_info (-1, &offset, &auInfo, buf);

    if (result < 0)
    {
        return result;
    }

    return auInfo.flags & AUI_FLAG_LAST_AU;
}

int BufHelper_SetLast (void *_buf)
{
    ADEC_AU_INFO_T auInfo = { };
    ADEC_BUF_T *buf;

    ADEC_BUF_ASSERT (_buf != NULL, NULL, NULL, ADEC_ERR_NULL, "_buf should not be null\n");

    buf = (ADEC_BUF_T *) _buf;

    auInfo.flags |= AUI_FLAG_LAST_AU;
    auInfo.dataType = AUDIO_DATA_TYPE_PCM;

    return buf->insert_au (NULL, 0, &auInfo, buf);
}

unsigned int BufHelper_GetTimestamp (void *_buf)
{
    ADEC_AU_INFO_T auInfo;
    ADEC_BUF_T *buf;
    int result;

    ADEC_BUF_ASSERT (_buf != NULL, NULL, NULL, ADEC_ERR_NULL, "_buf should not be null\n");

    buf = (ADEC_BUF_T *) _buf;

    result = buf->get_au_info (-1, NULL, &auInfo, buf);

    if (result < 0)
    {
        return 0;
    }

    return auInfo.timestamp;
}

unsigned int BufHelper_GetGstc (void *_buf)
{
    ADEC_AU_INFO_T auInfo;
    ADEC_BUF_T *buf;
    int result;

    ADEC_BUF_ASSERT (_buf != NULL, NULL, NULL, ADEC_ERR_NULL, "_buf should not be null\n");

    buf = (ADEC_BUF_T *) _buf;

    result = buf->get_au_info (-1, NULL, &auInfo, buf);

    if (result < 0)
    {
        return 0;
    }

    return auInfo.gstc;
}

int BufHelper_GetCurrentAuInfo (ADEC_AU_INFO_T * auInfo, void *_buf)
{
    ADEC_BUF_T *buf;
    int result;
    int offset;

    ADEC_BUF_ASSERT (_buf != NULL, NULL, NULL, ADEC_ERR_NULL, "_buf should not be null\n");

    buf = (ADEC_BUF_T *) _buf;
    if (buf->get_used_size (buf) <= 0)
        return -1;

    result = buf->get_au_info (0, &offset, auInfo, buf);
    if (result < 0)
    {
        return -1;
    }
    if (0 == auInfo->size + offset)
    {
        result = buf->get_au_info (1, &offset, auInfo, buf);
        if (result < 0)
        {
            return -1;
        }
        return 0;
    }
    else
    {
        return 0;
    }
}
