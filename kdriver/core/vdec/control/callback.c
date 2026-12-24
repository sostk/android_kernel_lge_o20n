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

#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/wait.h>
#include <linux/slab.h>
#include <linux/sched.h>

#include "hal/top_rc.h"
#include "log.h"
#include "control.h"
#include "decinf.h"
#include "helper.h"

struct hx_pic_struct {
	bool top_field_first;
	bool repeat_first_field;
	CONTROL_DISPLAY_SCAN_TYPE_T scan_type;
};
typedef struct hx_pic_struct hx_pic_struct_t;

static int control_not_support_test;
module_param(control_not_support_test, int, 0644);

static long long __parse_private_ts(void *addr, unsigned int size)
{
	long long ts = 0;
	unsigned char *cur = (unsigned char *)addr;
	unsigned char *end = (unsigned char *)addr + size;
	logm_user(control, log_level_trace_ts, "%p %p total size %d\n", cur, end,
			  size);
	do {
		unsigned int cur_size;
		cur_size = *(unsigned int *)cur;
		cur += 4;
		memcpy(&ts, cur, cur_size);
		cur += cur_size;
		logm_user(control, log_level_trace_ts, "size :%d data %lld\n", cur_size,
				  ts);
	} while (cur < end && (ts == CONTROL_UNKNOWN_PTS || ts < 0));

	logm_user(control, log_level_trace_ts, "ts %lld\n", ts);

	return ts;
}

static void _save_ts(control_t *control, control_dec_result_t *result)
{
	if (control->prev_read_ptr == 0 || result->read_ptr == 0) {
		return;
	}

	if (result->fi.dec_ts_private.size > 0 && result->decoded_idx >= 0) {
		long long ts = __parse_private_ts(result->fi.dec_ts_private.addr,
										  result->fi.dec_ts_private.size);
		kfifo_in(&control->ti.fifo, &ts, sizeof(long long));
		logm_user(control, log_level_trace_ts, "ch:%d fifo in:%lld len:%zu\n",
				  control->id, ts,
				  kfifo_len(&control->ti.fifo) / sizeof(long long));
		control->decoded_flags |= (1 << result->decoded_idx);
		update_dpb_status(control);
	}
}

static void _check_remain_data(control_t *control, control_dec_result_t *result)
{
	int diff;

	if (control->prev_read_ptr == 0 || result->read_ptr == 0) {
		return;
	}

	if (control->last_feed_ptr != result->read_ptr)
		control->remained_data = true;
	else
		control->remained_data = false;

	diff = GET_DIFF(control->last_feed_ptr, result->read_ptr);

	logm_trace(control, "ch:%d remained:%d rd:%x feed:%x diff:%x wrap:%d\n",
			   control->id, control->remained_data, result->read_ptr,
			   control->last_feed_ptr, diff,
			   (control->last_feed_ptr < result->read_ptr) ? 1 : 0);
}

static unsigned int __update_read_ptr(control_t *control, unsigned int read_ptr)
{
	unsigned int consumed = 0;

	if (control->prev_read_ptr == 0 || read_ptr == 0 || control->flushed) {
		return 0;
	}

	if (read_ptr == control->ai.paddr + control->ai.size) {
		logm_debug(control, "ch:%d read ptr at end of aud\n", control->id);
		return 0;
	}

	/* consumed information for debugging */
	if (control->prev_read_ptr < read_ptr) {
		consumed = GET_DIFF(control->prev_read_ptr, read_ptr);
	}

	/* update current read ptr to previous */
	control->prev_read_ptr = read_ptr;
	if (!(control->oi.config & CONTROL_HFR_2PID))
		ves_cpb_update_rptr(control->oi.ves, read_ptr);

	return consumed;
}

static unsigned int __fill_report(control_t *control, CONTROL_NOTI_T noti)
{
	unsigned int report = 0;
	unsigned int cur_time;
	unsigned int diff;

	cur_time = TOP_HAL_GetGSTCC();
	diff = GET_SIZE(control->feed_start_time, cur_time, 0xFFFFFFFF);

	/* give up decoding after timeout */
	if (control->num_of_dpb > 0 && diff > CONTROL_FEED_WAIT_THRESHOLD &&
		control->feed_counter > CONTROL_FEED_NUM_THRESHOLD) {
		logm_noti(control,
				  "ch:%d feed time(%d) count(%d) exceeds over threshold\n",
				  control->id, diff, control->feed_counter);
		report |= DECODED_REPORT_DECODE_FAILED;
		control->feed_counter = 0;
		control->feed_start_time = TOP_HAL_GetGSTCC();
	}

	/* reject divx codec */
	if (control->oi.codec >= VDEC_CODEC_DIVX3 &&
		control->oi.codec <= VDEC_CODEC_DIVX5) {
		logm_warning(control, "ch:%d not support divx codec \n", control->id);
		report |= DECODED_REPORT_SEQUENCE_INIT_FAILED;
	}

	/* check eos timeout */
	if (control->feed_eos) {
		if (noti == CONTROL_NOTI_SUCCESS || noti == CONTROL_NOTI_DISPLAY) {
			control->eos_wait_counter = 0;
			logm_debug(control, "ch:%d reset eos wait counter\n", control->id);
		} else if (noti == CONTROL_NOTI_CPB_EMPTY ||
				   noti == CONTROL_NOTI_DEC_ERROR) {
			control->eos_wait_counter++;
			if (control->eos_wait_counter > control->num_of_dpb) {
				control->remained_data = false;
				control->feed_eos = false;
				control->eos_wait_counter = 0;

				report |= DECODED_REPORT_EOS;
				logm_noti(control, "ch:%d send eos by timeout\n", control->id);
			}
		}
	}

	if (noti == CONTROL_NOTI_NOT_SUPPORTED ||
		noti == CONTROL_NOTI_FORBIDDEN_STRM) {
		report |= DECODED_REPORT_NOT_SUPPORTED_STREAM;
	} else if (noti == CONTROL_NOTI_LACK_OF_RESOURCES) {
		report |= DECODED_REPORT_RESOURCE_BUSY;
	} else if (noti == CONTROL_NOTI_END_OF_STREAM) {
		report |= DECODED_REPORT_EOS;
	}

	logm_trace(control, "ch:%d report=%d\n", control->id, report);

	return report;
}

