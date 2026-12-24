/******************************************************************************
 *   TV LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 *   Copyright(c) 2018-2020 by LG Electronics Inc.
 *
 *   All rights reserved. No part of this work may be reproduced, stored in a
 *   retrieval system, or transmitted by any means without prior written
 *   permission of LG Electronics Inc.
 *****************************************************************************/

#ifndef _ALSA_EXT_SOUNDOUT_H
#define _ALSA_EXT_SOUNDOUT_H

#include <linux/alsa-ext/alsa-ext-common.h>

/**
 * @brief open sndout device
 * @li priority : 1
 *
 * It is used to open the specific output of the SoundOut module, and the output
 * is as follows.
 * @li COMMON_NO_OUTPUT = 0x0000
 * @li COMMON_SPK       = 0x0001
 * @li COMMON_OPTIC     = 0x0002
 * @li COMMON_OPTIC_LG  = 0x0004
 * @li COMMON_BLUETOOTH = 0x0008
 * @li COMMON_HP        = 0x0010
 * @li COMMON_ARC       = 0x0020
 * @li COMMON_WISA      = 0x0040
 * @li COMMON_SE_BT     = 0x0080
 * @li COMMON_CAPTURE   = 0x0100
 * @li COMMON_SE_ARC    = 0x0200
 * @li COMMON_SE_BT_SUR = 0x0400
 *
 * Open / Connect / Disconnect / Close, Open and Close are called with specific
 * output values. At this time, if it is open, it operates normally for an open
 * output device and returns an error return for an open output device. The
 * Output Device is generally capable of being opened together. (SPK + OPTIC)
 * And it should be displayed on same time with "OR" operation.. for example,
 * get "Sndout Open" value should be "3" if we open SPK and OPTIC.
 *
 * @rst
 * =========================== =============== ================
 * Call Function with Prameter Sndout Open Get Sndout Close Get
 * =========================== =============== ================
 * "Sndout Open"  1            1               0
 * "Sndout Open"  2            3               0
 * "Sndout Open"  4            7               0
 * "Sndout Close" 2            5               2
 * "Sndout Close" 1            4               1
 * "Sndout Close" 4            0               4
 * =========================== =============== ================
 * @endrst
 *
 * @b Pseudocode
 * @code
 * sndout_open_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     int value = ucontrol->value.integer.value[0];
 *     // Open Resource
 * }
 * sndout_open_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     // Get Opened Resource
 *     ucontrol->value.integer.value[0] = value;
 * }
 * @endcode
 *
 * @param[in] output common_output_ext_type_t
 * @param[out] all_opened_output common_output_ext_type_t This value should
 *             display (default:0) like OR function. for example, 1(SPK) and
 *             2(OPTIC) Enable, return value is should be 3(SPK | OPTIC).
 *             (default:0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define SNDOUT_OPEN "Sndout Open"

/**
 * @brief close sndout device
 * @li priority : 1
 *
 * It is used to close the specific output of the SoundOut module, and the
 * output is as follows.
 * @li COMMON_NO_OUTPUT = 0x0000
 * @li COMMON_SPK       = 0x0001
 * @li COMMON_OPTIC     = 0x0002
 * @li COMMON_OPTIC_LG  = 0x0004
 * @li COMMON_BLUETOOTH = 0x0008
 * @li COMMON_HP        = 0x0010
 * @li COMMON_ARC       = 0x0020
 * @li COMMON_WISA      = 0x0040
 * @li COMMON_SE_BT     = 0x0080
 * @li COMMON_CAPTURE   = 0x0100
 * @li COMMON_SE_ARC    = 0x0200
 * @li COMMON_SE_BT_SUR = 0x0400
 *
 * In case of SPDIF_ES, it plays the same role as SPDIF, and additional type is
 * added by request of specific Soc chip. Therefore, SPDIF_ES is also called at
 * the same time when SPDIF is called. Open / Connect / Disconnect / Close, Open
 * and Close are called with specific output values.
 *
 * @b Pseudocode
 * @code
 * sndout_close_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *      int value = ucontrol->value.integer.value[0];
 *      // Close Resource
 * }
 *
 * sndout_close_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *      // Get Closed Resource
 *      ucontrol->value.integer.value[0] = value;
 * }
 * @endcode
 *
 * @param[in] output common_output_ext_type_t
 * @param[out] common_output_ext_type_t closed_output. (default:0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define SNDOUT_CLOSE "Sndout Close"

/**
 * @brief connect sndout device with input
 * @li priority : 1
 *
 * It is used to connect the specific output of the SoundOut module. The current
 * resource is as follows.
 * @li COMMON_NO_OUTPUT = 0x0000
 * @li COMMON_SPK       = 0x0001
 * @li COMMON_OPTIC     = 0x0002
 * @li COMMON_OPTIC_LG  = 0x0004
 * @li COMMON_BLUETOOTH = 0x0008
 * @li COMMON_HP        = 0x0010
 * @li COMMON_ARC       = 0x0020
 * @li COMMON_WISA      = 0x0040
 * @li COMMON_SE_BT     = 0x0080
 * @li COMMON_CAPTURE   = 0x0100
 * @li COMMON_SE_ARC    = 0x0200
 * @li COMMON_SE_BT_SUR = 0x0400
 *
 * In case of SPDIF_ES, it plays the same role as SPDIF, and additional type is
 * added by request of specific Soc chip. So, SPDIF_ES is also called at the
 * same time when calling SPDIF SNDOUT_OPTIC If there is a connection, remove
 * the BarID. COMMON_OPTIC_LG_EXT_TYPE Sends a BarID to the
 * SNDOUT_SB_SetOpticalIDData call at connect time.
 *
 * Open / Connect / Disconnect / Close For example, if you connect to 8 input
 * modules and you break 7 input modules, As a result, it is connected to one
 * input module, so the sound should continue to be output.
 *
 * This first get parameters also displayed same way with "Sndout Open"
 * "connected_all_outputs" value should be displayed on same time with "OR"
 * operation.. for example, get "Sndout Connect" first value should be "3" if we
 * connect SPK and OPTIC with other inputs..
 *
 * @rst
 * ========================= ============ ================= ================= ============
 * Call Function with param  Sndout Open  Sndout Connect    Sndout Disconnect Sndout Close
 * ========================= ============ ================= ================= ============
 * "Sndout Open"       1     1            0,0,0,0,0,0,0,0,0 0,0,0             0
 * "Sndout Open"       2     3            0,0,0,0,0,0,0,0,0 0,0,0             0
 * "Sndout Connect"    1,1,0 3            1,1,0,0,0,0,0,0,0 0,0,0             0
 * "Sndout Connect"    1,1,1 3            1,1,1,1,0,0,0,0,0 0,0,0             0
 * "Sndout Connect"    2,1,0 3            3,1,0,1,1,1,0,0,0 0,0,0             0
 * "Sndout Connect"    2,1,1 3            3,1,1,1,0,1,1,1,0 0,0,0             0
 * "Sndout Close"      2     1            1,1,1,1,0,0,0,0,0 0,0,0             2
 * "Sndout Disconnect" 1,1,1 1            1,1,0,0,0,0,0,0,0 1,1,1             2
 * "Sndout Disconnect" 1,1,0 1            0,0,0,0,0,0,0,0,0 1,1,0             2
 * ========================= ============ ================= ================= ============
 * @endrst
 *
 * @b Pseudocode
 * @code
 * sndout_connect_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *      int output = ucontrol->value.integer.value[0];
 *      int input = ucontrol->value.integer.value[1];
 *      int port_number = ucontrol->value.integer.value[2];
 *      // Connect Resource
 * }
 * sndout_connect_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *      // Get Connected Resource Check details
 *      ucontrol->value.integer.value[0] = outputs;
 *      ucontrol->value.integer.value[1] = inputs;
 *      ucontrol->value.integer.value[2] = port_numbers;
 *      ucontrol->value.integer.value[3] = inputs;
 *      ucontrol->value.integer.value[4] = port_numbers;
 *      ucontrol->value.integer.value[5] = inputs;
 *      ucontrol->value.integer.value[6] = port_numbers;
 *      ucontrol->value.integer.value[7] = inputs;
 *      ucontrol->value.integer.value[8] = port_numbers;
 * }
 * @endcode
 *
 * @param[in]  common_output_ext_type_t output,
 * @param[in]  common_input_ext_type_t input,
 * @param[in]  int port_number,
 * @param[out]  common_output_ext_type_t connected_all_outputs, (default:0)
 * @param[out]  common_input_ext_type_t input0,  (default:0)
 * @param[out]  int port_number0 (default:0)
 * @param[out]  common_input_ext_type_t input1,  (default:0)
 * @param[out]  int port_number1 (default:0)
 * @param[out]  common_input_ext_type_t input2,  (default:0)
 * @param[out]  int port_number2 (default:0)
 * @param[out]  common_input_ext_type_t input3,  (default:0)
 * @param[out]  int port_number3 (default:0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define SNDOUT_CONNECT "Sndout Connect"

/**
 * @brief disconnect sndout device
 * @li priority : 1
 * SoundOut Used to disconnect a specific output of the module.
 * The current resources are:
 * @li COMMON_NO_OUTPUT = 0x0000
 * @li COMMON_SPK       = 0x0001
 * @li COMMON_OPTIC     = 0x0002
 * @li COMMON_OPTIC_LG  = 0x0004
 * @li COMMON_BLUETOOTH = 0x0008
 * @li COMMON_HP        = 0x0010
 * @li COMMON_ARC       = 0x0020
 * @li COMMON_WISA      = 0x0040
 * @li COMMON_SE_BT     = 0x0080
 * @li COMMON_CAPTURE   = 0x0100
 * @li COMMON_SE_ARC    = 0x0200
 * @li COMMON_SE_BT_SUR = 0x0400
 *
 *
 * In case of SPDIF_ES, it plays the same role as SPDIF, and additional type is
 * added by request of specific Soc chip. Therefore, SPDIF_ES is also called at
 * the same time when SPDIF is called.
 *
 * The input resource is equal to the value shown in COMMON_INPUT_ext_type_t.
 * COMMON_NO_INPUT_EXT_TYPE= 0x0000 COMMON_INPUT_ADEC_EXT_TYPE= 0x0001,
 * COMMON_INPUT_AMIXER_EXT_TYPE= 0x0002,
 *
 * Open / Connect / Disconnect / Close For example, if you connect to 8 input
 * modules and you break 7 input modules, As a result, it is connected to one
 * input module, so the sound should continue to be output. (Important: for
 * SNDOUT_SNDOUT_Disconnect (COMMON_SPK_EXT_TYPE, COMMON_INPUT_SE) When the
 * input resource is disconnected from ADEC0 to AMIX7, the same function and the
 * same value above are called 10 times. You must implement it without problems.
 *
 * In other words, connect SPK to SE_Connect / Disconnect and use SNDOUT_Connect
 * / Disconnect for the rest of the output) For example, if you connect ADEC0
 * and disconnect ADEC1, SNDOUT_Connect (COMMON_SPK_EXT_TYPE) and
 * SNDOUT_Disconnect (COMMON_SPK_EXT_TYPE) will be called sequentially, but
 * sound should come out because ADEC0 is connected.
 *
 * @b Pseudocode
 * @code
 * sndout_disconnect_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol) {
 *      int output= ucontrol->value.integer.value[0];
 *      int input= ucontrol->value.integer.value[1];
 *      int input_port= ucontrol->value.integer.value[2];
 *      // Disconnect Resource
 * }
 * sndout_disconnect_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *      // Get Disconnected Resource
 *      ucontrol->value.integer.value[0] = output;
 *      ucontrol->value.integer.value[1] = input;
 *      ucontrol->value.integer.value[2] = input_port;
 * }
 * @endcode
 *
 * @param[in]  common_output_ext_type_t output,
 * @param[in]  common_input_ext_type_t input,
 * @param[in]  int port_number,
 * @param[out]  common_output_ext_type_t disconnected_output, (default:0)
 * @param[out]  common_input_ext_type_t disconnected_input, (default:0)
 * @param[out]  int disconnected_port_number, (default:0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define SNDOUT_DISCONNECT "Sndout Disconnect"

/**
 * @brief put/get MainAudio Output
 * @li priority : 1
 *
 * If ADEC0 and ADEC1 are connected to SPDIF soundout, it is an API to set Main
 * ADEC to output SPDIF ES.
 *
 * If the setting by SNDOUT_SPDIF_SetOutputType is AUTO, the mixed ES should be
 * output if SPDIF is possible, and the ES of ADEC specified by
 * SNDOUT_SetMainDecoderOutput if impossible. When the setting by
 * SNDOUT_SPDIF_SetOutputType is PCM, the PCM mixed output of ADEC0 and ADEC1
 * should be output with SPDIF.
 *
 * @b Pseudocode
 * @code
 * sndout_mainaudio_output_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     int input_type= ucontrol->value.integer.value[0];
 *     int port_number= ucontrol->value.integer.value[1];
 *     // Set the Adec to Main Audio Output
 * }
 * sndout_mainaudio_output_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     // Get Main Audio Output Adec Index
 *     ucontrol->value.integer.value[0] = input_type;
 *     ucontrol->value.integer.value[1] = port_number;
 * }
 * @endcode
 *
 * @param[in]  common_input_ext_type_t input_type,
 * @param[in]  int port_number,
 * @param[out]  common_input_ext_type_t input_type, (default:0)
 * @param[out]  int port_number, (default:0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define SNDOUT_MAINAUDIO_OUTPUT "Sndout MainAudio Output"

/**
 * sndout_optic_mode_ext_type_t
 */
