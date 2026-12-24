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

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/poll.h>
#include <linux/moduleparam.h>
#include <linux/errno.h>
#include <linux/slab.h>
#include <linux/sched.h>
#include <linux/wait.h>
#include <linux/mutex.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

#include <linux/version.h>
#include <linux/platform_device.h>

#include "include/vdec_kapi.h"
#include "include/vo_kapi.h"

#include "hal/vdec_base.h"
#include "hal/top_rc.h"
#include "hal/vsync.h"
#include "vds/vdisp_drv.h"
#include "vds/disp_q.h"

#include "decoder.h"
#include "vo.h"

#include "log.h"
#include "utils.h"

logm_define(vo, log_level_noti);
logm_define(vo_mon, log_level_warning);

#define MAX_QUEUE_SIZE 32

#define FLAG_INTER_LOW_DELAY (1 << 16)
#define FLAG_INTER_FREERUN (1 << 18)

static int major = 1818;
static int force_2d;
module_param_named(vo_major, major, int, 0444);
module_param_named(vo_force_2d, force_2d, int, 0644);

static int force_framerate_num;
static int force_framerate_den;
module_param_named(vo_force_framerate_num, force_framerate_num, int, 0644);
module_param_named(vo_force_framerate_den, force_framerate_den, int, 0644);

static int force_par_w;
static int force_par_h;
module_param_named(vo_force_par_w, force_par_w, int, 0644);
module_param_named(vo_force_par_h, force_par_h, int, 0644);

static int donot_update_info;
module_param_named(vo_donot_update_info, donot_update_info, int, 0644);

static int svp_display;
module_param_named(vo_svp_display, svp_display, int, 0644);

static int vdo_port = -1;
static int vdo_port_connect = 1;
module_param_named(vo_vdo_port, vdo_port, int, 0644);
module_param_named(vo_vdo_port_connect, vdo_port_connect, int, 0644);

static int force_hfr = 0;
module_param_named(vo_force_hfr, force_hfr, int, 0644);

static int force_full_disp_trick;
module_param_named(vo_force_full_disp_trick, force_full_disp_trick, int, 0644);

static int vo_run_in_lite_model;
module_param(vo_run_in_lite_model, int, 0644);

static int vo_buf_threshold = -1;
module_param(vo_buf_threshold, int, 0644);

static int vsync_xtimes = -1;
module_param_named(vo_vsync_xtimes, vsync_xtimes, int, 0644);

struct proc_dir_entry *vo_proc_root_entry;

static DEFINE_MUTEX(initialize_lock);
static struct vo *device_list;

struct output_info {
	struct vo_output_info user;
} output_info[VDISP_NUM_OF_CH];
static DEFINE_SPINLOCK(output_info_lock);

static struct flag vo_flags[] = {
/* clang-format off */
#define define_pt(n)	{vo_flag_##n, #n, }
	define_pt(svp),
	define_pt(dolby),
	define_pt(full_display_trick),
	define_pt(hfr),

	{FLAG_INTER_LOW_DELAY, "lowdelay",},
	{FLAG_INTER_FREERUN, "freerun",},
	{0, NULL,},
	/* clang-format on */
};

/* must lock output_info_lock before call this function */
static int vo_set_output_info_locked(unsigned int de_id, int width, int height,
									 int framerate_num, int framerate_den,
									 int par_w, int par_h, int progressive)
{
	struct output_info *info;

	if (de_id >= ARRAY_SIZE(output_info)) {
		logm_warning(vo, "wrong de index %u\n", de_id);
		return -EINVAL;
	}

	if (unlikely(donot_update_info))
		return 0;

	if (framerate_den == 0) {
		logm_debug(vo, "wrong framerate %d/%d\n", framerate_num, framerate_den);
		framerate_num = 0;
		framerate_den = 1;
	}

	/* when par_w and par_h == -1, */
	if (par_w == par_h)
		par_w = par_h = 1;

	logm_debug(vo_mon, "deid%u, %dx%d, fr:%d/%d, par%dx%d, prog%d\n", de_id,
			   width, height, framerate_num, framerate_den, par_w, par_h,
			   progressive);

	info = output_info + de_id;

	info->user.width = width;
	info->user.height = height;
	info->user.framerate_num = framerate_num;
	info->user.framerate_den = framerate_den;
	info->user.progressive = progressive;
	info->user.par_w = par_w;
	info->user.par_h = par_h;

	return 0;
}

int vo_set_output_info(unsigned int de_id, int width, int height,
					   int framerate_num, int framerate_den, int par_w,
					   int par_h, int progressive)
{
	int ret;
	unsigned long flag;

	spin_lock_irqsave(&output_info_lock, flag);
	ret = vo_set_output_info_locked(de_id, width, height, framerate_num,
									framerate_den, par_w, par_h, progressive);
	spin_unlock_irqrestore(&output_info_lock, flag);

	return ret;
}

static int running_info(struct vo *vo, int *framerate_num, int *framerate_den,
						int *width, int *height)
{
	S_VDISP_DISP_INFO_T info;

	memset(&info, 0, sizeof(info));

	VDISP_GetCurrentInfo(vo->de_id, &info);

	*width = info.width;
	*height = info.height;

	*framerate_num = info.fr_num;
	*framerate_den = info.fr_den;

	return 0;
}

/* vo status proc */
static int status_show(struct seq_file *m, void *data)
{
	struct vo *vo = m->private;
	int q_size, q_head, q_tail;
	unsigned int q_last_written;
	unsigned long flag;
	int queued;

#define seq_print_vo(v, f) seq_printf(m, #v "=" f "\n", vo->v)
	seq_print_vo(proc_name, "%s");
	seq_print_vo(sync, "%d");
	seq_print_vo(flushed, "%d");
	seq_print_vo(de_id, "%d");
	seq_print_vo(width, "%d");
	seq_print_vo(height, "%d");
	seq_print_vo(stride, "%d");
	seq_print_vo(container_width, "%d");
	seq_print_vo(container_height, "%d");
	seq_print_vo(framerate_es_num, "%d");
	seq_print_vo(framerate_es_den, "%d");
	seq_print_vo(framerate_container_num, "%d");
	seq_print_vo(framerate_container_den, "%d");
	seq_print_vo(force_framerate_num, "%d");
	seq_print_vo(force_framerate_den, "%d");
	seq_print_vo(frame_format, "%d");
	seq_print_vo(queue_size, "%d");
	seq_print_vo(speed, "%d");
	seq_print_vo(basetime.base_stc, "%d");
	seq_print_vo(basetime.base_pts, "%d");
	seq_print_vo(display_offset, "%d");
	seq_printf(m, "flags=%s\n", vdec_flag_name(vo->flags, vo_flags));
	seq_print_vo(constant_delay, "%d");
	seq_print_vo(buf_threshold, "%d");
	seq_print_vo(par_w, "%d");
	seq_print_vo(par_h, "%d");
	seq_print_vo(frames_written, "%d");
	seq_print_vo(frames_matched, "%d");
	seq_print_vo(frames_dropped, "%d");
	seq_print_vo(frames_freerun, "%d");

	spin_lock_irqsave(&vo->displayed_queue_lock, flag);
	q_size = vo->displayed_queue_size;
	q_head = vo->displayed_queue_head;
	q_tail = vo->displayed_queue_tail;
	q_last_written = vo->displayed_queue_last_written_id;
	spin_unlock_irqrestore(&vo->displayed_queue_lock, flag);

	seq_printf(m, "force_framerate_num=%d\n", force_framerate_num);
	seq_printf(m, "force_framerate_den=%d\n", force_framerate_den);

	if (vo->sync >= 0)
		queued = VDISP_GetDispQLen(vo->sync);
	else
		queued = -1;
	seq_printf(m, "queued=%d\n", queued);
	seq_printf(m, "displayed_queue_size=%d\n", q_size);
	seq_printf(m, "displayed_queue_head=%d\n", q_head);
	seq_printf(m, "displayed_queue_tail=%d\n", q_tail);
	seq_printf(m, "displayed_queue_last_written_id=%d\n", q_last_written);

	seq_printf(m, "calling_read=%d\n", atomic_read(&vo->calling_read));
	seq_printf(m, "calling_ioctl=%d\n", atomic_read(&vo->calling_ioctl));
	seq_print_vo(last_ioctl_cmd, "0x%08x");
#undef seq_print_vo

	seq_printf(m, "\n");

	return 0;
}

