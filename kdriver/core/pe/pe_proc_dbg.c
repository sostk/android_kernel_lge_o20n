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

/** @file pe_proc_dbg.c
 *
 *  application test functions for picture enhance
 *
 *	@author		Seung-Jun, Youm(sj.youm@lge.com)
 *	@version	0.1
 *	@note
 *	@date		2011.06.11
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
#include <linux/fs.h>
#include <linux/proc_fs.h>
#include "linux/v4l2-ext/v4l2-controls-ext.h"
#include "linux/v4l2-ext/videodev2-ext.h"
#include "base_types.h"
#include "os_util.h"
#include "proc_util.h"
#include "debug_util.h"
#include "pe_kapi.h"
#include "pe_def.h"
#include "pe_drv.h"
#include "pe_cmn.h"
#include "pe_csc.h"
#include "pe_cmg.h"
#include "pe_nrd.h"
#include "pe_dnt.h"
#include "pe_shp.h"
#include "pe_ccm.h"
#include "pe_dcm.h"
#include "pe_win.h"
#include "pe_etc.h"
#include "pe_hst.h"
#include "pe_hdr.h"
#include "pe_kwrap.h"
#include "vpq_hwrap.h"
#include "vpq_hwrap_pe.h"
#include "vpq_hwrap_hdr.h"
#include "pe_proc_dbg.h"
#include "v4l2_vpq.h"
#include "v4l2_vpq_pe.h"
#include "v4l2_lgsr.h"
#include "pe_chpi_shp_hw_f20.h"
#include "pe_chpi_dnr_hw_f20.h"
#include "pe_chpi_tnr_hw_f20.h"
#include "pe_dcm_ddr_reg_e60f20.h"


/*----------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------*/
#define PE_PROC_DBG_WRAP_PATH		"/proc/lg/pe/dbg_wrap_func"
#define PE_PROC_DBG_KDRV_PATH		"/proc/lg/pe/dbg_kdrv_func"
#define PE_PROC_DBG_KHDR_PATH		"/proc/lg/pe/dbg_khdr_func"
#define PE_PROC_IOC_BLOK_PATH		"/proc/lg/pe/ioct_blocking"

#define PE_PROC_DBG_USAGE_NUM		0xfff

/* ver, yyyy/mm/dd/hh:mm */
#define PE_PROC_DBG_WRAP_VER		"2019/03/28/14:30"
#define PE_PROC_DBG_KDRV_VER		"2022/11/07/13:30"
#define PE_PROC_DBG_KHDR_VER		"2021/02/09/17:10"

/* ver, rev xxxx */
#define PE_PROC_DBG_DEFAULT_VER		"rev.12387"

/*----------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------*/
#if 0
typedef enum {
	PE_PROC_DBG_KWRAP_FUNC_OPEN            = 0x0,
	PE_PROC_DBG_KWRAP_FUNC_CLOSE           = 0x1,
	PE_PROC_DBG_KWRAP_FUNC_INIT            = 0x2,
	PE_PROC_DBG_KWRAP_FUNC_CONTRAST        = 0x10,
	PE_PROC_DBG_KWRAP_FUNC_BRIGHT          = 0x11,
	PE_PROC_DBG_KWRAP_FUNC_SATURATION      = 0x12,
	PE_PROC_DBG_KWRAP_FUNC_HUE             = 0x13,
	PE_PROC_DBG_KWRAP_FUNC_INCSC           = 0x30,
	PE_PROC_DBG_KWRAP_FUNC_OUTCSC          = 0x31,
	PE_PROC_DBG_KWRAP_FUNC_TONELUT         = 0x60,
	PE_PROC_DBG_KWRAP_FUNC_MAX
}PE_PROC_DBG_KWRAP_FUNCNUM;
#endif

typedef enum {
	PE_PROC_DBG_WRAP_FUNC_INIT            = 0x0,
	PE_PROC_DBG_WRAP_FUNC_UNINIT          = 0x1,
	PE_PROC_DBG_WRAP_FUNC_PICCTRL         = 0x2,
	PE_PROC_DBG_WRAP_FUNC_BLKLVL_EN       = 0x3,
	PE_PROC_DBG_WRAP_FUNC_BLKLVL          = 0x4,
	PE_PROC_DBG_WRAP_FUNC_MUTEONOFF       = 0x5,
	PE_PROC_DBG_WRAP_FUNC_BLKLVL2         = 0x6,
	PE_PROC_DBG_WRAP_FUNC_MAX
}PE_PROC_DBG_HWRAP_FUNCNUM;

typedef enum {
	PE_PROC_DBG_KDRV_FUNC_MSG                = 0x0,
	PE_PROC_DBG_KDRV_FUNC_LOGM               = 0x1,
	PE_PROC_DBG_KDRV_FUNC_TASK_OPERATION     = 0x2,
	PE_PROC_DBG_KDRV_FUNC_GET_PIC_DISP_INFO  = 0x3,
	PE_PROC_DBG_KDRV_FUNC_PRINT_DEFAULT_ITEM = 0x4,
	PE_PROC_DBG_KDRV_FUNC_PRINT_DEFAULT      = 0x5,
	PE_PROC_DBG_KDRV_FUNC_PRINT_DDR_DB       = 0x6,
	PE_PROC_DBG_KDRV_FUNC_PRINT_LGSR_DDR_DB  = 0x7,
	PE_PROC_DBG_KDRV_FUNC_BLOCK_PE_FUNCTION  = 0x8,
	PE_PROC_DBG_KDRV_FUNC_TOGGLE_EASY_DB     = 0x9,
	PE_PROC_DBG_KDRV_FUNC_PRINT_LGSR_STATUS  = 0xa,
	PE_PROC_DBG_KDRV_FUNC_PRINT_SHP          = 0xb,
	PE_PROC_DBG_KDRV_FUNC_PRINT_SHP_SQM      = 0xc,
	PE_PROC_DBG_KDRV_FUNC_PRINT_NR_SQM       = 0xd,
	PE_PROC_DBG_KDRV_FUNC_LLLUT       		 = 0xe,
	PE_PROC_DBG_KDRV_FUNC_GET_LLLUT          = 0xf,
	PE_PROC_DBG_KDRV_FUNC_BLOCK_LGSR  		 = 0x10,
	PE_PROC_DBG_KDRV_FUNC_PRINT_F20_DDR_DB   = 0x11,
	PE_PROC_DBG_KDRV_FUNC_PRINT_F20_LGSR_DDR_DB  = 0x12,
	PE_PROC_DBG_KDRV_FUNC_GET_PIC_GENE_INFO  = 0x13,
	PE_PROC_DBG_KDRV_FUNC_GET_F20_TBL_SHP    = 0x14,
	PE_PROC_DBG_KDRV_FUNC_SET_DCE_LUT_ACCEL  = 0x15,
	PE_PROC_DBG_KDRV_FUNC_SET_DCE_DB		 = 0x16,
	PE_PROC_DBG_KDRV_FUNC_GET_DCE_DB  		 = 0x17,
	PE_PROC_DBG_KDRV_FUNC_CMP_LGSR_DB  		 = 0x18,
	PE_PROC_DBG_KDRV_FUNC_GET_DCE_DB_INFO	 = 0x19,
	PE_PROC_DBG_KDRV_FUNC_MAX
}PE_PROC_DBG_KDRV_FUNCNUM;

typedef enum {
	PE_PROC_DBG_KHDR_FUNC_TRACE           = 0,
	PE_PROC_DBG_KHDR_FUNC_ENABLE          = 1,
	PE_PROC_DBG_KHDR_FUNC_G_MODE          = 2,
	PE_PROC_DBG_KHDR_FUNC_S_MODE          = 3,
	PE_PROC_DBG_KHDR_FUNC_G_TONE          = 4,
	PE_PROC_DBG_KHDR_FUNC_S_TONE          = 5,
	PE_PROC_DBG_KHDR_FUNC_G_Y_GN          = 6,
	PE_PROC_DBG_KHDR_FUNC_S_Y_GN          = 7,
	PE_PROC_DBG_KHDR_FUNC_G_HIST          = 8,
	PE_PROC_DBG_KHDR_FUNC_G_CSC           = 9,
	PE_PROC_DBG_KHDR_FUNC_S_CSC           = 10,
	PE_PROC_DBG_KHDR_FUNC_G_PAT           = 11,
	PE_PROC_DBG_KHDR_FUNC_S_PAT           = 12,
	PE_PROC_DBG_KHDR_FUNC_G_CC            = 13,
	PE_PROC_DBG_KHDR_FUNC_S_CC            = 14,
	PE_PROC_DBG_KHDR_FUNC_G_EOTF          = 15,
	PE_PROC_DBG_KHDR_FUNC_S_EOTF          = 16,
	PE_PROC_DBG_KHDR_FUNC_G_OETF          = 17,
	PE_PROC_DBG_KHDR_FUNC_S_OETF          = 18,
	PE_PROC_DBG_KHDR_FUNC_MAX
}PE_PROC_DBG_KHDR_FUNCNUM;

typedef enum
{
	PE_PROC_INPUT_CSC_BYPASS = 0,		///< ycbcr to ycbcr
	PE_PROC_INPUT_CSC_LIMIT,			///< ycbcr(0~255) to ycbcr(16~235)
	PE_PROC_INPUT_CSC_EXPEND,			///< ycbcr(32~235) to ycbcr(16~235)
	PE_PROC_INPUT_CSC_EXPEND_CVD,		///< ycbcr(32~235) to ycbcr(16~235)
	PE_PROC_INPUT_CSC_RGB_Y709_LINEAR,	///< rgb(16~235) to y709(16~235)
	PE_PROC_INPUT_CSC_RGB_Y709_LIMIT,	///< rgb(0~255) to y709(16~235)
	PE_PROC_INPUT_CSC_RGB_Y601_LINEAR,	///< rgb(16~235) to y601(16~235)
	PE_PROC_INPUT_CSC_RGB_Y601_LIMIT,	///< rgb(0~255) to y601(16~235)
	PE_PROC_INPUT_CSC_RGB_Y601_SECAM,	///< rgb(16~235) to y601(16~235), for secam
	PE_PROC_INPUT_CSC_NUM				///< max num
}
PE_PROC_INPUT_CSC_TYPE;

#define PE_DBG_SRC_TYPE_TO_STR(_x)		(\
	((_x)==LX_PE_SRC_DTV)?			"LX_PE_SRC_DTV":\
	((_x)==LX_PE_SRC_ATV)?			"LX_PE_SRC_ATV":\
	((_x)==LX_PE_SRC_CVBS)?			"LX_PE_SRC_CVBS":\
	((_x)==LX_PE_SRC_SCART)?		"LX_PE_SRC_SCART":\
	((_x)==LX_PE_SRC_COMP)?			"LX_PE_SRC_COMP":\
	((_x)==LX_PE_SRC_RGBPC)?		"LX_PE_SRC_RGBPC":\
	((_x)==LX_PE_SRC_HDMI)?			"LX_PE_SRC_HDMI":\
	"LX_PE_SRC_NUM")

#define PE_DBG_FMT_TYPE_TO_STR(_x)		(\
	((_x)==LX_PE_FMT_SD)?			"LX_PE_FMT_SD":\
	((_x)==LX_PE_FMT_HD)?			"LX_PE_FMT_HD":\
	((_x)==LX_PE_FMT_UHD)?			"LX_PE_FMT_UHD":\
	"LX_PE_FMT_NUM")

#define PE_DBG_CSTD_TYPE_TO_STR(_x)		(\
	((_x)==LX_PE_CSTD_NTSC)?		"LX_PE_CSTD_NTSC":\
	((_x)==LX_PE_CSTD_PAL)?			"LX_PE_CSTD_PAL":\
	((_x)==LX_PE_CSTD_SECAM)?		"LX_PE_CSTD_SECAM":\
	"LX_PE_CSTD_NUM")

#define PE_DBG_HDMI_TYPE_TO_STR(_x)		(\
	((_x)==LX_PE_HDMI_TV)?			"LX_PE_HDMI_TV":\
	((_x)==LX_PE_HDMI_PC)?			"LX_PE_HDMI_PC":\
	"LX_PE_HDMI_NUM")

#define PE_DBG_SCART_TYPE_TO_STR(_x)		(\
	((_x)==LX_PE_SCART_AV)?			"LX_PE_SCART_AV":\
	((_x)==LX_PE_SCART_RGB)?		"LX_PE_SCART_RGB":\
	"LX_PE_SCART_NUM")

#define PE_DBG_FR_TYPE_TO_STR(_x)		(\
	((_x)==LX_PE_FR_60HZ)?			"LX_PE_FR_60HZ":\
	((_x)==LX_PE_FR_50HZ)?			"LX_PE_FR_50HZ":\
	"LX_PE_FR_NUM")

#define PE_DBG_OUT_TYPE_TO_STR(_x)		(\
	((_x)==LX_PE_OUT_2D)?			"LX_PE_OUT_2D":\
	((_x)==LX_PE_OUT_3D_2D)?		"LX_PE_OUT_3D_2D":\
	((_x)==LX_PE_OUT_2D_3D)?		"LX_PE_OUT_2D_3D":\
	((_x)==LX_PE_OUT_UD)?			"LX_PE_OUT_UD":\
	((_x)==LX_PE_OUT_TB)?			"LX_PE_OUT_TB":\
	((_x)==LX_PE_OUT_SS)?			"LX_PE_OUT_SS":\
	((_x)==LX_PE_OUT_FS)?			"LX_PE_OUT_FS":\
	((_x)==LX_PE_OUT_LA)?			"LX_PE_OUT_LA":\
	((_x)==LX_PE_OUT_DUAL_TB)?		"LX_PE_OUT_DUAL_TB":\
	((_x)==LX_PE_OUT_DUAL_SS)?		"LX_PE_OUT_DUAL_SS":\
	((_x)==LX_PE_OUT_DUAL_FULL)?	"LX_PE_OUT_DUAL_FULL":\
	((_x)==LX_PE_OUT_PIP)?			"LX_PE_OUT_PIP":\
	"LX_PE_OUT_NUM")

#define PE_DBG_SCAN_TYPE_TO_STR(_x)		(\
	((_x)==LX_PE_SCAN_INTERLACE)?	"LX_PE_SCAN_INTERLACE":\
	((_x)==LX_PE_SCAN_PROGRESS)?	"LX_PE_SCAN_PROGRESS":\
	"LX_PE_SCAN_NUM")

#define PE_DBG_DTV_TYPE_TO_STR(_x)		(\
	((_x)==LX_PE_DTV_NORMAL)?		"LX_PE_DTV_NORMAL":\
	((_x)==LX_PE_DTV_FILEPLAY)?		"LX_PE_DTV_FILEPLAY":\
	((_x)==LX_PE_DTV_HDDPLAY)?		"LX_PE_DTV_HDDPLAY":\
	((_x)==LX_PE_DTV_PHOTOPLAY)?	"LX_PE_DTV_PHOTOPLAY":\
	((_x)==LX_PE_DTV_TESTPIC)?		"LX_PE_DTV_TESTPIC":\
	((_x)==LX_PE_DTV_CAMERA)?		"LX_PE_DTV_CAMERA":\
	((_x)==LX_PE_DTV_INVALID)?		"LX_PE_DTV_INVALID":\
	"LX_PE_DTV_NUM")

#define PE_DBG_HDD_TYPE_TO_STR(_x)		(\
	((_x)==LX_PE_HDD_SRC_DTV)?		"LX_PE_HDD_SRC_DTV":\
	((_x)==LX_PE_HDD_SRC_ATV60)?	"LX_PE_HDD_SRC_ATV60":\
	((_x)==LX_PE_HDD_SRC_ATV50)?	"LX_PE_HDD_SRC_ATV50":\
	((_x)==LX_PE_HDD_SRC_AV60)?		"LX_PE_HDD_SRC_AV60":\
	((_x)==LX_PE_HDD_SRC_AV50)?		"LX_PE_HDD_SRC_AV50":\
	((_x)==LX_PE_HDD_SRC_SCARTRGB)?	"LX_PE_HDD_SRC_SCARTRGB":\
	((_x)==LX_PE_HDD_SRC_INVALID)?	"LX_PE_HDD_SRC_INVALID":\
	"LX_PE_HDD_SRC_NUM")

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
static int pe_proc_dbg_getwinid (UINT32 wid);
static void pe_proc_dbg_showdisplayinfo(LX_PE_INF_DISPLAY_T *info);


/*----------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------*/
/* input(cvi) csc */
const unsigned short g_pe_proc_dbg_input_mtrx_bypass[PE_NUM_OF_CSC_COEF] = {
	0x1000, 0x0000, 0x0000,		//  1.0000, 0.0000, 0.0000
	0x0000, 0x1000, 0x0000,		//  0.0000, 1.0000, 0.0000
	0x0000, 0x0000, 0x1000};	//  0.0000, 0.0000, 1.0000
const unsigned short g_pe_proc_dbg_input_mtrx_limit[PE_NUM_OF_CSC_COEF]= {
	0x0db0, 0x0000, 0x0000,		//  0.8555, 0.0000, 0.0000
	0x0000, 0x1000, 0x0000,		//  0.0000, 1.0000, 0.0000
	0x0000, 0x0000, 0x1000};	//  0.0000, 0.0000, 1.0000
const unsigned short g_pe_proc_dbg_input_mtrx_expend[PE_NUM_OF_CSC_COEF]= {
	0x1166, 0x0000, 0x0000,		//  1.0874, 0.0000, 0.0000
	0x0000, 0x1000, 0x0000,		//  0.0000, 1.0000, 0.0000
	0x0000, 0x0000, 0x1000};	//  0.0000, 0.0000, 1.0000
const unsigned short g_pe_proc_dbg_input_mtrx_expend_cvd[PE_NUM_OF_CSC_COEF]= {
	0x1142, 0x0000, 0x0000,		//  1.0786, 0.0000, 0.0000
	0x0000, 0x1000, 0x0000,		//  0.0000, 1.0000, 0.0000
	0x0000, 0x0000, 0x1000};	//  0.0000, 0.0000, 1.0000
const unsigned short g_pe_proc_dbg_input_rgb_y709_linear[PE_NUM_OF_CSC_COEF]= {
	0x0b70, 0x0126, 0x0368,		//  0.7148, 0.0718, 0.2129
	0xf9b3, 0x082d, 0xfe22,		// -0.3938, 0.5110,-0.1167
	0xf894, 0xff40, 0x082d};	// -0.4639,-0.0469, 0.5110
const unsigned short g_pe_proc_dbg_input_rgb_y709_limit[PE_NUM_OF_CSC_COEF]= {
	0x09d2, 0x00fd, 0x02ed,		//  0.6138, 0.0618, 0.1829
	0xfa98, 0x0706, 0xfe62,		// -0.3379, 0.4390,-0.1011
	0xf99e, 0xff5d, 0x0706};	// -0.3989,-0.0398, 0.4390
const unsigned short g_pe_proc_dbg_input_rgb_y601_linear[PE_NUM_OF_CSC_COEF]= {
	0x0964, 0x01d2, 0x04c8,		//  0.5869, 0.1138, 0.2988
	0xfa94, 0x082d, 0xfd40,		// -0.3389, 0.5110,-0.1719
	0xf927, 0xfead, 0x082d};	// -0.4280,-0.0828, 0.5110
const unsigned short g_pe_proc_dbg_input_rgb_y601_limit[PE_NUM_OF_CSC_COEF]= {
	0x0810, 0x0191, 0x041c,		//  0.5039, 0.0979, 0.2568
	0xfb59, 0x0706, 0xfda2,		// -0.2908, 0.4390,-0.1479
	0xfa1d, 0xfede, 0x0706};	// -0.3679,-0.0708, 0.4390
const unsigned short g_pe_proc_dbg_input_rgb_y601_secam[PE_NUM_OF_CSC_COEF]= {
	0x1000, 0x0000, 0x0000,		//  1.0000, 0.0000, 0.0000
	0x0000, 0x0de4, 0x0000,		//  0.0000, 0.8682, 0.0000
	0x0000, 0x0000, 0x131f};	//  0.0000, 0.0000, 1.1951
const unsigned short g_pe_proc_dbg_input_ofst_bypass[PE_NUM_OF_CSC_OFST] = {
	0x0000, 0x0000, 0x0000,		//   0,   0,   0
	0x0000, 0x0000, 0x0000};	//   0,   0,   0
const unsigned short g_pe_proc_dbg_input_ofst_limit[PE_NUM_OF_CSC_OFST] = {
	0x0000, 0x0000, 0x0000,		//   0,   0,   0
	0x0040, 0x0000, 0x0000};	//  64,   0,   0
const unsigned short g_pe_proc_dbg_input_ofst_expend[PE_NUM_OF_CSC_OFST] = {
	0x0000, 0x0000, 0x0000,		//   0,   0,   0
	0xffae, 0x0000, 0x0000};	// -82,   0,   0
const unsigned short g_pe_proc_dbg_input_ofst_expend_cvd[PE_NUM_OF_CSC_OFST] = {
	0x0780, 0x0000, 0x0000,		//-128,   0,   0
	0x0040, 0x0000, 0x0000};	//  64,   0,   0
