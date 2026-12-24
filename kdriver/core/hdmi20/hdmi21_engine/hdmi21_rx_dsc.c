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
 *  Brief description. 
 *  Detailed description starts here. 
 *
 *  @author		won.hur
 *  @version	1.0 
 *  @date		2019-06-27
 *  @note		Additional information. 
 */

/*----------------------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	File Inclusions
----------------------------------------------------------------------------------------*/
#include <linux/kernel.h>
#include <linux/delay.h>
#include <linux/ioport.h>	/**< For request_region, check_region etc */
#include <asm/io.h>			/**< For ioremap_nocache */
#include <linux/types.h> 	/**< size_t */
#include <linux/slab.h> 	/**< kmalloc() */
#include "../hdmi20_drv.h" 			/* For debug prints */
#include "hdmi21_hal_driver.h"		/* Device Handler */
#include "hdmi21_rx_dsc.h"
#include "hdmi21_rx_snps_vproc.h"
#include "hdmi20_cfg.h"

#include "os_util.h"

/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/
#define HDMI21_DSC_FEC_DATA_PQE_O20_CNT		(0xC9001000)
#define HDMI21_DSC_FEC_DATA_PQE_O20_BASE	(0xC9001004)
#define HDMI21_DSC_FEC_DATA_PQE_O20_SIZE	(0xC9001008)

#define HDMI21_DSC_FEC_DATA_PQE_E60_CNT		(0xC9001000)
#define HDMI21_DSC_FEC_DATA_PQE_E60_BASE	(0xC9001004)
#define HDMI21_DSC_FEC_DATA_PQE_E60_SIZE	(0xC9001008)

/*----------------------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	External Function Prototype Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Static Function Prototype Declarations
----------------------------------------------------------------------------------------*/
static void __DSC_TOP_Reg_O20A0_RdFL(UINT32 reg, UINT32 *pData);
static void __DSC_TOP_Reg_O20A0_WrFL(UINT32 reg, UINT32 data);

static void __DSC_CORE_Reg_O20A0_RdFL(UINT32 reg, UINT32 *pData);
static void __DSC_CORE_Reg_O20A0_WrFL(UINT32 reg, UINT32 data);

static void __FEC_TOP_Reg_O20A0_RdFL(UINT32 reg, UINT32 *pData);
static void __FEC_TOP_Reg_O20A0_WrFL(UINT32 reg, UINT32 data);

static int __HDMI21_DSC_Rx_Get_NumberOfSs(volatile HDMI21_HAL_RX_DEVICE_DATA *pDevHandler);
static int __HDMI21_DSC_Rx_Set_F20DscInfo(volatile HDMI21_HAL_RX_DEVICE_DATA *pDevHandler, volatile HDMI21_FEC_IPC_DATA_T *pIpc);
static int __HDMI21_DSC_Rx_Set_PPSInfo(volatile HDMI21_HAL_RX_DEVICE_DATA *pDevHandler, volatile HDMI21_FEC_IPC_DATA_T *pIpc, UINT32 startAddr);

/*----------------------------------------------------------------------------------------
	External Variables
----------------------------------------------------------------------------------------*/
extern volatile HDMI20_DEV_CONTROL_T	gHDMI21RxDevVideoControler[HDMI21__DEV_VIDEO_CONTROL_LIST_MAXNUM];
extern volatile HDMI20_DEV_CONTROL_T	gHDMI21RxDevLinkControler[HDMI21__DEV_LINK_CONTROL_LIST_MAXNUM];
extern HDMI21_HAL_MEMORY_MAPPING_T 		sDscTopHdmi21; 
extern HDMI21_HAL_MEMORY_MAPPING_T 		sDscCoreHdmi21; 
extern HDMI21_HAL_MEMORY_MAPPING_T 		sFecTopHdmi21; 

extern int gFecDbgRegOvrRide;
extern UINT32 gFecDbgDataSet[HDMI21_DSC_F20_MAXNUM];

/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/
HDMI21_DSC_TOP_REG_CTRL_O20A0_T		dscTopReg_o20a0;
HDMI21_DSC_CORE_REG_CTRL_O20A0_T	dscCoreReg_o20a0;
HDMI21_FEC_TOP_REG_CTRL_O20A0_T		fecTopReg_o20a0;

volatile HDMI21_FEC_IPC_DATA_T gF20ChipIdData;
int		gHdmi21DscShadowInitiated = -1;

/* F20 Request : Addr for F20 chip for DSC data */
UINT32 gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_MAXNUM];


/* Ace.Choi */
static volatile UINT32	*gHdmiFEC_DATA_BASE = NULL;
static volatile UINT32	*gHdmiFEC_DATA_SIZE = NULL;
static volatile UINT32	*gHdmiFEC_DATA_CNT = NULL;

static volatile UINT32	*pVx1ChipInfoVMapAddr = NULL;

static UINT32 gCfg_hactive_splnum = 0;

/* HCACTIVE/HCBLANK table for HDMI2.1 7-35/7-36 */
HDMI21_DSC_VIC_LIST_T gHdmi21DscVicList[HDMI21_DSC_SUPPORT_VIC_CNT] =
{
	{ 114, 3840,  2160, 2250,  48, 1920,  828, 1920,  828, 1920, 828,  8, 10, 72},
	{ 116, 3840,  2160, 2250,  48, 1920,  828, 1920,  828, 1920, 828,  8, 10, 72},
	{  96, 3840,  2160, 2250,  50, 1920,  720, 1920,  720, 1920, 720,  8, 10, 72},
	{ 106, 3840,  2160, 2250,  50, 1920,  720, 1920,  720, 1920, 720,  8, 10, 72},
	{  97, 3840,  2160, 2250,  60, 1920,  280, 1920,  280, 1920, 280,  8, 10, 72},
	{ 107, 3840,  2160, 2250,  60, 1920,  280, 1920,  280, 1920, 280,  8, 10, 72},
	{ 117, 3840,  2160, 2250, 100, 1920,  720, 1370,  104, 1370, 104,  8, 10, 72},
	{ 119, 3840,  2160, 2250, 100, 1920,  720, 1370,  104, 1370, 104,  8, 10, 72},
	{ 118, 3840,  2160, 2250, 120, 1920,  280, 1130,  104, 1130, 104,  8, 10, 72},
	{ 120, 3840,  2160, 2250, 120, 1920,  280, 1130,  104, 1130, 104,  8, 10, 72},
	{ 115, 4096,  2160, 2250,  48, 2048,  700, 2048,  700, 2048, 700,  8, 10, 72},
	{ 101, 4096,  2160, 2250,  50, 2048,  592, 2048,  592, 2048, 592,  8, 10, 72},
	{ 102, 4096,  2160, 2250,  60, 2048,  152, 2048,  152, 2048, 152,  8, 10, 72},
	{ 218, 4096,  2160, 2250, 100, 2048,  592, 2048,  592, 1376,  96,  8, 10, 72},
	{ 219, 4096,  2160, 2250, 120, 2048,  152, 2048,  152, 1131,  96,  8, 10, 72},
	{ 124, 5120,  2160, 2475,  48, 2560,  256, 2560,  256, 2560, 256,  8, 10, 297},
	{ 125, 5120,  2160, 2250,  50, 2560,  484, 2560,  484, 2560, 484,  8, 10, 72},
	{ 126, 5120,  2160, 2250,  60, 2307,  144, 2307,  144, 2307, 144,  8, 10, 72},
	{ 127, 5120,  2160, 2250, 100, 2560,  484, 2560,  484, 2560, 484,  8, 10, 72},
	{ 193, 5120,  2160, 2250, 120, 2334,  104, 2334,  104, 2334, 104,  8, 10, 72},
	{ 194, 7680,  4320, 4500,  24, 3840, 1660, 2460,  816, 2460, 816, 16, 20, 144},
	{ 202, 7680,  4320, 4500,  24, 3840, 1660, 2460,  816, 2460, 816, 16, 20, 144},
	{ 195, 7680,  4320, 4400,  25, 3840, 1560, 2460,  732, 2460, 732, 16, 20, 44},
	{ 203, 7680,  4320, 4400,  25, 3840, 1560, 2460,  732, 2460, 732, 16, 20, 44},
	{ 196, 7680,  4320, 4400,  30, 3840,  660, 2360,  144, 2360, 144, 16, 20, 44},
	{ 204, 7680,  4320, 4400,  30, 3840,  660, 2360,  144, 2360, 144, 16, 20, 44},
	{ 197, 7680,  4320, 4500,  48, 3142, 1292, 2460,  816, 2460, 816, 16, 20, 144},
	{ 205, 7680,  4320, 4500,  48, 3142, 1292, 2460,  816, 2460, 816, 16, 20, 144},
	{ 198, 7680,  4320, 4400,  50, 3142, 1180, 2460,  732, 2460, 732, 16, 20, 44},
	{ 206, 7680,  4320, 4400,  50, 3142, 1180, 2460,  732, 2460, 732, 16, 20, 44},
	{ 199, 7680,  4320, 4400,  60, 3182,  140, 2380,  116, 2380, 116, 16, 20, 44},
	{ 207, 7680,  4320, 4400,  60, 3182,  140, 2380,  116, 2380, 116, 16, 20, 44},
	{ 200, 7680,  4320, 4500, 100, 2680,  784, 2680,  784, 2240, 480, 16, 20, 144},
	{ 208, 7680,  4320, 4500, 100, 2680,  784, 2680,  784, 2240, 480, 16, 20, 144},
	{ 201, 7680,  4320, 4500, 120, 2600,  100, 2600,  100, 2062, 108, 16, 20, 144},
	{ 209, 7680,  4320, 4500, 120, 2600,  100, 2600,  100, 2062, 108, 16, 20, 144},
	{ 210, 10240, 4320, 4950,  24, 4854,  912, 4854,  912, 2614, 172, 16, 20, 594},
	{ 211, 10240, 4320, 4400,  25, 4827, 1536, 4827, 1536, 2614, 500, 16, 20, 44},
	{ 212, 10240, 4320, 4500,  30, 4720,  128, 4720,  128, 4720, 128, 16, 20, 144},
	{ 213, 10240, 4320, 4950,  48, 4347,  756, 3360,  420, 2614, 172, 16, 20, 594},
	{ 214, 10240, 4320, 4400,  50, 4320, 1376, 3334,  892, 3334, 892, 16, 20, 144},
	{ 215, 10240, 4320, 4500,  60, 4187,  124, 3120,  124, 3120, 124, 16, 20, 144},
	{ 216, 10240, 4320, 4500, 100,    0,    0, 3334,  764, 2854, 520, 16, 20, 144},
	{ 217, 10240, 4320, 4500, 120,    0,    0, 3120,  124, 2587, 120, 16, 20, 144}
};

