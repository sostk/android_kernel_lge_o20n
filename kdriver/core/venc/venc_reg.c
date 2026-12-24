/*
SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
Copyright(c) 2013 by LG Electronics Inc.

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
version 2 as published by the Free Software Foundation.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU General Public License for more details.
*/

/*-----------------------------------------------------------------------------
	Control Constants
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	File Inclusions
-----------------------------------------------------------------------------*/
#include <linux/module.h>
#include <linux/slab.h>
#include <asm/io.h>
#include "os_util.h"
#include "venc_drv.h"
#include "venc_cfg.h"
#include "venc_reg.h"

#include "venc_ipc_reg.h"

/*-----------------------------------------------------------------------------
	Constant Definitions
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	Macro Definitions
-----------------------------------------------------------------------------*/
#define VENC_REG_RdFL(_id, _r) ((gShadRegVENC[id]->_r) = (gRealRegVENC[id]->_r))
#define VENC_REG_WrFL(_id, _r) ((gRealRegVENC[id]->_r) = (gShadRegVENC[id]->_r))

#define VENC_REG_Rd(_id, _r) *((UINT32 *)(&(gShadRegVENC[id]->_r)))
#define VENC_REG_Wr(_id, _r, _v) ((VENC_REG_Rd(_id, _r)) = ((UINT32)(_v)))

#define VENC_REG_Rd01(_id, _r, _f01, _v01)                                     \
	do {                                                                       \
		(_v01) = (gShadRegVENC[id]->_r._f01);                                  \
	} while (0)

#define VENC_REG_Wr01(_id, _r, _f01, _v01)                                     \
	do {                                                                       \
		(gShadRegVENC[id]->_r._f01) = (_v01);                                  \
	} while (0)

#if 0
#define VENC_REG_LOCK(id) spin_lock(&venc_reg_lock[id])
#define VENC_REG_UNLOCK(id) spin_unlock(&venc_reg_lock[id])
#else
#define VENC_REG_LOCK(id) spin_lock_irqsave(&venc_reg_lock[id], flags)
#define VENC_REG_UNLOCK(id) spin_unlock_irqrestore(&venc_reg_lock[id], flags)
#endif

/*-----------------------------------------------------------------------------
	Type Definitions
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	External Function Prototype Declarations
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	External Variables
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	global Functions
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	global Variables
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	Static Function Prototypes Declarations
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	Static Variables
-----------------------------------------------------------------------------*/
//static DEFINE_SPINLOCK(venc_reg_lock);
static spinlock_t venc_reg_lock[VENC_MAX_DEVICE];
static volatile VENC_IPC_REG_T *gShadRegVENC[VENC_MAX_DEVICE];
static volatile VENC_IPC_REG_T *gRealRegVENC[VENC_MAX_DEVICE];
static volatile void *gIPCExternal[VENC_MAX_DEVICE]; // for DE IPC Register.

/*========================================================================================
	Implementation Group
========================================================================================*/

int VENC_REG_Init(int id, LX_VENC_CFG_CORE_T cfg_core)
{
	u32 base = cfg_core.reg_base_internal;
	u32 size = cfg_core.reg_size_internal;

	if (id >= VENC_MAX_DEVICE) {
		return RET_ERROR;
	}

	gRealRegVENC[id] = (VENC_IPC_REG_T *)ioremap(base, size);
	gShadRegVENC[id] = (VENC_IPC_REG_T *)kzalloc(size, GFP_KERNEL);

	if (cfg_core.reg_base_external > 0) {
		gIPCExternal[id] = ioremap(cfg_core.reg_base_external, 0x100);

		VENC_INFO("CORE#%d gIPCExternal = 0x%p\n", id, gIPCExternal[id]);
	} else {
		gIPCExternal[id] = NULL;
	}

	spin_lock_init(&venc_reg_lock[id]);

	if (gRealRegVENC[id] == NULL || gShadRegVENC[id] == NULL) {
		VENC_ERROR("ioremap failed\n");

		VENC_REG_Cleanup(id);

		return RET_ERROR;
	}

	VENC_INFO("CORE#%d gRealRegVENC=0x%p, gShadRegVENC=0x%p\n", id,
			  gRealRegVENC[id], gShadRegVENC[id]);

	return RET_OK;
}

