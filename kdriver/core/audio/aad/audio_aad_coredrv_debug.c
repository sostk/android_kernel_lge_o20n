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
#define AUD_AADREG_OFFS(offs)   AUD_IPCREG_OFFS(AUD_IPCOFFS_AAD_AGC1+(offs))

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


/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/


/*========================================================================================
	Implementation Group
========================================================================================*/
/**
 * Check a audio set analog mode status.
 * @see AAD_SIF_GetCurAnalogMode
*/
int AUD_AAD_DebugSetAnalogMode (LX_ATV_AUDIO_MODE_SET_T eAudioModeSet, BOOLEAN bNeedToDebug)
{
    UINT8 *debugStrMoSt[25] = { "PAL_MONO", "PAL_MONO_F", "PAL_ST", "PAL_ST_F", "PAL_DUAL_I",
        "PAL_DUAL_II", "PAL_DUAL_I_II", "NICAM_MONO", "NICAM_MONO_F", "NICAM_ST",
        "NICAM_ST_F", "NICAM_DUAL_I", "NICAM_DUAL_II", "NICAM_DUAL_I_II", "NICAM_DUAL_F",
        "PAL_UNKNOWN", "A2_MONO", "A2_STEREO", "A2_SAP", "A2_UNKNOWN",
        "BTSC_MONO", "BTSC_ST", "BTSC_SAP_MONO", "BTSC_SAP_ST", "BTSC_UNKNOWN"
    };

    UINT8 *debugStrInit[9] = { "TYPE_NONE", "ATSC_A2", "ATSC_BTSC", "DVB", "DVB_ID",
        "DVB_IN(DIA)", "DVB_CN", "DVB_AJJA", "TYPE_MAX"
    };

    UINT8 *debugStrSys[6] = { "SYSTEM_BG", "SYSTEM_I", "SYSTEM_DK", "SYSTEM_L", "SYSTEM_MN",
        "SYSTEM_UNKNOWN"
    };

    static UINT32 ui32AadSetPrintCount = 0;

    //Sanity check for debug print
    if (eAudioModeSet >= LX_ATV_SET_NTSC_BTSC_UNKNOWN)
        eAudioModeSet = LX_ATV_SET_NTSC_BTSC_UNKNOWN;

    //Sanity check for debug print
    if (g_eAudAadInitType > LX_AAD_INIT_TYPE_MAX)
        g_eAudAadInitType = LX_AAD_INIT_TYPE_MAX;

    //Sanity check for debug print
    if (g_i_eAudSystem > LX_AAD_SIF_SYSTEM_MN)
        g_i_eAudSystem = LX_AAD_SIF_SYSTEM_MN + 1;

    //For debugging print
    if (bNeedToDebug == TRUE)
    {
        //Read registers
        unsigned int aud_aad_status = AUD_IPCREG (AAD_STATUS);
        unsigned int aud_aad_out_cont = AUD_IPCREG (AAD_OUT_CONT);

        //Increase Debug Print Count.
        ui32AadSetPrintCount++;

        if (eAudioModeSet == LX_ATV_SET_PAL_MONO || eAudioModeSet == LX_ATV_SET_PAL_UNKNOWN
            || eAudioModeSet == LX_ATV_SET_NTSC_A2_MONO
            || eAudioModeSet == LX_ATV_SET_NTSC_A2_UNKNOWN
            || eAudioModeSet == LX_ATV_SET_NTSC_BTSC_MONO
            || eAudioModeSet == LX_ATV_SET_NTSC_BTSC_UNKNOWN
            || g_i_eAudSystem == LX_AAD_SIF_SYSTEM_L)
        {
            if ((ui32AadSetPrintCount % AAD_DEBUG_MSG_PRINT_TIME_10S) == 0)
            {
                AAD_WARN
                    ("SET : %10s[output = 0x%2X](status = 0x%2X)(Type = %10s, eSystem = %10s)\n",
                    debugStrMoSt[eAudioModeSet], aud_aad_out_cont, aud_aad_status,
                    debugStrInit[g_eAudAadInitType], debugStrSys[g_i_eAudSystem]);
            }
            else
            {
                AAD_DEBUG
                    ("SET : %10s[output = 0x%2X](status = 0x%2X)(Type = %10s, eSystem = %10s)\n",
                    debugStrMoSt[eAudioModeSet], aud_aad_out_cont, aud_aad_status,
                    debugStrInit[g_eAudAadInitType], debugStrSys[g_i_eAudSystem]);
            }
        }
        else
        {
            AAD_WARN ("SET : %10s[output = 0x%2X](status = 0x%2X)(Type = %10s, eSystem = %10s)\n",
                debugStrMoSt[eAudioModeSet], aud_aad_out_cont, aud_aad_status,
                debugStrInit[g_eAudAadInitType], debugStrSys[g_i_eAudSystem]);
        }
    }

    return RET_OK;
}

