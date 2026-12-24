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

#ifndef _AIMC_INTERNAL_H_
#define _AIMC_INTERNAL_H_

#include "common/link.h"
#include "os/wrapper.h"

#include "module/uid.h"

struct _ImcInfo
{
    struct link noti_list;
    struct link resp_list;

    struct aud_mutex lock;

    struct link event_list;
    int last_event_id;

    void*           imcEventTree;
    unsigned int    imcIndex;
    unsigned int    imcActionIndex;
    unsigned int    unreadCounter;
    unsigned int    core;
    void*           imcTracer;
};
typedef struct _ImcInfo ImcInfo;

struct _IpcHeader;

/* 하나의 linux process 에 두개 이상의 (struct aimc *) 가 생성되는 경우 사용할
 * 수 없다.
 * gstrocketdecoder 의 경우 decoder instance 별로 aimc_create() 를 사용해
 * (struct aimc*) 를 생성하며, 하나의 linux porcess 에서 두개 이상의 process id
 * 가 할당 될 수 있다.
 *
 * aimc_get_processor_id() 함수를 사용해 (struct aimc *) 에 할당된 processor id
 * 를 가져오게 한다.
 *
 * aimc_processor_id() 함수는 audio dsp 에서만 유용하며, linux process 에서는
 * 유용하지 않다.
 */
int aimc_processor_id (void) __attribute__((const));
int aimc_ipc_header_get (struct _ImcInfo *imc_info,
        unsigned int processor_from, struct _IpcHeader **ipc_header);
int aimc_ipc_header_done (struct _ImcInfo *imc_info, unsigned int processor_from);

#define AIMC_DISPATCH_FLAG_REQUIRE_RESPONSE     1
int aimc_dispatch_command (struct _ImcInfo *imc_info, unsigned int target,
        unsigned int cmd, void *param, unsigned int param_size,
        unsigned int sender, unsigned int message_id, unsigned int flags);

int aimc_ipc_send (struct _ImcInfo *imc_info, unsigned int target_processor,
        struct _IpcHeader *ipc_header, void *param);

int aimc__register_command_handler (struct _ImcInfo *imc_info, unsigned int target,
        int (*command_handler)(void *arg, unsigned int cmd, void *param, unsigned int param_size),
        void *command_handler_arg);
void aimc__unregister_command_handler (struct _ImcInfo *imc_info, unsigned int target);

void aimc_response_param (void *response_param, int response_paramLen);

#endif
