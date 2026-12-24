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

#include "audio_buffer.h"

#include "common/adec_config.h"
#include "buffer/adec_buf.h"
#include "buffer/adec_buf_monitor.h"

#include "audio_drv_master.h"
#include "audio_drv_decoder.h"
#include "audio_drv_manager.h"
#include "audio_imc_func.h"
#include "module_list.h"

#include "imc/cmd/module_cmd_glue.h"

#include "log.h"

logm_define (aud_cm, log_level_noti);
#define cm_trace(fmt,args...)	logm_trace(aud_cm,fmt,##args)
#define cm_debug(fmt,args...)	logm_debug(aud_cm,fmt,##args)
#define cm_info(fmt,args...)	logm_info(aud_cm,fmt,##args)
#define cm_noti(fmt,args...)	logm_noti(aud_cm,fmt,##args)
#define cm_error(fmt,args...)	logm_error(aud_cm,fmt,##args)

extern struct aud_mod_owner *_gpRmModOwner;
extern bool gbUseNewModule;
extern ADEC_MODULE_ID gModPcmRen;

static int _CM_IsExtBufType (ADEC_MODULE_ID mod)
{
    AUD_MOD_INFO_T *pModInfo;

    pModInfo = AUDIO_RM_GetModuleInfo (mod);
    if (!pModInfo)
    {
        cm_error ("pModInfo is NULL.\n");
        return RET_ERROR;
    }

    return (pModInfo->modType == ADEC_MOD_TYPE_EXT_BUF);
}

static int _CM_IsSameCoreType (ADEC_MODULE_ID inMod, ADEC_MODULE_ID outMod)
{
    ADEC_CORE_TYPE inCoreType = ADEC_CORE_NOT_DEF, outCoreType = ADEC_CORE_NOT_DEF;

    outCoreType = ModuleList_FindModule (outMod);
    inCoreType = ModuleList_FindModule (inMod);

    return (outCoreType == inCoreType && (!_CM_IsExtBufType (inMod) && !_CM_IsExtBufType (outMod)));
}

/**
 * Allocate Port
 *
 * @param 	pModInfo		[in] module info
 * @param 	bInOut			[in] is input or output
 * @param 	index		 	[in] index of output ports
 * @see
 */
static SINT32 _CM_AllocPort (AUD_MOD_INFO_T * pModInfo, SINT32 port)
{
    UINT32 i = 0;

    if ((port & OUT_PORT) == OUT_PORT)
    {
        for (i = (port & 0x1F); i < pModInfo->numOutPort * MAX_OUT_MULTI_SINK_PORT; i++)
        {
            if (pModInfo->outPort[i].mod == ADEC_MODULE_NOT_DEF)
            {
                break;
            }
        }

        if (i >= pModInfo->numOutPort * MAX_OUT_MULTI_SINK_PORT)
        {
            cm_error ("OutPort[%x] is not allocated in %s.\n", i,
                ModuleList_GetModuleName (pModInfo->mod));
            return RET_ERROR;
        }

        port = OUT_PORT + i;

        cm_debug ("OutPort[%x] is allocated in %s.\n", port,
            ModuleList_GetModuleName (pModInfo->mod));
    }
    else                        // if ((port & OUT_PORT) == IN_PORT)
    {
        if (pModInfo->numInPort != 0)
        {
            for (i = port; i < pModInfo->numInPort; i++)
            {
                if (pModInfo->inPort[i].mod == ADEC_MODULE_NOT_DEF)
                {
                    break;
                }
            }

            if (i >= pModInfo->numInPort)
            {
                cm_error ("InPort[%x] is not allocated in %s.\n", i,
                    ModuleList_GetModuleName (pModInfo->mod));
                return RET_ERROR;
            }
        }

        port = i;

        cm_debug ("InPort[%x] is allocated in %s.\n", port,
            ModuleList_GetModuleName (pModInfo->mod));
    }

    return port;
}

/**
 * Free Port
 *
 * @param 	pModInfo		[in] module info
 * @param 	bInOut			[in] is input or output
 * @param 	index		 	[in] index of output ports
 * @see
 */
static void _CM_FreePort (AUD_MOD_INFO_T * pModInfo, SINT32 port)
{
    SINT32 freePort;

    if (pModInfo == NULL)
    {
        cm_error ("pModInfo is invalid.\n");
        return;
    }

    freePort = port & 0x1F;

    if ((port & OUT_PORT) == OUT_PORT)
    {
        if (freePort > pModInfo->numOutPort * MAX_OUT_MULTI_SINK_PORT)
        {
            cm_error ("OutPort[%x] is not valid.\n", port);
            return;
        }

        pModInfo->outPort[freePort].mod = ADEC_MODULE_NOT_DEF;
        pModInfo->countOutConnection--;

        cm_debug ("OutPort[%x] is freed in %s.\n", port, ModuleList_GetModuleName (pModInfo->mod));
    }
    else                        // if ((port & OUT_PORT) == IN_PORT)
    {
        if (freePort > pModInfo->numInPort)
        {
            cm_error ("InPort[%x] is not valid.\n", port);
            return;
        }

        pModInfo->inPort[freePort].mod = ADEC_MODULE_NOT_DEF;
        pModInfo->countInConnection--;

        cm_debug ("InPort[%x] is freed in %s.\n", port, ModuleList_GetModuleName (pModInfo->mod));
    }

    return;
}

static SINT32 _CM_AllocBuf (const void *_self, ADEC_MODULE_ID _module,
    unsigned int _port, unsigned int buffer_offset, unsigned int _size, unsigned int coworker)
{
    CmCmdAllocBuf allocBuf;
    ADEC_MODULE_ID managerModule;

    if (_CM_IsExtBufType (_module))
    {
        cm_trace ("ext buffer. ignore\n");
        return 0;
    }

    managerModule = AUDIO_RM_GetManagerModule (_module);

    allocBuf.module = _module;
    allocBuf.port = _port;
    allocBuf.buffer_offset = buffer_offset;
    allocBuf.size = _size;
    allocBuf.cowork_module = coworker;
    AUDIO_IMC_SendCmdParamSync (CM_CMD_ALLOC_BUF, managerModule, sizeof (CmCmdAllocBuf), &allocBuf);

    cm_debug ("man:%s, mod:%s.%x, offset:0x%x, size:0x%x, coworker:%d.\n",
        ModuleList_GetModuleName (managerModule),
        ModuleList_GetModuleName (_module), _port, buffer_offset, _size, coworker);

    return RET_OK;
}

