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
 *	BE TOP module control Drivers linux module
 *
 *  author     dj911.kim@lge.com
 *  version		1.0
 *  date
 *  note		Additional information.
 *
 *  @addtogroup lg115x_be
 *	@{
 */

/*----------------------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	File Inclusions
----------------------------------------------------------------------------------------*/
#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>	/**< printk() */
#include <linux/slab.h> 	/**< kmalloc() */
#include <linux/fs.h> 		/**< everything\ldots{} */
#include <linux/types.h> 	/**< size_t */
#include <linux/fcntl.h>	/**< O_ACCMODE */
#include <asm/uaccess.h>
#include <linux/timer.h>
#include <linux/ioport.h>	/**< For request_region, check_region etc */
#include <asm/io.h>			/**< For ioremap_nocache */
#include <linux/interrupt.h>

#include "os_util.h"
#include "be_dbg.h"
#include "be_def.h"

#include "be_top_hal.h"
#include "m17/be/top/be_top_hw_m17.h"
#include "o18/be/top/be_top_hw_o18.h"
#include "m19/be/top/be_top_hw_m19.h"
#include "o20/be/top/be_top_hw_o20.h"
#include "e60/be/top/be_top_hw_e60.h"

// Add here for register header file
/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------------------*/
typedef struct
{
	int (*BE_TOP_HWInitialize)(void);
	int (*BE_TOP_HWClose)(void);
	int (*BE_TOP_HWResume)(void);
	int (*BE_TOP_HWSetBypass)(LX_BE_BLOCK_BYPASS_T *pstParams);
	int (*BE_TOP_HWToggle3DLR)(LX_BE_3D_LR_T *pstParams);
	int (*BE_TOP_HWSet3DConvergence)(LX_BE_3D_CONVERGENCE_T *pstParams);
	int (*BE_TOP_HWSetBlackBar)(LX_BE_BLACK_BAR_T *pstParams);
	int (*BE_TOP_HWSetDebugDisplay)(LX_BE_DEBUG_DISPLAY_T *pstParams);
	int (*BE_TOP_HWSetRealCinema)(LX_BE_REAL_CINEMA_T *pstParams);
	int (*BE_TOP_HWSetOrbit)(LX_BE_ORBIT_T *pstParams);
	int (*BE_TOP_HWSetLSR)(BOOLEAN bParam);
	int (*BE_TOP_HWSetLag)(UINT32 bParam);
	int (*BE_TOP_HWSetLagPattern)(LX_BE_INPUT_LAG_PATTERN_T *pstParams);
	int (*BE_TOP_HWSetLSRParam)(LX_BE_LSR_T *pstParams);
	int (*BE_TOP_HWSetGSR)(LX_BE_GSR_T *pstParams);
	int (*BE_TOP_HWGetGSRStatus)(BOOLEAN *pbParam);
	int (*BE_TOP_HWGetGSRStressCount)(UINT32 *pu32Param);
	int (*BE_TOP_HWSetCPC)(UINT32 u32Param);
	int (*BE_TOP_HWGetOSDAlphaAPL)(LX_BE_LUT_T *pstParams);
	int (*BE_TOP_HWSetOSDRGBLevel)(LX_BE_OSD_RGB_LEVEL_T *pstParams);
	int (*BE_TOP_HWSetDispMode)(LX_BE_DISP_MODE_T *pstParams);
	int (*BE_TOP_HWSetVideoVReverse)(BOOLEAN bParam);
	int (*BE_TOP_HWSetFRCStatus)(UINT32 u32Param);
	int (*BE_TOP_HWInformFBDEVStatus)(LX_BE_FBDEV_STATUS_T *pstParams);
	int (*BE_TOP_HWGetFWOSDStatus)(LX_BE_FW_OSD_STATUS_T *pstParams);
	int (*BE_TOP_HWProcHandler)(BE_TOP_PROC_ID_T proc_id, struct seq_file* m, void* data);
	int (*BE_TOP_HWGetPatternInfo)(void *pParam, UINT32 *size);
} BE_TOP_HW_FUNCTION_T;

/*----------------------------------------------------------------------------------------
	External Function Prototype Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	External Variables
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
static BE_TOP_HW_FUNCTION_T stBeTopHwFunction;

/*========================================================================================
	Implementation Group
========================================================================================*/

/**
* BE_TOP Module Pre Initialize
*
* @param void
* @return int
*/
int BE_TOP_HAL_PreInit(void)
{
	int ret = RET_OK;

	if(0)
	{

	}
#ifdef INCLUDE_E60_CHIP_KDRV
	else if( lx_chip_rev( ) >= LX_CHIP_REV( E60, A0) )
	{
		BE_PRINT("BE TOP chip revision is set to E60 A0\n");
		stBeTopHwFunction.BE_TOP_HWInformFBDEVStatus 	= BE_TOP_HW_E60_InformFBDEVStatus;
		stBeTopHwFunction.BE_TOP_HWGetFWOSDStatus 		= BE_TOP_HW_E60_GetFWOSDStatus;
	}
#endif
#ifdef INCLUDE_O20_CHIP_KDRV
	else if( lx_chip_rev( ) >= LX_CHIP_REV( O20, A0) )
	{
		BE_PRINT("BE TOP chip revision is set to O20 A0\n");
		stBeTopHwFunction.BE_TOP_HWInformFBDEVStatus 	= BE_TOP_HW_O20_InformFBDEVStatus;
		stBeTopHwFunction.BE_TOP_HWGetFWOSDStatus 		= BE_TOP_HW_O20_GetFWOSDStatus;
	}
#endif
	else
	{
		BE_ERROR("BE TOP ERROR! Unknown chip revision at OVI module\n");
		stBeTopHwFunction.BE_TOP_HWInformFBDEVStatus 	= NULL;
		stBeTopHwFunction.BE_TOP_HWGetFWOSDStatus 		= NULL;
		ret = RET_ERROR;
	}

	return ret;
}

/**
* BE_TOP Module Initialize
*
* @param void
* @return int
*/
int BE_TOP_HAL_Init(void)
{
	int ret = RET_OK;

	if(0)
	{

	}
#ifdef INCLUDE_E60_CHIP_KDRV
	else if( lx_chip_rev( ) >= LX_CHIP_REV( E60, A0) )
	{
		BE_PRINT("BE TOP chip revision is set to E60 A0\n");
		stBeTopHwFunction.BE_TOP_HWInitialize				= BE_TOP_HW_E60_Initialize;
		stBeTopHwFunction.BE_TOP_HWResume				= BE_TOP_HW_E60_Resume;
		stBeTopHwFunction.BE_TOP_HWSetBypass			= BE_TOP_HW_E60_SetBypass;
		stBeTopHwFunction.BE_TOP_HWToggle3DLR			= NULL;
		stBeTopHwFunction.BE_TOP_HWSet3DConvergence = NULL;
		stBeTopHwFunction.BE_TOP_HWSetBlackBar			= NULL;
		stBeTopHwFunction.BE_TOP_HWSetDebugDisplay		= BE_TOP_HW_E60_SetDebugDisplay;
		stBeTopHwFunction.BE_TOP_HWSetRealCinema		= NULL;
		stBeTopHwFunction.BE_TOP_HWSetOrbit 			= BE_TOP_HW_E60_SetOrbit;
		stBeTopHwFunction.BE_TOP_HWSetLSR				= NULL;
		stBeTopHwFunction.BE_TOP_HWSetLag				= BE_TOP_HW_E60_SetLagParam;
		stBeTopHwFunction.BE_TOP_HWSetLagPattern		= BE_TOP_HW_E60_SetLagParam;
		stBeTopHwFunction.BE_TOP_HWSetLSRParam			= BE_TOP_HW_E60_SetLSRParam;
		stBeTopHwFunction.BE_TOP_HWSetGSR				= BE_TOP_HW_E60_SetGSR;
		stBeTopHwFunction.BE_TOP_HWGetGSRStatus 		= BE_TOP_HW_E60_GetGSRStatus;
		stBeTopHwFunction.BE_TOP_HWGetGSRStressCount 	= BE_TOP_HW_E60_GetGSRStressCount;
		stBeTopHwFunction.BE_TOP_HWSetCPC				= BE_TOP_HW_E60_SetCPC;
		stBeTopHwFunction.BE_TOP_HWGetOSDAlphaAPL		= BE_TOP_HW_E60_GetOSDAlphaAPL;
		stBeTopHwFunction.BE_TOP_HWSetOSDRGBLevel		= BE_TOP_HW_E60_SetOSDRGBLevel;
		stBeTopHwFunction.BE_TOP_HWSetDispMode			= BE_TOP_HW_E60_SetDispMode;
		stBeTopHwFunction.BE_TOP_HWSetVideoVReverse 	= BE_TOP_HW_E60_SetVideoVReverse;
		stBeTopHwFunction.BE_TOP_HWSetFRCStatus 		= BE_TOP_HW_E60_SetFRCStatus;
		stBeTopHwFunction.BE_TOP_HWClose				= NULL;
		stBeTopHwFunction.BE_TOP_HWProcHandler			= BE_TOP_HW_E60_ProcHandler;
	}
#endif
#ifdef INCLUDE_O20_CHIP_KDRV
	else if( lx_chip_rev( ) >= LX_CHIP_REV( O20, A0) )
	{
		BE_PRINT("BE TOP chip revision is set to O20 A0\n");
		stBeTopHwFunction.BE_TOP_HWInitialize				= BE_TOP_HW_O20_Initialize;
		stBeTopHwFunction.BE_TOP_HWResume				= BE_TOP_HW_O20_Resume;
		stBeTopHwFunction.BE_TOP_HWSetBypass			= BE_TOP_HW_O20_SetBypass;
		stBeTopHwFunction.BE_TOP_HWToggle3DLR			= NULL;
		stBeTopHwFunction.BE_TOP_HWSet3DConvergence = NULL;
		stBeTopHwFunction.BE_TOP_HWSetBlackBar			= NULL;
		stBeTopHwFunction.BE_TOP_HWSetDebugDisplay		= BE_TOP_HW_O20_SetDebugDisplay;
		stBeTopHwFunction.BE_TOP_HWSetRealCinema		= NULL;
		stBeTopHwFunction.BE_TOP_HWSetOrbit 			= BE_TOP_HW_O20_SetOrbit;
		stBeTopHwFunction.BE_TOP_HWSetLSR				= NULL;
		stBeTopHwFunction.BE_TOP_HWSetLag				= BE_TOP_HW_O20_SetLagParam;
		stBeTopHwFunction.BE_TOP_HWSetLagPattern		= BE_TOP_HW_O20_SetLagParam;
		stBeTopHwFunction.BE_TOP_HWSetLSRParam			= BE_TOP_HW_O20_SetLSRParam;
		stBeTopHwFunction.BE_TOP_HWSetGSR				= BE_TOP_HW_O20_SetGSR;
		stBeTopHwFunction.BE_TOP_HWGetGSRStatus 		= BE_TOP_HW_O20_GetGSRStatus;
		stBeTopHwFunction.BE_TOP_HWGetGSRStressCount 	= BE_TOP_HW_O20_GetGSRStressCount;
		stBeTopHwFunction.BE_TOP_HWSetCPC				= BE_TOP_HW_O20_SetCPC;
		stBeTopHwFunction.BE_TOP_HWGetOSDAlphaAPL		= BE_TOP_HW_O20_GetOSDAlphaAPL;
		stBeTopHwFunction.BE_TOP_HWSetOSDRGBLevel		= BE_TOP_HW_O20_SetOSDRGBLevel;
		stBeTopHwFunction.BE_TOP_HWSetDispMode			= BE_TOP_HW_O20_SetDispMode;
		stBeTopHwFunction.BE_TOP_HWSetVideoVReverse		= BE_TOP_HW_O20_SetVideoVReverse;
		stBeTopHwFunction.BE_TOP_HWSetFRCStatus         = BE_TOP_HW_O20_SetFRCStatus;
		stBeTopHwFunction.BE_TOP_HWClose				= NULL;
		stBeTopHwFunction.BE_TOP_HWProcHandler			= BE_TOP_HW_O20_ProcHandler;
		stBeTopHwFunction.BE_TOP_HWGetPatternInfo		= BE_TOP_HW_O20_GetPatternInfo;
	}
#endif
#ifdef INCLUDE_M19_CHIP_KDRV
	else if( lx_chip_rev( ) >= LX_CHIP_REV( M19, A0) )
	{
		BE_PRINT("BE TOP chip revision is set to M19 A0\n");
		stBeTopHwFunction.BE_TOP_HWInitialize				= BE_TOP_HW_M19_Initialize;
		stBeTopHwFunction.BE_TOP_HWResume				= BE_TOP_HW_M19_Resume;
		stBeTopHwFunction.BE_TOP_HWSetBypass			= BE_TOP_HW_M19_SetBypass;
		stBeTopHwFunction.BE_TOP_HWToggle3DLR			= BE_TOP_HW_M19_Toggle3DLR;
		stBeTopHwFunction.BE_TOP_HWSet3DConvergence = BE_TOP_HW_M19_Set3DConvergence;
		stBeTopHwFunction.BE_TOP_HWSetBlackBar			= BE_TOP_HW_M19_SetBlackBar;
		stBeTopHwFunction.BE_TOP_HWSetDebugDisplay		= BE_TOP_HW_M19_SetDebugDisplay;
		stBeTopHwFunction.BE_TOP_HWSetRealCinema		= NULL;
		stBeTopHwFunction.BE_TOP_HWSetOrbit				= BE_TOP_HW_M19_SetOrbit;
		stBeTopHwFunction.BE_TOP_HWSetLSR				= NULL;
		stBeTopHwFunction.BE_TOP_HWSetLag				= NULL;
		stBeTopHwFunction.BE_TOP_HWSetLagPattern		= BE_TOP_HW_M19_SetLagPatternParam;
		stBeTopHwFunction.BE_TOP_HWSetLSRParam			= BE_TOP_HW_M19_SetLSRParam;
		stBeTopHwFunction.BE_TOP_HWSetGSR				= BE_TOP_HW_M19_SetGSR;
		stBeTopHwFunction.BE_TOP_HWGetGSRStatus			= BE_TOP_HW_M19_GetGSRStatus;
		stBeTopHwFunction.BE_TOP_HWGetGSRStressCount 	= NULL;
		stBeTopHwFunction.BE_TOP_HWSetCPC				= NULL;
		stBeTopHwFunction.BE_TOP_HWGetOSDAlphaAPL		= BE_TOP_HW_M19_GetOSDAlphaAPL;
		stBeTopHwFunction.BE_TOP_HWSetOSDRGBLevel		= BE_TOP_HW_M19_SetOSDRGBLevel;
		stBeTopHwFunction.BE_TOP_HWSetDispMode			= NULL;
		stBeTopHwFunction.BE_TOP_HWSetVideoVReverse		= NULL;
		stBeTopHwFunction.BE_TOP_HWSetFRCStatus         = NULL;
		stBeTopHwFunction.BE_TOP_HWClose				= NULL;
		stBeTopHwFunction.BE_TOP_HWProcHandler			= BE_TOP_HW_M19_ProcHandler;
	}
#endif
#ifdef INCLUDE_O18_CHIP_KDRV
	else if( lx_chip_rev( ) >= LX_CHIP_REV( O18, A0) )
	{
		BE_PRINT("BE TOP chip revision is set to O18 A0\n");
		stBeTopHwFunction.BE_TOP_HWInitialize				= BE_TOP_HW_O18_Initialize;
		stBeTopHwFunction.BE_TOP_HWResume				= NULL;
		stBeTopHwFunction.BE_TOP_HWSetBypass			= BE_TOP_HW_O18_SetBypass;
		stBeTopHwFunction.BE_TOP_HWToggle3DLR			= NULL;
		stBeTopHwFunction.BE_TOP_HWSet3DConvergence = NULL;
		stBeTopHwFunction.BE_TOP_HWSetBlackBar			= NULL;
		stBeTopHwFunction.BE_TOP_HWSetDebugDisplay		= BE_TOP_HW_O18_SetDebugDisplay;
		stBeTopHwFunction.BE_TOP_HWSetRealCinema		= NULL;
		stBeTopHwFunction.BE_TOP_HWSetOrbit				= BE_TOP_HW_O18_SetOrbit;
		stBeTopHwFunction.BE_TOP_HWSetLSR				= NULL;
		stBeTopHwFunction.BE_TOP_HWSetLag				= BE_TOP_HW_O18_SetLagParam;
		stBeTopHwFunction.BE_TOP_HWSetLagPattern		= BE_TOP_HW_O18_SetLagParam;
		stBeTopHwFunction.BE_TOP_HWSetLSRParam			= BE_TOP_HW_O18_SetLSRParam;
		stBeTopHwFunction.BE_TOP_HWSetGSR				= BE_TOP_HW_O18_SetGSR;
		stBeTopHwFunction.BE_TOP_HWGetGSRStatus			= BE_TOP_HW_O18_GetGSRStatus;
		stBeTopHwFunction.BE_TOP_HWGetGSRStressCount 	= NULL;
		stBeTopHwFunction.BE_TOP_HWSetCPC				= BE_TOP_HW_O18_SetCPC;
		stBeTopHwFunction.BE_TOP_HWGetOSDAlphaAPL		= BE_TOP_HW_O18_GetOSDAlphaAPL;
		stBeTopHwFunction.BE_TOP_HWSetOSDRGBLevel		= BE_TOP_HW_O18_SetOSDRGBLevel;
		stBeTopHwFunction.BE_TOP_HWSetDispMode			= BE_TOP_HW_O18_SetDispMode;
		stBeTopHwFunction.BE_TOP_HWSetVideoVReverse		= NULL;
		stBeTopHwFunction.BE_TOP_HWSetFRCStatus         = NULL;
		stBeTopHwFunction.BE_TOP_HWClose				= NULL;
		stBeTopHwFunction.BE_TOP_HWProcHandler			= BE_TOP_HW_O18_ProcHandler;
	}
#endif
#ifdef INCLUDE_M17_CHIP_KDRV
	else if( lx_chip_rev( ) >= LX_CHIP_REV( M17, A0) )
	{
		BE_PRINT("BE TOP chip revision is set to M17 A0\n");
		stBeTopHwFunction.BE_TOP_HWInitialize				= BE_TOP_HW_M17_Initialize;
		stBeTopHwFunction.BE_TOP_HWResume				= NULL;
		stBeTopHwFunction.BE_TOP_HWSetBypass			= BE_TOP_HW_M17_SetBypass;
		stBeTopHwFunction.BE_TOP_HWToggle3DLR			= BE_TOP_HW_M17_Toggle3DLR;
		stBeTopHwFunction.BE_TOP_HWSet3DConvergence = BE_TOP_HW_M17_Set3DConvergence;
		stBeTopHwFunction.BE_TOP_HWSetBlackBar			= BE_TOP_HW_M17_SetBlackBar;
		stBeTopHwFunction.BE_TOP_HWSetDebugDisplay		= BE_TOP_HW_M17_SetDebugDisplay;
		stBeTopHwFunction.BE_TOP_HWSetRealCinema		= NULL;
		stBeTopHwFunction.BE_TOP_HWSetOrbit				= BE_TOP_HW_M17_SetOrbit;
		stBeTopHwFunction.BE_TOP_HWSetLSR				= BE_TOP_HW_M17_SetLSR;
		stBeTopHwFunction.BE_TOP_HWSetLag				= BE_TOP_HW_M17_SetLagParam;
		stBeTopHwFunction.BE_TOP_HWSetLagPattern		= NULL;
		stBeTopHwFunction.BE_TOP_HWSetLSRParam			= BE_TOP_HW_M17_SetLSRParam;
		stBeTopHwFunction.BE_TOP_HWSetGSR				= BE_TOP_HW_M17_SetGSR;
		stBeTopHwFunction.BE_TOP_HWGetGSRStatus			= BE_TOP_HW_M17_GetGSRStatus;
		stBeTopHwFunction.BE_TOP_HWGetGSRStressCount 	= NULL;
		stBeTopHwFunction.BE_TOP_HWSetCPC				= NULL;
		stBeTopHwFunction.BE_TOP_HWGetOSDAlphaAPL		= NULL;
		stBeTopHwFunction.BE_TOP_HWSetOSDRGBLevel		= BE_TOP_HW_M17_SetOSDRGBLevel;
		stBeTopHwFunction.BE_TOP_HWSetDispMode			= NULL;
		stBeTopHwFunction.BE_TOP_HWSetVideoVReverse		= NULL;
		stBeTopHwFunction.BE_TOP_HWSetFRCStatus         = NULL;
		stBeTopHwFunction.BE_TOP_HWClose				= NULL;
		stBeTopHwFunction.BE_TOP_HWProcHandler			= BE_TOP_HW_M17_ProcHandler;
	}
#endif
	else
	{
		BE_ERROR("BE TOP ERROR! Unknown chip revision at BE TOP module\n");
		stBeTopHwFunction.BE_TOP_HWInitialize				= NULL;
		stBeTopHwFunction.BE_TOP_HWResume				= NULL;
		stBeTopHwFunction.BE_TOP_HWSetBypass			= NULL;
		stBeTopHwFunction.BE_TOP_HWToggle3DLR			= NULL;
		stBeTopHwFunction.BE_TOP_HWSet3DConvergence	= NULL;
		stBeTopHwFunction.BE_TOP_HWSetBlackBar			= NULL;
		stBeTopHwFunction.BE_TOP_HWSetDebugDisplay		= NULL;
		stBeTopHwFunction.BE_TOP_HWSetRealCinema		= NULL;
		stBeTopHwFunction.BE_TOP_HWSetOrbit				= NULL;
		stBeTopHwFunction.BE_TOP_HWSetLSR				= NULL;
		stBeTopHwFunction.BE_TOP_HWSetLag				= NULL;
		stBeTopHwFunction.BE_TOP_HWSetLagPattern		= NULL;
		stBeTopHwFunction.BE_TOP_HWSetLSRParam			= NULL;
		stBeTopHwFunction.BE_TOP_HWSetGSR				= NULL;
		stBeTopHwFunction.BE_TOP_HWGetGSRStatus			= NULL;
		stBeTopHwFunction.BE_TOP_HWGetGSRStressCount 	= NULL;
		stBeTopHwFunction.BE_TOP_HWSetCPC				= NULL;
		stBeTopHwFunction.BE_TOP_HWGetOSDAlphaAPL		= NULL;
		stBeTopHwFunction.BE_TOP_HWSetOSDRGBLevel		= NULL;
		stBeTopHwFunction.BE_TOP_HWSetDispMode			= NULL;
		stBeTopHwFunction.BE_TOP_HWSetVideoVReverse		= NULL;
		stBeTopHwFunction.BE_TOP_HWSetFRCStatus         = NULL;
		stBeTopHwFunction.BE_TOP_HWClose				= NULL;
		stBeTopHwFunction.BE_TOP_HWProcHandler			= NULL;
		ret = RET_ERROR;
	}

	if(stBeTopHwFunction.BE_TOP_HWInitialize)
	{
		ret = stBeTopHwFunction.BE_TOP_HWInitialize();
	}

	return ret;
}

int BE_TOP_HAL_Close(void)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWClose)
	{
		ret = stBeTopHwFunction.BE_TOP_HWClose();
	}

	stBeTopHwFunction.BE_TOP_HWInitialize				= NULL;
	stBeTopHwFunction.BE_TOP_HWResume				= NULL;
	stBeTopHwFunction.BE_TOP_HWSetBypass			= NULL;
	stBeTopHwFunction.BE_TOP_HWToggle3DLR			= NULL;
	stBeTopHwFunction.BE_TOP_HWSet3DConvergence	= NULL;
	stBeTopHwFunction.BE_TOP_HWSetBlackBar			= NULL;
	stBeTopHwFunction.BE_TOP_HWSetDebugDisplay		= NULL;
	stBeTopHwFunction.BE_TOP_HWSetRealCinema		= NULL;
	stBeTopHwFunction.BE_TOP_HWSetOrbit				= NULL;
	stBeTopHwFunction.BE_TOP_HWSetLSR				= NULL;
	stBeTopHwFunction.BE_TOP_HWSetLSRParam			= NULL;
	stBeTopHwFunction.BE_TOP_HWSetGSR				= NULL;
	stBeTopHwFunction.BE_TOP_HWGetGSRStatus			= NULL;
	stBeTopHwFunction.BE_TOP_HWGetGSRStressCount 	= NULL;
	stBeTopHwFunction.BE_TOP_HWSetCPC				= NULL;
	stBeTopHwFunction.BE_TOP_HWGetOSDAlphaAPL		= NULL;
	stBeTopHwFunction.BE_TOP_HWSetOSDRGBLevel		= NULL;
	stBeTopHwFunction.BE_TOP_HWSetDispMode			= NULL;
	stBeTopHwFunction.BE_TOP_HWSetVideoVReverse		= NULL;
	stBeTopHwFunction.BE_TOP_HWSetFRCStatus         = NULL;
	stBeTopHwFunction.BE_TOP_HWInformFBDEVStatus 	= NULL;
	stBeTopHwFunction.BE_TOP_HWGetFWOSDStatus 		= NULL;
	stBeTopHwFunction.BE_TOP_HWClose				= NULL;
	stBeTopHwFunction.BE_TOP_HWProcHandler			= NULL;

	return ret;
}

