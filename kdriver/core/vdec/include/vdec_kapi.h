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

/**
 * @file
 *
 * application interface header for vdec device
 */

#ifndef _VDEC_KAPI_H_
#define _VDEC_KAPI_H_

#include <linux/ioctl.h>
#ifdef CONFIG_COMPAT
#include <linux/compat.h>
#endif

/**
 * Video Codec Type.
 * decoding formats supported by the Video decoder.
 */
enum _LX_VDEC_CODEC {
	LX_VDEC_CODEC_INVALID = -1,

	LX_VDEC_CODEC_H264_HP,
	LX_VDEC_CODEC_H264_MVC,
	LX_VDEC_CODEC_H263_SORENSON,
	LX_VDEC_CODEC_VC1_RCV_V1,
	LX_VDEC_CODEC_VC1_RCV_V2,
	LX_VDEC_CODEC_VC1_ES,
	LX_VDEC_CODEC_MPEG2_HP,
	LX_VDEC_CODEC_MPEG4_ASP,
	LX_VDEC_CODEC_XVID,
	LX_VDEC_CODEC_DIVX3,
	LX_VDEC_CODEC_DIVX4,
	LX_VDEC_CODEC_DIVX5,
	LX_VDEC_CODEC_RVX,
	LX_VDEC_CODEC_AVS,
	LX_VDEC_CODEC_VP8,
	LX_VDEC_CODEC_THEORA,
	LX_VDEC_CODEC_HEVC,
	LX_VDEC_CODEC_VP9,
	LX_VDEC_CODEC_AVS2,
	LX_VDEC_CODEC_AV1,
};
typedef enum _LX_VDEC_CODEC LX_VDEC_CODEC_T;

typedef enum {
	/** Video decoder input can be selected from system decoder 0. */
	LX_VDEC_SRC_SDEC0,

	/** Video decoder input can be selected from system decoder 1. */
	LX_VDEC_SRC_SDEC1,

	/** Video decoder input can be selected from system decoder 1. */
	LX_VDEC_SRC_SDEC2,

	/** Video decoder input is manually controlled by caller. */
	LX_VDEC_SRC_BUFF,

	/** Video decoder input is manually controlled by caller. */
	LX_VDEC_SRC_BUFFTVP,
} LX_VDEC_SRC_T;

typedef enum {
	/**
	 * Video decoder output shall be directed to Main Window of DE(Display
	 * Engine) */
	LX_VDEC_DST_DE0,

	/**
	 * Video decoder output shall be directed to Sub Window of DE(Display
	 * Engine) */
	LX_VDEC_DST_DE1,

	LX_VDEC_DST_DE2,
	LX_VDEC_DST_DE3,
	LX_VDEC_DST_DE4,
	LX_VDEC_DST_DE5,
	LX_VDEC_DST_DE6,
	LX_VDEC_DST_DE7,
	LX_VDEC_DST_DE_MAX = LX_VDEC_DST_DE7,

	/**
	 * Video decoder output shall be remains to DPB (Decoded Picture
	 * Buffer) not automatically passed to DE.  use this for thumbnail
	 * output. */
	LX_VDEC_DST_BUFF,
} LX_VDEC_DST_T;

typedef enum {
	/**
	 * Video decoder will be operated on the broadcast/DVR/file play
	 * configuration
	 * */
	LX_VDEC_OPMOD_NORMAL = 0,

	/**
	 * Video decoder will be operated on the channel browser , thumbnail
	 * and drip decoding configuration */
	LX_VDEC_OPMOD_ONE_FRAME,
} LX_VDEC_OPMODE_T;

typedef enum {
	LX_VDEC_MEMORY_FORMAT_RASTER,
	LX_VDEC_MEMORY_FORMAT_TILED,
} LX_VDEC_MEMORY_FORMAT_T;

