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

#ifndef _VDEC_VDISP_PRIV_H_
#define _VDEC_VDISP_PRIV_H_
/*----------------------------------------------------------------------------------------
 *   File Inclusions
 *---------------------------------------------------------------------------------------*/
#include "vdisp_drv.h"
#include "pts_drv.h"
#include "vdec_rate.h"
#include <linux/list.h>
/*----------------------------------------------------------------------------------------
 *   Constant Definitions
 *---------------------------------------------------------------------------------------*/
#define VDISP_NUM_OF_CMD_Q 0x20

/*----------------------------------------------------------------------------------------
 *   Type Definitions
 *---------------------------------------------------------------------------------------*/
typedef enum {
	VDISP_CMD_NONE = 0,
	VDISP_CMD_PLAY,
	VDISP_CMD_STEP,
	VDISP_CMD_PAUSE,
	VDISP_CMD_RESET,
	VDISP_CMD_FLUSH,
	VDISP_CMD_FLUSH_ALL,
	VDISP_CMD_REPEAT,
	VDISP_CMD_FREEZE,
	VDISP_CMD_FREEZE_PTS,
	VDISP_CMD_SET_OUT,
	VDISP_CMD_SET_CLKSRC,
	VDISP_CMD_SET_DISPOFFSET,
	VDISP_CMD_SET_CONFIG_FR,
	VDISP_CMD_SET_FREERUN_THOLD,
	VDISP_CMD_SET_MATCHMODE,
	VDISP_CMD_SET_MAXQLEN,
	VDISP_CMD_SET_R2R_BUF_LEVEL,
	VDISP_CMD_SET_SPEED,
	VDISP_CMD_UINT32 = 0x20110915
} VDISP_CMD_TYPE_E;

typedef struct {
	VDISP_CMD_TYPE_E eCmdType;
	UINT32 u32Param;
	UINT32 u32Param_2;
	SINT32 si32Param_3;
} VDISP_CMD_T;

enum freeze_onoff { FREEZE_OFF = 0, FREEZE_ON };

typedef enum {
	VDISP_NULL = 0,
	VDISP_PLAY = 10,
	VDISP_PAUSE = 20,
	VDISP_CLOSE = 30,
	VDISP_STATE_UINT32 = 0x20110716
} E_VDISP_STATE_T;

struct _VDISP_CH_T;
typedef struct _VDISP_CH_T VDISP_CH_T;

typedef struct {
	enum {
		SYNC_FRM_INVALID,
		SYNC_FRM_INACTIVE,
		SYNC_FRM_READY,
		SYNC_FRM_ACTIVE
	} eState;

	UINT32 u32PTS;
	UINT32 u32FrameRateRes;
	UINT32 u32FrameRateDiv;
	S_DISPQ_BUF_T stDqFrame;
} SYNC_FRAME_T;

struct _VDISP_CH_T {
	E_VDISP_STATE_T State;
	UINT8 u8VdispCh;
	VDISP_CLK_SRC eClkSrc;
	UINT32 u32PrePts;
	UINT32 u32PreOrgPts;
	/* stc info */
	UINT32 u32PreStc;
	UINT32 u32CurStc;
	UINT8 u8SameStcCnt;
	BOOLEAN bNoPCR;

	UINT32 u32PreDispPeriod;
	S_DISPQ_BUF_T stNextFrame;
	S_DISPQ_BUF_T stCurFrame;
	BOOLEAN bValidCurFrame;
	BOOLEAN bValidNextFrame;
	SYNC_FRAME_T stSyncFrame;
	UINT32 n_diff_sum;
	SINT32 diff_sum;
	SINT32 diff_var;
	UINT32 u32PhaseErrorCnt;
	SINT32 i32PhaseShift;
	SINT32 i32VsyncDiff;
	BOOLEAN is_film_mode;
	BOOLEAN film_mode_cnt;
	UINT32 lt_rate;
	SINT32 lt_rate_cnt;
	UINT32 lt_rate_strat;
	UINT32 dq_enq_cnt;
	UINT32 ui32UnderrunCnt;
	UINT32 ui32UnderrunCntThold;
	UINT32 ui32BT;
	UINT32 ui32BP;
	UINT32 ui32DbgCnt;
	UINT32 ui32EmptyCnt;
	UINT32 vsync_xtimes;
	PTS_T *pstPts;
	struct {
		enum vdisp_freeze_type freeze_type;
		UINT32 target_pts;
	} freeze_target_pts;
	struct {
		UINT8 ui8DeIfCh;
		UINT8 u8VSyncCh;
	} Config;
	struct {
		VDISP_CMD_T astCmd[VDISP_NUM_OF_CMD_Q];
		volatile UINT32 u32WrIndex;
		volatile UINT32 u32RdIndex;
	} CmdQ;
	struct {
		BOOLEAN bFreeze;
		VDISP_STATUS_CB fpStatus;
	} Status;
	/* reference one frame early */
	S_DISPQ_BUF_T stRefFrame;
	UINT32 ui32PrevDispInfo;
	BOOLEAN bFlushState;
	UINT32 ui32FlushAge;
	/* extra data address */
	struct list_head hma_vdec_pool_list;
	unsigned int disp_mode;
	struct {
		// number of vsync interrupt per frame
		UINT8 u8TicksPerFrame;
		UINT8 u8CurTickIdx;
		UINT32 u32FrameRateRes;
		UINT32 u32FrameRateDiv;
		UINT32 u32FrameRate;
	} Gav;
	UINT32 u32nFrame;
	spinlock_t extra_data_list_lock;
	spinlock_t stLock;
};
VDISP_CH_T *_VDISP_GetHandler(UINT8 u8VdispCh);
BOOLEAN _VDISP_Q_Pop(UINT8 u8VdispCh, S_DISPQ_BUF_T *pstDqFrame);
void _VDISP_ClearFrame(VDISP_CH_T *pstVdispCh, DISPQ_FRM_T *buffer);
void _VDISP_FlushFrames(VDISP_CH_T *pstVdispCh);
void _VDISP_FlushAgedFrames(VDISP_CH_T *pstVdispCh);

#endif