static int status_open(struct inode *inode, struct file *file)
{
	struct vo *vo;
	int ret;

#if (LINUX_VERSION_CODE < KERNEL_VERSION(3, 10, 0))
	struct proc_dir_entry *dp;

	dp = PDE(inode);
	vo = dp->data;

#else
	vo = PDE_DATA(inode);
#endif
	ret = single_open(file, status_show, vo);
	if (ret < 0)
		return ret;

	return ret;
}

static int status_release(struct inode *inode, struct file *file)
{
	int ret;

	ret = single_release(inode, file);

	return ret;
}

static struct file_operations proc_status_fops = {
	.open = status_open,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = status_release,
};

static struct proc_dir_entry *last_created;
static int open_count;

vo_t *vo_open(void)
{
	vo_t *vo;

	vo = kcalloc(1, sizeof(*vo), GFP_KERNEL);
	;
	if (!vo)
		return NULL;

	/* set default parameter */
	vo->width = 1920;
	vo->height = 1080;
	vo->stride = 2048;
	vo->framerate_es_num = 0;
	vo->framerate_es_den = 1;
	vo->framerate_container_num = vo->framerate_es_num;
	vo->framerate_container_den = vo->framerate_es_den;
	vo->frame_format = DISPQ_FRAME_FORMAT_420;
	vo->queue_size = MAX_QUEUE_SIZE;
	vo->sync = -1;
	vo->speed = 0x10000;
	vo->par_w = vo->par_h = 1;
	vo->clock_type = VDISP_CLK_GSTC;
	vo->vdo_port = -1;
	vo->vsync_xtimes = 0;
	vo->buf_threshold = -1;

	mutex_init(&vo->flush_lock);

	/* displayed queue */
	spin_lock_init(&vo->displayed_queue_lock);
	init_waitqueue_head(&vo->displayed_wait);
	vo->displayed_queue_head = 0;
	vo->displayed_queue_tail = 0;
	vo->displayed_queue_size = 64;
	vo->displayed_queue =
			kmalloc(sizeof(vo->displayed_queue[0]) * vo->displayed_queue_size,
					GFP_KERNEL);

	/* make /proc entry */
	sprintf(vo->proc_name, "%08d_%p", open_count++, vo);
	logm_info(vo, "vo:%p, proc dir name %s\n", vo, vo->proc_name);
	vo->proc_entry = proc_mkdir(vo->proc_name, vo_proc_root_entry);
	vo->proc_status = proc_create_data("status", 0440, vo->proc_entry,
									   &proc_status_fops, vo);

	mutex_lock(&initialize_lock);
	if (last_created)
		remove_proc_entry("last_created", vo_proc_root_entry);
	last_created =
			proc_symlink("last_created", vo_proc_root_entry, vo->proc_name);

	/* register at the device list */
	vo->next = device_list;
	device_list = vo;
	mutex_unlock(&initialize_lock);

	logm_info(vo, "vo:%p, opened\n", vo);

	return vo;
}

static int open(struct inode *inode, struct file *file)
{
	vo_t *vo;

	vo = vo_open();
	if (!vo) {
		logm_warning(vo, "Oops\n");
		return -EIO;
	}

	file->private_data = vo;

	return 0;
}

int vo_release(vo_t *vo)
{
	logm_info(vo, "vo:%p, releasing\n", vo);

	mutex_destroy(&vo->flush_lock);

	mutex_lock(&initialize_lock);

	/* remove /proc entry */
	remove_proc_entry("status", vo->proc_entry);
	remove_proc_entry(vo->proc_name, vo_proc_root_entry);

	if (vo->sync >= 0) {
		logm_user(vo, 1, "display result => match %d, drop %d, freerun %d\n",
				  vo->frames_matched, vo->frames_dropped, vo->frames_freerun);

		logm_noti(vo, "vo:%p, close sync %d\n", vo, vo->sync);

		VDISP_Close(vo->sync);

		memset(&output_info[vo->de_id], 0, sizeof(struct output_info));

		vo_set_output_info(vo->de_id, 0, 0, 0, 0, 0, 0, 0);
	}

	/* remove from device list */
	if (device_list == vo)
		device_list = vo->next;
	else {
		struct vo *now;
		now = device_list;

		while (now->next != NULL && now->next != vo)
			now = now->next;

		if (now->next == vo)
			now->next = vo->next;
		else
			logm_error(vo, "vo:%p, Oops\n", vo);
	}

	kfree(vo->displayed_queue);

	logm_info(vo, "vo:%p, released\n", vo);

	kfree(vo);
	mutex_unlock(&initialize_lock);

	return 0;
}

static int release(struct inode *inode, struct file *file)
{
	vo_t *vo = file->private_data;

	return vo_release(vo);
}

static int get_info(struct vo *vo, struct vo_displayed_info *info)
{
	int ret;

	ret = wait_event_interruptible(vo->displayed_wait,
								   vo->displayed_queue_head !=
										   vo->displayed_queue_tail);
	if (ret < 0) {
		logm_debug(vo, "vo:%p, signaled\n", vo);
		return ret;
	}

	*info = vo->displayed_queue[vo->displayed_queue_tail];
	vo->displayed_queue_tail++;
	vo->displayed_queue_tail %= vo->displayed_queue_size;
	logm_debug(vo, "vo:%p, %c%c%c%c, %u. (%d %d)\n", vo,
			   (info->id >> 24) & 0xff, (info->id >> 16) & 0xff,
			   (info->id >> 8) & 0xff, (info->id >> 0) & 0xff, info->priv,
			   vo->displayed_queue_tail, vo->displayed_queue_head);

	return 0;
}

