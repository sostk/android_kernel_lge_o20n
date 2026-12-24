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

#ifndef __MODULE_CMD_DTSVIRTUALX_H__
#define __MODULE_CMD_DTSVIRTUALX_H__

#include "imc/adec_imc_cmd.h"

/**
 * IMC CMD for DTS VirtualX
*/
#define DTSVIRTUALX_CMD_SET_PARAM              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DTSVIRTUALX, 0x1), DtsvirtualxCmdParam)
#define DTSVIRTUALX_CMD_SET_ALL_PARAM          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DTSVIRTUALX, 0x2), DtsvirtualxCmdAllParam)
#define DTSVIRTUALX_CMD_GET_PARAM              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DTSVIRTUALX, 0x3), DtsvirtualxCmdParam)
#define DTSVIRTUALX_CMD_SET_ACMOD              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DTSVIRTUALX, 0x4), DtsvirtualxCmdAcmod)

#define DTSVIRTUALX_CMD_SET_CERTI_PARAM        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DTSVIRTUALX, 0x81), DtsvirtualxCmdParam)
#define DTSVIRTUALX_CMD_SET_ALL_CERTI_PARAM    ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DTSVIRTUALX, 0x82), DtsvirtualxCmdAllParam)

/**
 * ID of DTS VirtualX functions
*/

enum dtsvirutualxFuncId
{
	  DTS_PARAM_VX_FIRST_PARAM = 0,
    DTS_PARAM_VX_ENABLE_I32 = DTS_PARAM_VX_FIRST_PARAM,  /**< Enable or disable Virtual:X Lib1 processing.\n
                                                                   Type   : int. \n
                                                                   Range  : 0 - Disable,
                                                                            1 - Enable. \n
                                                                   Default: 1.*/
    DTS_PARAM_VX_INPUT_MODE_I32,                              /**< Select Virtual:X input channel layout \n
                                                                   Type   : int. \n
                                                                   Range  : 0 - "2.0", 1 - "5.1", \n
                                                                            2 -  "7.1",  3 - "5.1.2" \n
                                                                            4 - "5.1.4"
                                                                   Default: 4 */
    DTS_PARAM_VX_OUTPUT_MODE_I32,                             /**< Select Virtual:X output channel layout\n
                                                                   Type: int. \n
                                                                   Range: 0 - "2.0". \n
                                                                   Default:0 */
    DTS_PARAM_VX_HEADROOM_GAIN_I32,                           /**< Headroom gain. Only to be used when there's additional headroom required.Since  headroom \n
                                                                   gain -24dB is applied Internally, this control is not necessary in most cases.\n
                                                                   Type   : int \n
                                                                   Range  : 134217728 ~ 1073741824(normalized: 0.125 ~ 1.0). \n
                                                                   Default: 1073741824(1.0). */
    DTS_PARAM_VX_PROC_OUTPUT_GAIN_I32,                        /**< Processing output gain. It is only applied to the processing path.  It is designed only to be used \n
                                                                   when fine tuning the level difference between processing and bypass. In most cases, \n
                                                                   it is expected to be untouched.\n
                                                                   Type   : int \n
                                                                   Range  : 134217728 ~ 1073741824(normalized: 0.5 ~ 4). \n
                                                                   Default: 268435456(1.0). */
    DTS_PARAM_VX_REFERENCE_LEVEL_I32,                         /**< Get virtual:x reference level: this will retun the sum of internal headroom(input) gain and exposed \n
                                                                   tuning of headroom gain. Since the reference level is for both processing and bypass,\n
                                                                   it is expected to make up the same amount of gain (return value)- bring reference level\n
                                                                   back to 0dBFs at the end of the processing chain (Limiter) for both processing and bypass.\n
                                                                   Type: int \n
                                                                   Range 838861 ~ 67108864(normalized: 7.8e-4 (-62 dB) ~ 0.0625 (-24 dB)) */
    DTS_PARAM_TSX_ENABLE_I32,                                 /**< Enable or disable TruSurround:X processing. \n
                                                                   Type   : int. \n
                                                                   Range  : 0 - Disable,
                                                                            1 - Enable.
                                                                   Default: 1. */
    DTS_PARAM_TSX_PASSIVEMATRIXUPMIX_ENABLE_I32,              /**< Enable or disable TruSurround:X Passive Matrix upmix for stereo input signals. When enabled it \n
                                                                   will create 5.0 signal internally from 2ch input and pass 5.0 ch to the virtualizer block.\n
                                                                   When combined with Height upmix, it will create 5.0.2 internally. Select. \n
                                                                   Type   : int. \n
                                                                   Range  : 0 - Disable,
                                                                            1 - Enable. \n
                                                                   Default: 1. */
    DTS_PARAM_TSX_HEIGHT_UPMIX_ENABLE_I32,                    /**< Enable or disable TruSurround:X Height upmix for non-immersive channel layout (= inputs without discrete \n
                                                                   height channels). When enabled, 5.1/7.1 become 5.1.4 / 7.1.4 internally, and 2ch input\n
                                                                   becomes 2.0.2 ( 5.0.2 when passive matrix upmix is enabled) \n
                                                                   Type   : int.\n
                                                                   Range  : 0 - Disable,
                                                                            1 - Enable.\n
                                                                   Default: 0. */
    DTS_PARAM_TSX_LPR_GAIN_I32,                               /**< Controls phantom center mix level to the center channel. In 2ch input case, it essentially controls the \n
                                                                   center signal level since there is no discrete center channel in the input. \n
                                                                   Type   : int. \n
                                                                   Range  : 0 ~ 1073741824(normalized: 0.0 ~ 2.0). \n
                                                                   Default: 536870912(1.0). */
    DTS_PARAM_TSX_CENTER_GAIN_I32,                            /**< Controls center channel input gain delta in 5.1, 7.1, 5.1.2 and 5.1.4 input mode. This control provides \n
                                                                   additional center presence when TruSurround:X is enabled. \n
                                                                   Type   : int. \n
                                                                   Range  : 536870912 ~ 1073741824(normalized: 1.0 ~ 2.0). \n
                                                                   Default: 536870912(1.0). */
    DTS_PARAM_TSX_HORIZ_VIR_EFF_CTRL_I32,                     /**< Controls virtualization effect strengths for horizontal plane sources. Default provides full immersion,\n
                                                                   whereas Mild provides less immersion but more natural sound.\n
                                                                   Type   : int.
                                                                   Range  : 0 - Default,\n
                                                                            1 - Mild.
                                                                   Default: 0. */
    DTS_PARAM_TSX_HEIGHTMIX_COEFF_I32,                        /**< Controls the level of height signal in downmix to horizontal plane channels. \n
                                                                   Type: int. \n
                                                                   Range: 268435456 ~ 1073741824(normalized: 0.5 ~ 2.0). \n
                                                                   Default: 536870912(1.0). */
    DTS_PARAM_TSX_PROCESS_DISCARD_I32,                        /**< Controls whether VirtualX Lib1 processing to be discard or not \n
                                                                   Type   : int. \n
                                                                   Range  : 0 - Disable discard,
                                                                            1 - Enable discard.\n
                                                                   Default: 0.*/
    DTS_PARAM_VX_DC_ENABLE_I32,                               /**< Enable or disable Dialog Clarity processing \n
                                                                   Type   : int. \n
                                                                   Range  : 0 - Disable,
                                                                            1 - Enable.\n
                                                                   Default: 0.*/
    DTS_PARAM_VX_DC_CONTROL_I32,                              /**< Controls the level of dialog clarity effect. \n
                                                                   Type   : int. \n
                                                                   Range  : 0 ~ 1073741824(normalized: 0.0 ~ 1.0).\n
                                                                   Default: 429496730(0.4). */
    DTS_PARAM_VX_DEF_ENABLE_I32,                              /**< Enable or disable Definition processing \n
                                                                   Type   : int. \n
                                                                   Range  : 0 - Disable,
                                                                            1 - Enable. \n
                                                                   Default: 0.*/
    DTS_PARAM_VX_DEF_CONTROL_I32,                             /**< Controls the level of definition effect. \n
                                                                   Type   : int. \n
                                                                   Range  : 0 ~ 1073741824(normalized: 0.0 ~ 1.0). \n
                                                                   Default:429496730(0.4). */    // last index
    // DTS_PARAM_TSX_CONTROLS_STU,                               /**< Control structure, see #dtsVirtualXLib1ApiCtrl_t */
    DTS_PARAM_VX_LAST_PARAM = DTS_PARAM_VX_DEF_CONTROL_I32,

