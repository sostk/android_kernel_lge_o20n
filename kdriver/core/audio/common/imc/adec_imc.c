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
 *  @file adec_imc.c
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
#include "adec_imc.h"
#include "common/adec_debug.h"
#include "common/adec_debug_index.h"
#include "adec_imc_cmd.h"
#include "adec_imc_tracer.h"

#include "aimc_internal.h"

#include "common/adec_common.h"
#include "common/adec_log.h"
#include "module/adec_module_list.h"
#include "module/uid.h"
#include "ipc/adec_ipc.h"
#include "util/adec_rbtree.h"
#include "imc/cmd/module_cmd_buffer.h"
#include "imc/cmd/module_cmd_msmixer.h"

#include "common/log.h"

logm_define (com_imc, log_level_noti);
#define trace(fmt,args...)	logm_trace(com_imc,fmt,##args)
#define debug(fmt,args...)	logm_debug(com_imc,fmt,##args)
#define info(fmt,args...)	logm_info(com_imc,fmt,##args)
#define noti(fmt,args...)	logm_noti(com_imc,fmt,##args)
#define error(fmt,args...)	logm_error(com_imc,fmt,##args)


#define ADEC_CNST_IMC_MAX_ACTION_COUNT      50
#define ADEC_CNST_IMC_MAX_UNREAD_COUNT      20

#if (ADEC_OPT_CODE == CODE_KERNEL)
#define IMC_PLATFORM_NAME           "KDRV"
#elif (ADEC_OPT_CODE == CODE_DSP)
#define IMC_PLATFORM_NAME           "DSP"
#else
#define IMC_PLATFORM_NAME           "USER"
#endif

void (*IMC_ModuleTriggerFunc) (ADEC_MODULE_ID);

/******************************************************************************
  Local Type Definitions
 ******************************************************************************/
typedef struct _ImcNotiInfo
{
    struct link list;

    IMC_ACTION_REPEAT_TYPE repeatType;
    PFN_ImcNoti notiFunc;
    void *notiParam;
    unsigned int notiID;
} ImcNotiInfo;

typedef struct _ImcResponseInfo
{
    struct link list;

    long long insertTime;
    PFN_ImcResponse responseFunc;
    void *responseParam;
    unsigned int responseID;
} ImcResponseInfo;

typedef struct _ImcCmdProcInfo
{
    PFN_ImcCmdProc proc;
    void *moduleParam;

} ImcCmdProcInfo;

typedef struct _ImcActionInfo
{
    ImcActionParameter actionParam;
    unsigned int actionID;
} ImcActionInfo;


#define IMC_ACTION_ID(__INDEX, __CORE) (((__CORE&0x0F) << 20) | (__INDEX & 0xFFFFF))
#define IMC_EVENT_ID(__EVENT_ID, __OWNER) (((__EVENT_ID & 0xFFFFFF) << 8) | (__OWNER & 0xFF))
#define IMC_OPTION_FLAG(__RSP, __ACT, __RPT) \
    (((__RSP & 0x1) )|\
     ((__ACT & 0x1) << 1) |\
     ((__RPT & 0x1) << 2))
#define IMC_GET_OPT_RSP(__OPT)  (__OPT & 0x01)
#define IMC_GET_OPT_ACT(__OPT)  ((__OPT >> 1) & 0x01)
#define IMC_GET_OPT_RPT(__OPT)  ((__OPT >> 2) & 0x01)

enum imc_action
{
    IMC_ACTION_DEBUG,
    IMC_ACTION_COMMAND,
    IMC_ACTION_RESPONSE,
    IMC_ACTION_REGISTER,
    IMC_ACTION_CANCEL,
    IMC_ACTION_NOTIFICATION,
    IMC_ACTION_NEVENT_ADD,
    IMC_ACTION_NEVENT_DEL,
    IMC_ACTION_NEVENT_HANDLE,
};


/******************************************************************************
  Static Variable Declarations
 ******************************************************************************/
typedef struct _ImcEventInfo
{
    void *eventParam;
    int eventLength;
    ImcActionInfo imcActionArray[ADEC_CNST_IMC_MAX_ACTION_COUNT];
    int actionCount;
} ImcEventInfo;

struct named_event
{
    /* linked at struct _ImcInfo::event_list */
    struct link list;

    /* informations from event handler */
    unsigned int event_id;
    unsigned int processor_from;
    int once;

    /* target that the event registered on */
    unsigned int target_on;
    char event_name[32];

    int (*callback_func) (void *arg, void *param, unsigned int param_size);
    void *callback_arg;
};

typedef struct _ImcMsg
{
    unsigned int target;
    int cmd;
    void *param;
    int paramLen;
    ImcSenderInfo sender;
    unsigned int unreadCounter;

    struct _ImcMsg *next;
} ImcMsg;

/******************************************************************************
  Static Variable Declarations
 ******************************************************************************/
static ADEC_MUTEX_DECLARE (gImcMutex);
static void *LOCAL_IMC;

/******************************************************************************
  Static Function Declarations
 ******************************************************************************/

#if defined (_DSP_TYPE) && _DSP_TYPE == 0
static ADEC_INLINE ADEC_RESULT ADEC_SECT_IRAM1_TEXT _IMC_ProcessImc (ImcInfo * _imc,
    unsigned int _target, int _cmd, void *_param, int _paramLen, ImcSenderInfo * _sender);
static ADEC_RESULT ADEC_SECT_IRAM1_TEXT process_command (ImcInfo * imc, IpcHeader * ipcHeader);
ADEC_RESULT ADEC_SECT_IRAM1_TEXT IMC_ProcessHeader (ImcInfo * imc, IpcHeader * header);
#endif


static ADEC_INLINE ADEC_RESULT _IMC_SendLocalCommand (ImcInfo * _imc,
    ImcCommandParameter * _imcCommandParam, unsigned int *_responseID);

static ADEC_INLINE ADEC_RESULT _IMC_SendRemoteCommand (ImcInfo * _imc,
    unsigned int _myCore,
    unsigned int _targetCore, ImcCommandParameter * _imcCommandParam, unsigned int *_responseID);


static ADEC_INLINE ADEC_RESULT _IMC_RegisterRemoteAction (ImcInfo * _imc,
    unsigned int _eventID,
    unsigned int _targetCore, unsigned int _actionID, ImcActionParameter * _imcActionParam);

static ADEC_INLINE ADEC_RESULT _IMC_CancelLocalAction (ImcInfo * _imc,
    unsigned int _eventID, unsigned int _actionID);

static ADEC_INLINE ADEC_RESULT _IMC_CancelRemoteAction (ImcInfo * _imc,
    unsigned int _eventID, unsigned int _targetCore, unsigned int _actionID);


static ADEC_INLINE ADEC_RESULT _IMC_InsertResponseToList (ImcInfo * _imc,
    PFN_ImcResponse _responseFunc, void *_responseParam, unsigned int _responseID);

static ADEC_INLINE ADEC_RESULT _IMC_InsertNotiToList (ImcInfo * _imc,
    IMC_ACTION_REPEAT_TYPE _repeatType, PFN_ImcNoti _noti, void *_param, unsigned int _actionID);

static ADEC_INLINE ADEC_RESULT _IMC_InsertActionToList (ImcEventInfo * _event,
    ImcActionParameter * _imcActionParam, unsigned int _actionID);


static ADEC_INLINE ADEC_RESULT _IMC_DeleteActionFromList (ImcEventInfo * _eventInfo,
    unsigned int _actionID);

static ADEC_INLINE ADEC_RESULT _IMC_FindAndClearResponse (ImcInfo * _imc,
    unsigned int _responseID, ImcResponseInfo * _info);

static ADEC_INLINE ADEC_RESULT _IMC_FindAndClearNotification (ImcInfo * _imc,
    unsigned int _actionID, ImcNotiInfo * _imcNotiInfo);


static ADEC_INLINE ADEC_RESULT _IMC_ProcessImc (ImcInfo * _imc,
    unsigned int _target, int _cmd, void *_param, int _paramLen, ImcSenderInfo * _sender);