static bool __decide_display_field_picture(control_t *control,
										   control_dec_result_t *result)
{
	/* skip npf display except for dish-trick */
	if (result->fi.disp_info.flag != CONTROL_DEC_NORMAL_DISPLAY &&
		control->scan_mode != VDEC_SCAN_DISH_TRICK) {
		control_dec_info_t *dec = (control_dec_info_t *)control->dec;
		control_core_info_t *core = (control_core_info_t *)control->core;

		logm_noti(control, "ch:%d idx:%d flag:%d scan:%d state:%d \n",
				  control->id, result->display_idx, result->fi.disp_info.flag,
				  control->scan_mode, control->state);
		dec->frame_idx = result->display_idx;
		core->execute(CONTROL_DEC_CLEAR, dec);
		control->decoded_flags &= ~(1 << result->display_idx);
		update_dpb_status(control);
		return false;
	}
	return true;
}

static void ___fill_crop_info(control_t *control, control_dec_result_t *result,
							  decoded_buffer_t *dec_buf)
{
	unsigned int crop_left = 0;
	unsigned int crop_right = 0;
	unsigned int crop_top = 0;
	unsigned int crop_bottom = 0;

	crop_left = result->fi.crop.left;
	crop_right = result->fi.crop.right;
	crop_top = result->fi.crop.top;
	crop_bottom = result->fi.crop.bottom;

	/* check invalid crop size */
	if (crop_left > result->fi.size.width ||
		crop_right > result->fi.size.width ||
		crop_top > result->fi.size.height ||
		crop_bottom > result->fi.size.height) {
		crop_left = 0;
		crop_right = 0;
		crop_top = 0;
		crop_bottom = 0;
	}

	dec_buf->crop_left = crop_left;
	dec_buf->crop_right = crop_right;
	dec_buf->crop_top = crop_top;
	dec_buf->crop_bottom = crop_bottom;
}

static unsigned int ____get_aspect_ratio_idc(control_t *control,
											 control_dec_result_t *result,
											 unsigned int sar[2])
{
	unsigned int idc = 0;
	const unsigned int dar[5][2] = {
		{ 0, 0 }, { 1, 1 }, { 4, 3 }, { 16, 9 }, { 221, 100 }
	}; // mpeg2
	if (control->oi.codec == VDEC_CODEC_MPEG2_HP ||
		control->oi.codec == VDEC_CODEC_AVS) {
		unsigned int ar_info = 0;
		if (control->oi.codec == VDEC_CODEC_MPEG2_HP) {
			ar_info = result->fi.mpeg2.display_aspect_ratio & 0x0f;
		} else {
			ar_info = result->fi.avs.display_aspect_ratio & 0x0f;
		}

		if ((1 < ar_info) && (ar_info < 5)) {
			unsigned int disp_width = result->fi.size.width;
			unsigned int disp_height = result->fi.size.height;

			idc = 0xff;
			sar[0] = dar[ar_info][0] * disp_height;
			sar[1] = dar[ar_info][1] * disp_width;
		} else {
			idc = 0;
		}
	} else if (control->oi.codec == VDEC_CODEC_MPEG4_ASP ||
			   control->oi.codec == VDEC_CODEC_H263 ||
			   control->oi.codec == VDEC_CODEC_H263_SORENSON ||
			   control->oi.codec == VDEC_CODEC_XVID) {
		unsigned int ar_info = result->fi.mpeg4.aspect_ratio_info & 0x0f;
		if (ar_info == 0x0f) {
			idc = 0xff;
			sar[0] = result->fi.mpeg4.aspect_ratio_width;
			sar[1] = result->fi.mpeg4.aspect_ratio_height;
		} else if (5 < ar_info) {
			idc = 0;
		} else {
			idc = ar_info;
		}
	} else if (control->oi.codec == VDEC_CODEC_H264_HP ||
			   control->oi.codec == VDEC_CODEC_H264_MVC) {
		idc = result->fi.h264.aspect_ratio_idc;
		if (idc == 0xff) // extended sar
		{
			sar[0] = result->fi.h264.aspect_ratio_width;
			sar[1] = result->fi.h264.aspect_ratio_height;
		} else if (16 < idc) {
			idc = 0;
		}
	} else if (control->oi.codec == VDEC_CODEC_HEVC ||
			   control->oi.codec == VDEC_CODEC_SHVC) {
		idc = result->fi.hevc.aspect_ratio_idc;
		if (idc == 0xff) // extended sar
		{
			sar[0] = result->fi.hevc.aspect_ratio_width;
			sar[1] = result->fi.hevc.aspect_ratio_height;
		} else if (16 < idc) {
			idc = 0;
		}
	} else if (control->oi.codec == VDEC_CODEC_VC1_RCV_V1 ||
			   control->oi.codec == VDEC_CODEC_VC1_RCV_V2 ||
			   control->oi.codec == VDEC_CODEC_VC1_ES) {
		unsigned int ar_info = result->fi.vc1.aspect_ratio & 0x0f;
		if (ar_info == 0x0f) {
			idc = 0xff;
			sar[0] = result->fi.vc1.aspect_ratio_width;
			sar[1] = result->fi.vc1.aspect_ratio_height;
		} else if (13 < ar_info) {
			idc = 0;
		} else {
			idc = ar_info;
		}
	} else if (control->oi.codec == VDEC_CODEC_RVX) {
		unsigned int ar_info = result->fi.rv.aspect_ratio & 0x0f;
		if (ar_info == 0x0f) {
			idc = 0xff;
			sar[0] = result->fi.rv.aspect_ratio_width;
			sar[1] = result->fi.rv.aspect_ratio_height;
		} else if (5 < ar_info) {
			idc = 0;
		} else {
			idc = ar_info;
		}
	} else {
		idc = 0;
	}

	return idc;
}

