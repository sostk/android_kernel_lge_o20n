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
 *   File Inclusions
 *---------------------------------------------------------------------------------------*/
#include <linux/list.h>
#include <linux/slab.h>
#include <linux/kernel.h>
#include <linux/workqueue.h>
#include <linux/mutex.h>
#include <linux/spinlock.h>
#include <linux/version.h>
#include <asm/uaccess.h> // copy_from_user
#include <asm/div64.h> // do_div
#include <linux/delay.h>
#include <linux/interrupt.h>
#include <linux/random.h>
#ifdef __XTENSA__
#include <linux/pci.h>
#include <linux/dma-mapping.h>
#endif

#include "include/vdec_kapi.h"
#include "ves/ves.h"
#include "ves/ves_cpb.h"
#include "ves/ves_auib.h"
#include "hal/top_rc.h"
#include "hal/vdec_base.h"
#include "hal/byte_search.h"
#include "hal/hma.h"

#include "log.h"

/*----------------------------------------------------------------------------------------
 *   Constant Definitions
 *---------------------------------------------------------------------------------------*/
#define VDEC_SPEED_MAX 16
#define PIC_DETECT_CHECK_TIME 3000
#define MAX_AUIB_OVERFLOW_PRINT_COUNT 5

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
logm_define(ves, log_level_noti);

/*----------------------------------------------------------------------------------------
 *   Static Function Prototypes Declarations
 *---------------------------------------------------------------------------------------*/
static void _pic_detected_workfunc(struct work_struct *data);
static void _buf_afull_workfunc(struct work_struct *data);

DECLARE_WORK(_pic_detected_work, _pic_detected_workfunc);
DECLARE_WORK(_buf_afull_work, _buf_afull_workfunc);
/*----------------------------------------------------------------------------------------
 *   Static Variables
 *---------------------------------------------------------------------------------------*/
static DEFINE_MUTEX(ves_lock);

DEFINE_MUTEX(ves_list_lock);
LIST_HEAD(ves_list);

static struct workqueue_struct *vdec_wq;

unsigned int work_func_param;
unsigned int buf_afull_work_func_param;

static DEFINE_SPINLOCK(work_func_param_lock);
static DEFINE_SPINLOCK(buf_afull_work_func_param_lock);

static int ves_error_injection_bit = 0;
module_param(ves_error_injection_bit, int, 0644);
static int ves_error_injection_bit_probability = 10;
module_param(ves_error_injection_bit_probability, int, 0644);

static int ves_error_injection_byte = 0;
module_param(ves_error_injection_byte, int, 0644);
static int ves_error_injection_byte_probability = 20;
module_param(ves_error_injection_byte_probability, int, 0644);

static int ves_wrap_input_handle_in_svp = 0;
module_param(ves_wrap_input_handle_in_svp, int, 0644);

static DECLARE_BITMAP(ves_ids, VES_ID_MAX);
static DEFINE_MUTEX(ves_ids_lock);

static int _get_ves_id(void)
{
	int id = 0;

	mutex_lock(&ves_ids_lock);
	id = find_first_zero_bit(ves_ids, VES_ID_MAX);
	if (id == VES_ID_MAX) {
		logm_warning(ves, "ids are all in used\n");
		mutex_unlock(&ves_ids_lock);
		return -1;
	}
	set_bit(id, ves_ids);
	mutex_unlock(&ves_ids_lock);

	return id;
}

static void _return_ves_id(unsigned int id)
{
	mutex_lock(&ves_ids_lock);
	clear_bit(id, ves_ids);
	mutex_unlock(&ves_ids_lock);
}

static PDEC_CODEC_T _convert_pdec_codec_type(LX_VDEC_CODEC_T codec)
{
	switch (codec) {
	case LX_VDEC_CODEC_H264_HP:
	case LX_VDEC_CODEC_H264_MVC:
		return PDEC_CODEC_H264;
	case LX_VDEC_CODEC_VC1_RCV_V1: /* fall-through */
	case LX_VDEC_CODEC_VC1_RCV_V2: /* fall-through */
	case LX_VDEC_CODEC_VC1_ES:
		return PDEC_CODEC_VC1;
	case LX_VDEC_CODEC_MPEG2_HP:
		return PDEC_CODEC_MPEG2;
	case LX_VDEC_CODEC_MPEG4_ASP: /* fall-through */
	case LX_VDEC_CODEC_H263_SORENSON: /* fall-through */
	case LX_VDEC_CODEC_XVID: /* fall-through */
	case LX_VDEC_CODEC_DIVX4: /* fall-through */
	case LX_VDEC_CODEC_DIVX5:
		return PDEC_CODEC_MPEG4;
	case LX_VDEC_CODEC_AVS:
		return PDEC_CODEC_AVS;
	case LX_VDEC_CODEC_HEVC:
		return PDEC_CODEC_HEVC;
	case LX_VDEC_CODEC_AVS2:
		return PDEC_CODEC_AVS2;
	default:
		return PDEC_CODEC_INVALID;
	}
}

static ves_t *_get_ves_by_src_bit_mask(unsigned int *src_bit_mask)
{
	ves_t *ves = NULL;
	struct list_head *now;

	mutex_lock(&ves_list_lock);

	list_for_each (now, &ves_list) {
		ves = list_entry(now, ves_t, list);
		if ((1 << ves->src) & *src_bit_mask)
			break;
	}

	*src_bit_mask &= ~(1 << ves->src);

	mutex_unlock(&ves_list_lock);

	return ves;
}

static void _pic_detected_workfunc(struct work_struct *data)
{
	unsigned int ves_src_bit_mask;
	unsigned long flag;

	spin_lock_irqsave(&work_func_param_lock, flag);
	ves_src_bit_mask = work_func_param;
	work_func_param = 0x0;
	spin_unlock_irqrestore(&work_func_param_lock, flag);

	mutex_lock(&ves_lock);

	while (ves_src_bit_mask) {
		ves_t *ves = _get_ves_by_src_bit_mask(&ves_src_bit_mask);
		if (!ves) {
			logm_warning(ves, "ves is null\n");
			break;
		}

		if (ves->debug.detected_count_irq < 3) {
			logm_info(ves, "[VES%d] PIC Detected %d\n", ves->id,
					  ves->debug.detected_count_irq);
			ves->debug.detected_count_irq++;
		}

		ves_update_pic(ves, 0, NULL, NULL, 0, -1, false, false, NULL);
	}

	mutex_unlock(&ves_lock);
}

static void _pic_detected_isr(VES_SRC src)
{
	unsigned long flag;

	spin_lock_irqsave(&work_func_param_lock, flag);
	work_func_param |= (1 << src);
	spin_unlock_irqrestore(&work_func_param_lock, flag);
	queue_work(vdec_wq, &_pic_detected_work);
}

static void _buf_afull_workfunc(struct work_struct *data)
{
	unsigned int ves_src_bit_mask;
	unsigned long flag;

	spin_lock_irqsave(&buf_afull_work_func_param_lock, flag);
	ves_src_bit_mask = buf_afull_work_func_param;
	buf_afull_work_func_param = 0x0;
	spin_unlock_irqrestore(&buf_afull_work_func_param_lock, flag);

	mutex_lock(&ves_lock);

	while (ves_src_bit_mask) {
		ves_t *ves = _get_ves_by_src_bit_mask(&ves_src_bit_mask);
		if (!ves) {
			logm_warning(ves, "ves is null\n");
			break;
		}

		if (ves->src == VES_SRC_PDEC0) {
			ves_cpb_update_wptr(ves, pdec_cpb_get_wptr(VES_SRC_PDEC0));

			logm_warning(
					ves,
					"[VES%d][PDEC%d]CPB Almost Full - Buffer Level:%d, Status:%d, AUIB:%d \n",
					ves->id, VES_SRC_PDEC0,
					pdec_cpb_get_buf_level(VES_SRC_PDEC0),
					pdec_cpb_get_buf_status(VES_SRC_PDEC0),
					ves_auib_num_active(ves));

			if (ves->buffer_updated)
				ves->buffer_updated(ves->buffer_updated_arg,
									VES_CPB_ALMOST_FULL);
		} else if (ves->src == VES_SRC_PDEC1) {
			ves_cpb_update_wptr(ves, pdec_cpb_get_wptr(VES_SRC_PDEC1));

			logm_warning(
					ves,
					"[VES%d][PDEC%d]CPB Almost Full - Buffer Level:%d, Status:%d, AUIB:%d \n",
					ves->id, VES_SRC_PDEC1,
					pdec_cpb_get_buf_level(VES_SRC_PDEC1),
					pdec_cpb_get_buf_status(VES_SRC_PDEC1),
					ves_auib_num_active(ves));

			if (ves->buffer_updated)
				ves->buffer_updated(ves->buffer_updated_arg,
									VES_CPB_ALMOST_FULL);
		} else
			logm_warning(ves, "[VES%d] wrong src:%d\n", ves->id, ves->src);
	}

	mutex_unlock(&ves_lock);
}