HDMI21_DSC_VIC_H_PARAM_T gHdmi21DscHParam_Frl12g[HDMI21_DSC_SUPPORT_VIC_CNT] =
{
	{ 1552,	1552,	1272,	4648,	4648,	3828,	9300,	9300,	7656},
	{ 1552,	1552,	1272,	4648,	4648,	3828,	9300,	9300,	7656},
	{ 1484,	1484,	1224,	4452,	4452,	3660,	8904,	8904,	7324},
	{ 1484,	1484,	1224,	4452,	4452,	3660,	8904,	8904,	7324},
	{ 1224,	1224,	1000,	3660,	3660,	3004,	7324,	7324,	6008},
	{ 1224,	1224,	1000,	3660,	3660,	3004,	7324,	7324,	6008},
	{ 696,	720,	588,	2080,	2164,	1768,	4164,	4332,	3540},
	{ 696,	720,	588,	2080,	2164,	1768,	4164,	4332,	3540},
	{ 560,	600,	492,	1688,	1804,	1476,	3376,	3612,	2952},
	{ 560,	600,	492,	1688,	1804,	1476,	3376,	3612,	2952},
	{ 1540,	1540,	1268,	4632,	4632,	3808,	9264,	9264,	7616},
	{ 1476,	1476,	1212,	4432,	4432,	3644,	8868,	8868,	7288},
	{ 1212,	1212,	996,	3644,	3644,	2984,	7288,	7288,	5968},
	{ 684,	684,	588,	2064,	2064,	1768,	4128,	4128,	3540},
	{ 556,	556,	492,	1668,	1668,	1476,	3336,	3336,	2952},
	{ 1368,	1368,	1120,	4104,	4104,	3356,	8212,	8212,	6712},
	{ 1452,	1452,	1192,	4356,	4356,	3564,	8712,	8712,	7132},
	{ 1200,	1200,	984,	3604,	3604,	2944,	7208,	7208,	5892},
	{ 664,	664,	528,	1984,	1984,	1592,	3972,	3972,	3184},
	{ 540,	540,	428,	1624,	1624,	1296,	3252,	3252,	2592},
	{ 1456,	1524,	1248,	4360,	4568,	3744,	8724,	9136,	7492},
	{ 1456,	1524,	1248,	4360,	4568,	3744,	8724,	9136,	7492},
	{ 1424,	1496,	1220,	4272,	4476,	3672,	8544,	8956,	7344},
	{ 1424,	1496,	1220,	4272,	4476,	3672,	8544,	8956,	7344},
	{ 1156,	1232,	1004,	3464,	3684,	3012,	6928,	7372,	6024},
	{ 1156,	1232,	1004,	3464,	3684,	3012,	6928,	7372,	6024},
	{ 664,	700,	564,	1996,	2100,	1688,	3996,	4200,	3376},
	{ 664,	700,	564,	1996,	2100,	1688,	3996,	4200,	3376},
	{ 652,	688,	548,	1952,	2052,	1652,	3904,	4108,	3304},
	{ 652,	688,	548,	1952,	2052,	1652,	3904,	4108,	3304},
	{ 516,	552,	444,	1540,	1664,	1324,	3084,	3328,	2652},
	{ 516,	552,	444,	1540,	1664,	1324,	3084,	3328,	2652},
	{ 264,	264,	216,	780,	780,	652,	1564,	1564,	1304},
	{ 264,	264,	216,	780,	780,	652,	1564,	1564,	1304},
	{ 200,	200,	172,	596,	596,	512,	1196,	1196,	1028},
	{ 200,	200,	172,	596,	596,	512,	1196,	1196,	1028},
	{ 1252,	1252,	1116,	3760,	3760,	3348,	7524,	7524,	6696},
	{ 1376,	1376,	1216,	4124,	4124,	3648,	8248,	8248,	7296},
	{ 1084,	1084,	860,	3240,	3240,	2584,	6484,	6484,	5168},
	{ 532,	580,	496,	1592,	1740,	1476,	3184,	3480,	2956},
	{ 592,	640,	504,	1776,	1924,	1520,	3552,	3848,	3040},
	{ 452,	500,	392,	1344,	1508,	1176,	2692,	3016,	2356},
	{ 0,	228,	184,	0,		684,	560,		0,	1368,	1120},
	{ 0,	172,	148,	0,		520,	432,		0,	1040,	868}
};


HDMI21_DSC_VIC_H_PARAM_T gHdmi21DscHParam_Frl10g[HDMI21_DSC_SUPPORT_VIC_CNT] =
{
	{ 1272,	1272,	1272,	3828,	3828,	3828,	7656,	7656,	7656},
	{ 1272,	1272,	1272,	3828,	3828,	3828,	7656,	7656,	7656},
	{ 1224,	1224,	1224,	3660,	3660,	3660,	7324,	7324,	7324},
	{ 1224,	1224,	1224,	3660,	3660,	3660,	7324,	7324,	7324},
	{ 1000,	1000,	1000,	3004,	3004,	3004,	6008,	6008,	6008},
	{ 1000,	1000,	1000,	3004,	3004,	3004,	6008,	6008,	6008},
	{ 560,	588,	588,	1688,	1768,	1768,	3376,	3540,	3540},
	{ 560,	588,	588,	1688,	1768,	1768,	3376,	3540,	3540},
	{ 452,	492,	492,	1356,	1476,	1476,	2716,	2952,	2952},
	{ 452,	492,	492,	1356,	1476,	1476,	2716,	2952,	2952},
	{ 1268,	1268,	1268,	3808,	3808,	3808,	7616,	7616,	7616},
	{ 1212,	1212,	1212,	3644,	3644,	3644,	7288,	7288,	7288},
	{ 996,	996,	996,	2984,	2984,	2984,	5968,	5968,	5968},
	{ 556,	556,	588,	1668,	1668,	1768,	3336,	3336,	3540},
	{ 448,	448,	492,	1336,	1336,	1476,	2676,	2676,	2952},
	{ 1120,	1120,	1120,	3356,	3356,	3356,	6712,	6712,	6712},
	{ 1192,	1192,	1192,	3564,	3564,	3564,	7132,	7132,	7132},
	{ 984,	984,	984,	2944,	2944,	2944,	5892,	5892,	5892},
	{ 528,	528,	528,	1592,	1592,	1592,	3184,	3184,	3184},
	{ 428,	428,	428,	1296,	1296,	1296,	2592,	2592,	2592},
	{ 1176,	1248,	1248,	3540,	3744,	3744,	7080,	7492,	7492},
	{ 1176,	1248,	1248,	3540,	3744,	3744,	7080,	7492,	7492},
	{ 1156,	1220,	1220,	3464,	3672,	3672,	6928,	7344,	7344},
	{ 1156,	1220,	1220,	3464,	3672,	3672,	6928,	7344,	7344},
	{ 932,	1004,	1004,	2788,	3012,	3012,	5580,	6024,	6024},
	{ 932,	1004,	1004,	2788,	3012,	3012,	5580,	6024,	6024},
	{ 528,	564,	564,	1584,	1688,	1688,	3172,	3376,	3376},
	{ 528,	564,	564,	1584,	1688,	1688,	3172,	3376,	3376},
	{ 516,	548,	548,	1548,	1652,	1652,	3096,	3304,	3304},
	{ 516,	548,	548,	1548,	1652,	1652,	3096,	3304,	3304},
	{ 404,	444,	444,	1204,	1324,	1324,	2412,	2652,	2652},
	{ 404,	444,	444,	1204,	1324,	1324,	2412,	2652,	2652},
	{ 196,	196,	216,	584,	584,	652,	1172,	1172,	1304},
	{ 196,	196,	216,	584,	584,	652,	1172,	1172,	1304},
	{ 144,	144,	172,	432,	432,	512,	864,	864,	1028},
	{ 144,	144,	172,	432,	432,	512,	864,	864,	1028},
	{ 1004,	1004,	1116,	3012,	3012,	3348,	6024,	6024,	6696},
	{ 1104,	1104,	1216,	3316,	3316,	3648,	6632,	6632,	7296},
	{ 860,	860,	860,	2584,	2584,	2584,	5168,	5168,	5168},
	{ 408,	456,	496,	1216,	1364,	1476,	2436,	2732,	2956},
	{ 456,	504,	504,	1372,	1520,	1520,	2744,	3040,	3040},
	{ 340,	392,	392,	1016,	1176,	1176,	2036,	2356,	2356},
	{ 0,	160,	184,	0,		488,	560,	0,		976,	1120},
	{ 0,	120,	148,	0,		352,	432,	0,		708,	868}
};

HDMI21_DSC_VIC_H_PARAM_T gHdmi21DscHParam_Frl8g[HDMI21_DSC_SUPPORT_VIC_CNT] =
{
	{ 1000,	1000,	1000,	3004,	3004,	3004,	6008,	6008,	6008},
	{ 1000,	1000,	1000,	3004,	3004,	3004,	6008,	6008,	6008},
	{ 956,	956,	956,	2872,	2872,	2872,	5744,	5744,	5744},
	{ 956,	956,	956,	2872,	2872,	2872,	5744,	5744,	5744},
	{ 780,	780,	780,	2344,	2344,	2344,	4692,	4692,	4692},
	{ 780,	780,	780,	2344,	2344,	2344,	4692,	4692,	4692},
	{ 428,	460,	460,	1292,	1372,	1372,	2584,	2748,	2748},
	{ 428,	460,	460,	1292,	1372,	1372,	2584,	2748,	2748},
	{ 344,	380,	380,	1028,	1148,	1148,	2056,	2296,	2296},
	{ 344,	380,	380,	1028,	1148,	1148,	2056,	2296,	2296},
	{ 996,	996,	996,	2984,	2984,	2984,	5968,	5968,	5968},
	{ 952,	952,	952,	2852,	2852,	2852,	5704,	5704,	5704},
	{ 776,	776,	776,	2324,	2324,	2324,	4652,	4652,	4652},
	{ 424,	424,	456,	1272,	1272,	1372,	2544,	2544,	2748},
	{ 336,	336,	380,	1008,	1008,	1148,	2020,	2020,	2296},
	{ 868,	868,	868,	2608,	2608,	2608,	5220,	5220,	5220},
	{ 924,	924,	924,	2776,	2776,	2776,	5552,	5552,	5552},
	{ 760,	760,	760,	2288,	2288,	2288,	4576,	4576,	4576},
	{ 396,	396,	396,	1196,	1196,	1196,	2392,	2392,	2392},
	{ 324,	324,	324,	964,	964,	964,	1932,	1932,	1932},
	{ 904,	976,	976,	2716,	2920,	2920,	5432,	5844,	5844},
	{ 904,	976,	976,	2716,	2920,	2920,	5432,	5844,	5844},
	{ 884,	952,	952,	2656,	2864,	2864,	5312,	5728,	5728},
	{ 884,	952,	952,	2656,	2864,	2864,	5312,	5728,	5728},
	{ 704,	776,	776,	2116,	2340,	2340,	4236,	4680,	4680},
	{ 704,	776,	776,	2116,	2340,	2340,	4236,	4680,	4680},
	{ 392,	424,	424,	1172,	1276,	1276,	2348,	2556,	2556},
	{ 392,	424,	424,	1172,	1276,	1276,	2348,	2556,	2556},
	{ 380,	412,	412,	1144,	1248,	1248,	2292,	2496,	2496},
	{ 380,	412,	412,	1144,	1248,	1248,	2292,	2496,	2496},
	{ 288,	328,	328,	868,	988,	988,	1740,	1980,	1980},
	{ 288,	328,	328,	868,	988,	988,	1740,	1980,	1980},
	{ 128,	128,	152,	388,	388,	452,	776,	776,	908},
	{ 128,	128,	152,	388,	388,	452,	776,	776,	908},
	{ 88,	88,		116,	268,	268,	348,	536,	536,	696},
	{ 88,	88,		116,	268,	268,	348,	536,	536,	696},
	{ 756,	756,	868,	2264,	2264,	2600,	4528,	4528,	5200},
	{ 836,	836,	944,	2508,	2508,	2840,	5016,	5016,	5680},
	{ 640,	640,	640,	1924,	1924,	1924,	3852,	3852,	3852},
	{ 280,	332,	368,	844,	992,	1104,	1688,	1984,	2208},
	{ 320,	372,	372,	968,	1116,	1116,	1936,	2232,	2232},
	{ 228,	284,	284,	688,	848,	848,	1380,	1696,	1696},
	{ 0,	96,		120,	0,		288,	360,	0,		580,	724},
	{ 0,	64,		92,		0,		188,	268,	0,		380,	540}
};

