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
#include <linux/compat.h>
#include <linux/kernel.h>
#include <linux/sched.h>
#include <linux/wait.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/mm.h>
#include <linux/file.h>
#include <linux/fcntl.h>
#include <linux/slab.h>
#include <linux/poll.h>
#include <linux/uaccess.h>
#include <linux/io.h>
#include <linux/platform_device.h>
#include <linux/version.h>
#include <linux/kthread.h>
#include <linux/time.h>
#include <linux/delay.h>
#include <media/v4l2-ctrls.h>
#include <media/v4l2-device.h>
#include <media/v4l2-event.h>
#include <media/v4l2-ioctl.h>
#include <media/videobuf2-v4l2.h>
#include "linux/v4l2-ext/v4l2-controls-ext.h"
#include "linux/v4l2-ext/videodev2-ext.h"

#include "os_util.h"
#include "base_device.h"
#include "de_def.h"
#include "de_io.h"
#include "de_sync.h"
#include "hal/ipc_phys_hal.h"
#include "hal/ipc_hal.h"
#include "hal/de_hal.h"
#include "mcu/de_ipc.h"

#include "resource_mgr.h"
#include "v4l2_vsc_event.h"
#include "v4l2_vsc_bbd.h"
#include "vsc/hal_vsc_hwrap.h"
#include "vp_kwrap.h"
#include "vp_kwrap_bbd.h"

#include "v4l2_vt.h"
#include "v4l2_gps.h"
#include "v4l2_dolby.h"
//#include "v4l2_ibuf.h"

#include "be_kapi.h"
#include "v4l2_vbe.h"

/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/
#define V4L2_VIDEO_MINOR_NUMBER  V4L2_EXT_DEV_NO_SCALER0

#define V4L2_VSC_FW_DL_VERSION		"2019/07/25/15:30"
#define V4L2_VSC_FW_DL_TIME_OUT		1000
#define V4L2_VSC_FW_DL_INC_MAX		(V4L2_VSC_FW_DL_TIME_OUT+(V4L2_VSC_FW_DL_TIME_OUT>>1))

/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------------------*/
struct vsc_priv
{
	struct list_head list;

	/* vsc  */
	int vsc_poll;
	wait_queue_head_t vsc_poll_wq;
	void (*process_poll)(struct vsc_priv *v);
	struct work_struct vsc_noti_work;
	struct video_device *vsc_vdev;
	unsigned int event;
	unsigned int ev_size;
	unsigned char ev_data[64];
	struct task_struct *update_win_thread;
	struct task_struct *check_mute_thread;
	struct task_struct *check_delay_thread;
};
struct vsc_priv *new_vsc_priv(void);
/*----------------------------------------------------------------------------------------
	External Function Prototype Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	External Variables
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/

struct vsc_dev {
    struct v4l2_device v4l2_vsc_dev;
    struct video_device	v4l2_vsc_video_dev0;
    struct video_device	v4l2_vsc_video_dev1;
    struct video_device	v4l2_vsc_video_dev2;
    struct video_device	v4l2_vsc_video_dev3;
    struct video_device	v4l2_vsc_capture_dev;
    struct mutex        v4l2_vsc_video_device_lock;
    spinlock_t          slock;
    BOOLEAN             IsHalVscV4l2Open;
    struct task_struct *vp_thread;
};

struct vsc_fh {
	struct v4l2_fh fh;
// need to add some private data
	struct vsc_priv *vsc_priv;
	BOOLEAN IsMuteOffSubscribed;
	BOOLEAN IsWinEventSubscribed;
	unsigned int VideoDelay;
	BOOLEAN IsBspErrorSubscribed;
};
static struct v4l2_ext_vsc_active_win_info _g_act_info[2];
static unsigned int v4l2_vsc_download_fw_cnt = 0;
static int v4l2_vsc_init_cnt = 0;
int v4l2_vsc_init_stat = KWRAP_VP_INIT_FW_CHK_S;//see kwrap_vp_init_status
static int v4l2_vsc_download_fw_dbg_type = 0;//1:skip resume dl_fw
extern int g_de_device_opened;
unsigned int t_vsc_sec_prv, t_vsc_msec_prv;
LX_DE_RECT_T t_vsc_rect_prv;

/*----------------------------------------------------------------------------------------
	Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/
static char *ctrl_id_to_str(int id);
static int minor_num_to_win_id(int num);
static char *ctrl_id_ext_to_str(int id);
static int v4l2_vsc_probe(struct platform_device *pdev);
static int v4l2_vsc_remove(struct platform_device *pdev);
static int v4l2_vsc_resume(struct device *dev);
static int v4l2_vsc_suspend(struct device *dev);

static void v4l2_vsc_noti_act_win(unsigned int wid, kwrap_vp_active_video_window_t *window);
static int v4l2_vsc_reg_act_win_cb(int wid, int flag);

/* FOPS releated to V4L2 */
static int v4l2_dev_register(void *arg);
static void v4l2_vp_thread(void* data);
static void vsc_update_win_thread(void *data);
static void vsc_check_mute_thread(void *data);
static void vsc_check_delay_thread(void *data);

static int vsc_v4l2_report_csc_err(struct vsc_priv *p);
static int vsc_v4l2_report_fw_err(struct vsc_priv *p);
static int vsc_v4l2_report_ext_err(struct vsc_priv *p);

/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/
static struct task_struct *V4L2VscFwDlThread = NULL;

/*========================================================================================
	Implementation Group
========================================================================================*/


/*========================================================================================
	Staic Function Implementation Group
========================================================================================*/
static struct platform_device v4l2_vsc_pdev = {
	.name = "v4l2_vsc",
	.id = -1,
};

static struct dev_pm_ops const vsc_pm_ops = {
        .resume = v4l2_vsc_resume,
        .suspend = v4l2_vsc_suspend,
};

static struct platform_driver v4l2_vsc_driver = {
	.probe      = v4l2_vsc_probe,
	.driver     = {
		.name   = "v4l2_vsc",
		.owner  = THIS_MODULE,
		.pm     = &vsc_pm_ops,
	},
	.remove		= v4l2_vsc_remove,
};

int v4l2_vsc_device_init(void)
//static int __init v4l2_vsc_device_init(void)
{
	DE_NOTI("vsc  %s\n", __func__);
	platform_driver_register(&v4l2_vsc_driver);
	platform_device_register(&v4l2_vsc_pdev);

	//video_set_drvdata(&v4l2_vsc_video_dev0, &vsc_pdev);
	v4l2_dev_register(NULL);

	return 0;
}

static void __exit v4l2_vsc_device_exit(void)
{
	DE_NOTI("vsc  %s\n", __func__);

	platform_device_unregister(&v4l2_vsc_pdev);
	platform_driver_unregister(&v4l2_vsc_driver);
}

static int v4l2_vsc_get_fwopt(void)
{
	int pqefw = 0;
	char hw_opt[24];

	if (RET_OK==OS_ScanKernelCmdline("dispopts=%s", hw_opt))
	{
		if(strstr(hw_opt,"pqefw"))
		{
			pqefw = 1;
		}
	}

	DE_IO_NOTI_BACKUP("fwopt pqefw(%d)\n",pqefw);

	return pqefw;
}

static int c1_de_keep;	/* lg1k.de_keep=1 */
module_param_named(de_keep, c1_de_keep, int, 0644);

#define FW_PATH_LENGTH 	64
static int vsc_download_fw_bin(int index)
{
	int ret = 0;
	struct file *vsc_filp = NULL;
	mm_segment_t old_fs;
	//int config = 0;//legacy
	int fw_size = 0;
	int alloc_size = 0;
	char *p_fw = NULL;
	char fw_path[FW_PATH_LENGTH];
	LX_DE_FW_DWLD_T fw_opt;

	old_fs = get_fs();
	set_fs(get_ds());
	do {
		if (index<0)	{DE_IO_NOTI_BACKUP("dl_fw_bin index is wrong(%d)\n",index);ret = -1;break;}
		if (index>9)	{DE_IO_NOTI_BACKUP("dl_fw_bin index is wrong(%d)\n",index);ret = -2;break;}

		memset(fw_path,0,FW_PATH_LENGTH);
		snprintf(fw_path,FW_PATH_LENGTH,"/var/firmware/pqefw%d.bin", index);

		DE_IO_NOTI_BACKUP("dl_fw_bin searching : %s\n", fw_path);

		vsc_filp = filp_open(fw_path, O_RDONLY, 0);

		if (IS_ERR(vsc_filp))	{DE_IO_NOTI_BACKUP("dl_fw_bin no bin file(%p)\n",vsc_filp);ret = -3;break;}

		fw_size = vfs_llseek(vsc_filp, 0, SEEK_END);
		vfs_llseek(vsc_filp, 0, SEEK_SET);

		if (!fw_size)			{DE_IO_NOTI_BACKUP("dl_fw_bin bin size zero\n");ret = -4;break;}

		#if 1	//20200212, vfs_read moved to chip drv by cfg = 2
		fw_opt.inx = index;
		fw_opt.cfg = 2;
		fw_opt.size = fw_size;
		fw_opt.pData = (char *)vsc_filp;
		#else	//legacy
		do {
			if (v4l2_vsc_download_fw_cnt>0)
			{
				DE_IO_NOTI_BACKUP("dl_fw_bin skip alloc\n");
				config = 1;
				break;
			}

			alloc_size = ((fw_size + (0x1<<12))>>12)<<12;//4k align
			DE_IO_NOTI_BACKUP("dl_fw_bin size fw:%d(%x), alloc:%d(%x)\n",fw_size,fw_size,alloc_size,alloc_size);
			p_fw = (char *)kmalloc(alloc_size,GFP_KERNEL);
			if (!p_fw)				{DE_IO_NOTI_BACKUP("dl_fw_bin kmalloc error\n");ret = -5;break;}

			vsc_filp->f_pos = 0;
			ret = vfs_read(vsc_filp, p_fw, fw_size, &vsc_filp->f_pos);
			if (ret<0)				{DE_IO_NOTI_BACKUP("dl_fw_bin vfs_read error(%d)\n",ret);ret = -6;break;}
		} while(0);

		if (ret<0)	break;

		fw_opt.inx = index;
		fw_opt.cfg = config;
		fw_opt.size = fw_size;
		fw_opt.pData = (char *)p_fw;
		#endif

		DE_IO_NOTI_BACKUP("dl_fw_bin start binary loading : fw%d (cfg:%d)\n",index,fw_opt.cfg);

		ret = resource_mgr_ioctl(DE_IOW_FW_DOWNLOAD,(unsigned long)&fw_opt,CALL_FROM_KERNEL);

		filp_close(vsc_filp, NULL);  /* filp_close(filp, current->files) ?  */
		DE_IO_NOTI_BACKUP("dl_fw_bin fw%d (size:%d)\n",index,fw_size);
	} while(0);
	set_fs(old_fs);
	if (p_fw)	kfree(p_fw);

	DE_IO_NOTI_BACKUP("dl_fw_bin done : ret:%d\n",ret);
	return ret;
}

