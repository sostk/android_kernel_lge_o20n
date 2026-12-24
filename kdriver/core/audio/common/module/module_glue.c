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
**************************************************************************
@file   module_glue.c
@brif
    - ADEC Glue Module 관련 Struct 및 Function 정의

@author
@date       2018-01-05
@version    1.0.0
@see        http://www.lge.com

@section    Information  개발 정보

***************************************************************************/
#include <string.h>
#include "imc/aimc_internal.h"
#include "imc/cmd/module_cmd_glue.h"
#include "imc/cmd/module_cmd_buffer.h"
#include "imc/cmd/module_cmd_registry.h"
#include "manager/module_registry.h"
#include "common/adec_common.h"
#include "module/adec_module_list.h"
#include "module/adec_module.h"
#include "module/module.h"
#include "module/starter.h"
#include "module/uid.h"
#include "buffer/adec_buf.h"
#include "buffer/adec_inter_buf_reader.h"
#include "buffer/adec_inter_buf_writer.h"
#include "buffer/adec_buf_helper.h"
#include "buffer/data.h"

#include "common/log.h"

logm_define (mod_glue, log_level_noti);

#define trace(fmt,args...)      logm_trace(mod_glue,fmt,##args)
#define debug(fmt,args...)      logm_debug(mod_glue,fmt,##args)
#define info(fmt,args...)       logm_info(mod_glue,fmt,##args)
#define noti(fmt,args...)       logm_noti(mod_glue,fmt,##args)
#define error(fmt,args...)      logm_error(mod_glue,fmt,##args)


#include "module/mlog.h"

#define ptrace(p,f,args...)     logp_trace(p,f,##args)
#define pdebug(p,f,args...)     logp_debug(p,f,##args)
#define pinfo(p,f,args...)      logp_info(p,f,##args)
#define pnoti(p,f,args...)      logp_noti(p,f,##args)
#define perror(p,f,args...)     logp_error(p,f,##args)

#define INTER_BUF_WRITER     0
#define INTER_BUF_READER     1

struct mod_glue
{
    struct aud_module module;
    struct aimc *imc;
    struct aud_starter *starter;
    struct _ADEC_BUF_T *shared_buf;

    unsigned int cowork_uid;

    // Legacy I/F
    struct _ADEC_BUF_T *input_buffer;
    struct _ADEC_BUF_T *output_buffer;

    void *shmem_mapped;
    unsigned int shmem_size;

    unsigned int last_data_size;
};

static void Cache_Invalidate (void *addr, unsigned int length, struct _ADEC_BUF_T *buf)
{
#if (ADEC_OPT_CODE == CODE_USER)
    unsigned int uniq_offs = buf->offset;
    unsigned int buf_offs = (unsigned int) (addr - (void *) buf->commonBuf);

    aimc_cache_sync (buf->aimc, aimc_cache_ops_fromdev, uniq_offs, buf_offs, length);
#else
    ADEC_CACHE_INVALIDATE (addr, length);
#endif
}

static void Cache_Writeback (void *addr, unsigned int length, struct _ADEC_BUF_T *buf)
{
#if (ADEC_OPT_CODE == CODE_USER)
    unsigned int uniq_offs = buf->offset;
    unsigned int buf_offs = (unsigned int) (addr - (void *) buf->commonBuf);

    aimc_cache_sync (buf->aimc, aimc_cache_ops_todev, uniq_offs, buf_offs, length);
#else
    ADEC_CACHE_WRITEBACK (addr, length);
#endif
}

static unsigned char *Mem_Translator (unsigned char *addr, struct _ADEC_BUF_T *buf)
{
    return addr;
}

static ADEC_PROCESSOR_ADAP_IF_T gProcessorAdap = {
    .pfnInvalidate = Cache_Invalidate,
    .pfnWriteback = Cache_Writeback,
    .pfnAddrTrans = Mem_Translator
};

