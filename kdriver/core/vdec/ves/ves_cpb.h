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

#ifndef _VES_CPB_H_
#define _VES_CPB_H_

/*------------------------------------------------------------------------------
    Control Constants
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
    File Inclusions
------------------------------------------------------------------------------*/
#include "hal/pdec.h"
#include "ves/ves.h"

/*------------------------------------------------------------------------------
    Constant Definitions
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
    Macro Definitions
------------------------------------------------------------------------------*/
#define VES_CPB_CEILING_512BYTES(_addr) (((_addr) + 0x1FF) & (~0x1FF))
#define VES_CPB_BOTTOM_512BYTES(_addr) (((_addr) + 0x000) & (~0x1FF))

/*------------------------------------------------------------------------------
    Type Definitions
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
    Extern Function Prototype Declaration
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
    Extern Variables
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
    Generic Usage Functions
------------------------------------------------------------------------------*/
bool ves_cpb_open(ves_t *ves);
void ves_cpb_close(ves_t *ves);
void ves_cpb_reset(ves_t *ves);
void ves_cpb_flush(ves_t *ves);
void ves_cpb_update_wptr(ves_t *ves, uint32_t wptr);
void ves_cpb_update_rptr(ves_t *ves, uint32_t rptr);
uint32_t ves_cpb_get_wptr(ves_t *ves);
uint32_t ves_cpb_get_rptr(ves_t *ves);
uint8_t *ves_cpb_get_voffset(ves_t *ves, uint32_t paddr);
unsigned int ves_cpb_get_used_buffer(ves_t *ves);
unsigned int ves_cpb_get_remained_buffer(ves_t *ves);
unsigned int ves_cpb_alloc_buffer(ves_t *ves, unsigned int au_size,
								  cpb_mem_buf_t *buf_front,
								  cpb_mem_buf_t *buf_back);
int ves_cpb_report_status(ves_t *ves, char *buf, unsigned int len);

#endif /* _VES_CPB_H_ */
