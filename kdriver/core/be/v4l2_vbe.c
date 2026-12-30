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
 *  @author		juhwan.park
 *  @version	1.0
 *  @date		2018-10-12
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

#include <media/v4l2-ctrls.h>
#include <media/v4l2-device.h>
#include <media/v4l2-event.h>
#include <media/v4l2-ioctl.h>
#include <media/videobuf2-v4l2.h>
#include "linux/v4l2-ext/v4l2-controls-ext.h"
#include "linux/v4l2-ext/videodev2-ext.h"

//#include "base_types.h"
#include "os_util.h"
#include "debug_util.h"
#include "v4l2_vbe.h"
#include "be_kapi.h"
#include "ovi_kapi.h"
#include "be_proc.h"
#include "be_top_hal.h"
#include "led_hal.h"
#include "pwm_hal.h"
#include "ovi_hal.h"
#include "frc_hal.h"
#include "be_dbg.h"
#include "pe_kwrap.h"
#include "pe_kapi.h"
#include "vpq_hwrap.h"

/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/
/* V4L2_VIDEO_DEVICE_BACKEND = 40, see video_dev_no */
#define V4L2_VBE_MINOR_NUMBER  V4L2_EXT_DEV_NO_BACKEND
#define V4L2_GAMMA_LUT_SIZENUM 1024
#define V4L2_LGD_MPLUS_LUT_SIZENUM 928
#define V4L2_BOE_MPLUS_LUT_SIZENUM 256
#define NOT_OK -1
/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/
static volatile unsigned int *gMapped_address;

#define OVI_REG_WR(address,data)   \
	gMapped_address=(volatile UINT32 *)ioremap(address, sizeof(UINT32));\
	do{\
		if(gMapped_address == NULL) break;\
		*gMapped_address = data;\
		iounmap((void *)gMapped_address);\
	}while(0);\

#define OVI_REG_RD(address,data)   \
	gMapped_address = (volatile UINT32 *)ioremap(address, sizeof(UINT32));\
	do{\
		if(gMapped_address == NULL) {data = 0; break;}\
		data = (unsigned int)*gMapped_address;\
		iounmap((void *)gMapped_address);\
	}while(0);\

/*----------------------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------------------*/
#if 0	//ref.
/* https://linuxtv.org/downloads/v4l-dvb-apis/uapi/v4l/vidioc-g-ctrl.html */
struct v4l2_control
{
	unsigned int id;
	int value;
};

/* https://www.kernel.org/doc/html/v4.12/media/uapi/v4l/vidioc-g-ext-ctrls.html */
struct v4l2_ext_control
{
	unsigned int id;
	unsigned int size;
	unsigned int reserved2[1];
	union
	{
		int value;
		signed long long value64;
		char *string;
		unsigned char *p_u8;
		unsigned short *p_u16;
		unsigned int *p_u32;
		void *ptr;
	};
};

/* https://www.kernel.org/doc/html/v4.12/media/uapi/v4l/vidioc-g-ext-ctrls.html */
struct v4l2_ext_controls
{
	union
	{
		unsigned int ctrl_class;
		unsigned int which;
	};
	unsigned int count;
	unsigned int error_idx;
	unsigned int reserved[2];
	struct v4l2_ext_control *controls;
};
#endif
#if 0
struct vsc_config {
	struct v4l2_ext_vsc_connect_info inout_info;
	struct v4l2_ext_vsc_vdo_mode vdo_mode;
	enum v4l2_ext_vsc_win_color mute;
	enum v4l2_ext_vsc_hdr_type hdr_type;
	struct v4l2_ext_vsc_win_region win_info;
	struct v4l2_ext_vsc_win_prop sub_mode;
	struct v4l2_ext_vsc_zorder order;
	enum v4l2_ext_vsc_pattern pat;
	struct v4l2_ext_vsc_latency_pattern_info lag_pat;
	BOOLEAN freeze;
	UINT32 frame_delay;
	BOOLEAN seamless;
	BOOLEAN rgb444;
	BOOLEAN cvi_frz;
	BOOLEAN sub_occupied;
};
#endif
/*----------------------------------------------------------------------------------------
	External Function Prototype Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	External Variables
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/
static struct v4l2_device v4l2_vbe_dev;
struct mutex v4l2_vbe_video_device_lock;
//struct vsc_config vsc_config[LX_DE_WIN_MAX];

struct vbe_fh {
	struct v4l2_fh fh;
// need to add some private data
//	struct vbe_priv *vbe_priv;
};

static LX_BE_PWM_PARAMS_T pwmParams;
static UINT32 gPwmSetParamIdxFlag = 0;
static UINT32 gPwmApplyParamIdxFlag = 0;
static BE_FRC_INFO_T gBeFrcInfo;

/*----------------------------------------------------------------------------------------
	Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/
static void __exit v4l2_vbe_device_exit(void);
static int v4l2_vbe_probe(struct platform_device *pdev);
static int v4l2_vbe_remove(struct platform_device *pdev);
static int v4l2_vbe_resume(struct device *dev);
static int v4l2_vbe_suspend(struct device *dev);
static int v4l2_vbe_fh_open(struct file *flie);
static int v4l2_vbe_fh_release(struct file *flie);
static int v4l2_vbe_vidioc_s_ctrl(struct file *file, void *__fh, struct v4l2_control *ctrl);
extern int o20_panel_black(bool black);	/* chip/o20/ucom */
static int v4l2_vbe_vidioc_g_ctrl(struct file *file, void *__fh, struct v4l2_control *ctrl);
static int v4l2_vbe_compat_vidioc_ext_ctrls(struct v4l2_ext_control *ctrl);
static int vbe_set_ctrl(struct v4l2_ext_control *ctrl);
static int v4l2_vbe_vidioc_s_ext_ctrls(struct file *file, void *__fh, struct v4l2_ext_controls *ctrls);
static int vbe_get_ctrl(struct v4l2_ext_control *ctrl);
static int v4l2_vbe_vidioc_g_ext_ctrls(struct file *file, void *__fh, struct v4l2_ext_controls *ctrls);
static int v4l2_vbe_vidioc_querycap(struct file *file, void *__fh, struct v4l2_capability *cap);
static int v4l2_vbe_vidioc_s_input(struct file *file, void *__fh, unsigned int i);
static int v4l2_vbe_vidioc_g_input(struct file *file, void *__fh, unsigned int *i);
static int v4l2_vbe_vidioc_subscribe_event(struct v4l2_fh *__fh, const struct v4l2_event_subscription *sub);
static unsigned int v4l2_vbe_poll(struct file *file, poll_table *wait);
static char *vbe_ctrl_id_to_str(int id);
static int v4l2_vbe_register(void *arg);
static void vbe_disp_transpanelparams(struct v4l2_ext_vbe_panel_info *v4l2PanelInfo, LX_OVI_DISPLAY_INFO_T *lxDispInfo);

/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/
static struct platform_device v4l2_vbe_pdev = {
	.name = "v4l2_vbe",
	.id = -1,
};

static struct dev_pm_ops const vbe_pm_ops = {
        .resume = v4l2_vbe_resume,
        .suspend = v4l2_vbe_suspend,
};

static struct platform_driver v4l2_vbe_driver = {
	.probe      = v4l2_vbe_probe,
	.driver     = {
		.name   = "v4l2_vbe",
		.owner  = THIS_MODULE,
		.pm     = &vbe_pm_ops,
	},
	.remove		= v4l2_vbe_remove,
};

static struct v4l2_file_operations v4l2_vbe_fops = {
   .owner          = THIS_MODULE,
   .open           = v4l2_vbe_fh_open,
   .release        = v4l2_vbe_fh_release,
   .unlocked_ioctl = video_ioctl2,
// .read = vb2_fop_read,
// .mmap = vb2_fop_mmap,
   .poll = v4l2_vbe_poll,
};

static struct v4l2_ioctl_ops v4l2_vbe_ioctl_ops = {
   .vidioc_querycap                = v4l2_vbe_vidioc_querycap,
   .vidioc_s_ctrl                  = v4l2_vbe_vidioc_s_ctrl,
   .vidioc_g_ctrl                  = v4l2_vbe_vidioc_g_ctrl,
   .vidioc_s_ext_ctrls             = v4l2_vbe_vidioc_s_ext_ctrls,
   .vidioc_g_ext_ctrls             = v4l2_vbe_vidioc_g_ext_ctrls,
   .vidioc_s_input                 = v4l2_vbe_vidioc_s_input,
   .vidioc_g_input                 = v4l2_vbe_vidioc_g_input,
   .vidioc_log_status = v4l2_ctrl_log_status,
   .vidioc_subscribe_event = v4l2_vbe_vidioc_subscribe_event,
   .vidioc_unsubscribe_event = v4l2_event_unsubscribe,
};

static struct video_device v4l2_vbe_video_dev = {
   .v4l2_dev  = &v4l2_vbe_dev,
   .fops      = &v4l2_vbe_fops,
   .ioctl_ops = &v4l2_vbe_ioctl_ops,
   .release   = video_device_release_empty,
   .lock      = &v4l2_vbe_video_device_lock,
   .vfl_dir   = VFL_DIR_RX,
};

/*========================================================================================
	Implementation Group
========================================================================================*/

