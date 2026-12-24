/*
	SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
	Copyright(c) 2013 by LG Electronics Inc.

	This program is free software; you can redistribute it and/or
	modify it under the terms of the GNU General Public License
	version 2 as published by the Free Software Foundation.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
	GNU General Public License for more details.
*/



/** @file	audio_kdrv_master.c
 *
 *  main driver implementation for  audio master device.
 *  audio master device will teach you how to make device driver with new platform.
 *
 *  author	wonchang.shin (wonchang.shin@lge.com)
 *  version	0.1
 *  date		2012.04.25
 *  note		Additional information.
 *
 *  @addtogroup lg1150_audio
 *	@{
 */

/*----------------------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	File Inclusions
----------------------------------------------------------------------------------------*/
#include "linux/list.h"

#include "os_util.h"
#include "base_device.h"

#include "debug_util.h"
#include "audio_cfg.h"
#include "audio_drv.h"

#include "audio_drv_decoder.h"
#include "audio_drv_master.h"
#include "audio_imc_func.h"
#include "module_list.h"
#include "imc/aimc_internal.h"

#include "log.h"

logm_define (aud_rm, log_level_noti);
#define rm_trace(fmt,args...)	logm_trace(aud_rm,fmt,##args)
#define rm_debug(fmt,args...)	logm_debug(aud_rm,fmt,##args)
#define rm_info(fmt,args...)	logm_info(aud_rm,fmt,##args)
#define rm_noti(fmt,args...)	logm_noti(aud_rm,fmt,##args)
#define rm_error(fmt,args...)	logm_error(aud_rm,fmt,##args)

#define NUM_SOURCE_MODULE_MAX	9
static LX_AUD_INPUT_T gSourceModuleInput[NUM_SOURCE_MODULE_MAX] = {
    LX_AUD_INPUT_NONE,
    LX_AUD_INPUT_NONE,
    LX_AUD_INPUT_NONE,
    LX_AUD_INPUT_NONE,
    LX_AUD_INPUT_NONE,
    LX_AUD_INPUT_NONE,
    LX_AUD_INPUT_NONE,
    LX_AUD_INPUT_NONE,
    LX_AUD_INPUT_NONE,
};

static ADEC_CORE_TYPE _gDecCoreType = ADEC_CORE_DSP0;

static DEFINE_MUTEX (_gSemaDevMng);
static DEFINE_MUTEX (_gSemaModMng);

#define AUD_DEV_LOCK()			mutex_lock(&_gSemaDevMng)
#define AUD_DEV_UNLOCK()		mutex_unlock(&_gSemaDevMng)

#define AUD_MOD_LOCK()			mutex_lock(&_gSemaModMng)
#define AUD_MOD_UNLOCK()		mutex_unlock(&_gSemaModMng)

LIST_HEAD (audio_mod_list);
static DEFINE_MUTEX (mod_list_lock);

struct rm_priv
{
    UINT32 number;
    struct aud_proc_info *processor;
    struct aud_mod_owner *mod_owner;
};

struct aud_mod_owner *_gpRmModOwner;

static SINT32 _RM_AddModList (ADEC_MODULE_TYPE modType, ADEC_CORE_TYPE coreType,
    ADEC_MODULE_ID module)
{
    struct aud_mod_info *new_mod;
    ModuleInfo modInfo;
    SINT32 retVal = RET_OK;
    int j;

    if (!module)
        return -EINVAL;

    mutex_lock (&mod_list_lock);

    new_mod = kcalloc (1, sizeof (struct aud_mod_info), GFP_KERNEL);
    if (!new_mod)
    {
        mutex_unlock (&mod_list_lock);
        return -ENOMEM;
    }

    new_mod->dev = LX_AUD_DEV_NONE;
    new_mod->allocated = FALSE;
    mutex_init (&new_mod->lock);

    // module id, module type, core type
    retVal = ModuleList_GetModuleInfo (module, &modInfo);
    if (retVal == ADEC_ERR_NONE)
    {
        strncpy (new_mod->modName, modInfo.name, sizeof (new_mod->modName) - 1);
        new_mod->mod = modInfo.module;
        new_mod->modType = modInfo.type;
        new_mod->coreType = modInfo.location;

        new_mod->numInPort = modInfo.num_in;
        new_mod->numOutPort = modInfo.num_out;
    }
    else
    {
        aud_mod_name (_gpRmModOwner, module, new_mod->modName);
        new_mod->mod = module;
        new_mod->modType = modType;
        new_mod->coreType = coreType;

        new_mod->numInPort = MAX_IN_PORT;
        new_mod->numOutPort = MAX_OUT_PORT;
    }

    // initialize input port
    new_mod->countInConnection = 0;

    for (j = 0; j < new_mod->numInPort; j++)
        new_mod->inPort[j].mod = ADEC_MODULE_NOT_DEF;

    // initialize output port
    new_mod->countOutConnection = 0;

    for (j = 0; j < new_mod->numOutPort * MAX_OUT_MULTI_SINK_PORT; j++)
        new_mod->outPort[j].mod = ADEC_MODULE_NOT_DEF;

    list_add (&new_mod->list, &audio_mod_list);
    rm_debug ("%x is added in module list.\n", module);

    mutex_unlock (&mod_list_lock);

    return RET_OK;
}

