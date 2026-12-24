
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "buffer/data.h"
#include "module/object.h"
#include "module/bin.h"
#include "module/adec_module.h"
#include "manager/module_connector.h"

#include "module/mlog.h"

AUD_MOBJECT_DEFINE (bin, module, struct aud_module_bin_impl);

logm_define (bin, log_level_noti);

#define trace(bin, fmt,...)      logm_trace(bin, "%s: " fmt,bin->module.name, ##__VA_ARGS__)
#define debug(bin, fmt,...)      logm_debug(bin, "%s: " fmt,bin->module.name, ##__VA_ARGS__)
#define info(bin, fmt,...)       logm_info(bin, "%s: " fmt,bin->module.name, ##__VA_ARGS__)
#define noti(bin, fmt,...)       logm_noti(bin, "%s: " fmt,bin->module.name, ##__VA_ARGS__)
#define error(bin, fmt,...)      logm_error(bin, "%s: " fmt,bin->module.name, ##__VA_ARGS__)

struct inst_holder
{
    struct link link;

    struct aud_module *inst;
    const char *name;
    int index;
};

struct port_holder
{
    struct link link;

    struct aud_module *inst;
    struct aud_port *port;
    int bin_port;
};

struct aud_module_binout
{
    struct aud_module module;

    struct aud_module_bin *bin;
    int bin_output_port;
};

struct cmd_holder
{
    struct link link;

    unsigned int cmd;
    unsigned int param_len;
    void *param;
};

static struct port_holder *bin_find_port (struct aud_module_bin *bin, struct link *port_root,
    int port_number)
{
    struct port_holder *pholder;

    debug (bin, "find port%d\n", port_number);

    //find port holder
    for_each_link_entry (pholder, port_root, link)
    {
        trace (bin, "port holder %d , port number %d\n", pholder->bin_port, port_number);

        if (pholder->bin_port == port_number)
        {
            debug (bin, "find input port%d\n", pholder->bin_port);
            return pholder;
        }
    }

    debug (bin, "no matched port\n");
    return NULL;
}

/*
 * find instance in @inst_root with name or index.
 * inst_name : name of findng instance.  if inst_name is NULL, ignore.
 * index     : index of findng instance. if index     is -1, ignore.
 */
struct aud_module *bin_find_instance (struct aud_module_bin *bin, struct link *inst_root,
    const char *inst_name, int index)
{
    struct inst_holder *iholder;

    for_each_link_entry (iholder, inst_root, link)
    {
        bool name_matched = true;
        bool index_matched = true;

        debug (bin, "compare %s(%d) with %s(%d)\n", (inst_name) ? inst_name : "NULL", index,
            iholder->name, iholder->index);

        name_matched = ((inst_name == NULL) ? true : !(strcmp (inst_name, iholder->name)));
        index_matched = ((index < 0) ? true : (index == iholder->index));

        debug (bin, "name_matched = %s, index_matched %s\n", (name_matched) ? "TRUE" : "FALSE",
            (index_matched) ? "TRUE" : "FALSE");

        if (name_matched && index_matched)
            return iholder->inst;
    }

    debug (bin, "no instance. %s(%d)\n", (inst_name) ? inst_name : "NULL", index);
    return NULL;
}

static int bin_event (struct aud_module *module, struct aud_port *port, struct aud_event *event)
{
    struct aud_module_bin *bin = (void *) module;
    struct port_holder *pholder;

    info (bin, "port%d, event %s\n", port ? port->number : -1, aud_event_name (event));

    if (AUD_EVENT_IS_DOWNWARD (event))
        pholder = bin_find_port (bin, &bin->input_port_root, port->number);
    else
        pholder = bin_find_port (bin, &bin->output_port_root, port->number);

    if (pholder)
        return aud_module_event (pholder->inst, pholder->port, event);

    // do default event function
    return aud_module_default_event (module, port, event);
}


