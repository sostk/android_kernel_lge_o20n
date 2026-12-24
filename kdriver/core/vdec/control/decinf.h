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

#ifndef _DEC_INF_H_
#define _DEC_INF_H_

#include "control.h"
#include "include/vdec_kapi.h"

enum _CONTROL_DEC_CMD {
	CONTROL_DEC_INIT,
	CONTROL_DEC_DEINIT,
	CONTROL_DEC_SUSPEND,
	CONTROL_DEC_RESUME,
	CONTROL_DEC_OPEN_CHECK,
	CONTROL_DEC_OPEN,
	CONTROL_DEC_CLOSE,
	CONTROL_DEC_RESET,
	CONTROL_DEC_DECODE,
	CONTROL_DEC_FLUSH,
	CONTROL_DEC_CLEAR,
	CONTROL_DEC_CHECK,
	CONTROL_DEC_CONVERT,
	CONTROL_DEC_INVALID,
	CONTROL_DEC_CMD_MAX = CONTROL_DEC_CONVERT,
};
typedef enum _CONTROL_DEC_CMD CONTROL_DEC_CMD_T;

enum _CONTROL_DEC_DISPLAY_FLAG {
	CONTROL_DEC_NORMAL_DISPLAY,
	CONTROL_DEC_TOP_ONLY_DISPLAY,
	CONTROL_DEC_BOTTOM_ONLY_DISPLAY,
	CONTROL_DEC_IGNORE_DISPLAY
};
typedef enum _CONTROL_DEC_DISPLAY_FLAG CONTROL_DEC_DISPLAY_FLAG_T;

enum _CONTROL_NOTI_TYPE {
	CONTROL_NOTI_SUCCESS,
	CONTROL_NOTI_DISPLAY,
	CONTROL_NOTI_DEC_ERROR,
	CONTROL_NOTI_CPB_EMPTY,
	CONTROL_NOTI_HEADER_NOT_FOUND,
	CONTROL_NOTI_NOT_SUPPORTED,
	CONTROL_NOTI_LACK_OF_RESOURCES,
	CONTROL_NOTI_DPB_FULL,
	CONTROL_NOTI_FRAME_SKIP,
	CONTROL_NOTI_SKIP_EMPTY,
	CONTROL_NOTI_REQUEST_AU,
	CONTROL_NOTI_END_OF_STREAM,
	CONTROL_NOTI_REQUEST_RESCHEDULE,
	CONTROL_NOTI_FORBIDDEN_STRM,
	CONTROL_NOTI_INVALID,
};
typedef enum _CONTROL_NOTI_TYPE CONTROL_NOTI_T;

struct control_dec_frame_addr {
	unsigned int y;
	unsigned int y_bottom;
	unsigned int cb;
	unsigned int cb_bottom;
	unsigned int cr;
};
typedef struct control_dec_frame_addr control_dec_frame_addr_t;

struct control_dec_framerate {
	unsigned int res;
	unsigned int div;
	bool variable;
};
typedef struct control_dec_framerate control_dec_framerate_t;

struct control_dec_display_info {
	VDEC_MAP_T map_type;
	unsigned int error_rate;
	CONTROL_PICTURE_TYPE_T pic_type;
	CONTROL_DEC_DISPLAY_FLAG_T flag;
	unsigned int consumed_au_size;
	int qp;
	bool film_grain_mode;
};
typedef struct control_dec_display_info control_dec_display_info_t;

struct control_dec_privdata {
	void *addr;
	unsigned int size;
};
typedef struct control_dec_privdata control_dec_privdata_t;

struct control_dec_vui {
	bool overscan_info_present;
	bool overscan_appropriate;
	unsigned int colour_primaries;
	unsigned int transfer_characteristics;
	unsigned int matrix_coefficients;
	bool video_full_range_flag;
};
typedef struct control_dec_vui control_dec_vui_t;

struct control_dec_sei {
	int pic_timing_struct;
};
typedef struct control_dec_sei control_dec_sei_t;

struct control_dec_sei_hdr {
	unsigned int display_primaries_x[3];
	unsigned int display_primaries_y[3];
	unsigned int white_point_x;
	unsigned int white_point_y;
	unsigned int max_display_mastering_luminance;
	unsigned int min_display_mastering_luminance;
	unsigned int max_content_light_level;
	unsigned int max_pic_average_light_level;
	unsigned int hdr_transfer_characteristics_idc;
};
typedef struct control_dec_sei_hdr control_dec_sei_hdr_t;

struct control_dec_hdr {
	unsigned int color_primaries;
	unsigned int transfer_characteristics;
	unsigned int matrix_coefficients;
};
typedef struct control_dec_hdr control_dec_hdr_t;

struct control_dec_crop {
	unsigned int left;
	unsigned int right;
	unsigned int top;
	unsigned int bottom;
};
typedef struct control_dec_crop control_dec_crop_t;

