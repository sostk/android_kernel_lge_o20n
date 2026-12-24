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
#include "v4l2_lgsr.h"
#include "vpq_hwrap.h"
#include "v4l2_vpq.h"
#include "v4l2_vpq_cmn.h"
#include "v4l2_vpq_be.h"
#include "v4l2_vpq_hdr.h"
#include "v4l2_vpq_pe.h"
#include "v4l2_dolby.h"
#include "pe_kapi.h"
#include "pe_cmn.h"
#include "pe_reg.h"
#include "sys_io.h"

/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/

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
static struct v4l2_device v4l2_lgsr_dev;
struct mutex v4l2_lgsr_video_device_lock;

struct lgsr_fh {
	struct v4l2_fh fh;
// need to add some private data
//	struct lgsr_priv *lgsr_priv;
};
UINT32 g_v4l2_lgsr_resume_status = 0xff;
UINT32 g_v4l2_lgsr_init_status = 0xff;
UINT32 g_v4l2_lgsr_done_download_ddr_status = 0x0;
/*----------------------------------------------------------------------------------------
	Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/
static void __exit v4l2_lgsr_device_exit(void);
static int v4l2_lgsr_probe(struct platform_device *pdev);
static int v4l2_lgsr_remove(struct platform_device *pdev);
static int v4l2_lgsr_resume(struct device *dev);
static int v4l2_lgsr_suspend(struct device *dev);
static int v4l2_lgsr_fh_open(struct file *flie);
static int v4l2_lgsr_fh_release(struct file *flie);
static int v4l2_lgsr_vidioc_s_ctrl(struct file *file, void *__fh, struct v4l2_control *ctrl);
static int v4l2_lgsr_vidioc_g_ctrl(struct file *file, void *__fh, struct v4l2_control *ctrl);
static int v4l2_lgsr_compat_vidioc_ext_ctrls(struct v4l2_ext_control *ctrl);
static int lgsr_set_ext_ctrl(struct v4l2_ext_control *ctrl);
static int v4l2_lgsr_vidioc_s_ext_ctrls(struct file *file, void *__fh, struct v4l2_ext_controls *ctrls);
static int lgsr_get_ext_ctrl(struct v4l2_ext_control *ctrl);
static int v4l2_lgsr_vidioc_g_ext_ctrls(struct file *file, void *__fh, struct v4l2_ext_controls *ctrls);
static int v4l2_lgsr_vidioc_querycap(struct file *file, void *__fh, struct v4l2_capability *cap);
static int v4l2_lgsr_vidioc_s_input(struct file *file, void *__fh, unsigned int i);
static int v4l2_lgsr_vidioc_g_input(struct file *file, void *__fh, unsigned int *i);
static int v4l2_lgsr_vidioc_subscribe_event(struct v4l2_fh *__fh, const struct v4l2_event_subscription *sub);
static unsigned int v4l2_lgsr_poll(struct file *file, poll_table *wait);
static int v4l2_lgsr_mmap(struct file *file, struct vm_area_struct *vma);

/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/
static UINT32 _g_v4l2_lgsr_block_func[V4L2_CID_EXT_LGSR_ACCL_TRA - V4L2_CID_EXT_LGSR_BASE +1] = { 0, };

static struct platform_device v4l2_lgsr_pdev = {
	.name = "v4l2_lgsr",
	.id = -1,
};

static struct dev_pm_ops const lgsr_pm_ops = {
        .resume = v4l2_lgsr_resume,
        .suspend = v4l2_lgsr_suspend,
};

static struct platform_driver v4l2_lgsr_driver = {
	.probe      = v4l2_lgsr_probe,
	.driver     = {
		.name   = "v4l2_lgsr",
		.owner  = THIS_MODULE,
		.pm     = &lgsr_pm_ops,
	},
	.remove		= v4l2_lgsr_remove,
};

static struct v4l2_file_operations v4l2_lgsr_fops = {
   .owner          = THIS_MODULE,
   .open           = v4l2_lgsr_fh_open,
   .release        = v4l2_lgsr_fh_release,
   .unlocked_ioctl = video_ioctl2,
// .read = vb2_fop_read,
// .mmap = vb2_fop_mmap,
   .mmap = v4l2_lgsr_mmap,
   .poll = v4l2_lgsr_poll,
};

static struct v4l2_ioctl_ops v4l2_lgsr_ioctl_ops = {
   .vidioc_querycap                = v4l2_lgsr_vidioc_querycap,
   .vidioc_s_ctrl                  = v4l2_lgsr_vidioc_s_ctrl,
   .vidioc_g_ctrl                  = v4l2_lgsr_vidioc_g_ctrl,
   .vidioc_s_ext_ctrls             = v4l2_lgsr_vidioc_s_ext_ctrls,
   .vidioc_g_ext_ctrls             = v4l2_lgsr_vidioc_g_ext_ctrls,
   .vidioc_s_input                 = v4l2_lgsr_vidioc_s_input,
   .vidioc_g_input                 = v4l2_lgsr_vidioc_g_input,
   .vidioc_log_status = v4l2_ctrl_log_status,
   .vidioc_subscribe_event = v4l2_lgsr_vidioc_subscribe_event,
   .vidioc_unsubscribe_event = v4l2_event_unsubscribe,
};

static struct video_device v4l2_lgsr_video_dev = {
   .v4l2_dev  = &v4l2_lgsr_dev,
   .fops      = &v4l2_lgsr_fops,
   .ioctl_ops = &v4l2_lgsr_ioctl_ops,
   .release   = video_device_release_empty,
   .lock      = &v4l2_lgsr_video_device_lock,
   .vfl_dir   = VFL_DIR_RX,
};


/*========================================================================================
	Implementation Group
========================================================================================*/

