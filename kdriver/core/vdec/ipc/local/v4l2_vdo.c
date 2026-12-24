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
#include <linux/dma-mapping.h>
#include <linux/version.h>

#include <asm/cacheflush.h>

#include <linux/v4l2-ext/videodev2-ext.h>
#include <linux/v4l2-ext/v4l2-controls-ext.h>

#include <media/v4l2-ctrls.h>
#include <media/v4l2-device.h>
#include <media/v4l2-event.h>
#include <media/v4l2-ioctl.h>
#include <media/videobuf2-v4l2.h>

#include "include/vdec_kapi.h"
#include "include/vo_kapi.h"

#include "fwload.h"

#include "hma_alloc.h"
#include "ipc.h"
#include "ipc_vdec.h"
#include "local/ipc_local_common.h"
#include "local/proc.h"
#include "call.h"

#include "log.h"
#include "local/v4l2_vdec.h"

logm_define(v4l2_vdo, log_level_noti);

#define V4L2_VDO_MINOR_NUMBER 27
#define V4L2_VDO_GP_MINOR_NUMBER 27
#define V4L2_VDO_MAIN_MINOR_NUMBER 28
#define VDO_VDEC_MAX_COUNT 4
#define VDO_VDEC_INVALID (-1)

/*
	minor number 27: gp
	minor number 28: main
	minor number 29: sub
*/
#define GAV_OUTPUT_PORT 3

extern struct ipc *ipc;

struct vdo_fh {
	struct v4l2_fh fh;
	struct vdec_priv *vdo_priv;
};

extern void v4l2_vdec_set_vdo(int vdec, int vdo);

#define V4L2_CID_EXT(id)                                                       \
	{                                                                          \
		V4L2_CID_EXT_##id, #id                                                 \
	}

static const struct str_table _v4l2_vdec_ext[] = {
	{ 0, "UNKNOWN" },
	V4L2_CID_EXT(VDEC_VTP_PORT),
	V4L2_CID_EXT(VDO_VDEC_PORT),
	V4L2_CID_EXT(VDO_VDEC_CONNECTING),
	V4L2_CID_EXT(VDO_VDEC_DISCONNECTING),
};

static const char *ctrl_id_to_str(int id)
{
	int i;

	for (i = 0; i < sizeof(_v4l2_vdec_ext) / sizeof(_v4l2_vdec_ext[0]); i++) {
		if (_v4l2_vdec_ext[i].id == id)
			return _v4l2_vdec_ext[i].name;
	}
	return _v4l2_vdec_ext[0].name;
}

static int vo_ioctl_ipc(struct vdec_priv *p, unsigned int cmd,
						unsigned long arg)
{
	int ret, call_ret;
	int dir;
	unsigned int *data;

	logm_trace(v4l2_vdo, "vo:%x, cmd = %08x (nr=%d)\n", p->vo, cmd,
			   _IOC_NR(cmd));

	if (_IOC_TYPE(cmd) != VO_TYPE) {
		logm_warning(v4l2_vdo, "invalid type. %x(%x)\n", cmd, _IOC_TYPE(cmd));
		return -ENOIOCTLCMD;
	}

	dir = IPC_CALL_DATA_DIR_WR;
	data = kcalloc(8 + _IOC_SIZE(cmd), 1, GFP_KERNEL);
	if (!data) {
		logm_warning(v4l2_vdo, "kcalloc failed for ipc argument\n");
		return -ENOMEM;
	}

	data[0] = cmd;
	data[1] = (unsigned int)arg;
	if (_IOC_SIZE(cmd) > 0) {
		if (_IOC_DIR(cmd) & _IOC_WRITE)
			memcpy(data + 2, (void *)arg, _IOC_SIZE(cmd));
		else
			memset(data + 2, 0, _IOC_SIZE(cmd));

		if (_IOC_DIR(cmd) & _IOC_READ)
			dir |= IPC_CALL_DATA_DIR_RD;
	}

	/* call IPC */
	ret = 0;
	call_ret = ipc_call(ipc, p->vo, ipc_vo_ioctl, (char *)data,
						8 + _IOC_SIZE(cmd), dir, &ret);
	if (call_ret < 0) {
		logm_error(v4l2_vdo, "call failed\n");
		ret = call_ret;
		goto done;
	}

	/* copy the argument */
	if (_IOC_SIZE(cmd) > 0 && (_IOC_DIR(cmd) & _IOC_READ)) {
		if (copy_to_user((void *)arg, data + 2, _IOC_SIZE(cmd))) {
			logm_warning(v4l2_vdo, "vo:%x, copy_to_user failed\n", p->vo);
			ret = -EFAULT;
			goto done;
		}
	}
done:
	kfree(data);

	return ret;
}