static struct _ADEC_BUF_T *CreateBuffer (struct aud_module *_module,
    GlueCmdSetSharedBuffer * _param, int _is_reader)
{
    struct mod_glue *module_glue;
    ADEC_BUF_T *buf;
    ADEC_COMMON_BUF_T *common_buf = NULL;
    void *data_buf;
    ADEC_PROCESSOR_ADAP_IF_T *adap = NULL;

    module_glue = (struct mod_glue *) _module;

    adap = &gProcessorAdap;

#if (ADEC_OPT_CODE == CODE_KERNEL)
#error Do nothing
#elif (ADEC_OPT_CODE == CODE_DSP)
    common_buf = (void *) (0x68000000 + _param->shared_buf_offset - 0x10000000);
#elif (ADEC_OPT_CODE == CODE_USER)
    common_buf = aimc_mmap (module_glue->imc, _param->shared_buf_offset, _param->shared_buf_size);
    if (common_buf)
    {
        module_glue->shmem_mapped = common_buf;
        module_glue->shmem_size = _param->shared_buf_size;
    }
#endif

    if (!common_buf)
    {
        perror (module_glue, "glue%p, can not create common buffer\n", module_glue);
        return NULL;
    }

    data_buf = ((void *) common_buf) + CommonBuffer_GetStructSize (common_buf->maxIndex);
    pinfo (module_glue, "glue%p, offset %x, common_buf %p, coworker 0x%x\n", module_glue,
        _param->shared_buf_offset, common_buf, _param->cowork_module_uid);

    if (_is_reader)
        buf = ADEC_CALLOC (NULL, InterBufReader_GetStructSize (), struct _ADEC_BUF_T);
    else
        buf = ADEC_CALLOC (NULL, InterBufWriter_GetStructSize (), struct _ADEC_BUF_T);

    if (!buf)
    {
        perror (module_glue, "glue%p, no mem\n", module_glue);
        return NULL;
    }

    if (_is_reader)
    {
        InterBufReader_CreateFromCommonBuffer (adap,
            common_buf, data_buf, _param->cowork_module_uid, module_glue->imc, buf);
    }
    else
    {
        InterBufWriter_CreateFromCommonBuffer ((ADEC_PROCESSOR_ADAP_IF_T *) adap,
            common_buf, data_buf, _param->cowork_module_uid, module_glue->imc, buf);
    }
    buf->offset = _param->shared_buf_offset;
    module_glue->cowork_uid = _param->cowork_module_uid;

    return buf;
}

static struct _ADEC_BUF_T *Glue_DestroyBuffer (struct mod_glue *module_glue,
    struct _ADEC_BUF_T *buf)
{
#if (ADEC_OPT_CODE == CODE_KERNEL)
// Do nothing
#elif (ADEC_OPT_CODE == CODE_DSP)

#elif (ADEC_OPT_CODE == CODE_USER)
    if (module_glue->shmem_mapped)
    {
        aimc_munmap (module_glue->imc, buf->offset, module_glue->shmem_mapped,
            module_glue->shmem_size);
        module_glue->shmem_mapped = NULL;
        module_glue->shmem_size = 0;
    }
#endif
    buf->unref (buf);

    return NULL;
}

static int Glue_Chain (struct aud_port *_port, struct aud_data *_data)
{
    struct mod_glue *module_glue = (void *) _port->module;

    pdebug (module_glue, "glue%p, chain %d bytes\n", _port->module, _data->size);
    module_glue->last_data_size = _data->size;

    aud_module_push_data (_port->module, 0, _data);

    return 0;
}

static void Glue_Destructor (struct aud_module *_module)
{
    struct mod_glue *module_glue = (void *) _module;
    struct aud_port *output_port;

    pinfo (module_glue, "destructor (module=%p)\n", _module);

    if (module_glue->starter)
    {
        pinfo (module_glue, "glue%p, delete starter..\n", module_glue);
        aud_starter_stop (module_glue->starter);
        aud_starter_del (module_glue->starter);
    }

    if (module_glue->shared_buf)
    {
        Glue_DestroyBuffer (module_glue, module_glue->shared_buf);
    }

    // Delete output port (output port for inter_buffer writer)
    output_port = aud_module_get_output_port (_module, 0);
    if (output_port)
    {
        aud_module_del_output_port (_module, 0);
    }
}