static void _buf_status_changed_isr(void)
{
	unsigned int buf_int_reason = TOP_HAL_GetBufIntrStatus();
	unsigned long flag;

	// handle pdec isr
	if (buf_int_reason & (1 << PDEC0_CPB_ALMOST_FULL)) {
		pdec_cpb_almost_full(VES_SRC_PDEC0);
		spin_lock_irqsave(&buf_afull_work_func_param_lock, flag);
		buf_afull_work_func_param |= (1 << VES_SRC_PDEC0);
		spin_unlock_irqrestore(&buf_afull_work_func_param_lock, flag);
		queue_work(vdec_wq, &_buf_afull_work);
	}
	if (buf_int_reason & (1 << PDEC0_CPB_ALMOST_EMPTY)) {
		pdec_cpb_almost_empty(VES_SRC_PDEC0);
	}
	if (buf_int_reason & (1 << PDEC0_AUB_ALMOST_FULL)) {
		pdec_auib_almost_full(VES_SRC_PDEC0);
	}
	if (buf_int_reason & (1 << PDEC0_AUB_ALMOST_EMPTY)) {
		pdec_auib_almost_empty(VES_SRC_PDEC0);
	}
	if (buf_int_reason & (1 << PDEC1_CPB_ALMOST_FULL)) {
		pdec_cpb_almost_full(VES_SRC_PDEC1);
		spin_lock_irqsave(&buf_afull_work_func_param_lock, flag);
		buf_afull_work_func_param |= (1 << VES_SRC_PDEC1);
		spin_unlock_irqrestore(&buf_afull_work_func_param_lock, flag);
		queue_work(vdec_wq, &_buf_afull_work);
	}
	if (buf_int_reason & (1 << PDEC1_CPB_ALMOST_EMPTY)) {
		pdec_cpb_almost_empty(VES_SRC_PDEC1);
	}
	if (buf_int_reason & (1 << PDEC1_AUB_ALMOST_FULL)) {
		pdec_auib_almost_full(VES_SRC_PDEC1);
	}
	if (buf_int_reason & (1 << PDEC1_AUB_ALMOST_EMPTY)) {
		pdec_auib_almost_empty(VES_SRC_PDEC1);
	}

	return;
}

static irqreturn_t _ves_isr(int irq, void *dev_id)
{
	irqreturn_t ret = IRQ_NONE;
	unsigned int int_reason = 0;

	int_reason = TOP_HAL_GetIntrStatus();
	if (int_reason & (1 << BUFFER_STATUS)) {
		_buf_status_changed_isr();
		TOP_HAL_ClearIntrMsk(1 << BUFFER_STATUS);

		ret = IRQ_HANDLED;
	}

	// pdec au detect
	if (int_reason & (1 << PDEC0_AU_DETECT)) {
		_pic_detected_isr(VES_SRC_PDEC0);
		TOP_HAL_ClearIntrMsk(1 << PDEC0_AU_DETECT);

		ret = IRQ_HANDLED;
	}
	if (int_reason & (1 << PDEC1_AU_DETECT)) {
		_pic_detected_isr(VES_SRC_PDEC1);
		TOP_HAL_ClearIntrMsk(1 << PDEC1_AU_DETECT);

		ret = IRQ_HANDLED;
	}
	if (int_reason & (1 << PDEC_SRST_DONE)) {
		logm_noti(ves, "PDEC_SRST_DONE\n");
		TOP_HAL_ClearIntrMsk(1 << PDEC_SRST_DONE);
		ret = IRQ_HANDLED;
	}

	return ret;
}

static void _pdec_hw_reset(ves_t *ves)
{
	if (ves->src >= VES_SRC_TVP) {
		logm_warning(ves, "[VES%d] no pdec src\n", ves->id);
		return;
	}
	if (ves->state < VES_READY) {
		logm_warning(ves, "[VES%d] state:%d\n", ves->id, ves->state);
		return;
	}

	logm_info(ves, "[VES%d] Codec:%d PDEC:%d \n", ves->id, ves->config.codec,
			  ves->src);

	if (TOP_HAL_IsIntrEnable(PDEC0_AU_DETECT + ves->src)) {
		TOP_HAL_DisableIntr(PDEC0_AU_DETECT + ves->src);
		TOP_HAL_ClearIntr(PDEC0_AU_DETECT + ves->src);
	}

	TOP_HAL_DisablePdecInput(ves->src);
	pdec_disable(ves->src);

	ves_auib_reset(ves);
	ves_cpb_reset(ves);
	pdec_reset(ves->src);

	pdec_enable(ves->src);
	pdec_set_codec(ves->src, ves->pdec_codec);

	TOP_HAL_EnablePdecInput(ves->src);
	//                             pdec ch, te ch
	TOP_HAL_SetPdecInputSelection(ves->src, ves->src);

	TOP_HAL_ClearIntr(PDEC0_AU_DETECT + ves->src);
	TOP_HAL_EnableIntr(PDEC0_AU_DETECT + ves->src);
	TOP_HAL_EnableIntr(BUFFER_STATUS);
	TOP_HAL_EnableTeAckIntr();
}

static bool _get_au_from_pdec(ves_t *ves)
{
	pdec_aui_t pdec_au = { 0 };

	while (1) {
		void *aui_virt_addr = NULL;
		unsigned int stc;
		int diff;

		aui_virt_addr = pdec_get_latest_decoded_aui(ves->src, &pdec_au);
		if (!aui_virt_addr)
			break;

		stc = pdec_get_stc(ves->src);
		diff = ((int)pdec_au.pts - (int)stc) / 90;
		// for debug logging
		if (ves->debug.detected_count == 0) {
			logm_noti(ves, "[VES%d] first input detected (stc - pts: %d ms)\n",
					  ves->id, diff);
			ves->debug.start_clock = sched_clock();
		} else if (ves->debug.no_input) {
			logm_noti(
					ves,
					"[VES%d] first input detected from no_input (stc - pts: %d ms)\n",
					ves->id, diff);
			ves->debug.no_input = false;
		}

		if (logm_enabled(ves, log_level_info)) {
			char *cpb_virt_addr = ves_cpb_get_voffset(ves, pdec_au.start_addr);
			if (cpb_virt_addr) {
				logm_info(
						ves,
						"[VES%d] AU Detected - Type:%d, DTS:%9u, PTS:%9u, STC:%9u(%dms), "
						"StcDis:%d, Remained:%8x, Start:0x%x Counted:%d 4Byte:%02x %02x %02x %02x \n",
						ves->id, pdec_au.type, pdec_au.dts, pdec_au.pts, stc,
						diff, pdec_au.stc_discontinuity,
						ves_cpb_get_remained_buffer(ves), pdec_au.start_addr,
						ves->debug.detected_count, cpb_virt_addr[0],
						cpb_virt_addr[1], cpb_virt_addr[2], cpb_virt_addr[3]);
			}
		}

		if (pdec_au.type == AU_SEQUENCE_HEADER) {
			unsigned long long cur_time;
			unsigned long long time_diff;
			cur_time = sched_clock();
			/* skip for first header detection */
			if (ves->debug.header_detected_count != 0) {
				time_diff = cur_time - ves->debug.header_detected_clock;
				do_div(time_diff, 1000);
				logm_user(ves, 1, "[VES%d] Header Duration:%6lldus (%d-th) \n",
						  ves->id, time_diff, ves->debug.header_detected_count);
			}
			ves->debug.header_detected_clock = cur_time;
			ves->debug.header_detected_count++;
		}

		ves_cpb_update_wptr(ves, pdec_cpb_get_wptr(ves->src));
		ves_auib_update_wptr(ves, pdec_auib_get_wptr(ves->src));
		ves->debug.detected_count++;
	}

	return true;
}

