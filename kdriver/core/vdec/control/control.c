/*
 * SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 * Copyright(c) 2020 by LG Electronics Inc.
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

#include <linux/list.h>
#include <linux/mutex.h>
#include <linux/wait.h>
#include <linux/slab.h>

#include "hal/top_dec.h"
#include "hal/mcc.h"
#include "hal/byte_search.h"
#include "hal/top_rc.h"
#include "hal/syntop.h"
#include "log.h"
#include "control.h"
#include "feeder.h"
#include "monitor.h"
#include "decinf.h"
#include "feeddump.h"
#include "debug.h"
#include "proc.h"
#include "helper.h"

extern void control_callback(void *handler, control_dec_result_t *result);

logm_define(control, log_level_warning);
logm_define(vdec_gxref, log_level_warning);
logm_define(vdec_gxdwh, log_level_warning);

DEFINE_MUTEX(control_list_lock);
LIST_HEAD(control_list);
static LIST_HEAD(core_list);
static int control_user;

static DECLARE_BITMAP(control_ids, CONTROL_MAX_ID);
static DEFINE_MUTEX(control_ids_lock);

static int control_get_ch_id(void)
{
	int id;

	mutex_lock(&control_ids_lock);
	id = find_first_zero_bit(control_ids, CONTROL_MAX_ID);
	if (id == CONTROL_MAX_ID) {
		logm_warning(control, "ids are all in used\n");
		mutex_unlock(&control_ids_lock);
		return -1;
	}
	set_bit(id, control_ids);
	mutex_unlock(&control_ids_lock);
	return id;
}

static void clear_displayed_picture(control_t *control)
{
	control_dec_info_t *dec = (control_dec_info_t *)control->dec;
	control_core_info_t *core = (control_core_info_t *)control->core;
	S_DISPCLEARQ_BUF_T clear_q = {};

	while (DISP_CLEAR_Q_Pop(control->oi.clear_q, &clear_q)) {
		int ret;
		dec->frame_idx = clear_q.ui32FrameIdx;
		ret = core->execute(CONTROL_DEC_CLEAR, dec);
		if (ret >= 0) {
			control->frame_cleared = true;
			control->frame_flags[dec->frame_idx]--;
			control->num_of_dq_occupied--;
			if (control->frame_flags[dec->frame_idx] == 0) {
				control->decoded_flags &= ~(1 << dec->frame_idx);
			}
			update_dpb_status(control);
			logm_debug(control, "ch:%d clear %d frame\n", control->id,
					   dec->frame_idx);
		} else {
			logm_warning(control, "ch:%d clear %d frame failed ret:%d\n",
						 control->id, dec->frame_idx, ret);
		}
	}
}

static void _set_scan_mode(control_t *control, VDEC_SCAN_TYPE_T mode)
{
	FEEDDUMP_CMD_T feeddump_cmd = FEED_CMD_INVALID;

	switch (mode) {
	case VDEC_SCAN_ALL:
		feeddump_cmd = FEED_CMD_SCAN_ALL;
		break;
	case VDEC_SCAN_I:
		feeddump_cmd = FEED_CMD_SCAN_I;
		break;
	case VDEC_SCAN_IP:
		feeddump_cmd = FEED_CMD_SKIP_B;
		break;
	case VDEC_SCAN_DISH_TRICK:
		feeddump_cmd = FEED_CMD_SKIP_DISH;
		break;
	default:
		break;
	}

	control->scan_mode = mode;
	feeddump_dump(control->oi.ves, control->id, feeddump_cmd, 0, NULL, 0);
	logm_noti(control, "ch:%d scan mode %d set done\n", control->id, mode);
}

void init_control(void)
{
	/* init hardware */
	top_dec_init();
	mcc_hal_init();
	hwByteSearch_Init();
	syntop_init();

	/* init software */
	if (init_proc() < 0) {
		logm_warning(control, "control proc init failed\n");
	}

	init_monitor();
	init_feeder();
}

void cleanup_control(void)
{
	cleanup_proc();
}

