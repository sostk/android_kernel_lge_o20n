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



/**
 *  @file adec_imc_cmd.h
 *
 *
 *  @author     Jung, Kyung Soon (kyungsoon.jung@leg.com)
 *  @version    0.0.1
 *  @date       2012-03-28
 *  @note
 *  @see        http://www.lge.com
 *  @addtogroup ADEC
 *  @{
 */


/******************************************************************************
  Header File Guarder
 ******************************************************************************/
#ifndef __ADEC_IMC_CMD_H__
#define __ADEC_IMC_CMD_H__

#define ADEC_CMD(_ID, _PARAM_TYPE)  ((((unsigned int)sizeof(_PARAM_TYPE)) & 0xFFFF) | ((_ID&0xFFFF)<<16))
#define ADEC_CMD_SIMP(_ID)          ((_ID&0xFFFF)<<16)
#define ADEC_CMD_PARAM_LEN(_CMD)    ((_CMD&0xFFFF))
#define ADEC_CMD_TAG(_CMD)          ((_CMD>>16) & 0xFFFF)
#define ADEC_CMD_MOD_ID(_MOD_ID, _NUM)  (((_NUM) & 0xFF) | ((_MOD_ID&0xFF)<<8))
/**
* CMD Format
*                8               16              24             32
* +--------------+---------------+---------------+--------------+
* |    CMD_TAG                   |                 PARAM_LENGTH |
* +--------------+---------------+---------------+--------------+

* PARAM_LENGTH : Length of the parameter.
* CMD_TAG : CMD type indicator.
*/

/**
 * MOD_ID Format
 *                8               16              24             32
 * +--------------+---------------+---------------+--------------+
 * |      Size of Parameters      | Num of Param  |    Module    |
 * +--------------+---------------+---------------+--------------+
 *
 * Module: Type of modules
 */

/**
 * IMC_CMD 관련 codec module의 numbering을 정의한 ENUM.
 */
typedef enum _CMD_CODEC_MODULE_ID{
    CMD_PCMDEC          = 0x20,
    CMD_DDC             = 0x21,
    CMD_DDT             = 0x22,
    CMD_DRA             = 0x23,
    CMD_MP3             = 0x24,
    CMD_WMA             = 0x25,
    CMD_DTS             = 0x26,
    CMD_DTS_M6          = 0x27,
    CMD_OGG             = 0x28,
    CMD_AMRWB           = 0x29,
    CMD_AMRNB           = 0x2A,
    CMD_RA8             = 0x2B,
    CMD_FLAC            = 0x2C,
    CMD_AACENC          = 0x2D,
    CMD_AC3ENC          = 0x2E,
    CMD_DTSENC          = 0x2F,
    CMD_MP3ENC          = 0x30,
    CMD_MPEGH           = 0x31,
    CMD_AC4             = 0x32,
    CMD_MAT             = 0x33,
    CMD_AACELD          = 0x34,
    CMD_CODEC_MAX       = 0x3F,

}CMD_CODEC_MODULE_ID;

/**
 * IMC_CMD 관련 codec 외 나머지 module의 numbering을 정의한 ENUM.
 */
typedef enum _CMD_GENERAL_MODULE_ID{
    CMD_SIF             = 0x40,
    CMD_AAD             = 0x41,
    CMD_ADC             = 0x42,
    CMD_HDMI            = 0x43,
    CMD_I2S             = 0x44,
    CMD_TP              = 0x45,
    CMD_REFORM          = 0x46,
    CMD_BYPASS          = 0x47,
    CMD_PCMCVT          = 0x50,
    CMD_SOLA            = 0x51,
    CMD_LIPSYNC         = 0x52,
    CMD_INPUT_CTRL      = 0x53,
    CMD_MIXER           = 0x54,
    CMD_DAP             = 0x55,
    CMD_SE              = 0x56,
    CMD_OUT_CTRL        = 0x57,
    CMD_ES_OUT_CTRL     = 0x58,
    CMD_PCMOUT          = 0x59,
    CMD_SPDIF_OUT       = 0x5A,
    CMD_CTRL_SRC        = 0x5B,
    CMD_DTO_CTRL        = 0x5C,
    CMD_RTS             = 0x5D,
    CMD_TIMER           = 0x5E,
    CMD_DEBUG           = 0x5F,
    CMD_ARC_OUT         = 0x60,
    CMD_MSMIXER         = 0x61,
    CMD_DDPENC          = 0x62,
    CMD_MSSRC           = 0x63,
    CMD_PCMREN          = 0x64,
    CMD_DTSVIRTUALX     = 0x65,
    CMD_GAIN            = 0x66,
    CMD_OPUS            = 0x67,
    CMD_AISOUND         = 0x68,
    CMD_MATENC          = 0x69,
    CMD_CAPTURE         = 0x6A,

    CMD_MANAGER         = 0x80,
    CMD_GENERAL_MAX     = 0x8F,
}CMD_GENERAL_MODULE_ID;

typedef enum _CMD_WINDOWS_MODULE_ID {
    CMD_WIN_SINGEN  = 0x90,
    CMD_WIN_PCMOUT  = 0x91,
    CMD_WIN_FILEDUMP = 0x92
}CMD_WINDOWS_MODULE_ID;

