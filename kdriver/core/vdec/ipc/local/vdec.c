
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

#include "include/vdec_kapi.h"
#include "include/vo_kapi.h"

#include "fwload.h"

#include "hma_alloc.h"
#include "ipc.h"
#include "ipc_vdec.h"
#include "local/ipc_local_common.h"
#include "local/proc.h"
#include "local/hmalist.h"
#include "call.h"

#include "audio_kapi_renderer.h"

//#define LOG_PRINTK
#include "log.h"

#include "hal/vdec_base.h"

static char *vdec_default_dec;
module_param(vdec_default_dec, charp, 0644);

static int vdec_cached_cpb = 1;
module_param(vdec_cached_cpb, int, 0644);

extern struct ipc *ipc;

static int cpb_lock(struct vdec_priv *p, LX_VDEC_BUFFER_OFFSET_T *offset)
{
	if (!p->cpb_vaddr) {
		logm_warning(vdecd, "vdec:%x, no cpb vaddr.\n", p->vdec);
		return -EINVAL;
	}
	if (p->cpb.size < offset->offset1 + offset->size1) {
		logm_warning(vdecd, "vdec:%x, out of CPB. %d, %d\n", p->vdec,
					 offset->offset1, offset->size1);
		return -EINVAL;
	}
	if (offset->size2 > 0) {
		if (offset->offset2) {
			logm_warning(vdecd, "vdec:%x, wrong offset2. %d\n", p->vdec,
						 offset->offset2);
			return -EINVAL;
		}
		if (p->cpb.size < offset->size2) {
			logm_warning(vdecd, "vdec:%x, out of CPB. %d\n", p->vdec,
						 offset->size2);
			return -EINVAL;
		}
	}

	if (offset->size1) {
		void *start;
		unsigned int size;

		logm_debug(vdecd, "vdec:%x, cpb cache inv. %d(%d)\n", p->vdec,
				   offset->offset1, offset->size1);

		start = (void *)(p->cpb_vaddr + offset->offset1);
		size = offset->size1;
		{
			phys_addr_t pstart, pend;

			pstart = p->cpb.addr + offset->offset1;
			pend = pstart += offset->size1;
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 4, 3)
			__dma_map_area(start, size, DMA_FROM_DEVICE);
#else
			dmac_map_area(start, size, DMA_FROM_DEVICE);
#endif
#ifndef __aarch64__
			outer_inv_range(pstart, pend);
#endif
		}
	}

	if (offset->size2) {
		void *start;
		unsigned int size;

		logm_debug(vdecd, "vdec:%x, cpb cache inv. %d(%d)\n", p->vdec,
				   offset->offset2, offset->size2);

		start = (void *)(p->cpb_vaddr + offset->offset2);
		size = offset->size2;
		{
			phys_addr_t pstart, pend;

			pstart = p->cpb.addr + offset->offset2;
			pend = pstart += offset->size2;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 4, 3)
			__dma_map_area(start, size, DMA_FROM_DEVICE);
#else
			dmac_map_area(start, size, DMA_FROM_DEVICE);
#endif
#ifndef __aarch64__
			outer_inv_range(pstart, pend);
#endif
		}
	}

	return 0;
}

