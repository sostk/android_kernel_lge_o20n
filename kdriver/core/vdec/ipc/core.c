#include <linux/module.h>
#include <linux/device.h>
#include <linux/sched.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/interrupt.h>
#include <linux/kmsg_dump.h>
#include <linux/sizes.h>
#ifdef __XTENSA__
#include <linux/pci.h>
#include <linux/dma-mapping.h>
#endif

#include "hma_alloc.h"
#include "ipc_core.h"
#include "ipc_util.h"
#include "uart.h"

//#define LOG_PRINTK
#include "log.h"

logm_define(ipc, log_level_warning);
logm_define(ipc_pipe, log_level_warning);

#include "ipc.h"

static int emergency;
static int message_logm;
static int timer_expires = HZ;
module_param_named(ipc_message_logm, message_logm, int, 0644);
module_param_named(ipc_timer_expires, timer_expires, int, 0644);
#if 0 //!defined (CHIP_NAME_m19) && defined (__XTENSA__)
static struct dev dev_dram __attribute__((section(".dram0_bss.bss")));
#endif

#ifndef __XTENSA__
static struct working log_work;

#define MAX_TASKLET_QUEUE 8
static unsigned int rd_idx;
static unsigned int wr_idx;
static struct q_argument ipc_tasklet_arg[MAX_TASKLET_QUEUE];
static struct dev *ipc_dev;
static void ipc_tasklet_func(unsigned long data);
static DECLARE_TASKLET(ipc_tasklet, ipc_tasklet_func, 0);
static DEFINE_SPINLOCK(ipc_tasklet_lock);
#endif

#ifdef __XTENSA__
#define cache_sync(p, s, d) consistent_sync(p, s, d)
//#define cache_sync(p,s,d)	do{}while(0)
#else
#define cache_sync(p, s, d)                                                    \
	do {                                                                       \
	} while (0)
#endif

static int queued_arguments(volatile struct queue *q)
{
	int ret;

	ret = q->head - q->tail;
	if (ret < 0)
		ret += q->size;

	return ret;
}

static int empty_arguments(volatile struct queue *q)
{
	int ret;

	ret = q->tail - q->head;
	if (ret <= 0)
		ret += q->size;

	return ret;
}

int ipc_send_noirq(struct ipc *ipc, uint32_t type, uint32_t target_number,
				   uint32_t offs, uint32_t size, uint32_t *ipc_number)
{
	struct dev *dev = container_of(ipc, struct dev, ipc);
	volatile struct q_argument arg;
	volatile struct q_argument *arg_queue;
	int head;
	unsigned long flag;
	int ret = 0;

	spin_lock_irqsave(&dev->send_head_lock, flag);

	if (unlikely(dev->halt)) {
		logm_warning(ipc, "dev:%s, halted. ignore\n", ipc->name);
		spin_unlock_irqrestore(&dev->send_head_lock, flag);
		return -EINVAL;
	}

	/* setup argument */
	memset_io((void *)&arg, 0, sizeof(arg));
	arg.ipc_number = dev->ipc_count++;
	arg.type = type;
	arg.target_number = target_number;
	arg.size = size;
	arg.offs = offs;
	logm_debug(ipc, "dev:%s, number%d, type:%s, %d(%d), head %d\n", ipc->name,
			   arg.ipc_number, ipc_type_name(arg.type), arg.offs, arg.size,
			   dev->send_queue->head);

	/* copy the argument to send_queue */
	arg_queue = (struct q_argument *)(ipc->queue_base + dev->send_queue->addr);
	head = dev->send_queue->head;
#if 0
	arg_queue[head] = arg;
#else
	memcpy((void *)&arg_queue[head], (void *)&arg, sizeof(struct q_argument));
#endif

	wmb();

	cache_sync((void *)&arg_queue[head], sizeof(struct q_argument),
			   PCI_DMA_TODEVICE);

	head++;
	head %= dev->send_queue->size;
	if (unlikely(emergency)) {
		while (head == dev->send_queue->tail)
			;

		dev->send_queue->head = head;
	} else {
		if (head == dev->send_queue->tail) {
			logm_error(ipc, "send queue full. tail:%d, head:%d\n",
					   dev->send_queue->tail, head);
			ret = -EBUSY;
		} else
			dev->send_queue->head = head;
	}

	spin_unlock_irqrestore(&dev->send_head_lock, flag);

	if (ipc_number)
		*ipc_number = arg.ipc_number;

	return ret;
}

int ipc_send(struct ipc *ipc, uint32_t type, uint32_t target_number,
			 uint32_t offs, uint32_t size, uint32_t *ipc_number)
{
	int ret;

	ret = ipc_send_noirq(ipc, type, target_number, offs, size, ipc_number);
	if (ret == -EINVAL)
		return ret;

	/* send irq */
	ipc->irq_send(ipc);

	return ret;
}

int ipc_send_ioctl(struct ipc *ipc, unsigned int cmd, unsigned long arg)
{
	ipc_send(ipc, type_ioctl, cmd, arg, 0, NULL);

	return 0;
}

/* Function call to IPC. Argument data must be inside of ipc->arg_base memory.
 */
