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
 * main driver implementation for de device.
 * de device will teach you how to make device driver with new platform.
 *
 * author     youngki.lyu@lge.com
 * version    0.1
 * date       2012.04.14
 * note       Additional information.
 *
 */

#ifndef _VDEC_DISP_Q_H_
#define _VDEC_DISP_Q_H_

#include <linux/wait.h>
#include <linux/seq_file.h>

#include "vdec_type_defs.h"
#include "disp_clear_q.h"

typedef enum {
	DISPQ_LINEAR_MAP_DPB = 0,
	DISPQ_HEVC_MAP_DPB = 3, // 8 bit
	DISPQ_HEVC10_MAP_DPB = 4, // 10 bit
	DISPQ_G1_MAP = 5,
	DISPQ_AV1_MAP = 8, // AV1 8bit
	DISPQ_AV1_10BIT_MAP = 9, // AV1 10bit
} DPB_MAP_MODE_E;

typedef struct S_DISPQ_BUF {
	UINT32 ui32Y_FrameBaseAddr;
	UINT32 ui32C_FrameBaseAddr;
	UINT32 ui32Y_FrameBaseAddrBot;
	UINT32 ui32C_FrameBaseAddrBot;
	UINT32 ui32Stride;
	UINT32 ui32TopBottomGap;
	SINT32 i32Speed;
	BOOLEAN bFlush;
	UINT32 ui32FlushAge;
	UINT32 ui32DpbMapMode;

	UINT32 ui32FrameRateRes;
	UINT32 ui32FrameRateDiv;
	BOOLEAN bVariableFrameRate;

	UINT32 ui32FrameIdx;
	UINT32 ui32AspectRatio;
	UINT32 ui32AddrExtraHdr;
	UINT32 ui32AddrExtra;
	UINT32 ui32PicWidth;
	UINT32 ui32PicHeight;
	UINT32 ui32NextPicWidth;
	UINT32 ui32NextPicHeight;
	UINT32 ui32H_Offset;
	UINT32 ui32V_Offset;
	UINT32 ui32Next_H_Offset;
	UINT32 ui32Next_V_Offset;
	BOOLEAN bFreerun; //for pre-roll data
	enum {
		DISPQ_SCAN_NULL = 0,
		DISPQ_SCAN_TFF = 1, // Top Field First
		DISPQ_SCAN_BFF = 2, // Bottom Field First
		DISPQ_SCAN_PROG = 3, // Progressive Frame
		DISPQ_SCAN_32bits = 0x20110531,
	} ui32DisplayInfo;

	enum DISPQ_FRAME_FORMAT {
		DISPQ_FRAME_FORMAT_420,
		DISPQ_FRAME_FORMAT_422,
		DISPQ_FRAME_FORMAT_444,
		DISPQ_FRAME_FORMAT_RGB,
	} FrameFormat;

	BOOLEAN bDiscont;
	UINT32 ui32DTS;
	UINT32 ui32PTS;
	UINT32 ui32NextPTS;
	UINT32 enq_gstc;
	UINT64 ui64TimeStamp;
	UINT32 ui32BT;
	UINT32 ui32BP;
	UINT32 ui32UId;
	UINT32 ui32DisplayPeriod;
	UINT32 ui32NumRemainingVsync;
	UINT8 ui8ActiveFormatDescription;
	BOOLEAN bDirectMediaOnlyFlag;
	UINT16 ui16ParW;
	UINT16 ui16ParH;
	BOOLEAN bChangeDispMode;
	BOOLEAN bSVP;
	BOOLEAN bFGSMode; // film grain mode

	/* callback function when display completed */
	void (*displayed_callback)(void *arg, struct S_DISPQ_BUF *buffer);
	void *displayed_callback_arg;
	//BOOLEAN bDispResult;	// 1: Display Successed  0: Fail(Discarded)
	enum {
		DISP_RESULT_DISCARD = 0,
		DISP_RESULT_SUCCESS = 1,
		DISP_RESULT_FREERUN = 2,
	} ui32DispResult;

	void *pBufferPriv;
} S_DISPQ_BUF_T;

typedef S_DISPQ_BUF_T DISPQ_FRM_T;

void DISP_Q_Init(void);
void DISP_Q_Reset(int ch);
BOOLEAN DISP_Q_Open(int ch, UINT32 ui32NumOfDq);
void DISP_Q_Close(int ch);
BOOLEAN DISP_Q_Push_callback(int ch, S_DISPQ_BUF_T *psDisBuf,
							 void (*displayed_callback)(void *arg,
														S_DISPQ_BUF_T *buffer),
							 void *displayed_callback_arg);
BOOLEAN DISP_Q_Push_clearq(int ch, S_DISPQ_BUF_T *psDisBuf, clear_q_t *clear_q);
BOOLEAN DISP_Q_Pop(int ch, S_DISPQ_BUF_T *psDisBuf);
S_DISPQ_BUF_T *DISP_Q_Peep(int ch);
UINT32 DISP_Q_NumActive(int ch);
UINT32 DISP_Q_NumFree(int ch);
BOOLEAN DISP_Q_Ref(int ch, S_DISPQ_BUF_T *buf);
void DISP_Q_Reset_Basetime(int ch);
void DISP_Q_print_entry(struct seq_file *m, S_DISPQ_BUF_T *pstBuf);

wait_queue_head_t *DISP_Q_GetWait(int ch);

#endif /* _VDEC_DISP_Q_H_ */
