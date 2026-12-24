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
 *  main configuration file for de device
 *  de device will teach you how to make device driver with new platform.
 *
 *  author      dongho7.park (dongho7.park@lge.com)
 *  version     1.0
 *  date        2009.12.30
 *  note        Additional information.
 *
 *  @addtogroup lg1150_de
 *  @{
 */

/*----------------------------------------------------------------------------------------
    Control Constants
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    File Inclusions
----------------------------------------------------------------------------------------*/
#include "os_util.h"
#include "de_ver_def.h"
#include "de_cfg.h"
#include "de_def.h"
//#ifdef PLATFORM_FPGA
#ifndef INCLUDE_KDRV_BE
#include "../be/be_cfg.h"
#endif
#ifdef USE_KDRV_CODES_FOR_M17
#include "m17/de/de_cfg_m17.h"
#endif
#ifdef USE_KDRV_CODES_FOR_L18
#include "l18/de/de_cfg_l18.h"
#endif
#ifdef USE_KDRV_CODES_FOR_O18
#include "o18/de/de_cfg_o18.h"
#endif
#ifdef USE_KDRV_CODES_FOR_M19
#include "m19/de/de_cfg_m19.h"
#endif
#ifdef USE_KDRV_CODES_FOR_O20
#include "o20/de/de_cfg_o20.h"
#endif
#ifdef USE_KDRV_CODES_FOR_E60
#include "e60/de/de_cfg_e60.h"
#endif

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

/*----------------------------------------------------------------------------------------
    External Variables
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    global Variables
----------------------------------------------------------------------------------------*/
LX_DE_MEM_CFG_T gMemCfgDe[] =
{
	// [0] for m17
	{
#ifdef USE_KDRV_CODES_FOR_M17
		{
			{   "fw_led", 0, VIDEO_M17_FIRMWARE_MEM_SIZE_OF_LED } ,
			{   "fw_ipc", 0, VIDEO_M17_FIRMWARE_MEM_SIZE_OF_IPC } ,
			{   "fw_de",  0, VIDEO_M17_FIRMWARE_MEM_SIZE_OF_DE  } ,
		},
		.frame_name = "DE_FRM",
		.frame_base = 0,
		.frame_size = VIDEO_M17_MEM_SIZE_OF_FRAME_DE,
#else
	.frame_name = "",
	.frame_base = 0,
	.frame_size = 0
#endif
	},

	// [1] for m17 1.5GB
	{
#ifdef USE_KDRV_CODES_FOR_M17
		{
			{   "fw_led", 0, VIDEO_M17_FIRMWARE_MEM_SIZE_OF_LED } ,
			{   "fw_ipc", 0, VIDEO_M17_FIRMWARE_MEM_SIZE_OF_IPC } ,
			{   "fw_de",  0, VIDEO_M17_FIRMWARE_MEM_SIZE_OF_DE  } ,
		},
		.frame_name = "DE_FRM",
		.frame_base = 0,
		.frame_size = VIDEO_M17_MEM_SIZE_OF_FRAME_DE_15GB,
#else
	.frame_name = "",
	.frame_base = 0,
	.frame_size = 0
#endif
	},

	// [2] for l18
	{
#ifdef USE_KDRV_CODES_FOR_L18
		{
			{   "fw_de",  0, VIDEO_L18_FIRMWARE_MEM_SIZE_OF_DE  } ,
		},
		.frame_name = "DE_FRM",
		.frame_base = 0,
		.frame_size = VIDEO_L18_MEM_SIZE_OF_FRAME_DE,
#else
	.frame_name = "",
	.frame_base = 0,
	.frame_size = 0
#endif
	},

	// [3] for O18 FPGA
	{
#ifdef USE_KDRV_CODES_FOR_O18
		{
			{   "fw_led", 0, VIDEO_O18_FIRMWARE_MEM_SIZE_OF_LED } ,
			{   "fw_ipc", 0, VIDEO_O18_FIRMWARE_MEM_SIZE_OF_IPC } ,
			{   "fw_de",  0, VIDEO_O18_FIRMWARE_MEM_SIZE_OF_DE  } ,
		},
		.frame_name = "DE_FRM",
		.frame_base = 0,
		.frame_size = VIDEO_O18_MEM_SIZE_OF_FRAME_DE,
#else
	.frame_name = "",
	.frame_base = 0,
	.frame_size = 0
#endif
	},

	// [4] for M19 FPGA
	{
#ifdef USE_KDRV_CODES_FOR_M19
		{
			{   "fw_led", 0, VIDEO_M19_FIRMWARE_MEM_SIZE_OF_LED } ,
			{   "fw_ipc", 0, VIDEO_M19_FIRMWARE_MEM_SIZE_OF_IPC } ,
			{   "fw_de",  0, VIDEO_M19_FIRMWARE_MEM_SIZE_OF_DE  } ,
		},
		.frame_name = "DE_FRM",
		.frame_base = 0,
		.frame_size = VIDEO_M19_MEM_SIZE_OF_FRAME_DE,
#else
	.frame_name = "",
	.frame_base = 0,
	.frame_size = 0
#endif
	},

};

LX_DE_MEM_CFG_T gMemCfgDeFrameC[] =
{
    // for chroma buffer on E bus.
	{
#ifdef USE_KDRV_CODES_FOR_O18
		{
			{   "fw_led", 0, VIDEO_O18_FIRMWARE_MEM_SIZE_OF_LED } ,
			{   "fw_ipc", 0, VIDEO_O18_FIRMWARE_MEM_SIZE_OF_IPC } ,
			{   "fw_de",  0, VIDEO_O18_FIRMWARE_MEM_SIZE_OF_DE  } ,
		},

		.frame_name = "DE_FRAME_C",
		.frame_base = 0x0,
		.frame_size = VIDEO_O18_MEM_SIZE_OF_FRAME_C,
#endif
	},
};

LX_DE_CH_MEM_T gMemCfgDePreW[] =
{
	// for m17 1.5GB model
	{
#ifdef USE_KDRV_CODES_FOR_M17
		.fw_name = "DE_PreW",
		.fw_base = 0x0,
		.fw_size = VIDEO_M17_MEM_SIZE_OF_FRAME_PREW_15GB,
#endif
#ifdef USE_KDRV_CODES_FOR_M19
		.fw_name = "DE_PreW",
		.fw_base = 0x0,
		.fw_size = VIDEO_M19_MEM_SIZE_OF_FRAME_PREW_15GB,
#endif

	},
	// for m17 2GB/3GB model
	{
#ifdef USE_KDRV_CODES_FOR_M17
		.fw_name = "DE_PreW",
		.fw_base = 0x0,
		.fw_size = VIDEO_M17_MEM_SIZE_OF_FRAME_PREW,
#endif
#ifdef USE_KDRV_CODES_FOR_M19
		.fw_name = "DE_PreW",
		.fw_base = 0x0,
		.fw_size = VIDEO_M19_MEM_SIZE_OF_FRAME_PREW,
#endif

	},
};

LX_DE_CH_MEM_T gMemCfgDeFW[] =
{
	// [0] 
	{
#if defined(USE_KDRV_CODES_FOR_O18) || defined(USE_KDRV_CODES_FOR_M19)
		.fw_name = "DE_FW_LBUS",
		.fw_base = 0x0,
		.fw_size = 0x100000,// 1 MB
#else
		.fw_name = "DE_FW_LBUS",
		.fw_base = 0,
		.fw_size = 0,
#endif
	},

	// [1]  for  M1 MCU1 + shared mem
	{
#ifdef USE_KDRV_CODES_FOR_O18
		.fw_name = "DE_FW_MCU1",
		.fw_base = 0x0,
		.fw_size = 0x400000,// 4 MB
#else
		.fw_name = "DE_FW_MCU1",
		.fw_base = 0,
		.fw_size = 0,
#endif
	},

	// [2] for  M1 MCU0
	{
#if defined(USE_KDRV_CODES_FOR_O18) || defined(USE_KDRV_CODES_FOR_M19)
		.fw_name = "DE_FW_MCU0",
		.fw_base = 0x0,
		.fw_size = 0x400000,// 4 MB
#else
		.fw_name = "DE_FW_MCU0",
		.fw_base = 0,
		.fw_size = 0,
#endif
	},

	// [3] for O18 M0 MCU resereved
	{
#ifdef USE_KDRV_CODES_FOR_O18
		.fw_name = "DE_FW_MCU",
		.fw_base = 0x0,
		.fw_size = 0x100000,//
#else
		.fw_name = "DE_FW_MCU",
		.fw_base = 0,
		.fw_size = 0,
#endif
	},
};

/* AVTASK-343 */
LX_DE_CH_MEM_T gMemCfgDeFwO20[] =
{
	// [0] for MCU0
	{
		.fw_name = "DE_FW_O20_MCU0",
		.fw_base = 0x0,
		.fw_size = 0x00400000,// 4 MB
	},
	// [1] for MCU1
	{
		.fw_name = "DE_FW_O20_MCU1",
		.fw_base = 0x0,
		.fw_size = 0x00400000,// 4 MB
	},
	// [2] for MCU2
	{
		.fw_name = "DE_FW_O20_MCU2",
		.fw_base = 0x0,
		.fw_size = 0x01600000,//22 MB
	},
	// [3] for MCU3
	{
		.fw_name = "DE_FW_O20_MCU3",
		.fw_base = 0x0,
		.fw_size = 0x00200000,// 2 MB
	},
	// [4] for SHARED
	{
		.fw_name = "DE_FW_O20_SHARED",
		.fw_base = 0x0,
		.fw_size = 0x00200000,// 2 MB
	},
	// [5] for DNN
	{
		.fw_name = "DE_FW_O20_DNN",
		.fw_base = 0x0,
		.fw_size = 0x01800000,// 24MB : 20190611:AVTASK-343 19MB -> 23MB(+4),20190905:AVTASK-343 23MB -> 24MB(+1)
	},
	// [6] for MCU4
	{
		.fw_name = "DE_FW_O20_MCU4",
		.fw_base = 0x0,
		.fw_size = 0x00200000,// 2 MB : 20190611:new
	},
};

/* AVTASK-343 */
LX_DE_CH_MEM_T gMemCfgDeFwE60[] =
{
	// [0] for MCU0
	{
		.fw_name = "DE_FW_E60_MCU0",
		.fw_base = 0x0,
		.fw_size = 0x00400000,// 4 MB
	},
	// [1] for MCU1
	{
		.fw_name = "DE_FW_E60_MCU1",
		.fw_base = 0x0,
		.fw_size = 0x00400000,// 4 MB
	},
	// [2] for MCU2
	{
		.fw_name = "DE_FW_E60_MCU2",
		.fw_base = 0x0,
		.fw_size = 0x00A00000,//10 MB : 20200527:22MB->10MB(-12)
	},
	// [3] for MCU3
	{
		.fw_name = "DE_FW_E60_MCU3",
		.fw_base = 0x0,
		.fw_size = 0x00200000,// 2 MB
	},
	// [4] for SHARED
	{
		.fw_name = "DE_FW_E60_SHARED",
		.fw_base = 0x0,
		.fw_size = 0x00200000,// 2 MB
	},
	// [5] for DNN
	{
		.fw_name = "DE_FW_E60_DNN",
		.fw_base = 0x0,
		.fw_size = 0x00A00000,//10 MB : 20190611:19MB->23MB(+4),20190905:23MB->24MB(+1),20200527:24MB->10MB(-14)
	},
	// [6] for MCU4
	{
		.fw_name = "DE_FW_E60_MCU4",
		.fw_base = 0x0,
		.fw_size = 0x00000000,// 0 MB : 20190611:new,20200527:2MB->0MB(-2)
	},
};


LX_DE_MEM_CFG_T gMemCfgHDR[] =
{
    {
#ifdef USE_KDRV_CODES_FOR_M17
        .frame_name = "HDR",
        .frame_base = 0,
		.frame_size = VIDEO_M17_HDR_IPC_MEM_SIZE,
#elif defined(USE_KDRV_CODES_FOR_M19)
        .frame_name = "HDR",
        .frame_base = 0,
		.frame_size = VIDEO_M19_HDR_IPC_MEM_SIZE,
#else
		.frame_name = "HDR",
		.frame_base = 0,
		.frame_size = 0,
#endif
	},
	{
#ifdef USE_KDRV_CODES_FOR_O18
        .frame_name = "HDR",
        .frame_base = 0,
		.frame_size = VIDEO_O18_HDR_IPC_MEM_SIZE,
#else
		.frame_name = "HDR",
		.frame_base = 0,
		.frame_size = 0,
#endif
	},
	{
#ifdef USE_KDRV_CODES_FOR_O20
        .frame_name = "HDR",
        .frame_base = 0,
		.frame_size = VIDEO_O20_HDR_IPC_MEM_SIZE,
#else
		.frame_name = "HDR",
		.frame_base = 0,
		.frame_size = 0,
#endif
	},
	{
#ifdef USE_KDRV_CODES_FOR_E60
        .frame_name = "HDR",
        .frame_base = 0,
		.frame_size = VIDEO_E60_HDR_IPC_MEM_SIZE,
#else
		.frame_name = "HDR",
		.frame_base = 0,
		.frame_size = 0,
#endif
	}

};

LX_DE_MEM_CFG_T gMemCfgBT_CMA[] =
{
    {
#ifdef USE_KDRV_CODES_FOR_M17
        .frame_name = "BT",
        .frame_base = 0,
        .frame_size = VIDEO_M17_MEM_SIZE_OF_FRAME_DELAY,
#elif defined(USE_KDRV_CODES_FOR_M19)
        .frame_name = "BT",
        .frame_base = 0,
        .frame_size = VIDEO_M19_MEM_SIZE_OF_FRAME_DELAY,
#else
		.frame_name = "BT",
		.frame_base = 0,
		.frame_size = 0,
#endif
	},

    {
#ifdef USE_KDRV_CODES_FOR_O18
        .frame_name = "BT",
        .frame_base = 0,
        .frame_size = VIDEO_O18_MEM_SIZE_OF_FRAME_DELAY,
#else
		.frame_name = "BT",
		.frame_base = 0,
		.frame_size = 0,
#endif
	}

};

LX_DE_MEM_CFG_T gMemCfgVT_CMA[] =
{
	{
#ifdef USE_KDRV_CODES_FOR_M17
		.frame_name = "VT2K",
		.frame_base = 0,
		.frame_size = VIDEO_M17_MEM_SIZE_OF_VT_2K,
#elif defined(USE_KDRV_CODES_FOR_M19)
		.frame_name = "VT2K",
		.frame_base = 0,
		.frame_size = VIDEO_M19_MEM_SIZE_OF_VT_2K,
#else
		.frame_name = "VT",
		.frame_base = 0,
		.frame_size = 0,
#endif
	},

    {
#ifdef USE_KDRV_CODES_FOR_M17
        .frame_name = "VT4K",
        .frame_base = 0,
        .frame_size = VIDEO_M17_MEM_SIZE_OF_VT_4K,
#elif defined(USE_KDRV_CODES_FOR_M19)
        .frame_name = "VT4K",
        .frame_base = 0,
        .frame_size = VIDEO_M19_MEM_SIZE_OF_VT_4K,
#else
		.frame_name = "VT",
		.frame_base = 0,
		.frame_size = 0,
#endif
	},

	{
#ifdef USE_KDRV_CODES_FOR_O18
		.frame_name = "VT2K",
		.frame_base = 0,
		.frame_size = VIDEO_O18_MEM_SIZE_OF_VT_2K,
#else
		.frame_name = "VT",
		.frame_base = 0,
		.frame_size = 0,
#endif
	},

    {
#ifdef USE_KDRV_CODES_FOR_O18
        .frame_name = "VT4K",
        .frame_base = 0,
        .frame_size = VIDEO_O18_MEM_SIZE_OF_VT_4K,
#else
		.frame_name = "VT",
		.frame_base = 0,
		.frame_size = 0,
#endif
	}

};

LX_DE_CH_MEM_T gMemCfgO18[] =
{
#ifdef USE_KDRV_CODES_FOR_O18
	// [0] de_prew_m0_96
    {
        .fw_name = "DE_PREW_M0_96",
        .fw_base = 0,
        .fw_size = O18_DE_MEM_SIZE_PREW_M0_96,
	},
	// [1] de_frm_m1_96
	{
		.fw_name = "DE_FRM_M1_96",
		.fw_base = 0,
		.fw_size = O18_DE_MEM_SIZE_FRM_M1_96,
	},
	// [2] de_frm_m2_96
	{
		.fw_name = "DE_FRM_M2_96",
		.fw_base = 0,
		.fw_size = O18_DE_MEM_SIZE_FRM_M2_96,
	},
	// [3] de_prew_m0_80
	{
        .fw_name = "DE_PREW_M0_80",
        .fw_base = 0,
        .fw_size = O18_DE_MEM_SIZE_PREW_M0_80,
	},
	// [4] de_frm_m1_80
	{
        .fw_name = "DE_FRM_M1_80",
        .fw_base = 0,
        .fw_size = O18_DE_MEM_SIZE_FRM_M1_80,
	},
	// [5] de_frm_m2_80
	{
        .fw_name = "DE_FRM_M1_80",
        .fw_base = 0,
        .fw_size = O18_DE_MEM_SIZE_FRM_M2_80,
	},
	// [6] de_bt_m1
	{
        .fw_name = "DE_BT_M1",
        .fw_base = 0,
        .fw_size = O18_DE_MEM_SIZE_BT_M1,
	},
	// [7] de_bt_m2
	{
        .fw_name = "DE_BT_M2",
        .fw_base = 0,
        .fw_size = O18_DE_MEM_SIZE_BT_M2,
	},
	// [8] de_vt_m1
	{
        .fw_name = "DE_VT_M1",
        .fw_base = 0,
        .fw_size = O18_DE_MEM_SIZE_VT_M1,
	},
	// [9] de_vt_m2
	{
        .fw_name = "DE_VT_M2",
        .fw_base = 0,
        .fw_size = O18_DE_MEM_SIZE_VT_M2,
	},
#endif
};

LX_DE_CH_MEM_T gMemCfgM19[] =
{
#ifdef USE_KDRV_CODES_FOR_M19
	// [0] de_prew_m0
    {
        .fw_name = "DE_PREW_M0",
        .fw_base = 0,
        .fw_size = M19_DE_MEM_SIZE_PREW_M0 + M19_DE_MEM_SIZE_FRC_M0,
	},
	// [1] de_frm_m0
	{
		.fw_name = "DE_FRM_M0",
		.fw_base = 0,
		.fw_size = M19_DE_MEM_SIZE_FRM_M0,
	},
	// [2] de_frm_m1
	{
		.fw_name = "DE_FRM_M1",
		.fw_base = 0,
		.fw_size = M19_DE_MEM_SIZE_FRM_M1,
	},
	// [3] de_bt_m0
	{
        .fw_name = "DE_BT_M0",
        .fw_base = 0,
        .fw_size = M19_DE_MEM_SIZE_BT_M0,
	},
	// [4] de_bt_m1
	{
        .fw_name = "DE_BT_M1",
        .fw_base = 0,
        .fw_size = M19_DE_MEM_SIZE_BT_M1,
	},
	// [5] de_vt_m0
	{
        .fw_name = "DE_VT_M0",
        .fw_base = 0,
        .fw_size = M19_DE_MEM_SIZE_VT_M0,
	},
	// [6] de_vt_m1
	{
        .fw_name = "DE_VT_M1",
        .fw_base = 0,
        .fw_size = M19_DE_MEM_SIZE_VT_M1,
	},
#endif
};

LX_DE_CH_MEM_T gMemCfgO20[] =
{
#ifdef USE_KDRV_CODES_FOR_O20
	// [0] de_prew_m0
    {
        .fw_name = "DE_PREW_M0",
        .fw_base = 0,
        .fw_size = O20_DE_MEM_SIZE_PREW_M0,
	},
	// [1] de_frm_m0
	{
		.fw_name = "DE_FRM_M0",
		.fw_base = 0,
		.fw_size = O20_DE_MEM_SIZE_FRM_M0,
	},
	// [2] de_frm_m1
	{
		.fw_name = "DE_FRM_M1",
		.fw_base = 0,
		.fw_size = O20_DE_MEM_SIZE_FRM_M1,
	},
	// [3] de_bt_m0
	{
        .fw_name = "DE_BT_M0",
        .fw_base = 0,
        .fw_size = O20_DE_MEM_SIZE_BT_M0,
	},
	// [4] de_bt_m1
	{
        .fw_name = "DE_BT_M1",
        .fw_base = 0,
        .fw_size = O20_DE_MEM_SIZE_BT_M1,
	},
	// [5] de_vt_m0
	{
        .fw_name = "DE_VT_M0",
        .fw_base = 0,
        .fw_size = O20_DE_MEM_SIZE_VT_M0,
	},
	// [6] de_vt_m1
	{
        .fw_name = "DE_VT_M1",
        .fw_base = 0,
        .fw_size = O20_DE_MEM_SIZE_VT_M1,
	},
#endif
};

LX_DE_CH_MEM_T gMemCfgO20T[] =
{
#ifdef USE_KDRV_CODES_FOR_O20
	// [0] de_prew_m0
    {
        .fw_name = "DE_PREW_M0",
        .fw_base = 0,
        .fw_size = O20_DE_MEM_SIZE_PREW_M0,
	},
	// [1] de_frm_m0
	{
		.fw_name = "DE_FRM_M0",
		.fw_base = 0,
		.fw_size = O20T_DE_MEM_SIZE_FRM_M0,
	},
	// [2] de_frm_m1
	{
		.fw_name = "DE_FRM_M1",
		.fw_base = 0,
		.fw_size = O20T_DE_MEM_SIZE_FRM_M1,
	},
	// [3] de_bt_m0
	{
        .fw_name = "DE_BT_M0",
        .fw_base = 0,
        .fw_size = O20T_DE_MEM_SIZE_BT_M0,
	},
	// [4] de_bt_m1
	{
        .fw_name = "DE_BT_M1",
        .fw_base = 0,
        .fw_size = O20T_DE_MEM_SIZE_BT_M1,
	},
	// [5] de_vt_m0
	{
        .fw_name = "DE_VT_M0",
        .fw_base = 0,
        .fw_size = O20T_DE_MEM_SIZE_VT_M0,
	},
	// [6] de_vt_m1
	{
        .fw_name = "DE_VT_M1",
        .fw_base = 0,
        .fw_size = O20T_DE_MEM_SIZE_VT_M1,
	},
#endif
};

LX_DE_CH_MEM_T gMemCfgE60[] =
{
#ifdef USE_KDRV_CODES_FOR_E60
	// [0] de_prew_m0
    {
        .fw_name = "DE_PREW_M0",
        .fw_base = 0,
        .fw_size = E60_DE_MEM_SIZE_PREW_M0,
	},
	// [1] de_frm_m1
	{
		.fw_name = "DE_FRM_M1",
		.fw_base = 0,
		.fw_size = E60_DE_MEM_SIZE_FRM_M1,
	},
	// [2] de_frm_m2
	{
		.fw_name = "DE_FRM_M2",
		.fw_base = 0,
		.fw_size = E60_DE_MEM_SIZE_FRM_M2,
	},
	// [3] de_bt_m0
	{
        .fw_name = "DE_BT_M0",
        .fw_base = 0,
        .fw_size = E60_DE_MEM_SIZE_BT_M0,
	},
	// [4] de_bt_m1
	{
        .fw_name = "DE_BT_M1",
        .fw_base = 0,
        .fw_size = E60_DE_MEM_SIZE_BT_M1,
	},
	// [5] de_vt_m1
	{
        .fw_name = "DE_VT_M1",
        .fw_base = 0,
        .fw_size = (E60_DE_MEM_SIZE_VT_M1_VTG+E60_DE_MEM_SIZE_VT_M1_GAV),
	},
	// [6] de_vt_m2
	{
        .fw_name = "DE_VT_M2",
        .fw_base = 0,
        .fw_size = (E60_DE_MEM_SIZE_VT_M2_VTG+E60_DE_MEM_SIZE_VT_M2_GAV),
	},
#endif
};


LX_DE_MEM_CFG_T *gpDeMem = &gMemCfgDe[2];
LX_DE_MEM_CFG_T *gpDeMemC = &gMemCfgDeFrameC[0];   // for C buffer

#ifndef INCLUDE_KDRV_BE
BE_MEM_CFG_T gMemCfgBe[] =
{
	//[00] M14B0
	{
		{
			{	"fw_frc",	0x00000000,	0x00000000	},
			{	"fw_wcg",	0x00000000,	0x00004000	},
			{	"fw_led",	0x00000000,	0x00010000	},
			{	"fw_hdr",	0x00000000,	0x00008000	},
			{	"fw_ipc",	0x00000000,	0x00004000	},
			{	"fw_dnn",	0x00000000,	0x00000000	}
		},
		.frame_name = "BE_FRM",
		.frame_base = 0x00000000,
		.frame_size = 0x051E0000
	},

	//[01] H15
	{
		{
			{	"fw_frc",	0x00000000,	0x00000000	},
			{	"fw_wcg",	0x00000000,	0x00008000	},
			{	"fw_led",	0x00000000,	0x00010000	},
			{	"fw_hdr",	0x00000000,	0x00004000	},
			{	"fw_ipc",	0x00000000,	0x00300000	},
			{	"fw_dnn",	0x00000000,	0x00000000	}
		},
		.frame_name = "BE_FRM",
		.frame_base = 0x00000000,
		.frame_size = 0x00000000
	},

	//[02] M16, M17A0/B0
	{
		{
			{	"fw_frc",	0x00000000,	0x00000000	},
			{	"fw_wcg",	0x00000000,	0x00008000	},
			{	"fw_led",	0x00000000,	0x00010000	},
			{	"fw_hdr",	0x00000000,	0x00000000	},
			{	"fw_ipc",	0x00000000,	0x00300000	},
			{	"fw_dnn",	0x00000000,	0x00000000	}
		},
		.frame_name = "BE_FRM",
		.frame_base = 0x00000000,
		.frame_size = 0x00000000 // 0 MB
	},

	//[03] M17C0 - Not Used
	{
		{
			{	"fw_frc",	0x00000000,	0x00000000	},
			{	"fw_wcg",	0x00000000,	0x00040000	},
			{	"fw_led",	0x00000000,	0x00014000	},
			{	"fw_hdr",	0x00000000,	0x00004000	},
			{	"fw_ipc",	0x00000000,	0x00300000	},
			{	"fw_dnn",	0x00000000,	0x00000000	}
		},
		.frame_name = "BE_FRM",
		.frame_base = 0x00000000,
		.frame_size = 0x00000000 // 0 MB
	},

	//[04] L18
	{
		{
			{	"fw_frc",	0x00000000,	0x00000000	},
			{	"fw_wcg",	0x00000000,	0x00000000	},
			{	"fw_led",	0x00000000,	0x00000000	},
			{	"fw_hdr",	0x00000000,	0x00000000	},
			{	"fw_ipc",	0x00000000,	0x00300000	},
			{	"fw_dnn",	0x00000000,	0x00000000	}
		},
		.frame_name = "BE_FRM",
		.frame_base = 0x00000000,
		.frame_size = 0x00000000 // 0 MB
	},

	//[05] O18
	{
		{
			{	"fw_frc",	0x00000000,	0x00000000	},
			{	"fw_wcg",	0x00000000,	0x00180000	},
			{	"fw_led",	0x00000000,	0x00000000	},
			{	"fw_hdr",	0x00000000,	0x00004000	},
			{	"fw_ipc",	0x00000000,	0x00300000	},
			{	"fw_dnn",	0x00000000,	0x00000000	}
		},
		.frame_name = "BE_FRM",
		.frame_base = 0x00000000,
		.frame_size = 0x00000000 // 0 MB
	},

	//[06] O20 FPGA
	{
		{
			{	"fw_frc",	0x00000000,	0x00000000	},
			{	"fw_wcg",	0x00000000,	0x00180000	},
			{	"fw_led",	0x00000000,	0x00000000	},
			{	"fw_hdr",	0x00000000,	0x00004000	},
			{	"fw_ipc",	0x00000000,	0x00300000	},
			{	"fw_dnn",	0x00000000,	0x00300000	}//3MB:DNN,FaceDet
		},
		.frame_name = "BE_FRM",
		.frame_base = 0x00000000,
		.frame_size = 0x00000000
	},

	//[07] E60 FPGA
	{
		{
			{	"fw_frc",	0x00000000,	0x00000000	},
			{	"fw_wcg",	0x00000000,	0x00180000	},
			{	"fw_led",	0x00000000,	0x00000000	},
			{	"fw_hdr",	0x00000000,	0x00004000	},
			{	"fw_ipc",	0x00000000,	0x00300000	},
			{	"fw_dnn",	0x00000000,	0x00300000	}//3MB:DNN,FaceDet
		},
		.frame_name = "BE_FRM",
		.frame_base = 0x00000000,
		.frame_size = 0x00000000
	}
};

BE_FRM_MEM_CFG_T gMemCfgBeFrc[] =
{
	// [0] M16Ax, M16Bx 1.5G
	{
		.frame_name = "BE_FRC_M16B_1_5G",
		.frame_base = 0x00000000,
		.frame_size = 0x01c00000 // 76 -> 28 MB
	},
	// [1] M16P
	{
		.frame_name = "BE_FRC_M16B_2G",
		.frame_base = 0x00000000,
		.frame_size = 0x00000000 // 192MB -> 0MB
	},
	// [2] O18_FPP, 96bit M0, 80bit M0
	{
		.frame_name = "BE_FRC_O18_FPP",
		.frame_base = 0x00000000,
		.frame_size = 0x01300000 // 19MB
	},
	// [3] O18_FRC0, 96bit M2, 80bit M2
	{
		.frame_name = "BE_FRC_O18_FRC0",
		.frame_base = 0x00000000,
		.frame_size = 0x01E00000 // 30MB
	},
	// [4] O18_FRC1, 96bit M2, 80bit M2
	{
		.frame_name = "BE_FRC_O18_FRC1",
		.frame_base = 0x00000000,
		.frame_size = 0x00900000 // 9MB
	},
	// [5] O18_FRC2, 96bit M1, 80bit M1
	{
		.frame_name = "BE_FRC_O18_FRC2",
		.frame_base = 0x00000000,
		.frame_size = 0x03000000 // 48MB
	}
};

BE_FRM_MEM_CFG_T gMemCfgBeChInf[] =
{
	// [0] O20
	{
		.frame_name = "BE_CHIP_INFO_O20",
		.frame_base = 0x00000000,
		.frame_size = 0x00100000 // 1MB
	}
};

BE_MEM_CFG_T *gpBeMem = NULL;
BE_FRM_MEM_CFG_T *gpBeFrcMem = NULL;
BE_FRM_MEM_CFG_T *gpBeChInfMem = NULL;
#endif
/*----------------------------------------------------------------------------------------
    Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    Static Variables
----------------------------------------------------------------------------------------*/

/*========================================================================================
    Implementation Group
========================================================================================*/
int de_cfg_disply(void)
{
	int ret = RET_OK;
	int idx = 0;
	char *fw_name[5] = { NULL }, *frame_name = 0;
	int  fw_base[5] = { 0 },  frame_base = 0;
	int  fw_size[5] = { 0 },  frame_size = 0;
		
	fw_name[0] = gMemCfgDe[idx].fw[0].fw_name;
	fw_base[0] = gMemCfgDe[idx].fw[0].fw_base;
	fw_size[0] = gMemCfgDe[idx].fw[0].fw_size;
	fw_name[1] = gMemCfgDe[idx].fw[1].fw_name;
	fw_base[1] = gMemCfgDe[idx].fw[1].fw_base;
	fw_size[1] = gMemCfgDe[idx].fw[1].fw_size;
	fw_name[2] = gMemCfgDe[idx].fw[2].fw_name;
	fw_base[2] = gMemCfgDe[idx].fw[2].fw_base;
	fw_size[2] = gMemCfgDe[idx].fw[2].fw_size;

	frame_name = gMemCfgDe[idx].frame_name;
	frame_base = gMemCfgDe[idx].frame_base;
	frame_size = gMemCfgDe[idx].frame_size;

	DE_PRINT("List of memory map\n");
	DE_PRINT("\tframe name : %s\n", frame_name);
	DE_PRINT("\tframe base : 0x%08x\n", frame_base);
	DE_PRINT("\tframe size : %d\n", frame_size);
	DE_PRINT("\t  fw[0]\n");
	DE_PRINT("\t    name : %s\n", fw_name[0]);
	DE_PRINT("\t    base : 0x%08x\n", fw_base[0]);
	DE_PRINT("\t    size : %d\n", fw_size[0]);
	DE_PRINT("\t  fw[1]\n");
	DE_PRINT("\t    name : %s\n", fw_name[1]);
	DE_PRINT("\t    base : 0x%08x\n", fw_base[1]);
	DE_PRINT("\t    size : %d\n", fw_size[1]);
	DE_PRINT("\t  fw[2]\n");
	DE_PRINT("\t    name : %s\n", fw_name[2]);
	DE_PRINT("\t    base : 0x%08x\n", fw_base[2]);
	DE_PRINT("\t    size : %d\n", fw_size[2]);
#ifdef USE_DE_FIRMWARE_DOWNLOAD_FROM_LBUS
	DE_PRINT("\t  fw is running on L-BUS\n");
#else
	DE_PRINT("\t  fw is running on G-BUS\n");
#endif
	if(fw_size[3])
	{
		DE_PRINT("\tframe name : %s\n", fw_name[3]);
		DE_PRINT("\tframe base : 0x%08x\n", fw_base[3]);
		DE_PRINT("\tframe size : %d\n", fw_size[3]);
	}
	else
	{
		DE_PRINT("\tframe name : %s isn't allocated on external frame memory\n",\
				fw_name[3]);
	}
	if(fw_size[4])
	{
		DE_PRINT("\tframe name : %s\n", fw_name[4]);
		DE_PRINT("\tframe base : 0x%08x\n", fw_base[4]);
		DE_PRINT("\tframe size : %d\n", fw_size[4]);
	}
	else
	{
		DE_PRINT("\tframe name : %s isn't allocated on external frame memory\n",\
				fw_name[3]);
	}

	return ret;
}

int de_cfg_get_sharedmem(UINT32 page_offset, UINT32 *mem0, UINT32 *mem1, UINT32 *size)
{
	int ret = RET_OK;

	{
#ifdef USE_KDRV_CODES_FOR_M17
		*mem0 = gMemCfgDeFW[0].fw_base;
		*mem1 = gMemCfgDeFW[0].fw_base + gMemCfgDeFW[0].fw_size;
		*size = gMemCfgDeFW[0].fw_size;
#endif
#ifdef USE_KDRV_CODES_FOR_M19
		*mem0 = gMemCfgDeFW[0].fw_base;
		*mem1 = gMemCfgDeFW[0].fw_base + gMemCfgDeFW[0].fw_size;
		*size = gMemCfgDeFW[0].fw_size;
#endif
#ifdef USE_KDRV_CODES_FOR_L18
		*mem0 = VIDEO_L18_FIRMWARE_MEM_BASE_OF_DE;
		*mem1 = VIDEO_L18_FIRMWARE_MEM_BASE_OF_DE + 2 * 1024 * 1024;
		*size = 2 * 1024 * 1024;
#endif
#ifdef USE_KDRV_CODES_FOR_O18
		*mem0 = gMemCfgDeFW[1].fw_base;
		*mem1 = gMemCfgDeFW[1].fw_base + gMemCfgDeFW[1].fw_size;
		*size = gMemCfgDeFW[1].fw_size;
#endif
	}

	return ret;
}

/** @} */