static ADEC_INLINE ADEC_RESULT _IMC_Notification (void *_imc,
    unsigned int source,
    unsigned int _target, ImcEventParameter * _ImcEventParameter, unsigned int _actionID);

/******************************************************************************
  Static Function Implementations
 ******************************************************************************/

static ADEC_INLINE ADEC_RESULT _IMC_SendLocalCommand (ImcInfo * _imc,
    ImcCommandParameter * _imcCommandParam, unsigned int *_responseID)
{
    ImcSenderInfo senderInfo;
    int msgID;

    ADEC_ASSERT (_imc != NULL, return ADEC_ERR_NULL);

    msgID = (_imc->imcIndex++) & 0xFFFFFF;
    if (_responseID != NULL)
    {
        *_responseID = msgID;
    }

    senderInfo.module = _imcCommandParam->source;
    senderInfo.id = msgID;
    senderInfo.requesetReponse = _imcCommandParam->requestResponse;

    if (_imcCommandParam->requestResponse)
    {
        _IMC_InsertResponseToList (_imc,
            _imcCommandParam->callback, _imcCommandParam->callbackParam, msgID);
    }

    _IMC_ProcessImc (_imc,
        _imcCommandParam->target,
        _imcCommandParam->cmd, _imcCommandParam->param, _imcCommandParam->paramLength, &senderInfo);

    return ADEC_ERR_NONE;
}

static ADEC_INLINE ADEC_RESULT _IMC_SendRemoteCommand (ImcInfo * _imc,
    unsigned int _myCore,
    unsigned int _targetCore, ImcCommandParameter * _imcCommandParam, unsigned int *_responseID)
{
    IpcHeader ipcHeader;
    unsigned int msgID;

    msgID = (_imc->imcIndex++) & 0xFFFFFF;
    *_responseID = msgID;

    ipcHeader.cmd = (unsigned int) (_imcCommandParam->cmd);
    ipcHeader.paramLength = (unsigned int) (_imcCommandParam->paramLength);
    ipcHeader.senderInfo.identifier = msgID;
    ipcHeader.senderInfo.sender = _imcCommandParam->source;
    ipcHeader.targetInfo.action = IMC_ACTION_COMMAND;
    ipcHeader.targetInfo.optionFlag = IMC_OPTION_FLAG (_imcCommandParam->requestResponse, 0, 0);
    ipcHeader.targetInfo.target = _imcCommandParam->target;

    if (_imcCommandParam->requestResponse)
    {
        _IMC_InsertResponseToList (_imc,
            _imcCommandParam->callback, _imcCommandParam->callbackParam, msgID);
    }

    return aimc_ipc_send (_imc, _targetCore, &ipcHeader, _imcCommandParam->param);
}

static ADEC_INLINE ADEC_RESULT _IMC_RegisterLocalAction (ImcInfo * _imc,
    unsigned int _eventID, unsigned int _actionID, ImcActionParameter * _imcActionParam)
{
    void *RBInfo;
    ImcEventInfo *eventInfo;
    ADEC_RESULT result;

    /* Regist Action */
    result = RBTree_Search (_imc->imcEventTree, _eventID, &RBInfo);
    if (result == ADEC_ERR_NOT_FOUND)
    {
        RBInfo = ADEC_MALLOC (NULL, sizeof (ImcEventInfo), ImcEventInfo);
        if (RBInfo == NULL)
        {
            return ADEC_ERR_NOT_ENOUGH_MEM;
        }

        ADEC_MEMSET (NULL, RBInfo, 0, sizeof (ImcEventInfo));
        RBTree_CreateNode (_imc->imcEventTree, _eventID, RBInfo);
    }
    eventInfo = (ImcEventInfo *) RBInfo;
    result = _IMC_InsertActionToList (eventInfo, _imcActionParam, _actionID);

    debug ("Receive Register_Notification(%s) : eventID(%xd), actionID(%x) \n",
        IMC_PLATFORM_NAME, _eventID, _actionID);

    return result;
}

static ADEC_INLINE ADEC_RESULT _IMC_RegisterRemoteAction (ImcInfo * _imc,
    unsigned int _eventID,
    unsigned int _targetCore, unsigned int _actionID, ImcActionParameter * _imcActionParam)
{
    IpcHeader ipcHeader;

    ipcHeader.senderInfo.identifier = _actionID;
    ipcHeader.senderInfo.sender = _imcActionParam->target;
    ipcHeader.targetInfo.action = IMC_ACTION_REGISTER;
    ipcHeader.targetInfo.target = _imcActionParam->actionParam.notiParam.level;
    ADEC_ASSERT ((_imcActionParam->actionType & (~1)) == 0, return ADEC_ERR_RANGE;
        );
    ADEC_ASSERT ((_imcActionParam->repeatType & (~1)) == 0, return ADEC_ERR_RANGE;
        );
    ipcHeader.targetInfo.optionFlag =
        IMC_OPTION_FLAG (0, _imcActionParam->actionType, _imcActionParam->repeatType);
    ipcHeader.extField = _eventID;

    if (_imcActionParam->actionType == IMC_ACTION_EXCUTE_CMD)
    {
        ipcHeader.cmd = (unsigned int) (_imcActionParam->actionParam.cmdParam.cmd);
        ipcHeader.paramLength = (unsigned int) (_imcActionParam->actionParam.cmdParam.paramLen);

        return aimc_ipc_send (_imc, _targetCore, &ipcHeader,
            _imcActionParam->actionParam.cmdParam.param);
    }
    else if (_imcActionParam->actionType == IMC_ACTION_GET_CALLBACK)
    {
        ipcHeader.cmd = 0;
        ipcHeader.paramLength = 0;

        return aimc_ipc_send (_imc, _targetCore, &ipcHeader, NULL);
    }

    return ADEC_ERR_RANGE;
}

static ADEC_INLINE ADEC_RESULT _IMC_CancelLocalAction (ImcInfo * _imc,
    unsigned int _eventID, unsigned int _actionID)
{
    void *RBInfo;
    ImcEventInfo *eventInfo;
    ADEC_RESULT result;

    /* Delete Action */
    result = RBTree_Search (_imc->imcEventTree, _eventID, &RBInfo);
    if (result != ADEC_ERR_NONE)
    {
        ADEC_ASSERT (result == ADEC_ERR_NOT_FOUND, return result);
        return result;
    }

    eventInfo = (ImcEventInfo *) RBInfo;

    result = _IMC_DeleteActionFromList (eventInfo, _actionID);
    if (result == ADEC_ERR_RANGE || eventInfo->actionCount == 0)
    {
        result = RBTree_Delete (_imc->imcEventTree, _eventID);
    }

    debug ("Receive Cancel_Notification(%s) : eventID(%x), actionID(%x) \n",
        IMC_PLATFORM_NAME, _eventID, _actionID);

    return result;
}

static ADEC_INLINE ADEC_RESULT _IMC_CancelRemoteAction (ImcInfo * _imc,
    unsigned int _eventID, unsigned int _targetCore, unsigned int _actionID)
{
    IpcHeader ipcHeader;

    ipcHeader.cmd = IMC_ACTION_CANCEL;
    ipcHeader.targetInfo.action = IMC_ACTION_CANCEL;
    ipcHeader.senderInfo.identifier = _actionID;
    ipcHeader.paramLength = 0;
    ipcHeader.extField = _eventID;

    return aimc_ipc_send (_imc, _targetCore, &ipcHeader, NULL);
}

////////////////////////////////////////////////////////////////////////////////
// Cuation : Do not call this function in the interrrupt service routine
////////////////////////////////////////////////////////////////////////////////
static ADEC_INLINE ADEC_RESULT _IMC_InsertResponseToList (ImcInfo * _imc,
    PFN_ImcResponse _responseFunc, void *_responseParam, unsigned int _responseID)
{
    ImcResponseInfo *response;

    ADEC_MUTEX_LOCK (&gImcMutex);

    response = ADEC_CALLOC (NULL, sizeof (*response), void);
    if (!response)
    {
        error ("no mem\n");
        ADEC_MUTEX_RELEASE (&gImcMutex);
        return ADEC_ERR_NOT_ENOUGH_MEM;
    }

    response->responseFunc = _responseFunc;
    response->responseParam = _responseParam;
    response->responseID = _responseID;
    response->insertTime = ADEC_GET_CURRENT_CLOCK ();
    link_add (&_imc->resp_list, &response->list);

    ADEC_MUTEX_RELEASE (&gImcMutex);

    return ADEC_ERR_NONE;
}

