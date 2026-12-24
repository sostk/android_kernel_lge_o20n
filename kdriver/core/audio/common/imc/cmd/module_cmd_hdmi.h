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


#ifndef __MODULE_CMD_HDMI_H__
#define __MODULE_CMD_HDMI_H__

#include "imc/adec_imc_cmd.h"

#define HDMI_CMD_SET_FMT               ADEC_CMD(ADEC_CMD_MOD_ID(CMD_HDMI, 0x00), HdmiCmdSetFmt)
#define HDMI_CMD_SET_MODE              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_HDMI, 0x01), HdmiCmdSetMode)
#define HDMI_CMD_SET_CHANNEL           ADEC_CMD(ADEC_CMD_MOD_ID(CMD_HDMI, 0x02), HdmiCmdSetChannel)
#define HDMI_CMD_SET_HDMI0_HBR_MODE    ADEC_CMD(ADEC_CMD_MOD_ID(CMD_HDMI, 0x03), HdmiCmdSetHdmi0HbrMode)
#define HDMI_CMD_SET_DATA_DROP         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_HDMI, 0x04), HdmiCmdSetDataDrop)

/**
 * Set format command를 정의한 구조체.
 */
typedef struct _HdmiCmdSetFmt
{
    // SAI_PCM_FMT_I2S = 0,
    // SAI_PCM_FMT_LJ = 1,
    // SAI_PCM_FMT_RJ = 2,
    unsigned int format;        ///<

    // SAI_PCM_RES_16BIT = 0,
    // SAI_PCM_RES_18BIT = 1,
    // SAI_PCM_RES_20BIT = 2,
    // SAI_PCM_RES_24BIT = 3,
    unsigned int resolution;    ///<

    //0 : normal
    //1 : invert
    unsigned int sck_polarity_control;  ///<

    //0 : left channel data on LRCK = '0'
    //1 : left channel data on LRCK = '1'
    unsigned int lrck_polarity_control; ///<
} HdmiCmdSetFmt;

/**
 * Set mode command를 정의한 구조체.
 */
typedef struct _HdmiCmdSetMode
{
    enum HDMI_INPUT_MODE
    {
        HDMI_MODE_PCM,               ///< PCM Mode
        HDMI_MODE_BITSTREAM,         ///< Bitstream Mode
        HDMI_MODE_IEC60958_ES,       ///< IEC60958, burst info : ES
        HDMI_MODE_DTS_CD,            ///< DTS-CD Mode
        HDMI_MODE_BITSTREAM_HBR,     ///< HBR Mode
        HDMI_MODE_BITSTREAM_HBR_HRA, ///< HBR Mode High Resolution Audio
        HDMI_MODE_BYTE0_PC_VALID,    ///< Byte0 : 0, Pc : vaild
        HDMI_MODE_BYTE0_PC_VALID_HBR,///< Byte0 : 0, Pc : vaild for HBR
        HDMI_MODE_MAX,
    } mode;

    // HDMI Input Port : 0 ~ 3
    unsigned int port;          ///<

    // HDMI Input format
    unsigned int format;        ///< 0 : I2S, 1 : SPDIF
} HdmiCmdSetMode;

/**
 * Set channel command를 정의한 구조체.
 */
typedef struct _HdmiCmdSetChannel
{
    // SAI_PCM_CHANNEL_2 = 2;
    // SAI_PCM_CHANNEL_4 = 4;
    // SAI_PCM_CHANNEL_6 = 6;
    // SAI_PCM_CHANNEL_8 = 8;
    unsigned int channel_num;   ///<
} HdmiCmdSetChannel;

/**
 * Set SAI0 HBR mode를 정의한 구조체.
 * | SAI00 buf | SAI01 buf | SAI02 buf | SAI03 buf |
 * if hbr mode = 1,
 * |  L0  /  R0  |  L0  /  R0  |  L0  /  R0  |  L0  /  R0  |
 * if hbr mode = 0, interrupt more frequently than hbr mode = 1, (X4 of hbr mode = 0)
 * |  L0  /  R0  |  L1  /  R1  |  L2  /  R2  |  L3  /  R3  |
 */
typedef struct _HdmiCmdSetHdmi0HbrMode
{
    unsigned int hdmi0_hbr_mode;
} HdmiCmdSetHdmi0HbrMode;

/**
 * hdmi to eARC로 bypass로 연결될 때, decoder path에 data를 drop시키도록 설정해주는 flag값.
 * Set data drop flag 값.
 * false: normal, true: data drop.
 * Output port의 number.
 * 0x100: decoder path, 0x108: bypass path
 */
typedef struct _HdmiCmdSetDataDrop
{
    bool data_drop;
    int output_port;
} HdmiCmdSetDataDrop;

#endif // #ifndef __MODULE_CMD_HDMI_H__
