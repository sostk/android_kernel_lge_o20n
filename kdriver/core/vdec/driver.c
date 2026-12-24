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

/**
 * @file
 *
 *  main driver implementation for vdec device.
 *	vdec device will teach you how to make device driver with new platform.
 *
 *  author		seokjoo.lee (seokjoo.lee@lge.com)
 *  version		1.0
 *  date		2009.12.30
 *  note		Additional information.
 *
 *  @addtogroup lg1152_vdec
 * @{
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/cdev.h>
#include <linux/slab.h>
#include <linux/interrupt.h>
#include <linux/irqreturn.h>
#include <linux/mm.h>
#include <linux/rmap.h>
#include <linux/poll.h>
#include <linux/version.h>
#include <linux/smp.h>
#include <linux/vmalloc.h>
#include <linux/file.h>
#include <linux/platform_device.h>
#include <linux/dma-mapping.h>
#include <linux/io.h>
#include <linux/gcd.h>
#include <linux/version.h>
#include <linux/sizes.h>
#include <asm/uaccess.h>
#include <asm/irq.h>
#include <asm/cacheflush.h>

#include "hma_alloc.h"

#include "include/vdec_kapi.h"
#include "include/vo_kapi.h"

#include "ves/ves.h"
#include "ves/ves_auib.h"
#include "ves/ves_cpb.h"

#include "control.h"

#include "vds/vdisp_drv.h"
#include "vds/disp_q.h"

#include "hal/vdec_base.h"
#include "hal/dma.h"
#include "hal/top_rc.h"
#include "hal/av_lipsync.h"
#include "hal/hma.h"

#include "decoder.h"
#include "proc.h"
#include "hal/proc.h"
#include "log.h"
#include "utils.h"
#include "vo.h"
#include "audioinf.h"

logm_define(vdec, log_level_noti);
logm_define(vdec_userdata, log_level_warning);

static int vdec_force_raster_memory;
module_param(vdec_force_raster_memory, int, 0644);

static int vdec_default_cpb_size = VDEC_CPB_SIZE;
module_param(vdec_default_cpb_size, int, 0644);

static int vdec_force_frame_alternation;
module_param(vdec_force_frame_alternation, int, 0644);

int vdec_force_framerate_num;
int vdec_force_framerate_den;
module_param(vdec_force_framerate_num, int, 0644);
module_param(vdec_force_framerate_den, int, 0644);

static int vdec_force_progressive;
module_param(vdec_force_progressive, int, 0644);

static int vdec_test_user_alloc;
module_param(vdec_test_user_alloc, int, 0644);

static int vdec_test_copy_mode;
module_param(vdec_test_copy_mode, int, 0644);

static int vdec_test_dish_trick;
module_param(vdec_test_dish_trick, int, 0644);

static int vdec_test_dish_trick_set;
module_param(vdec_test_dish_trick_set, int, 0644);

static int vdec_test_wrong_fr;
module_param(vdec_test_wrong_fr, int, 0644);

static int vdec_lipsync_update_threshold = 2000;
module_param(vdec_lipsync_update_threshold, int, 0644);

static int vdec_force_uhd;
module_param(vdec_force_uhd, int, 0644);

static int vdec_force_no_comp;
module_param(vdec_force_no_comp, int, 0644);

static int vdec_force_dolby_vision;
module_param(vdec_force_dolby_vision, int, 0644);

static int vdec_cached_cpb = 1;
module_param(vdec_cached_cpb, int, 0644);

static int vdec_force_open_pdec_only;
module_param(vdec_force_open_pdec_only, int, 0644);

int vdec_dpb_base;
module_param_named(dpb_base, vdec_dpb_base, int, 0644);
EXPORT_SYMBOL(vdec_dpb_base);

static int vdec_svp_display;
module_param(vdec_svp_display, int, 0644);

static int vdec_default_match_range = 4000;
module_param(vdec_default_match_range, int, 0644);

static int vdec_run_in_lite_model;
module_param(vdec_run_in_lite_model, int, 0644);

static struct workqueue_struct *vdec_wq;

static vdec_t *device_list;
static DEFINE_SPINLOCK(device_list_lock);
static DEFINE_MUTEX(device_list2_lock);

#define INFO_HASH_SIZE 16
int vdec_info_hash_count;
static struct list_head info_hashs[INFO_HASH_SIZE];
static DEFINE_SPINLOCK(info_hashs_lock);

static char *vdec_preferred_dec;
module_param(vdec_preferred_dec, charp, 0644);

/* 0: drop none, 1: drop atsc userdata, 2: drop rvu userdata  */
static int vdec_test_drop_userdata = 1;
module_param(vdec_test_drop_userdata, int, 0644);

/* add the value to base time to prevent DQ underrun in vdec master mode.
 * in ms. */
static int vdec_cutbase_dq_margin = 500;
module_param(vdec_cutbase_dq_margin, int, 0644);

static int vdec_error_block_threshold;
module_param(vdec_error_block_threshold, int, 0644);

static int vdec_flush_control_on_cpb_full = 1;
module_param(vdec_flush_control_on_cpb_full, int, 0644);

static int vdec_force_hfr;
module_param(vdec_force_hfr, int, 0644);

static int vdec_force_hfr_2pid;
module_param(vdec_force_hfr_2pid, int, 0644);

static int vdec_force_hdr_type;
module_param(vdec_force_hdr_type, int, 0644);

static int vdec_force_hdr_ch;
module_param(vdec_force_hdr_ch, int, 0644);

static int vdec_force_monopolize;
module_param(vdec_force_monopolize, int, 0644);

static int vdec_default_max_temporal_id = -1;
module_param(vdec_default_max_temporal_id, int, 0644);

static int vdec_default_hfr_mode;
module_param(vdec_default_hfr_mode, int, 0644);

static int vdec_default_live_preroll;
module_param(vdec_default_live_preroll, int, 0644);

static int vdec_force_8k;
module_param(vdec_force_8k, int, 0644);

static int vdec_force_r2r;
module_param(vdec_force_r2r, int, 0644);

#define FLAGS_INTER_MASK 0xff000000
#define FLAGS_INTER_WAIT_EOS (1 << 31)

struct flag vdec_flags[] = {
/* clang-format off */
#define define_pt(n)	{lx_vdec_flags_##n, #n, }
	define_pt(pollerr),
	define_pt(copy_dpb),
	define_pt(user_dpb),
	define_pt(uhd),
	define_pt(adec_master),
	define_pt(vdec_master),
	define_pt(low_latency),
	define_pt(pvr),
	define_pt(live),
	define_pt(no_dpb_compress),
	define_pt(live_preroll),
	define_pt(dolby_vision),
	define_pt(open_pdec_only),
	define_pt(prescan),
	define_pt(dovi_bl),
	define_pt(dovi_el),
	define_pt(hfr),
	define_pt(shvc_bl),
	define_pt(shvc_el),
	define_pt(svp),
	define_pt(uhd_cont),
	define_pt(monopolize),
	define_pt(8k),
	define_pt(test_app),
	define_pt(R2R),

	{FLAGS_INTER_WAIT_EOS, "wait_eos",},
	{0, NULL,},
	/* clang-format on */
};

#define MAX_ST2094_10_DATA_SIZE 256

struct _extra_buffer_list {
	phys_addr_t addr_extra_phys;
	unsigned int *addr_extra_virt;
	unsigned char used;
	struct list_head node;
};

struct internal_memmory {
	unsigned int *dram0;
};

#if defined(__XTENSA__)
struct handle;
extern int ipc_vdec_update_poll(struct handle *h, vdec_t *d, int noirq);

static void ipc_vdec_update_poll_ws(struct work_struct *work)
{
	vdec_t *vdec;
	int ret = 0;

	vdec = container_of(work, vdec_t, ipc_vdec_update_poll_work);
	logm_trace(vdec, "vdec:%p\n", vdec);
	ret = ipc_vdec_update_poll(NULL, vdec, 0);
}
#endif

/* initialize noti. queue buffer allocation will be done in noti_alloc() */
static int noti_init(noti_t *noti, int size)
{
	vdec_t *vdec = container_of(noti, vdec_t, noti);

	noti->mask = 0;
	noti->size = size;
	noti->head = noti->tail = 0;
	init_waitqueue_head(&noti->wq);

	spin_lock_init(&noti->write_lock);
	mutex_init(&noti->read_lock);

	logm_debug(vdec, "vdec:%p, size %d\n", vdec, size);

	return 0;
}

/* allocate noti queue data buffer */
static int noti_alloc(noti_t *noti)
{
	vdec_t *vdec = container_of(noti, vdec_t, noti);

#if defined(__XTENSA__)
	noti->data_phy = vdec_alloc_pool("vdec", noti->size, 1 << 12, "noti_data");
	if (noti->data_phy)
		noti->data = vdec_remap(noti->data_phy, noti->size);
#else
	noti->data = vmalloc(noti->size);
#endif
	logm_debug(vdec, "vdec:%p, size %d\n", vdec, noti->size);

	if (noti->data == NULL) {
		logm_warning(vdec, "vdec:%p, kmalloc failed\n", vdec);
#if defined(__XTENSA__)
		if (noti->data_phy)
			vdec_free_pool("vdec", noti->data_phy);
		noti->data_phy = 0;
#endif
		return -ENOMEM;
	}

	return 0;
}

/**
 * Frees a Notification queue.
 * [NOTE]
 * This should be
 * called AFTER detached from notification list.
 * called unlocked for notification list.
 *
 * @param noti	[IN] pointer to a notification queue to be freed.
 */
// [task context]
static void noti_free(noti_t *noti)
{
	vdec_t *vdec = container_of(noti, vdec_t, noti);

	logm_debug(vdec, "vdec:%p\n", vdec);
	if (noti->data == NULL)
		return;

#if defined(__XTENSA__)
	vdec_unmap(noti->data);
	vdec_free(noti->data_phy);
#else
	vfree(noti->data);
#endif
}

/**
 * save notify paramter
 */
// [interrupt context]
static void noti_save(noti_t *noti, unsigned int id, void *data,
					  unsigned int real_size)
{
	vdec_t *vdec = container_of(noti, vdec_t, noti);

	logm_debug(vdec, "vdec:%p, %c%c%c%c, %d bytes, %d %d\n", vdec,
			   (id >> 0) & 0xff, (id >> 8) & 0xff, (id >> 16) & 0xff,
			   (id >> 24) & 0xff, real_size, noti->tail, noti->head);

	if (unlikely(noti->data == NULL))
		noti_alloc(noti);
	if (unlikely(noti->data == NULL)) {
		logm_warning(vdec, "vdec:%p, no memory for noti\n", vdec);
		return;
	}

	{
		int filled;
		int head;
		int count1, count2;
		unsigned int size;
		unsigned long flag;

		spin_lock_irqsave(&noti->write_lock, flag);
		head = noti->head;

		/* align 4 bytes */
		size = (real_size + 3) & ~3;

		/* check buffer overflow */
		filled = head - noti->tail;
		if (filled < 0)
			filled += noti->size;

		if (filled + size + 8 >= noti->size) {
			logm_info(vdec,
					  "vdec:%p, noti queue full %d, %d, "
					  "size %d, %c%c%c%c\n",
					  vdec, noti->tail, head, real_size, (id >> 0) & 0xff,
					  (id >> 8) & 0xff, (id >> 16) & 0xff, (id >> 24) & 0xff);
			goto failed;
		}

		/* put size, size includes id */
		*(unsigned int *)(noti->data + head) = real_size + 4;
		head += 4;
		head %= noti->size;

		/* put id */
		*(unsigned int *)(noti->data + head) = id;
		head += 4;
		head %= noti->size;

		/* put data */
		if (head + real_size <= noti->size) {
			count1 = real_size;
			count2 = 0;
		} else {
			count1 = noti->size - head;
			count2 = real_size - count1;
		}
		if (count1)
			memcpy(noti->data + head, data, count1);
		if (count2)
			memcpy(noti->data, data + count1, count2);
		head += size;
		head %= noti->size;
		noti->head = head;

		wake_up(&noti->wq);

#if defined(__XTENSA__)
		queue_work(vdec_wq, &vdec->ipc_vdec_update_poll_work);
#endif

	failed:
		spin_unlock_irqrestore(&noti->write_lock, flag);
	}
}

static void noti_buf(noti_t *noti, unsigned int id, decoded_buffer_t *buf)
{
	noti_save(noti, id, buf, offsetof(decoded_buffer_t, __kernel_start));
}

static int kick_decoder_locked(vdec_t *vdec)
{
	if (!vdec->control) {
		logm_debug(vdec, "vdec:%p, no control\n", vdec);
		return 0;
	}

	if (vdec->frame_requested < 0 ||
		vdec->frame_requested > vdec->frame_decoded) {
		logm_debug(vdec, "vdec:%p, kick decoder\n", vdec);
		kick_control(vdec->control);
	} else
		logm_debug(vdec, "vdec:%p, no more picture needed\n", vdec);

	return 0;
}

static int set_speed(vdec_t *vdec, unsigned long speed);

static int cut_base_adecmaster(vdec_t *vdec)
{
	uint32_t base_stc, base_pts;
	unsigned long flag;
	int basetime_updated;

	if (vdec->port_adec < 0) {
		logm_warning(vdec, "vdec:%p, no adec port\n", vdec);
		return -1;
	}

	base_stc = base_pts = (uint32_t)-1;
	audioinf_get_basetime(vdec->port_adec, &base_stc, &base_pts);

	logm_debug(vdec, "vdec:%p, adec%d master, basestc %08x, basepts %08x\n",
			   vdec, vdec->port_adec, base_stc, base_pts);
	if (base_stc == (uint32_t)-1 && base_pts == (uint32_t)-1) {
		logm_debug(vdec, "vdec:%p, no adec base yet\n", vdec);
		return -1;
	}

	spin_lock_irqsave(&vdec->speed_change, flag);
	basetime_updated = 0;
	if (vdec->adec_base_stc != base_stc || vdec->adec_base_pts != base_pts) {
		logm_info(vdec,
				  "vdec:%p, cut basetime from adec%d, "
				  "basestc %08x, basepts %08x\n",
				  vdec, vdec->port_adec, base_stc, base_pts);

		if (vdec->sync >= 0) {
			VDISP_SetBaseTime(vdec->sync, base_stc, base_pts);

			/* donot make 0, 0 basetime */
			if (!base_stc && !base_pts)
				base_stc = 1;

			vdec->adec_base_stc = base_stc;
			vdec->adec_base_pts = base_pts;

			vdec->base_stc = base_stc;
			vdec->base_pts = base_pts;

			/* set normal speed */
			basetime_updated = 1;
		} else {
			logm_info(vdec, "vdec:%p, no sync yet\n", vdec);
		}
	}
	spin_unlock_irqrestore(&vdec->speed_change, flag);

	/* play video after cutting basetime */
	if (basetime_updated) {
		logm_info(vdec, "vdec:%p, set speed to play..\n", vdec);
		set_speed(vdec, vdec->speed);
	}

	return 0;
}

static int clear_frame_and_kick_decoder(vdec_t *vdec)
{
	struct decoded_info *now, *pre, *selected, *selected_pre;
	unsigned long flag;
	int a;

check_again:
	pre = selected = selected_pre = NULL;
	spin_lock_irqsave(&vdec->decoded_buffers_lock, flag);

	/* search in the decoded buffer list */
	for (a = 0, now = vdec->decoded_infos; now; now = now->next, a++) {
		if (now->user == 0) {
			logm_debug(vdec,
					   "vdec:%p, "
					   "info index %d, "
					   "push index:%x, y:%07x, ext:%07x, user %d\n",
					   vdec, a, now->buffer.buffer_index, now->buffer.addr_y,
					   now->buffer.addr_extra, now->user);

			selected = now;
			selected_pre = pre;
		}

		pre = now;
	}

	/* kick decoder if there is no more buffer to clear */
	if (!selected) {
		spin_unlock_irqrestore(&vdec->decoded_buffers_lock, flag);
		mutex_lock(&vdec->submodule_lock);

		/* kick actural decoder */
		kick_decoder_locked(vdec);
		mutex_unlock(&vdec->submodule_lock);

		return 0;
	}

	/* insert into clear queue */
	logm_debug(vdec,
			   "vdec:%p, "
			   "push to clear queue y:%07x\n",
			   vdec, selected->buffer.addr_y);
	DISP_CLEAR_Q_Push_Index(vdec->clear_q, selected->buffer.buffer_index);

	if (selected == vdec->decoded_infos)
		vdec->decoded_infos = selected->next;
	else
		selected_pre->next = selected->next;

	spin_lock(&info_hashs_lock);
	list_del(&selected->hash);
	spin_unlock(&info_hashs_lock);

	spin_unlock_irqrestore(&vdec->decoded_buffers_lock, flag);

	kfree(selected);

	goto check_again;
}

static void unref_frame_ws(struct work_struct *work)
{
	vdec_t *vdec;
	int ret = 0;

	vdec = container_of(work, vdec_t, unref_frame_work);
	ret = clear_frame_and_kick_decoder(vdec);
}

static void kick_decoder_ws(struct work_struct *work)
{
	unsigned long flag;
	vdec_t *vdec;
	vdec_t *now;

check_again:
	mutex_lock(&device_list2_lock);

	spin_lock_irqsave(&device_list_lock, flag);
	now = device_list;
	vdec = NULL;
	while (now) {
		if (now->kick_decoder_count) {
			vdec = now;
			logm_debug(vdec, "vdec:%p, kick decoder count %d\n", vdec,
					   vdec->kick_decoder_count);
			vdec->kick_decoder_count = 0;
			break;
		}

		now = now->next;
	}
	spin_unlock_irqrestore(&device_list_lock, flag);

	if (vdec == NULL) {
		mutex_unlock(&device_list2_lock);
		return;
	}

	mutex_lock(&vdec->submodule_lock);

	/* check adec master mode.
	 * cut basetime in case of DPB full */
	if (unlikely(vdec->flags & lx_vdec_flags_adec_master))
		cut_base_adecmaster(vdec);
	;

	/* kick actural decoder */
	kick_decoder_locked(vdec);

	mutex_unlock(&vdec->submodule_lock);
	mutex_unlock(&device_list2_lock);

	goto check_again;
}

static DECLARE_WORK(kick_decoder_work, kick_decoder_ws);

static int unref_frame(vdec_t *vdec, unsigned int y)
{
	struct decoded_info *now, *pre, *selected, *selected_pre;
	struct list_head *n, *q;
	int a;
	unsigned long flag;

	pre = selected = selected_pre = NULL;

	if (!vdec->control) {
		logm_info(vdec, "vdec:%p, unref while closing control\n", vdec);
		return -EFAULT;
	}

	spin_lock_irqsave(&vdec->decoded_buffers_lock, flag);
	/* search in the decoded buffer list */
	for (a = 0, now = vdec->decoded_infos; now; now = now->next, a++) {
		if (now->buffer.addr_y == y && now->user > 0) {
			logm_debug(vdec,
					   "vdec:%p, "
					   "info index %d, "
					   "push index:%x, y:%07x, user %d\n",
					   vdec, a, now->buffer.buffer_index, y, now->user);

			selected = now;
			selected_pre = pre;
		}

		pre = now;
	}

	if (!selected) {
		logm_warning(vdec, "vdec:%p, unknown y address %07x\n", vdec, y);

		spin_unlock_irqrestore(&vdec->decoded_buffers_lock, flag);
		return -EFAULT;
	}

	selected->user--;
	if (selected->user != 0) {
		spin_unlock_irqrestore(&vdec->decoded_buffers_lock, flag);
		return 0;
	}

	spin_unlock_irqrestore(&vdec->decoded_buffers_lock, flag);

	spin_lock_irqsave(&vdec->extra_buffer_list_lock, flag);
	list_for_each_safe (n, q, &vdec->extra_buffer_list) {
		struct _extra_buffer_list *entry = NULL;
		entry = list_entry(n, struct _extra_buffer_list, node);

		logm_trace(vdec, "entry %p, used %d\n", entry, entry->used);
		if (entry->used &&
			(entry->addr_extra_phys == selected->buffer.addr_extra)) {
			entry->used = 0;
			logm_debug(vdec, "check unsued entry extra %p\n", entry);
			break;
		}
	}
	spin_unlock_irqrestore(&vdec->extra_buffer_list_lock, flag);

	return 0;
}

int unref_frame_and_kick_decoder_locked(vdec_t *vdec, unsigned int y)
{
	int ret;

	ret = unref_frame(vdec, y);
	if (ret < 0)
		return ret;

	return clear_frame_and_kick_decoder(vdec);
}

/* from lxvideo.h */
struct _vui {
	UINT8 transfer_characteristics;
	UINT8 color_primaries;
	UINT8 matrix_coeffs;
	BOOLEAN video_full_range_flag;
};

struct _mdcv {
	UINT16 disp_prim_x[3];
	UINT16 disp_prim_y[3];
	UINT16 white_point_x;
	UINT16 white_point_y;
	UINT32 max_disp_mastering_luminance;
	UINT32 min_disp_mastering_luminance;
	UINT16 max_content_light_level;
	UINT16 max_pic_average_light_level;
	UINT8 hdr_transfer_characteristic_idc;
};

enum extra_data_type {
	extra_data_end,
	extra_data_dovi_pts,
	extra_data_dovi_meta_comp,
	extra_data_dovi_meta_dm,
	extra_data_dovi_profileid,
	extra_data_dovi_metadata,

	// for non-dolby HDRs
	extra_data_hdr_type = 0x10,
	extra_data_hdr_vui,
	extra_data_hdr_mdcv,
	extra_data_hdr_prime_lut,
	extra_data_hdr_pts,
	extra_data_hdr_st2094_10_data,

	extra_data_additional_frame = 0x20,
};

enum extra_hdr_type {
	extra_data_hdr_type_sdr = 0,
	extra_data_hdr_type_hdr10,
	extra_data_hdr_type_hlg,
	extra_data_hdr_type_prime,
	extra_data_hdr_type_dolby,
	extra_data_hdr_type_dolby_rf,
	extra_data_hdr_type_max,
	extra_data_hdr_type_undefined = 0xff,
};

