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

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "common/link.h"
#include "buffer/adec_buf.h"
#include "buffer/adec_buf_helper.h"
#include "buffer/data.h"
#include "module.h"
#include "imc/adec_imc.h"
#include "imc/adec_imc_cmd.h"
#include "imc/aimc.h"
#include "starter.h"
#include "util/utils.h"

#include "common/log.h"

logm_define (commod, log_level_noti);

#define trace(fmt,args...)      logm_trace(commod,fmt,##args)
#define debug(fmt,args...)      logm_debug(commod,fmt,##args)
#define info(fmt,args...)       logm_info(commod,fmt,##args)
#define noti(fmt,args...)       logm_noti(commod,fmt,##args)
#define warn(fmt,args...)       logm_warning(commod,fmt,##args)
#define error(fmt,args...)      logm_error(commod,fmt,##args)

static int aud_port_sync_locked (struct aud_port *port);
static int foreach_sync (void *arg, void *data);
static void del_output_port (struct aud_port *port);

/* obj: transfer full */
static int add_pending_obj_locked (struct aud_port *port, struct aud_object *obj)
{
    struct aud_module *module = port->module;

    trace ("pending object %08x to %s:out%d\n", obj->type, module->name, port->number);

    /* set current port event */
    if (obj->type == AUD_OBJECT_TYPE_EVENT)
    {
        struct aud_event *e = (void *) obj;
        if (e->type == AUD_EVENT_TYPE_FIRST_AU)
        {
            if (port->current_first)
                aud_event_put (port->current_first);
            port->current_first = aud_event_get (e);
        }
        if (e->type == AUD_EVENT_TYPE_LAST_AU)
        {
            if (port->current_first)
            {
                aud_event_put (port->current_first);
                port->current_first = NULL;
            }
            else
                warn ("last without first.. at output%d of %s\n", port->number, module->name);
        }
    }
    if (!port->current_first && obj->type == AUD_OBJECT_TYPE_DATA)
    {
        info ("data without first at output%d of %s. make dummy first event\n",
            port->number, module->name);
        port->current_first = aud_event_new_first ();
    }

    if (port->pending_obj_num == port->pending_obj_alloced)
    {
        port->pending_obj_alloced++;
        trace ("increase memory %d\n", port->pending_obj_alloced);

        port->pending_objs = realloc (port->pending_objs, sizeof (obj) * port->pending_obj_alloced);
    }

    if (!port->pending_objs)
    {
        error ("no mem\n");
        return -1;
    }

    port->pending_objs[port->pending_obj_num] = obj;
    port->pending_obj_num++;

    return 0;
}

static int add_pending_obj (struct aud_port *port, struct aud_object *obj)
{
    int ret;

    aud_mutex_lock (&port->stream_lock);
    trace ("pending object %08x to %s:out%d\n", obj->type, port->module->name, port->number);

    ret = add_pending_obj_locked (port, obj);
    aud_mutex_unlock (&port->stream_lock);

    return ret;
}

int aud_port_push_data (struct aud_port *port, struct aud_data *data)
{
    if (!port)
    {
        debug ("no port.\n");
        aud_data_put (data);
        return -1;
    }

    if (!data)
    {
        debug ("no data\n");
        return -1;
    }

    return add_pending_obj (port, &data->object);
}

static void aud_module_unblock_locked (struct aud_module *module)
{
    info ("trying to unblock module %s", module->name);

    module->block_module = false;
    aud_cond_signal (&module->block_cond);
}

static void aud_module_unblock (struct aud_module *module)
{
    aud_mutex_lock (&module->block_mutex);
    if (module->block_module)
        aud_module_unblock_locked (module);
    aud_mutex_unlock (&module->block_mutex);
}

static bool sync_at_push;
static bool skip_ext_dump;

static int silence_noise = 0x10000;
static bool do_check_beep;

static struct audutil_opt debug_opts[] = {
    audutil_define_opt (bool, sync_at_push),
    audutil_define_opt (bool, skip_ext_dump),
    audutil_define_opt (int, silence_noise),
    audutil_define_opt (bool, do_check_beep),
    {},
};

int debug_module (int argc, char **argv)
{
    const struct audutil_opt *opt;

    opt = audutil_set_opts (debug_opts, argv + 1);
    if (opt)
    {
        if (opt->type == opt_bool)
            logm_message ("%s %s\n", opt->name, *(bool *) opt->ptr ? "on" : "off");
        else if (opt->type == opt_int)
            logm_message ("%s %d\n", opt->name, *(int *) opt->ptr);

        return 0;
    }

    logm_message ("unknown.\n");
    return 0;
}

/* data: transfer full */
int aud_module_push_data (struct aud_module *module, int out_port_num, struct aud_data *data)
{
    struct aud_port *out_port;

    if (!data)
    {
        debug ("%s: no data\n", module->name);
        return 0;
    }

    if (module->drop_output_data)
    {
        debug ("%s: drop output data.\n", module->name);
        aud_data_put (data);
        return 0;
    }

    if (module->drop_output_meta && AUD_DATA_TYPE (data) == type_meta)
    {
        debug ("%s: drop output data.\n", module->name);
        aud_data_put (data);
        return 0;
    }

    out_port = aud_module_get_output (module, out_port_num);
    if (!out_port)
    {
        debug ("%s: no output port %d\n", module->name, out_port_num);
        aud_data_put (data);
        return 0;
    }

    aud_mutex_lock (&out_port->stream_lock);
    aud_link_node_unlock (&out_port->module_node);

    add_pending_obj_locked (out_port, &data->object);
    aud_mutex_unlock (&out_port->stream_lock);

    if (sync_at_push)
        aud_module_sync (module, out_port_num);

    return 0;
}

static int aud_module_event_locked (struct aud_module *module, struct aud_port *port,
    struct aud_event *event);
static int foreach_down_peer_push_event (void *arg, void *node_data)
{
    struct aud_event *event = arg;
    struct aud_port *peer = node_data;
    struct aud_port *port = peer->up_peer;

    if (AUD_EVENT_IS_SYNC (event))
        aud_mutex_lock (&peer->stream_lock);
    else if (AUD_EVENT_IS_DOWNWARD (event))
        aud_mutex_lock (&peer->async_down_lock);

    aud_link_node_unlock (&peer->down_peer_node);

    debug ("%s.%s%d : write event to %s.%s%d\n",
        port->module->name,
        port->flag & AUD_PORT_OUTPUT ? "out" : "in",
        port->number,
        peer->module->name, peer->flag & AUD_PORT_OUTPUT ? "out" : "in", peer->number);

    event = aud_event_get (event);
    aud_module_event_locked (peer->module, peer, event);

    if (AUD_EVENT_IS_SYNC (event))
        aud_mutex_unlock (&peer->stream_lock);
    else if (AUD_EVENT_IS_DOWNWARD (event))
        aud_mutex_unlock (&peer->async_down_lock);

    aud_event_put (event);
    return 0;
}

static int check_beep (struct aud_data *data, struct aud_port *port_from, struct aud_port *port_to)
{
    int i;
    bool have_sig;
    struct aud_module *module_from = port_from->module;
    struct aud_module *module_to = port_to->module;

    if (AUD_DATA_TYPE (data) != type_pcm)
        return 0;

    have_sig = false;
#define SAMPLES_TO_CHECK        (8*8)
    for (i = 0; i < SAMPLES_TO_CHECK && i * 4 < data->size; i++)
    {
        int *sample;

        sample = (void *) (data->data + i * 4);
        if (*sample < -silence_noise || *sample > silence_noise)
        {
            have_sig = true;
            break;
        }
    }

    if (port_from->flag & AUD_PORT_HAVE_BEEP)
    {
        if (!have_sig)
        {
            logm_message ("  no signal. %20s.%d -> %20s.%d\n",
                module_from->name, port_from->number, module_to->name, port_to->number);
            port_from->flag &= ~AUD_PORT_HAVE_BEEP;
        }
    }
    else
    {
        if (have_sig)
        {
            logm_message ("have signal. %20s.%d -> %20s.%d\n",
                module_from->name, port_from->number, module_to->name, port_to->number);
            port_from->flag |= AUD_PORT_HAVE_BEEP;
        }
    }

    return 0;
}