/*========================================================================================
	Staic Function Implementation Group
========================================================================================*/
int v4l2_vbe_device_init(void)
{
	BE_PRINT("vbe  %s\n", __func__);
	mutex_init(&v4l2_vbe_video_device_lock);
	platform_driver_register(&v4l2_vbe_driver);
	platform_device_register(&v4l2_vbe_pdev);

	//video_set_drvdata(&v4l2_vbe_video_dev, &vbe_pdev);
	v4l2_vbe_register(NULL);

	return 0;
}

static void __exit v4l2_vbe_device_exit(void)
{
	BE_PRINT("vbe  %s\n", __func__);

	platform_device_unregister(&v4l2_vbe_pdev);
	platform_driver_unregister(&v4l2_vbe_driver);
}

static int v4l2_vbe_probe(struct platform_device *pdev)
{
	BE_PRINT("vbe  %s\n", __func__);

	return 0;
}

static int v4l2_vbe_remove(struct platform_device *pdev)
{
	BE_PRINT("vbe  %s\n", __func__);

	return 0;
}

static int v4l2_vbe_resume(struct device *dev)
{
	BE_PRINT("%s\n", __func__);
    return 0;
}

static int v4l2_vbe_suspend(struct device *dev)
{
	BE_PRINT("%s\n", __func__);
    return 0;
}


static int v4l2_vbe_fh_open(struct file *flie)
{
	int ret=0;
//	struct de *p;
	struct vbe_fh *fh;

	BE_PRINT("vbe: open...\n");

	fh = kzalloc(sizeof(struct vbe_fh), GFP_KERNEL);
	if (!fh)
	{
		BE_PRINT("vbe: allocation of file handle failed \n");
		ret = -ENOMEM;
		return ret;
	}

	v4l2_fh_init(&fh->fh, video_devdata(flie));

	/* open adc */
	ret = 0;

	flie->private_data = fh;
	v4l2_fh_add(&fh->fh);

	return ret;

fail_fh:
	kfree(fh);
	return ret;

}

static int v4l2_vbe_fh_release(struct file *flie)
{
	int ret=0;
	//struct vbe_fh *fh = flie->private_data;

	BE_PRINT("vbe: close\n");

	ret = 0;

	v4l2_fh_release(flie);

	return ret;
}

/* black instead of the picture, see o20_panel_black() */
int vbe_set_black(bool black)
{
	LX_OVI_TCON_PATTERN_GEN_T stTPGParams;
	int ret;

	ret = OVI_HAL_SetLvdsBlack(black ? TRUE : FALSE);
	if (ret)
	{
		BE_ERROR("OVI_HAL_SetLvdsBlack error(%d)\n",ret);
		return ret;
	}

	stTPGParams.bUseInternalSync = FALSE;
	stTPGParams.eMode = black ? LX_OVI_TCON_TPG_BLACK : LX_OVI_TCON_TPG_OFF;
	ret = OVI_HAL_SetPatternGenerator(&stTPGParams);
	if (ret)
		BE_ERROR("OVI_HAL_SetPatternGenerator error(%d)\n",ret);
	return ret;
}

static int v4l2_vbe_vidioc_s_ctrl(struct file *file, void *__fh, struct v4l2_control *ctrl)
{
	int ret=0;
	//struct vbe_fh *fh = __fh;

	if (!(ctrl->id == V4L2_CID_EXT_VBE_PWM_INIT))
		BE_PRINT("vbe:id 0x%x (%s), value %d\n", ctrl->id, vbe_ctrl_id_to_str(ctrl->id),ctrl->value);

	switch (ctrl->id) {
		case V4L2_CID_EXT_VBE_DISPLAYOUTPUT:
		{
			BOOLEAN param;
			param = (ctrl->value ? TRUE : FALSE);
			ret = OVI_HAL_SetChannelPower(param);
			if (ret)
			{
				BE_ERROR("OVI_HAL_SetChannelPower error(%d)\n",ret);
				break;
			}

		}break;
		case V4L2_CID_EXT_VBE_MUTE:
		{
			/* not before the panel is ready after a sleep */
			ret = o20_panel_black(!!ctrl->value);
		}break;
		case V4L2_CID_EXT_VBE_MPLUS_BOEBYPASS:
		{
			LX_OVI_TCON_BYPASS_T stParams;
			stParams.bEnable = (ctrl->value ? TRUE : FALSE);
			stParams.u32BlockMask = LX_OVI_TCON_BOE_RGBW;

			ret = OVI_HAL_SetBypass(&stParams);

			if (ret)
			{
				BE_ERROR("OVI_HAL_SetBypass error(%d)\n",ret);
				break;
			}
			
		}break;
		case V4L2_CID_EXT_VBE_EPI_SCRAMBLE:
		{
			BOOLEAN param;
			param = (ctrl->value ? TRUE : FALSE);
			ret = OVI_HAL_SetEpiDataScramble(param);
			if (ret)
			{
				BE_ERROR("OVI_HAL_SetEpiDataScramble error(%d)\n",ret);
				break;
			}
		}break;
		case V4L2_CID_EXT_VBE_EPI_10BIT:
		{
			BOOLEAN param;
			param = (ctrl->value ? TRUE : FALSE);
			ret = OVI_HAL_SetAdvanced10bit(param);
			if (ret)
			{
				BE_ERROR("OVI_HAL_SetAdvanced10bit error(%d)\n",ret);
				break;
			}
		}break;
		case V4L2_CID_EXT_VBE_PWM_INIT:
		{
			UINT32 param;
			param = (UINT32)ctrl->value;
			ret = BE_TOP_HAL_SetFRCStatus(param);
			if (ret)
			{
				BE_ERROR("BE_TOP_HAL_SetFRCStatus error(%d)\n",ret);
				break;
			}
		}break;
		case V4L2_CID_EXT_VBE_CPC:
		{
			UINT32 param;
			param = (UINT32)ctrl->value;
			ret = BE_TOP_HAL_SetCPC(param);
			if (ret)
			{
				BE_ERROR("BE_TOP_HAL_SetCPC error(%d)\n",ret);
				break;
			}
		}break;
		case V4L2_CID_EXT_VBE_DISPLAYOUTPUT_5060HZ:
		{
			LX_OVI_DISP_OUTPUT_MODE_T param;
			LX_BE_DISP_MODE_T stParams;

			if (lx_chip() == LX_CHIP_O20)
			{
				param = ctrl->value ? LX_OVI_DISP_OUTPUT_MODE_4K60 : LX_OVI_DISP_OUTPUT_MODE_4K120;
				ret = OVI_HAL_SetDispOutputMode(param);
				if (ret)
				{
					BE_ERROR("OVI_HAL_SetDispOutputMode error(%d)\n",ret);
					break;
				}

				stParams.dispResolution = LX_BE_DISP_RESOLUTION_3840;
				stParams.dispFrameRate = ctrl->value ? LX_BE_DISP_FRAME_RATE_60 : LX_BE_DISP_FRAME_RATE_120;
				ret = BE_TOP_HAL_SetDispMode(&stParams);
				if (ret)
				{
					BE_ERROR("BE_TOP_HAL_SetDispMode error(%d)\n",ret);
					break;
				}
			}
		}break;
		default:
			ret = -EINVAL;
	}

	return ret;
}

static int v4l2_vbe_vidioc_g_ctrl(struct file *file, void *__fh, struct v4l2_control *ctrl)
{
	int ret = 0;
	//struct vbe_fh *fh = __fh;

	switch (ctrl->id) {
		case V4L2_CID_EXT_VBE_GSR_STATUS:
		{
			BOOLEAN status;

			ret = BE_TOP_HAL_GetGSRStatus(&status);
			if (ret)
			{
				BE_ERROR("BE_TOP_HAL_GetGSRStatus error(%d)\n",ret);
				break;
			}

			if (status == TRUE)
				ctrl->value = 1;
			else
				ctrl->value = 0;

		}break;
		case V4L2_CID_EXT_VBE_LOCK_STATUS:
		{
			BOOLEAN status;

			ret = OVI_HAL_GetLockStatus(&status);
			if (ret)
			{
				BE_ERROR("OVI_HAL_GetLockStatus error(%d)\n",ret);
				break;
			}

			if (status == TRUE)
				ctrl->value = 1;
			else
				ctrl->value = 0;
		}break;
		case V4L2_CID_EXT_VBE_GSR_STRESS_COUNT:
		{
			UINT32 gsrCnt;

			ret = BE_TOP_HAL_GetGSRStressCount(&gsrCnt);
			if (ret)
			{
				BE_ERROR("BE_TOP_HAL_GetGSRStressCount error(%d)\n",ret);
				break;
			}

			ctrl->value = gsrCnt;

		}break;
		default:
			return -EINVAL;
	}

	BE_PRINT("vbe:id 0x%x (%s), value %d\n", ctrl->id, vbe_ctrl_id_to_str(ctrl->id), ctrl->value);

	return ret;
}

