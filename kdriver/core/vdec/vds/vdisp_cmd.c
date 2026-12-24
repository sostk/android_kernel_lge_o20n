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
#define LOG_NAME vdec_vdisp_cmd
#define LOG_LEVEL log_level_error

#include "vdisp_priv.h"
#include "vsync_drv.h"
#include "log.h"

extern UINT8 VSync_SetVsyncSrc(UINT8 vsync_ch, UINT8 vsync_src);
void VDISP_RunCmd(UINT8 u8VdispCh);

static UINT32 gMatchModeDbg = 0xFF;
module_param(gMatchModeDbg, uint, 0644);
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
BOOLEAN VDISP_GetCmdQ(UINT8 u8VdispCh, VDISP_CMD_T *pstCmd)
{
	UINT32 u32WrIndex;
	UINT32 u32RdIndex, u32RdIndex_Next;
	VDISP_CH_T *pstVdispCh;

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] %s\n", u8VdispCh, __FUNCTION__);
		return FALSE;
	}
	pstVdispCh = _VDISP_GetHandler(u8VdispCh);
	if (pstVdispCh == NULL) {
		log_error("[Vdisp%d][ERR] NULL vdisp struct\n", u8VdispCh);
		return FALSE;
	}
	u32WrIndex = pstVdispCh->CmdQ.u32WrIndex;
	u32RdIndex = pstVdispCh->CmdQ.u32RdIndex;

	if (u32WrIndex == u32RdIndex)
		return FALSE;

	*pstCmd = pstVdispCh->CmdQ.astCmd[u32RdIndex];

	log_noti("[Vdisp%d-%d][DBG] Cmd: %d, wr %d rd %d \n", u8VdispCh,
			 pstVdispCh->State, pstCmd->eCmdType, u32WrIndex, u32RdIndex);

	u32RdIndex_Next = u32RdIndex + 1;
	if (u32RdIndex_Next == VDISP_NUM_OF_CMD_Q)
		u32RdIndex_Next = 0;

	pstVdispCh->CmdQ.u32RdIndex = u32RdIndex_Next;

	return TRUE;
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
BOOLEAN VDISP_PutCmdQ(UINT8 u8VdispCh, VDISP_CMD_T *pstCmd)
{
	UINT32 u32WrIndex, u32WrIndex_Next;
	UINT32 u32RdIndex;
	VDISP_CH_T *pstVdispCh;

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] %s\n", u8VdispCh, __FUNCTION__);
		return FALSE;
	}
	pstVdispCh = _VDISP_GetHandler(u8VdispCh);
	if (pstVdispCh == NULL) {
		log_error("[Vdisp%d][ERR] NULL vdisp struct\n", u8VdispCh);
		return FALSE;
	}
	u32WrIndex = pstVdispCh->CmdQ.u32WrIndex;
	u32RdIndex = pstVdispCh->CmdQ.u32RdIndex;

	u32WrIndex_Next = u32WrIndex + 1;
	if (u32WrIndex_Next == VDISP_NUM_OF_CMD_Q)
		u32WrIndex_Next = 0;

	if (u32WrIndex_Next == u32RdIndex) {
		log_error("[Vdisp%d][Err] Cmd Q Overflow\n", u8VdispCh);
		// If the command queue is full, run all of the command queues
		//return FALSE;
		VDISP_RunCmd(u8VdispCh);
	}

	log_noti("[Vdisp%d-%d][DBG] Cmd: %d, wr %d rd %d \n", u8VdispCh,
			 pstVdispCh->State, pstCmd->eCmdType, u32WrIndex, u32RdIndex);

	pstVdispCh->CmdQ.astCmd[u32WrIndex] = *pstCmd;
	pstVdispCh->CmdQ.u32WrIndex = u32WrIndex_Next;
	// If vsync is not enable yet.
	// in this case, we directly Run Cmd queue.
	if (pstVdispCh->Config.u8VSyncCh == 0xFF) {
		VDISP_RunCmd(u8VdispCh);
		log_noti("[Vdisp%d][NOTI] No vsync, forced run cmd\n", u8VdispCh);
	}

	return TRUE;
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