static phys_addr_t save_extradata(vdec_t *vdec, decoded_buffer_t *src)
{
	struct _vui vui;
	struct _mdcv mdcv;
	phys_addr_t extra_addr = 0;
	unsigned int vui_size = 0, mdcv_size = 0, extra_size = 0;
#ifdef ENABLE_ST2094_10
	unsigned int st2094_10_data_size = 0;
#endif
	unsigned long flag;
	struct list_head *now, *q;
	struct _extra_buffer_list *find = NULL;
	unsigned char *ptr = 0;
	unsigned int hdr_type = extra_data_hdr_type_sdr;

	memset(&vui, 0, sizeof(vui));
	memset(&mdcv, 0, sizeof(mdcv));

	vui.transfer_characteristics = src->hdr.transfer_characteristics;
	vui.color_primaries = src->hdr.colour_primaries;
	vui.matrix_coeffs = src->hdr.matrix_coeffs;
	vui.video_full_range_flag = src->hdr.video_full_range_flag;

	mdcv.disp_prim_x[0] = src->hdr.display_primaries_x[0];
	mdcv.disp_prim_x[1] = src->hdr.display_primaries_x[1];
	mdcv.disp_prim_x[2] = src->hdr.display_primaries_x[2];
	mdcv.disp_prim_y[0] = src->hdr.display_primaries_y[0];
	mdcv.disp_prim_y[1] = src->hdr.display_primaries_y[1];
	mdcv.disp_prim_y[2] = src->hdr.display_primaries_y[2];
	mdcv.white_point_x = src->hdr.white_point_x;
	mdcv.white_point_y = src->hdr.white_point_y;
	mdcv.max_disp_mastering_luminance =
			src->hdr.max_display_mastering_luminance;
	mdcv.min_disp_mastering_luminance =
			src->hdr.min_display_mastering_luminance;
	mdcv.max_content_light_level = src->hdr.max_content_light_level;
	mdcv.max_pic_average_light_level = src->hdr.max_pic_average_light_level;
	mdcv.hdr_transfer_characteristic_idc =
			src->hdr.hdr_transfer_characteristic_idc;

	// determine hdr type
	do {
		unsigned char mdcv_hdr_type;
		unsigned char vui_hdr_type;

		mdcv_hdr_type = mdcv.hdr_transfer_characteristic_idc;
		vui_hdr_type = vui.transfer_characteristics;

		if (mdcv_hdr_type == 16) {
			hdr_type = extra_data_hdr_type_hdr10;
			break;
		}
		if (mdcv_hdr_type == 18) {
			hdr_type = extra_data_hdr_type_hlg;
			break;
		}
		if (vui_hdr_type == 16) {
			hdr_type = extra_data_hdr_type_hdr10;
			break;
		}
		if (vui_hdr_type == 18) {
			hdr_type = extra_data_hdr_type_hlg;
			break;
		}
		hdr_type = extra_data_hdr_type_sdr;
	} while (0);

	logm_debug(
			vdec,
			"vdec:%p, [%d %d %d %d], x[%d %d %d], y[%d %d %d][%d %d][%d %d][%d %d %d] %d\n",
			vdec, vui.transfer_characteristics, vui.color_primaries,
			vui.matrix_coeffs, vui.video_full_range_flag, mdcv.disp_prim_x[0],
			mdcv.disp_prim_x[1], mdcv.disp_prim_x[2], mdcv.disp_prim_y[0],
			mdcv.disp_prim_y[1], mdcv.disp_prim_y[2], mdcv.white_point_x,
			mdcv.white_point_y, mdcv.max_disp_mastering_luminance,
			mdcv.min_disp_mastering_luminance, mdcv.max_content_light_level,
			mdcv.max_pic_average_light_level,
			mdcv.hdr_transfer_characteristic_idc, hdr_type);

	spin_lock_irqsave(&vdec->extra_buffer_list_lock, flag);
	list_for_each_safe (now, q, &vdec->extra_buffer_list) {
		struct _extra_buffer_list *entry = NULL;
		entry = list_entry(now, struct _extra_buffer_list, node);

		logm_trace(vdec, "entry %p, used %d\n", entry, entry->used);
		if (entry->used == 0)
			find = entry;

		if (find) {
			find->used = 1;
			break;
		}
	}
	spin_unlock_irqrestore(&vdec->extra_buffer_list_lock, flag);

	logm_trace(vdec, "find entry %p,\n", find);

	/* hdr type */
	extra_size += sizeof(UINT32) * 2; // for type, size field
	extra_size += sizeof(UINT32);
	/* mdcv */
	extra_size += sizeof(UINT32) * 2; // for type, size field
	mdcv_size = (sizeof(struct _mdcv) + 3) & ~0x3; // 4byte align
	extra_size += mdcv_size;
	/* vui */
	extra_size += sizeof(UINT32) * 2; // for type, size field
	vui_size = (sizeof(struct _vui) + 3) & ~0x3; // 4byte align
	extra_size += vui_size;
#ifdef ENABLE_ST2094_10
	/* hdr_st2094_10_data */
	extra_size += sizeof(UINT32) * 2;
	st2094_10_data_size = (vdec->st2094_10_data_size + 3) & ~0x3;
	extra_size += st2094_10_data_size;
#endif
	/* end */
	extra_size += sizeof(UINT32) * 2; // for type, size field

	if (!find) {
		struct _extra_buffer_list *new = NULL;
		phys_addr_t addr_extra_phys = 0;

		new = kcalloc(sizeof(struct _extra_buffer_list), 1, GFP_ATOMIC);
		if (new == NULL) {
			logm_error(vdec, "vdec:%p, no memory\n", vdec);
			return 0;
		}

		addr_extra_phys =
				vdec_alloc_pool("vdec", extra_size, 1 << 12, "extra_data");
		if (!addr_extra_phys) {
			kfree(new);
			logm_error(vdec, "vdec:%p, no vdec memory\n", vdec);
			return 0;
		}

		INIT_LIST_HEAD(&new->node);
		new->addr_extra_phys = addr_extra_phys;
		new->addr_extra_virt =
				(unsigned int *)vdec_remap(addr_extra_phys, extra_size);
		new->used = 1;
		spin_lock_irqsave(&vdec->extra_buffer_list_lock, flag);
		list_add(&new->node, &vdec->extra_buffer_list);
		find = new;
		spin_unlock_irqrestore(&vdec->extra_buffer_list_lock, flag);
		logm_debug(vdec, "vdec:%p, new vdec for extra %p %pap\n", vdec, new,
				   &addr_extra_phys);
	}

	extra_addr = find->addr_extra_phys;
	ptr = (unsigned char *)find->addr_extra_virt;

	if (extra_addr) {
		unsigned int type = 0, size = 0;

		type = extra_data_hdr_type;
		memcpy(ptr, &type, sizeof(UINT32));
		ptr += sizeof(UINT32);
		size = sizeof(UINT32);
		memcpy(ptr, &size, sizeof(UINT32));
		ptr += sizeof(UINT32);
#ifdef ENABLE_ST2094_10
		if (vdec->st2094_10_data_size > 0)
			hdr_type = extra_data_hdr_type_dolby_rf;
#endif
		memcpy(ptr, &hdr_type, sizeof(UINT32));
		ptr += sizeof(UINT32);

		type = extra_data_hdr_mdcv;
		memcpy(ptr, &type, sizeof(UINT32));
		ptr += sizeof(UINT32);
		size = mdcv_size;
		memcpy(ptr, &size, sizeof(UINT32));
		ptr += sizeof(UINT32);
		memcpy(ptr, &mdcv, sizeof(mdcv));
		ptr += mdcv_size;

		type = extra_data_hdr_vui;
		memcpy(ptr, &type, sizeof(UINT32));
		ptr += sizeof(UINT32);
		size = vui_size;
		memcpy(ptr, &size, sizeof(UINT32));
		ptr += sizeof(UINT32);
		memcpy(ptr, &vui, sizeof(vui));
		ptr += vui_size;

#ifdef ENABLE_ST2094_10
		type = extra_data_hdr_st2094_10_data;
		memcpy(ptr, &type, sizeof(UINT32));
		ptr += sizeof(UINT32);
		size = st2094_10_data_size;
		memcpy(ptr, &size, sizeof(UINT32));
		ptr += sizeof(UINT32);
		memcpy(ptr, vdec->st2094_10_data, vdec->st2094_10_data_size);
		ptr += st2094_10_data_size;
		vdec->st2094_10_data_size = 0;
#endif

		type = extra_data_end;
		memcpy(ptr, &type, sizeof(UINT32));
		ptr += sizeof(UINT32);
		size = 0;
		memcpy(ptr, &size, sizeof(UINT32));
	}

	return extra_addr;
}

static int BUF2buf(vdec_t *vdec, S_DISPQ_BUF_T *BUF, decoded_buffer_t *buf)
{
	memset(buf, 0, sizeof(*buf));

	if (BUF->ui32DispResult == DISP_RESULT_DISCARD)
		buf->report |= DISPLAY_REPORT_DROPPED;

	if (BUF->ui32DispResult == DISP_RESULT_FREERUN)
		buf->report |= DISPLAY_REPORT_FREERUN;

	buf->addr_y = BUF->ui32Y_FrameBaseAddr;
	buf->addr_cb = BUF->ui32C_FrameBaseAddr;
	buf->addr_y_bot = BUF->ui32Y_FrameBaseAddrBot;
	buf->addr_cb_bot = BUF->ui32C_FrameBaseAddrBot;
	buf->buffer_index = BUF->ui32FrameIdx;
	buf->framerate_num = BUF->ui32FrameRateRes;
	buf->framerate_den = BUF->ui32FrameRateDiv;
	buf->crop_left = BUF->ui32H_Offset >> 16;
	buf->crop_right = BUF->ui32H_Offset & 0xffff;
	buf->crop_top = BUF->ui32V_Offset >> 16;
	buf->crop_bottom = BUF->ui32V_Offset & 0xffff;
	buf->stride = BUF->ui32Stride;
	buf->width = BUF->ui32PicWidth;
	buf->height = BUF->ui32PicHeight;
	switch (BUF->ui32DisplayInfo) {
	default:
		logm_warning(vdec, "vdec:%p, unknown scan type. %d\n", vdec,
					 BUF->ui32DisplayInfo);
		// fallthrough
	case DISPQ_SCAN_PROG:
		buf->interlace = decoded_buffer_interlace_none;
		break;
	case DISPQ_SCAN_TFF:
		buf->interlace = decoded_buffer_interlace_top_first;
		break;
	case DISPQ_SCAN_BFF:
		buf->interlace = decoded_buffer_interlace_bottom_first;
		break;
	}
	buf->active_format = BUF->ui8ActiveFormatDescription;
	buf->par_w = BUF->ui16ParW;
	buf->par_h = BUF->ui16ParH;
	buf->uid = BUF->ui32UId;
	buf->pts = BUF->ui32PTS;

	logm_debug(vdec, "vdec:%p, %dx%d(%d,%d,%d,%d)\n", vdec, buf->width,
			   buf->height, buf->crop_left, buf->crop_right, buf->crop_top,
			   buf->crop_bottom);

	return 0;
}

static void unref_frame_fromsync(void *arg, S_DISPQ_BUF_T *BUF)
{
	vdec_t *vdec = (vdec_t *)arg;
	unsigned long flag;
	const char *result;

	switch (BUF->ui32DispResult) {
	case DISP_RESULT_SUCCESS:
		vdec->frame_matched++;
		result = "matched";
		break;

	case DISP_RESULT_DISCARD:
		vdec->frame_dropped++;
		result = "dropped";
		break;

	default:
		logm_warning(vdec, "vdec:%p, unknown result %d\n", vdec,
					 BUF->ui32DispResult);
		// fallthrough
	case DISP_RESULT_FREERUN:
		vdec->frame_freerun++;
		result = "freerun";
		break;
	}

	if (unlikely(vdec->frame_matched + vdec->frame_freerun < 2)) {
		logm_noti(vdec,
				  "vdec:%p, %s, match%d, freerun%d, drop%d. "
				  "uid %08x, pts %08x, res %dx%d, fr %d/%d\n",
				  vdec, result, vdec->frame_matched, vdec->frame_freerun,
				  vdec->frame_dropped, BUF->ui32UId, BUF->ui32PTS,
				  BUF->ui32PicWidth, BUF->ui32PicHeight, BUF->ui32FrameRateRes,
				  BUF->ui32FrameRateDiv);
	} else {
		logm_debug(vdec,
				   "vdec:%p, %s, match%d, freerun%d, drop%d. "
				   "uid %08x, pts %08x, res %dx%d, fr %d/%d\n",
				   vdec, result, vdec->frame_matched, vdec->frame_freerun,
				   vdec->frame_dropped, BUF->ui32UId, BUF->ui32PTS,
				   BUF->ui32PicWidth, BUF->ui32PicHeight, BUF->ui32FrameRateRes,
				   BUF->ui32FrameRateDiv);
	}

	spin_lock_irqsave(&vdec->submodule_control_spin_lock, flag);
	unref_frame(vdec, BUF->ui32Y_FrameBaseAddr);
	queue_work(vdec_wq, &vdec->unref_frame_work);
	spin_unlock_irqrestore(&vdec->submodule_control_spin_lock, flag);
}

struct userdata {
	struct userdata *next;

	unsigned int mark;
	unsigned char *data;
	int size;
};

static int check_userdata(vdec_t *vdec, decoded_buffer_t *buf,
						  struct userdata *userdata)
{
	unsigned char mark = userdata->mark;
	unsigned char *data = userdata->data;
	int size = userdata->size;

	if (logm_enabled(vdec_userdata, log_level_debug)) {
		int i;

		logm_debug(vdec_userdata, "mark: %02x\n", mark);
		for (i = 0; i < size;) {
			char tmp[32 * 3 + 1];
			int b;

			for (b = 0; b < 32 && i + b < size; b++)
				sprintf(tmp + b * 3, "%02x ", data[i + b]);
			tmp[b * 3] = 0;
			;

			logm_debug(vdec_userdata, "%3d: %s\n", i, tmp);

			i += b;
		}
	}

	/* SL-HDR SEI message check */
	if (mark == 0 && size >= 4) {
		if (data[0] == 0xB5 && data[1] == 0x00 && data[2] == 0x31 &&
			data[3] == 'G' && data[4] == 'A' && data[5] == '9' &&
			data[6] == '4' && data[7] == 0x09) {
			logm_info(vdec_userdata, "st2094_10 SEI message (size:%d)\n", size);
			if (vdec->st2094_10_data) {
				vdec->st2094_10_data_size = size;
				memcpy(vdec->st2094_10_data, data, size);
			}
		}
	}

	return 0;
}

static struct userdata *read_userdata(vdec_t *vdec, decoded_buffer_t *buf)
{
	struct userdata *ret, *pre, *now;
	unsigned int RVU_CC = 0;

	ret = pre = NULL;

	logm_info(vdec_userdata, "vdec:%p, size1 %d, size2 %d\n", vdec,
			  buf->user_data_size, buf->user_data_size2);

	if (unlikely((buf->user_data_size > 0 && !buf->user_data_addr) ||
				 (buf->user_data_size2 > 0 && !buf->user_data_addr2))) {
		logm_error(vdec_userdata,
				   "vdec:%p, Oops. no data while valid size. "
				   "%p:%d, %p:%d\n",
				   vdec, buf->user_data_addr, buf->user_data_size,
				   buf->user_data_addr2, buf->user_data_size2);
		return NULL;
	}

	/* log print */
	if (logm_enabled(vdec_userdata, log_level_trace)) {
		if (buf->user_data_size > 0) {
			int a, len;

			len = buf->user_data_size;
			if (len > 256)
				len = 256;

			logm_trace(vdec_userdata, "vdec:%p, user data %p, size %d\n", vdec,
					   buf->user_data_addr, buf->user_data_size);
			for (a = 0; a < len;) {
				char tmp[32 * 3 + 1];
				int b;

				for (b = 0; b < 32 && a + b < len; b++)
					sprintf(tmp + b * 3, "%02x ",
							((unsigned char *)buf->user_data_addr)[a + b]);
				tmp[b * 3] = 0;
				;

				logm_trace(vdec_userdata, "%3d: %s\n", a, tmp);

				a += b;
			}
		}
		if (buf->user_data_size2 > 0) {
			unsigned int a, len, mark;

			len = buf->user_data_size2;
			mark = len >> 24;
			len = len & 0x00ffffff;

			logm_trace(vdec_userdata,
					   "vdec:%p, user data %p, size %d, mark %d\n", vdec,
					   buf->user_data_addr2, buf->user_data_size2, mark);
			for (a = 0; a < len;) {
				char tmp[32 * 3 + 1];
				int b;

				for (b = 0; b < 32 && a + b < len; b++)
					sprintf(tmp + b * 3, "%02x ",
							((unsigned char *)buf->user_data_addr2)[a + b]);
				tmp[b * 3] = 0;
				;

				logm_trace(vdec_userdata, "%3d: %s\n", a, tmp);

				a += b;
			}
		}
	}

	/* read legacy userdata. boda use this form. */
	if (buf->user_data_size > 8 + 8 * 16) {
		unsigned char *p = buf->user_data_addr;
		int segs;
		int off, a;

		segs = p[1] | (p[0] << 8);
		segs &= 0x0f;
		p += 8;
		logm_trace(vdec_userdata, "%d segments\n", segs);

		off = 0;
		for (a = 0; a < segs; a++) {
			int type = p[1] | (p[0] << 8);
			int size = p[3] | (p[2] << 8);
			unsigned char *d;
			struct userdata *new;

			/* check size and get the pointer */
			if ((buf->user_data_size < 8 + 8 * 16 + off + size) ||
				(size > 4096)) {
				logm_warning(vdec_userdata,
							 "wrong user data size.. "
							 "segs:%d, size:%d\n",
							 segs, size);
				break;
			}

			logm_trace(vdec_userdata, "type %d, offset %d, size %d\n", type,
					   off, size);
			d = (char *)buf->user_data_addr + 8 + 8 * 16 + off;

			/* save the data to new structure */
			new = kcalloc(sizeof(struct userdata), 1, GFP_ATOMIC);
			if (new == NULL) {
				logm_warning(vdec_userdata, "kcalloc() failed\n");
				break;
			}

			if (ret == NULL)
				ret = new;
			else
				pre->next = new;
			new->mark = 0;
			new->size = size;
			new->data = d;
			pre = new;

			check_userdata(vdec, buf, new);

			off += size;
			off = (off + 7) & ~7;
			p += 8;
		}
	}

	/* read second form of userdata.
	 *
	 * A userdata have follawing form.
	 *  8bit mark
	 * 24bit size
	 * size byte of payload
	 */
	if (buf->user_data_size2 > 4) {
		unsigned char *p = buf->user_data_addr2;
		unsigned char *e = buf->user_data_addr2 + buf->user_data_size2;

		do {
			unsigned int mark, size;
			struct userdata *new;

			size = *(unsigned int *)p;
			mark = size >> 24;
			size = size & 0x00ffffff;

			p += 4;
			logm_trace(vdec_userdata, "size %d\n", size);
			if (size == 0) {
				logm_warning(vdec_userdata, "zero userdata size %d\n", size);
				break;
			}

			if (p >= e || p + size > e) {
				logm_warning(vdec_userdata, "wrong userdata size %d\n", size);
				break;
			}

			/* save the data to new structure */
			new = kcalloc(sizeof(struct userdata), 1, GFP_ATOMIC);
			if (new == NULL) {
				logm_warning(vdec_userdata, "kcalloc() failed\n");
				break;
			}

			if (ret == NULL)
				ret = new;
			else
				pre->next = new;
			new->mark = mark;
			new->size = size;
			new->data = p;
			pre = new;

			check_userdata(vdec, buf, new);

			size = ALIGN(size, 4);
			p += size;
		} while (p < e);
	}

	/* check duplicated ATSC&RVU CC data
	 * http://clm.lge.com/issue/browse/SCDCR-537
	 */
	now = ret;
	while (now) {
		if (now->mark == 0 && now->size > 2 && now->data[0] == 0xb5 &&
			now->data[1] == 0x00) {
			if (now->data[2] == 0x31)
				RVU_CC |= 0x01;
			if (now->data[2] == 0x2f)
				RVU_CC |= 0x02;
		}

		now = now->next;
	}
	if (RVU_CC != 0x03)
		return ret;

	logm_info(vdec_userdata, "found ATSC & RVU CC data.\n");
	now = ret;
	while (now) {
		struct userdata *next;

		if (now->mark == 0 && now->size > 2 && now->data[0] == 0xb5 &&
			now->data[1] == 0x00) {
			if (now->data[2] == 0x31 && vdec_test_drop_userdata == 1) {
				logm_info(vdec_userdata, "drop ATSC CC data\n");

				if (now == ret)
					ret = now->next;

				next = now->next;
				kfree(now);
				now = next;
			} else if (now->data[2] == 0x2f && vdec_test_drop_userdata == 2) {
				logm_info(vdec_userdata, "drop RVU CC data\n");

				if (now == ret)
					ret = now->next;

				next = now->next;
				kfree(now);
				now = next;
			} else {
				now = now->next;
			}
		} else {
			now = now->next;
		}
	}

	return ret;
}

static void free_userdata(vdec_t *vdec, struct userdata *userdata)
{
	while (userdata) {
		struct userdata *n;

		n = userdata->next;

		kfree(userdata);
		userdata = n;
	}
}

static int save_userdata(vdec_t *vdec, struct userdata *userdata)
{
	vdec_t *thief, *thief_array[4] = {
		NULL,
	};
	unsigned long flag;
	unsigned int priv[2], thief_idx = 0, i = 0;

	/* search user data thief */
	spin_lock_irqsave(&device_list_lock, flag);
	thief = device_list;
	while (thief) {
		if (thief->userdata_thief && thief != vdec) {
			logm_debug(vdec, "vdec:%p, thief found. %p\n", vdec, thief);

			// save thief instances for notification
			thief_array[thief_idx++] = thief;
			if (thief_idx >= ARRAY_SIZE(thief_array))
				break;
		}

		if (!thief->next)
			break;

		thief = thief->next;
	}

	priv[0] = vdec->id;
	priv[1] = vdec->codec;

	/* send to upper layer */
	noti_save(&vdec->noti, LX_VDEC_READ_MAGIC("USPR"), priv, sizeof(priv));

	for (i = 0; i < thief_idx; i++) {
		if (thief_array[i] && (-1 == vdec->id)) {
			noti_save(&(thief_array[i]->noti), LX_VDEC_READ_MAGIC("USPR"), priv,
					  sizeof(priv));
		}
	}

	do {
		unsigned int noti_type;

		if (!userdata->mark)
			noti_type = LX_VDEC_READ_MAGIC("USRD");
		else
			noti_type = LX_VDEC_READ_MAGIC("ADDI");

		noti_save(&vdec->noti, noti_type, userdata->data, userdata->size);

		for (i = 0; i < thief_idx; i++) {
			if (thief_array[i] && (-1 == vdec->id)) {
				noti_save(&(thief_array[i]->noti), noti_type, userdata->data,
						  userdata->size);
			}
		}

		userdata = userdata->next;
	} while (userdata);

	spin_unlock_irqrestore(&device_list_lock, flag);

	return 0;
}

static int buf2BUF(vdec_t *vdec, decoded_buffer_t *buf, S_DISPQ_BUF_T *BUF)
{
	memset(BUF, 0, sizeof(*BUF));

	BUF->pBufferPriv = buf->decoder_priv;
	BUF->ui32Y_FrameBaseAddr = buf->addr_y;
	BUF->ui32C_FrameBaseAddr = buf->addr_cb;
	BUF->ui32Y_FrameBaseAddrBot = buf->addr_y_bot;
	BUF->ui32C_FrameBaseAddrBot = buf->addr_cb_bot;
	BUF->ui32Stride = buf->stride;
	BUF->FrameFormat = DISPQ_FRAME_FORMAT_420;
	if (vdec_force_framerate_num) {
		logm_debug(vdec, "vdec:%p, force framerate %d/%d\n", vdec,
				   vdec_force_framerate_num, vdec_force_framerate_den);
		BUF->ui32FrameRateRes = vdec_force_framerate_num;
		BUF->ui32FrameRateDiv = vdec_force_framerate_den;
	} else {
		BUF->ui32FrameRateRes = buf->framerate_num;
		BUF->ui32FrameRateDiv = buf->framerate_den;
	}
	BUF->bVariableFrameRate = 0;
	BUF->ui32FrameIdx = buf->buffer_index;
	BUF->ui32AspectRatio = 0;
	BUF->ui32AddrExtraHdr = buf->addr_extra;
	BUF->ui32PicWidth = buf->width;
	BUF->ui32PicHeight = buf->height;
	BUF->ui32H_Offset = buf->crop_left << 16 | buf->crop_right;
	BUF->ui32V_Offset = buf->crop_top << 16 | buf->crop_bottom;
	BUF->ui32DisplayPeriod = buf->display_period;
	BUF->ui8ActiveFormatDescription = buf->active_format;
	switch (buf->interlace) {
	default:
		// fallthrough
	case decoded_buffer_interlace_none:
		BUF->ui32DisplayInfo = DISPQ_SCAN_PROG;
		break;

	case decoded_buffer_interlace_top_only:
		BUF->ui32DisplayPeriod = 1;
		// fallthrough
	case decoded_buffer_interlace_top_first:
		BUF->ui32DisplayInfo = DISPQ_SCAN_TFF;
		break;

	case decoded_buffer_interlace_bottom_only:
		BUF->ui32DisplayPeriod = 1;
		// fallthrough
	case decoded_buffer_interlace_bottom_first:
		BUF->ui32DisplayInfo = DISPQ_SCAN_BFF;
		break;
	}
	BUF->ui32DTS = buf->dts;
	if (buf->pts != VDEC_UNKNOWN_PTS)
		BUF->ui32PTS = buf->pts;
	else if (buf->timestamp != -1) {
		unsigned long long _pts = buf->timestamp * 9;

		do_div(_pts, 100000);
		BUF->ui32PTS = _pts;
	} else
		BUF->ui32PTS = VDEC_UNKNOWN_PTS;
	BUF->ui64TimeStamp = buf->timestamp;
	BUF->ui32UId = buf->uid;
	BUF->ui16ParW = buf->par_w;
	BUF->ui16ParH = buf->par_h;

	BUF->bDiscont = buf->stc_discontinuity;
	BUF->bSVP = vdec_svp_display ? vdec_svp_display :
								   !!(vdec->flags & lx_vdec_flags_svp);

	return 0;
}

static int set_basetime(vdec_t *vdec, unsigned int base_stc,
						unsigned int base_pts)
{
	logm_info(vdec, "vdec:%p, basetime %08x, pts %08x\n", vdec, base_stc,
			  base_pts);

	if (vdec->sync < 0) {
		logm_warning(vdec, "vdec:%p, no sync\n", vdec);
		return -1;
	}

	vdec->gstc_have_cut = 1;

	VDISP_SetBaseTime(vdec->sync, base_stc, base_pts);

	vdec->base_stc = base_stc;
	vdec->base_pts = base_pts;

	return 0;
}

/*
 * cut sink basetime.
 * returns:
 *   0 : success.
 *  -1 : failed.
 */
static int cut_base(vdec_t *vdec, unsigned int pts)
{
	unsigned long flag;

	if (likely(vdec->clock_source >= 0)) {
		/* use STC. we dont need to cut basetime. */
		return 0;
	}

	/* adec master mode... */
	if (unlikely(vdec->flags & lx_vdec_flags_adec_master))
		return cut_base_adecmaster(vdec);
	;

	/* vdec master, or first comes. */
	spin_lock_irqsave(&vdec->speed_change, flag);
	if (unlikely(vdec->speed && !vdec->gstc_have_cut)) {
		unsigned int base_stc;

		/* give more display margin to prevent DQ underrun */
		base_stc = TOP_HAL_GetGSTCC() + vdec_cutbase_dq_margin * 90;
		set_basetime(vdec, base_stc, pts);
	}
	spin_unlock_irqrestore(&vdec->speed_change, flag);

	return 0;
}

static int get_stc(vdec_t *vdec, LX_VDEC_STC_T *stc)
{
	if (vdec->clock_source < 0) {
		unsigned int gstc;

		logm_debug(vdec, "vdec:%p, stc from GSTC\n", vdec);

		gstc = TOP_HAL_GetGSTCC();
		stc->stc = gstc - vdec->base_stc + vdec->base_pts;
		stc->stc -= vdec->display_offset * 90;

		logm_debug(vdec, "vdec:%p, gstc:%08x, basestc:%08x, basepts:%08x\n",
				   vdec, gstc, vdec->base_stc, vdec->base_pts);
	} else {
		logm_debug(vdec, "vdec:%p, stc from STC%d\n", vdec, vdec->clock_source);

		stc->stc = pdec_get_stc(vdec->clock_source);
	}

	stc->mask = VDEC_PTS_MASK;
	logm_debug(vdec, "vdec:%p, stc 0x%08x, mask 0x%08x\n", vdec, stc->stc,
			   stc->mask);
	stc->stc &= VDEC_PTS_MASK;

	return 0;
}

