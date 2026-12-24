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
 * date       2011.02.21
 * note       Additional information.
 *
 * @addtogroup lg115x_vdec
 * @{
 */

/*-----------------------------------------------------------------------------
 *   Control Constants
 *---------------------------------------------------------------------------*/
#define LOG_NAME vdec_rate

/*-----------------------------------------------------------------------------
 *   File Inclusions
 *---------------------------------------------------------------------------*/
#include <linux/kernel.h>
#include <linux/seq_file.h>
#include <linux/slab.h> /* kzalloc(), kfree() */
#include "asm/div64.h"
#include "vdec_rate.h"
#include "vsync_drv.h"
#include "pts_drv.h"
#include "hal/vdec_base.h"
#include "log.h"

/*-----------------------------------------------------------------------------
 *   Constant Definitions
 *---------------------------------------------------------------------------*/
#define VRATE_N_HISTORY_BUF 0x100
#define VDEC_RATE_MAX_DIFF_HISTORY_NUM (0xFFFFFFFF / VRATE_N_HISTORY_BUF)
/*-----------------------------------------------------------------------------
 *   Macro Definitions
 *---------------------------------------------------------------------------*/
#define VDEC_DIFF(_a, _b) (((_a) >= (_b)) ? (_a) - (_b) : (_b) - (_a))
#define INTERVAL_10HZ_90KSCALED 9000
#define INTERVAL_5HZ_90KSCALED 18000
/*-----------------------------------------------------------------------------
 *   Type Definitions
 *---------------------------------------------------------------------------*/

typedef struct {
	UINT32 ui32_Prev;
	UINT32 u32DiffHistory[VRATE_N_HISTORY_BUF];
	BOOLEAN bChanged;
	UINT32 u32BufIdx;
	UINT32 u32DiffSum;
	UINT32 u32HistoryCnt;
	UINT32 u32Cnt;
	UINT32 stc_diff;
	BOOLEAN stable;
	SINT32 stable_cnt;
	UINT32 ui32FrameRateRes;
	UINT32 ui32FrameRateDiv;
	UINT32 u32Duration;
	// For decided frame rate during 150 frames.
	UINT32 ui32DecidedFrameRateRes;
	UINT32 ui32DecidedFrameRateDiv;
	UINT32 u32DecidedDuration;
} VRATE_AVERAGE_T;

typedef struct {
	UINT32 u32Id;
	SINT32 i32Speed; // 1x: 1000, 2x: 2000, ...
	BOOLEAN bInterlaced;
	UINT32 ui32FrameRateLimit;
	BOOLEAN bUpdateNeed;
	BOOLEAN fract_speed;
	BOOLEAN bUseGSTC;
	UINT32 ui32DpbMapMode;
	UINT32 ui32DisplayPeriod;
	BOOLEAN bSkip;
	struct {
		BOOLEAN bChanged;
		UINT32 u32RateResOrg;
		UINT32 u32RateDivOrg;
		UINT32 u32Duration90kOrg;
		UINT32 u32RateRes;
		UINT32 u32RateDiv;
		UINT32 u32Duration90k;
		UINT32 ui32FrameRateMultiple;
		UINT32 ui32Remainder;
	} Config;
	struct {
		BOOLEAN bChanged;
		BOOLEAN bChangeCodecFr;
		UINT32 u32RateResOrg;
		UINT32 u32RateDivOrg;
		UINT32 u32Duration90kOrg;
		UINT32 u32RateRes;
		UINT32 u32RateDiv;
		UINT32 u32Duration90k;
		UINT32 ui32FrameRateMultiple;
		UINT32 ui32Remainder;
	} Codec;
	struct {
		BOOLEAN bUse;
		UINT32 u32RateRes;
		UINT32 u32RateDiv;
		UINT32 u32Duration90k;
	} Debug;
	VRATE_AVERAGE_T PTS;
	struct {
		RATE_SRC_E eRateSrc;
		UINT32 u32RateRes;
		UINT32 u32RateDiv;
		// frame duration @ 90KHz clock tick.
		//  valid only after sequence header found.
		UINT32 u32Duration90k;
	} Status;
} RATE_T;

/*------------------------------------------------------------------------------
 *   External Function Prototype Declarations
 *----------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
 *   External Variables
 *---------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
 *   global Functions
 *---------------------------------------------------------------------------*/
static RATE_T *VRATE_GetHandler(UINT8 ui8SyncCh);
void VRATE_Reset(RATE_T *pstRate);
static BOOLEAN _VRATE_Update(UINT8 ui8SyncCh);
/*------------------------------------------------------------------------------
 *   global Variables
 *---------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
 *   Static Function Prototypes Declarations
 *---------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
 *   Static Variables
 *---------------------------------------------------------------------------*/
static RATE_T *gpstVdecRate[VRATE_NUM_OF_CH];
static char rate_src_str[RATE_SRC_MAX][10] = {
	[RATE_SRC_NONE] = "NONE",   [RATE_SRC_PTS] = "PTS",
	[RATE_SRC_CONF] = "CONF",   [RATE_SRC_CONF_DBL] = "CONF_DBL",
	[RATE_SRC_CODEC] = "CODEC", [RATE_SRC_CODEC_DBL] = "CODEC_DBL",
	[RATE_SRC_DEBUG] = "DEBUG", [RATE_SRC_DOUBLE] = "DOUBLE_FR"
};
static BOOLEAN bIsFullDisp[VRATE_NUM_OF_CH];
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
void VRATE_Init(void)
{
	UINT8 cnt;

	for (cnt = 0; cnt < VRATE_NUM_OF_CH; cnt++) {
		bIsFullDisp[cnt] = FALSE;
	}

	log_noti("[RATE][DBG] vrate init\n");
}

static RATE_T *VRATE_GetHandler(UINT8 ui8SyncCh)
{
	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_error("[PTS] wrong ch num %d\n", ui8SyncCh);
		return NULL;
	}

	return gpstVdecRate[ui8SyncCh];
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
static void _VRATE_ResetMovingAverage(VRATE_AVERAGE_T *pMovingAverage)
{
	pMovingAverage->ui32_Prev = 0;
	pMovingAverage->u32BufIdx = 0;
	pMovingAverage->u32DiffSum = 0;
	pMovingAverage->u32HistoryCnt = 0xFFFFFFFF;
	pMovingAverage->u32Cnt = 0;
	pMovingAverage->stc_diff = 0xFFFFFFFF;
	pMovingAverage->stable = FALSE;
	pMovingAverage->stable_cnt = 0;
	pMovingAverage->ui32FrameRateRes = 0;
	pMovingAverage->ui32FrameRateDiv = 0xFFFFFFFF;
	pMovingAverage->u32Duration = 0xFFFFFFFF;
	pMovingAverage->ui32DecidedFrameRateRes = 0;
	pMovingAverage->ui32DecidedFrameRateDiv = 0xFFFFFFFF;
	pMovingAverage->u32DecidedDuration = 0xFFFFFFFF;
	pMovingAverage->bChanged = FALSE;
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

void VRATE_SetDisplayPeriod(UINT8 ui8SyncCh, UINT32 ui32DisplayPeriod)
{
	RATE_T *pstRate;

	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_error("[RATE%d] Channel Number %s\n", ui8SyncCh, __FUNCTION__);
		return;
	}
	pstRate = VRATE_GetHandler(ui8SyncCh);
	if (pstRate == NULL) {
		log_error("[RATE%d] NULL VRATE Struct\n", ui8SyncCh);
		return;
	}
	pstRate->ui32DisplayPeriod = ui32DisplayPeriod;

	return;
}

void VRATE_SetUseGSTC(UINT8 ui8SyncCh, BOOLEAN bUseGstc)
{
	RATE_T *pstRate;

	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_error("[RATE%d] Channel Number %s\n", ui8SyncCh, __FUNCTION__);
		return;
	}

	pstRate = VRATE_GetHandler(ui8SyncCh);
	if (pstRate == NULL) {
		log_error("[RATE%d] NULL VRATE Struct\n", ui8SyncCh);
		return;
	}
	pstRate->bUseGSTC = bUseGstc;

	return;
}

