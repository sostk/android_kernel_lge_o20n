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


#ifndef __MODULE_CMD_ARC_H__
#define __MODULE_CMD_ARC_H__

#include "imc/adec_imc_cmd.h"

#define ARC_CMD_SET_OUTFORMAT                     ADEC_CMD(ADEC_CMD_MOD_ID(CMD_ARC_OUT, 0x00), ArcCmdSetOutmode)
#define ARC_CMD_SET_SCMS                          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_ARC_OUT, 0x01), ArcCmdSetScms)
#define ARC_CMD_SET_CATEGORY_CODE                 ADEC_CMD(ADEC_CMD_MOD_ID(CMD_ARC_OUT, 0x02), ArcCmdSetCategoryCode)
#define ARC_CMD_GET_MASTERSYSTEMDELAY             ADEC_CMD(ADEC_CMD_MOD_ID(CMD_ARC_OUT, 0x03), ArcCmdGetMasterSD)
#define ARC_CMD_SET_HDMIARC                       ADEC_CMD(ADEC_CMD_MOD_ID(CMD_ARC_OUT, 0x04), ArcCmdSetHdmiarc)
#define ARC_CMD_SET_IEC958VALID                   ADEC_CMD(ADEC_CMD_MOD_ID(CMD_ARC_OUT, 0x05), ArcCmdSetIec958valid)
#define ARC_CMD_SET_IEC_CHANNEL                   ADEC_CMD(ADEC_CMD_MOD_ID(CMD_ARC_OUT, 0x06), ArcCmdSetIecChannel)
#define ARC_CMD_SET_BYPASS                        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_ARC_OUT, 0x07), ArcCmdSetbypass)

/**
* Set out mode command를 정의한 구조체.
*/
typedef struct _ArcCmdSetOutmode
{
    unsigned int out_format;    ///< PCM = 0, ES = 1
    unsigned int Fs;            ///< only ES
    unsigned int out_port;      ///< 0: ARC, 1: EARC_I2S, 2: EARC_SPDIF
    unsigned int is_c_lfe;      ///< 0: false, 1: true
} ArcCmdSetOutmode;

//typedef struct _ArcCmdSetEsMute
//{
//  // Mute Off  = 0,
//  // Mute On   = 1,
//  unsigned int mute;
//} ArcCmdSetEsMute;

/**
* Set scms command를 정의한 구조체.
*/
typedef struct _ArcCmdSetScms
{
    unsigned int scms_type;     ///< copy free : 0, copy once : 2, copy no more : 1, copy never : 3
} ArcCmdSetScms;

/**
* Set category code command를 정의한 구조체.
*/
typedef struct _ArcCmdSetCategoryCode
{
    unsigned int category_code; ///< 7bit : US : 0x64, EU : 0x0c JP : 0x04
} ArcCmdSetCategoryCode;

/**
* Set master SD for soundbar command를 정의한 구조체.
*/
typedef struct _ArcCmdGetMasterSD
{
    unsigned int module_id;     ///< The module ID
} ArcCmdGetMasterSD;

/**
* hdmi arc 설정을 정의한 구조체.
*/
typedef struct _ArcCmdSetHdmiarc
{
    unsigned int hdmi_port;     ///< hdmi port number maybe 0~3
    unsigned int sel_bypass;    ///< 1 is hdmi bypass, 0 is dsp out (hw bypass)
    unsigned int enable_arc;    ///< 1 is arc enable , 0 is disable
} ArcCmdSetHdmiarc;

/**
* hdmi arc 설정을 정의한 구조체.
*/
typedef struct _ArcCmdSetIec958valid
{
    unsigned int value;         ///< 0 is pcm(DTS CD), 1 is es
} ArcCmdSetIec958valid;

/**
 * EARC SPDIF 의 channel을 정의한 구조체.
 */
typedef struct _ArcCmdSetIecChannel
{
    unsigned int ch;            ///< 2 or 8 are only available.
} ArcCmdSetIecChannel;

/**
 * HDMI HBR입력 시 eARC 출력까지 bypass mode 설정을 정의한 구조체.
 */
typedef struct _ArcCmdSetbypass
{
    unsigned int sw_bypass;     ///< 0: Non-bypass, 1: sw bypass.
} ArcCmdSetbypass;

#endif // #ifndef __MODULE_CMD_ARC_H__