HDMI21_DSC_VIC_H_PARAM_T gHdmi21DscHParam_Frl6g[HDMI21_DSC_SUPPORT_VIC_CNT] =
{
	{ 728,	728,	728,	2180,	2180,	2180,	4360,	4360,	4360},
	{ 728,	728,	728,	2180,	2180,	2180,	4360,	4360,	4360},
	{ 696,	696,	696,	2080,	2080,	2080,	4164,	4164,	4164},
	{ 696,	696,	696,	2080,	2080,	2080,	4164,	4164,	4164},
	{ 560,	560,	560,	1688,	1688,	1688,	3376,	3376,	3376},
	{ 560,	560,	560,	1688,	1688,	1688,	3376,	3376,	3376},
	{ 300,	324,	324,	896,	980,	980,	1792,	1960,	1960},
	{ 300,	324,	324,	896,	980,	980,	1792,	1960,	1960},
	{ 232,	272,	272,	700,	816,	816,	1400,	1636,	1636},
	{ 232,	272,	272,	700,	816,	816,	1400,	1636,	1636},
	{ 720,	720,	720,	2160,	2160,	2160,	4324,	4324,	4324},
	{ 684,	684,	684,	2064,	2064,	2064,	4128,	4128,	4128},
	{ 556,	556,	556,	1668,	1668,	1668,	3336,	3336,	3336},
	{ 292,	292,	328,	876,	876,	976,	1756,	1756,	1956},
	{ 228,	228,	272,	680,	680,	816,	1360,	1360,	1636},
	{ 620,	620,	620,	1860,	1860,	1860,	3720,	3720,	3720},
	{ 664,	664,	664,	1984,	1984,	1984,	3972,	3972,	3972},
	{ 544,	544,	544,	1628,	1628,	1628,	3256,	3256,	3256},
	{ 268,	268,	268,	800,	800,	800,	1600,	1600,	1600},
	{ 212,	212,	212,	636,	636,	636,	1276,	1276,	1276},
	{ 632,	700,	700,	1892,	2100,	2100,	3784,	4200,	4200},
	{ 632,	700,	700,	1892,	2100,	2100,	3784,	4200,	4200},
	{ 616,	688,	688,	1848,	2052,	2052,	3696,	4108,	4108},
	{ 616,	688,	688,	1848,	2052,	2052,	3696,	4108,	4108},
	{ 480,	556,	556,	1444,	1664,	1664,	2888,	3332,	3332},
	{ 480,	556,	556,	1444,	1664,	1664,	2888,	3332,	3332},
	{ 252,	288,	288,	764,	864,	864,	1528,	1732,	1732},
	{ 252,	288,	288,	764,	864,	864,	1528,	1732,	1732},
	{ 248,	284,	284,	740,	840,	840,	1480,	1684,	1684},
	{ 248,	284,	284,	740,	840,	840,	1480,	1684,	1684},
	{ 176,	216,	216,	532,	652,	652,	1068,	1308,	1308},
	{ 176,	216,	216,	532,	652,	652,	1068,	1308,	1308},
	{ 64,	64,		84,		188,	188,	256,	380,	380,	512},
	{ 64,	64,		84,		188,	188,	256,	380,	380,	512},
	{ 32,	32,		60,		104,	104,	184,	208,	208,	368},
	{ 32,	32,		60,		104,	104,	184,	208,	208,	368},
	{ 504,	504,	616,	1516,	1516,	1852,	3032,	3032,	3704},
	{ 564,	564,	676,	1700,	1700,	2032,	3400,	3400,	4064},
	{ 420,	420,	420,	1268,	1268,	1268,	2536,	2536,	2536},
	{ 156,	208,	244,	468,	616,	728,	940,	1236,	1460},
	{ 188,	236,	236,	564,	712,	712,	1128,	1424,	1424},
	{ 116,	172,	172,	360,	520,	520,	720,	1040,	1040},
	{ 0,	32,		56,		0,		92,		164,	0,		184,	328},
	{ 0,	8,		36,		0,		24,		104,	0,		52,		212}
};

HDMI21_DSC_VIC_H_PARAM_T gHdmi21DscHParam_Frl3g[HDMI21_DSC_SUPPORT_VIC_CNT] =
{
	{ 316,	316,	316,	944,	944,	944,	1892,	1892,	1892},
	{ 316,	316,	316,	944,	944,	944,	1892,	1892,	1892},
	{ 300,	300,	300,	896,	896,	896,	1792,	1792,	1792},
	{ 300,	300,	300,	896,	896,	896,	1792,	1792,	1792},
	{ 232,	232,	232,	700,	700,	700,	1400,	1400,	1400},
	{ 232,	232,	232,	700,	700,	700,	1400,	1400,	1400},
	{ 100,	132,	132,	304,	384,	384,	608,	772,	772},
	{ 100,	132,	132,	304,	384,	384,	608,	772,	772},
	{ 68,	108,	108,	204,	324,	324,	412,	648,	648},
	{ 68,	108,	108,	204,	324,	324,	412,	648,	648},
	{ 312,	312,	312,	924,	924,	924,	1852,	1852,	1852},
	{ 292,	292,	292,	876,	876,	876,	1756,	1756,	1756},
	{ 228,	228,	228,	680,	680,	680,	1360,	1360,	1360},
	{ 96,	96,		128,	284,	284,	384,	568,	568,	772},
	{ 64,	64,		108,	184,	184,	324,	372,	372,	648},
	{ 248,	248,	248,	736,	736,	736,	1476,	1476,	1476},
	{ 268,	268,	268,	800,	800,	800,	1600,	1600,	1600},
	{ 212,	212,	212,	640,	640,	640,	1284,	1284,	1284},
	{ 68,	68,		68,		208,	208,	208,	416,	416,	416},
	{ 44,	44,		44,		144,	144,	144,	288,	288,	288},
	{ 220,	288,	288,	656,	864,	864,	1316,	1732,	1732},
	{ 220,	288,	288,	656,	864,	864,	1316,	1732,	1732},
	{ 212,	284,	284,	636,	840,	840,	1272,	1684,	1684},
	{ 212,	284,	284,	636,	840,	840,	1272,	1684,	1684},
	{ 144,	216,	216,	432,	656,	656,	868,	1312,	1312},
	{ 144,	216,	216,	432,	656,	656,	868,	1312,	1312},
	{ 48,	80,		80,		144,	248,	248,	292,	496,	496},
	{ 48,	80,		80,		144,	248,	248,	292,	496,	496},
	{ 48,	80,		80,		132,	236,	236,	268,	472,	472},
	{ 48,	80,		80,		132,	236,	236,	268,	472,	472},
	{ 8,	48,		48,		28,		148,	148,	56,		296,	296},
	{ 8,	48,		48,		28,		148,	148,	56,		296,	296},
	{ 0,	0,		0,		0,		0,		0,		0,		0,		0},
	{ 0,	0,		0,		0,		0,		0,		0,		0,		0},
	{ 0,	0,		0,		0,		0,		0,		0,		0,		0},
	{ 0,	0,		0,		0,		0,		0,		0,		0,		0},
	{ 132,	132,	244,	392,	392,	728,	788,	788,	1460},
	{ 160,	160,	272,	488,	488,	820,	976,	976,	1640},
	{ 92,	92,		92,		280,	280,	280,	560,	560,	560},
	{ 0,	20,		56,		0,		56,		168,	0,		112,	336},
	{ 0,	36,		36,		0,		104,	104,	0,		212,	212},
	{ 0,	8,		8,		0,		24,		24,		0,		52,		52},
	{ 0,	0,		0,		0,		0,		0,		0,		0,		0},
	{ 0,	0,		0,		0,		0,		0,		0,		0,		0}
};

/* 2020/07/15 : Need to calculate this and save */
UINT32 gFec_enc_split_number = 0;
UINT32 gFec_enc_last_split_data_cnt = 0;
UINT32 gFec_enc_data_symbol_size = 0;
UINT32 gTotal_bytes_per_line = 0;
UINT32 gFec_enc_count = 0;

/*----------------------------------------------------------------------------------------
	Function Prototypes Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Variables
----------------------------------------------------------------------------------------*/