typedef enum sndout_optic_mode_ext_type {
    SNDOUT_OPTIC_NONE = 0, /**< NONE */
    SNDOUT_OPTIC_PCM  = 1, /**< OPTIC Out is PCM only */
    SNDOUT_OPTIC_AUTO =
        2, /**< SPDIF Out is re-encoding after Mixing(TTS or effect sound) and others CODEC is PCM */
    SNDOUT_OPTIC_AUTO_AAC =
        3, /**< SPDIF Out is re-encoding after Mixing(TTS or effect sound), HDMI / DTV input is AAC, GST input is AC3 and others CODEC is PCM */
    SNDOUT_OPTIC_HALF_AUTO =
        4, /**< SPDIF Out is re-encoding after Mixing(TTS or effect sound) and others CODEC is PCM */
    SNDOUT_OPTIC_HALF_AUTO_AAC =
        5, /**< SPDIF Out is re-encoding after Mixing(TTS or effect sound) and others CODEC is PCM */
    SNDOUT_OPTIC_FORCED_AC3_5_1 =
        6, /**< fix DD 5.1 always out to DD5.1 although there is no data */
    SNDOUT_OPTIC_BYPASS =
        7, /**< SPDIF Out is bypassing withtout Mixing (TTS or effect sound) to reduce audio delay. It follows in/output table and Other codes are PCM output and mixed */
    SNDOUT_OPTIC_BYPASS_AAC =
        8, /**< SPDIF Out is bypassing withtout Mixing (TTS or effect sound) to reduce audio delay It follows in/output table others CODEC is PCM */
} sndout_optic_mode_ext_type_t;