static int aud_module_chain_locked (struct aud_port *port, struct aud_data *data);
static int foreach_down_peer_push_data (void *arg, void *node_data)
{
    struct aud_data *data = arg;
    struct aud_port *peer = node_data;
    struct aud_port *port = peer->up_peer;

    aud_mutex_lock (&peer->stream_lock);
    aud_link_node_unlock (&peer->down_peer_node);

    debug ("%s.%s%d : write to %d bytes to %s.%s%d\n", port->module->name,
        port->flag & AUD_PORT_OUTPUT ? "out" : "in", port->number,
        data->size, peer->module->name, peer->flag & AUD_PORT_OUTPUT ? "out" : "in", peer->number);

    if (do_check_beep)
        check_beep (data, port, peer);

    aud_module_chain_locked (peer, aud_data_get (data));
    aud_mutex_unlock (&peer->stream_lock);

    if (AUD_PORT_IS_DISABLED (peer))
        aud_thread_yield ();

    return 0;
}

/* event: transfer full */
int aud_port_push_event (struct aud_port *port, struct aud_event *event)
{
    struct aud_port *peer;

    if (!port)
    {
        debug ("no port.\n");
        if (event)
            aud_event_put (event);
        return -1;
    }

    if (!event)
    {
        debug ("no event\n");
        return -1;
    }

    if (AUD_EVENT_IS_SYNC (event))
        return add_pending_obj (port, &event->object);

    if (AUD_PORT_IS_OUTPUT (port))
    {
        aud_mutex_lock (&port->async_down_lock);
        aud_link_foreach_node (&port->down_peer_root, event, foreach_down_peer_push_event);
        aud_mutex_unlock (&port->async_down_lock);
    }
    else
    {
        aud_mutex_lock (&port->async_up_lock);
        peer = port->up_peer;
        if (peer)
            aud_module_event (peer->module, peer, aud_event_get (event));
        aud_mutex_unlock (&port->async_up_lock);
    }

    aud_event_put (event);

    return 0;
}

static int foreach_push_sync_event (struct aud_port *port, struct aud_event *event)
{
    struct aud_module *module = port->module;

    /* before push event */
    switch (event->type)
    {
        case AUD_EVENT_TYPE_DISCONNECT:
            if ((port->flag & AUD_PORT_DISABLED) == 0)
            {
                info ("last disconnect done event on %s.output%d\n", port->module->name,
                    port->number);

                aud_link_node_unlock (&port->module_node);
                aud_event_put (event);
                // no more propagate
                return 0;
            }
            break;

        case AUD_EVENT_TYPE_FLUSH:
            info ("flush event on %s. output%d\n", port->module->name, port->number);

            aud_mutex_lock (&port->check_free_mutex);
            port->flushing = 0;
            aud_mutex_unlock (&port->check_free_mutex);
            break;

        default:
            break;
    }

    aud_mutex_lock (&port->stream_lock);
    aud_link_node_unlock (&port->module_node);

    add_pending_obj_locked (port, &event->object);

    if (module->othread)
    {
        aud_cond_signal (module->othread_kick);
    }
    else if (module->impl->flag & AUD_IMPL_HAVE_OUTPUT_THREAD)
    {
        /* TODO:
         * fader, mixer 등 output thread 를 가지는 경우 output thread 에서 동기화
         * 된 event 를 처리해야 함.
         * output thread 가 쉬고 있는 경우 pending event 가 즉시 처리 안되거나 아예
         * 처리 안되는 경우가 생길 수 있음.
         */
    }
    else
        aud_port_sync_locked (port);

    /* after push event */
    switch (event->type)
    {
        case AUD_EVENT_TYPE_DISCONNECT:
            if (port->flag & AUD_PORT_DISABLED)
            {
                info ("disconnect done event on %s.output%d\n", port->module->impl->name,
                    port->number);
                port->flag &= ~AUD_PORT_DISABLED;

                aud_mutex_lock (&port->check_free_mutex);
                port->flushing = 0;
                aud_mutex_unlock (&port->check_free_mutex);
            }
            break;

        default:
            break;
    }
    aud_mutex_unlock (&port->stream_lock);

    return 0;
}

static int foreach_push_event (void *arg, void *data)
{
    struct aud_event *event = arg;
    struct aud_port *port = data;
    struct aud_port *peer;

    if (!event)
    {
        debug ("no event\n");
        aud_link_node_unlock (&port->module_node);
        return -1;              /* stop foreach loop */
    }

    event = aud_event_get (event);
    trace ("push event %s.%d %s\n", port->module->name, port->number, aud_event_name (event));

    if (AUD_EVENT_IS_SYNC (event))
    {
        return foreach_push_sync_event (port, event);
    }

    if (AUD_PORT_IS_OUTPUT (port))
    {
        switch (event->type)
        {
            case AUD_EVENT_TYPE_DISCONNECT:
                info ("disconnect event on %s.%d\n", port->module->name, port->number);
                port->flag |= AUD_PORT_DISABLED;

                aud_mutex_lock (&port->check_free_mutex);
                port->flushing = 1;
                aud_cond_signal (&port->check_free_cond);
                aud_mutex_unlock (&port->check_free_mutex);
                aud_module_unblock (port->module);
                break;

            case AUD_EVENT_TYPE_FLUSH:
                info ("flush event on %s.%d", port->module->name, port->number);

                aud_mutex_lock (&port->check_free_mutex);
                port->flushing = 1;
                aud_cond_signal (&port->check_free_cond);
                aud_mutex_unlock (&port->check_free_mutex);
                aud_module_unblock (port->module);
                break;

            default:
                break;
        }

        aud_mutex_lock (&port->async_down_lock);
        aud_link_node_unlock (&port->module_node);

        aud_link_foreach_node (&port->down_peer_root, event, foreach_down_peer_push_event);
        aud_mutex_unlock (&port->async_down_lock);
    }
    else
    {
        aud_mutex_lock (&port->async_up_lock);
        aud_link_node_unlock (&port->module_node);

        peer = port->up_peer;
        if (peer)
            aud_module_event (peer->module, peer, aud_event_get (event));
        aud_mutex_unlock (&port->async_up_lock);
    }

    aud_event_put (event);

    return 0;
}

/* event: transfer full */
int aud_module_push_event (struct aud_module *module, int out_port_num, struct aud_event *event)
{
    struct aud_port *out_port;

    if (!event)
    {
        debug ("no event\n");
        return -1;
    }

    out_port = aud_module_get_output (module, out_port_num);
    if (!out_port)
    {
        debug ("no output port %d on %s\n", out_port_num, module->name);
        aud_event_put (event);
        return -1;
    }

    foreach_push_event (event, out_port);
    aud_event_put (event);

    return 0;
}

/* out_port_num: -1 for all port sync */
int aud_module_sync (struct aud_module *module, int out_port_num)
{
    struct aud_port *out_port;

    if (out_port_num >= 0)
    {
        out_port = aud_module_get_output (module, out_port_num);
        if (!out_port)
        {
            debug ("no output port %d on %s\n", out_port_num, module->impl->name);
            return 0;
        }

        foreach_sync (NULL, out_port);
        return 0;
    }

    aud_link_foreach_node (&module->output_port_root, NULL, foreach_sync);

    return 0;
}

