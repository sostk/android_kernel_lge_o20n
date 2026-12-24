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

/** @file
 *
 * main driver implementation for de device.
 * de device will teach you how to make device driver with new platform.
 *
 * author     youngki.lyu@lge.com
 * version    0.1
 * date       2011.05.03
 * note       Additional information.
 *
 */

#ifndef _VDEC_VDISP_DRV_H_
#define _VDEC_VDISP_DRV_H_

#include "vdec_type_defs.h"
#include "de_if_drv.h"
#include "pts_drv.h"
#include "disp_q.h"

#define CLKSRC_BIT_NUM_PDEC (8) // 0x100 ~ 0x103
#define CLKSRC_BIT_NUM_GSTC (9) // 0x200 ~ 0x201

typedef enum {
	VDISP_MODE_DOLBY = (1 << 0),
	VDISP_MODE_HFR = (1 << 1),
	VDISP_MODE_8K = (1 << 2),
	VDISP_MODE_HFR_INTERNAL = (1 << 3),
	VDISP_MODE_LOW_DELAY = (1 << 4),
	VDISP_MODE_MULTI_VENC = (1 << 5)
} VDISP_MODE_E;

enum vdisp_freeze_type {
	VDISP_FREEZE_PTS = 1, // when target pts comes, state change to freeze.
	VDISP_UNFREEZE = 0 // no pts matching, just unfreeze.
};

#define VDISP_CLK_MASK_STC 0x100
#define VDISP_CLK_MASK_GSTC 0x200
typedef enum {
	VDISP_CLK_PDEC0 = VDISP_CLK_MASK_STC + 0,
	VDISP_CLK_PDEC1,
	VDISP_CLK_PDEC2,
	VDISP_CLK_PDEC3,
	VDISP_CLK_GSTC = VDISP_CLK_MASK_GSTC + 0,
	VDISP_CLK_GSTC0 = VDISP_CLK_GSTC,
	VDISP_CLK_GSTC1,
} VDISP_CLK_SRC;

typedef enum {
	VDISP_ST_EMPTY = 1,
	VDISP_ST_SYNC_DIFF, //data unit: ms, +:delay, -:early displayed
	VDISP_ST_GOOD_VIDEO,
	VDISP_ST_DISCONNECT,
	VDISP_ST_NO_CONNECT_IN_DSC
} VDISP_STATUS_TYPE;

typedef void (*VDISP_STATUS_CB)(UINT8 u8VdispCh, VDISP_STATUS_TYPE eType,
								ULONG u32Data);

void VDISP_Init(void);

struct VDISP_OpenParam {
	S_DISPQ_BUF_T *dispq_buf;
	VDISP_CLK_SRC clock_src;
	unsigned int queue_size;
	unsigned int flags;
	unsigned int display_offset_ms;

	PTS_MATCH_MODE_E pts_match;
	unsigned int freerun_threshold;
	unsigned int drop_threshold;

	unsigned int fr_num;
	unsigned int fr_den;
	unsigned int es_fr_num;
	unsigned int es_fr_den;
	bool interlace;
	int vdisp_run_in_lite_model;
	unsigned int dpb_map_mode;
	unsigned int max_width;
	unsigned int max_height;
	unsigned int ts_gap_average;
	unsigned int vsync_xtimes;
};

SINT8 VDISP_Open(UINT8 ui8VdispInst, struct VDISP_OpenParam *param,
				 VDISP_STATUS_CB fpStatusCb);
void VDISP_Close(UINT8 u8VdispCh);
void VDISP_Suspend(void);
void VDISP_Resume(void);
void VDISP_SetFreerunTholdVal(UINT8 ui8Ch, UINT32 ui32Thold);
UINT32 VDISP_GetFreerunTholdVal(UINT8 ui8Ch);
void VDISP_SetDisplayOffset(UINT8 u8VdispCh, UINT32 ui32DisplayOffset_ms);
void VDISP_SetFrameRate(UINT8 u8VdispCh, UINT32 u32Res, UINT32 u32Div);
void VDISP_Reset(UINT8 u8VdispCh);
void VDISP_Start(UINT8 u8VdispCh);
void VDISP_Step(UINT8 u8VdispCh);
void VDISP_Stop(UINT8 u8VdispCh);
void VDISP_Flush_All(UINT8 u8VdispCh);
void VDISP_Flush(UINT8 u8VdispCh);
void VDISP_Freeze(UINT8 u8VdispCh, BOOLEAN bOnOff);
void VDISP_RepeatFrame(UINT8 u8VdispCh, UINT8 u8nRepeat);
UINT8 VDISP_SetOutPort(UINT8 u8VdispCh, UINT8 ui8OutPort, BOOLEAN bIsConnect);
BOOLEAN VDISP_SetClkSrc(UINT8 u8VdispCh, VDISP_CLK_SRC eClockSrc);
void VDISP_SetMatchMode(UINT8 u8VdispCh, PTS_MATCH_MODE_E eMatchMode);
void VDISP_SetMaxQlen(UINT8 u8VdispCh, UINT8 u8MaxQlen);
void VDISP_SetR2RNums(UINT8 u8VdispCh, int buf_level);
void VDISP_SetSpeed(UINT8 u8VdispCh, SINT32 i32Speed, BOOLEAN bFullDispTrick);
void VDISP_SetBaseTime(UINT8 u8VdispCh, UINT32 ui32BaseTime,
					   UINT32 ui32BasePTS);
UINT32 VDISP_GetDispQLen(UINT8 u8VdispCh);
void VDISP_SendNewFrame(UINT8 u8VdispCh, S_DISPQ_BUF_T *data,
						void (*displayed_callback)(void *arg,
												   S_DISPQ_BUF_T *buffer),
						void *displayed_callback_arg);
void VDISP_Freeze_with_PTS(UINT8 u8VdispCh, enum vdisp_freeze_type type,
						   UINT32 target_pts);
typedef struct {
	int width;
	int height;

	int fr_num;
	int fr_den;
} S_VDISP_DISP_INFO_T;
void VDISP_GetCurrentInfo(UINT8 k8VdispCh, S_VDISP_DISP_INFO_T *psInfo);
BOOLEAN VDISP_IsConnected(UINT8 ui8Ch);
UINT32 VDISP_GetRateInfo(UINT8 u8VdispCh, UINT32 *pui32FrameRateRes,
						 UINT32 *pui32FrameRateDiv);
#endif /* _VDEC_VDISP_DRV_H_ */
