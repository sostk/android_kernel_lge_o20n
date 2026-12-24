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
 *  @date		2018-09-21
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
#include <media/videobuf2-vmalloc.h>
#include "os_util.h"
#include "base_device.h"
#include "v4l2_lg_dev_configs.h"
#include "v4l2_vt.h"
#include "v4l2_vsc_event.h"
#include "vb2_gen_memop.h"
#include "de_def.h"
#include "de_kapi.h"
#include "de_io.h"
#include "de_sync.h"
#include "hal/ipc_phys_hal.h"

#undef INCLUDE_KDRV_BE  // if you want half-rate capture with 120Hz pannel, change undef->define
#ifdef INCLUDE_KDRV_BE
#include "ovi_hal.h"
#endif

// for test using hal
#define V4L2_CID_EXT_CAPTURE_BUFFER_PROPERTY_TEST (V4L2_CID_USER_EXT_CAPTURE_BASE + 10)
struct capture_buffer_property {
	unsigned int	stride;
	unsigned int	width;
	unsigned int	height;
	unsigned int	phys_y[5];
	unsigned int	phys_c[5];
};

// test

extern const struct vb2_mem_ops vb2_gen_memops;

// =====================================================================
typedef struct
{
	// Write Only
	LX_DE_WIN_ID_T              win_id;     ///< De window index  [rw]
	UINT32                      address;    ///< physical header address [rw]
	BOOLEAN                     enable;     ///< enable control [rw]
	UINT32						numBuffer;
	UINT32                      rate;       ///< frame rate [rw]
	UINT32						frz;        ///< flag of freeze(1) / release(0) [rw]
	UINT32						frc_mode;	///< 0 : auto, 1 : forced off
	LX_DE_LOCATION_T			location;   ///< capture location source(0)/display(0) [ro]
	LX_DE_RECT_T				crop_size;	///< source crop size information [wo]
	LX_DE_RECT_T				w_out_size; ///< window size information [wo]

	// Read Only
	LX_DE_RECT_T                srcSize;    ///< source size information [rw]
	LX_DE_RECT_T                winSize;    ///< active window size information [rw]
	LX_DE_RECT_T                outSize;    ///< out window size information [rw]
	LX_DE_RECT_T                panelSize;    ///< panel size information [rw]
	UINT32                      mirror;     ///< mirror info.
	UINT32                      scan;       ///< scan info.	[ro]
	UINT32				        isSecure;   ///< secure(1) / non-secure(0)
	UINT32                      mute;       ///< mute status [ro]

	// Read Only
	UINT32                      stride;     ///< stride size [ro]
	LX_DE_SCALER_CSAMPLE_T      sampling;   ///< data format [ro]
	UINT32                      y_frame[MAX_VTG_BUFFER]; ///< y frame data start address [ro]
	UINT32                      c_frame[MAX_VTG_BUFFER]; ///< cbcr frame data start address [ro]
	UINT32                      r_idx;      ///< read frame index [ro]

	UINT32				        reserved;
} VTG_INFO_T;

typedef struct
{
	LX_DE_WIN_ID_T              win_id;     ///< De window index  [rw]
	UINT32                      address;    ///< physical header address [rw]
	BOOLEAN                     enable;     ///< enable control [rw]
} VTG_CMD_T;

typedef struct
{
	VTG_INFO_T	arm_to_mcu;
	VTG_INFO_T	mcu_to_arm;
} VTGSHARED_MEM_T;
// =====================================================================
typedef struct
{
		UINT32		address;
		BOOLEAN 	enable;
		UINT32		mute;
		UINT32		r_idx;
		UINT32		rate;
		LX_DE_FRAMEINFO_T	in_info[5];
		LX_DE_FRAMEINFO_T	out_info[3];
		LX_DE_FRAMEBUFFER_T in_buf[5];
		LX_DE_FRAMEBUFFER_T out_buf[3];
		UINT32		pqe_meta_idx; //
		UINT32		frz;
		UINT32		frz_idx;
		UINT32		reserved;
} VTV_INFO_T;
// =====================================================================

struct vt_dev {
	struct v4l2_device 	v4l2_vt_dev;
	struct video_device	v4l2_vt_video_dev;

	struct mutex        v4l2_vt_video_device_lock;
	struct list_head	vb_vt_cap_list;
	struct vb2_queue    vb_vt_cap_q;
	spinlock_t			slock;
	struct task_struct *vt_cap_thread;
	BOOLEAN             _IsCapThreadRunning;
};

struct file_vb2_q {
    struct file      *file;
    struct vb2_queue queue;
    struct mutex     gps_vb2_queue_lock;
};

struct vt_cap_buffer {
	/* common v4l buffer stuff -- must be first */
	struct vb2_v4l2_buffer vb;
	struct list_head list;
};

struct vt_fh {
	struct v4l2_fh fh;
// need to add some private data
	struct vt_priv *vt_priv;
	struct vt_priv *vt_priv_own;
};

struct vtg_cap_info {
	void *a2m;
	void *m2a;
	UINT32 r_idx;
	unsigned int shared_mem;
	struct v4l2_ext_capture_video_win_info win_info;
	struct v4l2_ext_capture_plane_info plane_info;
	struct v4l2_ext_capture_plane_prop plane_prop;
	struct v4l2_ext_capture_freeze_mode freeze;
	struct v4l2_ext_video_rect w_out;
	unsigned int y_frame[MAX_VTG_BUFFER];
	unsigned int c_frame[MAX_VTG_BUFFER];
	unsigned int rate;
	unsigned int svp;
	unsigned int ext8k;
#ifdef INCLUDE_KDRV_BE
	unsigned int need_half_rate;
#endif
};

struct vtv_cap_info {
	void *a2m;
	void *m2a;
	unsigned int shared_mem;
	unsigned int input_width;
	unsigned int input_height;
	unsigned int output_width;
	unsigned int output_height;
	unsigned int input_buf_count;

	UINT32		mute;
	UINT32		r_idx;
	UINT16		frz;
	UINT16		frz_idx;
	LX_DE_FRAMEINFO_T   in_info;
	LX_DE_FRAMEINFO_T   out_info;
	LX_DE_FRAMEBUFFER_T in_buf[5];
	LX_DE_FRAMEBUFFER_T out_buf[3];
};

struct vt_priv
{
	struct list_head list;

	/* vt  */
	int vt_poll;
	wait_queue_head_t vt_poll_wq;
	void (*process_poll)(struct vt_priv *v);
	struct work_struct vt_noti_work;
	struct video_device *vt_vdev;
	unsigned int event;
	/*Base address of VTM capture buffer */
	unsigned int phyAddress;
	int vt_target; // 0:none , 1:vtg, 2:vtv
	struct vtg_cap_info vtg_info;
	struct vtv_cap_info vtv_info;
};

int kthread_exit = FALSE;
static int test_cmd = 0;
int g_vt_device_opened = 0;
int g_frz_wait = 1, g_idx_offset = 0;
int g_prev_loc = 1;
int g_log_level = 2;
struct mutex     vt_mutex_lock;

struct vt_priv *new_vt_priv(void);
static void vt_capture_notification(struct vt_dev *dev, int index);

static void vt_capture_thread(void* data);
static int vt_get_capability_info(unsigned int win_id, \
	struct v4l2_ext_capture_capability_info *param);
static int vt_get_plane_info(unsigned int win_id, \
	struct v4l2_ext_capture_plane_info *param);
static int vt_get_win_info(unsigned int win_id, \
	struct v4l2_ext_capture_video_win_info *param);
static int vt_get_plane_prop(unsigned int win_id, \
	struct v4l2_ext_capture_plane_prop *param);
static int vt_get_freeze_mode(unsigned int win_id, \
	struct v4l2_ext_capture_freeze_mode *param);
static int vt_set_plane_property(unsigned int win_id, \
	struct v4l2_ext_capture_plane_prop *param);
static int vt_set_freeze(unsigned int win_id, \
	struct v4l2_ext_capture_freeze_mode *param);
static int vt_get_buffer_phys_info(unsigned int win_id, \
	struct capture_buffer_property *param);
static int vt_get_buffer_address(int in_out, int idx,\
	unsigned int *y, unsigned int *c);
static int vt_set_divide_rate(BOOLEAN flag, unsigned int win_id, \
	unsigned int *param);
static int vt_get_output_rate(BOOLEAN flag, unsigned int win_id, \
	unsigned int *param);
static int vt_set_out_buffer_index(BOOLEAN flag, unsigned int *param);
static int vt_set_win_info(unsigned int win_id, \
	struct v4l2_ext_capture_video_win_info *param);

static int vt_get_ridx(unsigned int *p);
static int _get_vtg_info(void);
static int _set_vtg_info(void);
static int _set_vtg_run(unsigned int c, unsigned int shared_mem_addr);
static int _get_vtv_info(void);
static int _set_vtv_info(void);
static int _set_vtv_run(unsigned int c, unsigned int shared_mem_addr);

struct vt_priv *fh_vt_priv;


static inline struct vt_cap_buffer *to_vt_cap_buffer(struct vb2_buffer *vb2)
{
	struct vb2_v4l2_buffer *vbuf = to_vb2_v4l2_buffer(vb2);
	return container_of(vbuf, struct vt_cap_buffer, vb);
}

static char *ctrl_id_ext_to_str(int id)
{
    switch (id)
	{
		case V4L2_CID_EXT_CAPTURE_CAPABILITY_INFO :
			return "V4L2_CID_EXT_CAPTURE_CAPABILITY_INFO";
		case V4L2_CID_EXT_CAPTURE_PLANE_INFO:
			return "V4L2_CID_EXT_CAPTURE_PLANE_INFO";
		case V4L2_CID_EXT_CAPTURE_VIDEO_WIN_INFO:
			return "V4L2_CID_EXT_CAPTURE_VIDEO_WIN_INFO";
		case V4L2_CID_EXT_CAPTURE_PLANE_PROP :
			return "V4L2_CID_EXT_CAPTURE_PLANE_PROP";
		case V4L2_CID_EXT_CAPTURE_FREEZE_MODE :
			return "V4L2_CID_EXT_CAPTURE_FREEZE_MODE";
		case V4L2_CID_EXT_CAPTURE_DONE_USER_PROCESSING:
			return "V4L2_CID_EXT_CAPTURE_DONE_USER_PROCESSING";
		case V4L2_CID_EXT_CAPTURE_SUBSCRIBE_FRAME_READY:
			return "V4L2_CID_EXT_CAPTURE_SUBSCRIBE_FRAME_READY";
		case V4L2_CID_EXT_CAPTURE_BUFFER_PROPERTY_TEST:
			return "V4L2_CID_EXT_CAPTURE_BUFFER_PROPERTY_TEST(HAL TEST)";
		case V4L2_CID_EXT_CAPTURE_PHYSICAL_MEMORY_INFO:
			return "V4L2_CID_EXT_CAPTURE_PHYSICAL_MEMORY_INFO";
		case V4L2_CID_EXT_CAPTURE_DIVIDE_FRAMERATE:
			return "V4L2_CID_EXT_CAPTURE_DIVIDE_FRAMERATE";
		case V4L2_CID_EXT_CAPTURE_OUTPUT_FRAMERATE:
			return "V4L2_CID_EXT_CAPTURE_OUTPUT_FRAMERATE";
		default:
			return "Ext. CID Unkown";
	}
}

