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
 *  main configuration file for gfx device
 *	gfx device will teach you how to make device driver with new platform.
 *
 *  author		raxis.lim (raxis.lim@lge.com).lim (raxis.lim@lge.com)
 *  version		1.0
 *  date		2009.12.30
 *  note		Additional information.
 *
 *  @addtogroup lg1150_gfx
 *	@{
 */

/*----------------------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	File Inclusions
----------------------------------------------------------------------------------------*/
#include "gfx_impl.h"
#include "base_device.h"

/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/
#ifndef GFX_DEV_MEM_SIZE_UHD	/* GFX_DEV_MEM_SIZE_UHD is defined only in H13 platform_mem_map.h */
#define GFX_DEV_MEM_SIZE_UHD	0
#endif

#ifndef GFX_DEV_MEM_SIZE		/* gfx memory size is configured at the platform_init */
#define GFX_DEV_MEM_SIZE		(180<<20)
#endif

#ifndef GFX_DEV_MEM_BASE
#define GFX_DEV_MEM_BASE		0x0
#endif

/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	External Function Prototype Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	External Variables
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/
/** GFX memory description table
 *
 *	if base value is zero, base address is dynamicalled assigned by devmem manager ( dynamic address )
 *	if base value is non zero, devmem manager doesn't modify its address ( static address )
 *
 *	@see  GFX_InitCfg
 *	@note memory desc. is very platform dependent.
 */
LX_MEMCFG_T gfx_mem_desc_table[] =
{
	[0] = { .name = "gfx_surf", .base = GFX_DEV_MEM_BASE, 	.size = GFX_DEV_MEM_SIZE		},	/* default */
	[1] = { .name = "gfx_surf", .base = 0, 					.size = 0						},	/* FHD or general  */
};

/** GFX H/W configuratin table
 *
 */
LX_GFX_REG_CFG_T	gfx_reg_cfg_desc_table[] =
{
	/* M16Ax*/[0] = { .chip = LX_CHIP_UNKNOWN, .chip_name = "GFX-DUMMY",	.reg_base_addr = 0xffffffff /*NA*/, .reg_size = 0x0, .irq_num = (UINT32)-1 },
	/* L18F */[1] = { .chip = LX_CHIP_L18, .chip_name = "GFX-L18F",	.reg_base_addr = 0xc9810000, .reg_size = 0x200, .irq_num = (32+54) },
};

LX_GFX_REG_CFG_T*	gpGfxRegCfg = NULL;
LX_GFX_MEM_CFG_T	gMemCfgGfx;

/*----------------------------------------------------------------------------------------
	Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/

/*========================================================================================
	Implementation Group
========================================================================================*/
void    GFX_InitCfg ( void )
{
	memset( &gMemCfgGfx, 0x0, sizeof(LX_GFX_MEM_CFG_T)); 			// clear memcfg
	memcpy( &g_gfx_cfg, g_gfx_hal.GetCfg(), sizeof(LX_GFX_CFG_T)); 	// get chip cfg

	/*-----------------------------------------------------------------------------------
	 * [M16P] configuration
	 *----------------------------------------------------------------------------------*/
    if( !LX_COMP_CHIP(lx_chip_rev(), LX_CHIP_M16P) )
	{
		gpGfxRegCfg = &gfx_reg_cfg_desc_table[0];
		memcpy( &gMemCfgGfx.surface[0], &gfx_mem_desc_table[0], sizeof(LX_MEMCFG_T));
	}
	/*-----------------------------------------------------------------------------------
	 * [L18] configuration
	 *----------------------------------------------------------------------------------*/
	else if( !LX_COMP_CHIP(lx_chip_rev(), LX_CHIP_L18) )
	{
		gpGfxRegCfg = &gfx_reg_cfg_desc_table[1];
		memcpy( &gMemCfgGfx.surface[0], &gfx_mem_desc_table[0], sizeof(LX_MEMCFG_T));
	}
	/*-----------------------------------------------------------------------------------
	 * [O18] configuration
	 *----------------------------------------------------------------------------------*/
	else if( lx_chip() == LX_CHIP_O18 )
	{
		gpGfxRegCfg = &gfx_reg_cfg_desc_table[0];	/* dummy, we used GC520 H/W core */
		memcpy( &gMemCfgGfx.surface[0], &gfx_mem_desc_table[0], sizeof(LX_MEMCFG_T));
	}
	/*-----------------------------------------------------------------------------------
	 * [M19] configuration
	 *----------------------------------------------------------------------------------*/
	else if( lx_chip() == LX_CHIP_M19 )
	{
		gpGfxRegCfg = &gfx_reg_cfg_desc_table[0];
		memcpy( &gMemCfgGfx.surface[0], &gfx_mem_desc_table[0], sizeof(LX_MEMCFG_T));
	}
	/*-----------------------------------------------------------------------------------
	 * [O20] configuration
	 *----------------------------------------------------------------------------------*/
	else if( lx_chip() == LX_CHIP_O20 )
	{
		gpGfxRegCfg = &gfx_reg_cfg_desc_table[0];
		memcpy( &gMemCfgGfx.surface[0], &gfx_mem_desc_table[0], sizeof(LX_MEMCFG_T));
	}
	/*-----------------------------------------------------------------------------------
	 * [E60] configuration
	 *----------------------------------------------------------------------------------*/
	else if( lx_chip() == LX_CHIP_E60 )
	{
		gpGfxRegCfg = &gfx_reg_cfg_desc_table[0];
		memcpy( &gMemCfgGfx.surface[0], &gfx_mem_desc_table[0], sizeof(LX_MEMCFG_T));
	}
	/*-----------------------------------------------------------------------------------
	 * unknown/not supported chip
	 *----------------------------------------------------------------------------------*/
    else
    {
		GFX_ERROR("unknown chip 0x%x\n", lx_chip_rev());
    }
}

/** @} */

