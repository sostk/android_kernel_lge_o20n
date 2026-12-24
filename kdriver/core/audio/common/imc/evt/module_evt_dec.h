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
 *  @file module_evt_dec.h
 *
 *
 *  @author     Jung, Kyung Soon (kyungsoon.jung@leg.com)
 *  @version    0.0.1
 *  @date       2012-07-20
 *  @note
 *  @see        http://www.lge.com
 *  @addtogroup ADEC
 *  @{
 */


/******************************************************************************
  Header File Guarder
 ******************************************************************************/
#ifndef __MODULE_EVT_DEC_H__
#define __MODULE_EVT_DEC_H__

#include "common/adec_media_type.h"
#include "imc/adec_imc_evt.h"


#define DEC_EVT_DEC_ERROR           ADEC_EVT_MOD_ID(EVT_CODEC, 0x00)
#define DEC_EVT_ES_DEC_INFO         ADEC_EVT_MOD_ID(EVT_CODEC, 0x01)
#define DEC_EVT_ES_ENC_INFO         ADEC_EVT_MOD_ID(EVT_CODEC, 0x02)
#define DEC_EVT_ES_EXIST_INFO       ADEC_EVT_MOD_ID(EVT_CODEC, 0x03)
#define DEC_EVT_DECODED_INDEX       ADEC_EVT_MOD_ID(EVT_CODEC, 0x04)
#define DEC_EVT_DECODED_END         ADEC_EVT_MOD_ID(EVT_CODEC, 0x05)
#define DEC_EVT_REQ_SPDIF_TYPE      ADEC_EVT_MOD_ID(EVT_CODEC, 0x06)
#define DEC_EVT_MPEGH_XML_UI_INFO   ADEC_EVT_MOD_ID(EVT_CODEC, 0x07)
#define DEC_EVT_REQ_DATA            ADEC_EVT_MOD_ID(EVT_CODEC, 0x08)


/**
* PCM Types of channel modes를 정의한 enum.
*/
typedef enum _PCMDEC_CHANNEL_MODE
{
    PCMDEC_CHANNELMODE_UNDEFINED = 0,
    PCMDEC_CHANNELMODE_1CH,
    PCMDEC_CHANNELMODE_2CH,
    PCMDEC_CHANNELMODE_3CH,
    PCMDEC_CHANNELMODE_4CH,
    PCMDEC_CHANNELMODE_5CH,
    PCMDEC_CHANNELMODE_6CH
} PCMDEC_CHANNEL_MODE;

/**
* MS10DDC Types of channel modes를 정의한 enum.
*/
typedef enum _MS10DDC_CHANNEL_MODE
{
    MS10DDC_CHANNELMODE_DUAL_MONO = 0,
    MS10DDC_CHANNELMODE_MONO_CENTER,
    MS10DDC_CHANNELMODE_STEREO,
    MS10DDC_CHANNELMODE_3_0_CHANNEL,
    MS10DDC_CHANNELMODE_2_1_CHANNEL,
    MS10DDC_CHANNELMODE_3_1_CHANNEL,
    MS10DDC_CHANNELMODE_2_2_CHANNEL,
    MS10DDC_CHANNELMODE_3_2_CHANNEL
} MS10DDC_CHANNEL_MODE;

/**
* MS10DDT Types of channel modes를 정의한 enum.
*/
typedef enum _MS10DDT_CHANNEL_MODE
{
    MS10DDT_CHANNELMODE_DUAL_MONO = 0,
    MS10DDT_CHANNELMODE_MONO_CENTER,
    MS10DDT_CHANNELMODE_STEREO,
    MS10DDT_CHANNELMODE_3_0_CHANNEL,
    MS10DDT_CHANNELMODE_2_1_CHANNEL,
    MS10DDT_CHANNELMODE_3_1_CHANNEL,
    MS10DDT_CHANNELMODE_2_2_CHANNEL,
    MS10DDT_CHANNELMODE_3_2_CHANNEL
} MS10DDT_CHANNEL_MODE;

/**
* AC4DEC Types of channel modes를 정의한 enum.
*/
typedef enum _AC4DEC_CHANNEL_MODE
{
    AC4DEC_CHANNELMODE_DUAL_MONO = 0,
    AC4DEC_CHANNELMODE_MONO_CENTER,
    AC4DEC_CHANNELMODE_STEREO,
    AC4DEC_CHANNELMODE_3_0_CHANNEL,
    AC4DEC_CHANNELMODE_2_1_CHANNEL,
    AC4DEC_CHANNELMODE_3_1_CHANNEL,
    AC4DEC_CHANNELMODE_2_2_CHANNEL,
    AC4DEC_CHANNELMODE_3_2_CHANNEL
} AC4DEC_CHANNEL_MODE;

/**
* MP3DEC Types of channel modes를 정의한 enum.
*/
typedef enum _MP3DEC_CHANNEL_MODE
{
    MP3DEC_CHANNELMODE_STEREO = 0,
    MP3DEC_CHANNELMODE_JOINT_STEREO,
    MP3DEC_CHANNELMODE_DUAL_MONO,
    MP3DEC_CHANNELMODE_MONO
} MP3DEC_CHANNEL_MODE;

/**
* WMADEC Types of channel modes를 정의한 enum.
*/
typedef enum _WMADEC_CHANNEL_MODE
{
    WMADEC_CHANNELMODE_STEREO = 0x3,
    WMADEC_CHANNELMODE_MONO   = 0x4,
    WMADEC_CHANNELMODE_THREE  = 0x7,
    WMADEC_CHANNELMODE_BACK   = 0x30,
    WMADEC_CHANNELMODE_QUAD   = 0x33,
    WMADEC_CHANNELMODE_5      = 0x37,
    WMADEC_CHANNELMODE_5DOT1  = 0x3F,
    WMADEC_CHANNELMODE_6DOT1  = 0x13F,
    WMADEC_CHANNELMODE_7DOT1  = 0xFF
} WMADEC_CHANNEL_MODE;

/**
* DTSDEC Types of channel modes를 정의한 enum.
*/
typedef enum _DTSDEC_CHANNEL_MODE
{
    DTSDEC_CHANNELMODE_UNDEFINED = 0,
    DTSDEC_CHANNELMODE_1CH,
    DTSDEC_CHANNELMODE_2CH,
    DTSDEC_CHANNELMODE_3CH,
    DTSDEC_CHANNELMODE_4CH,
    DTSDEC_CHANNELMODE_5CH,
    DTSDEC_CHANNELMODE_6CH
} DTSDEC_CHANNEL_MODE;

/**
* DTSM6DEC Types of channel modes를 정의한 enum.
*/
typedef enum _DTSM6DEC_CHANNEL_MODE
{
    DTSM6_CHANNELMODE_UNDEFINED             = 0,
    DTSM6_CHANNELMODE_CENTER                = 1,            ///<C,
    DTSM6_CHANNELMODE_STEREO                = 0x6,          ///<L, R
    DTSM6_CHANNELMODE_2_1_CHANNEL           = 0x26,         ///<L, R, LFE1
    DTSM6_CHANNELMODE_3_CHANNEL             = 0x7,          ///<C, L, R
    DTSM6_CHANNELMODE_3_CHANNEL_CS          = 0x46,         ///<L, R, Cs
    DTSM6_CHANNELMODE_3_1_CHANNEL           = 0x27,         ///<C, L, R, LFE1
    DTSM6_CHANNELMODE_3_1_CHANNEL_CS        = 0x66,         ///<L, R, Cs, LFE1
    DTSM6_CHANNELMODE_4_CHANNEL_CS          = 0x47,         ///<C, L, R, Cs
    DTSM6_CHANNELMODE_4_CHANNEL_LS_RS       = 0x1E,         ///<L, R, Ls, Rs
    DTSM6_CHANNELMODE_4_1_CHANNEL_CS        = 0x67,         ///<C, L, R, Cs, LFE1
    DTSM6_CHANNELMODE_4_1_CHANNEL_LS_RS     = 0x3E,         ///<L, R, Ls, Rs, LFE1
    DTSM6_CHANNELMODE_5_CHANNEL_LS_RS       = 0x1F,         ///<C, L, R, Ls, Rs
    DTSM6_CHANNELMODE_5_1_CHANNEL           = 0x3F,         ///<C, L, R, Ls, Rs, LFE1
    DTSM6_CHANNELMODE_6_1_CHANNEL           = 0x5F,         ///<C, L, R, Ls, Rs, Cs, LFE1
    DTSM6_CHANNELMODE_7_1_CHANNEL           = 0x300627,     ///<C, L, R, LFE1, Lsr, Rsr, Lss, Rss
} DTSM6DEC_CHANNEL_MODE;

/**
* OGGDEC Types of channel modes를 정의한 enum.
*/
typedef enum _OGGDEC_CHANNEL_MODE
{
    OGGDEC_CHANNELMODE_UNDEFINED = 0,
    OGGDEC_CHANNELMODE_1CH,
    OGGDEC_CHANNELMODE_2CH
} OGGDEC_CHANNEL_MODE;

/**
* AMR_WB DEC Types of channel modes를 정의한 enum.
*/
typedef enum _AMRWBDEC_CHANNEL_MODE
{
    AMRWBDEC_CHANNELMODE_UNDEFINED = 0,
    AMRWBDEC_CHANNELMODE_MONO,
} AMRWBDEC_CHANNEL_MODE;

/**
* AMR_NB DEC Types of channel modes를 정의한 enum.
*/
typedef enum _AMRNBDEC_CHANNEL_MODE
{
    AMRNBDEC_CHANNELMODE_UNDEFINED = 0,
    AMRNBDEC_CHANNELMODE_MONO,
} AMRNBDEC_CHANNEL_MODE;

/**
* RA8DEC Types of channel modes를 정의한 enum.
*/
typedef enum _RA8DEC_CHANNEL_MODE
{
    RA8DEC_CHANNELMODE_UNDEFINED = 0,
    RA8DEC_CHANNELMODE_1CH,
    RA8DEC_CHANNELMODE_2CH
} RA8DEC_CHANNEL_MODE;

/**
* Flac DEC Types of channel modes를 정의한 enum.
*/
typedef enum _FLACDEC_CHANNEL_MODE
{
    FLACDEC_CHANNELMODE_UNDEFINED = 0,
    FLACDEC_CHANNELMODE_1CH,
    FLACDEC_CHANNELMODE_2CH,
    FLACDEC_CHANNELMODE_3CH,
    FLACDEC_CHANNELMODE_4CH,
    FLACDEC_CHANNELMODE_5CH,
    FLACDEC_CHANNELMODE_6CH,
    FLACDEC_CHANNELMODE_7CH,
    FLACDEC_CHANNELMODE_8CH
} FLACDEC_CHANNEL_MODE;

/**
* DRA DEC Types of channel modes를 정의한 enum.
*/
typedef enum _DRADEC_CHANNEL_MODE
{
    DRADEC_CHANNELMODE_UNDEFINED   = 0,
    DRADEC_CHANNELMODE_1_0_CHANNEL = 0x100,
    DRADEC_CHANNELMODE_1_1_CHANNEL = 0x101,
    DRADEC_CHANNELMODE_2_0_CHANNEL = 0x200,
    DRADEC_CHANNELMODE_2_1_CHANNEL = 0x201,
    DRADEC_CHANNELMODE_3_0_CHANNEL = 0x300,
    DRADEC_CHANNELMODE_3_1_CHANNEL = 0x301,
    DRADEC_CHANNELMODE_4_0_CHANNEL = 0x400,
    DRADEC_CHANNELMODE_4_1_CHANNEL = 0x401,
    DRADEC_CHANNELMODE_5_0_CHANNEL = 0x500,
    DRADEC_CHANNELMODE_5_1_CHANNEL = 0x501,
    DRADEC_CHANNELMODE_6_0_CHANNEL = 0x600,
    DRADEC_CHANNELMODE_6_1_CHANNEL = 0x601,
    DRADEC_CHANNELMODE_7_0_CHANNEL = 0x700,
    DRADEC_CHANNELMODE_7_1_CHANNEL = 0x701,
    DRADEC_CHANNELMODE_8_0_CHANNEL = 0x800,
} DRACDEC_CHANNEL_MODE;

/**
* AC3 ES Information of channel modes를 정의한 구조체.
*/
typedef struct _DecAC3EsInfo
{
    unsigned int        EAC3;               ///< AC3 = 0x0, EAC3 = 0x1
    unsigned int        ATMOS;              ///< ATMOS
    unsigned int        num_of_channel;     ///< Input Channel
}DecAC3EsInfo;

/**
* AC4 ES Information of channel modes를 정의한 구조체.
*/
typedef struct _DecAC4EsInfo
{
    unsigned int        reserved0;          ///< Reserved
    unsigned int        ATMOS;              ///< ATMOS
    unsigned int        num_of_channel;     ///< Input Channel
}DecAC4EsInfo;

/**
* MAT ES Information of channel modes를 정의한 구조체.
*/
typedef struct _DecMATEsInfo
{
    unsigned int        DTHD;               ///< PCM = 0x0, Dolby TrueHD = 0x1
    unsigned int        ATMOS;              ///< ATMOS
    unsigned int        num_of_channel;     ///< Input Channel
}DecMATEsInfo;

/**
* MPEG ES Information of channel modes를 정의한 구조체.
*/
typedef struct _DecMPEGEsInfo
{
    unsigned int        layer;
}DecMPEGEsInfo;

/**
* HE-AAC ES Information of channel modes를 정의한 구조체.
*/
typedef struct _DecHEAACEsInfo
{
    unsigned int        version;            ///< AAC = 0x0 , HE-AACv1 = 0x1, HE-AACv2 = 0x2
    unsigned int        transmissionformat; ///< LOAS/LATM = 0x0 , ADTS = 0x1
    unsigned int        num_of_channel;     ///< Input Channel
}DecHEAACEsInfo;

/**
* DTSM6 ES Information of channel modes를 정의한 구조체.
*/
typedef struct _DecDTSM6EsInfo
{

    unsigned int        dts_type;           ///< DTS Type : 0 : DTS-CA, 1 : DTS-HD, 2 : LBR, 3 : DTS-CD
    unsigned int        es_format;          ///< Bitstream format : 0 : 16bit, 1 : 14bit
    unsigned int        es_fsize;           ///< Frame Size
}DecDTSM6EsInfo;

/**
* MPEG-H의 UI information event를 정의한 구조체.
*/
typedef struct _DecMPEGHUIInfo
{
    int					xmlsize;
} DecMPEGHUIInfo;

/**
* parameter information event를 정의한 구조체.
*/
typedef struct _DecEvtESDecInfoParam
{
    unsigned int        media_type;         ///< ADEC_MEDIA_TYPE
    unsigned int        avg_bit_rate;
    unsigned int        sample_rate;
    unsigned int        num_of_channel;     ///< Output Channel
    unsigned int        bit_per_sample;
    unsigned int        channel_mode;
    unsigned int        input_endian;
    unsigned int        input_signed;
    unsigned int        es_info[3];
}DecEvtESDecInfoParam;

/**
* Parameter information event를 정의한 구조체.
*/
typedef struct _DecEvtESExistInfoParam
{
    unsigned int        es_exist;
}DecEvtESExistInfoParam;

/**
* Error information event를 정의한 구조체.
*/
typedef struct _DecEvtDecErrorParam
{
    unsigned int        media_type;         ///< ADEC_MEDIA_TYPE
    unsigned int        error_type;         ///< 0 : non-fatal, 1 : fatal error, 2 : sampling rate changed
}DecEvtDecErrorParam;

/**
* Spdif type request event를 정의한 구조체.
*/
typedef struct _DecEvtReqSpdifType
{
    unsigned int        media_type;         ///< ADEC_MEDIA_TYPE
    unsigned int        spdif_type;         ///< 0 : PCM, 1 : ES
}DecEvtReqSpdifType;

/**
* Dec Index event를 정의한 구조체.
*/
typedef struct _DecEvtDecIndexParam
{
    unsigned int        index;              ///< Decoded Index
    unsigned int        timestamp;          ///< PTS
}DecEvtDecIndexParam;


#endif //__ADEC_IMC_CMD_H__
/** @} */
