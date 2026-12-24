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

#ifndef _AIMC_H_
#define _AIMC_H_

struct aimc;

struct aimc *aimc_create (void);
void aimc_finalize (struct aimc *imc);

int aimc_handler_create (struct aimc *imc);
void aimc_handler_destory (struct aimc *imc);
int aimc_handler_sync (struct aimc *imc);
void aimc_handler_wait (struct aimc *imc);

/* deprecated */
int aimc_create_handler(struct aimc *imc);
void aimc_destroy_handler(struct aimc *imc);

int aimc_get_fd (struct aimc *imc);
unsigned int aimc_get_processor_id (struct aimc *imc);
#define aimc_get_core(imc)      aimc_get_processor_id(imc)
int aimc_process (struct aimc *imc);
int aimc_send_command (struct aimc *imc,
        unsigned int cmd, unsigned int source, unsigned int target,
        void *param, unsigned int param_size);
int aimc_send_command_sync (struct aimc *imc,
        unsigned int cmd, unsigned int source, unsigned int target,
        void *param, unsigned int param_size);
int aimc_set_property (struct aimc *imc, unsigned int target, char *prop_fmt, ...);

int aimc_add_processor (struct aimc *imc);
int aimc_add_implement (struct aimc *imc, const char *name, unsigned int rank);
int aimc_add_port_buf_def (struct aimc *imc, const char *name, int def_num, int max_num_au, int max_access_size);
int aimc_add_processor_done (struct aimc *imc);

enum aimc_cache_ops
{
    aimc_cache_ops_fromdev,
    aimc_cache_ops_todev,
};

int aimc_cache_sync (struct aimc *imc, enum aimc_cache_ops ops,
        unsigned int shbuf_offset, unsigned int offset, unsigned int size);

void *aimc_mmap (struct aimc *imc, unsigned int offset, unsigned int size);
void aimc_munmap (struct aimc *imc, unsigned int offset, void *addr, unsigned int size);

/* event */
int aimc_raise_event (struct aimc *imc,
        unsigned int event, unsigned int source,
        void *param, unsigned int param_size);

struct aimc_event;
struct aimc_event *aimc_register_event (struct aimc *imc,
        unsigned int event, unsigned int target, int repeat,
        int (*handler)(void *arg, void *param, unsigned int param_size),
        void *handler_arg);
void aimc_cancel_event (struct aimc *imc, struct aimc_event *event);
int aimc_raise_named_event (struct aimc *imc, unsigned int target,
        const char *name, void *param, unsigned int param_size);
void aimc_unregister_named_event (struct aimc *imc, struct aimc_event *evt);

/* named event */
struct aimc_event *aimc_register_named_event (struct aimc *imc,
        const char *event_name, unsigned int target, int repeat,
        int (*handler)(void *arg, void *param, unsigned int param_size),
        void *handler_arg);
void aimc_unregister_named_event (struct aimc *imc, struct aimc_event *evt);
void aimc_clear_named_event_on_uid (struct aimc *imc, unsigned int uid);
int aimc_raise_named_event (struct aimc *imc, unsigned int target,
        const char *name, void *param, unsigned int param_size);

/* command handler */
int aimc_register_command_handler (struct aimc *imc, unsigned int target,
        int (*command_handler)(void *arg, unsigned int cmd, void *param, unsigned int param_size),
        void *command_handler_arg);
void aimc_unregister_command_handler (struct aimc *imc, unsigned int target);
int aimc_command_response (struct aimc *imc, int result, void *param, unsigned int param_size);

/* module control API */
unsigned int aimc_module_create (struct aimc *imc,
        const char *module_name, int preferred_processor);
int aimc_module_destroy (struct aimc *imc, unsigned int module_uid);
unsigned int aimc_lmodule_create (struct aimc *imc, unsigned int module_id);
int aimc_lmodule_destroy (struct aimc *imc, unsigned int module_id);

int aimc_module_connect (struct aimc *imc,
        unsigned int uid1, int port1,
        unsigned int uid2, int port2);
int aimc_module_disconnect_output (struct aimc *imc, unsigned int uid, int port);
int aimc_module_disconnect_input (struct aimc *imc, unsigned int uid, int port);

/* role */
int aimc_role_set (struct aimc *imc, unsigned int uid, const char *name);
unsigned int aimc_role_search (struct aimc *imc, const char *name);

#endif
