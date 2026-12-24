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

#ifndef _BYTE_SEARCH_H_
#define _BYTE_SEARCH_H_

#include <linux/types.h>

void hwByteSearch_Init(void);
void hwByteSearch_DeInit(void);

/* return found address */
phys_addr_t hwByteSearch_MPEG_StartCode(phys_addr_t source_addr,
										unsigned int len);

#endif
