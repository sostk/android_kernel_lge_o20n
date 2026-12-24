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

#ifndef __MODULE_CMD_SE_H__
#define __MODULE_CMD_SE_H__

#include "imc/adec_imc_cmd.h"

#define SE_CMD_SET_MODE             ADEC_CMD(ADEC_CMD_MOD_ID(CMD_SE, 0x00), SeCmdSetMode)
#define SE_CMD_SET_PARAM            ADEC_CMD(ADEC_CMD_MOD_ID(CMD_SE, 0x01), SeCmdSetParam)
#define SE_CMD_SET_BYPASS           ADEC_CMD(ADEC_CMD_MOD_ID(CMD_SE, 0x02), SeCmdSetBypass)
#define SE_CMD_SET_OUTCH            ADEC_CMD(ADEC_CMD_MOD_ID(CMD_SE, 0x03), SeCmdSetOutCh)
#define SE_CMD_SET_INOUTFS          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_SE, 0x04), SeCmdSetInOutFs) //added by HAM
#define SE_CMD_GET_PARAM            ADEC_CMD(ADEC_CMD_MOD_ID(CMD_SE, 0x05), SeCmdGetParam)
#define SE_CMD_SET_DETECT_TONE      ADEC_CMD(ADEC_CMD_MOD_ID(CMD_SE, 0x06), SeCmdSetDetectTone)
#define SE_CMD_SET_INP_CH_CONFIG    ADEC_CMD(ADEC_CMD_MOD_ID(CMD_SE, 0x07), SeCmdSetInpChannelConfig)
#define SE_CMD_SET_ADDR_BASE_PARAM  ADEC_CMD(ADEC_CMD_MOD_ID(CMD_SE, 0x08), SeCmdSetBaseAddrParam)
#define SE_CMD_SET_FADE_IN          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_SE, 0x09),SeCmdFade)
#define SE_CMD_SET_FADE_OUT         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_SE, 0x0a),SeCmdFade)


#define SE_CMD_PRINT_PARAM          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_SE, 0x11),SeCmdSetParam)



#define AUD_SE_CMD_SET_PARAM        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_SE, 0x20),struct aud_se_param)
#define AUD_SE_CMD_GET_PARAM        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_SE, 0x21),struct aud_se_param)




// Size of Function Parameters

// dummy for not used function
#define LGSE_MAIN_SIZEOF_INIT 0
#define LGSE_MAIN_SIZEOF_VAR 0
#define LGSE_MAIN_SIZEOF_OUT 0

#define LGSEFN000_SIZEOF_INIT 295
#define LGSEFN000_SIZEOF_VAR 1
#define LGSEFN000_SIZEOF_OUT 0

#define LGSEFN000_1_SIZEOF_INIT 0
#define LGSEFN000_1_SIZEOF_VAR LGSEFN000_SIZEOF_VAR
#define LGSEFN000_1_SIZEOF_OUT 0

#define LGSEFN001_SIZEOF_INIT 0
#define LGSEFN001_SIZEOF_VAR 130
#define LGSEFN001_SIZEOF_OUT 0

#define LGSEFN001_1_SIZEOF_INIT 0
#define LGSEFN001_1_SIZEOF_VAR LGSEFN001_SIZEOF_VAR
#define LGSEFN001_1_SIZEOF_OUT 0

#define LGSEFN002_SIZEOF_INIT 0
#define LGSEFN002_SIZEOF_VAR 100
#define LGSEFN002_SIZEOF_OUT 0

#define LGSEFN002_1_SIZEOF_INIT 0
#define LGSEFN002_1_SIZEOF_VAR LGSEFN002_SIZEOF_VAR
#define LGSEFN002_1_SIZEOF_OUT 0

// dummy for not used function
#define LGSEFN003_SIZEOF_INIT 0
#define LGSEFN003_SIZEOF_VAR 0
#define LGSEFN003_SIZEOF_OUT 0

#define LGSEFN004_SIZEOF_INIT 0
#define LGSEFN004_SIZEOF_VAR 25
#define LGSEFN004_SIZEOF_OUT 0

#define LGSEFN004_1_SIZEOF_INIT 0
#define LGSEFN004_1_SIZEOF_VAR LGSEFN004_SIZEOF_VAR
#define LGSEFN004_1_SIZEOF_OUT 0