/**
 * sndout_arc_mode_ext_type_t
 */
typedef enum sndout_arc_mode_ext_type {
    SNDOUT_ARC_NONE = 0, /**< NONE */
    SNDOUT_ARC_PCM  = 1, /**< ARC Out is PCM only */
    SNDOUT_ARC_AUTO =
        2, /**< ARC Out is re-encoding after Mixing(TTS or effect sound)
                                            others CODEC is PCM*/
    SNDOUT_ARC_AUTO_AAC =
        3, /**< ARC Out is re-encoding after Mixing(TTS or effect sound)
                                            HDMI / DTV input is AAC
                                            GST input is AC3
                                            others CODEC is PCM*/
    SNDOUT_ARC_AUTO_EAC3 =
        4, /**< ARC Out is re-encoding after Mixing(TTS or effect sound) and others CODEC is PCM */
    SNDOUT_ARC_AUTO_EAC3_AAC =
        5, /**< ARC Out is re-encoding after Mixing(TTS or effect sound) and others CODEC is PCM */
    SNDOUT_ARC_HALF_AUTO =
        6, /**< ARC Out is re-encoding after Mixing(TTS or effect sound) and others CODEC is PCM */
    SNDOUT_ARC_HALF_AUTO_AAC =
        7, /**< ARC Out is re-encoding after Mixing(TTS or effect sound) and others CODEC is PCM */
    SNDOUT_ARC_HALF_AUTO_EAC3 =
        8, /**< ARC Out is re-encoding after Mixing(TTS or effect sound) and others CODEC is PCM */
    SNDOUT_ARC_HALF_AUTO_EAC3_AAC =
        9, /**< ARC Out is re-encoding after Mixing(TTS or effect sound) and others CODEC is PCM */
    SNDOUT_ARC_FORCED_AC3 =
        10, /**< fix DD 5.1 always out to DD 5.1 although there is no data */
    SNDOUT_ARC_FORCED_EAC3 =
        11, /**< fix DD 5.1 always out to DD 5.1 although there is no data */
    SNDOUT_ARC_BYPASS =
        12, /**< fix DDP 5.1 always out to DDP 5.1 although there is no data but if Atmos data come in, have to change to DDP+Atmos */
    SNDOUT_ARC_BYPASS_AAC =
        13, /**< ARC Out is bypassing withtout Mixing (TTS or effect sound) to reduce audio delay. it follows in/output table and others CODEC is PCM */
    SNDOUT_ARC_BYPASS_EAC3 =
        14, /**< ARC Out is bypassing withtout Mixing (TTS or effect sound) to reduce audio delay. it follows in/output table and others CODEC is PCM */
    SNDOUT_ARC_BYPASS_EAC3_AAC =
        15, /**< ARC Out is bypassing withtout Mixing (TTS or effect sound) to reduce audio delay. it follows in/output table and others CODEC is PCM */
    SNDOUT_ARC_BYPASS_EAC3_MPEG4_AAC =
        16, /**< ARC Out is bypassing withtout Mixing (TTS or effect sound) to reduce audio delay. it follows in/output table and others CODEC is PCM. Support MPEG4 AAC(include LOAS & LATM) */
} sndout_arc_mode_ext_type_t;

