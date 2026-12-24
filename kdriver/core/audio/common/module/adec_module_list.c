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
 *  @file adec_module_list.c
 *
 *
 *  @author     Jung, Kyung Soon (kyungsoon.jung@leg.com)
 *  @version    0.0.1
 *  @date       2012-03-19
 *  @note
 *  @see        http://www.lge.com
 *  @addtogroup ADEC_COMMON
 *  @{
 */

#include "common/adec_common.h"

#include "adec_module_list.h"

#include "module/uid.h"

#if 0
static struct module_desc module_descs[ADEC_MODULE_MAX];
#endif

#define MODULELIST_INIT(INDEX, TYPE, NAME) \
    { \
    module_descs[(INDEX)].type = TYPE; \
    module_descs[(INDEX)].max_number = ADEC_MODULE_MAX; \
    snprintf (module_descs[(INDEX)].name, strlen(NAME)+1, "%s", NAME); \
    link_init(&(module_descs[(INDEX)].modules)); \
    ADEC_MUTEX_INIT(&(module_descs[(INDEX)].lock)); \
    }

#if (ADEC_OPT_CODE==CODE_DSP)
static
#endif
ModuleInfo gModuleInfo[ADEC_MODULE_MAX] = {
    {
            ADEC_MODULE_NOT_DEF,
            "NOT_DEF",
            ADEC_MOD_TYPE_NOT_DEF,
            ADEC_CORE_NOT_DEF,
            0,
            0,
            {
                    ADEC_BUF_NOT_DEF,
                    ADEC_BUF_NOT_DEF,
                    ADEC_BUF_NOT_DEF,
                    ADEC_BUF_NOT_DEF,
                }
        },
#ifdef ADEC_MODULE_DEF
#undef ADEC_MODULE_DEF
#endif
#ifdef __BUF_END
#undef __BUF_END
#endif

#ifdef _MSC_VER
#define __BUF_END(...)  ADEC_BUF_NOT_DEF
#define __MOD_DECL(__MODULE, __MODULE_NAME, __MODULE_TYPE, __LOCATION, __NUM_IN, __NUM_OUT, __PORT_0_TYPE) \
    {\
        __MODULE,\
        __MODULE_NAME,\
        __MODULE_TYPE,\
        __LOCATION,\
        __NUM_IN,\
        __NUM_OUT,\
        {\
            __PORT_0_TYPE,\
        },\
    },
#else
#define __BUF_END(...)  ADEC_BUF_NOT_DEF,ADEC_BUF_NOT_DEF,ADEC_BUF_NOT_DEF,ADEC_BUF_NOT_DEF
#define __MOD_DECL(__MODULE, __MODULE_NAME, __MODULE_TYPE, __LOCATION, __NUM_IN, __NUM_OUT, __PORT_0_TYPE, __PORT_1_TYPE, __PORT_2_TYPE, __PORT_3_TYPE, ...) \
    {\
        __MODULE,\
        __MODULE_NAME,\
        __MODULE_TYPE,\
        __LOCATION,\
        __NUM_IN,\
        __NUM_OUT,\
        {\
            __PORT_0_TYPE,\
            __PORT_1_TYPE,\
            __PORT_2_TYPE,\
            __PORT_3_TYPE,\
        },\
    },
#endif
#define ADEC_MODULE_DEF(__MODULE, __MODULE_NAME, __MODULE_TYPE, __LOCATION, __NUM_IN, __NUM_OUT, ...)\
    __MOD_DECL(__MODULE, __MODULE_NAME, __MODULE_TYPE, __LOCATION, __NUM_IN, __NUM_OUT, __VA_ARGS__)
#include "adec_module_def.h"
#undef ADEC_MODULE_DEF
#undef __MOD_DECL
#undef __BUF_END

};

#if (ADEC_OPT_CODE==CODE_KERNEL)
EXPORT_SYMBOL (gModuleInfo);
#endif

static ModuleMemInfo gModuleMemInfo[ADEC_MODULE_MAX] = {
    {
            ADEC_MODULE_NOT_DEF,
            ADEC_BUF_IO_NOT_DEF,
            ADEC_BUF_IO_NOT_DEF,
            ADEC_BUF_IO_NOT_DEF,
            ADEC_BUF_IO_NOT_DEF,
            ADEC_BUF_IO_NOT_DEF,
            ADEC_BUF_IO_NOT_DEF,
            ADEC_BUF_IO_NOT_DEF,
        },
#ifdef ADEC_MODULE_MEM_DEF
#undef ADEC_MODULE_MEM_DEF
#endif

#define __MOD_BUF_DECL(__MODULE_ID, __IO_TYPE, __BUF_SIZE, __ACCESS_SIZE, __AU_SIZE, __DEF_BUF_SIZE, __DEF_ACCESS_SIZE, __DEF_AU_COUNT)\
    {\
        __MODULE_ID,\
        __IO_TYPE,\
        __BUF_SIZE,\
        __ACCESS_SIZE,\
        __AU_SIZE,\
        __DEF_BUF_SIZE,\
        __DEF_ACCESS_SIZE,\
        __DEF_AU_COUNT\
    },

#define ADEC_MODULE_MEM_DEF(__MODULE_ID, __IO_TYPE, __BUF_SIZE, __ACCESS_SIZE, __AU_SIZE, __DEF_BUF_SIZE, __DEF_ACCESS_SIZE, __DEF_AU_COUNT)\
    __MOD_BUF_DECL(__MODULE_ID, __IO_TYPE, __BUF_SIZE, __ACCESS_SIZE, __AU_SIZE, __DEF_BUF_SIZE, __DEF_ACCESS_SIZE, __DEF_AU_COUNT)
#include "adec_module_mem_def.h"
#undef ADEC_MODULE_DEF
#undef __MOD_BUF_DECL

};

static unsigned int gCurrentCoreType = ADEC_CORE_ARM;

ADEC_RESULT ModuleList_SetPlatform (unsigned int _core)
{
    gCurrentCoreType = _core;
    return ADEC_ERR_NONE;
}

#if ADEC_OPT_CODE != CODE_DSP
ADEC_CORE_TYPE ModuleList_GetPlatform (void)
{
    return gCurrentCoreType;
}
#endif

/* return processor number that owns the module */
unsigned int ModuleList_FindModule (unsigned int muid)
{
    if (AUD_MODID_PROC (muid))
        return AUD_MODID_PROC (muid);

    if (muid >= ADEC_MODULE_MAX)
    {
        return ADEC_CORE_NOT_DEF;
    }

    return gModuleInfo[muid].location;
}

ADEC_RESULT ModuleList_GetModuleInfo (ADEC_MODULE_ID _module, ModuleInfo * _info)
{
    ADEC_ASSERT (_info != NULL, return ADEC_ERR_NULL;);
    if (INVALID_MODULE_ID (_module))
    {
        return ADEC_ERR_RANGE;
    }

    //*_info = gModuleInfo[_module];
    ADEC_MEMCPY (NULL, _info, &gModuleInfo[_module], sizeof (ModuleInfo));

    return ADEC_ERR_NONE;
}

ADEC_RESULT ModuleList_SetModuleInfo (ADEC_MODULE_ID _module, ModuleInfo * _info)
{
    ADEC_ASSERT (_info != NULL, return ADEC_ERR_NULL;);
    if (INVALID_MODULE_ID (_module))
    {
        return ADEC_ERR_RANGE;
    }

    ADEC_MEMCPY (NULL, &gModuleInfo[_module], _info, sizeof (ModuleInfo));

    return ADEC_ERR_NONE;
}

int ModuleList_GetModuleList (ADEC_MODULE_TYPE _type, ADEC_MODULE_ID * _result_array,
    int _array_size)
{
    int i;
    int result_cnt;
    ADEC_ASSERT (_result_array != NULL, return ADEC_ERR_NULL;);

    for (i = 0, result_cnt = 0; i < ADEC_MODULE_MAX && result_cnt < _array_size; i++)
    {
        if (gModuleInfo[i].type == _type)
        {
            _result_array[result_cnt] = (ADEC_MODULE_ID) i;
            result_cnt++;
        }
    }

    return result_cnt;
}

const char *ModuleList_GetModuleName (unsigned int module)
{
    if (module >= ADEC_MODULE_MAX)
        return "";

    return gModuleInfo[module].name;
}

static const char *gModuleTypeName[ADEC_MOD_TYPE_MAX + 1] = {
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_NOT_DEF], "NOT_DEF"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_SOURCE], "SOURCE"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_REFOMATTER], "REFORM"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_SINK], "SINK"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_DECODER], "DEC"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_ENCODER], "ENC"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_RENDERER], "RENDERER"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_PCMCVT], "PCMCVT"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_MIXER], "MIX"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_SE], "SE"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_DAP], "DAP"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_DTSVIRTUALX], "DTSVIRTUALX"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_DDPENC], "DDPENC"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_LIPSYNC], "LIPSYNC"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_INPUTCTRL], "INPUTCTRL"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_OUTCTRL], "OUTCTRL"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_ESOUTCTRL], "ESOUTCTRL"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_BYPASS], "BYPASS"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_MANAGER], "MAN"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_DBG_MOR], "DBG_MOR"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_SOLA], "SOLA"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_CTRLSRC], "CTRLSRC"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_DTOCTRL], "DTOCTRL"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_EXT_BUF], "EXTBUF"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_RTS], "RTS"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_GLUE], "GLUE"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_GAIN], "GAIN"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_FADER], "FADER"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_DELAY], "DELAY"),
    __ADEC_FILED_INIT ([ADEC_MOD_TYPE_MAX], "INVALID")
};

