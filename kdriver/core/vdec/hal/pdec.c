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

/*----------------------------------------------------------------------------------------
 *   Control Constants
 *---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
 *   File Inclusions
 *---------------------------------------------------------------------------------------*/
#include <linux/kernel.h>
#include <linux/slab.h>
#include <asm/cacheflush.h>
#include <linux/version.h>
#include <linux/dma-mapping.h>
#include <linux/io.h>
#if defined(__XTENSA__)
#include <linux/pci.h>
#include <linux/dma-mapping.h>
#endif

#include "hal/vdec_base.h"
#include "hal/top_rc.h"
#include "hal/pdec.h"
#include "hal/pdec_reg.h"
#include "log.h"

logm_define(pdec, log_level_warning);

/*----------------------------------------------------------------------------------------
 *   Constant Definitions
 *---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
 *   Macro Definitions
 *---------------------------------------------------------------------------------------*/
#ifdef __XTENSA__
#define cache_sync(p, s, d) consistent_sync(p, s, d)
#else
#define cache_sync(p, s, d)                                                    \
	do {                                                                       \
	} while (0)
#endif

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
 *   Static Function Prototypes Declarations
 *---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
 *   Static Variables
 *---------------------------------------------------------------------------------------*/
static struct {
	void *cpb_virt_base;
	void *auib_virt_base;
	uint32_t auib_wr_offset_prev;
	PDEC_CODEC_T codec;

	volatile PDEC_REG_T *reg;
} pdec_hal[NUM_OF_PDEC_HW];

static uint32_t pdec_auib_get_status(uint8_t pdec)
{
	STATUS_AUB status_aub;
	uint32_t reg_aub_cnt = 0x0;

	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return 0x0;
	}

	status_aub = pdec_hal[pdec].reg->status_aub;
	if (status_aub.reg_aub_status == 0x00)
		reg_aub_cnt = 0x0;
	else if (status_aub.reg_aub_status == 0x0F)
		reg_aub_cnt = 0xFFFFFFFF;
	else if (status_aub.reg_aub_status == 0x01)
		reg_aub_cnt = status_aub.reg_aub_cnt;
	else
		logm_warning(pdec,
					 "[PDEC%d][Err] reg_aub_status(0x%X) Field of STATUS_AUB",
					 pdec, status_aub.reg_aub_status);

	return reg_aub_cnt;
}

static void _aui_parse(void *aui_virt_ptr, pdec_aui_t *pdec_aui)
{
	volatile void *pdec_aui_addr;
	volatile uint32_t au_info0;

	pdec_aui_addr = aui_virt_ptr;
	if (pdec_aui_addr != PTR_ALIGN(pdec_aui_addr, 16)) {
		logm_error(pdec, "[PDEC][Err] PDEC AUI Address: 0x%p", pdec_aui_addr);
		return;
	}

	au_info0 = *((uint32_t *)aui_virt_ptr);
	pdec_aui->start_addr = au_info0 & 0xfffffe00;
	pdec_aui->intra_pic_detect = (bool)((au_info0 & 0x00000100) >> 8);
	pdec_aui->stc_discontinuity = (bool)((au_info0 & 0x00000080) >> 7);
	pdec_aui->gop_header = (bool)((au_info0 & 0x00000020) >> 5);
	pdec_aui->type = au_info0 & 0x0000000f;
	pdec_aui->dts = *((uint32_t *)aui_virt_ptr + 1);
	pdec_aui->pts = *((uint32_t *)aui_virt_ptr + 2);
	pdec_aui->dts_pts_flag =
			(*((uint32_t *)aui_virt_ptr + 3) & 0xc0000000) >> 30;
}

void pdec_init(void)
{
	uint8_t i;
	REG_PDEC_CONF reg_pdec_conf;

	for (i = 0; i < NUM_OF_PDEC_HW; i++) {
		pdec_hal[i].reg = (volatile PDEC_REG_T *)ioremap(PDEC_BASE(i), 0x100);
		pdec_hal[i].reg->reg_aux_mode = 0xc0000010;
		pdec_hal[i].reg->reg_pdec_st_hevc_det_mode.reg_hevc_au_det_en = 0;

		reg_pdec_conf = pdec_hal[i].reg->reg_pdec_conf;
		reg_pdec_conf.reg_scd_en = 0;
		reg_pdec_conf.reg_pdec_en = 0;
		reg_pdec_conf.reg_aub_intr_chk_en = 0;
		reg_pdec_conf.reg_video_standard = 0;
		reg_pdec_conf.reg_pdec_endian = 0;
		reg_pdec_conf.reg_srst = 0;
		pdec_hal[i].reg->reg_pdec_conf = reg_pdec_conf;

		pdec_cpb_init(i, 0x0, 0x0);
	}
}

