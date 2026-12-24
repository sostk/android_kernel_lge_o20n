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
#include <linux/dma-mapping.h>
#include <asm/io.h>
#include <asm/cacheflush.h>
#include <sound/soc.h>

#include "audio_drv_hal.h"
#include "hma_alloc.h"
#include "log.h"

logm_define (aud_bc, log_level_noti);
#define trace(fmt,args...)	logm_trace(aud_bc,fmt,##args)
#define debug(fmt,args...)	logm_debug(aud_bc,fmt,##args)
#define info(fmt,args...)	logm_info(aud_bc,fmt,##args)
#define noti(fmt,args...)	logm_noti(aud_bc,fmt,##args)
#define warn(fmt,args...)	logm_warning(aud_bc,fmt,##args)
#define error(fmt,args...)	logm_error(aud_bc,fmt,##args)

static char *bc_poolname = "audio_buffer";
module_param (bc_poolname, charp, 0644);

struct bc_priv
{
    struct snd_pcm_substream *substream;

    volatile uint32_t *reg;

    phys_addr_t dma_addr;
    unsigned int dma_size;
    void *dma_vaddr;
    int wr_off;

    int irq_num;

    uint32_t flags;
#define FLAG_OUTPUT     (1<<0)
};

#define reg_intmask(p)          ((p)->reg[0x06c/4])
#define reg_intclear(p)         ((p)->reg[0x070/4])
#define reg_intdir(p)           ((p)->reg[0x074/4])

#ifdef CHIP_NAME_o20
#define reg_ctrl(p)             ((p)->reg[0x200/4])
#define reg_enablehw(p)         ((p)->reg[0x204/4])
#define reg_swreset(p)          ((p)->reg[0x20c/4])
#define reg_start(p)            ((p)->reg[0x210/4])
#define reg_end(p)              ((p)->reg[0x214/4])
#define reg_swupdated(p)        ((p)->reg[0x218/4])
#define reg_afull(p)            ((p)->reg[0x21c/4])
#define reg_unitsize(p)         ((p)->reg[0x220/4])
#define reg_inten(p)            ((p)->reg[0x224/4])
#define reg_datafmt(p)          ((p)->reg[0x228/4])
#define reg_hwupdated(p)        ((p)->reg[0x22c/4])
#define reg_readstatus(p)       ((p)->reg[0x230/4])
#else
#define reg_ctrl(p)             ((p)->reg[0x200/4])
#define reg_enablehw(p)         ((p)->reg[0x204/4])
#define reg_swreset(p)          ((p)->reg[0x304/4])
#define reg_inten(p)            ((p)->reg[0x314/4])
#define reg_readstatus(p)       ((p)->reg[0x320/4])
#define reg_datafmt(p)          ((p)->reg[0x324/4])
#define reg_start(p)            ((p)->reg[0x330/4])
#define reg_end(p)              ((p)->reg[0x334/4])
#define reg_hwupdated(p)        ((p)->reg[0x338/4])
#define reg_swupdated(p)        ((p)->reg[0x33c/4])
#define reg_afull(p)            ((p)->reg[0x340/4])
#define reg_unitsize(p)         ((p)->reg[0x344/4])
#endif
#define PERIOD_SIZE             (256 /*sample */  * 8 /*channel */  * 4 /*byte */)

static struct snd_pcm_hardware bc_pcm_hardware = {
    .info = SNDRV_PCM_INFO_INTERLEAVED | SNDRV_PCM_INFO_MMAP,
    .formats = SNDRV_PCM_FMTBIT_S32_LE,
    .rates = SNDRV_PCM_RATE_48000,
    .rate_min = 48000,
    .rate_max = 48000,
    .channels_min = 8,
    .channels_max = 8,
    .period_bytes_min = PERIOD_SIZE,
    .period_bytes_max = PERIOD_SIZE,
    .periods_min = 2,
    .periods_max = UINT_MAX,
    .buffer_bytes_max = 8 /* ch */  * 4 /* sample size */  * 256 * 32,
    .fifo_size = 4,
};