const unsigned short g_pe_proc_dbg_input_ofst_rgb_y_linear[PE_NUM_OF_CSC_OFST] = {
	0x0000, 0x0000, 0x0000,		//   0,   0,   0
	0x0000, 0x0200, 0x0200};	//   0, 512, 512
const unsigned short g_pe_proc_dbg_input_ofst_rgb_y_limit[PE_NUM_OF_CSC_OFST] = {
	0x0000, 0x0000, 0x0000,		//   0,   0,   0
	0x0040, 0x0200, 0x0200};	//  64, 512, 512
const unsigned short g_pe_proc_dbg_input_ofst_rgb_y_secam[PE_NUM_OF_CSC_OFST] = {
	0x0000, 0xfe00, 0xfe00,		//   0,-512,-512
	0x0000, 0x0200, 0x0200};	//   0, 512, 512

/* h10(2017) */
const UINT32 _g_pe_h10_tm_dflt0[33] = {
	0x00000000,
	0x08004FC5,
	0x100095F9,
	0x1800BA9B,
	0x2000CFCC,
	0x2800DD5D,
	0x3000E6B6,
	0x3800ED86,
	0x4000F29E,
	0x4800F6A4,
	0x5000F9CF,
	0x5800FC63,
	0x6000FE8A,
	0x6800FFFF,
	0x7000FFFF,
	0x7800FFFF,
	0x8000FFFF,
	0x8800FFFF,
	0x9000FFFF,
	0x9800FFFF,
	0xA000FFFF,
	0xA800FFFF,
	0xB000FFFF,
	0xB800FFFF,
	0xC000FFFF,
	0xC800FFFF,
	0xD000FFFF,
	0xD800FFFF,
	0xE000FFFF,
	0xE800FFFF,
	0xF000FFFF,
	0xF800FFFF,
	0xFFFFFFFF};

/* h10(201801) x */
const UINT32 _g_pe_h10_tm_dflt1_x[33] = {
	0x00000000,
	0x00FF24B9,
	0x015DB7AF,
	0x024031D5,
	0x02D6C9DA,
	0x0369D71B,
	0x03E3F96C,
	0x0668F631,
	0x08160151,
	0x0A02D93D,
	0x0B14A0A9,
	0x0F2F2E53,
	0x1394F3CE,
	0x170770A6,
	0x1BB092FC,
	0x1F8EC994,
	0x25F16095,
	0x2B3E5708,
	0x31910832,
	0x370A3A4F,
	0x3E850C37,
	0x43EC6474,
	0x5135FD8C,
	0x59E065E1,
	0x61A432BC,
	0x6C1137A9,
	0x726549EC,
	0x7B2ADC72,
	0x833EEC41,
	0x8850A236,
	0x94168046,
	0xA8C8A38E,
	0xFFFFFFFF};
/* h10(201801) y */
const UINT32 _g_pe_h10_tm_dflt1_y[33] = {
	0x00000000,
	0x00000259,
	0x00000338,
	0x0000054E,
	0x000006B1,
	0x0000080C,
	0x0000092C,
	0x00000F1C,
	0x0000130F,
	0x00001799,
	0x00001A1E,
	0x000023CA,
	0x00002E28,
	0x00003648,
	0x00004144,
	0x00004A62,
	0x0000596F,
	0x000065ED,
	0x000074D4,
	0x000081BB,
	0x0000935C,
	0x0000A019,
	0x0000BF6A,
	0x0000CCCC,
	0x0000D5C2,
	0x0000E147,
	0x0000E7AD,
	0x0000EF5B,
	0x0000F47A,
	0x0000F709,
	0x0000FC28,
	0x0000FEB7,
	0x0000FFFF};

/* s2h_0 */
const UINT32 _g_pe_s2h_tm_dflt0[33] = {
	0x00000000,
	0x00400100,
	0x007701DC,
	0x00AE02B8,
	0x00E40390,
	0x011B046C,
	0x01520548,
	0x01890624,
	0x01C00700,
	0x01F607D8,
	0x022D08B4,
	0x02640990,
	0x029B0A6C,
	0x02D20B48,
	0x03080C20,
	0x033F0CFC,
	0x03650D94,
	0x03AC0EB0,
	0x03FF0FFF,
	0x03FF0FFF,
	0x03FF0FFF,
	0x03FF0FFF,
	0x03FF0FFF,
	0x03FF0FFF,
	0x03FF0FFF,
	0x03FF0FFF,
	0x03FF0FFF,
	0x03FF0FFF,
	0x03FF0FFF,
	0x03FF0FFF,
	0x03FF0FFF,
	0x03FF0FFF,
	0x03FF0FFF};

/* s2h_1 */
const UINT32 _g_pe_s2h_tm_dflt1[33] = {
	0x00000003,
	0x000c000a,
	0x0018001b,
	0x00240038,
	0x00300058,
	0x003c0068,
	0x0048005e,
	0x00540044,
	0x0060002d,
	0x006c0023,
	0x00780022,
	0x0084001e,
	0x0090001b,
	0x009c0017,
	0x00a80014,
	0x00b40011,
	0x00c0000f,
	0x00cc000c,
	0x00d8000a,
	0x00e40009,
	0x00f00009,
	0x00fc0009,
	0x01080009,
	0x01140009,
	0x01200009,
	0x012c0009,
	0x01380009,
	0x01440009,
	0x01500006,
	0x015c0003,
	0x01670001,
	0x01670001,
	0x01670001};

/* ygain */
const UINT32 _g_pe_yg_lut_dflt0[33] = {
	0x00000000,
	0x00150333,
	0x0055043C,
	0x00C004FC,
	0x01560598,
	0x0216061D,
	0x03010694,
	0x041706FF,
	0x05580761,
	0x06C307BC,
	0x08590812,
	0x0A1A0862,
	0x0C0608AE,
	0x0E1C08F6,
	0x105D093B,
	0x12C9097D,
	0x156009BD,
	0x184C09FE,
	0x1BC80A43,
	0x1FEF0A8D,
	0x24E00ADC,
	0x2AC30B30,
	0x31C70B88,
	0x3A220BE5,
	0x44150C47,
	0x4FEF0CAD,
	0x5E0E0D19,
	0x6EDF0D89,
	0x82E70DFE,
	0x9AC40E78,
	0xB7300EF7,
	0xD90B0F7B,
	0xFFFF1000};

/*============================================================================
	Implementation Group
============================================================================*/
#if 0	//example
void pe_proc_dbg_kwrap_help(void)
{
	printk("----------------------------------------\n");
	printk("status\n");
	printk("----------------------------------------\n");
	printk(" chip ver.:0x%X,  kwrap chip ver.:0x%08X\n", lx_chip_rev(), g_pe_kwrap_ver_mask);
	printk(" open(%d), init(%d)\n", pe_kwrap_isopened(), pe_kwrap_isinitialized());
	printk("----------------------------------------\n");
	printk("dbg_kwrap_func\n");
	printk("----------------------------------------\n");
	printk(" OPEN : echo %x > %s\n",PE_PROC_DBG_KWRAP_FUNC_OPEN,PE_PROC_DBG_KWRAP_PATH);
	printk(" CLOSE : echo %x > %s\n",PE_PROC_DBG_KWRAP_FUNC_CLOSE,PE_PROC_DBG_KWRAP_PATH);
	printk(" INIT : echo %x > %s\n",PE_PROC_DBG_KWRAP_FUNC_INIT,PE_PROC_DBG_KWRAP_PATH);
	printk("----------------------------------------\n");
	printk(" CONTRAST : echo %x [wid] [val] > %s\n",PE_PROC_DBG_KWRAP_FUNC_CONTRAST,PE_PROC_DBG_KWRAP_PATH);
	printk(" BRIGNT : echo %x [wid] [val] > %s\n",PE_PROC_DBG_KWRAP_FUNC_BRIGHT,PE_PROC_DBG_KWRAP_PATH);
	printk(" SATURATION : echo %x [wid] [val] > %s\n",PE_PROC_DBG_KWRAP_FUNC_SATURATION,PE_PROC_DBG_KWRAP_PATH);
	printk(" HUE : echo %x [wid] [val] > %s\n",PE_PROC_DBG_KWRAP_FUNC_HUE,PE_PROC_DBG_KWRAP_PATH);
	printk(" INCSC : echo %x [wid] [type] > %s\n",PE_PROC_DBG_KWRAP_FUNC_INCSC,PE_PROC_DBG_KWRAP_PATH);
	printk(" OUTCSC : echo %x [wid] [type] > %s\n",PE_PROC_DBG_KWRAP_FUNC_OUTCSC,PE_PROC_DBG_KWRAP_PATH);
	printk(" TONELUT : echo %x [wid] [path] [lut] > %s\n",PE_PROC_DBG_KWRAP_FUNC_TONELUT,PE_PROC_DBG_KWRAP_PATH);
	printk(" >> usage : echo [funcnum] %x > %s\n",PE_PROC_DBG_USAGE_NUM,PE_PROC_DBG_KWRAP_PATH);
	printk("----------------------------------------\n");
	return;
}

void pe_proc_dbg_kwrap_func(char *command)
{
	int ret = RET_OK;
	UINT32 val[5];
	PE_PROC_DBG_KWRAP_FUNCNUM func_num;
	sscanf(command," %x",(int *)&func_num);
	printk(" ** kwrap dbg func num : 0x%x, command : %s\n",func_num,command);
	switch(func_num)
	{
		case PE_PROC_DBG_KWRAP_FUNC_OPEN:
		{
			printk("pe_kwrap_open\n");
			pe_kwrap_open();
		}break;
		case PE_PROC_DBG_KWRAP_FUNC_CLOSE:
		{
			printk("pe_kwrap_close\n");
			pe_kwrap_close();
		}break;
		case PE_PROC_DBG_KWRAP_FUNC_INIT:
		{
			printk("pe_kwrap_init\n");
			pe_kwrap_init();
		}break;
		case PE_PROC_DBG_KWRAP_FUNC_CONTRAST:
		{
			sscanf(command," %x %x %d",(int *)&func_num,&val[0],&val[1]);
			if (val[0]==PE_PROC_DBG_USAGE_NUM){
				printk(" CONTRAST : echo %x [wid] [value] > %s\n",PE_PROC_DBG_KWRAP_FUNC_CONTRAST,PE_PROC_DBG_KWRAP_PATH);
				printk("   contrast(0~512~1023, else:get)\n");
				printk("\n");
				break;
			}
			printk("   wid:%d\n",val[0]);
			printk("   contrast(0~512~1023, else:get) : %x\n",val[1]);
			if (val[1]<1024)
			{
				LX_PE_CMN_CONTRAST_T param;
				param.win_id = val[0];
				param.contrast = (UINT16)val[1];
				ret = KWRAP_PE_SetContrast((void *)&param);
				if (ret!=RET_OK){
					printk("[%s,%d]KWRAP_PE_SetContrast() error\n", __F__, __L__);
					break;
				}
			}
			else
			{
				LX_PE_CMN_CONTRAST_T param;
				param.win_id = val[0];
				ret = KWRAP_PE_GetContrast((void *)&param);
				if (ret!=RET_OK){
					printk("[%s,%d]KWRAP_PE_GetContrast() error\n", __F__, __L__);
					break;
				}
				printk("[wid:%d] contrast : %d\n",param.win_id,param.contrast);
			}
		}break;
		case PE_PROC_DBG_KWRAP_FUNC_BRIGHT:
		{
			sscanf(command," %x %x %d",(int *)&func_num,&val[0],&val[1]);
			if (val[0]==PE_PROC_DBG_USAGE_NUM){
				printk(" BRIGHT : echo %x [wid] [value] > %s\n",PE_PROC_DBG_KWRAP_FUNC_BRIGHT,PE_PROC_DBG_KWRAP_PATH);
				printk("   bright(0~512~1023, else:get)\n");
				printk("\n");
				break;
			}
			printk("   wid:%d\n",val[0]);
			printk("   bright(0~512~1023, else:get) : %x\n",val[1]);
			if (val[1]<1024)
			{
				LX_PE_CMN_BRIGHTNESS_T param;
				param.win_id = val[0];
				param.brightness = (UINT16)val[1];
				ret = KWRAP_PE_SetBrightness((void *)&param);
				if (ret!=RET_OK){
					printk("[%s,%d]KWRAP_PE_SetBrightness() error\n", __F__, __L__);
					break;
				}
			}
			else
			{
				LX_PE_CMN_BRIGHTNESS_T param;
				param.win_id = val[0];
				ret = KWRAP_PE_GetBrightness((void *)&param);
				if (ret!=RET_OK){
					printk("[%s,%d]KWRAP_PE_GetBrightness() error\n", __F__, __L__);
					break;
				}
				printk("[wid:%d] bright : %d\n",param.win_id,param.brightness);
			}
		}break;
		case PE_PROC_DBG_KWRAP_FUNC_SATURATION:
		{
			sscanf(command," %x %x %d",(int *)&func_num,&val[0],&val[1]);
			if (val[0]==PE_PROC_DBG_USAGE_NUM){
				printk(" SATURATION : echo %x [wid] [value] > %s\n",PE_PROC_DBG_KWRAP_FUNC_SATURATION,PE_PROC_DBG_KWRAP_PATH);
				printk("   saturation(0~128~255, else:get)\n");
				printk("\n");
				break;
			}
			printk("   wid:%d\n",val[0]);
			printk("   saturation(0~128~255, else:get) : %x\n",val[1]);
			if (val[1]<256)
			{
				LX_PE_CMN_SATURATION_T param;
				param.win_id = val[0];
				param.saturation = (UINT16)val[1];
				ret = KWRAP_PE_SetSaturation((void *)&param);
				if (ret!=RET_OK){
					printk("[%s,%d]KWRAP_PE_SetSaturation() error\n", __F__, __L__);
					break;
				}
			}
			else
			{
				LX_PE_CMN_SATURATION_T param;
				param.win_id = val[0];
				ret = KWRAP_PE_GetSaturation((void *)&param);
				if (ret!=RET_OK){
					printk("[%s,%d]KWRAP_PE_GetSaturation() error\n", __F__, __L__);
					break;
				}
				printk("[wid:%d] saturation : %d\n",param.win_id,param.saturation);
			}
		}break;
		case PE_PROC_DBG_KWRAP_FUNC_HUE:
		{
			sscanf(command," %x %x %d",(int *)&func_num,&val[0],&val[1]);
			if (val[0]==PE_PROC_DBG_USAGE_NUM){
				printk(" HUE : echo %x [wid] [value] > %s\n",PE_PROC_DBG_KWRAP_FUNC_HUE,PE_PROC_DBG_KWRAP_PATH);
				printk("   hue(0~128~255, else:get)\n");
				printk("\n");
				break;
			}
			printk("   wid:%d\n",val[0]);
			printk("   hue(0~128~255, else:get) : %x\n",val[1]);
			if (val[1]<256)
			{
				LX_PE_CMN_HUE_T param;
				param.win_id = val[0];
				param.hue = (UINT16)val[1];
				ret = KWRAP_PE_SetHue((void *)&param);
				if (ret!=RET_OK){
					printk("[%s,%d]KWRAP_PE_SetHue() error\n", __F__, __L__);
					break;
				}
			}
			else
			{
				LX_PE_CMN_HUE_T param;
				param.win_id = val[0];
				ret = KWRAP_PE_GetHue((void *)&param);
				if (ret!=RET_OK){
					printk("[%s,%d]KWRAP_PE_GetHue() error\n", __F__, __L__);
					break;
				}
				printk("[wid:%d] hue : %d\n",param.win_id,param.hue);
			}
		}break;
		case PE_PROC_DBG_KWRAP_FUNC_INCSC:
		{
			sscanf(command," %x %x %x",(int *)&func_num,&val[0],&val[1]);
			if (val[0]==PE_PROC_DBG_USAGE_NUM){
				printk(" INCSC   : echo %x [wid] [type] > %s\n",PE_PROC_DBG_KWRAP_FUNC_INCSC,PE_PROC_DBG_KWRAP_PATH);
				printk("   type : \n");
				printk("   [00] PE_PROC_INPUT_CSC_BYPASS\n");
				printk("   [01] PE_PROC_INPUT_CSC_LIMIT\n");
				printk("   [02] PE_PROC_INPUT_CSC_EXPEND\n");
				printk("   [03] PE_PROC_INPUT_CSC_EXPEND_CVD\n");
				printk("   [04] PE_PROC_INPUT_CSC_RGB_Y709_LINEAR\n");
				printk("   [05] PE_PROC_INPUT_CSC_RGB_Y709_LIMIT\n");
				printk("   [06] PE_PROC_INPUT_CSC_RGB_Y601_LINEAR\n");
				printk("   [07] PE_PROC_INPUT_CSC_RGB_Y601_LIMIT\n");
				printk("   [08] PE_PROC_INPUT_CSC_RGB_Y601_SECAM\n");
				printk("   else get\n");
				printk("\n");
				break;
			}
			printk("   wid:%d, type:%d\n",val[0],val[1]);
			if (val[1]<PE_PROC_INPUT_CSC_NUM)
			{
				PE_PROC_CTRL_T ctrl_param;
				ctrl_param.wid = val[0];
				ctrl_param.data = (PE_PROC_INPUT_CSC_TYPE)val[1];
				ret = KWRAP_PE_SetInputCscCtrl(&ctrl_param);
				if (ret!=RET_OK){
					printk("[%s,%d]KWRAP_PE_SetInputCscCtrl() error\n", __F__, __L__);
					break;
				}
			}
			else
			{
				LX_PE_CSC_INPUT_T param;
				UINT16 *coeff, *offset;
				param.win_id = val[0];
				param.enable = TRUE;
				ret = KWRAP_PE_GetInputCscParam((void *)&param);
				if (ret!=RET_OK){
					printk("[%s,%d]KWRAP_PE_SetInputCscCtrl() error\n", __F__, __L__);
					break;
				}
				printk("\n	>>> get input csc <<< \n");
				printk("	ch_id:0x%x, en:%d\n", param.win_id, param.enable? 1:0);
				coeff = param.matrix;
				offset = param.offset;
				printk(" ----------------------------------------\n"\
					  " matrix 0,1,2, 0,3 = 0x%04x, 0x%04x, 0x%04x, 0x%04x, 0x%04x\n"\
					  " matrix 3,4,5, 1,4 = 0x%04x, 0x%04x, 0x%04x, 0x%04x, 0x%04x\n"\
					  " matrix 6,7,8, 2,5 = 0x%04x, 0x%04x, 0x%04x, 0x%04x, 0x%04x\n", \
						coeff[0], coeff[1], coeff[2], offset[0], offset[3], \
						coeff[3], coeff[4], coeff[5], offset[1], offset[4], \
						coeff[6], coeff[7], coeff[8], offset[2], offset[5]);
				printk(" ----------------------------------------\n");
			}
		}break;
		case PE_PROC_DBG_KWRAP_FUNC_OUTCSC:
		{
			sscanf(command," %x %x %x",(int *)&func_num,&val[0],&val[1]);
			if (val[0]==PE_PROC_DBG_USAGE_NUM){
				printk(" OUTCSC  : echo %x [wid] [type] > %s\n",PE_PROC_DBG_KWRAP_FUNC_OUTCSC,PE_PROC_DBG_KWRAP_PATH);
				printk("   type : \n");
				printk("   [00] LX_PE_POST_CSC_BYPASS\n");
				printk("   [01] LX_PE_POST_CSC_Y709_EXPEND\n");
				printk("   [02] LX_PE_POST_CSC_Y709_LINEAR\n");
				printk("   [03] LX_PE_POST_CSC_Y601_EXPEND\n");
				printk("   [04] LX_PE_POST_CSC_Y601_LINEAR\n");
				printk("   [05] LX_PE_POST_CSC_2020_NCL_EX\n");
				printk("   [06] LX_PE_POST_CSC_2020_NCL_LI\n");
				printk("   [07] LX_PE_POST_CSC_2020_CL_EXP\n");
				printk("   [08] LX_PE_POST_CSC_2020_CL_LIN\n");
				printk("   [09] LX_PE_POST_CSC_YGBR_INVERS\n");
				printk("   else get\n");
				printk("\n");
				break;
			}
			printk("   wid:%d, type:%d\n",val[0],val[1]);
			if (val[1]<LX_PE_POST_CSC_NUM)
			{
				PE_PROC_CTRL_T ctrl_param;
				ctrl_param.wid = val[0];
				ctrl_param.data = (LX_PE_POST_CSC_TYPE)val[1];
				ret = KWRAP_PE_SetPostCscCtrl(&ctrl_param);
				if (ret!=RET_OK){
					printk("[%s,%d]KWRAP_PE_SetPostCscCtrl() error\n", __F__, __L__);
					break;
				}
			}
			else
			{
				LX_PE_CSC_POST_T param;
				UINT16 *x_coeff, *x_offst, *x_coef0, *x_coef1, *x_ofst0;
				param.win_id = val[0];
				ret = KWRAP_PE_GetPostCscParam((void *)&param);
				if (ret!=RET_OK){
					printk("[%s,%d]KWRAP_PE_GetPostCscParam() error\n", __F__, __L__);
					break;
				}
				printk("\n	>>> get post csc <<< \n");
				printk("	wid:%d, type:%d\n", param.win_id, param.type);
				x_coeff = param.matrix;
				x_offst = param.offset;
				x_coef0 = param.coeff0;
				x_coef1 = param.coeff1;
				x_ofst0 = param.offst0;
				printk(" ------------------------------------------------------------\n"\
					  " matrix 0,1,2, 0,3 = 0x%04x, 0x%04x, 0x%04x, 0x%04x, 0x%04x\n"\
					  " matrix 3,4,5, 1,4 = 0x%04x, 0x%04x, 0x%04x, 0x%04x, 0x%04x\n"\
					  " matrix 6,7,8, 2,5 = 0x%04x, 0x%04x, 0x%04x, 0x%04x, 0x%04x\n", \
						x_coeff[0], x_coeff[1], x_coeff[2], x_offst[0], x_offst[3], \
						x_coeff[3], x_coeff[4], x_coeff[5], x_offst[1], x_offst[4], \
						x_coeff[6], x_coeff[7], x_coeff[8], x_offst[2], x_offst[5]);
				printk(" ------------------------------------------------------------\n"\
					  " coeff0 0,1,2      = 0x%04x, 0x%04x, 0x%04x\n"\
					  " coeff0 3,4,5      = 0x%04x, 0x%04x, 0x%04x\n"\
					  " coeff0 6,7,8      = 0x%04x, 0x%04x, 0x%04x\n", \
						x_coef0[0], x_coef0[1], x_coef0[2], \
						x_coef0[3], x_coef0[4], x_coef0[5], \
						x_coef0[6], x_coef0[7], x_coef0[8]);
				printk(" ----------------------------------------------\n"\
					  " coeff1 0,1,2      = 0x%04x, 0x%04x, 0x%04x\n"\
					  " coeff1 3,4,5      = 0x%04x, 0x%04x, 0x%04x\n"\
					  " coeff1 6,7,8      = 0x%04x, 0x%04x, 0x%04x\n", \
						x_coef1[0], x_coef1[1], x_coef1[2], \
						x_coef1[3], x_coef1[4], x_coef1[5], \
						x_coef1[6], x_coef1[7], x_coef1[8]);
				printk(" ----------------------------------------------\n"\
					  " ofst0 0,3         = 0x%04x, 0x%04x\n"\
					  " ofst0 1,4         = 0x%04x, 0x%04x\n"\
					  " ofst0 2,5         = 0x%04x, 0x%04x\n", \
						x_ofst0[0], x_ofst0[3], x_ofst0[1], \
						x_ofst0[4], x_ofst0[2], x_ofst0[5]);
				printk(" ----------------------------------------------\n");
			}
		}break;
		case PE_PROC_DBG_KWRAP_FUNC_TONELUT:
		{
			sscanf(command," %x %x %x %x",(int *)&func_num,&val[0],&val[2],&val[3]);
			val[1] = 2;//fix version 2
			if (val[0]==PE_PROC_DBG_USAGE_NUM){
				printk(" TONELUT : echo %x [wid] [path] [lut] > %s\n",PE_PROC_DBG_KWRAP_FUNC_TONELUT,PE_PROC_DBG_KWRAP_PATH);
				printk("   path(0~6:sdr,dovi,h10,tec,s2h,hlg,ll, f:force)\n");
				printk("   lut(0~5:bypass,h10,h10,sdr,hlg,s2h, else:get)\n");
				printk("\n");
				break;
			}
			printk("   wid:%d, version:%d\n",val[0],val[1]);
			printk("   path(0~6:sdr,dovi,h10,tec,s2h,hlg,ll, f:force) : %x\n", val[2]);
			printk("   lut(0~5:bypass,h10,h10,sdr,hlg,s2h, else:get) : %x\n", val[3]);
			if (val[3]<0xff)
			{
				PE_PROC_CTRL_T ctrl_param;
				ctrl_param.wid = val[0];
				ctrl_param.data = val[1]<<8|val[2]<<4|val[3];
				ret = KWRAP_PE_SetHdrTonemapLutCtrl(&ctrl_param);
				if (ret!=RET_OK){
					printk("[%s,%d]KWRAP_PE_SetHdrTonemapLutCtrl() error\n", __F__, __L__);
					break;
				}
			}
			else
			{
				UINT32 i;
				LX_PE_HDR_TONEMAP_LUT_T param;
				param.win_id = val[0];
				param.oper = 0;
				param.size = PE_PROC_HDR_TLUT_MAX<<1;
				param.data=(UINT32 *)OS_Malloc(param.size*sizeof(UINT32));
				if (!param.data){
					printk("[%s,%d]param.data is null\n", __F__, __L__);
					break;
				}
				ret = KWRAP_PE_GetHdrTonemapLutParam((void *)&param);
				if (ret!=RET_OK){
					printk("[%s,%d]KWRAP_PE_GetHdrTonemapLutParam() error\n", __F__, __L__);
					if (param.data){OS_Free(param.data);}
					break;
				}
				printk("[wid:%d] lut size:%d\n", param.win_id, param.size);
				printk("\n   [ i]\n");
				for (i=0;i<param.size;i++)
				{
					printk("   [%03d] %08x\n", i, param.data[i]);
				}
				printk("\n");
				if (param.data){OS_Free(param.data);}
			}
		}break;
		default:
		{
			printk("invalid func numner passed from proc command\n");
		}break;
	}
	return;
}
#endif