static ADEC_INLINE ADEC_RESULT _IMC_InsertNotiToList (ImcInfo * _imc,
    IMC_ACTION_REPEAT_TYPE _repeatType, PFN_ImcNoti _noti, void *_param, unsigned int _actionID)
{
    ImcNotiInfo *notiInfo;

    ADEC_MUTEX_LOCK (&gImcMutex);

    notiInfo = ADEC_CALLOC (NULL, sizeof (*notiInfo), void);
    if (!notiInfo)
    {
        error ("no mem\n");
        ADEC_MUTEX_RELEASE (&gImcMutex);
        return ADEC_ERR_NOT_ENOUGH_MEM;
    }

    notiInfo->repeatType = _repeatType;
    notiInfo->notiFunc = _noti;
    notiInfo->notiID = _actionID;
    notiInfo->notiParam = _param;

    link_add (&_imc->noti_list, &notiInfo->list);

    ADEC_MUTEX_RELEASE (&gImcMutex);

    return ADEC_ERR_NONE;
}

static ADEC_INLINE ADEC_RESULT _IMC_InsertActionToList (ImcEventInfo * _event,
    ImcActionParameter * _imcActionParam, unsigned int _actionID)
{
    int actionCnt;
    ADEC_MUTEX_LOCK (&gImcMutex);

    if (_event->actionCount >= ADEC_CNST_IMC_MAX_ACTION_COUNT)
    {
//      ADEC_MUTEX_RELEASE(&gImcMutex);
//      return ADEC_ERR_OVERFLOW;
        _event->actionCount = 0;
    }

    actionCnt = _event->actionCount;
    ADEC_MEMCPY (NULL,
        &_event->imcActionArray[actionCnt].actionParam,
        _imcActionParam, sizeof (ImcActionParameter));
    _event->imcActionArray[_event->actionCount].actionID = _actionID;

    if (_imcActionParam->actionType == IMC_ACTION_EXCUTE_CMD)
    {
        void *cmdParam;
        unsigned int paramLen;

        cmdParam = _imcActionParam->actionParam.cmdParam.param;
        paramLen = _imcActionParam->actionParam.cmdParam.paramLen;
        if (cmdParam != NULL && paramLen != 0)
        {
            void *dupParam;
            dupParam = ADEC_MALLOC (NULL, paramLen, void);

            if (dupParam == NULL)
            {
                ADEC_MUTEX_RELEASE (&gImcMutex);
                return ADEC_ERR_NOT_ENOUGH_MEM;
            }

            ADEC_MEMCPY (NULL, dupParam, cmdParam, paramLen);

            _event->imcActionArray[actionCnt].actionParam.actionParam.cmdParam.param = dupParam;
            _event->imcActionArray[actionCnt].actionParam.actionParam.cmdParam.paramLen = paramLen;
        }
        else
        {
            _event->imcActionArray[actionCnt].actionParam.actionParam.cmdParam.param = NULL;
            _event->imcActionArray[actionCnt].actionParam.actionParam.cmdParam.paramLen = 0;
        }

    }
    else
    {
        if (!(_imcActionParam->actionParam.notiParam.level > 0
                && _imcActionParam->actionParam.notiParam.level <= 1000))
        {
            _event->imcActionArray[_event->actionCount].actionParam.actionParam.notiParam.level = 1;
            _event->imcActionArray[_event->actionCount].actionParam.actionParam.notiParam.levelCnt =
                1;
        }
        else
        {
            _event->imcActionArray[_event->actionCount].actionParam.actionParam.notiParam.level =
                _imcActionParam->actionParam.notiParam.level;
            _event->imcActionArray[_event->actionCount].actionParam.actionParam.notiParam.levelCnt =
                _imcActionParam->actionParam.notiParam.level;
        }
    }

    _event->actionCount++;

    ADEC_MUTEX_RELEASE (&gImcMutex);

    return ADEC_ERR_NONE;
}

static ADEC_INLINE ADEC_RESULT _IMC_DeleteActionFromList (ImcEventInfo * _eventInfo,
    unsigned int _actionID)
{
    int i;
    ImcActionInfo *curAction;

    ADEC_MUTEX_LOCK (&gImcMutex);

    if (_eventInfo->actionCount >= ADEC_CNST_IMC_MAX_ACTION_COUNT)
    {
        error ("Action count is too big. Struct seems like to be broken.\n");
        ADEC_MUTEX_RELEASE (&gImcMutex);
        return ADEC_ERR_CORRUPTED;
    }

    for (i = 0; i < _eventInfo->actionCount; i++)
    {
        if (_eventInfo->imcActionArray[i].actionID == _actionID)
        {
#if 0
            ADEC_ASSERT (_eventInfo->actionCount > 0, return ADEC_ERR_RANGE);
#else
            if (_eventInfo->actionCount <= 0)
            {
                error ("[#ERROR#]_eventInfo->actionCount[%d] is not proper !!!\n",
                    _eventInfo->actionCount);
                ADEC_MUTEX_RELEASE (&gImcMutex);
                return ADEC_ERR_RANGE;
            }
#endif

            curAction = &_eventInfo->imcActionArray[i];
            if (curAction->actionParam.actionType == IMC_ACTION_EXCUTE_CMD)
            {
                if (curAction->actionParam.actionParam.cmdParam.param != NULL)
                {
                    ADEC_FREE (NULL, curAction->actionParam.actionParam.cmdParam.param);
                }
            }
            _eventInfo->actionCount--;

            if (_eventInfo->actionCount > i)
            {
                ADEC_MEMCPY (NULL,
                    &(_eventInfo->imcActionArray[i]),
                    &(_eventInfo->imcActionArray[i + 1]),
                    sizeof (ImcActionInfo) * (_eventInfo->actionCount - i));
            }
            ADEC_MUTEX_RELEASE (&gImcMutex);
            return ADEC_ERR_NONE;
        }
    }
    ADEC_MUTEX_RELEASE (&gImcMutex);
    return ADEC_ERR_NOT_FOUND;
}

////////////////////////////////////////////////////////////////////////////////
// Cuation : Do not call this function in the interrrupt service routine
////////////////////////////////////////////////////////////////////////////////
static ADEC_INLINE ADEC_RESULT _IMC_FindAndClearResponse (ImcInfo * _imc,
    unsigned int _responseID, ImcResponseInfo * _info)
{
    ImcResponseInfo *response;
    int found;

    ADEC_MUTEX_LOCK (&gImcMutex);
    found = 0;
    for_each_link_entry (response, &_imc->resp_list, list)
    {
        if (response->responseID == _responseID)
        {
            link_del (&response->list);
            *_info = *response;
            ADEC_FREE (NULL, response);
            found = 1;
            break;
        }
    }

    if (!found)
    {
        error ("not found\n");
        ADEC_MUTEX_RELEASE (&gImcMutex);
        return ADEC_ERR_NOT_FOUND;
    }
    ADEC_MUTEX_RELEASE (&gImcMutex);
    return ADEC_ERR_NONE;
}

static ADEC_INLINE ADEC_RESULT _IMC_FindAndClearNotification (ImcInfo * _imc,
    unsigned int _actionID, ImcNotiInfo * _imcNotiInfo)
{
    ImcNotiInfo *noti;
    int found = 0;

    ADEC_MUTEX_LOCK (&gImcMutex);
    for_each_link_entry (noti, &_imc->noti_list, list)
    {
        if (noti->notiID == _actionID)
        {
            found = 1;
            *_imcNotiInfo = *noti;
            if (noti->repeatType == IMC_ACTION_ONCE)
            {
                link_del (&noti->list);

                ADEC_FREE (NULL, noti);
            }
            break;
        }
    }

    if (!found)
    {
        error ("not found\n");
        ADEC_MUTEX_RELEASE (&gImcMutex);

        return ADEC_ERR_NOT_FOUND;
    }
    ADEC_MUTEX_RELEASE (&gImcMutex);

    return ADEC_ERR_NONE;
}