/*========================================================================================
	Staic Function Implementation Group
========================================================================================*/
static int v4l2_lgsr_mmap(struct file *file, struct vm_area_struct *vma)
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

static void __exit v4l2_lgsr_device_exit(void)
{
	PE_PRINT_NOTI("lgsr  %s\n", __func__);

	platform_device_unregister(&v4l2_lgsr_pdev);
	platform_driver_unregister(&v4l2_lgsr_driver);
}

static int v4l2_lgsr_probe(struct platform_device *pdev)
{
	PE_PRINT_NOTI("lgsr  %s\n", __func__);

	//lgsr_hwrap_initialize(0);

	return 0;
}

static int v4l2_lgsr_remove(struct platform_device *pdev)
{
	PE_PRINT_NOTI("lgsr  %s\n", __func__);

	return 0;
}

static int v4l2_lgsr_resume(struct device *dev)
{
	g_v4l2_lgsr_init_status = 0x1;
	g_v4l2_lgsr_done_download_ddr_status = 0x0;
	PE_PRINT_NOTI("%s  status init: %d, done_download: %d\n", __func__, g_v4l2_lgsr_init_status, g_v4l2_lgsr_done_download_ddr_status);
    return 0;
}

static int v4l2_lgsr_suspend(struct device *dev)
{
	PE_PRINT_NOTI("%s\n", __func__);
    return 0;
}


static int v4l2_lgsr_fh_open(struct file *flie)
{
	int ret=0;
//	struct de *p;
	struct lgsr_fh *fh;

	PE_PRINT_NOTI("lgsr: open...\n");

	fh = kzalloc(sizeof(struct lgsr_fh), GFP_KERNEL);
	if (!fh)
	{
		PE_PRINT_NOTI("lgsr: allocation of file handle failed \n");
		ret = -ENOMEM;
		return ret;
	}

	v4l2_fh_init(&fh->fh, video_devdata(flie));

	/* open adc */
	ret = 0;

	flie->private_data = fh;
	v4l2_fh_add(&fh->fh);

	/* de initialize */
//	ret = hal_lgsr_hwrap_initialize();

	return ret;

fail_fh:
	kfree(fh);
	return ret;

}

