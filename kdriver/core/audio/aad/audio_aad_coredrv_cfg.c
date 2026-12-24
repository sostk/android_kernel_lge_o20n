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
 *  Audio AAD core io driver functions.
 *
 *  @author		JongSang Oh (jongsang.oh@lge.com)
 *  version		1.0
 *  @date		2016.02.02
 *  note		Additional information.
 *
 *  @addtogroup lg1150_aad
 *	@{
 */

/*----------------------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	File Inclusions
----------------------------------------------------------------------------------------*/
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/delay.h>
#include <linux/sched.h>
#include <asm/uaccess.h>
#include <asm/io.h>
#include "os_util.h"            //for alloc functions
#include <linux/kthread.h>

#include "audio_aad_coredrv.h"
#include "ipc_regs.h"

/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
	External Function Prototype Declarations
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
	External Variables
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
	Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/
static void _AUD_AAD_SetMNA2SoundOutputMode (LX_ATV_AUDIO_MODE_SET_T eAudioModeSet);
static void _AUD_AAD_SetPALA2SoundOutputMode (LX_ATV_AUDIO_MODE_SET_T eAudioModeSet);
static void _AUD_AAD_SetBTSCSoundOutputMode (LX_ATV_AUDIO_MODE_SET_T eAudioModeSet);
static void _AUD_AAD_SetNICAMSoundOutputMode (LX_ATV_AUDIO_MODE_SET_T eAudioModeSet);

static SINT32 _AUD_AAD_CheckSoundSystemDetection (AUD_AAD_INFO_T * pAadInfo);
static SINT32 _AUD_AAD_DetectSoundSystemCb (void *_param, int _paramLen, void *_cbParam);


/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/


/*========================================================================================
	Implementation Group
========================================================================================*/
/**
 * Set a High Deviaton Level Value function.
*/
int AUD_AAD_SetHighDeviationMode (LX_AAD_HIGH_DEV_SET_T eHighDevMode)
{
    // Level_Off = 0; //  50Khz
    // Level_1       = 1; // 100Khz
    // Level_2       = 2; // 200Khz
    // Level_3       = 3; // 300Khz
    // Level_4       = 4; // 400Khz
    // Level_5       = 5; // 500Khz
    // Level_Auto= 6; // Auto
    //unsigned int HighDevLevel;

    AadCmdSetHighDevLevel filterMode;

    //Set a High Deviation Mode(Demod Filter)
    if (eHighDevMode.highDevLevel == LX_AAD_HIGH_DEV_LEVEL_OFF)
        filterMode.high_dev_level = 0;  //50Khz
    else if (eHighDevMode.highDevLevel == LX_AAD_HIGH_DEV_LEVEL_1)
        filterMode.high_dev_level = 1;  //100Khz
    else if (eHighDevMode.highDevLevel == LX_AAD_HIGH_DEV_LEVEL_2)
        filterMode.high_dev_level = 2;  //200Khz
    else if (eHighDevMode.highDevLevel == LX_AAD_HIGH_DEV_LEVEL_3)
        filterMode.high_dev_level = 4;  //400Khz
    else if (eHighDevMode.highDevLevel == LX_AAD_HIGH_DEV_LEVEL_4)
        filterMode.high_dev_level = 5;  //500Khz
    else
    {
        AAD_ERROR ("AUD_AAD_SetHighDeviationMode : HighDevLevel %d\n", eHighDevMode.highDevLevel);
        return RET_ERROR;
    }

    //Set high deviation level
    AUDIO_IMC_SendCmdParam (AAD_CMD_SET_HIGH_DEV_LEVEL, MODULE_AAD, sizeof (AadCmdSetHighDevLevel),
        &filterMode);
    AAD_DEBUG_TMP ("AUD_AAD_SetHighDeviationMode : HighDevLevel = %d\n", filterMode.high_dev_level);
    AAD_DEBUG ("AUD_AAD_SetHighDeviationMode : HighDevLevel = %d\n", filterMode.high_dev_level);

    return RET_OK;
}

/**
 * Set a Set EQ Info Set command function.
*/
int AUD_AAD_SetAudioEQMode (BOOLEAN bOnOff)
{
    //unsigned int eq_on;     /// default EQ On, 0 : EQ Off, 1 : EQ On
    AadCmdSetEQInfo setEQInfo;

    //Set EQ Info Set
    setEQInfo.eq_on = (UINT32) bOnOff;

    //Set a Set EQ Info Set command
    AUDIO_IMC_SendCmdParam (AAD_CMD_SET_EQ_INFO, MODULE_AAD, sizeof (AadCmdSetEQInfo), &setEQInfo);
    AAD_WARN ("AUD_AAD_SetAudioEQMode : eq_on = %d\n", setEQInfo.eq_on);

    return RET_OK;
}

/**
 * Set a A2 Band Setup function.
*/
int AUD_AAD_A2_SetBandSetup (void)
{
    AadCmdSetMNIDLevel thLevel;
    AadCmdSetAutoSoundMode autoSoundMode;

#ifdef ENABLE_AAD_TEST_MODE     //test only
#else

    //unsigned int mn_id_threshold_high;    //default 0x32
    //unsigned int mn_id_threshold_low;             //default 0x18
    //unsigned int mn_biid_threshold_high;  // default 0x2a
    //unsigned int mn_biid_threshold_low;   // default 0x0f

    //Set A2 threshold level
    thLevel.mn_id_threshold_high = g_stAudThresholdLevel.stereoIDMagHigh;
    thLevel.mn_id_threshold_low = g_stAudThresholdLevel.stereoIDMagLow;
    thLevel.mn_biid_threshold_high = AUD_BI_ID_MAGNITUDE_THRESHOLD_HI;
    thLevel.mn_biid_threshold_low = AUD_BI_ID_MAGNITUDE_THRESHOLD_LO;

    //Set MN ID Threshold command
    AUDIO_IMC_SendCmdParam (AAD_CMD_SET_MN_ID_LEVEL, MODULE_AAD, sizeof (AadCmdSetMNIDLevel),
        &thLevel);
    AAD_DEBUG_TMP ("AUD_AAD_A2_SetBandSetup : mn_id_threshold_level = %d\n",
        thLevel.mn_id_threshold_high);
#endif //#ifndef       ENABLE_AAD_TEST_MODE    //test only

    //  0 ; Auto Sound Mode Off
    //  1 ; Auto Sound Mode On
    //unsigned int auto_sound_mode;

    //Set Auto Sound Mode Off
    autoSoundMode.auto_sound_mode = 0;

    //Set Auto Sound Mode command
    AUDIO_IMC_SendCmdParam (AAD_CMD_SET_AUTO_SOUND_MODE, MODULE_AAD,
        sizeof (AadCmdSetAutoSoundMode), &autoSoundMode);
    AAD_DEBUG_TMP ("AUD_AAD_A2_SetBandSetup : auto_sound_mode = %d\n",
        autoSoundMode.auto_sound_mode);
    return RET_OK;
}

/**
 * Set a BTSC Band Setup function.
*/
int AUD_AAD_BTSC_SetBandSetup (void)
{
    AadCmdSetAutoSoundMode autoSoundMode;
    AadCmdSetPilotInfo pilotInfo;

    //  0 ; Auto Sound Mode Off
    //  1 ; Auto Sound Mode On
    //unsigned int auto_sound_mode;

    //Set Auto Sound Mode Off
    autoSoundMode.auto_sound_mode = 0;

    //Set Auto Sound Mode command
    AUDIO_IMC_SendCmdParam (AAD_CMD_SET_AUTO_SOUND_MODE, MODULE_AAD,
        sizeof (AadCmdSetAutoSoundMode), &autoSoundMode);
    AAD_DEBUG_TMP ("AUD_AAD_BTSC_SetBandSetup : auto_sound_mode = %d\n",
        autoSoundMode.auto_sound_mode);

    // 0 ; PAL-N Carrier 15.7342Khz, 1 : 15.625Khz
    // 0 ; Fixed Frequecy of SoC, 1 ; SAP carrier uses 5 times of Pilot PLL
    //unsigned int paln_mode;
    //unsigned int sap_freq_sel;

    //Set a PAL-M and Fixed Frequecy of SoC Mode.
    pilotInfo.paln_mode = 0;
    pilotInfo.sap_freq_sel = 0;

    //Set Pilot Info Mode command
    AUDIO_IMC_SendCmdParam (AAD_CMD_SET_PILOT_INFO, MODULE_AAD, sizeof (AadCmdSetPilotInfo),
        &pilotInfo);
    AAD_DEBUG_TMP ("AUD_AAD_BTSC_SetBandSetup : paln_mode = %d\n", pilotInfo.paln_mode);

    return RET_OK;
}

/**
 * Set a PAL Band Setup function.
*/
int AUD_AAD_PAL_SetBandSetup (void)
{
    AadCmdSetMNIDLevel thLevel;
    AadCmdSetAutoSoundMode autoSoundMode;

    //unsigned int mn_id_threshold_high;    //default 0x32
    //unsigned int mn_id_threshold_low;             //default 0x18
    //unsigned int mn_biid_threshold_high;  // default 0x2a
    //unsigned int mn_biid_threshold_low;   // default 0x0f

    //Set A2 threshold level
    thLevel.mn_id_threshold_high = g_stAudThresholdLevel.stereoIDMagHigh;
    thLevel.mn_id_threshold_low = g_stAudThresholdLevel.stereoIDMagLow;
    thLevel.mn_biid_threshold_high = AUD_BI_ID_MAGNITUDE_THRESHOLD_HI;
    thLevel.mn_biid_threshold_low = AUD_BI_ID_MAGNITUDE_THRESHOLD_LO;

    //Set MN ID Threshold command
    AUDIO_IMC_SendCmdParam (AAD_CMD_SET_MN_ID_LEVEL, MODULE_AAD, sizeof (AadCmdSetMNIDLevel),
        &thLevel);

    //  0 ; Auto Sound Mode Off
    //  1 ; Auto Sound Mode On
    //unsigned int auto_sound_mode;

    //Check a AJJA and India model for previous model.
    if ((g_eAudAadInitType == LX_AAD_INIT_DVB_AJJA_SELECT)
        || (g_eAudAadInitType == LX_AAD_INIT_DVB_CN_SELECT
            && g_i_eAudSystem == LX_AAD_SIF_SYSTEM_MN)
        || (g_eAudAadInitType == LX_AAD_INIT_DVB_IN_SELECT && g_bAudHighDevOnOff == TRUE))
    {
        //Set Auto Sound Mode Off
        autoSoundMode.auto_sound_mode = 0;
    }
    else
    {
        //Set Auto Sound Mode Off
        autoSoundMode.auto_sound_mode = 1;
    }

    //Set Auto Sound Mode command
    AUDIO_IMC_SendCmdParam (AAD_CMD_SET_AUTO_SOUND_MODE, MODULE_AAD,
        sizeof (AadCmdSetAutoSoundMode), &autoSoundMode);
    AAD_DEBUG_TMP ("AUD_AAD_PAL_SetBandSetup : auto_sound_mode = %d\n",
        autoSoundMode.auto_sound_mode);

    return RET_OK;
}

/**
 * Resume a Audio Sound System function after suspend.
*/
int AUD_AAD_ResumeBandSetup (LX_AAD_SIF_SOUNDSYSTEM_T eSoundSystem)
{
    //Reset a kmna2_mul21 value.
    g_ui32AudAadVolume.kmna2_mul21 = 0x1A6E1F;

    //Reset a kbtsc_mono_mul21 value.
    g_ui32AudAadVolume.kbtsc_mono_mul21 = 0x10AA3F;     //BTSC Mono

    //Set A2/BTSC mode
    if (eSoundSystem == LX_AAD_SIF_SYSTEM_MN)
    {
        //Check a BTSC audio system
        if (g_eAudAadInitType == LX_AAD_INIT_ATSC_BTSC_SELECT)
        {
            //Set a BTSC Band Setup
            (void) AUD_AAD_BTSC_SetBandSetup ();
        }
        else
        {
            //Set a A2 Band Setup
            (void) AUD_AAD_A2_SetBandSetup ();
        }
    }
    else
    {
        //Set a PAL Band Setup
        (void) AUD_AAD_PAL_SetBandSetup ();
    }

    /* Set a Deviaton Level. */
    (void) AUD_AAD_SetHighDeviationMode (g_eAudHighDevMode);

    //Set a Audio Sound System
    (void) AUD_AAD_SetSoundSystem (eSoundSystem);

    //Reset audio mode in channel is changed.
    g_o_eAudAudioMode = LX_ATV_GET_NTSC_BTSC_UNKNOWN;
    g_io_stAudStandardInfo.detectedStandard = LX_AAD_SIF_NOT_AVAILE;
    g_io_stAudStandardInfo.availability = LX_AAD_SIF_DETECTING_EXSISTANCE;

    AAD_DEBUG_TMP ("AUD_AAD_ResumeBandSetup : eSoundSystem = %d\n", eSoundSystem);
    return RET_OK;
}

/**
 * Set a Audio Sound System function.
*/
int AUD_AAD_SetSoundSystem (LX_AAD_SIF_SOUNDSYSTEM_T eSoundSystem)
{
    int eRetVal = RET_OK;

    AadCmdSetEQInfo setEQInfo;

    //unsigned int eq_on;     /// default EQ On, 0 : EQ Off, 1 : EQ On

    AadCmdSetBand bandMode;

    // BG = 0;
    // I  = 1;
    // DK = 2;
    // L  = 3;
    // MNA2 = 4;
    // BTSC = 5;
    // BG_MONO = 6;
    //unsigned int band;
    //unsigned int band_search_en;  //0; disable, 1 ; Once Search enable, 2; Continuous Search

    // Set a sound system as same as previous sound system if sound system is unknown.
    if (eSoundSystem == LX_AAD_SIF_SYSTEM_UNKNOWN)
        eSoundSystem = g_i_eAudSystem;

    switch (eSoundSystem)
    {
        case LX_AAD_SIF_SYSTEM_BG:
            //Set a PAL B India A2 Signal to surpress audio noise.
            if (g_eAudAadInitType == LX_AAD_INIT_DVB_IN_SELECT && g_bAudHighDevOnOff == TRUE)
            {
                //Set BG Audio Mode
                bandMode.band = 6;      //BG_MONO
                bandMode.band_search_en = 0;    //disable
            }
            else
            {
                //Set BG Audio Mode
                bandMode.band = 0;      //BG
                bandMode.band_search_en = 2;    //Continuous Search
            }
            break;

        case LX_AAD_SIF_SYSTEM_I:
            //Set I Audio Mode
            bandMode.band = 1;  //I
            bandMode.band_search_en = 0;        //disable
            break;

        case LX_AAD_SIF_SYSTEM_DK:
            //Set D/K Audio Mode
            bandMode.band = 2;  //D/K
            bandMode.band_search_en = 2;        //Continuous Search
            break;

        case LX_AAD_SIF_SYSTEM_L:
            //Set L Audio Mode
            bandMode.band = 3;  //L
            bandMode.band_search_en = 0;        //disable
            break;

        case LX_AAD_SIF_SYSTEM_MN:
            if (g_eAudAadInitType == LX_AAD_INIT_ATSC_BTSC_SELECT)
            {
                //Set BTSC Audio Mode
                bandMode.band = 5;      //BTSC
                bandMode.band_search_en = 0;    //disable
            }
            else
            {
                //Set A2 Audio Mode
                bandMode.band = 4;      //MNA2
                bandMode.band_search_en = 0;    //disable
            }
            break;

        case LX_AAD_SIF_SYSTEM_UNKNOWN:
        default:
            eRetVal = RET_INVALID_PARAMS;

            AAD_DEBUG_TMP ("AUD_AAD_SetSoundSystem : eSoundSystem = %d\n", eSoundSystem);
            return eRetVal;
    }

    /* Check a Audio EQ Mode Off Status. */
    if (g_bAudEQModeOnOff == FALSE)
    {
        //Set EQ Info Set
        setEQInfo.eq_on = (UINT32) g_bAudEQModeOnOff;

        //Set a Set EQ Info Set command
        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_EQ_INFO, MODULE_AAD, sizeof (AadCmdSetEQInfo),
            &setEQInfo);
        AAD_WARN ("AAD_CMD_SET_EQ_INFO : eq_on = %d\n", setEQInfo.eq_on);
    }

    //Set Analog Audio A2 Sound Mode command
    AUDIO_IMC_SendCmdParam (AAD_CMD_SET_BAND, MODULE_AAD, sizeof (AadCmdSetBand), &bandMode);

    AAD_DEBUG_TMP ("AUD_AAD_SetSoundSystem : band = %d, search = %d\n", bandMode.band,
        bandMode.band_search_en);

    return eRetVal;
}

