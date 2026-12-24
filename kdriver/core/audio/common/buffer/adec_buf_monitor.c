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
#include "adec_common_buf.h"
#include "adec_buf_dbg.h"
#include "adec_buf_helper.h"
#include "adec_buf_monitor.h"
#include "adec_buf_evt.h"
#include "imc/adec_imc.h"
#include "module/adec_module_list.h"
#include "module/adec_module_list.h"
#include "module/adec_module.h"
#include "common/adec_log.h"
#include "common/adec_common.h"

#include "common/log.h"

logm_define (buf_mon, log_level_noti);

#define trace(fmt,args...)      logm_trace(buf_mon,fmt,##args)
#define debug(fmt,args...)      logm_debug(buf_mon,fmt,##args)
#define info(fmt,args...)       logm_info(buf_mon,fmt,##args)
#define noti(fmt,args...)       logm_noti(buf_mon,fmt,##args)
#define error(fmt,args...)      logm_error(buf_mon,fmt,##args)

#ifdef _XTENSA
#define message(fmt,args...)    IPC_WriteDebug((void*)gDebugPrintRemoteDbgIpc,1,0,IPC_DEBUG_ERROR,fmt,##args)
#else
#define message(fmt,args...)    noti(fmt,##args)
#endif

#undef USE_SIMPLE_ALGORITHM
//#define USE_SIMPLE_ALGORITHM

#define MAX_BUF_RPT_CNT         20
#define MAX_BUF_LIST            60
#define MAX_ATTACHED_MODULE_CNT 20
#define MAX_IN_PORT_CNT         10
#define MAX_OUT_PORT_CNT        4
#define MAX_IN_PORT_CNT         10
#define MAX_OUT_PORT_CNT        4
#define MAX_REPORT_STR          256
#define MAX_BUF_NAME_LEN        12
#define SKIP_BUF_IS_NOT_CONNECTED

/**
 * Buffer Monitor에서 Monitoring할 Monitoring Buffer의 기본 정보를 정의한 구조체.
 */
typedef struct _BufMonitorBuf
{
    ADEC_BUF_T *buf;            ///< Buffer Pointer
    char buf_name[MAX_BUF_NAME_LEN];    ///< Buffer Name
    int port;                   ///< Buffer가 연결된 Port
} BufMonitorBuf;

/**
 * Buffer Monitor에서 Monitoring할 Monitoring Buffer의 기본 정보를 정의한 구조체.
 */
typedef struct _BufMonitorModule
{
    ADEC_MODULE_ID mod_id;      ///< Module ID
    int port;                   ///< Buffer가 연결된 Port
} BufMonitorModule;

/**
 * Buffer Monitor 정보를 저장하기 위한 Buffer Monitor 단위 Node 정보를 정의한 구조체.
 */
typedef struct _BufMonitorNode
{
    BufMonitorBuf input_buf[MAX_IN_PORT_CNT];   ///< Input Buffer Array
    BufMonitorBuf output_buf[MAX_OUT_PORT_CNT]; ///< Output Buffer Array
    const char *module_name;    ///< Module Name
    ADEC_MODULE_ID module;      ///< Module ID
    int num_of_buf;             ///< Node에 등록된 전체 Buffer 수
    int num_of_input;           ///< Node에 등록된 Input Buffer 수
    int num_of_output;          ///< Node에 등록된 Output Buffer 수
} BufMonitorNode;

/**
 * Buffer Monitor 정보를 저장하기 위한 Buffer Monitor 단위 Node 정보를 정의한 구조체.
 */
typedef struct _BufMonitorIndex
{
    ADEC_BUF_T *buf;
    ADEC_BUF_TYPE_T buf_type;
    unsigned int base_addr;
    int location;
    BufMonitorModule modules[MAX_ATTACHED_MODULE_CNT];
    int num_of_mod;

#ifndef USE_SIMPLE_ALGORITHM
    struct _BufMonitorIndex *parent;
    struct _BufMonitorIndex *left;
    struct _BufMonitorIndex *right;
    struct _BufMonitorIndex *sibling_next;
    struct _BufMonitorIndex *sibling_prev;
#endif
    struct _BufMonitorIndex *next;
    struct _BufMonitorIndex *prev;
} BufMonitorIndex;

static BufMonitorNode gBufMonitorNodes[MAX_BUF_LIST];
static unsigned int gBufMonitorCount = 0;
static BufMonitorIndex *gpBufIndexTreeHead;
static BufMonitorIndex *gpBufIndexListHead;

static ADEC_MUTEX_DECLARE (gBufMonitorMutex);

ADEC_RESULT BufMonitor_Init (void)
{
    return ADEC_ERR_NONE;
}

ADEC_RESULT BufMonitor_Finalize (void)
{
    // FIXME: remove monitor nodes???

    return ADEC_ERR_NONE;
}

static ADEC_INLINE BufMonitorNode *_BufMonitor_FindTargetNode (ADEC_MODULE_ID _module_id,
    unsigned int *_target_index)
{
    BufMonitorNode *target_node = NULL;
    int i;

    for (i = 0; i < gBufMonitorCount; i++)
    {
        if (gBufMonitorNodes[i].module == _module_id)
        {
            target_node = &gBufMonitorNodes[i];
            if (_target_index != NULL)
            {
                *_target_index = i;
            }
        }
    }
    return target_node;
}

static ADEC_INLINE BufMonitorIndex *_BufMonitor_FindTargetIdxByInstance (ADEC_BUF_T * buf,
    BufMonitorIndex * _start)
{
    BufMonitorIndex *index = (_start) ? _start->next : gpBufIndexListHead;

    while (index)
    {
        if (index->buf == buf)
            return index;

        index = index->next;
    }

    return NULL;
}

