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

#ifndef _VES_DRV_H_
#define _VES_DRV_H_

/*------------------------------------------------------------------------------
    Control Constants
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
    File Inclusions
------------------------------------------------------------------------------*/
#include <linux/list.h>
#include <linux/wait.h>
#include <linux/timer.h>

#include "hal/pdec.h"
#include "vdec_type_defs.h"
#include "include/vdec_kapi.h"
/*------------------------------------------------------------------------------
    Constant Definitions
------------------------------------------------------------------------------*/
#define VES_ID_MAX (128)

/*------------------------------------------------------------------------------
    Type Definitions
------------------------------------------------------------------------------*/
typedef enum {
	VES_SRC_PDEC0,
	VES_SRC_PDEC1,
	VES_SRC_TVP,
	VES_SRC_FILEPLAY,
} VES_SRC;

typedef enum {
	VES_PIC_DETECTED = 0,
	VES_CPB_ALMOST_FULL = 1
} VES_UPDATED_REASON;

typedef enum {
	VES_OPTION_NON_BYTESTREAM,
	VES_OPTION_DISABLE_STORE_ON_VPSSPS,
	VES_OPTION_DOLBY_VISION,
	VES_OPTION_TEST_APP,
} VES_OPTION;

typedef enum {
	VES_AU_HEADER,
	VES_AU_DATA,
	VES_AU_META,
	VES_AU_EOS,
} VES_AU_TYPE;

typedef void (*ves_event_t)(void *arg, VES_UPDATED_REASON reason);

struct ves_dolby_meta {
	void *meta_buf;
	unsigned int size;
	unsigned long long ts;
	struct list_head node;
};
typedef struct ves_dolby_meta ves_dolby_meta_t;

typedef struct {
	uint32_t addr; ///< address of buffer ( physical or logical )
	unsigned int length; ///< length of buffer
} cpb_mem_buf_t;

typedef struct {
	// LQ AU Indexing Information
	/*  AU_INFO_1
        Access Unit Type            : 4,    //   0: 3
        End Address Check Mode  : 4,    //   4: 5
        : 2,    //   6: 7
        Flush Befor Run         : 1,    //   8
        Start Address of Access Unit    :23;    //   9:31
     */
	uint32_t start_addr; // 512bytes aligned size
	VES_AU_TYPE type;

	bool chb_valid;
	bool stc_discontinuity;
	bool gop_header;
	bool wrap_around;

	/*  AU_INFO_2
DTS                     :28,    //   0:27
: 1,    //  28
Ignore STD DTS Matching : 1,    //  29
WaitSync0               : 1,    //  30
WaitSync1               : 1,    //  31
     */
	uint32_t dts; // real size

	/*  AU_INFO_3
PTS                         :28,    //   0:27
PTS Error                   : 1,    //  28
: 3,    //  29:31
     */
	union {
		unsigned long long pts;
		unsigned long long timestamp;
	};

	uint32_t dts_pts_flag;
	unsigned int au_pair_check;
	uint32_t uid;
	unsigned int frame_num;

	/*  AU_INFO_4
        AUI next address            :32,    //   0:31
     */
	uint32_t end_addr;
	unsigned int size;

	//for Buffered Play Path
	unsigned int frame_rate_res;
	unsigned int frame_rate_div;

	bool align_512bytes;
	bool last_nal;
	struct ves_nal_list *nal_list;
} ves_au_t;

typedef struct {
	spinlock_t lock;

	struct list_head area_list;
	unsigned int area_count;
	unsigned int unit_area; // constant
	unsigned int buf_size;

	uint32_t wr_offset; // variable
	uint32_t rd_offset; // variable

	// for Debug
	unsigned int max_peak_num; // max peak num of aui
	unsigned int frame_num_prev; // previous frame number
} auib_swq_t;

typedef struct {
	uint32_t phy_base_addr; // constant
	uint32_t *virt_base_addr; // constant
	unsigned int buf_size; // constant

	uint32_t wr_offset; // variable
	uint32_t rd_offset; // variable

	uint32_t prev_pts;
} auib_hwq_t;

