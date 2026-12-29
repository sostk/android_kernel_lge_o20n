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
 *  @author		justine.jeong
 *  @version	1.0
 *  @date		2018-05-29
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
#include <linux/compat.h>

#include <media/v4l2-ctrls.h>
#include <media/v4l2-device.h>
#include <media/v4l2-event.h>
#include <media/v4l2-ioctl.h>
#include <media/videobuf2-v4l2.h>
#include "linux/v4l2-ext/v4l2-controls-ext.h"
#include "linux/v4l2-ext/videodev2-ext.h"

#ifdef ENABLE_UCR
#if 0
#include "linux/v4l2-ext/v4l2-controls-ext_id.h"
#include "linux/v4l2-ext/videodev2-ext_id.h"
#endif
#endif

#include "os_util.h"
#include "debug_util.h"
#include "pe_def.h"
#include "vpq_hwrap.h"
#include "v4l2_vpq.h"
#include "v4l2_vpq_cmn.h"
#include "v4l2_vpq_be.h"
#include "v4l2_vpq_hdr.h"
#include "v4l2_vpq_pe.h"
#include "v4l2_vpq_latency.h"
#include "v4l2_dolby.h"
#include "v4l2_lgsr.h"
#include "pe_kapi.h"
#include "pe_cmn.h"

/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/
enum v4l2_vpq_ioctl_block_type {
	V4L2_VPQ_IOCTL_BLOCK_S_CMN     = 0x00000001,
	V4L2_VPQ_IOCTL_BLOCK_S_PE      = 0x00000002,
	V4L2_VPQ_IOCTL_BLOCK_S_BE      = 0x00000004,
	V4L2_VPQ_IOCTL_BLOCK_S_HDR     = 0x00000008,
	V4L2_VPQ_IOCTL_BLOCK_S_DOVI    = 0x00000010,

	V4L2_VPQ_IOCTL_BLOCK_G_DOVI    = 0x08000000,
	V4L2_VPQ_IOCTL_BLOCK_G_HDR     = 0x10000000,
	V4L2_VPQ_IOCTL_BLOCK_G_BE      = 0x20000000,
	V4L2_VPQ_IOCTL_BLOCK_G_PE      = 0x40000000,
	V4L2_VPQ_IOCTL_BLOCK_G_CMN     = 0x80000000,
};

/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/
#ifndef V4L2_CID_EXT_VPQ_VIDEO_LATENCY
#define V4L2_CID_EXT_VPQ_VIDEO_LATENCY (V4L2_CID_EXT_VPQ_BASE + 37)
#endif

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

/*----------------------------------------------------------------------------------------
	External Function Prototype Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	External Variables
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/
static struct v4l2_device v4l2_vpq_dev;
struct mutex v4l2_vpq_video_device_lock;

struct vpq_fh {
	struct v4l2_fh fh;
// need to add some private data
//	struct vpq_priv *vpq_priv;
};

/*----------------------------------------------------------------------------------------
	Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/
static void __exit v4l2_vpq_device_exit(void);
static int v4l2_vpq_probe(struct platform_device *pdev);
static int v4l2_vpq_remove(struct platform_device *pdev);
static int v4l2_vpq_resume(struct device *dev);
static int v4l2_vpq_suspend(struct device *dev);
static int v4l2_vpq_fh_open(struct file *flie);
static int v4l2_vpq_fh_release(struct file *flie);
static int v4l2_vpq_vidioc_s_ctrl(struct file *file, void *__fh, struct v4l2_control *ctrl);
static int v4l2_vpq_vidioc_g_ctrl(struct file *file, void *__fh, struct v4l2_control *ctrl);
static int v4l2_vpq_compat_vidioc_ext_ctrls(struct v4l2_ext_control *ctrl);
static int vpq_set_ext_ctrl(struct v4l2_ext_control *ctrl);
static int v4l2_vpq_vidioc_s_ext_ctrls(struct file *file, void *__fh, struct v4l2_ext_controls *ctrls);
static int vpq_get_ext_ctrl(struct v4l2_ext_control *ctrl);
static int v4l2_vpq_vidioc_g_ext_ctrls(struct file *file, void *__fh, struct v4l2_ext_controls *ctrls);
static int v4l2_vpq_vidioc_querycap(struct file *file, void *__fh, struct v4l2_capability *cap);
static int v4l2_vpq_vidioc_s_input(struct file *file, void *__fh, unsigned int i);
static int v4l2_vpq_vidioc_g_input(struct file *file, void *__fh, unsigned int *i);
static int v4l2_vpq_vidioc_subscribe_event(struct v4l2_fh *__fh, const struct v4l2_event_subscription *sub);
static unsigned int v4l2_vpq_poll(struct file *file, poll_table *wait);
static int v4l2_vpq_register(void *arg);
static int v4l2_vpq_mmap(struct file *file, struct vm_area_struct *vma);

/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/
static struct platform_device v4l2_vpq_pdev = {
	.name = "v4l2_vpq",
	.id = -1,
};

static struct dev_pm_ops const vpq_pm_ops = {
        .resume = v4l2_vpq_resume,
        .suspend = v4l2_vpq_suspend,
};

static struct platform_driver v4l2_vpq_driver = {
	.probe      = v4l2_vpq_probe,
	.driver     = {
		.name   = "v4l2_vpq",
		.owner  = THIS_MODULE,
		.pm     = &vpq_pm_ops,
	},
	.remove		= v4l2_vpq_remove,
};

static struct v4l2_file_operations v4l2_vpq_fops = {
   .owner          = THIS_MODULE,
   .open           = v4l2_vpq_fh_open,
   .release        = v4l2_vpq_fh_release,
   .unlocked_ioctl = video_ioctl2,
// .read = vb2_fop_read,
// .mmap = vb2_fop_mmap,
   .mmap = v4l2_vpq_mmap,
   .poll = v4l2_vpq_poll,
};

static struct v4l2_ioctl_ops v4l2_vpq_ioctl_ops = {
   .vidioc_querycap                = v4l2_vpq_vidioc_querycap,
   .vidioc_s_ctrl                  = v4l2_vpq_vidioc_s_ctrl,
   .vidioc_g_ctrl                  = v4l2_vpq_vidioc_g_ctrl,
   .vidioc_s_ext_ctrls             = v4l2_vpq_vidioc_s_ext_ctrls,
   .vidioc_g_ext_ctrls             = v4l2_vpq_vidioc_g_ext_ctrls,
   .vidioc_s_input                 = v4l2_vpq_vidioc_s_input,
   .vidioc_g_input                 = v4l2_vpq_vidioc_g_input,
   .vidioc_log_status = v4l2_ctrl_log_status,
   .vidioc_subscribe_event = v4l2_vpq_vidioc_subscribe_event,
   .vidioc_unsubscribe_event = v4l2_event_unsubscribe,
};

static struct video_device v4l2_vpq_video_dev = {
   .v4l2_dev  = &v4l2_vpq_dev,
   .fops      = &v4l2_vpq_fops,
   .ioctl_ops = &v4l2_vpq_ioctl_ops,
   .release   = video_device_release_empty,
   .lock      = &v4l2_vpq_video_device_lock,
   .vfl_dir   = VFL_DIR_RX,
};

static int v4l2_vpq_ioctl_blocking = 0x0;//see v4l2_vpq_ioctl_block_type
static int v4l2_vpq_bypass_block = 0x0;

/*========================================================================================
	Implementation Group
========================================================================================*/

