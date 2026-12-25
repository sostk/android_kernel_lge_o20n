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
 */

#include <linux/delay.h>
#include <linux/workqueue.h>
#include <linux/spinlock.h>
#include <linux/mutex.h>

#include "hma_alloc.h"
#include "audio_drv.h"
#include "audio_drv_hal.h"

#include "imc/cmd/module_cmd_manager.h"
#include "imc/cmd/module_cmd_buffer.h"

#include "audio_cfg.h"
#include "imc/adec_imc.h"
#include "ipc/adec_ipc.h"
#include "ipc/adec_ipc_dbg.h"
#include "common/adec_debug_index.h"
#include "audio_imc_func.h"
#include "audio_drv_manager.h"
#include "audio_buffer_manager.h"
#include "module_list.h"
#include "user_imc.h"
#include "imc/aimc_internal.h"
#include "logmsg.h"

#include "ipc_regs.h"
#include "wov_reg.h"

#include "log.h"

logm_define (aud_imc, log_level_noti);
#define trace(fmt,args...)	logm_trace(aud_imc,fmt,##args)
#define debug(fmt,args...)	logm_debug(aud_imc,fmt,##args)
#define info(fmt,args...)	logm_info(aud_imc,fmt,##args)
#define noti(fmt,args...)	logm_noti(aud_imc,fmt,##args)
#define error(fmt,args...)	logm_error(aud_imc,fmt,##args)

logm_define (aud_imc_noti, log_level_noti);
#define noti_trace(fmt,args...)	logm_trace(aud_imc_noti,fmt,##args)
#define noti_debug(fmt,args...)	logm_debug(aud_imc_noti,fmt,##args)
#define noti_info(fmt,args...)	logm_info(aud_imc_noti,fmt,##args)
#define noti_noti(fmt,args...)	logm_noti(aud_imc_noti,fmt,##args)
#define noti_error(fmt,args...)	logm_error(aud_imc_noti,fmt,##args)


static DEFINE_MUTEX (g_AUDIO_IMC_Sema);
static DEFINE_MUTEX (g_AUDIO_IMC_WQ_Sema);

/* AUDIO_IMC_LOCK() < AUDIO_IMC_WQ_LOCK()
 *
 * IMC_WQ_LOCK() 을 획득한 이후 IMC_LOCK() 을 사용하는 경우가 있다. 두 LOCK 을
 * 동시에 획득할 경우 IMC_WQ_LOCK 을 먼저 사용해야 한다.
 */
#define AUDIO_IMC_LOCK()		mutex_lock(&g_AUDIO_IMC_Sema)
#define AUDIO_IMC_UNLOCK()		mutex_unlock(&g_AUDIO_IMC_Sema)

#define AUDIO_IMC_WQ_LOCK()		mutex_lock(&g_AUDIO_IMC_WQ_Sema)
#define AUDIO_IMC_WQ_UNLOCK()		mutex_unlock(&g_AUDIO_IMC_WQ_Sema)


UINT32 g_audModIpcPrint = 0;
UINT32 g_audIpcPrintCheckErrorFlag = 0;

// IMC workqueue
static void _AUDIO_IMC_ReceiveWorkQueue (struct work_struct *data);
static DECLARE_WORK (_AUDIO_IMC_WORKQUEUE, _AUDIO_IMC_ReceiveWorkQueue);

static void _AUDIO_IPC_DBG_ReceiveWorkQueue (struct work_struct *data);
static DECLARE_WORK (_AUDIO_IPC_DBG_WORKQUEUE, _AUDIO_IPC_DBG_ReceiveWorkQueue);


struct aimc
{
    struct _ImcInfo imc_info;
};
struct aimc _audio_imc;
struct aimc *audio_aimc = &_audio_imc;

// _gpImc will point _audio_aimc.imc_info
void *_gpImc;
EXPORT_SYMBOL (_gpImc);

void audio_send_irq (int dspnum)
{
    if (dspnum == 0)
    {
        AUDIO_WriteReg (LX_AUD_REG_DSP0_IRQ, 0x1);
#ifndef HAVE_EARC
        AUDIO_WriteReg (LX_AUD_REG_DSP0_IRQ, 0x0);
#endif
    }
    else
    {
        AUDIO_WriteReg (LX_AUD_REG_DSP1_IRQ, 0x1);
#ifndef HAVE_EARC
        AUDIO_WriteReg (LX_AUD_REG_DSP1_IRQ, 0x0);
#endif
    }
}

struct ipc_desc
{
    int dsp_index;
    const char *name;
    UINT32 syncWord;
    UINT32 bufSize;
    int role;                   // type of (IpcRole). or -1 for between dsps

    unsigned int ipcoff_base;
    unsigned int ipcoff_size;
    unsigned int ipcoff_wr;
    unsigned int ipcoff_rd;

    void (*send_irq) (void *);

    void *pIpc;
    void *ipcmem_base;
    phys_addr_t mem_paddr;
    void *mem_vaddr;
    volatile uint32_t *reg_wroff;
    volatile uint32_t *reg_rdoff;
};

static void irq_to_dsp (void *_param)
{
    struct ipc_desc *ipc = _param;

    trace ("irq to dsp%d\n", ipc->dsp_index);
    audio_send_irq (ipc->dsp_index);
}

#define AUDIO_IPC_MAGIC_CODE		0x01444542
#define AUDIO_IPC_BUF_SIZE		0x18400 // 97Kbytes
#define AUDIO_IPC_DBG_MAGIC_CODE	0x19C0DB90

