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

/** @file
 *
 *  TE(Transport Engine) Driver
 *
 *  @author	Kyungseok Hyun (ks.hyun@lge.com)
 *  @version	1.0
 *  @date		2015-02-27
 *  @note		Additional information.
 */

#include <linux/platform_device.h>

#include "base_device.h"
#include "te_impl.h"
#include "te_drv.h"

struct sub_module {
	const char *name;
	int (*init)(void);
	void (*exit)(void);
};

int g_te_debug_fd = -1;

// sub modules
extern int sdec_module_init(void);
extern int pvr_module_init(void);
extern int ciplus_module_init(void);
extern int atsc3_module_init(void);
extern int arib2_module_init(void);
extern int lxdvb_module_init(void);
extern int ci_module_init(void);
extern int sci_module_init(void);
extern int crypto_module_init(void);
extern int ci20_module_init(void);

extern void sdec_module_exit(void);
extern void pvr_module_exit(void);
extern void ciplus_module_exit(void);
extern void atsc3_module_exit(void);
extern void arib2_module_exit(void);
extern void lxdvb_module_exit(void);
extern void ci_module_exit(void);
extern void sci_module_exit(void);
extern void crypto_module_exit(void);
extern void ci20_module_exit(void);

static const struct sub_module sub_modules[] = {
#ifdef CONFIG_TE_CRYPTO
	{"CRYPTO", crypto_module_init, crypto_module_exit},
#endif
#ifdef INCLUDE_KDRV_SDEC
	{"SDEC", sdec_module_init, sdec_module_exit},
#endif
#ifdef INCLUDE_KDRV_PVR
	{"PVR", pvr_module_init, pvr_module_exit},
#endif
#ifdef INCLUDE_KDRV_SCI
	{"SCI", sci_module_init, sci_module_exit},
#endif
#ifdef INCLUDE_KDRV_CI
	{"CI", ci_module_init, ci_module_exit},
#endif
#ifdef INCLUDE_KDRV_CIPLUS
	{"CIPLUS", ciplus_module_init, ciplus_module_exit},
#endif
#ifdef INCLUDE_KDRV_ATSC3
	{"ATSC3", atsc3_module_init, atsc3_module_exit},
#endif
#ifdef INCLUDE_KDRV_ARIB2
	{"ARIB2", arib2_module_init, arib2_module_exit},
#endif
#ifdef INCLUDE_KDRV_CI20
	{"CI20", ci20_module_init, ci20_module_exit},
#endif
#ifdef CONFIG_TE_DVB
	{"DVB", lxdvb_module_init, lxdvb_module_exit},
#endif
};

static void init_logm(void)
{
	if (g_te_debug_fd == -1) {
		g_te_debug_fd = LOGM_ObjRegister(TE_MODULE);
		LOGM_ObjBitMaskEnable(g_te_debug_fd, LOG_LEVEL_ERROR);
		LOGM_ObjBitMaskEnable(g_te_debug_fd, LOG_LEVEL_WARNING);
		LOGM_ObjBitMaskEnable(g_te_debug_fd, LOG_LEVEL_NOTI);

		LOGM_ObjBitMaskEnable(g_te_debug_fd, LOG_LEVEL_MCU);

		LOGM_RegBitName(g_te_debug_fd, LOG_LEVEL_MEM, "MEM");
		LOGM_RegBitName(g_te_debug_fd, LOG_LEVEL_MCU, "MCU");
		LOGM_RegBitName(g_te_debug_fd, LOG_LEVEL_IPC, "IPC");
	}
}

static int init_sub_modules(void)
{
	int i, rc;

	for (i = 0; i < ARRAY_SIZE(sub_modules); i++) {
		const struct sub_module *m = &sub_modules[i];

		rc = m->init();
		if (rc) {
			log_error("'%s' module init failed\n", m->name);
			return rc;
		}
	}

	return 0;
}

static void exit_sub_modules(void)
{
	int i;

	for (i = ARRAY_SIZE(sub_modules); i > 0; i--) {
		const struct sub_module *m = &sub_modules[i - 1];
		m->exit();
	}
}