/*========================================================================================
	Staic Function Implementation Group
========================================================================================*/
/* see v4l2_vpq_ioctl_block_type */
int v4l2_vpq_get_ioctl_block(int bit)
{
	int ret = 0;

	if (bit < 32)
	{
		ret = ((v4l2_vpq_ioctl_blocking>>bit)&0x1);
	}
	else if (bit == 98)//forcepattern
	{
		ret = vpq_hwrap_getforcepattern();
	}
	else if (bit == 99)//bypass_block
	{
		ret = v4l2_vpq_bypass_block;
	}

	return ret;
}
/* see v4l2_vpq_ioctl_block_type */
int v4l2_vpq_set_ioctl_block(int bit, int onoff)
{
	int ret = 0;

	if (bit < 32)
	{
		if (onoff == 0)
			v4l2_vpq_ioctl_blocking &= (~(0x1<<bit));
		else
			v4l2_vpq_ioctl_blocking |= (0x1<<bit);
	}
	else if (bit == 98)//forcepattern
	{
		ret = vpq_hwrap_setforcepattern(onoff);
	}
	else if (bit == 99)//bypass_block
	{
		struct v4l2_ext_vpq_cmn_data param;
		unsigned int data[2];
		data[0] = 0x2 | 0x4;
		data[1] = (onoff == 0)? 0:1;
		param.version = 0;
		param.length = sizeof(unsigned int)*2;
		param.wid = 0;
		param.p_data = (unsigned char *)&data;
		ret = vpq_hwrap_setbypassblocks(&param);
		v4l2_vpq_bypass_block = onoff;
	}

	return ret;
}

static int v4l2_vpq_mmap(struct file *file, struct vm_area_struct *vma)
{
	int ret = RET_OK;
	unsigned long start;
	unsigned long len;
	unsigned long off = ((vma->vm_pgoff) << PAGE_SHIFT);
	unsigned int mem_base = 0;
	unsigned int mem_size = 0;
	LX_PE_IPC_SYSTEM_MEM_T lgsr_mem[11];

	PE_PRINT_NOTI("%s entered \n", __func__);

	ret = PE_LGSR_GetMemInfo(lgsr_mem);
	if (ret != RET_OK){
		PE_PRINT_ERROR("PE_LGSR_GetMemInfo() error.\n");
		return -EINVAL;
	}
	mem_base = lgsr_mem[0].base;
	mem_size = lgsr_mem[0].size;
	if (!mem_base){
		PE_PRINT_ERROR("mem_base(%d) error.\n",mem_base);
		return -EINVAL;
	}

	if (!mem_size){
		PE_PRINT_ERROR("mem_size(%d) error.\n",mem_size);
		return -EINVAL;
	}

	start = mem_base & PAGE_MASK; // or 0
	len = PAGE_ALIGN((start & ~PAGE_MASK) + mem_size);

	PE_PRINT_NOTI("MMAP : start - %08lx, len - %08lx, off - %08lx ", start, len, off);

	if ((vma->vm_end - vma->vm_start + off) > len)
	{
		PE_PRINT_ERROR("length is over. start : %lx end : %lx offset : %lx len : %lx\n",
		vma->vm_start, vma->vm_end, off, len);

		return -EINVAL;
	}

	off += start;

	PE_PRINT_NOTI("MMAP : start - %08lx, len - %08lx, off - %08lx ", start, len, vma->vm_pgoff);

	vma->vm_pgoff = off >> PAGE_SHIFT;
	vma->vm_flags |= VM_IO;
	//vma->vm_page_prot = pgprot_noncached(vma->vm_page_prot);
	vma->vm_page_prot = pgprot_writecombine(vma->vm_page_prot);

	return io_remap_pfn_range(vma,vma->vm_start,off >> PAGE_SHIFT,vma->vm_end - vma->vm_start,vma->vm_page_prot);
}