static int bin_cmd (void *arg, unsigned int cmd, void *param, unsigned int param_len)
{
    struct aud_module *module = arg;
    struct aud_module_bin *bin = (void *) module;
    struct inst_holder *iholder = NULL;
    struct cmd_holder *cholder = NULL;

    info (bin, "command %08x (param = %p, len = %d)\n", cmd, param, param_len);

    if (link_empty (&bin->cmd_propa_root))
    {
        info (bin, "no connected instance.. add pending list");
        cholder = calloc (1, sizeof (*cholder));
        if (!cholder)
        {
            error (bin, "no mem\n");
            return -1;
        }

        if (param_len)
        {
            cholder->param = malloc (param_len);
            if (!cholder->param)
            {
                error (bin, "no mem\n");
                free (cholder);
                return -1;
            }
            debug (bin, "copy from  %p to %p len %d\n", param, cholder->param, param_len);
            memcpy (cholder->param, param, param_len);
        }
        cholder->cmd = cmd;
        cholder->param_len = param_len;
        link_add_tail (&bin->pending_cmd_root, &cholder->link);
    }
    else
    {
        for_each_link_entry (iholder, &bin->cmd_propa_root, link)
        {
            debug (bin, "send command to %s", iholder->inst->name);
            aud_module_cmd (iholder->inst, cmd, param, param_len);
        }
    }

    return aud_module_default_command (arg, cmd, param, param_len);
}


static int bin_initialize (struct aud_module *module)
{
    struct aud_module_bin *bin = (struct aud_module_bin *) module;

    info (bin, "initialize...\n");

    link_init (&bin->inst_root);
    link_init (&bin->cmd_propa_root);
    link_init (&bin->input_port_root);
    link_init (&bin->output_port_root);
    link_init (&bin->pending_cmd_root);

    return 0;
}


static void bin_cleanup (struct aud_module *module)
{
    struct aud_module_bin *bin = (struct aud_module_bin *) module;

    aud_module_bin_clear (bin);
}

static int bin_dot (struct aud_module *module)
{
    struct aud_module_bin *bin = (struct aud_module_bin *) module;
    struct inst_holder *iholder;
    struct port_holder *pholder;
    struct aud_port *port;
    char *inst_add = aud_module_prop_str (module, "%16s=%s\\l");

    logm_message (" subgraph cluster_%s_%p {\n", module->name, module);
    logm_message ("  label=\"%s\";\n", module->name);
    logm_message ("  %s_props [label=\"%s\", style=dotted];\n", module->name,
        inst_add ? inst_add : "");
    if (inst_add)
        free (inst_add);

    // internal modules
    for_each_link_entry (iholder, &bin->inst_root, link)
    {
        struct aud_module *in_module = iholder->inst;

        if (strcmp ("binout", in_module->impl->name) == 0)
        {
            continue;
        }

        aud_module_default_dot (in_module);

        aud_link_foreach (&in_module->output_port_root, port)
        {
            struct aud_port *peer;

            aud_link_foreach (&port->down_peer_root, peer)
            {
                if (!strcmp ("binout", peer->module->impl->name))
                    continue;

                logm_message (" %s_%08x_%p_out%x -> %s_%08x_%p_in%x [style=\"dashed\"]\n",
                    port->module->impl->name, port->module->uid, port, port->number,
                    peer->module->impl->name, peer->module->uid, peer, peer->number);
            }
            aud_link_foreach_end (&port->down_peer_root);
        }
        aud_link_foreach_end (&in_module->output_port_root);
    }

    // input port connection
    for_each_link_entry (pholder, &bin->input_port_root, link)
    {
        struct aud_port *port = aud_module_get_input_port (module, pholder->bin_port);

        if (!port)
            continue;

        logm_message (" %s_%p_in%x [label=\"in%x\", fillcolor=lightgrey];\n",
            module->name, port, port->number, port->number);

        if (port && pholder->port && pholder->port->module)
        {
            struct aud_port *peer = pholder->port;

            logm_message (" %s_%p_in%x -> %s_%p_in%x [style=\"dashed\"]\n",
                module->name, port, port->number, peer->module->name, peer, peer->number);
        }
    }

    // output port connection
    for_each_link_entry (pholder, &bin->output_port_root, link)
    {
        struct aud_port *port = aud_module_get_output_port (module, pholder->bin_port);

        if (!port)
            continue;

        logm_message (" %s_%p_out%x [label=\"out%x\", fillcolor=lightgrey];\n",
            module->name, port, port->number, port->number);

        if (port && pholder->port && pholder->port->module)
        {
            struct aud_port *peer = pholder->port;

            logm_message (" %s_%p_out%x -> %s_%p_out%x [style=\"dashed\"]\n",
                peer->module->name, peer, peer->number, module->name, port, port->number);
        }
    }

    logm_message (" }\n");

    return 0;
}


