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
#include <linux/fs.h>
#include <asm/uaccess.h>
#include "os_util.h"
#include "base_device.h"
#include "proc_util.h"
#include "debug_util.h"
#include "emmc_drv.h"

/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	External Function Prototype Declarations
----------------------------------------------------------------------------------------*/
#ifdef INCLUDE_M17_CHIP_KDRV
extern emmc_proc_t* get_m17_emmc_proc(void);
#endif

#ifdef INCLUDE_M19_CHIP_KDRV
extern emmc_proc_t* get_m19_emmc_proc(void);
#endif

#ifdef INCLUDE_O18_CHIP_KDRV
extern emmc_proc_t* get_o18_emmc_proc(void);
#endif

#ifdef INCLUDE_O20_CHIP_KDRV
extern emmc_proc_t* get_o20_emmc_proc(void);
#endif


/*----------------------------------------------------------------------------------------
	External Variables
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/
emmc_proc_t *emmc_proc = NULL;

/*----------------------------------------------------------------------------------------
	Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/

/*========================================================================================
	Implementation Group
========================================================================================*/
void EMMC_PROC_Init (void)
{
#ifdef INCLUDE_M17_CHIP_KDRV
	if (( lx_chip_rev() & 0xFFFFFF00) == CHIP_M17)
		emmc_proc = get_m17_emmc_proc();
#endif

#ifdef INCLUDE_M19_CHIP_KDRV
	if (( lx_chip_rev() & 0xFFFFFF00) == CHIP_M19)
		emmc_proc = get_m19_emmc_proc();
#endif

#ifdef INCLUDE_O18_CHIP_KDRV
	if (( lx_chip_rev() & 0xFFFFFF00) == CHIP_O18)
		emmc_proc = get_o18_emmc_proc();
#endif

#ifdef INCLUDE_O20_CHIP_KDRV
	if (( lx_chip_rev() & 0xFFFFFF00) == CHIP_O20)
		emmc_proc = get_o20_emmc_proc();
#endif

	if (emmc_proc)
		emmc_proc->init();
}

void EMMC_PROC_Cleanup (void)
{
	if (emmc_proc)
		emmc_proc->cleanup();
}

/** @} */


