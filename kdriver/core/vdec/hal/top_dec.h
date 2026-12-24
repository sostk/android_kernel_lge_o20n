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

#ifndef _TOP_DEC_API_H_
#define _TOP_DEC_API_H_

#include <linux/types.h> /* bool */
#include <linux/wait.h>
#include <linux/sched.h>

#include "hal/vdec_base.h" /* user_type */

/* basic function */
void top_dec_init(void);
void top_dec_deinit(void);

/* time slicing */
bool top_dec_get_handle(unsigned int vn, user_type ut, wait_queue_head_t *wq);
void top_dec_free_handle(unsigned int vn, user_type ut);
void top_dec_mode_set(unsigned int vn, user_type ut);

void *top_dec_get_any_handle(user_type ut, wait_queue_head_t *wq);
void top_dec_free_any_handle(user_type ut, void *handle);

void top_dec_enable_interrupt(unsigned int vn);
void top_dec_disable_interrupt(unsigned int vn);
void top_dec_clear_interrupt(unsigned int vn);
bool top_dec_get_interrupt_status(unsigned int vn);

#endif // endif of _TOP_DEC_API_H_
