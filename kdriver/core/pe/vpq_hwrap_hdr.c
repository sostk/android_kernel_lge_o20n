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
#include "pe_hdr.h"
#include "pe_kwrap.h"
#include "de_kapi.h"
#include "vpq_hwrap.h"
#include "vpq_hwrap_hdr.h"

/*----------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------*/
#define VPQ_HWRAP_HDR_USE_RESTORED_DATA

/*----------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------*/
/* 10000 to 4096 */
#define VPQ_HWRAP_10000_TO_4K(_x)	(((_x)<<12)/10000)
/* 4096 to 10000 */
#define VPQ_HWRAP_4K_TO_10000(_x)	(((_x)*10000)/4096)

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
static int _g_vpq_hwrap_hdr_func_en = 0;

static struct v4l2_ext_hdr_tonemap _g_vpq_hwrap_tonemap;
static short _g_vpq_hwrap_gamutmatrixpre[9] = {0xff,};
static short _g_vpq_hwrap_gamutmatrixpre1[9] = {0xff,};
static unsigned int _g_vpq_hwrap_ygain[33];

/*============================================================================
	Implementation Group
============================================================================*/
int vpq_hwrap_sethdrfunctionenable(int enable)
{
	_g_vpq_hwrap_hdr_func_en = enable;
	return 0;
}

int vpq_hwrap_gethdrfunctionenable(void)
{
	return _g_vpq_hwrap_hdr_func_en;
}

int vpq_hwrap_sethdrinvgamma(unsigned int *p_param)
{
	int ret = RET_OK;
	LX_PE_HDR_GAMMA_EN_T param;

	VPQ_HWRAP_CHECK_CODE(!p_param,return RET_ERROR,"Error. p_param is null.\n");

	param.win_id = LX_PE_WIN_0;
	param.data[0] = (*p_param)? 1:0;
	PE_PRINT_VPQ_HDR("id:%d,en:%d\n",param.win_id,param.data[0]);

	ret = PE_HDR_SetGammaEn(&param);
	VPQ_HWRAP_CHECK_CODE(ret!=RET_OK,return ret,"Error. PE_HDR_SetGammaEn()\n");

	return ret;
}
int vpq_hwrap_gethdrinvgamma(unsigned int *p_param)
{
	int ret = RET_OK;
	LX_PE_HDR_GAMMA_EN_T param;

	VPQ_HWRAP_CHECK_CODE(!p_param,return RET_ERROR,"Error. p_param is null.\n");

	param.win_id = LX_PE_WIN_0;

	ret = PE_HDR_GetGammaEn(&param);
	VPQ_HWRAP_CHECK_CODE(ret!=RET_OK,return ret,"Error. PE_HDR_SetGammaEn()\n");

	*p_param = param.data[0];
	PE_PRINT_VPQ_HDR("id:%d,en:%d\n",param.win_id,*p_param);

	return ret;
}

