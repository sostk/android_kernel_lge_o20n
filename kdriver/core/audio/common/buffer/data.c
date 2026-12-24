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

#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "os/wrapper.h"

#include "data.h"

#include "util/utils.h"
#include "common/log.h"

logm_define (aud_bufdata, log_level_noti);

#define trace(fmt,args...)      logm_trace(aud_bufdata,fmt,##args)
#define debug(fmt,args...)      logm_debug(aud_bufdata,fmt,##args)
#define info(fmt,args...)       logm_info(aud_bufdata,fmt,##args)
#define noti(fmt,args...)       logm_noti(aud_bufdata,fmt,##args)
#define warn(fmt,args...)       logm_warning(aud_bufdata,fmt,##args)
#define error(fmt,args...)      logm_error(aud_bufdata,fmt,##args)

static aud_spinlock_t user_lock = AUD_SPINLOCK_INITIALIZER (user_lock);

struct aud_object *aud_object_get (struct aud_object *obj)
{
    aud_spin_lock_irqsave (&user_lock);
    obj->user++;
    aud_spin_unlock_irqrestore (&user_lock);

    return obj;
}

void aud_object_put (struct aud_object *obj)
{
    unsigned int cnt;
    bool error_double_free = false;

    aud_spin_lock_irqsave (&user_lock);

    if (obj->user == 0)
        error_double_free = true;

    obj->user--;
    cnt = obj->user;
    aud_spin_unlock_irqrestore (&user_lock);

    if (error_double_free)
    {
        error ("double free!! %p\n", obj);
#if (ADEC_OPT_CODE == CODE_DSP)
        dump_backtrace (NULL);
#endif
    }

    if (cnt != 0)
        return;

    obj->destroy (obj);
}

static void event_destroy (struct aud_object *obj)
{
    struct aud_event *e = (struct aud_event *) obj;

    while (!link_empty (&e->values))
    {
        struct aud_event_value *v;

        v = link_container (struct aud_event_value, value_link, e->values.next);

        if (v->name)
            free (v->name);
        if (v->mem_size)
            free (v->mem);

        link_del (&v->value_link);
        free (v);
    }

    obj->type = 0x0eee0eee;
    obj->destroy = (void *) 0x0ee00ee0;
    free (e);
}

#if (ADEC_OPT_CODE == CODE_DSP)
#define aud_event_set_caller(event)	(event)->caller = __builtin_return_address(0)
#else
#define aud_event_set_caller(event)	do{}while(0)
#endif

struct aud_event *aud_event_new (void *param, unsigned int param_size)
{
    struct aud_event *e;

    e = calloc (1, sizeof (*e) + param_size);
    if (!e)
    {
        error ("no mem. size %d\n", param_size);
        return NULL;
    }

    e->object.type = AUD_OBJECT_TYPE_EVENT;
    e->object.user = 1;
    e->object.destroy = event_destroy;
    e->param_size = param_size;
    if (param_size > 0)
        memcpy (e->param, param, param_size);

    link_init (&e->values);
    aud_event_set_caller (e);

    return e;
}

static void set_int (struct aud_event_value *v, int i)
{
    v->value.i = i;
}

static void set_bool (struct aud_event_value *v, bool b)
{
    v->value.b = b;
}

static void set_str (struct aud_event_value *v, const char *s)
{
    v->mem = v->value.s = strdup (s);
    if (v->mem)
        v->mem_size = strlen (v->value.s) + 1;
}

static void set_mem (struct aud_event_value *v, void *data, unsigned int size)
{
    v->mem = v->value.d = malloc (size);
    if (v->mem)
    {
        memcpy (v->mem, data, size);
        v->mem_size = size;
    }
}

static void set_fraction (struct aud_event_value *v, int num, int den)
{
    v->value.fr.num = num;
    v->value.fr.den = den;
}

struct aud_event *_aud_event_set_values (struct aud_event *e, const char *name, va_list ap)
{
    if (!e)
    {
        error ("no event\n");
        return NULL;
    }

    while (name)
    {
        enum aud_event_value_type type;

        type = va_arg (ap, enum aud_event_value_type);
        switch (type)
        {
            default:
                error ("unknown type. %d\n", type);
                return e;

            case aud_value_int:
                aud_event_value_set_int (e, name, va_arg (ap, int));
                break;

            case aud_value_bool:
                aud_event_value_set_bool (e, name, va_arg (ap, int /*bool */ ));
                break;

            case aud_value_str:
                aud_event_value_set_str (e, name, va_arg (ap, const char *));
                break;

            case aud_value_data:
            {
                void *data;
                unsigned int size;

                data = va_arg (ap, void *);
                size = va_arg (ap, unsigned int);
                aud_event_value_set_mem (e, name, data, size);
                break;
            }
        }
        name = va_arg (ap, const char *);
    }

    return e;
}

struct aud_event *aud_event_dup (struct aud_event *event)
{
    struct aud_event *new;
    struct aud_event_value *v;

    new = aud_event_new (event->param, event->param_size);
    if (!new)
        return NULL;

    for_each_link_entry (v, &event->values, value_link)
    {
        struct aud_event_value *new_value;

        new_value = calloc (sizeof (*new_value), 1);
        if (!new_value)
        {
            error ("no mem\n");
            break;
        }

        new_value->name = strdup (v->name);
        if (!new_value->name)
        {
            free (new_value);
            error ("no mem\n");
            break;
        }

        new_value->type = v->type;
        switch (v->type)
        {
            default:
                error ("unknown type. %d\n", v->type);
                // passthrough

            case aud_value_int:
                set_int (new_value, v->value.i);
                break;

            case aud_value_bool:
                set_bool (new_value, v->value.b);
                break;

            case aud_value_str:
                set_str (new_value, v->value.s);
                break;

            case aud_value_data:
                set_mem (new_value, v->mem, v->mem_size);
                break;

            case aud_value_fraction:
                set_fraction (new_value, v->value.fr.num, v->value.fr.den);
                break;
        }

        link_add_tail (&new->values, &new_value->value_link);
    }

