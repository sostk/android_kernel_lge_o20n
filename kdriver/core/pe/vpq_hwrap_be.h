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


/** @file vpq_hwrap_be.h
 *
 *  application interface header for picture enhance
 *
 *	@author		Seung-Jun,Youm(sj.youm@lge.com)
 *	@version	0.1
 *	@note		
 *	@date		2011.06.11
 *	@see		
 */

#ifndef	_VPQ_HWRAP_BE_H_
#define	_VPQ_HWRAP_BE_H_

#include "linux/v4l2-ext/videodev2-ext.h"

/*----------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
    File Inclusions
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------*/
#define V4L2_HWRAP_CSC_MUX_LUT_SIZE 4

/*----------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
    Type Definitions
----------------------------------------------------------------------------*/
typedef enum
{
	v4l2_hwrap_led_ui_adj_off           = 0,
	v4l2_hwrap_led_ui_adj_sdr_low       = 1,
	v4l2_hwrap_led_ui_adj_sdr_medium    = 2,
	v4l2_hwrap_led_ui_adj_sdr_high      = 3,
	v4l2_hwrap_led_ui_adj_hdr_low       = 4,
	v4l2_hwrap_led_ui_adj_hdr_medium    = 5,
	v4l2_hwrap_led_ui_adj_hdr_high      = 6,
	v4l2_hwrap_led_ui_adj_hdr_pattern   = 7,
	v4l2_hwrap_led_ui_adj_max
}v4l2_hwrap_led_ui_adj_type;

typedef struct 
{
	unsigned int size;
	union {
		unsigned int *pData;
		unsigned int compat_pData;
		unsigned long long sizer;
	};
}v4l2_hwrap_led_db_info;

typedef struct 
{
	v4l2_hwrap_led_db_info  sbiHCoef;
	v4l2_hwrap_led_db_info  sbiVCoef;
	v4l2_hwrap_led_db_info  lres1TabCoef;
	v4l2_hwrap_led_db_info  lres5TabCoef;
}v4l2_hwrap_led_light_profile_info;

typedef struct 
{
	v4l2_hwrap_led_db_info  upperCurve[v4l2_hwrap_led_ui_adj_max];
	v4l2_hwrap_led_db_info  lowerCurve[v4l2_hwrap_led_ui_adj_max];
}v4l2_hwrap_led_dimming_curve_info;

typedef struct
{
	unsigned int lutVersion;
	v4l2_hwrap_led_db_info              pq_common;
	v4l2_hwrap_led_db_info              moduleAdj;
	v4l2_hwrap_led_db_info              unsharpMask;
	v4l2_hwrap_led_light_profile_info   lightProfile;
	v4l2_hwrap_led_dimming_curve_info   dimmingCurve;
	v4l2_hwrap_led_db_info              uiAdj_lut[v4l2_hwrap_led_ui_adj_max];
	v4l2_hwrap_led_db_info              pixelCompensation[v4l2_hwrap_led_ui_adj_max];
	v4l2_hwrap_led_db_info              smartBvGain;
}v4l2_hwrap_led_lut;

typedef struct 
{
	unsigned int mux_l3d_in;
	unsigned int mux_blend_in;
	unsigned int mux_4p_lut_in;
	unsigned int mux_oetf_out;
	unsigned int b4p_lut_x[V4L2_HWRAP_CSC_MUX_LUT_SIZE];
	unsigned int b4p_lut_y[V4L2_HWRAP_CSC_MUX_LUT_SIZE];
}v4l2_hwrap_csc_mux_lut;

typedef struct
{      
	unsigned char bGamma;      
	unsigned char bDeGamma;      
	short matrix[9];
	v4l2_hwrap_csc_mux_lut mux_blend;
}v4l2_hwrap_gamut_post;

typedef struct
{
	unsigned char  lllut_en;
	unsigned char  lllut_csc_en;
	unsigned short lllut_r[128];
	unsigned short lllut_g[128];
	unsigned short lllut_b[128];
	short          matrix[9];
	unsigned char  blend_in_sel;
	short          r2y_matrix[3];
	unsigned short blend_lut_x[6];
	unsigned short blend_lut_y[6];
	unsigned char  hue_gain;
	unsigned char  sat_gain;
}v4l2_hwrap_pcc_lllut;

typedef struct
{
	unsigned char bGamma;
	unsigned char bDeGamma;
	short matrix[9];
	v4l2_hwrap_csc_mux_lut mux_blend;
	union {
        unsigned char *pst_chip_data;
        unsigned int compat_data;
        unsigned long long sizer;
    };
}v4l2_hwrap_gamut_post_v2;


typedef struct 
{
	unsigned short block_apl_min;
	unsigned short block_apl_max;
}v4l2_hwrap_led_apl_info;

/*----------------------------------------------------------------------------
	Extern Variables
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
	Extern Function Prototype Declaration
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
	Extern Variables
----------------------------------------------------------------------------*/
extern int vpq_hwrap_memc_setmotioncomp(struct v4l2_ext_vpq_cmn_data *p_param);
extern int vpq_hwrap_memc_lowdelaymode(unsigned int *p_param);
extern int vpq_hwrap_memc_motionpro(unsigned int *p_param);

#endif /* _VPQ_HWRAP_BE_H_ */
