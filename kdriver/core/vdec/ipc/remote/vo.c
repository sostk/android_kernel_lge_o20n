
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/sched.h>
#include <linux/wait.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/list.h>
#include <linux/slab.h>
#include <linux/poll.h>
#include <linux/dma-mapping.h>
#include <linux/proc_fs.h>

#include "ves/ves_cpb.h"
#include "ves/ves_auib.h"
#include "decoder.h"
#include "vo.h"

#include "ipc.h"
#include "ipc_vdec.h"
#include "ipc_remote_common.h"

#include "log.h"

#include "include/lxipc.h"

#define log_error(format, args...) logm_error(ipc_vinf, format, ##args)
#define log_warning(format, args...) logm_warning(ipc_vinf, format, ##args)
#define log_noti(format, args...) logm_noti(ipc_vinf, format, ##args)
#define log_info(format, args...) logm_info(ipc_vinf, format, ##args)
#define log_debug(format, args...) logm_debug(ipc_vinf, format, ##args)
#define log_trace(format, args...) logm_trace(ipc_vinf, format, ##args)
#define log_user1(format, args...) logm_user(ipc_vinf, 1, format, ##args)
#define log_user2(format, args...) logm_user(ipc_vinf, 2, format, ##args)
#define log_user3(format, args...) logm_user(ipc_vinf, 3, format, ##args)
#define log_enabled(level) logm_enabled(ipc_vinf, level)

extern struct ipc *vdec_ipc;

int ipc_vo_update_poll(struct handle *h, vo_t *o, int noirq)
{
	int poll;
	unsigned long flag;

	if (!h) {
		h = search_handle(NULL, o);
		if (h == NULL)
			return -1;
	}

	spin_lock_irqsave(&h->out_poll_lock, flag);
	poll = vo_poll(o, NULL, NULL);

	if (poll != h->out_poll) {
		log_debug("set output poll. %x->%x(%s%s%s%s%s)\n", h->out_poll, poll,
				  (poll & POLLIN) ? "IN" : "",
				  (poll & POLLIN) && (poll & POLLOUT) ? "," : "",
				  (poll & POLLOUT) ? "OUT" : "",
				  (poll & POLLOUT) && (poll & POLLERR) ? "," : "",
				  (poll & POLLERR) ? "ERR" : "");
		if (noirq)
			ipc_send_noirq(vdec_ipc, ipc_vdec_type_poll_vo, (uint32_t)o, poll,
						   0, NULL);
		else
			ipc_send(vdec_ipc, ipc_vdec_type_poll_vo, (uint32_t)o, poll, 0,
					 NULL);
		h->out_poll = poll;
	}
	spin_unlock_irqrestore(&h->out_poll_lock, flag);

	return 0;
}

int ipc_vo_open(unsigned int *priv, unsigned int *arg, int size)
{
	vo_t *o;

	log_info("vo open()\n");
	o = vo_open();
	if (o) {
		struct handle *h;

		h = new_handle();
		if (h == NULL) {
			vo_release(o);
			return -ENOMEM;
		}

		h->out = o;
	}

	return (int)o;
}

int ipc_vo_close(unsigned int *priv, unsigned int *arg, int size)
{
	vo_t *o = (void *)priv;

	if (del_handle(NULL, o) < 0) {
		log_error("vo close() failed for %p\n", o);
		return -EIO;
	}

	log_info("vo close()\n");
	return vo_release(o);
}

static int _ipc_vo_ioctl(struct handle *h, unsigned int cmd, unsigned long arg)
{
	vo_t *o = h->out;
	int ret;
	//union ioctl_args *a = (void*)arg;

	log_debug("vo ioctl(%p, %x, %lx)\n", o, cmd, arg);

	ret = vo_ioctl(o, cmd, arg, 0);

	log_debug("vo ioctl(%p, %x, %lx) = %d\n", o, cmd, arg, ret);

	switch (cmd) {
		/* update poll status */
	case VO_GET_INFO:
	case VO_WRITE_PICTURE:
	case VO_SET_QUEUE_SIZE:
		ipc_vo_update_poll(h, h->out, 1);
		break;

	default:
		break;
	}

	return ret;
}

int ipc_vo_ioctl(unsigned int *priv, unsigned int *arg, int size)
{
	vo_t *o = (void *)priv;
	struct handle *h = NULL;

	unsigned int ioctl_cmd = arg[0];
	unsigned long ioctl_arg = (unsigned long)arg[1];

	h = search_handle(NULL, o);
	if (h == NULL) {
		return -EIO;
	}

	if (_IOC_SIZE(ioctl_cmd) > 0)
		ioctl_arg = (unsigned long)(arg + 2);

	return _ipc_vo_ioctl(h, ioctl_cmd, ioctl_arg);
}