static void push_info(struct vo *vo, unsigned int id, unsigned long priv,
					  unsigned int fr_num, unsigned int fr_den)
{
	int filled;
	int head, tail;
	struct vo_displayed_info info;
	unsigned int size = sizeof(info);
	unsigned long flag;

	info.id = id;
	info.priv = priv;
	info.framerate_num = fr_num;
	info.framerate_den = fr_den;

	spin_lock_irqsave(&vo->displayed_queue_lock, flag);

	head = vo->displayed_queue_head;
	tail = vo->displayed_queue_tail;

	logm_debug(vo, "vo:%p, %c%c%c%c, %d bytes, %d %d\n", vo,
			   (info.id >> 24) & 0xff, (info.id >> 16) & 0xff,
			   (info.id >> 8) & 0xff, (info.id >> 0) & 0xff, size, tail, head);

	/* check buffer overflow */
	filled = head - tail;
	if (filled < 0)
		filled += vo->displayed_queue_size;

	if (filled + 1 >= vo->displayed_queue_size) {
		logm_info(vo,
				  "vo:%p, displayed queue full %d, %d, "
				  "size %d, %c%c%c%c\n",
				  vo, tail, head, size, (info.id >> 24) & 0xff,
				  (info.id >> 16) & 0xff, (info.id >> 8) & 0xff,
				  (info.id >> 0) & 0xff);
		goto failed;
	}

	if (info.id == VO_FCC('E', 'M', 'P', 'T') &&
		vo->displayed_queue_last_written_id == info.id) {
		logm_debug(vo, "vo:%p, skip empty info\n", vo);
		goto skip;
	}

	vo->displayed_queue_last_written_id = info.id;

	/* put data */
	memcpy(vo->displayed_queue + head, &info, size);
	head += 1;
	head %= vo->displayed_queue_size;
	vo->displayed_queue_head = head;

	wake_up(&vo->displayed_wait);

#if defined(__XTENSA__)
	{
		struct handle;
		extern int ipc_vo_update_poll(struct handle * h, vo_t * o, int noirq);

		ipc_vo_update_poll(NULL, vo, 0);
	}
#endif

failed:

skip:

	spin_unlock_irqrestore(&vo->displayed_queue_lock, flag);
	return;
}

static void displayed_callback(void *arg, S_DISPQ_BUF_T *buffer)
{
	struct vo *vo = (struct vo *)arg;
	unsigned int id;
	const char *result;

	switch (buffer->ui32DispResult) {
	case DISP_RESULT_SUCCESS:
		id = VO_FCC('D', 'I', 'S', 'P');
		result = "matched";
		vo->frames_matched++;
		break;

	case DISP_RESULT_DISCARD:
		id = VO_FCC('D', 'R', 'O', 'P');
		result = "dropped";
		vo->frames_dropped++;
		break;

	default:
		logm_warning(vo, "vo:%p, unknown result %d\n", vo,
					 buffer->ui32DispResult);
		// fallthrough
	case DISP_RESULT_FREERUN:
		id = VO_FCC('D', 'I', 'S', 'P');
		result = "freerun";
		vo->frames_freerun++;
		break;
	}

	if (unlikely(vo->frames_matched + vo->frames_dropped + vo->frames_freerun <
				 2)) {
		logm_noti(vo,
				  "vo:%p, %s, y %07x, priv %08x, %dx%d, %d/%d, "
				  "match%d, freerun%d, drop%d, queue(%d/%d)\n",
				  vo, result, buffer->ui32Y_FrameBaseAddr, buffer->ui32UId,
				  buffer->ui32PicWidth, buffer->ui32PicHeight,
				  buffer->ui32FrameRateRes, buffer->ui32FrameRateDiv,
				  vo->frames_matched, vo->frames_freerun, vo->frames_dropped,
				  vo->displayed_queue_tail, vo->displayed_queue_head);
	} else {
		logm_debug(vo,
				   "vo:%p, %s, y %07x, priv %08x, %dx%d, %d/%d, "
				   "queue tail %d, queue head %d\n",
				   vo, result, buffer->ui32Y_FrameBaseAddr, buffer->ui32UId,
				   buffer->ui32PicWidth, buffer->ui32PicHeight,
				   buffer->ui32FrameRateRes, buffer->ui32FrameRateDiv,
				   vo->displayed_queue_tail, vo->displayed_queue_head);
	}

	push_info(vo, id, buffer->ui32UId, buffer->ui32FrameRateRes,
			  buffer->ui32FrameRateDiv);
}

static void status_callback(unsigned char sync, VDISP_STATUS_TYPE type,
							unsigned long data)
{
	struct vo *vo;
	S_DISPQ_BUF_T *frame_data = NULL;

	logm_debug(vo, "vo:<xxxxxx>, sync %d, type %d, data %08lx\n", sync, type,
			   data);

	if (data) {
		frame_data = (S_DISPQ_BUF_T *)data;
	}
	vo = device_list;
	while (vo) {
		if (vo->sync == sync)
			break;

		vo = vo->next;
	}

	if (vo == NULL) {
		logm_info(vo, "vo:<null>, unknown sync %d\n", sync);

		return;
	}

	logm_debug(vo, "vo:%p, status %d\n", vo, type);

	switch (type) {
	case VDISP_ST_EMPTY:
		if (!(vo->flags & FLAG_INTER_LOW_DELAY))
			push_info(vo, VO_FCC('E', 'M', 'P', 'T'), 0, 0, 1);
		break;
	case VDISP_ST_DISCONNECT:
		push_info(vo, VO_FCC('D', 'I', 'S', 'C'), 0, 0, 1);
		break;
	case VDISP_ST_NO_CONNECT_IN_DSC:
		push_info(vo, VO_FCC('N', 'C', 'I', 'D'), 0, 0, 1);
		break;
	case VDISP_ST_GOOD_VIDEO:
		if (frame_data)
			push_info(vo, VO_FCC('G', 'D', 'V', 'D'), frame_data->ui32UId,
					  frame_data->ui32FrameRateRes,
					  frame_data->ui32FrameRateDiv);
		break;
	default:
		logm_trace(vo, "vo:%p, unhandled status type %d\n", vo, type);
		break;
	}
}