int v4l2_vsc_download_fw(void)
{
	int ret;
	int is_success;
	int index;
	int skip_bin_dl;
	UINT32 max_num = 1;
	LX_DE_FW_DWLD_T de_fw_opt;

	/* After a kexec the MCU still runs, with the same firmware and memory map. Loading it again only breaks it. */
	if (c1_de_keep && DE_HAL_IPCisAlive()) {
		DE_IO_NOTI_BACKUP("the MCU already runs, its firmware is kept\n");
		return RET_OK;
	}

	ret = DE_HAL_FW_GetMaxNum(&max_num);

	/* if (not support fw bin) && (suspend ~ resume), skip binary download. */
	if (0 == v4l2_vsc_get_fwopt() && v4l2_vsc_init_stat == KWRAP_VP_INIT_SUSPEND)
	{
		skip_bin_dl = 1;
	}
	else
	{
		skip_bin_dl = 0;
	}

	DE_IO_NOTI_BACKUP("dl_fw start(%d)(ret:%d)(num:%d)(stat:%d)(skip_bin_dl:%d)\n",\
		v4l2_vsc_download_fw_cnt,ret,max_num,v4l2_vsc_init_stat,skip_bin_dl);

	if (ret!=0)			max_num=1;
	if (max_num==0)		max_num=1;

	for (index = (max_num-1); index>=0; index--)
	{
		if (skip_bin_dl==1)
		{
			is_success = -100;
		}
		else
		{
			/* if bin download success, is_success = 0 */
			is_success = vsc_download_fw_bin(index);
		}

		DE_IO_NOTI_BACKUP("dl_fw check(is_success:%d)\n",is_success);

		/* if no bin file, loading form header */
		if (is_success!=0)
		{
			de_fw_opt.inx = index;
			de_fw_opt.cfg = 0;
			de_fw_opt.size = 0;
			de_fw_opt.pData = NULL;

			DE_IO_NOTI_BACKUP("dl_fw start header loading : fw%d\n",index);

			// de firmware download
			ret = resource_mgr_ioctl(DE_IOW_FW_DOWNLOAD,(unsigned long)&de_fw_opt,CALL_FROM_KERNEL);
		}
	}

	v4l2_vsc_download_fw_cnt++;

	DE_IO_NOTI_BACKUP("dl_fw done(%d)\n",v4l2_vsc_download_fw_cnt);

	return ret;
}

static int v4l2_fw_de_init(void)
{
	int ret = RET_OK;
	LX_DE_PANEL_TYPE_T panel_type;

	panel_type = LX_PANEL_TYPE_3840;
	ret = resource_mgr_ioctl(DE_IOW_DE_INIT,(unsigned long)&panel_type,CALL_FROM_KERNEL);

	return ret;
}

static int v4l2_fw_dl_reset_status(void)
{
	int ret = RET_OK;

	ipc_hal_ready_to_use(0);
	v4l2_vsc_init_cnt = 0;

	v4l2_fw_de_init();

	DE_IO_NOTI_BACKUP("reset_status done(%d)(%d)\n",v4l2_vsc_init_stat,v4l2_vsc_download_fw_cnt);

	return ret;
}

int vsc_suspend(void)
{
	int ret = RET_OK;

	DE_IO_NOTI_BACKUP("suspend start(%d)(%d)\n",v4l2_vsc_init_stat,v4l2_vsc_download_fw_cnt);

	v4l2_vsc_init_stat = KWRAP_VP_INIT_SUSPEND;

	DE_IO_NOTI_BACKUP("suspend done(%d)(%d)\n",v4l2_vsc_init_stat,v4l2_vsc_download_fw_cnt);

	return ret;
}

int v4l2_vsc_set_download_fw_dbg(int type)
{
	v4l2_vsc_download_fw_dbg_type = type;
	return 0;
}

int v4l2_vsc_get_download_fw_dbg(void)
{
	return v4l2_vsc_download_fw_dbg_type;
}

int vsc_resume(void)
{
	int ret = RET_OK;

	DE_IO_NOTI_BACKUP("resume start(%d)(%d)(%d)\n",\
		v4l2_vsc_init_stat,v4l2_vsc_download_fw_cnt,v4l2_vsc_download_fw_dbg_type);

	if (DE_HAL_IPCisAlive() == 0)
	{
		DE_IO_NOTI_BACKUP("resume download_fw\n");
		ret = v4l2_vsc_download_fw();
		ret = v4l2_fw_de_init();
	}
	v4l2_vsc_init_stat = KWRAP_VP_INIT_FW_DL_E;

	DE_IO_NOTI_BACKUP("resume done(%d)(%d)\n",v4l2_vsc_init_stat,v4l2_vsc_download_fw_cnt);

	return ret;
}

static int v4l2_fw_dl_thread(void *data)
{
	int ret = RET_OK;
	char s0[30];
	mm_segment_t old_fs;
	struct file *test_filp;

	ret = v4l2_fw_dl_reset_status();

	DE_IO_NOTI_BACKUP("fw_dl_thread start(%d)\n",v4l2_vsc_init_stat);

	while(1)
	{
		do {
			if (v4l2_vsc_init_stat == KWRAP_VP_INIT_FW_CHK_E)	break;
			if (v4l2_vsc_init_stat == KWRAP_VP_INIT_SUSPEND)	break;

			/* check count(timeout) */
			if (v4l2_vsc_init_cnt >= V4L2_VSC_FW_DL_TIME_OUT)
			{
				v4l2_vsc_init_stat = KWRAP_VP_INIT_FW_CHK_E;
				DE_IO_NOTI_BACKUP("fw_dl_thread check count(%d)(%d)\n",v4l2_vsc_init_stat,v4l2_vsc_init_cnt);
			}

			/* check /var */
			if (v4l2_vsc_init_stat == KWRAP_VP_INIT_FW_CHK_S)
			{
				old_fs = get_fs();
				set_fs(get_ds());
				//test_filp = filp_open("/var/temp", O_RDWR|O_CREAT, 0644);
				test_filp = filp_open("/var", O_RDONLY, 0);
				if (!IS_ERR(test_filp))
				{
					v4l2_vsc_init_stat = KWRAP_VP_INIT_FW_CHK_0;
					DE_IO_NOTI_BACKUP("fw_dl_thread CHK_S(%d)(%d)\n",v4l2_vsc_init_stat,v4l2_vsc_init_cnt);
					filp_close(test_filp, NULL);
				}
				//else	DE_NOTI("CHK_S(%p) ret:%d cnt:%d\n",test_filp,test_filp,v4l2_vsc_init_cnt);
				set_fs(old_fs);
			}

			/* check /var/firmware */
			if (v4l2_vsc_init_stat == KWRAP_VP_INIT_FW_CHK_0)
			{
				old_fs = get_fs();
				set_fs(get_ds());
				test_filp = filp_open("/var/firmware", O_RDONLY, 0);
				if (!IS_ERR(test_filp))
				{
					v4l2_vsc_init_stat = KWRAP_VP_INIT_FW_CHK_E;
					DE_IO_NOTI_BACKUP("fw_dl_thread CHK_0(%d)(%d)\n",v4l2_vsc_init_stat,v4l2_vsc_init_cnt);
					filp_close(test_filp, NULL);
				}
				//else	DE_NOTI("CHK_0(%p) ret:%d cnt:%d\n",test_filp,test_filp,v4l2_vsc_init_cnt);
				set_fs(old_fs);
			}

			/* increase count */
			if (v4l2_vsc_init_cnt < V4L2_VSC_FW_DL_INC_MAX)	v4l2_vsc_init_cnt++;
		} while(0);

		/* fw download */
		if (v4l2_vsc_init_stat == KWRAP_VP_INIT_FW_CHK_E)
		{
			ret = v4l2_vsc_download_fw();
			ipc_hal_ready_to_use(1);
			ipc_hal_restore();
			v4l2_vsc_init_stat = KWRAP_VP_INIT_FW_DL_E;
			break;
		}

		msleep(40);
	}
	DE_IO_NOTI_BACKUP("fw_dl_thread done(%d)(%d)[%s]\n",v4l2_vsc_init_stat,v4l2_vsc_init_cnt,V4L2_VSC_FW_DL_VERSION);

	return ret;
}

static int v4l2_vsc_probe(struct platform_device *pdev)
{
	int ret = 0;

	DE_IO_ClearTraceDataBuf();

	DE_IO_NOTI_BACKUP("vsc_probe  %s\n", __func__);

	if (0 == v4l2_vsc_get_fwopt())	/* if not support fw bin */
	{
		v4l2_vsc_download_fw();
		ipc_hal_ready_to_use(1);
		v4l2_fw_de_init();
		v4l2_vsc_init_stat = KWRAP_VP_INIT_FW_DL_E;
		DE_IO_NOTI_BACKUP("fw_dl done(%d)(%d)[%s]\n",v4l2_vsc_init_stat,v4l2_vsc_init_cnt,V4L2_VSC_FW_DL_VERSION);
	}
	else	/* if support fw bin */
	{
		v4l2_vsc_init_stat = KWRAP_VP_INIT_FW_CHK_S;	/* start */
		V4L2VscFwDlThread = kthread_create(v4l2_fw_dl_thread, (void*)NULL, "v4l2_fw_dl_thread");
		wake_up_process(V4L2VscFwDlThread);
	}

	DE_IO_NOTI_BACKUP("vsc_probe done\n");

	memset(_g_act_info, 0, sizeof(struct v4l2_ext_vsc_active_win_info)*2);

	vp_kwrap_initpicinfo();
	vp_kwrap_initactivewin();
	v4l2_vsc_bbd_init();

	return ret;
}

static int v4l2_vsc_remove(struct platform_device *pdev)
{
	DE_NOTI("vsc  %s\n", __func__);

	return 0;
}

static int v4l2_vsc_resume(struct device *dev)
{
	DE_NOTI("%s\n", __func__);
        return 0;
}

static int v4l2_vsc_suspend(struct device *dev)
{
	DE_NOTI("%s\n", __func__);
        return 0;
}

static int vsc_notification(struct vsc_priv *p)
{
	struct v4l2_event evt;

	if(p->ev_size > 64) return -1;

	memset(&evt, 0, sizeof(evt));
	evt.type = V4L2_EVENT_CTRL;
	evt.id	 = p->event;

	//if (p->event == V4L2_CID_EXT_VSC_SUBSCRIBE_BSP_ERROR)	DE_NOTI("[%d][%s]\n",p->ev_size,p->ev_data);

	memcpy(evt.u.data, p->ev_data, p->ev_size);
	v4l2_event_queue(p->vsc_vdev, &evt);

	//DE_NOTI("Post evt.type[0x%x] evt.id[0x%x] win_%d", \
	//	evt.type, evt.id, minor_num_to_win_id(p->vsc_vdev->num));

	return 0;
}

