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
 *  #MOD# register details. ( used only within kdriver )
 *
 *  author     user name (user_name@lge.com)
 *  version    1.0
 *  date       2010.xx.xx
 *
 */
#ifndef _VDN_REG_H_
#define _VDN_REG_H_

#include "vdec_type_defs.h"

/************   Includes  *******************/

//0x000
typedef struct {
	UINT32
	reg_dec_mode : 1; // [ 0: 0]
} DEC_MODE;

//0x004
typedef struct {
	UINT32
	reg_mcu_intr_en : 1; // [ 0: 0]
} MCU_INTR_EN;

//0x008
typedef struct {
	UINT32
	reg_mcu_intr_st : 1; // [ 0: 0]
} MCU_INTR_ST;

//0x00C
typedef struct {
	UINT32
	reg_mcu_intr_cl : 1; // [ 0: 0]
} MCU_INTR_CL;
//0x010
typedef struct {
	UINT32
	g1_fuse_dec; // [31:0]
} AD_G1_FUSE_DEC;

//0x014
typedef struct {
	UINT32
	g1_fuse_pp; // [31:0]
} AD_G1_FUSE_PP;

//0x018
typedef struct {
	UINT32
	g1_dec_core_amount : 3, // [ 2: 0]
			reserved : 1, // [ 3: 3]
			g1_dec_core_number : 3; // [ 6: 4]
} AD_G1_DEC_CORE;

typedef struct {
	DEC_MODE dec_mode; // 0x00      DEC_MODE           RW
	MCU_INTR_EN mcu_intr_en; // 0x04      AD_MCU_INTR_EN     RW
	MCU_INTR_ST mcu_intr_st; // 0x08      AD_MCU_INTR_ST     RW
	MCU_INTR_CL mcu_intr_cl; // 0x0C      AD_MCU_INTR_CL     RW
	AD_G1_FUSE_DEC ad_g1_fuse_dec; // 0x10      AD_G1_FUSE_DEC     RW
	AD_G1_FUSE_PP ad_g1_fuse_pp; // 0x14      AD_G1_FUSE_PP      RW
	AD_G1_DEC_CORE ad_g1_dec_core; // 0x18      AD_G1_DEC_CORE     RW
} VDN_TOP_REG_T;

// 0x0
typedef struct {
	UINT32
	reg_bnd_chk : 2, // [1:0]
			notused : 22, // [23,2]
			reg_cache_bypass : 1, // [24,24]
			notused2 : 3, // [27,25]
			reg_cache_on : 1; // [28]
} AD_CACHE_CONFIG;

// 0x8
typedef struct {
	UINT32
	reg_inv_way_start : 1; // [0:0]
} AD_CACHE_INVALIDATE;

// 0xC
typedef struct {
	UINT32
	mon_inv_done : 1; // [0:0]
} AD_CACHE_INV_DONE;

// 0x10
typedef struct {
	UINT32
	reg_cmd_cnt_clear : 1, // [0:0]
			notused : 3, // [3:1]
			reg_miss_cnt_clear : 1; // [4:4]
} AD_CACHE_CNT_CLEAR;

// 0x20
typedef struct {
	UINT32
	mon_axi_len_limit_status : 8; // [7:0]
} AD_CACHE_AXI_LL_ST;

// 0x24
typedef struct {
	UINT32
	mon_mcc_top_hz_status : 12; // [11:0]
} AD_CACHE_HZ_ST;

// 0x28
typedef struct {
	UINT32
	reg_mcc_top_hz_ctrl : 2; // [1:0]
} AD_CACHE_HZ_CTRL;

// 0x34
typedef struct {
	UINT32
	mon_cmd_cnt; // [31:0]
} AD_CACHE_CMD_CNT;

// 0x38
typedef struct {
	UINT32
	mon_miss_cnt; // [31:0]
} AD_CACHE_MISS_CNT;

// 0x7C
typedef struct {
	UINT32
	last_modification_date; // [31:0]
} AD_CACHE_LAST_MOD;

// MCC0: BASE+0x1000 MCC1: BASE+0x1080 MCC2: BASE+0x1100
typedef struct {
	AD_CACHE_CONFIG ad_cache_config; // 0x0  RW
	UINT32 __rsvd_00; // 0x4
	AD_CACHE_INVALIDATE ad_cache_invalidate; // 0x8  RW
	AD_CACHE_INV_DONE ad_cache_inv_done; // 0xC  R
	AD_CACHE_CNT_CLEAR ad_cache_cnt_clear; // 0x10 RW
	UINT32 __rsvd_01[3]; // 0x14~0x1C
	AD_CACHE_AXI_LL_ST ad_cache_axi_ll_st; // 0x20 R
	AD_CACHE_HZ_ST ad_cache_hz_st; // 0x24
	AD_CACHE_HZ_CTRL ad_cache_hz_ctrl; // 0x28
	UINT32 __rsvd_02[2]; // 0x2C~0x30
	AD_CACHE_CMD_CNT ad_cache_cmd_cnt; // 0x34
	AD_CACHE_MISS_CNT ad_cache_miss_cnt; // 0x38
	UINT32 __rsvd_04[16]; // 0x3C~0x78
	AD_CACHE_LAST_MOD ad_cache_last_mod; // 0x7C
} VDN_MCC_REG_T;

#endif
