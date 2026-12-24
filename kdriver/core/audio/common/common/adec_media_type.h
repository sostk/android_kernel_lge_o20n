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

#ifndef __ADEC_MEDIA_TYPE_H__
#define __ADEC_MEDIA_TYPE_H__


typedef enum _ADEC_MEDIA_TYPE
{
    ADEC_MEDIA_UNKNOWN = 0,
    ADEC_MEDIA_PCM,
    ADEC_MEDIA_MS10_DDC,
    ADEC_MEDIA_MS10_DDT,
    ADEC_MEDIA_AC3 = ADEC_MEDIA_MS10_DDC,
    ADEC_MEDIA_AAC = ADEC_MEDIA_MS10_DDT,
    ADEC_MEDIA_DRA,
    ADEC_MEDIA_MP3,
    ADEC_MEDIA_MPEG_H,
    ADEC_MEDIA_AC4,
    ADEC_MEDIA_WMA_PRO,
    ADEC_MEDIA_DTS_M6,
    ADEC_MEDIA_OGG,
    ADEC_MEDIA_AMR_WB,
    ADEC_MEDIA_AMR_NB,
    ADEC_MEDIA_ADPCM,
    ADEC_MEDIA_RA8,
    ADEC_MEDIA_FLAC,
    ADEC_MEDIA_OPUS,
    ADEC_MEDIA_AACELD,
    ADEC_MEDIA_AAC_ENC,
    ADEC_MEDIA_AC3_ENC,
    ADEC_MEDIA_MP3_ENC,
    ADEC_MEDIA_DTS_ENC,
    ADEC_MEDIA_MAT,
    ADEC_MEDIA_MAX,
}ADEC_MEDIA_TYPE;

typedef enum _ADEC_SPDIF_TYPE
{
    ADEC_SPDIF_TYPE_PCM = 0,
    ADEC_SPDIF_TYPE_ES,
    ADEC_SPDIF_TYPE_DTSCD,
} ADEC_SPDIF_TYPE;

typedef struct _ADEC_MEDIA_INFO
{
    ADEC_MEDIA_TYPE     media_type;
    unsigned int        avg_bit_rate;
    unsigned int        sample_rate;
    unsigned int        num_of_channel;
    unsigned int        bit_per_sample;
}ADEC_MEDIA_INFO;

#endif
