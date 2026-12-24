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

#include <linux/slab.h>
#include <linux/workqueue.h>
#include <linux/list.h>
#include <linux/kernel.h>
#include <linux/module.h>

#include "log.h"
#include "hal/vdec_base.h"
#include "hal/top_rc.h"
#include "control.h"
#include "decinf.h"
#include "feeder.h"
#include "decoded_q.h"
#include "feeddump.h"
#include "helper.h"
#include "debug.h"

logm_define(feeder, log_level_warning);

enum _FEED_STATUS {
	FEED_STATUS_NONE,
	FEED_STATUS_DONE,
	FEED_STATUS_DISCARD,
	FEED_STATUS_DEFAULT,
};
typedef enum _FEED_STATUS FEED_STATUS_T;

static struct workqueue_struct *checker_wq;
static struct workqueue_struct *feeder_wq;

static int drop_au_count = -1;
module_param(drop_au_count, int, 0644);

static bool _need_new_input(control_t *control)
{
	if (control->dpb_full && !control->flushed) {
		return false;
	}
	if ((control->remained_data && !control->starved) || control->skip_input ||
		control->feed_eos) {
		return false;
	}

	return true;
}

static FEED_STATUS_T __prepare_feed_eos(control_t *control, control_au_t *au,
										ves_au_t *ves_au)
{
	if (control->oi.config & CONTROL_LIVE_CHANNEL) {
		/* live doesn't use eos typed au
           handle error exception */
		logm_warning(feeder, "ch:%d live has eos au, discard it (0x%08X:%d)\n",
					 control->id, ves_au->start_addr, ves_au->size);
		ves_auib_consume_one_au(control->oi.ves);
		/* has update size ? */
		if (ves_au->start_addr == 0 || ves_au->size == 0) {
			return FEED_STATUS_DISCARD;
		} else {
			if (au->start == 0)
				au->start = ves_au->start_addr;
			au->size += ves_au->size;
			return FEED_STATUS_DONE;
		}
	} else {
		// feed dummy au
		logm_noti(feeder, "ch:%d feed eos au \n", control->id);
		au->eos = true;
		control->feed_eos = true;
		ves_auib_consume_one_au(control->oi.ves);

		feeddump_dump(control->oi.ves, control->id, FEED_CMD_EOS, 0, NULL, 0);

		return FEED_STATUS_DONE;
	}
}

static void ___dump_sixteen_bytes(control_t *control, control_au_t *au)
{
	char tmp[64];
	int i;
	unsigned long cpb_base;
	unsigned char *cpb_base_virt;
	int cpb_size;

	cpb_base = control->oi.ves->cpb.base;
	cpb_size = control->oi.ves->cpb.size;
	cpb_base_virt = control->oi.ves->cpb.virt_base;

	if (cpb_size == 0 || cpb_base_virt == NULL)
		return;

	for (i = 0; i < 16; i++) {
		int offset;

		offset = au->start - cpb_base;
		sprintf(tmp + i * 3, "%02X ", cpb_base_virt[(offset + i) % cpb_size]);
	}

	logm_user(feeder, 3, "ch:%d %08X(%06d): %s\n", control->id, au->start,
			  au->size, tmp);
}