void pe_proc_dbg_wrap_help(void)
{
	printk("----------------------------------------\n");
	printk("dbg_wrap_func (%s)\n", PE_PROC_DBG_WRAP_VER);
	printk("----------------------------------------\n");
	printk(" INIT   : echo %x [resume] > %s\n",PE_PROC_DBG_WRAP_FUNC_INIT,PE_PROC_DBG_WRAP_PATH);
	printk(" UNINIT : echo %x > %s\n",PE_PROC_DBG_WRAP_FUNC_UNINIT,PE_PROC_DBG_WRAP_PATH);
	printk("----------------------------------------\n");
	printk(" PICCTRL       : echo %x [wid] [c] [b] [s] [h] > %s\n",PE_PROC_DBG_WRAP_FUNC_PICCTRL,PE_PROC_DBG_WRAP_PATH);
	printk(" BLKLVL_EN(%d) : echo %x [en] > %s\n",vpq_hwrap_getblacklevelenable(),PE_PROC_DBG_WRAP_FUNC_BLKLVL_EN,PE_PROC_DBG_WRAP_PATH);
	printk(" BLKLVL        : echo %x [wid] [type] > %s\n",PE_PROC_DBG_WRAP_FUNC_BLKLVL,PE_PROC_DBG_WRAP_PATH);
	printk(" MUTEONOFF(%d) : echo %x [wid] [en] > %s\n",KWRAP_PE_IsMuteOn(0),PE_PROC_DBG_WRAP_FUNC_MUTEONOFF,PE_PROC_DBG_WRAP_PATH);
	printk(" BLKLVL2       : echo %x [wid] [type] > %s\n",PE_PROC_DBG_WRAP_FUNC_BLKLVL2,PE_PROC_DBG_WRAP_PATH);
	printk(" >> usage : echo [funcnum] %x > %s\n",PE_PROC_DBG_USAGE_NUM,PE_PROC_DBG_WRAP_PATH);
	printk("----------------------------------------\n");
	return;
}

void pe_proc_dbg_wrap_func(char *command)
{
	int ret = RET_OK;
	UINT32 val[5];
	PE_PROC_DBG_HWRAP_FUNCNUM func_num;
	sscanf(command," %x",(int *)&func_num);
	printk(" ** hwrap dbg func num : 0x%x, command : %s\n",func_num,command);
	switch(func_num)
	{
		case PE_PROC_DBG_WRAP_FUNC_INIT:
		{
			sscanf(command," %x %x",(int *)&func_num,&val[0]);
			printk("vpq_hwrap_initialize(%d)\n",val[0]);
			vpq_hwrap_initialize(val[0]);
		}break;
		case PE_PROC_DBG_WRAP_FUNC_UNINIT:
		{
			printk("vpq_hwrap_uninitialize\n");
			vpq_hwrap_uninitialize();
		}break;
		case PE_PROC_DBG_WRAP_FUNC_PICCTRL:
		{
			struct v4l2_ext_vpq_cmn_data param;
			vpq_hwrap_pic_ctrl_t ctrl_data;
			param.wid = 0;
			param.version = 0;
			param.length = sizeof(vpq_hwrap_pic_ctrl_t);
			param.p_data = (unsigned char *)&ctrl_data;
			sscanf(command," %x %x %d %d %d %d",(int *)&func_num,&val[0],&val[1],&val[2],&val[3],&val[4]);
			if (val[0]==PE_PROC_DBG_USAGE_NUM){
				printk(" PICCTRL : echo %x [wid] [c] [b] [s] [h] > %s\n",PE_PROC_DBG_WRAP_FUNC_PICCTRL,PE_PROC_DBG_WRAP_PATH);
				printk("   contrast(0~512~1023)\n");
				printk("   bright(0~512~1023)\n");
				printk("   saturation(0~128~255)\n");
				printk("   hue(0~128~255)\n");
				printk("   eg. echo %x 0 512 512 128 128 > %s\n",PE_PROC_DBG_WRAP_FUNC_PICCTRL,PE_PROC_DBG_WRAP_PATH);
				printk("   eg. echo %x 0 154 512 38 128 > %s\n",PE_PROC_DBG_WRAP_FUNC_PICCTRL,PE_PROC_DBG_WRAP_PATH);
				printk("   eg. echo %x 0 512 256 128 128 > %s\n",PE_PROC_DBG_WRAP_FUNC_PICCTRL,PE_PROC_DBG_WRAP_PATH);
				printk("   eg. echo %x 0 512 768 128 128 > %s\n",PE_PROC_DBG_WRAP_FUNC_PICCTRL,PE_PROC_DBG_WRAP_PATH);
				printk("   eg. echo %x 0 512 512 255 128 > %s\n",PE_PROC_DBG_WRAP_FUNC_PICCTRL,PE_PROC_DBG_WRAP_PATH);
				printk("   eg. echo %x 0 512 512 0 128 > %s\n",PE_PROC_DBG_WRAP_FUNC_PICCTRL,PE_PROC_DBG_WRAP_PATH);
				printk("   eg. echo %x 0 512 512 128 211 > %s\n",PE_PROC_DBG_WRAP_FUNC_PICCTRL,PE_PROC_DBG_WRAP_PATH);
				printk("   eg. echo %x 0 9999 > %s\n",PE_PROC_DBG_WRAP_FUNC_PICCTRL,PE_PROC_DBG_WRAP_PATH);
				printk("\n");
				break;
			}
			printk("   wid:%d\n",val[0]);
			printk("   set contrast(0~512~1023) : %d\n", val[1]);
			printk("   set bright(0~512~1023) : %d\n", val[2]);
			printk("   set saturation(0~128~255) : %d\n", val[3]);
			printk("   set hue(0~128~255) : %d\n", val[4]);
			param.wid = val[0];
			if (val[1]<1024 && val[2]<1024 && val[3]<256 && val[4]<256)
			{
				ctrl_data.contrast = (int)val[1];
				ctrl_data.brightness = (int)val[2];
				ctrl_data.saturation = (int)val[3];
				ctrl_data.hue = (int)val[4];
				ret = vpq_hwrap_setpicturectrl(&param);
				if (ret!=RET_OK){
					printk("[%s,%d]vpq_hwrap_setpicturectrl() error\n", __F__, __L__);
					break;
				}
			}
			else
			{
				ret = vpq_hwrap_getpicturectrl(&param);
				if (ret!=RET_OK){
					printk("[%s,%d]vpq_hwrap_getpicturectrl() error\n", __F__, __L__);
					break;
				}
				printk("   wid:%d\n",val[0]);
				printk("   get contrast(0~512~1023) : %d\n", ctrl_data.contrast);
				printk("   get bright(0~512~1023) : %d\n", ctrl_data.brightness);
				printk("   get saturation(0~128~255) : %d\n", ctrl_data.saturation);
				printk("   get hue(0~128~255) : %d\n", ctrl_data.hue);
			}
		}break;
		case PE_PROC_DBG_WRAP_FUNC_BLKLVL_EN:
		{
			sscanf(command," %x %x",(int *)&func_num,&val[0]);
			vpq_hwrap_setblacklevelenable((int)val[0]);
		}break;
		case PE_PROC_DBG_WRAP_FUNC_BLKLVL:
		{
			struct v4l2_ext_vpq_cmn_data param;
			const unsigned short *p_mtrx, *p_ofst;
			vpq_hwrap_blacklevel_t ctrl_data;
			param.wid = 0;
			param.version = 0;
			param.length = sizeof(vpq_hwrap_blacklevel_t);
			param.p_data = (unsigned char *)&ctrl_data;
			sscanf(command," %x %x %d",(int *)&func_num,&val[0],&val[1]);
			if (val[0]==PE_PROC_DBG_USAGE_NUM){
				printk(" BLKLVL : echo %x [wid] [type] > %s\n",PE_PROC_DBG_WRAP_FUNC_BLKLVL,PE_PROC_DBG_WRAP_PATH);
				printk("   [00] LOW  ATV\n");
				printk("   [01] HIGH ATV\n");
				printk("   [02] LOW  HDMI_TV\n");
				printk("   [03] HIGH HDMI_TV\n");
				printk("   [04] LOW  HDMI_PC\n");
				printk("   [05] HIGH HDMI_PC\n");
				printk("   [06] LOW  MOVIE\n");
				printk("   [07] HIGH MOVIE\n");
				printk("   [99] exit\n");
				printk("   eg. echo %x 0 0 > %s\n",PE_PROC_DBG_WRAP_FUNC_BLKLVL,PE_PROC_DBG_WRAP_PATH);
				printk("   eg. echo %x 0 1 > %s\n",PE_PROC_DBG_WRAP_FUNC_BLKLVL,PE_PROC_DBG_WRAP_PATH);
				printk("   eg. echo %x 0 2 > %s\n",PE_PROC_DBG_WRAP_FUNC_BLKLVL,PE_PROC_DBG_WRAP_PATH);
				printk("   eg. echo %x 0 3 > %s\n",PE_PROC_DBG_WRAP_FUNC_BLKLVL,PE_PROC_DBG_WRAP_PATH);
				printk("   eg. echo %x 0 4 > %s\n",PE_PROC_DBG_WRAP_FUNC_BLKLVL,PE_PROC_DBG_WRAP_PATH);
				printk("   eg. echo %x 0 5 > %s\n",PE_PROC_DBG_WRAP_FUNC_BLKLVL,PE_PROC_DBG_WRAP_PATH);
				printk("   eg. echo %x 0 6 > %s\n",PE_PROC_DBG_WRAP_FUNC_BLKLVL,PE_PROC_DBG_WRAP_PATH);
				printk("   eg. echo %x 0 7 > %s\n",PE_PROC_DBG_WRAP_FUNC_BLKLVL,PE_PROC_DBG_WRAP_PATH);
				printk("   eg. echo %x 0 99 > %s\n",PE_PROC_DBG_WRAP_FUNC_BLKLVL,PE_PROC_DBG_WRAP_PATH);
				printk("\n");
				break;
			}
			printk("   wid:%d\n",val[0]);
			printk("   set type : %d\n", val[1]);
			param.wid = val[0];
			if (val[1]>10) {printk(" exit.\n");break;}
			if (val[1]==0) {
				ctrl_data.blacklevel = 0;
				ctrl_data.inputinfo = VPQ_HWRAP_INPUT_ATV;
				val[4] = PE_PROC_INPUT_CSC_BYPASS;
			}
			else if (val[1]==1) {
				ctrl_data.blacklevel = 1;
				ctrl_data.inputinfo = VPQ_HWRAP_INPUT_ATV;
				val[4] = PE_PROC_INPUT_CSC_EXPEND_CVD;
			}
			else if (val[1]==2) {
				ctrl_data.blacklevel = 0;
				ctrl_data.inputinfo = VPQ_HWRAP_INPUT_HDMI_TV;
				val[4] = PE_PROC_INPUT_CSC_BYPASS;
			}
			else if (val[1]==3) {
				ctrl_data.blacklevel = 1;
				ctrl_data.inputinfo = VPQ_HWRAP_INPUT_HDMI_TV;
				val[4] = PE_PROC_INPUT_CSC_LIMIT;
			}
			else if (val[1]==4) {
				ctrl_data.blacklevel = 0;
				ctrl_data.inputinfo = VPQ_HWRAP_INPUT_HDMI_PC;
				val[4] = PE_PROC_INPUT_CSC_RGB_Y709_LINEAR;
			}
			else if (val[1]==5) {
				ctrl_data.blacklevel = 1;
				ctrl_data.inputinfo = VPQ_HWRAP_INPUT_HDMI_PC;
				val[4] = PE_PROC_INPUT_CSC_RGB_Y709_LIMIT;
			}
			else if (val[1]==6) {
				ctrl_data.blacklevel = 0;
				ctrl_data.inputinfo = VPQ_HWRAP_INPUT_MEDIA_MOVIE;
				val[4] = PE_PROC_INPUT_CSC_BYPASS;
			}
			else {
				ctrl_data.blacklevel = 1;
				ctrl_data.inputinfo = VPQ_HWRAP_INPUT_MEDIA_MOVIE;
				val[4] = PE_PROC_INPUT_CSC_BYPASS;
			}
			switch (val[4])
			{
				case PE_PROC_INPUT_CSC_BYPASS:
					p_mtrx=g_pe_proc_dbg_input_mtrx_bypass;
					p_ofst=g_pe_proc_dbg_input_ofst_bypass;
					break;
				case PE_PROC_INPUT_CSC_LIMIT:
					p_mtrx=g_pe_proc_dbg_input_mtrx_limit;
					p_ofst=g_pe_proc_dbg_input_ofst_limit;
					break;
				case PE_PROC_INPUT_CSC_EXPEND:
					p_mtrx=g_pe_proc_dbg_input_mtrx_expend;
					p_ofst=g_pe_proc_dbg_input_ofst_expend;
					break;
				case PE_PROC_INPUT_CSC_EXPEND_CVD:
					p_mtrx=g_pe_proc_dbg_input_mtrx_expend_cvd;
					p_ofst=g_pe_proc_dbg_input_ofst_expend_cvd;
					break;
				case PE_PROC_INPUT_CSC_RGB_Y709_LINEAR:
					p_mtrx=g_pe_proc_dbg_input_rgb_y709_linear;
					p_ofst=g_pe_proc_dbg_input_ofst_rgb_y_linear;
					break;
				case PE_PROC_INPUT_CSC_RGB_Y709_LIMIT:
					p_mtrx=g_pe_proc_dbg_input_rgb_y709_limit;
					p_ofst=g_pe_proc_dbg_input_ofst_rgb_y_limit;
					break;
				case PE_PROC_INPUT_CSC_RGB_Y601_LINEAR:
					p_mtrx=g_pe_proc_dbg_input_rgb_y601_linear;
					p_ofst=g_pe_proc_dbg_input_ofst_rgb_y_linear;
					break;
				case PE_PROC_INPUT_CSC_RGB_Y601_LIMIT:
					p_mtrx=g_pe_proc_dbg_input_rgb_y601_limit;
					p_ofst=g_pe_proc_dbg_input_ofst_rgb_y_limit;
					break;
				case PE_PROC_INPUT_CSC_RGB_Y601_SECAM:
					p_mtrx=g_pe_proc_dbg_input_rgb_y601_secam;
					p_ofst=g_pe_proc_dbg_input_ofst_rgb_y_secam;
					break;
				default:
					p_mtrx=g_pe_proc_dbg_input_mtrx_bypass;
					p_ofst=g_pe_proc_dbg_input_ofst_bypass;
					break;
			}
			ctrl_data.data.cs00 = p_mtrx[0];
			ctrl_data.data.cs01 = p_mtrx[1];
			ctrl_data.data.cs02 = p_mtrx[2];
			ctrl_data.data.cs10 = p_mtrx[3];
			ctrl_data.data.cs11 = p_mtrx[4];
			ctrl_data.data.cs12 = p_mtrx[5];
			ctrl_data.data.cs20 = p_mtrx[6];
			ctrl_data.data.cs21 = p_mtrx[7];
			ctrl_data.data.cs22 = p_mtrx[8];
			ctrl_data.data.cs03 = p_ofst[0];
			ctrl_data.data.cs13 = p_ofst[1];
			ctrl_data.data.cs23 = p_ofst[2];
			ctrl_data.data.cs04 = p_ofst[3];
			ctrl_data.data.cs14 = p_ofst[4];
			ctrl_data.data.cs24 = p_ofst[5];
			printk("[pe_proc][%d] bl:%d,inf:%d\n",val[0],\
				ctrl_data.blacklevel,ctrl_data.inputinfo);
			printk("%04x,%04x,%04x, %04x,%04x\n",ctrl_data.data.cs00,ctrl_data.data.cs01,\
				ctrl_data.data.cs02,ctrl_data.data.cs03,ctrl_data.data.cs04);
			printk("%04x,%04x,%04x, %04x,%04x\n",ctrl_data.data.cs10,ctrl_data.data.cs11,\
				ctrl_data.data.cs12,ctrl_data.data.cs13,ctrl_data.data.cs14);
			printk("%04x,%04x,%04x, %04x,%04x\n",ctrl_data.data.cs20,ctrl_data.data.cs21,\
				ctrl_data.data.cs22,ctrl_data.data.cs23,ctrl_data.data.cs24);
			ret = vpq_hwrap_setblacklevel(&param);
			if (ret!=RET_OK){
				printk("[%s,%d]vpq_hwrap_setblacklevel() error\n", __F__, __L__);
				break;
			}
		}break;
		case PE_PROC_DBG_WRAP_FUNC_BLKLVL2:
		{
			struct v4l2_ext_vpq_cmn_data param;
			struct v4l2_ext_vpq_black_level_info ctrl_data;
			param.wid = 0;
			param.version = 0;
			param.length = sizeof(struct v4l2_ext_vpq_black_level_info);
			param.p_data = (unsigned char *)&ctrl_data;
			sscanf(command," %x %x %d",(int *)&func_num,&val[0],&val[1]);
			if (val[0]==PE_PROC_DBG_USAGE_NUM){
				printk(" BLKLVL2 : echo 6 [wid] [type]\n");
				printk("   [w0] LOW  ATV     : echo 6 0 0 > /proc/lg/pe/dbg_wrap_func\n");
				printk("   [w0] HIGH ATV     : echo 6 0 1 > /proc/lg/pe/dbg_wrap_func\n");
				printk("   [w0] LOW  HDMI_TV : echo 6 0 2 > /proc/lg/pe/dbg_wrap_func\n");
				printk("   [w0] HIGH HDMI_TV : echo 6 0 3 > /proc/lg/pe/dbg_wrap_func\n");
				printk("   [w0] LOW  HDMI_PC : echo 6 0 4 > /proc/lg/pe/dbg_wrap_func\n");
				printk("   [w0] HIGH HDMI_PC : echo 6 0 5 > /proc/lg/pe/dbg_wrap_func\n");
				printk("   [w0] LOW  MOVIE   : echo 6 0 6 > /proc/lg/pe/dbg_wrap_func\n");
				printk("   [w0] HIGH MOVIE   : echo 6 0 7 > /proc/lg/pe/dbg_wrap_func\n");
				printk("   [w0] LOW  PHOTO   : echo 6 0 8 > /proc/lg/pe/dbg_wrap_func\n");
				printk("   [w0] HIGH PHOTO   : echo 6 0 9 > /proc/lg/pe/dbg_wrap_func\n");
				printk("   [w1] LOW  ATV     : echo 6 1 0 > /proc/lg/pe/dbg_wrap_func\n");
				printk("   [w1] HIGH ATV     : echo 6 1 1 > /proc/lg/pe/dbg_wrap_func\n");
				printk("   [w1] LOW  HDMI_TV : echo 6 1 2 > /proc/lg/pe/dbg_wrap_func\n");
				printk("   [w1] HIGH HDMI_TV : echo 6 1 3 > /proc/lg/pe/dbg_wrap_func\n");
				printk("   [w1] LOW  HDMI_PC : echo 6 1 4 > /proc/lg/pe/dbg_wrap_func\n");
				printk("   [w1] HIGH HDMI_PC : echo 6 1 5 > /proc/lg/pe/dbg_wrap_func\n");
				printk("   [w1] LOW  MOVIE   : echo 6 1 6 > /proc/lg/pe/dbg_wrap_func\n");
				printk("   [w1] HIGH MOVIE   : echo 6 1 7 > /proc/lg/pe/dbg_wrap_func\n");
				printk("   [w1] LOW  PHOTO   : echo 6 1 8 > /proc/lg/pe/dbg_wrap_func\n");
				printk("   [w1] HIGH PHOTO   : echo 6 1 9 > /proc/lg/pe/dbg_wrap_func\n");
				printk("\n");
				break;
			}
			param.wid = val[0];
			ctrl_data.color_space = 0;
			if (val[1]==0) {
				ctrl_data.ui_value = 0;
				ctrl_data.curr_input = VPQ_HWRAP_INPUT_ATV;
				ctrl_data.black_level_type = V4L2_EXT_VPQ_BLACKLEVEL_Y709_BYPASS;
			}
			else if (val[1]==1) {
				ctrl_data.ui_value = 1;
				ctrl_data.curr_input = VPQ_HWRAP_INPUT_ATV;
				ctrl_data.black_level_type = V4L2_EXT_VPQ_BLACKLEVEL_AV_RF_EXTENSION;
			}
			else if (val[1]==2) {
				ctrl_data.ui_value = 0;
				ctrl_data.curr_input = VPQ_HWRAP_INPUT_HDMI_TV;
				ctrl_data.black_level_type = V4L2_EXT_VPQ_BLACKLEVEL_Y709_BYPASS;
				val[4] = PE_PROC_INPUT_CSC_BYPASS;
			}
			else if (val[1]==3) {
				ctrl_data.ui_value = 1;
				ctrl_data.curr_input = VPQ_HWRAP_INPUT_HDMI_TV;
				ctrl_data.black_level_type = V4L2_EXT_VPQ_BLACKLEVEL_Y709_LINEAR_LIMIT_HIGH;
			}
			else if (val[1]==4) {
				ctrl_data.ui_value = 0;
				ctrl_data.curr_input = VPQ_HWRAP_INPUT_HDMI_PC;
				ctrl_data.black_level_type = V4L2_EXT_VPQ_BLACKLEVEL_RGB_Y709_LINEAR_LOW;
			}
			else if (val[1]==5) {
				ctrl_data.ui_value = 1;
				ctrl_data.curr_input = VPQ_HWRAP_INPUT_HDMI_PC;
				ctrl_data.black_level_type = V4L2_EXT_VPQ_BLACKLEVEL_RGB_Y709_LIMIT_HIGH;
			}
			else if (val[1]==6) {
				ctrl_data.ui_value = 0;
				ctrl_data.curr_input = VPQ_HWRAP_INPUT_MEDIA_MOVIE;
				ctrl_data.black_level_type = V4L2_EXT_VPQ_BLACKLEVEL_Y709_BYPASS;
			}
			else if (val[1]==7) {
				ctrl_data.ui_value = 1;
				ctrl_data.curr_input = VPQ_HWRAP_INPUT_MEDIA_MOVIE;
				ctrl_data.black_level_type = V4L2_EXT_VPQ_BLACKLEVEL_Y709_BYPASS;
			}
			else if (val[1]==8) {
				ctrl_data.ui_value = 0;
				ctrl_data.curr_input = VPQ_HWRAP_INPUT_MEDIA_PHOTO;
				ctrl_data.black_level_type = V4L2_EXT_VPQ_BLACKLEVEL_Y709_BYPASS;
			}
			else if (val[1]==9) {
				ctrl_data.ui_value = 1;
				ctrl_data.curr_input = VPQ_HWRAP_INPUT_MEDIA_PHOTO;
				ctrl_data.black_level_type = V4L2_EXT_VPQ_BLACKLEVEL_Y709_BYPASS;
			}
			else {
				printk(" exit\n");
				break;
			}
			printk("[pe_proc][%d] ui:%d,input:%d,csc:%d,black_level_type:%d\n",val[0],\
				ctrl_data.ui_value,ctrl_data.curr_input,ctrl_data.color_space,ctrl_data.black_level_type);
			ret = vpq_hwrap_setblacklevel2(&param);
			if (ret!=RET_OK){
				printk("[%s,%d]vpq_hwrap_setblacklevel2() error\n", __F__, __L__);
				break;
			}
		}break;
		case PE_PROC_DBG_WRAP_FUNC_MUTEONOFF:
		{
			sscanf(command," %x %x %d",(int *)&func_num,&val[0],&val[1]);
			if (val[0]==PE_PROC_DBG_USAGE_NUM){
				printk(" MUTEONOFF : echo %x [wid] [en] > %s\n",PE_PROC_DBG_WRAP_FUNC_MUTEONOFF,PE_PROC_DBG_WRAP_PATH);
				printk("   mute : %d, %d, %d, %d\n",KWRAP_PE_IsMuteOn(0),KWRAP_PE_IsMuteOn(1),KWRAP_PE_IsMuteOn(2),KWRAP_PE_IsMuteOn(3));
				printk("   wid(0~3)\n");
				printk("   en(0:off,1:black,2:blue,3:gray\n");
				printk("   eg. echo %x 0 0 > %s\n",PE_PROC_DBG_WRAP_FUNC_MUTEONOFF,PE_PROC_DBG_WRAP_PATH);
				printk("   eg. echo %x 0 1 > %s\n",PE_PROC_DBG_WRAP_FUNC_MUTEONOFF,PE_PROC_DBG_WRAP_PATH);
				printk("\n");
				break;
			}
			KWRAP_PE_SetMuteInfo(val[0], val[1]);
		}break;
		default:
		{
			printk("invalid func numner passed from proc command\n");
		}break;
	}
	return;
}