static int v4l2_vbe_compat_vidioc_ext_ctrls(struct v4l2_ext_control *ctrl)
{
	int ret = 0;
	#if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 36)
	#ifdef CONFIG_COMPAT
	switch (ctrl->id) {
		case V4L2_CID_EXT_VBE_DGA4CH:
		{
			struct v4l2_ext_vbe_dga4ch arg_buf;
			if(copy_from_user(&arg_buf,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_dga4ch)))
			{
				BE_ERROR("copy_from_user error\n");
			}

			arg_buf.pBlueGammaTable = (unsigned int *)(uintptr_t)arg_buf.compat_data_blue;
			arg_buf.pGreenGammaTable = (unsigned int *)(uintptr_t)arg_buf.compat_data_green;
			arg_buf.pRedGammaTable = (unsigned int *)(uintptr_t)arg_buf.compat_data_red;
			arg_buf.pWhiteGammaTable = (unsigned int *)(uintptr_t)arg_buf.compat_data_white;

			if(copy_to_user((void __user *)ctrl->string,&arg_buf,sizeof(struct v4l2_ext_vbe_dga4ch)))
			{
				BE_ERROR("copy_to_user error\n");
			}
		}break;
		case V4L2_CID_EXT_VBE_TSCIC:
		{
			struct v4l2_ext_vbe_panel_tscic arg_buf;
			if(copy_from_user(&arg_buf,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_panel_tscic)))
			{
				BE_ERROR("copy_from_user error\n");
			}

			arg_buf.u8pControlTbl = (unsigned char *)(uintptr_t)arg_buf.compat_data_ctrl;
			arg_buf.u32pTSCICTbl = (unsigned int *)(uintptr_t)arg_buf.compat_data_tscic;

			if(copy_to_user((void __user *)ctrl->string,&arg_buf,sizeof(struct v4l2_ext_vbe_panel_tscic)))
			{
				BE_ERROR("copy_to_user error\n");
			}
		}break;
		case V4L2_CID_EXT_VBE_MPLUS_DATA:
		{
			struct v4l2_ext_vbe_mplus_data arg_buf;
			if(copy_from_user(&arg_buf,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_mplus_data)))
			{
				BE_ERROR("copy_from_user error\n");
			}

			arg_buf.pRegisterSet = (void *)(uintptr_t)arg_buf.compat_data;

			if(copy_to_user((void __user *)ctrl->string,&arg_buf,sizeof(struct v4l2_ext_vbe_mplus_data)))
			{
				BE_ERROR("copy_to_user error\n");
			}
		}break;
		case V4L2_CID_EXT_VBE_VCOM_PAT_DRAW:
		{
			struct v4l2_ext_vbe_vcom_pat_draw arg_buf;
			if(copy_from_user(&arg_buf,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_vcom_pat_draw)))
			{
				BE_ERROR("copy_from_user error\n");
			}

			arg_buf.vcomPattern = (unsigned short *)(uintptr_t)arg_buf.compat_data;

			if(copy_to_user((void __user *)ctrl->string,&arg_buf,sizeof(struct v4l2_ext_vbe_vcom_pat_draw)))
			{
				BE_ERROR("copy_to_user error\n");
			}
		}break;
		case V4L2_CID_EXT_VBE_PWM_PARAM:
		{
			struct v4l2_ext_vbe_pwm_param arg_buf;
			if(copy_from_user(&arg_buf,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_pwm_param)))
			{
				BE_ERROR("copy_from_user error\n");
			}

			arg_buf.pstPWMParam = (unsigned short *)(uintptr_t)arg_buf.compat_data;

			if(copy_to_user((void __user *)ctrl->string,&arg_buf,sizeof(struct v4l2_ext_vbe_pwm_param)))
			{
				BE_ERROR("copy_to_user error\n");
			}
		}break;
		case V4L2_CID_EXT_VBE_LSR:
		{
			struct v4l2_ext_vbe_panel_lsr_info arg_buf;
			if(copy_from_user(&arg_buf,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_panel_lsr_info)))
			{
				BE_ERROR("copy_from_user error\n");
			}

			arg_buf.pLsrTable = (unsigned int *)(uintptr_t)arg_buf.compat_data_lsrtable;

			if(copy_to_user((void __user *)ctrl->string,&arg_buf,sizeof(struct v4l2_ext_vbe_panel_lsr_info)))
			{
				BE_ERROR("copy_to_user error\n");
			}
		}break;
		case V4L2_CID_EXT_VBE_GSR:
		{
			struct v4l2_ext_vbe_panel_gsr_info arg_buf;
			if(copy_from_user(&arg_buf,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_panel_gsr_info)))
			{
				BE_ERROR("copy_from_user error\n");
			}

			arg_buf.pGsrTable = (unsigned int *)(uintptr_t)arg_buf.compat_data_gsrtable;

			if(copy_to_user((void __user *)ctrl->string,&arg_buf,sizeof(struct v4l2_ext_vbe_panel_gsr_info)))
			{
				BE_ERROR("copy_to_user error\n");
			}
		}break;
		case V4L2_CID_EXT_VBE_OSD_GAIN:
		{
			struct v4l2_ext_vbe_panel_osd_gain_info arg_buf;
			if(copy_from_user(&arg_buf,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_panel_osd_gain_info)))
			{
				BE_ERROR("copy_from_user error\n");
			}

			arg_buf.levelval = (unsigned int *)(uintptr_t)arg_buf.compat_data_levelval;

			if(copy_to_user((void __user *)ctrl->string,&arg_buf,sizeof(struct v4l2_ext_vbe_panel_osd_gain_info)))
			{
				BE_ERROR("copy_to_user error\n");
			}
		}break;
		case V4L2_CID_EXT_VBE_ALPHA_OSD:
		{
			struct v4l2_ext_vbe_panel_alpha_osd_info arg_buf;
			if(copy_from_user(&arg_buf,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_panel_alpha_osd_info)))
			{
				BE_ERROR("copy_from_user error\n");
			}

			arg_buf.alphaTable = (unsigned int *)(uintptr_t)arg_buf.compat_data_alphatable;

			if(copy_to_user((void __user *)ctrl->string,&arg_buf,sizeof(struct v4l2_ext_vbe_panel_alpha_osd_info)))
			{
				BE_ERROR("copy_to_user error\n");
			}
		}break;
		default:
			break;
	}
	#endif
	#endif
	return ret;
}

