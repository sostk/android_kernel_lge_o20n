/*
	SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
	Copyright(c) 2016 by LG Electronics Inc.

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
 *  @author		
 *  @version	1.0
 *  @date		
 *  @note		Additional information.
 */

/*----------------------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	File Inclusions
----------------------------------------------------------------------------------------*/
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/sched.h>
#include <linux/wait.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/mm.h>
#include <linux/slab.h>
#include <linux/poll.h>
#include <linux/uaccess.h>
#include <linux/io.h>
#include <linux/platform_device.h>
#include <linux/version.h>
#include <linux/seq_file.h>

#include <media/v4l2-ctrls.h>
#include <media/v4l2-device.h>
#include <media/v4l2-event.h>
#include <media/v4l2-ioctl.h>
#include <media/videobuf2-v4l2.h>
#include "linux/v4l2-ext/v4l2-controls-ext.h"
#include "linux/v4l2-ext/videodev2-ext.h"

#include "os_util.h"
#include "debug_util.h"
#include "pe_def.h"
#include "pe_kwrap.h"
#include "v4l2_vpq_pe.h"
#include "v4l2_vpq_hdr.h"
#include "vpq_hwrap_hdr.h"

#include "v4l2_vpq_latency.h"
#include "v4l2_vsc_event.h"
#include "ovi_kapi.h"
//#include "../de/vp_kwrap.h"
/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/
static UINT32 _gVideoLatency = 0;
/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/
#ifndef V4L2_CID_EXT_VPQ_VIDEO_LATENCY
#define V4L2_CID_EXT_VPQ_VIDEO_LATENCY (V4L2_CID_EXT_VPQ_BASE + 37)
#endif

/*----------------------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------------------*/
typedef struct
{
	void *p[V4L2_CID_EXT_VPQ_STEREO_FACE_CTRL - V4L2_CID_EXT_VPQ_BASE + 1];
} v4l2_vpq_pqe_param_t;

/*----------------------------------------------------------------------------------------
	External Function Prototype Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	External Variables
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/
static UINT32 _gPanelType = 0;
static UINT32 _gInputSrc = 0;
static UINT32 _gScanType = 0;
static UINT32 _gVfreq = 0;
static UINT32 _gLowdelayMode = 0;

/*----------------------------------------------------------------------------------------
	Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/

/*========================================================================================
	Implementation Group
========================================================================================*/

/*========================================================================================
	Staic Function Implementation Group
========================================================================================*/
void v4l2_vpq_update_panelType(UINT32 panel_type)
{
	_gPanelType = panel_type;
	PE_PRINT_NOTI("LATENCY inputSrc panelType: %d", _gPanelType);
	return;
}

void v4l2_vpq_update_inputSrc(UINT32 input_src)
{
	_gInputSrc = input_src;
	PE_PRINT_NOTI("LATENCY inputSrc inputSrc: %d", _gInputSrc);
	return;
}

void v4l2_vpq_update_scanType(UINT32 scan_type)
{
	_gScanType = scan_type;
	PE_PRINT_NOTI("LATENCY inputSrc Scantype: %d", _gScanType);
	return;
}

void v4l2_vpq_update_vFreq(UINT32 v_freq)
{
	_gVfreq = v_freq;
	PE_PRINT_NOTI("LATENCY inputSrc Vfreq: %d", _gVfreq);
	return;
}

void v4l2_vpq_update_lowDelay(UINT32 lowdelay)
{
	_gLowdelayMode = lowdelay;	
	PE_PRINT_NOTI("LATENCY inputSrc lowDelay: %d", _gLowdelayMode);
	return;
}


