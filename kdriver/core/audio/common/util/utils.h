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

#ifndef _COMMON_UTIL_UTILS_H_
#define _COMMON_UTIL_UTILS_H_

#include <stdarg.h>

char *audutil_strdup_vprintf (const char *fmt, va_list ap);
char *audutil_strdup_printf (const char *fmt, ...)
                __attribute__((format (printf,1,2)));

char *audutil_append_vprintf (char *str, unsigned int *off, const char *fmt, va_list ap);
char *audutil_append_printf (char *str, unsigned int *off, const char *fmt, ...)
                __attribute__((format (printf,3,4)));

struct audutil_opt
{
    enum
    {
        opt_int,
        opt_bool,
    } type;
    const char *name;
    void *ptr;
};
#define audutil_define_opt(type,var) \
    { opt_##type, #var, &(var), }

const struct audutil_opt * audutil_set_opts (const struct audutil_opt *opts, char **argv);
void audutil_print_opt (const struct audutil_opt *opt);

#endif