typedef enum {
	LX_VDEC_OUTPUT_MAP_LINEAR,
	LX_VDEC_OUTPUT_MAP_TILED_MIXED_V,
	LX_VDEC_OUTPUT_MAP_TILED_FRAME_V,
	LX_VDEC_OUTPUT_MAP_TILED_HEVC,
	LX_VDEC_OUTPUT_MAP_TILED_HEVC10,
	LX_VDEC_OUTPUT_MAP_TILED_8x4,
	LX_VDEC_OUTPUT_MAP_TILED_4x4,
	LX_VDEC_OUTPUT_MAP_TILED_4x4_10,
} LX_VDEC_OUTPUT_MAP_TYPE_T;

typedef struct {
	unsigned int base_stc;
	unsigned int base_pts;
} LX_VDEC_BASETIME_T;

typedef struct {
	unsigned int stc;
	unsigned int mask;
} LX_VDEC_STC_T;

typedef struct {
	unsigned int addr;
	int size;
	int read_offset;
	int write_offset;
} LX_VDEC_BUFFER_INFO_T;

typedef LX_VDEC_BUFFER_INFO_T LX_VDEC_CPB_INFO_T;

typedef struct {
	unsigned int addr;
	int phys;
	int size;
} LX_VDEC_BUFFER_T;

typedef struct {
	unsigned int offset1;
	unsigned int size1;
	unsigned int offset2;
	unsigned int size2;
} LX_VDEC_BUFFER_OFFSET_T;

/**
 * Buffer status for VDEC input buffer ( CPB )
 * used LX_VDEC_IO_GET_BUFFER_STATUS
 */
typedef struct {
	unsigned int cpb_depth;
	unsigned int cpb_size;
	unsigned int auib_depth;
	unsigned int auib_size;
	unsigned int frame_count;
} LX_VDEC_IO_BUFFER_STATUS_T;

/**
 * Video Decoder Access Unit Type.
 * For update buffer write pointer for which type of this chunk of memory contains.
 * for LX_VDEC_IO_UPDATE_BUFFER_T::au_type
 */
typedef enum {
	LX_VAU_SEQH = 1, ///< Sequence Header
	LX_VAU_SEQE, ///< Sequence End.
	LX_VAU_DATA, ///< Picture Data.
} LX_VAU_T;

#define VDEC_UNKNOWN_TIMESTAMP 0xFFFFFFFFFFFFFFFFLL
#define PREFIX_DV_META (0x7C)

typedef struct {
	unsigned int UId; ///< Unique ID
	LX_VAU_T au_type; ///< access unit type of this chunk memory.
	unsigned int au_addr; ///< access unit address. in physical address.
	unsigned int au_size; ///< writing size should be multiple of 512 bytes.
	unsigned long long timestamp; ///< time stamp 1 ns.

	int frame_count;
} LX_VDEC_IO_UPDATE_BUFFER_T;

#define LX_VDEC_MAX_NAL_LIST 64

typedef struct {
	unsigned int UId; ///< Unique ID
	LX_VAU_T au_type; ///< access unit type of this chunk memory.
	unsigned int au_addr; ///< access unit address. in physical address.
	unsigned int au_size; ///< writing size should be multiple of 512 bytes.
	unsigned long long timestamp; ///< time stamp 1 ns.

	int frame_count;

	unsigned long long meta_nal_bit;
	unsigned int nal_count;
	unsigned int nal_size[LX_VDEC_MAX_NAL_LIST];
} LX_VDEC_IO_UPDATE_BUFFER_NAL_LIST_T;

typedef struct {
	unsigned long long timestamp;
	unsigned long long uid;
	unsigned int size;

	unsigned int buf1_offset;
	unsigned int buf1_size;

	/* for cpb wraparound */
	unsigned int buf2_offset;
	unsigned int buf2_size;

	LX_VAU_T au_type;

	int frame_count;
} LX_VDEC_ES_DATA_T;