static struct ipc_desc ipc_descs[] = {
    /* *INDENT-OFF* */
    {0, "ipc-H20", AUDIO_IPC_MAGIC_CODE,     AUDIO_IPC_BUF_SIZE,     IPC_ROLE_WRITER,     AUD_IPCOFFS_MEM_IPC_A2D_BASE,  AUD_IPCOFFS_MEM_IPC_A2D_SIZE,  AUD_IPCOFFS_IPC_A2D_WPTR,  AUD_IPCOFFS_IPC_A2D_RPTR,  irq_to_dsp,},
    {0, "ipc-02H", AUDIO_IPC_MAGIC_CODE,     AUDIO_IPC_BUF_SIZE,     IPC_ROLE_READER,     AUD_IPCOFFS_MEM_IPC_D2A_BASE,  AUD_IPCOFFS_MEM_IPC_D2A_SIZE,  AUD_IPCOFFS_IPC_D2A_WPTR,  AUD_IPCOFFS_IPC_D2A_RPTR,  },
    {1, "ipc-H21", AUDIO_IPC_MAGIC_CODE,     AUDIO_IPC_BUF_SIZE,     IPC_ROLE_WRITER,     AUD_IPCOFFS_MEM_IPC_A2P_BASE,  AUD_IPCOFFS_MEM_IPC_A2P_SIZE,  AUD_IPCOFFS_IPC_A2P_WPTR,  AUD_IPCOFFS_IPC_A2P_RPTR,  irq_to_dsp,},
    {1, "ipc-12H", AUDIO_IPC_MAGIC_CODE,     AUDIO_IPC_BUF_SIZE,     IPC_ROLE_READER,     AUD_IPCOFFS_MEM_IPC_P2A_BASE,  AUD_IPCOFFS_MEM_IPC_P2A_SIZE,  AUD_IPCOFFS_IPC_P2A_WPTR,  AUD_IPCOFFS_IPC_P2A_RPTR,  },
    {0, "ipc-021", AUDIO_IPC_MAGIC_CODE,     AUDIO_IPC_BUF_SIZE,     -1,                  AUD_IPCOFFS_MEM_IPC_D2P_BASE,  AUD_IPCOFFS_MEM_IPC_D2P_SIZE,  },
    {1, "ipc-120", AUDIO_IPC_MAGIC_CODE,     AUDIO_IPC_BUF_SIZE,     -1,                  AUD_IPCOFFS_MEM_IPC_P2D_BASE,  AUD_IPCOFFS_MEM_IPC_P2D_SIZE,  },
    {0, "ipcdbg0", AUDIO_IPC_DBG_MAGIC_CODE, AUDIO_IPC_BUF_SIZE, IPC_ROLE_DBG_READER, AUD_IPCOFFS_MEM_IPC_DBGD_BASE, AUD_IPCOFFS_MEM_IPC_DBGD_SIZE, AUD_IPCOFFS_IPC_DBGD_WPTR, AUD_IPCOFFS_IPC_DBGD_RPTR, },
    {1, "ipcdbg1", AUDIO_IPC_DBG_MAGIC_CODE, AUDIO_IPC_BUF_SIZE, IPC_ROLE_DBG_READER, AUD_IPCOFFS_MEM_IPC_DBGP_BASE, AUD_IPCOFFS_MEM_IPC_DBGP_SIZE, AUD_IPCOFFS_IPC_DBGP_WPTR, AUD_IPCOFFS_IPC_DBGP_RPTR, },
    /* *INDENT-ON* */
};

static struct aud_proc_info *dsp_processor[2];

static ADEC_RESULT _IMC_Manager (void *_module, int _cmd, ImcSenderInfo * _sender, void *_param,
    int _paramLen)
{
    trace ("cmd %x\n", _cmd);

    if (_sender != NULL)
    {
        trace ("sender module=%d, core=%d, requestResponse=%d, id=%d, paramLen=%d\n",
            _sender->module, _sender->core, _sender->requesetReponse, _sender->id, _paramLen);
    }

    switch (_cmd)
    {
        case MANAGER_CMD_ADD_PROCESSOR:
        case MANAGER_CMD_ADD_MODULE_IMPL:
        {
            unsigned int dsp_num;

            if (_sender == NULL)
            {
                error ("param(_sender) is null\n");
                break;
            }

            dsp_num = _sender->core - ADEC_CORE_DSP0;
            if (dsp_num >= ARRAY_SIZE (dsp_processor))
            {
                error ("wrong dsp number. %d\n", dsp_num);
                break;
            }

            if (_cmd == MANAGER_CMD_ADD_PROCESSOR)
                dsp_processor[dsp_num] = aud_modlist_reset_dsp (dsp_num);
            else
            {
                ManagerCmdAddModuleImpl *impl_param = _param;

                if (!dsp_processor[dsp_num])
                {
                    error ("no ADD_PROCESSOR\n");
                    break;
                }

                impl_param->name[sizeof (impl_param->name) - 1] = 0;

                aud_modlist_register_impl (dsp_processor[dsp_num], impl_param->name,
                    impl_param->rank);
            }

            break;
        }
        case MANAGER_CMD_ADD_MODULE_IMPL_PORT_BUF_DEF:
        {
            unsigned int dsp_num;
            ManagerCmdAddModuleImplPortBufDef *portbufdef_param = _param;

            if (_sender == NULL)
            {
                error ("param(_sender) is null\n");
                break;
            }

            dsp_num = _sender->core - ADEC_CORE_DSP0;

            aud_modlist_register_impl_port_buf_def (dsp_processor[dsp_num], portbufdef_param->name,
                portbufdef_param->def_num, portbufdef_param->max_num_au,
                portbufdef_param->max_access_size);

            break;
        }

        case MANAGER_CMD_ADD_DONE:
            break;

        default:
            break;
    }

    if (_sender != NULL && _sender->requesetReponse == IMC_RESPONSE_REQUIRED)
    {
        ImcResponseParameter response;
        response.target = *_sender;
        response.sender = ADEC_MODULE_MAN_ARM;
        response.requestInterrupt = IMC_INTERRUPT_REQUIRED;
        response.cmd = _cmd;
        response.result = (ADEC_RESULT) ADEC_ERR_NOT_IMPLEMENTED;
        response.param = NULL;
        response.paramLen = 0;

        IMC_Response (IMC_GetLocalImc (0), &response);
    }

    return ADEC_ERR_NONE;
}

static int handle_imc (struct _ImcInfo *imc, IpcHeader * header)
{
    int proc_id;

    proc_id = AUD_MODLIST_CORE (header->targetInfo.target);
    if (proc_id == 0)
        proc_id = ModuleList_FindModule (header->targetInfo.target);

    trace ("proc %d, cmd %x, sender %x, target %x, target action %x\n", proc_id,
        header->cmd, header->senderInfo.sender,
        header->targetInfo.target, header->targetInfo.actionFlag);
    if (proc_id == ADEC_CORE_ARM || header->senderInfo.sender == ADEC_CORE_ARM)
    {
        IMC_ProcessHeader (imc, header);
        return 0;
    }

    return auimc_post_imc (proc_id, header, header->param);
}

static int check_core (struct _ImcInfo *imc, int dsp_num)
{
    while (1)
    {
        ADEC_RESULT ret;
        IpcHeader *header;

        ret = IPC_ReadHeaderAddr (ipc_descs[dsp_num * 2 + 1].pIpc, &header);
        if (ret != ADEC_ERR_NONE)
            break;

        handle_imc (imc, header);

        IPC_ReadHeaderDone (ipc_descs[dsp_num * 2 + 1].pIpc);
    }

    return 0;
}

static void _AUDIO_IMC_ReceiveWorkQueue (struct work_struct *data)
{
    AUDIO_IMC_WQ_LOCK ();

    if (_gpImc)
    {
        struct _ImcInfo *imc = _gpImc;

        check_core (imc, 0);
        check_core (imc, 1);
    }
    else
        pr_info_once ("audio: a DSP interrupts, but nothing uses the sound yet\n");    /* left running by webOS before a kexec */

    //Unlock a AUDIO IMC Workqueue Process Semaphore
    AUDIO_IMC_WQ_UNLOCK ();

    return;
}