static SINT32 _CM_DeallocBuf (const void *_self, ADEC_MODULE_ID _module, unsigned int _port)
{
    CmCmdDeallocBuf deallocBuf;
    ADEC_MODULE_ID managerModule;

    if (_CM_IsExtBufType (_module))
    {
        cm_trace ("ext buffer. ignore\n");
        return 0;
    }

    managerModule = AUDIO_RM_GetManagerModule (_module);

    deallocBuf.module = _module;
    deallocBuf.port = _port;
    AUDIO_IMC_SendCmdParamSync (CM_CMD_DEALLOC_BUF, managerModule, sizeof (CmCmdDeallocBuf),
        &deallocBuf);

    cm_debug ("mod:%s.%x\n", ModuleList_GetModuleName (_module), _port);

    return RET_OK;
}

/**
 * Get Port
 *
 * @param 	pModInfo		[in] module info
 * @param 	bInOut			[in] is input or output
 * @param 	connectedMod 	[in] connectedMod
 * @see
 */
SINT32 AUDIO_CM_GetPort (ADEC_MODULE_ID mod, UINT32 inOut, ADEC_MODULE_ID connectedMod)
{
    UINT32 i = 0;
    UINT32 getPort = 0;
    AUD_MOD_INFO_T *pModInfo = NULL;

    pModInfo = AUDIO_RM_GetModuleInfo (mod);
    if (!pModInfo)
    {
        cm_error ("mod[%x] is invalid.\n", mod);
        return RET_ERROR;
    }

    if (inOut == OUT_PORT)
    {
        for (i = 0; i < pModInfo->numOutPort * MAX_OUT_MULTI_SINK_PORT; i++)
        {
            if (pModInfo->outPort[i].mod == connectedMod)
            {
                break;
            }
        }

        if (i == pModInfo->numOutPort * MAX_OUT_MULTI_SINK_PORT)
        {
            cm_debug ("connectedMod[%s] is not found in outPorts of %s.\n",
                ModuleList_GetModuleName (connectedMod), ModuleList_GetModuleName (mod));
            return RET_ERROR;
        }

        getPort = OUT_PORT + i;

        cm_debug ("connectedMod[%s] is found in outPort[%x] of %s.\n",
            ModuleList_GetModuleName (connectedMod), getPort, ModuleList_GetModuleName (mod));
    }
    else                        // if (inOut == IN_PORT)
    {
        if (pModInfo->numInPort != 0)
        {
            for (i = 0; i < pModInfo->numInPort; i++)
            {
                if (pModInfo->inPort[i].mod == connectedMod)
                {
                    break;
                }
            }

            if (i == pModInfo->numInPort)
            {
                cm_debug
                    ("connectedMod[%s] is not found in inPorts of %s.\n",
                    ModuleList_GetModuleName (connectedMod), ModuleList_GetModuleName (mod));
                return RET_ERROR;
            }
        }

        getPort = i;

        cm_debug ("connectedMod[%s] is found in inPort[%x] of %s.\n",
            ModuleList_GetModuleName (connectedMod), getPort, ModuleList_GetModuleName (mod));
    }

    return getPort;
}

static LX_AUD_BUF_MEM_CFG_S_T *_CM_ConnectCores (AUD_DEV_INFO_T * dev_info,
    AUD_BUFFER_TYPE_T buf_type, ADEC_MODULE_ID in_mod, unsigned int in_port, ADEC_MODULE_ID out_mod,
    unsigned int out_port)
{
    LX_AUD_BUF_MEM_CFG_S_T *old_cfg, *cfg;
    ADEC_MODULE_ID ext_mod = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID glue = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID cowork_uid = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID real_in_mod = in_mod;
    ADEC_MODULE_ID real_out_mod = out_mod;
    unsigned int ext_port = 0;
    AUD_MOD_INFO_T *pModInInfo = NULL;
    AUD_MOD_INFO_T *pModExtInfo = NULL;

    cm_info ("allocate buffer type %d, between %s:%x and %s:%x\n", buf_type,
        ModuleList_GetModuleName (in_mod), in_port, ModuleList_GetModuleName (out_mod), out_port);

    /* make glue */
    if ((gbUseNewModule == TRUE) && (IS_NEW_MODULE (in_mod) || IS_NEW_MODULE (out_mod)))
    {
        if (!_CM_IsExtBufType (in_mod))
        {
            glue = real_in_mod =
                aud_prepare_ext_buf (_gpRmModOwner, in_mod, in_port, AUD_PORT_INPUT);
            cowork_uid = out_mod;
        }

        if (!_CM_IsExtBufType (out_mod))
        {
            glue = real_out_mod =
                aud_prepare_ext_buf (_gpRmModOwner, out_mod, MOD_OUT_PORT_ORDER (out_port),
                AUD_PORT_OUTPUT);
            cowork_uid = in_mod;
        }

        if (!real_out_mod || !real_in_mod)
        {
            cm_error ("cannot allocate glue for %s.%d -> %s.%d\n",
                ModuleList_GetModuleName (in_mod), in_port,
                ModuleList_GetModuleName (out_mod), out_port);
            return NULL;
        }
    }

    /* allocate buffer cfg */
    cfg = AUDIO_AllocBufferCfg (buf_type, real_out_mod, real_in_mod);
    if (!cfg)
    {
        cm_error ("cannot allocate buffer type %d, between %s:%x and %s:%x\n", buf_type,
            ModuleList_GetModuleName (in_mod), in_port,
            ModuleList_GetModuleName (out_mod), out_port);
        goto failed;
    }

    /* search buffer located in ARM and add to buffer monitor */
    pModInInfo = AUDIO_RM_GetModuleInfo (in_mod);
    if (!pModInInfo)
    {
        cm_error ("unknown input module id %x", in_mod);
        goto failed;
    }
    if (pModInInfo->modType == ADEC_MOD_TYPE_EXT_BUF)
    {
        ext_mod = in_mod;
        ext_port = in_port;
    }
    else
    {
        ext_mod = out_mod;
        ext_port = out_port;
    }

    pModExtInfo = AUDIO_RM_GetModuleInfo (ext_mod);
    if (!pModExtInfo)
    {
        cm_error ("unknown ext module id %x", ext_mod);
        goto failed;
    }
    if (pModExtInfo->modType == ADEC_MOD_TYPE_EXT_BUF)
    {
        cm_info ("register %s:%x to buffer monitor, %s, buf %p\n",
            ModuleList_GetModuleName (ext_mod), ext_port, cfg->MemName, cfg->buf);
        BufMonitor_AddBuffer (ext_mod, ext_port, cfg->buf, cfg->MemName);
    }

    old_cfg = pModExtInfo->pBufMemCfg;
    WARN (old_cfg, "allocating %s on %s.%x while ext buffer(%s) already allocated on port %x\n",
        cfg->MemName, ModuleList_GetModuleName (ext_mod), ext_port,
        old_cfg->MemName, pModExtInfo->ext_port);

    pModExtInfo->ext_port = ext_port;
    pModExtInfo->pBufMemCfg = cfg;
    cfg->dev_info = dev_info;
    cm_info ("ext buffer allocated. name %s\n", cfg->MemName);

    if ((gbUseNewModule == FALSE) || (IS_OLD_MODULE (in_mod) && IS_OLD_MODULE (out_mod)))
    {
        // connect input module
        _CM_AllocBuf (NULL, in_mod, in_port, cfg->buffer_offset, cfg->MemSize, out_mod);
        // connect output module
        _CM_AllocBuf (NULL, out_mod, out_port, cfg->buffer_offset, cfg->MemSize, in_mod);
    }
    else
    {
        if (glue != ADEC_MODULE_NOT_DEF)
        {
            GlueCmdSetSharedBuffer shared_param = { };

            shared_param.shared_buf_offset = cfg->buffer_offset;
            shared_param.shared_buf_size = cfg->MemSize;
            shared_param.cowork_module_uid = cowork_uid;

            AUDIO_IMC_SendCmdParamSync (GLUE_CMD_SET_SHARED_BUFFER, glue, sizeof (shared_param),
                &shared_param);
        }
    }

    return cfg;

  failed:
    if ((gbUseNewModule == TRUE) && (IS_NEW_MODULE (in_mod) || IS_NEW_MODULE (out_mod)))
    {
        if (!_CM_IsExtBufType (in_mod))
            aud_cleanup_ext_buf (_gpRmModOwner, in_mod, in_port, AUD_PORT_INPUT);

        if (!_CM_IsExtBufType (out_mod))
            aud_cleanup_ext_buf (_gpRmModOwner, out_mod, MOD_OUT_PORT_ORDER (out_port),
                AUD_PORT_OUTPUT);
    }

    return NULL;
}

