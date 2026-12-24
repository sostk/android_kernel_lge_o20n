
#include <linux/version.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/sched.h>
#include <linux/mutex.h>
#include <linux/uaccess.h>
#include <linux/version.h>
#include <linux/io.h>

#include "ipc_core.h"
#include "ipc_vdec.h"

#include "local/ipc_local_common.h"

#define LOG_NAME vdec_lproc
#include "log.h"

static struct dev *dev;
static char last_magic_tmp[16];
static char last_magic[16]; /* "ENDOFREAD_XXXX\n" */

static int reader_count;

static int reader_open(struct inode *inode, struct file *file)
{
	struct vdec_priv *p;
	int ret;

#if (LINUX_VERSION_CODE < KERNEL_VERSION(3, 10, 0))
	struct proc_dir_entry *dp;
	dp = PDE(inode);
	p = dp->data;
#else
	p = PDE_DATA(inode);
#endif

	ret = mutex_lock_interruptible(&dev->pipe.lock);
	if (ret != 0) {
		log_info("cannot get mutex. %d\n", ret);
		return ret;
	}

	if (p->vdec)
		ipc_send(&dev->ipc, ipc_vdec_type_proc_vdec_status, p->vdec,
				 reader_count, 0, NULL);
	else if (p->vo)
		ipc_send(&dev->ipc, ipc_vdec_type_proc_vout_status, p->vo, reader_count,
				 0, NULL);
	else {
		log_warning("no vdec or vo instance\n");
		return -EIO;
	}
	sprintf(last_magic, "ENDOFREAD_%04d\n", reader_count);
	memset(last_magic_tmp, 0, sizeof(last_magic_tmp));
	reader_count++;
	reader_count %= 10000;

	return 0;
}