static int aud_port_sync_locked (struct aud_port *port)
{
    int i;

    trace ("sync port%d of %s\n", port->number, port->module->name);

    /* chain to connectid module port */
    for (i = 0; i < port->pending_obj_num; i++)
    {
        struct aud_object *obj = port->pending_objs[i];

        trace ("obj %p, type %08x\n", obj, obj->type);
        if (obj->type == AUD_OBJECT_TYPE_DATA)
        {
            struct aud_data *data = (struct aud_data *) obj;

            port->passed += data->size;
            aud_link_foreach_node (&port->down_peer_root, data, foreach_down_peer_push_data);
        }
        else if (obj->type == AUD_OBJECT_TYPE_EVENT)
        {
            struct aud_event *event = (struct aud_event *) obj;

            aud_link_foreach_node (&port->down_peer_root, event, foreach_down_peer_push_event);
        }
    }

    aud_mutex_lock (&port->check_free_mutex);
    /* copy to connected legacy buffer */
    if (port->legacy_buf)
    {
        for (i = 0; !port->flushing && i < port->pending_obj_num; i++)
        {
            struct aud_object *obj = port->pending_objs[i];
            void *buf_data = NULL;
            unsigned int buf_size = 0;
            ADEC_AU_INFO_T aui = { };

            trace ("write to legacy. obj %p, type %08x\n", obj, obj->type);
            /* determine data pointer and size */
            if (obj->type == AUD_OBJECT_TYPE_DATA)
            {
                struct aud_data *data = (struct aud_data *) obj;

                switch (AUD_DATA_TYPE (data))
                {
                    case type_pcm:
                        aui.dataType = AUDIO_DATA_TYPE_PCM;
                        if (port->current_first)
                        {
                            aui.acmod = aud_event_value_get_int (port->current_first, "acmod", 0);
                        }
                        break;
                    case type_es:
                        aui.dataType = AUDIO_DATA_TYPE_ES;
                        break;
                    case type_meta:
                        aui.dataType = AUDIO_DATA_TYPE_META;
                        break;
                    default:
                        error ("unknown data type (%d). set default PCM type\n",
                            AUD_DATA_TYPE (data));
                        aui.dataType = AUDIO_DATA_TYPE_PCM;
                        break;
                }
                aui.index = AUD_DATA_INDEX (data);
                aui.timestamp = AUD_DATA_TS (data);
                aui.timestamp64 = AUD_DATA_TS64 (data);
                buf_data = data->data;
                buf_size = data->size;
            }
            else if (obj->type == AUD_OBJECT_TYPE_EVENT)
            {
                struct aud_event *event = (struct aud_event *) obj;

                aui.dataType = AUDIO_DATA_TYPE_EVENT;
                buf_data = aud_event_serialize (event, &buf_size);
            }

            if (buf_size <= 0)
            {
                error ("no data, type %08x, size %d from %s\n", obj->type, buf_size,
                    port->module->name);
                break;
            }

            /* check buffer free size */
            if (!port->flushing)
            {
                int free_size;

                free_size = port->legacy_buf->get_free_size (port->legacy_buf);
                while (free_size < buf_size)
                {
                    debug ("%s.%s%d : wait.. %d bytes. free %d\n", port->module->name,
                        port->flag & AUD_PORT_OUTPUT ? "out" : "in", port->number, buf_size,
                        free_size);
                    aud_cond_wait (&port->check_free_cond, &port->check_free_mutex);

                    if (port->flushing)
                        break;

                    free_size = port->legacy_buf->get_free_size (port->legacy_buf);
                }
            }

            if (!port->flushing)
            {
                /* write to buffer */
                debug ("%s.%s%d : write to legacy %d bytes\n", port->module->name,
                    port->flag & AUD_PORT_OUTPUT ? "out" : "in", port->number, buf_size);
                port->legacy_buf->insert_au (buf_data, buf_size, &aui, port->legacy_buf);
            }
            else
            {
                info ("%s.%s%d : flushing...\n",
                    port->module->name, port->flag & AUD_PORT_OUTPUT ? "out" : "in", port->number);
            }

            if (obj->type == AUD_OBJECT_TYPE_EVENT)
                free (buf_data);
        }
    }
    aud_mutex_unlock (&port->check_free_mutex);

    /* free all objects */
    for (i = 0; i < port->pending_obj_num; i++)
        aud_object_put (port->pending_objs[i]);

    port->pending_obj_num = 0;
    trace ("sync done.\n");

    return 0;
}

/* not thread safe */
int aud_port_sync (struct aud_port *port)
{
    int ret;

    aud_mutex_lock (&port->stream_lock);
    trace ("sync port%d of %s\n", port->number, port->module->name);
    ret = aud_port_sync_locked (port);
    aud_mutex_unlock (&port->stream_lock);

    return ret;
}

/* not thread safe */
int aud_port_check_legacy (struct aud_port *port)
{
    aud_mutex_lock (&port->check_free_mutex);
    aud_cond_signal (&port->check_free_cond);
    aud_mutex_unlock (&port->check_free_mutex);

    return 0;
}

struct aud_module *aud_module_constructor (struct aimc *imc, struct aud_module_impl *impl,
    unsigned int uid, const char *param)
{
    struct aud_module *new_module;

    new_module = ADEC_CALLOC (NULL, impl->instance_size, struct aud_module);
    if (!new_module)
    {
        error ("Oops\n");
        return NULL;
    }
    new_module->name = audutil_strdup_printf ("%s_%08x", impl->name, uid);
    new_module->uid = uid;
    new_module->aimc = imc;
    new_module->impl = impl;
    new_module->log_mask = impl->initial_log_mask;
    aud_mutex_init (&new_module->prop_access_lock);
    aud_cond_init (&new_module->block_cond);
    aud_mutex_init (&new_module->block_mutex);

    aud_link_root_init (&new_module->output_port_root);
    aud_link_root_init (&new_module->input_port_root);
    link_add (&(new_module->impl->instances), &(new_module->instance_link));

    if (impl->constructor)
        impl->constructor (new_module, imc, param);
    info ("new module created. %s\n", new_module->name);

    return new_module;
}

static void aud_module_del_output_ports (struct aud_module *module)
{
    struct aud_port *port;

    info ("%s output ports will be deleted", module->name);

    aud_link_foreach (&module->output_port_root, port)
    {
        if (!aud_link_root_empty (&port->down_peer_root))
            error ("output port%d of %s still has down peer\n", port->number, module->name);

        aud_link_del_locked (&port->module_node);
        del_output_port (port);
    }
    aud_link_foreach_end (&module->output_port_root);

    info ("%s output port(s) deleted", module->name);
}

static int disconnect_input_port (void *arg, void *data)
{
    struct aud_port *in_port = data;
    struct aud_port *out_port = in_port->up_peer;

    aud_link_node_unlock (&in_port->module_node);

    if (out_port)
        aud_module_disconnect (out_port, in_port);

    return 0;
}

static int disconnect_output_port (void *arg, void *data)
{
    struct aud_port *out_port = data;

    aud_link_node_unlock (&out_port->module_node);

    aud_link_foreach_node (&out_port->down_peer_root, NULL, disconnect_input_port);
    return 0;
}

void aud_module_destructor (struct aud_module *module)
{
    int i;
    struct aud_module_property *prop = module->impl->prop;

    info ("destroy %s\n", module->name);
    aimc_clear_named_event_on_uid (module->aimc, module->uid);

    /* disconnect all connected input/output port */
    aud_link_foreach_node (&module->input_port_root, NULL, disconnect_input_port);
    aud_link_foreach_node (&module->output_port_root, NULL, disconnect_output_port);

    /* impl 내부에서 input/output port 에 대한 포인터를 갖고 있을 수 있다. 먼저
     * impl->destructor() 를 호출 후 impl 내부 동작을 모두 멈춘 후 input/output
     * port 를 삭제한다. */
    if (module->impl->destructor)
        module->impl->destructor (module);

    if (!aud_link_root_empty (&module->input_port_root))
        error ("input port(s) still available on %s\n", module->name);

    aud_module_del_output_ports (module);

    for (i = 0; prop + i && (prop[i].name != NULL); i++)
    {
        if (prop[i].type == param_type_str)
        {
            char **ptr_string = (char **) ((char *) module + prop[i].offset);
            if (*ptr_string)
            {
                free (*ptr_string);
                *ptr_string = NULL;
            }
        }
        else if (prop[i].type == param_type_data)
        {
            void **ptr_data = (void **) ((char *) module + prop[i].offset);
            if (*ptr_data)
            {
                free (*ptr_data);
                *ptr_data = NULL;
            }
        }
    }

    link_del (&module->instance_link);
    free (module->name);
    ADEC_FREE (NULL, module);
}

