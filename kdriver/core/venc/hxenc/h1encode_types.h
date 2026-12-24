/*
SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
Copyright(c) 2021 by LG Electronics Inc.

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
version 2 as published by the Free Software Foundation.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU General Public License for more details.
*/

#ifndef _H1ENCODE_TYPES_H
#define _H1ENCODE_TYPES_H

#include "base_types.h"
#include "os_util.h"
#include "venc_kapi.h"
#include "../venc_cfg.h"
#include "../venc_drv.h"
#include "venc_kapi.h"
#include "venc_reg.h"

#define H1ENCODE_OUTBUF_MIN 0x80000 // 512kb

// FOR VP8
#define IVF_HDR_BYTES 32
#define IVF_FRM_BYTES 12

#define H1ENCODE_CHECK_FRAME_MAX 30
#define H1ENCODE_BITRATE_MIN 10000 // bitrate mininum value at On2 H/W
#define H1ENCODE_BITRATE_HD 4000000 // bitrate for HD, SD
#define H1ENCODE_BITRATE_FHD 8000000 // bitrate for Full HD
#define H1ENCODE_BITRATE_MAX 60000000 // bitrate maximum value at On2 H/W

#define H1ENCODE_GOPLENGTH_DEFAULT 30
#define H1ENCODE_GOPLENGTH_MIN 1
#define H1ENCODE_GOPLENGTH_MAX 300

#define H1ENCODE_QP_MIN 0
#define H1ENCODE_QP_MAX 51

#define H1ENCODE_FRAMERATECODE_MIN 1
#define H1ENCODE_FRAMERATECODE_MAX 9

#define H1ENCODE_SCHED_PRIORITY 2

#define H1ENCODE_DROP_FIRST_FRAME_COUNT 2

typedef LX_VENC_FRAME_TYPE_T H1ENCODE_FRAME_TYPE_T;

typedef enum {
	LX_VENC_FIELD_ORDER_BOTTOM = 0,
	LX_VENC_FIELD_ORDER_TOP = 1,
} LX_VENC_FILED_ORDER_T;

typedef enum {
	H1ENCODE_AU_TYPE_I = 0,
	// non IDR I Picure = 1
	H1ENCODE_AU_TYPE_P = 2,
	// B Picture = 3
} H1ENCODE_AU_TYPE_T;

typedef enum {
	H1ENCODE_EVENT_THUMBNAIL = 1 << 0,
	H1ENCODE_EVENT_VSYNC = 1 << 1,
	H1ENCODE_EVENT_FRAMERATE = 1 << 2,
	H1ENCODE_EVENT_INPUT = 1 << 3,
} H1ENCODE_EVENT_T;

typedef enum {
	H1ENCODE_STATUS_TYPE_STOP = 0,
	H1ENCODE_STATUS_TYPE_STOP_PREPARE,
	H1ENCODE_STATUS_TYPE_START,
	H1ENCODE_STATUS_TYPE_START_PREPARE,
} H1ENCODE_STATUS_TYPE_T;

typedef struct {
	// Read from PREP Register
	UINT32 yBase;
	UINT32 cBase;
	UINT16 inWidth;
	UINT16 inHeight;

	UINT16 yStride;
	UINT16 cStride;
	H1ENCODE_FRAME_TYPE_T frameType;
	BOOLEAN topFieldFirst;

	UINT16 frameRateCode;

	UINT8 pqe_id;
} H1ENCODE_IPC_STATUS_T;

typedef struct {
	UINT32 u32Phys;
	void *u32Virt;
	UINT32 u32Size;

	UINT32 u32ReadOffset;
	UINT32 u32WriteOffset;
} H1ENCODE_MEM_T;

typedef struct {
	struct work_struct data;
	int id;

	// Input
	UINT32 u32YBase;
	UINT32 u32CBase;
	UINT8 u8GopLength;
	UINT32 u32FrameIndex;
	UINT32 u32Timestamp; // for ts packetizing
	H1ENCODE_FRAME_TYPE_T frameType;

	// Enc result
	H1ENCODE_AU_TYPE_T au_type;
	UINT32 u32EncodingTime;

	struct list_head *pStreamList;
	H1ENCODE_MEM_T *pMemESB;
	H1ENCODE_MEM_T *pMemAUI;
} H1ENCODE_ENC_PARAMS_T;