    //
    // customized parameters
    //
    DTS_PARAM_VX_CUSTORM_FIRST_PARAM,
    DTS_PARAM_TSX_HORIZ_VIR_EFF_CTRL_2CH_I32 = DTS_PARAM_VX_CUSTORM_FIRST_PARAM,  /**< DTS_PARAM_TSX_HORIZ_VIR_EFF_CTRL_I32 is branched according to the number of input channels */
    DTS_PARAM_TSX_HORIZ_VIR_EFF_CTRL_MULTICH_I32,                                 /**< DTS_PARAM_TSX_HORIZ_VIR_EFF_CTRL_I32 is branched according to the number of input channels */
    DTS_PARAM_TSX_HEIGHTMIX_COEFF_2CH_I32,                                        /**< DTS_PARAM_TSX_HEIGHTMIX_COEFF_I32 is branched according to the number of input channels */
    DTS_PARAM_TSX_HEIGHTMIX_COEFF_MULTICH_I32,                                    /**< DTS_PARAM_TSX_HEIGHTMIX_COEFF_I32 is branched according to the number of input channels */
    DTS_PARAM_TSX_LPR_GAIN_2CH_I32,                                               /**< DTS_PARAM_TSX_LPR_GAIN_I32 is branched according to the number of input channels */
    DTS_PARAM_TSX_LPR_GAIN_MULTICH_I32,                                           /**< DTS_PARAM_TSX_LPR_GAIN_I32 is branched according to the number of input channels */
    DTS_PARAM_VX_CUSTORM_LAST_PARAM = DTS_PARAM_TSX_LPR_GAIN_MULTICH_I32,
};


/**
 * IMC CMD Parameter of DTS VirtualX (DTS function parameter)
*/
typedef struct _DtsvirtualxCmdParam
{
    unsigned int funcId;
    int param;
} DtsvirtualxCmdParam;

typedef struct _DtsvirtualxCmdAllParam
{
    int param[DTS_PARAM_VX_CUSTORM_LAST_PARAM+1];
} DtsvirtualxCmdAllParam;

typedef struct _DtsvirtualxCmdAcmod
{
    int acmod;
    int nChannelForAcmod;
} DtsvirtualxCmdAcmod;



#endif
