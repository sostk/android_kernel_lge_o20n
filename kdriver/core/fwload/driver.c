
#include <linux/version.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/io.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/seq_file.h>
#include <linux/proc_fs.h>
#include <linux/platform_device.h>
#include <linux/vmalloc.h>

#include "fwload.h"
#include "fwload_drv.h"

#define debug(fmt,args...)	do{ if (debug_level > 0) printk(KERN_DEBUG"%16s.%d: "fmt,__func__,__LINE__,##args); }while(0)
#define info(fmt,args...)	printk(KERN_INFO"%16s.%d: "fmt,__func__,__LINE__,##args)
#define error(fmt,args...)	printk(KERN_ERR"%16s.%d: "fmt,__func__,__LINE__,##args)

static int debug_level = 1;
module_param(debug_level, int, 0640);

static int ram_size = 16 * 1024 * 1024;
module_param(ram_size, int, 0440);

static int major = 1212;
module_param(major, int, 0440);

struct mcu_control {
	fwload_callback_t cb;

	struct mcu *mcu;
	struct proc_dir_entry *proc;
	struct proc_dir_entry *proc_img;
	struct platform_device pdev;
	struct mcu_control *next;
	char dname[0];
};

static struct mcu_control *mcu_root;
static struct mcu_control *search_mc(const char *name);

struct image *fwload_search_image(struct mcu *m, const char *img_name)
{
	struct image *img;

	list_for_each_entry(img, &m->images, list) {
		if (!strcmp(img->name, img_name))
			return img;
	}

	return NULL;
}

EXPORT_SYMBOL(fwload_search_image);

struct image *fwload_search_image2(const char *mcu_name, const char *img_name)
{
	struct mcu_control *mc;

	mc = search_mc(mcu_name);
	if (!mc)
		return NULL;

	return fwload_search_image(mc->mcu, img_name);
}

EXPORT_SYMBOL(fwload_search_image2);

void fwload_free_image(struct mcu *m, struct image *r)
{
	if (r->backup)
		vfree(r->backup);

	r->backup = NULL;
	r->backup_size = 0;
}

EXPORT_SYMBOL(fwload_free_image);

void fwload_free_image2(const char *mcu_name, struct image *r)
{
	struct mcu_control *mc;

	mc = search_mc(mcu_name);
	if (!mc)
		return;

	fwload_free_image(mc->mcu, r);
}

EXPORT_SYMBOL(fwload_free_image2);

void fwload_free_imagen(struct mcu *m, const char *img_name)
{
	struct image *img;

	img = fwload_search_image(m, img_name);
	if (!img)
		return;

	fwload_free_image(m, img);
}

EXPORT_SYMBOL(fwload_free_imagen);

void fwload_free_imagen2(const char *mcu_name, const char *img_name)
{
	struct mcu_control *mc;

	mc = search_mc(mcu_name);
	if (!mc)
		return;

	fwload_free_imagen(mc->mcu, img_name);
}

EXPORT_SYMBOL(fwload_free_imagen2);

void fwload_free_image_all(struct mcu *m)
{
	struct image *img, *n;

	list_for_each_entry_safe(img, n, &m->images, list) {
		fwload_free_image(m, img);
	}
}

EXPORT_SYMBOL(fwload_free_image_all);

int fwload_copy_to_ddr(struct mcu *m, struct image *r)
{
	if (m->copy_to_ddr)
		return m->copy_to_ddr(m, r);

	if (!r) {
		r = fwload_search_image(m, "rom");
		if (!r) {
			error("no rom image at %s\n", m->name);
			return -EINVAL;
		}
	}

	memcpy(r->load_addr, r->backup, r->backup_size);
	return 0;
}

EXPORT_SYMBOL(fwload_copy_to_ddr);

int fwload_copy_to_ddr2(const char *mcu_name, struct image *r)
{
	struct mcu_control *mc;

	mc = search_mc(mcu_name);
	if (!mc)
		return -EINVAL;

	return fwload_copy_to_ddr(mc->mcu, r);
}

EXPORT_SYMBOL(fwload_copy_to_ddr2);

static int img_open(struct inode *inode, struct file *file)
{
	struct image *img = (struct image *)PDE_DATA(inode);

	file->private_data = img;

	mutex_lock(&img->lock);
	inode->i_size = img->backup_size;

	return 0;
}