static int initialize_locked(struct vo *vo, S_DISPQ_BUF_T *pic)
{
	struct VDISP_OpenParam param = {
		0,
	};
	PTS_MATCH_MODE_E match_mode;
	unsigned long long framerate_container = 0;
	unsigned long long framerate_es = 0;
	int full_display_trick = 0;
	frame_extra_info_t *extra_info = NULL;

	extra_info = (frame_extra_info_t *)pic->pBufferPriv;
	if (extra_info) {
		param.dpb_map_mode = extra_info->map_type;
	}

	if (vo_buf_threshold >= 0)
		vo->buf_threshold = vo_buf_threshold;

	if (vo->flags & FLAG_INTER_LOW_DELAY) {
		match_mode = PTS_MATCH_FREERUN_IGNORE_SYNC;
	} else if (vo->flags & FLAG_INTER_FREERUN) {
		match_mode = PTS_MATCH_FREERUN_BASED_SYNC;
	} else if (vo->constant_delay > 0) {
		match_mode = PTS_MATCH_ADAPTIVE_FREERUN;
	} else if (vo->buf_threshold >= 0) {
		match_mode = PTS_MATCH_R2R_FREERUN;
	} else {
		match_mode = PTS_MATCH_ENABLE;
	}

	param.clock_src = vo->clock_type;
	param.queue_size = MAX_QUEUE_SIZE;
	param.display_offset_ms = vo->display_offset;
	param.interlace = pic->ui32DisplayInfo != DISPQ_SCAN_PROG;

	if (vo->force_framerate_num && vo->force_framerate_den) {
		param.fr_num = vo->force_framerate_num;
		param.fr_den = vo->force_framerate_den;
		param.es_fr_num = param.fr_num;
		param.es_fr_den = param.fr_den;
	} else if (force_framerate_num && force_framerate_den) {
		param.fr_num = force_framerate_num;
		param.fr_den = force_framerate_den;
		param.es_fr_num = param.fr_num;
		param.es_fr_den = param.fr_den;
	} else {
		param.fr_num = vo->framerate_container_num;
		param.fr_den = vo->framerate_container_den;
		param.es_fr_num = vo->framerate_es_num;
		param.es_fr_den = vo->framerate_es_den;
	}

	if (vo->flags & vo_flag_dolby)
		param.flags |= VDISP_MODE_DOLBY;

	/* HFR mode check & set flag */
	if (vo->framerate_container_den) {
		framerate_container = vo->framerate_container_num;
		do_div(framerate_container, vo->framerate_container_den);
	}

	if (vo->framerate_es_den) {
		framerate_es = vo->framerate_es_num;
		do_div(framerate_es, vo->framerate_es_den);
	}
	// framerate 61 or more
	if ((framerate_container >= 61) || (framerate_es >= 61)) {
		// exeed framesize 1920x1440
		if (vo->width && vo->height &&
			((vo->width >> 4) * (vo->height >> 4) > 10800)) {
			param.flags |= VDISP_MODE_HFR;
			logm_noti(vo, "vo:%p, hfr mode (%dx%d) c(%d/%d) e(%d/%d) \n", vo,
					  vo->width, vo->height, vo->framerate_container_num,
					  vo->framerate_container_den, vo->framerate_es_num,
					  vo->framerate_es_den);
		}
	}

	if (vo->flags & vo_flag_hfr || force_hfr) {
		param.flags |= VDISP_MODE_HFR;
		logm_noti(vo, "vo:%p, enable hfr mode\n", vo);
	}
	/* for 8K stream */
	if (pic->ui32PicWidth > 4096) {
		param.flags |= VDISP_MODE_8K;
	}
	param.dispq_buf = pic;
	param.vdisp_run_in_lite_model = vo_run_in_lite_model;
	param.max_width = vo->max_width;
	param.max_height = vo->max_height;
	param.drop_threshold = vo->drop_threshold;
	if (vo->drop_threshold > 0)
		match_mode = PTS_MATCH_DIRECT_VIDEO;
	logm_noti(vo, "vo:%p, de%d, %s match\n", vo, vo->de_id,
			  PTS_MatchModeName(match_mode));
	param.pts_match = match_mode;
	param.ts_gap_average = vo->ts_gap_average;
	param.vsync_xtimes = vo->vsync_xtimes;

	vo->sync = VDISP_Open(vo->de_id, &param, status_callback);
	if (vo->sync < 0) {
		logm_warning(vo, "vo:%p, sync open failed\n", vo);
		return -EINVAL;
	}

	/* debug vdo port connection */
	if (vdo_port != -1) {
		VDISP_SetOutPort(vo->de_id, vdo_port, vdo_port_connect);
	}

	if (vo->basetime_cut) {
		VDISP_SetBaseTime(vo->sync, vo->basetime.base_stc,
						  vo->basetime.base_pts);
	}

	if (vo->flags & vo_flag_full_display_trick || force_full_disp_trick)
		full_display_trick = 1;

	VDISP_SetSpeed(vo->sync, vo->speed, full_display_trick);

	if (match_mode == PTS_MATCH_ADAPTIVE_FREERUN)
		VDISP_SetMaxQlen(vo->sync, vo->constant_delay);
	else if (match_mode == PTS_MATCH_R2R_FREERUN)
		VDISP_SetR2RNums(vo->sync, vo->buf_threshold);

	logm_info(vo, "vo:%p, sync: %d\n", vo, vo->sync);

	return 0;
}

static int set_pic(struct vo *vo, S_DISPQ_BUF_T *pic, struct vo_write *write)
{
	unsigned long long pts;
	decoded_buffer_t *buf = NULL;

	memset(pic, 0, sizeof(*pic));

	if (write->decoder_priv) {
		buf = vdec_search_decoded_buf(write->decoder_priv);
		if (likely(buf)) {
			pic->pBufferPriv = buf->decoder_priv;
			// copy y,cb bottom address from decoded buf struct
			pic->ui32Y_FrameBaseAddrBot = buf->addr_y_bot;
			pic->ui32C_FrameBaseAddrBot = buf->addr_cb_bot;
		} else {
			logm_warning(vo, "vo:%p, BUG?? %u(%x)\n", vo, write->decoder_priv,
						 write->decoder_priv);
			pic->pBufferPriv = NULL;
		}
	} else
		pic->pBufferPriv = NULL;

	pic->ui32Y_FrameBaseAddr = write->addr_y;
	pic->ui32C_FrameBaseAddr = write->addr_cb;
	pic->ui32Stride = vo->stride;
	pic->FrameFormat = vo->frame_format;

	if (vo->force_framerate_num && vo->force_framerate_den) {
		pic->ui32FrameRateRes = vo->force_framerate_num;
		pic->ui32FrameRateDiv = vo->force_framerate_den;
	} else if (force_framerate_num && force_framerate_den) {
		pic->ui32FrameRateRes = force_framerate_num;
		pic->ui32FrameRateDiv = force_framerate_den;
	} else {
		pic->ui32FrameRateRes = vo->framerate_es_num;
		pic->ui32FrameRateDiv = vo->framerate_es_den;
	}
	pic->bVariableFrameRate = FALSE; // not used

	pic->ui32FrameIdx = 0;
	pic->ui32AspectRatio = 3;
	pic->ui32AddrExtraHdr = write->extra;
	pic->bSVP = svp_display ? svp_display : !!(vo->flags & vo_flag_svp);
	pic->ui32PicWidth = vo->width;
	pic->ui32PicHeight = vo->height;
	pic->ui32H_Offset = write->crop_left << 16 | write->crop_right;
	pic->ui32V_Offset = write->crop_top << 16 | write->crop_bottom;
	switch (write->interlace) {
	case vo_interlace_top_first:
		pic->ui32DisplayInfo = DISPQ_SCAN_TFF;
		break;
	case vo_interlace_bottom_first:
		pic->ui32DisplayInfo = DISPQ_SCAN_BFF;
		break;
	default:
	case vo_interlace_progressive:
		pic->ui32DisplayInfo = DISPQ_SCAN_PROG;
		break;
	}
	pts = write->pts;
	if ((long long)pts != -1LL) {
		do_div(pts, 10);
		pts *= 9;
		do_div(pts, 10000);
		pic->ui32PTS = pts;
	} else
		pic->ui32PTS = VDEC_UNKNOWN_PTS;
	//pic->ui32DTS;
	//pic->ui64TimeStamp;
	pic->ui32UId = (unsigned long)write->priv;
	pic->ui32DisplayPeriod = write->display_period;
	pic->ui32NumRemainingVsync = vo->vsync_xtimes;
	/* b skip mode information */
	if (buf)
		pic->bVariableFrameRate =
				!!(buf->report & DECODED_REPORT_FRAME_RATE_CHANGED);

	pic->ui16ParW = vo->par_w;
	pic->ui16ParH = vo->par_h;

	if (write->flags & vo_picture_freerun)
		pic->bFreerun = 1;

	logm_debug(vo,
			   "vo:%p, "
			   "bpriv:%u,y:%07u,c:%07u, "
			   "%dx%d(%d),ts:%lld,pts:%08x,%d/%dfps, "
			   "par:%ux%u,interlace:%d,priv:%p,written:%d, "
			   "flag:%d\n",
			   vo, write->decoder_priv, write->addr_y, write->addr_cb,
			   vo->width, vo->height, vo->stride, write->pts, pic->ui32PTS,
			   pic->ui32FrameRateRes, pic->ui32FrameRateDiv, vo->par_w,
			   vo->par_h, write->interlace, write->priv, vo->frames_written,
			   write->flags);
	logm_debug(vo, "vo:%p, crop(lrtb):%d,%d,%d,%d, ext:%x vfr:%d \n", vo,
			   write->crop_left, write->crop_right, write->crop_top,
			   write->crop_bottom, write->extra, pic->bVariableFrameRate);

	return 0;
}