static void vbe_disp_transpanelparams(struct v4l2_ext_vbe_panel_info *v4l2PanelInfo, LX_OVI_DISPLAY_INFO_T *lxDispInfo)
{
	struct v4l2_ext_vbe_panel_info stV4l2PanelInfo;
	LX_OVI_DISPLAY_INFO_T stLxDispInfo;

	memcpy((void *)&stV4l2PanelInfo, (void *)v4l2PanelInfo, sizeof(struct v4l2_ext_vbe_panel_info));

	switch(stV4l2PanelInfo.panelInterface)
	{
		case V4L2_EXT_VBE_PANEL_LVDS:
			stLxDispInfo.panelInterface = LX_OVI_PANEL_LVDS;
			break;
		case V4L2_EXT_VBE_PANEL_EPI:
			stLxDispInfo.panelInterface = LX_OVI_PANEL_EPI;
			break;
		case V4L2_EXT_VBE_PANEL_EPI_QSAC:
			stLxDispInfo.panelInterface = LX_OVI_PANEL_EPI_QSAC;
			break;
		case V4L2_EXT_VBE_PANEL_Vx1:
			stLxDispInfo.panelInterface = LX_OVI_PANEL_VX1;
			break;
		case V4L2_EXT_VBE_PANEL_CEDS:
			stLxDispInfo.panelInterface = LX_OVI_PANEL_CEDS;
			break;
		default:
			stLxDispInfo.panelInterface = LX_OVI_PANEL_INTERFACE_MAX;
	}

	switch(stV4l2PanelInfo.panelResolution)
	{
		case V4L2_EXT_VBE_PANEL_RESOLUTION_1024X768:
			stLxDispInfo.panelResolution = LX_OVI_PANEL_RESOLUTION_1024X768;
			break;
		case V4L2_EXT_VBE_PANEL_RESOLUTION_1280X720:
			stLxDispInfo.panelResolution = LX_OVI_PANEL_RESOLUTION_1280X720;
			break;
		case V4L2_EXT_VBE_PANEL_RESOLUTION_1366X768:
			stLxDispInfo.panelResolution = LX_OVI_PANEL_RESOLUTION_1366X768;
			break;
		case V4L2_EXT_VBE_PANEL_RESOLUTION_1920X1080:
			stLxDispInfo.panelResolution = LX_OVI_PANEL_RESOLUTION_1920X1080;
			break;
		case V4L2_EXT_VBE_PANEL_RESOLUTION_2560X1080:
			stLxDispInfo.panelResolution = LX_OVI_PANEL_RESOLUTION_2560X1080;
			break;
		case V4L2_EXT_VBE_PANEL_RESOLUTION_3840X2160:
			stLxDispInfo.panelResolution = LX_OVI_PANEL_RESOLUTION_3840X2160;
			break;
		case V4L2_EXT_VBE_PANEL_RESOLUTION_5120X2160:
			stLxDispInfo.panelResolution = LX_OVI_PANEL_RESOLUTION_5120X2160;
			break;
		case V4L2_EXT_VBE_PANEL_RESOLUTION_7680X4320:
			stLxDispInfo.panelResolution = LX_OVI_PANEL_RESOLUTION_7680X4320;
			break;
		default:
			stLxDispInfo.panelResolution = LX_OVI_PANEL_RESOLUTION_MAX;
	}

	switch(stV4l2PanelInfo.frcType)
	{
		case V4L2_EXT_VBE_FRC_CHIP_INTERNAL:
			stLxDispInfo.frcChipType = LX_OVI_FRC_CHIP_INTERNAL;
			break;
		default:
			stLxDispInfo.frcChipType = LX_OVI_FRC_CHIP_NONE;
	}

	switch(stV4l2PanelInfo.panelCellType)
	{
		case V4L2_EXT_VBE_PANEL_CELL_TYPE_RGBW:
			stLxDispInfo.panelCellType = LX_OVI_PANEL_CELL_RGBW;
			break;
		default:
			stLxDispInfo.panelCellType = LX_OVI_PANEL_CELL_RGB;
	}

	switch(stV4l2PanelInfo.panelVersion)
	{
		case V4L2_EXT_VBE_PANEL_V16:
			stLxDispInfo.panelVersion = LX_OVI_PANEL_V16;
			break;
		case V4L2_EXT_VBE_PANEL_V17:
			stLxDispInfo.panelVersion = LX_OVI_PANEL_V17;
			break;
		case V4L2_EXT_VBE_PANEL_V18:
			stLxDispInfo.panelVersion = LX_OVI_PANEL_V18;
			break;
		default:
			stLxDispInfo.panelVersion = LX_OVI_PANEL_MAX;
	}

	switch(stV4l2PanelInfo.panelInch)
	{
		case V4L2_EXT_VBE_PANEL_INCH_32:
			stLxDispInfo.panelInch = LX_OVI_PANEL_INCH_32;
			break;
		case V4L2_EXT_VBE_PANEL_INCH_42:
			stLxDispInfo.panelInch = LX_OVI_PANEL_INCH_42;
			break;
		case V4L2_EXT_VBE_PANEL_INCH_43:
			stLxDispInfo.panelInch = LX_OVI_PANEL_INCH_43;
			break;
		case V4L2_EXT_VBE_PANEL_INCH_47:
			stLxDispInfo.panelInch = LX_OVI_PANEL_INCH_47;
			break;
		case V4L2_EXT_VBE_PANEL_INCH_49:
			stLxDispInfo.panelInch = LX_OVI_PANEL_INCH_49;
			break;
		case V4L2_EXT_VBE_PANEL_INCH_50:
			stLxDispInfo.panelInch = LX_OVI_PANEL_INCH_50;
			break;
		case V4L2_EXT_VBE_PANEL_INCH_55:
			stLxDispInfo.panelInch = LX_OVI_PANEL_INCH_55;
			break;
		case V4L2_EXT_VBE_PANEL_INCH_60:
			stLxDispInfo.panelInch = LX_OVI_PANEL_INCH_60;
			break;
		case V4L2_EXT_VBE_PANEL_INCH_65:
			stLxDispInfo.panelInch = LX_OVI_PANEL_INCH_65;
			break;
		case V4L2_EXT_VBE_PANEL_INCH_70:
			stLxDispInfo.panelInch = LX_OVI_PANEL_INCH_70;
			break;
		case V4L2_EXT_VBE_PANEL_INCH_84:
			stLxDispInfo.panelInch = LX_OVI_PANEL_INCH_84;
			break;
		case V4L2_EXT_VBE_PANEL_INCH_86:
			stLxDispInfo.panelInch = LX_OVI_PANEL_INCH_86;
			break;
		default:
			stLxDispInfo.panelInch = LX_OVI_PANEL_INCH_MAX;
	}

	switch(stV4l2PanelInfo.panelMaker)
	{
		case V4L2_EXT_VBE_PANEL_MAKER_LGD:
			stLxDispInfo.panelMaker = LX_OVI_PANEL_MAKER_LGD;
			break;
		case V4L2_EXT_VBE_PANEL_MAKER_AUO:
			stLxDispInfo.panelMaker = LX_OVI_PANEL_MAKER_AUO;
			break;
		case V4L2_EXT_VBE_PANEL_MAKER_SHARP:
			stLxDispInfo.panelMaker = LX_OVI_PANEL_MAKER_SHARP;
			break;
		case V4L2_EXT_VBE_PANEL_MAKER_BOE:
			stLxDispInfo.panelMaker = LX_OVI_PANEL_MAKER_BOE;
			break;
		case V4L2_EXT_VBE_PANEL_MAKER_INNOLUX:
			stLxDispInfo.panelMaker = LX_OVI_PANEL_MAKER_INNOLUX;
			break;
		default:
			stLxDispInfo.panelMaker = LX_OVI_PANEL_MAKER_MAX;
	}

	switch(stV4l2PanelInfo.panelBacklightType)
	{
		case V4L2_EXT_VBE_PANEL_BL_EDGE_LED:
			stLxDispInfo.panelBacklight = LX_OVI_PANEL_BACKLIGHT_EDGE_LED;
			break;
		case V4L2_EXT_VBE_PANEL_BL_DIRECT_L:
			stLxDispInfo.panelBacklight = LX_OVI_PANEL_BACKLIGHT_DIRECT_L;
			break;
		case V4L2_EXT_VBE_PANEL_BL_OLED:
			stLxDispInfo.panelBacklight = LX_OVI_PANEL_BACKLIGHT_OLED;
			break;
		default:
			stLxDispInfo.panelBacklight = LX_OVI_PANEL_BACKLIGHT_MAX;
	}

	switch(stV4l2PanelInfo.panelLedBarType)
	{
		case V4L2_EXT_VBE_PANEL_LED_BAR_6:
			stLxDispInfo.panelLedBar = LX_OVI_PANEL_LED_BAR_6;
			break;
		case V4L2_EXT_VBE_PANEL_LED_BAR_12:
			stLxDispInfo.panelLedBar = LX_OVI_PANEL_LED_BAR_12;
			break;
		case V4L2_EXT_VBE_PANEL_LED_BAR_36:
			stLxDispInfo.panelLedBar = LX_OVI_PANEL_LED_BAR_36;
			break;
		case V4L2_EXT_VBE_PANEL_LED_BAR_40:
			stLxDispInfo.panelLedBar = LX_OVI_PANEL_LED_BAR_40;
			break;
		case V4L2_EXT_VBE_PANEL_LED_BAR_48:
			stLxDispInfo.panelLedBar = LX_OVI_PANEL_LED_BAR_48;
			break;
		case V4L2_EXT_VBE_PANEL_LED_BAR_50:
			stLxDispInfo.panelLedBar = LX_OVI_PANEL_LED_BAR_50;
			break;
		case V4L2_EXT_VBE_PANEL_LED_BAR_96:
			stLxDispInfo.panelLedBar = LX_OVI_PANEL_LED_BAR_96;
			break;
		default:
			stLxDispInfo.panelLedBar = LX_OVI_PANEL_LED_BAR_MAX;
	}

	switch(stV4l2PanelInfo.panelFrameRate)
	{
		case V4L2_EXT_VBE_PANEL_FRAMERATE_60HZ:
			stLxDispInfo.panelFramerate = LX_OVI_PANEL_FRAMERATE_60HZ;
			break;
		case V4L2_EXT_VBE_PANEL_FRAMERATE_120HZ:
			stLxDispInfo.panelFramerate = LX_OVI_PANEL_FRAMERATE_120HZ;
			break;
		default:
			stLxDispInfo.panelFramerate = LX_OVI_PANEL_FRAMERATE_MAX;
	}

	switch(stV4l2PanelInfo.lvdsColorDepth)
	{
		case V4L2_EXT_VBE_LVDS_COLOR_DEPTH_8BIT:
			stLxDispInfo.lvdsBit = LX_OVI_8BIT;
			break;
		case V4L2_EXT_VBE_LVDS_COLOR_DEPTH_10BIT:
			stLxDispInfo.lvdsBit = LX_OVI_10BIT;
			break;
		default:
			stLxDispInfo.lvdsBit = LX_OVI_BIT_MAX;
	}

	switch(stV4l2PanelInfo.lvdsType)
	{
		case V4L2_EXT_VBE_LVDS_TYPE_VESA:
			stLxDispInfo.lvdsType = LX_OVI_LVDS_OUT_VESA;
			break;
		case V4L2_EXT_VBE_LVDS_TYPE_JEIDA:
			stLxDispInfo.lvdsType = LX_OVI_LVDS_OUT_JEIDA;
			break;
		default:
			stLxDispInfo.lvdsType = LX_OVI_LVDS_OUT_MAX;
	}

	switch(stV4l2PanelInfo.dispOutLaneBW)
	{
		case V4L2_EXT_VBE_PANEL_BANDWIDTH_1_5G:
			stLxDispInfo.dispOutLaneBw = LX_OVI_OUTPUT_LANE_BANDWIDTH_1_5G;
			break;
		case V4L2_EXT_VBE_PANEL_BANDWIDTH_2_1G:
			stLxDispInfo.dispOutLaneBw = LX_OVI_OUTPUT_LANE_BANDWIDTH_2_1G;
			break;
		case V4L2_EXT_VBE_PANEL_BANDWIDTH_3_0G:
			stLxDispInfo.dispOutLaneBw = LX_OVI_OUTPUT_LANE_BANDWIDTH_3_0G;
			break;
		default:
			stLxDispInfo.dispOutLaneBw = LX_OVI_OUTPUT_LANE_BANDWIDTH_DEFAULT;
	}

	stLxDispInfo.userSpecificOption.all = stV4l2PanelInfo.userSpecificOption.all;

	memcpy((void *)lxDispInfo, (void *)&stLxDispInfo, sizeof(LX_OVI_DISPLAY_INFO_T));

	return;
}

