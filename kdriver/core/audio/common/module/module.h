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

#ifndef _COMMON_MODULE_MODULE_H_
#define _COMMON_MODULE_MODULE_H_

#include <stdbool.h>

#include "object.h"
#include "common/link.h"
#include "common/link2.h"
#include "os/wrapper.h"

struct aud_module;
struct aud_data;
struct aud_port;
struct aud_starter;
struct aud_event;
struct aimc;
struct _ADEC_BUF_T;

enum aud_module_prop_type
{
    param_type_none,
    param_type_bool,
    param_type_int,
    param_type_str,
    param_type_data,
};

struct aud_module_property
{
    const char *name;
    enum aud_module_prop_type type;
    int offset;

#define AUD_PROP_RO     0x1
    unsigned int flag;

    int (*set) (struct aud_module * m, const struct aud_module_property * p, const void *data,
        unsigned int size);
    char *(*gets) (struct aud_module * m, const struct aud_module_property * p);
    int (*geti) (struct aud_module * m, const struct aud_module_property * p);

    struct link list;
};

#define AUD_IMPL_PORT_BUF_DEFAULT_NUM_AU 3
#define AUD_IMPL_PORT_BUF_DEFAULT_ACCESS_SIZE 0x10000
#define AUD_MODULE_MEM_DEF_END {0,0}
struct aud_module_mem_def
{
    unsigned int max_num_au;
    unsigned int max_access_size;
};

struct aud_module_impl
{
    struct aud_object_class parent;

    const char *name;
    int (*constructor) (struct aud_module * module, struct aimc * imc, const char *param);
    void (*destructor) (struct aud_module * module);

    int (*chain) (struct aud_port * port, struct aud_data * data);
    int (*event) (struct aud_module * module, struct aud_port * port, struct aud_event * event);
    int (*cmd) (void *arg, unsigned int cmd, void *param, unsigned int param_len);
    int (*prop_updated) (struct aud_module * module, const struct aud_module_property * prop);
    int (*disconnect_port) (struct aud_module * module, struct aud_port * port /* input */ );
    int (*deleting_port) (struct aud_module * module, struct aud_port * port /* output */ );
    int (*dot) (struct aud_module * module);
    int instance_size;
    struct aud_module_property *prop;
    struct link prop_list;

    /* linked at registry::module_implements */
    struct link implement_link;

    /* root link of struct aud_module::instance_link */
    struct link instances;

#define AUD_IMPL_HAVE_OUTPUT_THREAD    0x1
    unsigned int flag;

    void *impl_priv;
    struct aud_module_mem_def *mem_def;
    int mod_priority;

    unsigned int initial_log_mask;
};

struct aud_port
{
    unsigned int number;
    struct aud_module *module;

#define AUD_PORT_OUTPUT         0x1
#define AUD_PORT_DISABLED       0x2
#define AUD_PORT_HAVE_BEEP      0x4
    // flag: port enable/disable, beep check를 위해 사용되고 있으며
    // 용도 확장 시 동기화 문제에 대해 고려해야 함
    unsigned int flag;

    aud_mutex_t stream_lock;
    aud_mutex_t async_down_lock;
    aud_mutex_t async_up_lock;

    /* linked at
     * struct aud_module::input_port_root or
     * struct aud_module::output_port_root */
    struct aud_link_node module_node;

    struct aud_link_node down_peer_node;
    struct aud_link_root down_peer_root;

    struct aud_port *up_peer;

    /* pending objects */
    struct aud_object **pending_objs;
    unsigned int pending_obj_alloced;
    unsigned int pending_obj_num;

    /* blocking controls */
    aud_cond_t check_free_cond;
    aud_mutex_t check_free_mutex;
    int flushing;
    int throwing;

    /* linked at struct aud_starter::ports */
    struct link starter_link;
    struct aud_starter *starter;

    /* connected legacy buffer */
    struct _ADEC_BUF_T *legacy_buf;

    struct aud_event *current_first;
    unsigned int passed;

#define AUD_PORT_WORK_CHAIN     0x1
    unsigned int flag_work;
};

#define AUD_PORT_IS_OUTPUT(p)   (!!(((p)->flag) & AUD_PORT_OUTPUT))
#define AUD_PORT_IS_DISABLED(p) (!!(((p)->flag) & AUD_PORT_DISABLED))

struct aud_module
{
    char *name;
    unsigned int uid;
    unsigned int log_mask;