int AUDIO_IMC_ProcessUser (IpcHeader * header)
{
    int ret, proc_id;

    proc_id = ModuleList_FindModule (header->targetInfo.target);

    AUDIO_IMC_WQ_LOCK ();
    if (_gpImc)
    {
        struct _ImcInfo *imc = _gpImc;

        if (proc_id == ADEC_CORE_ARM)
            ret = IMC_ProcessHeader (imc, header);
        else
            ret = aimc_ipc_send (imc, proc_id, header, header->param);
    }
    else
    {
        error ("no imc\n");
        ret = RET_ERROR;
    }
    AUDIO_IMC_WQ_UNLOCK ();

    return ret;
}

struct audirq_desc
{
    const char *name;
    int dspnum;
    int irqnum;
};

#if defined(CHIP_NAME_o20)
#define AUD_DSP0_IRQ	(32+63)
#define AUD_DSP1_IRQ	(32+136)
#elif defined(CHIP_NAME_e60)
#define AUD_DSP0_IRQ	(32+60)
#define AUD_DSP1_IRQ	(32+71)
#else
#endif

static struct audirq_desc audirqs[] = {
    {"aud0", 0, AUD_DSP0_IRQ,},
    {"aud1", 1, AUD_DSP1_IRQ,},
};

static void clear_audirq (struct audirq_desc *desc)
{
    if (desc->dspnum == 0)
    {
        AUDIO_WriteReg (LX_AUD_REG_INT0_CLR, 0x1);
        AUDIO_WriteReg (LX_AUD_REG_INT0_CLR, 0x0);
    }
    else
    {
#ifdef HAVE_WOV
        WOV_WriteReg (WOVREG_CPU_INT, 0);
#else
        AUDIO_WriteReg (LX_AUD_REG_INT1_CLR, 0x1);
        AUDIO_WriteReg (LX_AUD_REG_INT1_CLR, 0x0);
#endif
    }
}

static irqreturn_t audipc_handle_irq (int irq, void *dev)
{
    struct audirq_desc *desc = dev;

    clear_audirq (desc);

    /* TODO: 의미 없는 work 들이 queue 되고 있다.
     * IPC read/write register 확인 후 필요한 work 만 동작시키는게
     * 더 효율적이다. */
    queue_work (system_highpri_wq, &_AUDIO_IMC_WORKQUEUE);
    queue_work (system_wq, &_AUDIO_IPC_DBG_WORKQUEUE);

    return IRQ_HANDLED;
}

/* Only after AUDIO_HAL_Initialize(): after a kexec the DSPs still run and interrupt at once, the handler needs the registers. */
void AUDIO_IMC_StartIrq (void)
{
    int i;

    for (i = 0; i < ARRAY_SIZE (audirqs); i++)
    {
        int ret;

        ret =
            request_irq (audirqs[i].irqnum, audipc_handle_irq, IRQF_TRIGGER_HIGH | IRQF_SHARED,
            audirqs[i].name, &audirqs[i]);
        if (ret < 0)
            error ("request_irq() failed for dsp %s\n", audirqs[i].name);
    }
}

int AUDIO_IMC_Init (void)
{
    int i;

    for (i = 0; i < ARRAY_SIZE (ipc_descs); i++)
    {
        struct ipc_desc *desc = ipc_descs + i;

        desc->mem_paddr = hma_alloc_user ("audio_buffer", desc->bufSize, 4096, desc->name);
        if (!desc->mem_paddr)
        {
            error ("mem alloc failed for %s\n", desc->name);
            continue;
        }

        desc->mem_vaddr = vmap_phys (desc->mem_paddr, desc->bufSize);
        if (!desc->mem_vaddr)
        {
            error ("mem map failed for %s\n", desc->name);
            continue;
        }
    }

    return 0;
}

static void trigger_module (unsigned int target)
{
    AUDIO_BufferEvtTrigger (target);
}

int AUDIO_IMC_Open (void)
{
    int result;
    int index;
    int dsp_index;

    AUDIO_IMC_WQ_LOCK ();
    AUDIO_IMC_LOCK ();

    _gpImc = &audio_aimc->imc_info;

    // IMC
    result = IMC_Init (_gpImc, ADEC_CORE_ARM);
    if (result != 0)
    {
        AUD_KDRV_ERROR ("IMC_Init() Error!!!\n");
        goto IMC_INIT_ERROR;
    }
    IMC_ModuleTriggerFunc = trigger_module;

    // init IPC
    for (index = 0; index < ARRAY_SIZE (ipc_descs); index++)
    {
        struct ipc_desc *desc = ipc_descs + index;
        int dsp_index = desc->dsp_index;

        if (!desc->mem_vaddr)
        {
            desc->mem_paddr = hma_alloc_user ("audio_buffer", desc->bufSize, 4096, desc->name);
            desc->mem_vaddr = vmap_phys (desc->mem_paddr, desc->bufSize);
        }
        desc->reg_wroff = &AUD_IPCREG_OFFS (desc->ipcoff_wr);
        desc->reg_rdoff = &AUD_IPCREG_OFFS (desc->ipcoff_rd);
        AUD_IPCREG_OFFS (desc->ipcoff_base) = AUDIO_GetLgbusAddr (desc->mem_paddr);
        AUD_IPCREG_OFFS (desc->ipcoff_size) = desc->bufSize;

        if (desc->role < 0)
            continue;

        desc->pIpc = kmalloc (IPC_GetStructSize (), GFP_KERNEL);
        if (!desc->pIpc)
        {
            error ("no mem\n");
            goto IMC_INIT_ERROR;
        }

        info ("desc%d : %p\n", dsp_index, desc->pIpc);
        result = IPC_Init (desc->pIpc, (void *) desc->reg_wroff, (void *) desc->reg_rdoff,
            desc->syncWord, desc->bufSize, NULL, desc->mem_vaddr, desc->role);
        if (result != 0)
        {
            AUD_KDRV_ERROR ("IPC_Init() Error - index=%u !!!\n", index);
            goto IMC_INIT_ERROR;
        }
        IPC_ClearRegister (desc->pIpc, 1);

        if (desc->send_irq)
            IPC_SetInterrupt (desc->pIpc, desc->send_irq, desc);
    }

    result = IMC_RegisterCmdProcessor (_gpImc, ADEC_MODULE_MAN_ARM, _IMC_Manager, NULL);
    if (result != 0)
    {
        AUD_KDRV_ERROR ("IMC_RegisterCmdProcessor() Error!!!\n");
        goto IMC_INIT_ERROR;
    }

    AUDIO_IMC_UNLOCK ();
    AUDIO_IMC_WQ_UNLOCK ();

    return RET_OK;

  IMC_INIT_ERROR:
    if (_gpImc)
        _gpImc = NULL;

    for (dsp_index = 0; dsp_index < ARRAY_SIZE (ipc_descs); dsp_index++)
    {
        if (ipc_descs[dsp_index].pIpc)
        {
            kfree (ipc_descs[dsp_index].pIpc);
            ipc_descs[dsp_index].pIpc = NULL;
        }
    }

    AUDIO_IMC_UNLOCK ();
    AUDIO_IMC_WQ_UNLOCK ();

    return RET_ERROR;
}