inline static void vdisp_start_cmd(VDISP_CH_T *pstVdispCh)
{
	UINT8 u8VdispCh = pstVdispCh->u8VdispCh;

	switch (pstVdispCh->State) {
	case VDISP_NULL:
		log_noti("[Vdisp%d-%d][DBG] NULL --> PLAY\n", u8VdispCh,
				 pstVdispCh->State);
		pstVdispCh->State = VDISP_PLAY;
		break;
	case VDISP_PAUSE:
		log_noti("[Vdisp%d-%d][DBG] PAUSE --> PLAY\n", u8VdispCh,
				 pstVdispCh->State);
		pstVdispCh->State = VDISP_PLAY;
		break;
	case VDISP_PLAY:
		log_noti("[Vdisp%d-%d][Warning] Already Started\n", u8VdispCh,
				 pstVdispCh->State);
		break;
	default:
		log_error("[Vdisp%d-%d][Err] State, Cmd:START \n", u8VdispCh,
				  pstVdispCh->State);
		break;
	}

	return;
}

inline static void vdisp_step_cmd(VDISP_CH_T *pstVdispCh)
{
	UINT8 u8VdispCh;

	u8VdispCh = pstVdispCh->u8VdispCh;

	log_noti("[Vdisp %d] Step display...\n", u8VdispCh);

	pstVdispCh->State = VDISP_PAUSE;
	// only in case no frame is poped, we try to pop new frame
	if (!pstVdispCh->bValidNextFrame) {
		pstVdispCh->bValidNextFrame =
				_VDISP_Q_Pop(u8VdispCh, &pstVdispCh->stNextFrame);
	}
	if (pstVdispCh->bValidNextFrame) {
		if (DE_IF_SetNewFrame(pstVdispCh->Config.ui8DeIfCh,
							  &pstVdispCh->stNextFrame))
			pstVdispCh->bValidNextFrame = FALSE;
	}
	VRATE_SetSpeed(u8VdispCh, 0, FALSE);

	return;
}

inline static void vdisp_pause_cmd(VDISP_CH_T *pstVdispCh)
{
	UINT8 u8VdispCh = pstVdispCh->u8VdispCh;

	switch (pstVdispCh->State) {
	case VDISP_PLAY:
		log_noti("[Vdisp%d-%d][DBG] PLAY --> PAUSE\n", u8VdispCh,
				 pstVdispCh->State);
		pstVdispCh->State = VDISP_PAUSE;
		break;
	case VDISP_PAUSE:
		log_noti("[Vdisp%d-%d][Warning] Already Paused\n", u8VdispCh,
				 pstVdispCh->State);
		break;
	case VDISP_NULL:
	default:
		log_error("[Vdisp%d-%d][Err] State, Cmd:PAUSE\n", u8VdispCh,
				  pstVdispCh->State);
		break;
	}
	// In pause state, we reset base time info in DQ frame.
	if (DISP_Q_NumActive(u8VdispCh)) {
		DISP_Q_Reset_Basetime((int)u8VdispCh);
	}

	return;
}

inline static void vdisp_reset_cmd(VDISP_CH_T *pstVdispCh)
{
	UINT8 u8VdispCh = pstVdispCh->u8VdispCh;

	pstVdispCh->u32PrePts = 0xFFFFFFFF;
	pstVdispCh->u32PreOrgPts = 0xFFFFFFFF;
	pstVdispCh->u32PreDispPeriod = 0;
	switch (pstVdispCh->State) {
	case VDISP_PLAY:
		log_noti("[Vdisp%d-%d][DBG] Reset in PLAY State\n", u8VdispCh,
				 pstVdispCh->State);
		PTS_Flush(pstVdispCh->pstPts);
		_VDISP_FlushFrames(pstVdispCh);
		break;
	case VDISP_PAUSE:
		log_noti("[Vdisp%d-%d][DBG] Reset in PAUSE State\n", u8VdispCh,
				 pstVdispCh->State);
		PTS_Flush(pstVdispCh->pstPts);
		_VDISP_FlushFrames(pstVdispCh);
		break;
	case VDISP_NULL:
	default:
		log_error("[Vdisp%d-%d][Err] State, Cmd:RESET\n", u8VdispCh,
				  pstVdispCh->State);
		break;
	}

	return;
}

