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



/** @file
 *
 * adec functions through IMC.
 * Communicate adec firmware through IMC instead registers.
 *
 * author     wonchang.shin (wonchang.shinu@lge.com)
 * version    1.0
 * date       2010.06.19
 *
 * @addtogroup lg1152_adec
 * @{
 */

#include <linux/delay.h>
#include <linux/workqueue.h>
#include <linux/spinlock.h>
#include <linux/mutex.h>

#include "audio_drv.h"
#include "audio_drv_hal.h"
#include "audio_buffer.h"

#include "audio_cfg.h"
#include "imc/adec_imc.h"
#include "imc/cmd/module_cmd_buffer.h"
#include "ipc/adec_ipc.h"
#include "ipc/adec_ipc_dbg.h"
#include "common/adec_debug_index.h"
#include "audio_imc_func.h"
#include "audio_drv_manager.h"
#include "buffer/adec_buf_monitor.h"
#include "buffer/adec_inter_buf_reader.h"
#include "buffer/adec_inter_buf_writer.h"

#include "log.h"

logm_define (aud_buf_man, log_level_noti);
#define trace(fmt,args...)	logm_trace(aud_buf_man,fmt,##args)
#define debug(fmt,args...)	logm_debug(aud_buf_man,fmt,##args)
#define info(fmt,args...)	logm_info(aud_buf_man,fmt,##args)
#define noti(fmt,args...)	logm_noti(aud_buf_man,fmt,##args)
#define error(fmt,args...)	logm_error(aud_buf_man,fmt,##args)


// This is external trigger function for buffer event
static void (*_gTriggerBufferFunc) (int);

void AUDIO_BufferTriggerExtBuf (unsigned int mod_id, BmCmdProcessEvtRemote * param)
{
    AUD_MOD_INFO_T *info;
    LX_AUD_BUF_MEM_CFG_S_T *buf_cfg;
    const char *mod_name;

    info = AUDIO_RM_GetModuleInfoLocked (mod_id);
    if (!info)
    {
        error ("unknown module id %d\n", mod_id);
        return;
    }

    mod_name = ModuleList_GetModuleName (mod_id);

    buf_cfg = info->pBufMemCfg;
    if (!buf_cfg)
    {
        error ("no buffer config for %s\n", mod_name);
        goto done;
    }

    if (param->super.evt_type == BM_EVT_WRITE)
        InterBufReader_UpdateStatus (buf_cfg->buf, &param->status);
    else
        InterBufWriter_UpdateStatus (buf_cfg->buf, &param->status);

    debug ("wakeup %s, connected at %s\n", buf_cfg->MemName, mod_name);
    AUDIO_BufferCfgTrigger (buf_cfg);

  done:
    mutex_unlock (&info->lock);
}

void AUDIO_BufferEvtTrigger (unsigned int _mod_id)
{
    AUD_MOD_INFO_T *pModInfo;

    pModInfo = AUDIO_RM_GetModuleInfo (_mod_id);
    if (!pModInfo)
    {
        error ("unknown module id %x\n", _mod_id);
        return;
    }

    if (_gTriggerBufferFunc)
        _gTriggerBufferFunc (_mod_id);
}

SINT32 AUDIO_InitBufferManager (void)
{
    BufMonitor_Init ();

    return RET_OK;
}

SINT32 AUDIO_FinalizeBufferManager (void)
{
    BufMonitor_Finalize ();

    return RET_OK;
}

SINT32 AUDIO_RegisterTriggerFunc (void (*func) (int))
{
    _gTriggerBufferFunc = func;

    return RET_OK;
}

EXPORT_SYMBOL (AUDIO_RegisterTriggerFunc);
