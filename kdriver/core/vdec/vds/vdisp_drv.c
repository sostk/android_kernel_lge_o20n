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
 *
 * author     youngki.lyu@lge.com
 * version    1.0
 * date       2011.06.14
 * note       Additional information.
 *
 * @addtogroup lg115x_vdec
 * @{
 */

/*----------------------------------------------------------------------------------------
 *   Control Constants
 *---------------------------------------------------------------------------------------*/
#define LOG_NAME vdec_vdisp
#define LOG_LEVEL log_level_noti
/*----------------------------------------------------------------------------------------
 *   File Inclusions
 *---------------------------------------------------------------------------------------*/
#include "vdisp_drv.h"
#include "vsync_drv.h"
#include "vdec_rate.h"
#include "vdisp_priv.h"
#include <linux/kernel.h>
#include <linux/slab.h> /* kzalloc(), kfree() */
#include <linux/seq_file.h>
#include <linux/spinlock.h>
#include <asm/string.h>
#include "vdec_internal_types.h"
#include "hal/top_rc.h"
#include "hal/pdec.h"
#include "hal/vdec_base.h"
#include "hal/hma.h"
#include "log.h"
/*----------------------------------------------------------------------------------------
 *   Constant Definitions
 *---------------------------------------------------------------------------------------*/
#define INVALID_CH 0xFF
#define MAX_FRAMERATE 120
#define MAX_FRAMERATE_INTERACED 30

/* Extra data type */
enum type_extra_data {
	extra_data_type_end,
	extra_data_type_ai_picture_quality,
};

/* Prefix info */
struct type_size {
	enum type_extra_data type;
	UINT32 size;
};

/* AI picture quality info */
struct ai_pic_qual_info {
	VDEC_CODEC_T CodecType;
	VDEC_PICTURE_TYPE_T PictureType;
	unsigned int AuDataSize;
	int Qp;
};

/* ONE extra data info */
struct extra_data {
	struct type_size ai_type_size;
	struct ai_pic_qual_info ai_info;
	struct type_size end_type_size;
};

/* For extr data */
// 4KB(page_size) size : hma alloc size.
#define MEM_SIZE_4KB (1 << 12)

// EXTRA DATA Size : 32bytes(0x20).
#define MEM_SIZE_OF_ONE_EXTRDATA sizeof(struct extra_data)

// Number of EXTRA data array in 4KBytes memory.
#define NUM_OF_EXTR_ARRAY (MEM_SIZE_4KB / MEM_SIZE_OF_ONE_EXTRDATA)

/*----------------------------------------------------------------------------------------
 *   Macro Definitions
 *---------------------------------------------------------------------------------------*/
#define VDS_ABS(i) ((i) < 0 ? -(i) : (i))
/*----------------------------------------------------------------------------------------
 *   Type Definitions
 *---------------------------------------------------------------------------------------*/
typedef struct {
	UINT8 ui8OutPort;
	BOOLEAN bIsConnect;
} VDISP_CHANNEL_INFO;

/* Struct of extra data address */
struct extra_data_addr {
	phys_addr_t phys_extra_addr;
	unsigned int *virt_extra_addr;
	BOOLEAN bUsed;
};

/* Struct of 4KB(page_size) vdec mem pool */
struct hma_vdec_pool {
	phys_addr_t phys_addr;
	unsigned int *virt_addr;
	struct list_head node;
	struct extra_data_addr extra_array[NUM_OF_EXTR_ARRAY];
};
/*----------------------------------------------------------------------------------------
 *   External Function Prototype Declarations
 *---------------------------------------------------------------------------------------*/
extern int VDISP_proc_make_instance(void);
extern BOOLEAN VDISP_GetCmdQ(UINT8 u8VdispCh, VDISP_CMD_T *pstCmd);
extern BOOLEAN VDISP_PutCmdQ(UINT8 u8VdispCh, VDISP_CMD_T *pstCmd);
extern void VDISP_RunCmd(UINT8 u8VdispCh);
/*----------------------------------------------------------------------------------------
 *   External Variables
 *---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
 *   global Functions
 *---------------------------------------------------------------------------------------*/
UINT8 _vdisp_search_inst_from_vsyncsrc(UINT8 u8VsyncCh);
/*----------------------------------------------------------------------------------------
 *   global Variables
 *---------------------------------------------------------------------------------------*/
/* For debugging */
static int gDbgRotateAngle = 0;
module_param(gDbgRotateAngle, int, 0644);
static int gDbgVsyncShift = 0;
module_param(gDbgVsyncShift, int, 0644);
static int gDbgSetFreerunDisplay = 0;
module_param(gDbgSetFreerunDisplay, int, 0644);
static BOOLEAN bVdispInit = FALSE;

static int gDbgSetGAV = 0;
module_param(gDbgSetGAV, int, 0644);
/*----------------------------------------------------------------------------------------
 *   Static Function Prototypes Declarations
 *---------------------------------------------------------------------------------------*/
static void _VDISP_VsyncCallback(UINT8 u8VsyncCh);
extern void DE_IF_SetUnderrun(UINT32 ch, UINT8 ui8Underrun);
/*----------------------------------------------------------------------------------------
 *   Static Variables
 *---------------------------------------------------------------------------------------*/
VDISP_CH_T *gpstVdisp[VDISP_NUM_OF_CH];
VDISP_CHANNEL_INFO gVdispChInfo[VDISP_NUM_OF_CH];
/*----------------------------------------------------------------------------------------
 *   Function Define
 *---------------------------------------------------------------------------------------*/
void _vdisp_initinstance(UINT8 ui8VdsInstCh)
{
	VDISP_CH_T *pstVdispCh;

	pstVdispCh = _VDISP_GetHandler(ui8VdsInstCh);
	if (pstVdispCh == NULL) {
		log_error("[VDISP%d][ERR] Null VDISP Inst!!\n", ui8VdsInstCh);
		return;
	}
	pstVdispCh->State = VDISP_NULL;
	pstVdispCh->u8VdispCh = ui8VdsInstCh;
	pstVdispCh->u32PrePts = 0xFFFFFFFF;
	pstVdispCh->Config.ui8DeIfCh = 0xFF;
	pstVdispCh->Config.u8VSyncCh = 0xFF;
	pstVdispCh->CmdQ.u32WrIndex = 0;
	pstVdispCh->CmdQ.u32RdIndex = 0;
	pstVdispCh->Status.bFreeze = FALSE;
	pstVdispCh->ui32UnderrunCnt = 0;
	pstVdispCh->ui32UnderrunCntThold = 0;
	pstVdispCh->pstPts = NULL;
	pstVdispCh->stNextFrame.bChangeDispMode = FALSE;
	pstVdispCh->ui32PrevDispInfo = 0;
	pstVdispCh->bFlushState = FALSE;
	pstVdispCh->ui32FlushAge = 0;
	pstVdispCh->Status.fpStatus = NULL;
	pstVdispCh->ui32BT = 0xFFFFFFFF;
	pstVdispCh->ui32BP = 0xFFFFFFFF;
	pstVdispCh->u32PreStc = 0xFFFFFFFF;
	pstVdispCh->u32CurStc = 0xFFFFFFFF;
	pstVdispCh->u8SameStcCnt = 0;
	pstVdispCh->bNoPCR = FALSE;
	pstVdispCh->ui32DbgCnt = 0;
	pstVdispCh->ui32EmptyCnt = 0;
	pstVdispCh->disp_mode = 0;
	pstVdispCh->Gav.u8TicksPerFrame = 1;
	pstVdispCh->Gav.u8CurTickIdx = 1;
	pstVdispCh->Gav.u32FrameRateRes = 0;
	pstVdispCh->Gav.u32FrameRateDiv = 1;
	pstVdispCh->u32nFrame = 0;
	/* initialize extra data list head */
	INIT_LIST_HEAD(&pstVdispCh->hma_vdec_pool_list);

	return;
}

UINT32 _vdisp_getstc(UINT8 u8VdispCh)
{
	VDISP_CH_T *pstVdispCh;
	UINT32 u32STC = 0xFFFFFFFF;

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] Invalid ch", u8VdispCh);
		return 0xFFFFFFFF;
	}

	pstVdispCh = _VDISP_GetHandler(u8VdispCh);
	if (pstVdispCh == NULL) {
		log_error("[Vdisp%d][Err] NULL Vdisp struct", u8VdispCh);
		return 0xFFFFFFFF;
	}

	if (pstVdispCh->eClkSrc == VDISP_CLK_GSTC)
		u32STC = TOP_HAL_GetGSTCC() & VDEC_PTS_MASK;
	else if (pstVdispCh->eClkSrc == VDISP_CLK_GSTC1)
		u32STC =
				TOP_HAL_GetGSTClock(pstVdispCh->eClkSrc & 0xFF) & VDEC_PTS_MASK;
	else
		u32STC = pdec_get_stc(pstVdispCh->eClkSrc - VDISP_CLK_PDEC0) &
				 VDEC_PTS_MASK;

	return u32STC;
}

void _vdisp_check_stc(UINT8 u8VdispCh)
{
	VDISP_CH_T *pstVdispCh;

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] Invalid ch", u8VdispCh);
		return;
	}

	pstVdispCh = _VDISP_GetHandler(u8VdispCh);
	if (pstVdispCh == NULL) {
		log_error("[Vdisp%d][Err] NULL Vdisp struct", u8VdispCh);
		return;
	}

	/* check same stc value */
	if (pstVdispCh->u32PreStc == pstVdispCh->u32CurStc) {
		if (pstVdispCh->u8SameStcCnt > 10) {
			pstVdispCh->bNoPCR = TRUE;
			log_info("[Vdisp%d][Info] No PCR Stream (STC %d) !!!\n", u8VdispCh,
					 pstVdispCh->u32CurStc);
		} else {
			pstVdispCh->u8SameStcCnt++;
		}
	} else {
		pstVdispCh->bNoPCR = FALSE;
		pstVdispCh->u8SameStcCnt = 0;
	}
	/* Update prestc with curstc */
	pstVdispCh->u32PreStc = pstVdispCh->u32CurStc;
}

UINT32 VDISP_GetRateInfo(UINT8 u8VdispCh, UINT32 *pui32FrameRateRes,
						 UINT32 *pui32FrameRateDiv)
{
	UINT32 u32Res;

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] Channel Number, %s\n", u8VdispCh,
				  __FUNCTION__);
		return 0;
	}

	u32Res = VRATE_GetResDiv(u8VdispCh, pui32FrameRateRes, pui32FrameRateDiv);

	log_user2("[Vdisp%d] Get Rate Info %d/%d\n", u8VdispCh, *pui32FrameRateRes,
			  *pui32FrameRateDiv);

	return u32Res;
}

BOOLEAN _vdisp_isinterlacedframe(S_DISPQ_BUF_T *pstDqFrame)
{
	BOOLEAN bRet;

	switch (pstDqFrame->ui32DisplayInfo) {
	case DISPQ_SCAN_PROG:
		bRet = FALSE;
		break;
	case DISPQ_SCAN_TFF:
	case DISPQ_SCAN_BFF:
		bRet = TRUE;
		break;
	default:
		log_error("[Vdisp][Err] Display Info: %d\n",
				  pstDqFrame->ui32DisplayInfo);

		bRet = TRUE;
		break;
	}

	return bRet;
}

//Sellect frame rate limit and set framerate limitation to VRATE
void _vdisp_setframeratelimit(UINT8 u8VdispCh, S_DISPQ_BUF_T *pstDqFrame)
{
	BOOLEAN bInterlaced;
	UINT32 u32FrameRateLimit = (MAX_FRAMERATE / 2);

	if (pstDqFrame->ui32DisplayInfo == DISPQ_SCAN_PROG) {
		u32FrameRateLimit = MAX_FRAMERATE;
	} else // In case of Interaced stream, limit 30Hz for PQE de-inter limitation
		u32FrameRateLimit = MAX_FRAMERATE_INTERACED;

	bInterlaced = _vdisp_isinterlacedframe(pstDqFrame);
	// if HEVC interaced, frame rate limit is setted to 60Hz
	// 1920x1080 size checking is not needable,
	// because HEVC interaced stream work as progressive and...
	// VDO read 1920x540 size every vsync, so bandwidth problem will be not occur
	if ((bInterlaced == TRUE) &&
		(pstDqFrame->ui32DpbMapMode == DISPQ_HEVC_MAP_DPB ||
		 pstDqFrame->ui32DpbMapMode == DISPQ_HEVC10_MAP_DPB)) {
		u32FrameRateLimit = (MAX_FRAMERATE_INTERACED * 2);
	}
	VRATE_SetRateLimit(u8VdispCh, u32FrameRateLimit);
	return;
}

