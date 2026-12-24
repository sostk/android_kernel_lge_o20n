/*
    SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
    Copyright(c) 2013 by LG Electronics Inc.

    This program is free software; you can redistribute it and/or
    modify it under the terms of the GNU General Public License
    version 2 as published by the Free Software Foundation.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
    GNU General Public License for more details.
*/



/** @file
 *
 *  Linux proc interface for audio device.
 *  audio device will teach you how to make device driver with new platform.
 *
 *  author  wonchang.shin (wonchang.shin@lge.com)
 *  version 0.1
 *  date        2012.04.24
 *  note        Additional information.
 *
 *  @addtogroup lg1150_audio
 *  @{
 */

#ifndef _AUDIO_CFG_H_
#define _AUDIO_CFG_H_

#include "base_types.h"

#define DSP0_USE_DMA
#define DSP1_USE_DMA

//#define USE_INSERT_AU
#define DEFAULT_SPDIF_OUT_PCM

#define START_ADDR_OF_DAP               (1024 * 128)
#define MS12_RENDERER_MIXER0_IN_PORT    9
//#define MS12_RESTART_MIXER_RENDERER

#define SUPPORT_MPEGH_UI_PARAM

#ifdef SUPPORT_MPEGH_UI_PARAM
#define MPEGH_SIZE_OF_SET_UI       1024 * 128
#define MPEGH_SIZE_OF_GET_UI       1024 * 128
#endif

#define OVERCLOCK_SUPPORT_DDP       4

/**
AUDIO Memory Map configuration.
*/
typedef struct
{
    char*   se_memory_name;
    UINT32  se_memory_base;
    UINT32  se_memory_size;

    char*   hma_memory_name;
    UINT32  hma_memory_base;
    UINT32  hma_memory_size;
} LX_AUD_MEM_CFG_S_T;

typedef struct
{
    char*   memory_name;
    UINT32  memory_base;
    UINT32  memory_size;
} AUD_MEM_CFG_T;


//define memory map
extern LX_AUD_MEM_CFG_S_T           gMemCfgAud[];
extern LX_AUD_MEM_CFG_S_T           *pstMemCfgAud;  // for Real. Chip

#endif /* _AUD_CFG_H_ */

/** @} */


