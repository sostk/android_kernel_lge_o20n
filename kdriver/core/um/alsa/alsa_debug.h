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

/** @file alsa_debug.h
 *
 *  driver interface header for alsa audio device. ( used only within alsa driver )
 *  alsa audio device will teach you how to make device driver with new platform.
 *
 *  @author Youngwoo Jin (youngwoo.jin@lge.com)
 *  @version    0.1
 *  @date       2019.12.26
 *
 *  @addtogroup lg1150_audio
 *  @{
 */

#ifndef _lg115x_ALSA_DEBUG_H_
#define _lg115x_ALSA_DEBUG_H_

/*----------------------------------------------------------------------------------------
    Control Constants
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    File Inclusions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    Constant Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    Macro Definitions
----------------------------------------------------------------------------------------*/
#define alsa_debug_get_name(_type, _value) alsa_debug_get_name_string(#_type, _value)

/*----------------------------------------------------------------------------------------
    Type Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Extern Function Prototype Declaration
----------------------------------------------------------------------------------------*/
const char *alsa_debug_get_name_string(const char *type, int value);
const char *alsa_debug_get_ac4_lang_name (int lang);

/*----------------------------------------------------------------------------------------
	Extern Variables
----------------------------------------------------------------------------------------*/

#endif /* _lg115x_ALSA_DEBUG_H_ */
