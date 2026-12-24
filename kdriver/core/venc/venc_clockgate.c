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

/*-----------------------------------------------------------------------------
	Control Constants
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	File Inclusions
-----------------------------------------------------------------------------*/
#include <linux/module.h>
#include <linux/kernel.h>
#include <asm/io.h>

#include "os_util.h"
#include "base_types.h"
#include "venc_drv.h"

#include "sys_regs.h"
#include "pm_kapi.h"

/*-----------------------------------------------------------------------------
	Constant Definitions
-----------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------
	Macro Definitions
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	Type Definitions
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	External Function Prototype Declarations
-----------------------------------------------------------------------------*/
extern int PM_SetClockGating(u32 Module, u32 SubModule, u32 state);

/*-----------------------------------------------------------------------------
	External Variables
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	global Functions
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
  Static Function Prototypes Declarations
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
  Static Variables
-----------------------------------------------------------------------------*/

/*========================================================================================
  Implementation Group
========================================================================================*/
static volatile unsigned int *crg_reg;

#if defined(CHIP_NAME_e60)
#define CRG_BASE (0xC93B8004)
#define CRG_SHIFT (3)
#elif defined(CHIP_NAME_o22)
#define CRG_BASE (0xCE450008)
#define CRG_SHIFT (1)
#else
#define CRG_BASE (0)
#define CRG_SHIFT (0)
#endif

static inline void VENC_ClockEnable(BOOLEAN en)
{
	volatile unsigned int crg_val;

	if (crg_reg == NULL) {
		crg_reg = (volatile unsigned int *)ioremap(CRG_BASE,
												   sizeof(unsigned int));
	}

	crg_val = *(unsigned int *)crg_reg;

	// VENC goes OFF
	if (en == FALSE) {
		// disable the clock
		crg_val = crg_val | (1 << CRG_SHIFT);
		*(unsigned int *)crg_reg = crg_val;
	}
	// VENC goes On
	else {
		// enable the clock
		crg_val = crg_val & ~(1 << CRG_SHIFT);
		*(unsigned int *)crg_reg = crg_val;
	}
}

void ClockGateOff(int id)
{
#ifdef INCLUDE_O22_CHIP_KDRV
	return;
#endif

	if (id > gpstVencConfig->num_device) {
		VENC_ERROR("id %d is bigger than num_device[%d].\n", id,
				   gpstVencConfig->num_device);
		return;
	}

	if (!(gpstVencConfig->cfg_flag & LX_VENC_CFG_FLAG_PM)) {
		VENC_ERROR("cfg_flagp[0x%x] doesn't have PM\n",
				   gpstVencConfig->cfg_flag);
		return;
	}

	if (lx_chip_rev() >= LX_CHIP_REV(E60, A0)) {
		VENC_ClockEnable(FALSE);
	} else {
		VENC_ERROR("Not supported chip 0x%X\n", lx_chip_rev());
	}

	VENC_NOTI("Clock gating: OFF\n");

	return;
}

void ClockGateOn(int id)
{
#ifdef INCLUDE_O22_CHIP_KDRV
	return;
#endif

	if (id > gpstVencConfig->num_device) {
		return;
	}

	if (!(gpstVencConfig->cfg_flag & LX_VENC_CFG_FLAG_PM)) {
		return;
	}

	if (lx_chip_rev() >= LX_CHIP_REV(E60, A0)) {
		VENC_ClockEnable(TRUE);
	} else {
		VENC_ERROR("Not supported chip 0x%X\n", lx_chip_rev());
	}

	VENC_NOTI("Clock gating: ON\n");

	return;
}