static int v4l2_lgsr_fh_release(struct file *flie)
{
	int ret=0;
	//struct lgsr_fh *fh = flie->private_data;

	PE_PRINT_NOTI("lgsr: close\n");

	ret = 0;

	v4l2_fh_release(flie);

//	ret = hal_lgsr_hwrap_Uninitialize();

	return ret;
}

static int v4l2_lgsr_vidioc_s_ctrl(struct file *file, void *__fh, struct v4l2_control *ctrl)
{
	int ret=0;
	//struct lgsr_fh *fh = __fh;

	if (!file || !__fh || !ctrl)
	{
		PE_PRINT_ERROR("null\n");
		return -EINVAL;
	}

	PE_PRINT_TRACE("lgsr:id 0x%x (%s), value %d, n",ctrl->id,lgsr_ctrl_id_to_str(ctrl->id),ctrl->value);

	switch (ctrl->id) {
		case V4L2_CID_EXT_LGSR_SRSQM:
		{
			UINT32 onoff;
			if(_g_v4l2_lgsr_block_func[V4L2_CID_EXT_LGSR_SRSQM- V4L2_CID_EXT_LGSR_BASE])
				break;
			onoff = ctrl->value ? 1 : 0;
			PE_PRINT_ETC("SRSQM:ctrl->value = %d\n",ctrl->value);
			PE_PRINT_ETC("SRSQM:enable = %d\n",  onoff);

			ret = PE_LGSR_SetSrSQM(onoff);
			if (ret)
			{
				PE_PRINT_ERROR("PE_LGSR_SetSrSQM: error(%d)\n", ret);
			}
		} break;
		case V4L2_CID_EXT_LGSR_TRA_HALT:
		{
			UINT32 onoff;
			if(_g_v4l2_lgsr_block_func[V4L2_CID_EXT_LGSR_TRA_HALT- V4L2_CID_EXT_LGSR_BASE])
				break;
			onoff = ctrl->value ? 1 : 0;
			PE_PRINT_ETC("TRA_HALT:ctrl->value = %d\n",ctrl->value);
			PE_PRINT_ETC("TRA_HALT:enable = %d\n",  onoff);

			ret = PE_LGSR_HaltTRA(onoff);
			if (ret)
			{
				PE_PRINT_ERROR("PE_LGSR_SetSrSQM: error(%d)\n", ret);
			}
		} break;
		case V4L2_CID_EXT_LGSR_TRA_RUN:
		{
			UINT32 onoff;
			if(_g_v4l2_lgsr_block_func[V4L2_CID_EXT_LGSR_TRA_RUN- V4L2_CID_EXT_LGSR_BASE])
				break;
			onoff = ctrl->value ? 1 : 0;
			PE_PRINT_ETC("TRA_RUN:ctrl->value = %d\n",ctrl->value);
			PE_PRINT_ETC("TRA_RUN:enable = %d\n", onoff);

			ret = PE_LGSR_RunTRA(onoff);
			if (ret)
			{
				PE_PRINT_ERROR("PE_LGSR_SetSrSQM: error(%d)\n", ret);
			}
		} break;
		case V4L2_CID_EXT_LGSR_DDR_DOWNLOAD_DONE:
		{
			UINT32 onoff;
			if(_g_v4l2_lgsr_block_func[V4L2_CID_EXT_LGSR_DDR_DOWNLOAD_DONE- V4L2_CID_EXT_LGSR_BASE])
				break;
			onoff = ctrl->value ? 1 : 0;
			PE_PRINT_ETC("DOWNLOAD_DONE:ctrl->value = %d\n",ctrl->value);
			PE_PRINT_ETC("DOWNLOAD_DONE:enable = %d\n", onoff);

			ret = PE_LGSR_DoneDownloadDdr(onoff);
			if (ret)
			{
				PE_PRINT_ERROR("PE_LGSR_SetSrSQM: error(%d)\n", ret);
			}
			else
			{
				g_v4l2_lgsr_done_download_ddr_status = 0x1;
				PE_PRINT_NOTI("LGSR_DDR_DOWNLOAD_DONE  status init: %d, done_download: %d\n", g_v4l2_lgsr_init_status, g_v4l2_lgsr_done_download_ddr_status);
			}
		} break;
		case V4L2_CID_EXT_LGSR_USER_READY:
		{
			UINT32 onoff;
			if(_g_v4l2_lgsr_block_func[V4L2_CID_EXT_LGSR_USER_READY- V4L2_CID_EXT_LGSR_BASE])
				break;
			onoff = ctrl->value ? 1 : 0;
			PE_PRINT_ETC("USER_READY:ctrl->value = %d\n",ctrl->value);
			PE_PRINT_ETC("USER_READY:enable = %d\n", onoff);

			ret = PE_LGSR_UserReady(onoff);
			if (ret)
			{
				PE_PRINT_ERROR("PE_LGSR_UserReadys: error(%d)\n", ret);
			}
		} break;
		case V4L2_CID_EXT_LGSR_VALID_RUN:
		{
			UINT32 onoff;
			if(_g_v4l2_lgsr_block_func[V4L2_CID_EXT_LGSR_VALID_RUN- V4L2_CID_EXT_LGSR_BASE])
				break;
			onoff = ctrl->value ? 1 : 0;
			PE_PRINT_ETC("VALID_RUN:ctrl->value = %d\n",ctrl->value);
			PE_PRINT_ETC("VALID_RUN:enable = %d\n", onoff);

			ret = PE_LGSR_ValidRun(onoff);
			if (ret)
			{
				PE_PRINT_ERROR("PE_LGSR_ValidRun: error(%d)\n", ret);
			}
		} break;
		case V4L2_CID_EXT_LGSR_DEMO_MODE:
		{
			UINT32 onoff;
			if(_g_v4l2_lgsr_block_func[V4L2_CID_EXT_LGSR_DEMO_MODE- V4L2_CID_EXT_LGSR_BASE])
				break;
			onoff = ctrl->value;
			PE_PRINT_ETC("DEMO_MODE:ctrl->value = %d\n",onoff);

			ret = PE_LGSR_Demomode(onoff);
			if (ret)
			{
				PE_PRINT_ERROR("PE_LGSR_HW_O20_DemoMode: error(%d)\n", ret);
			}
		} break;
		case V4L2_CID_EXT_LGSR_UI_ONOFF:
		{
			UINT32 onoff;
			if(_g_v4l2_lgsr_block_func[V4L2_CID_EXT_LGSR_UI_ONOFF- V4L2_CID_EXT_LGSR_BASE])
				break;
			onoff = ctrl->value;
			PE_PRINT_ETC("UI_ONOFF:ctrl->value = %d\n",onoff);

			ret = PE_LGSR_UIOnoff(onoff);
			if (ret)
			{
				PE_PRINT_ERROR("PE_LGSR_UIOnoff: error(%d)\n", ret);
			}
		} break;
		case V4L2_CID_EXT_LGSR_ACCL_SRSQM:
		{
			UINT32 onoff;
			if(_g_v4l2_lgsr_block_func[V4L2_CID_EXT_LGSR_ACCL_SRSQM- V4L2_CID_EXT_LGSR_BASE])
				break;
			onoff = ctrl->value;
			PE_PRINT_ETC("ACCL_SRSQM:ctrl->value = %d\n",onoff);

			ret = PE_LGSR_AcclSrsqm(onoff);
			if (ret)
			{
				PE_PRINT_ERROR("PE_LGSR_AcclSrsqm: error(%d)\n", ret);
			}
		} break;
		case V4L2_CID_EXT_LGSR_ACCL_TRA:
		{
			UINT32 onoff;
			if(_g_v4l2_lgsr_block_func[V4L2_CID_EXT_LGSR_ACCL_TRA- V4L2_CID_EXT_LGSR_BASE])
				break;
			onoff = ctrl->value;
			PE_PRINT_ETC("ACCL_SRSQM:ctrl->value = %d\n",onoff);

			ret = PE_LGSR_AcclTra(onoff);
			if (ret)
			{
				PE_PRINT_ERROR("PE_LGSR_AcclTra: error(%d)\n", ret);
			}
		} break;
		default:
			ret = -EINVAL;
	}

	return ret;
}