void pe_proc_dbg_kdrv_help(void)
{
	printk("----------------------------------------\n");
	printk("dbg_kdrv_func (%s)\n", PE_PROC_DBG_KDRV_VER);
	printk("----------------------------------------\n");
	printk("      >> usage : echo [funcnum] %x > %s\n",PE_PROC_DBG_USAGE_NUM,PE_PROC_DBG_KDRV_PATH);
	printk("0x%x. MSG           : echo %x [mod] [en] > %s\n", PE_PROC_DBG_KDRV_FUNC_MSG,PE_PROC_DBG_KDRV_FUNC_MSG,PE_PROC_DBG_KDRV_PATH);
	printk("      mod : ALL_OFF(0), ALL_ON(1), DBG(2), CMN(3), CSC(4), CMG(5), NRD(6), DNT(7), SHP(8), CCM(9), DCM(10), WIN(11), ETC(12), HST(13), HDR(14)\n");
	printk("      en  : 0, 1\n");
	printk("0x%x. LOGM          : echo %x [lvl] [en] > %s\n", PE_PROC_DBG_KDRV_FUNC_LOGM, PE_PROC_DBG_KDRV_FUNC_LOGM,PE_PROC_DBG_KDRV_PATH);
	printk("      *g_pe_debug_fd* : %d\n", g_pe_debug_fd);
	printk("      lvl : LOGMLEVEL(0~31):ERR(0),NOTI(2),INFOR(3),DEBUG(4),TRACE(5),VPQCMN(6),VPQPE(7),VPQBE(8),\n");
	printk("                           :NRD(11),SHP(12),CMG(13),DCM(14),DCELUT(15),OBCLUT(16),CMN(17),DTM(18),OBC(19),DSE(20)\n");
	printk("0x%x  Task Operation: echo %x 0 0 > %s\n", PE_PROC_DBG_KDRV_FUNC_TASK_OPERATION,PE_PROC_DBG_KDRV_FUNC_TASK_OPERATION,PE_PROC_DBG_KDRV_PATH);
	printk("0x%x  GetPicDisplayInfo    : echo %x [win] > %s\n", PE_PROC_DBG_KDRV_FUNC_GET_PIC_DISP_INFO,PE_PROC_DBG_KDRV_FUNC_GET_PIC_DISP_INFO,PE_PROC_DBG_KDRV_PATH);
	printk("----------------------------------------\n");
	printk("0x%x   >>> get default svn release: %s <<<\n",PE_PROC_DBG_KDRV_FUNC_PRINT_DEFAULT_ITEM, PE_PROC_DBG_DEFAULT_VER);
	printk("   ----------------------------\n");
	printk("      1.DNT default tables : echo %x 1 > %s\n",PE_PROC_DBG_KDRV_FUNC_PRINT_DEFAULT_ITEM, PE_PROC_DBG_KDRV_PATH);
	printk("      2.NRD default tables : echo %x 2 > %s\n",PE_PROC_DBG_KDRV_FUNC_PRINT_DEFAULT_ITEM, PE_PROC_DBG_KDRV_PATH);
	printk("      3.SHP default tables : echo %x 3 > %s\n",PE_PROC_DBG_KDRV_FUNC_PRINT_DEFAULT_ITEM, PE_PROC_DBG_KDRV_PATH);
	printk("   ----------------------------\n");
	printk("0x%x. DDR          info : echo %x > %s\n", PE_PROC_DBG_KDRV_FUNC_PRINT_DDR_DB,PE_PROC_DBG_KDRV_FUNC_PRINT_DDR_DB,PE_PROC_DBG_KDRV_PATH);
	printk("0x%x. LGSR DDR     info : echo %x > %s\n", PE_PROC_DBG_KDRV_FUNC_PRINT_LGSR_DDR_DB,PE_PROC_DBG_KDRV_FUNC_PRINT_LGSR_DDR_DB,PE_PROC_DBG_KDRV_PATH);
	printk("0x%x. F20 DDR      info : echo %x > %s\n", PE_PROC_DBG_KDRV_FUNC_PRINT_F20_DDR_DB,PE_PROC_DBG_KDRV_FUNC_PRINT_F20_DDR_DB,PE_PROC_DBG_KDRV_PATH);
	printk("0x%x. F20 LGSR DDR info : echo %x > %s\n", PE_PROC_DBG_KDRV_FUNC_PRINT_F20_LGSR_DDR_DB,PE_PROC_DBG_KDRV_FUNC_PRINT_F20_LGSR_DDR_DB,PE_PROC_DBG_KDRV_PATH);
	printk("   ----------------------------\n");
	printk("0x%x. show&set block func  : echo %x 0 > %s\n", PE_PROC_DBG_KDRV_FUNC_BLOCK_PE_FUNCTION,PE_PROC_DBG_KDRV_FUNC_BLOCK_PE_FUNCTION,PE_PROC_DBG_KDRV_PATH);
	printk("----------------------------------------\n");
	printk("0x%x. toggle platform DB  shp (%d) : echo %x 0 > %s\n", \
				PE_PROC_DBG_KDRV_FUNC_TOGGLE_EASY_DB,vpq_hwrap_getshpdbenalbe(),PE_PROC_DBG_KDRV_FUNC_TOGGLE_EASY_DB,PE_PROC_DBG_KDRV_PATH);
	printk("0x%x. toggle platform DB  tnr (%d) : echo %x 1 > %s\n", \
				PE_PROC_DBG_KDRV_FUNC_TOGGLE_EASY_DB,vpq_hwrap_gettnrdbenalbe(),PE_PROC_DBG_KDRV_FUNC_TOGGLE_EASY_DB,PE_PROC_DBG_KDRV_PATH);
	printk("0x%x. toggle platform DB  dnr (%d) : echo %x 2 > %s\n", \
				PE_PROC_DBG_KDRV_FUNC_TOGGLE_EASY_DB,vpq_hwrap_getdnrdbenalbe(),PE_PROC_DBG_KDRV_FUNC_TOGGLE_EASY_DB,PE_PROC_DBG_KDRV_PATH);
	printk("0x%x. toggle platform DB  dct (%d) : echo %x 3 > %s\n", \
				PE_PROC_DBG_KDRV_FUNC_TOGGLE_EASY_DB,vpq_hwrap_getdctdbenalbe(),PE_PROC_DBG_KDRV_FUNC_TOGGLE_EASY_DB,PE_PROC_DBG_KDRV_PATH);
	printk("0x%x. set ALL DB  enable           : echo %x 4 > %s\n", \
				PE_PROC_DBG_KDRV_FUNC_TOGGLE_EASY_DB,PE_PROC_DBG_KDRV_FUNC_TOGGLE_EASY_DB,PE_PROC_DBG_KDRV_PATH);
	printk("0x%x. set ALL DB  disable          : echo %x 5 > %s\n", \
				PE_PROC_DBG_KDRV_FUNC_TOGGLE_EASY_DB,PE_PROC_DBG_KDRV_FUNC_TOGGLE_EASY_DB,PE_PROC_DBG_KDRV_PATH);
	printk("0x%x. Print shp data    : echo %x > %s\n", PE_PROC_DBG_KDRV_FUNC_PRINT_SHP,PE_PROC_DBG_KDRV_FUNC_PRINT_SHP,PE_PROC_DBG_KDRV_PATH);
	printk("0x%x. Print shp ddr data: echo %x > %s\n", PE_PROC_DBG_KDRV_FUNC_PRINT_SHP_SQM,PE_PROC_DBG_KDRV_FUNC_PRINT_SHP_SQM,PE_PROC_DBG_KDRV_PATH);
	printk("0x%x. Print nr ddr data : echo %x > %s\n", PE_PROC_DBG_KDRV_FUNC_PRINT_NR_SQM,PE_PROC_DBG_KDRV_FUNC_PRINT_NR_SQM,PE_PROC_DBG_KDRV_PATH);
	printk("----------------------------------------\n");
	printk("0x%x. LGSR status       : echo %x > %s\n", PE_PROC_DBG_KDRV_FUNC_PRINT_LGSR_STATUS,PE_PROC_DBG_KDRV_FUNC_PRINT_LGSR_STATUS,PE_PROC_DBG_KDRV_PATH);
	printk("----------------------------------------\n");
	printk("0x%x. LLLUT       : echo %x [val] > %s\n", PE_PROC_DBG_KDRV_FUNC_LLLUT,PE_PROC_DBG_KDRV_FUNC_LLLUT,PE_PROC_DBG_KDRV_PATH);
	printk("----------------------------------------\n");
	printk("0x%x. show&set lgsr func   : echo %x [val] > %s\n", PE_PROC_DBG_KDRV_FUNC_BLOCK_LGSR,PE_PROC_DBG_KDRV_FUNC_BLOCK_LGSR,PE_PROC_DBG_KDRV_PATH);
	printk("----------------------------------------\n");
	printk("0x%x. PE_INF_HW_O20_GINFO__KDRV_INFO   : echo %x [win] > %s\n", PE_PROC_DBG_KDRV_FUNC_GET_PIC_GENE_INFO,PE_PROC_DBG_KDRV_FUNC_GET_PIC_GENE_INFO,PE_PROC_DBG_KDRV_PATH);
	printk("----------------------------------------\n");
	printk("0x%x. print f20 DB      : echo %x  > %s\n", PE_PROC_DBG_KDRV_FUNC_GET_F20_TBL_SHP,PE_PROC_DBG_KDRV_FUNC_GET_F20_TBL_SHP,PE_PROC_DBG_KDRV_PATH);
	printk("----------------------------------------\n");
	printk("0x%x. set declut accel mode: echo %x  > %s\n", PE_PROC_DBG_KDRV_FUNC_SET_DCE_LUT_ACCEL,PE_PROC_DBG_KDRV_FUNC_SET_DCE_LUT_ACCEL,PE_PROC_DBG_KDRV_PATH);
	printk("----------------------------------------\n");
	printk("0x%x. set dc DB         : echo %x [setNum] [dny] [apl] [gain] [table] > %s\n", PE_PROC_DBG_KDRV_FUNC_SET_DCE_DB,PE_PROC_DBG_KDRV_FUNC_SET_DCE_DB,PE_PROC_DBG_KDRV_PATH);
	printk("0x%x. get dc DB         : echo %x [0:dyn,1:apl,2:gain,3:table] [setNum] > %s\n", PE_PROC_DBG_KDRV_FUNC_GET_DCE_DB,PE_PROC_DBG_KDRV_FUNC_GET_DCE_DB,PE_PROC_DBG_KDRV_PATH);
	printk("0x%x. get dc DB addr    : echo %x  > %s\n", PE_PROC_DBG_KDRV_FUNC_GET_DCE_DB_INFO,PE_PROC_DBG_KDRV_FUNC_GET_DCE_DB_INFO,PE_PROC_DBG_KDRV_PATH);
	printk("----------------------------------------\n");
	printk("0x%x. compare LGSR DB   : echo %x  > %s\n", PE_PROC_DBG_KDRV_FUNC_CMP_LGSR_DB,PE_PROC_DBG_KDRV_FUNC_CMP_LGSR_DB,PE_PROC_DBG_KDRV_PATH);

	printk("\n");
	return;
}