#define LGSEFN005_SIZEOF_INIT 0
#define LGSEFN005_SIZEOF_VAR 15
#define LGSEFN005_SIZEOF_OUT 0

// dummy for not used function
#define LGSEFN006_SIZEOF_INIT 0
#define LGSEFN006_SIZEOF_VAR 0
#define LGSEFN006_SIZEOF_OUT 0

// dummy for not used function
#define LGSEFN007_SIZEOF_INIT 0
#define LGSEFN007_SIZEOF_VAR 0
#define LGSEFN007_SIZEOF_OUT 0

#define LGSEFN008_SIZEOF_INIT 108
#define LGSEFN008_SIZEOF_VAR 11
#define LGSEFN008_SIZEOF_OUT 0

#define LGSEFN008_1_SIZEOF_INIT 0
#define LGSEFN008_1_SIZEOF_VAR LGSEFN008_SIZEOF_VAR
#define LGSEFN008_1_SIZEOF_OUT 0

#define LGSEFN009_SIZEOF_INIT 10
#define LGSEFN009_SIZEOF_VAR 2
#define LGSEFN009_SIZEOF_OUT 0

#define LGSEFN010_SIZEOF_INIT 10
#define LGSEFN010_SIZEOF_VAR 1
#define LGSEFN010_SIZEOF_OUT 2

// dummy for not used function
#define LGSEFN011_SIZEOF_INIT 0
#define LGSEFN011_SIZEOF_VAR 0
#define LGSEFN011_SIZEOF_OUT 0

// dummy for not used function
#define LGSEFN012_SIZEOF_INIT 0
#define LGSEFN012_SIZEOF_VAR 0
#define LGSEFN012_SIZEOF_OUT 0

// dummy for not used function
#define LGSEFN013_SIZEOF_INIT 0
#define LGSEFN013_SIZEOF_VAR 0
#define LGSEFN013_SIZEOF_OUT 0

#define LGSEFN014_SIZEOF_INIT 136
#define LGSEFN014_SIZEOF_VAR 1
#define LGSEFN014_SIZEOF_OUT 7

// dummy for not used function
#define LGSEFN015_SIZEOF_INIT 0
#define LGSEFN015_SIZEOF_VAR 0
#define LGSEFN015_SIZEOF_OUT 0

#define LGSEFN016_SIZEOF_INIT 0
#define LGSEFN016_SIZEOF_VAR 100
#define LGSEFN016_SIZEOF_OUT 0

// dummy for not used function
#define LGSEFN017_SIZEOF_INIT 0
#define LGSEFN017_SIZEOF_VAR 0
#define LGSEFN017_SIZEOF_OUT 0

#define LGSEFN017_2_SIZEOF_INIT 0
#define LGSEFN017_2_SIZEOF_VAR 200
#define LGSEFN017_2_SIZEOF_OUT 0

#define LGSEFN017_3_SIZEOF_INIT 0
#define LGSEFN017_3_SIZEOF_VAR LGSEFN017_2_SIZEOF_VAR
#define LGSEFN017_3_SIZEOF_OUT 0

// dummy for not used function
#define LGSEFN018_SIZEOF_INIT 0
#define LGSEFN018_SIZEOF_VAR 0
#define LGSEFN018_SIZEOF_OUT 0

// dummy for not used function
#define LGSEFN019_SIZEOF_INIT 0
#define LGSEFN019_SIZEOF_VAR 0
#define LGSEFN019_SIZEOF_OUT 0

#define LGSEFN019_1_SIZEOF_INIT 0
#define LGSEFN019_1_SIZEOF_VAR 200
#define LGSEFN019_1_SIZEOF_OUT 0

// dummy for not used function
#define LGSEFN020_SIZEOF_INIT 0
#define LGSEFN020_SIZEOF_VAR 0
#define LGSEFN020_SIZEOF_OUT 0

#define LGSEFN021_SIZEOF_INIT 0
#define LGSEFN021_SIZEOF_VAR 0
#define LGSEFN021_SIZEOF_OUT 0

// dummy for not used function
#define LGSEFN022_SIZEOF_INIT 0
#define LGSEFN022_SIZEOF_VAR 0
#define LGSEFN022_SIZEOF_OUT 0