int v4l2_vpq_device_init(void)
{
	PE_PRINT_NOTI("vpq  %s\n", __func__);
	mutex_init(&v4l2_vpq_video_device_lock);
	platform_driver_register(&v4l2_vpq_driver);
	platform_device_register(&v4l2_vpq_pdev);

	//video_set_drvdata(&v4l2_vpq_video_dev, &vpq_pdev);
	v4l2_vpq_register(NULL);
	v4l2_lgsr_register(NULL);

	return 0;
}

static void __exit v4l2_vpq_device_exit(void)
{
	PE_PRINT_NOTI("vpq  %s\n", __func__);

	platform_device_unregister(&v4l2_vpq_pdev);
	platform_driver_unregister(&v4l2_vpq_driver);
}

static int v4l2_vpq_probe(struct platform_device *pdev)
{
	PE_PRINT_NOTI("vpq  %s\n", __func__);

	vpq_hwrap_initialize(0);

	return 0;
}

static int v4l2_vpq_remove(struct platform_device *pdev)
{
	PE_PRINT_NOTI("vpq  %s\n", __func__);

	return 0;
}

static int v4l2_vpq_resume(struct device *dev)
{
	PE_PRINT_NOTI("%s\n", __func__);
    return 0;
}

static int v4l2_vpq_suspend(struct device *dev)
{
	PE_PRINT_NOTI("%s\n", __func__);
    return 0;
}


static int v4l2_vpq_fh_open(struct file *flie)
{
	int ret=0;
//	struct de *p;
	struct vpq_fh *fh;

	PE_PRINT_NOTI("vpq: open...\n");

	fh = kzalloc(sizeof(struct vpq_fh), GFP_KERNEL);
	if (!fh)
	{
		PE_PRINT_NOTI("vpq: allocation of file handle failed \n");
		ret = -ENOMEM;
		return ret;
	}

	v4l2_fh_init(&fh->fh, video_devdata(flie));

	/* open adc */
	ret = 0;

	flie->private_data = fh;
	v4l2_fh_add(&fh->fh);

	/* de initialize */
//	ret = hal_vpq_hwrap_initialize();

	return ret;

fail_fh:
	kfree(fh);
	return ret;

}

static int v4l2_vpq_fh_release(struct file *flie)
{
	int ret=0;
	//struct vpq_fh *fh = flie->private_data;

	PE_PRINT_NOTI("vpq: close\n");

	ret = 0;

	v4l2_fh_release(flie);

//	ret = hal_vpq_hwrap_Uninitialize();

	return ret;
}

static int v4l2_vpq_vidioc_s_ctrl(struct file *file, void *__fh, struct v4l2_control *ctrl)
{
	int ret=0;
	//struct vpq_fh *fh = __fh;

	if (!file || !__fh || !ctrl)
	{
		PE_PRINT_ERROR("null\n");
		return -EINVAL;
	}

	PE_PRINT_TRACE("vpq:id 0x%x (%s), value %d, block:0x%08x\n",ctrl->id,vpq_ctrl_id_to_str(ctrl->id),ctrl->value,v4l2_vpq_ioctl_blocking);

	switch (ctrl->id) {
		case V4L2_CID_EXT_VPQ_INIT:
		case V4L2_CID_EXT_VPQ_LOW_DELAY_MODE:
		case V4L2_CID_EXT_VPQ_TESTPATTERN:
		case V4L2_CID_EXT_VPQ_REAL_CINEMA:
		case V4L2_CID_EXT_VPQ_DYNAMIC_CONTRAST_COLOR_GAIN:
		case V4L2_CID_EXT_VPQ_STEREO_FACE_CTRL:
			if (v4l2_vpq_ioctl_blocking & V4L2_VPQ_IOCTL_BLOCK_S_PE)	break;
			ret = v4l2_vpq_vidioc_s_ctrl_pe(file, __fh, ctrl);
			break;
		case V4L2_CID_EXT_LED_DB_IDX:
		case V4L2_CID_EXT_LED_EN:
		case V4L2_CID_EXT_LED_FIN:
		case V4L2_CID_EXT_MEMC_INIT:
		case V4L2_CID_EXT_MEMC_LOW_DELAY_MODE:
		case V4L2_CID_EXT_MEMC_MOTION_PRO:
		case V4L2_CID_EXT_DOLBY_PWM_RATIO:
			if (v4l2_vpq_ioctl_blocking & V4L2_VPQ_IOCTL_BLOCK_S_BE)	break;
			ret = v4l2_vpq_vidioc_s_ctrl_be(file, __fh, ctrl);
			break;
		case V4L2_CID_EXT_HDR_INV_GAMMA:
			if (v4l2_vpq_ioctl_blocking & V4L2_VPQ_IOCTL_BLOCK_S_HDR)	break;
			ret = v4l2_vpq_vidioc_s_ctrl_hdr(file, __fh, ctrl);
			break;
		case V4L2_CID_EXT_AIPQ_SQM_MODE:
		case V4L2_CID_EXT_AIPQ_SR_MODE:
			ret = 0;
			break;
		default:
			ret = -EINVAL;
	}

	return ret;
}

