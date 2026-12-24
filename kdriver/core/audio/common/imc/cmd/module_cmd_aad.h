/*
 * Copyright (c) 2017 by SIC Lab. LG Electronics Inc.
 *
 * This program or software including the accompanying associated documentation
 * (“Software”) is the proprietary software of LG Electronics Inc. and or its
 * licensors, and may only be used, duplicated, modified or distributed pursuant
 * to the terms and conditions of a separate written license agreement between you
 * and LG Electronics Inc. (“Authorized License”). Except as set forth in an
 * Authorized License, LG Electronics Inc. grants no license (express or implied),
 * rights to use, or waiver of any kind with respect to the Software, and LG
 * Electronics Inc. expressly reserves all rights in and to the Software and all
 * intellectual property therein. If you have no Authorized License, then you have
 * no rights to use the Software in any ways, and should immediately notify LG
 * Electronics Inc. and discontinue all use of the Software.
 *
 * Alternatively, this file may be used under the terms of the GNU
 * General Public License version 2.0 as published by the Free Software
 * Foundation and appearing in the file LICENSE.GPL included in the
 * packaging of this file.  Please review the following information to
 * ensure the GNU General Public License version 2.0 requirements will be
 * met: https://www.gnu.org/licenses/old-licenses/gpl-2.0.html
 */

#ifndef __MODULE_CMD_AAD_H__
#define __MODULE_CMD_AAD_H__

#include "imc/adec_imc_cmd.h"

#define AAD_CMD_SET_GAIN                          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x00), AadCmdSetGain)
#define AAD_CMD_SET_AGC                           ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x01), AadCmdSetAgc)
#define AAD_CMD_SET_BAND_DETECT                   ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x02), AadCmdSetBandDetect)
#define AAD_CMD_SET_BAND                          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x03), AadCmdSetBand)
#define AAD_CMD_SET_HIGH_DEV_LEVEL                ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x04), AadCmdSetHighDevLevel)
#define AAD_CMD_SET_MN_ID_LEVEL                   ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x05), AadCmdSetMNIDLevel)
#define AAD_CMD_SET_NICAM_ERROR_LEVEL             ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x06), AadCmdSetNICAMErrorLevel)
#define AAD_CMD_SET_A2_SOUND_MODE                 ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x07), AadCmdSetA2SoundMode)
#define AAD_CMD_SET_BTSC_SOUND_MODE               ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x08), AadCmdSetBTSCSoundMode)
#define AAD_CMD_SET_NICAM_SOUND_MODE              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x09), AadCmdSetNICAMSoundMode)
#define AAD_CMD_SET_NICAM_SYSTEM                  ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x0A), AadCmdSetNICAMSystem)
#define AAD_CMD_SET_MUTE                          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x0B), AadCmdSetMute)
#define AAD_CMD_SET_AUTO_SOUND_MODE               ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x0C), AadCmdSetAutoSoundMode)
#define AAD_CMD_SET_PILOT_INFO                    ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x0D), AadCmdSetPilotInfo)
#define AAD_CMD_SET_SOUND_MODE                    ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x0F), AadCmdSetSoundMode)

#define AAD_CMD_SET_FIR_MODE                      ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x20), AadCmdSetFirMode)
#define AAD_CMD_SET_FIR2_RAM_SEL                  ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x20), AadCmdSetFir2RamSel)
#define AAD_CMD_SET_PARAM                         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x21), AadCmdSetParam)
#define AAD_CMD_GET_PARAM                         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x22), AadCmdGetParam)
#define AAD_CMD_SET_SIFROMSEL                     ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x23), AadCmdSetSifRomSel)
#define AAD_CMD_SET_SYSTEM_SELECT                 ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x24), AadCmdSetSystemSelect)
#define AAD_CMD_SET_DEMOD_FILTER                  ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x25), AadCmdSetDemodFilter)
#define AAD_CMD_SET_SOUND_SHIFT                   ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x26), AadCmdSetSoundShift)
#define AAD_CMD_SET_SIMSTART_CONFIG               ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x27), AadCmdSetSimstartConfig)
#define AAD_CMD_SET_BTSC_ST_LEVEL_CONTROL         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x28), AadCmdSetBTSCStereoLevelControl)
#define AAD_CMD_SET_SOUND_LEVEL                   ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x29), AadCmdSetSoundLevel)
#define AAD_CMD_SET_BTSC_CONTROL_PARAM            ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x2A), AadCmdSetBTSCControlParam)