static int bin_command (void *arg, unsigned int cmd, void *param, unsigned int param_len)
{
    return bin_cmd (arg, cmd, param, param_len);
}


static int bin_chain (struct aud_port *port, struct aud_data *data)
{
    struct aud_module *module = (void *) port->module;
    struct aud_module_bin *bin = (void *) module;
    struct port_holder *pholder;

    debug (bin, "port%d got chain \n", port ? port->number : -1);

    pholder = bin_find_port (bin, &bin->input_port_root, port->number);
    if (pholder)
        return aud_module_chain (pholder->port, data);

    return 0;
}


static int bin_constructor (struct aud_module *module, struct aimc *imc, const char *param)
{
    bin_initialize (module);

    return 0;
}


static void bin_destructor (struct aud_module *module)
{
    bin_cleanup (module);
}

static int aud_object_class_init_bin (struct aud_module_bin_impl *impl)
{
    struct aud_module_impl *module_impl = &impl->parent;

    /* derived implement should override below */
    module_impl->name = NULL;
    module_impl->instance_size = 0;
    module_impl->constructor = bin_constructor;
    module_impl->destructor = bin_destructor;
    module_impl->event = NULL;
    module_impl->chain = bin_chain;
    module_impl->cmd = bin_command;
    module_impl->dot = bin_dot;

    impl->bin_initialize = bin_initialize;
    impl->bin_cleanup = bin_cleanup;
    impl->bin_event = bin_event;
    impl->bin_cmd = bin_cmd;

    return 0;
}

struct aud_module *aud_module_bin_add (struct aud_module_bin *bin, const char *inst_name)
{
    struct aud_module *inst;
    struct inst_holder *holder, *it_holder;

    holder = calloc (1, sizeof (*holder));
    if (!holder)
    {
        error (bin, "nomem\n");
        return NULL;
    }

    inst = aud_registry_create_instance (bin->module.aimc, inst_name, 0);
    if (!inst)
    {
        error (bin, "cannot create %s\n", inst_name);
        free (holder);
        return NULL;
    }

    holder->inst = inst;
    holder->name = inst_name;

    for_each_link_entry (it_holder, &bin->inst_root, link)
    {
        if (it_holder->inst->impl == inst->impl)
            holder->index++;
    }

    info (bin, "add %s to %s, index %d\n", inst->name, bin->module.name, holder->index);
    link_add_tail (&bin->inst_root, &holder->link);

    return inst;
}

struct aud_module *aud_module_bin_search_index (struct aud_module_bin *bin, int index)
{
    return bin_find_instance (bin, &bin->inst_root, NULL, index);
}

struct aud_module *aud_module_bin_search_name (struct aud_module_bin *bin, const char *inst_name)
{
    return bin_find_instance (bin, &bin->inst_root, inst_name, -1);
}


struct aud_module *aud_module_bin_search (struct aud_module_bin *bin, const char *inst_name,
    int index)
{
    return bin_find_instance (bin, &bin->inst_root, inst_name, index);
}


struct aud_module *aud_module_bin_clear (struct aud_module_bin *bin)
{
    struct inst_holder *iholder;
    struct port_holder *pholder;
    struct cmd_holder *cholder;

    info (bin, "clear bin..\n");

    while (!link_empty (&bin->input_port_root))
    {
        pholder = link_first (struct port_holder, link, &bin->input_port_root);
        debug (bin, "free input port %d holder from %s\n", pholder->bin_port, bin->module.name);
        link_del (&pholder->link);
        free (pholder);
    }

