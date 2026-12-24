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
#include <stdarg.h>
#include <string.h>

#include "starter.h"

#include "util/utils.h"
#include "buffer/data.h"
#include "buffer/adec_buf.h"
#include "buffer/adec_au_info.h"
#include "module/module.h"
#include "common/adec_error.h"

#include "os/wrapper.h"
#include "common/log.h"

logm_define (modstart, log_level_noti);

#define trace(fmt,args...)      logm_trace(modstart,"starter%p, "fmt,s,##args)
#define debug(fmt,args...)      logm_debug(modstart,"starter%p, "fmt,s,##args)
#define info(fmt,args...)       logm_info(modstart,"starter%p, "fmt,s,##args)
#define noti(fmt,args...)       logm_noti(modstart,"starter%p, "fmt,s,##args)
#define warn(fmt,args...)       logm_warning(modstart,"starter%p, "fmt,s,##args)
#define error(fmt,args...)      logm_error(modstart,"starter%p, "fmt,s,##args)

struct aud_starter
{
    /* root link of struct aud_port::starter_link */
    struct link ports;
    struct aud_mutex ports_lock;

    struct aud_thread *thread;
    struct _ADEC_BUF_T *lbuf;
    char *name;

    int stop;
    struct aud_mutex thread_mutex;
    struct aud_cond thread_cond;
};

static int process_event (struct aud_starter *s, int size)
{
    struct aud_port *port;
    struct aud_event *e;
    unsigned char *data, *allocated;
    int readed;

    readed = 0;
    data = allocated = NULL;
    do
    {
        int cur_size;

        cur_size = size - readed;
        if (s->lbuf->read_data (&data, &cur_size, NULL, s->lbuf) != ADEC_ERR_NONE)
        {
            error ("%s: cannot read data. %d\n", s->name, size);
            return -1;
        }

        if (cur_size == size)
            break;

        if (!allocated)
            allocated = malloc (size);

        memcpy (allocated + readed, data, cur_size);

        if (s->lbuf->flush_data (cur_size, s->lbuf) != ADEC_ERR_NONE)
            error ("%s: cannot flush data. %d\n", s->name, cur_size);

        readed += cur_size;
        data = allocated;
    }
    while (readed < size);

    e = aud_event_deserialize (data, size);

    if (allocated)
        free (allocated);
    else
    {
        if (s->lbuf->flush_data (size, s->lbuf) != ADEC_ERR_NONE)
            error ("%s: cannot flush data. %d\n", s->name, size);
    }

    if (!e)
    {
        error ("%s: no event\n", s->name);
        return -1;
    }

    aud_mutex_lock (&s->ports_lock);
    for_each_link_entry (port, &s->ports, starter_link)
    {
        aud_module_event (port->module, NULL, aud_event_get (e));
    }
    aud_mutex_unlock (&s->ports_lock);
    aud_event_put (e);

    return 0;
}

static int process_data (struct aud_starter *s, ADEC_AU_INFO_T * aui)
{
    struct aud_port *port;
    struct aud_data *d;
    int readed;

    d = aud_data_new (aui->size);
    if (!d)
    {
        error ("%s: cannot allocate data.\n", s->name);
        return -1;
    }
    switch (aui->dataType)
    {
        case AUDIO_DATA_TYPE_PCM:
            AUD_DATA_TYPE (d) = type_pcm;
            break;
        case AUDIO_DATA_TYPE_ES:
            AUD_DATA_TYPE (d) = type_es;
            break;
        case AUDIO_DATA_TYPE_META:
            AUD_DATA_TYPE (d) = type_meta;
            break;
        default:
            error ("%s: unknown data type(%d). set default PCM type\n", s->name, aui->dataType);
            AUD_DATA_TYPE (d) = type_pcm;
            break;
    }
    AUD_DATA_INDEX (d) = aui->index;
    AUD_DATA_TS (d) = aui->timestamp;
    AUD_DATA_TS64 (d) = aui->timestamp64;

    readed = 0;
    while (readed < aui->size)
    {
        int cur_size;
        unsigned char *data;

        data = NULL;
        cur_size = aui->size - readed;
        if (s->lbuf->read_data (&data, &cur_size, NULL, s->lbuf) != ADEC_ERR_NONE)
        {
            error ("%s: cannot read data. %d\n", s->name, aui->size);
            aud_data_put (d);
            return -1;
        }

        debug ("%s: got %d\n", s->name, cur_size);
        memcpy (d->data + readed, data, cur_size);

        if (s->lbuf->flush_data (cur_size, s->lbuf) != ADEC_ERR_NONE)
            error ("%s: cannot flush data. %d\n", s->name, cur_size);

        readed += cur_size;
    }

    aud_mutex_lock (&s->ports_lock);
    for_each_link_entry (port, &s->ports, starter_link)
    {
        aud_port_push_data (port, aud_data_get (d));
        aud_port_sync (port);
    }
    aud_mutex_unlock (&s->ports_lock);
    aud_data_put (d);

    return 0;
}

