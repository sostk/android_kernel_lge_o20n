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

#include <stddef.h>

#include "common/adec_common.h"
#include "manager/module_registry.h"
#include "module/module.h"
#include "imc/adec_imc_cmd.h"
#include "buffer/data.h"
#include "common/log.h"


logm_define (mod_bypass2, log_level_noti);

#define trace(fmt,args...)      logm_trace(mod_bypass2,fmt,##args)
#define debug(fmt,args...)      logm_debug(mod_bypass2,fmt,##args)
#define info(fmt,args...)       logm_info(mod_bypass2,fmt,##args)
#define noti(fmt,args...)       logm_noti(mod_bypass2,fmt,##args)
#define error(fmt,args...)      logm_error(mod_bypass2,fmt,##args)



struct priv
{
    struct aud_module module;

    int data_passed;
    int event_after_set;
    int event_after;
};

static int bypass2_command (void *arg, unsigned int cmd, void *param, unsigned int param_len)
{
    return aud_module_default_command (arg, cmd, param, param_len);
}

static int bypass2_chain (struct aud_port *port, struct aud_data *data)
{
    struct priv *priv = (void *) port->module;

    if (AUD_DATA_TYPE (data) != type_meta)
    {
        bool raise_event;

        priv->data_passed += data->size;

        raise_event = false;
        aud_mutex_lock (&priv->module.prop_access_lock);
        if (priv->event_after_set)
        {
            if (priv->event_after_set - priv->data_passed <= 0)
            {
                if (priv->event_after)
                {
                    priv->event_after_set += priv->event_after;
                    priv->event_after = 0;
                }
                else
                {
                    priv->event_after_set = 0;
                }

                raise_event = true;
            }
        }
        aud_mutex_unlock (&priv->module.prop_access_lock);

        if (raise_event)
            aimc_raise_named_event (priv->module.aimc, priv->module.uid, "event-after", NULL, 0);
    }

    aud_module_push_data (port->module, 0, data);

    return 0;
}

static int bypass2_event (struct aud_module *module, struct aud_port *port, struct aud_event *evt)
{
    return aud_module_default_event (module, port, evt);
}


static int bypass2_constructor (struct aud_module *m, struct aimc *imc, const char *param)
{
    return 0;
}

static void bypass2_destructor (struct aud_module *module)
{
}

static struct aud_module_property bypass2_prop[] = {
    /* *INDENT-OFF* */
    {"data-passed",     param_type_int, offsetof (struct priv, data_passed), AUD_PROP_RO, },
    {"event-after-set", param_type_int, offsetof (struct priv, event_after_set), AUD_PROP_RO, },
    {"event-after",     param_type_int, offsetof (struct priv, event_after), },
    {NULL,},
    /* *INDENT-ON* */
};

static int bypass2_prop_updated (struct aud_module *module, const struct aud_module_property *prop)
{
    struct priv *priv = (void *) module;
    void *module_prop_offset = (char *) module + prop->offset;

    if (module_prop_offset == &priv->event_after)
    {
        if (priv->event_after_set)
        {
        }
        else
        {
            priv->event_after_set = priv->data_passed + priv->event_after;
            priv->event_after = 0;
        }

        return 0;
    }

    return 0;
}

static struct aud_module_impl bypass2_impl = {
    .name = "bypass2",
    .instance_size = sizeof (struct priv),
    .constructor = bypass2_constructor,
    .destructor = bypass2_destructor,
    .chain = bypass2_chain,
    .event = bypass2_event,
    .cmd = bypass2_command,
    .prop = bypass2_prop,
    .prop_updated = bypass2_prop_updated,
};

static void __attribute__ ((constructor)) bypass2_initializer (void)
{
    ModuleRegistry_Register (&bypass2_impl);
}