    new->prop = event->prop;
    new->type = event->type;
    aud_event_set_caller (new);

    return new;
}

struct aud_event *aud_event_dup_and_set (struct aud_event *event, const char *name, ...)
{
    struct aud_event *new;
    va_list ap;

    new = aud_event_dup (event);
    if (!new)
    {
        error ("no dup event\n");
        return NULL;
    }

    va_start (ap, name);
    new = _aud_event_set_values (new, name, ap);
    va_end (ap);

    return new;
}

struct aud_event *aud_event_new_first (void)
{
    struct aud_event *e;

    e = aud_event_new (NULL, 0);
    if (!e)
    {
        error ("no first event\n");
        return NULL;
    }

    e->type = AUD_EVENT_TYPE_FIRST_AU;
    e->prop |= AUD_EVENT_PROP_DOWNWARD;
    e->prop |= AUD_EVENT_PROP_SYNC;
    aud_event_set_caller (e);

    return e;
}

struct aud_event *aud_event_newv_first (const char *name, ...)
{
    struct aud_event *e;
    va_list ap;

    e = aud_event_new_first ();
    if (!e)
    {
        error ("no first event\n");
        return NULL;
    }

    va_start (ap, name);
    e = _aud_event_set_values (e, name, ap);
    va_end (ap);

    return e;
}

struct aud_event *aud_event_newv_restart (const char *name, ...)
{
    struct aud_event *e;
    va_list ap;

    e = aud_event_new_restart ();
    if (!e)
    {
        error ("no restart event\n");
        return NULL;
    }

    va_start (ap, name);
    e = _aud_event_set_values (e, name, ap);
    va_end (ap);
    aud_event_set_caller (e);

    return e;
}

struct aud_event *aud_event_new_flush (void)
{
    struct aud_event *e;

    e = aud_event_new (NULL, 0);
    if (!e)
    {
        error ("no last event\n");
        return NULL;
    }

    e->type = AUD_EVENT_TYPE_FLUSH;
    e->prop |= AUD_EVENT_PROP_DOWNWARD;
    e->prop |= AUD_EVENT_PROP_SYNC;
    aud_event_set_caller (e);

    return e;
}

struct aud_event *aud_event_new_flush_async (void)
{
    struct aud_event *e;

    e = aud_event_new (NULL, 0);
    if (!e)
    {
        error ("no last event\n");
        return NULL;
    }

    e->type = AUD_EVENT_TYPE_FLUSH;
    e->prop |= AUD_EVENT_PROP_DOWNWARD;
    aud_event_set_caller (e);

    return e;
}

struct aud_event *aud_event_new_last (void)
{
    struct aud_event *e;

    e = aud_event_new (NULL, 0);
    if (!e)
    {
        error ("no last event\n");
        return NULL;
    }

    e->type = AUD_EVENT_TYPE_LAST_AU;
    e->prop |= AUD_EVENT_PROP_DOWNWARD;
    e->prop |= AUD_EVENT_PROP_SYNC;
    aud_event_set_caller (e);

    return e;
}

struct aud_event *aud_event_new_start_up (void)
{
    struct aud_event *e;

    e = aud_event_new (NULL, 0);
    if (!e)
    {
        error ("no start event\n");
        return NULL;
    }

    e->type = AUD_EVENT_TYPE_START;
    aud_event_set_caller (e);

    return e;
}

struct aud_event *aud_event_new_start (void)
{
    struct aud_event *e;

    e = aud_event_new_start_up ();
    if (!e)
        return NULL;

    e->prop |= AUD_EVENT_PROP_DOWNWARD;
    aud_event_set_caller (e);

    return e;
}

struct aud_event *aud_event_new_stop (void)
{
    struct aud_event *e;

    e = aud_event_new (NULL, 0);
    if (!e)
    {
        error ("no event\n");
        return NULL;
    }

    e->type = AUD_EVENT_TYPE_STOP;
    e->prop |= AUD_EVENT_PROP_DOWNWARD;
    aud_event_set_caller (e);

    return e;
}

struct aud_event *aud_event_new_mark (void *data, unsigned int size)
{
    struct aud_event *e;

    e = aud_event_new (data, size);
    if (!e)
    {
        error ("no event\n");
        return NULL;
    }

    e->type = AUD_EVENT_TYPE_MARK;
    e->prop |= AUD_EVENT_PROP_DOWNWARD;
    e->prop |= AUD_EVENT_PROP_SYNC;
    aud_event_set_caller (e);

    return e;
}

struct aud_event *aud_event_new_disconnect (void)
{
    struct aud_event *e;

    e = aud_event_new (NULL, 0);
    if (!e)
    {
        error ("no event\n");
        return NULL;
    }

    e->type = AUD_EVENT_TYPE_DISCONNECT;
    e->prop |= AUD_EVENT_PROP_DOWNWARD;
    aud_event_set_caller (e);

    return e;
}

struct aud_event *aud_event_new_disconnect_sync (void)
{
    struct aud_event *e;

    e = aud_event_new_disconnect ();
    if (!e)
    {
        error ("no event\n");
        return NULL;
    }

    e->prop |= AUD_EVENT_PROP_SYNC;
    aud_event_set_caller (e);

    return e;
}

struct aud_event *aud_event_new_restart (void)
{
    struct aud_event *e;

    e = aud_event_new (NULL, 0);
    if (!e)
    {
        error ("no event\n");
        return NULL;
    }

    e->type = AUD_EVENT_TYPE_RESTART;
    e->prop |= AUD_EVENT_PROP_DOWNWARD;
    e->prop |= AUD_EVENT_PROP_SYNC;

    return e;
}

struct aud_event *aud_event_new_latency_check (void)
{
    struct aud_event *e;

    e = aud_event_new (NULL, 0);
    if (!e)
    {
        error ("no event\n");
        return NULL;
    }

    e->type = AUD_EVENT_TYPE_LATENCY_CHECK;
    e->prop |= AUD_EVENT_PROP_DOWNWARD;
    e->prop |= AUD_EVENT_PROP_SYNC;