static int v4l2_vpq_vidioc_g_ctrl(struct file *file, void *__fh, struct v4l2_control *ctrl)
{
	int ret = 0;
	//struct vpq_fh *fh = __fh;

	if (!file || !__fh || !ctrl)
	{
		PE_PRINT_ERROR("null\n");
		return -EINVAL;
	}

	PE_PRINT_TRACE("vpq:id 0x%x (%s), value %d, block:0x%08x\n", ctrl->id, vpq_ctrl_id_to_str(ctrl->id), ctrl->value, v4l2_vpq_ioctl_blocking);

	switch (ctrl->id) {
		case V4L2_CID_EXT_VPQ_INIT:
		case V4L2_CID_EXT_VPQ_LOW_DELAY_MODE:
		case V4L2_CID_EXT_VPQ_REAL_CINEMA:
		case V4L2_CID_EXT_VPQ_TESTPATTERN:
		case V4L2_CID_EXT_VPQ_DYNAMIC_CONTRAST_COLOR_GAIN:
		case V4L2_CID_EXT_VPQ_NOISE_LEVEL:
		case V4L2_CID_EXT_VPQ_STEREO_FACE_CTRL:
			if (v4l2_vpq_ioctl_blocking & V4L2_VPQ_IOCTL_BLOCK_G_PE)	break;
			ret = v4l2_vpq_vidioc_g_ctrl_pe(file, __fh, ctrl);
			break;
		case V4L2_CID_EXT_LED_DB_IDX:
		case V4L2_CID_EXT_LED_EN:
		case V4L2_CID_EXT_LED_FIN:
		case V4L2_CID_EXT_MEMC_INIT:
		case V4L2_CID_EXT_MEMC_LOW_DELAY_MODE:
		case V4L2_CID_EXT_MEMC_MOTION_PRO:
		case V4L2_CID_EXT_DOLBY_PWM_RATIO:
			if (v4l2_vpq_ioctl_blocking & V4L2_VPQ_IOCTL_BLOCK_G_BE)	break;
			ret = v4l2_vpq_vidioc_g_ctrl_be(file, __fh, ctrl);
			break;
		case V4L2_CID_EXT_HDR_INV_GAMMA:
			if (v4l2_vpq_ioctl_blocking & V4L2_VPQ_IOCTL_BLOCK_G_HDR)	break;
			ret = v4l2_vpq_vidioc_g_ctrl_hdr(file, __fh, ctrl);
			break;
		case V4L2_CID_EXT_VPQ_VIDEO_LATENCY:
			ret = v4l2_vpq_vidioc_g_ctrl_latency(file, __fh, ctrl);
			break;
		default:
			ret = -EINVAL;
	}

	return 0;
}

