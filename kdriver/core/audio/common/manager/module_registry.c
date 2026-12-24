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
 ****************************************************************************
@file   module_registry.c
@brif
    - ADEC Module Registry 관련 Struct 및 Function 정의

@author     wonseon.heo (wonseon.heo@lge.com)
@date       2017-12-11
@version    1.0.0
@see        http://www.lge.com

*****************************************************************************/
#include <stdarg.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "common/aud_config.h"
#include "util/utils.h"
#include "module_registry.h"
#include "common/log.h"
#include "imc/adec_imc.h"
#include "imc/adec_imc_cmd.h"
#include "imc/cmd/module_cmd_connection.h"
#include "imc/cmd/module_cmd_registry.h"
#include "imc/aimc.h"
#include "imc/aimc_internal.h"
#include "buffer/adec_buf.h"
#include "buffer/data.h"
#include "module/object.h"
#include "module/starter.h"
#include "module/uid.h"

logm_define (man_registry, log_level_noti);

#define trace(fmt,args...)      logm_trace(man_registry,fmt,##args)
#define debug(fmt,args...)      logm_debug(man_registry,fmt,##args)
#define info(fmt,args...)       logm_info(man_registry,fmt,##args)
#define noti(fmt,args...)       logm_noti(man_registry,fmt,##args)
#define error(fmt,args...)      logm_error(man_registry,fmt,##args)

#define AUD_MODID_INTERNAL(imc,index)   AUD_MODID_UID(aimc_get_processor_id(imc),0,AUD_MODID_INTERNAL_BASE+(index))
#define AUD_MODID_IS_INTERNAL(imc,uid)  ( \
        AUD_MODID_PROC(uid) == aimc_get_processor_id(imc) && \
        AUD_MODID_MODIMPL(uid) == 0 && \
        AUD_MODID_MODINDEX(uid) >= AUD_MODID_INTERNAL_BASE && \
        AUD_MODID_MODINDEX(uid) <= AUD_MODID_INTERNAL_MAX \
        )

static struct link module_implements = LINK_INITIALIZER (module_implements);
static struct link class_implements = LINK_INITIALIZER (class_implements);

struct registry
{
    struct aimc *imc;
};