int vpq_hwrap_sethdrtonemap(struct v4l2_ext_vpq_cmn_data *p_param)
{
	int ret = RET_OK;
	struct v4l2_ext_hdr_tonemap *p_ctrl;
	LX_PE_HDR_TONEMAP_LUT_T hdr_param;
	UINT32 i, lut_unit=66, type;
	UINT32 lut_data[198];
	LX_PE_HDR_MODE_INFO_T hdr_info;
	LX_PE_HDR_OP_MD_T *hdr_info_op;

	VPQ_HWRAP_CHECK_CODE(!p_param,return RET_ERROR,"Error. p_param is null.\n");
	VPQ_HWRAP_CHECK_CODE(!p_param->p_data,return RET_ERROR,"Error. p_param->p_data is null.\n");

	p_ctrl = (struct v4l2_ext_hdr_tonemap *)p_param->p_data;

	PE_PRINT_VPQ_HDR("v:%d,l:%d,wid:%d, hm:%d\n",p_param->version,p_param->length,p_param->wid,p_ctrl->hdr_mode);

	hdr_info.win_id = p_param->wid;
	type = PE_KWRAP_HDR_MI_HDRTONE;
	hdr_info_op = (LX_PE_HDR_OP_MD_T *)&hdr_info.data[0];

	if (p_ctrl->hdr_mode == V4L2_EXT_HDR_MODE_DOLBY)			hdr_info_op->hdrtone = LX_HDR_TYPE_DOLBY;
	else if (p_ctrl->hdr_mode == V4L2_EXT_HDR_MODE_HDR10)		hdr_info_op->hdrtone = LX_HDR_TYPE_HDR10;
	else if (p_ctrl->hdr_mode == V4L2_EXT_HDR_MODE_HLG)			hdr_info_op->hdrtone = LX_HDR_TYPE_HLG;
	else if (p_ctrl->hdr_mode == V4L2_EXT_HDR_MODE_TECHNICOLOR)	hdr_info_op->hdrtone = LX_HDR_TYPE_TECHNICOLOR;
	else if (p_ctrl->hdr_mode == V4L2_EXT_HDR_MODE_HDREFFECT)	hdr_info_op->hdrtone = LX_HDR_TYPE_SDR2HDR;
	else														hdr_info_op->hdrtone = LX_HDR_TYPE_OFF;

	PE_PRINT_VPQ_HDR("OpMd[%d] type:%x, hdrtone:%d -> %d\n",hdr_info.win_id,type,p_ctrl->hdr_mode,hdr_info_op->hdrtone);

	ret = KWRAP_PE_HDR_SetOpModeInfo(type,&hdr_info);
	VPQ_HWRAP_CHECK_CODE(ret!=RET_OK,return ret,"Error. KWRAP_PE_HDR_SetOpModeInfo()\n");

	//hdr_param.data = NULL;
	do {
		hdr_param.win_id = p_param->wid;
		hdr_param.oper = 0x1000|(p_param->version<<8)|hdr_info_op->hdrtone;
		hdr_param.size = 198;
		//hdr_param.data = (UINT32 *)OS_Malloc(sizeof(UINT32)*hdr_param.size);
		hdr_param.data = (UINT32 *)lut_data;
		for (i=0; i<lut_unit; i++)
		{
			hdr_param.data[i]            = p_ctrl->r_data[i];
			hdr_param.data[i+lut_unit]   = p_ctrl->g_data[i];
			hdr_param.data[i+lut_unit*2] = p_ctrl->b_data[i];
		}
		PE_PRINT_VPQ_HDR("wid:%d, o:%x,s:%d, r:%x,%x,%x,%x, %x,%x,%x,%x\n",\
			hdr_param.win_id,hdr_param.oper,hdr_param.size,\
			hdr_param.data[0],hdr_param.data[1],hdr_param.data[31],hdr_param.data[32],\
			hdr_param.data[33],hdr_param.data[34],hdr_param.data[64],hdr_param.data[65]);
		PE_PRINT_VPQ_HDR("b:%x,%x,%x,%x, %x,%x,%x,%x\n",\
			hdr_param.data[0+132],hdr_param.data[1+132],hdr_param.data[31+132],hdr_param.data[32+132],\
			hdr_param.data[33+132],hdr_param.data[34+132],hdr_param.data[64+132],hdr_param.data[65+132]);
		ret = PE_HDR_SetHdrTonemapLut(&hdr_param);
		VPQ_HWRAP_CHECK_CODE(ret!=RET_OK,break,"Error. PE_HDR_SetHdrTonemapLut()\n");
	} while(0);
	//if (hdr_param.data)	{OS_Free(hdr_param.data);}

	_g_vpq_hwrap_tonemap.hdr_mode = p_ctrl->hdr_mode;
	for (i=0; i<lut_unit; i++)
	{
		_g_vpq_hwrap_tonemap.r_data[i] = p_ctrl->r_data[i];
		_g_vpq_hwrap_tonemap.g_data[i] = p_ctrl->g_data[i];
		_g_vpq_hwrap_tonemap.b_data[i] = p_ctrl->b_data[i];
	}

	return ret;
}

int vpq_hwrap_gethdrtonemap(struct v4l2_ext_vpq_cmn_data *p_param)
{
	int ret = RET_OK;
	struct v4l2_ext_hdr_tonemap *p_ctrl;
	UINT32 i, lut_unit=66;
	//LX_PE_HDR_TONEMAP_LUT_T hdr_param;
	//UINT32 lut_data[198];
	//LX_PE_HDR_MODE_INFO_T hdr_info;
	//LX_PE_HDR_OP_MD_T *hdr_info_op;

	VPQ_HWRAP_CHECK_CODE(!p_param,return RET_ERROR,"Error. p_param is null.\n");
	VPQ_HWRAP_CHECK_CODE(!p_param->p_data,return RET_ERROR,"Error. p_param->p_data is null.\n");

	p_ctrl = (struct v4l2_ext_hdr_tonemap *)p_param->p_data;

	PE_PRINT_VPQ_HDR("v:%d,l:%d,wid:%d, hm:%d\n",p_param->version,p_param->length,p_param->wid,p_ctrl->hdr_mode);

	#ifdef VPQ_HWRAP_HDR_USE_RESTORED_DATA
	p_ctrl->hdr_mode = _g_vpq_hwrap_tonemap.hdr_mode;
	for (i=0; i<lut_unit; i++)
	{
		p_ctrl->r_data[i] = _g_vpq_hwrap_tonemap.r_data[i];
		p_ctrl->g_data[i] = _g_vpq_hwrap_tonemap.g_data[i];
		p_ctrl->b_data[i] = _g_vpq_hwrap_tonemap.b_data[i];
	}
	#else
	hdr_info.win_id = p_param->wid;

	ret = KWRAP_PE_HDR_GetModeInfo(&hdr_info);
	VPQ_HWRAP_CHECK_CODE(ret!=RET_OK,return ret,"Error. KWRAP_PE_HDR_GetModeInfo()\n");

	hdr_info_op = (LX_PE_HDR_OP_MD_T *)&hdr_info.data[0];

	if (hdr_info_op->hdrtone == LX_HDR_TYPE_DOLBY)				p_ctrl->hdr_mode = V4L2_EXT_HDR_MODE_DOLBY;
	else if (hdr_info_op->hdrtone == LX_HDR_TYPE_HDR10)			p_ctrl->hdr_mode = V4L2_EXT_HDR_MODE_HDR10;
	else if (hdr_info_op->hdrtone == LX_HDR_TYPE_HLG)			p_ctrl->hdr_mode = V4L2_EXT_HDR_MODE_HLG;
	else if (hdr_info_op->hdrtone == LX_HDR_TYPE_TECHNICOLOR)	p_ctrl->hdr_mode = V4L2_EXT_HDR_MODE_TECHNICOLOR;
	else if (hdr_info_op->hdrtone == LX_HDR_TYPE_SDR2HDR)		p_ctrl->hdr_mode = V4L2_EXT_HDR_MODE_HDREFFECT;
	else														p_ctrl->hdr_mode = V4L2_EXT_HDR_MODE_SDR;

	PE_PRINT_VPQ_HDR("OpMd[%d] hdrtone:%d -> %d\n",hdr_info.win_id,hdr_info_op->hdrtone,p_ctrl->hdr_mode);

	//hdr_param.data = NULL;
	do {
		hdr_param.win_id = p_param->wid;
		hdr_param.oper = 0x2000|(p_param->version<<8)|hdr_info_op->hdrtone;
		hdr_param.size = 198;
		//hdr_param.data = (UINT32 *)OS_Malloc(sizeof(UINT32)*hdr_param.size);
		hdr_param.data = (UINT32 *)lut_data;
		ret = PE_HDR_GetHdrTonemapLut(&hdr_param);
		VPQ_HWRAP_CHECK_CODE(ret!=RET_OK,break,"Error. PE_HDR_GetHdrTonemapLut()\n");
		lut_unit = 66;
		for (i=0; i<lut_unit; i++)
		{
			p_ctrl->r_data[i] = hdr_param.data[i];
			p_ctrl->g_data[i] = hdr_param.data[i+lut_unit];
			p_ctrl->b_data[i] = hdr_param.data[i+lut_unit*2];
		}
		PE_PRINT_VPQ_HDR("wid:%d, o:%x,s:%d, r:%x,%x,%x,%x, %x,%x,%x,%x\n",\
			hdr_param.win_id,hdr_param.oper,hdr_param.size,\
			hdr_param.data[0],hdr_param.data[1],hdr_param.data[31],hdr_param.data[32],\
			hdr_param.data[33],hdr_param.data[34],hdr_param.data[64],hdr_param.data[65]);
		PE_PRINT_VPQ_HDR("b:%x,%x,%x,%x, %x,%x,%x,%x\n",\
			hdr_param.data[0+132],hdr_param.data[1+132],hdr_param.data[31+132],hdr_param.data[32+132],\
			hdr_param.data[33+132],hdr_param.data[34+132],hdr_param.data[64+132],hdr_param.data[65+132]);
	} while(0);
	//if (hdr_param.data)	{OS_Free(hdr_param.data);}
	#endif

	return ret;
}