static int img_release(struct inode *inode, struct file *file)
{
	struct image *img = file->private_data;

	mutex_unlock(&img->lock);
	return 0;
}

static ssize_t img_read(struct file *file, char __user * data, size_t size,
			loff_t * off)
{
	struct image *img = file->private_data;
	ssize_t read_size;
	int ret;

	if (img->backup_size <= *off)
		return 0;

	read_size = img->backup_size - *off;
	if (read_size > size)
		read_size = size;

	ret = copy_to_user(data, img->backup + *off, read_size);
	if (ret > 0)
		return -EFAULT;

	*off += read_size;
	return read_size;
}

static struct file_operations image_fops = {
	.open = img_open,
	.release = img_release,
	.read = img_read,
	.llseek = default_llseek,
};

static int backup_image(struct mcu *m, const char *img_name, const void *data,
			int size, bool from_user)
{
	struct mcu_control *mc = m->control;
	struct image *img;
	int ret = 0;
	debug("load %s image on %s, size %d\n", img_name, m->name, size);

	/* get struct image */
	img = fwload_search_image(m, img_name);
	if (!img) {
		img = kzalloc(sizeof(*img), GFP_KERNEL);
		if (!img) {
			error("no mem for image %s\n", img_name);
			return -ENOMEM;
		}

		strncpy(img->name, img_name, sizeof(img->name));
		mutex_init(&img->lock);
		proc_create_data(img->name, 0440, mc->proc_img, &image_fops,
				 (void *)img);

		list_add_tail(&img->list, &m->images);
	}

	/* copy to backup memory */
	mutex_lock(&img->lock);

	if (img->backup) {
		vfree(img->backup);
		img->backup = NULL;
		img->backup_size = 0;

		debug("release %s memory\n", img->name);
	}

	if (data && size > 0) {
		img->backup = vmalloc(size);
		if (!img->backup) {
			error("vmalloc failed. %d\n", size);
			ret = -ENOMEM;
			goto done;
		}

		if (from_user) {
			ret = copy_from_user(img->backup, data, size);
			if (ret > 0) {
				error("memcpy failed\n");
				vfree(img->backup);
				img->backup = NULL;
				ret = -EFAULT;
				goto done;
			}
		} else
			memcpy(img->backup, data, size);
		img->backup_size = size;
	} else
		debug("no loading image for %s on %s\n", img->name, m->name);

 done:
	mutex_unlock(&img->lock);
	return ret;
}

int fwload_backup_image(struct mcu *m, const char *img_name, const void *data,
			int size)
{
	return backup_image(m, img_name, data, size, false);
}

EXPORT_SYMBOL(fwload_backup_image);

int fwload_backup_image2(const char *mcu_name, const char *img_name,
			 const void *data, int size)
{
	struct mcu_control *mc;

	mc = search_mc(mcu_name);
	if (!mc)
		return -EINVAL;

	return backup_image(mc->mcu, img_name, data, size, false);
}

EXPORT_SYMBOL(fwload_backup_image2);

int fwload_backup_image2_user(const char *mcu_name, const char *img_name,
			      const void *data, int size)
{
	struct mcu_control *mc;

	mc = search_mc(mcu_name);
	if (!mc)
		return -EINVAL;

	return backup_image(mc->mcu, img_name, data, size, true);
}

EXPORT_SYMBOL(fwload_backup_image2_user);

static int hw_halt(struct mcu *m, int hold)
{
	info("%s halt for %s\n", hold ? "hold" : "release", m->name);

	if (m->control->cb) {
		info("event callback for halt %s, %s\n",
		     hold ? "hold" : "release", m->name);
		m->control->cb(m->name,
			       hold ? fwload_event_halt_hold :
			       fwload_event_halt_release);
	}

	if (m->halt)
		m->halt(m, hold);
	else
		error("no halt operation for %s\n", m->name);

	return 0;
}

static int hw_reset(struct mcu *m, int hold)
{
	info("%s reset for %s\n", hold ? "hold" : "release", m->name);

	if (m->control->cb && hold) {
		info("event callback for reset, %s\n", m->name);
		m->control->cb(m->name, fwload_event_reset);
	}

	if (m->reset)
		m->reset(m, hold);
	else
		error("no reset operation for %s\n", m->name);

	return 0;
}