void pe_proc_dbg_kdrv_func(char *command)
{
	UINT32 val[5], i;
	PE_PROC_DBG_KDRV_FUNCNUM func_num;
	int ret = RET_OK;
	sscanf(command," %x",(int *)&func_num);
	printk(" ** kdrv dbg func num : 0x%x, command : %s\n",func_num,command);
	switch(func_num)
	{
		case PE_PROC_DBG_KDRV_FUNC_MSG:
		{
			static UINT32 uPrev = 0;
			LX_PE_DBG_SETTINGS_T stDbgParam;
			int (*pFnSetDebug[PE_ITEM_PKTMODL(NUM)])(LX_PE_DBG_SETTINGS_T *) = {
				NULL,
				NULL,
				KWRAP_PE_SetDebugSettings,
				PE_CMN_SetDebugSettings,
				PE_CSC_SetDebugSettings,
				PE_CMG_SetDebugSettings,
				PE_NRD_SetDebugSettings,
				PE_DNT_SetDebugSettings,
				PE_SHP_SetDebugSettings,
				PE_CCM_SetDebugSettings,
				PE_DCM_SetDebugSettings,
				PE_WIN_SetDebugSettings,
				PE_ETC_SetDebugSettings,
				PE_HST_SetDebugSettings,
				PE_HDR_SetDebugSettings
			};

			sscanf(command," %x %d %d", (int *)&func_num, &val[0], &val[1]);

			if (val[0] >= PE_ITEM_PKTMODL(NUM))
			{
				printk("[%s,%d] out of range.\n", __F__, __L__);
				break;
			}

			memset(&stDbgParam, 0, sizeof(stDbgParam));
			stDbgParam.type = LX_PE_DBG_LV;
			stDbgParam.print_lvl = uPrev;
			for (i = PE_ITEM_PKTMODL(DBG); i < PE_ITEM_PKTMODL(NUM); i++)
			{
				if (val[0] == 0)
					stDbgParam.print_lvl &= ~(0x1 << i);
				else if (val[0] == 1)
					stDbgParam.print_lvl |= (0x1 << i);
				else if (val[0] == i)
				{
					if (val[1])
						stDbgParam.print_lvl |= (0x1 << val[0]);
					else
						stDbgParam.print_lvl &= ~(0x1 << val[0]);
				}
				if (pFnSetDebug[i] && (pFnSetDebug[i](&stDbgParam) != RET_OK))
				{
					printk("[%s,%d] pFnSetDebug[%d]() error\n", __F__, __L__, i);
					break;
				}
			}
			uPrev = stDbgParam.print_lvl;
		} break;
		case PE_PROC_DBG_KDRV_FUNC_LOGM:
		{
			sscanf(command," %x %d %d", (int *)&func_num, &val[0], &val[1]);

			if (val[0]<=LX_LOGM_LEVEL_MAX)
			{
				if (!val[1])	OS_DEBUG_DisableModuleByIndex(g_pe_debug_fd, val[0]);
				else			OS_DEBUG_EnableModuleByIndex(g_pe_debug_fd, val[0], DBG_COLOR_NONE );
			}
		} break;
		case PE_PROC_DBG_KDRV_FUNC_TASK_OPERATION:
		{
			UINT32 tbl_data[3];
			LX_PE_ETC_TBL_T tbl;
			tbl.func_num = 0;
			tbl.oper = 0;
			tbl.size = 3;
			tbl.data = tbl_data;
			sscanf(command," %x %d %d", (int *)&func_num, &val[0], &val[1]);
			PE_ETC_GetMiscTbl(&tbl);
			if (val[0] == 1)
			{
				tbl_data[0] = val[1];
				PE_ETC_SetMiscTbl(&tbl);
			}
			else if (val[0] == 2)
			{
				tbl_data[1] = val[1];
				PE_ETC_SetMiscTbl(&tbl);
			}
			else if (val[0] == 3)
			{
				tbl_data[2] = val[1];
				PE_ETC_SetMiscTbl(&tbl);
			}
			else
			{
				printk("usage :\n");
				printk("pause_task : echo %x 1 [value] > %s\n",PE_PROC_DBG_KDRV_FUNC_TASK_OPERATION,PE_PROC_DBG_KDRV_PATH);
				printk("timeout    : echo %x 2 [value] > %s\n",PE_PROC_DBG_KDRV_FUNC_TASK_OPERATION,PE_PROC_DBG_KDRV_PATH);
				printk("mode       : echo %x 3 [value] > %s\n",PE_PROC_DBG_KDRV_FUNC_TASK_OPERATION,PE_PROC_DBG_KDRV_PATH);
			}
			printk(" -----------------------------------------------------\n");
			printk("     [pause_task] : 0:run,1~6:stop_tsk,hdlr,owr,alg,win,7:tsk\n");
			printk(" 01. [pause_task]                : %d\n", tbl_data[0]);
			printk(" 02. [timeout](msec)             : %d\n", tbl_data[1]);
			printk(" 03. [mode](0~:off,on,time,cnt)  : %d\n", tbl_data[2]);
			printk(" -----------------------------------------------------\n");
		} break;
		case PE_PROC_DBG_KDRV_FUNC_PRINT_DEFAULT_ITEM :
		{
			sscanf(command," %x %d", (int *)&func_num, &val[0]);

			if (val[0]==0x1)			val[1] = 6;		// depend on chip rev.
			else if (val[0]==0x2)		val[1] = 7;		// depend on chip rev.
			else if (val[0]==0x3)		val[1] = 8;		// depend on chip rev.
			else						val[0] = 0xff;
			if (val[0]!=0xff)
			{
				val[2] = 0;
				/* display menu */
				printk("   ----------------------------\n");
				pe_proc_dbg_printmisctable(val[1], &val[2], (int)sizeof(UINT32), NULL);
				printk("   ----------------------------\n");
				printk("DNT tables: echo %x 1 [item num] > %s\n",PE_PROC_DBG_KDRV_FUNC_PRINT_DEFAULT, PE_PROC_DBG_KDRV_PATH);
				printk("NRD tables: echo %x 2 [item num] > %s\n",PE_PROC_DBG_KDRV_FUNC_PRINT_DEFAULT, PE_PROC_DBG_KDRV_PATH);
				printk("SHP tables: echo %x 3 [item num] > %s\n",PE_PROC_DBG_KDRV_FUNC_PRINT_DEFAULT, PE_PROC_DBG_KDRV_PATH);
				printk("   ----------------------------\n");
				printk("\n");
			}
		} break;
		case PE_PROC_DBG_KDRV_FUNC_PRINT_DEFAULT :
		{
			sscanf(command," %x %d %x", (int *)&func_num, &val[0], &val[2]);

			if (val[0]==0x1)			val[1] = 6;		// depend on chip rev.
			else if (val[0]==0x2)		val[1] = 7;		// depend on chip rev.
			else if (val[0]==0x3)		val[1] = 8;		// depend on chip rev.
			else						val[0] = 0xff;
			if (val[0]!=0xff)
			{
				/* display menu */
				printk("   ----------------------------\n");
				pe_proc_dbg_printmisctable(val[1], &val[2], (int)sizeof(UINT32), NULL);
				printk("   ----------------------------\n");
				printk("\n");
			}
		} break;
		case PE_PROC_DBG_KDRV_FUNC_GET_PIC_DISP_INFO:
		{
			sscanf(command," %x %d", (int *)&func_num, &val[0]);
			{
				LX_PE_INF_DISPLAY_T param0, param1;
				param0.win_id = param1.win_id = pe_proc_dbg_getwinid(val[0]);
				ret = vpq_hwrap_getpicdisplayinfo((void *)&param0);
				if (ret!=RET_OK){
					printk("[%s,%d]vpq_hwrap_getpicdisplayinfo() error\n", __F__, __L__);
					break;
				}
				ret = PE_ETC_GetDisplayInfo(&param1);
				if (ret!=RET_OK){
					printk("[%s,%d]PE_ETC_GetDisplayInfo() error\n", __F__, __L__);
					break;
				}
				printk("get[0] cur : \n");
				pe_proc_dbg_showdisplayinfo(&param0);
				printk("get[1] drv : \n");
				pe_proc_dbg_showdisplayinfo(&param1);
				return;
			}
		} break;
		case PE_PROC_DBG_KDRV_FUNC_PRINT_DDR_DB:
		{
			val[1] = 2;		// _g_pe_inf_xxx_dbg_get_fn, depend on chip rev.
			val[2] = 2;		//PE_INF_HW_XXX_GINFO_DDR_H_PHYS
			printk("   ----------------------------\n");
			printk("   DDR PHYS info.\n");
			printk("   ----------------------------\n");
				pe_proc_dbg_printmisctable(val[1], &val[2], (int)sizeof(UINT32), NULL);
			printk("   ----------------------------\n");
			printk("\n");
			
			val[2] = 3;		//PE_INF_HW_XXX_GINFO_DDR_H_SHDW
			printk("   ----------------------------\n");
			printk("   DDR SHDW info.\n");
			printk("   ----------------------------\n");
				pe_proc_dbg_printmisctable(val[1], &val[2], (int)sizeof(UINT32), NULL);
			printk("   ----------------------------\n");
			printk("\n");
			
		} break;
		case PE_PROC_DBG_KDRV_FUNC_PRINT_F20_DDR_DB:
		{
			val[1] = 2;		// _g_pe_inf_xxx_dbg_get_fn, depend on chip rev.
			val[2] = 7;		//PE_INF_HW_XXX_GINFO_F20_DDR_H_PHYS
			printk("   ----------------------------\n");
			printk("   F20 DDR PHYS info.\n");
			printk("   ----------------------------\n");
				pe_proc_dbg_printmisctable(val[1], &val[2], (int)sizeof(UINT32), NULL);
			printk("   ----------------------------\n");
			printk("\n");
			
			val[2] = 8;		//PE_INF_HW_XXX_GINFO_F20_DDR_H_SHDW
			printk("   ----------------------------\n");
			printk("   F20 DDR SHDW info.\n");
			printk("   ----------------------------\n");
				pe_proc_dbg_printmisctable(val[1], &val[2], (int)sizeof(UINT32), NULL);
			printk("   ----------------------------\n");
			printk("\n");
			
		} break;
		case PE_PROC_DBG_KDRV_FUNC_PRINT_LGSR_DDR_DB:
		{
			val[1] = 2;		// _g_pe_inf_xxx_dbg_get_fn, depend on chip rev.
			val[2] = 4;		//PE_INF_HW_XXX_GINFO_LGSR_DDR_H_PHYS
			printk("   ----------------------------\n");
			printk("   LGSR DDR PHYS info.\n");
			printk("   ----------------------------\n");
				pe_proc_dbg_printmisctable(val[1], &val[2], (int)sizeof(UINT32), NULL);
			printk("   ----------------------------\n");
			printk("\n");
			
			val[2] = 5;		//PE_INF_HW_XXX_GINFO_LGSR_DDR_H_SHDW
			printk("   ----------------------------\n");
			printk("   LGSR DDR SHDW info.\n");
			printk("   ----------------------------\n");
				pe_proc_dbg_printmisctable(val[1], &val[2], (int)sizeof(UINT32), NULL);
			printk("   ----------------------------\n");
			printk("\n");
		} break;
		case PE_PROC_DBG_KDRV_FUNC_PRINT_F20_LGSR_DDR_DB:
		{
			val[1] = 2;		// _g_pe_inf_xxx_dbg_get_fn, depend on chip rev.
			val[2] = 9;		//PE_INF_HW_XXX_GINFO_LGSR_DDR_H_PHYS
			printk("   ----------------------------\n");
			printk("   F20 LGSR DDR PHYS info.\n");
			printk("   ----------------------------\n");
				pe_proc_dbg_printmisctable(val[1], &val[2], (int)sizeof(UINT32), NULL);
			printk("   ----------------------------\n");
			printk("\n");
			
			val[2] = 10;		//PE_INF_HW_XXX_GINFO_LGSR_DDR_H_SHDW
			printk("   ----------------------------\n");
			printk("   F20 LGSR DDR SHDW info.\n");
			printk("   ----------------------------\n");
				pe_proc_dbg_printmisctable(val[1], &val[2], (int)sizeof(UINT32), NULL);
			printk("   ----------------------------\n");
			printk("\n");
		} break;
		case PE_PROC_DBG_KDRV_FUNC_BLOCK_PE_FUNCTION:
		{
			sscanf(command," %x %d", (int *)&func_num, &val[0]);
			if(val[0] == 0)
			{
				vpq_proc_show_func_status_pe();
				printk("	select func  : echo %x [num] > %s\n", PE_PROC_DBG_KDRV_FUNC_BLOCK_PE_FUNCTION,PE_PROC_DBG_KDRV_PATH);
			}
			else
			{
			    ret = vpq_proc_set_block_func_pe(val[0]);
				vpq_proc_show_func_status_pe();
				printk("	select func  : echo %x [num] > %s\n", PE_PROC_DBG_KDRV_FUNC_BLOCK_PE_FUNCTION,PE_PROC_DBG_KDRV_PATH);
			}	
		} break;
		case PE_PROC_DBG_KDRV_FUNC_TOGGLE_EASY_DB:
		{
			sscanf(command," %x %d", (int *)&func_num, &val[0]);
			if(val[0] == 0)
			{
				vpq_hwrap_toggleshpdbenalbe();
				printk("set shp platform db enalbe : %d\n", vpq_hwrap_getshpdbenalbe());
			}
			else if(val[0] == 1)
			{
				vpq_hwrap_toggletnrdbenalbe();
				printk("set tnr platform db enalbe : %d\n", vpq_hwrap_gettnrdbenalbe());
			}
			else if(val[0] == 2)
			{
				vpq_hwrap_togglednrdbenalbe();
				printk("set dnr platform db enalbe : %d\n", vpq_hwrap_getdnrdbenalbe());
			}
			else if(val[0] == 3)
			{
				vpq_hwrap_toggledctdbenalbe();
				printk("set dct platform db enalbe : %d\n", vpq_hwrap_getdctdbenalbe());
			}
			else if(val[0] == 4)
			{
				vpq_hwrap_setalldbenalbe(1);
				printk("set shp platform db enalbe : %d\n", vpq_hwrap_getshpdbenalbe());
				printk("set tnr platform db enalbe : %d\n", vpq_hwrap_gettnrdbenalbe());
				printk("set dnr platform db enalbe : %d\n", vpq_hwrap_getdnrdbenalbe());
				printk("set dnr platform db enalbe : %d\n", vpq_hwrap_getdctdbenalbe());
			}
			else if(val[0] == 5)
			{
				vpq_hwrap_setalldbenalbe(0);
				printk("set shp platform db enalbe : %d\n", vpq_hwrap_getshpdbenalbe());
				printk("set tnr platform db enalbe : %d\n", vpq_hwrap_gettnrdbenalbe());
				printk("set dnr platform db enalbe : %d\n", vpq_hwrap_getdnrdbenalbe());
				printk("set dnr platform db enalbe : %d\n", vpq_hwrap_getdctdbenalbe());
			}
		} break;
		case PE_PROC_DBG_KDRV_FUNC_PRINT_LGSR_STATUS:
		{
			ret = PE_LGSR_PrintStatus();
		} break;
		case PE_PROC_DBG_KDRV_FUNC_PRINT_SHP:
		{
			if(PE_KDRV_VER_E60)
			{
				LX_PE_SHP_RE1_CMN_T shp_cmn;
				LX_PE_SHP_RE1_MISC_T shp_misc;
				LX_PE_SHP_EE1_T shp_edg;
				LX_PE_SHP_SR2K_RE2_CMN_T sre_cmn;
				LX_PE_SHP_SR2K_RE1_MISC_T sre_misc;
				LX_PE_SHP_SR2K_EE1_T sre_edg;
				LX_PE_SHP_SR4K_RE1_CMN_T sre_cmn_4k;
				LX_PE_SHP_SR4K_RE1_MISC_T sre_misc_4k;
				LX_PE_SHP_SR4K_EE1_T sre_edg_4k;
				shp_cmn.win_id = shp_misc.win_id = shp_edg.win_id = 0x0;
				sre_cmn.win_id = sre_misc.win_id = sre_edg.win_id = 0x0;
				sre_cmn_4k.win_id = sre_misc_4k.win_id = sre_edg_4k.win_id = 0x0;
				PE_SHP_GetReCmnCtrl(&shp_cmn);
				PE_SHP_GetReMiscCtrl(&shp_misc);
				PE_SHP_GetEdgeEnhanceCtrl(&shp_edg);
				PE_SHP_GetSre2KReCmnCtrl(&sre_cmn);
				PE_SHP_GetSre2KReMiscCtrl(&sre_misc);
				PE_SHP_GetSre2KEdgeEnhanceCtrl(&sre_edg);
				PE_SHP_GetSreReCmnCtrl(&sre_cmn_4k);
				PE_SHP_GetSreReMiscCtrl(&sre_misc_4k);
				PE_SHP_GetSreEdgeEnhanceCtrl(&sre_edg_4k);
			}
			else
			{
				LX_PE_SHP_RE1_CMN_T shp_cmn;
				LX_PE_SHP_RE1_MISC_T shp_misc;
				LX_PE_SHP_EE1_T shp_edg;
				LX_PE_SHP_SR2K_RE1_CMN_T sre_cmn;
				LX_PE_SHP_SR2K_RE1_MISC_T sre_misc;
				LX_PE_SHP_SR2K_EE1_T sre_edg;
				shp_cmn.win_id = shp_misc.win_id = shp_edg.win_id = 0x0;
				sre_cmn.win_id = sre_misc.win_id = sre_edg.win_id = 0x0;
				PE_SHP_GetReCmnCtrl(&shp_cmn);
				PE_SHP_GetReMiscCtrl(&shp_misc);
				PE_SHP_GetEdgeEnhanceCtrl(&shp_edg);
				PE_SHP_GetSre2KReCmnCtrl(&sre_cmn);
				PE_SHP_GetSre2KReMiscCtrl(&sre_misc);
				PE_SHP_GetSre2KEdgeEnhanceCtrl(&sre_edg);
			}
		} break;
		case PE_PROC_DBG_KDRV_FUNC_PRINT_SHP_SQM:
		{
			if(PE_KDRV_VER_E60)
			{
				LX_PE_SHP_RE_SQM2_CMN_T shp_sqm_cmn;
				LX_PE_SHP_RE_SQM3_DETAIL_T shp_sqm_dtl;
				LX_PE_SHP_SR2K_SQM2_CMN_T sre_sqm_cmn_2k;
				LX_PE_SHP_SR2K_SQM2_DETAIL_T sre_sqm_dtl_2k;
				LX_PE_SHP_SR4K_SQM1_CMN_T sre_sqm_cmn_4k;
				LX_PE_SHP_SR4K_SQM1_DETAIL_T sre_sqm_dtl_4k;
				PE_SHP_GetSqmCmnCtrl(&shp_sqm_cmn);
				PE_SHP_GetSqmDetailCtrl(&shp_sqm_dtl);
				PE_SHP_GetSre2KSqmCmnCtrl(&sre_sqm_cmn_2k);
				PE_SHP_GetSre2KSqmDetailCtrl(&sre_sqm_dtl_2k);
				PE_SHP_GetSreSqmCmnCtrl(&sre_sqm_cmn_4k);
				PE_SHP_GetSreSqmDetailCtrl(&sre_sqm_dtl_4k);
			}
			else
			{
				LX_PE_SHP_RE_SQM2_CMN_T shp_sqm_cmn;
				LX_PE_SHP_RE_SQM2_DETAIL_T shp_sqm_dtl;
				LX_PE_SHP_SR2K_SQM2_CMN_T sre_sqm_cmn;
				LX_PE_SHP_SR2K_SQM2_DETAIL_T sre_sqm_dtl;
				PE_SHP_GetSqmCmnCtrl(&shp_sqm_cmn);
				PE_SHP_GetSqmDetailCtrl(&shp_sqm_dtl);
				PE_SHP_GetSre2KSqmCmnCtrl(&sre_sqm_cmn);
				PE_SHP_GetSre2KSqmDetailCtrl(&sre_sqm_dtl);
			}
		} break;
		case PE_PROC_DBG_KDRV_FUNC_PRINT_NR_SQM:
		{
			LX_PE_NRD_TNR1_CMN_T tnr0_cmn;
			LX_PE_NRD_TNR2ND1_CMN_T tnr1_cmn;
			LX_PE_NRD_TNR_SQM1_CMN_T tmr0_sqm;
			LX_PE_NRD_TNR2ND_SQM1_CMN_T tmr1_sqm;
			LX_PE_NRD_DNR3_CMN_T dnr_usr;
			LX_PE_NRD_DNR_SQM2_CMN_T dnr_sqm;
			LX_PE_NRD_DCNT2_CMN_T dcnt_usr;
			LX_PE_NRD_DCNT_SQM1_CMN_T dcnt_sqm;
			LX_PE_LED_DCNT2_CMN_T led_dcnt_user;
			LX_PE_LED_DCNT_SQM1_CMN_T led_dcnt_sqm;
			tnr0_cmn.win_id =tnr1_cmn.win_id = 0x0;
			tmr0_sqm.win_id =tmr1_sqm.win_id = 0x0;
			dnr_usr.win_id =dnr_sqm.win_id = 0x0;
			dcnt_usr.win_id =dcnt_sqm.win_id = 0x0;
			led_dcnt_user.win_id =led_dcnt_sqm.win_id = 0x0;
			PE_NRD_GetTnrCmnCtrl(&tnr0_cmn);
			PE_NRD_GetTnr2ndCmnCtrl(&tnr1_cmn);
			PE_NRD_GetTnrSqmCmnCtrl(&tmr0_sqm);
			PE_NRD_GetTnr2ndSqmCmnCtrl(&tmr1_sqm);
			PE_NRD_GetDnrCmnCtrl(&dnr_usr);
			PE_NRD_GetDnrSqmCmnCtrl(&dnr_sqm);
			PE_NRD_GetDnrDcntCmnCtrl(&dcnt_usr);
			PE_NRD_GetDnrDcntSqmCmnCtrl(&dcnt_sqm);
			PE_NRD_GetLedDcntCmnCtrl(&led_dcnt_user);
			PE_NRD_GetLedDcntSqmCmnCtrl(&led_dcnt_sqm);
		} break;
		case PE_PROC_DBG_KDRV_FUNC_LLLUT:
		{
			LX_PE_CSC_LLLUT_CTRL_T lllut_param;
			sscanf(command," %x %d", (int *)&func_num, &val[0]);
			lllut_param.win_id = 0x0;
			lllut_param.lllut_csc_en = lllut_param.lllut_en = 0;
			for( i =0; i<128; i++)
				lllut_param.lllut_r[i]=lllut_param.lllut_g[i] = lllut_param.lllut_b[i] = val[0];
			for(i=0 ; i<9; i++)
				lllut_param.matrix[i] = i+ val[0];
			lllut_param.blend_in_sel = 0;
			lllut_param.r2y_matrix[0]=lllut_param.r2y_matrix[1]=lllut_param.r2y_matrix[2]= val[0];
			for(i=0 ; i<6; i++)
				lllut_param.blend_lut_x[i] = lllut_param.blend_lut_y[i] = i*2 + val[0];

			lllut_param.hue_gain = lllut_param.sat_gain = val[0]*5;
			PE_CSC_SetLllut(&lllut_param);
		} break;
		case PE_PROC_DBG_KDRV_FUNC_GET_LLLUT:
		{
			LX_PE_CSC_LLLUT_CTRL_T lllut_param;
			lllut_param.win_id =0x0;
			PE_CSC_GetLllut(&lllut_param);
			printk("lllut[] :\n"\
				"lllut_en : %d, lllut_csc_en:%d\n",\
				lllut_param.lllut_en,lllut_param.lllut_csc_en);
			for( i =0; i<128; i++)
				printk("lllut_r,g,b [%d]: %d, %d, %d\n",\
				i, lllut_param.lllut_r[i],lllut_param.lllut_g[i],lllut_param.lllut_b[i]);
			printk(	"matrix[0~8] : %d, %d, %d,	%d, %d, %d,  %d, %d, %d,\n"\
				"blend_in_sel : %d\n",\
				lllut_param.matrix[0],lllut_param.matrix[1],lllut_param.matrix[2],\
				lllut_param.matrix[3],lllut_param.matrix[4],lllut_param.matrix[5],\
				lllut_param.matrix[6],lllut_param.matrix[7],lllut_param.matrix[8],lllut_param.blend_in_sel);
			printk("r2y_matrix[0~2] : %d, %d, %d\n"\
				"blend_lut_x[0~5] : %d, %d, %d, %d, %d, %d\n"\
				"blend_lut_y[0~5] : %d, %d, %d, %d, %d, %d\n"\
				"hue_gain : %d, sat_gain:%d\n",\
				lllut_param.r2y_matrix[0],lllut_param.r2y_matrix[1],lllut_param.r2y_matrix[2],\
				lllut_param.blend_lut_x[0],lllut_param.blend_lut_x[1],lllut_param.blend_lut_x[2],\
				lllut_param.blend_lut_x[3],lllut_param.blend_lut_x[4],lllut_param.blend_lut_x[5],\
				lllut_param.blend_lut_y[0],lllut_param.blend_lut_y[1],lllut_param.blend_lut_y[2],\
				lllut_param.blend_lut_y[3],lllut_param.blend_lut_y[4],lllut_param.blend_lut_y[5],\
				lllut_param.hue_gain,lllut_param.sat_gain);
		} break;
		case PE_PROC_DBG_KDRV_FUNC_BLOCK_LGSR:
		{
			sscanf(command," %x %d", (int *)&func_num, &val[0]);
			if(val[0] == 15)
			{
				lgsr_proc_show_func_status_lgsr();
				printk("	select func  : echo %x [num] > %s\n", PE_PROC_DBG_KDRV_FUNC_BLOCK_PE_FUNCTION,PE_PROC_DBG_KDRV_PATH);
			}
			else
			{
			    ret = lgsr_proc_set_block_func_lgsr(val[0]);
				lgsr_proc_show_func_status_lgsr();
				printk("	select func  : echo %x [num] > %s\n", PE_PROC_DBG_KDRV_FUNC_BLOCK_PE_FUNCTION,PE_PROC_DBG_KDRV_PATH);
			}
		} break;
		case PE_PROC_DBG_KDRV_FUNC_GET_PIC_GENE_INFO:
		{
			val[0] = 2;		// _g_pe_inf_xxx_dbg_get_fn, depend on chip rev.
			val[1] = 1;		//PE_INF_HW_XXX_GINFO_LGSR_DDR_H_PHYS
			/* display menu */
			printk("   ----------------------------\n");
			printk("   >>> get kdrv info <<<\n");
			printk("   ----------------------------\n");
			pe_proc_dbg_printmisctable(val[0],&val[1],(int)sizeof(UINT32),NULL);
			printk("\n");
		} break;
		case PE_PROC_DBG_KDRV_FUNC_GET_F20_TBL_SHP:
		{
			ret = PE_SHP_GetReAllCtrl();//PE_CHPI_SHP_HW_F20_GetCtrl();
			ret = PE_NRD_GetTnrCmnAllCtrl();//PE_CHPI_TNR_HW_F20_GetCtrl();
			ret = PE_NRD_GetDnrCmnAllCtrl();//PE_CHPI_DNR_HW_F20_GetCtrl();
			ret = PE_NRD_GetDnrDcntCmnAllCtrl();//PE_CHPI_DNR_HW_F20_GetDcntCtrl();
		} break;
		case PE_PROC_DBG_KDRV_FUNC_SET_DCE_LUT_ACCEL:
		{
			ret = PE_DCM_SetAccelDceLut();
		} break;
		case PE_PROC_DBG_KDRV_FUNC_SET_DCE_DB:
		{
			LX_PE_DCM_LIB_DB_ALL_T stDcmDBAll;
			UINT32 *pp;
			int j;
			sscanf(command," %x %d %d %d %d %d", (int *)&func_num, &val[0], &val[1], &val[2], &val[3], &val[4]);
			stDcmDBAll.dynContDB.pAddrData = OS_Malloc(sizeof(UINT32)*val[0]*PE_DCM_DDR_E60F20_DCM_DYN_SIZE);
			stDcmDBAll.aplDB.pAddrData      = OS_Malloc(sizeof(UINT32)*val[0]*PE_DCM_DDR_E60F20_DCM_APL_SIZE);
			stDcmDBAll.aiGainDB.pAddrData     = OS_Malloc(sizeof(UINT32)*val[0]*PE_DCM_DDR_E60F20_DCM_GAIN_SIZE);
			stDcmDBAll.stabilzerDB.pAddrData  = OS_Malloc(sizeof(UINT32)*val[0]*PE_DCM_DDR_E60F20_DCM_TABLE_SIZE);

			stDcmDBAll.dynContDB.sizeOfItem   = PE_DCM_DDR_E60F20_DCM_DYN_SIZE;
			stDcmDBAll.aplDB.sizeOfItem        = PE_DCM_DDR_E60F20_DCM_APL_SIZE;
			stDcmDBAll.aiGainDB.sizeOfItem     = PE_DCM_DDR_E60F20_DCM_GAIN_SIZE;
			stDcmDBAll.stabilzerDB.sizeOfItem    = PE_DCM_DDR_E60F20_DCM_TABLE_SIZE;

			stDcmDBAll.dynContDB.lengthOfData =val[0];
			stDcmDBAll.aplDB.lengthOfData       =val[0];
			stDcmDBAll.aiGainDB.lengthOfData   =val[0];
			stDcmDBAll.stabilzerDB.lengthOfData  =val[0];

			stDcmDBAll.dynContDB.sizeOfData   = PE_DCM_DDR_E60F20_DCM_DYN_SIZE*val[0];
			stDcmDBAll.aplDB.sizeOfData 	   	  = PE_DCM_DDR_E60F20_DCM_APL_SIZE*val[0];
			stDcmDBAll.aiGainDB.sizeOfData	  = PE_DCM_DDR_E60F20_DCM_GAIN_SIZE*val[0];
			stDcmDBAll.stabilzerDB.sizeOfData = PE_DCM_DDR_E60F20_DCM_TABLE_SIZE*val[0];

			//memset(stDcmDBAll.dynContDB.pAddrData, val[1], sizeof(UINT32)*val[0]*PE_DCM_DDR_E60F20_DCM_DYN_SIZE);
			//memset(stDcmDBAll.aplDB.pAddrData,      val[2], sizeof(UINT32)*val[0]*PE_DCM_DDR_E60F20_DCM_APL_SIZE);
			//memset(stDcmDBAll.aiGainDB.pAddrData,   val[3], sizeof(UINT32)*val[0]*PE_DCM_DDR_E60F20_DCM_GAIN_SIZE);
			//memset(stDcmDBAll.dynContDB.pAddrData,  val[4], sizeof(UINT32)*val[0]*PE_DCM_DDR_E60F20_DCM_TABLE_SIZE);
			pp = (UINT32 *)stDcmDBAll.dynContDB.pAddrData;
			for(i=0; i<PE_DCM_DDR_E60F20_DCM_DYN_SIZE; i++)
			{
				for(j=0; j< val[0]; j++)
					pp[j*PE_DCM_DDR_E60F20_DCM_DYN_SIZE+i]= val[1];
			}
			pp = (UINT32 *)stDcmDBAll.aplDB.pAddrData;
			for(i=0; i<PE_DCM_DDR_E60F20_DCM_APL_SIZE; i++)
			{
				for(j=0; j< val[0]; j++)
					pp[j*PE_DCM_DDR_E60F20_DCM_APL_SIZE+i]= val[2];
			}
			pp = (UINT32 *)stDcmDBAll.aiGainDB.pAddrData;
			for(i=0; i<PE_DCM_DDR_E60F20_DCM_GAIN_SIZE; i++)
			{
				for(j=0; j< val[0]; j++)
					pp[j*PE_DCM_DDR_E60F20_DCM_GAIN_SIZE+i]= val[3];
			}
			pp = (UINT32 *)stDcmDBAll.stabilzerDB.pAddrData;
			for(i=0; i<PE_DCM_DDR_E60F20_DCM_TABLE_SIZE; i++)
			{
				for(j=0; j< val[0]; j++)
					pp[j*PE_DCM_DDR_E60F20_DCM_TABLE_SIZE+i]= val[4];
			}
			ret = PE_DCM_SetDceDB((void *)&stDcmDBAll);
			if(stDcmDBAll.dynContDB.pAddrData) {OS_Free(stDcmDBAll.dynContDB.pAddrData);}
			if(stDcmDBAll.aplDB.pAddrData) {OS_Free(stDcmDBAll.aplDB.pAddrData);}
			if(stDcmDBAll.aiGainDB.pAddrData) {OS_Free(stDcmDBAll.aiGainDB.pAddrData);}
			if(stDcmDBAll.stabilzerDB.pAddrData) {OS_Free(stDcmDBAll.stabilzerDB.pAddrData);}
		}
		break;
		case PE_PROC_DBG_KDRV_FUNC_GET_DCE_DB:
		{
			sscanf(command," %x %d %d", (int *)&func_num, &val[0], &val[1]);
			ret = PE_DCM_GetDceDB(val[0], val[1]);
		}
		break;
		case PE_PROC_DBG_KDRV_FUNC_CMP_LGSR_DB:
		{
			//ret = PE_LGSR_HW_O20_CompareDdr(0);
		}
		break;
		case PE_PROC_DBG_KDRV_FUNC_GET_DCE_DB_INFO:
		{
			sscanf(command," %x ", (int *)&func_num);
			ret = PE_DCM_GetDceDBAddr();
		}
		break;
		default:
		{
			printk("invalid func numner passed from proc command\n");
		}break;
	}
	return;
}