typedef struct {
	unsigned long long timestamp;
	unsigned long long uid;
	unsigned int size;

	unsigned int buf1_offset;
	unsigned int buf1_size;

	/* for cpb wraparound */
	unsigned int buf2_offset;
	unsigned int buf2_size;

	LX_VAU_T au_type;

	int frame_count;

	unsigned long long meta_nal_bit;
	unsigned int nal_count;
	unsigned int nal_size[LX_VDEC_MAX_NAL_LIST];
} LX_VDEC_ES_DATA_NAL_LIST_T;

typedef struct {
	unsigned int src;
	unsigned int dest;
	unsigned int size;
} LX_VDEC_COPY_MEM_T;

typedef enum {
	lx_vdec_flags_pollerr = (1 << 0),

	/* vdc should copy DPB where user or I supplies. lx_vdec_flags_user_dpb
	 * also needed */
	lx_vdec_flags_copy_dpb = (1 << 1),

	/* user(middleware) will supply the DPB memory. no unref the displayed
	 * frame will be called */
	lx_vdec_flags_user_dpb = (1 << 2),

	/* UHD mode. video ES 가 UHD 스트림을 포함하고 있다. 혹은 UHD seamless
	 * 스트림이다.
	 */
	lx_vdec_flags_uhd_seemless = (1 << 3),
	lx_vdec_flags_uhd = (1 << 3),

	/* adec master mode on local clock mode. */
	lx_vdec_flags_adec_master = (1 << 4),

	/* vdec master mode on local clock mode. */
	lx_vdec_flags_vdec_master = (1 << 5),

	lx_vdec_flags_low_latency = (1 << 6),

	/* DASY 의 요구사항을 맞추기 위해 PVR 동작 모드를 확인 해야 한다. PVR
	 * 에서는 비디오 프레임의 임의적인 drop 이 없어야 한다. */
	lx_vdec_flags_pvr = (1 << 7),

	/* its live video decoding. DTV live video has very limited resoluation
	 * and spec. we do not cover all video resoluation and spec for DTV
	 * live stream.
	 *
	 * this flag is also set on PVR mode. */
	lx_vdec_flags_live = (1 << 8),

	lx_vdec_flags_no_dpb_compress = (1 << 9),

	/* live 에서 첫 번째 dpb 를 display 모듈까지 꽉 채운다. */
	lx_vdec_flags_live_preroll = (1 << 10),
	lx_vdec_flags_nal_decode = (1 << 10),

	/* dolby vision mode */
	lx_vdec_flags_dolby_vision = (1 << 11),

	/* open pdec only mode */
	lx_vdec_flags_open_pdec_only = (1 << 12),

	/* avs+ pre-scan mode */
	lx_vdec_flags_prescan = (1 << 13),

	/* dolby-vision BL or EL */
	lx_vdec_flags_dovi_bl = (1 << 14),
	lx_vdec_flags_dovi_el = (1 << 15),

	/* svp mode에서 non-bytestream인 경우 VES에서 bytestream으로
	 * convert하도록 한다.*/
	lx_vdec_flags_non_bytestream = (1 << 16),

	/* high frame rate */
	lx_vdec_flags_hfr = (1 << 17),

	/* shvc BL or EL */
	lx_vdec_flags_shvc_bl = (1 << 18),
	lx_vdec_flags_shvc_el = (1 << 19),

	/* svp */
	lx_vdec_flags_svp = (1 << 20),

	/* 8k info */
	lx_vdec_flags_8k = (1 << 21),

	/* UHD mode by container frame size */
	lx_vdec_flags_uhd_cont = (1 << 22),

	/* use vdec full resource mode */
	lx_vdec_flags_monopolize = (1 << 23),

	lx_vdec_flags_test_app = (1 << 24),

	lx_vdec_flags_R2R = (1 << 28),

	/* NOTE.
	 * flags cannot be greater than 0xffffff. or, change FLAGS_INTER_MASK */
} lx_vdec_flags_t;

typedef struct {
	/* memory from ion */
	unsigned long long priv;
	int ion_y;

	/* memory from specific physical address */
	int y, cb, cr;

	/* color format */
	enum {
		fb_color_format_420,
	} color_format;
	enum {
		/* planner Y and following interleaved Cb and Cr */
		fb_buffer_format_y_ic,
	} buffer_format;

	/* buffer size */
	int width, height, stride;
} LX_VDEC_FB_T;