static ADEC_INLINE BufMonitorIndex *_BufMonitor_FindTargetIdxByBase (unsigned int _base_addr,
    BufMonitorIndex * _start)
{
#ifndef USE_SIMPLE_ALGORITHM
    BufMonitorIndex *index = (_start) ? _start : gpBufIndexTreeHead;

    while (index)
    {
        if (index->base_addr == _base_addr)
        {
            if (_start == NULL)
                return index;
            else
                return index->sibling_next;
        }
        else if (index->base_addr > _base_addr)
        {
            index = index->left;
        }
        else if (index->base_addr < _base_addr)
        {
            index = index->right;
        }
    }
#else
    BufMonitorIndex *index = (_start) ? _start->next : gpBufIndexListHead;

    while (index)
    {
        if (index->base_addr == _base_addr)
            return index;

        index = index->next;
    }
#endif

    return NULL;
}

static ADEC_RESULT _BufMonitor_AddBufferIdxToTree (BufMonitorIndex * item)
{
#ifndef USE_SIMPLE_ALGORITHM
    BufMonitorIndex *search_index = gpBufIndexTreeHead;

    if (gpBufIndexTreeHead == NULL)
    {
        gpBufIndexTreeHead = item;
    }
    else
    {
        while (search_index)
        {
            if (search_index->base_addr == item->base_addr)
            {
                item->sibling_next = search_index->sibling_next;
                if (search_index->sibling_next)
                    search_index->sibling_next->sibling_prev = item;
                item->sibling_prev = search_index;
                search_index->sibling_next = item;
                break;
            }
            else if (search_index->base_addr > item->base_addr)
            {
                if (search_index->left == NULL)
                {
                    search_index->left = item;
                    item->parent = search_index;
                    break;
                }
                else
                {
                    search_index = search_index->left;
                }
            }
            else if (search_index->base_addr < item->base_addr)
            {
                if (search_index->right == NULL)
                {
                    search_index->right = item;
                    item->parent = search_index;
                    break;
                }
                else
                {
                    search_index = search_index->right;
                }
            }
        }
    }

    // TODO: balance tree
#endif

    return ADEC_ERR_NONE;
}

static ADEC_RESULT _BufMonitor_AddBufferIdxToList (BufMonitorIndex * item)
{
    item->next = gpBufIndexListHead;
    if (item->next)
        item->next->prev = item;

    gpBufIndexListHead = item;

    return ADEC_ERR_NONE;
}

#ifndef USE_SIMPLE_ALGORITHM
static BufMonitorIndex *_BufMonitor_FindMinFromBufferIdxTree (BufMonitorIndex * item)
{
    if (item->left == NULL)
        return item;
    else
        return _BufMonitor_FindMinFromBufferIdxTree (item->left);
}

static BufMonitorIndex *_BufMonitor_RemoveBufferIdxTree (BufMonitorIndex * item)
{
    BufMonitorIndex *min_index, *parent, *left, *right, *next, *prev;

    if (item->left && item->right)
    {
        min_index = _BufMonitor_FindMinFromBufferIdxTree (item->right);
        parent = item->parent;
        left = item->left;
        right = item->right;
        next = item->next;
        prev = item->prev;
        ADEC_MEMCPY (NULL, item, min_index, sizeof (BufMonitorIndex));
        item->parent = parent;
        item->left = left;
        item->right = right;
        item->next = next;
        item->prev = prev;
        if (item->sibling_next)
            item->sibling_next->sibling_prev = item;
        return _BufMonitor_RemoveBufferIdxTree (min_index);
    }
    else if (item == gpBufIndexTreeHead)
    {
        gpBufIndexTreeHead = (item->left) ? item->left : item->right;
        if (gpBufIndexTreeHead)
            gpBufIndexTreeHead->parent = NULL;
        return item;
    }
    else if (item->parent)
    {
        if (item->parent->left == item)
        {
            item->parent->left = (item->left) ? item->left : item->right;
            if (item->parent->left)
                item->parent->left->parent = item->parent;
            return item;
        }
        else if (item->parent->right == item)
        {
            item->parent->right = (item->left) ? item->left : item->right;
            if (item->parent->right)
                item->parent->right->parent = item->parent;
            return item;
        }
        else
        {
            _ADEC_BUF_ASSERT (0, NULL, NULL, NULL, "Wrong tree algorithm\n");
        }
    }
    else
    {
        _ADEC_BUF_ASSERT (0, NULL, NULL, NULL, "Wrong tree algorithm\n");
    }
}
#endif

static BufMonitorIndex *_BufMonitor_RemoveBufferIdxFromTree (BufMonitorIndex * item)
{
#ifndef USE_SIMPLE_ALGORITHM
    if (item->sibling_prev)
    {
        item->sibling_prev->sibling_next = item->sibling_next;
        if (item->sibling_next)
            item->sibling_next->sibling_prev = item->sibling_prev;

        return item;
    }
    else if (item->sibling_next)
    {
        if (item->parent == NULL)
            gpBufIndexTreeHead = item->sibling_next;
        item->sibling_next->parent = item->parent;
        item->sibling_next->left = item->left;
        item->sibling_next->right = item->right;
        item->sibling_next->sibling_prev = NULL;
        if (item->left)
            item->left->parent = item->sibling_next;
        if (item->right)
            item->right->parent = item->sibling_next;
        if (item->parent)
        {
            if (item->parent->left == item)
            {
                item->parent->left = item->sibling_next;
            }
            else if (item->parent->right == item)
            {
                item->parent->right = item->sibling_next;
            }
            else
            {
                _ADEC_BUF_ASSERT (0, NULL, NULL, NULL, "Wrong tree algorithm\n");
            }
        }

        return item;
    }
    else
    {
        return _BufMonitor_RemoveBufferIdxTree (item);
    }
#else
    return item;
#endif
}