static int v4l2_lgsr_vidioc_g_ctrl(struct file *file, void *__fh, struct v4l2_control *ctrl)
{
	int ret = 0;
	PE_REG_PARAM_T param_lne;
	PE_REG_PARAM_T param_tra;
	UINT32 addr0=0;
	UINT32 val0=0;
	//struct lgsr_fh *fh = __fh;

	if (!file || !__fh || !ctrl)
	{
		PE_PRINT_ERROR("null\n");
		return -EINVAL;
	}

	PE_PRINT_TRACE("lgsr:id 0x%x (%s), value %d, \n", ctrl->id, lgsr_ctrl_id_to_str(ctrl->id), ctrl->value);

	switch (ctrl->id) {
		case V4L2_CID_EXT_LGSR_LNE_STATUS:
		{
			if(PE_KDRV_VER_O20)
			{
				param_lne.addr = 0xC90260E4;
				ret = PE_REG_GetTable(&param_lne,0,sizeof(param_lne));
				ctrl->value = param_lne.data;
				PE_PRINT_INFO("addr: 0x%08x, data: 0x%08x\n", param_lne.addr, param_lne.data);
			}
			else if(PE_KDRV_VER_E60)
			{
				addr0 = 0xC90260CC;
				ret = SYS_IO_ReadRegArray(addr0,4,&val0);
				ctrl->value = val0;
				PE_PRINT_INFO("LNE addr: 0x%08x, data: 0x%08x\n", addr0, val0);
			}
		}break;
		case V4L2_CID_EXT_LGSR_TRA_STATUS:
		{
			if(PE_KDRV_VER_O20)
			{
				param_tra.addr = 0xC90260E0;
				ret = PE_REG_GetTable(&param_tra,0,sizeof(param_tra));
				ctrl->value = param_tra.data;
				PE_PRINT_INFO("addr: 0x%08x, data: 0x%08x\n", param_tra.addr, param_tra.data);
			}
			else if(PE_KDRV_VER_E60)
			{
				addr0 = 0xC90260C8;
				ret = SYS_IO_ReadRegArray(addr0,4,&val0);
				ctrl->value = val0;
				PE_PRINT_INFO("TRA addr: 0x%08x, data: 0x%08x\n", addr0, val0);
			}
		}break;
		case V4L2_CID_EXT_LGSR_RESUME_STATUS:
		{
			/*
			  g_v4l2_lgsr_done_download_ddr_status : 0 no success donwload ddr after booting
			                                  1 already success donwload ddr after booting
			  g_v4l2_lgsr_init_status       : 0xff variable initial value
			                                : 0x0 cold booting, normal init
			                                : 0x1 instance booting, resume init
			  g_v4l2_lgsr_resume_status[31:16] = g_v4l2_lgsr_done_download_ddr_status
			  g_v4l2_lgsr_resume_status[15: 0] = g_v4l2_lgsr_init_status
			  
			*/
			g_v4l2_lgsr_resume_status = (g_v4l2_lgsr_done_download_ddr_status<<16)| g_v4l2_lgsr_init_status;
			ctrl->value = g_v4l2_lgsr_resume_status;
			PE_PRINT_INFO("%s g_v4l2_lgsr_resume_status :%d, status init: %d, done_download: %d\n", \
				__func__, g_v4l2_lgsr_resume_status, g_v4l2_lgsr_init_status, g_v4l2_lgsr_done_download_ddr_status);
		}break;
		default:
			ret = -EINVAL;
	}

	return 0;
}