inline static void vdisp_flush_cmd(VDISP_CH_T *pstVdispCh)
{
	UINT8 u8VdispCh = pstVdispCh->u8VdispCh;

	pstVdispCh->u32PrePts = 0xFFFFFFFF;
	pstVdispCh->u32PreOrgPts = 0xFFFFFFFF;
	pstVdispCh->u32PreDispPeriod = 0;
	switch (pstVdispCh->State) {
	case VDISP_PLAY: // FALL-THROUGH
	case VDISP_PAUSE:
		log_noti("[Vdisp%d-%d] Flush in %s State\n", u8VdispCh,
				 pstVdispCh->State,
				 pstVdispCh->State == VDISP_PLAY ? "PLAY" : "PAUSE");

		// This case is that a new frame is popped,
		// and STC/PTS match check is completed.
		if (pstVdispCh->bValidNextFrame) {
			log_noti("[Vdisp%d] Clear next frame for flush\n", u8VdispCh);
			pstVdispCh->bValidNextFrame = FALSE;
			_VDISP_ClearFrame(pstVdispCh, &pstVdispCh->stNextFrame);
		}
		// This case is that a new frame is popped,
		// but STC/PTS match check is not completed.
		if (pstVdispCh->stSyncFrame.eState != SYNC_FRM_INVALID) {
			log_noti("[Vdisp%d] Clear sync cal frame for flush\n", u8VdispCh);
			pstVdispCh->stSyncFrame.stDqFrame.ui32DispResult =
					DISP_RESULT_SUCCESS;
			_VDISP_ClearFrame(pstVdispCh, &pstVdispCh->stSyncFrame.stDqFrame);
			pstVdispCh->stSyncFrame.eState = SYNC_FRM_INVALID;
		}

		PTS_Flush(pstVdispCh->pstPts);
		_VDISP_FlushAgedFrames(pstVdispCh);
		DE_IF_Flush(u8VdispCh);
		break;
	case VDISP_NULL:
	default:
		log_error("[Vdisp%d-%d][Err] State, Cmd:FLUSH\n", u8VdispCh,
				  pstVdispCh->State);
		break;
	}

	return;
}

inline static void vdisp_flush_all_cmd(VDISP_CH_T *pstVdispCh)
{
	UINT8 u8VdispCh = pstVdispCh->u8VdispCh;

	vdisp_flush_cmd(pstVdispCh);
	DE_IF_Flush_All(u8VdispCh);
}

inline static void vdisp_repeat_cmd(VDISP_CH_T *pstVdispCh, UINT8 u8nTimes)
{
	UINT8 u8VdispCh = pstVdispCh->u8VdispCh;

	log_noti("[Vdisp%d] repeat frame\n", u8VdispCh);

	switch (pstVdispCh->State) {
	case VDISP_PLAY: //FALL_THROUGH
	case VDISP_PAUSE:
		DE_IF_RepeatFrame(pstVdispCh->Config.ui8DeIfCh, u8nTimes);
		break;
	case VDISP_NULL:
	default:
		log_error("[Vdisp%d-%d][Err] State, Cmd:REPEAT\n", u8VdispCh,
				  pstVdispCh->State);
		break;
	}
	return;
}
/* only call in connect */
inline static void vdisp_set_outport_cmd(VDISP_CH_T *pstVdispCh,
										 UINT8 ui8TargetDe)
{
	UINT8 u8VdispCh = pstVdispCh->u8VdispCh;

	log_noti("[Vdisp%d] set out port %d\n", u8VdispCh, ui8TargetDe);
	switch (pstVdispCh->State) {
	case VDISP_PLAY: // FALL-THROUGH
	case VDISP_PAUSE:
	case VDISP_NULL:
		DE_IF_SetTargetDe(u8VdispCh, ui8TargetDe, TRUE);
		break;
	default:
		log_error("[Vdisp%d-%d][Err] State, Cmd:SET_OUTPORT\n", u8VdispCh,
				  pstVdispCh->State);
		break;
	}
	return;
}

inline static void vdisp_set_clksrc_cmd(VDISP_CH_T *pstVdispCh,
										VDISP_CLK_SRC eClockSrc)
{
	UINT8 u8VdispCh = pstVdispCh->u8VdispCh;

	if (pstVdispCh->eClkSrc != eClockSrc) {
		log_noti("[Vdisp%d]Change Clock Source : %d -> %d\n", u8VdispCh,
				 pstVdispCh->eClkSrc, eClockSrc);
		pstVdispCh->eClkSrc = eClockSrc;
	}
	PTS_SetUseGstc(u8VdispCh, eClockSrc & (1 << CLKSRC_BIT_NUM_GSTC));

	return;
}

inline static void vdisp_set_displayOffset_cmd(VDISP_CH_T *pstVdispCh,
											   UINT32 u32DisplayOffset_ms)
{
	UINT8 u8VdispCh = pstVdispCh->u8VdispCh;

	log_info("[Vdisp%d][DBG] DisplayOffset: %dms\n", u8VdispCh,
			 u32DisplayOffset_ms);

	PTS_SetDisplayOffset(pstVdispCh->pstPts, u32DisplayOffset_ms);

	return;
}

inline static void vdisp_set_configfr_cmd(VDISP_CH_T *pstVdispCh,
										  UINT32 u32FrameRate)
{
	UINT8 u8VdispCh = pstVdispCh->u8VdispCh;
	UINT32 u32Res = (u32FrameRate >> 16);
	UINT32 u32Div = (u32FrameRate & 0xFFFF);

	log_info("[Vdisp%d] Config Rate %d/%d\n", u8VdispCh, u32Res, u32Div);
	VRATE_UpdateConfigRate(u8VdispCh, u32Res, u32Div);
}

