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
#undef AUIB_DEBUG_PRINT_AUI

/*----------------------------------------------------------------------------------------
 *   File Inclusions
 *---------------------------------------------------------------------------------------*/
#include <linux/kernel.h>
#include <linux/sched.h>
#include <linux/wait.h>
#include <linux/slab.h>
#include <linux/list.h>
#ifdef __XTENSA__
#include <linux/pci.h>
#include <linux/dma-mapping.h>
#endif

#include "ves/ves_auib.h"
#include "ves/ves_cpb.h"
#include "hal/top_rc.h"
#include "hal/vdec_base.h"
#include "hal/hma.h"

#include "log.h"
/*----------------------------------------------------------------------------------------
 *   Constant Definitions
 *---------------------------------------------------------------------------------------*/
#define VES_AUIB_SWQ_MAX_SIZE (0x00200000) // 2Mb (32,768 aui)
#define VES_AUIB_SWQ_UNIT_SIZE (64) // It makes area size under the page size

/*----------------------------------------------------------------------------------------
 *   Macro Definitions
 *---------------------------------------------------------------------------------------*/
#define AUIB_NEXT_START_OFFSET(_offset, _auibsize, _unitsize)                  \
	((((_offset) + (_unitsize)) >= (_auibsize)) ? 0 : (_offset) + (_unitsize))

#define AUIB_PREV_START_OFFSET(_offset, _auibsize, _unitsize)                  \
	(((_offset) == 0) ? (_auibsize) - (_unitsize) : (_offset) - (_unitsize))

#ifdef __XTENSA__
#define cache_sync(p, s, d) consistent_sync(p, s, d)
//#define cache_sync(p,s,d) do{}while(0)
#else
#define cache_sync(p, s, d)                                                    \
	do {                                                                       \
	} while (0)
#endif
/*----------------------------------------------------------------------------------------
 *   Type Definitions
 *---------------------------------------------------------------------------------------*/
typedef struct {
	uint32_t *addr;
	unsigned int size;

	struct list_head node;
} auib_swq_area_t;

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
static unsigned int _swq_num_free(auib_swq_t *swq);
static sw_auib_t *_swq_get_aui_by_offset(auib_swq_t *swq, uint32_t offset);
static void _swq_debug_check_frame_num(ves_t *ves, unsigned int frame_num);

/*----------------------------------------------------------------------------------------
 *   Static Variables
 *---------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
 *   Implementation Static Function
 *---------------------------------------------------------------------------------------*/

/* cache invalidate for read cpb in xtensa */
static void _cpb_cache_sync(ves_t *ves, uint32_t au_start, uint32_t au_end)
{
	if (au_start == 0 || au_end == 0) {
		logm_warning(
				ves,
				"[VES%d] start:%x or end:%x addr wrong, cache sync ignored\n",
				ves->id, au_start, au_end);
		return;
	}

	if (au_end >= au_start) {
		cache_sync(ves_cpb_get_voffset(ves, au_start), au_end - au_start,
				   PCI_DMA_FROMDEVICE);
	} else {
		unsigned int front, back;
		uint32_t cpb_end = ves->cpb.base + ves->cpb.size;

		front = cpb_end - au_start;
		back = au_end - ves->cpb.base;

		cache_sync(ves_cpb_get_voffset(ves, au_start), front,
				   PCI_DMA_FROMDEVICE);
		cache_sync(ves->cpb.virt_base, back, PCI_DMA_FROMDEVICE);
	}
}

static auib_swq_area_t *_swq_new_area(unsigned int size)
{
	auib_swq_area_t *area = NULL;

	area = kmalloc(sizeof(auib_swq_area_t), GFP_KERNEL);
	if (!area) {
		logm_warning(ves, "Failed to kmalloc, Request size: 0x%zx\n",
					 sizeof(auib_swq_area_t));
		return NULL;
	}

	area->size = size;
	area->addr = kzalloc(area->size, GFP_KERNEL);
	INIT_LIST_HEAD(&area->node);

	if (!area->addr) {
		logm_error(ves, "[AUIB] Failed to kmalloc, Request size: 0x%x\n",
				   area->size);

		kfree(area);
		area = NULL;
	}

	return area;
}

static auib_swq_area_t *_swq_insert_area(auib_swq_t *swq, uint32_t offset)
{
	struct list_head *now = NULL;
	unsigned int area_index;
	uint32_t area_rd_offset = 0;
	unsigned int area_valid_size = 0;
	int i = 0;
	auib_swq_area_t *old = NULL;
	auib_swq_area_t *area = NULL;

	if (!swq)
		return NULL;

	area_index = offset / swq->unit_area;
	area_rd_offset = offset % swq->unit_area;
	area_valid_size = swq->unit_area - area_rd_offset;

	list_for_each (now, &swq->area_list) {
		if (i == area_index) {
			old = list_entry(now, auib_swq_area_t, node);
			break;
		}
		i++;
	}

	if (old) {
		// Copy aui info from the old area to the new area
		uint32_t *dst = NULL;
		uint32_t *src = NULL;

		area = _swq_new_area(swq->unit_area);
		if (!area)
			return NULL;

		dst = area->addr + (area_rd_offset >> 2);
		src = old->addr + (area_rd_offset >> 2);

		// Copy au info from old to new
		memcpy(dst, src, area_valid_size);

		// Clear au info in the old area
		memset(src, 0x0, area_valid_size);

		// Add the new area after the old area
		list_add(&area->node, &old->node);
	}

	return area;
}