static void status_callback(unsigned char sync, VDISP_STATUS_TYPE type,
							unsigned long data)
{
	unsigned long flag;
	vdec_t *vdec;

	spin_lock_irqsave(&device_list_lock, flag);
	vdec = device_list;
	while (vdec) {
		if (vdec->sync == sync)
			break;

		vdec = vdec->next;
	}
	spin_unlock_irqrestore(&device_list_lock, flag);
	if (!vdec) {
		logm_error(vdec, "vdec:<xxxxxx>, unknown sync. %d\n", sync);
		return;
	}

	logm_debug(vdec, "vdec:%p, status %d\n", vdec, type);

	switch (type) {
	case VDISP_ST_SYNC_DIFF:
		break;

	case VDISP_ST_EMPTY:
		logm_info(vdec, "vdec:%p, DQ empty\n", vdec);
		break;

	case VDISP_ST_GOOD_VIDEO: {
		decoded_buffer_t buf;
		S_DISPQ_BUF_T *BUF = (void *)data;

		logm_debug(vdec, "vdec:%p, good video\n", vdec);
		if (unlikely(vdec->frame_displaying == 0)) {
			logm_info(vdec,
					  "vdec:%p, displaying %d. "
					  "uid %08x, pts %08x, fr%d/%d\n",
					  vdec, vdec->frame_displaying, BUF->ui32UId, BUF->ui32PTS,
					  BUF->ui32FrameRateRes, BUF->ui32FrameRateDiv);
		} else {
			logm_debug(vdec,
					   "vdec:%p, displaying %d. "
					   "uid %08x, pts %08x, fr%d/%d\n",
					   vdec, vdec->frame_displaying, BUF->ui32UId, BUF->ui32PTS,
					   BUF->ui32FrameRateRes, BUF->ui32FrameRateDiv);
		}

		vdec->frame_displaying++;

		BUF2buf(vdec, BUF, &buf);

		noti_buf(&vdec->noti, LX_VDEC_READ_MAGIC("DISP"), &buf);

		vdec->last_displayed_pts = buf.pts;

		break;
	}

	default:
		logm_debug(vdec, "vdec:%p, unhandled status type %d\n", vdec, type);
		break;
	}
}

static int init_output(vdec_t *vdec, decoded_buffer_t *buf)
{
	struct VDISP_OpenParam param = {
		0,
	};
	int deid = vdec->dest - LX_VDEC_DST_DE0;
	VDISP_CLK_SRC clock_src;
	S_DISPQ_BUF_T dispq_buf;
	frame_extra_info_t *extra_info = NULL;

	extra_info = (frame_extra_info_t *)buf->decoder_priv;
	if (extra_info) {
		param.dpb_map_mode = extra_info->map_type;
	}

	/* check match mode */
	if (vdec->flags & lx_vdec_flags_low_latency)
		vdec->match_mode = PTS_MATCH_FREERUN_IGNORE_SYNC;

	/* check clock source */
	if (vdec->clock_source < 0)
		clock_src = VDISP_CLK_GSTC;
	else if (vdec->clock_source == INT_MAX) {
		clock_src = VDISP_CLK_PDEC0 + vdec->src;
		vdec->clock_source = vdec->src;
	} else
		clock_src = VDISP_CLK_PDEC0 + vdec->clock_source;

	param.clock_src = clock_src;
	param.queue_size = vdec->display_q_maxsize;

	if (vdec->flags & lx_vdec_flags_hfr || vdec_force_hfr)
		param.flags |= VDISP_MODE_HFR;
	else if (vdec->hfr_mode == LX_VDEC_HFR_MODE_2PID || vdec_force_hfr_2pid)
		param.flags |= VDISP_MODE_HFR;
	else if (vdec->flags & lx_vdec_flags_8k || vdec_force_8k)
		param.flags |= VDISP_MODE_8K;

	// hfr candidate
	if (vdec->hfr_mode == LX_VDEC_HFR_MODE_CAND) {
		unsigned long long framerate_es = 0;
		if (buf->framerate_den) {
			framerate_es = buf->framerate_num;
			do_div(framerate_es, buf->framerate_den);
		}
		// framerate 61 or more
		if ((framerate_es >= 61)) {
			// exeed framesize 1920x1440
			if (buf->width && buf->height &&
				((buf->width >> 4) * (buf->height >> 4) > 10800)) {
				param.flags |= VDISP_MODE_HFR;
				logm_noti(vdec, "vdec:%p, vdisp hfr mode (%dx%d) (%d/%d)\n",
						  vdec, buf->width, buf->height, buf->framerate_num,
						  buf->framerate_den);
			}
		}
	}

	param.display_offset_ms = vdec->display_offset;
	param.freerun_threshold = vdec->match_range;
	if (vdec_force_framerate_num) {
		param.fr_num = vdec_force_framerate_num;
		param.fr_den = vdec_force_framerate_den;
	} else if (vdec->flags & lx_vdec_flags_low_latency) {
		param.fr_num = 60;
		param.fr_den = 1;
	} else {
		param.fr_num = buf->framerate_num;
		param.fr_den = buf->framerate_den;
	}
	param.es_fr_num = param.fr_num;
	param.es_fr_den = param.fr_den;
	param.interlace = buf->interlace != decoded_buffer_interlace_none;
	buf2BUF(vdec, buf, &dispq_buf);
	param.dispq_buf = &dispq_buf;
	param.vdisp_run_in_lite_model = vdec_run_in_lite_model;
	param.max_width = param.max_height = 0;
	param.drop_threshold = vdec->drop_threshold;
	if (vdec->drop_threshold > 0)
		vdec->match_mode = PTS_MATCH_DIRECT_VIDEO;
	param.pts_match = vdec->match_mode;
	logm_info(vdec,
			  "vdec:%p, de%d, clock%x, match %s(%d), offset%d, "
			  "fr %d/%d, interlace%d, flags%d, drop %d\n",
			  vdec, deid, clock_src, PTS_MatchModeName(vdec->match_mode),
			  vdec->match_mode, vdec->display_offset, param.fr_num,
			  param.fr_den, param.interlace, param.flags, param.drop_threshold);
	vdec->sync = VDISP_Open(deid, &param, status_callback);
	if (vdec->sync < 0) {
		logm_warning(vdec,
					 "vdec:%p, "
					 "sync open failed\n",
					 vdec);

		return -1;
	}

	if (vdec->freeze_pts.freeze == VDISP_FREEZE_PTS) {
		VDISP_Freeze_with_PTS(vdec->sync, vdec->freeze_pts.freeze,
							  vdec->freeze_pts.pts);
	}

	VDISP_SetOutPort(deid, vdec->vdo_port.wid, vdec->vdo_port.connect);

	if (vdec->flags & lx_vdec_flags_adec_master) {
		logm_info(vdec, "vdec:%p, adec master mode. pause.\n", vdec);
		VDISP_SetSpeed(vdec->sync, 0, FALSE);
	}

	return 0;
}

static int display_picture(vdec_t *vdec, struct decoded_info *info,
						   decoded_buffer_t *buf)
{
	unsigned long flag;

	if (!buf)
		buf = &info->buffer;

	if (unlikely(vdec->frame_decoded == 0)) {
		if (logm_enabled(vdec, log_level_noti)) {
			LX_VDEC_STC_T stc;
			int diff;

			get_stc(vdec, &stc);
			diff = buf->pts - stc.stc;

			logm_noti(vdec,
					  "vdec:%p, pts %09llx, stc %08x(%dms), "
					  "ts %lld, %d(%d), res %dx%d, fr %d/%d\n",
					  vdec, buf->pts, stc.stc, diff / 90, buf->timestamp,
					  vdec->frame_decoded, vdec->frame_decoded_all, buf->width,
					  buf->height, buf->framerate_num, buf->framerate_den);
		}
	} else {
		if (logm_enabled(vdec, log_level_debug)) {
			LX_VDEC_STC_T stc;
			int diff;

			get_stc(vdec, &stc);
			diff = buf->pts - stc.stc;

			logm_debug(vdec,
					   "vdec:%p, pts %09llx, stc %08x(%dms), "
					   "ts %lld, %d(%d), res %dx%d, fr %d/%d\n",
					   vdec, buf->pts, stc.stc, diff / 90, buf->timestamp,
					   vdec->frame_decoded, vdec->frame_decoded_all, buf->width,
					   buf->height, buf->framerate_num, buf->framerate_den);
		}
	}
	vdec->frame_decoded++;
	vdec->frame_decoded_all++;

	/* open output device */
	if (vdec->sync < 0 && vdec->dest < LX_VDEC_DST_BUFF) {
		if (init_output(vdec, buf) < 0) {
			logm_error(vdec, "vdec:%p, cannot open sync\n", vdec);
			return -1;
		}

		logm_info(vdec, "vdec:%p, sync opened. %d\n", vdec, vdec->sync);
	}

	/* write to display queue */
	if (vdec->sync >= 0) {
		S_DISPQ_BUF_T _buf;

		if ((vdec->flags & lx_vdec_flags_low_latency) && buf->height <= 720) {
			logm_debug(vdec,
					   "vdec:%p, low latency, "
					   "change framerate %d/%d -> %d/%d\n",
					   vdec, buf->framerate_num, buf->framerate_den, 60, 1);

			buf->framerate_num = 60;
			buf->framerate_den = 1;
		}

		/* convert to display buffer */
		buf->addr_extra = save_extradata(vdec, buf);
		buf2BUF(vdec, buf, &_buf);

		if (_buf.ui32PTS != VDEC_UNKNOWN_PTS)
			vdec->last_display_pts = _buf.ui32PTS;

		/* cut base_stc and base_pts now if we use gstc */
		if (cut_base(vdec, _buf.ui32PTS) < 0) {
			logm_info(vdec, "vdec:%p, ignore pts.\n", vdec);
			_buf.ui32PTS = VDEC_UNKNOWN_PTS;
		}

		if (vdec->flags & lx_vdec_flags_live_preroll ||
			vdec_default_live_preroll) {
			if (vdec->frame_decoded == 1) {
				_buf.bFreerun = 1;
			}
		}

		/* set the information to output */
		if (unlikely(buf->interlace == decoded_buffer_interlace_top_only ||
					 buf->interlace == decoded_buffer_interlace_bottom_only)) {
			logm_debug(vdec, "vdec:%p, dish trick.\n", vdec);

			VDISP_SendNewFrame(vdec->sync, &_buf, unref_frame_fromsync, vdec);
			VDISP_SendNewFrame(vdec->sync, &_buf, unref_frame_fromsync, vdec);
		} else {
			VDISP_SendNewFrame(vdec->sync, &_buf, unref_frame_fromsync, vdec);
		}

		logm_debug(vdec, "vdec:%p, display queue pushed. qlen %u\n", vdec,
				   VDISP_GetDispQLen(vdec->sync));

		vo_set_output_info(vdec->dest - LX_VDEC_DST_DE0,
						   buf->width - buf->crop_left - buf->crop_right,
						   buf->height - buf->crop_top - buf->crop_bottom,
						   buf->framerate_num, buf->framerate_den,
						   _buf.ui16ParH, _buf.ui16ParH,
						   buf->interlace == decoded_buffer_interlace_none);
	}

	spin_lock_irqsave(&vdec->dpbdump_lock, flag);
	if (vdec->dpbdump.data) {
		int head, tail;

		head = vdec->dpbdump.head;
		tail = vdec->dpbdump.tail;

		if ((head + 1) % vdec->dpbdump.size != tail) {
			/* give additional user count for dpb dup */
			if (info)
				info->user++;

			vdec->dpbdump.data[head] = buf;
			head++;
			head %= vdec->dpbdump.size;
			vdec->dpbdump.head = head;

			wake_up(&vdec->dpbdump.wq);
		} else
			logm_warning(vdec, "vdec:%p, dpbdump queue full\n", vdec);
	}
	spin_unlock_irqrestore(&vdec->dpbdump_lock, flag);

	return 0;
}

static int free_dpb(vdec_t *vdec)
{
	struct dpb *dpb;
	unsigned long flag;

	spin_lock_irqsave(&vdec->dpb_lock, flag);
	while (vdec->dpb) {
		dpb = vdec->dpb;

		logm_info(vdec, "vdec:%p, free %x\n", vdec, dpb->fb.y);
		if (!(vdec->flags & lx_vdec_flags_user_dpb)) {
			logm_info(vdec, "vdec:%p, my buffer.\n", vdec);
			vdec_free(dpb->fb.y);
		} else
			logm_info(vdec, "vdec:%p, user buffer.\n", vdec);
		vdec->dpb = dpb->next;

		kfree(dpb);
	}
	spin_unlock_irqrestore(&vdec->dpb_lock, flag);

	if (vdec->wait_dpb) {
		kfree(vdec->wait_dpb);
		vdec->wait_dpb = NULL;
	}

	return 0;
}

static int add_dpb(vdec_t *vdec, struct dpb *dpb)
{
	return 0;
}

static int set_dpb(vdec_t *vdec)
{
	struct dpb *dpb;
	unsigned long flag;

	spin_lock_irqsave(&vdec->dpb_lock, flag);
	dpb = vdec->dpb;
	while (dpb) {
		add_dpb(vdec, dpb);

		dpb = dpb->next;
	}
	spin_unlock_irqrestore(&vdec->dpb_lock, flag);

	if (vdec->wait_dpb) {
		kfree(vdec->wait_dpb);
		vdec->wait_dpb = NULL;
	}

	/* kick decoder */
	vdec->kick_decoder_count++;
	queue_work(vdec_wq, &kick_decoder_work);

	return 0;
}

static int allocate_dpb(vdec_t *vdec, int width, int height, int max_dpbs)
{
	int a;
	int fb_size;
	struct dpb *dpb;
	unsigned long flag;

	width = (width + 15) & ~15;
	height = (height + 15) & ~15;
	fb_size = width * height + width * height / 2;
	logm_debug(vdec, "vdec:%p, buffer %dx%d, fb_size %d, %d dpbs\n", vdec,
			   width, height, fb_size, max_dpbs);

	for (a = 0; a < max_dpbs; a++) {
		dpb = kzalloc(sizeof(*dpb), GFP_ATOMIC);
		if (!dpb) {
			logm_warning(vdec, "vdec:%p, no mem\n", vdec);
			break;
		}

		dpb->fb.y = vdec_alloc_pool("vpb", fb_size, 1 << 16, "raster dpb");
		dpb->fb.stride = width;
		dpb->fb.width = width;
		dpb->fb.height = height;

		logm_debug(vdec, "vdec:%p, dpb %x\n", vdec, dpb->fb.y);

		spin_lock_irqsave(&vdec->dpb_lock, flag);
		dpb->next = vdec->dpb;
		vdec->dpb = dpb;
		spin_unlock_irqrestore(&vdec->dpb_lock, flag);
	}

	if (a != max_dpbs) {
		logm_warning(vdec, "vdec:%p, failed to allocate dpb\n", vdec);

		free_dpb(vdec);

		return -1;
	}

	return 0;
}

static int print_buffer_info(vdec_t *vdec, decoded_buffer_t *buf)
{
	struct decoded_info *now;
	char *tmp;
	unsigned long flag;
	int tmp_len;
	const char *field_info, *pic_type;
	int a;

	spin_lock_irqsave(&vdec->decoded_buffers_lock, flag);
	for (tmp_len = 1, now = vdec->decoded_infos; now;
		 now = now->next, tmp_len += 3)
		;
	tmp = kmalloc(tmp_len, GFP_ATOMIC);
	if (tmp) {
		for (a = 0, now = vdec->decoded_infos; now; a++, now = now->next)
			sprintf(tmp + a * 3, " %02x", now->buffer.buffer_index & 0xff);
		tmp[a * 3] = 0;
	}
	spin_unlock_irqrestore(&vdec->decoded_buffers_lock, flag);

	switch (buf->interlace) {
	default:
		logm_warning(vdec, "unknown field info %d\n", buf->interlace);
		field_info = "XXXX";
		break;

	case decoded_buffer_interlace_none:
		field_info = "pro.";
		break;

	case decoded_buffer_interlace_top_first:
		field_info = "top.";
		break;

	case decoded_buffer_interlace_bottom_first:
		field_info = "bot.";
		break;
	}

	switch (buf->picture_type) {
	default:
		logm_warning(vdec, "unknown picture type %d\n", buf->picture_type);
		pic_type = "X";
		break;

	case decoded_buffer_picture_type_i:
		pic_type = "I";
		break;

	case decoded_buffer_picture_type_p:
		pic_type = "P";
		break;

	case decoded_buffer_picture_type_b:
		pic_type = "B";
		break;

	case decoded_buffer_picture_type_bi:
		pic_type = "BI";
		break;

	case decoded_buffer_picture_type_d:
		pic_type = "D";
		break;

	case decoded_buffer_picture_type_s:
		pic_type = "S";
		break;

	case decoded_buffer_picture_type_pskip:
		pic_type = "PSKIP";
		break;
	}

	logm_debug(vdec,
			   "vdec:%p, y:%07x,cb:%07x, "
			   "%2d,%dx%d(%d,%d,%d,%d,%d),(%dx%d)"
			   "%lld\n",
			   vdec, buf->addr_y, buf->addr_cb, buf->buffer_index, buf->width,
			   buf->height, buf->stride, buf->crop_left, buf->crop_right,
			   buf->crop_top, buf->crop_bottom, buf->display_width,
			   buf->display_height, buf->timestamp);

	logm_debug(vdec,
			   "vdec:%p, "
			   "fr:%d/%d,error blocks:%d,afd:%x, "
			   "par:%dx%d,flag:%x,%s(%d),%s,%s\n",
			   vdec, buf->framerate_num, buf->framerate_den, buf->error_blocks,
			   buf->active_format, buf->par_w, buf->par_h, buf->report,
			   field_info, buf->display_period & 7, pic_type,
			   tmp ? tmp : "<nomem>");

	if (vdec->dpb) {
		int a;
		struct dpb *dpb;

		for (a = 0, dpb = vdec->dpb; dpb; dpb = dpb->next, a++)
			;
		logm_debug(vdec, "vdec:%p, user dpbs, %d, registered\n", vdec, a);
	}

	if (tmp)
		kfree(tmp);

	return 0;
}

static int save_decoded_info(vdec_t *vdec, struct decoded_info *info)
{
	decoded_buffer_t *buf = &info->buffer;

	if (unlikely(vdec_force_frame_alternation) && buf->buffer_index >= 0) {
		noti_buf(&vdec->noti, LX_VDEC_READ_MAGIC("DECO"), buf);
		noti_buf(&vdec->noti, LX_VDEC_READ_MAGIC("ENDD"), buf);
		noti_buf(&vdec->noti, LX_VDEC_READ_MAGIC("DECO"), buf);

		/* one more frame user */
		info->user++;

		return 0;
	}

	if (unlikely((buf->buffer_index >= 0) &&
				 ((buf->interlace == decoded_buffer_interlace_top_only) ||
				  (buf->interlace == decoded_buffer_interlace_bottom_only)))) {
		decoded_buffer_t _buf;

		/* DISH CP exception
		 *
		 * DISH CP에서 배속 재생 시 TOP field만
		 * 반복해서 전달되는 경우가 있다. 이 경우 top,
		 * bottom 출력을 위해 두장의 event로
		 * 만들어준다.
		 *
		 * top을 두번 전달할 때 VDISP 쪽에서 예외처리를
		 * 할 것이며, 두번째 top field를 bottom으로
		 * 바꿀 것이다.
		 */

		_buf = *buf;

		if (_buf.interlace == decoded_buffer_interlace_top_only)
			_buf.interlace = decoded_buffer_interlace_top_first;
		else
			_buf.interlace = decoded_buffer_interlace_bottom_first;

		_buf.display_period = 1;

		noti_buf(&vdec->noti, LX_VDEC_READ_MAGIC("DECO"), &_buf);
		noti_buf(&vdec->noti, LX_VDEC_READ_MAGIC("ENDD"), &_buf);
		noti_buf(&vdec->noti, LX_VDEC_READ_MAGIC("DECO"), &_buf);

		/* one more frame user */
		info->user++;
		logm_debug(vdec, "vdec:%p, brainfart dish trick.\n", vdec);

		return 0;
	}

	noti_buf(&vdec->noti, LX_VDEC_READ_MAGIC("DECO"), buf);

	if (buf->meta_data_buf && buf->meta_data_size) {
		noti_save(&vdec->noti, LX_VDEC_READ_MAGIC("ADDI"), buf->meta_data_buf,
				  buf->meta_data_size);
		logm_debug(vdec, "vdec:%p, meta addr: %p, size: %d\n", vdec,
				   buf->meta_data_buf, buf->meta_data_size);
	}

	return 0;
}

static int fixup_decoded_info(vdec_t *vdec, decoded_buffer_t *buf)
{
	/* trick test for DISH CP */
	if (unlikely(vdec_test_dish_trick &&
				 buf->interlace != decoded_buffer_interlace_none))
		buf->interlace = decoded_buffer_interlace_top_only;

	/* progressive test */
	if (unlikely(vdec_force_progressive))
		buf->interlace = decoded_buffer_interlace_none;

	/* wrong framerate test */
	if (unlikely(vdec_test_wrong_fr)) {
		logm_debug(vdec, "vdec:%p, change framerate %d/%d to %d\n", vdec,
				   buf->framerate_num, buf->framerate_den, vdec_test_wrong_fr);

		buf->framerate_num = vdec_test_wrong_fr;
		buf->framerate_den = 1;
	}

	/* fixup too big framerate */
	if (buf->framerate_num > 0 && buf->framerate_den) {
		int d;

		d = gcd(buf->framerate_num, buf->framerate_den);
		buf->framerate_num /= d;
		buf->framerate_den /= d;
	}

	if (vdec_force_hdr_type && vdec_force_hdr_ch == vdec->port) {
		buf->hdr.transfer_characteristics = vdec_force_hdr_type;
		buf->hdr.hdr_transfer_characteristic_idc = vdec_force_hdr_type;
	}

	/* fill user_dpb_priv */
	buf->user_dpb_priv = 0;
	if (unlikely(vdec->flags & lx_vdec_flags_user_dpb)) {
		struct dpb *dpb, *pre;
		unsigned long flag;

		spin_lock_irqsave(&vdec->dpb_lock, flag);
		dpb = vdec->dpb;
		pre = dpb; // prevent compiler warning
		while (dpb) {
			if (dpb->fb.y == buf->addr_y) {
				break;
			}

			pre = dpb;
			dpb = dpb->next;
		}

		if (dpb) {
			buf->user_dpb_priv = dpb->fb.priv;

			/* remove the dpb */
			if (dpb == vdec->dpb)
				vdec->dpb = dpb->next;
			else
				pre->next = dpb->next;
			kfree(dpb);
		} else {
			buf->user_dpb_priv = 0;
			logm_error(vdec, "vdec:%p, unknown decoded buffer\n", vdec);
		}
		spin_unlock_irqrestore(&vdec->dpb_lock, flag);
	}

	buf->phys_y = buf->addr_y;
	buf->phys_cb = buf->addr_cb;
	buf->phys_cr = buf->addr_cr;

	return 0;
}

/* need spinlock (&info_hashs_lock); */
static bool is_unique_key(int key)
{
	struct list_head *now;

	list_for_each (now, &info_hashs[key % INFO_HASH_SIZE]) {
		struct decoded_info *info;

		info = container_of(now, struct decoded_info, hash);
		if (info->hash_key == key)
			return false;
	}

	return true;
}

/* returns
 *  0  : display ok
 *  <0 : failed. caller must clear the buffer
 */
static int check_decoded_info(vdec_t *vdec, decoded_buffer_t *buf)
{
	struct userdata *userdata = NULL;
	unsigned long flag;

	/* fikup decoded information */
	fixup_decoded_info(vdec, buf);

	/* wake cpbdump */
	if (vdec->cpbdump.addr)
		wake_up(&vdec->cpbdump.wq);

	if (unlikely(buf->error_blocks > 0)) {
		vdec->error_frames++;

		if (unlikely(vdec_error_block_threshold) &&
			vdec_error_block_threshold <= buf->error_blocks) {
			logm_info(vdec, "vdec:%p, drop error frame. %d\n", vdec,
					  buf->error_blocks);
			return -1;
		}
	}

	/* read userdata */
	if (buf->user_data_size > 0 || buf->user_data_size2 > 0)
		userdata = read_userdata(vdec, buf);

	if (likely(!(vdec->flags & lx_vdec_flags_user_dpb))) {
		struct decoded_info *info;

		/* save decoded info to local info structure */
		/* register the index and buffer address to the table that will
		 * be used in pushing to clear queue
		 */
		info = kmalloc(sizeof(*info), GFP_ATOMIC);
		if (info == NULL) {
			logm_error(vdec, "vdec:%p, kmalloc failed\n", vdec);
			free_userdata(vdec, userdata);
			return -1;
		}
		INIT_LIST_HEAD(&info->hash);
		info->buffer = *buf;
		info->user = 1;
		info->vdec = vdec;

		spin_lock_irqsave(&vdec->decoded_buffers_lock, flag);
		info->next = vdec->decoded_infos;
		vdec->decoded_infos = info;
		spin_lock(&info_hashs_lock);
		do {
			vdec_info_hash_count++;
			if (!vdec_info_hash_count)
				vdec_info_hash_count++;
		} while (!is_unique_key(vdec_info_hash_count));
		info->buffer.vdec_priv = info->hash_key = vdec_info_hash_count;
		list_add(&info->hash, &info_hashs[info->hash_key % INFO_HASH_SIZE]);
		spin_unlock(&info_hashs_lock);
		spin_unlock_irqrestore(&vdec->decoded_buffers_lock, flag);

		/* save decoded information */
		save_decoded_info(vdec, info);

		display_picture(vdec, info, NULL);
	} else {
		logm_debug(vdec, "vdec:%p, user dpb\n", vdec);

		/* save decoded information */
		noti_buf(&vdec->noti, LX_VDEC_READ_MAGIC("DECO"), buf);

		display_picture(vdec, NULL, buf);
	}

	/* send user data */
	if (userdata) {
		save_userdata(vdec, userdata);
		free_userdata(vdec, userdata);
	}

	noti_save(&vdec->noti, LX_VDEC_READ_MAGIC("ENDD"), NULL, 0);

	return 0;
}