control_t *open_control(control_open_info_t *oi)
{
	control_t *control = NULL;
	control_dec_info_t *dec;
	control_core_info_t *core;
	VDEC_CODEC_T force_codec;
	struct list_head *now;

	if (oi == NULL) {
		logm_warning(control, "open info is null \n");
		goto end;
	}

	control = (control_t *)kzalloc(sizeof(control_t), GFP_KERNEL);
	dec = (control_dec_info_t *)kzalloc(sizeof(control_dec_info_t), GFP_KERNEL);
	if (control == NULL || dec == NULL) {
		logm_warning(control, "instance alloc failed\n");
		goto end;
	}

	init_waitqueue_head(&control->wait_state_change);
	control->id = control_get_ch_id();
	if (control->id < 0) {
		logm_warning(control, "no available id\n");
		goto end;
	}
	memcpy(&control->oi, oi, sizeof(control_open_info_t));

	if (control->oi.config & CONTROL_LIVE_CHANNEL ||
		control->oi.config & CONTROL_USE_PVR) {
		control->ti.order = CONTROL_TIMESTAMP_PTS_ORDER;
		control->use_pts = true;
	}

	force_codec = debug_ctrl_get_value(DEBUG_CTRL_FORCE_CODEC_TYPE);
	if (force_codec != VDEC_CODEC_INVALID) {
		control->oi.codec = force_codec;
	}

	dec->handler = (void *)control;
	dec->handle = control->id;
	dec->oi = &control->oi;
	dec->scan_mode = (control->oi.config & CONTROL_SINGLE_FRM_DEC) ?
							 VDEC_SCAN_I :
							 VDEC_SCAN_ALL;

	list_for_each (now, &core_list) {
		control_core_info_t *c = list_entry(now, control_core_info_t, list);
		if (c->execute && c->execute(CONTROL_DEC_OPEN_CHECK, dec) >= 0) {
			logm_info(control, "ch:%d core %s selected\n", control->id,
					  c->name);
			control->core = (void *)c;
			break;
		}
	}

	control->dec = (void *)dec;

	if (!control->core) {
		logm_warning(control, "ch:%d not support codec:%s \n", control->id,
					 get_codec_name(control->oi.codec));
		kfree(control);
		kfree(dec);
		control = NULL;
		goto end;
	}

	core = (control_core_info_t *)control->core;
	if (core->execute(CONTROL_DEC_OPEN, dec) < 0) {
		logm_warning(control, "ch:%d open failed \n", control->id);
		kfree(control);
		kfree(dec);
		control = NULL;
		goto end;
	}

	control->fi.reset_addr = control->oi.cpb_addr;
	control->fi.write_addr = control->oi.cpb_addr;
	init_valid_frame_info_struct(control);
	control->pi.frame_pack_arrangement = -1;
	control->pi.pic_timing_struct = -1;
	control->di.step_count = debug_ctrl_get_value(DEBUG_CTRL_STEP_COUNT);
	control->di.codec = get_codec_name(control->oi.codec);
	control->popping_dts = CONTROL_UNKNOWN_PTS;
	control->output_empty = true;
	mutex_init(&control->monitor_cb_lock);

	control->state = CONTROL_READY;

	/* ready fifo for dts order timestamp */
	if (kfifo_alloc(&control->ti.fifo,
					sizeof(unsigned long long) * CONTROL_MAX_DPB_SIZE,
					GFP_KERNEL)) {
		logm_warning(control, "ch:%d kfifo alloc failed\n", control->id);
		kfree(control);
		kfree(dec);
		control = NULL;
		goto end;
	}

	if (control->oi.config & CONTROL_USE_PRESCAN) {
		INIT_LIST_HEAD(&control->au_list);
		mutex_init(&control->au_list_lock);
	}

	if (!(control->oi.config & CONTROL_LIVE_CHANNEL) &&
		control->oi.config & CONTROL_DOLBY_VISION &&
		((control->oi.codec == VDEC_CODEC_HEVC) ||
		 (control->oi.codec == VDEC_CODEC_SHVC) ||
		 (control->oi.codec == VDEC_CODEC_H264_HP))) {
		INIT_LIST_HEAD(&control->meta_list);
		mutex_init(&control->meta_list_lock);
	}

	if (control->oi.codec == VDEC_CODEC_HEVC ||
		control->oi.codec == VDEC_CODEC_SHVC) {
		char *aud;

		control->ai.vaddr = kzalloc(CONTROL_AUD_LENTGH, GFP_KERNEL);
		if (!control->ai.vaddr) {
			logm_warning(control, "ch:%d aud info alloc failed\n", control->id);
			kfifo_free(&control->ti.fifo);
			kfree(control);
			kfree(dec);
			control = NULL;
			goto end;
		}
		control->ai.paddr = (phys_addr_t)control->ai.vaddr - VDEC_ROM_OFFSET;
		control->ai.size = CONTROL_AUD_LENTGH;
		aud = control->ai.vaddr;
		aud[3] = 1;
		aud[4] = 0x46;
		aud[5] = 1;
		aud[6] = 0x40;
		logm_info(control,
				  "ch:%d p%x v%p aud %02x%02x%02x%02x %02x%02x%02x%02x\n",
				  control->id, control->ai.paddr, control->ai.vaddr, aud[0],
				  aud[1], aud[2], aud[3], aud[4], aud[5], aud[6], aud[7]);
	}

	control->di.total_played_time = get_jiffies_64();

	/* ready submodules */
	setup_monitor(control);
	ready_feeder(control);

	logm_noti(control,
			  "ch:%d control:%p dec:%p priv:%p ves:%p codec:%s core:%s\n",
			  control->id, control, dec, dec->priv, control->oi.ves,
			  control->di.codec, core->name);

	mutex_lock(&control_list_lock);
	list_add(&control->list, &control_list);
	control_user++;
	mutex_unlock(&control_list_lock);

	feeddump_dump(control->oi.ves, control->id, FEED_CMD_OPEN, 0,
				  (unsigned char *)&control->oi.codec, sizeof(unsigned int));

end:
	return control;
}

