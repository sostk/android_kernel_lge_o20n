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


#ifndef __MODULE_CMD_DDT_H__
#define __MODULE_CMD_DDT_H__

#include "imc/adec_imc_cmd.h"

#define DDT_CMD_SET_PARAM               ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DDT, 0x00), DdtCmdSetParam)
#define DDT_CMD_SET_DEC_MODE            ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DDT, 0x01), DdtCmdSetDecMode)
#define DDT_CMD_SET_ARIB_MODE           ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DDT, 0x02), DdtCmdSetAribMode)
#define DDT_CMD_SET_DEFAULT_DIALNORM	ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DDT, 0x03), DdtCmdSetDefaultDialnorm)
#define DDT_CMD_DESTROY_LIB             ADEC_CMD_SIMP(ADEC_CMD_MOD_ID(CMD_DDT, 0x10))


/**
 * Set parameter command를 정의한 구조체.
 */
typedef struct _DdtCmdSetParam
{
    unsigned int     drc_mode;         ///< DRC mode               : 0 = Line mode(default),  1 = RF mode
    unsigned int     downmix_mode;     ///< Downmix mode           : 0 = Lo/Ro(default),      1 = Lt/Rt
    unsigned int     isSubDec;         ///< Sub Decoding           : 0 = Main Dec(SPDIF ES Support), 1 = Sub Dec(SPDIF ES Not Support)
    unsigned int     isADMode;         ///< AD mode                : 0 = Off(default), 1 = On (DEC0, DEC1 must set)
    unsigned int     iec_fmt;          ///< IEC Format             : 0 = AC3 (default),       1 = AAC
    unsigned int     transcoding;      ///< Transcoding            : 0 = Enable(default), 1 = Disable
    unsigned int     dual_mono_mode;   ///< Dual Mono mode         : 0 : Stereo(default), 1 : Left, 2 : Right
    unsigned int     b_arib_chan_mapping;  ///<  For using ARIB channel mapping : 0 : Non Arib Mode, 1 : Arib Mode
    unsigned int     max_num_chan_to_decode; ///<  Maximum no of channels to decode

#ifdef IC_CERTIFICATION
    unsigned int certi_param;          ///< IC Certification parameter
    unsigned int drc_cut_scl_factor;   ///< DRC Cut scale factor   : 0 ~ 100 (default)
    unsigned int drc_boost_scl_factor; ///< DRC Boost scale factor : 0 ~ 100 (default)
#endif // #ifdef IC_CERTIFICATION
} DdtCmdSetParam;

/**
 * Set Decode mode command를 정의한 구조체.
 */
typedef struct _DdtCmdSetDecMode
{
    unsigned int input_type;           ///< input type              : reference LX_AUD_INPUT_T
    unsigned int play_speed;           ///< play speed              : 0 or 1000=1.0X, 500=0.5X, 2000=2.0X, ...
    unsigned int reserved0;            ///< reserved
    unsigned int reserved1;            ///< reserved
} DdtCmdSetDecMode;

/**
 * Structure for Arib Mode Setting
 */
typedef struct _DdtCmdSetAribMode
{
    enum DDTDEC_ARIB_MODE
    {
        DDTDEC_NON_ARIB_MODE = 0,
        DDTDEC_ARIB_MODE,
    } b_arib_mode;
} DdtCmdSetAribMode;

/**
 * Structure for Default dialnorm value (dB/4)
 */
typedef struct _DdtCmdSetDefaultDialnorm
{
    int dialnorm_value;                             ///0 - 127; Default = 108 (-27dB)
} DdtCmdSetDefaultDialnorm;
#endif // #ifndef __MODULE_CMD_DDT_H__

