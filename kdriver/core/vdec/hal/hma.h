#ifndef _HAL_HMA_H_
#define _HAL_HMA_H_

#ifdef __XTENSA__

extern unsigned int ipc_vdec_alloc_pool(const char *pool, int size,
										unsigned int align, const char *name);
extern void ipc_vdec_free_pool(const char *pool, unsigned int addr);

#define vdec_alloc_pool(pool, size, align, name)                               \
	ipc_vdec_alloc_pool(pool, size, align, name)
#define vdec_free_pool(pool, addr) ipc_vdec_free_pool(pool, addr)

#else

#define vdec_alloc_pool(pool, size, align, name)                               \
	hma_alloc_user(pool, size, align, name)
#define vdec_free_pool(pool, addr) hma_free(pool, addr)

#endif

#endif