static void vsc_noti_ws(struct work_struct *work)
{
	struct vsc_priv *p;
	p = container_of(work, struct vsc_priv, vsc_noti_work);
	if(!p) {
		//DE_WARN("p[%p]", p);
		return;
	}
	vsc_notification(p);
}

static void process_poll(struct vsc_priv *p)
{
	//queue_work(system_wq, &p->vsc_noti_work);
	vsc_notification(p);
}

struct vsc_priv *new_vsc_priv(void)
{
	struct vsc_priv *p;

	p = kcalloc(1, sizeof(struct vsc_priv), GFP_KERNEL);
	if(!p)
	{
		DE_ERROR("alloc error for vsc priv.");
		return NULL;
	}
	INIT_LIST_HEAD(&p->list);
	init_waitqueue_head(&p->vsc_poll_wq);

	return p;
}

static struct vsc_fh *pfh[LX_DE_WIN_MAX] = { 0,0,0,0 };

static int v4l2_vsc_fh_open(struct file *flie)
{
	int ret = 0;
	struct vsc_priv *p;
	struct vsc_fh *fh;
	struct vsc_dev *dev  = video_drvdata(flie);

	//v4l2_vsc_init_cnt = 200;//removed
	DE_NOTI("vsc: open...(%d)(%d)\n",v4l2_vsc_init_stat,v4l2_vsc_init_cnt);

	fh = kzalloc(sizeof(struct vsc_fh), GFP_KERNEL);
	if (!fh)
	{
		DE_ERROR("vsc: allocation of file handle failed \n");
		ret = -ENOMEM;
		return ret;
	}

	v4l2_fh_init(&fh->fh, video_devdata(flie));

	p = new_vsc_priv();
	if(!p)
	{
		DE_ERROR("alloc of vsc priv failed");
		ret = -ENOMEM;
		goto fail_fh;
	}

	p->check_mute_thread = NULL;
	p->update_win_thread = NULL;
	p->check_delay_thread = NULL;

	p->process_poll = process_poll;
	p->vsc_vdev = video_devdata(flie);
	fh->vsc_priv = p;
	pfh[minor_num_to_win_id(p->vsc_vdev->num)] = fh;

	flie->private_data = fh;
	v4l2_fh_add(&fh->fh);

	//DE_NOTI("remove INIT_WORK");
	//INIT_WORK(&p->vsc_noti_work, vsc_noti_ws);

	/* de initialize */

	v4l2_vsc_bbd_update_info(minor_num_to_win_id(p->vsc_vdev->num),fh);

	// create vp thread
	if(dev->vp_thread == NULL && dev->IsHalVscV4l2Open == FALSE) {
		dev->vp_thread = kthread_create((void*)&v4l2_vp_thread,dev,"vsc_v4l2_thread");
		if(dev->vp_thread)
			DE_NOTI("======VSC V4L2 thread created for exxxternal input handlings %p %p\n",\
			dev->vp_thread,&v4l2_vp_thread);
		else
			DE_ERROR("VSC V4L2 thread creation Error\n");
		wake_up_process(dev->vp_thread);
	}
	else {
		DE_NOTI("VSC V4l2 Thread already created= %d\n",dev->IsHalVscV4l2Open);
	}

	if(pfh[minor_num_to_win_id(p->vsc_vdev->num)]) {
		pfh[minor_num_to_win_id(p->vsc_vdev->num)]->IsMuteOffSubscribed  = FALSE;
		pfh[minor_num_to_win_id(p->vsc_vdev->num)]->IsWinEventSubscribed = FALSE;
		pfh[minor_num_to_win_id(p->vsc_vdev->num)]->IsBspErrorSubscribed = FALSE;
	}

	DE_NOTI("index = %d, minor = %d, win_id[%d]",\
		fh->fh.vdev->index, fh->fh.vdev->minor, minor_num_to_win_id(p->vsc_vdev->num));

	dev->IsHalVscV4l2Open = TRUE;
	g_de_device_opened++;
	ret = vsc_open(1, minor_num_to_win_id(p->vsc_vdev->num));

	return ret;

fail_fh:
	kfree(fh);
	return ret;

}

static int v4l2_vsc_fh_release(struct file *flie)
{
	int ret = 0;
	struct vsc_fh *fh = flie->private_data;
	struct vsc_priv *p = fh->vsc_priv;
	struct video_device *vsc_vdev;
	struct vsc_dev *dev  = video_drvdata(flie);

	if(p->check_mute_thread) {
		DE_NOTI("p->check_mute_thread  : signal !");
		de_sync_signal(SYNC_WAIT_MUTEOFF);
		send_sig(SIGUSR1, p->check_mute_thread, 0); // send signal to thread
		kthread_stop(p->check_mute_thread);
		DE_NOTI("p->check_mute_thread  : stop !");
		p->check_mute_thread = NULL;
	}
	if(p->update_win_thread) {
		DE_NOTI("p->update_win_thread  : signal !");
		de_sync_signal(SYNC_WAIT_DELAY);
		kthread_stop(p->update_win_thread);
		DE_NOTI("p->update_win_thread  : stop !");
		p->update_win_thread = NULL;
	}
	if(p->check_delay_thread) {
		send_sig(SIGUSR1, p->check_delay_thread, 0); // send signal to thread
		kthread_stop(p->check_delay_thread);
		p->check_delay_thread = NULL;
	}

	vsc_vdev = video_devdata(flie);
	if(vsc_vdev)
	{
		kfree(fh->vsc_priv);
		fh->vsc_priv = NULL;
		pfh[minor_num_to_win_id(vsc_vdev->num)] = NULL;
	}

	v4l2_vsc_bbd_update_info(minor_num_to_win_id(vsc_vdev->num),NULL);

	DE_NOTI("vsc: close win[%d]\n", minor_num_to_win_id(vsc_vdev->num));

	v4l2_fh_release(flie);

	ret = vsc_open(0, minor_num_to_win_id(vsc_vdev->num));

	return ret;
}

static int v4l2_vsc_vidioc_s_ctrl(struct file *file, void *__fh,
				struct v4l2_control *ctrl)
{
	int ret;
	struct vsc_fh *fh = __fh;
	UINT8 win = minor_num_to_win_id(fh->fh.vdev->num);

	DE_NOTI("vsc:id 0x%x (%s), value %d\n", \
		ctrl->id, ctrl_id_to_str(ctrl->id),ctrl->value);

	switch (ctrl->id) {
	case V4L2_CID_BG_COLOR:
		{
			ret = vsc_set_mute(1, win, &ctrl->value);
		}
		break;
	case V4L2_CID_EXT_VSC_FREEZE:
		{
			ret = vsc_set_freeze(1, win, &ctrl->value);
		}
		break;
	case V4L2_CID_EXT_VSC_PATTERN:
		{
			ret = vsc_set_pattern(1, win, &ctrl->value);
		}
		break;
	case V4L2_CID_EXT_VSC_FRAME_DELAY:
		{
			ret = vsc_set_frame_delay(1, win, &ctrl->value);
		}
		break;
	case V4L2_CID_EXT_VSC_ADAPTIVE_STREAM:
		{
			ret = vsc_set_adaptives_stream(1, win, &ctrl->value);
		}
		break;
	case V4L2_CID_EXT_VSC_RGB444:
		{
			ret = vsc_set_rgb444(1, win, &ctrl->value);
		}
		break;
	case V4L2_CID_EXT_VSC_HDR_TYPE:
		{
			ret = vsc_set_hdr_type(1, win, &ctrl->value);

			//Call function of Dolby
			struct vsc_dolby_data info;
			struct v4l2_ext_vsc_input_src_info srcInfo = vsc_v4l2_get_input(win);
			info.ctrl = ctrl;
			info.extra[VSC_SRC_TYPE_INDEX] = srcInfo.src;
			if(RET_OK != vsc_v4l2_dolby_event(win,V4L2_CID_EXT_VSC_HDR_TYPE,&info)){
				DE_ERROR("Dolby EVENT failed!!!!!!\n");
			}
		}
		break;
	case V4L2_CID_EXT_VSC_FREEZE_FRAME_BUFFER:
		{
			ret = vsc_set_cvi_frz(1, win, &ctrl->value);
		}
		break;
#ifdef V4L2_CID_EXT_VSC_OCCUPATION_SUB_SCALER
	case V4L2_CID_EXT_VSC_OCCUPATION_SUB_SCALER:
		{
			ret = vsc_set_sub_occupy(1, win, &ctrl->value);
		}
		break;
#endif
#ifdef V4L2_CID_EXT_VSC_LOCAL_MUTE
		case V4L2_CID_EXT_VSC_LOCAL_MUTE:
		{
			ret = vsc_set_local_mute(1, win, &ctrl->value);
		}
		break;
#endif
#ifdef V4L2_CID_EXT_VSC_IPMODE
		case V4L2_CID_EXT_VSC_IPMODE:
		{
			ret = vsc_set_ipc_mode(1, win, (UINT32 *)&ctrl->value);
		}
		break;
#endif
	default:
		ret = -EINVAL;
	}

	return ret;
}

static int v4l2_vsc_vidioc_g_ctrl(struct file *file, void *__fh,
				struct v4l2_control *ctrl)
{
	int ret;
	struct vsc_fh *fh = __fh;
	UINT8 win = fh->fh.vdev->index;

	switch (ctrl->id) {
	case V4L2_CID_BG_COLOR:
		{
			ret = vsc_set_mute(0, win, &ctrl->value);
		}
		break;
	case V4L2_CID_EXT_VSC_FREEZE:
		{
			ret = vsc_set_freeze(0, win, &ctrl->value);
		}
		break;
	case V4L2_CID_EXT_VSC_PATTERN:
		{
			ret = vsc_set_pattern(0, win, &ctrl->value);
		}
		break;
	case V4L2_CID_EXT_VSC_FRAME_DELAY:
		{
			ret = vsc_set_frame_delay(0, win, &ctrl->value);
		}
		break;
	case V4L2_CID_EXT_VSC_ADAPTIVE_STREAM:
		{
			ret = vsc_set_adaptives_stream(0, win, &ctrl->value);
		}
		break;
	case V4L2_CID_EXT_VSC_RGB444:
		{
			ret = vsc_set_rgb444(0, win, &ctrl->value);
		}
		break;
	case V4L2_CID_EXT_VSC_HDR_TYPE:
		{
			ret = vsc_set_hdr_type(0, win, &ctrl->value);
		}
		break;
	case V4L2_CID_EXT_VSC_FREEZE_FRAME_BUFFER:
		{
			ret = vsc_set_cvi_frz(0, win, &ctrl->value);
		}
		break;
#ifdef V4L2_CID_EXT_VSC_OCCUPATION_SUB_SCALER
	case V4L2_CID_EXT_VSC_OCCUPATION_SUB_SCALER:
		{
			ret = vsc_set_sub_occupy(0, win, &ctrl->value);
		}
		break;
#endif
#ifdef V4L2_CID_EXT_VSC_LOCAL_MUTE
	case V4L2_CID_EXT_VSC_LOCAL_MUTE:
		{
			ret = vsc_set_local_mute(0, win, &ctrl->value);
		}
		break;
#endif
#ifdef V4L2_CID_EXT_VSC_IPMODE
		case V4L2_CID_EXT_VSC_IPMODE:
		{
			ret = vsc_set_ipc_mode(0, win, (UINT32 *)&ctrl->value);
		}
		break;
#endif
	default:
		{
			DE_NOTI("Not implemented - %s", \
				ctrl_id_ext_to_str(ctrl->id));
		}
		ret = -EINVAL;
	}

