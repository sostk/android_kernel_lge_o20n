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

#ifndef _COMMON_MODULE_OBJECT_H_
#define _COMMON_MODULE_OBJECT_H_

#include "common/link.h"

struct aud_object_class_desc;
struct aud_object_class
{
    struct aud_object_class_desc *desc;
};

struct aud_object_class_desc
{
    struct link list;
    struct link mreg_list;

    struct aud_object_class *object_class;
    struct aud_object_class_desc *parent;

    const char *name;
    int sizeof_class;
    int (*class_init) (void *);
};

struct aud_object_class *aud_object_class_get (struct aud_object_class_desc *desc);
struct aud_object_class *aud_object_class_gets (const char *name);
int aud_object_class_foreach (int (*each_class) (void *priv, struct aud_object_class *), void *priv);

extern int aud_object_class_register (struct aud_object_class_desc *);

#define AUD_MOBJECT_DEFINE(_name, _parent, struct_class) \
extern struct aud_object_class_desc __aud_object_class_##_parent; \
static int aud_object_class_init_##_name (struct_class *); \
struct aud_object_class_desc __aud_object_class_##_name = \
{ \
    .name = #_name, \
    .parent = &__aud_object_class_##_parent, \
    .sizeof_class = sizeof (struct_class), \
    .class_init = (int (*) (void *))aud_object_class_init_##_name, \
}; \
static void __attribute__ ((constructor)) __aud_object_register_##_name(void) \
{ \
    aud_object_class_register (&__aud_object_class_##_name); \
}

#endif