static void _swq_print_status_area(auib_swq_t *swq)
{
#if 0
    struct list_head *now;
    int i = 0;
#endif

	if (swq == NULL)
		return;

	logm_info(ves, "total buffer: 0x%08X, unit: 0x%08X, rd:0x%08X, wr:0x%08x\n",
			  swq->buf_size, swq->unit_area, swq->rd_offset, swq->wr_offset);

#if 0
    list_for_each(now, &swq->area_list) {
        auib_swq_area_t *entry = NULL;

        entry = list_entry(now, auib_swq_area_t, node);

        logm_info(ves, "[%2d] Addr:0x%p, Size:0x%X\n", i++, entry->addr, entry->size);
    }
#endif

	return;
}

#ifdef AUIB_DEBUG_PRINT_AUI
static void _swq_print_aui(char *prefix, sw_auib_t *aui)
{
	if (aui == NULL)
		return;

	printk("%s[AUI] 0x%p: 0x%08X %08X %08X %08X, 0x%08X(0x%08X)\n",
		   prefix != NULL ? prefix : "", aui, aui->au_info[0], aui->au_info[1],
		   aui->au_info[2], aui->au_info[3], aui->start_addr, aui->size);

	return;
}
#endif

static bool _swq_extend_buffer(auib_swq_t *swq)
{
	unsigned long flag;
	uint32_t rd_offset = 0;
	uint32_t wr_offset = 0;

	if (!swq) {
		return false;
	}

	if ((swq->buf_size + swq->unit_area) > VES_AUIB_SWQ_MAX_SIZE) {
		logm_warning(ves, "exceed max swq (0x%x)\n", swq->buf_size);
		return false;
	}

	spin_lock_irqsave(&swq->lock, flag);

	rd_offset = swq->rd_offset;
	wr_offset = swq->wr_offset;

	logm_info(ves, "(BEFORE) wr/rd 0x%08X/0x%08X\n", wr_offset, rd_offset);

#ifdef AUIB_DEBUG_PRINT_AUI
	_swq_print_aui("rd", _swq_get_aui_by_offset(swq, rd_offset));
	_swq_print_aui("wr", _swq_get_aui_by_offset(swq, wr_offset));
#endif

	// 2. Check wraparound valid data area
	if (rd_offset > wr_offset) {
		// Insert new area between the start of the auib and the end of the auib
		if (!_swq_insert_area(swq, rd_offset)) {
			logm_warning(
					ves,
					"Can't find index of a area: [rd:%08X, wr:%08X, ui:%08X, mx:%08X]\n",
					swq->rd_offset, swq->wr_offset, swq->unit_area,
					swq->buf_size);
			spin_unlock_irqrestore(&swq->lock, flag);
			return false;
		}

		// Need to Update rd pointer
		swq->rd_offset = rd_offset + swq->unit_area;
	} else {
		// 1. Alloc new buffer area
		auib_swq_area_t *area = NULL;
		area = _swq_new_area(swq->unit_area);
		if (!area) {
			spin_unlock_irqrestore(&swq->lock, flag);
			return false;
		}

		// Insert new area after area_list
		// No need to update rd/wr pointer.
		list_add_tail(&area->node, &swq->area_list);
	}

	swq->buf_size += swq->unit_area;
	swq->area_count++;

	logm_info(ves, "(AFTER)  wr/rd 0x%08X/0x%08X\n", swq->wr_offset,
			  swq->rd_offset);

#ifdef AUIB_DEBUG_PRINT_AUI
	_swq_print_aui("rd", _swq_get_aui_by_offset(swq, swq->rd_offset));
	_swq_print_aui("wr", _swq_get_aui_by_offset(swq, swq->wr_offset));
#endif

	spin_unlock_irqrestore(&swq->lock, flag);

	_swq_print_status_area(swq);

	return true;
}

static auib_swq_t *_alloc_swq(ves_t *ves)
{
	auib_swq_t *swq;

	swq = kzalloc(sizeof(auib_swq_t), GFP_KERNEL);
	if (!swq) {
		logm_warning(ves, "Failed to kmalloc, Request size: 0x%zx\n",
					 sizeof(auib_swq_t));
		return NULL;
	}

	spin_lock_init(&swq->lock);

	INIT_LIST_HEAD(&swq->area_list);

	swq->unit_area = sizeof(sw_auib_t) * VES_AUIB_SWQ_UNIT_SIZE;

	_swq_extend_buffer(swq);

	return swq;
}

static void _swq_reset(auib_swq_t *swq)
{
	unsigned long flag;

	spin_lock_irqsave(&swq->lock, flag);

	swq->wr_offset = 0;
	swq->rd_offset = 0;

	spin_unlock_irqrestore(&swq->lock, flag);

	return;
}

