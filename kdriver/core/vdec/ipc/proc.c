
#include <linux/version.h>
#include <linux/sched.h>
#include <linux/poll.h>
#include <linux/seq_file.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#ifdef __XTENSA__
#include <linux/pci.h>
#include <linux/dma-mapping.h>
#endif

#include "ipc.h"
#include "ipc_core.h"
#include "ipc_util.h"

//#define LOG_PRINTK
#include "log.h"

#ifdef __XTENSA__
#define cache_sync(p, s, d) consistent_sync(p, s, d)
//#define cache_sync(p,s,d)	do{}while(0)
#else
#define cache_sync(p, s, d)                                                    \
	do {                                                                       \
	} while (0)
#endif

struct user_command_entry {
	struct list_head list;

	int len;
	char str[0];
};

int ipc_user_command(struct ipc *ipc, const char *str)
{
	struct dev *dev = container_of(ipc, struct dev, ipc);
	unsigned long flag;
	int len = strlen(str);
	struct user_command_entry *c;

	logm_info(ipc, "got user command. %s\n", str);

	c = kmalloc(len + 1 + sizeof(struct user_command_entry), GFP_ATOMIC);
	if (!c) {
		logm_error(ipc, "no mem.\n");
		return -ENOMEM;
	}
	c->len = len;
	memcpy(c->str, str, len + 1);

	spin_lock_irqsave(&dev->user_command_head_lock, flag);
	list_add_tail(&c->list, &dev->user_command_head);
	spin_unlock_irqrestore(&dev->user_command_head_lock, flag);

	wake_up(&dev->user_command_wait);

	return 0;
}

static void *worklist_start(struct seq_file *m, loff_t *pos)
{
	struct dev *dev = m->private;

	if (*pos >= dev->working_dump_num)
		return NULL;

	return dev->working_dump + *pos;
}

static int worklist_show(struct seq_file *m, void *v)
{
	struct dev *dev = m->private;
	struct working *w = v;

	seq_printf(
			m,
			"dev:%s, target_number %08x, type %s(%d), size %08x, offs %08x, ipc_number %08x\n",
			dev->ipc.name, w->arg.target_number, ipc_type_name(w->arg.type),
			w->arg.type, w->arg.size, w->arg.offs, w->arg.ipc_number);
	return 0;
}

static void *worklist_next(struct seq_file *m, void *v, loff_t *pos)
{
	struct dev *dev = m->private;

	*pos += 1;
	if (*pos >= dev->working_dump_num)
		return NULL;

	return dev->working_dump + *pos;
}

static void worklist_stop(struct seq_file *m, void *v)
{
}

static struct seq_operations worklist_seq_op = {
	.start = worklist_start,
	.stop = worklist_stop,
	.next = worklist_next,
	.show = worklist_show,
};

static int worklist_open(struct inode *inode, struct file *file)
{
	struct dev *dev;
	int ret = 0;
	unsigned long flag;
	struct seq_file *seq;
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3, 10, 0))
	struct proc_dir_entry *dp;

	dp = PDE(inode);
	dev = dp->data;

#else
	dev = PDE_DATA(inode);
#endif

	spin_lock_irqsave(&dev->work_list_lock, flag);
	if (dev->working_dump) {
		logm_error(ipc, "already opened?\n");
		ret = -EBUSY;
	} else {
		struct list_head *now;
		int num;

		num = 0;
		list_for_each (now, &dev->work_list_head)
			num++;
		dev->working_dump_num = num;
		logm_debug(ipc, "working num:%d\n", num);

		dev->working_dump = kmalloc(num * sizeof(struct working), GFP_ATOMIC);
		if (dev->working_dump) {
			num = 0;
			list_for_each (now, &dev->work_list_head) {
				struct working *w = container_of(now, struct working, list);

				dev->working_dump[num] = *w;

				num++;
			}
		} else {
			logm_error(ipc, "no mem\n");
			ret = -ENOMEM;
		}
	}
	spin_unlock_irqrestore(&dev->work_list_lock, flag);

	if (ret < 0)
		return ret;

	ret = seq_open(file, &worklist_seq_op);
	if (ret < 0)
		return ret;
	seq = file->private_data;
	seq->private = dev;

	return ret;
}

static int worklist_release(struct inode *inode, struct file *file)
{
	int ret;
	struct dev *dev;
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3, 10, 0))
	struct proc_dir_entry *dp;
	dp = PDE(inode);
	dev = dp->data;

#else
	dev = PDE_DATA(inode);
#endif

	kfree(dev->working_dump);
	dev->working_dump = NULL;
	ret = seq_release(inode, file);

	return ret;
}