void AUDIO_IMC_Close (void)
{
    UINT32 ipcIndex;

    AUDIO_IMC_WQ_LOCK ();
    AUDIO_IMC_LOCK ();

    if (_gpImc)
    {
        IMC_Finalize (_gpImc);

        _gpImc = NULL;
    }
    for (ipcIndex = 0; ipcIndex < ARRAY_SIZE (ipc_descs); ipcIndex++)
    {
        if (ipc_descs[ipcIndex].pIpc)
        {
            kfree (ipc_descs[ipcIndex].pIpc);
            ipc_descs[ipcIndex].pIpc = NULL;
        }
    }

    AUDIO_IMC_UNLOCK ();
    AUDIO_IMC_WQ_UNLOCK ();

    return;
}

static int AUDIO_IMC_SendCmdRsp (int cmd, unsigned int target,
    unsigned int param_size, void *param, PFN_ImcResponse callback, void *callback_param)
{
    int result;
    ImcCommandParameter imcCmdParam;
    int responseID;

    AUDIO_IMC_LOCK ();

    debug ("send %08x to %s(%x), %p(%d), callback %pS(%p)\n", cmd,
        ModuleList_GetModuleName (target), target, param, param_size, callback, callback_param);
    if (!_gpImc)
    {
        error ("no imc\n");
        AUDIO_IMC_UNLOCK ();
        return RET_ERROR;
    }

    imcCmdParam.cmd = cmd;      // ADEC_CMD_START;
    imcCmdParam.target = target;        // ADEC_MODULE_MAN_DSP1;
    imcCmdParam.source = ADEC_MODULE_MAN_ARM;
    if (callback)
        imcCmdParam.requestResponse = IMC_RESPONSE_REQUIRED;
    else
        imcCmdParam.requestResponse = IMC_RESPONSE_NOT_REQUIRED;
    imcCmdParam.requestInterrupt = IMC_INTERRUPT_REQUIRED;
    imcCmdParam.callback = callback;
    imcCmdParam.callbackParam = callback_param;
    imcCmdParam.paramLength = param_size;
    imcCmdParam.param = param;

    // TODO: manage responseID
    result = IMC_SendCommand (_gpImc, &imcCmdParam, &responseID);
    if (result != 0)
    {
        error ("IMC_SendCommand(cmd=0x%08X, target=%d) Error(result=%d)!!!\n", cmd, target, result);

        AUDIO_IMC_UNLOCK ();
        return RET_ERROR;
    }

    AUDIO_IMC_UNLOCK ();

    AUD_KDRV_IMC_COM ("(cmd=0x%08X, target=%d) Error(result=%d)!!!\n", cmd, target, result);

    return RET_OK;
}

static DEFINE_MUTEX (sync_lock);
static LIST_HEAD (sync_list);
struct sync_info
{
    struct list_head list;

    bool called;
    int result;
    void *param;
    int param_len;
    wait_queue_head_t wq;
};

static void response_sync (int result, void *param, int param_len, void *cb_param)
{
    struct sync_info *now, *sync;

    debug ("got response. sync %p, result %d\n", cb_param, result);

    mutex_lock (&sync_lock);
    sync = NULL;
    list_for_each_entry (now, &sync_list, list)
    {
        if (now == cb_param)
        {
            sync = now;
            break;
        }
    }
    if (sync)
    {
        sync->called = TRUE;
        sync->result = result;
        if (sync->param && sync->param_len > 0 && param)
        {
            if (sync->param_len == param_len)
                memcpy (sync->param, param, sync->param_len);
            else
            {
                error ("param length is different. %d, %d\n", param_len, sync->param_len);
                sync->result = -EINVAL;
            }
        }

        wake_up_all (&sync->wq);
    }
    else
        error ("unknown callback param. %p\n", cb_param);
    mutex_unlock (&sync_lock);

    return;
}

static int audio_imc_sync_timeout = 5;
module_param (audio_imc_sync_timeout, int, 0644);
extern UINT32 g_DuringReset;

int AUDIO_IMC_SendCmdParamReturn (int cmd, ADEC_MODULE_ID target, unsigned int param_size,
    void *param, int *cmd_result, bool param_copy)
{
    int ret;
    struct sync_info *sync;

    if (g_DuringReset)
    {
        // if during audio restart, ignore sync command
        return AUDIO_IMC_SendCmdRsp (cmd, target, param_size, param, NULL, NULL);
    }

    sync = kzalloc (sizeof (*sync), GFP_KERNEL);
    if (!sync)
    {
        error ("no mem\n");
        return -ENOMEM;
    }

    init_waitqueue_head (&sync->wq);
    if (param_copy && param != NULL && param_size > 0)
    {
        sync->param = param;
        sync->param_len = param_size;
    }

    mutex_lock (&sync_lock);
    list_add (&sync->list, &sync_list);
    mutex_unlock (&sync_lock);

    debug ("send command, sync %p\n", sync);
    ret = AUDIO_IMC_SendCmdRsp (cmd, target, param_size, param, response_sync, sync);
    if (ret < 0)
    {
        mutex_lock (&sync_lock);
        list_del (&sync->list);
        mutex_unlock (&sync_lock);

        kfree (sync);
        return ret;
    }

    /* wait response callback */
    ret = wait_event_interruptible_timeout (sync->wq, sync->called, audio_imc_sync_timeout * HZ);
    if (!ret)
    {
        error ("sync timeout. cmd %x to %08x(%s), param %p\n", cmd, target,
            ModuleList_GetModuleName (target), sync);
        ret = -ETIMEDOUT;
    }
    else if (ret < 0)
    {
        error ("interrupted\n");
        ret = -EINTR;
    }
    else
    {
        debug ("result %d\n", sync->result);
        if (cmd_result)
            *cmd_result = sync->result;
        ret = RET_OK;
    }

    mutex_lock (&sync_lock);
    list_del (&sync->list);
    mutex_unlock (&sync_lock);

    kfree (sync);

    return ret;
}

int AUDIO_IMC_SendCmdParamSync (int cmd, ADEC_MODULE_ID target, unsigned int param_size,
    void *param)
{
    return AUDIO_IMC_SendCmdParamReturn (cmd, target, param_size, param, NULL, false);
}