static ADEC_RESULT _BufMonitor_RemoveBufferIdxFromList (BufMonitorIndex * item)
{
    if (item->prev == NULL)
    {
        if (item->next)
            item->next->prev = NULL;
        gpBufIndexListHead = item->next;
    }
    else
    {
        item->prev->next = item->next;
        if (item->next)
            item->next->prev = item->prev;
    }

    return ADEC_ERR_NONE;
}

static ADEC_RESULT _BufMonitor_AddBufferIdxLocal (ADEC_MODULE_ID _module_id,
    int _port, ADEC_BUF_T * _buf, const char *_buf_name)
{
    BufMonitorIndex *target_index;
    BufMonitorModule *buf_mod;
    unsigned int base_addr;
    int i;

    base_addr = BufHelper_GetBaseAddress (_buf);
    if (!base_addr)
    {
        info ("Null base address (_buf_name:%s mod_id:%s, port:%d)\n",
            _buf_name, ModuleList_GetModuleName (_module_id), _port);
        return ADEC_ERR_NULL;
    }

    // Add buffer index for buffer manager
    target_index = _BufMonitor_FindTargetIdxByInstance (_buf, NULL);
    if (target_index == NULL)
    {
        target_index = ADEC_MALLOC (NULL, sizeof (*target_index), BufMonitorIndex);
        if (target_index == NULL)
        {
            LOG_BUFMOR_WARN ("Failed to malloc index!!!\n");
            return ADEC_ERR_OUT_OF_RESOURCE;
        }

        memset (target_index, 0, sizeof (*target_index));
        target_index->buf = _buf;
        target_index->buf_type = _buf->buf_type;
        target_index->base_addr = BufHelper_GetBaseAddress (_buf);
        target_index->num_of_mod = 0;
        target_index->location = ModuleList_GetPlatform ();
        buf_mod = &target_index->modules[target_index->num_of_mod++];
        buf_mod->mod_id = _module_id;
        buf_mod->port = _port;

        _BufMonitor_AddBufferIdxToTree (target_index);
        _BufMonitor_AddBufferIdxToList (target_index);

        BufEvt_Notify (_buf, BM_EVT_CREATE);
    }
    else
    {
        ADEC_BUF_ASSERT (target_index->location == ModuleList_GetPlatform (),
            NULL, NULL, ADEC_ERR_RANGE, "Target index's remote buffer\n");

        for (i = 0; i < target_index->num_of_mod; ++i)
        {
            if (target_index->modules[i].mod_id == _module_id &&
                target_index->modules[i].port == _port)
                return ADEC_ERR_NONE;
        }

        ADEC_BUF_ASSERT (target_index->num_of_mod < MAX_ATTACHED_MODULE_CNT,
            NULL, NULL, ADEC_ERR_RANGE, "Target index's number of module exeedes limit\n");

        buf_mod = &target_index->modules[target_index->num_of_mod++];
        buf_mod->mod_id = _module_id;
        buf_mod->port = _port;
    }

    return ADEC_ERR_NONE;
}

static ADEC_RESULT _BufMonitor_RemoveBufferIdxLocal (ADEC_MODULE_ID _module_id, int _port)
{
    BufMonitorIndex *target_index = gpBufIndexListHead, *remove_index;
    ADEC_BUF_T *old_buf;
    int i;

    while (target_index)
    {
        for (i = 0; i < target_index->num_of_mod; ++i)
        {
            if (target_index->modules[i].mod_id == _module_id &&
                target_index->modules[i].port == _port)
            {
                int j;

                // remove module list
                for (j = i + 1; j < target_index->num_of_mod; ++j)
                {
                    target_index->modules[j - 1].mod_id = target_index->modules[j].mod_id;
                    target_index->modules[j - 1].port = target_index->modules[j].port;
                }
                target_index->num_of_mod--;

                if (target_index->num_of_mod == 0)
                {
                    old_buf = target_index->buf;

                    trace ("try to remove buffer %p\n", old_buf);

                    remove_index = _BufMonitor_RemoveBufferIdxFromTree (target_index);
                    if (remove_index == NULL)
                    {
                        error ("Failed to find suitable removable index from tree!!!\n");
                        return ADEC_ERR_NULL;
                    }

                    _BufMonitor_RemoveBufferIdxFromList (remove_index);

                    if (!VALIDATE_REF_PORT (_port) && remove_index->buf_type != INTERNAL_BUF_TYPE)
                        BufEvt_Notify (old_buf, BM_EVT_DESTROY);

                    ADEC_FREE (NULL, remove_index);
                }

                return ADEC_ERR_NONE;
            }
        }

        target_index = target_index->next;
    }

    info ("couldn't find removable buffer from index %s:%x\n",
        ModuleList_GetModuleName (_module_id), _port);

    return ADEC_ERR_NONE;
}

static ADEC_RESULT _BufMonitor_AddBufferIdxRemote (unsigned int _base_addr, int _location)
{
    BufMonitorIndex *new_index;
    BufMonitorIndex *index, *start_index = NULL;

    // duplicate check
    while (1)
    {
        index = _BufMonitor_FindTargetIdxByBase (_base_addr, start_index);
        if (index == NULL)
            break;

        // duplicated..
        if (index->location == _location && index->buf == NULL)
            return ADEC_ERR_NONE;

        start_index = index;
    }

    // add new
    new_index = ADEC_MALLOC (NULL, sizeof (*new_index), BufMonitorIndex);
    if (new_index == NULL)
    {
        error ("Failed to malloc index!!!\n");
        return ADEC_ERR_OUT_OF_RESOURCE;
    }

    memset (new_index, 0, sizeof (*new_index));
    new_index->buf = NULL;
    new_index->base_addr = _base_addr;
    new_index->location = _location;
    new_index->num_of_mod = 0;

    _BufMonitor_AddBufferIdxToTree (new_index);
    _BufMonitor_AddBufferIdxToList (new_index);

    return ADEC_ERR_NONE;
}