static void free_metadata(control_t *control)
{
	control_meta_t *meta_au = NULL, *n = NULL;

	mutex_lock(&control->meta_list_lock);
	list_for_each_entry_safe (meta_au, n, &control->meta_list, node) {
		logm_debug(control, "ch:%d meta_buf %p\n", control->id,
				   meta_au->meta_buf);
		if (meta_au->meta_buf)
			kfree(meta_au->meta_buf);

		list_del(&meta_au->node);
		kfree(meta_au);
	}
	mutex_unlock(&control->meta_list_lock);
}

static void free_nal_list(control_t *control)
{
	if (control->fi.nal_list) {
		ves_free_nal_list(control->oi.ves, control->fi.nal_list);
		control->fi.nal_list = NULL;
	}
}

int close_control(control_t *control)
{
	bool found = false;
	control_dec_info_t *dec;
	control_core_info_t *core;
	control_t *cur;

	if (!control)
		return -1;

	dec = (control_dec_info_t *)control->dec;
	core = (control_core_info_t *)control->core;

	logm_noti(control, "ch:%d close\n", control->id);
	control->state = CONTROL_NULL;
	feeddump_dump(control->oi.ves, control->id, FEED_CMD_CLOSE, 0, NULL, 0);

	if (!(control->oi.config & CONTROL_LIVE_CHANNEL) &&
		control->oi.config & CONTROL_DOLBY_VISION &&
		((control->oi.codec == VDEC_CODEC_HEVC) ||
		 (control->oi.codec == VDEC_CODEC_SHVC) ||
		 (control->oi.codec == VDEC_CODEC_H264_HP))) {
		free_metadata(control);
	}

	free_nal_list(control);

	mutex_lock(&control_ids_lock);
	clear_bit(control->id, control_ids);
	mutex_unlock(&control_ids_lock);

	mutex_lock(&control_list_lock);
	list_for_each_entry (cur, &control_list, list) {
		if (cur == control) {
			found = true;
		}
	}
	if (!found) {
		logm_warning(control, "ch:%d no control in list\n", control->id);
		mutex_unlock(&control_list_lock);
		return -EINVAL;
	}
	list_del(&control->list);
	control_user--;
	mutex_unlock(&control_list_lock);

	core->execute(CONTROL_DEC_CLOSE, dec);

	logm_noti(control, "ch:%d closed\n", control->id);
	if (control->ti.priv) {
		kfree(control->ti.priv);
		control->ti.priv = NULL;
	}
	if (control->oi.codec == VDEC_CODEC_HEVC ||
		control->oi.codec == VDEC_CODEC_SHVC)
		kfree(control->ai.vaddr);
	kfifo_free(&control->ti.fifo);
	kfree(control->dec);
	kfree(control);

	return 0;
}