static bool _convert_to_bytestream(ves_t *ves, VES_AU_TYPE au_type,
								   cpb_mem_buf_t *phys_buf,
								   unsigned int frame_num,
								   unsigned long long timestamp)
{
	uint32_t write_phy_addr;
	uint32_t write_phy_addr_end;
	ves_au_t ves_au = { 0 };
	unsigned int buf_length;
	int offset;
	const uint32_t cpb_end_addr = ves->cpb.base + ves->cpb.size;
	uint32_t phys;
	unsigned int size;
	char *cur;
	char *p;
	int remain;

	ves_au.type = au_type;
	ves_au.pts = (unsigned int)timestamp;
	ves_au.timestamp = timestamp;
	ves_au.align_512bytes = ves->config.align_512bytes;
	ves_au.frame_num = frame_num;

	write_phy_addr = phys_buf->addr;
	write_phy_addr_end = phys_buf->addr + phys_buf->length;
	buf_length = phys_buf->length;

	if (write_phy_addr == 0x0) {
		logm_warning(ves, "[VES%d] write paddr is null\n", ves->id);
		return false;
	}

	if (write_phy_addr_end >= cpb_end_addr) {
		write_phy_addr_end -= ves->cpb.size;
		logm_info(ves, "[VES%d] CPB Wrapaound case\n", ves->id);
	}

	logm_info(ves,
			  "[VES%d] Pic Updated - Type:%d, TS:%11llu, Start:0x%8x, "
			  "End:0x%8x, Size:%8x, Remained:%8x, Auib:%d counted:%d \n",
			  ves->id, au_type, ves_au.timestamp, write_phy_addr,
			  write_phy_addr_end, buf_length, ves_cpb_get_remained_buffer(ves),
			  ves_auib_num_active(ves), ves->debug.detected_count);

	{
		phys = phys_buf->addr;
		size = phys_buf->length;
		offset = 0;
		remain = size;

		p = (char *)vdec_remap(phys, size);
		cache_sync(p, size, PCI_DMA_FROMDEVICE);
		cur = p;
		while (remain > 4) {
			unsigned int length =
					(unsigned int)((cur[1] << 16) + (cur[2] << 8) + cur[3]) +
					4; // plus a length of start code
			uint32_t au_start_addr;
			uint32_t au_end_addr;

			logm_debug(ves,
					   "[VES%d] DATA length=%8d, remain=%8d %02x%02x%02x%02x"
					   " %02x%02x%02x%02x\n",
					   ves->id, length, remain, cur[0], cur[1], cur[2], cur[3],
					   cur[4], cur[5], cur[6], cur[7]);

			// change to start code (0x00000001)
			// it is assumed length of NAL size field is 4 byte
			cur[0] = 0;
			cur[1] = 0;
			cur[2] = 0;
			cur[3] = 1;

			offset = cur - p;
			if (phys + offset + length > cpb_end_addr) {
				// CPB Wrapaound case
				unsigned int length1;
				au_start_addr = phys + offset;
				vdec_unmap(p);

				length1 = (phys + offset + length) - cpb_end_addr;

				offset = length1;
				size = phys_buf->addr + phys_buf->length - cpb_end_addr;
				phys = ves->cpb.base;

				p = (char *)vdec_remap(phys, size);
				cur = p + offset;
				au_end_addr = phys + length1;
			} else {
				cur += length;

				au_start_addr = phys + offset;
				au_end_addr = au_start_addr + length;
			}
			remain -= length;

			// HEVC Case: feed by nal units
			if (ves->config.codec == LX_VDEC_CODEC_HEVC) {
				ves_au.start_addr = au_start_addr;
				ves_au.end_addr = au_end_addr;
				ves_au.size = length;

				ves_auib_push(ves, &ves_au);
			}
		}

		vdec_unmap(p);
	}

	// H.264 Case: feed by frame units
	if (ves->config.codec != LX_VDEC_CODEC_HEVC) {
		ves_au.start_addr = write_phy_addr;
		ves_au.end_addr = write_phy_addr_end;
		ves_au.size = buf_length;

		ves_auib_push(ves, &ves_au);
	}

	ves->debug.detected_count++;
	ves_cpb_update_wptr(ves, write_phy_addr_end);

	return true;
}

//#define ENABLE_REF
#ifdef ENABLE_REF
static unsigned int _sw_byte_search(unsigned int addr, unsigned int len)
{
	char *byte_stream = (char *)vdec_remap(addr, len);
	char *start = byte_stream;
	char *end = byte_stream + len;
	char *cur = byte_stream;
	unsigned int offset = 0;

	while (cur < end - 2) {
		if (cur[2] > 1)
			cur += 3;
		else if (cur[1])
			cur += 2;
		else if (cur[0] || (cur[2] - 1))
			cur++;
		else {
			offset = cur - start;
			if (cur > start && !cur[-1])
				offset--;
			break;
		}
	}

	vdec_unmap(byte_stream);

	return ((offset == 0) ? 0 : (addr + offset));
}
#endif

static bool _save_dolby_meta(ves_t *ves, ves_au_t *ves_au)
{
	ves_dolby_meta_t *new = NULL;
	void *meta_buf;
	unsigned char *p_metabuf;
	unsigned char *t;
	void *virt_metadata = NULL;
	unsigned int data_type = PREFIX_DV_META;

	new = kcalloc(sizeof(ves_dolby_meta_t), 1, GFP_KERNEL);
	if (!new) {
		logm_error(ves, "[VES%d] kmalloc failed\n", ves->id);
		return false;
	}
	INIT_LIST_HEAD(&new->node);

	meta_buf = kmalloc(ves_au->size + 4 - 2, GFP_KERNEL);
	if (!meta_buf) {
		logm_error(ves, "[VES%d] kmalloc for meta failed\n", ves->id);
		kfree(new);
		return false;
	}

	virt_metadata = ves_cpb_get_voffset(ves, ves_au->start_addr);
	if (!virt_metadata) {
		logm_error(ves, "[VES%d] get virtual meta address failed\n", ves->id);
		kfree(new);
		kfree(meta_buf);
		return false;
	}

	t = (unsigned char *)virt_metadata;
	logm_debug(ves,
			   "[VES%d] meta %x, %d [%02X %02X %02X %02X "
			   "%02X %02X %02X %02X %02X]\n",
			   ves->id, ves_au->start_addr, ves_au->size, (t[0]), t[1], t[2],
			   t[3], t[4], t[5], t[6], t[7], t[8]);

	p_metabuf = (unsigned char *)meta_buf;
	memcpy(p_metabuf, &data_type, 4);
	memcpy(p_metabuf + 4, virt_metadata, 4);
	memcpy(p_metabuf + 8, virt_metadata + 6, ves_au->size - 6);

	new->meta_buf = meta_buf;
	new->size = ves_au->size + 4 - 2;
	new->ts = ves_au->timestamp;

	logm_debug(ves,
			   "[VES%d] meta reported %p %p [%02X %02X %02X %02X "
			   "%02X %02X %02X %02X %02X]\n",
			   ves->id, meta_buf, new->meta_buf, (p_metabuf[0]), p_metabuf[1],
			   p_metabuf[2], p_metabuf[3], p_metabuf[4], p_metabuf[5],
			   p_metabuf[6], p_metabuf[7], p_metabuf[8]);

	logm_debug(
			ves,
			"[VES%d] [ADD] meta info 0x%08x 0x%08x, size 0x%08x, timestamp %lld \n",
			ves->id, ves_au->start_addr, ves_au->end_addr, new->size, new->ts);

	mutex_lock(&ves->dolby_meta_list_lock);
	list_add_tail(&new->node, &ves->dolby_meta_list);
	mutex_unlock(&ves->dolby_meta_list_lock);

	return true;
}

bool ves_save_dolby_meta(ves_t *ves, cpb_mem_buf_t *phys_buf0,
						 cpb_mem_buf_t *phys_buf1, unsigned long long timestamp)
{
	ves_au_t ves_au = {
		0,
	};

	if (!ves->config.dolby_vision)
		return false;

	ves_au.type = VES_AU_META;
	ves_au.timestamp = timestamp;
	ves_au.start_addr = phys_buf0->addr;

	if (phys_buf1->addr == 0x0 || phys_buf1->length == 0) {
		ves_au.end_addr = phys_buf0->addr + phys_buf0->length;
		ves_au.size = phys_buf0->length;
	} else {
		ves_au.end_addr = phys_buf1->addr + phys_buf1->length;
		ves_au.size = phys_buf0->length + phys_buf1->length;
	}

	if (ves_au.start_addr == 0x0) {
		logm_error(ves, "[VES%d] cpb_wr_phy_addr is null\n", ves->id);
		return false;
	}

	return _save_dolby_meta(ves, &ves_au);
}

static void _free_dolby_meta(ves_t *ves)
{
	ves_dolby_meta_t *meta_au = NULL, *n = NULL;

	mutex_lock(&ves->dolby_meta_list_lock);
	list_for_each_entry_safe (meta_au, n, &ves->dolby_meta_list, node) {
		logm_debug(ves, "[VES%d] meta_buf %p, %lld ts\n", ves->id,
				   meta_au->meta_buf, meta_au->ts);
		if (meta_au->meta_buf)
			kfree(meta_au->meta_buf);

		list_del(&meta_au->node);
		kfree(meta_au);
	}
	mutex_unlock(&ves->dolby_meta_list_lock);
}

