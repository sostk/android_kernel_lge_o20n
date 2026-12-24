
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

#include <asm/cacheflush.h>

#include "include/vdec_kapi.h"
#include "include/vo_kapi.h"

#include "fwload.h"

#include "hma_alloc.h"
#include "ipc.h"
#include "ipc_vdec.h"
#include "call.h"
#include "local/ipc_local_common.h"
#include "local/proc.h"

//#define LOG_PRINTK
#include "log.h"

extern struct ipc *ipc;

static int vo_open(struct inode *inode, struct file *filp)
{
	int ret, call_ret;
	struct vdec_priv *p;

	logm_info(vod, "vo:xxxxxxxx, open...\n");

	p = new_priv();
	if (!p)
		return -ENOMEM;
	filp->private_data = p;

	/* open vdec */
	ret = 0;
	call_ret = ipc_call(ipc, 0, ipc_vo_open, NULL, 0, 0, &ret);
	if (call_ret < 0) {
		logm_error(vod, "call failed\n");
		del_priv(p);
		return call_ret;
	}
	p->vo = ret;
	p->vo_poll = POLLOUT;
	logm_info(vod, "vo:%x, open.\n", p->vo);
	if (!p->vo) {
		logm_warning(vod, "vo:xxxxxxxx, open failed\n");
		del_priv(p);
		return -EIO;
	}

	add_priv_list(p);

	lproc_vout_make(p);

	return 0;
}

static int vo_close(struct inode *inode, struct file *file)
{
	int ret, call_ret;
	struct vdec_priv *p = file->private_data;

	logm_info(vod, "vo:%x, close\n", p->vo);

	lproc_vout_rm(p);

	ret = 0;
	call_ret = ipc_call(ipc, p->vo, ipc_vo_close, NULL, 0, 0, &ret);

	del_priv_list(p);
	del_priv(p);

	if (call_ret < 0) {
		logm_error(vod, "call failed\n");
		return call_ret;
	}

	return 0;
}

static long vo_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	struct vdec_priv *p = file->private_data;
	int ret, call_ret;
	int dir;
	unsigned int *data;

	logm_trace(vod, "vo:%x, cmd = %08x (nr=%d)\n", p->vo, cmd, _IOC_NR(cmd));

	if (_IOC_TYPE(cmd) != VO_TYPE) {
		logm_warning(vod, "invalid type. %x(%x)\n", cmd, _IOC_TYPE(cmd));
		return -ENOIOCTLCMD;
	}

	dir = IPC_CALL_DATA_DIR_WR;
	data = kcalloc(8 + _IOC_SIZE(cmd), 1, GFP_KERNEL);
	if (!data) {
		logm_warning(vod, "kcalloc failed for ipc argument\n");
		return -ENOMEM;
	}
	data[0] = cmd;
	data[1] = (unsigned int)arg;
	if (_IOC_SIZE(cmd) > 0) {
		if (_IOC_DIR(cmd) & _IOC_WRITE) {
			if (copy_from_user(data + 2, (void *)arg, _IOC_SIZE(cmd))) {
				logm_warning(vod, "vo:%x, copy_from_user failed\n", p->vo);
				ret = -EFAULT;
				goto done;
			}
		} else
			memset(data + 2, 0, _IOC_SIZE(cmd));

		if (_IOC_DIR(cmd) & _IOC_READ)
			dir |= IPC_CALL_DATA_DIR_RD;
	}

	/* call IPC */
	ret = 0;
	call_ret = ipc_call(ipc, p->vo, ipc_vo_ioctl, (char *)data,
						8 + _IOC_SIZE(cmd), dir, &ret);
	if (call_ret < 0) {
		logm_error(vod, "call failed\n");

		ret = call_ret;
		goto done;
	}

	/* copy the argument */
	if (_IOC_SIZE(cmd) > 0 && _IOC_DIR(cmd) & _IOC_READ) {
		if (copy_to_user((void *)arg, data + 2, _IOC_SIZE(cmd))) {
			logm_warning(vod, "vo:%x, copy_to_user failed\n", p->vo);
			ret = -EFAULT;
			goto done;
		}
	}

done:
	kfree(data);

	return ret;
}

#ifdef CONFIG_COMPAT
static long vo_compat_ioctl(struct file *file, unsigned int cmd,
							unsigned long arg)
{
	long ret;

	ret = vo_ioctl(file, cmd, arg);

	return ret;
}
#endif

static unsigned int vo_poll(struct file *file, struct poll_table_struct *pt)
{
	int ret = 0;
	struct vdec_priv *p = file->private_data;

	poll_wait(file, &p->vo_poll_wq, pt);

	if (p->vo_poll & POLLIN)
		ret |= POLLIN;
	if (p->vo_poll & POLLOUT)
		ret |= POLLOUT;
	if (p->vo_poll & POLLERR)
		ret |= POLLERR;

	return ret;
}

//static struct file_operations vo_fops =
struct file_operations vo_fops = {
	.open = vo_open,
	.release = vo_close,
	.unlocked_ioctl = vo_ioctl,
#ifdef CONFIG_COMPAT
	.compat_ioctl = vo_compat_ioctl,
#endif
	.poll = vo_poll,
};