static int prepare_run(struct mcu *m)
{
	if (m->prepare_run && m->prepare_run(m) < 0) {
		error("reset not ready for %s\n", m->name);
		return -EINVAL;
	}

	return 0;
}

static int reset_run(struct mcu *m)
{
	int ret;

	ret = prepare_run(m);
	if (ret < 0)
		return ret;

	/* do reset */
	hw_halt(m, 1);
	ret = fwload_copy_to_ddr(m, NULL);
	hw_reset(m, 1);
	hw_reset(m, 0);

	if (ret < 0)
		error("firmware load failed. %d\n", ret);
	else
		info("reset %s done.\n", m->name);

	hw_halt(m, 0);

	return ret;
}

static struct mcu_control *search_mc(const char *name)
{
	struct mcu_control *mc;

	mc = mcu_root;
	while (mc) {
		if (mc->mcu && !strcmp(mc->mcu->name, name))
			break;
		mc = mc->next;
	}
	if (!mc)
		error("no such mcu, %s\n", name);
	return mc;
}

int fwload_register_callback(const char *name, fwload_callback_t cb)
{
	struct mcu_control *mc;

	mc = search_mc(name);
	if (!mc) {
		error("no such mcu, %s\n", name);
		return -ENODEV;
	}

	if (mc->cb) {
		error("callback already registered for %s\n", name);
		return -EBUSY;
	}

	mc->cb = cb;

	return 0;
}

EXPORT_SYMBOL(fwload_register_callback);

int fwload_reset(const char *name)
{
	struct mcu_control *mc;

	info("reset %s...\n", name);
	mc = search_mc(name);
	if (!mc) {
		error("no such mcu, %s\n", name);
		return -ENODEV;
	}

	return reset_run(mc->mcu);
}

EXPORT_SYMBOL(fwload_reset);

static int drv_open(struct inode *inode, struct file *file)
{
	int minor = iminor(inode);
	struct mcu_control *mc;

	mc = mcu_root;
	while (mc) {
		if (MINOR(mc->pdev.dev.devt) == minor)
			break;
		mc = mc->next;
	}
	if (!mc) {
		error("no such mcu for minor %d\n", minor);
		return -ENODEV;
	}

	if (mc->mcu == NULL) {
		error("the MCU is not initialized.\n");
		return -ENODEV;
	}

	if (!try_module_get(mc->mcu->owner)) {
		error("no module for the MCU\n");
		return -EINVAL;
	}

	file->private_data = mc->mcu;

	return 0;
}

static long drv_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	union {
		struct fwload_image image;
		struct fwload_image2 image2;
	} a;
	int ret = 0;
	struct mcu *m = file->private_data;

	if (_IOC_TYPE(cmd) != FWLOAD_IOCTL_TYPE) {
		error("invalid magic. magic=0x%02x\n", _IOC_TYPE(cmd));
		return -ENOIOCTLCMD;
	}
	if (_IOC_DIR(cmd) & _IOC_WRITE) {
		int r;

		debug("copy %d bytes\n", _IOC_SIZE(cmd));
		r = copy_from_user(&a, (void *)arg, _IOC_SIZE(cmd));
		if (r) {
			error("copy_from_user failed\n");
			return -EFAULT;
		}
	}

	switch (cmd) {
	case FWLOAD_IOCTL_HALT:
		ret = hw_halt(m, ! !arg);
		break;

	case FWLOAD_IOCTL_RESET:
		ret = hw_reset(m, ! !arg);
		break;

	case FWLOAD_IOCTL_LOAD:{
			struct fwload_image *fwi = &a.image;
			char img_name[32];

			/* determine image name */
			if (fwi->type >= fwload_image_type_custom) {
				snprintf(img_name, sizeof(img_name), "cus%d",
					 fwi->type - fwload_image_type_custom);
			} else {
				const char *type_name;

				if (fwi->type == fwload_image_type_rom)
					type_name = "rom";
				else
					type_name = "ram";

				strncpy(img_name, type_name, sizeof(img_name));
			}

			ret =
			    backup_image(m, img_name, fwi->data, fwi->size,
					 true);
			break;
		}

	case FWLOAD_IOCTL_LOAD2:{
			struct fwload_image2 *fwi2 = &a.image2;

			fwi2->name[sizeof(fwi2->name) - 1] = 0;
			ret =
			    backup_image(m, fwi2->name, fwi2->data, fwi2->size,
					 true);
			break;
		}

	case FWLOAD_IOCTL_RUN:
		ret = reset_run(m);
		break;

	default:
		error("unkonwn ioctl command, %08x\n", cmd);
		return -ENOIOCTLCMD;
	}

	if (ret < 0)
		error("ioctl error %d for cmd %08x\n", ret, cmd);

	if (ret >= 0 && _IOC_DIR(cmd) & _IOC_READ) {
		int r;

		r = copy_to_user((void *)arg, &a, _IOC_SIZE(cmd));
		if (r) {
			error("copy_to_user failed\n");
			return -EFAULT;
		}
	}

	return ret;
}

