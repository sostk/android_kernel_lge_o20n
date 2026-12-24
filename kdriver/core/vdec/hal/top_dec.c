/* ****************************************************************************************
 * SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 * Copyright(c) 1998-2010 by LG Electronics Inc.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License version 2
 * as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details.
 * *****************************************************************************************/

/* 목적: h15/m16의 vdec1/2 top 및 m17의 vdec0/1 top의 dec mode를 제어함으로써
 * g1 / hevc 간 time slice 기능을 제공한다 */

#include <linux/slab.h>

#include "hal/top_dec.h"
#include "hal/vdn_reg.h"
#include "log.h"

typedef struct {
	bool occupied;
	bool waiting;
	user_type user;
	struct mutex handle_lock;
	wait_queue_head_t *wq;
} core_lock_t;

typedef struct {
	unsigned int base_address;

	/* for time slice */
	core_lock_t lock;

	VDN_TOP_REG_T *top_reg;
} vdec_top_info_st;

logm_define(vdec_top_dec, log_level_warning);

/* global structure for vdec1/2 top register control */
static vdec_top_info_st gst_top_dec[NUM_OF_VDEC_BLOCK];

/* Implemantation */

void top_dec_init(void)
{
	int i;
	for (i = 0; i < NUM_OF_VDEC_BLOCK; i++) {
		gst_top_dec[i].base_address = VDEC_BASE_TOP(i);
		mutex_init(&gst_top_dec[i].lock.handle_lock);
		if (gst_top_dec[i].base_address) {
			gst_top_dec[i].top_reg =
					(VDN_TOP_REG_T *)ioremap(gst_top_dec[i].base_address, 0x40);
		}
	}
	logm_noti(vdec_top_dec, "top dec init\n");
}
EXPORT_SYMBOL(top_dec_init);

void top_dec_deinit(void)
{
	int i;
	for (i = 0; i < NUM_OF_VDEC_BLOCK; i++) {
		mutex_destroy(&gst_top_dec[i].lock.handle_lock);
		if (gst_top_dec[i].top_reg) {
			iounmap(gst_top_dec[i].top_reg);
		}
	}
}
EXPORT_SYMBOL(top_dec_deinit);

bool top_dec_get_handle(unsigned int vn, user_type ut, wait_queue_head_t *wq)
{
	bool ret = false;

	if (vn >= NUM_OF_VDEC_BLOCK || ut == initialized) {
		logm_warning(vdec_top_dec, "wrong vdec%d ut%d \n", vn, ut);
		return ret;
	}

	mutex_lock(&gst_top_dec[vn].lock.handle_lock);

	/* check occupancy */
	if (gst_top_dec[vn].lock.occupied && gst_top_dec[vn].lock.user != ut) {
		logm_info(vdec_top_dec,
				  "vdec%d occupied by user%d, user%d get handle failed\n", vn,
				  gst_top_dec[vn].lock.user, ut);
		if (wq) {
			gst_top_dec[vn].lock.waiting = true;
			gst_top_dec[vn].lock.wq = wq;
		}
		goto end;
	}

	logm_trace(vdec_top_dec, "get vdec%d handle by %d \n", vn, ut);
	gst_top_dec[vn].lock.user = ut;
	gst_top_dec[vn].lock.occupied = true;
	ret = true;
end:
	mutex_unlock(&gst_top_dec[vn].lock.handle_lock);
	return ret;
}
EXPORT_SYMBOL(top_dec_get_handle);

void top_dec_free_handle(unsigned int vn, user_type ut)
{
	if (vn >= NUM_OF_VDEC_BLOCK || ut == initialized) {
		logm_warning(vdec_top_dec, "wrong vdec%d ut%d \n", vn, ut);
		return;
	}

	mutex_lock(&gst_top_dec[vn].lock.handle_lock);

	/* free handle when locked user calls or handle is initialized */
	if (gst_top_dec[vn].lock.user == ut ||
		gst_top_dec[vn].lock.user == initialized) {
		logm_trace(vdec_top_dec, "release vdec%d handle by %d \n", vn, ut);
		gst_top_dec[vn].lock.occupied = false;
		if (gst_top_dec[vn].lock.wq && gst_top_dec[vn].lock.waiting) {
			gst_top_dec[vn].lock.waiting = false;
			wake_up(gst_top_dec[vn].lock.wq);
		}
	} else {
		logm_trace(vdec_top_dec, "vdec%d wrong dec:%d tried to release \n", vn,
				   ut);
	}

	mutex_unlock(&gst_top_dec[vn].lock.handle_lock);
}
EXPORT_SYMBOL(top_dec_free_handle);

void top_dec_mode_set(unsigned int vn, user_type ut)
{
	if (vn >= NUM_OF_VDEC_BLOCK || ut == initialized) {
		logm_warning(vdec_top_dec, "wrong vdec%d ut%d \n", vn, ut);
		return;
	}

	if (ut == user_g1)
		gst_top_dec[vn].top_reg->dec_mode.reg_dec_mode = 0;
	else if (ut == user_hevc)
		gst_top_dec[vn].top_reg->dec_mode.reg_dec_mode = 1;
}
EXPORT_SYMBOL(top_dec_mode_set);

void *top_dec_get_any_handle(user_type ut, wait_queue_head_t *wq)
{
	return NULL;
}
EXPORT_SYMBOL(top_dec_get_any_handle);

void top_dec_free_any_handle(user_type ut, void *handle)
{
}
EXPORT_SYMBOL(top_dec_free_any_handle);

void top_dec_enable_interrupt(unsigned int vn)
{
	gst_top_dec[vn].top_reg->mcu_intr_en.reg_mcu_intr_en = 1;
}
EXPORT_SYMBOL(top_dec_enable_interrupt);

void top_dec_disable_interrupt(unsigned int vn)
{
	gst_top_dec[vn].top_reg->mcu_intr_en.reg_mcu_intr_en = 0;
}
EXPORT_SYMBOL(top_dec_disable_interrupt);

void top_dec_clear_interrupt(unsigned int vn)
{
	gst_top_dec[vn].top_reg->mcu_intr_cl.reg_mcu_intr_cl = 1;
}
EXPORT_SYMBOL(top_dec_clear_interrupt);

bool top_dec_get_interrupt_status(unsigned int vn)
{
	return gst_top_dec[vn].top_reg->mcu_intr_st.reg_mcu_intr_st;
}
EXPORT_SYMBOL(top_dec_get_interrupt_status);