BOOLEAN _vdisp_checkframe(VDISP_CH_T *pstVdispCh, S_DISPQ_BUF_T *pstDqFrame)
{
	SYNC_FRAME_T *pstSyncFrame = &pstVdispCh->stSyncFrame;
	UINT8 u8VdispCh = pstVdispCh->u8VdispCh;
	BOOLEAN bInterlaced;

	pstSyncFrame->stDqFrame.ui32DispResult = DISP_RESULT_DISCARD;

	if (pstDqFrame->ui32DisplayPeriod == 3 && !(pstVdispCh->film_mode_cnt & 1))
		pstVdispCh->film_mode_cnt++;
	else if ((pstVdispCh->film_mode_cnt & 1) &&
			 pstDqFrame->ui32DisplayPeriod == 2)
		pstVdispCh->film_mode_cnt++;
	else
		pstVdispCh->film_mode_cnt = 0;
	//In case of film mode, Phase shift is turned off
	if (!pstVdispCh->is_film_mode && pstVdispCh->film_mode_cnt > 4) {
		pstVdispCh->is_film_mode = TRUE;
		VSync_SetMaxShift(pstVdispCh->Config.u8VSyncCh, 0);
		log_info("vdisp%d: film mode detected\n", u8VdispCh);
	}

	if (PTS_GetMatchMode(pstVdispCh->pstPts) == PTS_MATCH_FREERUN_IGNORE_SYNC) {
		// long term rate estimate
		if (pstVdispCh->lt_rate_cnt == 30 * 10) {
			pstVdispCh->lt_rate =
					pstDqFrame->enq_gstc - pstVdispCh->lt_rate_strat;
			pstVdispCh->lt_rate &= VDEC_PTS_MASK;
			pstVdispCh->lt_rate_cnt = 0;

			VSync_SetDcoFrameRate(pstVdispCh->Config.u8VSyncCh, 30 * 10 * 90000,
								  pstVdispCh->lt_rate);

			log_info("long term rate %d\n",
					 VSync_CalFrameDuration(pstVdispCh->lt_rate,
											30 * 10 * 100000));
		}

		if (pstVdispCh->lt_rate_cnt == 0)
			pstVdispCh->lt_rate_strat = pstDqFrame->enq_gstc;

		pstVdispCh->lt_rate_cnt++;
	}

	// Check Frame Sanity
	if (pstDqFrame->ui32FrameIdx >= 32) // invalid idx
	{
		log_warning("ch:%d wrong idx %d", u8VdispCh, pstDqFrame->ui32FrameIdx);
		return FALSE;
	}

	/* Increase Frame count for match check log message*/
	PTS_IncrFrmCnt(pstVdispCh->pstPts);

	bInterlaced = _vdisp_isinterlacedframe(pstDqFrame);
	//== pstSyncFrame->u32PTS is used in PTS/STC match check(compensated)
	//== pstDqFrame->ui32PTS is original PTS value poped in DispalyQUEUE
	//== So pstSyncFrame->u32PTS and pstDqFrame->ui32PTS can be different
	//== VDEC_UNKNOWN_PTS : 0xFFFFFFFE(-2)
	//== 0xFFFFFFFF : (-1)
	//== 32bit PTS value can be : 0 ~ 0xFFFFFFFF
	pstSyncFrame->u32PTS = pstDqFrame->ui32PTS;
	if (pstDqFrame->ui32PTS != VDEC_UNKNOWN_PTS &&
		pstVdispCh->u32PreOrgPts != pstDqFrame->ui32PTS)
		pstSyncFrame->u32PTS = pstDqFrame->ui32PTS;
	else {
		UINT32 u32Dura;
		u32Dura = VRATE_GetDuration(u8VdispCh);
		if (bInterlaced &&
			(pstDqFrame->ui32DpbMapMode != DISPQ_HEVC_MAP_DPB &&
			 pstDqFrame->ui32DpbMapMode != DISPQ_HEVC10_MAP_DPB)) {
			u32Dura /= 2;
		}
		u32Dura *= pstVdispCh->u32PreDispPeriod;
		pstSyncFrame->u32PTS =
				(pstVdispCh->u32PrePts + u32Dura) & VDEC_PTS_MASK;

		log_debug("ch%d same pts %d -> %d\n", u8VdispCh, pstDqFrame->ui32PTS,
				  pstSyncFrame->u32PTS);
	}
	// Update Codec frame rate
	VRATE_SetSkipMode(u8VdispCh, pstDqFrame->bVariableFrameRate);
	_vdisp_setframeratelimit(u8VdispCh, pstDqFrame);
	VRATE_SetDisplayPeriod(
			u8VdispCh, pstDqFrame->ui32DisplayPeriod); //For doubling pic_struct
	// In case of HFR, do not change frame rate
	if (!(pstVdispCh->disp_mode & VDISP_MODE_HFR)) {
		VRATE_UpdateCodecRate(u8VdispCh, pstDqFrame->ui32FrameRateRes,
							  pstDqFrame->ui32FrameRateDiv, bInterlaced,
							  (UINT32)pstDqFrame->ui32DpbMapMode);
	}

	return TRUE;
}

static void _vdisp_vsync_adjust(VDISP_CH_T *pstVdispCh, UINT8 u8VdispCh,
								UINT32 u32Pts)
{
	SINT32 i32Diff;
	SINT32 diff_avrg;
	UINT32 ui32FrameDuration;
	BOOLEAN bNeedShift = FALSE;
	PTS_MATCH_MODE_E eMatch;

	// 90K scaling
	i32Diff = PTS_GetDiff(pstVdispCh->pstPts);
	ui32FrameDuration = VRATE_GetDuration(u8VdispCh);
	eMatch = PTS_GetMatchMode(pstVdispCh->pstPts);

	if (eMatch == PTS_MATCH_ENABLE) {
		if ((i32Diff >= 270 && i32Diff < ui32FrameDuration / 2 + 100) ||
			(i32Diff < -270 && i32Diff > -(ui32FrameDuration / 2) - 100)) {
			if (pstVdispCh->i32VsyncDiff == 0) {
				pstVdispCh->i32VsyncDiff = i32Diff;
				bNeedShift = TRUE;
			} else if (VDS_ABS(i32Diff - pstVdispCh->i32VsyncDiff) < 270) {
				bNeedShift = TRUE;
			}
		}
		if (bNeedShift == TRUE) {
			pstVdispCh->u32PhaseErrorCnt++;
			if (pstVdispCh->u32PhaseErrorCnt > 10)
				pstVdispCh->i32PhaseShift = -i32Diff;
		} else {
			pstVdispCh->i32VsyncDiff = 0;
			pstVdispCh->u32PhaseErrorCnt = 0;
			pstVdispCh->i32PhaseShift = 0;
		}
	} else if (eMatch == PTS_MATCH_FREERUN_IGNORE_SYNC) {
		pstVdispCh->n_diff_sum++;
		pstVdispCh->diff_sum += i32Diff;

		if (pstVdispCh->n_diff_sum >= 30) {
			diff_avrg = pstVdispCh->diff_sum / pstVdispCh->n_diff_sum;
			log_user2("diff avrg : %d\n", diff_avrg);

			if (diff_avrg < 3000 + ui32FrameDuration / 2 - 600) {
				pstVdispCh->i32PhaseShift =
						3000 + ui32FrameDuration / 2 - 300 - diff_avrg;
				log_user2("make vsync slower -> shift : %d\n",
						  pstVdispCh->i32PhaseShift);
			} else if (diff_avrg > 3000 + ui32FrameDuration / 2) {
				pstVdispCh->i32PhaseShift =
						3000 + ui32FrameDuration / 2 - 300 - diff_avrg;
				log_user2("make vsync faster -> shift : %d\n",
						  pstVdispCh->i32PhaseShift);
			}

			pstVdispCh->n_diff_sum = 0;
			pstVdispCh->diff_sum = 0;
			pstVdispCh->diff_var = 0;
		}
	} else
		pstVdispCh->i32PhaseShift = 0;
}

BOOLEAN _vdisp_gav_set_frame_rate(VDISP_CH_T *pstVdispCh,
								  UINT32 ui32FrameRateRes,
								  UINT32 ui32FrameRateDiv)
{
	if (pstVdispCh == NULL)
		return FALSE;
	if ((pstVdispCh->Gav.u32FrameRateRes != ui32FrameRateRes) ||
		(pstVdispCh->Gav.u32FrameRateDiv != ui32FrameRateDiv)) {
		pstVdispCh->Gav.u32FrameRateRes = ui32FrameRateRes;
		pstVdispCh->Gav.u32FrameRateDiv = ui32FrameRateDiv;
		if (pstVdispCh->Gav.u32FrameRateRes % pstVdispCh->Gav.u32FrameRateDiv !=
			0) {
			// if frame rate is not integer, it is rounded off. (e.g. 23.97 -> 24)
			pstVdispCh->Gav.u32FrameRate =
					(((pstVdispCh->Gav.u32FrameRateRes << 1) /
					  pstVdispCh->Gav.u32FrameRateDiv) +
					 1) >>
					1;
		} else
			pstVdispCh->Gav.u32FrameRate = pstVdispCh->Gav.u32FrameRateRes /
										   pstVdispCh->Gav.u32FrameRateDiv;
		return TRUE;
	}
	return FALSE;
}

BOOLEAN _vdisp_gav_is_need_new_frame(VDISP_CH_T *pstVdispCh)
{
	BOOLEAN ret;
	if (pstVdispCh == NULL)
		return FALSE;

	if (pstVdispCh->Gav.u8CurTickIdx == pstVdispCh->Gav.u8TicksPerFrame) {
		pstVdispCh->Gav.u8CurTickIdx = 0;
		ret = TRUE;
	} else
		ret = FALSE;
	pstVdispCh->Gav.u8CurTickIdx++;
	return ret;
}

UINT32 _vdisp_calc_gcd(UINT32 a, UINT32 b)
{
	while (b != 0) {
		UINT32 r = a % b;
		a = b;
		b = r;
	}
	return a;
}

UINT32 _vdisp_calc_lcm(UINT32 a, UINT32 b)
{
	return a * b / _vdisp_calc_gcd(a, b);
}

UINT32 _vdisp_gav_calc_vsync_rate(void)
{
	UINT8 u8VdispCh;
	UINT32 u32VsyncRate = 0;
	VDISP_CH_T *pstVdispCh;

	// calculate vsync rate
	for (u8VdispCh = 0; u8VdispCh < VDISP_NUM_OF_CH; u8VdispCh++) {
		pstVdispCh = _VDISP_GetHandler(u8VdispCh);
		if (pstVdispCh && (pstVdispCh->Config.u8VSyncCh == GAV_CH_NUM)) {
			// frame rate of first GAV intance is set as it is.
			if (u32VsyncRate == 0)
				u32VsyncRate = pstVdispCh->Gav.u32FrameRate;
			// when frame rate of GAV instance is different from others, LCM of them is set.
			// e.g. LCM(25,30) = 150;
			else if (u32VsyncRate != pstVdispCh->Gav.u32FrameRate)
				u32VsyncRate = _vdisp_calc_lcm(u32VsyncRate,
											   pstVdispCh->Gav.u32FrameRate);
		}
	}
	if (u32VsyncRate == 0)
		return 0;

	if (u32VsyncRate > 600) {
		log_user3("[Vdisp %d] vsync rate is %d, set to 600\n", u8VdispCh,
				  u32VsyncRate);
		u32VsyncRate = 600;
	}

	// set number of vsync interrupt per frame w/ vsync rate
	for (u8VdispCh = 0; u8VdispCh < VDISP_NUM_OF_CH; u8VdispCh++) {
		pstVdispCh = _VDISP_GetHandler(u8VdispCh);
		if (pstVdispCh && (pstVdispCh->Config.u8VSyncCh == GAV_CH_NUM))
			pstVdispCh->Gav.u8TicksPerFrame = pstVdispCh->Gav.u8CurTickIdx =
					u32VsyncRate / pstVdispCh->Gav.u32FrameRate;
	}
	return u32VsyncRate;
}