#ifdef CONFIG_COMPAT
static long drv_compat_ioctl(struct file *file, unsigned int cmd,
			     unsigned long arg)
{
	long ret;

	switch (cmd) {
	case FWLOAD_IOCTL_LOAD:
		{
			struct fwload_image arg_buf;

			ret = copy_from_user(&arg_buf, (void __user *)arg,
					     sizeof(struct fwload_image));
			if (ret) {
				return -EINVAL;
			}

			arg_buf.data = (const unsigned char *)(uintptr_t)
			    arg_buf.compat_data;

			ret = copy_to_user((void __user *)arg, &arg_buf,
					   sizeof(struct fwload_image));
			if (ret) {
				return -EINVAL;
			}

			break;
		}
	case FWLOAD_IOCTL_LOAD2:
		{
			struct fwload_image2 arg_buf;

			ret = copy_from_user(&arg_buf, (void __user *)arg,
					     sizeof(struct fwload_image2));
			if (ret) {
				return -EINVAL;
			}

			arg_buf.data = (const unsigned char *)(uintptr_t)
			    arg_buf.compat_data;

			ret = copy_to_user((void __user *)arg, &arg_buf,
					   sizeof(struct fwload_image2));
			if (ret) {
				return -EINVAL;
			}

			break;
		}
	default:
		{
			break;
		}
	}

	ret = drv_ioctl(file, cmd, arg);

	return ret;
}
#endif

static int drv_release(struct inode *inode, struct file *file)
{
	struct mcu *m = file->private_data;

	module_put(m->owner);

	return 0;
}

static struct file_operations fops = {
	.open = drv_open,
	.unlocked_ioctl = drv_ioctl,
#ifdef CONFIG_COMPAT
	.compat_ioctl = drv_compat_ioctl,
#endif
	.release = drv_release,
};

static void reg_dump(struct seq_file *file,
		     unsigned int *addr, unsigned int size)
{
	int i;

	for (i = 0; i < size / 4;) {
		if (i % 4 == 0)
			seq_printf(file, "%08x:", i * 4);
		seq_printf(file, " %08x", addr[i]);
		i++;
		if (i % 4 == 0)
			seq_printf(file, "\n");
	}
	if (i % 4 != 0)
		seq_printf(file, "\n");
}

static int cr_show(struct seq_file *m, void *data)
{
	struct mcu *mcu = m->private;

	reg_dump(m, (void *)mcu->control_register, mcu->control_register_size);

	return 0;
}

static int cr_open(struct inode *inode, struct file *file)
{
	int ret;
	struct mcu *mcu = (struct mcu *)PDE_DATA(inode);

	if (mcu == NULL) {
		error("the MCU is not initialized.\n");
		return -ENODEV;
	}

	ret = single_open(file, cr_show, mcu);
	if (ret < 0)
		return ret;

	return ret;
}

static struct file_operations control_registers_fops = {
	.open = cr_open,
	.release = single_release,
	.read = seq_read,
	.llseek = seq_lseek,
};

static int uart_open(struct inode *inode, struct file *file)
{
	struct mcu *mcu = (struct mcu *)PDE_DATA(inode);

	if (mcu == NULL) {
		error("the MCU is not initialized.\n");
		return -ENODEV;
	}

	file->private_data = mcu;

	return 0;
}

static ssize_t uart_jtag_write(struct file *file,
			       const char __user * data, size_t size,
			       loff_t * off, int uart)
{
	char buf[16];
	int ret;
	int len;
	struct mcu *m = file->private_data;
	long port;

	len = size >= sizeof(buf) ? (sizeof(buf) - 1) : size;
	ret = copy_from_user(buf, data, len);
	buf[len] = 0;
	if (ret > 0)
		return -EFAULT;

	ret = kstrtol(buf, 0, &port);
	if (ret < 0)
		return -EFAULT;

	info("mcu %s switch to %s %ld\n",
	     m->name, uart ? "uart" : "jtag", port);
	if (uart)
		m->uart(m, (int)port);
	else
		m->jtag(m, (int)port);

	return size;
}

