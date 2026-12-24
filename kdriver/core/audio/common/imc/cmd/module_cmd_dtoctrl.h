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


#ifndef __MODULE_CMD_DTORATECTRL_H__
#define __MODULE_CMD_DTORATECTRL_H__

#include "imc/adec_imc_cmd.h"


#define DTOCTRL_CMD_SET_FS          ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DTO_CTRL, 0x00), DtoCtrlCmdSetFs)
#define DTOCTRL_CMD_SET_DTORATE     ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DTO_CTRL, 0x01), DtoCtrlCmdSetDtorate)
#define DTOCTRL_CMD_SET_INTINFO     ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DTO_CTRL, 0x02), DtoCtrlCmdSetIntInfo)
#define DTOCTRL_CMD_SET_INTFS       ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DTO_CTRL, 0x03), DtoCtrlCmdSetIntFs)
#define DTOCTRL_CMD_SET_INTNUM      ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DTO_CTRL, 0x04), DtoCtrlCmdSetIntNum)
#define DTOCTRL_CMD_SET_CLOCKTYPE   ADEC_CMD(ADEC_CMD_MOD_ID(CMD_DTO_CTRL, 0x05), DtoCtrlCmdSetClockType)

/**
 * Set Fs command를 정의한 구조체.
 */
typedef struct _DtoCtrlCmdSetFs
{
    unsigned int Fs;            ///< only ES
}DtoCtrlCmdSetFs;

/**
 * Set DTO rate command를 정의한 구조체.
 */
typedef struct _DtoCtrlCmdSetDtorate
{
    unsigned int dtorate;
    unsigned int force_cnt_clear;
}DtoCtrlCmdSetDtorate;

/**
 * Set interrupt Fs를 정의한 구조체.
 */
typedef struct _DtoCtrlCmdSetIntFs
{
    unsigned int RefIntFs;
    unsigned int TarIntFs;
}DtoCtrlCmdSetIntFs;

/**
 * Interrupt number
 */
typedef enum _DTO_INT_NUM
{
    DTO_INT_NUM_NOTDEF,
    DTO_INT_NUM_PCM,
    DTO_INT_NUM_PCMSUB,
    DTO_INT_NUM_SPDIF,
    DTO_INT_NUM_ARC,
#ifdef SUPPORT_EARC
    DTO_INT_NUM_EARC,
#endif
    DTO_INT_NUM_HWSRCI,
    DTO_INT_NUM_HWSRCO,
    DTO_INT_NUM_HDMIIN0,
    DTO_INT_NUM_HDMIIN1,
    DTO_INT_NUM_ADCIN,
    DTO_INT_NUM_AADIN,
    DTO_INT_NUM_FS23,
    DTO_INT_NUM_FS24,
    DTO_INT_NUM_NONE,
    DTO_INT_NUM_MAX,
} DTO_INT_NUM;

/**
 * Clock source type
 */
typedef enum _DTO_REF_CLK_SRC
{
    DTO_REF_CLK_SRC_NOTDEF,
    DTO_REF_CLK_SRC_GSTC0,
    DTO_REF_CLK_SRC_GSTC1,
    DTO_REF_CLK_SRC_PCR0,
    DTO_REF_CLK_SRC_PCR1,
    DTO_REF_CLK_SRC_MAX,
} DTO_REF_CLK_SRC;

typedef struct _DtoCtrlCmdSetIntNum
{
    DTO_INT_NUM     RefInt;
    DTO_INT_NUM     TarInt;
    DTO_REF_CLK_SRC RefClkSrc;
}DtoCtrlCmdSetIntNum;

/**
 * Set interrupt information를 정의한 구조체.
 */
typedef struct _DtoCtrlCmdSetIntInfo
{
    DTO_INT_NUM     RefInt;
    unsigned int    RefIntFs;
    DTO_INT_NUM     TarInt;
    unsigned int    TarIntFs;
    DTO_REF_CLK_SRC RefClkSrc;
}DtoCtrlCmdSetIntInfo;

/**
 * Set clock type를 정의한 구조체.
 */
typedef struct _DtoCtrlCmdSetClockType
{
    unsigned int clock;         ///< 0 is DTO, 1 is AAD,  2 is just clock check
}DtoCtrlCmdSetClockType;

#endif // #ifndef __MODULE_CMD_DTORATECTRL_H__

