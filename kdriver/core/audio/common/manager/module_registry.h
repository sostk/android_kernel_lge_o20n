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
@file   module_registry.h
@brif
    - ADEC Module Registry 관련 Struct 및 Function 정의

@author     wonseon.heo (wonseon.heo@lge.com)
@date       2017-12-11
@version    1.0.0
@see        http://www.lge.com

*****************************************************************************/
#ifndef __MODULE_REGISTRY_H__
#define __MODULE_REGISTRY_H__

#include "module/module.h"
#include "imc/aimc.h"

struct registry;

struct registry *ModuleRegistry_Init(struct aimc *imc);
extern void ModuleRegistry_Register(struct aud_module_impl *impl);
extern void ModuleRegistry_RegisterNamef(struct aud_module_impl *impl_templ, void *priv, const char *name_fmt, ...);
extern void ModuleRegistry_Cleanup(struct registry *registry);
extern struct aud_module* ModuleRegistry_SearchInstByUid(const unsigned int uid);

extern struct aud_module *aud_registry_create_instance_param (struct aimc *imc, const char *impl_name, unsigned int uid, const char *param);
extern struct aud_module *aud_registry_create_instance (struct aimc *imc, const char *impl_name, unsigned int uid);
extern void aud_registry_destroy_instance (struct aimc *imc, struct aud_module *module);

struct aud_object_class_desc;
extern void aud_mregistry_add_class(struct aud_object_class_desc *class_desc);
#define AUD_MREG_CLASS(name) \
static void __attribute__ ((constructor)) __aud_mreg_class_##name(void) \
{ \
    aud_mregistry_add_class (&__aud_object_class_##name); \
}

#endif // #ifndef __MODULE_REGISTRY_H__

