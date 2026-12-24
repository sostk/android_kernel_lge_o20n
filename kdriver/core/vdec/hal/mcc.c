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

/* 목적: vdec hardware에서 제공하는 mc cache기능을 제어한다. */

#include <linux/slab.h> /* kmalloc */

#include "hal/vdec_base.h"
#include "hal/mcc.h"
#include "hal/vdn_reg.h"
#include "log.h"

typedef struct {
	unsigned int num_of_mcc;
	unsigned int base_address;

	VDN_MCC_REG_T **mcc_reg;
} mcc_hal_info_st;

logm_define(vdec_mcc_hal, log_level_warning);

/* global structure for vdec mc cache control */
static mcc_hal_info_st gst_mcc_info[NUM_OF_VDEC_BLOCK];

/* Implemantation */

void mcc_hal_init(void)
{
	int i, j;
	for (i = 0; i < NUM_OF_VDEC_BLOCK; i++) {
		gst_mcc_info[i].num_of_mcc = NUM_OF_MCC_VDEC(i);
		gst_mcc_info[i].base_address = VDEC_BASE_MCC(i);
		if (gst_mcc_info[i].base_address) {
			gst_mcc_info[i].mcc_reg = kmalloc(
					sizeof(VDN_MCC_REG_T *) * gst_mcc_info[i].num_of_mcc,
					GFP_KERNEL);
		} else
			continue;
		if (!gst_mcc_info[i].mcc_reg) {
			logm_error(vdec_mcc_hal,
					   "kmalloc failed for allocating mcc pointer array \n");
			continue;
		}

		for (j = 0; j < gst_mcc_info[i].num_of_mcc; j++) {
			unsigned int offset;
			if (vdec_chip() == VDEC_CHIP_E60 && i > 3)
				offset = 0x100;
			else
				offset = sizeof(VDN_MCC_REG_T);
			gst_mcc_info[i].mcc_reg[j] = (VDN_MCC_REG_T *)ioremap(
					gst_mcc_info[i].base_address + j * offset,
					sizeof(VDN_MCC_REG_T));
		}
	}
}
EXPORT_SYMBOL(mcc_hal_init);

void mcc_hal_deinit(void)
{
	int i, j;
	for (i = 0; i < NUM_OF_VDEC_BLOCK; i++) {
		for (j = 0; j < gst_mcc_info[i].num_of_mcc; j++) {
			if (gst_mcc_info[i].mcc_reg) {
				iounmap((void *)gst_mcc_info[i].mcc_reg +
						j * sizeof(VDN_MCC_REG_T));
			}
		}
		kfree(gst_mcc_info[i].mcc_reg);
	}
}
EXPORT_SYMBOL(mcc_hal_deinit);

bool mcc_hal_set_config(unsigned int vn, user_type ut, bool on)
{
	int i;
	if (vn >= NUM_OF_VDEC_BLOCK) {
		logm_warning(vdec_mcc_hal, "wrong %d core num \n", vn);
		return false;
	}

	for (i = 0; i < gst_mcc_info[vn].num_of_mcc; i++) {
		if (on) {
			gst_mcc_info[vn].mcc_reg[i]->ad_cache_config.reg_cache_bypass = 0;
			gst_mcc_info[vn].mcc_reg[i]->ad_cache_config.reg_cache_on = 1;
		} else {
			gst_mcc_info[vn].mcc_reg[i]->ad_cache_config.reg_cache_bypass = 1;
			gst_mcc_info[vn].mcc_reg[i]->ad_cache_config.reg_cache_on = 1;
		}
	}

	return true;
}
EXPORT_SYMBOL(mcc_hal_set_config);

void mcc_hal_invalidate(unsigned int vn, user_type ut)
{
	int i;
	int count = 0;

	if (vn >= NUM_OF_VDEC_BLOCK) {
		logm_warning(vdec_mcc_hal, "wrong %d core num \n", vn);
		return;
	}

	for (i = 0; i < gst_mcc_info[vn].num_of_mcc; i++) {
		int hit_rate;
		unsigned int cmd_cnt, miss_cnt;
		/* print hit rate */
		if (gst_mcc_info[vn].mcc_reg[i]->ad_cache_cmd_cnt.mon_cmd_cnt)
			hit_rate =
					((gst_mcc_info[vn].mcc_reg[i]->ad_cache_cmd_cnt.mon_cmd_cnt -
					  gst_mcc_info[vn]
							  .mcc_reg[i]
							  ->ad_cache_miss_cnt.mon_miss_cnt) *
					 10000) /
					gst_mcc_info[vn].mcc_reg[i]->ad_cache_cmd_cnt.mon_cmd_cnt;
		else
			hit_rate = 0;
		cmd_cnt = gst_mcc_info[vn].mcc_reg[i]->ad_cache_cmd_cnt.mon_cmd_cnt;
		miss_cnt = gst_mcc_info[vn].mcc_reg[i]->ad_cache_miss_cnt.mon_miss_cnt;
		logm_info(vdec_mcc_hal,
				  "cmd_cnt:%8d miss_cnt:%8d hit_cnt:%8d hitrate:%02d.%02d\n",
				  cmd_cnt, miss_cnt, cmd_cnt - miss_cnt, hit_rate / 100,
				  hit_rate % 100);
		gst_mcc_info[vn].mcc_reg[i]->ad_cache_cnt_clear.reg_cmd_cnt_clear = 1;
		gst_mcc_info[vn].mcc_reg[i]->ad_cache_cnt_clear.reg_miss_cnt_clear = 1;
		/* while invalidation done */
		do {
			gst_mcc_info[vn].mcc_reg[i]->ad_cache_invalidate.reg_inv_way_start =
					1;
			if (gst_mcc_info[vn].mcc_reg[i]->ad_cache_inv_done.mon_inv_done)
				break;
			logm_noti(vdec_mcc_hal, "not immediate cleared core:%d i%d \n", vn,
					  i);
			count++;
		} while (count < 100);
	}
}
EXPORT_SYMBOL(mcc_hal_invalidate);