#define START_CODE_MIN_LENGTH (3)
static bool _split_to_nal(ves_t *ves, VES_AU_TYPE au_type,
						  cpb_mem_buf_t *phys_buf, unsigned int frame_num,
						  unsigned long long timestamp)
{
	ves_au_t ves_au = { 0 };
	uint32_t cur, next;
	unsigned int offset = 0;
	uint32_t start = phys_buf->addr;
	int remain = phys_buf->length;
	bool wraparound_input = false;
	unsigned int length_front;
	unsigned int length_back;
	char *cur_virt_addr;

	ves_au.type = au_type;
	ves_au.pts = (uint32_t)timestamp;
	ves_au.timestamp = timestamp;
	ves_au.align_512bytes = ves->config.align_512bytes;
	ves_au.frame_num = frame_num;

	if (start == 0x0) {
		logm_warning(ves, "[VES%d] au address is null\n", ves->id);
		return false;
	}

	if (ves_wrap_input_handle_in_svp != 0 &&
		start + remain > ves->cpb.base + ves->cpb.size) {
		wraparound_input = true;
	}

	if (wraparound_input) {
		length_front = ves->cpb.base + ves->cpb.size - start;
		length_back = remain - length_front;

		/* copy front */
		memcpy(ves->virt_temp_buf, ves_cpb_get_voffset(ves, start),
			   length_front);
		/* copy back */
		memcpy(ves->virt_temp_buf + length_front, ves->cpb.virt_base,
			   length_back);

		/* cache control */
		cache_sync(ves->virt_temp_buf, remain, PCI_DMA_TODEVICE);

		/* adjust search point */
		start = ves->temp_buf;

		logm_info(ves, "[VES%d] wrap input.. start:%8X len:%6X(f:%6X b:%6X)\n",
				  ves->id, phys_buf->addr, phys_buf->length, length_front,
				  length_back);
	}

	logm_info(ves,
			  "[VES%d] Pic Updated - Type:%d, TS:%11llu, Input:0x%8X+0x%6X, "
			  ",Remained:%8X, Auib:%d counted:%d\n",
			  ves->id, au_type, ves_au.timestamp, phys_buf->addr,
			  phys_buf->length, ves_cpb_get_remained_buffer(ves),
			  ves_auib_num_active(ves), ves->debug.detected_count);

	cur = (uint32_t)hwByteSearch_MPEG_StartCode(start, remain);
	if (cur == 0) {
		logm_warning(ves, "[VES%d] not found valid start code\n", ves->id);
		return false;
	}

	offset = cur - start;
	remain -= offset;

	logm_info(ves, "[VES%d] Cur Start:%8X, Offset:%X, Remain:%X\n", ves->id,
			  cur, offset, remain);

	while (remain > START_CODE_MIN_LENGTH) {
#ifdef ENABLE_REF
		uint32_t sw_ref = _sw_byte_search(cur + START_CODE_MIN_LENGTH,
										  remain - START_CODE_MIN_LENGTH);
#endif
		next = (uint32_t)hwByteSearch_MPEG_StartCode(
				(uint32_t)(cur + START_CODE_MIN_LENGTH),
				remain - START_CODE_MIN_LENGTH);
#ifdef ENABLE_REF
		logm_info(ves, "[VES%d] scan hw:%X sw:%X\n", ves->id, next, sw_ref);
		if (next != sw_ref) {
			int i;
			logm_error(
					ves,
					"[VES%d] result is different addr:%X len:%X hw:%X sw:%X\n",
					ves, cur + START_CODE_MIN_LENGTH,
					remain - START_CODE_MIN_LENGTH, next, sw_ref);
			for (i = 0; i < remain - START_CODE_MIN_LENGTH;) {
				int j;
				char tmp[32 * 3 + 1];
				u8 *remap = (u8 *)vdec_remap(cur + START_CODE_MIN_LENGTH,
											 remain - START_CODE_MIN_LENGTH);
				for (j = 0; j < 32 && i + j < remain - START_CODE_MIN_LENGTH;
					 j++)
					sprintf(tmp + j * 3, "%02X ", remap[i + j]);
				tmp[j * 3] = 0;
				logm_error(ves, "%X: %s\n", cur + START_CODE_MIN_LENGTH + i,
						   tmp);
				i += j;

				vdec_unmap(remap);
			}
		}
#endif
		if (logm_enabled(ves, log_level_info)) {
			char *cur_virt = ves_cpb_get_voffset(ves, cur);
			logm_info(
					ves,
					"[VES%d] first 6bytes of nal:%02x %02x %02x %02x %02x %02x\n",
					ves->id, cur_virt[0], cur_virt[1], cur_virt[2], cur_virt[3],
					cur_virt[4], cur_virt[5]);
		}

		if (ves->config.dolby_vision) {
			cur_virt_addr = ves_cpb_get_voffset(ves, cur);
			/* check dolby meta prefix */
			if (cur_virt_addr[4] == PREFIX_DV_META &&
				cur_virt_addr[5] == 0x01) {
				logm_info(ves, "[VES%d] this is dolby meta nal\n", ves->id);
				ves_au.type = VES_AU_META;
			}
		}

		/* last nal */
		if (next == 0) {
			/* need to compensate wraparound input */
			if (wraparound_input) {
				/* wraparound over */
				if (cur - start > length_front) {
					unsigned int cur_offset;
					cur_offset = cur - start - length_front;
					ves_au.start_addr = ves->cpb.base + cur_offset;
					ves_au.end_addr = ves->cpb.base + length_back;
					ves_au.size = length_back - cur_offset;
				} else {
					unsigned int cur_offset;
					cur_offset = cur - start;
					ves_au.start_addr = phys_buf->addr + cur_offset;
					ves_au.end_addr = ves->cpb.base + length_back;
					ves_au.size = length_front - cur_offset + length_back;
				}
			} else {
				ves_au.start_addr = cur;
				ves_au.end_addr = phys_buf->addr + phys_buf->length;
				ves_au.size = ves_au.end_addr - ves_au.start_addr;
			}
			ves_au.last_nal = true;
			if (ves_au.type == VES_AU_META) {
				_save_dolby_meta(ves, &ves_au);
				logm_info(ves,
						  "[VES%d] save Meta Nal - Start:0x%8X, Size:0x%6X\n",
						  ves->id, ves_au.start_addr, ves_au.size);
			}

			ves_auib_push(ves, &ves_au);
			ves_cpb_update_wptr(ves, ves_au.end_addr);
			logm_info(
					ves,
					"[VES%d] Push Last Nal - Start:0x%8X, Size:0x%6X, type %d\n",
					ves->id, ves_au.start_addr, ves_au.size, ves_au.type);
			break;
		} else {
			/* need to compensate wraparound input */
			if (wraparound_input) {
				/* wrap over */
				if (cur - start > length_front) {
					unsigned int cur_offset, next_offset;
					cur_offset = cur - start - length_front;
					next_offset = next - start - length_front;
					ves_au.start_addr = ves->cpb.base + cur_offset;
					ves_au.end_addr = ves->cpb.base + next_offset;
					ves_au.size = next_offset - cur_offset;
				} else {
					unsigned int cur_offset, next_offset;
					cur_offset = cur - start;
					ves_au.start_addr = phys_buf->addr + cur_offset;
					/* next has two cases - wrap / non-wrap */
					if (next - start >= length_front) {
						next_offset = next - start - length_front;
						ves_au.end_addr = ves->cpb.base + next_offset;
						ves_au.size = length_front - cur_offset + length_back -
									  next_offset;
					} else {
						next_offset = next - start;
						ves_au.end_addr = phys_buf->addr + next_offset;
						ves_au.size = next_offset - cur_offset;
					}
				}
			} else {
				ves_au.start_addr = cur;
				ves_au.end_addr = next;
				ves_au.size = next - cur;
			}
			ves_auib_push(ves, &ves_au);
			ves_cpb_update_wptr(ves, ves_au.end_addr);

			logm_info(
					ves,
					"[VES%d] Push Nal - Start:0x%8X, Size:0x%6X, Remain:%6X\n",
					ves->id, ves_au.start_addr, ves_au.size, remain);

			offset = next - cur;
			remain -= offset;
			cur = next;
		}
	}

	ves->debug.detected_count++;

	return true;
}