decoded_buffer_t *vdec_search_decoded_buf(unsigned int priv)
{
	struct list_head *list, *now;
	unsigned long flag;
	struct decoded_info *ret = NULL;

	logm_debug(vdec, "search %d(%x)\n", priv, priv);

	spin_lock_irqsave(&info_hashs_lock, flag);
	list = &info_hashs[priv % INFO_HASH_SIZE];
	list_for_each (now, list) {
		struct decoded_info *info =
				container_of(now, struct decoded_info, hash);
		if (info->hash_key == priv) {
			ret = info;
			break;
		}
	}

	if (likely(ret)) {
		spin_unlock_irqrestore(&info_hashs_lock, flag);
		logm_debug(vdec, "vdec:%p, got. buffer:%d\n", ret->vdec,
				   ret->buffer.buffer_index);
		return &ret->buffer;
	}

	logm_warning(vdec, "cannot search %d(%x). listing current keys...\n", priv,
				 priv);
	list = &info_hashs[priv % INFO_HASH_SIZE];
	list_for_each (now, list) {
		struct decoded_info *info =
				container_of(now, struct decoded_info, hash);
		logm_warning(vdec, "key %d(%x)\n", info->hash_key, info->hash_key);
	}

	spin_unlock_irqrestore(&info_hashs_lock, flag);

	return NULL;
}

static void noti_picture_decteced(vdec_t *vdec);

static int decoded_queue_push_locked(vdec_t *vdec, decoded_q_t *q,
									 decoded_buffer_t *buf)
{
	logm_debug(vdec, "vdec:%p, report = 0x%08x\n", vdec, buf->report);

	if (unlikely(!vdec->control)) {
		logm_info(vdec, "vdec:%p, callback while closed control\n", vdec);
		return 0;
	}

	/* ignore repeated EOS */
	if (unlikely(buf->report & DECODED_REPORT_EOS)) {
		if (!(vdec->flags & FLAGS_INTER_WAIT_EOS)) {
			logm_debug(vdec, "vdec:%p, unexpected EOS. ignore\n", vdec);

			buf->report &= ~DECODED_REPORT_EOS;
		}
	}

	if (unlikely(buf->buffer_index < 0 && buf->report == 0)) {
		logm_debug(vdec, "vdec:%p, no information\n", vdec);

		return 0;
	}

	vdec->flush_on_cpb_full_count = 0;

	/* log decoded information... */
	if (logm_enabled(vdec, log_level_debug))
		print_buffer_info(vdec, buf);

	if (unlikely(buf->report & DECODED_REPORT_REQUEST_DPB)) {
		logm_debug(vdec, "vdec:%p, request %d dpbs\n", vdec,
				   buf->num_of_buffer_required);

		if (vdec->flags & lx_vdec_flags_user_dpb) {
			logm_debug(vdec, "vdec:%p, user should supply dpb memory\n", vdec);
			if (vdec->wait_dpb)
				kfree(vdec->wait_dpb);
			vdec->wait_dpb = kmalloc(sizeof(*buf), GFP_ATOMIC);
			if (!vdec->wait_dpb) {
				logm_warning(vdec, "vdec:%p, no mem\n", vdec);
				goto done;
			}
			*vdec->wait_dpb = *buf;
		} else if (vdec->flags & lx_vdec_flags_copy_dpb) {
			logm_debug(vdec, "vdec:%p, copy dpb mode\n", vdec);
			if (allocate_dpb(vdec, buf->width, buf->height, 1) >= 0)
				add_dpb(vdec, vdec->dpb);
		} else if (vdec->output_memory_format != LX_VDEC_MEMORY_FORMAT_RASTER) {
			logm_warning(vdec,
						 "vdec:%p, "
						 "request dpb on non raster dpb mode\n",
						 vdec);
			goto done;
		} else {
			if (allocate_dpb(vdec, buf->width, buf->height,
							 buf->num_of_buffer_required) >= 0)
				set_dpb(vdec);
		}
	}

	if (unlikely(buf->report & DECODED_REPORT_PRESCAN)) {
		//noti_picture_decteced (vdec);
		noti_save(&vdec->noti, LX_VDEC_READ_MAGIC("PICD"), &buf->picd_info,
				  sizeof(buf->picd_info));

		goto done;
	}

	if (likely(buf->buffer_index >= 0)) {
		if (check_decoded_info(vdec, buf) < 0) {
			logm_info(vdec,
					  "vdec:%p, "
					  "wrong frame. clear.\n",
					  vdec);

			DISP_CLEAR_Q_Push_Index(vdec->clear_q, buf->buffer_index);
		}
	} else {
		/* is there any DECOded information??? */
		noti_buf(&vdec->noti, LX_VDEC_READ_MAGIC("DECO"), buf);
		logm_debug(vdec, "vdec:%p, no display\n", vdec);
	}

done:
	if (unlikely(buf->report & DECODED_REPORT_EOS)) {
		if (vdec->flags & FLAGS_INTER_WAIT_EOS) {
			unsigned long flags;

			logm_info(vdec, "vdec:%p, got EOS. remove wait_eos flag\n", vdec);
			spin_lock_irqsave(&vdec->flags_lock, flags);
			vdec->flags &= ~FLAGS_INTER_WAIT_EOS;
			spin_unlock_irqrestore(&vdec->flags_lock, flags);
		}
	}

	return 0;
}

static int decoded_queue_push(decoded_q_t *q, decoded_buffer_t *buf)
{
	vdec_t *vdec = container_of(q, vdec_t, decoded_q);
	int ret;

	mutex_lock(&vdec->submodule_lock);
	ret = decoded_queue_push_locked(vdec, q, buf);
	mutex_unlock(&vdec->submodule_lock);

	return ret;
}

static int decoded_queue_max_size(decoded_q_t *q)
{
	vdec_t *vdec = container_of(q, vdec_t, decoded_q);
	int maxsize;

	if (vdec->dest == LX_VDEC_DST_BUFF)
		maxsize = vdec->noti.size;
	else
		maxsize = vdec->display_q_maxsize;

	logm_trace(vdec, "vdec:%p, %d\n", vdec, maxsize);

	return maxsize - 1;
}

static int decoded_queue_size(decoded_q_t *q)
{
	vdec_t *vdec = container_of(q, vdec_t, decoded_q);

	if (vdec->dest == LX_VDEC_DST_BUFF) {
		int head, tail, size;
		int ret;

		head = vdec->noti.head;
		tail = vdec->noti.tail;
		size = vdec->noti.size;

		if (head >= tail)
			ret = head - tail;
		else
			ret = size - tail + head;

		logm_trace(vdec, "vdec:%p, size %d\n", vdec, ret);
		return ret;
	}

	if (vdec->sync >= 0)
		return VDISP_GetDispQLen(vdec->sync);

	return 0;
}

static void free_extra_data(vdec_t *vdec)
{
	unsigned long flag;
	struct list_head *n;
	struct _extra_buffer_list *entry = NULL;

	while (1) {
		spin_lock_irqsave(&vdec->extra_buffer_list_lock, flag);
		if (list_empty(&vdec->extra_buffer_list)) {
			spin_unlock_irqrestore(&vdec->extra_buffer_list_lock, flag);
			break;
			;
		}

		n = vdec->extra_buffer_list.next;
		entry = list_entry(n, struct _extra_buffer_list, node);
		list_del(&entry->node);
		spin_unlock_irqrestore(&vdec->extra_buffer_list_lock, flag);

		logm_debug(vdec, "free extra %p, %pap\n", entry,
				   &entry->addr_extra_phys);

		if (entry->addr_extra_phys) {
			vdec_unmap(entry->addr_extra_virt);
			vdec_free_pool("vdec", entry->addr_extra_phys);
			entry->addr_extra_phys = 0;
		}

		kfree(entry);
		entry = NULL;
	}
}

static unsigned int active_pdec;

static int destroy_submodules_locked(vdec_t *vdec)
{
	unsigned long flag;
	int sync;
	int a, count;
	ves_t *ves;
	ves_t *ves2;
	control_t *control;
	char *cpb_pool_name;

	logm_info(vdec, "vdec:%p\n", vdec);

	if (vdec->clock_source < 0 && vdec->gstc_have_cut && vdec->port_adec >= 0) {
		unsigned int a = -1;
		AV_Set_AVLipSyncBase(vdec->port, vdec->port_adec, &a, &a);
	}

	spin_lock_irqsave(&vdec->submodule_spin_lock, flag);
	spin_lock(&vdec->submodule_control_spin_lock);
	ves = vdec->ves;
	ves2 = vdec->ves2;
	sync = vdec->sync;
	control = vdec->control;

	vdec->ves = NULL;
	vdec->ves2 = NULL;
	vdec->sync = -1;
	vdec->control = NULL;
	spin_unlock(&vdec->submodule_control_spin_lock);
	spin_unlock_irqrestore(&vdec->submodule_spin_lock, flag);

	if (sync >= 0) {
		int de_id = vdec->dest - LX_VDEC_DST_DE0;
		logm_user(vdec, 1, "display result => match %d, drop %d, freerun %d\n",
				  vdec->frame_matched, vdec->frame_dropped,
				  vdec->frame_freerun);

		logm_info(vdec, "close sync %d\n", sync);
		VDISP_Close(sync);

		vo_set_output_info(de_id, 0, 0, 0, 0, 0, 0, 0);
	}
	if (control) {
		logm_noti(vdec, "vdec:%p, close control %p\n", vdec, control);
		close_control(control);

		free_dpb(vdec);
	}
	if (ves) {
		logm_info(vdec, "vdec:%p, close ves %p\n", vdec, ves);
		ves_close(ves);

		active_pdec &= ~(1 << vdec->src);
	}
	if (ves2) {
		logm_info(vdec, "vdec:%p, close ves2 %p\n", vdec, ves2);
		ves_close(ves2);
	}

	if (vdec->flags & lx_vdec_flags_live)
		cpb_pool_name = "vpb";
	else
		cpb_pool_name = "cpb";

	if (vdec->cpb_allocated && vdec->cpb_addr) {
		logm_info(vdec, "vdec:%p, free cpb\n", vdec);
		vdec_free_pool(cpb_pool_name, vdec->cpb_addr);

		vdec->cpb_allocated = 0;
	}
	if (vdec->cpb_allocated2 && vdec->cpb_addr2) {
		logm_info(vdec, "vdec:%p, free cpb2\n", vdec);
		vdec_free_pool(cpb_pool_name, vdec->cpb_addr2);

		vdec->cpb_allocated2 = 0;
	}

	free_extra_data(vdec);

	/* free decoded_infos & extra data */
	while (1) {
		struct decoded_info *next, *now;
		unsigned long flag;

		spin_lock_irqsave(&vdec->decoded_buffers_lock, flag);
		if (!vdec->decoded_infos) {
			spin_unlock_irqrestore(&vdec->decoded_buffers_lock, flag);
			break;
		}

		now = vdec->decoded_infos;
		next = vdec->decoded_infos->next;

		spin_lock(&info_hashs_lock);
		list_del(&vdec->decoded_infos->hash);
		spin_unlock(&info_hashs_lock);

		vdec->decoded_infos = next;
		spin_unlock_irqrestore(&vdec->decoded_buffers_lock, flag);

		kfree(now);
	}

	spin_lock_irqsave(&vdec->decoded_buffers_lock, flag);
	spin_lock(&info_hashs_lock);
	for (a = 0, count = 0; a < INFO_HASH_SIZE; a++) {
		struct list_head *now;

		list_for_each (now, &info_hashs[a])
			count++;
	}
	logm_info(vdec, "vdec:%p, remaining infos %d\n", vdec, count);
	spin_unlock(&info_hashs_lock);
	spin_unlock_irqrestore(&vdec->decoded_buffers_lock, flag);

	/* wake up any pending poll() or read() system call */
	wake_up(&vdec->noti.wq);

	return 0;
}

static int destroy_submodules(vdec_t *vdec)
{
	int ret;

	logm_info(vdec, "vdec:%p, destroy submodule..\n", vdec);

	/* 먼저 submodule에 대해 동작을 멈춘 후 lock을 잡도록 한다. lock 안에서
	 * 동작을 멈추면 submodule의 callback이 호출돼 deadlock이 발생할 수
	 * 있다 */
	if (vdec->ves)
		ves_stop(vdec->ves);
	if (vdec->ves2)
		ves_stop(vdec->ves2);
	if (vdec->control) {
		logm_noti(vdec, "vdec:%p, flush control\n", vdec);
		stop_control(vdec->control);
		flush_control(vdec->control);
	}
	if (vdec->sync >= 0)
		VDISP_Stop(vdec->sync);

	flush_workqueue(vdec_wq);

	/* destroy module instance */
	mutex_lock(&device_list2_lock);
	mutex_lock(&vdec->submodule_lock);
	ret = destroy_submodules_locked(vdec);
	mutex_unlock(&vdec->submodule_lock);
	mutex_unlock(&device_list2_lock);

	return ret;
}

static void ves_event_cpb_full_ws(struct work_struct *work)
{
	unsigned long flag;
	vdec_t *vdec;
	vdec_t *now;
	struct decoded_info *cur_info;
	int a;
	unsigned int dq_len = 0;

check_again:
	mutex_lock(&device_list2_lock);

	spin_lock_irqsave(&device_list_lock, flag);
	now = device_list;
	vdec = NULL;
	while (now) {
		if (now->cpb_full_count) {
			vdec = now;
			logm_debug(vdec, "vdec:%p, cpb full count %d\n", vdec,
					   vdec->cpb_full_count);
			vdec->cpb_full_count = 0;
			break;
		}

		now = now->next;
	}
	spin_unlock_irqrestore(&device_list_lock, flag);

	if (vdec == NULL) {
		mutex_unlock(&device_list2_lock);
		return;
	}

	/* print information before reset */
	spin_lock_irqsave(&vdec->decoded_buffers_lock, flag);
	/* search in the decoded buffer list */
	for (a = 0, cur_info = vdec->decoded_infos; cur_info;
		 cur_info = cur_info->next, a++) {
		logm_noti(vdec,
				  "vdec:%p, "
				  "info index %d, "
				  "push index:%x, y:%07x, user %d\n",
				  vdec, a, cur_info->buffer.buffer_index,
				  cur_info->buffer.addr_y, cur_info->user);
	}
	spin_unlock_irqrestore(&vdec->decoded_buffers_lock, flag);

	if (vdec->sync >= 0) {
		dq_len = VDISP_GetDispQLen(vdec->sync);
		logm_noti(vdec, "dq %d\n", dq_len);
		if (dq_len == 0) {
			unsigned int error_code = 1;
			noti_save(&vdec->noti, LX_VDEC_READ_MAGIC("ERRO"), &error_code,
					  sizeof(error_code));
		}
	}

	logm_noti(vdec, "frame_decoded %d\n", vdec->frame_decoded);
	logm_noti(vdec, "frame_displaying %d\n", vdec->frame_displaying);
	logm_noti(vdec, "frame_matched %d\n", vdec->frame_matched);
	logm_noti(vdec, "frame_dropped %d\n", vdec->frame_dropped);
	logm_noti(vdec, "frame_freerun %d\n", vdec->frame_freerun);
	logm_noti(vdec, "error_frames %d\n", vdec->error_frames);
	logm_noti(vdec, "noti.tail %d\n", vdec->noti.tail);
	logm_noti(vdec, "noti.head %d\n", vdec->noti.head);

	logm_noti(vdec, "vdec:%p, cpb full. %d\n", vdec,
			  vdec->flush_on_cpb_full_count);
	if (vdec_flush_control_on_cpb_full && vdec->control) {
		logm_noti(vdec, "vdec:%p, reset control.\n", vdec);
		stop_control(vdec->control);
		flush_control(vdec->control);
	}
	mutex_lock(&vdec->submodule_lock);
	if (vdec->overflowed_ves) {
		logm_noti(vdec, "vdec:%p, flush ves.\n", vdec);
		ves_flush(vdec->overflowed_ves);
		vdec->overflowed_ves = NULL;
	}
	vdec->flush_on_cpb_full_count++;
	if (vdec_flush_control_on_cpb_full && vdec->control)
		start_control(vdec->control);
	mutex_unlock(&vdec->submodule_lock);
	mutex_unlock(&device_list2_lock);

	goto check_again;
}

static DECLARE_WORK(ves_event_cpb_full_work, ves_event_cpb_full_ws);

static void noti_picture_decteced(vdec_t *vdec)
{
	static ves_au_t prev_au = {};
	ves_au_t au = {};

	int num = ves_auib_num_active(vdec->ves);
	int i;
	int au_num = 2;

	// USER영역에서 CPB read전에는 CPB Cache contol이 필요함.
	// 그 전까지 임의로 buffering을 하도록 num값을 확인함.
	if (num > au_num) {
		for (i = 0; i < (num - au_num); i++) {
			LX_VDEC_PICD_T picd_info;

			if (!ves_auib_pop(vdec->ves, &au))
				continue;

			if (prev_au.start_addr == au.start_addr &&
				prev_au.end_addr == au.end_addr)
				continue;

			picd_info.start = au.start_addr - vdec->cpb_addr;
			picd_info.end = au.end_addr - vdec->cpb_addr;
			picd_info.size = au.size;
			picd_info.timestamp = au.pts;

			/* need for avs+ transcoding */
			if (au.type == VES_AU_HEADER)
				picd_info.au_type = LX_VAU_SEQH;
			else if (au.type == VES_AU_EOS)
				picd_info.au_type = LX_VAU_SEQE;
			else
				picd_info.au_type = LX_VAU_DATA;

			noti_save(&vdec->noti, LX_VDEC_READ_MAGIC("PICD"), &picd_info,
					  sizeof(picd_info));

			prev_au = au;

			logm_debug(vdec,
					   "vdec:%p, noti \"PICD\", offset %08x-%08x, size %d\n",
					   vdec, picd_info.start, picd_info.end, picd_info.size);

			// 정상적으로는 실제 CPB를 소비(memcopy등)한 후에 AUIB
			// Consume을 하는게 맞지만, 그럴경우 underrun이 발생하기
			// 때문에 noti를 전달 후에 바로 Consume하도록 변경함.
			ves_auib_consume_one_au(vdec->ves);

			/* wake cpbdump */
			if (vdec->cpbdump.addr)
				wake_up(&vdec->cpbdump.wq);
		}

		logm_debug(vdec, "vdec:%p, au addr %08x, size %d\n", vdec,
				   au.start_addr, au.size);
	}
}

static void ves_event(void *arg, VES_UPDATED_REASON reason)
{
	unsigned long flag;
	vdec_t *vdec = arg;

	logm_debug(vdec, "vdec:%p, ves%p reason:%d\n", vdec, vdec->ves, reason);

	spin_lock_irqsave(&vdec->submodule_spin_lock, flag);

	if (!vdec->ves ||
		(!(vdec->flags & lx_vdec_flags_open_pdec_only) && !vdec->control)) {
		logm_warning(vdec, "vdec:%p, no ves %p, control %p\n", vdec, vdec->ves,
					 vdec->control);
		spin_unlock_irqrestore(&vdec->submodule_spin_lock, flag);
		return;
	}

	switch (reason) {
	case VES_PIC_DETECTED:
		/* noti pic detected */
		if (vdec->flags & lx_vdec_flags_open_pdec_only) {
			noti_picture_decteced(vdec);
		} else {
			/* kick decoder */
			vdec->kick_decoder_count++;
			queue_work(vdec_wq, &kick_decoder_work);

			/* wake cpbdump */
			if (vdec->cpbdump.addr)
				wake_up(&vdec->cpbdump.wq);
		}
		break;

	case VES_CPB_ALMOST_FULL: {
		logm_info(vdec, "vdec:%p, cpb almost full\n", vdec);
		vdec->overflowed_ves = vdec->ves;
		vdec->cpb_full_count++;
		if (vdec->flush_on_cpb_full_count < 50) {
			queue_work(vdec_wq, &ves_event_cpb_full_work);
		}
		break;
	}

	default:
		break;
	}

	spin_unlock_irqrestore(&vdec->submodule_spin_lock, flag);
}

static int set_scan_picture(vdec_t *vdec, LX_VDEC_PIC_SCAN_T scan)
{
	vdec->scan_mode = scan;
	logm_info(vdec, "vdec:%p, scanmode %d\n", vdec, scan);
	if (vdec->control) {
		VDEC_SCAN_TYPE_T _scan = VDEC_SCAN_ALL;

		switch (scan) {
		case LX_VDEC_PIC_SCAN_ALL:
			_scan = VDEC_SCAN_ALL;
			break;
		case LX_VDEC_PIC_SCAN_I:
			_scan = VDEC_SCAN_I;
			break;
		case LX_VDEC_PIC_SCAN_IP:
			_scan = VDEC_SCAN_IP;
			break;
		case LX_VDEC_PIC_SCAN_I_BRAINFART_DISH_TRICK:
			_scan = VDEC_SCAN_DISH_TRICK;
			break;
		default:
			logm_warning(vdec, "vdec:%p unknown scanmode %d\n", vdec, scan);
			return -EINVAL;
		}

		if (unlikely(vdec_test_dish_trick_set))
			_scan = VDEC_SCAN_DISH_TRICK;
		control_set_scan_mode(vdec->control, _scan);
	}

	return 0;
}

const char *src_name(LX_VDEC_SRC_T s)
{
	switch (s) {
	case LX_VDEC_SRC_SDEC0:
		return "sdec0";
	case LX_VDEC_SRC_SDEC1:
		return "sdec1";
	case LX_VDEC_SRC_SDEC2:
		return "sdec2";
	case LX_VDEC_SRC_BUFF:
		return "fileplay";
	case LX_VDEC_SRC_BUFFTVP:
		return "tvp";
	default:
		return "unknown";
	}
}

const char *codec_name(LX_VDEC_CODEC_T c)
{
	switch (c) {
	case LX_VDEC_CODEC_H264_HP:
		return "h264_hp";
	case LX_VDEC_CODEC_H264_MVC:
		return "h264_mvc";
	case LX_VDEC_CODEC_H263_SORENSON:
		return "h263_sorenson";
	case LX_VDEC_CODEC_VC1_RCV_V1:
		return "vc1_rcv_v1";
	case LX_VDEC_CODEC_VC1_RCV_V2:
		return "vc1_rcv_v2";
	case LX_VDEC_CODEC_VC1_ES:
		return "vc1_es";
	case LX_VDEC_CODEC_MPEG2_HP:
		return "mpeg2_hp";
	case LX_VDEC_CODEC_MPEG4_ASP:
		return "mpeg4_asp";
	case LX_VDEC_CODEC_XVID:
		return "xvid";
	case LX_VDEC_CODEC_DIVX3:
		return "divx3";
	case LX_VDEC_CODEC_DIVX4:
		return "divx4";
	case LX_VDEC_CODEC_DIVX5:
		return "divx5";
	case LX_VDEC_CODEC_RVX:
		return "rvx";
	case LX_VDEC_CODEC_AVS:
		return "avs";
	case LX_VDEC_CODEC_VP8:
		return "vp8";
	case LX_VDEC_CODEC_THEORA:
		return "theora";
	case LX_VDEC_CODEC_HEVC:
		return "hevc";
	case LX_VDEC_CODEC_VP9:
		return "vp9";
	case LX_VDEC_CODEC_AVS2:
		return "avs2";
	case LX_VDEC_CODEC_AV1:
		return "av1";
	default:
		return "unknown";
	}
}