static int process_buf (struct aud_starter *s)
{
    int offset;
    ADEC_AU_INFO_T aui;

    aui.size = 0;
    if (s->lbuf->get_current_info (&offset, &aui, s->lbuf) != ADEC_ERR_NONE)
    {
        error ("%s: cannot get AU info\n", s->name);
        return -1;
    }

    if (offset != 0)
        error ("au splited. offset %d\n", offset);

    debug ("%s: buffer type %d, size %d\n", s->name, aui.dataType, aui.size);
    if (aui.size > 0)
    {
        if (aui.dataType == AUDIO_DATA_TYPE_EVENT)
            process_event (s, aui.size);
        else
            process_data (s, &aui);
    }
    else
    {
        info ("%s: zero sized au.. type %d, flags 0x%08x\n", s->name, aui.dataType, aui.flags);
        s->lbuf->flush_data (0, s->lbuf);
    }
    debug ("%s: process done.\n", s->name);

    return 0;
}

static int starter_thread (void *param)
{
    struct aud_starter *s = param;

    while (1)
    {
        aud_mutex_lock (&s->thread_mutex);
        if (!s->stop)
        {
            if (s->lbuf->get_au_cnt (s->lbuf) <= 0)
            {
                trace ("%s: wait..\n", s->name);
                aud_cond_wait (&s->thread_cond, &s->thread_mutex);
            }
        }
        aud_mutex_unlock (&s->thread_mutex);

        if (s->stop)
        {
            info ("%s: stop\n", s->name);
            break;
        }

        process_buf (s);
    }

    return 0;
}

struct aud_starter *aud_starter_new (struct _ADEC_BUF_T *lbuf, const char *name_fmt, ...)
{
    struct aud_starter *s;
    va_list ap;

    s = calloc (1, sizeof (*s));
    if (!s)
    {
        error ("no mem\n");
        return NULL;
    }

    link_init (&s->ports);
    s->lbuf = lbuf;

    va_start (ap, name_fmt);
    s->name = audutil_strdup_vprintf (name_fmt, ap);
    va_end (ap);

    if (!s->name)
    {
        error ("no name\n");
        free (s);
        return NULL;
    }

    aud_cond_init (&s->thread_cond);
    aud_mutex_init (&s->thread_mutex);
    aud_mutex_init (&s->ports_lock);

    s->thread = aud_thread_create (s->name, 128 * 1024, THREAD_HIGH_PRIORITY, starter_thread, s);
    info ("%s: new starter.\n", s->name);

    return s;
}

void aud_starter_trigger (struct aud_starter *s)
{
    aud_mutex_lock (&s->thread_mutex);
    debug ("%s: trigger..\n", s->name);
    aud_cond_signal (&s->thread_cond);
    aud_mutex_unlock (&s->thread_mutex);
}

void aud_starter_stop (struct aud_starter *s)
{
    /* stop thread */
    aud_mutex_lock (&s->thread_mutex);
    info ("%s: stop starter.\n", s->name);
    s->stop = 1;
    aud_cond_signal (&s->thread_cond);
    aud_mutex_unlock (&s->thread_mutex);
}

void aud_starter_add (struct aud_starter *s, struct link *port)
{
    aud_mutex_lock (&s->ports_lock);
    link_add (&s->ports, port);
    aud_mutex_unlock (&s->ports_lock);
}

void aud_starter_add_port (struct aud_starter *s, struct aud_port *port)
{
    info ("%s: add port. %p\n", s->name, port);
    aud_mutex_lock (&s->ports_lock);
    link_add (&s->ports, &port->starter_link);
    port->starter = s;
    aud_mutex_unlock (&s->ports_lock);
}

void aud_starter_del_port (struct aud_starter *s, struct aud_port *port)
{
    /* stop thread */
    aud_mutex_lock (&s->ports_lock);
    info ("%s: del port. %p\n", s->name, port);
    link_del (&port->starter_link);
    port->starter = NULL;
    aud_mutex_unlock (&s->ports_lock);
}

struct _ADEC_BUF_T *aud_starter_get_lbuf (struct aud_starter *s)
{
    return s->lbuf;
}

void aud_starter_del (struct aud_starter *s)
{
    struct aud_port *port;

    debug ("%s: delete starter.\n", s->name);

    aud_mutex_lock (&s->ports_lock);
    for_each_link_entry (port, &s->ports, starter_link)
    {
        port->starter = NULL;
    }
    aud_mutex_unlock (&s->ports_lock);

    aud_thread_destroy (s->thread);
    info ("%s: thread deleted.\n", s->name);

    free (s->name);
    free (s);
}