static ADEC_INLINE ADEC_RESULT _IMC_ProcessImc (ImcInfo * _imc,
    unsigned int _target, int _cmd, void *_param, int _paramLen, ImcSenderInfo * _sender)
{
    int ret;
    unsigned int flags = 0;

    if (_sender->requesetReponse)
        flags |= AIMC_DISPATCH_FLAG_REQUIRE_RESPONSE;

    ret = aimc_dispatch_command (_imc, _target, _cmd, _param, _paramLen,
        _sender->module, _sender->id, flags);

    return -ret;
}

static ADEC_INLINE ADEC_RESULT _IMC_Notification (void *_imc,
    unsigned int source,
    unsigned int _target, ImcEventParameter * _ImcEventParameter, unsigned int _actionID)
{
    ImcInfo *imc;
    ImcNotiInfo notiInfo;
    unsigned int core;
    unsigned int myCore;
    ADEC_RESULT result;

    imc = (ImcInfo *) _imc;

    ADEC_ASSERT (_imc != NULL, return ADEC_ERR_NULL);
    core = ModuleList_FindModule (_target);
    myCore = imc->core;

    // Local Notification
    if (core == myCore)
    {
        result = _IMC_FindAndClearNotification (imc, _actionID, &notiInfo);
        if (result != ADEC_ERR_NONE)
        {
            error ("Fail to find notification (%d)\n", result);
            return result;
        }

        if (notiInfo.notiFunc)
        {
            notiInfo.notiFunc (_ImcEventParameter->param,
                _ImcEventParameter->paramLen, notiInfo.notiParam);
        }
    }
    // Remote Notification
    else
    {
        IpcHeader ipc = { };

        ipc.cmd = IMC_ACTION_NOTIFICATION;
        ipc.paramLength = (unsigned int) (_ImcEventParameter->paramLen);
        ipc.senderInfo.identifier = _actionID;
        ipc.senderInfo.sender = source;
        ipc.targetInfo.action = IMC_ACTION_NOTIFICATION;
        ipc.targetInfo.target = _target;

        return aimc_ipc_send (_imc, core, &ipc, _ImcEventParameter->param);
    }

    return ADEC_ERR_NONE;
}

/******************************************************************************
  Extern Function Implementaions
 ******************************************************************************/

ADEC_RESULT IMC_Create (void **_imc, unsigned int _core)
{
    ImcInfo *imc;
    int structSize = sizeof (ImcInfo);

    *_imc = imc = ADEC_MALLOC (NULL, structSize, ImcInfo);
    if (imc == NULL)
    {
        return ADEC_ERR_NOT_ENOUGH_MEM;
    }

    return IMC_Init (imc, _core);
}

void IMC_Terminate (void *_imc)
{
    if (_imc != NULL)
    {
        ADEC_FREE (NULL, _imc);
    }
}

int IMC_GetStructSize (void)
{
    return sizeof (ImcInfo);
}

static void _ImcEventInfo_Terminate (void *_ptr)
{
    if (_ptr != NULL)
    {
        ADEC_FREE (NULL, _ptr);
    }
}

ADEC_RESULT IMC_Init (void *_imc, unsigned int _core)
{
    ImcInfo *imc;
    ADEC_RESULT result;

    imc = (ImcInfo *) _imc;

    ADEC_ASSERT (_imc != NULL, return ADEC_ERR_NULL);

    ADEC_MEMSET (NULL, _imc, 0, sizeof (ImcInfo));
    if (_core == 0)
        imc->core = ModuleList_GetPlatform ();
    else
        imc->core = _core;
    result = RBTree_CreateTree (&imc->imcEventTree, _ImcEventInfo_Terminate);

    imc->unreadCounter = 0;
    link_init (&imc->noti_list);
    link_init (&imc->resp_list);
    link_init (&imc->event_list);

    aud_mutex_init (&imc->lock);

    return result;
}

ADEC_RESULT IMC_Finalize (void *_imc)
{
    ImcInfo *imc;
    ADEC_RESULT result;

    imc = (ImcInfo *) _imc;

    ADEC_ASSERT (_imc != NULL, return ADEC_ERR_NULL);

    while (!link_empty (&imc->noti_list))
    {
        ImcNotiInfo *noti = link_container (struct _ImcNotiInfo, list, imc->noti_list.next);
        link_del (&noti->list);
        ADEC_FREE (NULL, noti);
    }

    while (!link_empty (&imc->resp_list))
    {
        ImcResponseInfo *resp = link_container (struct _ImcResponseInfo, list, imc->resp_list.next);
        link_del (&resp->list);
        ADEC_FREE (NULL, resp);
    }

    while (!link_empty (&imc->event_list))
    {
        struct named_event *e = link_container (struct named_event, list, imc->event_list.next);
        link_del (&e->list);
        ADEC_FREE (NULL, e);
    }

    result = RBTree_DeleteTree (imc->imcEventTree);

    return result;
}


ADEC_RESULT IMC_SendCommand (void *_imc,
    ImcCommandParameter * _imcCommandParam, unsigned int *_responseID)
{
    ImcInfo *imc;
    unsigned int myCore;
    unsigned int targetCore;

    imc = (ImcInfo *) _imc;

    ADEC_ASSERT (_imc != NULL, return ADEC_ERR_NULL);
    ADEC_ASSERT (_imcCommandParam != NULL, return ADEC_ERR_NULL);

    myCore = imc->core;
    targetCore = ModuleList_FindModule (_imcCommandParam->target);

    // Send message to the target, located same core
    if (myCore == targetCore)
    {
        return _IMC_SendLocalCommand ((ImcInfo *) _imc, _imcCommandParam, _responseID);
    }
    // Send message to the target, located different core
    else
    {
        return _IMC_SendRemoteCommand (
            (ImcInfo *) _imc, myCore, targetCore, _imcCommandParam, _responseID);
    }
}

ADEC_RESULT IMC_Response (void *_imc, ImcResponseParameter * _ImcResponseParameter)
{
    ImcInfo *imc;
    ImcResponseInfo response;
    long long currentTime;
    unsigned int core;
    unsigned int myCore;
    ADEC_RESULT result;

    imc = (ImcInfo *) _imc;

    ADEC_ASSERT (_imc != NULL, return ADEC_ERR_NULL);
    core = ModuleList_FindModule (_ImcResponseParameter->target.module);
    myCore = imc->core;

    // Local response
    if (core == myCore)
    {
        result = _IMC_FindAndClearResponse (imc, _ImcResponseParameter->target.id, &response);
        if (result != ADEC_ERR_NONE)
        {
            error ("Fail to find response (%d)\n", result);
            return result;
        }
        currentTime = ADEC_GET_CURRENT_CLOCK ();

        debug ("Response requeseted 0x%016" __PRT64X ", posted 0x%016" __PRT64X "\n",
            response.insertTime, currentTime);

        if (response.responseFunc)
        {
            response.responseFunc (_ImcResponseParameter->result, _ImcResponseParameter->param,
                _ImcResponseParameter->paramLen, response.responseParam);
        }
    }
    // Remote response
    else
    {
        IpcHeader ipc = { };

        ipc.cmd = (unsigned int) (_ImcResponseParameter->cmd);
        ipc.paramLength = _ImcResponseParameter->paramLen;
        ipc.senderInfo.identifier = _ImcResponseParameter->target.id;
        ipc.senderInfo.sender = _ImcResponseParameter->sender;
        ipc.targetInfo.target = _ImcResponseParameter->target.module;
        ipc.targetInfo.optionFlag = _ImcResponseParameter->result;
        ipc.targetInfo.action = IMC_ACTION_RESPONSE;

        ADEC_ASSERT (_ImcResponseParameter->paramLen < ADEC_CNST_IPC_MAX_PARAM_SIZE - 4,
            return ADEC_ERR_DATA_SIZE);

        return aimc_ipc_send (_imc, core, &ipc, _ImcResponseParameter->param);
    }

    return ADEC_ERR_NONE;
}