static int vbe_set_ctrl(struct v4l2_ext_control *ctrl)
{
	int ret = 0;

	if (!ctrl || !ctrl->string)
	{
		BE_ERROR("ctrl is null\n");
		return -EINVAL;
	}

	v4l2_vbe_compat_vidioc_ext_ctrls(ctrl);

	switch (ctrl->id) {
		case V4L2_CID_EXT_VBE_INIT:
		{
			LX_OVI_DISPLAY_INFO_T lxParams;
			LX_BE_FRC_CFG_T lxFrcParams;
			LX_BE_FRC_CFG_T *p_info = &(gBeFrcInfo.cfg);
			struct v4l2_ext_vbe_panel_info param;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_panel_info)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			lxFrcParams.cfg_type = LX_BE_FRC_CFG_TYPE_USE;
			lxFrcParams.use_type = (param.frcType == V4L2_EXT_VBE_FRC_CHIP_INTERNAL) ? 0:1;
			lxFrcParams.dfr_type = 0xff;

			BE_FRC_HAL_SetConfig(&lxFrcParams);

			/* update frc info */
			p_info->cfg_type |= lxFrcParams.cfg_type;
			if (lxFrcParams.cfg_type&LX_BE_FRC_CFG_TYPE_USE)
				p_info->use_type = lxFrcParams.use_type;
			if (lxFrcParams.cfg_type&LX_BE_FRC_CFG_TYPE_DFR)
				p_info->dfr_type = lxFrcParams.dfr_type;

			vbe_disp_transpanelparams(&param, &lxParams);

			ret = OVI_HAL_SetDisplayOption(&lxParams);
			if (ret)
			{
				BE_ERROR("OVI_HAL_SetDisplayOption error(%d)\n",ret);
				break;
			}
		}break;
		case V4L2_CID_EXT_VBE_RESUME:
		{
			LX_OVI_DISPLAY_INFO_T lxParams;
			LX_BE_FRC_CFG_T lxFrcParams;
			LX_BE_FRC_CFG_T *p_info = &(gBeFrcInfo.cfg);
			struct v4l2_ext_vbe_panel_info param;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_panel_info)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			lxFrcParams.cfg_type = LX_BE_FRC_CFG_TYPE_USE;
			lxFrcParams.use_type = (param.frcType == V4L2_EXT_VBE_FRC_CHIP_INTERNAL) ? 0:1;
			lxFrcParams.dfr_type = 0xff;

			BE_FRC_HAL_SetConfig(&lxFrcParams);

			/* update frc info */
			p_info->cfg_type |= lxFrcParams.cfg_type;
			if (lxFrcParams.cfg_type&LX_BE_FRC_CFG_TYPE_USE)
				p_info->use_type = lxFrcParams.use_type;
			if (lxFrcParams.cfg_type&LX_BE_FRC_CFG_TYPE_DFR)
				p_info->dfr_type = lxFrcParams.dfr_type;

			vbe_disp_transpanelparams(&param, &lxParams);

			ret = OVI_HAL_DisplayResume(&lxParams);
			if (ret)
			{
				BE_ERROR("OVI_HAL_DisplayResume error(%d)\n",ret);
				break;
			}
		}break;
		case V4L2_CID_EXT_VBE_SSC:
		{
			LX_OVI_SPREAD_SPECTRUM_T lxParams;
			struct v4l2_ext_vbe_ssc param;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_ssc)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			lxParams.bEnable = param.on_off;
			lxParams.u16Period = param.period;
			lxParams.eSpreadRatio = param.percent;

			ret = OVI_HAL_SetSpreadSpectrum(&lxParams);
			if (ret)
			{
				BE_ERROR("OVI_HAL_SetSpreadSpectrum error(%d)\n",ret);
				break;
			}
		}break;
		case V4L2_CID_EXT_VBE_MIRROR:
		{
			struct v4l2_ext_vbe_mirror param;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_mirror)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			OVI_HAL_ProcHandler(OVI_HAL_PROC_ID_MIRROR_VERTICAL_INFO,NULL,(void *)&param.bIsV);
			
			ret = BE_TOP_HAL_SetVideoVReverse((BOOLEAN)param.bIsV);
			if (ret)
			{
				BE_ERROR("BE_TOP_HAL_SetVideoVReverse error(%d)\n",ret);
			}

			ret = OVI_HAL_SetLvdsHReverse((BOOLEAN)param.bIsH);
			if (ret)
			{
				BE_ERROR("OVI_HAL_SetLvdsHReverse error(%d)\n",ret);
				break;
			}

			ret = OVI_HAL_SetTconHReverse((BOOLEAN)param.bIsH);
			if (ret)
			{
				BE_ERROR("OVI_HAL_SetTconHReverse error(%d)\n",ret);
				break;
			}
		}break;
		case V4L2_CID_EXT_VBE_MPLUS_MODE:
		{
			enum v4l2_ext_vbe_mplus_mode param;
			LX_OVI_TCON_MLE_MODE_T lxParam;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(enum v4l2_ext_vbe_mplus_mode)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}
			
			switch(param)
			{
				case V4L2_EXT_VBE_MPLUS_MPLUS_MODE0:
					lxParam = LX_OVI_TCON_HIGH_LUM1_MSE_ON;
					break;
				case V4L2_EXT_VBE_MPLUS_MPLUS_MODE1:
					lxParam = LX_OVI_TCON_HIGH_LUM2;
					break;
				case V4L2_EXT_VBE_MPLUS_MPLUS_MODE2:
					lxParam = LX_OVI_TCON_LOW_POWER1;
					break;
				case V4L2_EXT_VBE_MPLUS_MPLUS_MODE3:
					lxParam = LX_OVI_TCON_MLE_MODE_OFF;
					break;
				case V4L2_EXT_VBE_MPLUS_MPLUS_MODE4:
					lxParam = LX_OVI_TCON_HIGH_LUM1_MSE_OFF;
					break;
				case V4L2_EXT_VBE_MPLUS_MPLUS_MODE5:
					lxParam = LX_OVI_TCON_LOW_POWER2;
					break;
				case V4L2_EXT_VBE_MPLUS_MPLUS_MODE6:
					lxParam = LX_OVI_TCON_LOW_POWER2_SC_OFF;
					break;
				case V4L2_EXT_VBE_MPLUS_MPLUS_MODE7:
					lxParam = LX_OVI_TCON_BOE_CINEMA;
					break;
				case V4L2_EXT_VBE_MPLUS_MPLUS_MODE8:
					lxParam = LX_OVI_TCON_BOE_VIVID;
					break;
				case V4L2_EXT_VBE_MPLUS_MPLUS_MODE9:
					lxParam = LX_OVI_TCON_BOE_UTUBE0;
					break;
				case V4L2_EXT_VBE_MPLUS_MPLUS_MODE10:
					lxParam = LX_OVI_TCON_BOE_UTUBE1;
					break;
				default :
					lxParam = LX_OVI_TCON_MLE_MODE_OFF;
					break;
			}
			
			ret = OVI_HAL_SetMleMode(lxParam);
			if (ret)
			{
				BE_ERROR("OVI_HAL_SetMleMode error(%d)\n",ret);
				break;
			}
		}break;
		case V4L2_CID_EXT_VBE_DGA4CH:
		{
			struct v4l2_ext_vbe_dga4ch param;
			LX_OVI_TCON_GAMMA_RGBW_T lxParam;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_dga4ch)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			lxParam.bGammaLut.pData = param.pBlueGammaTable;
			lxParam.bGammaLut.sizeNum = V4L2_GAMMA_LUT_SIZENUM;
			lxParam.gGammaLut.pData = param.pGreenGammaTable;
			lxParam.gGammaLut.sizeNum = V4L2_GAMMA_LUT_SIZENUM;
			lxParam.rGammaLut.pData = param.pRedGammaTable;
			lxParam.rGammaLut.sizeNum = V4L2_GAMMA_LUT_SIZENUM;
			lxParam.wGammaLut.pData = param.pWhiteGammaTable;
			lxParam.wGammaLut.sizeNum = V4L2_GAMMA_LUT_SIZENUM;

			ret = OVI_HAL_SetGammaRGBW(&lxParam);
			if (ret)
			{
				BE_ERROR("OVI_HAL_SetGammaRGBW error(%d)\n",ret);
				break;
			}
		}break;
		case V4L2_CID_EXT_VBE_MPLUS_PARAM:
		{
			struct v4l2_ext_vbe_mplus_param param;
			UINT32 regVal;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_mplus_param)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			OVI_REG_RD(0xC907A230, regVal);
			regVal = (regVal & (~0xFF)) | ((UINT32)(param.nFrameGainLimit >> 8) & 0xFF);
			OVI_REG_WR(0xC907A230, regVal);

			OVI_REG_RD(0xC907A234, regVal);
			regVal = (regVal & (~0xFF)) | ((UINT32)param.nFrameGainLimit & 0xFF);
			OVI_REG_WR(0xC907A234, regVal);

			OVI_REG_RD(0xC907A2DC, regVal);
			regVal = (regVal & (~0xFF)) | ((UINT32)(param.nPixelGainLimit >> 8) & 0xFF);
			OVI_REG_WR(0xC907A2DC, regVal);

			OVI_REG_RD(0xC907A2E0, regVal);
			regVal = (regVal & (~0xFF)) | ((UINT32)param.nPixelGainLimit & 0xFF);
			OVI_REG_WR(0xC907A2E0, regVal);

		}break;
		case V4L2_CID_EXT_VBE_INNER_PATTERN:
		{
			struct v4l2_ext_vbe_inner_pattern param;
			LX_BE_DEBUG_DISPLAY_T lxDebugParam;
			LX_OVI_TCON_PATTERN_GEN_T lxPatParam;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_inner_pattern)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			memset(&lxDebugParam, 0xFF, sizeof(LX_BE_DEBUG_DISPLAY_T));
			lxPatParam.bUseInternalSync = FALSE;

			if(param.bOnOff == 0xff)
			{
				lxDebugParam.u8LEDDebugDisplay = 0;
				ret = BE_TOP_HAL_SetDebugDisplay(&lxDebugParam);

			    lxPatParam.eMode = LX_OVI_TCON_TPG_OFF;
				ret = OVI_HAL_SetPatternGenerator(&lxPatParam);
			}
			else
			{
				switch(param.ip)
				{
					case 2:	//DPE
					{
						if (param.bOnOff == 0)
						{
							lxDebugParam.u8LEDDebugDisplay = 0;
						}
						else {
							/* Ctrl = OFF */
							lxDebugParam.u8LEDDebugDisplay = param.type;
						}
						ret = BE_TOP_HAL_SetDebugDisplay(&lxDebugParam);
					}
					break;
					case 3:	//TCON
					{
						if(param.bOnOff == 0) //off
						{
							lxPatParam.eMode = LX_OVI_TCON_TPG_OFF;
						}
						else
						{
							lxPatParam.eMode = param.type;
						}
						OVI_HAL_SetPatternGenerator(&lxPatParam);
					}
					break;
					default:
					break;
				}
			}
		}break;
		case V4L2_CID_EXT_VBE_TSCIC:
		{
			struct v4l2_ext_vbe_panel_tscic param;
			LX_OVI_TCON_TSCIC_T lxParam;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_panel_tscic)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			lxParam.pu8ControlTbl = param.u8pControlTbl;
			lxParam.u32Ctrlsize = param.u32Ctrlsize;
			lxParam.pu32TscicTbl = param.u32pTSCICTbl;
			lxParam.u32TscicSize = param.u32Tscicsize;

			ret = OVI_HAL_SetTscic(&lxParam);
			if (ret)
			{
				BE_ERROR("OVI_HAL_SetTscic error(%d)\n",ret);
				break;
			}
		}break;
		case V4L2_CID_EXT_VBE_MPLUS_DATA:
		{
			struct v4l2_ext_vbe_mplus_data param;
			LX_OVI_TCON_FW_DWLD_T lxParam;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_mplus_data)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			if(param.pRegisterSet == NULL)
			{
				BE_ERROR("Data is null");
				ret = NOT_OK;
				break;
			}

			switch(param.nPanelMaker)
			{
				case 1:
					lxParam.type = LX_OVI_TCON_FW_BOE;
					lxParam.sizeNum = V4L2_BOE_MPLUS_LUT_SIZENUM;
					break;
				case 0:
				default :
					lxParam.type = LX_OVI_TCON_FW_LGD;
					lxParam.sizeNum = V4L2_LGD_MPLUS_LUT_SIZENUM;
					break;
			}
			lxParam.pData = param.pRegisterSet;
			lxParam.read = FALSE;

			ret = OVI_HAL_UpdateFirmware(&lxParam);
			if (ret)
			{
				BE_ERROR("OVI_HAL_UpdateFirmware error(%d)\n",ret);
				break;
			}
		}break;
		case V4L2_CID_EXT_VBE_PWM_APPLY_PARAM:
		{
			enum v4l2_ext_vbe_pwm_pin_sel_mask param;
			int i;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(enum v4l2_ext_vbe_pwm_pin_sel_mask)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			BE_NOTI("V4L2_CID_EXT_VBE_PWM_APPLY_PARAM MASK:%d \n",param);

			pwmParams.portMask = 0;

			param = (param == V4L2_EXT_VBE_PWM_DEV_PIN_DEFAULT_MASK) ? V4L2_EXT_VBE_PWM_DEV_PIN_ALL_MASK : param;

			for(i = 0; i < LX_BE_PWM_PORT_MAX; i++)
			{
				if( ((gPwmSetParamIdxFlag & param) >> i) & 0x01 )
				{
					pwmParams.portMask |= (0x1<<i);
				}
			}

			gPwmApplyParamIdxFlag |= pwmParams.portMask;

			ret = BE_PWM_HAL_SetPwmParams(&pwmParams);
			if (ret)
			{
				BE_ERROR("BE_PWM_HAL_SetPwmParams error(%d)\n",ret);
				break;
			}

			BE_NOTI("V4L2_CID_EXT_VBE_PWM_APPLY_PARAM SetParamFlag:%d ApplyParamFlag:%d\n",
				gPwmSetParamIdxFlag,gPwmApplyParamIdxFlag);
		}break;
		case V4L2_CID_EXT_VBE_PWM_PARAM:
		{
			struct v4l2_ext_vbe_pwm_param param;
			struct v4l2_ext_vbe_pwm_param_data pwmParam;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_pwm_param)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			if(copy_from_user(&pwmParam,(void __user *)param.pstPWMParam,sizeof(struct v4l2_ext_vbe_pwm_param_data)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			gPwmSetParamIdxFlag |= (0x1 << param.pwmIndex);
			pwmParams.portParams[param.pwmIndex].enable = pwmParam.pwm_enable ? TRUE : FALSE;
			pwmParams.portParams[param.pwmIndex].lockModeEn = pwmParam.pwm_lock ? TRUE : FALSE;

			if(pwmParams.portParams[param.pwmIndex].enable)
				pwmParams.portParams[param.pwmIndex].pwmOutput = BE_PWM_NORMAL;
			else
				pwmParams.portParams[param.pwmIndex].pwmOutput = BE_PWM_LOW;

			pwmParams.portParams[param.pwmIndex].scanningModeEn = pwmParam.pwm_scanning_enable ? TRUE : FALSE;
			pwmParams.portParams[param.pwmIndex].lowPowerModeEn = pwmParam.pwm_low_power_enable ? TRUE : FALSE;
			pwmParams.portParams[param.pwmIndex].adaptFreqEn = pwmParam.pwm_adapt_freq_param.pwm_adapt_freq_enable ? TRUE : FALSE;
			pwmParams.portParams[param.pwmIndex].adaptFreqDb.freq_48nHz = pwmParam.pwm_adapt_freq_param.pwmfreq_48nHz;
			pwmParams.portParams[param.pwmIndex].adaptFreqDb.freq_50nHz = pwmParam.pwm_adapt_freq_param.pwmfreq_50nHz;
			pwmParams.portParams[param.pwmIndex].adaptFreqDb.freq_60nHz = pwmParam.pwm_adapt_freq_param.pwmfreq_60nHz;
			pwmParams.portParams[param.pwmIndex].frequency = pwmParam.pwm_frequency;
			pwmParams.portParams[param.pwmIndex].offset = pwmParam.pwm_pos_start;
			pwmParams.portParams[param.pwmIndex].duty = pwmParam.pwm_duty;
			
			BE_NOTI("V4L2_CID_EXT_VBE_PWM_PARAM Port:%d, Enable:%d, Duty: %d, Freq: %d offset: %d, adpFreqEn: %d setFlag: %d, applyFlag: %d \n",
				param.pwmIndex,pwmParam.pwm_enable,pwmParam.pwm_duty,pwmParam.pwm_frequency,pwmParam.pwm_pos_start,
				pwmParam.pwm_adapt_freq_param.pwm_adapt_freq_enable,gPwmSetParamIdxFlag,gPwmApplyParamIdxFlag);
		}break;
		case V4L2_CID_EXT_VBE_PWM_SET_DUTY:
		{
			struct v4l2_ext_vbe_pwm_duty param;
			UINT32 changeFlag = 0;
			int i;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_pwm_duty)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			BE_DEBUG("V4L2_CID_EXT_VBE_PWM_SET_DUTY MASK:%d, Duty: %d, setFlag: %d, applyFlag: %d \n",
				param.pwmIndex,param.pwm_duty,gPwmSetParamIdxFlag,gPwmApplyParamIdxFlag);

			param.pwmIndex = (param.pwmIndex == V4L2_EXT_VBE_PWM_DEV_PIN_DEFAULT_MASK) ? V4L2_EXT_VBE_PWM_DEV_PIN_ALL_MASK : param.pwmIndex;

			for(i = 0; i < LX_BE_PWM_PORT_MAX; i++)
			{
				if( (((gPwmApplyParamIdxFlag & param.pwmIndex) >> i) & 0x01) && (pwmParams.portParams[i].enable == TRUE))
				{
					pwmParams.portParams[i].duty = param.pwm_duty;

					if (changeFlag == 0)
						changeFlag = 1;
				}
			}

			if(changeFlag == 0)
			{
				BE_ERROR("pwm is not initialized\n");
				ret = NOT_OK;
				break;
			}

			ret = BE_PWM_HAL_SetPwmParams(&pwmParams);
			if (ret)
			{
				BE_ERROR("BE_PWM_HAL_SetPwmParams error(%d)\n",ret);
				break;
			}
		}break;
		case V4L2_CID_EXT_VBE_VCOM_PAT_DRAW:
		{
			struct v4l2_ext_vbe_vcom_pat_draw param;
			LX_OVI_TCON_VCOM_PAT_DATA_T lxParams;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_vcom_pat_draw)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			lxParams.pu16vcomPattern = param.vcomPattern;
			lxParams.sizeNum = param.nSize;
			
			ret = OVI_HAL_SetVCOMPatternData(&lxParams);
			if (ret)
			{
				BE_ERROR("OVI_HAL_SetVCOMPatternData error(%d)\n",ret);
				break;
			}
		}break;
		case V4L2_CID_EXT_VBE_VCOM_PAT_CTRL:
		{
			enum v4l2_ext_vbe_vcom_pat_ctrl param;
			LX_OVI_TCON_VCOM_PAT_CTRL_T lxParams;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(enum v4l2_ext_vbe_vcom_pat_ctrl)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			lxParams = param;
			ret = OVI_HAL_SetVCOMPatternCtrl(lxParams);
			if (ret)
			{
				BE_ERROR("OVI_HAL_SetVCOMPatternCtrl error(%d)\n",ret);
				break;
			}
		}break;
		case V4L2_CID_EXT_VBE_ORBIT:
		{
			struct v4l2_ext_vbe_panel_orbit_info param;
			LX_BE_SET_DEFAULT_PARAM(LX_BE_ORBIT_T,lxParams);
			LX_PE_INF_DISPLAY_T cur_inf_param;
			LX_PE_INF_DISPLAY_T pre_inf_param;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_panel_orbit_info)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			lxParams.bOnOff = param.on_off;
			if (param.orbitmode == V4L2_EXT_VBE_PANEL_ORBIT_STORE_MODE)
			{
				lxParams.bStoreMode = TRUE; // Higher priority than bAutoMode
			}
			else
			{
				lxParams.bAutoMode = param.orbitmode;
				lxParams.bStoreMode = FALSE;
				if (param.orbitmode == V4L2_EXT_VBE_PANEL_ORBIT_JUSTSCAN_MODE)
				{
					lxParams.bOsdOverscan = FALSE;
				}
				else
				{
					lxParams.bOsdOverscan = TRUE;
				}
			}

			ret = BE_TOP_HAL_SetOrbit(&lxParams);
			if (ret)
			{
				BE_ERROR("BE_TOP_HAL_SetOrbit error(%d)\n",ret);
				break;
			}
			cur_inf_param.win_id = 0x0;
			/* get pre display info */
			ret = vpq_hwrap_getpicdisplayinfo((void *)&cur_inf_param);
			cur_inf_param.info_type = LX_PE_INFO_MODE;
			memcpy(&pre_inf_param, &cur_inf_param, sizeof(LX_PE_INF_DISPLAY_T));
			/**
			* causion, these items only in this function :
			* mul_win
			*/
			cur_inf_param.mode.is_orbit= (UINT32)param.on_off;
			/* set default */
			if (pre_inf_param.mode.is_orbit != cur_inf_param.mode.is_orbit)
			{
		 		/* set disp info */
				ret = vpq_hwrap_setpicdisplayinfo((void *)&cur_inf_param);
		 	}
		}break;
		case V4L2_CID_EXT_VBE_LSR:
		{
			struct v4l2_ext_vbe_panel_lsr_info param;
			LX_BE_LSR_T lxParams;
			UINT32 *pBuffer = NULL;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_panel_lsr_info)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			pBuffer = (UINT32 *)vmalloc(sizeof(UINT32));

			if (pBuffer == NULL)
			{
				BE_ERROR("memory allocation error\n");
				ret = NOT_OK;
				break;
			}

			ret = copy_from_user(pBuffer, (void __user *)param.pLsrTable, sizeof(UINT32));
			if (ret)
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;

				if (pBuffer != NULL)
					vfree(pBuffer);
				break;
			}

			lxParams.lsrTbl.pu32Data = param.pLsrTable;
			lxParams.lsrTbl.u32SizeNum = (pBuffer[0] & 0xFF000000) >> 24;
			if (param.lsrstep == V4L2_EXT_VBE_PANEL_LSR_OFF)
				lxParams.u32LsrMode = 0;
			else if (param.lsrstep == V4L2_EXT_VBE_PANEL_LSR_LIGHT)
				lxParams.u32LsrMode = 1;
			else if (param.lsrstep == V4L2_EXT_VBE_PANEL_LSR_STRONG)
				lxParams.u32LsrMode = 2;
			else if (param.lsrstep == V4L2_EXT_VBE_PANEL_LSR_STRONG_OTHERS)
				lxParams.u32LsrMode = 3;
			else if (param.lsrstep == V4L2_EXT_VBE_PANEL_LSR_LIGHT_OTHERS)
				lxParams.u32LsrMode = 4;

			ret = BE_TOP_HAL_SetLSRParam(&lxParams);

			if (pBuffer != NULL)
				vfree(pBuffer);

			if (ret)
			{
				BE_ERROR("BE_TOP_HAL_SetLSRParam error(%d)\n",ret);
				break;
			}
		}break;
		case V4L2_CID_EXT_VBE_GSR:
		{
			struct v4l2_ext_vbe_panel_gsr_info param;
			LX_BE_GSR_T lxParams;
			UINT32 *pBuffer = NULL;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_panel_gsr_info)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			pBuffer = (UINT32 *)vmalloc(sizeof(UINT32));

			if (pBuffer == NULL)
			{
				BE_ERROR("memory allocation error\n");
				ret = NOT_OK;
				break;
			}

			ret = copy_from_user(pBuffer, (void __user *)param.pGsrTable, sizeof(UINT32));
			if (ret)
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;

				if (pBuffer != NULL)
					vfree(pBuffer);
				break;
			}

			lxParams.gsrTbl.pu32Data = param.pGsrTable;
			lxParams.gsrTbl.u32SizeNum = (pBuffer[0] & 0xFF000000) >> 24;

			ret = BE_TOP_HAL_SetGSR(&lxParams);

			if (pBuffer != NULL)
				vfree(pBuffer);

			if (ret)
			{
				BE_ERROR("BE_TOP_HAL_SetGSR error(%d)\n",ret);
				break;
			}
		}break;
		case V4L2_CID_EXT_VBE_OSD_GAIN:
		{
			struct v4l2_ext_vbe_panel_osd_gain_info param;
			LX_BE_OSD_RGB_LEVEL_T lxParams;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_panel_osd_gain_info)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			lxParams.bOnOff = param.on_off;
			lxParams.levelTbl.pu32Data = param.levelval;
			lxParams.levelTbl.u32SizeNum = param.size/sizeof(UINT32);

			ret = BE_TOP_HAL_SetOSDRGBLevel(&lxParams);
			if (ret)
			{
				BE_ERROR("BE_TOP_HAL_SetOSDRGBLevel error(%d)\n",ret);
				break;
			}
		}break;
		default:
			return -EINVAL;
	}

	/* TODO: Update the hardware */

	return ret;
}