static int v4l2_lgsr_compat_vidioc_ext_ctrls(struct v4l2_ext_control *ctrl)
{
	int ret = 0;
	struct v4l2_ext_vpq_cmn_data arg_buf;
	if (!ctrl)
	{
		PE_PRINT_ERROR("ctrl is null\n");
		return -EINVAL;
	}

	switch (ctrl->id) {
		case V4L2_CID_EXT_LGSR_CROP_POSITION:
		{
			if(_g_v4l2_lgsr_block_func[V4L2_CID_EXT_LGSR_CROP_POSITION- V4L2_CID_EXT_LGSR_BASE])
				break;
			if(copy_from_user(&arg_buf,(void __user *)ctrl->string,sizeof(struct v4l2_ext_vpq_cmn_data)))
			{
				PE_PRINT_ERROR("copy_from_user error\n");
			}
			//PE_PRINT_VPQ_PE("[0] v:%d,l:%d,wid:%d, p:%p\n",arg_buf.version,arg_buf.length,arg_buf.wid,arg_buf.p_data);
			arg_buf.p_data = (unsigned char *)(uintptr_t)arg_buf.compat_data;
			//PE_PRINT_VPQ_PE("[1] v:%d,l:%d,wid:%d, p:%p\n",arg_buf.version,arg_buf.length,arg_buf.wid,arg_buf.p_data);
			if(copy_to_user((void __user *)ctrl->string,&arg_buf,sizeof(struct v4l2_ext_vpq_cmn_data)))
			{
				PE_PRINT_ERROR("copy_to_user error\n");
			}
			//PE_PRINT_VPQ_PE("[2] v:%d,l:%d,wid:%d, p:%p\n",arg_buf.version,arg_buf.length,arg_buf.wid,arg_buf.p_data);
		}break;
		default:
			break;
	}

	return ret;
}