    while (!link_empty (&bin->output_port_root))
    {
        pholder = link_first (struct port_holder, link, &bin->output_port_root);
        debug (bin, "free output port %d holder from %s\n", pholder->bin_port, bin->module.name);
        link_del (&pholder->link);
        free (pholder);
    }

    while (!link_empty (&bin->cmd_propa_root))
    {
        iholder = link_first (struct inst_holder, link, &bin->cmd_propa_root);
        debug (bin, "remove %s from %s\n", iholder->inst->name, bin->module.name);
        link_del (&iholder->link);
        free (iholder);
    }

    while (!link_empty (&bin->inst_root))
    {
        iholder = link_first (struct inst_holder, link, &bin->inst_root);

        /* destroy instance */
        debug (bin, "destroy %s(%d) from %s\n", iholder->inst->name,
            iholder->index, bin->module.name);
        aud_registry_destroy_instance (bin->module.aimc, iholder->inst);
        link_del (&iholder->link);
        free (iholder);
    }

    while (!link_empty (&bin->pending_cmd_root))
    {
        cholder = link_first (struct cmd_holder, link, &bin->pending_cmd_root);

        debug (bin, "free pending cmd 0x%x from %s\n", cholder->cmd, bin->module.name);
        if (cholder->param)
            free (cholder->param);
        link_del (&cholder->link);
        free (cholder);
    }

    return 0;
}

int aud_module_bin_connect (struct aud_module_bin *bin,
    struct aud_module *inst_out, int port_out, struct aud_module *inst_in, int port_in)
{
    if (!inst_out)
    {
        error (bin, "no output\n");
        return -1;
    }

    if (!inst_in)
    {
        error (bin, "no input\n");
        return -1;
    }

    info (bin, "connecting.. %s.%d -> %s.%d\n", inst_out->name, port_out, inst_in->name, port_in);
    return aud_connector_connect (inst_out, port_out, inst_in, port_in);
}

int aud_module_bin_set_input (struct aud_module_bin *bin, int port_bin_in,
    struct aud_module *inst_in, int port_in)
{
    struct port_holder *pholder;
    struct aud_port *port;

    if (!inst_in)
    {
        error (bin, "no in module\n");
        return -1;
    }

    if (port_in == -1)
    {
        // find next port number for input module
        int i;
        for (i = 0; i < MOD_IN_PORT_MAX; i++)
        {
            bool used = false;
            for_each_link_entry (pholder, &bin->input_port_root, link)
            {
                if (pholder->port && pholder->port->number == i)
                {
                    used = true;
                    break;
                }
            }

            if (!used)
            {
                port_in = i;
                break;
            }
        }

        if (port_in < 0)
        {
            error (bin, "can't find port number\n");
            return -1;
        }
    }

    info (bin, "set %s.in_%d as bin.in_%d\n", inst_in->name, port_in, port_bin_in);

    pholder = calloc (1, sizeof (*pholder));
    if (!pholder)
    {
        error (bin, "no mem\n");
        return -1;
    }

    port = aud_module_get_input_port (inst_in, port_in);
    if (!port)
        port = aud_module_new_input_port (inst_in, port_in);

    pholder->inst = inst_in;
    pholder->port = port;
    pholder->bin_port = port_bin_in;
    link_add (&bin->input_port_root, &pholder->link);

    return 0;
}

int aud_module_bin_unset_input (struct aud_module_bin *bin, int port_bin_in)
{
    struct port_holder *pholder;

    info (bin, "unset bin.in_%d\n", port_bin_in);

    pholder = bin_find_port (bin, &bin->input_port_root, port_bin_in);

    if (pholder)
    {
        if (pholder->inst && pholder->port)
            aud_module_del_input_port (pholder->inst, pholder->port->number);

        link_del (&pholder->link);
        free (pholder);
    }

    return 0;
}

int aud_module_bin_set_output (struct aud_module_bin *bin, int port_bin_out,
    struct aud_module *inst_out, int port_out)
{
    struct port_holder *pholder;
    struct aud_port *port;
    struct aud_module_binout *binout;

    if (!inst_out)
    {
        error (bin, "no out module\n");
        return -1;
    }