struct file_operations proc_work_list_fops = {
	.open = worklist_open,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = worklist_release,
};

static int command_open(struct inode *inode, struct file *file)
{
	struct ipc *ipc;
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3, 10, 0))
	struct proc_dir_entry *dp;

	dp = PDE(inode);
	ipc = dp->data;

#else
	ipc = PDE_DATA(inode);
#endif

	file->private_data = container_of(ipc, struct dev, ipc);

	return 0;
}

static ssize_t command_read(struct file *file, char __user *buf, size_t len,
							loff_t *off)
{
	struct dev *dev = file->private_data;
	struct list_head *_c, *n;
	int ret;
	unsigned long flag;

	if (file->f_flags & O_NONBLOCK && list_empty(&dev->user_command_head))
		return -EAGAIN;

	ret = wait_event_interruptible(dev->user_command_wait,
								   !list_empty(&dev->user_command_head));
	if (ret < 0)
		return ret;

	ret = 0;
	spin_lock_irqsave(&dev->user_command_head_lock, flag);
	list_for_each_safe (_c, n, &dev->user_command_head) {
		struct user_command_entry *c =
				container_of(_c, struct user_command_entry, list);
		int r;
		char newline = '\n';

		logm_debug(ipc, "command %s\n", c->str);

		if (len < c->len + 1)
			break;

		spin_unlock_irqrestore(&dev->user_command_head_lock, flag);
		r = copy_to_user(buf, c->str, c->len);
		spin_lock_irqsave(&dev->user_command_head_lock, flag);
		if (r) {
			ret = -EFAULT;
			break;
		}

		list_del(&c->list);

		buf += c->len;
		ret += c->len;
		len -= c->len;

		kfree(c);

		spin_unlock_irqrestore(&dev->user_command_head_lock, flag);
		r = put_user(newline, buf);
		spin_lock_irqsave(&dev->user_command_head_lock, flag);
		if (r) {
			ret = -EFAULT;
			break;
		}
		buf++;
		ret++;
		len--;
	}
	spin_unlock_irqrestore(&dev->user_command_head_lock, flag);

	return ret;
}

static ssize_t command_write(struct file *file, const char __user *buf,
							 size_t len, loff_t *off)
{
	char *t, *p;
	int ret;
	int a;
	struct dev *dev = file->private_data;
	struct ipc *ipc = &dev->ipc;

	if (*off != 0)
		return -EINVAL;

	t = kmalloc(len + 1, GFP_KERNEL);
	if (!t)
		return -ENOMEM;

	ret = copy_from_user(t, buf, len);
	if (ret) {
		ret = -EFAULT;
		goto done;
	}
	t[len] = 0;

	p = t;
	logm_debug(ipc, "buffer %p\n", p);
	for (a = 0; a < len; a++) {
		if (t[a] == '\n' || t[a] == 0) {
			logm_debug(ipc, "got line break at %p\n", t + a);
			t[a] = 0;
			if (*p) {
				int ret;

				logm_debug(ipc, "user command, %p, %s\n", p, p);

				ret = 0;
				ipc_call2(ipc, 0, "ucom", p, t + a - p + 1,
						  IPC_CALL_DATA_DIR_WR, &ret);
			}

			p = t + a + 1;
		}
	}
	ret = len;

done:
	kfree(t);

	return ret;
}

static unsigned int command_poll(struct file *file,
								 struct poll_table_struct *pt)
{
	int ret = 0;
	struct dev *dev = file->private_data;

	poll_wait(file, &dev->user_command_wait, pt);
	if (!list_empty(&dev->user_command_head))
		ret |= POLLIN | POLLRDNORM;

	return ret;
}

static int command_release(struct inode *inode, struct file *file)
{
	return 0;
}

struct file_operations proc_user_command_fops = {
	.open = command_open,
	.read = command_read,
	.write = command_write,
	.poll = command_poll,
	.release = command_release,
};