typedef struct tagH1ENCODE_API_T H1ENCODE_API_T;
struct tagH1ENCODE_API_T {
	int id; // Core ID

	LX_VENC_ENCODE_TYPE_T eEncodeType; // H.264/VP8
	BOOLEAN isEncodeOpened;
	BOOLEAN isBusy;

	BOOLEAN setIDRFrame;
	UINT32 intraPeriodCnt;
	int codedFrameCnt;
	void *pEncInst; // H264EncInst or VP8EncInst
	UINT8 tb; // top/bottom field
	UINT32 minBufferLength;

	// BEGIN of config
	H1ENCODE_FRAME_TYPE_T eFrameType;
	BOOLEAN topFieldFirst;

	UINT32 width;
	UINT32 height;
	UINT32 stride;
	UINT32 bitrate; // [10000..60000000]
	BOOLEAN bEnableCBR;
	UINT32 gopLength; // [1..300]
	UINT32 frameRateCode;
	UINT32 frameRateDenom;
	UINT32 frameRateNum;
	UINT32 qp; // [0..51]
	// END of config

	//      UINT8   type;
	BOOLEAN bIsFirstFrame;
	BOOLEAN bIncludeIVFHeader; // Use VP8 only

	// BEGIN of buffers
	H1ENCODE_MEM_T memESB;
	H1ENCODE_MEM_T memAUI;
	H1ENCODE_MEM_T memOSB; //Output Stream Buffer
	H1ENCODE_MEM_T memOutputFrame[8];
	UINT32 outputFrameCount;
	UINT32 outputFrameIndex;

	UINT8 h264NALHeader[256];
	UINT32 h264NALHeaderLength;
	// END of buffers
};

typedef struct {
	int id;
	spinlock_t lock;

	LX_VENC_INPUT_SRC_T eInputSource; // DTV, ATV, AV_INPUT, ...
	LX_VENC_ENCODE_TYPE_T outputType; //H264, VP8
	LX_VENC_RECORD_COMMAND_T cmd;
	H1ENCODE_STATUS_TYPE_T eStatus;

	H1ENCODE_API_T *pstEncoder;
	int (*ISRHandler)(void);
	struct task_struct *taskEncode;

	// Save number of encoded frame
	UINT32 u32EncodedFrames; // the number of total encoded frames

	// Check for encoding duration
	UINT32 arEncodeTimes[H1ENCODE_CHECK_FRAME_MAX];
	UINT32 timeIndex;
	UINT32 u32EncodedTime; // last encoding time   (㎲)

	// Check for encoding bitrate
	UINT32 arStreamSizes[H1ENCODE_CHECK_FRAME_MAX];
	UINT32 sizeIndex;
	UINT32 u32EncodedBitrate; // encoding bitrate of latest 30 frames

	//      H1ENCODE_MEM_T  memIFB;         // Input frame buffer
	H1ENCODE_MEM_T memESB; // ES Buffer
	H1ENCODE_MEM_T memAUI; // AUI Buffer
	H1ENCODE_MEM_T memOSB; // Output stream buffer
	H1ENCODE_MEM_T memTFB; // Input frame buffer for thumbnail

	UINT32 u32AUIIndex;
	UINT32 u32AUIStreamSize;

	struct work_struct stEncWork;
	//struct workqueue_struct *venc_workqueue;

	UINT32 ui32CountVsync;
	UINT32 ui32TotalVsync;
	UINT32 ui32CountFrameSkip;
	UINT32 ui32CountFrameError;
	UINT32 ui32CountFrameDelay;
	UINT32 u32CurrentPTS;

	H1ENCODE_IPC_STATUS_T stPrepStatus;

	struct {
		UINT32 width;
		UINT32 height;
		UINT32 targetBitrate;
		UINT32 frameRateCode;
		UINT32 frameRateDenom;
		UINT32 frameRateNum;
		UINT32 gopLength;
		int qpValue;
		UINT32 sarWidth;
		UINT32 sarHeight;
		BOOLEAN bEnableCBR;
	} stInput;

	UINT32 remain_drop;
	BOOLEAN enableInputDetect;
	BOOLEAN enableFramerateDetect;
	struct {
		int count;
		UINT32 gstc[6];
	} stFramerate;

	wait_queue_head_t wqEncodeVsync;
	wait_queue_head_t wqEncodeDone;

	H1ENCODE_FRAME_TYPE_T prevFrameType;

	// Status..
	int eventEncodeDoneWakeup;
	int encodedCountBeforeDiscard;

	// Use recovery h/w delay
	H1ENCODE_IPC_STATUS_T *savedIPC;
	UINT32 savedGSTC;

	BOOLEAN setIDRFrame;
} H1ENCODE_T;

