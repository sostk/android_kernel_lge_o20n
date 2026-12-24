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
 *
 *  author		hankyung.yu (hankyung.yu@lge.com)
 *  version		1.0
 *  date		2017.08.03
 *  note		Additional information.
 *
 */

/*----------------------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
	File Inclusions
----------------------------------------------------------------------------------------*/
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/slab.h>
#include <linux/platform_device.h>

#include <asm/uaccess.h>
#include <linux/poll.h>
#include "os_util.h"
#include "base_device.h"
#include <linux/irq.h>
#include <linux/interrupt.h>
#include <linux/sched.h>
#include <linux/cpu.h>
#include <linux/io.h>

#include <linux/device.h>
#include <linux/init.h>
#include <linux/kernel_stat.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/suspend.h>


#include <linux/tick.h>
#include <trace/events/power.h>

#include <linux/syscalls.h>
#include <linux/file.h>
#include <linux/fcntl.h>
#include <asm/uaccess.h>

#include <linux/kthread.h>
#include <linux/completion.h>
#include <linux/regulator/consumer.h>
#include <linux/delay.h>


/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/
#undef EMMC_DEBUG_PRINT_ENABLE
#ifdef EMMC_DEBUG_PRINT_ENABLE
#define EMMC_DEBUG_PRINT(fmt, args...)		do {printk(fmt, ##args);} while (0)
#else
#define EMMC_DEBUG_PRINT(fmt, args...)		do{}while(0)
#endif

/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/
#define EMMC_TOP_BASE 			0xC4080000
#define EMMC_CONTROL_BASE		0xC4000000

#define IN_TAB_ENABLE			0x00000100
#define IN_TAB_CHANGE_WINDOW	0x00000200
#define IN_TAB_DISABLE			0xFFFFFE00
#define IN_TAB_SHIFT			0
#define IN_TAB_MASK				0xFFFFFF00

#define OUT_TAB_ENABLE			0x00100000
#define OUT_TAB_DISABLE			0xFFEFFFFF
#define OUT_TAB_SHIFT			16
#define OUT_TAB_MASK			0xFFF0FFFF

#define DS_SHIFT				20
#define DS_MASK		    		0xFF0FFFFF

/*----------------------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	External Function Prototype Declarations
----------------------------------------------------------------------------------------*/
extern void EMMC_HexView(char *addr, unsigned int size, unsigned int address);

/*----------------------------------------------------------------------------------------
	External Variables
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	global Functions
---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/

/*========================================================================================
	Implementation Group
========================================================================================*/
unsigned int o18_GetEmmcIntab(void)
{
	unsigned int reg;

	void __iomem *emmc_top_base = NULL;

	emmc_top_base = ioremap(EMMC_TOP_BASE, 256);
	if (emmc_top_base == NULL)
		return 0;

	reg = readl(emmc_top_base + 0x4) & 0x1F;

	iounmap(emmc_top_base);

	return reg;
}

unsigned int o18_SetEmmcIntab(unsigned int intab)
{
	unsigned int reg;

	void __iomem *emmc_top_base = NULL;

	emmc_top_base = ioremap(EMMC_TOP_BASE, 256);
	if (emmc_top_base == NULL)
		return 0;

	reg = readl(emmc_top_base + 0x4);
	reg &= IN_TAB_DISABLE;
	writel(reg, emmc_top_base + 0x4);

	reg |= IN_TAB_CHANGE_WINDOW;
	writel(reg, emmc_top_base + 0x4);

	reg &= IN_TAB_MASK;
	reg |= (intab << IN_TAB_SHIFT);
	writel(reg, emmc_top_base + 0x4);

	reg &= ~IN_TAB_CHANGE_WINDOW;
	writel(reg, emmc_top_base + 0x4);

	reg |= IN_TAB_ENABLE;
	writel(reg, emmc_top_base + 0x4);

	iounmap(emmc_top_base);

	return 0;
}