static ADEC_RESULT _BufMonitor_RemoveBufferIdxRemote (unsigned int _base_addr, int _location)
{
    BufMonitorIndex *index, *start_index = NULL, *remove_index;

    while (1)
    {
        index = _BufMonitor_FindTargetIdxByBase (_base_addr, start_index);
        if (index == NULL)
            break;

        if (index->location == _location && index->buf == NULL)
        {
            remove_index = _BufMonitor_RemoveBufferIdxFromTree (index);
            ADEC_ASSERT (remove_index, return ADEC_ERR_NULL);
            _BufMonitor_RemoveBufferIdxFromList (remove_index);

            ADEC_FREE (NULL, remove_index);
            break;
        }

        start_index = index;
    }

    return ADEC_ERR_NONE;
}

static ADEC_BUF_T *_BufMonitor_RemoveBufferIndex (ADEC_MODULE_ID _module_id, int _port)
{
    ADEC_BUF_T *result = NULL;
    BufMonitorNode *target_node;
    unsigned int target_index = 0;
    int buf_index = -1;
    int end_index;
    int i;

    ADEC_ASSERT (_module_id > ADEC_MODULE_NOT_DEF && _module_id < ADEC_MODULE_MAX, return NULL);

    target_node = _BufMonitor_FindTargetNode (_module_id, &target_index);

    if (target_node == NULL)
    {
        error ("no buffer registered on %s:%x\n", ModuleList_GetModuleName (_module_id), _port);
        return NULL;
    }

    if (VALIDATE_IN_PORT (_port))
    {
        buf_index = -1;
        for (i = 0; i < target_node->num_of_input; i++)
        {
            if (target_node->input_buf[i].port == _port)
            {
                buf_index = i;
                break;
            }
        }

        if (buf_index == -1)
        {
            error ("not defined input port. %s:%x\n", ModuleList_GetModuleName (_module_id), _port);
            return NULL;
        }

        result = target_node->input_buf[buf_index].buf;

        end_index = target_node->num_of_input - 1;

        if (buf_index != end_index)
        {
            ADEC_ASSERT (buf_index < end_index, return NULL);

            target_node->input_buf[buf_index] = target_node->input_buf[end_index];
        }

        target_node->num_of_input--;
    }
    else if (VALIDATE_OUT_PORT (_port))
    {
        buf_index = -1;
        for (i = 0; i < target_node->num_of_output; i++)
        {
            if (target_node->output_buf[i].port == _port)
            {
                buf_index = i;
                break;
            }
        }

        if (buf_index == -1)
        {
            error ("not defined output port. %s:%x\n",
                ModuleList_GetModuleName (_module_id), _port);
            return NULL;
        }

        result = target_node->output_buf[buf_index].buf;

        end_index = target_node->num_of_output - 1;

        if (buf_index != end_index)
        {
            ADEC_ASSERT (buf_index < end_index, return NULL);

            target_node->output_buf[buf_index] = target_node->output_buf[end_index];
        }

        target_node->num_of_output--;
    }
    else if (VALIDATE_REF_PORT (_port))
    {
    }
    else
        error ("unknown port type. %s:%x\n", ModuleList_GetModuleName (_module_id), _port);

    target_node->num_of_buf--;

    if (target_node->num_of_buf == 0)
    {
        ADEC_ASSERT (gBufMonitorCount > 0, return NULL);
        if (target_index != gBufMonitorCount - 1)
        {
            ADEC_ASSERT (target_index < gBufMonitorCount - 1, return NULL);

            ADEC_MEMCPY (NULL,
                target_node, &gBufMonitorNodes[gBufMonitorCount - 1], sizeof (BufMonitorNode));
        }

        gBufMonitorCount--;
        info ("unregister buffer, %s:%x, index %d, reduce count. %d\n",
            ModuleList_GetModuleName (_module_id), _port, buf_index, gBufMonitorCount);
    }
    else
        info ("unregister buffer, %s:%x, index %d, num_of_buf %d\n",
            ModuleList_GetModuleName (_module_id), _port, buf_index, target_node->num_of_buf);

    if (_BufMonitor_RemoveBufferIdxLocal (_module_id, _port) != ADEC_ERR_NONE)
        return NULL;

    return result;
}

/*
 * @ 새로이 Buffer Monitoring을 수행할 Buffer를 추가(등록)하는 함수.
 * @param   _module_id [IN] : Buffer Monitoring을 수행할 Module의 ID
 * @param   _port [IN] : Buffer Monitoring을 수행할 Buffer가 등록될 Module의 Port Number
 * @param   *_buf [IN] : Buffer Monitoring이 수행될 Buffer의 포인터
 * @param   *_buf_name [IN] : Buffer Monitoring이 수행될 Buffer의 Name
 * @return  if Success ADEC_ERR_NONE, else ADEC_ERR_XXX
 * @see     ADEC_RESULT
 */