const char *ModuleList_GetModuleTypeName (ADEC_MODULE_TYPE _module_type)
{
    if (_module_type > ADEC_MOD_TYPE_MAX || _module_type < 0)
    {
        return "INVALID";
    }

    if (gModuleTypeName[_module_type] == NULL)
    {
        return "UNKNOWN";
    }

    return gModuleTypeName[_module_type];
}

ModuleMemInfo *ModuleList_GetModuleMemoryInfo (ADEC_MODULE_ID _module)
{
    if (INVALID_MODULE_ID (_module))
    {
        return NULL;
    }

    return &gModuleMemInfo[_module];
}

#if (ADEC_OPT_CODE == CODE_KERNEL)
EXPORT_SYMBOL (ModuleList_SetPlatform);
EXPORT_SYMBOL (ModuleList_GetPlatform);
EXPORT_SYMBOL (ModuleList_FindModule);
EXPORT_SYMBOL (ModuleList_GetModuleInfo);
EXPORT_SYMBOL (ModuleList_SetModuleInfo);
EXPORT_SYMBOL (ModuleList_GetModuleList);
EXPORT_SYMBOL (ModuleList_GetModuleName);
EXPORT_SYMBOL (ModuleList_GetModuleTypeName);
EXPORT_SYMBOL (ModuleList_GetModuleMemoryInfo);
#endif

/** @} */
