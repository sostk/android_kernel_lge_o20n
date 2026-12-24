/*
 * SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 * Copyright(c) 2013 by LG Electronics Inc.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <asm/io.h>
#include <sound/soc.h>

#include "logm.h"

#include "os_util.h"
#include "base_device.h"
#include "debug_util.h"

#include "audio_drv.h"
#include "audio_drv_master.h"
#include "audio_imc_func.h"
#include "audio_drv_hal.h"

#include "imc/cmd/module_cmd_capture.h"
#include "hma_alloc.h"

static logm_define (mix_cap, log_level_noti);

#define error(fmt,args...)      logm_error(mix_cap,fmt,##args)
#define warning(fmt,args...)    logm_warning(mix_cap,fmt,##args)
#define noti(fmt,args...)       logm_noti(mix_cap,fmt,##args)
#define info(fmt,args...)       logm_info(mix_cap,fmt,##args)
#define debug(fmt,args...)      logm_debug(mix_cap,fmt,##args)
#define trace(fmt,args...)      logm_trace(mix_cap,fmt,##args)

static unsigned int capture_source = ADEC_MODULE_MIX_0;
module_param (capture_source, int, 0644);

static char *mc_poolname = "audio_buffer";
module_param (mc_poolname, charp, 0644);

static unsigned int speaker_delay = 0;
module_param (speaker_delay, int, 0644);

extern void AUDIO_IMC_RemoveEvent (struct aud_dev_info *dev, UINT32 action_id);

struct mc_priv
{
    struct snd_pcm_substream *substream;

    struct aud_dev_info *alloc_dev_master;

    ADEC_MODULE_ID ModuleID_Capture;
    ADEC_MODULE_ID ModuleID_Mixer0;
    int is_connected;
    SINT32 event_id;

    phys_addr_t dma_addr;
    unsigned int dma_size;
    void *dma_vaddr;

    unsigned int wrOffset;
    unsigned int rdOffset;
};

#define PERIOD_SIZE             (256 /*sample */  * 2 /*channel */  * 4 /*byte */)

static struct snd_pcm_hardware mc_pcm_hardware = {
    .info = SNDRV_PCM_INFO_INTERLEAVED | SNDRV_PCM_INFO_MMAP,
    .formats = SNDRV_PCM_FMTBIT_S32_LE | SNDRV_PCM_FMTBIT_S16_LE,
    .rates = SNDRV_PCM_RATE_48000,
    .rate_min = 48000,
    .rate_max = 48000,
    .channels_min = 2,
    .channels_max = 8,
    .period_bytes_min = 256,
    .period_bytes_max = PERIOD_SIZE,
    .periods_min = 2,
    .periods_max = UINT_MAX,
    .buffer_bytes_max = PERIOD_SIZE * 64,
    .fifo_size = 4,
};

/**
 * callback function to update wrPrt
 * @see		_mc_connect().
 */
static int _mcCallBackUpdate (void *_param, int _paramLen, void *_cbParam)
{
    struct mc_priv *mc = _cbParam;

    int wrOffset = 0;

    debug ("got callback from");

    if (_param && _paramLen)
    {
        wrOffset = *(int *) _param;
        trace ("wrOffset is 0x%08x", wrOffset);
        mc->wrOffset = wrOffset;
        snd_pcm_period_elapsed (mc->substream);
    }

    return 0;
}

