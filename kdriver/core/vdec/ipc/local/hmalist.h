#ifndef _IPC_HMALIST_H_
#define _IPC_HMALIST_H_

#include <linux/kernel.h>

int append_hmalist(const char *pool, phys_addr_t addr);
int remove_hmalist(const char *pool, phys_addr_t addr);
int remove_hmalist_all(void);
bool in_hmalist(const char *pool, phys_addr_t addr);

/* a decoder whose pictures are read by programs starts or ends */
void ipc_hma_reader(bool on);

#endif
