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

#ifndef _VES_AUIB_H_
#define _VES_AUIB_H_

#include "hal/pdec.h"
#include "ves/ves.h"

#define VES_AUIB_NUM_OF_NODE 0x2710

typedef struct {
	uint32_t au_info[4]; // Same as HW_Q Infomation

	uint64_t timestamp;
	uint32_t uid;
	uint32_t frame_num;
	uint32_t start_addr; // for not 512 bytes aligned buf
	uint32_t size;
	uint32_t last_nal;
	uint32_t nal_list_ptr; // struct ves_nal_list *
} sw_auib_t; // 48 bytes

bool ves_auib_open(ves_t *ves);
void ves_auib_reset(ves_t *ves);
void ves_auib_flush(ves_t *ves);
void ves_auib_close(ves_t *ves);
wait_queue_head_t *ves_auib_get_wait_queue_head(ves_t *ves);
void ves_auib_update_wptr(ves_t *ves, uint32_t wptr);
bool ves_auib_get_au_info_head(ves_t *ves, ves_au_t *au);
bool ves_auib_push(ves_t *ves, ves_au_t *au);
bool ves_auib_pop(ves_t *ves, ves_au_t *au);
void ves_auib_consume_one_au(ves_t *ves);
unsigned int ves_auib_num_active(ves_t *ves);
unsigned int ves_auib_num_active_frame(ves_t *ves);
unsigned int ves_auib_num_free(ves_t *ves);
unsigned int ves_auib_report_status(ves_t *ves, char *buf, unsigned int len);

#endif /* _VES_AUIB_H_ */