/* connect capture module to MIX_0 */
static int _mc_connect (struct mc_priv *mc, ADEC_MODULE_ID module_id)
{
    AUD_DEV_INFO_T *alloc_dev_master = mc->alloc_dev_master;
    ADEC_MODULE_ID ModuleID_Capture = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID ModuleID_Mixer0 = ADEC_MODULE_NOT_DEF;
    int ret = RET_OK;

    debug ("called");

    if (mc->is_connected == 1)
    {
        debug ("already connected.");
        goto exit;
    }

    ModuleID_Capture = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_CAPTURE, ADEC_CORE_DSP1, "capture");
    if (ModuleID_Capture == ADEC_MODULE_NOT_DEF)
    {
        error ("AUDIO_RM_AllocModule[%d] failed ", ADEC_MOD_TYPE_CAPTURE);
        ret = RET_ERROR;
        goto exit;
    }

    ModuleID_Mixer0 = module_id;
    ret =
        AUDIO_CM_ConnectModules (alloc_dev_master, ModuleID_Mixer0, ModuleID_Capture,
        AUD_BUFFER_TYPE_NONE);
    if (ret != RET_OK)
    {
        error ("AUDIO_CM_ConnectModules(0x%x,0x%x) failed(%d)!!!", ModuleID_Mixer0,
            ModuleID_Capture, ret);
        AUDIO_RM_RemoveModule (mc->alloc_dev_master, mc->ModuleID_Capture);
        goto exit;
    }

    mc->event_id = AUDIO_IMC_RegisterNamedEvent (mc->alloc_dev_master, mc, _mcCallBackUpdate,
        ModuleID_Capture, "update", IMC_ACTION_REPEAT);

    mc->ModuleID_Capture = ModuleID_Capture;
    mc->ModuleID_Mixer0 = ModuleID_Mixer0;
    mc->is_connected = true;

  exit:
    return ret;
}

static int _mc_disconnect (struct mc_priv *mc)
{
    int ret = RET_OK;

    debug ("called");
    if (mc->is_connected == false)
    {
        debug ("not connected.");
        goto exit;
    }

    AUDIO_IMC_RemoveEvent (mc->alloc_dev_master, mc->event_id);

    ret = AUDIO_CM_DisconnectModules (mc->ModuleID_Mixer0, mc->ModuleID_Capture);
    if (ret != RET_OK)
    {
        error ("AUDIO_CM_DisconnectModules(0x%x,0x%x) failed(%d)!!!", mc->ModuleID_Mixer0,
            mc->ModuleID_Capture, ret);
    }

    ret = AUDIO_RM_RemoveModule (mc->alloc_dev_master, mc->ModuleID_Capture);
    if (ret != RET_OK)
    {
        error ("AUDIO_RM_RemoveModule(0x%x) failed(%d)!!!", mc->ModuleID_Capture, ret);
    }
    mc->is_connected = false;

  exit:
    return ret;
}


static int mc_open (struct snd_pcm_substream *substream)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct mc_priv *mc;
    ADEC_MODULE_ID module_id = capture_source;
    int ret = RET_OK;

    debug ("called");
    info ("name %s", substream->name);
    info ("pcm name %s", substream->pcm->name);
    info ("pcm card name %s", substream->pcm->card->shortname);
    info ("cpu dai name %s -> %s", soc_pcm_rtd->cpu_dai->name, soc_pcm_rtd->codec_dai->name);

    snd_soc_set_runtime_hwparams (substream, &mc_pcm_hardware);

    mc = kzalloc (sizeof (struct mc_priv), GFP_KERNEL);
    if (!mc)
        return -ENOMEM;

    mc->alloc_dev_master = AUDIO_OpenMaster ();
    if (IS_ERR_OR_NULL (mc->alloc_dev_master))
    {
        kfree (mc);
        error ("AUDIO_OpenMaster is failed.");
        return -EIO;
    }

    mc->ModuleID_Capture = ADEC_MODULE_NOT_DEF;
    mc->ModuleID_Mixer0 = ADEC_MODULE_NOT_DEF;
    mc->is_connected = false;

    mc->substream = substream;

    dev_set_drvdata (soc_pcm_rtd->platform->dev, (void *) mc);

    if (!strcmp (soc_pcm_rtd->dai_link->name, "SoundEngineCapture"))
    {
        if (module_id == ADEC_MODULE_MIX_0)
        {
            module_id = ADEC_MODULE_OUT_PCM;
        }

        if (speaker_delay)
        {
            OutctrlCmdSetDelay setOutCtrlDelay = {
                .Fs = LX_AUD_SAMPLING_FREQ_48_KHZ,
                .Delay = speaker_delay,
            };

            AUDIO_IMC_SendCmdParam (OUTCTRL_CMD_SET_DELAY, ADEC_MODULE_OUT_CTRL_SPK,
                sizeof (OutctrlCmdSetDelay), &setOutCtrlDelay);
        }
    }
    else if (!strcmp (soc_pcm_rtd->dai_link->name, "BluetoothCapture"))
    {
        if (module_id == ADEC_MODULE_MIX_0)
        {
            module_id = ADEC_MODULE_PCMCVT_P10;
        }
    }

    // connect capture module to MIX_0 in DSP1
    ret = _mc_connect (mc, module_id);
    if (ret != RET_OK)
    {
        error ("Error in capture module create or connection.");
        AUDIO_CloseMaster (mc->alloc_dev_master);
        kfree (mc);
        return -EIO;
    }

    return 0;
}