static int write_picture(struct vo *vo, struct vo_write *write)
{
	S_DISPQ_BUF_T picture;
	wait_queue_head_t *wait;
	int ret;
	unsigned long flag;

	if (vsync_xtimes >= 0)
		vo->vsync_xtimes = vsync_xtimes;

	/* set pic structure */
	set_pic(vo, &picture, write);

	/* initialize hardware */
	if (unlikely(vo->sync < 0)) {
		mutex_lock(&initialize_lock);
		ret = initialize_locked(vo, &picture);
		mutex_unlock(&initialize_lock);

		if (ret < 0) {
			logm_warning(vo, "vo:%p, initialize failed\n", vo);
			return ret;
		}
	}

	logm_debug(vo, "vo:%p, de_id %d, 1st sync selected\n", vo, vo->de_id);

	/* do we have space on display queue */
	wait = DISP_Q_GetWait(vo->sync);

	vo->flushed = 0;
	logm_debug(vo, "vo:%p, active number %u\n", vo,
			   VDISP_GetDispQLen(vo->sync));

	ret = wait_event_interruptible(*wait, VDISP_GetDispQLen(vo->sync) <
												  vo->queue_size);
	if (ret) {
		logm_debug(vo, "vo:%p, signaled\n", vo);
		return ret;
	}

	if (vo->flushed) {
		logm_debug(vo, "vo:%p, flushed.\n", vo);
		push_info(vo, VO_FCC('D', 'R', 'O', 'P'), (unsigned long)write->priv, 0,
				  1);
		vo->flushed = 0;
		return 0;
	}

	mutex_lock(&vo->flush_lock);

	/* write the picture to display queue */
	VDISP_SendNewFrame(vo->sync, &picture, displayed_callback, vo);

	spin_lock_irqsave(&output_info_lock, flag);
	vo_set_output_info_locked(vo->de_id,
							  vo->width - write->crop_left - write->crop_right,
							  vo->height - write->crop_top - write->crop_bottom,
							  picture.ui32FrameRateRes,
							  picture.ui32FrameRateDiv, picture.ui16ParW,
							  picture.ui16ParH,
							  write->interlace == vo_interlace_progressive);

	vo->frames_written++;

	spin_unlock_irqrestore(&output_info_lock, flag);
	mutex_unlock(&vo->flush_lock);

	return 0;
}

static int add_flags(struct vo *vo, unsigned int flags)
{
	unsigned long f;

	logm_info(vo, "vo:%p, add flags %s\n", vo, vdec_flag_name(flags, vo_flags));

	spin_lock_irqsave(&vo->flags_lock, f);
	vo->flags |= flags;
	spin_unlock_irqrestore(&vo->flags_lock, f);

	logm_info(vo, "vo:%p, result flags %s\n", vo,
			  vdec_flag_name(vo->flags, vo_flags));

	return 0;
}

static int del_flags(struct vo *vo, unsigned int flags)
{
	unsigned long f;

	logm_info(vo, "vo:%p, del flags %s\n", vo, vdec_flag_name(flags, vo_flags));

	spin_lock_irqsave(&vo->flags_lock, f);
	vo->flags &= ~flags;
	spin_unlock_irqrestore(&vo->flags_lock, f);

	logm_info(vo, "vo:%p, result flags %s\n", vo,
			  vdec_flag_name(vo->flags, vo_flags));

	return 0;
}

unsigned int vo_poll(struct vo *vo, struct file *file,
					 struct poll_table_struct *pt)
{
	wait_queue_head_t *wait;
	unsigned int ret = 0;
	int display_queue_num;

	logm_trace(vo, "vo:%p, poll..\n", vo);

	if (unlikely(vo->sync < 0)) {
		logm_trace(vo, "vo:%p, no sync\n", vo);
		return POLLOUT | POLLWRNORM;
	}

	wait = DISP_Q_GetWait(vo->sync);
	display_queue_num = VDISP_GetDispQLen(vo->sync);

	poll_wait(file, &vo->displayed_wait, pt);
	poll_wait(file, wait, pt);

	if (vo->displayed_queue_head != vo->displayed_queue_tail)
		ret |= POLLIN | POLLRDNORM;

	if (display_queue_num < vo->queue_size)
		ret |= POLLOUT | POLLWRNORM;

	logm_trace(vo, "vo:%p, poll.. %x\n", vo, ret);
	return ret;
}

