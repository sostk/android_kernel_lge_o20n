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
 * version    1.0
 * date       2011.06.14
 * note       Additional information.
 *
 * @addtogroup lg115x_vdec
 * @{
 */

/*-----------------------------------------------------------------------------
 *   Control Constants
 *----------------------------------------------------------------------------*/
#define SYNC_WAIT_THOLD                                                        \
	(10 * 90000) // previous value is (256), change to 10sec at 2018.08.03
#define SYNC_DCARD_THOLD                                                       \
	(60 * 90000) // previous value is (2048), change to 60sec at 2018.08.03

#define SYNC_SMTH_WAIT_THOLD (4) // this is the number of frames
#define SYNC_SMTH_DCARD_THOLD                                                  \
	(20) // previous value is (64) this is the number of frames

#define PTS_CONTINUITY_DURATION                                                \
	(20) // previous value is (64) this is the number of frames
#define PTS_CONTINUITY_COUNT (16)
#define VDEC_FAST_CHCH_FRAME (1)
#define VDEC_FRAME_MAX_DURATION (750) // 120Hz duration 90K scaled

#define LOG_NAME vdec_pts
#define LOG_LEVEL log_level_noti
#define PTS_HFR_FLAG 1
#define CONSECUTIVE_DROP_NUM 1

/*-----------------------------------------------------------------------------
 *   File Inclusions
 *----------------------------------------------------------------------------*/
#include <linux/seq_file.h>
#include <linux/slab.h> /* kzalloc(), kfree() */
#include "log.h"
#include "pts_drv.h"
#include "disp_q.h"
#include "vdec_rate.h"
#include "hal/top_rc.h"
#include "hal/vdec_base.h"

static int dbg_disp_offset;
static unsigned int vdec_adpq_len = 7;
module_param(dbg_disp_offset, int, 0644);
module_param(vdec_adpq_len, uint, 0644);
static UINT32 ui32FreerunTholdValue[PTS_NUM_OF_CH];
/*-----------------------------------------------------------------------------
 *   Constant Definitions
 *----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
 *   Macro Definitions
 *----------------------------------------------------------------------------*/
#define PTS_GET_PTS_OFFSET(_prev, _curr)                                       \
	(((_curr) < (_prev)) ? ((_curr) + VDEC_PTS_MASK - (_prev)) :               \
						   (_curr) - (_prev))

#define PTS_GET_OFFSET(pts, base, offset)                                      \
	do {                                                                       \
		(offset) = (pts) - (base);                                             \
		if (((SINT32)(offset)) > (SINT32)(VDEC_PTS_MASK >> 1))                 \
			(offset) -= (VDEC_PTS_MASK);                                       \
		else if (((SINT32)(offset)) < -(SINT32)(VDEC_PTS_MASK >> 1))           \
			(offset) += (VDEC_PTS_MASK);                                       \
	} while (0)

#define PTS_CHECK_PTS_WRAPAROUND(_pts) ((_pts)&VDEC_PTS_MASK)

/*-----------------------------------------------------------------------------
 *   Type Definitions
 *----------------------------------------------------------------------------*/
typedef enum {
	PTS_CONTINUITY_NONE = 0,
	PTS_CONTINUITY_NORMAL,
	PTS_CONTINUITY_SAME,
	PTS_CONTINUITY_JITTER,
	PTS_CONTINUITY_MAX,
	PTS_CONTINUITY_MAX_STR_LEN = 15,
	PTS_CONTINUITY_UINT32 = 0x20110809
} PTS_CONTINUITY_E;

typedef enum {
	PTS_DQ_NONE = 0,
	PTS_DQ_UNDERRUN,
	PTS_DQ_NORMAL,
	PTS_DQ_OVERFLOW,
	PTS_DQ_UINT32 = 0x20110716
} E_PTS_FLOW_T;

struct _PTS_T {
	UINT32 ui8SyncCh;

	UINT32 u32nFrame;
	BOOLEAN bSmoothEn;
	UINT32 u32SmWaitCnt;
	UINT32 u32SmDiscardCnt;
	// using in sendnew frame for update of PTS FR
	UINT32 ui32PTS_Prev;

	PTS_CONTINUITY_E ePtsCont;
	UINT32 u32PtsContnCnt;
	UINT32 u32ContnFrmCnt;
	SINT32 i32SyncDiff;
	UINT32 u32AdpMaxQLen;
	struct r2r_info r2r;
	UINT32 u32QLen;
	UINT8 u8DiscardLv;
	UINT16 short_qlen_thold;
	UINT16 short_qlen_cnt;
	UINT16 long_qlen_cnt;
	BOOLEAN bSkip;
	UINT32 ui32LogCnt;
	struct {
		BOOLEAN bUseGstc;
		PTS_MATCH_MODE_E eMatchMode;
		UINT32 u32DispOffsetMs;
	} Config;
	struct {
		UINT32 ui32PtsRateRes;
		UINT32 ui32PtsRateDiv;
		UINT32 ui32BaseTime;
		UINT32 ui32BasePTS;
		BOOLEAN bInterlaced;
	} Rate;
	struct {
		UINT32 ui32LogTick_GetNew;
		UINT32 ui32LogTick_GetNewNo;
		UINT32 ui32LogTick_Noti;
		UINT32 ui32LogTick_Match;
		UINT32 ui32LogTick_Pause;
		UINT32 ui32TotalFrameCount;
	} Debug;
	SINT32 phase_shift;
	PTS_CLK_SRC eClkSrc;
	unsigned int pts_disp_mode;
	struct {
		UINT8 ui8VdoChNum;
		BOOLEAN bIsConnection;
	} ConnectInfo;

	// for freerun init buffering
	UINT32 ui32FreerunInitTime;
	// for Google direct video
	UINT32 drop_threshold;
	UINT32 drop_count;
	BOOLEAN frame_drop_on;
};

/*-----------------------------------------------------------------------------
 *   External Function Prototype Declarations
 *----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
 *   External Variables
 *----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
 *   global Functions
 *----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
 *   global Variables
 *----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
 *   Static Function Prototypes Declarations
 *----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
 *   Static Variables
 *----------------------------------------------------------------------------*/
static PTS_T *gpstPts[PTS_NUM_OF_CH];
static UINT32 gu32nFastChChFrame;
static UINT8 gu8DiscardLv = 2;

static char conti_string[PTS_CONTINUITY_MAX][PTS_CONTINUITY_MAX_STR_LEN] = {
	[PTS_CONTINUITY_NONE] = "NONE",
	[PTS_CONTINUITY_NORMAL] = "NORMAL",
	[PTS_CONTINUITY_SAME] = "SAME",
	[PTS_CONTINUITY_JITTER] = "JITTER"
};

char azMatchType[STC_PTS_MAX][STC_PTS_MAX_STR_LEN] = {
	[STC_PTS_NONE] = "NONE",
	[STC_PTS_DISCARD] = "DISCARD",
	[STC_PTS_SMOOTH_DISCARD] = "SMOOTH DISCARD",
	[STC_PTS_MATCHED] = "MATCHED",
	[STC_PTS_SMOOTH_WAITING] = "SMOOTH WAITING",
	[STC_PTS_WAITING] = "WAITING",
	[STC_PTS_FREERUN] = "FREERUN"
};

char azMatchMode[PTS_MATCH_MODE_MAX][PTS_MATCH_MODE_STR_LEN] = {
	[PTS_MATCH_ENABLE] = "ENABLE",
	[PTS_MATCH_FREERUN_BASED_SYNC] = "FREERUN_BASED_SYNC",
	[PTS_MATCH_FREERUN_IGNORE_SYNC] = "FREERUN_IGNORE_SYNC",
	[PTS_MATCH_ADAPTIVE_FREERUN] = "ADAPTIVE_FREERUN",
	[PTS_MATCH_R2R_FREERUN] = "R2R_FREERUN",
	[PTS_MATCH_DIRECT_VIDEO] = "MATCH_DIRECT_VIDEO"
};
/**
********************************************************************************
* @brief
*
* @remarks
*  DETAIL INFORMATION
* @par requirements:
*
* @param
*
* @return
*
********************************************************************************
*/
void PTS_Reset(PTS_T *pstPts)
{
	if (pstPts == NULL) {
		log_error("[PTS][Err] null pointer %p %s\n", pstPts, __FUNCTION__);
		return;
	}

	log_info("[PTS%d][DBG] PTS Reset\n", pstPts->ui8SyncCh);

	pstPts->u32nFrame = 0;
	pstPts->ui32PTS_Prev = 0xFFFFFFFF;
	pstPts->ePtsCont = PTS_CONTINUITY_NORMAL;
	pstPts->u8DiscardLv = gu8DiscardLv;
	pstPts->bSmoothEn = FALSE;
	pstPts->u32SmWaitCnt = 0;
	pstPts->u32SmDiscardCnt = 0;
	pstPts->u32PtsContnCnt = 0;
	pstPts->u32ContnFrmCnt = 0;
	pstPts->i32SyncDiff = 0;
	pstPts->u32AdpMaxQLen = vdec_adpq_len;
	pstPts->u32QLen = 0;
	pstPts->short_qlen_thold = 100;
	pstPts->short_qlen_cnt = 101;
	pstPts->long_qlen_cnt = 0;
	pstPts->phase_shift = 0;
	pstPts->ui32LogCnt = 0;
	pstPts->ui32FreerunInitTime = 0xFFFFFFFF;
	pstPts->drop_threshold = 0;
	pstPts->drop_count = 0;
	pstPts->frame_drop_on = FALSE;
	pstPts->r2r.wait_until_red = true;

	// RATE
	pstPts->Rate.ui32PtsRateRes = 0;
	pstPts->Rate.ui32PtsRateDiv = 1;
	pstPts->Rate.ui32BaseTime = 0xFFFFFFFF;
	pstPts->Rate.ui32BasePTS = 0xFFFFFFFF;
	pstPts->Rate.bInterlaced = TRUE;
	// DEBUG
	pstPts->Debug.ui32LogTick_GetNew = 0;
	pstPts->Debug.ui32LogTick_GetNewNo = 0;
	pstPts->Debug.ui32LogTick_Noti = 0x40;
	pstPts->Debug.ui32LogTick_Match = 0x80;
	pstPts->Debug.ui32LogTick_Pause = 0;
	pstPts->Debug.ui32TotalFrameCount = 0;
	// CONFIG
	pstPts->Config.eMatchMode = PTS_MATCH_ENABLE;
	// Connect info
	pstPts->ConnectInfo.ui8VdoChNum = 0xFF;
	pstPts->ConnectInfo.bIsConnection = FALSE;

	return;
}

PTS_T *PTS_GetHandler(UINT8 ui8SyncCh)
{
	if (ui8SyncCh >= PTS_NUM_OF_CH) {
		log_error("[PTS] wrong ch num %d\n", ui8SyncCh);
		return NULL;
	}

	return gpstPts[ui8SyncCh];
}

/**
********************************************************************************
* @brief
*
* @remarks
*  DETAIL INFORMATION
* @par requirements:
*
* @param
*
* @return
*
********************************************************************************
*/
void PTS_Init(void)
{
	VRATE_Init();
	gu32nFastChChFrame = VDEC_FAST_CHCH_FRAME;

	log_info("[PTS][NOTI] PTS init !!\n");
	return;
}

void PTS_Set_ConnectInfo(PTS_T *pstPts, UINT8 ui8Out, BOOLEAN bConnect)
{
	if (pstPts == NULL) {
		log_error("[PTS] null pointer, %s\n", __FUNCTION__);
		return;
	}

	log_info("[PTS%d][DBG] Connect info : src %d --> dst %d (%s)\n",
			 pstPts->ui8SyncCh, pstPts->ui8SyncCh, ui8Out,
			 (bConnect == TRUE) ? "Connect" : "Disconnect");

	pstPts->ConnectInfo.ui8VdoChNum = ui8Out;
	pstPts->ConnectInfo.bIsConnection = bConnect;
}
/**
********************************************************************************
* @brief
*
* @remarks
*  DETAIL INFORMATION
* @par requirements:
*
* @param
*
* @return
*
********************************************************************************
*/
BOOLEAN PTS_SetUseGstc(UINT8 ui8SyncCh, BOOLEAN bUseGstc)
{
	PTS_T *pstPts;

	pstPts = PTS_GetHandler(ui8SyncCh);
	if (pstPts == NULL) {
		log_error("[PTS%d] fail to get handler!!\n", ui8SyncCh);
		return FALSE;
	}

	if (pstPts->Config.bUseGstc != bUseGstc) {
		pstPts->Config.bUseGstc = bUseGstc;
	}
	log_info("[PTS%d] bUse Gstc : %s\n", ui8SyncCh,
			 (bUseGstc == TRUE) ? "true" : "false");
	return TRUE;
}

PTS_T *PTS_Open(UINT8 ui8SyncCh, PTS_OpenParam *pstPTSOpenParam)
{
	BOOLEAN bUseGstc = FALSE;

	if (ui8SyncCh >= PTS_NUM_OF_CH) {
		log_error("[PTS%d][Err] Invalid channel !!\n", ui8SyncCh);
		return NULL;
	}
	if (gpstPts[ui8SyncCh] == NULL) {
		/* Alloc PTS struct memory */
		gpstPts[ui8SyncCh] = kzalloc(sizeof(PTS_T), GFP_KERNEL);
		if (gpstPts[ui8SyncCh] == NULL) {
			log_error("[PTS%d] Fail to alloc PTS struct!!\n", ui8SyncCh);
			return NULL;
		}
		bUseGstc = pstPTSOpenParam->pts_clksrc & PTS_CLK_MASK_GSTC;
		/* initialize struct */
		PTS_Reset(gpstPts[ui8SyncCh]);
		gpstPts[ui8SyncCh]->ui8SyncCh = ui8SyncCh;
		gpstPts[ui8SyncCh]->Config.bUseGstc = bUseGstc;
		gpstPts[ui8SyncCh]->Config.eMatchMode = pstPTSOpenParam->match_mode;
		gpstPts[ui8SyncCh]->Config.u32DispOffsetMs =
				pstPTSOpenParam->u32DispOffsetMs;
		gpstPts[ui8SyncCh]->eClkSrc = pstPTSOpenParam->pts_clksrc;
		gpstPts[ui8SyncCh]->pts_disp_mode = pstPTSOpenParam->pts_disp_mode;
		gpstPts[ui8SyncCh]->drop_threshold = pstPTSOpenParam->drop_threshold;

		VRATE_Open(ui8SyncCh);
		VRATE_SetUseGSTC(ui8SyncCh, bUseGstc);
		// change freerun threshold from 4sec to 5sec at 2018.10.18
		ui32FreerunTholdValue[ui8SyncCh] = (5 * 90000);
		log_noti("[PTS%d] Match Mode %d(%s)\n", ui8SyncCh,
				 pstPTSOpenParam->match_mode,
				 azMatchMode[pstPTSOpenParam->match_mode]);
		log_info("[PTS%d][NOTI] Display Offset: %d disp_mode %d\n", ui8SyncCh,
				 pstPTSOpenParam->u32DispOffsetMs,
				 pstPTSOpenParam->pts_disp_mode);
	} else {
		log_error("[PTS%d] Already Alloc pts struct !!!\n", ui8SyncCh);
		return NULL;
	}

	return gpstPts[ui8SyncCh];
}

/**
********************************************************************************
* @brief
*
* @remarks
*  DETAIL INFORMATION
* @par requirements:
*
* @param
*
* @return
*
********************************************************************************
*/
PTS_T *PTS_Close(UINT8 ui8SyncCh)
{
	PTS_T *pstPts;

	if (ui8SyncCh >= PTS_NUM_OF_CH) {
		log_error("[PTS%d][Err] Invalid PTS Channel\n", ui8SyncCh);
		return NULL;
	}
	pstPts = PTS_GetHandler(ui8SyncCh);
	if (pstPts == NULL) {
		log_error("[PTS%d][Err] Already NULL PTS struct\n", ui8SyncCh);
		return NULL;
	}
	VRATE_Close(ui8SyncCh);
	log_info("[PTS%d][DBG] PTS Close\n", ui8SyncCh);
	/* free PTS struct */
	kfree(pstPts);
	gpstPts[ui8SyncCh] = NULL;

	return NULL;
}

/**
********************************************************************************
* @brief
*
* @remarks
*  DETAIL INFORMATION
* @par requirements:
*
* @param
*
* @return
*
********************************************************************************
*/
void PTS_SetFreerunTholdValue(UINT8 ch, UINT32 val)
{
	if (ch >= PTS_NUM_OF_CH) {
		log_error("[PTS%d][Err] %s\n", ch, __FUNCTION__);
		return;
	}
	//val is msec, so if 4 sec, val is 4000
	ui32FreerunTholdValue[ch] = (val * 90);
	log_info("[PTS%d][DBG] Live FreeRun threshold value: %dsec %s\n", ch,
			 val / 1000, __FUNCTION__);
}

UINT32 PTS_GetFreerunTholdValue(UINT8 ch)
{
	if (ch >= PTS_NUM_OF_CH) {
		log_error("[PTS%d][Err] %s\n", ch, __FUNCTION__);
		return 0;
	}
	return (ui32FreerunTholdValue[ch] / 90);
}

void PTS_SetDisplayOffset(PTS_T *pstPts, UINT32 u32DispOffsetMs)
{
	if (pstPts == NULL) {
		log_error("[PTS] null pointer, %s\n", __FUNCTION__);
		return;
	}

	log_info("[PTS%d][DBG] DisplayOffset: %dms, %s\n", pstPts->ui8SyncCh,
			 u32DispOffsetMs, __FUNCTION__);

	pstPts->Config.u32DispOffsetMs = u32DispOffsetMs;
}

SINT32 PTS_GetDisplayOffset(PTS_T *pstPts)
{
	if (pstPts == NULL) {
		log_error("[PTS] null pointer, %s\n", __FUNCTION__);
		return 0;
	}

	return pstPts->Config.u32DispOffsetMs;
}

void PTS_SetPhaseShift(PTS_T *pstPts, SINT32 shift)
{
	UINT32 frame_intv;
	UINT8 ui8SyncCh;

	ui8SyncCh = pstPts->ui8SyncCh;
	frame_intv = VRATE_GetDuration(pstPts->ui8SyncCh);

	pstPts->phase_shift += shift;

	log_info("[PTS%d] add phase shift %d, => %d\n", pstPts->ui8SyncCh, shift,
			 pstPts->phase_shift);

	// range check
	if (pstPts->phase_shift > (SINT32)(frame_intv / 2))
		pstPts->phase_shift -= frame_intv;
	else if (pstPts->phase_shift < -((SINT32)(frame_intv / 2)))
		pstPts->phase_shift += frame_intv;
}
/**
********************************************************************************
* @brief
*
* @remarks
*  DETAIL INFORMATION
* @par requirements:
*
* @param
*
* @return
*
********************************************************************************
*/
void PTS_SetMatchMode(PTS_T *pstPts, PTS_MATCH_MODE_E eMatchMode)
{
	if (pstPts == NULL) {
		log_error("[PTS] wrong handler %p, %s\n", pstPts, __FUNCTION__);
		return;
	}

	log_info("[PTS%d] Set Match Mode %d\n", pstPts->ui8SyncCh, eMatchMode);

	switch (eMatchMode) {
	case PTS_MATCH_ENABLE:
	case PTS_MATCH_FREERUN_BASED_SYNC:
	case PTS_MATCH_FREERUN_IGNORE_SYNC:
	case PTS_MATCH_ADAPTIVE_FREERUN:
	case PTS_MATCH_R2R_FREERUN:
	case PTS_MATCH_DIRECT_VIDEO:
		log_info("[PTS%d] Match Mode %d(%s) -> %d(%s)\n", pstPts->ui8SyncCh,
				 pstPts->Config.eMatchMode,
				 azMatchMode[pstPts->Config.eMatchMode], eMatchMode,
				 azMatchMode[eMatchMode]);

		pstPts->Config.eMatchMode = eMatchMode;
		break;
	default:
		log_error("[PTS%d][Err] Match Mode:%d, %s\n", pstPts->ui8SyncCh,
				  eMatchMode, __FUNCTION__);
		break;
	}
}

PTS_MATCH_MODE_E PTS_GetMatchMode(PTS_T *pstPts)
{
	if (pstPts == NULL) {
		log_error("[PTS] wrong handler %p, %s\n", pstPts, __FUNCTION__);
		return 0;
	}

	log_user3("[PTS%d] Get Match Mode %d\n", pstPts->ui8SyncCh,
			  pstPts->Config.eMatchMode);

	return pstPts->Config.eMatchMode;
}

void PTS_SetMaxQlen(PTS_T *pstPts, UINT8 max_qlen)
{
	if (pstPts == NULL) {
		log_error("[PTS] wrong handler %p, %s\n", pstPts, __FUNCTION__);
		return;
	}

	pstPts->u32AdpMaxQLen = max_qlen;
}

UINT32 PTS_GetMaxQlen(PTS_T *pstPts)
{
	if (pstPts == NULL) {
		log_error("[PTS] wrong handler %p, %s\n", pstPts, __FUNCTION__);
		return 0;
	}

	return pstPts->u32AdpMaxQLen;
}

void PTS_SetR2RNums(PTS_T *pstPts, UINT32 buf_level)
{
	if (buf_level > 200) {
		log_noti("[PTS%d] r2r red line %d is over max, clip it to max(200)\n",
				 pstPts->ui8SyncCh, buf_level);
		buf_level = 200;
	}

	pstPts->r2r.red_line = buf_level;
	pstPts->r2r.blue_line = buf_level + 200;
	pstPts->r2r.green_line = buf_level + 500;
}

/**
********************************************************************************
* @brief
*
* @remarks
*  DETAIL INFORMATION
* @par requirements:
*
* @param
*
* @return
*
********************************************************************************
*/
void PTS_Set_BaseTime(PTS_T *pstPts, UINT32 ui32BaseTime, UINT32 ui32BasePTS)
{
	UINT8 ui8SyncCh;

	if (pstPts == NULL) {
		log_error("[PTS] wrong handler %p, %s\n", pstPts, __FUNCTION__);
		return;
	}

	ui8SyncCh = pstPts->ui8SyncCh;

	if (ui32BasePTS == VDEC_UNKNOWN_PTS) {
		log_info("[PTS%d][DBG] Unknwon PTS, %s\n", pstPts->ui8SyncCh,
				 __FUNCTION__);
		return;
	}
	// if base time and base PTS are same to previous one,
	// do not set information.
	if ((ui32BaseTime == pstPts->Rate.ui32BaseTime) &&
		(ui32BasePTS == pstPts->Rate.ui32BasePTS))
		return;

	ui32BaseTime &= VDEC_PTS_MASK;
	ui32BasePTS &= VDEC_PTS_MASK;
	pstPts->phase_shift = 0;
	/* After Setbasetime we turn off smooth, because pause->play */
	pstPts->bSmoothEn = FALSE;

	log_info("[PTS%d] Pre BaseTime:%u, PTS:%u\n", pstPts->ui8SyncCh,
			 pstPts->Rate.ui32BaseTime, pstPts->Rate.ui32BasePTS);
	log_info("[PTS%d]    Set new -> BaseTime:%u, PTS:%u\n", pstPts->ui8SyncCh,
			 ui32BaseTime, ui32BasePTS);

	pstPts->Rate.ui32BaseTime = ui32BaseTime;
	pstPts->Rate.ui32BasePTS = ui32BasePTS;
}

/**
********************************************************************************
* @brief
*
* @remarks
*  DETAIL INFORMATION
* @par requirements:
*
* @param
*
* @return
*
********************************************************************************
*/
SINT32 PTS_GetDiff(PTS_T *pstPts)
{
	return pstPts->i32SyncDiff;
}

/**
********************************************************************************
* @brief
*
* @remarks
*  DETAIL INFORMATION
* @par requirements:
*
* @param
*
* @return
*
********************************************************************************
*/
void PTS_Flush(PTS_T *pstPts)
{
	UINT8 ui8SyncCh = pstPts->ui8SyncCh;

	log_info("[PTS%d] Flush: Occupancy: %d\n", ui8SyncCh,
			 DISP_Q_NumActive(ui8SyncCh));

	VRATE_Flush(ui8SyncCh);

	// Pic
	pstPts->bSmoothEn = FALSE;
	pstPts->ui32PTS_Prev = 0xFFFFFFFF;
	pstPts->ePtsCont = PTS_CONTINUITY_NORMAL;

	pstPts->u32PtsContnCnt = 0;
	pstPts->u32ContnFrmCnt = 0;
	pstPts->i32SyncDiff = 0;

	pstPts->Rate.ui32BaseTime = 0xFFFFFFFF;
	pstPts->Rate.ui32BasePTS = 0xFFFFFFFF;
}

/**
********************************************************************************
* @brief
*
* @remarks
*  DETAIL INFORMATION
* @par requirements:
*
* @param
*
* @return
*
********************************************************************************
*/
static BOOLEAN _PTS_WithinRange(UINT32 ui32STC_Start, UINT32 ui32STC_End,
								UINT32 ui32PTS)
{
	if (ui32STC_Start <= ui32STC_End) {
		if ((ui32PTS > ui32STC_Start) && (ui32PTS <= ui32STC_End))
			return TRUE;
	} else {
		if ((ui32PTS > ui32STC_Start) || (ui32PTS <= ui32STC_End))
			return TRUE;
	}

	return FALSE;
}

/**
********************************************************************************
* @brief
*
* @remarks
*  DETAIL INFORMATION
* @par requirements:
*
* @param
*
* @return
*
********************************************************************************
*/
static PTS_CONTINUITY_E _PTS_CheckPtsDiscont(PTS_T *pstPts, UINT32 ui32PTS_Prev,
											 UINT32 ui32PTS_Curr,
											 UINT32 ui32STC)
{
	UINT32 ui32JitterDuration;
	UINT32 ui32JitterBoundary;
	UINT32 ui32FrameDuration;
	SINT32 i32Speed;
	UINT8 ui8SyncCh = pstPts->ui8SyncCh;
	PTS_CONTINUITY_E ePtsCont = PTS_CONTINUITY_NONE;
	static PTS_CONTINUITY_E ePreCont[PTS_NUM_OF_CH];

	// for the first frame
	if (ui32PTS_Prev == 0xFFFFFFFF)
		return PTS_CONTINUITY_NORMAL;

	ui32FrameDuration = VRATE_GetDuration(ui8SyncCh);
	if (ui32FrameDuration == 0)
		return PTS_CONTINUITY_NORMAL;

	ui32PTS_Prev &= VDEC_PTS_MASK;
	ui32PTS_Curr &= VDEC_PTS_MASK;

	i32Speed = VRATE_GetSpeed(ui8SyncCh);

	if (i32Speed == 1000)
		ui32JitterDuration = ui32FrameDuration * PTS_CONTINUITY_DURATION;
	else {
		if (i32Speed < 0)
			return PTS_CONTINUITY_NORMAL;

		ui32JitterDuration =
				ui32FrameDuration * PTS_CONTINUITY_DURATION * i32Speed / 1000;
	}

	if (ui32PTS_Prev >= ui32JitterDuration)
		ui32JitterBoundary = ui32PTS_Prev - ui32JitterDuration;
	else
		ui32JitterBoundary = ui32PTS_Prev + VDEC_PTS_MASK - ui32JitterDuration;

	if (_PTS_WithinRange(ui32JitterBoundary, ui32PTS_Prev, ui32PTS_Curr) ==
		TRUE) {
		if (ui32PTS_Prev == ui32PTS_Curr) {
			ePtsCont = PTS_CONTINUITY_SAME;
			if (!((pstPts->ui32LogCnt++) % 30)) {
				log_info("[PTS%d][Warn:0x%X] PTS Discontin - Same PTS(%d), "
						 "Occupancy: %d, FrameDuration:%d\n",
						 ui8SyncCh, ui32STC, ui32PTS_Curr,
						 DISP_Q_NumActive(ui8SyncCh), ui32FrameDuration);
			}
		} else {
			ePtsCont = PTS_CONTINUITY_JITTER;

			if (!((pstPts->ui32LogCnt++) % 30)) {
				log_info("[PTS%d][Warn:0x%X] PTS Discontinuity"
						 "- Jitter PTS(Prev:%d, Curr:%d), Occupancy: %d, "
						 "FrameDuration:%d\n",
						 ui8SyncCh, ui32STC, ui32PTS_Prev, ui32PTS_Curr,
						 DISP_Q_NumActive(ui8SyncCh), ui32FrameDuration);
			}
		}
	} else {
		ePtsCont = PTS_CONTINUITY_NORMAL;
		pstPts->ui32LogCnt = 0;
	}
	// In case of JITTER stream, trick play does not working.
	// so we change ePtsCont state to NORMAL.
	if ((i32Speed != 1000) && (ePtsCont == PTS_CONTINUITY_JITTER)) {
		ePtsCont = PTS_CONTINUITY_NORMAL;
	}

	if (ePtsCont != ePreCont[ui8SyncCh]) {
		log_info("pts conti %s => %s\n", conti_string[ePreCont[ui8SyncCh]],
				 conti_string[ePtsCont]);
	}
	ePreCont[ui8SyncCh] = ePtsCont;

	return ePtsCont;
}

/**
********************************************************************************
* @brief
*
* @remarks
*  DETAIL INFORMATION
* @par requirements:
*
* @param
*
* @return
*
********************************************************************************
*/
static PTS_MATCH_E _PTS_CheckStcPtsMatch(PTS_T *pstPts, UINT32 ui32STC,
										 UINT32 ui32PTS, UINT32 u32DispOffsetMs,
										 BOOLEAN bSmoothing)
{
	UINT32 ui32DiscardDuration;
	UINT32 ui32MatchedDuration;
	UINT32 ui32WaitingDuration;
	UINT32 ui32SmthWaitingDuration;
	UINT32 ui32SmthDiscardDuration;

	UINT32 u32DiscardBndary;
	UINT32 u32MatchBndary;
	UINT32 u32MatchBndaryEnd;
	UINT32 u32WaitBndary;
	UINT32 u32SmthWaitBndary;
	UINT32 u32SmthDcardBndr;

	UINT32 ui32StreamTime;
	UINT32 u32CompenPts;
	PTS_MATCH_E eStcPtsMatched = STC_PTS_NONE;
	UINT32 ui32DisplayOffset_90kTick;
	SINT32 i32Speed;
	UINT32 ui32FrameDuration;
	UINT8 ui8SyncCh = pstPts->ui8SyncCh;
	SINT32 i32PTS_Offset;
	UINT64 u64Temp;

	// for freerun init buffering
	UINT32 u32FrWaitBndary;
	UINT32 u32FrWaitBndaryEnd;
	UINT32 u32CurTime;

	i32Speed = VRATE_GetSpeed(ui8SyncCh);
	if (i32Speed == 0) {
		if ((pstPts->Debug.ui32LogTick_Pause % 10) == 0)
			log_info("[PTS%d][DBG:0x%X] STC Matched - Speed: %d, PTS:%d, "
					 "STC:%d, Occupancy: %d\n",
					 ui8SyncCh, ui32STC, i32Speed, ui32PTS, ui32STC,
					 DISP_Q_NumActive(ui8SyncCh));
		pstPts->Debug.ui32LogTick_Pause++;

		return STC_PTS_WAITING;
	} else {
		pstPts->Debug.ui32LogTick_Pause = 0;
	}

	ui32FrameDuration = VRATE_GetDuration(ui8SyncCh);
	if (ui32FrameDuration == 0) {
		log_error("[PTS%d][Err:0x%X] No Frame Rate\n", ui8SyncCh, ui32STC);
		return STC_PTS_FREERUN;
	}

	ui32StreamTime = ui32PTS & VDEC_PTS_MASK;

	// For debug : overriding the offset if dbg_disp_offset is set
	if (dbg_disp_offset)
		ui32DisplayOffset_90kTick = dbg_disp_offset * 90;
	else // = Xms * 90,000 / 1,000
		ui32DisplayOffset_90kTick = u32DispOffsetMs * 90;

	// In case of Dolby, display offset is set 2 frames smaller
	if ((pstPts->pts_disp_mode & PTS_MODE_DOLBY) &&
		(ui32DisplayOffset_90kTick >= ui32FrameDuration * 2))
		ui32DisplayOffset_90kTick -= ui32FrameDuration * 2;

	if (pstPts->Config.bUseGstc) {
		// Case for file play mode
		UINT32 ui32BaseTime;
		UINT32 ui32BasePTS;

		// if there was no basetime setting
		if ((pstPts->Rate.ui32BaseTime == 0xFFFFFFFF) ||
			(pstPts->Rate.ui32BasePTS == 0xFFFFFFFF)) {
			if (ui32PTS == 0xFFFFFFFF) {
				log_info("PTS value is 0xFFFFFFFF, so set FREERUN\n");
				return STC_PTS_FREERUN;
			}
			log_info("pts%d, cut basetime %08x, basePTS %08x\n", ui8SyncCh,
					 ui32STC, ui32PTS);
			PTS_Set_BaseTime(pstPts, ui32STC, ui32PTS);
		}

		ui32BaseTime = pstPts->Rate.ui32BaseTime;
		ui32BasePTS = pstPts->Rate.ui32BasePTS;

		PTS_GET_OFFSET(ui32StreamTime, ui32BasePTS, i32PTS_Offset);

		if (i32Speed == 1000) {
			// case for normal play speed
			u32CompenPts = PTS_CHECK_PTS_WRAPAROUND(
					ui32BaseTime + i32PTS_Offset + ui32DisplayOffset_90kTick +
					pstPts->phase_shift);
			ui32DiscardDuration = SYNC_DCARD_THOLD;
			ui32SmthDiscardDuration = ui32FrameDuration * SYNC_SMTH_DCARD_THOLD;
			ui32MatchedDuration = ui32FrameDuration / 2;
			if (pstPts->bSkip) {
				ui32MatchedDuration /= 2;
			}
			ui32SmthWaitingDuration = ui32FrameDuration * SYNC_SMTH_WAIT_THOLD;
			ui32WaitingDuration = SYNC_WAIT_THOLD;
			// In case of ATSC 3.0, we set freerun boundary to 5sec.
			if (pstPts->eClkSrc == PTS_CLK_GSTC1)
				ui32DiscardDuration = ui32WaitingDuration = (5 * 90000);
		} else {
			UINT32 u32Speed;

			if (i32Speed > 0)
				u32Speed = i32Speed;
			else
				u32Speed = -i32Speed;

			if (i32PTS_Offset > 0)
				u64Temp = (UINT64)i32PTS_Offset;
			else
				u64Temp = (UINT64)(-i32PTS_Offset);

			u64Temp = u64Temp * 1000;
			do_div(u64Temp, u32Speed);
			if ((i32Speed > 0 && i32PTS_Offset > 0) ||
				(i32Speed < 0 && i32PTS_Offset < 0))
				i32PTS_Offset = (SINT32)u64Temp;
			else
				i32PTS_Offset = -((SINT32)u64Temp);

			u32CompenPts = PTS_CHECK_PTS_WRAPAROUND(
					ui32BaseTime + i32PTS_Offset + ui32DisplayOffset_90kTick +
					pstPts->phase_shift);
			//high speed play
			if (u32Speed > 1000) {
				ui32DiscardDuration = SYNC_DCARD_THOLD / 100 * u32Speed / 10;
				ui32SmthDiscardDuration = ui32FrameDuration *
										  SYNC_SMTH_DCARD_THOLD * u32Speed /
										  1000;
				ui32MatchedDuration = ui32FrameDuration * u32Speed / 1000 / 2;
				ui32SmthWaitingDuration = ui32FrameDuration *
										  SYNC_SMTH_WAIT_THOLD * u32Speed /
										  1000;
				ui32WaitingDuration = SYNC_WAIT_THOLD / 100 * u32Speed / 10;
				// In case of ATSC 3.0, we set freerun boundary to 5sec.
				if (pstPts->eClkSrc == PTS_CLK_GSTC1)
					ui32DiscardDuration = ui32WaitingDuration =
							(5 * 90000) / 100 * u32Speed / 10;
			} else //low speed play
			{
				ui32DiscardDuration = SYNC_DCARD_THOLD;
				ui32SmthDiscardDuration =
						ui32FrameDuration * SYNC_SMTH_DCARD_THOLD;
				ui32MatchedDuration = ui32FrameDuration;
				ui32SmthWaitingDuration =
						ui32FrameDuration * SYNC_SMTH_WAIT_THOLD;
				ui32WaitingDuration = SYNC_WAIT_THOLD;
				// In case of ATSC 3.0, we set freerun boundary to 5sec.
				if (pstPts->eClkSrc == PTS_CLK_GSTC1)
					ui32DiscardDuration = ui32WaitingDuration = (5 * 90000);
			}

			log_trace("[PTS%d] STC Match - Speed %d, BaseTime %d"
					  ", PTS:%10u(%10u), STC:%10u "
					  "Intv:%u pbase %u poff %d str %u\n",
					  ui8SyncCh, i32Speed, ui32BaseTime, u32CompenPts, ui32PTS,
					  ui32STC, ui32FrameDuration, ui32BasePTS, i32PTS_Offset,
					  ui32StreamTime);
		}
	} else // Live
	{
		u32CompenPts = PTS_CHECK_PTS_WRAPAROUND(ui32StreamTime +
												ui32DisplayOffset_90kTick +
												pstPts->phase_shift);
		ui32DiscardDuration = ui32FreerunTholdValue[ui8SyncCh];
		ui32SmthDiscardDuration = ui32FrameDuration * SYNC_SMTH_DCARD_THOLD;
		ui32MatchedDuration = ui32FrameDuration / 2;
		ui32SmthWaitingDuration = ui32FrameDuration * SYNC_SMTH_WAIT_THOLD;
		ui32WaitingDuration = ui32FreerunTholdValue[ui8SyncCh];
	}

	// For the first frame
	if ((pstPts->u32nFrame == 1 && pstPts->Config.bUseGstc) &&
		(pstPts->eClkSrc != PTS_CLK_GSTC1)) {
		ui32WaitingDuration *= 4;
	}
	u32DiscardBndary = (ui32STC - ui32DiscardDuration) & VDEC_PTS_MASK;
	u32SmthDcardBndr = (ui32STC - ui32SmthDiscardDuration) & VDEC_PTS_MASK;
	u32MatchBndary = (ui32STC - ui32MatchedDuration) & VDEC_PTS_MASK;
	u32MatchBndaryEnd = (ui32STC + ui32MatchedDuration) & VDEC_PTS_MASK;
	u32SmthWaitBndary = (ui32STC + ui32SmthWaitingDuration) & VDEC_PTS_MASK;
	u32WaitBndary = (ui32STC + ui32WaitingDuration) & VDEC_PTS_MASK;

	if (_PTS_WithinRange(u32MatchBndary, u32MatchBndaryEnd, u32CompenPts) ==
		TRUE)
		eStcPtsMatched = STC_PTS_MATCHED;
	else if (_PTS_WithinRange(u32DiscardBndary, u32SmthDcardBndr,
							  u32CompenPts) == TRUE)
		eStcPtsMatched = STC_PTS_DISCARD;
	else if (_PTS_WithinRange(u32SmthDcardBndr, u32MatchBndary, u32CompenPts) ==
			 TRUE)
		eStcPtsMatched = STC_PTS_SMOOTH_DISCARD;
	else if (_PTS_WithinRange(u32MatchBndaryEnd, u32SmthWaitBndary,
							  u32CompenPts) == TRUE)
		eStcPtsMatched = STC_PTS_SMOOTH_WAITING;
	else if (_PTS_WithinRange(u32SmthWaitBndary, u32WaitBndary, u32CompenPts) ==
			 TRUE)
		eStcPtsMatched = STC_PTS_WAITING;
	else {
		if (pstPts->eClkSrc != PTS_CLK_GSTC0) {
			if (pstPts->u32nFrame == 1) {
				if (pstPts->ui32FreerunInitTime == 0xFFFFFFFF)
					pstPts->ui32FreerunInitTime = ui32STC & VDEC_PTS_MASK;
				u32FrWaitBndary = pstPts->ui32FreerunInitTime;
				u32FrWaitBndaryEnd = PTS_CHECK_PTS_WRAPAROUND(
						u32FrWaitBndary + ui32DisplayOffset_90kTick);
				u32CurTime = ui32STC & VDEC_PTS_MASK;
				// When cur time is within freerun wait boundary (including when equal to boundary start),
				// STC_PTS_WAITING is set for freerun initial buffering
				if ((u32CurTime == u32FrWaitBndary) ||
					(_PTS_WithinRange(u32FrWaitBndary, u32FrWaitBndaryEnd,
									  u32CurTime) == TRUE))
					eStcPtsMatched = STC_PTS_WAITING;
				else
					eStcPtsMatched = STC_PTS_FREERUN;
			} else
				eStcPtsMatched = STC_PTS_FREERUN;
		} else
			eStcPtsMatched = STC_PTS_FREERUN;
	}
	if (bSmoothing == FALSE) {
		if (eStcPtsMatched == STC_PTS_SMOOTH_WAITING)
			eStcPtsMatched = STC_PTS_WAITING;
		else if (eStcPtsMatched == STC_PTS_SMOOTH_DISCARD)
			eStcPtsMatched = STC_PTS_DISCARD;
	}

	// for handling carry over
	// eg. STC:0x0FFFFFFF PTS:0x00003000
	// Diff:0x0FFFCFFF (x)	-0x3001 (o)
	if ((ui32STC ^ u32CompenPts) & (~(VDEC_PTS_MASK >> 2))) {
		if (ui32STC > u32CompenPts)
			pstPts->i32SyncDiff = PTS_GET_PTS_OFFSET(ui32STC, u32CompenPts);
		else
			pstPts->i32SyncDiff = PTS_GET_PTS_OFFSET(u32CompenPts, ui32STC);
	} else
		pstPts->i32SyncDiff = ui32STC - u32CompenPts;
	/* In First match check time, we print STC/PTS diff info */
	if (pstPts->u32nFrame == 1) {
		log_info("[PTS%d, %4d] First PTS/STC(%10u/%10u) Diff: %d Qlen %d\n",
				 ui8SyncCh, pstPts->u32nFrame, ui32PTS, ui32STC,
				 pstPts->i32SyncDiff, DISP_Q_NumActive(ui8SyncCh));
	}
	log_user1("[PTS%d, %4d] %s SMTH%d PTS:%10u(%10u), STC:%10u dif:%5d "
			  "Qlen %2d, Dur:%d\n",
			  ui8SyncCh, pstPts->u32nFrame, azMatchType[eStcPtsMatched],
			  bSmoothing, ui32PTS, u32CompenPts, ui32STC, pstPts->i32SyncDiff,
			  DISP_Q_NumActive(ui8SyncCh), ui32FrameDuration);

	//In case of abnormal match status, we can turn on log message as debug level
	//Exemption Case : 1. Match case, 2. Initial waiting case
	if ((eStcPtsMatched != STC_PTS_MATCHED &&
		 eStcPtsMatched != STC_PTS_WAITING) ||
		(eStcPtsMatched == STC_PTS_WAITING && bSmoothing == TRUE)) {
		if (!log_enabled(log_level_user1)) {
			log_trace("[PTS%d, %4d] %s SMTH%d PTS:%10u(%10u), STC:%10u dif:%5d "
					  "Qlen %2d, Dur:%d\n",
					  ui8SyncCh, pstPts->u32nFrame, azMatchType[eStcPtsMatched],
					  bSmoothing, ui32PTS, u32CompenPts, ui32STC,
					  pstPts->i32SyncDiff, DISP_Q_NumActive(ui8SyncCh),
					  ui32FrameDuration);
		}
	}

	pstPts->Debug.ui32LogTick_Match++;
	if (pstPts->Debug.ui32LogTick_Match == 0x100) {
		log_info("[PTS%d, %04d] %s speed %d "
				 "PTS:%10u(%10u) STC:%10u Diff:%5dms Qlen %2d\n",
				 ui8SyncCh, pstPts->u32nFrame, azMatchType[eStcPtsMatched],
				 i32Speed, ui32PTS, u32CompenPts, ui32STC,
				 ((SINT32)ui32STC - (SINT32)u32CompenPts) / 90,
				 DISP_Q_NumActive(ui8SyncCh));

		pstPts->Debug.ui32LogTick_Match = 0;
	}

	return eStcPtsMatched;
}

/**
********************************************************************************
* @brief
*
* @remarks
*  DETAIL INFORMATION
* @par requirements:
*
* @param
*
* @return
*
********************************************************************************
*/
static PTS_MATCH_E _PTS_DecideFrameMatch(PTS_T *pstPts,
										 PTS_CONTINUITY_E ePtsCont,
										 UINT32 ui32STC, UINT32 ui32PTS_Prev,
										 UINT32 ui32PTS, UINT32 u32DispOffsetMs,
										 BOOLEAN bSmoothing)
{
	PTS_MATCH_E eStcPtsMatched = STC_PTS_NONE;
	static PTS_MATCH_E ePreStcMatch[PTS_NUM_OF_CH];
	UINT8 ui8SyncCh = pstPts->ui8SyncCh;

	switch (ePtsCont) {
	case PTS_CONTINUITY_SAME:
	case PTS_CONTINUITY_NORMAL:
		eStcPtsMatched = _PTS_CheckStcPtsMatch(pstPts, ui32STC, ui32PTS,
											   u32DispOffsetMs, bSmoothing);
		break;
	case PTS_CONTINUITY_JITTER:
		pstPts->u32PtsContnCnt = 0;
		break;
	default:
		log_error("[PTS%d][Err:0x%X] PTS eMatch %d, %s\n", ui8SyncCh, ui32STC,
				  eStcPtsMatched, __FUNCTION__);
	}

	if (ePtsCont == PTS_CONTINUITY_NORMAL)
		pstPts->u32PtsContnCnt++;
	else
		pstPts->u32PtsContnCnt = 0;

	// freerun for jitter continuity mode
	if (pstPts->ePtsCont == PTS_CONTINUITY_JITTER) {
		// turn to normal continuity mode from jitter continuity mode
		// after several freerun
		if (pstPts->u32PtsContnCnt >= PTS_CONTINUITY_COUNT) {
			log_info("[PTS%d] Restore Normal State from Jitter PTS, "
					 "STC:%10u, DispQ len: %d\n",
					 ui8SyncCh, ui32STC, DISP_Q_NumActive(ui8SyncCh));
			pstPts->ePtsCont = PTS_CONTINUITY_NORMAL;
		} else {
			log_trace("[PTS%d] Jitter freerun, cnt%d\n", ui8SyncCh,
					  pstPts->u32PtsContnCnt);
			pstPts->ePtsCont = PTS_CONTINUITY_JITTER;
			eStcPtsMatched = STC_PTS_FREERUN;
		}

		// keep frames from displaying by freerun
		// in video pause status
		if (VRATE_GetSpeed(ui8SyncCh) == 0) {
			if ((pstPts->Debug.ui32LogTick_Pause % 10) == 0)
				log_info("[PTS%d][STC:%d] STC Speed 0, PTS:%u Qlen %d\n",
						 ui8SyncCh, ui32STC, ui32PTS,
						 DISP_Q_NumActive(ui8SyncCh));
			pstPts->Debug.ui32LogTick_Pause++;

			eStcPtsMatched = STC_PTS_WAITING;
		}
	} else {
		pstPts->ePtsCont = ePtsCont;
	}

	// log for transition of frame stc match mode
	if (eStcPtsMatched != ePreStcMatch[ui8SyncCh]) {
		log_info("[PTS%d][DBG] ContiState %s, Stc Match %s -> %s Qlen %d\n",
				 ui8SyncCh, conti_string[(UINT32)ePtsCont],
				 azMatchType[ePreStcMatch[ui8SyncCh]],
				 azMatchType[eStcPtsMatched], DISP_Q_NumActive(ui8SyncCh));
	}
	ePreStcMatch[ui8SyncCh] = eStcPtsMatched;

	return eStcPtsMatched;
}

void PTS_IncrFrmCnt(PTS_T *pstPts)
{
	if (pstPts == NULL) {
		log_error("[PTS] pstPts is NULL\n");
		return;
	}

	if (pstPts->u32nFrame < 0xFFFFFFFF)
		pstPts->u32nFrame++;

	return;
}
/**
********************************************************************************
* @brief
*
* @remarks
*  DETAIL INFORMATION
* @par requirements:
*
* @param
*
* @return
*
********************************************************************************
*/
UINT32 PTS_CheckFrame(PTS_T *pstPts, S_DISPQ_BUF_T *pstDqFrame)
{
	UINT32 u32Ret = 0;
	UINT32 ui32PTS_Curr;
	UINT8 ui8SyncCh;

	if (pstPts == NULL || pstDqFrame == NULL) {
		log_error("[PTS] pstPts or pstDqFrame is NULL\n");
		return u32Ret;
	}
	ui8SyncCh = pstPts->ui8SyncCh;
	// switch pts to enqueued gstc for calculation of elapsed time in queue
	if (pstPts->Config.eMatchMode == PTS_MATCH_FREERUN_IGNORE_SYNC)
		pstDqFrame->ui32PTS = pstDqFrame->enq_gstc;

	// PTS check
	if (pstDqFrame->ui32PTS == VDEC_UNKNOWN_PTS)
		ui32PTS_Curr = pstPts->ui32PTS_Prev;
	else {
		pstDqFrame->ui32PTS &= VDEC_PTS_MASK;
		ui32PTS_Curr = pstDqFrame->ui32PTS;
	}
	VRATE_UpdateByPTS(ui8SyncCh, ui32PTS_Curr,
					  (UINT32 *)&pstPts->Rate.ui32PtsRateRes,
					  (UINT32 *)&pstPts->Rate.ui32PtsRateDiv);

	pstPts->ui32PTS_Prev = ui32PTS_Curr;
	pstPts->Rate.bInterlaced =
			pstDqFrame->ui32DisplayInfo == DISPQ_SCAN_PROG ? FALSE : TRUE;

	return u32Ret;
}

/**
********************************************************************************
* @brief
*
* @remarks
*  DETAIL INFORMATION
* @par requirements:
*
* @param
*
* @return
*
********************************************************************************
*/
UINT32 PTS_GetDisplayOffsetMs(PTS_T *pstPts)
{
	UINT32 ui32OffsetMs;

	ui32OffsetMs = pstPts->Config.u32DispOffsetMs;

	// Live for Channel Change  // Not 3D Channel
	if (pstPts->Config.bUseGstc == FALSE) {
		// First & Second Frame
		if (pstPts->u32nFrame <= gu32nFastChChFrame &&
			pstPts->Config.u32DispOffsetMs >= 100) {
			ui32OffsetMs -= 100;

			log_info("[PTS%d] DispOffset: %d --> %d for Fast Channel Change\n",
					 pstPts->ui8SyncCh, pstPts->Config.u32DispOffsetMs,
					 ui32OffsetMs);
		}
	}

	return ui32OffsetMs;
}

void PTS_SetDiscardLv(UINT8 u8Lv)
{
	gu8DiscardLv = u8Lv;
}

void PTS_NotiCurQlen(PTS_T *pstPts, SINT32 i32QLen)
{
	pstPts->u32QLen = (UINT32)i32QLen;

	if (pstPts->Config.eMatchMode != PTS_MATCH_ADAPTIVE_FREERUN)
		return;
}

PTS_MATCH_E _sync_buf_control(PTS_T *pstPts)
{
	PTS_MATCH_E eMatch = STC_PTS_FREERUN;
	UINT32 qlen, adp_qlen;

	qlen = pstPts->u32QLen;
	adp_qlen = pstPts->u32AdpMaxQLen;

	if (qlen < adp_qlen)
		pstPts->short_qlen_cnt++;
	else
		pstPts->short_qlen_cnt = 0;

	if (qlen > adp_qlen)
		pstPts->long_qlen_cnt++;
	else
		pstPts->long_qlen_cnt = 0;

	if (qlen == adp_qlen) {
		pstPts->short_qlen_thold = 300;
	} else if (qlen < adp_qlen) {
		if (pstPts->short_qlen_cnt > pstPts->short_qlen_thold) {
			eMatch = STC_PTS_WAITING;
			pstPts->short_qlen_cnt = 0;
		}
	} else if (!(pstPts->long_qlen_cnt & 3)) {
		if (qlen == adp_qlen + 1) {
			if (pstPts->long_qlen_cnt > 300) {
				eMatch = STC_PTS_DISCARD;
				pstPts->long_qlen_cnt = 0;
			}
		} else
			eMatch = STC_PTS_DISCARD;
	}

	log_user1("pts%d: adp sync -> %s, qlen%d adp_lv%d cnt S%d L%d\n",
			  pstPts->ui8SyncCh, azMatchType[eMatch], pstPts->u32QLen,
			  pstPts->u32AdpMaxQLen, pstPts->short_qlen_cnt,
			  pstPts->long_qlen_cnt);

	return eMatch;
}

#define MSEC_TO_QLEN(msec, dur_90k) (msec * 90 / dur_90k)
static PTS_MATCH_E _sync_r2r_buf_control(PTS_T *pstPts)
{
	PTS_MATCH_E eMatch = STC_PTS_FREERUN;
	UINT32 qlen, duration_90k, red_qlen, blue_qlen, green_qlen;

	/* convert buf line (msec) to qlen (num of buffers) */
	duration_90k = VRATE_GetDuration(pstPts->ui8SyncCh);
	if (duration_90k == 0) {
		log_warning("[PTS%d] No frame rate\n", pstPts->ui8SyncCh);
		return eMatch;
	}

	/* sec * 90k / duration_90k = num of buffers */
	red_qlen = MSEC_TO_QLEN(pstPts->r2r.red_line, duration_90k);
	blue_qlen = MSEC_TO_QLEN(pstPts->r2r.blue_line, duration_90k);
	green_qlen = MSEC_TO_QLEN(pstPts->r2r.green_line, duration_90k);

	/* get current q level */
	qlen = DISP_Q_NumActive(pstPts->ui8SyncCh);

	/* if disp q goes zero(underrun), set wait until red line flag */
	if (qlen == 0)
		pstPts->r2r.wait_until_red = true;

	if (pstPts->r2r.wait_until_red) {
		if (qlen < red_qlen)
			eMatch = STC_PTS_WAITING;
		else
			pstPts->r2r.wait_until_red = false;
	} else if (qlen > blue_qlen && qlen <= green_qlen) {
		pstPts->r2r.blue_toggler = !pstPts->r2r.blue_toggler;
		if (pstPts->r2r.blue_toggler)
			eMatch = STC_PTS_DISCARD;
	} else if (qlen > green_qlen) {
		eMatch = STC_PTS_DISCARD;
	}

	log_user1("[PTS%d, %4d] %s qlen%d red%d(wait%d) blue%d green%d\n",
			  pstPts->ui8SyncCh, pstPts->u32nFrame, azMatchType[eMatch], qlen,
			  red_qlen, pstPts->r2r.wait_until_red, blue_qlen, green_qlen);

	return eMatch;
}

PTS_MATCH_E _pts_direct_video(PTS_T *pstPts)
{
	PTS_MATCH_E eMatch;

	if (!pstPts->frame_drop_on && (pstPts->u32QLen >= pstPts->drop_threshold))
		pstPts->frame_drop_on = TRUE;
	if (pstPts->u32QLen <= 1)
		pstPts->frame_drop_on = FALSE;

	if (pstPts->frame_drop_on && (pstPts->drop_count < CONSECUTIVE_DROP_NUM)) {
		eMatch = STC_PTS_DISCARD;
		pstPts->drop_count++;
	} else {
		eMatch = STC_PTS_FREERUN;
		pstPts->drop_count = 0;
	}

	log_user1(
			"pts%d: direct video -> %s, frame_drop:%s qlen%d drop_thd%d drop_cnt %d\n",
			pstPts->ui8SyncCh, azMatchType[eMatch],
			(pstPts->frame_drop_on == TRUE) ? "on" : "off", pstPts->u32QLen,
			pstPts->drop_threshold, pstPts->drop_count);

	return eMatch;
}

void PTS_SetSkipMode(UINT8 u8SyncCh, BOOLEAN bSkipMode)
{
	PTS_T *pstPts;

	if (u8SyncCh >= PTS_NUM_OF_CH) {
		return;
	}

	pstPts = PTS_GetHandler(u8SyncCh);
	if (pstPts == NULL) {
		log_error("[PTS%d] fail to get handler!!\n", u8SyncCh);
		return;
	}

	pstPts->bSkip = bSkipMode;
}

PTS_MATCH_E PTS_MatchCheck(PTS_T *pstPts, UINT32 ui32PTS, UINT32 ui32STC,
						   UINT32 ui32PTS_Prev)
{
	PTS_MATCH_E eMatch = STC_PTS_NONE;
	PTS_CONTINUITY_E ePtsCont = PTS_CONTINUITY_NONE;
	UINT32 u32DispOffsetMs = 0;
	SINT32 i32Speed;
	BOOLEAN bSmoothing = TRUE;
	UINT8 ui8SyncCh;
	UINT32 ui32Duration;
	RATE_SRC_E eRateSrc;

	if (pstPts == NULL) {
		log_error("[PTS] null pointer\n");
		return FALSE;
	}

	ui8SyncCh = pstPts->ui8SyncCh;
	i32Speed = VRATE_GetSpeed(ui8SyncCh);
	eRateSrc = VRATE_GetRateSource(ui8SyncCh);
	// compare main frame rate with PTS rate.
	// if they are different we don't use smooth mode because frames will be
	// not distributed evenly on time domain
	if (VRATE_IsModifiedRate(ui8SyncCh) == TRUE || pstPts->bSmoothEn == FALSE ||
		eRateSrc == RATE_SRC_CONF_DBL || eRateSrc == RATE_SRC_CODEC_DBL ||
		// In case of GAV, turn off smooth
		((pstPts->ConnectInfo.bIsConnection == TRUE) &&
		 (pstPts->ConnectInfo.ui8VdoChNum == 3))) {
		bSmoothing = FALSE;
	}

	switch (pstPts->Config.eMatchMode) {
	case PTS_MATCH_ENABLE:
		if (ui32PTS == VDEC_UNKNOWN_PTS) {
			eMatch = STC_PTS_FREERUN;
		} else {
			// Check PTS discontinuity
			ePtsCont = _PTS_CheckPtsDiscont(pstPts, ui32PTS_Prev, ui32PTS,
											ui32STC);

			u32DispOffsetMs = PTS_GetDisplayOffsetMs(pstPts);

			// use smooth mode only for 1x speed, because frame must be
			// discarded exact rate in the case over 1x speed.
			if (i32Speed != 1000)
				bSmoothing = FALSE;

			ui32Duration = VRATE_GetOrgDuration(ui8SyncCh);
			if ((ui32Duration < VDEC_FRAME_MAX_DURATION) &&
				(ui32Duration > 0)) {
				bSmoothing = FALSE;
				log_user3("[PTS%d] Over Max Frame rate case, Dur %d SMTH %s\n",
						  pstPts->ui8SyncCh, ui32Duration,
						  (bSmoothing == 0) ? "off" : "on");
			}
			/* if bskip mode is enable, smooth mode is off */
			if (pstPts->bSkip) {
				bSmoothing = FALSE;
			}
			/* In case of HFR, smooth mode is off */
			if (pstPts->pts_disp_mode & PTS_MODE_HFR) {
				bSmoothing = FALSE;
			}
			// decide how to handle one frame
			eMatch = _PTS_DecideFrameMatch(pstPts, ePtsCont, ui32STC,
										   ui32PTS_Prev, ui32PTS,
										   u32DispOffsetMs, bSmoothing);
		}
		break;
	case PTS_MATCH_FREERUN_IGNORE_SYNC:
		// for camera.
		// compute sync diff, this will be used for
		// vsync interval control for buffering level
		pstPts->i32SyncDiff = TOP_HAL_GetGSTCC() - ui32PTS;
		// TODO: handling bit underflow
		//pstPts->i32SyncDiff |= PTS_BIT_MASK;

		// check buffering level.
		// if buffering level is too high we will give up buffering level
		// control by vsync control and we will discard frames to make the
		// buffering level stay low
		if (pstPts->u32QLen <= pstPts->u8DiscardLv)
			eMatch = STC_PTS_FREERUN;
		else
			eMatch = STC_PTS_DISCARD;

		//eMatch = STC_PTS_DISCARD;
		log_user1("pts%d, freerun ignore sync, mch %d len %d\n", ui8SyncCh,
				  eMatch, pstPts->u32QLen);
		break;
	case PTS_MATCH_ADAPTIVE_FREERUN:
		// for widi, miracast, cloud game.
		// buffer underrun make max buffering level be enlarge so that
		// buffering underrun doesn't occur again.
		// but if there are enough buffering we will shrink max buffering
		// level so that display delay become low
		eMatch = _sync_buf_control(pstPts);
		break;
	case PTS_MATCH_R2R_FREERUN:
		eMatch = _sync_r2r_buf_control(pstPts);
		break;
	case PTS_MATCH_FREERUN_BASED_SYNC:
		eMatch = STC_PTS_FREERUN;
		break;
	case PTS_MATCH_DIRECT_VIDEO:
		eMatch = _pts_direct_video(pstPts);
		break;
	default:
		log_error("[PTS%d][Err] Match Mode:%d, %s\n", ui8SyncCh,
				  pstPts->Config.eMatchMode, __FUNCTION__);
	}

	if (eMatch == STC_PTS_MATCHED) {
		// do not turn on smooth mode until
		// finish the fast channel change
		if (pstPts->u32nFrame > gu32nFastChChFrame) {
			pstPts->bSmoothEn = TRUE;
			pstPts->u32SmWaitCnt = 0;
			pstPts->u32SmDiscardCnt = 0;
		}
	} else if (eMatch == STC_PTS_SMOOTH_DISCARD) {
		// for smooth discard
		// we will give the frame some chance that not to be discarded.
		// but if there are consecutive smooth discard
		// the frame will be discarded
		pstPts->u32SmDiscardCnt++;
		eMatch = STC_PTS_DISCARD;

		if (pstPts->u32SmDiscardCnt < 4)
			eMatch = STC_PTS_MATCHED;
		else if (pstPts->u32SmDiscardCnt < 20) {
			if (pstPts->u32SmDiscardCnt & 3)
				eMatch = STC_PTS_MATCHED;
		} else if (pstPts->u32SmDiscardCnt < 40) {
			if (pstPts->u32SmDiscardCnt & 1)
				eMatch = STC_PTS_MATCHED;
		} else if (pstPts->u32SmDiscardCnt < 80) {
			if (!(pstPts->u32SmDiscardCnt & 3))
				eMatch = STC_PTS_MATCHED;
		}
	} else if (eMatch == STC_PTS_SMOOTH_WAITING) {
		// similar with smooth discard,
		// consecutive smooth waiting make the frame wait and
		// not be displayed until being matched
		pstPts->u32SmWaitCnt++;
		eMatch = STC_PTS_WAITING;

		if (pstPts->u32SmWaitCnt < 4)
			eMatch = STC_PTS_MATCHED;
		else if (pstPts->u32SmWaitCnt < 20) {
			if (pstPts->u32SmWaitCnt & 3) //In case of 4-multiple, waiting
				eMatch = STC_PTS_MATCHED;
		} else if (pstPts->u32SmWaitCnt < 40) {
			if (pstPts->u32SmWaitCnt & 1) //In case of even number, waiting
				eMatch = STC_PTS_MATCHED;
		} else if (pstPts->u32SmWaitCnt < 80) {
			if (!(pstPts->u32SmWaitCnt & 3)) //In case of no 4-multiple, waiting
				eMatch = STC_PTS_MATCHED;
		}
	}

	pstPts->u32ContnFrmCnt++;
	pstPts->Debug.ui32LogTick_GetNewNo = 0;

	return eMatch;
}

void _sync_print_channel(struct seq_file *m, PTS_T *pstPts)
{
	seq_printf(m, "===  SYNC #%d [0x%p]  ===\n", pstPts->ui8SyncCh, pstPts);

#define VDS_DPRINT(v, f) seq_printf(m, #v " = " f "\n", pstPts->v)

	VDS_DPRINT(ui8SyncCh, "%u");
	VDS_DPRINT(u32nFrame, "%u");
	VDS_DPRINT(bSmoothEn, "%u");
	VDS_DPRINT(u32SmWaitCnt, "%u");
	VDS_DPRINT(u32SmDiscardCnt, "%u");
	VDS_DPRINT(ui32PTS_Prev, "%u");
	VDS_DPRINT(ePtsCont, "%u");
	VDS_DPRINT(u32PtsContnCnt, "%u");
	VDS_DPRINT(u32ContnFrmCnt, "%u");
	VDS_DPRINT(i32SyncDiff, "%d");
	VDS_DPRINT(u32AdpMaxQLen, "%u");
	VDS_DPRINT(u32QLen, "%u");
#undef VDS_DPRINT

#define VDS_DPRINT(v, f) seq_printf(m, #v " = " f "\n", pstPts->Config.v)
#define VDS_DPRINT2(f, v) seq_printf(m, f "\n", v)

	VDS_DPRINT(bUseGstc, "%u");
	VDS_DPRINT2("eMatchMode = %s", azMatchMode[pstPts->Config.eMatchMode]);
	VDS_DPRINT(u32DispOffsetMs, "%u");
#undef VDS_DPRINT

#define VDS_DPRINT(v, f) seq_printf(m, #v " = " f "\n", pstPts->Rate.v)
	VDS_DPRINT(ui32PtsRateRes, "%u");
	VDS_DPRINT(ui32PtsRateDiv, "%u");
	VDS_DPRINT(ui32BaseTime, "%u");
	VDS_DPRINT(ui32BasePTS, "%u");
	VDS_DPRINT(bInterlaced, "%u");
#undef VDS_DPRINT

	seq_printf(m, "\n");
}

void SYNC_PrintDebug(struct seq_file *m)
{
	PTS_T *pstPts;
	UINT32 i;

	for (i = 0; i < PTS_NUM_OF_CH; i++) {
		pstPts = PTS_GetHandler(i);
		if (pstPts) {
			if (pstPts->u32nFrame != 0)
				_sync_print_channel(m, pstPts);
		}
	}
}