typedef struct {
	unsigned long long priv;
	unsigned int driver_priv;
	LX_VDEC_OUTPUT_MAP_TYPE_T map_type;
} LX_VDEC_FRAME_PRIV_T;

/**
 * scan mode of video decoder.
 * only specified picture type of input data, others shall be skipped.\n
 */
typedef enum {
	LX_VDEC_PIC_SCAN_ALL, ///< decode IPB frame.
	LX_VDEC_PIC_SCAN_I, ///< I picture only (PB skip)
	LX_VDEC_PIC_SCAN_IP, ///< IP picture only (B skip only)

	/* dish CP use top only frame on trick mode */
	LX_VDEC_PIC_SCAN_I_BRAINFART_DISH_TRICK,
} LX_VDEC_PIC_SCAN_T;

typedef enum {
	LX_VDEC_DISPLAY_FREEZE_UNSET, ///< freeze unset.
	LX_VDEC_DISPLAY_FREEZE_SET, ///< freeze set.
} LX_VDEC_DISPLAY_FREEZE_T;

typedef enum {
	LX_VDEC_DISPLAY_SYNC_MATCH,
	LX_VDEC_DISPLAY_SYNC_FREERUN,
} LX_VDEC_DISPLAY_SYNC_T;

typedef struct {
	unsigned int num;
	unsigned int den;
} LX_VDEC_FRAMERATE_T;

typedef struct {
	char str[32];
} LX_VDEC_STR32_T;

typedef struct {
	unsigned int wid;
	unsigned int connect; // connect:1, disconnect:0
} LX_VDEC_OUTPUT_PORT;

typedef enum {
	LX_VDEC_HFR_MODE_NONE = 0,
	LX_VDEC_HFR_MODE_CAND, ///< HFR candidate mode
	LX_VDEC_HFR_MODE_2PID, ///< 2PID HFR mode
} LX_VDEC_HFR_MODE_T;

typedef struct {
	unsigned int pts;
	unsigned int freeze;
} LX_VDEC_FREEZE_PTS_T;

#define LX_VDEC_IOC_MAGIC 'v'

#define LX_VDEC_IO_FLUSH _IO(LX_VDEC_IOC_MAGIC, 5)

#define LX_VDEC_IO_GET_BUFFER_STATUS                                           \
	_IOR(LX_VDEC_IOC_MAGIC, 7, LX_VDEC_IO_BUFFER_STATUS_T)
#define LX_VDEC_IO_UPDATE_BUFFER                                               \
	_IOW(LX_VDEC_IOC_MAGIC, 8, LX_VDEC_IO_UPDATE_BUFFER_T)
#define LX_VDEC_GET_ES_BUFFER _IOWR(LX_VDEC_IOC_MAGIC, 9, LX_VDEC_ES_DATA_T)
#define LX_VDEC_PUT_ES_BUFFER _IOW(LX_VDEC_IOC_MAGIC, 10, LX_VDEC_ES_DATA_T)
#define LX_VDEC_GET_NOTI_INFO _IOR(LX_VDEC_IOC_MAGIC, 11, LX_VDEC_BUFFER_INFO_T)
#define LX_VDEC_GET_NOTI_INFO_WAIT                                             \
	_IOR(LX_VDEC_IOC_MAGIC, 12, LX_VDEC_BUFFER_INFO_T)
#define LX_VDEC_SET_NOTI_TAIL _IO(LX_VDEC_IOC_MAGIC, 13)
#define LX_VDEC_SET_PREFERRED_DEC _IO(LX_VDEC_IOC_MAGIC, 14)

