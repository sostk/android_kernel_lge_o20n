/******************************************************************************
 *   TV LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 *   Copyright(c) 2018-2020 by LG Electronics Inc.
 *
 *   All rights reserved. No part of this work may be reproduced, stored in a
 *   retrieval system, or transmitted by any means without prior written
 *   permission of LG Electronics Inc.
 *****************************************************************************/

#ifndef _ALSA_EXT_MUTE_H
#define _ALSA_EXT_MUTE_H

#include <linux/alsa-ext/alsa-ext-common.h>

/**
 * @brief mute value for input.
 * @li priority : 3
 *
 * Function for Mute Input Resource In the case of ADEC or AMIXER, each port
 * number exists. When the specific ADEC is opened and the state where the Mute
 * can be set, Get "Mute Input" will show the port number of the specific ADEC
 * and indicate Default Mute Status. If Mute is operated via put, it should be
 * able to check whether the corresponding Mute has been operated normally via
 * Get.
 *
 * @b Pseudocode
 * @code
 * mute_input_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     input_type = ucontrol->value.integer.value[0];
 *     input_port_num = ucontrol->value.integer.value[1];
 *     mute_status = ucontrol->value.integer.value[2];
 *     // set mute
 * }
 *
 * mute_input_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     // get mute status
 *     ucontrol->value.integer.value[0] = 0 ; // := 0
 *     ucontrol->value.integer.value[1] = adec0_mute_status;
 *     ucontrol->value.integer.value[2] = 1 ; // := 1
 *     ucontrol->value.integer.value[3] = adec1_mute_status;
 *     ucontrol->value.integer.value[4] = 2 ; // := 2
 *     ucontrol->value.integer.value[5] = adec2_mute_status;
 *     ucontrol->value.integer.value[6] = 3 ; // := 3
 *     ucontrol->value.integer.value[7] = adec3_mute_status;
 *     ucontrol->value.integer.value[8] = 0; // := 0
 *     ucontrol->value.integer.value[9] = amixer0_mute_status;
 *     ucontrol->value.integer.value[10] = 1; // := 1
 *     ucontrol->value.integer.value[11] = amixer1_mute_status;
 *     ucontrol->value.integer.value[11] = 2; // := 2
 *     ucontrol->value.integer.value[12] = amixer2_mute_status;
 *     ucontrol->value.integer.value[13] = 3; // := 3
 *     ucontrol->value.integer.value[14] = amixer3_mute_status;
 *     ucontrol->value.integer.value[15] = 4; // := 4
 *     ucontrol->value.integer.value[16] = amixer4_mute_status;
 *     ucontrol->value.integer.value[17] = 5; // := 5
 *     ucontrol->value.integer.value[18] = amixer5_mute_status;
 *     ucontrol->value.integer.value[19] = 6; // := 6
 *     ucontrol->value.integer.value[20] = amixer6_mute_status;
 *     ucontrol->value.integer.value[21] = 7; // := 7
 *     ucontrol->value.integer.value[22] = amixer7_mute_status;
 * }
 * @endcode
 *
 * @param[in] input_type common_input_ext_type_t
 * @param[in] port_index int
 * @param[in] input_mute int
 *
 * @param[out] adec_port0_number int := 0(if port is smaller than adec number of
 * "Adec UserMaxCapacity", it should be 0xFF )
 * @param[out] mute_status int (default:0)
 * @param[out] adec_port1_number int := 1( same as adec_port0_number )
 * @param[out] mute_status int (default:0)
 * @param[out] adec_port2_number int := 2( same as adec_port0_number )
 * @param[out] mute_status int (default:0)
 * @param[out] adec_port3_number int := 3( same as adec_port0_number )
 * @param[out] mute_status int (default:0)
 * @param[out] amixer0_port_index int := 0(if port is smaller than amixer number
 * of "Adec UserMaxCapacity", it should be 0xFF )
 * @param[out] mute_status int (default:0)
 * @param[out] amixer1_port_index int := 1( same as amixer0_port_index )
 * @param[out] mute_status int (default:0)
 * @param[out] amixer2_port_index int := 2( same as amixer0_port_index )
 * @param[out] mute_status int (default:0)
 * @param[out] amixer3_port_index int := 3( same as amixer0_port_index )
 * @param[out] mute_status int (default:0)
 * @param[out] amixer4_port_index int := 4( same as amixer0_port_index )
 * @param[out] mute_status int (default:0)
 * @param[out] amixer5_port_index int := 5( same as amixer0_port_index )
 * @param[out] mute_status int (default:0)
 * @param[out] amixer6_port_index int := 6( same as amixer0_port_index )
 * @param[out] mute_status int (default:0)
 * @param[out] amixer7_port_index int := 7( same as amixer0_port_index )
 * @param[out] mute_status int
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define MUTE_INPUT "Mute Input"

/**
 * @brief mute value for output.
 * @li priority : 3
 *
 * Function to Mute Output Resource As with the input, the mute state of each
 * output source is checked and updated when the Get function is executed. You
 * must be able to mute and unbind each output type during the Put operation.
 *
 * Normally we don't use this function for optic and arc. If we need to do that,
 * we will call "Sndout Optic LG" function.
 *
 * @b Pseudocode
 * @code
 * mute_output_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     output_type = ucontrol->value.integer.value[0];
 *     mute_status = ucontrol->value.integer.value[1];
 *     // set mute
 * }
 *
 * mute_output_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     // get mute status
 *     ucontrol->value.integer.value[0] = spk_mute_status;
 *     ucontrol->value.integer.value[1] = optic_mute_status;
 *     ucontrol->value.integer.value[2] = optic_lg_mute_status;
 *     ucontrol->value.integer.value[3] = bluetooth_mute_status;
 *     ucontrol->value.integer.value[4] = hp_mute_status;
 *     ucontrol->value.integer.value[5] = arc_mute_status;
 *     ucontrol->value.integer.value[6] = wisa_mute_status;
 *     ucontrol->value.integer.value[7] = se_bt_mute_status;
 *     ucontrol->value.integer.value[8] = capture_mute_status;
 * }
 * @endcode
 *
 * @param[in] output_type common_output_ext_type_t
 * @param[in] output_mute int
 * @param[out] spk_mute int (default:1)
 * @param[out] optic_mute int (default:1)
 * @param[out] optic_lg_mute int (default:1)
 * @param[out] bluetooth_mute int (default:1)
 * @param[out] hp_mute int (default:1)
 * @param[out] arc_mute int (default:1)
 * @param[out] wisa_mute int (default:1)
 * @param[out] se_bt_mute int (default:1)
 * @param[out] capture_mute int (default:1)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define MUTE_OUTPUT "Mute Output"

#endif