long vo_ioctl(struct vo *vo, unsigned int cmd, unsigned long arg, int from_user)
{
	union {
		struct vo_framebuffer_info fb_info;
		struct vo_basetime basetime;
		struct vo_stc stc;
		unsigned long tile_base;
		int queue_size;
		struct vo_output_info output_info;
		struct vo_write write;
		struct vo_displayed_info info;
		struct vo_output_port out_port;
		int de_id;
		int connect_state;
		unsigned int ts_gap_average;
		unsigned int vsync_xtimes;
		int buf_threshold;
	} a;
	long ret = -ENOIOCTLCMD;
	wait_queue_head_t *wait;

	if (cmd != VO_GET_OUTPUT_INFO && cmd != VO_GET_OUTPUT_INFO2)
		logm_trace(vo, "vo:%p, cmd = %08x (cmd_idx=%d)\n", vo, cmd,
				   _IOC_NR(cmd));

	if (_IOC_TYPE(cmd) != VO_TYPE) {
		logm_warning(vo, "vo:%p, invalid magic. magic=0x%02x\n", vo,
					 _IOC_TYPE(cmd));
		return -ENOIOCTLCMD;
	}
	if (_IOC_DIR(cmd) & _IOC_WRITE) {
		if (from_user) {
			int r;

			r = copy_from_user(&a, (void *)arg, _IOC_SIZE(cmd));
			if (r) {
				logm_error(vo, "vo:%p, copy_from_user failed\n", vo);
				return -EFAULT;
			}
		} else
			memcpy(&a, (void *)arg, _IOC_SIZE(cmd));
	}

	atomic_inc(&vo->calling_ioctl);
	vo->last_ioctl_cmd = cmd;

	switch (cmd) {
	case VO_SET_DE_ID:
		if (arg >= ARRAY_SIZE(output_info)) {
			logm_warning(vo, "vo:%p, unknown de id %ld\n", vo, arg);
			ret = -EINVAL;
			break;
		}

		vo->de_id = arg;

		logm_info(vo, "vo:%p, set de id %d\n", vo, vo->de_id);
		ret = 0;
		break;

	case VO_FLUSH:
		if (vo->sync < 0) {
			logm_debug(vo, "vo:%p, no device while flushing\n", vo);
			ret = 0;
			break;
		}

		mutex_lock(&vo->flush_lock);
		logm_info(vo, "vo:%p, flush\n", vo);
		VDISP_Flush(vo->sync);
		vo->flushed = 1;
		wait = DISP_Q_GetWait(vo->sync);
		mutex_unlock(&vo->flush_lock);

		wake_up(&vo->displayed_wait);
		wake_up(wait);

		ret = 0;
		break;

	case VO_FLUSH_ALL:
		if (vo->sync < 0) {
			logm_debug(vo, "vo:%p, no device while flushing all\n", vo);
			ret = 0;
			break;
		}

		mutex_lock(&vo->flush_lock);
		logm_info(vo, "vo:%p, flush all\n", vo);
		VDISP_Flush_All(vo->sync);
		vo->flushed = 1;
		wait = DISP_Q_GetWait(vo->sync);
		mutex_unlock(&vo->flush_lock);

		wake_up(&vo->displayed_wait);
		wake_up(wait);

		ret = 0;
		break;

	case VO_GET_STC:
		a.stc.stc = TOP_HAL_GetGSTCC();
		a.stc.mask = 0xffffffff;

		logm_debug(vo, "vo:%p, stc %08x\n", vo, a.stc.stc);
		ret = 0;
		break;

	case VO_SET_BASETIME:
		logm_info(vo, "vo:%p, set base stc %08x, pts %08x. STC diff %d(ms)\n",
				  vo, a.basetime.base_stc, a.basetime.base_pts,
				  ((int)a.basetime.base_stc - (int)vo->basetime.base_stc) / 90);
		vo->basetime = a.basetime;
		vo->basetime_cut = 1;

		if (vo->sync >= 0) {
			VDISP_SetBaseTime(vo->sync, vo->basetime.base_stc,
							  vo->basetime.base_pts);
		}
		ret = 0;
		break;

	case VO_SET_DISPLAY_POSITION:
		break;

	case VO_SET_FRAMEBUFFER_INFO:
		vo->width = a.fb_info.width;
		vo->height = a.fb_info.height;
		vo->stride = a.fb_info.stride;

		logm_debug(vo, "vo:%p, set framebuffer info %dx%d %d\n", vo, vo->width,
				   vo->height, vo->stride);
		ret = 0;
		break;

	case VO_SET_FRAMESIZE_CONTAINER:
		vo->container_width = arg >> 16;
		vo->container_height = arg & 0xffff;

		logm_debug(vo, "vo:%p, set framesize container %dx%d\n", vo,
				   vo->container_width, vo->container_height);
		ret = 0;
		break;

	case VO_SET_FRAMESIZE_MAX:
		vo->max_width = arg >> 16;
		vo->max_height = arg & 0xffff;

		logm_debug(vo, "vo:%p, set framesize max %dx%d\n", vo, vo->max_width,
				   vo->max_height);
		ret = 0;
		break;

	case VO_SET_INTERLACE:
		logm_warning(vo, "vo:%p, not supported anymore\n", vo);
		break;

	case VO_SET_COLOR_SUBSAMPLE:
		if (arg == 0x00020002)
			vo->frame_format = DISPQ_FRAME_FORMAT_420;
		else if (arg == 0x00010002)
			vo->frame_format = DISPQ_FRAME_FORMAT_422;
		else if (arg == 0x00010001)
			vo->frame_format = DISPQ_FRAME_FORMAT_444;
		else if (arg == 0xFFFFFFFF)
			vo->frame_format = DISPQ_FRAME_FORMAT_RGB;
		else {
			logm_warning(vo, "vo:%p, not supported subsampling. %ldx%ld\n", vo,
						 arg & 0xffff, arg >> 16);
			break;
		}

		logm_debug(vo, "vo:%p, set color subsample %ldx%ld\n", vo, arg & 0xffff,
				   arg >> 16);
		ret = 0;
		break;

	case VO_SET_FRAMERATE_ES:
		vo->framerate_es_num = arg >> 16;
		vo->framerate_es_den = arg & 0xffff;

		logm_debug(vo, "vo:%p, set es framerate %d/%d\n", vo,
				   vo->framerate_es_num, vo->framerate_es_den);

		ret = 0;
		break;

	case VO_SET_FRAMERATE_CONTAINER:
		vo->framerate_container_num = arg >> 16;
		vo->framerate_container_den = arg & 0xffff;

		logm_debug(vo, "vo:%p, set container framerate %d/%d\n", vo,
				   vo->framerate_container_num, vo->framerate_container_den);

		if (vo->sync >= 0) {
			VDISP_SetFrameRate(vo->sync, vo->framerate_container_num,
							   vo->framerate_container_den);
		}
		ret = 0;
		break;

	case VO_SET_QUEUE_SIZE:
		if (arg < MAX_QUEUE_SIZE) {
			vo->queue_size = arg;
			logm_debug(vo, "vo:%p, set queue size %d\n", vo, vo->queue_size);
			ret = 0;
		} else {
			logm_warning(vo, "vo:%p, too big queue size %d\n", vo, (int)arg);
			ret = -EINVAL;
		}

		break;

	case VO_GET_DISPLAYING_QUEUE_SIZE:
		if (vo->sync >= 0) {
			a.queue_size = VDISP_GetDispQLen(vo->sync);
		} else
			a.queue_size = 0;
		logm_trace(vo, "vo:%p, get displaying queue size %d\n", vo,
				   a.queue_size);
		ret = 0;
		break;

	case VO_GET_DISPLAYED_QUEUE_SIZE: {
		int head, tail;

		head = vo->displayed_queue_head;
		tail = vo->displayed_queue_tail;

		if (head >= tail)
			a.queue_size = head - tail;
		else
			a.queue_size = vo->displayed_queue_size - tail + head;

		logm_trace(vo, "vo:%p, get displayed queue size %d\n", vo,
				   a.queue_size);

		ret = 0;
	} break;

		// to be removed, tentatively leave to avoid error messages from lxvo
	case VO_SET_3D:
		ret = 0;
		break;

	case VO_SET_TILE_BASE:
		break;

	case VO_SET_SPEED:
		vo->speed = arg;
		logm_info(vo, "vo:%p, set speed %lx\n", vo, arg);
		if (vo->sync >= 0) {
			int full_display_trick = 0;
			if (vo->flags & vo_flag_full_display_trick || force_full_disp_trick)
				full_display_trick = 1;

			VDISP_SetSpeed(vo->sync, vo->speed, full_display_trick);
		}
		ret = 0;
		break;

	case VO_GET_OUTPUT_INFO:
	case VO_GET_OUTPUT_INFO2: {
		int fr_num, fr_den;
		int width, height;
		unsigned long flag;

		spin_lock_irqsave(&output_info_lock, flag);
		a.output_info = output_info[vo->de_id].user;
		spin_unlock_irqrestore(&output_info_lock, flag);

		running_info(vo, &fr_num, &fr_den, &width, &height);

		if (!donot_update_info) {
			if (fr_den) {
				a.output_info.framerate_num = fr_num;
				a.output_info.framerate_den = fr_den;
			}

			if (cmd == VO_GET_OUTPUT_INFO2 && width >= 0 && height >= 0) {
				a.output_info.width = width;
				a.output_info.height = height;
			}
		}

		logm_debug(vo_mon, "output info %dx%d(%dx%d) %d/%d, prog%d\n",
				   a.output_info.width, a.output_info.height,
				   a.output_info.par_w, a.output_info.par_h,
				   a.output_info.framerate_num, a.output_info.framerate_den,
				   a.output_info.progressive);

		ret = 0;
	} break;

	case VO_SET_DISPLAY_OFFSET:
		vo->display_offset = arg;
		logm_info(vo, "vo:%p, set display offset %d\n", vo, vo->display_offset);
		if (vo->sync >= 0) {
			logm_noti(vo, "vo:%p, set display offset %d(sync:%d)\n", vo,
					  vo->display_offset, vo->sync);
			VDISP_SetDisplayOffset(vo->sync, vo->display_offset);
		}
		ret = 0;
		break;

	case VO_SET_PAR:
		vo->par_w = arg >> 16;
		vo->par_h = arg & 0xffff;
		logm_info(vo, "vo:%p, set par %dx%d\n", vo, vo->par_w, vo->par_h);

		if (force_par_w > 0 && force_par_h > 0) {
			vo->par_w = force_par_w;
			vo->par_h = force_par_h;
			logm_info(vo, "vo:%p, fixup par %dx%d\n", vo, vo->par_w, vo->par_h);
		}

		if (vo->par_w <= 0 || vo->par_h <= 0) {
			logm_warning(vo, "vo:%p, wrong par %dx%d\n", vo, vo->par_w,
						 vo->par_h);
			vo->par_w = vo->par_h = 1;
		}

		ret = 0;
		break;

	case VO_SET_LOW_LATENCY:
		if (vo->sync >= 0) {
			logm_warning(vo, "vo:%p, we have sync already\n", vo);
			ret = -EINVAL;
			break;
		}
		if (!!arg)
			vo->flags |= FLAG_INTER_LOW_DELAY;
		else
			vo->flags &= ~FLAG_INTER_LOW_DELAY;

#if 0
		/* Disable the force framerate setting */
		/* because of the nVidia issue(SCDCR-4600, SICDTV-10436) */
		if (arg == 2) {
			vo->force_framerate_num = 120;
			vo->force_framerate_den = 1;
		} else {
			vo->force_framerate_num = 60;
			vo->force_framerate_den = 1;
		}
#endif
		logm_debug(vo, "vo:%p, set low delay %ld, flags %08x\n", vo, arg,
				   vo->flags);

		ret = 0;
		break;

	case VO_SET_FREERUN:
		if (!!arg)
			vo->flags |= FLAG_INTER_FREERUN;
		else
			vo->flags &= ~FLAG_INTER_FREERUN;

		logm_info(vo, "vo:%p, set freerun %ld, flags %08x\n", vo, arg,
				  vo->flags);
		if (vo->sync >= 0) {
			PTS_MATCH_MODE_E match_mode;

			if (!!arg)
				match_mode = PTS_MATCH_FREERUN_BASED_SYNC;
			else
				/* change to PTS_ENABLE??? */
				match_mode = PTS_MATCH_ENABLE;
			logm_info(vo, "vo:%p, change output config. %d\n", vo, match_mode);

			VDISP_SetMatchMode(vo->sync, match_mode);
		}

		ret = 0;
		break;

	case VO_SET_CONSTANT_DELAY:
		if (arg > adaptive_queue_max) {
			logm_warning(
					vo,
					"vo:%p, too big adaptive queue size, %ld. limit to %d\n",
					vo, arg, adaptive_queue_max);
			arg = adaptive_queue_max;
		}

		vo->constant_delay = arg;
		logm_info(vo, "vo:%p, set constant delay %d\n", vo, vo->constant_delay);

		if (vo->sync >= 0) {
			VDISP_SetMaxQlen(vo->sync, vo->constant_delay);
		} else {
			logm_info(vo, "vo:%p, no sync.\n", vo);
		}

		ret = 0;
		break;

	case VO_SET_FRAME_DROP_THRESHOLD:
		vo->drop_threshold = arg;
		logm_info(vo, "vo:%p, set frame drop threshold %d\n", vo,
				  vo->drop_threshold);

		ret = 0;
		break;

	case VO_SET_MIRROR_MODE:
		logm_info(vo, "vo:%p, set mirror mode %d\n", vo, !!arg);

		logm_info(vo, "vo:%p, mirroring not supported for this chip.\n", vo);
		ret = -EINVAL;
		break;

	case VO_REPEAT_FRAME:
		/* repeat frames for paused output */
		logm_info(vo, "vo:%p, repeat frames\n", vo);

		VDISP_RepeatFrame(0, (int)arg);
		VDISP_RepeatFrame(1, (int)arg);
		ret = 0;
		break;

	case VO_SET_OUTPUT_PORT: {
		/* debug vdo port connection */
		if (vdo_port != -1) {
			VDISP_SetOutPort(vo->de_id, vdo_port, vdo_port_connect);
		} else {
			char pre_port;

			vo->vdo_port = a.out_port.wid;
			/* set VDO port */
			pre_port = VDISP_SetOutPort(vo->de_id, a.out_port.wid,
										a.out_port.connect);
			logm_info(vo, "vo:%p, set output port %s (%d->%d)\n", vo,
					  a.out_port.connect ? "connect" : "disconnect", vo->de_id,
					  a.out_port.wid);
		}
		ret = 0;
	} break;

	case VO_WRITE_PICTURE:
		ret = write_picture(vo, &a.write);
		break;

	case VO_GET_INFO:
		ret = get_info(vo, &a.info);
		break;

	case VO_GET_FRAMERATE:
		if (vo->sync < 0) {
			logm_warning(vo, "vo:%p, no sync\n", vo);
			ret = -EIO;
			break;
		}

		ret = VDISP_GetRateInfo(vo->sync, &a.info.framerate_num,
								&a.info.framerate_den);
		if (ret == 0) {
			logm_warning(vo, "fail to get framerate from VDISP\n");
			ret = -EINVAL;
		}

		break;

	case VO_SET_STEP:
		logm_info(vo, "vo:%p, set step.\n", vo);
		if (vo->sync < 0) {
			logm_warning(vo, "vo:%p, no sync\n", vo);
			ret = -EIO;
			break;
		}
		VDISP_Step(vo->sync);
		ret = 0;
		break;

	case VO_SET_CLOCK_SOURCE_GSTC:
	case VO_SET_CLOCK_SOURCE_STC:
		if (arg > 0xff) {
			logm_warning(vo, "vo:%p, too big %sstc number. %lu\n", vo,
						 cmd == VO_SET_CLOCK_SOURCE_GSTC ? "g" : "", arg);
			ret = -EINVAL;
			break;
		}
		vo->clock_type = (cmd == VO_SET_CLOCK_SOURCE_GSTC) ?
								 VDISP_CLK_MASK_GSTC :
								 VDISP_CLK_MASK_STC;
		vo->clock_type += arg;
		logm_info(vo, "vo:%p, %sstc clock source %lu. 0x%x\n", vo,
				  cmd == VO_SET_CLOCK_SOURCE_GSTC ? "g" : "", arg,
				  vo->clock_type);
		ret = 0;
		break;

	case VO_SET_CLOCK_SOURCE:
		logm_info(vo, "vo:%p, clock source      %d\n", vo, (int)arg);

		switch (arg) {
		default:
		case vo_clock_gstc0:
			vo->clock_type = VDISP_CLK_GSTC0;
			break;
		case vo_clock_gstc1:
			vo->clock_type = VDISP_CLK_GSTC1;
			break;
		case vo_clock_stc0:
			vo->clock_type = VDISP_CLK_PDEC0;
			break;
		case vo_clock_stc1:
			vo->clock_type = VDISP_CLK_PDEC1;
			break;
		case vo_clock_stc2:
			vo->clock_type = VDISP_CLK_PDEC2;
			break;
		case vo_clock_stc3:
			vo->clock_type = VDISP_CLK_PDEC3;
			break;
		}
		ret = 0;

		break;

	case VO_ADD_FLAGS:
		arg &= 0xffff;
		add_flags(vo, arg);
		ret = 0;
		break;

	case VO_DEL_FLAGS:
		arg &= 0xffff;
		del_flags(vo, arg);
		ret = 0;
		break;

	case VO_GET_CONNECTION_INFO:
		a.connect_state = VDISP_IsConnected(a.de_id);
		ret = 0;
		break;

	case VO_SET_TS_GAP_AVERAGE:
		vo->ts_gap_average = a.ts_gap_average;
		ret = 0;
		break;

	case VO_SET_VSYNC_XTIMES:
		vo->vsync_xtimes = a.vsync_xtimes;
		ret = 0;
		break;

	case VO_SET_BUF_THRESHOLD:
		vo->buf_threshold = a.buf_threshold;
		logm_debug(vo, "vo:%p, set buf threshold:%d\n", vo, vo->buf_threshold);
		ret = 0;
		break;

	default:
		logm_warning(vo, "vo:%p, unknown ioctl %08x\n", vo, cmd);
		break;
	}

	if (ret < 0) {
		logm_warning(vo, "vo:%p, ioctl failed (cmd:%d, ret:%ld)\n", vo,
					 _IOC_NR(cmd), ret);
	}

	atomic_dec(&vo->calling_ioctl);

	if (ret >= 0 && _IOC_DIR(cmd) & _IOC_READ) {
		if (from_user) {
			int r;

			r = copy_to_user((void *)arg, &a, _IOC_SIZE(cmd));
			if (r) {
				logm_error(vo, "vo:%p, copy_to_user failed\n", vo);
				return -EFAULT;
			}
		} else
			memcpy((void *)arg, &a, _IOC_SIZE(cmd));
	}

	if (cmd != VO_GET_OUTPUT_INFO && cmd != VO_GET_OUTPUT_INFO2)
		logm_trace(vo, "vo:%p, cmd = %08x (cmd_idx=%d)\n", vo, cmd,
				   _IOC_NR(cmd));
	return ret;
}

