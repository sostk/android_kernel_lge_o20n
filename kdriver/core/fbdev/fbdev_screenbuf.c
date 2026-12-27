/*
 * SPDX-License-Identifier: GPL-2.0
 *
 * Screen memory that the GPU can draw into: a dma-buf in the graphics memory of the display ("surface" pool), and a
 * flip to it. Then a finished picture needs no copy. The flip takes only buffers from here, never an address.
 */
#include <linux/atomic.h>
#include <linux/dma-buf.h>
#include <linux/err.h>
#include <linux/fcntl.h>
#include <linux/mm.h>
#include <linux/scatterlist.h>
#include <linux/slab.h>

#ifdef SCREENBUF_TEST	/* test module for the emulator, see there */
#include "screenbuf_test.h"
#else
#include "fbdev_impl.h"
#include "hma_alloc.h"
#include "os_util.h"
#endif
#include "fbdev_screenbuf.h"

#define SCREENBUF_MAX_NUM	8			/* SurfaceFlinger takes 3, and 3 more when it starts again */
#define SCREENBUF_MAX_SIZE	(16 << 20)
#define SCREENBUF_POOL		"surface"

struct screenbuf
{
	phys_addr_t	phys;
	size_t		size;
};

static atomic_t			screenbuf_num = ATOMIC_INIT(0);
static struct dma_buf*	screenbuf_shown;	/* on the screen now. fbmem's lock (lock_fb_info) guards it */

static struct sg_table* screenbuf_map_dma(struct dma_buf_attachment* at, enum dma_data_direction dir)
{
	struct screenbuf*	b = at->dmabuf->priv;
	struct sg_table*	t = kzalloc(sizeof(*t), GFP_KERNEL);

	if (!t) return ERR_PTR(-ENOMEM);
	if (sg_alloc_table(t, 1, GFP_KERNEL))
	{
		kfree(t);
		return ERR_PTR(-ENOMEM);
	}
	/* one piece, and nobody has it in a cache: see screenbuf_mmap */
	sg_set_page(t->sgl, pfn_to_page(PFN_DOWN(b->phys)), b->size, 0);
	sg_dma_address(t->sgl) = b->phys;
	sg_dma_len(t->sgl) = b->size;
	return t;
}

static void screenbuf_unmap_dma(struct dma_buf_attachment* at, struct sg_table* t, enum dma_data_direction dir)
{
	sg_free_table(t);
	kfree(t);
}

static int screenbuf_mmap(struct dma_buf* d, struct vm_area_struct* vma)
{
	struct screenbuf*	b = d->priv;
	unsigned long		size = vma->vm_end - vma->vm_start;
	unsigned long		pages = PAGE_ALIGN(b->size) >> PAGE_SHIFT;

	if (vma->vm_pgoff > pages || (size >> PAGE_SHIFT) > pages - vma->vm_pgoff) return -EINVAL;
	vma->vm_flags |= VM_IO | VM_DONTEXPAND | VM_DONTDUMP;
	vma->vm_page_prot = pgprot_writecombine(vma->vm_page_prot);
	return remap_pfn_range(vma, vma->vm_start, PFN_DOWN(b->phys) + vma->vm_pgoff, size, vma->vm_page_prot);
}

/* dma_buf_export asks for these two. The only kernel mapping of this memory is a cached one, so: no */
static void* screenbuf_kmap(struct dma_buf* d, unsigned long page)
{
	return NULL;
}

static void screenbuf_release(struct dma_buf* d)
{
	struct screenbuf* b = d->priv;

	hma_free(SCREENBUF_POOL, b->phys);
	kfree(b);
	atomic_dec(&screenbuf_num);
}

static const struct dma_buf_ops screenbuf_ops =
{
	.map_dma_buf	= screenbuf_map_dma,
	.unmap_dma_buf	= screenbuf_unmap_dma,
	.mmap			= screenbuf_mmap,
	.kmap			= screenbuf_kmap,
	.kmap_atomic	= screenbuf_kmap,
	.release		= screenbuf_release,
};

/* black, and out of the processor's cache */
static int screenbuf_clear(struct screenbuf* b)
{
	OS_CACHE_MAP_T	map;
	int				rc;

	memset(&map, 0, sizeof(map));
	if (OS_OpenCacheMap(&map, (ULONG)b->phys, b->size) != RET_OK) return -ENOMEM;
	memset(map.virt_addr, 0, b->size);
	rc = OS_CleanCacheMap(&map, 0, b->size);
	OS_CloseCacheMap(&map);
	return rc == RET_OK ? 0 : -EIO;
}

/** @return a new file descriptor, or an error */
int FBDEV_ScreenBufAlloc(size_t size)
{
	DEFINE_DMA_BUF_EXPORT_INFO(info);
	struct screenbuf*	b;
	struct dma_buf*		d;
	int					rc;

	if (!size || size > SCREENBUF_MAX_SIZE) return -EINVAL;
	size = PAGE_ALIGN(size);
	if (atomic_inc_return(&screenbuf_num) > SCREENBUF_MAX_NUM)
	{
		rc = -ENOSPC;
		goto err_num;
	}
	b = kzalloc(sizeof(*b), GFP_KERNEL);
	if (!b)
	{
		rc = -ENOMEM;
		goto err_num;
	}
	b->size = size;
	b->phys = hma_alloc(SCREENBUF_POOL, size, PAGE_SIZE);
	if (!b->phys)
	{
		rc = -ENOMEM;
		goto err_free;
	}
	rc = screenbuf_clear(b);
	if (rc) goto err_mem;

	info.ops	= &screenbuf_ops;
	info.size	= size;
	info.flags	= O_RDWR;
	info.priv	= b;
	d = dma_buf_export(&info);
	if (IS_ERR(d))
	{
		rc = PTR_ERR(d);
		goto err_mem;
	}
	rc = dma_buf_fd(d, O_CLOEXEC);
	if (rc < 0) dma_buf_put(d);		/* frees b too */
	return rc;

err_mem:
	hma_free(SCREENBUF_POOL, b->phys);
err_free:
	kfree(b);
err_num:
	atomic_dec(&screenbuf_num);
	return rc;
}

/** the buffer of a file descriptor, held until FBDEV_ScreenBufShown or FBDEV_ScreenBufPut
 *	@param need [IN] how many bytes the display is going to read
 */
struct dma_buf* FBDEV_ScreenBufGet(int fd, size_t need, u32* phys)
{
	struct dma_buf*		d = dma_buf_get(fd);
	struct screenbuf*	b;

	if (IS_ERR(d)) return d;
	if (d->ops != &screenbuf_ops)
	{
		dma_buf_put(d);
		return ERR_PTR(-EINVAL);
	}
	b = d->priv;
	if (need > b->size)
	{
		dma_buf_put(d);
		return ERR_PTR(-EINVAL);
	}
	*phys = (u32)b->phys;
	return d;
}

void FBDEV_ScreenBufPut(struct dma_buf* d)
{
	dma_buf_put(d);
}

/** d is on the screen now (NULL: the normal framebuffer is), so the one before may go */
void FBDEV_ScreenBufShown(struct dma_buf* d)
{
	struct dma_buf* old = screenbuf_shown;

	screenbuf_shown = d;
	if (old) dma_buf_put(old);
}

int FBDEV_ScreenBufIsShown(void)
{
	return screenbuf_shown != NULL;
}
