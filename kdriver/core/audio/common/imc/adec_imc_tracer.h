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

#ifndef __ADEC_IMC_TRACER_H__
#define __ADEC_IMC_TRACER_H__

#include "adec_imc.h"

typedef void (*PFN_TraceCmd)(
    void *_tracer,
    ADEC_MODULE_ID _module,
    unsigned int _cmd,
    ImcSenderInfo *_sender,
    unsigned int _param_len,
    void *_param,
    void * _ipc_hdr);

typedef void (*PFN_TraceResponse)(
    void *_tracer,
    unsigned int _action_id,
    int _result,
    unsigned int _param_len,
    void *_param,
    void * _ipc_hdr);

typedef void (*PFN_TraceNotificationi)(
    void *_tracer,
    unsigned int _action_id,
    unsigned int _param_len,
    void *_param,
    void * _ipc_hdr);

typedef void (*PFN_TraceCmdRegister)(
    void *_tracer,
    ADEC_MODULE_ID _module,
    unsigned int _action_id,
    unsigned int _event_id,
    IMC_ACTION_TYPE _action_type,
    IMC_ACTION_REPEAT_TYPE _repeat_type,
    unsigned int _cmd,
    unsigned int _param_len,
    void *_param,
    void * _ipc_hdr);

typedef void (*PFN_TraceCmdCancel)(
    void *_trace,
    unsigned int _event_id,
    unsigned int _action_id,
    void * _ipc_hdr);

typedef struct _ImcTracer {
    PFN_TraceCmd            cmd;
    PFN_TraceResponse       response;
    PFN_TraceNotificationi  noti;
    PFN_TraceCmdRegister    register_cmd;
    PFN_TraceCmdCancel      cancel_cmd;
}ImcTracer;

#ifdef ADEC_ENABLE_IMC_TRACE
#define TRACE_CMD(_TRACER_,_MODULE_,_CMD_,_SENDER_,_PARAM_LEN_,_PARAM_,_IPC_HDR_)\
    if(_TRACER_!=NULL) ((ImcTracer*)_TRACER_)->cmd(_TRACER_,_MODULE_,_CMD_,_SENDER_,_PARAM_LEN_,_PARAM_,_IPC_HDR_);
#define TRACE_RESPONSE(_TRACER_,_ACTION_ID_,_RESULT_,_PARAM_LEN_,_PARAM_,_IPC_HDR_)\
    if(_TRACER_!=NULL) ((ImcTracer*)_TRACER_)->response(_TRACER_,_ACTION_ID_,_RESULT_,_PARAM_LEN_,_PARAM_,_IPC_HDR_);
#define TRACE_NOTI(_TRACER_,_ACTION_ID_,_PARAM_LEN_,_PARAM_,_IPC_HDR_)\
    if(_TRACER_!=NULL) ((ImcTracer*)_TRACER_)->noti(_TRACER_,_ACTION_ID_,_PARAM_LEN_,_PARAM_,_IPC_HDR_);
#define TRACE_REGISTER(_TRACER_,_MODULE_,_ACTION_ID_,_EVENT_ID_,\
    _ACTION_TYPE_,_REPEAT_TYPE_,_CMD_,_PARAM_LEN_,_PARAM_,_IPC_HDR_)\
    if(_TRACER_!=NULL) ((ImcTracer*)_TRACER_)->register_cmd(_TRACER_,_MODULE_,_ACTION_ID_,_EVENT_ID_,\
    _ACTION_TYPE_,_REPEAT_TYPE_,_CMD_,_PARAM_LEN_,_PARAM_,_IPC_HDR_);
#define TRACE_CANCEL(_TRACER_,_EVENT_ID_,_ACTION_ID_,_IPC_HDR_)\
    if(_TRACER_!=NULL) ((ImcTracer*)_TRACER_)->cancel_cmd(_TRACER_,_EVENT_ID_,_ACTION_ID_,_IPC_HDR_);
#else
#define TRACE_CMD(...)
#define TRACE_RESPONSE(...)
#define TRACE_NOTI(...)
#define TRACE_REGISTER(...)
#define TRACE_CANCEL(...)
#endif



#endif
