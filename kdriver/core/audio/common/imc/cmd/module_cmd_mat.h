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

#ifndef __MODULE_CMD_MAT_H__
#define __MODULE_CMD_MAT_H__

#include "imc/adec_imc_cmd.h"

#define MAT_DEC_CMD_SET_MAT_OPT_MODE            ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MAT, 0x00), MATDecCmdSetMatOptMode)
#define MAT_DEC_CMD_SET_IEC_HEADER              ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MAT, 0x01), MATDecCmdSetIECHeader)
#define MAT_DEC_CMD_SET_DRC_MODE                ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MAT, 0x02), MATDecCmdSetDRCMode)
#define MAT_DEC_CMD_SET_DRC_CUT                 ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MAT, 0x03), MATDecCmdSetDRCCut)
#define MAT_DEC_CMD_SET_DRC_BOOST               ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MAT, 0x04), MATDecCmdSetDRCBoost)
#define MAT_DEC_CMD_SET_LOUDNESS_MGT            ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MAT, 0x05), MATDecCmdSetLoundnessMgt)
#define MAT_DEC_CMD_SET_CODEC_PRINT_CTRL        ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MAT, 0x06), MATDecCmdSetCodecPrintCtrl)
#define MAT_DEC_CMD_SET_ATMOS_DETECTION         ADEC_CMD(ADEC_CMD_MOD_ID(CMD_MAT, 0x07), MATDecCmdSetAtmosDetection)

/**
 * Set MAT operating mode command를 정의한 구조체.
 */
typedef struct _MATCmdSetMATOptMode
{
    unsigned int mat_operating_mode;          // 0:TrueHD Legacy, 1:PCM + Metadata, 2:TrueHD + PCM + Metadata
} MATDecCmdSetMatOptMode;

/**
 * Indicate MAT bitstream is encapsulated in IEC 61937 frames를 정의한 구조체.
 */
typedef struct _MATCmdSetIndicateIECHeader
{
    unsigned int indicate_iec_header;          // 0:No IEC encapsulation, 1:MAT bitstream encapsulated in IEC 61937 frames
} MATDecCmdSetIECHeader;

/**
 * Set DRC mode command를 정의한 구조체.
 */
typedef struct _MATCmdSetDRCMode
{
    unsigned int drc_mode;          // 0:Off, 1:Normal, 2:Heavy
} MATDecCmdSetDRCMode;

/**
 * Set DRC cut value command를 정의한 구조체.
 */
typedef struct _MATDecCmdSetDRCCut
{
    unsigned int drc_cut_value;          // Range[0 - 100]
} MATDecCmdSetDRCCut;

/**
 * Set DRC boost value command를 정의한 구조체.
 */
typedef struct _MATDecCmdSetDRCBoost
{
    unsigned int drc_boost_value;          // Range[0 - 100]
} MATDecCmdSetDRCBoost;

/**
 * Set loudness management command를 정의한 구조체.
 */
typedef struct _MATDecCmdSetLoundnessMgt
{
    unsigned int loudness_management_enable;          // 0:Off, 1:On
} MATDecCmdSetLoundnessMgt;

/**
 * Set codec print on or off command를 정의한 구조체.
 */
typedef struct _MATDecCmdSetCodecPrintCtrl
{
    unsigned int codec_print_ctrl;          // 0:Off, 1:On
} MATDecCmdSetCodecPrintCtrl;

/**
 * ID of MAT configs
 */
typedef enum _MatConfigId {
    MAT_CONFIG_ID_IEC_HEADER = 0,
    MAT_CONFIG_ID_DRC_MODE,
    MAT_CONFIG_ID_DRC_CUT,
    MAT_CONFIG_ID_DRC_BOOST,
    MAT_CONFIG_ID_LOUNDNESS_MGT
} MATDecConfigID;

/**
 * Set Atmos Detection Log (For IC Certification)
 */
typedef struct _MATDecCmdSetAtmosDetection
{
    int is_on;                                          ///0 = off (default)
                                                        ///1 = on
} MATDecCmdSetAtmosDetection;
#endif // #ifndef __MODULE_CMD_MAT_H__
