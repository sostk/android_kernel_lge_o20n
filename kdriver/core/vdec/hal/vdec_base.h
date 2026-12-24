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

#ifdef __XTENSA__
#define LX_CHIP_M16P 0x19
#define LX_CHIP_M17 0x19
#define LX_CHIP_L18 0x20
#define LX_CHIP_O18 0x22
#define LX_CHIP_M19 0x23
#define LX_CHIP_O20 0x24
#define LX_CHIP_E60 0x25
#endif

#define VDEC_CHIP_M16p LX_CHIP_M16P
#define VDEC_CHIP_M17 LX_CHIP_M17
#define VDEC_CHIP_L18 LX_CHIP_L18
#define VDEC_CHIP_O18 LX_CHIP_O18
#define VDEC_CHIP_M19 LX_CHIP_M19
#define VDEC_CHIP_O20 LX_CHIP_O20
#define VDEC_CHIP_E60 0x25 /* LX_CHIP_E60 not ready */

#ifdef __XTENSA__

#define VDEC_ROM_OFFSET (0x50000000 - *(unsigned int *)0xf0000710)
#define VDEC_BUS_OFFSET (0x60000000 - *(unsigned int *)0xf0000714)
#define VDEC_BUS8_OFFSET (0x80000000 - *(unsigned int *)0xf0000718)
#define VDEC_BUSa_OFFSET (0xa0000000 - *(unsigned int *)0xf000071c)

#else

#define VDEC_ROM_OFFSET 0x00000000
#define VDEC_BUS_OFFSET 0x00000000
#define VDEC_BUS8_OFFSET 0x00000000
#define VDEC_BUSa_OFFSET 0x00000000

#endif // __XTENSA__

#define VDEC_2K_LIVE_CPB_SIZE 0x800000

#if defined(CHIP_NAME_o18)
#include "o18/vdec_base.h"
#elif defined(CHIP_NAME_m19)
#include "m19/vdec_base.h"
#elif defined(CHIP_NAME_o20)
#include "o20/vdec_base.h"
#elif defined(CHIP_NAME_e60)
#include "e60/vdec_base.h"
#elif defined(CHIP_NAME_m17)
#include "m17/vdec_base.h"
#elif defined(CHIP_NAME_m16p)
#define CHIP_NAME_m17
#include "m17/vdec_base.h"
#else
#warning "unknown chip name..."
#endif