#define AAD_CMD_SET_CNR1CNR2_THRESHOLD            ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x30), AadCmdSetCnr1Cnr2Threshold)
#define AAD_CMD_SET_PHASENOISE_THRESHOLD          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x31), AadCmdSetPhaseNoiseThreshold)
#define AAD_CMD_SET_FMSUB_THRESHOLD               ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x32), AadCmdSetFMSubThreshold)
#define AAD_CMD_SET_PILOTMAG_THRESHOLD            ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x33), AadCmdSetPilotMagThreshold)
#define AAD_CMD_SET_ASD_SCS_THRESHOLD             ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x34), AadCmdSetAsdScsThreshold)

#define AAD_CMD_SET_AADI_RESET_TEST               ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x40), AadCmdSetAadiResetTest)
#define AAD_CMD_SET_DQPSK_CARRIER_OFFSET_FREQ     ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x41), AadCmdSetCarrierOffsetFreq)
#define AAD_CMD_SET_FIR_READ_WRITE                ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x42), AadCmdSetFirReadWrite)
#define AAD_CMD_SET_FIR_RAM_WRITE                 ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x42), AadCmdSetFirRamWrite)
#define AAD_CMD_SET_HW_ENGINE                     ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x43), AadCmdSetHWEngine)
#define AAD_CMD_SET_EQ_INFO                       ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x44), AadCmdSetEQInfo)

#define AAD_CMD_DATA_DROP                         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AAD, 0x50), AadCmdDataDrop)

/**
 * Set volume command를 정의한 구조체.
 */
typedef struct _AadCmdSetGain
{
    unsigned int volume;                    // 0dB 0x800000
}AadCmdSetGain;

/**
 * Set AGC command를 정의한 구조체.
 */
typedef struct _AadCmdSetAgc
{
    unsigned int agc_en;                    // 0 : Disable , 1 : Enable
    unsigned int target_sif_mag;            // default value is not fixed
    unsigned int manual_gain_en;            // 0 : Disable , 1 : Enable
    unsigned int manual_gain;               // default value is not fixed
}AadCmdSetAgc;

/**
 * Set Band Detect command를 정의한 구조체.
 */
typedef struct _AadCmdSetBandDetect
{
    unsigned int band_detect_en;            // 0 : disable, 1 : enable
    unsigned int band_4P5;                  // 0 : BTSC , 1 : KOREA, 2 : Other, 3 : Invalid
    unsigned int band_6P5;                  // 0 : SECAM_L, 1 : DK, 2 : Invalid
}AadCmdSetBandDetect;

/**
 * Set Band command를 정의한 구조체.
 */
typedef struct _AadCmdSetBand
{
    // BG = 0;
    // I  = 1;
    // DK = 2;
    // L  = 3;
    // MNA2 = 4;
    // BTSC = 5;
    // BG_MONO = 6;
    unsigned int band;
    unsigned int band_search_en;             // 0; disable, 1 ; Once Search enable, 2; Continuous Search
}AadCmdSetBand;

/**
 * Set High Deviation Mode command를 정의한 구조체.
 */
typedef struct _AadCmdSetHighDevLevel
{
    // Level_Off  = 0; //  50Khz
    // Level_1    = 1; // 100Khz
    // Level_2    = 2; // 200Khz
    // Level_3    = 3; // 300Khz
    // Level_4    = 4; // 400Khz
    // Level_5    = 5; // 500Khz
    // Level_Auto = 6; // Auto
    unsigned int high_dev_level;//default value : 1
}AadCmdSetHighDevLevel;

/**
 * Set MN St/Bi ID Threshold command를 정의한 구조체.
 */
typedef struct _AadCmdSetMNIDLevel
{
    unsigned int mn_id_threshold_high;       // default 0x12
    unsigned int mn_id_threshold_low;        // default 0x0e
    unsigned int mn_biid_threshold_high;     // default 0x2a
    unsigned int mn_biid_threshold_low;      // default 0x0f
}AadCmdSetMNIDLevel;

/**
 * Set NICAM Error Threshold command를 정의한 구조체.
 */
typedef struct _AadCmdSetNICAMErrorLevel
{
    unsigned int nicam_error_threshold_high; // default 0x50
    unsigned int nicam_error_threshold_low;  // default 0x30
}AadCmdSetNICAMErrorLevel;

/**
 * Set Analog Audio A2 Sound Mode command를 정의한 구조체.
 */