int vpq_hwrap_gethdrpicinfo(struct v4l2_ext_vpq_cmn_data *p_param)
{
	int ret = RET_OK;
	LX_PE_HDR_HISTO_INFO_T param;

	VPQ_HWRAP_CHECK_CODE(!p_param,return RET_ERROR,"Error. p_param is null.\n");
	VPQ_HWRAP_CHECK_CODE(!p_param->p_data,return RET_ERROR,"Error. p_param->p_data is null.\n");

	PE_PRINT_VPQ_HDR("v:%d,l:%d,wid:%d\n",p_param->version,p_param->length,p_param->wid);

	param.win_id = p_param->wid;

	ret = PE_HDR_GetHistoInfo(&param);
	VPQ_HWRAP_CHECK_CODE(ret!=RET_OK,return ret,"Error. PE_HDR_GetHistoInfo()\n");

	memcpy(p_param->p_data, param.status, p_param->length);

	PE_PRINT_VPQ_HDR("wid:%d, d:%d,%d,%d,%d,%d,%d\n",\
		p_param->version,param.status[0],param.status[1],param.status[2],\
		param.status[3],param.status[4],param.status[5]);

	return ret;
}

int vpq_hwrap_sethdreotf(struct v4l2_ext_vpq_cmn_data *p_param)
{
	int ret = RET_OK;
	LX_PE_HDR_EOTF_LUT_T param;

	VPQ_HWRAP_CHECK_CODE(!p_param,return RET_ERROR,"Error. p_param is null.\n");
	VPQ_HWRAP_CHECK_CODE(!p_param->p_data,return RET_ERROR,"Error. p_param->p_data is null.\n");

	PE_PRINT_VPQ_HDR("v:%d,l:%d,wid:%d\n",p_param->version,p_param->length,p_param->wid);

	param.win_id = p_param->wid;
	param.oper = 0;
	param.size = 1024;
	param.data = (UINT32 *)p_param->p_data;

	PE_PRINT_VPQ_HDR("wid:%d,o:%d,s:%d, d:%x,%x,%x,%x,%x,%x\n",\
		param.win_id,param.oper,param.size,param.data[0],param.data[1],\
		param.data[2],param.data[3],param.data[4],param.data[5]);

	ret = PE_HDR_SetEotfLut(&param);
	VPQ_HWRAP_CHECK_CODE(ret!=RET_OK,return ret,"Error. PE_HDR_SetEotfLut()\n");

	return ret;
}
int vpq_hwrap_gethdreotf(struct v4l2_ext_vpq_cmn_data *p_param)
{
	int ret = RET_OK;
	LX_PE_HDR_EOTF_LUT_T param;

	VPQ_HWRAP_CHECK_CODE(!p_param,return RET_ERROR,"Error. p_param is null.\n");
	VPQ_HWRAP_CHECK_CODE(!p_param->p_data,return RET_ERROR,"Error. p_param->p_data is null.\n");

	PE_PRINT_VPQ_HDR("v:%d,l:%d,wid:%d\n",p_param->version,p_param->length,p_param->wid);

	param.win_id = p_param->wid;
	param.oper = 0;
	param.size = 1024;
	param.data = (UINT32 *)p_param->p_data;

	ret = PE_HDR_GetEotfLut(&param);
	VPQ_HWRAP_CHECK_CODE(ret!=RET_OK,return ret,"Error. PE_HDR_GetEotfLut()\n");

	PE_PRINT_VPQ_HDR("wid:%d,o:%d,s:%d, d:%x,%x,%x,%x,%x,%x\n",\
		param.win_id,param.oper,param.size,param.data[0],param.data[1],\
		param.data[2],param.data[3],param.data[4],param.data[5]);

	return ret;
}