static int _CM_FreeExtBuffer (ADEC_MODULE_ID mod, unsigned int port)
{
    AUD_MOD_INFO_T *mod_info;
    LX_AUD_BUF_MEM_CFG_S_T *cfg;

    mod_info = AUDIO_RM_GetModuleInfoLocked (mod);
    if (!mod_info)
    {
        cm_error ("unknown module id %x", mod);
        return RET_INVALID_PARAMS;
    }

    cfg = mod_info->pBufMemCfg;
    if (cfg && mod_info->ext_port == port)
    {
        cm_info ("free ext buffer on %s:%x, name %s, buf %p\n",
            ModuleList_GetModuleName (mod), port, cfg->MemName, cfg->buf);

        if (mod_info->modType == ADEC_MOD_TYPE_EXT_BUF)
        {
            cm_info ("unregister from monitor\n");
            BufMonitor_RemoveBuffer (mod, port);
        }
        AUDIO_FreeBufferCfg (cfg);

        mod_info->pBufMemCfg = NULL;
    }

    mutex_unlock (&mod_info->lock);

    return 0;
}

/**
 * Find Head Module
 *
 * @param 	dev				[in] device
 * @return 	ADEC_MODULE_ID.
 * @see
 */
ADEC_MODULE_ID AUDIO_CM_FindHeadModule (AUD_DEV_INFO_T * pDevInfo)
{
    AUD_MOD_INFO_T *pModInfo = NULL;

    pModInfo = pDevInfo->pHeadMod;
    if (pModInfo == NULL)
    {
        cm_error ("pHeadMod of dev(%p) is NULL!!!\n", pDevInfo);
        return ADEC_MODULE_NOT_DEF;
    }

    cm_debug ("HeadModule[%s.%x] is found in %s\n", ModuleList_GetModuleName (pModInfo->mod),
        pModInfo->mod, pDevInfo->name);

    return pModInfo->mod;
}

/**
 * Find Tail Module
 *
 * @param 	dev				[in] device
 * @return 	ADEC_MODULE_ID.
 * @see
 */
ADEC_MODULE_ID AUDIO_CM_FindTailModule (AUD_DEV_INFO_T * pDevInfo)
{
    AUD_MOD_INFO_T *pModInfo = NULL;

    pModInfo = pDevInfo->pTailMod;
    if (pModInfo == NULL)
    {
        cm_debug ("pTailMod of dev(%s) is NULL!!!\n", pDevInfo->name);
        return ADEC_MODULE_NOT_DEF;
    }

    cm_debug ("TailModule[%s.%x] is found in %s\n", ModuleList_GetModuleName (pModInfo->mod),
        pModInfo->mod, pDevInfo->name);

    return pModInfo->mod;
}

SINT32 AUDIO_CM_Connect (ADEC_MODULE_ID _input_module, UINT32 _input_port,
    ADEC_MODULE_ID _output_module, UINT32 _output_port)
{
    CmCmdConnect connectModule;
    ADEC_MODULE_ID managerModule;

    managerModule = AUDIO_RM_GetManagerModule (_input_module);

    connectModule.input_module = _input_module;
    connectModule.input_port = _input_port;
    connectModule.output_module = _output_module;
    connectModule.output_port = _output_port;
    AUDIO_IMC_SendCmdParam (CM_CMD_CONNECT, managerModule, sizeof (CmCmdConnect), &connectModule);

    cm_debug ("man:%s, inmod:%s.%x(%x), outmod:%s.%x(%x)\n",
        ModuleList_GetModuleName (managerModule),
        ModuleList_GetModuleName (_input_module), _input_module, _input_port,
        ModuleList_GetModuleName (_output_module), _output_module, _output_port);

    return RET_OK;
}

SINT32 AUDIO_CM_Disconnect (ADEC_MODULE_ID _disconnect, UINT32 _port)
{
    CmCmdDisconnect disconnectParam;
    ADEC_MODULE_ID managerModule;

    managerModule = AUDIO_RM_GetManagerModule (_disconnect);

    disconnectParam.module = _disconnect;
    disconnectParam.port = _port;

    AUDIO_IMC_SendCmdParam (CM_CMD_DISCONNECT, managerModule, sizeof (CmCmdDisconnect),
        &disconnectParam);

    cm_debug ("man:%s, mod:%s.%x(%x)\n",
        ModuleList_GetModuleName (managerModule), ModuleList_GetModuleName (_disconnect),
        _disconnect, _port);

    return RET_OK;
}

/**
 * Connect Modules
 *
 * @param 	outMod	 	[in] output module
 * @param 	inMod 		[in] input module
 * @param 	opt		 	[in] buffer option to use
 * @return 	SINT32
 * @see
 */