static ssize_t queue_read(struct file *file, char __user *buf, size_t len,
						  loff_t *off)
{
	int ret;
	struct queues *qs = file->private_data;
	struct dev *dev = qs->dev;
	struct ipc *ipc = &dev->ipc;
	struct queue *r = qs->receive;
	int c1, c2;
	int h, t;

	/* return ok if all data are transfered */
	if (ipc->dump_size && (ipc->dump_size <= ipc->total_read))
		return 0;

	ret = wait_event_interruptible(qs->wait, r->size && (r->head != r->tail));
	if (ret < 0) {
		logm_noti(ipc_pipe, "dev:%s, signal\n", ipc->name);
		return ret;
	}

	h = r->head;
	t = r->tail;

	if (t < h) {
		c1 = h - t;
		c2 = 0;
	} else {
		c1 = r->size - t;
		c2 = h;
	}

	if (c1 > len) {
		c1 = len;
		c2 = 0;
	} else if (c1 + c2 > len) {
		c2 = len - c1;
	}

	logm_debug(ipc_pipe,
			   "dev:%s, tail:%05x, head:%05x, c1:%d, c2:%d, len:%zu\n",
			   ipc->name, r->tail, r->head, c1, c2, len);

	if (c1 > 0) {
		cache_sync(ipc->arg_base + r->addr + t, c1, PCI_DMA_FROMDEVICE);
		ret = copy_to_user(buf, ipc->arg_base + r->addr + t, c1);
		if (ret)
			return -EFAULT;
		t += c1;
		t %= r->size;
	}
	if (c2 > 0) {
		cache_sync(ipc->arg_base + r->addr, c2, PCI_DMA_FROMDEVICE);
		ret = copy_to_user(buf + c1, ipc->arg_base + r->addr, c2);
		if (ret)
			return -EFAULT;
		t = c2;
	}

	r->tail = t;

	ipc->irq_send(ipc);

	ipc->total_read += (c1 + c2);
	return c1 + c2;
}

static ssize_t queue_write(struct file *file, const char __user *buf,
						   size_t len, loff_t *off)
{
	ssize_t written;
	struct queues *qs = file->private_data;
	struct dev *dev = qs->dev;
	struct ipc *ipc = &dev->ipc;
	struct queue *s = qs->send;

	written = 0;
	while (len > 0) {
		int ret;
		int c;
		int h, t;

		ret = wait_event_interruptible(qs->wait,
									   s->tail != (s->head + 1) % s->size);
		if (ret < 0)
			break;

		h = s->head;
		t = s->tail;

		if (t <= h) {
			if (h == 0 || t == 0)
				c = s->size - h - 1;
			else
				c = s->size - h;
		} else
			c = t - h - 1;

		if (c > len)
			c = len;

		logm_debug(ipc_pipe, "dev:%s, tail:%05x, head:%05x, c:%d\n", ipc->name,
				   t, h, c);

		ret = copy_from_user(ipc->arg_base + s->addr + h, buf + written, c);
		if (ret) {
			written = -EFAULT;
			break;
		}
		cache_sync(ipc->arg_base + s->addr + h, c, PCI_DMA_TODEVICE);

		written += c;
		h += c;
		h %= s->size;
		len -= c;

		s->head = h;
		ipc->irq_send(ipc);
	}

	logm_debug(ipc_pipe, "dev:%s, written %zd\n", ipc->name, written);

	return written;
}

static int pipe_open(struct inode *inode, struct file *file)
{
	struct ipc *ipc;
	struct dev *dev;
	int ret;
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3, 10, 0))
	struct proc_dir_entry *dp;

	dp = PDE(inode);
	ipc = dp->data;

#else
	ipc = PDE_DATA(inode);
#endif

	dev = container_of(ipc, struct dev, ipc);
	file->private_data = &dev->pipe;

	ret = mutex_lock_interruptible(&dev->pipe.lock);

	return ret;
}

static int pipe_release(struct inode *inode, struct file *file)
{
	struct queues *qs = file->private_data;
	qs->dev->ipc.total_read = 0;
	mutex_unlock(&qs->lock);

	return 0;
}

struct file_operations proc_pipe_fops = {
	.open = pipe_open,
	.read = queue_read,
	.write = queue_write,
	.release = pipe_release,
};

static int pipe_dump_size_open(struct inode *inode, struct file *file)
{
	struct ipc *ipc;
	struct dev *dev;
	int ret = 0;
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3, 10, 0))
	struct proc_dir_entry *dp;

	dp = PDE(inode);
	ipc = dp->data;

#else
	ipc = PDE_DATA(inode);
#endif

	dev = container_of(ipc, struct dev, ipc);
	file->private_data = dev;

	return ret;
}

static ssize_t pipe_dump_size_write(struct file *file, const char __user *buf,
									size_t len, loff_t *off)
{
	struct dev *dev = file->private_data;
	struct ipc *ipc = &dev->ipc;
	int ret;

	ret = kstrtoint_from_user(buf, len, 0, &ipc->dump_size);
	if (ret) {
		return -EFAULT;
	}

	logm_noti(ipc_pipe, "dev:%s, dump_size %d\n", ipc->name, ipc->dump_size);

	return len;
}

struct file_operations proc_pipe_dump_size_fops = {
	.open = pipe_dump_size_open,
	.write = pipe_dump_size_write,
};