typedef struct {
	UINT32 ui32ImageSize;

	// for ES Buffer
	UINT32 ui32ESWptr;
	UINT32 ui32ESRptr;

	// for AUI Buffer
	UINT32 ui32AUIWptr;
	UINT32 ui32AUIRptr;
} H1ENCODE_OUTPUT_STATUS_T;

typedef struct {
	UINT32 unit_size : 24, au_type : 8;
	UINT32 unit_start;
#ifdef H1ENCODE_DEBUG_SAVE_DURATION
	UINT32 index : 16, duration : 16; // micro seconds
#else
	UINT32 index;
#endif
	UINT32 timestamp;
} H1ENCODE_AUI_T;

struct h1_ctx {
	int id;

	struct list_head list;
	struct mutex mutex_lock;
	spinlock_t spinlock;

	H1ENCODE_API_T *pstEncoder;

	LX_VENC_RECORD_COMMAND_T cmd;
	H1ENCODE_STATUS_TYPE_T eStatus;

	BOOLEAN enableInputDetect;
	BOOLEAN enableFramerateDetect;

	struct {
		UINT32 width;
		UINT32 height;
		UINT32 targetBitrate;
		UINT32 frameRateCode;
		UINT32 frameRateDenom;
		UINT32 frameRateNum;
		UINT32 gopLength;
		int qpValue;
		UINT32 sarWidth;
		UINT32 sarHeight;
		BOOLEAN bEnableCBR;
	} stInput;

	H1ENCODE_MEM_T memESB; // ES Buffer
	H1ENCODE_MEM_T memAUI; // AUI Buffer
	H1ENCODE_MEM_T memOSB; // Output stream buffer
	H1ENCODE_MEM_T memTFB; // Input frame buffer for thumbnail

	H1ENCODE_OUTPUT_STATUS_T output_status;

	UINT32 u32AUIIndex;
	UINT32 u32AUIStreamSize;

	UINT32 u32EncodedFrames; // the number of total encoded frames

	// Check for encoding duration
	UINT32 arEncodeTimes[H1ENCODE_CHECK_FRAME_MAX];
	UINT32 timeIndex;
	UINT32 u32EncodedTime; // last encoding time (us)

	// Check for encoding bitrate
	UINT32 arStreamSizes[H1ENCODE_CHECK_FRAME_MAX];
	UINT32 sizeIndex;
	UINT32 u32EncodedBitrate; // encoding bitrate of latest 30 frames

	UINT32 ui32CountFrameSkip;
	UINT32 ui32CountFrameError;
	UINT32 ui32CountFrameDelay;

	H1ENCODE_FRAME_TYPE_T prevFrameType;

	struct {
		int count;
		UINT32 gstc[6];
	} stFramerate;

	LX_VENC_INPUT_SRC_T eInputSource; // DTV, ATV, AV_INPUT, ...
	LX_VENC_ENCODE_TYPE_T outputType; //H264, VP8

	BOOLEAN setIDRFrame;
	UINT32 u32CurrentPTS;

	H1ENCODE_IPC_STATUS_T stPrepStatus;
	UINT32 ui32TotalVsync;

	int encodedCountBeforeDiscard;

	wait_queue_head_t wqEncodeDone;
	int eventEncodeDoneWakeup;
};

struct h1_work {
	struct h1_ctx *owner;
	struct list_head list;
};

struct h1_device {
	struct list_head ctx_list;
	UINT32 ctx_count;

	struct mutex mutex_lock;
	spinlock_t spinlock;

	struct list_head job_list; // h1_work list
	struct h1_work *work; // pointing to current work

	struct work_struct encode_work;
	struct work_struct encode_done_work;
};

#endif //_H1ENCODE_TYPES_H
