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
 *  AAD core driver functions.
 *	aad device will teach you how to make device driver with new platform.
 *
 *  @author		JongSang Oh (jongsang.oh@lge.com)
 *  version		1.0
 *  @date		2016.01.29
 *  note		Additional information.
 *
 *  @addtogroup lg1150_audio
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
#include <linux/mutex.h>
#include <asm/uaccess.h>
#include <asm/io.h>
#include "os_util.h"            //for alloc functions
#include <linux/kthread.h>

#include "audio_aad_coredrv.h"
#include "audio_cfg.h"
#include "audio_drv_hal.h"

#include "debug_util.h"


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
//define Audio AAD device info.
AUDIO_AAD_DEVICE_T g_audio_aad_device = { FALSE, FALSE, FALSE };

//define Audio AAD debug info.
int g_audio_aad_debug_fd;

//This value is set by Suspend and Resume.
BOOLEAN g_bAudAadSuspended = FALSE;

//This value is set by Suspend and Resume for Band Setup.
BOOLEAN g_bAudAadBandSetup = FALSE;

//semaphore for AAD Module
DEFINE_MUTEX (g_AUD_AAD_Sema);

//This value is set by AAD_SIF_InitModule function.
LX_AAD_INIT_TYPE_T g_eAudAadInitType = LX_AAD_INIT_TYPE_NONE;

//This value is set by IOCTL function.
BOOLEAN g_bAudHighDevOnOff = FALSE;     ///< The Status of High Deviation to setted

//This value is used by AAD_RegInitAfterAADReset function.
LX_AAD_HIGH_DEV_SET_T g_eAudHighDevMode = { FALSE, LX_AAD_HIGH_DEV_LEVEL_OFF };

LX_AAD_SIF_THRESHOLD_T g_stAudThresholdLevel = { LX_AAD_THRES_NONE,
    CARRIER2_MAGNITUDE_THRESHOLD,
    CARRIER2_QUALITY_THRESHOLD_HI,
    CARRIER2_QUALITY_THRESHOLD_LO,
    AUD_ID_MAGNITUDE_THRESHOLD_HI,
    AUD_ID_MAGNITUDE_THRESHOLD_LO,
    AUD_NICAM_ERROR_RATE_THD_HI,
    AUD_NICAM_ERROR_RATE_THD_LO
};

//This value is set by AAD_SIF_SetBandSetup.
LX_AAD_SIF_SOUNDSYSTEM_T g_i_eAudSystem = LX_AAD_SIF_SYSTEM_UNKNOWN;

//This value is set by AAD_SIF_SetModeSetup.
LX_AAD_SIF_STANDARD_T g_i_eAudStandard = LX_AAD_SIF_NUM_SOUND_STD;

//This value is set by AAD_SIF_SetBandSetup.
LX_AAD_SIF_STANDARD_INFO_T g_io_stAudStandardInfo = { LX_AAD_SIF_DETECTING_AVALIBILITY,
    LX_AAD_SIF_DETECTING_AVALIBILITY,
    LX_AAD_SIF_DETECTING_EXSISTANCE
};

//This value is set by AAD_SIF_GetCurAnalogMode.
LX_ATV_AUDIO_MODE_GET_T g_o_eAudAudioMode = LX_ATV_GET_NTSC_BTSC_UNKNOWN;

//This value is set by AAD_SIF_SetUserAnalogMode.
LX_ATV_AUDIO_MODE_SET_T g_i_eAudAudioModeSet = LX_ATV_SET_NTSC_BTSC_UNKNOWN;

//This value is set by AUD_AAD_IOW_SIF_SET_EQ_MODE.
BOOLEAN g_bAudEQModeOnOff = TRUE;

//AAD M/N A2 Volume for Audio AAD Module
AadCmdSetSoundLevel g_ui32AudAadVolume = { 0x1BAD00, 0x1BAD00, 0x18623B, 0x1A6E1F, 0x10AA3F,
    0x198400, 0x0E76A5, 0x470000, 0x1C4C4B, 0x1B0068,
    0x1B3E39
};

/* Related to AAD monitor task */
DECLARE_WAIT_QUEUE_HEAD (AUD_AAD_ASD_Task_wait);
int AUD_AAD_ASD_Task_waitq_flag;


/*----------------------------------------------------------------------------------------
	Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/


/*========================================================================================
	Implementation Group
========================================================================================*/
/**
 * Audio AAD suspending module.
 *
 * @return	int 0 : OK , -1 : NOT OK
 */
