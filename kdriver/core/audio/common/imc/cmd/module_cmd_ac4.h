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


#ifndef __MODULE_CMD_AC4_H__
#define __MODULE_CMD_AC4_H__

#include "imc/adec_imc_cmd.h"

#define AC4_CMD_SET_PARAM                                  ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x00), Ac4CmdSetParam)
#define AC4_CMD_SET_FIRST_LANGUAGE                         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x01), Ac4CmdSetFirstLanguage)
#define AC4_CMD_SET_SECOND_LANGUAGE                        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x02), Ac4CmdSetSecondLanguage)
#define AC4_CMD_SET_AD_TYPE                                ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x03), Ac4CmdSetADType)
#define AC4_CMD_SET_AD_ENABLE                              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x04), Ac4CmdSetADEnable)
#define AC4_CMD_SET_PRIOR_AD_TYPE                          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x05), Ac4CmdSetPrioritizeADType)
#define AC4_CMD_SET_DE_GAIN                                ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x06), Ac4CmdSetDEGain)
#define AC4_CMD_SET_OUTPUT_FOR_LEGACY_AVR                  ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x07), AC4CmdSetOutputForLegacyAVR)
#define AC4_CMD_SET_DUAL_INPUT_MODE                        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x08), AC4CmdSetDualInputMode)
#define AC4_CMD_SET_USER_BALANCE_FOR_MAIN_ASSO_MIXING      ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x09), AC4CmdSetUserBalMixing)

#define AC4_CMD_SET_ASSOC_PRES_INDEX                       ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x80), AC4CmdSetAssocPresIndex)
#define AC4_CMD_SET_DIALOG_ENHANCE_GAIN                    ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x81), AC4CmdSetDialogEnhanceGain)
#define AC4_CMD_SET_MAIN_PRES_INDEX                        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x82), AC4CmdSetMainPresIndex)
#define AC4_CMD_SET_DECODING_MODE                          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x83), AC4CmdSetDecodingMode)
#define AC4_CMD_SET_PROGRAM_ID_SHORT                       ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x84), AC4CmdSetProgramId_short)
#define AC4_CMD_SET_PROGRAM_ID_STRING                      ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x84), AC4CmdSetProgramId_string)
#define AC4_CMD_SET_PROGRAM_ID_TYPE                        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x85), AC4CmdSetProgramIdType)
#define AC4_CMD_SET_PREFER_ASSOC_SERVICE                   ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x86), AC4CmdSetPreferAssocService)
#define AC4_CMD_SET_1ST_PREFER_LANG                        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x87), AC4CmdSet1stPreferLang)
#define AC4_CMD_SET_2ND_PREFER_LANG                        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x88), AC4CmdSet2ndPreferLang)
#define AC4_CMD_SET_PREFER_SELECTION_METHOD                ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x89), AC4CmdSetPreferSelectionMethod)
#define AC4_CMD_SET_DECODER_MAIN                           ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x8a), AC4CmdSetDecoderMain)
#define AC4_CMD_SET_ASSOCIATED_AUDIO_MIXING                ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x8b), AC4CmdSetAssociatedAudioMixing)
#define AC4_CMD_SET_PRESENTATION_GROUP_IDX                 ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x8c), AC4CmdSetPresGroupIndex)
#define AC4_CMD_SET_ATMOS_DETECTION                        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_AC4, 0x8d), AC4CmdSetAtmosDetection)

/**
 * Set AC4 parameter command를 정의한 구조체.
 */
typedef struct _Ac4CmdSetParam
{
    enum AC4DEC_INPUT_MODE
    {
        AC4DEC_SINGLE_INPUT_MODE = 0,
        AC4DEC_DUAL_INPUT_MODE,
    } b_dual_input;
    unsigned int b_main_instance;   // 1:main instance(default), 0:associate
    enum AC4DEC_LEGACY_DDPOUT_MODE
    {
        AC4DEC_LEGACY_DDPOUT_OFF = 0,
        AC4DEC_LEGACY_DDPOUT_ON,
    } b_legacy_ddplus_out;          ///< 0: 5.1.2 o/p for non-legacy AVR, 1: 5.1 o/p for legacy AVR
} Ac4CmdSetParam;