/**
 * Check a audio current mode status.
 * @see AAD_SIF_GetCurAnalogMode
*/
int AUD_AAD_DebugCurAnalogMode (LX_ATV_AUDIO_MODE_GET_T eAudioMode)
{
    UINT32 sifSystem;

    UINT8 *debugString[25] = { "PAL_MONO", "PAL_STEREO", "PAL_DUAL", "NICAM_MONO", "NICAM_STEREO",
        "NICAM_DUAL", "PAL_UNKNOWN", "ERROR1", "ERROR2", "ERROR3",
        "ERROR4", "ERROR5", "ERROR6", "ERROR7", "ERROR8",
        "ERROR9", "A2_MONO", "A2_STEREO", "A2_SAP", "A2_UNKNOWN",
        "BTSC_MONO", "BTSC_STEREO", "BTSC_SAP_MONO", "BTSC_SAP_STEREO", "BTSC_UNKNOWN"
    };

    static UINT32 ui32AadGetPrintCount = 0;

    //Sanity check for debug print
    if (eAudioMode >= LX_ATV_GET_NTSC_BTSC_UNKNOWN)
        eAudioMode = LX_ATV_GET_NTSC_BTSC_UNKNOWN;

    //For debugging print
    if (g_o_eAudAudioMode != eAudioMode)
    {
        struct AUD_AAD_SYS_INFO aud_aad_sys_info;
        unsigned int aud_aad_status;
        unsigned int aud_aad_out_cont;

        //Check a current sound sysytem is detected.
        *(unsigned int *) &aud_aad_sys_info = AUD_IPCREG (AAD_SYS_INFO);
        sifSystem = aud_aad_sys_info.sif_system;

        //Read carrier & output registers
        aud_aad_status = AUD_IPCREG (AAD_STATUS);
        aud_aad_out_cont = AUD_IPCREG (AAD_OUT_CONT);

        //Increase Debug Print Count.
        ui32AadGetPrintCount++;

        if (eAudioMode == LX_ATV_GET_PAL_MONO || eAudioMode == LX_ATV_GET_PAL_UNKNOWN
            || eAudioMode == LX_ATV_GET_NTSC_A2_MONO || eAudioMode == LX_ATV_GET_NTSC_A2_UNKNOWN
            || eAudioMode == LX_ATV_GET_NTSC_BTSC_MONO || eAudioMode == LX_ATV_GET_NTSC_BTSC_UNKNOWN
            || g_i_eAudSystem == LX_AAD_SIF_SYSTEM_L)
        {
            if ((ui32AadGetPrintCount % AAD_DEBUG_MSG_PRINT_TIME_10S) == 0)
            {
                AAD_WARN ("GET : 0x%x(%s)(sifSystem = %d, status = 0x%2X, output = 0x%4X)\n",
                    eAudioMode, debugString[eAudioMode], sifSystem, aud_aad_status,
                    aud_aad_out_cont);
            }
            else
            {
                AAD_DEBUG ("GET : 0x%x(%s)(sifSystem = %d, status = 0x%2X, output = 0x%4X)\n",
                    eAudioMode, debugString[eAudioMode], sifSystem, aud_aad_status,
                    aud_aad_out_cont);
            }
        }
        else
        {
            AAD_WARN ("GET : 0x%x(%s)(sifSystem = %d, status = 0x%2X, output = 0x%4X)\n",
                eAudioMode, debugString[eAudioMode], sifSystem, aud_aad_status, aud_aad_out_cont);
        }
    }

    return RET_OK;
}

/**
 * Check a audio carrier and status detection.
 * @see
*/
int AUD_AAD_DebugCarrierDetection (void)
{
    UINT32 ui32Car1Good, ui32Car2Good, ui32SoundStatus, ui32SoundCar;
    UINT32 ui32Stereo, ui32Nicam, ui32BiSap, ui32BandDetect;

    //NICAM
    UINT32 ui32FrameFlag, ui32NicamMode, ui32ADSame, ui32FrameSync, ui32SyncSearch;
    struct AUD_AAD_STATUS aud_aad_status;

    //Read status register
    *(unsigned int *) &aud_aad_status = AUD_IPCREG (AAD_STATUS);
    ui32Car1Good = aud_aad_status.car1_good;
    ui32Car2Good = aud_aad_status.car2_good;
    ui32SoundStatus = aud_aad_status.sound_status;
    ui32SoundCar = aud_aad_status.sound_car;
    ui32Stereo = aud_aad_status.stereo;
    ui32Nicam = aud_aad_status.nicam;
    ui32BiSap = aud_aad_status.bisap;
    ui32BandDetect = aud_aad_status.band_detect_enable;

    if ((ui32Car1Good == 1) && (ui32Car2Good == 1))
        AAD_DEBUG ("Primary & Secondary Carrier Detected\n");
    else if (ui32Car1Good == 1)
        AAD_DEBUG ("Primary Carrier Detected\n");
    else if (ui32Car2Good == 1)
        AAD_DEBUG ("Secondary Carrier Detected\n");

    if (ui32SoundStatus == AUD_AAD_SNR_GOOD)
        AAD_DEBUG ("Sound Good\n");
    else
        AAD_DEBUG ("Sound Bad\n");

    if (ui32SoundCar == 1)
        AAD_DEBUG ("Sound Digital(NICAM)\n");
    else
        AAD_DEBUG ("Sound Analog\n");

    if (ui32Stereo == 1)
        AAD_DEBUG ("Stereo Detected\n");

    if (ui32Nicam == 1)
        AAD_DEBUG ("NICAM Detected\n");

    if (ui32BiSap == 1)
        AAD_DEBUG ("BI-SAP Detected\n");

    if (ui32BandDetect == 1)
        AAD_DEBUG ("Band Detected\n");
    else
        AAD_DEBUG ("Band Not Detected\n");

    //Checka Sound Carrier : NICAM
    if (ui32SoundCar == 1)
    {
        struct AUD_AAD_NICAM_INFO aad_nicam_info;

        //Read a NICAM Information
        *(unsigned int *) &aad_nicam_info = AUD_IPCREG (AAD_NICAM_INFO);
        ui32FrameFlag = aad_nicam_info.frame_flag;
        ui32NicamMode = aad_nicam_info.nicam_mode;
        ui32ADSame = aad_nicam_info.ad_same;
        ui32FrameSync = aad_nicam_info.frame_sync_lock;
        ui32SyncSearch = aad_nicam_info.sync_searchng;

        AAD_DEBUG ("NICAM Frame Flag = %d\n", ui32FrameFlag);

        if (ui32NicamMode == 0)
            AAD_DEBUG ("NICAM : Stereo Channel\n");
        else if (ui32NicamMode == 1)
            AAD_DEBUG ("NICAM : One Mono and One Data Channel\n");
        else if (ui32NicamMode == 2)
            AAD_DEBUG ("NICAM : Bilingual Channel\n");
        else
            AAD_DEBUG ("NICAM : Single Data Channel\n");

        if (ui32ADSame == 1)
            AAD_DEBUG ("Analog and Digital : Same Contents\n");

        AAD_DEBUG ("NICAM Frame Sync Lock = %d\n", ui32FrameSync);
        AAD_DEBUG ("NICAM Sync Searching  = %d\n", ui32SyncSearch);
    }

    return RET_OK;
}