static irqreturn_t handle_irq (int irq, void *dev)
{
    struct bc_priv *p = dev;
    uint32_t wr_offset = reg_hwupdated (p) - AUDIO_GetLgbusAddr (p->dma_addr);

    debug ("irq %d\n", irq);

    if (p->wr_off < wr_offset)
    {
        __dma_map_area (p->dma_vaddr + p->wr_off, wr_offset - p->wr_off, DMA_FROM_DEVICE);
    }
    else
    {
        __dma_map_area (p->dma_vaddr + p->wr_off, p->dma_size - p->wr_off, DMA_FROM_DEVICE);
        __dma_map_area (p->dma_vaddr, wr_offset, DMA_FROM_DEVICE);
    }

    p->wr_off = wr_offset;

    reg_intclear (p) = 1;

    snd_pcm_period_elapsed (p->substream);

    return IRQ_HANDLED;
}

static int bc_open (struct snd_pcm_substream *substream)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct bc_priv *p = dev_get_drvdata (soc_pcm_rtd->platform->dev);
    int ret;

    info ("\n");
    info ("name %s\n", substream->name);
    info ("pcm name %s\n", substream->pcm->name);
    info ("pcm card name %s\n", substream->pcm->card->shortname);
    info ("cpu dai name %s -> %s\n", soc_pcm_rtd->cpu_dai->name, soc_pcm_rtd->codec_dai->name);
    info ("reg %p\n", p->reg);
    info ("irq %d\n", p->irq_num);

    snd_soc_set_runtime_hwparams (substream, &bc_pcm_hardware);

    reg_intmask (p) = 0;
    reg_intdir (p) = 3;
    reg_inten (p) = 1;
    p->substream = substream;
    ret =
        request_irq (p->irq_num, handle_irq, IRQF_SHARED | IRQF_TRIGGER_HIGH,
        soc_pcm_rtd->cpu_dai->name, p);
    if (ret < 0)
    {
        error ("cannot register irq. %d\n", p->irq_num);
        return ret;
    }

    return 0;
}

static int bc_close (struct snd_pcm_substream *substream)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct bc_priv *p = dev_get_drvdata (soc_pcm_rtd->platform->dev);

    info ("\n");
    reg_inten (p) = 0;
    free_irq (p->irq_num, p);
    return 0;
}

static int bc_hw_params (struct snd_pcm_substream *substream, struct snd_pcm_hw_params *params)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct bc_priv *p = dev_get_drvdata (soc_pcm_rtd->platform->dev);
    const struct snd_interval *intv;

    /* dma buffer */
    p->dma_size = bc_pcm_hardware.buffer_bytes_max;
    p->dma_addr = hma_alloc_user (bc_poolname, p->dma_size, 1024, "cap_spk");
    if (!p->dma_addr)
    {
        error ("no mem for dma\n");
        return -ENOMEM;
    }
    p->dma_vaddr = hma_map_cache (p->dma_addr, p->dma_size);
    if (!p->dma_vaddr)
    {
        error ("cannot map dma buffer\n");
        hma_free (bc_poolname, p->dma_addr);
        return -EIO;
    }

    substream->dma_buffer.addr = p->dma_addr;
    substream->dma_buffer.area = p->dma_vaddr;
    substream->dma_buffer.bytes = p->dma_size;

    info ("\n");
    info ("substream->dma_buffer.dev.type %d\n", substream->dma_buffer.dev.type);
    info ("substream->dma_buffer.dev.dev %p(%s)\n",
        substream->dma_buffer.dev.dev,
        substream->dma_buffer.dev.dev ? dev_name (substream->dma_buffer.dev.dev) : "NULL");
    info ("substream->dma_buffer.area %p\n", substream->dma_buffer.area);
    info ("substream->dma_buffer.addr %pad\n", &substream->dma_buffer.addr);
    info ("substream->dma_buffer.bytes %zu\n", substream->dma_buffer.bytes);
    info ("substream->dma_buffer.private_data %p\n", &substream->dma_buffer.private_data);

    intv = hw_param_interval_c (params, SNDRV_PCM_HW_PARAM_BUFFER_SIZE);
    info ("buffer_size min %d - max %d\n", intv->min, intv->max);

    snd_pcm_set_runtime_buffer (substream, &substream->dma_buffer);

    return 0;
}