static int v4l2_vdo_fh_open(struct file *flie)
{
	int ret = 0;
	struct vdec_priv *p;
	struct vdo_fh *fh;

	logm_info(v4l2_vdo, "open...\n");

	fh = kzalloc(sizeof(struct vdo_fh), GFP_KERNEL);
	if (!fh) {
		logm_error(v4l2_vdo, "allocation of file handle failed \n");
		ret = -ENOMEM;
		return ret;
	}

	v4l2_fh_init(&fh->fh, video_devdata(flie));
	p = new_priv();
	if (!p) {
		logm_error(v4l2_vdo, "allocation of vdo priv falied\n");
		ret = -ENOMEM;
		goto fail_fh;
	}

	p->vdec_video_dev = video_devdata(flie);
	fh->vdo_priv = p;
	flie->private_data = fh;
	v4l2_fh_add(&fh->fh);

	logm_info(v4l2_vdo, "open done\n");
	return ret;
fail_fh:
	kfree(fh);
	return ret;
}

static int v4l2_vdo_fh_release(struct file *flie)
{
	int ret = 0;
	struct vdo_fh *fh = flie->private_data;
	struct vdec_priv *p = fh->vdo_priv;

	logm_info(v4l2_vdo, "close vdo:%x\n", p->vdec);

	del_priv(p);
	v4l2_fh_release(flie);
	return ret;
}

static int vdo_info[VDO_VDEC_MAX_COUNT] = { -1, -1, -1, -1 };

static int v4l2_vdo_vidioc_s_ctrl(struct file *file, void *__fh,
								  struct v4l2_control *a)
{
	int ret = 0;
	struct vdo_fh *fh = __fh;
	struct vdec_priv *p = fh->vdo_priv;

	logm_debug(v4l2_vdo, "vdo: %x, id 0x%x (%s), value %d\n", p->vdec, a->id,
			   ctrl_id_to_str(a->id), a->value);

	switch (a->id) {
	case V4L2_CID_EXT_VDO_VDEC_PORT: {
		int call_ret;
		int deid = 0;
		struct vo_output_port vo_port;

		vo_port.wid = p->vdec_video_dev->num - V4L2_VDO_MAIN_MINOR_NUMBER;
		if (p->vdec_video_dev->num == V4L2_VDO_GP_MINOR_NUMBER)
			vo_port.wid = GAV_OUTPUT_PORT;

		// disconnect
		if (a->value == -1) {
			vo_port.connect = 0;
			deid = vdo_info[vo_port.wid];
		} else {
			vo_port.connect = 1;
			deid = a->value;
			vdo_info[vo_port.wid] = deid;
		}
		logm_noti(v4l2_vdo, "value %d(deid %d), vdo %d\n", a->value, deid,
				  vo_port.wid);

		call_ret = ipc_call(ipc, 0, ipc_vo_open, NULL, 0, 0, &ret);
		if (call_ret < 0)
			logm_error(v4l2_vdo, "ipc_vo_open: call failed\n");

		p->vo = ret;
		p->vo_poll = POLLOUT;
		logm_info(v4l2_vdo, "vo:%x, open.\n", p->vo);
		if (!p->vo) {
			logm_warning(v4l2_vdo, "vo, open failed\n");
			return -EIO;
		}

		if (deid == VDO_VDEC_INVALID || deid >= VDO_VDEC_MAX_COUNT) {
			logm_error(v4l2_vdo, "deid is error: deid: %d, wid %d, \n", deid,
					   vo_port.wid);
			return -EIO;
		}

		if (vo_port.connect)
			v4l2_vdec_set_vdo(deid, vo_port.wid);
		else
			v4l2_vdec_set_vdo(deid, -1);

		ret = vo_ioctl_ipc(p, VO_SET_DE_ID, deid);
		if (ret < 0)
			logm_error(v4l2_vdo, "fh:%p, deid ipc failed\n", fh);

		ret = vo_ioctl_ipc(p, VO_SET_OUTPUT_PORT, (unsigned long)&vo_port);
		if (ret < 0)
			logm_error(v4l2_vdo, "fh:%p, port ipc failed\n", fh);

		call_ret = ipc_call(ipc, p->vo, ipc_vo_close, NULL, 0, 0, &ret);
		if (call_ret < 0)
			logm_error(v4l2_vdo, "ipc_vo_close: call failed\n");
		break;
	}

	default:
		ret = -EINVAL;
		break;
	}