static int v4l2_vbe_vidioc_s_ext_ctrls(struct file *file, void *__fh, struct v4l2_ext_controls *ctrls)
{
	//struct vbe_fh *fh = __fh;
	int i, ret = 0;

	if (ctrls->ctrl_class == V4L2_CTRL_CLASS_USER) {
		for (i = 0; i < ctrls->count; i++) {
			struct v4l2_ext_control *ctrl = ctrls->controls + i;

			BE_TRACE("[%d]vbe:id 0x%x (%s)\n", i, ctrl->id, vbe_ctrl_id_to_str(ctrl->id));

			ret = vbe_set_ctrl(ctrl);
			if (ret) {
				ctrls->error_idx = i;
				break;
			}
		}
		return ret;

	}
	return ret;

}

static int vbe_get_ctrl(struct v4l2_ext_control *ctrl)
{
	int ret = 0;

	if (!ctrl || !ctrl->string)
	{
		BE_ERROR("ctrl is null\n");
		return -EINVAL;
	}

	v4l2_vbe_compat_vidioc_ext_ctrls(ctrl);

	switch (ctrl->id) {
		case V4L2_CID_EXT_VBE_MPLUS_PARAM:
		{
			struct v4l2_ext_vbe_mplus_param param;
			UINT32 regVal;

			OVI_REG_RD(0xC907A230, regVal);
			param.nFrameGainLimit = (UINT16)((regVal & 0xFF) << 8);

			OVI_REG_RD(0xC907A234, regVal);
			param.nFrameGainLimit |= (UINT16)(regVal & 0xFF);

			OVI_REG_RD(0xC907A2DC, regVal);
			param.nPixelGainLimit = (UINT16)((regVal & 0xFF) << 8);

			OVI_REG_RD(0xC907A2E0, regVal);
			param.nPixelGainLimit |= (UINT16)(regVal & 0xFF);

			if(copy_to_user((void __user *)ctrl->string,&param,sizeof(struct v4l2_ext_vbe_mplus_param)))
			{
				BE_ERROR("copy_to_user error\n");
				ret = NOT_OK;
				break;
			}
		}break;
		case V4L2_CID_EXT_VBE_MPLUS_DATA:
		{
			struct v4l2_ext_vbe_mplus_data param;
			LX_OVI_TCON_FW_DWLD_T lxParam;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_mplus_data)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			if(param.pRegisterSet == NULL)
			{
				BE_ERROR("Data is null");
				ret = NOT_OK;
				break;
			}

			switch(param.nPanelMaker)
			{
				case 1:
					lxParam.type = LX_OVI_TCON_FW_BOE;
					lxParam.sizeNum = V4L2_BOE_MPLUS_LUT_SIZENUM;
					break;
				case 0:
				default :
					lxParam.type = LX_OVI_TCON_FW_LGD;
					lxParam.sizeNum = V4L2_LGD_MPLUS_LUT_SIZENUM;
					break;
			}
			lxParam.pData = param.pRegisterSet;
			lxParam.read = TRUE;

			ret = OVI_HAL_UpdateFirmware(&lxParam);
			if (ret)
			{
				BE_ERROR("OVI_HAL_UpdateFirmware error(%d)\n",ret);
				break;
			}
		}break;
		case V4L2_CID_EXT_VBE_PWM_PARAM:
		{
			struct v4l2_ext_vbe_pwm_param param;
			struct v4l2_ext_vbe_pwm_param_data pwmData;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_pwm_param)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			pwmData.pwm_enable = pwmParams.portParams[param.pwmIndex].enable;
			pwmData.pwm_lock = pwmParams.portParams[param.pwmIndex].lockModeEn;
			pwmData.pwm_scanning_enable = pwmParams.portParams[param.pwmIndex].scanningModeEn;
			pwmData.pwm_low_power_enable = pwmParams.portParams[param.pwmIndex].lowPowerModeEn;
			pwmData.pwm_adapt_freq_param.pwm_adapt_freq_enable = pwmParams.portParams[param.pwmIndex].adaptFreqEn;
			pwmData.pwm_adapt_freq_param.pwmfreq_48nHz = pwmParams.portParams[param.pwmIndex].adaptFreqDb.freq_48nHz;
			pwmData.pwm_adapt_freq_param.pwmfreq_50nHz = pwmParams.portParams[param.pwmIndex].adaptFreqDb.freq_50nHz;
			pwmData.pwm_adapt_freq_param.pwmfreq_60nHz = pwmParams.portParams[param.pwmIndex].adaptFreqDb.freq_60nHz;
			pwmData.pwm_frequency = pwmParams.portParams[param.pwmIndex].frequency;
			pwmData.pwm_pos_start = pwmParams.portParams[param.pwmIndex].offset;
			pwmData.pwm_duty = pwmParams.portParams[param.pwmIndex].duty;

			if(copy_to_user((void __user *)param.pstPWMParam,&pwmData,sizeof(struct v4l2_ext_vbe_pwm_param_data)))
			{
				BE_ERROR("copy_to_user error\n");
				ret = NOT_OK;
				break;
			}

			BE_NOTI("V4L2_CID_EXT_VBE_PWM_PARAM Port:%d, Enable:%d, Duty: %d, Freq: %d offset: %d, adpFreqEn: %d setFlag: %d, applyFlag: %d \n",
				param.pwmIndex,pwmData.pwm_enable,pwmData.pwm_duty,pwmData.pwm_frequency,pwmData.pwm_pos_start,
				pwmData.pwm_adapt_freq_param.pwm_adapt_freq_enable,gPwmSetParamIdxFlag,gPwmApplyParamIdxFlag);
		}break;
		case V4L2_CID_EXT_VBE_ALPHA_OSD:
		{
			struct v4l2_ext_vbe_panel_alpha_osd_info param;
			LX_BE_LUT_T lxParam;

			if(copy_from_user(&param,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vbe_panel_alpha_osd_info)))
			{
				BE_ERROR("copy_from_user error\n");
				ret = NOT_OK;
				break;
			}

			lxParam.pu32Data = param.alphaTable;
			lxParam.u32SizeNum = param.size/sizeof(UINT32);

			ret = BE_TOP_HAL_GetOSDAlphaAPL(&lxParam);
			if (ret)
			{
				BE_ERROR("BE_TOP_HAL_GetOSDAlphaAPL error(%d)\n",ret);
				break;
			}
		}break;
		default:
			return -EINVAL;
	}
	return ret;
}