int AUD_AAD_suspend (void)
{
    if (g_audio_aad_device.bIsOpened == FALSE)
    {
        AAD_DEBUG ("AUD_AAD_Open is not done. Skip Suspend!!!\n");
        return RET_OK;
    }

    printk ("AUD_AAD - suspend BEGIN\n");

    // add here the suspend code

    /* Set a suspend state. */
    g_audio_aad_device.bIsSuspended = TRUE;

    /* Update Internal Status Value. */
    g_bAudAadSuspended = TRUE;

    printk ("AUD_AAD - suspend DONE\n");
    return RET_OK;
}

/**
 * Audio AAD resuming module.
 *
 * @return	int 0 : OK , -1 : NOT OK
 */
int AUD_AAD_resume (void)
{
    if (g_audio_aad_device.bIsOpened == FALSE)
    {
        AAD_DEBUG ("AUD_AAD_Open is not done. Skip Resume!!!\n");
        return RET_OK;
    }

    printk ("AUD_AAD - resume BEGIN\n");

    if (g_audio_aad_device.bIsSuspended == FALSE)
        return -1;

    // add here the resume code

    /* Set a resume state. */
    g_audio_aad_device.bIsSuspended = FALSE;

    /* Update Internal Status Value. */
    g_bAudAadBandSetup = FALSE;
    g_bAudAadSuspended = FALSE;

    printk ("AUD_AAD - resume DONE\n");
    return RET_OK;
}

/**
 * Audio AAD initialize module.
 *
 * @return	int 0 : OK , -1 : NOT OK
 */
int AUD_AAD_Init (void)
{
    /* Get the handle of debug output for aad device.
     *
     * Most module should open debug handle before the real initialization of module.
     * As you know, debug_util offers 4 independent debug outputs for your device driver.
     * So if you want to use all the debug outputs, you should initialize each debug output
     * using OS_DEBUG_EnableModuleByIndex() function.
     */
    g_audio_aad_debug_fd = DBG_OPEN (AUD_AAD_MODULE);

    if (g_audio_aad_debug_fd < 0)
    {
        DBG_PRINT_ERROR ("debug system shutdowned.\n");
        return -EIO;
    }

    OS_DEBUG_EnableModule (g_audio_aad_debug_fd);
    OS_DEBUG_EnableModuleByIndex (g_audio_aad_debug_fd, LX_LOGM_LEVEL_ERROR, DBG_COLOR_RED);    //AAD_ERROR
    OS_DEBUG_EnableModuleByIndex (g_audio_aad_debug_fd, LX_LOGM_LEVEL_WARNING, DBG_COLOR_GREEN);        //AAD_WARN

    AAD_WARN ("audio aad device initialized(Ver. = %d)\n", KDRV_AUDIO_AAD_DRV_VERSION);
    return RET_OK;
}

/**
 * Audio AAD de-initialize module.
 *
 * @return	int 0 : OK , -1 : NOT OK
 */
int AUD_AAD_Cleanup (void)
{
    //do here

    return RET_OK;
}

/**
 * Initializes the aad module.
 * AAD module shall be initialized itself with pre-defined configuration value.\n
 * AAD module includes Analog Audio Decoder parts.\n
 * And, serveral global variable is set by LX_AAD_INIT_TYPE_T value.
 * @li register device and interrupts.
*/
int AUD_AAD_SIF_InitModule (LX_AAD_INIT_TYPE_T eInitType)
{
    //Set a bIsInitialized value.
    g_audio_aad_device.bIsInitialized = TRUE;

    //Copy Audio AAD init type
    g_eAudAadInitType = eInitType;

    AAD_WARN ("AUD AAD Initialzed eInitType = %d, Ver. = %d\n", g_eAudAadInitType,
        KDRV_AUDIO_AAD_DRV_VERSION);
    return RET_OK;
}

/**
 * Sets High Deviaton Level Value.
 * These settings do not apply to the single carrier hierarchical modulation modes(EIAJ, BTSC and FM-Radio).
 * @see
*/
int AUD_AAD_SIF_SetHighDeviationMode (LX_AAD_HIGH_DEV_SET_T eHighDevMode)
{
    int eRetVal = RET_OK;

    /* Set a Deviaton Level. */
    eRetVal = AUD_AAD_SetHighDeviationMode (eHighDevMode);

    /* Copy High Deviation On or Off Status and Level */
    g_eAudHighDevMode.bHighDevOnOff = eHighDevMode.bHighDevOnOff;
    g_eAudHighDevMode.highDevLevel = eHighDevMode.highDevLevel;

    AAD_DEBUG_TMP ("AUD_AAD_SIF_SetHighDeviationMode : OnOff  = %d, Level = %d\n",
        eHighDevMode.bHighDevOnOff, eHighDevMode.highDevLevel);
    return RET_OK;
}

