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
 *  DE IPC HAL.
 *  (Register Access Hardware Abstraction Layer )
 *
 *  author	youngki.lyu@lge.com
 *  version	1.0
 *  date		2011-05-03
 * @addtogroup h13_vdec
 * @{
 */

/*------------------------------------------------------------------------------
 *   Control Constants
 *----------------------------------------------------------------------------*/
#define LOG_NAME vdec_hal_deipc
/*------------------------------------------------------------------------------
 *   File Inclusions
 *----------------------------------------------------------------------------*/
#include "hal/vdec_base.h"
#include "hal/de_ipc.h"
#include "hal/deipc_reg.h"
#include "log.h"
#include "hal/hma.h"
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/io.h>
#include <linux/interrupt.h>
#include <linux/spinlock.h>
/*------------------------------------------------------------------------------
 *   Constant Definitions
 *----------------------------------------------------------------------------*/
/*------------------------------------------------------------------------------
 *   Macro Definitions
 *----------------------------------------------------------------------------*/
// for generic AV
#define HMA_ALLOC_4KB (1 << 12)
#define DEIPC_REG_SIZE 0x40
#define NUM_OF_ARRAY (HMA_ALLOC_4KB / DEIPC_REG_SIZE)
#define GAV_CH 3
#define HSK_INTR_BIT 0x3F
/*------------------------------------------------------------------------------
 *   Type Definitions
 *----------------------------------------------------------------------------*/
/*------------------------------------------------------------------------------
 *   External Function Prototype Declarations
 *----------------------------------------------------------------------------*/
static void (*_pfnClearNotiCallback)(UINT8 ch);
/*------------------------------------------------------------------------------
 *   External Variables
 *----------------------------------------------------------------------------*/
/*------------------------------------------------------------------------------
 *   global Functions
 *----------------------------------------------------------------------------*/
/*------------------------------------------------------------------------------
 *   global Variables
 *----------------------------------------------------------------------------*/
static spinlock_t stVdecIntr_Lock;
static volatile HAND_SHAKE_INTR_T *stpHand_Shake_Reg;
// For PQE INTR in ARM
#ifndef __XTENSA__
static volatile INTR_CPU *stpIntrCpu_Reg;
#endif
/*------------------------------------------------------------------------------
 *   Static Function Prototypes Declarations
 *----------------------------------------------------------------------------*/
/*------------------------------------------------------------------------------
 *   Static Variables
 *----------------------------------------------------------------------------*/
static volatile DEIPC_REG_T *stpDE_IPC_Reg[DE_IPC_NUM_OF_CH];
static UINT8 bit_mode[DE_IPC_NUM_OF_CH]; // 0: 8bit, 1: 10bit
static UINT32 gUpdateCnt[DE_IPC_NUM_OF_CH];
#ifdef SIMPLE_DE
static UINT32 _gu32YBase[DE_IPC_NUM_OF_CH];
static UINT32 _gu32CBase[DE_IPC_NUM_OF_CH];
static UINT32 _gu32Stride[DE_IPC_NUM_OF_CH];
#endif
static UINT8 ui8Underrun[DE_IPC_NUM_OF_CH];
static UINT32 u32FrameBaseY[DE_IPC_NUM_OF_CH];
static UINT32 u32FrameBaseC[DE_IPC_NUM_OF_CH];
/* For Handshaking waiting threshold */
static int is_deipc_set = 1;
module_param(is_deipc_set, int, 0644);

// for generic AV
struct stDeipc_ddr {
	DEIPC_REG_T *pstDeipc_virt_addr[NUM_OF_ARRAY];
	phys_addr_t deipc_physical_addr;
	UINT8 wr_cnt;
} ddr_pool;

void _deipc_reset(volatile DEIPC_REG_T *deipc_reg)
{
	deipc_reg->frame_idx = 0xFF;
	deipc_reg->picture_size = 0;
}

/* Register callback function about clearing frame */
void DE_IPC_HAL_RegisterCallback(void (*pfnCallback)(UINT8 ch))
{
	if (pfnCallback != NULL) {
		_pfnClearNotiCallback = pfnCallback;
	}
	log_noti("[DE_IPC] Set callback function(0x%p) about vdo read done\n",
			 pfnCallback);

	return;
}

static irqreturn_t _IRQHandler(int num, void *arg)
{
	irqreturn_t ret = IRQ_NONE;
	UINT8 ch;
	UINT32 ui32Pqe_Intr_Status;

	while (1) {
		ui32Pqe_Intr_Status = stpHand_Shake_Reg->pqe_intr_status;
		if (ui32Pqe_Intr_Status == 0)
			break;

		for (ch = 0; ch < DE_IPC_NUM_OF_CH; ch++) {
			ui32Pqe_Intr_Status = stpHand_Shake_Reg->pqe_intr_status;
			if (ui32Pqe_Intr_Status & (0x1 << ch)) {
				stpHand_Shake_Reg->pqe_intr_clear = (0x1 << ch);
				ret = IRQ_HANDLED;
				/* clear possible callback function call */
				if (_pfnClearNotiCallback && (ch != GAV_CH))
					_pfnClearNotiCallback(ch);

				log_user3("[DE_IPC%d] PQE interrupt is detected !!!\n", ch);
			}
		}
	}
	return ret;
}

void DE_IPC_HAL_Init(void)
{
	UINT8 ui8DeIpcCh;
	UINT32 u32RegBasePh;

#ifndef __XTENSA__
	UINT32 bit;
#endif
	int ret;
	void *dev = (void *)(('p' << 0) | ('q' << 8) | ('e' << 16) | ('i' << 24));

	for (ui8DeIpcCh = 0; ui8DeIpcCh < DE_IPC_NUM_OF_CH; ui8DeIpcCh++) {
		VDEC_GET_DE_IF_BASE(rev, ui8DeIpcCh, u32RegBasePh);
		stpDE_IPC_Reg[ui8DeIpcCh] =
				(volatile DEIPC_REG_T *)ioremap(u32RegBasePh, 0x40);
		ui8Underrun[ui8DeIpcCh] = 0;
		bit_mode[ui8DeIpcCh] = 0;
		u32FrameBaseY[ui8DeIpcCh] = 0;
		u32FrameBaseC[ui8DeIpcCh] = 0;
		gUpdateCnt[ui8DeIpcCh] = ui8DeIpcCh;
		_deipc_reset(stpDE_IPC_Reg[ui8DeIpcCh]);
	}
	// for generic AV
	{
		phys_addr_t pa = 0;
		unsigned int *va;
		UINT8 i;

		pa = vdec_alloc_pool("vdec", HMA_ALLOC_4KB, 1 << 12, "deipc");
		if (pa) {
			ddr_pool.deipc_physical_addr = pa;
			va = (unsigned int *)vdec_remap(pa, HMA_ALLOC_4KB);
			log_noti("Alloc deipc mem for generic AV,"
					 "phys(%pap), virt(%p)\n",
					 &pa, va);

			for (i = 0; i < NUM_OF_ARRAY; i++) {
				ddr_pool.pstDeipc_virt_addr[i] =
						(DEIPC_REG_T *)((void *)va + (DEIPC_REG_SIZE * i));
			}
		} else {
			log_error("no vdec memory\n");
			ddr_pool.deipc_physical_addr = 0;
			for (i = 0; i < NUM_OF_ARRAY; i++) {
				ddr_pool.pstDeipc_virt_addr[i] = NULL;
			}
		}
		ddr_pool.wr_cnt = NUM_OF_ARRAY - 1;
	}
	spin_lock_init(&stVdecIntr_Lock);
	/* Handshake interrupt remap */
	VDEC_GET_DE_IF_BASE(rev, 0, u32RegBasePh); // get DE_IPC base reg addr
	u32RegBasePh += 0x1E0; // add hand shake interrupt addr offset
	stpHand_Shake_Reg =
			(volatile HAND_SHAKE_INTR_T *)ioremap(u32RegBasePh, 0x20);
	/* register handshaking interrupt IRQ number to ISR handler */
	ret = request_irq(PQE_INTR_IRQ_NUM, _IRQHandler,
#if defined(CONFIG_VDEC_ON_FPGA)
					  IRQF_SHARED | IRQF_TRIGGER_HIGH,
#else
					  IRQF_SHARED,
#endif
					  "pqei", dev);
	if (ret < 0) {
		log_error("[DE_IPC] Hand shaking interrupt request_irq failed\n");
	}
	/* after vdec fw is reset, we clear pqe interrupt 0~5 */
	stpHand_Shake_Reg->pqe_intr_clear = HSK_INTR_BIT;
	stpHand_Shake_Reg->vdec_intr_enable = HSK_INTR_BIT;
	/* ARM CPU Case */
#ifndef __XTENSA__
	stpIntrCpu_Reg = (volatile INTR_CPU *)ioremap(CPU_INTR_EN_BASE_ADDR, 0x8);
	bit = stpIntrCpu_Reg->intr_cpu_flag_en;
	bit |= (0x3 << VDEC_PQE_INTR_EN_BIT);
	stpIntrCpu_Reg->intr_cpu_flag_en = bit;
#endif
}

// Call this function in connection time.
void DE_IPC_HAL_Open(UINT8 ui8DeIpcCh)
{
	unsigned long ulFlags;

	if (ui8DeIpcCh >= DE_IPC_NUM_OF_CH) {
		log_error("[DE_IPC][Err] Channel Number(%d)\n", ui8DeIpcCh);
		return;
	}
	gUpdateCnt[ui8DeIpcCh] = ui8DeIpcCh;
	/* vdec->pqe interrupt enable */
	spin_lock_irqsave(&stVdecIntr_Lock, ulFlags);
	stpHand_Shake_Reg->pqe_intr_clear = (0x1 << ui8DeIpcCh);
	spin_unlock_irqrestore(&stVdecIntr_Lock, ulFlags);
}

void DE_IPC_HAL_Close(UINT8 ui8DeIpcCh)
{
	if (ui8DeIpcCh >= DE_IPC_NUM_OF_CH) {
		log_error("[DE_IPC][Err] Channel Number(%d)\n", ui8DeIpcCh);
		return;
	}
	gUpdateCnt[ui8DeIpcCh] = ui8DeIpcCh;
}

void DE_IPC_HAL_Resume(void)
{
	UINT8 ui8DeIpcCh;

	for (ui8DeIpcCh = 0; ui8DeIpcCh < DE_IPC_NUM_OF_CH; ui8DeIpcCh++) {
		ui8Underrun[ui8DeIpcCh] = 0;
		_deipc_reset(stpDE_IPC_Reg[ui8DeIpcCh]);
	}
	if (stpHand_Shake_Reg) {
		/* after resume, we clear pqe interrupt 0~5 */
		stpHand_Shake_Reg->pqe_intr_clear = HSK_INTR_BIT;
		stpHand_Shake_Reg->vdec_intr_enable = HSK_INTR_BIT;
	}
}

void DE_IPC_HAL_SetUnderrun(UINT32 ch, UINT8 ui8Empty)
{
	if (ch < DE_IPC_NUM_OF_CH)
		ui8Underrun[ch] = ui8Empty;
}

inline BOOLEAN DE_IPC_HAL_SetNewFrame(UINT8 ui8DeIpcCh, S_DE_IPC_T *psDeIpc)
{
	volatile DEIPC_REG_T *pstDeIpcReg;
	const UINT32 ui32DownScaler = 0x10;
	UINT32 ui16FrameRateRes;
	UINT32 ui16FrameRateDiv;
	UINT16 ui16Width, ui16Height, ui16NextWidth, ui16NextHeight;
	UINT32 ui32H_Offset, ui32V_Offset;
	UINT32 ui32Next_H_Offset, ui32Next_V_Offset;
	UINT32 u32FrameInfo;

	enum {
		DEIPC_RASTER_MAP = 0,
		DEIPC_HEVC_PACKED_MAP = 1,
		DEIPC_G1_DECODER_8_4_MAP = 5,
		DEIPC_AV1_FBC_MAP = 11,
		DEIPC_INVALID_MAP = 0xFF,
	} u32DpbMapType;
	// for turn off deipc set
	if (!is_deipc_set)
		return TRUE;

	if (ui8DeIpcCh >= DE_IPC_NUM_OF_CH) {
		log_error("[DE_IPC][Err] Channel Number(%d)\n", ui8DeIpcCh);
		return FALSE;
	}
	// for generic AV
	if (ui8DeIpcCh == GAV_CH) {
		volatile DEIPC_REG_T *pstDeIpcGAVReg;
		UINT8 u8Wr;

		// In case of GAV, we do not send NULL IPC
		if (psDeIpc->ui32Y_FrameBaseAddr == 0)
			return FALSE;

		ddr_pool.wr_cnt++;
		// overflow check
		if (ddr_pool.wr_cnt == NUM_OF_ARRAY) {
			ddr_pool.wr_cnt = 0;
		}

		// ddr address
		u8Wr = ddr_pool.wr_cnt;
		if ((u8Wr < NUM_OF_ARRAY) && ddr_pool.pstDeipc_virt_addr[0] &&
			ddr_pool.deipc_physical_addr) {
			pstDeIpcReg = ddr_pool.pstDeipc_virt_addr[u8Wr];
		} else {
			return FALSE;
		}
		// deipc register of GAV channel
		pstDeIpcGAVReg = stpDE_IPC_Reg[ui8DeIpcCh];
		pstDeIpcGAVReg->y_frame_base_address = ddr_pool.deipc_physical_addr;
		pstDeIpcGAVReg->c_frame_base_address = ddr_pool.wr_cnt;
		log_user2("[DE_IPC %d]GAV addr base (%pap) virt(%p), wr %d\n",
				  ui8DeIpcCh, &(ddr_pool.deipc_physical_addr),
				  ddr_pool.pstDeipc_virt_addr[u8Wr], u8Wr);
	} else { // non generic AV
		pstDeIpcReg = stpDE_IPC_Reg[ui8DeIpcCh];
	}

	u32FrameBaseY[ui8DeIpcCh] = psDeIpc->ui32Y_FrameBaseAddr;
	u32FrameBaseC[ui8DeIpcCh] = psDeIpc->ui32C_FrameBaseAddr;

	if (u32FrameBaseY[ui8DeIpcCh])
		psDeIpc->ui32FrameCnt++;

	u32FrameInfo = psDeIpc->ui32FrameIdx & 0xFF;

	bit_mode[ui8DeIpcCh] = 0;
	switch (psDeIpc->eDpbMapType) {
	case LINEAR_MAP_DPB:
	case G1_MAP:
		u32DpbMapType = psDeIpc->eDpbMapType;
		break;
	case HEVC_MAP_DPB:
	case HEVC10_MAP_DPB:
		u32DpbMapType = DEIPC_HEVC_PACKED_MAP;
		if (psDeIpc->eDpbMapType == HEVC_MAP_DPB)
			bit_mode[ui8DeIpcCh] = 0;
		else if (psDeIpc->eDpbMapType == HEVC10_MAP_DPB)
			bit_mode[ui8DeIpcCh] = 1;
		break;
	case AV1_MAP:
	case AV1_10BIT_MAP:
		u32DpbMapType = DEIPC_AV1_FBC_MAP;
		if (psDeIpc->eDpbMapType == AV1_MAP)
			bit_mode[ui8DeIpcCh] = 0;
		else if (psDeIpc->eDpbMapType == AV1_10BIT_MAP)
			bit_mode[ui8DeIpcCh] = 1;
		break;
	case INVALID:
		log_trace("deipc:%d, no DPB map type\n", ui8DeIpcCh);
		u32DpbMapType = DEIPC_INVALID_MAP;
		break;
	default:
		log_warning("deipc:%d, unknown DPB map type %d\n", ui8DeIpcCh,
					psDeIpc->eDpbMapType);
		u32DpbMapType = DEIPC_INVALID_MAP;
	}
	/* frame information(index, dpbmaptype, smartbalance) */
	u32FrameInfo |= (((int)u32DpbMapType << 10) & 0x3C00);
	/* vdisp instance number */
	u32FrameInfo |= (((int)(psDeIpc->ui8VdispInstNumber) << 18) & 0x7C0000);
	/* film grain mode for BODP setting */
	u32FrameInfo |= (((int)(psDeIpc->bFGSMode) << 23) & 0x800000);

	pstDeIpcReg->frame_idx = u32FrameInfo;
	/* frame rate */
	ui16FrameRateRes = psDeIpc->ui16FrameRateRes;
	ui16FrameRateDiv = psDeIpc->ui16FrameRateDiv;
	while ((ui16FrameRateRes > 0xFFFF) || (ui16FrameRateDiv > 0xFFFF)) {
		ui16FrameRateRes /= ui32DownScaler;
		ui16FrameRateDiv /= ui32DownScaler;
	}
	/* cur frame size */
	ui16Width = psDeIpc->ui16PicWidth;
	ui16Height = psDeIpc->ui16PicHeight;
	ui32H_Offset = psDeIpc->ui32H_Offset;
	ui32V_Offset = psDeIpc->ui32V_Offset;
	// Crop (Requested by DE)
	if (ui32H_Offset & 0xFFFF) // right crop
	{
		ui16Width = psDeIpc->ui16PicWidth - (ui32H_Offset & 0xFFFF);
		ui32H_Offset &= ~0xFFFF;
	}

	if (ui32V_Offset & 0xFFFF) // bottom crop
	{
		ui16Height = psDeIpc->ui16PicHeight - (ui32V_Offset & 0xFFFF);
		ui32V_Offset &= ~0xFFFF;
	}
	/* next frame size */
	ui16NextWidth = psDeIpc->ui16NextPicWidth;
	ui16NextHeight = psDeIpc->ui16NextPicHeight;
	ui32Next_H_Offset = psDeIpc->ui32Next_H_Offset;
	ui32Next_V_Offset = psDeIpc->ui32Next_V_Offset;
	// Crop (Requested by DE)
	if (ui32Next_H_Offset & 0xFFFF) { // right crop
		ui16NextWidth = ui16NextWidth - (ui32Next_H_Offset & 0xFFFF);
	}
	if (ui32Next_V_Offset & 0xFFFF) { // bottom crop
		ui16NextHeight = ui16NextHeight - (ui32Next_V_Offset & 0xFFFF);
	}
	pstDeIpcReg->y_frame_base_address = u32FrameBaseY[ui8DeIpcCh];
	pstDeIpcReg->c_frame_base_address = u32FrameBaseC[ui8DeIpcCh];
	pstDeIpcReg->stride = ((psDeIpc->ui32TopBottomGap << 16) |
						   (psDeIpc->ui32Stride & 0xFFFF));
	pstDeIpcReg->frame_rate = ((UINT32)ui16FrameRateDiv << 16) |
							  ((UINT32)ui16FrameRateRes & 0xFFFF);
	pstDeIpcReg->extra_hdr_data_addr = psDeIpc->ui32AddrExtraHdr;
	pstDeIpcReg->picture_size = (ui16Width << 16) | ui16Height;
	pstDeIpcReg->next_picture_size = (ui16NextWidth << 16) | ui16NextHeight;
	pstDeIpcReg->h_offset = ui32H_Offset;
	pstDeIpcReg->v_offset = ui32V_Offset;
	pstDeIpcReg->pixel_aspect_ratio = ((UINT32)(psDeIpc->ui16ParW) << 16) |
									  ((UINT32)(psDeIpc->ui16ParH) & 0xFFFF);
	pstDeIpcReg->pts_info = psDeIpc->ui32PTS;
	pstDeIpcReg->next_pts_info = psDeIpc->ui32NextPTS;

	log_user1(
			"%d(vdisp %d):(Y:0x%07x) (C:0x%07x) %d %x %x %s %x %x %x %x(%dx%d)%x %x %x "
			"(%d/%d)%x %x PTS:%07d(%07d) %x %s svp %d ColFor %d pre-roll %d next size: %s, fgs %d\n",
			ui8DeIpcCh, psDeIpc->ui8VdispInstNumber, u32FrameBaseY[ui8DeIpcCh],
			u32FrameBaseC[ui8DeIpcCh], psDeIpc->ui32Stride,
			psDeIpc->ui32FrameIdx & 0xFF, psDeIpc->ui32ScalerFreeze,
			(psDeIpc->eDisplayMode == 3) ? "P" : "I", psDeIpc->ui32FieldRepeat,
			psDeIpc->ui32VdecPause, psDeIpc->ui32AddrExtraHdr,
			psDeIpc->ui32AddrExtra, psDeIpc->ui16PicWidth,
			psDeIpc->ui16PicHeight, psDeIpc->ui32H_Offset,
			psDeIpc->ui32V_Offset, psDeIpc->ui32UpdateInfo,
			psDeIpc->ui16FrameRateRes, psDeIpc->ui16FrameRateDiv,
			psDeIpc->ui16ParW, psDeIpc->ui16ParH, psDeIpc->ui32PTS,
			psDeIpc->ui32NextPTS, psDeIpc->eDpbMapType,
			(psDeIpc->bChangeDispMode == TRUE) ? "Change" : "No Change",
			psDeIpc->bSVP, psDeIpc->ui32ColorFormat, psDeIpc->bFreerun,
			(psDeIpc->ui16PicWidth == psDeIpc->ui16NextPicWidth) ? "no change" :
																   "change",
			psDeIpc->bFGSMode);

	return TRUE;
}

inline BOOLEAN DE_IPC_HAL_Update(UINT8 ui8DeIpcCh, S_DE_IPC_T *psDeIpc)
{
	UINT8 ui8Isdisconnect = 0;
	volatile DEIPC_REG_T *pstDeIpcReg;
	UINT32 ui32DisplayMode;
	UINT32 ui16FrameRateDiv;
	UINT32 ui16FrameRateRes;
	UINT32 ui32UpdateInfo = 0;
	UINT32 ui32display_info = 0;

	// for turn off deipc set
	if (!is_deipc_set)
		return TRUE;

	if (ui8DeIpcCh >= DE_IPC_NUM_OF_CH) {
		log_error("[DE_IPC][Err] Channel Number(%d)\n", ui8DeIpcCh);
		return FALSE;
	}
	// for generic AV
	if (ui8DeIpcCh == GAV_CH) {
		UINT8 u8Wr;

		// In case of GAV, we do not send NULL IPC
		if (psDeIpc->ui32Y_FrameBaseAddr == 0)
			return FALSE;

		u8Wr = ddr_pool.wr_cnt;
		if ((u8Wr < NUM_OF_ARRAY) && ddr_pool.pstDeipc_virt_addr[0] &&
			ddr_pool.deipc_physical_addr) {
			pstDeIpcReg = ddr_pool.pstDeipc_virt_addr[u8Wr];
		} else {
			return FALSE;
		}
	} else { // non generic AV
		pstDeIpcReg = stpDE_IPC_Reg[ui8DeIpcCh];
	}

	ui32DisplayMode = pstDeIpcReg->display_info & 0x7;

	switch (psDeIpc->eDisplayMode) {
	case DE_IPC_TOP_FIELD:
	case DE_IPC_BOTTOM_FIELD:
	case DE_IPC_FRAME:
		ui32DisplayMode = psDeIpc->eDisplayMode;
		break;

	default:
		log_warning("deipc:%d, unknown display mode %d\n", ui8DeIpcCh,
					psDeIpc->eDisplayMode);
	}

	//if HEVC interace, frame rate information is devided by 2
	if ((psDeIpc->eDisplayMode == DE_IPC_TOP_FIELD ||
		 psDeIpc->eDisplayMode == DE_IPC_BOTTOM_FIELD) &&
		(psDeIpc->eDpbMapType == 3 || psDeIpc->eDpbMapType == 4)) {
		ui16FrameRateRes = psDeIpc->ui16FrameRateRes;
		ui16FrameRateDiv = psDeIpc->ui16FrameRateDiv;
		ui16FrameRateDiv *= 2;
		pstDeIpcReg->frame_rate = ((UINT32)ui16FrameRateDiv << 16) |
								  ((UINT32)ui16FrameRateRes & 0xFFFF);
	}

	// g1 frame baseAddr recalculation
	if (psDeIpc->eDpbMapType == 5) {
		if (psDeIpc->eDisplayMode == DE_IPC_TOP_FIELD) {
			u32FrameBaseY[ui8DeIpcCh] = psDeIpc->ui32Y_FrameBaseAddr;
			u32FrameBaseC[ui8DeIpcCh] = psDeIpc->ui32C_FrameBaseAddr;
		} else if (psDeIpc->eDisplayMode == DE_IPC_BOTTOM_FIELD) {
			if (psDeIpc->ui32Y_FrameBaseAddrBot &&
				psDeIpc->ui32C_FrameBaseAddrBot) {
				u32FrameBaseY[ui8DeIpcCh] = psDeIpc->ui32Y_FrameBaseAddrBot;
				u32FrameBaseC[ui8DeIpcCh] = psDeIpc->ui32C_FrameBaseAddrBot;
			}
		}
		pstDeIpcReg->y_frame_base_address = u32FrameBaseY[ui8DeIpcCh];
		pstDeIpcReg->c_frame_base_address = u32FrameBaseC[ui8DeIpcCh];
	}
	ui32display_info = ((psDeIpc->ui32MaxResolution & 0x3) << 14) |
					   ((bit_mode[ui8DeIpcCh] & 0x3) << 6) |
					   ((psDeIpc->ui32VdecPause & 0x1) << 3) |
					   ((psDeIpc->ui32ColorFormat & 0x3) << 4) |
					   (ui32DisplayMode & 0x7);
	/* speed setting */
	if (psDeIpc->i32Speed >= 0) {
		pstDeIpcReg->speed = (0 << 31);
		pstDeIpcReg->speed |= (psDeIpc->i32Speed & 0xFFFFFFF);
	} else {
		pstDeIpcReg->speed = (1 << 31);
		pstDeIpcReg->speed |= ((-(psDeIpc->i32Speed)) & 0xFFFFFFF);
	}

	/* Initial frame check and set initial information */
	if (psDeIpc->ui32FrameCnt == 1)
		ui32display_info |= (0x1 << 8);

	/* must display information(bfreerun) */
	if (psDeIpc->bFreerun)
		ui32display_info |= (0x1 << 29);

	/* disconnect information */
	if (psDeIpc->bIsDisconnection) {
		ui8Isdisconnect = 1;
		ui32display_info |= (0x1 << 28);
		psDeIpc->bIsDisconnection = FALSE;
	}
	/* HFR information */
	if (psDeIpc->eHfrMode != DE_IPC_HFR_NONE)
		ui32display_info |= (0x1 << 27);

	/* Setting Flush information */
	if (psDeIpc->bFlush)
		ui32display_info |= (0x1 << 11);

	// Setting underrun information
	if (ui8Underrun[ui8DeIpcCh])
		ui32display_info |= (0x01 << 9);

	// SVP mode setting
	if (psDeIpc->bSVP)
		ui32display_info |= (0x1 << 31);

	/* direct media only flag setting */
	if (psDeIpc->bDirectMediaOnlyFlag)
		ui32display_info |= (0x1 << 30);

	/* vdec pause */
	if (!psDeIpc->ui32VdecPause)
		ui32UpdateInfo = (1 << 1);

#if defined(CHIP_NAME_m17)
	pstDeIpcReg->update = ui32UpdateInfo;
#else
	ui32display_info |= ((ui32UpdateInfo & 0x7) << 18);
	pstDeIpcReg->extra_data_addr = psDeIpc->ui32AddrExtra;
#endif
	pstDeIpcReg->display_info = ui32display_info;
	if (u32FrameBaseY[ui8DeIpcCh] && (ui8DeIpcCh != GAV_CH)) {
		/* set vdec -> pqe interrupt */
		if (psDeIpc->eHfrMode == DE_IPC_HFR_DUAL_CH) {
			if (gUpdateCnt[ui8DeIpcCh] % 2 == 0) {
				stpHand_Shake_Reg->vdec_intr_event = (0x1 << ui8DeIpcCh);
				log_user3("[DE_IPC%d][Idx %d] VDEC interrupt event !!!\n",
						  ui8DeIpcCh, psDeIpc->ui32FrameIdx & 0xFF);
			}
			gUpdateCnt[ui8DeIpcCh]++;
		} else {
			stpHand_Shake_Reg->vdec_intr_event = (0x1 << ui8DeIpcCh);
			log_user3("[DE_IPC%d][Idx %d] VDEC interrupt event !!!\n",
					  ui8DeIpcCh, psDeIpc->ui32FrameIdx & 0xFF);
		}
	}
	log_user2(
			"%d(vdisp %d):(Y:0x%07x) (C:0x%07x) %d %x %x %s %x %x %x %x(%dx%d)%x %x %x "
			"(%d/%d)%x %x PTS:%07d(%07d) %s svp %d 10bit %d ColFor %d DirMed %s spd %d"
			" cnt %d pre-roll %d next size: %s %s hfr: %s maxRes: %s\n",
			ui8DeIpcCh, psDeIpc->ui8VdispInstNumber, u32FrameBaseY[ui8DeIpcCh],
			u32FrameBaseC[ui8DeIpcCh], psDeIpc->ui32Stride,
			psDeIpc->ui32FrameIdx & 0xFF, psDeIpc->ui32ScalerFreeze,
			(psDeIpc->eDisplayMode == 1) ?
					"T" :
					((psDeIpc->eDisplayMode == 2) ? "B" : "P"),
			psDeIpc->ui32FieldRepeat, psDeIpc->ui32VdecPause,
			psDeIpc->ui32AddrExtraHdr, psDeIpc->ui32AddrExtra,
			psDeIpc->ui16PicWidth, psDeIpc->ui16PicHeight,
			psDeIpc->ui32H_Offset, psDeIpc->ui32V_Offset,
			psDeIpc->ui32UpdateInfo, psDeIpc->ui16FrameRateRes,
			psDeIpc->ui16FrameRateDiv, psDeIpc->ui16ParW, psDeIpc->ui16ParH,
			psDeIpc->ui32PTS, psDeIpc->ui32NextPTS,
			(psDeIpc->bChangeDispMode == TRUE) ? "Change" : "No Change",
			psDeIpc->bSVP, bit_mode[ui8DeIpcCh], psDeIpc->ui32ColorFormat,
			(psDeIpc->bDirectMediaOnlyFlag == TRUE) ? "TRUE" : "FALSE",
			psDeIpc->i32Speed, psDeIpc->ui32FrameCnt, psDeIpc->bFreerun,
			(psDeIpc->ui16PicWidth == psDeIpc->ui16NextPicWidth) ? "no change" :
																   "change",
			ui8Isdisconnect ? "DISCONNECT" : "CONNECT",
			(psDeIpc->eHfrMode == 0) ?
					"none" :
					((psDeIpc->eHfrMode == 1) ? "1-ch" : "2-ch"),
			(psDeIpc->ui32MaxResolution == 0) ?
					"UNKNOWN" :
					((psDeIpc->ui32MaxResolution == 1) ?
							 "2K" :
							 ((psDeIpc->ui32MaxResolution == 2) ? "4K" :
																  "8K")));

	return TRUE;
}

void DE_IPC_HAL_Send_HSKIntr(UINT8 ui8DeIpcCh)
{
	if (ui8DeIpcCh >= DE_IPC_NUM_OF_CH) {
		log_error("[DE_IPC][Err] Channel Number(%d)\n", ui8DeIpcCh);
		return;
	}
	if (stpHand_Shake_Reg) {
		stpHand_Shake_Reg->vdec_intr_event = (0x1 << ui8DeIpcCh);
		log_user2("[DE_IPC%d]VDEC interrupt event !!!\n", ui8DeIpcCh);
	}
}

/** @} */
