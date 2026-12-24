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

#ifndef _CONTROL_H_
#define _CONTROL_H_

#include <linux/list.h>
#include <linux/types.h>
#include <linux/timer.h>
#include <linux/kfifo.h>
#include <linux/wait.h>
#include <linux/mutex.h>

#include "decoded_q.h"
#include "ves/ves.h"
#include "ves/ves_auib.h"
#include "ves/ves_cpb.h"
#include "vds/disp_clear_q.h"
#include "vdec_internal_types.h"

#define CONTROL_MAX_DPB_SIZE (64)
#define CONTROL_MAX_ID (128)
#define CONTROL_INVALID_TIMESTAMP (-1)
#define CONTROL_INITIAL_DPB_SIZE (0)
#define CONTROL_UNKNOWN_PTS (0xFFFFFFFE)
#define CONTROL_INVALID_HANDLE (-1)
#define CONTROL_FEED_WAIT_THRESHOLD (900000) // 10s to 90k tick
#define CONTROL_FEED_NUM_THRESHOLD (450)
#define CONTROL_WATCHDOG_TIME (100)
#define CONTROL_RESET_THRESHOLD (18000) // 200ms to 90k tick
#define CONTROL_NUM_OF_SEARCH_I_LIVE (0)
#define CONTROL_NUM_OF_SEARCH_I_FILE (20)
#define CONTROL_NUM_OF_SEARCH_P_LIVE (120)
#define CONTROL_NUM_OF_SEARCH_P_FILE (240)
#define CONTROL_INVALID_FRAME_INDEX (-1)
#define CONTROL_AUD_LENTGH (8)
#define BL_IDX (0)
#define EL_IDX (1)

#ifdef __XTENSA__
#define CONTROL_WQ_TYPE (0)
#else
#define CONTROL_WQ_TYPE (WQ_HIGHPRI)
#endif

#define GET_SIZE(_start, _end, _total)                                         \
	((_start > _end) ? _total - (_start - _end) : _end - _start)
#define GET_DIFF(_a, _b) ((_a > _b) ? _a - _b : _b - _a)

typedef void (*control_state_changed)(void *priv);

enum _CONTROL_CONFIG {
	CONTROL_NO_DELAY = (1 << 0),
	CONTROL_SINGLE_FRM_DEC = (1 << 1),
	CONTROL_ULTRA_HD = (1 << 2),
	CONTROL_LIVE_CHANNEL = (1 << 3),
	CONTROL_USE_PVR = (1 << 4),
	CONTROL_NO_DPB_COMP = (1 << 5),
	CONTROL_DOLBY_VISION = (1 << 7),
	CONTROL_USE_PRESCAN = (1 << 8),
	CONTROL_DOVI_BL = (1 << 9),
	CONTROL_DOVI_EL = (1 << 10),
	CONTROL_HFR = (1 << 11),
	CONTROL_HFR_2PID = (1 << 12),
	CONTROL_USE_RASTER_MAP = (1 << 13),
	CONTROL_ADV_MODEL = (1 << 14),
	CONTROL_8K = (1 << 15),
	CONTROL_ULTRA_HD_CONT = (1 << 16),
	CONTROL_MONOPOLIZE = (1 << 17),
	CONTROL_HFR_SEAMLESS = (1 << 18),
	CONTROL_R2R = (1 << 24),
};
typedef enum _CONTROL_CONFIG CONTROL_CONFIG_T;

enum _CONTROL_OPEN_DECODER {
	CONTROL_DEC_G1,
	CONTROL_DEC_G2,
	CONTROL_DEC_HEVC,
	CONTROL_DEC_SHVC,
};
typedef enum _CONTROL_OPEN_DECODER CONTROL_OPEN_DECODER_T;

enum _CONTROL_STATE {
	CONTROL_NULL,
	CONTROL_PLAY,
	CONTROL_READY,
	CONTROL_STOP,
};
typedef enum _CONTROL_STATE CONTROL_STATE_T;

enum _CONTROL_TIMESTAMP_ORDER {
	CONTROL_TIMESTAMP_UNDEFINED,
	CONTROL_TIMESTAMP_PTS_ORDER,
	CONTROL_TIMESTAMP_DTS_ORDER,
};
typedef enum _CONTROL_TIMESTAMP_ORDER CONTROL_TIMESTAMP_ORDER_T;