	DE_NOTI("vsc:id 0x%x (%s), value %d\n", \
		ctrl->id, ctrl_id_to_str(ctrl->id), ctrl->value);

	return 0;
}

static int vsc_set_ext_ctrl(struct v4l2_ext_control *ctrl, UINT8 win)
{
	int ret = 0;

	switch (ctrl->id) {
	case V4L2_CID_EXT_VSC_CONNECT_INFO:
		{
			struct v4l2_ext_vsc_connect_info param;
			if(copy_from_user(&param,\
				(void __user *)ctrl->string,\
				sizeof(struct v4l2_ext_vsc_connect_info)))
			{
				DE_ERROR("copy from user error ");
			}
			ret = vsc_set_input(1, win, &param);

		}
		break;
	case V4L2_CID_EXT_VSC_WIN_REGION:
		{
			struct v4l2_ext_vsc_win_region param;
			BOOLEAN flag = 0;
			if(pfh[win])
				flag = pfh[win]->IsWinEventSubscribed;
			if(copy_from_user(&param,\
				(void __user *)ctrl->string,\
				sizeof(struct v4l2_ext_vsc_win_region)))
			{
				DE_ERROR("copy from user error ");
			}
			ret = vsc_set_win_info(1, win, flag, &param);
		}
		break;
	case V4L2_CID_EXT_VSC_WIN_PROP:
		{
			struct v4l2_ext_vsc_win_prop param;
			if(copy_from_user(&param,\
				(void __user *)ctrl->string,\
				sizeof(struct v4l2_ext_vsc_win_prop)))
			{
				DE_ERROR("copy from user error ");
			}
			ret = vsc_set_sub_mode(1, win, &param);
		}
		break;
	case V4L2_CID_EXT_VSC_ZORDER:
		{
			struct v4l2_ext_vsc_zorder param;
			if(copy_from_user(&param,\
				(void __user *)ctrl->string,\
				sizeof(struct v4l2_ext_vsc_zorder)))
			{
				DE_ERROR("copy from user error ");
			}
			ret = vsc_set_zorder(1, win, &param);
		}
		break;
	case V4L2_CID_EXT_VSC_LATENCY_PATTERN:
		{
			struct v4l2_ext_vsc_latency_pattern_info param;
			if(copy_from_user(&param,\
				(void __user *)ctrl->string,\
				sizeof(struct v4l2_ext_vsc_latency_pattern_info)))
			{
				DE_ERROR("copy from user error ");
			}
			ret = v4l2_vbe_set_latency_pattern(1, win, &param);
		}
		break;
	case V4L2_CID_EXT_VSC_VDO_MODE:
		{
			struct v4l2_ext_vsc_vdo_mode param;
			if(copy_from_user(&param,\
				(void __user *)ctrl->string,\
				sizeof(struct v4l2_ext_vsc_vdo_mode)))
			{
				DE_ERROR("copy from user error ");
			}
			ret = vsc_set_vdo_mode(1, win, &param);
		}
		break;
	case V4L2_CID_EXT_VSC_HDR_TYPE:
		{
			ret = vsc_set_hdr_type(1, win, &ctrl->value);
			DE_NOTI("Setting HDR type\n");
		}
		break;
	case V4L2_CID_EXT_VSC_ORBIT_WINDOW:
		{
			struct v4l2_ext_vsc_orbit_window param;
			if(copy_from_user(&param,\
				(void __user *)ctrl->string,\
				sizeof(struct v4l2_ext_vsc_orbit_window)))
			{
				DE_ERROR("copy from user error ");
			}
			ret = vsc_set_orbit_window(1, win, &param);
		}
		break;
	case V4L2_CID_EXT_VSC_ORBIT_MOVE:
		{
			struct v4l2_ext_vsc_orbit_move param;
			if(copy_from_user(&param,\
				(void __user *)ctrl->string,\
				sizeof(struct v4l2_ext_vsc_orbit_move)))
			{
				DE_ERROR("copy from user error ");
			}
			ret = vsc_set_orbit_move(1, win, &param);
		}
		break;
#ifdef V4L2_CID_EXT_VSC_QUAD_MODE
	case V4L2_CID_EXT_VSC_QUAD_MODE:
		{
			unsigned int param;
			if(copy_from_user(&param,\
				(void __user *)ctrl->string,\
				sizeof(unsigned int)))
			{
				DE_ERROR("copy from user error ");
			}
			ret = vsc_set_quad_mode(1, win, &param);
		}
		break;
#endif
	default:
		{
			DE_NOTI("Not implemented - %s", \
				ctrl_id_ext_to_str(ctrl->id));
		}
		return -EINVAL;
	}

	/* TODO: Update the hardware */

	return ret;
}

static int v4l2_vsc_vidioc_s_ext_ctrls(struct file *file, void *__fh,
				struct v4l2_ext_controls *ctrls)
{
	struct vsc_fh *fh = __fh;
	int i, ret = 0;
	struct vsc_dev *dev  = video_drvdata(file);
	ktime_t 	   t;
	struct timespec ts;
//	UINT8 win = fh->fh.vdev->index;
	UINT8 win = minor_num_to_win_id(fh->fh.vdev->num);

	if (ctrls->ctrl_class == V4L2_CTRL_CLASS_USER) {
		for (i = 0; i < ctrls->count; i++) {
			struct v4l2_ext_control *ctrl = ctrls->controls + i;

			DE_NOTI("vsc:id 0x%x (%s)\n", \
				ctrl->id, ctrl_id_ext_to_str(ctrl->id));

			if(ctrl->id == V4L2_CID_EXT_VSC_WIN_REGION) {
				struct v4l2_ext_vsc_win_region param;
				t  = ktime_get_real();
				ts = ktime_to_timespec(t);
				t_vsc_sec_prv = ts.tv_sec;
				t_vsc_msec_prv = ts.tv_nsec/1000000;
				copy_from_user(&param, (void __user *)ctrl->string, sizeof(struct v4l2_ext_vsc_win_region));
				t_vsc_rect_prv.x = param.out.x;
				t_vsc_rect_prv.y = param.out.y;
				t_vsc_rect_prv.w = param.out.w;
				t_vsc_rect_prv.h = param.out.h;
			}

			ret = vsc_set_ext_ctrl(ctrl, win);
			if (ret) {
				ctrls->error_idx = i;
				break;
			}
		}
		return ret;

	}
	return ret;

}