static SINT32 _RM_RemoveModList (ADEC_MODULE_ID modId)
{
    struct aud_mod_info *info;

    mutex_lock (&mod_list_lock);
    list_for_each_entry (info, &audio_mod_list, list)
    {
        if (info->mod == modId)
        {
            list_del (&info->list);
            mutex_unlock (&mod_list_lock);
            kfree (info);
            rm_debug ("%x is deleted in module list.\n", modId);
            return RET_OK;
        }
    }

    mutex_unlock (&mod_list_lock);

    return RET_ERROR;
}

static void _RM_CreateModule (ADEC_MODULE_ID module)
{
    AUD_MOD_INFO_T *pModInfo;

    pModInfo = AUDIO_RM_GetModuleInfo (module);
    if (pModInfo != NULL)
    {
        if (pModInfo->countCreation == 0)
            aud_lm_create (_gpRmModOwner, module);

        pModInfo->countCreation++;
    }

    return;
}

static void _RM_DestroyModule (ADEC_MODULE_ID module)
{
    AUD_MOD_INFO_T *pModInfo;

    pModInfo = AUDIO_RM_GetModuleInfo (module);
    if (pModInfo != NULL)
    {
        if (pModInfo->countCreation > 0)
            pModInfo->countCreation--;

        if (pModInfo->countCreation == 0)
            aud_lm_destroy (_gpRmModOwner, module);
    }

    return;
}

/**
 * Initialize Module info
 *
 * @param 	: none
 * @return 	if succeeded -RET_OK , else - RET_OK.
 * @see
 */
static void _RM_ModInfoInit (AUD_MOD_INFO_T * pModInfo)
{
    UINT32 i;
    pModInfo->dev = LX_AUD_DEV_NONE;
    pModInfo->allocated = FALSE;
    pModInfo->status = AUD_STATUS_NONE;

    // initialize input port
    pModInfo->countInConnection = 0;

    for (i = 0; i < pModInfo->numInPort; i++)
    {
        pModInfo->inPort[i].mod = ADEC_MODULE_NOT_DEF;
    }
    // initialize output port
    pModInfo->countOutConnection = 0;

    for (i = 0; i < pModInfo->numOutPort * MAX_OUT_MULTI_SINK_PORT; i++)
    {
        pModInfo->outPort[i].mod = ADEC_MODULE_NOT_DEF;
    }

    AUD_KDRV_RM ("%s info is initialized.\n", pModInfo->modName);

    return;
}

/**
 * Alloc Module ( Module in Firmware, refer to adec_module_def.h )
 *
 * @param 	modType 		[in] module type to allocate
 * @param 	coreType 		[in] core type to allocate
 * @param 	mod 		[in] module to allocate
 * @return 	ADEC_MODULE_ID
 * @see
 */
ADEC_MODULE_ID AUDIO_RM_AllocModule (ADEC_MODULE_TYPE modType, ADEC_CORE_TYPE coreType,
    ADEC_MODULE_ID mod)
{
    UINT32 i;
    AUD_MOD_INFO_T *pModInfo;

    AUD_MOD_LOCK ();

    if (modType == ADEC_MOD_TYPE_NOT_DEF || modType >= ADEC_MOD_TYPE_MAX)
    {
        AUD_MOD_UNLOCK ();
        rm_error ("modType[%d] is invalid.\n", modType);
        return ADEC_MODULE_NOT_DEF;
    }

    if (mod == ADEC_MODULE_NOT_DEF)
    {
        // alloc source modules & add path
        for (i = 1; i < ADEC_MODULE_MAX; i++)
        {
            pModInfo = AUDIO_RM_GetModuleInfo (i);
            if (pModInfo == NULL)
            {
                continue;
            }

            if (pModInfo->modType == modType && (coreType == ADEC_CORE_NOT_DEF
                    || pModInfo->coreType == coreType))
            {
                if (modType != ADEC_MOD_TYPE_SOURCE)
                {
                    if (pModInfo->allocated == FALSE)
                    {
                        mod = i;
                        break;
                    }
                }
                else
                {
                    mod = i;
                    break;
                }
            }
        }
    }

    if (mod == ADEC_MODULE_NOT_DEF)
    {
        rm_error ("module with modType(%d),coreType(%d) is not allocated.\n", modType, coreType);
        AUD_MOD_UNLOCK ();
        return ADEC_MODULE_NOT_DEF;
    }

    pModInfo = AUDIO_RM_GetModuleInfo (mod);
    if (pModInfo == NULL)
    {
        rm_error ("pModInfo is NULL.\n");
        AUD_MOD_UNLOCK ();
        return ADEC_MODULE_NOT_DEF;
    }

    if (pModInfo->allocated == TRUE && pModInfo->modType != ADEC_MOD_TYPE_SOURCE)
    {
        AUD_MOD_UNLOCK ();
        rm_debug ("mod[%d] is already allocated.\n", mod);
        return ADEC_MODULE_NOT_DEF;
    }

    pModInfo->allocated = TRUE;

    if (IS_OLD_MODULE (mod))
    {
#ifndef DSP0_USE_DMA
        if (pModInfo->coreType != ADEC_CORE_DSP0)
#endif
#ifndef DSP1_USE_DMA
            if (pModInfo->coreType != ADEC_CORE_DSP1)
#endif
            {
                _RM_CreateModule (mod);
            }

        rm_debug ("%s(%d) is allocated.\n", ModuleList_GetModuleName (mod), mod);
    }
    else
        rm_debug ("%x(modType:%d,coreType:%d) is allocated.\n", mod, pModInfo->modType,
            pModInfo->coreType);


    AUD_MOD_UNLOCK ();

    return mod;
}