/*========================================================================================
	Implementation Group
========================================================================================*/
void HDMI21_DSC_Rx_Set_Initialize(void)
{
	do {

		/* Mem allocate DSC Top SHDW space */
		if((dscTopReg_o20a0.shdw.addr == NULL)){
			dscTopReg_o20a0.shdw.addr = (UINT32 *)OS_KMalloc((size_t)sizeof(HDMI21_DSC_TOP_REG_O20A0_T));

		}
		else {
			OS_Free((void *)dscTopReg_o20a0.shdw.addr);
			dscTopReg_o20a0.shdw.addr = (UINT32 *)OS_KMalloc((size_t)sizeof(HDMI21_DSC_TOP_REG_O20A0_T));
		}

		/* Mem allocate DSC Core SHDW space */
		if((dscCoreReg_o20a0.shdw.addr == NULL)){
			dscCoreReg_o20a0.shdw.addr = (UINT32 *)OS_KMalloc((size_t)sizeof(HDMI21_DSC_CORE_REG_O20A0_T));

		}
		else {
			OS_Free((void *)dscCoreReg_o20a0.shdw.addr);
			dscCoreReg_o20a0.shdw.addr = (UINT32 *)OS_KMalloc((size_t)sizeof(HDMI21_DSC_CORE_REG_O20A0_T));
		}

		/* Mem allocate FEC Top SHDW space */
		if((fecTopReg_o20a0.shdw.addr == NULL)){
			fecTopReg_o20a0.shdw.addr = (UINT32 *)OS_KMalloc((size_t)sizeof(HDMI21_FEC_TOP_REG_O20A0_T));

		}
		else {
			OS_Free((void *)fecTopReg_o20a0.shdw.addr);
			fecTopReg_o20a0.shdw.addr = (UINT32 *)OS_KMalloc((size_t)sizeof(HDMI21_FEC_TOP_REG_O20A0_T));
		}

		HDMI20_INFO("DSC/FEC : Shadow approach initiated successfully\n");

		/* Initiate Chip ID data structure */
		/* #1. memset to 0 */
		memset((HDMI21_FEC_IPC_DATA_T *)&gF20ChipIdData, 0, sizeof(HDMI21_FEC_IPC_DATA_T));
		
		/* #2. DSC/IPC version indicator for further version tossing to F20 */
		gF20ChipIdData.ipcVersion 	= HDMI21_DSC_F20IPC_VERSION;
		
		/* #3. Set Magic words */
		gF20ChipIdData.magicStart	= HDMI21_DSC_F20IPC_MAGIC_START;
		gF20ChipIdData.magicEnd		= HDMI21_DSC_F20IPC_MAGIC_END;

		/* #4. Set Addr Map for F20 chip set */
		memset((void *)&gHdmi21DscF20SetDataAddr,	0, sizeof(UINT32) * HDMI21_DSC_F20_MAXNUM);
		
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_VID_DELAY_CONFIG0] 	= 0xF023F060;
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_VID_DELAY_CONFIG1] 	= 0xF023F064;
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_VID_WRITE_CONFIG0] 	= 0xF023F068;
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_VID_READ_CONFIG_0] 	= 0xF023F070;
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_VID_READ_CONFIG_1] 	= 0xF023F07C;
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_VID2FEC_CH] 		= 0xF023F088;
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_VID2FEC_ENABLE] 	= 0xF023F08C;
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_DSC2CVI_EN] 		= 0xF023F09C;
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_DSC2CVI_VSYNC] 		= 0xF023F0A0;
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_DSC2CVI_VIDEO_FORMAT]	= 0xF023F0A4;
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_DSC2CVI_HSYNC] 		= 0xF023F0AC;
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_DSC2CVI_START_FIFO]	= 0xF023F0B0;
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_D2C_SIG_ENABLE]		= 0xF023F0C8;
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_D2C_SYNC_DELAY] 	= 0xF023F0CC;
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_FDEC_DSC_R01] 		= 0xF023F17C;
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_FDEC_DSC_R02] 		= 0xF023F180;
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_FDEC_CONFIG_CTRL] 	= 0xF023F41C;
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_DEC_MAIN_CONF] 		= 0xF023F800;
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_DEC0_DF_CTRL] 		= 0xF023F810;
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_DEC1_DF_CTRL] 		= 0xF023F814;
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_CRG_CVI02] 			= 0xF0251008;
		gHdmi21DscF20SetDataAddr[HDMI21_DSC_F20_CRG_IIF13] 			= 0xF0251034;

		/* Ace.Choi */
		if ( lx_chip_rev( ) >= LX_CHIP_REV( E60, A0) ){
			if(gHdmiFEC_DATA_BASE == NULL && gHdmiFEC_DATA_SIZE == NULL && gHdmiFEC_DATA_CNT == NULL)
			{
				gHdmiFEC_DATA_BASE = (volatile UINT32 *)ioremap(HDMI21_DSC_FEC_DATA_PQE_E60_BASE, sizeof(UINT32));
				gHdmiFEC_DATA_SIZE = (volatile UINT32 *)ioremap(HDMI21_DSC_FEC_DATA_PQE_E60_SIZE, sizeof(UINT32));
				gHdmiFEC_DATA_CNT = (volatile UINT32 *)ioremap(HDMI21_DSC_FEC_DATA_PQE_E60_CNT, sizeof(UINT32));
			}
			HDMI20_INFO("frame_name: %s, frame_base: 0x%x, frame_size: 0x%x",gpHdmiFecMem->frame_name, gpHdmiFecMem->frame_base, gpHdmiFecMem->frame_size);

			if(gpHdmiFecMem == NULL)
			{
				HDMI20_INFO("gpHdmiFecMem is NULL\n");
				break;
			}

			if(gpHdmiFecMem->frame_base == 0 || gpHdmiFecMem->frame_size == 0)
			{
				HDMI20_INFO("gpHdmiFecMem is 0\n");
				break;
			}

			pVx1ChipInfoVMapAddr = (volatile UINT32 *)vmap_phys(gpHdmiFecMem->frame_base, gpHdmiFecMem->frame_size);

			if(pVx1ChipInfoVMapAddr == NULL)
			{
				HDMI20_INFO("pVx1ChipInfo VmapAddr initiated fail\n");
				break;
			}

			wmb();
			memset((void *)pVx1ChipInfoVMapAddr, 0, gpHdmiFecMem->frame_size);
			wmb();

			*gHdmiFEC_DATA_BASE = gpHdmiFecMem->frame_base;
			*gHdmiFEC_DATA_SIZE = sizeof(HDMI21_FEC_IPC_DATA_T);
			*gHdmiFEC_DATA_CNT = 0x0;
		}
		else if ( lx_chip_rev( ) >= LX_CHIP_REV( O20, A0) ){
			if(gHdmiFEC_DATA_BASE == NULL && gHdmiFEC_DATA_SIZE == NULL && gHdmiFEC_DATA_CNT == NULL)
			{
				gHdmiFEC_DATA_BASE = (volatile UINT32 *)ioremap(HDMI21_DSC_FEC_DATA_PQE_E60_BASE, sizeof(UINT32));
				gHdmiFEC_DATA_SIZE = (volatile UINT32 *)ioremap(HDMI21_DSC_FEC_DATA_PQE_E60_SIZE, sizeof(UINT32));
				gHdmiFEC_DATA_CNT = (volatile UINT32 *)ioremap(HDMI21_DSC_FEC_DATA_PQE_E60_CNT, sizeof(UINT32));
			}
			HDMI20_INFO("frame_name: %s, frame_base: 0x%x, frame_size: 0x%x",gpHdmiFecMem->frame_name, gpHdmiFecMem->frame_base, gpHdmiFecMem->frame_size);

			if(gpHdmiFecMem == NULL)
			{
				HDMI20_INFO("gpHdmiFecMem is NULL\n");
				break;
			}

			if(gpHdmiFecMem->frame_base == 0 || gpHdmiFecMem->frame_size == 0)
			{
				HDMI20_INFO("gpHdmiFecMem is 0\n");
				break;
			}

			pVx1ChipInfoVMapAddr = (volatile UINT32 *)vmap_phys(gpHdmiFecMem->frame_base, gpHdmiFecMem->frame_size);

			if(pVx1ChipInfoVMapAddr == NULL)
			{
				HDMI20_INFO("pVx1ChipInfo VmapAddr initiated fail\n");
				break;
			}

			wmb();
			memset((void *)pVx1ChipInfoVMapAddr, 0, gpHdmiFecMem->frame_size);
			wmb();

			*gHdmiFEC_DATA_BASE = gpHdmiFecMem->frame_base;
			*gHdmiFEC_DATA_SIZE = sizeof(HDMI21_FEC_IPC_DATA_T);
			*gHdmiFEC_DATA_CNT = 0x0;
		}

		/* #Last : Set Flag */
		gHdmi21DscShadowInitiated = 1;

		HDMI20_INFO("DSC/FEC : Chip ID data initiated successfully\n");

	} while(0);


	return;
}

int HDMI21_DSC_Rx_Set_F20IpcData(volatile HDMI21_HAL_RX_DEVICE_DATA *pDevHandler, volatile HDMI21_FEC_IPC_DATA_T *pIpc)
{
	volatile HDMI21_HAL_RX_DEVICE_DATA	*_p		= pDevHandler;
	volatile HDMI21_FEC_IPC_DATA_T 		*_pI	= pIpc;
	int ret = RET_ERROR;

	do {
		/* Defence Code */
		if(gHdmi21DscShadowInitiated < 0) break;

		/* Defence Code */
		if(_p == NULL) break;

		/* Defence Cod e*/
		if(_pI == NULL) break;

		/* Defence Code */
		if(!_p->initiated) break;

		/* Check if IPC data structure was initiated */
		if((_pI->magicStart != HDMI21_DSC_F20IPC_MAGIC_START) || (_pI->magicEnd != HDMI21_DSC_F20IPC_MAGIC_END)\
				|| (_pI->ipcVersion != HDMI21_DSC_F20IPC_VERSION)){
			HDMI20_ERROR("DSC[%d] : Error! F20 IPC data structure not initiated(S[0x%x] E[0x%x] V[0x%x]\n", \
					_p->port, _pI->magicStart, _pI->magicEnd, _pI->ipcVersion);
			break;
		}

		/* Do not execute if port is not recongnized as DSC mode */
		if(_p->isDSC == 0) {
			HDMI20_ERROR("DSC[%d] : Error! Current port is not recongnized as DSC Mode\n", _p->port);
			break;
		}

		/* Set Data */
		/* #1. Increment counter */
		_pI->msgId++;

		/* #2. Count Info */
		_pI->cnt = (HDMI21_DSC_PPS_DATA_SIZE + HDMI21_DSC_F20_MAXNUM);

		/* #3. Set PPS data */
		ret = __HDMI21_DSC_Rx_Set_PPSInfo(_p, _pI, HDMI21_DSC_O20_F20_PPS_ADDR);

		/* #4. Set DSC data for F20 */
		ret |= 	__HDMI21_DSC_Rx_Set_F20DscInfo(_p, _pI);

		/* Return value Set */
		ret |= RET_OK;
	} while(0);

	return ret;
}