inline static void vdisp_set_freerunthold_cmd(VDISP_CH_T *pstVdispCh,
											  UINT32 u32Thold)
{
	UINT8 u8VdispCh = pstVdispCh->u8VdispCh;

	log_info("[Vdisp%d] Set freerun thold value %d\n", u8VdispCh, u32Thold);
	PTS_SetFreerunTholdValue(u8VdispCh, u32Thold);
}

inline static void vdisp_set_matchmode_cmd(VDISP_CH_T *pstVdispCh,
										   UINT32 u32MatchMode)
{
	UINT8 u8VdispCh = pstVdispCh->u8VdispCh;
	PTS_MATCH_MODE_E eMatchMode = (PTS_MATCH_MODE_E)u32MatchMode;

	if (gMatchModeDbg != 0xFF)
		eMatchMode = (PTS_MATCH_MODE_E)gMatchModeDbg;

	log_info("[Vdisp%d] Set match mode %d\n", u8VdispCh, eMatchMode);
	PTS_SetMatchMode(pstVdispCh->pstPts, eMatchMode);
}

inline static void vdisp_set_maxqlen_cmd(VDISP_CH_T *pstVdispCh,
										 UINT32 u32MaxQlen)
{
	UINT8 u8VdispCh = pstVdispCh->u8VdispCh;

	log_info("[Vdisp%d] Set max qlen %d\n", u8VdispCh, u32MaxQlen);
	PTS_SetMaxQlen(pstVdispCh->pstPts, u32MaxQlen);
}

inline static void vdisp_set_r2r_buf_level_cmd(VDISP_CH_T *pstVdispCh,
											   UINT32 buf_level)
{
	UINT8 u8VdispCh = pstVdispCh->u8VdispCh;

	log_info("[Vdisp%d] Set R2R buf level %d\n", u8VdispCh, buf_level);
	PTS_SetR2RNums(pstVdispCh->pstPts, buf_level);
}

inline static void vdisp_freeze_cmd(VDISP_CH_T *pstVdispCh, UINT32 u32OnOff)
{
	UINT8 u8VdispCh = pstVdispCh->u8VdispCh;

	log_info("[Vdisp%d] Freeze %d\n", u8VdispCh, u32OnOff);
	pstVdispCh->Status.bFreeze = (BOOLEAN)u32OnOff;
	/* Set freeze command information to deif */
	DE_IF_SetFreezeCmd(u8VdispCh, (BOOLEAN)u32OnOff);
}

inline static void vdisp_freeze_pts_cmd(VDISP_CH_T *pstVdispCh, enum vdisp_freeze_type type, UINT32 target_pts)
{
	UINT8 u8VdispCh = pstVdispCh->u8VdispCh;

	log_info("[Vdisp%d] Freeze %s %d\n"
			, u8VdispCh, type==1? "ON with PTS" : "OFF"
			, target_pts);
	pstVdispCh->freeze_target_pts.freeze_type = type;
	pstVdispCh->freeze_target_pts.target_pts = target_pts;
	if (type == VDISP_UNFREEZE) {
		vdisp_freeze_cmd(pstVdispCh, FREEZE_OFF);
	}
}

inline static void vdisp_set_speed_cmd(VDISP_CH_T *pstVdispCh, SINT32 speed_fp,
									   UINT32 u32FullDispTrick)
{
	UINT8 u8VdispCh = pstVdispCh->u8VdispCh;
	unsigned long long speed = speed_fp; // need sign extension
	int i32Speed;

	/* convert from fixed point to 1000 based speed */
	speed = speed * 1000;
	do_div(speed, 0x10000);
	i32Speed = (int)speed;

	log_info("[Vdisp%d] Set Speed: %d\n", u8VdispCh, i32Speed);

	if (i32Speed == 0) {
		log_info("[Vdisp%d] stop..\n", u8VdispCh);
		vdisp_pause_cmd(pstVdispCh);
	} else {
		log_info("[Vdisp%d] start..\n", u8VdispCh);
		vdisp_start_cmd(pstVdispCh);
	}
	VRATE_SetSpeed(u8VdispCh, i32Speed, (BOOLEAN)u32FullDispTrick);
	// For Full disp trick, we reset basetime info
	// when speed is changed.
	// because basetime info is putted in DQ when its pushed
	// but if the speed is changed, new base time is sent also.
	// so we need to reset the old information of basetime.
	if (DISP_Q_NumActive(u8VdispCh)) {
		DISP_Q_Reset_Basetime((int)u8VdispCh);
	}
	// this case is for the case where there is a frame already poped
	// but lipsync check is not completed.
	// In this case, reset the basetime value to apply new basetime.
	if (pstVdispCh->stSyncFrame.eState == SYNC_FRM_READY) {
		pstVdispCh->stSyncFrame.stDqFrame.ui32BT = 0xFFFFFFFF;
		pstVdispCh->stSyncFrame.stDqFrame.ui32BP = 0xFFFFFFFF;
	}
#if defined(CHIP_NAME_e60)
	// for full disp trick mode in resolution over 4k.
	// we control the display buf count 1 -> 2. (2020.06.24)
	if (!DE_IF_SetClrBufCnt(pstVdispCh->Config.ui8DeIfCh, (BOOLEAN)u32FullDispTrick)) {
		log_info("[Vdisp%d] Fail to set clr_buf count\n", u8VdispCh);
	}
#endif
}