static int lgsr_set_ext_ctrl(struct v4l2_ext_control *ctrl)
{
	struct v4l2_ext_vpq_cmn_data pqData;
 	int ret = 0;

	if (!ctrl || !ctrl->string)
	{
		PE_PRINT_ERROR("ctrl is null\n");
		return -EINVAL;
	}
	v4l2_lgsr_compat_vidioc_ext_ctrls(ctrl);
	if (copy_from_user(&pqData, (void __user *)ctrl->ptr, sizeof(pqData)))
	{
		PE_PRINT_ERROR("copy_from_user error\n");
		return -EINVAL;
	}

	switch (ctrl->id) {
		case V4L2_CID_EXT_LGSR_CROP_POSITION:
		{
			UINT32 pos_param[2];

			memset(&pos_param, 0x0, sizeof(UINT32)*2);

			if (copy_from_user(&pos_param, (void __user *)pqData.p_data, pqData.length))
			{
				PE_PRINT_ERROR("copy_from_user error\n");
			}
			PE_PRINT_ETC("[%s.%d] position x, y: 0x%08x,0x%08x \n",\
				__F__, __L__,pos_param[0], pos_param[1]);
			ret = PE_LGSR_CropPosition(pos_param);
			if (ret)
			{
				PE_PRINT_ERROR("KWRAP_PE_SetObcParam error(%d)\n", ret);
			}
		}
		break;
 		default:
			return -EINVAL;
	}

	/* TODO: Update the hardware */

	return ret;
}

static int v4l2_lgsr_vidioc_s_ext_ctrls(struct file *file, void *__fh, struct v4l2_ext_controls *ctrls)
{
	//struct lgsr_fh *fh = __fh;
	int i, ret = 0;

	if (ctrls->ctrl_class == V4L2_CTRL_CLASS_USER) {
		for (i = 0; i < ctrls->count; i++) {
			struct v4l2_ext_control *ctrl = ctrls->controls + i;

			PE_PRINT_TRACE("[%d]lgsr:id 0x%x (%s)\n", i, ctrl->id, lgsr_ctrl_id_to_str(ctrl->id));

			ret = lgsr_set_ext_ctrl(ctrl);
			if (ret) {
				ctrls->error_idx = i;
				break;
			}
		}
		return ret;

	}
	return ret;

}