#define LX_VDEC_UNREF_DECODEBUFFER _IOW(LX_VDEC_IOC_MAGIC, 17, unsigned int)
#define LX_VDEC_SET_DECODING_QUEUE_SIZE _IOW(LX_VDEC_IOC_MAGIC, 18, int)
#define LX_VDEC_GET_DECODED_QUEUE_SIZE _IOR(LX_VDEC_IOC_MAGIC, 19, int)
#define LX_VDEC_SET_OUTPUT_MEMORY_FORMAT                                       \
	_IOW(LX_VDEC_IOC_MAGIC, 20, LX_VDEC_MEMORY_FORMAT_T)
#define LX_VDEC_SET_SCAN_PICTURE _IO(LX_VDEC_IOC_MAGIC, 21)
#define LX_VDEC_SET_CODEC _IO(LX_VDEC_IOC_MAGIC, 23)
#define LX_VDEC_SET_DISPLAY_OFFSET _IO(LX_VDEC_IOC_MAGIC, 24)
#define LX_VDEC_SET_INPUT_DEVICE _IO(LX_VDEC_IOC_MAGIC, 25)
#define LX_VDEC_SET_OUTPUT_DEVICE _IO(LX_VDEC_IOC_MAGIC, 26)
#define LX_VDEC_SET_BASETIME _IOW(LX_VDEC_IOC_MAGIC, 27, LX_VDEC_BASETIME_T)
#define LX_VDEC_GET_GLOBAL_STC _IOR(LX_VDEC_IOC_MAGIC, 28, LX_VDEC_STC_T)
#define LX_VDEC_SET_ID _IO(LX_VDEC_IOC_MAGIC, 29)
#define LX_VDEC_STEAL_USERDATA _IO(LX_VDEC_IOC_MAGIC, 30)
#define LX_VDEC_SET_3D_TYPE _IO(LX_VDEC_IOC_MAGIC, 32)
#define LX_VDEC_GET_CPB_INFO _IOR(LX_VDEC_IOC_MAGIC, 33, LX_VDEC_BUFFER_INFO_T)
#define LX_VDEC_SET_CPB _IOW(LX_VDEC_IOC_MAGIC, 34, LX_VDEC_BUFFER_T)
#define LX_VDEC_SET_REQUEST_PICTURES _IO(LX_VDEC_IOC_MAGIC, 35)
#define LX_VDEC_RESET _IO(LX_VDEC_IOC_MAGIC, 36)
#define LX_VDEC_USE_GSTC _IO(LX_VDEC_IOC_MAGIC, 37)
#define LX_VDEC_SET_FLAGS _IO(LX_VDEC_IOC_MAGIC, 38)
#define LX_VDEC_DISPLAY_FREEZE _IO(LX_VDEC_IOC_MAGIC, 39)
#define LX_VDEC_DISPLAY_SYNC _IO(LX_VDEC_IOC_MAGIC, 40)
#define LX_VDEC_SET_SPEED _IO(LX_VDEC_IOC_MAGIC, 41)
#define LX_VDEC_SET_FRAMERATE _IO(LX_VDEC_IOC_MAGIC, 42)
#define LX_VDEC_SET_FRAMEBUFFER _IOW(LX_VDEC_IOC_MAGIC, 43, LX_VDEC_FB_T)
#define LX_VDEC_SET_STEP _IO(LX_VDEC_IOC_MAGIC, 44)
#define LX_VDEC_INIT _IO(LX_VDEC_IOC_MAGIC, 45)
#define LX_VDEC_EOS _IO(LX_VDEC_IOC_MAGIC, 47)
#define LX_VDEC_SET_ADEC_CHANNEL _IO(LX_VDEC_IOC_MAGIC, 48)
#define LX_VDEC_ADD_FLAGS _IO(LX_VDEC_IOC_MAGIC, 49)
#define LX_VDEC_DEL_FLAGS _IO(LX_VDEC_IOC_MAGIC, 50)
#define LX_VDEC_DESTROY _IO(LX_VDEC_IOC_MAGIC, 51)
#define LX_VDEC_SET_CHANNEL_NUMBER _IO(LX_VDEC_IOC_MAGIC, 52)
#define LX_VDEC_GET_STC _IOR(LX_VDEC_IOC_MAGIC, 53, LX_VDEC_STC_T)
#define LX_VDEC_GET_BUFFER_PRIV                                                \
	_IOWR(LX_VDEC_IOC_MAGIC, 55, LX_VDEC_FRAME_PRIV_T)
