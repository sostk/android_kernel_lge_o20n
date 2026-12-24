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

#ifndef _HAL_MIXEDIP_H_
#define _HAL_MIXEDIP_H_

/*----------------------------------------------------------------------------------------
    Control Constants
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
    File Inclusions
----------------------------------------------------------------------------------------*/
#include "base_types.h"
#include "audio_kapi.h"
#include "audio_kapi_master.h"
#include "hdmi_kapi.h"


//define mute sequence delay
#define MIXEDIP_RESET_DELAY_30000US    (30000)    // 30000us
#define MIXEDIP_RESET_DELAY_31000US    (31000)    // 31000us
#define MIXEDIP_RESET_DELAY_100US      (100+1)    // 100us

/* define DTO_A Clock Table Value. */
#define DTO_A_CLOCK_UNKNOWN                      0
#define DTO_A_CLOCK_CENTER_TAP_VALUE            71
#define DTO_A_CLOCK_MIN_TAP_VALUE                1
#define DTO_A_CLOCK_MAX_TAP_VALUE              141
#define DTO_A_TABLE_DIFF_VALUE                  60
#define DTO_A_TABLE_MIN_VALUE                   61
#define DTO_A_TABLE_MAX_VALUE                   81
#define DTO_A_TABLE_LOW_TO_HIGH_VALUE           21
#define DTO_A_TABLE_HIGH_TO_LOW_VALUE          121
#define DTO_A_CLOCK_LOW_TAP_VALUE                4
#define DTO_A_CLOCK_HIGH_TAP_VALUE               4

//IMC for DSP
#define DTO_FORCE_CNT_NOT_CLEAR                 0
#define DTO_FORCE_CNT_CLEAR                     1

/**
 * AUDIO Clock Source Type.
 * Audio Clock Source type is defined.
 *
 */
typedef  enum
{
    LX_AUD_CLOCK_UNKNOWN    = 0,    //Unknown
    LX_AUD_CLOCK_DTV0       = 1,    //DTV 0 to SPK(System)
    LX_AUD_CLOCK_DTV1       = 2,    //DTV 1 to SPK(System)
    LX_AUD_CLOCK_ATV        = 3,    //ATV to SPK
    LX_AUD_CLOCK_HDMI       = 4,    //HDMI to SPK
    LX_AUD_CLOCK_ADC        = 5,    //ADC to SPK
    LX_AUD_CLOCK_GSTC0      = 6,    //Fileplay to SPK
    LX_AUD_CLOCK_GSTC1      = 7,    //ATSC 3.0 to SPK
} LX_AUD_CLOCK_SRC_T;

#ifdef CHIP_NAME_m19
typedef enum
{
    AUD_ARC_CLOCK_SRC_DTO,
    AUD_ARC_CLOCK_SRC_APLL,
    AUD_ARC_CLOCK_SRC_FRPLL,
} AUD_ARC_CLOCK_SRC_T;
#endif

/*----------------------------------------------------------------------------------------
    Extern Variables
----------------------------------------------------------------------------------------*/
extern LX_AUD_CLOCK_SRC_T g_setClockSrc;
extern LX_AUD_CLOCK_SRC_T g_setSpdifClockSrc;
extern LX_AUD_CLOCK_SRC_T g_setArcClockSrc;
extern UINT32 g_setSpdifDtoRate;
extern UINT32 g_setArcDtoRate;
extern LX_AUD_SAMPLING_FREQ_T g_setSpeakerFreq;
extern LX_AUD_SAMPLING_FREQ_T g_setSpdifFreq;
extern LX_AUD_SAMPLING_FREQ_T g_setArcFreq;

int MIXED_IP_AUDIO_InitClockRegisters( void );
int MIXED_IP_AUDIO_ResetClockRegisters( void );
int MIXED_IP_AUDIO_ResetAADClockRegisters( void );

LX_AUD_CLOCK_SRC_T MIXED_IP_AUDIO_GetClockSource(void);
int MIXED_IP_AUDIO_SetOutputClockSource( LX_AUD_MASTER_OUTPUT_T output, LX_AUD_CLOCK_SRC_T ui8AdecClockSrc);
LX_AUD_CLOCK_SRC_T MIXED_IP_AUDIO_GetOutputClockSource( LX_AUD_MASTER_OUTPUT_T output);