ADEC_MODULE_ID AUDIO_RM_AllocNamedModule (ADEC_MODULE_TYPE modType, ADEC_CORE_TYPE coreType,
    const char *pModName)
{
    AUD_MOD_INFO_T *pModInfo;
    ADEC_MODULE_ID mod = ADEC_MODULE_NOT_DEF;

    AUD_MOD_LOCK ();

    if (pModName)
    {
        mod = aud_inst_create (_gpRmModOwner, pModName, coreType, 0);
        if (_RM_AddModList (modType, coreType, mod) != RET_OK)
        {
            aud_inst_destroy (_gpRmModOwner, mod);
            mod = ADEC_MODULE_NOT_DEF;
        }
    }

    if (mod == ADEC_MODULE_NOT_DEF)
    {
        rm_error ("module(%s) with modType(%d),coreType(%d) is not allocated.\n", pModName, modType,
            coreType);
        AUD_MOD_UNLOCK ();

        return ADEC_MODULE_NOT_DEF;
    }

    pModInfo = AUDIO_RM_GetModuleInfo (mod);
    if (pModInfo == NULL)
    {
        rm_error ("AUDIO_RM_GetModuleInfo (%d) is failed.\n", mod);
        AUD_MOD_UNLOCK ();

        return ADEC_MODULE_NOT_DEF;
    }

    if (pModInfo->allocated == TRUE && pModInfo->modType != ADEC_MOD_TYPE_SOURCE)
    {
        AUD_MOD_UNLOCK ();
        rm_debug ("mod[%d] is already allocated.\n", mod);
        return ADEC_MODULE_NOT_DEF;
    }

    pModInfo->allocated = TRUE;

    rm_debug ("%s(modType:%d,coreType:%d) is allocated %x.\n", pModName, pModInfo->modType,
        pModInfo->coreType, mod);

    AUD_MOD_UNLOCK ();

    return mod;
}

/**
 * Free Module ( Module in Firmware, refer to adec_module_def.h )
 *
 * @param 	dev			[in] device of module to free
 * @param 	mod			[in] module to free
 * @return 	if succeeded -freed device num , else - ADEC_MODULE_NOT_DEF.
 * @see
 */
void AUDIO_RM_FreeModule (ADEC_MODULE_ID mod)
{
    AUD_MOD_INFO_T *pModInfo;

    AUD_MOD_LOCK ();

    pModInfo = AUDIO_RM_GetModuleInfo (mod);

    if (pModInfo != NULL)
    {
        if (IS_NEW_MODULE (mod))
        {
            aud_inst_destroy (_gpRmModOwner, mod);
            _RM_ModInfoInit (pModInfo);
            _RM_RemoveModList (mod);
        }
        else
        {
#ifndef DSP0_USE_DMA
            if (pModInfo->coreType != ADEC_CORE_DSP0)
#endif
#ifndef DSP1_USE_DMA
                if (pModInfo->coreType != ADEC_CORE_DSP1)
#endif
                {
                    _RM_DestroyModule (mod);
                }

            if (pModInfo->countCreation == 0)
            {
                // Initialize module info.
                _RM_ModInfoInit (pModInfo);
            }
            rm_debug ("%s is freed.\n", ModuleList_GetModuleName (mod));
        }
    }

    AUD_MOD_UNLOCK ();


    return;
}

