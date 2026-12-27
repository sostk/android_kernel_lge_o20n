#include <linux/module.h>
#include <linux/string.h>

#include "hma_alloc.h"

#include "local/hmalist.h"
#include "ipc_util.h"

#define LOG_NAME vdec_hma
#include "log.h"

/*
 * Where the decoder's pictures go. LG's "vpb" (320 MB) is for copy protected video, the chip lets neither the CPU nor the graphics chip
 * read it, only the display hardware. A decoder with raster pictures is one whose pictures Android reads itself, so while there is one they
 * go to LG's area for ordinary pictures, "photofb" (192 MB, too small for 4K VP9). There is no protected video here.
 */
static char *picture_pool = "photofb";
module_param(picture_pool, charp, 0444);

static atomic_t readers = ATOMIC_INIT(0);

void ipc_hma_reader(bool on)
{
	if (on)
		atomic_inc(&readers);
	else
		atomic_dec(&readers);
}

static const char *real_pool(const char *pool)
{
	return pool && !strcmp(pool, "vpb") && atomic_read(&readers) > 0 ? picture_pool : pool;
}

/* where it is may have changed since, so by its address */
static const char *used_pool(const char *pool, phys_addr_t a)
{
	return pool && !strcmp(pool, "vpb") && in_hmalist(picture_pool, a) ? picture_pool : pool;
}

int ipc_hma_alloc_vdec(unsigned int *priv, unsigned int *arg, int size)
{
	phys_addr_t a;

	a = hma_alloc_user("vdec", arg[0], arg[1], "vdec_mcu");
	log_info("vdec_alloc size:%d(align:%x), ret %pap\n", arg[0], arg[1], &a);
	if (!a) {
		log_warning("alloc failed from vdec\n");
		return 0;
	}

	append_hmalist("vdec", a);

	return (int)a;
}

int ipc_hma_alloc_dpb(unsigned int *priv, unsigned int *arg, int size)
{
	phys_addr_t a;

	const char *pool = real_pool("vpb");

	a = hma_alloc_user(pool, arg[0], arg[1], "vdec_mcu");
	log_info("vdec_alloc_dpb size:%d(align:%x), ret %pap\n", arg[0], arg[1],
			 &a);
	if (!a) {
		log_warning("alloc failed from dpb\n");
		return 0;
	}

	append_hmalist(pool, a);

	return (int)a;
}

int ipc_hma_alloc_pool(unsigned int *priv, unsigned int *_arg, int size)
{
	phys_addr_t a;
	const char *pool, *name;
	uint8_t *p;
	int i;

	char *arg_tmp;
	unsigned int *arg;

	/* use kernel memory for string related kernel functions */
	arg_tmp = kmalloc(size, GFP_KERNEL);
	if (!arg_tmp) {
		log_warning("no mem for %d\n", size);
		return -ENOMEM;
	}
	memcpy_fromio(arg_tmp, _arg, size);
	arg = (void *)arg_tmp;

	p = (uint8_t *)&arg[2];
	pool = p;

	for (i = 0; i < size && p[i]; i++)
		;
	i++;
	if (i >= size) {
		log_warning("Oops. i %d, size %d\n", i, size);
		ipc_dump((unsigned char *)arg, size);
		kfree(arg_tmp);
		return 0;
	}

	name = p + i;

	/* if length == 0, assign NULL */
	if (!*pool)
		pool = NULL;
	if (!*name)
		name = NULL;
	pool = real_pool(pool);

	a = hma_alloc_user(pool, arg[0], arg[1], name);
	log_info("vdec_alloc_pool pool:%s, "
			 "size:%d(align:%x), name:%s, ret %pap\n",
			 pool, arg[0], arg[1], name, &a);
	if (!a) {
		kfree(arg_tmp);
		return 0;
	}

	append_hmalist(pool, a);
	kfree(arg_tmp);

	return (int)a;
}

int ipc_hma_free_vdec(unsigned int *priv, unsigned int *arg, int size)
{
	log_info("vdec_free %x\n", arg[0]);
	remove_hmalist("vdec", arg[0]);
	hma_free("vdec", arg[0]);

	return 0;
}

int ipc_hma_free_dpb(unsigned int *priv, unsigned int *arg, int size)
{
	const char *pool = used_pool("vpb", arg[0]);

	log_info("vdec_free_dpb %x\n", arg[0]);
	remove_hmalist(pool, arg[0]);
	hma_free(pool, arg[0]);

	return 0;
}

int ipc_hma_free_pool(unsigned int *priv, unsigned int *arg, int size)
{
	const char *pool;
	uint8_t *p;

	p = (uint8_t *)&arg[1];
	pool = used_pool(p, arg[0]);

	log_info("vdec_free_pool pool:%s, %x\n", pool, arg[0]);
	remove_hmalist(pool, arg[0]);
	hma_free(pool, arg[0]);

	return 0;
}