int VENC_REG_Cleanup(int id)
{
	if (id >= VENC_MAX_DEVICE) {
		return RET_ERROR;
	}

	if (gRealRegVENC[id] != NULL) {
		iounmap((void *)gRealRegVENC[id]);
		gRealRegVENC[id] = NULL;
	}

	if (gShadRegVENC[id] != NULL) {
		kfree((void *)gShadRegVENC[id]);
		gShadRegVENC[id] = NULL;
	}

	if (gIPCExternal[id] != NULL) {
		if (gIPCExternal[id] != NULL) {
			iounmap((void *)gIPCExternal[id]);
			gIPCExternal[id] = NULL;
		}
	}

	return RET_OK;
}

int VENC_REG_CopyExternalRegs(int id)
{
	if (id >= VENC_MAX_DEVICE) {
		return RET_ERROR;
	}

	if (gRealRegVENC[id] == NULL) {
		return RET_ERROR;
	}

	if (gIPCExternal[id] != NULL) {
		VENC_IPC_REG_T *IPCInternalBase =
				(VENC_IPC_REG_T *)((uintptr_t)gRealRegVENC[id] + 0xA0);
		void *IPCExternalBase = (void *)gIPCExternal[id];

		// Copy ipc register values.
		memcpy((void *)IPCInternalBase, (void *)IPCExternalBase, 0x40);
	}

	return RET_OK;
}

void *venc_get_pqe_ipc(void)
{
	return (void *)gIPCExternal[0];
}

#if 0
int VENC_REG_DebugPrintRegs (int id)
{
    if (id >= VENC_MAX_DEVICE)
    {
        return RET_ERROR;
    }

    if (gIPCExternal[id] != NULL)
    {
        int i = 0;
        void *regBase = gIPCExternal[id];

        printk ("External IPC:\n");

        for (i = 0; i < 6; i++)
        {
            UINT32 *ptr = (UINT32 *) & regBase[i * 4];
            ptrdiff_t offset = ((ptrdiff_t) ptr - (ptrdiff_t) regBase);

            printk ("0x%lX %08X %08X %08X %08X\n", offset, ptr[0], ptr[1], ptr[2], ptr[3]);
        }

        printk ("\n");
    }

    if (gRealRegVENC[id] != NULL)
    {
        int i = 0;
        void *regBase = gRealRegVENC[id];

        printk ("Internal IPC:\n");

        for (i = 0; i < 16; i++)
        {
            UINT32 *ptr = (UINT32 *) & regBase[i * 4];
            ptrdiff_t offset = ((ptrdiff_t) ptr - (ptrdiff_t) regBase);

            printk ("0x%lx %08X %08X %08X %08X\n", offset, ptr[0], ptr[1], ptr[2], ptr[3]);
        }

        printk ("\n");
    }

    return RET_OK;
}
#endif

void VENC_REG_SetTime(int id, UINT32 clock)
{
	unsigned long flags;

	if (id >= VENC_MAX_DEVICE) {
		return;
	}

	if (gRealRegVENC[id] == NULL) {
		return;
	}

	VENC_REG_LOCK(id);

	VENC_REG_RdFL(id, timer);
	VENC_REG_Wr(id, timer, clock);
	VENC_REG_WrFL(id, timer);

	VENC_REG_UNLOCK(id);
}

UINT32 VENC_REG_GetTime(int id)
{
	UINT32 clock;

	if (id >= VENC_MAX_DEVICE) {
		return 0;
	}

	if (gRealRegVENC[id] == NULL) {
		return 0;
	}

	VENC_REG_RdFL(id, timer);
	clock = VENC_REG_Rd(id, timer);

	return clock;
}

UINT32 VENC_REG_GetSTC(int id, LX_VENC_TIMESTAMP_TYPE_T eTimestamp)
{
	UINT32 timestamp = 0;

	if (id >= VENC_MAX_DEVICE) {
		return 0;
	}

	if (gRealRegVENC[id] == NULL) {
		return 0;
	}

	switch (eTimestamp) {
	case LX_VENC_TIMESTAMP_PTS:
		VENC_REG_RdFL(id, pts_info);
		timestamp = VENC_REG_Rd(id, pts_info);
		break;

	case LX_VENC_TIMESTAMP_GSTC:
		VENC_REG_RdFL(id, vdec_gstcc0);
		timestamp = VENC_REG_Rd(id, vdec_gstcc0);
	default:
		break;
	}

	return timestamp;
}