static int vsc_get_ext_ctrl(struct v4l2_ext_control *ctrl, UINT8 win)
{
	int ret = 0;

	switch (ctrl->id) {
	case V4L2_CID_EXT_VSC_CONNECT_INFO:
		{
			struct v4l2_ext_vsc_connect_info param;
			memset(&param, 0, sizeof(struct v4l2_ext_vsc_connect_info));

			ret = vsc_set_input(0, win, &param);
			if(copy_to_user((void __user *)ctrl->string, \
				(void *)&param, sizeof(struct v4l2_ext_vsc_connect_info)))
			{
				DE_ERROR("copy_to_user error");
			}
		}
		break;
	case V4L2_CID_EXT_VSC_WIN_REGION:
		{
			struct v4l2_ext_vsc_win_region param;
			memset(&param, 0, sizeof(struct v4l2_ext_vsc_win_region));

			ret = vsc_set_win_info(0, win, 0, &param);
			if(copy_to_user((void __user *)ctrl->string, \
				(void *)&param, sizeof(struct v4l2_ext_vsc_win_region)))
			{
				DE_ERROR("copy_to_user error");
			}
		}
		break;
	case V4L2_CID_EXT_VSC_WIN_PROP:
		{
			struct v4l2_ext_vsc_win_prop param;
			memset(&param, 0, sizeof(struct v4l2_ext_vsc_win_prop));

			ret = vsc_set_sub_mode(0, win, &param);
			if(copy_to_user((void __user *)ctrl->string, \
				(void *)&param, sizeof(struct v4l2_ext_vsc_win_prop)))
			{
				DE_ERROR("copy_to_user error");
			}
		}
		break;
	case V4L2_CID_EXT_VSC_ZORDER:
		{
			struct v4l2_ext_vsc_zorder param;
			memset(&param, 0, sizeof(struct v4l2_ext_vsc_zorder));

			ret = vsc_set_zorder(0, win, &param);
			if(copy_to_user((void __user *)ctrl->string, \
				(void *)&param, sizeof(struct v4l2_ext_vsc_zorder)))
			{
				DE_ERROR("copy_to_user error");
			}
		}
		break;
	case V4L2_CID_EXT_VSC_LATENCY_PATTERN:
		{
			struct v4l2_ext_vsc_latency_pattern_info param;
			memset(&param, 0, sizeof(struct v4l2_ext_vsc_latency_pattern_info));

			ret = vsc_set_latency_pattern(0, win, &param);
			if(copy_to_user((void __user *)ctrl->string, \
				(void *)&param, sizeof(struct v4l2_ext_vsc_latency_pattern_info)))
			{
				DE_ERROR("copy_to_user error");
			}
		}
		break;
	case V4L2_CID_EXT_VSC_LIMITED_WIN_RATIO:
		{
			struct v4l2_ext_vsc_scaler_ratio param;
			param.h_scaledown_ratio = 0;
			param.h_scaleup_ratio   = 0;
			param.v_scaledown_ratio = 0;
			param.v_scaleup_ratio   = 0;
			if(copy_to_user((void __user *)ctrl->string, \
				(void *)&param, sizeof(struct v4l2_ext_vsc_scaler_ratio)))
			{
				DE_ERROR("copy_to_user error");
			}
		}
		break;
	case V4L2_CID_EXT_VSC_VDO_MODE:
		{
			struct v4l2_ext_vsc_vdo_mode param;
			memset(&param, 0, sizeof(struct v4l2_ext_vsc_vdo_mode));

			ret = vsc_set_vdo_mode(0, win, &param);
			if(copy_to_user((void __user *)ctrl->string, \
				(void *)&param, sizeof(struct v4l2_ext_vsc_vdo_mode)))
			{
				DE_ERROR("copy_to_user error");
			}
		}
		break;
	case V4L2_CID_EXT_VSC_ACTIVE_WIN_INFO:
		{
			struct v4l2_ext_vsc_active_win_info *p;
			if (win>2)	break;
			p = &_g_act_info[win];
			DE_NOTI("wid:%d, org:%d,%d,%d,%d, act:%d,%d,%d,%d\n",win,\
				p->original.x,p->original.y,p->original.w,p->original.h,\
				p->active.x,p->active.y,p->active.w,p->active.h);
			if(copy_to_user((void __user *)ctrl->string, \
				(void *)p, sizeof(struct v4l2_ext_vsc_active_win_info)))
			{
				DE_ERROR("copy_to_user error");
			}
		}
		break;
	case V4L2_CID_EXT_VSC_READ_FRAME_BUFFER_INFO:
		{
			struct v4l2_ext_vsc_pixel_color_info param;
			struct v4l2_ext_vsc_pixel_color_info arg_buf;
			struct v4l2_ext_vsc_color_pixel_data *pixel;
			unsigned int size, i;
			memset(&param, 0, sizeof(struct v4l2_ext_vsc_pixel_color_info));
			if(copy_from_user(&arg_buf,\
				(void __user *)ctrl->string,\
				sizeof(struct v4l2_ext_vsc_pixel_color_info)))
			{
				DE_ERROR("copy from user error ");
			}
			if (is_compat_task())
				arg_buf.p_data = (unsigned char *)(uintptr_t)arg_buf.compat_data;

			if(copy_to_user((void __user *)ctrl->string, \
				&arg_buf,\
				sizeof(struct v4l2_ext_vsc_pixel_color_info)))
			{
				DE_ERROR("copy_to_user error\n");
			}
			memcpy((void*)&param, (void*)&arg_buf, sizeof(struct v4l2_ext_vsc_pixel_color_info));

			size = param.r.w * param.r.h * sizeof(struct v4l2_ext_vsc_color_pixel_data);
			//DE_NOTI("w[%d] h[%d] alloc size[%d]", param.r.w, param.r.h, size);
			pixel = (struct v4l2_ext_vsc_color_pixel_data *)kmalloc(size, GFP_KERNEL);
			param.p_data = pixel;
			ret = vsc_set_read_cvi_pixel(0, win, &param);
			if(copy_to_user((void __user *)arg_buf.p_data, (void *)param.p_data, size))
			{
				DE_ERROR("copy_to_user error");
			}
			arg_buf.format = param.format;
			arg_buf.depth  = param.depth;

			size = param.r.w * param.r.h;
#if 0 // request from SCDCR-2300
			for(i=0;i<size;i++)
			{ // reorder y<->cb
				UINT32 temp = arg_buf.p_data[i].y;
				arg_buf.p_data[i].y = arg_buf.p_data[i].cb;
				arg_buf.p_data[i].cb = temp;
			}
#endif
			//DE_NOTI("[after copy & reorder]  (Y,Cb,Cr)=(%d,%d,%d)\n",
			//		arg_buf.p_data[0].y, arg_buf.p_data[0].cb, arg_buf.p_data[0].cr);
			kfree(pixel);
		}
		break;
	case V4L2_CID_EXT_VSC_ORBIT_WINDOW:
		{
			struct v4l2_ext_vsc_orbit_window param;
			memset(&param, 0, sizeof(struct v4l2_ext_vsc_orbit_window));

			ret = vsc_set_orbit_window(0, win, &param);
			if(copy_to_user((void __user *)ctrl->string, \
				(void *)&param, sizeof(struct v4l2_ext_vsc_orbit_window)))
			{
				DE_ERROR("copy_to_user error");
			}	
		}
		break;
	case V4L2_CID_EXT_VSC_ORBIT_MOVE:
		{
			struct v4l2_ext_vsc_orbit_move param;
			memset(&param, 0, sizeof(struct v4l2_ext_vsc_orbit_move));

			ret = vsc_set_orbit_move(0, win, &param);
			if(copy_to_user((void __user *)ctrl->string, \
				(void *)&param, sizeof(struct v4l2_ext_vsc_orbit_move)))
			{
				DE_ERROR("copy_to_user error");
			}	
		}
		break;
	default:
		return -EINVAL;
	}
	return 0;
}


static int v4l2_vsc_vidioc_g_ext_ctrls(struct file *file, void *__fh,
				struct v4l2_ext_controls *ctrls)
{
	struct vsc_fh *fh = __fh;
	UINT8 win = minor_num_to_win_id(fh->fh.vdev->num);

	int i, ret = 0;

	if (ctrls->ctrl_class == V4L2_CTRL_CLASS_USER) {
		for (i = 0; i < ctrls->count; i++) {
			struct v4l2_ext_control *ctrl = ctrls->controls + i;

			if(ctrl->id != V4L2_CID_EXT_VSC_WIN_REGION && \
				ctrl->id != V4L2_CID_EXT_VSC_READ_FRAME_BUFFER_INFO)
				DE_NOTI("vsc[%d]:id 0x%x (%s)\n", \
				win, ctrl->id, ctrl_id_ext_to_str(ctrl->id));

			ret = vsc_get_ext_ctrl(ctrl, win);
			if (ret) {
				ctrls->error_idx = i;
				break;
			}
		}
		return ret;
	}

	return -EINVAL;
}

static int v4l2_vsc_vidioc_querycap(struct file *file, void *__fh, struct v4l2_capability *cap)
{
	struct vsc_fh *fh = __fh;
	UINT8 win = minor_num_to_win_id(fh->fh.vdev->num);

	cap->bus_info[0] = 0;
	cap->device_caps = V4L2_CAP_VIDEO_CAPTURE;
	cap->capabilities = cap->device_caps | V4L2_CAP_DEVICE_CAPS;

	// refer to SCDCR-2432
	if(!LX_COMP_CHIP(lx_chip_rev(),LX_CHIP_E60)){
		strncpy(cap->driver, "e60", sizeof(cap->driver)-1);
	}
	else if(!LX_COMP_CHIP(lx_chip_rev(),LX_CHIP_O20)){
		strncpy(cap->driver, "o20", sizeof(cap->driver)-1);
	}
	else {
		strncpy(cap->driver, "m16p3", sizeof(cap->driver)-1);
	}

	switch(win)
	{
		case 0:
			strncpy(cap->card, "scaler_main", sizeof(cap->card)-1);break;
		case 1:
			strncpy(cap->card, "scaler_sub0", sizeof(cap->card)-1);break;
		case 2:
			strncpy(cap->card, "scaler_sub1", sizeof(cap->card)-1);break;
		case 3:
			strncpy(cap->card, "scaler_sub2", sizeof(cap->card)-1);break;
		default:
			break;
	}
	cap->version = LINUX_VERSION_CODE; // #define KERNEL_VERSION(a,b,c) (((a) << 16) + ((b) << 8) + (c))

	DE_NOTI("Query cap !!!!! soc[%s] card[%s]\n", cap->driver, cap->card);

	return 0;
}

static int v4l2_vsc_vidioc_s_input(struct file *file, void *__fh, unsigned int i)
{
//	struct vsc_fh *fh = __fh;

	DE_NOTI("vsc: set input %d\n", i);

	return 0;
}

static int v4l2_vsc_vidioc_g_input(struct file *file, void *__fh, unsigned int i)
{
//	struct vsc_fh *fh = __fh;

	DE_NOTI("vsc: get input %d\n", i);

	return 0;
}

static int v4l2_vsc_vidioc_s_output(struct file *file, void *__fh, unsigned int i)
{
//	struct vsc_fh *fh = __fh;

	DE_NOTI("vsc: set output %d\n", i);

	return 0;
}

static int v4l2_vsc_vidioc_g_output(struct file *file, void *__fh, unsigned int i)
{
//	struct vsc_fh *fh = __fh;

	DE_NOTI("vsc: get output %d\n", i);

	return 0;
}

static int v4l2_vsc_vidioc_subscribe_event(struct v4l2_fh *__fh,
				const struct v4l2_event_subscription *sub)
{
	int ret = 0;
	int wid;
	struct vsc_fh *pvsc_fh = container_of(__fh, struct vsc_fh, fh);
	struct vsc_priv *p = pvsc_fh->vsc_priv;

	if (!__fh)	{DE_ERROR("__fh null\n");	return -EINVAL;}
	if (!sub)	{DE_ERROR("sub null\n");	return -EINVAL;}
	if (!pvsc_fh){DE_ERROR("pvsc_fh null\n");return -EINVAL;}

	wid = minor_num_to_win_id(__fh->vdev->num);
	DE_NOTI("vsc[%d] type 0x%x, id 0x%x (base:0x%x)\n", \
		wid, sub->type, sub->id, V4L2_CID_USER_EXT_VSC_BASE);

	v4l2_vsc_bbd_update_subscribe(wid, sub->id, 1, (void *)pfh[wid]);

	if (sub->id == V4L2_CID_EXT_VSC_SUBSCRIBE_ACTIVE_WIN)
	{
		ret = v4l2_vsc_reg_act_win_cb(wid, 1);//see vsc_registeractivevideowindowcallback
		if (ret)	{DE_ERROR("regactcb(%d, 1) error\n",wid);	return -EINVAL;}
		else		{DE_NOTI("regactcb(%d, 1)\n",wid);}
	}
	else if(sub->id == V4L2_CID_EXT_VSC_SUBSCRIBE_MUTE_OFF)
	{
		if(!p->check_mute_thread) {
			p->check_mute_thread = kthread_run(vsc_check_mute_thread, p, "%s", "check_mute");
		}
	}
	else if(sub->id == V4L2_CID_EXT_VSC_SUBSCRIBE_APPLYING_DONE_WINDOW_REGION)
	{
		if(!p->update_win_thread) {
			p->update_win_thread = kthread_run(vsc_update_win_thread, p, "%s", "update_window_update");
			if(pfh[wid]) pfh[wid]->IsWinEventSubscribed = TRUE;
		}
	}
	else if(sub->id == V4L2_CID_EXT_VSC_SUBSCRIBE_VIDEO_DELAY)
	{
		if(!p->check_delay_thread) {
			p->check_delay_thread = kthread_run(vsc_check_delay_thread, p, "%s", "check_pipeline_delay");
			if(pfh[wid]) pfh[wid]->VideoDelay = 0; // reset delay value
		}
	}
	else if(sub->id == V4L2_CID_EXT_VSC_SUBSCRIBE_BSP_ERROR)
	{
		if(pfh[wid]) pfh[wid]->IsBspErrorSubscribed = TRUE;
	}

	return v4l2_event_subscribe(__fh, sub, 32, NULL);
}