static FEED_STATUS_T __prepare_feed_default(control_t *control,
											control_au_t *au, ves_au_t *ves_au)
{
	long long ts;
	unsigned int start_offset;
	unsigned int end_offset;

	if (au->start == 0)
		au->start = ves_au->start_addr;
	au->size += ves_au->size;
	au->nal_list = ves_au->nal_list;

	control->di.feed_count++;

	start_offset = au->start - au->ves->cpb.base;
	end_offset = ves_au->end_addr - au->ves->cpb.base;

	if (control->use_pts) {
		ts = ves_au->pts;
		memcpy(au->priv + 4, &ves_au->pts, sizeof(unsigned long long));
		logm_debug(
				feeder,
				"ch:%d Feed AU Success START:%8X(%7X) - END:%8X(%7X) SIZE:%7d(%5X) TYPE:%d DTS:%9u PTS:%9llu VES:%d count:%d\n",
				control->id, au->start, start_offset, ves_au->end_addr,
				end_offset, au->size, au->size, ves_au->type, ves_au->dts,
				ves_au->pts, au->ves->id, control->di.feed_count);
	} else {
		ts = ves_au->timestamp;
		memcpy(au->priv + 4, &ves_au->timestamp, sizeof(unsigned long long));
		logm_debug(
				feeder,
				"ch:%d Feed AU Success START:%8X(%7X) - END:%8X(%7X) SIZE:%7d(%5X) TYPE:%d TS:%9lld last:%d count:%d\n",
				control->id, au->start, start_offset, ves_au->end_addr,
				end_offset, au->size, au->size, ves_au->type, ves_au->timestamp,
				ves_au->last_nal, control->di.feed_count);
	}

	___dump_sixteen_bytes(control, au);

	if (control->feed_counter == 0) {
		control->feed_start_time = TOP_HAL_GetGSTCC();
	}
	control->feed_counter++;
	if (!control->prev_read_ptr)
		control->prev_read_ptr = au->start;

	control->last_feed_ptr = ves_au->end_addr;
	control->dec_retry_counter = 0;

	if ((control->oi.codec == VDEC_CODEC_HEVC ||
		 control->oi.codec == VDEC_CODEC_SHVC) &&
		ves_au->last_nal)
		control->last_nal_fed = true;

	/* decide timestamp order */
	/* only consider in normal play mode (without trick mode) */
	/* mpeg-4 packed, some h264 field au has -1 timestamp */
	if (unlikely(control->ti.order != CONTROL_TIMESTAMP_PTS_ORDER) &&
		likely(control->scan_mode == VDEC_SCAN_ALL) && ts >= 0) {
		if (ts < control->ti.prev_feed_ts) {
			logm_noti(feeder, "ch:%d ts reversed, pts order decided\n",
					  control->id);
			control->ti.order = CONTROL_TIMESTAMP_PTS_ORDER;
		} else {
			control->ti.order = CONTROL_TIMESTAMP_DTS_ORDER;
		}

		control->ti.prev_feed_ts = ts;
	}

	logm_user(feeder, log_level_trace_ts,
			  "ch:%d ts order:%d cur:%lld prev:%lld\n", control->id,
			  control->ti.order, ts, control->ti.prev_feed_ts);

	control->di.consumed_au++;
	control->di.total_consumed_au++;

	ves_auib_consume_one_au(au->ves);
	if (control->oi.config & CONTROL_HFR_2PID)
		ves_cpb_update_rptr(au->ves, ves_au->end_addr);

	return FEED_STATUS_DEFAULT;
}

static bool ____initial_2pid_hfr_process(control_t *control,
										 unsigned int base_dts)
{
	/* pop every el au which has less dts than bl's first dts */
	while (ves_auib_num_active(control->oi.ves2)) {
		ves_au_t ves_au_el = {
			0,
		};
		ves_auib_pop(control->oi.ves2, &ves_au_el);
		if (ves_au_el.dts < base_dts) {
			logm_debug(feeder, "ch:%d discard dts:%9u less than base dts\n",
					   control->id, ves_au_el.dts);
			ves_auib_consume_one_au(control->oi.ves2);
			ves_cpb_update_rptr(control->oi.ves2, ves_au_el.end_addr);
		} else {
			logm_info(feeder,
					  "ch:%d initial 2pid hfr process done bl:%9u el:%9u\n",
					  control->id, base_dts, ves_au_el.dts);
			return true;
		}
	}
	return false;
}