ADEC_RESULT IMC_RegisterCmdProcessor (void *_imc,
    unsigned int _module, PFN_ImcCmdProc _proc, void *_moduleParam)
{
    int ret;

    ret = aimc__register_command_handler (_imc, _module, (void *) _proc, _moduleParam);

    return -ret;
}

ADEC_RESULT IMC_RegisterEvent (void *_imc,
    unsigned int _event,
    unsigned int _owner, unsigned int *_actionID, ImcActionParameter * _imcActionParam)
{
    ImcInfo *imc;
    unsigned int myCore;
    unsigned int targetCore;
    unsigned int eventID;
    ADEC_RESULT result;
    int found;

    imc = (ImcInfo *) _imc;

    ADEC_ASSERT (_imc != NULL, return ADEC_ERR_NULL);
    ADEC_ASSERT (_imcActionParam != NULL, return ADEC_ERR_NULL);

    /* Check Core */
    myCore = imc->core;
    targetCore = ModuleList_FindModule (_owner);

    eventID = IMC_EVENT_ID (_event, _owner);

    ADEC_MUTEX_LOCK (&gImcMutex);
    do
    {
        ImcNotiInfo *noti;

        found = 0;

        *_actionID = IMC_ACTION_ID (imc->imcActionIndex++, imc->core);

        for_each_link_entry (noti, &imc->noti_list, list)
        {
            if (noti->notiID == *_actionID)
            {
                found = 1;
                break;
            }
        }
    }
    while (found);
    ADEC_MUTEX_RELEASE (&gImcMutex);

    /* Regist Notification */
    if (_imcActionParam->actionType == IMC_ACTION_GET_CALLBACK)
    {
        result = _IMC_InsertNotiToList (imc,
            _imcActionParam->repeatType,
            _imcActionParam->actionParam.notiParam.noti,
            _imcActionParam->actionParam.notiParam.param, *_actionID);

        ADEC_ASSERT (result == ADEC_ERR_NONE, return result);
    }

    debug ("Send Register_Notification(%s) : eventID(%x), actionID(%x) \n",
        IMC_PLATFORM_NAME, eventID, *_actionID);

    /* Regist Action */
    if (myCore == targetCore)
    {
        return _IMC_RegisterLocalAction ((ImcInfo *) _imc, eventID, *_actionID, _imcActionParam);
    }
    else
    {
        return _IMC_RegisterRemoteAction (
            (ImcInfo *) _imc, eventID, targetCore, *_actionID, _imcActionParam);
    }
}

ADEC_RESULT IMC_CancelEvent (void *_imc,
    unsigned int _event, unsigned int _owner, unsigned int _actionID)
{
    ImcInfo *imc;
    unsigned int myCore;
    unsigned int targetCore;
    unsigned int eventID;
    ImcNotiInfo *noti;
    int found = 0;

    imc = (ImcInfo *) _imc;
    ADEC_ASSERT (_imc != NULL, return ADEC_ERR_NULL);

    eventID = IMC_EVENT_ID (_event, _owner);

    /* Delete Notification */
    ADEC_MUTEX_LOCK (&gImcMutex);
    for_each_link_entry (noti, &imc->noti_list, list)
    {
        if (noti->notiID == _actionID)
        {
            link_del (&noti->list);
            ADEC_FREE (NULL, noti);
            found = 1;
            break;
        }
    }
    if (!found)
        error ("not found\n");
    ADEC_MUTEX_RELEASE (&gImcMutex);

    debug ("Send Cancel_Notification(%s) : eventID(%x), actionID(%x) \n",
        IMC_PLATFORM_NAME, eventID, _actionID);

    /* Check Core */
    myCore = imc->core;
    targetCore = ModuleList_FindModule (_owner);

    /* Cancel Action */
    if (myCore == targetCore)
    {
        return _IMC_CancelLocalAction ((ImcInfo *) _imc, eventID, _actionID);
    }
    else
    {
        return _IMC_CancelRemoteAction ((ImcInfo *) _imc, eventID, targetCore, _actionID);
    }
}

ADEC_RESULT IMC_RaiseEvent (void *_imc,
    unsigned int _event, unsigned int _owner, ImcEventParameter * _imcEventParameter)
{
    ImcInfo *imc;
    unsigned int eventID;
    void *RBInfo;
    unsigned int responseID;
    int i;

    ImcEventInfo *eventInfo;
    ImcActionInfo *actionInfo;
    ImcCommandParameter imcCommandParam;
    ADEC_RESULT result;

    imc = (ImcInfo *) _imc;

    ADEC_ASSERT (_imc != NULL, return ADEC_ERR_NULL);

    eventID = IMC_EVENT_ID (_event, _owner);

    result = RBTree_Search (imc->imcEventTree, eventID, &RBInfo);

    if (RBInfo == NULL || result != ADEC_ERR_NONE)
    {
        return result;
    }

    eventInfo = (ImcEventInfo *) RBInfo;

    if (eventInfo->actionCount > ADEC_CNST_IMC_MAX_ACTION_COUNT)
    {
        error ("Action count is too big. Struct seems like to be broken.\n");
        //TODO : Modified bellow
        while (1);
        return ADEC_ERR_CORRUPTED;
    }

    for (i = 0; i < eventInfo->actionCount; i++)
    {
        actionInfo = &eventInfo->imcActionArray[i];

        if (actionInfo->actionParam.actionType == IMC_ACTION_EXCUTE_CMD)
        {
            imcCommandParam.cmd = actionInfo->actionParam.actionParam.cmdParam.cmd;
            imcCommandParam.target = actionInfo->actionParam.target;
            imcCommandParam.source = _owner;
            imcCommandParam.requestResponse = IMC_RESPONSE_NOT_REQUIRED;
            imcCommandParam.requestInterrupt = IMC_INTERRUPT_REQUIRED;
            imcCommandParam.param = actionInfo->actionParam.actionParam.cmdParam.param;
            imcCommandParam.paramLength = actionInfo->actionParam.actionParam.cmdParam.paramLen;

            result = IMC_SendCommand (_imc, &imcCommandParam, &responseID);
            if (result != ADEC_ERR_NONE)
            {
                error ("IMC_SendCommand fail\n");
            }

        }
        else if (actionInfo->actionParam.actionType == IMC_ACTION_GET_CALLBACK)
        {
            if (actionInfo->actionParam.actionParam.notiParam.level ==
                actionInfo->actionParam.actionParam.notiParam.levelCnt)
            {
                _IMC_Notification (_imc, _owner,
                    actionInfo->actionParam.target, _imcEventParameter, actionInfo->actionID);
            }
            actionInfo->actionParam.actionParam.notiParam.levelCnt--;
            if (actionInfo->actionParam.actionParam.notiParam.levelCnt == 0)
            {
                actionInfo->actionParam.actionParam.notiParam.levelCnt =
                    actionInfo->actionParam.actionParam.notiParam.level;
            }
        }
        else
        {
            error ("Unknown action type - %d\n", actionInfo->actionParam.actionType);
            //TODO : Modified bellow
            while (1);
            continue;
        }

        // 한번만 수행하도록 설정된 액션 삭제
        if (actionInfo->actionParam.repeatType == IMC_ACTION_ONCE)
        {
            if (actionInfo->actionParam.actionType == IMC_ACTION_EXCUTE_CMD &&
                actionInfo->actionParam.actionParam.cmdParam.param != NULL)
            {
                ADEC_FREE (NULL, actionInfo->actionParam.actionParam.cmdParam.param);
            }
            eventInfo->actionCount--;

            if (eventInfo->actionCount > i)
            {
                ADEC_MEMCPY (NULL,
                    &(eventInfo->imcActionArray[i]),
                    &(eventInfo->imcActionArray[i + 1]),
                    sizeof (ImcActionInfo) * (eventInfo->actionCount - i));
            }

            /*for(j = i ; j < eventInfo->actionCount ; j++)
               {
               ADEC_MEMCPY(NULL,
               &eventInfo->imcActionArray[j],
               &eventInfo->imcActionArray[j+1],
               sizeof(ImcActionInfo));
               } */
            i--;
        }
    }
    if (eventInfo->actionCount == 0)
    {
        result = RBTree_Delete (imc->imcEventTree, eventID);
    }

    return result;
}