static int _call(struct ipc *ipc, void *data, int size, int priority)
{
	struct dev *dev = container_of(ipc, struct dev, ipc);
	int ret;
	struct waiting wait;
	unsigned long flag;
	int offs;

	offs = data - ipc->arg_base;

	logm_debug(ipc, "dev:%s, call, offs %d(%d)\n", ipc->name, offs, size);

	memset(&wait, 0, sizeof(wait));
	init_waitqueue_head(&wait.waiting_wq);

	/* lock send queue */
	mutex_lock(&dev->send_queue_lock);
	logm_trace(ipc, "dev:%s\n", ipc->name);

	ret = wait_event_interruptible(dev->connection_changed,
								   (empty_arguments(dev->send_queue) > 1));
	logm_trace(ipc, "dev:%s\n", ipc->name);
	if (ret < 0) {
		logm_info(ipc, "dev:%s, signaled? %d\n", ipc->name, ret);
		mutex_unlock(&dev->send_queue_lock);
		return ret;
	}

	/* add to waiting list */
	spin_lock_irqsave(&dev->wait_list_lock, flag);
	list_add(&wait.list, &dev->wait_list_head);
#ifndef __XTENSA__
	ipc_send(ipc, type_new, 0, offs, size, &wait.ipc_number);
#else
	if (priority)
		ipc_send(ipc, type_new_high_priority, 0, offs, size, &wait.ipc_number);
	else
		ipc_send(ipc, type_new, 0, offs, size, &wait.ipc_number);
#endif
	spin_unlock_irqrestore(&dev->wait_list_lock, flag);

	mutex_unlock(&dev->send_queue_lock);

	/* wait IPC returns */
	ret = wait_event_interruptible(wait.waiting_wq, wait.got_return);
	logm_trace(ipc, "dev:%s, ret %d\n", ipc->name, ret);
	if (ret < 0) {
		logm_info(ipc, "dev:%s, signaled? %d\n", ipc->name, ret);

		mutex_lock(&dev->send_queue_lock);
		logm_trace(ipc, "dev:%s\n", ipc->name);

		/* wait queue have space */
		wait_event(dev->connection_changed,
				   empty_arguments(dev->send_queue) > 1);
		logm_trace(ipc, "dev:%s\n", ipc->name);

		ipc_send(ipc, type_kill, wait.ipc_number, 0, 0, NULL);

		mutex_unlock(&dev->send_queue_lock);

		/* wait IPC returns */
		wait_event(wait.waiting_wq, wait.got_return);
		logm_trace(ipc, "dev:%s\n", ipc->name);
	}

	wake_up(&dev->connection_changed);

	logm_debug(ipc, "dev:%s, number%d, return %d\n", ipc->name, wait.ipc_number,
			   wait.return_value);

	spin_lock_irqsave(&dev->wait_list_lock, flag);
	ret = wait.return_value;
	spin_unlock_irqrestore(&dev->wait_list_lock, flag);

	return ret;
}

#define MAX_IPC_ARG_SIZE 340
static unsigned int alloc_ipc_arg_index(struct dev *dev, struct ipc *ipc)
{
	unsigned int i = 0;
	unsigned int j = 0;

	if (!dev->arg_index.used) {
		logm_error(ipc, "no memory for arg_index.used\n");
		return -1;
	}

	while (i < dev->arg_index.size) {
		j = (dev->arg_index.index + i) % dev->arg_index.size;
		if (!dev->arg_index.used[j]) {
			dev->arg_index.used[j] = true;
			dev->arg_index.index = (j + 1) % dev->arg_index.size;
			logm_debug(ipc, "alloc arg_index: %d\n", j);
			break;
		}
		i++;
	}

	if (i >= dev->arg_index.size) {
		logm_error(ipc, "no memory for param\n");
		return -1;
	}

	return j;
}

static void free_ipc_arg_index(struct dev *dev, unsigned int index)
{
	if (!dev->arg_index.used) {
		logm_error(ipc, "no memory for arg_index.used\n");
		return;
	}

	if (index >= dev->arg_index.size) {
		logm_error(ipc, "index error %d\n", index);
		return;
	}

	logm_debug(ipc, "free arg_index: %d\n", index);

	dev->arg_index.used[index] = false;
}