/**
 * Sets a SIF Band(B/G, I, DK, L, M).
 * This function sets a SIF sound system.
 * @see
*/
int AUD_AAD_SIF_SetBandSetup (LX_AAD_SIF_SOUNDSYSTEM_T eSoundSystem, AUD_AAD_INFO_T * pAadInfo)
{
    int eRetVal = RET_OK;

    mutex_lock (&g_AUD_AAD_Sema);

    //Reset NICAM Audio System
    pAadInfo->bSetNicamSystem = 0;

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

    //Register a audio aad event.
    (void) AUD_AAD_RegisterEvent (pAadInfo);

    //Set a Audio Sound System
    (void) AUD_AAD_SetSoundSystem (eSoundSystem);

    //Copy for global value
    g_i_eAudSystem = eSoundSystem;

    //Reset audio mode in channel is changed.
    g_o_eAudAudioMode = LX_ATV_GET_NTSC_BTSC_UNKNOWN;
    g_io_stAudStandardInfo.detectedStandard = LX_AAD_SIF_NOT_AVAILE;
    g_io_stAudStandardInfo.availability = LX_AAD_SIF_DETECTING_EXSISTANCE;

    //Set a Band Setup is called.
    g_bAudAadBandSetup = TRUE;

    mutex_unlock (&g_AUD_AAD_Sema);

    return eRetVal;
}

/**
 * Sets a SIF sound standard input mode.
 * This function sets a SIF sound standard.
 * @see
*/
int AUD_AAD_SIF_SetModeSetup (LX_AAD_SIF_STANDARD_T eStandard)
{
    int eRetVal = RET_OK;

    LX_AAD_SIF_SOUNDSYSTEM_T eSetSoundSystem;

    //Check a suspend and resume status.(Do not call in HAL code.)
    if (g_bAudAadBandSetup == FALSE)
    {
        //Check a audio aad band set-up.
        if (g_i_eAudSystem != LX_AAD_SIF_SYSTEM_UNKNOWN)
        {
            mutex_lock (&g_AUD_AAD_Sema);

            //Resume sound system after suspend
            (void) AUD_AAD_ResumeBandSetup (g_i_eAudSystem);

            mutex_unlock (&g_AUD_AAD_Sema);
        }
        else
        {
            //Set Mode using system select register based on the input parameter
            if ((eStandard >= LX_AAD_SIF_BG_NICAM && eStandard <= LX_AAD_SIF_BG_A2))
                eSetSoundSystem = LX_AAD_SIF_SYSTEM_BG;
            else if ((eStandard >= LX_AAD_SIF_I_NICAM && eStandard <= LX_AAD_SIF_I_FM))
                eSetSoundSystem = LX_AAD_SIF_SYSTEM_I;
            else if ((eStandard >= LX_AAD_SIF_DK_NICAM && eStandard <= LX_AAD_SIF_DK3_A2))
                eSetSoundSystem = LX_AAD_SIF_SYSTEM_DK;
            else if ((eStandard >= LX_AAD_SIF_L_NICAM && eStandard <= LX_AAD_SIF_L_AM))
                eSetSoundSystem = LX_AAD_SIF_SYSTEM_L;
            else if (eStandard == LX_AAD_SIF_MN_A2 || eStandard == LX_AAD_SIF_MN_BTSC
                || eStandard == LX_AAD_SIF_MN_EIAJ)
                eSetSoundSystem = LX_AAD_SIF_SYSTEM_MN;
            else
                eSetSoundSystem = LX_AAD_SIF_SYSTEM_UNKNOWN;

            //Check bNeedToSet flag
            if (eSetSoundSystem != LX_AAD_SIF_SYSTEM_UNKNOWN)
            {
                //Set a current sound system and standard.
                (void) AUD_AAD_ResumeBandSetup (eSetSoundSystem);

                AAD_ERROR
                    ("AUD_AAD_SIF_SetModeSetup : g_i_eAudStandard = %d, eSetSoundSystem = %d\n",
                    g_i_eAudStandard, eSetSoundSystem);

                //Set a Band Setup is called.
                g_bAudAadBandSetup = TRUE;
            }
        }
    }

    //Copy for global value
    g_i_eAudStandard = eStandard;

    return eRetVal;
}