static ssize_t uart_write(struct file *file,
			  const char __user * data, size_t size, loff_t * off)
{
	return uart_jtag_write(file, data, size, off, 1);
}

static ssize_t jtag_write(struct file *file,
			  const char __user * data, size_t size, loff_t * off)
{
	return uart_jtag_write(file, data, size, off, 0);
}

static struct file_operations uart_fops = {
	.open = uart_open,
	.write = uart_write,
};

static struct file_operations jtag_fops = {
	.open = uart_open,
	.write = jtag_write,
};

static struct proc_dir_entry *proc_root;

/* suspend to ram */
static int suspend(struct platform_device *pdev)
{
	struct mcu_control *mcu_control;
	struct mcu *mcu;

	mcu_control = container_of(pdev, struct mcu_control, pdev);
	mcu = mcu_control->mcu;

	printk("fwload: suspend... %s\n", mcu_control->dname);
	if (mcu && mcu->suspend) {
		int ret;

		printk("fwload: suspend %s...\n", mcu->name);
		ret = mcu->suspend(mcu);
		if (ret < 0) {
			printk(KERN_ERR "fwload: suspend failed for %s\n",
			       mcu->name);
			return ret;
		}
	}
	printk("fwload: suspend done.\n");

	return 0;
}

static int resume(struct platform_device *pdev)
{
	struct mcu_control *mcu_control;
	struct mcu *mcu;

	mcu_control = container_of(pdev, struct mcu_control, pdev);
	mcu = mcu_control->mcu;

	printk("fwload: resume... %s\n", mcu_control->dname);
	if (mcu && mcu->resume) {
		int ret;

		printk("fwload: resume %s...\n", mcu->name);
		ret = mcu->resume(mcu);
		if (ret < 0) {
			printk(KERN_ERR "fwload: resume failed for %s\n",
			       mcu->name);
			return ret;
		}
	}
	printk("fwload: resume done.\n");

	return 0;
}

/* hivernation */
static int freeze(struct platform_device *pdev)
{
	struct mcu_control *mcu_control;
	struct mcu *mcu;

	mcu_control = container_of(pdev, struct mcu_control, pdev);
	mcu = mcu_control->mcu;

	printk("fwload: freeze... %s\n", mcu_control->dname);
	if (mcu && mcu->freeze) {
		int ret;

		printk("fwload: freeze %s...\n", mcu->name);
		ret = mcu->freeze(mcu);
		if (ret < 0) {
			printk(KERN_ERR "fwload: freeze failed for %s\n",
			       mcu->name);
			return ret;
		}
	}
	printk("fwload: freeze done.\n");

	return 0;
}

static int thaw(struct platform_device *pdev)
{
	struct mcu_control *mcu_control;
	struct mcu *mcu;

	mcu_control = container_of(pdev, struct mcu_control, pdev);
	mcu = mcu_control->mcu;

	printk("fwload: thaw... %s\n", mcu_control->dname);
	if (mcu && mcu->thaw) {
		int ret;

		printk("fwload: thaw %s...\n", mcu->name);
		ret = mcu->thaw(mcu);
		if (ret < 0) {
			printk(KERN_ERR "fwload: thaw failed for %s\n",
			       mcu->name);
			return ret;
		}
	}
	printk("fwload: thaw done.\n");

	return 0;
}

static int restore(struct platform_device *pdev)
{
	struct mcu_control *mcu_control;
	struct mcu *mcu;

	mcu_control = container_of(pdev, struct mcu_control, pdev);
	mcu = mcu_control->mcu;

	printk("fwload: restore... %s\n", mcu_control->dname);
	if (mcu && mcu->restore) {
		int ret;

		printk("fwload: restore %s...\n", mcu->name);
		ret = mcu->restore(mcu);
		if (ret < 0) {
			printk(KERN_ERR "fwload: restore failed for %s\n",
			       mcu->name);
			return ret;
		}
	}
	printk("fwload: restore done.\n");

	return 0;
}