/**
 * Add Module
 *
 * @param 	dev		 	[in] device
 * @param 	mod 		[in] module to insert
 * @return 	SINT32
 * @see
 */
SINT32 AUDIO_RM_AddModule (AUD_DEV_INFO_T * pDevInfo, ADEC_MODULE_ID mod)
{
    SINT32 retVal = RET_OK;
    UINT32 numMod = 0;
    AUD_MOD_INFO_T *pModInfo = NULL;

    pModInfo = AUDIO_RM_GetModuleInfo (mod);

    if (!pModInfo)
    {
        AUD_KDRV_ERROR ("mod[%x] is invalid.\n", mod);
        return RET_INVALID_PARAMS;
    }

    numMod = pDevInfo->numMod;
    pDevInfo->pModInfo[numMod] = pModInfo;
    pDevInfo->numMod++;
    pModInfo->dev = pDevInfo->dev;

    rm_debug ("modId[%x] is added to %s.\n", mod, pDevInfo->name);

    return retVal;
}

/**
 * RM Module from Device
 *
 * @param 	dev		 	[in] device
 * @param 	mod 		[in] module to insert
 * @param 	opt		 	[in] buffer option to use
 * @return 	SINT32
 * @see
 */
SINT32 AUDIO_RM_RemoveModule (AUD_DEV_INFO_T * pDevInfo, ADEC_MODULE_ID mod)
{
    UINT32 numMod = 0;
    SINT32 i = 0, j = 0;
    SINT32 retVal = RET_OK;
    AUD_MOD_INFO_T *pModInfo = NULL;

    pModInfo = AUDIO_RM_GetModuleInfo (mod);

    if (!pModInfo)
    {
        rm_error ("mod[%x] is invalid.\n", mod);
        return RET_INVALID_PARAMS;
    }

    numMod = pDevInfo->numMod;

    if (numMod == 0)
    {
        rm_debug ("mod(%x) is not found!!!\n", mod);
        return RET_OK;
    }

    // find module
    for (i = 0; i < numMod; i++)
    {
        pModInfo = pDevInfo->pModInfo[i];
        if (pModInfo == NULL)
        {
            rm_debug ("pModInfo is NULL.\n");
            continue;
        }

        if (pModInfo->mod == mod)
        {
            break;
        }
    }

    if (i == numMod)
    {
        rm_debug ("mod(%x) is not found!!!\n", mod);
        return RET_OK;
    }

    // sort modules
    for (j = i; j < numMod - 1; j++)
    {
        if (pDevInfo->pModInfo[j + 1] != NULL)
            pDevInfo->pModInfo[j] = pDevInfo->pModInfo[j + 1];
    }

    pDevInfo->pModInfo[numMod - 1] = NULL;
    pDevInfo->numMod--;

    if (IS_NEW_MODULE (mod))
        rm_debug ("%x is removed in %s.\n", mod, pDevInfo->name);
    else
        rm_debug ("%s is removed in %s.\n", ModuleList_GetModuleName (mod), pDevInfo->name);

    return retVal;
}

/**
 * Find Module in device By Module Type.
 *
 * @param 	dev				[in] device of module to find
 * @param 	modType			[in] module to find
 * @return 	ADEC_MODULE_ID.
 * @see
 */
ADEC_MODULE_ID AUDIO_RM_FindModuleType (AUD_DEV_INFO_T * pDevInfo, ADEC_MODULE_TYPE modType)
{
    AUD_MOD_INFO_T *pModInfo = NULL;
    ADEC_MODULE_ID modId = ADEC_MODULE_NOT_DEF;
    UINT32 i;

    if (modType == ADEC_MOD_TYPE_NOT_DEF || modType >= ADEC_MOD_TYPE_MAX)
    {
        rm_error ("modType[%d] is invalid.\n", modType);
        return ADEC_MODULE_NOT_DEF;
    }

    if (pDevInfo->numMod == 0)
    {
        return ADEC_MODULE_NOT_DEF;
    }

    for (i = 0; i < pDevInfo->numMod; i++)
    {
        pModInfo = pDevInfo->pModInfo[i];
        if (pModInfo != NULL)
        {
            if (pModInfo->modType == modType)
            {
                modId = pModInfo->mod;
                break;
            }
        }
    }

    if (modId == ADEC_MODULE_NOT_DEF)
    {
        rm_debug ("%s of %s is not found\n", ModuleList_GetModuleTypeName (modType),
            pDevInfo->name);
        return ADEC_MODULE_NOT_DEF;
    }

    return modId;
}


void AUDIO_RM_SetCoreType (ADEC_MODULE_TYPE mod_type, ADEC_CORE_TYPE core_type)
{
    // Only support docoder yet
    if (mod_type != ADEC_MOD_TYPE_DECODER)
    {
        rm_error ("Un-supported mod_type %d !!!\n", mod_type);
        return;
    }

    _gDecCoreType = core_type;
}