struct aud_port *aud_module_get_input (struct aud_module *module, unsigned int number)
{
    struct aud_port *port;

    return aud_link_get (&module->input_port_root, port, port->number == number);
}

struct aud_port *aud_module_get_output (struct aud_module *module, unsigned int number)
{
    struct aud_port *port;

    return aud_link_get (&module->output_port_root, port, port->number == number);
}

struct aud_port *aud_module_get_input_port (struct aud_module *module, unsigned int number)
{
    struct aud_port *port;

    port = aud_module_get_input (module, number);
    if (port)
        aud_link_node_unlock (&port->module_node);

    return port;
}

struct aud_port *aud_module_get_output_port (struct aud_module *module, unsigned int number)
{
    struct aud_port *port;

    port = aud_module_get_output (module, number);
    if (port)
        aud_link_node_unlock (&port->module_node);

    return port;
}

int aud_module_check_legacy_output (struct aud_module *module, unsigned int number)
{
    struct aud_port *port;

    port = aud_module_get_output (module, number);
    if (!port)
        return -1;

    aud_mutex_lock (&port->check_free_mutex);
    aud_cond_signal (&port->check_free_cond);
    aud_mutex_unlock (&port->check_free_mutex);

    aud_link_node_unlock (&port->module_node);

    return 0;
}

int aud_module_have_input (struct aud_module *module, unsigned int number)
{
    struct aud_port *port;

    port = aud_link_get (&module->input_port_root, port, port->number == number);

    if (port)
        aud_link_node_unlock (&port->module_node);

    return ! !port;
}

int aud_module_have_output (struct aud_module *module, unsigned int number)
{
    struct aud_port *port;

    port = aud_link_get (&module->output_port_root, port, port->number == number);

    if (port)
        aud_link_node_unlock (&port->module_node);

    return ! !port;
}

struct aud_port *aud_module_new_input_port (struct aud_module *module, unsigned int number)
{
    struct aud_port *port;

    if (aud_module_have_input (module, number))
    {
        error ("module(%s) have already input port %d\n", module->name, number);
        return NULL;
    }

    port = ADEC_CALLOC (NULL, sizeof (struct aud_port), void);
    if (!port)
    {
        error ("no mem\n");
        return NULL;
    }
    port->number = number;
    port->module = module;
    aud_link_node_init (&port->module_node, port);
    aud_link_node_init (&port->down_peer_node, port);
    link_init (&port->starter_link);
    aud_mutex_init (&port->stream_lock);
    aud_mutex_init (&port->async_down_lock);
    aud_mutex_init (&port->async_up_lock);
    aud_link_add_tail (&module->input_port_root, &port->module_node);

    info ("new input port%d, %p, on %p(%s)\n", number, port, module, module->name);

    return port;
}

struct aud_port *aud_module_new_output_port (struct aud_module *module, unsigned int number)
{
    struct aud_port *port;

    if (aud_module_have_output (module, number))
    {
        error ("module(%s) have already output port %d\n", module->name, number);
        return NULL;
    }

    port = ADEC_CALLOC (NULL, sizeof (struct aud_port), void);
    if (!port)
    {
        error ("no mem\n");
        return NULL;
    }
    port->number = number;
    port->module = module;
    port->flag |= AUD_PORT_OUTPUT;
    aud_link_node_init (&port->module_node, port);
    aud_link_root_init (&port->down_peer_root);
    link_init (&port->starter_link);
    aud_mutex_init (&port->stream_lock);
    aud_mutex_init (&port->async_down_lock);
    aud_mutex_init (&port->async_up_lock);
    aud_mutex_init (&port->check_free_mutex);
    aud_cond_init (&port->check_free_cond);

    aud_link_add_tail (&module->output_port_root, &port->module_node);
    info ("new output port%d, %p, on %p(%s)\n", number, port, module, module->name);

    return port;
}

static void del_input_port (struct aud_port *port)
{
    struct aud_module *module = port->module;

    info ("delete input port%d, %p, on %p(%s)\n", port->number, port, module, module->name);

    aud_mutex_lock (&port->stream_lock);
    aud_mutex_lock (&port->async_down_lock);
    if (port->current_first)
        aud_event_put (port->current_first);
    ADEC_FREE (NULL, port);
}

void aud_module_del_input_port (struct aud_module *module, unsigned int number)
{
    struct aud_port *port;
    int done = 0;

    aud_link_foreach (&module->input_port_root, port)
    {
        if (port->number == number)
        {
            aud_link_del_locked (&port->module_node);
            done = 1;
            break;
        }
    }
    aud_link_foreach_end (&module->input_port_root);

    if (!done)
        error ("module(%s) have no input port %d\n", module->name, number);
    else
        del_input_port (port);
}

/* port 를 module->output_port_root list 에서 삭제하고 난 다음 현재 함수를 호출한다.
 *
 * _chain() 등에서 동작중인 thread 가 멈출때까지 기다린 후 output port 가 가지는
 * 추가적인 자료구조를 파기한다.
 *
 * _chain(), _event() 등을 통한 object 가 A.0 -> B.0 으로 전달될 때의 mutex 사용 순서는 다음과 같다.
 *
 *  +--------------------------------------------------> time
 *  |
 *  |  A module->output_port_root.lock                   at aud_module_chain_locked() or
 *  |  =====                                                aud_module_sync()
 *  |
 *  |      A.0 port->module_node.lock                    at aud_link_foreach_node()
 *  |      =====
 *  |
 *  |          A.0 port->stream_lock                     at foreach_sync()
 *  |          ========================================
 *  |
 *  |              A.0 port->down_peer_root.lock         at aud_port_sync_locked()
 *  |              =====
 *  |
 *  |                  B.0 peer->down_peer_nood.lock     at aud_link_foreach_node()
 *  |                  =====
 *  |
 *  |                      B.0 peer->stream_lock         at foreach_down_peer_push_data() or
 *  |                      ============================     foreach_down_peer_push_event()
 *  V
 *  call depth
 */
static void del_output_port (struct aud_port *port)
{
    struct aud_module *module = port->module;

    info ("delete output port%d, %p, on %p(%s)\n", port->number, port, module, module->impl->name);
    if (port->starter)
        aud_starter_del_port (port->starter, port);

    /* wait running _chain() or _event() */
    aud_link_node_lock (&port->module_node);
    aud_mutex_lock (&port->stream_lock);
    aud_mutex_lock (&port->async_down_lock);
    aud_link_node_unlock (&port->module_node);

    aud_mutex_lock (&port->async_up_lock);
    aud_mutex_unlock (&port->async_up_lock);
    aud_mutex_unlock (&port->async_down_lock);
    aud_mutex_unlock (&port->stream_lock);

    /* clear pending objects */
    if (port->pending_objs)
    {
        int i;

        info ("free %d pending objs\n", port->pending_obj_num);
        for (i = 0; i < port->pending_obj_num; i++)
        {
            info ("%d type %08x, user %d\n", i,
                port->pending_objs[i]->type, port->pending_objs[i]->user);
            aud_object_put (port->pending_objs[i]);
        }

        free (port->pending_objs);
    }
    if (port->current_first)
        aud_event_put (port->current_first);
    ADEC_FREE (NULL, port);
}

void aud_module_del_output_port (struct aud_module *module, unsigned int number)
{
    struct aud_port *port;
    int done = 0;

    aud_link_foreach (&module->output_port_root, port)
    {
        if (port->number == number)
        {
            aud_link_del_locked (&port->module_node);
            done = 1;
            break;
        }
    }
    aud_link_foreach_end (&module->output_port_root);

    if (!done)
        error ("module(%s) have no output port %d\n", module->impl->name, number);
    else
        del_output_port (port);
}