    struct aud_module_impl *impl;

    /* root link of struct aud_port::module_link */
    struct aud_link_root input_port_root;
    struct aud_link_root output_port_root;

    struct aimc *aimc;

    /* linked at struct aud_module_impl::instances */
    struct link instance_link;

    struct aud_mutex prop_access_lock;

    int thread_priority;
    bool drop_output_data;
    bool drop_output_meta;
    bool block_module;

    bool do_chain_profile;
    unsigned long long chain_profile;

    bool othread_running;
    int (*othread_callback) (struct aud_module *module, void *priv);
    void *othread_callback_priv;
    struct aud_mutex *othread_lock;
    struct aud_cond *othread_kick;
    struct aud_thread *othread;

    /* blocking controls */
    aud_cond_t block_cond;
    aud_mutex_t block_mutex;
};

struct aud_module *aud_module_constructor (struct aimc *imc, struct aud_module_impl *impl,
    unsigned int uid, const char *param);
void aud_module_destructor (struct aud_module *module);

/* returned value is not thread safe. */
struct aud_port *aud_module_get_input_port (struct aud_module *module, unsigned int number);
struct aud_port *aud_module_get_output_port (struct aud_module *module, unsigned int number);

/* return locked struct aud_port. use aud_module_put_port() after use */
struct aud_port *aud_module_get_input (struct aud_module *module, unsigned int number);
struct aud_port *aud_module_get_output (struct aud_module *module, unsigned int number);
#define aud_module_put_port(port)       aud_link_node_unlock (&(port)->module_node)

int aud_module_have_input (struct aud_module *module, unsigned int number);
int aud_module_have_output (struct aud_module *module, unsigned int number);
struct aud_port *aud_module_new_input_port (struct aud_module *module, unsigned int number);
struct aud_port *aud_module_new_output_port (struct aud_module *module, unsigned int number);
void aud_module_del_input_port (struct aud_module *module, unsigned int number);
void aud_module_del_output_port (struct aud_module *module, unsigned int number);
void aud_module_disconnect (struct aud_port *out_port, struct aud_port *in_port);
int aud_module_chain (struct aud_port *port, struct aud_data *data);
int aud_module_event (struct aud_module *module, struct aud_port *port, struct aud_event *event);
int aud_module_default_event (struct aud_module *module, struct aud_port *port,
    struct aud_event *event);
int aud_module_propagate_event (struct aud_module *module, struct aud_event *event);

int aud_module_cmd (struct aud_module *module, unsigned int cmd,
    void *param, unsigned int param_len);
int aud_module_default_command (struct aud_module *module, unsigned int cmd,
    void *param, unsigned int param_len);
#define aud_module_default_handler(m,c,p,l) aud_module_default_command(m,c,p,l)

int aud_module_dot (struct aud_module *module);
int aud_module_default_dot (struct aud_module *module);

int aud_module_push_data (struct aud_module *module, int out_port_num, struct aud_data *data);
int aud_module_push_event (struct aud_module *module, int out_port_num, struct aud_event *event);
int aud_module_sync (struct aud_module *module, int out_port_num);

/* not safe on multithread. "port" is not protected on thread switching while function works */
int aud_port_push_data (struct aud_port *port, struct aud_data *data);
int aud_port_push_event (struct aud_port *port, struct aud_event *event);
int aud_port_sync (struct aud_port *port);
int aud_port_check_legacy (struct aud_port *port);

int aud_module_check_legacy_output (struct aud_module *module, unsigned int number);
int aud_module_get_prop (struct aud_module *_module, const char *name);
int aud_module_set_prop (struct aud_module *_module, char *str, int len);
char *aud_module_prop_str (struct aud_module *module, const char *fmt);
int aud_module_impl_add_prop (struct aud_module_impl *impl,
    const char *name, enum aud_module_prop_type type, int offset,
    int (*set) (struct aud_module * m, const struct aud_module_property * p, const void *data, unsigned int size),
    char *(*gets) (struct aud_module * m, const struct aud_module_property * p),
    unsigned int flags);

int aud_module_output_thread_create (struct aud_module *module,
    int (*callback) (struct aud_module *module, void *priv), void *callback_priv,
    struct aud_mutex *thread_lock, struct aud_cond *thread_cond);
int aud_module_output_thread_destroy (struct aud_module *module);

#endif