int MIXED_IP_AUDIO_SetClockSource( LX_AUD_SAMPLING_FREQ_T ui32SrcFreq, LX_AUD_CLOCK_SRC_T ui8AdecClockSrc, UINT32 spdifOutput );
int MIXED_IP_AUDIO_SetSPDIFSamplingFreq ( LX_AUD_SAMPLING_FREQ_T ui32SamplingFreq, UINT32 ui32DtoRate );
int MIXED_IP_AUDIO_SetARCSamplingFreq ( LX_AUD_SAMPLING_FREQ_T ui32SamplingFreq, UINT32 ui32DtoRate );
#ifdef SUPPORT_DTO_SPEAKER
#ifdef NO_MIXED_IP
#define MIXED_IP_AUDIO_SetSpeakerSamplingFreq(...)      (0)
#else
int MIXED_IP_AUDIO_SetSpeakerSamplingFreq ( LX_AUD_SAMPLING_FREQ_T ui32SamplingFreq, UINT32 ui32DtoRate );
#endif
#endif

int MIXED_IP_AUDIO_InitCodecRegisters ( void );
int MIXED_IP_AUDIO_StartCodec ( void );

int MIXED_IP_AUDIO_SetADCPortNumber ( UINT8 ui8PortNum );
int MIXED_IP_AUDIO_SetDACOutVolume ( LX_AUD_DAC_VOL_T stDACOutVol );
int MIXED_IP_AUDIO_SetDACOutMute ( LX_AUD_OUTPUT_PORT_MUTE_T stOutPortMute );

UINT32 MIXED_IP_AUDIO_GetDTORate(LX_AUD_MASTER_OUTPUT_T output);
void MIXED_IP_AUDIO_SetDTORate(LX_AUD_MASTER_OUTPUT_T output, UINT32 dtoRate, UINT32 forceCntClear);
void MIXED_IP_AUDIO_SetDTOIntSrc(LX_AUD_MASTER_OUTPUT_T output, LX_AUD_CLOCK_SRC_T clockSrc, UINT32 spdifOutput);
void MIXED_IP_AUDIO_SetDTOIntSamplingFreq(LX_AUD_MASTER_OUTPUT_T output, LX_AUD_CLOCK_SRC_T clockSrc, UINT32 spdifOutput, LX_AUD_SAMPLING_FREQ_T refSamplingFreq, LX_AUD_SAMPLING_FREQ_T targetSamplingFreq);
#ifdef NO_MIXED_IP
#define MIXED_IP_AUDIO_SetSpeakerFreq(...)              (0)
#define MIXED_IP_AUDIO_SetSpdifFreq(...)                (0)
#else
int MIXED_IP_AUDIO_SetSpeakerFreq(LX_AUD_SAMPLING_FREQ_T samplingFreq);
int MIXED_IP_AUDIO_SetSpdifFreq(LX_AUD_SAMPLING_FREQ_T samplingFreq);
#endif
LX_AUD_SAMPLING_FREQ_T MIXED_IP_AUDIO_GetSpeakerFreq(void);
int MIXED_IP_AUDIO_SetArcFreq (LX_AUD_SAMPLING_FREQ_T samplingFreq);
#ifdef CHIP_NAME_m19
void MIXED_IP_AUDIO_SetArcClockSrc (AUD_ARC_CLOCK_SRC_T arcClockSrc);
#endif

#ifdef HAVE_EARC
#ifdef NO_MIXED_IP
#define MIXED_IP_AUDIO_SetEarcOnOff(...)                (0)
#define MIXED_IP_AUDIO_SetEarcCategoryCode(...)         (0)
#define MIXED_IP_AUDIO_SetEarcScms(...)                 (0)
#define MIXED_IP_AUDIO_SetEarcOutputFormat(...)         (0)
#define MIXED_IP_AUDIO_SetEarcMute(...)                 (0)
#else
void MIXED_IP_AUDIO_SetEarcOnOff (BOOLEAN bOnOff);
void MIXED_IP_AUDIO_SetEarcCategoryCode (UINT32 categoryCode);
void MIXED_IP_AUDIO_SetEarcScms (UINT32 scms);
void MIXED_IP_AUDIO_SetEarcOutputFormat (LX_AUD_MASTER_IEC_OUT_T outputFormat, LX_AUD_SAMPLING_FREQ_T samplingFreq);
void MIXED_IP_AUDIO_SetEarcMute (BOOLEAN bOnOff);
#endif
void MIXED_IP_AUDIO_SetEarcChannel (UINT32 channel);
void MIXED_IP_AUDIO_SetEarcChannelStatus (LX_HDMI_AUDIO_INFO_CHANNEL_STATUS_T *pChannelStatus);
void MIXED_IP_AUDIO_ClearEarcInterrupt (UINT32 intStatus);
#endif

#ifdef CHIP_NAME_e60
void MIXED_IP_AUDIO_SetI2SNumber (UINT32 number);
void MIXED_IP_AUDIO_SwitchSpdifClock (bool onoff);
#endif
#endif /* _HAL_MIXEDIP_H_ */

/** @} */