#define ADEC_CMD_INIT                   ADEC_CMD_SIMP(0x1000)                   ///< Initialize module
#define ADEC_CMD_START                  ADEC_CMD_SIMP(0x1001)                   ///< Start module
#define ADEC_CMD_STOP                   ADEC_CMD_SIMP(0x1002)                   ///< Stop module
#define ADEC_CMD_FLUSH                  ADEC_CMD(0x1003, ImcCmdFlushParam)      ///< Flush input buffer of module
#define ADEC_CMD_GET_DECINFO            ADEC_CMD_SIMP(0x1004)                   ///< For DEC module only.
#define ADEC_CMD_SET_OUTMODE            ADEC_CMD(0x1005, ImcCmdSetOutputMode)   ///< For DEC module only.
#define ADEC_CMD_SET_DEBUGCNT           ADEC_CMD(0x1006, ImcCmdSetDebugCount)   ///< For DEC module only.
#define ADEC_CMD_MODULE_STATUS          ADEC_CMD_SIMP(0x1007)                   ///< Print debug status of module
#define ADEC_CMD_SET_DEBUGTIME          ADEC_CMD(0x1008, ImcCmdSetDebugTime)    ///< For Input module only.
#define ADEC_CMD_RESET_PROCESSING_CNT   ADEC_CMD_SIMP(0x1011)
#define ADEC_CMD_REPORT_PROCESSING_CNT  ADEC_CMD_SIMP(0x1012)
#define ADEC_CMD_SET_BYPASS             ADEC_CMD(0x1013, ImcCmdSetBypass)       ///< For Input module only.
#define ADEC_CMD_SHOW_METADATA          ADEC_CMD_SIMP(0x1014)                   ///< Print MataData of module
#define ADEC_CMD_CONNECT_METADATA       ADEC_CMD_SIMP(0x1015)                   ///< Connect MataData of module
#define ADEC_CMD_DISCONNECT_METADATA    ADEC_CMD(0x1016, ImcCmdConnectMetadata) ///< Disconnect MataData of module
#define ADEC_CMD_GET_PROP               ADEC_CMD(0x1017, ImcCmdGetProp)         ///< Get property of module
#define ADEC_CMD_SET_PROP               ADEC_CMD(0x1018, ImcCmdSetProp)         ///< Set property of module
#define ADEC_CMD_ASYNC_EVENT            ADEC_CMD(0x1019, ImcCmdAsyncEvent)
#define ADEC_CMD_SYNC                   ADEC_CMD_SIMP(0x101a)
#define ADEC_CMD_SET_INDEX              ADEC_CMD(0x101b, ImcCmdSetIndex)
#define ADEC_CMD_SET_PROP_SINGLE        ADEC_CMD(0x101c, ImcCmdSetProp)

#define ADEC_CMD_SET_BASETIME           ADEC_CMD(0x1020, ImcCmdSetBasetime)

#define ADEC_CMD_SET_GAP_INFO           ADEC_CMD(0x1021, ImcCmdSetGapInfo)

#define ADEC_CNST_IMC_MAX_PORT_COUNT        10

/**
 * Flush command에 필요한 parameter를 정의한 구조체.
 */
typedef struct _ImcCmdFlushParam
{
    unsigned int    num_of_port;
    unsigned int    port_list[ADEC_CNST_IMC_MAX_PORT_COUNT];
}ImcCmdFlushParam;

/**
 * Set output mode command에 필요한 parameter를 정의한 구조체.
 */
typedef struct _ImcCmdSetOutputMode
{
    unsigned int output_mode;           ///< 0 : LR, 1 : LL, 2 : RR, 3 : L+R,
                                        ///< 4 : LR, 5 : LL, 6 : RR, 7 : L+R (forced)
}ImcCmdSetOutputMode;

/**
 * Set debug count command에 필요한 parameter를 정의한 구조체.
 */
typedef struct _ImcCmdSetDebugCount
{
    unsigned int debug_cnt;             ///< 0 : Every 1 sec, N : Every N frame.
}ImcCmdSetDebugCount;

/**
 * Set debug time command에 필요한 parameter를 정의한 구조체.
 */
typedef struct _ImcCmdSetDebugTime
{
    unsigned int debug_time_interval;   ///< 0 : off, M : ms.
}ImcCmdSetDebugTime;

/**
 * Set input module의 bypass mode에 필요한 parameter를 정의한 구조체.
 */
typedef struct _ImcCmdSetBypass
{
    unsigned int bypass_mode;           ///< 0 : off, 1 : on.
}ImcCmdSetBypass;

/**
 * Metadata의 connection / disconnection에 필요한 parameter를 정의한 구조체.
 */
typedef struct _ImcCmdConnectMetadata
{
    unsigned int    num_of_port;
    unsigned int    port_list[ADEC_CNST_IMC_MAX_PORT_COUNT];
}ImcCmdConnectMetadata;

/**
 * Get property command에 필요한 parameter를 정의한 구조체.
 */
typedef struct _ImcCmdGetProp
{
    char name[32];
}ImcCmdGetProp;

/**
 * Set property command에 필요한 parameter를 정의한 구조체.
 */
typedef struct _ImcCmdSetProp
{
    int len;
    char str[0];
}ImcCmdSetProp;

typedef struct _ImcCmdSetIndex
{
    unsigned int index;           ///< index
} ImcCmdSetIndex;

/**
 * Set basetime command에 필요한 parameter를 정의한 구조체.
 */
typedef struct _ImcCmdSetBasetime
{
    unsigned long  long    basetime;
}ImcCmdSetBasetime;

/**
 * Set gap info command에 필요한 parameter를 정의한 구조체.
 */
typedef struct _ImcCmdSetGapInfo
{
    unsigned long long  start_pts;
    unsigned long long  end_pts;
}ImcCmdSetGapInfo;

/**
 * async event 에 필요한 parameter를 정의한 구조체.
 */
typedef struct _ImcCmdAsyncEvent
{
    char ptr[0];
}ImcCmdAsyncEvent;

#endif //__ADEC_IMC_CMD_H__
/** @} */
