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

#ifndef _PDEC_HAL_H_
#define _PDEC_HAL_H_

#include "vdec_type_defs.h"

#define PDEC_AUI_SIZE 0x10
#define PDEC_AUIB_CEILING_16BYTES(_addr) (((_addr) + 0xF) & (~0xF))
#define PDEC_AUIB_BOTTOM_16BYTES(_addr) (((_addr) + 0x0) & (~0xF))

#define PDEC_AUIB_NEXT_START_OFFSET(_offset, _auibsize)                        \
	((((_offset) + PDEC_AUI_SIZE) >= (_auibsize)) ? 0 :                        \
													(_offset) + PDEC_AUI_SIZE)
#define PDEC_AUIB_NEXT_START_ADDR(_addr, _base, _auibsize)                     \
	((((_addr) + PDEC_AUI_SIZE) >= ((_base) + (_auibsize))) ?                  \
			 (_base) :                                                         \
			 (_addr) + PDEC_AUI_SIZE)
#define PDEC_AUIB_PREV_START_OFFSET(_offset, _auibsize)                        \
	(((_offset) == 0) ? (_auibsize)-PDEC_AUI_SIZE : (_offset)-PDEC_AUI_SIZE)
#define PDEC_AUIB_PREV_START_ADDR(_addr, _base, _auibsize)                     \
	(((_addr) == (_base)) ? (_base) + (_auibsize)-PDEC_AUI_SIZE :              \
							(_addr)-PDEC_AUI_SIZE)

// AU Type
typedef enum {
	AU_SEQUENCE_HEADER = 0x1,
	AU_SEQUENCE_END,
	AU_PICTURE_I,
	AU_PICTURE_P,
	AU_PICTURE_B_NOSKIP,
	AU_PICTURE_B_SKIP,
	AU_PICTURE_PB,
	AU_SEPARATE_SLICE,
	AU_USERDEFINED_0 = AU_SEPARATE_SLICE,
	AU_USERDEFINED_1,
	AU_USERDEFINED_2,
	AU_USERDEFINED_3,
	AU_USERDEFINED_4,
	AU_USERDEFINED_5,
	AU_USERDEFINED_6,
} PDEC_AU_TYPE;

// AU Type for HEVC
typedef enum {
	AU_HEVC_VPS = 0x1,
	AU_HEVC_SPS,
	AU_HEVC_PPS,
	AU_HEVC_SEI,
	AU_HEVC_SLICE_SEGMENT,
	AU_HEVC_AUD,
	AU_HEVC_EOS,
	AU_HEVC_EOB,
	AU_HEVC_FD,
} PDEC_HEVC_AU_TYPE;

typedef enum {
	PDEC_SKIP_NON_FRAME = 0,
	PDEC_SKIP_B_FRAME,
	PDEC_SKIP_BP_FRAME,
} PDEC_SKIP_FRAME_T;

typedef enum {
	PDEC_CODEC_H264,
	PDEC_CODEC_VC1,
	PDEC_CODEC_MPEG2,
	PDEC_CODEC_MPEG4,
	PDEC_CODEC_RVx,
	PDEC_CODEC_AVS,
	PDEC_CODEC_HEVC,
	PDEC_CODEC_JPEG = 8,
	PDEC_CODEC_AVS2,
	PDEC_CODEC_INVALID,
} PDEC_CODEC_T;

typedef struct {
	// PDEC AU Indexing Information
	/* AU_INFO_1
        cmd bit field
        Access Unit Type : 4,// 0: 3
        : 1,// 4
        gop header: 1,// 5
        not valid vbv dealy: 1,// 6
        stcc discont flag: 1,// 7
        CHB Valid: 1,// 8
        Start Address of Access Unit:23;// 9:31
     */
	uint8_t type;
	bool gop_header;
	bool stc_discontinuity;
	bool intra_pic_detect;
	uint32_t start_addr;

	/*AU_INFO_2
     */
	uint32_t dts;

	/*AU_INFO_3
     */
	uint32_t pts;

	/*AU_INFO_4
     */
	uint32_t dts_pts_flag;
} pdec_aui_t;

void pdec_init(void);
void pdec_reset(uint8_t pdec);
void pdec_flush(uint8_t pdec);
void pdec_enable(uint8_t pdec);
void pdec_disable(uint8_t pdec);
void pdec_set_codec(uint8_t pdec, PDEC_CODEC_T codec);
void pdec_enable_store_on_vps_sps(uint8_t pdec);
void pdec_disable_store_on_vps_sps(uint8_t pdec);
void *pdec_get_latest_decoded_aui(uint8_t pdec, pdec_aui_t *pdec_aui);
uint32_t pdec_get_stc(uint8_t pdec);

void pdec_cpb_init(uint8_t pdec, uint32_t cpb_base, unsigned int cpb_size);
void pdec_cpb_set_virt_base(uint8_t pdec, void *virt_base);
uint32_t pdec_cpb_get_wptr(uint8_t pdec);
uint32_t pdec_cpb_get_rptr(uint8_t pdec);
void pdec_cpb_set_rptr(uint8_t pdec, uint32_t rptr);
void pdec_cpb_set_buf_alevel(uint8_t pdec, unsigned int afull,
							 unsigned int aempty);
uint32_t pdec_cpb_get_buf_level(uint8_t pdec);
uint32_t pdec_cpb_get_buf_status(uint8_t pdec);
void pdec_cpb_almost_full(uint8_t pdec);
void pdec_cpb_almost_empty(uint8_t pdec);

void pdec_auib_set_buf_alevel(uint8_t pdec, unsigned int afull,
							  unsigned int aempty);
void pdec_auib_init(uint8_t pdec, uint32_t auib_base, unsigned int auib_size);
void pdec_auib_set_virt_base(uint8_t pdec, void *auib_virt_base);
uint32_t pdec_auib_get_wptr(uint8_t pdec);
void pdec_auib_set_rptr(uint8_t pdec, uint32_t rptr);
void pdec_auib_almost_full(uint8_t pdec);
void pdec_auib_almost_empty(uint8_t pdec);

#endif /* _PDEC_HAL_H_ */