void VRATE_Open(UINT8 ui8SyncCh)
{
	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_error("[RATE%d] Channel Number\n", ui8SyncCh);
		return;
	}
	/* Null Check */
	if (gpstVdecRate[ui8SyncCh] == NULL) {
		gpstVdecRate[ui8SyncCh] = kzalloc(sizeof(RATE_T), GFP_KERNEL);
		if (gpstVdecRate[ui8SyncCh] == NULL) {
			log_error("[RATE%d] Fail to alloc RATE struct\n", ui8SyncCh);
			return;
		}
		gpstVdecRate[ui8SyncCh]->u32Id = ui8SyncCh;
		VRATE_Reset(gpstVdecRate[ui8SyncCh]);
		log_noti("[RATE%d][DBG] VRATE reset\n", ui8SyncCh);
	} else {
		log_error("[RATE%d] Already alloc RATE struct\n", ui8SyncCh);
		return;
	}
}

void VRATE_Close(UINT8 ui8SyncCh)
{
	RATE_T *pstRate;

	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_error("[RATE%d] Channel Number\n", ui8SyncCh);
		return;
	}
	pstRate = VRATE_GetHandler(ui8SyncCh);
	if (pstRate == NULL) {
		log_error("[RATE%d] Already NULL VRATE Struct\n", ui8SyncCh);
		return;
	}
	bIsFullDisp[ui8SyncCh] = FALSE;
	kfree(pstRate);
	gpstVdecRate[ui8SyncCh] = NULL;
}

/* call in VRATE_open */
void VRATE_Reset(RATE_T *pstRate)
{
	if (pstRate == NULL) {
		log_error("[RATE] NULL RATE struct\n");
		return;
	}
	pstRate->i32Speed = 1000;
	pstRate->bInterlaced = TRUE;
	pstRate->ui32FrameRateLimit = VDEC_FRAMERATE_MAX;
	pstRate->bUpdateNeed = FALSE;
	pstRate->fract_speed = FALSE;
	pstRate->ui32DpbMapMode = 0;
	// CONFIG
	pstRate->Config.bChanged = FALSE;
	pstRate->Config.u32RateResOrg = 0x0;
	pstRate->Config.u32RateDivOrg = 0xFFFFFFFF;
	pstRate->Config.u32Duration90kOrg = 0;
	pstRate->Config.u32RateRes = 0x0;
	pstRate->Config.u32RateDiv = 0xFFFFFFFF;
	pstRate->Config.u32Duration90k = 0;
	pstRate->Config.ui32FrameRateMultiple = 1;
	pstRate->Config.ui32Remainder = 0;
	// CODEC
	pstRate->Codec.bChanged = FALSE;
	pstRate->Codec.bChangeCodecFr = FALSE;
	pstRate->Codec.u32RateResOrg = 0x0;
	pstRate->Codec.u32RateDivOrg = 0xFFFFFFFF;
	pstRate->Codec.u32Duration90kOrg = 0;
	pstRate->Codec.u32RateRes = 0x0;
	pstRate->Codec.u32RateDiv = 0xFFFFFFFF;
	pstRate->Codec.u32Duration90k = 0;
	pstRate->Codec.ui32FrameRateMultiple = 1;
	pstRate->Codec.ui32Remainder = 0;
	// STATUS
	pstRate->Status.eRateSrc = RATE_SRC_NONE;
	pstRate->Status.u32RateRes = VDEC_DEFAULT_FRAME_RATE_RES;
	pstRate->Status.u32RateDiv = VDEC_DEFAULT_FRAME_RATE_DIV;
	pstRate->Status.u32Duration90k = VSync_CalFrameDuration(
			VDEC_DEFAULT_FRAME_RATE_RES, VDEC_DEFAULT_FRAME_RATE_DIV);
	_VRATE_ResetMovingAverage(&pstRate->PTS);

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
void VRATE_Flush(UINT8 ui8SyncCh)
{
	RATE_T *pstRate;

	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_error("[RATE%d] Channel Number\n", ui8SyncCh);
		return;
	}
	pstRate = VRATE_GetHandler(ui8SyncCh);
	if (pstRate == NULL) {
		log_error("[RATE%d] NULL VRATE Struct\n", ui8SyncCh);
		return;
	}
	log_noti("[RATE%d][DBG] %s\n", ui8SyncCh, __FUNCTION__);
	_VRATE_ResetMovingAverage(&pstRate->PTS);
}

