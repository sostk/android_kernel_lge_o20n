/******************************************************************************
 *   TV LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 *   Copyright(c) 2018-2020 by LG Electronics Inc.
 *
 *   All rights reserved. No part of this work may be reproduced, stored in a
 *   retrieval system, or transmitted by any means without prior written
 *   permission of LG Electronics Inc.
 *****************************************************************************/

#ifndef _ALSA_EXT_COMMON_H
#define _ALSA_EXT_COMMON_H

#include <linux/linuxtv-ext-ver.h>

typedef int common_output_ext_type;

/**
 * @brief sound output type
 */
typedef int common_output_ext_type_t;

#define COMMON_NO_OUTPUT 0x0000 /**< it means no soundout resource */
#define COMMON_SPK 0x0001       /**< it means speaker resource */
#define COMMON_OPTIC 0x0002     /**< it means spdif resource */
#define COMMON_OPTIC_LG 0x0004  /**< it means LG spdif resource */
#define COMMON_BLUETOOTH 0x0008 /**< it means capture device works for BT */
#define COMMON_HP 0x0010        /**< it means headphone resource */
#define COMMON_ARC 0x0020       /**< it means audio return channel resource */
#define COMMON_WISA                                                            \
    0x0040 /**< it means wisa resource (PCM 2ch and 5.1ch)
                                  if chip does not support wisa, it should be works as COMMON_OPTIC(PCM)
                                  And capture device works for WISA. */
#define COMMON_SE_BT                                                           \
    0x0080 /**< it means se_bt resources. And caputre device works for SE_BT */
#define COMMON_CAPTURE                                                         \
    0x0100 /**< it means capture device works for Mobile Device */
#define COMMON_SE_ARC                                                          \
    0x0200 /**< it means se_arc resource where sound passes through sound engine to arc */
#define COMMON_SE_BT_SUR                                                       \
    0x0400 /**< it means se_bt_sur resources. And caputre device works for SE_BT_SUR */
#define COMMON_MAX_OUTPUT 0x0800 /**< it means max soundout resource */

/**
 * @brief input type for soundout
 */
typedef enum common_input_ext_type {
    COMMON_NO_INPUT     = 0x0000,
    COMMON_INPUT_ADEC   = 0x0001, /**< Input is Adec */
    COMMON_INPUT_AMIXER = 0x0010, /**< Input is Amixer */
} common_input_ext_type_t;

#endif