int AUDIO_IMC_SendCmdParam (int cmd, ADEC_MODULE_ID target, unsigned int param_size, void *param)
{
    return AUDIO_IMC_SendCmdRsp (cmd, target, param_size, param, NULL, NULL);
}

EXPORT_SYMBOL (AUDIO_IMC_SendCmdParam);

int AUDIO_IMC_SendCmdEx (int cmd, ADEC_MODULE_ID target, PFN_ImcResponse cb, void *cbParam)
{
    return AUDIO_IMC_SendCmdRsp (cmd, target, 0, NULL, cb, cbParam);
}

static int send_command (int cmd, ADEC_MODULE_ID target, bool sync)
{
    AUD_MOD_INFO_T *pModInfo;
    UINT32 param_size = 0;
    void *param = NULL;
    ImcCmdFlushParam flushParam = { 0, };

    //Check a ADEC module infomation.
    pModInfo = AUDIO_RM_GetModuleInfo (target);
    if (pModInfo == NULL)
    {
        error ("Check ARG : target[%d], pMod[%p] \n", target, pModInfo);
        return RET_ERROR;
    }

    switch (cmd)
    {
        case ADEC_CMD_INIT:
            //Check a BYPASS Module not to send init command
            if ((target >= ADEC_MODULE_BYPASS_D0) && (target <= ADEC_MODULE_BYPASS_P1))
            {
                debug ("ADEC_CMD_INIT for BYPASS module(target = %d)\n", target);
                return RET_OK;
            }

            pModInfo->status = AUD_STATUS_INIT;
            break;

        case ADEC_CMD_START:
            pModInfo->status = AUD_STATUS_START;
            break;

        case ADEC_CMD_STOP:
            pModInfo->status = AUD_STATUS_STOP;
            break;

        case ADEC_CMD_FLUSH:
            pModInfo->status = AUD_STATUS_FLUSH;
            flushParam.num_of_port = 1;
            flushParam.port_list[0] = 0;
            param_size = sizeof (ImcCmdFlushParam);
            param = &flushParam;
            break;

        default:
            break;
    }

    if (sync)
        return AUDIO_IMC_SendCmdParamSync (cmd, target, param_size, param);
    else
        return AUDIO_IMC_SendCmdParam (cmd, target, param_size, param);
}

int AUDIO_IMC_SendCmd (int cmd, ADEC_MODULE_ID target)
{
    return send_command (cmd, target, FALSE);
}

int AUDIO_IMC_SendCmdSync (int cmd, ADEC_MODULE_ID target)
{
    return send_command (cmd, target, TRUE);
}


struct noti_info
{
    struct list_head list;

    struct aud_dev_info *dev;
    int (*callback_func) (void *, int, void *);
    void *callback_param;
    bool is_named;
    struct work_struct ws;

    ADEC_MODULE_ID target_module;
    unsigned int event;
    IMC_ACTION_REPEAT_TYPE repeat_type;
    unsigned int action_id;

    struct mutex param_lock;
    struct list_head param_list;
};

struct noti_param
{
    struct list_head list;

    int size;
    unsigned char param[0];
};

static LIST_HEAD (noti_nobody_cares);

static void noti_handler_work (struct work_struct *work)
{
    struct noti_info *noti = container_of (work, struct noti_info, ws);
    struct noti_param *noti_param;
    struct aud_dev_info *dev = noti->dev;

    mutex_lock (&noti->param_lock);
    while ((noti_param = list_first_entry_or_null (&noti->param_list, struct noti_param, list)))
    {
        list_del (&noti_param->list);
        mutex_unlock (&noti->param_lock);

        noti_info ("call     action %x(event %x, module %x), for %s. %ps(%p, %d)\n",
            noti->action_id, noti->event, noti->target_module, dev ? dev->name : "none",
            noti->callback_func, noti_param->param, noti_param->size);

        noti->callback_func (noti_param->param, noti_param->size, noti->callback_param);
        kfree (noti_param);

        mutex_lock (&noti->param_lock);
    }
    mutex_unlock (&noti->param_lock);

    if (noti->repeat_type == IMC_ACTION_ONCE)
    {
        noti_info ("action once. free\n");
        kfree (noti);
    }
}

/* will be called in AUDIO_IMC_WQ_LOCK() */
static void noti_handler (void *param, int param_size, void *_noti)
{
    struct noti_info *noti = _noti;
    struct aud_dev_info *dev = noti->dev;
    struct noti_param *noti_param;

    noti_info ("noti     action %x(event %x, module %x), for %s. %ps\n",
        noti->action_id, noti->event, noti->target_module, dev ? dev->name : "none",
        noti->callback_func);

    noti_param = kzalloc (sizeof (*noti_param) + param_size, GFP_KERNEL);
    if (noti_param)
    {
        mutex_lock (&noti->param_lock);
        if (param_size > 0)
            memcpy (noti_param->param, param, param_size);
        noti_param->size = param_size;
        list_add_tail (&noti_param->list, &noti->param_list);
        mutex_unlock (&noti->param_lock);
    }
    else
        noti_error ("no mem for %s. %ps. param_size %d\n", dev ? dev->name : "none",
            noti->callback_func, param_size);

    if (noti->repeat_type == IMC_ACTION_ONCE)
    {
        noti_info ("action once. remove from list\n");
        list_del (&noti->list);
    }
    queue_work (system_wq, &noti->ws);
}

static int cb_func_local (void *cbParam, void *param, unsigned int paramLen)
{
    struct noti_info *noti;

    noti = (struct noti_info *) cbParam;

    if (noti)
        noti_handler (param, paramLen, noti);

    return ADEC_ERR_NONE;
}

int AUDIO_IMC_RegisterNamedEvent (struct aud_dev_info *dev, void *cb_param,
    int (*cb_func) (void *, int, void *), ADEC_MODULE_ID modID, const char *eventName,
    IMC_ACTION_REPEAT_TYPE repeatType)
{
    SINT32 eventID = 0;
    struct noti_info *noti;

    /* allocate event noti info structure */
    noti = kzalloc (sizeof (*noti), GFP_KERNEL);
    if (!noti)
    {
        noti_error ("no memory.\n");
        return 0;
    }

    INIT_LIST_HEAD (&noti->list);
    noti->dev = dev;
    noti->callback_func = cb_func;
    noti->callback_param = cb_param;
    noti->target_module = modID;
    noti->repeat_type = repeatType;
    noti->is_named = TRUE;
    INIT_LIST_HEAD (&noti->param_list);
    INIT_WORK (&noti->ws, noti_handler_work);
    mutex_init (&noti->param_lock);

    /* register */
    AUDIO_IMC_WQ_LOCK ();
    AUDIO_IMC_LOCK ();

    eventID =
        IMC_RegisterNamedEvent (_gpImc, eventName, modID, repeatType ? 0 : 1, cb_func_local, noti);

    noti->event = eventID;
    if (eventID < ADEC_ERR_NONE)
    {
        noti_error ("IMC_RegisterNamedEvent : [%d]\n", eventID);
        kfree (noti);
    }
    else
    {
        if (dev)
            list_add (&noti->list, &dev->noti_list);
        else
            list_add (&noti->list, &noti_nobody_cares);

        noti_info ("register eventID %x(event %s, module %x), for %s\n",
            noti->event, eventName, noti->target_module, dev ? dev->name : "none");
    }

    AUDIO_IMC_UNLOCK ();
    AUDIO_IMC_WQ_UNLOCK ();

    return eventID;
}