static int v4l2_vpq_compat_vidioc_ext_ctrls(struct v4l2_ext_control *ctrl)
{
	int ret = 0;

	if (!ctrl)
	{
		PE_PRINT_ERROR("ctrl is null\n");
		return -EINVAL;
	}

	switch (ctrl->id) {
		case V4L2_CID_EXT_VPQ_SUPER_RESOLUTION:
			break;
		case V4L2_CID_EXT_VPQ_PICTURE_CTRL:
		case V4L2_CID_EXT_VPQ_BLACK_LEVEL:
		case V4L2_CID_EXT_VPQ_REAL_CINEMA:
		case V4L2_CID_EXT_VPQ_DYNAMIC_CONTRAST:
		case V4L2_CID_EXT_VPQ_DYNAMIC_CONTRAST_LUT:
		case V4L2_CID_EXT_VPQ_SHARPNESS:
		case V4L2_CID_EXT_VPQ_NOISE_REDUCTION:
		case V4L2_CID_EXT_VPQ_MPEG_NOISE_REDUCTION:
		case V4L2_CID_EXT_VPQ_DECONTOUR:
		case V4L2_CID_EXT_VPQ_CM_DB_DATA:
		case V4L2_CID_EXT_VPQ_LOCALCONTRAST_TABLE:
		case V4L2_CID_EXT_VPQ_LOCALCONTRAST_DATA:
		case V4L2_CID_EXT_VPQ_PSP:
		case V4L2_CID_EXT_VPQ_OBC_LUT:
		case V4L2_CID_EXT_VPQ_OBC_CTRL:
		case V4L2_CID_EXT_VPQ_HISTO_DATA:
		case (V4L2_CID_EXT_VPQ_BASE + 38):
			ret = v4l2_vpq_compat_vidioc_ext_ctrls_pe(ctrl);
			break;
		case V4L2_CID_EXT_LED_INIT:
		case V4L2_CID_EXT_LED_DEMOMODE:
		case V4L2_CID_EXT_LED_CONTROL_SPI:
		case V4L2_CID_EXT_LED_APL_DATA:
		case V4L2_CID_EXT_LED_BPL_DATA:
		case V4L2_CID_EXT_VPQ_COLORTEMP_DATA:
		case V4L2_CID_EXT_VPQ_OD_TABLE:
		case V4L2_CID_EXT_VPQ_GAMUT_MATRIX_POST:
		case V4L2_CID_EXT_VPQ_LUMINANCE_BOOST:
		case V4L2_CID_EXT_MEMC_MOTION_COMP:
		case V4L2_CID_EXT_LED_DB_DATA:
		case V4L2_CID_EXT_VPQ_GAMMA_DATA:
		case V4L2_CID_EXT_VPQ_GAMUT_3DLUT:
		case V4L2_CID_EXT_VPQ_OD_EXTENSION:
		case V4L2_CID_EXT_VPQ_VIDEO_PATTERN_INFO:
#ifdef ENABLE_UCR
		case V4L2_CID_EXT_VPQ_UCR_DATA:
#endif
			ret = v4l2_vpq_compat_vidioc_ext_ctrls_be(ctrl);
			break;
		case V4L2_CID_EXT_HDR_EOTF:
		case V4L2_CID_EXT_HDR_TONEMAP:
		case V4L2_CID_EXT_HDR_COLOR_CORRECTION:
		case V4L2_CID_EXT_HDR_HLG_Y_GAIN_TBL:
		case V4L2_CID_EXT_VPQ_GAMUT_MATRIX_PRE:
			ret = v4l2_vpq_compat_vidioc_ext_ctrls_hdr(ctrl);
			break;
		case V4L2_CID_EXT_VPQ_BYPASS_BLOCK:
		case V4L2_CID_EXT_VPQ_PQ_MODE_INFO:
		case V4L2_CID_EXT_VPQ_EXTRA_PATTERN:
			ret = v4l2_vpq_compat_vidioc_ext_ctrls_cmn(ctrl);
			break;
		case V4L2_CID_EXT_DOLBY_CFG_PATH:
		case V4L2_CID_EXT_DOLBY_PICTURE_MODE:
		case V4L2_CID_EXT_DOLBY_PICTURE_MENU:
		case V4L2_CID_EXT_DOLBY_SW_VERSION:
		case V4L2_CID_EXT_DOLBY_GD_DELAY:
		case V4L2_CID_EXT_DOLBY_AMBIENT_LIGHT:
		case V4L2_CID_EXT_DOLBY_CONTENTS_TYPE:
			#ifdef INCLUDE_KDRV_DE
			ret = vpq_v4l2_compat_ext_ctrl_dolby(ctrl);
			#endif
			break;
		default:
			break;
	}

	return ret;
}