void aud_module_disconnect (struct aud_port *out_port, struct aud_port *in_port)
{
    struct aud_module *out_module = out_port->module;
    struct aud_module *in_module = in_port->module;
    int peer_count;

    info ("module disconnect %s.%d -> %s.%d\n",
        out_module->name, out_port->number, in_module->name, in_port->number);

    peer_count = aud_link_node_count (&out_port->down_peer_root);
    if (peer_count == 1 && out_module->impl->deleting_port)
    {
        info ("deleting output %s.%d\n", out_module->name, out_port->number);
        out_module->impl->deleting_port (out_module, out_port);
    }

    aud_module_unblock (in_module);
    aud_module_unblock (out_module);

    /* send disconnect event */
    info ("send disconnect event..\n");
    aud_module_event (in_port->module, in_port, aud_event_new_disconnect ());

    /* make sure no one access the port */
    aud_link_del (&in_port->down_peer_node);

    /* make sure no one access the port */
    aud_link_node_lock (&in_port->down_peer_node);
    aud_mutex_lock (&in_port->stream_lock);
    aud_mutex_lock (&in_port->async_down_lock);
    aud_link_node_unlock (&in_port->down_peer_node);

    aud_mutex_lock (&in_port->async_up_lock);
    in_port->up_peer = NULL;
    aud_mutex_unlock (&in_port->async_up_lock);
    aud_mutex_unlock (&in_port->async_down_lock);
    aud_mutex_unlock (&in_port->stream_lock);

    aud_module_event (in_port->module, in_port, aud_event_new_disconnect_sync ());

    aud_link_del (&in_port->module_node);
    del_input_port (in_port);
}

/* event: tranfer full */
int aud_module_propagate_event (struct aud_module *module, struct aud_event *event)
{
    struct aud_link_root *root_link;

    if (AUD_EVENT_IS_DOWNWARD (event))
        root_link = &module->output_port_root;
    else
        root_link = &module->input_port_root;

    aud_link_foreach_node (root_link, event, foreach_push_event);
    aud_event_put (event);

    return 0;
}

static int foreach_sync (void *arg, void *data)
{
    struct aud_port *port = data;

    aud_mutex_lock (&port->stream_lock);
    trace ("sync %s.%d\n", port->module->impl->name, port->number);
    aud_link_node_unlock (&port->module_node);

    aud_port_sync_locked (port);
    aud_mutex_unlock (&port->stream_lock);

    return 0;
}

static int adjust_thread_priority (struct aud_module *module)
{
    if (module->thread_priority)
    {
        int pri;

        pri = aud_thread_get_priority ();
        info ("change thread priority %d to %d\n", pri, pri + module->thread_priority);

        aud_thread_set_priority (pri + module->thread_priority);
        module->thread_priority = 0;
    }

    return 0;
}

static int aud_module_chain_locked (struct aud_port *port, struct aud_data *data)
{
    int ret;
    struct aud_module *module = port->module;

    aud_mutex_lock (&module->block_mutex);
    if (module->block_module)
    {
        info ("%s : blocked.. goto sleep\n", module->name);
        aud_cond_wait (&module->block_cond, &module->block_mutex);
        info ("%s : awaken from block!!\n", module->name);
    }
    aud_mutex_unlock (&module->block_mutex);

    debug ("data index %6d, size %4d, timestamp %6u, to %s\n", AUD_DATA_INDEX (data),
        data->size, AUD_DATA_TS (data), module->impl->name);
    if (AUD_PORT_IS_DISABLED (port))
    {
        debug ("port disconnecting.\n");
        aud_data_put (data);
        return -1;
    }

    if (port->throwing)
    {
        debug ("data index %6d, Throwing...%s\n", AUD_DATA_INDEX (data), module->impl->name);
        aud_data_put (data);
        return -1;
    }

    if (!port->current_first)
    {
        struct aud_event *e = NULL;

        adjust_thread_priority (module);

        info ("chain without first at input%d of %s. get first event from up_peer..\n",
            port->number, module->impl->name);
        if (port->up_peer && port->up_peer->current_first)
            e = aud_event_get (port->up_peer->current_first);
        if (!e)
        {
            warn ("no first at up_peer. make new\n");
            e = aud_event_new_first ();
            if (!e)
            {
                error ("NULL e.\n");
                return -1;
            }
        }

        port->current_first = e;
        module->impl->event (module, port, aud_event_get (e));
    }

    port->passed += data->size;
    port->flag_work |= AUD_PORT_WORK_CHAIN;
#if 0 && (ADEC_OPT_CODE == CODE_DSP)
    {
        extern int aud_data_check_corruption (struct aud_data *data);
        if (aud_data_check_corruption (data) < 0)
        {
            error ("before chain() of %s\n", module->name);
            *(int *) NULL = 0;
        }
    }
#endif
    if (module->do_chain_profile)
    {
        unsigned long long start;

        start = aud_thread_cycle ();
        ret = module->impl->chain (port, data);
        module->chain_profile += aud_thread_cycle () - start;
    }
    else
        ret = module->impl->chain (port, data);
#if 0 && (ADEC_OPT_CODE == CODE_DSP)
    {
        extern int aud_data_check_corruption (struct aud_data *data);
        if (aud_data_check_corruption (NULL) < 0)
        {
            error ("after chain() of %s. data %p\n", module->name, data);
            *(int *) NULL = 0;
        }
    }
#endif
    port->flag_work &= ~AUD_PORT_WORK_CHAIN;

    if (!module->othread && !(module->impl->flag & AUD_IMPL_HAVE_OUTPUT_THREAD))
        aud_link_foreach_node (&module->output_port_root, NULL, foreach_sync);

    return ret;
}

int aud_module_chain (struct aud_port *port, struct aud_data *data)
{
    int ret;

    aud_mutex_lock (&port->stream_lock);
    ret = aud_module_chain_locked (port, data);
    aud_mutex_unlock (&port->stream_lock);

    return ret;
}

/* port can be NUL
 * event : transfer none
 */
static int aud_module_event_locked (struct aud_module *module, struct aud_port *port,
    struct aud_event *event)
{
    int ret;

    if (!module || !event)
    {
        error ("Oops. module %p, event %p.\n", module, event);
        return -1;
    }

    event = aud_event_get (event);
    if (port)
    {
        if (AUD_EVENT_IS_SYNC (event) || AUD_EVENT_IS_DOWNWARD (event))
        {
            /* nothing. aud_module_event() will lock stream_lock */
        }
        else
            aud_mutex_lock (&port->async_up_lock);
    }
    if (logm_enabled (commod, log_level_info))
    {
        char *str = aud_event_str (event);

        info ("event on %s %s\n", module->name, str ? str : "<null>");
        if (str)
            free (str);
    }

    if (port)
    {
        if (event->type != AUD_EVENT_TYPE_DISCONNECT && AUD_PORT_IS_DISABLED (port))
        {
            info ("port disconnecting.\n");
            aud_event_put (event);
            ret = -1;
            goto done;
        }

        /* set current port event */
        if (event->type == AUD_EVENT_TYPE_FIRST_AU)
        {
            if (port->current_first)
                aud_event_put (port->current_first);
            port->current_first = aud_event_get (event);

            adjust_thread_priority (module);
        }
        if (event->type == AUD_EVENT_TYPE_LAST_AU)
        {
            if (port->current_first)
            {
                aud_event_put (port->current_first);
                port->current_first = NULL;
            }
            else
                warn ("last without first.. at input%d of %s\n", port->number, module->impl->name);
        }
    }

    ret = module->impl->event (module, port, event);

  done:
    if (port)
    {
        if (AUD_EVENT_IS_SYNC (event) || AUD_EVENT_IS_DOWNWARD (event))
        {
            /* nothing. */
        }
        else
            aud_mutex_unlock (&port->async_up_lock);
    }

    return ret;
}

/* port can be NULL
 * event : transfer full
 */
