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



/**
 *  @file adec_imc.h
 *
 *
 *  @author     Jung, Kyung Soon (kyungsoon.jung@leg.com)
 *  @version    0.0.1
 *  @date       2012-03-22
 *  @note
 *  @see        http://www.lge.com
 *  @addtogroup ADEC
 *  @{
 */


/******************************************************************************
  Header File Guarder
 ******************************************************************************/
#ifndef __ADEC_IMC_H__
#define __ADEC_IMC_H__

#include "common/adec_common.h"
#include "module/adec_module_list.h"


typedef enum _IMC_RESPONSE_TYPE
{
    IMC_RESPONSE_NOT_REQUIRED,
    IMC_RESPONSE_REQUIRED,
}IMC_RESPONSE_TYPE;

typedef enum _IMC_INTERRUPT_TYPE
{
    IMC_INTERRUPT_NOT_REQUIRED,
    IMC_INTERRUPT_REQUIRED,
}IMC_INTERRUPT_TYPE;

typedef enum _IMC_ACTION_TYPE
{
    IMC_ACTION_EXCUTE_CMD,
    IMC_ACTION_GET_CALLBACK,
}IMC_ACTION_TYPE;

typedef enum _IMC_ACTION_REPEAT_TYPE
{
    IMC_ACTION_ONCE,
    IMC_ACTION_REPEAT,
}IMC_ACTION_REPEAT_TYPE;

typedef struct _ImcSenderInfo
{
    ADEC_MODULE_ID      module;
    ADEC_CORE_TYPE      core;
    IMC_RESPONSE_TYPE   requesetReponse;
    int                 id;
}ImcSenderInfo;

typedef void (*PFN_ImcResponse)(
    int _iParam,
    void* _pParam,
    int _paramLen,
    void* _cbParam);

typedef ADEC_RESULT (*PFN_ImcCmdProc)(
    void* _module,
    int _cmd,
    ImcSenderInfo* _sender,
    void* _param,
    int _paramLen);

typedef void (*PFN_ImcCmdProcNotDef)(
    void* _self,
    ADEC_MODULE_ID  module,
    int _cmd,
    ImcSenderInfo* _sender,
    void* _param,
    int _paramLen);

typedef void (*PFN_ImcNoti)(
    void* _param,
    int _paramLen,
    void* _cbParam);

typedef struct _ImcCommandParameter
{
    int                 cmd;
    ADEC_MODULE_ID      target;
    ADEC_MODULE_ID      source;
    IMC_RESPONSE_TYPE   requestResponse;
    IMC_INTERRUPT_TYPE  requestInterrupt;
    PFN_ImcResponse     callback;
    void*               callbackParam;
    int                 paramLength;
    void*               param;
}ImcCommandParameter;

typedef struct _ImcResponseParameter
{
    ImcSenderInfo       target;
    ADEC_MODULE_ID      sender;
    IMC_INTERRUPT_TYPE  requestInterrupt;
    int                 cmd;
    ADEC_RESULT         result;
    void*               param;
    int                 paramLen;
}ImcResponseParameter;

typedef struct _ImcActionParameter
{
    IMC_ACTION_TYPE         actionType;
    IMC_ACTION_REPEAT_TYPE  repeatType;
    ADEC_MODULE_ID          target;
    union {
        struct {
            void*                   param;
            int                     cmd;
            int                     paramLen;
        }                   cmdParam;
        struct {
            PFN_ImcNoti             noti;
            void*                   param;
            int                     level;
            int                     levelCnt;
        }                   notiParam;
    }                       actionParam;
}ImcActionParameter;

typedef struct _ImcEventParameter
{
    IMC_INTERRUPT_TYPE      requestInterrupt;
    void*                   param;
    int                     paramLen;
}ImcEventParameter;

ADEC_RESULT IMC_Create(
    void**          _imc,
    unsigned int _core);

void IMC_Terminate(
    void*           _imc);

int IMC_GetStructSize(void);

ADEC_RESULT IMC_Init(
    void*           _imc,
    unsigned int _core);

ADEC_RESULT IMC_Finalize(
    void*           _imc);

ADEC_RESULT IMC_SendCommand(
    void*                   _imc,
    ImcCommandParameter*    _imcCommandParam,
    unsigned int*           _responseID);

ADEC_RESULT IMC_Response(
    void*                   _imc,
    ImcResponseParameter*   _ImcResponseParameter);

ADEC_RESULT IMC_SetTargetWriter(
    void*           _imc,
    ADEC_CORE_TYPE  _coreType,
    void*           _ipcWriter);

ADEC_RESULT IMC_SetTargetReader(
    void*           _imc,
    ADEC_CORE_TYPE  _coreType,
    void*           _ipcReader);

ADEC_RESULT IMC_CancelResponse(
    void*           _imc,
    unsigned int    _reponseID);

ADEC_RESULT IMC_RegisterCmdProcessor(
    void*           _imc,
    ADEC_MODULE_ID  _module,
    PFN_ImcCmdProc  _proc,
    void*           _moduleParam);

ADEC_RESULT IMC_RegisterEvent(
    void*           _imc,
    unsigned int    _event,
    ADEC_MODULE_ID  _owner,
    unsigned int*   _actionID,
    ImcActionParameter* _imcActionParam);

ADEC_RESULT IMC_CancelEvent(
    void*           _imc,
    unsigned int    _event,
    ADEC_MODULE_ID  _owner,
    unsigned int    _actionID);

ADEC_RESULT IMC_RaiseEvent(
    void*           _imc,
    unsigned int    _event,
    ADEC_MODULE_ID  _owner,
    ImcEventParameter* _imcEventParam);

struct _ImcInfo;
int IMC_RegisterNamedEvent(struct _ImcInfo *imc, const char *name, unsigned int target, int once,
        int (*callback_func)(void *arg, void *param, unsigned int param_size),
        void *callback_arg);
void IMC_UnregisterNamedEvent(struct _ImcInfo *imc, int event_id);
void IMC_UnregisterNamedEvent_onUID(struct _ImcInfo * imc, unsigned int uid);
int IMC_RaiseNamedEvent(struct _ImcInfo *imc, unsigned int event_source, const char *event_name,
        void *param, unsigned int param_size);

int IMC_ReadFromIpc(
    void*           _imc,
    void*           _ipcReader);

extern void (*IMC_ModuleTriggerFunc) (ADEC_MODULE_ID);

struct _IpcHeader;
ADEC_RESULT IMC_ProcessHeader(struct _ImcInfo *imc, struct _IpcHeader *header);

ADEC_RESULT IMC_SetLocalImc(
    void*           _imc);

struct _ImcInfo* IMC_GetLocalImc(
    int _create_not_exist);

void IMC_SetImcTracer(void *_imc, void *_tracer);

int IMC_GetIPCUnreadCounter(void *_imc);

const char * IMC_CommandToString (int cmd);

#endif //__ADEC_IMC_H__
/** @} */
