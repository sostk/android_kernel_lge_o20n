#ifndef _MODULE_BIN_H_
#define _MODULE_BIN_H_

#include "common/link.h"
#include "module/module.h"

struct aud_module_bin_impl
{
    struct aud_module_impl parent;
    int (*bin_initialize) (struct aud_module *);
    void (*bin_cleanup) (struct aud_module *);
    int (*bin_event) (struct aud_module *, struct aud_port *, struct aud_event *);
    int (*bin_cmd) (void *, unsigned int, void *, unsigned int);
    int (*bin_add_cmd_propagate) (struct aud_module *, struct aud_module *);
};

struct aud_module_bin
{
    struct aud_module module;

    struct link inst_root;          /* list of added instance  */
    struct link cmd_propa_root;     /* list of instance list which will be propagated command */
    struct link input_port_root;    /* list of input port and connected instance */
    struct link output_port_root;   /* list of output port and connected instance */

    struct link pending_cmd_root;       /* list of pending command */
};

#define TYPE_BIN(a) (struct aud_module_bin *) a

struct aud_module *aud_module_bin_add (struct aud_module_bin *bin, const char *inst_name);
struct aud_module *aud_module_bin_search (struct aud_module_bin *bin, const char *inst_name, int index);
struct aud_module *aud_module_bin_search_index (struct aud_module_bin *bin, int index);
struct aud_module *aud_module_bin_search_name (struct aud_module_bin *bin, const char *inst_name);
struct aud_module *aud_module_bin_clear (struct aud_module_bin *bin);
int aud_module_bin_connect (struct aud_module_bin *bin, struct aud_module *inst_out, int port_out,
    struct aud_module *inst_in, int port_in);
int aud_module_bin_set_input (struct aud_module_bin *bin, int port_bin_in, struct aud_module *inst_in,
    int port_in);
int aud_module_bin_unset_input (struct aud_module_bin *bin, int port_bin_in);
int aud_module_bin_set_output (struct aud_module_bin *bin, int port_bin_out, struct aud_module *inst_out,
    int port_out);
int aud_module_bin_add_cmd_propagate (struct aud_module_bin *bin, struct aud_module *module_propa);
int aud_module_bin_propagate_pending (struct aud_module_bin *bin);


#endif