#define define_fwload_pmops(fn) \
static int fwload_##fn(struct device *dev) \
{ \
	struct platform_device *pdev = to_platform_device(dev); \
	struct mcu_control *mcu_control = container_of(pdev, struct mcu_control, pdev); \
	struct mcu *mcu = mcu_control->mcu; \
	if (mcu->pm && mcu->pm->fn) \
		return mcu->pm->fn(dev); \
	return 0; \
}

#define define_fwload_pmops_void(fn) \
static void fwload_##fn(struct device *dev) \
{ \
	struct platform_device *pdev = to_platform_device(dev); \
	struct mcu_control *mcu_control = container_of(pdev, struct mcu_control, pdev); \
	struct mcu *mcu = mcu_control->mcu; \
	if (mcu->pm && mcu->pm->fn) { \
		mcu->pm->fn(dev); \
		return; \
	} \
	return; \
}

#define define_fwload_pmops_old(fn, code_else) \
static int fwload_##fn(struct device *dev) \
{ \
	struct platform_device *pdev = to_platform_device(dev); \
	struct mcu_control *mcu_control = container_of(pdev, struct mcu_control, pdev); \
	struct mcu *mcu = mcu_control->mcu; \
	if (mcu->pm && mcu->pm->fn) \
		return mcu->pm->fn(dev); \
	code_else; \
}

define_fwload_pmops(prepare);
define_fwload_pmops_void(complete);
define_fwload_pmops(suspend);
define_fwload_pmops_old(resume, return resume(to_platform_device(dev)););
define_fwload_pmops_old(freeze, return freeze(to_platform_device(dev)););
define_fwload_pmops_old(thaw, return thaw(to_platform_device(dev)););
define_fwload_pmops(poweroff);
define_fwload_pmops(restore);
define_fwload_pmops(suspend_late);
define_fwload_pmops(resume_early);
define_fwload_pmops(freeze_late);
define_fwload_pmops(thaw_early);
define_fwload_pmops(poweroff_late);
define_fwload_pmops(restore_early);
define_fwload_pmops_old(suspend_noirq,
			return suspend(to_platform_device(dev)););
define_fwload_pmops(resume_noirq);
define_fwload_pmops(freeze_noirq);
define_fwload_pmops(thaw_noirq);
define_fwload_pmops(poweroff_noirq);
define_fwload_pmops_old(restore_noirq,
			return restore(to_platform_device(dev)););
define_fwload_pmops(runtime_suspend);
define_fwload_pmops(runtime_resume);
define_fwload_pmops(runtime_idle);

static struct dev_pm_ops pm_ops = {
#define define_fwload_pmmem(fn) .fn = fwload_##fn
	define_fwload_pmmem(prepare),
	define_fwload_pmmem(complete),
	define_fwload_pmmem(prepare),
	define_fwload_pmmem(complete),
	define_fwload_pmmem(suspend),
	define_fwload_pmmem(resume),
	define_fwload_pmmem(freeze),
	define_fwload_pmmem(thaw),
	define_fwload_pmmem(poweroff),
	define_fwload_pmmem(restore),
	define_fwload_pmmem(suspend_late),
	define_fwload_pmmem(resume_early),
	define_fwload_pmmem(freeze_late),
	define_fwload_pmmem(thaw_early),
	define_fwload_pmmem(poweroff_late),
	define_fwload_pmmem(restore_early),
	define_fwload_pmmem(suspend_noirq),
	define_fwload_pmmem(resume_noirq),
	define_fwload_pmmem(freeze_noirq),
	define_fwload_pmmem(thaw_noirq),
	define_fwload_pmmem(poweroff_noirq),
	define_fwload_pmmem(restore_noirq),
	define_fwload_pmmem(runtime_suspend),
	define_fwload_pmmem(runtime_resume),
	define_fwload_pmmem(runtime_idle),
};

static int fwload_probe(struct platform_device *pdev)
{
	struct mcu_control *mcu_control;
	struct mcu *mcu;

	mcu_control = container_of(pdev, struct mcu_control, pdev);
	mcu = mcu_control->mcu;

	info("%s probed\n", mcu->name);

	return 0;
}

static struct platform_driver platform_driver = {
	.probe = fwload_probe,
	.driver = {
		   .name = "fwload",
		   .pm = &pm_ops,
		   },
};