static int v4l2_vsc_vidioc_unsubscribe_event(struct v4l2_fh *__fh,
				const struct v4l2_event_subscription *sub)
{
	int ret = 0;
	int wid;
	struct vsc_fh *pvsc_fh = container_of(__fh, struct vsc_fh, fh);
	struct vsc_priv *p = pvsc_fh->vsc_priv;

	if (!__fh)	{DE_ERROR("__fh null\n");	return -EINVAL;}
	if (!sub)	{DE_ERROR("sub null\n");	return -EINVAL;}
	if (!pvsc_fh){DE_ERROR("pvsc_fh null\n");return -EINVAL;}

	wid = minor_num_to_win_id(__fh->vdev->num);
	DE_NOTI("vsc[%d] type 0x%x, id 0x%x (base:0x%x)\n", \
		wid, sub->type, sub->id, V4L2_CID_USER_EXT_VSC_BASE);

	// remove CLEAR_SUBSCRIBE event - 20190703, refer to SCDCR-2525
	if (sub->id == V4L2_CID_EXT_VSC_SUBSCRIBE_ACTIVE_WIN)
	{
		ret = v4l2_vsc_reg_act_win_cb(wid, 0);//see vsc_registeractivevideowindowcallback
		if (ret)	{DE_ERROR("regactcb(%d, 0) error\n",wid);	return -EINVAL;}
		else		{DE_NOTI("regactcb(%d, 0)\n",wid);}
	}
	else if(sub->id == V4L2_CID_EXT_VSC_SUBSCRIBE_MUTE_OFF)
	{
		if(p->check_mute_thread) {
			DE_NOTI("p->check_mute_thread  : signal !");
			de_sync_signal(SYNC_WAIT_MUTEOFF);
			kthread_stop(p->check_mute_thread);
			DE_NOTI("p->check_mute_thread  : stop !");
			p->check_mute_thread = NULL;
		}
	}
	else if(sub->id == V4L2_CID_EXT_VSC_SUBSCRIBE_APPLYING_DONE_WINDOW_REGION)
	{
		if(p->update_win_thread) {
			DE_NOTI("p->update_win_thread  : signal !");
			de_sync_signal(SYNC_WAIT_DELAY);
			kthread_stop(p->update_win_thread);
			DE_NOTI("p->update_win_thread  : stop !");
			p->update_win_thread = NULL;
			if(pfh[wid]) pfh[wid]->IsWinEventSubscribed = FALSE;
		}
	}
	else if(sub->id == V4L2_CID_EXT_VSC_SUBSCRIBE_VIDEO_DELAY)
	{
		if(p->check_delay_thread) {
			send_sig(SIGUSR1, p->check_delay_thread, 0); // send signal to thread
			kthread_stop(p->check_delay_thread);
			p->check_delay_thread = NULL;
		}
	}
	else if(sub->id == V4L2_CID_EXT_VSC_SUBSCRIBE_BSP_ERROR)
	{
		if(pfh[wid]) pfh[wid]->IsBspErrorSubscribed = FALSE;
	}

	v4l2_vsc_bbd_update_subscribe(wid, sub->id, 0, (void *)pfh[wid]);

	return v4l2_event_unsubscribe(__fh, sub);
}

static unsigned int v4l2_vsc_poll(struct file *file, poll_table *wait)
{
	struct vsc_fh *fh = (struct vsc_fh *)file->private_data;
	int rc = 0;
	unsigned long req_events = poll_requested_events(wait);

	//DE_NOTI("vsc:req_events 0x%lx\n", req_events);

	poll_wait(file,  &fh->fh.wait, wait);

	if (v4l2_event_pending(&fh->fh))
		rc |= POLLPRI;
#if 0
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

	DE_NOTI("vsc: rc 0x%x\n", rc);
#endif
	return rc;
}

static char *ctrl_id_to_str(int id)
{
    switch (id)
	{
		case V4L2_CID_BG_COLOR :
			return "V4L2_CID_BG_COLOR";
		case V4L2_CID_EXT_VSC_FREEZE :
			return "V4L2_CID_EXT_VSC_FREEZE";
		case V4L2_CID_EXT_VSC_PATTERN:
			return "V4L2_CID_EXT_VSC_PATTERN";
		case V4L2_CID_EXT_VSC_FREEZE_FRAME_BUFFER:
			return "V4L2_CID_EXT_VSC_FREEZE_FRAME_BUFFER";
		case V4L2_CID_EXT_VSC_RGB444:
			return "V4L2_CID_EXT_VSC_RGB444";
		case V4L2_CID_EXT_VSC_ADAPTIVE_STREAM:
			return "V4L2_CID_EXT_VSC_ADAPTIVE_STREAM";
		case V4L2_CID_EXT_VSC_HDR_TYPE:
			return "V4L2_CID_EXT_VSC_HDR_TYPE";
		case V4L2_CID_EXT_VSC_OCCUPATION_SUB_SCALER:
			return "V4L2_CID_EXT_VSC_OCCUPATION_SUB_SCALER";
#ifdef V4L2_CID_EXT_VSC_LOCAL_MUTE
		case V4L2_CID_EXT_VSC_LOCAL_MUTE:
			return "V4L2_CID_EXT_VSC_LOCAL_MUTE";
#endif
#ifdef V4L2_CID_EXT_VSC_IPMODE
		case V4L2_CID_EXT_VSC_IPMODE:
			return "V4L2_CID_EXT_VSC_IPMODE";
#endif
		default:
			return "CID Unkown";
	}
}

static int minor_num_to_win_id(int num)
{
	switch(num)
	{
		case V4L2_EXT_DEV_NO_SCALER0:
			return 0;
		case V4L2_EXT_DEV_NO_SCALER1:
			return 1;
		case V4L2_EXT_DEV_NO_SCALER2:
			return 2;
		case V4L2_EXT_DEV_NO_SCALER3:
			return 3;
		default:
			DE_WARN("invalid video device number[%d]", num);
			return 0x0;
	}
}

static char *ctrl_id_ext_to_str(int id)
{
    switch (id)
	{
		case V4L2_CID_EXT_VSC_WIN_REGION :
			return "V4L2_CID_EXT_VSC_WIN_REGION";
		case V4L2_CID_EXT_VSC_WIN_PROP:
			return "V4L2_CID_EXT_VSC_WIN_PROP";
		case V4L2_CID_EXT_VSC_FRAME_DELAY:
			return "V4L2_CID_EXT_VSC_FRAME_DELAY";
		case V4L2_CID_EXT_VSC_ZORDER:
			return "V4L2_CID_EXT_VSC_ZORDER";
		case V4L2_CID_EXT_VSC_LIMITED_WIN_RATIO:
			return "V4L2_CID_EXT_VSC_LIMITED_WIN_RATIO";
		case V4L2_CID_EXT_VSC_LATENCY_PATTERN:
			return "V4L2_CID_EXT_VSC_LATENCY_PATTERN";
		case V4L2_CID_EXT_VSC_ADAPTIVE_STREAM:
			return "V4L2_CID_EXT_VSC_ADAPTIVE_STREAM";
		case V4L2_CID_EXT_VSC_RGB444:
			return "V4L2_CID_EXT_VSC_RGB444";
		case V4L2_CID_EXT_VSC_VDO_MODE:
			return "V4L2_CID_EXT_VSC_VDO_MODE";
		case V4L2_CID_EXT_VSC_HDR_TYPE:
			return "V4L2_CID_EXT_VSC_HDR_TYPE";
		case V4L2_CID_EXT_VSC_CONNECT_INFO:
			return "V4L2_CID_EXT_VSC_CONNECT_INFO";
		case V4L2_CID_EXT_VSC_ACTIVE_WIN_INFO:
			return "V4L2_CID_EXT_VSC_ACTIVE_WIN_INFO";
		case V4L2_CID_EXT_VSC_SUBSCRIBE_MUTE_OFF:
			return "V4L2_CID_EXT_VSC_SUBSCRIBE_MUTE_OFF";
		case V4L2_CID_EXT_VSC_CLEAR_SUBSCRIBE_MUTE_OFF:
			return "V4L2_CID_EXT_VSC_CLEAR_SUBSCRIBE_MUTE_OFF";
		case V4L2_CID_EXT_VSC_SUBSCRIBE_ACTIVE_WIN:
			return "V4L2_CID_EXT_VSC_SUBSCRIBE_ACTIVE_WIN";
		case V4L2_CID_EXT_VSC_CLEAR_SUBSCRIBE_ACTIVE_WIN:
			return "V4L2_CID_EXT_VSC_CLEAR_SUBSCRIBE_ACTIVE_WIN";
		case V4L2_CID_EXT_VSC_READ_FRAME_BUFFER_INFO:
			return "V4L2_CID_EXT_VSC_READ_FRAME_BUFFER_INFO";
		case V4L2_CID_EXT_VSC_OCCUPATION_SUB_SCALER:
			return "V4L2_CID_EXT_VSC_OCCUPATION_SUB_SCALER";
		case V4L2_CID_EXT_VSC_SUBSCRIBE_APPLYING_DONE_WINDOW_REGION:
			return "V4L2_CID_EXT_VSC_SUBSCRIBE_APPLYING_DONE_WINDOW_REGION";
		case V4L2_CID_EXT_VSC_ORBIT_MOVE:
			return "V4L2_CID_EXT_VSC_ORBIT_MOVE";
		case V4L2_CID_EXT_VSC_ORBIT_WINDOW:
			return "V4L2_CID_EXT_VSC_ORBIT_WINDOW";
		default:
			return "Ext. CID Unkown";
	}
}

struct v4l2_file_operations v4l2_vsc_fops = {
	.owner		= THIS_MODULE,
	.open		= v4l2_vsc_fh_open,
	.release	= v4l2_vsc_fh_release,
	.unlocked_ioctl = video_ioctl2,
//	.read       = vb2_fop_read,
//	.write      = vb2_fop_write,
//	.mmap       = vb2_fop_mmap,
	.poll = v4l2_vsc_poll,
};

struct v4l2_ioctl_ops v4l2_vsc_ioctl_ops = {
	.vidioc_querycap		= v4l2_vsc_vidioc_querycap,
	.vidioc_s_ctrl			= v4l2_vsc_vidioc_s_ctrl,
	.vidioc_g_ctrl			= v4l2_vsc_vidioc_g_ctrl,
	.vidioc_s_ext_ctrls		= v4l2_vsc_vidioc_s_ext_ctrls,
	.vidioc_g_ext_ctrls		= v4l2_vsc_vidioc_g_ext_ctrls,
	.vidioc_s_input			= v4l2_vsc_vidioc_s_input,
	.vidioc_g_input			= v4l2_vsc_vidioc_g_input,
	.vidioc_s_output		= v4l2_vsc_vidioc_s_output,
	.vidioc_g_output		= v4l2_vsc_vidioc_g_output,
	.vidioc_log_status      = v4l2_ctrl_log_status,
	.vidioc_subscribe_event = v4l2_vsc_vidioc_subscribe_event,
	.vidioc_unsubscribe_event = v4l2_vsc_vidioc_unsubscribe_event,
};