    return e;
}

struct aud_event *aud_event_new_custom (void)
{
    struct aud_event *e;

    e = aud_event_new (NULL, 0);
    if (!e)
    {
        error ("no event\n");
        return NULL;
    }

    e->type = AUD_EVENT_TYPE_CUSTOM;
    e->prop |= AUD_EVENT_PROP_DOWNWARD;
    e->prop |= AUD_EVENT_PROP_SYNC;
    aud_event_set_caller (e);

    return e;
}

struct aud_event *aud_event_newv_custom (const char *name, ...)
{
    struct aud_event *e;
    va_list ap;

    e = aud_event_new_custom ();
    if (!e)
    {
        error ("no custom event\n");
        return NULL;
    }

    va_start (ap, name);
    e = _aud_event_set_values (e, name, ap);
    va_end (ap);
    aud_event_set_caller (e);

    return e;
}

static struct aud_event_value *search_value (struct aud_event *e, const char *name)
{
    struct aud_event_value *v;

    if (!e)
        return NULL;

    for_each_link_entry (v, &e->values, value_link)
    {
        if (!strcmp (v->name, name))
            return v;
    }

    return NULL;
}

static struct aud_event_value *get_value (struct aud_event *e, const char *name)
{
    struct aud_event_value *v;

    if (!e)
        return NULL;

    v = search_value (e, name);
    if (v)
        return v;

    v = calloc (sizeof (*v), 1);
    if (!v)
    {
        error ("no mem\n");
        return NULL;
    }

    link_add_tail (&e->values, &v->value_link);
    v->name = strdup (name);

    return v;
}

int aud_event_value_set_int (struct aud_event *e, const char *name, int i)
{
    struct aud_event_value *v;

    v = get_value (e, name);
    if (!v)
        return -1;

    v->type = aud_value_int;
    set_int (v, i);

    return 0;
}

int aud_event_value_set_bool (struct aud_event *e, const char *name, bool b)
{
    struct aud_event_value *v;

    v = get_value (e, name);
    if (!v)
        return -1;

    v->type = aud_value_bool;
    set_bool (v, b);

    return 0;
}

int aud_event_value_set_str (struct aud_event *e, const char *name, const char *s)
{
    struct aud_event_value *v;

    v = get_value (e, name);
    if (!v)
        return -1;

    v->type = aud_value_str;
    set_str (v, s);

    return 0;
}

int aud_event_value_set_mem (struct aud_event *e, const char *name, void *data, unsigned int size)
{
    struct aud_event_value *v;

    v = get_value (e, name);
    if (!v)
        return -1;

    v->type = aud_value_data;
    set_mem (v, data, size);

    return 0;
}

int aud_event_value_set_fraction (struct aud_event *e, const char *name, int num, int den)
{
    struct aud_event_value *v;

    v = get_value (e, name);
    if (!v)
        return -1;

    v->type = aud_value_fraction;
    set_fraction (v, num, den);

    return 0;
}

struct aud_event *aud_event_set_values (struct aud_event *e, const char *name, ...)
{
    va_list ap;

    va_start (ap, name);
    e = _aud_event_set_values (e, name, ap);
    va_end (ap);

    return e;
}

int aud_event_value_get_int (struct aud_event *e, const char *name, int def)
{
    struct aud_event_value *v;

    v = search_value (e, name);
    if (!v || v->type != aud_value_int)
        return def;

    return v->value.i;
}

bool aud_event_value_get_bool (struct aud_event * e, const char *name, bool def)
{
    struct aud_event_value *v;

    v = search_value (e, name);
    if (!v || v->type != aud_value_bool)
        return def;

    return v->value.b;
}

const char *aud_event_value_get_str (struct aud_event *e, const char *name, const char *def)
{
    struct aud_event_value *v;

    v = search_value (e, name);
    if (!v || v->type != aud_value_str)
        return def;

    return v->value.s;
}

void *aud_event_value_get_mem (struct aud_event *e, const char *name, unsigned int *size)
{
    struct aud_event_value *v;

    v = search_value (e, name);
    if (!v || v->type != aud_value_data)
        return NULL;

    *size = v->mem_size;
    return v->value.d;
}

int aud_event_value_get_fraction (struct aud_event *e, const char *name, int *num, int *den)
{
    struct aud_event_value *v;

    v = search_value (e, name);
    if (!v || v->type != aud_value_fraction)
        return -1;

    *num = v->value.fr.num;
    *den = v->value.fr.den;

    return 0;
}

void aud_event_value_del (struct aud_event *e, const char *name)
{
    struct aud_event_value *v;

    v = search_value (e, name);
    if (!v)
        return;

    link_del (&v->value_link);
    if (v->mem)
        free (v->mem);
    free (v->name);
    free (v);
}

bool aud_event_has_name (struct aud_event *e, const char *name)
{
    struct aud_event_value *v;

    v = search_value (e, name);
    if (!v)
        return false;
    else
        return true;
}

const char *aud_event_name (struct aud_event *e)
{
    switch (e->type)
    {
        case AUD_EVENT_TYPE_ENABLE_DISABLE:
            return "enable/disable";

        case AUD_EVENT_TYPE_FIRST_AU:
            return "first";

        case AUD_EVENT_TYPE_LAST_AU:
            return "last";

        case AUD_EVENT_TYPE_STOP:
            return "stop";

        case AUD_EVENT_TYPE_START:
            return "start";

        case AUD_EVENT_TYPE_MARK:
            return "mark";

        case AUD_EVENT_TYPE_DISCONNECT:
            return "disconnect";

        case AUD_EVENT_TYPE_FLUSH:
            if (AUD_EVENT_IS_SYNC (e))
                return "flush (sync)";
            else
                return "flush (async)";

        case AUD_EVENT_TYPE_LATENCY_CHECK:
            return "latency check";

        case AUD_EVENT_TYPE_CUSTOM:
            return "custom";

        default:
            return "unknown";
    }
}