static int bc_hw_free (struct snd_pcm_substream *substream)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct bc_priv *p = dev_get_drvdata (soc_pcm_rtd->platform->dev);

    info ("\n");
    snd_pcm_set_runtime_buffer (substream, NULL);

    hma_unmap (p->dma_vaddr);
    hma_free (bc_poolname, p->dma_addr);

    return 0;
}

static int bc_hw_init (struct bc_priv *p, unsigned int bc_buffer_size)
{
    /* wait hardware busy */
    while (reg_readstatus (p));

    /* reset hardware ant configure */
    reg_swreset (p) = 1;

    reg_ctrl (p) = 0x03;
    reg_datafmt (p) = 0x3;

    reg_unitsize (p) = PERIOD_SIZE;
    reg_afull (p) = 0;

    reg_start (p) = AUDIO_GetLgbusAddr (p->dma_addr);
    reg_end (p) = AUDIO_GetLgbusAddr (p->dma_addr) + bc_buffer_size;
    //reg_hwupdated (p) = AUDIO_GetLgbusAddr (p->dma_addr);
    reg_swupdated (p) = AUDIO_GetLgbusAddr (p->dma_addr);

    reg_swreset (p) = 0;

    p->wr_off = 0;

    return 0;
}

static int bc_prepare (struct snd_pcm_substream *substream)
{
    struct snd_pcm_runtime *runtime = substream->runtime;
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct bc_priv *p = dev_get_drvdata (soc_pcm_rtd->platform->dev);

    info ("buffer_size %lu(%zd)\n", runtime->buffer_size, frames_to_bytes (runtime,
            runtime->buffer_size));

    bc_hw_init (p, frames_to_bytes (runtime, runtime->buffer_size));

    return 0;
}

static int bc_trigger (struct snd_pcm_substream *substream, int cmd)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct bc_priv *p = dev_get_drvdata (soc_pcm_rtd->platform->dev);

    info ("\n");
    switch (cmd)
    {
        case SNDRV_PCM_TRIGGER_STOP:
            info ("stop\n");
            reg_enablehw (p) = 0;
            break;

        case SNDRV_PCM_TRIGGER_START:
            info ("start\n");
            reg_enablehw (p) = 1;
            break;

        case SNDRV_PCM_TRIGGER_PAUSE_PUSH:
            info ("pause_push\n");
            break;

        case SNDRV_PCM_TRIGGER_PAUSE_RELEASE:
            info ("pause_release\n");
            break;

        case SNDRV_PCM_TRIGGER_SUSPEND:
            info ("suspend\n");
            break;

        case SNDRV_PCM_TRIGGER_RESUME:
            info ("resume\n");
            break;

        case SNDRV_PCM_TRIGGER_DRAIN:
            info ("drain\n");
            break;

        default:
            error ("unknown command. %d\n", cmd);
            return -EINVAL;
    }

    return 0;
}