#define LGSEFN022_1_SIZEOF_INIT 0
#define LGSEFN022_1_SIZEOF_VAR 500
#define LGSEFN022_1_SIZEOF_OUT 0

#define LGSEFN022_2_SIZEOF_INIT 0
#define LGSEFN022_2_SIZEOF_VAR LGSEFN022_1_SIZEOF_VAR
#define LGSEFN022_2_SIZEOF_OUT 0

#define LGSEFN023_SIZEOF_INIT 0
#define LGSEFN023_SIZEOF_VAR 0
#define LGSEFN023_SIZEOF_OUT 0

#define LGSEFN024_SIZEOF_INIT 0
#define LGSEFN024_SIZEOF_VAR 0
#define LGSEFN024_SIZEOF_OUT 0

// dummy for not used function
#define LGSEFN025_SIZEOF_INIT 0
#define LGSEFN025_SIZEOF_VAR 0
#define LGSEFN025_SIZEOF_OUT 0

#define LGSEFN026_SIZEOF_INIT 0
#define LGSEFN026_SIZEOF_VAR 200
#define LGSEFN026_SIZEOF_OUT 0

// dummy for not used function
#define LGSEFN027_SIZEOF_INIT 0
#define LGSEFN027_SIZEOF_VAR 0
#define LGSEFN027_SIZEOF_OUT 0

// dummy for not used function
#define LGSEFN028_SIZEOF_INIT 0
#define LGSEFN028_SIZEOF_VAR 0
#define LGSEFN028_SIZEOF_OUT 0

// dummy for not used function
#define LGSEFN029_SIZEOF_INIT 0
#define LGSEFN029_SIZEOF_VAR 0
#define LGSEFN029_SIZEOF_OUT 0

#define LGSEFN030_SIZEOF_INIT 0
#define LGSEFN030_SIZEOF_VAR 0
#define LGSEFN030_SIZEOF_OUT 0

#define LGSEFN030_1_SIZEOF_INIT 0
#define LGSEFN030_1_SIZEOF_VAR 0
#define LGSEFN030_1_SIZEOF_OUT 0

#define LGSEFN031_SIZEOF_INIT 0
#define LGSEFN031_SIZEOF_VAR 100
#define LGSEFN031_SIZEOF_OUT 0

#define LGSEFN032_SIZEOF_INIT 0
#define LGSEFN032_SIZEOF_VAR 100
#define LGSEFN032_SIZEOF_OUT 0

#define NUM_OF_MODE_PARAM 3
#define MAX_LGSEFN_SIZEOF 500
#define NUM_OF_BITMASK_BATCH_SET_INIT_PARAM 2
#define NUM_OF_BITMASK_BATCH_SET_VAR_PARAM 2