void pe_proc_dbg_khdr_help(void)
{
	UINT32 h2s = 9;
	printk("----------------------------------------\n");
	printk("dbg_khdr_func (%s)\n", PE_PROC_DBG_KHDR_VER);
	printk("----------------------------------------\n");
	printk(" G_TRACE    : echo %d > %s\n",PE_PROC_DBG_KHDR_FUNC_TRACE,PE_PROC_DBG_KHDR_PATH);
	printk(" ENABLE(%d) : echo %d 0 > %s\n",vpq_hwrap_gethdrfunctionenable(),PE_PROC_DBG_KHDR_FUNC_ENABLE,PE_PROC_DBG_KHDR_PATH);
	printk(" G_MODE     : echo %d [0:main,1:sub] > %s\n",PE_PROC_DBG_KHDR_FUNC_G_MODE,PE_PROC_DBG_KHDR_PATH);
	printk(" S_MODE     : echo %d [0:main,1:sub] [0:SDR,1:DOBY,2:H10,3:HLG,4:TEC,5:S2H,%d:H2S] [0:BT601,1:BT709,2:BT2020] > %s\n",PE_PROC_DBG_KHDR_FUNC_S_MODE,h2s,PE_PROC_DBG_KHDR_PATH);
	printk(" G_TONE     : echo %d [0:main,1:sub] > %s\n",PE_PROC_DBG_KHDR_FUNC_G_TONE,PE_PROC_DBG_KHDR_PATH);
	printk(" S_TONE     : echo %d [0:main,1:sub] [0:off,1:doby,2:hdr10,3:tech,4:s2h,5:hlg,7:h2s] [0:byp,1:s2h,2:h10,3:h10] > %s\n",PE_PROC_DBG_KHDR_FUNC_S_TONE,PE_PROC_DBG_KHDR_PATH);
	printk(" G_Y_GN     : echo %d [0,10:main,1,11:sub] > %s\n",PE_PROC_DBG_KHDR_FUNC_G_Y_GN,PE_PROC_DBG_KHDR_PATH);
	printk(" S_Y_GN     : echo %d [0,10:main,1,11:sub] [0:byp,1:dflt] > %s\n",PE_PROC_DBG_KHDR_FUNC_S_Y_GN,PE_PROC_DBG_KHDR_PATH);
	printk(" G_HIST     : echo %d 0 > %s\n",PE_PROC_DBG_KHDR_FUNC_G_HIST,PE_PROC_DBG_KHDR_PATH);
	printk(" G_CSC      : echo %d 1 > %s\n",PE_PROC_DBG_KHDR_FUNC_G_CSC,PE_PROC_DBG_KHDR_PATH);
	printk(" S_CSC      : echo %d [0:main,1:sub] [0:byp,1:dflt] > %s\n",PE_PROC_DBG_KHDR_FUNC_S_CSC,PE_PROC_DBG_KHDR_PATH);
	printk(" G_PAT      : echo %d 0 > %s\n",PE_PROC_DBG_KHDR_FUNC_G_PAT,PE_PROC_DBG_KHDR_PATH);
	printk(" S_PAT      : echo %d [0~3] > %s\n",PE_PROC_DBG_KHDR_FUNC_S_PAT,PE_PROC_DBG_KHDR_PATH);
	printk(" G_CC       : echo %d [0:main,1:sub] > %s\n",PE_PROC_DBG_KHDR_FUNC_G_CC,PE_PROC_DBG_KHDR_PATH);
	printk(" S_CC       : echo %d [0:main,1:sub] [0:zero,1:dflt] > %s\n",PE_PROC_DBG_KHDR_FUNC_S_CC,PE_PROC_DBG_KHDR_PATH);
	printk(" G_EOTF     : echo %d [0:main,1:sub] [start] [end] > %s\n",PE_PROC_DBG_KHDR_FUNC_G_EOTF,PE_PROC_DBG_KHDR_PATH);
	printk(" S_EOTF     : echo %d [0:main,1:sub] [0:byp,1~3:curve] > %s\n",PE_PROC_DBG_KHDR_FUNC_S_EOTF,PE_PROC_DBG_KHDR_PATH);
	printk(" G_OETF     : echo %d [0:main,1:sub] [start] [end] > %s\n",PE_PROC_DBG_KHDR_FUNC_G_OETF,PE_PROC_DBG_KHDR_PATH);
	printk(" S_OETF     : echo %d [0:main,1:sub] [0:byp,1~3:curve] > %s\n",PE_PROC_DBG_KHDR_FUNC_S_OETF,PE_PROC_DBG_KHDR_PATH);
	printk(" >> usage : echo [funcnum] %x > %s\n",PE_PROC_DBG_USAGE_NUM,PE_PROC_DBG_KHDR_PATH);
	printk("----------------------------------------\n");
	return;
}