static bool _extract_dolby_meta(ves_t *ves, VES_AU_TYPE au_type,
								cpb_mem_buf_t *phys_buf, unsigned int frame_num,
								unsigned long long timestamp)
{
	ves_au_t ves_au = { 0 };
	uint32_t cur, next;
	unsigned int offset = 0;
	uint32_t start = phys_buf->addr;
	int remain = phys_buf->length;
	char *cur_virt_addr;

	ves_au.type = au_type;
	ves_au.pts = (uint32_t)timestamp;
	ves_au.timestamp = timestamp;
	ves_au.align_512bytes = ves->config.align_512bytes;
	ves_au.frame_num = frame_num;

	if (start == 0x0) {
		logm_warning(ves, "[VES%d] au address is null\n", ves->id);
		return false;
	}

	logm_info(ves,
			  "[VES%d] Pic Updated - Type:%d, TS:%11llu, Input:0x%8X+0x%6X, "
			  ",Remained:%8X, Auib:%d counted:%d\n",
			  ves->id, au_type, ves_au.timestamp, phys_buf->addr,
			  phys_buf->length, ves_cpb_get_remained_buffer(ves),
			  ves_auib_num_active(ves), ves->debug.detected_count);

	cur = (uint32_t)hwByteSearch_MPEG_StartCode(start, remain);
	if (cur == 0) {
		logm_warning(ves, "[VES%d] not found valid start code\n", ves->id);
		return false;
	}

	offset = cur - start;
	remain -= offset;

	logm_info(ves, "[VES%d] Cur Start:%8X, Offset:%X, Remain:%X\n", ves->id,
			  cur, offset, remain);

	while (remain > START_CODE_MIN_LENGTH) {
#ifdef ENABLE_REF
		uint32_t sw_ref = _sw_byte_search(cur + START_CODE_MIN_LENGTH,
										  remain - START_CODE_MIN_LENGTH);
#endif
		next = (uint32_t)hwByteSearch_MPEG_StartCode(
				(uint32_t)(cur + START_CODE_MIN_LENGTH),
				remain - START_CODE_MIN_LENGTH);
#ifdef ENABLE_REF
		logm_info(ves, "[VES%d] scan hw:%X sw:%X\n", ves->id, next, sw_ref);
		if (next != sw_ref) {
			int i;
			logm_error(
					ves,
					"[VES%d] result is different addr:%X len:%X hw:%X sw:%X\n",
					ves, cur + START_CODE_MIN_LENGTH,
					remain - START_CODE_MIN_LENGTH, next, sw_ref);
			for (i = 0; i < remain - START_CODE_MIN_LENGTH;) {
				int j;
				char tmp[32 * 3 + 1];
				u8 *remap = (u8 *)vdec_remap(cur + START_CODE_MIN_LENGTH,
											 remain - START_CODE_MIN_LENGTH);
				for (j = 0; j < 32 && i + j < remain - START_CODE_MIN_LENGTH;
					 j++)
					sprintf(tmp + j * 3, "%02X ", remap[i + j]);
				tmp[j * 3] = 0;
				logm_error(ves, "%X: %s\n", cur + START_CODE_MIN_LENGTH + i,
						   tmp);
				i += j;

				vdec_unmap(remap);
			}
		}
#endif
		if (logm_enabled(ves, log_level_info)) {
			char *cur_virt = ves_cpb_get_voffset(ves, cur);
			logm_info(
					ves,
					"[VES%d] first 6bytes of nal:%02x %02x %02x %02x %02x %02x\n",
					ves->id, cur_virt[0], cur_virt[1], cur_virt[2], cur_virt[3],
					cur_virt[4], cur_virt[5]);
		}

		cur_virt_addr = ves_cpb_get_voffset(ves, cur);
		/* check dolby meta prefix */
		if (cur_virt_addr[4] == PREFIX_DV_META && cur_virt_addr[5] == 0x01) {
			logm_info(ves, "[VES%d] this is dolby meta nal\n", ves->id);
			ves_au.type = VES_AU_META;
		}

		/* last nal */
		if (next == 0) {
			if (ves_au.type == VES_AU_META) {
				/* push au before dolby meta nal */
				ves_au.type = au_type;
				ves_au.start_addr = start;
				ves_au.size = ves_au.end_addr - ves_au.start_addr;
				ves_au.last_nal = true;
				ves_auib_push(ves, &ves_au);
				logm_info(ves, "[VES%d] Push AU - Start:0x%8X, Size:0x%6X\n",
						  ves->id, ves_au.start_addr, ves_au.size);

				/* push dolby meta nal */
				ves_au.type = VES_AU_META;
				ves_au.start_addr = cur;
				ves_au.end_addr = phys_buf->addr + phys_buf->length;
				ves_au.size = ves_au.end_addr - ves_au.start_addr;

				_save_dolby_meta(ves, &ves_au);

				logm_info(ves,
						  "[VES%d] save Meta Nal - Start:0x%8X, Size:0x%6X\n",
						  ves->id, ves_au.start_addr, ves_au.size);
			} else {
				ves_au.start_addr = start;
				ves_au.end_addr = phys_buf->addr + phys_buf->length;
				ves_au.size = phys_buf->length;
				ves_auib_push(ves, &ves_au);
				logm_info(ves, "[VES%d] Push AU - Start:0x%8X, Size:0x%6X\n",
						  ves->id, ves_au.start_addr, ves_au.size);
			}
			break;
		} else {
			ves_au.start_addr = cur;
			ves_au.end_addr = next;
			ves_au.size = next - cur;

			logm_info(ves,
					  "[VES%d] Nal - Start:0x%8X, Size:0x%6X, Remain:%6X\n",
					  ves->id, ves_au.start_addr, ves_au.size, remain);

			offset = next - cur;
			remain -= offset;
			cur = next;
		}
	}

	ves->debug.detected_count++;
	ves_cpb_update_wptr(ves, ves_au.end_addr);

	return true;
}

static struct ves_nal_list *save_nal_list(ves_t *ves, unsigned int frame_num,
										  LX_VDEC_ES_DATA_NAL_LIST_T *nal_list)
{
	struct ves_nal_list *new;
	int i;

	new = kcalloc(sizeof(struct ves_nal_list), 1, GFP_KERNEL);
	if (!new) {
		logm_error(ves, "[VES%d] mem alloc failed\n", ves->id);
		return NULL;
	}

	INIT_LIST_HEAD(&new->node);

	new->nal_count = nal_list->nal_count;
	for (i = 0; i < new->nal_count; i++)
		new->nal_size[i] = nal_list->nal_size[i];

	mutex_lock(&ves->nal_list_lock);
	list_add_tail(&new->node, &ves->nal_list_head);

	logm_debug(ves, "[VES%d] new nal_list[%d]: %p\n", ves->id,
			   ves->nal_list_count, new);

	ves->nal_list_count++;

	mutex_unlock(&ves->nal_list_lock);

	return new;
}

static void _free_nal_list(ves_t *ves, struct ves_nal_list *nal_list)
{
	list_del(&nal_list->node);
	ves->nal_list_count--;
	kfree(nal_list);

	logm_debug(ves, "[VES%d] free nal_list[%d]: %p\n", ves->id,
			   ves->nal_list_count, nal_list);
}

static void cleanup_nal_list(ves_t *ves)
{
	struct ves_nal_list *cur, *tmp;

	mutex_lock(&ves->nal_list_lock);

	list_for_each_entry_safe (cur, tmp, &ves->nal_list_head, node) {
		_free_nal_list(ves, cur);
	}

	mutex_unlock(&ves->nal_list_lock);
}

static bool _exist_nal_list(ves_t *ves, struct ves_nal_list *nal_list)
{
	struct ves_nal_list *cur;

	list_for_each_entry (cur, &ves->nal_list_head, node) {
		if (cur == nal_list) {
			return true;
		}
	}

	return false;
}

void ves_free_nal_list(ves_t *ves, struct ves_nal_list *nal_list)
{
	struct ves_nal_list *cur, *tmp;

	mutex_lock(&ves->nal_list_lock);

	if (_exist_nal_list(ves, nal_list)) {
		list_for_each_entry_safe (cur, tmp, &ves->nal_list_head, node) {
			if (cur == nal_list) {
				_free_nal_list(ves, cur);
				break;
			}

			// exceptional case: remove missing item to prevent memory leak
			_free_nal_list(ves, cur);
		}
	}

	mutex_unlock(&ves->nal_list_lock);
}