static void ___fill_aspect_ratio_info(control_t *control,
									  control_dec_result_t *result,
									  decoded_buffer_t *dec_buf)
{
	const unsigned int sar_std[17][2] = {
		{ 0, 0 },   { 1, 1 },   { 12, 11 }, { 10, 11 },
		{ 16, 11 }, { 40, 33 }, // mpeg4 & vc-1 & h264 & hevc
		{ 24, 11 }, { 20, 11 }, { 32, 11 }, { 80, 33 },
		{ 18, 11 }, { 15, 11 }, { 64, 33 }, { 160, 99 }, // vc-1 & h.264 & hevc
		{ 4, 3 },   { 3, 2 },   { 2, 1 }
	}; // h264 & hevc
	unsigned int idc = 0;
	unsigned int sar[2] = {
		0,
	};
	unsigned int sarW = 1;
	unsigned int sarH = 1;

	idc = ____get_aspect_ratio_idc(control, result, sar);
	if (idc == 0xff) // extended sar
	{
		unsigned int output[2] = {
			0,
		};

		make_relative_prime(sar, output);
		sarW = output[0];
		sarH = output[1];
	} else if (idc > 0) {
		sarW = sar_std[idc][0];
		sarH = sar_std[idc][1];
	}

	if (sarW == 0 || sarH == 0) {
		sarW = 1;
		sarH = 1;
	}

	dec_buf->ui8Mpeg2Dar = 0;
	dec_buf->par_w = sarW;
	dec_buf->par_h = sarH;
}

static void ___fill_framerate(control_t *control, control_dec_result_t *result,
							  decoded_buffer_t *dec_buf)
{
	if (result->fi.rate.div == 0 ||
		(result->fi.rate.res / result->fi.rate.div < 1)) {
		dec_buf->framerate_num = 0;
		dec_buf->framerate_den = 1;
	} else {
		dec_buf->framerate_num = result->fi.rate.res;
		if (control->oi.codec == VDEC_CODEC_H264_MVC)
			dec_buf->framerate_num *= 2;
		dec_buf->framerate_den = result->fi.rate.div;

		control->di.framerate =
				dec_buf->framerate_num / dec_buf->framerate_den * 100;
		control->di.framerate +=
				(dec_buf->framerate_num % dec_buf->framerate_den * 100) /
				dec_buf->framerate_den;
	}
}

static void ___fill_active_format_description(control_t *control,
											  control_dec_result_t *result,
											  decoded_buffer_t *dec_buf)
{
	if (control->oi.codec == VDEC_CODEC_MPEG2_HP) {
		dec_buf->active_format = result->fi.mpeg2.active_fmt_desc;
	} else if (control->oi.codec == VDEC_CODEC_H264_HP ||
			   control->oi.codec == VDEC_CODEC_H264_MVC) {
		dec_buf->active_format = result->fi.h264.active_fmt_desc;
	} else {
		dec_buf->active_format = 0;
	}
}