#define LX_VDEC_SET_MATCH_RANGE _IOW(LX_VDEC_IOC_MAGIC, 56, unsigned int)
#define LX_VDEC_GET_MATCH_RANGE _IOR(LX_VDEC_IOC_MAGIC, 57, unsigned int)
#define LX_VDEC_SET_CLOCK_SOURCE _IO(LX_VDEC_IOC_MAGIC, 59)
#define LX_VDEC_CPB_LOCK _IOW(LX_VDEC_IOC_MAGIC, 60, LX_VDEC_BUFFER_OFFSET_T)
#define LX_VDEC_SET_ES_READ_ADDR _IO(LX_VDEC_IOC_MAGIC, 61)
#define LX_VDEC_SET_FRAMERATE_CONTAINER                                        \
	_IOW(LX_VDEC_IOC_MAGIC, 62, LX_VDEC_FRAMERATE_T)
#define LX_VDEC_ADD_FLAG_STR _IOW(LX_VDEC_IOC_MAGIC, 63, LX_VDEC_STR32_T)
#define LX_VDEC_DEL_FLAG_STR _IOW(LX_VDEC_IOC_MAGIC, 64, LX_VDEC_STR32_T)
#define LX_VDEC_GET_FLAGS _IOR(LX_VDEC_IOC_MAGIC, 65, unsigned int)
#define LX_VDEC_SET_VDO_PORT _IOW(LX_VDEC_IOC_MAGIC, 66, LX_VDEC_OUTPUT_PORT)
#define LX_VDEC_SET_FRAMESIZE_CONTAINER _IOW(LX_VDEC_IOC_MAGIC, 67, int)
#define LX_VDEC_PUT_ES_BUFFER_NAL_LIST                                         \
	_IOW(LX_VDEC_IOC_MAGIC, 68, LX_VDEC_ES_DATA_NAL_LIST_T)
#define LX_VDEC_IO_UPDATE_BUFFER_NAL_LIST                                      \
	_IOW(LX_VDEC_IOC_MAGIC, 69, LX_VDEC_IO_UPDATE_BUFFER_NAL_LIST_T)
#define LX_VDEC_SET_MAX_TEMPORAL_ID _IOW(LX_VDEC_IOC_MAGIC, 70, int)
#define LX_VDEC_SET_HFR_MODE _IOW(LX_VDEC_IOC_MAGIC, 71, int)
#define LX_VDEC_FREE_BUFFERS _IO(LX_VDEC_IOC_MAGIC, 72)
#define LX_VDEC_COPY_MEM _IOW(LX_VDEC_IOC_MAGIC, 73, LX_VDEC_COPY_MEM_T)
#define LX_VDEC_SET_FRAME_DROP_THRESHOLD                                       \
	_IOW(LX_VDEC_IOC_MAGIC, 74, unsigned int)
#define LX_VDEC_FREEZE_PTS _IOW(LX_VDEC_IOC_MAGIC, 75, LX_VDEC_FREEZE_PTS_T)