void pdec_reset(uint8_t pdec)
{
	volatile REG_PDEC_CONF reg_pdec_conf;
	int c = 0;

	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return;
	}

	/* init pdec */
	pdec_hal[pdec].reg->reg_aux_mode |= 0xc0000010;
	pdec_hal[pdec].reg->reg_pdec_st_hevc_det_mode.reg_hevc_au_det_en = 0;

	reg_pdec_conf = pdec_hal[pdec].reg->reg_pdec_conf;
	reg_pdec_conf.reg_aub_intr_chk_en = 0;
	reg_pdec_conf.reg_pdec_endian = 0; /* default=1 */

	/* pdec sw reset */
	reg_pdec_conf.reg_srst = 0x7;
	pdec_hal[pdec].reg->reg_pdec_conf = reg_pdec_conf;

	/* pdec au detection interrupt clear */
	TOP_HAL_ClearIntr(PDEC0_AU_DETECT + pdec);

	reg_pdec_conf = pdec_hal[pdec].reg->reg_pdec_conf;
	while (reg_pdec_conf.reg_srst) {
		/* wait sw reset ack */
		reg_pdec_conf = pdec_hal[pdec].reg->reg_pdec_conf;
		c++;
		if (c >= 100) {
			logm_warning(pdec, "[PDEC%d] wait failed reg_srst:%x\n", pdec,
						 reg_pdec_conf.reg_srst);

			reg_pdec_conf.reg_srst = 0x0;
			pdec_hal[pdec].reg->reg_pdec_conf = reg_pdec_conf;

			reg_pdec_conf = pdec_hal[pdec].reg->reg_pdec_conf;
			logm_warning(pdec, "[PDEC%d] after set reg_srst:%x\n", pdec,
						 reg_pdec_conf.reg_srst);
			break;
		}
	}

	logm_noti(
			pdec, "[PDEC%d] aub b:%x w:%x r:%x cpb b:%x w:%x r:%x\n", pdec,
			pdec_hal[pdec].reg->reg_aub_base, pdec_hal[pdec].reg->reg_aub_wptr,
			pdec_hal[pdec].reg->reg_aub_rptr, pdec_hal[pdec].reg->reg_cpb_base,
			pdec_hal[pdec].reg->reg_cpb_wptr, pdec_hal[pdec].reg->reg_cpb_rptr);
}

void pdec_flush(uint8_t pdec)
{
	uint32_t aub_wptr;

	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return;
	}

	aub_wptr = pdec_hal[pdec].reg->reg_aub_wptr;

	pdec_hal[pdec].auib_wr_offset_prev =
			aub_wptr - pdec_hal[pdec].reg->reg_aub_base;
	pdec_hal[pdec].reg->reg_aub_rptr = aub_wptr;
	pdec_hal[pdec].reg->reg_cpb_rptr = pdec_hal[pdec].reg->reg_cpb_wptr;
}

void pdec_enable(uint8_t pdec)
{
	volatile REG_PDEC_CONF reg_pdec_conf;

	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return;
	}

	reg_pdec_conf = pdec_hal[pdec].reg->reg_pdec_conf;

	reg_pdec_conf.reg_scd_en = 1;
	reg_pdec_conf.reg_pdec_en = 1;

	pdec_hal[pdec].reg->reg_pdec_conf = reg_pdec_conf;

	logm_noti(
			pdec, "[PDEC%d] aub b:%x w:%x r:%x cpb b:%x w:%x r:%x\n", pdec,
			pdec_hal[pdec].reg->reg_aub_base, pdec_hal[pdec].reg->reg_aub_wptr,
			pdec_hal[pdec].reg->reg_aub_rptr, pdec_hal[pdec].reg->reg_cpb_base,
			pdec_hal[pdec].reg->reg_cpb_wptr, pdec_hal[pdec].reg->reg_cpb_rptr);
}