static void ___fill_interlace_yuv_info(control_t *control,
									   control_dec_result_t *result,
									   decoded_buffer_t *dec_buf)
{
	const hx_pic_struct_t hx_pic_struct_std[13] = {
		{ false, false,
		  CONTROL_DISPLAY_SCAN_PROGRESSIVE }, // 0 : 1 frame display
		{ false, false,
		  CONTROL_DISPLAY_SCAN_TOP_ONLY }, // 1 : top field display (field pic)
		{ true, false,
		  CONTROL_DISPLAY_SCAN_BOTTOM_ONLY }, // 2 : bottom field display (field pic)
		{ true, false,
		  CONTROL_DISPLAY_SCAN_TOP_FIRST }, // 3 : top / bottom display
		{ false, false,
		  CONTROL_DISPLAY_SCAN_BOTTOM_FIRST }, // 4 : bottom / top display
		{ true, true,
		  CONTROL_DISPLAY_SCAN_TOP_FIRST }, // 5 : top / bottom / top display
		{ false, true,
		  CONTROL_DISPLAY_SCAN_BOTTOM_FIRST }, // 6 : bottom / top / bottom display
		{ false, true,
		  CONTROL_DISPLAY_SCAN_PROGRESSIVE }, // 7 : 2 frame display
		{ true, true, CONTROL_DISPLAY_SCAN_PROGRESSIVE }, // 8 : 3 frame display
		{ false, false,
		  CONTROL_DISPLAY_SCAN_TOP_ONLY }, // 9 : top field display (2nd field pic)
		{ true, false,
		  CONTROL_DISPLAY_SCAN_BOTTOM_ONLY }, // 10 : bottom field display (2nd field pic)
		{ true, false,
		  CONTROL_DISPLAY_SCAN_TOP_ONLY }, // 11 : top field display (1st field pic)
		{ false, false,
		  CONTROL_DISPLAY_SCAN_BOTTOM_ONLY }, // 12 : bottom field display (1st field pic)
	};

	bool top_field_first = false;
	bool repeat_first_field = false;
	CONTROL_DISPLAY_SCAN_TYPE_T scan_type = CONTROL_DISPLAY_SCAN_PROGRESSIVE;
	unsigned int display_period = 1;
	control_dec_info_t *dec = (control_dec_info_t *)control->dec;

	if (control->oi.codec == VDEC_CODEC_MPEG2_HP) {
		top_field_first = result->fi.mpeg2.top_field_first;
		repeat_first_field = result->fi.mpeg2.repeat_first_field;
		if (dec->si.interlaced) {
			switch (result->fi.mpeg2.pic_struct) {
			case 1:
				scan_type = CONTROL_DISPLAY_SCAN_BOTTOM_FIRST;
				break;
			case 2:
				scan_type = CONTROL_DISPLAY_SCAN_TOP_FIRST;
				break;
			case 3: /* fall-through */
			default:
				if (top_field_first) {
					scan_type = CONTROL_DISPLAY_SCAN_TOP_FIRST;
				} else {
					scan_type = CONTROL_DISPLAY_SCAN_BOTTOM_FIRST;
				}
				break;
			}
		} else {
			scan_type = CONTROL_DISPLAY_SCAN_PROGRESSIVE;
		}
	} else if (control->oi.codec == VDEC_CODEC_MPEG4_ASP ||
			   control->oi.codec == VDEC_CODEC_H263 ||
			   control->oi.codec == VDEC_CODEC_H263_SORENSON ||
			   control->oi.codec == VDEC_CODEC_XVID) {
		top_field_first = result->fi.mpeg4.top_field_first;
		if (dec->si.interlaced) {
			if (top_field_first) {
				scan_type = CONTROL_DISPLAY_SCAN_TOP_FIRST;
			} else {
				scan_type = CONTROL_DISPLAY_SCAN_BOTTOM_FIRST;
			}
		} else {
			scan_type = CONTROL_DISPLAY_SCAN_PROGRESSIVE;
		}
	} else if (control->oi.codec == VDEC_CODEC_H264_HP ||
			   control->oi.codec == VDEC_CODEC_H264_MVC) {
		if (result->fi.h264.sei.pic_timing_struct < 0 ||
			result->fi.h264.sei.pic_timing_struct >= 9) {
			result->fi.h264.sei.pic_timing_struct =
					control->pi.pic_timing_struct;
			top_field_first = result->fi.h264.top_field_first;
			repeat_first_field = false;
			if (!dec->si.interlaced) {
				scan_type = CONTROL_DISPLAY_SCAN_PROGRESSIVE;
			} else if (top_field_first) {
				scan_type = CONTROL_DISPLAY_SCAN_TOP_FIRST;
			} else {
				scan_type = CONTROL_DISPLAY_SCAN_BOTTOM_FIRST;
			}
		} else {
			const hx_pic_struct_t *pic_struct =
					&hx_pic_struct_std[result->fi.h264.sei.pic_timing_struct];

			top_field_first = pic_struct->top_field_first;
			repeat_first_field = pic_struct->repeat_first_field;
			scan_type = pic_struct->scan_type;
		}

		if (result->fi.h264.sei.pic_timing_struct == 1) {
			scan_type = CONTROL_DISPLAY_SCAN_TOP_FIRST;
			display_period = 0;
		} else if (result->fi.h264.sei.pic_timing_struct == 2) {
			scan_type = CONTROL_DISPLAY_SCAN_BOTTOM_FIRST;
			display_period = 0;
		}

		control->pi.pic_timing_struct = result->fi.h264.sei.pic_timing_struct;

		if (scan_type != CONTROL_DISPLAY_SCAN_PROGRESSIVE) {
			if (result->fi.disp_info.flag == CONTROL_DEC_BOTTOM_ONLY_DISPLAY) {
				scan_type = CONTROL_DISPLAY_SCAN_BOTTOM_ONLY;
			} else if (result->fi.disp_info.flag ==
					   CONTROL_DEC_TOP_ONLY_DISPLAY) {
				scan_type = CONTROL_DISPLAY_SCAN_TOP_ONLY;
			}
		}
	} else if (control->oi.codec == VDEC_CODEC_HEVC ||
			   control->oi.codec == VDEC_CODEC_SHVC) {
		if (result->fi.hevc.sei.pic_timing_struct < 0 ||
			result->fi.hevc.sei.pic_timing_struct >= 13) {
			result->fi.hevc.sei.pic_timing_struct =
					control->pi.pic_timing_struct;
			top_field_first = false;
			repeat_first_field = false;

			if (!dec->si.interlaced) {
				scan_type = CONTROL_DISPLAY_SCAN_PROGRESSIVE;
			} else {
				scan_type = CONTROL_DISPLAY_SCAN_BOTTOM_FIRST;
			}
		} else {
			const hx_pic_struct_t *pic_struct =
					&hx_pic_struct_std[result->fi.hevc.sei.pic_timing_struct];

			top_field_first = pic_struct->top_field_first;
			repeat_first_field = pic_struct->repeat_first_field;
			scan_type = pic_struct->scan_type;

			/* convert for vdisp */
			if (scan_type == CONTROL_DISPLAY_SCAN_TOP_ONLY) {
				scan_type = CONTROL_DISPLAY_SCAN_TOP_FIRST;
				display_period = 0;
			} else if (scan_type == CONTROL_DISPLAY_SCAN_BOTTOM_ONLY) {
				scan_type = CONTROL_DISPLAY_SCAN_BOTTOM_FIRST;
				display_period = 0;
			}
		}

		control->pi.pic_timing_struct = result->fi.hevc.sei.pic_timing_struct;
	} else if (control->oi.codec == VDEC_CODEC_VC1_RCV_V1 ||
			   control->oi.codec == VDEC_CODEC_VC1_RCV_V2 ||
			   control->oi.codec == VDEC_CODEC_VC1_ES) {
		top_field_first = result->fi.vc1.top_field_first;
		repeat_first_field = result->fi.vc1.repeat_first_field;

		if (dec->si.interlaced) {
			if (top_field_first) {
				scan_type = CONTROL_DISPLAY_SCAN_TOP_FIRST;
			} else {
				scan_type = CONTROL_DISPLAY_SCAN_BOTTOM_FIRST;
			}
		} else {
			scan_type = CONTROL_DISPLAY_SCAN_PROGRESSIVE;
		}
	} else if (control->oi.codec == VDEC_CODEC_AVS) {
		top_field_first = result->fi.avs.top_field_first;
		repeat_first_field = result->fi.avs.repeat_first_field;

		if (dec->si.interlaced) {
			if (top_field_first) {
				scan_type = CONTROL_DISPLAY_SCAN_TOP_FIRST;
			} else {
				scan_type = CONTROL_DISPLAY_SCAN_BOTTOM_FIRST;
			}
		} else {
			scan_type = CONTROL_DISPLAY_SCAN_PROGRESSIVE;
		}
	} else {
		top_field_first = false;
		repeat_first_field = false;

		if (dec->si.interlaced) {
			scan_type = CONTROL_DISPLAY_SCAN_BOTTOM_FIRST;
		} else {
			scan_type = CONTROL_DISPLAY_SCAN_PROGRESSIVE;
		}
	}

	if (scan_type == CONTROL_DISPLAY_SCAN_TOP_FIRST ||
		scan_type == CONTROL_DISPLAY_SCAN_BOTTOM_FIRST) {
		++display_period;
	} else if (top_field_first && repeat_first_field) {
		++display_period;
	}

	if (repeat_first_field) {
		++display_period;
	}

	/* request by T.Kim(VDISP) */
	display_period |= ((result->display_idx << 3) & 0xf8);

	dec_buf->interlace = scan_type;
	dec_buf->display_period = display_period;
	dec_buf->top_field_first = top_field_first;
	dec_buf->repeat_first_field = repeat_first_field;

	control->di.interlaced = get_interlace_string(scan_type);

	switch (scan_type) {
	case CONTROL_DISPLAY_SCAN_TOP_ONLY:
		dec_buf->addr_y = dec_buf->addr_y_bot = result->fi.addr.y;
		dec_buf->addr_cb = dec_buf->addr_cb_bot = result->fi.addr.cb;
		break;
	case CONTROL_DISPLAY_SCAN_BOTTOM_ONLY:
		dec_buf->addr_y = dec_buf->addr_y_bot = result->fi.addr.y_bottom;
		dec_buf->addr_cb = dec_buf->addr_cb_bot = result->fi.addr.cb_bottom;
		break;
	case CONTROL_DISPLAY_SCAN_TOP_FIRST: /* fall-through */
	case CONTROL_DISPLAY_SCAN_BOTTOM_FIRST:
		dec_buf->addr_y = result->fi.addr.y;
		dec_buf->addr_y_bot = result->fi.addr.y_bottom;
		dec_buf->addr_cb = result->fi.addr.cb;
		dec_buf->addr_cb_bot = result->fi.addr.cb_bottom;
		break;
	case CONTROL_DISPLAY_SCAN_PROGRESSIVE:
	default:
		dec_buf->addr_y = result->fi.addr.y;
		dec_buf->addr_y_bot = 0;
		dec_buf->addr_cb = result->fi.addr.cb;
		dec_buf->addr_cb_bot = 0;
		break;
	}
	dec_buf->addr_cr = result->fi.addr.cr;
}