static int mc_close (struct snd_pcm_substream *substream)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct mc_priv *mc = dev_get_drvdata (soc_pcm_rtd->platform->dev);
    int ret = RET_OK;

    debug ("called");

    // disconnect and remove capture module from MIX_0
    _mc_disconnect (mc);

    /* Close a Opened Master Device. */
    ret = AUDIO_CloseMaster (mc->alloc_dev_master);
    if (ret != RET_OK)
        error ("AUDIO_CloseMaster is failed. ret = %d", ret);

    kfree (mc);

    noti ("free mc done.");

    return 0;
}


static int mc_prepare (struct snd_pcm_substream *substream)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct mc_priv *mc = dev_get_drvdata (soc_pcm_rtd->platform->dev);
    CaptureCmdSetBuffer cmd = { };

    // send dma address to capture module
    cmd.buf_addr_p = AUDIO_GetLgbusAddr (mc->dma_addr);
    cmd.buf_size = snd_pcm_lib_buffer_bytes (substream);
    AUDIO_IMC_SendCmdParam (CAPTURE_CMD_SET_BUFFER, mc->ModuleID_Capture,
        sizeof (CaptureCmdSetBuffer), &cmd);

    //TODO: reset buffer.
    AUDIO_IMC_SendCmdParam (CAPTURE_CMD_RESET_BUFFER, mc->ModuleID_Capture, 0, NULL);

    info ("reset buffer done.");

    return 0;
}

static int mc_trigger (struct snd_pcm_substream *substream, int cmd)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct mc_priv *mc = dev_get_drvdata (soc_pcm_rtd->platform->dev);

    switch (cmd)
    {
        case SNDRV_PCM_TRIGGER_STOP:
            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, mc->ModuleID_Capture);
            info ("stop");
            break;

        case SNDRV_PCM_TRIGGER_START:
            AUDIO_IMC_SendCmd (ADEC_CMD_START, mc->ModuleID_Capture);
            info ("start");
            break;

        case SNDRV_PCM_TRIGGER_PAUSE_PUSH:
            info ("pause_push");
            break;

        case SNDRV_PCM_TRIGGER_PAUSE_RELEASE:
            info ("pause_release");
            break;

        case SNDRV_PCM_TRIGGER_SUSPEND:
            info ("suspend");
            break;

        case SNDRV_PCM_TRIGGER_RESUME:
            info ("resume");
            break;

        case SNDRV_PCM_TRIGGER_DRAIN:
            info ("drain");
            break;

        default:
            error ("unknown command. %d", cmd);
            return -EINVAL;
    }

    return 0;
}

static int mc_hw_params (struct snd_pcm_substream *substream, struct snd_pcm_hw_params *params)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct mc_priv *mc = dev_get_drvdata (soc_pcm_rtd->platform->dev);
    const struct snd_interval *intv;

    debug ("called");

    /* dma buffer */
    mc->dma_size = mc_pcm_hardware.buffer_bytes_max;
    mc->dma_addr = hma_alloc_user (mc_poolname, mc->dma_size, 1024, "cap_mix");
    if (!mc->dma_addr)
    {
        error ("no mem for dma");
        return -ENOMEM;
    }
    mc->dma_vaddr = hma_map (mc->dma_addr, mc->dma_size);
    if (!mc->dma_vaddr)
    {
        error ("cannot map dma buffer");
        hma_free (mc_poolname, mc->dma_addr);
        return -EIO;
    }
    info ("dma buffer %pap(0x%x), %p", &mc->dma_addr, mc->dma_size, mc->dma_vaddr);

    substream->dma_buffer.addr = mc->dma_addr;
    substream->dma_buffer.area = mc->dma_vaddr;
    substream->dma_buffer.bytes = mc->dma_size;

    info ("substream->dma_buffer.dev.type %d", substream->dma_buffer.dev.type);
    info ("substream->dma_buffer.dev.dev %p(%s)",
        substream->dma_buffer.dev.dev,
        substream->dma_buffer.dev.dev ? dev_name (substream->dma_buffer.dev.dev) : "NULL");
    info ("substream->dma_buffer.area %p", substream->dma_buffer.area);
    info ("substream->dma_buffer.addr %pad", &substream->dma_buffer.addr);
    info ("substream->dma_buffer.bytes %zu", substream->dma_buffer.bytes);
    info ("substream->dma_buffer.private_data %p", &substream->dma_buffer.private_data);

    intv = hw_param_interval_c (params, SNDRV_PCM_HW_PARAM_BUFFER_SIZE);
    info ("buffer_size min %d - max %d", intv->min, intv->max);

    snd_pcm_set_runtime_buffer (substream, &substream->dma_buffer);

    return 0;
}