ADEC_RESULT BufMonitor_AddBuffer (ADEC_MODULE_ID _module_id,
    int _port, ADEC_BUF_T * _buf, const char *_buf_name)
{
    ADEC_RESULT result;
    int i;
    int buf_index;
    BufMonitorNode *target_node;

    ADEC_ASSERT (_module_id > ADEC_MODULE_NOT_DEF && _module_id < ADEC_MODULE_MAX,
        return ADEC_ERR_RANGE);

    if (_buf == NULL)
    {
        error ("BUG. not expected. %s:%x\n", ModuleList_GetModuleName (_module_id), _port);
        return BufMonitor_RemoveBuffer (_module_id, _port);
    }

    ADEC_MUTEX_LOCK (&gBufMonitorMutex);

    trace ("try to add buffer %p for %s:%x(0x%x)\n", _buf, _buf_name, _port, _module_id);

    target_node = _BufMonitor_FindTargetNode (_module_id, NULL);

    if (target_node == NULL)
    {
        if (gBufMonitorCount >= MAX_BUF_LIST)
        {
            error ("no more resource\n");
            result = ADEC_ERR_OUT_OF_RESOURCE;
            goto exit;
        }

        target_node = &gBufMonitorNodes[gBufMonitorCount++];

        ADEC_MEMSET (NULL, target_node, 0, sizeof (BufMonitorNode));
        target_node->module_name = ModuleList_GetModuleName (_module_id);
        target_node->module = _module_id;

        info ("buf %p, module %s:%x on node %p, add count. %d\n",
            _buf, ModuleList_GetModuleName (_module_id), _port, target_node, gBufMonitorCount);
    }
    else
        info ("buf %p, module %s:%x on node %p\n",
            _buf, ModuleList_GetModuleName (_module_id), _port, target_node);

    if (VALIDATE_IN_PORT (_port))
    {
        buf_index = target_node->num_of_input;

        if (buf_index >= MAX_IN_PORT_CNT)
        {
            error ("no more input port. %d\n", buf_index);
            result = ADEC_ERR_OUT_OF_RESOURCE;
            goto exit;
        }

        for (i = 0; i < buf_index; i++)
        {
            if (target_node->input_buf[i].port == _port)
            {
                _BufMonitor_RemoveBufferIdxLocal (_module_id, _port);
                target_node->input_buf[i].buf = _buf;
                error ("Overwrite the buffer of [%s - %d]\n", target_node->module_name, _port);
                if (_buf_name != NULL)
                {
                    strncpy (target_node->input_buf[buf_index].buf_name, _buf_name,
                        MAX_BUF_NAME_LEN - 1);
                }
                else
                {
                    target_node->input_buf[buf_index].buf_name[0] = '\0';
                }

                result = ADEC_ERR_NONE;
                goto add;
            }
        }

        target_node->input_buf[buf_index].port = _port;
        target_node->input_buf[buf_index].buf = _buf;
        if (_buf_name != NULL)
        {
            strncpy (target_node->input_buf[buf_index].buf_name, _buf_name, MAX_BUF_NAME_LEN - 1);
        }
        else
        {
            target_node->input_buf[buf_index].buf_name[0] = '\0';
        }
        target_node->num_of_input++;
    }
    else if (VALIDATE_OUT_PORT (_port))
    {
        buf_index = target_node->num_of_output;

        if (buf_index >= MAX_OUT_PORT_CNT)
        {
            error ("no more output port. %d\n", buf_index);
            result = ADEC_ERR_OUT_OF_RESOURCE;
            goto exit;
        }

        for (i = 0; i < buf_index; i++)
        {
            if (target_node->output_buf[i].port == _port)
            {
                _BufMonitor_RemoveBufferIdxLocal (_module_id, _port);
                target_node->output_buf[i].buf = _buf;
                error ("Overwrite the buffer of [%s - %d]\n", target_node->module_name, _port);
                if (_buf_name != NULL)
                {
                    strncpy (target_node->output_buf[buf_index].buf_name, _buf_name,
                        MAX_BUF_NAME_LEN - 1);
                }
                else
                {
                    target_node->output_buf[buf_index].buf_name[0] = '\0';
                }

                result = ADEC_ERR_NONE;
                goto add;
            }
        }

        target_node->output_buf[buf_index].port = _port;
        target_node->output_buf[buf_index].buf = _buf;
        if (_buf_name != NULL)
        {
            strncpy (target_node->output_buf[buf_index].buf_name, _buf_name, MAX_BUF_NAME_LEN - 1);
        }
        else
        {
            target_node->output_buf[buf_index].buf_name[0] = '\0';
        }
        target_node->num_of_output++;
    }
    else if (VALIDATE_REF_PORT (_port))
    {
        BufMonitorIndex *target_index = gpBufIndexListHead;
        int i;

        while (target_index)
        {
            for (i = 0; i < target_index->num_of_mod; ++i)
            {
                if (target_index->modules[i].mod_id == _module_id &&
                    target_index->modules[i].port == _port)
                {
                    // Remove duplicated reference buffer here
                    error ("%s:%x already have a buffer. %p\n",
                        ModuleList_GetModuleName (_module_id), _port, target_index->buf);

                    _BufMonitor_RemoveBufferIdxLocal (_module_id, _port);

                    goto _add;
                }
            }

            target_index = target_index->next;
        }
    }
    else
    {
        error ("unknown port. %x\n", _port);
        result = ADEC_ERR_UNKNOWN;
        goto exit;
    }

  _add:
    target_node->num_of_buf++;

  add:
    result = _BufMonitor_AddBufferIdxLocal (_module_id, _port, _buf, _buf_name);

  exit:
    ADEC_MUTEX_RELEASE (&gBufMonitorMutex);
    return result;
}