int aud_module_event (struct aud_module *module, struct aud_port *port, struct aud_event *event)
{
    int ret;

    if (!event)
    {
        warn ("no event.\n");
        return -1;
    }

    if (port)
    {
        if (AUD_EVENT_IS_SYNC (event))
            aud_mutex_lock (&port->stream_lock);
        else if (AUD_EVENT_IS_DOWNWARD (event))
            aud_mutex_lock (&port->async_down_lock);
    }

    ret = aud_module_event_locked (module, port, event);

    if (port)
    {
        if (AUD_EVENT_IS_SYNC (event))
            aud_mutex_unlock (&port->stream_lock);
        else if (AUD_EVENT_IS_DOWNWARD (event))
            aud_mutex_unlock (&port->async_down_lock);
    }

    aud_event_put (event);
    return ret;
}

int aud_module_cmd (struct aud_module *module, unsigned int cmd,
    void *param, unsigned int param_len)
{
    info ("command %08X on %s\n", cmd, module->name);
    if (module->impl->cmd)
        return module->impl->cmd (module, cmd, param, param_len);
    else
        return aud_module_default_command (module, cmd, param, param_len);
}

static int set_prop (struct aud_module *module, const struct aud_module_property *prop,
    const char *data, unsigned int size)
{
    void *module_prop_offset = (void *) module + prop->offset;
    int ret;

    ret = 0;
    aud_mutex_lock (&module->prop_access_lock);
    if (prop->set)
    {
        info ("%s: set %s..\n", module->name, prop->name);
        ret = prop->set (module, prop, data, size);
        aud_mutex_unlock (&module->prop_access_lock);

        return ret;
    }

    if (prop->type == param_type_int)
    {
        int val = strtoul (data, NULL, 0);

        if (*(int *) module_prop_offset == val)
        {
            ret = -1;
            info ("%s: setting same value. ignore. %s: %d\n", module->name, prop->name, val);
        }
        else
        {
            *(int *) module_prop_offset = val;
            info ("%s: set %s=%d\n", module->name, prop->name, atoi (data));
        }
    }
    else if (prop->type == param_type_bool)
    {
        bool val;

        val = false;
        if (!strcmp (data, "true") || !strcmp (data, "yes") || !strcmp (data, "1"))
            val = true;

        if (*(bool *) module_prop_offset == val)
        {
            ret = -1;
            info ("%s: setting same value. ignore. %s: %s\n", module->name, prop->name,
                val ? "true" : "false");
        }
        else
        {
            *(bool *) module_prop_offset = val;
            info ("%s: set %s=%s\n", module->name, prop->name, val ? "true" : "false");
        }
    }
    else if (prop->type == param_type_str)
    {
        char **ptr_string = (char **) module_prop_offset;
        if (*ptr_string)
            free (*ptr_string);
        *ptr_string = strdup (data);
        info ("%s: set %s=%s\n", module->name, prop->name, *ptr_string);
    }
    else if (prop->type == param_type_data)
    {
        void **ptr_data = (void **) module_prop_offset;
        if (*ptr_data)
            free (*ptr_data);
        *ptr_data = malloc (size);
        if (*ptr_data)
            memcpy (*ptr_data, data, size);
        info ("%s: set %s=<data %p, size %d>\n", module->name, prop->name, *ptr_data, size);
    }
    else
    {
        error ("%s: unknown property type. %d\n", module->name, prop->type);
        ret = -1;
    }

    if (ret >= 0 && module->impl->prop_updated)
        module->impl->prop_updated (module, prop);
    aud_mutex_unlock (&module->prop_access_lock);

    return 0;
}

static int search_prop_set (struct aud_module *module, const struct aud_module_property *props,
    const char *name, const char *data, unsigned int size)
{
    int i;

    if (!props)
        return -1;

    for (i = 0; props + i && (props[i].name != NULL); i++)
        if (!strcmp (props[i].name, name) && (props[i].offset || props[i].set)
            && !(props[i].flag & AUD_PROP_RO))
            return set_prop (module, &props[i], data, size);

    return -1;
}

static int set_prop_list (struct aud_module *module, const char *name,
    const char *data, unsigned int size)
{
    struct aud_module_property *prop;

    if (module->impl->prop_list.next == NULL)
        return -1;

    for_each_link_entry (prop, &module->impl->prop_list, list)
    {
        if (!strcmp (prop->name, name))
        {
            if ((prop->offset || prop->set) && !(prop->flag & AUD_PROP_RO))
                return set_prop (module, prop, data, size);

            break;
        }
    }

    return -1;
}

static int set_log_level (struct aud_module *module, const struct aud_module_property *prop,
    const void *data, unsigned int size)
{
    char *str = (char *) data;
    int level = strtoul (str, NULL, 0);

    module->log_mask = (1U << level) - 1;
    noti ("%s: set log level %d(mask 0x%x)\n", module->name, level, module->log_mask);

    return 0;
}

static int set_block_module (struct aud_module *module, const struct aud_module_property *prop,
    const void *data, unsigned int size)
{
    bool val = false;

    if (!strcmp (data, "true") || !strcmp (data, "yes") || !strcmp (data, "1"))
        val = true;

    aud_mutex_lock (&module->block_mutex);
    if (val == module->block_module)
    {
        info ("setting same value. ignore. %s: %s\n", prop->name, val ? "true" : "false");
    }
    else
    {
        bool org_val = module->block_module;

        module->block_module = val;
        info ("%s: set block as %s\n", module->name, module->block_module ? "true" : "false");

        if (org_val == true && val == false)
        {
            info ("%s : unblock!\n", module->name);
            aud_module_unblock_locked (module);
        }
    }
    aud_mutex_unlock (&module->block_mutex);

    return 0;
}

static char *gets_log_level (struct aud_module *module, const struct aud_module_property *p)
{
    return audutil_strdup_printf ("0x%08x", module->log_mask);
}

static char *gets_chain_profile (struct aud_module *module, const struct aud_module_property *p)
{
    unsigned long long clk = module->chain_profile;
    module->chain_profile = 0;
    return audutil_strdup_printf ("%llu", clk);
}

static const struct aud_module_property aud_module_default_prop[] = {
    /* *INDENT-OFF* */
    { "thread-priority",        param_type_int,  offsetof (struct aud_module, thread_priority), },
    { "drop-output-data",       param_type_bool, offsetof (struct aud_module, drop_output_data), },
    { "drop-output-meta",       param_type_bool, offsetof (struct aud_module, drop_output_meta), },
    { "block-module",           param_type_bool, offsetof (struct aud_module, block_module), .set = set_block_module, },
    { "log-mask",               param_type_int,  offsetof (struct aud_module, log_mask), },
    { "log-level",              .set = set_log_level, .gets = gets_log_level },
    { "do-chain-profile",       param_type_bool, offsetof (struct aud_module, do_chain_profile), },
    { "chain-profile",          .gets = gets_chain_profile, .flag = AUD_PROP_RO, },
    { },
    /* *INDENT-ON* */
};

static int set_prop_single (struct aud_module *module, ImcCmdSetProp * prop_param)
{
    const char *name;
    void *data;
    unsigned int size;
    int i;
    int ret;
    int name_len;

    data = NULL;
    for (i = 0; i < prop_param->len; i++)
    {
        if (prop_param->str[i] == '=')
        {
            i++;
            data = &prop_param->str[i];
            size = prop_param->len - i;
            break;
        }
    }
    if (!data)
    {
        warn ("no =\n");
        return -1;
    }
    name = prop_param->str;
    name_len = i - 1;

    {
        char name_buf[name_len + 1];
        strncpy (name_buf, name, name_len);
        name_buf[name_len] = 0;

        ret = search_prop_set (module, module->impl->prop, name, data, size);
        if (ret < 0)
            ret = search_prop_set (module, aud_module_default_prop, name, data, size);
        if (ret < 0)
            ret = set_prop_list (module, name, data, size);

        if (ret < 0)
            warn ("no such property. name %s, on %s\n", name, module->name);
    }

    return -1;
}