static int init_input(vdec_t *vdec)
{
	VES_SRC src;
	VES_SRC src2;

	/* check input and output */
	{
		struct {
			LX_VDEC_SRC_T s1;
			VES_SRC s2;
		} srcs[] = {
			{
					LX_VDEC_SRC_SDEC0,
					VES_SRC_PDEC0,
			},
			{
					LX_VDEC_SRC_SDEC1,
					VES_SRC_PDEC1,
			},
			{
					LX_VDEC_SRC_BUFF,
					VES_SRC_FILEPLAY,
			},
			{
					LX_VDEC_SRC_BUFFTVP,
					VES_SRC_TVP,
			},
		};
		int a;

		for (a = 0; a < ARRAY_SIZE(srcs); a++) {
			if (vdec->src == srcs[a].s1) {
				src = srcs[a].s2;
				break;
			}
		}
		if (a == ARRAY_SIZE(srcs)) {
			logm_warning(vdec, "vdec:%p, unknown input device %d\n", vdec,
						 vdec->src);
			return -1;
		}

		logm_info(vdec, "vdec:%p, input %s\n", vdec, src_name(vdec->src));
	}

	/* open input device */
	if (LX_VDEC_SRC_SDEC0 <= vdec->src && vdec->src <= LX_VDEC_SRC_SDEC2 &&
		active_pdec & (1 << vdec->src)) {
		logm_warning(vdec,
					 "vdec:%p, input device, %s, "
					 "already occupied. 0x%x\n",
					 vdec, src_name(vdec->src), active_pdec);
		return -1;
	}

	/* hfr mode check */
	if (vdec->framerate_den_container) {
		unsigned long long framerate = 0;
		// framerate 61 or more, 0
		framerate = vdec->framerate_num_container;
		do_div(framerate, vdec->framerate_den_container);
		if ((framerate >= 61) || (framerate == 0)) {
			// exeed framesize 1920x1440
			if (vdec->width_container && vdec->height_container &&
				((vdec->width_container >> 4) * (vdec->height_container >> 4) >
				 10800)) {
				vdec->flags |= lx_vdec_flags_hfr;
				logm_noti(vdec, "vdec:%p, hfr mode (%dx%d) (%d/%d) \n", vdec,
						  vdec->width_container, vdec->height_container,
						  vdec->framerate_num_container,
						  vdec->framerate_den_container);
			}
		}
	}

	if (!vdec->cpb_size) {
		if (vdec->opmode == LX_VDEC_OPMOD_ONE_FRAME) {
			vdec->cpb_size = 0x1F0000;
		} else if (vdec->flags & lx_vdec_flags_8k || vdec_force_8k) {
			vdec->cpb_size = vdec_default_cpb_size * 3;
		} else {
			if (vdec->flags & lx_vdec_flags_live &&
				vdec->codec != LX_VDEC_CODEC_HEVC)
				vdec->cpb_size = VDEC_2K_LIVE_CPB_SIZE; // live(!hevc) 8 MB
			else if (vdec->flags & lx_vdec_flags_live ||
					 vdec->flags & lx_vdec_flags_hfr || vdec_force_hfr)
				vdec->cpb_size = VDEC_UHD_CPB_SIZE; //live(hevc),hfr for 11 MB
			else if (vdec->width_container && vdec->height_container &&
					 ((vdec->width_container >> 4) *
							  (vdec->height_container >> 4) >
					  10800)) {
				vdec->cpb_size =
						VDEC_UHD_CPB_SIZE; //exeed framesize 1920x1440 for 11 MB
			} else
				vdec->cpb_size = vdec_default_cpb_size;
		}
		vdec->cpb_size &= PAGE_MASK;
	}
	vdec->decoding_queue_size = vdec->cpb_size;

	if (!vdec->cpb_addr) {
#ifndef ioremap_cache
#ifdef ioremap_cached
#define ioremap_cache(c, s) ioremap_cached(c, s)
#else
#define ioremap_cache(c, s) ioremap(c, s)
#endif
#endif
		if (vdec->flags & lx_vdec_flags_live) {
			vdec->cpb_addr =
					vdec_alloc_pool("vpb", vdec->cpb_size, 1 << 12, "cpb");
		} else {
			vdec->cpb_addr =
					vdec_alloc_pool("cpb", vdec->cpb_size, 1 << 12, "cpb");
		}

		vdec->cpb_allocated = 1;
	}

	if (!vdec->cpb_addr) {
		logm_warning(vdec, "vdec:%p, no CPB\n", vdec);
		return -1;
	}

	logm_info(vdec, "vdec:%p, opening ves, cpb_size %x\n", vdec,
			  vdec->cpb_size);
	vdec->ves = ves_open(src, vdec->codec, vdec->cpb_addr, vdec->cpb_size,
						 ves_event, vdec);
	if (!vdec->ves) {
		logm_warning(vdec, "vdec:%p, ves open failed\n", vdec);
		return -1;
	}

	if (vdec->hfr_mode == LX_VDEC_HFR_MODE_2PID || vdec_force_hfr_2pid) {
		vdec->cpb_addr2 =
				vdec_alloc_pool("vpb", vdec->cpb_size, 1 << 12, "cpb");
		if (!vdec->cpb_addr2) {
			logm_warning(vdec, "vdec:%p, no CPB2\n", vdec);
			return -1;
		}
		vdec->cpb_allocated2 = 1;
		if (src == VES_SRC_PDEC0)
			src2 = VES_SRC_PDEC1;
		else if (src == VES_SRC_PDEC1)
			src2 = VES_SRC_PDEC0;
		else {
			logm_warning(vdec, "vdec:%p src%d incorrect\n", vdec, src);
			return -1;
		}
		vdec->ves2 = ves_open(src2, vdec->codec, vdec->cpb_addr2,
							  vdec->cpb_size, ves_event, vdec);
		if (!vdec->ves2) {
			logm_warning(vdec, "vdec:%p, ves2 open failed\n", vdec);
			return -1;
		}
		vdec->src2 = src2;
		ves_set_option(vdec->ves2, VES_OPTION_DISABLE_STORE_ON_VPSSPS, true);
	}
	if (vdec->flags & lx_vdec_flags_non_bytestream) {
		logm_info(vdec, "vdec:%p, set non-bytestream\n", vdec);
		ves_set_option(vdec->ves, VES_OPTION_NON_BYTESTREAM, true);
	}

	if (vdec->flags & lx_vdec_flags_dolby_vision) {
		logm_info(vdec, "vdec:%p, set dolby_vision\n", vdec);
		ves_set_option(vdec->ves, VES_OPTION_DOLBY_VISION, true);
	}

	if (vdec->flags & lx_vdec_flags_test_app) {
		logm_info(vdec, "vdec:%p, set test_app\n", vdec);
		ves_set_option(vdec->ves, VES_OPTION_TEST_APP, true);
	}

	active_pdec |= 1 << vdec->src;

	return 0;
}

static void control_state_changed_callback(void *priv)
{
	unsigned long flag;
	vdec_t *vdec;
	control_t *control = (control_t *)priv;

	spin_lock_irqsave(&device_list_lock, flag);
	vdec = device_list;
	while (vdec) {
		if (vdec->control == control)
			break;

		vdec = vdec->next;
	}
	if (likely(vdec)) {
		logm_trace(vdec, "vdec:%p, control%p state changed\n", vdec,
				   vdec->control);
#if defined(__XTENSA__)
		queue_work(vdec_wq, &vdec->ipc_vdec_update_poll_work);
#else
		wake_up_all(&vdec->codec_state_changed);
#endif
	} else
		logm_warning(vdec, "vdec:xxxxxxxx, unknown control %p\n", control);

	spin_unlock_irqrestore(&device_list_lock, flag);
}

static int init_codec(vdec_t *vdec)
{
	VDEC_CODEC_T codec;
	const struct {
		LX_VDEC_CODEC_T c1;
		VDEC_CODEC_T c2;
	} cs[] = {
		/* clang-format off */
		{ LX_VDEC_CODEC_H264_HP, VDEC_CODEC_H264_HP,},
		{ LX_VDEC_CODEC_H264_MVC, VDEC_CODEC_H264_MVC,},
		{ LX_VDEC_CODEC_H263_SORENSON, VDEC_CODEC_H263_SORENSON,},
		{ LX_VDEC_CODEC_VC1_RCV_V1, VDEC_CODEC_VC1_RCV_V1,},
		{ LX_VDEC_CODEC_VC1_RCV_V2, VDEC_CODEC_VC1_RCV_V2,},
		{ LX_VDEC_CODEC_VC1_ES, VDEC_CODEC_VC1_ES,},
		{ LX_VDEC_CODEC_MPEG2_HP, VDEC_CODEC_MPEG2_HP,},
		{ LX_VDEC_CODEC_MPEG4_ASP, VDEC_CODEC_MPEG4_ASP,},
		{ LX_VDEC_CODEC_XVID, VDEC_CODEC_XVID,},
		{ LX_VDEC_CODEC_DIVX3, VDEC_CODEC_DIVX3,},
		{ LX_VDEC_CODEC_DIVX4, VDEC_CODEC_DIVX4,},
		{ LX_VDEC_CODEC_DIVX5, VDEC_CODEC_DIVX5,},
		{ LX_VDEC_CODEC_RVX, VDEC_CODEC_RVX,},
		{ LX_VDEC_CODEC_AVS, VDEC_CODEC_AVS,},
		{ LX_VDEC_CODEC_VP8, VDEC_CODEC_VP8,},
		{ LX_VDEC_CODEC_THEORA, VDEC_CODEC_THEORA,},
		{ LX_VDEC_CODEC_HEVC, VDEC_CODEC_HEVC,},
		{ LX_VDEC_CODEC_VP9, VDEC_CODEC_VP9,},
		{ LX_VDEC_CODEC_AVS2, VDEC_CODEC_AVS2,},
		{ LX_VDEC_CODEC_AV1, VDEC_CODEC_AV1,}
		/* clang-format on */
	};
	int a;
	control_open_info_t oi;

	/* check codec */
	for (a = 0; a < ARRAY_SIZE(cs); a++) {
		if (cs[a].c1 == vdec->codec) {
			codec = cs[a].c2;
			break;
		}
	}
	if (a == ARRAY_SIZE(cs)) {
		logm_warning(vdec, "vdec:%p, unknown codec %d\n", vdec, vdec->codec);
		return -1;
	}

	/* open decoder */
	memset(&oi, 0, sizeof(oi));
	oi.ves = vdec->ves;
	oi.ves2 = vdec->ves2;
	oi.priv = vdec;
	oi.codec = codec;
	oi.cpb_addr = vdec->cpb_addr;
	oi.cpb_size = vdec->cpb_size;
	if (vdec->cpb_addr2) {
		oi.cpb_size *= 2;
		if (vdec->cpb_addr2 < vdec->cpb_addr)
			oi.cpb_addr = vdec->cpb_addr2;
	}
	oi.clear_q = vdec->clear_q;
	oi.decoded_q = &vdec->decoded_q;
	oi.state_changed = control_state_changed_callback;
	if (vdec->frame_requested == 1) {
		oi.config |= CONTROL_SINGLE_FRM_DEC;
		oi.config |= CONTROL_NO_DELAY;
	}
	if (vdec->flags & lx_vdec_flags_low_latency)
		oi.config |= CONTROL_NO_DELAY;
	if (vdec->flags & lx_vdec_flags_uhd || vdec_force_uhd)
		oi.config |= CONTROL_ULTRA_HD;
	if (vdec->flags & lx_vdec_flags_no_dpb_compress || vdec_force_no_comp)
		oi.config |= CONTROL_NO_DPB_COMP;
	if (vdec->flags & lx_vdec_flags_dolby_vision || vdec_force_dolby_vision)
		oi.config |= CONTROL_DOLBY_VISION;
	if (vdec->flags & lx_vdec_flags_dovi_bl)
		oi.config |= CONTROL_DOVI_BL;
	if (vdec->flags & lx_vdec_flags_dovi_el)
		oi.config |= CONTROL_DOVI_EL;
	if (vdec->flags & lx_vdec_flags_pvr)
		oi.config |= CONTROL_USE_PVR;
	else if (vdec->flags & lx_vdec_flags_live)
		oi.config |= CONTROL_LIVE_CHANNEL;
	else if (vdec->dest < LX_VDEC_DST_BUFF && vdec->clock_source >= 0)
		oi.config |= CONTROL_LIVE_CHANNEL;
	if (vdec->flags & lx_vdec_flags_prescan)
		oi.config |= CONTROL_USE_PRESCAN;
	oi.shvc_target_layer_id = VDEC_SHVC_ENHANCE_INVALID;
	if (vdec->flags & lx_vdec_flags_shvc_el) {
		oi.codec = VDEC_CODEC_SHVC;
		oi.shvc_target_layer_id = VDEC_SHVC_ENHANCE_LAYER;
	} else if (vdec->flags & lx_vdec_flags_shvc_bl) {
		oi.codec = VDEC_CODEC_SHVC;
		oi.shvc_target_layer_id = VDEC_SHVC_BASE_LAYER;
	}
	if (vdec->flags & lx_vdec_flags_uhd_cont)
		oi.config |= CONTROL_ULTRA_HD_CONT;
	if (vdec->src != LX_VDEC_SRC_BUFF)
		oi.has_cpb_wrap = true;

	if (vdec->flags & lx_vdec_flags_hfr ||
		vdec->hfr_mode == LX_VDEC_HFR_MODE_CAND || vdec_force_hfr)
		oi.config |= CONTROL_HFR;
	if (vdec->hfr_seamless)
		oi.config |= CONTROL_HFR_SEAMLESS;
	if (vdec->hfr_mode == LX_VDEC_HFR_MODE_2PID || vdec_force_hfr_2pid)
		oi.config |= CONTROL_HFR_2PID;
	if (vdec->flags & lx_vdec_flags_8k || vdec_force_8k)
		oi.config |= CONTROL_8K;

	if (vdec_run_in_lite_model == 0)
		oi.config |= CONTROL_ADV_MODEL;

	if ((vdec->flags & lx_vdec_flags_monopolize &&
		 vdec->codec == LX_VDEC_CODEC_AV1) ||
		vdec_force_monopolize)
		oi.config |= CONTROL_MONOPOLIZE;

	if (vdec->flags & lx_vdec_flags_R2R || vdec_force_r2r)
		oi.config |= CONTROL_R2R;

	oi.max_temporal_id = vdec->max_temporal_id;
	if (vdec_default_max_temporal_id != -1)
		oi.max_temporal_id = vdec_default_max_temporal_id;

	logm_noti(
			vdec,
			"vdec:%p, ch%d,%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s max_tid:%d\n",
			vdec, vdec->port, codec_name(vdec->codec),
			!!(oi.config & CONTROL_NO_DELAY) ? ",lowdelay" : "",
			!!(oi.config & CONTROL_ULTRA_HD) ? ",4k" : "",
			!!(oi.config & CONTROL_ULTRA_HD_CONT) ? ",4k_cont" : "",
			!!(oi.config & CONTROL_MONOPOLIZE) ? ",monopolize" : "",
			!!(oi.config & CONTROL_8K) ? ",8k" : "",
			!!(oi.config & CONTROL_LIVE_CHANNEL) ? ",live" : "",
			!!(oi.config & CONTROL_USE_PVR) ? ",pvr" : "",
			!!(oi.config & CONTROL_NO_DPB_COMP) ? ",nodpbcomp" : "",
			!!(oi.config & CONTROL_DOLBY_VISION) ? ",dovi" : "",
			!!(oi.config & CONTROL_USE_PRESCAN) ? ",prescan" : "",
			!!(oi.config & CONTROL_DOVI_BL) ? ",dovi_bl" : "",
			!!(oi.config & CONTROL_DOVI_EL) ? ",dovi_el" : "",
			!!(oi.config & CONTROL_HFR) ? ",hfr" : "",
			!!(oi.config & CONTROL_USE_RASTER_MAP) ? ",raster" : ",tiled",
			!!(oi.config & CONTROL_HFR_2PID) ? ",hfr_2pid" : "",
			!!(oi.config & CONTROL_ADV_MODEL) ? ",adv_model" : ",lite_model",
			!!(oi.config & CONTROL_HFR_SEAMLESS) ? ",hfr_seamless" : "",
			!!(oi.config & CONTROL_R2R) ? ",r2r" : "",
			(oi.shvc_target_layer_id == 0 ?
					 ",shvc_bl" :
					 (oi.shvc_target_layer_id == 1) ? ",shvc_el" : ""),
			oi.max_temporal_id);

	if (vdec_test_copy_mode) {
		logm_info(vdec, "vdec:%p, vdec_test_copy_mode\n", vdec);
		vdec->output_memory_format = LX_VDEC_MEMORY_FORMAT_RASTER;
		vdec->flags |= lx_vdec_flags_copy_dpb;
	}
	if (vdec->output_memory_format == LX_VDEC_MEMORY_FORMAT_RASTER)
		oi.config |= CONTROL_USE_RASTER_MAP;

	if (vdec_preferred_dec && strlen(vdec_preferred_dec) > 3) {
		logm_info(vdec, "vdec:%p, set preferred decoder. %s\n", vdec,
				  vdec_preferred_dec);

		vdec->preferred_dec = vdec_preferred_dec[0];
		vdec->preferred_dec |= vdec_preferred_dec[1] << 8;
		vdec->preferred_dec |= vdec_preferred_dec[2] << 16;
		vdec->preferred_dec |= vdec_preferred_dec[3] << 24;
	}

	oi.framerate_container_num = vdec->framerate_num_container;
	oi.framerate_container_den = vdec->framerate_den_container;
	logm_info(vdec, "vdec:%p, fr %d/%d\n", vdec, vdec->framerate_num_container,
			  vdec->framerate_den_container);

	oi.hfr_id = 0;

	vdec->control = open_control(&oi);
	if (!vdec->control) {
		logm_warning(vdec, "vdec:%p, open control failed\n", vdec);
		return -1;
	}
	if (vdec->scan_mode != LX_VDEC_PIC_SCAN_ALL)
		set_scan_picture(vdec, vdec->scan_mode);

	return 0;
}

static int init_submodules_locked(vdec_t *vdec)
{
	if (init_input(vdec) < 0)
		return -1;

	/* doesn't open output and codec module for AVSP workaround case */
	if (vdec->flags & lx_vdec_flags_open_pdec_only || vdec_force_open_pdec_only)
		return 0;

	if (init_codec(vdec) < 0)
		return -1;

	logm_info(vdec, "opened control %p\n", vdec->control);
	logm_info(vdec, "opened ves %p ves2 %p\n", vdec->ves, vdec->ves2);
	logm_info(vdec, "opened sync %d\n", vdec->sync);

	return 0;
}

static int init_submodules(vdec_t *vdec)
{
	int ret;

#define printvar(f, v) logm_info(vdec, "vdec:%p, " #v ": %" #f "\n", vdec, v)
	printvar(d, vdec->src);
	printvar(d, vdec->dest);
	printvar(d, vdec->output_memory_format);
	printvar(d, vdec->opmode);
	printvar(d, vdec->frame_requested);
#undef printvar
	logm_info(vdec, "vdec:%p, clock source %d\n", vdec, vdec->clock_source);

	if (vdec_force_raster_memory) {
		logm_info(vdec, "vdec:%p, force to use raster memory\n", vdec);
		vdec->output_memory_format = LX_VDEC_MEMORY_FORMAT_RASTER;
	}

	ret = init_submodules_locked(vdec);
	if (ret < 0) {
		logm_warning(vdec, "vdec:%p, failed to open ch ret %d\n", vdec, ret);

		destroy_submodules(vdec);

		return -1;
	}

	logm_info(vdec, "vdec:%p\n", vdec);
	return 0;
}

static void _reset(vdec_t *vdec)
{
	logm_info(vdec, "vdec:%p\n", vdec);

	if (vdec->control) {
		stop_control(vdec->control);
		flush_control(vdec->control);
	}
	if (vdec->ves) {
		ves_reset(vdec->ves);
	}
	if (vdec->ves2) {
		ves_reset(vdec->ves2);
	}

	if (vdec->clock_source < 0 && vdec->port_adec >= 0) {
		unsigned int a = -1;

		/* clear base time */
		AV_Set_AVLipSyncBase(vdec->port, vdec->port_adec, &a, &a);
	}

	/* cut gstc again */
	vdec->gstc_have_cut = 0;

	if (vdec->sync >= 0)
		VDISP_Flush(vdec->sync);

	noti_save(&vdec->noti, LX_VDEC_READ_MAGIC("FLSH"), NULL, 0);

	vdec->frame_decoded = 0;

	if (vdec->control)
		start_control(vdec->control);
}

static int _flush(vdec_t *vdec)
{
	int ret = 0;

	logm_info(vdec, "vdec:%p\n", vdec);

	vdec->flushed = 1;
	if (vdec->control) {
		stop_control(vdec->control);
		flush_control(vdec->control);
	}
	if (vdec->ves) {
		ves_flush(vdec->ves);
	}
	if (vdec->ves2) {
		ves_flush(vdec->ves2);
	}

	if (vdec->clock_source < 0 && vdec->port_adec >= 0) {
		unsigned int a = -1;

		/* clear base time */
		AV_Set_AVLipSyncBase(vdec->port, vdec->port_adec, &a, &a);
	}

	/* cut gstc again */
	vdec->gstc_have_cut = 0;

	if (vdec->sync >= 0)
		VDISP_Flush(vdec->sync);

	noti_save(&vdec->noti, LX_VDEC_READ_MAGIC("FLSH"), NULL, 0);

	vdec->frame_decoded = 0;

	if (vdec->control)
		start_control(vdec->control);

	return (ret);
}

/* returns:
 *  0  : should wait more
 *  >0 : can write/alloc buffer
 *  <0 : error
 */
static int check_buffer(vdec_t *vdec, unsigned int es_size)
{
	int used_cpb = 0, used_auib = 0;
	unsigned int wr_phys = 0, cpb_base_phys = 0;

	used_cpb = ves_cpb_get_used_buffer(vdec->ves);
	used_auib = ves_auib_num_active_frame(vdec->ves);

	// au wraparound is removed so we need to add size of not used extra cpb size.
	wr_phys = ves_cpb_get_wptr(vdec->ves);
	cpb_base_phys = vdec->cpb_addr;
	if (wr_phys - cpb_base_phys + es_size > vdec->cpb_size) {
		used_cpb += (vdec->ves->cpb.size - (wr_phys - cpb_base_phys));
		logm_info(vdec, "vdec:%p, cpb wrap %x (%x, %x)\n", vdec, used_cpb,
				  wr_phys, cpb_base_phys);
	}

	if (vdec->decoding_queue_size < es_size) {
		logm_warning(vdec, "vdec:%p, too big es. %d\n", vdec, es_size);
		return -EFBIG;
	}

	if (used_auib == 0 && (vdec->decoding_queue_size < used_cpb + es_size)) {
		logm_warning(vdec, "vdec:%p, not enough cpb while no auib\n", vdec);
		return -EFBIG;
	}

	if (vdec->decoding_queue_size <= used_cpb + es_size)
		return 0;

	if (vdec->decoding_queue_slots <= used_auib)
		return 0;

	return 1;
}

static int get_buffer_status(vdec_t *vdec, LX_VDEC_IO_BUFFER_STATUS_T *status)
{
	mutex_lock(&vdec->submodule_lock);

	if (!vdec->ves) {
		logm_debug(vdec, "no channel. use default\n");

		if (vdec->cpb_size)
			status->cpb_size = vdec->cpb_size;
		else
			status->cpb_size = vdec_default_cpb_size;
		status->cpb_depth = 0;
		status->auib_size = VES_AUIB_NUM_OF_NODE;
		status->auib_depth = 0;
		status->frame_count = 0;
	} else {
		status->cpb_size = vdec->ves->cpb.size;
		status->cpb_depth = ves_cpb_get_used_buffer(vdec->ves);
		status->auib_size = VES_AUIB_NUM_OF_NODE;
		status->auib_depth = ves_auib_num_active(vdec->ves);
		status->frame_count = ves_auib_num_active_frame(vdec->ves);
	}

	mutex_unlock(&vdec->submodule_lock);

	return 0;
}

/* used for SVP path */
static int update_buffer(vdec_t *vdec, LX_VDEC_IO_UPDATE_BUFFER_T *buffer)
{
	int ret = 0;
	wait_queue_head_t *wq;
	unsigned int au_addr = buffer->au_addr;
	VES_AU_TYPE au_type;
	cpb_mem_buf_t buf;

	if (!vdec->control) {
		logm_warning(vdec, "vdec:%p, no control\n", vdec);
		return -EFAULT;
	}

	if (!vdec->ves) {
		logm_warning(vdec, "vdec:%p, no ves\n", vdec);
		return -EFAULT;
	}

	if (buffer->au_size == 0) {
		logm_warning(vdec, "vdec:%p, no data\n", vdec);
		return -EFAULT;
	}

	/* flush check */
	if (vdec->flushed)
		vdec->flushed = 0;

	wq = ves_auib_get_wait_queue_head(vdec->ves);
	ret = wait_event_interruptible(*wq, !!check_buffer(vdec, buffer->au_size));
	if (ret < 0)
		return ret;

	ret = check_buffer(vdec, buffer->au_size);
	if (ret < 0) {
		logm_warning(vdec, "not enough cpb\n");
		return ret;
	}

	/* check this buffer should be flushed */
	if (vdec->flushed) {
		logm_debug(vdec, "vdec:%p, flush this buffer\n", vdec);
		vdec->flushed = 0;
		return 0;
	}

	logm_debug(vdec,
			   "vdec:%p, qlen:%d(%d), %lld(%08llx), "
			   "framecount %d, data(%d):%x\n",
			   vdec, ves_auib_num_active_frame(vdec->ves),
			   ves_auib_num_active(vdec->ves), buffer->timestamp,
			   buffer->timestamp, buffer->frame_count, buffer->au_size,
			   au_addr);

	if (!vdec->ves)
		goto done;

	if (vdec->src != LX_VDEC_SRC_BUFFTVP &&
		!access_ok(VERIFY_READ, au_addr, buffer->au_size)) {
		logm_warning(vdec, "Oops\n");
		ret = -EFAULT;
		goto done;
	} else {
		if (au_addr < vdec->cpb_addr ||
			au_addr > vdec->cpb_addr + vdec->cpb_size) {
			logm_error(
					vdec,
					"vdec:%p, you give bad address(0x%x) au to vdec(cpb 0x%x to 0x%x). it is NOT vdec issue.\n",
					vdec, au_addr, vdec->cpb_addr,
					vdec->cpb_addr + vdec->cpb_size);
			ret = -EFAULT;
			goto done;
		}
	}

	switch (buffer->au_type) {
	default:
		logm_warning(vdec, "vdec:%p, wrong au type %d\n", vdec,
					 buffer->au_type);

		// fallthrough
	case LX_VAU_DATA:
		au_type = VES_AU_DATA;
		break;
	case LX_VAU_SEQH:
		au_type = VES_AU_HEADER;
		break;
	case LX_VAU_SEQE:
		au_type = VES_AU_EOS;
		break;
	}

	buf.addr = au_addr;
	buf.length = buffer->au_size;

	ret = ves_update_pic(vdec->ves, au_type, &buf, NULL, buffer->frame_count,
						 buffer->timestamp, true, true, NULL);

	if (ret == FALSE) {
		logm_warning(vdec, "Oops\n");
		ret = -EBUSY;
	} else
		ret = 0;

done:
	return (ret);
}

