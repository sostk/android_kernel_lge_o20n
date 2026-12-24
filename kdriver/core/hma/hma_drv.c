
/**
 * \defgroup hma_drv HMA user level interface driver
 *
 * 사용자 어플리케이션에서 HMA 메모리를 할당하고 반납하도록 도와주는 드라이버이다.
 */
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/mm.h>
#include <linux/device.h>
#include <asm/uaccess.h>
#include <asm/io.h>
#include <asm/cacheflush.h>
#include <asm/pgtable.h>
#include <linux/dma-mapping.h>
#include <linux/dmaengine.h>
#include <linux/version.h>

#include "hma_drv_ext.h"
#include "hma_alloc.h"
#include "hma_drv.h"

#define debug(fmt,args...)	do{ if (debug_level > 0) printk(KERN_DEBUG"%s.%d: "fmt,__func__,__LINE__,##args); }while(0)
#define info(fmt,args...)	printk(KERN_INFO"%s.%d: "fmt,__func__,__LINE__,##args)
#define error(fmt,args...)	printk(KERN_ERR"%s.%d: "fmt,__func__,__LINE__,##args)

static int hma_drv_major = 1819;

static int debug_level;
module_param_named(debug_drv, debug_level, int, 0640);

static int map_noncached = 0;
module_param(map_noncached, int, 0640);

#ifdef CONFIG_MMU
static int map_writecombine = 1;
module_param(map_writecombine, int, 0640);
#endif

hma_drv_hook_open_t hma_drv_hook_open;
hma_drv_hook_ioctl_t hma_drv_hook_ioctl;
hma_drv_hook_release_t hma_drv_hook_release;
int hma_drv_priv_size = sizeof(struct hma_drv_mem_desc);
EXPORT_SYMBOL(hma_drv_hook_open);
EXPORT_SYMBOL(hma_drv_hook_ioctl);
EXPORT_SYMBOL(hma_drv_hook_release);
EXPORT_SYMBOL(hma_drv_priv_size);

static int hma_drv_open(struct inode *inode, struct file *file)
{
	struct hma_drv_mem_desc *desc;

	file->private_data = desc = kcalloc(1, hma_drv_priv_size, GFP_KERNEL);

	if (hma_drv_hook_open)
		hma_drv_hook_open(inode, file);

	debug("open.. desc %p\n", desc);

	return 0;
}

static int hma_drv_release(struct inode *inode, struct file *file)
{
	struct hma_drv_mem_desc *desc = file->private_data;

	debug("close.. desc %p\n", desc);

	if (hma_drv_hook_release)
		hma_drv_hook_release(inode, file);

	if (desc->paddr && !desc->test_addr) {
		debug("paddr %pap\n", &desc->paddr);
		hma_free(desc->poolname[0] ? desc->poolname : NULL,
			 desc->paddr);
	}

	kfree(desc);

	return 0;
}

static int hma_drv_mmap(struct file *file, struct vm_area_struct *vm)
{
	struct hma_drv_mem_desc *desc;
	int ret = -EINVAL;
	int size = (int)(vm->vm_end - vm->vm_start);

	desc = file->private_data;

	if (desc->paddr == 0) {
		error("no paddr\n");
		return -EINVAL;
	}

	/* 메모리가 두개의 page 사이에 걸쳐있을 수 있다 */
	if (size > desc->size + PAGE_SIZE * 2) {
		error("wrong size. %d\n", size);
		return -EINVAL;
	}
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3,10,0))
#ifdef VM_RESERVED
	vm->vm_flags |= VM_RESERVED;	//to prevent swapout
#endif
#else
	vm->vm_flags |= VM_IO | VM_DONTEXPAND | VM_DONTDUMP;	//to prevent swapout
#endif

	if (map_noncached || !desc->cached) {
#ifdef CONFIG_MMU
		if (map_writecombine)
			vm->vm_page_prot =
			    pgprot_writecombine(vm->vm_page_prot);
		else
			vm->vm_page_prot = pgprot_noncached(vm->vm_page_prot);
#endif
		debug("hma alloc noncached\n");
	} else
		debug("hma alloc cached\n");

	ret = remap_pfn_range(vm, vm->vm_start,
			      desc->paddr >> PAGE_SHIFT,
			      size, vm->vm_page_prot);
	if (ret == 0) {
		desc->vma = vm;
		desc->vaddr = (void *)vm->vm_start;
	}

	return ret;
}