char *aud_event_str2 (struct aud_event *e, int name_width, const char *sep)
{
    char *str = NULL;
    unsigned int len = 0;
    struct aud_event_value *v;

    str = audutil_append_printf (str, &len, "%s(%d), prop %08x",
        aud_event_name (e), e->type, e->prop);
    for_each_link_entry (v, &e->values, value_link)
    {
        switch (v->type)
        {
            case aud_value_int:
                str =
                    audutil_append_printf (str, &len, "%s%*s=(int)%d", sep, name_width, v->name,
                    v->value.i);
                break;

            case aud_value_bool:
                str =
                    audutil_append_printf (str, &len, "%s%*s=(bool)%s", sep, name_width, v->name,
                    v->value.b ? "true" : "false");
                break;

            case aud_value_str:
                str =
                    audutil_append_printf (str, &len, "%s%*s=(str)%s", sep, name_width, v->name,
                    v->value.s);
                break;

            case aud_value_data:
                str =
                    audutil_append_printf (str, &len, "%s%*s=(mem size)%d", sep, name_width,
                    v->name, v->mem_size);
                break;

            case aud_value_fraction:
                str =
                    audutil_append_printf (str, &len, "%s%*s=(fraction)%d/%d", sep, name_width,
                    v->name, v->value.fr.num, v->value.fr.den);
                break;
        }
    }

    return str;
}

char *aud_event_str (struct aud_event *e)
{
    return aud_event_str2 (e, 0, ", ");
}

/* free() returned pointer after use */
void *aud_event_serialize (struct aud_event *e, unsigned int *mem_size)
{
    unsigned int *data;
    unsigned int size;
    int i;
    struct aud_event_value *v;
    unsigned int num_value;

    if (!e)
        return NULL;

    /* determine memory size */
    size = (e->param_size + 3) & (~3U);
    size += 5 * 4;
    num_value = 0;
    for_each_link_entry (v, &e->values, value_link)
    {
        unsigned int name_len;

        name_len = strlen (v->name) + 1;
        name_len = (name_len + 3) & (~3U);
        size += 4;              /* name_len */
        size += name_len;       /* name */

        size += 4;              /* type */
        size += 4;              /* size */
        switch (v->type)
        {
            case aud_value_int:
            case aud_value_bool:
                size += 4;      /* int, bool */
                break;

            case aud_value_str:
            case aud_value_data:
                size += (v->mem_size + 3) & (~3U);
                break;

            case aud_value_fraction:
                size += 8;      /* int, int */
                break;
        }

        num_value++;
    }

    /* alloc memory and fill-in data */
    data = malloc (size);
    if (!data)
    {
        error ("no mem??\n");
        return NULL;
    }
    *mem_size = size;

    i = 0;
    data[i++] = e->object.type;
    data[i++] = e->type;
    data[i++] = e->prop;
    data[i++] = num_value;
    data[i++] = e->param_size;
    if (e->param_size)
    {
        memcpy (&data[i], e->param, e->param_size);
        i += (e->param_size + 3) / 4;
    }

    for_each_link_entry (v, &e->values, value_link)
    {
        unsigned int name_len;

        name_len = strlen (v->name) + 1;
        name_len = (name_len + 3) & (~3U);
        data[i++] = name_len;
        strcpy ((char *) &data[i], v->name);
        i += name_len / 4;

        data[i++] = v->type;

        switch (v->type)
        {
            case aud_value_int:
                data[i++] = 4;
                data[i++] = v->value.i;
                break;

            case aud_value_bool:
                data[i++] = 4;
                data[i++] = v->value.b;
                break;

            case aud_value_str:
            case aud_value_data:
                data[i++] = v->mem_size;
                memcpy (&data[i], v->mem, v->mem_size);
                i += (v->mem_size + 3) / 4;
                break;

            case aud_value_fraction:
                data[i++] = 8;
                data[i++] = v->value.fr.num;
                data[i++] = v->value.fr.den;
                break;
        }
    }

    return (void *) data;
}

static int check_str_term (void *data, unsigned int size)
{
    char *str = data;
    int i;

    for (i = 0; i < size; i++)
        if (!str[i])
            return 0;

    error ("no string terminate. %p, %d\n", data, size);
    return -1;
}

struct aud_event *aud_event_deserialize (void *_data, unsigned int size)
{
    struct aud_event *e;
    unsigned int *data = _data;
    unsigned int param_size, num_value;
    int i;
    int p;

    if (size < 5 * 4)
    {
        error ("too small size. %d\n", size);
        return NULL;
    }

    param_size = data[4];
    if (param_size + 5 * 4 > size)
    {
        error ("wrong param_size. %d, %d\n", param_size, size);
        return NULL;
    }
    e = aud_event_new ((void *) &data[5], param_size);
    if (!e)
        return NULL;
    aud_event_set_caller (e);

    e->type = data[1];
    e->prop = data[2];
    num_value = data[3];
    p = 5 + (param_size + 3) / 4;
    for (i = 0; i < num_value; i++)
    {
        unsigned int name_len;
        char *name;
        enum aud_event_value_type type;
        unsigned int mem_size;

        name_len = data[p++];
        if (name_len + p * 4 > size)
        {
            error ("wrong name_len. %d %d %d\n", name_len, p, size);
            aud_event_put (e);
            return NULL;
        }

        name = (void *) &data[p];
        if (check_str_term (name, name_len) < 0)
        {
            error ("wrong name\n");
            aud_event_put (e);
            return NULL;
        }
        p += name_len / 4;

        type = data[p++];
        mem_size = data[p++];
        if (mem_size + p * 4 > size)
        {
            error ("wrong mem_size. %d %d %d\n", mem_size, p, size);
            aud_event_put (e);
            return NULL;
        }

        switch (type)
        {
            case aud_value_int:
                aud_event_value_set_int (e, name, data[p++]);
                break;

            case aud_value_bool:
                aud_event_value_set_bool (e, name, ! !data[p++]);
                break;

            case aud_value_str:
            {
                char *str = (void *) &data[p];

                if (check_str_term (str, mem_size) < 0)
                {
                    error ("wrong str.\n");
                    aud_event_put (e);
                    return NULL;
                }

                aud_event_value_set_str (e, name, str);

                p += (mem_size + 3) / 4;
                break;
            }

            case aud_value_data:
                aud_event_value_set_mem (e, name, &data[p], mem_size);

                p += (mem_size + 3) / 4;
                break;

            case aud_value_fraction:
            {
                int num;
                int den;

                num = data[p++];
                den = data[p++];
                aud_event_value_set_fraction (e, name, num, den);
                break;
            }

            default:
                error ("wrong value type. %d\n", type);
                aud_event_put (e);
                return NULL;
        }
    }

