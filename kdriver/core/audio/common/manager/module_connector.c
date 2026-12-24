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
@file   module_connector.c
@brif
    - ADEC Module Connector 관련 Struct 및 Function 정의

@author     youngjun.jang (youngjun.jang@lge.com)
@date       2017-12-20
@version    1.0.0
@see        http://www.lge.com

@section    Information  개발 정보
    - SIC Audio Firmware
*****************************************************************************/

#include "module_connector.h"
#include "module/module.h"
#include "module/starter.h"
#include "module/uid.h"
#include "imc/adec_imc.h"
#include "imc/adec_imc_cmd.h"
#include "imc/cmd/module_cmd_connector.h"
#include "common/adec_common.h"
#include "common/link.h"
#include "common/log.h"

logm_define (mod_connector, log_level_noti);

#define trace(fmt,args...)      logm_trace(mod_connector,fmt,##args)
#define debug(fmt,args...)      logm_debug(mod_connector,fmt,##args)
#define info(fmt,args...)       logm_info(mod_connector,fmt,##args)
#define noti(fmt,args...)       logm_noti(mod_connector,fmt,##args)
#define warn(fmt,args...)       logm_warning(mod_connector,fmt,##args)
#define error(fmt,args...)      logm_error(mod_connector,fmt,##args)

struct aud_connector
{
    struct aud_module module;
    struct aimc *imc;
    unsigned int uid;
};

int aud_connector_connect (struct aud_module *inst_out, int port_out, struct aud_module *inst_in,
    int port_in)
{
    struct aud_port *output_module_port;
    struct aud_port *input_module_port;

    output_module_port = aud_module_get_output_port (inst_out, port_out);
    if (!output_module_port)
    {
        output_module_port = aud_module_new_output_port (inst_out, port_out);
        if (!output_module_port)
        {
            error ("no mem\n");
            return -ADEC_ERR_OUT_OF_RESOURCE;
        }
    }

    input_module_port = aud_module_get_input_port (inst_in, port_in);
    if (!input_module_port)
    {
        input_module_port = aud_module_new_input_port (inst_in, port_in);
        if (!input_module_port)
        {
            error ("no mem\n");
            return -ADEC_ERR_OUT_OF_RESOURCE;
        }
    }
    else
    {
        error ("already used input module port (%s.%d)\n",
            inst_in->name, input_module_port->number);
        return -ADEC_ERR_CONNECTION;
    }

    input_module_port->up_peer = output_module_port;
    aud_link_add_tail (&output_module_port->down_peer_root, &input_module_port->down_peer_node);

    info ("module connected (%s.%d -> %s.%d)\n", inst_out->name, port_out, inst_in->name, port_in);

    return 0;
}

int aud_connector_disconnect (struct aud_module *inst_out, int port_out,
    struct aud_module *inst_in, int port_in)
{
    struct aud_port *output_module_port;
    struct aud_port *input_module_port;

    input_module_port = aud_module_get_input_port (inst_in, port_in);
    output_module_port = aud_module_get_output_port (inst_out, port_out);
    if (!input_module_port || !output_module_port)
    {
        if (!input_module_port)
            error ("no input port%d on %s??\n", port_in, inst_in->name);

        if (!output_module_port)
            error ("no output port%d on %s??\n", port_out, inst_out->name);

        error ("module disconnecting (%s.%d, %s.%d)\n",
            inst_out->name, port_out, inst_in->name, port_in);

        return -1;
    }

    info ("disconnect module %s.%d -> %s.%d\n", inst_out->name, port_out, inst_in->name, port_in);

    /* disconnect & delete port */
    aud_module_disconnect (output_module_port, input_module_port);
    return 0;
}

static int Connector_Cmd_Connect (struct _ConnectorCmdConnect *_param)
{
    struct aud_module *output_module;
    struct aud_module *input_module;

    output_module = (struct aud_module *) ModuleRegistry_SearchInstByUid (_param->output_module_id);
    if (!output_module)
    {
        error ("unable to find module (uid: %08x)\n", _param->output_module_id);
        return -1;
    }

    input_module = (struct aud_module *) ModuleRegistry_SearchInstByUid (_param->input_module_id);
    if (!input_module)
    {
        error ("unable to find module (uid: %08x)\n", _param->input_module_id);
        return -1;
    }

    return aud_connector_connect (output_module, _param->output_module_port,
        input_module, _param->input_module_port);
}

static int Connector_Cmd_Disconnect (ConnectorCmdDisconnect * _param)
{
    struct aud_module *output_module;
    struct aud_module *input_module;

    info ("disconnect out: %08x, in: %08x\n", _param->output_module_id, _param->input_module_id);

    output_module = (struct aud_module *) ModuleRegistry_SearchInstByUid (_param->output_module_id);
    if (!output_module)
    {
        error ("unable to find output module (uid: %08x)\n", _param->output_module_id);
        return -1;
    }

    input_module = (struct aud_module *) ModuleRegistry_SearchInstByUid (_param->input_module_id);
    if (!input_module)
    {
        error ("unable to find input module (uid: %08x)\n", _param->input_module_id);
        return -1;
    }

    return aud_connector_disconnect (output_module, _param->output_module_port,
        input_module, _param->input_module_port);
}

static int Connector_Cmd (void *_module, unsigned int _cmd, void *_param, unsigned int _paramLen)
{
    int ret = 0;
    info ("received command: %08x\n", _cmd);
    switch (_cmd)
    {
        case CONNECTOR_CMD_CONNECT:
        {
            ret = Connector_Cmd_Connect (_param);

            break;
        }
        case CONNECTOR_CMD_DISCONNECT:
        {
            ret = Connector_Cmd_Disconnect (_param);

            break;
        }
        default:
        {
            error ("Unknown command\n");
            ret = -ADEC_ERR_NOT_DEFINED;
        }
    }

    return ret;
}

struct aud_connector *Connector_Create (int _processor_id, struct aimc *_imc)
{
    struct aud_connector *connector;

    connector = ADEC_CALLOC (NULL, sizeof (struct aud_connector), struct aud_connector);

    if (!connector)
    {
        error ("no mem\n");
        return NULL;
    }

    connector->imc = _imc;
    connector->uid = AUD_MODID_CONNECTOR (_processor_id);

    // Register Command Handler
    aimc_register_command_handler (_imc, connector->uid, Connector_Cmd, NULL);

    return connector;
}

void Connector_Destroy (struct aud_connector *_connector)
{
    aimc_unregister_command_handler (_connector->imc, _connector->uid);
    ADEC_FREE (NULL, _connector);
}