static int v4l2_vsc_register(void *arg)
{
	int ret;
	struct vsc_dev *dev;
	struct video_device *vfd;
	struct vb2_queue *q;

	DE_NOTI("vsc  %s [20210412]\n", __func__);

    /* allocate main vivid state structure */
	dev = kzalloc(sizeof(*dev), GFP_KERNEL);
	if (!dev)
		return -ENOMEM;

	do {
		/* Won Hur Note : I followed the steps mention at https://lwn.net/Articles/313784/ */
		ret = v4l2_device_register(&v4l2_vsc_pdev.dev, &dev->v4l2_vsc_dev);
		if(ret < 0){
			DE_NOTI(" vsc : v4l2_device_register error[%d]\n", ret);
			break;
		}

		spin_lock_init(&dev->slock);
		mutex_init(&dev->v4l2_vsc_video_device_lock);
		dev->IsHalVscV4l2Open = FALSE;

		// win_0
		vfd = &dev->v4l2_vsc_video_dev0;
		strlcpy(vfd->name, "vsc-video-dev0", sizeof(vfd->name));
		vfd->v4l2_dev  = &dev->v4l2_vsc_dev;
		vfd->fops      = &v4l2_vsc_fops;
		vfd->ioctl_ops = &v4l2_vsc_ioctl_ops;
		vfd->release   = video_device_release_empty;
		vfd->lock      = &dev->v4l2_vsc_video_device_lock;
		video_set_drvdata(vfd, dev);

		ret = video_register_device(vfd, VFL_TYPE_GRABBER, V4L2_VIDEO_MINOR_NUMBER);
		if (ret < 0) {
		    DE_NOTI("video device register error: %d\n", ret);
		    return -1;
		}

		// win_1
		vfd = &dev->v4l2_vsc_video_dev1;
		strlcpy(vfd->name, "vsc-video-dev1", sizeof(vfd->name));
		vfd->v4l2_dev  = &dev->v4l2_vsc_dev;
		vfd->fops      = &v4l2_vsc_fops;
		vfd->ioctl_ops = &v4l2_vsc_ioctl_ops;
		vfd->release   = video_device_release_empty;
		vfd->lock      = &dev->v4l2_vsc_video_device_lock;
		video_set_drvdata(vfd, dev);

		ret = video_register_device(vfd, VFL_TYPE_GRABBER, V4L2_VIDEO_MINOR_NUMBER+1);
		if (ret < 0) {
		    DE_NOTI("video device register error: %d\n", ret);
		    return -1;
		}

		// win_2
		vfd = &dev->v4l2_vsc_video_dev2;
		strlcpy(vfd->name, "vsc-video-dev2", sizeof(vfd->name));
		vfd->v4l2_dev  = &dev->v4l2_vsc_dev;
		vfd->fops      = &v4l2_vsc_fops;
		vfd->ioctl_ops = &v4l2_vsc_ioctl_ops;
		vfd->release   = video_device_release_empty;
		vfd->lock      = &dev->v4l2_vsc_video_device_lock;
		video_set_drvdata(vfd, dev);

		ret = video_register_device(vfd, VFL_TYPE_GRABBER, V4L2_VIDEO_MINOR_NUMBER+2);
		if (ret < 0) {
			DE_NOTI("video device register error: %d\n", ret);
			return -1;
		}

		// win_3
		vfd = &dev->v4l2_vsc_video_dev3;
		strlcpy(vfd->name, "vsc-video-dev3", sizeof(vfd->name));
		vfd->v4l2_dev  = &dev->v4l2_vsc_dev;
		vfd->fops      = &v4l2_vsc_fops;
		vfd->ioctl_ops = &v4l2_vsc_ioctl_ops;
		vfd->release   = video_device_release_empty;
		vfd->lock      = &dev->v4l2_vsc_video_device_lock;
		video_set_drvdata(vfd, dev);

		ret = video_register_device(vfd, VFL_TYPE_GRABBER, V4L2_VIDEO_MINOR_NUMBER+3);
		if (ret < 0) {
		    DE_NOTI("video device register error: %d\n", ret);
		    return -1;
		}
	}while(0);

	return ret;
}

static int v4l2_dev_register(void *arg)
{
	DE_NOTI("vsc  %s\n", __func__);

	do{
		if(v4l2_vsc_register(arg) < 0)
		{
			DE_NOTI("v4l2_vsc_register error\n");
			return -1;
		}
		if(v4l2_vt_register(arg) < 0)
		{
			DE_NOTI("v4l2_vt_register error\n");
			return -1;
		}
		if(v4l2_gps_register(arg) < 0)
		{
			DE_NOTI("v4l2_gps_register error\n");
			//return -1;
		}
		if(v4l2_dolby_register(arg) < 0)

		{
			DE_NOTI("v4l2_dolby_register error\n");
			return -1;
		}
	} while(0);

	return 0;
}

void post_event(int win, int type, int val)
{
	struct vsc_priv *p;
	int len;
	char err_str[7][64] = {"FW exception : PC[0x50000016]",\
		"Mute status : 25006 (no signal)",\
		"FRC  status : 3203",\
		"Dolby vision meta error(HDMI) ", \
		"VCP empty, IPP & ND wait error", \
		"Input CSC error", \
		"manual error from vsc0 - cause[7] "};

	if (win>2)		{DE_NOTI("wid : not support(%d) skip\n",win);return;}
	if (!pfh[win])	{DE_NOTI("pfh : not ready(%d) skip\n",win);return;}
	p = pfh[win]->vsc_priv;
	if (!p)	{DE_NOTI("vsc_priv : not ready(%d) skip\n",win);return;}

	switch(type)
	{
		case 0:
			p->event = V4L2_CID_EXT_VSC_SUBSCRIBE_MUTE_OFF;
			break;
		case 1:
			p->event = V4L2_CID_EXT_VSC_SUBSCRIBE_VIDEO_DELAY;
			p->ev_data[0] = 0;
			p->ev_data[1] = val;
			p->ev_data[2] = 0;
			break;
		case 2:
			p->event = V4L2_CID_EXT_VSC_SUBSCRIBE_BSP_ERROR;
			if(val > 6) val = 6;
			len = strlen(&err_str[val][0]);
			memset(p->ev_data, 0, 64);
			strncpy(p->ev_data, &err_str[val][0], len);
			p->ev_size = len;
			DE_NOTI("[len:%d] %s", len, p->ev_data);
			break;
		default:
			break;
	}
	if(p->process_poll)
	{
		p->process_poll(p);
	}

	return;
}

void post_event_actwin(int wid, int flag)
{
	struct vsc_priv *p;

	if (wid>2)		{DE_NOTI("wid : not support(%d) skip\n",wid);return;}
	if (!pfh[wid])	{DE_NOTI("pfh : not ready(%d) skip\n",wid);return;}

	p = pfh[wid]->vsc_priv;

	if (!p)	{DE_NOTI("vsc_priv : null(%d) skip\n",wid);return;}

	p->event = V4L2_CID_EXT_VSC_SUBSCRIBE_MUTE_OFF;

	if (flag == 1)		p->event = V4L2_CID_EXT_VSC_SUBSCRIBE_ACTIVE_WIN;
	else if (flag == 2)	p->event = V4L2_CID_EXT_VSC_CLEAR_SUBSCRIBE_MUTE_OFF;
	else if (flag == 3)	p->event = V4L2_CID_EXT_VSC_CLEAR_SUBSCRIBE_ACTIVE_WIN;

	if(p->process_poll)
	{
		p->process_poll(p);
		DE_NOTI("process_poll[%d] : %x(%s)\n",wid,p->event,ctrl_id_ext_to_str(p->event));
	}

	return;
}

/* see v4l2_ext_vsc_active_win_info, v4l2_video_rect */
static void v4l2_vsc_noti_act_win(unsigned int wid, kwrap_vp_active_video_window_t *window)
{
	int ret = 0;
	int vsc_priv_ready = 0;
	struct vsc_priv *p;

	if (wid>2)		{DE_NOTI("wid : not support(%d) skip\n",wid);return;}

	do {
		if (!pfh[wid])				{DE_NOTI("pfh  : not ready(%d)\n",wid);break;}
		if (!pfh[wid]->vsc_priv)	{DE_NOTI("priv : not ready(%d)\n",wid);break;}
		vsc_priv_ready = 1;
	} while(0);

	if (vsc_priv_ready == 1)
	{
		p = pfh[wid]->vsc_priv;
		p->event = V4L2_CID_EXT_VSC_SUBSCRIBE_ACTIVE_WIN;
		if(p->process_poll)
		{
			_g_act_info[wid].original.x = window->org.x;
			_g_act_info[wid].original.y = window->org.y;
			_g_act_info[wid].original.w = window->org.w;
			_g_act_info[wid].original.h = window->org.h;
			_g_act_info[wid].active.x = window->act.x;
			_g_act_info[wid].active.y = window->act.y;
			_g_act_info[wid].active.w = window->act.w;
			_g_act_info[wid].active.h = window->act.h;

			p->process_poll(p);

			DE_NOTI("wid:%d, org:%d,%d,%d,%d, act:%d,%d,%d,%d\n",wid,\
				window->org.x,window->org.y,window->org.w,window->org.h,\
				window->act.x,window->act.y,window->act.w,window->act.h);
		}
		else
		{
			DE_NOTI("p->process_poll is null\n");
		}
	}
	else if (0 == v4l2_vsc_bbd_check_subscribed(wid))
	{
		_g_act_info[wid].original.x = window->org.x;
		_g_act_info[wid].original.y = window->org.y;
		_g_act_info[wid].original.w = window->org.w;
		_g_act_info[wid].original.h = window->org.h;
		_g_act_info[wid].active.x = window->act.x;
		_g_act_info[wid].active.y = window->act.y;
		_g_act_info[wid].active.w = window->act.w;
		_g_act_info[wid].active.h = window->act.h;

		ret = v4l2_vsc_bbd_noti_poll(wid);

		DE_NOTI("ret:%d, wid:%d, org:%d,%d,%d,%d, act:%d,%d,%d,%d\n",ret,wid,\
			window->org.x,window->org.y,window->org.w,window->org.h,\
			window->act.x,window->act.y,window->act.w,window->act.h);
	}
	else
	{
		DE_NOTI("do nothing(%d)\n",wid);
	}

	return;
}