enum _CONTROL_DECODER_STATUS_FLAG {
	CONTROL_DECODER_NORMAL,
	CONTROL_DECODER_SEQ_INIT_FAILED,
	CONTROL_DECODER_RESOURCE_LACK,
};
typedef enum _CONTROL_DECODER_STATUS_FLAG CONTROL_DECODER_STATUS_FLAG_T;

enum _CONTROL_DISPLAY_SCAN_TYPE {
	CONTROL_DISPLAY_SCAN_TOP_FIRST = decoded_buffer_interlace_top_first,
	CONTROL_DISPLAY_SCAN_BOTTOM_FIRST = decoded_buffer_interlace_bottom_first,
	CONTROL_DISPLAY_SCAN_PROGRESSIVE = decoded_buffer_interlace_none,
	CONTROL_DISPLAY_SCAN_TOP_ONLY = decoded_buffer_interlace_top_only,
	CONTROL_DISPLAY_SCAN_BOTTOM_ONLY = decoded_buffer_interlace_bottom_only,
};
typedef enum _CONTROL_DISPLAY_SCAN_TYPE CONTROL_DISPLAY_SCAN_TYPE_T;

enum _CONTROL_DISPLAY_3D {
	CONTROL_DISPLAY_3D_LEFT = decoded_buffer_multi_picture_left,
	CONTROL_DISPLAY_3D_RIGHT = decoded_buffer_multi_picture_right,
	CONTROL_DISPLAY_3D_NONE = decoded_buffer_multi_picture_none,
};
typedef enum _CONTROL_DISPLAY_3D CONTROL_DISPLAY_3D_T;

enum _CONTROL_PICTURE_TYPE {
	CONTROL_PICTURE_I = decoded_buffer_picture_type_i,
	CONTROL_PICTURE_P = decoded_buffer_picture_type_p,
	CONTROL_PICTURE_B = decoded_buffer_picture_type_b,
};
typedef enum _CONTROL_PICTURE_TYPE CONTROL_PICTURE_TYPE_T;

enum _CONTROL_FRAME_OVERSCAN {
	CONTROL_FRAME_OVERSCAN_OFF,
	CONTROL_FRAME_OVERSCAN_ON,
	CONTROL_FRAME_OVERSCAN_UNSPECIFIED,
};
typedef enum _CONTROL_FRAME_OVERSCAN CONTROL_FRAME_OVERSCAN_T;

enum _CONTROL_LOGM_USER_LEVEL {
	log_level_trace_ts = 1,
};
typedef enum _CONTROL_LOGM_USER_LEVEL CONTROL_LOGM_USER_LEVEL_T;

struct control_frame_size {
	unsigned int stride;
	unsigned int width;
	unsigned int height;
};
typedef struct control_frame_size control_frame_size_t;

struct control_au {
	unsigned int start;
	unsigned int end;
	unsigned int size;
	unsigned long long ts;
	unsigned int error;
	bool eos;
	LX_VAU_T type;
	void *priv;
	struct list_head node;
	/* to support 2pid hfr */
	ves_t *ves;
	struct ves_nal_list *nal_list;
};
typedef struct control_au control_au_t;

struct control_meta {
	void *meta_buf;
	unsigned int size;
	unsigned long long ts;
	struct list_head node;
};
typedef struct control_meta control_meta_t;

struct control_open_info {
	ves_t *ves;
	ves_t *ves2;
	void *priv;
	VDEC_CODEC_T codec;
	unsigned int cpb_addr;
	unsigned int cpb_size;
	clear_q_t *clear_q;
	decoded_q_t *decoded_q;
	CONTROL_CONFIG_T config;
	control_state_changed state_changed;
	unsigned int framerate_container_num;
	unsigned int framerate_container_den;
	unsigned int hfr_id;
	VDEC_SHVC_TARGET_LAYER_ID_T shvc_target_layer_id;
	int max_temporal_id;
	bool has_cpb_wrap;
};
typedef struct control_open_info control_open_info_t;

struct control_debug_info {
	int step_count;
	unsigned int consumed_au;
	unsigned int consumed_size;
	unsigned int displayed_pic;
	unsigned int width;
	unsigned int height;
	unsigned int total_decoding_time;
	unsigned int total_consumed_au;
	unsigned int total_consumed_size;
	unsigned int total_displayed_pic;
	unsigned int num_of_decoded_with_errors;
	unsigned int last_reported_pts;
	unsigned int framerate;
	unsigned int feed_count;
	unsigned long long last_reported_ts;
	unsigned long long total_played_time;
	unsigned long long last_pts;
	unsigned long long accumulated_au_size;
	char *codec;
	char *interlaced;
	char dpb_state[CONTROL_MAX_DPB_SIZE + 1];
};
typedef struct control_debug_info control_debug_info_t;