int vpq_hwrap_sethdrlowlevellut(struct v4l2_ext_vpq_cmn_data *p_param)
{
	int ret = RET_OK;
	UINT32 i;
	LX_PE_HDR_LLLUT_T *p_data;
	LX_PE_HDR_LLLUT_T param;

	VPQ_HWRAP_CHECK_CODE(!p_param,return RET_ERROR,"Error. p_param is null.\n");
	VPQ_HWRAP_CHECK_CODE(!p_param->p_data,return RET_ERROR,"Error. p_param->p_data is null.\n");

	PE_PRINT_VPQ_HDR("v:%d,l:%d,wid:%d\n",p_param->version,p_param->length,p_param->wid);

	p_data = (LX_PE_HDR_LLLUT_T *)p_param->p_data;

	param.win_id = p_param->wid;
	param.lllut_en = p_data->lllut_en;
	param.lllut_csc_en = p_data->lllut_csc_en;
	for (i=0;i<128;i++)
	{
		param.lllut_r[i] = p_data->lllut_r[i];
		param.lllut_g[i] = p_data->lllut_g[i];
		param.lllut_b[i] = p_data->lllut_b[i];
	}
	/* 20190814, RGB to GBR, such as pcc */
	param.matrix[0] = (short)VPQ_HWRAP_10000_TO_4K(p_data->matrix[4]);
	param.matrix[1] = (short)VPQ_HWRAP_10000_TO_4K(p_data->matrix[5]);
	param.matrix[2] = (short)VPQ_HWRAP_10000_TO_4K(p_data->matrix[3]);
	param.matrix[3] = (short)VPQ_HWRAP_10000_TO_4K(p_data->matrix[7]);
	param.matrix[4] = (short)VPQ_HWRAP_10000_TO_4K(p_data->matrix[8]);
	param.matrix[5] = (short)VPQ_HWRAP_10000_TO_4K(p_data->matrix[6]);
	param.matrix[6] = (short)VPQ_HWRAP_10000_TO_4K(p_data->matrix[1]);
	param.matrix[7] = (short)VPQ_HWRAP_10000_TO_4K(p_data->matrix[2]);
	param.matrix[8] = (short)VPQ_HWRAP_10000_TO_4K(p_data->matrix[0]);
	/*************************************/
	param.blend_in_sel = p_data->blend_in_sel;
	param.r2y_matrix[0] = (short)VPQ_HWRAP_10000_TO_4K(p_data->r2y_matrix[0]);
	param.r2y_matrix[1] = (short)VPQ_HWRAP_10000_TO_4K(p_data->r2y_matrix[1]);
	param.r2y_matrix[2] = (short)VPQ_HWRAP_10000_TO_4K(p_data->r2y_matrix[2]);
	for (i=0;i<6;i++)
	{
		param.blend_lut_x[i] = p_data->blend_lut_x[i];
		param.blend_lut_y[i] = p_data->blend_lut_y[i];
	}
	param.hue_gain = p_data->hue_gain;
	param.sat_gain = p_data->sat_gain;

	PE_PRINT_VPQ_HDR("wid:%d, en:%d,%d, rgb:%x,%x,%x,%x|%x,%x,%x,%x|%x,%x,%x,%x, mtx:%x,%x,%x, sel:%d, r2y:%x,%x,%x, xy:%x,%x,%x,%x|%x,%x,%x,%x, hs:%x,%x\n",\
		param.win_id,\
		param.lllut_en,param.lllut_csc_en,\
		param.lllut_r[0],param.lllut_r[1],param.lllut_r[126],param.lllut_r[127],\
		param.lllut_g[0],param.lllut_g[1],param.lllut_g[126],param.lllut_g[127],\
		param.lllut_b[0],param.lllut_b[1],param.lllut_b[126],param.lllut_b[127],\
		param.matrix[0],param.matrix[1],param.matrix[2],
		param.blend_in_sel,\
		param.r2y_matrix[0],param.r2y_matrix[1],param.r2y_matrix[2],\
		param.blend_lut_x[0],param.blend_lut_x[1],param.blend_lut_x[4],param.blend_lut_x[5],\
		param.blend_lut_y[0],param.blend_lut_y[1],param.blend_lut_y[4],param.blend_lut_y[5],\
		param.hue_gain,param.sat_gain);

	ret = PE_HDR_SetLowLevelLut(&param);
	VPQ_HWRAP_CHECK_CODE(ret!=RET_OK,return ret,"Error. PE_HDR_SetLowLevelLut()\n");

	return ret;
}