typedef struct _AadCmdSetA2SoundMode
{
    //  0 ; Mono
    //  1 ; Stereo
    //  2 ; A(for Bilingual Main)
    //  3 ; B(for Bilingual Sub)
    //  4 ; A+B(for Bilingual Main+Sub/2)
    //  5 ; Unknown
    unsigned int a2_sound_mode;
}AadCmdSetA2SoundMode;

/**
 * Set Analog Audio BTSC Sound Mode command를 정의한 구조체.
 */
typedef struct _AadCmdSetBTSCSoundMode
{
    //  0 ; Mono
    //  1 ; Stereo
    //  2 ; SAP
    //  3 ; Unknown
    unsigned int btsc_sound_mode;
}AadCmdSetBTSCSoundMode;

/**
 * Set Analog Audio NICAM Sound Mode command를 정의한 구조체.
 */
typedef struct _AadCmdSetNICAMSoundMode
{
    //  0 ; AM/FM -Mono
    //  1 ; Nicam - Mono
    //  2 ; Nicam - Stereo
    //  3 ; Nicam - A(for Bilingual Main)
    //  4 ; Nicam - B(for Bilingual Sub)
    //  5 ; Nicam - A+B(for Bilingual Main+Sub/2)
    //  6 ; Unknown
    unsigned int nicam_sound_mode;
}AadCmdSetNICAMSoundMode;

/**
 * Set Analog Audio NICAM Mode command를 정의한 구조체.
 */
typedef struct _AadCmdSetNICAMSystem
{
    //  0 ; Others
    //  1 ; Nicam
    unsigned int nicam_system;
}AadCmdSetNICAMSystem;

/**
 * Set Mute command를 정의한 구조체.
 */
typedef struct _AadCmdSetMute
{
    //  0 ; Mute Off
    //  1 ; Mute On
    unsigned int mute;
}AadCmdSetMute;

/**
 * Set Auto Sound Mode command를 정의한 구조체.
 */
typedef struct _AadCmdSetAutoSoundMode
{
    //  0 ; Auto Sound Mode Off
    //  1 ; Auto Sound Mode On
    unsigned int auto_sound_mode;
}AadCmdSetAutoSoundMode;

/**
 * Set PAL Info command를 정의한 구조체.
 */
typedef struct _AadCmdSetPilotInfo
{
    unsigned int paln_mode;// 0 ; PAL-N Carrier 15.7342Khz, 1 : 15.625Khz
    unsigned int sap_freq_sel;// 0 ; Fixed Frequecy of SoC, 1 ; SAP carrier uses 5 times of Pilot PLL
}AadCmdSetPilotInfo;

/**
 * Set Carrier Offset Freq command를 정의한 구조체.
 */
typedef struct _AadCmdSetCarrierOffsetFreq
{
    unsigned int carrier_offset_freq_th;// default : 0x12C
}AadCmdSetCarrierOffsetFreq;

typedef struct _AadCmdSetSoundMode
{
    unsigned int sound_mode;
/*
    AUD_A2_MONO = 0,// 0
    AUD_A2_STEREO,// 1
    AUD_A2_BIL_MAIN,// 2
    AUD_A2_BIL_SUB,// 3
    AUD_A2_DUAL_A_B,// 4
    AUD_A2_UNKNOWN,// 5
    AUD_BTSC_MONO,// 6
    AUD_BTSC_STEREO,// 7
    AUD_BTSC_SAP,// 8
    AUD_BTSC_UNKNOWN,// 9
    AUD_NICAM_FM_AM_MONO,// 10(0xa)
    AUD_NICAM_MONO,// 11(0xb)
    AUD_NICAM_STEREO,// 12(0xc)
    AUD_NICAM_DUAL_MONO_MAIN,// 13(0xd)
    AUD_NICAM_DUAL_MONO_SUB,// 14(0xe)
    AUD_NICAM_DUAL_MONO,// 15(0xf)
    AUD_NICAM_UNKNOWN,// 16(0x10)
*/
}AadCmdSetSoundMode;




//----------------------------------------
/**
 * Set fir command를 정의한 구조체.
 */
typedef struct _AadCmdSetFirMode
{
    unsigned int ch1_fir2_ram_sel;
    unsigned int ch2_fir2_ram_sel;
    unsigned int ch1_fir1_high;
}AadCmdSetFirMode;

//----------------------------------------
/**
 * Set fir2 ram select command를 정의한 구조체.
 */