    info (bin, "set %s.out_%d as bin.out_%d\n", inst_out->name, port_out, port_bin_out);

    pholder = calloc (1, sizeof (*pholder));
    if (!pholder)
    {
        error (bin, "no mem\n");
        return -1;
    }

    port = aud_module_get_output_port (inst_out, port_out);
    if (!port)
        port = aud_module_new_output_port (inst_out, port_out);

    pholder->inst = inst_out;
    pholder->port = port;
    pholder->bin_port = port_bin_out;
    link_add (&bin->output_port_root, &pholder->link);

    binout = (void *) aud_module_bin_add (bin, "binout");
    if (!binout)
    {
        error (bin, "no binout\n");
        return -1;
    }

    binout->bin = bin;
    binout->bin_output_port = port_bin_out;

    aud_connector_connect (inst_out, port_out, &binout->module, 0);

    return 0;
}

int aud_module_bin_add_cmd_propagate (struct aud_module_bin *bin, struct aud_module *module_propa)
{
    struct inst_holder *holder = NULL;

    if (!module_propa)
    {
        error (bin, "no propagate module\n");
        return -1;
    }

    info (bin, "add %s into propagate list\n", module_propa->name);

    if (bin_find_instance (bin, &bin->cmd_propa_root, (const char *) module_propa->name, -1))
    {
        info (bin, "%s already added.. ", module_propa->name);
        goto exit;
    }

    holder = calloc (1, sizeof (*holder));
    if (!holder)
    {
        error (bin, "no mem\n");
        return -1;
    }

    holder->inst = module_propa;
    holder->name = module_propa->name;
    link_add_tail (&bin->cmd_propa_root, &holder->link);
    info (bin, "add %s done\n", module_propa->name);

  exit:
    return 0;
}

int aud_module_bin_propagate_pending (struct aud_module_bin *bin)
{
    struct inst_holder *iholder = NULL;
    struct cmd_holder *cholder = NULL;

    for_each_link_entry (cholder, &bin->pending_cmd_root, link)
    {
        for_each_link_entry (iholder, &bin->cmd_propa_root, link)
        {
            struct aud_module *inst = iholder->inst;
            info (bin, "send cmd %d to %s", cholder->cmd, inst->name);

            inst->impl->cmd (inst, cholder->cmd, cholder->param, cholder->param_len);
        }

        link_del (&cholder->link);
    }

    return 0;
}

static int binout_chain (struct aud_port *port, struct aud_data *data)
{
    struct aud_module_binout *binout;
    struct aud_module_bin *bin;

    if (!port)
    {
        aud_data_put (data);
        return -1;
    }

    binout = (void *) port->module;
    bin = binout->bin;

    if (AUD_PORT_IS_OUTPUT (port))
    {
        error (bin, "expect input port\n");
        aud_data_put (data);
        return -1;
    }

    debug (bin, "data from %s to bin_output_port %d\n", binout->module.name,
        binout->bin_output_port);
    return aud_module_push_data (&bin->module, binout->bin_output_port, data);
}

static int binout_event (struct aud_module *inst, struct aud_port *port, struct aud_event *event)
{
    struct aud_module_binout *binout = (void *) inst;
    struct aud_module_bin *bin = binout->bin;

    if (!port)
    {
        error (bin, "no port\n");
        aud_event_put (event);
        return -1;
    }

    if (AUD_PORT_IS_OUTPUT (port))
    {
        error (bin, "expect input port\n");
        aud_event_put (event);
        return -1;
    }

    info (bin, "event %s, from %s to bin_output_port %d\n", aud_event_name (event), inst->name,
        binout->bin_output_port);
    return aud_module_push_event (&bin->module, binout->bin_output_port, event);
}

AUD_MOBJECT_DEFINE (binout, module, struct aud_module_impl);
AUD_MREG_CLASS (binout);

static int aud_object_class_init_binout (struct aud_module_impl *impl)
{
    struct aud_module_impl *module_impl = (void *) impl;

    module_impl->name = "binout";
    module_impl->instance_size = sizeof (struct aud_module_binout);
    module_impl->chain = binout_chain;
    module_impl->event = binout_event;

    return 0;
}