ADEC_CORE_TYPE AUDIO_RM_GetCoreType (ADEC_MODULE_TYPE mod_type)
{
    // Only support docoder yet
    if (mod_type != ADEC_MOD_TYPE_DECODER)
    {
        rm_error ("Un-supported mod_type %d !!!\n", mod_type);
        return ADEC_CORE_NOT_DEF;
    }

    return _gDecCoreType;
}

static struct device_desc device_descs[] = {
    /* *INDENT-OFF* */
    { LX_AUD_DEV_TYPE_DEC,  DEV_DEC_NUM, "dec", LIST_HEAD_INIT(device_descs[0].devices), __MUTEX_INITIALIZER(device_descs[0].lock), },
    { LX_AUD_DEV_TYPE_ENC,  DEV_ENC_NUM, "enc", LIST_HEAD_INIT(device_descs[1].devices), __MUTEX_INITIALIZER(device_descs[1].lock), },
    { LX_AUD_DEV_TYPE_CAP,  DEV_CAP_NUM, "cap", LIST_HEAD_INIT(device_descs[2].devices), __MUTEX_INITIALIZER(device_descs[2].lock), },
    { LX_AUD_DEV_TYPE_REN,  DEV_REN_NUM, "ren", LIST_HEAD_INIT(device_descs[3].devices), __MUTEX_INITIALIZER(device_descs[3].lock), },
    { LX_AUD_DEV_TYPE_ESREN,DEV_REN_NUM, "eren",LIST_HEAD_INIT(device_descs[4].devices), __MUTEX_INITIALIZER(device_descs[4].lock), },
    { LX_AUD_DEV_TYPE_MAS,  DEV_MAS_NUM, "mas", LIST_HEAD_INIT(device_descs[5].devices), __MUTEX_INITIALIZER(device_descs[5].lock), },
    { LX_AUD_DEV_TYPE_AAD,  DEV_AAD_NUM, "aad", LIST_HEAD_INIT(device_descs[6].devices), __MUTEX_INITIALIZER(device_descs[6].lock), },
    /* *INDENT-ON* */
};

struct device_desc *AUDIO_RM_GetDevDesc (LX_AUD_DEV_TYPE_T type)
{
    int i;

    for (i = 0; i < ARRAY_SIZE (device_descs); i++)
        if (device_descs[i].type == type)
            return device_descs + i;

    return NULL;
}

const char *_RM_GetDevName (LX_AUD_DEV_TYPE_T type)
{
    struct device_desc *desc = AUDIO_RM_GetDevDesc (type);

    if (!desc)
        return "unknown";
    return desc->name;
}

/**
 * Alloc Device (Decorder,Render,Master)
 *
 * @param 	devType 	[in] LX_AUD_DEV_TYPE_T
 * @return 	LX_AUD_DEV_T
 * @see		.
 */
struct aud_dev_info *AUDIO_RM_AllocDev (LX_AUD_DEV_TYPE_T devType, int devIndex)
{
    struct device_desc *desc;
    int selected_index;
    struct aud_dev_info *new_dev;
    struct list_head *insert_into;
    struct aud_dev_info *dev;

    /* search device description */
    desc = AUDIO_RM_GetDevDesc (devType);
    if (!desc)
    {
        rm_error ("unknown device type. %d\n", devType);
        return NULL;
    }
    rm_info ("alloc device %s, index %d\n", desc->name, devIndex);

    mutex_lock (&desc->lock);
    /* search empty index and used device index */
    if (devIndex < 0 || devIndex == DEFAULT_DEV_INDEX)
    {
        selected_index = 0;
        rm_trace ("search empty index..\n");
        list_for_each_entry (dev, &desc->devices, list)
        {
            rm_trace ("index %d\n", dev->index);
            if (dev->index > selected_index)
            {
                rm_trace ("index %d selected\n", selected_index);
                break;
            }
            selected_index++;
        }
    }
    else
    {
        selected_index = devIndex;
        list_for_each_entry (dev, &desc->devices, list)
        {
            rm_trace ("index %d\n", dev->index);
            if (dev->index == selected_index)
            {
                rm_error ("index %d already used\n", selected_index);
                mutex_unlock (&desc->lock);
                return NULL;
            }
        }
    }

