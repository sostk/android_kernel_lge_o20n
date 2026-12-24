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
#include <sound/soc.h>

static int log_level = 4;
module_param (log_level, int, 0644);

#define trace(fmt,args...)	do{if (log_level >= 6) printk ("%s.%d: "fmt,__func__,__LINE__,##args);}while(0)
#define debug(fmt,args...)	do{if (log_level >= 5) printk ("%s.%d: "fmt,__func__,__LINE__,##args);}while(0)
#define info(fmt,args...)	do{if (log_level >= 4) printk ("%s.%d: "fmt,__func__,__LINE__,##args);}while(0)
#define noti(fmt,args...)	do{if (log_level >= 3) printk ("%s.%d: "fmt,__func__,__LINE__,##args);}while(0)
#define warn(fmt,args...)	do{if (log_level >= 2) printk ("%s.%d: "fmt,__func__,__LINE__,##args);}while(0)
#define error(fmt,args...)	do{if (log_level >= 1) printk ("%s.%d: "fmt,__func__,__LINE__,##args);}while(0)

struct snd_soc_dai_link lgsic_dai_link[] = {
    /* *INDENT-OFF* */
    {
        .name = "PDMMic",
        .stream_name = "WoV PDM Mic",
        .platform_name = "lgsic-pdm0",
        .cpu_name = "lgsic-pdm0",
        .cpu_dai_name = "lgsic-pdm0",
        .codec_dai_name = "snd-soc-dummy-dai",
        .codec_name = "snd-soc-dummy",
        .capture_only = true,
    },
    {
        .name = "SpeakerFeedback",
        .stream_name = "SpeakerFeedback",
        .platform_name = "lgsic-bc-sai0",
        .cpu_name = "lgsic-bc-sai0",
        .cpu_dai_name = "lgsic-bc-sai0",
        .codec_dai_name = "snd-soc-dummy-dai",
        .codec_name = "snd-soc-dummy",
        .capture_only = true,
    },
    {
        .name = "MixerCapture",
        .stream_name = "MixerCapture",
        .platform_name = "lgsic-mc",
        .cpu_name = "lgsic-mc",
        .cpu_dai_name = "lgsic-mc",
        .codec_dai_name = "snd-soc-dummy-dai",
        .codec_name = "snd-soc-dummy",
        .capture_only = true,
    },
    {
        .name = "SoundEngineCapture",
        .stream_name = "SoundEngineCapture",
        .platform_name = "lgsic-mc",
        .cpu_name = "lgsic-mc",
        .cpu_dai_name = "lgsic-mc",
        .codec_dai_name = "snd-soc-dummy-dai",
        .codec_name = "snd-soc-dummy",
        .capture_only = true,
    },
    {
        .name = "BluetoothCapture",
        .stream_name = "BluetoothCapture",
        .platform_name = "lgsic-mc",
        .cpu_name = "lgsic-mc",
        .cpu_dai_name = "lgsic-mc",
        .codec_dai_name = "snd-soc-dummy-dai",
        .codec_name = "snd-soc-dummy",
        .capture_only = true,
    },
    /* *INDENT-ON* */
};

static struct snd_soc_card card_data = {
    .name = "LGSIC",
    .owner = THIS_MODULE,
    .dai_link = lgsic_dai_link,
    .num_links = ARRAY_SIZE (lgsic_dai_link),
};

static int pdev_probe (struct platform_device *pdev)
{
    struct snd_soc_card *card = &card_data;
    int ret;

    info ("probe.. card..\n");

    card->dev = &pdev->dev;

    ret = snd_soc_register_card (card);
    if (ret < 0)
    {
        error ("cannot register_card(). %d\n", ret);
        return ret;
    }

    return 0;
}

static int pdev_remove (struct platform_device *pdev)
{
    struct snd_soc_card *card = platform_get_drvdata (pdev);

    snd_soc_unregister_card (card);

    info ("done.\n");
    return 0;
}

static struct platform_driver pdev_driver = {
    .driver = {
            .name = "lgsic-audio",
            .pm = &snd_soc_pm_ops,
        },
    .probe = pdev_probe,
    .remove = pdev_remove,
};

module_platform_driver (pdev_driver);

MODULE_AUTHOR ("LGE");
MODULE_DESCRIPTION ("LG SIC codec driver");
MODULE_LICENSE ("GPL");