int vpq_hwrap_sethdrcolorcorrection(struct v4l2_ext_vpq_cmn_data *p_param)
{
	int ret = RET_OK;
	struct v4l2_ext_hdr_color_correction *p_data;
	LX_PE_HDR_CCR_T param;

	VPQ_HWRAP_CHECK_CODE(!p_param,return RET_ERROR,"Error. p_param is null.\n");
	VPQ_HWRAP_CHECK_CODE(!p_param->p_data,return RET_ERROR,"Error. p_param->p_data is null.\n");

	PE_PRINT_VPQ_HDR("v:%d,l:%d,wid:%d\n",p_param->version,p_param->length,p_param->wid);

	p_data = (struct v4l2_ext_hdr_color_correction *)p_param->p_data;

	param.win_id = p_param->wid;

	param.data[0]  = p_data->hue_blend;
	param.data[1]  = p_data->sat_blend;
	param.data[2]  = 1;//reg_out_sgain_sel
	param.data[3]  = 0;//reg_out_lgain_sel
	param.data[4]  = 0;//reg_inp_s_sel, 0->1, 20170905,TVPQ Req. 1->0, 20170920,TVPQ Req.
	param.data[5]  = 0;//reg_inp_l_sel
	//param.data[6]~param.data[13]  -> l_gain [31:16]x,[7:0]y
	param.data[6]  = (p_data->l_gain_x[0]<<16)|(p_data->l_gain_y[0]&0xffff);
	param.data[7]  = (p_data->l_gain_x[1]<<16)|(p_data->l_gain_y[1]&0xffff);
	param.data[8]  = (p_data->l_gain_x[2]<<16)|(p_data->l_gain_y[2]&0xffff);
	param.data[9]  = (p_data->l_gain_x[3]<<16)|(p_data->l_gain_y[3]&0xffff);
	param.data[10] = (p_data->l_gain_x[4]<<16)|(p_data->l_gain_y[4]&0xffff);
	param.data[11] = (p_data->l_gain_x[5]<<16)|(p_data->l_gain_y[5]&0xffff);
	param.data[12] = (p_data->l_gain_x[6]<<16)|(p_data->l_gain_y[6]&0xffff);
	param.data[13] = (p_data->l_gain_x[7]<<16)|(p_data->l_gain_y[7]&0xffff);
	//param.data[14]~param.data[21] -> s_gain [31:16]x,[7:0]y
	param.data[14] = (p_data->s_gain_x[0]<<16)|(p_data->s_gain_y[0]&0xffff);
	param.data[15] = (p_data->s_gain_x[1]<<16)|(p_data->s_gain_y[1]&0xffff);
	param.data[16] = (p_data->s_gain_x[2]<<16)|(p_data->s_gain_y[2]&0xffff);
	param.data[17] = (p_data->s_gain_x[3]<<16)|(p_data->s_gain_y[3]&0xffff);
	param.data[18] = (p_data->s_gain_x[4]<<16)|(p_data->s_gain_y[4]&0xffff);
	param.data[19] = (p_data->s_gain_x[5]<<16)|(p_data->s_gain_y[5]&0xffff);
	param.data[20] = (p_data->s_gain_x[6]<<16)|(p_data->s_gain_y[6]&0xffff);
	param.data[21] = (p_data->s_gain_x[7]<<16)|(p_data->s_gain_y[7]&0xffff);

	PE_PRINT_VPQ_HDR("wid:%d, hs:%x,%x, lxy:%x,%x,%x,%x, sxy:%x,%x,%x,%x\n",\
		param.win_id,param.data[0],param.data[1],\
		param.data[6],param.data[7],param.data[12],param.data[13],\
		param.data[14],param.data[15],param.data[20],param.data[21]);

	ret = PE_HDR_SetColorCorrect(&param);
	VPQ_HWRAP_CHECK_CODE(ret!=RET_OK,return ret,"Error. PE_HDR_SetEotfLut()\n");

	return ret;
}
int vpq_hwrap_gethdrcolorcorrection(struct v4l2_ext_vpq_cmn_data *p_param)
{
	int ret = RET_OK;
	struct v4l2_ext_hdr_color_correction *p_data;
	LX_PE_HDR_CCR_T param;

	VPQ_HWRAP_CHECK_CODE(!p_param,return RET_ERROR,"Error. p_param is null.\n");
	VPQ_HWRAP_CHECK_CODE(!p_param->p_data,return RET_ERROR,"Error. p_param->p_data is null.\n");

	PE_PRINT_VPQ_HDR("v:%d,l:%d,wid:%d\n",p_param->version,p_param->length,p_param->wid);

	p_data = (struct v4l2_ext_hdr_color_correction *)p_param->p_data;

	param.win_id = p_param->wid;

	ret = PE_HDR_GetColorCorrect(&param);
	VPQ_HWRAP_CHECK_CODE(ret!=RET_OK,return ret,"Error. PE_HDR_GetColorCorrect()\n");

	p_data->hue_blend = param.data[0];
	p_data->sat_blend = param.data[1];
	//param.data[6]~param.data[13]  <- l_gain [31:16]x,[7:0]y
	p_data->l_gain_x[0] = (param.data[6]>>16)&0xffff;
	p_data->l_gain_x[1] = (param.data[7]>>16)&0xffff;
	p_data->l_gain_x[2] = (param.data[8]>>16)&0xffff;
	p_data->l_gain_x[3] = (param.data[9]>>16)&0xffff;
	p_data->l_gain_x[4] = (param.data[10]>>16)&0xffff;
	p_data->l_gain_x[5] = (param.data[11]>>16)&0xffff;
	p_data->l_gain_x[6] = (param.data[12]>>16)&0xffff;
	p_data->l_gain_x[7] = (param.data[13]>>16)&0xffff;
	p_data->l_gain_y[0] = (param.data[6])&0xffff;
	p_data->l_gain_y[1] = (param.data[7])&0xffff;
	p_data->l_gain_y[2] = (param.data[8])&0xffff;
	p_data->l_gain_y[3] = (param.data[9])&0xffff;
	p_data->l_gain_y[4] = (param.data[10])&0xffff;
	p_data->l_gain_y[5] = (param.data[11])&0xffff;
	p_data->l_gain_y[6] = (param.data[12])&0xffff;
	p_data->l_gain_y[7] = (param.data[13])&0xffff;
	//param.data[14]~param.data[21] <- s_gain [31:16]x,[7:0]y
	p_data->s_gain_x[0] = (param.data[14]>>16)&0xffff;
	p_data->s_gain_x[1] = (param.data[15]>>16)&0xffff;
	p_data->s_gain_x[2] = (param.data[16]>>16)&0xffff;
	p_data->s_gain_x[3] = (param.data[17]>>16)&0xffff;
	p_data->s_gain_x[4] = (param.data[18]>>16)&0xffff;
	p_data->s_gain_x[5] = (param.data[19]>>16)&0xffff;
	p_data->s_gain_x[6] = (param.data[20]>>16)&0xffff;
	p_data->s_gain_x[7] = (param.data[21]>>16)&0xffff;
	p_data->s_gain_y[0] = (param.data[14])&0xffff;
	p_data->s_gain_y[1] = (param.data[15])&0xffff;
	p_data->s_gain_y[2] = (param.data[16])&0xffff;
	p_data->s_gain_y[3] = (param.data[17])&0xffff;
	p_data->s_gain_y[4] = (param.data[18])&0xffff;
	p_data->s_gain_y[5] = (param.data[19])&0xffff;
	p_data->s_gain_y[6] = (param.data[20])&0xffff;
	p_data->s_gain_y[7] = (param.data[21])&0xffff;

	PE_PRINT_VPQ_HDR("wid:%d, hs:%x,%x, lxy:%x,%x,%x,%x, sxy:%x,%x,%x,%x\n",\
		param.win_id,param.data[0],param.data[1],\
		param.data[6],param.data[7],param.data[12],param.data[13],\
		param.data[14],param.data[15],param.data[20],param.data[21]);

	return ret;
}