static struct named_event *add_named_event (ImcInfo * imc, int event_id, int once,
    const char *name, unsigned int target_on, unsigned int processor_from,
    int (*callback_func) (void *arg, void *param, unsigned int param_size), void *callback_arg)
{
    struct named_event *e;

    info ("add \"%s\" on %x. id %x from %d, %sonce\n", name, target_on,
        event_id, processor_from, once ? "" : "not ");

    e = ADEC_CALLOC (NULL, sizeof (*e), void);
    if (!e)
    {
        error ("no mem\n");
        return NULL;
    }

    e->event_id = event_id;
    e->processor_from = processor_from;
    e->target_on = target_on;
    strncpy (e->event_name, name, sizeof (e->event_name));
    e->event_name[sizeof (e->event_name) - 1] = 0;
    e->callback_func = callback_func;
    e->callback_arg = callback_arg;

    link_add (&imc->event_list, &e->list);

    return e;
}

/* returns registered event_id on success.
 * returns <0 on failure */
int IMC_RegisterNamedEvent (ImcInfo * imc, const char *name, unsigned int target, int once,
    int (*callback_func) (void *arg, void *param, unsigned int param_size), void *callback_arg)
{
    struct named_event *e;
    int event_id;

    aud_mutex_lock (&imc->lock);

    event_id = imc->last_event_id + 1;
    if (event_id < 0)
        event_id = 1;
    imc->last_event_id = event_id;

    e = add_named_event (imc, event_id, once, name, target, 0, callback_func, callback_arg);
    if (!e)
    {
        aud_mutex_unlock (&imc->lock);
        return -1;
    }

    if (AUD_MODID_PROC (target) != imc->core)
    {
        IpcHeader ipc_header = { };

        ipc_header.senderInfo.sender = imc->core;
        ipc_header.targetInfo.action = IMC_ACTION_NEVENT_ADD;
        ipc_header.targetInfo.target = target;
        if (once)
            ipc_header.targetInfo.optionFlag |= 1;
        ipc_header.extField = event_id;
        ipc_header.paramLength = sizeof (e->event_name);

        /* not in my processor. send IPC to the processor */
        aimc_ipc_send (imc, AUD_MODID_PROC (target), &ipc_header, e->event_name);
    }

    aud_mutex_unlock (&imc->lock);
    return event_id;
}

static int process_named_event_register (ImcInfo * imc, IpcHeader * header)
{
    aud_mutex_lock (&imc->lock);

    add_named_event (imc,
        (int) header->extField,
        (int) ! !(header->targetInfo.optionFlag & 1),
        (void *) header->param, header->targetInfo.target, header->senderInfo.sender, NULL, NULL);

    aud_mutex_unlock (&imc->lock);

    return 0;
}

void IMC_UnregisterNamedEvent (ImcInfo * imc, int event_id)
{
    struct named_event *e, *selected;

    aud_mutex_lock (&imc->lock);
    selected = NULL;
    for_each_link_entry (e, &imc->event_list, list)
    {
        if (e->event_id == event_id)
        {
            selected = e;
            break;
        }
    }

    if (!selected)
    {
        error ("unknown event_id. %x\n", event_id);
        aud_mutex_unlock (&imc->lock);
        return;
    }

    info ("unregister event \"%s\" on %x.\n", selected->event_name, selected->target_on);

    if (AUD_MODID_PROC (selected->target_on) != imc->core)
    {
        IpcHeader ipc_header = { };

        ipc_header.senderInfo.sender = imc->core;
        ipc_header.targetInfo.action = IMC_ACTION_NEVENT_DEL;
        ipc_header.targetInfo.target = selected->target_on;
        ipc_header.extField = event_id;

        /* not in my processor. send IPC to the processor */
        aimc_ipc_send (imc, AUD_MODID_PROC (selected->target_on), &ipc_header, NULL);
    }

    link_del (&selected->list);
    ADEC_FREE (NULL, selected);
    aud_mutex_unlock (&imc->lock);
    return;
}

/* returns
 * 0 : no named event registered
 * 1 : an event has been unregistered.
 */
static int UnregisterNamedEvent_onUID (struct _ImcInfo *imc, unsigned int uid)
{
    struct named_event *e, *selected;

    selected = NULL;
    for_each_link_entry (e, &imc->event_list, list)
    {
        if (e->target_on == uid)
        {
            selected = e;
            break;
        }
    }

    if (!selected)
    {
        info ("no named event on uid. %x\n", uid);
        return 0;
    }

    info ("unregister event \"%s\" on %x.\n", selected->event_name, selected->target_on);

    link_del (&selected->list);
    ADEC_FREE (NULL, selected);
    return 1;
}

void IMC_UnregisterNamedEvent_onUID (struct _ImcInfo *imc, unsigned int uid)
{
    aud_mutex_lock (&imc->lock);
    while (UnregisterNamedEvent_onUID (imc, uid) > 0);
    aud_mutex_unlock (&imc->lock);
}

static int process_named_event_unregister (ImcInfo * imc, IpcHeader * header)
{
    int event_id = header->extField;
    unsigned int processor_from = header->senderInfo.sender;
    struct named_event *e, *selected;

    aud_mutex_lock (&imc->lock);
    selected = NULL;
    for_each_link_entry (e, &imc->event_list, list)
    {
        if (e->event_id == event_id && e->processor_from == processor_from)
        {
            selected = e;
            break;
        }
    }

    if (!selected)
    {
        error ("unknown event id. %x from %d\n", event_id, processor_from);
        aud_mutex_unlock (&imc->lock);
        return -1;
    }

    link_del (&selected->list);
    ADEC_FREE (NULL, selected);
    aud_mutex_unlock (&imc->lock);

    return 0;
}

int IMC_RaiseNamedEvent (ImcInfo * imc, unsigned int event_source, const char *event_name,
    void *param, unsigned int param_size)
{
    struct named_event *e, *selected;
    struct link *tmp;

    aud_mutex_lock (&imc->lock);
    debug ("raise event %s on %x\n", event_name, event_source);
    selected = NULL;
    for_each_link_entry_safe (e, &imc->event_list, list, tmp)
    {
        if (e->target_on == event_source && !strcmp (e->event_name, event_name))
        {
            selected = e;

            if (!selected->processor_from)
            {
                info ("call event callback function %p, event \"%s\" on %x\n",
                    selected->callback_func, event_name, event_source);
                selected->callback_func (selected->callback_arg, param, param_size);
            }
            else
            {
                IpcHeader ipc_header = { };

                info ("send IPC for event \"%s\" on %x to %d\n", event_name, event_source,
                    selected->processor_from);

                ipc_header.senderInfo.sender = event_source;
                ipc_header.targetInfo.action = IMC_ACTION_NEVENT_HANDLE;
                ipc_header.targetInfo.target = AUD_MODID_UID (selected->processor_from, 0, 0);
                ipc_header.extField = selected->event_id;
                ipc_header.paramLength = param_size;

                /* not in my processor. send IPC to the processor */
                aimc_ipc_send (imc, selected->processor_from, &ipc_header, param);
            }

            if (selected->once)
            {
                link_del (&selected->list);
                ADEC_FREE (NULL, selected);
            }
        }
    }

    aud_mutex_unlock (&imc->lock);

    return 0;
}