static int update_buffer_nal_list(vdec_t *vdec,
								  LX_VDEC_IO_UPDATE_BUFFER_NAL_LIST_T *buffer)
{
	int ret = 0, i = 0;
	wait_queue_head_t *wq;
	unsigned int au_addr = buffer->au_addr, offset = 0;
	VES_AU_TYPE au_type;
	cpb_mem_buf_t buf;
	int is_wrapped = 0;

	if (!vdec->control) {
		logm_warning(vdec, "vdec:%p, no control\n", vdec);
		return -EFAULT;
	}

	if (!vdec->ves) {
		logm_warning(vdec, "vdec:%p, no ves\n", vdec);
		return -EFAULT;
	}

	if (buffer->au_size == 0) {
		logm_warning(vdec, "vdec:%p, no data\n", vdec);
		return -EFAULT;
	}

	/* flush check */
	if (vdec->flushed)
		vdec->flushed = 0;

	wq = ves_auib_get_wait_queue_head(vdec->ves);
	ret = wait_event_interruptible(*wq, !!check_buffer(vdec, buffer->au_size));
	if (ret < 0)
		return ret;

	ret = check_buffer(vdec, buffer->au_size);
	if (ret < 0) {
		logm_warning(vdec, "not enough cpb\n");
		return ret;
	}

	/* check this buffer should be flushed */
	if (vdec->flushed) {
		logm_debug(vdec, "vdec:%p, flush this buffer\n", vdec);
		vdec->flushed = 0;
		return 0;
	}

	logm_debug(vdec,
			   "vdec:%p, qlen:%d(%d), %lld(%08llx), "
			   "framecount %d, data(%d):%x\n",
			   vdec, ves_auib_num_active_frame(vdec->ves),
			   ves_auib_num_active(vdec->ves), buffer->timestamp,
			   buffer->timestamp, buffer->frame_count, buffer->au_size,
			   au_addr);

	if (!vdec->ves)
		goto done;

	if (vdec->src != LX_VDEC_SRC_BUFFTVP &&
		!access_ok(VERIFY_READ, au_addr, buffer->au_size)) {
		logm_warning(vdec, "Oops\n");
		ret = -EFAULT;
		goto done;
	} else {
		if (au_addr < vdec->cpb_addr ||
			au_addr > vdec->cpb_addr + vdec->cpb_size) {
			logm_error(
					vdec,
					"vdec:%p, you give bad address(0x%x) au to vdec(cpb 0x%x to 0x%x). it is NOT vdec issue.\n",
					vdec, au_addr, vdec->cpb_addr,
					vdec->cpb_addr + vdec->cpb_size);
			ret = -EFAULT;
			goto done;
		}
	}

	switch (buffer->au_type) {
	default:
		logm_warning(vdec, "vdec:%p, wrong au type %d\n", vdec,
					 buffer->au_type);

		// fallthrough
	case LX_VAU_DATA:
		au_type = VES_AU_DATA;
		break;
	case LX_VAU_SEQH:
		au_type = VES_AU_HEADER;
		break;
	case LX_VAU_SEQE:
		au_type = VES_AU_EOS;
		break;
	}

	logm_debug(vdec, "vdec:%p, nal_count %d\n", vdec, buffer->nal_count);
	buf.addr = au_addr;
	for (i = 0; i < buffer->nal_count; i++) {
		buf.addr += offset;
		buf.length = buffer->nal_size[i];

		offset = buf.length;

		if (buf.addr + offset > vdec->cpb_addr + vdec->cpb_size) {
			is_wrapped = 1;
			logm_debug(vdec, "vdec:%p, wrap around\n", vdec);
		}

		logm_debug(vdec, "vdec:%p, 0x%08X, %d\n", vdec, buf.addr, buf.length);

		if (buffer->meta_nal_bit & (1 << i)) {
			au_type = VES_AU_META;
		}

		ret = ves_update_pic(vdec->ves, au_type, &buf, NULL,
							 buffer->frame_count, buffer->timestamp,
							 (i == buffer->nal_count - 1) ? true : false,
							 false, NULL);

		if (ret == FALSE) {
			logm_warning(vdec, "Oops\n");
			ret = -EBUSY;
		} else
			ret = 0;

		if (is_wrapped) {
			buf.addr = buf.addr + offset - vdec->cpb_size;
			offset = 0;
			is_wrapped = 0;
		}
	}

done:
	return (ret);
}

static int get_es_buffer(vdec_t *vdec, LX_VDEC_ES_DATA_T *es_data)
{
	int ret;
	wait_queue_head_t *wq;
	cpb_mem_buf_t buf1, buf2;

	if (!vdec->control || !vdec->ves) {
		logm_warning(vdec, "vdec:%p, no control or ves\n", vdec);
		return -EFAULT;
	}

	if (es_data->size == 0) {
		logm_warning(vdec, "vdec:%p, no data\n", vdec);
		return -EFAULT;
	}

	/* flush check */
	if (vdec->flushed)
		vdec->flushed = 0;

	wq = ves_auib_get_wait_queue_head(vdec->ves);
	ret = wait_event_interruptible(*wq, !!check_buffer(vdec, es_data->size));
	if (ret < 0)
		return ret;

	ret = check_buffer(vdec, es_data->size);
	if (ret < 0) {
		logm_warning(vdec, "not enough cpb\n");
		return ret;
	}

	/* check this buffer should be flushed */
	if (vdec->flushed) {
		logm_debug(vdec, "vdec:%p, flush this buffer\n", vdec);
		vdec->flushed = 0;
		return -EIO;
	}

	memset(&buf1, 0, sizeof(buf1));
	memset(&buf2, 0, sizeof(buf2));
	ret = ves_alloc_buffer(vdec->ves, es_data->size, &buf1, &buf2);
	if (ret < es_data->size) {
		logm_warning(vdec,
					 "vdec:%p, buffer alloc failed. "
					 "ret:%d, size:%d\n",
					 vdec, ret, es_data->size);

		return -EIO;
	}

	es_data->buf1_offset = buf1.addr - vdec->cpb_addr;
	es_data->buf1_size = buf1.length;
	if (buf2.length > 0) {
		es_data->buf2_offset = buf2.addr - vdec->cpb_addr;
		;
		es_data->buf2_size = buf2.length;
	} else {
		es_data->buf2_offset = 0;
		es_data->buf2_size = 0;
	}

	logm_debug(vdec,
			   "vdec:%p, buffer allocated. "
			   "0x%06x(0x%06x), 0x%06x(0x%06x), %06x, qlen%d(%d)\n",
			   vdec, es_data->buf1_offset, es_data->buf1_size,
			   es_data->buf2_offset, es_data->buf2_size, ret,
			   ves_auib_num_active_frame(vdec->ves),
			   ves_auib_num_active(vdec->ves));

	return 0;
}

#ifdef CONFIG_MMU
static void cache_flush(vdec_t *vdec, const void *addr, unsigned int size,
						int dma_data_direction)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 4, 3)
	__dma_map_area(addr, size, dma_data_direction);
#else
	dmac_map_area(addr, size, dma_data_direction);
#endif
#ifndef __aarch64__
	outer_clean_range((phys_addr_t)addr, (phys_addr_t)addr + size);
#endif
}
#endif

static int put_es_buffer(vdec_t *vdec, LX_VDEC_ES_DATA_T *es_data)
{
	VES_AU_TYPE au_type;
	int ret;
	cpb_mem_buf_t buf1, buf2;

	if (!vdec->control || !vdec->ves) {
		logm_warning(vdec, "vdec:%p, no control or ves\n", vdec);
		return -EFAULT;
	}

	switch (es_data->au_type) {
	default:
		logm_warning(vdec, "vdec:%p, wrong au type %d\n", vdec,
					 es_data->au_type);

		// fallthrough
	case LX_VAU_DATA:
		au_type = VES_AU_DATA;
		break;
	case LX_VAU_SEQH:
		au_type = VES_AU_HEADER;
		break;
	case LX_VAU_SEQE:
		au_type = VES_AU_EOS;
		break;
	}

	memset(&buf1, 0, sizeof(buf1));
	memset(&buf2, 0, sizeof(buf2));
	buf1.addr = es_data->buf1_offset + vdec->cpb_addr;
	buf1.length = es_data->buf1_size;
	;
	if (es_data->buf2_size > 0) {
		buf2.addr = es_data->buf2_offset + vdec->cpb_addr;
		buf2.length = es_data->buf2_size;
		;
	}
	logm_debug(vdec,
			   "vdec:%p, write es buffer.  "
			   "0x%06x(0x%06x), 0x%06x(0x%06x) "
			   "framecount %d, ts %llu\n",
			   vdec, es_data->buf1_offset, es_data->buf1_size,
			   es_data->buf2_offset, es_data->buf2_size, es_data->frame_count,
			   es_data->timestamp);

#ifdef CONFIG_MMU
	if (vdec->cpb_vaddr) {
		logm_debug(vdec, "vdec:%p, cache to device. %lx, %x, %d\n", vdec,
				   vdec->cpb_vaddr, es_data->buf1_offset, es_data->buf1_size);
		cache_flush(vdec, (void *)(vdec->cpb_vaddr + es_data->buf1_offset),
					es_data->buf1_size, DMA_TO_DEVICE);
		if (es_data->buf2_size > 0) {
			logm_debug(vdec, "vdec:%p, cache to device. %lx, %x, %d\n", vdec,
					   vdec->cpb_vaddr, es_data->buf2_offset,
					   es_data->buf2_size);
			cache_flush(vdec, (void *)(vdec->cpb_vaddr + es_data->buf2_offset),
						es_data->buf2_size, DMA_TO_DEVICE);
		}
	}
#endif

	ret = ves_update_pic(vdec->ves, au_type, &buf1, &buf2, es_data->frame_count,
						 es_data->timestamp, true, true, NULL);
	if (ret == FALSE) {
		logm_warning(vdec, "Oops\n");
		ret = -EIO;
	}

	return 0;
}

// FIXME: need to optimization
static void save_dolby_meta(vdec_t *vdec,
							LX_VDEC_ES_DATA_NAL_LIST_T *es_data_nal_list)
{
	int i;
	cpb_mem_buf_t buf1, buf2;
	unsigned int offset = 0;

	buf1.addr = es_data_nal_list->buf1_offset + vdec->cpb_addr;
	buf1.length = es_data_nal_list->buf1_size;

	if (es_data_nal_list->buf2_size > 0) {
		buf2.addr = es_data_nal_list->buf2_offset + vdec->cpb_addr;
		buf2.length = es_data_nal_list->buf2_size;
	} else {
		buf2.addr = 0;
		buf2.length = 0;
	}

	if (es_data_nal_list->buf2_size == 0) {
		for (i = 0; i < es_data_nal_list->nal_count; i++) {
			buf1.addr += offset;
			buf1.length = es_data_nal_list->nal_size[i];
			offset = buf1.length;

			if (es_data_nal_list->meta_nal_bit & (1ULL << i)) {
				ves_save_dolby_meta(vdec->ves, &buf1, &buf2,
									es_data_nal_list->timestamp);
				break;
			}
		}
	} else {
		int is_wrapped = 0;
		unsigned int cur = 0;
		unsigned int buf_size = es_data_nal_list->buf1_size;

		/* AU wrap around case */
		for (i = 0; i < es_data_nal_list->nal_count; i++) {
			if (!is_wrapped) {
				buf1.addr += offset;
			} else {
				buf1.addr = buf2.addr + offset;
				is_wrapped = 0;
				buf2.length = 0;
			}

			if (cur + es_data_nal_list->nal_size[i] <= buf_size) {
				buf1.length = es_data_nal_list->nal_size[i];
				offset = buf1.length;
				cur += offset;
				buf2.addr = 0;
				buf2.length = 0;
			} else {
				/* NAL wrap around case */
				buf1.length = es_data_nal_list->buf1_size - cur;
				buf2.addr = es_data_nal_list->buf2_offset + vdec->cpb_addr;
				buf2.length = es_data_nal_list->nal_size[i] - buf1.length;
				offset = buf2.length;
				cur = offset;
				buf_size = es_data_nal_list->buf2_size;
				is_wrapped = 1;
			}

			if (es_data_nal_list->meta_nal_bit & (1ULL << i)) {
				ves_save_dolby_meta(vdec->ves, &buf1, &buf2,
									es_data_nal_list->timestamp);
				break;
			}
		}
	}

	return;
}

static int put_hevc_nal_list(vdec_t *vdec, VES_AU_TYPE au_type,
							 LX_VDEC_ES_DATA_NAL_LIST_T *es_data_nal_list)
{
	cpb_mem_buf_t buf1, buf2;

	buf1.addr = es_data_nal_list->buf1_offset + vdec->cpb_addr;
	buf1.length = es_data_nal_list->buf1_size;

	if (es_data_nal_list->buf2_size > 0) {
		buf2.addr = es_data_nal_list->buf2_offset + vdec->cpb_addr;
		buf2.length = es_data_nal_list->buf2_size;
	} else {
		buf2.addr = 0;
		buf2.length = 0;
	}

	if (es_data_nal_list->meta_nal_bit) {
		save_dolby_meta(vdec, es_data_nal_list);
	}

	return ves_update_pic(vdec->ves, au_type, &buf1, &buf2,
						  es_data_nal_list->frame_count,
						  es_data_nal_list->timestamp, true, false,
						  es_data_nal_list);
}

static int put_es_buffer_nal_list(vdec_t *vdec,
								  LX_VDEC_ES_DATA_NAL_LIST_T *es_data_nal_list)
{
	VES_AU_TYPE au_type;
	int ret = 0, i = 0;
	cpb_mem_buf_t buf1, buf2, meta_buf;
	unsigned int offset = 0;

	if (!vdec->control || !vdec->ves) {
		logm_warning(vdec, "vdec:%p, no control or ves\n", vdec);
		return -EFAULT;
	}

	switch (es_data_nal_list->au_type) {
	default:
		logm_warning(vdec, "vdec:%p, wrong au type %d\n", vdec,
					 es_data_nal_list->au_type);

		// fallthrough
	case LX_VAU_DATA:
		au_type = VES_AU_DATA;
		break;
	case LX_VAU_SEQH:
		au_type = VES_AU_HEADER;
		break;
	case LX_VAU_SEQE:
		au_type = VES_AU_EOS;
		break;
	}

	memset(&buf1, 0, sizeof(buf1));
	memset(&buf2, 0, sizeof(buf2));
	memset(&meta_buf, 0, sizeof(meta_buf));

	buf1.addr = es_data_nal_list->buf1_offset + vdec->cpb_addr;
	buf1.length = es_data_nal_list->buf1_size;

	if (es_data_nal_list->buf2_size > 0) {
		buf2.addr = es_data_nal_list->buf2_offset + vdec->cpb_addr;
		buf2.length = es_data_nal_list->buf2_size;
	}

	logm_debug(vdec,
			   "vdec:%p, write es buffer.  "
			   "0x%06x(0x%06x), 0x%06x(0x%06x) "
			   "framecount %d, ts %llu, meta %llx\n",
			   vdec, es_data_nal_list->buf1_offset, es_data_nal_list->buf1_size,
			   es_data_nal_list->buf2_offset, es_data_nal_list->buf2_size,
			   es_data_nal_list->frame_count, es_data_nal_list->timestamp,
			   es_data_nal_list->meta_nal_bit);

#ifdef CONFIG_MMU
	if (vdec->cpb_vaddr) {
		logm_debug(vdec, "vdec:%p, cache to device. %lx, %x, %d\n", vdec,
				   vdec->cpb_vaddr, es_data_nal_list->buf1_offset,
				   es_data_nal_list->buf1_size);
		cache_flush(vdec,
					(void *)(vdec->cpb_vaddr + es_data_nal_list->buf1_offset),
					es_data_nal_list->buf1_size, DMA_TO_DEVICE);
		if (es_data_nal_list->buf2_size > 0) {
			logm_debug(vdec, "vdec:%p, cache to device. %lx, %x, %d\n", vdec,
					   vdec->cpb_vaddr, es_data_nal_list->buf2_offset,
					   es_data_nal_list->buf2_size);
			cache_flush(
					vdec,
					(void *)(vdec->cpb_vaddr + es_data_nal_list->buf2_offset),
					es_data_nal_list->buf2_size, DMA_TO_DEVICE);
		}
	}
#endif

	/* split dolby meta from reformatter for O20 */
	if (vdec_chip() < VDEC_CHIP_E60 && vdec->codec == LX_VDEC_CODEC_H264_HP) {
		memset(&meta_buf, 0, sizeof(meta_buf));
		for (i = 0; i < es_data_nal_list->nal_count; i++) {
			if (es_data_nal_list->meta_nal_bit & (1 << i)) {
				meta_buf.addr = buf1.addr + offset;
				meta_buf.length = es_data_nal_list->nal_size[i];
				logm_debug(vdec, "meta addr 0x%x, meta size %d\n",
						   meta_buf.addr, meta_buf.length);
				break;
			}

			offset += es_data_nal_list->nal_size[i];
			buf1.length = offset;
			logm_debug(vdec, "addr 0x%x, nal size %d\n", buf1.addr,
					   es_data_nal_list->nal_size[i]);
		}

		ret = ves_update_pic(vdec->ves, au_type, &buf1, &buf2,
							 es_data_nal_list->frame_count,
							 es_data_nal_list->timestamp, true, false, NULL);

		if (ret == FALSE) {
			logm_warning(vdec, "Oops\n");
			ret = -EIO;
			return ret;
		}

		/* update pic for dolby meta au */
		if (meta_buf.addr && meta_buf.length) {
			au_type = VES_AU_META;
			ret = ves_update_pic(vdec->ves, au_type, &meta_buf, &buf2,
								 es_data_nal_list->frame_count,
								 es_data_nal_list->timestamp, true, false,
								 NULL);
			if (ret == FALSE) {
				logm_warning(vdec, "Oops\n");
				ret = -EIO;
			}
		}
		return ret;
	} else if (vdec->codec == LX_VDEC_CODEC_HEVC) {
		return put_hevc_nal_list(vdec, au_type, es_data_nal_list);
	}

	if (es_data_nal_list->buf2_size == 0) {
		for (i = 0; i < es_data_nal_list->nal_count; i++) {
			buf1.addr += offset;
			buf1.length = es_data_nal_list->nal_size[i];
			offset = buf1.length;
			logm_debug(vdec, "addr 0x%x, nal size %d\n", buf1.addr,
					   es_data_nal_list->nal_size[i]);

			if (es_data_nal_list->meta_nal_bit & (1 << i)) {
				au_type = VES_AU_META;
			}
			ret = ves_update_pic(
					vdec->ves, au_type, &buf1, &buf2,
					es_data_nal_list->frame_count, es_data_nal_list->timestamp,
					(i == es_data_nal_list->nal_count - 1) ? true : false,
					false, NULL);
			if (ret == FALSE) {
				logm_warning(vdec, "Oops\n");
				ret = -EIO;
			}
		}
	} else {
		int is_wrapped = 0;
		unsigned int cur = 0;
		unsigned int buf_size = es_data_nal_list->buf1_size;

		/* AU wrap around case */
		for (i = 0; i < es_data_nal_list->nal_count; i++) {
			if (!is_wrapped) {
				buf1.addr += offset;
			} else {
				buf1.addr = buf2.addr + offset;
				is_wrapped = 0;
				buf2.length = 0;
			}

			if (cur + es_data_nal_list->nal_size[i] <= buf_size) {
				buf1.length = es_data_nal_list->nal_size[i];
				offset = buf1.length;
				cur += offset;
				buf2.addr = 0;
				buf2.length = 0;
			} else {
				/* NAL wrap around case */
				buf1.length = es_data_nal_list->buf1_size - cur;
				buf2.addr = es_data_nal_list->buf2_offset + vdec->cpb_addr;
				buf2.length = es_data_nal_list->nal_size[i] - buf1.length;
				offset = buf2.length;
				cur = offset;
				buf_size = es_data_nal_list->buf2_size;
				is_wrapped = 1;
				logm_debug(vdec, "NAL wrap around\n");
			}

			logm_debug(vdec, "addr 0x%x (%d), 0x%x (%d), nal size %d\n",
					   buf1.addr, buf1.length, buf2.addr, buf2.length,
					   es_data_nal_list->nal_size[i]);

			if (es_data_nal_list->meta_nal_bit & (1 << i)) {
				au_type = VES_AU_META;
			}

			ret = ves_update_pic(
					vdec->ves, au_type, &buf1, &buf2,
					es_data_nal_list->frame_count, es_data_nal_list->timestamp,
					(i == es_data_nal_list->nal_count - 1) ? true : false,
					false, NULL);
			if (ret == FALSE) {
				logm_warning(vdec, "Oops\n");
				ret = -EIO;
			}
		}
	}

	return ret;
}

static int do_eos(vdec_t *vdec)
{
	unsigned long flags;
	int ret;

	logm_info(vdec, "vdec:%p, do eos.\n", vdec);

	if (!vdec->ves) {
		logm_warning(vdec, "vdec:%p, no ves\n", vdec);
		return -EINVAL;
	}

	spin_lock_irqsave(&vdec->flags_lock, flags);
	vdec->flags |= FLAGS_INTER_WAIT_EOS;
	spin_unlock_irqrestore(&vdec->flags_lock, flags);

	ret = ves_update_pic(vdec->ves, VES_AU_EOS, NULL, NULL, 0,
						 VDEC_UNKNOWN_TIMESTAMP, false, false, NULL);

	return ret;
}

static int set_framebuffer(vdec_t *vdec, LX_VDEC_FB_T *fb)
{
	struct dpb *dpb;
	unsigned long flag;

	if (!(vdec->flags & lx_vdec_flags_user_dpb)) {
		logm_warning(vdec, "vdec:%p, we dont need dpb\n", vdec);
		return -EINVAL;
	}
#if 0
	if (vdec->flags & lx_vdec_flags_copy_dpb) {
		logm_debug(vdec, "vdec:%p, add dpb to copy list\n", vdec);
		/* TODO: not implemented yet */

		return 0;
	}

	if (!vdec->wait_dpb) {
		logm_warning(vdec, "vdec:%p, not waiting state.\n", vdec);

		return -EINVAL;
	}
#endif

	if (!fb->y) {
		logm_debug(vdec, "vdec:%p, set dpbs\n", vdec);
		set_dpb(vdec);

		return 0;
	}
#if 0
	if (vdec->wait_dpb->width != fb->width ||
	    vdec->wait_dpb->height != fb->height) {
		logm_warning(vdec, "vdec:%p, wrong size\n", vdec);
		return -EINVAL;
	}
#endif

	logm_debug(vdec, "vdec:%p, add dpb y:%x \n", vdec, fb->y);

	dpb = kzalloc(sizeof(*dpb), GFP_ATOMIC);
	if (!dpb) {
		logm_warning(vdec, "vdec:%p, no mem\n", vdec);
		return -ENOMEM;
	}

	dpb->fb = *fb;

	logm_debug(vdec, "vdec:%p, set %x, %dx%d(%d)\n", vdec, dpb->fb.y,
			   dpb->fb.width, dpb->fb.height, dpb->fb.stride);
	spin_lock_irqsave(&vdec->dpb_lock, flag);
	dpb->next = vdec->dpb;
	vdec->dpb = dpb;
	spin_unlock_irqrestore(&vdec->dpb_lock, flag);

	return 0;
}

static int set_speed(vdec_t *vdec, unsigned long speed)
{
	unsigned long flag;

	spin_lock_irqsave(&vdec->speed_change, flag);
	vdec->speed = speed;

	if ((vdec->flags & lx_vdec_flags_adec_master) && !vdec->adec_base_stc &&
		!vdec->adec_base_pts)
		logm_info(vdec, "vdec:%p, adec master mode. no speed setting\n", vdec);
	else {
		if (vdec->sync >= 0)
			VDISP_SetSpeed(vdec->sync, speed, FALSE);

		if (speed == 0) {
			if (vdec->clock_source < 0 && vdec->port_adec >= 0) {
				unsigned int na = -1;

				logm_info(vdec,
						  "vdec:%p, "
						  "reset basetime, adec%d\n",
						  vdec, vdec->port_adec);

				AV_Set_AVLipSyncBase(vdec->port, vdec->port_adec, &na, &na);
			}

			/* cut gstc again */
			vdec->gstc_have_cut = 0;
		}
	}
	spin_unlock_irqrestore(&vdec->speed_change, flag);

	logm_info(vdec, "vdec:%p, sync %d, speed %x(%d)\n", vdec, vdec->sync,
			  (int)speed, (int)speed * 1000 / 0x10000);

	return 0;
}

static int set_flags(vdec_t *vdec, unsigned int flags)
{
	unsigned long f;

	logm_info(vdec, "vdec:%p, set flags %08x on %08x\n", vdec, flags,
			  vdec->flags);

	spin_lock_irqsave(&vdec->flags_lock, f);
	flags &= ~FLAGS_INTER_MASK;
	vdec->flags = (vdec->flags & FLAGS_INTER_MASK) | flags;
	spin_unlock_irqrestore(&vdec->flags_lock, f);

	return 0;
}