static long ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	vo_t *vo = file->private_data;

	return vo_ioctl(vo, cmd, arg, 1);
}

#ifdef CONFIG_COMPAT
static long compat_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	long ret;

	switch (cmd) {
	case VO_WRITE_PICTURE: {
		struct vo_write arg_struct_vo_write;
		ret = copy_from_user(&arg_struct_vo_write, (void __user *)arg,
							 sizeof(struct vo_write));
		if (ret) {
			return -EINVAL;
		}
		arg_struct_vo_write.priv =
				(void *)(uintptr_t)arg_struct_vo_write.compat_priv;
		ret = copy_to_user((void __user *)arg, &arg_struct_vo_write,
						   sizeof(struct vo_write));
		if (ret) {
			return -EINVAL;
		}
		break;
	}
	default:
		break;
	}

	ret = ioctl(file, cmd, arg);

	return ret;
}
#endif

static unsigned int poll(struct file *file, struct poll_table_struct *pt)
{
	struct vo *vo = file->private_data;

	return vo_poll(vo, file, pt);
}

static struct file_operations vo_fops = {
	.open = open,
	.release = release,
	.unlocked_ioctl = ioctl,
#ifdef CONFIG_COMPAT
	.compat_ioctl = compat_ioctl,
#endif
	.poll = poll,
};