/**
 * Set Presentation First Language command를 정의한 구조체.
 */
typedef struct _Ac4CmdSetFirstLanguage
{
    unsigned int firstlanguage;     // Default : none
    unsigned int iso_type;          // ISO Type : 0: ISO6391(2byte), 1: ISO6392(3byte)
} Ac4CmdSetFirstLanguage;

/**
 * Set Presentation Second Language command를 정의한 구조체.
 */
typedef struct _Ac4CmdSetSecondLanguage
{
    unsigned int secondlanguage;    // Default : none
    unsigned int iso_type;          // ISO Type : 0: ISO6391(2byte), 1: ISO6392(3byte)
} Ac4CmdSetSecondLanguage;

/**
 * Set Audio Description Type command를 정의한 구조체.
 */
typedef struct _Ac4CmdSetADType
{
    unsigned int ad_type;           // 0:None, 1:VI(default), 2:HI, 3:C, 4:E, 5:VO
} Ac4CmdSetADType;

/**
 * Set Audio Description Enable command를 정의한 구조체.
 */
typedef struct _Ac4CmdSetADEnable
{
    unsigned int ad_enable;         // 0:OFF(default), 1:ON
} Ac4CmdSetADEnable;

/**
 * Set Audio Presentation Prioritize AD Type command를 정의한 구조체.
 */
typedef struct _Ac4CmdSetPrioritizeADType
{
    unsigned int prior_adtype;      // 0:OFF(default), 1:ON
} Ac4CmdSetPrioritizeADType;

/**
 * Set Dialogue Enhancement Gain command를 정의한 구조체.
 */
typedef struct _Ac4CmdSetDEGain
{
    unsigned int de_gain;           // 0(default) ~ 12dB
} Ac4CmdSetDEGain;

//Presentation index to be decoded by the associated instance
typedef struct _AC4CmdSetAssocPresIndex
{
    int index;                                          ///0...63: Presentation index
                                                        ///-1:      None. Decoder will decode the default presentation (default)
} AC4CmdSetAssocPresIndex;

//Dialogue Enhancement gain that will be applied in the decoder
typedef struct _AC4CmdSetDialogEnhanceGain
{
    int gain;                                           ///Range: 0 to 12 dB (in 1 dB steps, default is 0 dB)
} AC4CmdSetDialogEnhanceGain;

//Presentation index to be decoded. Overrides the presentation selection by preferred language and associated type.
typedef struct _AC4CmdSetMainPresIndex
{
    int index;                                          ///0...63: Presentation index
                                                        ///-1:      Switch back to automatic selection by language and associated type (default)
} AC4CmdSetMainPresIndex;

//Presentation group index to be decoded. Overrides the presentation selection by preferred language and associated type.
typedef struct _AC4CmdSetPresGroupIndex
{
    int index;                                          ///0...511: Presentation group index
                                                        ///-1:      Switch back to automatic selection by language and associated type (default)
} AC4CmdSetPresGroupIndex;

//AC4 decoding mode
typedef struct _AC4CmdSetDecodingMode
{
    int mode;                                           ///0: Single input stream, single decode
                                                        ///1: Single input stream, dual decode, single decoder instance
                                                        ///(decoder internal mixing)
                                                        ///NOTE: This is an experimental mode, and not tested!
                                                        ///2: Single input stream, dual decode, dual decoder instance
                                                        ///(decoder external mixing, default for single input)
                                                        ///3: Dual input stream, dual decode (default for dual input)
} AC4CmdSetDecodingMode;