    if (devIndex == -1)
    {
        for (selected_index = DEFAULT_DEV_INDEX + 1; selected_index < 0xFFFF; selected_index++)
        {
            BOOLEAN used = FALSE;

            list_for_each_entry (dev, &desc->devices, list)
            {
                if (dev->index == selected_index)
                {
                    used = TRUE;
                    break;
                }
            }

            if (used == FALSE)
            {
                break;
            }
        }

        if (selected_index == 0xFFFF)
        {
            rm_error ("no more device for %s.\n", desc->name);
            mutex_unlock (&desc->lock);
            return NULL;
        }

        rm_trace ("Select index %d\n", selected_index);
    }
    else if (selected_index >= desc->max_number)
    {
        rm_error ("no more device for %s. max %d\n", desc->name, desc->max_number);
        mutex_unlock (&desc->lock);
        return NULL;
    }

    /* allocate and initialize structure */
    new_dev = kcalloc (1, sizeof (*new_dev), GFP_KERNEL);
    if (!new_dev)
    {
        rm_error ("no mem\n");
        mutex_unlock (&desc->lock);
        return NULL;
    }
    new_dev->devType = devType;
    new_dev->dev = (devType << 16) | selected_index;
    new_dev->index = selected_index;
    new_dev->desc = desc;
    new_dev->event_mask = LX_AUD_EVENT_MASK_NONE;
    INIT_LIST_HEAD (&new_dev->noti_list);

    mutex_init (&new_dev->event_lock);
    init_waitqueue_head (&new_dev->event_wq);
    init_waitqueue_head (&new_dev->buf_wq);
    snprintf (new_dev->name, sizeof (new_dev->name), "%s%d", desc->name, selected_index);

    /* add to description list */
    insert_into = &desc->devices;
    list_for_each_entry (dev, &desc->devices, list)
    {
        if (dev->index > selected_index)
            break;
        rm_trace ("insert %s after %s\n", new_dev->name, dev->name);
        insert_into = &dev->list;
    }
    list_add (&new_dev->list, insert_into);

    mutex_unlock (&desc->lock);

    return new_dev;
}

int AUDIO_RM_BroadcastEvent (LX_AUD_EVENT_MSG_T event)
{
    int type;

    for (type = LX_AUD_DEV_TYPE_NONE + 1; type < LX_AUD_DEV_TYPE_MAX; type++)
    {
        struct device_desc *desc = AUDIO_RM_GetDevDesc (type);
        struct aud_dev_info *dev;

        if (!desc)
            continue;

        mutex_lock (&desc->lock);
        list_for_each_entry (dev, &desc->devices, list)
        {
            rm_debug ("event %d to %s\n", event, dev->name);
            AUDIO_NotifyEvent (dev, event);
        }
        mutex_unlock (&desc->lock);
    }

    return 0;
}

/**
 * Release Device's resources. (Decorder,Render,Master)
 *
 * @param 	dev 			[in] LX_AUD_DEV_T
 * @return 	void
 * @see		.
 */
void AUDIO_RM_ReleaseDev (struct aud_dev_info *dev)
{
    int i;

    for (i = (dev->numMod - 1); i >= 0; i--)
    {
        ADEC_MODULE_ID modId = ADEC_MODULE_NOT_DEF;
        SINT32 retVal = RET_OK;

        if (dev->pModInfo[i] != NULL)
            modId = dev->pModInfo[i]->mod;

        if (modId == ADEC_MODULE_NOT_DEF)
            continue;

        retVal = AUDIO_RM_RemoveModule (dev, modId);
        if (retVal < RET_OK)
        {
            rm_debug ("AUDIO_RM_RemoveModule(%s, %x) failed(%d)!!!\n", dev->name, modId, retVal);
            continue;
        }

        AUDIO_RM_FreeModule (modId);
    }

    dev->index = -1;

    rm_info ("Release %s..\n", dev->name);

    return;
}

/**
 * Free Device (Decorder,Render,Master)
 *
 * @param 	dev 			[in] LX_AUD_DEV_T
 * @return 	void
 * @see		.
 */
void AUDIO_RM_FreeDev (struct aud_dev_info *dev)
{
    rm_info ("free %s..\n", dev->name);

    /* remove from list and free */
    mutex_lock (&dev->desc->lock);
    list_del (&dev->list);
    mutex_unlock (&dev->desc->lock);
    kfree (dev);

    return;
}

/**
 * Initailization of  Device  and Module info
 *
 * @param 	: none
 * @return 	if succeeded -RET_OK , else - RET_OK.
 * @see
 */