static snd_pcm_uframes_t bc_pointer (struct snd_pcm_substream *substream)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct bc_priv *p = dev_get_drvdata (soc_pcm_rtd->platform->dev);
    uint32_t hw_ptr;
    snd_pcm_uframes_t ret;

    hw_ptr = reg_hwupdated (p) - AUDIO_GetLgbusAddr (p->dma_addr);
    if (hw_ptr > p->dma_size)
    {
        error ("wrong hardware pointer. hw_ptr 0x%x, dma_size 0x%x\n", hw_ptr, p->dma_size);
        hw_ptr = 0;
    }

    ret = bytes_to_frames (substream->runtime, hw_ptr);
    debug ("hw_ptr 0x%05x, frames %4ld/%ld\n", hw_ptr, ret, substream->runtime->buffer_size);

    return ret;
}

static int bc_mmap (struct snd_pcm_substream *substream, struct vm_area_struct *vma)
{
    int ret;

    info ("\n");
    vma->vm_flags |= VM_DONTEXPAND | VM_DONTDUMP;

    ret = remap_pfn_range (vma, vma->vm_start,
        substream->dma_buffer.addr >> PAGE_SHIFT, vma->vm_end - vma->vm_start, vma->vm_page_prot);

    return ret;
}

static int bc_ack (struct snd_pcm_substream *substream)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct snd_pcm_runtime *runtime = substream->runtime;
    struct bc_priv *p = dev_get_drvdata (soc_pcm_rtd->platform->dev);
    snd_pcm_sframes_t sw_ptr;

    sw_ptr = runtime->control->appl_ptr % runtime->buffer_size;
    debug ("sw_ptr %4ld/%ld\n", sw_ptr, runtime->buffer_size);

    reg_swupdated (p) =
        (uint32_t) (AUDIO_GetLgbusAddr (p->dma_addr) + frames_to_bytes (runtime, sw_ptr));

    return 0;
}

static const struct snd_pcm_ops bc_pcm_ops = {
    .open = bc_open,
    .close = bc_close,
    .ioctl = snd_pcm_lib_ioctl,
    .hw_params = bc_hw_params,
    .hw_free = bc_hw_free,
    .prepare = bc_prepare,
    .trigger = bc_trigger,
    .pointer = bc_pointer,
    .mmap = bc_mmap,
    .ack = bc_ack,
};

static int bc_pcm_new (struct snd_soc_pcm_runtime *soc_pcm_rtd)
{
    info ("\n");
    info ("dai_link %p\n", soc_pcm_rtd->dai_link);
    if (soc_pcm_rtd->dai_link)
        info ("dai_link name %s(%s)\n", soc_pcm_rtd->dai_link->name,
            soc_pcm_rtd->dai_link->stream_name);
    info ("cpu_dai name %s(%p)\n", soc_pcm_rtd->cpu_dai->name,
        snd_soc_dai_get_drvdata (soc_pcm_rtd->cpu_dai));
    info ("codec_dai name %s\n", soc_pcm_rtd->codec_dai->name);
    info ("device name %s\n", dev_name (soc_pcm_rtd->dev));
    info ("card name %s\n", soc_pcm_rtd->card->name);

    return 0;
}

static void bc_pcm_free (struct snd_pcm *pcm)
{
    info ("\n");
}

static int bc_probe (struct snd_soc_platform *platform)
{
    struct platform_device *pdev = to_platform_device (platform->dev);
    struct resource *res;
    struct bc_priv *p;
    int size;

    info ("pdev name %s.%d\n", pdev->name, pdev->id);

    p = kzalloc (sizeof (struct bc_priv), GFP_KERNEL);
    if (!p)
        return -ENOMEM;

    p->irq_num = platform_get_irq (pdev, 0);
    info ("irq %d\n", p->irq_num);

    res = platform_get_resource_byname (pdev, IORESOURCE_DMA, "output");
    if (res)
        p->flags |= FLAG_OUTPUT;
    info ("direction %sput\n", p->flags & FLAG_OUTPUT ? "out" : "in");

    /* register mapping */
    res = platform_get_resource_byname (pdev, IORESOURCE_MEM, "reg");
    if (!res)
    {
        error ("no \"reg\" resource\n");
        return -EINVAL;
    }
    info ("reg start %pap -> %pap\n", &res->start, &res->end);
    size = res->end - res->start + 1;
    p->reg = ioremap (res->start, size);
    if (!p->reg)
    {
        error ("cannot remap reg. %pap(0x%x)\n", &res->start, size);
        return -EIO;
    }
    info ("reg %p\n", p->reg);

    dev_set_drvdata (&pdev->dev, p);

    return 0;
}