typedef struct _AadCmdSetFir2RamSel
{
    unsigned int ch1_fir2_ram_sel;
    unsigned int ch2_fir2_ram_sel;
}AadCmdSetFir2RamSel;

/**
 * Set parameter command를 정의한 구조체.
 */
typedef struct _AadCmdSetParam{
    unsigned int FnMode;                    ///< fn number => 0 ; A2, 1 ; BTSC, 2 ; NICAM
    unsigned int DataOption;                ///< PARAMUPDATEMODE 0 : init_only, 1 : variables, 2 : all
}AadCmdSetParam;

/**
 * Get parameter command를 정의한 구조체.
 */
typedef struct _AadCmdGetParam{
    unsigned int FnMode;                    ///< fn number ('all' mode is not available.) => 0 ; A2, 1 ; BTSC, 2 ; NICAM, 3 ; Main
    unsigned int DataOption;                ///< PARAMUPDATEMODE 0 : init_only, 1 : variables ('all' mode is not available.)
}AadCmdGetParam;

/**
 * Set SIF ROMSEL command를 정의한 구조체.
 */
typedef struct _AadCmdSetSifRomSel{
    unsigned int sifromsel;                 ///< 3 : I-NICAM, 9 : External SIF(Default)
}AadCmdSetSifRomSel;

/**
 * Set System Select command를 정의한 구조체.
 */
//    0x0      B/G         5.5/5.7421875       FM-Stereo (A2)
//    0x1      B/G         5.5/5.85                 FM-Mono/NICAM
//    0x2      L              6.5/5.85                AM-Mono/NICAM
//    0x3      I              6.0/6.552               FM-Mono/NICAM
//    0x4      D/K         6.5/6.2578125       FM-Stereo (A2, D/K1)
//    0x5      D/K         6.5/6.7421875       FM-Stereo (A2, D/K2)
//    0x6      D/K         6.5/5.7421875       FM-Stereo (A2, D/K3)
//    0x7      D/K         6.5/5.85                 FM-Mono/NICAM (D/K, NICAM)
//    0x8      M/N         4.5/4.724212        FM-Stereo (A2)
//    0xA      M/N         4.5                         FM-Stereo + SAP (BTSC)
//    0xF      FM-Radio 4.5                         Unknown System
typedef struct _AadCmdSetSystemSelect{
    unsigned int system_select;
}AadCmdSetSystemSelect;

/**
 * Set Demod Filter command를 정의한 구조체.
 */
typedef struct _AadCmdSetDemodFilter{
    unsigned int demod1_filter;            ///0x0 : 50kHz,  0x1 : 100kHz,   0x2 : 200kHz, 0x3 : 300kHz,  0x4 : 400kHz, 0x5 : 500KHz,   0x6 : 150KHz, 0x7 : RAM
    unsigned int demod2_filter;            ///0x0 : 50kHz,  0x1 : SRRC 40%, 0x2 : SRRC 100%, 0x3 : 500kHz,  0x4 : RAM
    unsigned int demod1_dev;               ///0x0 : 1,  0x1 : 1/2,   0x2 : 1/3, 0x3 : 1/4,  0x4 : 1/5,  0x5 : 1/5
    unsigned int demod2_dev;               ///0x0 : 1,  0x1 : 1/2,   0x2 : 1/3, 0x3 : 1/4,  0x4 : 1/5,  0x5 : 1/5
}AadCmdSetDemodFilter;

/**
 * Set Sound Shift command를 정의한 구조체.
 */
typedef struct _AadCmdSetSoundShift{
    unsigned int a2_sound_shift;           /// default : 5
    unsigned int mna2_sound_shift;         /// default : 4
    unsigned int btsc_sound_shift;         /// default : 2
    unsigned int nicam_sound_shift;        /// default : 0
    unsigned int fm_am_sound_shift;        /// default : 5
}AadCmdSetSoundShift;

/**
 * Set SIMSTART CONFIG command를 정의한 구조체.
 */
typedef struct _AadCmdSetSimstartConfig{
    unsigned int simstart;                  /// 0 :  AAD FE Function Disable, 1 : Enable
    unsigned int naad_config;               /// 0 :  FIR Write Enable, 1 : FIR Write Disable => it must be high before SimStart = '1'.
    unsigned int fir_block;                 /// 0 :  FIR Block Disable, 1 : FIR Block Enable => it must be high before SimStart = '1'.
}AadCmdSetSimstartConfig;