SINT32 AUDIO_RM_DevInfoInit (void)
{
    UINT32 i;
    ModuleInfo modInfo;
    struct aud_mod_info *new_mod;

    mutex_lock (&mod_list_lock);

    _gpRmModOwner = aud_modlist_new_owner ("RM_MOD_OWNER");

    // initailize module info
    for (i = 1; i < ADEC_MODULE_MAX; i++)
    {
        SINT32 retVal = 0;
        int j;
        new_mod = kcalloc (1, sizeof (struct aud_mod_info), GFP_KERNEL);
        if (!new_mod)
        {
            mutex_unlock (&mod_list_lock);
            return -ENOMEM;
        }

        new_mod->dev = LX_AUD_DEV_NONE;
        new_mod->allocated = FALSE;
        mutex_init (&new_mod->lock);

        retVal = ModuleList_GetModuleInfo (i, &modInfo);
        if (retVal != ADEC_ERR_NONE)
        {
            rm_error ("ModuleList_GetModuleInfo(%d) failed!!!\n", i);
            continue;
        }

        // module id, module type, core type
        snprintf (new_mod->modName, sizeof (new_mod->modName), "%s", modInfo.name);
        new_mod->mod = modInfo.module;
        new_mod->modType = modInfo.type;
        new_mod->coreType = modInfo.location;

        // initialize input port
        new_mod->countInConnection = 0;
        new_mod->numInPort = modInfo.num_in;

        for (j = 0; j < modInfo.num_in; j++)
        {
            new_mod->inPort[j].mod = ADEC_MODULE_NOT_DEF;
        }

        // initialize output port
        new_mod->countOutConnection = 0;
        new_mod->numOutPort = modInfo.num_out;

        for (j = 0; j < MAX_OUT_PORT_CONNECT; j++)
        {
            new_mod->outPort[j].mod = ADEC_MODULE_NOT_DEF;
        }
        list_add (&new_mod->list, &audio_mod_list);
    }
    mutex_unlock (&mod_list_lock);

    rm_debug ("%s.%d] initialized.\n", __F__, __L__);

    return RET_OK;
}

/**
 * Get Pointer of Device information
 *
 * @param 	alloc 	[in] alloc device
 * @return 	if  succed-pointer of device information  sturct , else - .
 * @see
 */
struct aud_dev_info *AUDIO_RM_GetDevInfo (LX_AUD_DEV_T id)
{
    struct device_desc *desc = AUDIO_RM_GetDevDesc (id >> 16);
    struct aud_dev_info *dev;

    if (!desc)
    {
        rm_error ("unknown device id. %x\n", id);
        return NULL;
    }

    mutex_lock (&desc->lock);
    list_for_each_entry (dev, &desc->devices, list)
    {
        if (dev->dev == id)
        {
            mutex_unlock (&desc->lock);
            return dev;
        }
    }
    mutex_unlock (&desc->lock);

    if (id == LX_AUD_DEV_ENC0 || id == LX_AUD_DEV_ENC1)
        rm_debug ("unknown device id. %x\n", id);
    else
        rm_error ("unknown device id. %x\n", id);
    return NULL;
}

AUD_MOD_INFO_T *AUDIO_RM_GetModuleInfoLocked (ADEC_MODULE_ID mod)
{
    struct aud_mod_info *info;

    mutex_lock (&mod_list_lock);
    list_for_each_entry (info, &audio_mod_list, list)
    {
        if (info->mod == mod)
        {
            mutex_lock (&info->lock);
            mutex_unlock (&mod_list_lock);
            return info;
        }
    }
    mutex_unlock (&mod_list_lock);

    rm_error ("mod[%x] is invalid.\n", mod);
    return NULL;
}

/**
 * Get Pointer of Module information
 *
 * @param 	alloc 	[in] alloc device
 * @return 	if  succed-pointer of device information  sturct , else - .
 * @see
 */
AUD_MOD_INFO_T *AUDIO_RM_GetModuleInfo (ADEC_MODULE_ID mod)
{
    struct aud_mod_info *info;

    info = AUDIO_RM_GetModuleInfoLocked (mod);
    if (info)
        mutex_unlock (&info->lock);
    else
        rm_error ("mod[%x] is invalid.\n", mod);

    return info;
}

/**
 * Get Core of Given Module
 *
 * @param 	audioModule 	[in] alloc module
  * @return 	if  succed- Core(manager)   , else - .
 * @see
 */
ADEC_MODULE_ID AUDIO_RM_GetManagerModule (unsigned int uid)
{
    ADEC_MODULE_ID managerModule;
    unsigned int coreOfModule;

    coreOfModule = AUD_MODID_PROC (uid);
    if (coreOfModule == 0)
        coreOfModule = ModuleList_FindModule (uid);

    switch (coreOfModule)
    {
        case ADEC_CORE_ARM:
            managerModule = ADEC_MODULE_MAN_ARM;
            break;
        case ADEC_CORE_DSP0:
            managerModule = ADEC_MODULE_MAN_DSP0;
            break;
        case ADEC_CORE_DSP1:
            managerModule = ADEC_MODULE_MAN_DSP1;
            break;
        default:
            managerModule = ADEC_MODULE_NOT_DEF;
            break;
    }

    return managerModule;
}

/**
 * get core of given module
 */
