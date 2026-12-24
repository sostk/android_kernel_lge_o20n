#ifndef _HMA_H
#define _HMA_H

#define HMA_POOL_LEN	16

#ifdef __KERNEL__

#include <linux/types.h>

typedef enum
{
	hma_pool_status_total_size,
	hma_pool_status_free_size,
	hma_pool_status_max_available_size,
} hma_pool_status_t;

enum hma_pool_type
{
	HMA_POOL,
	CMA_POOL,
	BIGCMA_POOL,
};
/* pool register/unregister */
int hma_pool_register_type (const char *name, phys_addr_t start, int size,
			enum hma_pool_type pool);
int hma_pool_register (const char *name, phys_addr_t start, int size);
void hma_pool_unregister (const char *name);
int hma_pool_disable (const char *name, bool disable);
int hma_pool_info (const char *name, phys_addr_t *start, int *size);
int hma_pool_status (const char *name, hma_pool_status_t type, int *value);
int hma_pool_alias (const char *alias, const char *name);
int hma_pool_cma_lock (const char *name, bool lock);
int hma_pool_fallback (const char *name, const char *fallback);

/* preferred alloc */
phys_addr_t hma_alloc_preferred_user (const char *poolname,
		int size, phys_addr_t preferred, const char *user);
phys_addr_t hma_alloc_preferred (const char *poolname,
		int size, phys_addr_t preferred);
#define hma_alloc_prefered_user(l,s,p,u)	hma_alloc_preferred_user(l,s,p,u)
#define hma_alloc_prefered(l,s,p)		hma_alloc_preferred(l,s,p)

/* physical address based alloc/free */
phys_addr_t hma_alloc_user (const char *poolname,
		int size, int align, const char *user);
phys_addr_t hma_alloc (const char *poolname, int size, int align);
void hma_free (const char *poolname, phys_addr_t addr);

/* key based alloc/free */
unsigned int hma_allock_user (const char *poolname,
		int size, int align,
		const char *user, phys_addr_t *addr);
unsigned int hma_allock (const char *poolname,
		int size, int align,
		phys_addr_t *addr);
int hma_freek (unsigned int key);

#ifdef __XTENSA__
#ifndef ioremap_cache
#ifdef ioremap_cached
#define ioremap_cache(c,s)	ioremap_cached(c,s)
#else
#define ioremap_cache(c,s)	ioremap(c,s)
#endif
#endif

#define hma_map(p,s)		ioremap(p,s)
#define hma_map_cache(p,s)	ioremap_cache(p,s)
#define hma_unmap(v)		iounmap(v)
#else
void *hma_map (phys_addr_t addr, unsigned long size);
void *hma_map_cache (phys_addr_t addr, unsigned long size);
void hma_unmap (void *ptr);
#endif

int hma_init (void);
void hma_exit (void);

#endif

#endif