/**
 * Sets a user analog TV stereo mode.
 * Analog Audio Output Mode is setted to Analog Audio Decoder by User Mode or Analog Audio Task.
 * @see
*/
int AUD_AAD_SIF_SetUserAnalogMode (LX_ATV_AUDIO_MODE_SET_T eAudioModeSet)
{
    int eRetVal = RET_OK;

    BOOLEAN bNeedToDebug = FALSE;

    //Set a volume for leveling.
    eRetVal = AUD_AAD_SetManualVolumeForAdjust (eAudioModeSet);
    if (eRetVal != RET_OK)
    {
        AAD_ERROR ("AUD_AAD_SetManualVolumeForAdjust is error!!!\n");
        return eRetVal;
    }

    //Set a Audio Sound Ouput Mode.
    eRetVal = AUD_AAD_SetSoundOutputMode (eAudioModeSet);
    if (eRetVal != RET_OK)
    {
        AAD_ERROR ("AUD_AAD_SetSoundOutputMode is error!!!\n");
        return eRetVal;
    }

    //Set a debugging print flag.
    if (g_i_eAudAudioModeSet != eAudioModeSet)
        bNeedToDebug = TRUE;

    //Copy for global value to use high deviation setting.
    g_i_eAudAudioModeSet = eAudioModeSet;

    //Print Debug Print
    (void) AUD_AAD_DebugSetAnalogMode (eAudioModeSet, bNeedToDebug);

    AAD_PRINT ("AUD_AAD_SIF_SetUserAnalogMode : eAudioModeSet = 0x%2X\n", eAudioModeSet);
    return eRetVal;
}

/**
 * Sets a threshold level of SIF sound system.
 * This function sets the threshold level of stereo or mono sound detection in current SIF input.
 * @see
*/
int AUD_AAD_SIF_SetThresholdLevel (LX_AAD_SIF_THRESHOLD_T level)
{
    //Check the threshold mode
    if (level.mode & LX_AAD_THRES_CAR2_MAGITUDE)
    {
        //Copy A2 Threshold Level
        g_stAudThresholdLevel.carrier2Magitude = level.carrier2Magitude;
        AAD_DEBUG ("AUD_AAD_SIF_SetThresholdLevel : carrier2Magitude = 0x%X\n",
            g_stAudThresholdLevel.carrier2Magitude);
    }

    //Check the threshold mode
    if (level.mode & LX_AAD_THRES_CAR2_QUALITY_HI)
    {
        //Copy A2 Threshold Level
        g_stAudThresholdLevel.carrier2QualityHigh = level.carrier2QualityHigh;
        AAD_DEBUG ("AUD_AAD_SIF_SetThresholdLevel : carrier2QualityHigh = 0x%X\n",
            g_stAudThresholdLevel.carrier2QualityHigh);
    }

    //Check the threshold mode
    if (level.mode & LX_AAD_THRES_CAR2_QUALITY_LO)
    {
        //Copy A2 Threshold Level
        g_stAudThresholdLevel.carrier2QualityLow = level.carrier2QualityLow;
        AAD_DEBUG ("AUD_AAD_SIF_SetThresholdLevel : carrier2QualityLow = 0x%X\n",
            g_stAudThresholdLevel.carrier2QualityLow);
    }

    //Check the threshold mode
    if (level.mode & LX_AAD_THRES_ID_MAGNITUDE)
    {
        /* Set A2 threshold level. */
        (void) AUD_AAD_A2_SetThresholdLevel (level);
    }

    //Check the threshold mode
    if (level.mode & LX_AAD_THRES_NICAM_ERROR)
    {
        /* Set NICAM threshold level. */
        (void) AUD_AAD_NICAM_SetThresholdLevel (level);
    }

    return RET_OK;
}