int _ipc_call(struct ipc *ipc, uint32_t priv, int number, const char *name,
			  void *data, int size, int data_dir, int *ret, int priority)
{
	struct dev *dev = container_of(ipc, struct dev, ipc);
	struct ipc_param_arg *arg;
	unsigned int send_arg_offset = 0, arg_index = -1;
	unsigned long flag;

	if (!dev)
		return -EFAULT;

	logm_debug(ipc, "call \"%s\"(%x) (%x, size:%d, dir:%s%s%s)\n", name, number,
			   priv, size, (data_dir & IPC_CALL_DATA_DIR_RD) ? "read" : "",
			   data_dir ? "," : "",
			   (data_dir & IPC_CALL_DATA_DIR_WR) ? "write" : "");

	//might_sleep ();
	WARN_ONCE(in_atomic() || irqs_disabled(),
			  "call ipc while irqs are disabled!!\n");

#ifdef __XTENSA__
	send_arg_offset = SZ_8K;
#endif

	/* fill argument */
	/* alloc from pre allocated buffer pool */
	spin_lock_irqsave(&dev->arg_index_lock, flag);
	arg_index = alloc_ipc_arg_index(dev, ipc);
	if (arg_index == -1) {
		spin_unlock_irqrestore(&dev->arg_index_lock, flag);
		return -ENOMEM;
	}
	arg = ipc->arg_base + send_arg_offset + (arg_index * MAX_IPC_ARG_SIZE);
	logm_debug(ipc, "[%d] (%p/%p)\n", arg_index, arg, ipc->arg_base);
	spin_unlock_irqrestore(&dev->arg_index_lock, flag);

	arg->call = number;
	arg->priv = priv;
	arg->data_size = size;
	if (size > 0) {
		if (data_dir & IPC_CALL_DATA_DIR_WR)
			memcpy(arg + 1, data, size);
		else
			memset_io(arg + 1, 0, size);
	}

#ifndef __XTENSA__
	/* wait mcu ready */
	*ret = wait_event_interruptible(dev->irqed_wq,
									(((uint32_t *)ipc->ipc_base)[0] != 0));
	if (*ret) {
		logm_warning(ipc, "interrupt while mcu is not ready. %d\n", *ret);
		spin_lock_irqsave(&dev->arg_index_lock, flag);
		free_ipc_arg_index(dev, arg_index);
		spin_unlock_irqrestore(&dev->arg_index_lock, flag);
		return -ERESTARTSYS;
	}
#endif

	cache_sync(arg, size + sizeof(*arg), PCI_DMA_TODEVICE);

	/* call ipc */
	*ret = _call(ipc, arg, size + sizeof(*arg), priority);

	if (size > 0) {
		if (data_dir & IPC_CALL_DATA_DIR_RD)
			memcpy_fromio(data, arg + 1, size);
	}

	spin_lock_irqsave(&dev->arg_index_lock, flag);
	free_ipc_arg_index(dev, arg_index);
	spin_unlock_irqrestore(&dev->arg_index_lock, flag);

	logm_debug(ipc, "call \"%s\"(%x) (%x, size:%d) = %d\n", name, number, priv,
			   size, *ret);

	return 0;
}

int ipc_call2(struct ipc *ipc, uint32_t priv, const char *call, void *data,
			  int size, int data_dir, int *ret)
{
	return _ipc_call(ipc, priv,
					 (call[0] << 0) | (call[1] << 8) | (call[2] << 16) |
							 (call[3] << 24),
					 NULL, data, size, data_dir, ret, 0);
}

int ipc_reset(struct ipc *ipc)
{
	struct dev *dev = container_of(ipc, struct dev, ipc);
	unsigned long flag;
	struct list_head *t, *now;

	logm_noti(ipc, "dev:%s, reset ipc.\n", ipc->name);

	spin_lock_irqsave(&dev->wait_list_lock, flag);
	list_for_each_safe (now, t, &dev->wait_list_head) {
		struct waiting *now_wait = container_of(now, struct waiting, list);

		list_del(&now_wait->list);
		now_wait->return_value = -EIO;
		now_wait->got_return = 1;
		wake_up(&now_wait->waiting_wq);
	}
	spin_unlock_irqrestore(&dev->wait_list_lock, flag);

	return 0;
}

static void timer_ipc_worker(unsigned long priv)
{
	struct ipc *ipc = (struct ipc *)priv;
	logm_warning(ipc, "dev:%s, abnormal state, cpu busy\n", ipc->name);
}

static void timer_ipc_work_excute(unsigned long priv)
{
	struct ipc *ipc = (struct ipc *)priv;
	logm_warning(ipc, "dev:%s, abnormal state, work was not scheduled\n",
				 ipc->name);
}

static void ipc_worker(struct work_struct *_work)
{
	struct working *work = container_of(_work, struct working, work);
	struct dev *dev = work->dev;
	struct ipc *ipc = &dev->ipc;
	struct q_argument *arg = &work->arg;
	int ret;
	unsigned long flag;
	struct list_head *now;
	int in_list;

	del_timer(&ipc->ipc_work_excute_timer);

	logm_debug(ipc, "dev:%s\n", ipc->name);

	/* allow signal */
	allow_signal(SIGKILL);

	/* register myself to work list to get signal */
	spin_lock_irqsave(&dev->work_list_lock, flag);
	/* check the work is listed in work_list.
	 * before ipc_worker() called, kill signal will remove the work in
	 * work_list */
	in_list = 0;
	list_for_each (now, &dev->work_list_head) {
		if (container_of(now, struct working, list) == work) {
			in_list = 1;
			break;
		}
	}
	work->worker = current;
	spin_unlock_irqrestore(&dev->work_list_lock, flag);
	if (!in_list) {
		logm_error(ipc, "dev:%s, Oops! not in list\n", ipc->name);
		kfree(work);
		goto out;
	}
	if (work->killed) {
		logm_noti(ipc, "dev:%s, got kill signal. suicide.\n", ipc->name);
		send_sig_info(SIGKILL, SEND_SIG_NOINFO, current);
	}

	cache_sync(ipc->arg_base + arg->offs, arg->size, PCI_DMA_FROMDEVICE);

	/* call handler */
	ret = ipc->handler(ipc, ipc->arg_base + arg->offs, arg->size);
	logm_debug(ipc, "dev:%s, got ipc return %d\n", ipc->name, ret);

	/* lock send queue */
	mutex_lock(&dev->send_queue_lock);
	logm_trace(ipc, "dev:%s\n", ipc->name);

	mod_timer(&ipc->ipc_worker_timer, jiffies + timer_expires);

	wait_event(dev->connection_changed, empty_arguments(dev->send_queue) > 1);
	logm_trace(ipc, "dev:%s\n", ipc->name);

	del_timer(&ipc->ipc_worker_timer);

	ipc_send(ipc, type_return, arg->ipc_number, ret, 0, NULL);
	mutex_unlock(&dev->send_queue_lock);

	/* remove myself from work_list */
	spin_lock_irqsave(&dev->work_list_lock, flag);
	list_del(&work->list);
	spin_unlock_irqrestore(&dev->work_list_lock, flag);

	logm_debug(ipc, "dev:%s, done.\n", ipc->name);
	kfree(work);

out:
	disallow_signal(SIGKILL);
	flush_signals(current);
}