static int mc_hw_free (struct snd_pcm_substream *substream)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct mc_priv *mc = dev_get_drvdata (soc_pcm_rtd->platform->dev);

    debug ("called");

    snd_pcm_set_runtime_buffer (substream, NULL);

    hma_unmap (mc->dma_vaddr);
    hma_free ((const char *) mc_poolname, mc->dma_addr);
    info ("hma free done");

    mc->dma_vaddr = NULL;
    mc->dma_addr = 0;

    info ("done");
    return 0;
}

static snd_pcm_uframes_t mc_pointer (struct snd_pcm_substream *substream)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct mc_priv *mc = dev_get_drvdata (soc_pcm_rtd->platform->dev);
    snd_pcm_uframes_t ret;
    unsigned int wrOffset = mc->wrOffset;

    if (wrOffset >= snd_pcm_lib_buffer_bytes (substream))
    {
        error ("wrong hardware pointer. hw_ptr 0x%x, dma_size 0x%x\n", wrOffset, mc->dma_size);
        wrOffset = 0;
    }

    ret = bytes_to_frames (substream->runtime, wrOffset);
    debug ("wrOffset 0x%05x, frames %4ld/%ld\n", wrOffset, ret, substream->runtime->buffer_size);

    return ret;
}

static int mc_mmap (struct snd_pcm_substream *substream, struct vm_area_struct *vma)
{
    int ret;

    debug ("called");
    vma->vm_flags |= VM_DONTEXPAND | VM_DONTDUMP;
    vma->vm_page_prot = pgprot_noncached (vma->vm_page_prot);

    ret = remap_pfn_range (vma, vma->vm_start,
        substream->dma_buffer.addr >> PAGE_SHIFT, vma->vm_end - vma->vm_start, vma->vm_page_prot);

    return ret;
}

static int mc_ack (struct snd_pcm_substream *substream)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct snd_pcm_runtime *runtime = substream->runtime;
    struct mc_priv *mc = dev_get_drvdata (soc_pcm_rtd->platform->dev);
    snd_pcm_sframes_t sw_ptr;

    debug ("called");

    sw_ptr = runtime->control->appl_ptr % runtime->buffer_size;
    mc->rdOffset = frames_to_bytes (substream->runtime, sw_ptr);
    debug ("rdOffset 0x%05x(%4ld)/%ld (buffered size %d)", mc->rdOffset, sw_ptr,
        runtime->buffer_size, (mc->wrOffset - mc->rdOffset));

    return 0;
}

static const struct snd_pcm_ops mc_pcm_ops = {
    .open = mc_open,
    .close = mc_close,
    .ioctl = snd_pcm_lib_ioctl,
    .prepare = mc_prepare,
    .trigger = mc_trigger,
    .hw_params = mc_hw_params,
    .hw_free = mc_hw_free,
    .pointer = mc_pointer,
    .mmap = mc_mmap,
    .ack = mc_ack,
};

