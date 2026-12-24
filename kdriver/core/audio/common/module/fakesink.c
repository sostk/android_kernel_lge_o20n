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

#include "common/adec_common.h"
#include "manager/module_registry.h"
#include "module/module.h"
#include "imc/adec_imc_cmd.h"
#include "buffer/data.h"
#include "common/log.h"


logm_define (mod_fakesink, log_level_noti);

#define trace(fmt,args...)      logm_trace(mod_fakesink,fmt,##args)
#define debug(fmt,args...)      logm_debug(mod_fakesink,fmt,##args)
#define info(fmt,args...)       logm_info(mod_fakesink,fmt,##args)
#define noti(fmt,args...)       logm_noti(mod_fakesink,fmt,##args)
#define error(fmt,args...)      logm_error(mod_fakesink,fmt,##args)



struct priv
{
    struct aud_module module;
};

static int command (void *arg, unsigned int cmd, void *param, unsigned int param_len)
{
    int result = 0;

    switch (cmd)
    {
        case ADEC_CMD_START:
            break;

        case ADEC_CMD_STOP:
            break;

        default:
            result = aud_module_default_command (arg, cmd, param, param_len);
            break;
    }

    return result;
}

static int chain (struct aud_port *port, struct aud_data *data)
{
    aud_data_put (data);
    return 0;
}

static int event (struct aud_module *module, struct aud_port *port, struct aud_event *evt)
{
    return aud_module_default_event (module, port, evt);
}


static int constructor (struct aud_module *m, struct aimc *imc, const char *param)
{
    return 0;
}

static void destructor (struct aud_module *module)
{
}

static struct aud_module_impl module_impl = {
    .name = "fakesink",
    .instance_size = sizeof (struct priv),
    .constructor = constructor,
    .destructor = destructor,
    .chain = chain,
    .event = event,
    .cmd = command,
};

static void __attribute__ ((constructor)) initializer (void)
{
    ModuleRegistry_Register (&module_impl);
}