/**
 * @brief put/get Spdif OutputType
 * @li priority : 3
 *
 * Set output type of SPDIF(IEC958) for optical sound output| When input codec
 * is PCM, sound data path is decoder path.
 *
 * If sound mode is "AUTO" and input codec is the one that AVR device can
 * decode, sound output formot is same as input codec If sound mode is "AUTO"
 * and input codec is the one that AVR device cannot decode, sound output format
 * is set based on in/out table If sound mode is "SNDOUT_ARC_AUTO_AAC" and media
 * AAC file plays, sound output is set as AC3  The main purpose of
 * "SNDOUT_SPDIF_BYPASS" and "SNDOUT_SPDIF_BYPASS_AAC" mode is to reduce an
 * audio delay. (BSP should use minimum delay path)
 *
 * @b Pseudocode
 * @code
 * sndout_spdif_outputtype_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *      sndout_optic_mode_ext_type_t optic_output_type = ucontrol->value.integer.value[0];
 *      sndout_arc_mode_ext_type_t arc_output_type = ucontrol->value.integer.value[1];
 *      // Set the Output type for optic and ARC
 * }
 * sndout_spdif_outputtype_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *      // Get the Output type for optic and ARC
 *      ucontrol->value.integer.value[0] = optic_output_type;
 *      ucontrol->value.integer.value[1] = arc_output_type;
 * }
 * @endcode
 *
 * @param[in]  sndout_optic_mode_t optic_type,
 * @param[in]  sndout_arc_mode_t arc_type,
 * @param[out]  sndout_optic_mode_t optic_type, (default:0)
 * @param[out]  sndout_arc_mode_t arc_type, (default:0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define SNDOUT_SPDIF_OUTPUTTYPE "Sndout Spdif OutputType"

/**
 * sndout_optic_copyprotection_ext_type_t
 */
typedef enum sndout_optic_copyprotection_ext_type {
    SNDOUT_OPTIC_COPY_UNKNOWN = 0x00, /**< UNKNOWN */
    SNDOUT_OPTIC_COPY_FREE    = 0x01, /**< cp-bit : 1, L-bit : 0 */
    SNDOUT_OPTIC_COPY_NO_MORE = 0x02, /**< cp-bit : 0, L-bit : 1 */
    SNDOUT_OPTIC_COPY_ONCE    = 0x04, /**< cp-bit : 0, L-bit : 0 */
    SNDOUT_OPTIC_COPY_NEVER   = 0x08, /**< cp-bit : 0, L-bit : 1 */
} sndout_optic_copyprotection_ext_type_t;

/**
 * sndout_arc_copyprotection_ext_type_t
 */
typedef enum sndout_arc_copyprotection_ext_type {
    SNDOUT_ARC_COPY_UNKNOWN = 0x00, /**< UNKNOWN */
    SNDOUT_ARC_COPY_FREE    = 0x01, /**< cp-bit : 1, L-bit : 0 */
    SNDOUT_ARC_COPY_NO_MORE = 0x02, /**< cp-bit : 0, L-bit : 1 */
    SNDOUT_ARC_COPY_ONCE    = 0x04, /**< cp-bit : 0, L-bit : 0 */
    SNDOUT_ARC_COPY_NEVER   = 0x08, /**< cp-bit : 0, L-bit : 1 */
} sndout_arc_copyprotection_ext_type_t;

