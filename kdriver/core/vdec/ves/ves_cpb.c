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
#include <asm/uaccess.h> // copy_from_user
#include <asm/cacheflush.h>
#include <linux/version.h>
#include <linux/dma-mapping.h>

#include "ves/ves_cpb.h"
#include "hal/vdec_base.h"
#include "hal/pdec.h"
#include "hal/top_rc.h"

#include "log.h"
/*----------------------------------------------------------------------------------------
 *   Constant Definitions
 *---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
 *   Macro Definitions
 *---------------------------------------------------------------------------------------*/
#define VES_CPB_ALIGNED_OFFSET(_offset, _cpbsize)                              \
	((VES_CPB_CEILING_512BYTES(_offset) >= (_cpbsize)) ?                       \
			 0 :                                                               \
			 VES_CPB_CEILING_512BYTES(_offset))
#define VES_CPB_ALIGNED_ADDR(_addr, _cpbbase, _cpbsize)                        \
	((VES_CPB_CEILING_512BYTES(_addr) >= ((_cpbbase) + (_cpbsize))) ?          \
			 (_cpbbase) :                                                      \
			 VES_CPB_CEILING_512BYTES(_addr))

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
static void _cpb_set_db(ves_t *ves);
extern wait_queue_head_t *ves_auib_get_wait_queue_head(ves_t *ves);

/*----------------------------------------------------------------------------------------
 *   Static Variables
 *---------------------------------------------------------------------------------------*/

static void _cpb_set_db(ves_t *ves)
{
	if (ves->cpb.base && ves->cpb.size) {
		/* in arm, do not access cpb address in secured world */
#ifndef __XTENSA__
		if (!ves->tvp)
#endif
			ves->cpb.virt_base = vdec_remap(ves->cpb.base, ves->cpb.size);
	} else
		logm_warning(ves, "[VES%d] base%x or size%d wrong\n", ves->id,
					 ves->cpb.base, ves->cpb.size);
}

static void _cpb_unset_db(ves_t *ves)
{
#ifdef __XTENSA__
	if (ves->tvp) {
		struct timeval start, end;
		unsigned int elapsed_time;
		do_gettimeofday(&start);
		memset(ves->cpb.virt_base, 0, ves->cpb.size);
		do_gettimeofday(&end);
		elapsed_time = (end.tv_sec - start.tv_sec) * 1000000UL + end.tv_usec -
					   start.tv_usec;
		logm_info(ves, "[VES%d] memset elapsed time: %d us\n", ves->id,
				  elapsed_time);
	}
#endif

#ifndef __XTENSA__
	if (!ves->tvp)
#endif
		vdec_unmap(ves->cpb.virt_base);
}

static bool _cpb_check_belong_to_address(uint32_t s, uint32_t e, uint32_t t)
{
	if (s <= e) {
		if ((t > s) && (t < e))
			return true;
	} else {
		if ((t > s) || (t < e))
			return true;
	}

	return false;
}

static bool _cpb_check_overflow(ves_t *ves, unsigned int au_size,
								uint32_t *au_start, uint32_t *au_end,
								uint32_t rd_offset)
{
	if (*au_start + au_size >= ves->cpb.size)
		*au_end = *au_start + au_size - ves->cpb.size;
	else
		*au_end = *au_start + au_size;

	if (_cpb_check_belong_to_address(*au_start, *au_end, rd_offset)) {
		logm_warning(ves, "[VES%d] Overflow - write:0x%X size:0x%X read:0x%X\n",
					 ves->id, *au_start, au_size, rd_offset);
		return true;
	}
	return false;
}

bool ves_cpb_open(ves_t *ves)
{
	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return false;
	}

	if (ves->cpb.base == 0x0) {
		logm_warning(ves, "no cpb\n");
		return false;
	}

	logm_info(ves, "[VES%d] cpb addr:0x%X size:0x%X\n", ves->id, ves->cpb.base,
			  ves->cpb.size);

	_cpb_set_db(ves);

	if (ves->hw_path) {
		pdec_cpb_init(ves->src, ves->cpb.base, ves->cpb.size);
		pdec_cpb_set_virt_base(ves->src, ves->cpb.virt_base);
		pdec_cpb_set_buf_alevel(ves->src, 90, 2);

		switch (ves->src) {
		case VES_SRC_PDEC0:
			TOP_HAL_EnableBufIntr(PDEC0_CPB_ALMOST_FULL);
			TOP_HAL_EnableBufIntr(PDEC0_CPB_ALMOST_EMPTY);
			break;
		case VES_SRC_PDEC1:
			TOP_HAL_EnableBufIntr(PDEC1_CPB_ALMOST_FULL);
			TOP_HAL_EnableBufIntr(PDEC1_CPB_ALMOST_EMPTY);
			break;
		default:
			logm_warning(ves, "[VES%d] pdec num:%d not supported\n", ves->id,
						 ves->src);
			break;
		}
	}

	return true;
}

