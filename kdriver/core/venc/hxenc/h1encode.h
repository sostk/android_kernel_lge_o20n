/* SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
Copyright(c) 2013 by LG Electronics Inc.

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
version 2 as published by the Free Software Foundation.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU General Public License for more details.
*/

#ifndef _H1ENCODE_H_
#define _H1ENCODE_H_

/*-----------------------------------------------------------------------------
	Control Constants
-----------------------------------------------------------------------------*/
// FOR DEBUG FUNCTION ON/OFF
//#define H1ENCODE_DEBUG_DUMP
//#define H1ENCODE_DEBUG_TEST
//#define H1ENCODE_DEBUG_STREAM_LIST
//#define H1ENCODE_DEBUG_SAVE_DURATION
//#define H1ENCODE_DEBUG_AUI_SEQ                          // for testing AUI sequence changes.
//#define H1ENCODE_DEBUG_SWAP_TB                          // if interlaced intput, Swap field type between Top and Bottom field.
//#define H1ENCODE_DEBUG_INTERLACED_DUMP
//#define H1ENCODE_DEBUG_CHECK_VSYNC                      // check vsync interval.
//#define H1ENCODE_DEBUG_MEM_LEAK

// FOR Implementation FUNCTION ON/OFF
#define H1ENCODE_USE_STRUCT_ASSIGNMENT
#define H1ENCODE_USE_VDEC_PTS
#define H1ENCODE_CHECK_INTERLACED_INPUT // for check type of field when input is interlaced
#define H1ENCODE_ENABLE_TASK_PRIORITY_HIGH
#define H1ENCODE_ENABLE_DROP_FIRST_FRAME
//#define H1ENCODE_ENABLE_FIELDORDER
//#define H1ENCODE_ENABLE_FIELD_REPEAT                      // to repeat current field when incoming unexected field type.
//#define H1ENCODE_ENABLE_SEI_USERDATA                      // adding sei infomation for userdata
//#define H1ENCODE_ENABLE_INTERLACED_BF                     // Bottom-field first
//#define H1ENCODE_USE_VSYNC_BUSYWAIT

/*-----------------------------------------------------------------------------
    File Inclusions
-----------------------------------------------------------------------------*/
#include <linux/workqueue.h>
#include <linux/list.h>

#include "h1encode_ctrl.h"

/*-----------------------------------------------------------------------------
	Constant Definitions
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	Macro Definitions
-----------------------------------------------------------------------------*/
#if 0
#define TRACE_ENTER() VENC_TRACE("%s: ENTER.\n", __FUNCTION__)
#define TRACE_EXIT() VENC_TRACE("%s: EXIT.\n", __FUNCTION__)
#else
#define TRACE_ENTER()
#define TRACE_EXIT()
#endif

#ifndef MROUND
#define MROUND(number, multiple)                                               \
	((((number) / (multiple)) + (((number) % (multiple)) ? 1 : 0)) * (multiple))
#endif

#ifndef MROUND64
#define MROUND64(number) MROUND(number, 64)
#endif

#ifndef MIN
#define MIN(a, b) ((a) <= (b) ? (a) : (b))
#endif

#ifndef MAX
#define MAX(a, b) ((a) >= (b) ? (a) : (b))
#endif

/*-----------------------------------------------------------------------------
    Type Definitions
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	Extern Function Prototype Declaration
-----------------------------------------------------------------------------*/
int MemallocInit(UINT32 startAddress, UINT32 endAddress);

/*-----------------------------------------------------------------------------
	Extern Variables
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	Generic Usage Functions
-----------------------------------------------------------------------------*/
// HAL - H1Encoder interface API
void H1EncodeInitialize(void);
void H1EncodeFinalize(void);
struct h1_ctx *H1EncodeOpen(void);
int H1EncodeClose(struct h1_ctx *ctx);
void H1EncodeHxencInit(void);
int H1EncodeCommand(struct h1_ctx *ctx, LX_VENC_RECORD_COMMAND_T cmd);
int H1EncodeGetOutputBuffer(struct h1_ctx *ctx,
							LX_VENC_RECORD_OUTPUT_T *pstEncOutput);
