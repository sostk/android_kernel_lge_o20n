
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

#include "decoder.h"
#include "vo.h"

#include "ipc.h"
#include "ipc_vdec.h"
#include "ipc_util.h"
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

static LIST_HEAD(handle_list);
static DEFINE_SPINLOCK(handle_list_lock);

struct handle *search_handle_locked(vdec_t *d, vo_t *o)
{
	struct list_head *now;
	struct handle *h = NULL;

	list_for_each (now, &handle_list) {
		h = container_of(now, struct handle, list);
		if (d && h->dec == d)
			break;

		if (o && h->out == o)
			break;
	}

	if (now == &handle_list) {
		log_warning("unknown decoder instance. %p\n", d);
		return NULL;
	}

	return h;
}

struct handle *new_handle(void)
{
	struct handle *h;
	unsigned long flag;

	h = kcalloc(1, sizeof(struct handle), GFP_KERNEL);
	if (!h) {
		log_error("no mem for vdec priv\n");
		return NULL;
	}

	INIT_LIST_HEAD(&h->list);
	h->dec_poll = POLLOUT;
	spin_lock_init(&h->dec_poll_lock);

	spin_lock_irqsave(&handle_list_lock, flag);
	list_add(&h->list, &handle_list);
	spin_unlock_irqrestore(&handle_list_lock, flag);

	return h;
}

int del_handle(vdec_t *d, vo_t *o)
{
	struct handle *h;
	unsigned long flag;

	spin_lock_irqsave(&handle_list_lock, flag);
	h = search_handle_locked(d, o);
	if (!h) {
		spin_unlock_irqrestore(&handle_list_lock, flag);
		log_warning("unknown decoder instance, %p, for close.\n", d);
		return -1;
	}
	list_del(&h->list);
	spin_unlock_irqrestore(&handle_list_lock, flag);
	kfree(h);

	return 0;
}

struct handle *search_handle(vdec_t *d, vo_t *o)
{
	struct list_head *now;
	struct handle *h = NULL;
	unsigned long flag;

	spin_lock_irqsave(&handle_list_lock, flag);

	list_for_each (now, &handle_list) {
		h = container_of(now, struct handle, list);

		if (d && h->dec == d)
			break;

		if (o && h->out == o)
			break;
	}

	if (now == &handle_list) {
		log_noti("unknown decoder instance. %p, %p\n", d, o);
		spin_unlock_irqrestore(&handle_list_lock, flag);
		return NULL;
	}

	spin_unlock_irqrestore(&handle_list_lock, flag);

	return h;
}
