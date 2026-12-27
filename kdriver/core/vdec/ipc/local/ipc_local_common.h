#ifndef _IPC_LOCAL_COMMON_H_
#define _IPC_LOCAL_COMMON_H_

#include <linux/kernel.h>
#include <linux/proc_fs.h>

#include "include/vdec_kapi.h"

#include "ipc.h"

struct vdec_priv {
	struct list_head list;

	char proc_name[64];
	struct proc_dir_entry *proc_entry;

	/* vdec */
	uint32_t vdec;
	LX_VDEC_BUFFER_INFO_T noti, cpb;
	int vdec_poll;
	wait_queue_head_t vdec_poll_wq;
	unsigned long cpb_vaddr;
	void (*process_poll)(struct vdec_priv *v);
	struct work_struct vdec_read_noti_work;
	int reader; /* its pictures are read by programs, ipc_hma_reader() */
	struct video_device *vdec_video_dev;
	int port;
	struct decoded_buffer decoded_buf;
	spinlock_t decoded_buf_lock;
	struct decoded_buffer displayed_buf;
	spinlock_t displayed_buf_lock;
	unsigned int decoded_count;
	unsigned int displayed_count;
	int v4l2_vdec_status;
	struct list_head userdata_list;
	spinlock_t userdata_list_lock;
	void *priv;

	/* vo */
	uint32_t vo;
	int vo_poll;
	wait_queue_head_t vo_poll_wq;
	void *noti_vaddr;
};

union _es_data {
	LX_VDEC_ES_DATA_T es_data;
	LX_VDEC_ES_DATA_NAL_LIST_T es_data_nal_list;
};

struct vdec_priv *new_priv(void);
void del_priv(struct vdec_priv *p);
void add_priv_list(struct vdec_priv *p);
void del_priv_list(struct vdec_priv *p);
void wake_up_all_priv_list(void);
struct vdec_priv *query_priv_list(uint32_t vdec);
int empty_priv_list(void);

#endif
