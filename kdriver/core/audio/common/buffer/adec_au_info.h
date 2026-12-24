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

#ifndef _ADEC_AU_INFO_H_
#define _ADEC_AU_INFO_H_

typedef enum _AUDIO_DATA_TYPE_T
{
    AUDIO_DATA_TYPE_PCM,
    AUDIO_DATA_TYPE_ES,
    AUDIO_DATA_TYPE_META,
    AUDIO_DATA_TYPE_EVENT,
} AUDIO_DATA_TYPE_T;

typedef struct _ADEC_AU_INFO_T
{
    unsigned int size;
    unsigned int timestamp;
    unsigned long long timestamp64;
    unsigned int gstc;
    short index;

#define AUI_FLAG_ERROR          1
#define AUI_FLAG_MUTE           2       /* contains all zero data that have been generated internally */
#define AUI_FLAG_FADEOUT        4       /* contains fadeout data. maybe last data */
#define AUI_FLAG_DISCONTINUITY  8
#define AUI_FLAG_LAST_AU        16
    unsigned char flags;
    unsigned char acmod;
    unsigned int first_module_gstc;
    AUDIO_DATA_TYPE_T dataType;  // 0: PCM, 1: ES, 2: Metadata
}ADEC_AU_INFO_T;


#endif