static void _swq_flush(auib_swq_t *swq)
{
	uint32_t wr_offset;
	uint32_t rd_offset;

	unsigned long flag;

	spin_lock_irqsave(&swq->lock, flag);

	wr_offset = swq->wr_offset;
	rd_offset = swq->rd_offset;

	logm_info(ves,
			  "AUIB will be flushed WrOffset:%X, RdOffset:%X, BufSize:%X\n",
			  wr_offset, rd_offset, swq->buf_size);

	swq->rd_offset = wr_offset;

	spin_unlock_irqrestore(&swq->lock, flag);

	return;
}

static void _swq_free(auib_swq_t *swq)
{
	struct list_head *now, *q;
	unsigned long flag;

	spin_lock_irqsave(&swq->lock, flag);

	list_for_each_safe (now, q, &swq->area_list) {
		auib_swq_area_t *entry = NULL;

		entry = list_entry(now, auib_swq_area_t, node);

		list_del(now);
		kfree(entry->addr);
		kfree(entry);
	}

	spin_unlock_irqrestore(&swq->lock, flag);

	kfree(swq);
}

static sw_auib_t *_swq_get_aui_by_index(auib_swq_t *swq, unsigned int index)
{
	unsigned long flag;
	struct list_head *now;
	int i = 0;
	unsigned int area_index = 0;
	unsigned int index_in_area = 0;

	auib_swq_area_t *area = NULL;
	sw_auib_t *aui = NULL;

	if (!swq)
		return NULL;

	area_index = index / (swq->unit_area / sizeof(sw_auib_t));
	index_in_area = index % (swq->unit_area / sizeof(sw_auib_t));

	spin_lock_irqsave(&swq->lock, flag);

	list_for_each (now, &swq->area_list) {
		if (i == area_index) {
			area = list_entry(now, auib_swq_area_t, node);
			break;
		}
		i++;
	}

	if (!area) {
		logm_warning(ves, "Can't find area by index[%d], total[0x%x]\n", index,
					 swq->buf_size);

		spin_unlock_irqrestore(&swq->lock, flag);
		return NULL;
	}

	if (!area->addr) {
		logm_warning(ves, "Address of area buffer is NULL\n");
		spin_unlock_irqrestore(&swq->lock, flag);
		return NULL;
	}

	aui = &((sw_auib_t *)area->addr)[index_in_area];

	spin_unlock_irqrestore(&swq->lock, flag);

	return aui;
}

static sw_auib_t *_swq_get_aui_by_offset(auib_swq_t *swq, uint32_t offset)
{
	unsigned int index;

	if (!swq)
		return NULL;

	if (offset > swq->buf_size) {
		logm_warning(
				ves,
				"Invalid offset value (offset:0x%08X, buffer size:0x%08X\n",
				offset, swq->buf_size);

		return NULL;
	}

	index = offset / sizeof(sw_auib_t);

	return _swq_get_aui_by_index(swq, index);
}

static bool _swq_get_au_info_head(auib_swq_t *swq, ves_au_t *au)
{
	uint32_t wr_offset;
	uint32_t rd_offset;
	unsigned int wr_index;
	unsigned long flag;
	sw_auib_t *aui = NULL;

	if (!swq)
		return false;

	spin_lock_irqsave(&swq->lock, flag);

	wr_offset = swq->wr_offset;
	rd_offset = swq->rd_offset;

	spin_unlock_irqrestore(&swq->lock, flag);

	if (wr_offset == rd_offset)
		return false;

	wr_offset =
			AUIB_PREV_START_OFFSET(wr_offset, swq->buf_size, sizeof(sw_auib_t));
	wr_index = wr_offset / sizeof(sw_auib_t);
	aui = _swq_get_aui_by_index(swq, wr_index);
	if (!aui)
		return false;

	au->type = aui->au_info[0];
	au->dts = aui->au_info[1];
	au->end_addr = aui->au_info[3];

	au->timestamp = aui->timestamp;
	au->start_addr = aui->start_addr;
	au->size = aui->size;

	return true;
}

static bool _swq_pop(ves_t *ves, ves_au_t *au)
{
	uint32_t wr_offset;
	uint32_t rd_offset;
	unsigned int rd_index;
	unsigned long flag;
	sw_auib_t *aui = NULL;
	auib_swq_t *swq = ves->auib.swq;

	if (!swq)
		return false;

	spin_lock_irqsave(&swq->lock, flag);

	wr_offset = swq->wr_offset;
	rd_offset = swq->rd_offset;
	rd_index = rd_offset / sizeof(sw_auib_t);

	spin_unlock_irqrestore(&swq->lock, flag);

	if (wr_offset == rd_offset) {
		logm_warning(ves, "[VES%d] auib underrun\n", ves->id);
		return false;
	}

	aui = _swq_get_aui_by_index(swq, rd_index);
	if (!aui) {
		logm_warning(ves, "[VES%d] auib underrun 2\n", ves->id);
		return false;
	}
	au->timestamp = aui->timestamp;
	au->uid = aui->uid;
	au->frame_num = aui->frame_num;
	au->size = aui->size;
	au->start_addr = aui->start_addr;
	au->last_nal = aui->last_nal;

	au->type = aui->au_info[0];
	au->dts = aui->au_info[1];
	au->end_addr = aui->au_info[3];
	au->nal_list = (struct ves_nal_list *)aui->nal_list_ptr;

	if (au->type != VES_AU_EOS)
		_cpb_cache_sync(ves, au->start_addr, au->end_addr);

	logm_debug(ves, "[VES%d] Popped(F) - Type:%d TS:%9llu start:%8X end:%8X\n",
			   ves->id, au->type, au->timestamp, au->start_addr, au->end_addr);

	return true;
}