int BE_TOP_HAL_Resume(void)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWResume)
	{
		ret = stBeTopHwFunction.BE_TOP_HWResume();
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_SetBypass(LX_BE_BLOCK_BYPASS_T *pstParams)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWSetBypass)
	{
		ret = stBeTopHwFunction.BE_TOP_HWSetBypass(pstParams);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_Toggle3DLR(LX_BE_3D_LR_T *pstParams)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWToggle3DLR)
	{
		ret = stBeTopHwFunction.BE_TOP_HWToggle3DLR(pstParams);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_Set3DConvergence(LX_BE_3D_CONVERGENCE_T *pstParams)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWSet3DConvergence)
	{
		ret = stBeTopHwFunction.BE_TOP_HWSet3DConvergence(pstParams);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_SetBlackBar(LX_BE_BLACK_BAR_T *pstParams)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWSetBlackBar)
	{
		ret = stBeTopHwFunction.BE_TOP_HWSetBlackBar(pstParams);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_SetDebugDisplay(LX_BE_DEBUG_DISPLAY_T *pstParams)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWSetDebugDisplay)
	{
		ret = stBeTopHwFunction.BE_TOP_HWSetDebugDisplay(pstParams);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_SetRealCinema(LX_BE_REAL_CINEMA_T *pstParams)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWSetRealCinema)
	{
		ret = stBeTopHwFunction.BE_TOP_HWSetRealCinema(pstParams);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_SetOrbit(LX_BE_ORBIT_T *pstParams)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWSetOrbit)
	{
		ret = stBeTopHwFunction.BE_TOP_HWSetOrbit(pstParams);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_SetLSR(BOOLEAN bParam)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWSetLSR)
	{
		ret = stBeTopHwFunction.BE_TOP_HWSetLSR(bParam);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_SetInputLagTest(UINT32 bParam)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWSetLag)
	{
		ret = stBeTopHwFunction.BE_TOP_HWSetLag(bParam);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_SetInputLagPattern(LX_BE_INPUT_LAG_PATTERN_T *pstParams)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWSetLagPattern)
	{
		ret = stBeTopHwFunction.BE_TOP_HWSetLagPattern(pstParams);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_SetLSRParam(LX_BE_LSR_T *pstParams)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWSetLSRParam)
	{
		ret = stBeTopHwFunction.BE_TOP_HWSetLSRParam(pstParams);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_SetGSR(LX_BE_GSR_T *pstParams)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWSetGSR)
	{
		ret = stBeTopHwFunction.BE_TOP_HWSetGSR(pstParams);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_GetGSRStatus(BOOLEAN *pbParam)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWGetGSRStatus)
	{
		ret = stBeTopHwFunction.BE_TOP_HWGetGSRStatus(pbParam);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_GetGSRStressCount(UINT32 *pu32Param)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWGetGSRStressCount)
	{
		ret = stBeTopHwFunction.BE_TOP_HWGetGSRStressCount(pu32Param);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_SetCPC(UINT32 u32Param)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWSetCPC)
	{
		ret = stBeTopHwFunction.BE_TOP_HWSetCPC(u32Param);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_GetOSDAlphaAPL(LX_BE_LUT_T *pstParams)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWGetOSDAlphaAPL)
	{
		ret = stBeTopHwFunction.BE_TOP_HWGetOSDAlphaAPL(pstParams);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_SetOSDRGBLevel(LX_BE_OSD_RGB_LEVEL_T *pstParams)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWSetOSDRGBLevel)
	{
		ret = stBeTopHwFunction.BE_TOP_HWSetOSDRGBLevel(pstParams);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_SetDispMode(LX_BE_DISP_MODE_T *pstParams)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWSetDispMode)
	{
		ret = stBeTopHwFunction.BE_TOP_HWSetDispMode(pstParams);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_SetVideoVReverse(BOOLEAN bParam)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWSetVideoVReverse)
	{
		ret = stBeTopHwFunction.BE_TOP_HWSetVideoVReverse(bParam);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_SetFRCStatus(UINT32 u32Param)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWSetFRCStatus)
	{
		ret = stBeTopHwFunction.BE_TOP_HWSetFRCStatus(u32Param);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_InformFBDEVStatus(LX_BE_FBDEV_STATUS_T *pstParams)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWInformFBDEVStatus)
	{
		ret = stBeTopHwFunction.BE_TOP_HWInformFBDEVStatus(pstParams);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_GetFWOSDStatus(LX_BE_FW_OSD_STATUS_T *pstParams)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWGetFWOSDStatus)
	{
		ret = stBeTopHwFunction.BE_TOP_HWGetFWOSDStatus(pstParams);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

int BE_TOP_HAL_ProcHandler(BE_TOP_PROC_ID_T proc_id, struct seq_file* m, void* data)
{
    int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWProcHandler)
    {
		ret = stBeTopHwFunction.BE_TOP_HWProcHandler(proc_id, m, data);
    }
    else
    {
        ret = RET_ERROR;
    }

    return ret;
}

int BE_TOP_HAL_Get_PatternInfo(void *pParam, UINT32 *size)
{
	int ret = RET_OK;

	if(stBeTopHwFunction.BE_TOP_HWGetPatternInfo)
	{
		ret = stBeTopHwFunction.BE_TOP_HWGetPatternInfo(pParam, size);
	}
	else
	{
		if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_ERROR)
		{
			BE_ERROR("BE_TOP_HAL  ERROR! This function is not supported!\n");
			ret = RET_ERROR;
		}
		else if (gHalFuncSupportDbgLevel == BE_DBG_LEVEL_WARN)
		{
			BE_ERROR("BE_TOP_HAL  WARNING! This function is not supported!\n");
		}
	}

	return ret;
}

/** @} */