#ifndef __XTENSA__
static void ipc_tasklet_func(unsigned long data)
{
	struct ipc *ipc = &ipc_dev->ipc;
	struct q_argument *arg;
	unsigned long flag;
	int ret;

	do {
		arg = &ipc_tasklet_arg[rd_idx];

		logm_info(ipc, "dev:%s, tasklet scheduled rd:%d \n", ipc->name, rd_idx);

		ret = ipc->handler(ipc, ipc->arg_base + arg->offs, arg->size);

		logm_info(ipc, "dev:%s, got ipc return %d\n", ipc->name, ret);

		spin_lock_irqsave(&ipc_tasklet_lock, flag);

		rd_idx++;
		rd_idx %= MAX_TASKLET_QUEUE;

		spin_unlock_irqrestore(&ipc_tasklet_lock, flag);

		ipc_send(ipc, type_return, arg->ipc_number, ret, 0, NULL);

	} while (rd_idx != wr_idx);
}

static int do_new_high_priority(struct dev *dev, struct q_argument *arg)
{
	struct ipc *ipc = &dev->ipc;
	unsigned long flag;

	logm_info(ipc, "dev:%s, get new high priority wr:%d \n", ipc->name, wr_idx);

	memcpy(&ipc_tasklet_arg[wr_idx], arg, sizeof(struct q_argument));

	ipc_dev = dev;

	spin_lock_irqsave(&ipc_tasklet_lock, flag);

	wr_idx++;
	wr_idx %= MAX_TASKLET_QUEUE;

	if (wr_idx == rd_idx) {
		logm_warning(ipc, "dev:%s, overflow ??\n", ipc->name);
	}

	spin_unlock_irqrestore(&ipc_tasklet_lock, flag);

	tasklet_hi_schedule(&ipc_tasklet);

	return 0;
}
#endif

static int do_new(struct dev *dev, struct q_argument *arg)
{
	struct ipc *ipc = &dev->ipc;
	unsigned long flag;
	struct working *work;

	logm_debug(ipc, "dev:%s, new ipc\n", ipc->name);

	work = kcalloc(1, sizeof(struct working), GFP_ATOMIC);
	if (!work) {
		logm_error(ipc, "dev:%s, kcalloc failed\n", ipc->name);
		return -1;
	}

	mod_timer(&ipc->ipc_work_excute_timer, jiffies + timer_expires);

	INIT_WORK(&work->work, ipc_worker);
	work->dev = dev;
	work->arg = *arg;

	spin_lock_irqsave(&dev->work_list_lock, flag);

	list_add(&work->list, &dev->work_list_head);
	queue_work(system_highpri_wq, &work->work);

	spin_unlock_irqrestore(&dev->work_list_lock, flag);

	logm_debug(ipc, "dev:%s, done\n", ipc->name);

	return 0;
}

static int do_return(struct dev *dev, struct q_argument *arg)
{
	struct ipc *ipc = &dev->ipc;
	unsigned long flag;
	struct waiting *wait;
	struct list_head *now;

	logm_debug(ipc, "dev:%s, return ipc\n", ipc->name);

	spin_lock_irqsave(&dev->wait_list_lock, flag);
	wait = NULL;
	list_for_each (now, &dev->wait_list_head) {
		struct waiting *now_wait = container_of(now, struct waiting, list);

		if (now_wait->ipc_number == arg->target_number) {
			wait = now_wait;
			break;
		}
	}
	if (likely(wait))
		list_del(&wait->list);
	else {
		logm_error(
				ipc,
				"dev:%s, no waiting for an argument. target %d, ipc_count %d\n",
				ipc->name, arg->target_number, dev->ipc_count);
		list_for_each (now, &dev->wait_list_head) {
			struct waiting *now_wait = container_of(now, struct waiting, list);
			logm_error(ipc, "dev:%s, ipc_number %d\n", ipc->name,
					   now_wait->ipc_number);
		}
		logm_error(ipc, "dev:%s, list done\n", ipc->name);

		spin_unlock_irqrestore(&dev->wait_list_lock, flag);
		return -1;
	}

	wait->return_value = arg->offs;
	wait->got_return = 1;
	wake_up(&wait->waiting_wq);

	spin_unlock_irqrestore(&dev->wait_list_lock, flag);

	return 0;
}

