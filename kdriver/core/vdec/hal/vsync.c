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
 * date       2010.03.11
 * note       Additional information.
 *
 * @addtogroup h13_vdec
 * @{
 */

/*----------------------------------------------------------------------------------------
 *   Control Constants
 *---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
 *   File Inclusions
 *---------------------------------------------------------------------------------------*/
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/io.h>
#include <linux/interrupt.h>
#include "asm/div64.h"
#include "vdec_type_defs.h"
#include "hal/vdec_base.h"
#include "hal/vsync_reg.h"
#include "hal/vsync.h"
#include "hal/top_rc.h"
#include "log.h"

/*----------------------------------------------------------------------------------------
 *   Constant Definitions
 *---------------------------------------------------------------------------------------*/
logm_define(vdec_hal_vsync, log_level_warning);
logm_define(vdec_hal_vsync_latency, log_level_warning);
/*----------------------------------------------------------------------------------------
 *   Macro Definitions
 *---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
 *   Type Definitions
 *---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
 *   External Function Prototype Declarations
 *---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
 *   External Variables
 *---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
 *   global Functions
 *---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
 *   global Variables
 *---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
 *   Static Function Prototypes Declarations
 *---------------------------------------------------------------------------------------*/
static void (*_fpHandler)(UINT8 ch);
/*----------------------------------------------------------------------------------------
 *   Static Variables
 *---------------------------------------------------------------------------------------*/
static volatile Sync_REG_T *stpSync_Reg = NULL;
static Sync_REG_T *reg_backup;
static SINT32 i32PhaseShift[VSYNC_NUM_OF_CH] = {
	0,
};
static BOOLEAN bCurInterlaced[VSYNC_NUM_OF_CH];
static UINT32 ui32DpbMap[VSYNC_NUM_OF_CH];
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
void VSync_HAL_Init(void)
{
	UINT8 ch;

	stpSync_Reg = (volatile Sync_REG_T *)ioremap(VDEC_REG_SYNC_BASE, 0x20);
	VSync_HAL_Reset();

	// set VDEC/DE vsync connection
	// Just HW reg set Vsync and PQE sync to 1:1 mapping
	// vsync 0 --- pqe 0
	// vsync 1 --- pqe 1
	//   .          .
	//   .          .
	// vsync 5 --- pqe 5
	for (ch = 0; ch < VSYNC_NUM_OF_CH; ch++) {
		VSync_HAL_SelVsync(ch, ch);
	}
}

void VSync_HAL_Suspend(void)
{
	logm_noti(vdec_hal_vsync, "suspend...\n");

	reg_backup = kmalloc(sizeof(*reg_backup), GFP_ATOMIC);
	if (!reg_backup) {
		logm_error(vdec_hal_vsync, "no memory for register backup\n");
		return;
	}

	memcpy((void *)reg_backup, (void *)stpSync_Reg, sizeof(*stpSync_Reg));

	logm_noti(vdec_hal_vsync, "suspend... done.\n");
}

void VSync_HAL_Resume(void)
{
	logm_noti(vdec_hal_vsync, "resume...\n");

	VSync_HAL_Reset();

	if (reg_backup) {
		memcpy((void *)stpSync_Reg, (void *)reg_backup, sizeof(*stpSync_Reg));

		kfree(reg_backup);
	} else
		logm_error(vdec_hal_vsync, "no reg_backup\n");

	//vsync update !!
	stpSync_Reg->sync_update.reg_vsync0_update = 1;
	stpSync_Reg->sync_update.reg_vsync1_update = 1;
	stpSync_Reg->sync_update.reg_vsync2_update = 1;
	stpSync_Reg->sync_update.reg_vsync3_update = 1;
	stpSync_Reg->sync_update.reg_vsync4_update = 1;
	stpSync_Reg->sync_update.reg_vsync5_update = 1;

	logm_noti(vdec_hal_vsync, "resume... done.\n");
}

static irqreturn_t _IRQHandler(int num, void *arg)
{
	unsigned int irqstatus = 0;
	unsigned int int_clear = 0;
	int ch;

	irqstatus = TOP_HAL_GetVsyncIntrStatus();

	if (!irqstatus)
		return IRQ_NONE;

	logm_trace(vdec_hal_vsync, "status: %08x\n", irqstatus);
	for (ch = 0; ch < VSYNC_NUM_OF_CH; ch++) {
		if (irqstatus & (1 << (VSYNC0 + ch))) {
			/* call handler */
			if (_fpHandler)
				_fpHandler(ch);
			int_clear |= 1 << (VSYNC0 + ch);
		}
	}
	TOP_HAL_ClearVsyncIntrMsk(int_clear);
	logm_trace(vdec_hal_vsync, "done\n");

	if (int_clear)
		return IRQ_HANDLED;
	else
		return IRQ_NONE;
}

int VSync_HAL_IRQ_Init(void (*fpHandler)(UINT8 ch))
{
	int ret;
	void *dev = (void *)(('v' << 0) | ('s' << 8) | ('y' << 16) | ('n' << 24));

	_fpHandler = fpHandler;

	ret = request_irq(VDEC_IRQ_NUM_SYNC, _IRQHandler,
#if defined(CONFIG_VDEC_ON_FPGA)
					  IRQF_SHARED | IRQF_TRIGGER_HIGH,
#else
					  IRQF_SHARED,
#endif
					  "vsync", dev);
	if (ret < 0) {
		logm_error(vdec_hal_vsync, "request_irq failed\n");
		return ret;
	}

	return 0;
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
UINT32 VSync_HAL_GetVersion(void)
{
	return stpSync_Reg->version;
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
void VSync_HAL_Reset(void)
{
	SYNC_CONF sync_conf;
	UINT32 i;

	for (i = 0; i < VSYNC_NUM_OF_CH; i++) {
		i32PhaseShift[i] = 0;
		bCurInterlaced[i] = TRUE;
		ui32DpbMap[i] = 0;
	}

	sync_conf = stpSync_Reg->sync_conf;

	sync_conf.reg_vsync0_srst = 1;
	sync_conf.reg_vsync1_srst = 1;
	sync_conf.reg_vsync2_srst = 1;
	sync_conf.reg_vsync3_srst = 1;
	sync_conf.reg_vsync4_srst = 1;
	sync_conf.reg_vsync5_srst = 1;
	sync_conf.reg_vsync0_en = 1;
	sync_conf.reg_vsync1_en = 1;
	sync_conf.reg_vsync2_en = 1;
	sync_conf.reg_vsync3_en = 1;
	sync_conf.reg_vsync4_en = 1;
	sync_conf.reg_vsync5_en = 1;

	stpSync_Reg->sync_conf = sync_conf;
}

void VSync_HAL_SelVsync(UINT32 vsync_ch, UINT32 out_port)
{
	UINT32 sync_sel;

	sync_sel = *(UINT32 *)&(stpSync_Reg->sync_sel);

	out_port = out_port & 0xF;
	out_port = out_port << (VSYNC_CH_SEL_BIT + (vsync_ch * 4));

	sync_sel = sync_sel | out_port;

	stpSync_Reg->sync_sel = *(SYNC_SEL *)&sync_sel;

	return;
}

void VSync_HAL_EnableVsync(UINT32 u32VsyncCh)
{
	UINT32 sync_conf;

	sync_conf = *(UINT32 *)&(stpSync_Reg->sync_conf);

	sync_conf |= 1 << (VSYNC_EN_BIT + u32VsyncCh);

	stpSync_Reg->sync_conf = *(SYNC_CONF *)&sync_conf;
}

void VSync_HAL_DisableVsync(UINT32 u32VsyncCh)
{
	UINT32 sync_conf;

	sync_conf = *(UINT32 *)&(stpSync_Reg->sync_conf);

	sync_conf = sync_conf & (~(1 << (VSYNC_EN_BIT + u32VsyncCh)));

	stpSync_Reg->sync_conf = *(SYNC_CONF *)&sync_conf;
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
UINT32 VSync_HAL_UTIL_GCD(UINT32 a, UINT32 b)
{
	if (a % b == 0) {
		return b;
	}

	return VSync_HAL_UTIL_GCD(b, a % b);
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
void VSync_HAL_SetVsyncShift(UINT8 ui8SyncCh, SINT32 i32Delta)
{
	if (ui8SyncCh >= VSYNC_NUM_OF_CH) {
		logm_error(vdec_hal_vsync, "[VSync%d][Err] Channel Number, %s",
				   ui8SyncCh, __FUNCTION__);
		return;
	}

	logm_noti(vdec_hal_vsync, "ch %d phase shift %d(27M)\n", ui8SyncCh,
			  i32Delta);
	i32PhaseShift[ui8SyncCh] = i32Delta;
}

BOOLEAN VSync_HAL_SetVsyncField(UINT8 ui8SyncCh, UINT32 ui32FrameRateRes,
								UINT32 ui32FrameRateDiv, BOOLEAN bInterlaced)
{
	UINT32 ui32FieldNum;
	UINT32 ui32FieldNum2;

	SYNC_UPDATE sync_update;
	UINT64 u64Temp;

	if (ui8SyncCh >= VSYNC_NUM_OF_CH) {
		logm_error(vdec_hal_vsync, "[VSync%d][Err] Channel Number, %s",
				   ui8SyncCh, __FUNCTION__);
		return FALSE;
	}

	if ((ui32FrameRateRes == 0) || (ui32FrameRateDiv == 0)) {
		logm_error(vdec_hal_vsync,
				   "[VSync%d][ERR] Frame Rate Residual(%d)/Divider(%d)",
				   ui8SyncCh, ui32FrameRateRes, ui32FrameRateDiv);
		return FALSE;
	}

	u64Temp = (UINT64)27000000 * (UINT64)ui32FrameRateDiv;
	do_div(u64Temp, ui32FrameRateRes);
	ui32FieldNum = (UINT32)u64Temp;
	ui32FieldNum += i32PhaseShift[ui8SyncCh];

	ui32FieldNum2 = ui32FieldNum;
	ui32FieldNum >>= 1;
	ui32FieldNum2 -= ui32FieldNum;

	// HEVC interaced check!!
	// if HEVC interaced stream, bInteraced value change to FALSE(progressive)
	if ((bInterlaced == TRUE) &&
		(ui32DpbMap[ui8SyncCh] == 3 || ui32DpbMap[ui8SyncCh] == 4)) {
		bInterlaced = FALSE;
		logm_noti(
				vdec_hal_vsync,
				"[VSync%d] In case of HEVC Interace,Vsync config register set like a Progresive\n",
				ui8SyncCh);
	}

	if (bInterlaced != bCurInterlaced[ui8SyncCh]) {
		if (bInterlaced)
			(*(UINT32 *)&stpSync_Reg->sync_sel) |=
					(1 << (VSYNC_FIELD_SEL_BIT + ui8SyncCh));
		else
			(*(UINT32 *)&stpSync_Reg->sync_sel) &=
					~(1 << (VSYNC_FIELD_SEL_BIT + ui8SyncCh));

		logm_noti(vdec_hal_vsync, "[VSync%d] ScanType %d->%d  %X\n", ui8SyncCh,
				  bCurInterlaced[ui8SyncCh], bInterlaced,
				  (*(UINT32 *)&stpSync_Reg->sync_sel));
		bCurInterlaced[ui8SyncCh] = bInterlaced;
	}

	logm_debug(
			vdec_hal_vsync,
			"[VSync%d][DBG] Vsync Rate Res(%d)/Div(%d) Intlc %d, FieldNum:%d Phase %d",
			ui8SyncCh, ui32FrameRateRes, ui32FrameRateDiv, bInterlaced,
			ui32FieldNum, i32PhaseShift[ui8SyncCh]);

	stpSync_Reg->vsync_field_num[ui8SyncCh].reg_field0_num = ui32FieldNum;
	stpSync_Reg->vsync_field_num[ui8SyncCh].reg_field1_num = ui32FieldNum2;

	sync_update = stpSync_Reg->sync_update;
	switch (ui8SyncCh) {
	case 0:
		sync_update.reg_vsync0_update = 1;
		break;
	case 1:
		sync_update.reg_vsync1_update = 1;
		break;
	case 2:
		sync_update.reg_vsync2_update = 1;
		break;
	case 3:
		sync_update.reg_vsync3_update = 1;
		break;
	case 4:
		sync_update.reg_vsync4_update = 1;
		break;
	case 5:
		sync_update.reg_vsync5_update = 1;
		break;
	default:
		logm_error(vdec_hal_vsync, "[VSYNC%d][ERR] Frame Rate", ui8SyncCh);
		break;
	}
	stpSync_Reg->sync_update = sync_update;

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
void VSync_HAL_RestartAllVsync(void)
{
	UINT8 ui8SyncCh;
	UINT32 ui32FieldNum[VSYNC_NUM_OF_CH][2];

	logm_debug(vdec_hal_vsync, "[SYNC][DBG] %s", __FUNCTION__);

	// back up the register values
	for (ui8SyncCh = 0; ui8SyncCh < VSYNC_NUM_OF_CH; ui8SyncCh++) {
		ui32FieldNum[ui8SyncCh][0] =
				stpSync_Reg->vsync_field_num[ui8SyncCh].reg_field0_num;
		ui32FieldNum[ui8SyncCh][1] =
				stpSync_Reg->vsync_field_num[ui8SyncCh].reg_field1_num;

		stpSync_Reg->vsync_field_num[ui8SyncCh].reg_field0_num = 0x0006DF92;
		stpSync_Reg->vsync_field_num[ui8SyncCh].reg_field1_num = 0x0006DF92;
	}

	VSync_HAL_Reset();

	// restore register values
	for (ui8SyncCh = 0; ui8SyncCh < VSYNC_NUM_OF_CH; ui8SyncCh++) {
		stpSync_Reg->vsync_field_num[ui8SyncCh].reg_field0_num =
				ui32FieldNum[ui8SyncCh][0];
		stpSync_Reg->vsync_field_num[ui8SyncCh].reg_field1_num =
				ui32FieldNum[ui8SyncCh][1];

		switch (ui8SyncCh) {
		case 0:
			stpSync_Reg->sync_update.reg_vsync0_update = 1;
			break;
		case 1:
			stpSync_Reg->sync_update.reg_vsync1_update = 1;
			break;
		case 2:
			stpSync_Reg->sync_update.reg_vsync2_update = 1;
			break;
		case 3:
			stpSync_Reg->sync_update.reg_vsync3_update = 1;
			break;
		case 4:
			stpSync_Reg->sync_update.reg_vsync4_update = 1;
			break;
		case 5:
			stpSync_Reg->sync_update.reg_vsync5_update = 1;
			break;
		default:
			break;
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
UINT32 VSync_HAL_IntField(UINT8 ui8SyncCh)
{
	UINT32 field;

	switch (ui8SyncCh) {
	case 0:
		field = stpSync_Reg->vsync0_int_field.reg_int_vsync_field;
		break;
	case 1:
		field = stpSync_Reg->vsync1_int_field.reg_int_vsync_field;
		break;
	case 2:
		field = stpSync_Reg->vsync2_int_field.reg_int_vsync_field;
		break;
	case 3:
		field = stpSync_Reg->vsync3_int_field.reg_int_vsync_field;
		break;
	case 4:
		field = stpSync_Reg->vsync4_int_field.reg_int_vsync_field;
		break;
	case 5:
		field = stpSync_Reg->vsync5_int_field.reg_int_vsync_field;
		break;
	default:
		logm_error(vdec_hal_vsync, "wrong ch num %d\n", ui8SyncCh);
		field = 0;
		break;
	}

	return field;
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
UINT32 VSync_HAL_ExtField(UINT8 ui8SyncCh)
{
	return VSync_HAL_IntField(ui8SyncCh);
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
void VSync_HAL_SetUpdateMode(UINT8 ui8TimerCh, UINT8 ui8Mode)
{
	switch (ui8TimerCh) {
	case 0:
		stpSync_Reg->timer_conf.reg_timer0_update_mode = ui8Mode;
		break;
	case 1:
		stpSync_Reg->timer_conf.reg_timer1_update_mode = ui8Mode;
		break;
	case 2:
		stpSync_Reg->timer_conf.reg_timer2_update_mode = ui8Mode;
		break;
	case 3:
		stpSync_Reg->timer_conf.reg_timer3_update_mode = ui8Mode;
		break;
	default:
		break;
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
void VSync_HAL_ResetTimer(UINT8 ui8TimerCh)
{
	switch (ui8TimerCh) {
	case 0:
		stpSync_Reg->timer_conf.reg_timer0_srst = 1;
		break;
	case 1:
		stpSync_Reg->timer_conf.reg_timer1_srst = 1;
		break;
	case 2:
		stpSync_Reg->timer_conf.reg_timer2_srst = 1;
		break;
	case 3:
		stpSync_Reg->timer_conf.reg_timer3_srst = 1;
		break;
	default:
		break;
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
void VSync_HAL_EnableTimer(UINT8 ui8TimerCh)
{
	switch (ui8TimerCh) {
	case 0:
		stpSync_Reg->timer_conf.reg_timer0_en = 1;
		break;
	case 1:
		stpSync_Reg->timer_conf.reg_timer1_en = 1;
		break;
	case 2:
		stpSync_Reg->timer_conf.reg_timer2_en = 1;
		break;
	case 3:
		stpSync_Reg->timer_conf.reg_timer3_en = 1;
		break;
	default:
		break;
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
void VSync_HAL_DisableTimer(UINT8 ui8TimerCh)
{
	switch (ui8TimerCh) {
	case 0:
		stpSync_Reg->timer_conf.reg_timer0_en = 0;
		break;
	case 1:
		stpSync_Reg->timer_conf.reg_timer1_en = 0;
		break;
	case 2:
		stpSync_Reg->timer_conf.reg_timer2_en = 0;
		break;
	case 3:
		stpSync_Reg->timer_conf.reg_timer3_en = 0;
		break;
	default:
		break;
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
void VSync_HAL_SetTimer(UINT8 ui8TimerCh, UINT32 ui32Value)
{
	switch (ui8TimerCh) {
	case 0:
		stpSync_Reg->timer0_num.reg_timer0_num = ui32Value;
		break;
	case 1:
		stpSync_Reg->timer1_num.reg_timer1_num = ui32Value;
		break;
	case 2:
		stpSync_Reg->timer2_num.reg_timer2_num = ui32Value;
		break;
	case 3:
		stpSync_Reg->timer3_num.reg_timer3_num = ui32Value;
		break;
	default:
		break;
	}
}

void VSync_HAL_SetDpbMapMode(UINT8 ui8SyncCh, UINT32 ui32DpbMapMode)
{
	if (ui8SyncCh >= VSYNC_NUM_OF_CH) {
		logm_error(vdec_hal_vsync, "[SYNC][DBG] Invalid ch %d\n", ui8SyncCh);
		return;
	}
	ui32DpbMap[ui8SyncCh] = ui32DpbMapMode;
}

UINT32 VSync_HAL_GetClkCounter(UINT8 ch)
{
	UINT32 ret = 0;

	stpSync_Reg->sync_clkcnt_read_en = (1 << ch);
	switch (ch) {
	case 0:
		ret = stpSync_Reg->vsync0_clkcnt;
		break;
	case 1:
		ret = stpSync_Reg->vsync1_clkcnt;
		break;
	case 2:
		ret = stpSync_Reg->vsync2_clkcnt;
		break;
	case 3:
		ret = stpSync_Reg->vsync3_clkcnt;
		break;
	case 4:
		ret = stpSync_Reg->vsync4_clkcnt;
		break;
	case 5:
		ret = stpSync_Reg->vsync5_clkcnt;
		break;
	default:
		break;
	}
	return ret;
}
/** @} */