static void _init_datas(control_t *control)
{
	int i;

	kfifo_reset(&control->ti.fifo);
	control->ti.prev_feed_ts = 0;
	control->remained_data = false;
	control->starved = true;
	control->dpb_full = false;
	control->flushed = true;
	control->output_empty = true;
	control->prev_read_ptr = 0;
	control->prev_feed_ptr = 0;
	control->feed_counter = 0;
	control->feed_start_time = TOP_HAL_GetGSTCC();
	init_valid_frame_info_struct(control);
	control->di.total_displayed_pic = 0;

	/* reset 2pid hfr datas */
	control->stream_wrap[BL_IDX] = false;
	control->prev_dts[BL_IDX] = 0;
	control->stream_wrap[EL_IDX] = false;
	control->prev_dts[EL_IDX] = 0;
	control->popping_dts = CONTROL_UNKNOWN_PTS;

	for (i = 0; i < control->num_of_dpb; i++) {
		// clear decoded but not displayed flags
		if (control->frame_flags[i] == 0)
			control->decoded_flags &= ~(1 << i);
		update_dpb_status(control);
	}
}

int reset_control(control_t *control)
{
	int ret;
	control_dec_info_t *dec;
	control_core_info_t *core;

	if (!control)
		return -1;

	dec = (control_dec_info_t *)control->dec;
	core = (control_core_info_t *)control->core;

	control->fi.reset_addr = control->fi.write_addr;
	control->fi.nal_start_addr = 0;
	control->fi.stream_end_addr = 0;

	logm_noti(control, "ch:%d reset\n", control->id);
	ret = core->execute(CONTROL_DEC_RESET, control->dec);
	if (ret >= 0) {
		_init_datas(control);
		logm_noti(control, "ch:%d reset success\n", control->id);
	} else {
		logm_warning(control, "ch:%d reset failed ret:%d\n", control->id, ret);
	}

	return ret;
}

int start_control(control_t *control)
{
	if (!control || control->state == CONTROL_PLAY)
		return -1;

	logm_noti(control, "ch:%d start\n", control->id);

	/* start monitor */
	if (control->state != CONTROL_PLAY) {
		start_monitor(control, 3);
	}
	control->state = CONTROL_PLAY;

	return 0;
}

int kick_control(control_t *control)
{
	if (!control || control->state == CONTROL_NULL)
		return -1;

	clear_displayed_picture(control);
	kick_feeder(control);

	return 0;
}

int flush_decoder(control_t *control)
{
	int ret;
	control_dec_info_t *dec;
	control_core_info_t *core;

	if (!control)
		return -1;

	if (!(control->oi.config & CONTROL_LIVE_CHANNEL) &&
		control->oi.config & CONTROL_DOLBY_VISION &&
		((control->oi.codec == VDEC_CODEC_HEVC) ||
		 (control->oi.codec == VDEC_CODEC_SHVC) ||
		 (control->oi.codec == VDEC_CODEC_H264_HP))) {
		free_metadata(control);
	}

	dec = (control_dec_info_t *)control->dec;
	core = (control_core_info_t *)control->core;

	control->fi.reset_addr = control->fi.write_addr;
	control->fi.nal_start_addr = 0;
	control->fi.stream_end_addr = 0;
	ret = core->execute(CONTROL_DEC_FLUSH, dec);
	if (ret >= 0) {
		control->eos_wait_counter = 0;
		control->feed_eos = false;
		_init_datas(control);

		logm_noti(control, "ch:%d flush done\n", control->id);
	} else {
		logm_warning(control, "ch:%d flush failed\n", control->id);
	}

	return ret;
}

int flush_control(control_t *control)
{
	int ret;

	ret = flush_decoder(control);

	stop_feeder(control);

	free_nal_list(control);

	feeddump_dump(control->oi.ves, control->id, FEED_CMD_FLUSH, 0, NULL, 0);

	return ret;
}

void stop_control_state(control_t *control)
{
	control->state = CONTROL_STOP;
}

int stop_control(control_t *control)
{
	if (!control)
		return -1;

	logm_noti(control, "ch:%d stop start\n", control->id);

	stop_control_state(control);
	stop_monitor(control);

	logm_noti(control, "ch:%d stop done\n", control->id);

	return 0;
}

