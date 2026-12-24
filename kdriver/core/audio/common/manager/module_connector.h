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
@file   module_connector.h
@brif
    - ADEC Module Connector 관련 Struct 및 Function 정의

@author     youngjun.jang (youngjun.jang@lge.com)
@date       2017-12-20
@version    1.0.0
@see        http://www.lge.com

@section    Information  개발 정보
    - SIC Audio Firmware
*****************************************************************************/

#ifndef __MODULE_CONNECTOR_H__
#define __MODULE_CONNECTOR_H__

#include "module_registry.h"
#include "imc/aimc.h"

struct aud_connector;

struct aud_connector *Connector_Create (int _processor_id, struct aimc *_imc);
void Connector_Destroy (struct aud_connector *_connector);

struct aud_module;
int aud_connector_connect (struct aud_module *inst_out, int port_out, struct aud_module *inst_in, int port_in);
int aud_connector_disconnect (struct aud_module *inst_out, int port_out, struct aud_module *inst_in, int port_in);

#endif