static int suspend(struct platform_device *pdev, pm_message_t state)
{
	int ret;
	struct te_device *dev = platform_get_drvdata(pdev);

	printk("TE - suspend BEGIN\n");

	ret = te_device_suspend(dev);
	if (ret) {
		printk("TE - suspend failed\n");
		return ret;
	}

	printk("TE - suspend END\n");

	return 0;
}

static int resume(struct platform_device *pdev)
{
	int ret;
	struct te_device *dev = platform_get_drvdata(pdev);

	printk("TE - resume BEGIN\n");

	ret = te_device_resume(dev);
	if (ret) {
		printk("TE - resume failed\n");
		return ret;
	}

	printk("TE - resume OK\n");

	return 0;
}

static char *devnode_callback(struct device *dev, umode_t *mode)
{
	return kasprintf(GFP_KERNEL, "lg/%s", dev_name(dev));
}

static int register_dev_node(struct te_device *dev)
{
	int ret;

	dev->class = class_create(THIS_MODULE, "te");
	if (IS_ERR(dev->class)) {
		log_error("class_create failed\n");
		return PTR_ERR(dev->class);
	}
	dev->class->devnode = devnode_callback;

	dev->devt = MKDEV(TE_MAJOR, 0);
	ret = register_chrdev_region(dev->devt, 1, TE_MODULE);
	CHECK_ERROR(ret, return ret, "Error(%d) in register_chrdev_region",
		    ret);

	/* initialize cdev structure with predefined variable */
	cdev_init(&dev->cdev, &te_dev_fops);
	dev->cdev.owner = THIS_MODULE;
	ret = cdev_add(&dev->cdev, dev->devt, 1);
	CHECK_ERROR(ret, return ret, "Error(%d) in cdev_add", ret);

	device_create(dev->class, NULL, dev->devt, dev, "%s0", TE_MODULE);

	return 0;
}

static void unregister_dev_node(struct te_device *dev)
{
	device_destroy(dev->class, dev->devt);

	cdev_del(&dev->cdev);
	unregister_chrdev_region(dev->devt, 1);
	class_destroy(dev->class);
}

static int probe(struct platform_device *pdev)
{
	int ret;
	struct te_device *dev;

	dev = devm_kzalloc(&pdev->dev, sizeof(*dev), GFP_KERNEL);
	CHECK_ERROR(!dev, goto error, "no memory");

	platform_set_drvdata(pdev, dev);

	ret = te_device_init(dev);
	CHECK_ERROR(ret, goto error, "Error in te_device_init");

	ret = register_dev_node(dev);
	CHECK_ERROR(ret, goto error, "Error(%d) in register_dev_node", ret);

	return 0;
error:
	panic("te drv probe failed\n");
}

static int remove(struct platform_device *pdev)
{
	struct te_device *dev = platform_get_drvdata(pdev);

	unregister_dev_node(dev);

	te_device_release(dev);

	return 0;
}

static struct platform_driver te_pdrv = {
	.probe = probe,
	.remove = remove,
	.suspend = suspend,
	.resume = resume,
	.driver = {
		.name = TE_DEVICE_NAME,
	},
};

static int te_module_init(void)
{
	int ret;

	ret = platform_driver_register(&te_pdrv);
	if (ret) {
		log_error("[%s] platform driver register failed\n", TE_MODULE);
		return ret;
	}

	return 0;
}

static void te_module_exit(void)
{
	platform_driver_unregister(&te_pdrv);
}

/** Initialize the device environment before the real H/W initialization
 *
 *  @note main usage of this function is to initialize the HAL layer and
 *	 memory size adjustment
 */
void TE_PreInit(void)
{
	init_logm();
	te_cfg_prepare();
}

int TE_Init(void)
{
	int ret;

	ret = te_register_devices();
	CHECK_ERROR(ret, goto error, "te_register_devices failed(%d)", ret);

	ret = te_module_init();
	CHECK_ERROR(ret, goto error, "te_module_init failed(%d)", ret);

	ret = init_sub_modules();
	CHECK_ERROR(ret, goto error, "init_sub_modules failed(%d)", ret);

	return 0;
error:
	panic("TE_Init failed");
}

void TE_Cleanup(void)
{
	exit_sub_modules();
	te_module_exit();

	te_unregister_devices();
}

/** @} */