static bool ____wraparound_in_progress(control_t *control, unsigned int cur_dts,
									   unsigned int opp_dts,
									   unsigned int chk_idx,
									   unsigned int opp_idx)
{
	if (cur_dts < control->prev_dts[chk_idx])
		control->stream_wrap[chk_idx] = true;

	if (control->stream_wrap[chk_idx] && opp_dts < control->prev_dts[opp_idx])
		control->stream_wrap[chk_idx] = false;

	return control->stream_wrap[chk_idx];
}

static void ____ves_au_cpy(control_t *control, control_au_t *au,
						   unsigned int idx, ves_au_t *dst, ves_au_t *src)
{
	au->ves = (idx == BL_IDX) ? control->oi.ves : control->oi.ves2;
	memcpy(dst, &src[idx], sizeof(ves_au_t));
	control->popping_dts = src[idx].dts;
}

static bool ___process_2pid_hfr(control_t *control, control_au_t *au,
								ves_au_t *ves_au)
{
	ves_au_t ves_au_cand[2] = { {
										0,
								},
								{
										0,
								} };

	if (ves_auib_num_active(control->oi.ves))
		ves_auib_pop(control->oi.ves, &ves_au_cand[BL_IDX]);
	if (ves_auib_num_active(control->oi.ves2))
		ves_auib_pop(control->oi.ves2, &ves_au_cand[EL_IDX]);

	/* process when both auib has au because of async input */
	if (ves_au_cand[BL_IDX].start_addr != 0 &&
		ves_au_cand[EL_IDX].start_addr != 0) {
		/* 1. initial process to workaround */
		if (!control->initial_2pid_hfr_processed) {
			if (____initial_2pid_hfr_process(control,
											 ves_au_cand[BL_IDX].dts)) {
				control->initial_2pid_hfr_processed = true;
				goto get_bl;
			} else
				return false;
		}

		logm_debug(feeder, "ch:%d DTS popping:%9u bl:%9u el:%9u\n", control->id,
				   control->popping_dts, ves_au_cand[BL_IDX].dts,
				   ves_au_cand[EL_IDX].dts);

		/* 2. continue pop au which has same dts with prev fed au */
		if (ves_au_cand[BL_IDX].dts == control->popping_dts)
			goto get_bl;
		else if (ves_au_cand[EL_IDX].dts == control->popping_dts)
			goto get_el;
		else
			control->popping_dts = CONTROL_UNKNOWN_PTS;

		/* 3. check stream wrapped */
		/* bl stream wrap around in progress -> choose el until el stream wrap */
		if (____wraparound_in_progress(control, ves_au_cand[BL_IDX].dts,
									   ves_au_cand[EL_IDX].dts, BL_IDX, EL_IDX))
			goto get_el;

		/* el stream wrap around in progress -> choose bl until bl stream wrap */
		if (____wraparound_in_progress(control, ves_au_cand[EL_IDX].dts,
									   ves_au_cand[BL_IDX].dts, EL_IDX, BL_IDX))
			goto get_bl;

		control->prev_dts[BL_IDX] = ves_au_cand[BL_IDX].dts;
		control->prev_dts[EL_IDX] = ves_au_cand[EL_IDX].dts;

		/* 4. get less dts au */
		if (ves_au_cand[BL_IDX].dts < ves_au_cand[EL_IDX].dts)
			goto get_bl;
		else
			goto get_el;
	}

	return false;

get_bl:
	____ves_au_cpy(control, au, BL_IDX, ves_au, ves_au_cand);
	return true;

get_el:
	____ves_au_cpy(control, au, EL_IDX, ves_au, ves_au_cand);
	return true;
}

static bool __prepare_ves_au(control_t *control, control_au_t *au,
							 ves_au_t *ves_au)
{
	if (control->oi.config & CONTROL_HFR_2PID) {
		return ___process_2pid_hfr(control, au, ves_au);
	} else {
		au->ves = control->oi.ves;
		return ves_auib_pop(control->oi.ves, ves_au);
	}
}