#define DELIMITER "=\\"
/* 확실한 str buffer 에 대해서 len 을 INT_MAX 로 전달 할 수 있다. */
int aud_module_set_prop (struct aud_module *module, char *_str, int len)
{
    // parsing rules
    // <field> := module specific field
    // <value> := value of field
    // <prop> := <field>=<value>
    // \\ := separator between props

    char *str;
    int str_len;
    char *name;
    char *tmp;

    str_len = strnlen (_str, len);
    str = malloc (str_len + 1);
    if (!str)
    {
        error ("nomem.\n");
        return 0;
    }
    strncpy (str, _str, str_len + 1);
    str[str_len] = 0;

    name = strtok_r (str, DELIMITER, &tmp);
    while (name != NULL)
    {
        char *data;
        int ret;

        data = strtok_r (NULL, DELIMITER, &tmp);
        if (!data)
        {
            error ("no data for data. str %s\n", str);
            break;
        }

        ret = search_prop_set (module, module->impl->prop, name, data, 0);
        if (ret < 0)
            ret = search_prop_set (module, aud_module_default_prop, name, data, 0);
        if (ret < 0)
            ret = set_prop_list (module, name, data, 0);

        name = strtok_r (NULL, DELIMITER, &tmp);
    }

    free (str);

    return 0;
}

static const struct aud_module_property *search_prop_get (struct aud_module *module,
    const struct aud_module_property *prop, const char *name)
{
    int i;

    if (!prop)
        return NULL;

    for (i = 0; prop[i].name != NULL; i++)
    {
        if (!strcmp (prop[i].name, name))
            return prop + i;
    }

    return NULL;
}

int aud_module_get_prop (struct aud_module *module, const char *name)
{
    const struct aud_module_property *prop;
    int value = 0;

    prop = search_prop_get (module, module->impl->prop, name);
    if (!prop)
    {
        prop = search_prop_get (module, aud_module_default_prop, name);
        if (!prop)
        {
            struct aud_module_property *now;

            if (module->impl->prop_list.next == NULL)
                return -1;

            for_each_link_entry (now, &module->impl->prop_list, list)
            {
                if (!strcmp (now->name, name))
                {
                    prop = now;
                    break;
                }
            }

            if (!prop)
            {
                error ("unknown prop. %s\n", name);
                return -1;
            }
        }
    }

    if (prop->geti)
    {
        value = prop->geti ((void *) module, prop);
        info ("%s: %d\n", prop->name, value);
    }
    else if (prop->gets)
    {
        error ("gets() not supported. %s at %s\n", name, module->name);
        return -1;
    }
    else
    {
        void *module_prop_offset;

        module_prop_offset = (void *) module + prop->offset;
        if (prop->type == param_type_int)
        {
            value = *(int *) module_prop_offset;
            info ("%s(offset:%d): %d\n", prop->name, prop->offset, value);
        }
        else if (prop->type == param_type_bool)
        {
            value = *(bool *) module_prop_offset;
            info ("%s(offset:%d): %d\n", prop->name, prop->offset, value);
        }
        else if (prop->type == param_type_str)
        {
            info ("%s(offset:%d): %s\n", prop->name, prop->offset, *(char **) module_prop_offset);
        }
    }

    return value;
}

static char *prop_str (struct aud_module *module, const struct aud_module_property *prop,
    const char *fmt, char *str, unsigned int *off)
{
    void *module_prop_offset = (void *) module + prop->offset;
    char *val_str = NULL;

    if (prop->gets)
    {
        val_str = prop->gets (module, prop);
    }
    else
    {
        if (prop->type == param_type_int)
        {
            int value;
            value = *(int *) module_prop_offset;
            val_str = audutil_strdup_printf ("(int)%d", value);
        }
        else if (prop->type == param_type_bool)
        {
            bool value;
            value = *(bool *) module_prop_offset;
            val_str = audutil_strdup_printf ("(bool)%s", value ? "true" : "false");
        }
        else if (prop->type == param_type_str)
        {
            char *value;
            value = *(char **) module_prop_offset;
            val_str = audutil_strdup_printf ("(str)%s", value ? value : "NULL");
        }
    }

    if (val_str)
    {
        str = audutil_append_printf (str, off, fmt, prop->name, val_str);
        free (val_str);
    }
    else
        str = audutil_append_printf (str, off, fmt, prop->name, "<unknown_type>");

    return str;
}

static char *proplist_str (struct aud_module *module, const struct aud_module_property *prop,
    const char *fmt, char *str, unsigned int *off)
{
    if (!prop)
        return str;

    while (prop->name)
    {
        str = prop_str (module, prop, fmt, str, off);

        prop++;
    }

    return str;
}

char *aud_module_prop_str (struct aud_module *module, const char *fmt /* "%s:%s\n" */ )
{
    char *str = NULL;
    unsigned int off = 0;
    struct aud_module_property *prop;

    str = proplist_str (module, aud_module_default_prop, fmt, str, &off);
    str = proplist_str (module, module->impl->prop, fmt, str, &off);

    if (module->impl->prop_list.next == NULL)
        return str;

    for_each_link_entry (prop, &module->impl->prop_list, list)
    {
        str = prop_str (module, prop, fmt, str, &off);
    }

    return str;
}

int aud_module_impl_add_prop (struct aud_module_impl *impl,
    const char *name, enum aud_module_prop_type type, int offset,
    int (*set) (struct aud_module * m, const struct aud_module_property * p, const void *data,
        unsigned int size), char *(*gets) (struct aud_module * m,
        const struct aud_module_property * p), unsigned int flags)
{
    struct aud_module_property *p;

    p = calloc (1, sizeof (*p));

    p->name = name;
    p->type = type;
    p->offset = offset;
    p->set = set;
    p->gets = gets;
    p->flag = flags;

    if (impl->prop_list.next == NULL)
        link_init (&impl->prop_list);
    link_add_tail (&impl->prop_list, &p->list);

    return 0;
}

static char *port_dot_desc (struct aud_port *port)
{
    char *add = NULL;
    unsigned int off = 0;
    unsigned int passed;

    passed = port->passed;
    port->passed = 0;
    add =
        audutil_append_printf (add, &off, "\npassed:%u\nflag:%08x%s%s\nflag_work:%08x\n",
        passed, port->flag, port->flushing ? ",flushing" : "", port->throwing ? ",throwing" : "",
        port->flag_work);

    if (port->legacy_buf && !skip_ext_dump)
    {
        struct _ADEC_BUF_T *buf = port->legacy_buf;

        add = audutil_append_printf (add, &off, "\nlegacy_buf:%d/%d(%d-%d), %d/%d(%d-%d)",
            buf->get_used_size (buf), buf->get_max_size (buf),
            buf->status.readOffset, buf->status.writeOffset,
            buf->get_au_cnt (buf), buf->get_max_au (buf),
            buf->status.readIndex, buf->status.writeIndex);
    }
    if (port->current_first)
    {
        char *es = aud_event_str2 (port->current_first, 16, ",\\l");
        if (es)
        {
            add = audutil_append_printf (add, &off, "\n%s\\l", es);
            free (es);
        }
    }
    if (port->starter && !skip_ext_dump)
    {
        struct _ADEC_BUF_T *buf = aud_starter_get_lbuf (port->starter);

        add = audutil_append_printf (add, &off, "\nstarter lbuf:%d/%d(%d-%d), %d/%d(%d-%d)",
            buf->get_used_size (buf), buf->get_max_size (buf),
            buf->status.readOffset, buf->status.writeOffset,
            buf->get_au_cnt (buf), buf->get_max_au (buf),
            buf->status.readIndex, buf->status.writeIndex);
    }

    return add;
}