UINT32 VENC_REG_PrintIPCStatus(int id)
{
	u32 pts;
	u32 yBase, cBase;
	int inHeight, inWidth;
	int yStride, cStride;
	int frm_rate;
	LX_VENC_FRAME_TYPE_T frameType;
	BOOLEAN topFieldFirst = FALSE;
	int decHeight, decWidth;
	UINT32 mask = 0;

	if (id >= VENC_MAX_DEVICE) {
		return RET_ERROR;
	}

	if (gRealRegVENC[id] == NULL) {
		return RET_ERROR;
	}

	// print only when debug mask is set.
	LOGM_ObjMaskGet(g_venc_debug_fd, &mask);
	if ((mask & (0x1 << VENC_MSG_DEBUG)) == 0)
		return RET_OK;

	// PTS
	VENC_REG_RdFL(id, pts_info);
	VENC_REG_Rd01(id, pts_info, pts, pts);

	// Frame base Address (Y)
	VENC_REG_RdFL(id, y_addr);
	VENC_REG_Rd01(id, y_addr, addr, yBase);

	// Frame base Address (CbCr)
	VENC_REG_RdFL(id, c_addr);
	VENC_REG_Rd01(id, c_addr, addr, cBase);

	// Size
	VENC_REG_RdFL(id, de_dsize);
	VENC_REG_Rd01(id, de_dsize, vsize, inHeight);
	VENC_REG_Rd01(id, de_dsize, hsize, inWidth);

	// SAR Infomation
	VENC_REG_RdFL(id, decsize);
	VENC_REG_Rd01(id, decsize, dec_vsize, decHeight);
	VENC_REG_Rd01(id, decsize, dec_hsize, decWidth);

	// Frame Type (Field/Frame)
	VENC_REG_RdFL(id, pic_info);
	VENC_REG_Rd01(id, pic_info, frm_struct, frameType);

	// Top Field First (True/False)
	VENC_REG_RdFL(id, pic_info);
	VENC_REG_Rd01(id, pic_info, topfield_first, topFieldFirst);

	// Stride (Y/C)
	VENC_REG_RdFL(id, y_stride);
	VENC_REG_Rd01(id, y_stride, stride, yStride);
	VENC_REG_RdFL(id, c_stride);
	VENC_REG_Rd01(id, c_stride, stride, cStride);

	// Sequence Info
	VENC_REG_RdFL(id, seqinfo);
	VENC_REG_Rd01(id, seqinfo, frm_rate, frm_rate);

	VENC_DEBUG("[%d] %d %d %d %d %X %X pts:%d", id, frameType, frm_rate,
			   inWidth, inHeight, yBase, cBase, pts);

	return RET_OK;
}

UINT32 VENC_REG_ReadIPCStatus(int id, LX_VENC_REG_IPC_STATUS_T *pstIPCStatus)
{
	u32 pts;
	u32 yBase, cBase;
	int inHeight, inWidth;
	int yStride, cStride;
	int frm_rate;
	LX_VENC_FRAME_TYPE_T frameType;
	BOOLEAN topFieldFirst = FALSE;
	int decHeight, decWidth;
	u8 de_dec_id;

	if (id >= VENC_MAX_DEVICE) {
		return RET_ERROR;
	}

	if (pstIPCStatus == NULL) {
		return RET_ERROR;
	}

	if (gRealRegVENC[id] == NULL) {
		return RET_ERROR;
	}

	// PTS
	VENC_REG_RdFL(id, pts_info);
	VENC_REG_Rd01(id, pts_info, pts, pts);

	// Frame base Address (Y)
	VENC_REG_RdFL(id, y_addr);
	VENC_REG_Rd01(id, y_addr, addr, yBase);

	// Frame base Address (CbCr)
	VENC_REG_RdFL(id, c_addr);
	VENC_REG_Rd01(id, c_addr, addr, cBase);

	// Size
	VENC_REG_RdFL(id, de_dsize);
	VENC_REG_Rd01(id, de_dsize, vsize, inHeight);
	VENC_REG_Rd01(id, de_dsize, hsize, inWidth);

	// SAR Infomation
	VENC_REG_RdFL(id, decsize);
	VENC_REG_Rd01(id, decsize, dec_vsize, decHeight);
	VENC_REG_Rd01(id, decsize, dec_hsize, decWidth);

	// Frame Type (Field/Frame)
	VENC_REG_RdFL(id, pic_info);
	VENC_REG_Rd01(id, pic_info, frm_struct, frameType);

	// Top Field First (True/False)
	VENC_REG_RdFL(id, pic_info);
	VENC_REG_Rd01(id, pic_info, topfield_first, topFieldFirst);

	// Stride (Y/C)
	VENC_REG_RdFL(id, y_stride);
	VENC_REG_Rd01(id, y_stride, stride, yStride);
	VENC_REG_RdFL(id, c_stride);
	VENC_REG_Rd01(id, c_stride, stride, cStride);

	// Sequence Info
	VENC_REG_RdFL(id, seqinfo);
	VENC_REG_Rd01(id, seqinfo, frm_rate, frm_rate);

	// pqe id
	VENC_REG_RdFL(id, de_status);
	VENC_REG_Rd01(id, de_status, de_dec_id, de_dec_id);

	pstIPCStatus->pts = pts;

	pstIPCStatus->yBase = yBase;
	pstIPCStatus->cBase = cBase;

	pstIPCStatus->inWidth = inWidth;
	pstIPCStatus->inHeight = inHeight;
	pstIPCStatus->yStride = yStride;
	pstIPCStatus->cStride = cStride;
	pstIPCStatus->frameType = frameType;
	pstIPCStatus->frameRateCode = frm_rate;
	pstIPCStatus->topFieldFirst = topFieldFirst;

	pstIPCStatus->decWidth = decWidth;
	pstIPCStatus->decHeight = decHeight;
	pstIPCStatus->de_dec_id = de_dec_id;

	return RET_OK;
}

