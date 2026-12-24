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
 * date       2011.11.08
 * note       Additional information.
 *
 * @addtogroup lg115x_vdec
 * @{
 */

/*------------------------------------------------------------------------------
 *   Control Constants
 *----------------------------------------------------------------------------*/
#define LOG_NAME vdec_vsync

/*------------------------------------------------------------------------------
 *   File Inclusions
 *----------------------------------------------------------------------------*/
#include "vsync_drv.h"
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/seq_file.h>
#include <linux/delay.h>
#include "hal/vsync.h"
#include "hal/top_rc.h"
#include "hal/vdec_base.h"
#include "log.h"
#include <asm/div64.h>
/*------------------------------------------------------------------------------
 *   Constant Definitions
 *----------------------------------------------------------------------------*/
#define VSYNC_INVAL_SRC 0xFF
#define VSYNC_INVAL_CH 0xFF
#define VDISP_INVALID_CHANNEL 0xFF
#define VSYNC_NUM_OF_WORK_Q 0x80
#define VSYNC_HFR_MODE_FLAG 1
/*------------------------------------------------------------------------------
 *   Macro Definitions
 *----------------------------------------------------------------------------*/
//#define MS_TO_NS(x) (x * 1E6L)
#define MS_TO_NS(x) (x * 1000000L)
//restrict vsync change delta value and vsync shift range
#define VSYNC_SHIFT_LIMIT 5 // kppm
#define VSYNC_SHIFT_LIMIT2 2 // kppm, for none standard rate
#define VSYNC_SHIFT_DELTA 300 // 27 MHz ticks
#define VSYNC_SHIFT_DELTA_LIMIT 300
#define VSYNC_SRC_CH 0xFF
static int vdec_vsync_shift_delta_limit = VSYNC_SHIFT_DELTA_LIMIT;
module_param(vdec_vsync_shift_delta_limit, int, 0644);

static int vdec_vsync_src_ch = VSYNC_SRC_CH;
module_param(vdec_vsync_src_ch, int, 0644);

static int vdec_vsync_shift_limit = VSYNC_SHIFT_LIMIT;
module_param(vdec_vsync_shift_limit, int, 0644);

static int vdec_vsync_shift_limit2 = VSYNC_SHIFT_LIMIT2;
module_param(vdec_vsync_shift_limit2, int, 0644);

static int vdec_vsync_shift_delta = VSYNC_SHIFT_DELTA;
module_param(vdec_vsync_shift_delta, int, 0644);
/*------------------------------------------------------------------------------
 *   Type Definitions
 *----------------------------------------------------------------------------*/
typedef struct {
	SINT32 i32PhaseShift;
	SINT32 i32NextPhaseShift;
	UINT32 u32NextResidual;
	UINT32 u32NextDivider;
	BOOLEAN bNextInterlaced;
	SINT32 max_shift;
	UINT32 dco_intv27M;
	UINT32 cur_intv27M;
	UINT32 min_intv27M;
	UINT32 max_intv27M;
	UINT32 base_intv27M;
	UINT8 vsync_src_ch;
	unsigned int vsync_disp_mode;
	struct {
		UINT32 ui32FrameResidual;
		UINT32 ui32FrameDivider;
		UINT32 ui32FrameDuration90K;
		BOOLEAN bInterlaced;
	} Rate;
	struct {
		UINT8 u8VsyncCh;
	} Config;
} VSYNC_CH_T;

/*------------------------------------------------------------------------------
 *   External Function Prototype Declarations
 *----------------------------------------------------------------------------*/
extern void _VDISP_VVsyncCallback(UINT8 u8VsyncCh);

/*------------------------------------------------------------------------------
 *   External Variables
 *----------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
 *   global Functions
 *----------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
 *   global Variables
 *----------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
 *   Static Function Prototypes Declarations
 *----------------------------------------------------------------------------*/
static void _ISR_VSync(UINT8 ui8VSyncCh);
static void _vsync_set_rate_info(VSYNC_CH_T *pstVsync, UINT32 ui32FrameRateRes,
								 UINT32 ui32FrameRateDiv, BOOLEAN bInterlaced);

/*------------------------------------------------------------------------------
 *   Static Variables
 *----------------------------------------------------------------------------*/
#if 0 //!defined (CHIP_NAME_m19) && defined (__XTENSA__)
static VSYNC_CH_T	gsVSync[VSYNC_NUM_OF_CH] __attribute__((section(".dram0_bss.bss")));
#else
static VSYNC_CH_T gsVSync[VSYNC_NUM_OF_CH];
#endif

static VSYNC_CB fnFeedCallback = NULL;
static int phaseshift_disable = 0;
module_param_named(vsync_disable_phaseshift, phaseshift_disable, int, 0644);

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

void _vsync_reset(VSYNC_CH_T *pstVsync)
{
	pstVsync->i32PhaseShift = 0;
	pstVsync->i32NextPhaseShift = 0;
	pstVsync->dco_intv27M = 0;
	pstVsync->max_shift = 10800;
}

void VSync_Init(VSYNC_CB fnCallback)
{
	UINT8 i;

	log_noti("[VSYNC] Vsync Init: 0x%p, %s\n", gsVSync, __FUNCTION__);

	fnFeedCallback = fnCallback;

	for (i = 0; i < VSYNC_NUM_OF_CH; i++) {
		gsVSync[i].Rate.ui32FrameResidual = 0x0;
		gsVSync[i].Rate.ui32FrameDivider = 0x1;
		gsVSync[i].Rate.ui32FrameDuration90K = 0x0;
		gsVSync[i].Rate.bInterlaced = TRUE;
		gsVSync[i].dco_intv27M = 0;
		gsVSync[i].cur_intv27M = 0;
		gsVSync[i].base_intv27M = 0;
		gsVSync[i].min_intv27M = 0;
		gsVSync[i].max_intv27M = 0xFFFFFFFF;
		gsVSync[i].vsync_src_ch = VSYNC_INVAL_SRC;
		gsVSync[i].Config.u8VsyncCh = i;
		gsVSync[i].vsync_disp_mode = 0;
	}
	VSync_HAL_Init();
	VSync_HAL_IRQ_Init(_ISR_VSync);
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
void _vsync_free_hw_src(UINT8 vsync_ch)
{
	VSYNC_CH_T *pstVsync;
	BOOLEAN is_enable;

	pstVsync = &gsVSync[vsync_ch];
	if (pstVsync->vsync_src_ch == VSYNC_INVAL_SRC) {
		log_trace("[VSYNC%d] already free vsync src\n", pstVsync->vsync_src_ch);
		return;
	}
	is_enable = TOP_HAL_IsVsyncIntrEnable(VSYNC0 + (pstVsync->vsync_src_ch));
	if (is_enable) {
		TOP_HAL_DisableVsyncIntr(VSYNC0 + pstVsync->vsync_src_ch);
		TOP_HAL_ClearVsyncIntr(VSYNC0 + pstVsync->vsync_src_ch);
		log_noti("[VSYNC%u] Vsync src %u disable interrupt\n", vsync_ch,
				 pstVsync->vsync_src_ch);
	} else {
		log_error("[VSYNC%u] VSync Intr %u Already Disabled\n", vsync_ch,
				  pstVsync->vsync_src_ch);
	}
	pstVsync->vsync_src_ch = VSYNC_INVAL_SRC;
}

void _vsync_set_hw_src(UINT8 vsync_ch, UINT8 vsync_src_ch)
{
	VSYNC_CH_T *pstVsync;

	log_noti("[VSYNC%u] set vsync source to src %u\n", vsync_ch, vsync_src_ch);

	pstVsync = &gsVSync[vsync_ch];
	if (vsync_src_ch == pstVsync->vsync_src_ch) {
		log_trace("[VSYNC%d] already set same vsync src(%u)\n", vsync_ch,
				  vsync_src_ch);
		return;
	}

	pstVsync->vsync_src_ch = vsync_src_ch;
	VSync_HAL_SetVsyncField(vsync_src_ch, pstVsync->Rate.ui32FrameResidual,
							pstVsync->Rate.ui32FrameDivider,
							pstVsync->Rate.bInterlaced);
	_vsync_reset(pstVsync);
	TOP_HAL_ClearVsyncIntr(VSYNC0 + vsync_src_ch);
	TOP_HAL_EnableVsyncIntr(VSYNC0 + vsync_src_ch);
	VSync_HAL_EnableVsync(vsync_src_ch);

	log_noti("[VSYNC%d] Enable Interrupt Vsync Src %d\n", vsync_ch,
			 vsync_src_ch);
}

UINT8 VSync_SetVsyncSrc(UINT8 vsync_ch, UINT8 vsync_src_ch)
{
	UINT8 pre_src_ch = VSYNC_INVAL_SRC;
	VSYNC_CH_T *pstVsync;

	log_noti("[VSYNC%u] set vsync source to %u\n", vsync_ch, vsync_src_ch);

	pstVsync = &gsVSync[vsync_ch];
	pre_src_ch = pstVsync->vsync_src_ch;

	if (vsync_src_ch < VSYNC_NUM_OF_CH) {
		_vsync_free_hw_src(vsync_ch);
		if (vsync_src_ch != VSYNC_INVAL_SRC)
			_vsync_set_hw_src(vsync_ch, vsync_src_ch);
	} else {
		log_noti("[VSYNC%u] inval vsync %u\n", vsync_ch, vsync_src_ch);
	}

	return pre_src_ch;
}

UINT8 VSync_Open(UINT8 vsync_ch, VSYNC_OPENPARAM *pstVsyncOpenParam)
{
	VSYNC_CH_T *pstVsync;
	UINT8 vsync_src_ch = VSYNC_INVAL_SRC;
	UINT32 ui32FrRes, ui32FrDiv;
	BOOLEAN bIsIntrEnable;

	if (vsync_ch >= VSYNC_NUM_OF_CH) {
		log_error("[VSYNC] try to open wrong vsync ch num %u\n", vsync_ch);
		return VSYNC_INVAL_CH;
	}
	pstVsync = &gsVSync[vsync_ch];
	pstVsync->vsync_disp_mode = pstVsyncOpenParam->disp_mode;
	// (2019.07.02) For HFR frame rate seamless.
	// In case of "HFR mode"
	// (1) set vsync frame rate to 100Hz or 120Hz when vsync is opened.
	// (2) do not change vsync frame rate until vsync is closed.
	if (pstVsync->vsync_disp_mode & (1 << VSYNC_HFR_MODE_FLAG)) {
		ui32FrRes = pstVsyncOpenParam->ui32FrameRateRes;
		ui32FrDiv = pstVsyncOpenParam->ui32FrameRateDiv;
		// 120Hz
		if (!((120 * ui32FrDiv) % ui32FrRes)) {
			pstVsyncOpenParam->ui32FrameRateRes = 120;
			pstVsyncOpenParam->ui32FrameRateDiv = 1;
		} // 100Hz
		else if (!((100 * ui32FrDiv) % ui32FrRes)) {
			pstVsyncOpenParam->ui32FrameRateRes = 100;
			pstVsyncOpenParam->ui32FrameRateDiv = 1;
		}
		pstVsyncOpenParam->bInterlaced = FALSE;
	}
	/* save info in vsync struct */
	pstVsync->u32NextResidual = pstVsyncOpenParam->ui32FrameRateRes;
	pstVsync->u32NextDivider = pstVsyncOpenParam->ui32FrameRateDiv;
	pstVsync->bNextInterlaced = pstVsyncOpenParam->bInterlaced;

	/* vsync src channel setting */
	vsync_src_ch = vsync_ch;

	_vsync_set_rate_info(pstVsync, pstVsync->u32NextResidual,
						 pstVsync->u32NextDivider, pstVsync->bNextInterlaced);
	VSync_SetVsyncSrc(vsync_ch, vsync_src_ch);
	log_noti("[VSYNC%d] Vsync Open fr(%d/%d) bInter(%d) %s\n", vsync_src_ch,
			 pstVsync->u32NextResidual, pstVsync->u32NextDivider,
			 pstVsync->bNextInterlaced,
			 (pstVsync->vsync_disp_mode & (1 << VSYNC_HFR_MODE_FLAG)) ? "HFR" :
																		"");

	bIsIntrEnable = TOP_HAL_IsVsyncIntrEnable(VSYNC0 + vsync_src_ch);
	if (bIsIntrEnable == FALSE)
		log_error("[VSYNC%d] VSync Src Interrupt Disabled\n", vsync_src_ch);

	return vsync_ch;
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
void VSync_Close(UINT8 ui8VSyncCh)
{
	VSYNC_CH_T *pstVsync;

	if (ui8VSyncCh >= VSYNC_NUM_OF_CH) {
		log_error("[VSYNC%d][Err] %s\n", ui8VSyncCh, __FUNCTION__);
		return;
	}

	log_noti("[VSYNC%d] close\n", ui8VSyncCh);
	pstVsync = &gsVSync[ui8VSyncCh];

	_vsync_free_hw_src(ui8VSyncCh);
	log_noti("[VSYNC%d] %s \n", ui8VSyncCh, __FUNCTION__);

	pstVsync->Rate.ui32FrameResidual = 0x0;
	pstVsync->Rate.ui32FrameDivider = 0x1;
	pstVsync->Rate.ui32FrameDuration90K = 0x0;
	pstVsync->Rate.bInterlaced = TRUE;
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
UINT32 VSync_CalFrameDuration(UINT32 ui32FrameRateRes, UINT32 ui32FrameRateDiv)
{
	//use do_div() function
	UINT64 ui64FrameRateDiv90K_Scaled;

	if (ui32FrameRateRes == 0)
		return 0;

	ui64FrameRateDiv90K_Scaled = (UINT64)ui32FrameRateDiv * 90000;
	do_div(ui64FrameRateDiv90K_Scaled,
		   ui32FrameRateRes); //do_div(x,y) -> x = x/y

	return ui64FrameRateDiv90K_Scaled;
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

void VSync_SetMaxShift(UINT8 ui8VSyncCh, SINT32 max)
{
	log_noti("[VSYNC%d] shift %d\n", ui8VSyncCh, max);

	gsVSync[ui8VSyncCh].max_shift = max;
	gsVSync[ui8VSyncCh].max_intv27M = gsVSync[ui8VSyncCh].cur_intv27M + max;
	gsVSync[ui8VSyncCh].min_intv27M = gsVSync[ui8VSyncCh].cur_intv27M - max;
}

void VSync_SetPhaseShift(UINT8 ui8VSyncCh, SINT32 i32ShiftDelta90K)
{
	SINT32 i32ShiftDelta27M;

	if (phaseshift_disable)
		return;

	log_noti("[VSYNC%d] shift %d(90K)\n", ui8VSyncCh, i32ShiftDelta90K);

	i32ShiftDelta27M = 27000000 / 90000 * i32ShiftDelta90K;

	gsVSync[ui8VSyncCh].i32NextPhaseShift = i32ShiftDelta27M;
}

void VSync_SetDcoFrameRate(UINT8 ui8VSyncCh, UINT32 ui32FrameRateRes,
						   UINT32 ui32FrameRateDiv)
{
	VSYNC_CH_T *pstVsync;
	UINT64 t;

	if (ui8VSyncCh >= VSYNC_NUM_OF_CH) {
		log_error("[VSYNC%d][Err] Channel Number, %s\n", ui8VSyncCh,
				  __FUNCTION__);
		return;
	}

	if (ui32FrameRateRes == 0) {
		log_error("[VSYNC%d][Err] wrong frame info. res %d div %d\n",
				  ui8VSyncCh, ui32FrameRateRes, ui32FrameRateDiv);
		return;
	}

	pstVsync = &gsVSync[ui8VSyncCh];
	//frame interval about 300 frame average value
	t = (UINT64)ui32FrameRateDiv * 27000000;
	do_div(t, ui32FrameRateRes);

	pstVsync->dco_intv27M = (UINT32)t;

	log_noti("[VSYNC%d] Set dco rate. res/div %u/%u, 27M %u", ui8VSyncCh,
			 ui32FrameRateRes, ui32FrameRateDiv, pstVsync->dco_intv27M);
	return;
}

BOOLEAN VSync_SetNextVsyncField(UINT8 ui8VSyncCh, UINT32 ui32FrameRateRes,
								UINT32 ui32FrameRateDiv, BOOLEAN bInterlaced)
{
	if (ui8VSyncCh >= VSYNC_NUM_OF_CH) {
		log_error("[VSYNC%d][Err] Channel Number, %s\n", ui8VSyncCh,
				  __FUNCTION__);
		return FALSE;
	}
	gsVSync[ui8VSyncCh].u32NextResidual = ui32FrameRateRes;
	gsVSync[ui8VSyncCh].u32NextDivider = ui32FrameRateDiv;
	gsVSync[ui8VSyncCh].bNextInterlaced = bInterlaced;

	return TRUE;
}

UINT32 VSync_GetVsyncIntv(UINT8 ui8VSyncCh)
{
	VSYNC_CH_T *pstVsync;
	UINT32 ret;

	if (ui8VSyncCh >= VSYNC_NUM_OF_CH) {
		log_error("[VSYNC%d][Err] Channel Number, %s\n", ui8VSyncCh,
				  __FUNCTION__);
		return 3003;
	}

	pstVsync = &gsVSync[ui8VSyncCh];
	ret = pstVsync->Rate.ui32FrameDuration90K;

	if (pstVsync->Rate.bInterlaced)
		ret /= 2;

	return ret;
}

UINT32 _vsync_get_base_intv27M(UINT32 intv27M)
{
	UINT32 ret;
	SINT32 diff10k;

	if (intv27M < 900000 / 2 - 1000)
		return 0;
	else if (intv27M < 900900 / 2 + 1000) // 59.94, 60 Hz
		ret = 900000 / 2;
	else if (intv27M < 1081080 / 2 + 1000) // 49.5, 50 Hz
		ret = 1080000 / 2;
	else if (intv27M < 900900 + 1000) // 29.97, 30 Hz
		ret = 900000;
	else if (intv27M < 1081080 + 1000) // 24.97, 25 Hz
		ret = 1080000;
	else if (intv27M < 1126125 + 1000) // 23.97, 24 Hz
		ret = 1125000;
	else
		return 0;

	diff10k = ((SINT32)(intv27M - ret)) * 10000;
	diff10k /= ret;

	if (diff10k > 11 || diff10k < -11)
		ret = 0;

	return ret;
}

static void _vsync_set_rate_info(VSYNC_CH_T *pstVsync, UINT32 ui32FrameRateRes,
								 UINT32 ui32FrameRateDiv, BOOLEAN bInterlaced)
{
	UINT32 ui32FrameDuration90K;
	UINT64 t;

	ui32FrameDuration90K =
			VSync_CalFrameDuration(ui32FrameRateRes, ui32FrameRateDiv);

	pstVsync->Rate.ui32FrameResidual = ui32FrameRateRes;
	pstVsync->Rate.ui32FrameDivider = ui32FrameRateDiv;
	pstVsync->Rate.bInterlaced = bInterlaced;
	pstVsync->Rate.ui32FrameDuration90K = ui32FrameDuration90K;

	t = (UINT64)27000000 * ui32FrameRateDiv;
	do_div(t, ui32FrameRateRes);
	pstVsync->cur_intv27M = (UINT32)t;
	pstVsync->base_intv27M = _vsync_get_base_intv27M(pstVsync->cur_intv27M);
	//24 or 23.976Hz video could be miss sync lock for DE/U14/URSA9
	//so, VDED vsync shift variation range should be restricted in H13
	if (pstVsync->base_intv27M == 1125000) {
		pstVsync->min_intv27M =
				pstVsync->cur_intv27M - vdec_vsync_shift_delta_limit;
		pstVsync->max_intv27M =
				pstVsync->cur_intv27M + vdec_vsync_shift_delta_limit;
	} else if (pstVsync->base_intv27M != 0) {
		t = (UINT64)pstVsync->base_intv27M * (1000 - vdec_vsync_shift_limit);
		do_div(t, 1000);
		pstVsync->min_intv27M = t + 20;
		t = (UINT64)pstVsync->base_intv27M * (1000 + vdec_vsync_shift_limit);
		do_div(t, 1000);
		pstVsync->max_intv27M = t - 20;
	} else {
		pstVsync->base_intv27M = pstVsync->cur_intv27M;
		t = (UINT64)pstVsync->base_intv27M * (1000 - vdec_vsync_shift_limit2);
		do_div(t, 1000);
		pstVsync->min_intv27M = t + 20;
		t = (UINT64)pstVsync->base_intv27M * (1000 + vdec_vsync_shift_limit2);
		do_div(t, 1000);
		pstVsync->max_intv27M = t - 20;
	}
}

BOOLEAN VSync_SetVsyncField(UINT8 ui8VSyncCh, UINT32 ui32FrameRateRes,
							UINT32 ui32FrameRateDiv, BOOLEAN bInterlaced)
{
	SINT32 i32NextPhaseShift = 0;
	BOOLEAN bUpdated = FALSE;
	VSYNC_CH_T *pstVsync;

	if (ui8VSyncCh >= VSYNC_NUM_OF_CH) {
		log_error("[VSYNC%d][Err] Channel Number, %s\n", ui8VSyncCh,
				  __FUNCTION__);
		return FALSE;
	}

	pstVsync = &gsVSync[ui8VSyncCh];
	if ((ui32FrameRateRes == 0) || (ui32FrameRateDiv == 0)) {
		return FALSE;
	}
	// If we need to change vsync rate dynamically
	// for example the case of camera app.
	// dco_intv27M : 300frame average frame duration value
	// cur_intv27M : frame duration current frame
	// In case of freen ignore sync, dco_intV27M value is setted
	if (pstVsync->dco_intv27M)
		i32NextPhaseShift = pstVsync->dco_intv27M - pstVsync->cur_intv27M;

	//27M
	if (pstVsync->i32NextPhaseShift != 0) {
		// dynamic rate change or just phase shift?

		// case for just pahse shift
		if (i32NextPhaseShift == 0) {
			i32NextPhaseShift = pstVsync->i32NextPhaseShift;
		}
		// case for dynamic rate change & phase shift
		else if (i32NextPhaseShift > 0) {
			if (pstVsync->i32NextPhaseShift > i32NextPhaseShift)
				i32NextPhaseShift = pstVsync->i32NextPhaseShift;
			else if (pstVsync->i32NextPhaseShift < 0)
				i32NextPhaseShift += pstVsync->i32NextPhaseShift;
		} else {
			if (pstVsync->i32NextPhaseShift < i32NextPhaseShift)
				i32NextPhaseShift = pstVsync->i32NextPhaseShift;
			else if (pstVsync->i32NextPhaseShift > 0)
				i32NextPhaseShift += pstVsync->i32NextPhaseShift;
		}
	}

	log_user2("[VSYNC%d] avg %u avg diff %d chgto %d  cur %d shift %d(27M)\n",
			  ui8VSyncCh, pstVsync->dco_intv27M,
			  pstVsync->dco_intv27M - pstVsync->cur_intv27M, i32NextPhaseShift,
			  pstVsync->i32PhaseShift, pstVsync->i32NextPhaseShift);

	// limit changing delta.
	// because chnaging vsync interval too much make disply(DE, FRC) wrong
	if (pstVsync->i32PhaseShift - i32NextPhaseShift > vdec_vsync_shift_delta) {
		i32NextPhaseShift = pstVsync->i32PhaseShift - vdec_vsync_shift_delta;
	}
	if (pstVsync->i32PhaseShift - i32NextPhaseShift < -vdec_vsync_shift_delta) {
		i32NextPhaseShift = pstVsync->i32PhaseShift + vdec_vsync_shift_delta;
	}
	// limit absolute value
	// make vsync interval not too larg nor small
	if (pstVsync->cur_intv27M + i32NextPhaseShift > pstVsync->max_intv27M) {
		i32NextPhaseShift = pstVsync->max_intv27M - pstVsync->cur_intv27M;
	} else if (pstVsync->cur_intv27M + i32NextPhaseShift <
			   pstVsync->min_intv27M) {
		i32NextPhaseShift = pstVsync->min_intv27M - pstVsync->cur_intv27M;
	}

	// if there is chnage of vsync interval
	if ((pstVsync->Rate.ui32FrameResidual != ui32FrameRateRes) ||
		(pstVsync->Rate.ui32FrameDivider != ui32FrameRateDiv) ||
		(pstVsync->Rate.bInterlaced != bInterlaced) ||
		(pstVsync->i32PhaseShift != i32NextPhaseShift)) {
		UINT32 ui32FieldRate_Prev;
		UINT32 ui32FieldRate_Curr;
		UINT32 pre_intv90K;

		pre_intv90K = pstVsync->Rate.ui32FrameDuration90K;

		_vsync_set_rate_info(pstVsync, ui32FrameRateRes, ui32FrameRateDiv,
							 bInterlaced);

		ui32FieldRate_Prev = (pstVsync->Rate.bInterlaced == TRUE) ? 2 : 1;
		ui32FieldRate_Curr = (bInterlaced == TRUE) ? 2 : 1;

		log_noti("[VSYNC%d]FieldDuration90k: %d --> %d %d/%d shift %d\n",
				 ui8VSyncCh,
				 pstVsync->Rate.ui32FrameDuration90K / ui32FieldRate_Prev,
				 pre_intv90K / ui32FieldRate_Curr, pre_intv90K,
				 ui32FieldRate_Curr, i32NextPhaseShift);

		if (!VSync_HAL_IntField(ui8VSyncCh)) {
			pstVsync->i32PhaseShift = i32NextPhaseShift;
			if (ui8VSyncCh < VSYNC_NUM_OF_CH)
				VSync_HAL_SetVsyncShift(ui8VSyncCh, pstVsync->i32PhaseShift);
		}
		VSync_HAL_SetVsyncField(ui8VSyncCh, ui32FrameRateRes, ui32FrameRateDiv,
								bInterlaced);
		bUpdated = TRUE;
	}

	if (pstVsync->i32NextPhaseShift && !VSync_HAL_IntField(ui8VSyncCh)) {
		SINT32 pre_break, abs;

		// Calculate when we need to break vsync shift.
		// Because we can't set vsync shift value to 0 from big shift value.
		// Therefore we calculate the timming to break
		// and start to decrease shift value slowly
		pre_break = pstVsync->i32PhaseShift * pstVsync->i32PhaseShift;
		pre_break /= 2 * vdec_vsync_shift_delta;

		if (pstVsync->i32NextPhaseShift > 0)
			abs = pstVsync->i32NextPhaseShift;
		else
			abs = -(pstVsync->i32NextPhaseShift);

		if (abs >= pre_break)
			pstVsync->i32NextPhaseShift -= pstVsync->i32PhaseShift;
		else
			pstVsync->i32NextPhaseShift = 0;
	}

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
UINT32 VSYNC_GetFieldDuration(UINT8 u8VSyncCh)
{
	UINT32 u32Ret;

	u32Ret = gsVSync[u8VSyncCh].Rate.ui32FrameDuration90K;
	if (gsVSync[u8VSyncCh].Rate.bInterlaced)
		u32Ret = u32Ret >> 1;

	return u32Ret;
}

static void _ISR_VSync(UINT8 vsync_src_ch)
{
	UINT32 u32Gstc;
	VSYNC_CH_T *pstVsync = NULL;

	if (vsync_src_ch >= VSYNC_NUM_OF_CH) {
		log_error("[VSRC%d] Channel NO. %s\n", vsync_src_ch, __FUNCTION__);
	} else {
		u32Gstc = TOP_HAL_GetGSTCC();
		log_user3("[VSRC%d] GSTC %d  Field %d\n", vsync_src_ch, u32Gstc,
				  VSync_HAL_IntField(vsync_src_ch));

		// 1) Get new frame : next frame pop-> match check
		_VDISP_VVsyncCallback(vsync_src_ch);

		// 2) Set new frame de if and Update display
		if (fnFeedCallback != NULL)
			fnFeedCallback(vsync_src_ch);

		// 3) Set vsync field
		pstVsync = &gsVSync[vsync_src_ch];
		if (pstVsync) {
			VSync_SetVsyncField(vsync_src_ch, pstVsync->u32NextResidual,
								pstVsync->u32NextDivider,
								pstVsync->bNextInterlaced);
		}
	}
	return;
}

#define VDS_DPRINT(frm, args...) seq_printf(m, frm, ##args)
void _vsync_print_channel(struct seq_file *m, VSYNC_CH_T *pstVsyncCh)
{
	VDS_DPRINT(" i32PhaseShift     : %d\n", (UINT32)pstVsyncCh->i32PhaseShift);
	VDS_DPRINT(" i32NextPhaseShift : %d\n",
			   (UINT32)pstVsyncCh->i32NextPhaseShift);
	VDS_DPRINT(" u32NextResidual   : %u\n",
			   (UINT32)pstVsyncCh->u32NextResidual);
	VDS_DPRINT(" u32NextDivider    : %u\n", (UINT32)pstVsyncCh->u32NextDivider);
	VDS_DPRINT(" bNextInterlaced   : %u\n",
			   (UINT32)pstVsyncCh->bNextInterlaced);
	VDS_DPRINT(" ui32FrameResidual    : %u\n",
			   (UINT32)pstVsyncCh->Rate.ui32FrameResidual);
	VDS_DPRINT(" ui32FrameDivider     : %u\n",
			   (UINT32)pstVsyncCh->Rate.ui32FrameDivider);
	VDS_DPRINT(" ui32FrameDuration90K : %u\n",
			   (UINT32)pstVsyncCh->Rate.ui32FrameDuration90K);
	VDS_DPRINT(" bInterlaced          : %u\n",
			   (UINT32)pstVsyncCh->Rate.bInterlaced);
	VDS_DPRINT(" u8VsyncCh   : %u\n", (UINT32)pstVsyncCh->Config.u8VsyncCh);
	VDS_DPRINT(" max_shift         : %d\n", (UINT32)pstVsyncCh->max_shift);
	VDS_DPRINT(" dco_intv27M       : %u\n", pstVsyncCh->dco_intv27M);
	VDS_DPRINT(" cur_intv27M       : %u\n", pstVsyncCh->cur_intv27M);
	VDS_DPRINT(" min_intv27M       : %u\n", pstVsyncCh->min_intv27M);
	VDS_DPRINT(" max_intv27M       : %u\n", pstVsyncCh->max_intv27M);
	VDS_DPRINT(" base_intv27M      : %u\n", pstVsyncCh->base_intv27M);
	VDS_DPRINT(" vsync_src_ch         : %u\n", pstVsyncCh->vsync_src_ch);
	VDS_DPRINT("\n\n");
}

void VSYNC_PrintDebug(struct seq_file *m)
{
	VSYNC_CH_T *pstVsyncCh;
	UINT32 i;

	for (i = 0; i < VSYNC_NUM_OF_CH; i++) {
		pstVsyncCh = &gsVSync[i];
		if (pstVsyncCh->Rate.ui32FrameDuration90K != 0) {
			VDS_DPRINT("====  Vsync #%d [%p]  ====\n", i, pstVsyncCh);
			_vsync_print_channel(m, pstVsyncCh);
		}
	}

#undef VDS_DPRINT
}

void VSYNC_Suspend(void)
{
	VSync_HAL_Suspend();
}

void VSYNC_Resume(void)
{
	VSync_HAL_Resume();
}

void VSYNC_SetDpbMapMode(UINT8 ui8SyncCh, UINT32 ui32DpbMapMode)
{
	VSync_HAL_SetDpbMapMode(ui8SyncCh, ui32DpbMapMode);
}

UINT32 VSYNC_GetClkCnt(UINT8 vsync_ch)
{
	if (vsync_ch >= VSYNC_NUM_OF_CH) {
		log_error("[VSRC %d] Channel No. %s\n", vsync_ch, __FUNCTION__);
		return 0;
	}
	return VSync_HAL_GetClkCounter(vsync_ch);
}