void pdec_disable(uint8_t pdec)
{
	volatile REG_PDEC_CONF reg_pdec_conf;
	PDEC_CODEC_T codec;

	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return;
	}

	reg_pdec_conf = pdec_hal[pdec].reg->reg_pdec_conf;
	codec = pdec_hal[pdec].codec;

	reg_pdec_conf.reg_scd_en = 0;
	reg_pdec_conf.reg_pdec_en = 0;

	pdec_hal[pdec].reg->reg_pdec_conf = reg_pdec_conf;

	/* disable workaround startcode searching */
	if (codec == PDEC_CODEC_H264) {
		pdec_hal[pdec].reg->reg_aux_mode &= ~(0x03800000);
	} else if (codec == PDEC_CODEC_HEVC) {
		pdec_hal[pdec].reg->reg_pdec_st_hevc_det_mode.reg_hevc_au_det_en &=
				~(0x1FF);
	} else if (codec == PDEC_CODEC_AVS2) {
		pdec_hal[pdec].reg->reg_pdec_st_hevc_det_mode.reg_hevc_au_det_en &=
				~0x1;
	}
}

void pdec_set_codec(uint8_t pdec, PDEC_CODEC_T codec)
{
	volatile REG_PDEC_CONF reg_pdec_conf;

	if (pdec >= NUM_OF_PDEC_HW || codec == PDEC_CODEC_INVALID) {
		logm_warning(pdec, "pdec num:%d codec:%d not supported\n", pdec, codec);
		return;
	}

	reg_pdec_conf = pdec_hal[pdec].reg->reg_pdec_conf;

	if (codec == PDEC_CODEC_AVS2)
		reg_pdec_conf.reg_video_standard = PDEC_CODEC_AVS;
	else
		reg_pdec_conf.reg_video_standard = codec;

	pdec_hal[pdec].reg->reg_pdec_conf = reg_pdec_conf;
	pdec_hal[pdec].codec = codec;

	/* E4 register is used for other purpose (slice parsing) in m16b0/h15c0
     * enable this register only in hevc usage */
	if (codec == PDEC_CODEC_HEVC) {
		pdec_hal[pdec].reg->reg_pdec_st_hevc_det_mode.reg_hevc_au_det_en |=
				0x1FF;
	}
	/* workaround for g1 h264*/
	else if (codec == PDEC_CODEC_H264) {
		pdec_hal[pdec].reg->reg_aux_mode |= 0x03800000;
		pdec_hal[pdec].reg->reg_udef_scd1.reg_udef_scd1 = 0x00000106; /* SEI */
		pdec_hal[pdec].reg->reg_udef_scd2.reg_udef_scd2 = 0x00000128; /* PPS */
		pdec_hal[pdec].reg->reg_udef_scd3.reg_udef_scd3 = 0x00000168; /* PPS */
		pdec_hal[pdec].reg->reg_udef_scd_num.reg_udef_scd1 = 4;
		pdec_hal[pdec].reg->reg_udef_scd_num.reg_udef_scd2 = 4;
		pdec_hal[pdec].reg->reg_udef_scd_num.reg_udef_scd3 = 4;
	} else if (codec == PDEC_CODEC_AVS2) {
		/* enable this register to find slice header start code (00～AF)
         * au is detected with AU_USERDEFINED_0(8) au type */
		pdec_hal[pdec].reg->reg_pdec_st_hevc_det_mode.reg_hevc_au_det_en |= 0x1;
	}
}

void pdec_enable_store_on_vps_sps(uint8_t pdec)
{
	volatile uint32_t reg_trick_mode;

	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return;
	}

	reg_trick_mode = pdec_hal[pdec].reg->reg_trick_mode;

	reg_trick_mode &= ~(1 << 15);

	pdec_hal[pdec].reg->reg_trick_mode = reg_trick_mode;
}

void pdec_disable_store_on_vps_sps(uint8_t pdec)
{
	volatile uint32_t reg_trick_mode;

	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return;
	}

	reg_trick_mode = pdec_hal[pdec].reg->reg_trick_mode;

	reg_trick_mode |= (1 << 15);

	pdec_hal[pdec].reg->reg_trick_mode = reg_trick_mode;
}