int vpq_hwrap_sethlgygaintable(struct v4l2_ext_vpq_cmn_data *p_param)
{
	int ret = RET_OK;
	int i;
	unsigned short *pusdata;//0~65535, 33point x,y
	unsigned int usrdata[33];//33point x|y
	LX_PE_HDR_YGAIN_LUT_T param;

	VPQ_HWRAP_CHECK_CODE(!p_param,return RET_ERROR,"Error. p_param is null.\n");
	VPQ_HWRAP_CHECK_CODE(!p_param->p_data,return RET_ERROR,"Error. p_param->p_data is null.\n");

	PE_PRINT_VPQ_HDR("v:%d,l:%d,wid:%d\n",p_param->version,p_param->length,p_param->wid);

	param.win_id = p_param->wid;
	param.oper = 0;
	param.size = 33;
	param.data = usrdata;

	pusdata = (unsigned short *)p_param->p_data;
	for (i=0;i<33;i++)
	{
		_g_vpq_hwrap_ygain[i] = usrdata[i] = (pusdata[i]<<16)|pusdata[i+33];
	}

	PE_PRINT_VPQ_HDR("wid:%d,o:%d,s:%d, d:%x,%x,%x,%x~%x,%x,%x,%x\n",\
		param.win_id,param.oper,param.size,usrdata[0],usrdata[1],\
		usrdata[2],usrdata[3],usrdata[29],usrdata[30],usrdata[31],usrdata[32]);

	ret = PE_HDR_SetHdrYgainLut(&param);
	VPQ_HWRAP_CHECK_CODE(ret!=RET_OK,return ret,"Error. PE_HDR_SetHdrYgainLut()\n");

	return ret;
}
int vpq_hwrap_gethlgygaintable(struct v4l2_ext_vpq_cmn_data *p_param)
{
	int ret = RET_OK;
	int i;
	unsigned short *pusdata;//0~65535, 33point x,y
	unsigned int usrdata[33];//33point x|y
	LX_PE_HDR_YGAIN_LUT_T param;

	VPQ_HWRAP_CHECK_CODE(!p_param,return RET_ERROR,"Error. p_param is null.\n");
	VPQ_HWRAP_CHECK_CODE(!p_param->p_data,return RET_ERROR,"Error. p_param->p_data is null.\n");

	PE_PRINT_VPQ_HDR("v:%d,l:%d,wid:%d\n",p_param->version,p_param->length,p_param->wid);

	#ifdef VPQ_HWRAP_HDR_USE_RESTORED_DATA
	memcpy(usrdata,_g_vpq_hwrap_ygain,sizeof(unsigned int)*33);
	#else
	param.win_id = p_param->wid;
	param.oper = 0;
	param.size = 33;
	param.data = usrdata;

	ret = PE_HDR_GetHdrYgainLut(&param);
	VPQ_HWRAP_CHECK_CODE(ret!=RET_OK,return ret,"Error. PE_HDR_GetHdrYgainLut()\n");
	#endif

	pusdata = (unsigned short *)p_param->p_data;
	for (i=0;i<33;i++)
	{
		pusdata[i] = (usrdata[i]>>16)&0xffff;
		pusdata[i+33] = usrdata[i]&0xffff;
	}

	PE_PRINT_VPQ_HDR("wid:%d,o:%d,s:%d, d:%x,%x,%x,%x~%x,%x,%x,%x\n",\
		param.win_id,param.oper,param.size,usrdata[0],usrdata[1],\
		usrdata[2],usrdata[3],usrdata[29],usrdata[30],usrdata[31],usrdata[32]);

	return ret;
}

