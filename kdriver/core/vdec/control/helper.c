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

#include "control.h"
#include "helper.h"
#include "vdec_internal_types.h"

static unsigned int _get_gcd(unsigned int bigger, unsigned int smaller)
{
	unsigned int gcd = 0;

	if (smaller != 0) {
		gcd = ((bigger % smaller) == 0) ? smaller :
										  _get_gcd(smaller, bigger % smaller);
	}
	return gcd;
}

void make_relative_prime(unsigned int input[2], unsigned int output[2])
{
	unsigned int bigger;
	unsigned int smaller;
	unsigned int gcd;

	bigger = (input[0] > input[1]) ? input[0] : input[1];
	smaller = (input[0] < input[1]) ? input[0] : input[1];

	gcd = _get_gcd(bigger, smaller);
	gcd = (gcd == 0) ? 1 : gcd;

	bigger = bigger / gcd;
	smaller = smaller / gcd;

	while (bigger > 0xffff || smaller > 0xffff) {
		bigger = bigger >> 1;
		smaller = smaller >> 1;

		gcd = _get_gcd(bigger, smaller);
		gcd = (gcd == 0) ? 1 : gcd;

		bigger = bigger / gcd;
		smaller = smaller / gcd;
	}

	if (input[0] > input[1]) {
		output[0] = bigger;
		output[1] = smaller;
	} else {
		output[0] = smaller;
		output[1] = bigger;
	}
}

void init_valid_frame_info_struct(control_t *control)
{
	int num_of_search_i = 0;
	control->vi.valid_threshold = (control->oi.config & CONTROL_LIVE_CHANNEL) ?
										  CONTROL_NUM_OF_SEARCH_P_LIVE :
										  CONTROL_NUM_OF_SEARCH_P_FILE;
	num_of_search_i = (control->oi.config & CONTROL_LIVE_CHANNEL) ?
							  CONTROL_NUM_OF_SEARCH_I_LIVE :
							  CONTROL_NUM_OF_SEARCH_I_FILE;

	control->vi.first_frame_index = -1;
	control->vi.num_of_search = num_of_search_i + control->vi.valid_threshold;
}

bool check_invalid_frame(control_t *control, control_dec_result_t *result)
{
	bool ret = false;

	if (control->oi.codec == VDEC_CODEC_AV1) {
		finish_check_invalid_frame(control);
		return true;
	}

	if (!did_finish_check_invalid_frame(control)) {
		if (result->decoded_idx >= 0) {
			switch (result->pic_type) {
			case CONTROL_PICTURE_I:
				if ((control->vi.first_frame_index >= 0) ||
					(control->oi.codec == VDEC_CODEC_HEVC ||
					 control->oi.codec == VDEC_CODEC_SHVC)) {
					finish_check_invalid_frame(control);
				} else {
					control->vi.first_frame_index = result->decoded_idx;
					control->vi.num_of_search = control->vi.valid_threshold;
				}
				ret = true;
				break;
			case CONTROL_PICTURE_P:
				if (control->vi.first_frame_index < 0) {
					control->vi.garbage_frames_bit |=
							(1 << result->decoded_idx);
					control->vi.num_of_search--;
					result->decoded_idx = -2;
				} else {
					finish_check_invalid_frame(control);
					ret = true;
				}
				break;
			default:
				control->vi.garbage_frames_bit |=
						(1 << (result->decoded_idx & 0x3f));
				break;
			}
		} else if (control->vi.num_of_search > 0) {
			control->vi.num_of_search--;
		}
	} else {
		ret = true;
	}

	return ret;
}

void clear_invalid_frame(control_t *control, control_dec_result_t *result)
{
	if (result->display_idx >= 0 && (control->vi.garbage_frames_bit &
									 (1 << (result->display_idx & 0x3f)))) {
		control_dec_info_t *dec = (control_dec_info_t *)control->dec;
		control_core_info_t *core = (control_core_info_t *)control->core;

		control->vi.garbage_frames_bit &= ~(1 << (result->display_idx & 0x3f));
		dec->frame_idx = result->display_idx;
		core->execute(CONTROL_DEC_CLEAR, dec);
		result->display_idx = CONTROL_INVALID_FRAME_INDEX;
	}
}