static int Glue_Event (struct aud_module *_module, struct aud_port *_port, struct aud_event *_event)
{
    struct mod_glue *module_glue = (void *) _module;

    pinfo (module_glue, "%s, event %s\n", _module->name, aud_event_name (_event));

    if (!AUD_EVENT_IS_SYNC (_event) &&
        module_glue->cowork_uid &&
        ((module_glue->starter && !AUD_EVENT_IS_DOWNWARD (_event)) ||
            (!module_glue->starter && AUD_EVENT_IS_DOWNWARD (_event))))
    {
        int filter_out_event = 0;

        /* donot send disconnect event to co-worker */
        if (_event->type == AUD_EVENT_TYPE_DISCONNECT)
            filter_out_event = 1;

        if (!filter_out_event)
        {
            void *param;
            unsigned int param_size;

            param = aud_event_serialize (_event, &param_size);
            if (param)
            {
                aimc_send_command (_module->aimc, ADEC_CMD_ASYNC_EVENT, _module->uid,
                    module_glue->cowork_uid, param, param_size);
                free (param);
            }
            else
                perror (module_glue, "glue%p, no mem\n", module_glue);
        }
    }

    if (module_glue->output_buffer)
    {
        if (_event->type == AUD_EVENT_TYPE_FIRST_AU)
        {
            int i, au_cnt;
            struct _ADEC_BUF_T *buf;
            int size;
            int with_zero_buffer;

            buf = module_glue->output_buffer;

            au_cnt = buf->get_max_au (buf) - buf->get_au_cnt (buf);
            size = aud_event_value_get_int (_event, "processing-size", module_glue->last_data_size);
            with_zero_buffer = aud_event_value_get_int (_event, "with-zero-buffer", 0);

            aud_module_push_event (_module, 0, _event);

            if (with_zero_buffer)
            {
                pinfo (module_glue, "glue%p, make zero data. au %d, size %d\n", module_glue, au_cnt,
                    size);
                for (i = 0; i < au_cnt - 1; i++)
                    aud_module_push_data (_module, 0, aud_data_new_zero (size));
            }

            return 0;
        }
        else if (_event->type == AUD_EVENT_TYPE_LAST_AU)
            return aud_module_push_event (_module, 0, _event);
        else if (_event->type == AUD_EVENT_TYPE_DISCONNECT)
            return aud_module_default_event (_module, _port, _event);
        else
        {
            pdebug (module_glue, "drop event(%s)\n", aud_event_name (_event));
            aud_event_put (_event);
            return 0;
        }
    }
    else if (_event->type == AUD_EVENT_TYPE_FIRST_AU)
    {
        struct _ADEC_BUF_T *buf;
        struct aud_port *output_port;

        /* donot care about port locking.. */
        output_port = aud_module_get_output_port (_module, 0);
        if (!output_port)
            return aud_module_default_event (_module, _port, _event);;

        aud_module_push_event (_module, 0, aud_event_get (_event));

        buf = output_port->legacy_buf;
        if (buf)
        {
            int i, au_cnt;
            int size;
            int with_zero_buffer;

            au_cnt = buf->get_max_au (buf) - buf->get_au_cnt (buf);
            size = aud_event_value_get_int (_event, "processing-size", module_glue->last_data_size);
            with_zero_buffer = aud_event_value_get_int (_event, "with-zero-buffer", 0);

            if (with_zero_buffer)
            {
                pinfo (module_glue, "glue%p, make zero data. %d\n", module_glue, au_cnt);
                for (i = 0; i < au_cnt - 1; i++)
                    aud_module_push_data (_module, 0, aud_data_new_zero (size));
            }
        }

        aud_event_put (_event);
        return 0;
    }

    return aud_module_default_event (_module, _port, _event);;
}