static void _swq_consume_one_au(auib_swq_t *swq)
{
	uint32_t rd_offset;
	uint32_t rd_offset_next;
	unsigned long flag;

	if (!swq)
		return;

	spin_lock_irqsave(&swq->lock, flag);

	rd_offset = swq->rd_offset;
	rd_offset_next =
			AUIB_NEXT_START_OFFSET(rd_offset, swq->buf_size, sizeof(sw_auib_t));
	swq->rd_offset = rd_offset_next;

	spin_unlock_irqrestore(&swq->lock, flag);
}

static unsigned int _swq_num_active(auib_swq_t *swq)
{
	unsigned int used_buf;
	uint32_t wr_offset;
	uint32_t rd_offset;
	unsigned int num_active;
	unsigned long flag;

	if (!swq)
		return 0;

	spin_lock_irqsave(&swq->lock, flag);

	wr_offset = swq->wr_offset;
	rd_offset = swq->rd_offset;

	spin_unlock_irqrestore(&swq->lock, flag);

	if (wr_offset >= rd_offset)
		used_buf = wr_offset - rd_offset;
	else
		used_buf = wr_offset + swq->buf_size - rd_offset;

	num_active = used_buf / sizeof(sw_auib_t);

	return num_active;
}

static unsigned int _swq_num_active_frame(auib_swq_t *swq)
{
	uint32_t wr_offset;
	uint32_t rd_offset;
	uint32_t wr_offset_prev;
	unsigned int frame_count;
	sw_auib_t *aui_first;
	sw_auib_t *aui_last;
	unsigned long flag;

	if (!swq)
		return 0;

	spin_lock_irqsave(&swq->lock, flag);

	wr_offset = swq->wr_offset;
	rd_offset = swq->rd_offset;
	wr_offset_prev =
			AUIB_PREV_START_OFFSET(wr_offset, swq->buf_size, sizeof(sw_auib_t));

	spin_unlock_irqrestore(&swq->lock, flag);

	if (wr_offset == rd_offset)
		return 0; // empty

	aui_first = _swq_get_aui_by_offset(swq, rd_offset);
	aui_last = _swq_get_aui_by_offset(swq, wr_offset_prev);

	if (!aui_first || !aui_last) {
		logm_warning(ves, "null aui(first:%p last:%p)\n", aui_first, aui_last);
		return 0;
	}

	if (aui_last->frame_num == 0 && aui_first->frame_num != 0) {
		wr_offset_prev = AUIB_PREV_START_OFFSET(wr_offset_prev, swq->buf_size,
												sizeof(sw_auib_t));
		aui_last = _swq_get_aui_by_offset(swq, wr_offset_prev);

		if (!aui_last) {
			logm_warning(ves, "null aui last\n");
			return 0;
		}
	}

	frame_count = aui_last->frame_num - aui_first->frame_num + 1;

	return frame_count;
}

static unsigned int _swq_num_free(auib_swq_t *swq)
{
	unsigned int free_buf;
	uint32_t wr_offset;
	uint32_t rd_offset;
	unsigned long flag;

	spin_lock_irqsave(&swq->lock, flag);

	wr_offset = swq->wr_offset;
	rd_offset = swq->rd_offset;

	spin_unlock_irqrestore(&swq->lock, flag);

	if (wr_offset < rd_offset)
		free_buf = rd_offset - wr_offset;
	else
		free_buf = rd_offset + swq->buf_size - wr_offset;

	return ((free_buf / sizeof(sw_auib_t)) - 1);
}

static void _swq_debug_check_frame_num(ves_t *ves, unsigned int frame_num)
{
	auib_swq_t *swq = ves->auib.swq;

	if (frame_num < swq->frame_num_prev) {
		if (frame_num != 0) {
			logm_warning(ves, "[VES%d] frame number is wrong. (%d->%d)\n",
						 ves->id, swq->frame_num_prev, frame_num);
		}
	} else {
		if ((frame_num - swq->frame_num_prev) > 1) {
			logm_warning(ves,
						 "[VES%d] frame number is discontinuity. (%d->%d)\n",
						 ves->id, swq->frame_num_prev, frame_num);
		}
		swq->frame_num_prev = frame_num;
	}

	return;
}