//
// memory map of api parameters
//
// area of input parameters (LGSEFN_INIT, LGSEFN_VAR)
#define ADDR_OF_START 0x0
#define ADDR_OF_LGSE_MAIN (ADDR_OF_START)
#define ADDR_OF_LGSEFN000 (NUM_OF_MODE_PARAM)
#define ADDR_OF_LGSEFN000_1 (ADDR_OF_LGSEFN000 + LGSEFN000_SIZEOF_INIT + LGSEFN000_SIZEOF_VAR)
#define ADDR_OF_LGSEFN001 (ADDR_OF_LGSEFN000_1 + LGSEFN000_1_SIZEOF_INIT + LGSEFN000_1_SIZEOF_VAR)
#define ADDR_OF_LGSEFN001_1 (ADDR_OF_LGSEFN001 + LGSEFN001_SIZEOF_INIT + LGSEFN001_SIZEOF_VAR)
#define ADDR_OF_LGSEFN002 (ADDR_OF_LGSEFN001_1 + LGSEFN001_1_SIZEOF_INIT + LGSEFN001_1_SIZEOF_VAR)
#define ADDR_OF_LGSEFN002_1 (ADDR_OF_LGSEFN002 + LGSEFN002_SIZEOF_INIT + LGSEFN002_SIZEOF_VAR)
#define ADDR_OF_LGSEFN003 (ADDR_OF_LGSEFN002_1 + LGSEFN002_1_SIZEOF_INIT + LGSEFN002_1_SIZEOF_VAR)
#define ADDR_OF_LGSEFN004 (ADDR_OF_LGSEFN003 + LGSEFN003_SIZEOF_INIT + LGSEFN003_SIZEOF_VAR)
#define ADDR_OF_LGSEFN004_1 (ADDR_OF_LGSEFN004 + LGSEFN004_SIZEOF_INIT + LGSEFN004_SIZEOF_VAR)
#define ADDR_OF_LGSEFN005 (ADDR_OF_LGSEFN004_1 + LGSEFN004_1_SIZEOF_INIT + LGSEFN004_1_SIZEOF_VAR)
#define ADDR_OF_LGSEFN006 (ADDR_OF_LGSEFN005 + LGSEFN005_SIZEOF_INIT + LGSEFN005_SIZEOF_VAR)
#define ADDR_OF_LGSEFN007 (ADDR_OF_LGSEFN006 + LGSEFN006_SIZEOF_INIT + LGSEFN006_SIZEOF_VAR)
#define ADDR_OF_LGSEFN008 (ADDR_OF_LGSEFN007 + LGSEFN007_SIZEOF_INIT + LGSEFN007_SIZEOF_VAR)
#define ADDR_OF_LGSEFN008_1 (ADDR_OF_LGSEFN008 + LGSEFN008_SIZEOF_INIT + LGSEFN008_SIZEOF_VAR)
#define ADDR_OF_LGSEFN009 (ADDR_OF_LGSEFN008_1 + LGSEFN008_1_SIZEOF_INIT + LGSEFN008_1_SIZEOF_VAR)
#define ADDR_OF_LGSEFN010 (ADDR_OF_LGSEFN009 + LGSEFN009_SIZEOF_INIT + LGSEFN009_SIZEOF_VAR)
#define ADDR_OF_LGSEFN011 (ADDR_OF_LGSEFN010 + LGSEFN010_SIZEOF_INIT + LGSEFN010_SIZEOF_VAR)
#define ADDR_OF_LGSEFN012 (ADDR_OF_LGSEFN011 + LGSEFN011_SIZEOF_INIT + LGSEFN011_SIZEOF_VAR)
#define ADDR_OF_LGSEFN013 (ADDR_OF_LGSEFN012 + LGSEFN012_SIZEOF_INIT + LGSEFN012_SIZEOF_VAR)
#define ADDR_OF_LGSEFN014 (ADDR_OF_LGSEFN013 + LGSEFN013_SIZEOF_INIT + LGSEFN013_SIZEOF_VAR)
#define ADDR_OF_LGSEFN015 (ADDR_OF_LGSEFN014 + LGSEFN014_SIZEOF_INIT + LGSEFN014_SIZEOF_VAR)
#define ADDR_OF_LGSEFN016 (ADDR_OF_LGSEFN015 + LGSEFN015_SIZEOF_INIT + LGSEFN015_SIZEOF_VAR)
#define ADDR_OF_LGSEFN017 (ADDR_OF_LGSEFN016 + LGSEFN016_SIZEOF_INIT + LGSEFN016_SIZEOF_VAR)
#define ADDR_OF_LGSEFN017_2 (ADDR_OF_LGSEFN017 + LGSEFN017_SIZEOF_INIT + LGSEFN017_SIZEOF_VAR)
#define ADDR_OF_LGSEFN017_3 (ADDR_OF_LGSEFN017_2 + LGSEFN017_2_SIZEOF_INIT + LGSEFN017_2_SIZEOF_VAR)
#define ADDR_OF_LGSEFN018 (ADDR_OF_LGSEFN017_3 + LGSEFN017_3_SIZEOF_INIT + LGSEFN017_3_SIZEOF_VAR)
#define ADDR_OF_LGSEFN019 (ADDR_OF_LGSEFN018 + LGSEFN018_SIZEOF_INIT + LGSEFN018_SIZEOF_VAR)
#define ADDR_OF_LGSEFN019_1 (ADDR_OF_LGSEFN019 + LGSEFN019_SIZEOF_INIT + LGSEFN019_SIZEOF_VAR)
#define ADDR_OF_LGSEFN020 (ADDR_OF_LGSEFN019_1 + LGSEFN019_1_SIZEOF_INIT + LGSEFN019_1_SIZEOF_VAR)
#define ADDR_OF_LGSEFN021 (ADDR_OF_LGSEFN020 + LGSEFN020_SIZEOF_INIT + LGSEFN020_SIZEOF_VAR)
#define ADDR_OF_LGSEFN022 (ADDR_OF_LGSEFN021 + LGSEFN021_SIZEOF_INIT + LGSEFN021_SIZEOF_VAR)
#define ADDR_OF_LGSEFN022_1 (ADDR_OF_LGSEFN022 + LGSEFN022_SIZEOF_INIT + LGSEFN022_SIZEOF_VAR)
#define ADDR_OF_LGSEFN022_2 (ADDR_OF_LGSEFN022_1 + LGSEFN022_1_SIZEOF_INIT + LGSEFN022_1_SIZEOF_VAR)
#define ADDR_OF_LGSEFN023 (ADDR_OF_LGSEFN022_2 + LGSEFN022_2_SIZEOF_INIT + LGSEFN022_2_SIZEOF_VAR)
#define ADDR_OF_LGSEFN024 (ADDR_OF_LGSEFN023 + LGSEFN023_SIZEOF_INIT + LGSEFN023_SIZEOF_VAR)
#define ADDR_OF_LGSEFN025 (ADDR_OF_LGSEFN024 + LGSEFN024_SIZEOF_INIT + LGSEFN024_SIZEOF_VAR)
#define ADDR_OF_LGSEFN026 (ADDR_OF_LGSEFN025 + LGSEFN025_SIZEOF_INIT + LGSEFN025_SIZEOF_VAR)
#define ADDR_OF_LGSEFN027 (ADDR_OF_LGSEFN026 + LGSEFN026_SIZEOF_INIT + LGSEFN026_SIZEOF_VAR)
#define ADDR_OF_LGSEFN028 (ADDR_OF_LGSEFN027 + LGSEFN027_SIZEOF_INIT + LGSEFN027_SIZEOF_VAR)
#define ADDR_OF_LGSEFN029 (ADDR_OF_LGSEFN028 + LGSEFN028_SIZEOF_INIT + LGSEFN028_SIZEOF_VAR)
#define ADDR_OF_LGSEFN030 (ADDR_OF_LGSEFN029 + LGSEFN029_SIZEOF_INIT + LGSEFN029_SIZEOF_VAR)
#define ADDR_OF_LGSEFN030_1 (ADDR_OF_LGSEFN030 + LGSEFN030_SIZEOF_INIT + LGSEFN030_SIZEOF_VAR)
#define ADDR_OF_LGSEFN031 (ADDR_OF_LGSEFN030_1 + LGSEFN030_1_SIZEOF_INIT + LGSEFN030_1_SIZEOF_VAR)
#define ADDR_OF_LGSEFN032 (ADDR_OF_LGSEFN031 + LGSEFN031_SIZEOF_INIT + LGSEFN031_SIZEOF_VAR)