/**
 * Sets a SIF Band(B/G, I, DK, L, M/N) and returns the strength of input signal.
 * Gets also a detected sound system and signal strength level.
 * @see
*/
int AUD_AAD_SIF_GetBandDetect (LX_AAD_SIF_SYSTEM_INFO_T * pstSystemInfo, AUD_AAD_INFO_T * pAadInfo)
{
    int iRetVal = RET_OK;

    UINT8 *debugString[6] = { "BG", "I", "DK", "L", "MN", "UNKNOWN" };
    UINT8 ui8SetStrNum = 0, ui8DebugStrNum = 0;
    UINT32 sifSystem;

    LX_AAD_SIF_SOUNDSYSTEM_T eTVSoundSystem = LX_AAD_SIF_SYSTEM_UNKNOWN;

    AAD_DEBUG ("GetBandDetect Start!!!\n");

    //Reset NICAM Audio System
    pAadInfo->bSetNicamSystem = 0;

    //Check a detected sound system
    pstSystemInfo->detectedSystem = LX_AAD_SIF_SYSTEM_UNKNOWN;

    //Copy SNR value for Carrier 1 Quality and Magnitude to set default value.
    pstSystemInfo->bandStrength = 0;
    pstSystemInfo->bandMagnitude = 0;

    //Check a ASD or Manual Mode to detect audio sound system.
    if (pstSystemInfo->bManualMode == FALSE)
    {
        //Do Automatic Sound System using both carrier(6.5 and 4.5MHz carrier) and return detected TV system
        iRetVal = AUD_AAD_DetectAutomaticSoundSystem (pstSystemInfo->setSystem, pAadInfo);
        if (RET_OK != iRetVal)
            AAD_DEBUG ("AUD_AAD_DetectAutomaticSoundSystem Failed!!! \n");
    }
    else if (pstSystemInfo->bManualMode == TRUE
        && pstSystemInfo->setSystem != LX_AAD_SIF_SYSTEM_UNKNOWN)
    {
        //Do Automatic Sound System using both carrier(6.5 and 4.5MHz carrier) and return detected TV system
        iRetVal = AUD_AAD_DetectAutomaticSoundSystem (pstSystemInfo->setSystem, pAadInfo);
        if (RET_OK != iRetVal)
            AAD_DEBUG ("AUD_AAD_DetectAutomaticSoundSystem Failed!!! \n");
    }
    else
    {
        //Check a SIF Signal to detect sound system using manual mode.
        iRetVal = AUD_AAD_DetectSoundSystemCommandWait (pstSystemInfo->setSystem, pAadInfo);
    }

    //Check a detected sound system
    eTVSoundSystem = AUD_AAD_GetSoundSystem (&sifSystem);
    AAD_DEBUG ("GetBandDetect : eTVSystem = %d(sifSystem = 0x%X)\n", eTVSoundSystem, sifSystem);

    //In case of China signal, M/N ASD function is sometimes faild, so do not check error case.
    if (iRetVal == RET_OK)
    {
        //Copy a detected system
        pstSystemInfo->detectedSystem = eTVSoundSystem;

        //Get dectected Signal Strength for PAL Audio System.
        (void) AUD_AAD_GetSignalStrengthAndQuality (pstSystemInfo);
    }

    //Check detected band if same band is detected.
    if (pstSystemInfo->bManualMode == TRUE)
    {
        //Update Variables for ui16Carrier1Quality plus ui16Carrier1Magnitude for Auto Scan Mode.
        //Check a unknown audio band search mode.
        if ((pstSystemInfo->setSystem != pstSystemInfo->detectedSystem)
            || (pstSystemInfo->detectedSystem == LX_AAD_SIF_SYSTEM_UNKNOWN))
        {
            //Set a default value if ASD is failed.
            pstSystemInfo->bandStrength = 0;
        }
    }
#if 0                           //SEETV use a Auto Scan Mode.
    else                        //Auto Scan Mode
    {
        //Update Variables for ui16Carrier1Quality plus ui16Carrier1Magnitude for Auto Scan Mode.
        //Check a unknown audio band search mode.
        if ((pstSystemInfo->setSystem != pstSystemInfo->detectedSystem)
            && (pstSystemInfo->setSystem != LX_AAD_SIF_SYSTEM_UNKNOWN))
        {
            //Set a default value if ASD is failed.
            pstSystemInfo->bandStrength = 0;
        }

        //Check a Carrier Quality Threshold Value for Weak Signal.
        if (pstSystemInfo->bandStrength < AUD_CAR1_QUAL_THD_WEAK_SIGNAL_ID_AUTO)
        {
            //Set a Unknown Audio System to re-tunning manual mode from app.
            pstSystemInfo->detectedSystem = LX_AAD_SIF_SYSTEM_UNKNOWN;
        }
    }
#endif

    //Set set string number
    if (pstSystemInfo->setSystem <= LX_AAD_SIF_SYSTEM_MN)
        ui8SetStrNum = pstSystemInfo->setSystem;
    else
        ui8SetStrNum = LX_AAD_SIF_SYSTEM_MN + 1;

    //Set debug string number
    if (eTVSoundSystem <= LX_AAD_SIF_SYSTEM_MN)
        ui8DebugStrNum = eTVSoundSystem;
    else
        ui8DebugStrNum = LX_AAD_SIF_SYSTEM_MN + 1;

    AAD_ERROR
        ("AUD_AAD_SIF_GetBandDetect : set : %d(%s) => det : %d(%s), Qual 0x%04X, Mag 0x%04X\n",
        pstSystemInfo->setSystem, debugString[ui8SetStrNum], eTVSoundSystem,
        debugString[ui8DebugStrNum], pstSystemInfo->bandStrength, pstSystemInfo->bandMagnitude);

    return RET_OK;
}