static void ___fill_overscan_hdr_info(control_t *control,
									  control_dec_result_t *result,
									  decoded_buffer_t *dec_buf)
{
	CONTROL_FRAME_OVERSCAN_T overscan_appropriate;

	if ((control->oi.codec == VDEC_CODEC_H264_HP ||
		 control->oi.codec == VDEC_CODEC_H264_MVC) &&
		result->fi.h264.vui.overscan_info_present) {
		overscan_appropriate = result->fi.h264.vui.overscan_appropriate ?
									   CONTROL_FRAME_OVERSCAN_ON :
									   CONTROL_FRAME_OVERSCAN_OFF;
	} else if ((control->oi.codec == VDEC_CODEC_HEVC ||
				control->oi.codec == VDEC_CODEC_SHVC) &&
			   result->fi.hevc.vui.overscan_info_present) {
		overscan_appropriate = result->fi.hevc.vui.overscan_appropriate ?
									   CONTROL_FRAME_OVERSCAN_ON :
									   CONTROL_FRAME_OVERSCAN_OFF;
	} else {
		overscan_appropriate = CONTROL_FRAME_OVERSCAN_UNSPECIFIED;
	}

	dec_buf->overscan_appropriate = overscan_appropriate;

	if (control->oi.codec == VDEC_CODEC_HEVC ||
		control->oi.codec == VDEC_CODEC_SHVC) {
		int i;
		dec_buf->hdr.colour_primaries = result->fi.hevc.vui.colour_primaries;
		dec_buf->hdr.transfer_characteristics =
				result->fi.hevc.vui.transfer_characteristics;
		dec_buf->hdr.matrix_coeffs = result->fi.hevc.vui.matrix_coefficients;
		dec_buf->hdr.video_full_range_flag =
				result->fi.hevc.vui.video_full_range_flag;
		for (i = 0; i < 3; i++) {
			dec_buf->hdr.display_primaries_x[i] =
					result->fi.hevc.sei_hdr.display_primaries_x[i];
			dec_buf->hdr.display_primaries_y[i] =
					result->fi.hevc.sei_hdr.display_primaries_y[i];
		}
		dec_buf->hdr.white_point_x = result->fi.hevc.sei_hdr.white_point_x;
		dec_buf->hdr.white_point_y = result->fi.hevc.sei_hdr.white_point_y;
		dec_buf->hdr.max_display_mastering_luminance =
				result->fi.hevc.sei_hdr.max_display_mastering_luminance;
		dec_buf->hdr.min_display_mastering_luminance =
				result->fi.hevc.sei_hdr.min_display_mastering_luminance;
		dec_buf->hdr.max_content_light_level =
				result->fi.hevc.sei_hdr.max_content_light_level;
		dec_buf->hdr.max_pic_average_light_level =
				result->fi.hevc.sei_hdr.max_pic_average_light_level;
		dec_buf->hdr.hdr_transfer_characteristic_idc =
				result->fi.hevc.sei_hdr.hdr_transfer_characteristics_idc;

	} else if (control->oi.codec == VDEC_CODEC_AV1) {
		dec_buf->hdr.colour_primaries = result->fi.hdr_info.color_primaries;
		dec_buf->hdr.transfer_characteristics =
				result->fi.hdr_info.transfer_characteristics;
		dec_buf->hdr.matrix_coeffs = result->fi.hdr_info.matrix_coefficients;
	} else if (control->oi.codec == VDEC_CODEC_H264_HP ||
			   control->oi.codec == VDEC_CODEC_H264_MVC) {
		dec_buf->hdr.colour_primaries = result->fi.h264.vui.colour_primaries;
		dec_buf->hdr.transfer_characteristics =
				result->fi.h264.vui.transfer_characteristics;
		dec_buf->hdr.matrix_coeffs = result->fi.h264.vui.matrix_coefficients;
	} else {
		int i;
		dec_buf->hdr.colour_primaries = 2;
		dec_buf->hdr.transfer_characteristics = 2;
		dec_buf->hdr.matrix_coeffs = 2;
		for (i = 0; i < 3; i++) {
			dec_buf->hdr.display_primaries_x[i] = -1;
			dec_buf->hdr.display_primaries_y[i] = -1;
		}
		dec_buf->hdr.white_point_x = -1;
		dec_buf->hdr.white_point_y = -1;
		dec_buf->hdr.max_display_mastering_luminance = -1;
		dec_buf->hdr.min_display_mastering_luminance = -1;
		dec_buf->hdr.hdr_transfer_characteristic_idc = 2;
	}

	logm_trace(
			control,
			"ch:%d overscan:%d hdr %u, %u, %u, %u, x [%u, %u, %u] y [%u, %u, %u], white %u, %u, [%u, %u], %u, %u, %u\n",
			control->id, dec_buf->overscan_appropriate,
			dec_buf->hdr.colour_primaries,
			dec_buf->hdr.transfer_characteristics, dec_buf->hdr.matrix_coeffs,
			dec_buf->hdr.video_full_range_flag,
			dec_buf->hdr.display_primaries_x[0],
			dec_buf->hdr.display_primaries_x[1],
			dec_buf->hdr.display_primaries_x[2],
			dec_buf->hdr.display_primaries_y[0],
			dec_buf->hdr.display_primaries_y[1],
			dec_buf->hdr.display_primaries_y[2], dec_buf->hdr.white_point_x,
			dec_buf->hdr.white_point_y,
			dec_buf->hdr.min_display_mastering_luminance,
			dec_buf->hdr.max_display_mastering_luminance,
			dec_buf->hdr.max_content_light_level,
			dec_buf->hdr.max_pic_average_light_level,
			dec_buf->hdr.hdr_transfer_characteristic_idc);
}