int HDMI21_DSC_Rx_Set_ExecuteDscModule(volatile HDMI21_HAL_RX_DEVICE_DATA *pDevHandler)
{
	volatile HDMI21_HAL_RX_DEVICE_DATA *_p = pDevHandler;
	int ret = RET_ERROR;
	int i, y = 0;
	UINT32	__d = 0;
	UINT32  __r = 0;
	UINT32 	__t3 = 0;
	UINT32	__t4 = 0;

	do {
		/* Defence Code */
		if(gHdmi21DscShadowInitiated < 0) break;

		/* Defence Code */
		if(_p == NULL) break;

		/* Defence Code */
		if(!_p->initiated) break;

		/* Do not execute if port is not recongnized as DSC mode */
		if(_p->isDSC == 0) {
			HDMI20_ERROR("DSC[%d] : Error! Current port is not recongnized as DSC Mode\n", _p->port);
			break;
		}

		/* Setting sequence is important */
		HDMI21_VPROC_Rx_Set_HVSyncPolarity(_p, 0, 1, 1);


		/* #0.  SNSP VPROC BYPASS */
		//HDMI21_VPROC_Rx_Set_LinkBypassForDSC(_p, 1, 1);
		/* Moved to HDMI21_HAL_DRIVER.c file */

		/* #1. Disable DSC by setting 0's to Enable registers */
		HDMI21_DSC_Rx_TOP_Write(enable_O20A0_REG_ADDR, 0x0);

		/* #2. Set Input Port */
		ret = HDMI21_DSC_Rx_Set_InputPort(_p);

		/* #3. Set Byte Swap */
		DSC_TOP_REG_O20A0_RdFL(hdmi_cfg_0);
		DSC_TOP_REG_O20A0_Wr01(hdmi_cfg_0, hdmi_in_byte_swap, 0x0);
		DSC_TOP_REG_O20A0_Wr01(hdmi_cfg_0, dsc_fifo_word_swap, 0x1);
		DSC_TOP_REG_O20A0_Wr01(hdmi_cfg_0, dsc_fifo_byte_swap, 0x0);
		DSC_TOP_REG_O20A0_Wr01(hdmi_cfg_0, fec_fifo_word_swap, 0x0);
		DSC_TOP_REG_O20A0_Wr01(hdmi_cfg_0, fec_fifo_byte_swap, 0x0);
		DSC_TOP_REG_O20A0_WrFL(hdmi_cfg_0);

		/* #4. H active/V active polarity */
		DSC_TOP_REG_O20A0_RdFL(hdmi_in_ctrl_0);
		DSC_TOP_REG_O20A0_Wr01(hdmi_in_ctrl_0, hdmi_in_vsync_polarity_inv, 0x0);
		DSC_TOP_REG_O20A0_Wr01(hdmi_in_ctrl_0, hdmi_in_hsync_polarity_inv, 0x0);
		DSC_TOP_REG_O20A0_WrFL(hdmi_in_ctrl_0);

		/* #5. Enable only DSC Core */
		DSC_TOP_REG_O20A0_RdFL(enable);
		DSC_TOP_REG_O20A0_Wr01(enable, dsc_core_en, 0x1);
		DSC_TOP_REG_O20A0_WrFL(enable);

		/* #6. Set DSC Core RB_MAX_ADDR with softslice counts */
		__d = __HDMI21_DSC_Rx_Get_NumberOfSs(_p);
		DSC_CORE_REG_O20A0_RdFL(dsc_core_reg_0000);
		if((_p->pps.pic_width >= 5200)&&(_p->hwVideo.vfreq >= 50) ) {
			DSC_CORE_REG_O20A0_Wr01(dsc_core_reg_0000, rb_max_addr, 0x143);
		}
		else {
			DSC_CORE_REG_O20A0_Wr01(dsc_core_reg_0000, rb_max_addr, 0x3);
		}
		DSC_CORE_REG_O20A0_Wr01(dsc_core_reg_0000, num_of_ss, __d);
		DSC_CORE_REG_O20A0_WrFL(dsc_core_reg_0000);

		/* #7. Set IB_MAX_ADDR & HSYNC Delay & Initial_TC*/
		DSC_CORE_REG_O20A0_RdFL(dsc_core_reg_0010);
		DSC_CORE_REG_O20A0_RdFL(dsc_core_reg_0014);
		DSC_CORE_REG_O20A0_Wr01(dsc_core_reg_0010, initial_tc, 0x3);
		DSC_CORE_REG_O20A0_Wr01(dsc_core_reg_0014, initial_tc, 0x1);
		if(_p->pps.pic_width >= 5200) { /* For 8K */
			if(_p->hwVideo.vfreq >= 50) {
				/* ib_max_addr */
				DSC_CORE_REG_O20A0_Wr01(dsc_core_reg_0010, ib_max_addr, 0xFF);
				DSC_CORE_REG_O20A0_Wr01(dsc_core_reg_0014, ib_max_addr, 0xFF);
				/* hsync_delay */
				DSC_CORE_REG_O20A0_Wr01(dsc_core_reg_0010, hsync_delay, 0x1CA);
				DSC_CORE_REG_O20A0_Wr01(dsc_core_reg_0014, hsync_delay, 0x280);
			}
			else {
				/* ib_max_addr */
				DSC_CORE_REG_O20A0_Wr01(dsc_core_reg_0010, ib_max_addr, 0x18F);
				DSC_CORE_REG_O20A0_Wr01(dsc_core_reg_0014, ib_max_addr, 0x18F);
				/* hsync_delay */
				DSC_CORE_REG_O20A0_Wr01(dsc_core_reg_0010, hsync_delay, 0x104);
				DSC_CORE_REG_O20A0_Wr01(dsc_core_reg_0014, hsync_delay, 0xA00);
			}
		}
		else { /* 5K and lower */
			/* ib_max_addr */
			DSC_CORE_REG_O20A0_Wr01(dsc_core_reg_0010, ib_max_addr, 0x18F);
			DSC_CORE_REG_O20A0_Wr01(dsc_core_reg_0014, ib_max_addr, 0x31F);
			/* hsync_delay */
			DSC_CORE_REG_O20A0_Wr01(dsc_core_reg_0010, hsync_delay, 0x18F);
			DSC_CORE_REG_O20A0_Wr01(dsc_core_reg_0014, hsync_delay, 0x500);
		}
		DSC_CORE_REG_O20A0_WrFL(dsc_core_reg_0010);
		DSC_CORE_REG_O20A0_WrFL(dsc_core_reg_0014);

		/* #8. Load PPS to DSC Core */
		y = 0;	__r = 0x30;
		for(i=0;i<sizeof(HDMI21_HAL_DSC_PPS_O20A0_T);i=i+4)
		{
			__d = (UINT32)(*((UINT32 *)&_p->pps + y));
			HDMI21_DSC_Rx_CORE_Write(__r, __d);
			y++; __r += 0x4;
		}

		/* #9. Set DSC Decoder Register Update Request */
		DSC_TOP_REG_O20A0_RdFL(dsc_core_reg_cfg_0);
		DSC_TOP_REG_O20A0_Wr01(dsc_core_reg_cfg_0, dsc_decoder_register_upate_request, 0x1);
		DSC_TOP_REG_O20A0_WrFL(dsc_core_reg_cfg_0);

		/* #10. Set Hsync Delay / Hsync pulse width */
		DSC_TOP_REG_O20A0_RdFL(dsc_cvi_sig_gen_2);
		if(_p->pps.pic_width > 5500) {
			if(_p->hwVideo.vfreq >= 50) {
				DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_2, dsc_cvi_formatter_hsync_pulse_width, 0x10);
				if(_p->hwVideo.video_format == 3) {
					DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_2, dsc_cvi_formatter_hsync_delay, 0xC8);
				}
				else {
					DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_2, dsc_cvi_formatter_hsync_delay, 0x500);
				}
			}
			else {
				DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_2, dsc_cvi_formatter_hsync_pulse_width, 0x20);
				if(_p->hwVideo.video_format == 3) {
					DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_2, dsc_cvi_formatter_hsync_delay, 0xC8);
				}
				else if((_p->hwVideo.video_format == 1) && (lx_chip_rev( ) <= LX_CHIP_REV( O20, B0))) {
					DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_2, dsc_cvi_formatter_hsync_delay, 0x200);
				}
				else {
					DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_2, dsc_cvi_formatter_hsync_delay, 0x330);
				}
			}
		}
		else {
			DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_2, dsc_cvi_formatter_hsync_pulse_width, 0x10);
			if(_p->hwVideo.vfreq >= 100) {
				if(_p->hwVideo.video_format == 3) {
					DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_2, dsc_cvi_formatter_hsync_delay, 0xC8);
				}
				else {
					DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_2, dsc_cvi_formatter_hsync_delay, 0x383);
				}
			}
			else {
				if((_p->hwVideo.video_format == 0) || (_p->hwVideo.video_format == 2) /* RGB or YCbCr4:4:4 */) {
					DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_2, dsc_cvi_formatter_hsync_delay, 0x320);
				}
				else if (_p->hwVideo.video_format == 1 /* YCbCr 4:2:2 */) {
					DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_2, dsc_cvi_formatter_hsync_delay, 0x140);
				}
				else { /* YCbCr 4:2:0 */
					DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_2, dsc_cvi_formatter_hsync_delay, 0xC8);
				}
			}
		}
		DSC_TOP_REG_O20A0_WrFL(dsc_cvi_sig_gen_2);

		/* #11. Set DE start FIFO Cnt / DE total line per line */
		DSC_TOP_REG_O20A0_RdFL(dsc_cvi_sig_gen_4);
		if (_p->hwVideo.video_format == 3 /* YCbCr 4:2:0 */) {
			DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_4, dsc_cvi_formatter_de_total_num_per_line, (_p->pps.pic_width >> 3));
		}
		else {
			DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_4, dsc_cvi_formatter_de_total_num_per_line, (_p->pps.pic_width >> 2));
		}
		if(_p->pps.pic_width > 5500) {
			if(_p->hwVideo.vfreq >= 50) {
				DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_4, dsc_cvi_formatter_de_start_fifo_cnt, 0x10);
			}
			else {
				if( lx_chip_rev( ) >= LX_CHIP_REV( E60, A0) ){
					DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_4, dsc_cvi_formatter_de_start_fifo_cnt, 0x1F4);
				}
				else {
					DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_4, dsc_cvi_formatter_de_start_fifo_cnt, 0x12C);
				}
			}
		}
		else {
			if(_p->hwVideo.vfreq >= 100) {
				DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_4, dsc_cvi_formatter_de_start_fifo_cnt, 0x1C2 );
			}
			else {
				if((_p->hwVideo.video_format == 0) || (_p->hwVideo.video_format == 2) /* RGB or YCbCr4:4:4 */) {
					DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_4, dsc_cvi_formatter_de_start_fifo_cnt, 0x190 );
				}
				else if (_p->hwVideo.video_format == 1 /* YCbCr 4:2:2 */) {
					DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_4, dsc_cvi_formatter_de_start_fifo_cnt, 0x104);
				}
				else { /* YCbCr 4:2:0 */
					DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_4, dsc_cvi_formatter_de_start_fifo_cnt, 0x12C);
				}
			}

			/* 2020/09/28 : DG.ChoiSet this to 0x100 on O20/4096/All vFreq */
			if((_p->pps.pic_width > 4000) && (_p->pps.pic_width < 5500) ) {
				if( lx_chip_rev( ) >= LX_CHIP_REV( E60, A0) ){
					/* Do Nothing */
				}
				else {
					DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_4, dsc_cvi_formatter_de_start_fifo_cnt, 0x100);				
				}
			}
		}
		DSC_TOP_REG_O20A0_WrFL(dsc_cvi_sig_gen_4);

		/* #12. Vsync Delay */
		DSC_TOP_REG_O20A0_RdFL(dsc_cvi_sig_gen_0);
		DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_0, dsc_cvi_formatter_vsync_pulse_width, 0x0 );
		if((_p->pps.pic_width > 5500)&& (_p->hwVideo.vfreq >= 50)) {
			DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_0, dsc_cvi_formatter_vsync_delay, (_p->pps.pic_width>>2));
		}
		else {
			DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_0, dsc_cvi_formatter_vsync_delay, _p->pps.pic_width);
		}
		DSC_TOP_REG_O20A0_WrFL(dsc_cvi_sig_gen_0);

		/* #13. Video Format */
		DSC_TOP_REG_O20A0_RdFL(dsc_cvi_sig_gen_5);
		if(_p->hwVideo.video_format == 0) __d = 0x4;
		else if(_p->hwVideo.video_format == 2) __d = 0x2;
		else if(_p->hwVideo.video_format == 1) __d = 0x1;
		else __d = 0;

		if( lx_chip_rev( ) >= LX_CHIP_REV( E60, A0) ){
			/* None */
		}
		else {
			if((_p->pps.pic_width <= 5500)&&(_p->pps.pic_width >= 4000)&&(_p->hwVideo.video_format == 2)){
				/* 2020/08/18 : O20 Chip Bug. If YCBCR444 4096, set this to RGB */
				__d = 0x4;
			}
		}

		DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_5, dsc_cvi_dsc_video_format, __d);
		DSC_TOP_REG_O20A0_Wr01(dsc_cvi_sig_gen_5, dsc_cvi_dsc_video_bpc, _p->pps.bits_per_component);
		DSC_TOP_REG_O20A0_WrFL(dsc_cvi_sig_gen_5);

		/* #14. Enable CVI formatter */
		DSC_TOP_REG_O20A0_RdFL(enable);
		DSC_TOP_REG_O20A0_Wr01(enable, dsc_cvi_formater_en, 0x1);
		DSC_TOP_REG_O20A0_WrFL(enable);

		/* #15. DSC inCtrl : h/v active, number of hard slice */
		if((_p->pps.pic_width == 0) || (_p->pps.slice_width == 0)) __d = 0;
		else {
			__d = ((_p->pps.pic_width / _p->pps.slice_width) * _p->pps.chunk_size);

			if((__d % 48) == 0) {
				__d = __d / 48;
			}
			else {
				__d = (__d / 48) + 1;
			}
		}	

		DSC_TOP_REG_O20A0_RdFL(dsc_in_ctrl_0);
		DSC_TOP_REG_O20A0_Wr01(dsc_in_ctrl_0, dsc_in_ctrl_v_active_width, _p->pps.pic_height );
		DSC_TOP_REG_O20A0_Wr01(dsc_in_ctrl_0, dsc_in_ctrl_h_active_de_width, __d);
		
		if((_p->pps.pic_width == 0) || (_p->pps.slice_width == 0)) {
			/* Error Case */
			DSC_TOP_REG_O20A0_Wr01(dsc_in_ctrl_0, dsc_in_ctrl_num_of_active_dsc_core,\
					gHDMI21RxDevVideoControler[HDMI21__VIDEO_DSC_8K30_NUM_OF_ACTIVE_C].value);
		}
		else {
			if((_p->pps.pic_width / _p->pps.slice_width) > 4) {
				DSC_TOP_REG_O20A0_Wr01(dsc_in_ctrl_0, dsc_in_ctrl_num_of_active_dsc_core, \
						gHDMI21RxDevVideoControler[HDMI21__VIDEO_DSC_8K5060_NUM_OF_ACITVE_C].value);
			}
			else {
				DSC_TOP_REG_O20A0_Wr01(dsc_in_ctrl_0, dsc_in_ctrl_num_of_active_dsc_core,\
						gHDMI21RxDevVideoControler[HDMI21__VIDEO_DSC_8K30_NUM_OF_ACTIVE_C].value);
			}
		}
		DSC_TOP_REG_O20A0_WrFL(dsc_in_ctrl_0);

		/* DBG : Enable Monitor */
		DSC_TOP_REG_O20A0_RdFL(monitor_hdmi_0);
		DSC_TOP_REG_O20A0_Wr01(monitor_hdmi_0, hdmi_monitor_enable, 0x1);
		DSC_TOP_REG_O20A0_WrFL(monitor_hdmi_0);

		/* 2020/07/15 */
		/* Calculate total_bytes_per_line/fec_enc_split_number / fec_last_split_data_cnt/ fec_enc_data_symbol_size */
		{
			gFec_enc_data_symbol_size = 32; /* 2020/04/06 13:45 : CDK phone call. This is Fixed value of 32 */
			gTotal_bytes_per_line = (_p->pps.chunk_size * 8) + (48 - ((_p->pps.chunk_size * 8)%48) );
			gFec_enc_count = 24;

			__t3 = gFec_enc_data_symbol_size * gFec_enc_count; /* This can never be zero */
			__t4 = gTotal_bytes_per_line % __t3;

			if( __t4 == 0 )
			{
				gFec_enc_split_number = gTotal_bytes_per_line/__t3;
				gFec_enc_last_split_data_cnt = gFec_enc_data_symbol_size;
			}
			else
			{
				gFec_enc_split_number = (gTotal_bytes_per_line - __t4 )/__t3 + 1;

				if( (__t4 % gFec_enc_count) == 0 )
					gFec_enc_last_split_data_cnt = __t4 / gFec_enc_count;
				else
				{
					gFec_enc_last_split_data_cnt = (__t4 - (__t4 % gFec_enc_count)) / gFec_enc_count + 1;
				}
			}
		}
		/* End of total_bytes_per_line/fec_enc_split_number / fec_last_split_data_cnt/ fec_enc_data_symbol_size */

		/* 2019/07/10 : FEC setting added */
		if(_p->pps.pic_width > 5500) {
			DSC_TOP_REG_O20A0_RdFL(fec_cvi_sig_gen_0);
			DSC_TOP_REG_O20A0_Wr01(fec_cvi_sig_gen_0, fec_cvi_formatter_cvi_channel_4_2, 0x0);
			DSC_TOP_REG_O20A0_Wr01(fec_cvi_sig_gen_0, fec_cvi_formatter_word_swap, 0x0);
			DSC_TOP_REG_O20A0_Wr01(fec_cvi_sig_gen_0, fec_cvi_formatter_vsync_delay_num_cvi_clk, 0x3c0);
			DSC_TOP_REG_O20A0_WrFL(fec_cvi_sig_gen_0);

			DSC_TOP_REG_O20A0_RdFL(fec_cvi_sig_gen_2);
			DSC_TOP_REG_O20A0_Wr01(fec_cvi_sig_gen_2, fec_cvi_formatter_hsync_pulse_width, 0x10);
			DSC_TOP_REG_O20A0_Wr01(fec_cvi_sig_gen_2, fec_cvi_formatter_hsync_delay, 0x500);
			DSC_TOP_REG_O20A0_WrFL(fec_cvi_sig_gen_2);

			DSC_TOP_REG_O20A0_RdFL(fec_cvi_sig_gen_4);
			DSC_TOP_REG_O20A0_Wr01(fec_cvi_sig_gen_4, fec_cvi_formatter_de_total_num_per_line, 0x418);
			DSC_TOP_REG_O20A0_Wr01(fec_cvi_sig_gen_4, fec_cvi_formatter_de_start_fifo_cnt, 0xDC);
			DSC_TOP_REG_O20A0_WrFL(fec_cvi_sig_gen_4);

			FEC_TOP_REG_O20A0_RdFL(fenc_config_ctrl);
			FEC_TOP_REG_O20A0_Wr01(fenc_config_ctrl, core_enable, 0x1);
			FEC_TOP_REG_O20A0_Wr01(fenc_config_ctrl, cfg_datasize, 0x20);
			if(_p->hwVideo.vfreq >= 50) {
				if((_p->hwVideo.video_format == 3) || (_p->hwVideo.video_format == 1)) {
					FEC_TOP_REG_O20A0_Wr01(fenc_config_ctrl, cfg_hactive_splnum, 0xA); 
					/* Keep History of cfg_hactive_splnum */
					gCfg_hactive_splnum = 0xA;

					if(_p->hwVideo.vfreq >= 60) { FEC_TOP_REG_O20A0_Wr01(fenc_config_ctrl, cfg_datasize_last, 0xA); }
					else 						{ FEC_TOP_REG_O20A0_Wr01(fenc_config_ctrl, cfg_datasize_last, 0x14); }
				}
				else {
					/* RGB & YCBCR444 */
					if(_p->hwVideo.vfreq >= 60) {
						FEC_TOP_REG_O20A0_Wr01(fenc_config_ctrl, cfg_datasize_last, gFec_enc_last_split_data_cnt); /* 13:8 */
					}
					else {
						/* 2020/07/20 : Kim Jin Hyuk */
						gFec_enc_last_split_data_cnt = 9;

						FEC_TOP_REG_O20A0_Wr01(fenc_config_ctrl, cfg_datasize_last, gFec_enc_last_split_data_cnt); /* 13:8 */
					}
					FEC_TOP_REG_O20A0_Wr01(fenc_config_ctrl, cfg_hactive_splnum, gFec_enc_split_number);  /* 21:16 */

					/* Keep History of cfg_hactive_splnum */
					gCfg_hactive_splnum =gFec_enc_split_number;
				}
			}
			else {
				FEC_TOP_REG_O20A0_Wr01(fenc_config_ctrl, cfg_hactive_splnum, 0xF);
				FEC_TOP_REG_O20A0_Wr01(fenc_config_ctrl, cfg_datasize_last, 0x20);

				/* Keep History of cfg_hactive_splnum */
				gCfg_hactive_splnum = 0xF;
			}
			FEC_TOP_REG_O20A0_WrFL(fenc_config_ctrl);
		}

		/* 2020/04/06 */
		/* Only for 8K 50 and UP */
		if((_p->pps.pic_width > 5500) && (_p->hwVideo.vfreq >= 50) && (_p->hwVideo.video_format != 3)) {
			/* FEC/DSC set for F20 only for All */
			HDMI21_DSC_Rx_Set_F20IpcData(_p, &gF20ChipIdData);
			HDMI21_FEC_Rx_PQE_Write(&gF20ChipIdData);
		}

		/* #16. Enable DSC_HDMI_FIFO */
		DSC_TOP_REG_O20A0_RdFL(enable);
		DSC_TOP_REG_O20A0_Wr01(enable, fec_cvi_formater_en, 0x1);
		DSC_TOP_REG_O20A0_Wr01(enable, fec_encoder_en, 0x1);
		DSC_TOP_REG_O20A0_Wr01(enable, fec_hdmi_fifo_en, 0x1);
		DSC_TOP_REG_O20A0_Wr01(enable, dsc_hdmi_fifo_en, 0x1);
		DSC_TOP_REG_O20A0_WrFL(enable);

		/* ETC : Reset Error register */
		HDMI21_DSC_Rx_TOP_Write(monitor_dsc_0_O20A0_REG_ADDR, 0xFFFFFFFF);	
		HDMI21_DSC_Rx_TOP_Write(monitor_dsc_1_O20A0_REG_ADDR, 0xFFFFFFFF);	
	} while(0);


	return ret;
}