static int SetSharedBuffer (struct aud_module *_module, GlueCmdSetSharedBuffer * _param)
{
    struct mod_glue *module_glue;
    struct aud_port *output_port;
    struct aud_port *input_port;

    module_glue = (struct mod_glue *) _module;

    output_port = aud_module_get_output_port (_module, 0);
    input_port = aud_module_get_input_port (_module, 0);

    if (module_glue->shared_buf)
    {
        perror (module_glue, "glue%p, already have shared_buf\n", module_glue);
        return -1;
    }

    if (!input_port && (output_port || module_glue->output_buffer))
    {
        pinfo (module_glue, "glue%p, Glue is inter_buffer reader\n", module_glue);

        module_glue->shared_buf = CreateBuffer (_module, _param, INTER_BUF_READER);
        if (!module_glue->shared_buf)
        {
            perror (module_glue, "glue%p, no glue\n", module_glue);
            goto failed;
        }

        module_glue->starter =
            aud_starter_new (module_glue->shared_buf, "starter_%08x", module_glue->module.uid);
        if (!module_glue->starter)
        {
            perror (module_glue, "glue%p, can not create starter\n", module_glue);
            goto failed;
        }

        if (!output_port)
        {
            output_port = aud_module_new_output_port (_module, 0);
            if (!output_port)
            {
                perror (module_glue, "glue%p, no port\n", module_glue);
                aud_starter_del (module_glue->starter);
                goto failed;
            }

            aud_mutex_lock (&output_port->check_free_mutex);
            output_port->legacy_buf = module_glue->output_buffer;
            aud_mutex_unlock (&output_port->check_free_mutex);
        }

        aud_starter_add_port (module_glue->starter, output_port);
    }
    else if ((input_port || module_glue->input_buffer) && !output_port)
    {
        pinfo (module_glue, "glue%p, Glue is inter_buffer writer\n", module_glue);

        output_port = aud_module_new_output_port (_module, 0);
        if (!output_port)
        {
            perror (module_glue, "glue%p, no port\n", module_glue);
            goto failed;
        }

        module_glue->shared_buf = CreateBuffer (_module, _param, INTER_BUF_WRITER);
        if (!module_glue->shared_buf)
        {
            perror (module_glue, "glue%p, no glue\n", module_glue);
            aud_module_del_output_port (_module, 0);
            goto failed;
        }

        aud_mutex_lock (&output_port->check_free_mutex);
        output_port->legacy_buf = module_glue->shared_buf;
        aud_mutex_unlock (&output_port->check_free_mutex);

        if (module_glue->input_buffer)
        {
            if (!module_glue->starter)
            {
                module_glue->starter =
                    aud_starter_new (module_glue->input_buffer, "starter_%08x",
                    module_glue->module.uid);

                if (!module_glue->starter)
                {
                    perror (module_glue, "glue%p, can not create starter\n", module_glue);
                    aud_module_del_output_port (_module, 0);
                    goto failed;
                }
            }

            aud_starter_add_port (module_glue->starter, output_port);
        }
    }
    else
    {
        perror (module_glue, "glue%p, unknown status..\n", module_glue);
        goto failed;
    }

    return 0;

  failed:
    if (module_glue->shared_buf)
        Glue_DestroyBuffer (module_glue, module_glue->shared_buf);
    return -1;
}

static int SetEnable (struct aud_module *_module)
{
    struct mod_glue *module_glue;
    struct aud_port *output_port;
    struct aud_port *input_port;

    module_glue = (struct mod_glue *) _module;

    if (!module_glue)
    {
        error ("glue is null\n");
        return -1;
    }

    pdebug (module_glue, "glue%p, enable\n", module_glue);

    output_port = aud_module_get_output_port (&module_glue->module, 0);
    input_port = aud_module_get_input_port (&module_glue->module, 0);

    // LM - Glue - NM
    if (module_glue->input_buffer && (output_port && !input_port))
    {
        if (module_glue->starter)
        {
            aud_starter_add_port (module_glue->starter, output_port);
            pdebug (module_glue, "glue%p, new input starter %p\n", module_glue,
                module_glue->starter);
        }
    }
    // NM - Glue - LM
    else if (module_glue->output_buffer && (input_port && !output_port))
    {
        output_port = aud_module_new_output_port (&module_glue->module, 0);
        if (!output_port)
        {
            perror (module_glue, "glue%p, no port\n", module_glue);
            return -1;
        }
        aud_mutex_lock (&output_port->check_free_mutex);
        output_port->legacy_buf = module_glue->output_buffer;
        aud_mutex_unlock (&output_port->check_free_mutex);
        pdebug (module_glue, "glue%p, new output legacy_buf %p\n", module_glue,
            module_glue->output_buffer);
    }
    else
    {
        perror (module_glue, "glue%p, can not create starter\n", module_glue);
        return -1;
    }

    return 0;
}