BOOLEAN _vdisp_getnewframe(VDISP_CH_T *pstVdispCh, S_DISPQ_BUF_T *pstNextFrame,
						   UINT32 u32STC)
{
	BOOLEAN bRet;
	PTS_MATCH_E eMatch = STC_PTS_NONE;
	BOOLEAN bInterlaced, bGotNewFrame = FALSE;
	BOOLEAN bValFrame2Clear = FALSE;
	S_DISPQ_BUF_T stDqFrame2Clear;
	UINT8 u8VdispCh;
	SYNC_FRAME_T *pstSyncFrame;

	if (pstVdispCh == NULL)
		return FALSE;

	u8VdispCh = pstVdispCh->u8VdispCh;
	pstSyncFrame = &pstVdispCh->stSyncFrame;
re_pop:
	if (pstSyncFrame->eState == SYNC_FRM_INVALID) {
		bRet = _VDISP_Q_Pop(u8VdispCh, &pstSyncFrame->stDqFrame);
		if (bRet) {
			UINT32 u32QLen = DISP_Q_NumActive(u8VdispCh);
			pstVdispCh->ui32EmptyCnt = 0;

			PTS_NotiCurQlen(pstVdispCh->pstPts, u32QLen + 1);

			if (_vdisp_checkframe(pstVdispCh, &pstSyncFrame->stDqFrame) ==
				FALSE)
				goto re_pop;

			pstSyncFrame->stDqFrame.ui32DispResult = DISP_RESULT_DISCARD;
			pstSyncFrame->eState = SYNC_FRM_READY;
		} else {
			PTS_NotiCurQlen(pstVdispCh->pstPts, 0);
			if (!((pstVdispCh->ui32EmptyCnt++) % 60))
				log_info("[Vdisp%d] DispQ empty\n", u8VdispCh);
		}
	}
	// frame ready(frame rate set done)
	if (pstSyncFrame->eState == SYNC_FRM_READY) {
		// for non-ref B frame skip
		PTS_SetSkipMode(u8VdispCh, pstSyncFrame->stDqFrame.bVariableFrameRate);
		// Check valid of base time
		// This case is vdisp instance is opened,
		// and frame is putted in DQ,
		// but base time is not setted yet.
		// or live DTV case.
		if (pstSyncFrame->stDqFrame.ui32BT == 0xFFFFFFFF &&
			pstSyncFrame->stDqFrame.ui32BP == 0xFFFFFFFF) {
			PTS_Set_BaseTime(pstVdispCh->pstPts, pstVdispCh->ui32BT,
							 pstVdispCh->ui32BP);
		} else {
			// Set Base Time, Base PTS to PTS module before match check
			PTS_Set_BaseTime(pstVdispCh->pstPts, pstSyncFrame->stDqFrame.ui32BT,
							 pstSyncFrame->stDqFrame.ui32BP);
		}
		// FREERUN Setting condition
		// set freerun if frame is putted in Dq before setbasetime(pre-roll frame)
		if (pstSyncFrame->stDqFrame.bFreerun == TRUE) {
			eMatch = STC_PTS_FREERUN;
		} else {
			eMatch = PTS_MatchCheck(pstVdispCh->pstPts, pstSyncFrame->u32PTS,
									u32STC, pstVdispCh->u32PrePts);
		}
		if (pstVdispCh->Status.fpStatus)
			pstVdispCh->Status.fpStatus(
					u8VdispCh, VDISP_ST_SYNC_DIFF,
					(ULONG)(PTS_GetDiff(pstVdispCh->pstPts) / 90));

		// 1) If DSC Null frame, we dont have to check STC/PTS match.
		if (pstSyncFrame->stDqFrame.ui32Y_FrameBaseAddr == 0xFFFFFFFF) {
			eMatch = STC_PTS_MATCHED;
		}
		// 2) In case of NO-PCR Live stream, display as freerun. and consider no gstc case also (fpga)
		if (pstVdispCh->bNoPCR) {
			eMatch = STC_PTS_FREERUN;
		}
		// 3) For Debugging, we set display mode to FREERUN
		if (gDbgSetFreerunDisplay) {
			eMatch = STC_PTS_FREERUN;
		}

		if (eMatch == STC_PTS_MATCHED || eMatch == STC_PTS_FREERUN) {
			// Display matched frame
			pstSyncFrame->eState = SYNC_FRM_INVALID;
			pstVdispCh->u32PrePts = pstSyncFrame->u32PTS;
			pstVdispCh->u32PreOrgPts = pstSyncFrame->stDqFrame.ui32PTS;
			pstVdispCh->u32PreDispPeriod =
					pstSyncFrame->stDqFrame.ui32DisplayPeriod;

			*pstNextFrame = pstSyncFrame->stDqFrame;
			pstNextFrame->ui32PTS = pstSyncFrame->u32PTS;
			if (eMatch == STC_PTS_FREERUN) {
				pstNextFrame->ui32DispResult = DISP_RESULT_FREERUN;
				/* In case of pre-roll data, disp_result is setted to SUCCESS */
				if (pstSyncFrame->stDqFrame.bFreerun == TRUE)
					pstNextFrame->ui32DispResult = DISP_RESULT_SUCCESS;
			} else if (eMatch == STC_PTS_MATCHED) {
				// save disp result in case of STC/PTS match.
				pstNextFrame->ui32DispResult = DISP_RESULT_SUCCESS;
			}
			bGotNewFrame = TRUE;
		} else if (eMatch == STC_PTS_DISCARD) {
			if (bValFrame2Clear) {
				// discard DqFrame2clear previously set
				log_info("[Vdisp%d] Discard -> clear frame #%d\n", u8VdispCh,
						 stDqFrame2Clear.ui32FrameIdx);
				_VDISP_ClearFrame(pstVdispCh, &stDqFrame2Clear);
			}

			// Don't discard right now...
			pstSyncFrame->eState = SYNC_FRM_INVALID;
			pstVdispCh->u32PrePts = pstSyncFrame->u32PTS;
			pstVdispCh->u32PreOrgPts = pstSyncFrame->stDqFrame.ui32PTS;
			pstVdispCh->u32PreDispPeriod =
					pstSyncFrame->stDqFrame.ui32DisplayPeriod;

			stDqFrame2Clear = pstSyncFrame->stDqFrame;
			stDqFrame2Clear.ui32PTS = pstSyncFrame->u32PTS;
			bValFrame2Clear = TRUE;

			goto re_pop;
		}
	}

	// Clear frame if need
	if (bValFrame2Clear) {
		if (bGotNewFrame) {
			// discard
			log_info("[Vdisp%d] Discard -> clear frame #%d\n", u8VdispCh,
					 stDqFrame2Clear.ui32FrameIdx);
			_VDISP_ClearFrame(pstVdispCh, &stDqFrame2Clear);
		} else {
			// revival pre-discarded frame
			bGotNewFrame = TRUE;
			*pstNextFrame = stDqFrame2Clear;
			bValFrame2Clear = FALSE;
		}
	}

	// when new frame turned to be activated
	if (bGotNewFrame) {
		log_user1("[Vdisp%d] Pop Idx_%2d  bValClr %d  Match %d\n", u8VdispCh,
				  pstNextFrame->ui32FrameIdx, bValFrame2Clear, eMatch);
		if (pstVdispCh->Config.u8VSyncCh != GAV_CH_NUM) {
			UINT32 rate_res;

			bInterlaced = _vdisp_isinterlacedframe(pstNextFrame);

			VRATE_GetResDiv(u8VdispCh, &(pstNextFrame->ui32FrameRateRes),
							&(pstNextFrame->ui32FrameRateDiv));

			_vdisp_vsync_adjust(pstVdispCh, u8VdispCh, pstSyncFrame->u32PTS);
			// Set dpb map mode and set next vsync field must be pair.
			VSYNC_SetDpbMapMode(pstVdispCh->Config.u8VSyncCh,
								pstNextFrame->ui32DpbMapMode);

			if (pstNextFrame->ui32NumRemainingVsync) {
				rate_res = pstNextFrame->ui32FrameRateRes *
						   pstNextFrame->ui32NumRemainingVsync;
				DE_IF_SetMultiVencMode(u8VdispCh, TRUE);
			} else {
				rate_res = pstNextFrame->ui32FrameRateRes;
				DE_IF_SetMultiVencMode(u8VdispCh, FALSE);
			}

			VSync_SetNextVsyncField(pstVdispCh->Config.u8VSyncCh, rate_res,
									pstNextFrame->ui32FrameRateDiv,
									bInterlaced);
		}
	}

	return bGotNewFrame;
}

void _vdisp_freeze(UINT8 u8VdispCh, BOOLEAN bOnOff)
{
	VDISP_CMD_T stCmd = {
		0,
	};

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] %s\n", u8VdispCh, __FUNCTION__);
		return;
	}
	stCmd.eCmdType = VDISP_CMD_FREEZE;
	stCmd.u32Param = (UINT32)bOnOff;
	VDISP_PutCmdQ(u8VdispCh, &stCmd);
}

BOOLEAN _vdisp_setnewframe(VDISP_CH_T *pstVdispCh, S_DISPQ_BUF_T *pstDqFrame)
{
	UINT8 u8VdispCh;
	BOOLEAN bSet;
	SINT32 si32Diff;

	if (!pstDqFrame || !pstVdispCh)
		return FALSE;

	if (pstVdispCh->State == VDISP_PLAY || pstVdispCh->State == VDISP_PAUSE) {
	} else
		return FALSE;

	u8VdispCh = pstVdispCh->u8VdispCh;
	// freeze action
	if (pstVdispCh->Status.bFreeze) {
		_VDISP_ClearFrame(pstVdispCh, pstDqFrame);
		return TRUE;
	}
	// check target pts & freeze
	if (pstVdispCh->freeze_target_pts.freeze_type == VDISP_FREEZE_PTS) {
		si32Diff =
				pstVdispCh->freeze_target_pts.target_pts - pstDqFrame->ui32PTS;
		if (si32Diff <= 0) {
			_vdisp_freeze(u8VdispCh, FREEZE_ON);
		}
	}

	log_user2(
			"Frame2Disp STC %d Vdisp%d Idx_%2d  Rate %d/%d DTS %5u PTS %5u Dispi %d\n",
			_vdisp_getstc(u8VdispCh), u8VdispCh, pstDqFrame->ui32FrameIdx,
			pstDqFrame->ui32FrameRateRes, pstDqFrame->ui32FrameRateDiv,
			pstDqFrame->ui32DTS, pstDqFrame->ui32PTS,
			pstDqFrame->ui32DisplayInfo);

	bSet = DE_IF_SetNewFrame(pstVdispCh->Config.ui8DeIfCh, pstDqFrame);
	if (bSet) {
		pstVdispCh->stCurFrame = *pstDqFrame;
		pstVdispCh->bValidCurFrame = TRUE;

		if (gDbgVsyncShift) {
			pstVdispCh->i32PhaseShift = gDbgVsyncShift;
			gDbgVsyncShift = 0;
		}

		if (pstVdispCh->i32PhaseShift) {
			VSync_SetPhaseShift(pstVdispCh->Config.u8VSyncCh,
								pstVdispCh->i32PhaseShift);
			pstVdispCh->u32PhaseErrorCnt = 0;
			pstVdispCh->i32PhaseShift = 0;
		}
	}

	return bSet;
}

void _vdisp_de_if_updatedisplay(UINT8 u8VdispCh, UINT8 ui8DeIfCh)
{
	VDISP_CH_T *pstVdispCh;
	pstVdispCh = _VDISP_GetHandler(u8VdispCh);

	if (pstVdispCh == NULL) {
		log_error("[Vdisp%d][Err] Fail get handler %s\n", u8VdispCh,
				  __FUNCTION__);
		return;
	}

	switch (pstVdispCh->State) {
	case VDISP_PAUSE:
	case VDISP_PLAY:
		DE_IF_UpdateDisplay(ui8DeIfCh);
		break;
	case VDISP_NULL:
	default:
		break;
	}

	return;
}

/* Call in VDISP_Close and VDISP_AllocChannel(for memory free) */
void _vdisp_freechannel(UINT8 ui8VdsInstCh)
{
	VDISP_CH_T *pstVdispCh;

	pstVdispCh = _VDISP_GetHandler(ui8VdsInstCh);
	if (pstVdispCh) {
		kfree(pstVdispCh);
	} else {
		log_error("[VDISP%d][ERR] Already Null VDISP Inst!!\n", ui8VdsInstCh);
	}
	gpstVdisp[ui8VdsInstCh] = NULL;
}

/* Call in VDISP_Open */
VDISP_CH_T *_vdisp_allocchannel(UINT8 ui8VdsInstCh)
{
	VDISP_CH_T *pstVdispCh;

	// if possible, use eOutput No. as VDISP channel No. for convenience
	if (ui8VdsInstCh < VDISP_NUM_OF_CH) {
		if (gpstVdisp[ui8VdsInstCh] == NULL) {
			/* Alloc vdisp struct */
			gpstVdisp[ui8VdsInstCh] = kzalloc(sizeof(VDISP_CH_T), GFP_KERNEL);
			if (gpstVdisp[ui8VdsInstCh] != NULL) {
				pstVdispCh = gpstVdisp[ui8VdsInstCh];
				pstVdispCh->stLock = __SPIN_LOCK_UNLOCKED(pstVdispCh->stLock);
				spin_lock_init(&pstVdispCh->extra_data_list_lock);
				/* initialize vdisp intance struct */
				_vdisp_initinstance(ui8VdsInstCh);
				pstVdispCh->State = VDISP_PLAY;

				return pstVdispCh;
			} else {
				log_error("[Vdisp%d][ERR] kzalloc FAIL!!\n", ui8VdsInstCh);
				return NULL;
			}
		} else {
			log_error("[Vdisp%d][ERR] Already alloc vdisp Ch\n", ui8VdsInstCh);
			return NULL;
		}
	}

	return NULL;
}

/* Search valid vdisp instance from vsync interrupt */
UINT8 _vdisp_search_inst_from_vsyncsrc(UINT8 u8VsyncCh)
{
	UINT8 ui8ValidCh;
	VDISP_CH_T *pstVdispCh;

	for (ui8ValidCh = 0; ui8ValidCh < VDISP_NUM_OF_CH; ui8ValidCh++) {
		pstVdispCh = _VDISP_GetHandler(ui8ValidCh);
		if (pstVdispCh) {
			if (pstVdispCh->Config.u8VSyncCh == u8VsyncCh) {
				return ui8ValidCh;
			}
		}
	}

	return INVALID_CH;
}

void _vdisp_reset_handler(VDISP_CH_T *pstVdispCh)
{
	pstVdispCh->stSyncFrame.eState = SYNC_FRM_INVALID;
	pstVdispCh->u32PrePts = 0xFFFFFFFF;
	pstVdispCh->u32PreOrgPts = 0xFFFFFFFF;
	pstVdispCh->u32PreDispPeriod = 0;
	pstVdispCh->bValidCurFrame = FALSE;
	pstVdispCh->bValidNextFrame = FALSE;
	pstVdispCh->u32PhaseErrorCnt = 0;
	pstVdispCh->i32PhaseShift = 0;
	pstVdispCh->i32VsyncDiff = 0;
	pstVdispCh->dq_enq_cnt = 0;
	pstVdispCh->is_film_mode = FALSE;
	pstVdispCh->film_mode_cnt = 0;
	pstVdispCh->n_diff_sum = 0;
	pstVdispCh->diff_sum = 0;
	pstVdispCh->diff_var = 0;
	pstVdispCh->Status.bFreeze = FALSE;
	pstVdispCh->lt_rate = 0;
	pstVdispCh->lt_rate_cnt = -5;
	pstVdispCh->lt_rate_strat = 0;

	return;
}