static bool __process_prescan_au(control_t *control, ves_au_t *ves_au)
{
	// 1. Add au_info into the list.
	// 2. after decoding done, find au_info from the list
	// 3. add au_info into the decoded_info
	control_au_t *new = NULL;
	uint32_t cpb_base;

	new = kcalloc(sizeof(control_au_t), 1, GFP_KERNEL);
	if (!new) {
		logm_error(feeder, "ch:%d kmalloc failed\n", control->id);
		return false;
	}
	INIT_LIST_HEAD(&new->node);

	cpb_base = control->oi.ves->cpb.base;

	new->start = ves_au->start_addr - cpb_base;
	new->end = ves_au->end_addr - cpb_base;
	new->size = ves_au->size;
	new->ts = ves_au->pts;
	new->error = 0;

	/* need for avs+ transcoding */
	switch (ves_au->type) {
	case VES_AU_HEADER:
		new->type = LX_VAU_SEQH;
		break;
	case VES_AU_EOS:
		new->type = LX_VAU_SEQE;
		break;
	case VES_AU_DATA:
	default:
		new->type = LX_VAU_DATA;
		break;
	}

	logm_debug(
			feeder,
			"ch:%d [ADD] au info 0x%08x 0x%08x, size 0x%08x, timestamp %lld \n",
			control->id, new->start, new->end, new->size, new->ts);
	list_add_tail(&new->node, &control->au_list);

	return true;
}

static bool _prepare_feed(control_t *control, control_au_t *au)
{
	ves_au_t ves_au = {
		0,
	};

	if (control->last_nal_fed) {
		au->start = control->ai.paddr;
		au->size = control->ai.size;
		control->last_feed_ptr = au->start + au->size;
		logm_debug(feeder, "ch:%d feed aud start:%x sz:%d\n", control->id,
				   au->start, au->size);
		return true;
	}

	if (__prepare_ves_au(control, au, &ves_au)) {
		FEED_STATUS_T status = FEED_STATUS_NONE;

		if (control->oi.config & CONTROL_USE_PRESCAN) {
			if (!__process_prescan_au(control, &ves_au))
				return false;
		}

		switch (ves_au.type) {
		case VES_AU_EOS:
			status = __prepare_feed_eos(control, au, &ves_au);
			break;
		case VES_AU_HEADER:
		default: /* fall-through */
			status = __prepare_feed_default(control, au, &ves_au);
			break;
		}

		if (status == FEED_STATUS_DISCARD)
			return false;
		else if (status == FEED_STATUS_DONE)
			return true;
		else if (status == FEED_STATUS_DEFAULT) {
			if (control->di.feed_count == drop_au_count)
				return true;
			if (control->use_pts) {
				feeddump_dump(au->ves, control->id, FEED_TIMESTAMP, 0,
							  (unsigned char *)&ves_au.pts, sizeof(ves_au.pts));
			} else {
				feeddump_dump(au->ves, control->id, FEED_TIMESTAMP, 0,
							  (unsigned char *)&ves_au.timestamp,
							  sizeof(ves_au.timestamp));
			}
			feeddump_dump(au->ves, control->id, FEED_DATA, au->start, NULL,
						  au->size);
			control->di.accumulated_au_size += au->size;
			return true;
		}
	}
	return false;
}

static void _turn_off_flags(control_t *control)
{
	logm_trace(
			feeder,
			"ch:%d decoding start remained:%d empty:(i:%d o:%d) flush:%d full:%d fs:%d cl:%d si:%d lf:%d feed_eos:%d\n",
			control->id, control->remained_data, control->starved,
			control->output_empty, control->flushed, control->dpb_full,
			control->force_schedule, control->frame_cleared,
			control->skip_input, control->last_nal_fed, control->feed_eos);

	/* below flags has to be single-used */
	control->flushed = false;
	control->dpb_full = false;
	control->force_schedule = false;
	control->frame_cleared = false;
	control->skip_input = false;
}