static int SetSharedBufferStatus (struct aud_module *_module, BmCmdProcessEvtRemote * _param)
{
    BmCmdProcessEvtCommon *param;
    struct mod_glue *module_glue;

    module_glue = (struct mod_glue *) _module;
    param = (BmCmdProcessEvtCommon *) _param;

    switch (param->evt_type)
    {
        case BM_EVT_READ:
            pdebug (module_glue, "glue%p, write status %d(%d)\n", module_glue,
                module_glue->shared_buf->status.writeOffset,
                module_glue->shared_buf->status.writeIndex);
            pdebug (module_glue, "glue%p, update read status %d(%d) -> %d(%d)\n", module_glue,
                module_glue->shared_buf->status.readOffset,
                module_glue->shared_buf->status.readIndex,
                _param->status.readOffset, _param->status.readIndex);
            InterBufWriter_UpdateStatus (module_glue->shared_buf, &_param->status);

            if (aud_module_check_legacy_output (_module, 0) < 0)
                perror (module_glue, "glue%p, Oops?\n", module_glue);
            break;

        case BM_EVT_WRITE:
            pdebug (module_glue, "glue%p, update write status %d, %d\n", module_glue,
                _param->status.writeOffset, _param->status.writeIndex);
            InterBufReader_UpdateStatus (module_glue->shared_buf, &_param->status);

            if (module_glue->starter)
                aud_starter_trigger (module_glue->starter);
            else
                perror (module_glue, "glue%p, no starter??\n", module_glue);
            break;

        default:
            perror (module_glue, "glue%p, unknown event type\n", module_glue);
            break;
    }

    return 0;
}

static int Glue_Cmd (void *_arg, unsigned int _cmd, void *_param, unsigned int _param_len)
{
    struct mod_glue *module_glue = _arg;
    int result = 0;

    if (_cmd != BM_CMD_PROCESS_EVT_REMOTE)
        pinfo (module_glue, "glue%p, received command: %08x\n", module_glue, _cmd);
    else
        pdebug (module_glue, "glue%p, received command: %08x\n", module_glue, _cmd);
    switch (_cmd)
    {
        case ADEC_CMD_START:
            break;
        case ADEC_CMD_STOP:
            break;
        case ADEC_CMD_FLUSH:
            break;
        case GLUE_CMD_SET_SHARED_BUFFER:
            result = SetSharedBuffer (&module_glue->module, _param);
            break;
        case GLUE_CMD_SET_ENABLE:
            result = SetEnable (&module_glue->module);
            break;
        case BM_CMD_PROCESS_EVT_REMOTE:
            result = SetSharedBufferStatus (&module_glue->module, _param);
            break;

        default:
            result = aud_module_default_command (&module_glue->module, _cmd, _param, _param_len);
            break;
    }
    return result;
}

static int Glue_DeletingPort (struct aud_module *_module, struct aud_port *_port)
{
    struct mod_glue *module_glue = (void *) _module;

    pinfo (module_glue, "glue%p, deleting port\n", module_glue);
    if (module_glue->starter)
    {
        pinfo (module_glue, "glue%p, stop starter\n", module_glue);
        aud_starter_stop (module_glue->starter);
    }

    return 0;
}

static int Glue_Constructor (struct aud_module *_module, struct aimc *_imc, const char *_param)
{
    struct mod_glue *module_glue = (void *) _module;

    pinfo (module_glue, "constructor (module=%p)\n", _module);
    module_glue->imc = _imc;
    module_glue->last_data_size = 256 * 8;

    return 0;
}

static struct aud_module_impl aud_glue_impl = {
    .name = "glue",
    .instance_size = sizeof (struct mod_glue),
    .constructor = Glue_Constructor,
    .destructor = Glue_Destructor,
    .chain = Glue_Chain,
    .event = Glue_Event,
    .cmd = Glue_Cmd,
    .deleting_port = Glue_DeletingPort,
};

static void __attribute__ ((constructor)) initializer (void)
{
    ModuleRegistry_Register (&aud_glue_impl);
    ModuleRegistry_RegisterNamef (&aud_glue_impl, NULL, "glue_legacy");
    ModuleRegistry_RegisterNamef (&aud_glue_impl, NULL, "glue_proc");
}

// Legacy Implements

#if (ADEC_OPT_CODE == CODE_DSP)
#include "imc/cmd/module_cmd_connection.h"
#include "manager/connection_manager.h"

struct lglue_priv
{
    struct mod_glue *glue;
};

static inline struct mod_glue *get_nmodule (struct _AdecModule *lmodule)
{
    return ((struct lglue_priv *) lmodule->module_specific)->glue;
}

struct aud_module *aud_lglue_get_inst (struct _AdecModule *lmodule)
{
    struct mod_glue *module_glue = get_nmodule (lmodule);