    return e;
}

struct aud_data_cache
{
    int size;

    struct aud_spinlock lock;

    struct link allocated;
    int count_allocated;

    struct link freed;
    int count_freed;
};

static struct aud_data_cache caches[] = {
    /* *INDENT-OFF* */
    { 0x00000,},
    { 0x00010,},
    { 0x00020,},
    { 0x00040,},
    { 0x00080,},
    { 0x00100,},
    { 0x00200,},
    { 0x00400,},
    { 0x00800,},
    { 0x01000,},
    { 0x02000,},
    { 0x04000,},
    { 0x08000,},
    { 0x10000,},
    { 0x20000,},
    { 0x40000,},
    { 0x80000,},
    /* *INDENT-ON* */
};

static void __attribute__ ((constructor)) cache_initializer (void)
{
    int i;

    for (i = 0; i < (sizeof (caches) / sizeof (caches[0])); i++)
    {
        aud_spin_init (&caches[i].lock);
        link_init (&caches[i].allocated);
        link_init (&caches[i].freed);
    }
}

static void data_destroy (struct aud_object *obj)
{
    struct aud_data *data = (struct aud_data *) obj;

    if (data->parent)
    {
        aud_data_put (data->parent);
        data->parent = NULL;
    }

    /* move to freed list in cache */
    if (data->cache)
    {
        aud_spin_lock_irqsave (&data->cache->lock);
        link_del (&data->cache_link);
        link_add (&data->cache->freed, &data->cache_link);
        data->cache->count_allocated--;
        data->cache->count_freed++;
        aud_spin_unlock_irqrestore (&data->cache->lock);
        return;
    }

    /* destroy data */
    if (data->data_allocated)
        free (data->data);

    obj->type = 0x0dad0dad;
    obj->destroy = (void *) 0x0da00da0;
    data->data = (void *) 0x0dadada0;
    free (data);
}

int aud_data_gc (int min_cache_cnt)
{
    int i;
    int all_freed_size = 0;
    int all_freed_count = 0;
    int cache_cnt = sizeof (caches) / sizeof (caches[0]);
    bool all_cache_del = true;

    if (min_cache_cnt > 0)
        all_cache_del = false;
    else
        all_cache_del = true;

    for (i = 0; i < cache_cnt; i++)
    {
        int freed_size = 0;
        int freed_count = 0;

        aud_spin_lock_irqsave (&caches[i].lock);

        trace ("cache status --> size %5x free count %d, allocated count %d\n", caches[i].size,
            caches[i].count_freed, caches[i].count_allocated);

        if (!all_cache_del)
        {
            if (caches[i].count_freed <= min_cache_cnt)
            {
                aud_spin_unlock_irqrestore (&caches[i].lock);
                continue;
            }
        }

        while (!link_empty (&caches[i].freed))
        {
            struct aud_data *data;

            data = link_first (struct aud_data, cache_link, &caches[i].freed);
            freed_size += data->cache->size;
            freed_count++;
            all_freed_size += data->cache->size;
            all_freed_count++;
            link_del (&data->cache_link);
            data->cache->count_freed--;
            data->cache = NULL;

            data_destroy ((void *) data);

            if (!all_cache_del)
                break;
        }

        aud_spin_unlock_irqrestore (&caches[i].lock);
        debug ("cache delete --> size %5x freed size %d, count %d\n",
            caches[i].size, freed_size, freed_count);
    }

    trace ("all freed size %d, count %d\n", all_freed_size, all_freed_count);

    return 0;
}

#if (ADEC_OPT_CODE == CODE_DSP)
#include "xalloc.h"
#include "symbol_table.h"

static int check_data_corrupt (struct aud_data *data)
{
    extern void *heap_ptr;

    _Cell *cell = ((void *) data) - SIZE_CELL;
    if (cell->Magic != XALLOC_MAGIC)
    {
        error ("current cell corrupt. cell %p\n", cell);
        return -1;
    }
    cell = ((void *) cell) + cell->_Size;
    if (heap_ptr < (void *) cell && cell->Magic != XALLOC_MAGIC)
    {
        error ("next cell corrupt. cell %p\n", cell);
        return -1;
    }

    return 0;
}

int aud_data_check_corruption (struct aud_data *data)
{
    int i;

    if (data && check_data_corrupt (data) < 0)
    {
        error ("die..\n");
        return -1;
    }

    for (i = 0; i < (sizeof (caches) / sizeof (caches[0])); i++)
    {
        struct aud_data *cur;

        aud_spin_lock_irqsave (&caches[i].lock);
        for_each_link_entry (cur, &caches[i].allocated, cache_link)
        {
            if (check_data_corrupt (cur) < 0)
            {
                error ("while checking data %p. die.\n", data);
                aud_spin_unlock_irqrestore (&caches[i].lock);
                return -1;
            }
        }
        aud_spin_unlock_irqrestore (&caches[i].lock);
    }

    return 0;
}