SINT32 AUDIO_CM_ConnectModules (AUD_DEV_INFO_T * dev_info, ADEC_MODULE_ID outMod,
    ADEC_MODULE_ID inMod, AUD_BUFFER_TYPE_T bufType)
{
    SINT32 retVal = RET_OK;
    UINT32 inPort = 0, outPort = 0;
    AUD_MOD_INFO_T *pModInInfo = NULL;
    AUD_MOD_INFO_T *pModOutInfo = NULL;

    inPort = AUDIO_CM_GetPort (outMod, OUT_PORT, inMod);
    outPort = AUDIO_CM_GetPort (inMod, IN_PORT, outMod);

    if (inPort != RET_ERROR && outPort != RET_ERROR)
    {
        cm_info ("outMod[%s.%x(%x)] is already connected to inMod[%s.%x(%x)].\n",
            ModuleList_GetModuleName (outMod), outMod, outPort, ModuleList_GetModuleName (inMod),
            inMod, inPort);

        return RET_OK;
    }

    pModOutInfo = AUDIO_RM_GetModuleInfo (outMod);
    if (!pModOutInfo)
    {
        cm_error ("unknown output module id %x", outMod);
        return RET_INVALID_PARAMS;
    }

    if ((pModOutInfo->modType == ADEC_MOD_TYPE_DECODER) && (bufType == AUD_BUFFER_TYPE_IEC))
        outPort = MOD_OUT_PORT (1);
    else
        outPort = MOD_OUT_PORT (0);

    retVal = _CM_AllocPort (pModOutInfo, outPort);
    if (retVal == RET_ERROR)
    {
        cm_error ("_CM_AllocPort(%x) failed(%d)!!!\n", outPort, retVal);
        return RET_ERROR;
    }
    outPort = retVal;

    pModInInfo = AUDIO_RM_GetModuleInfo (inMod);
    if (!pModInInfo)
    {
        cm_error ("unknown input module id %x", inMod);
        return RET_INVALID_PARAMS;
    }

    if (pModInInfo->numInPort == 0)
    {
        cm_error ("inMod(%x) has no port!!!\n", inMod);
        return RET_ERROR;
    }

    inPort = _CM_AllocPort (pModInInfo, IN_PORT);
    if (inPort == RET_ERROR)
    {
        cm_error ("_CM_AllocPort(%x) failed!!!\n", inMod);
        return RET_ERROR;
    }

    // connect modules
    if ((IS_NEW_MODULE (outMod) && IS_NEW_MODULE (inMod)) ||
        (IS_NEW_MODULE (outMod) && !_CM_IsExtBufType (inMod)) ||
        (IS_NEW_MODULE (inMod) && !_CM_IsExtBufType (outMod)))
        aud_inst_connect (_gpRmModOwner, outMod, MOD_OUT_PORT_ORDER (outPort), inMod, inPort,
            FALSE);
    else
    {
        if (_CM_IsSameCoreType (inMod, outMod))
        {
            retVal = AUDIO_CM_Connect (inMod, inPort, outMod, outPort);
            if (retVal != 0)
            {
                cm_error ("AUDIO_CM_Connect(in:%x.0x%x out:%x.0x%x) failed(%d)!!!\n", inMod,
                    inPort, outMod, outPort, retVal);
                return RET_ERROR;
            }
        }
        else
        {
            if (bufType == AUD_BUFFER_TYPE_NONE)
            {
                bufType = AUD_BUFFER_TYPE_CAPB;
                if ((outMod == gModPcmRen) || (inMod == gModPcmRen))
                    bufType = AUD_BUFFER_TYPE_PRB;
            }

            _CM_ConnectCores (dev_info, bufType, inMod, inPort, outMod, outPort);
        }
    }

    // Update Module Info
    pModInInfo->inPort[inPort].mod = outMod;
    pModInInfo->countInConnection++;
    pModOutInfo->outPort[(outPort & 0x1F)].mod = inMod;
    pModOutInfo->countOutConnection++;

    cm_debug ("outMod[%s.%x(%x)] is connected to inMod[%s.%x(%x)].\n",
        ModuleList_GetModuleName (outMod), outMod, outPort, ModuleList_GetModuleName (inMod), inMod,
        inPort);

    return RET_OK;
}

/**
 * Disconnect Modules
 *
 * @param 	outMod	 	[in] output module
 * @param 	inMod 		[in] input module
 * @param 	opt		 	[in] buffer option to use
 * @return 	SINT32
 * @see
 */
SINT32 AUDIO_CM_DisconnectModules (ADEC_MODULE_ID outMod, ADEC_MODULE_ID inMod)
{
    SINT32 retVal = RET_OK;
    SINT32 inPort = 0, outPort = 0;
    AUD_MOD_INFO_T *pModInInfo = NULL;
    AUD_MOD_INFO_T *pModOutInfo = NULL;

    pModInInfo = AUDIO_RM_GetModuleInfo (inMod);
    if (!pModInInfo)
    {
        cm_error ("unknown input module id %x", inMod);
        return RET_INVALID_PARAMS;
    }

    pModOutInfo = AUDIO_RM_GetModuleInfo (outMod);
    if (!pModOutInfo)
    {
        cm_error ("unknown output module id %x", outMod);
        return RET_INVALID_PARAMS;
    }

    // Get Connecting Port
    inPort = AUDIO_CM_GetPort (inMod, IN_PORT, outMod);
    if (inPort >= 0)
    {
        if ((IS_NEW_MODULE (outMod) && IS_NEW_MODULE (inMod)) ||
            (IS_NEW_MODULE (outMod) && !_CM_IsExtBufType (inMod)) ||
            (IS_NEW_MODULE (inMod) && !_CM_IsExtBufType (outMod)))
            aud_inst_disconnect_input (_gpRmModOwner, inMod, inPort);
        else
        {
            if (!_CM_IsSameCoreType (inMod, outMod))
            {
                if ((gbUseNewModule == FALSE) || (IS_OLD_MODULE (inMod) && IS_OLD_MODULE (outMod)))
                    _CM_DeallocBuf (NULL, inMod, inPort);
                else
                {
                    if (!_CM_IsExtBufType (inMod))
                        aud_cleanup_ext_buf (_gpRmModOwner, inMod, inPort, AUD_PORT_INPUT);
                }
            }
            else
                AUDIO_CM_Disconnect (inMod, inPort);
        }
    }

    outPort = AUDIO_CM_GetPort (outMod, OUT_PORT, inMod);
    if (outPort >= 0)
    {
        // Get Discconnecting output Port
        if ((IS_NEW_MODULE (outMod) && IS_NEW_MODULE (inMod)) ||
            (IS_NEW_MODULE (outMod) && !_CM_IsExtBufType (inMod)) ||
            (IS_NEW_MODULE (inMod) && !_CM_IsExtBufType (outMod)))
        {
            //aud_inst_disconnect_output (_gpRmModOwner, outMod, MOD_OUT_PORT_ORDER (outPort));
            //if disconnecting the output port of the mixer,
            //all modules connected to the port arc disconnected.
        }
        else
        {
            if (!_CM_IsSameCoreType (inMod, outMod))
            {
                if ((gbUseNewModule == FALSE) || (IS_OLD_MODULE (inMod) && IS_OLD_MODULE (outMod)))
                    _CM_DeallocBuf (NULL, outMod, outPort);
                else
                {
                    if (!_CM_IsExtBufType (outMod))
                        aud_cleanup_ext_buf (_gpRmModOwner, outMod, MOD_OUT_PORT_ORDER (outPort),
                            AUD_PORT_OUTPUT);
                }
            }
        }
    }

    if (inPort >= 0)
    {
        _CM_FreeExtBuffer (inMod, inPort);
        _CM_FreePort (pModInInfo, inPort);
    }
    if (outPort >= 0)
    {
        _CM_FreeExtBuffer (outMod, outPort);
        _CM_FreePort (pModOutInfo, outPort);
    }

    cm_debug ("outMod[%s.%x(%x)] is disconnected to inMod[%s.%x(%x)].\n",
        ModuleList_GetModuleName (outMod), outMod, outPort, ModuleList_GetModuleName (inMod), inMod,
        inPort);

    return retVal;
}