/**
 * Set a Audio Sound Ouput Mode function.
*/
int AUD_AAD_SetSoundOutputMode (LX_ATV_AUDIO_MODE_SET_T eAudioModeSet)
{
    //Set a Audio Ouput Mode
    if ((eAudioModeSet == LX_ATV_SET_NTSC_A2_MONO) || (eAudioModeSet == LX_ATV_SET_NTSC_A2_STEREO)
        || (eAudioModeSet == LX_ATV_SET_NTSC_A2_SAP)
        || (eAudioModeSet == LX_ATV_SET_NTSC_A2_UNKNOWN))
    {
        //Set a M/N A2 sound output mode
        _AUD_AAD_SetMNA2SoundOutputMode (eAudioModeSet);
    }
    else if ((eAudioModeSet == LX_ATV_SET_PAL_MONO) || (eAudioModeSet == LX_ATV_SET_PAL_STEREO)
        || (eAudioModeSet == LX_ATV_SET_PAL_DUALI) || (eAudioModeSet == LX_ATV_SET_PAL_DUALII)
        || (eAudioModeSet == LX_ATV_SET_PAL_DUALI_II)
        || (eAudioModeSet == LX_ATV_SET_PAL_MONO_FORCED)
        || (eAudioModeSet == LX_ATV_SET_PAL_STEREO_FORCED)
        || (eAudioModeSet == LX_ATV_SET_PAL_UNKNOWN))
    {
        //Set a PAL A2 sound output mode
        _AUD_AAD_SetPALA2SoundOutputMode (eAudioModeSet);
    }
    else if ((eAudioModeSet == LX_ATV_SET_NTSC_BTSC_MONO)
        || (eAudioModeSet == LX_ATV_SET_NTSC_BTSC_STEREO)
        || (eAudioModeSet == LX_ATV_SET_NTSC_BTSC_SAP_MONO)
        || (eAudioModeSet == LX_ATV_SET_NTSC_BTSC_SAP_STEREO)
        || (eAudioModeSet == LX_ATV_SET_NTSC_BTSC_UNKNOWN))
    {
        //Set a BTSC sound output mode
        _AUD_AAD_SetBTSCSoundOutputMode (eAudioModeSet);
    }
    else if ((eAudioModeSet == LX_ATV_SET_PAL_NICAM_MONO)
        || (eAudioModeSet == LX_ATV_SET_PAL_NICAM_STEREO)
        || (eAudioModeSet == LX_ATV_SET_PAL_NICAM_DUALI)
        || (eAudioModeSet == LX_ATV_SET_PAL_NICAM_DUALII)
        || (eAudioModeSet == LX_ATV_SET_PAL_NICAM_DUALI_II)
        || (eAudioModeSet == LX_ATV_SET_PAL_NICAM_MONO_FORCED)
        || (eAudioModeSet == LX_ATV_SET_PAL_NICAM_STEREO_FORCED)
        || (eAudioModeSet == LX_ATV_SET_PAL_NICAM_DUAL_FORCED))
    {
        //Set a PAL NICAM sound output mode
        _AUD_AAD_SetNICAMSoundOutputMode (eAudioModeSet);
    }
    else
    {
        return RET_INVALID_PARAMS;
    }

    return RET_OK;
}