static bool _get_au_from_mem(ves_t *ves, VES_AU_TYPE au_type,
							 cpb_mem_buf_t *phys_buf0, cpb_mem_buf_t *phys_buf1,
							 unsigned int frame_num,
							 unsigned long long timestamp, bool last_nal,
							 bool need_split,
							 LX_VDEC_ES_DATA_NAL_LIST_T *nal_list)
{
	uint32_t cpb_wr_phy_addr = 0x0;
	uint32_t cpb_wr_phy_addr_end = 0x0;
	ves_au_t ves_au = {
		0,
	};
	unsigned int length;

	// for debug logging
	if (ves->debug.detected_count == 0) {
		logm_info(ves, "[VES%d] Start UpdatePicture\n", ves->id);
	}

	ves_au.type = au_type;
	ves_au.pts = (uint32_t)timestamp;
	ves_au.timestamp = timestamp;
	ves_au.frame_num = frame_num;
	ves_au.last_nal = last_nal;

	if (nal_list) {
		ves_au.nal_list = save_nal_list(ves, frame_num, nal_list);

		if (!ves_au.nal_list) {
			return false;
		}
	}

	if (au_type != VES_AU_EOS) {
		if (ves->config.codec == LX_VDEC_CODEC_HEVC &&
			!ves->config.non_byte_stream && need_split &&
			(vdec_chip() >= VDEC_CHIP_E60)) {
			return _split_to_nal(ves, au_type, phys_buf0, frame_num, timestamp);
		} else if (ves->config.codec == LX_VDEC_CODEC_H264_HP &&
				   ves->src != VES_SRC_TVP && ves->config.dolby_vision &&
				   need_split && (vdec_chip() >= VDEC_CHIP_E60)) {
			return _extract_dolby_meta(ves, au_type, phys_buf0, frame_num,
									   timestamp);
		}

		/* non-hevc or hevc non byte stream will pass through */

		if (ves->src == VES_SRC_TVP) // tvp
		{
			if (ves->config.non_byte_stream) {
				return _convert_to_bytestream(ves, au_type, phys_buf0,
											  frame_num, timestamp);
			}

			cpb_wr_phy_addr = phys_buf0->addr;
			cpb_wr_phy_addr_end = phys_buf0->addr + phys_buf0->length;
			if (cpb_wr_phy_addr_end > ves->cpb.base + ves->cpb.size)
				cpb_wr_phy_addr_end -= ves->cpb.size;

			length = phys_buf0->length;
		} else if (phys_buf0 != NULL && phys_buf1 != NULL) {
			cpb_wr_phy_addr = phys_buf0->addr;

			if (phys_buf1->addr == 0x0 || phys_buf1->length == 0) {
				cpb_wr_phy_addr_end = phys_buf0->addr + phys_buf0->length;
				length = phys_buf0->length;
			} else {
				cpb_wr_phy_addr_end = phys_buf1->addr + phys_buf1->length;
				length = phys_buf0->length + phys_buf1->length;
			}

			if (cpb_wr_phy_addr == 0x0) {
				logm_error(ves, "[VES%d] cpb_wr_phy_addr is null\n", ves->id);
				return false;
			}
		}

		// STEP2: updating cpb information
		ves_cpb_update_wptr(ves, cpb_wr_phy_addr_end);
	}

	// STEP3: updating auib information
	ves_au.start_addr = cpb_wr_phy_addr;
	ves_au.end_addr = cpb_wr_phy_addr_end;
	ves_au.size = length;

	/* metadata is splitted from reformatter in O20 */
	if (au_type == VES_AU_META && ves->config.dolby_vision &&
		(ves->config.codec == LX_VDEC_CODEC_H264_HP ||
		 ves->config.codec == LX_VDEC_CODEC_HEVC))
		_save_dolby_meta(ves, &ves_au);

	if (au_type == VES_AU_HEADER) {
		logm_info(ves, "[VES%d] Received Sequence Header(Size:%d) \n", ves->id,
				  length);
	} else {
		logm_info(ves,
				  "[VES%d] Pic Updated - Type:%d, TS:%11llu, Start:0x%8x, "
				  "End:0x%8x, Size:%8x, Remained:%8x, Auib:%d counted:%d \n",
				  ves->id, au_type, ves_au.timestamp, ves_au.start_addr,
				  ves_au.end_addr, ves_au.size,
				  ves_cpb_get_remained_buffer(ves), ves_auib_num_active(ves),
				  ves->debug.detected_count);
	}

	ves_auib_push(ves, &ves_au);
	ves->debug.detected_count++;

	return true;
}

static void _inject_error_data(ves_t *ves, int amount, const int probability,
							   int bit_toggle)
{
	static int probability_count = -1;
	static int probability_index = -1;

	if (amount > 0 && probability > 0) {
		if (probability_count == -1 || probability_count >= probability) {
			probability_count = 0;
			probability_index = get_random_int() % probability;
		}

		if (probability_index != -1 && probability_count == probability_index) {
			ves_au_t au;
			int multiple;
			int i;

			if (!ves_auib_get_au_info_head(ves, &au))
				return;

			if (amount > au.size)
				amount = au.size;

			if (amount > 1)
				multiple = get_random_int() % amount + 1;
			else
				multiple = amount;

			logm_debug(ves,
					   "[VES%d] Try error injection"
					   "AU:%08x~%08x(%08x), ERROR:%d %s(s)\n",
					   ves->id, au.start_addr, au.end_addr, au.size, multiple,
					   bit_toggle ? "bit" : "byte");

			// for multiple error injection
			for (i = 0; i < multiple; i++) {
				uint8_t *data = NULL;
				int index = get_random_int() % au.size;
				void *st_virt = ves_cpb_get_voffset(ves, au.start_addr);
				uint32_t cpb_base = ves->cpb.base;
				void *cpb_virt = ves->cpb.virt_base;

				if (au.start_addr < au.end_addr) {
					data = st_virt;
				} else {
					int first_size;

					first_size = au.size - (au.end_addr - cpb_base);
					if (index < first_size) {
						data = st_virt;
					} else {
						data = cpb_virt;
						index = index - first_size;
					}
				}

				if (bit_toggle) {
					// toggle random bit
					UINT32 mask = (1 << (get_random_int() % 8));
					data[index] ^= mask;
				} else
					data[index] = (uint8_t)get_random_int();
			}
		}
		probability_count++;
	}
}

static void _inject_error(ves_t *ves)
{
	if (ves_error_injection_byte > 0 &&
		ves_error_injection_byte_probability > 0) {
		// byte error injection
		_inject_error_data(ves, ves_error_injection_byte,
						   ves_error_injection_byte_probability, 0);
	}

	if (ves_error_injection_bit > 0 &&
		ves_error_injection_bit_probability > 0) {
		// bit error injection
		_inject_error_data(ves, ves_error_injection_bit,
						   ves_error_injection_bit_probability, 1);
	}
}

static void _pic_not_detected(unsigned long data)
{
	ves_t *ves = (ves_t *)data;
	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return;
	}

	logm_noti(ves, "[VES%d] no input for 3 seconds\n", ves->id);
	ves->debug.no_input = true;
}

static void _pic_detect_check_start(ves_t *ves)
{
	unsigned long ticks = msecs_to_jiffies(PIC_DETECT_CHECK_TIME);
	del_timer(&ves->debug.picdetect_timer);
	mod_timer(&ves->debug.picdetect_timer, get_jiffies_64() + ticks);
}

static void _clean_instance(ves_t *ves)
{
	_return_ves_id(ves->id);
	kfree(ves);
	ves = NULL;
}

static void _update_ts_gap_average(ves_t *ves, VES_AU_TYPE au_type,
								   unsigned long long timestamp)
{
	if (au_type != VES_AU_DATA || ves->not_ascending_ts)
		return;

	if (ves->data_arrived_count != 0) {
		if (timestamp > ves->timestamp_prev) {
			unsigned long long tmp;
			ves->accumulated_ts_gap += timestamp - ves->timestamp_prev;
			tmp = ves->accumulated_ts_gap;
			do_div(tmp, ves->data_arrived_count);
			ves->ts_gap_average_in_nano_tick = (unsigned int)tmp;
		} else {
			ves->not_ascending_ts = true;
			ves->ts_gap_average_in_nano_tick = 0;
		}
		logm_debug(
				ves,
				"[VES%d] ts gap average: %d ts:%lld prev:%lld count:%d not_ascending:%d\n",
				ves->id, ves->ts_gap_average_in_nano_tick, timestamp,
				ves->timestamp_prev, ves->data_arrived_count,
				ves->not_ascending_ts);
	}

	ves->timestamp_prev = timestamp;
	ves->data_arrived_count++;
}

void ves_init(void)
{
	unsigned int i;
	unsigned long flags;

#if defined(CONFIG_VDEC_ON_FPGA)
	flags = IRQF_SHARED | IRQF_TRIGGER_HIGH;
#else
	flags = IRQF_SHARED;
#endif

	vdec_wq = alloc_workqueue("ves_events",
#ifdef __XTENSA__
							  0,
#else
							  WQ_HIGHPRI,
#endif
							  0);
	BUG_ON(!vdec_wq);

	if (request_irq(VDEC_IRQ_NUM_PDEC, _ves_isr, flags, "ves",
					(void *)0xdecdec))
		logm_error(ves, "[VES] request_irq failed\n");
	else
		logm_info(ves, "[VES] request_irq success\n");

	for (i = 0; i < NUM_OF_PDEC_HW; i++) {
		TOP_HAL_DisablePdecInput(i);
		pdec_disable(i);
	}
}