int aud_data_cache (int argc, char **argv)
{
    if (argv[1] && !strcmp (argv[1], "gc"))
    {
        if (argv[2])
        {
            int cnt = atoi (argv[2]);
            return aud_data_gc (cnt);
        }

        return aud_data_gc (0);
    }

    if (argv[1] && !strcmp (argv[1], "status"))
    {
        int i;
        bool print_caller_allocated = false;
        bool print_caller_freed = false;

        if (argv[2] && !strcmp (argv[2], "all"))
        {
            print_caller_allocated = true;
            print_caller_freed = true;
        }
        else if (argv[2] && !strcmp (argv[2], "free"))
        {
            print_caller_freed = true;
        }
        else if (argv[2] && !strcmp (argv[2], "alloc"))
        {
            print_caller_allocated = true;
        }

        for (i = 0; i < (sizeof (caches) / sizeof (caches[0])); i++)
        {
            logm_message ("size %5x free count %d, allocated count %d\n", caches[i].size,
                caches[i].count_freed, caches[i].count_allocated);

            if (print_caller_allocated && caches[i].count_allocated > 0)
            {
                struct aud_data *data;

                logm_message ("\tallocated list:\n");
                for_each_link_entry (data, &caches[i].allocated, cache_link)
                {
                    logm_message ("\t%p: caller=%p %s()\n", data, data->caller,
                        symbol_get_name ((long) data->caller, NULL));
                }
            }

            if (print_caller_freed && caches[i].count_freed > 0)
            {
                struct aud_data *data;

                logm_message ("\tfree list:\n");
                for_each_link_entry (data, &caches[i].freed, cache_link)
                {
                    logm_message ("\t%p: caller=%p %s()\n", data, data->caller,
                        symbol_get_name ((long) data->caller, NULL));
                }
            }
        }

        return 0;
    }

    return 0;
}

#define aud_data_set_caller(data)	(data)->caller = __builtin_return_address(0)
#else
#define aud_data_set_caller(data)	do{}while(0)
#endif

struct aud_data *aud_data_new (int size)
{
    struct aud_data *new;
    struct aud_data_cache *cache;
    int alloc_size;
    int i;

    aud_data_gc (10);

    /* search in caches */
    cache = NULL;
    for (i = 0; i < (sizeof (caches) / sizeof (caches[0])); i++)
    {
        if (size <= caches[i].size)
        {
            aud_spin_lock_irqsave (&caches[i].lock);
            if (link_empty (&caches[i].freed))
            {
                cache = &caches[i];
                break;
            }

            new = link_first (struct aud_data, cache_link, &caches[i].freed);
            link_del (&new->cache_link);
            caches[i].count_freed--;

            memset (new, 0, sizeof (*new));
            new->object.type = AUD_OBJECT_TYPE_DATA;
            new->object.user = 1;
            new->object.destroy = data_destroy;
            new->data = new->_data;
            new->size = size;
            AUD_DATA_INDEX (new) = 0xffffffff;
            AUD_DATA_TS (new) = 0xffffffff;
            aud_data_set_caller (new);
            link_add (&caches[i].allocated, &new->cache_link);
            caches[i].count_allocated++;
            new->cache = &caches[i];
            aud_spin_unlock_irqrestore (&caches[i].lock);

            return new;
        }
    }
    if (!cache)
        debug ("no cache for size %d\n", size);

    /* allocate new one */
    if (cache)
        alloc_size = sizeof (*new) + cache->size;
    else
        alloc_size = sizeof (*new) + size;
    new = malloc (alloc_size);
    if (!new)
    {
        error ("no mem\n");
        if (cache)
            aud_spin_unlock_irqrestore (&cache->lock);
        return NULL;
    }

    memset (new, 0, sizeof (*new));
    new->object.type = AUD_OBJECT_TYPE_DATA;
    new->object.user = 1;
    new->object.destroy = data_destroy;
    AUD_DATA_INDEX (new) = 0xffffffff;
    AUD_DATA_TS (new) = 0xffffffff;
    aud_data_set_caller (new);

    if (size > 0)
    {
        new->data_allocated = 0;
        new->data = new->_data;
        new->size = size;
    }

    /* add to cache list */
    if (cache)
    {
        link_add (&cache->allocated, &new->cache_link);
        new->cache = cache;
        cache->count_allocated++;
        aud_spin_unlock_irqrestore (&cache->lock);
        info ("new cache. cache size %x for size %x. at %p\n", cache->size, size,
            __builtin_return_address (0));
    }

    return new;
}

/* donot call this in irq */
struct aud_data *aud_data_new_zero (int size)
{
    static struct aud_mutex lock = AUD_MUTEX_INITIALIZER (lock);
    static struct aud_data *zero_data;
    static void *zero_mem;
    static int zero_size;

    struct aud_data *ret;

    aud_mutex_lock (&lock);
    if (zero_size < size)
    {
        if (zero_data)
            aud_data_put (zero_data);

        zero_data = aud_data_new (0);
        if (!zero_data)
        {
            error ("no mem\n");
            aud_mutex_unlock (&lock);
            return NULL;
        }
        zero_mem = calloc (size, 1);
        zero_size = size;
        zero_data->data = zero_mem;
        zero_data->size = zero_size;
        zero_data->data_allocated = 1;
    }

    ret = aud_data_new (0);
    if (!ret)
    {
        aud_mutex_unlock (&lock);
        return NULL;
    }

    ret->parent = aud_data_get (zero_data);
    ret->data = zero_mem;
    ret->size = size;
    aud_data_set_caller (ret);
    aud_mutex_unlock (&lock);

    return ret;
}

struct aud_data *aud_data_region (struct aud_data *data, unsigned int offset, int size)
{
    struct aud_data *new;

    new = aud_data_new (0);
    if (!new)
        return NULL;

    new->info = data->info;
    new->size = size;
    new->data = data->data + offset;
    new->parent = aud_data_get (data);
    aud_data_set_caller (new);

    return new;
}

struct aud_data *aud_data_split (struct aud_data *data, unsigned int offset)
{
    struct aud_data *new;

    new = aud_data_new (0);
    if (!new)
        return NULL;

    new->info = data->info;
    new->size = data->size - offset;
    new->data = data->data + offset;
    new->parent = aud_data_get (data);
    aud_data_set_caller (new);

    data->size = offset;

    return new;
}

int aud_data_split2 (struct aud_data *data, unsigned int offset,
    struct aud_data **d1, struct aud_data **d2)
{
    *d1 = *d2 = NULL;