/**
 * Checks if a SIF standard such as NICAM, A2(DK), FM exists in the input SIF signal.
 * Gets also a detected sound standard and signal existence..
 * @see
*/
int AUD_AAD_SIF_CheckSoundMode (LX_AAD_SIF_STANDARD_INFO_T * pstStandardInfo)
{
    int eRetVal = RET_OK;

    //Checks if a SIF standard such as NICAM, A2(DK), FM exists.
    eRetVal = AUD_AAD_CheckSoundMode (pstStandardInfo);
    if (eRetVal != RET_OK)
    {
        AAD_ERROR ("AUD_AAD_CheckSoundMode is error!!!\n");
        return eRetVal;
    }

    //For debugging print
    AAD_PRINT ("AUD_AAD_SIF_CheckSoundMode : %d -> %d\n",
        pstStandardInfo->setStandard, pstStandardInfo->detectedStandard);

    //For debugging print
    if ((g_io_stAudStandardInfo.detectedStandard != pstStandardInfo->detectedStandard)
        || (g_io_stAudStandardInfo.availability != pstStandardInfo->availability))
    {
        AAD_ISR_DEBUG ("AUD_AAD_SIF_CheckSoundMode :: std : %d -> %d, avail : %d -> %d\n",
            g_io_stAudStandardInfo.detectedStandard, pstStandardInfo->detectedStandard,
            g_io_stAudStandardInfo.availability, pstStandardInfo->availability);
    }

    //Copy for global value
    g_io_stAudStandardInfo.detectedStandard = pstStandardInfo->detectedStandard;
    g_io_stAudStandardInfo.availability = pstStandardInfo->availability;

    return eRetVal;
}

/**
 * Gets a threshold level in the input SIF signal.
 * The current stereo level is returned using LX_AAD_SIF_THRESHOLD_T value.
 * @see
*/
int AUD_AAD_SIF_GetThresholdLevel (LX_AAD_SIF_THRESHOLD_T * pLevel)
{
    AUD_AAD_SIF_CARRIER_INFO_T carrierInfo;

    //Check the threshold mode
    if (pLevel->mode & LX_AAD_THRES_CAR2_MAGITUDE)
    {
        //Get a A2 Threshold level
        pLevel->carrier2Magitude = g_stAudThresholdLevel.carrier2Magitude;
        AAD_DEBUG ("AUD_AAD_SIF_GetThresholdLevel : carrier2Magitude = 0x%X\n",
            g_stAudThresholdLevel.carrier2Magitude);
    }

    //Check the threshold mode
    if (pLevel->mode & LX_AAD_THRES_CAR2_QUALITY_HI)
    {
        //Get a A2 Threshold level
        pLevel->carrier2QualityHigh = g_stAudThresholdLevel.carrier2QualityHigh;
        AAD_DEBUG ("AUD_AAD_SIF_GetThresholdLevel : CAR2 Quality High = 0x%X, Low = 0x%X\n",
            g_stAudThresholdLevel.carrier2QualityHigh, g_stAudThresholdLevel.carrier2QualityLow);
    }

    //Check the threshold mode
    if (pLevel->mode & LX_AAD_THRES_CAR2_QUALITY_LO)
    {
        //Get a A2 Threshold level
        pLevel->carrier2QualityLow = g_stAudThresholdLevel.carrier2QualityLow;
        AAD_DEBUG ("AUD_AAD_SIF_GetThresholdLevel : CAR2 Quality High = 0x%X, Low = 0x%X\n",
            g_stAudThresholdLevel.carrier2QualityHigh, g_stAudThresholdLevel.carrier2QualityLow);
    }

    //Check the threshold mode
    if (pLevel->mode & LX_AAD_THRES_ID_MAGNITUDE)
    {
        //Get a A2 Threshold level
        pLevel->stereoIDMagHigh = g_stAudThresholdLevel.stereoIDMagHigh;
        pLevel->stereoIDMagLow = g_stAudThresholdLevel.stereoIDMagLow;
        AAD_DEBUG ("AUD_AAD_SIF_GetThresholdLevel : Stereo ID High = 0x%X, Low = 0x%X\n",
            g_stAudThresholdLevel.stereoIDMagHigh, g_stAudThresholdLevel.stereoIDMagLow);
    }

    //Check the threshold mode
    if (pLevel->mode & LX_AAD_THRES_NICAM_ERROR)
    {
        //Get a NICAM Error Rate Threshold level
        pLevel->nicamErrorRateHigh = g_stAudThresholdLevel.nicamErrorRateHigh;
        pLevel->nicamErrorRateLow = g_stAudThresholdLevel.nicamErrorRateLow;
        AAD_DEBUG ("AUD_AAD_SIF_GetThresholdLevel : NICAM High = 0x%X, Low = 0x%X\n",
            g_stAudThresholdLevel.nicamErrorRateHigh, g_stAudThresholdLevel.nicamErrorRateLow);
    }

    //Debug Print A2 Threshold Level
    //Check carrier status for debug
    (void) AUD_AAD_DebugCarrierDetection ();

    //Check carrier information for debug
    (void) AUD_AAD_GetCarrierInformation (&carrierInfo);

    //Check carrier threshold level
    (void) AUD_AAD_DebugThresholdLevel ();

    return RET_OK;
}