/**
 * Set A2 threshold level function.
*/
int AUD_AAD_A2_SetThresholdLevel (LX_AAD_SIF_THRESHOLD_T level)
{
    AadCmdSetMNIDLevel thLevel;

    //Copy A2 Threshold Level by chip revision(This value is decided by experimental result in PT measurement.
    //M17 A0 :      0x168: 0x12, 0x16C: 0x0E
    //Set a A2 threshold level, UI Default 11(0xB), 2016.12.16(0x14/0x0F)
    //Set a A2 threshold level, UI Default 11(0xB), 2017.05.11(0x11/0x0F)
    thLevel.mn_id_threshold_high = 0x06 + level.stereoIDMagHigh;        //0x07 = 0x12 - 0x0B, 0x09 = 0x14 - 0x0B, 0x06 = 0x11 - 0x0B
    thLevel.mn_id_threshold_low = 0x04 + level.stereoIDMagLow;  //0x03 = 0x0E - 0x0B, 0x04 = 0x0F - 0x0B, 0x04 = 0x0F - 0x0B
    thLevel.mn_biid_threshold_high = AUD_BI_ID_MAGNITUDE_THRESHOLD_HI;
    thLevel.mn_biid_threshold_low = AUD_BI_ID_MAGNITUDE_THRESHOLD_LO;

    //Set MN ID Threshold command
    AUDIO_IMC_SendCmdParam (AAD_CMD_SET_MN_ID_LEVEL, MODULE_AAD, sizeof (AadCmdSetMNIDLevel),
        &thLevel);
    AAD_DEBUG_TMP ("AUD_AAD_A2_SetThresholdLevel : mn_id_threshold_high = 0x%02X\n",
        thLevel.mn_id_threshold_high);
    AAD_DEBUG_TMP ("AUD_AAD_A2_SetThresholdLevel : mn_id_threshold_low  = 0x%02X\n",
        thLevel.mn_id_threshold_low);

    //Copy A2 Threshold Level
    g_stAudThresholdLevel.stereoIDMagHigh = thLevel.mn_id_threshold_high;
    g_stAudThresholdLevel.stereoIDMagLow = thLevel.mn_id_threshold_low;
    AAD_WARN
        ("AUD_AAD_A2_SetThresholdLevel(%2d) : mn_id_threshold_high = 0x%2X, mn_id_threshold_low = 0x%2X\n",
        level.stereoIDMagHigh, g_stAudThresholdLevel.stereoIDMagHigh,
        g_stAudThresholdLevel.stereoIDMagLow);

    return RET_OK;
}