static int do_kill(struct dev *dev, struct q_argument *arg)
{
	struct ipc *ipc = &dev->ipc;
	struct list_head *now;
	unsigned long flag;

	logm_noti(ipc, "dev:%s, kill target %d\n", ipc->name, arg->target_number);

	/* search the killing work */
	spin_lock_irqsave(&dev->work_list_lock, flag);
	list_for_each (now, &dev->work_list_head) {
		struct working *work;
		work = container_of(now, struct working, list);

		if (work->arg.ipc_number == arg->target_number) {
			work->killed = 1;
			if (!work->worker) {
				logm_noti(ipc, "dev:%s, no worker yet\n", ipc->name);
				break;
			}
			send_sig_info(SIGKILL, SEND_SIG_NOINFO, work->worker);
			break;
		}
	}
	spin_unlock_irqrestore(&dev->work_list_lock, flag);

	if (now == &dev->work_list_head)
		logm_noti(ipc,
				  "dev:%s, cannot find the work. "
				  "already done?\n",
				  ipc->name);

	return 0;
}

#ifndef __XTENSA__
static int do_log(struct dev *dev)
{
	struct ipc *ipc = &dev->ipc;
	struct queues *qs;
	struct queue *r;
	int h, t;
	int size;

	qs = &dev->log;
	r = qs->receive;

	if (r->size == 0) {
		logm_warning(ipc, "dev:%s, no size\n", ipc->name);
		return -1;
	}

	if (r->tail == r->head) {
		return -1;
	}

	size = r->size;

	logm_debug(ipc, "dev:%s, tail:%05x, head:%05x\n", ipc->name, r->tail,
			   r->head);

	//wake_up (&qs->wait);
	h = r->head;
	t = r->tail;

	while (t != h) {
		int a;
		char *p = ipc->arg_base + r->addr;
		char *tmp;

		/* search newline */
		for (a = t; a != h && a < size; a++) {
			if (p[a] == '\n')
				break;
		}
		if (a == h) {
			logm_debug(ipc, "dev:%s, no newline.\n", ipc->name);
			break;
		}

		if (a != size) {
			p[a] = 0;

			if (unlikely(message_logm))
				logm_warning(ipc, "dev:%s, message : %s\n", ipc->name, p + t);
			else
				printk(KERN_INFO "dev:%s, message : %s\n", ipc->name, p + t);
			t = a + 1;
			t %= size;
			continue;
		}

		/* message wrapped
		 * search newline */
		for (a = 0; a != h; a++) {
			if (p[a] == '\n')
				break;
		}
		if (a == h) {
			logm_debug(ipc, "dev:%s, no newline.\n", ipc->name);
			break;
		}

		logm_info(ipc, "dev:%s, message wrapped. from %d to %d\n", ipc->name, t,
				  a);
		tmp = kmalloc(size - t + a + 1, GFP_ATOMIC);
		if (tmp == NULL) {
			logm_warning(ipc,
						 "dev:%s, no mem for wrapped message. from %d to %d\n",
						 ipc->name, t, a);
		} else {
			p[a] = 0;
			memcpy(tmp, p + t, size - t);
			memcpy(tmp + size - t, p, a + 1);

			if (unlikely(message_logm))
				logm_warning(ipc, "dev:%s, message : %s\n", ipc->name, tmp);
			else
				printk(KERN_INFO "dev:%s, message : %s\n", ipc->name, tmp);
			kfree(tmp);
		}
		t = a + 1;
		r->tail = t;
		ipc->irq_send(ipc);
	}

	r->tail = t;

	logm_debug(ipc, "dev:%s, tail:%05x, head:%05x\n", ipc->name, r->tail,
			   r->head);

	return 0;
}

static void log_worker_fn(struct work_struct *_work)
{
	struct working *work = container_of(_work, struct working, work);
	struct dev *dev = work->dev;

	do_log(dev);
}

#endif

static int do_ioctl(struct dev *dev, struct q_argument *arg)
{
	struct ipc *ipc = &dev->ipc;

	if (!ipc->handler_ioctl) {
		logm_warning(ipc, "dev:%s, no ioctl function\n", ipc->name);
		return -1;
	}

	logm_debug(ipc, "dev:%s, ioctl %08x, %08x\n", ipc->name, arg->offs,
			   arg->size);

	return ipc->handler_ioctl(ipc, arg->target_number, arg->offs);
}

static int process_message(struct dev *dev, struct ipc *ipc,
						   struct q_argument *arg)
{
	int ret;

	logm_debug(ipc,
			   "dev:%s, number %d, target %d, %s ipc(%d), %d(%d), queued %d\n",
			   ipc->name, arg->ipc_number, arg->target_number,
			   ipc_type_name(arg->type), arg->type, arg->offs, arg->size,
			   queued_arguments(dev->receive_queue));

	wake_up_all(&dev->irqed_wq);

	/* check ipc number increase monotonically */
	if (unlikely(dev->expected_ipc_number != arg->ipc_number)) {
		logm_warning(ipc, "wrong ipc number??? expected:0x%x, now:0x%x\n",
					 dev->expected_ipc_number, arg->ipc_number);

		dev->expected_ipc_number = arg->ipc_number;
	}

	/* handle each type of message */
#ifndef __XTENSA__
	if (arg->type == type_new_high_priority) {
		/* process high priority ipc */
		return do_new_high_priority(dev, arg);
	}
#endif

	if (arg->type == type_new) {
		return do_new(dev, arg);
	}

	if (arg->type == type_return) {
		return do_return(dev, arg);
	}

	if (arg->type == type_kill) {
		do_kill(dev, arg);
		return 0;
	}

	if (arg->type == type_ioctl) {
		do_ioctl(dev, arg);
		return 0;
	}

