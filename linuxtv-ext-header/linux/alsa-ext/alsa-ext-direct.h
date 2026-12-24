/******************************************************************************
 *   TV LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 *   Copyright(c) 2018-2020 by LG Electronics Inc.
 *
 *   All rights reserved. No part of this work may be reproduced, stored in a
 *   retrieval system, or transmitted by any means without prior written
 *   permission of LG Electronics Inc.
 *****************************************************************************/

#ifndef _ALSA_EXT_DIRECT_H
#define _ALSA_EXT_DIRECT_H

/**
 * direct_src_codec_ext_type is codec for direct buffer
 */

typedef enum direct_src_codec_ext_type {
    DIRECT_CODEC_UNKNOWN, /**< it means unknown codec resource */
    DIRECT_CODEC_PCM,     /**< it means pcm codec resource */
    DIRECT_CODEC_AC3,     /**< it means ac3 codec resource */
    DIRECT_CODEC_AAC,     /**< it means aac codec resource */
    DIRECT_CODEC_DRA,     /**< it means dra codec resource */
    DIRECT_CODEC_MP3,     /**< it means mp3 codec resource */
    DIRECT_CODEC_WMA_PRO, /**< it means wma_pro codec resource */
    DIRECT_CODEC_DTS,     /**< it means dts codec resource */
    DIRECT_CODEC_VORBIS,  /**< it means vorbis codec resource */
    DIRECT_CODEC_AMR_WB,  /**< it means amr_wb codec resource */
    DIRECT_CODEC_AMR_NB,  /**< it means amr_nb codec resource */
    DIRECT_CODEC_ADPCM,   /**< it means adpcm codec resource */
    DIRECT_CODEC_RA8,     /**< it means ra8 codec resource */
    DIRECT_CODEC_FLAC,    /**< it means flac codec resource */
    DIRECT_CODEC_MAX,     /**< it means maximum codec resource */
} direct_src_codec_ext_type_t;

/**
 * @brief set codec information for direct play
 * @details
 * @li priority : 3
 *
 * Send the codec information on the Adec Port connected to the alsa device node
 * (8, 9) so that it can be decoded.
 *
 * @b Pseudocode
 * @code
 * direct_codec_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     // set codec information.
 *     adecport = ucontrol->value.integer.value[0];
 *     codecType = ucontrol->value.integer.value[1];
 *     samplingFreq = ucontrol->value.integer.value[2];
 *     numbOfChannel = ucontrol->value.integer.value[3];
 *     bitPerSample = ucontrol->value.integer.value[4];
 * }
 *
 *
 * direct_codec_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     // get codec informations status
 *     ucontrol->value.integer.value[0] = 0 ;
 *     ucontrol->value.integer.value[1] = codecType;
 *     ucontrol->value.integer.value[2] = samplingFreq;
 *     ucontrol->value.integer.value[3] = numbOfChannel;
 *     ucontrol->value.integer.value[4] = bitPerSample;
 *     ucontrol->value.integer.value[5] = 1 ;
 *     ucontrol->value.integer.value[6] = codecType;
 *     ucontrol->value.integer.value[7] = samplingFreq;
 *     ucontrol->value.integer.value[8] = numbOfChannel;
 *     ucontrol->value.integer.value[9] = bitPerSample;
 *     ucontrol->value.integer.value[10] = 2 ;
 *     ucontrol->value.integer.value[11] = codecType;
 *     ucontrol->value.integer.value[12] = samplingFreq;
 *     ucontrol->value.integer.value[13] = numbOfChannel;
 *     ucontrol->value.integer.value[14] = bitPerSample;
 *     ucontrol->value.integer.value[15] = 3 ;
 *     ucontrol->value.integer.value[16] = codecType;
 *     ucontrol->value.integer.value[17] = samplingFreq;
 *     ucontrol->value.integer.value[18] = numbOfChannel;
 *     ucontrol->value.integer.value[19] = bitPerSample;
 * }
 * @endcode
 *
 * @param[in] adecport int
 * @param[in] int(direct_src_codec_ext_type_t) codecType,
 * @param[in] samplingFreq int
 * @param[in] numbOfChannel int
 * @param[in] bitPerSample int
 *
 * @param[out] adec_port0_number int := 0(if port is smaller than adec number
 * of "Adec UserMaxCapacity", it should be 0xFF )
 * @param[out] codecType int (default:0)
 * @param[out] samplingFreq int (default:0)
 * @param[out] numbOfChannel int (default:0)
 * @param[out] bitPerSample int (default:0)
 * @param[out] adec_port1_number int := 1( same as adec port 0 )
 * @param[out] codecType int (default:0)
 * @param[out] samplingFreq int (default:0)
 * @param[out] numbOfChannel int (default:0)
 * @param[out] bitPerSample int (default:0)
 * @param[out] adec_port2_number int := 2( same as adec port 0 )
 * @param[out] codecType int (default:0)
 * @param[out] samplingFreq int (default:0)
 * @param[out] numbOfChannel int (default:0)
 * @param[out] bitPerSample int (default:0)
 * @param[out] adec_port3_number int := 3( same as adec port 0 )
 * @param[out] codecType int (default:0)
 * @param[out] samplingFreq int (default:0)
 * @param[out] numbOfChannel int (default:0)
 * @param[out] bitPerSample int (default:0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define DIRECT_CODEC "Direct Codec"

#endif