static int probe(struct platform_device *dev)
{
	int ret;

	logm_info(vo, "probe...\n");

	ret = register_chrdev(major, "vo", &vo_fops);
	if (ret < 0) {
		logm_error(vo, "register_chrdev failed\n");
		return ret;
	}
	if (major == 0) {
		major = ret;
		logm_debug(vo, "major %d\n", major);
	}

	vo_proc_root_entry = proc_mkdir("lxvo", NULL);

	DISP_Q_Init();
	VDISP_Init();

	return 0;
}

static int remove(struct platform_device *dev)
{
	logm_info(vo, "remove...\n");

	remove_proc_entry("lxvo", NULL);

	free_irq(VDEC_IRQ_NUM_SYNC, dev);

	unregister_chrdev(major, "vo");

	return 0;
}

static struct platform_driver platform_driver = {
	.probe = probe,
	.remove = remove,
	.driver = {
		   .name = "vo",
		   },
};

static struct platform_device platform_device = {
	.name = "vo",
	.id = -1,
};

int vo_init(void)
{
	int ret;
	static struct class *class = NULL;

	logm_info(vo, "init..\n");

	class = class_create(THIS_MODULE, "vo");
	device_create(class, NULL, MKDEV(major, 0), NULL, "vo");

	ret = platform_device_register(&platform_device);
	if (ret) {
		logm_error(vo, "platform_device_register failed, %d\n", ret);
		return ret;
	}

	ret = platform_driver_register(&platform_driver);
	if (ret) {
		logm_error(vo, "platform_driver_register failed, %d\n", ret);
		return ret;
	}

	return 0;
}

void vo_exit(void)
{
	logm_info(vo, "exit..\n");

	platform_device_unregister(&platform_device);
	platform_driver_unregister(&platform_driver);
}

MODULE_LICENSE("GPL");
//module_init (vo_init);
//module_exit (vo_exit);