    return &module_glue->module;
}

static ADEC_RESULT Glue_SetBuffer (struct _AdecModule *_module, int _portNum, void *_buffer)
{
    struct mod_glue *module_glue = get_nmodule (_module);

    if (_portNum == MOD_IN_PORT (0))
    {
        module_glue->input_buffer = (struct _ADEC_BUF_T *) _buffer;
        pinfo (module_glue, "glue%p, module_glue->input_buffer:%p\n", module_glue,
            module_glue->input_buffer);
        if (module_glue->input_buffer)
        {
            pinfo (module_glue, "glue%p, make starter..\n", module_glue);
            if (module_glue->starter)
                perror (module_glue, "glue%p, starter already started\n", module_glue);
            else
            {
                module_glue->starter =
                    aud_starter_new (module_glue->input_buffer, "starter_%08x",
                    module_glue->module.uid);
            }
        }
        else
        {
            pinfo (module_glue, "glue%p, delete starter..\n", module_glue);
            if (module_glue->starter)
            {
                aud_starter_stop (module_glue->starter);
                if (aud_module_have_output (&module_glue->module, 0))
                {
                    pinfo (module_glue, "glue%p, send disconnect event to output port\n",
                        module_glue);
                    aud_module_push_event (&module_glue->module, 0, aud_event_new_disconnect ());
                }
                else
                    pinfo (module_glue, "glue%p, no output port.\n", module_glue);
                aud_starter_del (module_glue->starter);
                module_glue->starter = NULL;
            }
            else
                perror (module_glue, "glue%p, no starter..\n", module_glue);
        }

        return ADEC_ERR_NONE;
    }

    if (_portNum == MOD_OUT_PORT (0))
    {
        struct aud_port *output_port;

        output_port = aud_module_get_output_port (&module_glue->module, 0);
        if (output_port)
        {
            /* disable and flushing output port */
            aud_module_push_event (&module_glue->module, 0, aud_event_new_disconnect ());

            /* clear port->legacy_buf */
            aud_mutex_lock (&output_port->check_free_mutex);
            module_glue->output_buffer = (struct _ADEC_BUF_T *) _buffer;
            output_port->legacy_buf = module_glue->output_buffer;
            aud_mutex_unlock (&output_port->check_free_mutex);

            /* set back to normal output port */
            aud_module_push_event (&module_glue->module, 0, aud_event_new_disconnect_sync ());
        }
        else
            module_glue->output_buffer = (struct _ADEC_BUF_T *) _buffer;

        pinfo (module_glue, "glue%p, module_glue->output_buffer:%p\n", module_glue,
            module_glue->output_buffer);
        return ADEC_ERR_NONE;
    }

    return ADEC_ERR_RANGE;
}

static void *Glue_GetBuffer (struct _AdecModule *_module, int _portNum)
{
    struct mod_glue *module_glue = get_nmodule (_module);

    if (_portNum == MOD_IN_PORT (0))
    {
        return module_glue->input_buffer;
    }

    if (_portNum == MOD_OUT_PORT (0))
    {
        return module_glue->output_buffer;
    }

    return NULL;
}

static ADEC_RESULT Glue_Process (struct _AdecModule *_module)
{
    struct _ADEC_BUF_T *input;
    struct mod_glue *module_glue = get_nmodule (_module);

    input = module_glue->input_buffer;

    ptrace (module_glue, "glue%p, process..\n", module_glue);
    if (input)
    {
        int used_size;

        used_size = input->get_used_size (input);
        ptrace (module_glue, "glue%p, input used_size %d\n", module_glue, used_size);

        if (used_size > 0)
        {
            if (module_glue->starter)
            {
                pdebug (module_glue, "glue%p, trigger starter..\n", module_glue);
                aud_starter_trigger (module_glue->starter);
            }
            else
                perror (module_glue, "glue%p, no starter??\n", module_glue);
        }

        return ADEC_ERR_NONE;
    }

    pdebug (module_glue, "glue%p, output check..\n", module_glue);
    if (aud_module_check_legacy_output (&module_glue->module, 0) >= 0)
        aud_thread_yield ();

    return ADEC_ERR_NONE;
}

