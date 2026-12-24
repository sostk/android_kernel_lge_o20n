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


/** @file vpq_hwrap_hdr.h
 *
 *  application interface header for picture enhance
 *
 *	@author		Seung-Jun,Youm(sj.youm@lge.com)
 *	@version	0.1
 *	@note		
 *	@date		2011.06.11
 *	@see		
 */

#ifndef	_VPQ_HWRAP_HDR_H_
#define	_VPQ_HWRAP_HDR_H_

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

/*----------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
    Type Definitions
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
	Extern Variables
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
	Extern Function Prototype Declaration
----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------
	Extern Variables
----------------------------------------------------------------------------*/
extern int vpq_hwrap_sethdrfunctionenable(int enable);
extern int vpq_hwrap_gethdrfunctionenable(void);
extern int vpq_hwrap_sethdrinvgamma(unsigned int *p_param);
extern int vpq_hwrap_gethdrinvgamma(unsigned int *p_param);
extern int vpq_hwrap_gethdrpicinfo(struct v4l2_ext_vpq_cmn_data *p_param);
extern int vpq_hwrap_sethdreotf(struct v4l2_ext_vpq_cmn_data *p_param);
extern int vpq_hwrap_gethdreotf(struct v4l2_ext_vpq_cmn_data *p_param);
extern int vpq_hwrap_sethdrtonemap(struct v4l2_ext_vpq_cmn_data *p_param);
extern int vpq_hwrap_gethdrtonemap(struct v4l2_ext_vpq_cmn_data *p_param);
extern int vpq_hwrap_sethdrlowlevellut(struct v4l2_ext_vpq_cmn_data *p_param);
extern int vpq_hwrap_sethdrcolorcorrection(struct v4l2_ext_vpq_cmn_data *p_param);
extern int vpq_hwrap_gethdrcolorcorrection(struct v4l2_ext_vpq_cmn_data *p_param);
extern int vpq_hwrap_sethlgygaintable(struct v4l2_ext_vpq_cmn_data *p_param);
extern int vpq_hwrap_gethlgygaintable(struct v4l2_ext_vpq_cmn_data *p_param);
extern int vpq_hwrap_setgamutmatrixpre(struct v4l2_ext_vpq_cmn_data *p_param);
extern int vpq_hwrap_getgamutmatrixpre(struct v4l2_ext_vpq_cmn_data *p_param);

#endif /* _VPQ_HWRAP_HDR_H_ */