int HDMI21_DSC_Rx_Set_InputPort(volatile HDMI21_HAL_RX_DEVICE_DATA *pDevHandler)
{
	volatile HDMI21_HAL_RX_DEVICE_DATA *_p = pDevHandler;
	int ret = RET_ERROR;
	UINT32 		  __d = 0;

	do {
		/* Defence Code */
		if(gHdmi21DscShadowInitiated < 0) break;

		/* Defence Code */
		if(!_p->initiated) break;

		switch(_p->port)
		{
			case 0:
				__d = 0x1;
				break;
			case 1:
				__d = 0x2;
				break;
			case 2:
				__d = 0x4;
				break;
			case 3:
				__d = 0x8;
				break;
			case 4:
				__d = 0x10;
				break;
			default:
				__d = 0x3F;
				break;
		}

		if(__d != 0x3F) ret = RET_OK;

		DSC_TOP_REG_O20A0_RdFL(hdmi_cfg_0);
		DSC_TOP_REG_O20A0_Wr01(hdmi_cfg_0, hdmi_port_sel, __d);
		DSC_TOP_REG_O20A0_WrFL(hdmi_cfg_0);

		HDMI20_INFO("DSC : Input Mux selected to port[%d]. Port Val[0x%x] Reg Val[0x%08x]\n",\
				_p->port, __d, HDMI21_DSC_Rx_TOP_Read(hdmi_cfg_0_O20A0_REG_ADDR));

	} while(0);


	return ret;
}

UINT32 HDMI21_DSC_Rx_TOP_Read(UINT32 addr)
{
	UINT32 ret;
	
	if(sDscTopHdmi21.pSwAddr != NULL){
		ret = (volatile UINT32)(*((UINT32 *)((uintptr_t)sDscTopHdmi21.pSwAddr + (uintptr_t)addr)));
	}
	else{
		HDMI20_ERROR("[%s:%d] Error! Device Driver access without initialization.\n", __F__, __L__);
		ret = 0;
	}

	return ret;
}

void   HDMI21_DSC_Rx_TOP_Write(UINT32 addr, UINT32 data)
{
	volatile UINT32* dest;

	if(sDscTopHdmi21.pSwAddr != NULL){
		dest = 	((UINT32 *)((uintptr_t)sDscTopHdmi21.pSwAddr + (uintptr_t)addr));
		//HDMI20_LINK("Writing for Port[%d] : [0x%08x] <= [0x%08x] \n", port, (unsigned int)dest, (unsigned int)data);
		*dest = data;	
	}
	else{
		HDMI20_ERROR("[%s:%d] Error! Device Driver access without initialization.\n",__F__ , __L__);
	}
}


UINT32 HDMI21_DSC_Rx_CORE_Read(UINT32 addr)
{
	UINT32 ret;
	
	if(sDscCoreHdmi21.pSwAddr != NULL){
		ret = (volatile UINT32)(*((UINT32 *)((uintptr_t)sDscCoreHdmi21.pSwAddr + (uintptr_t)addr)));
	}
	else{
		HDMI20_ERROR("[%s:%d] Error! Device Driver access without initialization.\n", __F__, __L__);
		ret = 0;
	}

	return ret;
}

void   HDMI21_DSC_Rx_CORE_Write(UINT32 addr, UINT32 data)
{
	volatile UINT32* dest;

	if(sDscCoreHdmi21.pSwAddr != NULL){
		dest = 	((UINT32 *)((uintptr_t)sDscCoreHdmi21.pSwAddr + (uintptr_t)addr));
		//HDMI20_LINK("Writing for Port[%d] : [0x%08x] <= [0x%08x] \n", port, (unsigned int)dest, (unsigned int)data);
		*dest = data;	
	}
	else{
		HDMI20_ERROR("[%s:%d] Error! Device Driver access without initialization.\n",__F__ , __L__);
	}
}