static ADEC_RESULT legacy_cmd (void *_module,
    int _cmd, struct _ImcSenderInfo *_sender, void *_param, int _paramLen)
{
    AdecModule *module = _module;
    struct mod_glue *module_glue = get_nmodule (module);
    int result;

    result = Glue_Cmd (&module_glue->module, _cmd, _param, _paramLen);

    if (_sender->requesetReponse == IMC_RESPONSE_REQUIRED)
    {
        ImcResponseParameter response;
        response.target = *_sender;
        response.sender = module->module_id;
        response.requestInterrupt = IMC_INTERRUPT_REQUIRED;
        response.cmd = _cmd;
        response.result = (ADEC_RESULT) result;
        response.param = NULL;
        response.paramLen = 0;

        IMC_Response (IMC_GetLocalImc (0), &response);
    }

    return ADEC_ERR_NONE;
}

static void lglue_cleanup (struct _AdecModule *module)
{
    struct mod_glue *module_glue = get_nmodule (module);
    RegistryCmdDestroyModule param = { };

    param.uid = module_glue->module.uid;
    aimc_send_command (NULL, REGISTRY_CMD_DESTROY_MODULE, 0,
        AUD_MODID_REGISTRY (ADEC_CORE_DSP0 + _DSP_TYPE), &param, sizeof (param));
}

static ADEC_RESULT lglue_initializer (struct _AdecModule *module, void *cparam, void *aparam)
{
    struct mod_glue *module_glue;
    CmCmdModuleSpecific *create_param = cparam;
    struct lglue_priv *lglue_priv = module->module_specific;
    unsigned int uid;

    uid = create_param->module_param.reserved;

    info ("create %s(0x%x) with uid %08x\n", module->module_name, module->module_id, uid);
    module_glue = (struct mod_glue *) ModuleRegistry_SearchInstByUid (uid);

    // LM - Glue - NM
    if (!module_glue)
    {
        RegistryCmdCreateModule create_param = { };

        strncpy (create_param.name, "glue_legacy", sizeof (create_param.name));
        create_param.name[sizeof (create_param.name) - 1] = 0;
        create_param.uid = uid;

        aimc_send_command (NULL, REGISTRY_CMD_CREATE_MODULE, 0,
            AUD_MODID_REGISTRY (ADEC_CORE_DSP0 + _DSP_TYPE), &create_param, sizeof (create_param));

        module_glue = (struct mod_glue *) ModuleRegistry_SearchInstByUid (uid);
    }
    if (!module_glue)
        error ("Oops\n");

    lglue_priv->glue = module_glue;

    module->module_tag.tag = ADEC_TAG ('G', 'L', 'U', 'E');
    module->set_buffer = Glue_SetBuffer;
    module->get_buffer = Glue_GetBuffer;
    module->process = Glue_Process;
    module->cmd = legacy_cmd;
    module->cleanup = lglue_cleanup;
    module->rate = 0;
    module->state = ADEC_MOD_STATE_READY;
    module->num_of_input = 1;
    module->num_of_output = 1;
    module->num_of_ref = 0;

    return 0;
}

static void __attribute__ ((constructor)) lglue_constructor (void)
{
    static const ADEC_MODULE_ID ids[] = {
#if (_DSP_TYPE == 0)
        ADEC_MODULE_GLUE_D0,
        ADEC_MODULE_GLUE_D1,
        ADEC_MODULE_GLUE_D2,
        ADEC_MODULE_GLUE_D3,
        ADEC_MODULE_GLUE_D4,
        ADEC_MODULE_GLUE_D5,
        ADEC_MODULE_GLUE_D6,
        ADEC_MODULE_GLUE_D7,
#else
        ADEC_MODULE_GLUE_P0,
        ADEC_MODULE_GLUE_P1,
        ADEC_MODULE_GLUE_P2,
        ADEC_MODULE_GLUE_P3,
        ADEC_MODULE_GLUE_P4,
        ADEC_MODULE_GLUE_P5,
        ADEC_MODULE_GLUE_P6,
        ADEC_MODULE_GLUE_P7,
#endif
    };

    int i;

    for (i = 0; i < (sizeof (ids) / sizeof (ids[0])); i++)
    {
        ConnectionMng_RegisterInitializer (ids[i], lglue_initializer, NULL,
            sizeof (struct lglue_priv));

        ConnectionMng_SetOutputBuf (ids[i], 0x20000 - 0x8000 - 4, 10, 0x8000);
    }
}
#endif
