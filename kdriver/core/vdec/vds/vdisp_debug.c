/*
 * SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 * Copyright(c) 2016 by LG Electronics Inc.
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
 * author     gijun.park@lge.com
 * version    1.0
 * date       2016.08.19
 * note       Additional information.
 *
 * @addtogroup lg115x_vdec
 * @{
 */

/*----------------------------------------------------------------------------------------
 *   Control Constants
 *---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
 *   File Inclusions
 *---------------------------------------------------------------------------------------*/
#include "vdisp_priv.h"
#include "vdec_rate.h"
#include "hal/vdec_base.h"
#include <linux/seq_file.h>
#include <linux/kernel.h>
#include <asm/string.h>

/*----------------------------------------------------------------------------------------
 *   External Function Prototype Declarations
 *---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
 *   Function Define
 *---------------------------------------------------------------------------------------*/
void _vdisp_print_channel(struct seq_file *m, VDISP_CH_T *pstVdispCh)
{
#define VDS_DPRINT(frm, args...) seq_printf(m, frm, ##args)
	VDS_DPRINT("Vdisp #%d, [%p]\n", pstVdispCh->u8VdispCh, pstVdispCh);

	VDS_DPRINT(" State            : %u\n", (UINT32)pstVdispCh->State);
	VDS_DPRINT(" u8VdispCh        : %u\n", (UINT32)pstVdispCh->u8VdispCh);
	VDS_DPRINT(" eClkSrc          : %u\n", (UINT32)pstVdispCh->eClkSrc);
	VDS_DPRINT(" u32PrePts        : %u\n", (UINT32)pstVdispCh->u32PrePts);
	VDS_DPRINT(" u32PreOrgPts     : %u\n", (UINT32)pstVdispCh->u32PreOrgPts);
	VDS_DPRINT(" u32PreDispPeriod : %u\n",
			   (UINT32)pstVdispCh->u32PreDispPeriod);
	VDS_DPRINT(" stNextFrame      : %p\n", &pstVdispCh->stNextFrame);
	VDS_DPRINT(" stCurFrame       : %p\n", &pstVdispCh->stCurFrame);
	VDS_DPRINT("   -->\n");
	DISP_Q_print_entry(m, &pstVdispCh->stCurFrame);

	VDS_DPRINT(" bValidCurFrame   : %u\n", (UINT32)pstVdispCh->bValidCurFrame);
	VDS_DPRINT(" bValidNextFrame  : %u\n", (UINT32)pstVdispCh->bValidNextFrame);
	VDS_DPRINT(" stSyncFrame      : %p\n", &pstVdispCh->stSyncFrame);
	VDS_DPRINT(" u32PhaseErrorCnt : %u\n",
			   (UINT32)pstVdispCh->u32PhaseErrorCnt);
	VDS_DPRINT(" i32PhaseShift    : %d\n", (UINT32)pstVdispCh->i32PhaseShift);
	VDS_DPRINT(" film mode        : %d\n", (UINT32)pstVdispCh->is_film_mode);
	VDS_DPRINT(" pstPts           : %p\n", pstVdispCh->pstPts);

	VDS_DPRINT(" ui8DeIfCh     : %u\n", (UINT32)pstVdispCh->Config.ui8DeIfCh);
	VDS_DPRINT(" u8VSyncCh        : %u\n",
			   (UINT32)pstVdispCh->Config.u8VSyncCh);

	VDS_DPRINT(" bFreeze          : %u\n", (UINT32)pstVdispCh->Status.bFreeze);
	VDS_DPRINT(" fpStatus         : %p\n", pstVdispCh->Status.fpStatus);

	VDS_DPRINT(" Qlen             : %u\n",
			   DISP_Q_NumActive(pstVdispCh->u8VdispCh));

	VDS_DPRINT("\n");
}

void VDISP_PrintDebug(struct seq_file *m)
{
	VDISP_CH_T *pstVdispCh;
	UINT32 i;

	for (i = 0; i < VDISP_NUM_OF_CH; i++) {
		pstVdispCh = _VDISP_GetHandler(i);
		if (pstVdispCh != NULL && pstVdispCh->State != 0)
			_vdisp_print_channel(m, pstVdispCh);
	}
#undef VDS_DPRINT
}

void VDISP_PrintDebugCmd(struct seq_file *m)
{
#define VDS_DPRINT(frm, args...) seq_printf(m, frm, ##args)
	VDS_DPRINT("\n1: Set lipsync mode\n");
	VDS_DPRINT("	echo 1 [ch] [type]\n");
	VDS_DPRINT("\n  type\n");
	VDS_DPRINT("    0 : ENABLE\n");
	VDS_DPRINT("    1 : FREERUN_BASED_SYNC\n");
	VDS_DPRINT("    2 : FREERUN_IGNORE_SYNC\n");
	VDS_DPRINT("    3 : ADAPTIVE_FREERUN\n");

	VDS_DPRINT("\n2: Set display offset\n");
	VDS_DPRINT("	echo 2 [ch] [offset]\n");

	VDS_DPRINT("\n3: Set discard level for async freerun\n");
	VDS_DPRINT("	echo 3 [lv]\n");

	VDS_DPRINT("\n4: Set debug rate\n");
	VDS_DPRINT("	echo 4 [ch] [res] [div]\n");
	VDS_DPRINT("	for disable\n");
	VDS_DPRINT("	echo 4 [ch] 0 0\n");

	VDS_DPRINT("\n5: Set adptive queue len\n");
	VDS_DPRINT("	echo 5 [ch] [qlen]\n");

	VDS_DPRINT("\n6: Set play speed(normal speed=1000)\n");
	VDS_DPRINT("	echo 6 [ch] [speed]\n");

	VDS_DPRINT("\n7: Start vdisp\n");
	VDS_DPRINT("	echo 7 [ch] [stepmode, default:0]\n");

	VDS_DPRINT("\n8: Stop vdisp\n");
	VDS_DPRINT("	echo 8 [ch]\n");
}

void VDISP_DebugCmd(UINT32 u32nParam, CHAR *apParams[])
{
	UINT32 u32CmdType;
	UINT8 u8VdispCh;
	UINT32 au32Params[10];
	UINT32 i;

	for (i = 0; i < 10 && i < u32nParam; i++) {
		au32Params[i] = simple_strtoul(apParams[i], NULL, 0);
	}
	u32CmdType = au32Params[0];
	u8VdispCh = au32Params[1];

	switch (u32CmdType) {
	default: // FALL-THROUGH
	case 1: // set lipsync mode
		VDISP_SetMatchMode(u8VdispCh, au32Params[2]);
		break;
	case 2: // set display offset
		VDISP_SetDisplayOffset(u8VdispCh, au32Params[2]);
		break;
	case 3:
		PTS_SetDiscardLv(au32Params[1]);
		break;
	case 4:
		VRATE_UpdateDebugRate(u8VdispCh, au32Params[2], au32Params[3]);
		break;
	case 5:
		VDISP_SetMaxQlen(u8VdispCh, au32Params[2]);
		break;
	case 6:
		VDISP_SetSpeed(u8VdispCh, au32Params[2], FALSE);
		break;
	case 7: {
		BOOLEAN bstep = FALSE;

		if (u32nParam > 2)
			bstep = au32Params[2];
		if (bstep)
			VDISP_Step(u8VdispCh);
		else
			VDISP_Start(u8VdispCh);
	} break;
	case 8:
		VDISP_Stop(u8VdispCh);
		break;
	case 10:
		VDISP_RepeatFrame(au32Params[2], au32Params[3]);
		break;
	}
	return;
}