static inline bool is_queue_busy(struct video_device *vdev, struct file *file)
{
    return vdev->queue->owner && vdev->queue->owner != file->private_data;
}

static int v4l2_vt_vidioc_reqbufs(struct file *file, void *priv,
			  struct v4l2_requestbuffers *p)
{
	struct video_device *vdev = video_devdata(file);
	LX_DE_VTM_FRAME_INFO_T param;
	struct vt_priv *prv_data = NULL;
	int bufCnt = 0, planeCnt=0, tmpPlanCnt=0, i =0, j =0;
	struct vb2_gen_buf *buf;
	struct vb2_plane *plane = NULL;
	VTG_INFO_T *p_m2a = NULL;
	VTG_INFO_T *p_a2m = NULL;
	void *vAddr = NULL;
	unsigned int y_frame=0, c_frame=0;
	int res;

	prv_data = ((struct vt_fh *)(file->private_data))->vt_priv;

	p_m2a = (VTG_INFO_T *)prv_data->vtg_info.m2a;
	p_a2m = (VTG_INFO_T *)prv_data->vtg_info.a2m;

	if(!p_m2a || !p_a2m)
	{
		DE_ERROR("Failed physical address from firmware\n");
		goto ALLOC_FAIL;
	}

	if (is_queue_busy(vdev, file)){
		DE_NOTI("-EBUSY");
		return -EBUSY;
	}

	/* call default function of vb2 ioctl */
	res = vb2_ioctl_reqbufs(file,priv,p);

	if (res)
	{
		DE_NOTI("res[%d] p->count[%d]", res, p->count);
		return res;
	}
	if(p->count == 0){
		return 0;
	}

	if(prv_data != NULL){
		prv_data->phyAddress = p_a2m->address;
	}
	else {
		DE_NOTI("[%s]Failed to get private data\n",__func__);
	}

	/*Harish: Assign real memory here now [As of now hardcode to Win0] */
	if(p->memory == VB2_MEMORY_MMAP){
		if(prv_data && (prv_data->phyAddress != 0)){
			/*Map the address to access the real address */
			vAddr = vmap_phys(prv_data->phyAddress, sizeof(LX_DE_VTM_FRAME_INFO_T));
			if(vAddr == NULL){
				DE_ERROR("Failed Virtual Address mapping\n");
				goto ALLOC_FAIL;
			}
			else
				DE_NOTI("PHY [0x%x] VIRT [%p] Total Buffers [%d/%d] stride[%d]\n",\
				prv_data->phyAddress,vAddr,\
				prv_data->vtg_info.plane_prop.buf_count,vdev->queue->num_buffers,\
				p_m2a->stride);

			/*Harish: TODO: Dynamic handling of different semiplaner/planer format */
			while(bufCnt < vdev->queue->num_buffers){
				planeCnt = 0;

				if(fh_vt_priv->vt_target<2) {
					y_frame = prv_data->vtg_info.y_frame[bufCnt];
					c_frame = prv_data->vtg_info.c_frame[bufCnt];
					if(y_frame == 0xffffffff || c_frame == 0xffffffff)
					{
						y_frame = prv_data->phyAddress; // not used buffer
						c_frame = prv_data->phyAddress;
					}
				}
				else {
					y_frame = prv_data->vtv_info.in_buf[bufCnt].y_frame;
					c_frame = prv_data->vtv_info.in_buf[bufCnt].c_frame;
				}

				while(planeCnt < vdev->queue->bufs[bufCnt]->num_planes){
					plane = (struct vb2_plane *)&(vdev->queue->bufs[bufCnt]->planes[planeCnt]);
					buf = (struct vb2_gen_buf *)plane->mem_priv;
					buf->vaddr = NULL;

					if(!plane->length) {
						if(vAddr) vunmap(vAddr);
						DE_ERROR("plane->length(stride from fw) = 0");
						return -EFAULT;
					}

					if(planeCnt == 0){
						buf->vaddr = vmap_phys(y_frame,plane->length);
						if(g_log_level < 1) DE_NOTI("Mapping Buf [%d] plane [%d] PHY Address [0x%x] VIRT Address [%p]\n",bufCnt,planeCnt,y_frame,buf->vaddr);
					}
					else {
						buf->vaddr = vmap_phys(c_frame,plane->length);
						if(g_log_level < 1) DE_NOTI("Mapping Buf [%d] plane [%d] PHY Address [0x%x] VIRT Address [%p]\n",bufCnt,planeCnt,c_frame,buf->vaddr);
					}

					if(buf->vaddr == NULL)
						goto ALLOC_FAIL;
					else
						plane->m.offset = buf->vaddr;
					planeCnt++;
				}
				bufCnt++;
			}

			vunmap(vAddr);
		}
		else {
			res = -ENOMEM;
			goto ALLOC_FAIL;
		}
	}
	return res;

ALLOC_FAIL:
	bufCnt = 0 ;
	planeCnt = 0;

	if(vAddr) vunmap(vAddr);

	while(bufCnt < p->count){
		while(planeCnt < vdev->queue->bufs[bufCnt]->num_planes){
			buf = (struct vb2_gen_buf *)vdev->queue->bufs[bufCnt]->planes[planeCnt].mem_priv;
			if(buf->vaddr) {
				vunmap(buf->vaddr);
				buf->vaddr = NULL;
			}
			kfree(buf);
			planeCnt++;
		}
		bufCnt++;
	}

	vdev->queue->num_buffers = 0;
	p->count = 0;
	return -ENOMEM;
}

static int vt_notification(struct vt_priv *p)
{
	struct v4l2_event evt;
	int info = 0x11223344;

	memset(&evt, 0, sizeof(evt));
	evt.type = V4L2_EVENT_CTRL;
	evt.id	 = p->event;
	memcpy(evt.u.data, &info, sizeof(info));
	v4l2_event_queue(p->vt_vdev, &evt);

	DE_NOTI("Post  %x - evt.type[0x%x] evt.id[0x%x]", \
		info, evt.type, evt.id);

	return 0;
}

static void vt_noti_ws(struct work_struct *work)
{
	struct vt_priv *p;
	p = container_of(work, struct vt_priv, vt_noti_work);
	vt_notification(p);
}

static void process_poll(struct vt_priv *p)
{
	queue_work(system_wq, &p->vt_noti_work);
}

struct vt_priv *new_vt_priv(void)
{
	struct vt_priv *p;

	p = kcalloc(1, sizeof(struct vt_priv), GFP_KERNEL);
	if(!p)
	{
		DE_ERROR("alloc error for vt priv.");
		return NULL;
	}
	INIT_LIST_HEAD(&p->list);
	init_waitqueue_head(&p->vt_poll_wq);

	return p;
}

static int init_vt_dev(struct vt_priv *p)
{
	int ret = 0;
	unsigned int shared_mem_addr;

	// get shared memory from DE_IO
	// and vmap_phys
	shared_mem_addr = 1; // get shared mem address of vtg
	ret = DE_IO_GetSharedMem((unsigned long)&shared_mem_addr);
	if(g_log_level < 1) DE_NOTI("vtg shared_mem_addr : 0x%08x", shared_mem_addr);
	p->vtg_info.a2m = (void*)vmap_phys(shared_mem_addr, sizeof(VTG_INFO_T)*2);
	p->vtg_info.m2a = p->vtg_info.a2m + sizeof(VTG_INFO_T);
	p->vtg_info.shared_mem = shared_mem_addr;
	memset(p->vtg_info.a2m, 0, sizeof(VTG_INFO_T));
	memset(p->vtg_info.m2a, 0, sizeof(VTG_INFO_T));

	_set_vtg_run(1, shared_mem_addr); // enable vtg capture

	shared_mem_addr = 3; // get shared mem address of vtv
	ret = DE_IO_GetSharedMem((unsigned long)&shared_mem_addr);
	if(g_log_level < 1) DE_NOTI("vtv shared_mem_addr : 0x%08x", shared_mem_addr);
	p->vtv_info.a2m = (void*)vmap_phys(shared_mem_addr, sizeof(VTV_INFO_T)*2);
	p->vtv_info.m2a = p->vtv_info.a2m + sizeof(VTV_INFO_T);
	p->vtv_info.shared_mem = shared_mem_addr;
	memset(p->vtv_info.a2m, 0, sizeof(VTV_INFO_T));
	memset(p->vtv_info.m2a, 0, sizeof(VTV_INFO_T));

	return 0;
}

static int uninit_vt_dev(struct vt_priv *p)
{
	int ret = 0;

	// vunmap_phys
	if(p->vtg_info.a2m){
		vunmap_phys(p->vtg_info.a2m);
		p->vtg_info.a2m = NULL;
	}
	if(p->vtv_info.a2m){
		vunmap_phys(p->vtv_info.a2m);
		p->vtv_info.a2m = NULL;
	}

	return 0;
}

static int v4l2_vt_fh_open(struct file *filp)
{
	int ret = 0;
	struct video_device *vdev = video_devdata(filp);
	struct vt_priv *p;
	struct vt_fh *fh;
#ifdef INCLUDE_KDRV_BE
	LX_OVI_HW_DISPLAY_INFO_T ovi_opt;
#endif
	kwrap_vp_timing_info_t ti;

	//DE_NOTI("vt: open...\n");
	mutex_lock(&vt_mutex_lock);

	if(g_vt_device_opened) { // request from HE lab. : QEVENTTWEN-21098
		DE_ERROR("open_count[%d] return -EBUSY", g_vt_device_opened);
		mutex_unlock(&vt_mutex_lock);
		return -EBUSY;
	}

	fh = kzalloc(sizeof(struct vt_fh), GFP_KERNEL);
	if (!fh) {
		DE_ERROR("vt: allocation of file handle failed \n");
		ret = -ENOMEM;
		mutex_unlock(&vt_mutex_lock);
		return ret;
	}

	p = new_vt_priv();
	if(!p) {
		DE_ERROR("alloc of vt priv failed");
		ret = -ENOMEM;
		goto fail_fh;
	}

	INIT_WORK(&p->vt_noti_work, vt_noti_ws);
	p->process_poll = process_poll;
	p->vt_vdev = vdev;
	fh->vt_priv = p;
	fh->vt_priv_own = p;

	filp->private_data = fh;
	v4l2_fh_init(&fh->fh,vdev);
	v4l2_fh_add(&fh->fh);

	/* vt initialize */
	if(!g_vt_device_opened) {
		fh_vt_priv = fh->vt_priv;
#if 1
		vsc_get_timinginfo(0,&ti);
		p->vtg_info.svp = ti.svp;
		if(ti.svp) {
			ret = -EACCES;
			vsc_set_fbpos(FB_OSD_ONLY);
			DE_NOTI("svp!!!");
			goto fail_fh;
		}
		ret = init_vt_dev(p);
#else
		ret = init_vt_dev(p);

		_get_vtg_info();
		if(p->vtg_info.svp) {
			ret = -EACCES;
			vsc_set_fbpos(FB_WITH_OSD);
			DE_NOTI("svp!!!");
			goto fail_fh;
		}
#endif
	}
	else {
		fh->vt_priv = fh_vt_priv;
	}
#ifdef INCLUDE_KDRV_BE
	ret = OVI_HAL_GetHWDisplayOption(&ovi_opt);
	if ((ovi_opt.panelFramerate == LX_OVI_PANEL_FRAMERATE_60HZ)
		|| (ovi_opt.panelFramerate == LX_OVI_PANEL_FRAMERATE_60HZ_FIXED))
		p->vtg_info.need_half_rate = 0;
	else
		p->vtg_info.need_half_rate = 1;
#endif
	p->vt_target = 0; // init
	//p->vtg_info.svp = 0;
	p->vtg_info.ext8k = 0;
	g_vt_device_opened++;

	DE_NOTI("index = %d, minor = %d, svp[%d], open_count[%d] - 20230628",\
		fh->fh.vdev->index, fh->fh.vdev->minor, p->vtg_info.svp, g_vt_device_opened);

	mutex_unlock(&vt_mutex_lock);

	return ret;

fail_fh:
	if(fh) {
		v4l2_fh_del(&fh->fh);
		v4l2_fh_exit(&fh->fh);
		kfree(p);
		kfree(fh);
	}
	mutex_unlock(&vt_mutex_lock);
	return ret;
}