ADEC_RESULT BufMonitor_AddBufferRef (ADEC_MODULE_ID _module_id,
    int _port, ADEC_BUF_T * _buf, const char *_buf_name)
{
    ADEC_RESULT ret;

    trace ("buffer %p on %s:%x\n", _buf, ModuleList_GetModuleName (_module_id), _port);

    ret = BufMonitor_AddBuffer (_module_id, _port, _buf, _buf_name);
    if (ret == ADEC_ERR_NONE)
    {
        _buf->ref (_buf);
        info ("buffer %p on %s:%x, ref %d\n", _buf,
            ModuleList_GetModuleName (_module_id), _port, _buf->ref_count);
    }
    else
    {
        error ("cannot add buffer %p on %s:%d\n", _buf,
            ModuleList_GetModuleName (_module_id), _port);
    }

    return ret;
}

/*
 * @ Buffer Monitoring에 등록된 Buffer를 삭제(제거)하는 함수.
 * @param   _module_id [IN] : Buffer Monitoring을 수행중인 Module의 ID
 * @param   _port [IN] : Buffer Monitoring에서 제거할 Buffer가 등록된 Module의 Port Number
 * @return  if Success ADEC_ERR_NONE, else ADEC_ERR_XXX
 * @see     ADEC_RESULT
 */
ADEC_RESULT BufMonitor_RemoveBuffer (ADEC_MODULE_ID _module_id, int _port)
{
    ADEC_RESULT result = ADEC_ERR_NONE;
    ADEC_BUF_T *buf;

    ADEC_ASSERT (_module_id > ADEC_MODULE_NOT_DEF && _module_id < ADEC_MODULE_MAX,
        return ADEC_ERR_RANGE);

    ADEC_MUTEX_LOCK (&gBufMonitorMutex);

    trace ("try to remove buffer from 0x%x:%x\n", _module_id, _port);

    buf = _BufMonitor_RemoveBufferIndex (_module_id, _port);
    if (buf == NULL)
        result = ADEC_ERR_GENERAL;
    else
        trace ("index for buffer %p removed!!!\n", buf);

    ADEC_MUTEX_RELEASE (&gBufMonitorMutex);

    return result;
}

/*
 * @ Buffer Monitoring에 등록된 Buffer를 삭제(제거)하는 함수.
 * @param   _module_id [IN] : Buffer Monitoring을 수행중인 Module의 ID
 * @param   _port [IN] : Buffer Monitoring에서 제거할 Buffer가 등록된 Module의 Port Number
 * @return  if Success ADEC_ERR_NONE, else ADEC_ERR_XXX
 * @see     ADEC_RESULT
 */
ADEC_RESULT BufMonitor_RemoveBufferUnref (ADEC_MODULE_ID _module_id, int _port)
{
    ADEC_RESULT result = ADEC_ERR_NONE;
    ADEC_BUF_T *buf;

    ADEC_ASSERT (_module_id > ADEC_MODULE_NOT_DEF && _module_id < ADEC_MODULE_MAX,
        return ADEC_ERR_RANGE);

    ADEC_MUTEX_LOCK (&gBufMonitorMutex);

    buf = _BufMonitor_RemoveBufferIndex (_module_id, _port);
    if (buf == NULL)
    {
        error ("no buffer registered on %s:%x\n", ModuleList_GetModuleName (_module_id), _port);
        result = ADEC_ERR_GENERAL;
    }
    else
    {
        info ("unref buffer %p on %s:%x\n", buf, ModuleList_GetModuleName (_module_id), _port);
        buf->unref (buf);
        trace ("buffer %p removed!!!\n", buf);
    }

    ADEC_MUTEX_RELEASE (&gBufMonitorMutex);

    return result;
}

/*
 * @ 새로이 Buffer Monitoring을 수행할 Buffer를 추가(등록)하는 함수.
 * @param   *_buf [IN] : Buffer Monitoring이 수행될 Buffer의 포인터
 * @param   *_base_addr [IN] : Buffer Monitoring이 수행될 Buffer의 Name
 * @param   *_location [IN] : Buffer Monitoring이 수행될 Buffer의 Name
 * @return  if Success ADEC_ERR_NONE, else ADEC_ERR_XXX
 * @see     ADEC_RESULT
 */
ADEC_RESULT BufMonitor_AddBufferRemote (unsigned int _base_addr, int _location)
{
    ADEC_RESULT result;

    info ("Add remote buffer %x, %d\n", _base_addr, _location);

    ADEC_MUTEX_LOCK (&gBufMonitorMutex);

    result = _BufMonitor_AddBufferIdxRemote (_base_addr, _location);

    ADEC_MUTEX_RELEASE (&gBufMonitorMutex);

    return result;
}

/*
 * @ Buffer Monitoring을 수행할 Buffer를 삭제하는 함수.
 * @param   *_buf [IN] : Buffer Monitoring이 수행될 Buffer의 포인터
 * @param   *_location [IN] : Buffer Monitoring이 수행될 Buffer의 Name
 * @return  if Success ADEC_ERR_NONE, else ADEC_ERR_XXX
 * @see     ADEC_RESULT
 */
ADEC_RESULT BufMonitor_RemoveBufferRemote (unsigned int _base_addr, int _location)
{
    ADEC_RESULT result;

    info ("Remove remote buffer %x, %d\n", _base_addr, _location);

    ADEC_MUTEX_LOCK (&gBufMonitorMutex);

    result = _BufMonitor_RemoveBufferIdxRemote (_base_addr, _location);

    ADEC_MUTEX_RELEASE (&gBufMonitorMutex);

    return result;
}

/*
 * @ BufMonitor를 보호하기 위한 Lock 함수.
 * @return  void
 */
void BufMonitor_Lock (void)
{
    ADEC_MUTEX_LOCK (&gBufMonitorMutex);
}

/*
 * @ BufMonitor를 보호하기 위한 Lock 해제 함수.
 * @return  void
 */
void BufMonitor_Unlock (void)
{
    ADEC_MUTEX_RELEASE (&gBufMonitorMutex);
}

