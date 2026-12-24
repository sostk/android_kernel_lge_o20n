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


/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/
//define Enable SECAM L Volume Adjust
//#define ENABLE_SECAM_L_VOLUME_TEST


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


/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/


/*========================================================================================
	Implementation Group
========================================================================================*/
/**
 * Set a manual volume by aad output mode for User Analog and High Devication mode.
 * @see
*/
int AUD_AAD_SetManualVolumeForAdjust (LX_ATV_AUDIO_MODE_SET_T eAudioModeSet)
{
    AadCmdSetSoundLevel soundLevel;

    //unsigned int ka2_mono_mul21;           /// default : 0x1BAD00 (= 0.8648681640625 * MUL21(=2^21 = 2,097,152))
    //unsigned int ka2_mul21;                /// default : 0x1BAD00 (= 0.8648681640625 * MUL21(=2^21 = 2,097,152))
    //unsigned int kmna2_mono_mul21;         /// default : 0x18623B (= 0.761991024017333984375 * MUL21(=2^21 = 2,097,152))
    //unsigned int kmna2_mul21;              /// default : 0x1A6E1F (= 0.825942516326904296875 * MUL21(=2^21 = 2,097,152))
    //unsigned int kbtsc_mono_mul21;         /// default : 0x10AA3F (= 0.520781993865966796875 * MUL21(=2^21 = 2,097,152))
    //unsigned int kbtsc_mul21;              /// default : 0x198400 (= 0.79736328125 * MUL21(=2^21 = 2,097,152))
    //unsigned int kbtsc_sap_mul21;          /// default : 0x0E76A5 (= 0.451982975006103515625 * MUL21(=2^21 = 2,097,152))
    //unsigned int knicam_mul21;             /// default : 0x470000 (= 2.21875 * MUL21(=2^21 = 2,097,152))
    //unsigned int kbgfmam_mono_mul21;       /// default : 0x1C4C4B (= 0.884313106536865234375 * MUL21(=2^21 = 2,097,152))
    //unsigned int kifmam_mono_mul21;        /// default : 0x1B0068 (= 0.843799591064453125 * MUL21(=2^21 = 2,097,152))
    //unsigned int kdkfmam_mono_mul21;       /// default : 0x1B3E39 (= 0.851345539093017578125 * MUL21(=2^21 = 2,097,152))

    //Set a default value.
    soundLevel.ka2_mono_mul21 = 0x1BAD00;       //DVB A2 FM Mono
    soundLevel.ka2_mul21 = 0x1BAD00;    //DVB A2 FM Stereo
    soundLevel.kmna2_mono_mul21 = 0x18623B;     //Korea A2, AJJA M/N A2 FM Mono
    soundLevel.kmna2_mul21 = 0x1A6E1F;  //Korea A2, AJJA M/N A2 FM Stereo
    soundLevel.kbtsc_mono_mul21 = 0x10AA3F;     //BTSC Mono
    soundLevel.kbtsc_mul21 = 0x198400;  //BTSC Stereo
    soundLevel.kbtsc_sap_mul21 = 0x0E76A5;      //BTSC SAP
    soundLevel.knicam_mul21 = 0x470000; //NICAM
    soundLevel.kbgfmam_mono_mul21 = 0x1C4C4B;   //B/G FM Mono
    soundLevel.kifmam_mono_mul21 = 0x1B0068;    //I   FM Mono
    soundLevel.kdkfmam_mono_mul21 = 0x1B3E39;   //D/K FM Mono

    //Set a a2 level in AJJA M/N A2 signal.
    if ((g_eAudAadInitType != LX_AAD_INIT_ATSC_A2_SELECT)
        && (g_eAudAadInitType != LX_AAD_INIT_ATSC_BTSC_SELECT)
        && (g_i_eAudSystem == LX_AAD_SIF_SYSTEM_MN))
    {
        //Sound Ouput Level(hoon.heo, 2016.11.02), KMNA2_MONO_MUL21: 0x1DA000, KMNA2_MUL21:0x200000
        soundLevel.kmna2_mono_mul21 = 0x1DA000;
        soundLevel.kmna2_mul21 = 0x200000;
    }
    //Set a BTSC level in BTSC signal.
    else if ((g_eAudAadInitType == LX_AAD_INIT_ATSC_BTSC_SELECT)
        && (g_i_eAudSystem == LX_AAD_SIF_SYSTEM_MN))
    {
        //Sound Ouput Level(seoktae.jeon, 2017.09.30), kbtsc_mono_mul21: 0x120000, kbtsc_mul21:0x144000, kbtsc_sap_mul21:0x0B0000
        //Sound Ouput Level(seoktae.jeon, 2017.10.01), kbtsc_mono_mul21: 0x120000, kbtsc_mul21:0x144000, kbtsc_sap_mul21:0x0D0000
        //Sound Ouput Level(seoktae.jeon, 2017.11.08), kbtsc_mono_mul21: 0x110000, kbtsc_mul21:0x178000, kbtsc_sap_mul21:0x0E0000
        soundLevel.kbtsc_mono_mul21 = 0x110000; //BTSC Mono
        soundLevel.kbtsc_mul21 = 0x178000;      //BTSC Stereo
        soundLevel.kbtsc_sap_mul21 = 0x0E0000;  //BTSC SAP
    }

    //Check a audio aad volume change.
    if (soundLevel.kmna2_mul21 != g_ui32AudAadVolume.kmna2_mul21)
    {
        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_SOUND_LEVEL, MODULE_AAD, sizeof (AadCmdSetSoundLevel),
            &soundLevel);
        AAD_DEBUG ("AAD_CMD_SET_SOUND_LEVEL : kmna2_mono_mul21 = 0x%08X, kmna2_mul21 = 0x%08X\n",
            soundLevel.kmna2_mono_mul21, soundLevel.kmna2_mul21);
    }
    else if (soundLevel.kbtsc_mono_mul21 != g_ui32AudAadVolume.kbtsc_mono_mul21)
    {
        AUDIO_IMC_SendCmdParam (AAD_CMD_SET_SOUND_LEVEL, MODULE_AAD, sizeof (AadCmdSetSoundLevel),
            &soundLevel);
        AAD_DEBUG
            ("AAD_CMD_SET_SOUND_LEVEL : kbtsc_mono_mul21 = 0x%08X, kbtsc_mul21 = 0x%08X, kbtsc_sap_mul21 = 0x%08X\n",
            soundLevel.kbtsc_mono_mul21, soundLevel.kbtsc_mul21, soundLevel.kbtsc_sap_mul21);
    }

    return RET_OK;
}


/******************************************************************************
	Static 함수 정의 (Static Function Definitions)
******************************************************************************/