/* return previous speed */
SINT32 VRATE_SetSpeed(UINT8 ui8SyncCh, SINT32 i32Speed, BOOLEAN bFullDispTrick)
{
	SINT32 ret;
	RATE_T *pstRate;

	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_error("[RATE%d] Channel Number\n", ui8SyncCh);
		return INT_MAX;
	}
	pstRate = VRATE_GetHandler(ui8SyncCh);
	if (pstRate == NULL) {
		log_error("[RATE%d] NULL VRATE Struct\n", ui8SyncCh);
		return INT_MAX;
	}
	log_noti("[RATE%d][DBG] Speed: %d --> %d\n", ui8SyncCh, pstRate->i32Speed,
			 i32Speed);

	if (i32Speed == pstRate->i32Speed) {
		return i32Speed;
	}

	/* In case of full disp trick mode */
	if (bFullDispTrick) {
		/* x1.25, 1.5, 2 trick command,
		   except for case of x1.25, 1.5, 2 prev trick
		   ex) x1 --> x1.5 or x2 */
		if (i32Speed > 1000 && i32Speed <= 2000) {
			if (!(pstRate->i32Speed > 1000 && pstRate->i32Speed <= 2000)) {
				bIsFullDisp[ui8SyncCh] = TRUE;
				pstRate->bUpdateNeed = TRUE;
				_VRATE_Update(ui8SyncCh);
			}
		} else if (pstRate->i32Speed > 1000 && pstRate->i32Speed <= 2000) {
			/* back to normal disp trick ex) x1.25 --> x1 */
			bIsFullDisp[ui8SyncCh] = FALSE;
			pstRate->bUpdateNeed = TRUE;
			_VRATE_Update(ui8SyncCh);
		}
	} else {
		bIsFullDisp[ui8SyncCh] = FALSE;
		pstRate->bUpdateNeed = TRUE;
		_VRATE_Update(ui8SyncCh);
	}
	ret = pstRate->i32Speed;
	pstRate->i32Speed = i32Speed;

	return ret;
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
SINT32 VRATE_GetSpeed(UINT8 ui8SyncCh)
{
	RATE_T *pstRate;

	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_error("[RATE%d] Channel Number, %s\n", ui8SyncCh, __FUNCTION__);
		return 0;
	}
	pstRate = VRATE_GetHandler(ui8SyncCh);
	if (pstRate == NULL) {
		log_error("[RATE%d] NULL VRATE Struct\n", ui8SyncCh);
		return 0;
	}

	return pstRate->i32Speed;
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
static UINT32 _VRATE_GetAvgIntvPts(RATE_T *rate)
{
	UINT32 u32PtsRate = 0;
	UINT32 u32PtsAvrgDuration = 0;
	SINT32 i32Speed;

	i32Speed = rate->i32Speed;

	if (rate->PTS.ui32DecidedFrameRateRes &&
		rate->PTS.ui32DecidedFrameRateDiv) {
		u32PtsRate = rate->PTS.ui32DecidedFrameRateRes /
					 rate->PTS.ui32DecidedFrameRateDiv;
		u32PtsRate = u32PtsRate * i32Speed / 1000;
	}

	if (u32PtsRate >= VDEC_FRAMERATE_MIN && u32PtsRate <= VDEC_FRAMERATE_MAX) {
		u32PtsAvrgDuration =
				VSync_CalFrameDuration(rate->PTS.ui32DecidedFrameRateRes,
									   rate->PTS.ui32DecidedFrameRateDiv);
	} else if (u32PtsRate > VDEC_FRAMERATE_MAX) {
		u32PtsAvrgDuration = VSync_CalFrameDuration(VDEC_FRAMERATE_MAX, 1);
	}

	log_user2("PTS Intv %d/%d	AVG Intv %d\n",
			  rate->PTS.ui32DecidedFrameRateRes,
			  rate->PTS.ui32DecidedFrameRateDiv, u32PtsAvrgDuration);

	return u32PtsAvrgDuration;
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

static RATE_SRC_E _VRATE_SelConfDecFrameRate(RATE_T *rate)
{
	RATE_SRC_E eRateSrc, eIntvSmall, eIntvLarge;
	UINT32 u32FrmIntvAvg = 0xFFFFFFFF; // Frame Interval Average
	UINT32 u32FrmIntvConf = 0; // Frame Interval from Config
	UINT32 u32FrmIntvCodec = 0; // Frmae Interval from Codec
	UINT32 u32FrmIntvLarge;
	UINT32 u32FrmIntvSmall;
	UINT32 u32FrmIntvThold;

	if (rate->Debug.bUse)
		return RATE_SRC_DEBUG;

	if (rate->Config.u32RateRes && rate->Config.u32RateDiv != 0xFFFFFFFF)
		u32FrmIntvConf = rate->Config.u32Duration90k;
	if (rate->Codec.u32RateRes && rate->Codec.u32RateDiv != 0xFFFFFFFF)
		u32FrmIntvCodec = rate->Codec.u32Duration90k;

	// 1) Both Codec and Config frame rate are exist
	if (u32FrmIntvConf && u32FrmIntvCodec) {
		if (u32FrmIntvConf == u32FrmIntvCodec) {
			eRateSrc = RATE_SRC_CONF;
		} else /* Codec frame rate and Config frame rate are different */
		{
			if (u32FrmIntvConf > u32FrmIntvCodec) {
				u32FrmIntvLarge = u32FrmIntvConf;
				u32FrmIntvSmall = u32FrmIntvCodec;
				eIntvSmall = RATE_SRC_CODEC;
				eIntvLarge = RATE_SRC_CONF;
			} else {
				u32FrmIntvLarge = u32FrmIntvCodec;
				u32FrmIntvSmall = u32FrmIntvConf;
				eIntvSmall = RATE_SRC_CONF;
				eIntvLarge = RATE_SRC_CODEC;
			}

			if (u32FrmIntvLarge > (u32FrmIntvSmall * 12 / 10)) {
				if (rate->Status.eRateSrc == eIntvSmall) {
					u32FrmIntvThold =
							u32FrmIntvSmall +
							(u32FrmIntvLarge - u32FrmIntvSmall) * 9 / 10;
				} else if (rate->Status.eRateSrc == eIntvLarge) {
					u32FrmIntvThold =
							u32FrmIntvSmall +
							(u32FrmIntvLarge - u32FrmIntvSmall) * 1 / 10;
				} else {
					u32FrmIntvThold =
							u32FrmIntvSmall +
							(u32FrmIntvLarge - u32FrmIntvSmall) * 5 / 10;
				}
				u32FrmIntvAvg = _VRATE_GetAvgIntvPts(rate);

				if (u32FrmIntvAvg == 0)
					eRateSrc = RATE_SRC_CONF;
				else if (u32FrmIntvAvg < u32FrmIntvThold)
					eRateSrc = eIntvSmall;
				else
					eRateSrc = eIntvLarge;

				log_noti("[RATE%d] Sel:%s, Small %d(%s) Large %d(%s) "
						 "Thold %d AVRG %d\n",
						 rate->u32Id, rate_src_str[eRateSrc], u32FrmIntvSmall,
						 rate_src_str[eIntvSmall], u32FrmIntvLarge,
						 rate_src_str[eIntvLarge], u32FrmIntvThold,
						 u32FrmIntvAvg);
			} else {
				// if small diffrence
				eRateSrc = eIntvSmall;
			}
			/* If the pic_struct is frame doubling(7) or frame tripling(8) */
			if ((rate->bInterlaced == FALSE) && (rate->ui32DisplayPeriod > 1)) {
				if (u32FrmIntvLarge ==
					(u32FrmIntvSmall * rate->ui32DisplayPeriod)) {
					eRateSrc = eIntvSmall;
					log_noti(
							"[RATE%d] In case of frame doubling ReSel:%s,(%d)\n",
							rate->u32Id, rate_src_str[eIntvSmall],
							u32FrmIntvSmall);
				}
			}
		}
	} // 2) Only Config frame rate is exist
	else if (u32FrmIntvConf) {
		eRateSrc = RATE_SRC_CONF;
	} // 3) Only Codec frame rate is exist
	else if (u32FrmIntvCodec) {
		eRateSrc = RATE_SRC_CODEC;
	} else // 4) PTS frame rate information
	{
		eRateSrc = RATE_SRC_PTS;
		log_debug("[RATE%d] No Rate Info, Config:%d, Codec:%d\n", rate->u32Id,
				  u32FrmIntvConf, u32FrmIntvCodec);
	}

	log_debug("[RATE%d] Sel Src:%s, PTS_AVG %d  Conf:%d, Codec:%d\n",
			  rate->u32Id, rate_src_str[eRateSrc], _VRATE_GetAvgIntvPts(rate),
			  u32FrmIntvConf, u32FrmIntvCodec);

	return eRateSrc;
}

void VRATE_SetRateLimit(UINT8 ui8SyncCh, UINT32 ui32RateLimit)
{
	RATE_T *pstRate;

	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_error("[RATE%d] Channel Number\n", ui8SyncCh);
		return;
	}
	pstRate = VRATE_GetHandler(ui8SyncCh);
	if (pstRate == NULL) {
		log_error("[RATE%d] NULL VRATE Struct\n", ui8SyncCh);
		return;
	}

	if (pstRate->ui32FrameRateLimit != ui32RateLimit) {
		log_noti("[rate %d] rate limit changed %d -> %d\n", ui8SyncCh,
				 pstRate->ui32FrameRateLimit, ui32RateLimit);

		pstRate->ui32FrameRateLimit = ui32RateLimit;
		pstRate->bUpdateNeed = TRUE;
		pstRate->Config.bChanged = TRUE;
	}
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
#if 0
static UINT32 _VRATE_GetApproximateRate(UINT32 u32FrameIntv)
{
	UINT32 u32Ret;

	if (u32FrameIntv>=(9000+6000)/2)
	{
		// 10 Hz
		u32Ret = 9000;
	}
	else if (u32FrameIntv>=(6000+3750)/2)
	{
		// 15 Hz
		u32Ret = 6000;
	}
	else if (u32FrameIntv>=(3750+3600)/2)
	{
		// 24 Hz
		u32Ret = 3750;
	}
	else if (u32FrameIntv>=(3600+3000)/2)
	{
		// 25 Hz
		u32Ret = 3600;
	}
	else if (u32FrameIntv>=(3000+1800)/2)
	{
		// 30 Hz
		u32Ret = 3000;
	}
	else if (u32FrameIntv>=(1800+1500)/2)
	{
		// 50 Hz
		u32Ret = 1800;
	}
	else if (u32FrameIntv>=1500)
	{
		// 60 Hz
		u32Ret = 1500;
	}
	else
	{
		// 120 Hz
		u32Ret = 750;
	}

	log_user2("Intv %d---> Approximate %d\n", u32FrameIntv, u32Ret);
	return u32Ret;
}
#endif

static void _VRATE_AssumeRate(RATE_T *rate, UINT32 *pu32RateRes,
							  UINT32 *pu32RateDiv, UINT32 *pu32FrmIntv)
{
	UINT32 u32CurDur;
	UINT32 u32NewDur;
	BOOLEAN bRateChange = FALSE;

	u32NewDur = _VRATE_GetAvgIntvPts(rate);
	u32CurDur = rate->Status.u32Duration90k;
	if (u32NewDur && (u32CurDur != u32NewDur)) {
		bRateChange = TRUE;
	}

	if (bRateChange) {
		*pu32RateRes = (90000 * 1000) / u32NewDur;
		*pu32RateDiv = 1000;
		*pu32FrmIntv = u32NewDur;
		log_info("change assumed frame rate %d->%d(%d/%d)\n", u32CurDur,
				 u32NewDur, *pu32RateRes, *pu32RateDiv);
	} else {
		*pu32RateRes = rate->Status.u32RateRes;
		*pu32RateDiv = rate->Status.u32RateDiv;
		*pu32FrmIntv = rate->Status.u32Duration90k;
	}

	return;
}

void VRATE_UpdateDebugRate(UINT8 ui8SyncCh, UINT32 ui32FrameRateRes,
						   UINT32 ui32FrameRateDiv)
{
	RATE_T *pstRate;

	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_noti("[RATE%d] Channel Number, %s\n", ui8SyncCh, __FUNCTION__);
		return;
	}
	pstRate = VRATE_GetHandler(ui8SyncCh);
	if (pstRate == NULL) {
		log_error("[RATE%d] NULL VRATE Struct\n", ui8SyncCh);
		return;
	}

	if ((ui32FrameRateRes == 0) || (ui32FrameRateDiv == 0)) {
		pstRate->Debug.bUse = FALSE;
		return;
	} else {
		pstRate->Debug.bUse = TRUE;
		pstRate->Debug.u32RateRes = ui32FrameRateRes;
		pstRate->Debug.u32RateDiv = ui32FrameRateDiv;
		pstRate->Debug.u32Duration90k =
				VSync_CalFrameDuration(ui32FrameRateRes, ui32FrameRateDiv);
	}

	pstRate->bUpdateNeed = TRUE;

	return;
}