/*
 * @ Buffer Monitoring에 등록된 Buffer를 검색하는 함수.
 * @param   _base_addr [IN] : Buffer Monitoring에서 검색할 Base Address
 * @param   _start [IN] : 검색을 시작할 리스트 위치, NULL이면 리스트 처음부터
 * @return  if Success ADEC_ERR_NONE, else ADEC_ERR_XXX
 * @see     ADEC_RESULT
 */
ADEC_BUF_T *BufMonitor_SearchBufferByBase (unsigned int _base_addr, void **_start,
    unsigned int *_location)
{
    BufMonitorIndex *index, *start_index;

    start_index = (_start) ? ((*_start) ? (BufMonitorIndex *) (*_start) : NULL) : NULL;
    if (_start && *_start && !start_index)
        return NULL;

    index = _BufMonitor_FindTargetIdxByBase (_base_addr, start_index);

    if (_start)
        *_start = (void *) index;

    if (index == NULL)
        return NULL;

    if (_location)
        *_location = index->location;

    return index->buf;
}

/*
 * @ Buffer Monitoring에 등록된 Buffer를 검색하는 함수.
 * @param   _base_addr [IN] : Buffer Monitoring에서 검색할 Base Address
 * @param   _start [IN] : 검색을 시작할 리스트 위치, NULL이면 리스트 처음부터
 * @return  if Success ADEC_ERR_NONE, else ADEC_ERR_XXX
 * @see     ADEC_RESULT
 */
void *BufMonitor_SearchIndexByBase (unsigned int _base_addr, void **_start, int *_location)
{
    BufMonitorIndex *index, *start_index;

    start_index = (_start) ? ((*_start) ? (BufMonitorIndex *) (*_start) : NULL) : NULL;
    if (_start && *_start && !start_index)
        return NULL;

    index = _BufMonitor_FindTargetIdxByBase (_base_addr, start_index);

    if (_start)
        *_start = (void *) index;

    if (index == NULL)
        return NULL;

    if (_location)
        *_location = index->location;

    return index;
}

/*
 * @ Buffer Monitoring에 등록된 Buffer를 검색하는 함수.
 * @param   _base_addr [IN] : Buffer Monitoring에서 검색할 Base Address
 * @param   _start [IN] : 검색을 시작할 리스트 위치, NULL이면 리스트 처음부터
 * @return  if Success ADEC_ERR_NONE, else ADEC_ERR_XXX
 * @see     ADEC_RESULT
 */
ADEC_BUF_T *BufMonitor_SearchBufferByInstance (ADEC_BUF_T * _buf, void **_start,
    unsigned int *_location)
{
    BufMonitorIndex *index, *start_index;

    start_index = (_start) ? ((*_start) ? (BufMonitorIndex *) (*_start) : NULL) : NULL;
    if (_start && *_start && !start_index)
    {
        return NULL;
    }

    index = _BufMonitor_FindTargetIdxByInstance (_buf, start_index);
    if (index == NULL)
    {
        return NULL;
    }

    if (_start)
        *_start = (void *) index;

    if (_location)
        *_location = index->location;

    return index->buf;
}

/*
 * @ Buffer에 attach된 Module 갯수를 구하는 함수.
 * @param   _base_addr [IN] : Buffer Monitoring에서 검색할 Base Address
 * @param   _start [IN] : 검색을 시작할 리스트 위치, NULL이면 리스트 처음부터
 * @return  if Success ADEC_ERR_NONE, else ADEC_ERR_XXX
 * @see     ADEC_RESULT
 */
int BufMonitor_GetAttachedModuleCount (void *_idx)
{
    BufMonitorIndex *index = (BufMonitorIndex *) _idx;

    ADEC_ASSERT (_idx != NULL, return 0);

    return index->num_of_mod;
}

/*
 * @ Buffer에 attach된 Module 을 구하는 함수.
 * @param   _base_addr [IN] : Buffer Monitoring에서 검색할 Base Address
 * @param   _start [IN] : 검색을 시작할 리스트 위치, NULL이면 리스트 처음부터
 * @return  if Success ADEC_ERR_NONE, else ADEC_ERR_XXX
 * @see     ADEC_RESULT
 */
ADEC_MODULE_ID BufMonitor_GetAttachedModule (void *_idx, int _index, int *_port)
{
    BufMonitorIndex *index = (BufMonitorIndex *) _idx;

    ADEC_ASSERT (_idx != NULL, return 0);
    ADEC_ASSERT (index->num_of_mod > _index, return 0);

    if (_port)
        *_port = index->modules[_index].port;

    return index->modules[_index].mod_id;
}

/*
 * @ Buffer Monitoring에 등록된 Buffer들의 Monitoring 결과를 출력하는 함수.
 * @param   None.
 * @return  if Success ADEC_ERR_NONE, else ADEC_ERR_XXX
 * @see     ADEC_RESULT
 */