static void _free_extra_data(UINT8 u8VdispCh)
{
	VDISP_CH_T *pstVdispCh;

	pstVdispCh = _VDISP_GetHandler(u8VdispCh);
	if (pstVdispCh == NULL) {
		log_error("[Vdisp%d][Err] Channel Number\n", u8VdispCh);
		return;
	}

	while (1) {
		struct list_head *next;
		struct hma_vdec_pool *entry = NULL;
		unsigned long flag;

		//check list empty
		spin_lock_irqsave(&pstVdispCh->extra_data_list_lock, flag);
		if (list_empty(&pstVdispCh->hma_vdec_pool_list)) {
			spin_unlock_irqrestore(&pstVdispCh->extra_data_list_lock, flag);
			break;
			;
		}
		next = pstVdispCh->hma_vdec_pool_list.next;
		entry = list_entry(next, struct hma_vdec_pool, node);
		list_del(&entry->node);
		spin_unlock_irqrestore(&pstVdispCh->extra_data_list_lock, flag);

		log_trace("free extra %p, %pap\n", entry, &(entry->phys_addr));

		if (entry->phys_addr) {
			vdec_unmap(entry->virt_addr);
			vdec_free_pool("vdec", entry->phys_addr);
			entry->phys_addr = 0;
		}
		kfree(entry);
	}
}

static phys_addr_t _vdisp_write_extra_data(UINT8 u8VdispCh,
										   frame_extra_info_t *pstExtraData)
{
	VDISP_CH_T *pstVdispCh;
	struct ai_pic_qual_info ai_pic_qual;
	struct list_head *now, *q;
	struct extra_data_addr *find = NULL;
	phys_addr_t physical_addr = 0;
	unsigned long flag;
	int i;
	struct extra_data stExtra_data;

	pstVdispCh = _VDISP_GetHandler(u8VdispCh);
	if (pstVdispCh == NULL) {
		log_error("[Vdisp%d][Err] Channel Number\n", u8VdispCh);
		return 0;
	}

	/* store extra data info in struct */
	memset(&ai_pic_qual, 0, sizeof(ai_pic_qual));
	ai_pic_qual.CodecType = pstExtraData->codec_type;
	ai_pic_qual.PictureType = pstExtraData->pic_type;
	ai_pic_qual.AuDataSize = pstExtraData->consumed_au_size;
	if (pstExtraData->qp < 0)
		pstExtraData->qp = 0;
	ai_pic_qual.Qp = pstExtraData->qp;

	/* Find unused list */
	spin_lock_irqsave(&pstVdispCh->extra_data_list_lock, flag);
	// 1) loop for HMA pool
	list_for_each_safe (now, q, &pstVdispCh->hma_vdec_pool_list) {
		struct hma_vdec_pool *pool = NULL;
		pool = list_entry(now, struct hma_vdec_pool, node);
		// 2) loop for extra data list
		for (i = 0; i < NUM_OF_EXTR_ARRAY; i++) {
			if (!(pool->extra_array[i].bUsed)) {
				pool->extra_array[i].bUsed = TRUE;
				find = &(pool->extra_array[i]);
				log_trace("find unused extra_array[%d] virt %p, phys %pap\n", i,
						  pool->extra_array[i].virt_extra_addr,
						  &(pool->extra_array[i].phys_extra_addr));
				break;
			}
		}
		// for exit loop
		if (find && find->bUsed)
			break;
	}
	spin_unlock_irqrestore(&pstVdispCh->extra_data_list_lock, flag);

	/* generate new list of extra data.*/
	if (!find) {
		struct hma_vdec_pool *new;

		new = kcalloc(sizeof(struct hma_vdec_pool), 1, GFP_ATOMIC);
		if (!new) {
			log_error("no memory\n");
			return 0;
		}
		physical_addr = vdec_alloc_pool("vdec", MEM_SIZE_4KB, 1 << 12, "extr");
		if (!physical_addr) {
			kfree(new);
			log_error("no vdec memory\n");
			return 0;
		}
		new->phys_addr = physical_addr;
		new->virt_addr =
				(unsigned int *)vdec_remap(physical_addr, MEM_SIZE_4KB);
		// Initialize extra data addr array.
		for (i = 0; i < NUM_OF_EXTR_ARRAY; i++) {
			new->extra_array[i].phys_extra_addr =
					new->phys_addr + (MEM_SIZE_OF_ONE_EXTRDATA * i);
			new->extra_array[i].virt_extra_addr =
					new->virt_addr +
					((MEM_SIZE_OF_ONE_EXTRDATA * i) / sizeof(unsigned int));
			new->extra_array[i].bUsed = FALSE;
			log_trace("new->extra_array[%d] phys %pap, virt %p used %d\n", i,
					  &(new->extra_array[i].phys_extra_addr),
					  new->extra_array[i].virt_extra_addr,
					  new->extra_array[i].bUsed);
		}

		spin_lock_irqsave(&pstVdispCh->extra_data_list_lock, flag);
		list_add(&new->node, &pstVdispCh->hma_vdec_pool_list);
		find = &(new->extra_array[0]);
		find->bUsed = TRUE;
		spin_unlock_irqrestore(&pstVdispCh->extra_data_list_lock, flag);

		log_trace("Add new hma pool %p(phys %pap)\n", new->virt_addr,
				  &(new->phys_addr));
	}

	/* write extra data in DDR */
	{
		unsigned char *ptr = 0;
		// type, size
		stExtra_data.ai_type_size.type = extra_data_type_ai_picture_quality;
		stExtra_data.ai_type_size.size =
				sizeof(struct ai_pic_qual_info); // 16bytes.
		// ai pic info
		stExtra_data.ai_info = ai_pic_qual;
		// end type, size
		stExtra_data.end_type_size.type = extra_data_type_end;
		stExtra_data.end_type_size.size = 0;

		ptr = (unsigned char *)find->virt_extra_addr;
		// memcpy extra data in DDR
		memcpy(ptr, &stExtra_data, MEM_SIZE_OF_ONE_EXTRDATA);
	}

	return (find->phys_extra_addr);
}

BOOLEAN _VDISP_Q_Pop(UINT8 u8VdispCh, S_DISPQ_BUF_T *pstDqFrame)
{
	VDISP_CH_T *pstVdispCh;
	UINT32 u32Temp;
	BOOLEAN ret;
	BOOLEAN ret3;
	UINT32 ui32RefDispInfo;

	pstVdispCh = _VDISP_GetHandler(u8VdispCh);
	if (pstVdispCh == NULL) {
		log_error("[Vdisp%d][Err] Channel Number\n", u8VdispCh);
		return FALSE;
	}
	if (DISP_Q_NumActive((int)u8VdispCh) == 0) {
		log_info("[VDISP%d]display q check before pop: EMPTY\n", u8VdispCh);
		DE_IF_SetUnderrun(u8VdispCh, 1);
	} else
		DE_IF_SetUnderrun(u8VdispCh, 0);

	ret = DISP_Q_Pop((int)u8VdispCh, pstDqFrame);
	if (ret) {
		// If DSC fake frame is not pushed in dq,
		// when we pop previous frame of fake frame.
		// In this case, we need check DSC fake frame in pop timming.
		if (pstDqFrame->ui32Y_FrameBaseAddr == 0x1) {
			//Clear current and clear buffer frames
			DE_IF_DSC_Clear(u8VdispCh);
			log_info("[VDISP %d] Clear fake frame Idx_%2d in Pop timming\n",
					 u8VdispCh, pstDqFrame->ui32FrameIdx);
			pstDqFrame->ui32DispResult = DISP_RESULT_SUCCESS;
			_VDISP_ClearFrame(pstVdispCh, pstDqFrame);

			return FALSE;
		}
		// for extract debugging info
		u32Temp = pstDqFrame->ui32DisplayPeriod;
		pstDqFrame->ui32DisplayPeriod = u32Temp & ((1 << 3) - 1);
		pstDqFrame->ui32FrameIdx = u32Temp >> 3;

		if ((pstVdispCh->disp_mode & VDISP_MODE_HFR_INTERNAL) &&
			(pstVdispCh->disp_mode & VDISP_MODE_LOW_DELAY)) {
			pstDqFrame->bDirectMediaOnlyFlag = TRUE;
		} else {
			pstDqFrame->bDirectMediaOnlyFlag = FALSE;
		}
		/* Flush information */
		pstDqFrame->bFlush = pstVdispCh->bFlushState;
		if (pstVdispCh->bFlushState == TRUE)
			pstVdispCh->bFlushState = FALSE;

		/* reference one frame early for setting
		de_ipc register information(interaced/progressive) */
		ret3 = DISP_Q_Ref((int)u8VdispCh, &(pstVdispCh->stRefFrame));
		if (ret3) {
			log_user2("[Vdisp%d]Success referencing one frame\n", u8VdispCh);
			/* display info reference */
			ui32RefDispInfo = pstVdispCh->stRefFrame.ui32DisplayInfo;
			switch (ui32RefDispInfo) {
			case 1:
			case 2:
				ui32RefDispInfo = 1; //interaced
				break;
			case 3:
				ui32RefDispInfo = 2; //progressive
				break;
			default:
				ui32RefDispInfo = 0;
				break;
			}
			if (pstVdispCh->ui32PrevDispInfo !=
				ui32RefDispInfo) { /* First time or dispinfo is changed */
				log_user2("[Vdisp%d] Change Display mode %d -> %d\n", u8VdispCh,
						  pstVdispCh->ui32PrevDispInfo, ui32RefDispInfo);
				pstVdispCh->ui32PrevDispInfo = ui32RefDispInfo;
				/* In case of pre-roll frame, actually dispmode is changed from
				   initial-value to first-value. so this is not change of dispmode */
				if (!pstDqFrame->bFreerun) {
					pstDqFrame->bChangeDispMode = TRUE;
				}
			} else {
				log_user2("[Vdisp%d] No Change Display mode %d -> %d\n",
						  u8VdispCh, pstVdispCh->ui32PrevDispInfo,
						  ui32RefDispInfo);
				pstDqFrame->bChangeDispMode = FALSE;
			}
			/* save next pts info */
			pstDqFrame->ui32NextPTS = pstVdispCh->stRefFrame.ui32PTS;
			/* save next frame size info */
			pstDqFrame->ui32NextPicWidth = pstVdispCh->stRefFrame.ui32PicWidth;
			pstDqFrame->ui32NextPicHeight =
					pstVdispCh->stRefFrame.ui32PicHeight;
			pstDqFrame->ui32Next_H_Offset = pstVdispCh->stRefFrame.ui32H_Offset;
			pstDqFrame->ui32Next_V_Offset = pstVdispCh->stRefFrame.ui32V_Offset;
		} else {
			log_user2("[Vdisp%d] There is no Reference frame\n", u8VdispCh);
			pstDqFrame->bChangeDispMode = FALSE;
			/* save 0x0 in case of no ref frame */
			pstDqFrame->ui32NextPTS = 0x0;
			pstDqFrame->ui32NextPicWidth = 0x0;
			pstDqFrame->ui32NextPicHeight = 0x0;
			pstDqFrame->ui32Next_H_Offset = 0x0;
			pstDqFrame->ui32Next_V_Offset = 0x0;
		}

		log_user1(
				"[Vdisp%d] Pop Y:(0x%07x), C:(0x%07x) Idx_%2d  Rate %d/%d PTS %5u%s STC %5u Qlen %d "
				"Dispi %d/%d MT%d bufT %d pre-roll %d BT %u BP %u bskip %d\n",
				u8VdispCh, pstDqFrame->ui32Y_FrameBaseAddr,
				pstDqFrame->ui32C_FrameBaseAddr, pstDqFrame->ui32FrameIdx,
				pstDqFrame->ui32FrameRateRes, pstDqFrame->ui32FrameRateDiv,
				pstDqFrame->ui32PTS, pstDqFrame->bDiscont ? " Discont." : "",
				_vdisp_getstc(u8VdispCh), DISP_Q_NumActive((int)u8VdispCh),
				pstDqFrame->ui32DisplayInfo, pstDqFrame->ui32DisplayPeriod,
				pstDqFrame->ui32DpbMapMode,
				TOP_HAL_GetGSTCC() - pstDqFrame->enq_gstc, pstDqFrame->bFreerun,
				pstDqFrame->ui32BT, pstDqFrame->ui32BP,
				pstDqFrame->bVariableFrameRate);
		pstVdispCh->ui32UnderrunCnt = 0;
		pstVdispCh->ui32UnderrunCntThold = 0;
	} else {
		pstVdispCh->ui32UnderrunCntThold =
				VRATE_GetFrameRateMultipleNum(u8VdispCh);
		pstVdispCh->ui32UnderrunCnt++;

		if (pstVdispCh->Status.fpStatus &&
			(pstVdispCh->ui32UnderrunCnt >= pstVdispCh->ui32UnderrunCntThold) &&
			!(pstVdispCh->disp_mode & VDISP_MODE_LOW_DELAY)) {
			pstVdispCh->Status.fpStatus(u8VdispCh, VDISP_ST_EMPTY, 0);
		}
	}

	return ret;
}