BOOLEAN _VRATE_CalCorrectFRHEVCInterlaced(UINT32 *res, UINT32 *div,
										  UINT32 *dur90k)
{
	BOOLEAN ret = TRUE;
	UINT32 ui32LowRate50Duration90K = 0;
	UINT32 ui32LowRate60Duration90K = 0;
	UINT32 ui32LowRate5994Duration90K = 0;
	UINT32 ui32Remainder50Hz = 0;
	UINT32 ui32Remainder60Hz = 0;
	UINT32 ui32Remainder5994Hz = 0;

	ui32LowRate50Duration90K = VSync_CalFrameDuration(25, 2); //12.5Hz: 7200
	ui32LowRate60Duration90K = VSync_CalFrameDuration(15, 2); //7.5Hz: 12000
	ui32LowRate5994Duration90K =
			VSync_CalFrameDuration(30000, 2002); //14.98Hz: 6006

	if ((*dur90k) != 0) {
		ui32Remainder50Hz = ui32LowRate50Duration90K % (*dur90k);
		ui32Remainder60Hz = ui32LowRate60Duration90K % (*dur90k);
		ui32Remainder5994Hz = ui32LowRate5994Duration90K % (*dur90k);
		if (ui32Remainder50Hz == 0) {
			*res = 50;
			*div = 1;
			*dur90k = 1800;
		} else if (ui32Remainder60Hz == 0) {
			*res = 60;
			*div = 1;
			*dur90k = 1500;
		} else if (ui32Remainder5994Hz == 0) {
			*res = 60000;
			*div = 1001;
			*dur90k = 1501;
		} else {
			ret = FALSE;
		}
		log_noti(
				"[RATE] remainder50:%d,remainder60:%d,remainder5994:%d,Dur:%d\n",
				ui32Remainder50Hz, ui32Remainder60Hz, ui32Remainder5994Hz,
				*dur90k);
	}
	return ret;
}