static int v4l2_vbe_vidioc_g_ext_ctrls(struct file *file, void *__fh, struct v4l2_ext_controls *ctrls)
{
	//struct vbe_fh *fh = __fh;
	int i, ret = 0;

	if (ctrls->ctrl_class == V4L2_CTRL_CLASS_USER) {
		for (i = 0; i < ctrls->count; i++) {
			struct v4l2_ext_control *ctrl = ctrls->controls + i;

			if (!(ctrl->id == V4L2_CID_EXT_VBE_ALPHA_OSD))
				BE_PRINT("[%d]vbe:id 0x%x (%s)\n", i, ctrl->id, vbe_ctrl_id_to_str(ctrl->id));

			ret = vbe_get_ctrl(ctrl);
			if (ret) {
				ctrls->error_idx = i;
				break;
			}
		}
		return ret;

	}

	return -EINVAL;
}

static int v4l2_vbe_vidioc_querycap(struct file *file, void *__fh, struct v4l2_capability *cap)
{
	//struct vbe_fh *fh = __fh;

	strncpy(cap->card, "v4l2_vbe", sizeof(cap->card)-1);
	strncpy(cap->driver, "v4l2_vbe", sizeof(cap->driver)-1);
	cap->bus_info[0] = 0;
	cap->device_caps = V4L2_CAP_VIDEO_CAPTURE;
	cap->capabilities = cap->device_caps | V4L2_CAP_DEVICE_CAPS;

	return 0;

}