static auib_hwq_t *_alloc_hwq(ves_t *ves, unsigned int size)
{
	auib_hwq_t *hwq;
	uint32_t addr;
	void *p = NULL;

	hwq = kzalloc(sizeof(auib_hwq_t), GFP_KERNEL);
	if (!hwq) {
		logm_warning(ves, "Failed to kmalloc, Request size: 0x%zx\n",
					 sizeof(auib_hwq_t));
		return NULL;
	}

	addr = vdec_alloc_pool("cpb", size + PDEC_AUI_SIZE, 1 << 12, "auib");
	if (addr == 0x0) {
		logm_error(ves, "Failed to hma alloc, Request Buf Size: 0x%X\n", size);
		kfree(hwq);
		return NULL;
	}

	addr = PDEC_AUIB_CEILING_16BYTES(addr);
	p = vdec_remap(addr, size);

	pdec_auib_set_virt_base(ves->src, p);
	pdec_auib_init(ves->src, addr, size);
	pdec_auib_set_buf_alevel(ves->src, 80, 1);

	switch (ves->src) {
	case 0:
		TOP_HAL_EnableBufIntr(PDEC0_AUB_ALMOST_FULL);
		TOP_HAL_EnableBufIntr(PDEC0_AUB_ALMOST_EMPTY);
		break;
	case 1:
		TOP_HAL_EnableBufIntr(PDEC1_AUB_ALMOST_FULL);
		TOP_HAL_EnableBufIntr(PDEC1_AUB_ALMOST_EMPTY);
		break;
	default:
		logm_warning(ves, "[%d] pdec num:%d not supported\n", ves->id,
					 ves->src);
		break;
	}

	hwq->phy_base_addr = addr;
	hwq->virt_base_addr = p;
	hwq->buf_size = size;
	hwq->prev_pts = UNKNOWN_PTS;

	return hwq;
}

static void _hwq_free(auib_hwq_t *hwq)
{
	if (hwq->virt_base_addr)
		vdec_unmap(hwq->virt_base_addr);

	if (hwq->phy_base_addr != 0)
		vdec_free_pool("cpb", hwq->phy_base_addr);

	logm_info(ves, "Free Addr: 0x%X, Size: 0x%X\n", hwq->phy_base_addr,
			  hwq->buf_size);

	kfree(hwq);

	return;
}

static void _hwq_reset(auib_hwq_t *hwq)
{
	hwq->wr_offset = 0;
	hwq->rd_offset = 0;
	hwq->prev_pts = UNKNOWN_PTS;

	return;
}

static void _hwq_flush(auib_hwq_t *hwq)
{
	uint32_t wr_offset;
	uint32_t rd_offset;

	wr_offset = hwq->wr_offset;
	rd_offset = hwq->rd_offset;

	logm_info(ves,
			  "AUIB will be flushed WrOffset:%X, RdOffset:%X, BufSize:%X\n",
			  wr_offset, rd_offset, hwq->buf_size);

	hwq->rd_offset = wr_offset;
	hwq->prev_pts = UNKNOWN_PTS;

	return;
}

static VES_AU_TYPE _convert_to_ves_au_type(PDEC_CODEC_T codec, uint32_t val)
{
	if (codec == PDEC_CODEC_HEVC) {
		switch (val) {
		case AU_HEVC_VPS: /* fall-through */
		case AU_HEVC_SPS: /* fall-through */
		case AU_HEVC_PPS:
			return VES_AU_HEADER;
		default:
			return VES_AU_DATA;
		}
	} else {
		if (val == AU_SEQUENCE_HEADER)
			return VES_AU_HEADER;
		else
			return VES_AU_DATA;
	}
}

static bool _is_pic(PDEC_CODEC_T codec, uint32_t val)
{
	if (codec == PDEC_CODEC_HEVC) {
		if (val == AU_HEVC_SLICE_SEGMENT)
			return true;
		else
			return false;
	} else {
		if (val >= AU_PICTURE_I && val <= AU_PICTURE_PB)
			return true;
		else
			return false;
	}
}

static bool _hwq_get_au_info_head(ves_t *ves, ves_au_t *au)
{
	uint32_t au_info0;
	uint32_t wr_offset, wr_offset_now;
	uint32_t rd_offset;
	uint32_t *wr_virt_ptr_hwq;
	auib_hwq_t *hwq = ves->auib.hwq;

	wr_offset = hwq->wr_offset;
	rd_offset = hwq->rd_offset;
	if (wr_offset == rd_offset) {
		return false;
	}

	wr_offset_now = wr_offset =
			PDEC_AUIB_PREV_START_OFFSET(wr_offset, hwq->buf_size);
	if (wr_offset == rd_offset) {
		return false;
	}

	wr_offset = PDEC_AUIB_PREV_START_OFFSET(wr_offset, hwq->buf_size);
	if (wr_offset == rd_offset) {
		return false;
	}

	wr_virt_ptr_hwq = hwq->virt_base_addr + (wr_offset >> 2);
	au->pts = wr_virt_ptr_hwq[2];
	au_info0 = wr_virt_ptr_hwq[0];
	au->type = _convert_to_ves_au_type(ves->pdec_codec, au_info0 & 0xf);
	au->start_addr = au_info0 & 0xfffffe00;
	wr_virt_ptr_hwq = hwq->virt_base_addr + (wr_offset_now >> 2);
	au_info0 = wr_virt_ptr_hwq[0];
	au->end_addr = au_info0 & 0xfffffe00;

	if (au->end_addr >= au->start_addr)
		au->size = au->end_addr - au->start_addr;
	else
		au->size = au->end_addr + ves->cpb.size - au->start_addr;

	return true;
}