	if (ipc->handler_irq) {
		ret = ipc->handler_irq(ipc, arg->type, arg->target_number, arg->offs,
							   arg->size);
		if (ret >= 0)
			return 0;
	}

	logm_error(
			ipc,
			"dev:%s, unknown ipc type 0x%08x. number 0x%x, target 0x%x, %d(%d)\n",
			ipc->name, arg->type, arg->ipc_number, arg->target_number,
			arg->offs, arg->size);

	return -1;
}

static irqreturn_t ipc_interrupt(int irq, void *_dev)
{
	struct dev *dev = _dev;
	struct ipc *ipc = &dev->ipc;
	struct q_argument arg;
	struct queues *pipe = &dev->pipe;
	struct queues *log = &dev->log;
	volatile struct q_argument *arg_queue;
	int tail;

	logm_debug(ipc, "dev:%s, %d\n", ipc->name, irq);

	if (!ipc->irq_status(ipc)) {
		logm_trace(ipc, "dev:%s, none\n", ipc->name);
		return IRQ_NONE;
	}

	ipc->irq_clear(ipc);

	if (unlikely(dev->halt)) {
		logm_error(ipc, "halted. ignore\n");
		return IRQ_HANDLED;
	}

	/* read message */
	arg_queue =
			(struct q_argument *)(ipc->queue_base + dev->receive_queue->addr);
	tail = dev->receive_queue->tail;
	dev->error_count = 0;
	while (tail != dev->receive_queue->head) {
		cache_sync((void *)&arg_queue[tail], sizeof(struct q_argument),
				   PCI_DMA_FROMDEVICE);

#if 0
		arg = arg_queue[tail];
#else
		memcpy_fromio((void *)&arg, (void *)&arg_queue[tail],
					  sizeof(struct q_argument));
#endif
		//memset (arg_queue+tail, 0xff, sizeof(arg));

		/* FIXME
		 * While decoding HEVC video, IPC argument is not written on
		 * DDR memory in rare case. I guess that this is due to the
		 * asynchronous operations between DDR memory and BUS. Need
		 * confirms from hardware engineer.
		 */
		if (process_message(dev, ipc, &arg) < 0) {
			logm_error(ipc, "cannot process a message. tail:%d, head:%d\n",
					   tail, dev->receive_queue->head);
		}
		dev->expected_ipc_number = arg.ipc_number + 1;

		tail++;
		tail %= dev->receive_queue->size;
	}
	dev->receive_queue->tail = tail;

	if (log->send->tail != (log->send->head + 1) % log->send->size)
		wake_up(&log->wait);

#ifndef __XTENSA__
	if (log->receive->tail != log->receive->head)
		queue_work(system_wq, &log_work.work);
#endif

	// pipe queues
	if (pipe->receive->size == 0)
		logm_warning(ipc, "dev:%s, no size\n", ipc->name);
	else
		wake_up(&pipe->wait);

	/* uart */
	if (dev->uart_receive.reg->head != dev->uart_receive.reg->tail)
		ipc_uart_rx(dev);
	if (unlikely(dev->uart_flags & UART_FLAGS_TX_PENDING)) {
		if (dev->uart_send.reg->head + 1 != dev->uart_receive.reg->tail)
			ipc_uart_tx(dev);
	}

	return IRQ_HANDLED;
}

#ifdef __XTENSA__
static inline void save_message(struct dev *dev, const char *data, int len)
{
	struct ipc *ipc = &dev->ipc;
	struct queue *s = dev->log.send;
	int size = s->size;
	int c1, c2;
	int h, t;

	/* save to log buffer */
	/* enough buffer?? */
	do {
		int c;

		h = s->head;
		t = s->tail;

		if (t <= h)
			c = size - h + t - 1;
		else
			c = t - h - 1;

		if (c >= len)
			break;
	} while (1);

	c1 = c2 = 0;
	if (t <= h)
		c1 = size - h;
	else
		c1 = t - h - 1;

	if (c1 > len)
		c1 = len;
	c2 = len - c1;

	memcpy(ipc->arg_base + s->addr + h, data, c1);
	cache_sync(ipc->arg_base + s->addr + h, c1, PCI_DMA_TODEVICE);
	if (c2) {
		memcpy(ipc->arg_base + s->addr, data + c1, c2);
		cache_sync(ipc->arg_base + s->addr, c2, PCI_DMA_TODEVICE);
	}

	h += len;
	h %= size;

	s->head = h;

	ipc->irq_send(ipc);
}

#include "linux/console.h"
static struct dev *ipc_con_dev;
static void ipc_con_write(struct console *con, const char *str,
						  unsigned int len)
{
	save_message(ipc_con_dev, str, len);
}

static struct console ipc_console = {
	.name = "ttyIPC",
	.write = ipc_con_write,
	.flags = CON_PRINTBUFFER,
	.index = -1,
};
#endif

static LIST_HEAD(dev_list_head);

static int ipc_open(struct inode *inode, struct file *file)
{
	struct list_head *now;
	int minor;
	struct dev *dev;

	minor = 0;
	list_for_each (now, &dev_list_head) {
		if (iminor(inode) == minor)
			break;

		minor++;
	}
	if (now == &dev_list_head) {
		logm_warning(ipc, "unknown minor. %d\n", iminor(inode));
		return -ENODEV;
	}

	dev = container_of(now, struct dev, dev_list);
	file->private_data = dev;

	return 0;
}

