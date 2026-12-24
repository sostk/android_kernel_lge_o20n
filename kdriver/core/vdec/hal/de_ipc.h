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
 * DE IPC HAL.
 * (Register Access Hardware Abstraction Layer)
 *
 * author     youngki.lyu (youngki.lyu@lge.com)
 * version    0.1
 * date       2011.05.03
 * note       Additional information.
 *
 */

#ifndef _VDEC_DE_IF_HAL_API_H_
#define _VDEC_DE_IF_HAL_API_H_

#include "../vdec_type_defs.h"
#include "vdec_base.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
	UINT32 ui32Y_FrameBaseAddr;
	UINT32 ui32C_FrameBaseAddr;
	/* below field is not in l18f */
	UINT32 ui32Y_FrameBaseAddrBot;
	UINT32 ui32C_FrameBaseAddrBot;
	UINT32 ui32ScalerFreeze;
	UINT32 ui32FieldRepeat;
	UINT32 ui32Y_FrameBaseAddr_org;
	UINT32 ui32C_FrameBaseAddr_org;
	UINT32 ui32Stride;
	UINT32 ui32ColorFormat;
	UINT32 ui32FrameIdx;
	UINT32 ui32FrameCnt;
	enum {
		DE_IPC_TOP_FIELD = 1,
		DE_IPC_BOTTOM_FIELD = 2,
		DE_IPC_FRAME = 3,
	} eDisplayMode;
	UINT32 ui32VdecPause;
	UINT32 ui32AspectRatio; /* for h15, m16 */
	UINT32 ui32AddrExtraHdr;
	UINT32 ui32AddrExtra;
	UINT32 ui16PicWidth;
	UINT32 ui16PicHeight;
	UINT32 ui32H_Offset;
	UINT32 ui32V_Offset;
	UINT32 ui32UpdateInfo;
	UINT32 ui16FrameRateRes;
	UINT32 ui16FrameRateDiv;
	UINT32 ui16ParW;
	UINT32 ui16ParH;
	UINT32 ui32PTS;
	UINT32 ui32NextPTS;
	UINT16 ui16NextPicWidth;
	UINT16 ui16NextPicHeight;
	UINT32 ui32Next_H_Offset;
	UINT32 ui32Next_V_Offset;
	enum {
		LINEAR_MAP_DPB = 0,
		HEVC_MAP_DPB = 3, // 8 bit
		HEVC10_MAP_DPB = 4, // 10 bit
		G1_MAP = 5,
		AV1_MAP = 8,
		AV1_10BIT_MAP = 9,
		INVALID = 0xFF,
	} eDpbMapType;
	UINT32 ui32TopBottomGap;
	SINT32 i32Speed;
	BOOLEAN bFlush;
	BOOLEAN bFreerun;
	BOOLEAN bChangeDispMode;
	BOOLEAN bSVP;
	BOOLEAN bDirectMediaOnlyFlag;
	enum {
		DE_IPC_HFR_NONE = 0,
		DE_IPC_HFR_SINGLE_CH = 1,
		DE_IPC_HFR_DUAL_CH = 2
	} eHfrMode;
	BOOLEAN bIsDisconnection;
	UINT8 ui8VdispInstNumber;
	BOOLEAN bFGSMode;
	UINT32 ui32MaxResolution;
} S_DE_IPC_T;

void DE_IPC_HAL_Init(void);
void DE_IPC_HAL_Resume(void);
void DE_IPC_HAL_SetUnderrun(UINT32 ch, UINT8 ui8Underrun);
BOOLEAN DE_IPC_HAL_Update(UINT8 ui8DeIpcCh, S_DE_IPC_T *psDeIpc);
BOOLEAN DE_IPC_HAL_SetNewFrame(UINT8 ui8DeIpcCh, S_DE_IPC_T *psDeIpc);
void DE_IPC_HAL_RegisterCallback(void (*pfnCallback)(UINT8 ch));
void DE_IPC_HAL_Open(UINT8 ui8DeIpcCh);
void DE_IPC_HAL_Close(UINT8 ui8DeIpcCh);
void DE_IPC_HAL_Send_HSKIntr(UINT8 ui8DeIpcCh);

#ifdef __cplusplus
}
#endif

#endif /* _VDEC_DE_IF_HAL_API_H_ */
