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
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "utils.h"

#include "common/log.h"

logm_define (comutil, log_level_noti);

#define trace(fmt,args...)      logm_trace(comutil,fmt,##args)
#define debug(fmt,args...)      logm_debug(comutil,fmt,##args)
#define info(fmt,args...)       logm_info(comutil,fmt,##args)
#define noti(fmt,args...)       logm_noti(comutil,fmt,##args)
#define warn(fmt,args...)       logm_warning(comutil,fmt,##args)
#define error(fmt,args...)      logm_error(comutil,fmt,##args)

char *audutil_strdup_vprintf (const char *fmt, va_list ap)
{
    char *out;
    int size;

    size = vsnprintf (NULL, 0, fmt, ap);
    size++;
    out = malloc (size);
    if (!out)
    {
        error ("no mem. %d\n", size);
        return NULL;
    }

    vsnprintf (out, size, fmt, ap);

    return out;
}

char *audutil_strdup_printf (const char *fmt, ...)
{
    char *out;
    va_list ap;

    va_start (ap, fmt);
    out = audutil_strdup_vprintf (fmt, ap);
    va_end (ap);

    return out;
}

char *audutil_append_vprintf (char *str, unsigned int *off, const char *fmt, va_list ap)
{
    char *out;
    int size;

    size = vsnprintf (NULL, 0, fmt, ap);
    size++;
    out = realloc (str, *off + size);
    if (!out)
    {
        error ("no mem. %d\n", *off + size);
        return str;
    }

    *off += vsnprintf (out + *off, size, fmt, ap);

    return out;
}

char *audutil_append_printf (char *str, unsigned int *off, const char *fmt, ...)
{
    char *out;
    va_list ap;

    va_start (ap, fmt);
    out = audutil_append_vprintf (str, off, fmt, ap);
    va_end (ap);

    return out;
}

const struct audutil_opt *audutil_set_opts (const struct audutil_opt *opts, char **argv)
{
    if (!argv[0])
        return NULL;

    while (opts->name)
    {
        if (!strcmp (argv[0], opts->name))
        {
            if (opts->type == opt_int)
            {
                int *ptr = opts->ptr;

                if (argv[1])
                    *ptr = strtoul (argv[1], NULL, 0);
                else
                    *ptr = 0;
            }
            else if (opts->type == opt_bool)
            {
                bool *ptr = opts->ptr;

                if (argv[1] && (!strcmp (argv[1], "on") || !strcmp (argv[1], "true")))
                    *ptr = true;
                else
                    *ptr = false;
            }

            return opts;
        }

        opts++;
    }

    return NULL;
}

void audutil_print_opt (const struct audutil_opt *opt)
{
    if (opt->type == opt_bool)
        logm_message ("%s %s\n", opt->name, *(bool *) opt->ptr ? "on" : "off");
    else if (opt->type == opt_int)
        logm_message ("%s %d\n", opt->name, *(int *) opt->ptr);
}