void *pdec_get_latest_decoded_aui(uint8_t pdec, pdec_aui_t *pdec_aui)
{
	uint32_t auib_wr_offset, auib_wr_offset_prev, auib_wr_offset_curr;
	uint32_t auib_rd_offset;
	void *auib_virt_addr;
	unsigned int auib_size;
	unsigned int used_buf_size;

	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return 0x0;
	}

	if (!pdec_hal[pdec].auib_virt_base) {
		logm_warning(pdec, "[PDEC%d][Err] Not Initialised\n", pdec);
		return 0x0;
	}

	auib_size = pdec_hal[pdec].reg->reg_aub_size
				<< 4; // multiple 16 = PDEC_AUI_SIZE
	auib_wr_offset =
			pdec_hal[pdec].reg->reg_aub_wptr - pdec_hal[pdec].reg->reg_aub_base;
	auib_rd_offset =
			pdec_hal[pdec].reg->reg_aub_rptr - pdec_hal[pdec].reg->reg_aub_base;

	if (auib_wr_offset == auib_rd_offset) {
		logm_debug(pdec, "[PDEC%d] AUIB Overflow or Underrun - Offset: 0x%X\n",
				   pdec, auib_wr_offset);
		return 0x0;
	}

	auib_wr_offset = PDEC_AUIB_PREV_START_OFFSET(auib_wr_offset, auib_size);
	// writing
	if (auib_wr_offset == auib_rd_offset) {
		logm_debug(pdec, "[PDEC%d] Writing AUIB - Offset: 0x%X\n", pdec,
				   auib_wr_offset);
		return 0x0;
	}

	auib_wr_offset_prev = pdec_hal[pdec].auib_wr_offset_prev;

	if (auib_wr_offset >= auib_wr_offset_prev)
		used_buf_size = auib_wr_offset - auib_wr_offset_prev;
	else
		used_buf_size = auib_wr_offset + auib_size - auib_wr_offset_prev;

	if (used_buf_size == 0) {
		logm_debug(pdec, "[PDEC%d] No New Data - Offset: 0x%X\n", pdec,
				   auib_wr_offset);
		return 0x0;
	}

	auib_virt_addr = (uint32_t *)pdec_hal[pdec].auib_virt_base +
					 (auib_wr_offset_prev >> 2); // divide 4

	/* cache invalidate for auib memory */
	cache_sync(auib_virt_addr, PDEC_AUI_SIZE, PCI_DMA_FROMDEVICE);

	_aui_parse(auib_virt_addr, pdec_aui);

	auib_wr_offset_curr =
			PDEC_AUIB_NEXT_START_OFFSET(auib_wr_offset_prev, auib_size);
	pdec_hal[pdec].auib_wr_offset_prev = auib_wr_offset_curr;

	return auib_virt_addr;
}

uint32_t pdec_get_stc(uint8_t pdec)
{
	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return 0x0;
	}

	return pdec_hal[pdec].reg->reg_pdec_stcc.reg_curr_stcc;
}

void pdec_cpb_init(uint8_t pdec, uint32_t cpb_base, unsigned int cpb_size)
{
	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return;
	}

	pdec_hal[pdec].reg->reg_cpb_base = cpb_base;
	pdec_hal[pdec].reg->reg_cpb_size = cpb_size;
	/* to avoid cpb almost full at the beginning */
	pdec_hal[pdec].reg->reg_cpb_rptr = cpb_base;

	logm_noti(pdec, "[PDEC%d] cpb b:%x s:%x w:%x r:%x \n", pdec,
			  pdec_hal[pdec].reg->reg_cpb_base,
			  pdec_hal[pdec].reg->reg_cpb_size,
			  pdec_hal[pdec].reg->reg_cpb_wptr,
			  pdec_hal[pdec].reg->reg_cpb_rptr);
}

void pdec_cpb_set_virt_base(uint8_t pdec, void *virt_base)
{
	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return;
	}

	pdec_hal[pdec].cpb_virt_base = virt_base;
}

uint32_t pdec_cpb_get_wptr(uint8_t pdec)
{
	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return 0x0;
	}

	return pdec_hal[pdec].reg->reg_cpb_wptr;
}

uint32_t pdec_cpb_get_rptr(uint8_t pdec)
{
	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return 0x0;
	}

	return pdec_hal[pdec].reg->reg_cpb_rptr;
}

void pdec_cpb_set_rptr(uint8_t pdec, uint32_t rptr)
{
	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return;
	}

	pdec_hal[pdec].reg->reg_cpb_rptr = rptr;
}

void pdec_cpb_set_buf_alevel(uint8_t pdec, unsigned int afull,
							 unsigned int aempty)
{
	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return;
	}

	pdec_hal[pdec].reg->reg_cpb_afull_level =
			pdec_hal[pdec].reg->reg_cpb_size * afull / 100;
	pdec_hal[pdec].reg->reg_cpb_aempty_level =
			pdec_hal[pdec].reg->reg_cpb_size * aempty / 100;
}

uint32_t pdec_cpb_get_buf_level(uint8_t pdec)
{
	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return 0x0;
	}

	return pdec_hal[pdec].reg->status_cpb_buf_level;
}