static int process_named_event_handle (ImcInfo * imc, IpcHeader * ipc_header)
{
    struct named_event *e, *selected;
    unsigned int event_source = ipc_header->senderInfo.sender;
    int event_id = ipc_header->extField;

    aud_mutex_lock (&imc->lock);
    selected = NULL;
    for_each_link_entry (e, &imc->event_list, list)
    {
        if (e->target_on == event_source && e->event_id == event_id)
        {
            selected = e;
            break;
        }
    }

    if (!selected)
    {
        error ("unknown event id %x from %x\n", event_id, event_source);
        aud_mutex_unlock (&imc->lock);
        return 0;
    }

    info ("call event callback function %p, event \"%s\" on %x\n",
        selected->callback_func, selected->event_name, event_source);
    selected->callback_func (selected->callback_arg,
        (void *) ipc_header->param, (unsigned int) ipc_header->paramLength);

    if (selected->once)
    {
        link_del (&selected->list);
        ADEC_FREE (NULL, selected);
    }
    aud_mutex_unlock (&imc->lock);

    return 0;
}

static ADEC_RESULT process_command (ImcInfo * imc, IpcHeader * ipcHeader)
{
    ImcSenderInfo senderInfo;
    ADEC_RESULT result;
    unsigned int paramLength = ipcHeader->paramLength;

    senderInfo.id = ipcHeader->senderInfo.identifier;
    senderInfo.module = ipcHeader->senderInfo.sender;
    senderInfo.requesetReponse =
        (IMC_RESPONSE_TYPE) IMC_GET_OPT_RSP (ipcHeader->targetInfo.optionFlag);
    senderInfo.core = ModuleList_FindModule (senderInfo.module);

    TRACE_CMD (imc->imcTracer,
        ipcHeader->targetInfo.target,
        ipcHeader->cmd, &senderInfo, paramLength, ipcHeader->param, ipcHeader);

    result = _IMC_ProcessImc (imc,
        ipcHeader->targetInfo.target, ipcHeader->cmd, ipcHeader->param, paramLength, &senderInfo);
    if (result == ADEC_ERR_NEED_MORE_PROCESS)
    {
        if (IMC_ModuleTriggerFunc)
            IMC_ModuleTriggerFunc (ipcHeader->targetInfo.target);
    }

    // schedule module when it starts
    else if (ipcHeader->cmd == ADEC_CMD_START || ipcHeader->cmd == MSMIX_CMD_SET_CONFIG)
    {
        if (IMC_ModuleTriggerFunc)
            IMC_ModuleTriggerFunc (ipcHeader->targetInfo.target);
    }

    return result;
}

static ADEC_RESULT process_response (ImcInfo * imc, IpcHeader * ipcHeader)
{
    ImcResponseInfo response;
    ADEC_RESULT result;

    TRACE_RESPONSE (imc->imcTracer,
        ipcHeader->senderInfo.identifier, ipcHeader->targetInfo.optionFlag, ipcHeader->paramLength,
        ipcHeader->param, ipcHeader);

    result = _IMC_FindAndClearResponse (imc, ipcHeader->senderInfo.identifier, &response);

    if (result != ADEC_ERR_NONE)
    {
        // Skip current response
        error ("Fail to find response (%d)\n", result);
        return result;
    }

    if (response.responseFunc != NULL)
    {
        response.responseFunc (ipcHeader->targetInfo.optionFlag,
            ipcHeader->param, ipcHeader->paramLength, response.responseParam);
    }

    return ADEC_ERR_NONE;
}

static ADEC_RESULT process_notification (ImcInfo * imc, IpcHeader * ipcHeader)
{
    unsigned int actionID;
    ImcNotiInfo notiInfo;
    ADEC_RESULT result;

    actionID = ipcHeader->senderInfo.identifier;
    TRACE_NOTI (imc->imcTracer, actionID, ipcHeader->paramLength, ipcHeader->param, ipcHeader);

    result = _IMC_FindAndClearNotification (imc, actionID, &notiInfo);
    if (result == ADEC_ERR_NOT_FOUND)
    {
        error ("Fail to find notification (%d)\n", result);
        return result;
    }

    if (notiInfo.notiFunc)
    {
        trace ("call noti %ps\n", notiInfo.notiFunc);
        notiInfo.notiFunc (ipcHeader->param, ipcHeader->paramLength, notiInfo.notiParam);
    }
    else
        error ("null noti function\n");

    return ADEC_ERR_NONE;
}

static ADEC_RESULT process_register (ImcInfo * imc, IpcHeader * ipcHeader)
{
    void *RBInfo;
    ImcEventInfo *eventInfo;
    ADEC_RESULT result;

    ImcActionParameter actionParam;
    unsigned int actionID;
    unsigned int eventID;
    unsigned int option;

    actionID = ipcHeader->senderInfo.identifier;
    eventID = ipcHeader->extField;
    option = ipcHeader->targetInfo.optionFlag;
    actionParam.actionType = (IMC_ACTION_TYPE) IMC_GET_OPT_ACT (option);
    actionParam.repeatType = (IMC_ACTION_REPEAT_TYPE) IMC_GET_OPT_RPT (option);
    actionParam.target = ipcHeader->senderInfo.sender;

    if (actionParam.actionType == IMC_ACTION_EXCUTE_CMD)
    {
        actionParam.actionParam.cmdParam.cmd = (int) (ipcHeader->cmd);
        actionParam.actionParam.cmdParam.paramLen = (int) (ipcHeader->paramLength);
        actionParam.actionParam.cmdParam.param = ipcHeader->param;
    }
    else
    {
        actionParam.actionParam.notiParam.level = ipcHeader->targetInfo.target;
    }

    TRACE_REGISTER (imc->imcTracer,
        actionParam.target,
        actionID,
        eventID,
        actionParam.actionType,
        actionParam.repeatType, ipcHeader->cmd, ipcHeader->paramLength, &ipcHeader[1], ipcHeader);

    result = RBTree_Search (imc->imcEventTree, eventID, &RBInfo);
    if (result == ADEC_ERR_NOT_FOUND)
    {
        RBInfo = ADEC_MALLOC (NULL, sizeof (ImcEventInfo), ImcEventInfo);
        if (RBInfo == NULL)
        {
            return ADEC_ERR_NOT_ENOUGH_MEM;
        }

        ADEC_MEMSET (NULL, RBInfo, 0, sizeof (ImcEventInfo));
        result = RBTree_CreateNode (imc->imcEventTree, eventID, RBInfo);

        if (result != ADEC_ERR_NONE)
        {
            error ("Fail to insert event(0x%x) to tree with err %d\n", eventID, result);
            ADEC_FREE (NULL, RBInfo);
            return result;
        }
    }
    eventInfo = (ImcEventInfo *) RBInfo;

    result = _IMC_InsertActionToList (eventInfo, &actionParam, actionID);

    debug ("Receive Register_Notification(%s) : eventID(%x), actionID(%x) \n",
        IMC_PLATFORM_NAME, eventID, actionID);

    return ADEC_ERR_NONE;
}

static ADEC_RESULT process_cancel (ImcInfo * imc, IpcHeader * ipcHeader)
{
    void *RBInfo;
    ADEC_RESULT result;
    ImcEventInfo *eventInfo;

    unsigned int eventID;
    unsigned int actionID;

    eventID = ipcHeader->extField;
    actionID = ipcHeader->senderInfo.identifier;

    TRACE_CANCEL (imc->imcTracer, eventID, actionID, ipcHeader);
    result = RBTree_Search (imc->imcEventTree, eventID, &RBInfo);

    if (result == ADEC_ERR_NOT_FOUND)
    {
        return ADEC_ERR_NOT_FOUND;
    }

    ADEC_ASSERT (result == ADEC_ERR_NONE, return result;
        );

    eventInfo = (ImcEventInfo *) RBInfo;
    result = _IMC_DeleteActionFromList (eventInfo, actionID);
    if (result == ADEC_ERR_RANGE || eventInfo->actionCount == 0)
    {
        result = RBTree_Delete (imc->imcEventTree, eventID);
    }

    debug ("Receive Cancel_Notification(%s) : eventID(%x), actionID(%x) \n",
        IMC_PLATFORM_NAME, eventID, actionID);

    return ADEC_ERR_NONE;
}