/**
 * @brief put/get Spdif copy protection type
 * @li priority : 3
 *
 * It refers to all output in SPDIF (OPTIC & ARC) format and installs copy
 * protection information in CSD (Channel Status Data) area of SPDIF.
 *
 * @b Pseudocode
 * @code
 * sndout_copy_protection_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *      sndout_optic_copyprotection_ext_type_t optic_category_code = ucontrol->value.integer.value[0];
 *      sndout_arc_copyprotection_ext_type_t arc_category_code = ucontrol->value.integer.value[1];
 *      // Set the Copy Protection for optic and ARC
 * }
 * sndout_copy_protection_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *      // Get the Copy Protection for optic and ARC
 *      ucontrol->value.integer.value[0] = optic_category_code;
 *      ucontrol->value.integer.value[1] = arc_category_code;
 * }
 * @endcode
 *
 * @param[in]  sndout_optic_copyprotection_t optic_copyprotection,
 * @param[in]  sndout_arc_copyprotection_t arc_copyprotection,
 * @param[out]  sndout_optic_copyprotection_t optic_copyprotection, (default: 0)
 * @param[out]  sndout_arc_copyprotection_t arc_copyprotection, (default: 0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define SNDOUT_SPDIF_COPYPROTECTIONINFO "Sndout Spdif CopyProtectionInfo"

/**
 * @brief put/get Spdif category
 * @li priority : 3
 *
 * Function to set Category bit in CSD (Channel Status Data) area of SPDIF
 * (Optic & ARC) output.
 *
 * @b Pseudocode
 * @code
 * sndout_category_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *      int optic_category_code = ucontrol->value.integer.value[0];
 *      int arc_category_code = ucontrol->value.integer.value[1];
 *      // Set the Output type for optic and ARC
 * }
 * sndout_category_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *      // Get the Output type for optic and ARC
 *      ucontrol->value.integer.value[0] = optic_category_code;
 *      ucontrol->value.integer.value[1] = arc_category_code;
 * }
 * @endcode
 *
 * @param[in]  int optic_category,
 * @param[in]  int arc_category,
 * @param[out]  int optic_category, (default: 0)
 * @param[out]  int arc_category, (default: 0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define SNDOUT_SPDIF_CATERGORYCODE "Sndout Spdif CategoryCode"

/**
 * @brief put/get Optic Light OnOff
 * @li priority : 3
 *
 * Function to turn on / off red light of optical output terminal of SPDIF
 * output SetLightOnOff When the red light of the optical output terminal is
 * turned off by Off, the initial value of Mute / Power bit of CSD command used
 * for LG sound sync should be changed to off / on respectively.
 *
 * @b Pseudocode
 * @code
 * sndout_optic_light_output_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *      int light_onoff = ucontrol->value.integer.value[0];
 *       // Set the light on or off
 * }
 * sndout_optic_light_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *      // Get the optic light status
 *      ucontrol->value.integer.value[0] = light_onoff ;
 * }
 * @endcode
 *
 * @param[in]  int light_onoff,
 * @param[out]  int light_onoff, (default: 0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define SNDOUT_OPTIC_LIGHTONOFF "Sndout Optic LightOnOff"

/**
 * @brief put/get ARC OnOff
 * @li priority : 3
 *
 * The function of loading the audio signal of TV to external equipment through
 * HDMI input port is called ARC, It performs on / off operation of ARC. So If
 * "Sndout ARC OnOff" 1, ARC should be unmute physically and audio should be
 * come out. And If "Sndout ARC OnOff" 0, ARC should be mute physically and
 * audio should be muted. Speech data can be exported to SPDIF in unMute state.
 *
 * As the ARC port is fixed, Port information is not transmitted.
 *
 * @b Pseudocode
 * @code
 * sndout_arc_onoff_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *      int light_onoff = ucontrol->value.integer.value[0];
 *      // Set arc on off
 * }
 * sndout_arc_onoff_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *      // Get arc on off status
 *      ucontrol->value.integer.value[0] = light_onoff ;
 * }
 * @endcode
 *
 * @param[in]  int arc_onoff, arc on(1)/off(0) physically ( if on, audio should be come out )
 * @param[out]  int arc_onoff,(default: 0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define SNDOUT_ARC_ONOFF "Sndout ARC OnOff"

/**
 * @brief put/get Sndout Command
 * @li priority 3
 *
 * LG SoundBar It is a function to control Volume, Mute, Power on / off between
 * Optical output device and LG TV. CSD specific area of SPDIF must be modified
 * for functional operation. And this function should be working while Sndout
 * COMMON_OPTIC_LG opened.
 *
 * AP will send mute and power on/off command to a driver through bMuteOnOff and
 * bPowerOnOff boolean data. And ALSA driver should send a specific \<LG optical
 * HEX data\> to LG sound bar through a spdif output.
 * | ALSA param  | val | LG optical HEX data |
 * | bMuteOnOff  |  0  | 0                   |
 * | bMuteOnOff  |  1  | 1                   |
 * | bPowerOnOff |  0  | 0xA1 (power off)    |
 * | bPowerOnOff |  1  | 0x00 (power on)     |
 *
 * @b Pseudocode
 * @code
 * sndout_optic_lg_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     UINT8 barID = ucontrol->value.integer.value[0];
 *     UINT8 volume = ucontrol->value.integer.value[1];
 *     UINT8 bMuteOnOff= ucontrol->value.integer.value[2];
 *     UINT8 bPowerOnOff= ucontrol->value.integer.value[2];
 *     // Send optic command
 * }
 * sndout_optic_lg_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     // Get optic command status
 *     ucontrol->value.integer.value[0] = barID ;
 *     ucontrol->value.integer.value[1] = volume ;
 *     ucontrol->value.integer.value[2] = bMuteOnOff;
 *     ucontrol->value.integer.value[3] = bPowerOnOff;
 *     ucontrol->value.integer.value[4] = checksum;
 * }
 * @endcode
 *
 * @param[in]  int barID, 0xF048A6. if it want to SPDIF out with soundEngine on
 * LG SoundBar. 0xF048AB
 * @param[in]  int volume,  0 ~ 100 (7th bit : mute(1), un-mute(0), 6~0th bit :
 * OSD volume)
 * @param[in]  int bMuteOnOff, mute on/off
 * @param[in]  int bPowerOnOff, power on/off
 * @param[out]  int barID, 0xF048A6. if it want to SPDIF out with soundEngine on
 * LG SoundBar. 0xF048AB (default: 0)
 * @param[out]  int volume, 0 ~ 100 (7th bit : mute(1), un-mute(0), 6~0th bit :
 * OSD volume) (default: 0)
 * @param[out]  int bMuteOnOff, mute on/off (default: 0)
 * @param[out]  int bPowerOnOff, power on/off (default: 0)
 * @param[out]  int checksum, checksum (default: 0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define SNDOUT_OPTIC_LG "Sndout Optic LG"

/**
 * sndout_spk_output_ext_type_t
 */