static BOOLEAN _VRATE_Update(UINT8 ui8SyncCh)
{
	RATE_T *pstRate;
	BOOLEAN bUpdated = FALSE;
	RATE_SRC_E eRateSrc;
	UINT32 ui32FrameRateRes = 0;
	UINT32 ui32FrameRateDiv = 0;
	UINT32 ui32FrameDuration90K = 0;
	BOOLEAN ret;

	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_error("[RATE%d] Channel Number\n", ui8SyncCh);
		return FALSE;
	}
	pstRate = VRATE_GetHandler(ui8SyncCh);
	if (pstRate == NULL) {
		log_error("[RATE%d] NULL VRATE Struct\n", ui8SyncCh);
		return FALSE;
	}

	// check if there is changes
	if (!pstRate->bUpdateNeed) {
		log_debug("RATE %d: no rate change (cur: %s)\n", ui8SyncCh,
				  rate_src_str[pstRate->Status.eRateSrc]);
		return FALSE;
	} else {
		log_info("one of rate src changed: Dec %d Conf %d Pts%d\n",
				 pstRate->Codec.bChanged, pstRate->Config.bChanged,
				 pstRate->PTS.bChanged);
	}
	pstRate->bUpdateNeed = FALSE;
	pstRate->Codec.bChanged = FALSE;
	pstRate->Config.bChanged = FALSE;
	pstRate->PTS.bChanged = FALSE;
	eRateSrc = _VRATE_SelConfDecFrameRate(pstRate);
	/* if bskip mode is enable, select frame rate to codec */
	if (pstRate->bSkip) {
		eRateSrc = RATE_SRC_CODEC;
	}
	/* if frame rate seameless, select frame rate to codec */
	if (pstRate->Codec.bChangeCodecFr) {
		eRateSrc = RATE_SRC_CODEC;
	}

	if (eRateSrc == RATE_SRC_CONF || eRateSrc == RATE_SRC_CODEC) {
		switch (eRateSrc) {
		case RATE_SRC_CONF:
			// Config DBL Check
			// if frame rate is lower than 10Hz, we calculation frame rate
			pstRate->Config.ui32Remainder = 0;
			pstRate->Config.ui32FrameRateMultiple = 1;
			if (pstRate->Config.u32Duration90kOrg > INTERVAL_10HZ_90KSCALED) {
				if (pstRate->Config.u32Duration90kOrg <=
					INTERVAL_5HZ_90KSCALED) { // 5Hz <= FR < 10Hz

					pstRate->Config.u32RateRes =
							pstRate->Config.u32RateResOrg * 2;
					pstRate->Config.u32Duration90k =
							pstRate->Config.u32Duration90kOrg / 2;
					pstRate->Config.ui32FrameRateMultiple = 2;
				} else // FR < 5Hz
				{
					pstRate->Config.ui32Remainder =
							pstRate->Config.u32Duration90kOrg %
							INTERVAL_10HZ_90KSCALED;
					pstRate->Config.ui32FrameRateMultiple =
							pstRate->Config.u32Duration90kOrg /
							INTERVAL_10HZ_90KSCALED;
					if (pstRate->Config.ui32Remainder != 0)
						pstRate->Config.ui32FrameRateMultiple += 1;

					pstRate->Config.u32RateRes =
							pstRate->Config.u32RateResOrg *
							pstRate->Config.ui32FrameRateMultiple;
					if (pstRate->Config.ui32FrameRateMultiple != 0)
						pstRate->Config.u32Duration90k =
								pstRate->Config.u32Duration90kOrg /
								pstRate->Config.ui32FrameRateMultiple;
				}
				eRateSrc = RATE_SRC_CONF_DBL;
			}
			ui32FrameRateRes = pstRate->Config.u32RateRes;
			ui32FrameRateDiv = pstRate->Config.u32RateDiv;
			ui32FrameDuration90K = pstRate->Config.u32Duration90k;
			break;
		case RATE_SRC_CODEC:
			// Codec DBL Check
			// if frame rate is lower than 10Hz, we calculation frame rate
			pstRate->Codec.ui32Remainder = 0;
			pstRate->Codec.ui32FrameRateMultiple = 1;
			if (pstRate->Codec.u32Duration90kOrg > INTERVAL_10HZ_90KSCALED) {
				if (pstRate->Codec.u32Duration90kOrg <=
					INTERVAL_5HZ_90KSCALED) { // 5Hz <= FR < 10Hz
					pstRate->Codec.u32RateRes =
							pstRate->Codec.u32RateResOrg * 2;
					pstRate->Codec.u32Duration90k =
							pstRate->Codec.u32Duration90kOrg / 2;
					pstRate->Codec.ui32FrameRateMultiple = 2;
				} else // FR < 5Hz
				{
					pstRate->Codec.ui32Remainder =
							pstRate->Codec.u32Duration90kOrg %
							INTERVAL_10HZ_90KSCALED;
					pstRate->Codec.ui32FrameRateMultiple =
							pstRate->Codec.u32Duration90kOrg /
							INTERVAL_10HZ_90KSCALED;
					if (pstRate->Codec.ui32Remainder != 0)
						pstRate->Codec.ui32FrameRateMultiple += 1;

					pstRate->Codec.u32RateRes =
							pstRate->Codec.u32RateResOrg *
							pstRate->Codec.ui32FrameRateMultiple;
					if (pstRate->Codec.ui32FrameRateMultiple != 0)
						pstRate->Codec.u32Duration90k =
								pstRate->Codec.u32Duration90kOrg /
								pstRate->Codec.ui32FrameRateMultiple;
				}
				eRateSrc = RATE_SRC_CODEC_DBL;
			}
			ui32FrameRateRes = pstRate->Codec.u32RateRes;
			ui32FrameRateDiv = pstRate->Codec.u32RateDiv;
			ui32FrameDuration90K = pstRate->Codec.u32Duration90k;
			break;
		default:
			break;
		}
		/* In case of HEVC Interaced, we calculate correct frame rate again */
		if (pstRate->bInterlaced &&
			(pstRate->ui32DpbMapMode == 3 || pstRate->ui32DpbMapMode == 4)) {
			ret = _VRATE_CalCorrectFRHEVCInterlaced(&ui32FrameRateRes,
													&ui32FrameRateDiv,
													&ui32FrameDuration90K);
			if (!ret) {
				_VRATE_AssumeRate(pstRate, &ui32FrameRateRes, &ui32FrameRateDiv,
								  &ui32FrameDuration90K);
				eRateSrc = RATE_SRC_PTS;
			}
		}
	} else if (eRateSrc == RATE_SRC_NONE || eRateSrc == RATE_SRC_PTS) {
		_VRATE_AssumeRate(pstRate, &ui32FrameRateRes, &ui32FrameRateDiv,
						  &ui32FrameDuration90K);
	} else if (eRateSrc == RATE_SRC_DEBUG) {
		ui32FrameRateRes = pstRate->Debug.u32RateRes;
		ui32FrameRateDiv = pstRate->Debug.u32RateDiv;
		ui32FrameDuration90K = pstRate->Debug.u32Duration90k;
	}

	if (ui32FrameRateRes && ui32FrameRateDiv) {
		// New frame rate update
		if (pstRate->Status.u32RateRes != ui32FrameRateRes ||
			pstRate->Status.u32RateDiv != ui32FrameRateDiv ||
			pstRate->Status.eRateSrc != eRateSrc) {
			log_noti("[RATE%d] FrameDuration90k: %d(%s)--> %d(%s)\n", ui8SyncCh,
					 pstRate->Status.u32Duration90k,
					 rate_src_str[pstRate->Status.eRateSrc],
					 ui32FrameDuration90K, rate_src_str[eRateSrc]);

			pstRate->Status.eRateSrc = eRateSrc;
			pstRate->Status.u32RateRes = ui32FrameRateRes;
			pstRate->Status.u32RateDiv = ui32FrameRateDiv;
			pstRate->Status.u32Duration90k = ui32FrameDuration90K;
			bUpdated = TRUE;
		} else {
			log_noti("[RATE%d] Fail to set New Frame Rate!!!"
					 "Old: %d, New: %d, Old RateSrc %s, New RateSrc %s\n",
					 ui8SyncCh, pstRate->Status.u32Duration90k,
					 ui32FrameDuration90K,
					 rate_src_str[pstRate->Status.eRateSrc],
					 rate_src_str[eRateSrc]);
		}
	} else {
		log_noti("[RATE%d][DBG] FrameRateRes: %d, FrameRateDiv: %d\n",
				 ui8SyncCh, ui32FrameRateRes, ui32FrameRateDiv);
	}
	/* Full display trick mode */
	if (bIsFullDisp[ui8SyncCh]) {
		switch (pstRate->Status.eRateSrc) {
		case RATE_SRC_CONF:
		case RATE_SRC_CONF_DBL:
			pstRate->Status.u32RateRes = pstRate->Config.u32RateRes * 2;
			pstRate->Status.u32RateDiv = pstRate->Config.u32RateDiv;
			pstRate->Status.u32Duration90k = pstRate->Config.u32Duration90k / 2;
			bUpdated = TRUE;
			break;
		case RATE_SRC_CODEC:
		case RATE_SRC_CODEC_DBL:
			pstRate->Status.u32RateRes = pstRate->Codec.u32RateRes * 2;
			pstRate->Status.u32RateDiv = pstRate->Codec.u32RateDiv;
			pstRate->Status.u32Duration90k = pstRate->Codec.u32Duration90k / 2;
			bUpdated = TRUE;
			break;
		case RATE_SRC_DEBUG:
			pstRate->Status.u32RateRes = pstRate->Debug.u32RateRes * 2;
			pstRate->Status.u32RateDiv = pstRate->Debug.u32RateDiv;
			pstRate->Status.u32Duration90k = pstRate->Debug.u32Duration90k / 2;
			bUpdated = TRUE;
			break;
		case RATE_SRC_NONE:
		case RATE_SRC_PTS:
		default:
			_VRATE_AssumeRate(pstRate, &ui32FrameRateRes, &ui32FrameRateDiv,
							  &ui32FrameDuration90K);
			pstRate->Status.u32RateRes = ui32FrameRateRes * 2;
			pstRate->Status.u32RateDiv = ui32FrameRateDiv;
			pstRate->Status.u32Duration90k = ui32FrameDuration90K / 2;
			bUpdated = TRUE;
			break;
		}
		pstRate->Status.eRateSrc = RATE_SRC_DOUBLE;
	}
	// Limit check.
	{
		UINT32 ui32FR = 0;
		UINT64 ui64TempVal;

		if (pstRate->Status.u32RateDiv)
			ui32FR = pstRate->Status.u32RateRes / pstRate->Status.u32RateDiv;

		if (ui32FR > pstRate->ui32FrameRateLimit) {
			pstRate->Status.u32RateRes =
					pstRate->Status.u32RateDiv * pstRate->ui32FrameRateLimit;
			ui64TempVal = (UINT64)pstRate->Status.u32RateDiv * 90000;
			do_div(ui64TempVal, pstRate->Status.u32RateRes);
			pstRate->Status.u32Duration90k = (UINT32)ui64TempVal;

			log_noti("[RATE%d] rate limit %d, %d -> %d\n", ui8SyncCh,
					 pstRate->ui32FrameRateLimit, ui32FR,
					 (pstRate->Status.u32RateRes / pstRate->Status.u32RateDiv));
		}
	}
	// final decided frame rate.
	log_noti("[RATE%d] Current frame rate: %d(%s)\n", ui8SyncCh,
			 pstRate->Status.u32Duration90k,
			 rate_src_str[pstRate->Status.eRateSrc]);

	return bUpdated;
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
void VRATE_UpdateConfigRate(UINT8 ui8SyncCh, UINT32 ui32FrameRateRes,
							UINT32 ui32FrameRateDiv)
{
	RATE_T *pstRate;
	BOOLEAN bChanged = FALSE;

	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_noti("[RATE%d] Channel Number, %s\n", ui8SyncCh, __FUNCTION__);
		return;
	}
	pstRate = VRATE_GetHandler(ui8SyncCh);
	if (pstRate == NULL) {
		log_error("[RATE%d] NULL VRATE Struct\n", ui8SyncCh);
		return;
	}

	if ((ui32FrameRateRes == 0) || (ui32FrameRateDiv == 0)) {
		return;
	}

	if ((ui32FrameRateRes != pstRate->Config.u32RateResOrg) ||
		(ui32FrameRateDiv != pstRate->Config.u32RateDivOrg)) {
		log_noti("[RATE%d][DBG] Config FrameRate_Org: %d/%d --> %d/%d\n",
				 ui8SyncCh, pstRate->Config.u32RateResOrg,
				 pstRate->Config.u32RateDivOrg, ui32FrameRateRes,
				 ui32FrameRateDiv);

		pstRate->Config.u32RateResOrg = ui32FrameRateRes;
		pstRate->Config.u32RateDivOrg = ui32FrameRateDiv;
		pstRate->Config.u32Duration90kOrg =
				VSync_CalFrameDuration(ui32FrameRateRes, ui32FrameRateDiv);
		bChanged = TRUE;
	}

	if (bChanged) {
		if ((ui32FrameRateRes != pstRate->Config.u32RateRes) ||
			(ui32FrameRateDiv != pstRate->Config.u32RateDiv)) {
			log_noti("[RATE%d][DBG] Config FrameRate: %d/%d --> %d/%d\n",
					 ui8SyncCh, pstRate->Config.u32RateRes,
					 pstRate->Config.u32RateDiv, ui32FrameRateRes,
					 ui32FrameRateDiv);

			pstRate->Config.u32RateRes = ui32FrameRateRes;
			pstRate->Config.u32RateDiv = ui32FrameRateDiv;
			pstRate->Config.u32Duration90k =
					VSync_CalFrameDuration(ui32FrameRateRes, ui32FrameRateDiv);
			pstRate->bUpdateNeed = TRUE;
			pstRate->Config.bChanged = TRUE;

			_VRATE_Update(ui8SyncCh);
		}
	}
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
void VRATE_SetSkipMode(UINT8 ui8SyncCh, BOOLEAN bSkipMode)
{
	RATE_T *pstRate;

	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_error("[RATE%d] Channel Number, %s\n", ui8SyncCh, __FUNCTION__);
		return;
	}

	pstRate = VRATE_GetHandler(ui8SyncCh);
	pstRate->bSkip = bSkipMode;

	return;
}