ves_t *ves_open(VES_SRC src, LX_VDEC_CODEC_T codec, uint32_t cpb_addr,
				unsigned int cpb_size, ves_event_t updated, void *updated_arg)
{
	ves_t *ves = NULL;

	mutex_lock(&ves_lock);

	ves = (ves_t *)kzalloc(sizeof(ves_t), GFP_KERNEL);
	if (!ves) {
		logm_warning(ves, "instance alloc failed\n");
		goto end;
	}

	ves->id = _get_ves_id();
	if (ves->id < 0) {
		logm_warning(ves, "no available id\n");
		_clean_instance(ves);
		goto end;
	}
	ves->state = VES_READY;
	ves->src = src;
	ves->pdec_codec = _convert_pdec_codec_type(codec);
	ves->config.codec = codec;
	ves->buffer_updated = updated;
	ves->buffer_updated_arg = updated_arg;

	if (src == VES_SRC_TVP) {
		logm_info(ves, "[VES%d] Trust Video Path\n", ves->id);
		ves->tvp = true;
	} else if (src <= VES_SRC_PDEC1) {
		logm_info(ves, "[VES%d] Use Hw Path\n", ves->id);
		ves->config.align_512bytes = ves->hw_path = true;
	}

	logm_noti(ves, "[VES%d] src:%d codec:%d CPB base:0x%8X size:0x%6X\n",
			  ves->id, src, codec, cpb_addr, cpb_size);

	if (!ves_auib_open(ves)) {
		_clean_instance(ves);
		goto end;
	}

	ves->cpb.base = cpb_addr;
	ves->cpb.size = cpb_size;

	if (!ves_cpb_open(ves)) {
		ves_auib_close(ves);
		_clean_instance(ves);
		goto end;
	}

	setup_timer(&ves->debug.picdetect_timer, _pic_not_detected,
				(unsigned long)ves);

	if (ves->hw_path) {
		_pdec_hw_reset(ves);
	}

	if ((ves->src >= VES_SRC_TVP) &&
		((ves->config.codec == LX_VDEC_CODEC_HEVC) ||
		 (ves->config.codec == LX_VDEC_CODEC_H264_HP))) {
		INIT_LIST_HEAD(&ves->dolby_meta_list);
		mutex_init(&ves->dolby_meta_list_lock);
	}

	INIT_LIST_HEAD(&ves->nal_list_head);
	mutex_init(&ves->nal_list_lock);

	mutex_lock(&ves_list_lock);
	list_add(&ves->list, &ves_list);
	mutex_unlock(&ves_list_lock);

end:
	mutex_unlock(&ves_lock);

	return ves;
}

void ves_close(ves_t *ves)
{
	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return;
	}

	mutex_lock(&ves_lock);

	if ((ves->src >= VES_SRC_TVP) &&
		((ves->config.codec == LX_VDEC_CODEC_HEVC) ||
		 (ves->config.codec == LX_VDEC_CODEC_H264_HP))) {
		_free_dolby_meta(ves);
	}

	cleanup_nal_list(ves);

	mutex_lock(&ves_list_lock);
	list_del(&ves->list);
	mutex_unlock(&ves_list_lock);

	if (ves->hw_path) {
		pdec_enable_store_on_vps_sps(ves->src);
		TOP_HAL_DisableTeAckIntr();
		TOP_HAL_DisableIntr(PDEC0_AU_DETECT + ves->src);
		TOP_HAL_ClearIntr(PDEC0_AU_DETECT + ves->src);
		TOP_HAL_DisablePdecInput(ves->src);
		pdec_disable(ves->src);
	} else if (ves_wrap_input_handle_in_svp != 0 && ves->tvp &&
			   !ves->config.non_byte_stream) {
		if (ves->virt_temp_buf)
			vdec_unmap(ves->virt_temp_buf);
		if (ves->temp_buf)
			vdec_free_pool("vpb", ves->temp_buf);
	}

	ves->state = VES_NULL;

	ves_auib_close(ves);
	ves_cpb_close(ves);

	logm_noti(ves, "[VES%d] closed\n", ves->id);

	_clean_instance(ves);

	mutex_unlock(&ves_lock);
}

void ves_suspend(void)
{
	ves_t *ves;
	struct list_head *now;
	mutex_lock(&ves_lock);
	mutex_lock(&ves_list_lock);

	list_for_each (now, &ves_list) {
		ves = list_entry(now, ves_t, list);
		if (ves->state == VES_NULL)
			continue;

		if (ves->state == VES_PLAY) {
			/* it is abnormal call sequence */
			logm_warning(ves, "[VES%d] suspend called while playing\n",
						 ves->id);
			ves->state = VES_SUSPEND;
			if (ves->hw_path) {
				/* disable/clear pdec interrupt */
				TOP_HAL_DisableIntr(PDEC0_AU_DETECT + ves->src);
				TOP_HAL_ClearIntr(PDEC0_AU_DETECT + ves->src);
				/* disable input from sdec */
				TOP_HAL_DisablePdecInput(ves->src);

				/* disable pdec hardware */
				pdec_disable(ves->src);

				/* flush workqueue on suspend */
				flush_workqueue(vdec_wq);
			}
		}
	}

	mutex_unlock(&ves_list_lock);
	mutex_unlock(&ves_lock);
}

void ves_resume(void)
{
	ves_t *ves;
	struct list_head *now;
	mutex_lock(&ves_lock);
	mutex_lock(&ves_list_lock);

	list_for_each (now, &ves_list) {
		ves = list_entry(now, ves_t, list);
		if (ves->state == VES_NULL)
			continue;

		if (ves->state == VES_SUSPEND) {
			logm_warning(ves, "[VES%d] resume called from direct suspend\n",
						 ves->id);
			if (ves->hw_path) {
				/* reset pdec registers */
				ves_auib_reset(ves);
				ves_cpb_reset(ves);
				pdec_reset(ves->src);

				/* set video codec, enable pdec */
				pdec_enable(ves->src);
				pdec_set_codec(ves->src, ves->pdec_codec);
				pdec_cpb_set_buf_alevel(ves->src, 90, 2);
				pdec_auib_set_buf_alevel(ves->src, 80, 1);

				/* enable input from sdec */
				//                             pdec ch, te ch
				TOP_HAL_SetPdecInputSelection(ves->src, ves->src);
				TOP_HAL_EnablePdecInput(ves->src);
				/* enable pdec interrupt */
				TOP_HAL_ClearIntr(PDEC0_AU_DETECT + ves->src);
				TOP_HAL_EnableIntr(PDEC0_AU_DETECT + ves->src);
				TOP_HAL_EnableIntr(BUFFER_STATUS);

				/* init status */
				ves->debug.detected_count = 0;
				ves->debug.detected_count_irq = 0;
			}
			ves->state = VES_PLAY;
		}
	}

	mutex_unlock(&ves_list_lock);
	mutex_unlock(&ves_lock);
}

void ves_reset(ves_t *ves)
{
	mutex_lock(&ves_lock);

	if (!ves) {
		logm_warning(ves, "ves is null\n");
		goto finish;
	}

	logm_noti(ves, "[VES%d] reset, state:%d\n", ves->id, ves->state);

	ves->debug.detected_count = 0;

	if (ves->hw_path)
		_pdec_hw_reset(ves);
	else {
		ves_auib_reset(ves);
		ves_cpb_reset(ves);
	}

finish:
	mutex_unlock(&ves_lock);
}

void ves_start(ves_t *ves)
{
	mutex_lock(&ves_lock);

	if (!ves) {
		logm_warning(ves, "ves is null\n");
		goto finish;
	}

	switch (ves->state) {
	case VES_READY: /* fall-through */
	case VES_PAUSE:
		ves->state = VES_PLAY;

		if (ves->hw_path)
			pdec_enable(ves->src);

		if (ves_wrap_input_handle_in_svp != 0 && ves->tvp &&
			!ves->config.non_byte_stream && !ves->temp_buf) {
			ves->temp_buf =
					vdec_alloc_pool("vpb", 0x500000, 1 << 12, "ves_temp_buf");
			if (ves->temp_buf) {
				ves->virt_temp_buf = vdec_remap(ves->temp_buf, 0x500000);
				if (!ves->virt_temp_buf) {
					logm_warning(ves, "[VES%d] temp buf remap failed\n",
								 ves->id);
					vdec_free_pool("vpb", ves->temp_buf);
				}
			}
		}
		logm_info(ves, "[VES%d] Play\n", ves->id);
		break;
	case VES_PLAY:
		logm_info(ves, "[VES%d] Already Played\n", ves->id);
		break;
	case VES_NULL: /* fall-through */
	default:
		logm_warning(ves, "[VES%d] Current State:%d\n", ves->id, ves->state);
		break;
	}

finish:
	mutex_unlock(&ves_lock);
}