/**
 * Gets the sound standard mode.
 * @see
*/
int AUD_AAD_SIF_GetSoundStandardMode (LX_AAD_SIF_STANDARD_T * pStandardMode)
{
    UINT32 sifSystem;

    //Check a detected sound system
    (void) AUD_AAD_GetSoundSystem (&sifSystem);

    //Check a Audio Mode Result Register
    //case 0x0://FM-Stereo (A2, B/G)
    //case 0x1://FM-Mono/NICAM(B/G)
    //case 0x2://AM-Mono/NICAM(L)
    //case 0x3://FM-Mono/NICAM(I)
    //case 0x4://FM-Stereo (A2, D/K1)
    //case 0x5://FM-Stereo (A2, D/K2)
    //case 0x6://FM-Stereo (A2, D/K3)
    //case 0x7://FM-Mono/NICAM(D/K)
    //case 0x8://A2(M/N)
    //case 0xA://BTSC(M/N)
    switch (sifSystem)
    {
        case 0:
            *pStandardMode = LX_AAD_SIF_BG_A2;
            break;

        case 1:
            *pStandardMode = LX_AAD_SIF_BG_NICAM;
            break;

        case 2:
            *pStandardMode = LX_AAD_SIF_L_AM;
            break;

        case 3:
            *pStandardMode = LX_AAD_SIF_I_FM;
            break;

        case 4:
            *pStandardMode = LX_AAD_SIF_DK1_A2;
            break;

        case 5:
            *pStandardMode = LX_AAD_SIF_DK2_A2;
            break;

        case 6:
            *pStandardMode = LX_AAD_SIF_DK3_A2;
            break;

        case 7:
            *pStandardMode = LX_AAD_SIF_DK_NICAM;
            break;

        case 8:
            *pStandardMode = LX_AAD_SIF_MN_A2;
            break;

        case 10:
            *pStandardMode = LX_AAD_SIF_MN_BTSC;
            break;

        default:
            //Set a default audio standard mode
            if (g_i_eAudSystem == LX_AAD_SIF_SYSTEM_BG)
                *pStandardMode = LX_AAD_SIF_BG_A2;
            else if (g_i_eAudSystem == LX_AAD_SIF_SYSTEM_I)
                *pStandardMode = LX_AAD_SIF_I_FM;
            else if (g_i_eAudSystem == LX_AAD_SIF_SYSTEM_DK)
                *pStandardMode = LX_AAD_SIF_DK1_A2;
            else if (g_i_eAudSystem == LX_AAD_SIF_SYSTEM_L)
                *pStandardMode = LX_AAD_SIF_L_AM;
            else                //LX_AAD_SIF_SYSTEM_MN
            {
                if (g_i_eAudStandard == LX_AAD_SIF_MN_BTSC)
                    *pStandardMode = LX_AAD_SIF_MN_BTSC;
                else
                    *pStandardMode = LX_AAD_SIF_MN_A2;
            }
            break;
    }

    AAD_PRINT ("AUD_AAD_SIF_GetSoundStandardMode : pStandardMode = %d\n", *pStandardMode);
    return RET_OK;
}