static void __fill_display_info(control_t *control,
								control_dec_result_t *result,
								decoded_buffer_t *dec_buf)
{
	unsigned int i = dec_buf->buffer_index;

	/* simple mapping part */
	dec_buf->stride = result->fi.size.stride;
	dec_buf->width = control->di.width = result->fi.size.width;
	dec_buf->height = control->di.height = result->fi.size.height;
	dec_buf->user_data_addr2 = result->fi.userdata.addr;
	dec_buf->user_data_size2 = result->fi.userdata.size;
	dec_buf->error_blocks = result->fi.disp_info.error_rate;
	dec_buf->picture_type = result->fi.disp_info.pic_type;
	dec_buf->ts_gap_average_in_nano_tick =
			control->ti.ts_gap_average_in_nano_tick;

	if ((control->oi.codec == VDEC_CODEC_H264_HP ||
		 control->oi.codec == VDEC_CODEC_H264_MVC) &&
		(result->fi.h264.fixed_framerate == false)) {
		dec_buf->report |= DECODED_REPORT_FRAME_RATE_CHANGED;
	}

	if (control->oi.codec == VDEC_CODEC_MPEG2_HP) {
		dec_buf->display_width = result->fi.mpeg2.disp_width;
		dec_buf->display_height = result->fi.mpeg2.disp_height;
	}

	/* extra info (decoder private) */
	control->extra_info[i].map_type = result->fi.disp_info.map_type;
	control->extra_info[i].codec_type = control->oi.codec;
	control->extra_info[i].pic_type = result->fi.disp_info.pic_type;
	control->extra_info[i].consumed_au_size =
			result->fi.disp_info.consumed_au_size;
	control->extra_info[i].qp = result->fi.disp_info.qp;
	control->extra_info[i].is_fgs_mode = result->fi.disp_info.film_grain_mode;
	dec_buf->decoder_priv = (void *)&control->extra_info[i];

	/* complex condition part */
	___fill_crop_info(control, result, dec_buf);
	___fill_framerate(control, result, dec_buf);
	___fill_aspect_ratio_info(control, result, dec_buf);
	___fill_active_format_description(control, result, dec_buf);
	___fill_interlace_yuv_info(control, result, dec_buf);
	___fill_overscan_hdr_info(control, result, dec_buf);
}

static void __print_push_info(control_t *control, control_dec_result_t *result,
							  decoded_buffer_t *dec_buf)
{
	char *pic_type;

	pic_type = get_picture_type_string(result->fi.disp_info.pic_type);

	if (control->use_pts) {
		logm_info(
				control,
				"ch:%d [%s][%s][%dx%d@%2d.%02d%s(%d:%d)]%2d au:%03d "
				"cpb:%06X rd:%06X dpb:%02d/%d err:%3d dt:%5uus hw_dt:%5uus adt:%5dus "
				"to:%d hdr:%d/%d/%d usr:%p,len:%d pts:%9llu(g:%6u)\n",
				control->id, pic_type, control->di.codec, dec_buf->width,
				dec_buf->height, control->di.framerate / 100,
				control->di.framerate % 100, control->di.interlaced,
				dec_buf->interlace, dec_buf->display_period & 0x3,
				result->display_idx, ves_auib_num_active(control->oi.ves),
				ves_cpb_get_used_buffer(control->oi.ves),
				GET_DIFF(control->last_feed_ptr, control->prev_read_ptr),
				control->num_of_dq_occupied, control->num_of_dpb,
				dec_buf->error_blocks, result->dec_time, result->hw_dec_time,
				control->di.total_decoding_time /
						control->di.total_displayed_pic,
				control->ti.order, dec_buf->hdr.colour_primaries,
				dec_buf->hdr.transfer_characteristics,
				dec_buf->hdr.matrix_coeffs, dec_buf->user_data_addr2,
				dec_buf->user_data_size2, dec_buf->pts,
				control->di.total_displayed_pic > 1 ?
						(uint32_t)dec_buf->pts - control->di.last_reported_pts :
						0);
	} else {
		logm_info(
				control,
				"ch:%d [%s][%s][%dx%d@%2d.%02d%s(%d:%d)]%2d au:%03d "
				"cpb:%06X rd:%06X dpb:%02d/%d err:%3d dt:%5uus hw_dt:%5uus adt:%5dus "
				"to:%d hdr:%d/%d/%d usr:%p,len:%d ts:%9lld(g:%6lld)\n",
				control->id, pic_type, control->di.codec, dec_buf->width,
				dec_buf->height, control->di.framerate / 100,
				control->di.framerate % 100, control->di.interlaced,
				dec_buf->interlace, dec_buf->display_period & 0x3,
				result->display_idx, ves_auib_num_active(control->oi.ves),
				ves_cpb_get_used_buffer(control->oi.ves),
				GET_DIFF(control->last_feed_ptr, control->prev_read_ptr),
				control->num_of_dq_occupied, control->num_of_dpb,
				dec_buf->error_blocks, result->dec_time, result->hw_dec_time,
				control->di.total_decoding_time /
						control->di.total_displayed_pic,
				control->ti.order, dec_buf->hdr.colour_primaries,
				dec_buf->hdr.transfer_characteristics,
				dec_buf->hdr.matrix_coeffs, dec_buf->user_data_addr2,
				dec_buf->user_data_size2, dec_buf->timestamp,
				control->di.total_displayed_pic > 1 ?
						dec_buf->timestamp - control->di.last_reported_ts :
						0);
	}
}

static void __fill_metadata(control_t *control, decoded_buffer_t *dec_buf,
							unsigned long long ts)
{
	ves_dolby_meta_t buf;

	memset(&buf, 0, sizeof(ves_dolby_meta_t));
	buf.ts = ts;

	ves_get_dolby_meta(control->oi.ves, &buf);

	dec_buf->meta_data_buf = buf.meta_buf;
	dec_buf->meta_data_size = buf.size;
}