VDISP_CH_T *_VDISP_GetHandler(UINT8 u8VdispCh)
{
	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] Channel Number\n", u8VdispCh);
		return NULL;
	}

	return gpstVdisp[u8VdispCh];
}

void _VDISP_ClearFrame(VDISP_CH_T *pstVdispCh, DISPQ_FRM_T *buffer)
{
	struct list_head *now = NULL, *next = NULL;
	unsigned long flag;
	int cnt;
	BOOLEAN bFind = FALSE;

	if (pstVdispCh->State == VDISP_NULL) {
		log_warning("VDISP %d: Clear fail, state is NULL\n",
					pstVdispCh->u8VdispCh);
		return;
	}

	VRATE_GetResDiv(pstVdispCh->u8VdispCh, &(buffer->ui32FrameRateRes),
					&(buffer->ui32FrameRateDiv));

	log_user1(
			"Vdisp:%d Push ClrQ Idx_%2d(0x%x) FrameRate(%d/%d) disp_result %d\n",
			pstVdispCh->u8VdispCh, buffer->ui32FrameIdx,
			buffer->ui32Y_FrameBaseAddr, buffer->ui32FrameRateRes,
			buffer->ui32FrameRateDiv, buffer->ui32DispResult);

	/* For Marking unused extra data address list */
	spin_lock_irqsave(&pstVdispCh->extra_data_list_lock, flag);
	// 1) loop for HMA pool
	list_for_each_safe (now, next, &pstVdispCh->hma_vdec_pool_list) {
		struct hma_vdec_pool *entry = NULL;
		entry = list_entry(now, struct hma_vdec_pool, node);
		// 2) loop for extra data list
		for (cnt = 0; cnt < NUM_OF_EXTR_ARRAY; cnt++) {
			if ((entry->extra_array[cnt].bUsed) &&
				(entry->extra_array[cnt].phys_extra_addr ==
				 buffer->ui32AddrExtra)) {
				entry->extra_array[cnt].bUsed = FALSE;
				log_trace("Mark unused extra addr node (phys %pap)\n",
						  &(entry->extra_array[cnt].phys_extra_addr));
				bFind = TRUE;
				break;
			}
		}
		// for exit loop
		if (bFind)
			break;
	}
	spin_unlock_irqrestore(&pstVdispCh->extra_data_list_lock, flag);
	/* call clear callback function */
	if (buffer->displayed_callback)
		buffer->displayed_callback(buffer->displayed_callback_arg, buffer);

	return;
}

// flush all frames
void _VDISP_FlushFrames(VDISP_CH_T *pstVdispCh)
{
	S_DISPQ_BUF_T sPopDisBuf;
	UINT8 u8VdispCh = pstVdispCh->u8VdispCh;

	log_info("[VDISP%d] Flush: Occupancy: %d\n", u8VdispCh,
			 DISP_Q_NumActive(u8VdispCh));

	while (_VDISP_Q_Pop(u8VdispCh, &sPopDisBuf) == TRUE) {
		sPopDisBuf.ui32FrameIdx = sPopDisBuf.ui32DisplayPeriod >> 3;
		/* Flush is normal case when seek or close timming, so we notify to SUCCESS */
		sPopDisBuf.ui32DispResult = DISP_RESULT_SUCCESS;
		_VDISP_ClearFrame(pstVdispCh, &sPopDisBuf);
	}
	pstVdispCh->bFlushState = TRUE;
}

// flush frames only having different flush age
void _VDISP_FlushAgedFrames(VDISP_CH_T *pstVdispCh)
{
	S_DISPQ_BUF_T sPopDisBuf;
	UINT8 u8VdispCh = pstVdispCh->u8VdispCh;

	log_info("[VDISP%d] Flush: Occupancy: %d\n", u8VdispCh,
			 DISP_Q_NumActive(u8VdispCh));
	while (DISP_Q_Ref((int)u8VdispCh, &sPopDisBuf) == TRUE &&
		   sPopDisBuf.ui32FlushAge != pstVdispCh->ui32FlushAge) {
		_VDISP_Q_Pop(u8VdispCh, &sPopDisBuf);
		sPopDisBuf.ui32FrameIdx = sPopDisBuf.ui32DisplayPeriod >> 3;
		/* Flush is normal case when seek or close timming, so we notify to SUCCESS */
		sPopDisBuf.ui32DispResult = DISP_RESULT_SUCCESS;
		_VDISP_ClearFrame(pstVdispCh, &sPopDisBuf);
		pstVdispCh->bFlushState = TRUE;
	}
}

void _VDISP_DispDone_Callback(void *priv, S_DISPQ_BUF_T *pstClrFrm)
{
	VDISP_CH_T *pstVdispCh = (VDISP_CH_T *)priv;
	DISPQ_FRM_T stFrm;

	// becareful race condition with close syscall
	if (pstClrFrm == NULL) {
		pstClrFrm = &stFrm;
	}
	if (pstClrFrm != NULL)
		_VDISP_ClearFrame(pstVdispCh, pstClrFrm);
}

// Get new, lipsync check.
void _VDISP_VVsyncCallback(UINT8 u8VsyncCh)
{
	VDISP_CH_T *pstVdispCh = NULL;
	UINT8 u8VdispCh = 0;
	BOOLEAN bReqNewFrame = FALSE;
	BOOLEAN ret;
	S_DISPQ_BUF_T stRefDqFrm;

	if (u8VsyncCh != GAV_CH_NUM) {
		u8VdispCh = _vdisp_search_inst_from_vsyncsrc(u8VsyncCh);
		if (u8VdispCh == INVALID_CH) {
			log_user3("[Vdisp %d]CANNOT FIND VALID VDISP_INST !!\n", u8VdispCh);
			return;
		}
		pstVdispCh = _VDISP_GetHandler(u8VdispCh);
		if (pstVdispCh == NULL) {
			log_error("[Vdisp%d][Err] Fail get handler\n", u8VdispCh);
			return;
		}
		if (pstVdispCh->State == VDISP_CLOSE) {
			log_noti("[Vdisp%d]Closing vdisp get interrupt\n", u8VdispCh);
			return;
		}

		/* Run Cmd */
		VDISP_RunCmd(u8VdispCh);

		/* Save stc information when vsync interrupt is occured */
		pstVdispCh->u32CurStc = _vdisp_getstc(u8VdispCh);
		_vdisp_check_stc(u8VdispCh);

		// Reference frame for checking
		ret = DISP_Q_Ref((int)u8VdispCh, &(stRefDqFrm));
		/* When State is not PLAY, we skip Getnew, Setnew */
		if (pstVdispCh->State != VDISP_PLAY) {
			/* check pre-roll frame */
			if (ret && stRefDqFrm.bFreerun) {
				log_noti("[Vdisp%d] Display preroll in pause state\n",
						 u8VdispCh);
			} else {
				if (!((pstVdispCh->ui32DbgCnt++) % 100)) {
					log_info("[Vdisp %d] Current State Pause...\n", u8VdispCh);
				}
				return;
			}
		} else {
			pstVdispCh->ui32DbgCnt = 0;
		}
		// Check is need new frame
		bReqNewFrame = DE_IF_IsNeedNewFrame(pstVdispCh->Config.ui8DeIfCh);
		if ((bReqNewFrame == TRUE) &&
			!(pstVdispCh->bValidNextFrame)) { // Get New next frame
			pstVdispCh->bValidNextFrame =
					_vdisp_getnewframe(pstVdispCh, &pstVdispCh->stNextFrame,
									   pstVdispCh->u32CurStc);
		}
	} else // For Generic AV.
	{
		BOOLEAN bFrameRateUpdated = FALSE;
		for (u8VdispCh = 0; u8VdispCh < VDISP_NUM_OF_CH; u8VdispCh++) {
			pstVdispCh = _VDISP_GetHandler(u8VdispCh);
			if (pstVdispCh && (pstVdispCh->Config.u8VSyncCh == u8VsyncCh)) {
				if (pstVdispCh->State == VDISP_CLOSE) {
					log_noti("[Vdisp%d]Closing vdisp get interrupt\n", u8VdispCh);
					continue;
				}
				/* Run Cmd */
				VDISP_RunCmd(u8VdispCh);
				if (pstVdispCh->State != VDISP_PLAY) {
					static UINT32 u32DbgCnt = 0;
					BOOLEAN ret;
					S_DISPQ_BUF_T pstRefDqFrm;

					ret = DISP_Q_Ref((int)u8VdispCh, &(pstRefDqFrm));
					/* check pre-roll frame */
					if (ret && pstRefDqFrm.bFreerun) {
						log_noti("[Vdisp%d] Display preroll in pause state\n",
								 u8VdispCh);
					} else {
						if (!((u32DbgCnt++) % 100)) {
							log_info("[Vdisp %d] Current State Pause...\n",
									 u8VdispCh);
						}
						continue;
					}
				}
				// 1) Get New frame
				if (!(pstVdispCh->bValidNextFrame) &&
					DE_IF_IsNeedNewFrame(pstVdispCh->Config.ui8DeIfCh) &&
					_vdisp_gav_is_need_new_frame(pstVdispCh)) {
					/* Save stc information when vsync interrupt is occured */
					pstVdispCh->u32CurStc = _vdisp_getstc(u8VdispCh);
					_vdisp_check_stc(u8VdispCh);
					pstVdispCh->bValidNextFrame =
							_vdisp_getnewframe(pstVdispCh,
											   &pstVdispCh->stNextFrame,
											   pstVdispCh->u32CurStc);
					if (pstVdispCh->stSyncFrame.eState == SYNC_FRM_READY ||
						pstVdispCh->bValidNextFrame) {
						UINT32 u32FrameRateRes, u32FrameRateDiv;
						VRATE_GetResDiv(u8VdispCh, &u32FrameRateRes,
										&u32FrameRateDiv);
						bFrameRateUpdated = _vdisp_gav_set_frame_rate(
								pstVdispCh, u32FrameRateRes, u32FrameRateDiv);
					}
				}
			}
		}
		if (bFrameRateUpdated)
			VSync_SetNextVsyncField(GAV_CH_NUM, _vdisp_gav_calc_vsync_rate(), 1,
									FALSE);
	} // End of Generic AV.
	return;
}

// Set new, Update display.
void _VDISP_VsyncCallback(UINT8 u8VsyncCh)
{
	VDISP_CH_T *pstVdispCh = NULL;
	UINT8 u8VdispCh = 0;
	BOOLEAN bSet = FALSE;
	UINT8 u8flag = 0;

	if (u8VsyncCh != GAV_CH_NUM) {
		u8VdispCh = _vdisp_search_inst_from_vsyncsrc(u8VsyncCh);
		if (u8VdispCh == INVALID_CH) {
			log_user3("[Vdisp %d] CANNOT FIND VALID VDISP_INST !!\n",
					  u8VdispCh);
			return;
		}
		pstVdispCh = _VDISP_GetHandler(u8VdispCh);
		if (pstVdispCh == NULL) {
			log_error("[Vdisp%d][Err] Fail get handler\n", u8VdispCh);
			return;
		}
		if (pstVdispCh->State == VDISP_CLOSE) {
			log_noti("[Vdisp%d]Closing vdisp get interrupt\n", u8VdispCh);
			return;
		}
		// 1) Set New Frame
		// modify to call _vdisp_setnewframe() for pre-roll frame (2020.10.14)
		if (pstVdispCh->bValidNextFrame) {
			bSet = _vdisp_setnewframe(pstVdispCh, &pstVdispCh->stNextFrame);
			if (bSet) {
				pstVdispCh->bValidNextFrame = FALSE;
				if (pstVdispCh->Status.fpStatus) {
					// good video callback
					pstVdispCh->Status.fpStatus(
							u8VdispCh, VDISP_ST_GOOD_VIDEO,
							(ULONG)(&pstVdispCh->stNextFrame));
					log_debug("[vdisp%d]good video callback PTS %d\n",
							  u8VdispCh, pstVdispCh->stNextFrame.ui32PTS);
				}
			}
		}
		// 2) Update display
		_vdisp_de_if_updatedisplay(u8VdispCh, pstVdispCh->Config.ui8DeIfCh);
	} else // For Generic AV
	{
		for (u8VdispCh = 0; u8VdispCh < VDISP_NUM_OF_CH; u8VdispCh++) {
			pstVdispCh = _VDISP_GetHandler(u8VdispCh);
			if (pstVdispCh && (pstVdispCh->Config.u8VSyncCh == u8VsyncCh)) {
				if (pstVdispCh->State == VDISP_CLOSE) {
					log_noti("[Vdisp%d]Closing vdisp get interrupt\n",
							 u8VdispCh);
					continue;
				}
				// 2) Set New Frame
				if (pstVdispCh->bValidNextFrame) {
					// for feeding interlaced stream as progressive stream.
					// we change display period info to 1.
					if (_vdisp_isinterlacedframe(&pstVdispCh->stNextFrame) &&
						(pstVdispCh->stNextFrame.ui32DisplayPeriod >= 2)) {
						pstVdispCh->stNextFrame.ui32DisplayPeriod = 1;
					}
					bSet = _vdisp_setnewframe(pstVdispCh,
											  &pstVdispCh->stNextFrame);
					if (bSet) {
						u8flag++;
						pstVdispCh->bValidNextFrame = FALSE;
						if (pstVdispCh->Status.fpStatus) {
							pstVdispCh->Status.fpStatus(
									u8VdispCh, VDISP_ST_GOOD_VIDEO,
									(ULONG)(&pstVdispCh->stNextFrame));
							log_user2("[vdisp%d]good video callback\n",
									  u8VdispCh);
						}
					}
					// 3) Update display
					_vdisp_de_if_updatedisplay(u8VdispCh,
											   pstVdispCh->Config.ui8DeIfCh);
				}
			}
		}
		if (u8flag > 0) {
			// call vdec interrupt to pqe when new frame is setted
			DE_IF_Send_HSKIntr(GAV_CH_NUM);
		}
	} // End of Generic AV
}

