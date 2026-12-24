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
 *  main configuration file for sci device
 *	sci device will teach you how to make device driver with new platform.
 *
 *  author		Juhee Park
 *  version		1.0
 *  date		2011.06.02
 *  note		Additional information.
 *
 *  @addtogroup lg1152_sci
 *	@{
 */

#include "sci_impl.h"
#include "os_util.h"

#define SCI_REG_BASE	(0xfe000000 + 0x700000)
#define SCI_IRQ_NUM	(32+5)

static struct sci_cfg sci_chip_normal = {
	.reg_base_addr = SCI_REG_BASE,
	.hw_irq_num = SCI_IRQ_NUM,
};

#ifdef INCLUDE_O18_CHIP_KDRV
static struct sci_cfg sci_chip_o18 = {
	.reg_base_addr = O18_SCI_BASE,
	.hw_irq_num = O18_IRQ_SCI0,
};
#endif

#ifdef INCLUDE_M19_CHIP_KDRV
static struct sci_cfg sci_chip_m16p3 = {
	.reg_base_addr = M19_SCI_BASE,
	.hw_irq_num = M19_IRQ_SCI0,
};
#endif

static struct sci_cfg *cfg;

struct sci_cfg *sci_get_config(void)
{
	return cfg;
}

void sci_cfg_init(void)
{
	switch (lx_chip()) {
	case LX_CHIP_E60:
	case LX_CHIP_O20:
	case LX_CHIP_O22:
		cfg = &sci_chip_normal;
		break;
#ifdef INCLUDE_M19_CHIP_KDRV
	case LX_CHIP_M19:
		cfg = &sci_chip_m16p3;
		break;
#endif
#ifdef INCLUDE_O18_CHIP_KDRV
	case LX_CHIP_O18:
		cfg = &sci_chip_o18;
		break;
#endif
	default:
		panic("Not supported chip 0x%x\n", lx_chip());
	}
}