uint32_t pdec_cpb_get_buf_status(uint8_t pdec)
{
	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return 0x0;
	}

	return *(volatile uint32_t *)&pdec_hal[pdec].reg->status_buf;
}

void pdec_cpb_almost_full(uint8_t pdec)
{
	switch (pdec) {
	case 0:
		TOP_HAL_ClearBufIntr(PDEC0_CPB_ALMOST_FULL);
		break;
	case 1:
		TOP_HAL_ClearBufIntr(PDEC1_CPB_ALMOST_FULL);
		break;
	default:
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		break;
	}

	logm_noti(pdec, "[PDEC%d] CPB Almost Full - Buf Status: 0x%X\n", pdec,
			  pdec_cpb_get_buf_status(pdec));
}

void pdec_cpb_almost_empty(uint8_t pdec)
{
	switch (pdec) {
	case 0:
		TOP_HAL_ClearBufIntr(PDEC0_CPB_ALMOST_EMPTY);
		break;
	case 1:
		TOP_HAL_ClearBufIntr(PDEC1_CPB_ALMOST_EMPTY);
		break;
	default:
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		break;
	}

	logm_noti(pdec, "[PDEC%d] CPB Almost Empty - Buf Status: 0x%X\n", pdec,
			  pdec_cpb_get_buf_status(pdec));
}

void pdec_auib_set_buf_alevel(uint8_t pdec, uint32_t afull, uint32_t aempty)
{
	REG_AUB_LEVEL reg_aub_level;

	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return;
	}

	reg_aub_level = pdec_hal[pdec].reg->reg_aub_level;

	reg_aub_level.reg_aub_afull_level =
			pdec_hal[pdec].reg->reg_aub_size * afull / 100;
	reg_aub_level.reg_aub_aempty_level =
			pdec_hal[pdec].reg->reg_aub_size * aempty / 100;

	pdec_hal[pdec].reg->reg_aub_level = reg_aub_level;
}

void pdec_auib_init(uint8_t pdec, uint32_t auib_base, unsigned int auib_size)
{
	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return;
	}

	pdec_hal[pdec].reg->reg_aub_base = auib_base;
	pdec_hal[pdec].reg->reg_aub_size = auib_size >> 4; // divide 16
	pdec_hal[pdec].auib_wr_offset_prev = 0;

	logm_noti(pdec, "aub b:%x s:%x w:%x r:%x param b:%x s:%x \n",
			  pdec_hal[pdec].reg->reg_aub_base,
			  pdec_hal[pdec].reg->reg_aub_size,
			  pdec_hal[pdec].reg->reg_aub_wptr,
			  pdec_hal[pdec].reg->reg_aub_rptr, auib_base, auib_size);
}

void pdec_auib_set_virt_base(uint8_t pdec, void *auib_virt_base)
{
	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return;
	}

	pdec_hal[pdec].auib_virt_base = auib_virt_base;
}

uint32_t pdec_auib_get_wptr(uint8_t pdec)
{
	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return 0x0;
	}

	return pdec_hal[pdec].reg->reg_aub_wptr;
}

void pdec_auib_set_rptr(uint8_t pdec, uint32_t rptr)
{
	if (pdec >= NUM_OF_PDEC_HW) {
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		return;
	}

	pdec_hal[pdec].reg->reg_aub_rptr = rptr;
}

void pdec_auib_almost_full(uint8_t pdec)
{
	switch (pdec) {
	case 0:
		TOP_HAL_ClearBufIntr(PDEC0_AUB_ALMOST_FULL);
		break;
	case 1:
		TOP_HAL_ClearBufIntr(PDEC1_AUB_ALMOST_FULL);
		break;
	default:
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		break;
	}

	logm_noti(pdec, "[PDEC%d] AUIB Almost Full - Buf Status: %X\n", pdec,
			  pdec_auib_get_status(pdec));
}

void pdec_auib_almost_empty(uint8_t pdec)
{
	switch (pdec) {
	case 0:
		TOP_HAL_ClearBufIntr(PDEC0_AUB_ALMOST_EMPTY);
		break;
	case 1:
		TOP_HAL_ClearBufIntr(PDEC1_AUB_ALMOST_EMPTY);
		break;
	default:
		logm_warning(pdec, "pdec num:%d not supported\n", pdec);
		break;
	}

	logm_noti(pdec, "[PDEC%d] AUIB Almost Empty - Buf Status: %X\n", pdec,
			  pdec_auib_get_status(pdec));
}