unsigned int o18_GetEmmcOuttab(void)
{
	unsigned int reg;

	void __iomem *emmc_top_base = NULL;

	emmc_top_base = ioremap(EMMC_TOP_BASE, 256);
	if (emmc_top_base == NULL)
		return 0;

	reg = (readl(emmc_top_base + 0x4) >> OUT_TAB_SHIFT) & 0xF;

	iounmap(emmc_top_base);

	return reg;
}

unsigned int o18_SetEmmcOuttab(unsigned int outtab)
{
	unsigned int reg;

	void __iomem *emmc_top_base = NULL;

	emmc_top_base = ioremap(EMMC_TOP_BASE, 256);
	if (emmc_top_base == NULL)
		return 0;

	reg = readl(emmc_top_base + 0x4);
	reg &= OUT_TAB_MASK;
	reg |= (OUT_TAB_ENABLE | (outtab << OUT_TAB_SHIFT));
	writel(reg, emmc_top_base + 0x4);

	iounmap(emmc_top_base);

	return 0;
}

unsigned int o18_GetEmmcHostDS(void)
{
	unsigned int reg;

	void __iomem *emmc_top_base = NULL;

	emmc_top_base = ioremap(EMMC_TOP_BASE, 256);
	if (emmc_top_base == NULL)
		return 0;

	reg = (readl(emmc_top_base + 0x60) >> DS_SHIFT) & 0x7;

	iounmap(emmc_top_base);

	return reg;
}

unsigned int o18_SetEmmcHostDS(unsigned int ds)
{
	unsigned int reg;

	void __iomem *emmc_top_base = NULL;

	emmc_top_base = ioremap(EMMC_TOP_BASE, 256);
	if (emmc_top_base == NULL)
		return 0;

	reg = readl(emmc_top_base + 0x60);
	reg &= DS_MASK;
	reg |= (ds << DS_SHIFT);
	writel(reg, emmc_top_base + 0x60);

	iounmap(emmc_top_base);

	return 0;
}

unsigned int o18_GetEmmcClock(void)
{
	unsigned int reg;
	unsigned int clock = 198000000;

	void __iomem *emmc_control_base = NULL;

	emmc_control_base = ioremap(EMMC_CONTROL_BASE, 256);
	if (emmc_control_base == NULL)
		return 0;

	reg = ((readl(emmc_control_base + 0x2C) >> 8) & 0xFF) + ((readl(emmc_control_base + 0x2C) & 0xC0) << 2);

	if (reg > 0)
		clock = 99000000 / reg;

	iounmap(emmc_control_base);

	return clock;
}

unsigned int o18_SetEmmcClock(unsigned int div)
{
	unsigned int reg;

	void __iomem *emmc_control_base = NULL;

	emmc_control_base = ioremap(EMMC_CONTROL_BASE, 256);
	if (emmc_control_base == NULL)
		return 0;

	reg = readl(emmc_control_base + 0x2C);

	if (div > 512)
		div = 512;

	reg &= 0xFFFF00CF;
	reg |= ((div & 0x0ff) << 8);
	reg |= ((div & 0x300) >> 2);
	writel(reg, emmc_control_base + 0x2C);

	iounmap(emmc_control_base);

	return 0;
}

unsigned int o18_TopRegDump(void)
{
	unsigned int buff[32];
	int i;

	void __iomem *emmc_top_base = NULL;

	emmc_top_base = ioremap(EMMC_TOP_BASE, 256);
	if (emmc_top_base == NULL)
		return 0;

	for (i=0; i<32; i++)
		buff[i] = readl(emmc_top_base + (i*4));

	EMMC_HexView((char *)buff, 128, EMMC_TOP_BASE);

	iounmap(emmc_top_base);

	return 0;
}

unsigned int o18_CntrRegDump(void)
{
	unsigned int buff[32];
	int i;

	void __iomem *emmc_cntr_base = NULL;

	emmc_cntr_base = ioremap(EMMC_CONTROL_BASE, 256);
	if (emmc_cntr_base == NULL)
		return 0;

	for (i=0; i<32; i++)
		buff[i] = readl(emmc_cntr_base + (i*4));

	EMMC_HexView((char *)buff, 128, EMMC_CONTROL_BASE);

	iounmap(emmc_cntr_base);

	return 0;
}