void pe_proc_dbg_khdr_func(char *command)
{
	int ret = RET_OK;
	UINT32 val[5], i;
	PE_PROC_DBG_KHDR_FUNCNUM func_num;
	sscanf(command," %d",(int *)&func_num);
	printk(" ** khdr dbg func num : %d, command : %s\n",func_num,command);
	switch(func_num)
	{
		case PE_PROC_DBG_KHDR_FUNC_TRACE:
		{
			sscanf(command," %d",(int *)&func_num);
			val[0] = 0;
			pe_proc_dbg_printmisctable(13,&val[0],(int)sizeof(UINT32),NULL);
		}break;
		case PE_PROC_DBG_KHDR_FUNC_ENABLE:
		{
			sscanf(command," %d %d",(int *)&func_num,&val[0]);
			vpq_hwrap_sethdrfunctionenable((int)val[0]);
		}break;
		case PE_PROC_DBG_KHDR_FUNC_G_MODE:
		{
			struct v4l2_ext_vpq_cmn_data param;
			unsigned int data[5] = {0xff,0xff,0xff,0xff,0xff};
			sscanf(command," %d %d",(int *)&func_num,&val[0]);
			param.wid = val[0];
			param.version = 0;
			param.length = sizeof(unsigned int)*5;
			param.p_data = (unsigned char *)data;
			ret = vpq_hwrap_getpqmodeinfo(&param);
			if (ret!=RET_OK){
				printk("[%s,%d]vpq_hwrap_getpqmodeinfo() error\n", __F__, __L__);
				break;
			}
			printk("v:%d,l:%d,wid:%d, d:%d,%d,%d,%d,%d\n",\
				param.version,param.length,param.wid,\
				data[0],data[1],data[2],data[3],data[4]);
		}break;
		case PE_PROC_DBG_KHDR_FUNC_S_MODE:
		{
			struct v4l2_ext_vpq_cmn_data param;
			unsigned int data[5] = {0,0,1000,0,0};
			sscanf(command," %d %d %d %d",(int *)&func_num,&val[0],&val[1],&val[2]);
			param.wid = val[0];
			param.version = 2;
			param.length = sizeof(unsigned int)*5;
			param.p_data = (unsigned char *)data;
			data[0] = val[1];//0:SDR,1:DOBY,2:H10,3:HLG,4:TEC,5:S2H
			data[1] = val[2];//0:BT601,1:BT709,2:BT2020
			ret = vpq_hwrap_setpqmodeinfo(&param);
			if (ret!=RET_OK){
				printk("[%s,%d]vpq_hwrap_setpqmodeinfo() error\n", __F__, __L__);
				break;
			}
			printk("v:%d,l:%d,wid:%d, d:%d,%d,%d,%d,%d\n",\
				param.version,param.length,param.wid,\
				data[0],data[1],data[2],data[3],data[4]);
		}break;
		case PE_PROC_DBG_KHDR_FUNC_G_TONE:
		{
			UINT32 lut_data[198];
			LX_PE_HDR_TONEMAP_LUT_T param;
			sscanf(command," %d %d",(int *)&func_num,&val[0]);
			param.win_id = val[0];
			param.oper = 0x1000;
			param.size = 198;
			param.data = (unsigned int *)lut_data;
			ret = PE_HDR_GetHdrTonemapLut(&param);
			if (ret!=RET_OK){
				printk("[%s,%d]PE_HDR_GetHdrTonemapLut() error\n", __F__, __L__);
				break;
			}
			printk("[TM][wid:%d] op:%d, size:%d\n", param.win_id, param.oper, param.size);
			printk("\n   [ i]\n");
			for (i=0;i<param.size;i++)
			{
				printk("   [%03d] %08x\n", i, param.data[i]);
			}
			printk("\n");
		}break;
		case PE_PROC_DBG_KHDR_FUNC_S_TONE:
		{
			UINT32 lut_data[198];
			LX_PE_HDR_TONEMAP_LUT_T param;
			sscanf(command," %d %d %d %d",(int *)&func_num,&val[0],&val[1],&val[2]);
			param.win_id = val[0];
			param.oper = 0x1020;
			param.size = 198;
			param.data = (unsigned int *)lut_data;
			param.oper |= val[1];//0:off,1:doby,2:hdr10,3:tech,4:s2h,5:hlg
			/* 0:byp,1:s2h,2:h10,3:h10 */
			if (val[2]==0)
			{
				for (i=0;i<33;i++)	lut_data[i] =      (_g_pe_h10_tm_dflt0[i]);
				for (i=0;i<33;i++)	lut_data[i+33] =   (_g_pe_h10_tm_dflt0[i]>>16);
				for (i=0;i<33;i++)	lut_data[i+33*2] = (_g_pe_h10_tm_dflt0[i]);
				for (i=0;i<33;i++)	lut_data[i+33*3] = (_g_pe_h10_tm_dflt0[i]>>16);
				for (i=0;i<33;i++)	lut_data[i+33*4] = (_g_pe_h10_tm_dflt0[i]);
				for (i=0;i<33;i++)	lut_data[i+33*5] = (_g_pe_h10_tm_dflt0[i]>>16);
			}
			else if (val[2]==1)
			{
				for (i=0;i<33;i++)	lut_data[i] =      (_g_pe_s2h_tm_dflt0[i]>>16);
				for (i=0;i<33;i++)	lut_data[i+33] =   (_g_pe_s2h_tm_dflt0[i]&0xffff);
				for (i=0;i<33;i++)	lut_data[i+33*2] = (_g_pe_s2h_tm_dflt0[i]>>16);
				for (i=0;i<33;i++)	lut_data[i+33*3] = (_g_pe_s2h_tm_dflt0[i]&0xffff);
				for (i=0;i<33;i++)	lut_data[i+33*4] = (_g_pe_s2h_tm_dflt1[i]>>16);
				for (i=0;i<33;i++)	lut_data[i+33*5] = (_g_pe_s2h_tm_dflt1[i]&0xffff);
			}
			else if (val[2]==2)
			{
				for (i=0;i<33;i++)	lut_data[i] =      (_g_pe_h10_tm_dflt0[i]);
				for (i=0;i<33;i++)	lut_data[i+33] =   (_g_pe_h10_tm_dflt0[i]&0xffff);
				for (i=0;i<33;i++)	lut_data[i+33*2] = (_g_pe_h10_tm_dflt0[i]);
				for (i=0;i<33;i++)	lut_data[i+33*3] = (_g_pe_h10_tm_dflt0[i]&0xffff);
				for (i=0;i<33;i++)	lut_data[i+33*4] = (_g_pe_h10_tm_dflt0[i]);
				for (i=0;i<33;i++)	lut_data[i+33*5] = (_g_pe_h10_tm_dflt0[i]&0xffff);
			}
			else
			{
				for (i=0;i<33;i++)	lut_data[i] =      (_g_pe_h10_tm_dflt1_x[i]);
				for (i=0;i<33;i++)	lut_data[i+33] =   (_g_pe_h10_tm_dflt1_y[i]);
				for (i=0;i<33;i++)	lut_data[i+33*2] = (_g_pe_h10_tm_dflt1_x[i]);
				for (i=0;i<33;i++)	lut_data[i+33*3] = (_g_pe_h10_tm_dflt1_y[i]);
				for (i=0;i<33;i++)	lut_data[i+33*4] = (_g_pe_h10_tm_dflt1_x[i]);
				for (i=0;i<33;i++)	lut_data[i+33*5] = (_g_pe_h10_tm_dflt1_y[i]);
			}
			ret = PE_HDR_SetHdrTonemapLut(&param);
			if (ret!=RET_OK){
				printk("[%s,%d]PE_HDR_SetHdrTonemapLut() error\n", __F__, __L__);
				break;
			}
			printk("[TM]d:%08x,%08x,%08x,%08x,%08x\n",\
				lut_data[0],lut_data[1],lut_data[2],lut_data[3],lut_data[4]);
		}break;
		case PE_PROC_DBG_KHDR_FUNC_G_Y_GN:
		{
			sscanf(command," %d %d",(int *)&func_num,&val[0]);
			if (val[0]>=10)
			{
				unsigned short lut_data[66];//66point x,y
				struct v4l2_ext_vpq_cmn_data param;
				param.version = 0;
				param.length = sizeof(unsigned short)*66;
				param.wid = (val[0]==10)? 0:1;
				param.p_data = (unsigned char *)lut_data;
				ret = vpq_hwrap_gethlgygaintable(&param);
				if (ret!=RET_OK){
					printk("[%s,%d]vpq_hwrap_gethlgygaintable() error\n", __F__, __L__);
					break;
				}
				printk("[YG] v:%d, l:%d, w:%d\n",param.version,param.length,param.wid);
				printk("\n   [  i]\n");
				for (i=0;i<33;i++)
				{
					printk("   [%03d] %04x %04x\n", i, lut_data[i], lut_data[i+33]);
				}
				printk("\n");
			}
			else
			{
				unsigned int lut_data[33];//33point x|y
				LX_PE_HDR_YGAIN_LUT_T param;
				param.win_id = val[0];
				param.oper = 0x1;
				param.size = 33;
				param.data = (unsigned int *)lut_data;
				ret = PE_HDR_GetHdrYgainLut(&param);
				if (ret!=RET_OK){
					printk("[%s,%d]PE_HDR_GetHdrYgainLut() error\n", __F__, __L__);
					break;
				}
				printk("[YG][wid:%d] op:%d, size:%d\n", param.win_id, param.oper, param.size);
				printk("\n   [  i]\n");
				for (i=0;i<param.size;i++)
				{
					printk("   [%03d] %08x\n", i, param.data[i]);
				}
				printk("\n");
			}
		}break;
		case PE_PROC_DBG_KHDR_FUNC_S_Y_GN:
		{
			sscanf(command," %d %d %d",(int *)&func_num,&val[0],&val[1]);
			if (val[0]>=10)
			{
				unsigned short lut_data[66],lut_x,lut_y;//66point x,y
				struct v4l2_ext_vpq_cmn_data param;
				param.version = 0;
				param.length = sizeof(unsigned short)*66;
				param.wid = (val[0]==10)? 0:1;
				param.p_data = (unsigned char *)lut_data;
				/* 0:byp,1:dflt */
				for (i=0;i<33;i++)
				{
					lut_x = (_g_pe_yg_lut_dflt0[i]>>16);
					lut_y = (val[1]==0)? (_g_pe_yg_lut_dflt0[i]>>16):(_g_pe_yg_lut_dflt0[i]&0xffff);
					lut_data[i] = lut_x;
					lut_data[i+33] = lut_y;
				}
				ret = vpq_hwrap_sethlgygaintable(&param);
				if (ret!=RET_OK){
					printk("[%s,%d]vpq_hwrap_sethlgygaintable() error\n", __F__, __L__);
					break;
				}
				printk("[YG]x:%04x,%04x,%04x,%04x,%04x, y:%04x,%04x,%04x,%04x,%04x\n",\
					lut_data[0],lut_data[1],lut_data[2],lut_data[3],lut_data[4],\
					lut_data[33],lut_data[34],lut_data[35],lut_data[36],lut_data[37]);
			}
			else
			{
				unsigned int lut_data[33],lut_x,lut_y;//33point x|y
				LX_PE_HDR_YGAIN_LUT_T param;
				param.win_id = val[0];
				param.oper = 0x1;
				param.size = 33;
				param.data = (unsigned int *)lut_data;
				/* 0:byp,1:dflt */
				for (i=0;i<33;i++)
				{
					lut_x = (_g_pe_yg_lut_dflt0[i]&0xffff0000);
					lut_y = (val[1]==0)? (_g_pe_yg_lut_dflt0[i]>>16):(_g_pe_yg_lut_dflt0[i]&0xffff);
					lut_data[i] = lut_x|lut_y;
				}
				ret = PE_HDR_SetHdrYgainLut(&param);
				if (ret!=RET_OK){
					printk("[%s,%d]PE_HDR_SetHdrYgainLut() error\n", __F__, __L__);
					break;
				}
				printk("[YG]d:%08x,%08x,%08x,%08x,%08x\n",\
					lut_data[0],lut_data[1],lut_data[2],lut_data[3],lut_data[4]);
			}
		}break;
		case PE_PROC_DBG_KHDR_FUNC_G_HIST:
		{
			UINT32 sum,ofst;
			LX_PE_HDR_HISTO_INFO_T param;
			sscanf(command," %d %d",(int *)&func_num,&val[0]);
			param.win_id = val[0];
			ret = PE_HDR_GetHistoInfo(&param);
			if (ret!=RET_OK){
				printk("[%s,%d]PE_HDR_GetHistoInfo() error\n", __F__, __L__);
				break;
			}
			printk("wid:%d\n", param.win_id);
			//printk("min:%d, max:%d\n", param.status[0], param.status[1]);
			ofst = 0;
			printk("histo0\n");
			sum = 0;
			for (i=0;i<128;i++)
			{
				if ((i!=0) && (i%8==0))	printk("\n");
				printk("[%03d]%8d ", i, param.status[i+ofst]);
				sum += param.status[i+ofst];
			}
			printk("\n histo_sum = %d\n\n", sum);
		}break;
		case PE_PROC_DBG_KHDR_FUNC_G_CSC:
		{
			sscanf(command," %d %d",(int *)&func_num,&val[0]);
			pe_proc_dbg_printmisctable(11,&val[0],(int)sizeof(UINT32),NULL);
		}break;
		case PE_PROC_DBG_KHDR_FUNC_S_CSC:
		{
			LX_PE_HDR_CSC_T param;
			sscanf(command," %d %d %d",(int *)&func_num,&val[0],&val[1]);
			memset(&param,0,sizeof(LX_PE_HDR_CSC_T));
			param.win_id = val[0];
			param.type0 = LX_PE_HDR_CSC_BYPASS;
			param.type1 = (val[1]==0)? LX_PE_HDR_CSC_BYPASS:LX_PE_HDR_CSC_DEFAULT;
			param.type2 = LX_PE_HDR_CSC_BYPASS;
			ret = PE_HDR_SetCsc(&param);
			if (ret!=RET_OK){
				printk("[%s,%d]PE_HDR_SetCsc() error\n", __F__, __L__);
				break;
			}
			printk("[CSC]type:%d,%d,%d\n",param.type0,param.type1,param.type2);
		}break;
		case PE_PROC_DBG_KHDR_FUNC_G_PAT:
		{
			struct v4l2_vpq_ext_pattern_info_v2 param;
			struct v4l2_ext_vpq_cmn_data stParam;
			sscanf(command," %d %d",(int *)&func_num,&val[0]);
			stParam.version = 0;
			stParam.length = sizeof(struct v4l2_vpq_ext_pattern_info_v2);
			stParam.wid = 0;
			stParam.p_data = (unsigned char *)&param;
			vpq_hwrap_getextpattern(&stParam);
			if (val[0] == 0)
			{
				printk("on:%d,mode:%d\n",param.bOnOff,param.eMode);
				printk("grad num:%d,mode:%d\n",param.stGradInfo.numGrad,param.stGradInfo.eGradMode);
				for (i=0; i<4; i++)
				{
					printk("[%d] %d, %x,%x,%x, %x,%x,%x, %x\n",i,\
						param.stGradInfo.stLineAttr[i].lineIdx,param.stGradInfo.stLineAttr[i].start_R,\
						param.stGradInfo.stLineAttr[i].start_G,param.stGradInfo.stLineAttr[i].start_B,\
						param.stGradInfo.stLineAttr[i].step_R,param.stGradInfo.stLineAttr[i].step_G,\
						param.stGradInfo.stLineAttr[i].step_B,param.stGradInfo.stLineAttr[i].strideSize);
				}
				printk("winbox num:%d\n",param.stWinboxInfo.u8NumWin);
				for (i=0; i<4; i++)
				{
					printk("[%d] %d, %d,%d,%d,%d, %x,%x,%x\n",i,\
						param.stWinboxInfo.stWinBoxAttr[i].winIdx,param.stWinboxInfo.stWinBoxAttr[i].x,\
						param.stWinboxInfo.stWinBoxAttr[i].y,param.stWinboxInfo.stWinBoxAttr[i].w,\
						param.stWinboxInfo.stWinBoxAttr[i].h,param.stWinboxInfo.stWinBoxAttr[i].fill_R,\
						param.stWinboxInfo.stWinBoxAttr[i].fill_G,param.stWinboxInfo.stWinBoxAttr[i].fill_B);
				}
			}
		}break;
		case PE_PROC_DBG_KHDR_FUNC_S_PAT:
		{
			static int winbox_cnt = 0;
			short winbox_ofst[4] = {0,0,0,0};
			struct v4l2_vpq_ext_pattern_info_v2 param;
			struct v4l2_ext_vpq_cmn_data stParam;
			sscanf(command," %d %d",(int *)&func_num,&val[0]);
			stParam.version = 0;
			stParam.length = sizeof(struct v4l2_vpq_ext_pattern_info_v2);
			stParam.wid = 0;
			stParam.p_data = (unsigned char *)&param;
			memset(&param,0,sizeof(struct v4l2_vpq_ext_pattern_info_v2));
			if (val[0] == 1)
			{
				param.bOnOff = 1;
				param.eMode = V4L2_VPQ_EXT_PATTERN_WINBOX;
			}
			else if (val[0] == 2)
			{
				param.bOnOff = 1;
				param.eMode = V4L2_VPQ_EXT_PATTERN_GRADATION;
				param.stGradInfo.eGradMode = V4L2_VPQ_EXT_PATTERN_GRADATION_DIRECTION_HORIZONTAL;
			}
			else if (val[0] == 3)
			{
				param.bOnOff = 1;
				param.eMode = V4L2_VPQ_EXT_PATTERN_GRADATION;
				param.stGradInfo.eGradMode = V4L2_VPQ_EXT_PATTERN_GRADATION_DIRECTION_VERTICAL;
			}
			else
			{
				param.bOnOff = 0;
			}
			switch (winbox_cnt)
			{
				case 1:
					winbox_ofst[0] = 1920;
					break;
				case 2:
					winbox_ofst[1] = 1080;
					break;
				case 3:
					winbox_ofst[0] = 1920;
					winbox_ofst[1] = 1080;
					break;
				case 4:
					winbox_ofst[2] = 1920;
					break;
				case 5:
					winbox_ofst[1] = 1080;
					winbox_ofst[2] = 1920;
					break;
				case 6:
					winbox_ofst[3] = 1080;
					break;
				case 7:
					winbox_ofst[0] = 1920;
					winbox_ofst[3] = 1080;
					break;
				case 8:
					winbox_ofst[2] = 1920;
					winbox_ofst[3] = 1080;
					break;
				default:
					break;
			}
			param.stGradInfo.numGrad = 4;
			param.stGradInfo.stLineAttr[0].lineIdx = 0;
			param.stGradInfo.stLineAttr[0].start_R = 0;
			param.stGradInfo.stLineAttr[0].start_G = 0;
			param.stGradInfo.stLineAttr[0].start_B = 0;
			param.stGradInfo.stLineAttr[0].step_R = 1;
			param.stGradInfo.stLineAttr[0].step_G = 0;
			param.stGradInfo.stLineAttr[0].step_B = 0;
			param.stGradInfo.stLineAttr[0].strideSize = 1;
			param.stGradInfo.stLineAttr[1].lineIdx = 1;
			param.stGradInfo.stLineAttr[1].start_R = 0;
			param.stGradInfo.stLineAttr[1].start_G = 0;
			param.stGradInfo.stLineAttr[1].start_B = 0;
			param.stGradInfo.stLineAttr[1].step_R = 0;
			param.stGradInfo.stLineAttr[1].step_G = 1;
			param.stGradInfo.stLineAttr[1].step_B = 0;
			param.stGradInfo.stLineAttr[1].strideSize = 1;
			param.stGradInfo.stLineAttr[2].lineIdx = 2;
			param.stGradInfo.stLineAttr[2].start_R = 0;
			param.stGradInfo.stLineAttr[2].start_G = 0;
			param.stGradInfo.stLineAttr[2].start_B = 0;
			param.stGradInfo.stLineAttr[2].step_R = 0;
			param.stGradInfo.stLineAttr[2].step_G = 0;
			param.stGradInfo.stLineAttr[2].step_B = 1;
			param.stGradInfo.stLineAttr[2].strideSize = 1;
			param.stGradInfo.stLineAttr[3].lineIdx = 3;
			param.stGradInfo.stLineAttr[3].start_R = 0;
			param.stGradInfo.stLineAttr[3].start_G = 0;
			param.stGradInfo.stLineAttr[3].start_B = 0;
			param.stGradInfo.stLineAttr[3].step_R = 1;
			param.stGradInfo.stLineAttr[3].step_G = 1;
			param.stGradInfo.stLineAttr[3].step_B = 1;
			param.stGradInfo.stLineAttr[3].strideSize = 1;
			if (MAX_EXT_PATTERN_WINBOX >= 10)
			{
				param.stWinboxInfo.u8NumWin = 10;
				param.stWinboxInfo.stWinBoxAttr[0].winIdx = 0;
				param.stWinboxInfo.stWinBoxAttr[0].x = 0;
				param.stWinboxInfo.stWinBoxAttr[0].y = 0;
				param.stWinboxInfo.stWinBoxAttr[0].w = 1920;
				param.stWinboxInfo.stWinBoxAttr[0].h = 1080;
				param.stWinboxInfo.stWinBoxAttr[0].fill_R = 0x0;
				param.stWinboxInfo.stWinBoxAttr[0].fill_G = 0x0;
				param.stWinboxInfo.stWinBoxAttr[0].fill_B = 0x0;
				param.stWinboxInfo.stWinBoxAttr[1].winIdx = 1;
				param.stWinboxInfo.stWinBoxAttr[1].x = 1920;
				param.stWinboxInfo.stWinBoxAttr[1].y = 0;
				param.stWinboxInfo.stWinBoxAttr[1].w = 1920;
				param.stWinboxInfo.stWinBoxAttr[1].h = 1080;
				param.stWinboxInfo.stWinBoxAttr[1].fill_R = 0x155;
				param.stWinboxInfo.stWinBoxAttr[1].fill_G = 0x155;
				param.stWinboxInfo.stWinBoxAttr[1].fill_B = 0x155;
				param.stWinboxInfo.stWinBoxAttr[2].winIdx = 2;
				param.stWinboxInfo.stWinBoxAttr[2].x = 0;
				param.stWinboxInfo.stWinBoxAttr[2].y = 1080;
				param.stWinboxInfo.stWinBoxAttr[2].w = 1920;
				param.stWinboxInfo.stWinBoxAttr[2].h = 1080;
				param.stWinboxInfo.stWinBoxAttr[2].fill_R = 0x2aa;
				param.stWinboxInfo.stWinBoxAttr[2].fill_G = 0x2aa;
				param.stWinboxInfo.stWinBoxAttr[2].fill_B = 0x2aa;
				param.stWinboxInfo.stWinBoxAttr[3].winIdx = 3;
				param.stWinboxInfo.stWinBoxAttr[3].x = 1920;
				param.stWinboxInfo.stWinBoxAttr[3].y = 1080;
				param.stWinboxInfo.stWinBoxAttr[3].w = 1920;
				param.stWinboxInfo.stWinBoxAttr[3].h = 1080;
				param.stWinboxInfo.stWinBoxAttr[3].fill_R = 0x3ff;
				param.stWinboxInfo.stWinBoxAttr[3].fill_G = 0x3ff;
				param.stWinboxInfo.stWinBoxAttr[3].fill_B = 0x3ff;
				param.stWinboxInfo.stWinBoxAttr[4].winIdx = 4;
				param.stWinboxInfo.stWinBoxAttr[4].x = 100 + winbox_ofst[0];
				param.stWinboxInfo.stWinBoxAttr[4].y = 100 + winbox_ofst[1];
				param.stWinboxInfo.stWinBoxAttr[4].w = 640 + winbox_ofst[2];
				param.stWinboxInfo.stWinBoxAttr[4].h = 480 + winbox_ofst[3];
				param.stWinboxInfo.stWinBoxAttr[4].fill_R = 0x3ff;
				param.stWinboxInfo.stWinBoxAttr[4].fill_G = 0x0;
				param.stWinboxInfo.stWinBoxAttr[4].fill_B = 0x0;
				param.stWinboxInfo.stWinBoxAttr[5].winIdx = 5;
				param.stWinboxInfo.stWinBoxAttr[5].x = 200 + winbox_ofst[0];
				param.stWinboxInfo.stWinBoxAttr[5].y = 200 + winbox_ofst[1];
				param.stWinboxInfo.stWinBoxAttr[5].w = 640 + winbox_ofst[2];
				param.stWinboxInfo.stWinBoxAttr[5].h = 480 + winbox_ofst[3];
				param.stWinboxInfo.stWinBoxAttr[5].fill_R = 0x0;
				param.stWinboxInfo.stWinBoxAttr[5].fill_G = 0x3ff;
				param.stWinboxInfo.stWinBoxAttr[5].fill_B = 0x0;
				param.stWinboxInfo.stWinBoxAttr[6].winIdx = 6;
				param.stWinboxInfo.stWinBoxAttr[6].x = 300 + winbox_ofst[0];
				param.stWinboxInfo.stWinBoxAttr[6].y = 250 + winbox_ofst[1];
				param.stWinboxInfo.stWinBoxAttr[6].w = 640 + winbox_ofst[2];
				param.stWinboxInfo.stWinBoxAttr[6].h = 480 + winbox_ofst[3];
				param.stWinboxInfo.stWinBoxAttr[6].fill_R = 0x0;
				param.stWinboxInfo.stWinBoxAttr[6].fill_G = 0x0;
				param.stWinboxInfo.stWinBoxAttr[6].fill_B = 0x3ff;
				param.stWinboxInfo.stWinBoxAttr[7].winIdx = 7;
				param.stWinboxInfo.stWinBoxAttr[7].x = 400 + winbox_ofst[0];
				param.stWinboxInfo.stWinBoxAttr[7].y = 300 + winbox_ofst[1];
				param.stWinboxInfo.stWinBoxAttr[7].w = 640 + winbox_ofst[2];
				param.stWinboxInfo.stWinBoxAttr[7].h = 480 + winbox_ofst[3];
				param.stWinboxInfo.stWinBoxAttr[7].fill_R = 0x0;
				param.stWinboxInfo.stWinBoxAttr[7].fill_G = 0x3ff;
				param.stWinboxInfo.stWinBoxAttr[7].fill_B = 0x3ff;
				param.stWinboxInfo.stWinBoxAttr[8].winIdx = 8;
				param.stWinboxInfo.stWinBoxAttr[8].x = 500 + winbox_ofst[0];
				param.stWinboxInfo.stWinBoxAttr[8].y = 350 + winbox_ofst[1];
				param.stWinboxInfo.stWinBoxAttr[8].w = 640 + winbox_ofst[2];
				param.stWinboxInfo.stWinBoxAttr[8].h = 480 + winbox_ofst[3];
				param.stWinboxInfo.stWinBoxAttr[8].fill_R = 0x3ff;
				param.stWinboxInfo.stWinBoxAttr[8].fill_G = 0x0;
				param.stWinboxInfo.stWinBoxAttr[8].fill_B = 0x3ff;
				param.stWinboxInfo.stWinBoxAttr[9].winIdx = 9;
				param.stWinboxInfo.stWinBoxAttr[9].x = 600 + winbox_ofst[0];
				param.stWinboxInfo.stWinBoxAttr[9].y = 400 + winbox_ofst[1];
				param.stWinboxInfo.stWinBoxAttr[9].w = 640 + winbox_ofst[2];
				param.stWinboxInfo.stWinBoxAttr[9].h = 480 + winbox_ofst[3];
				param.stWinboxInfo.stWinBoxAttr[9].fill_R = 0x3ff;
				param.stWinboxInfo.stWinBoxAttr[9].fill_G = 0x3ff;
				param.stWinboxInfo.stWinBoxAttr[9].fill_B = 0x0;
			}
			else
			{
				param.stWinboxInfo.u8NumWin = 4;
				param.stWinboxInfo.stWinBoxAttr[0].winIdx = 0;
				param.stWinboxInfo.stWinBoxAttr[0].x = 0;
				param.stWinboxInfo.stWinBoxAttr[0].y = 0;
				param.stWinboxInfo.stWinBoxAttr[0].w = 3840;
				param.stWinboxInfo.stWinBoxAttr[0].h = 2160;
				param.stWinboxInfo.stWinBoxAttr[0].fill_R = 0x0;
				param.stWinboxInfo.stWinBoxAttr[0].fill_G = 0x0;
				param.stWinboxInfo.stWinBoxAttr[0].fill_B = 0x0;
				param.stWinboxInfo.stWinBoxAttr[1].winIdx = 1;
				param.stWinboxInfo.stWinBoxAttr[1].x = 200 + winbox_ofst[0];
				param.stWinboxInfo.stWinBoxAttr[1].y = 200 + winbox_ofst[1];
				param.stWinboxInfo.stWinBoxAttr[1].w = 640 + winbox_ofst[2];
				param.stWinboxInfo.stWinBoxAttr[1].h = 480 + winbox_ofst[3];
				param.stWinboxInfo.stWinBoxAttr[1].fill_R = 0x3ff;
				param.stWinboxInfo.stWinBoxAttr[1].fill_G = 0x0;
				param.stWinboxInfo.stWinBoxAttr[1].fill_B = 0x0;
				param.stWinboxInfo.stWinBoxAttr[2].winIdx = 2;
				param.stWinboxInfo.stWinBoxAttr[2].x = 400 + winbox_ofst[0];
				param.stWinboxInfo.stWinBoxAttr[2].y = 300 + winbox_ofst[1];
				param.stWinboxInfo.stWinBoxAttr[2].w = 640 + winbox_ofst[2];
				param.stWinboxInfo.stWinBoxAttr[2].h = 480 + winbox_ofst[3];
				param.stWinboxInfo.stWinBoxAttr[2].fill_R = 0x0;
				param.stWinboxInfo.stWinBoxAttr[2].fill_G = 0x3ff;
				param.stWinboxInfo.stWinBoxAttr[2].fill_B = 0x0;
				param.stWinboxInfo.stWinBoxAttr[3].winIdx = 3;
				param.stWinboxInfo.stWinBoxAttr[3].x = 600 + winbox_ofst[0];
				param.stWinboxInfo.stWinBoxAttr[3].y = 400 + winbox_ofst[1];
				param.stWinboxInfo.stWinBoxAttr[3].w = 640 + winbox_ofst[2];
				param.stWinboxInfo.stWinBoxAttr[3].h = 480 + winbox_ofst[3];
				param.stWinboxInfo.stWinBoxAttr[3].fill_R = 0x0;
				param.stWinboxInfo.stWinBoxAttr[3].fill_G = 0x0;
				param.stWinboxInfo.stWinBoxAttr[3].fill_B = 0x3ff;
			}
			vpq_hwrap_setextpattern(&stParam);
			if (val[0] == 1)	winbox_cnt++;
			else				winbox_cnt=0;
			if (winbox_cnt>8)	winbox_cnt=0;
		}break;
		case PE_PROC_DBG_KHDR_FUNC_G_CC:
		{
			LX_PE_HDR_CCR_T param;
			sscanf(command," %d %d",(int *)&func_num,&val[0]);
			param.win_id = val[0];
			ret = PE_HDR_GetColorCorrect(&param);
			if (ret!=RET_OK){
				printk("[%s,%d]PE_HDR_GetColorCorrect() error\n", __F__, __L__);
				break;
			}
			printk("[CC][wid:%d]%04x,%04x|%x,%x,%x,%x|%08x,%08x,%08x,%08x|%08x,%08x,%08x,%08x\n", \
				param.win_id,param.data[0],param.data[1],\
				param.data[2],param.data[3],param.data[4],param.data[5],\
				param.data[6],param.data[7],param.data[12],param.data[13],\
				param.data[14],param.data[15],param.data[20],param.data[21]);
		}break;
		case PE_PROC_DBG_KHDR_FUNC_S_CC:
		{
			LX_PE_HDR_CCR_T param;
			sscanf(command," %d %d %d",(int *)&func_num,&val[0],&val[1]);
			memset(&param,0,sizeof(LX_PE_HDR_CCR_T));
			param.win_id = val[0];
			if (val[1]==1)
			{
				param.data[0]  = 0x3ff;//hue
				param.data[1]  = 0x3ff;//sat
				param.data[2]  = 1;
				param.data[3]  = 0;
				param.data[4]  = 0;
				param.data[5]  = 0;
				param.data[6]  = 0x00000000;
				param.data[7]  = 0x24920040;
				param.data[8]  = 0x49240080;
				param.data[9]  = 0x6DB60080;
				param.data[10] = 0x92480080;
				param.data[11] = 0xB6DA0080;
				param.data[12] = 0xDB6C0080;
				param.data[13] = 0xFFFF0080;
				param.data[14] = 0x00000080;
				param.data[15] = 0x24920080;
				param.data[16] = 0x49240080;
				param.data[17] = 0x6DB60080;
				param.data[18] = 0x92480080;
				param.data[19] = 0xB6DA0080;
				param.data[20] = 0xDB6C0040;
				param.data[21] = 0xFFFF0000;
			}
			ret = PE_HDR_SetColorCorrect(&param);
			if (ret!=RET_OK){
				printk("[%s,%d]PE_HDR_SetColorCorrect() error\n", __F__, __L__);
				break;
			}
			printk("[CC][wid:%d]%04x,%04x|%x,%x,%x,%x|%08x,%08x,%08x,%08x|%08x,%08x,%08x,%08x\n", \
				param.win_id,param.data[0],param.data[1],\
				param.data[2],param.data[3],param.data[4],param.data[5],\
				param.data[6],param.data[7],param.data[12],param.data[13],\
				param.data[14],param.data[15],param.data[20],param.data[21]);
		}break;
		case PE_PROC_DBG_KHDR_FUNC_G_EOTF:
		{
			LX_PE_HDR_EOTF_LUT_T param;
			UINT32 *p_lut_data = NULL;
			sscanf(command," %d %d %d %d",(int *)&func_num,&val[0],&val[1],&val[2]);
			if (val[2]>1023)	val[2] = 1023;
			if (val[1]>val[2])	val[1] = val[2];
			p_lut_data = (UINT32 *)OS_Malloc(sizeof(UINT32)*1024);
			if (!p_lut_data)	{printk("p_lut_data is null\n");break;}
			param.win_id = val[0];
			param.oper = 0;
			param.size = 1024;
			param.data = (UINT32 *)p_lut_data;
			ret = PE_HDR_GetEotfLut(&param);
			if (ret==RET_OK){
				for (i=val[1]; i<=val[2]; i++)	printk("[EOTF][%4d] 0x%08x\n",i,p_lut_data[i]);
			}
			if (p_lut_data)	{OS_Free(p_lut_data);}
		}break;
		case PE_PROC_DBG_KHDR_FUNC_S_EOTF:
		{
			sscanf(command," %d %d %d",(int *)&func_num,&val[0],&val[1]);
			ret = KWRAP_PE_HDR_DBG_SetEotfLut(val[0],val[1]);
			if (ret!=RET_OK){
				printk("[%s,%d]KWRAP_PE_HDR_DBG_SetEotfLut() error\n", __F__, __L__);
				break;
			}
			printk("[EOTF][wid:%d]%d\n",val[0],val[1]);
		}break;
		case PE_PROC_DBG_KHDR_FUNC_G_OETF:
		{
			LX_PE_HDR_OETF_LUT_T param;
			UINT32 *p_lut_data = NULL;
			sscanf(command," %d %d %d %d",(int *)&func_num,&val[0],&val[1],&val[2]);
			if (val[2]>1023)	val[2] = 1023;
			if (val[1]>val[2])	val[1] = val[2];
			p_lut_data = (UINT32 *)OS_Malloc(sizeof(UINT32)*1024);
			if (!p_lut_data)	{printk("p_lut_data is null\n");break;}
			param.win_id = val[0];
			param.oper = 0;
			param.size = 1024;
			param.data = (UINT32 *)p_lut_data;
			ret = PE_HDR_GetOetfLut(&param);
			if (ret==RET_OK){
				for (i=val[1]; i<=val[2]; i++)	printk("[OETF][%4d] 0x%08x\n",i,p_lut_data[i]);
			}
			if (p_lut_data)	{OS_Free(p_lut_data);}
		}break;
		case PE_PROC_DBG_KHDR_FUNC_S_OETF:
		{
			sscanf(command," %d %d %d",(int *)&func_num,&val[0],&val[1]);
			ret = KWRAP_PE_HDR_DBG_SetOetfLut(val[0],val[1]);
			if (ret!=RET_OK){
				printk("[%s,%d]KWRAP_PE_HDR_DBG_SetOetfLut() error\n", __F__, __L__);
				break;
			}
			printk("[OETF][wid:%d]%d\n",val[0],val[1]);
		}break;
		default:
		{
			printk("invalid func numner passed from proc command\n");
		}break;
	}
	return;
}

