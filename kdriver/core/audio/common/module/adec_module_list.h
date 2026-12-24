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
 *  @file adec_module_list.h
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


/******************************************************************************
 Header File Guarder
 ******************************************************************************/
#ifndef __ADEC_MODULE_LIST_H__
#define __ADEC_MODULE_LIST_H__

#include "common/adec_common.h"
#include "common/link.h"

typedef enum _ADEC_CORE_TYPE
{
    ADEC_CORE_NOT_DEF = 0,
    ADEC_CORE_START,
    ADEC_CORE_ARM = ADEC_CORE_START,
    ADEC_CORE_DSP0,
    ADEC_CORE_DSP1,
    ADEC_CORE_MAX,
    ADEC_CORE_ANY = ADEC_CORE_MAX,
    ADEC_CORE_START_PROC,
}ADEC_CORE_TYPE;

typedef enum _ADEC_BUF_TYPE
{
    ADEC_BUF_NOT_DEF = 0,
    ADEC_BUF_INTRA,
    ADEC_BUF_INTER,
    ADEC_BUF_INTER_WRITER,
    ADEC_BUF_INTER_READER,
    ADEC_BUF_MULTI_SINK,
    ADEC_BUF_MULTI_CLIENT,
    ADEC_BUF_MAX,
}ADEC_BUF_TYPE;

typedef enum _ADEC_BUF_IO_TYPE
{
    ADEC_BUF_IO_NOT_DEF = 0,
    ADEC_BUF_IO_INTERNAL,
    ADEC_BUF_IO_DELAY,
    ADEC_BUF_IO_INPUT,
    ADEC_BUF_IO_OUTPUT,
    ADEC_BUF_IO_MAX,
}ADEC_BUF_IO_TYPE;

typedef enum _ADEC_MODULE_TYPE
{
    ADEC_MOD_TYPE_NOT_DEF,
    ADEC_MOD_TYPE_SOURCE,
    ADEC_MOD_TYPE_REFOMATTER,
    ADEC_MOD_TYPE_SINK,
    ADEC_MOD_TYPE_DECODER,
    ADEC_MOD_TYPE_ENCODER,
    ADEC_MOD_TYPE_RENDERER,
    ADEC_MOD_TYPE_PCMCVT,
    ADEC_MOD_TYPE_MIXER,
    ADEC_MOD_TYPE_SE,
    ADEC_MOD_TYPE_DAP,
    ADEC_MOD_TYPE_DTSVIRTUALX,
    ADEC_MOD_TYPE_DDPENC,
    ADEC_MOD_TYPE_LIPSYNC,
    ADEC_MOD_TYPE_INPUTCTRL,
    ADEC_MOD_TYPE_OUTCTRL,
    ADEC_MOD_TYPE_ESOUTCTRL,
    ADEC_MOD_TYPE_BYPASS,
    ADEC_MOD_TYPE_MANAGER,
    ADEC_MOD_TYPE_DBG_MOR,
    ADEC_MOD_TYPE_SOLA,
    ADEC_MOD_TYPE_CTRLSRC,
    ADEC_MOD_TYPE_DTOCTRL,
    ADEC_MOD_TYPE_PCM,
    ADEC_MOD_TYPE_SPDIF,
    ADEC_MOD_TYPE_EXT_BUF,
    ADEC_MOD_TYPE_RTS,
    ADEC_MOD_TYPE_GLUE,
    ADEC_MOD_TYPE_GAIN,
    ADEC_MOD_TYPE_FADER,
    ADEC_MOD_TYPE_AISOUND,
    ADEC_MOD_TYPE_DELAY,
    ADEC_MOD_TYPE_CAPTURE,
	// wonseonheo: for dynamic module addition
#if 0
	ADEC_MOD_TYPE_SINK_FS23TIMER,
	ADEC_MOD_TYPE_BYPASS_TEST,
	ADEC_MOD_TYPE_PCMCVT_TEST,
	ADEC_MOD_TYPE_SOURCE_SIN_GEN,
	ADEC_MOD_TYPE_SINK_PCM_OUT,
	ADEC_MOD_TYPE_SINK_FILE_DUMP,
	ADEC_MOD_TYPE_MANAGER_ARM,
	ADEC_MOD_TYPE_MANAGER_DSP0,
	ADEC_MOD_TYPE_MANAGER_DSP1,
#endif

    ADEC_MOD_TYPE_MAX,
}ADEC_MODULE_TYPE;

#define INVALID_MODULE_ID(x) ((x) <= 0 || ((x) >= ADEC_MODULE_MAX))

typedef enum _ADEC_MODULE_ID
{
    ADEC_MODULE_NOT_DEF = 0,
#ifdef ADEC_MODULE_DEF
#undef ADEC_MODULE_DEF
#endif
#define ADEC_MODULE_DEF(__MODULE, ...) __MODULE,

#include "adec_module_def.h"

#undef ADEC_MODULE_DEF

    ADEC_MODULE_MAX
}ADEC_MODULE_ID;

typedef struct _ModuleInfo
{
    ADEC_MODULE_ID      module;
    char*               name;
    ADEC_MODULE_TYPE    type;
    ADEC_CORE_TYPE      location;
    int                 num_in;
    int                 num_out;
#define ADEC_CNST_MODULE_MAX_OUT_PORT       4
    ADEC_BUF_TYPE       out_buffer_type[ADEC_CNST_MODULE_MAX_OUT_PORT];
    struct link         list_head;
}ModuleInfo;

typedef struct _ModuleMemInfo
{
    ADEC_MODULE_ID      module;
    ADEC_BUF_IO_TYPE    ioType;
    int                 bufSize;
    int                 accessSize;
    int                 auCount;
    int                 def_bufSize;
    int                 def_accessSize;
    int                 def_auCount;
    struct link         list_head;
}ModuleMemInfo;

struct module_desc
{
    ADEC_MODULE_TYPE    type;
    int                 max_number;
    char*               name;

    struct link         modules;
    ADEC_MUTEX(lock);
};


ADEC_RESULT     ModuleList_SetPlatform(ADEC_CORE_TYPE _core);
#if ADEC_OPT_CODE == CODE_DSP
#if _DSP_TYPE == 0
#define  ModuleList_GetPlatform()       ADEC_CORE_DSP0
#else
#define  ModuleList_GetPlatform()       ADEC_CORE_DSP1
#endif
#else
ADEC_CORE_TYPE  ModuleList_GetPlatform(void);
#endif
unsigned int  ModuleList_FindModule(unsigned int muid);
ADEC_RESULT     ModuleList_SetModuleInfo(ADEC_MODULE_ID _module, ModuleInfo* _info);
ADEC_RESULT     ModuleList_GetModuleInfo(ADEC_MODULE_ID _module, ModuleInfo* _info);
int             ModuleList_GetModuleList(ADEC_MODULE_TYPE _type, ADEC_MODULE_ID *_result_array, int _array_size);
const char     *ModuleList_GetModuleName(unsigned int module);
const char     *ModuleList_GetModuleTypeName(ADEC_MODULE_TYPE _module_type);

#if 0
struct module_desc *get_module_desc (ADEC_MODULE_TYPE type);
void            ModuleList_Init(void);
ModuleInfo     *ModuleList_AddDynamicModule (ADEC_MODULE_TYPE type);
#endif

ModuleMemInfo  *ModuleList_GetModuleMemoryInfo(ADEC_MODULE_ID _module);


#endif //__ADEC_MODULE_LIST_H__
/** @} */
