/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _LINUX_C1_SPARE_H
#define _LINUX_C1_SPARE_H
#include <linux/types.h>
/* drivers/staging/webos/c1_spare.c */
unsigned long c1_spare_taken(phys_addr_t start, unsigned long all);
#endif