/**
 * Set NICAM threshold level function.
*/
int AUD_AAD_NICAM_SetThresholdLevel (LX_AAD_SIF_THRESHOLD_T level)
{
    //unsigned int nicam_error_threshold_high;      //default 0x50
    //unsigned int nicam_error_threshold_low;       //default 0x30

    AadCmdSetNICAMErrorLevel thLevel;

    //Set a NICAM threshold level
    thLevel.nicam_error_threshold_high = level.nicamErrorRateHigh;
    thLevel.nicam_error_threshold_low = level.nicamErrorRateLow;

    //Set A2 Threshold Level
    AUDIO_IMC_SendCmdParam (AAD_CMD_SET_NICAM_ERROR_LEVEL, MODULE_AAD,
        sizeof (AadCmdSetNICAMErrorLevel), &thLevel);
    AAD_DEBUG_TMP ("AUD_AAD_NICAM_SetThresholdLevel : nicam_error_threshold_high = %d\n",
        thLevel.nicam_error_threshold_high);
    AAD_DEBUG_TMP ("AUD_AAD_NICAM_SetThresholdLevel : nicam_error_threshold_low  = %d\n",
        thLevel.nicam_error_threshold_low);

    //Copy NICAM Threshold Level
    g_stAudThresholdLevel.nicamErrorRateHigh = thLevel.nicam_error_threshold_high;
    g_stAudThresholdLevel.nicamErrorRateLow = thLevel.nicam_error_threshold_low;
    AAD_DEBUG
        ("AUD_AAD_NICAM_SetThresholdLevel : nicamErrorRateHigh = %d, nicamErrorRateLow = %d\n",
        g_stAudThresholdLevel.nicamErrorRateHigh, g_stAudThresholdLevel.nicamErrorRateLow);

    return RET_OK;
}

/**
 * Detect Automatic Sound System function.
*/
int AUD_AAD_DetectAutomaticSoundSystem (LX_AAD_SIF_SOUNDSYSTEM_T eSoundSystem,
    AUD_AAD_INFO_T * pAadInfo)
{
    int eRetVal = RET_OK;

    AadCmdSetBandDetect bandDetect;

    UINT8 *debugString[6] = { "BG", "I ", "DK", "L ", "MN", "UNKNOWN" };

    //unsigned int band_detect_en;        // 0 : disable, 1 : enable
    //unsigned int band_4P5;              // 0 : BTSC ,   1 : KOREA, 2 : Other
    //unsigned int band_6P5;              // 0 : SECAM_L, 1 : DK
    bandDetect.band_detect_en = 1;
    bandDetect.band_4P5 = 3;
    bandDetect.band_6P5 = 2;

    //Check a sound system
    switch (eSoundSystem)
    {
        case LX_AAD_SIF_SYSTEM_BG:
        case LX_AAD_SIF_SYSTEM_I:
            break;

        case LX_AAD_SIF_SYSTEM_DK:
            bandDetect.band_6P5 = 1;
            break;

        case LX_AAD_SIF_SYSTEM_L:
            bandDetect.band_6P5 = 0;
            break;

        case LX_AAD_SIF_SYSTEM_MN:

            //Check a M/N audio system
            if (g_eAudAadInitType == LX_AAD_INIT_ATSC_BTSC_SELECT)
                bandDetect.band_4P5 = 0;        //BTSC
            else if (g_eAudAadInitType == LX_AAD_INIT_ATSC_A2_SELECT)
                bandDetect.band_4P5 = 1;        //Korea
            else
                bandDetect.band_4P5 = 2;        //Other
            break;

        case LX_AAD_SIF_SYSTEM_UNKNOWN:
            bandDetect.band_4P5 = 2;    //Other
            bandDetect.band_6P5 = 1;    //DK
            break;

        default:
            eRetVal = RET_INVALID_PARAMS;

            AAD_ERROR ("AUD_AAD_DetectAutomaticSoundSystem : eSoundSystem %d\n", eSoundSystem);
            return eRetVal;

            //May be we can implement after complete all system test
            break;
    }

    //Register a audio aad event.
    (void) AUD_AAD_RegisterEvent (pAadInfo);

    //Set Audio Band Detect command
    AUDIO_IMC_SendCmdParam (AAD_CMD_SET_BAND_DETECT, MODULE_AAD, sizeof (AadCmdSetBandDetect),
        &bandDetect);
    AAD_DEBUG_TMP ("AUD_AAD_DetectAutomaticSoundSystem : band_detect_en = %d\n",
        bandDetect.band_detect_en);

    //Check a audio aad event.
    eRetVal = _AUD_AAD_CheckSoundSystemDetection (pAadInfo);

    //Sanity check for debug print
    if (eSoundSystem > LX_AAD_SIF_SYSTEM_MN)
        eSoundSystem = LX_AAD_SIF_SYSTEM_MN + 1;

    AAD_PRINT ("AUD_AAD_DetectAutomaticSoundSystem : eSoundSystem %d(%s)\n", eSoundSystem,
        debugString[eSoundSystem]);
    return eRetVal;
}