void ves_stop(ves_t *ves)
{
	mutex_lock(&ves_lock);

	if (!ves) {
		logm_warning(ves, "ves is null\n");
		mutex_unlock(&ves_lock);
		return;
	}

	switch (ves->state) {
	case VES_PLAY:
		ves->state = VES_PAUSE;
		if (ves->hw_path) {
			del_timer(&ves->debug.picdetect_timer);
			TOP_HAL_DisableIntr(PDEC0_AU_DETECT + ves->src);
			TOP_HAL_ClearIntr(PDEC0_AU_DETECT + ves->src);
			TOP_HAL_DisablePdecInput(ves->src);
			pdec_disable(ves->src);
			mutex_unlock(&ves_lock);

			flush_workqueue(vdec_wq);
		} else
			mutex_unlock(&ves_lock);
		logm_info(ves, "[VES%d] Pause\n", ves->id);
		break;
	case VES_NULL: /* fall-through */
	case VES_READY: /* fall-through */
	case VES_PAUSE: /* fall-through */
	default:
		logm_warning(ves, "[VES%d] Current State:%d\n", ves->id, ves->state);
		mutex_unlock(&ves_lock);
		break;
	}
}

void ves_flush(ves_t *ves)
{
	mutex_lock(&ves_lock);

	if (!ves) {
		logm_warning(ves, "ves is null\n");
		goto finish;
	}

	logm_info(ves, "[VES%d] state:%d\n", ves->id, ves->state);

	switch (ves->state) {
	case VES_PLAY: /* fall-through */
	case VES_READY: /* fall-through */
	case VES_PAUSE:
		if (ves->hw_path)
			pdec_flush(ves->src);
		ves_auib_flush(ves);
		ves_cpb_flush(ves);

		if ((ves->src >= VES_SRC_TVP) &&
			((ves->config.codec == LX_VDEC_CODEC_HEVC) ||
			 (ves->config.codec == LX_VDEC_CODEC_H264_HP))) {
			_free_dolby_meta(ves);
		}

		cleanup_nal_list(ves);

		ves->debug.detected_count = 0;
		ves->debug.auib_overflow_print_count = 0;

		ves->not_ascending_ts = false;
		ves->data_arrived_count = 0;
		ves->accumulated_ts_gap = 0;
		ves->ts_gap_average_in_nano_tick = 0;
		break;
	case VES_NULL: /* fall-through */
	default:
		logm_warning(ves, "[VES%d] wrong state:%d\n", ves->id, ves->state);
		break;
	}

finish:
	mutex_unlock(&ves_lock);
}

unsigned int ves_alloc_buffer(ves_t *ves, unsigned int size,
							  cpb_mem_buf_t *buf_front, cpb_mem_buf_t *buf_back)
{
	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return 0;
	}

	return ves_cpb_alloc_buffer(ves, size, buf_front, buf_back);
}

bool ves_update_pic(ves_t *ves, VES_AU_TYPE au_type, cpb_mem_buf_t *phys_buf0,
					cpb_mem_buf_t *phys_buf1, unsigned int frame_num,
					unsigned long long timestamp, bool last_nal,
					bool need_split, LX_VDEC_ES_DATA_NAL_LIST_T *nal_list)
{
	bool result = false;

	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return false;
	}

	switch (ves->state) {
	case VES_READY: /* fall-through */
	case VES_PAUSE:
		logm_warning(ves, "[VES%d] wrong state:%d\n", ves->id, ves->state);
		break;
	case VES_PLAY:
		// Check AUIB Overflow
		if (ves_auib_num_free(ves) < 1) {
			if (ves->debug.auib_overflow_print_count <
				MAX_AUIB_OVERFLOW_PRINT_COUNT) {
				logm_warning(ves, "[VES%d] AUIB Overflow %d\n", ves->id,
							 ves->debug.auib_overflow_print_count);
				ves->debug.auib_overflow_print_count++;
			}
			return false;
		}

		// STEP1: get au information
		if (ves->hw_path) {
			result = _get_au_from_pdec(ves);
			_pic_detect_check_start(ves);
		} else {
			_update_ts_gap_average(ves, au_type, timestamp);
			result = _get_au_from_mem(ves, au_type, phys_buf0, phys_buf1,
									  frame_num, timestamp, last_nal,
									  need_split, nal_list);
		}

		if (!result)
			return false;

		_inject_error(ves);

		// STEP4: calling-back for kicking vdc
		if (ves->buffer_updated)
			ves->buffer_updated(ves->buffer_updated_arg, VES_PIC_DETECTED);
		break;
	case VES_NULL: /* fall-through */
	default:
		logm_error(ves, "[VES%d] state:%d\n", ves->id, ves->state);
		break;
	}

	return true;
}

void ves_set_option(ves_t *ves, VES_OPTION option, unsigned int value)
{
	mutex_lock(&ves_lock);

	if (!ves) {
		logm_warning(ves, "ves is null\n");
		goto finish;
	}

	switch (option) {
	case VES_OPTION_NON_BYTESTREAM:
		logm_info(ves, "[VES%d] non_byte_stream:%d\n", ves->id, value);
		ves->config.non_byte_stream = (bool)value;
		break;
	case VES_OPTION_DISABLE_STORE_ON_VPSSPS:
		logm_info(ves, "[VES%d] disable_store_on_vps_sps:%d\n", ves->id, value);
		ves->config.disable_store_on_vps_sps = (bool)value;
		if (ves->config.disable_store_on_vps_sps)
			pdec_disable_store_on_vps_sps(ves->src);
		else
			pdec_enable_store_on_vps_sps(ves->src);
		break;
	case VES_OPTION_DOLBY_VISION:
		logm_info(ves, "[VES%d] dolby vision:%d\n", ves->id, value);
		ves->config.dolby_vision = (bool)value;
		break;
	case VES_OPTION_TEST_APP:
		ves->config.test_app = (bool)value;
		break;
	default:
		logm_warning(ves, "[VES%d] Invalid type of options(%d, %d)\n", ves->id,
					 option, value);
		break;
	}

finish:
	mutex_unlock(&ves_lock);
}

void ves_get_dolby_meta(ves_t *ves, ves_dolby_meta_t *buf)
{
	ves_dolby_meta_t *meta_au = NULL;
	bool found = false;

	/* find meta au by given timestamp */
	mutex_lock(&ves->dolby_meta_list_lock);
	list_for_each_entry (meta_au, &ves->dolby_meta_list, node) {
		logm_debug(ves, "[VES%d] search metata ts %lld in list %lld\n", ves->id,
				   buf->ts, meta_au->ts);
		if (meta_au->ts == buf->ts) {
			logm_debug(ves, "[VES%d] found metata %lld ts\n", ves->id, buf->ts);
			found = true;
			break;
		}
	}
	mutex_unlock(&ves->dolby_meta_list_lock);

	if (found) {
		unsigned char *t;

		if (buf) {
			buf->meta_buf = meta_au->meta_buf;
			buf->size = meta_au->size;

			t = (unsigned char *)meta_au->meta_buf;

			logm_debug(ves,
					   "[VES%d] meta reported %p %p [%02X %02X %02X %02X "
					   "%02X %02X %02X %02X %02X]\n",
					   ves->id, t, meta_au->meta_buf, (t[0]), t[1], t[2], t[3],
					   t[4], t[5], t[6], t[7], t[8]);
		}
	}
}

void ves_remove_dolby_meta(ves_t *ves, unsigned long long ts)
{
	ves_dolby_meta_t *meta_au = NULL;
	bool found = false;

	/* find meta au by given timestamp */
	mutex_lock(&ves->dolby_meta_list_lock);
	list_for_each_entry (meta_au, &ves->dolby_meta_list, node) {
		logm_debug(ves, "[VES%d] search metata ts %lld in list %lld\n", ves->id,
				   ts, meta_au->ts);
		if (meta_au->ts == ts) {
			logm_debug(ves, "[VES%d] found metata %lld ts\n", ves->id, ts);
			found = true;
			list_del(&meta_au->node);
			break;
		}
	}
	mutex_unlock(&ves->dolby_meta_list_lock);

	if (found) {
		if (meta_au->meta_buf)
			kfree(meta_au->meta_buf);

		kfree(meta_au);
	}
}

unsigned int ves_get_ts_gap_average(ves_t *ves)
{
	if (!ves) {
		logm_warning(ves, "ves is null\n");
		return 0;
	}

	return ves->ts_gap_average_in_nano_tick;
}