/**
 * Insert Module Last
 *
 * @param 	dev		 	[in] device
 * @param 	mod 		[in] module to insert
 * @param 	opt		 	[in] buffer option to use
 * @return 	SINT32
 * @see
 */
SINT32 AUDIO_CM_InsertModuleLast (AUD_DEV_INFO_T * pDevInfo, ADEC_MODULE_ID mod,
    AUD_BUFFER_TYPE_T bufType)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID outMod;

    retVal = AUDIO_RM_AddModule (pDevInfo, mod);
    if (retVal != 0)
    {
        cm_error ("AUDIO_RM_AddModule(%x) failed(%d)!!!\n", mod, retVal);
        return RET_ERROR;
    }

    outMod = AUDIO_CM_FindTailModule (pDevInfo);
    if (outMod != ADEC_MODULE_NOT_DEF)
    {
        retVal = AUDIO_CM_ConnectModules (pDevInfo, outMod, mod, bufType);
        if (retVal != 0)
        {
            cm_error ("AUDIO_CM_ConnectModules(%s(%x) -> %s(%x)) failed(%d)!!!\n",
                ModuleList_GetModuleName (outMod), outMod,
                ModuleList_GetModuleName (mod), mod, retVal);
            return RET_ERROR;
        }
    }

    pDevInfo->pTailMod = AUDIO_RM_GetModuleInfo (mod);
    if (pDevInfo->pTailMod != NULL)
    {
        if (pDevInfo->pHeadMod == NULL)
        {
            pDevInfo->pHeadMod = pDevInfo->pTailMod;
            pDevInfo->pHeadMod->dev = pDevInfo->dev;
        }
        pDevInfo->pTailMod->dev = pDevInfo->dev;
    }

    cm_info ("%s.%x is inserted to %s.\n", ModuleList_GetModuleName (mod), mod, pDevInfo->name);

    return retVal;
}

/**
 * Insert Module First
 *
 * @param 	dev		 	[in] device
 * @param 	mod 		[in] module to insert
 * @param 	opt		 	[in] buffer option to use
 * @return 	SINT32
 * @see
 */
SINT32 AUDIO_CM_InsertModuleFirst (AUD_DEV_INFO_T * pDevInfo, ADEC_MODULE_ID mod,
    AUD_BUFFER_TYPE_T bufType)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID inMod;

    inMod = AUDIO_CM_FindHeadModule (pDevInfo);
    if (inMod != ADEC_MODULE_NOT_DEF)
    {
        retVal = AUDIO_CM_ConnectModules (pDevInfo, mod, inMod, bufType);
        if (retVal != 0)
        {
            cm_error ("AUDIO_CM_ConnectModules(%x.%x) failed(%d)!!!\n", mod, inMod, retVal);
            return RET_ERROR;
        }
    }

    retVal = AUDIO_RM_AddModule (pDevInfo, mod);
    if (retVal != 0)
    {
        cm_error ("AUDIO_RM_AddModule(%x) failed(%d)!!!\n", mod, retVal);
        return RET_ERROR;
    }

    pDevInfo->pHeadMod = AUDIO_RM_GetModuleInfo (mod);
    if (pDevInfo->pHeadMod != NULL)
    {
        if (pDevInfo->pTailMod == NULL)
        {
            pDevInfo->pTailMod = pDevInfo->pHeadMod;
        }
        pDevInfo->pTailMod->dev = pDevInfo->dev;
    }

    cm_debug ("%s.%x is inserted to first of %s.\n", ModuleList_GetModuleName (mod), mod,
        pDevInfo->name);

    return retVal;
}

/**
 * Connect devices
 *
 * @param 	outDev	 	[in] output device
 * @param 	inDev 		[in] input device
 * @param 	opt		 	[in] buffer option to use
 * @return 	SINT32
 * @see
 */
SINT32 AUDIO_CM_ConnectDevices (AUD_DEV_INFO_T * out_dev, AUD_DEV_INFO_T * in_dev,
    AUD_BUFFER_TYPE_T bufType)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID outMod, inMod;

    if (bufType >= AUD_BUFFER_TYPE_MAX)
    {
        cm_error ("bufType[%d] is invalid.\n", bufType);
        return RET_INVALID_PARAMS;
    }

    outMod = AUDIO_CM_FindTailModule (out_dev);
    inMod = AUDIO_CM_FindHeadModule (in_dev);

    retVal = AUDIO_CM_ConnectModules (in_dev, outMod, inMod, bufType);
    if (retVal != 0)
    {
        cm_error ("AUDIO_CM_ConnectModules(%d) failed!!!\n", retVal);
        return RET_ERROR;
    }

    cm_debug ("outDev[%s] is connected to inDev[%s].\n", out_dev->name, in_dev->name);

    return retVal;
}

/**
 * Disconnect devices
 *
 * @param 	outDev	 	[in] output device
 * @param 	inDev 		[in] input device
 * @param 	opt		 	[in] buffer option to use
 * @return 	SINT32
 * @see
 */
SINT32 AUDIO_CM_DisconnectDevices (AUD_DEV_INFO_T * out_dev, AUD_DEV_INFO_T * in_dev)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID outMod, inMod;

    outMod = AUDIO_CM_FindTailModule (out_dev);
    inMod = AUDIO_CM_FindHeadModule (in_dev);

    retVal = AUDIO_CM_DisconnectModules (outMod, inMod);
    if (retVal != 0)
    {
        cm_error ("It is failed to disconnect outDev[%s] to inDev[%s].\n", out_dev->name,
            in_dev->name);
        return RET_ERROR;
    }

    cm_debug ("outDev[%s] is disconnected to inDev[%s].\n", out_dev->name, in_dev->name);

    return retVal;
}

/**
 * Connect Output Module to input port of input Module.
 *
 * @param 	outMod	 	[in] output module
 * @param 	inMod 		[in] input module
 * @param 	inPort 		[in] input module;s port
 * @return 	SINT32
 * @see
 */