unsigned int AUDIO_IMC_RegisterEvent (struct aud_dev_info *dev, void *cb_param,
    int (*cb_func) (void *, int, void *), ADEC_MODULE_ID modID, unsigned int event,
    IMC_ACTION_REPEAT_TYPE repeatType, SINT32 notiLevel)
{
    UINT32 actionID = 0;
    ImcActionParameter actionParam;
    ADEC_RESULT retVal = ADEC_ERR_NONE;
    struct noti_info *noti;

    /* allocate event noti info structure */
    noti = kzalloc (sizeof (*noti), GFP_KERNEL);
    if (!noti)
    {
        noti_error ("no memory.\n");
        return 0;
    }

    INIT_LIST_HEAD (&noti->list);
    noti->dev = dev;
    noti->callback_func = cb_func;
    noti->callback_param = cb_param;
    noti->target_module = modID;
    noti->event = event;
    noti->repeat_type = repeatType;
    INIT_LIST_HEAD (&noti->param_list);
    INIT_WORK (&noti->ws, noti_handler_work);
    mutex_init (&noti->param_lock);

    /* register */
    AUDIO_IMC_WQ_LOCK ();
    AUDIO_IMC_LOCK ();

    actionParam.actionType = IMC_ACTION_GET_CALLBACK;
    actionParam.repeatType = repeatType;
    actionParam.target = ADEC_MODULE_MAN_ARM;
    actionParam.actionParam.notiParam.noti = noti_handler;
    actionParam.actionParam.notiParam.param = noti;
    actionParam.actionParam.notiParam.level = notiLevel;
    retVal = IMC_RegisterEvent (_gpImc, event, modID, &actionID, &actionParam);

    noti->action_id = actionID;
    if (retVal != ADEC_ERR_NONE)
    {
        noti_error ("IMC_RegisterEvent : [%d]%s\n", retVal, ADEC_GetErrorString (retVal));
        kfree (noti);
    }
    else
    {
        if (dev)
            list_add (&noti->list, &dev->noti_list);
        else
            list_add (&noti->list, &noti_nobody_cares);

        noti_info ("register action %x(event %x, module %x), for %s\n",
            noti->action_id, noti->event, noti->target_module, dev ? dev->name : "none");
    }

    AUDIO_IMC_UNLOCK ();
    AUDIO_IMC_WQ_UNLOCK ();

    return actionID;
}

void AUDIO_IMC_RemoveEvent (struct aud_dev_info *dev, unsigned int action_id)
{
    struct noti_info *noti, *noti_selected;
    struct list_head *root_list;

    if (dev)
        root_list = &dev->noti_list;
    else
        root_list = &noti_nobody_cares;

    /* unregister and cancel */
    AUDIO_IMC_WQ_LOCK ();
    AUDIO_IMC_LOCK ();

    noti_selected = NULL;
    list_for_each_entry (noti, root_list, list)
    {
        ADEC_RESULT retVal;

        if (noti->is_named)
        {
            if (noti->event != action_id)
                continue;

            noti_info ("unregister named event(event %x, module %x), for %s\n",
                noti->event, noti->target_module, dev ? dev->name : "none");

            IMC_UnregisterNamedEvent (_gpImc, noti->event);

            noti_selected = noti;
            break;
        }
        else
        {
            if (noti->action_id != action_id)
                continue;

            noti_info ("cancel   action %x(event %x, module %x), for %s\n",
                noti->action_id, noti->event, noti->target_module, dev ? dev->name : "none");

            retVal = IMC_CancelEvent (_gpImc, noti->event, noti->target_module, noti->action_id);
            if (retVal != ADEC_ERR_NONE)
                noti_error ("IMC_CancelEvent : [%d]%s\n", retVal, ADEC_GetErrorString (retVal));

            noti_selected = noti;
            break;
        }

    }

    AUDIO_IMC_UNLOCK ();
    AUDIO_IMC_WQ_UNLOCK ();

    /* flush and destroy the list */
    if (noti_selected)
    {
        noti = noti_selected;
        noti_info ("flush    action %x(event %x, module %x), for %s\n",
            noti->action_id, noti->event, noti->target_module, dev ? dev->name : "none");

        flush_work (&noti->ws);
        mutex_destroy (&noti->param_lock);

        if (!list_empty (&noti->param_list))
            error ("not empty param_list. memory leak.\n");

        list_del (&noti->list);
        kfree (noti);
    }
}

EXPORT_SYMBOL (AUDIO_IMC_RemoveEvent);

/* Becareful deadlock. Will sync the registered noti callback function. Must be
 * called without user locking */
void AUDIO_IMC_RemoveAllEvent (struct aud_dev_info *dev)
{
    struct noti_info *noti, *t;
    struct list_head *root_list;
    struct list_head noti_list;

    INIT_LIST_HEAD (&noti_list);

    if (dev)
        root_list = &dev->noti_list;
    else
        root_list = &noti_nobody_cares;

    /* unregister and cancel */
    AUDIO_IMC_WQ_LOCK ();
    AUDIO_IMC_LOCK ();
    list_for_each_entry_safe (noti, t, root_list, list)
    {
        ADEC_RESULT retVal;

        if (noti->is_named)
        {
            noti_info ("unregister named event(event %x, module %x), for %s\n",
                noti->event, noti->target_module, dev ? dev->name : "none");

            IMC_UnregisterNamedEvent (_gpImc, noti->event);
        }
        else
        {
            noti_info ("cancel   action %x(event %x, module %x), for %s\n",
                noti->action_id, noti->event, noti->target_module, dev ? dev->name : "none");

            retVal = IMC_CancelEvent (_gpImc, noti->event, noti->target_module, noti->action_id);
            if (retVal != ADEC_ERR_NONE)
                noti_error ("IMC_CancelEvent : [%d]%s\n", retVal, ADEC_GetErrorString (retVal));
        }

        list_del (&noti->list);
        list_add (&noti->list, &noti_list);
    }
    AUDIO_IMC_UNLOCK ();
    AUDIO_IMC_WQ_UNLOCK ();

    /* flush and destroy the list */
    list_for_each_entry_safe (noti, t, &noti_list, list)
    {
        noti_info ("flush    action %x(event %x, module %x), for %s\n",
            noti->action_id, noti->event, noti->target_module, dev ? dev->name : "none");

        flush_work (&noti->ws);
        mutex_destroy (&noti->param_lock);

        if (!list_empty (&noti->param_list))
            error ("not empty param_list. memory leak.\n");

        list_del (&noti->list);
        kfree (noti);
    }
}