typedef struct {
	unsigned int id;

	enum {
		VES_NULL = 0,
		VES_READY = 10,
		VES_PLAY = 20,
		VES_PAUSE = 30,
		VES_SUSPEND = 40,
	} state;

	struct {
		LX_VDEC_CODEC_T codec;
		bool align_512bytes;
		bool non_byte_stream;
		bool disable_store_on_vps_sps;
		bool dolby_vision;
		bool test_app;
	} config;

	VES_SRC src;
	PDEC_CODEC_T pdec_codec;
	bool tvp;
	bool hw_path;

	struct {
		auib_hwq_t *hwq;
		auib_swq_t *swq;

		unsigned int uid_counter;
		wait_queue_head_t wq;
	} auib;

	struct {
		uint32_t base;
		void *virt_base;

		unsigned int size;

		uint32_t wr_offset;
		uint32_t rd_offset;
		uint32_t rs_offset;
	} cpb;

	uint32_t temp_buf;
	void *virt_temp_buf;

	struct list_head list;
	ves_event_t buffer_updated;
	void *buffer_updated_arg;

	struct {
		unsigned int detected_count;
		unsigned int detected_count_irq;
		unsigned int header_detected_count;
		unsigned long long start_clock;
		unsigned long long header_detected_clock;
		struct timer_list picdetect_timer;
		bool no_input;
		unsigned int auib_overflow_print_count;
	} debug;

	struct mutex dolby_meta_list_lock;
	struct list_head dolby_meta_list; /* dolby meta list */

	struct mutex nal_list_lock;
	struct list_head nal_list_head; /* nal list */
	unsigned int nal_list_count;

	unsigned long long timestamp_prev;
	unsigned long long accumulated_ts_gap;
	unsigned int data_arrived_count;
	unsigned int ts_gap_average_in_nano_tick;
	bool not_ascending_ts;
} ves_t;

struct ves_nal_list {
	unsigned int num;
	unsigned int nal_count;
	unsigned int nal_size[64];
	struct list_head node;
};

/*------------------------------------------------------------------------------
  Extern Function Prototype Declaration
  ------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
  Extern Variables
  ------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
  Generic Usage Functions
  ------------------------------------------------------------------------------*/
void ves_init(void);
ves_t *ves_open(VES_SRC src, LX_VDEC_CODEC_T codec, uint32_t cpb_addr,
				unsigned int cpb_size, ves_event_t updated, void *updated_arg);
void ves_close(ves_t *ves);
void ves_suspend(void);
void ves_resume(void);
void ves_reset(ves_t *ves);
void ves_start(ves_t *ves);
void ves_stop(ves_t *ves);
void ves_flush(ves_t *ves);
unsigned int ves_alloc_buffer(ves_t *ves, unsigned int size,
							  cpb_mem_buf_t *buf_front,
							  cpb_mem_buf_t *buf_back);
bool ves_update_pic(ves_t *ves, VES_AU_TYPE au_type, cpb_mem_buf_t *phys_buf0,
					cpb_mem_buf_t *phys_buf1, unsigned int frame_num,
					unsigned long long timestamp, bool last_nal,
					bool need_split, LX_VDEC_ES_DATA_NAL_LIST_T *nal_list);
void ves_set_option(ves_t *ves, VES_OPTION option, unsigned int value);
void ves_get_dolby_meta(ves_t *ves, ves_dolby_meta_t *buf);
void ves_remove_dolby_meta(ves_t *ves, unsigned long long ts);
unsigned int ves_get_ts_gap_average(ves_t *ves);
void ves_free_nal_list(ves_t *ves, struct ves_nal_list *nal_list);
bool ves_save_dolby_meta(ves_t *ves, cpb_mem_buf_t *phys_buf0,
						 cpb_mem_buf_t *phys_buf1,
						 unsigned long long timestamp);

#endif /* _VES_DRV_H_ */