static int add_flags(vdec_t *vdec, unsigned int flags)
{
	unsigned long f;
	unsigned int mods;

	logm_info(vdec, "vdec:%p, add flags %s\n", vdec,
			  vdec_flag_name(flags, vdec_flags));

	spin_lock_irqsave(&vdec->flags_lock, f);
	mods = vdec->flags;
	vdec->flags |= flags;
	mods = vdec->flags & ~mods;
	spin_unlock_irqrestore(&vdec->flags_lock, f);

	logm_info(vdec, "vdec:%p, result flags %s, mods %x\n", vdec,
			  vdec_flag_name(vdec->flags, vdec_flags), mods);
	if (!mods)
		return 0;

	logm_info(vdec, "vdec:%p, add flag %s\n", vdec,
			  vdec_flag_name(mods, vdec_flags));

	if (mods & lx_vdec_flags_low_latency && vdec->control) {
		logm_info(vdec, "vdec:%p, low latency\n", vdec);
		vdec->control->oi.config |= CONTROL_NO_DELAY;
	}

	if (mods & lx_vdec_flags_hfr) {
		logm_info(vdec, "vdec:%p, hfr seamless\n", vdec);
		vdec->hfr_seamless = 1;
	}

	return 0;
}

static int del_flags(vdec_t *vdec, unsigned int flags)
{
	unsigned long f;
	unsigned int mods;

	logm_info(vdec, "vdec:%p, del flags %s\n", vdec,
			  vdec_flag_name(flags, vdec_flags));

	spin_lock_irqsave(&vdec->flags_lock, f);
	mods = vdec->flags;
	vdec->flags &= ~flags;
	mods = mods & ~vdec->flags;
	spin_unlock_irqrestore(&vdec->flags_lock, f);

	logm_info(vdec, "vdec:%p, result flags %s, mods %x\n", vdec,
			  vdec_flag_name(vdec->flags, vdec_flags), mods);

	if (!mods)
		return 0;

	logm_info(vdec, "vdec:%p, del flag %s\n", vdec,
			  vdec_flag_name(mods, vdec_flags));

	if (mods & lx_vdec_flags_low_latency && vdec->control) {
		logm_info(vdec, "vdec:%p, low latency\n", vdec);
		vdec->control->oi.config &= ~(CONTROL_NO_DELAY);
	}

	if (mods & lx_vdec_flags_hfr) {
		logm_info(vdec, "vdec:%p, hfr seamless\n", vdec);
		vdec->hfr_seamless = 0;
	}

	return 0;
}

static int add_flag_str(vdec_t *vdec, LX_VDEC_STR32_T *str32)
{
	int a;

	str32->str[sizeof(str32->str) - 1] = 0;
	for (a = 0; vdec_flags[a].n; a++)
		if (!strcmp(vdec_flags[a].n, str32->str))
			break;
	if (!vdec_flags[a].n) {
		logm_warning(vdec, "vdec:%p, unknown flag name. %s\n", vdec,
					 str32->str);
		return -EINVAL;
	}

	return add_flags(vdec, vdec_flags[a].f);
}

static int del_flag_str(vdec_t *vdec, LX_VDEC_STR32_T *str32)
{
	int a;

	str32->str[sizeof(str32->str) - 1] = 0;
	for (a = 0; vdec_flags[a].n; a++)
		if (!strcmp(vdec_flags[a].n, str32->str))
			break;
	if (!vdec_flags[a].n) {
		logm_warning(vdec, "vdec:%p, unknown flag name. %s\n", vdec,
					 str32->str);
		return -EINVAL;
	}

	return del_flags(vdec, vdec_flags[a].f);
}

static int get_noti_info(vdec_t *vdec, LX_VDEC_BUFFER_INFO_T *info, int wait)
{
	logm_debug(vdec, "vdec:%p, get noti. %d, %d, %swait.\n", vdec,
			   vdec->noti.head, vdec->noti.tail, wait ? "" : "no ");

	if (unlikely(vdec->noti.data == NULL) && noti_alloc(&vdec->noti) < 0)
		return -ENOMEM;

	if (wait) {
		int ret;

#if 0
		ret = wait_event_interruptible(vdec->noti.wq,
					       vdec->noti.head !=
					       vdec->noti.tail);
#else
		ret = wait_event_interruptible_timeout(
				vdec->noti.wq, vdec->noti.head != vdec->noti.tail, HZ / 1);
		if (ret == 0) {
			logm_trace(vdec, "vdec:%p, timeout\n", vdec);
#if 0
			return -ETIME;
#else
			info->addr = info->size = 0;
			info->read_offset = info->write_offset = -1;
			return 0;
#endif
		}
#endif
		if (ret < 0) {
			logm_debug(vdec, "vdec:%p, signaled\n", vdec);
			return ret;
		}
	}
#ifdef __XTENSA__
	info->addr = (int)(vdec->noti.data);
#else
	info->addr = 0;
#endif
	info->size = vdec->noti.size;
	info->read_offset = vdec->noti.tail;
	info->write_offset = vdec->noti.head;

	logm_debug(vdec, "vdec:%p, noti size %d(%d,%d)\n", vdec, info->size,
			   info->read_offset, info->write_offset);

	return 0;
}

static int update_clock_source(vdec_t *vdec)
{
	VDISP_CLK_SRC src;

	if (vdec->sync < 0)
		return 0;

	if (vdec->clock_source < 0)
		src = VDISP_CLK_GSTC;
	else if (vdec->clock_source == INT_MAX) {
		if (LX_VDEC_SRC_SDEC0 <= vdec->src && vdec->src <= LX_VDEC_SRC_SDEC2)
			src = VDISP_CLK_PDEC0 + vdec->src;
		else
			src = VDISP_CLK_GSTC; // ??
	} else
		src = VDISP_CLK_PDEC0 + vdec->clock_source;

	logm_info(vdec, "vdec:%p, sync%d, change clock source. 0x%x\n", vdec,
			  vdec->sync, src);
	VDISP_SetClkSrc(vdec->sync, src);

	return 0;
}

static int cpb_lock(vdec_t *vdec, LX_VDEC_BUFFER_OFFSET_T *offset)
{
#ifdef CONFIG_MMU
	if (!vdec->cpb_vaddr) {
		logm_warning(vdec, "vdec:%p, no cpb vaddr.\n", vdec);
		return -EINVAL;
	}
	if (vdec->cpb_size < offset->offset1 + offset->size1) {
		logm_warning(vdec, "vdec:%p, out of CPB. %d, %d\n", vdec,
					 offset->offset1, offset->size1);
		return -EINVAL;
	}
	if (offset->size2 > 0) {
		if (offset->offset2) {
			logm_warning(vdec, "vdec:%p, wrong offset2. %d\n", vdec,
						 offset->offset2);
			return -EINVAL;
		}
		if (vdec->cpb_size < offset->size2) {
			logm_warning(vdec, "vdec:%p, out of CPB. %d\n", vdec,
						 offset->size2);
			return -EINVAL;
		}
	}

	if (offset->size1) {
		void *start;
		unsigned int size;

		logm_debug(vdec, "vdec:%p, cpb cache inv. %d(%d)\n", vdec,
				   offset->offset1, offset->size1);

		start = (void *)(vdec->cpb_vaddr + offset->offset1);
		size = offset->size1;
		{
			phys_addr_t pstart, pend;

			pstart = vdec->cpb_addr + offset->offset1;
			pend = pstart += offset->size1;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 4, 3)
#ifndef __aarch64__
			__dma_map_area(start, size, DMA_FROM_DEVICE);
#else
			dma_map_single(NULL, start, size, DMA_FROM_DEVICE);
#endif
#else
			dmac_map_area(start, size, DMA_FROM_DEVICE);
#endif
#ifndef __aarch64__
			outer_inv_range(pstart, pend);
#endif
		}
	}

	if (offset->size2) {
		void *start;
		unsigned int size;

		logm_debug(vdec, "vdec:%p, cpb cache inv. %d(%d)\n", vdec,
				   offset->offset2, offset->size2);

		start = (void *)(vdec->cpb_vaddr + offset->offset2);
		size = offset->size2;
		{
			phys_addr_t pstart, pend;

			pstart = vdec->cpb_addr + offset->offset2;
			pend = pstart += offset->size2;
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 4, 3)
#ifndef __aarch64__
			__dma_map_area(start, size, DMA_FROM_DEVICE);
#else
			dma_map_single(NULL, start, size, DMA_FROM_DEVICE);
#endif
#else
			dmac_map_area(start, size, DMA_FROM_DEVICE);
#endif
#ifndef __aarch64__
			outer_inv_range(pstart, pend);
#endif
		}
	}

	return 0;
#else
	logm_warning(vdec, "vdec:%p, no mmu..\n", vdec);
	return -EINVAL;
#endif
}

static int vdec_users;

/*
 * open handler for vdec device
 */
vdec_t *vdec_open(struct file *filp)
{
	unsigned long flag;
	vdec_t *vdec;

	vdec = kcalloc(1, sizeof(*vdec), GFP_KERNEL);
	if (vdec == NULL) {
		logm_error(vdec, "kcmalloc failed\n");
		return NULL;
	}

	vdec_users++;
	logm_info(vdec, "vdec:%p, opening.. user %d\n", vdec, vdec_users);

	vdec->file = filp;

	/* default values */
	noti_init(&vdec->noti, (64 * 1024 + PAGE_SIZE - 1) & PAGE_MASK);
	vdec->codec = LX_VDEC_CODEC_INVALID;
	vdec->src = LX_VDEC_SRC_BUFF;
	vdec->dest = LX_VDEC_DST_BUFF;
	vdec->vdo_port.wid = -1;
	vdec->vdo_port.connect = 0;
	vdec->clock_source = -1;
	vdec->output_memory_format = LX_VDEC_MEMORY_FORMAT_TILED;
	vdec->id = (unsigned long)-1;
	vdec->port_adec = -1;
	vdec->port = -1;
	vdec->sync = -1;

	/* codec part */
	vdec->clear_q = DISP_CLEAR_Q_Open(32);
	vdec->opmode = LX_VDEC_OPMOD_NORMAL;

	vdec->display_q_maxsize = 0x20;

	/* decoding q */
	vdec->decoding_queue_size = INT_MAX;
	vdec->decoding_queue_slots = INT_MAX;

	/* decoded q */
	vdec->decoded_q.push = decoded_queue_push;
	vdec->decoded_q.max_size = decoded_queue_max_size;
	vdec->decoded_q.size = decoded_queue_size;

	init_waitqueue_head(&vdec->codec_state_changed);

	vdec->output_memory_format = LX_VDEC_MEMORY_FORMAT_TILED;
	vdec->scan_mode = LX_VDEC_PIC_SCAN_ALL;
	vdec->frame_requested = -1;

	/* display part */
	vdec->framerate_num_container = 0;
	vdec->framerate_den_container = 1;
	vdec->match_mode = PTS_MATCH_ENABLE;
	vdec->match_range = vdec_default_match_range;
	vdec->last_display_pts = VDEC_UNKNOWN_PTS;
	vdec->last_displayed_pts = VDEC_UNKNOWN_PTS;

	vdec->max_temporal_id = vdec_default_max_temporal_id;
	vdec->hfr_mode = vdec_default_hfr_mode;

	vdec->st2094_10_data = kcalloc(MAX_ST2094_10_DATA_SIZE, 1, GFP_ATOMIC);
	if (vdec->st2094_10_data == NULL) {
		logm_error(vdec, "vdec:%p, no memory\n", vdec);
	}

	INIT_WORK(&vdec->unref_frame_work, unref_frame_ws);
#if defined(__XTENSA__)
	INIT_WORK(&vdec->ipc_vdec_update_poll_work, ipc_vdec_update_poll_ws);
#endif

	spin_lock_init(&vdec->decoded_buffers_lock);
	mutex_init(&vdec->submodule_lock);
	spin_lock_init(&vdec->submodule_spin_lock);
	spin_lock_init(&vdec->submodule_control_spin_lock);
	spin_lock_init(&vdec->dpb_lock);
	spin_lock_init(&vdec->flags_lock);

	/* dpbdump q */
	spin_lock_init(&vdec->dpbdump_lock);

	INIT_LIST_HEAD(&vdec->extra_buffer_list);
	spin_lock_init(&vdec->extra_buffer_list_lock);

	/* initialize proc directory */
	proc_make_instance(vdec);

	/* add to device list */
	spin_lock_irqsave(&device_list_lock, flag);
	vdec->next = device_list;
	device_list = vdec;
	spin_unlock_irqrestore(&device_list_lock, flag);

	logm_trace(vdec, "vdec:%p, opened\n", vdec);

	return vdec;
}

EXPORT_SYMBOL(vdec_open);

/*
 * release handler for vdec device
 */
int vdec_close(vdec_t *vdec)
{
	vdec_t *now;
	unsigned long flag;

	logm_trace(vdec, "vdec:%p, closing...\n", vdec);
	/* del from device list */
	spin_lock_irqsave(&device_list_lock, flag);
	if (device_list == vdec)
		device_list = vdec->next;
	else {
		now = device_list;
		while (now->next != NULL && now->next != vdec)
			now = now->next;
		if (now->next == vdec)
			now->next = vdec->next;
		else
			logm_error(vdec, "vdec:%p, BUG???\n", vdec);
	}
	spin_unlock_irqrestore(&device_list_lock, flag);

	vdec_users--;
	logm_info(vdec, "vdec:%p, users %d\n", vdec, vdec_users);

	/* remove proc entry */
	proc_rm_instance(vdec);

	kfree(vdec->st2094_10_data);

	/* destroy submodules */
	destroy_submodules(vdec);

	/* make sure the workqueue empty */
	flush_workqueue(vdec_wq);

	noti_free(&vdec->noti);
	DISP_CLEAR_Q_Close(vdec->clear_q);

	logm_info(vdec, "vdec:%p, closed.\n", vdec);
	kfree(vdec);

	return 0;
}

EXPORT_SYMBOL(vdec_close);

static int do_ioctl(vdec_t *vdec, unsigned int cmd, union ioctl_args *a,
					unsigned long arg)
{
	int ret = 0;

	switch (cmd) {
	case LX_VDEC_INIT:
		if (vdec->control) {
			logm_warning(vdec, "vdec:%p, already initialized\n", vdec);
			break;
		}

		if (unlikely(vdec->noti.data == NULL))
			noti_alloc(&vdec->noti);

		ret = init_submodules(vdec);

		if (ret < 0) {
			decoded_buffer_t buf;

			logm_warning(vdec,
						 "vdec:%p, "
						 "cannot initialize submodules\n",
						 vdec);

			/* make error noti */
			memset(&buf, 0, sizeof(buf));
			buf.report = DECODED_REPORT_RESOURCE_BUSY;
			noti_buf(&vdec->noti, LX_VDEC_READ_MAGIC("DECO"), &buf);
			return ret;
		}
		ves_start(vdec->ves);
		if ((vdec->hfr_mode == LX_VDEC_HFR_MODE_2PID || vdec_force_hfr_2pid) &&
			vdec->ves2) {
			ves_start(vdec->ves2);

#if defined(__XTENSA__)
			{
				/* send ipc to receive dummy vps from te */
				if (vdec_chip() < VDEC_CHIP_O20) {
					extern int ipc_vdec_kick_te(unsigned int pdec);
					ipc_vdec_kick_te(vdec->src2);
				}
			}
#endif
		}
		if (vdec->control)
			start_control(vdec->control);
		break;

	case LX_VDEC_DESTROY:
		destroy_submodules(vdec);
		break;

	case LX_VDEC_IO_FLUSH:
		ret = _flush(vdec);
		break;

	case LX_VDEC_IO_GET_BUFFER_STATUS:
		ret = get_buffer_status(vdec, &a->buffer_status);
		break;

	case LX_VDEC_IO_UPDATE_BUFFER:
		ret = update_buffer(vdec, &a->update_buffer);
		break;

	case LX_VDEC_IO_UPDATE_BUFFER_NAL_LIST:
		ret = update_buffer_nal_list(vdec, &a->update_buffer_nal_list);
		break;

	case LX_VDEC_GET_ES_BUFFER:
		ret = get_es_buffer(vdec, &a->es_data);
		break;

	case LX_VDEC_PUT_ES_BUFFER:
		ret = put_es_buffer(vdec, &a->es_data);
		break;

	case LX_VDEC_PUT_ES_BUFFER_NAL_LIST:
		ret = put_es_buffer_nal_list(vdec, &a->es_data_nal_list);
		break;

	case LX_VDEC_EOS:
		ret = do_eos(vdec);
		break;

	case LX_VDEC_UNREF_DECODEBUFFER:
		ret = unref_frame_and_kick_decoder_locked(vdec, a->unref_decodebuffer);
		break;

	case LX_VDEC_SET_DECODING_QUEUE_SIZE:
		vdec->decoding_queue_slots = a->queue_size;
		logm_info(vdec, "vdec:%p, set decoding_queue_slots %d\n", vdec,
				  a->queue_size);
		break;

	case LX_VDEC_SET_OUTPUT_MEMORY_FORMAT:
		if (vdec->control) {
			logm_warning(vdec,
						 "vdec:%p, setting memory format after control open\n",
						 vdec);
			ret = -EBUSY;
			break;
		}

		vdec->output_memory_format = a->memory_format;
		logm_info(vdec, "vdec:%p, output_memory_format %d\n", vdec,
				  vdec->output_memory_format);
		break;

	case LX_VDEC_SET_SCAN_PICTURE:
		ret = set_scan_picture(vdec, arg);
		break;

	case LX_VDEC_GET_DECODED_QUEUE_SIZE: {
		int head, tail;

		head = vdec->noti.head;
		tail = vdec->noti.tail;

		if (head >= tail)
			a->queue_size = head - tail;
		else
			a->queue_size = vdec->noti.size - tail + head;

		logm_trace(vdec, "vdec:%p, decoded queue size %d\n", vdec,
				   a->queue_size);
	} break;

	case LX_VDEC_SET_CODEC:
		vdec->codec = arg;
		logm_info(vdec, "vdec:%p, set codec %d\n", vdec, vdec->codec);
		break;

	case LX_VDEC_SET_FRAMERATE_CONTAINER:
		vdec->framerate_num_container = a->framerate.num;
		vdec->framerate_den_container = a->framerate.den;
		logm_info(vdec, "vdec:%p, set container framerate %d/%d \n", vdec,
				  vdec->framerate_num_container, vdec->framerate_den_container);
		break;

	case LX_VDEC_SET_FRAMESIZE_CONTAINER:
		vdec->width_container = (a->framesize >> 16) & 0xffff;
		vdec->height_container = a->framesize & 0xffff;
		if (vdec_chip() >= VDEC_CHIP_E60 && vdec->width_container > 4096)
			vdec->flags |= lx_vdec_flags_8k;
		// exeed framesize 1920x1440 for 4K
		else if ((vdec->width_container >> 4) * (vdec->height_container >> 4) >
				 10800)
			vdec->flags |= lx_vdec_flags_uhd_cont;

		logm_info(vdec, "vdec:%p, set container framesize %dx%d \n", vdec,
				  vdec->width_container, vdec->height_container);
		break;

	case LX_VDEC_SET_DISPLAY_OFFSET:
		vdec->display_offset = arg;
		logm_info(vdec, "vdec;%p, set display offset %dms\n", vdec,
				  vdec->display_offset);
		if (vdec->sync >= 0) {
			logm_debug(vdec, "vdec;%p, set to VDISP\n", vdec);
			VDISP_SetDisplayOffset(vdec->sync, vdec->display_offset);
		}
		break;

	case LX_VDEC_SET_INPUT_DEVICE:
		vdec->src = arg;
		break;

	case LX_VDEC_SET_OUTPUT_DEVICE: {
		LX_VDEC_DST_T dest = arg;

		if (dest == LX_VDEC_DST_BUFF ||
			(LX_VDEC_DST_DE0 <= dest && dest <= LX_VDEC_DST_DE_MAX)) {
			logm_info(vdec, "vdec:%p, set output %d\n", vdec, dest);
			vdec->dest = dest;
		} else {
			logm_error(vdec, "vdec:%p, wrong de id %d\n", vdec, dest);
			ret = -EINVAL;
		}
		break;
	}

	case LX_VDEC_SET_VDO_PORT:
		vdec->vdo_port.wid = a->output_port.wid;
		vdec->vdo_port.connect = a->output_port.connect;
		logm_info(vdec, "vdec:%p, set vdo port %d connect %d\n", vdec,
				  vdec->vdo_port.wid, vdec->vdo_port.connect);
		break;

	case LX_VDEC_SET_BASETIME:
		ret = set_basetime(vdec, a->basetime.base_stc, a->basetime.base_pts);
		break;

	case LX_VDEC_GET_GLOBAL_STC:
		a->stc.stc = TOP_HAL_GetGSTCC();
		a->stc.mask = 0xffffffff;
		logm_debug(vdec, "vdec:%p, stc %08x\n", vdec, a->stc.stc);
		break;

	case LX_VDEC_GET_STC:
		ret = get_stc(vdec, &a->stc);
		break;

	case LX_VDEC_SET_SPEED:
		ret = set_speed(vdec, arg);
		break;

	case LX_VDEC_SET_STEP:
		if (vdec->sync < 0) {
			logm_warning(vdec, "vdec:%p, we dont have output\n", vdec);
			break;
		}

		VDISP_Step(vdec->sync);

		audioinf_playto(vdec->port_adec, vdec->last_displayed_pts);
		break;

	case LX_VDEC_SET_ID:
		if (vdec->src > LX_VDEC_SRC_SDEC2) {
			logm_info(vdec, "vdec:%p, ignore id for non DTV, %ld\n", vdec, arg);
			arg = -1;
		}
		vdec->id = arg;
		logm_debug(vdec, "vdec:%p, id %ld\n", vdec, vdec->id);
		break;

	case LX_VDEC_STEAL_USERDATA:
		vdec->userdata_thief = !!arg;
		logm_debug(vdec, "vdec:%p, userdata thief %d\n", vdec,
				   vdec->userdata_thief);
		break;

	case LX_VDEC_SET_CPB:
		if (vdec->cpb_addr) {
			logm_warning(vdec, "vdec:%p, we have cpb already.\n", vdec);
			ret = -EBUSY;
			break;
		}
		logm_info(vdec, "vdec:%p, set cpb %08x, %d\n", vdec, a->buffer.addr,
				  a->buffer.size);
		vdec->cpb_addr = a->buffer.addr;
		vdec->cpb_size = a->buffer.size;
		break;

	case LX_VDEC_GET_NOTI_INFO:
		ret = get_noti_info(vdec, &a->buffer_info, 0);
		break;

	case LX_VDEC_GET_NOTI_INFO_WAIT:
		ret = get_noti_info(vdec, &a->buffer_info, 1);
		break;

	case LX_VDEC_SET_NOTI_TAIL:
		if ((int)arg >= vdec->noti.size) {
			logm_warning(vdec, "vdec:%p, big tail. %d\n", vdec, (int)arg);
			ret = -EINVAL;
		}

		vdec->noti.tail = (int)arg;
		break;

	case LX_VDEC_GET_CPB_INFO:
		a->buffer_info.addr = vdec->cpb_addr;
		a->buffer_info.size = vdec->cpb_size;
		if (vdec->ves) {
			a->buffer_info.read_offset =
					ves_cpb_get_rptr(vdec->ves) - vdec->cpb_addr;
			a->buffer_info.write_offset =
					ves_cpb_get_wptr(vdec->ves) - vdec->cpb_addr;
		} else {
			a->buffer_info.read_offset = 0;
			a->buffer_info.write_offset = 0;
		}

		logm_debug(vdec, "vdec:%p, cpb info %08x(%x), %d, %d\n", vdec,
				   a->buffer_info.addr, a->buffer_info.size,
				   a->buffer_info.read_offset, a->buffer_info.write_offset);
		break;

	case LX_VDEC_SET_REQUEST_PICTURES:
		vdec->frame_requested = arg;
		logm_debug(vdec, "vdec:%p, requested frame %d\n", vdec,
				   vdec->frame_requested);
		break;

	case LX_VDEC_RESET:
		_reset(vdec);
		logm_debug(vdec, "vdec:%p, do reset\n", vdec);
		break;

	case LX_VDEC_USE_GSTC: // deprecated
		logm_info(vdec, "vdec:%p, clock source %d\n", vdec, (int)arg);
		if (!arg)
			vdec->clock_source = INT_MAX;
		else
			vdec->clock_source = -1;

		update_clock_source(vdec);
		break;

	case LX_VDEC_SET_CLOCK_SOURCE:
		logm_info(vdec, "vdec:%p, clock source %d\n", vdec, (int)arg);
		vdec->clock_source = arg;
		update_clock_source(vdec);
		break;

		//case LX_VDEC_CONVERT_TO_RASTER:
		//      convert_to_raster (vdec, a->convert_to_raster);
		//      break;

	case LX_VDEC_SET_FLAGS:
		set_flags(vdec, arg);
		break;

	case LX_VDEC_GET_FLAGS:
		a->flags = vdec->flags;
		break;

	case LX_VDEC_ADD_FLAGS:
		add_flags(vdec, arg);
		break;

	case LX_VDEC_DEL_FLAGS:
		del_flags(vdec, arg);
		break;

	case LX_VDEC_ADD_FLAG_STR:
		add_flag_str(vdec, &a->str32);
		break;

	case LX_VDEC_DEL_FLAG_STR:
		del_flag_str(vdec, &a->str32);
		break;

	case LX_VDEC_SET_FRAMERATE: {
		unsigned int num, den;

		num = arg >> 16;
		den = arg & 0xffff;

		logm_debug(vdec, "set framerate. %u/%u\n", num, den);
		if (vdec->sync >= 0) {
			VDISP_SetFrameRate(vdec->sync, num, den);
		} else
			logm_warning(vdec, "no sync\n");
		break;
	}

	case LX_VDEC_DISPLAY_FREEZE:
		if (vdec->sync < 0) {
			logm_warning(vdec, "vdec:%p, no sync for freeze\n", vdec);
			ret = -EINVAL;
			break;
		}

		logm_debug(vdec, "vdec:%p, freeze %ld\n", vdec, arg);
		switch (arg) {
		case LX_VDEC_DISPLAY_FREEZE_UNSET:
			VDISP_Freeze(vdec->sync, 0);
			break;

		case LX_VDEC_DISPLAY_FREEZE_SET:
			VDISP_Freeze(vdec->sync, 1);
			break;
		}
		break;

	case LX_VDEC_DISPLAY_SYNC:
		logm_info(vdec, "vdec:%p, match mode %ld\n", vdec, arg);

		switch (arg) {
		default:
			logm_warning(vdec, "vdec:%p, unknown param, %ld\n", vdec, arg);
			// fallthrough
		case LX_VDEC_DISPLAY_SYNC_MATCH:
			vdec->match_mode = PTS_MATCH_ENABLE;
			break;

		case LX_VDEC_DISPLAY_SYNC_FREERUN:
			vdec->match_mode = PTS_MATCH_FREERUN_BASED_SYNC;
			break;
		}

		if (vdec->sync >= 0) {
			logm_info(vdec, "vdec:%p, set sync, mode %s(%d)\n", vdec,
					  PTS_MatchModeName(vdec->match_mode), vdec->match_mode);
			VDISP_SetMatchMode(vdec->sync, vdec->match_mode);
		}
		break;

	case LX_VDEC_SET_CHANNEL_NUMBER:
		logm_info(vdec, "vdec:%p, set vdec port %ld\n", vdec, arg);
		vdec->port = arg;
		break;

	case LX_VDEC_SET_ADEC_CHANNEL:
		logm_info(vdec, "vdec:%p, set adec port %ld\n", vdec, arg);
		vdec->port_adec = arg;
		break;

	case LX_VDEC_SET_FRAMEBUFFER:
		ret = set_framebuffer(vdec, &a->fb);
		break;

	case LX_VDEC_GET_BUFFER_PRIV: {
		decoded_buffer_t *buf;
		frame_extra_info_t *extra_info;

		buf = vdec_search_decoded_buf(a->frame_priv.driver_priv);
		if (!buf)
			buf = vdec_search_decoded_buf(a->frame_priv.priv);
		if (!buf) {
			logm_warning(vdec, "vdec:%p, unknown priv. %llu\n", vdec,
						 a->frame_priv.priv);
			ret = -EINVAL;
			break;
		}
		extra_info = (frame_extra_info_t *)buf->decoder_priv;
		a->frame_priv.map_type = extra_info->map_type;
		break;
	}

	case LX_VDEC_SET_PREFERRED_DEC: {
		unsigned int fcc = arg;

		logm_info(vdec, "vdec:%p, set preferred decoder. %c%c%c%c(%x)\n", vdec,
				  (fcc >> 0) & 0xff, (fcc >> 8) & 0xff, (fcc >> 16) & 0xff,
				  (fcc >> 24) & 0xff, fcc);
		if (vdec->control) {
			logm_warning(vdec, "vdec:%p, control already opened.\n", vdec);
			ret = -EBUSY;
			break;
		}
		vdec->preferred_dec = fcc;
		break;
	}

	case LX_VDEC_SET_MATCH_RANGE:
		vdec->match_range = a->match_range;
		logm_info(vdec, "vdec:%p, set match range %dms\n", vdec,
				  vdec->match_range);
		if (vdec->sync >= 0)
			VDISP_SetFreerunTholdVal(vdec->sync, vdec->match_range);
		break;

	case LX_VDEC_GET_MATCH_RANGE:
		a->match_range = vdec->match_range;
		logm_info(vdec, "vdec:%p, get match range %dms\n", vdec,
				  vdec->match_range);
		break;

	case LX_VDEC_SET_FRAME_DROP_THRESHOLD:
		vdec->drop_threshold = a->drop_threshold;
		logm_info(vdec, "vdec:%p, set frame drop threshold %d\n", vdec,
				  vdec->drop_threshold);
		break;

	case LX_VDEC_CPB_LOCK:
		ret = cpb_lock(vdec, &a->buffer_offset);
		break;

	case LX_VDEC_SET_ES_READ_ADDR:
		logm_info(vdec, "vdec:%p, set es read addr %08lx\n", vdec,
				  vdec->cpb_addr + arg);

		ves_cpb_update_rptr(vdec->ves, vdec->cpb_addr + arg);
		break;

	case LX_VDEC_SET_MAX_TEMPORAL_ID:
		vdec->max_temporal_id = a->max_temporal_id;
		logm_info(vdec, "vdec:%p, set max_temporal_id %d\n", vdec,
				  vdec->max_temporal_id);
		if (vdec->control)
			control_set_max_temporal_id(vdec->control, vdec->max_temporal_id);
		break;

	case LX_VDEC_SET_HFR_MODE:
		vdec->hfr_mode = a->hfr_mode;
		logm_info(vdec, "vdec:%p, set hfr_mode %d\n", vdec, vdec->hfr_mode);
		break;

	case LX_VDEC_FREE_BUFFERS:
		if (vdec->cpb_allocated && vdec->cpb_addr) {
			logm_info(vdec, "vdec:%p, free cpb for dsc\n", vdec);
			vdec_free_pool("cpb", vdec->cpb_addr);

			vdec->cpb_allocated = 0;
		}
		break;

	case LX_VDEC_COPY_MEM: {
		if (vdec->src == LX_VDEC_SRC_BUFFTVP) {
			unsigned int size = 0;
			unsigned int *src_virt = NULL, *dest_virt = NULL;

			logm_info(vdec, "vdec:%p, copy mem (%x, %x, %x\n", vdec,
					  a->copy_mem.src, a->copy_mem.dest, a->copy_mem.size);

			size = a->copy_mem.size;
			src_virt = (unsigned int *)vdec_remap(a->copy_mem.src, size);
			dest_virt = (unsigned int *)vdec_remap(a->copy_mem.dest, size);

			if (src_virt && dest_virt && size > 0)
				memcpy(dest_virt, src_virt, size);

			vdec_unmap(src_virt);
			vdec_unmap(dest_virt);
		}
	} break;

	case LX_VDEC_FREEZE_PTS: {
		vdec->freeze_pts.pts = a->freeze_pts.pts;
		vdec->freeze_pts.freeze = a->freeze_pts.freeze;
		logm_info(vdec, "vdec:%p, set freeze pts %x (%d)\n", vdec,
				  a->freeze_pts.pts, a->freeze_pts.freeze);
		if (vdec->sync >= 0)
			VDISP_Freeze_with_PTS(vdec->sync, a->freeze_pts.freeze,
								  a->freeze_pts.pts);
	} break;

	default:
		/* not supported more */
		logm_warning(vdec, "unknown ioctl\n");
		ret = -ENOIOCTLCMD;
		break;
	}

	return ret;
}

