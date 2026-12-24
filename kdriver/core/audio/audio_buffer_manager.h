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
 * adec functions through IMC.
 * Communicate adec firmware through IMC instead registers.
 *
 * author     wonchang.shin (wonchang.shinu@lge.com)
 * version    1.0
 * date       2010.06.19
 *
 * @addtogroup lg1152_adec
 * @{
 */

#ifndef _ADEC_BUFFER_MANAGER_H_
#define _ADEC_BUFFER_MANAGER_H_


#ifdef __cplusplus
extern "C" {
#endif

SINT32 AUDIO_InitBufferManager(void);
SINT32 AUDIO_FinalizeBufferManager(void);
SINT32 AUDIO_RegisterTriggerFunc(void (*func)(int));

struct _BmCmdProcessEvtRemote;
void AUDIO_BufferTriggerExtBuf (unsigned int mod_id, struct _BmCmdProcessEvtRemote *param);
void AUDIO_BufferEvtTrigger (unsigned int _mod_id);

#ifdef __cplusplus
}
#endif

#endif /* _ADEC_BUFFER_MANAGER_H_ */