static void feeder_main(control_t *control)
{
	bool need_input;
	bool decode = true;
	control_au_t au = {
		0,
	};

	if (control->di.step_count == 0) {
		stop_control_state(control);
		logm_info(feeder, "ch:%d stop feed & decode for the zero step count\n",
				  control->id);
		return;
	}

	au.ves = control->oi.ves;
	need_input = _need_new_input(control);
	if (need_input) {
		unsigned int size = sizeof(unsigned long long);
		/* destroy exist private data b4 feed new one */
		if (control->ti.priv) {
			kfree(control->ti.priv);
			control->ti.priv = NULL;
		}
		/* malloc for new one */
		control->ti.priv = kmalloc(size + sizeof(unsigned int), GFP_KERNEL);
		if (!control->ti.priv) {
			logm_error(feeder, "ch:%d kmalloc for private failed \n",
					   control->id);
			return;
		}
		memcpy(control->ti.priv, &size, sizeof(unsigned int));
		au.priv = control->ti.priv;

		if (_prepare_feed(control, &au)) {
			int error_flag = 0;
			/* ci issue work-around ? */
			if (!(control->oi.config & CONTROL_HFR_2PID) &&
				control->oi.config & CONTROL_LIVE_CHANNEL) {
				if (control->prev_feed_ptr != 0 &&
					control->prev_feed_ptr != au.start) {
					logm_noti(
							feeder,
							"ch:%d stream discontinuity detected [0x%08X, 0x%08X] \n",
							control->id, control->prev_feed_ptr, au.start);
					flush_decoder(control);
				}
			}

			/* VDU_FeedAu start */
			if (control->fi.stream_end_addr != 0) {
				logm_warning(feeder, "ch:%d pre-stream data remained\n",
							 control->id);
				error_flag = 1;
				goto next_point;
			}

			if ((!control->last_nal_fed &&
				 !(control->oi.config & CONTROL_HFR_2PID) &&
				 (au.start < control->oi.cpb_addr ||
				  control->oi.cpb_addr + control->oi.cpb_size <= au.start)) ||
				au.size == 0) {
				if (au.eos) {
					control->fi.stream_end_addr = control->fi.write_addr;
					control->fi.es_addr = control->fi.stream_end_addr;
					control->fi.es_size = 0;
					logm_noti(feeder, "ch:%d feed end of stream\n",
							  control->id);
				} else {
					logm_warning(feeder, "ch:%d invalid au(0x%08X+0x%08X)\n",
								 control->id, au.start, au.size);
					error_flag = 1;
				}
				goto next_point;
			}

			if (control->di.feed_count == drop_au_count) {
				error_flag = 1;
				goto next_point;
			}

			/* update feed info */
			control->fi.write_addr = au.start + au.size;
			/* for cpb wraparound */
			if (!control->last_nal_fed &&
				control->fi.write_addr >=
						control->oi.cpb_addr + control->oi.cpb_size) {
				control->fi.write_addr -= control->oi.cpb_size;
			}
			control->fi.es_addr = au.start;
			control->fi.es_size = au.size;
			control->fi.priv = au.priv;
			if (control->fi.nal_list) {
				ves_free_nal_list(control->oi.ves, control->fi.nal_list);
			}
			control->fi.nal_list = au.nal_list;
			logm_trace(feeder, "ch:%d feed 0x%08X/0x%08X\n", control->id,
					   au.start, au.size);
		next_point:
			if (error_flag == 0) {
				if (!control->last_nal_fed &&
					au.start + au.size >=
							control->oi.cpb_addr + control->oi.cpb_size)
					control->prev_feed_ptr =
							au.start + au.size - control->oi.cpb_size;
				else
					control->prev_feed_ptr = au.start + au.size;
				control->starved = false;
			} else {
				decode = false;
			}
		} else {
			decode = false;
		}
	}

	if (decode) {
		int ret = 0;
		control_dec_info_t *dec = (control_dec_info_t *)control->dec;
		control_core_info_t *core = (control_core_info_t *)control->core;

		_turn_off_flags(control);
		/* VDU_StartDecoding start */
		dec->stream_end_addr = control->fi.stream_end_addr;
		if (control->fi.stream_end_addr != 0) {
			logm_noti(feeder, "ch:%d end of stream 0x%08X\n", control->id,
					  control->fi.stream_end_addr);
			control->fi.stream_end_addr = 0;
		}

		dec->write_addr = control->fi.write_addr;
		dec->priv_data = control->fi.priv;

		if (control->scan_mode != VDEC_SCAN_ALL ||
			control->vi.num_of_search == 0) {
			if (control->scan_mode == VDEC_SCAN_DISH_TRICK) {
				dec->scan_mode = VDEC_SCAN_I;
			} else {
				dec->scan_mode = control->scan_mode;
			}
			control->vi.num_of_search = 0;
		} else {
			dec->scan_mode =
					(control->vi.num_of_search <= control->vi.valid_threshold) ?
							VDEC_SCAN_REFERENCED :
							VDEC_SCAN_FIRST_I;
			logm_info(feeder, "ch:%d decode only %s frames\n", control->id,
					  (dec->scan_mode == VDEC_SCAN_FIRST_I) ? "I" : "IP");
		}

		dec->es_addr = control->fi.es_addr;
		dec->es_size = control->fi.es_size;

		if (au.start != 0 && au.start == control->ai.paddr) {
			dec->cpb_paddr = control->ai.paddr;
			dec->cpb_size = control->ai.size;
			control->last_nal_fed = false;
		} else {
			dec->cpb_paddr = au.ves->cpb.base;
			dec->cpb_size = au.ves->cpb.size;
		}
		dec->nal_list = control->fi.nal_list;

		if (control->di.step_count > 0) {
			ret = core->execute(CONTROL_DEC_DECODE, dec);
			control->di.step_count--;
		} else /* negative */
		{
			ret = core->execute(CONTROL_DEC_DECODE, dec);
		}

		logm_trace(feeder, "ch:%d end decode(ret:%d)\n", control->id, ret);
		if (ret < 0) {
			logm_warning(feeder, "ch:%d decoding failed ret:%d \n", control->id,
						 ret);
			if (control->feed_eos) {
				control->eos_wait_counter++;
				if (control->eos_wait_counter > control->num_of_dpb) {
					if (control->oi.decoded_q) {
						decoded_buffer_t dec_buf = {
							0,
						};
						dec_buf.report = DECODED_REPORT_EOS;
						logm_noti(feeder, "ch:%d send eos by timeout \n",
								  control->id);
						decoded_q_push(control->oi.decoded_q, &dec_buf);
					}
				}
			}
		}
	}

	/* activate kicker */
	kick_feeder(control);
}

