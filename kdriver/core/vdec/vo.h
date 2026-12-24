
#ifndef _VO_H
#define _VO_H

#include <linux/kernel.h>

#include "include/vo_kapi.h"
#include "vds/disp_q.h"
#include "vds/vdisp_drv.h"

struct vo {
	int sync;
	int sync2;

	int flushed;
	struct mutex flush_lock;

	int de_id;

	int width;
	int height;
	int stride;
	int container_width;
	int container_height;
	int max_width;
	int max_height;

	int framerate_es_num;
	int framerate_es_den;
	int framerate_container_num;
	int framerate_container_den;
	int force_framerate_num;
	int force_framerate_den;
	enum DISPQ_FRAME_FORMAT frame_format;
	int queue_size;
	int speed;
	struct vo_basetime basetime;
	int basetime_cut;
	int display_offset;
	VDISP_CLK_SRC clock_type;

	/* flags defined at enum vo_flag or FLAG_INTER_*
	 *  0~15: vo_flag. lxvo maintains the flags.
	 * 16~31: FLAGS_INTER_*. internal flags. driver will manage.
	 */
	unsigned int flags;
	spinlock_t flags_lock;

	int frames_written;
	int frames_matched;
	int frames_dropped;
	int frames_freerun;

#define adaptive_queue_max 8
	int constant_delay;
	unsigned int drop_threshold;

	int par_w, par_h;

	/* displayed queue */
	spinlock_t displayed_queue_lock;
	wait_queue_head_t displayed_wait;
	struct vo_displayed_info *displayed_queue;
	int displayed_queue_size;
	volatile int displayed_queue_head;
	volatile int displayed_queue_tail;
	unsigned int displayed_queue_last_written_id;

	char proc_name[64];
	struct proc_dir_entry *proc_entry;
	struct proc_dir_entry *proc_status;
	atomic_t calling_read;
	atomic_t calling_ioctl;
	unsigned int last_ioctl_cmd;

	/* vdo port 0, 1*/
	unsigned int vdo_port;

	unsigned int ts_gap_average;
	unsigned int vsync_xtimes;

	struct vo *next;
	int buf_threshold;
};

typedef struct vo vo_t;

int vo_set_output_info(unsigned int de_id, int width, int height,
					   int framerate_num, int framerate_den, int par_w,
					   int par_h, int progressive);

vo_t *vo_open(void);
int vo_release(vo_t *vo);
long vo_ioctl(vo_t *vo, unsigned int cmd, unsigned long arg, int from_user);
unsigned int vo_poll(struct vo *vo, struct file *file,
					 struct poll_table_struct *pt);

#endif