static bool no_dsp_message;
module_param (no_dsp_message, bool, 0644);

static bool use_printk_message;
module_param (use_printk_message, bool, 0644);

static void aud0 (unsigned int ts, const char *str)
{
    if (!no_dsp_message)
    {
        unsigned long long lltmp;
        unsigned int sec, usec;

        lltmp = 100ULL * ts;
        do_div (lltmp, 9);
        usec = do_div (lltmp, 1000000);
        sec = lltmp;

        if (use_printk_message)
            printk ("aud0 %4u.%06u] %s", sec, usec, str);
        else
            noti ("%4u.%06u] %s", sec, usec, str);
    }

    return;
}

static void aud1 (unsigned int ts, const char *str)
{
    if (!no_dsp_message)
    {
        unsigned long long lltmp;
        unsigned int sec, usec;

        lltmp = 100ULL * ts;
        do_div (lltmp, 9);
        usec = do_div (lltmp, 1000000);
        sec = lltmp;

        if (use_printk_message)
            printk ("aud1 %4u.%06u] %s", sec, usec, str);
        else
            noti ("%4u.%06u] %s", sec, usec, str);
    }

    return;
}

void aud_log_default (int proc_num, unsigned int ts, const char *string)
{
    if (proc_num == ADEC_CORE_DSP0)
        aud0 (ts, string);
    else
        aud1 (ts, string);
}

void (*aud_log_print) (int proc_num, unsigned int ts, const char *string) = aud_log_default;

static void handle_message (int proc_num, unsigned int ts, unsigned int flags, unsigned int len,
    const char *str)
{
    static struct
    {
        unsigned int ts;
        char *str;
        unsigned int len;       // strlen (str)
    } bind[ADEC_CORE_MAX - ADEC_CORE_DSP0];
    char *tmp;

    proc_num -= ADEC_CORE_DSP0;

    if (flags & AUD_IPCM_FLAG_CONTINUE)
    {
        tmp = kmalloc (bind[proc_num].len + len, GFP_KERNEL);
        if (!tmp)
        {
            error ("no mem. proc %d, len %d, %d\n", proc_num, bind[proc_num].len, len);
            return;
        }

        if (bind[proc_num].str)
            memcpy (tmp, bind[proc_num].str, bind[proc_num].len);
        memcpy (tmp + bind[proc_num].len, str, len);

        if (bind[proc_num].str)
            kfree (bind[proc_num].str);
        else
            bind[proc_num].ts = ts;
        bind[proc_num].str = tmp;
        bind[proc_num].len += len - 1;
        bind[proc_num].ts = ts;
        return;
    }

    if (!bind[proc_num].str)
    {
        aud_log_print (proc_num + ADEC_CORE_DSP0, ts, str);
        return;
    }

    tmp = kmalloc (bind[proc_num].len + len, GFP_KERNEL);
    if (!tmp)
    {
        error ("no mem. proc %d, len %d, %d\n", proc_num, bind[proc_num].len, len);
        return;
    }
    memcpy (tmp, bind[proc_num].str, bind[proc_num].len);
    memcpy (tmp + bind[proc_num].len, str, len);
    kfree (bind[proc_num].str);

    aud_log_print (proc_num + ADEC_CORE_DSP0, bind[proc_num].ts, tmp);
    kfree (tmp);

    bind[proc_num].str = NULL;
    bind[proc_num].ts = 0;
    bind[proc_num].len = 0;
}

static void _aud0 (unsigned int ts, unsigned int flags, unsigned int len, const char *str)
{
    handle_message (ADEC_CORE_DSP0, ts, flags, len, str);
}

static void _aud1 (unsigned int ts, unsigned int flags, unsigned int len, const char *str)
{
    handle_message (ADEC_CORE_DSP1, ts, flags, len, str);
}

static ADEC_RESULT _IPC_DebugProcess (void *_ipc, PFN_IpcDbgPrint _dbgPrint)
{
    ADEC_RESULT result;
    ADEC_ASSERT (_ipc != NULL, return ADEC_ERR_NULL);

    do
    {
        result = IPC_ReadDebug (_ipc, _dbgPrint);
    }
    while (result == ADEC_ERR_NONE);

    if (result != ADEC_ERR_UNDERFLOW)
    {
        //AUD_KDRV_ERROR("IPC DBG Result : [%d]%s\n", result, ADEC_GetErrorString(result));
        if (result == ADEC_ERR_DATA_CORRUPTED)
        {
            IPC_ClearRegister (_ipc, 1);
        }
    }

    return ADEC_ERR_NONE;
}

// IMC Debug workqueue
static void _AUDIO_IPC_DBG_ReceiveWorkQueue (struct work_struct *data)
{
    int i;
    PFN_IpcDbgPrint prints[] = {
        _aud0,
        _aud1,
    };

    //Lock a AUDIO IPC Debug Workqueue Semaphore, Do not use spin lock to avoid recursive call.
    AUDIO_IMC_WQ_LOCK ();

    for (i = 0; i < ARRAY_SIZE (ipc_descs); i++)
    {
        if (ipc_descs[i].role == IPC_ROLE_DBG_READER && ipc_descs[i].pIpc)
            _IPC_DebugProcess (ipc_descs[i].pIpc, prints[ipc_descs[i].dsp_index]);
    }

    //Unlock a AUDIO IPC Debug Workqueue Semaphore
    AUDIO_IMC_WQ_UNLOCK ();

    return;
}

static int dev_send_command (AUD_DEV_INFO_T * dev, unsigned int cmd, ADEC_MODULE_TYPE modType,
    bool sync)
{
    ADEC_MODULE_ID moduleID;

    moduleID = AUDIO_RM_FindModuleType (dev, modType);
    if (moduleID != ADEC_MODULE_NOT_DEF)
    {
        if (sync)
            return AUDIO_IMC_SendCmdSync (cmd, moduleID);
        else
            return AUDIO_IMC_SendCmd (cmd, moduleID);
    }

    return -ENODEV;
}

void AUDIO_IMC_Command (AUD_DEV_INFO_T * dev, unsigned int cmd, ADEC_MODULE_TYPE modType)
{
    dev_send_command (dev, cmd, modType, FALSE);
}

void AUDIO_IMC_CommandSync (AUD_DEV_INFO_T * dev, unsigned int cmd, ADEC_MODULE_TYPE modType)
{
    dev_send_command (dev, cmd, modType, TRUE);
}