static bool _hwq_pop(ves_t *ves, ves_au_t *au)
{
	auib_hwq_t *hwq = ves->auib.hwq;
	uint32_t wr_offset;
	uint32_t rd_offset, rd_offset_next = 0xffffffff;
	uint32_t au_info0;
	unsigned int rd_index;
	uint32_t *rd_vir_ptr_hwq;

	wr_offset = hwq->wr_offset;
	rd_offset = hwq->rd_offset;
	rd_index = rd_offset / PDEC_AUI_SIZE;

	if (wr_offset == rd_offset) {
		logm_warning(ves, "[VES%d] auib underrun\n", ves->id);
		return false;
	}

	rd_vir_ptr_hwq = hwq->virt_base_addr + (rd_offset >> 2);
	au_info0 = rd_vir_ptr_hwq[0];
	au->type = _convert_to_ves_au_type(ves->pdec_codec, au_info0 & 0xf);
	au->stc_discontinuity = (au_info0 & 0x80) >> 7;
	au->wrap_around = (au_info0 & 0x10) >> 4;

	// for end address
	rd_offset_next = PDEC_AUIB_NEXT_START_OFFSET(rd_offset, hwq->buf_size);
	if (wr_offset == rd_offset_next) {
		logm_warning(ves, "[VES%d] auib underrun 2\n", ves->id);
		return false;
	}

	au->start_addr = au_info0 & 0xfffffe00;
	if (au->start_addr < ves->cpb.base) {
		logm_warning(ves, "[VES%d] au start addr:0x%X, base:0x%X\n", ves->id,
					 au->start_addr, ves->cpb.base);
		return false;
	}

	au->chb_valid = (au_info0 & 0x100) >> 8;
	au->gop_header = (au_info0 & 0x20) >> 5;
	au->dts = rd_vir_ptr_hwq[1];
	au->pts = (unsigned long long)(rd_vir_ptr_hwq[3] & (1 << 23)) << 9 |
			  rd_vir_ptr_hwq[2];
	au->dts_pts_flag = (rd_vir_ptr_hwq[3] & 0xc0000000) >> 30;
	au->align_512bytes = true;

	if (_is_pic(ves->pdec_codec, au_info0 & 0xf)) {
		if ((uint32_t)au->pts == hwq->prev_pts) {
			logm_info(ves, "[VES%d] ignored duplicated pts:%9u(0x%08X)\n",
					  ves->id, (uint32_t)au->pts, (uint32_t)au->pts);
			au->pts = UNKNOWN_PTS;
		}
	}

	rd_vir_ptr_hwq = hwq->virt_base_addr + (rd_offset_next >> 2);
	au_info0 = rd_vir_ptr_hwq[0];
	au->end_addr = au_info0 & 0xfffffe00;

	if (au->end_addr >= au->start_addr)
		au->size = au->end_addr - au->start_addr;
	else
		au->size = au->end_addr + ves->cpb.size - au->start_addr;

	_cpb_cache_sync(ves, au->start_addr, au->end_addr);

	logm_debug(
			ves,
			"[VES%d] Popped(L) - Type:%d PTS:%9llu Start:0x%8X End:0x%8X CPBWr:0x%8X\n",
			ves->id, au->type, au->pts, au->start_addr, au->end_addr,
			ves_cpb_get_wptr(ves));

	return true;
}

static void _hwq_consume_one_au(ves_t *ves)
{
	uint32_t rd_offset;
	uint32_t rd_offset_next;
	uint32_t au_info0;
	uint32_t *rd_vir_ptr_hwq;
	VES_AU_TYPE au_type;
	auib_hwq_t *hwq = ves->auib.hwq;

	rd_offset = hwq->rd_offset;
	rd_offset_next = PDEC_AUIB_NEXT_START_OFFSET(rd_offset, hwq->buf_size);
	rd_vir_ptr_hwq = hwq->virt_base_addr + (rd_offset >> 2);
	au_info0 = rd_vir_ptr_hwq[0];
	au_type = _convert_to_ves_au_type(ves->pdec_codec, au_info0 & 0xf);

	if (_is_pic(ves->pdec_codec, au_info0 & 0xf))
		hwq->prev_pts = rd_vir_ptr_hwq[2];

	hwq->rd_offset = rd_offset_next;
	rd_offset_next = hwq->phy_base_addr + rd_offset_next;
	pdec_auib_set_rptr(ves->src, rd_offset_next);
}

static unsigned int _hwq_num_active(auib_hwq_t *hwq)
{
	unsigned int used_buf;
	uint32_t wr_offset;
	uint32_t rd_offset;
	unsigned int num_active;

	wr_offset = hwq->wr_offset;
	rd_offset = hwq->rd_offset;

	if (wr_offset != rd_offset)
		wr_offset = PDEC_AUIB_PREV_START_OFFSET(wr_offset, hwq->buf_size);

	if (wr_offset >= rd_offset)
		used_buf = wr_offset - rd_offset;
	else
		used_buf = wr_offset + hwq->buf_size - rd_offset;

	num_active = used_buf / PDEC_AUI_SIZE;

	return num_active;
}

static unsigned int _hwq_num_free(auib_hwq_t *hwq)
{
	unsigned int free_buf;
	uint32_t wr_offset;
	uint32_t rd_offset;

	wr_offset = hwq->wr_offset;
	rd_offset = hwq->rd_offset;

	if (wr_offset < rd_offset)
		free_buf = rd_offset - wr_offset;
	else
		free_buf = rd_offset + hwq->buf_size - wr_offset;

	return ((free_buf / PDEC_AUI_SIZE) - 1);
}