ADEC_RESULT BufMonitor_Report (void)
{
    BufMonitorNode *node;
    ADEC_BUF_T *buf;
    const char *mod_name;
    int mod;
    int buf_loop;
    int buf_max_loop;
    int input_cnt;
    int output_cnt;
    int input_used;
    int input_free;
    int input_pass;
    int input_au;
    int input_max_au;
    int output_used;
    int output_free;
    int output_au;
    int output_max_au;

    message
        ("+-------------------------------------------------+------------------------+----------------------------------------+\n");
    message
        ("|              Input Buffer                       |         Module         |             Output Buffer              |\n");
    message
        ("+-----------+--------+--------+--------+----------+------------------------+--------+--------+----------+-----------+\n");
    message
        ("|   Name    |  Used  |  Free  | Passed | AU (MAX )| INP-[    Name    ]-OUTP|  Used  |  Free  | AU (MAX )|   Name    |\n");
    message
        ("+-----------+--------+--------+--------+----------+------------------------+--------+--------+----------+-----------+\n");

    for (mod = 0; mod < gBufMonitorCount; mod++)
    {
        node = &gBufMonitorNodes[mod];
        input_cnt = node->num_of_input;
        output_cnt = node->num_of_output;

        if (input_cnt > output_cnt)
        {
            buf_max_loop = input_cnt;
        }
        else
        {
            buf_max_loop = output_cnt;
        }

        for (buf_loop = 0; buf_loop < buf_max_loop; buf_loop++)
        {
            if (buf_loop == 0)
            {
                mod_name = node->module_name;
            }
            else
            {
                if (buf_loop == buf_max_loop - 1)
                {
                    mod_name = "____________";
                }
                else
                {
                    mod_name = "";
                }
            }
            if (input_cnt > buf_loop && output_cnt > buf_loop)
            {
                buf = node->input_buf[buf_loop].buf;
                ADEC_ASSERT (buf != NULL, return ADEC_ERR_GENERAL;);
                input_used = buf->get_used_size (buf);
                input_free = buf->get_free_size (buf);
                input_pass = buf->get_pass_size (buf);
                input_au = buf->get_au_cnt (buf);
                input_max_au = buf->get_max_au (buf);

                buf = node->output_buf[buf_loop].buf;
                ADEC_ASSERT (buf != NULL, return ADEC_ERR_GENERAL;);
                output_used = buf->get_used_size (buf);
                output_free = buf->get_free_size (buf);
                output_au = buf->get_au_cnt (buf);
                output_max_au = buf->get_max_au (buf);
                message ("|%11s|%8d|%8d|%8d|%4d(%4d)|%3x]-[%12s]-[%3x|%8d|%8d|%4d(%4d)|%11s|\n",
                    node->input_buf[buf_loop].buf_name,
                    input_used,
                    input_free,
                    input_pass,
                    input_au,
                    input_max_au,
                    node->input_buf[buf_loop].port,
                    mod_name,
                    node->output_buf[buf_loop].port,
                    output_used,
                    output_free, output_au, output_max_au, node->output_buf[buf_loop].buf_name);

            }
            else if (input_cnt <= buf_loop && output_cnt > buf_loop)
            {
                buf = node->output_buf[buf_loop].buf;
                ADEC_ASSERT (buf != NULL, return ADEC_ERR_GENERAL;);
                output_used = buf->get_used_size (buf);
                output_free = buf->get_free_size (buf);
                output_au = buf->get_au_cnt (buf);
                output_max_au = buf->get_max_au (buf);
                message
                    ("|                                                       [%12s]-[%3x|%8d|%8d|%4d(%4d)|%11s|\n",
                    mod_name, node->output_buf[buf_loop].port, output_used, output_free, output_au,
                    output_max_au, node->output_buf[buf_loop].buf_name);
            }
            else if (input_cnt > buf_loop && output_cnt <= buf_loop)
            {
                buf = node->input_buf[buf_loop].buf;
                ADEC_ASSERT (buf != NULL, return ADEC_ERR_GENERAL;);
                input_used = buf->get_used_size (buf);
                input_free = buf->get_free_size (buf);
                input_pass = buf->get_pass_size (buf);
                input_au = buf->get_au_cnt (buf);
                input_max_au = buf->get_max_au (buf);

                message
                    ("|%11s|%8d|%8d|%8d|%4d(%4d)|%3x]-[%12s]                                              |\n",
                    node->input_buf[buf_loop].buf_name, input_used, input_free, input_pass,
                    input_au, input_max_au, node->input_buf[buf_loop].port, mod_name);
            }
            else
            {
                error ("Unexpected Condition\n");
            }
        }
    }
    message
        ("+-----------+--------+--------+--------+----------+------------------------+--------+--------+----------+-----------+\n");

    return ADEC_ERR_NONE;
}

int debug_bm_report (int argc, char **argv)
{
    BufMonitor_Report ();
    return 0;
}

ADEC_RESULT BufMonitor_ReportIndex (void)
{
    // Print buffer monitor index
    BufMonitorIndex *index = gpBufIndexListHead;
    int i;

    message (" instance  |    base    | type | loc | mod \n");
    while (index)
    {
        message ("%p | %08x | %d | %d | %d\n",
            index->buf, index->base_addr, index->buf_type, index->location, index->num_of_mod);

        for (i = 0; i < index->num_of_mod; ++i)
        {
            message ("-> %s:%x\n",
                ModuleList_GetModuleName (index->modules[i].mod_id), index->modules[i].port);
        }

        index = index->next;
    }

    return ADEC_ERR_NONE;
}

#if (ADEC_OPT_CODE == CODE_KERNEL)
EXPORT_SYMBOL (BufMonitor_AddBuffer);
EXPORT_SYMBOL (BufMonitor_AddBufferRemote);
EXPORT_SYMBOL (BufMonitor_RemoveBuffer);
EXPORT_SYMBOL (BufMonitor_RemoveBufferRemote);
EXPORT_SYMBOL (BufMonitor_GetAttachedModuleCount);
EXPORT_SYMBOL (BufMonitor_GetAttachedModule);
EXPORT_SYMBOL (BufMonitor_Lock);
EXPORT_SYMBOL (BufMonitor_Unlock);
EXPORT_SYMBOL (BufMonitor_SearchIndexByBase);
EXPORT_SYMBOL (BufMonitor_SearchBufferByInstance);
EXPORT_SYMBOL (BufMonitor_SearchBufferByBase);
#endif
