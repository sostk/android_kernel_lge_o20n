/*
 * Copyright (c) 2018 by SIC Lab. LG Electronics Inc.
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
#include <stddef.h>

#include "os/wrapper.h"

#include "meta_data.h"

#include "util/utils.h"
#include "common/log.h"

logm_define (aud_meta_bufdata, log_level_noti);

#define trace(fmt,args...)      logm_trace(aud_meta_bufdata,fmt,##args)
#define debug(fmt,args...)      logm_debug(aud_meta_bufdata,fmt,##args)
#define info(fmt,args...)       logm_info(aud_meta_bufdata,fmt,##args)
#define noti(fmt,args...)       logm_noti(aud_meta_bufdata,fmt,##args)
#define warn(fmt,args...)       logm_warning(aud_meta_bufdata,fmt,##args)
#define error(fmt,args...)      logm_error(aud_meta_bufdata,fmt,##args)

#define META_MAGIC 0xADCCADCC

#ifndef container_of
#define container_of(type,member,ptr) (type*)(((long)(ptr))-(long)(&((type *)(0))->member))
#endif

struct aud_meta_data_cache
{
    int size;

    struct aud_spinlock lock;

    struct link allocated;
    int count_allocated;

    struct link freed;
    int count_freed;
};

static struct aud_meta_data_cache meta_caches[] = {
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

static void __attribute__ ((constructor)) meta_cache_initializer (void)
{
    int i;

    for (i = 0; i < (sizeof (meta_caches) / sizeof (meta_caches[0])); i++)
    {
        aud_spin_init (&meta_caches[i].lock);
        link_init (&meta_caches[i].allocated);
        link_init (&meta_caches[i].freed);
    }
}

static void meta_data_destroy (struct aud_meta_data *obj)
{
    struct aud_meta_data *data = obj;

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
}

int aud_meta_data_gc (void)
{
    int i;
    int all_freed_size;
    int all_freed_count;

    all_freed_size = 0;
    all_freed_count = 0;
    for (i = 0; i < (sizeof (meta_caches) / sizeof (meta_caches[0])); i++)
    {
        int freed_size;
        int freed_count;

        freed_size = 0;
        freed_count = 0;
        aud_spin_lock_irqsave (&meta_caches[i].lock);
        while (!link_empty (&meta_caches[i].freed))
        {
            struct aud_meta_data *data;

            data = link_first (struct aud_meta_data, cache_link, &meta_caches[i].freed);
            freed_size += data->cache->size;
            freed_count++;
            all_freed_size += data->cache->size;
            all_freed_count++;
            link_del (&data->cache_link);
            data->cache->count_freed--;
            data->cache = NULL;

            meta_data_destroy (data);
        }
        aud_spin_unlock_irqrestore (&meta_caches[i].lock);
        noti ("size %5x freed size %d, count %d\n", meta_caches[i].size, freed_size, freed_count);
    }
    noti ("all freed size %d, count %d\n", all_freed_size, all_freed_count);

    return 0;
}

#if (ADEC_OPT_CODE == CODE_DSP)
#include "symbol_table.h"

static int do_backtrace_alloc;

static struct audutil_opt debug_opts[] = {
    audutil_define_opt (int, do_backtrace_alloc),
    {},
};

int aud_meta_cache (int argc, char **argv)
{
    if (argv[1] && !strcmp (argv[1], "gc"))
        return aud_meta_data_gc ();

    if (argv[1] && !strcmp (argv[1], "status"))
    {
        int i;
        for (i = 0; i < (sizeof (meta_caches) / sizeof (meta_caches[0])); i++)
        {
            logm_message ("size %5x free count %d, allocated count %d\n", meta_caches[i].size,
                meta_caches[i].count_freed, meta_caches[i].count_allocated);
        }
        return 0;
    }

    if (argv[1] && !strcmp (argv[1], "return_addr"))
    {
        int i;
        for (i = 0; i < (sizeof (meta_caches) / sizeof (meta_caches[0])); i++)
        {
            struct aud_meta_data_cache *cache = &meta_caches[i];
            struct aud_meta_data *data;
            int count;

            aud_spin_lock_irqsave (&cache->lock);
            logm_message ("size %5x free count %d, allocated count %d\n", cache->size,
                cache->count_freed, cache->count_allocated);

            count = 0;
            for_each_link_entry (data, &cache->allocated, cache_link)
            {
                logm_message ("%2d. %p %s(), %p %s()\n", count,
                    data->return_addr, symbol_get_name ((long) data->return_addr, NULL),
                    data->return_addr2, symbol_get_name ((long) data->return_addr2, NULL));
                count++;
                if (count > 20)
                    break;
            }
            aud_spin_unlock_irqrestore (&cache->lock);
        }
        return 0;
    }

    if (argv[1] && !strcmp (argv[1], "set"))
    {
        const struct audutil_opt *opt;

        opt = audutil_set_opts (debug_opts, &argv[2]);
        if (opt)
        {
            if (opt->type == opt_bool)
                logm_message ("%s %s\n", opt->name, *(bool *) opt->ptr ? "on" : "off");
            else if (opt->type == opt_int)
                logm_message ("%s %d\n", opt->name, *(int *) opt->ptr);
        }
        return 0;
    }

    return 0;
}
#endif

void aud_meta_data_free (void *buf)
{
    struct aud_meta_data *data = NULL;
    data = (struct aud_meta_data *) (buf - offsetof (struct aud_meta_data, data));
    if (!data)
    {
        error ("invalid address\n");
        return;
    }
    debug ("free %p\n", data);

    if (data->magic != META_MAGIC)
    {
        warn ("not allocated with meta alloc\n (%p)\n", buf);
        free (buf);
        return;
    }

#if (ADEC_OPT_CODE == CODE_DSP)
    data->return_addr = NULL;
    data->return_addr2 = NULL;
#endif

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
}

void *aud_meta_data_new (int size)
{
    struct aud_meta_data *new;
    struct aud_meta_data_cache *cache;
    int alloc_size;
    int i;

    /* search in caches */
    cache = NULL;
    for (i = 0; i < (sizeof (meta_caches) / sizeof (meta_caches[0])); i++)
    {
        if (size <= meta_caches[i].size)
        {
            aud_spin_lock_irqsave (&meta_caches[i].lock);
            if (link_empty (&meta_caches[i].freed))
            {
                cache = &meta_caches[i];
                break;
            }

            new = link_first (struct aud_meta_data, cache_link, &meta_caches[i].freed);
            debug ("new %p\n", new);
            link_del (&new->cache_link);
            meta_caches[i].count_freed--;

#if (ADEC_OPT_CODE == CODE_DSP)
            new->return_addr = __builtin_return_address (0);
            new->return_addr2 = __builtin_return_address (1);
#endif
            link_add (&meta_caches[i].allocated, &new->cache_link);
            meta_caches[i].count_allocated++;
            aud_spin_unlock_irqrestore (&meta_caches[i].lock);

            return new->data;
        }
    }
    if (!cache)
    {
        error ("no cache for size %d\n", size);
        return NULL;
    }

    /* allocate new one */
    alloc_size = sizeof (*new) + cache->size;
    new = malloc (alloc_size);
    if (!new)
    {
        error ("no mem\n");
        if (cache)
            aud_spin_unlock_irqrestore (&cache->lock);
        return NULL;
    }

    memset (new, 0, sizeof (*new));

    new->magic = META_MAGIC;

    /* add to cache list */
    link_add (&cache->allocated, &new->cache_link);
    new->cache = cache;
    cache->count_allocated++;
#if (ADEC_OPT_CODE == CODE_DSP)
    new->return_addr = __builtin_return_address (0);
    new->return_addr2 = __builtin_return_address (1);
    if (do_backtrace_alloc)
    {
        extern int dump_backtrace (unsigned long *sp);

        do_backtrace_alloc--;
        dump_backtrace (NULL);
    }
#endif
    aud_spin_unlock_irqrestore (&cache->lock);
    debug ("new cache. cache size %x for size %x. at %p\n", cache->size, size,
        __builtin_return_address (0));

    return new->data;
}