int v4l2_vpq_vidioc_g_ctrl_latency(struct file *file, void *__fh, struct v4l2_control *ctrl)
{
	int ret = 0;
	if (!file || !__fh || !ctrl)
	{
		PE_PRINT_ERROR("null\n");
		return -EINVAL;
	}
	switch (ctrl->id) {
		case V4L2_CID_EXT_VPQ_VIDEO_LATENCY:
		{
			if ( lx_chip_rev( ) >= LX_CHIP_REV( E60, A0) ){
				_gPanelType = V4L2_EXT_VBE_PANEL_FRAMERATE_60HZ;
			}
			else{ // ( lx_chip_rev( ) >= LX_CHIP_REV( O20, A0) ) 
				_gPanelType = V4L2_EXT_VBE_PANEL_FRAMERATE_120HZ; 
			}

			if(_gPanelType == V4L2_EXT_VBE_PANEL_FRAMERATE_120HZ)
			{
				if(_gLowdelayMode == 1) // LowDelay Mode
				{
					if(_gInputSrc == SRC_INPUT_HDMI)
					{
						if(_gVfreq > 1100) //120p
						{
							ctrl->value = 17;
						}
						else if(_gVfreq > 800) //100p
						{
							ctrl->value = 17;
						}
						else if(_gVfreq > 550) //60
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 17;
							}
							else
							{
								ctrl->value = 66;
							}
						}
						else if(_gVfreq > 400) //50
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 17;
							}
							else
							{
								ctrl->value = 66;
							}
						}
						else if(_gVfreq > 275) //30
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 33;
							}
						}
						else if(_gVfreq > 245) //25
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 33;
							}
						}
						else
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 33;
							}
						}
					}
					if(_gInputSrc == SRC_INPUT_YPBPR || _gInputSrc == SRC_INPUT_VGA)
					{
						if(_gVfreq > 550) //60
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 17;
							}
							else
							{
								ctrl->value = 66;
							}
						}
						else if(_gVfreq > 400) //50
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 17;
							}
							else
							{
								ctrl->value = 66;
							}
						}
						else if(_gVfreq > 275) //30
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 33;
							}
						}
						else if(_gVfreq > 245) //25
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 33;
							}
						}
						else
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 33;
							}
						}
					}
					if(_gInputSrc == SRC_INPUT_DTV || _gInputSrc ==SRC_INPUT_MVI || _gInputSrc == SRC_INPUT_JPG)
					{
						if(_gVfreq > 550) //60
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 17;
							}
							else
							{
								ctrl->value = 50;
							}
						}
						else if(_gVfreq > 400) //50
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 17;
							}
							else
							{
								ctrl->value = 50;
							}
						}
						else if(_gVfreq > 275) //30
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 17;
							}
						}
						else if(_gVfreq > 245) //25
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 17;
							}
						}
						else //24
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 17;
							}
						}
					}
					if(_gInputSrc == SRC_INPUT_ATV || _gInputSrc == SRC_INPUT_CVBS || _gInputSrc ==  SRC_INPUT_SCART || _gInputSrc == SRC_INPUT_SCART_RGB_BYPASS)
					{
						if(_gVfreq > 550) //60
						{
							if(_gScanType == VP_INTERLACED)
							{
								ctrl->value = 66;
							}
						}
						else
						{
							ctrl->value = 66;
						}
					}
				}
				else // Normal Mode
				{
					if(_gInputSrc == SRC_INPUT_HDMI)
					{
						if(_gVfreq > 1100) //120p
						{
							ctrl->value = 42;
						}
						else if(_gVfreq > 800) //100p
						{
							ctrl->value = 43;
						}
						else if(_gVfreq > 550) //60
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 83;
							}
							else
							{
								ctrl->value = 116;
							}
						}
						else if(_gVfreq > 400) //50
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 86;
							}
							else
							{
								ctrl->value = 123;
							}
						}
						else if(_gVfreq > 275) //30
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 132;
							}
						}
						else if(_gVfreq > 245) //25
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 146;
							}
						}
						else
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 150;
							}
						}
					}
					if(_gInputSrc == SRC_INPUT_YPBPR || _gInputSrc == SRC_INPUT_VGA)
					{
						if(_gVfreq > 550) //60
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 83;
							}
							else
							{
								ctrl->value = 116;
							}
						}
						else if(_gVfreq > 400) //50
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 86;
							}
							else
							{
								ctrl->value = 123;
							}
						}
						else if(_gVfreq > 275) //30
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 132;
							}
						}
						else if(_gVfreq > 245) //25
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 146;
							}
						}
						else
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 150;
							}
						}
					}
					if(_gInputSrc == SRC_INPUT_DTV || _gInputSrc ==SRC_INPUT_MVI || _gInputSrc == SRC_INPUT_JPG)
					{
						if(_gVfreq > 550) //60
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 66;
							}
							else
							{
								ctrl->value = 100;
							}
						}
						else if(_gVfreq > 400) //50
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 66;
							}
							else
							{
								ctrl->value = 103;
							}
						}
						else if(_gVfreq > 275) //30
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 66;
							}
						}
						else if(_gVfreq > 245) //25
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 66;
							}
						}
						else //24
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 66;
							}
						}
					}
					if(_gInputSrc == SRC_INPUT_ATV || _gInputSrc == SRC_INPUT_CVBS || _gInputSrc ==  SRC_INPUT_SCART || _gInputSrc == SRC_INPUT_SCART_RGB_BYPASS)
					{
						if(_gVfreq > 550) //60
						{
							if(_gScanType == VP_INTERLACED)
							{
								ctrl->value = 116;
							}
						}
						else
						{
							ctrl->value = 123;
						}
					}
				}
			}
			else	//V4L2_EXT_VBE_PANEL_FRAMERATE_60HZ
			{
				if(_gLowdelayMode == 1) // LowDelay Mode
				{
					if(_gInputSrc == SRC_INPUT_HDMI)
					{
						if(_gVfreq > 550) //60
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 17;
							}
							else
							{
								ctrl->value = 66;
							}
						}
						else if(_gVfreq > 400) //50
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 17;
							}
							else
							{
								ctrl->value = 66;
							}
						}
						else if(_gVfreq > 275) //30
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 33;
							}
						}
						else if(_gVfreq > 245) //25
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 33;
							}
						}
						else
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 33;
							}							
						}
					}
					if(_gInputSrc == SRC_INPUT_YPBPR || _gInputSrc == SRC_INPUT_VGA)
					{
						if(_gVfreq > 550) //60
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 17;
							}
							else
							{
								ctrl->value = 66;
							}
						}
						else if(_gVfreq > 400) //50
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 17;
							}
							else
							{
								ctrl->value = 66;
							}
						}
						else if(_gVfreq > 275) //30
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 33;
							}
						}
						else if(_gVfreq > 245) //25
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 33;
							}
						}
						else
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 33;
							}							
						}
					}
					if(_gInputSrc == SRC_INPUT_DTV || _gInputSrc ==SRC_INPUT_MVI || _gInputSrc == SRC_INPUT_JPG)
					{
						if(_gVfreq > 550) //60
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 17;
							}
							else
							{
								ctrl->value = 50;
							}
						}
						else if(_gVfreq > 400) //50
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 17;
							}
							else
							{
								ctrl->value = 50;
							}
						}
						else if(_gVfreq > 275) //30
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 17;
							}
						}
						else if(_gVfreq > 245) //25
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 17;
							}
						}
						else //24
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 17;
							}							
						}
					}
					if(_gInputSrc == SRC_INPUT_ATV || _gInputSrc == SRC_INPUT_CVBS || _gInputSrc ==  SRC_INPUT_SCART || _gInputSrc == SRC_INPUT_SCART_RGB_BYPASS)
					{
						if(_gVfreq > 550) //60
						{
							if(_gScanType == VP_INTERLACED)
							{
								ctrl->value = 66;
							}
						}
						else
						{
							ctrl->value = 66;
						}
					}
				}
				else // Normal Mode
				{
					if(_gInputSrc == SRC_INPUT_HDMI)
					{
						if(_gVfreq > 550) //60
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 83;
							}
							else
							{
								ctrl->value = 116;
							}
						}
						else if(_gVfreq > 400) //50
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 86;
							}
							else
							{
								ctrl->value = 123;
							}
						}
						else if(_gVfreq > 275) //30
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 132;
							}
						}
						else if(_gVfreq > 245) //25
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 146;
							}
						}
						else
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 150;
							}							
						}
					}
					if(_gInputSrc == SRC_INPUT_YPBPR || _gInputSrc == SRC_INPUT_VGA)
					{
						if(_gVfreq > 550) //60
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 83;
							}
							else
							{
								ctrl->value = 116;
							}
						}
						else if(_gVfreq > 400) //50
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 86;
							}
							else
							{
								ctrl->value = 123;
							}
						}
						else if(_gVfreq > 275) //30
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 132;
							}
						}
						else if(_gVfreq > 245) //25
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 146;
							}
						}
						else
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 150;
							}							
						}
					}
					if(_gInputSrc == SRC_INPUT_DTV || _gInputSrc ==SRC_INPUT_MVI || _gInputSrc == SRC_INPUT_JPG)
					{
						if(_gVfreq > 550) //60
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 66;
							}
							else
							{
								ctrl->value = 100;
							}
						}
						else if(_gVfreq > 400) //50
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 66;
							}
							else
							{
								ctrl->value = 103;
							}
						}
						else if(_gVfreq > 275) //30
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 66;
							}
						}
						else if(_gVfreq > 245) //25
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 66;
							}
						}
						else //24
						{
							if(_gScanType == VP_PROGRESSIVE)
							{
								ctrl->value = 66;
							}							
						}
					}
					if(_gInputSrc == SRC_INPUT_ATV || _gInputSrc == SRC_INPUT_CVBS || _gInputSrc ==  SRC_INPUT_SCART || _gInputSrc == SRC_INPUT_SCART_RGB_BYPASS)
					{
						if(_gVfreq > 550) //60
						{
							if(_gScanType == VP_INTERLACED)
							{
								ctrl->value = 116;
							}
						}
						else
						{
							ctrl->value = 123;
						}
					}
				}
			}			
			PE_PRINT_NOTI("Panel:%d, Input:%d, Scan:%d, Vfreq:%d, Lowdelay:%d --> latency:%d ms\n",\
				_gPanelType,_gInputSrc,_gScanType,_gVfreq,_gLowdelayMode,ctrl->value);
		}break;
		default:
			PE_PRINT_ERROR("invalid id(0x%x)\n",ctrl->id);
			ret = -EINVAL;
			break;
	}
	return ret;
}