typedef enum sndout_spk_output_ext_type {
    SNDOUT_SPK_OUTPUT_UNKNOWN =
        0x00, /**< Speaker output channel number is unknown */
    SNDOUT_SPK_OUTPUT_2CHANNEL =
        0x01, /**< Speaker output channel number is two */
    SNDOUT_SPK_OUTPUT_4CHANNEL =
        0x02, /**< Speaker output channel number is four */
} sndout_spk_output_ext_type_t;

/**
 * @brief I2S Output Channel number for 2 or 4 multi-channal
 * @li priority 3
 *
 * Sets the speaker channel number to be used in the system. The LG TV MW
 * transmits the speaker channel number required by the system through this
 * function. The driver completes the setting according to the input value. If
 * the requested value can not be performed due to insufficient capability of
 * the driver, it returns NOT_OK. Currently, LG TV MW selects 1, 2, or 4 as the
 * speaker channel number according to the requirements.
 *
 * @b Pseudocode
 * @code
 * sndout_spk_output_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *      int spk_output_number = ucontrol->value.integer.value[0];
 *      // Set spk output number
 * }
 * sndout_spk_output_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *      // Get spk output number
 *      ucontrol->value.integer.value[0] = spk_output_number;
 * }
 * @endcode
 *
 * @param[in]  sndout_spk_output_ext_type_t spk_output_number, set channel number
 * @param[out]  sndout_spk_output_ext_type_t spk_output_number, get channel number (default: 0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define SNDOUT_SPK_OUTPUT "Sndout Spk Output"

/**
 * @brief if it's value is on(true), get NULL audio data from alsa capture
 * @li priority 3
 *
 * If Capture service want to disable capture, this function will called on
 * "hw:0,10". Then driver will upload NULL(0) audio data to APP for all ALSA
 * capture API's use cases. But PCM device for AENC("hw:0,11") will not affected
 * for this function.
 *
 * @b Pseudocode
 * @code
 * sndout_capture_disable_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     int capture_disable = ucontrol->value.integer.value[0];
 *     // Set capture disable on/off
 * }
 * sndout_capture_disable_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     // Get capture disable on/off
 *     ucontrol->value.integer.value[0] = capture_disable;
 * }
 * @endcode
 *
 * @param[in]  int capture_disable_onoff
 * @param[out]  int capture_disable_onoff (default: 0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define SNDOUT_CAPTURE_DISABLE "Sndout Capture Disable"

/**
 * @brief get inputTimeClock and inputBitrate for calculate Resampling value
 *        This function working with Sndout Open "COMMON_WISA"
 * @li priority 4
 *
 * Basically, this function is to calculate the data input speed of the input
 * source. When two different types of devices are connected and data is
 * exchanged, there is a performance difference between the two clocks, so the
 * speed can not be exactly the same. This function gets the clock information
 * used by the input source so that it can be used to find out how much
 * difference between the speed the TV calculates and the speed the input device
 * calculates. To calculate the time value based on the clock of the input
 * source, we need the following two data.
 * 1. clock count of input source
 * 2. The clock rate of the input source In the user service, this function is
 *    called periodically, the count increment for a specific time interval is
 *    obtained, and then the time value is calculated by dividing by the bit
 *    rate.
 *
 * this API should work for DTV / HDMI case.
 *
 * In the DTV path, the system decoder continuously receives the PCR data from
 * the broadcast signal and updates gstc. gstc continues to increase with the
 * passage of time and PCR recovery operation. And it is the same concept as the
 * clock counter to get through the API on the DTV path. The increasing rate of
 * PCR data is 90Khz, which is equivalent to the clock rate to be obtained
 * through the API in the DTV path.
 *
 * The HDMI path may require different implementation depending on the platform.
 * If there is a structure for receiving the clock signal of the HDMI input to
 * the platform on which the API is to be implemented, the same can be applied
 * as described above. If not, another alternative should be used. For example,
 * assuming that there is an interrupt generation structure for processing input
 * audio data, a register for counting the interrupt occurrence is created and
 * assigned to the clock count. You can also use this method to calculate the
 * frequency of interrupt occurrence and assign it to the clock rate value.
 *
 * If there is a more efficient method than the example, it can be used after
 * verification.
 *
 * the API will be used int the user service as follow.
 * 1. 1st input_count_get, get ClockCount1, ClockRate1
 * 2. 2nd input_count_get, get ClockCount2, ClockRate2
 * 3. expect ClockRate1 = ClockRate2 = 90000
 * 4. t_in = (ClockCount2 - ClockCount1)*1000/ClockRate2 (in ms)
 * 5. t_self = (t2 - t1) (in ms)
 * 6. value to call reasmpler = 48000 * t_self / t_in
 *
 * @b Pseudocode
 * @code
 * sndout_capture_input_count_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     // Get TimeCount and Time Base
 *     ucontrol->value.integer.value[0] = ClockCount;
 *     ucontrol->value.integer.value[1] = ClockRate;
 * }
 * @endcode
 *
 * @param[in]  int outputWisaFreq, change Sampling rate on runtime for WISA
 * @param[out]  int outputWisaFreq, return setted frequency value (default: 0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define SNDOUT_CAPTURE_INPUT_TIMECLOCK "Sndout Capture Input TimeClock"

/**
 * @brief set Resampling frequency on runtime for WISA.
 *        This function working with Sndout Open "COMMON_WISA"
 * @li priority 4
 *
 * Basically, this function is used to fine tune the sample rate of the PCM
 * audio data provided by the TV's audio driver.
 *
 * When two devices are connected and data is exchanged, the client synchronizes
 * to the clock speed of the host to exchange data.
 *
 * When three devices are connected and data is exchanged, device2 is
 * synchronized to device1 and device3 is synchronized to device2, which causes
 * a problem in the overall data flow. (For example, "Blu-Ray player - TV -
 * external speaker" is connected and sound is output)
 *
 * Therefore, it is aimed to overcome the speed difference between device1 and
 * device2 sync speed and device2 and device3 sync speed by finely adjusting
 * data feeding speed by resampling device2 audio data.
 *
 * @b Pseudocode
 * @code
 * sndout_capture_output_resampling_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     int outputFreq= ucontrol->value.integer.value[0];
 *     // Set resampling value
 * }
 * sndout_capture_output_resampling_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     // Get resampling value
 *     ucontrol->value.integer.value[0] = outputFreq;
 * }
 * @endcode
 *
 * @param[in]  int outputWisaFreq, change Sampling rate on runtime for WISA
 * @param[out]  int outputWisaFreq, return setted frequency value (default: 0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define SNDOUT_CAPTURE_OUTPUT_RESAMPLING "Sndout Capture Output Resampling"

/**
 * @brief put/get EARC OnOff
 * @li priority 4
 *
 * The function of loading the audio signal of TV to external equipment through
 * HDMI input port is called eARC, It performs on / off operation of eARC. When
 * eARC is on, driver should audio out as eARC Differential Mode Audio Channel
 * which is defined in HDMISpecification 2.1 - 9.5.2. Even though ARC is on, if
 * eARC is on, audio out should be eARC. So If "Sndout EARC OnOff" 1, ARC should
 * be unmute physically and audio should be come out. And If "Sndout EARC OnOff"
 * 0, ARC should be mute physically and audio should be muted. Speech data can
 * be exported to SPDIF in unMute state.
 *
 * As the eARC port is fixed and same with ARC, Port information is not
 * transmitted.
 *
 * @b Pseudocode
 * @code
 * sndout_earc_onoff_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *      int earc_onoff = ucontrol->value.integer.value[0];
 *      // Set earc on off
 * }
 * sndout_earc_onoff_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *      // Get earc on off status
 *      ucontrol->value.integer.value[0] = earc_onoff ;
 * }
 * @endcode
 *
 * @param[in]  int earc_onoff, earc on(1)/off(0) physically ( if on, audio should be come out )
 * @param[out]  int earc_onoff, (default: 0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define SNDOUT_EARC_ONOFF "Sndout EARC OnOff"

/**
 * sndout_earc_output_set_type_t
 */
