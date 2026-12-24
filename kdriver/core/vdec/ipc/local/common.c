#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/sched.h>
#include <linux/wait.h>
#include <linux/init.h>
#include <linux/mm.h>
#include <linux/slab.h>
#include <linux/poll.h>
#include <linux/uaccess.h>
#include <linux/io.h>

#include "ipc.h"
#include "ipc_vdec.h"
#include "ipc_local_common.h"

//#define LOG_PRINTK
#include "log.h"

static LIST_HEAD(vdec_priv_list);
static DEFINE_SPINLOCK(vdec_priv_list_lock);

struct vdec_priv *new_priv(void)
{
	struct vdec_priv *p;

	p = kcalloc(1, sizeof(struct vdec_priv), GFP_KERNEL);
	if (!p) {
		logm_warning(ipc_vdummy, "no mem for vdec priv\n");
		return NULL;
	}
	INIT_LIST_HEAD(&p->list);
	init_waitqueue_head(&p->vdec_poll_wq);
	init_waitqueue_head(&p->vo_poll_wq);

	return p;
}

void del_priv(struct vdec_priv *p)
{
	if (p == NULL)
		return;

	kfree(p);

	return;
}

void add_priv_list(struct vdec_priv *p)
{
	unsigned long flag;

	if (p == NULL)
		return;

	spin_lock_irqsave(&vdec_priv_list_lock, flag);
	list_add(&p->list, &vdec_priv_list);
	spin_unlock_irqrestore(&vdec_priv_list_lock, flag);

	return;
}

void del_priv_list(struct vdec_priv *p)
{
	unsigned long flag;

	if (p == NULL)
		return;

	spin_lock_irqsave(&vdec_priv_list_lock, flag);
	list_del(&p->list);
	spin_unlock_irqrestore(&vdec_priv_list_lock, flag);

	return;
}

void wake_up_all_priv_list(void)
{
	unsigned long flag;
	struct list_head *now;

	/* wake up all polling process */
	spin_lock_irqsave(&vdec_priv_list_lock, flag);
	list_for_each (now, &vdec_priv_list) {
		struct vdec_priv *p = container_of(now, struct vdec_priv, list);

		if (p->vdec) {
			p->vdec_poll = POLLIN;
			wake_up_all(&p->vdec_poll_wq);
		}
		if (p->vo) {
			p->vo_poll = POLLIN;
			wake_up_all(&p->vo_poll_wq);
		}
	}
	spin_unlock_irqrestore(&vdec_priv_list_lock, flag);

	return;
}

struct vdec_priv *query_priv_list(uint32_t vdec)
{
	unsigned long flag;
	struct list_head *now;
	struct vdec_priv *p = NULL;

	/* vdec, vo driver actions */
	spin_lock_irqsave(&vdec_priv_list_lock, flag);
	list_for_each (now, &vdec_priv_list) {
		p = container_of(now, struct vdec_priv, list);
		if (p->vdec == vdec)
			break;
		if (p->vo == vdec)
			break;
	}
	spin_unlock_irqrestore(&vdec_priv_list_lock, flag);

	if (now == &vdec_priv_list) {
		//logm_warning (ipc_vdummy, "unknown vdec or vo instance. %x\n", vdec);
		return NULL;
	}

	return p;
}

int empty_priv_list(void)
{
	struct list_head *now;

	if (list_empty(&vdec_priv_list))
		return 1;

	printk(KERN_ERR "vdec: There are active connections to vdec MCU.\n");
	list_for_each (now, &vdec_priv_list) {
		struct vdec_priv *p = container_of(now, struct vdec_priv, list);

		printk(KERN_ERR "vdec: vdec(%08x), vo(%08x)\n", p->vdec, p->vo);
	}

	return 0;
}
