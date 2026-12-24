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

#ifndef __MODULE_CMD_CONNECTOR_H__
#define __MODULE_CMD_CONNECTOR_H__

#include "imc/adec_imc_cmd.h"

#define CONNECTOR_CMD_CONNECT           ADEC_CMD(0xF100, ConnectorCmdConnect)
#define CONNECTOR_CMD_DISCONNECT        ADEC_CMD(0xF101, ConnectorCmdDisconnect)


typedef struct _ConnectorCmdConnect
{
    unsigned int output_module_id;
    unsigned int output_module_port;
    unsigned int input_module_id;
    unsigned int input_module_port;

} ConnectorCmdConnect;

typedef struct _ConnectorCmdDisconnect
{
    unsigned int output_module_id;
    unsigned int output_module_port;
    unsigned int input_module_id;
    unsigned int input_module_port;

} ConnectorCmdDisconnect;

#endif