void VENC_REG_InterruptEnable(int id, BOOLEAN enable)
{
	unsigned long flags;
	unsigned char bEnable = (enable) ? 1 : 0;

	if (id >= VENC_MAX_DEVICE) {
		return;
	}

	if (gRealRegVENC[id] == NULL) {
		return;
	}

	VENC_REG_LOCK(id);

	VENC_REG_RdFL(id, vdecintr_i_en);
	VENC_REG_RdFL(id, vdecintr_e_en);

	// M16+ 에서는 CPU로 direct로 interrupt 핀이 연결되지 못하고 VDEC MCU 를 거쳐서 연결된다.
	VENC_REG_Wr01(id, vdecintr_i_en, de_intr_i_en, bEnable);
	VENC_REG_Wr01(id, vdecintr_i_en, h1_intr_i_en, bEnable);

	VENC_REG_Wr01(id, vdecintr_e_en, h1_intr_e_en, bEnable);

	VENC_REG_WrFL(id, vdecintr_i_en);
	VENC_REG_WrFL(id, vdecintr_e_en);

	VENC_REG_UNLOCK(id);
}

UINT32 VENC_REG_InterruptRead(int id)
{
	UINT32 status;

	if (id >= VENC_MAX_DEVICE) {
		return RET_ERROR;
	}

	if (gRealRegVENC[id] == NULL) {
		return 0;
	}

	VENC_REG_RdFL(id, vdecintr_e_st);
	status = VENC_REG_Rd(id, vdecintr_e_st);

	return status;
}

void VENC_REG_InterruptClear(int id)
{
	unsigned long flags;

	if (id >= VENC_MAX_DEVICE) {
		return;
	}

	if (gRealRegVENC[id] == NULL) {
		return;
	}

	VENC_REG_LOCK(id);

	// internal interrupt clear
	VENC_REG_Wr01(id, vdecintr_i_cl, vdec_intr_i_cl, 1);
	VENC_REG_Wr01(id, vdecintr_i_cl, de_intr_i_cl, 1);
	VENC_REG_WrFL(id, vdecintr_i_cl);

	// external interrupt clear
	VENC_REG_Wr01(id, vdecintr_e_cl, vdec_intr_e_cl, 1);
	VENC_REG_Wr01(id, vdecintr_e_cl, de_intr_e_cl, 1);
	VENC_REG_WrFL(id, vdecintr_e_cl);

	VENC_REG_UNLOCK(id);
}

void VENC_REG_InterruptEnableVsync(int id, BOOLEAN enable)
{
	unsigned long flags;
	unsigned char bEnable = (enable) ? 1 : 0;

	if (id >= VENC_MAX_DEVICE) {
		return;
	}

	if (gRealRegVENC[id] == NULL) {
		return;
	}

	VENC_REG_LOCK(id);

	// internal interrupt
	VENC_REG_RdFL(id, vdecintr_i_en);

	VENC_REG_Wr01(id, vdecintr_i_en, vdec_intr_i_en, bEnable);
	VENC_REG_Wr01(id, vdecintr_i_en, de_intr_i_en, bEnable);

	VENC_REG_WrFL(id, vdecintr_i_en);

	// external interrupt
	VENC_REG_RdFL(id, vdecintr_e_en);

	VENC_REG_Wr01(id, vdecintr_e_en, vdec_intr_e_en, bEnable);
	VENC_REG_Wr01(id, vdecintr_e_en, de_intr_e_en, bEnable);

	VENC_REG_WrFL(id, vdecintr_e_en);

	VENC_REG_UNLOCK(id);
}

/*-----------------------------------------------------------------------------
	Static Function Definition
-----------------------------------------------------------------------------*/