/**
 * Detects a PAL Audio Signal Strength After ASD fails to Scan Audio Signal.
 * @see
*/
int AUD_AAD_DetectSoundSystemCommandWait (LX_AAD_SIF_SOUNDSYSTEM_T eSoundSystem,
    AUD_AAD_INFO_T * pAadInfo)
{
    UINT32 ui32SoundStatus, ui32Car1Good;
    struct AUD_AAD_STATUS aad_status;

    //Disable a Automatic Audio Ouput Mode
    if (eSoundSystem == LX_AAD_SIF_SYSTEM_MN)
    {
        //Check a BTSC audio system
        if (g_eAudAadInitType == LX_AAD_INIT_ATSC_BTSC_SELECT)
        {
            //Set a BTSC sound output mode
            _AUD_AAD_SetBTSCSoundOutputMode (LX_ATV_SET_NTSC_BTSC_UNKNOWN);
        }
        else
        {
            //Set a M/N A2 sound output mode
            _AUD_AAD_SetMNA2SoundOutputMode (LX_ATV_SET_NTSC_A2_UNKNOWN);
        }
    }
    else
    {
        //Set a PAL NICAM sound output mode
        _AUD_AAD_SetNICAMSoundOutputMode (LX_ATV_SET_PAL_UNKNOWN);
    }

    //Register a audio aad event.
    (void) AUD_AAD_RegisterEvent (pAadInfo);

    //Set a Audio Sound System
    (void) AUD_AAD_SetSoundSystem (eSoundSystem);

    //Check a each sound system.
    if (eSoundSystem == LX_AAD_SIF_SYSTEM_DK || eSoundSystem == LX_AAD_SIF_SYSTEM_L)
    {
        //Wait to read signal strength
        AUD_AAD_SIF_TIME_DELAY_MS (SIGNAL_QUALITY_DELAY_MANUAL_DK);     //700 ms
    }
    else if (eSoundSystem == LX_AAD_SIF_SYSTEM_BG)
    {
        //Wait to read signal strength
        AUD_AAD_SIF_TIME_DELAY_MS (SIGNAL_QUALITY_DELAY_MANUAL_BG);     //500 ms
    }
    else                        //I, M/N
    {
        //Wait to read signal strength
        AUD_AAD_SIF_TIME_DELAY_MS (SIGNAL_QUALITY_DELAY_MANUAL_I);      //300 ms
    }

    //Read status register
    *(unsigned int *) &aad_status = AUD_IPCREG (AAD_STATUS);
    ui32Car1Good = aad_status.car1_good;
    ui32SoundStatus = aad_status.sound_status;

    //Check a Primary Carrier Status to detect PAL B/G, I, D/K, M/N Signal
    if (ui32Car1Good == 1 || ui32SoundStatus == AUD_AAD_SNR_GOOD)
        AAD_INFO ("System = %d : Pri Car. or NICAM Detected(aud_aad_status = 0x%02X)\n",
            eSoundSystem, *(unsigned int *) &aad_status);
    else                        //Wait to read signal strength
        AUD_AAD_SIF_TIME_DELAY_MS (AUD_SIGNAL_QUALITY_DELAY_300MS);

    return RET_OK;
}

/**
 * Register Event for Notification.
 * @param 	pAadInfo		[in] audio aad information.
 * @param 	pFuncImcNoti	[in] pointer to callback function.
 * @param 	allocMod		[in] allocated module.
 * @param 	event			[in] event.
 * @return 	void.
 * @see		.
 */
int AUD_AAD_RegisterEvent (AUD_AAD_INFO_T * pAadInfo)
{
    UINT32 actionID;

    //Cancel a previous event.
    AUDIO_IMC_RemoveAllEvent (pAadInfo->alloc_dev);

    //Register a audio aad event
    actionID = AUDIO_IMC_RegisterEvent (pAadInfo->alloc_dev, (void *) pAadInfo,
        _AUD_AAD_DetectSoundSystemCb, MODULE_AAD, AAD_EVT_DONE_BAND_SEARCH, IMC_ACTION_REPEAT, 1);

    AUD_KDRV_IMC_NOTI ("ev(0x%x) actID(0x%x), mod(0x%x).\n", AAD_EVT_DONE_BAND_SEARCH, actionID,
        MODULE_AAD);
    return RET_OK;
}

int AUD_AAD_SetDataDrop (bool on_off)
{
    AadCmdDataDrop param = { };

    param.drop = on_off;

    AUDIO_IMC_SendCmdParam (AAD_CMD_DATA_DROP, MODULE_AAD, sizeof (AadCmdDataDrop), &param);

    return RET_OK;
}

