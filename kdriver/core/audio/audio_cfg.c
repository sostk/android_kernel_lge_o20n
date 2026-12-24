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
 *  author	wonchang.shin (wonchang.shin@lge.com)
 *  version	0.1
 *  date	2012.05.03
 *  note	Additional information.
 *
 *  @addtogroup lg1150_audio
 *  @{
 */

#include "audio_cfg.h"

/**
AUDIO Memory Map definition.
*/
LX_AUD_MEM_CFG_S_T *pstMemCfgAud = &gMemCfgAud[0];      // for Real. Chip
