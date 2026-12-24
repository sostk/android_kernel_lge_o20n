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

#ifndef _VDEC_INTERNAL_TYPES_H_
#define _VDEC_INTERNAL_TYPES_H_

#define VDEC_NUM_OF_MAX_DPB (64)

enum _VDEC_CODEC {
	VDEC_CODEC_MPEG2_HP,
	VDEC_CODEC_MPEG4_ASP,
	VDEC_CODEC_H263,
	VDEC_CODEC_H263_SORENSON,
	VDEC_CODEC_XVID,
	VDEC_CODEC_DIVX3,
	VDEC_CODEC_DIVX4,
	VDEC_CODEC_DIVX5,
	VDEC_CODEC_H264_HP,
	VDEC_CODEC_H264_MVC,
	VDEC_CODEC_VC1_RCV_V1,
	VDEC_CODEC_VC1_RCV_V2,
	VDEC_CODEC_VC1_ES,
	VDEC_CODEC_RVX,
	VDEC_CODEC_AVS,
	VDEC_CODEC_THEORA,
	VDEC_CODEC_VP3,
	VDEC_CODEC_VP8,
	VDEC_CODEC_HEVC,
	VDEC_CODEC_SHVC,
	VDEC_CODEC_VP9,
	VDEC_CODEC_AVS2,
	VDEC_CODEC_AV1,

	VDEC_CODEC_MAX,
	VDEC_CODEC_INVALID,
	VDEC_CODEC_MIN = VDEC_CODEC_MPEG2_HP,
};
typedef enum _VDEC_CODEC VDEC_CODEC_T;

enum _VDEC_PICTURE_TYPE {
	VDEC_PICTURE_I,
	VDEC_PICTURE_P,
	VDEC_PICTURE_B,
};
typedef enum _VDEC_PICTURE_TYPE VDEC_PICTURE_TYPE_T;

enum _VDEC_SCAN_TYPE {
	VDEC_SCAN_ALL,
	VDEC_SCAN_I,
	VDEC_SCAN_IP,
	VDEC_SCAN_FIRST_I,
	VDEC_SCAN_REFERENCED,
	VDEC_SCAN_DISH_TRICK,
};
typedef enum _VDEC_SCAN_TYPE VDEC_SCAN_TYPE_T;

enum _VDEC_SHVC_TARGET_LAYER_ID {
	VDEC_SHVC_BASE_LAYER,
	VDEC_SHVC_ENHANCE_LAYER,
	VDEC_SHVC_ENHANCE_INVALID,
};
typedef enum _VDEC_SHVC_TARGET_LAYER_ID VDEC_SHVC_TARGET_LAYER_ID_T;

enum _VDEC_MAP_T {
	VDEC_MAP_LINEAR = 0,
	VDEC_MAP_TILED_HEVC = 3,
	VDEC_MAP_TILED_HEVC10 = 4,
	VDEC_MAP_TILED_8X4 = 5, /* g1 */
	VDEC_MAP_FBC_AV1_8BIT = 8,
	VDEC_MAP_FBC_AV1_10BIT = 9,
	VDEC_INVALID
};
typedef enum _VDEC_MAP_T VDEC_MAP_T;

/*
 vdec / vo 사이에서 추가되는 interface는 아래 구조체를 이용한다.
*/
struct frame_extra_info {
	VDEC_MAP_T map_type;
	VDEC_CODEC_T codec_type;
	VDEC_PICTURE_TYPE_T pic_type;
	unsigned int consumed_au_size;
	int qp;
	BOOLEAN is_fgs_mode; // film grain synthesis
};
typedef struct frame_extra_info frame_extra_info_t;

#define LUMA_GRAIN_BLOCK_ROW 73
#define LUMA_GRAIN_BLOCK_COL 82
#define CB_GRAIN_BLOCK_ROW 38
#define CB_GRAIN_BLOCK_COL 44

struct generate_grain_block_info {
	uint32_t grain_block;
	uint32_t ar_coeffs;
	int bitdepth;
	uint8_t num_y_points;
	uint8_t num_cb_points;
	uint8_t num_cr_points;
	int grain_scale_shift;
	int ar_coeff_lag;
	int ar_coeff_shift;
	int grain_min;
	int grain_max;
	uint8_t chroma_scaling_from_luma;
	uint16_t random_seed;
};

#endif /* _VDEC_INTERNAL_TYPES_H_ */