#ifdef __KERNEL__
union ioctl_args {
	LX_VDEC_IO_BUFFER_STATUS_T buffer_status;
	LX_VDEC_IO_UPDATE_BUFFER_T update_buffer;
	LX_VDEC_IO_UPDATE_BUFFER_NAL_LIST_T update_buffer_nal_list;
	LX_VDEC_ES_DATA_T es_data;
	LX_VDEC_ES_DATA_NAL_LIST_T es_data_nal_list;
	unsigned int unref_decodebuffer;
	unsigned int enable_log;
	int queue_size;
	LX_VDEC_MEMORY_FORMAT_T memory_format;
	LX_VDEC_BASETIME_T basetime;
	LX_VDEC_STC_T stc;
	LX_VDEC_BUFFER_OFFSET_T buffer_offset;
	LX_VDEC_BUFFER_INFO_T buffer_info;
	LX_VDEC_BUFFER_T buffer;
	LX_VDEC_FB_T fb;
	LX_VDEC_FRAME_PRIV_T frame_priv;
	unsigned int match_range;
	LX_VDEC_FRAMERATE_T framerate;
	unsigned int flags;
	LX_VDEC_STR32_T str32;
	int framesize;
	LX_VDEC_OUTPUT_PORT output_port;
	int max_temporal_id;
	int hfr_mode;
	LX_VDEC_COPY_MEM_T copy_mem;
	LX_VDEC_FREEZE_PTS_T freeze_pts;
	int drop_threshold;
};
#endif

#define LX_VDEC_FOURCC(s) (s[0] << 0 | s[1] << 8 | s[2] << 16 | s[3] << 24)
#define LX_VDEC_FOURCC2(s0, s1, s2, s3)                                        \
	(s0 << 0 | s1 << 8 | s2 << 16 | s3 << 24)

#define LX_VDEC_READ_MAGIC(s) (s[0] << 0 | s[1] << 8 | s[2] << 16 | s[3] << 24)
#define LX_VDEC_READ_MAGIC2(s0, s1, s2, s3)                                    \
	(s0 << 0 | s1 << 8 | s2 << 16 | s3 << 24)

typedef struct {
	unsigned int start;
	unsigned int end;
	unsigned int size;
	long long timestamp;
	LX_VAU_T au_type;

	unsigned int error;
} LX_VDEC_PICD_T;

typedef struct decoded_buffer decoded_buffer_t;
struct decoded_buffer {
	/* 64bit members first */
	long long timestamp;
	unsigned long long uid;
	unsigned long long user_dpb_priv;

	/* other 32bit members next... */
	unsigned int phys_y, phys_cb, phys_cr;

	int buffer_index;

	int error_blocks;

	/**
	 * @DECODED_REPORT_LOW_DELAY: there is low_delay option on sequence
	 * header.
	 *
	 * @DECODED_REPORT_HW_RESET: require hardware reset. not used.
	 *
	 * @DECODED_REPORT_EOS: EOS action has been completed after
	 * ioctl(LX_VDEC_EOS)
	 *
	 * @DECODED_REPORT_REQUEST_DPB: require DPB memory after sequence init.
	 * only available with lx_vdec_flags_user_dpb flag set.
	 *
	 * @DECODED_REPORT_SEQUENCE_INIT_FAILED: sequence init failed. broken
	 * sequence data or no sequence data.  cannot proceed further decoding.
	 *
	 * @DECODED_REPORT_DECODE_FAILED: frame decoding failed.  but, decoding
	 * can be proceeding.
	 *
	 * @DECODED_REPORT_NOT_SUPPORTED_STREAM: this hardware cannot decode
	 * this video ES. out of hardware spec.
	 *
	 * @DECODED_REPORT_RESOURCE_BUSY: hardware resource is insufficient to
	 * decode the video ES. after closing some other decoder instance,
	 * decoder may decode the ES.
	 *
	 * @DISPLAY_REPORT_DROPPED: this frame has been dropped and did not
	 * displayed.
	 */
	enum {
		DECODED_REPORT_LOW_DELAY = (1 << 0),
		DECODED_REPORT_HW_RESET = (1 << 1),
		DECODED_REPORT_EOS = (1 << 2),
		DECODED_REPORT_REQUEST_DPB = (1 << 3),
		DECODED_REPORT_PRESCAN = (1 << 4),
		//		DECODEC_REPORT_PRESCAN_NOK		= (1<<5),
		DECODED_REPORT_FRAME_RATE_CHANGED = (1 << 6),

	/* error case, bit8 ~ bit15 */
#define DECODED_REPORT_ERROR_MASK 0xff00
		DECODED_REPORT_SEQUENCE_INIT_FAILED = (1 << 8),
		DECODED_REPORT_DECODE_FAILED = (1 << 9),
		DECODED_REPORT_NOT_SUPPORTED_STREAM = (1 << 10),
		DECODED_REPORT_RESOURCE_BUSY = (1 << 11),