/**
 * Check a audio carrier thsreshold level.
 * @see
*/
int AUD_AAD_DebugThresholdLevel (void)
{
    UINT32 ui32PilotMag, ui32IDBiMag, ui32IDStMag;
    struct AUD_AAD_PLL_INFO aad_pll_info;

    //Read carrier threshold register
    *(unsigned *) &aad_pll_info = AUD_IPCREG (AAD_PLL_INFO);
    ui32PilotMag = aad_pll_info.pilot_mag;
    ui32IDBiMag = aad_pll_info.id_bi_mag;
    ui32IDStMag = aad_pll_info.id_st_mag;

    AAD_DEBUG ("Pilot  ID Mag. Current	  0x%4X\n", ui32PilotMag);
    AAD_DEBUG ("Biling ID Mag. Current	  0x%4X\n", ui32IDBiMag);
    AAD_DEBUG ("Stereo ID Mag. Current	  0x%4X\n", ui32IDStMag);

    //Print global variables
    AAD_DEBUG ("carrier2Magitude    = 0x%4X\n", g_stAudThresholdLevel.carrier2Magitude);
    AAD_DEBUG ("carrier2QualityHigh = 0x%4X, Low = 0x%4X\n",
        g_stAudThresholdLevel.carrier2QualityHigh, g_stAudThresholdLevel.carrier2QualityLow);
    AAD_DEBUG ("stereoIDMagHigh	   = 0x%4X, Low = 0x%4X\n",
        g_stAudThresholdLevel.stereoIDMagHigh, g_stAudThresholdLevel.stereoIDMagLow);

    return RET_OK;
}

/**
 * Read write to registers.
 * This function is used for verification.
 * @see
*/
int AUD_AAD_SIF_ReadAndWriteReg (LX_AAD_REG_INFO_T * pstRegInfo)
{
    //Check a vitual memory access
    if (pstRegInfo->addr == 0x3000)     //Get a AAD KDRV Version Info.
    {
        pstRegInfo->readdata = KDRV_AUDIO_AAD_DRV_VERSION;
        return RET_OK;
    }

    //Check a audio cmd register access.
    if (pstRegInfo->mode <= LX_AAD_REG_GET_MAX_ADDR)
    {
        if (pstRegInfo->addr < 0xa0)
        {
            switch (pstRegInfo->mode)
            {
                case LX_AAD_REG_READ:
                {
                    pstRegInfo->readdata = AUD_AADREG_OFFS (pstRegInfo->addr);
                    AAD_PRINT ("<<< AAD_CMD_READ  addr = 0x%2X, data = 0x%2X\n", pstRegInfo->addr,
                        pstRegInfo->readdata);
                }
                    break;

                case LX_AAD_REG_WRITE:
                {
                    AAD_PRINT (">>> AAD_CMD_WRITE addr = 0x%2X, data = 0x%2X\n", pstRegInfo->addr,
                        pstRegInfo->writedata);
                    AUD_AADREG_OFFS (pstRegInfo->addr) = pstRegInfo->writedata;
                }
                    break;

                case LX_AAD_REG_WRNRD:
                {
                    AAD_PRINT (">>> AAD_CMD_WRITE addr = 0x%2X, data = 0x%2X\n", pstRegInfo->addr,
                        pstRegInfo->writedata);
                    AUD_AADREG_OFFS (pstRegInfo->addr) = pstRegInfo->writedata;
                    pstRegInfo->readdata = AUD_AADREG_OFFS (pstRegInfo->addr);
                    AAD_PRINT ("<<< AAD_CMD_READ  addr = 0x%2X, data = 0x%2X\n", pstRegInfo->addr,
                        pstRegInfo->readdata);
                }
                    break;

                case LX_AAD_REG_GET_MAX_ADDR:
                {
                    pstRegInfo->readdata = 0xa0;
                    AAD_PRINT ("<<< LX_AAD_CMD_GET_MAX_ADDR	addr = 0x%2X\n",
                        pstRegInfo->readdata);
                }
                    break;

                case LX_AAD_REG_READ_ARRAY:
                case LX_AAD_REG_READ_ALL:
                default:
                    return RET_ERROR;
                    break;
            }
        }
    }
    else
    {
        if (pstRegInfo->mode == LX_AAD_REG_GET_MAX_ADDR + 10)
        {
            pstRegInfo->readdata = 0;
            AAD_PRINT ("<<< LX_AAD_REG_GET_MAX_ADDR addr = 0x%2X\n", pstRegInfo->readdata);
        }
        else
        {
            AAD_ERROR ("<<< pstRegInfo->mode is Error!!!(0x%2X)\n", pstRegInfo->mode);
            return RET_ERROR;
        }
    }

    return RET_OK;
}