static int v4l2_vt_fh_release(struct file *file)
{
	int ret = 0;
	struct video_device *vdev = video_devdata(file);
	struct vt_fh *fh = file->private_data;
	struct vt_priv *pvt = ((struct vt_fh *)(file->private_data))->vt_priv;
	struct mutex *lock = vdev->queue->lock ? vdev->queue->lock : vdev->lock;

	mutex_lock(&vt_mutex_lock);
	if(g_vt_device_opened < 2) {
		if(!pvt->vtg_info.svp)_set_vtg_run(0, 0); //disable capture
		if(pvt->vt_target==2)
			_set_vtv_run(2, 0);//disable vtv
		pvt->vt_target = 0;

		ret = uninit_vt_dev(pvt);
	}

	if (vdev->queue){
		if (lock)
			mutex_lock(lock);
		if (file->private_data == vdev->queue->owner) {
			vb2_queue_release(vdev->queue);
			vdev->queue->owner = NULL;
		}

		if (lock)
			mutex_unlock(lock);
	}

	v4l2_fh_del(&fh->fh);
	v4l2_fh_exit(&fh->fh);

	pvt = ((struct vt_fh *)(file->private_data))->vt_priv_own;
	if(pvt){
		kfree(pvt);
		fh->vt_priv_own = NULL;

		kfree(fh);
		file->private_data = NULL;
	}
	g_vt_device_opened--;
	if(g_vt_device_opened < 0) g_vt_device_opened = 0;
	DE_NOTI("vt: close, open_count[%d]\n", g_vt_device_opened);
	mutex_unlock(&vt_mutex_lock);

	return ret;
}

static int v4l2_vt_probe(struct platform_device *pdev)
{
	int ret;
	DE_NOTI("vt  %s\n", __func__);
	return ret;
}

static int v4l2_vt_remove(struct platform_device *pdev)
{
	DE_NOTI("vt  %s\n", __func__);
	return 0;
}

static int v4l2_vt_resume(struct device *dev)
{
	DE_NOTI("%s\n", __func__);
	return 0;
}

static int v4l2_vt_suspend(struct device *dev)
{
	DE_NOTI("%s\n", __func__);
	return 0;
}

static unsigned int v4l2_vt_poll(struct file *file, poll_table *wait)
{
	struct video_device *vdev = video_devdata(file);
	struct vb2_queue   *q  = vdev->queue;
	struct mutex *lock = q->lock ? q->lock : vdev->lock;
	unsigned res;
    void *fileio;

  /*
    * If this helper doesn't know how to lock, then you shouldn't be using
    * it but you should write your own.
    */
    WARN_ON(!lock);

    if (lock && mutex_lock_interruptible(lock))
        return POLLERR;

    fileio = q->fileio;

    res = vb2_poll(q , file, wait);

    /* If fileio was started, then we have a new queue owner. */
    if (!fileio && q->fileio)
        q->owner = file->private_data;
    if (lock)
        mutex_unlock(lock);
    return res;
}