UINT32 HDMI21_FEC_Rx_TOP_Read(UINT32 addr)
{
	UINT32 ret;
	
	if(sFecTopHdmi21.pSwAddr != NULL){
		ret = (volatile UINT32)(*((UINT32 *)((uintptr_t)sFecTopHdmi21.pSwAddr + (uintptr_t)addr)));
	}
	else{
		HDMI20_ERROR("[%s:%d] Error! Device Driver access without initialization.\n", __F__, __L__);
		ret = 0;
	}

	return ret;
}

void   HDMI21_FEC_Rx_TOP_Write(UINT32 addr, UINT32 data)
{
	volatile UINT32* dest;

	if(sFecTopHdmi21.pSwAddr != NULL){
		dest = 	((UINT32 *)((uintptr_t)sFecTopHdmi21.pSwAddr + (uintptr_t)addr));
		//HDMI20_LINK("Writing for Port[%d] : [0x%08x] <= [0x%08x] \n", port, (unsigned int)dest, (unsigned int)data);
		*dest = data;	
	}
	else{
		HDMI20_ERROR("[%s:%d] Error! Device Driver access without initialization.\n",__F__ , __L__);
	}
}


int HDMI21_FEC_Rx_PQE_Write(volatile HDMI21_FEC_IPC_DATA_T *pIpc)
{
	static int cnt = 0;
	if(pIpc == NULL) return RET_ERROR;

	if ( lx_chip_rev( ) >= LX_CHIP_REV( E60, A0) ){
		/* Null defence */
		if(pVx1ChipInfoVMapAddr == NULL) return RET_ERROR;
		if(gHdmiFEC_DATA_CNT == NULL) return RET_ERROR;
		wmb();
		memcpy((void *)pVx1ChipInfoVMapAddr, (void *)pIpc, sizeof(HDMI21_FEC_IPC_DATA_T));
		wmb();
		cnt++;
		if(cnt > 15)
		{
			cnt = 1;
		}
		*gHdmiFEC_DATA_BASE = gpHdmiFecMem->frame_base;
		*gHdmiFEC_DATA_SIZE = sizeof(HDMI21_FEC_IPC_DATA_T);
		*gHdmiFEC_DATA_CNT = cnt;
		HDMI20_INFO("*gHdmiFEC_DATA_CNT: %d, pIpc_Cnt: %d\n", cnt, pIpc->cnt);
	}
	else if ( lx_chip_rev( ) >= LX_CHIP_REV( O20, A0) ){
		/* Null defence */
		if(pVx1ChipInfoVMapAddr == NULL) return RET_ERROR;
		if(gHdmiFEC_DATA_CNT == NULL) return RET_ERROR;
		wmb();
		memcpy((void *)pVx1ChipInfoVMapAddr, (void *)pIpc, sizeof(HDMI21_FEC_IPC_DATA_T));
		wmb();
		cnt++;
		if(cnt > 15)
		{
			cnt = 1;
		}
		*gHdmiFEC_DATA_BASE = gpHdmiFecMem->frame_base;
		*gHdmiFEC_DATA_SIZE = sizeof(HDMI21_FEC_IPC_DATA_T);
		*gHdmiFEC_DATA_CNT = cnt;
		HDMI20_INFO("*gHdmiFEC_DATA_CNT: %d, pIpc_Cnt: %d\n", cnt, pIpc->cnt);
	}
	return RET_OK;
}

/*========================================================================================
 Static Function Implementation 
======================================================================================== */
static void __DSC_TOP_Reg_O20A0_RdFL(UINT32 reg, UINT32 *pData)
{
	if(pData == NULL) return;

	*pData = HDMI21_DSC_Rx_TOP_Read(reg);	
	return;
}

static void __DSC_TOP_Reg_O20A0_WrFL(UINT32 reg, UINT32 data)
{
	HDMI21_DSC_Rx_TOP_Write(reg, data);
	return;
}



static void __DSC_CORE_Reg_O20A0_RdFL(UINT32 reg, UINT32 *pData)
{
	if(pData == NULL) return;

	*pData = HDMI21_DSC_Rx_CORE_Read(reg);	
	return;
}

static void __DSC_CORE_Reg_O20A0_WrFL(UINT32 reg, UINT32 data)
{
	HDMI21_DSC_Rx_CORE_Write(reg, data);
	return;
}

static void __FEC_TOP_Reg_O20A0_RdFL(UINT32 reg, UINT32 *pData)
{
	if(pData == NULL) return;

	*pData = HDMI21_FEC_Rx_TOP_Read(reg);	
	return;
}

static void __FEC_TOP_Reg_O20A0_WrFL(UINT32 reg, UINT32 data)
{
	HDMI21_FEC_Rx_TOP_Write(reg, data);
	return;
}


static int __HDMI21_DSC_Rx_Get_NumberOfSs(volatile HDMI21_HAL_RX_DEVICE_DATA *pDevHandler)
{
	volatile HDMI21_HAL_RX_DEVICE_DATA *_p = pDevHandler;
	int ret = 0;

	do {
		if(_p == NULL) break;

		if(gHDMI21RxDevVideoControler[HDMI21__VIDEO_DSC_NUM_OF_SS_OVERRIDE].value > 0) {
			ret = gHDMI21RxDevVideoControler[HDMI21__VIDEO_DSC_NUM_OF_SS_OVERRIDE].value;
			break;
		}

		if((_p->hwVideo.video_format == 0 /* RGB */)|| (_p->hwVideo.video_format == 2 /* YCbCr4:4:4 */))
		{
			if(_p->pps.pic_width <= 4200) /* 3840x2160 & 4096x2160 */
			{
				
				if(_p->hwVideo.vfreq <= 60) ret = 0x2;
				else ret = 0x4;	

			} 
			else if(_p->pps.pic_width <=5200) /* 5120x2160 */
			{
				if(_p->hwVideo.vfreq <= 30) ret = 0x2;
				else ret = 0x4;		
			
			}
			else /* 7680x4320 & 8192x4320 */
			{
				ret = 0x4;	
			}

		}
		else if(_p->hwVideo.video_format == 1 /* YCbCr4:2:2 */)
		{
			if(_p->pps.pic_width <= 4200) /* 3840x2160 & 4096x2160 */
			{

				if(_p->hwVideo.vfreq <= 60) ret = 0x2;
				else {
					if(_p->isFreeSyncMode > 0) ret = 0x4;	
					else ret = 0x2;
				}
			} 
			else if(_p->pps.pic_width <=5200) /* 5120x2160 */
			{
				if(_p->hwVideo.vfreq <= 60) ret = 0x2;
				else ret = 0x4;		

			}
			else /* 7680x4320 & 8192x4320 */
			{
				ret = 0x4;	
			}
		}
		else if(_p->hwVideo.video_format == 3 /* YCbCr4:2:0 */)
		{
			if(_p->pps.pic_width <= 4200) /* 3840x2160 & 4096x2160 */
			{

				if(_p->hwVideo.vfreq <= 60) ret = 0x2;
				else {
					if(_p->isFreeSyncMode > 0) ret = 0x4;	
					else ret = 0x2;
				}
			} 
			else if(_p->pps.pic_width <=5200) /* 5120x2160 */
			{
				if(_p->hwVideo.vfreq <= 60) ret = 0x2;
				else ret = 0x4;		

			}
			else /* 7680x4320 & 8192x4320 */
			{
				ret = 0x4;	
			}
		}
		else{
			/* Unknown case : Exit*/
			break;
		}

	} while(0);

	return ret;
}

static int __HDMI21_DSC_Rx_Set_PPSInfo(volatile HDMI21_HAL_RX_DEVICE_DATA *pDevHandler, volatile HDMI21_FEC_IPC_DATA_T *pIpc, UINT32 startAddr)
{
	int ret = RET_ERROR;
	volatile HDMI21_HAL_RX_DEVICE_DATA *_p = pDevHandler;
	volatile HDMI21_FEC_IPC_DATA_T *_pA = pIpc;
	UINT32 addr = startAddr;
	int i, y;

	do{
		/* Null defence */
		if((_pA == NULL)||(_p == NULL)) break;

		/* RunTime Defence Code #1 */
		if(sizeof(HDMI21_HAL_DSC_PPS_O20A0_T) %4 != 0) {
			HDMI20_ERROR("Error[%d] : Would not proceed due to PPS data structure size cannot be 4-byte align\n", _p->port);
			break;
		}
		
		/* RunTime Defence Code #2 */
		if(sizeof( HDMI21_HAL_DSC_PPS_O20A0_T) != (HDMI21_DSC_PPS_DATA_SIZE * sizeof(UINT32))) {
			HDMI20_ERROR("Error[%d] : Would not proceed due to struct size is not identically same\n", _p->port);
			break;
		}

		/* Set Data */
		y = 0;	/* Index for PPS data */
		for(i=0; i<HDMI21_DSC_PPS_DATA_SIZE; i++) {
			_pA->pps[i].addr	= addr;	
			_pA->pps[i].value	= (UINT32)(*((UINT32 *)&_p->pps + y));
			
			y++; /* Increment for PPS data in Handler */
			addr += 0x4; /* Increment Addr for F20 DSC register */
		}

		ret = RET_OK;
	} while(0);

	return ret;
}