bool ves_auib_open(ves_t *ves)
{
	if (!ves)
		return false;

	init_waitqueue_head(&ves->auib.wq);

	if (ves->hw_path) {
		unsigned int auib_buf_size = VES_AUIB_NUM_OF_NODE * PDEC_AUI_SIZE;
		ves->auib.hwq = _alloc_hwq(ves, auib_buf_size);
		if (!ves->auib.hwq) {
			logm_warning(ves, "[VES%d] HW AUIB Queue Alloc Failed\n", ves->id);
			return false;
		}

		logm_info(ves, "[VES%d] AUIB Open: # of Node: %d\n", ves->id,
				  VES_AUIB_NUM_OF_NODE);
	} else {
		ves->auib.swq = _alloc_swq(ves);
		if (!ves->auib.swq) {
			logm_warning(ves, "[VES%d] SW AUIB Queue Alloc Error\n", ves->id);
			return false;
		}

		logm_info(ves, "[AUIB%d] AUIB Open: # of Node: Dynamic\n", ves->id);
	}

	return true;
}

void ves_auib_reset(ves_t *ves)
{
	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return;
	}

	logm_info(ves, "[VES%d] reset all auib's db\n", ves->id);

	if (ves->auib.hwq) {
		_hwq_reset(ves->auib.hwq);
		pdec_auib_init(ves->src, ves->auib.hwq->phy_base_addr,
					   ves->auib.hwq->buf_size);
	} else {
		_swq_reset(ves->auib.swq);
	}

	ves->auib.uid_counter = 0;
}

void ves_auib_flush(ves_t *ves)
{
	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return;
	}

	if (ves->auib.hwq)
		_hwq_flush(ves->auib.hwq);
	else
		_swq_flush(ves->auib.swq);

	wake_up(&ves->auib.wq);
}

void ves_auib_close(ves_t *ves)
{
	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return;
	}

	if (ves->auib.hwq) {
		pdec_auib_init(ves->src, 0x0, 0x0);

		switch (ves->src) {
		case 0:
			TOP_HAL_ClearBufIntr(PDEC0_AUB_ALMOST_FULL);
			TOP_HAL_DisableBufIntr(PDEC0_AUB_ALMOST_FULL);
			TOP_HAL_ClearBufIntr(PDEC0_AUB_ALMOST_EMPTY);
			TOP_HAL_DisableBufIntr(PDEC0_AUB_ALMOST_EMPTY);
			break;
		case 1:
			TOP_HAL_ClearBufIntr(PDEC1_AUB_ALMOST_FULL);
			TOP_HAL_DisableBufIntr(PDEC1_AUB_ALMOST_FULL);
			TOP_HAL_ClearBufIntr(PDEC1_AUB_ALMOST_EMPTY);
			TOP_HAL_DisableBufIntr(PDEC1_AUB_ALMOST_EMPTY);
			break;
		default:
			logm_warning(ves, "[VES%d] pdec num:%d not supported\n", ves->id,
						 ves->src);
		}

		_hwq_free(ves->auib.hwq);
	} else if (ves->auib.swq)
		_swq_free(ves->auib.swq);
	else
		logm_warning(ves, "There is no H/W Queue or S/W Queue\n");

	logm_info(ves, "[VES%d] AUIB Closed\n", ves->id);
}

wait_queue_head_t *ves_auib_get_wait_queue_head(ves_t *ves)
{
	return &ves->auib.wq;
}

void ves_auib_update_wptr(ves_t *ves, uint32_t wptr)
{
	if (ves->auib.hwq) {
		ves->auib.hwq->wr_offset = wptr - ves->auib.hwq->phy_base_addr;
	}
}

bool ves_auib_get_au_info_head(ves_t *ves, ves_au_t *au)
{
	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return false;
	}

	if (ves->auib.hwq)
		return _hwq_get_au_info_head(ves, au);
	else
		return _swq_get_au_info_head(ves->auib.swq, au);
}