ADEC_RESULT IMC_ProcessHeader (ImcInfo * imc, IpcHeader * header)
{
    ADEC_RESULT ret;

    trace ("cmd %x, target %x, source %x\n",
        header->cmd, header->targetInfo.target, header->senderInfo.sender);
    if (header->targetInfo.action == IMC_ACTION_COMMAND)
    {
        trace ("command\n");
        ret = process_command (imc, header);
    }
    else if (header->targetInfo.action == IMC_ACTION_RESPONSE)
    {
        trace ("response\n");
        ret = process_response (imc, header);
    }
    else if (header->targetInfo.action == IMC_ACTION_NOTIFICATION)
    {
        trace ("notification\n");
        ret = process_notification (imc, header);
    }
    else if (header->targetInfo.action == IMC_ACTION_REGISTER)
    {
        trace ("register\n");
        ret = process_register (imc, header);
    }
    else if (header->targetInfo.action == IMC_ACTION_CANCEL)
    {
        trace ("cancel\n");
        ret = process_cancel (imc, header);
    }
    else if (header->targetInfo.action == IMC_ACTION_NEVENT_ADD)
    {
        trace ("named event register\n");
        ret = process_named_event_register (imc, header);
        ret = -ret;
    }
    else if (header->targetInfo.action == IMC_ACTION_NEVENT_DEL)
    {
        trace ("named event unregister\n");
        ret = process_named_event_unregister (imc, header);
        ret = -ret;
    }
    else if (header->targetInfo.action == IMC_ACTION_NEVENT_HANDLE)
    {
        trace ("named event handle\n");
        ret = process_named_event_handle (imc, header);
        ret = -ret;
    }
    else
    {
        error ("unknown IPC command. %x\n", header->targetInfo.action);
        ret = ADEC_ERR_NOT_SUPPORT;
    }

    return ret;
}

ADEC_RESULT IMC_SetLocalImc (void *_imc)
{
    LOCAL_IMC = _imc;

    return ADEC_ERR_NONE;
}

struct _ImcInfo *IMC_GetLocalImc (int _create_not_exist)
{
    if (LOCAL_IMC == NULL && _create_not_exist != 0)
    {
        IMC_Create (&LOCAL_IMC, ModuleList_GetPlatform ());
    }

    return LOCAL_IMC;
}

void IMC_SetImcTracer (void *_imc, void *_tracer)
{
    ImcInfo *imc = (ImcInfo *) _imc;
    if (_imc == NULL)
    {
        return;
    }
    imc->imcTracer = _tracer;
}

int IMC_GetIPCUnreadCounter (void *_imc)
{
    ImcInfo *imc = (ImcInfo *) _imc;
    if (_imc == NULL)
    {
        return 0;
    }
    return imc->unreadCounter;
}

const char *IMC_CommandToString (int cmd)
{
    struct
    {
        unsigned int cmd;
        const char *name;
    }
    cmd_table[] =
    {
#define define_command_name(c) {c, #c}
        /* *INDENT-OFF* */
        define_command_name (ADEC_CMD_INIT),
        define_command_name (ADEC_CMD_START),
        define_command_name (ADEC_CMD_STOP),
        define_command_name (ADEC_CMD_FLUSH),
        define_command_name (ADEC_CMD_GET_DECINFO),
        define_command_name (ADEC_CMD_SET_OUTMODE),
        define_command_name (ADEC_CMD_SET_DEBUGCNT),
        define_command_name (ADEC_CMD_MODULE_STATUS),
        define_command_name (ADEC_CMD_SET_DEBUGTIME),
        define_command_name (ADEC_CMD_RESET_PROCESSING_CNT),
        define_command_name (ADEC_CMD_REPORT_PROCESSING_CNT),
        define_command_name (ADEC_CMD_SET_BYPASS),
        define_command_name (ADEC_CMD_SHOW_METADATA),
        define_command_name (ADEC_CMD_CONNECT_METADATA),
        define_command_name (ADEC_CMD_DISCONNECT_METADATA),
        define_command_name (ADEC_CMD_GET_PROP),
        define_command_name (ADEC_CMD_SET_PROP),
        define_command_name (ADEC_CMD_ASYNC_EVENT),
        define_command_name (ADEC_CMD_SYNC),
        define_command_name (ADEC_CMD_SET_INDEX),
        define_command_name (ADEC_CMD_SET_PROP_SINGLE),
        define_command_name (ADEC_CMD_SET_BASETIME),
        /* *INDENT-ON* */
    };

    struct
    {
        unsigned int module;
        const char *name;
    }
    module_table[] =
    {
#define define_module_name(c) {c, #c}
        /* *INDENT-OFF* */
        define_module_name (CMD_PCMDEC),
        define_module_name (CMD_DDC),
        define_module_name (CMD_DDT),
        define_module_name (CMD_DRA),
        define_module_name (CMD_MP3),
        define_module_name (CMD_WMA),
        define_module_name (CMD_DTS),
        define_module_name (CMD_DTS_M6),
        define_module_name (CMD_OGG),
        define_module_name (CMD_AMRWB),
        define_module_name (CMD_AMRNB),
        define_module_name (CMD_RA8),
        define_module_name (CMD_FLAC),
        define_module_name (CMD_AACENC),
        define_module_name (CMD_AC3ENC),
        define_module_name (CMD_DTSENC),
        define_module_name (CMD_MP3ENC),
        define_module_name (CMD_MPEGH),
        define_module_name (CMD_AC4),
        define_module_name (CMD_MAT),
        define_module_name (CMD_AACELD),
        define_module_name (CMD_SIF),
        define_module_name (CMD_AAD),
        define_module_name (CMD_ADC),
        define_module_name (CMD_HDMI),
        define_module_name (CMD_I2S),
        define_module_name (CMD_TP),
        define_module_name (CMD_REFORM),
        define_module_name (CMD_BYPASS),
        define_module_name (CMD_PCMCVT),
        define_module_name (CMD_SOLA),
        define_module_name (CMD_LIPSYNC),
        define_module_name (CMD_INPUT_CTRL),
        define_module_name (CMD_MIXER),
        define_module_name (CMD_DAP),
        define_module_name (CMD_SE),
        define_module_name (CMD_OUT_CTRL),
        define_module_name (CMD_ES_OUT_CTRL),
        define_module_name (CMD_PCMOUT),
        define_module_name (CMD_SPDIF_OUT),
        define_module_name (CMD_CTRL_SRC),
        define_module_name (CMD_DTO_CTRL),
        define_module_name (CMD_RTS),
        define_module_name (CMD_TIMER),
        define_module_name (CMD_DEBUG),
        define_module_name (CMD_ARC_OUT),
        define_module_name (CMD_MSMIXER),
        define_module_name (CMD_DDPENC),
        define_module_name (CMD_MSSRC),
        define_module_name (CMD_PCMREN),
        define_module_name (CMD_DTSVIRTUALX),
        define_module_name (CMD_GAIN),
        define_module_name (CMD_OPUS),
        define_module_name (CMD_MANAGER),
        define_module_name (CMD_WIN_SINGEN),
        define_module_name (CMD_WIN_PCMOUT),
        define_module_name (CMD_WIN_FILEDUMP),
        /* *INDENT-ON* */
    };
    int i;
    int module_id;

    for (i = 0; i < sizeof (cmd_table) / sizeof (cmd_table[0]); i++)
    {
        if (cmd == cmd_table[i].cmd)
            return cmd_table[i].name;
    }

    module_id = (cmd >> 24) & 0xFF;
    for (i = 0; i < sizeof (module_table) / sizeof (module_table[0]); i++)
    {
        if (module_id == module_table[i].module)
            return module_table[i].name;
    }

    return "UNKNOWN";
}

#if (ADEC_OPT_CODE == CODE_KERNEL)
EXPORT_SYMBOL (IMC_RegisterCmdProcessor);
EXPORT_SYMBOL (IMC_Response);
EXPORT_SYMBOL (IMC_SendCommand);
EXPORT_SYMBOL (IMC_SetLocalImc);
EXPORT_SYMBOL (IMC_GetLocalImc);
EXPORT_SYMBOL (IMC_RaiseEvent);
#endif

/** @} */