static void feeder_ws(struct work_struct *work)
{
	control_t *control = container_of(work, control_t, feed_work);

	if (control->state != CONTROL_PLAY) {
		logm_debug(feeder, "ch:%d not play state:%d rest..\n", control->id,
				   control->state);
		return;
	}
	control->running = true;
	feeder_main(control);
	control->running = false;
}

static bool check_instance(control_t *control)
{
	int ret;
	bool no_input = false;
	control_dec_info_t *dec = (control_dec_info_t *)control->dec;
	control_core_info_t *core = (control_core_info_t *)control->core;

	if (control->dec_status == CONTROL_DECODER_SEQ_INIT_FAILED) {
		logm_trace(feeder, "ch:%d not support sequence\n", control->id);
		return false;
	}
	/* check feeder */
	if (control->running) {
		logm_trace(feeder, "ch:%d already running\n", control->id);
		return false;
	}

	/* check core state */
	ret = core->execute(CONTROL_DEC_CHECK, dec);
	if (ret < 0) {
		logm_trace(feeder, "ch:%d core status not ok ret:%d \n", control->id,
				   ret);
		return false;
	}

	/* check source */
	if ((control->remained_data && !control->starved) ||
		(control->dpb_full && !control->flushed) || control->feed_eos) {
		logm_trace(
				feeder,
				"ch:%d will decode without new input rem:%d emp:%d full:%d eos:%d \n",
				control->id, control->remained_data, control->starved,
				control->dpb_full, control->feed_eos);
	} else if (control->oi.config & CONTROL_HFR_2PID) {
		/* initial condition: wait until bl auib ready */
		if (control->num_of_dpb == 0 && !ves_auib_num_active(control->oi.ves))
			no_input = true;
		/* after initialized, check both auib */
		else if (control->num_of_dpb > 0 &&
				 !ves_auib_num_active(control->oi.ves) &&
				 !ves_auib_num_active(control->oi.ves2))
			no_input = true;
	} else if (!ves_auib_num_active(control->oi.ves)) {
		if (!(control->oi.config & CONTROL_NO_DELAY) &&
			!(control->oi.config & CONTROL_LIVE_CHANNEL) &&
			!control->dpb_full && !control->feed_eos &&
			control->di.total_displayed_pic >= control->num_of_dpb) {
			logm_warning(feeder,
						 "ch:%d input underrun.. (dq=%d, out_total=%d)\n",
						 control->id, control->num_of_dq_occupied,
						 control->di.displayed_pic);
		}
		no_input = true;
	}

	/* check destination */
	if (control->num_of_dpb > 0 && control->oi.decoded_q) {
		unsigned int num_of_decoded_q;
		unsigned int max_decoded_q_size;
		num_of_decoded_q = decoded_q_size(control->oi.decoded_q);
		max_decoded_q_size = decoded_q_max_size(control->oi.decoded_q);
		if (max_decoded_q_size <= num_of_decoded_q) {
			logm_trace(feeder, "ch:%d decoded q full %d/%d \n", control->id,
					   num_of_decoded_q, max_decoded_q_size);
			return false;
		}
		if (control->dpb_full && !control->frame_cleared) {
			logm_trace(feeder, "ch:%d dpb full.. force_schedule? %d\n",
					   control->id, control->force_schedule);
			if (control->force_schedule)
				return true;
			else
				return false;
		}
	}

	if (control->flushed && no_input) {
		logm_trace(feeder,
				   "ch:%d do not decode b4 get new input after flushed\n",
				   control->id);
		return false;
	} else if (!no_input || control->last_nal_fed)
		return true;
	else if (!control->output_empty) {
		logm_trace(feeder, "ch:%d output not empty\n", control->id);
		control->skip_input = true;
		return true;
	} else
		return false;
}