struct control_dec_mpeg2 {
	unsigned int display_aspect_ratio;
	unsigned int bar_left;
	unsigned int bar_right;
	unsigned int bar_top;
	unsigned int bar_bottom;
	unsigned int pic_struct;
	bool top_field_first;
	bool repeat_first_field;
	int disp_width;
	int disp_height;
	unsigned int active_fmt_desc;
};
typedef struct control_dec_mpeg2 control_dec_mpeg2_t;

struct control_dec_mpeg4 {
	unsigned int aspect_ratio_info;
	unsigned int aspect_ratio_width;
	unsigned int aspect_ratio_height;
	bool top_field_first;
};
typedef struct control_dec_mpeg4 control_dec_mpeg4_t;

struct control_dec_h264 {
	unsigned int aspect_ratio_idc;
	unsigned int aspect_ratio_width;
	unsigned int aspect_ratio_height;
	unsigned int crop_left;
	unsigned int crop_right;
	unsigned int crop_top;
	unsigned int crop_bottom;
	bool top_field_first;
	bool fixed_framerate;
	unsigned int active_fmt_desc;
	control_dec_vui_t vui;
	control_dec_sei_t sei;
};
typedef struct control_dec_h264 control_dec_h264_t;

struct control_dec_vc1 {
	unsigned int aspect_ratio;
	unsigned int aspect_ratio_width;
	unsigned int aspect_ratio_height;
	bool top_field_first;
	bool repeat_first_field;
};
typedef struct control_dec_vc1 control_dec_vc1_t;

struct control_dec_rv {
	unsigned int aspect_ratio;
	unsigned int aspect_ratio_width;
	unsigned int aspect_ratio_height;
};
typedef struct control_dec_rv control_dec_rv_t;

struct control_dec_avs {
	unsigned int display_aspect_ratio;
	bool top_field_first;
	bool repeat_first_field;
};
typedef struct control_dec_avs control_dec_avs_t;

struct control_dec_hevc {
	unsigned int aspect_ratio_idc;
	unsigned int aspect_ratio_width;
	unsigned int aspect_ratio_height;
	unsigned int crop_left;
	unsigned int crop_right;
	unsigned int crop_top;
	unsigned int crop_bottom;
	control_dec_vui_t vui;
	control_dec_sei_t sei;
	control_dec_sei_hdr_t sei_hdr;
};
typedef struct control_dec_hevc control_dec_hevc_t;
typedef control_dec_hevc_t control_dec_shvc_t;

struct control_dec_frame_info {
	control_frame_size_t size;
	control_dec_frame_addr_t addr;
	control_dec_framerate_t rate;
	control_dec_display_info_t disp_info;
	control_dec_hdr_t hdr_info;
	control_dec_privdata_t userdata;
	control_dec_privdata_t ts_private;
	control_dec_privdata_t dec_ts_private;
	control_dec_crop_t crop;

	union {
		control_dec_mpeg2_t mpeg2;
		control_dec_mpeg4_t mpeg4;
		control_dec_h264_t h264;
		control_dec_vc1_t vc1;
		control_dec_rv_t rv;
		control_dec_avs_t avs;
		control_dec_hevc_t hevc;
		control_dec_shvc_t shvc;
	};
};
typedef struct control_dec_frame_info control_dec_frame_info_t;

struct control_dec_seq_info {
	unsigned int num_of_frames;
	bool interlaced;
	bool low_delay;
};
typedef struct control_dec_seq_info control_dec_seq_info_t;

struct control_dec_result {
	bool dec_success;
	CONTROL_NOTI_T noti;
	int display_idx;
	int decoded_idx;
	CONTROL_PICTURE_TYPE_T pic_type;
	unsigned int dec_time;
	unsigned int hw_dec_time;
	unsigned int read_ptr;
	control_dec_frame_info_t fi;
};
typedef struct control_dec_result control_dec_result_t;

typedef void (*control_dec_callback)(void *handler,
									 control_dec_result_t *result);

union control_dec_info {
	control_dec_callback cb;
	struct {
		unsigned int handle;
		control_open_info_t *oi;
		control_dec_seq_info_t si;
		void *handler; /* control_t */
		void *priv;
		int frame_idx;
		bool ready;
		bool running;
		unsigned int reset_addr;
		unsigned int write_addr;
		unsigned int stream_end_addr;
		VDEC_SCAN_TYPE_T scan_mode;
		bool nal_decode;
		void *priv_data;
		unsigned int es_addr;
		unsigned int es_size;
		unsigned int cpb_paddr;
		unsigned int cpb_size;
		struct ves_nal_list *nal_list;
	};
};
typedef union control_dec_info control_dec_info_t;

typedef int (*control_dec_execute)(CONTROL_DEC_CMD_T command,
								   control_dec_info_t *dec);

struct control_core_info {
	struct list_head list;
	const char *name;
	control_dec_execute execute;
};
typedef struct control_core_info control_core_info_t;

int control_register_core(const char *name, control_dec_execute execute);
int control_unregister_core(const char *name);

#endif /* _DEC_INF_H_ */