static int v4l2_vbe_vidioc_s_input(struct file *file, void *__fh, unsigned int i)
{
	//struct vbe_fh *fh = __fh;
	//int ret;

	BE_PRINT("vbe: set input %d\n", i);

	return 0;
}

static int v4l2_vbe_vidioc_g_input(struct file *file, void *__fh, unsigned int *i)
{
	//struct vbe_fh *fh = __fh;
	//int ret;

	BE_PRINT("vbe: get input %d\n", *i);

	return 0;
}


static int v4l2_vbe_vidioc_subscribe_event(struct v4l2_fh *__fh, const struct v4l2_event_subscription *sub)
{
	BE_PRINT("de type 0x%x, id 0x%x\n", sub->type, sub->id);

	switch (sub->type)
	{
		/*
		case V4L_VBE_1_EVENT:  // internal mute off
		case V4L_VBE_2_EVENT:  // active window
			return v4l2_event_subscribe(__fh, sub, 32, NULL);
			*/
		default:
			return -EINVAL;
	}
}

static unsigned int v4l2_vbe_poll(struct file *file, poll_table *wait)
{
	struct vbe_fh *fh = (struct adc_fh *)file->private_data;
	int rc = 0;
	unsigned long req_events = poll_requested_events(wait);

	BE_PRINT("vbe:req_events 0x%lx\n", req_events);

	if (v4l2_event_pending(&fh->fh))
		rc |= POLLPRI;
	else
	{
		poll_wait(file, &fh->fh.wait, wait);
		/*
		poll_wait(file, &p->adc_poll_wq, wait);

		if (p->adc_poll & POLLIN)
			rc |= POLLIN;
		if (p->adc_poll & POLLOUT)
			rc |= POLLOUT;
		if (p->adc_poll & POLLERR)
			rc |= POLLERR;
			*/
	}

	BE_PRINT("vbe: rc 0x%x\n", rc);

	return rc;
}

static char *vbe_ctrl_id_to_str(int id)
{
	#define VBE_CASE_ID_TO_STR(_x)		case (_x):return #_x

    switch (id)
	{
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_INIT			  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_RESUME			  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_DISPLAYOUTPUT	  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_MUTE			  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_SSC 			  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_MIRROR			  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_MPLUS_BOEBYPASS   );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_MPLUS_MODE		  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_DGA4CH			  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_MPLUS_PARAM 	  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_INNER_PATTERN	  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_TSCIC			  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_EPI_SCRAMBLE	  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_EPI_10BIT		  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_MPLUS_DATA		  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_PWM_APPLY_PARAM   );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_PWM_PARAM		  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_PWM_INIT		  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_VCOM_PAT_DRAW	  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_VCOM_PAT_CTRL	  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_PWM_SET_DUTY	  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_ORBIT			  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_LSR				  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_CPC				  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_GSR	  		      );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_OSD_GAIN		  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_ALPHA_OSD		  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_GSR_STATUS		  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_LOCK_STATUS		  );
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_DISPLAYOUTPUT_5060HZ);
		VBE_CASE_ID_TO_STR(V4L2_CID_EXT_VBE_GSR_STRESS_COUNT  );
		default:										return "UNKOWN";
	}
}

static int v4l2_vbe_register(void *arg)
{
	int ret;

	BE_PRINT("vbe  %s\n", __func__);

	do{
		/* Won Hur Note : I followed the steps mention at https://lwn.net/Articles/313784/ */
		ret = v4l2_device_register(&v4l2_vbe_pdev.dev, &v4l2_vbe_dev);
		if(ret < 0){
			BE_ERROR(" vbe : v4l2_device_register error[%d]\n", ret);
			break;
		}

		ret = video_register_device(&v4l2_vbe_video_dev, VFL_TYPE_GRABBER, V4L2_VBE_MINOR_NUMBER);
		if (ret < 0) {
			BE_ERROR("video device register error: %d\n", ret);
			return -1;
		}


	} while(0);

	return ret;
}

int v4l2_vbe_set_latency_pattern(BOOLEAN flag, UINT8 win, struct v4l2_ext_vsc_latency_pattern_info *p)
{
	int ret = 0;
	LX_BE_INPUT_LAG_PATTERN_T param;

	if(!p) return -1;
	if(p->r.w > 0 && p->r.h > 0)
		param.enable = 1;
	else
		param.enable = 0;

	param.type = p->p;
	param.hoffset = p->r.x;
	param.voffset = p->r.y;
	param.hsize = p->r.w;
	param.vsize = p->r.h;
	ret = BE_TOP_HAL_SetInputLagPattern(&param);

	BE_NOTI("Latency measure  color[%d], rect[%dx%d]", param.type, param.hsize, param.vsize);

	return ret;
}

