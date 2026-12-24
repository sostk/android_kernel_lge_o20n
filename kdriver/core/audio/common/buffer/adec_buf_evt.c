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
#include "adec_buf.h"
#include "adec_buf_dbg.h"
#include "adec_buf_reg_api.h"
#include "adec_buf_evt.h"
#include "adec_common_buf.h"
#include "imc/adec_imc.h"
#include "module/adec_module_list.h"
#include "module/adec_module.h"
#include "common/adec_log.h"
#include "common/adec_common.h"
#include "buffer/adec_buf_helper.h"
#include "buffer/adec_buf_monitor.h"
#include "buffer/adec_inter_buf_reader.h"
#include "buffer/adec_inter_buf_writer.h"
#include "buffer/adec_multi_sink_buf.h"
#include "imc/cmd/module_cmd_buffer.h"

#define LOGM_FIXED_LEVEL        log_level_noti
#include "common/log.h"

logm_define (buf_event, log_level_noti);

#define trace(fmt,args...)      logm_trace(buf_event,fmt,##args)
#define debug(fmt,args...)      logm_debug(buf_event,fmt,##args)
#define info(fmt,args...)       logm_info(buf_event,fmt,##args)
#define noti(fmt,args...)       logm_noti(buf_event,fmt,##args)
#define error(fmt,args...)      logm_error(buf_event,fmt,##args)

int ashbuf_notify_read (struct aimc *aimc, struct _ADEC_BUF_T *buf, unsigned int cowork_module)
{
    BmCmdProcessEvtRemote param = { };

    debug ("notify read to %x, base 0x%08x, offset %d, index %d\n",
        cowork_module, buf->offset, buf->status.readOffset, buf->status.readIndex);

    param.super.evt_type = BM_EVT_READ;
    param.super.base_addr = buf->offset;
    param.status = buf->status;

    return aimc_send_command (aimc, BM_CMD_PROCESS_EVT_REMOTE, 0,
        cowork_module, &param, sizeof (param));
}

int ashbuf_notify_write (struct aimc *aimc, struct _ADEC_BUF_T *buf, unsigned int cowork_module)
{
    BmCmdProcessEvtRemote param = { };

    debug ("notify write to %x, base 0x%08x, offset %d, index %d\n",
        cowork_module, buf->offset, buf->status.writeOffset, buf->status.writeIndex);

    param.super.evt_type = BM_EVT_WRITE;
    param.super.base_addr = buf->offset;
    param.status = buf->status;

    return aimc_send_command (aimc, BM_CMD_PROCESS_EVT_REMOTE, 0,
        cowork_module, &param, sizeof (param));
}

#if (ADEC_OPT_CODE == CODE_DSP)
ADEC_RESULT
#if _DSP_TYPE == 0
    ADEC_SECT_IRAM1_TEXT
#endif
BufEvt_Notify (ADEC_BUF_T * _buf, BM_EVT_TYPE_T _evt_type)
{
    AdecModule *sched_mod = NULL;
    struct link *client_bufs = NULL;

    switch (_evt_type)
    {
        default:
            break;

        case BM_EVT_READ:
            sched_mod = _buf->input.module;
            break;

        case BM_EVT_WRITE:
            sched_mod = _buf->output.module;
            if (_buf->buf_type == MULTI_SINK_BUF_TYPE)
                client_bufs = MultiSinkBuf_GetClientLink (_buf);
            break;

    }

    /* trigger module scheduler directly */
    if (_buf->privbuf.module)
        sched_mod = _buf->privbuf.module;
    if (sched_mod)
    {
        extern void ScheduleModule_EnQueue (AdecModule * module);

        ScheduleModule_EnQueue (sched_mod);
        debug (" local,                event. schedule %15s(%02x). "
            "%15s -> %15s.%s\n",
            sched_mod->module_name, sched_mod->module_id,
            _buf->input.module ? _buf->input.module->module_name : "<null>",
            _buf->output.module ? _buf->output.module->module_name : "<null>",
            _buf->privbuf.module ? " delay module" : "");
    }
    else if (client_bufs)
    {
        AdecModuleLink *clink;

        each_link_entry (clink, client_bufs, link)
        {
            extern void ScheduleModule_EnQueue (AdecModule * module);

            sched_mod = clink->module;

            ScheduleModule_EnQueue (sched_mod);
            debug (" local,                event. schedule %15s(%02x). "
                "%15s -> %15s.%s\n",
                sched_mod->module_name, sched_mod->module_id,
                _buf->input.module ? _buf->input.module->module_name : "<null>",
                sched_mod->module_name, _buf->privbuf.module ? " delay module" : "");
        }
    }

    return ADEC_ERR_NONE;
}
#endif