static int vpq_set_ext_ctrl(struct v4l2_ext_control *ctrl)
{
	int ret = 0;

	if (!ctrl || !ctrl->string)
	{
		PE_PRINT_ERROR("ctrl is null\n");
		return -EINVAL;
	}

	/* only a 32 bit program (webOS) has short addresses: this would cut those of a 64 bit one */
	if (is_compat_task())
		v4l2_vpq_compat_vidioc_ext_ctrls(ctrl);

	switch (ctrl->id) {
		case V4L2_CID_EXT_VPQ_SUPER_RESOLUTION:
			break;
		case V4L2_CID_EXT_VPQ_PICTURE_CTRL:
		case V4L2_CID_EXT_VPQ_BLACK_LEVEL:
		case V4L2_CID_EXT_VPQ_REAL_CINEMA:
		case V4L2_CID_EXT_VPQ_DYNAMIC_CONTRAST:
		case V4L2_CID_EXT_VPQ_DYNAMIC_CONTRAST_LUT:
		case V4L2_CID_EXT_VPQ_SHARPNESS:
		case V4L2_CID_EXT_VPQ_NOISE_REDUCTION:
		case V4L2_CID_EXT_VPQ_MPEG_NOISE_REDUCTION:
		case V4L2_CID_EXT_VPQ_DECONTOUR:
		case V4L2_CID_EXT_VPQ_CM_DB_DATA:
		case V4L2_CID_EXT_VPQ_LOCALCONTRAST_TABLE:
		case V4L2_CID_EXT_VPQ_LOCALCONTRAST_DATA:
		case V4L2_CID_EXT_VPQ_PSP:
		case V4L2_CID_EXT_VPQ_OBC_LUT:
		case V4L2_CID_EXT_VPQ_OBC_CTRL:
		case (V4L2_CID_EXT_VPQ_BASE + 38):
			if (v4l2_vpq_ioctl_blocking & V4L2_VPQ_IOCTL_BLOCK_S_PE)	break;
			ret = vpq_set_ext_ctrl_pe(ctrl);
			break;
		case V4L2_CID_EXT_LED_INIT:
		case V4L2_CID_EXT_LED_DEMOMODE:
		case V4L2_CID_EXT_LED_DB_DATA:
		case V4L2_CID_EXT_LED_CONTROL_SPI:
		case V4L2_CID_EXT_LED_BPL_DATA:
		case V4L2_CID_EXT_VPQ_GAMMA_DATA:
		case V4L2_CID_EXT_VPQ_COLORTEMP_DATA:
		case V4L2_CID_EXT_VPQ_GAMUT_3DLUT:
		case V4L2_CID_EXT_VPQ_OD_TABLE:
		case V4L2_CID_EXT_VPQ_OD_EXTENSION:
		case V4L2_CID_EXT_VPQ_GAMUT_MATRIX_POST:
		case V4L2_CID_EXT_VPQ_LUMINANCE_BOOST:
		case V4L2_CID_EXT_MEMC_MOTION_COMP:
#ifdef ENABLE_UCR
		case V4L2_CID_EXT_VPQ_UCR_DATA:
#endif
			if (v4l2_vpq_ioctl_blocking & V4L2_VPQ_IOCTL_BLOCK_S_BE)	break;
			ret = vpq_set_ext_ctrl_be(ctrl);
			break;
		case V4L2_CID_EXT_HDR_3DLUT:
		case V4L2_CID_EXT_HDR_EOTF:
		case V4L2_CID_EXT_HDR_OETF:
		case V4L2_CID_EXT_HDR_TONEMAP:
		case V4L2_CID_EXT_HDR_COLOR_CORRECTION:
		case V4L2_CID_EXT_HDR_HLG_Y_GAIN_TBL:
		case V4L2_CID_EXT_VPQ_GAMUT_MATRIX_PRE:
			if (v4l2_vpq_ioctl_blocking & V4L2_VPQ_IOCTL_BLOCK_S_HDR)	break;
			ret = vpq_set_ext_ctrl_hdr(ctrl);
			break;
		case V4L2_CID_EXT_VPQ_BYPASS_BLOCK:
		case V4L2_CID_EXT_VPQ_PQ_MODE_INFO:
		case V4L2_CID_EXT_VPQ_EXTRA_PATTERN:
			if (v4l2_vpq_ioctl_blocking & V4L2_VPQ_IOCTL_BLOCK_S_CMN)	break;
			ret = vpq_set_ext_ctrl_cmn(ctrl);
			break;
		case V4L2_CID_EXT_DOLBY_CFG_PATH:
		case V4L2_CID_EXT_DOLBY_PICTURE_MODE:
		case V4L2_CID_EXT_DOLBY_PICTURE_MENU:
		case V4L2_CID_EXT_DOLBY_AMBIENT_LIGHT:
		case V4L2_CID_EXT_DOLBY_GD_DELAY:
		case V4L2_CID_EXT_DOLBY_CONTENTS_TYPE:
			if (v4l2_vpq_ioctl_blocking & V4L2_VPQ_IOCTL_BLOCK_S_DOVI)	break;
			#ifdef INCLUDE_KDRV_DE
			ret = vpq_v4l2_set_ext_ctrl_dolby(ctrl);
			#endif
			break;
		default:
			return -EINVAL;
	}

	/* TODO: Update the hardware */

	return ret;
}

static int v4l2_vpq_vidioc_s_ext_ctrls(struct file *file, void *__fh, struct v4l2_ext_controls *ctrls)
{
	//struct vpq_fh *fh = __fh;
	int i, ret = 0;

	if (ctrls->ctrl_class == V4L2_CTRL_CLASS_USER) {
		for (i = 0; i < ctrls->count; i++) {
			struct v4l2_ext_control *ctrl = ctrls->controls + i;

			PE_PRINT_TRACE("[%d]vpq:id 0x%x (%s)\n", i, ctrl->id, vpq_ctrl_id_to_str(ctrl->id));

			ret = vpq_set_ext_ctrl(ctrl);
			if (ret) {
				ctrls->error_idx = i;
				break;
			}
		}
		return ret;

	}
	return ret;

}