static void start_feeder(control_t *control)
{
	queue_work(feeder_wq, &control->feed_work);
}

static void checker_ws(struct work_struct *work)
{
	control_t *control = container_of(work, control_t, check_work);

	if (control->state != CONTROL_PLAY) {
		return;
	}
	if (unlikely(control->di.total_displayed_pic == 0) &&
		control->ti.order == CONTROL_TIMESTAMP_DTS_ORDER) {
		control->ti.ts_gap_average_in_nano_tick =
				ves_get_ts_gap_average(control->oi.ves);
	}
	if (check_instance(control)) {
		start_feeder(control);
	}
}

void init_feeder(void)
{
	checker_wq = alloc_workqueue("checker", CONTROL_WQ_TYPE, 0);
	feeder_wq = alloc_workqueue("feeder", CONTROL_WQ_TYPE, 0);
	BUG_ON(!feeder_wq || !checker_wq);
}

void ready_feeder(control_t *control)
{
	INIT_WORK(&control->check_work, checker_ws);
	INIT_WORK(&control->feed_work, feeder_ws);
}

void kick_feeder(control_t *control)
{
	queue_work(checker_wq, &control->check_work);
}

void stop_feeder(control_t *control)
{
	flush_work(&control->check_work);
	logm_noti(feeder, "ch:%d check work stop done\n", control->id);
	flush_work(&control->feed_work);
	logm_noti(feeder, "ch:%d feed work stop done\n", control->id);
}
