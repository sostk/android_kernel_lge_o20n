/*
 * Copyright (c) 2017 by SIC Lab. LG Electronics Inc.
 *
 * This program or software including the accompanying associated documentation
 * ("Software") is the proprietary software of LG Electronics Inc. and or its
 * licensors, and may only be used, duplicated, modified or distributed pursuant
 * to the terms and conditions of a separate written license agreement between you
 * and LG Electronics Inc. ("Authorized License"). Except as set forth in an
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


#ifndef __MODULE_CMD_DTSM6_H__
#define __MODULE_CMD_DTSM6_H__

#include "imc/adec_imc_cmd.h"

#define DTSM6_CMD_SET_PARAM                 ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DTS_M6, 0x00), DtsM6CmdSetParam)
#define DTSM6_CMD_SET_DEC_OUTPUT_CHANNEL    ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DTS_M6, 0x01), DtsM6CmdSetDecOutputChannel)
#define DTSM6_CMD_ENABLE_DEC_DOWNMIX        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DTS_M6, 0x02), DtsM6CmdEnableDecDownmix)
#define DTSM6_CMD_SET_DEC_OUTPUT_TYPE       ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DTS_M6, 0x02), DtsM6CmdSetDecOutputType)

#ifdef IC_CERTIFICATION
typedef struct _CertiParam0Field
{
    unsigned int spkrout                    :4;
    unsigned int DRCpercent                 :2;
    unsigned int AudioPresentIndex          :2;
    unsigned int activesecondaryassetmask   :8;
    unsigned int activeassetmask            :3;
    unsigned int replaceset_channel         :3;
    unsigned int replaceset_group           :2;
    unsigned int spdifoutput                :1;
    unsigned int multipleassetdecode        :1;
    unsigned int transencode                :1;
    unsigned int analogcomp                 :1;
    unsigned int nodecdefaultspkrremap      :1;
    unsigned int primarydeconly             :1;
    unsigned int decodeonlycore             :1;
    unsigned int nodialnorm                 :1;
} CertiParam0Field;

typedef struct _CertiParam1Field
{
    unsigned int lfemix_mode                :4;
    unsigned int multdmixoutput             :4;
    unsigned int exception_mode             :4;
    unsigned int reserved                   :20;
} CertiParam1Field;

typedef union _CertiParam0Flag
{
    unsigned int        value;
    CertiParam0Field    field;
} CertiParam0Flag;

typedef union _CertiParam1Flag
{
    unsigned int        value;
    CertiParam1Field    field;
} CertiParam1Flag;

#endif // #ifdef IC_CERTIFICATION

typedef struct _DtsM6CmdSetParam
{
    unsigned int isSubDec;              ///< Sub Decoding           : 0 = Main Dec(SPDIF ES Support), 1 = Sub Dec(SPDIF ES Not Support)
    unsigned int dts_type;              ///< 0 : DTS-CA, 1 : DTS-HD, 2 : DTS-LBR
    unsigned int dts_seamless;          ///< 0 : Off(Default), 1 : On
    unsigned int transcoding;           ///< 0 : Enable(default), 1 : Disable

#ifdef IC_CERTIFICATION
    CertiParam0Flag certi_param0;       ///< IC Certification parameter0
    CertiParam1Flag certi_param1;       ///< IC Certification parameter1
#endif // #ifdef IC_CERTIFICATION
} DtsM6CmdSetParam;

typedef struct _DtsM6CmdSetDecOutputChannel
{
    unsigned int out_channel;           ///< Output Channel : 0 = Dowmmix 2Channel, 1 = Multi Channel
} DtsM6CmdSetDecOutputChannel;

typedef struct _DtsM6CmdEnableDecDownmix
{
    unsigned int enable_downmix;        ///< Downmix Enable : 0 = Dowmmix OFF, 1 = Dowmmix ON
} DtsM6CmdEnableDecDownmix;

typedef struct _DtsM6CmdSetDecOutputType
{
    unsigned int output_type;           ///< Output type : 0 = 6CH(6CH), 1 = 6CH(2CH), 2 = 8CH(6CH+2CH)
} DtsM6CmdSetDecOutputType;

#endif // #ifndef __MODULE_CMD_DTSM6_H__