/******************************************************************************
    Static Function Definitions
******************************************************************************/
/**
 * Set a Audio M/N A2 Sound Ouput Mode function.
*/
static void _AUD_AAD_SetMNA2SoundOutputMode (LX_ATV_AUDIO_MODE_SET_T eAudioModeSet)
{
    AadCmdSetAutoSoundMode autoSoundMode;
    AadCmdSetA2SoundMode a2SoundMode;

    //  0 ; Auto Sound Mode Off
    //  1 ; Auto Sound Mode On
    //unsigned int auto_sound_mode;

    //Set Auto Sound Mode Off
    autoSoundMode.auto_sound_mode = 0;

    //Set Auto Sound Mode command
    AUDIO_IMC_SendCmdParam (AAD_CMD_SET_AUTO_SOUND_MODE, MODULE_AAD,
        sizeof (AadCmdSetAutoSoundMode), &autoSoundMode);
    AAD_DEBUG_TMP ("_AUD_AAD_SetMNA2SoundOutputMode : auto_sound_mode = %d\n",
        autoSoundMode.auto_sound_mode);

    //      0 ; Mono
    //      1 ; Stereo
    //      2 ; A(for Bilingual Main)
    //      3 ; B(for Bilingual Sub)
    //      4 ; A+B(for Bilingual Main+Sub/2)
    //unsigned int a2_sound_mode;

    //Check a Mono/Stereo/Bilingual Mode
    if (eAudioModeSet == LX_ATV_SET_NTSC_A2_MONO)
    {
        //Check a Bilingual Mode for A2 mode
        if (g_o_eAudAudioMode == LX_ATV_GET_NTSC_A2_SAP)
            a2SoundMode.a2_sound_mode = 2;      //      2 ; A(for Bilingual Main)
        else
            a2SoundMode.a2_sound_mode = 0;      //      0 ; Mono
    }
    else if (eAudioModeSet == LX_ATV_SET_NTSC_A2_STEREO)
    {
        a2SoundMode.a2_sound_mode = 1;  //      1 ; Stereo
    }
    else
    {
        //Check a Bilingual Mode for A2 mode
        if (eAudioModeSet == LX_ATV_SET_NTSC_A2_SAP)
            a2SoundMode.a2_sound_mode = 3;      //      3 ; B(for Bilingual Sub)
        else                    //Mono
            a2SoundMode.a2_sound_mode = 0;      //      0 ; Mono
    }

    //Set A2 Sound Mode
    AUDIO_IMC_SendCmdParam (AAD_CMD_SET_A2_SOUND_MODE, MODULE_AAD, sizeof (AadCmdSetA2SoundMode),
        &a2SoundMode);
    AAD_DEBUG_TMP ("_AUD_AAD_SetMNA2SoundOutputMode : a2_sound_mode = %d\n",
        a2SoundMode.a2_sound_mode);

    return;
}

/**
 * Set a Audio A2 Sound Ouput Mode function.
*/
static void _AUD_AAD_SetPALA2SoundOutputMode (LX_ATV_AUDIO_MODE_SET_T eAudioModeSet)
{
    AadCmdSetAutoSoundMode autoSoundMode;
    AadCmdSetA2SoundMode a2SoundMode;

    //  0 ; Auto Sound Mode Off
    //  1 ; Auto Sound Mode On
    //unsigned int auto_sound_mode;

    //Check a AJJA model for previous model.
    if ((g_eAudAadInitType == LX_AAD_INIT_DVB_AJJA_SELECT)
        || (g_eAudAadInitType == LX_AAD_INIT_DVB_CN_SELECT
            && g_i_eAudSystem == LX_AAD_SIF_SYSTEM_MN))
    {
        //Set Auto Sound Mode Off
        autoSoundMode.auto_sound_mode = 0;
    }
    else if ((eAudioModeSet == LX_ATV_SET_PAL_MONO_FORCED)
        || (eAudioModeSet == LX_ATV_SET_PAL_STEREO_FORCED)
        || (eAudioModeSet == LX_ATV_SET_PAL_UNKNOWN))
    {
        //Set Auto Sound Mode Off
        autoSoundMode.auto_sound_mode = 0;
    }
    else
    {
        //Set Auto Sound Mode Off
        autoSoundMode.auto_sound_mode = 1;
    }

    //Set Auto Sound Mode command
    AUDIO_IMC_SendCmdParam (AAD_CMD_SET_AUTO_SOUND_MODE, MODULE_AAD,
        sizeof (AadCmdSetAutoSoundMode), &autoSoundMode);
    AAD_DEBUG_TMP ("_AUD_AAD_SetPALA2SoundOutputMode : auto_sound_mode = %d\n",
        autoSoundMode.auto_sound_mode);

    //      0 ; Mono
    //      1 ; Stereo
    //      2 ; A(for Bilingual Main)
    //      3 ; B(for Bilingual Sub)
    //      4 ; A+B(for Bilingual Main+Sub/2)
    //unsigned int a2_sound_mode;

    //Check a Mono/Stereo/Bilingual Mode
    if (eAudioModeSet == LX_ATV_SET_PAL_MONO)
    {
        a2SoundMode.a2_sound_mode = 0;  //      0 ; Mono
    }
    else if (eAudioModeSet == LX_ATV_SET_PAL_STEREO)
    {
        a2SoundMode.a2_sound_mode = 1;  //      1 ; Stereo
    }
    else
    {
        //Check a Bilingual Mode for PAL Dual  mode
        if ((eAudioModeSet == LX_ATV_SET_PAL_DUALI) || (eAudioModeSet == LX_ATV_SET_PAL_DUALII)
            || (eAudioModeSet == LX_ATV_SET_PAL_DUALI_II))
        {
            if (eAudioModeSet == LX_ATV_SET_PAL_DUALI)
                a2SoundMode.a2_sound_mode = 2;  //      2 ; A(for Bilingual Main)
            else if (eAudioModeSet == LX_ATV_SET_PAL_DUALII)
                a2SoundMode.a2_sound_mode = 3;  //      3 ; B(for Bilingual Sub)
            else
                a2SoundMode.a2_sound_mode = 4;  //      4 ; A+B(for Bilingual Main+Sub/2)
        }
        else                    //Mono
        {
            a2SoundMode.a2_sound_mode = 0;      //      0 ; Mono
        }
    }

    //Set A2 Sound Mode
    AUDIO_IMC_SendCmdParam (AAD_CMD_SET_A2_SOUND_MODE, MODULE_AAD, sizeof (AadCmdSetA2SoundMode),
        &a2SoundMode);
    AAD_DEBUG_TMP ("_AUD_AAD_SetPALA2SoundOutputMode : a2_sound_mode = %d\n",
        a2SoundMode.a2_sound_mode);

    return;
}