static int lgsr_get_ext_ctrl(struct v4l2_ext_control *ctrl)
{
	int ret = 0;

	if (!ctrl || !ctrl->string)
	{
		PE_PRINT_ERROR("ctrl is null\n");
		return -EINVAL;
	}

	v4l2_lgsr_compat_vidioc_ext_ctrls(ctrl);

	switch (ctrl->id) {
 		default:
			return -EINVAL;
	}
	return 0;
}


static int v4l2_lgsr_vidioc_g_ext_ctrls(struct file *file, void *__fh, struct v4l2_ext_controls *ctrls)
{
	//struct lgsr_fh *fh = __fh;
	int i, ret = 0;

	if (ctrls->ctrl_class == V4L2_CTRL_CLASS_USER) {
		for (i = 0; i < ctrls->count; i++) {
			struct v4l2_ext_control *ctrl = ctrls->controls + i;

			PE_PRINT_TRACE("[%d]lgsr:id 0x%x (%s)\n", i, ctrl->id, lgsr_ctrl_id_to_str(ctrl->id));

			ret = lgsr_get_ext_ctrl(ctrl);
			if (ret) {
				ctrls->error_idx = i;
				break;
			}
		}
		return ret;

	}

	return -EINVAL;
}

static int v4l2_lgsr_vidioc_querycap(struct file *file, void *__fh, struct v4l2_capability *cap)
{
	//struct lgsr_fh *fh = __fh;

	strncpy(cap->card, "v4l2_lgsr", sizeof(cap->card)-1);
	strncpy(cap->driver, "v4l2_lgsr", sizeof(cap->driver)-1);
	cap->bus_info[0] = 0;
	cap->device_caps = V4L2_CAP_VIDEO_CAPTURE;
	cap->capabilities = cap->device_caps | V4L2_CAP_DEVICE_CAPS;

	return 0;

}

static int v4l2_lgsr_vidioc_s_input(struct file *file, void *__fh, unsigned int i)
{
	//struct lgsr_fh *fh = __fh;
	//int ret;

	PE_PRINT_NOTI("lgsr: set input %d\n", i);

	return 0;
}

static int v4l2_lgsr_vidioc_g_input(struct file *file, void *__fh, unsigned int *i)
{
	//struct lgsr_fh *fh = __fh;
	//int ret;

	PE_PRINT_NOTI("lgsr: get input %d\n", *i);

	return 0;
}


static int v4l2_lgsr_vidioc_subscribe_event(struct v4l2_fh *__fh, const struct v4l2_event_subscription *sub)
{
	PE_PRINT_NOTI("de type 0x%x, id 0x%x\n", sub->type, sub->id);

	switch (sub->type)
	{
		/*
		case V4L_lgsr_1_EVENT:  // internal mute off
		case V4L_lgsr_2_EVENT:  // active window
			return v4l2_event_subscribe(__fh, sub, 32, NULL);
			*/
		default:
			return -EINVAL;
	}
}

static unsigned int v4l2_lgsr_poll(struct file *file, poll_table *wait)
{
	struct lgsr_fh *fh = (struct adc_fh *)file->private_data;
	int rc = 0;
	unsigned long req_events = poll_requested_events(wait);

	PE_PRINT_NOTI("lgsr:req_events 0x%lx\n", req_events);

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

	PE_PRINT_NOTI("lgsr: rc 0x%x\n", rc);

	return rc;
}