static int bc_remove (struct snd_soc_platform *platform)
{
    struct bc_priv *p = dev_get_drvdata (platform->dev);

    info ("\n");

    iounmap (p->reg);

    kfree (p);
    info ("\n");

    return 0;
}


static const struct snd_soc_platform_driver bc_platform = {
    .probe = bc_probe,
    .remove = bc_remove,
    .pcm_new = bc_pcm_new,
    .pcm_free = bc_pcm_free,
    .ops = &bc_pcm_ops,
    .compr_ops = NULL,          //bc_compr_ops,
};

static int bc_dai_set_fmt (struct snd_soc_dai *dai, unsigned int fmt)
{
    info ("\n");
    return 0;
}

static int bc_dai_startup (struct snd_pcm_substream *substream, struct snd_soc_dai *dai)
{
    info ("dai name %s\n", dai->name);
    return 0;
}

static void bc_dai_shutdown (struct snd_pcm_substream *substream, struct snd_soc_dai *dai)
{
    info ("dai name %s\n", dai->name);
}

static int bc_dai_hw_params (struct snd_pcm_substream *substream,
    struct snd_pcm_hw_params *hw_params, struct snd_soc_dai *dai)
{
    info ("\n");
    return 0;
}

static int bc_dai_hw_free (struct snd_pcm_substream *substream, struct snd_soc_dai *dai)
{
    info ("\n");
    return 0;
}

static int bc_dai_prepare (struct snd_pcm_substream *substream, struct snd_soc_dai *dai)
{
    info ("\n");
    return 0;
}

static const struct snd_soc_dai_ops bc_dai_ops = {
    .set_fmt = bc_dai_set_fmt,
    .startup = bc_dai_startup,
    .shutdown = bc_dai_shutdown,
    .hw_params = bc_dai_hw_params,
    .hw_free = bc_dai_hw_free,
    .prepare = bc_dai_prepare,
};

static const struct snd_soc_component_driver bc_component = {
    .name = "lgsic-bc",
};

static struct snd_soc_dai_driver bc_dai[] = {
    {
            .name = "lgsic-bc",
            .id = 0,
            .capture = {
                    .channels_min = 8,
                    .channels_max = 8,
                    .rates = SNDRV_PCM_RATE_48000,
                    .formats = SNDRV_PCM_FMTBIT_S32_LE,
                },
            .ops = &bc_dai_ops,
        },
};

static int pdev_probe (struct platform_device *pdev)
{
    int ret;

    info ("probe.. %s\n", pdev->name);

    ret = snd_soc_register_platform (&pdev->dev, &bc_platform);
    if (ret < 0)
    {
        error ("cannot register_platform(). %d\n", ret);
        return ret;
    }

    ret = snd_soc_register_component (&pdev->dev, &bc_component, bc_dai, ARRAY_SIZE (bc_dai));
    if (ret < 0)
    {
        error ("cannot register component. %d\n", ret);
        return ret;
    }

    return 0;
}

static int pdev_remove (struct platform_device *pdev)
{
    snd_soc_unregister_platform (&pdev->dev);

    info ("done.\n");
    return 0;
}

static struct platform_driver pdev_driver = {
    .driver = {
            .name = "lgsic-bc",
        },
    .probe = pdev_probe,
    .remove = pdev_remove,
};

module_platform_driver (pdev_driver);

MODULE_AUTHOR ("LGE");
MODULE_DESCRIPTION ("LG SIC BC alsa driver");
MODULE_LICENSE ("GPL");