typedef enum sndout_earc_output_set_type {
    SNDOUT_EARC_OUTPUT_SET_NONE = 0,
    SNDOUT_EARC_OUTPUT_SET_ORG  = 1,
    SNDOUT_EARC_OUTPUT_SET_USE  = 2,
} sndout_earc_output_set_type_t;

/**
 * sndout_earc_output_codec_type_t
 */
typedef enum sndout_earc_output_codec_type {
    SNDOUT_EARC_CODEC_PCM       = 1, /**< EARC Out type is PCM */
    SNDOUT_EARC_CODEC_AC3       = 2, /**< EARC Out type is AC3 */
    SNDOUT_EARC_CODEC_AAC       = 3, /**< EARC Out type is AAC */
    SNDOUT_EARC_CODEC_DTS       = 4, /**< EARC Out type is DTS */
    SNDOUT_EARC_CODEC_EAC3      = 5, /**< EARC Out type is EAC3 */
    SNDOUT_EARC_CODEC_TRUEHD    = 6, /**< EARC Out type is TRUEHD */
    SNDOUT_EARC_CODEC_MAT2PCM   = 7, /**< EARC Out type is MAT2PCM */
    SNDOUT_EARC_CODEC_DTSHD     = 8, /**< EARC Out type is DTSHD */
    SNDOUT_EARC_CODEC_MPEG4_AAC = 9, /**< EARC Out type is MPEG4 AAC(include LOAS & LATM) */
} sndout_earc_output_codec_type_t;

/**
 * sndout_earc_output_channel_num_t
 */
typedef enum sndout_earc_output_channel_num {
    SNDOUT_EARC_CHNUM_NONE =
        0,                        /**< Maximum number of channel that can be output on Device considering Input audio */
    SNDOUT_EARC_CHNUM_MONO   = 1, /**< Mono */
    SNDOUT_EARC_CHNUM_STEREO = 2, /**< 2ch stereo */
    SNDOUT_EARC_CHNUM_3      = 3, /**< 3ch */
    SNDOUT_EARC_CHNUM_4      = 4, /**< 4ch */
    SNDOUT_EARC_CHNUM_5      = 5, /**< 5ch */
    SNDOUT_EARC_CHNUM_6      = 6, /**< 6ch */
    SNDOUT_EARC_CHNUM_7      = 7, /**< 7ch */
    SNDOUT_EARC_CHNUM_8      = 8, /**< 8ch */
} sndout_earc_output_channel_num_t;

