#ifndef _IPC_REMOTE_COMMON_H_
#define _IPC_REMOTE_COMMON_H_

#include <linux/kernel.h>

#include "include/vdec_kapi.h"

//#include "../ipc.h"

struct handle {
	struct list_head list;

	/* vdec */
	vdec_t *dec;
	int dec_poll;
	spinlock_t dec_poll_lock;

	/* vo */
	vo_t *out;
	int out_poll;
	spinlock_t out_poll_lock;
};

struct handle *new_handle(void);
struct handle *search_handle(vdec_t *d, vo_t *o);
int del_handle(vdec_t *d, vo_t *);

#endif
