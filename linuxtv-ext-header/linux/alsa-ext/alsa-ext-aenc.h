/******************************************************************************
 *   TV LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 *   Copyright(c) 2018 by LG Electronics Inc.
 *
 *   All rights reserved. No part of this work may be reproduced, stored in a
 *   retrieval system, or transmitted by any means without prior written
 *   permission of LG Electronics Inc.
 *****************************************************************************/

#ifndef _ALSA_EXT_AENC_H
#define _ALSA_EXT_AENC_H

#define AENC_BUF_SIZE_MAX (10 * 1024)

typedef struct {
    unsigned long long pts;                 // PTS
    unsigned char pData[AENC_BUF_SIZE_MAX]; // pointer to Audio Data
    unsigned int dataLen;                   // Audio Data Length
} aenc_data_t;

typedef enum {
    AENC_ENCODE_UNKNOWN = 0,
    AENC_ENCODE_MP3, /* Encode MP3 format */
    AENC_ENCODE_AAC,
    AENC_ENCODE_PCM
    /* Encode AAC format */ // default
} aenc_encoding_format_t;

typedef enum {
    AENC_BIT_UNKNOWN = 0,
    AENC_BIT_48K,
    AENC_BIT_56K,
    AENC_BIT_64K,
    AENC_BIT_80K,
    AENC_BIT_112K,
    AENC_BIT_128K, // default
    AENC_BIT_160K,
    AENC_BIT_192K,
    AENC_BIT_224K,
    AENC_BIT_256K,
    AENC_BIT_320K,
} aenc_bitrate_t;

/*
Aenc Info includes below three properties.
1.decoder index : represent adec id to connect AENC.
2.codec : represent encoding audio format.
  The value can be set based on aenc_encoding_format_t.
  LG will set it as AENC_ENCODE_AAC. Others is optional.
3.bitrate : represent encoding bitrate.
  The value can be set based on aenc_bitrate_t.
*/
#define AENC_INFO "Aenc Info"

/*
Setting Encoding volume level. dB based on the original decoder output.
data is unsigned 32bit and the meaning of each bytes below
1st : main volume , -127 ~ 30 dB
2nd : fine volumen , 1/16 db step , 0dB ~ 15/16 dB
3rd , 4th : reserved.
example : 0x7F000000 ( 0dB ) , 0x8F000000 (16dB)
*/
#define AENC_VOLUME "Aenc Volume"

#define AENC_PTS "Aenc PTS"

#endif