void VRATE_UpdateCodecRate(UINT8 ui8SyncCh, UINT32 ui32FrameRateRes,
						   UINT32 ui32FrameRateDiv, BOOLEAN bInterlaced,
						   UINT32 ui32DpbMap)
{
	RATE_T *rate;
	BOOLEAN bChanged = FALSE;

	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_error("[RATE%d] Channel Number, %s\n", ui8SyncCh, __FUNCTION__);
		return;
	}

	rate = VRATE_GetHandler(ui8SyncCh);
	if (rate == NULL) {
		log_error("[RATE%d] NULL VRATE Struct\n", ui8SyncCh);
		return;
	}
	if (rate->ui32DpbMapMode != ui32DpbMap) {
		log_noti("[RATE%d] DPB Map Mode change %d -> %d\n", ui8SyncCh,
				 rate->ui32DpbMapMode, ui32DpbMap);
		rate->ui32DpbMapMode = ui32DpbMap;
	}

	if (rate->bInterlaced != bInterlaced) {
		log_noti("[RATE%d] Interace mode change %d -> %d\n", ui8SyncCh,
				 rate->bInterlaced, bInterlaced);
		rate->bInterlaced = bInterlaced;
	}

	if ((ui32FrameRateRes == 0) || (ui32FrameRateDiv == 0) ||
		(ui32FrameRateRes > 0x3FFFFFFF) || (ui32FrameRateDiv > 0x3FFFFFFF)) {
		log_user3("[RATE%d] ui32FrameRateRes:%d, ui32FrameRateDiv:%d, %s\n",
				  ui8SyncCh, ui32FrameRateRes, ui32FrameRateDiv, __FUNCTION__);

		ui32FrameRateRes = 0x0;
		ui32FrameRateDiv = 0xFFFFFFFF;

		goto exit_no_chg;
	}

	if ((ui32FrameRateRes != rate->Codec.u32RateResOrg) ||
		(ui32FrameRateDiv != rate->Codec.u32RateDivOrg)) {
		log_noti("[RATE%d] Codec FrameRate_Org: %d/%d --> %d/%d\n", ui8SyncCh,
				 rate->Codec.u32RateResOrg, rate->Codec.u32RateDivOrg,
				 ui32FrameRateRes, ui32FrameRateDiv);
		// In case codec fr is changed
		if (rate->Codec.u32RateResOrg != 0) {
			rate->Codec.bChangeCodecFr = TRUE;
		}
		rate->Codec.u32RateResOrg = ui32FrameRateRes;
		rate->Codec.u32RateDivOrg = ui32FrameRateDiv;
		rate->Codec.u32Duration90kOrg =
				VSync_CalFrameDuration(ui32FrameRateRes, ui32FrameRateDiv);

		bChanged = TRUE;
	}

	if (bChanged) {
		if ((ui32FrameRateRes != rate->Codec.u32RateRes) ||
			(ui32FrameRateDiv != rate->Codec.u32RateDiv)) {
			log_noti("[RATE%d] Codec FrameRate: %d/%d --> %d/%d\n", ui8SyncCh,
					 rate->Codec.u32RateRes, rate->Codec.u32RateDiv,
					 ui32FrameRateRes, ui32FrameRateDiv);

			rate->Codec.u32RateRes = ui32FrameRateRes;
			rate->Codec.u32RateDiv = ui32FrameRateDiv;
			rate->Codec.u32Duration90k =
					VSync_CalFrameDuration(ui32FrameRateRes, ui32FrameRateDiv);
			rate->bUpdateNeed = TRUE;
			rate->Codec.bChanged = TRUE;
		}
	}

exit_no_chg:
	// Frame rate could be changed even if codec rate is not changed
	//  , because AVG frame rate could be changed
	_VRATE_Update(ui8SyncCh);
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
static UINT32 _VRATE_UpdateByXXX(UINT8 ui8SyncCh, UINT32 ui32STC,
								 UINT32 *pui32FrameRateRes,
								 UINT32 *pui32FrameRateDiv,
								 VRATE_AVERAGE_T *pstAvrg)
{
	UINT32 ui32STCDiff = 0;
	UINT32 u32Duration;
	UINT32 u32AvrgDuration;
	UINT32 u32DurationThreshold;
	SINT32 diff_diff;

re_update:
	ui32STC &= VDEC_PTS_MASK;
	//first time
	if (pstAvrg->u32HistoryCnt == 0xFFFFFFFF) {
		pstAvrg->u32HistoryCnt = 0;

		pstAvrg->ui32_Prev = ui32STC;

		*pui32FrameRateRes = 0;
		*pui32FrameRateDiv = 1;
		//In case of Unkown PTS
		if (ui32STC == 0xFFFFFFFF) {
			pstAvrg->u32HistoryCnt = 0xFFFFFFFF;
			log_user2("In case of unkown PTS STC : %d, Cnt : 0x%X\n", ui32STC,
					  pstAvrg->u32HistoryCnt);
		}
		log_user2("In the first time condition STC:%d\n", ui32STC);
	} else {
		// if PTS value is unkown PTS value(0xFFFFFFFE), PTS is setted to previous PTS value
		// so go to else state
		if (ui32STC > pstAvrg->ui32_Prev) {
			ui32STCDiff = ui32STC - pstAvrg->ui32_Prev;
			if (ui32STCDiff > 9000) //10Hz Max duration limit
			{ // PTS diff between prev and cur is larger than 24Hz duration,
				// so, the condition check range is setted roughly(3750(24Hz) -> 3913(23Hz)
				ui32STCDiff = VRATE_GetDuration(ui8SyncCh);
			} else { // for youtube framerate seamless at 2018.11.14
				u32AvrgDuration = pstAvrg->u32Duration;
				// except second PTS after reset average PTS duration
				// because after second PTS is saved, avrgduration is valid.
				if (u32AvrgDuration != 0xFFFFFFFF) {
					if (u32AvrgDuration >
						ui32STCDiff) //ex. 30Hz(3000) -> 60Hz(1500)
					{
						u32DurationThreshold =
								(((u32AvrgDuration / 2) + u32AvrgDuration) / 2);
						if (ui32STCDiff <= u32DurationThreshold) {
							_VRATE_ResetMovingAverage(pstAvrg);
							log_user2(
									"[RATE%d] Reset PTS average in FR seamless %d -> %d\n",
									ui8SyncCh, u32AvrgDuration, ui32STCDiff);

							goto re_update;
						}
					} else // ex. 60Hz(1500) -> 30Hz(3000)
					{
						u32DurationThreshold =
								(((u32AvrgDuration * 2) + u32AvrgDuration) / 2);
						if (ui32STCDiff >= u32DurationThreshold) {
							_VRATE_ResetMovingAverage(pstAvrg);
							log_user2(
									"[RATE%d] Reset PTS average in FR seamless %d -> %d\n",
									ui8SyncCh, u32AvrgDuration, ui32STCDiff);
							goto re_update;
						}
					}
				}
			}
		} else // jitter or same pts.
		{
			// if HistoryCnt value is 0, default value must be setted to 24Hz(3750)
			// because, if default value is setted to 60Hz(1500),
			// average PTS frame rate will be small value(frame rate will be calculated to high rate value)
			// so in this case, frame rate is not changed to high -> low rate
			// so it is possible that wrong frame rate is approximated
			if (pstAvrg->u32HistoryCnt == 0)
				ui32STCDiff = 1500; //default 60Hz
			else {
				if (pstAvrg->u32HistoryCnt != 0)
					ui32STCDiff = pstAvrg->u32DiffSum / pstAvrg->u32HistoryCnt;
				//ui32STCDiff = VDEC_PTS_MASK - pstAvrg->ui32_Prev + ui32STC;
			}
		}

		//If calculation value of PTS duration is more large than max value,
		//The calculation value is max value
		if (ui32STCDiff > VDEC_RATE_MAX_DIFF_HISTORY_NUM)
			ui32STCDiff = VDEC_RATE_MAX_DIFF_HISTORY_NUM;
		//If history count is more large than max(256),
		//last duration value is poped, and new duration value is pushed
		if (pstAvrg->u32HistoryCnt >= VRATE_N_HISTORY_BUF)
			pstAvrg->u32DiffSum -= pstAvrg->u32DiffHistory[pstAvrg->u32BufIdx];
		else
			pstAvrg->u32HistoryCnt++;

		if (pstAvrg->u32Cnt < 0xFFFFFFFF)
			pstAvrg->u32Cnt++;

		pstAvrg->u32DiffHistory[pstAvrg->u32BufIdx] = ui32STCDiff;
		pstAvrg->u32BufIdx++;

		if (pstAvrg->u32BufIdx >= VRATE_N_HISTORY_BUF)
			pstAvrg->u32BufIdx = 0;

		pstAvrg->u32DiffSum += ui32STCDiff;
		pstAvrg->ui32_Prev = ui32STC;

		if (pstAvrg->stc_diff == 0xFFFFFFFF)
			pstAvrg->stc_diff = ui32STCDiff;
		else {
			diff_diff = ui32STCDiff - pstAvrg->stc_diff;
			if (diff_diff < 0)
				diff_diff = -diff_diff;

			if (diff_diff < 4)
				pstAvrg->stable_cnt++;
			else {
				pstAvrg->stable = FALSE;
				pstAvrg->stable_cnt = -30;
				pstAvrg->stc_diff = 0xFFFFFFFF;
			}

			if (pstAvrg->stable_cnt >= 4) {
				pstAvrg->stable = TRUE;
				pstAvrg->stable_cnt = -10;
				pstAvrg->stc_diff = ui32STCDiff;
			}
		}

		log_user2("History sum %d cnt %d, avg %d, add %d stb %d\n",
				  pstAvrg->u32DiffSum, pstAvrg->u32HistoryCnt,
				  pstAvrg->u32DiffSum / pstAvrg->u32HistoryCnt, ui32STCDiff,
				  pstAvrg->stable);

		if (pstAvrg->u32HistoryCnt >= 2) {
			*pui32FrameRateRes = 90000 * pstAvrg->u32HistoryCnt;
			*pui32FrameRateDiv = pstAvrg->u32DiffSum;
			u32Duration = pstAvrg->u32DiffSum / pstAvrg->u32HistoryCnt;

			if (*pui32FrameRateDiv == 0) { // All Same PTS
				*pui32FrameRateRes = 0;
				*pui32FrameRateDiv = 0xFFFFFFFF;
				u32Duration = 0xFFFFFFFF;
			}
		} else {
			*pui32FrameRateRes = 0;
			*pui32FrameRateDiv = 0xFFFFFFFF;
			u32Duration = 0xFFFFFFFF;
		}

		pstAvrg->ui32FrameRateRes = *pui32FrameRateRes;
		pstAvrg->ui32FrameRateDiv = *pui32FrameRateDiv;

		if (pstAvrg->u32Duration != u32Duration) {
			pstAvrg->u32Duration = u32Duration;
			pstAvrg->bChanged = TRUE;
		}
	}

	return pstAvrg->bChanged;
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
UINT32 VRATE_UpdateByPTS(UINT8 ui8SyncCh, UINT32 ui32PTS,
						 UINT32 *pui32FrameRateRes, UINT32 *pui32FrameRateDiv)
{
	RATE_T *pstRate;

	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_error("[RATE%d] Channel Number, %s\n", ui8SyncCh, __FUNCTION__);
		return 0;
	}
	pstRate = VRATE_GetHandler(ui8SyncCh);
	if (pstRate == NULL) {
		log_error("[RATE%d] NULL VRATE Struct\n", ui8SyncCh);
		return 0;
	}
	// prohibit sum of PTS duration in case of trick play
	// because trick play's PTS duration is not normal
	if ((pstRate->i32Speed == 1000) ||
		((pstRate->i32Speed != 1000) && bIsFullDisp[ui8SyncCh])) {
		_VRATE_UpdateByXXX(ui8SyncCh, ui32PTS, pui32FrameRateRes,
						   pui32FrameRateDiv, &pstRate->PTS);
	}
	/* we change frame rate of PTS within 150 frames*/
	if (pstRate->PTS.bChanged && pstRate->PTS.u32Cnt < 30 * 5) {
		// save PTS frame rate during 150 frames.
		pstRate->PTS.ui32DecidedFrameRateRes = pstRate->PTS.ui32FrameRateRes;
		pstRate->PTS.ui32DecidedFrameRateDiv = pstRate->PTS.ui32FrameRateDiv;
		pstRate->PTS.u32DecidedDuration = pstRate->PTS.u32Duration;
		pstRate->bUpdateNeed = TRUE;
	}

	return pstRate->PTS.bChanged;
}