SINT32 AUDIO_CM_ConnectModuleInPort (ADEC_MODULE_ID outMod, ADEC_MODULE_ID inMod, SINT32 inPort)
{
    SINT32 retVal = RET_OK;
    UINT32 outPort = MOD_OUT_PORT (0);
    AUD_MOD_INFO_T *pModInInfo = NULL;
    AUD_MOD_INFO_T *pModOutInfo = NULL;

    if (!_CM_IsSameCoreType (inMod, outMod))
    {
        cm_error ("outCoreType !!!\n");
        return RET_ERROR;
    }

    // allocate output port
    pModOutInfo = AUDIO_RM_GetModuleInfo (outMod);
    if (!pModOutInfo)
    {
        cm_error ("unknown output module id %x", outMod);
        return RET_INVALID_PARAMS;
    }

    outPort = _CM_AllocPort (pModOutInfo, outPort);
    if (outPort == RET_ERROR)
    {
        cm_error ("_CM_AllocPort(%x) failed!!!\n", outPort);
        return RET_ERROR;
    }

    // allocate input port
    pModInInfo = AUDIO_RM_GetModuleInfo (inMod);
    if (!pModInInfo)
    {
        cm_error ("unknown input module id %x", inMod);
        return RET_INVALID_PARAMS;
    }

    if (pModInInfo->numInPort < inPort)
    {
        cm_error ("inPort(%d) is greater than num_in(%d)!!!\n", inPort, pModInInfo->numInPort);
        return RET_ERROR;
    }

    // check whether inMod and outMod is already connected.
    if (pModInInfo->inPort[inPort].mod == outMod)
    {
        cm_info ("AUDIO_Connect(in:%x.0x%x out:%x) is already connected.!!!\n", inMod, inPort,
            outMod);
        return RET_OK;
    }

    retVal = _CM_AllocPort (pModInInfo, inPort);
    if ((retVal == RET_ERROR) || (retVal != inPort))
    {
        cm_error ("_CM_AllocPort(%x, %x) failed(%d)!!!\n", inMod, inPort, retVal);
        return RET_ERROR;
    }

    // connect modules
    if ((IS_NEW_MODULE (outMod) && IS_NEW_MODULE (inMod)) ||
        (IS_NEW_MODULE (outMod) && !_CM_IsExtBufType (inMod)) ||
        (IS_NEW_MODULE (inMod) && !_CM_IsExtBufType (outMod)))
        aud_inst_connect (_gpRmModOwner, outMod, MOD_OUT_PORT_ORDER (outPort), inMod, inPort,
            FALSE);
    else
    {
        retVal = AUDIO_CM_Connect (inMod, inPort, outMod, outPort);
        if (retVal != 0)
        {
            cm_error ("AUDIO_Connect(in:%x.0x%x out:%x.0x%x) is failed(%d)!!!\n", inMod, inPort,
                outMod, outPort, retVal);
            return RET_ERROR;
        }
    }

    // Update Module Info
    pModInInfo->inPort[inPort].mod = outMod;
    pModInInfo->countInConnection++;
    pModOutInfo->outPort[(outPort & 0x1F)].mod = inMod;
    pModOutInfo->countOutConnection++;

    cm_debug ("outMod[%s.%x(%x)] is connected to inMod[%s.%x(%x)].\n",
        ModuleList_GetModuleName (outMod), outMod, outPort, ModuleList_GetModuleName (inMod), inMod,
        inPort);

    return retVal;
}

/**
 * Connect output port of output Module to input port of input module.
 *
 * @param 	outMod	 	[in] output module
 * @param 	outPort 	[in] output module's output port
 * @param 	inMod 		[in] input module
 * @param 	inPort 		[in] input module's input port
 * @return 	SINT32
 * @see
 */
SINT32 AUDIO_CM_ConnectModulePort (AUD_DEV_INFO_T * dev_info, ADEC_MODULE_ID outMod, SINT32 outPort,
    ADEC_MODULE_ID inMod, SINT32 inPort)
{
    SINT32 retVal = RET_OK;
    AUD_MOD_INFO_T *pModInInfo = NULL;
    AUD_MOD_INFO_T *pModOutInfo = NULL;

    // allocate output port
    pModOutInfo = AUDIO_RM_GetModuleInfo (outMod);
    if (!pModOutInfo)
    {
        cm_error ("unknown output module id %x", outMod);
        return RET_INVALID_PARAMS;
    }

    if (pModOutInfo->numOutPort <= MOD_OUT_PORT_ORDER (outPort))
    {
        cm_error ("outPort(%x) is greater than num_out(%x)!!!\n",
            MOD_OUT_PORT_ORDER (outPort), pModOutInfo->numOutPort);
        return RET_ERROR;
    }

    // check whether inMod and outMod is already connected.
    if (pModOutInfo->outPort[(outPort & 0x1F)].mod == inMod)
    {
        cm_info ("AUDIO_Connect(out:%x.0x%x in:%d) is already connected.!!!\n", outMod,
            outPort, inMod);
        return RET_OK;
    }

    retVal = _CM_AllocPort (pModOutInfo, outPort);
    if (retVal == RET_ERROR)
    {
        cm_error ("_CM_AllocPort(0x%x, %x) failed(%d)!!!\n", outMod, outPort, retVal);
        return RET_ERROR;
    }
    outPort = retVal;

    // allocate input port
    pModInInfo = AUDIO_RM_GetModuleInfo (inMod);
    if (!pModInInfo)
    {
        cm_error ("unknown input module id %x", inMod);
        return RET_INVALID_PARAMS;
    }

    if (pModInInfo->numInPort < inPort)
    {
        cm_error ("inPort(%x) is greater than num_in(%x)!!!\n", inPort, pModInInfo->numInPort);
        return RET_ERROR;
    }

    // check whether inMod and outMod is already connected.
    if (pModInInfo->inPort[inPort].mod == outMod)
    {
        cm_info ("AUDIO_Connect(in:%x.0x%x out:%x) is already connected.!!!\n", inMod, inPort,
            outMod);
        return RET_OK;
    }

    retVal = _CM_AllocPort (pModInInfo, inPort);
    if ((retVal == RET_ERROR) || (retVal != inPort))
    {
        cm_error ("_CM_AllocPort(%x, %x) failed(%d)!!!\n", inMod, inPort, retVal);
        return RET_ERROR;
    }

    // connect modules
    if ((IS_NEW_MODULE (outMod) && IS_NEW_MODULE (inMod)) ||
        (IS_NEW_MODULE (outMod) && !_CM_IsExtBufType (inMod)) ||
        (IS_NEW_MODULE (inMod) && !_CM_IsExtBufType (outMod)))
        aud_inst_connect (_gpRmModOwner, outMod, MOD_OUT_PORT_ORDER (outPort), inMod, inPort,
            FALSE);
    else
    {
        if (_CM_IsSameCoreType (inMod, outMod))
        {
            retVal = AUDIO_CM_Connect (inMod, inPort, outMod, outPort);
            if (retVal != 0)
            {
                cm_error ("AUDIO_Connect(in:%x.0x%x out:%x.0x%x) is failed(%d)!!!\n", inMod,
                    inPort, outMod, outPort, retVal);
                return RET_ERROR;
            }
        }
        else
        {
            AUD_BUFFER_TYPE_T bufType = AUD_BUFFER_TYPE_CAPB;

            if ((outMod == gModPcmRen) || (inMod == gModPcmRen))
                bufType = AUD_BUFFER_TYPE_PRB;

            _CM_ConnectCores (dev_info, bufType, inMod, inPort, outMod, outPort);
        }
    }

    // Update Module Info
    pModInInfo->inPort[inPort].mod = outMod;
    pModInInfo->countInConnection++;
    pModOutInfo->outPort[(outPort & 0x1F)].mod = inMod;
    pModOutInfo->countOutConnection++;

    cm_debug ("outMod[%s.%x(%x)] is connected to inMod[%s.%x(%x)].\n",
        ModuleList_GetModuleName (outMod), outMod, outPort, ModuleList_GetModuleName (inMod), inMod,
        inPort);

    return retVal;
}