/**
 * Set BTSC Stereo Level Control command를 정의한 구조체.
 */
typedef struct _AadCmdSetBTSCStereoLevelControl{
    unsigned int kstmul21;                  /// default : 0xB5000
}AadCmdSetBTSCStereoLevelControl;

/**
 * Set Sound Level command를 정의한 구조체.
 */
typedef struct _AadCmdSetSoundLevel{
    unsigned int ka2_mono_mul21;           /// default : 0x1BAD00 (= 0.8648681640625 * MUL21(=2^21 = 2,097,152))
    unsigned int ka2_mul21;                /// default : 0x1BAD00 (= 0.8648681640625 * MUL21(=2^21 = 2,097,152))
    unsigned int kmna2_mono_mul21;         /// default : 0x18623B (= 0.761991024017333984375 * MUL21(=2^21 = 2,097,152))
    unsigned int kmna2_mul21;              /// default : 0x1A6E1F (= 0.825942516326904296875 * MUL21(=2^21 = 2,097,152))
    unsigned int kbtsc_mono_mul21;         /// default : 0x10AA3F (= 0.520781993865966796875 * MUL21(=2^21 = 2,097,152))
    unsigned int kbtsc_mul21;              /// default : 0x198400 (= 0.79736328125 * MUL21(=2^21 = 2,097,152))
    unsigned int kbtsc_sap_mul21;          /// default : 0x0E76A5 (= 0.451982975006103515625 * MUL21(=2^21 = 2,097,152))
    unsigned int knicam_mul21;             /// default : 0x470000 (= 2.21875 * MUL21(=2^21 = 2,097,152))
    unsigned int kbgfmam_mono_mul21;       /// default : 0x1C4C4B (= 0.884313106536865234375 * MUL21(=2^21 = 2,097,152))
    unsigned int kifmam_mono_mul21;        /// default : 0x1B0068 (= 0.843799591064453125 * MUL21(=2^21 = 2,097,152))
    unsigned int kdkfmam_mono_mul21;       /// default : 0x1B3E39 (= 0.851345539093017578125 * MUL21(=2^21 = 2,097,152))
    unsigned int klfmam_mono_mul21;        /// default : 0x1B3E39 (= 0.851345539093017578125 * MUL21(=2^21 = 2,097,152))
}AadCmdSetSoundLevel;

/**
 * Set BTSC Control Param command를 정의한 구조체.
 */
typedef struct _AadCmdSetBTSCControlParam{
    unsigned int ctrl_pilot_sensitivity;    /// default : 0,  Pilot Sensitivity
    unsigned int ctrl_l_minus_r_out;        /// default : 3,  L-R output control
    unsigned int ctrl_expander_b;           /// default : 32, Expander Spectral Control(b-value)
    unsigned int ctrl_expander_a;           /// default : 2,  Expander Wideband Control(a-value)
    unsigned int ctrl_sap_out;              /// default : 5,  SAP output control
}AadCmdSetBTSCControlParam;

/**
 * Set CNR1 & CNR2 Threshold command를 정의한 구조체.
 */
typedef struct _AadCmdSetCnr1Cnr2Threshold{
    unsigned int cnr1_th_high;              /// default : 0x110
    unsigned int cnr1_th_low;               /// default : 0xB0
    unsigned int cnr2_th_high;              /// default : 0xE0
    unsigned int cnr2_th_low;               /// default : 0xC0
}AadCmdSetCnr1Cnr2Threshold;

/**
 * Set Phase Noise Threshold command를 정의한 구조체.
 */
typedef struct _AadCmdSetPhaseNoiseThreshold{
    unsigned int phase_noise_th_high;       /// default : 0x1000
    unsigned int phase_noise_th_low;        /// default : 0x400
}AadCmdSetPhaseNoiseThreshold;


/**
 * Set FM Sub Mag & Noise Threshold command를 정의한 구조체.
 */
typedef struct _AadCmdSetFMSubThreshold{
    unsigned int fm_sub_mag_th_high;        /// default : 0x46
    unsigned int fm_sub_mag_th_low;         /// default : 0x32
    unsigned int fm_sub_noise_th_high;      /// default : 0x96
    unsigned int fm_sub_noise_th_low;       /// default : 0x82
}AadCmdSetFMSubThreshold;


/**
 * Set Pilot Mag Threshold command를 정의한 구조체.
 */
