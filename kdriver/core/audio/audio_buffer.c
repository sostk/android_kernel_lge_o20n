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
 * audio buffer functions.
 * Manage audio buffer.
 *
 * author     wonchang.shin (wonchang.shin@lge.com)
 * version    1.0
 * date       2011.05.01
 *
 * @addtogroup lg1152_adec
 * @{
 */

#include <linux/module.h>
#include <linux/workqueue.h>

#include "audio_drv.h"
#include "audio_buffer.h"
#include "audio_drv_manager.h"
#include "audio_imc_func.h"
#include "audio_cfg.h"
#include "hma_alloc.h"
#include "buffer/adec_inter_buf_writer.h"
#include "buffer/adec_inter_buf_reader.h"
#include "buffer/adec_buf_evt.h"
#include "audio_drv_hal.h"

#define DSP_MEM_BASE	0x68000000

#include "log.h"

logm_define (aud_buf, log_level_noti);
#define trace(fmt,args...)	logm_trace(aud_buf,fmt,##args)
#define debug(fmt,args...)	logm_debug(aud_buf,fmt,##args)
#define info(fmt,args...)	logm_info(aud_buf,fmt,##args)
#define noti(fmt,args...)	logm_noti(aud_buf,fmt,##args)
#define error(fmt,args...)	logm_error(aud_buf,fmt,##args)

logm_define (aud_buf_poll, log_level_noti);
#define poll_trace(fmt,args...)	logm_trace(aud_buf_poll,fmt,##args)
#define poll_debug(fmt,args...)	logm_debug(aud_buf_poll,fmt,##args)
#define poll_info(fmt,args...)	logm_info(aud_buf_poll,fmt,##args)
#define poll_noti(fmt,args...)	logm_noti(aud_buf_poll,fmt,##args)
#define poll_error(fmt,args...)	logm_error(aud_buf_poll,fmt,##args)

extern LX_AUD_MS12_VERSION_T gKdrvAudMS12Ver;
extern BOOLEAN gKdrvMS12Certi;

static void ARM_DCache_Invalidate (void *_addr, unsigned int _length, struct _ADEC_BUF_T *buf)
{
    return;
}

static void ARM_DCache_Writeback (void *_addr, unsigned int _length, struct _ADEC_BUF_T *buf)
{
    wmb ();
    return;
}

static struct aud_buf_cfg *AUDIO_GetBufCfg (ADEC_MODULE_ID mod)
{
    AUD_MOD_INFO_T *pModInfo = NULL;
    struct aud_buf_cfg *pBufMemCfg = NULL;

    if (mod <= ADEC_MODULE_NOT_DEF || mod >= ADEC_MODULE_MAX)
    {
        error ("mod[%d] is invalid.\n", mod);
        return NULL;
    }

    pModInfo = AUDIO_RM_GetModuleInfo (mod);
    if (pModInfo == NULL)
    {
        error ("pModInfo(%d) is NULL!!!\n", mod);
        return NULL;
    }

    pBufMemCfg = pModInfo->pBufMemCfg;
    if (pBufMemCfg == NULL)
    {
        error ("no buffer config at %s\n", ModuleList_GetModuleName (mod));
        return NULL;
    }

    return pBufMemCfg;
}

ADEC_BUF_T *AUDIO_SearchBufferWriter (struct aud_dev_info * dev, bool out_port)
{
    ADEC_MODULE_ID mod;
    struct aud_buf_cfg *cfg;

    mod = AUDIO_RM_FindModuleType (dev, ADEC_MOD_TYPE_EXT_BUF);
    if (mod == ADEC_MODULE_NOT_DEF)
        return NULL;

    cfg = AUDIO_GetBufCfg (mod);
    if (!cfg)
        return NULL;

    return cfg->buf;
}

ADEC_BUF_T *AUDIO_SearchBufferMonitor (struct aud_dev_info * dev, bool out_port)
{
    ADEC_MODULE_ID mod;
    struct aud_buf_cfg *cfg;

    mod = AUDIO_RM_FindModuleType (dev, ADEC_MOD_TYPE_EXT_BUF);
    if (mod == ADEC_MODULE_NOT_DEF)
    {
        error ("no external buffer on %s\n", dev->name);
        return NULL;
    }

    cfg = AUDIO_GetBufCfg (mod);
    if (!cfg)
        return NULL;

    return cfg->buf;
}

/* AUDIO create interbuf writer and reader */
static int create_inter_buf (LX_AUD_BUF_MEM_CFG_S_T * buf_cfg)
{
    int ret = 0;
    UINT32 auiIndexCount = 0, MaxAccessSize = 0;
    UINT32 structSize;
    bool buffer_writer;

    switch (buf_cfg->bufType)
    {
        case AUD_BUFFER_TYPE_CPB:
            auiIndexCount = CPB_AUI_INDEX_COUNT;
            if (gKdrvMS12Certi == TRUE)
                MaxAccessSize = MS12_CERTI_CPB_MAX_ACCESS_SIZE;
            else
                MaxAccessSize = CPB_MAX_ACCESS_SIZE;
            buffer_writer = TRUE;
            break;
        case AUD_BUFFER_TYPE_DPB:
            auiIndexCount = DPB_AUI_INDEX_COUNT;
            MaxAccessSize = DPB_MAX_ACCESS_SIZE;
            buffer_writer = TRUE;
            break;
        case AUD_BUFFER_TYPE_MPB:
            auiIndexCount = MPB_AUI_INDEX_COUNT;
            MaxAccessSize = MPB_MAX_ACCESS_SIZE;
            buffer_writer = TRUE;
            break;
        case AUD_BUFFER_TYPE_IEC:
            auiIndexCount = IEC_AUI_INDEX_COUNT;
            MaxAccessSize = IEC_MAX_ACCESS_SIZE;
            buffer_writer = TRUE;
            break;
        case AUD_BUFFER_TYPE_CAPB:
            auiIndexCount = CAPB_AUI_INDEX_COUNT;
            MaxAccessSize = CAPB_MAX_ACCESS_SIZE;
            buffer_writer = FALSE;
            break;
        case AUD_BUFFER_TYPE_ENC:
            auiIndexCount = MCB_AUI_INDEX_COUNT;
            MaxAccessSize = MCB_MAX_ACCESS_SIZE;
            buffer_writer = FALSE;
            break;
        case AUD_BUFFER_TYPE_PRB:
            auiIndexCount = PRB_AUI_INDEX_COUNT;
            MaxAccessSize = PRB_MAX_ACCESS_SIZE;
            buffer_writer = FALSE;
            break;
        default:
            error ("unknown buffer type. %d\n", buf_cfg->bufType);
            return -1;
    }

    info ("create buffer, %s, for %s\n", buf_cfg->MemName, buffer_writer ? "writer" : "reader");

    if (buffer_writer)
        //writer
        buf_cfg->buf = kzalloc (InterBufWriter_GetStructSize (), GFP_KERNEL);
    else
        //reader
        buf_cfg->buf = kzalloc (InterBufReader_GetStructSize (), GFP_KERNEL);
    if (!buf_cfg->buf)
    {
        error ("no writer/monitor structure\n");
        return WRITER_RET_ERROR;
    }

    structSize = CommonBuffer_GetStructSize (auiIndexCount);

    /* map memory */
    buf_cfg->pMemVirBase = vmap_phys (buf_cfg->MemPhyBase, buf_cfg->MemSize);
    if (buf_cfg->pMemVirBase == NULL)
    {
        error ("%s Virtual address ERR!", buf_cfg->MemName);
        kfree (buf_cfg->buf);
        return -ENOMEM;
    }
    info ("vaddr %p for %s\n", buf_cfg->pMemVirBase, buf_cfg->MemName);

    //Set a memory address for CPU and DSP
    buf_cfg->Adap.pfnInvalidate = ARM_DCache_Invalidate;
    buf_cfg->Adap.pfnWriteback = ARM_DCache_Writeback;

    buf_cfg->buf->commonBuf = buf_cfg->pMemVirBase;
    buf_cfg->buf->data = ((void *) buf_cfg->buf->commonBuf) + structSize;
    buf_cfg->buf->adap = (void *) &buf_cfg->Adap;

    //Create buffer for mixer
    ret =
        CommonBuffer_Create (buf_cfg->MemSize - structSize, MaxAccessSize, auiIndexCount,
        buf_cfg->buf);
    if (ret != 0)
    {
        error ("ADEC Mix0 CommonBuffer_Create Error(ret = %d)!!!\n", ret);
        vunmap_phys (buf_cfg->pMemVirBase);
        kfree (buf_cfg->buf);
        return ret;
    }

    if (buffer_writer)
        ret = InterBufWriter_CreateFromCommonBufferUser ((void *) &buf_cfg->Adap,
            buf_cfg->buf->commonBuf, buf_cfg->buf->data, buf_cfg->mod_in, audio_aimc, buf_cfg->buf);
    else
        ret = InterBufReader_CreateFromCommonBuffer ((void *) &buf_cfg->Adap,
            buf_cfg->buf->commonBuf, buf_cfg->buf->data,
            buf_cfg->mod_out, audio_aimc, buf_cfg->buf);
    if (ret != 0)
    {
        error ("cannot create reader/writer %d\n", ret);
        vunmap_phys (buf_cfg->pMemVirBase);
        kfree (buf_cfg->buf);
        return ret;
    }
    buf_cfg->buf->parent = buf_cfg;
    buf_cfg->buf->offset = buf_cfg->buffer_offset;

    return ret;
}

static int destroy_inter_buf (LX_AUD_BUF_MEM_CFG_S_T * buf_cfg)
{
    info ("vaddr %p for %s\n", buf_cfg->pMemVirBase, buf_cfg->MemName);
    vunmap_phys (buf_cfg->pMemVirBase);
    buf_cfg->buf->unref (buf_cfg->buf);
    info ("destroy %s\n", buf_cfg->MemName);

    return 0;
}

static DEFINE_MUTEX (infos_lock);
static struct buffer_info
{
    enum aud_buffer_type type;
    int size;
    const char *name;
    enum buf_poll poll;

    unsigned int count;
} buffer_infos[] =
{
    /* *INDENT-OFF* */
    { AUD_BUFFER_TYPE_CPB,  0x040000, "cpb", poll_out, },
    { AUD_BUFFER_TYPE_DPB,  0x100000, "dpb", poll_out, },
    { AUD_BUFFER_TYPE_MPB,  0x040000, "mpb", poll_out, },
    { AUD_BUFFER_TYPE_IEC,  0x080000, "iec", poll_no , },
    { AUD_BUFFER_TYPE_CAPB, 0x040000, "cap", poll_in , },
    { AUD_BUFFER_TYPE_ENC , 0x040000, "enc", poll_no , },
    { AUD_BUFFER_TYPE_PRB , 0x040000, "prb", poll_no , },
    /* *INDENT-ON* */
};

static LIST_HEAD (shared_buffers);
static phys_addr_t shared_buffer_start;
static int shared_buffer_size;
static DEFINE_MUTEX (shared_buffers_lock);

void *aud_phybuf_search (unsigned int offset, phys_addr_t * phys, unsigned int *size)
{
    struct aud_buf_cfg *cfg;

    mutex_lock (&shared_buffers_lock);
    list_for_each_entry (cfg, &shared_buffers, shared_buffer_list)
    {
        if (cfg->buffer_offset == offset)
        {
            if (phys)
                *phys = cfg->MemPhyBase;
            if (size)
                *size = cfg->MemSize;

            mutex_unlock (&shared_buffers_lock);
            return cfg->pMemVirBase;
        }
    }
    mutex_unlock (&shared_buffers_lock);

    error ("unknown buffer offset. 0x%x\n", offset);
    return NULL;
}

EXPORT_SYMBOL (aud_phybuf_search);

LX_AUD_BUF_MEM_CFG_S_T *AUDIO_AllocBufferCfg (AUD_BUFFER_TYPE_T bufType,
    unsigned int mod_out, unsigned int mod_in)
{
    LX_AUD_BUF_MEM_CFG_S_T *buf_cfg = NULL;
    SINT32 i = 0;
    struct buffer_info *buf_info;

    /* search buffer info */
    buf_info = NULL;
    for (i = 0; i < ARRAY_SIZE (buffer_infos); i++)
    {
        if (buffer_infos[i].type == bufType)
        {
            buf_info = buffer_infos + i;
            break;
        }
    }
    if (i == ARRAY_SIZE (buffer_infos))
    {
        error ("no buffer for %d\n", bufType);
        return NULL;
    }

    /* allocate memory */
    buf_cfg = kzalloc (sizeof (*buf_cfg), GFP_KERNEL);
    if (!buf_cfg)
    {
        error ("no mem for %s\n", buf_info->name);
        return NULL;
    }
    buf_cfg->bufType = bufType;
    buf_cfg->MemSize = buf_info->size;
    buf_cfg->poll = buf_info->poll;
    buf_cfg->mod_out = mod_out;
    buf_cfg->mod_in = mod_in;
    snprintf (buf_cfg->MemName, sizeof (buf_cfg->MemName), "%s%d", buf_info->name, buf_info->count);

    /* allocate physical memory */
    buf_cfg->MemPhyBase = hma_alloc_user ("audio_buffer", buf_info->size, 0x1000, buf_cfg->MemName);
    if (!buf_cfg->MemPhyBase)
    {
        error ("no physical memory for %s\n", buf_cfg->MemName);
        kfree (buf_cfg);
        return NULL;
    }

    /* add to shared_buffers */
    mutex_lock (&shared_buffers_lock);
    if (!shared_buffer_start)
    {
        hma_pool_info ("audio_buffer", &shared_buffer_start, &shared_buffer_size);
        info ("audio_buffer start %pap, size %x\n", &shared_buffer_start, shared_buffer_size);
    }

    buf_cfg->buffer_offset = buf_cfg->MemPhyBase - AUDIO_GetMemBaseAddr ();
    buf_cfg->buffer_offset += 0x10000000;
    info ("buffer offset %x, phy %pap, start %pap\n",
        buf_cfg->buffer_offset, &buf_cfg->MemPhyBase, &shared_buffer_start);
    list_add (&buf_cfg->shared_buffer_list, &shared_buffers);
    mutex_unlock (&shared_buffers_lock);

    /* create inter buffer */
    info ("buffer allocate. %s\n", buf_cfg->MemName);
    if (create_inter_buf (buf_cfg) < 0)
    {
        error ("cannot create inter buffer for %s\n", buf_cfg->MemName);
        hma_free ("audio_buffer", buf_cfg->MemPhyBase);
        kfree (buf_cfg);
        return NULL;
    }

    mutex_lock (&infos_lock);
    buf_info->count++;
    mutex_unlock (&infos_lock);

    return buf_cfg;
}

void AUDIO_BufferCfgTrigger (LX_AUD_BUF_MEM_CFG_S_T * buf_cfg)
{
    if (buf_cfg->dev_info)
        wake_up_all (&buf_cfg->dev_info->buf_wq);
    if (buf_cfg->updated_work)
        queue_work (system_highpri_wq, buf_cfg->updated_work);
}

void AUDIO_FreeBufferCfg (LX_AUD_BUF_MEM_CFG_S_T * buf_cfg)
{
    int i;
    struct buffer_info *buf_info;

    if (buf_cfg == NULL)
    {
        error ("no buf_cfg\n");
        return;
    }

    /* search buffer info */
    buf_info = NULL;
    for (i = 0; i < ARRAY_SIZE (buffer_infos); i++)
    {
        if (buffer_infos[i].type == buf_cfg->bufType)
        {
            buf_info = buffer_infos + i;
            break;
        }
    }
    if (i == ARRAY_SIZE (buffer_infos))
    {
        error ("Oops. unknown buffer. %p\n", buf_cfg);
        error ("unknown buffer type. %d, %s\n", buf_cfg->bufType, buf_cfg->MemName);
        return;
    }

    /* remove from shared_buffers */
    mutex_lock (&shared_buffers_lock);
    list_del (&buf_cfg->shared_buffer_list);
    mutex_unlock (&shared_buffers_lock);

    if (buf_cfg->updated_work)
        flush_work (buf_cfg->updated_work);

    info ("free buffer, %s\n", buf_cfg->MemName);
    destroy_inter_buf (buf_cfg);
    hma_free ("audio_buffer", buf_cfg->MemPhyBase);
    kfree (buf_cfg);

    mutex_lock (&infos_lock);
    buf_info->count--;
    mutex_unlock (&infos_lock);

    return;
}


/**
 * show ioremap audio memory for debug
 * @see
*/
void AUDIO_ShowIoremap (void)
{
    AUD_KDRV_PRINTF ("\n");
}