// area of output parameters (LGSEFN_OUT)
#define ADDR_OF_LGSEFN010_OUT (ADDR_OF_LGSEFN032 + LGSEFN032_SIZEOF_INIT + LGSEFN032_SIZEOF_VAR)
#define ADDR_OF_LGSEFN014_OUT (ADDR_OF_LGSEFN010_OUT + LGSEFN010_SIZEOF_OUT)

// area of debug
#define ADDR_OF_LGSEF_GET_PARAM (ADDR_OF_LGSEFN014_OUT + LGSEFN014_SIZEOF_OUT)
#define ADDR_OF_LGSE_PARAM_END (ADDR_OF_LGSEF_GET_PARAM + MAX_LGSEFN_SIZEOF)

// area of batch setting
#define ADDR_OF_NEED_SET_PARAM_AFTER_RESET (ADDR_OF_LGSE_PARAM_END)
#define ADDR_OF_END                                                             \
    (ADDR_OF_NEED_SET_PARAM_AFTER_RESET + NUM_OF_BITMASK_BATCH_SET_INIT_PARAM + \
     NUM_OF_BITMASK_BATCH_SET_VAR_PARAM)

typedef enum {
    LGSEFN000 = 0,
    LGSEFN000_1,
    LGSEFN001,
    LGSEFN002,
    LGSEFN002_1,
    LGSEFN003,  // not used
    LGSEFN004,
    LGSEFN004_1,
    LGSEFN005,
    LGSEFN006,       // not used
    LGSEFN007 = 10,  // not used
    LGSEFN008,
    LGSEFN008_1,
    LGSEFN009,
    LGSEFN010,
    LGSEFN011,  // not used
    LGSEFN012,  // not used
    LGSEFN013,  // not used
    LGSEFN014,
    LGSEFN015,  // not used
    LGSEFN016 = 20,
    LGSEFN017,    // not used
    LGSEFN017_1,  // not used
    LGSEFN017_2,
    LGSEFN017_3,
    LGSEFN018,  // not used
    LGSEFN019,  // not used
    LGSEFN019_1,
    LGSEFN020,       // not used
    LGSEFN021,       // not used
    LGSEFN022 = 30,  // not used
    LGSEFN022_1,
    LGSEFN022_2,
    LGSEFN023,
    LGSEFN024,
    LGSEFN025,  // not used
    LGSEFN026,
    LGSEFN027,       // not used
    LGSEFN028,       // not used
    LGSEFN029,       // not used
    LGSEFN030 = 40,  // not used
    LGSEFN030_1,     // not used
    LGSEFN031,
    LGSEFN032,
    LGSEFN001_1,
    LGSEFN_MAX,
    LGSEFN_MAIN = 99,  // not used
    LGSEFN_UPDATE_ALL = 100,
} LGSEFN_MODE_T;