SINT32 AUDIO_CM_ConnectModulePortBufType (AUD_DEV_INFO_T * dev_info, ADEC_MODULE_ID outMod,
    SINT32 outPort, ADEC_MODULE_ID inMod, SINT32 inPort, AUD_BUFFER_TYPE_T bufType)
{
    SINT32 retVal = RET_OK;
    AUD_MOD_INFO_T *pModInInfo = NULL;
    AUD_MOD_INFO_T *pModOutInfo = NULL;

    // allocate output port
    pModOutInfo = AUDIO_RM_GetModuleInfo (outMod);
    if (!pModOutInfo)
    {
        cm_error ("unknown output module id %x", outMod);
        return RET_INVALID_PARAMS;
    }

    if (pModOutInfo->numOutPort <= MOD_OUT_PORT_ORDER (outPort))
    {
        cm_error ("outPort(%x) is greater than num_out(%x)!!!\n",
            MOD_OUT_PORT_ORDER (outPort), pModOutInfo->numOutPort);
        return RET_ERROR;
    }

    // check whether inMod and outMod is already connected.
    if (pModOutInfo->outPort[(outPort & 0x1F)].mod == inMod)
    {
        cm_info ("AUDIO_Connect(out:%x.0x%x in:%d) is already connected.!!!\n", outMod,
            outPort, inMod);
        return RET_OK;
    }

    retVal = _CM_AllocPort (pModOutInfo, outPort);
    if (retVal == RET_ERROR)
    {
        cm_error ("_CM_AllocPort(0x%x, %x) failed(%d)!!!\n", outMod, outPort, retVal);
        return RET_ERROR;
    }
    outPort = retVal;

    // allocate input port
    pModInInfo = AUDIO_RM_GetModuleInfo (inMod);
    if (!pModInInfo)
    {
        cm_error ("unknown input module id %x", inMod);
        return RET_INVALID_PARAMS;
    }

    if (pModInInfo->numInPort < inPort)
    {
        cm_error ("inPort(%x) is greater than num_in(%x)!!!\n", inPort, pModInInfo->numInPort);
        return RET_ERROR;
    }

    // check whether inMod and outMod is already connected.
    if (pModInInfo->inPort[inPort].mod == outMod)
    {
        cm_info ("AUDIO_Connect(in:%x.0x%x out:%x) is already connected.!!!\n", inMod, inPort,
            outMod);
        return RET_OK;
    }

    retVal = _CM_AllocPort (pModInInfo, inPort);
    if ((retVal == RET_ERROR) || (retVal != inPort))
    {
        cm_error ("_CM_AllocPort(%x, %x) failed(%d)!!!\n", inMod, inPort, retVal);
        return RET_ERROR;
    }

    // connect modules
    if ((IS_NEW_MODULE (outMod) && IS_NEW_MODULE (inMod)) ||
        (IS_NEW_MODULE (outMod) && !_CM_IsExtBufType (inMod)) ||
        (IS_NEW_MODULE (inMod) && !_CM_IsExtBufType (outMod)))
        aud_inst_connect (_gpRmModOwner, outMod, MOD_OUT_PORT_ORDER (outPort), inMod, inPort,
            FALSE);
    else
    {
        if (_CM_IsSameCoreType (inMod, outMod))
        {
            retVal = AUDIO_CM_Connect (inMod, inPort, outMod, outPort);
            if (retVal != 0)
            {
                cm_error ("AUDIO_Connect(in:%x.0x%x out:%x.0x%x) is failed(%d)!!!\n", inMod,
                    inPort, outMod, outPort, retVal);
                return RET_ERROR;
            }
        }
        else
        {
            _CM_ConnectCores (dev_info, bufType, inMod, inPort, outMod, outPort);
        }
    }

    // Update Module Info
    pModInInfo->inPort[inPort].mod = outMod;
    pModInInfo->countInConnection++;
    pModOutInfo->outPort[(outPort & 0x1F)].mod = inMod;
    pModOutInfo->countOutConnection++;

    cm_debug ("outMod[%s.%x(%x)] is connected to inMod[%s.%x(%x)].\n",
        ModuleList_GetModuleName (outMod), outMod, outPort, ModuleList_GetModuleName (inMod), inMod,
        inPort);

    return retVal;
}

/**
 * Force Connect output port of output Module to input port of input module.
 *
 * @param 	outMod	 	[in] output module
 * @param 	outPort 	[in] output module's output port
 * @param 	inMod 		[in] input module
 * @param 	inPort 		[in] input module's input port
 * @return 	SINT32
 * @see
 */