void VDISP_RunCmd(UINT8 u8VdispCh)
{
	VDISP_CMD_T stCmd;
	VDISP_CH_T *pstVdispCh;

	if (u8VdispCh >= VDISP_NUM_OF_CH) {
		log_error("[Vdisp%d][Err] %s\n", u8VdispCh, __FUNCTION__);
		return;
	}
	pstVdispCh = _VDISP_GetHandler(u8VdispCh);
	if (pstVdispCh == NULL) {
		log_error("[Vdisp%d][ERR] NULL vdisp struct\n", u8VdispCh);
		return;
	}
	while (VDISP_GetCmdQ(u8VdispCh, &stCmd) == TRUE) {
		switch (stCmd.eCmdType) {
		case VDISP_CMD_STEP:
			vdisp_step_cmd(pstVdispCh);
			break;
		case VDISP_CMD_PLAY:
			vdisp_start_cmd(pstVdispCh);
			break;
		case VDISP_CMD_PAUSE:
			vdisp_pause_cmd(pstVdispCh);
			break;
		case VDISP_CMD_RESET:
			vdisp_reset_cmd(pstVdispCh);
			break;
		case VDISP_CMD_FLUSH:
			vdisp_flush_cmd(pstVdispCh);
			break;
		case VDISP_CMD_FLUSH_ALL:
			vdisp_flush_all_cmd(pstVdispCh);
			break;
		case VDISP_CMD_REPEAT:
			vdisp_repeat_cmd(pstVdispCh, stCmd.u32Param);
			break;
		case VDISP_CMD_FREEZE:
			vdisp_freeze_cmd(pstVdispCh, stCmd.u32Param);
			break;
		case VDISP_CMD_FREEZE_PTS:
			vdisp_freeze_pts_cmd(pstVdispCh, stCmd.u32Param, stCmd.u32Param_2);
			break;
		case VDISP_CMD_SET_OUT:
			vdisp_set_outport_cmd(pstVdispCh, stCmd.u32Param);
			break;
		case VDISP_CMD_SET_CLKSRC:
			vdisp_set_clksrc_cmd(pstVdispCh, stCmd.u32Param);
			break;
		case VDISP_CMD_SET_DISPOFFSET:
			vdisp_set_displayOffset_cmd(pstVdispCh, stCmd.u32Param);
			break;
		case VDISP_CMD_SET_CONFIG_FR:
			vdisp_set_configfr_cmd(pstVdispCh, stCmd.u32Param);
			break;
		case VDISP_CMD_SET_FREERUN_THOLD:
			vdisp_set_freerunthold_cmd(pstVdispCh, stCmd.u32Param);
			break;
		case VDISP_CMD_SET_MATCHMODE:
			vdisp_set_matchmode_cmd(pstVdispCh, stCmd.u32Param);
			break;
		case VDISP_CMD_SET_MAXQLEN:
			vdisp_set_maxqlen_cmd(pstVdispCh, stCmd.u32Param);
			break;
		case VDISP_CMD_SET_R2R_BUF_LEVEL:
			vdisp_set_r2r_buf_level_cmd(pstVdispCh, stCmd.u32Param);
			break;
		case VDISP_CMD_SET_SPEED:
			vdisp_set_speed_cmd(pstVdispCh, stCmd.si32Param_3, stCmd.u32Param);
			break;
		case VDISP_CMD_NONE:
		default:
			log_error("[Vdisp%d-%d][Err] Cmd: %d, (%d)\n", u8VdispCh,
					  pstVdispCh->State, stCmd.eCmdType, __LINE__);
			break;
		}
	}
}