int aimc_send_command (struct aimc *imc,
    unsigned int cmd, unsigned int source, unsigned int target,
    void *param, unsigned int param_size)
{
    unsigned int resp_id;
    ImcCommandParameter imcParam = { 0, };
    ADEC_RESULT res;

    imcParam.cmd = cmd;
    imcParam.callback = NULL;
    imcParam.callbackParam = NULL;
    imcParam.param = param;
    imcParam.paramLength = param_size;
    imcParam.requestInterrupt = IMC_INTERRUPT_NOT_REQUIRED;
    imcParam.requestResponse = IMC_RESPONSE_NOT_REQUIRED;
    imcParam.source = source;
    imcParam.target = target;

    res = IMC_SendCommand (&imc->imc_info, &imcParam, &resp_id);

    return -res;
}

EXPORT_SYMBOL (aimc_send_command);

/* command handler */
struct command_handler
{
    struct command_handler *next;

    unsigned int target;
    int (*handler) (void *arg, unsigned int cmd, void *param, unsigned int param_size);
    void *arg;
};

static struct command_handler *handler_root;
static DEFINE_MUTEX (handler_root_lock);

int aimc__register_command_handler (struct _ImcInfo *imc_info, unsigned int target,
    int (*command_handler) (void *arg, unsigned int cmd, void *param, unsigned int param_size),
    void *command_handler_arg)
{
    struct command_handler *new;
    int res = 0;

    mutex_lock (&handler_root_lock);
    new = handler_root;
    while (new)
    {
        if (new->target == target)
            break;
        new = new->next;
    }
    if (!new)
    {
        new = kzalloc (sizeof (*new), GFP_KERNEL);
        if (new)
        {
            new->target = target;

            new->next = handler_root;
            handler_root = new;
        }
    }

    if (new)
    {
        new->handler = command_handler;
        new->arg = command_handler_arg;
    }
    else
    {
        error ("Oops\n");
        res = -1;
    }
    mutex_unlock (&handler_root_lock);

    return res;
}

void aimc__unregister_command_handler (struct _ImcInfo *imc_info, unsigned int target)
{
    struct command_handler *now, *pre;

    mutex_lock (&handler_root_lock);
    pre = NULL;
    now = handler_root;
    while (now)
    {
        if (now->target == target)
        {
            if (!pre)
                handler_root = now->next;
            else
                pre->next = now->next;
            kfree (now);

            break;
        }
        pre = now;
        now = now->next;
    }

    if (!now)
        error ("no such uid. %x\n", target);
    mutex_unlock (&handler_root_lock);
}

int aimc_dispatch_command (struct _ImcInfo *imc_info, unsigned int target,
    unsigned int cmd, void *param, unsigned int param_size,
    unsigned int sender, unsigned int message_id, unsigned int flags)
{
    struct command_handler *now, handler;
    int res = 0;

    if (cmd == BM_CMD_PROCESS_EVT_REMOTE &&
        ADEC_MODULE_EXT_BUF_0 <= target && target <= ADEC_MODULE_EXT_BUF_14)
    {
        AUDIO_BufferTriggerExtBuf (target, param);
        return 0;
    }

    mutex_lock (&handler_root_lock);
    now = handler_root;
    while (now)
    {
        if (now->target == target)
            break;
        now = now->next;
    }

    if (now)
    {
        PFN_ImcCmdProc h;
        ImcSenderInfo sender_info = { };

        handler = *now;
        mutex_unlock (&handler_root_lock);

        debug ("from %x to %x, cmd %x\n", sender, target, cmd);
        sender_info.module = sender;
        sender_info.id = message_id;
        sender_info.core = ModuleList_FindModule (sender);

        h = (void *) handler.handler;
        res = h (handler.arg, cmd, &sender_info, param, param_size);
        res = -res;
    }
    else
    {
        error ("no handler for %x\n", target);
        res = -1;
        mutex_unlock (&handler_root_lock);
    }

    return res;
}

int aimc_ipc_send (struct _ImcInfo *imc_info, unsigned int target_processor,
    struct _IpcHeader *ipc_header, void *param)
{
    void *ipc_handle = NULL;
    ADEC_RESULT res;

    if (target_processor == ADEC_CORE_DSP0)
        ipc_handle = ipc_descs[0 * 2].pIpc;
    else if (target_processor == ADEC_CORE_DSP1)
        ipc_handle = ipc_descs[1 * 2].pIpc;

    if (!ipc_handle)
    {
        int processor_id;

        processor_id = AUD_MODLIST_CORE (ipc_header->targetInfo.target);
        debug ("send ipc to proc%d\n", processor_id);

        return auimc_post_imc (processor_id, ipc_header, param);
    }

    res = IPC_WriteCommand (ipc_handle, ipc_header, param, 1);

    return -res;
}

void AUDIO_IMC_SetParam (ADEC_MODULE_ID modId, char *pStrCmd, ...)
{
    ImcCmdSetProp *param;
    int len;
    va_list ap;

    va_start (ap, pStrCmd);
    len = vsnprintf (NULL, 0, pStrCmd, ap);
    va_end (ap);

    param = kmalloc (sizeof (*param) + len + 1, GFP_KERNEL);
    if (!param)
    {
        error ("no mem. %s\n", pStrCmd);
        return;
    }

    param->len = len;

    va_start (ap, pStrCmd);
    vsnprintf (param->str, len + 1, pStrCmd, ap);
    va_end (ap);

    info ("'%08x' len %d, prop '%s'\n", modId, len, param->str);
    AUDIO_IMC_SendCmdParam (ADEC_CMD_SET_PROP, modId, sizeof (*param) + len + 1, param);

    kfree (param);
}

int AUDIO_IMC_GetParam (ADEC_MODULE_ID modId, char *name, int *pRetValue)
{
    ImcCmdGetProp *param;
    int size;

    size = strlen (name) + 1;
    param = kmalloc (size, GFP_KERNEL);
    if (!param)
    {
        error ("no mem. %s\n", name);
        return -1;
    }

    snprintf (param->name, size, "%s", name);

    info ("'%08x' prop '%s'\n", modId, param->name);
    *pRetValue = AUDIO_IMC_SendCmdParamSync (ADEC_CMD_GET_PROP, modId, size, param);

    kfree (param);
    return 0;
}

int AUDIO_IMC_GetProperty (ADEC_MODULE_ID modId, char *name, int *pRetValue)
{
    ImcCmdGetProp *param;
    int size;

    size = strlen (name) + 1;
    param = kzalloc (size, GFP_KERNEL);
    if (!param)
    {
        error ("no mem. %s\n", name);
        return -1;
    }

    snprintf (param->name, size, "%s", name);

    info ("'%08x' prop '%s'\n", modId, param->name);
    AUDIO_IMC_SendCmdParamReturn (ADEC_CMD_GET_PROP, modId, size, param, pRetValue, false);

    kfree (param);
    return 0;
}