	return ret;
}

static int v4l2_vdo_vidioc_g_ctrl(struct file *file, void *__fh,
								  struct v4l2_control *a)
{
	int ret = 0;
	struct vdo_fh *fh = __fh;

	logm_debug(v4l2_vdo, "vdo fh:%p, id 0x%x (%s)\n", fh, a->id,
			   ctrl_id_to_str(a->id));

	switch (a->id) {
	case V4L2_CID_EXT_VDO_VDEC_PORT: {
		struct vdec_priv *p = fh->vdo_priv;
		struct vo_output_port vo_port;

		vo_port.wid = p->vdec_video_dev->num - V4L2_VDO_MAIN_MINOR_NUMBER;
		if (p->vdec_video_dev->num == V4L2_VDO_GP_MINOR_NUMBER)
			vo_port.wid = GAV_OUTPUT_PORT;

		if (vo_port.wid < VDO_VDEC_MAX_COUNT)
			a->value = vdo_info[vo_port.wid];

		logm_noti(v4l2_vdo, "vdo value %d, vdo %d\n", a->value, vo_port.wid);
		break;
	}

	default:
		ret = -EINVAL;
		break;
	}

	return 0;
}

static int vdo_connect(struct vdo_fh *fh, int deid, struct vo_output_port *port)
{
	int ret = 0, call_ret = 0;
	struct vdec_priv *p = fh->vdo_priv;

	call_ret = ipc_call(ipc, 0, ipc_vo_open, NULL, 0, 0, &ret);
	if (call_ret < 0) {
		logm_error(v4l2_vdo, "fh:%p, open ipc failed\n", fh);
		return -ENODEV;
	}

	p->vo = ret;
	p->vo_poll = POLLOUT;
	logm_info(v4l2_vdo, "vo:%x, open.\n", p->vo);
	if (!p->vo) {
		logm_error(v4l2_vdo, "fh:%p, open failed\n", fh);
		;
		return -ENODEV;
	}

	ret = vo_ioctl_ipc(p, VO_SET_DE_ID, deid);
	if (ret < 0)
		logm_error(v4l2_vdo, "fh:%p, deid ipc failed\n", fh);

	ret = vo_ioctl_ipc(p, VO_SET_OUTPUT_PORT, (unsigned long)port);
	if (ret < 0)
		logm_error(v4l2_vdo, "fh:%p, port ipc failed\n", fh);

	call_ret = ipc_call(ipc, p->vo, ipc_vo_close, NULL, 0, 0, &ret);
	if (call_ret < 0)
		logm_error(v4l2_vdo, "call failed\n");

	return ret;
}

static int set_vdo_ext_ctrls(struct v4l2_ext_control *ctrl, struct vdo_fh *fh)
{
	int ret = 0, deid = 0;
	struct vdec_priv *p = fh->vdo_priv;
	struct v4l2_ext_vdec_vdo_connection connection;
	struct vo_output_port vo_port;

	if (!p) {
		logm_error(v4l2_vdo, "vdo: fh:%p, no dev\n", fh);
		return -ENODEV;
	}

	if (ctrl->id == V4L2_CID_EXT_VDO_VDEC_CONNECTING ||
		ctrl->id == V4L2_CID_EXT_VDO_VDEC_DISCONNECTING) {
		if (copy_from_user(&connection, (void __user *)ctrl->ptr,
						   sizeof(struct v4l2_ext_vdec_vdo_connection))) {
			logm_error(v4l2_vdo, "copy_from_user failed\n");
			return -EIO;
		}

		vo_port.wid = connection.vdo_port;
		deid = connection.vdec_port;

		if (vo_port.wid == VDO_VDEC_INVALID || vo_port.wid >= VDO_VDEC_MAX_COUNT) {
			logm_error(v4l2_vdo, "vdo_port is invalid: vdec_port: %d, vdo_port %d, \n", deid,
					   vo_port.wid);
			return -EIO;
		}
	}

	switch (ctrl->id) {
	case V4L2_CID_EXT_VDO_VDEC_CONNECTING: {
		logm_noti(v4l2_vdo, "fh:%p, %d -> %d connect\n", fh, deid, vo_port.wid);

		vo_port.connect = 1;
		ret = vdo_connect(fh, deid, &vo_port);
		v4l2_vdec_set_vdo(deid, vo_port.wid);
		vdo_info[vo_port.wid] = deid;
		break;
	}

	case V4L2_CID_EXT_VDO_VDEC_DISCONNECTING: {
		deid = vdo_info[vo_port.wid];
		logm_noti(v4l2_vdo, "fh:%p, %d -> %d disconnect\n", fh, deid,
				  vo_port.wid);

		vo_port.connect = 0;
		ret = vdo_connect(fh, deid, &vo_port);
		v4l2_vdec_set_vdo(deid, -1);
		break;
	}

	default:
		return -EINVAL;
	}

	return ret;
}