/*
 * ioctl handler for vdec device.
 */
long vdec_ioctl(vdec_t *vdec, unsigned int cmd, unsigned long arg,
				int from_user)
{
	int ret = 0;

	union ioctl_args a;

	logm_trace(vdec, "vdec:%p, cmd = %08x (cmd_idx=%d)\n", vdec, cmd,
			   _IOC_NR(cmd));

	if (_IOC_TYPE(cmd) != LX_VDEC_IOC_MAGIC) {
		logm_warning(vdec, "invalid magic. magic=0x%02x\n", _IOC_TYPE(cmd));
		return -ENOIOCTLCMD;
	}

	/*
	 * copy input data from user land */
	memset(&a, 0, sizeof(a));
	if (_IOC_DIR(cmd) & _IOC_WRITE) {
		if (from_user) {
			int r;

			r = copy_from_user(&a, (void *)arg, _IOC_SIZE(cmd));
			if (r) {
				logm_warning(vdec,
							 "copy_from_user failed. "
							 "cmd %08x, arg %08lx\n",
							 cmd, arg);
				return -EFAULT;
			}
		} else
			memcpy(&a, (void *)arg, _IOC_SIZE(cmd));
	}

	/* do ioctl */
	if (_IOC_TYPE(cmd) == LX_VDEC_IOC_MAGIC)
		ret = do_ioctl(vdec, cmd, &a, arg);
	else
		ret = -ENOIOCTLCMD;

	if (ret < 0 && cmd != LX_VDEC_IO_GET_BUFFER_STATUS &&
		cmd != LX_VDEC_GET_NOTI_INFO_WAIT) {
		logm_warning(vdec, "ioctl failed (cmd:%d, ret:%d)\n", _IOC_NR(cmd),
					 ret);
	}

	/* copy output data to user land */
	if (ret >= 0 && _IOC_DIR(cmd) & _IOC_READ) {
		if (from_user) {
			int r;

			r = copy_to_user((void *)arg, &a, _IOC_SIZE(cmd));
			if (r) {
				logm_warning(vdec,
							 "copy_to_user failed. "
							 "cmd %08x, arg %08lx\n",
							 cmd, arg);
				return -EFAULT;
			}
		} else
			memcpy((void *)arg, &a, _IOC_SIZE(cmd));
	}

	logm_trace(vdec, "vdec:%p, cmd = %08x (cmd_idx=%d) ret %08x\n", vdec, cmd,
			   _IOC_NR(cmd), ret);
	return ret;
}

EXPORT_SYMBOL(vdec_ioctl);

unsigned int vdec_poll(vdec_t *vdec, struct file *file,
					   struct poll_table_struct *pt)
{
	int ret = 0;
	wait_queue_head_t *wait_decoding;

	/* get wait queue from submodules */
	if (vdec->ves)
		wait_decoding = ves_auib_get_wait_queue_head(vdec->ves);
	else
		wait_decoding = NULL;

	/* add the waits to poll table */
	poll_wait(file, &vdec->noti.wq, pt);
	if (wait_decoding)
		poll_wait(file, wait_decoding, pt);
	poll_wait(file, &vdec->codec_state_changed, pt);

	/* check event */
	if (vdec->noti.head != vdec->noti.tail)
		ret |= POLLIN | POLLRDNORM;

	if (!vdec->ves) {
		ret |= POLLOUT | POLLWRNORM;

		if (vdec->flags & lx_vdec_flags_pollerr)
			ret |= POLLERR;
	} else {
		int used_cpb = ves_cpb_get_used_buffer(vdec->ves);
		int used_frame = ves_auib_num_active_frame(vdec->ves);

		logm_debug(vdec, "vdec:%p, cpb %d, frame %d\n", vdec, used_cpb,
				   used_frame);

		if (vdec->decoding_queue_size > used_cpb &&
			vdec->decoding_queue_slots > used_frame)
			ret |= POLLOUT | POLLWRNORM;
	}

	if (vdec->ves && ves_auib_num_active_frame(vdec->ves) == 0 &&
		vdec->noti.head == vdec->noti.tail &&
		!(vdec->flags & FLAGS_INTER_WAIT_EOS)) {
		/* vdec doing nothing. all queues are empty. report error to
		 * the application the end of decoding.
		 */
		if (vdec->flags & lx_vdec_flags_pollerr)
			ret |= POLLERR;
	}

	return ret;
}

static int open(struct inode *inode, struct file *filp)
{
	vdec_t *vdec;

	vdec = vdec_open(filp);
	if (vdec) {
		filp->private_data = vdec;
		return 0;
	}

	return -EINVAL;
}

static int close(struct inode *inode, struct file *file)
{
	return vdec_close(file->private_data);
}

static long ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	return vdec_ioctl(file->private_data, cmd, arg, 1);
}

#ifdef CONFIG_COMPAT
static long compat_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	long ret;

	ret = ioctl(file, cmd, arg);

	return ret;
}
#endif

static unsigned int poll(struct file *file, struct poll_table_struct *pt)
{
	vdec_t *vdec = file->private_data;
	unsigned int ret;

	mutex_lock(&vdec->submodule_lock);
	ret = vdec_poll(file->private_data, file, pt);
	mutex_unlock(&vdec->submodule_lock);

	return ret;
}

#if 0
static int flush(struct file *file, fl_owner_t id)
{
	vdec_t *vdec;

	vdec = file->private_data;

	logm_info(vdec, "vdec:%p\n", vdec);

	return _flush(vdec);
}
#endif

static int mmap_noti(vdec_t *vdec, struct vm_area_struct *vma)
{
	int length = vma->vm_end - vma->vm_start;
	unsigned long start = vma->vm_start;
	char *ptr;

	if (vdec->noti.data == NULL)
		noti_alloc(&vdec->noti);
	if (vdec->noti.data == NULL)
		return -ENOMEM;
	ptr = vdec->noti.data;

	logm_debug(vdec, "vdec:%p, vm_start %lx, vm_end %lx\n", vdec, vma->vm_start,
			   vma->vm_end);

	if (length != vdec->noti.size) {
		logm_warning(vdec, "vdec:%p, wrong noti map size. %d\n", vdec, length);
		return -ENXIO;
	}

	while (length > 0) {
		int ret;
		unsigned long pfn;

		pfn = vmalloc_to_pfn(ptr);

		ret = remap_pfn_range(vma, start, pfn, PAGE_SIZE, PAGE_SHARED);
		if (ret < 0) {
			logm_warning(vdec, "vdec:%p, remap_pfn_range failed. %d\n", vdec,
						 ret);

			return ret;
		}

		ptr += PAGE_SIZE;
		start += PAGE_SIZE;
		length -= PAGE_SIZE;
	}

	return 0;
}

static int mmap_cpb(vdec_t *vdec, struct vm_area_struct *vma)
{
	int length = vma->vm_end - vma->vm_start;
	int cached_cpb = 0;
	int ret;

	if (!vdec->cpb_addr) {
		logm_warning(vdec, "vdec:%p, we dont have cpb yet\n", vdec);

		return -ENXIO;
	}

	if (vdec->cpb_size != length) {
		logm_warning(vdec, "vdec:%p, wrong cpb size. %d\n", vdec, length);

		return -ENXIO;
	}

	vma->vm_flags |= VM_IO;
#ifdef CONFIG_MMU
	if (!vdec_cached_cpb) {
		logm_info(vdec, "vdec:%p, non cached cpb mapping\n", vdec);
		vma->vm_page_prot = pgprot_writecombine(vma->vm_page_prot);
	} else {
		logm_info(vdec, "vdec:%p, cached cpb mapping\n", vdec);
		cached_cpb = 1;
	}
#endif

	ret = remap_pfn_range(vma, vma->vm_start, vdec->cpb_addr >> PAGE_SHIFT,
						  vdec->cpb_size, vma->vm_page_prot);

	if (cached_cpb) {
		vdec->cpb_vaddr = vma->vm_start;
		logm_info(vdec, "vdec:%p, cpb vaddr %lx\n", vdec, vdec->cpb_vaddr);
	}

	return ret;
}

static int mmap(struct file *file, struct vm_area_struct *vma)
{
	vdec_t *vdec = file->private_data;
	int length = vma->vm_end - vma->vm_start;

	logm_info(vdec, "vdec:%p, page offset %ld, length %d, map to %lx\n", vdec,
			  vma->vm_pgoff, length, vma->vm_start);

	if (vma->vm_pgoff == 0)
		return mmap_noti(vdec, vma);

	if (vma->vm_pgoff == (vdec->noti.size >> PAGE_SHIFT))
		return mmap_cpb(vdec, vma);
	;

	logm_warning(vdec, "vdec:%p, unknown page offset. %lx\n", vdec,
				 vma->vm_pgoff);

	return -ENXIO;
}

static struct file_operations vdec_fops = {
	.open = open,
	.release = close,
	.unlocked_ioctl = ioctl,
#ifdef CONFIG_COMPAT
	.compat_ioctl = compat_ioctl,
#endif
	//.flush = flush,
	.mmap = mmap,
	.poll = poll,
};

static int vdec_major = 161;
module_param(vdec_major, int, 0644);

static phys_addr_t pool_base;
static int pool_size = 124 * 1024 * 1024
#ifdef INCLUDE_KDRV_MMCU
					   - 0x110000
#endif
		;

module_param(pool_size, int, 0444);

static int probe(struct platform_device *dev)
{
	int ret = 0;
	int a;
	struct internal_memmory *vdec_drvdata;

	/* proc debug interface */
	proc_init();
	hal_proc_init(vdec_proc_root_entry);

#if !defined(__XTENSA__)
	{
		/* kdriver platform will initialize dpb, vdec pool */
		phys_addr_t base;
		int size;

		ret = hma_pool_info("dpb", &base, &size);
		if (ret < 0) {
			logm_error(vdec, "no dpb pool\n");
			return ret;
		}
		vdec_dpb_base = base;
	}
#endif

	for (a = 0; a < INFO_HASH_SIZE; a++)
		INIT_LIST_HEAD(&info_hashs[a]);

	// HAL_Init
	hal_dma_init();
	TOP_HAL_Init();
	pdec_init();
	AV_LipSync_HAL_Init();

	ves_init();

	init_control();

	DISP_CLEAR_Q_Init();

	vdec_drvdata = kzalloc(sizeof(struct internal_memmory), GFP_KERNEL);
	if (!vdec_drvdata) {
		logm_warning(vdec, "no mem\n");
		return -ENOMEM;
	}

	memset(vdec_drvdata, 0, sizeof(struct internal_memmory));

	platform_set_drvdata(dev, vdec_drvdata);

	logm_info(vdec, "vdec initialized\n");

	return ret;
}

static int remove(struct platform_device *dev)
{
	struct internal_memmory *vdec_drvdata = platform_get_drvdata(dev);

	logm_info(vdec, "remove vdec driver\n");

	proc_cleanup();
	hal_proc_cleanup();

	free_irq(VDEC_IRQ_NUM_PDEC, dev);

	/* memory pool */
	if (pool_base) {
		hma_pool_unregister("vdec");
		hma_free("ddr0", pool_base);
	}

	kfree(vdec_drvdata);

	return 0;
}

static int destroy_on_suspend;
module_param_named(vdec_destroy_in_suspend, destroy_on_suspend, int, 0644);

static int suspend(struct platform_device *dev, pm_message_t state)
{
	struct internal_memmory *vdec_drvdata = platform_get_drvdata(dev);

	unsigned int *dram0 = (unsigned int *)XCHAL_DATARAM0_VADDR;

	printk("vdec suspend... state.event %d\n", state.event);

	/* backup dram data */
	vdec_drvdata->dram0 = kzalloc(SZ_4K, GFP_KERNEL);
	if (vdec_drvdata->dram0) {
		memcpy(vdec_drvdata->dram0, dram0, SZ_4K);
	} else {
		printk("no mem for dram0\n");
	}

	if (state.event == PM_EVENT_FREEZE) {
		vdec_t *vdec;

		//spin_lock (&device_list_lock);
		vdec = device_list;
		while (vdec) {
			printk("vdec:%p, ves%p, ves2%p, control%p, vdisp%d, "
				   "src %d, dest %d, "
				   "match%d, freerun%d, dropped%d"
				   "\n",
				   vdec, vdec->ves, vdec->ves2, vdec->control, vdec->sync,
				   vdec->src, vdec->dest, vdec->frame_matched,
				   vdec->frame_freerun, vdec->frame_dropped);

			if (destroy_on_suspend) {
				printk("close...\n");
				destroy_submodules_locked(vdec);
			}

			vdec = vdec->next;
		}
		//spin_unlock (&device_list_lock);
	}

	/* suspend submodules */
	ves_suspend();
	suspend_control();
	VDISP_Suspend();

	/* suspend hals */
	TOP_HAL_Suspend();
	AV_LipSync_HAL_Suspend();

	return 0;
}

static int resume(struct platform_device *dev)
{
	struct internal_memmory *vdec_drvdata = platform_get_drvdata(dev);
	unsigned int *dram0 = (unsigned int *)XCHAL_DATARAM0_VADDR;

	printk("vdec resume...\n");

	/* restore dram data */
	if (vdec_drvdata->dram0) {
		memcpy(dram0, vdec_drvdata->dram0, SZ_4K);
		kfree(vdec_drvdata->dram0);
		vdec_drvdata->dram0 = NULL;
	}

	/* resume hals */
	AV_LipSync_HAL_Resume();
	TOP_HAL_Resume();

	/* resume submodules */
	VDISP_Resume();
	resume_control();
	ves_resume();

	return 0;
}

static int vdec__prepare(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}

static void vdec__complete(struct device *dev)
{
	printk("%s\n", __func__);
	return;
}

static int vdec__suspend(struct device *dev)
{
	printk("%s\n", __func__);
	return suspend(to_platform_device(dev), PMSG_SUSPEND);
}

static int vdec__resume(struct device *dev)
{
	printk("%s\n", __func__);
	return resume(to_platform_device(dev));
}

static int vdec__freeze(struct device *dev)
{
	printk("%s\n", __func__);
	return suspend(to_platform_device(dev), PMSG_FREEZE);
}

static int vdec__thaw(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}

static int vdec__poweroff(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}

static int vdec__restore(struct device *dev)
{
	printk("%s\n", __func__);
	return resume(to_platform_device(dev));
}

static int vdec__suspend_late(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}

static int vdec__resume_early(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}

static int vdec__freeze_late(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}

static int vdec__thaw_early(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}

static int vdec__poweroff_late(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}

static int vdec__restore_early(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}

static int vdec__suspend_noirq(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}

static int vdec__resume_noirq(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}

static int vdec__freeze_noirq(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}

static int vdec__thaw_noirq(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}

static int vdec__poweroff_noirq(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}

static int vdec__restore_noirq(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}

static int vdec__runtime_suspend(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}

static int vdec__runtime_resume(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}

static int vdec__runtime_idle(struct device *dev)
{
	printk("%s\n", __func__);
	return 0;
}

static struct dev_pm_ops pm_ops = {
	.prepare = vdec__prepare,
	.complete = vdec__complete,
	.suspend = vdec__suspend,
	.resume = vdec__resume,
	.freeze = vdec__freeze,
	.thaw = vdec__thaw,
	.poweroff = vdec__poweroff,
	.restore = vdec__restore,
	.suspend_late = vdec__suspend_late,
	.resume_early = vdec__resume_early,
	.freeze_late = vdec__freeze_late,
	.thaw_early = vdec__thaw_early,
	.poweroff_late = vdec__poweroff_late,
	.restore_early = vdec__restore_early,
	.suspend_noirq = vdec__suspend_noirq,
	.resume_noirq = vdec__resume_noirq,
	.freeze_noirq = vdec__freeze_noirq,
	.thaw_noirq = vdec__thaw_noirq,
	.poweroff_noirq = vdec__poweroff_noirq,
	.restore_noirq = vdec__restore_noirq,
	.runtime_suspend = vdec__runtime_suspend,
	.runtime_resume = vdec__runtime_resume,
	.runtime_idle = vdec__runtime_idle,
};

static struct platform_driver platform_driver = {
	.probe = probe,
	.remove = remove,
	//.suspend = suspend,
	//.resume = resume,
	/* clang-format off */
	.driver =
	{
		.name = "vdec",
		.pm = &pm_ops,
	},
	/* clang-format on */
};

static struct platform_device platform_device = {
	.name = "vdec",
	.id = -1,
};

static int VDEC_Init(void)
{
	int ret;

	printk("initialize LG video decoder\n");

	vdec_wq = alloc_workqueue("vdec_events",
#ifdef __XTENSA__
							  0,
#else
							  WQ_HIGHPRI,
#endif
							  0);
	BUG_ON(!vdec_wq);

	/* character device */
	ret = register_chrdev(vdec_major, "vdec", &vdec_fops);
	if (ret < 0) {
		logm_error(vdec, "register_chrdev failed.\n");
		return ret;
	}
	if (vdec_major == 0) {
		vdec_major = ret;
		logm_info(vdec, "vdec major %d\n", ret);
	}

	{
		static struct class *class = NULL;

		class = class_create(THIS_MODULE, "vdec");
		device_create(class, NULL, MKDEV(vdec_major, 0), NULL, "vdec");
	}

	ret = platform_device_register(&platform_device);
	if (ret) {
		logm_error(vdec, "platform_device_register failed, %d\n", ret);
		goto failed;
	}

	ret = platform_driver_register(&platform_driver);
	if (ret) {
		logm_error(vdec, "platform_driver_register failed, %d\n", ret);
		goto failed;
	}

	/* vo device */
	{
		extern int vo_init(void);
		vo_init();
	}

	return 0;

failed:
	unregister_chrdev(vdec_major, "vdec");

	return ret;
}

static void VDEC_Cleanup(void)
{
	/* vo device */
	extern void vo_exit(void);
	vo_exit();

	platform_device_unregister(&platform_device);
	platform_driver_unregister(&platform_driver);

	/* character device */
	unregister_chrdev(vdec_major, "vdec");

	logm_info(vdec, "vdec device cleanup\n");
}

module_init(VDEC_Init);
module_exit(VDEC_Cleanup);

MODULE_AUTHOR("LGE");
MODULE_DESCRIPTION("LG video decoder driver");
MODULE_LICENSE("GPL");

/**
 * @} */