int suspend_control(void)
{
	struct list_head *now;

	mutex_lock(&control_list_lock);
	list_for_each (now, &control_list) {
		control_t *control = list_entry(now, control_t, list);
		control_dec_info_t *dec = (control_dec_info_t *)control->dec;
		control_core_info_t *core = (control_core_info_t *)control->core;
		if (control->state == CONTROL_PLAY) {
			logm_noti(control, "ch:%d suspend %s...\n", control->id,
					  core->name);
			stop_control(control);
			flush_control(control);
			core->execute(CONTROL_DEC_SUSPEND, dec);
		}
	}
	mutex_unlock(&control_list_lock);

	if (control_user == 0) {
		list_for_each (now, &core_list) {
			control_core_info_t *c = list_entry(now, control_core_info_t, list);
			logm_noti(control, "suspend %s...\n", c->name);
			c->execute(CONTROL_DEC_SUSPEND, NULL);
		}
	}

	return 0;
}

int resume_control(void)
{
	struct list_head *now;

	if (control_user == 0) {
		list_for_each (now, &core_list) {
			control_core_info_t *c = list_entry(now, control_core_info_t, list);
			logm_noti(control, "resume %s...\n", c->name);
			c->execute(CONTROL_DEC_RESUME, NULL);
		}
	}

	mutex_lock(&control_list_lock);
	list_for_each (now, &control_list) {
		control_t *control = list_entry(now, control_t, list);
		control_dec_info_t *dec = (control_dec_info_t *)control->dec;
		control_core_info_t *core = (control_core_info_t *)control->core;
		if (control->state == CONTROL_STOP) {
			logm_noti(control, "ch:%d resume %s...\n", control->id, core->name);
			core->execute(CONTROL_DEC_RESUME, dec);
			start_control(control);
			kick_feeder(control);
		}
	}
	mutex_unlock(&control_list_lock);
	return 0;
}

void control_set_scan_mode(control_t *control, VDEC_SCAN_TYPE_T mode)
{
	if (!control)
		return;

	if (control->state == CONTROL_NULL) {
		logm_warning(control, "ch:%d invalid state\n", control->id);
	}

	_set_scan_mode(control, mode);
}

void control_set_max_temporal_id(control_t *control, int max_temporal_id)
{
	if (!control)
		return;

	if (control->state == CONTROL_NULL) {
		logm_warning(control, "ch:%d invalid state\n", control->id);
	}

	control->oi.max_temporal_id = max_temporal_id;
}

int control_register_core(const char *name, control_dec_execute execute)
{
	int ret;
	control_core_info_t *core;
	struct list_head *now;
	control_dec_info_t dec = {
		NULL,
	};

	if (name == NULL || execute == NULL) {
		logm_error(control, "null param %s %p\n", name, execute);
		return -EINVAL;
	}

	/* check its already registered one */
	list_for_each (now, &core_list) {
		control_core_info_t *c = list_entry(now, control_core_info_t, list);
		if (!strcmp(c->name, name)) {
			logm_warning(control, "already registered core %s\n", name);
			return -EEXIST;
		}
	}

	/* make new core structure */
	core = kzalloc(sizeof(control_core_info_t), GFP_KERNEL);
	if (!core) {
		logm_error(control, "no mem for core %s\n", name);
		return -ENOMEM;
	}

	core->name = name;
	core->execute = execute;
	list_add(&core->list, &core_list);

	dec.cb = control_callback;

	ret = core->execute(CONTROL_DEC_INIT, &dec);
	return ret;
}
EXPORT_SYMBOL(control_register_core);

int control_unregister_core(const char *name)
{
	int ret;
	control_core_info_t *core = NULL;
	struct list_head *now;

	if (name == NULL) {
		logm_error(control, "null param\n");
		return -EINVAL;
	}

	list_for_each (now, &core_list) {
		control_core_info_t *c = list_entry(now, control_core_info_t, list);
		if (!strcmp(c->name, name)) {
			core = c;
			break;
		}
	}

	if (!core) {
		logm_error(control, "unknown core %s\n", name);
		return -ENODEV;
	}

	ret = core->execute(CONTROL_DEC_DEINIT, NULL);
	if (ret < 0) {
		logm_error(control, "%s deinit failed ret:%d \n", name, ret);
		return ret;
	}

	list_del(&core->list);
	kfree(core);
	return ret;
}
EXPORT_SYMBOL(control_unregister_core);