static int __HDMI21_DSC_Rx_Set_F20DscInfo(volatile HDMI21_HAL_RX_DEVICE_DATA *pDevHandler, volatile HDMI21_FEC_IPC_DATA_T *pIpc)
{
	int ret = RET_ERROR;
	volatile HDMI21_HAL_RX_DEVICE_DATA *_p = pDevHandler;
	volatile HDMI21_FEC_IPC_DATA_T *_pA = pIpc;
	UINT32 num_of_active_hs = 0; /* This is used quite alot in the argorithm */
	UINT32 container_picture_width = 0;
	UINT32 container_slice_width = 0;
	UINT32 num_of_ss = 0;


	UINT32 dsc_fec_parity = 0;
	UINT32 __t0, __t1, __t2, __t3, __t4, __t5, __t6, __t7;
	int i,y;

	do{
		/* Null defence */
		if((_pA == NULL)||(_p == NULL)) break;

		/* Load Addr to IPC FEC data */
		y = 0;
		for(i=0;i<HDMI21_DSC_F20_MAXNUM;i++) {
			if(gHdmi21DscF20SetDataAddr[i] == 0) {
				HDMI20_ERROR("Error[%d] : Detected Null Addr Data(Idx:%d) for F20 DSC\n", _p->port, i); 
				y++;
			}
			else {
				_pA->f20Data[i].addr = gHdmi21DscF20SetDataAddr[i];
			}
		}
	
		/* Exit if NULL data exist in addr data */
		if(y > 0) {
			HDMI20_ERROR("Error[%d] : Abandon F20 DSC setting due to NULL addr defence\n", _p->port);
			break;
		}

		/* Set Data */
		if(gFecDbgRegOvrRide > 0) {
			HDMI20_INFO("Info[%d] : DSC/FEC F20 reg set over-ride mode.\n", _p->port);
			for(i=0;i<HDMI21_DSC_F20_MAXNUM;i++) {
				_pA->f20Data[i].value = gFecDbgDataSet[i];
				y++;
			}
		}
		else {
			/* Calculate num_of_active_hs/container_picture_width/container_slice_width/num_of_ss 
			 * 												: this is used alot in the below steps.. */
			{
				if((_p->pps.native_422 > 0) || (_p->pps.native_420)) { __t0 = 1;	}
				else 												 { __t0 = 0;	}
				
				container_picture_width = _p->pps.pic_width   >> __t0;
				container_slice_width   = _p->pps.slice_width >> __t0; /* container_slice_width */
				num_of_ss				= __HDMI21_DSC_Rx_Get_NumberOfSs(_p);

				/* num_of_active_hs */
				if((container_slice_width !=0) && (container_picture_width != 0) && ( num_of_ss != 0) ) {
					num_of_active_hs = (container_picture_width / container_slice_width) / num_of_ss;
				}
				else {
					num_of_active_hs = 0;
				}
			} 
			/* End of num_of_active_hs/container_picture_width/container_slice_width/num_of_ss calucation */


			/* Calculate DSC+FEC Parity */
			{
				dsc_fec_parity = gTotal_bytes_per_line + (gFec_enc_split_number * 24 * 2) + (((32 - gFec_enc_last_split_data_cnt) * 24) / 24);
			
			}
			/* End of DSC+FEC Parity */


			/* START OF VID_DELAY_CONFIG_0 */
			{
				/* Excel sheet has a fixed value for this */
				_pA->f20Data[HDMI21_DSC_F20_VID_DELAY_CONFIG0].value = 0x00064001; 
				y++;
			}
			/* END OF VID_DELAY_CONFIG_0 */
		
			/* START OF VID_DELAY_CONFIG_0 */
			{
				/* Excel sheet has a fixed value for this */
				_pA->f20Data[HDMI21_DSC_F20_VID_DELAY_CONFIG1].value = 0x03000300; 
				y++;
			}
		
			/* START OF VID_WRITE_CONFIG_0 */
			{
				/* Excel sheet has a fixed value for this */
				_pA->f20Data[HDMI21_DSC_F20_VID_WRITE_CONFIG0].value = 0x106;
				y++;
			}

			/* START OF VID_READ_CONFIG_0 */
			{
				/* Excel sheet has a fixed value for this */
				_pA->f20Data[HDMI21_DSC_F20_VID_READ_CONFIG_0].value = 0x8;
				y++;
			}

			/* START OF VID_READ_CONFIG_1 */
			{
				#if 0 /* 2020/06/17 */
				__t0 = dsc_fec_parity >> 3;				
				#else
				if(gCfg_hactive_splnum != 0){
					__t0 = (((gCfg_hactive_splnum * 34) * 24) / 3) >> 3;
				}
				else {
					__t0 = 0;
				}
				#endif

				_pA->f20Data[HDMI21_DSC_F20_VID_READ_CONFIG_1].value = __t0; 
				y++;
			}

			/* START OF VID2FEC_CH */
			{
				/* Excel sheet has a fixed value for this */
				_pA->f20Data[HDMI21_DSC_F20_VID2FEC_CH].value = 0x76543210; 
				y++;
			}		
	

			/* START OF VID2FEC_ENABLE */
			{
				/* Excel sheet has a fixed value for this */
				_pA->f20Data[HDMI21_DSC_F20_VID2FEC_ENABLE].value = 0x111; 
				y++;
			}

			/* START OF DSC2CVI_EN */
			{
				/* Excel sheet has a fixed value for this */
				_pA->f20Data[HDMI21_DSC_F20_DSC2CVI_EN].value = 1; 
				y++;
			}
		
			/* START OF DSC2CVI_VSYNC */
			{
				/* Excel sheet has a fixed value for this */
				_pA->f20Data[HDMI21_DSC_F20_DSC2CVI_VSYNC].value = 0xF000000; 
				y++;
			}

			/* START OF DSC2CVI_VIDEO_FORMAT */
			{
				__t0  = _p->pps.bits_per_component;
				__t0 &= (0x0000000F);

				if     ( _p->pps.native_422 )  __t1 = 1;
				else if( _p->pps.native_420 )  __t1 = 0;
				else if( _p->pps.convert_rgb)  __t1 = 4;  
				else __t1 = 2;	

				__t1  = __t1 << 4;
				__t1 &= (0x00000070);

				__t2 = __t0 | __t1;

				_pA->f20Data[HDMI21_DSC_F20_DSC2CVI_VIDEO_FORMAT].value = __t2; 
				y++;
			}
			/* END OF DSC2CVI_VIDEO_FORMAT */
		
			/* START OF DSC2CVI_HSYNC */
			{
				/* Excel sheet has a fixed value for this */
				_pA->f20Data[HDMI21_DSC_F20_DSC2CVI_HSYNC].value = 0x01F40010; 
				y++;
			}
		
			/* START OF DSC2CVI_START_FIFO */
			{
				/* Excel sheet has a fixed value for this */
				_pA->f20Data[HDMI21_DSC_F20_DSC2CVI_START_FIFO].value = 0x01900780; 
				y++;
			}

			/* START OF D2C_SIG_ENABLE */
			{
				/* Excel sheet has a fixed value for this */
				_pA->f20Data[HDMI21_DSC_F20_D2C_SIG_ENABLE].value = 0x101; 
				y++;
			}

			/* START OF FDEC_DSC_R01 */
			{
				/* reg_fdec_vzise */
				__t0  = _p->pps.pic_height;
				__t0 &= (0x0000FFFF);

				/* reg_fdec_total_chunk_size */
				if((_p->pps.pic_width != 0) && (_p->pps.slice_width != 0) && (_p->pps.chunk_size != 0)) {
					__t1 = (_p->pps.pic_width / _p->pps.slice_width) * _p->pps.chunk_size;
				}
				else {
					__t1 = 0;
				}
				__t1  = __t1 << 16;
				__t1 &= (0xFFFF0000);


				__t2 = __t1 | __t0;
				_pA->f20Data[HDMI21_DSC_F20_FDEC_DSC_R01].value = __t2; 
				y++;
			}
			/* END OF FDEC_DSC_R01 */

			/* START OF FDEC_DSC_R02 */
			{
				/* Excel sheet has a fixed value for this */
				_pA->f20Data[HDMI21_DSC_F20_FDEC_DSC_R02].value = 0x00000010; 
				y++;
			}

			/* START OF FDEC_CONFIG_CTRL */
			{
				/*cfg_datasize */
				__t0 = gFec_enc_data_symbol_size; /* 2020/04/06 13:45 : CDK phone call. This is Fixed value of 32 */
		
				if((_p->hwVideo.video_format == 3) || (_p->hwVideo.video_format == 1) ){
					if(_p->hwVideo.vfreq >= 60) { __t6 =  0xA;}
					else						{ __t6 = 0x14;}
					__t7 = 0xA;
				}
				else {
					__t6 = gFec_enc_last_split_data_cnt;
					__t7 = gFec_enc_split_number;
				}

				__t6  = __t6 << 8;	 __t6 &= (0x00003F00);
				__t7  = __t7 << 16;  __t7 &= (0x003F0000);

				__t0 = ((__t0 | __t6) | __t7);

				_pA->f20Data[HDMI21_DSC_F20_FDEC_CONFIG_CTRL].value = __t0; 
				y++;
			}
			/* END OF FDEC_CONFIG_CTRL */

			/* START OF DEC_MAIN_CONF */
			{
				/* Excel sheet has a fixed value for this */
				_pA->f20Data[HDMI21_DSC_F20_DEC_MAIN_CONF].value = 0x050C0200; 
				y++;
			}
			/* END OF DEC_MAIN_CONF */

			/* START OF DEC0_DF_CTRL */
			{
				if((_p->pps.native_422 > 0) || (_p->pps.native_420)) { __t0 = 1;	}
				else 												 { __t0 = 0;	}
				__t1 = _p->pps.slice_width >> __t0;

				/* initial_tc0 */
				if 		(__t1 > 1100)	{	__t2 = 2; }
				else if (__t1 > 700)	{	__t2 = 3; }
				else if (__t1 > 320)	{	__t2 = 4; }
				else 					{	__t2 = 5; }	
				__t2 &= (0x0000000F);

				/* hsync delay */
				__t5  = 100; __t5 = __t5 << 4;
				__t5 &= (0x0003FFF0);

				/* ib_max_addr */
				switch (num_of_active_hs) {
					case 1   : 
						{ 
							if(num_of_ss == 2) __t7 = 799 ;
							else               __t7 = 399 ;
							break;
						}
					case 2   : 
						{ 
							if(num_of_ss == 2) __t7 = 511 ;
							else               __t7 = 255 ;
							break;
						}
					case 4   : 
						{
							__t7 = 16383; // not possible
						}
					default: __t7 = 16383;
				}

				__t7  = __t7 << 18;
				__t7 &= (0xFFFC0000);

				__t0 = ((__t2 | __t5) | __t7);

				_pA->f20Data[HDMI21_DSC_F20_DEC0_DF_CTRL].value = __t0; 
				y++;
			}
			/* END OF DEC0_DF_CTRL */

			/* START OF DEC1_DF_CTRL */
			{
				/* initial_tc */
				__t0 = 0x1;

				/* hsync delay */
				if(container_slice_width != 0) {
					__t1 = num_of_ss * (container_slice_width / 3); /* h_active */
				}
				else {
					__t1 = 0; /* h_active */
				}

				if((num_of_active_hs != 0) && (__t1 != 0)) {
					__t5 = __t1 / num_of_active_hs;
				}
				else {
					__t5 = 0;
				}

				__t5 = __t5 << 4;
				__t5 &= (0x0003FFF0);

				/* ib_max_addr : Excel document only comments to set this as same as DEC1_DF_CTRL */
				__t6  = _pA->f20Data[HDMI21_DSC_F20_DEC0_DF_CTRL].value;
				__t6 &= (0xFFFC0000);

				__t7 = ((__t0 | __t5) | __t6);

				_pA->f20Data[HDMI21_DSC_F20_DEC1_DF_CTRL].value = __t7; 

				y++;
			}
			/* END OF DEC1_DF_CTRL */

			/* START OF CRG_CVI02 */
			{
				/* Excel Document commented that this is fixed value of 0x1 */
				_pA->f20Data[HDMI21_DSC_F20_CRG_CVI02].value = 0x0;
				y++;
			}
			/* END OF CRG_CVI02 */
			
			/* START OF CRG_IIF13 */
			{
				/* Excel Document commented that this is fixed value of 0x1 */
				_pA->f20Data[HDMI21_DSC_F20_CRG_IIF13].value = 0x0; 
				y++;
			}

			/* Stuff moved from top to very bottom due to reuse of previous calculation */
			/* START OF D2C_SYNC_DELAY */
			{
				/*reg_d2c_sig_sync_delay_cnt_hsync */
				__t0  = _pA->f20Data[HDMI21_DSC_F20_DEC0_DF_CTRL].value;
				__t0 &= (0x0003FFF0); __t0 = __t0 >> 4; 
				
				__t1  = _pA->f20Data[HDMI21_DSC_F20_DEC1_DF_CTRL].value;
				__t1 &= (0x0003FFF0); __t1 = __t1 >> 4; 
				
				__t2 = __t0 + (__t1 * (num_of_active_hs - 1)); 
				__t2 &= (0x0000FFFF);

				/* reg_d2c_sig_sync_hline_delay_cnt_vsync */
				__t3 = 6;
				__t3 = __t3 << 16;

				__t4 = __t3 | __t2;

				_pA->f20Data[HDMI21_DSC_F20_D2C_SYNC_DELAY].value = __t4; 
				y++;
			}
			/* END OF D2C_SYNC_DELAY */

		}

		/* Defence Code : Check if every data was written */
		if(y != HDMI21_DSC_F20_MAXNUM) {
			HDMI20_ERROR("Error[%d] : F20 DSC Info count miss-match! Set[%d] != MaxNum[%d]\n",\
					_p->port, y, HDMI21_DSC_F20_MAXNUM);
			break;
		}

		/* Return Value */
		ret = RET_OK;
	} while(0);

	return ret;
}