		DISPLAY_REPORT_DROPPED = (1 << 16),
		DISPLAY_REPORT_FREERUN = (1 << 17),
	} report;

	int framerate_num;
	int framerate_den;
	unsigned int ts_gap_average_in_nano_tick;

	int crop_left, crop_right;
	int crop_top, crop_bottom;

	int stride;
	int width;
	int height;

	int display_width;
	int display_height;

	enum {
		decoded_buffer_interlace_top_first,
		decoded_buffer_interlace_bottom_first,
		decoded_buffer_interlace_none, // progressive

		/* DISH CP only */
		decoded_buffer_interlace_top_only,
		decoded_buffer_interlace_bottom_only,
	} interlace;

	enum {
		decoded_buffer_picture_type_i,
		decoded_buffer_picture_type_p,
		decoded_buffer_picture_type_b,
		decoded_buffer_picture_type_bi,
		decoded_buffer_picture_type_d,
		decoded_buffer_picture_type_s,
		decoded_buffer_picture_type_pskip,
	} picture_type;
	int display_period;

	/*
	 * AFD in MPEG video. See
	 * - http://en.wikipedia.org/wiki/Active_Format_Description
	 * - http://webapp.etsi.org/workprogram/Report_WorkItem.asp?WKI_ID=21480
	 */
	unsigned char active_format;

	int ui8Mpeg2Dar;
	int par_w, par_h;

	/*
	 * FPA(Frame Packing Arrangement) in MPEG4 video. See
	 * - http://en.wikipedia.org/wiki/H.264/MPEG-4_AVC
	 */
	int frame_packing_arrangement;

	unsigned int stc_discontinuity;
	unsigned int dts;
	unsigned long long pts;

	enum {
		decoded_buffer_multi_picture_left,
		decoded_buffer_multi_picture_right,
		decoded_buffer_multi_picture_none,
	} multi_picture;

	int num_of_buffer_required;

	/* fields for HDR
	 * see http://clm.lge.com/issue/browse/SICDTV-464
	 */
	struct decoded_buffer_hdr {
		/* from vui_parameters() */
		unsigned char colour_primaries;
		unsigned char transfer_characteristics; /* 2 for default, 16 for HDR */
		unsigned char matrix_coeffs;
		unsigned int video_full_range_flag;
		/* from mastering_display_colour_volume() */
		unsigned short display_primaries_x[3];
		unsigned short display_primaries_y[3];
		unsigned short white_point_x;
		unsigned short white_point_y;
		unsigned int max_display_mastering_luminance;
		unsigned int min_display_mastering_luminance;
		/* from content_light_info() for HDR 10
	 * see http://hlm.lge.com/issue/browse/NATIVEAPP-378
	 */
		unsigned short max_content_light_level; /* 0 for default */
		unsigned short max_pic_average_light_level; /* 0 for default */
		unsigned char hdr_transfer_characteristic_idc;
	} hdr;

	/* field for overscan_appropriate
	 * see http://clm.lge.com/issue/browse/SCDCR-770
	 */
	unsigned char overscan_appropriate;

	unsigned int vdec_priv;

	unsigned int addr_y, addr_y_bot;
	unsigned int addr_cb, addr_cb_bot, addr_cr;
	unsigned int addr_extra;

	LX_VDEC_PICD_T picd_info;
	unsigned int hw_dec_time;
#ifdef __KERNEL__
	long long __kernel_start[0];

	/* kernel space only */
	void *user_data_addr;
	int user_data_size;
	void *user_data_addr2;
	int user_data_size2;
	int top_field_first;
	int repeat_first_field;
	void *meta_data_buf;
	int meta_data_size;

	void *decoder_priv;
#endif
};

#endif /* _VDEC_DRV_H_ */

/* vim:set ts=8: */