static int v4l2_vdo_vidioc_s_ext_ctrls(struct file *file, void *__fh,
									   struct v4l2_ext_controls *a)
{
	int i, ret = 0;
	struct vdo_fh *fh = __fh;

	logm_debug(v4l2_vdo, "vdo: fh:%p, count:%d\n", fh, a->count);

	for (i = 0; i < a->count; i++) {
		struct v4l2_ext_control *ctrl = a->controls + i;

		logm_info(v4l2_vdo, "fh:%p, id 0x%x (%s)\n", fh, ctrl->id,
				  ctrl_id_to_str(ctrl->id));

		ret = set_vdo_ext_ctrls(ctrl, fh);
		if (ret) {
			a->error_idx = i;
			logm_error(v4l2_vdo, "fh:%p, error_idx:%d (%s)\n", fh, a->error_idx,
					   ctrl_id_to_str(ctrl->id));
			break;
		}
	}
	return ret;
}

static int v4l2_vdo_vidioc_g_ext_ctrls(struct file *file, void *__fh,
									   struct v4l2_ext_controls *a)
{
	return 0;
}

static unsigned int v4l2_vdo_poll(struct file *file, poll_table *wait)
{
	struct vdo_fh *fh = (struct vdo_fh *)file->private_data;
	struct vdec_priv *p = fh->vdo_priv;

	int ret = 0;
	unsigned long req_events = poll_requested_events(wait);

	logm_trace(v4l2_vdo, "vdo %x, req_events 0x%lx\n", p->vdec, req_events);
	poll_wait(file, &fh->fh.wait, wait);

	if (v4l2_event_pending(&fh->fh))
		ret |= POLLPRI;

	return ret;
}

struct v4l2_file_operations v4l2_vdo_fops = {
	.owner = THIS_MODULE,
	.open = v4l2_vdo_fh_open,
	.release = v4l2_vdo_fh_release,
	.unlocked_ioctl = video_ioctl2,
	.poll = v4l2_vdo_poll,
};

struct v4l2_ioctl_ops v4l2_vdo_ioctl_ops = {
	.vidioc_s_ctrl = v4l2_vdo_vidioc_s_ctrl,
	.vidioc_g_ctrl = v4l2_vdo_vidioc_g_ctrl,
	.vidioc_s_ext_ctrls = v4l2_vdo_vidioc_s_ext_ctrls,
	.vidioc_g_ext_ctrls = v4l2_vdo_vidioc_g_ext_ctrls,
};

int v4l2_vdo_device_init(struct v4l2_vdec *vdec)
{
	int ret = 0, i;

	for (i = 0; i < MAX_VDO_NUM; i++) {
		vdec->vdo_vdev[i] = video_device_alloc();
		if (!vdec->vdo_vdev[i]) {
			logm_error(v4l2_vdo, "vdo: video_device_alloc fail\n");
			ret = -ENOMEM;
			goto fail;
		}

		video_set_drvdata(vdec->vdo_vdev[i], vdec);

		vdec->vdo_vdev[i]->release = video_device_release;
		vdec->vdo_vdev[i]->fops = &v4l2_vdo_fops;
		vdec->vdo_vdev[i]->ioctl_ops = &v4l2_vdo_ioctl_ops;
		vdec->vdo_vdev[i]->v4l2_dev = &vdec->v4l2_vdec_dev;
		vdec->vdo_vdev[i]->vfl_dir = VFL_TYPE_GRABBER;

		sprintf(vdec->vdo_vdev[i]->name, "v4l2_vdo%d", i);
		ret = video_register_device(vdec->vdo_vdev[i], VFL_TYPE_GRABBER,
									V4L2_VDO_MINOR_NUMBER + i);
		if (ret) {
			logm_error(v4l2_vdo, "vdo: video_register_device fail\n");
			goto fail;
		}

		logm_info(v4l2_vdo, "vdo: %s device registered as /dev/video%d\n",
				  vdec->vdo_vdev[i]->name, vdec->vdo_vdev[i]->num);
	}

	return ret;

fail:
	for (i = 0; i < MAX_VDO_NUM; i++) {
		if (vdec->vdo_vdev[i])
			kfree(vdec->vdo_vdev[i]);
	}

	return ret;
}