static long ipc_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	struct dev *dev = file->private_data;
	struct ipc *ipc = &dev->ipc;

	logm_debug(ipc, "dev:%s, ioctl %08x, arg %08lx\n", ipc->name, cmd, arg);

	if (ipc->ioctl)
		return ipc->ioctl(cmd, arg);

	logm_warning(ipc, "dev:%s, no ioctl\n", ipc->name);

	return -ENODEV;
}

#ifdef CONFIG_COMPAT
static long ipc_compat_ioctl(struct file *file, unsigned int cmd,
							 unsigned long arg)
{
	long ret;

	ret = ipc_ioctl(file, cmd, arg);

	return ret;
}
#endif

static ssize_t ipc_write(struct file *file, const char __user *data,
						 size_t size, loff_t *off)
{
#ifdef __XTENSA__
	struct dev *dev = file->private_data;

	save_message(dev, (const char *)data, size);
#endif
	return size;
}

static struct file_operations ipc_fops = {
	.open = ipc_open,
	.write = ipc_write,
	.unlocked_ioctl = ipc_ioctl,
#ifdef CONFIG_COMPAT
	.compat_ioctl = ipc_compat_ioctl,
#endif
};

static struct proc_dir_entry *proc_root_entry;

struct ipc *ipc_new(void)
{
	struct dev *dev;
	struct ipc *ipc;

#if 0 //!defined (CHIP_NAME_m19) && defined (__XTENSA__)
	dev = &dev_dram;
#else
	dev = kcalloc(1, sizeof(struct dev), GFP_KERNEL);
#endif
	if (!dev) {
		logm_error(ipc, "kcalloc failed\n");
		return NULL;
	}

	ipc = &dev->ipc;

	mutex_init(&dev->send_queue_lock);
	spin_lock_init(&dev->send_head_lock);
	spin_lock_init(&dev->wait_list_lock);
	spin_lock_init(&dev->work_list_lock);
	INIT_LIST_HEAD(&dev->wait_list_head);
	INIT_LIST_HEAD(&dev->work_list_head);
	INIT_LIST_HEAD(&dev->dev_list);

	list_add_tail(&dev->dev_list, &dev_list_head);

	setup_timer(&ipc->ipc_worker_timer, timer_ipc_worker, (unsigned long)ipc);
	setup_timer(&ipc->ipc_work_excute_timer, timer_ipc_work_excute,
				(unsigned long)ipc);

	return ipc;
}

extern struct file_operations proc_work_list_fops;
extern struct file_operations proc_user_command_fops;
extern struct file_operations proc_pipe_fops;
extern struct file_operations proc_pipe_dump_size_fops;