static int mc_pcm_new (struct snd_soc_pcm_runtime *soc_pcm_rtd)
{
    debug ("called");
    info ("dai_link %p", soc_pcm_rtd->dai_link);
    if (soc_pcm_rtd->dai_link)
        info ("dai_link name %s(%s)", soc_pcm_rtd->dai_link->name,
            soc_pcm_rtd->dai_link->stream_name);
    info ("cpu_dai name %s(%p)", soc_pcm_rtd->cpu_dai->name,
        snd_soc_dai_get_drvdata (soc_pcm_rtd->cpu_dai));
    info ("codec_dai name %s", soc_pcm_rtd->codec_dai->name);
    info ("device name %s", dev_name (soc_pcm_rtd->dev));
    info ("card name %s", soc_pcm_rtd->card->name);

    return 0;
}

static void mc_pcm_free (struct snd_pcm *pcm)
{
    debug ("called");
}

static int mc_probe (struct snd_soc_platform *platform)
{
    struct platform_device *pdev = to_platform_device (platform->dev);

    info ("pdev name %s.%d", pdev->name, pdev->id);
    return 0;
}

static int mc_remove (struct snd_soc_platform *platform)
{
    debug ("called");

    return 0;
}


static const struct snd_soc_platform_driver mc_platform = {
    .probe = mc_probe,
    .remove = mc_remove,
    .pcm_new = mc_pcm_new,
    .pcm_free = mc_pcm_free,
    .ops = &mc_pcm_ops,
    .compr_ops = NULL,          //mc_compr_ops,
};

static int mc_dai_set_fmt (struct snd_soc_dai *dai, unsigned int fmt)
{
    debug ("called");
    return 0;
}

static int mc_dai_startup (struct snd_pcm_substream *substream, struct snd_soc_dai *dai)
{
    info ("dai name %s", dai->name);
    return 0;
}

static void mc_dai_shutdown (struct snd_pcm_substream *substream, struct snd_soc_dai *dai)
{
    info ("dai name %s", dai->name);
}

static int mc_dai_hw_params (struct snd_pcm_substream *substream,
    struct snd_pcm_hw_params *hw_params, struct snd_soc_dai *dai)
{
    debug ("called");
    return 0;
}

static int mc_dai_hw_free (struct snd_pcm_substream *substream, struct snd_soc_dai *dai)
{
    debug ("called");
    return 0;
}

static int mc_dai_prepare (struct snd_pcm_substream *substream, struct snd_soc_dai *dai)
{
    debug ("called");
    return 0;
}

static const struct snd_soc_dai_ops mc_dai_ops = {
    .set_fmt = mc_dai_set_fmt,
    .startup = mc_dai_startup,
    .shutdown = mc_dai_shutdown,
    .hw_params = mc_dai_hw_params,
    .hw_free = mc_dai_hw_free,
    .prepare = mc_dai_prepare,
};

static const struct snd_soc_component_driver mc_component = {
    .name = "lgsic-mc",
};

static struct snd_soc_dai_driver mc_dai[] = {
    {
            .name = "lgsic-mc",
            .id = 0,
            .capture = {
                    .channels_min = 2,
                    .channels_max = 8,
                    .rates = SNDRV_PCM_RATE_48000,
                    .formats = SNDRV_PCM_FMTBIT_S32_LE | SNDRV_PCM_FMTBIT_S16_LE,
                },
            .ops = &mc_dai_ops,
        },
};

static int pdev_probe (struct platform_device *pdev)
{
    int ret;

    info ("probe.. %s", pdev->name);

    ret = snd_soc_register_platform (&pdev->dev, &mc_platform);
    if (ret < 0)
    {
        error ("cannot register_platform(). %d", ret);
        return ret;
    }

    ret = snd_soc_register_component (&pdev->dev, &mc_component, mc_dai, ARRAY_SIZE (mc_dai));
    if (ret < 0)
    {
        error ("cannot register component. %d", ret);
        return ret;
    }

    return 0;
}

static int pdev_remove (struct platform_device *pdev)
{
    snd_soc_unregister_platform (&pdev->dev);

    info ("done.");
    return 0;
}

static struct platform_driver pdev_driver = {
    .driver = {
            .name = "lgsic-mc",
        },
    .probe = pdev_probe,
    .remove = pdev_remove,
};

module_platform_driver (pdev_driver);

MODULE_AUTHOR ("LGE");
MODULE_DESCRIPTION ("LG SIC Mixer Capture alsa driver");
MODULE_LICENSE ("GPL");
