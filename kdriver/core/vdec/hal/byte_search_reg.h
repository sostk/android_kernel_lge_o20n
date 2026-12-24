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

#ifndef _BYTE_SEARCH_REG_H_
#define _BYTE_SEARCH_REG_H_

/************   Includes  *******************/

// pattern [63:32]
typedef struct {
	unsigned int msb_pattern; // [31:0]
} MSB_PATTERN;

// pattern [31:0]
typedef struct {
	unsigned int lsb_pattern; // [31:0]
} LSB_PATTERN;

// pattern masking bit [63:32]
typedef struct {
	unsigned int msb_pattern_bit_masking; // [31:0]
} MSB_PATTERN_BIT_MASKING;

// pattern masking bit [31:0]
typedef struct {
	unsigned int lsb_pattern_bit_masking; // [31:0]
} LSB_PATTERN_BIT_MASKING;

// 28:1byte swap, 29:2byte swap, 30:4byte swap
typedef struct {
	unsigned int pattern_en_0 : 1, // [0]
			pattern_en_1 : 1, // [1]
			pattern_en_2 : 1, // [2]
			pattern_en_3 : 1, // [3]
			: 4, // [7:4]
			pattern_bytes_0 : 4, // [11:8]
			pattern_bytes_1 : 4, // [15:12]
			pattern_bytes_2 : 4, // [19:16]
			pattern_bytes_3 : 4, // [23:20]
			: 4, // [27:24]
			pattern_endian : 3; // [30:28]
} PATTERN_INFO;

typedef struct {
	unsigned int addr; // [31:0]
} CPB_START_PTR;

typedef struct {
	unsigned int addr; // [31:0]
} CPB_END_PTR;

typedef struct {
	unsigned int rmif_start : 1, // [0] rmif ID
			: 3, // [3:1]
			r_psk_txid : 2, // [5:4] rmif ID
			: 2, // [7:6]
			r_psk_cmd_pri1 : 4, // [11:8] rmif pri1
			r_psk_cmd_pri2 : 4, // [15:12] rmif pri2
			w_psk_txid : 2, // [17:16] wmif ID
			: 2, // [19:18]
			w_psk_cmd_pri1 : 4, // [23:20] wmif pri1
			w_psk_cmd_pri2 : 4; // [27:24] wmif pri2
} GMAU_INFO;

// CPB (source) DDR start address
typedef struct {
	unsigned int addr; // [31:0]
} SEARCH_START_ADDR;

typedef struct {
	unsigned int size; // [31:0]
} SEARCH_SIZE;

typedef struct {
	unsigned int cpb_rdptr; // [31:0]
} CPB_RDPTR;

typedef struct {
	unsigned int r_psk_cmd_dly_cnt : 16, // [15:0] rmif command delay count
			w_psk_cmd_dly_cnt : 16; // [31:16] wmif command delay count
} GMAU_DELAY_COUNT;

typedef struct {
	unsigned int counted; // [31:0]
} CLOCK_COUNTER;

typedef struct {
	unsigned int done : 1, // [0]
			detect_flag : 1, // [1]
			rmif_error : 1; // [2]
} INTERRUPT_STATUS;

typedef struct {
	unsigned int rmif_cmd_done : 1, // [0]
			rmif_done : 1, // [1]
			compare_done : 1, // [2]
			: 1, // [3]
			rmif_state : 3; // [6:4]
} DEBUGGING0;

typedef struct {
	unsigned int left_size; // [31:0]
} DEBUGGING1;

typedef struct {
	unsigned int matched_pattern_offset : 30, // [29:0]
			matched_pattern_num : 2; // [31:30]
} FIRST_MATCHED_PATTERN_INFO;

typedef struct {
	MSB_PATTERN msb_pattern_0; // 0x00
	LSB_PATTERN lsb_pattern_0; // 0x04
	MSB_PATTERN_BIT_MASKING msb_pattern_bit_masking_0; // 0x08
	LSB_PATTERN_BIT_MASKING lsb_pattern_bit_masking_0; // 0x0C
	MSB_PATTERN msb_pattern_1; // 0x10
	LSB_PATTERN lsb_pattern_1; // 0x14
	MSB_PATTERN_BIT_MASKING msb_pattern_bit_masking_1; // 0x18
	LSB_PATTERN_BIT_MASKING lsb_pattern_bit_masking_1; // 0x1C
	MSB_PATTERN msb_pattern_2; // 0x20
	LSB_PATTERN lsb_pattern_2; // 0x24
	MSB_PATTERN_BIT_MASKING msb_pattern_bit_masking_2; // 0x28
	LSB_PATTERN_BIT_MASKING lsb_pattern_bit_masking_2; // 0x2C
	MSB_PATTERN msb_pattern_3; // 0x30
	LSB_PATTERN lsb_pattern_3; // 0x34
	MSB_PATTERN_BIT_MASKING msb_pattern_bit_masking_3; // 0x38
	LSB_PATTERN_BIT_MASKING lsb_pattern_bit_masking_3; // 0x3C
	PATTERN_INFO pattern_info; // 0x40
	CPB_START_PTR cpb_start_ptr; // 0x44
	CPB_END_PTR cpb_end_ptr; // 0x48
	GMAU_INFO gmau_info; // 0x4C
	SEARCH_START_ADDR search_start; // 0x50
	SEARCH_SIZE search_size; // 0x54
	CPB_RDPTR cpb_rdptr; // 0x58
	GMAU_DELAY_COUNT gmau_delay_count; // 0x5C
	unsigned int __reserved_00[2]; // 0x60~0x64
	CLOCK_COUNTER clock_counter; // 0x68
	unsigned int __reserved_01[1]; // 0x6C
	INTERRUPT_STATUS interrupt_status; // 0x70
	DEBUGGING0 debugging0; // 0x74
	DEBUGGING1 debugging1; // 0x78
	FIRST_MATCHED_PATTERN_INFO fmpi; // 0x7C
} BYTE_SEARCH_REG_T;

#endif