void VDISP_Init(void)
{
	int i;

	if (bVdispInit == TRUE) {
		log_warning("VDISP is already initialized\n");
		return;
	}

	for (i = 0; i < VDISP_NUM_OF_CH; i++) {
		gVdispChInfo[i].ui8OutPort = 0xFF;
		gVdispChInfo[i].bIsConnect = FALSE;
		gpstVdisp[i] = NULL;
	}

	bVdispInit = TRUE;

	PTS_Init();
	VSync_Init(_VDISP_VsyncCallback);
	DE_IF_Init();
	log_noti("VDISP and Submodules Initialized !!\n");

	VDISP_proc_make_instance();
}

SINT8 VDISP_Open(UINT8 ui8VdsInstCh, struct VDISP_OpenParam *param,
				 VDISP_STATUS_CB fpStatusCb)
{
	VDISP_CH_T *pstVdispCh;
	UINT8 u8VdispCh = 0xFF;
	BOOLEAN bInterlaced;
	S_DISPQ_BUF_T *buf;
	struct DEIF_OpenParam stDeifOpenParam = {
		0,
	};
	PTS_OpenParam stPtsOpenParam = {
		0,
	};
	UINT32 fr_res, fr_div;

	/* param null check */
	if (param == NULL) {
		log_error("[Vdisp%d][Err] Open param is NULL\n", ui8VdsInstCh);
		return -1;
	}
	/* When VDISP alloc channel, we check vdisp_state is NULL */
	/* After VDISP get allocation channel, we change vdisp_state to PLAY */
	/* so we should lock this process considering with dual core case */
	pstVdispCh = _vdisp_allocchannel(ui8VdsInstCh);
	if (pstVdispCh == NULL) {
		log_error("[Vdisp%d][Err] Fail to alloc Vdisp handler\n", u8VdispCh);
		return -1;
	}

	u8VdispCh = pstVdispCh->u8VdispCh;

	if (!((param->clock_src & (1 << CLKSRC_BIT_NUM_PDEC)) ||
		  (param->clock_src & (1 << CLKSRC_BIT_NUM_GSTC)))) {
		log_error("[Vdisp%d][Err] Wrong Clock Src %d\n", u8VdispCh,
				  param->clock_src);
		return -1;
	}

	if (DISP_Q_Open(u8VdispCh, param->queue_size) == FALSE) {
		log_error(
				"[Vdisp%d-%d][Err] Failed to Alloc Display Queue Memory, %s\n",
				u8VdispCh, pstVdispCh->State, __FUNCTION__);
		return -1;
	}

	log_info("[Vdisp%d-%d][DBG] Display Offset: %d, ClkSrc: 0x%x\n", u8VdispCh,
			 pstVdispCh->State, param->display_offset_ms,
			 (UINT32)param->clock_src);
	/* PTS open */
	stPtsOpenParam.pts_clksrc = param->clock_src;
	stPtsOpenParam.u32DispOffsetMs = param->display_offset_ms;
	stPtsOpenParam.pts_disp_mode = param->flags;
	stPtsOpenParam.drop_threshold = param->drop_threshold;
	stPtsOpenParam.match_mode = param->pts_match;
	pstVdispCh->pstPts = PTS_Open(u8VdispCh, &stPtsOpenParam);
	if (pstVdispCh->pstPts == NULL) {
		return -1;
	}
	/* Set container frame rate */
	VRATE_UpdateConfigRate(u8VdispCh, param->fr_num, param->fr_den);
	/* Set ES frame rate */
	buf = param->dispq_buf;
	bInterlaced = _vdisp_isinterlacedframe(buf);
	VRATE_UpdateCodecRate(u8VdispCh, buf->ui32FrameRateRes,
						  buf->ui32FrameRateDiv, bInterlaced,
						  (UINT32)buf->ui32DpbMapMode);
	VRATE_GetResDiv(u8VdispCh, &fr_res, &fr_div);
	if (!(param->flags & VDISP_MODE_HFR) && (fr_res >= (fr_div * 61)))
		param->flags |= VDISP_MODE_HFR_INTERNAL;
	if (param->pts_match > PTS_MATCH_ENABLE)
		param->flags |= VDISP_MODE_LOW_DELAY;
	VRATE_UpdateByTsGap(u8VdispCh, param->ts_gap_average);

	pstVdispCh->vsync_xtimes = param->vsync_xtimes;
	if (pstVdispCh->vsync_xtimes)
		param->flags |= VDISP_MODE_MULTI_VENC;
	/* Set special disp mode to deif (for HFR or dolby) */
	pstVdispCh->disp_mode = stDeifOpenParam.disp_mode_flags = param->flags;
	stDeifOpenParam.deif_run_in_lite_model = param->vdisp_run_in_lite_model;
	stDeifOpenParam.dpb_map_mode = param->dpb_map_mode;
	if (param->max_width * param->max_height > 4096 * 2304)
		stDeifOpenParam.max_resolution = DEIF_MAX_RES_8K;
	else if (param->max_width * param->max_height > 1920 * 1088)
		stDeifOpenParam.max_resolution = DEIF_MAX_RES_4K;
	else if (param->max_width * param->max_height > 0)
		stDeifOpenParam.max_resolution = DEIF_MAX_RES_2K;
	else
		stDeifOpenParam.max_resolution = DEIF_MAX_RES_UNKNOWN;
	if (DE_IF_Open(u8VdispCh, &stDeifOpenParam) == FALSE) {
		DISP_Q_Close(u8VdispCh);
		return -1;
	}
	/* Set private data to deif */
	DE_IF_SetPrivateData(u8VdispCh, pstVdispCh);
	/* Save callback function */
	pstVdispCh->Status.fpStatus = fpStatusCb;
	pstVdispCh->eClkSrc = param->clock_src;

	/* Re-call vdisp_setoutport with latest connection info */
	if (gVdispChInfo[u8VdispCh].ui8OutPort != 0xFF) {
		log_noti("Re-call setoutport in VDISP_Open: inst %d, port %d %s !!!\n",
				 u8VdispCh, gVdispChInfo[u8VdispCh].ui8OutPort,
				 (gVdispChInfo[u8VdispCh].bIsConnect) ? "CONNECT" :
														"DISCONNECT");
		// re-call vdisp_SetOutPort function in case setoutport call before vdisp is opened
		VDISP_SetOutPort(u8VdispCh, gVdispChInfo[u8VdispCh].ui8OutPort,
						 gVdispChInfo[u8VdispCh].bIsConnect);
	}
	pstVdispCh->ui32UnderrunCnt = 0;
	pstVdispCh->ui32UnderrunCntThold = 0;
	_vdisp_reset_handler(pstVdispCh);
	pstVdispCh->Config.ui8DeIfCh = u8VdispCh;

	log_noti(
			"VDISP%d Open Success, Mode: Dolby(%s) HFR(%s) 8K(%s) HFR internal(%s) Low delay (%s), Model: %s\n",
			u8VdispCh,
			(pstVdispCh->disp_mode & VDISP_MODE_DOLBY) ? "on" : "off",
			(pstVdispCh->disp_mode & VDISP_MODE_HFR) ? "on" : "off",
			(pstVdispCh->disp_mode & VDISP_MODE_8K) ? "on" : "off",
			(pstVdispCh->disp_mode & VDISP_MODE_HFR_INTERNAL) ? "on" : "off",
			(pstVdispCh->disp_mode & VDISP_MODE_LOW_DELAY) ? "on" : "off",
			(param->vdisp_run_in_lite_model == 0) ? "ADV" : "LITE");
	/* VDISP Start : vdisp state change from VDISP_NULL to VDISP_PLAY */
	VDISP_Start(u8VdispCh);

	return u8VdispCh;
}

void VDISP_Close(UINT8 u8VdispCh)
{
	VDISP_CH_T *pstVdispCh;
	VDISP_CMD_T stCmd = {
		0,
	};
	unsigned long flag;

	pstVdispCh = _VDISP_GetHandler(u8VdispCh);
	if (pstVdispCh == NULL) {
		log_error("[Vdisp%d][Err] Fail to get Vdisp handler\n", u8VdispCh);
		return;
	}
	log_noti("[Vdisp%d-%d] vdisp channel close\n", u8VdispCh,
			 pstVdispCh->State);
	if (pstVdispCh->State == VDISP_NULL) {
		log_error("[Vdisp%d-%d] State Error\n", u8VdispCh, pstVdispCh->State);
		goto exit_close;
	}

	/* See Details in SICDTV-11969 */
	spin_lock_irqsave(&pstVdispCh->stLock, flag);
	pstVdispCh->State = VDISP_CLOSE;
	spin_unlock_irqrestore(&pstVdispCh->stLock, flag);

	// If disconnection is done already, vsync is closed
	// so, VDISP Flush cmd queue is not processed
	// For this case, we call VDISP_FlushFrames again
	_VDISP_FlushFrames(pstVdispCh);
	/* free extra data address list and memory */
	_free_extra_data(u8VdispCh);
	// call sequence : close -> disconnect like webos control
	// disconnect -> close sequence is No NULL IPC
	DE_IF_Close(pstVdispCh->Config.ui8DeIfCh);

	// If background vsync(vsync4, vsync5) is enable, we should close that sync
	if (pstVdispCh->Config.u8VSyncCh == 4 ||
		pstVdispCh->Config.u8VSyncCh == 5) {
		if (TOP_HAL_IsVsyncIntrEnable(VSYNC0 + pstVdispCh->Config.u8VSyncCh))
			VSync_Close(pstVdispCh->Config.u8VSyncCh);
	}
	pstVdispCh->pstPts = PTS_Close(pstVdispCh->Config.ui8DeIfCh);
	pstVdispCh->Config.ui8DeIfCh = 0xFF;
	pstVdispCh->Config.u8VSyncCh = 0xFF;
	pstVdispCh->ui32UnderrunCnt = 0;
	pstVdispCh->ui32UnderrunCntThold = 0;
	pstVdispCh->Status.fpStatus = NULL;

	while (VDISP_GetCmdQ(u8VdispCh, &stCmd) == TRUE)
		;
	DISP_Q_Close(u8VdispCh);
	pstVdispCh->State = VDISP_NULL;
exit_close:
	_vdisp_freechannel(u8VdispCh);
}

void VDISP_Suspend(void)
{
	VSYNC_Suspend();
	DE_IF_Suspend();
}

void VDISP_Resume(void)
{
	DE_IF_Resume();
	VSYNC_Resume();
}

