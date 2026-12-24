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
 *  driver interface header for audio aad device. ( used only within kdriver )
 *	aad device will teach you how to make device driver with new platform.
 *
 *  @author		JongSang Oh (jongsang.oh@lge.com)
 *  @version	1.0
 *  @date		2016.01.29
 *
 *  @addtogroup lg1150_audio
 *	@{
 */

#ifndef	_AUDIO_AAD_COREDRV_H_
#define	_AUDIO_AAD_COREDRV_H_

/*----------------------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
    File Inclusions
----------------------------------------------------------------------------------------*/
#include <linux/delay.h>
#include <linux/version.h>
#include <linux/mutex.h>

#include "os_util.h"
#include "debug_util.h"

#include "aad_kapi.h"
#include "audio_kapi_aad.h"

#include "audio_drv_aad.h"
#include "audio_aad_cmd.h"
#include "../audio_drv.h"
#include "../audio_imc_func.h"

#include "afe_kapi.h"			//CVD_Get_Color_System

#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,28)
#include <asm/hardware.h> // For Register base address
#endif

#ifdef	__cplusplus
extern "C"
{
#endif /* __cplusplus */

/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/
/* KDRV AAD DRIVER Version Info. */
#define	KDRV_AUDIO_AAD_DRV_VERSION		2019062500

#define	AUD_AAD_MODULE					"aud_aad"

/* Audio AAD IMC Function */
#define MODULE_AAD						ADEC_MODULE_AAD_IN

//define Car1 or Car2 SNR is good.
#define AUD_AAD_SNR_GOOD				0

//define delay function and time delay
#define	AUD_AAD_SIF_TIME_DELAY_MS(a)	OS_MsecSleep(a)
#define AUD_AAD_SIF_TIME_DELAY_10MS		10

#ifndef _AUDIO_FPGA_TEST
#define AUD_ASD_TIMEOUT_DELAY			(350)		//350ms : Timeout Delay for ASD Auto Mode.
#else
#define AUD_ASD_TIMEOUT_DELAY			(15*1000)	//15*1000ms : Timeout Delay for ASD Auto Mode.
#endif

#define AUD_SIGNAL_QUALITY_DELAY_100MS	100			//Signal Quality Delay for ASD Auto Mode with 100ms
#define AUD_SIGNAL_QUALITY_DELAY_300MS	300			//Signal Quality Delay for ASD Auto Mode with 300ms
#define SIGNAL_QUALITY_DELAY_MANUAL_I	300			//Signal Quality Delay for Manual Scan Mode for  I Sysytem
#define SIGNAL_QUALITY_DELAY_MANUAL_BG	500			//Signal Quality Delay for Manual Scan Mode for BG Sysytem
#define SIGNAL_QUALITY_DELAY_MANUAL_DK	700			//Signal Quality Delay for Manual Scan Mode for DK Sysytem
#define AUD_AAD_REG_READ_DELAY			500			//AAD_SIF_TIME_DELAY_MS

//define for default value
#define CARRIER2_MAGNITUDE_THRESHOLD	0x0AF4		//-24dbFS
#define CARRIER2_QUALITY_THRESHOLD_HI	0x01C0		// 18.xx-dB, equivalent to the value  0x34 for MN2Th-h/l
#define CARRIER2_QUALITY_THRESHOLD_LO	0x80		// 6.03-dB, equivalent to the value  0x10 for MN2Th-h/l

#define AUD_ID_MAGNITUDE_THRESHOLD_HI	0x32		// ID Magnitude High for A2
#define AUD_ID_MAGNITUDE_THRESHOLD_LO	0x18		// ID Magnitude Low  for A2
#define AUD_NICAM_ERROR_RATE_THD_HI		0x50		// NICAM ERROR Rate High
#define AUD_NICAM_ERROR_RATE_THD_LO		0x30		// NICAM ERROR Rate Low

//unsigned int mn_biid_threshold_high;	// default 0x2a
//unsigned int mn_biid_threshold_low;	// default 0x0f
#define AUD_BI_ID_MAGNITUDE_THRESHOLD_HI	0x2A	// Bi ID Magnitude High for A2
#define AUD_BI_ID_MAGNITUDE_THRESHOLD_LO	0x0F	// Bi ID Magnitude Low  for A2

//define CARRIER1 QUALITY Adjust value for weak signal in Auto Scan Mode
#define AUD_CAR1_QUAL_THD_WEAK_SIGNAL_ID_AUTO		0x170	// 0x170

//define CARRIER1 QUALITY Adjust value for DVB ID(Indonesia) weak signal in Manual Tunning
#define AUD_CAR1_QUAL_THD_WEAK_SIGNAL_ID_MAN		0x050	// 0x050
#define AUD_CAR1_QUAL_THD_LOSS_SIGNAL_ID_MAN		0x025	// 0x025


/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/
#define	AAD_ERROR(format, args...)		DBG_PRINT( g_audio_aad_debug_fd, LX_LOGM_LEVEL_ERROR, 	format, ##args)
#define	AAD_WARN(format, args...)		DBG_PRINT( g_audio_aad_debug_fd, LX_LOGM_LEVEL_WARNING, format, ##args)
#define	AAD_NOTI(format, args...)		DBG_PRINT( g_audio_aad_debug_fd, LX_LOGM_LEVEL_NOTI, 	format, ##args)
#define	AAD_INFO(format, args...)		DBG_PRINT( g_audio_aad_debug_fd, LX_LOGM_LEVEL_INFO, 	format, ##args)
#define	AAD_DEBUG(format, args...)		DBG_PRINT( g_audio_aad_debug_fd, LX_LOGM_LEVEL_DEBUG, 	format, ##args)
#define	AAD_TRACE(format, args...)		DBG_PRINT( g_audio_aad_debug_fd, LX_LOGM_LEVEL_TRACE, 	format, ##args)
#define	AAD_PRINT(format, args...)		DBG_PRINT( g_audio_aad_debug_fd, LX_LOGM_LEVEL_TRACE + 1, format, ##args)
#define	AAD_ISR_DEBUG(format, args...)	DBG_PRINT( g_audio_aad_debug_fd, LX_LOGM_LEVEL_TRACE + 2, format, ##args)
#define	AAD_DEBUG_TMP(format, args...)	DBG_PRINT( g_audio_aad_debug_fd, LX_LOGM_LEVEL_TRACE + 3, format, ##args)

#define	AAD_TRACE_BEGIN()				AAD_TRACE("[AAD] BEGIN -- %s:%d\n", __FUNCTION__, __LINE__ )
#define	AAD_TRACE_END()					AAD_TRACE("[AAD] END   -- %s:%d\n", __FUNCTION__, __LINE__ )
#define	AAD_TRACE_MARK()				AAD_TRACE("[AAD] %s:%d\n -- TRACING...", __FUNCTION__, __LINE__ )

/* In DVB mode, calls 30ms and in ATSC mode, calls 20ms(maybe) */
#define AAD_DEBUG_MSG_PRINT_TIME_10S	350


/*----------------------------------------------------------------------------------------
    Type Definitions
----------------------------------------------------------------------------------------*/
/**
 * AAD 4.5MHz and 6.5MHz carrier interpretation mode.
 * This enumeration interpretates the 4.5MHz and 6.5MHz carrier.
 *
 */
typedef enum
{
	AAD_ASD_4_5_MHZ		=	0x00,	///< 4.5 MHz Carrier Interpretation
	AAD_ASD_6_5_MHZ		=	0x01,	///< 6.5 MHz Carrier Interpretation
} AAD_ASD_CARRIER_T;

/**
 * Audio AAD SIF Carrier Magnitude and Quality Info.
*/
typedef struct AUD_AAD_SIF_SIGANL_INFO{
	UINT32	ui32Carrier1Magnitude;		///< The magnitude of input signal for Carrier1
	UINT32	ui32Carrier1Quality;		///< The quality of input signal for Carrier1
	UINT32	ui32Carrier2Magnitude;		///< The magnitude of input signal for Carrier2
	UINT32	ui32Carrier2Quality;		///< The quality of input signal for Carrier2
} AUD_AAD_SIF_CARRIER_INFO_T;

/**
 * Audio AAD Device Info.
*/
typedef struct AUDIO_AAD_DEVICE{
	BOOLEAN		bIsOpened;				//check if device is opened
	BOOLEAN		bIsInitialized;			//check if device is initialized
	BOOLEAN		bIsSuspended;			//check if device is suspended
} AUDIO_AAD_DEVICE_T;


/*----------------------------------------------------------------------------------------
	Extern Function Prototype Declaration
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
	Extern Variables
----------------------------------------------------------------------------------------*/
extern	int	g_audio_aad_debug_fd;

/* Related to AAD monitor task */
extern wait_queue_head_t 		AUD_AAD_ASD_Task_wait;
extern int 						AUD_AAD_ASD_Task_waitq_flag;

//This value is set by AAD_SIF_InitModule function.
extern LX_AAD_INIT_TYPE_T			g_eAudAadInitType;

//This value is set by Suspend and Resume.
extern BOOLEAN						g_bAudAadSuspended;

//This value is set by IOCTL function.
extern BOOLEAN 						g_bAudHighDevOnOff;

//This value is used by AAD_RegInitAfterAADReset function.
extern LX_AAD_HIGH_DEV_SET_T		g_eAudHighDevMode;

//This value is used by AAD_RegInitAfterAADReset function.
extern LX_AAD_SIF_THRESHOLD_T		g_stAudThresholdLevel;

//This value is set by AAD_SIF_SetBandSetup.
extern LX_AAD_SIF_SOUNDSYSTEM_T		g_i_eAudSystem;

//This value is set by AAD_SIF_SetModeSetup.
extern LX_AAD_SIF_STANDARD_T		g_i_eAudStandard;

//This value is set by AAD_SIF_SetBandSetup.
extern LX_AAD_SIF_STANDARD_INFO_T	g_io_stAudStandardInfo;

//This value is set by AAD_SIF_GetCurAnalogMode.
extern LX_ATV_AUDIO_MODE_GET_T 		g_o_eAudAudioMode;

//This value is set by AAD_SIF_SetUserAnalogMode.
extern LX_ATV_AUDIO_MODE_SET_T 		g_i_eAudAudioModeSet;

//This value is set by AUD_AAD_IOW_SIF_SET_EQ_MODE.
extern BOOLEAN 			            g_bAudEQModeOnOff;

//Current AAD Volume for Audio AAD Module
extern AadCmdSetSoundLevel			g_ui32AudAadVolume;


/*----------------------------------------------------------------------------------------
	Function Prototype Declaration
----------------------------------------------------------------------------------------*/
//Audio AAD device function
int AUD_AAD_suspend(void);
int AUD_AAD_resume(void);
int AUD_AAD_Init(void);
int AUD_AAD_Cleanup(void);

//AAD ioctl function
int AUD_AAD_SIF_InitModule( LX_AAD_INIT_TYPE_T eInitType );
int AUD_AAD_SIF_SetHighDeviationMode( LX_AAD_HIGH_DEV_SET_T eHighDevMode );
int AUD_AAD_SIF_SetBandSetup( LX_AAD_SIF_SOUNDSYSTEM_T eSoundSystem, AUD_AAD_INFO_T *pAadInfo );
int AUD_AAD_SIF_SetModeSetup( LX_AAD_SIF_STANDARD_T eStandard );
int AUD_AAD_SIF_SetUserAnalogMode( LX_ATV_AUDIO_MODE_SET_T eAudioModeSet );
int AUD_AAD_SIF_SetThresholdLevel( LX_AAD_SIF_THRESHOLD_T level );
int AUD_AAD_SIF_GetBandDetect( LX_AAD_SIF_SYSTEM_INFO_T *pstSystemInfo, AUD_AAD_INFO_T *pAadInfo );
int AUD_AAD_SIF_CheckSoundMode( LX_AAD_SIF_STANDARD_INFO_T *pstStandardInfo );
int AUD_AAD_SIF_GetThresholdLevel( LX_AAD_SIF_THRESHOLD_T	*pLevel );
int AUD_AAD_SIF_GetSoundStandardMode( LX_AAD_SIF_STANDARD_T *pStandardMode );
int AUD_AAD_SIF_GetCurAnalogMode( LX_ATV_AUDIO_MODE_GET_T *pAudioMode );
int AUD_AAD_SIF_GetSIFSatus( BOOLEAN *pSIFStatus );
int AUD_AAD_SIF_SetAudioEQMode(UINT32 bOnOff);
int AUD_AAD_SIF_CheckFIRFilterDownload( void );
int AUD_AAD_SIF_SetDataDrop (bool on_off);

//AAD coredrv get function
LX_AAD_SIF_SOUNDSYSTEM_T AUD_AAD_GetSoundSystem( UINT32 *pSifSystem );
int AUD_AAD_GetCarrierInformation( AUD_AAD_SIF_CARRIER_INFO_T *pstCarrierInfo );
int AUD_AAD_GetSignalStrengthAndQuality( LX_AAD_SIF_SYSTEM_INFO_T *pstSystemInfo );
int AUD_AAD_CheckSoundMode( LX_AAD_SIF_STANDARD_INFO_T *pstStandardInfo );
LX_ATV_AUDIO_MODE_GET_T AUD_AAD_PAL_GetAudioMode( void );
LX_ATV_AUDIO_MODE_GET_T AUD_AAD_NTSC_A2_GetAudioMode( void );
LX_ATV_AUDIO_MODE_GET_T AUD_AAD_NTSC_BTSC_GetAudioMode( void );
int AUD_AAD_GetSIFSatus( BOOLEAN *pSIFStatus );
int AUD_AAD_SetAudioEQMode( BOOLEAN bOnOff );

//AAD coredrv set function
int AUD_AAD_SetHighDeviationMode( LX_AAD_HIGH_DEV_SET_T eHighDevMode );
int AUD_AAD_A2_SetBandSetup( void );
int AUD_AAD_BTSC_SetBandSetup( void );
int AUD_AAD_PAL_SetBandSetup( void );
int AUD_AAD_ResumeBandSetup( LX_AAD_SIF_SOUNDSYSTEM_T eSoundSystem );
int AUD_AAD_SetSoundSystem( LX_AAD_SIF_SOUNDSYSTEM_T eSoundSystem );
int AUD_AAD_SetSoundOutputMode( LX_ATV_AUDIO_MODE_SET_T eAudioModeSet );
int AUD_AAD_A2_SetThresholdLevel( LX_AAD_SIF_THRESHOLD_T level );
int AUD_AAD_NICAM_SetThresholdLevel( LX_AAD_SIF_THRESHOLD_T level );
int AUD_AAD_DetectAutomaticSoundSystem( LX_AAD_SIF_SOUNDSYSTEM_T eSoundSystem, AUD_AAD_INFO_T *pAadInfo );
int AUD_AAD_DetectSoundSystemCommandWait( LX_AAD_SIF_SOUNDSYSTEM_T eSoundSystem, AUD_AAD_INFO_T *pAadInfo );
int AUD_AAD_SetManualVolumeForAdjust( LX_ATV_AUDIO_MODE_SET_T eAudioModeSet );
int AUD_AAD_SetOutputVolume ( UINT32 gain );
int AUD_AAD_RegisterEvent(AUD_AAD_INFO_T *pAadInfo);
int AUD_AAD_SetDataDrop (bool on_off);

//AAD coredrv debug function
int AUD_AAD_DebugSetAnalogMode( LX_ATV_AUDIO_MODE_SET_T eAudioModeSet, BOOLEAN bNeedToDebug );
int AUD_AAD_DebugCarrierDetection( void );
int AUD_AAD_DebugThresholdLevel( void );
int AUD_AAD_DebugCurAnalogMode( LX_ATV_AUDIO_MODE_GET_T eAudioMode );
int AUD_AAD_DebugCarrierDetection( void );
int AUD_AAD_SIF_ReadAndWriteReg( LX_AAD_REG_INFO_T	*pstRegInfo );
int AUD_AAD_SIF_SetImcCommand( LX_AAD_IMC_CMD_T *pstImcCmd );


#ifdef	__cplusplus
}
#endif /* __cplusplus */

#endif /* _AUDIO_AAD_COREDRV_H_ */

/** @} */


