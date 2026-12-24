
#ifndef _HAL_DMA_H_
#define _HAL_DMA_H_

#include <linux/types.h>

int hal_dma_init(void);
int hal_dma_memcpy(phys_addr_t dest, phys_addr_t src, size_t count);
int hal_dma_memcpyv(void *dest, void *src, size_t count);

#endif