SINT32 AUDIO_CM_ForceConnectModulePort (AUD_DEV_INFO_T * dev_info, ADEC_MODULE_ID outMod,
    SINT32 outPort, ADEC_MODULE_ID inMod, SINT32 inPort)
{
    SINT32 retVal = RET_OK;
    AUD_MOD_INFO_T *pModInInfo = NULL;
    AUD_MOD_INFO_T *pModOutInfo = NULL;

    // allocate output port
    pModOutInfo = AUDIO_RM_GetModuleInfo (outMod);
    if (!pModOutInfo)
    {
        cm_error ("unknown output module id %x", outMod);
        return RET_INVALID_PARAMS;
    }

    if (pModOutInfo->numOutPort < MOD_OUT_PORT_ORDER (outPort))
    {
        cm_error ("outPort(%x) is greater than num_out(%x)!!!\n",
            MOD_OUT_PORT_ORDER (outPort), pModOutInfo->numOutPort);
        return RET_ERROR;
    }

    retVal = _CM_AllocPort (pModOutInfo, outPort);
    if (retVal == RET_ERROR)
    {
        cm_error ("_CM_AllocPort(%x, %d) failed(%d)!!!\n", outMod, outPort, retVal);
        return RET_ERROR;
    }

    outPort = retVal;

    // allocate input port
    pModInInfo = AUDIO_RM_GetModuleInfo (inMod);
    if (!pModInInfo)
    {
        cm_error ("unknown input module id %x", inMod);
        return RET_INVALID_PARAMS;
    }

    if (pModInInfo->numInPort < inPort)
    {
        cm_error ("inPort(%x) is greater than num_in(%x)!!!\n", inPort, pModInInfo->numInPort);
        return RET_ERROR;
    }

    retVal = _CM_AllocPort (pModInInfo, inPort);
    if (retVal == RET_ERROR)
    {
        cm_error ("_CM_AllocPort(%x, %x) failed(%d)!!!\n", inMod, inPort, retVal);
        return RET_ERROR;
    }

    inPort = retVal;

    // connect modules
    if ((IS_NEW_MODULE (outMod) && IS_NEW_MODULE (inMod)) ||
        (IS_NEW_MODULE (outMod) && !_CM_IsExtBufType (inMod)) ||
        (IS_NEW_MODULE (inMod) && !_CM_IsExtBufType (outMod)))
        aud_inst_connect (_gpRmModOwner, outMod, MOD_OUT_PORT_ORDER (outPort), inMod, inPort,
            FALSE);
    else
    {
        if (_CM_IsSameCoreType (inMod, outMod))
        {
            retVal = AUDIO_CM_Connect (inMod, inPort, outMod, outPort);
            if (retVal != 0)
            {
                cm_error ("AUDIO_Connect(in:%x.0x%x out:%x.0x%x) is failed(%d)!!!\n", inMod,
                    inPort, outMod, outPort, retVal);
                return RET_ERROR;
            }
        }
        else
        {
            AUD_BUFFER_TYPE_T bufType = AUD_BUFFER_TYPE_CAPB;

            if ((outMod == gModPcmRen) || (inMod == gModPcmRen))
                bufType = AUD_BUFFER_TYPE_PRB;

            _CM_ConnectCores (dev_info, bufType, inMod, inPort, outMod, outPort);
        }
    }

    // Update Module Info
    pModInInfo->inPort[inPort].mod = outMod;
    pModInInfo->countInConnection++;
    pModOutInfo->outPort[(outPort & 0x1F)].mod = inMod;
    pModOutInfo->countOutConnection++;

    cm_debug ("outMod[%s.%x(%x)] is connected to inMod[%s.%x(%x)].\n",
        ModuleList_GetModuleName (outMod), outMod, outPort, ModuleList_GetModuleName (inMod), inMod,
        inPort);

    return retVal;
}

/**
 * Disconnect All Modules
 *
 * @param 	dev	 		[in] device
 * @return 	SINT32
 * @see
 */
SINT32 AUDIO_CM_DisconnectAllModules (AUD_DEV_INFO_T * pDevInfo)
{
    SINT32 i, j;
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID outMod;
    ADEC_MODULE_ID inMod;
    AUD_MOD_INFO_T *pModInfo = NULL;
    AUD_MOD_INFO_T *pInModInfo = NULL;
    AUD_MOD_INFO_T *pOutModInfo = NULL;

    for (i = pDevInfo->numMod - 1; i >= 0; i--)
    {
        pModInfo = pDevInfo->pModInfo[i];
        if (pModInfo == NULL)
            continue;

        // SOURCE Module은 Device Driver에서 직접 Disconnection함.
        if (pModInfo->modType != ADEC_MOD_TYPE_SOURCE)
        {
            for (j = 0; j < MAX_IN_PORT; j++)
            {
                outMod = pModInfo->inPort[j].mod;
                if (outMod == ADEC_MODULE_NOT_DEF)
                    continue;

                pOutModInfo = AUDIO_RM_GetModuleInfo (outMod);
                if (pOutModInfo == NULL)
                    continue;

                retVal = AUDIO_CM_DisconnectModules (pOutModInfo->mod, pModInfo->mod);
                if (retVal != 0)
                {
                    cm_error ("AUDIO_CM_DisconnectModules(%x) failed(%d)!!!\n", pOutModInfo->mod,
                        retVal);
                    //return RET_ERROR;
                }
            }

            // if use AUDIO_DisconnectIndexOutput, use if-clause.
            // if inputctrl, disconnect in AUDIO_DisconnectIndexOutput.
            //if(pModInfo->modType != ADEC_MOD_TYPE_INPUTCTRL)
            {
                for (j = 0; j < MAX_OUT_PORT_CONNECT; j++)
                {
                    inMod = pModInfo->outPort[j].mod;
                    if (inMod == ADEC_MODULE_NOT_DEF)
                        continue;

                    pInModInfo = AUDIO_RM_GetModuleInfo (inMod);
                    if (pInModInfo == NULL)
                        continue;

                    retVal = AUDIO_CM_DisconnectModules (pModInfo->mod, pInModInfo->mod);
                    if (retVal != 0)
                    {
                        cm_error ("AUDIO_CM_DisconnectModules(%x) failed(%d)!!!\n",
                            pInModInfo->mod, retVal);
                        //return RET_ERROR;
                    }
                }
            }
        }
    }

    pDevInfo->pHeadMod = NULL;
    pDevInfo->pTailMod = NULL;

    cm_debug ("AllModules are disconnected in %s.\n", pDevInfo->name);

    return RET_OK;
}

/**
 * Disconnect Input Modules
 *
 * @param 	outMod	 	[in] output module
 * @param 	inMod 		[in] input module
 * @param 	opt		 	[in] buffer option to use
 * @return 	SINT32
 * @see
 */
SINT32 AUDIO_CM_DisconnectInputModules (ADEC_MODULE_ID mod)
{
    SINT32 retVal = RET_OK;
    SINT32 inPort = 0, outPort = 0;
    AUD_MOD_INFO_T *pModInfo = NULL;
    ADEC_MODULE_ID inputMod = ADEC_MODULE_NOT_DEF;

    pModInfo = AUDIO_RM_GetModuleInfo (mod);
    if (!pModInfo)
    {
        cm_error ("unknown module id %x", mod);
        return RET_INVALID_PARAMS;
    }

    // Get Discconnecting input Port
    for (inPort = 0; inPort < MAX_IN_PORT; inPort++)
    {
        inputMod = pModInfo->inPort[inPort].mod;
        if (inputMod != ADEC_MODULE_NOT_DEF)
        {
            if (_CM_IsSameCoreType (inputMod, mod))
                AUDIO_CM_Disconnect (mod, inPort);
            else
                _CM_DeallocBuf (NULL, mod, inPort);


            _CM_FreeExtBuffer (mod, inPort);
            _CM_FreePort (pModInfo, inPort);

            cm_debug ("inputMod[%s.%x(%x)] is disconnected from Mod[%s.%x(%x)].\n",
                ModuleList_GetModuleName (inputMod), inputMod, outPort,
                ModuleList_GetModuleName (mod), mod, inPort);
        }
    }

    return retVal;
}