int pe_proc_dbg_printmisctable(int func_num,int *cmd,int size,struct seq_file *m)
{
	int ret = RET_OK;
	unsigned int next_step=0, fn_call_cnt=0;
	LX_PE_ETC_TBL_T tbl;
	int use_printk = 1;
	tbl.data = NULL;

#define PE_PROC_DBG_PRINT_START		"START_OF_PRINT"
#define PE_PROC_DBG_PRINT_RESERVED	"RESERVED"
#define PE_PROC_DBG_PRINT_END		"END_OF_PRINT"
#define PE_PROC_DBG_PRINT_EXIT		"EXIT_OF_PRINT"
#define PE_PROC_DBG_CONTINUE		0
#define PE_PROC_DBG_BREAK			1
#define PE_PROC_DBG_EXIT			2
#define PE_PROC_DBG_FTN_CALL_MAX	256
#define PE_PROC_DBG_STR_MAX_SIZE	128
#define PE_PROC_DBG_TBL_DFL_SIZE	1023

	if (m==NULL)	use_printk = 1;
	else			use_printk = 0;

	if (!cmd)
	{
		if (use_printk == 1)	printk("[%s,%d]cmd null\n", __F__, __L__);
		else					seq_printf(m, "[%s,%d]cmd null\n", __F__, __L__);
		return 0;
	}
	if (size > PE_PROC_DBG_STR_MAX_SIZE)
	{
		if (use_printk == 1)	printk("[%s,%d]size(%d) wrong\n", __F__, __L__, size);
		else					seq_printf(m, "[%s,%d]size(%d) wrong\n", __F__, __L__, size);
		return 0;
	}

	do {
		next_step = PE_PROC_DBG_EXIT;
		tbl.func_num = func_num;
		tbl.oper = 0;
		tbl.size = PE_PROC_DBG_TBL_DFL_SIZE;
		tbl.data = (UINT32 *)OS_Malloc(sizeof(char)*PE_PROC_DBG_STR_MAX_SIZE);
		if (!tbl.data)
		{
			if (use_printk == 1)	printk("[%s,%d]malloc fail\n", __F__, __L__);
			else					seq_printf(m, "[%s,%d]malloc fail\n", __F__, __L__);
			break;
		}
		do {
			memcpy(tbl.data,cmd,size);
			ret = PE_ETC_GetMiscTbl(&tbl);
			if (ret!=RET_OK){
				if (use_printk == 1)
				{
					printk("[%s,%d]PE_ETC_GetMiscTbl() error\n", __F__, __L__);
				}
				else
				{
					seq_printf(m, "[%s,%d]PE_ETC_GetMiscTbl() error\n", __F__, __L__);
				}
				break;
			}
			if (!strcmp((char *)(tbl.data), PE_PROC_DBG_PRINT_START))
			{
				next_step = PE_PROC_DBG_CONTINUE;
			}
			else if (!strcmp((char *)(tbl.data), PE_PROC_DBG_PRINT_RESERVED))
			{
				next_step = PE_PROC_DBG_CONTINUE;
			}
			else if (!strcmp((char *)(tbl.data), PE_PROC_DBG_PRINT_END))
			{
				next_step = PE_PROC_DBG_BREAK;
			}
			else if (!strcmp((char *)(tbl.data), PE_PROC_DBG_PRINT_EXIT))
			{
				next_step = PE_PROC_DBG_EXIT;
			}
			else
			{
				if (use_printk == 1)
				{
					printk("%s", (char *)(tbl.data));
				}
				else
				{
					seq_printf(m, "%s", (char *)(tbl.data));
				}
				next_step = PE_PROC_DBG_CONTINUE;
			}
			fn_call_cnt++;
			tbl.oper++;
		} while ((next_step==PE_PROC_DBG_CONTINUE)&&(fn_call_cnt<PE_PROC_DBG_FTN_CALL_MAX));
		ret = (next_step==PE_PROC_DBG_EXIT)? RET_ERROR:RET_OK;
	} while (0);

	if (tbl.data)
		OS_Free(tbl.data);

	return ret;
}

static int pe_proc_dbg_getwinid (UINT32 wid)
{
	LX_PE_WIN_ID win_id;

	if (wid==0xa)
		win_id = LX_PE_WIN_ALL;
	else if (wid==0x1)
		win_id = LX_PE_WIN_1;
	#ifdef PE_EXTEND_WINID
	else if (wid==0x2)
		win_id = LX_PE_WIN_2;
	else if (wid==0x3)
		win_id = LX_PE_WIN_3;
	#endif
	else
		win_id = LX_PE_WIN_0;

	return (UINT32)win_id;
}

static void pe_proc_dbg_showdisplayinfo(LX_PE_INF_DISPLAY_T *info)
{
	printk("disp[wid:%d]\n"\
		"src:%s, fmt:%s (h:%d, v:%d), fr:%s(%d)\n"\
		"scan:%s, cstd:%s, hdmi:%s\n"\
		"scart:%s, dtv:%s, hdd:%s\n"\
		"in_win:%d,%d,%d,%d, out_win:%d,%d,%d,%d, af:%d, mw:%d, sm:%d\n"\
		"mode: rev,oled,cm,vr,420,orbit,dsc:%d,%d,%d,%d,%d,%d,%d\n", \
		info->win_id, \
		PE_DBG_SRC_TYPE_TO_STR(info->src_type), \
		PE_DBG_FMT_TYPE_TO_STR(info->fmt_type), \
		info->in_h_size, info->in_v_size, \
		PE_DBG_FR_TYPE_TO_STR(info->fr_type), info->in_f_rate, \
		PE_DBG_SCAN_TYPE_TO_STR(info->scan_type), \
		PE_DBG_CSTD_TYPE_TO_STR(info->cstd_type), \
		PE_DBG_HDMI_TYPE_TO_STR(info->hdmi_type), \
		PE_DBG_SCART_TYPE_TO_STR(info->scart_type), \
		PE_DBG_DTV_TYPE_TO_STR(info->dtv_type), \
		PE_DBG_HDD_TYPE_TO_STR(info->hdd_type), \
		info->in_win.x_ofst, info->in_win.y_ofst, \
		info->in_win.h_size, info->in_win.v_size, \
		info->out_win.x_ofst, info->out_win.y_ofst, \
		info->out_win.h_size, info->out_win.v_size, \
		info->act_fmt,info->mul_win, info->sub_mode, \
		info->mode.is_reverse, info->mode.is_oled,\
		info->mode.is_colmetry, info->mode.is_vr, info->mode.is_420, info->mode.is_orbit, info->mode.is_dsc);
	return;
}

void pe_proc_ioct_blocking(char *command)
{
	UINT32 val[2], i;

	if (command == NULL)
	{
		printk("ioctl blockiing\n");
		printk("usage : echo [bit(0~31)] [1,0] > %s\n",PE_PROC_IOC_BLOK_PATH);
		printk("eg. echo 3 1 > %s\n",PE_PROC_IOC_BLOK_PATH);
		printk("bit(set) : [00]cmn,[01]pe,[02]be,[03]hdr,[04]dovi,..\n");
		printk("bit(get) : [31]cmn,[30]pe,[29]be,[28]hdr,[27]dovi,..\n");
		for (i=0; i<32; i++)
		{
			printk("%02d(%x) ",i,v4l2_vpq_get_ioctl_block(i));
			if (i==15)	printk("\n");
		}
		printk("usage : echo 98 [1,0] > %s\n",PE_PROC_IOC_BLOK_PATH);
		printk("eg. echo 98 1 > %s\n",PE_PROC_IOC_BLOK_PATH);
		printk("pattern:%d\n",v4l2_vpq_get_ioctl_block(98));
		printk("usage : echo 99 [1,0] > %s\n",PE_PROC_IOC_BLOK_PATH);
		printk("eg. echo 99 1 > %s\n",PE_PROC_IOC_BLOK_PATH);
		printk("bypass:%d\n",v4l2_vpq_get_ioctl_block(99));
		printk("\n");
	}
	else
	{
		sscanf(command," %d %d",&val[0],&val[1]);
		v4l2_vpq_set_ioctl_block(val[0],val[1]);
	}

	return;
}

int pe_proc_show_status(struct seq_file *m)
{
	int cmd,size;
	if (!m)	return 0;

	seq_printf(m, "V4L2_CID_EXT_LED_BASE   : 0x%08x\n",V4L2_CID_EXT_LED_BASE);
	seq_printf(m, "V4L2_CID_EXT_MEMC_BASE  : 0x%08x\n",V4L2_CID_EXT_MEMC_BASE);
	seq_printf(m, "V4L2_CID_EXT_HDR_BASE   : 0x%08x\n",V4L2_CID_EXT_HDR_BASE);
	seq_printf(m, "V4L2_CID_EXT_DOLBY_BASE : 0x%08x\n",V4L2_CID_EXT_DOLBY_BASE);
	seq_printf(m, "V4L2_CID_EXT_VPQ_BASE   : 0x%08x\n",V4L2_CID_EXT_VPQ_BASE);

	size = (int)(sizeof(int));

	seq_printf(m, "---- pe trace0 ----\n");
	cmd = 0;
	pe_proc_dbg_printmisctable(9,&cmd,size,m);

	seq_printf(m, "---- pe trace1 ----\n");
	cmd = 1;
	pe_proc_dbg_printmisctable(9,&cmd,size,m);

	seq_printf(m, "---- pe trace2 ----\n");
	cmd = 2;
	pe_proc_dbg_printmisctable(9,&cmd,size,m);

	seq_printf(m, "---- pe trace3 ----\n");
	cmd = 3;
	pe_proc_dbg_printmisctable(9,&cmd,size,m);

	seq_printf(m, "---- pe info ----\n");
	cmd = 1;
	pe_proc_dbg_printmisctable(2,&cmd,size,m);

	seq_printf(m, "---- hdr trace0 ----\n");
	cmd = 0;
	pe_proc_dbg_printmisctable(13,&cmd,size,m);

	seq_printf(m, "---- hdr trace1 ----\n");
	cmd = 1;
	pe_proc_dbg_printmisctable(13,&cmd,size,m);

	seq_printf(m, "---- hdr csc ----\n");
	cmd = 1;
	pe_proc_dbg_printmisctable(11,&cmd,size,m);

	return 0;
}

