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

#ifndef __MODULE_CMD_BUFFER_H__
#define __MODULE_CMD_BUFFER_H__

#include "imc/adec_imc_cmd.h"
#include "buffer/adec_common_buf.h"


#define BM_CMD_PROCESS_EVT_LOCAL           ADEC_CMD(0xF100, BmCmdProcessEvtLocal)
#define BM_CMD_PROCESS_EVT_REMOTE          ADEC_CMD(0xF101, BmCmdProcessEvtRemote)


/**
 * Buffer Manager event type
 */
typedef enum
{
    BM_EVT_CREATE,
    BM_EVT_DESTROY,
    BM_EVT_READ,
    BM_EVT_WRITE,
} BM_EVT_TYPE_T;

/**
 * Buffer Manager update status type
 */
typedef enum
{
    BM_UPDATE_INDEX_ALLOCATED   = 1,
    BM_UPDATE_READ_OFFSET       = 2,
    BM_UPDATE_WRITE_OFFSET      = 4,
    BM_UPDATE_READ_INDEX        = 8,
    BM_UPDATE_WRITE_INDEX       = 16,
} BM_UPDATE_MASK_T;

/**
 * Buffer Manager command를 정의한 구조체.
 */
typedef struct _BmCmdProcessEvtCommon
{
    BM_EVT_TYPE_T               evt_type;
    ADEC_BUF_TYPE_T             buf_type;
    unsigned int                base_addr;
} BmCmdProcessEvtCommon;

/**
 * Buffer Manager command를 정의한 구조체.
 */
typedef struct _BmCmdProcessEvtLocal
{
    BmCmdProcessEvtCommon       super;
    ADEC_BUF_T                 *buf_instance;
} BmCmdProcessEvtLocal;

/**
 * Buffer Manager command를 정의한 구조체.
 */
typedef struct _BmCmdProcessEvtRemote
{
    BmCmdProcessEvtCommon       super;

    ADEC_COMMON_BUF_STATUS_T    status;
    int                         update_mask;
} BmCmdProcessEvtRemote;

#endif