int H1EncodeGetFrameImage(int id, LX_VENC_RECORD_FRAME_IMAGE_T *pstFrameImage);
int H1EncodeReadStatus(char *buffer);
int H1EncodeCheckIPCRegister(int id);
int H1EncodeGetBufferInfo(struct h1_ctx *ctx, LX_VENC_BUFFER_T *pstParams);

// H1Encoder Common functions
void H1EncodeAUIWrite(H1ENCODE_MEM_T *pMemAUI, H1ENCODE_AUI_T stAUI);
int H1EncodeStreamWrite(H1ENCODE_AU_TYPE_T au_type, UINT32 streamBase,
						UINT32 streamSize, H1ENCODE_MEM_T *pMemCPB,
						H1ENCODE_MEM_T *pMemAUI, struct list_head *pStreamList);

// H.264
int H1ENC_H264Open(
		H1ENCODE_API_T *pstEncoder); //, H1ENCODE_INPUT_CONFIG_T *pConfig );
int H1ENC_H264Close(H1ENCODE_API_T *pstEncoder);
int H1ENC_H264Encode(H1ENCODE_API_T *pstEncoder,
					 H1ENCODE_ENC_PARAMS_T *pstEncParams);
int H1ENC_H264EncodeAsync(H1ENCODE_API_T *pstEncoder,
						  H1ENCODE_ENC_PARAMS_T *pstEncParams);
int H1ENC_H264EncodeDone(H1ENCODE_API_T *pstEncoder,
						 H1ENCODE_ENC_PARAMS_T *pstEncParams);

// VP8
int H1ENC_VP8Open(H1ENCODE_API_T *pstEncoder);
int H1ENC_VP8Close(H1ENCODE_API_T *pstEncoder);
int H1ENC_VP8Encode(H1ENCODE_API_T *pstEncoder,
					H1ENCODE_ENC_PARAMS_T *pstEncParams);
int H1ENC_VP8EncodeAsync(H1ENCODE_API_T *pstEncoder,
						 H1ENCODE_ENC_PARAMS_T *pstEncParams);
int H1ENC_VP8EncodeDone(H1ENCODE_API_T *pstEncoder,
						H1ENCODE_ENC_PARAMS_T *pstEncParams);
void H1ENC_VP8IvfHeader(UINT8 *data, UINT32 width, UINT32 height,
						UINT32 outputRateNumer, UINT32 outputRateDenom,
						UINT32 frameCntTotal);
void H1ENC_VP8IvfFrame(UINT8 *data, UINT32 frameSize, UINT64 frameCntTotal);

// H1Encoder external functions
void H1ENC_StreamInfoClear(struct list_head *pList);
void H1ENC_StreamInfoPush(struct list_head *pList, void *streamBase,
						  UINT32 streamSize);
void H1ENC_StreamInfoFlush(struct list_head *pList, void **pStreamStart,
						   void **pStreamEnd, UINT32 *pu32StreamSize);

struct list_head *H1ENC_StreamListNew(void);
void H1ENC_StreamListFree(struct list_head *pStreamList);
int H1ENC_StreamListCopy2Mem(struct list_head *pList, H1ENCODE_MEM_T *pstMem);

// Memory Allocator
H1ENCODE_ENC_PARAMS_T *H1ENC_CMN_EncParamAlloc(void);
void H1ENC_CMN_EncParamFree(H1ENCODE_ENC_PARAMS_T *pstEncParams);

// WorkQ functions
int H1ENC_CMN_WorkQEnqueue(H1ENCODE_API_T *pstEncoder,
						   H1ENCODE_ENC_PARAMS_T *pstEncParams);
void H1ENC_CMN_WorkQEncodeBH(struct work_struct *work);

// common functions
unsigned long long H1ENC_NowMS(void);
long long H1ENC_NowUS(void);

int ENC_Create(int id, LX_VENC_ENC_CREATE_T *pstCreate);
int ENC_Destroy(int id, LX_VENC_ENC_DESTROY_T *pstDestroy);
int ENC_Encode(int id, LX_VENC_ENC_ENCODE_T *pstEncode);
int ENC_SetRateCtrl(int id, LX_VENC_ENC_RC_T *pstRateCtrl);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _H1ENCODE_H_ */