    if (offset == 0 || data->size <= offset)
    {
        error ("wrong offset. size %d, offset %d\n", data->size, offset);
        return -1;
    }

    *d1 = aud_data_new (0);
    *d2 = aud_data_new (0);
    if (!*d1 || !*d2)
    {
        error ("no mem\n");
        if (*d1)
            aud_data_put (*d1);
        if (*d2)
            aud_data_put (*d2);
        *d1 = *d2 = NULL;
        return -1;
    }

    (*d1)->info = data->info;
    (*d1)->data = data->data;
    (*d1)->size = offset;
    (*d1)->parent = aud_data_get (data);
    aud_data_set_caller (*d1);

    (*d2)->info = data->info;
    (*d2)->data = data->data + offset;
    (*d2)->size = data->size - offset;
    (*d2)->parent = aud_data_get (data);
    aud_data_set_caller (*d2);

    return 0;
}

logm_define (aud_bufadp, log_level_noti);

#define adp_trace(fmt,args...)  logm_trace(aud_bufadp,fmt,##args)
#define adp_debug(fmt,args...)  logm_debug(aud_bufadp,fmt,##args)
#define adp_info(fmt,args...)   logm_info(aud_bufadp,fmt,##args)
#define adp_noti(fmt,args...)   logm_noti(aud_bufadp,fmt,##args)
#define adp_warn(fmt,args...)   logm_warning(aud_bufadp,fmt,##args)
#define adp_error(fmt,args...)  logm_error(aud_bufadp,fmt,##args)

struct data_holder
{
    struct link link;
    struct aud_data *data;
};

void aud_data_adapter_init (struct aud_data_adapter *adap)
{
    memset (adap, 0, sizeof (*adap));
    link_init (&adap->holder);
    link_init (&adap->holder_free);
}

void aud_data_adapter_cleanup (struct aud_data_adapter *adap)
{
    aud_data_adapter_flush_all (adap);

    while (!link_empty (&adap->holder_free))
    {
        struct data_holder *holder = link_first (struct data_holder, link, &adap->holder_free);

        adp_info ("adp%p, del idle %p\n", adap, holder);
        link_del (&holder->link);
        free (holder);
    }
}

static struct data_holder *new_holder (struct aud_data_adapter *adap)
{
    struct data_holder *holder;

    if (link_empty (&adap->holder_free))
    {
        holder = calloc (sizeof (*holder), 1);
        if (!holder)
        {
            error ("no mem.\n");
            return NULL;
        }
        info ("adp%p, new holder %p\n", adap, holder);
    }
    else
    {
        holder = link_first (struct data_holder, link, &adap->holder_free);
        link_del (&holder->link);
    }

    return holder;
}

static void del_holder (struct aud_data_adapter *adap, struct data_holder *holder)
{
    link_add_tail (&adap->holder_free, &holder->link);
}

static void aud_data_adapter_push_at (struct aud_data_adapter *adap, struct aud_data *data,
    bool at_front)
{
    struct data_holder *holder;

    if (!data)
        return;

    holder = new_holder (adap);
    if (!holder)
    {
        error ("no mem.\n");
        return;
    }

    holder->data = data;
    if (at_front)
        link_add (&adap->holder, &holder->link);
    else
        link_add_tail (&adap->holder, &holder->link);
    adap->total_size += data->size;

    adp_debug ("adp%p, push %p(%d), total size %d, offset %d at %s\n", adap, data, data->size,
        aud_data_adapter_size (adap), adap->offset, at_front ? "front" : "tail");
}

void aud_data_adapter_push (struct aud_data_adapter *adap, struct aud_data *data)
{
    aud_data_adapter_push_at (adap, data, false);
}

void aud_data_adapter_push_front (struct aud_data_adapter *adap, struct aud_data *data)
{
    aud_data_adapter_push_at (adap, data, true);
}

int aud_data_adapter_flush (struct aud_data_adapter *adap, unsigned int size)
{
    struct data_holder *holder;

    adp_debug ("adp%p, flush %d\n", adap, size);
    if (size == 0)
        return 0;

    if (adap->offset + size > adap->total_size)
    {
        adp_error ("adp%p, wrong flush size. %d %d %d\n", adap, adap->offset, size,
            adap->total_size);
        logonce_backtrace ("Oops\n");
        adap->offset = adap->total_size;
    }
    else
        adap->offset += size;

    while (!link_empty (&adap->holder) &&
        (holder = link_first (struct data_holder, link, &adap->holder))->data->size <= adap->offset)
    {
        adp_debug ("adp%p, del %p(%d)\n", adap, holder->data, holder->data->size);
        adap->offset -= holder->data->size;
        adap->total_size -= holder->data->size;

        aud_data_put (holder->data);
        link_del (&holder->link);
        del_holder (adap, holder);
    }
    adp_debug ("adp%p, remains %d. offset %d\n", adap, aud_data_adapter_size (adap), adap->offset);

    if (adap->offset == adap->total_size && link_empty (&adap->holder))
    {
        adap->offset = 0;
        adap->total_size = 0;
    }

    return 0;
}

int aud_data_adapter_copy (struct aud_data_adapter *adap, void *data, unsigned int size)
{
    void *p;
    struct data_holder *h;
    int offset;

    adp_debug ("adp%p, copy %d bytes\n", adap, size);
    p = data;
    offset = adap->offset;
    for_each_link_entry (h, &adap->holder, link)
    {
        int copy_size;

        copy_size = size;

        if (copy_size >= h->data->size - offset)
            copy_size = h->data->size - offset;

        adp_debug ("adp%p, copy %d\n", adap, copy_size);
        memcpy (p, h->data->data + offset, copy_size);

        size -= copy_size;
        if (size == 0)
            break;

        p += copy_size;
        offset = 0;
    }

    if (size > 0)
    {
        adp_error ("adp%p, no data. remained size %d\n", adap, size);
        return -1;
    }

    adp_debug ("adp%p, copy done\n", adap);
    return 0;
}