UINT8 VDISP_SetOutPort(UINT8 u8VdispCh, UINT8 ui8OutPort, BOOLEAN bIsConnect)
{
	VDISP_CH_T *pstVdispCh;
	UINT32 ui32FrmRes = 0;
	UINT32 ui32FrmDiv = 1;
	VSYNC_OPENPARAM stVsyncOP = {
		0,
	};

	/* Invalid channel num check */
	if ((u8VdispCh >= VDISP_NUM_OF_CH) || (ui8OutPort >= VSYNC_NUM_OF_CH)) {
		log_error("[Vdisp][Err] Invalid channel num Inst %d, out %d\n",
				  u8VdispCh, ui8OutPort);
		return 0xFF;
	}

	if (gDbgSetGAV)
		ui8OutPort = GAV_CH_NUM;

	log_noti("[Vdisp][NOTI] Inst %d Outport %d %s !!\n", u8VdispCh, ui8OutPort,
			 bIsConnect ? "CONNECT" : "DISCONNECT");
	// save information of the outport & connection.
	// for always recalling VDIPS_SetOutPort when VDISP is opened.
	// with latest status of the outport & connection.
	// QEVENTTWEN-25741(2020.06.25)
	gVdispChInfo[u8VdispCh].ui8OutPort = ui8OutPort;
	gVdispChInfo[u8VdispCh].bIsConnect = bIsConnect;
	pstVdispCh = _VDISP_GetHandler(u8VdispCh);
	// 1) Disconnection Process
	if (!bIsConnect) {
		if (pstVdispCh) { // 1)-1 VDISP instance is exist
			// if connected channel is background sync,
			// we should not save 0xFF value in config.u8VSyncCh
			// because this case is only repetitive calling of disconnect
			// after background vsync 4, 5 is opened
			if (pstVdispCh->Config.u8VSyncCh != 4 &&
				pstVdispCh->Config.u8VSyncCh != 5) {
				// Check connection state.
				if (pstVdispCh->Config.u8VSyncCh == ui8OutPort) {
					pstVdispCh->Config.u8VSyncCh = 0xFF;
					DE_IF_SetTargetDe(u8VdispCh, ui8OutPort, bIsConnect);
				}
			}
			// Live case(use pdec src) -> background vsync open
			// In case of PVR, restrict open of background vsync
			if ((pstVdispCh->eClkSrc < VDISP_CLK_GSTC) &&
				(TOP_HAL_IsVsyncIntrEnable(VSYNC0 + ui8OutPort + 4) == FALSE)) {
				// Additional vsync is opened for consuming background live
				VRATE_GetResDiv(u8VdispCh, &ui32FrmRes, &ui32FrmDiv);
				// Set Vsync Open Param
				stVsyncOP.ui32FrameRateRes = ui32FrmRes;
				stVsyncOP.ui32FrameRateDiv = ui32FrmDiv;
				stVsyncOP.bInterlaced = TRUE;
				stVsyncOP.disp_mode = pstVdispCh->disp_mode;

				pstVdispCh->Config.u8VSyncCh =
						VSync_Open(ui8OutPort + 4, &stVsyncOP);
				log_noti(
						"[Vdisp%d][NOTI] Live background VSYNC#%d is opened (%d/%d)\n",
						u8VdispCh, pstVdispCh->Config.u8VSyncCh, ui32FrmRes,
						ui32FrmDiv);
			}
			if (pstVdispCh->Status.fpStatus) {
				pstVdispCh->Status.fpStatus(u8VdispCh, VDISP_ST_DISCONNECT, 0);
				log_debug("[Vdisp%d] Disconnection Callback !!!\n", u8VdispCh);
			}
			PTS_Set_ConnectInfo(pstVdispCh->pstPts, ui8OutPort, bIsConnect);
		} else { // 1)-2 VDISP instance is already free
			// Calll DE_IF_SetTargetDe functioin
			// for Send Disconnect information to  DEIPC
			// in case VDISP instance is closed
			DE_IF_SetTargetDe(u8VdispCh, ui8OutPort, bIsConnect);
		}
		// Search VDISP Instance using vsync before vsync is closed,
		// and only in case outport vsync is enable, we close vsync
		if (_vdisp_search_inst_from_vsyncsrc(ui8OutPort) == INVALID_CH &&
			TOP_HAL_IsVsyncIntrEnable(VSYNC0 + ui8OutPort)) {
			VSync_Close(ui8OutPort);
		}
		return ui8OutPort;
	} else {
		// 2) Connection process
		// NULL Instance Check for connect process
		// VDISP is not opened yet
		if (pstVdispCh == NULL) {
			log_noti("[Vdisp%d] vdisp inst is not opened yet\n", u8VdispCh);
			//store channel info
			return ui8OutPort;
		}
		if (pstVdispCh->Config.u8VSyncCh != ui8OutPort) {
			// If Background Vsync is opened...
			// close background vsync for new connection
			if (pstVdispCh->Config.u8VSyncCh == 4 ||
				pstVdispCh->Config.u8VSyncCh == 5) {
				if (TOP_HAL_IsVsyncIntrEnable(VSYNC0 +
											  pstVdispCh->Config.u8VSyncCh)) {
					VSync_Close(pstVdispCh->Config.u8VSyncCh);
					log_noti("[VDISP][NOTI] Background VSYNC#%d is closed\n",
							 pstVdispCh->Config.u8VSyncCh);
				}
			}
			VRATE_GetResDiv(u8VdispCh, &ui32FrmRes, &ui32FrmDiv);
			if (!ui32FrmRes) {
				ui32FrmRes = 24;
				ui32FrmDiv = 1;
			}
			if (ui8OutPort == GAV_CH_NUM)
				_vdisp_gav_set_frame_rate(pstVdispCh, ui32FrmRes, ui32FrmDiv);
			/* set vsync open param */
			if (pstVdispCh->vsync_xtimes)
				stVsyncOP.ui32FrameRateRes =
						ui32FrmRes * pstVdispCh->vsync_xtimes;
			else
				stVsyncOP.ui32FrameRateRes = ui32FrmRes;
			stVsyncOP.ui32FrameRateDiv = ui32FrmDiv;
			stVsyncOP.bInterlaced = FALSE;
			stVsyncOP.disp_mode = pstVdispCh->disp_mode;

			// if GAV channel is already opened,
			// not open vsync again, but just update vsync field
			if ((ui8OutPort == GAV_CH_NUM) &&
				TOP_HAL_IsVsyncIntrEnable(VSYNC0 + GAV_CH_NUM)) {
				pstVdispCh->Config.u8VSyncCh = GAV_CH_NUM;
				VSync_SetNextVsyncField(GAV_CH_NUM,
										_vdisp_gav_calc_vsync_rate(), 1, FALSE);
			} else
				pstVdispCh->Config.u8VSyncCh =
						VSync_Open(ui8OutPort, &stVsyncOP);
			PTS_Set_ConnectInfo(pstVdispCh->pstPts, ui8OutPort, bIsConnect);
		}
		DE_IF_SetTargetDe(u8VdispCh, ui8OutPort, bIsConnect);

		return ui8OutPort;
	}
}

static void _vdisp_direct_display_frame(VDISP_CH_T *pstVdispCh)
{
	UINT8 u8VdispCh = pstVdispCh->u8VdispCh;
	if (!pstVdispCh->bValidNextFrame) {
		pstVdispCh->bValidNextFrame =
				_VDISP_Q_Pop(u8VdispCh, &pstVdispCh->stNextFrame);
	}
	if (pstVdispCh->bValidNextFrame) {
		if (DE_IF_SetNewFrame(pstVdispCh->Config.ui8DeIfCh,
							  &pstVdispCh->stNextFrame)) {
			log_debug("[Vdisp%d] direct display frame:%d\n", u8VdispCh,
					  pstVdispCh->u32nFrame);
			if (pstVdispCh->Status.fpStatus) {
				// good video callback
				pstVdispCh->Status.fpStatus(u8VdispCh, VDISP_ST_GOOD_VIDEO,
											(ULONG)(&pstVdispCh->stNextFrame));
				log_debug("[vdisp%d]good video callback PTS %d\n", u8VdispCh,
						  pstVdispCh->stNextFrame.ui32PTS);
			}
			pstVdispCh->bValidNextFrame = FALSE;
			DE_IF_UpdateDisplay(pstVdispCh->Config.ui8DeIfCh);
		}
	}
	return;
}

void VDISP_SendNewFrame(UINT8 u8VdispCh, S_DISPQ_BUF_T *data,
						void (*displayed_callback)(void *arg,
												   S_DISPQ_BUF_T *buffer),
						void *displayed_callback_arg)
{
	VDISP_CH_T *pstVdispCh;
	frame_extra_info_t *extra_info;
	BOOLEAN ret = TRUE;
	UINT32 u32STC;
	SINT32 s32Diff;

	pstVdispCh = _VDISP_GetHandler(u8VdispCh);
	if (pstVdispCh == NULL) {
		log_error("[Vdisp%d] %s: Fail to get Vdisp handler\n", u8VdispCh,
				  __FUNCTION__);
		return;
	}

	/* read decoder private extra information */
	extra_info = (frame_extra_info_t *)data->pBufferPriv;
	if (extra_info != NULL) {
		data->ui32TopBottomGap = 0;
		data->bFGSMode = extra_info->is_fgs_mode;

		switch (extra_info->map_type) {
		default: // FALL-THROUGH
		case VDEC_MAP_LINEAR:
			data->ui32DpbMapMode = DISPQ_LINEAR_MAP_DPB;
			break;
		case VDEC_MAP_TILED_HEVC:
			data->ui32DpbMapMode = DISPQ_HEVC_MAP_DPB;
			break;
		case VDEC_MAP_TILED_HEVC10:
			data->ui32DpbMapMode = DISPQ_HEVC10_MAP_DPB;
			break;
		case VDEC_MAP_TILED_8X4:
			data->ui32DpbMapMode = DISPQ_G1_MAP;
			break;
		case VDEC_MAP_FBC_AV1_8BIT:
			data->ui32DpbMapMode = DISPQ_AV1_MAP;
			break;
		case VDEC_MAP_FBC_AV1_10BIT:
			data->ui32DpbMapMode = DISPQ_AV1_10BIT_MAP;
			break;
		}

		// save extra data address
		data->ui32AddrExtra = _vdisp_write_extra_data(u8VdispCh, extra_info);
		log_trace(
				"[Vdisp%d] phys(0x%08x) map:%d codec:%d pic:%d au_size:%d qp:%d\n",
				u8VdispCh, data->ui32AddrExtra, extra_info->map_type,
				extra_info->codec_type, extra_info->pic_type,
				extra_info->consumed_au_size, extra_info->qp);
	} else {
		/* planer type memory */
		data->ui32TopBottomGap = 0;
		data->ui32DpbMapMode = DISPQ_LINEAR_MAP_DPB;
		data->bFGSMode = 0;
	}

	// Save BaseTime BasePTS information into DQ frame.
	if (pstVdispCh->State == VDISP_PAUSE) {
		// In pause state, reset base time information.
		data->ui32BT = 0xFFFFFFFF;
		data->ui32BP = 0xFFFFFFFF;
	} else {
		// save base time information in dq
		data->ui32BT = pstVdispCh->ui32BT;
		data->ui32BP = pstVdispCh->ui32BP;
	}

	// Update PTS frame rate
	PTS_CheckFrame(pstVdispCh->pstPts, data);

	data->ui32FlushAge = pstVdispCh->ui32FlushAge;
	ret = DISP_Q_Push_callback(u8VdispCh, data, displayed_callback,
							   displayed_callback_arg);
	// In this case, we push frame data in display queue.
	// 1) wrong display queue channel number
	// 2) display queue is full.
	if (!ret) {
		data->displayed_callback = displayed_callback;
		data->displayed_callback_arg = displayed_callback_arg;
		// clear frame.
		_VDISP_ClearFrame(pstVdispCh, data);
	} else {
		pstVdispCh->u32nFrame++;
		if (log_enabled(log_level_user3)) {
			u32STC = _vdisp_getstc(u8VdispCh);
			s32Diff = (SINT32)(data->ui32PTS - u32STC) / 90;
			log_user3(
					"[Vdisp%d] send frame:%d stc:%10u pts:%10u pts-stc=%d(ms)\n",
					u8VdispCh, pstVdispCh->u32nFrame, u32STC, data->ui32PTS,
					s32Diff);
		} else if (log_enabled(log_level_noti) &&
				   (pstVdispCh->u32nFrame == 1)) {
			u32STC = _vdisp_getstc(u8VdispCh);
			s32Diff = (SINT32)(data->ui32PTS - u32STC) / 90;
			log_noti(
					"[Vdisp%d] send frame:%d stc:%10u pts:%10u pts-stc=%d(ms)\n",
					u8VdispCh, pstVdispCh->u32nFrame, u32STC, data->ui32PTS,
					s32Diff);
		}
		if ((data->ui32DisplayInfo == 3) && (pstVdispCh->u32nFrame == 1) &&
			(pstVdispCh->disp_mode & VDISP_MODE_LOW_DELAY)) {
			_vdisp_direct_display_frame(pstVdispCh);
		}
	}
	// Check connect/disconnect state of VDISP when DSC fake frame is pushed.
	if ((data->ui32Y_FrameBaseAddr == 0x1) &&
		(pstVdispCh->Config.u8VSyncCh == 0xFF)) {
		if (pstVdispCh->Status.fpStatus) {
			pstVdispCh->Status.fpStatus(u8VdispCh, VDISP_ST_NO_CONNECT_IN_DSC,
										0);
			log_noti("[Vdisp %d] DSC fake frame is pushed in DQ,"
					 "but it is not connected yet !!\n",
					 u8VdispCh);
		}
	}

	return;
}

void VDISP_SetDisplayOffset(UINT8 u8VdispCh, UINT32 u32DisplayOffset_ms)
{
	VDISP_CMD_T stCmd = {
		0,
	};

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] Channel Number\n", u8VdispCh);
		return;
	}

	stCmd.eCmdType = VDISP_CMD_SET_DISPOFFSET;
	stCmd.u32Param = u32DisplayOffset_ms;
	VDISP_PutCmdQ(u8VdispCh, &stCmd);
}

void VDISP_SetFrameRate(UINT8 u8VdispCh, UINT32 u32Res, UINT32 u32Div)
{
	VDISP_CMD_T stCmd = {
		0,
	};

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] Channel Number\n", u8VdispCh);
		return;
	}
	stCmd.eCmdType = VDISP_CMD_SET_CONFIG_FR;
	stCmd.u32Param = (u32Res << 16) | (u32Div & 0xFFFF);
	VDISP_PutCmdQ(u8VdispCh, &stCmd);
}

void VDISP_Reset(UINT8 u8VdispCh)
{
	VDISP_CMD_T stCmd = {
		0,
	};

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] %s\n", u8VdispCh, __FUNCTION__);
		return;
	}

	log_info("[Vdisp%d][DBG] VDISP reset\n", u8VdispCh);

	stCmd.eCmdType = VDISP_CMD_RESET;
	stCmd.u32Param = 0;
	VDISP_PutCmdQ(u8VdispCh, &stCmd);
}