void VRATE_UpdateByTsGap(UINT8 ui8SyncCh, UINT32 ui32TsGap)
{
	RATE_T *pstRate;
	UINT32 rate;
	UINT32 res = 1000000000;

	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_error("[RATE%d] Channel Number, %s\n", ui8SyncCh, __FUNCTION__);
	}

	if (ui32TsGap == 0) {
		log_noti("[RATE%d] Timestamp Gap Value is 0\n", ui8SyncCh);
		return;
	}

	pstRate = VRATE_GetHandler(ui8SyncCh);
	if (pstRate == NULL) {
		log_error("[RATE%d] NULL VRATE Struct\n", ui8SyncCh);
		return;
	}
	if ((pstRate->Config.u32RateRes == 0) && (pstRate->Codec.u32RateRes == 0)) {
		rate = res / ui32TsGap;
		if ((rate >= VDEC_FRAMERATE_MIN) && (rate <= VDEC_FRAMERATE_MAX)) {
			pstRate->Status.u32RateRes = res;
			pstRate->Status.u32RateDiv = ui32TsGap;
			pstRate->Status.u32Duration90k = VSync_CalFrameDuration(
					pstRate->Status.u32RateRes, pstRate->Status.u32RateDiv);
			log_noti("[RATE%d] Current frame rate: %d/%d\n", ui8SyncCh,
					 pstRate->Status.u32RateRes, pstRate->Status.u32RateDiv);
		}
	}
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
UINT32 VRATE_GetDuration(UINT8 ui8SyncCh)
{
	UINT32 ui32FrameDuration90K = 0;
	RATE_T *pstRate;

	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_error("[RATE%d] Channel Number, %s\n", ui8SyncCh, __FUNCTION__);
		return 0;
	}
	pstRate = VRATE_GetHandler(ui8SyncCh);
	if (pstRate == NULL) {
		log_error("[RATE%d] NULL VRATE Struct\n", ui8SyncCh);
		return 0;
	}

	if (pstRate->Status.u32Duration90k != 0) {
		ui32FrameDuration90K = pstRate->Status.u32Duration90k;
	}

	return ui32FrameDuration90K;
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

UINT32 VRATE_GetOrgDuration(UINT8 ui8SyncCh)
{
	UINT32 ui32ConfigRateOrg90K = 0;
	UINT32 ui32CodecRateOrg90K = 0;
	UINT32 ui32PTSRateOrg90K = 0;
	UINT32 ui32FrameDuration90K = 0;
	RATE_T *pstRate;

	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_error("[RATE%d] Channel Number, %s\n", ui8SyncCh, __FUNCTION__);
		return 0;
	}
	pstRate = VRATE_GetHandler(ui8SyncCh);
	if (pstRate == NULL) {
		log_error("[RATE%d] NULL VRATE Struct\n", ui8SyncCh);
		return 0;
	}

	ui32ConfigRateOrg90K = pstRate->Config.u32Duration90kOrg;
	ui32CodecRateOrg90K = pstRate->Codec.u32Duration90kOrg;
	ui32PTSRateOrg90K = pstRate->PTS.u32Duration;
	// Codec & Config rate information is exist
	if (ui32ConfigRateOrg90K && ui32CodecRateOrg90K) {
		if (ui32ConfigRateOrg90K ==
			ui32CodecRateOrg90K) { //== codec & config frame rate is same
			ui32FrameDuration90K = ui32ConfigRateOrg90K;
		} else // Codec & config frame rate is different
		{ // If frame rate info is different, we just use PTS frame rate
			ui32FrameDuration90K = ui32PTSRateOrg90K;
		}
	} // only Config rate information is exist
	else if (ui32ConfigRateOrg90K) {
		ui32FrameDuration90K = ui32ConfigRateOrg90K;
	} // only Codec rate information is exist
	else if (ui32CodecRateOrg90K) {
		ui32FrameDuration90K = ui32CodecRateOrg90K;
	} else {
		ui32FrameDuration90K = ui32PTSRateOrg90K;
	}
	log_user3(
			"[RATE%d] ConfOrgDur %d, CodecOrgDur %d, PTSOrgDur %d, retVal %d\n",
			ui8SyncCh, ui32ConfigRateOrg90K, ui32CodecRateOrg90K,
			ui32PTSRateOrg90K, ui32FrameDuration90K);

	return ui32FrameDuration90K;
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