bool ves_auib_push(ves_t *ves, ves_au_t *au)
{
	uint32_t wr_offset, wr_offset_next;
	uint32_t rd_offset;
	unsigned int wr_index;
	unsigned long flag;
	sw_auib_t *aui = NULL;
	auib_swq_t *swq = ves->auib.swq;

	if (!ves || !swq) {
		logm_warning(ves, "failed to push ves:%p swq:%p\n", ves, swq);
		return false;
	}

	spin_lock_irqsave(&swq->lock, flag);

	wr_offset = swq->wr_offset;
	rd_offset = swq->rd_offset;

	wr_index = wr_offset / sizeof(sw_auib_t);
	wr_offset_next =
			AUIB_NEXT_START_OFFSET(wr_offset, swq->buf_size, sizeof(sw_auib_t));
	if (wr_offset_next == rd_offset) {
		logm_warning(ves, "[VES%d] AUIB Overflow\n", ves->id);
		spin_unlock_irqrestore(&swq->lock, flag);
		return false;
	}

	spin_unlock_irqrestore(&swq->lock, flag);

	aui = _swq_get_aui_by_index(swq, wr_index);

	spin_lock_irqsave(&swq->lock, flag);

	if (!aui) {
		logm_warning(ves, "[VES%d] Aui Null\n", ves->id);
		spin_unlock_irqrestore(&swq->lock, flag);
		return false;
	}

	aui->timestamp = au->timestamp;
	aui->uid = au->uid;
	aui->frame_num = au->frame_num;
	aui->size = au->size;
	aui->start_addr =
			au->start_addr; // save original start address at software queue
	aui->last_nal = ves->config.test_app ? false : au->last_nal;

	aui->au_info[0] = au->type;
	aui->au_info[1] = au->dts;
	aui->au_info[3] = au->end_addr;
	aui->nal_list_ptr = (uint32_t)au->nal_list;

	swq->wr_offset = wr_offset_next;

	spin_unlock_irqrestore(&swq->lock, flag);

	// Check the auib will be overflow.
	if (_swq_num_free(swq) < 2) {
		if (!_swq_extend_buffer(swq)) {
			logm_warning(ves, "[VES%d] Will be Overflow (remain %d)\n", ves->id,
						 _swq_num_free(swq));
			return false;
		}
	}

	_swq_debug_check_frame_num(ves, aui->frame_num);

	return true;
}

bool ves_auib_pop(ves_t *ves, ves_au_t *au)
{
	bool result;

	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return false;
	}

	if (ves->auib.hwq) {
		result = _hwq_pop(ves, au);
	} else {
		result = _swq_pop(ves, au);
	}

	if (result)
		au->uid = ves->auib.uid_counter++;

	return result;
}

void ves_auib_consume_one_au(ves_t *ves)
{
	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return;
	}

	if (ves->auib.hwq)
		_hwq_consume_one_au(ves);
	else
		_swq_consume_one_au(ves->auib.swq);

	wake_up(&ves->auib.wq);
}

unsigned int ves_auib_num_active(ves_t *ves)
{
	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return 0;
	}

	if (ves->auib.hwq)
		return _hwq_num_active(ves->auib.hwq);
	else
		return _swq_num_active(ves->auib.swq);
}

unsigned int ves_auib_num_active_frame(ves_t *ves)
{
	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return 0;
	}

	if (ves->auib.hwq)
		return _hwq_num_active(ves->auib.hwq);
	else
		return _swq_num_active_frame(ves->auib.swq);
}

unsigned int ves_auib_num_free(ves_t *ves)
{
	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return 0;
	}

	if (ves->auib.hwq)
		return _hwq_num_free(ves->auib.hwq);
	else
		return _swq_num_free(ves->auib.swq);
}

unsigned int ves_auib_report_status(ves_t *ves, char *buf, unsigned int len)
{
	int offset = 0;
	unsigned int num_active = 0;

#define SNPRINTF(_buf, _len, _off, _fmt, _args...)                             \
	snprintf((_buf) + (_off), (_len) - (_off), _fmt, ##_args)

	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return 0;
	}

	if (!buf || len == 0) {
		logm_warning(ves, "[VES:%d] buf%p or len%d null\n", ves->id, buf, len);
		return 0;
	}

	if (!ves->auib.hwq && !ves->auib.swq) {
		logm_warning(ves, "[VES%d] hwq and swq null\n", ves->id);
		return 0;
	}

	offset += SNPRINTF(buf, len, offset, "AUIB #%d Status\n", ves->id);
	offset += SNPRINTF(buf, len, offset, "Codec Type:%d, %s\n",
					   ves->config.codec, ves->auib.hwq ? "Live" : "Fileplay");
	num_active = ves_auib_num_active(ves);

	if (ves->auib.hwq) {
		auib_hwq_t *hwq = ves->auib.hwq;
		offset +=
				SNPRINTF(buf, len, offset, "AUIB Base/Size: 0x%08x / 0x%08x\n",
						 hwq->phy_base_addr, hwq->buf_size);
		offset += SNPRINTF(buf, len, offset,
						   "Rd/Wr Offset: 0x%08x / 0x%08x (%u aui(s))\n",
						   hwq->rd_offset, hwq->wr_offset, num_active);
	} else {
		auib_swq_t *swq = ves->auib.swq;
		unsigned int capa_aui = swq->buf_size / sizeof(sw_auib_t) - 1;
		unsigned int num_active_frame = _swq_num_active_frame(swq);
		unsigned int num_free = _swq_num_free(swq);

		offset += SNPRINTF(buf, len, offset,
						   "Rd/Wr Offset: 0x%08x / 0x%08x (%u aui(s))\n",
						   swq->rd_offset, swq->wr_offset, num_active);
		offset += SNPRINTF(buf, len, offset,
						   "AUI Count:%u%u (frame:%u), "
						   "Remain:%d Peak:%d\n",
						   num_active, capa_aui, num_active_frame, num_free,
						   swq->max_peak_num);
		offset += SNPRINTF(
				buf, len, offset,
				"AUIB Buffer List: %u block(s) / Block Size:0x%x(%u)\n",
				swq->area_count, swq->unit_area, swq->unit_area);
	}

	buf[offset] = '\0';
	offset++;

	return offset;
}