struct mcu *fwload_dev_to_mcu(struct device *dev)
{
	struct platform_device *pdev = to_platform_device(dev);
	struct mcu_control *mcu_control =
	    container_of(pdev, struct mcu_control, pdev);

	return mcu_control->mcu;
}

EXPORT_SYMBOL(fwload_dev_to_mcu);

/*
 * After kexec these processors still run the programs webOS gave them, in memory that other drivers now clear and use for themselves. The
 * sound processor was seen reading from address 0. So stop each one before any driver uses its memory.
 */
static bool fwload_stop_old = true;
module_param(fwload_stop_old, bool, 0444);

int fwload_register(struct mcu *mcu)
{
	static int minor;

	struct mcu_control *mc;
	struct platform_device *pdev;
	int ret;

	mc = kzalloc(sizeof(struct mcu_control) + strlen(mcu->name) +
		     /* "fwload_%s" */ 16, GFP_KERNEL);
	if (!mc) {
		error("no mem\n");
		return -ENOMEM;
	}

	sprintf(mc->dname, "fwload_%s", mcu->name);
	mcu->control = mc;
	mc->mcu = mcu;
	mc->next = mcu_root;
	mcu_root = mc;
	INIT_LIST_HEAD(&mcu->images);

	pdev = &mc->pdev;
	pdev->name = mc->dname;
	pdev->id = PLATFORM_DEVID_NONE;
	device_initialize(&pdev->dev);
	pdev->driver_override = "fwload";
	pdev->dev.devt = MKDEV(major, minor);
	ret = platform_device_add(pdev);
	if (ret < 0) {
		error("cannot add device %s\n", mcu->name);
		return ret;
	}
	minor++;

	ret = mcu->init(mcu);
	if (ret < 0)
		error("%s init failed. %d\n", mcu->name, ret);
	else if (fwload_stop_old && mcu->halt && mcu->reset) {
		mcu->halt(mcu, 1);
		mcu->reset(mcu, 1);
		info("%s stopped until it gets a program\n", mcu->name);
	}

	if (proc_root) {
		mc->proc = proc_mkdir(mcu->name, proc_root);
		if (mc->proc) {
			mc->proc_img = proc_mkdir("image", mc->proc);

			if (mcu->control_register
			    && mcu->control_register_size > 0) {
				proc_create_data("control_registers",
						 0440, mc->proc,
						 &control_registers_fops,
						 (void *)mcu);
			}

			if (mcu->uart) {
				proc_create_data("uart", 0220,
						 mc->proc,
						 &uart_fops, (void *)mcu);
			}

			if (mcu->jtag) {
				proc_create_data("jtag", 0220,
						 mc->proc,
						 &jtag_fops, (void *)mcu);
			}
		}
	}

	info("%s initialized.\n", mcu->name);
	return 0;
}

EXPORT_SYMBOL(fwload_register);

static int fwload_init(void)
{
	int ret;

	printk("fwload init.\n");

	proc_root = proc_mkdir("mcu", NULL);

	ret = platform_driver_register(&platform_driver);
	if (ret) {
		error("platform_driver_register failed, %d\n", ret);
		return ret;
	}

	/* register char. dev. */
	ret = register_chrdev(major, "fwload", &fops);
	if (ret < 0) {
		error("register_chrdev failed\n");
		return ret;
	}
	if (major == 0)
		major = ret;
	debug("major %d\n", major);

	return 0;
}

static void fwload_exit(void)
{
	info("exit.\n");

	while (mcu_root) {
		struct mcu_control *mc = mcu_root;

		mcu_root = mc->next;

		if (!mc->mcu) {
			info("no mcu.\n");
			continue;
		}

		info("cleanup %s\n", mc->mcu->name);
		if (mc->proc) {
			struct mcu *m = mc->mcu;

			if (m->control_register && m->control_register_size > 0)
				remove_proc_entry("control_registers",
						  mc->proc);

			if (m->uart)
				remove_proc_entry("uart", mc->proc);

			remove_proc_entry(mc->mcu->name, proc_root);
		}
		if (mc->mcu->cleanup)
			mc->mcu->cleanup(mc->mcu);
		platform_device_unregister(&mc->pdev);
	}

	remove_proc_entry("mcu", NULL);
	unregister_chrdev(major, "fwload");
	platform_driver_unregister(&platform_driver);
}

MODULE_LICENSE("GPL");
module_init(fwload_init);
module_exit(fwload_exit);
