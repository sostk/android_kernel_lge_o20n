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

#ifndef _CONTROL_HELPER_H_
#define _CONTROL_HELPER_H_

#include "control.h"
#include "decinf.h"
#include "vdec_internal_types.h"

void make_relative_prime(unsigned int input[2], unsigned int output[2]);
void init_valid_frame_info_struct(control_t *control);
bool check_invalid_frame(control_t *control, control_dec_result_t *result);
void clear_invalid_frame(control_t *control, control_dec_result_t *result);
bool did_finish_check_invalid_frame(control_t *control);
void finish_check_invalid_frame(control_t *control);
char *get_interlace_string(CONTROL_DISPLAY_SCAN_TYPE_T type);
char *get_picture_type_string(CONTROL_PICTURE_TYPE_T pic_type);
char *get_codec_name(VDEC_CODEC_T codec);
char *get_state_str(CONTROL_STATE_T s);
void update_dpb_status(control_t *control);

#endif /* _CONTROL_HELPER_H_ */