int aud_module_default_dot (struct aud_module *module)
{
    struct aud_port *port;
    char *inst_add = aud_module_prop_str (module, "%16s=%s\\l");

    logm_message (" subgraph cluster_%s_%p {\n", module->name, module);
    logm_message ("  label=\"%s:%08x\";\n", module->impl->name, module->uid);
    logm_message ("  %s_props [label=\"%s\", style=dotted];\n", module->name,
        inst_add ? inst_add : "");
    if (inst_add)
        free (inst_add);

    aud_link_foreach (&module->input_port_root, port)
    {
        char *add = port_dot_desc (port);

        logm_message ("  %s_%p_in%x [label=\"in%x%s\", fillcolor=lightgrey];\n",
            module->name, port, port->number, port->number, add ? add : "");
        if (add)
            free (add);
    }
    aud_link_foreach_end (&module->input_port_root);
    aud_link_foreach (&module->output_port_root, port)
    {
        char *add = port_dot_desc (port);

        logm_message ("  %s_%p_out%x [label=\"out%x%s\", fillcolor=lightgrey];\n",
            module->name, port, port->number, port->number, add ? add : "");
        if (add)
            free (add);
    }
    aud_link_foreach_end (&module->output_port_root);
    logm_message (" }\n");

    return 0;
}

int aud_module_dot (struct aud_module *module)
{
    if (module->impl->dot)
        return module->impl->dot (module);
    else
        return aud_module_default_dot (module);
}

int aud_module_default_command (struct aud_module *module, unsigned int cmd,
    void *param, unsigned int param_len)
{
    int ret = 0;

    switch (cmd)
    {
        case ADEC_CMD_GET_PROP:
        {
            ImcCmdGetProp *cmdGetProp = (ImcCmdGetProp *) param;
            ret = aud_module_get_prop (module, cmdGetProp->name);
            break;
        }

        case ADEC_CMD_SET_PROP:
        {
            ImcCmdSetProp *cmdSetProp = (ImcCmdSetProp *) param;
            aud_module_set_prop (module, cmdSetProp->str, cmdSetProp->len);
            break;
        }

        case ADEC_CMD_SET_PROP_SINGLE:
            set_prop_single (module, param);
            break;

        case ADEC_CMD_ASYNC_EVENT:
        {
            info ("ADEC_CMD_ASYNC_EVENT received at %s\n", module->name);

            struct aud_event *event;

            event = aud_event_deserialize (param, param_len);
            if (event)
                aud_module_event (module, NULL, event);

            break;
        }

        case ADEC_CMD_SYNC:
            break;

        case ADEC_CMD_CONNECT_METADATA:
        case ADEC_CMD_SET_BASETIME:
            // Process command not registered in module
            info ("command not handled. %08x at %s\n", cmd, module->name);
            break;

        default:
            info ("command not handled. %08x(%s) at %s\n", cmd,
                IMC_CommandToString (cmd), module->name);
            ret = -1;
            break;
    }

    return ret;
}

/* port can be NULL */
int aud_module_default_event (struct aud_module *module, struct aud_port *port,
    struct aud_event *event)
{
    int ret;

    switch (event->type)
    {
        case AUD_EVENT_TYPE_START:
            aud_module_cmd (module, ADEC_CMD_START, NULL, 0);
            break;

        case AUD_EVENT_TYPE_STOP:
            aud_module_cmd (module, ADEC_CMD_STOP, NULL, 0);
            break;

        case AUD_EVENT_TYPE_MARK:
            info ("mark event with param size %d\n", event->param_size);
            aimc_raise_named_event (module->aimc, module->uid, "mark", event->param,
                event->param_size);
            break;

        case AUD_EVENT_TYPE_DISCONNECT:
            /* port cannot be NULL */
            if (!port)
            {
                error ("null port\n");
                break;
            }
            if (AUD_EVENT_IS_SYNC (event))
            {
                if (port->flag & AUD_PORT_DISABLED)
                {
                    info ("input%d of %sx. disconnect done.\n", port->number, module->name);
                    port->flag &= ~AUD_PORT_DISABLED;
                }
                else
                {
                    info ("input%d of %s. no more disconnecting.\n", port->number, module->name);
                    aud_event_put (event);
                    return 0;
                }
            }
            else
            {
                info ("disconnecting.\n");
                port->flag |= AUD_PORT_DISABLED;

                if (module->impl->disconnect_port)
                {
                    ret = module->impl->disconnect_port (module, port);
                    if (ret >= 0)
                    {
                        info ("disconnect event handled at input%d of %s\n",
                            port->number, module->name);
                        aud_event_put (event);
                        return 0;
                    }
                }
            }
            break;

        case AUD_EVENT_TYPE_FIRST_AU:
        {
            if (!port)
            {
                error ("null port\n");
                break;
            }
            info ("first event received at input%d of %s\n",
                port ? port->number : -1, module->name);
            break;
        }

        case AUD_EVENT_TYPE_LAST_AU:
        {
            if (!port)
            {
                error ("null port\n");
                break;
            }
            info ("last event received at input%d of %s\n", port ? port->number : -1, module->name);
            aimc_raise_named_event (module->aimc, module->uid, "last", NULL, 0);
            break;
        }

        case AUD_EVENT_TYPE_FLUSH:
        {
            struct aud_port *in_port;
            if (AUD_EVENT_IS_SYNC (event))
            {
                info ("(sync) flush event received:%s\n", module->name);
                aud_link_foreach (&module->input_port_root, in_port)
                {
                    aud_mutex_lock (&in_port->check_free_mutex);
                    in_port->throwing = 0;
                    aud_mutex_unlock (&in_port->check_free_mutex);
                }
                aud_link_foreach_end (&module->input_port_root);
                aimc_raise_named_event (module->aimc, module->uid, "flush_done", NULL, 0);
            }
            else
            {
                info ("(async) flush event received:%s\n", module->impl->name);
                aud_link_foreach (&module->input_port_root, in_port)
                {
                    aud_mutex_lock (&in_port->check_free_mutex);
                    in_port->throwing = 1;
                    aud_mutex_unlock (&in_port->check_free_mutex);
                }
                aud_link_foreach_end (&module->input_port_root);
                aimc_raise_named_event (module->aimc, module->uid, "flush_start", NULL, 0);
            }
            break;
        }

        default:
            break;
    }

    ret = aud_module_propagate_event (module, event);

    return ret;
}

static int othread_loop (void *param)
{
    struct aud_module *module = param;

    aud_mutex_lock (module->othread_lock);
    while (module->othread_running)
    {
        module->othread_callback (module, module->othread_callback_priv);

#if 0
        // give chance for others to run
        aud_mutex_unlock (module->othread_lock);
        aud_mutex_lock (module->othread_lock);
#endif
    }
    aud_mutex_unlock (module->othread_lock);

    return 0;
}

int aud_module_output_thread_create (struct aud_module *module,
    int (*callback) (struct aud_module * module, void *priv), void *callback_priv,
    struct aud_mutex *thread_lock, struct aud_cond *thread_cond)
{
    if (module->othread)
    {
        warn ("%s: output thread already running.\n", module->name);
        return -1;
    }

    module->othread_callback = callback;
    module->othread_callback_priv = callback_priv;
    module->othread_lock = thread_lock;
    module->othread_kick = thread_cond;
    module->othread_running = true;

    info ("%s: create output thread.\n", module->name);
    module->othread =
        aud_thread_create (module->name, 64 * 1024, THREAD_HIGH_PRIORITY, othread_loop, module);
    if (!module->othread)
    {
        warn ("%s: cannot make output thread.\n", module->name);
        return -1;
    }

    return 0;
}

int aud_module_output_thread_destroy (struct aud_module *module)
{
    if (!module->othread)
    {
        warn ("%s: output thread not running..\n", module->name);
        return -1;
    }

    aud_mutex_lock (module->othread_lock);
    info ("%s: stop output thread.\n", module->name);
    module->othread_running = false;
    aud_cond_signal (module->othread_kick);
    aud_mutex_unlock (module->othread_lock);

    aud_thread_destroy (module->othread);
    module->othread = NULL;

    return 0;
}

AUD_MOBJECT_DEFINE (module, base, struct aud_module_impl);

static int aud_object_class_init_module (struct aud_module_impl *impl)
{
    impl->initial_log_mask = 0x7;       // err, warn, noti

    link_init (&impl->instances);

    return 0;
}