/**
 * Set a Audio Sound Ouput Mode function.
*/
static void _AUD_AAD_SetBTSCSoundOutputMode (LX_ATV_AUDIO_MODE_SET_T eAudioModeSet)
{
    AadCmdSetAutoSoundMode autoSoundMode;
    AadCmdSetBTSCSoundMode btscSoundMode;

    //  0 ; Auto Sound Mode Off
    //  1 ; Auto Sound Mode On
    //unsigned int auto_sound_mode;

    //Set Auto Sound Mode Off
    autoSoundMode.auto_sound_mode = 0;

    //Set Auto Sound Mode command
    AUDIO_IMC_SendCmdParam (AAD_CMD_SET_AUTO_SOUND_MODE, MODULE_AAD,
        sizeof (AadCmdSetAutoSoundMode), &autoSoundMode);
    AAD_DEBUG_TMP ("_AUD_AAD_SetBTSCSoundOutputMode : auto_sound_mode = %d\n",
        autoSoundMode.auto_sound_mode);

    //  0 ; Mono
    //  1 ; Stereo
    //  2 ; SAP
    //unsigned int btsc_sound_mode;

    if (eAudioModeSet == LX_ATV_SET_NTSC_BTSC_MONO || eAudioModeSet == LX_ATV_SET_NTSC_BTSC_UNKNOWN)
        btscSoundMode.btsc_sound_mode = 0;      //      0 ; Mono
    else if (eAudioModeSet == LX_ATV_SET_NTSC_BTSC_STEREO)
        btscSoundMode.btsc_sound_mode = 1;      //      1 ; Stereo
    else
        btscSoundMode.btsc_sound_mode = 2;      //      2 ; SAP

    //Set BTSC Sound Mode
    AUDIO_IMC_SendCmdParam (AAD_CMD_SET_BTSC_SOUND_MODE, MODULE_AAD,
        sizeof (AadCmdSetBTSCSoundMode), &btscSoundMode);
    AAD_DEBUG_TMP ("AUD_AAD_SetSoundOutputMode : btsc_sound_mode = %d\n",
        btscSoundMode.btsc_sound_mode);

    return;
}

/**
 * Set a Audio Sound Ouput Mode function.
*/
static void _AUD_AAD_SetNICAMSoundOutputMode (LX_ATV_AUDIO_MODE_SET_T eAudioModeSet)
{
    AadCmdSetHighDevLevel filterMode;
    AadCmdSetAutoSoundMode autoSoundMode;
    AadCmdSetNICAMSoundMode nicamSoundMode;

    //  0 ; Auto Sound Mode Off
    //  1 ; Auto Sound Mode On
    //unsigned int auto_sound_mode;

    //Check a AJJA model for previous model.
    if (g_eAudAadInitType == LX_AAD_INIT_DVB_AJJA_SELECT)
        autoSoundMode.auto_sound_mode = 0;      //Disable
    else if (g_eAudAadInitType == LX_AAD_INIT_DVB_CN_SELECT
        && g_i_eAudSystem == LX_AAD_SIF_SYSTEM_MN)
        autoSoundMode.auto_sound_mode = 0;      //Disable
    else if ((eAudioModeSet == LX_ATV_SET_PAL_NICAM_MONO_FORCED)
        || (eAudioModeSet == LX_ATV_SET_PAL_NICAM_STEREO_FORCED)
        || (eAudioModeSet == LX_ATV_SET_PAL_NICAM_DUAL_FORCED))
        autoSoundMode.auto_sound_mode = 0;      //Disable
    else
        autoSoundMode.auto_sound_mode = 1;      //Enable

    //Set Auto Sound Mode command
    AUDIO_IMC_SendCmdParam (AAD_CMD_SET_AUTO_SOUND_MODE, MODULE_AAD,
        sizeof (AadCmdSetAutoSoundMode), &autoSoundMode);
    AAD_DEBUG_TMP ("_AUD_AAD_SetNICAMSoundOutputMode : auto_sound_mode = %d\n",
        autoSoundMode.auto_sound_mode);

    //      0 ; AM/FM - Mono
    //      1 ; Nicam - Mono
    //      2 ; Nicam - Stereo
    //      3 ; Nicam - A(for Bilingual Main)
    //      4 ; Nicam - B(for Bilingual Sub)
    //      5 ; Nicam - A+B(for Bilingual Main+Sub/2)
    //unsigned int nicam_sound_mode;

    //Check a Bilingual Mode
    if (eAudioModeSet == LX_ATV_SET_PAL_NICAM_MONO)
        nicamSoundMode.nicam_sound_mode = 1;    //      1 ; Nicam - Mono
    else if (eAudioModeSet == LX_ATV_SET_PAL_NICAM_STEREO)
        nicamSoundMode.nicam_sound_mode = 2;    //      2 ; Nicam - Stereo
    else if (eAudioModeSet == LX_ATV_SET_PAL_NICAM_DUALI)
        nicamSoundMode.nicam_sound_mode = 3;    //      3 ; Nicam - A(for Bilingual Main)
    else if (eAudioModeSet == LX_ATV_SET_PAL_NICAM_DUALII)
        nicamSoundMode.nicam_sound_mode = 4;    //      4 ; Nicam - B(for Bilingual Sub)
    else if (eAudioModeSet == LX_ATV_SET_PAL_NICAM_DUALI_II)
        nicamSoundMode.nicam_sound_mode = 5;    //      5 ; Nicam - A+B(for Bilingual Main+Sub/2)
    else
        nicamSoundMode.nicam_sound_mode = 0;    //      0 ; AM/FM - Mono

    //Set A2 Sound Mode
    AUDIO_IMC_SendCmdParam (AAD_CMD_SET_NICAM_SOUND_MODE, MODULE_AAD,
        sizeof (AadCmdSetNICAMSoundMode), &nicamSoundMode);
    AAD_DEBUG_TMP ("AUD_AAD_SetSoundOutputMode : nicam_sound_mode = %d\n",
        nicamSoundMode.nicam_sound_mode);

    //Demod Filter: 100kHz lowpass to reduce forced mono sweep noise in PAL B/G NICAM signal.(2014.04.12)
    if ((g_i_eAudSystem == LX_AAD_SIF_SYSTEM_BG)
        && (eAudioModeSet == LX_ATV_SET_PAL_NICAM_MONO_FORCED
            || eAudioModeSet == LX_ATV_SET_PAL_NICAM_STEREO_FORCED
            || eAudioModeSet == LX_ATV_SET_PAL_NICAM_DUAL_FORCED))
    {
        //Set a High Deviation Mode(Demod Filter)
        filterMode.high_dev_level = 0;  //50Khz
    }
    else
    {
        //Set a High Deviation Mode(Demod Filter)
        filterMode.high_dev_level = g_eAudHighDevMode.highDevLevel;
    }

    //Set high deviation level
    //AUDIO_IMC_SendCmdParam(AAD_CMD_SET_HIGH_DEV_LEVEL, MODULE_AAD, sizeof(AadCmdSetHighDevLevel), &filterMode);
    AAD_DEBUG_TMP ("AUD_AAD_SetSoundOutputMode : high_dev_level = %d\n", filterMode.high_dev_level);
    return;
}

