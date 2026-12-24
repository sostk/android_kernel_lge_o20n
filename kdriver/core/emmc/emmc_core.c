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
 *  main driver implementation for pm device.
 *	pm device will teach you how to make device driver with new platform.
 *
 *  author		hankyung.yu (hankyung.yu@lge.com)
 *  version		1.0
 *  date			2015.07.17
 *  note			Additional information.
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
#include <asm/uaccess.h>
#include <asm/io.h>

#include "os_util.h"
#include "emmc_drv.h"
#include "sys_regs.h"
#include "sys_io.h"

/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/
#if 0
#define EMMC_CORE_DEBUG(format, args...)	PM_ERROR(format, ##args)
#else
#define EMMC_CORE_DEBUG(format, args...)	do{}while(0)
#endif

/*----------------------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------------------*/
typedef struct
{
	UINT8	direction;
	UINT8	data;
} PM_EMMC_DATA_T;

typedef struct EMMC_DEV
{
	OS_SEM_T	lock;
} EMMC_DEV_T;


/*----------------------------------------------------------------------------------------
	External Function Prototype Declarations
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
	External Variables
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	global Functions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/

/*************************************************************************
* Set Pinmux
*************************************************************************/
int EMMC_DevInit(void)
{
	return 0;
}

int EMMC_DevResume(void)
{
	return 0;
}

int EMMC_DevSuspend(void)
{
	return 0;
}

void EMMC_HexView(char *addr, unsigned int size, unsigned int address)
{
	unsigned int i;
	unsigned int j;

	printk("=======================================================\n");
	for (i=0; i<(size/16); i++)
	{
		j = 0;
		printk("0x%08x : ",(i*16) + address);

		printk("%02x", addr[(i*16) + (j+3)]);
		printk("%02x", addr[(i*16) + (j+2)]);
		printk("%02x", addr[(i*16) + (j+1)]);
		printk("%02x ", addr[(i*16) + (j)]);
		j+=4;

		printk("%02x", addr[(i*16) + (j+3)]);
		printk("%02x", addr[(i*16) + (j+2)]);
		printk("%02x", addr[(i*16) + (j+1)]);
		printk("%02x ", addr[(i*16) + (j)]);
		j+=4;

		printk("%02x", addr[(i*16) + (j+3)]);
		printk("%02x", addr[(i*16) + (j+2)]);
		printk("%02x", addr[(i*16) + (j+1)]);
		printk("%02x ", addr[(i*16) + (j)]);
		j+=4;

		printk("%02x", addr[(i*16) + (j+3)]);
		printk("%02x", addr[(i*16) + (j+2)]);
		printk("%02x", addr[(i*16) + (j+1)]);
		printk("%02x\n", addr[(i*16) + (j)]);
		j+=4;
	}
	printk("=======================================================\n");
}

/** @} */