ADEC_CORE_TYPE AUDIO_RM_GetModuleCore (ADEC_MODULE_ID mod)
{
    AUD_MOD_INFO_T *mod_info = AUDIO_RM_GetModuleInfo (mod);

    if (!mod_info)
        return ADEC_CORE_NOT_DEF;

    return mod_info->coreType;
}

/**
 * Get Index & Context of the Device
 *
 * @param 	dev				[in] device
 * @return 	coreOfDevice	core type
 * @see
 */
struct aud_dev_info *AUDIO_RM_GetDeviceIndex (UINT32 index, LX_AUD_DEV_TYPE_T devType,
    LX_AUD_DEV_OUT_TYPE_T devOutType)
{
    struct device_desc *desc;
    struct aud_dev_info *dev;

    if (devType == LX_AUD_DEV_TYPE_REN && devOutType != LX_AUD_DEV_OUT_PCM)
        desc = AUDIO_RM_GetDevDesc (LX_AUD_DEV_TYPE_ESREN);
    else
        desc = AUDIO_RM_GetDevDesc (devType);
    if (!desc)
    {
        rm_error ("unknown type. %x, %d, %d\n", devType, index, devOutType);
        return NULL;
    }

    rm_trace ("search index %d(%d) in %s\n", index, devOutType, desc->name);
    mutex_lock (&desc->lock);
    list_for_each_entry (dev, &desc->devices, list)
    {
        if (devType == LX_AUD_DEV_TYPE_REN)
        {
            if (dev->index == index && dev->devOutType == devOutType)
            {
                mutex_unlock (&desc->lock);
                return dev;
            }
        }
        else
        {
            if (dev->index == index)
            {
                mutex_unlock (&desc->lock);
                return dev;
            }
        }
    }
    rm_debug ("no such device for index %d(%d) in %s\n", index, devOutType, desc->name);
    mutex_unlock (&desc->lock);
    return NULL;
}

/**
 * Get module of Given input type
 *
 * @param 	mod 	[in] module
  * @return 	ADEC_MODULE_ID.
 * @see
 */
ADEC_MODULE_ID AUDIO_RM_GetModuleInputType (LX_AUD_INPUT_T inputType)
{
    ADEC_MODULE_ID inputModule;
    AUD_MOD_INFO_T *pModInfo = NULL;

    switch (inputType)
    {
        case LX_AUD_INPUT_TP0:
            inputModule = ADEC_MODULE_TP_IN_0;
            break;
        case LX_AUD_INPUT_TP1:
            inputModule = ADEC_MODULE_TP_IN_1;
            break;
        case LX_AUD_INPUT_SIF:
            inputModule = ADEC_MODULE_AAD_IN;
            break;
        case LX_AUD_INPUT_ADC:
            inputModule = ADEC_MODULE_ADC_IN;
            break;
        case LX_AUD_INPUT_HDMI0:
        case LX_AUD_INPUT_HDMI1:
        case LX_AUD_INPUT_HDMI2:
        case LX_AUD_INPUT_HDMI3:
            inputModule = ADEC_MODULE_HDMI_IN_0;
            pModInfo = AUDIO_RM_GetModuleInfo (inputModule);
            if ((pModInfo != NULL) && ((pModInfo->allocated == FALSE)
                    || (gSourceModuleInput[inputModule - ADEC_MODULE_TP_IN_0] == inputType)))
                break;

            inputModule = ADEC_MODULE_HDMI_IN_1;
            pModInfo = AUDIO_RM_GetModuleInfo (inputModule);
            if ((pModInfo != NULL) && ((pModInfo->allocated == FALSE)
                    || (gSourceModuleInput[inputModule - ADEC_MODULE_TP_IN_0] == inputType)))
                break;
            else
                return ADEC_MODULE_NOT_DEF;
        case LX_AUD_INPUT_I2S:
            inputModule = ADEC_MODULE_I2S_IN_0;
            break;
        case LX_AUD_INPUT_SYSTEM:
        default:
            rm_debug ("InputType[%d] is not available \n", inputType);
            return ADEC_MODULE_NOT_DEF;
    }

    if ((inputModule >= ADEC_MODULE_TP_IN_0) && (inputModule <= ADEC_MODULE_I2S_IN_0))
        gSourceModuleInput[inputModule - ADEC_MODULE_TP_IN_0] = inputType;

    rm_debug ("source(%d), input(%d)\n", inputModule, inputType);

    return inputModule;
}

UINT32 AUDIO_RM_GetCountCreation (ADEC_MODULE_ID modId)
{
    AUD_MOD_INFO_T *pModInfo = NULL;
    UINT32 countCreation = 0;

    pModInfo = AUDIO_RM_GetModuleInfo (modId);
    if (pModInfo != NULL)
        countCreation = pModInfo->countCreation;

    return countCreation;
}