static int vt_set_ext_ctrl(struct v4l2_ext_control *ctrl)
{
	int ret = 0;

	switch (ctrl->id) {
	case V4L2_CID_EXT_CAPTURE_PLANE_PROP:
		{
			struct v4l2_ext_capture_plane_prop param;
			if(copy_from_user(&param,\
				(void __user *)ctrl->string,\
				sizeof(struct v4l2_ext_capture_plane_prop)))
			{
				DE_ERROR("copy from user error ");
			}
			if(vt_set_plane_property(0, &param))
			{
				DE_ERROR("vt_set_plane_property error ");
			}
		}
		break;
	case V4L2_CID_EXT_CAPTURE_FREEZE_MODE :
		{
			struct v4l2_ext_capture_freeze_mode param;
			if(copy_from_user(&param,\
				(void __user *)ctrl->string,\
				sizeof(struct v4l2_ext_capture_freeze_mode)))
			{
				DE_ERROR("copy from user error ");
			}
			ret = vt_set_freeze(0, &param);
		}
		break;
	case V4L2_CID_EXT_CAPTURE_VIDEO_WIN_INFO:
		{
			struct v4l2_ext_capture_video_win_info param;
			if(copy_from_user(&param,\
				(void __user *)ctrl->string,\
				sizeof(struct v4l2_ext_capture_video_win_info)))
			{
				DE_ERROR("copy from user error ");
			}
			ret = vt_set_win_info(0, &param);
		}
		break;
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

static int vt_get_ext_ctrl(struct v4l2_ext_control *ctrl)
{
	int ret = 0;

	switch (ctrl->id) {
	case V4L2_CID_EXT_CAPTURE_CAPABILITY_INFO:
		{
			struct v4l2_ext_capture_capability_info param;
			memset(&param, 0, sizeof(struct v4l2_ext_capture_capability_info));

			ret = vt_get_capability_info(0, &param);
			if(copy_to_user((void __user *)ctrl->string, \
				(void *)&param, sizeof(struct v4l2_ext_capture_capability_info)))
			{
				DE_ERROR("copy_to_user error");
			}
		}break;
	case V4L2_CID_EXT_CAPTURE_PLANE_INFO:
		{
			struct v4l2_ext_capture_plane_info param;
			memset(&param, 0, sizeof(struct v4l2_ext_capture_plane_info));

			ret = vt_get_plane_info(0, &param);
			if(copy_to_user((void __user *)ctrl->string, \
				(void *)&param, sizeof(struct v4l2_ext_capture_plane_info)))
			{
				DE_ERROR("copy_to_user error");
			}
		}break;
	case V4L2_CID_EXT_CAPTURE_VIDEO_WIN_INFO:
		{
			struct v4l2_ext_capture_video_win_info param;
			memset(&param, 0, sizeof(struct v4l2_ext_capture_video_win_info));

			ret = vt_get_win_info(0, &param);
			if(copy_to_user((void __user *)ctrl->string, \
				(void *)&param, sizeof(struct v4l2_ext_capture_video_win_info)))
			{
				DE_ERROR("copy_to_user error");
			}
		}break;
	case V4L2_CID_EXT_CAPTURE_PLANE_PROP:
		{
			struct v4l2_ext_capture_plane_prop param;
			memset(&param, 0, sizeof(struct v4l2_ext_capture_plane_prop));

			ret = vt_get_plane_prop(0, &param);
			if(copy_to_user((void __user *)ctrl->string, \
				(void *)&param, sizeof(struct v4l2_ext_capture_plane_prop)))
			{
				DE_ERROR("copy_to_user error");
			}
		}
		break;
	case V4L2_CID_EXT_CAPTURE_FREEZE_MODE :
		{
			struct v4l2_ext_capture_freeze_mode param;
			memset(&param, 0, sizeof(struct v4l2_ext_capture_freeze_mode));

			ret = vt_get_freeze_mode(0, &param);
			if(copy_to_user((void __user *)ctrl->string, \
				(void *)&param, sizeof(struct v4l2_ext_capture_freeze_mode)))
			{
				DE_ERROR("copy_to_user error");
			}
		}
		break;
	case V4L2_CID_EXT_CAPTURE_BUFFER_PROPERTY_TEST :
		{
			struct capture_buffer_property param;

			ret = vt_get_buffer_phys_info(0, &param);
			if(copy_to_user((void __user *)ctrl->string, \
				(void *)&param, sizeof(struct capture_buffer_property)))
			{
				DE_ERROR("copy_to_user error");
			}
		}
		break;
	case V4L2_CID_EXT_CAPTURE_PHYSICAL_MEMORY_INFO :
		{
			struct v4l2_ext_capture_physical_memory_info param;
			int bufIdx, location;
			unsigned int y, c;

			ret = copy_from_user(&param,(void __user *)ctrl->string,\
				sizeof(struct v4l2_ext_capture_physical_memory_info));
			if(ret) DE_ERROR("copy from user error %d", ret);

			param.y = (unsigned char *)(uintptr_t)param.compat_y_data;
			param.c = (unsigned char *)(uintptr_t)param.compat_c_data;

			ret = copy_to_user((void __user *)ctrl->string,&param,\
				sizeof(struct v4l2_ext_capture_physical_memory_info));
			if(ret) DE_ERROR("copy_to_user error %d", ret);

			bufIdx = param.buf_index;
			location = param.buf_location;
			if(bufIdx >= MAX_VTG_BUFFER)
			{
				DE_ERROR("invalid index[%d]", bufIdx);
				return -EINVAL;
			}

			ret = vt_get_buffer_address(location, bufIdx, &y, &c);

			ret  = copy_to_user((void __user *)param.y, \
				(void *)&y, sizeof(unsigned int));
			if(ret) DE_ERROR("copy to user error %d", ret);
			ret = copy_to_user((void __user *)param.c, \
				(void *)&c, sizeof(unsigned int));
			if(ret) DE_ERROR("copy to user error %d", ret);
		}
		break;
	default:
		return -EINVAL;
	}
	return 0;
}

static int v4l2_vt_vidioc_expbuf(struct file *file, void *priv, struct v4l2_exportbuffer *p)
{
	struct video_device *vdev = video_devdata(file);
	struct vt_dev *dev  = video_drvdata(file);

	DE_NOTI("%s: ",__func__);

	return vb2_expbuf(vdev->queue, p);
}

static int v4l2_vt_vidioc_dqbuf(struct file *file, void *priv, struct v4l2_buffer *p)
{
	int ret = 0;
	struct video_device *vdev = video_devdata(file);
	struct vt_priv *prv_data = NULL;

	prv_data = ((struct vt_fh *)(file->private_data))->vt_priv;

	if(prv_data->vtg_info.svp)
	{
		p->index = 0xFF;
		p->flags = V4L2_BUF_FLAG_ERROR;
		return -EACCES;
	}
	if(prv_data->vtg_info.ext8k==1)
	{
		prv_data->vtg_info.ext8k = 0; // reset ext8k flag
		p->index = 0xFF;
		p->flags = V4L2_BUF_FLAG_ERROR;
		DE_WARN("ext8k mode, return -EAGAIN");
		return -EAGAIN;
	}
	return vb2_dqbuf(vdev->queue, p, file->f_flags & O_NONBLOCK);
}

static int v4l2_vt_vidioc_querycap(struct file *file, void *__fh, struct v4l2_capability *cap)
{
//	struct vsc_fh *fh = __fh;

	cap->bus_info[0] = 0;
	cap->device_caps = V4L2_CAP_STREAMING | V4L2_CAP_VIDEO_CAPTURE_MPLANE;
	cap->capabilities = cap->device_caps | V4L2_CAP_DEVICE_CAPS;

	// refer to SCDCR-2433
	if(!LX_COMP_CHIP(lx_chip_rev(),LX_CHIP_O20)){
		strncpy(cap->driver, "o20", sizeof(cap->driver)-1);
	}
	else {
		strncpy(cap->driver, "m16p3", sizeof(cap->driver)-1);
	}

	strncpy(cap->card, "vt", sizeof(cap->card)-1);
	cap->version = LINUX_VERSION_CODE; // #define KERNEL_VERSION(a,b,c) (((a) << 16) + ((b) << 8) + (c))

	if(g_log_level < 2) DE_NOTI("Query cap !!!!! \n");

	return 0;
}

static int v4l2_vt_vidioc_s_ctrl(struct file *file, void *__fh,
				struct v4l2_control *ctrl)
{
	int ret;
	struct vsc_fh *fh = __fh;

	if(g_log_level < 2) DE_NOTI("vt : id 0x%x (%s), value %d\n", \
		ctrl->id, ctrl_id_ext_to_str(ctrl->id),ctrl->value);
	if(g_vt_device_opened != 1) return 0;

	switch (ctrl->id) {
	case V4L2_CID_EXT_CAPTURE_DIVIDE_FRAMERATE:
		{
			ret = vt_set_divide_rate(1, 0, &ctrl->value);
		}
		break;
	case V4L2_CID_EXT_CAPTURE_DONE_USER_PROCESSING : // update index of out buffer (vtv mode)
		{
			ret = vt_set_out_buffer_index(1, &ctrl->value);
		}
		break;
	default:
		ret = -EINVAL;
	}

	return ret;
}

static int v4l2_vt_vidioc_g_ctrl(struct file *file, void *__fh,
				struct v4l2_control *ctrl)
{
	int ret;
	struct vsc_fh *fh = __fh;

	//DE_NOTI("vt : id 0x%x (%s), value %d\n", \
	//	ctrl->id, ctrl_id_ext_to_str(ctrl->id),ctrl->value);

	switch (ctrl->id) {
	case V4L2_CID_EXT_CAPTURE_DIVIDE_FRAMERATE:
		{
			ret = vt_set_divide_rate(0, 0, &ctrl->value);
		}
		break;
	case V4L2_CID_EXT_CAPTURE_OUTPUT_FRAMERATE:
		{
			ret = vt_get_output_rate(0, 0, &ctrl->value);
		}
		break;
	case V4L2_CID_EXT_CAPTURE_DONE_USER_PROCESSING : // update index of out buffer (vtv mode)
		{
			ret = vt_set_out_buffer_index(0, &ctrl->value);
		}
		break;
	default:
		ret = -EINVAL;
	}

	return 0;
}

static int v4l2_vt_vidioc_s_ext_ctrls(struct file *file, void *__fh,
				struct v4l2_ext_controls *ctrls)
{
	//struct vt_fh *fh = __fh;
	int i, ret = 0;

	if (ctrls->ctrl_class == V4L2_CTRL_CLASS_USER) {
		for (i = 0; i < ctrls->count; i++) {
			struct v4l2_ext_control *ctrl = ctrls->controls + i;

			DE_NOTI("vt : id 0x%x (%s)\n", \
				ctrl->id, ctrl_id_ext_to_str(ctrl->id));

			if(g_vt_device_opened != 1) return 0;

			ret = vt_set_ext_ctrl(ctrl);
			if (ret) {
				ctrls->error_idx = i;
				break;
			}
		}
		return ret;
	}
	return ret;

}

static int v4l2_vt_vidioc_g_ext_ctrls(struct file *file, void *__fh,
				struct v4l2_ext_controls *ctrls)
{
	//struct vsc_fh *fh = __fh;
	int i, ret = 0;

	if (ctrls->ctrl_class == V4L2_CTRL_CLASS_USER) {
		for (i = 0; i < ctrls->count; i++) {
			struct v4l2_ext_control *ctrl = ctrls->controls + i;

			//DE_NOTI("vt : id 0x%x (%s)\n", \
			//	ctrl->id, ctrl_id_ext_to_str(ctrl->id));

			ret = vt_get_ext_ctrl(ctrl);
			if (ret) {
				ctrls->error_idx = i;
				break;
			}
		}
		return ret;
	}

	return -EINVAL;
}

static int v4l2_vt_vidioc_g_fmt_vid_cap(struct file *file, void *priv,
					struct v4l2_format *f)
{
	struct video_device *vdev = video_devdata(file);
	struct vt_dev *dev  = video_drvdata(file);

	return 0;
}

static int v4l2_vt_vidioc_s_fmt_vid_cap(struct file *file, void *priv,
			        struct v4l2_format *f)
{
	struct video_device *vdev = video_devdata(file);
	struct vt_dev *dev  = video_drvdata(file);

	return 0;
}

static int v4l2_vt_vidioc_g_fmt_vid_cap_mplane(struct file *file, void *priv,
					struct v4l2_format *f)
{
	struct video_device *vdev = video_devdata(file);
	struct vt_dev *dev  = video_drvdata(file);
	struct v4l2_pix_format_mplane *mpix = &f->fmt.pix_mp;
	struct vtg_cap_info *pVtg = &fh_vt_priv->vtg_info;

	if(pVtg==NULL) {DE_ERROR("pVtg==NULL"); return -1;}

	mpix->width  = pVtg->plane_prop.plane.w;
	mpix->height = pVtg->plane_prop.plane.h;

	return 0;
}

static int v4l2_vt_vidioc_s_fmt_vid_cap_mplane(struct file *file, void *priv,
			        struct v4l2_format *f)
{
	struct video_device *vdev = video_devdata(file);
	struct vt_dev *dev  = video_drvdata(file);
	struct v4l2_pix_format_mplane *mpix = &f->fmt.pix_mp;
	struct vtg_cap_info *pVtg = &fh_vt_priv->vtg_info;

	if(pVtg==NULL) {DE_ERROR("pVtg==NULL"); return -1;}

	pVtg->plane_prop.plane.x = 0;
	pVtg->plane_prop.plane.y = 0;
	pVtg->plane_prop.plane.w = mpix->width;
	pVtg->plane_prop.plane.h = mpix->height;

	return 0;
}

static int v4l2_vt_vidioc_subscribe_event(struct v4l2_fh *__fh,
				const struct v4l2_event_subscription *sub)
{
//	int ret = 0;
	return v4l2_event_subscribe(__fh, sub, 32, NULL);
}

static int v4l2_vt_vidioc_unsubscribe_event(struct v4l2_fh *__fh,
				const struct v4l2_event_subscription *sub)
{
//	int ret = 0;
	return v4l2_event_unsubscribe(__fh, sub);
}

/*Harish:: The format and size of planes either will be provided by user after checking supported format
or if only 1 format is supported then it need to be fixed
*/
static int queue_setup(struct vb2_queue *vq, const void *parg,
              unsigned int *nbuffers, unsigned int *nplanes,
             unsigned int sizes[], void *alloc_ctxs[])
{
    const struct v4l2_format *fmt = parg;
    struct vt_dev *dev = vb2_get_drv_priv(vq);
	int width, height, stride, cnt=0;

    if (vq->num_buffers + *nbuffers < MAX_VT_BUF)
        *nbuffers = MAX_VT_BUF - vq->num_buffers;

/*Harish: Hard code now for only YUV420 semiplaner format. Need to change it based on supported format and
user request for capture format
*/
    *nplanes = MAX_VT_PLANE;
/* If set format is called then we will setup as per requested format */
    //sizes[0] = sizes[1] = MAX_VT_PLANE_STRIDE * MAX_VT_PLANE_HEIGHT;
    if(fh_vt_priv->vt_target<2) {
		width = fh_vt_priv->vtg_info.plane_prop.plane.w;
		height= fh_vt_priv->vtg_info.plane_prop.plane.h;
		stride= fh_vt_priv->vtg_info.plane_info.stride;

	/*Only YCbCr4:2:0 [NV12] is supported */
		sizes[0] = fh_vt_priv->vtg_info.plane_info.stride * height;
		sizes[1] = sizes[0]/2;
    }
	else {
		width = fh_vt_priv->vtv_info.input_width;
		height= fh_vt_priv->vtv_info.input_height;
		stride= fh_vt_priv->vtv_info.in_info.stride;

	/*Only YCbCr4:2:0 [NV12] is supported */
		sizes[0] = fh_vt_priv->vtv_info.in_info.stride * height;
		sizes[1] = sizes[0]/2;
	}
    DE_NOTI("%s: num_buffers:%d, *nbuffers:%d, stride:%d w/h:%d/%d\n",__func__,\
		vq->num_buffers, *nbuffers, stride,width,height);

    return (stride)?0:-1;
}


static int buffer_prepare(struct vb2_buffer *vb)
{
	//DE_NOTI("%s: ",__func__);
	return 0;
}

static void buffer_queue(struct vb2_buffer *vb)
{
	struct vt_cap_buffer *vbuf = to_vt_cap_buffer(vb);
	struct vt_dev *dev = vb2_get_drv_priv(vb->vb2_queue);

	// unlock buffer (QBUF)
	if(g_log_level == 3) DE_NOTI("%s: %p  - vt_qbuf",__func__,vbuf);

	spin_lock(&dev->slock);
	list_add_tail(&vbuf->list, &dev->vb_vt_cap_list);
	spin_unlock(&dev->slock);
}

static void buffer_finish(struct vb2_buffer *vb)
{
	struct vt_cap_buffer *vbuf = to_vt_cap_buffer(vb);

	// lock buffer (DQBUF)
	if(g_log_level == 3) DE_NOTI("%s: %p - vt_dqbuf",__func__,vbuf);
}

static int start_streaming(struct vb2_queue *vq, unsigned int count)
{
	int ret = 0;
	struct vt_dev *dev = vb2_get_drv_priv(vq);

	DE_NOTI("%s: ",__func__);

	if(g_vt_device_opened != 1) return 0;

	kthread_exit = FALSE;

	if (dev){
		if (!dev->vt_cap_thread)
			dev->vt_cap_thread = kthread_run(vt_capture_thread, dev,
									"%s", dev->v4l2_vt_video_dev.name);
	}

	return ret;
}

static void stop_streaming(struct vb2_queue *vq)
{
	struct vt_dev *dev = vb2_get_drv_priv(vq);
	DE_NOTI("%s: ",__func__);

	if (dev->vt_cap_thread == NULL)
		return;

	/* Release all active buffers */
	spin_lock(&dev->slock);
	while (!list_empty(&dev->vb_vt_cap_list)) {
		struct vt_cap_buffer *buf;

		buf = list_entry(dev->vb_vt_cap_list.next,
				 struct vt_cap_buffer, list);
		list_del(&buf->list);
		//DE_NOTI("%s:: %p ",__func__,buf);
		vb2_buffer_done(&buf->vb.vb2_buf, VB2_BUF_STATE_ERROR);
	}
	spin_unlock(&dev->slock);

	kthread_exit = TRUE;
	dev->vt_cap_thread = NULL;
}

static struct platform_device v4l2_vt_pdev = {
	.name = "v4l2_vt",
	.id = -1,
};

static struct dev_pm_ops const vt_pm_ops = {
	.resume = v4l2_vt_resume,
	.suspend = v4l2_vt_suspend,
};

static struct platform_driver v4l2_vt_driver = {
	.probe      = v4l2_vt_probe,
	.driver     = {
		.name   = "v4l2_vt",
		.owner  = THIS_MODULE,
		.pm     = &vt_pm_ops,
	},
	.remove		= v4l2_vt_remove,
};

struct v4l2_file_operations v4l2_vt_fops = {
	.owner		= THIS_MODULE,
	.open		= v4l2_vt_fh_open,
	.release	= v4l2_vt_fh_release,
	.unlocked_ioctl = video_ioctl2,
//	.read       = vb2_fop_read,
	.mmap       = vb2_fop_mmap,
	.poll       = v4l2_vt_poll,
};

static struct vb2_ops vt_cap_qops = {
	.queue_setup        = queue_setup,
	.buf_prepare        = buffer_prepare,
	.buf_queue          = buffer_queue,
	.buf_finish         = buffer_finish,
	.start_streaming    = start_streaming,
	.stop_streaming     = stop_streaming,
	.wait_prepare       = vb2_ops_wait_prepare,
	.wait_finish        = vb2_ops_wait_finish,
};

struct v4l2_ioctl_ops v4l2_vt_ioctl_ops = {
	.vidioc_querycap		= v4l2_vt_vidioc_querycap,
	.vidioc_s_ctrl			= v4l2_vt_vidioc_s_ctrl,
	.vidioc_g_ctrl			= v4l2_vt_vidioc_g_ctrl,
	.vidioc_s_ext_ctrls		= v4l2_vt_vidioc_s_ext_ctrls,
	.vidioc_g_ext_ctrls		= v4l2_vt_vidioc_g_ext_ctrls,
    .vidioc_g_fmt_vid_cap   = v4l2_vt_vidioc_g_fmt_vid_cap,
    .vidioc_s_fmt_vid_cap   = v4l2_vt_vidioc_s_fmt_vid_cap,
    .vidioc_g_fmt_vid_cap_mplane = v4l2_vt_vidioc_g_fmt_vid_cap_mplane,
    .vidioc_s_fmt_vid_cap_mplane = v4l2_vt_vidioc_s_fmt_vid_cap_mplane,
	.vidioc_log_status = v4l2_ctrl_log_status,
	.vidioc_subscribe_event = v4l2_vt_vidioc_subscribe_event,
	.vidioc_unsubscribe_event = v4l2_vt_vidioc_unsubscribe_event,
    .vidioc_reqbufs         = v4l2_vt_vidioc_reqbufs,
	.vidioc_create_bufs     = vb2_ioctl_create_bufs,
	.vidioc_querybuf        = vb2_ioctl_querybuf,
	.vidioc_expbuf          = v4l2_vt_vidioc_expbuf,
	.vidioc_qbuf            = vb2_ioctl_qbuf,
	.vidioc_dqbuf           = v4l2_vt_vidioc_dqbuf,
	.vidioc_streamon        = vb2_ioctl_streamon,
	.vidioc_streamoff       = vb2_ioctl_streamoff,
};

int v4l2_vt_register(void *arg)
{
	int ret = 0;
    struct vt_dev *dev;
    struct video_device *vfd;
    struct vb2_queue *q;

	platform_driver_register(&v4l2_vt_driver);
	platform_device_register(&v4l2_vt_pdev);

    dev = kzalloc(sizeof(*dev), GFP_KERNEL);
    if (!dev)
        return -ENOMEM;

    do{
        ret = v4l2_device_register(&v4l2_vt_pdev.dev, &dev->v4l2_vt_dev);
        if(ret < 0){
            DE_NOTI(" vt : v4l2_device_register error[%d]\n", ret);
            return ret;
        }

	mutex_init(&vt_mutex_lock);
        spin_lock_init(&dev->slock);
        mutex_init(&dev->v4l2_vt_video_device_lock);
        INIT_LIST_HEAD(&dev->vb_vt_cap_list);

        q = &dev->vb_vt_cap_q;
        q->type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
	    q->io_modes = VB2_MMAP | VB2_USERPTR | VB2_DMABUF;
        q->drv_priv = dev;
        q->buf_struct_size = sizeof(struct vt_cap_buffer);
        q->ops = &vt_cap_qops;
        q->mem_ops = &vb2_gen_memops;
        q->timestamp_flags = V4L2_BUF_FLAG_TIMESTAMP_MONOTONIC;
        q->min_buffers_needed = MIN_VT_BUF;
        q->lock = &dev->v4l2_vt_video_device_lock;

        ret = vb2_queue_init(q);
        if (ret){
            DE_NOTI("vb2_queue init error: %d\n", ret);
            return -1;
        }

        // win_0
        vfd = &dev->v4l2_vt_video_dev;
        strlcpy(vfd->name, "vt-capture-dev", sizeof(vfd->name));
        vfd->v4l2_dev  = &dev->v4l2_vt_dev;
        vfd->fops      = &v4l2_vt_fops;
        vfd->ioctl_ops = &v4l2_vt_ioctl_ops;
        vfd->release   = video_device_release_empty;
        vfd->queue     = &dev->vb_vt_cap_q;                //Link vb_queue with videodevice
        vfd->lock      = &dev->v4l2_vt_video_device_lock;
        video_set_drvdata(vfd, dev);

        ret = video_register_device(vfd, VFL_TYPE_GRABBER, V4L2_EXT_DEV_NO_CAPTURE);
        if (ret < 0) {
            DE_NOTI("video device register error: %d\n", ret);
            return -1;
        }
    } while(0);

	return ret;
}

static inline struct file_vb2_q *to_file_vb2_q(struct vb2_queue *vq)
{
	return container_of(vq, struct file_vb2_q, queue);
}

static inline struct vt_priv *file_prvdata(struct file *file){
        return ((struct vt_fh *)(file->private_data))->vt_priv;
}

static void vt_capture_thread(void *data)
{
//	struct vb2_queue *vq = (struct vb2_queue *)data;
//	struct file_vb2_q *file_q   = to_file_vb2_q(vq);
//	struct vt_priv   *pvt      = file_prvdata(file_q->file);

	struct vt_dev *dev = (struct vt_dev *)data;
	struct vt_cap_buffer *buff = NULL;
	int ret = RET_ERROR, timeout = 0;
	int win_id = 0, buffIdx = 0, count = 0, prev_idx = 0xFF;
	struct v4l2_ext_capture_freeze_mode frz;
	int frz_wait_count;
	kwrap_vp_timing_info_t ti;
	int in_w, in_h, nFound = 0;
	struct list_head *head = NULL, *head_old = NULL;

	ktime_t 	   t;
	struct timespec ts;
	UINT32 t_sec, t_msec,t_sec_prev, t_msec_prev,time_diff=0;

    //DE_NOTI("%s: ",__func__);

    while (!kthread_exit) {
        buff = NULL;

		//DE_NOTI("fh_vt_priv->vt_target = %d", fh_vt_priv->vt_target);

		if(fh_vt_priv->vt_target<2) {
			timeout = de_sync_wait(SYNC_WAIT_WEL);
		}
		else {//if(fh_vt_priv->vt_target == 2)
			timeout = de_sync_wait(SYNC_WAIT_USB);
		}

		if(kthread_exit){
			return;
		}

		ret = vt_get_ridx(&buffIdx);
		if(ret) {DE_ERROR("vt_get_ridx error");}
		if(buffIdx < 0 && buffIdx >= MAX_VTG_BUFFER) {
			DE_ERROR("vt_get_ridx error [%d]", buffIdx);
			continue;
		}

		if(fh_vt_priv->vtg_info.plane_prop.buf_count==1) {
			frz.plane_index = 0;
			frz.val = 1;
			vt_set_freeze(0, &frz); // lock current buffer (if buf_count==1) until close capture path
			frz_wait_count = g_frz_wait;
			while(frz_wait_count--) {
				de_sync_wait(SYNC_WAIT_WEL); // wait until activating of frz
				//DE_NOTI("lock buffer idx[%d] count[%d]", buffIdx, frz_wait_count);
			}
		}
		else
		{
			if(buffIdx == prev_idx && !timeout) continue;
			prev_idx = buffIdx;
		}

		vsc_get_timinginfo(0, &ti);
		in_w = fh_vt_priv->vtg_info.win_info.in.w;
		in_h = fh_vt_priv->vtg_info.win_info.in.h;
#ifdef INCLUDE_KDRV_BE
		if(fh_vt_priv->vt_target == 1 && fh_vt_priv->vtg_info.plane_prop.buf_count==5) {//VTG & 5 buffer = VR360
			if(ti.vFreq <= 300 && (ti.isMVI))  {// for source rate (TVPLAT-51006)
				unsigned int rate;
				if(fh_vt_priv->vtg_info.need_half_rate == 1)
					rate = 3; // 120Hz model
				else
					rate = 1; // 60Hz model
				vt_set_divide_rate(1, 0, &rate);
			}
		}
#endif
		spin_lock(&dev->slock);

		/*Harish: Got the availabel buffer index now.
		    TODO:  Remove the buffer from queue with index only. Now removing buffer at start only */
		head = &dev->vb_vt_cap_list;
		head_old = &dev->vb_vt_cap_list;
		while(!list_empty(head) && (head->next != head_old)) {
			if(fh_vt_priv->vtg_info.plane_prop.buf_count==1 && count++<5)
				DE_NOTI("Index: %d locked",buffIdx);
			buff = (struct vt_cap_buffer *)list_entry(head->next, struct vt_cap_buffer, list);

			if(buff->vb.vb2_buf.index == buffIdx){
				list_del(&buff->list);
				nFound = 1;
				break;
			}
			head = head->next;
		}

		if(ti.vActive > 2160 && ti.phyMode > 1 && fh_vt_priv->vtg_info.plane_prop.buf_count==5) {
			if(in_h > 2160) {
				fh_vt_priv->vtg_info.ext8k = 1;
				DE_WARN("======>>>>>  vt in_w,in_h = %dx%d", in_w, in_h);
			}
			else {
				fh_vt_priv->vtg_info.ext8k = 0;
			}
		}

		if(nFound && buff){
			t  = ktime_get_real();
			ts = ktime_to_timespec(t);
			t_sec  = ts.tv_sec;
			t_msec = ts.tv_nsec/1000000;
			time_diff = (t_sec*1000+t_msec)-(t_sec_prev*1000+t_msec_prev);
			t_sec_prev = t_sec;
			t_msec_prev = t_msec;

			if(!timeout)
				vb2_buffer_done(&buff->vb.vb2_buf,VB2_BUF_STATE_DONE);
			else
				vb2_buffer_done(&buff->vb.vb2_buf,VB2_BUF_STATE_ERROR);
			vt_capture_notification(dev, buffIdx);
			if(g_log_level == 3) DE_NOTI("idx[%d] buff[%p][%d] offs[%d] fr[%d] diff[%dmsec]", \
				buffIdx, buff, buff->vb.vb2_buf.index, g_idx_offset, ti.vFreq,time_diff);
		}
		nFound = 0;
		spin_unlock(&dev->slock);
    }

    DE_NOTI("%s: stop",__func__);
}


#define VT_M2A_BUFFER_COUNT 5
#define VT_A2M_BUFFER_COUNT 3

struct vtg_texture_info
{
	//read only
	LX_DE_SCAN_T src_scan_type;
	LX_DE_RECT_T src_size;
	LX_DE_RECT_T out_win;
	LX_DE_RECT_T panel_size;
	LX_DE_RECT_T out_region;
	LX_DE_RECT_T act_region;
//	unsigned int out_index;

	unsigned int y_frame[VT_M2A_BUFFER_COUNT]; ///< y frame data start address
	unsigned int c_frame[VT_M2A_BUFFER_COUNT]; ///< cbcr frame data start address

	// write only
	unsigned int location; // VTG_src, VTG_disp
	LX_DE_RECT_T capture_size;
	unsigned int frz_index;
	unsigned int frz_flag;
	unsigned int out_index;
};

struct vtv_texture_info
{
	//read only

	unsigned int in_y_frame[VT_M2A_BUFFER_COUNT]; ///< y frame data start address
	unsigned int in_c_frame[VT_M2A_BUFFER_COUNT]; ///< cbcr frame data start address

	unsigned int out_y_frame[VT_A2M_BUFFER_COUNT]; ///< y frame data start address
	unsigned int out_c_frame[VT_A2M_BUFFER_COUNT]; ///< cbcr frame data start address

	// write only

};

struct vt_texture
{
	unsigned int shared_addr_vtg;
	struct vtg_texture_info vtg_info;

	unsigned int shared_addr_vtv;
	struct vtv_texture_info vtv_info;
};

static int vt_get_capability_info(unsigned int win_id, \
	struct v4l2_ext_capture_capability_info *param)
{
	int ret = 0;
	if(param==NULL) {DE_ERROR("p==NULL"); return -1;}

	param->flags = \
		V4L2_EXT_CAPTURE_CAP_INPUT_VIDEO_DEINTERLACE   | \
		V4L2_EXT_CAPTURE_CAP_DISPLAY_VIDEO_DEINTERLACE | \
		V4L2_EXT_CAPTURE_CAP_SCALE_UP                  | \
		V4L2_EXT_CAPTURE_CAP_SCALE_DOWN                | \
		V4L2_EXT_CAPTURE_CAP_DIVIDE_FRAMERATE          | \
		V4L2_EXT_CAPTURE_CAP_VIDEOTOVIDEO;

	param->scale_up_limit_w = MAX_VT_PLANE_WIDTH;
	param->scale_up_limit_h = MAX_VT_PLANE_HEIGHT;
	param->scale_down_limit_w = MIN_VT_PLANE_WIDTH;
	param->scale_down_limit_h = MIN_VT_PLANE_HEIGHT;

	param->num_video_frame_buffer = MAX_VT_BUF;
	param->max_res.x = 0;
	param->max_res.y = 0;
	param->max_res.w = MAX_VT_PLANE_WIDTH;
	param->max_res.h = MAX_VT_PLANE_HEIGHT;
	param->num_plane = \
		V4L2_EXT_CAPTURE_VIDEO_FRAME_BUFFER_PLANE_SEMI_PLANAR;
	param->pixel_format = \
		V4L2_EXT_CAPTURE_VIDEO_FRAME_BUFFER_PIXEL_FORMAT_YUV420_SEMI_PLANAR;

	return ret;
}

static int _get_vtg_info(void)
{
	int ret = 0, i;
	VTG_INFO_T *p_m2a;
	VTG_INFO_T *p_a2m;
	struct vtg_cap_info *p = &fh_vt_priv->vtg_info;

	if(p==NULL) {DE_ERROR("p==NULL"); return -1;}
	if(p->m2a==NULL){DE_ERROR("p->m2a==NULL"); return -2;}
	if(p->a2m==NULL){DE_ERROR("p->a2m==NULL"); return -3;}

	p_m2a = (VTG_INFO_T *)p->m2a;
	p_a2m = (VTG_INFO_T *)p->a2m;

	p->win_info.type = p_m2a->scan;
	p->win_info.in.x = p_m2a->srcSize.x;
	p->win_info.in.y = p_m2a->srcSize.y;
	p->win_info.in.w = p_m2a->srcSize.w;
	p->win_info.in.h = p_m2a->srcSize.h;
	p->win_info.out.x = p_m2a->outSize.x;
	p->win_info.out.y = p_m2a->outSize.y;
	p->win_info.out.w = p_m2a->outSize.w;
	p->win_info.out.h = p_m2a->outSize.h;
	p->win_info.panel.w = p_m2a->panelSize.w;
	p->win_info.panel.h = p_m2a->panelSize.h;

	p->plane_info.stride = p_m2a->stride;
	p->plane_info.plane_region.w = p_a2m->w_out_size.w;
	p->plane_info.plane_region.h = p_a2m->w_out_size.h;
	p->plane_info.active_region.x = p_m2a->winSize.x;
	p->plane_info.active_region.y = p_m2a->winSize.y;
	p->plane_info.active_region.w = p_m2a->winSize.w;
	p->plane_info.active_region.h = p_m2a->winSize.h;
	p->w_out.w = p_m2a->w_out_size.w;
	p->w_out.h = p_m2a->w_out_size.h;
	p->r_idx = p_m2a->r_idx;
	for(i=0;i<MAX_VTG_BUFFER;i++)
	{
		p->y_frame[i] = p_m2a->y_frame[i];
		p->c_frame[i] = p_m2a->c_frame[i];
	}
	if(test_cmd == 1)
		{p->svp = 1;DE_NOTI("set_by_proc:svp=1");}
	else
		p->svp = p_m2a->isSecure;

	return ret;
}

static int _set_vtg_info(void)
{
	int ret = 0;
	VTG_INFO_T *p_a2m, *p_m2a;
	unsigned int tot;
	struct vtg_cap_info *p = &fh_vt_priv->vtg_info;

	if(p->a2m==NULL){DE_ERROR("p->a2m==NULL"); return -1;}
	if(p->m2a==NULL){DE_ERROR("p->m2a==NULL"); return -2;}

	p_a2m = (VTG_INFO_T *)p->a2m;
	p_m2a = (VTG_INFO_T *)p->m2a;

	p_a2m->location = (p->plane_prop.l>0)?(p->plane_prop.l-1):p->plane_prop.l;
	g_prev_loc = p_a2m->location;
	p_a2m->crop_size.x = 0;
	p_a2m->crop_size.y = 0;
	p_a2m->crop_size.w = p_m2a->panelSize.w;
	p_a2m->crop_size.h = p_m2a->panelSize.h;
	p_a2m->w_out_size.x = p->plane_prop.plane.x;
	p_a2m->w_out_size.y = p->plane_prop.plane.y;
	p_a2m->w_out_size.w = p->plane_prop.plane.w;
	p_a2m->w_out_size.h = p->plane_prop.plane.h;
	p_a2m->numBuffer = p->plane_prop.buf_count;
	p_a2m->frz  = p->freeze.val;
	p_a2m->rate = p->rate;
	tot = p->plane_prop.plane.w * p->plane_prop.plane.h * p->plane_prop.buf_count;
	if(tot > 3840 * 2160 * 1) { // over than ext_buffer_size
		p_a2m->frc_mode = 1; // use internal buffer
	}
	else {
		p_a2m->frc_mode = 0; // use external buffer
	}
//	p_a2m->frz_index = p->freeze.plane_index;

	return ret;
}

static int _set_vtg_run(unsigned int c, unsigned int shared_mem_addr)
{
	int ret = 0;
	VTG_INFO_T *p_a2m;
	struct vtg_cap_info *p = &fh_vt_priv->vtg_info;

	p_a2m = (VTG_INFO_T *)p->a2m;
	if(p->a2m==NULL){DE_ERROR("p->a2m==NULL"); return -1;}

	if(c) { // initial information for capture setup
		p_a2m->address      = shared_mem_addr;
		p_a2m->location     = g_prev_loc;
		p_a2m->w_out_size.w = 960;
		p_a2m->w_out_size.h = 540;
		p_a2m->numBuffer    = 3;
	}
	else {
		p_a2m->address      = shared_mem_addr;
		p_a2m->location     = 0;
		p_a2m->w_out_size.w = 0;
		p_a2m->w_out_size.h = 0;
		p_a2m->numBuffer    = 0;
	}
	p_a2m->enable  = c;

	ret = DE_IO_SetSharedMem((unsigned long)&c);
	return ret;
}

static int _get_vtv_info(void)
{
	int ret = 0;
	VTV_INFO_T *p_m2a;
	struct vtv_cap_info *p = &fh_vt_priv->vtv_info;

	if(p==NULL) {DE_ERROR("p==NULL"); return -1;}
	p_m2a = (VTV_INFO_T *)p->m2a;
	if(p->m2a==NULL){DE_ERROR("p->m2a==NULL"); return -2;}

	memcpy(&p->in_info,  &p_m2a->in_info[0], sizeof(LX_DE_FRAMEINFO_T));
	memcpy(&p->out_info, &p_m2a->out_info[0],   sizeof(LX_DE_FRAMEINFO_T));
	memcpy(p->in_buf,  p_m2a->in_buf,  sizeof(LX_DE_FRAMEBUFFER_T)*5);
	memcpy(p->out_buf, p_m2a->out_buf, sizeof(LX_DE_FRAMEBUFFER_T)*3);
	p->r_idx = p_m2a->r_idx;
	p->mute  = p_m2a->mute;

	return ret;
}

static int _set_vtv_info(void)
{
	int ret = 0;
	int i;
	VTV_INFO_T *p_a2m, *p_m2a;
	struct vtv_cap_info *p = &fh_vt_priv->vtv_info;

	if(p->a2m==NULL){DE_ERROR("p->a2m==NULL"); return -1;}
	if(p->m2a==NULL){DE_ERROR("p->m2a==NULL"); return -2;}

	p_a2m = (VTV_INFO_T *)p->a2m;
	p_m2a = (VTV_INFO_T *)p->m2a;

	p_a2m->mute = 1;
	p_a2m->address = p->shared_mem;
	p_a2m->reserved = 0x1234;

	p_m2a->mute = 1;

	for(i=0;i<5;i++)
	{
		p_a2m->in_info[i].sampling = LX_DE_SCALER_420;
		p_a2m->in_info[i].bitdepth = LX_DE_BPP_8;
		p_a2m->in_info[i].width    = p->input_width;
		p_a2m->in_info[i].height   = p->input_height;
	}
	for(i=0;i<3;i++)
	{
		p_a2m->out_info[i].sampling = LX_DE_SCALER_420;
		p_a2m->out_info[i].bitdepth = LX_DE_BPP_8;
		p_a2m->out_info[i].stride   = p->output_width;
		p_a2m->out_info[i].width    = p->output_width;
		p_a2m->out_info[i].height   = p->output_height;
	}
	return ret;
}

static int _set_vtv_run(unsigned int c, unsigned int shared_mem_addr)
{
	int ret = 0;
	VTV_INFO_T *p_a2m;
	struct vtv_cap_info *p = &fh_vt_priv->vtv_info;

	p_a2m = (VTV_INFO_T *)p->a2m;
	if(p->a2m==NULL){DE_ERROR("p->a2m==NULL"); return -1;}

	p_a2m->enable  = c;
	//p_a2m->address = (c==1)?p->shared_mem:0;

	ret = DE_IO_SetSharedMem((unsigned long)&c);
	return ret;
}

static int vt_get_win_info(unsigned int win_id, \
	struct v4l2_ext_capture_video_win_info *param)
{
	int ret = 0;
	struct vtg_cap_info *pVtg = &fh_vt_priv->vtg_info;
	struct vtv_cap_info *pVtv = &fh_vt_priv->vtv_info;

	if(param==NULL) {DE_ERROR("p==NULL"); return -1;}
	if(pVtg==NULL) {DE_ERROR("pVtg==NULL"); return -1;}

	// get win_info from firmware
	ret = _get_vtg_info();

	param->type = pVtg->win_info.type;

	if(fh_vt_priv->vt_target<2) {
		param->in.x = pVtg->win_info.in.x;
		param->in.y = pVtg->win_info.in.y;
		param->in.w = pVtg->win_info.in.w;
		param->in.h = pVtg->win_info.in.h;
		param->out.x = pVtg->win_info.out.x;
		param->out.y = pVtg->win_info.out.y;
		param->out.w = pVtg->win_info.out.w;
		param->out.h = pVtg->win_info.out.h;
	}
	else {
		param->in.x = 0;
		param->in.y = 0;
		param->in.w = pVtv->in_info.width;
		param->in.h = pVtv->in_info.height;
		param->out.x = 0;
		param->out.y = 0;
		param->out.w = pVtv->output_width;
		param->out.h = pVtv->output_height;
	}
	param->panel.w = pVtg->win_info.panel.w;
	param->panel.h = pVtg->win_info.panel.h;

	return ret;
}

static int vt_get_ridx(unsigned int *p)
{
	int ret = 0;
	struct vtg_cap_info *pVtg = &fh_vt_priv->vtg_info;
	struct vtv_cap_info *pVtv = &fh_vt_priv->vtv_info;

	if(p==NULL) {DE_ERROR("p==NULL"); return -1;}
	if(pVtg==NULL) {DE_ERROR("pVtg==NULL"); return -2;}
	if(pVtv==NULL) {DE_ERROR("pVtv==NULL"); return -2;}

	if(fh_vt_priv->vt_target<2) {
		ret = _get_vtg_info();
		*p  = pVtg->r_idx + g_idx_offset;
		*p  = (*p)%5;
	}
	else {
		ret = _get_vtv_info();
		*p  = pVtv->r_idx;
	}

	return ret;
}

static int vt_get_plane_info(unsigned int win_id, \
	struct v4l2_ext_capture_plane_info *param)
{
	int ret = 0;
	struct vtg_cap_info *pVtg;
	struct vtv_cap_info *pVtv;

	if(fh_vt_priv->vt_target<2){

		if(param==NULL) {DE_ERROR("p==NULL"); return -1;}
		pVtg = &fh_vt_priv->vtg_info;
		if(pVtg==NULL) {DE_ERROR("pVtg==NULL"); return -2;}

		// get plane_info from firmware
		ret = _get_vtg_info();

		param->stride = pVtg->plane_info.stride;
		param->plane_region.x = pVtg->plane_info.plane_region.x;
		param->plane_region.y = pVtg->plane_info.plane_region.y;
		param->plane_region.w = pVtg->plane_info.plane_region.w;
		param->plane_region.h = pVtg->plane_info.plane_region.h;

		param->active_region.x = pVtg->plane_info.active_region.x;
		param->active_region.y = pVtg->plane_info.active_region.y;
		param->active_region.w = pVtg->plane_info.active_region.w;
		param->active_region.h = pVtg->plane_info.active_region.h;
	}
	else {
		VTV_INFO_T *p_m2a;
		pVtv = &fh_vt_priv->vtv_info;
		if(pVtv==NULL) {DE_ERROR("pVtv==NULL"); return -3;}
		p_m2a = (VTV_INFO_T *)pVtv->m2a;
		if(p_m2a==NULL) {DE_ERROR("p_m2a==NULL"); return -4;}

		param->stride = p_m2a->in_info[0].stride;
		param->plane_region.x = 0;
		param->plane_region.y = 0;
		param->plane_region.w = pVtv->input_width;
		param->plane_region.h = pVtv->input_height;

		param->active_region.x = 0;
		param->active_region.y = 0;
		param->active_region.w = p_m2a->in_info[0].width;
		param->active_region.h = p_m2a->in_info[0].height;
	}
	if(g_log_level < 2) {
	DE_NOTI("%s : stride[%d] out_region[%d/%d/%d/%d] act_region[%d/%d/%d/%d]\n",\
		__func__, param->stride,\
			param->plane_region.x,param->plane_region.y,\
			param->plane_region.w,param->plane_region.h,\
			param->active_region.x,param->active_region.y,\
			param->active_region.w,param->active_region.h);
	}
	return ret;
}

static int vt_get_plane_prop(unsigned int win_id, \
	struct v4l2_ext_capture_plane_prop *param)
{
	int ret = 0;
	struct vtg_cap_info *pVtg;
	struct vtv_cap_info *pVtv;
	VTG_INFO_T *p_m2a;

	if(param==NULL) {DE_ERROR("p==NULL"); return -1;}

	if(fh_vt_priv->vt_target<2){
		pVtg = &fh_vt_priv->vtg_info;
		if(pVtg==NULL) {DE_ERROR("pVtg==NULL"); return -2;}

		p_m2a = pVtg->m2a;

		//msleep(100);  // wait valid buffer address  (temporal code - add check code from firmware)

		// get plane_prop from firmware
		ret = _get_vtg_info();

		param->l = pVtg->plane_prop.l;
		param->plane.x = pVtg->plane_prop.plane.x;
		param->plane.y = pVtg->plane_prop.plane.y;
		param->plane.w = pVtg->plane_prop.plane.w;
		param->plane.h = pVtg->plane_prop.plane.h;
		param->buf_count = pVtg->plane_prop.buf_count;
	}
	else {
		pVtv = &fh_vt_priv->vtv_info;
		if(pVtv==NULL) {DE_ERROR("pVtv==NULL"); return -3;}

		param->l = 0;
		param->plane.x = param->plane.y = 0;
		param->plane.w = pVtv->input_width;
		param->plane.h = pVtv->input_height;
		param->buf_count = pVtv->input_buf_count;
	}
	return ret;
}

static int vt_get_freeze_mode(unsigned int win_id, \
	struct v4l2_ext_capture_freeze_mode *param)
{
	int ret = 0;
	struct vtg_cap_info *pVtg;

	if(param==NULL) {DE_ERROR("p==NULL"); return -1;}
	pVtg = &fh_vt_priv->vtg_info;
	if(pVtg==NULL) {DE_ERROR("pVtg==NULL"); return -1;}

	// get freeze_mode from firmware
	ret = _get_vtg_info();

	param->val = pVtg->freeze.val;
	param->plane_index = pVtg->freeze.plane_index;

	return ret;
}

static int vt_set_plane_property(unsigned int win_id, \
	struct v4l2_ext_capture_plane_prop *param)
{
	int ret = 0;
	struct vtg_cap_info *pVtg;
	struct vtv_cap_info *pVtv;
	int count = 4;//10; // 400msec timeout
	enum vsc_feedback_position pos = FB_NONE;

	if(param==NULL) {DE_ERROR("p==NULL"); return -1;}

	// set location info to vsc (for miracast-tx)
	switch(param->l) {
		case V4L2_EXT_CAPTURE_DISPLAY_OUTPUT:
			pos = FB_WITHOUT_OSD; break;
		case V4L2_EXT_CAPTURE_BLENDED_OUTPUT:
			pos = FB_WITH_OSD; break;
		case V4L2_EXT_CAPTURE_OSD_OUTPUT:
			pos = FB_OSD_ONLY; break;
		default:
			pos = FB_NONE; break;
	}
	ret = vsc_set_fbpos(pos);

	if(pos > FB_WITHOUT_OSD) {
		_set_vtg_run(0, 0); //disable capture
		pVtg = &fh_vt_priv->vtg_info;
		if(pVtg==NULL) {DE_ERROR("pVtg==NULL"); return -1;}
		pVtg->plane_prop.l = param->l;
		pVtg->plane_prop.plane.x = param->plane.x;
		pVtg->plane_prop.plane.y = param->plane.y;
		pVtg->plane_prop.plane.w = param->plane.w;
		pVtg->plane_prop.plane.h = param->plane.h;
		pVtg->plane_prop.buf_count = param->buf_count;
		DE_NOTI("use display feedback for miracast-tx. pos[%d](0:none(ATVRec),1:wo/OSD,2:w/OSD,3:OSD", pos);
		return 0;
	}

	fh_vt_priv->vt_target = (param->l==V4L2_EXT_CAPTURE_SCALER_INPUT)?2:1;

	if(fh_vt_priv->vt_target<2){
		unsigned int w;
		pVtg = &fh_vt_priv->vtg_info;
		if(pVtg==NULL) {DE_ERROR("pVtg==NULL"); return -1;}

		w = param->plane.w;
		if(ALIGN_X(w,16) != w) {
			DE_ERROR("not supported width[%d]", w);
			return -EOPNOTSUPP;
		}

		pVtg->plane_prop.l = param->l;
		pVtg->plane_prop.plane.x = param->plane.x;
		pVtg->plane_prop.plane.y = param->plane.y;
		pVtg->plane_prop.plane.w = param->plane.w;
		pVtg->plane_prop.plane.h = param->plane.h;
		pVtg->plane_prop.buf_count = param->buf_count;

		// set plane property
		ret = _set_vtg_info();
	}
	else {
		pVtv = &fh_vt_priv->vtv_info;
		if(pVtv==NULL) {DE_ERROR("pVtv==NULL"); return -1;}

		pVtv->input_width   = param->plane.w;
		pVtv->input_height  = param->plane.h;
		pVtv->output_width  = 1920;
		pVtv->output_height = 1080;
		pVtv->input_buf_count = param->buf_count;

		// set property
		ret = _set_vtv_info();
		if(ret) DE_ERROR("error");
		ret = _set_vtv_run(4, pVtv->shared_mem);
	}
	if(ret) DE_ERROR("error");
	//
	do{
		if(fh_vt_priv->vt_target<2) {
			de_sync_wait(SYNC_WAIT_WEL); // wait interrupt
			//msleep(40);  // wait valid buffer address  (temporal code - add check code from firmware)

			ret = _get_vtg_info();
			if(ret) DE_ERROR("error");
			if(pVtg->w_out.w == param->plane.w)
				break;
		}
		else {
			de_sync_wait(SYNC_WAIT_USB);
			ret = _get_vtv_info();
			if(pVtv->in_info.stride)
			{
				DE_NOTI("stride = %d", pVtv->in_info.stride);
				DE_NOTI("Y[0x%08x] C[0x%08x]", pVtv->in_buf[0].y_frame, pVtv->in_buf[0].c_frame);
				break;
			}
		}
	}while(count--);
	if(!count)DE_ERROR("timeout");

	DE_NOTI("loc[%d] w/h[%d/%d] buf_count[%d]  - counter[%d] @%s",\
		param->l, param->plane.w, param->plane.h, param->buf_count, count,\
		(fh_vt_priv->vt_target==2)?"VTV":"VTG");

	return ret;
}

static int vt_get_buffer_phys_info(unsigned int win_id, \
	struct capture_buffer_property *param)
{
	struct vtg_cap_info *p = &fh_vt_priv->vtg_info;
	VTG_INFO_T *p_m2a = p->m2a;
	VTG_INFO_T *p_a2m = p->a2m;

//	msleep(100);  // wait valid buffer address  (temporal code - add check code from firmware)

	param->stride = p_m2a->stride;
	param->width = p_a2m->w_out_size.w;
	param->height = p_a2m->w_out_size.h;
	param->phys_y[0] = p_m2a->y_frame[0];
	param->phys_y[1] = p_m2a->y_frame[1];
	param->phys_y[2] = p_m2a->y_frame[2];
	param->phys_y[3] = p_m2a->y_frame[3];
	param->phys_y[4] = p_m2a->y_frame[4];
	param->phys_c[0] = p_m2a->c_frame[0];
	param->phys_c[1] = p_m2a->c_frame[1];
	param->phys_c[2] = p_m2a->c_frame[2];
	param->phys_c[3] = p_m2a->c_frame[3];
	param->phys_c[4] = p_m2a->c_frame[4];

	DE_NOTI("Y : 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x", \
		param->phys_y[0], param->phys_y[1], param->phys_y[2], param->phys_y[3], param->phys_y[4]);
	DE_NOTI("C : 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x", \
		param->phys_c[0], param->phys_c[1], param->phys_c[2], param->phys_c[3], param->phys_c[4]);

	return 0;
}

static int vt_get_buffer_address(int in_out, int idx, unsigned int *y, unsigned int *c)
{
	struct vtg_cap_info *p_vtg = &fh_vt_priv->vtg_info;
	struct vtv_cap_info *p_vtv = &fh_vt_priv->vtv_info;
	unsigned int stride = 0;
	int count = 30;

	VTG_INFO_T *p_vtg_m2a = p_vtg->m2a;
	VTG_INFO_T *p_vtg_a2m = p_vtg->a2m;
	VTV_INFO_T *p_vtv_m2a = p_vtv->m2a;
	VTV_INFO_T *p_vtv_a2m = p_vtv->a2m;

	if(idx>5) {DE_ERROR("invalid index %d", idx); return -1;}

	//msleep(100);  // wait valid buffer address  (temporal code - add check code from firmware)
	do {
		if(fh_vt_priv->vt_target<2) {
			stride = p_vtg_m2a->stride;
		}
		else {
			if(in_out) {
				//stride = p_vtv_m2a->out_info[0].stride;
				stride = p_vtv_m2a->out_buf[0].y_frame;
			}
			else
				stride = p_vtv_m2a->in_info[0].stride;
		}
		if(stride > 0) break;		
		msleep(10);
	} while(count--);

	if(fh_vt_priv->vt_target<2) {
		*y = p_vtg_m2a->y_frame[idx];
		*c = p_vtg_m2a->c_frame[idx];
	}
	else {
		if(in_out) { // vtv out buffer
			*y = p_vtv_m2a->out_buf[idx].y_frame;
			*c = p_vtv_m2a->out_buf[idx].c_frame;
			stride = p_vtv_m2a->out_info[0].stride;
		}
		else {
			*y = p_vtv_m2a->in_buf[idx].y_frame;
			*c = p_vtv_m2a->in_buf[idx].c_frame;
		}
	}

	DE_NOTI("[%d] %s  Y : 0x%08x , C : 0x%08x , s[%d] count[%d]", \
		idx, (in_out==0)?"IN":"OUT", *y, *c, stride, count);

	return 0;
}

static int vt_set_freeze(unsigned int win_id, \
	struct v4l2_ext_capture_freeze_mode *param)
{
	int ret = 0;
	struct vtg_cap_info *pVtg = &fh_vt_priv->vtg_info;

	if(param==NULL) {DE_ERROR("p==NULL"); return -1;}
	if(pVtg==NULL) {DE_ERROR("pVtg==NULL"); return -2;}

	pVtg->freeze.val = param->val;
	pVtg->freeze.plane_index = param->plane_index;

	// set freeze
	if(fh_vt_priv->vt_target<2)
		ret = _set_vtg_info();

	return ret;
}

static int vt_set_divide_rate(BOOLEAN flag, unsigned int win_id, unsigned int *param)
{
/* SCDCR-3406
	divide 0: sourceFPS/1 (origin)
	divide 1: sourceFPS/1 (origin)
	divide 2: sourceFPS/2
	divide 3: sourceFPS/3
*/
	int ret = 0;
	LX_DE_FW_STATUS_REG_T fw_status;
	int max_divide = 60;
	kwrap_vp_timing_info_t ti;
	unsigned int disp_fr;
	struct vtg_cap_info *pVtg = &fh_vt_priv->vtg_info;
	if(pVtg==NULL) {DE_ERROR("pVtg==NULL"); return -1;}
	if(*param>max_divide) {
		DE_ERROR("divide[%d] is over %d", *param, max_divide);
		return -1;
	}

	if(flag)
	{
		ipc_phys_hal_CheckFwStatus(0, (void *)&fw_status);
		disp_fr = fw_status.reg_1.frate_out;

		if(pVtg->plane_prop.l == V4L2_EXT_CAPTURE_SCALER_OUTPUT) { // source capture
			if(*param <= 1)
				pVtg->rate = 0;
			else {
				if (!LX_COMP_CHIP(lx_chip_rev(), LX_CHIP_E60) ) {
					pVtg->rate = *param - 1;
				}
				else {
					/*vsc_get_timinginfo(0, &ti);
					if(ti.vFreq >= 96) {
						pVtg->rate = *param - 2;
					}
					else*/
					{
						if(*param==2) *param = 1;
						pVtg->rate = *param;
					}
				}
			}
		}
		else { // display capture
			if(disp_fr >= 96) { // out frame rate : 100/120Hz
				if (!LX_COMP_CHIP(lx_chip_rev(), LX_CHIP_E60) ) {
				pVtg->rate = *param + 1;
			}
				else {
					pVtg->rate = *param;
				}
			}
			else { // out frame rate : 50/60Hz
				if(*param <= 1)
					pVtg->rate = 0;
				else
					pVtg->rate = *param - 1;
			}
		}
		if(fh_vt_priv->vt_target<2)
			ret = _set_vtg_info();
	}
	else
	{
		*param = pVtg->rate;
	}
	DE_NOTI("%s loc[%d] rate[%d] fw[%d] disp_fr[%d]", \
		flag?"Set":"Get", pVtg->plane_prop.l, *param, pVtg->rate, disp_fr);
	return ret;
}

static int vt_get_output_rate(BOOLEAN flag, unsigned int win_id, unsigned int *param)
{
	int ret = 0;
	LX_DE_FW_STATUS_REG_T fw_status;
	struct vtg_cap_info *pVtg = &fh_vt_priv->vtg_info;
	kwrap_vp_timing_info_t ti;
	unsigned int disp_fr;

	if(param==NULL) {DE_ERROR("param==NULL"); return -1;}

	if(flag) {

	}
	else {
		ipc_phys_hal_CheckFwStatus(0, (void *)&fw_status); // get out frame rate
		disp_fr = fw_status.reg_1.frate_out;

		if(pVtg->plane_prop.l == V4L2_EXT_CAPTURE_SCALER_OUTPUT) // source capture
		{
			vsc_get_timinginfo(0, &ti);
			if(disp_fr >= 96) { // out frame rate : 100/120Hz
				*param = ti.vFreq/10;
				if ( lx_chip_rev() < LX_CHIP_REV(E60,A0) ) { // O20
					if(*param >= 96)
						*param = (*param) >> 1;
				}
			}
			else { // out frame rate : 50/60Hz
				*param = ti.vFreq/10;
				if(*param >= 96)
					*param = *param >> 1;
			}
		}
		else { // display capture
			if(disp_fr >= 96) // out frame rate : 100/120Hz
				*param = disp_fr >> 1;
			else // out frame rate : 50/60Hz
				*param = disp_fr;
		}
	}
	//if(g_log_level == 3)
	DE_NOTI("loc[%d] vt_fr[%d] disp_fr[%d]", \
		pVtg->plane_prop.l, *param, disp_fr);
	return ret;
}

static int vt_set_out_buffer_index(BOOLEAN flag, unsigned int *param)
{
	int ret = 0;
	struct vtv_cap_info *pVtv = &fh_vt_priv->vtv_info;
	VTV_INFO_T *p_out = (VTV_INFO_T *)pVtv->a2m;
	VTV_INFO_T *p_in  = (VTV_INFO_T *)pVtv->m2a;

	if(param==NULL) {DE_ERROR("param==NULL"); return -1;}
	if(*param > 2)  {DE_ERROR("invalid idx[%d]", *param); return -2;}
	if(p_out==NULL) {DE_ERROR("p_out==NULL"); return -3;}
	if(p_in==NULL)  {DE_ERROR("p_in==NULL"); return -4;}

	if(flag) {
		p_out->r_idx        = *param;
		p_out->pqe_meta_idx = p_in->pqe_meta_idx;
	}
	else {
		*param = p_out->r_idx;
	}
	return ret;
}

static int vt_set_win_info(unsigned int win_id, struct v4l2_ext_capture_video_win_info *param)
{
	int ret = 0;
	struct vtv_cap_info *pVtv = &fh_vt_priv->vtv_info;

	if(pVtv==NULL)  {DE_ERROR("pVtv==NULL"); return -1;}
	if(param==NULL) {DE_ERROR("param==NULL"); return -2;}

	pVtv->output_width  = param->out.w;
	pVtv->output_height = param->out.h;

	// set property
	ret = _set_vtv_info();

	return ret;
}

int proc_capture(int cmd, int w, int h)
{
	struct v4l2_ext_capture_plane_prop param;

	switch(cmd)
	{
		case 0:
			param.plane.x = 0;
			param.plane.y = 0;
			param.plane.w = w;
			param.plane.h = h;
			param.buf_count = 5;
			param.l = 1;
			vt_set_plane_property(0, &param);
			break;
		case 1: // force svp
			test_cmd = w;
			break;
		case 2: // divide control
			vt_set_divide_rate(1, 0, &w);
			break;
		case 3: // freeze wait
			g_frz_wait = w;
			break;
		case 4 : 
			g_log_level = w;
			break;
		case 5:
			g_idx_offset = w;
			break;
		case 6:
			vt_get_output_rate(0, 0, &w);
			break;
		default:
			break;
	}
	return 0;
}

static void vt_capture_notification(struct vt_dev *dev, int index)
{
	struct v4l2_event cap_event;

	memset(&cap_event, 0, sizeof(cap_event));
	cap_event.type 			= V4L2_EVENT_PRIVATE_EXT_CAPTURE_EVENT;
	cap_event.u.data[0]	= index;

	v4l2_event_queue(&dev->v4l2_vt_video_dev, &cap_event);
}