int ipc_init(struct ipc *ipc)
{
	struct dev *dev = container_of(ipc, struct dev, ipc);
	int ret;
	uint32_t *ipc_base;

	dev->name = kmalloc(8 + strlen(ipc->name), GFP_KERNEL);
	dev->name_param = kmalloc(16 + strlen(ipc->name), GFP_KERNEL);
	if (!dev->name || !dev->name_param) {
		logm_error(ipc, "dev:%s, no mem\n", ipc->name);
		return -ENOMEM;
	}

	spin_lock_init(&dev->arg_index_lock);
	dev->arg_index.size = SZ_8K / MAX_IPC_ARG_SIZE;
	dev->arg_index.used = kzalloc(dev->arg_index.size, GFP_KERNEL);
	if (!dev->arg_index.used) {
		kfree(dev->name);
		kfree(dev->name_param);
		logm_error(ipc, "dev:%s, no mem for ipc arg\n", ipc->name);
		return -ENOMEM;
	}

	sprintf(dev->name, "ipc_%s", ipc->name);
	sprintf(dev->name_param, "ipc_param_%s", ipc->name);
	init_waitqueue_head(&dev->connection_changed);

	/* initialize proc interface */
	dev->proc_entry = proc_mkdir(ipc->name, proc_root_entry);
	proc_create_data("work_list", 0440, dev->proc_entry, &proc_work_list_fops,
					 dev);
#if 0
	proc_create_data ("wait_list", 0440, dev->proc_entry,
			&proc_wait_list_fops, dev);
#endif
	proc_create_data("user_command", 0440, dev->proc_entry,
					 &proc_user_command_fops, ipc);
	proc_create_data("pipe", 0640, dev->proc_entry, &proc_pipe_fops, ipc);
	proc_create_data("pipe_dump_size", 0220, dev->proc_entry,
					 &proc_pipe_dump_size_fops, ipc);
	INIT_LIST_HEAD(&dev->user_command_head);
	spin_lock_init(&dev->user_command_head_lock);
	init_waitqueue_head(&dev->user_command_wait);
	init_waitqueue_head(&dev->irqed_wq);
	init_waitqueue_head(&dev->pipe.wait);
	mutex_init(&dev->pipe.lock);
	init_waitqueue_head(&dev->log.wait);

	/* initialize ipc queue area */
	ipc_base = ipc->ipc_base;

#ifdef __XTENSA__
	dev->send_queue = (struct queue *)(ipc_base + 0x20 / 4);
	dev->receive_queue = (struct queue *)(ipc_base + 0x10 / 4);
	dev->send_queue->addr = ipc->queue_size / 2;

	dev->pipe.send = (struct queue *)(ipc_base + 0x40 / 4);
	dev->pipe.receive = (struct queue *)(ipc_base + 0x30 / 4);
	dev->pipe.send->addr = 0x64000;

	dev->log.send = (struct queue *)(ipc_base + 0x60 / 4);
	dev->log.receive = (struct queue *)(ipc_base + 0x50 / 4);
	dev->log.send->addr = 0xa4000;

	dev->uart_send.base = ipc->arg_base + 0x24000;
	dev->uart_send.reg = (void *)(ipc_base + 0x78 / 4);
	dev->uart_receive.base = ipc->arg_base + 0x40000;
	dev->uart_receive.reg = (void *)(ipc_base + 0x70 / 4);
#else
	dev->send_queue = (struct queue *)(ipc_base + 0x10 / 4);
	dev->receive_queue = (struct queue *)(ipc_base + 0x20 / 4);
	dev->send_queue->addr = 0;

	dev->pipe.send = (struct queue *)(ipc_base + 0x30 / 4);
	dev->pipe.receive = (struct queue *)(ipc_base + 0x40 / 4);
	dev->pipe.send->addr = 0x44000;

	dev->log.send = (struct queue *)(ipc_base + 0x50 / 4);
	dev->log.receive = (struct queue *)(ipc_base + 0x60 / 4);
	dev->log.send->addr = 0x84000;

	dev->uart_send.base = ipc->arg_base + 0x4000;
	dev->uart_send.reg = (void *)(ipc_base + 0x70 / 4);
	dev->uart_receive.base = ipc->arg_base + 0x24000;
	dev->uart_receive.reg = (void *)(ipc_base + 0x78 / 4);
#endif
	dev->send_queue->size = ipc->queue_size / 2 / sizeof(struct q_argument);
	dev->send_queue->head = 0;
	dev->send_queue->tail = 0;

	dev->pipe.send->head = 0;
	dev->pipe.send->tail = 0;
	dev->pipe.send->size = 0x20000;
	dev->pipe.dev = dev;

	dev->log.send->head = 0;
	dev->log.send->tail = 0;
	dev->log.send->size = 0x20000;
	dev->log.dev = dev;

	dev->uart_send.reg->head = 0;
	dev->uart_send.reg->tail = 0;
	dev->uart_send.size = 0x20000;
	dev->uart_receive.size = 0x20000;

	/* init argument area */
#ifdef __XTENSA__
	hma_pool_register(dev->name_param, ipc->arg_base_phys + SZ_8K, SZ_8K);
#else
	hma_pool_register(dev->name_param, ipc->arg_base_phys, SZ_8K);
#endif

	logm_info(ipc, "dev:%s, shared %p(%d)\n", ipc->name, ipc->queue_base,
			  ipc->queue_size);

#ifndef __XTENSA__
	/* init workqueue for log */
	INIT_WORK(&log_work.work, log_worker_fn);
	log_work.dev = dev;
#endif

	/* initialize interrupt */
	ret = request_irq(ipc->irq_num, ipc_interrupt,
#if defined(CONFIG_VDEC_ON_FPGA)
					  IRQF_SHARED | IRQF_TRIGGER_HIGH,
#else
					  IRQF_SHARED,
#endif
					  dev->name, dev);
	if (ret < 0) {
		logm_error(ipc, "dev:%s, request_irq failed. %d\n", ipc->name, ret);
		return ret;
	}

#ifdef __XTENSA__
	/* disable all other consoles */
	{
		struct console *con;

		for_each_console (con) {
			console_stop(con);

			/* After suspend/resume, all serial console drivers are
			 * enabled again.
			 *
			 * Disable console driver permanently. */
			con->write = NULL;
		}
	}

	/* enable all log message */
	console_loglevel = CONSOLE_LOGLEVEL_MOTORMOUTH;

	/* register my console */
	ipc_con_dev = dev;
	register_console(&ipc_console);
#endif

	ipc_uart_init(dev);

	return 0;
}

void ipc_del(struct ipc *ipc)
{
	struct dev *dev = container_of(ipc, struct dev, ipc);

	logm_info(ipc, "dev:%s, delete.\n", ipc->name);

	free_irq(ipc->irq_num, dev);
	del_timer(&ipc->ipc_worker_timer);
	del_timer(&ipc->ipc_work_excute_timer);
	mutex_destroy(&dev->send_queue_lock);

	if (dev->arg_index.used)
		kfree(dev->arg_index.used);

	if (dev->name)
		kfree(dev->name);
	if (dev->name_param) {
		hma_pool_unregister(dev->name_param);
		kfree(dev->name_param);
	}
	kfree(ipc);
}

static int ipc_major = 1213;
module_param(ipc_major, int, 0644);

int ipc_core_init(void)
{
	int ret;
	struct class *class;

	printk(KERN_INFO "lxipc: init\n");

	ret = register_chrdev(ipc_major, "ipc", &ipc_fops);
	if (ret < 0)
		logm_warning(ipc, "ipc register_chrdev failed. %d\n", ret);
	else if (ipc_major == 0)
		ipc_major = ret;

	class = class_create(THIS_MODULE, "lxipc");
	device_create(class, NULL, MKDEV(ipc_major, 0), NULL, "lxipc");

	/* make proc */
	proc_root_entry = proc_mkdir("lxipc", NULL);

	return 0;
}

void ipc_core_exit(void)
{
	printk(KERN_INFO "lxipc: exit\n");

	remove_proc_entry("lxipc", NULL);
}