/**
 * Gets the setting value of analog TV stereo mode by user or analog task.
 * Analog Audio Output Mode is returned from User Mode or Analog Audio Task in Analog Audio Decoder.
 * @see
*/
int AUD_AAD_SIF_GetCurAnalogMode (LX_ATV_AUDIO_MODE_GET_T * pAudioMode)
{
    UINT32 sifSystem;

    LX_AAD_SIF_SOUNDSYSTEM_T eSoundSystem;
    LX_ATV_AUDIO_MODE_GET_T eAudioMode;

    //Set a default audio mode
    eAudioMode = LX_ATV_GET_NTSC_BTSC_UNKNOWN;

    //Check a detected sound system
    eSoundSystem = AUD_AAD_GetSoundSystem (&sifSystem);

    //Check a Audio Mode Result Register
    //case 0x0://FM-Stereo (A2, B/G)
    //case 0x1://FM-Mono/NICAM(B/G)
    //case 0x2://AM-Mono/NICAM(L)
    //case 0x3://FM-Mono/NICAM(I)
    //case 0x4://FM-Stereo (A2, D/K1)
    //case 0x5://FM-Stereo (A2, D/K2)
    //case 0x6://FM-Stereo (A2, D/K3)
    //case 0x7://FM-Mono/NICAM(D/K)
    //if (sifSystem >= 0x0 && sifSystem <= 0x7)
    if (sifSystem <= 0x7)
    {
        //Get a PAL audio mode.
        eAudioMode = AUD_AAD_PAL_GetAudioMode ();
    }
    //case 0x8://FM-Stereo (A2, M/N)
    else if (sifSystem == 0x8)
    {
        //Get a NTSC A2 audio mode.
        eAudioMode = AUD_AAD_NTSC_A2_GetAudioMode ();
    }
    //case 0xA://FM-Stereo + SAP (BTSC)
    else if (sifSystem == 0xA)
    {
        //Get a NTSC BTSC audio mode.
        eAudioMode = AUD_AAD_NTSC_BTSC_GetAudioMode ();
    }
    else
    {
        AAD_ISR_DEBUG ("default : LX_ATV_GET_NTSC_BTSC_UNKNOWN\n");
    }

    //Check a audio mode status.
    (void) AUD_AAD_DebugCurAnalogMode (eAudioMode);

    //Copy for return value
    *pAudioMode = eAudioMode;

    //Copy for global value
    g_o_eAudAudioMode = eAudioMode;

    AAD_PRINT ("AUD_AAD_SIF_GetCurAnalogMode : 0x%x(eSoundSystem = %d)\n", eAudioMode,
        eSoundSystem);
    return RET_OK;
}

/**
 * Checks whether SIF(Sound Intermediate Frequency) carrier exists or not.
 * This function is used for checking the SIF of the current analog signal.
 * @see
*/
int AUD_AAD_SIF_GetSIFSatus (BOOLEAN * pSIFStatus)
{
    //Get a SIF status.
    (void) AUD_AAD_GetSIFSatus (pSIFStatus);

    AAD_PRINT ("AUD_AAD_SIF_GetSIFSatus : %d\n", *pSIFStatus);
    return RET_OK;
}

/**
 * Sets a Audio EQ Mode.
 * @see
*/
int AUD_AAD_SIF_SetAudioEQMode (UINT32 bOnOff)
{
    int eRetVal = RET_OK;

    /* Set a Audio EQ Mode. */
    eRetVal = AUD_AAD_SetAudioEQMode ((BOOLEAN) bOnOff);

    /* Copy Audio EQ Mode On or Off Status. */
    g_bAudEQModeOnOff = (BOOLEAN) bOnOff;

    AAD_DEBUG_TMP ("AUD_AAD_SIF_SetAudioEQMode : g_bAudEQModeOnOff  = %d\n", g_bAudEQModeOnOff);
    return RET_OK;
}

int AUD_AAD_SIF_SetDataDrop (bool on_off)
{
    return AUD_AAD_SetDataDrop (on_off);
}