char *lgsr_ctrl_id_to_str(int id)
{
	#define LGSR_CASE_ID_TO_STR(_x)		case (_x):return #_x

    switch (id)
	{
		LGSR_CASE_ID_TO_STR(V4L2_CID_EXT_LGSR_UI_ONOFF 			);
		LGSR_CASE_ID_TO_STR(V4L2_CID_EXT_LGSR_DDR_ADDR 			);
		LGSR_CASE_ID_TO_STR(V4L2_CID_EXT_LGSR_DDR_DOWNLOAD_DONE );
		LGSR_CASE_ID_TO_STR(V4L2_CID_EXT_LGSR_SRSQM 			);
		LGSR_CASE_ID_TO_STR(V4L2_CID_EXT_LGSR_CROP_POSITION 	);
		LGSR_CASE_ID_TO_STR(V4L2_CID_EXT_LGSR_TRA_HALT 			);
		LGSR_CASE_ID_TO_STR(V4L2_CID_EXT_LGSR_TRA_RUN 			);
		LGSR_CASE_ID_TO_STR(V4L2_CID_EXT_LGSR_USER_READY 		);
		LGSR_CASE_ID_TO_STR(V4L2_CID_EXT_LGSR_LNE_STATUS 		);
		LGSR_CASE_ID_TO_STR(V4L2_CID_EXT_LGSR_TRA_STATUS 		);
		LGSR_CASE_ID_TO_STR(V4L2_CID_EXT_LGSR_VALID_RUN 		);
		LGSR_CASE_ID_TO_STR(V4L2_CID_EXT_LGSR_DEMO_MODE 		);
		LGSR_CASE_ID_TO_STR(V4L2_CID_EXT_LGSR_ACCL_SRSQM 		);
		LGSR_CASE_ID_TO_STR(V4L2_CID_EXT_LGSR_ACCL_TRA 			);
		LGSR_CASE_ID_TO_STR(V4L2_CID_EXT_LGSR_RESUME_STATUS);
		default:	return "UNKOWN";
	}
}

int v4l2_lgsr_register(void *arg)
{
	int ret;

	PE_PRINT_NOTI("lgsr  %s\n", __func__);
	mutex_init(&v4l2_lgsr_video_device_lock);
	platform_driver_register(&v4l2_lgsr_driver);
	platform_device_register(&v4l2_lgsr_pdev);

	do{
		/* Won Hur Note : I followed the steps mention at https://lwn.net/Articles/313784/ */
		ret = v4l2_device_register(&v4l2_lgsr_pdev.dev, &v4l2_lgsr_dev);
		if(ret < 0){
			PE_PRINT_WARN(" lgsr : v4l2_device_register error[%d]\n", ret);
			break;
		}

		ret = video_register_device(&v4l2_lgsr_video_dev, VFL_TYPE_GRABBER, V4L2_EXT_DEV_NO_LGSR);
		if (ret < 0) {
			PE_PRINT_ERROR("video device register error: %d\n", ret);
			return -1;
		}
		g_v4l2_lgsr_init_status = 0x0;
		g_v4l2_lgsr_done_download_ddr_status= 0x0;
		PE_PRINT_NOTI("%s  status init: %d, done_download: %d\n", __func__, g_v4l2_lgsr_init_status, g_v4l2_lgsr_done_download_ddr_status);
	} while(0);

	return ret;
}

int lgsr_proc_init_block_func_pe(void)
{
	memset(_g_v4l2_lgsr_block_func, 0x0, sizeof(UINT32)*14);
	return 0;
}

int lgsr_proc_show_func_status_lgsr(void)
{
	int i;
	for(i = 0 ; i < 14; i++)
	{
		printk("[%d] %s  : %d\n", i, lgsr_ctrl_id_to_str(V4L2_CID_EXT_LGSR_BASE +i),\
			_g_v4l2_lgsr_block_func[i]);
	}
	return 0;
}
int lgsr_proc_set_block_func_lgsr(int num_func)
{
	if(_g_v4l2_lgsr_block_func[num_func] == 0x0)
		_g_v4l2_lgsr_block_func[num_func] = 0x1;
	else
		_g_v4l2_lgsr_block_func[num_func] = 0x0;
	return 0;
}

int lgsr_proc_set_block_func_dftmode(int mode)
{
	if(mode)
	{
		memset(&_g_v4l2_lgsr_block_func, 0x1, sizeof(UINT32)*14);
		PE_PRINT_NOTI("[DFT MODE] LGSR func block!!\n");
	}
	return 0;
}

