/*
 * SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 * Copyright(c) 2013 by LG Electronics Inc.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */
#ifndef _DECODER_H
#define _DECODER_H

#include <linux/spinlock.h>
#include <linux/mutex.h>

#include "include/vdec_kapi.h"
#include "include/vo_kapi.h"

#include "ves/ves.h"
#include "control/control.h"
#include "vds/disp_clear_q.h"
#include "vds/pts_drv.h"

#include "decoded_q.h"
#include "utils.h"

typedef struct {
	wait_queue_head_t wq;

	unsigned int mask;
	int size;
	volatile int head;
	volatile int tail;

	void *data;
#if defined(__XTENSA__)
	phys_addr_t data_phy;
#endif

	spinlock_t write_lock;
	struct mutex read_lock;
} noti_t;

struct dpbdump {
	wait_queue_head_t wq;

	decoded_buffer_t *cur;

	/* for tiled */
	unsigned char *fb;
	int fb_size;

	/* for raster */
	unsigned char *fb_y, *fb_c;
	int fb_size_y, fb_size_c;

	int fb_readed;

	decoded_buffer_t **data;
	int size;
	int head;
	int tail;
};

struct vdec;
struct cpbdump {
	wait_queue_head_t wq;

	unsigned char *addr;

	int (*cpb_read)(struct vdec *);
	int now, readed;
};

struct decoded_info {
	struct vdec *vdec;

	int user;
	struct list_head hash;
	unsigned int hash_key;

	decoded_buffer_t buffer;

	struct decoded_info *next;
};

struct dpb {
	LX_VDEC_FB_T fb;
	struct dpb *next;
};

typedef struct vdec vdec_t;
struct vdec {
	noti_t noti;

	struct file *file;

	LX_VDEC_SRC_T src;
	LX_VDEC_SRC_T src2;
	LX_VDEC_DST_T dest;
	unsigned int preferred_dec;
	LX_VDEC_OUTPUT_PORT vdo_port;

	LX_VDEC_OPMODE_T opmode;
	LX_VDEC_CODEC_T codec;
	LX_VDEC_PIC_SCAN_T scan_mode;

	/* flags defined at lx_vdec_flags_t or FLAGS_INTER_*
	 *  0~15: lx_vdec_flags_t. lxvdec maintains the flags.
	 * 16~31: FLAGS_INTER_*. internal flags. driver will manage.
	 */
	unsigned int flags;
	spinlock_t flags_lock;

	struct mutex submodule_lock;
	spinlock_t submodule_spin_lock;
	spinlock_t submodule_control_spin_lock;

	int userdata_thief;
	/* userdata id */
	unsigned long id;

	int framerate_num_container;
	int framerate_den_container;
	int width_container;
	int height_container;
	LX_VDEC_MEMORY_FORMAT_T output_memory_format;

	struct ion_client *ion_client;
	struct dpb *dpb;
	spinlock_t dpb_lock;
	decoded_buffer_t *wait_dpb;

	/* id for lipsync */
	int port;
	int port_adec;

	/* instance of submodules */
	ves_t *ves;
	ves_t *ves2;
	ves_t *overflowed_ves;
	int sync;
	control_t *control;

	/* codec informations */
	unsigned int cpb_addr;
	unsigned long cpb_vaddr;
	unsigned int cpb_addr2;
	unsigned long cpb_vaddr2;
	dma_addr_t cpb_daddr;
	int cpb_size;
	int cpb_allocated;
	int cpb_allocated2;
	wait_queue_head_t codec_state_changed;

	/* decoded queue */
	decoded_q_t decoded_q;
	struct decoded_info *decoded_infos;
	spinlock_t decoded_buffers_lock;
	int frame_decoded;
	int frame_decoded_all;
	int frame_requested;
	int error_frames;
	int last_display_diff;
	unsigned int last_display_pts;

	/* decoding queue */
	int decoding_queue_size;
	int decoding_queue_slots;
	int flushed;
	int cpb_full_count;
	int flush_on_cpb_full_count;

	/* display informations */
	unsigned long speed;
	spinlock_t speed_change;
	unsigned int match_range;
	unsigned int drop_threshold;

	/* display queue */
	int display_offset;
	int display_q_maxsize;
	int clock_source; /* STC number. -1 for GSTC */
	int gstc_have_cut;

	unsigned int base_stc;
	unsigned int base_pts;

	unsigned int adec_base_stc;
	unsigned int adec_base_pts;

	/* clear queue */
	clear_q_t *clear_q;
	int kick_decoder_count;
	int frame_displaying;
	int frame_matched;
	int frame_dropped;
	int frame_freerun;
	unsigned int last_displayed_pts;

	PTS_MATCH_E match_mode;

	int max_temporal_id;
	int hfr_mode;

	/* dpb/cpb dump, debug */
	spinlock_t dpbdump_lock;
	struct dpbdump dpbdump;
	struct cpbdump cpbdump;

	char proc_name[64];
	struct proc_dir_entry *proc_entry;
	struct proc_dir_entry *proc_status;
	struct proc_dir_entry *proc_cpb_reader;
	struct proc_dir_entry *proc_cpb_writer;
	struct proc_dir_entry *proc_dpb;

	/* extra data address list */
	struct list_head extra_buffer_list;
	spinlock_t extra_buffer_list_lock;
	struct work_struct unref_frame_work;
#if defined(__XTENSA__)
	struct work_struct ipc_vdec_update_poll_work;
#endif

	unsigned char *st2094_10_data;
	unsigned int st2094_10_data_size;

	int hfr_seamless;
	LX_VDEC_FREEZE_PTS_T freeze_pts;

	vdec_t *next;
};

extern struct flag vdec_flags[];

vdec_t *vdec_open(struct file *filp);
int vdec_close(vdec_t *vdec);
long vdec_ioctl(vdec_t *vdec, unsigned int cmd, unsigned long arg,
				int from_user);
unsigned int vdec_poll(vdec_t *vdec, struct file *file,
					   struct poll_table_struct *pt);

int unref_frame_and_kick_decoder_locked(vdec_t *vdec, unsigned int y);
const char *src_name(LX_VDEC_SRC_T s);
const char *codec_name(LX_VDEC_CODEC_T c);
decoded_buffer_t *vdec_search_decoded_buf(unsigned int priv);

#endif