RATE_SRC_E VRATE_GetRateSource(UINT8 ui8SyncCh)
{
	RATE_T *pstRate;

	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_error("[RATE%d] Channel Number\n", ui8SyncCh);
		return 0;
	}
	pstRate = VRATE_GetHandler(ui8SyncCh);
	if (pstRate == NULL) {
		log_error("[RATE%d] NULL VRATE Struct\n", ui8SyncCh);
		return 0;
	}
	return pstRate->Status.eRateSrc;
}

UINT32 VRATE_GetFrameRateMultipleNum(UINT8 ui8SyncCh)
{
	RATE_T *pstRate;

	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_error("[RATE%d] Channel Number\n", ui8SyncCh);
		return 0;
	}
	pstRate = VRATE_GetHandler(ui8SyncCh);
	if (pstRate == NULL) {
		log_error("[RATE%d] NULL VRATE Struct\n", ui8SyncCh);
		return 0;
	}
	// return multiple value according to rate source.
	if (pstRate->Status.eRateSrc == RATE_SRC_CONF_DBL) {
		return pstRate->Config.ui32FrameRateMultiple;
	}
	if (pstRate->Status.eRateSrc == RATE_SRC_CODEC_DBL) {
		return pstRate->Codec.ui32FrameRateMultiple;
	}
	// normal case
	return 1;
}

UINT32 VRATE_GetResDiv(UINT8 ui8SyncCh, UINT32 *pui32FrameRateRes,
					   UINT32 *pui32FrameRateDiv)
{
	RATE_T *pstRate;

	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_error("[RATE%d] Channel Number, %s\n", ui8SyncCh, __FUNCTION__);
		return 0;
	}
	pstRate = VRATE_GetHandler(ui8SyncCh);
	if (pstRate == NULL) {
		log_error("[RATE%d] NULL VRATE Struct\n", ui8SyncCh);
		return 0;
	}

	if ((pstRate->Status.u32RateRes != 0) &&
		(pstRate->Status.u32RateDiv != 0)) {
		*pui32FrameRateRes = pstRate->Status.u32RateRes;
		*pui32FrameRateDiv = pstRate->Status.u32RateDiv;
	} else {
		*pui32FrameRateRes = 0;
		*pui32FrameRateDiv = 1;
	}

	if (*pui32FrameRateDiv == 0)
		return 0;

	return *pui32FrameRateRes / *pui32FrameRateDiv;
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
BOOLEAN VRATE_IsModifiedRate(UINT8 ui8SyncCh)
{
	SINT32 diff;
	UINT32 u32FrmIntvAvg;
	RATE_T *pstRate;

	if (ui8SyncCh >= VRATE_NUM_OF_CH) {
		log_error("[RATE%d] Channel Number, %s\n", ui8SyncCh, __FUNCTION__);
		return FALSE;
	}
	pstRate = VRATE_GetHandler(ui8SyncCh);
	if (pstRate == NULL) {
		log_error("[RATE%d] NULL VRATE Struct\n", ui8SyncCh);
		return FALSE;
	}

	if (pstRate->Status.u32Duration90k == 0)
		return FALSE;

	u32FrmIntvAvg = _VRATE_GetAvgIntvPts(pstRate);

	if (u32FrmIntvAvg == 0)
		return FALSE;

	diff = u32FrmIntvAvg - pstRate->Status.u32Duration90k;

	if (diff < 0)
		diff = -diff;

	diff = diff * 100 / u32FrmIntvAvg; // convert % ratio
	if (diff > 10)
		return TRUE;
	else
		return FALSE;
}

void _rate_print_channel(struct seq_file *m, RATE_T *pstRate)
{
#define VDS_DPRINT(frm, args...) seq_printf(m, frm, ##args)
	VDS_DPRINT("Speed            : %u\n", (UINT32)pstRate->i32Speed);
	VDS_DPRINT("bInterlaced      : %u\n", (UINT32)pstRate->bInterlaced);
	VDS_DPRINT("FrameRateLimit   : %u\n", (UINT32)pstRate->ui32FrameRateLimit);
	VDS_DPRINT("\n- Config -\n");
	VDS_DPRINT("FrameRateRes_Org : %u\n",
			   (UINT32)pstRate->Config.u32RateResOrg);
	VDS_DPRINT("FrameRateDiv_Org : %u\n",
			   (UINT32)pstRate->Config.u32RateDivOrg);
	VDS_DPRINT("FrameDuration_Org: %u\n",
			   (UINT32)pstRate->Config.u32Duration90kOrg);
	VDS_DPRINT("FrameRateRes     : %u\n", (UINT32)pstRate->Config.u32RateRes);
	VDS_DPRINT("FrameRateDiv     : %u\n", (UINT32)pstRate->Config.u32RateDiv);
	VDS_DPRINT("FrameDuration90K : %u\n",
			   (UINT32)pstRate->Config.u32Duration90k);
	VDS_DPRINT("\n- Codec -\n");
	VDS_DPRINT("FrameRateRes_Org : %u\n", (UINT32)pstRate->Codec.u32RateResOrg);
	VDS_DPRINT("FrameRateDiv_Org : %u\n", (UINT32)pstRate->Codec.u32RateDivOrg);
	VDS_DPRINT("FrameDuration_Org: %u\n",
			   (UINT32)pstRate->Codec.u32Duration90kOrg);
	VDS_DPRINT("FrameRateRes     : %u\n", (UINT32)pstRate->Codec.u32RateRes);
	VDS_DPRINT("FrameRateDiv     : %u\n", (UINT32)pstRate->Codec.u32RateDiv);
	VDS_DPRINT("FrameDuration90K : %u\n",
			   (UINT32)pstRate->Codec.u32Duration90k);
	VDS_DPRINT("\n- PTS -\n");
	VDS_DPRINT("Prev             : %u\n", (UINT32)pstRate->PTS.ui32_Prev);
	VDS_DPRINT("bChanged         : %u\n", (UINT32)pstRate->PTS.bChanged);
	VDS_DPRINT("BufIdx           : %u\n", (UINT32)pstRate->PTS.u32BufIdx);
	VDS_DPRINT("DiffSum          : %u\n", (UINT32)pstRate->PTS.u32DiffSum);
	VDS_DPRINT("HistoryCnt       : %u\n", (UINT32)pstRate->PTS.u32HistoryCnt);
	VDS_DPRINT("2FrameRateRes    : %u\n",
			   (UINT32)pstRate->PTS.ui32FrameRateRes);
	VDS_DPRINT("2FrameRateDiv    : %u\n",
			   (UINT32)pstRate->PTS.ui32FrameRateDiv);
	VDS_DPRINT("Duration         : %u\n", (UINT32)pstRate->PTS.u32Duration);
	VDS_DPRINT("Stable           : %u\n", (UINT32)pstRate->PTS.stable);
	VDS_DPRINT("\n- Debug -\n");
	VDS_DPRINT("bUse             : %u\n", (UINT32)pstRate->Debug.bUse);
	VDS_DPRINT("FrameRateRes     : %u\n", (UINT32)pstRate->Debug.u32RateRes);
	VDS_DPRINT("FrameRateDiv     : %u\n", (UINT32)pstRate->Debug.u32RateDiv);
	VDS_DPRINT("FrameDuration90K : %u\n",
			   (UINT32)pstRate->Debug.u32Duration90k);

	VDS_DPRINT("\n- Status -\n");
	VDS_DPRINT("eRateSrc         : %s\n",
			   rate_src_str[pstRate->Status.eRateSrc]);
	VDS_DPRINT("FrameRateRes     : %u\n", (UINT32)pstRate->Status.u32RateRes);
	VDS_DPRINT("FrameRateDiv     : %u\n", (UINT32)pstRate->Status.u32RateDiv);
	VDS_DPRINT("FrameDuration90K : %u\n",
			   (UINT32)pstRate->Status.u32Duration90k);
	VDS_DPRINT("\n\n\n");
}

void RATE_PrintDebug(struct seq_file *m)
{
	RATE_T *pstRate;
	UINT32 i;

	for (i = 0; i < VRATE_NUM_OF_CH; i++) {
		pstRate = VRATE_GetHandler(i);
		if ((pstRate != NULL) && (pstRate->ui32FrameRateLimit != 0)) {
			VDS_DPRINT("====  Rate %d, %p  ====\n", i, pstRate);
			_rate_print_channel(m, pstRate);
		}
	}

#undef VDS_DPRINT
}
/** @} */