int vpq_hwrap_setgamutmatrixpre(struct v4l2_ext_vpq_cmn_data *p_param)
{
	int ret = RET_OK;
	short *p_data;
	LX_PE_HDR_CSC_T param;

	VPQ_HWRAP_CHECK_CODE(!p_param,return RET_ERROR,"Error. p_param is null.\n");
	VPQ_HWRAP_CHECK_CODE(!p_param->p_data,return RET_ERROR,"Error. p_param->p_data is null.\n");

	PE_PRINT_VPQ_HDR("v:%d,l:%d,wid:%d\n",p_param->version,p_param->length,p_param->wid);

	p_data = (short *)p_param->p_data;
	param.win_id = p_param->wid;
	param.type0 = LX_PE_HDR_CSC_DEFAULT1;
	param.type1 = LX_PE_HDR_CSC_MANUAL;
	param.type2 = LX_PE_HDR_CSC_DEFAULT1;
	/**
	* 20170913, convert matrix RGB to GBR, TV PQ request
	* R   0 1 2 | R   00 01 02 | R
	* G = 3 4 5 | G = 10 11 12 | G
	* B   6 7 8 | B   20 21 22 | B
	* ===>>>
	* G   4 5 3 | G   11 12 10 | G
	* B = 7 8 6 | B = 21 22 20 | B
	* R   1 2 0 | R   01 02 00 | R
	*/
	param.coef1[0] = (UINT16)VPQ_HWRAP_10000_TO_4K(p_data[4]);
	param.coef1[1] = (UINT16)VPQ_HWRAP_10000_TO_4K(p_data[5]);
	param.coef1[2] = (UINT16)VPQ_HWRAP_10000_TO_4K(p_data[3]);
	param.coef1[3] = (UINT16)VPQ_HWRAP_10000_TO_4K(p_data[7]);
	param.coef1[4] = (UINT16)VPQ_HWRAP_10000_TO_4K(p_data[8]);
	param.coef1[5] = (UINT16)VPQ_HWRAP_10000_TO_4K(p_data[6]);
	param.coef1[6] = (UINT16)VPQ_HWRAP_10000_TO_4K(p_data[1]);
	param.coef1[7] = (UINT16)VPQ_HWRAP_10000_TO_4K(p_data[2]);
	param.coef1[8] = (UINT16)VPQ_HWRAP_10000_TO_4K(p_data[0]);

	PE_PRINT_VPQ_HDR("wid:%d, t:%d,%d,%d, d:%x,%x,%x, %x,%x,%x, %x,%x,%x\n",\
		param.win_id,param.type0,param.type1,param.type2,\
		param.coef1[0],param.coef1[1],param.coef1[2],\
		param.coef1[3],param.coef1[4],param.coef1[5],\
		param.coef1[6],param.coef1[7],param.coef1[8]);

	ret = PE_HDR_SetCsc(&param);
	VPQ_HWRAP_CHECK_CODE(ret!=RET_OK,return ret,"Error. PE_HDR_SetCsc()\n");

	if (p_param->wid == 0)
	{
		_g_vpq_hwrap_gamutmatrixpre[0] = p_data[0];
		_g_vpq_hwrap_gamutmatrixpre[1] = p_data[1];
		_g_vpq_hwrap_gamutmatrixpre[2] = p_data[2];
		_g_vpq_hwrap_gamutmatrixpre[3] = p_data[3];
		_g_vpq_hwrap_gamutmatrixpre[4] = p_data[4];
		_g_vpq_hwrap_gamutmatrixpre[5] = p_data[5];
		_g_vpq_hwrap_gamutmatrixpre[6] = p_data[6];
		_g_vpq_hwrap_gamutmatrixpre[7] = p_data[7];
		_g_vpq_hwrap_gamutmatrixpre[8] = p_data[8];
	}
	else
	{
		_g_vpq_hwrap_gamutmatrixpre1[0] = p_data[0];
		_g_vpq_hwrap_gamutmatrixpre1[1] = p_data[1];
		_g_vpq_hwrap_gamutmatrixpre1[2] = p_data[2];
		_g_vpq_hwrap_gamutmatrixpre1[3] = p_data[3];
		_g_vpq_hwrap_gamutmatrixpre1[4] = p_data[4];
		_g_vpq_hwrap_gamutmatrixpre1[5] = p_data[5];
		_g_vpq_hwrap_gamutmatrixpre1[6] = p_data[6];
		_g_vpq_hwrap_gamutmatrixpre1[7] = p_data[7];
		_g_vpq_hwrap_gamutmatrixpre1[8] = p_data[8];
	}

	return ret;
}
int vpq_hwrap_getgamutmatrixpre(struct v4l2_ext_vpq_cmn_data *p_param)
{
	int ret = RET_OK;
	short *p_data;
	//short temp[9];
	//LX_PE_HDR_CSC_T param;

	VPQ_HWRAP_CHECK_CODE(!p_param,return RET_ERROR,"Error. p_param is null.\n");
	VPQ_HWRAP_CHECK_CODE(!p_param->p_data,return RET_ERROR,"Error. p_param->p_data is null.\n");

	PE_PRINT_VPQ_HDR("v:%d,l:%d,wid:%d\n",p_param->version,p_param->length,p_param->wid);

	#ifdef VPQ_HWRAP_HDR_USE_RESTORED_DATA
	p_data = (short *)p_param->p_data;
	if (p_param->wid == 0)
	{
		p_data[0] = _g_vpq_hwrap_gamutmatrixpre[0];
		p_data[1] = _g_vpq_hwrap_gamutmatrixpre[1];
		p_data[2] = _g_vpq_hwrap_gamutmatrixpre[2];
		p_data[3] = _g_vpq_hwrap_gamutmatrixpre[3];
		p_data[4] = _g_vpq_hwrap_gamutmatrixpre[4];
		p_data[5] = _g_vpq_hwrap_gamutmatrixpre[5];
		p_data[6] = _g_vpq_hwrap_gamutmatrixpre[6];
		p_data[7] = _g_vpq_hwrap_gamutmatrixpre[7];
		p_data[8] = _g_vpq_hwrap_gamutmatrixpre[8];
	}
	else
	{
		p_data[0] = _g_vpq_hwrap_gamutmatrixpre1[0];
		p_data[1] = _g_vpq_hwrap_gamutmatrixpre1[1];
		p_data[2] = _g_vpq_hwrap_gamutmatrixpre1[2];
		p_data[3] = _g_vpq_hwrap_gamutmatrixpre1[3];
		p_data[4] = _g_vpq_hwrap_gamutmatrixpre1[4];
		p_data[5] = _g_vpq_hwrap_gamutmatrixpre1[5];
		p_data[6] = _g_vpq_hwrap_gamutmatrixpre1[6];
		p_data[7] = _g_vpq_hwrap_gamutmatrixpre1[7];
		p_data[8] = _g_vpq_hwrap_gamutmatrixpre1[8];
	}
	#else
	param.win_id = p_param->wid;
	ret = PE_HDR_GetCsc(&param);
	VPQ_HWRAP_CHECK_CODE(ret!=RET_OK,return ret,"Error. PE_HDR_GetCsc()\n");

	PE_PRINT_VPQ_HDR("wid:%d, t:%d,%d,%d, d:%x,%x,%x, %x,%x,%x, %x,%x,%x\n",\
		param.win_id,param.type0,param.type1,param.type2,\
		param.coef1[0],param.coef1[1],param.coef1[2],\
		param.coef1[3],param.coef1[4],param.coef1[5],\
		param.coef1[6],param.coef1[7],param.coef1[8]);

	temp[0] = (param.coef1[0]&(1<<14))?	(param.coef1[0]|0xffff8000):param.coef1[0];
	temp[1] = (param.coef1[1]&(1<<14))?	(param.coef1[1]|0xffff8000):param.coef1[1];
	temp[2] = (param.coef1[2]&(1<<14))?	(param.coef1[2]|0xffff8000):param.coef1[2];
	temp[3] = (param.coef1[3]&(1<<14))?	(param.coef1[3]|0xffff8000):param.coef1[3];
	temp[4] = (param.coef1[4]&(1<<14))?	(param.coef1[4]|0xffff8000):param.coef1[4];
	temp[5] = (param.coef1[5]&(1<<14))?	(param.coef1[5]|0xffff8000):param.coef1[5];
	temp[6] = (param.coef1[6]&(1<<14))?	(param.coef1[6]|0xffff8000):param.coef1[6];
	temp[7] = (param.coef1[7]&(1<<14))?	(param.coef1[7]|0xffff8000):param.coef1[7];
	temp[8] = (param.coef1[8]&(1<<14))?	(param.coef1[8]|0xffff8000):param.coef1[8];
	//PE_PRINT_VPQ_HDR("tmp:%x,%x,%x, %x,%x,%x, %x,%x,%x\n",temp[0],temp[1],temp[2],temp[3],temp[4],temp[5],temp[6],temp[7],temp[8]);

	p_data = (short *)p_param->p_data;
	p_data[0] = VPQ_HWRAP_4K_TO_10000(temp[8]);
	p_data[1] = VPQ_HWRAP_4K_TO_10000(temp[6]);
	p_data[2] = VPQ_HWRAP_4K_TO_10000(temp[7]);
	p_data[3] = VPQ_HWRAP_4K_TO_10000(temp[2]);
	p_data[4] = VPQ_HWRAP_4K_TO_10000(temp[0]);
	p_data[5] = VPQ_HWRAP_4K_TO_10000(temp[1]);
	p_data[6] = VPQ_HWRAP_4K_TO_10000(temp[5]);
	p_data[7] = VPQ_HWRAP_4K_TO_10000(temp[3]);
	p_data[8] = VPQ_HWRAP_4K_TO_10000(temp[4]);
	#endif

	return ret;
}