/**
 * Set a Audio AAD IMC Command.
 * @see
*/
int AUD_AAD_SIF_SetImcCommand (LX_AAD_IMC_CMD_T * pstImcCmd)
{
    if (pstImcCmd->command == 0x80)     //AAD_CMD_SET_GAIN
    {
        AadCmdSetGain gainMode;

        gainMode.volume = pstImcCmd->param[0];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_GAIN, MODULE_AAD, sizeof (AadCmdSetGain), &gainMode);
        AAD_ERROR ("AAD_CMD_SET_GAIN : volume = %d(0x%08X)\n", gainMode.volume, gainMode.volume);
    }
    else if (pstImcCmd->command == 0x01)        //AAD_CMD_SET_AGC
    {
        AadCmdSetAgc agcMode;

        agcMode.agc_en = pstImcCmd->param[0];
        agcMode.target_sif_mag = pstImcCmd->param[1];
        agcMode.manual_gain_en = pstImcCmd->param[2];
        agcMode.manual_gain = pstImcCmd->param[3];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_AGC, MODULE_AAD, sizeof (AadCmdSetAgc), &agcMode);
        AAD_ERROR ("AAD_CMD_SET_AGC : agc_en = %d, target_sif_mag = %d\n", agcMode.agc_en,
            agcMode.target_sif_mag);
        AAD_ERROR ("AAD_CMD_SET_AGC : manual_gain_en = %d, manual_gain = %d\n",
            agcMode.manual_gain_en, agcMode.manual_gain);
    }
    else if (pstImcCmd->command == 0x02)        //AAD_CMD_SET_BAND_DETECT
    {
        AadCmdSetBandDetect bandDetect;

        bandDetect.band_detect_en = pstImcCmd->param[0];
        bandDetect.band_4P5 = pstImcCmd->param[1];
        bandDetect.band_6P5 = pstImcCmd->param[2];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_BAND_DETECT, MODULE_AAD, sizeof (AadCmdSetBandDetect),
            &bandDetect);
        AAD_ERROR ("AAD_CMD_SET_BAND_DETECT : band_detect_en = %d, band_4P5 = %d\n",
            bandDetect.band_detect_en, bandDetect.band_4P5);
        AAD_ERROR ("AAD_CMD_SET_BAND_DETECT : band_6P5 = %d\n", bandDetect.band_6P5);
    }
    else if (pstImcCmd->command == 0x03)        //AAD_CMD_SET_BAND
    {
        AadCmdSetBand bandMode;

        bandMode.band = pstImcCmd->param[0];
        bandMode.band_search_en = pstImcCmd->param[1];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_BAND, MODULE_AAD, sizeof (AadCmdSetBand), &bandMode);
        AAD_ERROR ("AAD_CMD_SET_BAND : band = %d, band_search_en = %d\n", bandMode.band,
            bandMode.band_search_en);
    }
    else if (pstImcCmd->command == 0x04)        //AAD_CMD_SET_HIGH_DEV_LEVEL
    {
        AadCmdSetHighDevLevel filterMode;

        filterMode.high_dev_level = pstImcCmd->param[0];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_HIGH_DEV_LEVEL, MODULE_AAD,
            sizeof (AAD_CMD_SET_HIGH_DEV_LEVEL), &filterMode);
        AAD_ERROR ("AAD_CMD_SET_HIGH_DEV_LEVEL : filterMode = %d\n", filterMode.high_dev_level);
    }
    else if (pstImcCmd->command == 0x05)        //AAD_CMD_SET_MN_ID_LEVEL
    {
        AadCmdSetMNIDLevel thLevel;

        thLevel.mn_id_threshold_high = pstImcCmd->param[0];
        thLevel.mn_id_threshold_low = pstImcCmd->param[1];
        thLevel.mn_biid_threshold_high = pstImcCmd->param[2];
        thLevel.mn_biid_threshold_low = pstImcCmd->param[3];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_MN_ID_LEVEL, MODULE_AAD, sizeof (AadCmdSetMNIDLevel),
            &thLevel);
        AAD_ERROR
            ("AAD_CMD_SET_MN_ID_LEVEL : mn_id_threshold_high   = %d, mn_id_threshold_low   = %d\n",
            thLevel.mn_id_threshold_high, thLevel.mn_id_threshold_low);
        AAD_ERROR
            ("AAD_CMD_SET_MN_ID_LEVEL : mn_biid_threshold_high = %d, mn_biid_threshold_low = %d\n",
            thLevel.mn_biid_threshold_high, thLevel.mn_biid_threshold_low);
    }
    else if (pstImcCmd->command == 0x06)        //AAD_CMD_SET_NICAM_ERROR_LEVEL
    {
        AadCmdSetNICAMErrorLevel thLevel;

        thLevel.nicam_error_threshold_high = pstImcCmd->param[0];
        thLevel.nicam_error_threshold_low = pstImcCmd->param[1];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_NICAM_ERROR_LEVEL, MODULE_AAD,
            sizeof (AadCmdSetNICAMErrorLevel), &thLevel);
        AAD_ERROR
            ("AAD_CMD_SET_NICAM_ERROR_LEVEL : nicam_error_threshold_high = %d, nicam_error_threshold_low = %d\n",
            thLevel.nicam_error_threshold_high, thLevel.nicam_error_threshold_low);
    }
    else if (pstImcCmd->command == 0x07)        //AAD_CMD_SET_A2_SOUND_MODE
    {
        AadCmdSetA2SoundMode a2SoundMode;

        a2SoundMode.a2_sound_mode = pstImcCmd->param[0];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_A2_SOUND_MODE, MODULE_AAD,
            sizeof (AadCmdSetA2SoundMode), &a2SoundMode);
        AAD_ERROR ("AAD_CMD_SET_A2_SOUND_MODE : a2_sound_mode = %d\n", a2SoundMode.a2_sound_mode);
    }
    else if (pstImcCmd->command == 0x08)        //AAD_CMD_SET_BTSC_SOUND_MODE
    {
        AadCmdSetBTSCSoundMode btscSoundMode;

        btscSoundMode.btsc_sound_mode = pstImcCmd->param[0];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_BTSC_SOUND_MODE, MODULE_AAD,
            sizeof (AadCmdSetBTSCSoundMode), &btscSoundMode);
        AAD_ERROR ("AAD_CMD_SET_BTSC_SOUND_MODE : btsc_sound_mode = %d\n",
            btscSoundMode.btsc_sound_mode);
    }
    else if (pstImcCmd->command == 0x09)        //AAD_CMD_SET_NICAM_SOUND_MODE
    {
        AadCmdSetNICAMSoundMode nicamSoundMode;

        nicamSoundMode.nicam_sound_mode = pstImcCmd->param[0];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_NICAM_SOUND_MODE, MODULE_AAD,
            sizeof (AadCmdSetNICAMSoundMode), &nicamSoundMode);
        AAD_ERROR ("AAD_CMD_SET_NICAM_SOUND_MODE : nicam_sound_mode = %d\n",
            nicamSoundMode.nicam_sound_mode);
    }
    else if (pstImcCmd->command == 0x0A)        //AAD_CMD_SET_NICAM_SYSTEM
    {
        AadCmdSetNICAMSystem nicamMode;

        nicamMode.nicam_system = pstImcCmd->param[0];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_NICAM_SYSTEM, MODULE_AAD, sizeof (AadCmdSetNICAMSystem),
            &nicamMode);
        AAD_ERROR ("AAD_CMD_SET_NICAM_SYSTEM : nicam_system = %d\n", nicamMode.nicam_system);
    }
    else if (pstImcCmd->command == 0x0B)        //AAD_CMD_SET_MUTE
    {
        AadCmdSetMute muteMode;

        muteMode.mute = pstImcCmd->param[0];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_MUTE, MODULE_AAD, sizeof (AadCmdSetMute), &muteMode);
        AAD_ERROR ("AAD_CMD_SET_MUTE : mute = %d\n", muteMode.mute);
    }
    else if (pstImcCmd->command == 0x0C)        //AAD_CMD_SET_AUTO_SOUND_MODE
    {
        AadCmdSetAutoSoundMode autoMode;

        autoMode.auto_sound_mode = pstImcCmd->param[0];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_AUTO_SOUND_MODE, MODULE_AAD,
            sizeof (AadCmdSetAutoSoundMode), &autoMode);
        AAD_ERROR ("AAD_CMD_SET_AUTO_SOUND_MODE : auto_sound_mode = %d\n",
            autoMode.auto_sound_mode);
    }
    else if (pstImcCmd->command == 0x0D)        //AAD_CMD_SET_PILOT_INFO
    {
        AadCmdSetPilotInfo pilotInfo;

        pilotInfo.paln_mode = pstImcCmd->param[0];
        pilotInfo.sap_freq_sel = pstImcCmd->param[1];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_PILOT_INFO, MODULE_AAD, sizeof (AadCmdSetPilotInfo),
            &pilotInfo);
        AAD_ERROR ("AAD_CMD_SET_PILOT_INFO : paln_mode = %d, sap_freq_sel = %d\n",
            pilotInfo.paln_mode, pilotInfo.sap_freq_sel);
    }
    else if (pstImcCmd->command == 0x0F)        //AAD_CMD_SET_SOUND_MODE
    {
        AadCmdSetSoundMode soundMode;

        soundMode.sound_mode = pstImcCmd->param[0];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_SOUND_MODE, MODULE_AAD, sizeof (AadCmdSetSoundMode),
            &soundMode);
        AAD_ERROR ("AAD_CMD_SET_SOUND_MODE : sound_mode = %d\n", soundMode.sound_mode);
    }
    else if (pstImcCmd->command == 0x20)        //AAD_CMD_SET_FIR2_RAM_SEL
    {
        AadCmdSetFir2RamSel firMode;

        firMode.ch1_fir2_ram_sel = pstImcCmd->param[0];
        firMode.ch2_fir2_ram_sel = pstImcCmd->param[1];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_FIR2_RAM_SEL, MODULE_AAD, sizeof (AadCmdSetFir2RamSel),
            &firMode);
        AAD_ERROR ("AAD_CMD_SET_FIR_MODE : ch1_fir2_ram_sel = %d, ch2_fir2_ram_sel = %d\n",
            firMode.ch1_fir2_ram_sel, firMode.ch2_fir2_ram_sel);
    }
    else if (pstImcCmd->command == 0x21)        //AAD_CMD_SET_PARAM
    {
        AadCmdSetParam setParam;

        setParam.FnMode = pstImcCmd->param[0];
        setParam.DataOption = pstImcCmd->param[1];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_PARAM, MODULE_AAD, sizeof (AadCmdSetParam), &setParam);
        AAD_ERROR ("AAD_CMD_SET_PARAM : FnMode = %d, DataOption = %d\n", setParam.FnMode,
            setParam.DataOption);
    }
    else if (pstImcCmd->command == 0x22)        //AAD_CMD_GET_PARAM
    {
        AadCmdGetParam getParam;

        getParam.FnMode = pstImcCmd->param[0];
        getParam.DataOption = pstImcCmd->param[1];

        AUDIO_IMC_SendCmdParam (AAD_CMD_GET_PARAM, MODULE_AAD, sizeof (AadCmdGetParam), &getParam);
        AAD_ERROR ("AAD_CMD_GET_PARAM : FnMode = %d, DataOption = %d\n", getParam.FnMode,
            getParam.DataOption);
    }
    else if (pstImcCmd->command == 0x23)        //AAD_CMD_SET_SIFROMSEL
    {
        AadCmdSetSifRomSel sifSel;

        sifSel.sifromsel = pstImcCmd->param[0];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_SIFROMSEL, MODULE_AAD, sizeof (AadCmdSetSifRomSel),
            &sifSel);
        AAD_ERROR ("AAD_CMD_SET_AGC : sifromsel = %d\n", sifSel.sifromsel);
    }
    else if (pstImcCmd->command == 0x24)        //AAD_CMD_SET_SYSTEM_SELECT
    {
        AadCmdSetSystemSelect systemSelect;

        systemSelect.system_select = pstImcCmd->param[0];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_SYSTEM_SELECT, MODULE_AAD,
            sizeof (AadCmdSetSystemSelect), &systemSelect);
        AAD_ERROR ("AAD_CMD_SET_SYSTEM_SELECT : system_select = %d\n", systemSelect.system_select);
    }
    else if (pstImcCmd->command == 0x25)        //AAD_CMD_SET_DEMOD_FILTER
    {
        AadCmdSetDemodFilter demodFilter;

        demodFilter.demod1_filter = pstImcCmd->param[0];
        demodFilter.demod2_filter = pstImcCmd->param[1];
        demodFilter.demod1_dev = pstImcCmd->param[2];
        demodFilter.demod2_dev = pstImcCmd->param[3];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_DEMOD_FILTER, MODULE_AAD, sizeof (AadCmdSetDemodFilter),
            &demodFilter);
        AAD_ERROR ("AAD_CMD_SET_DEMOD_FILTER : demod1_filter = %d, demod2_filter = %d\n",
            demodFilter.demod1_filter, demodFilter.demod2_filter);
        AAD_ERROR ("AAD_CMD_SET_DEMOD_FILTER : demod1_dev    = %d, demod1_dev    = %d\n",
            demodFilter.demod1_dev, demodFilter.demod2_dev);
    }
    else if (pstImcCmd->command == 0x26)        //AAD_CMD_SET_SOUND_SHIFT
    {
        AadCmdSetSoundShift soundShift;

        soundShift.a2_sound_shift = pstImcCmd->param[0];
        soundShift.mna2_sound_shift = pstImcCmd->param[1];
        soundShift.btsc_sound_shift = pstImcCmd->param[2];
        soundShift.nicam_sound_shift = pstImcCmd->param[3];
        soundShift.fm_am_sound_shift = pstImcCmd->param[4];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_SOUND_SHIFT, MODULE_AAD, sizeof (AadCmdSetSoundShift),
            &soundShift);
        AAD_ERROR ("AAD_CMD_SET_SOUND_SHIFT : a2_sound_shift	 = %d, mna2_sound_shift  = %d\n",
            soundShift.a2_sound_shift, soundShift.mna2_sound_shift);
        AAD_ERROR ("AAD_CMD_SET_SOUND_SHIFT : btsc_sound_shift  = %d, nicam_sound_shift = %d\n",
            soundShift.btsc_sound_shift, soundShift.nicam_sound_shift);
        AAD_ERROR ("AAD_CMD_SET_SOUND_SHIFT : fm_am_sound_shift = %d\n",
            soundShift.fm_am_sound_shift);
    }
    else if (pstImcCmd->command == 0x27)        //AAD_CMD_SET_SIMSTART_CONFIG
    {
        AadCmdSetSimstartConfig simConfig;

        simConfig.simstart = pstImcCmd->param[0];
        simConfig.naad_config = pstImcCmd->param[1];
        simConfig.fir_block = pstImcCmd->param[2];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_SIMSTART_CONFIG, MODULE_AAD,
            sizeof (AadCmdSetSimstartConfig), &simConfig);
        AAD_ERROR ("AAD_CMD_SET_SIMSTART_CONFIG : simstart = %d, naad_config = %d\n",
            simConfig.simstart, simConfig.naad_config);
        AAD_ERROR ("AAD_CMD_SET_SIMSTART_CONFIG : fir_block = %d\n", simConfig.fir_block);
    }
    else if (pstImcCmd->command == 0x28)        //AAD_CMD_SET_BTSC_ST_LEVEL_CONTROL
    {
        AadCmdSetBTSCStereoLevelControl btscLevelControl;

        btscLevelControl.kstmul21 = pstImcCmd->param[0];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_BTSC_ST_LEVEL_CONTROL, MODULE_AAD,
            sizeof (AadCmdSetBTSCStereoLevelControl), &btscLevelControl);
        AAD_ERROR ("AAD_CMD_SET_BTSC_ST_LEVEL_CONTROL : kstmul21 = %d(0x%X)\n",
            btscLevelControl.kstmul21, btscLevelControl.kstmul21);
    }
    else if (pstImcCmd->command == 0x29)        //AAD_CMD_SET_SOUND_LEVEL
    {
        AadCmdSetSoundLevel soundLevel;

        soundLevel.ka2_mono_mul21 = pstImcCmd->param[0];
        soundLevel.ka2_mul21 = pstImcCmd->param[1];
        soundLevel.kmna2_mono_mul21 = pstImcCmd->param[2];
        soundLevel.kmna2_mul21 = pstImcCmd->param[3];
        soundLevel.kbtsc_mono_mul21 = pstImcCmd->param[4];
        soundLevel.kbtsc_mul21 = pstImcCmd->param[5];
        soundLevel.kbtsc_sap_mul21 = pstImcCmd->param[6];
        soundLevel.knicam_mul21 = pstImcCmd->param[7];
        soundLevel.kbgfmam_mono_mul21 = pstImcCmd->param[8];
        soundLevel.kifmam_mono_mul21 = pstImcCmd->param[9];
        soundLevel.kdkfmam_mono_mul21 = pstImcCmd->param[10];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_SOUND_LEVEL, MODULE_AAD, sizeof (AadCmdSetSoundLevel),
            &soundLevel);
        AAD_ERROR ("AAD_CMD_SET_SOUND_LEVEL : ka2_mono_mul21     = %08d(0x%08X)\n",
            soundLevel.ka2_mono_mul21, soundLevel.ka2_mono_mul21);
        AAD_ERROR ("AAD_CMD_SET_SOUND_LEVEL : ka2_mul21          = %08d(0x%08X)\n",
            soundLevel.ka2_mul21, soundLevel.ka2_mul21);
        AAD_ERROR ("AAD_CMD_SET_SOUND_LEVEL : kmna2_mono_mul21   = %08d(0x%08X)\n",
            soundLevel.kmna2_mono_mul21, soundLevel.kmna2_mono_mul21);
        AAD_ERROR ("AAD_CMD_SET_SOUND_LEVEL : kmna2_mul21        = %08d(0x%08X)\n",
            soundLevel.kmna2_mul21, soundLevel.kmna2_mul21);
        AAD_ERROR ("AAD_CMD_SET_SOUND_LEVEL : kbtsc_mono_mul21   = %08d(0x%08X)\n",
            soundLevel.kbtsc_mono_mul21, soundLevel.kbtsc_mono_mul21);
        AAD_ERROR ("AAD_CMD_SET_SOUND_LEVEL : kbtsc_mul21        = %08d(0x%08X)\n",
            soundLevel.kbtsc_mul21, soundLevel.kbtsc_mul21);
        AAD_ERROR ("AAD_CMD_SET_SOUND_LEVEL : kbtsc_sap_mul21    = %08d(0x%08X)\n",
            soundLevel.kbtsc_sap_mul21, soundLevel.kbtsc_sap_mul21);
        AAD_ERROR ("AAD_CMD_SET_SOUND_LEVEL : knicam_mul21       = %08d(0x%08X)\n",
            soundLevel.knicam_mul21, soundLevel.knicam_mul21);
        AAD_ERROR ("AAD_CMD_SET_SOUND_LEVEL : kbgfmam_mono_mul21 = %08d(0x%08X)\n",
            soundLevel.kbgfmam_mono_mul21, soundLevel.kbgfmam_mono_mul21);
        AAD_ERROR ("AAD_CMD_SET_SOUND_LEVEL : kifmam_mono_mul21  = %08d(0x%08X)\n",
            soundLevel.kifmam_mono_mul21, soundLevel.kifmam_mono_mul21);
        AAD_ERROR ("AAD_CMD_SET_SOUND_LEVEL : kdkfmam_mono_mul21 = %08d(0x%08X)\n",
            soundLevel.kdkfmam_mono_mul21, soundLevel.kdkfmam_mono_mul21);
    }

    else if (pstImcCmd->command == 0x2A)        //AAD_CMD_SET_BTSC_CONTROL_PARAM
    {
        AadCmdSetBTSCControlParam btscControlParam;

        btscControlParam.ctrl_pilot_sensitivity = pstImcCmd->param[0];
        btscControlParam.ctrl_l_minus_r_out = pstImcCmd->param[1];
        btscControlParam.ctrl_expander_b = pstImcCmd->param[2];
        btscControlParam.ctrl_expander_a = pstImcCmd->param[3];;
        btscControlParam.ctrl_sap_out = pstImcCmd->param[4];;

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_BTSC_CONTROL_PARAM, MODULE_AAD,
            sizeof (AadCmdSetBTSCControlParam), &btscControlParam);
        AAD_ERROR
            ("AAD_CMD_SET_BTSC_CONTROL_PARAM : ctrl_pilot_sensitivity = 0x%04X, ctrl_l_minus_r_out = 0x%04X\n",
            btscControlParam.ctrl_pilot_sensitivity, btscControlParam.ctrl_l_minus_r_out);
        AAD_ERROR
            ("AAD_CMD_SET_BTSC_CONTROL_PARAM : ctrl_expander_b = 0x%04X, ctrl_expander_a = 0x%04X\n",
            btscControlParam.ctrl_expander_b, btscControlParam.ctrl_expander_a);
        AAD_ERROR ("AAD_CMD_SET_BTSC_CONTROL_PARAM : ctrl_sap_out = 0x%04X\n",
            btscControlParam.ctrl_sap_out);
    }
    else if (pstImcCmd->command == 0x30)        //AAD_CMD_SET_CNR1CNR2_THRESHOLD
    {
        AadCmdSetCnr1Cnr2Threshold cnrThreshold;

        cnrThreshold.cnr1_th_high = pstImcCmd->param[0];
        cnrThreshold.cnr1_th_low = pstImcCmd->param[1];
        cnrThreshold.cnr2_th_high = pstImcCmd->param[2];
        cnrThreshold.cnr2_th_low = pstImcCmd->param[3];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_CNR1CNR2_THRESHOLD, MODULE_AAD,
            sizeof (AadCmdSetCnr1Cnr2Threshold), &cnrThreshold);
        AAD_ERROR ("AAD_CMD_SET_CNR1CNR2_THRESHOLD : cnr1_th_high = 0x%04X, cnr1_th_low = 0x%04X\n",
            cnrThreshold.cnr1_th_high, cnrThreshold.cnr1_th_low);
        AAD_ERROR ("AAD_CMD_SET_CNR1CNR2_THRESHOLD : cnr2_th_high = 0x%04X, cnr2_th_low = 0x%04X\n",
            cnrThreshold.cnr2_th_high, cnrThreshold.cnr2_th_low);
    }
    else if (pstImcCmd->command == 0x31)        //AAD_CMD_SET_PHASENOISE_THRESHOLD
    {
        AadCmdSetPhaseNoiseThreshold phaseThreshold;

        phaseThreshold.phase_noise_th_high = pstImcCmd->param[0];
        phaseThreshold.phase_noise_th_low = pstImcCmd->param[1];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_PHASENOISE_THRESHOLD, MODULE_AAD,
            sizeof (AadCmdSetPhaseNoiseThreshold), &phaseThreshold);
        AAD_ERROR ("AAD_CMD_SET_PHASENOISE_THRESHOLD : phase_noise_th_high = 0x%04X\n",
            phaseThreshold.phase_noise_th_high);
        AAD_ERROR ("AAD_CMD_SET_PHASENOISE_THRESHOLD : phase_noise_th_low	= 0x%04X\n",
            phaseThreshold.phase_noise_th_low);
    }
    else if (pstImcCmd->command == 0x32)        //AAD_CMD_SET_FMSUB_THRESHOLD
    {
        AadCmdSetFMSubThreshold fmSubThreshold;

        fmSubThreshold.fm_sub_mag_th_high = pstImcCmd->param[0];
        fmSubThreshold.fm_sub_mag_th_low = pstImcCmd->param[1];
        fmSubThreshold.fm_sub_noise_th_high = pstImcCmd->param[2];
        fmSubThreshold.fm_sub_noise_th_low = pstImcCmd->param[3];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_FMSUB_THRESHOLD, MODULE_AAD,
            sizeof (AadCmdSetFMSubThreshold), &fmSubThreshold);
        AAD_ERROR
            ("AAD_CMD_SET_FMSUB_THRESHOLD : fm_sub_mag_th_high	= 0x%04X, fm_sub_mag_th_low   = 0x%04X\n",
            fmSubThreshold.fm_sub_mag_th_high, fmSubThreshold.fm_sub_mag_th_low);
        AAD_ERROR
            ("AAD_CMD_SET_FMSUB_THRESHOLD : fm_sub_noise_th_high = 0x%04X, fm_sub_noise_th_low = 0x%04X\n",
            fmSubThreshold.fm_sub_noise_th_high, fmSubThreshold.fm_sub_noise_th_low);
    }
    else if (pstImcCmd->command == 0x33)        //AAD_CMD_SET_PILOTMAG_THRESHOLD
    {
        AadCmdSetPilotMagThreshold pilotMagThreshold;

        pilotMagThreshold.pilot_mag_th_low = pstImcCmd->param[0];
        pilotMagThreshold.pilot_mag_th_low = pstImcCmd->param[1];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_PILOTMAG_THRESHOLD, MODULE_AAD,
            sizeof (AadCmdSetPilotMagThreshold), &pilotMagThreshold);
        AAD_ERROR ("AAD_CMD_SET_PILOTMAG_THRESHOLD : pilot_mag_th_high = 0x%04X\n",
            pilotMagThreshold.pilot_mag_th_high);
        AAD_ERROR ("AAD_CMD_SET_PILOTMAG_THRESHOLD : pilot_mag_th_low	= 0x%04X\n",
            pilotMagThreshold.pilot_mag_th_low);
    }
    else if (pstImcCmd->command == 0x34)        //AAD_CMD_SET_ASD_SCS_THRESHOLD
    {
        AadCmdSetAsdScsThreshold asdScsThreshold;

        asdScsThreshold.mag_asd_scs_th = pstImcCmd->param[0];
        asdScsThreshold.freq_asd_scs_th = pstImcCmd->param[1];
        asdScsThreshold.cnr_asd_th = pstImcCmd->param[2];
        asdScsThreshold.phase_noise_asd_th = pstImcCmd->param[3];
        asdScsThreshold.dqpsk_noise_asd_th = pstImcCmd->param[4];
        asdScsThreshold.cnr_scs_th = pstImcCmd->param[5];
        asdScsThreshold.dqpsk_noise_asd_th = pstImcCmd->param[6];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_ASD_SCS_THRESHOLD, MODULE_AAD,
            sizeof (AadCmdSetAsdScsThreshold), &asdScsThreshold);
        AAD_ERROR
            ("AAD_CMD_SET_ASD_SCS_THRESHOLD : mag_asd_scs_th     = 0x%04X, freq_asd_scs_th	= 0x%04X\n",
            asdScsThreshold.mag_asd_scs_th, asdScsThreshold.freq_asd_scs_th);
        AAD_ERROR
            ("AAD_CMD_SET_ASD_SCS_THRESHOLD : cnr_asd_th         = 0x%04X, phase_noise_asd_th = 0x%04X\n",
            asdScsThreshold.cnr_asd_th, asdScsThreshold.phase_noise_asd_th);
        AAD_ERROR
            ("AAD_CMD_SET_ASD_SCS_THRESHOLD : dqpsk_noise_asd_th = 0x%04X, cnr_asd_th		    = 0x%04X\n",
            asdScsThreshold.dqpsk_noise_asd_th, asdScsThreshold.cnr_asd_th);
        AAD_ERROR ("AAD_CMD_SET_ASD_SCS_THRESHOLD : dqpsk_noise_scs_th = 0x%04X\n",
            asdScsThreshold.dqpsk_noise_scs_th);
    }
    else if (pstImcCmd->command == 0x40)        //AAD_CMD_SET_AADI_RESET_TEST
    {
        AadCmdSetAadiResetTest aadiResetTest;

        aadiResetTest.aadi_mode = pstImcCmd->param[0];
        aadiResetTest.aadi_test_mode = pstImcCmd->param[1];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_AADI_RESET_TEST, MODULE_AAD,
            sizeof (AadCmdSetAadiResetTest), &aadiResetTest);
        AAD_ERROR ("AAD_CMD_SET_AADI_RESET_TEST : aadi_mode = %d, aadi_test_mode = %d\n",
            aadiResetTest.aadi_mode, aadiResetTest.aadi_test_mode);
    }
    else if (pstImcCmd->command == 0x41)        //AAD_CMD_SET_DQPSK_CARRIER_OFFSET_FREQ
    {
        AadCmdSetCarrierOffsetFreq carrierOffsetFreq;

        carrierOffsetFreq.carrier_offset_freq_th = pstImcCmd->param[0];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_DQPSK_CARRIER_OFFSET_FREQ, MODULE_AAD,
            sizeof (AadCmdSetCarrierOffsetFreq), &carrierOffsetFreq);
        AAD_ERROR ("AAD_CMD_SET_DQPSK_CARRIER_OFFSET_FREQ : carrier_offset_freq_th = 0x%04X\n",
            carrierOffsetFreq.carrier_offset_freq_th);
    }
    else if (pstImcCmd->command == 0x42)        //AAD_CMD_SET_FIR_READ_WRITE
    {
        AadCmdSetFirRamWrite firReadWrite;

        firReadWrite.fir1_ch0_filter = pstImcCmd->param[0];
        firReadWrite.fir1_ch1_filter = pstImcCmd->param[1];
        firReadWrite.fir2_ch0_filter = pstImcCmd->param[2];
        firReadWrite.fir2_ch1_filter = pstImcCmd->param[3];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_FIR_READ_WRITE, MODULE_AAD,
            sizeof (AadCmdSetFirRamWrite), &firReadWrite);
        AAD_ERROR ("AAD_CMD_SET_FIR_READ_WRITE : fir1_ch0_filter = 0x%04X\n",
            firReadWrite.fir1_ch0_filter);
        AAD_ERROR ("AAD_CMD_SET_FIR_READ_WRITE : fir1_ch1_filter = 0x%04X\n",
            firReadWrite.fir1_ch1_filter);
        AAD_ERROR ("AAD_CMD_SET_FIR_READ_WRITE : fir2_ch0_filter = 0x%04X\n",
            firReadWrite.fir2_ch0_filter);
        AAD_ERROR ("AAD_CMD_SET_FIR_READ_WRITE : fir2_ch1_filter = 0x%04X\n",
            firReadWrite.fir2_ch1_filter);
    }
    else if (pstImcCmd->command == 0x43)        //AAD_CMD_SET_HW_ENGINE
    {
        AadCmdSetHWEngine setHWEngine;

        setHWEngine.hw_sap_en = pstImcCmd->param[0];
        setHWEngine.hw_pilot_en = pstImcCmd->param[1];
        setHWEngine.hw_a2_id_en = pstImcCmd->param[2];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_HW_ENGINE, MODULE_AAD, sizeof (AadCmdSetHWEngine),
            &setHWEngine);
        AAD_ERROR ("AAD_CMD_SET_HW_ENGINE : hw_sap_en   = %d\n", setHWEngine.hw_sap_en);
        AAD_ERROR ("AAD_CMD_SET_HW_ENGINE : hw_pilot_en = %d, hw_a2_id_en = %d\n",
            setHWEngine.hw_pilot_en, setHWEngine.hw_a2_id_en);
    }
    else if (pstImcCmd->command == 0x44)        //AAD_CMD_SET_EQ_INFO
    {
        AadCmdSetEQInfo setEQInfo;

        setEQInfo.eq_on = pstImcCmd->param[0];

        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_EQ_INFO, MODULE_AAD, sizeof (AadCmdSetEQInfo),
            &setEQInfo);
        AAD_ERROR ("AAD_CMD_SET_EQ_INFO : eq_on = 0x%04X\n", setEQInfo.eq_on);
    }

    return RET_OK;
}