static int v4l2_vsc_reg_act_win_cb(int wid, int flag)
{
	int ret = 0;
	int vsc_priv_ready = 0;
	struct vsc_priv *p;

	if (wid>2)		{DE_NOTI("wid : not support(%d) skip\n",wid);return 0;}

	do {
		if (!pfh[wid])				{DE_NOTI("pfh  : not ready(%d)\n",wid);break;}
		if (!pfh[wid]->vsc_priv)	{DE_NOTI("priv : not ready(%d)\n",wid);break;}
		vsc_priv_ready = 1;
	} while(0);

	if (vsc_priv_ready == 1)
	{
		p = pfh[wid]->vsc_priv;
		p->event = V4L2_CID_EXT_VSC_SUBSCRIBE_ACTIVE_WIN;

		if (!flag) {
			if(p->process_poll)
			{
				p->process_poll(p);
				DE_NOTI("process_poll(%d)\n",wid);
			}
			ret = vp_kwrap_registeractivevideowindowcallback((unsigned int)wid, 0);
		}
		else {
			ret = vp_kwrap_registeractivevideowindowcallback((unsigned int)wid, v4l2_vsc_noti_act_win);
		}
	}
	else if (0 == v4l2_vsc_bbd_check_subscribed(wid))
	{
		if (!flag) {
			ret = v4l2_vsc_bbd_noti_poll(wid);
			ret = vp_kwrap_registeractivevideowindowcallback((unsigned int)wid, 0);
		}
		else {
			ret = vp_kwrap_registeractivevideowindowcallback((unsigned int)wid, v4l2_vsc_noti_act_win);
		}
	}
	else
	{
		DE_NOTI("do nothing(%d)\n",wid);
	}
	DE_NOTI("ret:%d,wid:%d,flag:%d\n",ret,wid,flag);
	return ret;
}

static void v4l2_vp_thread(void *data)
{
	struct vsc_dev *dev = data;
	static int count = 30;
	unsigned int i, mute1[4] = { 1,1,1,1 }, mute2[4] ={ 1,1,1,1 };

	vsc_v4l2_vp_init();

	while(1)
	{
		if(v4l2_vsc_init_stat != KWRAP_VP_INIT_SUSPEND)
		{
			vsc_v4l2_vp_thread();

			for(i=0;i<2;i++)
			{
				ipc_phys_hal_CheckMute(i, &mute1[i]);
				if(mute1[i] == 0 && mute1[i] != mute2[i])
				{
					DE_NOTI("@@@ scaler_local_mute____OFF win[%d]", i);
				}
				else if(mute1[i] > 0 && mute1[i] != mute2[i])
				{
					DE_NOTI("@@@ scaler_local_mute____ON win[%d] val[%d]\n",\
						i, mute1[i]);
				}
				mute2[i] = mute1[i];
			}
		}
		msleep(40);

		if(count-- == 0)
		{
			count = 30;
		}
	}
}

static void update_mute_off_event(struct vsc_priv *p, int win)
{
	if(p)
	{
		if(minor_num_to_win_id(p->vsc_vdev->num) != win) return;

		p->event = V4L2_CID_EXT_VSC_SUBSCRIBE_MUTE_OFF;
		if(p->process_poll)
		{
			p->process_poll(p);
		}
	}
}

static void update_video_delay_event(struct vsc_priv *p, int win, unsigned int delay)
{
	if(p)
	{
		p->event = V4L2_CID_EXT_VSC_SUBSCRIBE_VIDEO_DELAY;
		p->ev_data[0] = win;
		p->ev_data[1] = delay & 0xFF;
		p->ev_data[2] = (delay >> 8) & 0xFF;
		p->ev_size = 3;
		if(p->process_poll)
		{
			p->process_poll(p);
		}
	}
}

static void update_error_event(struct vsc_priv *p, int win, char *str)
{
	unsigned int len;
	if(!str) return;
	if(p)
	{
		p->event = V4L2_CID_EXT_VSC_SUBSCRIBE_BSP_ERROR;
		memset(p->ev_data, 0, 64);
		len = (unsigned int)strlen(str);
		if (len>64)	return;
		memcpy(p->ev_data, str, len);
		p->ev_size = len;
		if(p->process_poll)
		{
			p->process_poll(p);
		}
	}
}

int mute_thread_count = 0;
unsigned int g_priv_backup;
static void vsc_check_mute_thread(void *data)
{
	struct vsc_priv *p = data;
	int ret, i;
	unsigned int gmute1[4] = { 1,1,1,1 }, gmute2[4] ={ 1,1,1,1 };
	unsigned int priv;

	DE_NOTI(": enter - %d", ++mute_thread_count);
	if(mute_thread_count == 1)
		g_priv_backup = (unsigned int)p;

	while(!kthread_should_stop())
	{
		priv = (unsigned int)p;
		if(g_priv_backup != priv) {
			msleep_interruptible(40);
			continue;
		}
		ret = de_sync_wait(SYNC_WAIT_MUTEOFF);
		if(!ret) // no time-out
		{
			for(i=0;i<2;i++) {
				ipc_phys_hal_CheckMute(i, &gmute1[i]);
				if(gmute1[i] == 0) {
					update_mute_off_event(p, i);
					DE_NOTI("mute_OFF win[%d] p[%p]", i, p);
				}
			}
		}
		else {
			vsc_v4l2_report_csc_err(p);
			vsc_v4l2_report_fw_err(p);
			vsc_v4l2_report_ext_err(p);
		}
	}
	DE_NOTI(": leave - %d", --mute_thread_count);
	if(mute_thread_count==0) g_priv_backup = 0;
}

static void vsc_check_delay_thread(void *data)
{
	struct vsc_priv *p = data;
	int ret, i;
	unsigned int delay1[4] = { 1,1,1,1 }, delay2[4] ={ 1,1,1,1 };
	unsigned long remain;

	DE_NOTI(": enter");

	allow_signal(SIGUSR1);
	while(!kthread_should_stop())
	{
		unsigned int diff;
		LX_DE_FW_STATUS_REG_T fw_status;

		remain = msleep_interruptible(200);
		// check video pipeline delay
		if(ipc_phys_hal_CheckFwStatus(0, (void *)&fw_status)) {
			DE_NOTI("error");
		}
		delay1[0] = fw_status.reg_0.video_delay;
		delay1[0] = delay1[0]/100; // raw data : usec

		if(delay1[0] != delay2[0])
		{
			update_video_delay_event(p, 0, delay1[0]);
			//DE_NOTI("%p  %d", p, delay1[0]);
			if(delay1[0] > delay2[0])
				diff = delay1[0] - delay2[0];
			else
				diff = delay2[0] - delay1[0];
			//if(diff > 1000 && delay1[0] > 9)
			//	DE_NOTI("### video_pipeline_delay [%d ms] raw[%d]", delay1[0]/10, delay1[0]);
		}
		delay2[0] = delay1[0];
	}
	DE_NOTI(": leave - remain[%d]", remain);
}


static void update_win_post_event(struct vsc_priv *p, LX_DE_CB_INFO_T delay_info)
{
	p->event = V4L2_CID_EXT_VSC_SUBSCRIBE_APPLYING_DONE_WINDOW_REGION;
	p->ev_data[0] = delay_info.video_delay_info.win_id;
	p->ev_data[1] = (delay_info.video_delay_info.rect.x >> 0) & 0xFF;
	p->ev_data[2] = (delay_info.video_delay_info.rect.x >> 8) & 0xFF;
	p->ev_data[3] = (delay_info.video_delay_info.rect.y >> 0) & 0xFF;
	p->ev_data[4] = (delay_info.video_delay_info.rect.y >> 8) & 0xFF;
	p->ev_data[5] = (delay_info.video_delay_info.rect.w >> 0) & 0xFF;
	p->ev_data[6] = (delay_info.video_delay_info.rect.w >> 8) & 0xFF;
	p->ev_data[7] = (delay_info.video_delay_info.rect.h >> 0) & 0xFF;
	p->ev_data[8] = (delay_info.video_delay_info.rect.h >> 8) & 0xFF;
	p->ev_data[9]  = (delay_info.video_delay_info.delay >> 0) & 0xFF;
	p->ev_data[10] = (delay_info.video_delay_info.delay >> 8) & 0xFF;
	p->ev_size = 11;
	if(p->process_poll)
	{
		p->process_poll(p);
	}
}

static void vsc_update_win_thread(void *data)
{
	struct vsc_priv *p = data;
	int ret;
	LX_DE_CB_INFO_T delay_info;
	unsigned int win;

	unsigned int msec;
	unsigned int flag = 0;
	ktime_t 	   t;
	struct timespec ts;
	unsigned int diff, count=0, sum=0;

	DE_NOTI(": enter");

	while(!kthread_should_stop())
	{
		ret = de_sync_wait(SYNC_WAIT_DELAY);
		if(!ret) // no time-out
		{
			ret = resource_mgr_ioctl(DE_IOR_GET_VIDEO_DELAY_INT,(unsigned long)&delay_info,1);
			if(!ret)
			{
				win = delay_info.video_delay_info.win_id;
						update_win_post_event(p, delay_info);

				count++;
				t  = ktime_get_real();
				ts = ktime_to_timespec(t);
				msec = ts.tv_nsec/1000000;
				if(msec >= t_vsc_msec_prv){
					diff = msec - t_vsc_msec_prv;
				}
				else{
					diff = msec + (1000 - t_vsc_msec_prv);
				}
				sum += diff;
				if( t_vsc_rect_prv.x != delay_info.video_delay_info.rect.x || \
					t_vsc_rect_prv.y != delay_info.video_delay_info.rect.y || \
					t_vsc_rect_prv.w != delay_info.video_delay_info.rect.w || \
					t_vsc_rect_prv.h != delay_info.video_delay_info.rect.h) {
					flag = 1;
				}
				DE_NOTI("w[%d] delay[%d/%d/avg %d] %d/%d/%d/%d:%d/%d/%d/%d(%s)", \
					win, delay_info.video_delay_info.delay,diff, sum/count,\
					t_vsc_rect_prv.x, t_vsc_rect_prv.y, t_vsc_rect_prv.w, t_vsc_rect_prv.h, \
					delay_info.video_delay_info.rect.x, delay_info.video_delay_info.rect.y, \
					delay_info.video_delay_info.rect.w, delay_info.video_delay_info.rect.h, \
					flag?"different":"same");
			}
		}
	}
	DE_NOTI(": leave");
}

static int vsc_v4l2_report_csc_err(struct vsc_priv *p)
{
	int ret = 0;
	char str[64];

	do {
		ret = vsc_check_csc_err(str);
		if (!ret)	break;//no err or skip
				update_error_event(p,0,str);
	} while(0);

	return 0;
}

static int vsc_v4l2_report_fw_err(struct vsc_priv *p)
{
	int ret = 0;
	char str[64];

	do {
		str[0] = 0;
		ret = vsc_check_fw_err(str);
		if (!ret)	break;//no err or skip
				update_error_event(p,0,str);
				DE_NOTI("str: %s", str);
	} while(0);

	return 0;
}

static int vsc_v4l2_report_ext_err(struct vsc_priv *p)
{
	int ret = 0;
	char str[64];

	do {
		str[0] = 0;
		ret = vsc_check_cvi_err(str);
		if (!ret)	break;//no err or skip
				update_error_event(p,0,str);
				DE_NOTI("str: %s", str);
	} while(0);

	return 0;
}