/**
 * Checks and Waits a Audio AAD ASD function.
 * @see
*/
static SINT32 _AUD_AAD_CheckSoundSystemDetection (AUD_AAD_INFO_T * pAadInfo)
{
    int eRetVal = RET_OK;

    UINT64 start, elapsed;

    AadCmdSetBandDetect bandDetect;

    AAD_DEBUG_TMP ("Wait %d ms for ASD to complete!!!\n", AUD_ASD_TIMEOUT_DELAY);
    AAD_DEBUG ("Wait %d ms for ASD to complete!!!\n", AUD_ASD_TIMEOUT_DELAY);

    //Get a current mili-second time
    start = jiffies;

    /* Reset AUD_AAD_ASD_Task_waitq_flag value */
    AUD_AAD_ASD_Task_waitq_flag = 0;

    //Wait timeout to do ASD function.
    wait_event_interruptible_timeout (AUD_AAD_ASD_Task_wait, AUD_AAD_ASD_Task_waitq_flag != 0,
        msecs_to_jiffies (AUD_ASD_TIMEOUT_DELAY));

    //Get a elapsed mili-second time
    elapsed = (UINT32) jiffies_to_msecs (jiffies - start);

    //Check Audio AAD ASD status.
    if (AUD_AAD_ASD_Task_waitq_flag == 1)
    {
        eRetVal = RET_OK;
        AAD_DEBUG ("ASD is completed in %3d ms.\n", (UINT32) elapsed);
    }
    else
    {
        //unsigned int band_detect_en;            // 0 : disable, 1 : enable
        //unsigned int band_4P5;                          // 0 : BTSC ,   1 : KOREA, 2 : Other
        //unsigned int band_6P5;                          // 0 : SECAM_L, 1 : DK
        bandDetect.band_detect_en = 0;
        bandDetect.band_4P5 = 3;
        bandDetect.band_6P5 = 2;

        //Set Audio Band Detect command
        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_BAND_DETECT, MODULE_AAD, sizeof (AadCmdSetBandDetect),
            &bandDetect);
        AAD_DEBUG_TMP ("AUD_AAD_DetectAutomaticSoundSystem : band_detect_en = %d\n",
            bandDetect.band_detect_en);

        AAD_DEBUG ("ASD is timeout in %3d ms.\n", (UINT32) elapsed);
    }

    AAD_PRINT ("_AUD_AAD_CheckSoundSystemDetection\n");
    return eRetVal;
}

/**
 * callback function to notify audio aad system detect action.
 * @see		_AUD_AAD_RegisterEvent().
 */
static SINT32 _AUD_AAD_DetectSoundSystemCb (void *_param, int _paramLen, void *_cbParam)
{
    UINT32 sifSystem;

    AUD_AAD_INFO_T *pAadInfo = (AUD_AAD_INFO_T *) _cbParam;

    LX_AAD_SIF_SOUNDSYSTEM_T eSoundSystem;

    AadCmdSetNICAMSystem nicamMode;
    AadEvtResultSystem *pAadEvtResultSystem = (AadEvtResultSystem *) _param;

    //unsigned int    system ;      ///< 0x0 : BG A2, 0x1 : BG FM-Mono/NICAM, 0x2 : L FM-Mono/NICAM, 0x3 : I FM-Mono/NICAM
    ///< 0x4 : DK1 FM-Stereo, 0x5 : DK2 FM-Stereo, 0x6 : DK3 FM-Stereo, 0x7 : DK  FM-Mono/NICAM
    ///< 0x8 : MN A2, 0xA : MN BTSC, 0xF : Unknown System

    if (_paramLen != sizeof (AadEvtResultSystem))
    {
        AAD_ERROR ("AAD Result Sysytem Error : Param Length Error[Expected:%zd][Input:%d]\n",
            sizeof (AadEvtResultSystem), _paramLen);
        return RET_ERROR;
    }

    //  0 ; Others
    //  1 ; Nicam
    //Check a NICAM Audio System
    if ((pAadEvtResultSystem->system >= 1 && pAadEvtResultSystem->system <= 3)
        || (pAadEvtResultSystem->system == 7))
        nicamMode.nicam_system = 1;
    else
        nicamMode.nicam_system = 0;

    //Check a previous NICAM Audio System.
    if (pAadInfo->bSetNicamSystem != nicamMode.nicam_system)
    {
        //Set NICAM System command
        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_NICAM_SYSTEM, MODULE_AAD, sizeof (AadCmdSetNICAMSystem),
            &nicamMode);
        AAD_DEBUG_TMP ("_AUD_AAD_DetectSoundSystemCb : nicamMode.nicam_system = %d\n",
            nicamMode.nicam_system);
        AUD_KDRV_ERROR ("_AUD_AAD_DetectSoundSystemCb(NICAM) : %d => %d\n",
            pAadInfo->bSetNicamSystem, nicamMode.nicam_system);

        //Update NICAM Audio System
        pAadInfo->bSetNicamSystem = nicamMode.nicam_system;
    }

    //Check a Band Detect Started.
    if (AUD_AAD_ASD_Task_waitq_flag == 0)
    {
        //Signal ASD is completed.
        AUD_AAD_ASD_Task_waitq_flag = 1;
        wake_up_interruptible (&AUD_AAD_ASD_Task_wait);
    }

    //Save a audio aad system detect.
    pAadInfo->ui32DetectedSystem = pAadEvtResultSystem->system;

    AUD_KDRV_IMC_NOTI ("DetectSoundSystemCb : system(%d)\n", pAadEvtResultSystem->system);
    AUD_KDRV_ERROR ("DetectSoundSystemCb : system(%d)\n", pAadEvtResultSystem->system);

    //Get a audio system to be detected.
    eSoundSystem = AUD_AAD_GetSoundSystem (&sifSystem);

    //Check a audio system to be detected.
    if (eSoundSystem != g_i_eAudSystem)
        AUD_KDRV_ERROR
            ("DetectSoundSystemCb : eSoundSystem(%d), g_i_eAudSystem(%d), g_i_eAudStandard(%d)\n",
            eSoundSystem, g_i_eAudSystem, g_i_eAudStandard);

    return RET_OK;
}