static int vpq_get_ext_ctrl(struct v4l2_ext_control *ctrl)
{
	int ret = 0;

	if (!ctrl || !ctrl->string)
	{
		PE_PRINT_ERROR("ctrl is null\n");
		return -EINVAL;
	}

	/* only a 32 bit program (webOS) has short addresses: this would cut those of a 64 bit one */
	if (is_compat_task())
		v4l2_vpq_compat_vidioc_ext_ctrls(ctrl);

	switch (ctrl->id) {
		case V4L2_CID_EXT_VPQ_SUPER_RESOLUTION:
			break;
		case V4L2_CID_EXT_VPQ_PICTURE_CTRL:
		case V4L2_CID_EXT_VPQ_SHARPNESS:
		case V4L2_CID_EXT_VPQ_DYNAMIC_CONTRAST:
		case V4L2_CID_EXT_VPQ_DYNAMIC_CONTRAST_LUT:
		case V4L2_CID_EXT_VPQ_CM_DB_DATA:
		case V4L2_CID_EXT_VPQ_NOISE_REDUCTION:
		case V4L2_CID_EXT_VPQ_MPEG_NOISE_REDUCTION:
		case V4L2_CID_EXT_VPQ_BLACK_LEVEL:
		case V4L2_CID_EXT_VPQ_REAL_CINEMA:
		case V4L2_CID_EXT_VPQ_LOCALCONTRAST_TABLE:
		case V4L2_CID_EXT_VPQ_LOCALCONTRAST_DATA:
		case V4L2_CID_EXT_VPQ_PSP:
		case V4L2_CID_EXT_VPQ_OBC_LUT:
		case V4L2_CID_EXT_VPQ_OBC_CTRL:
		case V4L2_CID_EXT_VPQ_DECONTOUR:
		case V4L2_CID_EXT_VPQ_HISTO_DATA:
		case V4L2_CID_EXT_VPQ_DYNAMIC_CONTRAST_BYPASS_LUT:
		case V4L2_CID_EXT_VPQ_OBC_DATA:
			if (v4l2_vpq_ioctl_blocking & V4L2_VPQ_IOCTL_BLOCK_G_PE)	break;
			ret = vpq_get_ext_ctrl_pe(ctrl);
			break;
		case V4L2_CID_EXT_LED_APL_DATA:
		case V4L2_CID_EXT_LED_BPL_DATA:
		case V4L2_CID_EXT_VPQ_GAMMA_DATA:
		case V4L2_CID_EXT_VPQ_COLORTEMP_DATA:
		case V4L2_CID_EXT_VPQ_OD_TABLE:
		case V4L2_CID_EXT_VPQ_OD_EXTENSION:
		case V4L2_CID_EXT_VPQ_GAMUT_MATRIX_POST:
		case V4L2_CID_EXT_MEMC_MOTION_COMP:
		case V4L2_CID_EXT_VPQ_VIDEO_PATTERN_INFO:
			if (v4l2_vpq_ioctl_blocking & V4L2_VPQ_IOCTL_BLOCK_G_BE)	break;
			ret = vpq_get_ext_ctrl_be(ctrl);
			break;
		case V4L2_CID_EXT_HDR_3DLUT:
		case V4L2_CID_EXT_HDR_EOTF:
		case V4L2_CID_EXT_HDR_OETF:
		case V4L2_CID_EXT_HDR_TONEMAP:
		case V4L2_CID_EXT_HDR_COLOR_CORRECTION:
		case V4L2_CID_EXT_HDR_HLG_Y_GAIN_TBL:
		case V4L2_CID_EXT_HDR_PIC_INFO:
		case V4L2_CID_EXT_VPQ_GAMUT_MATRIX_PRE:
			if (v4l2_vpq_ioctl_blocking & V4L2_VPQ_IOCTL_BLOCK_G_HDR)	break;
			ret = vpq_get_ext_ctrl_hdr(ctrl);
			break;
		case V4L2_CID_EXT_VPQ_PQ_MODE_INFO:
		case V4L2_CID_EXT_VPQ_BYPASS_BLOCK:
		case V4L2_CID_EXT_VPQ_EXTRA_PATTERN:
			if (v4l2_vpq_ioctl_blocking & V4L2_VPQ_IOCTL_BLOCK_G_CMN)	break;
			ret = vpq_get_ext_ctrl_cmn(ctrl);
			break;
		case V4L2_CID_EXT_DOLBY_CFG_PATH:
		case V4L2_CID_EXT_DOLBY_SW_VERSION:
		case V4L2_CID_EXT_DOLBY_PICTURE_MODE:
		case V4L2_CID_EXT_DOLBY_PICTURE_MENU:
		case V4L2_CID_EXT_DOLBY_AMBIENT_LIGHT:
		case V4L2_CID_EXT_DOLBY_GD_DELAY:
		case V4L2_CID_EXT_DOLBY_CONTENTS_TYPE:
			if (v4l2_vpq_ioctl_blocking & V4L2_VPQ_IOCTL_BLOCK_G_DOVI)	break;
			ret = dolby_get_ext_ctrl(ctrl);
			break;
		default:
			return -EINVAL;
	}
	return 0;
}


static int v4l2_vpq_vidioc_g_ext_ctrls(struct file *file, void *__fh, struct v4l2_ext_controls *ctrls)
{
	//struct vpq_fh *fh = __fh;
	int i, ret = 0;

	if (ctrls->ctrl_class == V4L2_CTRL_CLASS_USER) {
		for (i = 0; i < ctrls->count; i++) {
			struct v4l2_ext_control *ctrl = ctrls->controls + i;

			PE_PRINT_TRACE("[%d]vpq:id 0x%x (%s)\n", i, ctrl->id, vpq_ctrl_id_to_str(ctrl->id));

			ret = vpq_get_ext_ctrl(ctrl);
			if (ret) {
				ctrls->error_idx = i;
				break;
			}
		}
		return ret;

	}

	return -EINVAL;
}

static int v4l2_vpq_vidioc_querycap(struct file *file, void *__fh, struct v4l2_capability *cap)
{
	//struct vpq_fh *fh = __fh;

	strncpy(cap->card, "v4l2_vpq", sizeof(cap->card)-1);
	strncpy(cap->driver, "v4l2_vpq", sizeof(cap->driver)-1);
	cap->bus_info[0] = 0;
	cap->device_caps = V4L2_CAP_VIDEO_CAPTURE;
	cap->capabilities = cap->device_caps | V4L2_CAP_DEVICE_CAPS;

	return 0;

}

static int v4l2_vpq_vidioc_s_input(struct file *file, void *__fh, unsigned int i)
{
	//struct vpq_fh *fh = __fh;
	//int ret;

	PE_PRINT_NOTI("vpq: set input %d\n", i);

	return 0;
}