static long hma_drv_ioctl(struct file *file,
			  unsigned int cmd, unsigned long arg)
{
	struct hma_drv_mem_desc *desc = file->private_data;
	long ret = 0;
	union args {
		struct hma_ioctl_alloc alloc;
		struct hma_ioctl_cache_ctl cache_ctl;
		int cached;
		struct hma_ioctl_pool_info pool_info;
		struct hma_ioctl_pool_disable pool_disable;
	} a;

	if (hma_drv_hook_ioctl) {
		ret = hma_drv_hook_ioctl(file, cmd, arg);
		if (ret >= 0)
			return ret;
	}

	debug("cmd %08x\n", cmd);
	if (_IOC_TYPE(cmd) != HMA_IOCTL_TYPE) {
		error("wrong ioctl command, %08x\n", cmd);
		return -EINVAL;
	}

	/* copy input data from user land */
	memset(&a, 0, sizeof(a));
	if (_IOC_DIR(cmd) & _IOC_WRITE) {
		int r;

		r = copy_from_user(&a, (void *)arg, _IOC_SIZE(cmd));
		if (r) {
			error("copy_from_user failed. "
			      "cmd %08x, arg %08lx\n", cmd, arg);
			return -EFAULT;
		}
	}

	switch (cmd) {
	case HMA_IOCTL_ALLOC:
		debug("alloc...\n");
		if (desc->paddr) {
			error("already have allocated memory. %pap\n",
			      &desc->paddr);
			ret = -EBUSY;
			break;
		}

		a.alloc.pool[HMA_POOL_LEN - 1] = 0;
		a.alloc.paddr = hma_alloc(a.alloc.pool[0] ? a.alloc.pool : NULL,
					  a.alloc.size, a.alloc.align);
		if (a.alloc.paddr == 0) {
			ret = -ENOMEM;
			break;
		}

		desc->paddr = a.alloc.paddr;
		desc->size = a.alloc.size;
		memcpy(desc->poolname, a.alloc.pool, sizeof(a.alloc.pool));

		debug("alloc... paddr %x\n", a.alloc.paddr);
		break;

	case HMA_IOCTL_SET_TEST_ADDR:
		desc->paddr = a.alloc.paddr;
		desc->size = a.alloc.size;
		desc->test_addr = 1;
		memcpy(desc->poolname, a.alloc.pool, sizeof(a.alloc.pool));

		debug("test address... paddr %x(%d)\n",
		      a.alloc.paddr, a.alloc.size);
		break;

	case HMA_IOCTL_CACHED:
		desc->cached = a.cached;
		break;

	case HMA_IOCTL_CACHE_CTL:
#ifdef CONFIG_MMU
		if (a.cache_ctl.operation == HMA_CACHE_INV)	//invalidate cache
		{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4,4,3)
			__dma_map_area(desc->vaddr + a.cache_ctl.offset,
				       a.cache_ctl.size, DMA_FROM_DEVICE);
#else
			dmac_map_area(desc->vaddr + a.cache_ctl.offset,
				      a.cache_ctl.size, DMA_FROM_DEVICE);
#endif
#ifndef __aarch64__
			outer_inv_range((phys_addr_t) desc->paddr +
					a.cache_ctl.offset,
					(phys_addr_t) desc->paddr +
					a.cache_ctl.offset + a.cache_ctl.size);
#endif
		} else if (a.cache_ctl.operation == HMA_CACHE_CLEAN)	//clean cache
		{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4,4,3)
			__dma_map_area(desc->vaddr + a.cache_ctl.offset,
				       a.cache_ctl.size, DMA_TO_DEVICE);
#else
			dmac_map_area(desc->vaddr + a.cache_ctl.offset,
				      a.cache_ctl.size, DMA_TO_DEVICE);
#endif
#ifndef __aarch64__
			outer_clean_range((phys_addr_t) desc->paddr +
					  a.cache_ctl.offset,
					  (phys_addr_t) desc->paddr +
					  a.cache_ctl.offset +
					  a.cache_ctl.size);
#endif
		} else		//FIXME : flush 추가
		{
			error("invalid cache operation\n");
			return -EINVAL;
		}
#endif
		break;

	case HMA_IOCTL_GET_POOL_INFO:{
			phys_addr_t addr;

			a.pool_info.pool[HMA_POOL_LEN - 1] = 0;
			addr = 0;
			ret =
			    hma_pool_info(a.pool_info.pool, &addr,
					  &a.pool_info.size);
			a.pool_info.addr = addr;
			debug("pool info, \"%s\", addr:%llx, size:%d\n",
			      a.pool_info.pool,
			      a.pool_info.addr, a.pool_info.size);
			break;
		}

	case HMA_IOCTL_DISABLE:
		a.pool_disable.name[HMA_POOL_LEN - 1] = 0;
		ret = hma_pool_disable(a.pool_disable.name,
				       a.pool_disable.disable);

		info("pool, \"%s\", %s\n", a.pool_disable.name,
		     a.pool_disable.disable ? "disabled" : "enabled");
		break;

	default:
		return -EINVAL;
	}

	/* copy output data to user land */
	if (ret >= 0 && _IOC_DIR(cmd) & _IOC_READ) {
		int r;

		r = copy_to_user((void *)arg, &a, _IOC_SIZE(cmd));
		if (r) {
			error("copy_to_user failed. "
			      "cmd %08x, arg %08lx\n", cmd, arg);
			return -EFAULT;
		}
	}

	return ret;
}

static struct file_operations hma_drv_ops = {
	.open = hma_drv_open,
	.unlocked_ioctl = hma_drv_ioctl,
	.compat_ioctl = hma_drv_ioctl,
	.mmap = hma_drv_mmap,
	.release = hma_drv_release,
};

static struct class *hma_class;
static struct device *hma_device;

static int hma_drv_init(void)
{
	int ret;

	ret = hma_init();
	if (ret < 0)
		return ret;

	ret = register_chrdev(hma_drv_major, "hma_drv", &hma_drv_ops);
	if (ret < 0)
		return ret;
	if (hma_drv_major == 0)
		hma_drv_major = ret;
	printk("hma registered on %d\n", hma_drv_major);

	hma_class = class_create(THIS_MODULE, "hma");
	hma_device =
	    device_create(hma_class, NULL, MKDEV(hma_drv_major, 0), NULL,
			  "hma");

	return 0;
}

static void hma_drv_exit(void)
{
	device_destroy(hma_class, MKDEV(hma_drv_major, 0));
	class_destroy(hma_class);

	unregister_chrdev(hma_drv_major, "hma_drv");
	hma_exit();
}

MODULE_LICENSE("GPL");
module_param_named(major, hma_drv_major, int, 0444);

#ifdef MODULE
module_init(hma_drv_init);
module_exit(hma_drv_exit);
#else
subsys_initcall(hma_drv_init);
#endif