void ves_cpb_close(ves_t *ves)
{
	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return;
	}

	if (ves->hw_path) {
		pdec_cpb_init(ves->src, 0x0, 0x0);

		switch (ves->src) {
		case VES_SRC_PDEC0:
			TOP_HAL_ClearBufIntr(PDEC0_CPB_ALMOST_FULL);
			TOP_HAL_DisableBufIntr(PDEC0_CPB_ALMOST_FULL);
			TOP_HAL_ClearBufIntr(PDEC0_CPB_ALMOST_EMPTY);
			TOP_HAL_DisableBufIntr(PDEC0_CPB_ALMOST_EMPTY);
			break;
		case VES_SRC_PDEC1:
			TOP_HAL_ClearBufIntr(PDEC1_CPB_ALMOST_FULL);
			TOP_HAL_DisableBufIntr(PDEC1_CPB_ALMOST_FULL);
			TOP_HAL_ClearBufIntr(PDEC1_CPB_ALMOST_EMPTY);
			TOP_HAL_DisableBufIntr(PDEC1_CPB_ALMOST_EMPTY);
			break;
		default:
			logm_warning(ves, "[VES%d] pdec num:%d not supported\n", ves->id,
						 ves->src);
			break;
		}
	}

	_cpb_unset_db(ves);
}

void ves_cpb_reset(ves_t *ves)
{
	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return;
	}

	ves->cpb.wr_offset = 0;
	ves->cpb.rd_offset = 0;
	ves->cpb.rs_offset = 0;

	if (ves->hw_path)
		pdec_cpb_init(ves->src, ves->cpb.base, ves->cpb.size);
}

void ves_cpb_flush(ves_t *ves)
{
	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return;
	}

	ves_cpb_update_rptr(ves, ves->cpb.base + ves->cpb.wr_offset);
}

void ves_cpb_update_wptr(ves_t *ves, uint32_t wptr)
{
	uint32_t rd_offset;
	uint32_t wr_offset, wr_offset_next;

	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return;
	}

	wr_offset_next = wptr - ves->cpb.base;
	if (wr_offset_next > ves->cpb.size) {
		logm_warning(ves, "[VES%d] invalid wptr:0x%X\n", ves->id, wptr);
		return;
	}
	if (wr_offset_next == ves->cpb.size)
		wr_offset_next = 0;

	rd_offset = ves->cpb.rd_offset;
	wr_offset = ves->cpb.wr_offset;

	if (_cpb_check_belong_to_address(wr_offset, wr_offset_next, rd_offset)) {
		logm_warning(ves, "[VES%d] cpb overwrite - w:0x%X w_next:0x%X r:0x%X\n",
					 ves->id, wr_offset, wr_offset_next, rd_offset);
		wr_offset_next = rd_offset;
	}

	logm_trace(ves, "[VES%d] wptr updated:%X -> %X\n", ves->id, wr_offset,
			   wr_offset_next);
	ves->cpb.wr_offset = wr_offset_next;
}

void ves_cpb_update_rptr(ves_t *ves, uint32_t rptr)
{
	uint32_t rd_offset, rd_offset_next;
	uint32_t wr_offset;
	wait_queue_head_t *wq;

	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return;
	}

	rd_offset_next = rptr - ves->cpb.base;
	if (rd_offset_next > ves->cpb.size) {
		logm_warning(ves, "[VES%d] invalid read ptr:0x%X, base:0x%X\n", ves->id,
					 rptr, ves->cpb.base);
		return;
	}
	if (rd_offset_next == ves->cpb.size)
		rd_offset_next = 0;

	rd_offset = ves->cpb.rd_offset;
	wr_offset = ves->cpb.wr_offset;

	if (_cpb_check_belong_to_address(rd_offset, rd_offset_next, wr_offset)) {
		logm_warning(ves,
					 "[VES%d] overread - read:0x%X read_next:0x%X write:0x%X\n",
					 ves->id, rd_offset, rd_offset_next, wr_offset);
	}

	logm_trace(ves, "[VES%d] rptr updated:%X -> %X\n", ves->id, rd_offset,
			   rd_offset_next);
	ves->cpb.rd_offset = rd_offset_next;

	if (ves->hw_path)
		pdec_cpb_set_rptr(ves->src, rptr);

	wq = ves_auib_get_wait_queue_head(ves);
	wake_up(wq);
}

uint32_t ves_cpb_get_wptr(ves_t *ves)
{
	uint32_t wptr;

	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return 0;
	}

	if (ves->cpb.base == 0) {
		logm_warning(ves, "[VES%d] not initialized\n", ves->id);
		return 0;
	}

	wptr = ves->cpb.base + ves->cpb.wr_offset;

	return wptr;
}