void VDISP_Start(UINT8 u8VdispCh)
{
	VDISP_CMD_T stCmd = {
		0,
	};

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] Channel Number, %s\n", u8VdispCh,
				  __FUNCTION__);
		return;
	}

	log_info("[Vdisp%d][DBG] Vdisp Start\n", u8VdispCh);

	stCmd.eCmdType = VDISP_CMD_PLAY;
	stCmd.u32Param = 0;
	VDISP_PutCmdQ(u8VdispCh, &stCmd);
}

void VDISP_Step(UINT8 u8VdispCh)
{
	VDISP_CMD_T stCmd = {
		0,
	};

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] Channel Number, %s\n", u8VdispCh,
				  __FUNCTION__);
		return;
	}

	log_info("[Vdisp%d][DBG] Vdisp Step \n", u8VdispCh);

	stCmd.eCmdType = VDISP_CMD_STEP;
	stCmd.u32Param = 0;
	VDISP_PutCmdQ(u8VdispCh, &stCmd);
}

void VDISP_Stop(UINT8 u8VdispCh)
{
	VDISP_CMD_T stCmd = {
		0,
	};

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] Channel Number\n", u8VdispCh);
		return;
	}

	log_info("[Vdisp%d][DBG] Vdisp Stop\n", u8VdispCh);

	stCmd.eCmdType = VDISP_CMD_PAUSE;
	stCmd.u32Param = 0;
	VDISP_PutCmdQ(u8VdispCh, &stCmd);
}

void VDISP_Flush_All(UINT8 u8VdispCh)
{
	VDISP_CMD_T stCmd = {
		0,
	};
	VDISP_CH_T *pstVdispCh;

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] Channel Number\n", u8VdispCh);
		return;
	}
	pstVdispCh = _VDISP_GetHandler(u8VdispCh);
	if (pstVdispCh == NULL) {
		log_error("[Vdisp%d][Err] NULL Vdisp struct\n", u8VdispCh);
		return;
	}
	log_info("[Vdisp%d][DBG] Vdisp Flush All\n", u8VdispCh);
	// in case of no outport -> vsync is not enable yet.
	// in this case, we directly clear all frames in dq.
	pstVdispCh->ui32FlushAge++;
	if (pstVdispCh->Config.u8VSyncCh == 0xFF) {
		_VDISP_FlushAgedFrames(pstVdispCh);
	} else { // vsync is already enable, so put flush all command in queue.
		stCmd.eCmdType = VDISP_CMD_FLUSH_ALL;
		stCmd.u32Param = 0;
		VDISP_PutCmdQ(u8VdispCh, &stCmd);
	}
}

void VDISP_Flush(UINT8 u8VdispCh)
{
	VDISP_CMD_T stCmd = {
		0,
	};
	VDISP_CH_T *pstVdispCh;

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] Channel Number\n", u8VdispCh);
		return;
	}
	pstVdispCh = _VDISP_GetHandler(u8VdispCh);
	if (pstVdispCh == NULL) {
		log_error("[Vdisp%d][Err] NULL Vdisp struct\n", u8VdispCh);
		return;
	}

	log_info("[Vdisp%d][DBG] Vdisp Flush\n", u8VdispCh);

	stCmd.eCmdType = VDISP_CMD_FLUSH;
	stCmd.u32Param = 0;
	pstVdispCh->ui32FlushAge++;
	VDISP_PutCmdQ(u8VdispCh, &stCmd);
}

void VDISP_SetFreerunTholdVal(UINT8 ui8Ch, UINT32 ui32Thold)
{
	VDISP_CMD_T stCmd = {
		0,
	};

	if (ui8Ch >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] Channel Number\n", ui8Ch);
		return;
	}

	log_info("[Vdisp%d][DBG] Vdisp Flush\n", ui8Ch);

	stCmd.eCmdType = VDISP_CMD_SET_FREERUN_THOLD;
	stCmd.u32Param = ui32Thold;
	VDISP_PutCmdQ(ui8Ch, &stCmd);
}

void VDISP_RepeatFrame(UINT8 u8DeCh, UINT8 u8nRepeat)
{
	VDISP_CMD_T stCmd = {
		0,
	};
	UINT8 u8VdispCh, i;
	VDISP_CH_T *pstVdispCh;

	for (i = 0; i < VDISP_NUM_OF_CH; i++) {
		pstVdispCh = _VDISP_GetHandler(i);
		if (pstVdispCh != NULL) {
			if (pstVdispCh->State != VDISP_NULL &&
				pstVdispCh->Config.ui8DeIfCh == u8DeCh) {
				break;
			}
		}
	}
	if (i < VDISP_NUM_OF_CH) {
		u8VdispCh = i;
		log_info("[Vdisp%d] VDISP repeat %d\n", u8VdispCh, u8nRepeat);
		stCmd.eCmdType = VDISP_CMD_REPEAT;
		stCmd.u32Param = (UINT32)u8nRepeat;
		VDISP_PutCmdQ(u8VdispCh, &stCmd);
	} else {
		log_info("cant find open de channel %d\n", u8DeCh);
	}
}

BOOLEAN VDISP_SetClkSrc(UINT8 u8VdispCh, VDISP_CLK_SRC eClockSrc)
{
	VDISP_CMD_T stCmd = {
		0,
	};

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] %s\n", u8VdispCh, __FUNCTION__);
		return FALSE;
	}
	if (!((eClockSrc & (1 << CLKSRC_BIT_NUM_PDEC)) ||
		  (eClockSrc & (1 << CLKSRC_BIT_NUM_GSTC)))) {
		log_error("[Vdisp%d][Err] Wrong Clock Src %d\n", u8VdispCh, eClockSrc);
		return FALSE;
	}
	stCmd.eCmdType = VDISP_CMD_SET_CLKSRC;
	stCmd.u32Param = eClockSrc;
	VDISP_PutCmdQ(u8VdispCh, &stCmd);

	return TRUE;
}

void VDISP_SetMatchMode(UINT8 u8VdispCh, PTS_MATCH_MODE_E eMatchMode)
{
	VDISP_CMD_T stCmd = {
		0,
	};

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] %s\n", u8VdispCh, __FUNCTION__);
		return;
	}
	stCmd.eCmdType = VDISP_CMD_SET_MATCHMODE;
	stCmd.u32Param = (UINT32)eMatchMode;
	VDISP_PutCmdQ(u8VdispCh, &stCmd);
}

void VDISP_SetMaxQlen(UINT8 u8VdispCh, UINT8 u8MaxQlen)
{
	VDISP_CMD_T stCmd = {
		0,
	};

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] %s\n", u8VdispCh, __FUNCTION__);
		return;
	}
	stCmd.eCmdType = VDISP_CMD_SET_MAXQLEN;
	stCmd.u32Param = (UINT32)u8MaxQlen;
	VDISP_PutCmdQ(u8VdispCh, &stCmd);
}

void VDISP_SetR2RNums(UINT8 u8VdispCh, int buf_level)
{
	VDISP_CMD_T stCmd = {
		0,
	};

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] %s\n", u8VdispCh, __FUNCTION__);
		return;
	}

	stCmd.eCmdType = VDISP_CMD_SET_R2R_BUF_LEVEL;
	stCmd.u32Param = buf_level;
	VDISP_PutCmdQ(u8VdispCh, &stCmd);
}

void VDISP_Freeze(UINT8 u8VdispCh, BOOLEAN bOnOff)
{
	_vdisp_freeze(u8VdispCh, bOnOff);
}

void VDISP_Freeze_with_PTS(UINT8 u8VdispCh, enum vdisp_freeze_type type,
						   UINT32 target_pts)
{
	VDISP_CMD_T stCmd = {
		0,
	};

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] %s\n", u8VdispCh, __FUNCTION__);
		return;
	}
	stCmd.eCmdType = VDISP_CMD_FREEZE_PTS;
	stCmd.u32Param = (UINT32)type;
	stCmd.u32Param_2 = target_pts;
	VDISP_PutCmdQ(u8VdispCh, &stCmd);
}

void VDISP_SetSpeed(UINT8 u8VdispCh, SINT32 speed_fp, BOOLEAN bFullDispTrick)
{
	VDISP_CMD_T stCmd = {
		0,
	};
	unsigned long long speed = speed_fp; // need sign extension
	int i32Speed;

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] %s\n", u8VdispCh, __FUNCTION__);
		return;
	}

	/* For log message */
	speed = speed * 1000;
	do_div(speed, 0x10000);
	i32Speed = (int)speed;

	log_noti("[VDISP%d]Set Speed %d fulldisptrick %d\n", u8VdispCh, i32Speed,
			 bFullDispTrick);
	stCmd.eCmdType = VDISP_CMD_SET_SPEED;
	stCmd.u32Param = (UINT32)bFullDispTrick;
	stCmd.si32Param_3 = speed_fp;
	VDISP_PutCmdQ(u8VdispCh, &stCmd);
}

void VDISP_SetBaseTime(UINT8 u8VdispCh, UINT32 u32BaseTime, UINT32 u32BasePTS)
{
	VDISP_CH_T *pstVdispCh;
	unsigned long flag;

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] %s\n", u8VdispCh, __FUNCTION__);
		return;
	}
	spin_lock_irqsave(&pstVdispCh->stLock, flag);
	pstVdispCh = _VDISP_GetHandler(u8VdispCh);
	if (pstVdispCh) {
		log_noti("[VDISP%d] Pre BaseTime:%u, PTS:%u\n", u8VdispCh,
				 pstVdispCh->ui32BT, pstVdispCh->ui32BP);
		// save base time info in vdisp struct
		pstVdispCh->ui32BT = u32BaseTime & VDEC_PTS_MASK;
		pstVdispCh->ui32BP = u32BasePTS & VDEC_PTS_MASK;
		log_noti("[VDISP%d]    Set new -> BaseTime:%u, PTS:%u\n", u8VdispCh,
				 pstVdispCh->ui32BT, pstVdispCh->ui32BP);
		// After setbasetime, reset prePTS original value for pause->play
		//pstVdispCh->u32PreOrgPts = 0xFFFFFFFF;
	}
	spin_unlock_irqrestore(&pstVdispCh->stLock, flag);
}

// just reference thold value, so need not put cmd
UINT32 VDISP_GetFreerunTholdVal(UINT8 ui8Ch)
{
	if (ui8Ch >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] Channel Number\n", ui8Ch);
		return 0;
	}
	return PTS_GetFreerunTholdValue(ui8Ch);
}

void VDISP_GetCurrentInfo(UINT8 u8DeCh, S_VDISP_DISP_INFO_T *info)
{
	VDISP_CH_T *pstVdispCh;
	UINT8 i;
	BOOLEAN bInteracedHEVC = FALSE;

	info->width = 0;
	info->height = 0;
	info->fr_num = 0;
	info->fr_den = 1;

	for (i = 0; i < VDISP_NUM_OF_CH; i++) {
		pstVdispCh = _VDISP_GetHandler(i);
		if (pstVdispCh != NULL) {
			if (pstVdispCh->State != VDISP_NULL &&
				pstVdispCh->Config.ui8DeIfCh == u8DeCh)
				break;
		}
	}
	/* When all pstVdispCh is NULL */
	/* When i index is larger than VDISP_NUM_OF_CH, this is error case */
	if (pstVdispCh == NULL || i >= VDISP_NUM_OF_CH) {
		return;
	}
	/* When we get the normal pstVdispCh struct with break */
	if (((pstVdispCh->stCurFrame.ui32DpbMapMode == DISPQ_HEVC_MAP_DPB) ||
		 (pstVdispCh->stCurFrame.ui32DpbMapMode == DISPQ_HEVC10_MAP_DPB)) &&
		(pstVdispCh->stCurFrame.ui32DisplayInfo != DISPQ_SCAN_PROG)) {
		bInteracedHEVC = TRUE;
	}
	if (pstVdispCh->bValidCurFrame) {
		/* width */
		info->width = pstVdispCh->stCurFrame.ui32PicWidth;
		info->width -= pstVdispCh->stCurFrame.ui32H_Offset & 0xFFFF;
		info->width -= (pstVdispCh->stCurFrame.ui32H_Offset >> 16) & 0xFFFF;
		/* height */
		info->height = pstVdispCh->stCurFrame.ui32PicHeight;
		info->height -= pstVdispCh->stCurFrame.ui32V_Offset & 0xFFFF;
		info->height -= (pstVdispCh->stCurFrame.ui32V_Offset >> 16) & 0xFFFF;
		/* frame rate */
		info->fr_num = pstVdispCh->stCurFrame.ui32FrameRateRes;

		if (bInteracedHEVC)
			info->fr_den = (pstVdispCh->stCurFrame.ui32FrameRateDiv) * 2;
		else
			info->fr_den = pstVdispCh->stCurFrame.ui32FrameRateDiv;
	}
}

UINT32 VDISP_GetDispQLen(UINT8 u8VdispCh)
{
	return DISP_Q_NumActive(u8VdispCh);
}

BOOLEAN VDISP_IsConnected(UINT8 ui8Ch)
{
	VDISP_CH_T *pstVdispCh = _VDISP_GetHandler(ui8Ch);
	if (pstVdispCh) {
		if (pstVdispCh->Config.u8VSyncCh != 0xFF)
			return TRUE;
	}
	return FALSE;
}