static ssize_t reader_read(struct file *file, char __user *data, size_t size,
						   loff_t *off)
{
	int ret;
	struct queues *pipe = &dev->pipe;
	struct ipc *ipc = &dev->ipc;
	struct queue *r = pipe->receive;
	int c1, c2;
	int h, t;

	if (!strcmp(last_magic, last_magic_tmp))
		return 0;

	ret = wait_event_interruptible(pipe->wait, r->size && (r->head != r->tail));
	if (ret < 0) {
		log_noti("dev:%s, signal\n", ipc->name);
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

	if (c1 > size) {
		c1 = size;
		c2 = 0;
	} else if (c1 + c2 > size) {
		c2 = size - c1;
	}

	log_debug("dev:%s, tail:%05x, head:%05x, "
			  "c1:%d, c2:%d, size:%zu\n",
			  ipc->name, r->tail, r->head, c1, c2, size);

	if (c1 > 0) {
		ret = copy_to_user(data, ipc->arg_base + r->addr + t, c1);
		if (ret)
			return -EFAULT;
		t += c1;
		t %= r->size;
	}
	if (c2 > 0) {
		ret = copy_to_user(data + c1, ipc->arg_base + r->addr, c2);
		if (ret)
			return -EFAULT;
		t = c2;
	}

	r->tail = t;

	ipc->irq_send(ipc);

	ret = c1 + c2;
	if (ret < 15) {
		memmove(last_magic_tmp, last_magic_tmp + 15 - ret, ret);

		if (copy_from_user(last_magic_tmp + 15 - ret, data, ret))
			return -EFAULT;
	} else if (copy_from_user(last_magic_tmp, data + ret - 15, 15))
		return -EFAULT;

	return ret;
}

static int reader_release(struct inode *inode, struct file *file)
{
	mutex_unlock(&dev->pipe.lock);

	return 0;
}

static struct file_operations reader_fops = {
	.open = reader_open,
	.read = reader_read,
	.release = reader_release,
};

static int power_open(struct inode *inode, struct file *file)
{
	struct ipc *ipc = (struct ipc *)PDE_DATA(inode);

	file->private_data = ipc;

	return 0;
}

static inline void mcu_write_mask(volatile unsigned int *addr,
								  unsigned int data, unsigned int mask)
{
	unsigned int val;

	val = ioread32(addr);
	val = (val & ~mask) | data;
	iowrite32(val, addr);
}

/* TODO: consider each chip.. o20/m16p3 is same as of now */
#define MCU_REG_BASE 0xc9b00700
static uint32_t *ipc_registers;
static ssize_t power_write(struct file *file, const char __user *data,
						   size_t size, loff_t *off)
{
	char buf[16];
	int ret;
	int len;
	struct ipc *ipc = file->private_data;
	long on;

	len = size >= sizeof(buf) ? (sizeof(buf) - 1) : size;
	ret = copy_from_user(buf, data, len);
	buf[len] = 0;
	if (ret > 0)
		return -EFAULT;

	ret = kstrtol(buf, 0, &on);
	if (ret < 0)
		return -EFAULT;

	log_info("power %s\n", on ? "on" : "off");

	if (on) {
		volatile unsigned int *mcu_reg;
		if (!ipc_registers) {
			printk("vdec: do suspend first\n");
			return -1;
		}
		printk("vdec: resume\n");

		/* restore ipc registers */
		memcpy(ipc->ipc_base, ipc_registers, 0x100);
		kfree(ipc_registers);
		ipc_registers = NULL;

		/* halt & reset & release halt mcu */
		mcu_reg = ioremap(MCU_REG_BASE, 16);
		mcu_write_mask(mcu_reg, 1 << 0, 1 << 0);
		mcu_write_mask(mcu_reg, 1 << 28, 1 << 28);
		mcu_write_mask(mcu_reg, 1 << 2, 1 << 2);
		mcu_write_mask(mcu_reg, 0, 1 << 0);
		iounmap(mcu_reg);

		printk("vdec: resume done\n");
	} else {
		printk("vdec: suspend\n");

		/* send suspend */
		ipc_send(ipc, ipc_vdec_type_suspend, 0, 0, 0, NULL);

		/* get resume address */
		do {
			volatile uint32_t *resume_addr;

			resume_addr = ((uint32_t *)ipc->ipc_base) + 0x80 / 4;

			if (*resume_addr != 0) {
				printk("vdec:xtensa suspended. resume at 0x%x\n", *resume_addr);
				break;
			}
		} while (1);

		/* store ipc registers */
		ipc_registers = kmalloc(0x100, GFP_ATOMIC);
		memcpy(ipc_registers, ipc->ipc_base, 0x100);
		printk("vdec: suspend done\n");
	}

	return size;
}

static struct file_operations power_fops = {
	.open = power_open,
	.write = power_write,
};

static int vdisp_open(struct inode *inode, struct file *file)
{
	int ret;
	int name;

#if (LINUX_VERSION_CODE < KERNEL_VERSION(3, 10, 0))
	struct proc_dir_entry *dp;
	dp = PDE(inode);
	name = (int)dp->data;
#else
	name = (int)(long)PDE_DATA(inode);
#endif

	ret = mutex_lock_interruptible(&dev->pipe.lock);
	if (ret != 0) {
		log_info("cannot get mutex. %d\n", ret);
		return ret;
	}

	ipc_send(&dev->ipc, ipc_vdec_type_proc_vdisp, name, reader_count, 0, NULL);
	sprintf(last_magic, "ENDOFREAD_%04d\n", reader_count);
	memset(last_magic_tmp, 0, sizeof(last_magic_tmp));
	reader_count++;
	reader_count %= 10000;

	return 0;
}

static struct file_operations vdisp_fops = {
	.open = vdisp_open,
	.read = reader_read,
	.release = reader_release,
};

static struct proc_dir_entry *vdec_root;
static struct proc_dir_entry *vout_root;
static struct proc_dir_entry *vdisp_root;

int lproc_vdec_make(struct vdec_priv *p)
{
	static int open_count;
	static struct proc_dir_entry *last_created;
	static DEFINE_MUTEX(init_lock);

	sprintf(p->proc_name, "%08d_%p", open_count, p);
	log_info("p:%p, proc dir name %s\n", p, p->proc_name);

	p->proc_entry = proc_mkdir(p->proc_name, vdec_root);
	proc_create_data("status", 0440, p->proc_entry, &reader_fops, p);

	mutex_lock(&init_lock);
	if (last_created)
		remove_proc_entry("last_created", vdec_root);
	last_created = proc_symlink("last_created", vdec_root, p->proc_name);

	open_count++;

	mutex_unlock(&init_lock);

	return 0;
}

int lproc_vdec_rm(struct vdec_priv *p)
{
	remove_proc_entry("status", p->proc_entry);
	remove_proc_entry(p->proc_name, vdec_root);

	return 0;
}

int lproc_vout_make(struct vdec_priv *p)
{
	static int open_count;
	static struct proc_dir_entry *last_created;
	static DEFINE_MUTEX(init_lock);

	sprintf(p->proc_name, "%08d_%p", open_count, p);
	log_info("p:%p, proc dir name %s\n", p, p->proc_name);

	p->proc_entry = proc_mkdir(p->proc_name, vout_root);
	proc_create_data("status", 0440, p->proc_entry, &reader_fops, p);

	mutex_lock(&init_lock);
	if (last_created)
		remove_proc_entry("last_created", vout_root);
	last_created = proc_symlink("last_created", vout_root, p->proc_name);

	open_count++;

	mutex_unlock(&init_lock);

	return 0;
}

int lproc_vout_rm(struct vdec_priv *p)
{
	remove_proc_entry("status", p->proc_entry);
	remove_proc_entry(p->proc_name, vout_root);

	return 0;
}

int lproc_init(struct ipc *ipc)
{
	vdec_root = proc_mkdir("lxvdec", NULL);
	vout_root = proc_mkdir("lxvo", NULL);
	vdisp_root = proc_mkdir("vdisp", vout_root);

	proc_create_data("power", 0640, vdec_root, &power_fops, ipc);
	proc_create_data("deif", 0440, vdisp_root, &vdisp_fops, (void *)1);
	proc_create_data("rate", 0440, vdisp_root, &vdisp_fops, (void *)2);
	proc_create_data("sync", 0440, vdisp_root, &vdisp_fops, (void *)3);
	proc_create_data("vdisp", 0440, vdisp_root, &vdisp_fops, (void *)4);
	proc_create_data("vsync", 0440, vdisp_root, &vdisp_fops, (void *)5);

	dev = container_of(ipc, struct dev, ipc);

	return 0;
}