static void _fill_decoded_buffer(control_t *control,
								 control_dec_result_t *result,
								 decoded_buffer_t *dec_buf)
{
	unsigned int consumed;
	long long ts = CONTROL_INVALID_TIMESTAMP;

	/* initializing */
	dec_buf->buffer_index = -1;

	consumed = __update_read_ptr(control, result->read_ptr);

	if (control_not_support_test) {
		result->noti = CONTROL_NOTI_NOT_SUPPORTED;
		control_not_support_test = 0;
	}

	dec_buf->report = __fill_report(control, result->noti);

	if (result->display_idx >= 0) {
		control->output_empty = false;
		control->feed_counter = 0;
		control->feed_start_time = TOP_HAL_GetGSTCC();

		if (!__decide_display_field_picture(control, result))
			return;

		control->frame_flags[result->display_idx]++;
		update_dpb_status(control);
		control->num_of_dq_occupied++;
		/* makes display callback information */
		dec_buf->buffer_index = result->display_idx;
		__fill_display_info(control, result, dec_buf);

		/* timestamp handling part */
		dec_buf->pts = CONTROL_UNKNOWN_PTS;
		dec_buf->timestamp = CONTROL_INVALID_TIMESTAMP;
		dec_buf->hw_dec_time = result->hw_dec_time;

		/* in case of multiple displayed(vc1) and dts ordered input timestamp,
           timestamp fifo could be starved. at that case use previous
           timestamp of same index frame */
		if (control->frame_flags[result->display_idx] > 1) {
			ts = control->ti.ref_ts[result->display_idx];
		}
		/* dequeue one timestamp from fifo */
		else if (kfifo_len(&control->ti.fifo) > 0) {
			int len = kfifo_out(&control->ti.fifo, &ts, sizeof(long long));
			logm_user(control, log_level_trace_ts,
					  "ch:%d fifo out:%lld len:%d\n", control->id, ts, len);
		}

		if (result->fi.ts_private.size > 0 &&
			control->ti.order == CONTROL_TIMESTAMP_PTS_ORDER) {
			/* copy private timestamp */
			ts = __parse_private_ts(result->fi.ts_private.addr,
									result->fi.ts_private.size);
			logm_user(control, log_level_trace_ts,
					  "ch:%d ts priv addr:%p size:%d value:%lld\n", control->id,
					  result->fi.ts_private.addr, result->fi.ts_private.size,
					  ts);
		}

		/* report dolby metadata with decoded buffer */
		if (!(control->oi.config & CONTROL_LIVE_CHANNEL) &&
			control->oi.config & CONTROL_DOLBY_VISION &&
			((control->oi.codec == VDEC_CODEC_HEVC) ||
			 (control->oi.codec == VDEC_CODEC_SHVC) ||
			 (control->oi.codec == VDEC_CODEC_H264_HP))) {
			__fill_metadata(control, dec_buf, ts);
		}

		if (control->use_pts) {
			dec_buf->pts = ts;
		} else {
			dec_buf->timestamp = ts;
		}
		control->ti.ref_ts[result->display_idx] = ts;
		control->di.last_pts = ts;
		control->di.displayed_pic++;
		control->di.total_displayed_pic++;
		control->di.consumed_size += consumed;
		control->di.total_consumed_size += consumed;
		control->di.total_decoding_time += result->dec_time;
		if (dec_buf->error_blocks > 0)
			control->di.num_of_decoded_with_errors++;

		__print_push_info(control, result, dec_buf);

		if (dec_buf->pts != CONTROL_UNKNOWN_PTS) {
			control->di.last_reported_pts = dec_buf->pts;
		} else {
			control->di.last_reported_ts = dec_buf->timestamp;
		}
	} else
		control->output_empty = true;
}

static void _handle_prescan_result(control_t *control,
								   control_dec_result_t *result,
								   decoded_buffer_t *dec_buf)
{
	unsigned int read_offset;
	struct list_head *now;
	control_au_info_t *find = NULL;
	control_dec_info_t *dec = (control_dec_info_t *)control->dec;
	control_core_info_t *core = (control_core_info_t *)control->core;

	if (result->display_idx < 0) {
		return;
	}

	read_offset = result->read_ptr - control->oi.cpb_addr;

	dec_buf->report |= DECODED_REPORT_PRESCAN;

	list_for_each (now, &control->au_list) {
		control_au_info_t *entry = NULL;

		entry = list_entry(now, control_au_info_t, node);
		if (entry->au_info.start < entry->au_info.end &&
			read_offset > entry->au_info.start &&
			read_offset <= entry->au_info.end) {
			find = entry;
		} else if (entry->au_info.start > entry->au_info.end) {
			if (read_offset > entry->au_info.start &&
				read_offset <= control->oi.cpb_size) {
				find = entry;
			} else if (read_offset <= entry->au_info.end) {
				find = entry;
			}
		}

		if (find)
			break;
	}

	if (find) {
		now = NULL;
		list_for_each (now, &control->au_list) {
			control_au_info_t *entry = NULL;
			entry = list_entry(now, control_au_info_t, node);

			logm_debug(control,
					   "ch:%d [DEL] rd:0x%08X, au info 0x%08X 0x%08X,"
					   " size 0x%08X, timestamp %lld\n",
					   control->id, read_offset, entry->au_info.start,
					   entry->au_info.end, entry->au_info.size,
					   entry->au_info.timestamp);

			if (entry == find && !result->dec_success) {
				logm_info(control, "ch:%d found error au\n", control->id);
				entry->au_info.error = 1;
			}

			dec_buf->picd_info = entry->au_info;

			decoded_q_push(control->oi.decoded_q, dec_buf);

			list_del(now);
			kfree(entry);

			if (entry == find)
				break;
		}
	}

	dec->frame_idx = result->display_idx;
	core->execute(CONTROL_DEC_CLEAR, dec);
	control->decoded_flags &= ~(1 << result->display_idx);
	update_dpb_status(control);
}

