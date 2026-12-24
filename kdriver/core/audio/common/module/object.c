
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "object.h"

#include "common/log.h"

logm_define (aud_obj, log_level_noti);

#define trace(fmt,args...)      logm_trace(aud_obj,fmt,##args)
#define debug(fmt,args...)      logm_debug(aud_obj,fmt,##args)
#define info(fmt,args...)       logm_info(aud_obj,fmt,##args)
#define noti(fmt,args...)       logm_noti(aud_obj,fmt,##args)
#define error(fmt,args...)      logm_error(aud_obj,fmt,##args)


struct aud_object_class_desc __aud_object_class_base = {
    .name = "base",
};

struct link class_desc_root = LINK_INITIALIZER (class_desc_root);

int aud_object_class_register (struct aud_object_class_desc *class_desc)
{
    link_add_tail (&class_desc_root, &class_desc->list);

    return 0;
}

static int init_class (struct aud_object_class *class, struct aud_object_class_desc *desc)
{
    if (desc->parent)
        init_class (class, desc->parent);

    info ("init class %s\n", desc->name);
    if (desc->class_init)
        desc->class_init (class);

    return 0;
}

struct aud_object_class *aud_object_class_get (struct aud_object_class_desc *desc)
{
    if (desc->object_class)
        return desc->object_class;

    info ("initialize class %s\n", desc->name);
    desc->object_class = calloc (1, desc->sizeof_class);
    if (!desc->object_class)
    {
        error ("no mem. %d for %s\n", desc->sizeof_class, desc->name);
        return NULL;
    }

    desc->object_class->desc = desc;
    init_class (desc->object_class, desc);

    return desc->object_class;
}

struct aud_object_class *aud_object_class_gets (const char *name)
{
    struct aud_object_class_desc *now, *desc;

    desc = NULL;
    for_each_link_entry (now, &class_desc_root, list)
    {
        if (!strcmp (now->name, name))
        {
            desc = now;
            break;
        }
    }

    if (!desc)
    {
        error ("no such class desc. %s\n", name);
        return NULL;
    }

    return aud_object_class_get (desc);
}

int aud_object_class_foreach (int (*each_class) (void *priv, struct aud_object_class *), void *priv)
{
    struct aud_object_class_desc *desc;
    int ret;

    ret = 0;
    for_each_link_entry (desc, &class_desc_root, list)
    {
        ret = each_class (priv, aud_object_class_get (desc));
        if (ret < 0)
            break;
    }

    return ret;
}

static int debug_print_class (void *priv, struct aud_object_class *class)
{
    struct aud_object_class_desc *desc;
    int depth;

    desc = class->desc;
    logm_message ("class %s\n", desc->name);

    depth = 0;
    while (desc->parent)
    {
        depth += 2;
        desc = desc->parent;
        logm_message ("%*s<- inherit %s\n", depth, "", desc->name);
    }
    return 0;
}

int debug_object (int argc, char **argv)
{
    if (argv[1] && !strcmp (argv[1], "class"))
    {
        logm_message ("dump all class..\n");
        aud_object_class_foreach (debug_print_class, NULL);
        logm_message ("done.\n");
        return 0;
    }

    return 0;
}