/**
 * sndout_earc_output_sample_rate_t
 */
typedef enum sndout_earc_output_sample_rate {
    SNDOUT_EARC_SAMPLERATE_NONE =
        0, /**< Maximum sample rate that can be output on Device considering Input audio */
    SNDOUT_EARC_SAMPLERATE_32    = 32000,  /**< 32kHz */
    SNDOUT_EARC_SAMPLERATE_44_1  = 44100,  /**< 44.1kHz */
    SNDOUT_EARC_SAMPLERATE_48    = 48000,  /**< 48kHz */
    SNDOUT_EARC_SAMPLERATE_88_2  = 88200,  /**< 88.2kHz */
    SNDOUT_EARC_SAMPLERATE_96    = 96000,  /**< 96kHz */
    SNDOUT_EARC_SAMPLERATE_176_4 = 176400, /**< 176kHz */
    SNDOUT_EARC_SAMPLERATE_192   = 192000, /**< 192kHz */
} sndout_earc_output_sample_rate_t;

/**
 * sndout_earc_output_mix_option_t
 */
typedef enum sndout_earc_output_mix_option {
    SNDOUT_EARC_MIXOPTION_NONE =
        0, /**< Only output main audio without mixing any audio */
    SNDOUT_EARC_MIXOPTION_ALL =
        1, /**< mix main audio and others. When mixing audio, if the output is possible with defined output codec, output to PCM.*/
} sndout_earc_output_mix_option_t;

/**
 * @brief put/get EARC Outputtype
 * @li priority 4
 *
 * Sndout_earc_output_set_type_t tells you how to apply the output type
 * parameter. The default setting value is SNDOUT_EARC_OUTPUT_SET_NONE.
 *
 *  - SNDOUT_EARC_OUTPUT_SET_NONE:
 *      - Output the same as the ARC output set by "Sendout Spdif OutputType".
 *      - Ignore entered parameters (codec type, number of changel, sampling
 *        rate and mix option)
 *  - SNDOUT_EARC_OUTPUT_SET_ORG:
 *      - Output with the same type as the input Audio type
 *      - Number of channel, sampling rate ignores settings and apply mix option
 *  - SNDOUT_EARC_OUTPUT_SET_USE:
 *      - Apply the set parameters (codec type, number of channel, sampling rate
 *        and mix option).
 *      - If the input audio type is changed during the eARC output, the output
 *        is discontinued and the output is output after the output is set after
 *        waiting for the "Sndout EARC OutputType" call. The output codec type
 *        is set codec type. The default setting is SNDOUT_EARC_CODECH_PCM.
 *
 * Sndout_earc_output_channel_num_t sets output number of channel. The default
 * setting value is SNDOUT_EARC_CHNUM_NONE.
 *
 * Sndout_earc_output_sample_rate_t sets the output sampling rate. The default
 * setting value is SNDOUT_EARC_SAMPLERATE_48.
 *
 * Sndout_earc_output_mix_option_t sets the mix option. The default setting is
 * SNDOUT_EARC_MIXOPTION_NONE.
 *
 * If LG MW requests settings that Driver can not perform, the driver outputs
 * the audio to the default.
 *
 * @b Pseudocode
 * @code
 * sndout_earc_outputtype_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 * sndout_earc_output_set_type set_type = ucontrol->value.integer.value[0];
 * sndout_earc_output_codec_type_t codec_type = ucontrol->value.integer.value[1];
 * sndout_earc_output_channel_num_t channel_num = ucontrol->value.integer.value[2];
 * sndout_earc_output_sample_rate_t sample_rate = ucontrol->value.integer.value[3];
 * sndout_earc_output_mix_option_t mix_option = ucontrol->value.integer.value[4];
 * // Set the Output type for eARC
 * }
 * sndout_earc_outputtype_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 * // Get the Output type for eARC
 * ucontrol->value.integer.value[0] = set_type;
 * ucontrol->value.integer.value[1] = codec_type;
 * ucontrol->value.integer.value[2] = channel_num;
 * ucontrol->value.integer.value[3] = sample_rate;
 * ucontrol->value.integer.value[4] = mix_option;
 * }
 * @endcode
 *
 * @param[in]  sndout_earc_output_set_type
 * @param[in]  sndout_earc_output_codec_type_t codec_type,
 * @param[in]  sndout_earc_output_channel_num_t channel_num,
 * @param[in]  sndout_earc_output_sample_rate_t sample_rate,
 * @param[in]  sndout_earc_output_mix_option_t mix_option,
 * @param[out]  sndout_earc_output_set_type (default: 0)
 * @param[out]  sndout_earc_output_codec_type_t codec_type, (default: 0)
 * @param[out]  sndout_earc_output_channel_num_t channel_num, (default: 0)
 * @param[out]  sndout_earc_output_sample_rate_t sample_rate, (default: 0)
 * @param[out]  sndout_earc_output_mix_option_t mix_option, (default: 0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define SNDOUT_EARC_OUTPUT_TYPE "Sndout EARC Outputtype"

/**
 * @brief put/get eAC3 ATMOS Encode OnOff
 * @li priority 3
 *
 * If on, driver should encode atmos for eARC/ARC out.
 * And if off, driver should not encode atmos for eARC/ARC out.
 *
 * @param[in] int eac3_atmos_encode_onoff, eac3_atmos_encode on(1)/off(0)
 * physically
 * @param[out] int eac3_atmos_encode_onof, default_get 1
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define SNDOUT_EAC3_ATMOS_ENCODE_ONOFF "Sndout eAC3 ATMOS Encode OnOff"

#endif