//AC4 dual input mode
typedef struct _AC4CmdSetDualInputMode
{
    enum AC4DEC_INPUT_TYPE
    {
        AC4DEC_SINGLE_INPUT = 0,
        AC4DEC_DUAL_INPUT,
    } dual_input;
} AC4CmdSetDualInputMode;

//The program identifier is either an unsigned 16 bit value (ac4_prog_id_type==1) or 128 bit given as an 32 character hexadecimal string without the leading 0x (ac4_prog_id_type==2) Example for the UUID format: -ac4_prog_id 0BADCAFE0123456789ABCDEF01234567
typedef struct _AC4CmdSetProgramId_short
{
    unsigned int id;                                             ///program id
} AC4CmdSetProgramId_short;

//The program identifier is either an unsigned 16 bit value (ac4_prog_id_type==1) or 128 bit given as an 32 character hexadecimal string without the leading 0x (ac4_prog_id_type==2) Example for the UUID format: -ac4_prog_id 0BADCAFE0123456789ABCDEF01234567
typedef struct _AC4CmdSetProgramId_string
{
    char id[33];                                         ///program id
} AC4CmdSetProgramId_string;

//Determines the program identifer type to look for
typedef struct _AC4CmdSetProgramIdType
{
    int id_type;                                        ///0: None (default)
                                                        ///1: Short Program identifer (16 bit value)
                                                        ///2: UUID: (128 bit, given as 16 8 bit values)
} AC4CmdSetProgramIdType;

//Preferred associated type of service
typedef struct _AC4CmdSetPreferAssocService
{
    int type;                                           ///1: Visually Impaired (VI) (Default)
                                                        ///2: Hearing Impaired (HI)
                                                        ///3: Commentary
} AC4CmdSetPreferAssocService;

//1st Preferred Language code
typedef struct _AC4CmdSet1stPreferLang
{
    char code[4];                                        ///3 Letter ISO 639
} AC4CmdSet1stPreferLang;

//2nd Preferred Language code
typedef struct _AC4CmdSet2ndPreferLang
{
    char code[4];                                        ///3 Letter ISO 639
} AC4CmdSet2ndPreferLang;

//Prefer Presentation Selection by associated type over language.
typedef struct _AC4CmdSetPreferSelectionMethod
{
    int method;                                         ///0: Prefer selection by language
                                                        ///1: Prefer selection by associated type (default)
} AC4CmdSetPreferSelectionMethod;

//Set decoder instance type
typedef struct _AC4CmdSetDecoderMain
{
    int is_main;                                        ///1: Main decoder
                                                        ///0: AD decoder
} AC4CmdSetDecoderMain;

//Associated audio mixing
typedef struct _AC4CmdSetAssociatedAudioMixing
{
    int is_on;                                          ///0 = off
                                                        ///1 = on (default)
} AC4CmdSetAssociatedAudioMixing;

//Set whether AC4 output is for legacy AVR or not
typedef struct _AC4CmdSetOutputForLegacyAVR
{
    int is_op_for_legacy_avr;                           ///0: 5.1.2 o/p for non-legacy AVR
                                                        ///1: 5.1 o/p for legacy AVR
} AC4CmdSetOutputForLegacyAVR;

//Set user balance ratio for mixing main & associated audio
typedef struct _AC4CmdSetUserBalanceForMainAssociatedMixing
{
    int mix_ratio;                                      ///   -32: Only Main
                                                        ///-31~31: Proportion of Main + Associated audio
                                                        ///     0: Main + Associated audio (default)
                                                        ///   +32: Only Associated audio
} AC4CmdSetUserBalMixing;

//Set Atmos Detection Log (For IC Certification)
typedef struct _AC4CmdSetAtmosDetection
{
    int is_on;                                          ///0 = off (default)
                                                        ///1 = on
} AC4CmdSetAtmosDetection;
#endif // #ifndef __MODULE_CMD_AC4_H__

