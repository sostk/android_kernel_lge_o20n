/*
    SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
    Copyright(c) 2020 by LG Electronics Inc.

    This program is free software; you can redistribute it and/or
    modify it under the terms of the GNU General Public License
    version 2 as published by the Free Software Foundation.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
    GNU General Public License for more details.
*/


/** @file vpq_hwrap.c
 *
 *	application interface functions for picture enhancement.
 *	These include following functions.
 *	- master pe kwrap file includes init & misc functions
 *
 *
 *	@author		Seung-Jun, Youm(sj.youm@lge.com)
 *	@modified	Kanthiraj, S(kanthiraj.s@lge.com)
 *	@version	0.1
 *	@note
 *	@date			2011.06.11
 *	@modified date	2015.05.20
 *	@see
 */

/*----------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
	File Inclusions
----------------------------------------------------------------------------*/
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/semaphore.h>
#include <linux/interrupt.h>
#include <asm/io.h>

#include "base_types.h"
#include "os_util.h"
#include "debug_util.h"

#include "pe_def.h"
#include "be_kapi.h"
#include "vpq_hwrap.h"
#include "vpq_hwrap_be.h"
#include "be_proc.h"
#include "frc_hal.h"

/*----------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
	External Function Prototype Declarations
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
	External Variables
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
	Static Function Prototypes Declarations
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------*/

/*============================================================================
	Implementation Group
============================================================================*/

int vpq_hwrap_memc_setmotioncomp(struct v4l2_ext_vpq_cmn_data *p_param)
{
	int ret = RET_OK;
	LX_BE_FRC_MEMC_MODE_T mode;
	struct v4l2_ext_memc_motion_comp_info *p_data;

	VPQ_HWRAP_CHECK_CODE(!p_param,return RET_ERROR,"Error. p_param is null.\n");
	VPQ_HWRAP_CHECK_CODE(!p_param->p_data,return RET_ERROR,"Error. p_param->p_data is null.\n");

	p_data = (struct v4l2_ext_memc_motion_comp_info *)p_param->p_data;

	/* UI(0:off, 1:low, 2:high, 3:user, 4: 55pull do wn), FW(0:off, 1:low, 2:medium,  3:high, 4:user, 5: 55pull down) */
	do {
			mode.u8Blur = p_data->blur_level;
			mode.u8Judder = p_data->judder_level;
			mode.u8MemcType = p_data->memc_type;

			switch (mode.u8MemcType) {
				case 1:
						mode.u8MemcType = 2;
					break;
				case 2:
						mode.u8MemcType = 3;
					break;
				case 3:
						mode.u8MemcType = 4;
					break;
				case 4:
						mode.u8MemcType = 5;
					break;
				case 5:
						mode.u8MemcType = 1;
					break;
				default :
						mode.u8MemcType = 0;
					break;
				}
					PE_PRINT_VPQ_BE("u8Blur: %d, u8Judder: %d, u8MemcType: %d\n", mode.u8Blur, mode.u8Judder,mode.u8MemcType);
		}while(0);

	ret = BE_FRC_HAL_ControlMemc(&mode);
	VPQ_HWRAP_CHECK_CODE(ret!=RET_OK,return ret,"Error. BE_FRC_HAL_ControlMemc()\n");

	return ret;
}

int vpq_hwrap_memc_lowdelaymode(unsigned int *p_param)
{
	int ret = RET_OK;
	LX_BE_FRC_LOW_DELAY_T mode;
	
	VPQ_HWRAP_CHECK_CODE(!p_param,return RET_ERROR,"Error. p_param is null.\n");
	
	mode.u32Lowdelay = (*p_param)? 1:0;	
	
	ret = BE_FRC_HAL_Set_Low_Delay(&mode);
	VPQ_HWRAP_CHECK_CODE(ret!=RET_OK,return ret,"Error. BE_FRC_HAL_ControlMemc()\n");
	
	return ret;
}

int vpq_hwrap_memc_motionpro(unsigned int *p_param)
{
	int ret = RET_OK;	
	LX_BE_FRC_MOTION_PRO_T mode;
	
	VPQ_HWRAP_CHECK_CODE(!p_param,return RET_ERROR,"Error. p_param is null.\n");

	mode.u32MotionPro = *p_param;
	
	ret = BE_FRC_HAL_Set_Motion_Pro(&mode);
	VPQ_HWRAP_CHECK_CODE(ret!=RET_OK,return ret,"Error. BE_FRC_HAL_ControlMemc()\n");

	return ret;
}