static long vdec_ioctl(struct vdec_priv *p, unsigned int cmd, unsigned long arg)
{
	int ret, call_ret;
	int dir;
	unsigned int *data;

	logm_trace(vdecd, "vdec:%x, cmd = %08x (nr=%d)\n", p->vdec, cmd,
			   _IOC_NR(cmd));

	if (_IOC_TYPE(cmd) != LX_VDEC_IOC_MAGIC) {
		logm_warning(vdecd, "invalid type. %x(%x)\n", cmd, _IOC_TYPE(cmd));
		return -ENOIOCTLCMD;
	}

	if (cmd == LX_VDEC_PUT_ES_BUFFER || cmd == LX_VDEC_PUT_ES_BUFFER_NAL_LIST) {
		if (p->cpb.addr && p->cpb_vaddr) {
			union _es_data es_data;
			int ret;

			ret = copy_from_user(&es_data, (void *)arg, _IOC_SIZE(cmd));
			if (ret) {
				logm_warning(vdecd, "vdec:%x, fault\n", p->vdec);
				return -EFAULT;
			} else {
				logm_debug(vdecd, "vdec:%x, cache to device. %lx, %x, %d\n",
						   p->vdec, p->cpb_vaddr, es_data.es_data.buf1_offset,
						   es_data.es_data.buf1_size);
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 4, 3)
				__dma_map_area(
						(void *)(p->cpb_vaddr + es_data.es_data.buf1_offset),
						es_data.es_data.buf1_size, DMA_TO_DEVICE);
#else
				dmac_map_area(
						(void *)(p->cpb_vaddr + es_data.es_data.buf1_offset),
						es_data.es_data.buf1_size, DMA_TO_DEVICE);
#endif
#ifndef __aarch64__
				outer_clean_range(
						(phys_addr_t)p->cpb.addr + es_data.es_data.buf1_offset,
						(phys_addr_t)p->cpb.addr + es_data.es_data.buf1_offset +
								es_data.es_data.buf1_size);
#endif
				if (es_data.es_data.buf2_size > 0) {
					logm_debug(vdecd, "vdec:%x, cache to device. %lx, %x, %d\n",
							   p->vdec, p->cpb_vaddr,
							   es_data.es_data.buf2_offset,
							   es_data.es_data.buf2_size);
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 4, 3)
					__dma_map_area((void *)(p->cpb_vaddr +
											es_data.es_data.buf2_offset),
								   es_data.es_data.buf2_size, DMA_TO_DEVICE);
#else
					dmac_map_area((void *)(p->cpb_vaddr +
										   es_data.es_data.buf2_offset),
								  es_data.es_data.buf2_size, DMA_TO_DEVICE);
#endif
#ifndef __aarch64__
					outer_clean_range((phys_addr_t)p->cpb.addr +
											  es_data.es_data.buf2_offset,
									  (phys_addr_t)p->cpb.addr +
											  es_data.es_data.buf2_offset +
											  es_data.es_data.buf2_size);
#endif
				}
			}
		} else
			logm_warning(vdecd, "vdec:%x, Oops\n", p->vdec);
	}

	if (cmd == LX_VDEC_CPB_LOCK) {
		LX_VDEC_BUFFER_OFFSET_T offset;
		int ret;

		ret = copy_from_user(&offset, (void *)arg, sizeof(offset));
		if (ret) {
			logm_warning(vdecd, "vdec:%x, fault\n", p->vdec);
			return -EFAULT;
		}
		return cpb_lock(p, &offset);
	}

	/* make IPC command and copy argument to parameter area */
	dir = IPC_CALL_DATA_DIR_WR;
	data = kcalloc(8 + _IOC_SIZE(cmd), 1, GFP_KERNEL);
	if (!data) {
		logm_warning(vdecd, "kcalloc failed for ipc argument\n");
		return -ENOMEM;
	}
	data[0] = cmd;
	data[1] = (unsigned int)arg;
	if (_IOC_SIZE(cmd) > 0) {
		if (_IOC_DIR(cmd) & _IOC_WRITE) {
			if (copy_from_user(data + 2, (void *)arg, _IOC_SIZE(cmd))) {
				logm_warning(vdecd, "vdec:%x, copy_from_user failed\n",
							 p->vdec);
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
	call_ret = ipc_call(ipc, p->vdec, ipc_vdec_ioctl, (void *)data,
						8 + _IOC_SIZE(cmd), dir, &ret);
	if (call_ret < 0) {
		logm_error(vdecd, "call failed\n");

		ret = call_ret;
		goto done;
	}

	/* the decoder takes the memory for its pictures later */
	if (cmd == LX_VDEC_SET_OUTPUT_MEMORY_FORMAT && ret >= 0) {
		int on = *(LX_VDEC_MEMORY_FORMAT_T *)(data + 2) == LX_VDEC_MEMORY_FORMAT_RASTER;

		if (xchg(&p->reader, on) != on)
			ipc_hma_reader(on);
	}

	/* copy the argument */
	if (_IOC_SIZE(cmd) > 0 && _IOC_DIR(cmd) & _IOC_READ) {
		if (copy_to_user((void *)arg, data + 2, _IOC_SIZE(cmd))) {
			logm_warning(vdecd, "vdec:%x, copy_to_user failed\n", p->vdec);
			ret = -EFAULT;
			goto done;
		}
	}

	switch (cmd) {
	case LX_VDEC_GET_NOTI_INFO:
	case LX_VDEC_GET_NOTI_INFO_WAIT:
		if (!p->noti.addr) {
			phys_addr_t phys;

			logm_info(vdecd, "vdec:%x, update noti address\n", p->vdec);
			memcpy(&p->noti, data + 2, sizeof(p->noti));

			phys = ipc_vdec_to_phys(ipc, p->noti.addr);
			logm_info(vdecd, "vdec:%x, noti 0x%x(%pap), size %d\n", p->vdec,
					  p->noti.addr, &phys, p->noti.size);

			p->noti.addr = phys;
		}
		break;

	case LX_VDEC_GET_CPB_INFO:
		if (!p->cpb.addr) {
			logm_info(vdecd, "vdec:%x, update cpb address\n", p->vdec);
			memcpy(&p->cpb, data + 2, sizeof(p->cpb));

			logm_info(vdecd, "vdec:%x, cpb 0x%x, size %d\n", p->vdec,
					  p->cpb.addr, p->cpb.size);
		}
		break;

	default:
		break;
	}

done:
	kfree(data);

	return ret;
}

static int vdec_open(struct inode *inode, struct file *filp)
{
	int ret, call_ret;
	struct vdec_priv *p;

	logm_info(vdecd, "vdec:xxxxxxxx, open...\n");

	p = new_priv();
	if (!p)
		return -ENOMEM;
	filp->private_data = p;

	/* open vdec */
	ret = 0;
	call_ret = ipc_call(ipc, 0, ipc_vdec_open, NULL, 0, 0, &ret);
	if (call_ret < 0) {
		logm_error(vdecd, "call failed\n");
		del_priv(p);
		return call_ret;
	}
	p->vdec = ret;
	p->vdec_poll = POLLOUT;
	logm_info(vdecd, "vdec:%x, open.\n", p->vdec);
	if (!p->vdec) {
		logm_warning(vdecd, "vdec:xxxxxxxx, open failed\n");
		del_priv(p);
		return -EIO;
	}

	if (vdec_default_dec && strlen(vdec_default_dec) > 3) {
		uint32_t fcc;

		logm_info(vdecd, "vdec:%x, set default decoder. \"%s\"\n", p->vdec,
				  vdec_default_dec);

		fcc = vdec_default_dec[0];
		fcc |= vdec_default_dec[1] << 8;
		fcc |= vdec_default_dec[2] << 16;
		fcc |= vdec_default_dec[3] << 24;

		vdec_ioctl(p, LX_VDEC_SET_PREFERRED_DEC, fcc);
	}

	add_priv_list(p);

	lproc_vdec_make(p);

	return 0;
}

static int vdec_close(struct inode *inode, struct file *file)
{
	int ret, call_ret;
	struct vdec_priv *p = file->private_data;

	logm_info(vdecd, "vdec:%x, close\n", p->vdec);

	ret = 0;
	call_ret = ipc_call(ipc, p->vdec, ipc_vdec_close, NULL, 0, 0, &ret);
	if (xchg(&p->reader, 0))
		ipc_hma_reader(false);

	lproc_vdec_rm(p);

	del_priv_list(p);
	del_priv(p);

	if (call_ret < 0) {
		logm_error(vdecd, "call failed\n");
		return call_ret;
	}

	return 0;
}

static long _vdec_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	return vdec_ioctl(file->private_data, cmd, arg);
}

#ifdef CONFIG_COMPAT
static long _vdec_compat_ioctl(struct file *file, unsigned int cmd,
							   unsigned long arg)
{
	long ret;

	ret = _vdec_ioctl(file, cmd, arg);

	return ret;
}
#endif

static unsigned int vdec_poll(struct file *file, struct poll_table_struct *pt)
{
	int ret = 0;
	struct vdec_priv *p = file->private_data;

	poll_wait(file, &p->vdec_poll_wq, pt);

	if (p->vdec_poll & POLLIN)
		ret |= POLLIN;
	if (p->vdec_poll & POLLOUT)
		ret |= POLLOUT;
	if (p->vdec_poll & POLLERR)
		ret |= POLLERR;

	return ret;
}

static int mmap_noti(struct vdec_priv *p, struct vm_area_struct *vma)
{
	int length = vma->vm_end - vma->vm_start;

	logm_info(vdecd, "vdec:%x, vm_start %lx, vm_end %lx, noti %x\n", p->vdec,
			  vma->vm_start, vma->vm_end, p->noti.addr);

	if (length != p->noti.size) {
		logm_warning(vdecd, "vdec:%x, wrong noti map size. %d\n", p->vdec,
					 length);
		return -ENXIO;
	}

	vma->vm_flags |= VM_IO;
#ifdef CONFIG_MMU
	vma->vm_page_prot = pgprot_writecombine(vma->vm_page_prot);
#endif

	return remap_pfn_range(vma, vma->vm_start, p->noti.addr >> PAGE_SHIFT,
						   p->noti.size, vma->vm_page_prot);
}

static int mmap_cpb(struct vdec_priv *p, struct vm_area_struct *vma)
{
	int length = vma->vm_end - vma->vm_start;
	int cached_cpb = 0;
	int ret;

	if (!p->cpb.addr) {
		logm_warning(vdecd, "vdec:%x, we dont have cpb yet\n", p->vdec);

		return -ENXIO;
	}

	if (p->cpb.size != length) {
		logm_warning(vdecd, "vdec:%x, wrong cpb size. %d\n", p->vdec, length);

		return -ENXIO;
	}

	vma->vm_flags |= VM_IO;

#ifdef CONFIG_MMU
	if (!vdec_cached_cpb) {
		logm_info(vdecd, "vdec:%x, non cached cpb mapping\n", p->vdec);
		vma->vm_page_prot = pgprot_writecombine(vma->vm_page_prot);
	} else {
		logm_info(vdecd, "vdec:%x, cached cpb mapping\n", p->vdec);
		cached_cpb = 1;
	}
#endif

	ret = remap_pfn_range(vma, vma->vm_start, p->cpb.addr >> PAGE_SHIFT,
						  p->cpb.size, vma->vm_page_prot);

	if (cached_cpb && ret >= 0) {
		p->cpb_vaddr = vma->vm_start;
		logm_info(vdecd, "vdec:%x, cpb vaddr %lx\n", p->vdec, p->cpb_vaddr);
	}

	return ret;
}

static int vdec_mmap(struct file *file, struct vm_area_struct *vma)
{
	struct vdec_priv *p = file->private_data;
	int length = vma->vm_end - vma->vm_start;

	logm_info(vdecd, "vdec:%x, page offset %ld, length %d, map to %lx\n",
			  p->vdec, vma->vm_pgoff, length, vma->vm_start);

	if (vma->vm_pgoff == 0)
		return mmap_noti(p, vma);

	if (vma->vm_pgoff == (p->noti.size >> PAGE_SHIFT))
		return mmap_cpb(p, vma);
	;

	logm_warning(vdecd, "vdec:%x, unknown page offset. %lx\n", p->vdec,
				 vma->vm_pgoff);

	return -ENXIO;
}

//static struct file_operations vdec_fops =
struct file_operations vdec_fops = {
	.open = vdec_open,
	.release = vdec_close,
	.unlocked_ioctl = _vdec_ioctl,
#ifdef CONFIG_COMPAT
	.compat_ioctl = _vdec_compat_ioctl,
#endif
	.poll = vdec_poll,
	.mmap = vdec_mmap,
};
