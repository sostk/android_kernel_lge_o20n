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
 * date       2011.04.09
 * note       Additional information.
 *
 * @addtogroup lg115x_vdec
 * @{
 */

/*------------------------------------------------------------------------------
 *   Control Constants
 *----------------------------------------------------------------------------*/
#define LOG_NAME vdec_de_if
#define LOG_LEVEL log_level_error
#define DE_IF_DST_NONE 0xFF
#define NUM_OF_CLRFRM 4
/*------------------------------------------------------------------------------
 *   File Inclusions
 *----------------------------------------------------------------------------*/
#include <linux/kernel.h>
#include <linux/seq_file.h>
#include <linux/module.h>
#include <linux/slab.h> /* kzalloc(), kfree() */
#include <asm/string.h> // memset
#include "hal/de_ipc.h"
#include "hal/top_rc.h"
#include "hal/vsync.h"
#include "de_if_drv.h"
#include "vsync_drv.h"
#include "log.h"

/*------------------------------------------------------------------------------
 *   Constant Definitions
 *----------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
 *   Macro Definitions
 *----------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
 *   Type Definitions
 *----------------------------------------------------------------------------*/
typedef enum {
	DEIF_HAL_IDLE_CH,
	DEIF_HAL_ACTIVE_CH,
} DE_IF_CH_STATE_E;

typedef struct {
	BOOLEAN valid;
	DISPQ_FRM_T frm_info;
	UINT16 scan_type;
	UINT16 freeze;
	UINT32 update_info;
} DE_IF_FRM_T;

typedef struct {
	UINT8 ui8TargetDe;
	BOOLEAN bFreezeCmd;
	DE_IF_FRM_T *cur_frm;
	DE_IF_FRM_T *next_frm;
	DE_IF_FRM_T *clr_frm[NUM_OF_CLRFRM];
	DE_IF_FRM_T frames[NUM_OF_CLRFRM + 1 + 1]; // clear 4, cur 1, next 1
	UINT8 u8DeIfCh;
	UINT8 u8VsyncCh;
	enum { DE_IF_CLOSE, DE_IF_OPEN } eState;
	BOOLEAN bFlushAll;
	UINT32 ui32FieldCount;
	BOOLEAN bIsVdoRdDone;
	SINT8 repeat_cnt;
	UINT8 ui8VdoStillRdCnt;
	void *priv;
	int run_in_lite_model;
	UINT32 ui32DpbMapMode;
	UINT8 ui8ClrBufCnt;
	UINT8 ui8PrevClrBufCnt;
	BOOLEAN is_change_buf_cnt;
	UINT32 ui32MaxRes;
	UINT32 ui32DispMode;
	UINT32 ui32Vsync_xtimes;
} S_DE_IF_DB_T;

typedef S_DE_IF_DB_T DE_IF_T;

/*------------------------------------------------------------------------------
 *   External Function Prototype Declarations
 *----------------------------------------------------------------------------*/
// TODO : add callback fn registeration & get rid of reverse reference!!
extern void _VDISP_DispDone_Callback(void *priv, DISPQ_FRM_T *pstClrFrm);
extern SINT32 VRATE_GetSpeed(UINT8 ui8SyncCh);
static DE_IF_T *DE_IF_GetHandler(UINT8 u8DeIfCh);
BOOLEAN DE_IF_SetCurrFrame(UINT8 u8DeIfCh, DISPQ_FRM_T *psDisBuf);
/*------------------------------------------------------------------------------
 *   External Variables
 *----------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
 *   global Functions
 *----------------------------------------------------------------------------*/
static void DE_IF_NotiVdoReadDone(UINT8 u8DeIfCh);
/*------------------------------------------------------------------------------
 *   global Variables
 *----------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
 *   Static Function Prototypes Declarations
 *----------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
 *   Static Variables
 *----------------------------------------------------------------------------*/
static DE_IF_T *gpstDeIf[DEIF_NUM_OF_CH];
#if 0 //!defined (CHIP_NAME_m19) && defined (__XTENSA__)
static S_DE_IPC_T	gstDeIpc[DE_IPC_NUM_OF_CH] __attribute__((section(".dram0_bss.bss")));
#else
static S_DE_IPC_T gstDeIpc[DE_IPC_NUM_OF_CH];
#endif
static BOOLEAN gHfrDualDeipcCh[DEIF_NUM_OF_CH];

/* module param For Debugging */
static int gDbgNDisp = -1;
module_param_named(n_frm_disp, gDbgNDisp, int, 0644);
static int gQuardDisplayMode = 0;
module_param(gQuardDisplayMode, int, 0644);
/* For Handshaking waiting threshold */
static int gHskWaitThreshld = 1;
module_param(gHskWaitThreshld, int, 0644);
/* for control clr buf cnt in case of full disp trick */
static int gClrBufCntFullDisp = 0;
module_param(gClrBufCntFullDisp, int, 0644);

#define _swap_frame(a, b)                                                      \
	do {                                                                       \
		DE_IF_FRM_T *t;                                                        \
		t = a;                                                                 \
		a = b;                                                                 \
		b = t;                                                                 \
	} while (0)
#define CLR_BUF_CNT_FULLDISP ((gClrBufCntFullDisp) ? (gClrBufCntFullDisp) : (2))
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
static DE_IF_T *DE_IF_GetHandler(UINT8 u8DeIfCh)
{
	if (u8DeIfCh >= DEIF_NUM_OF_CH) {
		log_error("[DE_IF%d] wrong channel!\n", u8DeIfCh);
		return NULL;
	}
	if (gpstDeIf[u8DeIfCh] == NULL)
		return NULL;

	return (gpstDeIf[u8DeIfCh]);
}

static void _deif_clear_frame(DE_IF_T *pstDeIf, UINT8 u8NumofClr)
{
	if (pstDeIf && ((u8NumofClr > 0) && (u8NumofClr <= NUM_OF_CLRFRM)) &&
		(pstDeIf->clr_frm[u8NumofClr - 1]) &&
		(pstDeIf->clr_frm[u8NumofClr - 1]->valid) &&
		(pstDeIf->clr_frm[u8NumofClr - 1]->frm_info.ui32FrameIdx != 0xFF)) {
		log_user1(
				"clear Idx_%2d(0x%x) after %d-vsync !!\n",
				pstDeIf->clr_frm[u8NumofClr - 1]->frm_info.ui32FrameIdx,
				pstDeIf->clr_frm[u8NumofClr - 1]->frm_info.ui32Y_FrameBaseAddr,
				u8NumofClr);
		_VDISP_DispDone_Callback(pstDeIf->priv,
								 &pstDeIf->clr_frm[u8NumofClr - 1]->frm_info);
		pstDeIf->clr_frm[u8NumofClr - 1]->valid = FALSE;
	}
}

static void _DE_IF_Reset(UINT8 u8DeIfCh)
{
	DE_IF_T *pstDeIf;
	DISPQ_FRM_T *frm_info;
	UINT8 i = 0;

	if (u8DeIfCh >= DEIF_NUM_OF_CH) {
		log_error("[DE_IF%d] wrong channel!\n", u8DeIfCh);
		return;
	}
	pstDeIf = DE_IF_GetHandler(u8DeIfCh);
	if (pstDeIf == NULL) {
		log_error("[DE_IF%d] NULL DE_IF Struct\n", u8DeIfCh);
		return;
	}
	pstDeIf->u8DeIfCh = u8DeIfCh;
	pstDeIf->ui8TargetDe = DE_IF_DST_NONE;
	pstDeIf->bFreezeCmd = FALSE;
	pstDeIf->u8VsyncCh = 0xFF;
	pstDeIf->bIsVdoRdDone = TRUE;
	pstDeIf->bFlushAll = FALSE;
	pstDeIf->ui32FieldCount = 0xFFFFFFFF;
	pstDeIf->cur_frm = &pstDeIf->frames[0];
	pstDeIf->cur_frm->valid = FALSE;
	pstDeIf->next_frm = &pstDeIf->frames[1];
	pstDeIf->next_frm->valid = FALSE;
	memset((void *)pstDeIf->cur_frm, 0x0, sizeof(DE_IF_FRM_T));
	pstDeIf->cur_frm->scan_type = 0x3;
	pstDeIf->ui32DpbMapMode = 0xFF;
	pstDeIf->ui8ClrBufCnt = 3;
	pstDeIf->ui8PrevClrBufCnt = 1;
	pstDeIf->is_change_buf_cnt = FALSE;

	// Reset Display Queue struct
	frm_info = &pstDeIf->cur_frm->frm_info;
	frm_info->ui32FrameIdx = 0xFF;
	frm_info->ui32DpbMapMode = 0xFF;
	// Reset clear frame info
	for (i = 0; i < NUM_OF_CLRFRM; i++) {
		pstDeIf->clr_frm[i] = &pstDeIf->frames[i + 2];
		pstDeIf->clr_frm[i]->valid = FALSE;
		pstDeIf->clr_frm[i]->frm_info.ui32FrameIdx = 0xFF;
	}
}

static void _DE_IPC_Disconnect(UINT8 u8DeIpcCh)
{
	S_DE_IPC_T *psDeIpc = NULL;

	if (u8DeIpcCh >= DE_IPC_NUM_OF_CH) {
		log_user2("[DE_IF][USER] wrong IPC channel! %d\n", u8DeIpcCh);
		return;
	}
	// Reset DE IPC struct
	psDeIpc = &(gstDeIpc[u8DeIpcCh]);
	memset((void *)psDeIpc, 0x0, sizeof(S_DE_IPC_T));
	psDeIpc->ui32FrameIdx = 0xFF;
	psDeIpc->eDisplayMode = 0x3;
	psDeIpc->eDpbMapType = 0xFF;
	psDeIpc->i32Speed = 1000;
	psDeIpc->bIsDisconnection = TRUE;
	// Call DE IPC function for sending NULL IPC
	if (u8DeIpcCh < DE_IPC_NUM_OF_CH) {
		DE_IPC_HAL_SetNewFrame(u8DeIpcCh, psDeIpc);
		DE_IPC_HAL_Update(u8DeIpcCh, psDeIpc);
	}
}

static void _DE_IPC_Reset(UINT8 u8DeIpcCh)
{
	S_DE_IPC_T *psDeIpc = NULL;

	if (u8DeIpcCh >= DE_IPC_NUM_OF_CH) {
		log_user2("[DE_IF][USER] wrong IPC channel! %d\n", u8DeIpcCh);
		return;
	}
	// Reset DE IPC struct
	psDeIpc = &(gstDeIpc[u8DeIpcCh]);
	memset((void *)psDeIpc, 0x0, sizeof(S_DE_IPC_T));
	psDeIpc->ui32FrameIdx = 0xFF;
	psDeIpc->eDisplayMode = 0x3;
	psDeIpc->eDpbMapType = 0xFF;
	psDeIpc->i32Speed = 1000;
	psDeIpc->bFlush = FALSE;
	psDeIpc->ui32FrameCnt = 0;
	psDeIpc->bChangeDispMode = FALSE;
	psDeIpc->bSVP = FALSE;
	psDeIpc->ui32Y_FrameBaseAddr = 0;
	psDeIpc->ui32C_FrameBaseAddr = 0;
	psDeIpc->ui32Y_FrameBaseAddr_org = 0;
	psDeIpc->ui32C_FrameBaseAddr_org = 0;
	psDeIpc->eHfrMode = DE_IPC_HFR_NONE;

	// Call DE IPC function for sending NULL IPC
	if (u8DeIpcCh < DE_IPC_NUM_OF_CH) {
		DE_IPC_HAL_SetNewFrame(u8DeIpcCh, psDeIpc);
		DE_IPC_HAL_Update(u8DeIpcCh, psDeIpc);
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

void DE_IF_Init(void)
{
	UINT8 u8DeIpcCh;
	S_DE_IPC_T *psDeIpc = NULL;

	log_noti("[DE_IF][DBG] DE IF Init\n");

	DE_IPC_HAL_Init();
	DE_IPC_HAL_RegisterCallback(DE_IF_NotiVdoReadDone);
	for (u8DeIpcCh = 0; u8DeIpcCh < DE_IPC_NUM_OF_CH; u8DeIpcCh++) {
		psDeIpc = &(gstDeIpc[u8DeIpcCh]);
		psDeIpc->bIsDisconnection = FALSE;
		_DE_IPC_Reset(u8DeIpcCh);
	}
}

void DE_IF_SetPrivateData(UINT8 u8DeIfCh, void *priv)
{
	DE_IF_T *pstDeIf = NULL;

	if (u8DeIfCh >= DEIF_NUM_OF_CH) {
		log_error("[DE_IF%d] wrong channel!\n", u8DeIfCh);
		return;
	}
	pstDeIf = DE_IF_GetHandler(u8DeIfCh);
	if (pstDeIf == NULL) {
		log_error("[DE_IF%d] NULL DE_IF Struct\n", u8DeIfCh);
		return;
	}
	pstDeIf->priv = priv;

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
BOOLEAN DE_IF_Open(UINT8 u8DeIfCh, struct DEIF_OpenParam *param)
{
	if (u8DeIfCh >= DEIF_NUM_OF_CH) {
		log_error("[DE_IF%d] wrong channel!\n", u8DeIfCh);
		return FALSE;
	}
	if (gpstDeIf[u8DeIfCh] == NULL) {
		gpstDeIf[u8DeIfCh] = kzalloc(sizeof(DE_IF_T), GFP_KERNEL);
		if (gpstDeIf[u8DeIfCh] == NULL) {
			log_error("[DE_IF%d] DE_IF Struct Alloc FAIL !!\n", u8DeIfCh);
			return FALSE;
		}
		gpstDeIf[u8DeIfCh]->eState = DE_IF_OPEN;
		_DE_IF_Reset(u8DeIfCh);
		// save disp_mode
		gpstDeIf[u8DeIfCh]->ui32DispMode = param->disp_mode_flags;
		// save model information
		gpstDeIf[u8DeIfCh]->run_in_lite_model = param->deif_run_in_lite_model;
		gpstDeIf[u8DeIfCh]->ui32DpbMapMode = param->dpb_map_mode;
		gHfrDualDeipcCh[u8DeIfCh] = FALSE;
#if !defined(CHIP_NAME_e60)
		if (gpstDeIf[u8DeIfCh]->ui32DispMode & DEIF_MODE_HFR)
			gHfrDualDeipcCh[u8DeIfCh] = TRUE;
#endif
		gpstDeIf[u8DeIfCh]->ui8ClrBufCnt = 3;
		if ((gpstDeIf[u8DeIfCh]->ui32DispMode & DEIF_MODE_DOLBY) &&
			(gpstDeIf[u8DeIfCh]->ui32DispMode & DEIF_MODE_HFR)) {
			if (gHfrDualDeipcCh[u8DeIfCh])
				gpstDeIf[u8DeIfCh]->ui8ClrBufCnt = 4;
			else
				gpstDeIf[u8DeIfCh]->ui8ClrBufCnt = 2;
		} else if ((gpstDeIf[u8DeIfCh]->ui32DispMode & DEIF_MODE_DOLBY) ||
				   (gpstDeIf[u8DeIfCh]->ui32DispMode & DEIF_MODE_HFR) ||
				   (gpstDeIf[u8DeIfCh]->ui32DispMode &
					DEIF_MODE_HFR_INTERNAL)) {
			gpstDeIf[u8DeIfCh]->ui8ClrBufCnt = 2;
		} else if (gpstDeIf[u8DeIfCh]->run_in_lite_model ||
				   (gpstDeIf[u8DeIfCh]->ui32DpbMapMode == DISPQ_AV1_MAP) ||
				   (gpstDeIf[u8DeIfCh]->ui32DpbMapMode ==
					DISPQ_AV1_10BIT_MAP) ||
				   (gpstDeIf[u8DeIfCh]->ui32DispMode & DEIF_MODE_8K) ||
				   (gpstDeIf[u8DeIfCh]->ui32DispMode & DEIF_MODE_LOW_DELAY)) {
			gpstDeIf[u8DeIfCh]->ui8ClrBufCnt = 1;
		}
		gpstDeIf[u8DeIfCh]->ui32MaxRes = param->max_resolution;

		log_noti("[DE_IF%d][DBG] DE IF Open (model : %s)\n", u8DeIfCh,
				 (gpstDeIf[u8DeIfCh]->run_in_lite_model == 1) ? "LITE" : "ADV");
		log_noti("[DE_IF%d][DBG] Set Disp Mode %d\n", u8DeIfCh,
				 gpstDeIf[u8DeIfCh]->ui32DispMode);
	} else {
		log_error("[DE_IF%d] Already alloc vdisp channel !!\n", u8DeIfCh);
		return FALSE;
	}

	return TRUE;
}

BOOLEAN DE_IF_SetClrBufCnt(UINT8 u8DeIfCh, BOOLEAN bIsFullDisp)
{
	DE_IF_T *pstDeIf = NULL;
	SINT32 speed;
	int i;

	if (u8DeIfCh >= DEIF_NUM_OF_CH) {
		log_error("[DE_IF%d][Err] wrong channel!\n", u8DeIfCh);
		return FALSE;
	}
	pstDeIf = DE_IF_GetHandler(u8DeIfCh);
	if (pstDeIf == NULL) {
		log_error("[DE_IF%d] DE_IF Struct is NULL !!!\n", u8DeIfCh);
		return FALSE;
	}
	speed = VRATE_GetSpeed(u8DeIfCh);
	log_noti("[DE_IF][Noti] is_full_disp %d, disp_buf_cnt %d"
			 ", is_change_buf_cnt %d, speed %d\n",
			 bIsFullDisp, pstDeIf->ui8ClrBufCnt, pstDeIf->is_change_buf_cnt,
			 speed);
	// if speed is x0 or x1, change the fullDispmode to flase
	if (bIsFullDisp && (speed <= 1000)) {
		bIsFullDisp = FALSE;
	}
	if (bIsFullDisp && (pstDeIf->ui8ClrBufCnt < CLR_BUF_CNT_FULLDISP)) {
		pstDeIf->ui8PrevClrBufCnt = pstDeIf->ui8ClrBufCnt;
		pstDeIf->ui8ClrBufCnt = CLR_BUF_CNT_FULLDISP; // 2
		pstDeIf->is_change_buf_cnt = TRUE;
	} else if (!bIsFullDisp && pstDeIf->is_change_buf_cnt) {
		// if there is a frame in clear buf, clear that frame.
		for (i = pstDeIf->ui8PrevClrBufCnt + 1; i <= CLR_BUF_CNT_FULLDISP;
			 i++) {
			if (pstDeIf->clr_frm[i - 1]->valid) {
				_deif_clear_frame(pstDeIf, i);
			}
		}
		pstDeIf->ui8ClrBufCnt = pstDeIf->ui8PrevClrBufCnt;
		pstDeIf->is_change_buf_cnt = FALSE;
	}

	return TRUE;
}

UINT8 DE_IF_SetTargetDe(UINT8 u8DeIfCh, UINT8 ui8TargetDe, BOOLEAN bIsConnect)
{
	DE_IF_T *pstDeIf;

	/* Check invalid instance number */
	if (u8DeIfCh >= DEIF_NUM_OF_CH || ui8TargetDe >= VSYNC_NUM_OF_CH) {
		log_error("[DE_IF][Err] Invalid channel num Inst %d, out %d\n",
				  u8DeIfCh, ui8TargetDe);
		return 0xFF;
	}
	log_user2("[DE_IF][DBG] Inst %d Target %d %s !!\n", u8DeIfCh, ui8TargetDe,
			  bIsConnect ? "CONNECT" : "DISCONNECT");

	pstDeIf = DE_IF_GetHandler(u8DeIfCh);
	if (pstDeIf == NULL) {
		if (!bIsConnect) {
			// After VDISP_Close
			// In case of disconnection,
			// we set disconnection information in DEIPC
			_DE_IPC_Disconnect(ui8TargetDe);
			if (gHfrDualDeipcCh[u8DeIfCh])
				_DE_IPC_Disconnect(1 - ui8TargetDe);
		}
		/* this case is instance is closed already or not prepared yet */
		log_user2("[DE_IF%d] DE_IF Struct is NULL !!!\n", u8DeIfCh);
		return 0xFF;
	}
	/* disconnection */
	if (!bIsConnect) {
		/* no instance free, only disconnection of outport */
		pstDeIf->ui8TargetDe = DE_IF_DST_NONE;
		// In case of disconnection,
		// we set disconnection information in DEIPC
		_DE_IPC_Disconnect(ui8TargetDe);
		if (gHfrDualDeipcCh[u8DeIfCh])
			_DE_IPC_Disconnect(1 - ui8TargetDe);

		return 0xFF;
	} /* Connection */
	else {
		if ((pstDeIf->ui8TargetDe != ui8TargetDe) &&
			(ui8TargetDe < DE_IPC_NUM_OF_CH)) {
			/* set target de */
			pstDeIf->ui8TargetDe = ui8TargetDe;
			/* set current frame if current frame is existed
			   in case of app switching */
			if (pstDeIf->cur_frm->valid) {
				if (DE_IF_SetCurrFrame(u8DeIfCh, &pstDeIf->cur_frm->frm_info)) {
					DE_IF_UpdateDisplay(u8DeIfCh);
				} else {
					/* In abnormal case, send null ipc */
					_DE_IPC_Reset(pstDeIf->ui8TargetDe);
					if (gHfrDualDeipcCh[u8DeIfCh]) {
						_DE_IPC_Reset(1 - pstDeIf->ui8TargetDe);
					}
				}
			}
		}
		DE_IPC_HAL_Open(pstDeIf->ui8TargetDe);
		if (gHfrDualDeipcCh[u8DeIfCh]) {
			DE_IPC_HAL_Open(1 - pstDeIf->ui8TargetDe);
		}
		return pstDeIf->ui8TargetDe;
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
void DE_IF_Close(UINT8 u8DeIfCh)
{
	DE_IF_T *pstDeIf = NULL;

	if (u8DeIfCh >= DEIF_NUM_OF_CH) {
		log_error("[DE_IF%d][Err] wrong channel!\n", u8DeIfCh);
		return;
	}
	pstDeIf = DE_IF_GetHandler(u8DeIfCh);
	if (pstDeIf == NULL) {
		log_error("[DE_IF%d] Already NULL DE_IF Struct\n", u8DeIfCh);
		return;
	}

	/* For Null DE IPC */
	_DE_IPC_Reset(pstDeIf->ui8TargetDe);
	DE_IPC_HAL_Close(pstDeIf->ui8TargetDe);
	/* HFR mode */
	if (gHfrDualDeipcCh[u8DeIfCh]) {
		_DE_IPC_Reset(1 - pstDeIf->ui8TargetDe);
		DE_IPC_HAL_Close(1 - pstDeIf->ui8TargetDe);
		/* In case of HFR mode, we should clear clr_frame */
		if (pstDeIf->clr_frm[0]->valid) {
			log_user1("clear Idx_%2d In close !!\n",
					  pstDeIf->clr_frm[0]->frm_info.ui32FrameIdx);
			pstDeIf->clr_frm[0]->frm_info.ui32DispResult = DISP_RESULT_SUCCESS;
			_VDISP_DispDone_Callback(pstDeIf->priv,
									 &pstDeIf->clr_frm[0]->frm_info);
		}
	}
	/* free memory of deif struct */
	kfree(pstDeIf);
	gpstDeIf[u8DeIfCh] = NULL;
	/* reset special disp mode */
	log_noti("[DE_IF%d][DBG] DE IF Close\n", u8DeIfCh);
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
void DE_IF_RepeatFrame(UINT8 u8DeIfCh, UINT8 u8nTimes)
{
	DE_IF_T *pstDeIf = NULL;

	if (u8DeIfCh >= DEIF_NUM_OF_CH) {
		log_error("wrong DE IF channel %d\n", u8DeIfCh);
		return;
	}
	pstDeIf = DE_IF_GetHandler(u8DeIfCh);
	if (pstDeIf == NULL) {
		log_error("[DE_IF%d] NULL DE_IF Struct\n", u8DeIfCh);
		return;
	}

	if (u8nTimes != 0) {
		pstDeIf->repeat_cnt = -(u8nTimes);
		log_noti("ch %d repeat %d frames\n", u8DeIfCh, u8nTimes);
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
UINT32 DE_IF_GetRunningFrameIndex(UINT8 u8DeIfCh)
{
	DE_IF_T *pstDeIf;

	if (u8DeIfCh >= DEIF_NUM_OF_CH) {
		log_error("[DE_IF] wrong ch number %d\n", u8DeIfCh);
		return 0xFF;
	}
	pstDeIf = DE_IF_GetHandler(u8DeIfCh);
	if (pstDeIf == NULL) {
		log_error("[DE_IF%d] NULL DE_IF Struct\n", u8DeIfCh);
		return 0xFF;
	}

	return (pstDeIf->cur_frm->frm_info.ui32FrameIdx);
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

static UINT32 _get_nth_field(UINT32 u32PicScanType, UINT32 u32nThField)
{
	UINT32 u32FieldType;

	switch (u32PicScanType) {
	case DISPQ_SCAN_PROG:
		u32FieldType = DE_IPC_FRAME;
		break;

	case DISPQ_SCAN_TFF:
		if (u32nThField == 0)
			u32FieldType = DE_IPC_TOP_FIELD;
		else
			u32FieldType = DE_IPC_BOTTOM_FIELD;
		break;

	case DISPQ_SCAN_BFF:
		if (u32nThField == 0)
			u32FieldType = DE_IPC_BOTTOM_FIELD;
		else
			u32FieldType = DE_IPC_TOP_FIELD;
		break;

	default:
		u32FieldType = DE_IPC_FRAME;
		log_error("[DE_IF][Err] Picture Scan Type:%d, Frame Idx:%d\n",
				  u32PicScanType, u32nThField);
		break;
	}

	return u32FieldType;
}

inline BOOLEAN DE_IF_IsNeedNewFrame(UINT8 u8DeIfCh)
{
	DE_IF_T *pstDeIf = NULL;
	BOOLEAN bRet = TRUE;

	if (u8DeIfCh >= DEIF_NUM_OF_CH) {
		log_error("[DE_IF%d] wrong ch num\n", u8DeIfCh);
		return FALSE;
	}
	pstDeIf = DE_IF_GetHandler(u8DeIfCh);
	if (pstDeIf == NULL) {
		log_error("[DE_IF%d] NULL DE_IF Struct\n", u8DeIfCh);
		return FALSE;
	}

	if (pstDeIf->ui8TargetDe == DE_IF_DST_NONE)
		return TRUE;

	if (pstDeIf->next_frm->valid) {
		bRet = FALSE;
	} else if (pstDeIf->cur_frm->valid &&
			   pstDeIf->ui32FieldCount <
					   pstDeIf->cur_frm->frm_info.ui32DisplayPeriod) {
		bRet = FALSE;
	}
	// In case of Interaced stream, we try pop new frame when field count is even
	// for repeat top/bottom field pair to DE
	else if ((pstDeIf->cur_frm->valid) &&
			 (pstDeIf->cur_frm->frm_info.ui32DisplayPeriod == 2) &&
			 (pstDeIf->ui32FieldCount >=
			  pstDeIf->cur_frm->frm_info.ui32DisplayPeriod) &&
			 ((pstDeIf->ui32FieldCount % 2) != 0) &&
			 (pstDeIf->cur_frm->frm_info.ui32DisplayInfo != DISPQ_SCAN_PROG)) {
		bRet = FALSE;
	}

	if (pstDeIf->cur_frm->frm_info.ui32NumRemainingVsync > 0)
		bRet = FALSE;

	if (bRet && gDbgNDisp > -1) {
		if (gDbgNDisp == 0)
			bRet = FALSE;
		else
			gDbgNDisp--;
	}

	log_user1("DE_IF:%d: NeedNew? %d, nxt %d cur %d, %d >= %d ? xtimes %d \n",
			  u8DeIfCh, bRet, pstDeIf->next_frm->valid, pstDeIf->cur_frm->valid,
			  pstDeIf->ui32FieldCount,
			  pstDeIf->cur_frm->frm_info.ui32DisplayPeriod,
			  pstDeIf->cur_frm->frm_info.ui32NumRemainingVsync);

	return bRet;
}

/**
 *******************************************************************************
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
 *******************************************************************************
 */

inline static void _check_new_frame(UINT8 u8DeIfCh, DE_IF_FRM_T *cur_frm,
									DISPQ_FRM_T *new_info)
{
	DISPQ_FRM_T *cur_info = &cur_frm->frm_info;
	DE_IF_T *pstDeIf;

	if (u8DeIfCh >= DEIF_NUM_OF_CH) {
		log_error("[DE_IF%d] wrong channel!\n", u8DeIfCh);
		return;
	}
	pstDeIf = DE_IF_GetHandler(u8DeIfCh);
	if (pstDeIf == NULL) {
		log_error("[DE_IF%d] NULL DE_IF Struct\n", u8DeIfCh);
		return;
	}

	if (cur_frm->valid == FALSE) {
		log_noti("[DE_IF%d] Start Transfer\n", u8DeIfCh);
		log_noti("[DE_IF%d] Stride: 0x%X, Base_Y: 0x%X, Base_C: 0x%X\n",
				 u8DeIfCh, new_info->ui32Stride, new_info->ui32Y_FrameBaseAddr,
				 new_info->ui32C_FrameBaseAddr);

		log_noti("[DE_IF%d] FrameIdx: 0x%X, RateRes: %d, eRateDiv: %d, "
				 "AspectRatio: %d\n",
				 u8DeIfCh, new_info->ui32FrameIdx, new_info->ui32FrameRateRes,
				 new_info->ui32FrameRateDiv, new_info->ui32AspectRatio);

		log_noti("[DE_IF%d] H_Offset: %d, V_Offset: %d, PicWidth: %d, "
				 "PicHeight: %d\n",
				 u8DeIfCh, new_info->ui32H_Offset, new_info->ui32V_Offset,
				 new_info->ui32PicWidth, new_info->ui32PicHeight);
	} else if (pstDeIf->ui32FieldCount != cur_info->ui32DisplayPeriod) {
		log_noti("[DE_IF%d] Field Count: %d / Display Period: %d\n", u8DeIfCh,
				 pstDeIf->ui32FieldCount, cur_info->ui32DisplayPeriod);
	}

	if ((cur_info->ui32FrameRateRes != new_info->ui32FrameRateRes) ||
		(cur_info->ui32FrameRateDiv != new_info->ui32FrameRateDiv) ||
		(cur_info->ui32AspectRatio != new_info->ui32AspectRatio)) {
		log_noti("[DE_IF%d] FrameRate: %d/%d -> %d/%d, AspectRatio:%d -> %d\n",
				 u8DeIfCh, cur_info->ui32FrameRateRes,
				 cur_info->ui32FrameRateDiv, new_info->ui32FrameRateRes,
				 new_info->ui32FrameRateDiv, cur_info->ui32AspectRatio,
				 new_info->ui32AspectRatio);
	}
	if ((cur_info->ui32PicWidth != new_info->ui32PicWidth) ||
		(cur_info->ui32PicHeight != new_info->ui32PicHeight)) {
		log_noti("[DE_IF%d] Width * Height: %d * %d -> %d * %d\n", u8DeIfCh,
				 cur_info->ui32PicWidth, cur_info->ui32PicHeight,
				 new_info->ui32PicWidth, new_info->ui32PicHeight);
	}
	return;
}

void DEIF_GetDispState(UINT8 u8DeIfCh, UINT32 *pu32DispPeriod,
					   UINT32 *pu32FieldCnt, BOOLEAN *bValidCurFrm,
					   BOOLEAN *bValidNextFrm)
{
	DE_IF_T *pstDeIf = NULL;

	if (u8DeIfCh >= DEIF_NUM_OF_CH) {
		log_error("[DE_IF][Err] Invalid DE IF num %d\n", u8DeIfCh);
		return;
	}
	pstDeIf = DE_IF_GetHandler(u8DeIfCh);
	if (pstDeIf == NULL) {
		log_error("[DE_IF%d] NULL DE_IF Struct\n", u8DeIfCh);
		return;
	}

	*pu32DispPeriod = pstDeIf->cur_frm->frm_info.ui32DisplayPeriod;
	*pu32FieldCnt = pstDeIf->ui32FieldCount;
	*bValidCurFrm = pstDeIf->cur_frm->valid;
	*bValidNextFrm = pstDeIf->next_frm->valid;

	return;
}

/* Save Freeze Cmd */
void DE_IF_SetFreezeCmd(UINT8 u8DeIfCh, BOOLEAN bOnOff)
{
	DE_IF_T *pstDeIf = NULL;

	if (u8DeIfCh >= DEIF_NUM_OF_CH) {
		log_error("[DE_IF%d] wrong channel!\n", u8DeIfCh);
		return;
	}
	pstDeIf = DE_IF_GetHandler(u8DeIfCh);
	if (pstDeIf == NULL) {
		log_error("[DE_IF%d] NULL DE_IF Struct\n", u8DeIfCh);
		return;
	}
	pstDeIf->bFreezeCmd = bOnOff;
}

/* Flush All : Flush DQ frames and current frame also */
void DE_IF_Flush_All(UINT8 u8DeIfCh)
{
	DE_IF_T *pstDeIf = NULL;

	if (u8DeIfCh >= DEIF_NUM_OF_CH) {
		log_error("[DE_IF%d] wrong channel!\n", u8DeIfCh);
		return;
	}
	pstDeIf = DE_IF_GetHandler(u8DeIfCh);
	if (pstDeIf == NULL) {
		log_error("[DE_IF%d] NULL DE_IF Struct\n", u8DeIfCh);
		return;
	}

	pstDeIf->bFlushAll = TRUE;
}

void DE_IF_Flush(UINT8 u8DeIfCh)
{
	DE_IF_T *pstDeIf = NULL;
	UINT8 cnt;

	if (u8DeIfCh >= DEIF_NUM_OF_CH) {
		log_error("[DE_IF%d] wrong channel!\n", u8DeIfCh);
		return;
	}
	pstDeIf = DE_IF_GetHandler(u8DeIfCh);
	if (pstDeIf == NULL) {
		log_error("[DE_IF%d] NULL DE_IF Struct\n", u8DeIfCh);
		return;
	}
	for (cnt = NUM_OF_CLRFRM; cnt > 0; cnt--) {
		_deif_clear_frame(pstDeIf, cnt);
	}
}

void DE_IF_DSC_Clear(UINT8 u8DeIfCh)
{
	DE_IF_T *pstDeIf = NULL;
	UINT8 cnt;

	if (u8DeIfCh >= DEIF_NUM_OF_CH) {
		log_error("[DE_IF%d] wrong channel!\n", u8DeIfCh);
		return;
	}
	pstDeIf = DE_IF_GetHandler(u8DeIfCh);
	if (pstDeIf == NULL) {
		log_error("[DE_IF%d] NULL DE_IF Struct\n", u8DeIfCh);
		return;
	}
	log_noti("[DE_IF %d] Clear current and clear buffer frames\n", u8DeIfCh);
	for (cnt = NUM_OF_CLRFRM; cnt > 0; cnt--) {
		_deif_clear_frame(pstDeIf, cnt);
	}
}

/* Search valid de if instance from pqe interrupt */
static UINT8 _deif_search_valid_inst(UINT8 u8IntrCh)
{
	UINT8 ui8ValidCh;
	DE_IF_T *pstDeIf;

	for (ui8ValidCh = 0; ui8ValidCh < DEIF_NUM_OF_CH; ui8ValidCh++) {
		pstDeIf = DE_IF_GetHandler(ui8ValidCh);
		if (pstDeIf) {
			if (pstDeIf->ui8TargetDe == u8IntrCh) {
				log_info("[DEIF%d][Noti] Find Valid Channel\n", ui8ValidCh);
				return ui8ValidCh;
			}
		}
	}
	return DE_IF_DST_NONE;
}

static void DE_IF_NotiVdoReadDone(UINT8 u8DeIpcCh)
{
	DE_IF_T *pstDeIf;
	UINT8 u8ValidInstCh;

	if (u8DeIpcCh >= DE_IPC_NUM_OF_CH) {
		log_error("[DE_IF][Err] Invalid DE IF num %d\n", u8DeIpcCh);
		return;
	}
	// find valid de if channel
	u8ValidInstCh = _deif_search_valid_inst(u8DeIpcCh);
	if (u8ValidInstCh == DE_IF_DST_NONE) {
		log_noti("[DE_IF] CANT FIND VALID DEIF INST FOR #%dPQE INTR!!\n",
				 u8DeIpcCh);
		return;
	}

	pstDeIf = DE_IF_GetHandler(u8ValidInstCh);
	if (pstDeIf == NULL) {
		log_error("[DE_IF%d] NULL DE_IF Struct\n", u8DeIpcCh);
		return;
	}
	log_trace("[DE_IF%d] VDO finishes reading current frame\n", u8DeIpcCh);
	pstDeIf->bIsVdoRdDone = TRUE;

	return;
}

inline BOOLEAN DE_IF_UpdateDisplay(UINT8 u8DeIfCh)
{
	DE_IF_T *pstDeIf = NULL;
	UINT8 u8PauseThold = 0;
	UINT8 cnt;
	DE_IF_FRM_T *frame;
	DISPQ_FRM_T *frm_info;
	S_DE_IPC_T *ipc;
	UINT8 u8TargetDe;

	/* DE IF Channel check */
	if (u8DeIfCh >= DEIF_NUM_OF_CH) {
		log_error("[DE_IF][Err] Invalid DE IF num %d\n", u8DeIfCh);
		return FALSE;
	}
	/* DE IF struct */
	pstDeIf = DE_IF_GetHandler(u8DeIfCh);
	if (pstDeIf == NULL) {
		log_error("[DE_IF%d] NULL DE_IF Struct\n", u8DeIfCh);
		return FALSE;
	}
	u8TargetDe = pstDeIf->ui8TargetDe;
	if (u8TargetDe == DE_IF_DST_NONE) {
		return FALSE;
	}
	frame = pstDeIf->cur_frm;
	frm_info = &frame->frm_info;

	/* DE IPC struct */
	ipc = &(gstDeIpc[u8TargetDe]);

	if (pstDeIf->ui32DispMode & DEIF_MODE_MULTI_VENC) {
		if (pstDeIf->cur_frm->frm_info.ui32NumRemainingVsync > 0)
			pstDeIf->cur_frm->frm_info.ui32NumRemainingVsync--;
		else
			goto no_update;
	}

	if (pstDeIf->bIsVdoRdDone ||
		pstDeIf->ui8VdoStillRdCnt >= gHskWaitThreshld ||
		u8TargetDe == GAV_CH_NUM || pstDeIf->ui32DispMode & DEIF_MODE_HFR ||
		pstDeIf->ui32DispMode & DEIF_MODE_HFR_INTERNAL ||
		pstDeIf->ui32DispMode & DEIF_MODE_MULTI_VENC) {
		/* Flush All : cur frm clear and call null ipc */
		if (pstDeIf->bFlushAll) {
			for (cnt = pstDeIf->ui8ClrBufCnt - 1; cnt > 0; cnt--) {
				_swap_frame(pstDeIf->clr_frm[cnt - 1], pstDeIf->clr_frm[cnt]);
			}
			_swap_frame(pstDeIf->cur_frm, pstDeIf->clr_frm[0]);
			/* For Null ipc */
			_DE_IPC_Reset(u8TargetDe);
			if (gHfrDualDeipcCh[u8DeIfCh])
				_DE_IPC_Reset(1 - u8TargetDe);
			goto no_update;
		}

		if (frame->valid == FALSE) {
			log_user1("DE_IF: mute idx\n");
			goto exit_de_if_up;
		}
		/* Speed information update when current frame is updated */
		frm_info->i32Speed = VRATE_GetSpeed(u8DeIfCh);
		/* if freeze command is true, we set speed to 0 for DE */
		/* and keep speed 0 information in case of same frame. */
		if (pstDeIf->bFreezeCmd ||
			(ipc->i32Speed == 0 && ipc->ui32UpdateInfo == 0)) {
			frm_info->i32Speed = 0;
		}

		if (u8TargetDe >= DE_IPC_NUM_OF_CH) {
			log_error("[DE_IF%d][Err] wrong target DE ch %d\n", u8DeIfCh,
					  (UINT32)u8TargetDe);
			goto no_update;
		}

		u8PauseThold = frm_info->ui32DisplayPeriod;
		if (pstDeIf->ui32FieldCount >= u8PauseThold) {
			frame->freeze = 0x1;
		} else {
			frame->freeze = 0x0;
		}
		// repeat_cnt is setted by Debug or VO
		if (pstDeIf->repeat_cnt != 0) {
			if (pstDeIf->repeat_cnt < 0 && !(pstDeIf->ui32FieldCount & 1))
				pstDeIf->repeat_cnt = -(pstDeIf->repeat_cnt);

			if (pstDeIf->repeat_cnt > 0) {
				if (frm_info->ui32DisplayInfo == DISPQ_SCAN_PROG)
					pstDeIf->repeat_cnt--;
				else if (pstDeIf->ui32FieldCount & 1)
					pstDeIf->repeat_cnt--;

				frame->freeze = 0;
			}
		}
		/* scan type setting */
		frame->scan_type = _get_nth_field(frm_info->ui32DisplayInfo,
										  pstDeIf->ui32FieldCount % 2);

		//In case of HEVC interaced stream, scan type setting directly
		if ((frm_info->ui32DpbMapMode == 3 || frm_info->ui32DpbMapMode == 4) &&
			(frm_info->ui32DisplayInfo == 1 ||
			 frm_info->ui32DisplayInfo == 2)) {
			switch (frm_info->ui32DisplayInfo) {
			case DISPQ_SCAN_PROG:
				frame->scan_type = DE_IPC_FRAME;
				break;
			case DISPQ_SCAN_TFF:
				frame->scan_type = DE_IPC_TOP_FIELD;
				break;
			case DISPQ_SCAN_BFF:
				frame->scan_type = DE_IPC_BOTTOM_FIELD;
				break;
			default:
				frame->scan_type = DE_IPC_FRAME;
				log_error("[DE_IF][Err] Picture Scan Type:%d\n",
						  frame->scan_type);
				break;
			}
		}

		/* Update additional frame information to de_ipc struct */
		ipc->ui32UpdateInfo = frame->update_info;
		ipc->ui32VdecPause = frame->freeze;
		ipc->eDisplayMode = frame->scan_type;
		ipc->i32Speed = frame->frm_info.i32Speed;
		ipc->ui32MaxResolution = pstDeIf->ui32MaxRes;

		if (pstDeIf->ui32DispMode & DEIF_MODE_HFR) {
			DE_IPC_HAL_Update(u8TargetDe, ipc);
			if (gHfrDualDeipcCh[u8DeIfCh])
				DE_IPC_HAL_Update(1 - u8TargetDe, ipc);
		} else { /* Not HFR mode */
			if (!gQuardDisplayMode) {
				DE_IPC_HAL_Update(u8TargetDe, ipc);
			} else {
				for (cnt = 0; cnt < 4; cnt++) {
					DE_IPC_HAL_Update(cnt, ipc);
				}
			}
		}
		ipc->ui32UpdateInfo = 0;

		pstDeIf->bIsVdoRdDone = FALSE;
		/* initialize count of vdo read done fail */
		pstDeIf->ui8VdoStillRdCnt = 0;
	} else {
		log_warning("[DE_IF%d]VDO Still running for previous frame !!!\n",
					u8DeIfCh);
		// counting number of vdo read done fail.
		pstDeIf->ui8VdoStillRdCnt++;
	}

no_update:
	if (ipc->ui32VdecPause) {
		for (cnt = pstDeIf->ui8ClrBufCnt - 1; cnt > 0; cnt--) {
			_swap_frame(pstDeIf->clr_frm[cnt - 1], pstDeIf->clr_frm[cnt]);
		}
	}
	_deif_clear_frame(pstDeIf, pstDeIf->ui8ClrBufCnt);
	/* In case of Flush-All command */
	if (pstDeIf->bFlushAll) {
		log_user1("clear for flush all !!\n");
		for (cnt = pstDeIf->ui8ClrBufCnt - 1; cnt > 0; cnt--) {
			_deif_clear_frame(pstDeIf, cnt);
		}
	}
	pstDeIf->ui32FieldCount++;
	log_user1("DE%d Idx_%2d Map %d FldCnt %d/%d(%d) xtimes %d "
			  "Pause %d PicTy %d Qlen %d \n",
			  u8DeIfCh, frm_info->ui32FrameIdx, frm_info->ui32DpbMapMode,
			  pstDeIf->ui32FieldCount, u8PauseThold,
			  frm_info->ui32DisplayPeriod, frm_info->ui32NumRemainingVsync,
			  frame->freeze, frame->scan_type, DISP_Q_NumActive(u8DeIfCh));

exit_de_if_up:
	return TRUE;
}

static BOOLEAN _DE_IF_SetNewFrmInfo(UINT8 u8DeIpcCh, DISPQ_FRM_T *frm_info)
{
	S_DE_IPC_T *ipc;

	ipc = &(gstDeIpc[u8DeIpcCh]);
	ipc->eDpbMapType = frm_info->ui32DpbMapMode;
	ipc->ui32Y_FrameBaseAddr_org = ipc->ui32Y_FrameBaseAddr =
			frm_info->ui32Y_FrameBaseAddr;
	ipc->ui32C_FrameBaseAddr_org = ipc->ui32C_FrameBaseAddr =
			frm_info->ui32C_FrameBaseAddr;
	ipc->ui32Y_FrameBaseAddrBot = frm_info->ui32Y_FrameBaseAddrBot;
	ipc->ui32C_FrameBaseAddrBot = frm_info->ui32C_FrameBaseAddrBot;
	ipc->ui32Stride = frm_info->ui32Stride;
	ipc->ui32ColorFormat = frm_info->FrameFormat;

	ipc->ui32FrameIdx = frm_info->ui32FrameIdx;
	ipc->ui16FrameRateRes = frm_info->ui32FrameRateRes;
	ipc->ui16FrameRateDiv = frm_info->ui32FrameRateDiv;
	ipc->ui32AspectRatio = frm_info->ui32AspectRatio;
	ipc->ui32AddrExtraHdr = frm_info->ui32AddrExtraHdr;
	ipc->ui32AddrExtra = frm_info->ui32AddrExtra;
	ipc->ui32H_Offset = frm_info->ui32H_Offset;
	ipc->ui32V_Offset = frm_info->ui32V_Offset;
	ipc->ui16PicWidth = frm_info->ui32PicWidth;
	ipc->ui16PicHeight = frm_info->ui32PicHeight;
	ipc->ui16ParW = frm_info->ui16ParW;
	ipc->ui16ParH = frm_info->ui16ParH;
	ipc->ui32PTS = frm_info->ui32PTS;
	ipc->ui32NextPTS = frm_info->ui32NextPTS;
	ipc->ui16NextPicWidth = (frm_info->ui32NextPicWidth & 0xFFFF);
	ipc->ui16NextPicHeight = (frm_info->ui32NextPicHeight & 0xFFFF);
	ipc->ui32Next_H_Offset = frm_info->ui32Next_H_Offset;
	ipc->ui32Next_V_Offset = frm_info->ui32Next_V_Offset;
	ipc->ui32UpdateInfo = 0x1;
	ipc->ui32TopBottomGap = frm_info->ui32TopBottomGap;
	ipc->bFlush = frm_info->bFlush;
	ipc->bFreerun = frm_info->bFreerun;
	ipc->bChangeDispMode = frm_info->bChangeDispMode;
	ipc->bSVP = frm_info->bSVP;
	ipc->bDirectMediaOnlyFlag = frm_info->bDirectMediaOnlyFlag;
	ipc->bFGSMode = frm_info->bFGSMode;

	return TRUE;
}

inline BOOLEAN DE_IF_SetNewFrame(UINT8 u8DeIfCh, DISPQ_FRM_T *psDisBuf)
{
	DE_IF_T *pstDeIf = NULL;
	UINT32 expect_scan, next_scan;
	S_DE_IPC_T *ipc;
	UINT8 u8TargetDe;
	UINT8 cnt;

	if (u8DeIfCh >= DEIF_NUM_OF_CH) {
		log_error("[DE_IF][Err] Invalid DE IF num %d\n", u8DeIfCh);
		return FALSE;
	}
	/* DE IF struct */
	pstDeIf = DE_IF_GetHandler(u8DeIfCh);
	if (pstDeIf == NULL) {
		log_error("[DE_IF%d] NULL DE_IF Struct\n", u8DeIfCh);
		return FALSE;
	}

	u8TargetDe = pstDeIf->ui8TargetDe;
	if (u8TargetDe == DE_IF_DST_NONE) {
		log_user1("[DEIF%d] background disp->clear %d !!\n", u8DeIfCh,
				  psDisBuf->ui32FrameIdx);
		_VDISP_DispDone_Callback(pstDeIf->priv, psDisBuf);

		return TRUE;
	}
	log_trace("[DEIF%d] Set New Frame #%d\n", u8DeIfCh, psDisBuf->ui32FrameIdx);

	/* DE IPC struct */
	ipc = &(gstDeIpc[u8TargetDe]);
	/* save vdisp instance number */
	ipc->ui8VdispInstNumber = u8DeIfCh;
	_check_new_frame(u8DeIfCh, pstDeIf->cur_frm, psDisBuf);

	if (pstDeIf->cur_frm->valid) {
		expect_scan = _get_nth_field(
				pstDeIf->cur_frm->frm_info.ui32DisplayInfo,
				pstDeIf->cur_frm->frm_info.ui32DisplayPeriod % 2);
		next_scan = _get_nth_field(psDisBuf->ui32DisplayInfo, 0);

		if (psDisBuf->ui32DisplayPeriod != 1 && expect_scan != next_scan &&
			expect_scan != DE_IPC_FRAME && next_scan != DE_IPC_FRAME) {
			if (psDisBuf->ui32DisplayPeriod > 2) {
				log_noti("drop one field : DispPeriod %d\n",
						 psDisBuf->ui32DisplayPeriod);
				psDisBuf->ui32DisplayPeriod--;
			} else {
				log_noti("stuff one field : DispPeriod %d\n",
						 psDisBuf->ui32DisplayPeriod);
				psDisBuf->ui32DisplayPeriod++;
			}

			if (psDisBuf->ui32DisplayInfo == DISPQ_SCAN_TFF)
				psDisBuf->ui32DisplayInfo = DISPQ_SCAN_BFF;
			else
				psDisBuf->ui32DisplayInfo = DISPQ_SCAN_TFF;
		}
	}

	pstDeIf->next_frm->frm_info = *psDisBuf;
	pstDeIf->next_frm->valid = TRUE;
	/* Replace cur_frm to next_frm */
	if (pstDeIf->next_frm->valid) {
		for (cnt = pstDeIf->ui8ClrBufCnt - 1; cnt > 0; cnt--) {
			_swap_frame(pstDeIf->clr_frm[cnt - 1], pstDeIf->clr_frm[cnt]);
		}
		if (pstDeIf->bIsVdoRdDone ||
			pstDeIf->ui8VdoStillRdCnt >= gHskWaitThreshld ||
			u8TargetDe == GAV_CH_NUM || pstDeIf->ui32DispMode & DEIF_MODE_HFR ||
			pstDeIf->ui32DispMode & DEIF_MODE_HFR_INTERNAL) {
			// shift clear frames(next --> cur --> clr0)
			_swap_frame(pstDeIf->cur_frm, pstDeIf->clr_frm[0]);
			_swap_frame(pstDeIf->next_frm, pstDeIf->cur_frm);
			pstDeIf->next_frm->valid = FALSE;
			/* set new frame information to de ipc struct */
			_DE_IF_SetNewFrmInfo(u8TargetDe, &(pstDeIf->cur_frm->frm_info));

			if (!gQuardDisplayMode) {
				DE_IPC_HAL_SetNewFrame(u8TargetDe, ipc);
				if (pstDeIf->ui32DispMode & DEIF_MODE_HFR) {
					if (gHfrDualDeipcCh[u8DeIfCh]) {
						ipc->eHfrMode = DE_IPC_HFR_DUAL_CH;
						DE_IPC_HAL_SetNewFrame(1 - u8TargetDe, ipc);
					} else
						ipc->eHfrMode = DE_IPC_HFR_SINGLE_CH;
				} else
					ipc->eHfrMode = DE_IPC_HFR_NONE;
			} else {
				for (cnt = 0; cnt < 4; cnt++) {
					DE_IPC_HAL_SetNewFrame(cnt, ipc);
				}
			}
			pstDeIf->ui32FieldCount = 0;
			pstDeIf->bFlushAll = FALSE;
		} else {
			log_warning("[DE_IF%d]VDO Still running for previous frame !!!\n",
						u8DeIfCh);
			// If Next frame is null frame, we dont clear next frame immediately.
			if (pstDeIf->next_frm->frm_info.ui32Y_FrameBaseAddr == 0xFFFFFFFF) {
				log_noti("[DE_IF%d]NULL frame is not cleared immediately\n",
						 u8DeIfCh);
				return FALSE;
			}
			// shift clear frames(next --> clr0, keep current frame)
			_swap_frame(pstDeIf->next_frm, pstDeIf->clr_frm[0]);
			pstDeIf->next_frm->valid = FALSE;
		}
	}
	return TRUE;
}

BOOLEAN DE_IF_SetCurrFrame(UINT8 u8DeIfCh, DISPQ_FRM_T *psDisBuf)
{
	DE_IF_T *pstDeIf = NULL;
	S_DE_IPC_T *ipc;
	UINT8 u8TargetDe;

	/* Check DEIF instance number */
	if (u8DeIfCh >= DEIF_NUM_OF_CH) {
		log_error("[DE_IF][Err] Invalid DE IF num %d\n", u8DeIfCh);
		return FALSE;
	}
	/* Get DE IF struct */
	pstDeIf = DE_IF_GetHandler(u8DeIfCh);
	if (pstDeIf == NULL) {
		log_error("[DE_IF%d] NULL DE_IF Struct\n", u8DeIfCh);
		return FALSE;
	}
	u8TargetDe = pstDeIf->ui8TargetDe;
	log_trace("[DEIF%d] Set current frame #%d\n", u8DeIfCh,
			  psDisBuf->ui32FrameIdx);

	/* Set new frame information to DE IPC struct */
	_DE_IF_SetNewFrmInfo(u8TargetDe, psDisBuf);
	/* Get DE IPC struct */
	ipc = &(gstDeIpc[u8TargetDe]);
	/* save vdisp instance number */
	ipc->ui8VdispInstNumber = u8DeIfCh;
	if (pstDeIf->ui32DispMode & DEIF_MODE_HFR) {
		if (gHfrDualDeipcCh[u8DeIfCh])
			ipc->eHfrMode = DE_IPC_HFR_DUAL_CH;
		else
			ipc->eHfrMode = DE_IPC_HFR_SINGLE_CH;
	} else
		ipc->eHfrMode = DE_IPC_HFR_NONE;
	DE_IPC_HAL_SetNewFrame(u8TargetDe, ipc);

	return TRUE;
}

void DE_IF_SetUnderrun(UINT32 ch, UINT8 ui8Underrun)
{
	DE_IF_T *pstDeIf = NULL;

	pstDeIf = DE_IF_GetHandler(ch);
	if (pstDeIf == NULL) {
		log_error("[DE_IF %d] NULL DE IF struct\n", ch);
		return;
	}
	DE_IPC_HAL_SetUnderrun(pstDeIf->ui8TargetDe, ui8Underrun);
}

void DE_IF_Send_HSKIntr(UINT8 u8DeIpcCh)
{
	if (u8DeIpcCh >= DE_IPC_NUM_OF_CH) {
		log_error("[DE_IF][Err] Invalid DE IF num %d\n", u8DeIpcCh);
		return;
	}

	DE_IPC_HAL_Send_HSKIntr(u8DeIpcCh);
}

void DE_IF_Suspend(void)
{
	//DE_IPC_HAL_Suspend();
}

void DE_IF_Resume(void)
{
	DE_IPC_HAL_Resume();
}

static void _deif_print_channel(struct seq_file *m, DE_IF_T *deif)
{
#define VDS_DPRINT(v, f) seq_printf(m, #v " = " f "\n", deif->v)
#define VDS_DPRINT_PTR(v) seq_printf(m, #v " = 0x%X\n", (UINT32)&deif->v)

	VDS_DPRINT(ui8TargetDe, "%u");
	VDS_DPRINT(u8DeIfCh, "%u");
	VDS_DPRINT(u8VsyncCh, "%u");
	VDS_DPRINT(eState, "%u");
	VDS_DPRINT(ui32FieldCount, "%u");
	VDS_DPRINT(repeat_cnt, "%u");
	VDS_DPRINT(priv, "%p");

#undef VDS_DPRINT
#undef VDS_DPRINT_PTR

	seq_printf(m, "\n");
}

void DEIF_PrintDebug(struct seq_file *m)
{
	DE_IF_T *pstDeIf;
	UINT32 i;

	seq_printf(m, "\n");

	for (i = 0; i < DEIF_NUM_OF_CH; i++) {
		pstDeIf = DE_IF_GetHandler(i);
		if (pstDeIf) {
			seq_printf(m, "====  DE I/F #%d [%p]  ====\n", i, pstDeIf);
			_deif_print_channel(m, pstDeIf);
		}
	}
}

void DE_IF_SetVsyncXtimes(UINT8 ch, UINT32 x)
{
	DE_IF_T *pstDeIf = NULL;

	if (ch >= DEIF_NUM_OF_CH) {
		log_error("[DE_IF%d] wrong channel!\n", ch);
		return;
	}
	pstDeIf = DE_IF_GetHandler(ch);
	if (pstDeIf == NULL) {
		log_error("[DE_IF%d] NULL DE_IF Struct\n", ch);
		return;
	}

	pstDeIf->ui32Vsync_xtimes = x;
	return;
}

UINT32 DE_IF_GetVsyncXtimes(UINT8 ch)
{
	DE_IF_T *pstDeIf = NULL;

	if (ch >= DEIF_NUM_OF_CH) {
		log_error("[DE_IF%d] wrong channel!\n", ch);
		return 0;
	}
	pstDeIf = DE_IF_GetHandler(ch);
	if (pstDeIf == NULL) {
		log_error("[DE_IF%d] NULL DE_IF Struct\n", ch);
		return 0;
	}
	return (pstDeIf->ui32Vsync_xtimes);
}

void DE_IF_SetMultiVencMode(UINT8 ch, BOOLEAN on)
{
	DE_IF_T *pstDeIf = NULL;

	if (ch >= DEIF_NUM_OF_CH) {
		log_error("[DE_IF%d] wrong channel!\n", ch);
		return;
	}
	pstDeIf = DE_IF_GetHandler(ch);
	if (pstDeIf == NULL) {
		log_error("[DE_IF%d] NULL DE_IF Struct\n", ch);
		return;
	}

	if (on)
		pstDeIf->ui32DispMode |= DEIF_MODE_MULTI_VENC;
	else
		pstDeIf->ui32DispMode &= ~DEIF_MODE_MULTI_VENC;
}