static int aud_mregistry_class_foreach (int (*each_class) (void *priv, struct aud_object_class *),
    void *priv)
{
    struct aud_object_class_desc *desc;
    int ret;

    ret = 0;
    for_each_link_entry (desc, &class_implements, mreg_list)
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

int debug_mreg (int argc, char **argv)
{
    if (argv[1] && !strcmp (argv[1], "class"))
    {
        logm_message ("dump all implement class..\n");
        aud_mregistry_class_foreach (debug_print_class, NULL);
        logm_message ("done.\n");
        return 0;
    }

    return 0;
}

void aud_mregistry_add_class (struct aud_object_class_desc *desc)
{
    link_add_tail (&class_implements, &desc->mreg_list);
}

void ModuleRegistry_Register (struct aud_module_impl *impl)
{
    impl->initial_log_mask = 0x7;       // err, warn, noti

    link_init (&impl->instances);
    link_add ((&module_implements), &impl->implement_link);
}

void ModuleRegistry_RegisterNamef (struct aud_module_impl *impl_templ, void *priv,
    const char *name_fmt, ...)
{
    va_list ap;
    char *name;
    struct aud_module_impl *impl_heap;

    va_start (ap, name_fmt);
    name = audutil_strdup_vprintf (name_fmt, ap);
    va_end (ap);

    if (!name)
    {
        error ("no name??\n");
        free (name);
        return;
    }

    impl_heap = malloc (sizeof (*impl_templ));
    if (!impl_heap)
    {
        error ("no mem???\n");
        free (name);
        return;
    }

    memcpy (impl_heap, impl_templ, sizeof (*impl_templ));
    impl_heap->name = name;
    impl_heap->impl_priv = priv;

    ModuleRegistry_Register (impl_heap);
}

struct aud_module *ModuleRegistry_SearchInstByUid (const unsigned int uid)
{
    struct aud_module_impl *impl = NULL;
    struct aud_module *module = NULL;
    struct aud_object_class_desc *desc;

    for_each_link_entry (impl, &module_implements, implement_link)
    {
        for_each_link_entry (module, &impl->instances, instance_link)
        {
            if (module->uid == uid)
                return module;
        }
    }

    for_each_link_entry (desc, &class_implements, mreg_list)
    {
        impl = (struct aud_module_impl *) aud_object_class_get (desc);
        if (!impl)
            break;

        for_each_link_entry (module, &impl->instances, instance_link)
        {
            if (module->uid == uid)
                return module;
        }
    }

    return NULL;
}

struct aud_module *ModuleRegistry_SearchInstByName (const char *name)
{
    struct aud_module_impl *impl = NULL;
    struct aud_module *module = NULL;
    struct aud_object_class_desc *desc;

    for_each_link_entry (impl, &module_implements, implement_link)
    {
        for_each_link_entry (module, &impl->instances, instance_link)
        {
            if (!strcmp (module->name, name))
                return module;
        }
    }

    for_each_link_entry (desc, &class_implements, mreg_list)
    {
        impl = (struct aud_module_impl *) aud_object_class_get (desc);
        if (!impl)
            break;

        for_each_link_entry (module, &impl->instances, instance_link)
        {
            if (!strcmp (module->name, name))
                return module;
        }
    }

    return NULL;
}

struct aud_module_impl *ModuleRegistry_SearchModuleImpl (const char *module_name)
{
    struct aud_module_impl *impl = NULL;
    struct aud_object_class_desc *desc;

    for_each_link_entry (impl, &module_implements, implement_link)
    {
        if (!strcmp (module_name, impl->name))
            return impl;
    }

    for_each_link_entry (desc, &class_implements, mreg_list)
    {
        if (!strcmp (module_name, desc->name))
        {
            impl = (struct aud_module_impl *) aud_object_class_gets (module_name);
            if (impl)
                return impl;

            break;
        }
    }

    return NULL;
}

struct internal_hold
{
    struct link link;
    int index;
    struct aud_module *inst;
};

static struct link internal_hold_root = LINK_INITIALIZER (internal_hold_root);
static int internal_index_last;

int debug_reg (int argc, char **argv)
{
    if (argv[1] && !strcmp (argv[1], "internal_list"))
    {
        struct internal_hold *ihold;

        logm_message ("list internal implements..\n");
        for_each_link_entry (ihold, &internal_hold_root, link)
            logm_message ("  %05d, 0x%08x, %s\n", ihold->index, ihold->inst->uid,
            ihold->inst->name);
        logm_message ("done.\n");
        return 0;
    }

    if (argv[1] && !strcmp (argv[1], "initial_log_level") && argv[2] && argv[3])
    {
        struct aud_module_impl *impl;

        logm_message ("initial log level for \"%s\". %s\n", argv[2], argv[3]);
        impl = ModuleRegistry_SearchModuleImpl (argv[2]);
        if (impl)
        {
            int level;

            level = atoi (argv[3]);
            impl->initial_log_mask = (1U << level) - 1;
        }
        else
            logm_message ("no seach implement. %s\n", argv[2]);
        return 0;
    }

    return 0;
}

static int get_empty_internal_index (void)
{
    int iindex;

    iindex = internal_index_last + 1;
    while (iindex != internal_index_last)
    {
        struct internal_hold *ihold;
        bool have_same;

        have_same = false;
        for_each_link_entry (ihold, &internal_hold_root, link)
        {
            if (ihold->index == iindex)
            {
                have_same = true;
                break;
            }
        }
        if (!have_same)
            break;

        if (iindex == AUD_MODID_INTERNAL_NUM)
            iindex = 0;
    }
    if (iindex == internal_index_last)
    {
        return 0;
    }

    internal_index_last = iindex;
    return iindex;
}

/* not thread safe. must be called at main thread */
struct aud_module *aud_registry_create_instance_param (struct aimc *imc, const char *impl_name,
    unsigned int uid, const char *param)
{
    struct aud_module_impl *impl;
    struct aud_module *new_module;
    unsigned int selected_uid;
    int iindex;

    // find module impl
    impl = ModuleRegistry_SearchModuleImpl (impl_name);
    if (impl == NULL)
    {
        error ("unable to find module implementation\n");
        return NULL;
    }

    /* select uid */
    selected_uid = uid;
    iindex = 0;
    if (selected_uid == 0)
    {
        iindex = get_empty_internal_index ();
        if (iindex == 0)
        {
            error ("no more internal instance index for %s. %d\n", impl_name, internal_index_last);
            return NULL;
        }

        selected_uid = AUD_MODID_INTERNAL (imc, iindex);
    }

    info ("create %s(%08x), %s\n", impl_name, selected_uid, param ? param : "<null>");

    new_module = aud_module_constructor (imc, impl, selected_uid, param);

    if (uid == 0)
    {
        struct internal_hold *ihold;

        ihold = calloc (1, sizeof (*ihold));
        if (!ihold)
            error ("no mem\n");
        else
        {
            ihold->inst = new_module;
            ihold->index = iindex;

            link_add_tail (&internal_hold_root, &ihold->link);
        }
    }

    // register command handler
    aimc_register_command_handler (imc, selected_uid, impl->cmd, new_module);

    return new_module;
}

struct aud_module *aud_registry_create_instance (struct aimc *imc, const char *impl_name,
    unsigned int uid)
{
    return aud_registry_create_instance_param (imc, impl_name, uid, NULL);
}

void aud_registry_destroy_instance (struct aimc *imc, struct aud_module *module)
{
    info ("destroy %s(%08x)\n", module->impl->name, module->uid);

    aimc_unregister_command_handler (imc, module->uid);

    if (AUD_MODID_IS_INTERNAL (imc, module->uid))
    {
        struct internal_hold *ihold;
        int iindex;
        bool found;

        found = false;
        iindex = AUD_MODID_MODINDEX (module->uid) - AUD_MODID_INTERNAL_BASE;
        for_each_link_entry (ihold, &internal_hold_root, link)
        {
            if (ihold->index == iindex)
            {
                if (ihold->inst != module)
                {
                    error ("wrong inst, iindex. (%p, %p), (%d, %d), 0x%08x\n", module, ihold->inst,
                        iindex, ihold->index, module->uid);
                    error ("%s, %s\n", ihold->inst->name, module->name);
                }

                link_del (&ihold->link);
                free (ihold);
                found = true;
                break;
            }
        }

        if (!found)
            error ("unknown internal module. %s(0x%08x)\n", module->name, module->uid);
    }

    aud_module_destructor (module);
}

static int regcmd_create_module (struct registry *registry, const char *name, unsigned int uid)
{
    struct aud_module *module;
    char *param;

    module = NULL;
    // name : implementation name + module parameter. ex) "fader" or "hdmi0?bcbase=0x12340000&bcsize=0x1000"
    param = strchr (name, '?');
    if (param)
    {
        int name_len = (long) param - (long) name;
        char *impl_name = malloc (name_len + 1);

        if (impl_name)
        {
            strncpy (impl_name, name, name_len);
            impl_name[name_len] = 0;

            param++;

            module = aud_registry_create_instance_param (registry->imc, impl_name, uid, param);
            free (impl_name);
        }
        else
            error ("no mem\n");
    }
    else
        module = aud_registry_create_instance (registry->imc, name, uid);

    if (!module)
    {
        error ("cannot create \"%s\"\n", name);
        return -1;
    }

    return 0;
}

static int ModuleRegistry_ProcessCmd (void *_module, unsigned int cmd, void *param,
    unsigned int param_len)
{
    unsigned int result = 0;
    struct registry *registry = (struct registry *) _module;
    trace ("received: %08x\n", cmd);

    switch (cmd)
    {
        case REGISTRY_CMD_CREATE_MODULE:
        {
            RegistryCmdCreateModule *p = param;
            result = regcmd_create_module (registry, p->name, p->uid);
            break;
        }

        case REGISTRY_CMD_CREATE_MODULE2:
        {
            RegistryCmdCreateModule2 *p = param;
            if (param_len < p->name_len + sizeof (*p))
            {
                error ("too small param_len. uid 0x%08x, name_len %d, param_len %d\n", p->uid,
                    p->name_len, param_len);
                result = -1;
            }
            else
                result = regcmd_create_module (registry, p->name, p->uid);
            break;
        }

        case REGISTRY_CMD_DESTROY_MODULE:
        {
            struct aud_module *module = NULL;
            RegistryCmdDestroyModule *cmdDestroyModule;
            cmdDestroyModule = (RegistryCmdDestroyModule *) param;

            module = ModuleRegistry_SearchInstByUid (cmdDestroyModule->uid);
            if (module == NULL)
            {
                error ("unable to find module. 0x%08x\n", cmdDestroyModule->uid);
                return -ADEC_ERR_NULL;
            }
            info ("destroy %s(%08x)\n", module->impl->name, module->uid);

            aud_registry_destroy_instance (registry->imc, module);
            break;
        }

        default:
            result = aud_module_default_handler (_module, cmd, param, param_len);
            break;
    }

    return result;
}

static int each_class_add_impl (void *priv, struct aud_object_class *class)
{
    struct aimc *imc = priv;
    struct aud_module_impl *impl = (void *) class;

    aimc_add_implement (imc, impl->name, 1);
    if (impl->mem_def)
    {
        int i;

        // count mem_defs
        for (i = 0; impl->mem_def[i].max_num_au != 0; i++);
        // send mem_def from last. module_list can use first def num as number of definitions
        for (--i; i >= 0; i--)
        {
            aimc_add_port_buf_def (imc, impl->name, i, impl->mem_def[i].max_num_au,
                impl->mem_def[i].max_access_size);
        }
    }

    return 0;
}

struct registry *ModuleRegistry_Init (struct aimc *imc)
{
    struct registry *handle_registry;
    int result;
    struct aud_module_impl *impl;

    handle_registry = ADEC_CALLOC (NULL, sizeof (struct registry), struct registry);
    handle_registry->imc = imc;

    aimc_add_processor (imc);
    for_each_link_entry (impl, &module_implements, implement_link)
    {
        each_class_add_impl (imc, (void *) impl);
    }
    aud_mregistry_class_foreach (each_class_add_impl, imc);
    aimc_add_processor_done (imc);

    // Register Command Handler
    result = aimc_register_command_handler (imc,
        AUD_MODID_REGISTRY (aimc_get_core (imc)), ModuleRegistry_ProcessCmd, handle_registry);

    if (result < 0)
        error ("Registry Command Handler Error\n");

    return handle_registry;
}


void ModuleRegistry_Cleanup (struct registry *registry)
{
    ADEC_FREE (NULL, registry);
}


static int dump_inst (struct aud_module *inst)
{
    struct aud_port *port;

#define print_port(n,f) logm_message("  "#n"=%"f"\n", port->n);
    logm_message ("instance %p\n", inst);
    logm_message ("uid=%08x\n", inst->uid);
    logm_message ("implement=%p(%s)\n", inst->impl, inst->impl->name);
    logm_message ("input ports..\n");
    aud_link_foreach (&inst->input_port_root, port)
    {
        logm_message ("  port=%p\n", port);
        print_port (number, "d");
        print_port (pending_obj_alloced, "d");
        print_port (pending_obj_num, "d");
        print_port (legacy_buf, "p");
        print_port (up_peer, "p");
        print_port (flag, "x");
    }
    aud_link_foreach_end (&inst->input_port_root);
    logm_message ("ouput ports..\n");
    aud_link_foreach (&inst->output_port_root, port)
    {
        struct aud_port *pport;
        logm_message ("  port=%p\n", port);
        print_port (number, "d");
        print_port (pending_obj_alloced, "d");
        print_port (pending_obj_num, "d");
        print_port (legacy_buf, "p");
        logm_message ("  down_peers..\n");
        aud_link_foreach (&port->down_peer_root, pport)
        {
            logm_message ("    port=%p\n", pport);
        }
        aud_link_foreach_end (&port->down_peer_root);
        print_port (flag, "x");
    }
    aud_link_foreach_end (&inst->output_port_root);
    logm_message ("\n");

    return 0;
}

static int each_class_each_inst (void *priv, struct aud_object_class *class)
{
    struct aud_module_impl *impl = (void *) class;
    int (*func) (struct aud_module * inst) = priv;
    struct aud_module *inst;

    for_each_link_entry (inst, &impl->instances, instance_link)
    {
        if (!AUD_MODID_IS_INTERNAL (inst->aimc, inst->uid))
            func (inst);
    }

    return 0;
}

static int for_each_inst (int (*func) (struct aud_module * inst))
{
    struct aud_module_impl *impl;

    for_each_link_entry (impl, &module_implements, implement_link)
    {
        each_class_each_inst (func, (void *) impl);
    }
    aud_mregistry_class_foreach (each_class_each_inst, func);

    return 0;
}

static const struct audutil_opt debug_opts[] = {
    {},
};

int debug_registry (int argc, char **argv)
{
    const struct audutil_opt *opt;

    opt = audutil_set_opts (debug_opts, argv + 1);
    if (opt)
    {
        audutil_print_opt (opt);
        return 0;
    }

    return 0;
}

int debug_registry_dump (int argc, char **argv)
{
    for_each_inst (dump_inst);

    return 0;
}

static int dot_connection (struct aud_module *inst)
{
    struct aud_port *port;

    aud_link_foreach (&inst->output_port_root, port)
    {
        struct aud_port *peer;

        aud_link_foreach (&port->down_peer_root, peer)
        {
            logm_message (" %s_%08x_%p_out%x -> %s_%08x_%p_in%x [style=\"dashed\"]\n",
                port->module->impl->name, port->module->uid, port, port->number,
                peer->module->impl->name, peer->module->uid, peer, peer->number);
        }
        aud_link_foreach_end (&port->down_peer_root);
    }
    aud_link_foreach_end (&inst->output_port_root);

    return 0;
}

int _dot_registry_connection (void)
{
    for_each_inst (aud_module_dot);
    for_each_inst (dot_connection);

    return 0;
}

int dot_registry (int argc, char **argv)
{
    logm_message ("digraph {\n");
    logm_message (" rankdir=\"LR\";\n");

    _dot_registry_connection ();

    logm_message ("}\n");

    return 0;
}

int audreg_print_property (int argc, char **argv)
{
    struct aud_module *inst;
    const char *magic;
    unsigned int uid;
    char *props;

    // argv[1] : magic string
    // argv[2] : module uid
    if (argc < 3)
        return -1;

    magic = argv[1];
    uid = strtoul (argv[2], NULL, 0);

    inst = ModuleRegistry_SearchInstByUid (uid);
    logm_message ("%s: start\n", magic);
    if (inst)
    {
        props = aud_module_prop_str (inst, "%s=%s\n");
        logm_message ("%s", props);
        free (props);
    }
    else
        logm_message ("no instance for uid %s\n", argv[2]);
    logm_message ("%s: end\n", magic);

    return 0;
}