typedef LGSEFN_MODE_T LGSEFNNUM_T;

/**
* Set mode type을 정의한 enum.
*/
typedef enum _PARAMUPDATEMODE_TYPE{
    INITPARAM_ONLY = 0,
    VARPARAM_ONLY = 1,
    ALLPARAM = 2,
    OUTPARAM_ONLY = 3,
}PARAMUPDATEMODE_TYPE;

struct aud_se_param
{
    LGSEFN_MODE_T fnnum;
    enum
    {
        param_type_init,
        param_type_var,
        param_type_out = 3,
    } type;

    unsigned int param_size;
    unsigned char param[0];
};

/**
* Set mode command를 정의한 구조체.
*/
typedef struct _SeCmdSetMode{
    unsigned int Mode;
    unsigned int DeqMode;
    unsigned int PeqMode;
}SeCmdSetMode;

/**
* Set parameter command를 정의한 구조체.
*/
typedef struct _SeCmdFnParam{
    LGSEFNNUM_T fnnum;
    PARAMUPDATEMODE_TYPE update_type;
}SeCmdFnParam;

typedef struct _SeCmdSetParam{
    unsigned int FnMode;                    ///< fn number
    unsigned int DataOption;                ///< PARAMUPDATEMODE 0 : init_only, 1 : variables, 2 : all
}SeCmdSetParam;

typedef struct _SeCmdFade {
    unsigned int delay;                    ///< sample
    unsigned int duration;                ///< sample
} SeCmdFade;


/**
* Get parameter command를 정의한 구조체.
*/
typedef SeCmdSetParam SeCmdGetParam;
/**
* Set bypass mode command를 정의한 구조체.
*/
typedef struct _SeCmdSetBypass{
    unsigned int bypass;                    ///< 1 is Bypass
}SeCmdSetBypass;

/**
* Set output channel command를 정의한 구조체.
*/
typedef struct _SeCmdSetOutCh{
    unsigned int ch;                        ///< 2 or 4 channel
}SeCmdSetOutCh;

/**
* Set output Fs command를 정의한 구조체.
*/
typedef struct _SeCmdSetInOutFs{
    unsigned int in_fs;                     ///< 48000 Hz
    unsigned int out_fs;                    ///< 48000 or 96000Hz
}SeCmdSetInOutFs;

/**
* Set detect tone command를 정의한 구조체.
*/
typedef struct _SeCmdSetDetectTone
{
    unsigned int onoff;                     ///< 1 is on, 0 is off
}SeCmdSetDetectTone;

/**
 * Set Input Audio Coding Mode
 */
typedef struct _SeCmdSetInpChannelConfig
{
    int num_input_channels;
    int input_acmod;
}SeCmdSetInpChannelConfig;

/**
 * Set Pointer of base parameters
 */
typedef struct _SeCmdSetBaseAddrParam
{
    unsigned int base_addr_param;
}SeCmdSetBaseAddrParam;

#endif // __MODULE_CMD_SE_H__
