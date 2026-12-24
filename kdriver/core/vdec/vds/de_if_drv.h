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

#ifndef _VDEC_DE_IF_H_
#define _VDEC_DE_IF_H_

#include "vdec_type_defs.h"
#include "disp_q.h"
#include "hal/vdec_base.h"

#ifdef __cplusplus
extern "C" {
#endif

// equivalent to VDISP_MODE_E
typedef enum {
	DEIF_MODE_DOLBY = (1 << 0),
	DEIF_MODE_HFR = (1 << 1),
	DEIF_MODE_8K = (1 << 2),
	DEIF_MODE_HFR_INTERNAL = (1 << 3),
	DEIF_MODE_LOW_DELAY = (1 << 4),
	DEIF_MODE_MULTI_VENC = (1 << 5)
} DEIF_MODE_E;

typedef enum {
	DEIF_MAX_RES_UNKNOWN = 0,
	DEIF_MAX_RES_2K = 1,
	DEIF_MAX_RES_4K = 2,
	DEIF_MAX_RES_8K = 3
} DEIF_MAX_RES_E;

struct DEIF_OpenParam {
	int deif_run_in_lite_model;
	unsigned int disp_mode_flags;
	unsigned int dpb_map_mode;
	unsigned int max_resolution;
};

void DE_IF_Init(void);
BOOLEAN DE_IF_Open(UINT8 u8DeIfCh, struct DEIF_OpenParam *param);
void DE_IF_SelVsync(UINT8 u8DeIfCh, UINT32 ui32VSyncSrc);
UINT8 DE_IF_GetTargetDe(UINT8 u8DeIfCh);
UINT8 DE_IF_SetTargetDe(UINT8 u8DeIfCh, UINT8 ui8TargetDe, BOOLEAN bIsConnect);
void DE_IF_Close(UINT8 u8DeIfCh);
void DE_IF_Flush_All(UINT8 u8DeIfCh);
void DE_IF_Flush(UINT8 u8DeIfCh);
void DE_IF_RepeatFrame(UINT8 u8DeIfCh, UINT8 u8nTimes);
UINT32 DE_IF_GetRunningFrameIndex(UINT8 u8DeIfCh);
void DE_IF_RunVdo(UINT8 u8FieldInfo);
BOOLEAN DE_IF_IsNeedNewFrame(UINT8 u8DeIfCh);
BOOLEAN DE_IF_SetNewFrame(UINT8 u8DeIfCh, DISPQ_FRM_T *psDisBuf);
BOOLEAN DE_IF_UpdateDisplay(UINT8 u8DeIfCh);
void DE_IF_SetPrivateData(UINT8 u8DeIfCh, void *priv);
void DEIF_GetDispState(UINT8 u8DeIfCh, UINT32 *pu32DispPeriod,
					   UINT32 *pu32FieldCnt, BOOLEAN *bValidCurFrm,
					   BOOLEAN *bValidNextFrm);
void DE_IF_SetUnderrun(UINT32 ch, UINT8 ui8Underrun);
void DE_IF_Suspend(void);
void DE_IF_Resume(void);
void DE_IF_SetFreezeCmd(UINT8 u8DeIfCh, BOOLEAN bOnOff);
void DE_IF_DSC_Clear(UINT8 u8DeIfCh);
void DE_IF_Send_HSKIntr(UINT8 u8DeIpcCh);
BOOLEAN DE_IF_SetClrBufCnt(UINT8 u8DeIfCh, BOOLEAN bIsFullDisp);
void DE_IF_SetVsyncXtimes(UINT8 u8DeIfCh, UINT32 x);
UINT32 DE_IF_GetVsyncXtimes(UINT8 u8DeIfCh);
void DE_IF_SetMultiVencMode(UINT8 u8DeIfCh, BOOLEAN on);

#ifdef __cplusplus
}
#endif

#endif /* _VDEC_DE_IF_H_ */