bool did_finish_check_invalid_frame(control_t *control)
{
	if (control->vi.num_of_search == 0) {
		return true;
	} else {
		return false;
	}
}

void finish_check_invalid_frame(control_t *control)
{
	control->vi.num_of_search = 0;
}

char *get_interlace_string(CONTROL_DISPLAY_SCAN_TYPE_T type)
{
	switch (type) {
	case CONTROL_DISPLAY_SCAN_TOP_FIRST: // fall-through
	case CONTROL_DISPLAY_SCAN_BOTTOM_FIRST:
		return "I";
	case CONTROL_DISPLAY_SCAN_PROGRESSIVE:
		return "P";
	case CONTROL_DISPLAY_SCAN_TOP_ONLY: // fall-through
	case CONTROL_DISPLAY_SCAN_BOTTOM_ONLY:
		return "HI";
	default:
		return "NA";
	}
}

char *get_picture_type_string(CONTROL_PICTURE_TYPE_T pic_type)
{
	switch (pic_type) {
	case CONTROL_PICTURE_I:
		return "I";
	case CONTROL_PICTURE_P:
		return "P";
	case CONTROL_PICTURE_B:
		return "B";
	default:
		return "NA";
	}
}

char *get_codec_name(VDEC_CODEC_T codec)
{
	switch (codec) {
	case VDEC_CODEC_MPEG2_HP:
		return "MPEG2";
	case VDEC_CODEC_MPEG4_ASP:
		return "MPEG4";
	case VDEC_CODEC_H263:
		return "H263";
	case VDEC_CODEC_H263_SORENSON:
		return "H263S";
	case VDEC_CODEC_XVID:
		return "XVID";
	case VDEC_CODEC_H264_HP:
		return "H264";
	case VDEC_CODEC_H264_MVC:
		return "MVC";
	case VDEC_CODEC_VC1_RCV_V1:
		return "VC1V1";
	case VDEC_CODEC_VC1_RCV_V2:
		return "VC1V2";
	case VDEC_CODEC_VC1_ES:
		return "VC1ES";
	case VDEC_CODEC_RVX:
		return "RV(not support from webOS 5.0)";
	case VDEC_CODEC_AVS:
		return "AVS";
	case VDEC_CODEC_VP8:
		return "VP8";
	case VDEC_CODEC_HEVC:
		return "HEVC";
	case VDEC_CODEC_SHVC:
		return "SHVC";
	case VDEC_CODEC_VP9:
		return "VP9";
	case VDEC_CODEC_AVS2:
		return "AVS2";
	case VDEC_CODEC_AV1:
		return "AV1";
	default:
		return "NOT_SUP";
	}
}

char *get_state_str(CONTROL_STATE_T s)
{
	switch (s) {
	default:
		return "ERROR";
	case CONTROL_NULL:
		return "NULL";
	case CONTROL_PLAY:
		return "PLAY";
	case CONTROL_READY:
		return "READY";
	case CONTROL_STOP:
		return "STOP";
	}
}

void update_dpb_status(control_t *control)
{
	int i;

	for (i = 0; i < control->num_of_dpb && i < CONTROL_MAX_DPB_SIZE; i++) {
		/* multiple time displayed */
		if (control->frame_flags[i] > 1) {
			control->di.dpb_state[i] =
					(char)(((int)'0') + control->frame_flags[i]);
		}
		/* one time displayed */
		else if (control->frame_flags[i] == 1) {
			control->di.dpb_state[i] = '#';
		}
		/* decoded but not displayed yet */
		else if ((control->decoded_flags >> i) & 0x1) {
			control->di.dpb_state[i] = '*';
		} else {
			control->di.dpb_state[i] = '-';
		}
	}
}