uint32_t ves_cpb_get_rptr(ves_t *ves)
{
	uint32_t rptr;

	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return 0;
	}

	if (ves->cpb.base == 0) {
		logm_warning(ves, "[VES%d] not initialized\n", ves->id);
		return 0;
	}

	if (ves->hw_path)
		rptr = pdec_cpb_get_rptr(ves->src);
	else
		rptr = ves->cpb.base + ves->cpb.rd_offset;

	return rptr;
}

uint8_t *ves_cpb_get_voffset(ves_t *ves, uint32_t paddr)
{
	uint32_t poffset;

	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return NULL;
	}

	if (!ves->cpb.virt_base) {
		logm_warning(ves, "[VES%d] not initialized\n", ves->id);
		return NULL;
	}

	poffset = paddr - ves->cpb.base;
	return (uint8_t *)ves->cpb.virt_base + poffset;
}

unsigned int ves_cpb_get_used_buffer(ves_t *ves)
{
	unsigned int use_bytes;
	uint32_t wr_offset;
	uint32_t rd_offset;

	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return 0;
	}

	wr_offset = ves->cpb.wr_offset;
	rd_offset = ves->cpb.rd_offset;

	if (wr_offset >= rd_offset)
		use_bytes = wr_offset - rd_offset;
	else
		use_bytes = wr_offset + ves->cpb.size - rd_offset;

	return use_bytes;
}

unsigned int ves_cpb_get_remained_buffer(ves_t *ves)
{
	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return 0;
	}

	return (ves->cpb.size - ves_cpb_get_used_buffer(ves));
}

unsigned int ves_cpb_alloc_buffer(ves_t *ves, unsigned int au_size,
								  cpb_mem_buf_t *buf_front,
								  cpb_mem_buf_t *buf_back)
{
	uint32_t au_start, au_end;
	uint32_t rd_offset;
	uint32_t rs_offset;

	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return 0;
	}

	if (!buf_front || !buf_back) {
		logm_warning(ves, "[VES%d] f%p or b%p null\n", ves->id, buf_front,
					 buf_back);
		return 0;
	}

	rd_offset = ves->cpb.rd_offset;
	rs_offset = ves->cpb.rs_offset;
	au_start = rs_offset;

	// 1. check cpb overflow
	if (_cpb_check_overflow(ves, au_size, &au_start, &au_end, rd_offset))
		return 0;

	// 2. check au wraparound
	if (au_start + au_size >= ves->cpb.size) {
		buf_front->addr = ves->cpb.base;
		buf_front->length = au_size;

		ves->cpb.rs_offset = buf_front->length;
	} else {
		buf_front->addr = ves->cpb.base + au_start;
		buf_front->length = au_size;

		ves->cpb.rs_offset += au_size;
	}

	logm_debug(ves, "[VES%d] alloc new buffer [0x%08X(%d)],[0x%08X(%d)](%d)\n",
			   ves->id, buf_front->addr, buf_front->length, buf_back->addr,
			   buf_back->length, au_size);

	return au_size;
}

int ves_cpb_report_status(ves_t *ves, char *buf, unsigned int len)
{
	int offset = 0;

#define SNPRINTF(_buf, _len, _off, _fmt, _args...)                             \
	snprintf((_buf) + (_off), (_len) - (_off), _fmt, ##_args)

	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return 0;
	}

	if (!buf) {
		logm_warning(ves, "[VES%d] buf is null\n", ves->id);
		return 0;
	}

	if (ves->cpb.base == 0) {
		logm_warning(ves, "[VES%d] not initialized\n", ves->id);
		return 0;
	} else {
		uint32_t start = ves->cpb.base;
		uint32_t end = ves->cpb.base + ves->cpb.size;
		unsigned int size = ves->cpb.size;
		unsigned int used_size = ves_cpb_get_used_buffer(ves);
		unsigned int remained_size = ves_cpb_get_remained_buffer(ves);
		uint32_t rd_offset = ves->cpb.rd_offset;
		uint32_t wr_offset = ves->cpb.wr_offset;

		offset += SNPRINTF(buf, len, offset, "CPB #%d Status\n", ves->id);
		offset += SNPRINTF(buf, len, offset,
						   "CPB Buffer: 0x%08x ~ 0x%08x (0x%08x)\n", start, end,
						   size);
		offset += SNPRINTF(buf, len, offset, "Rd/Wr Offset: 0x%08x / 0x%08x\n",
						   rd_offset, wr_offset);
		offset += SNPRINTF(buf, len, offset,
						   "Used/Remain Size: 0x%08x / 0x%08x\n", used_size,
						   remained_size);
		buf[offset] = '\0';
		offset++;

		return offset;
	}
}