typedef struct _AadCmdSetPilotMagThreshold{
    unsigned int pilot_mag_th_high;         /// default : 0x5A
    unsigned int pilot_mag_th_low;          /// default : 0x46
}AadCmdSetPilotMagThreshold;

/**
 * Set BTSC Stereo Level Control command를 정의한 구조체.
 */
typedef struct _AAadCmdSetAsdScsThreshold{
    unsigned int mag_asd_scs_th;            /// default : 0x180
    unsigned int freq_asd_scs_th;           /// default : 0x7FFF
    unsigned int cnr_asd_th;                /// default : 0xC5
    unsigned int phase_noise_asd_th;        /// default : 0x900
    unsigned int dqpsk_noise_asd_th;        /// default : 0xF800
    unsigned int cnr_scs_th;                /// default : 0xC5
    unsigned int dqpsk_noise_scs_th;        /// default : 0xF800
}AadCmdSetAsdScsThreshold;

/**
 * Set AADI Reset Test command를 정의한 구조체.
 */
typedef struct _AadCmdSetAadiResetTest{
    unsigned int aadi_mode;                 /// 0 : Disable AADI_EN/BUF_CNT/SIMSTART, 1 : Enable AADI_EN/BUF_CNT/SIMSTART
    unsigned int aadi_test_mode;            /// 0 : Disable AADI_EN/BUF_CNT/SIMSTART, 1 : Enable AADI_EN/BUF_CNT/SIMSTART
}AadCmdSetAadiResetTest;

/**
 * Set FIR Filter Read/Write Test command를 정의한 구조체.
 */
typedef struct _AadCmdSetFirReadWrite{
    unsigned int read_write_mode;           /// 0 : FIR Read Mode, 1 : FIR Write Mode
    unsigned int n_aad_config;              /// 0x0 : Read Low Address, 0x20 : Read High Address,
    unsigned int fir1_ch0_filter;           /// 0 : 50K, 1 : 100K, 2 : 150K, 3 : 200K, 4 : 300K,  5 : 400K, 6 : 500K, 7 : srrc_40%, 8 : srrc_100%, 9 : garbage(0xffff)
    unsigned int fir1_ch1_filter;           /// 0 : 50K, 1 : 100K, 2 : 150K, 3 : 200K, 4 : 300K,  5 : 400K, 6 : 500K, 7 : srrc_40%, 8 : srrc_100%, 9 : garbage(0xffff)
    unsigned int fir2_ch0_filter;           /// 0 : 144K, 1 : garbage(0xffff)
    unsigned int fir2_ch1_filter;           /// 0 : 144K, 1 : garbage(0xffff)
}AadCmdSetFirReadWrite;

/**
 * Set FIR Filter Ram Write Test command를 정의한 구조체.
 */
typedef struct _AadCmdSetFirRamWrite{
    unsigned int fir1_ch0_filter;           /// 0 : 50K, 1 : 100K, 2 : 150K, 3 : 200K, 4 : 300K,  5 : 400K, 6 : 500K, 7 : srrc_40%, 8 : srrc_100%, 9 : garbage(0xffff)
    unsigned int fir1_ch1_filter;           /// 0 : 50K, 1 : 100K, 2 : 150K, 3 : 200K, 4 : 300K,  5 : 400K, 6 : 500K, 7 : srrc_40%, 8 : srrc_100%, 9 : garbage(0xffff)
    unsigned int fir2_ch0_filter;           /// 0 : 144K, 1 : garbage(0xffff)
    unsigned int fir2_ch1_filter;           /// 0 : 144K, 1 : garbage(0xffff)
}AadCmdSetFirRamWrite;

/**
 * Set HW Engine Set command를 정의한 구조체.
 */
typedef struct _AadCmdSetHWEngine{
    unsigned int hw_sap_en;                 /// 0 : Not Selected, 1 : Selected
    unsigned int hw_pilot_en;               /// 0 : Not Selected, 1 : Selected
    unsigned int hw_a2_id_en;               /// 0 : Not Selected, 1 : Selected
}AadCmdSetHWEngine;

/**
 * Set EQ Info Set command를 정의한 구조체.
 */
typedef struct _AadCmdSetEQInfo{
    unsigned int eq_on;     /// default EQ On, 0 : EQ Off, 1 : EQ On
}AadCmdSetEQInfo;

typedef struct _AadCmdDataDrop
{
    bool drop;
} AadCmdDataDrop;

#endif // #ifndef __MODULE_CMD_AAD_H__

