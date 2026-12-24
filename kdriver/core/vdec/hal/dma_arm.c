
#include <linux/kernel.h>
#include <linux/errno.h>

#define LOG_NAME hal_dma
#define LOG_LEVEL log_level_warning
#include "log.h"

int hal_dma_init(void)
{
	log_warning("not implemented\n");
	return -ENOSYS;
}

int hal_dma_memcpy(phys_addr_t dest, phys_addr_t src, size_t count)
{
	log_warning("not implemented\n");
	return -ENOSYS;
}
EXPORT_SYMBOL(hal_dma_memcpy);

int hal_dma_memcpyv(void *dest, void *src, size_t count)
{
	log_warning("not implemented\n");
	return -ENOSYS;
}
EXPORT_SYMBOL(hal_dma_memcpyv);