static void _handle_noti_type(control_t *control, control_dec_result_t *result)
{
	switch (result->noti) {
	case CONTROL_NOTI_CPB_EMPTY: // fall-through
	case CONTROL_NOTI_SKIP_EMPTY:
		logm_trace(control, "ch:%d cpb empty %d\n", control->id, result->noti);
		control->starved = true;
		break;
	case CONTROL_NOTI_SUCCESS:
		logm_trace(control, "ch:%d success disp:%d\n", control->id,
				   result->display_idx);
		break;
	case CONTROL_NOTI_DISPLAY:
		logm_trace(control, "ch:%d noti display:%d\n", control->id,
				   result->display_idx);
		break;
	case CONTROL_NOTI_DPB_FULL: {
		unsigned int num_in_dq =
				(control->oi.config & CONTROL_ADV_MODEL) ? 3 : 1;
		logm_trace(control, "ch:%d dpb full disp:%d\n", control->id,
				   result->display_idx);
		/* below condition check is for h.264 live weak signal workaround */
		if (control->oi.codec == VDEC_CODEC_H264_HP &&
			control->oi.config & CONTROL_LIVE_CHANNEL &&
			control->num_of_dq_occupied == num_in_dq) {
			logm_noti(control, "ch:%d dpb full and only displayed frame\n",
					  control->id);
			flush_decoder(control);
		} else
			control->dpb_full = true;
	} break;
	case CONTROL_NOTI_FRAME_SKIP:
		logm_trace(control, "ch:%d frame skipped idx:%d\n", control->id,
				   result->display_idx);
		break;
	case CONTROL_NOTI_DEC_ERROR:
		logm_trace(control, "ch:%d decoding error disp:%d\n", control->id,
				   result->display_idx);
		break;
	case CONTROL_NOTI_HEADER_NOT_FOUND:
		logm_warning(control,
					 "ch:%d input nok: seq header not found codec:%s\n",
					 control->id, control->di.codec);
		break;
	case CONTROL_NOTI_FORBIDDEN_STRM:
		logm_warning(control, "ch:%d not support forbidden stream, codec:%s\n",
					 control->id, control->di.codec);
		control->dec_status |= CONTROL_DECODER_SEQ_INIT_FAILED;
		control->state = CONTROL_STOP;
		break;
	case CONTROL_NOTI_NOT_SUPPORTED:
		logm_warning(
				control,
				"ch:%d seq init failed for not supported stream, codec:%s\n",
				control->id, control->di.codec);
		if (!(control->oi.config & CONTROL_LIVE_CHANNEL)) {
			control->dec_status |= CONTROL_DECODER_SEQ_INIT_FAILED;
			control->state = CONTROL_STOP;
		}
		break;
	case CONTROL_NOTI_LACK_OF_RESOURCES:
		logm_warning(control, "ch:%d not enough resource codec:%s\n",
					 control->id, control->di.codec);
		if (!(control->oi.config & CONTROL_LIVE_CHANNEL)) {
			control->dec_status |= CONTROL_DECODER_SEQ_INIT_FAILED;
			control->state = CONTROL_STOP;
		}
		break;
	case CONTROL_NOTI_END_OF_STREAM:
		logm_noti(control, "ch:%d eos received\n", control->id);
		control->feed_eos = false;
		break;
	case CONTROL_NOTI_REQUEST_RESCHEDULE:
		logm_trace(control, "ch:%d reschedule requested\n", control->id);
		control->force_schedule = true;
		break;
	default:
		logm_warning(control, "ch:%d wrong callback type:%d\n", control->id,
					 result->noti);
		break;
	}
}

void control_callback(void *handler, control_dec_result_t *result)
{
	control_t *control;
	control_dec_info_t *dec;
	control_core_info_t *core;
	decoded_buffer_t dec_buf = {
		0,
	};

	if (!handler)
		return;

	control = (control_t *)handler;
	dec = (control_dec_info_t *)control->dec;
	core = (control_core_info_t *)control->core;

	if (control->state != CONTROL_PLAY) {
		logm_noti(control, "ch:%d dead callback state:%d idx:%d \n",
				  control->id, control->state, result->display_idx);
		if (result->display_idx >= 0) {
			control_dec_info_t *dec = (control_dec_info_t *)control->dec;
			dec->frame_idx = result->display_idx;
			core->execute(CONTROL_DEC_CLEAR, dec);
			control->decoded_flags &= ~(1 << result->display_idx);
			update_dpb_status(control);
		}
		return;
	}

	if (result->dec_success) {
		check_invalid_frame(control, result);
	}

	clear_invalid_frame(control, result);

	mutex_lock(&control->monitor_cb_lock);

	logm_debug(control, "ch:%d dec result nt:%d dec:%d dis:%d suc:%d rd:%x \n",
			   control->id, result->noti, result->decoded_idx,
			   result->display_idx, result->dec_success, result->read_ptr);

	if (control->num_of_dpb != dec->si.num_of_frames) {
		int i;
		logm_noti(control, "ch:%d dpb size changed %d->%d\n", control->id,
				  control->num_of_dpb, dec->si.num_of_frames);
		/* clear previous dpb size string for debug */
		for (i = 0; i < control->num_of_dpb; i++) {
			control->di.dpb_state[i] = 0;
		}

		/* update dpb size early for sequence change */
		control->num_of_dpb = dec->si.num_of_frames;
		control->feed_counter = 0;
		control->feed_start_time = TOP_HAL_GetGSTCC();
	}

	_save_ts(control, result);
	_check_remain_data(control, result);

	_fill_decoded_buffer(control, result, &dec_buf);

	mutex_unlock(&control->monitor_cb_lock);

	if (control->oi.decoded_q) {
		if (control->oi.config & CONTROL_USE_PRESCAN) {
			_handle_prescan_result(control, result, &dec_buf);
		} else {
			decoded_q_push(control->oi.decoded_q, &dec_buf);
		}
	}

	if (!(control->oi.config & CONTROL_LIVE_CHANNEL) &&
		control->oi.config & CONTROL_DOLBY_VISION &&
		((control->oi.codec == VDEC_CODEC_HEVC) ||
		 (control->oi.codec == VDEC_CODEC_SHVC) ||
		 (control->oi.codec == VDEC_CODEC_H264_HP)) &&
		dec_buf.meta_data_buf) {
		ves_remove_dolby_meta(control->oi.ves, dec_buf.timestamp);
		dec_buf.meta_data_buf = NULL;
		dec_buf.meta_data_size = 0;
	}

	_handle_noti_type(control, result);

	/* channel state to idle */
	if (!(control->oi.config & CONTROL_LIVE_CHANNEL)) {
		if (control->oi.state_changed) {
			control->oi.state_changed(control);
		} else {
			wake_up_all(&control->wait_state_change);
		}
	}
}
