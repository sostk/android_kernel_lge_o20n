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
 * date       2011.11.26
 * note       Additional information.
 *
 */

#ifndef _VDEC_PTS_H_
#define _VDEC_PTS_H_

#include "vdec_type_defs.h"
#include "disp_q.h"

#define VDEC_PTS_BIT_SIZE 32
#define VDEC_PTS_MASK (0xFFFFFFFF >> (32 - VDEC_PTS_BIT_SIZE))

typedef enum {
	STC_PTS_NONE = 0,
	STC_PTS_DISCARD,
	STC_PTS_SMOOTH_DISCARD,
	STC_PTS_MATCHED,
	STC_PTS_SMOOTH_WAITING,
	STC_PTS_WAITING,
	STC_PTS_FREERUN,
	STC_PTS_MAX,
	STC_PTS_MAX_STR_LEN = 18,
	STC_PTS_UINT32 = 0x20110716
} PTS_MATCH_E;

typedef enum {
	PTS_MATCH_ENABLE = 0,
	PTS_MATCH_FREERUN_BASED_SYNC,
	PTS_MATCH_FREERUN_IGNORE_SYNC,
	PTS_MATCH_ADAPTIVE_FREERUN,
	PTS_MATCH_R2R_FREERUN,
	PTS_MATCH_DIRECT_VIDEO,
	PTS_MATCH_MODE_MAX,
	PTS_MATCH_MODE_STR_LEN = 20,
	PTS_MATCH_MODE_UINT32 = 0x20120330
} PTS_MATCH_MODE_E;

struct r2r_info {
	int red_line;
	int blue_line;
	int green_line;

	bool wait_until_red;
	bool blue_toggler;
};

struct _PTS_T;
typedef struct _PTS_T PTS_T;

#define PTS_CLK_MASK_STC 0x100
#define PTS_CLK_MASK_GSTC 0x200
typedef enum {
	PTS_CLK_PDEC0 = PTS_CLK_MASK_STC + 0,
	PTS_CLK_PDEC1,
	PTS_CLK_PDEC2,
	PTS_CLK_PDEC3,
	PTS_CLK_GSTC = PTS_CLK_MASK_GSTC + 0,
	PTS_CLK_GSTC0 = PTS_CLK_GSTC,
	PTS_CLK_GSTC1,
} PTS_CLK_SRC;

// equivalent to VDISP_MODE_E
typedef enum {
	PTS_MODE_DOLBY = (1 << 0),
	PTS_MODE_HFR = (1 << 1),
	PTS_MODE_8K = (1 << 2)
} PTS_MODE_E;

typedef struct {
	PTS_CLK_SRC pts_clksrc;
	UINT32 u32DispOffsetMs;
	UINT32 pts_disp_mode;
	UINT32 drop_threshold;
	UINT32 match_mode;
} PTS_OpenParam;

extern char azMatchType[STC_PTS_MAX][STC_PTS_MAX_STR_LEN];

#define VDEC_UNKNOWN_PTS 0xFFFFFFFE

#ifdef __cplusplus
extern "C" {
#endif

static inline const char *PTS_MatchModeName(PTS_MATCH_MODE_E mat)
{
	switch (mat) {
	default:
		return "unknown";
	case PTS_MATCH_ENABLE:
		return "enable";
	case PTS_MATCH_FREERUN_BASED_SYNC:
		return "freerun_based_sync";
	case PTS_MATCH_FREERUN_IGNORE_SYNC:
		return "freerun_ignore_sync";
	case PTS_MATCH_ADAPTIVE_FREERUN:
		return "adaptive_freerun";
	case PTS_MATCH_R2R_FREERUN:
		return "r2r_freerun";
	case PTS_MATCH_DIRECT_VIDEO:
		return "direct_video";
	}
}

void PTS_Init(void);
PTS_T *PTS_GetHandler(UINT8 ui8SyncCh);
PTS_T *PTS_Open(UINT8 ui8SyncCh, PTS_OpenParam *pstPTSOpenParam);
PTS_T *PTS_Close(UINT8 ui8SyncCh);
void PTS_SetDisplayOffset(PTS_T *pstSync, UINT32 ui32DisplayOffset_ms);
void PTS_Reset(PTS_T *pstSync);
void PTS_Start(UINT8 ui8SyncCh, BOOLEAN bStep);
void PTS_Stop(UINT8 ui8SyncCh);
void PTS_SetMatchMode(PTS_T *pstSync, PTS_MATCH_MODE_E eMatchMode);
PTS_MATCH_MODE_E PTS_GetMatchMode(PTS_T *pstSync);
void PTS_Set_BaseTime(PTS_T *pstSync, UINT32 ui32BaseTime, UINT32 ui32BasePTS);
void PTS_Get_BaseTime(PTS_T *pstSync, UINT32 *pui32BaseTime,
					  UINT32 *pui32BasePTS);
void PTS_SetMaxQlen(PTS_T *pstSync, UINT8 max_qlen);
UINT32 PTS_GetMaxQlen(PTS_T *pstSync);
void PTS_SetR2RNums(PTS_T *pstSync, UINT32 buf_level);
void PTS_Flush(PTS_T *pstSync);
void PTS_SetDiscardLv(UINT8 u8Lv);
void PTS_NotiCurQlen(PTS_T *pstSync, SINT32 i32Qlen);
PTS_MATCH_E PTS_GetNewFrame(UINT8 ui8SyncCh, UINT32 ui32STC,
							S_DISPQ_BUF_T *psPopDisBuf, UINT32 ui32GSTC,
							BOOLEAN *pbInterlaced);
SINT32 PTS_GetDiff(PTS_T *pstSync);
void PTS_IncrFrmCnt(PTS_T *pstSync);
UINT32 PTS_CheckFrame(PTS_T *pstSync, S_DISPQ_BUF_T *pstDqFrame);
void PTS_SetSkipMode(UINT8 u8SyncCh, BOOLEAN bSkipMode);
PTS_MATCH_E PTS_MatchCheck(PTS_T *pstSync, UINT32 ui32PTS, UINT32 ui32STC,
						   UINT32 ui32PTS_Prev);
void PTS_SetPhaseShift(PTS_T *pstSync, SINT32 shift);
BOOLEAN PTS_SetUseGstc(UINT8 ui8SyncCh, BOOLEAN bUseGstc);
void PTS_SetFreerunTholdValue(UINT8 ch, UINT32 val);
UINT32 PTS_GetFreerunTholdValue(UINT8 ch);
void PTS_Set_ConnectInfo(PTS_T *pstPts, UINT8 ui8Out, BOOLEAN bConnect);

#ifdef __cplusplus
}
#endif

#endif /* _VDEC_PTS_H_ */