void *aud_data_adapter_map (struct aud_data_adapter *adap, unsigned int size)
{
    struct data_holder *h;

    adp_debug ("adp%p, map %d\n", adap, size);
    if (!size)
        return NULL;

    if (link_empty (&adap->holder))
    {
        adp_error ("adp%p, Oops. size %d\n", adap, size);
        return NULL;
    }

    if (adap->alloced_map)
    {
        adp_error ("adp%p, no unmap before map. %p\n", adap, adap->alloced_map);
        free (adap->alloced_map);
        adap->alloced_map = NULL;
    }

    h = link_first (struct data_holder, link, &adap->holder);
    if (h->data->size >= adap->offset + size)
    {
        adp_debug ("adp%p, use aud_data memory\n", adap);
        return h->data->data + adap->offset;
    }

    adap->alloced_map = malloc (size);
    if (!adap->alloced_map)
    {
        adp_error ("adp%p, no mem for %d\n", adap, size);
        return NULL;
    }
    else
    {
        if (aud_data_adapter_copy (adap, adap->alloced_map, size) < 0)
        {
            adp_error ("adp%p, cannot copy.. %d\n", adap, size);
            free (adap->alloced_map);
            adap->alloced_map = NULL;
            return NULL;
        }

        adp_debug ("adp%p, allocated %p\n", adap, adap->alloced_map);
        return adap->alloced_map;
    }
}

void aud_data_adapter_unmap (struct aud_data_adapter *adap, void *ptr)
{
    if (!adap->alloced_map)
    {
        adp_debug ("adp%p, not mapped. %p\n", adap, ptr);
        return;
    }

    if (adap->alloced_map != ptr)
    {
        adp_error ("adp%p, unknown ptr. %p != %p\n", adap, adap->alloced_map, ptr);
        return;
    }

    adp_debug ("adp%p, free %p\n", adap, adap->alloced_map);
    free (adap->alloced_map);
    adap->alloced_map = NULL;
}

struct aud_data *aud_data_adapter_get_data (struct aud_data_adapter *adap, unsigned int size)
{
    struct data_holder *h;
    struct aud_data *new_data;

    adp_debug ("adp%p, map %d\n", adap, size);
    if (!size)
        return NULL;

    if (link_empty (&adap->holder))
    {
        adp_error ("adp%p, Oops. size %d\n", adap, size);
        return NULL;
    }

    h = link_first (struct data_holder, link, &adap->holder);
    if (h->data->size >= adap->offset + size)
    {
        struct aud_data *tmp_data;

        if (adap->offset > 0)
        {
            adp_debug ("adp%p, remove first offset %d\n", adap, adap->offset);
            tmp_data = aud_data_region (h->data, adap->offset, h->data->size - adap->offset);
            aud_data_put (h->data);

            h->data = tmp_data;
            adap->total_size -= adap->offset;
            adap->offset = 0;
        }

        if (h->data == NULL)
        {
            adp_error ("h->data is NULL.\n");
            return NULL;
        }

        if (h->data->size > size)
        {
            struct data_holder *new;
            struct aud_data *d1, *d2;

            adp_debug ("adp%p, split buffer %d into %d\n", adap, h->data->size, size);
            new = new_holder (adap);
            if (!new)
            {
                error ("no mem.\n");
                return NULL;
            }

            if (aud_data_split2 (h->data, size, &d1, &d2) < 0)
            {
                del_holder (adap, new);
                error ("cannot split. %d\n", size);
                return NULL;
            }
            aud_data_put (h->data);

            new->data = d1;
            h->data = d2;

            link_add (&adap->holder, &new->link);

            tmp_data = aud_data_get (d1);
        }
        else
            tmp_data = aud_data_get (h->data);

        return tmp_data;
    }

    new_data = aud_data_new (size);
    if (!new_data)
    {
        adp_error ("adp%p, no data for %d\n", adap, size);
        return NULL;
    }

    aud_data_set_caller (new_data);
    if (aud_data_adapter_copy (adap, new_data->data, size) < 0)
    {
        adp_error ("adp%p, cannot copy.. %d\n", adap, size);
        aud_data_put (new_data);
        return NULL;
    }

    adp_debug ("adp%p, data allocated %d\n", adap, size);
    return new_data;
}

struct aud_data *aud_data_adapter_dequeue (struct aud_data_adapter *adap)
{
    struct data_holder *h;
    struct aud_data *data;

    adp_debug ("adp%p, dequeue\n", adap);

    if (link_empty (&adap->holder))
    {
        adp_error ("adp%p, Oops. no more data\n", adap);
        return NULL;
    }

    h = link_first (struct data_holder, link, &adap->holder);

    if (adap->offset)
    {
        struct aud_data *tmp_data;

        adp_debug ("adp%p, remove first offset %d\n", adap, adap->offset);
        tmp_data = aud_data_region (h->data, adap->offset, h->data->size - adap->offset);
        if (!tmp_data)
        {
            adp_error ("adp%p, no mem.\n", adap);
            return NULL;
        }
        aud_data_put (h->data);

        h->data = tmp_data;
        adap->total_size -= adap->offset;
        adap->offset = 0;
    }

    adp_debug ("adp%p, del %p(%d)\n", adap, h->data, h->data->size);
    adap->total_size -= h->data->size;

    link_del (&h->link);
    data = h->data;
    del_holder (adap, h);

    adp_debug ("adp%p, remains %d. offset %d\n", adap, aud_data_adapter_size (adap), adap->offset);

    if (link_empty (&adap->holder))
    {
        adap->offset = 0;
        adap->total_size = 0;
    }

    return data;
}

struct aud_data *aud_data_adapter_peep (struct aud_data_adapter *adap)
{
    struct data_holder *h;

    adp_debug ("adp%p, peep. offset %d\n", adap, adap->offset);

    if (link_empty (&adap->holder))
    {
        adp_error ("adp%p, Oops. no more data\n", adap);
        return NULL;
    }

    h = link_first (struct data_holder, link, &adap->holder);
    return h->data;
}