struct control_timestamp_info {
	void *priv;
	CONTROL_TIMESTAMP_ORDER_T order;
	long long prev_feed_ts;
	long long ref_ts[CONTROL_MAX_DPB_SIZE];
	struct kfifo fifo;
	unsigned int ts_gap_average_in_nano_tick;
};
typedef struct control_timestamp_info control_timestamp_info_t;

struct control_au_info {
	LX_VDEC_PICD_T au_info;
	struct list_head node;
};
typedef struct control_au_info control_au_info_t;

struct control_valid_frame_info {
	unsigned int num_of_search;
	int first_frame_index;
	unsigned int garbage_frames_bit;
	unsigned int valid_threshold;
};
typedef struct control_valid_frame_info control_valid_frame_info_t;

struct control_feed_info {
	unsigned int reset_addr;
	unsigned int write_addr;
	unsigned int nal_start_addr;
	unsigned int stream_end_addr;
	unsigned int es_addr;
	unsigned int es_size;
	void *priv;
	struct ves_nal_list *nal_list;
};
typedef struct control_feed_info control_feed_info_t;

struct control_pre_display_info {
	int frame_pack_arrangement;
	int pic_timing_struct;
};
typedef struct control_pre_display_info control_pre_display_info_t;

struct control_aud_info {
	phys_addr_t paddr;
	void *vaddr;
	unsigned int size;
};
typedef struct control_aud_info control_aud_info_t;

struct control {
	CONTROL_STATE_T state;
	CONTROL_DECODER_STATUS_FLAG_T dec_status;
	VDEC_SCAN_TYPE_T scan_mode;

	bool dpb_full;
	bool flushed;
	bool remained_data;
	bool starved;
	bool output_empty;
	bool skip_input;
	bool frame_cleared;
	bool feed_eos;
	bool force_schedule;
	bool running;
	bool use_pts;
	bool initial_2pid_hfr_processed; /* 2pid hfr related */
	bool stream_wrap[2]; /* 2pid hfr related */
	bool last_nal_fed;

	int id;
	unsigned int num_of_dpb;
	unsigned int num_of_dq_occupied;
	unsigned int dec_retry_counter;
	unsigned long long decoded_flags;
	unsigned int frame_flags[CONTROL_MAX_DPB_SIZE];
	unsigned int feed_counter;
	unsigned int feed_start_time;
	unsigned int discont_total;
	unsigned int last_feed_ptr;
	unsigned int prev_feed_ptr;
	unsigned int eos_wait_counter;
	unsigned int prev_read_ptr;
	unsigned int popping_dts; /* 2pid hfr related */
	unsigned int prev_dts[2]; /* 2pid hfr related */

	struct timer_list ch_timer;
	control_open_info_t oi;
	control_timestamp_info_t ti;
	control_debug_info_t di;
	control_valid_frame_info_t vi;
	control_feed_info_t fi;
	control_pre_display_info_t pi;
	control_aud_info_t ai;
	void *dec; /* control_dec_info_t * */
	void *core; /* control_core_info_t * */

	struct list_head list;
	struct list_head au_list; // for prescan
	struct work_struct monitor_work;
	struct work_struct check_work;
	struct work_struct feed_work;
	struct mutex monitor_cb_lock;
	struct mutex au_list_lock;
	wait_queue_head_t wait_state_change;
	frame_extra_info_t extra_info[CONTROL_MAX_DPB_SIZE];
	struct list_head meta_list; /* dolby meta list */
	struct mutex meta_list_lock;
};
typedef struct control control_t;

void init_control(void);
void cleanup_control(void);
control_t *open_control(control_open_info_t *oi);
int close_control(control_t *control);
int reset_control(control_t *control);
int start_control(control_t *control);
int kick_control(control_t *control);
int flush_decoder(control_t *control);
int flush_control(control_t *control);
void stop_control_state(control_t *control);
int stop_control(control_t *control);
int suspend_control(void);
int resume_control(void);
void control_set_scan_mode(control_t *control, VDEC_SCAN_TYPE_T mode);
void control_set_max_temporal_id(control_t *control, int max_temporal_id);

#endif /* _CONTROL_H_ */