static int v4l2_vpq_vidioc_g_input(struct file *file, void *__fh, unsigned int *i)
{
	//struct vpq_fh *fh = __fh;
	//int ret;

	PE_PRINT_NOTI("vpq: get input %d\n", *i);

	return 0;
}


static int v4l2_vpq_vidioc_subscribe_event(struct v4l2_fh *__fh, const struct v4l2_event_subscription *sub)
{
	PE_PRINT_NOTI("de type 0x%x, id 0x%x\n", sub->type, sub->id);

	switch (sub->type)
	{
		/*
		case V4L_VPQ_1_EVENT:  // internal mute off
		case V4L_VPQ_2_EVENT:  // active window
			return v4l2_event_subscribe(__fh, sub, 32, NULL);
			*/
		default:
			return -EINVAL;
	}
}

static unsigned int v4l2_vpq_poll(struct file *file, poll_table *wait)
{
	struct vpq_fh *fh = (struct adc_fh *)file->private_data;
	int rc = 0;
	unsigned long req_events = poll_requested_events(wait);

	PE_PRINT_NOTI("vpq:req_events 0x%lx\n", req_events);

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

	PE_PRINT_NOTI("vpq: rc 0x%x\n", rc);

	return rc;
}

char *vpq_ctrl_id_to_str(int id)
{
	#define VPQ_CASE_ID_TO_STR(_x)		case (_x):return #_x

    switch (id)
	{
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_LED_INIT                       );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_LED_DB_IDX                     );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_LED_DEMOMODE                   );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_LED_EN                         );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_LED_FIN                        );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_LED_DB_DATA                    );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_LED_CONTROL_SPI                );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_LED_APL_DATA                   );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_LED_BPL_DATA                   );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_MEMC_INIT                      );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_MEMC_LOW_DELAY_MODE            );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_MEMC_MOTION_COMP               );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_MEMC_MOTION_PRO                );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_HDR_INV_GAMMA                  );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_HDR_PIC_INFO                   );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_HDR_3DLUT                      );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_HDR_EOTF                       );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_HDR_OETF                       );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_HDR_TONEMAP                    );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_HDR_COLOR_CORRECTION           );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_HDR_HLG_Y_GAIN_TBL             );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_DOLBY_CFG_PATH                 );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_DOLBY_PICTURE_MODE             );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_DOLBY_PICTURE_MENU             );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_DOLBY_SW_VERSION               );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_DOLBY_AMBIENT_LIGHT			   );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_DOLBY_CONTENTS_TYPE			   );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_DOLBY_PWM_RATIO                );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_DOLBY_GD_DELAY                 );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_INIT                       );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_PICTURE_CTRL               );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_SHARPNESS                  );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_HISTO_DATA                 );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_DYNAMIC_CONTRAST           );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_DYNAMIC_CONTRAST_LUT       );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_CM_DB_DATA                 );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_NOISE_REDUCTION            );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_MPEG_NOISE_REDUCTION       );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_BYPASS_BLOCK               );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_BLACK_LEVEL                );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_GAMMA_DATA                 );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_SUPER_RESOLUTION           );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_NOISE_LEVEL                );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_LOW_DELAY_MODE             );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_DYNAMIC_CONTRAST_BYPASS_LUT);
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_DYNAMIC_CONTRAST_COLOR_GAIN);
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_TESTPATTERN                );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_COLORTEMP_DATA             );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_REAL_CINEMA                );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_GAMUT_3DLUT                );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_OD_TABLE                   );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_OD_EXTENSION               );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_LOCALCONTRAST_TABLE        );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_LOCALCONTRAST_DATA         );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_PSP                        );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_GAMUT_MATRIX_PRE           );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_GAMUT_MATRIX_POST          );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_PQ_MODE_INFO               );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_DEGAMMA_DATA               );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_LUMINANCE_BOOST            );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_OBC_DATA                   );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_OBC_LUT                    );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_OBC_CTRL                   );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_DECONTOUR                  );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_EXTRA_PATTERN              );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_STEREO_FACE_CTRL           );
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_VIDEO_PATTERN_INFO         );
#ifdef ENABLE_UCR
		VPQ_CASE_ID_TO_STR(V4L2_CID_EXT_VPQ_UCR_DATA           		   );
#endif
		default:                            return "V4L2_CID_EXT_UNKOWN";
	}
}

static int v4l2_vpq_register(void *arg)
{
	int ret;

	PE_PRINT_NOTI("vpq  %s\n", __func__);

	do{
		/* Won Hur Note : I followed the steps mention at https://lwn.net/Articles/313784/ */
		ret = v4l2_device_register(&v4l2_vpq_pdev.dev, &v4l2_vpq_dev);
		if(ret < 0){
			PE_PRINT_WARN(" vpq : v4l2_device_register error[%d]\n", ret);
			break;
		}

		ret = video_register_device(&v4l2_vpq_video_dev, VFL_TYPE_GRABBER, V4L2_EXT_DEV_NO_PQ);
		if (ret < 0) {
			PE_PRINT_ERROR("video device register error: %d\n", ret);
			return -1;
		}


	} while(0);

	return ret;
}

