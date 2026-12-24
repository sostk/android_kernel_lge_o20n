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

static struct resource bc_res_sai0[] = {
    /* *INDENT-OFF* */
    DEFINE_RES_MEM_NAMED (0xf2203000, 0x0300, "reg"),
#ifdef CHIP_NAME_e60
    DEFINE_RES_NAMED (32+70, 1, "irq", IORESOURCE_IRQ | IORESOURCE_IRQ_HIGHLEVEL | IORESOURCE_IRQ_SHAREABLE),
#else
    DEFINE_RES_NAMED (32+127, 1, "irq", IORESOURCE_IRQ | IORESOURCE_IRQ_HIGHLEVEL | IORESOURCE_IRQ_SHAREABLE),
#endif
    /* *INDENT-ON* */
};

static struct resource pdm0_res[] = {
    /* *INDENT-OFF* */
    DEFINE_RES_MEM_NAMED (0xf2200000, 0x0200, "reg"),
#ifdef CHIP_NAME_e60
    DEFINE_RES_NAMED (32+67, 1, "irq", IORESOURCE_IRQ | IORESOURCE_IRQ_HIGHLEVEL | IORESOURCE_IRQ_SHAREABLE),
#else
    DEFINE_RES_NAMED (32+137, 1, "irq", IORESOURCE_IRQ | IORESOURCE_IRQ_HIGHLEVEL | IORESOURCE_IRQ_SHAREABLE),
#endif
    /* *INDENT-ON* */
};

static struct dev_info
{
    const char *name;
    const char *driver_name;
    int id;
    struct resource *res;
    int res_num;
    struct platform_device *pdev;
} devs[] =
{
    /* *INDENT-OFF* */
    { .name = "lgsic-bc-sai0", .driver_name = "lgsic-bc",   .id = -1, .res = bc_res_sai0, .res_num = ARRAY_SIZE (bc_res_sai0), },
    { .name = "lgsic-pdm0",    .driver_name = "lgsic-pdm",  .id = -1, .res = pdm0_res,    .res_num = ARRAY_SIZE (pdm0_res), },
    { .name = "lgsic-mc",      .driver_name = "lgsic-mc",   .id = -1, },
    { .name = "lgsic-audio",   .id = -1,},
    /* *INDENT-ON* */
};

static int __init init_lgsic (void)
{
    int ret = 0;
    int i;

    for (i = 0; i < ARRAY_SIZE (devs); i++)
    {
        struct dev_info *d = devs + i;

        d->pdev = platform_device_alloc (d->name, d->id);
        if (!d->pdev)
        {
            error ("no mem\n");
            ret = -ENOMEM;
            break;
        }

        d->pdev->driver_override = kstrdup (d->driver_name, GFP_KERNEL);

        if (d->res)
        {
            ret = platform_device_add_resources (d->pdev, d->res, d->res_num);
            if (ret < 0)
            {
                error ("cannot add resource.\n");
                break;
            }
        }

        ret = platform_device_add (d->pdev);
        if (ret)
        {
            error ("cannot add device. %s\n", d->name);
            break;
        }
    }

    return ret;
}

static void exit_lgsic (void)
{
    int i;

    for (i = 0; i < ARRAY_SIZE (devs); i++)
    {
        struct dev_info *d = devs + i;

        info ("unregister %s..\n", d->name);
        platform_device_unregister (d->pdev);
    }
}

module_init (init_lgsic);
module_exit (exit_lgsic);

MODULE_AUTHOR ("LGE");
MODULE_DESCRIPTION ("LG SIC codec driver");
MODULE_LICENSE ("GPL");
