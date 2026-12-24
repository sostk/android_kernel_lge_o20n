/******************************************************************************
 *   TV LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 *   Copyright(c) 2018-2020 by LG Electronics Inc.
 *
 *   All rights reserved. No part of this work may be reproduced, stored in a
 *   retrieval system, or transmitted by any means without prior written
 *   permission of LG Electronics Inc.
 *****************************************************************************/

#ifndef _ALSA_EXT_GAIN_H
#define _ALSA_EXT_GAIN_H

#include <linux/alsa-ext/alsa-ext-common.h>
/**
 * @brief put/get gain value for input with duration
 * @li priority : 3
 *
 * The Function set/get input gains on input resources with a duration
 *
 * Input gain is changes from a previous input gain
 * to a new input gain during duration
 *
 *
 * @b Pseudocode
 * @code
 * gain_input_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     input_type = ucontrol->value.integer.value[0];
 *     input_port_num = ucontrol->value.integer.value[1];
 *     gain = ucontrol->value.integer.value[2]; // set gain
 *     duration = ucontrol->value.integer.value[3] // set duration
 *     //gain is changed from a previous input gain to new input gain during duration
 * }
 *
 * gain_input_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * { // get GAIN status
 *     ucontrol->value.integer.value[0] = 0 ; // := 0
 *     ucontrol->value.integer.value[1] = adec0_gain;
 *     ucontrol->value.integer.value[3] = adec0_duration;
 *     ucontrol->value.integer.value[4] = 1 ; // := 1
 *     ucontrol->value.integer.value[5] = adec1_gain;
 *     ucontrol->value.integer.value[6] = adec1_duration;
 *     ucontrol->value.integer.value[7] = 2 ; // := 2
 *     ucontrol->value.integer.value[8] = adec2_gain;
 *     ucontrol->value.integer.value[9] = adec2_duration;
 *     ucontrol->value.integer.value[10] = 3; // := 3
 *     ucontrol->value.integer.value[11] = adec3_gain;
 *     ucontrol->value.integer.value[12] = adec3_duration;
 *     ucontrol->value.integer.value[13] = 0; // := 0
 *     ucontrol->value.integer.value[14] = amixer0_gain;
 *     ucontrol->value.integer.value[15] = amixer0_duration;
 *     ucontrol->value.integer.value[16] = 1; // := 1
 *     ucontrol->value.integer.value[17] = amixer1_gain;
 *     ucontrol->value.integer.value[18] = amixer1_duration;
 *     ucontrol->value.integer.value[19] = 2; // := 2
 *     ucontrol->value.integer.value[20] = amixer2_gain;
 *     ucontrol->value.integer.value[21] = amixer2_duration;
 *     ucontrol->value.integer.value[22] = 3; // := 3
 *     ucontrol->value.integer.value[23] = amixer3_gain;
 *     ucontrol->value.integer.value[24] = amixer3_duration;
 *     ucontrol->value.integer.value[22] = 4; // := 4
 *     ucontrol->value.integer.value[25] = amixer4_gain;
 *     ucontrol->value.integer.value[26] = amixer4_duration;
 *     ucontrol->value.integer.value[22] = 5; // := 5
 *     ucontrol->value.integer.value[27] = amixer5_gain;
 *     ucontrol->value.integer.value[28] = amixer5_duration;
 *     ucontrol->value.integer.value[22] = 6; // := 6
 *     ucontrol->value.integer.value[29] = amixer6_gain;
 *     ucontrol->value.integer.value[30] = amixer6_duration;
 *     ucontrol->value.integer.value[31] = 7; // := 7
 *     ucontrol->value.integer.value[32] = amixer7_gain;
 *     ucontrol->value.integer.value[33] = amixer7_duration;
 * }
 * @endcode
 *
 * @param[in] input_type common_input_ext_type_t
 * @param[in] port_index int
 * @param[in] input_gain int
 *
 * @param[out] adec_port0_number int := 0(if port is smaller than adec number
 * of "Adec UserMaxCapacity", it should be 0xFF )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] adec_port1_number int := 1( same as adec_port0_number )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] adec_port2_number int := 2( same as adec_port0_number )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] adec_port3_number int := 3( same as adec_port0_number )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] amixer0_port_index int := 0(if port is smaller than amixer
 * number of "Adec UserMaxCapacity", it should be 0xFF )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] amixer1_port_index int := 1( same as amixer1_port_index )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] amixer2_port_index int := 2( same as amixer1_port_index )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] amixer3_port_index int := 3( same as amixer1_port_index )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] amixer4_port_index int := 4( same as amixer1_port_index )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] amixer5_port_index int := 5( same as amixer1_port_index )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] amixer6_port_index int := 6( same as amixer1_port_index )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] amixer7_port_index int := 7( same as amixer1_port_index )
 * @param[out] gain int ( default: 0x800000 )
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define GAIN_INPUT_DURATION "Gain Input Duration"


/**
 * @brief put/get gain value for input.
 * @li priority : 3
 *
 * Functions that put GAIN on Input Resource In the case of ADEC or AMIXER which
 * is shown in the description, it must be indicated for the open / connected
 * input.
 *
 * @b Pseudocode
 * @code
 * gain_input_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     input_type = ucontrol->value.integer.value[0];
 *     input_port_num = ucontrol->value.integer.value[1];
 *     gain = ucontrol->value.integer.value[2]; // set gain
 * }
 *
 * gain_input_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * { // get GAIN status
 *     ucontrol->value.integer.value[0] = 0 ; // := 0
 *     ucontrol->value.integer.value[1] = adec0_gain;
 *     ucontrol->value.integer.value[2] = 1 ; // := 1
 *     ucontrol->value.integer.value[3] = adec1_gain;
 *     ucontrol->value.integer.value[4] = 2 ; // := 2
 *     ucontrol->value.integer.value[5] = adec2_gain;
 *     ucontrol->value.integer.value[6] = 3 ; // := 3
 *     ucontrol->value.integer.value[7] = adec3_gain;
 *     ucontrol->value.integer.value[8] = 0; // := 0
 *     ucontrol->value.integer.value[9] = amixer0_gain;
 *     ucontrol->value.integer.value[10] = 1; // := 1
 *     ucontrol->value.integer.value[11] = amixer1_gain;
 *     ucontrol->value.integer.value[11] = 2; // := 2
 *     ucontrol->value.integer.value[12] = amixer2_gain;
 *     ucontrol->value.integer.value[13] = 3; // := 3
 *     ucontrol->value.integer.value[14] = amixer3_gain;
 *     ucontrol->value.integer.value[15] = 4; // := 4
 *     ucontrol->value.integer.value[16] = amixer4_gain;
 *     ucontrol->value.integer.value[17] = 5; // := 5
 *     ucontrol->value.integer.value[18] = amixer5_gain;
 *     ucontrol->value.integer.value[19] = 6; // := 6
 *     ucontrol->value.integer.value[20] = amixer6_gain;
 *     ucontrol->value.integer.value[21] = 7; // := 7
 *     ucontrol->value.integer.value[22] = amixer7_gain;
 * }
 * @endcode
 *
 * @param[in] input_type common_input_ext_type_t
 * @param[in] port_index int
 * @param[in] input_gain int
 *
 * @param[out] adec_port0_number int := 0(if port is smaller than adec number
 * of "Adec UserMaxCapacity", it should be 0xFF )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] adec_port1_number int := 1( same as adec_port0_number )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] adec_port2_number int := 2( same as adec_port0_number )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] adec_port3_number int := 3( same as adec_port0_number )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] amixer0_port_index int := 0(if port is smaller than amixer
 * number of "Adec UserMaxCapacity", it should be 0xFF )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] amixer1_port_index int := 1( same as amixer1_port_index )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] amixer2_port_index int := 2( same as amixer1_port_index )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] amixer3_port_index int := 3( same as amixer1_port_index )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] amixer4_port_index int := 4( same as amixer1_port_index )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] amixer5_port_index int := 5( same as amixer1_port_index )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] amixer6_port_index int := 6( same as amixer1_port_index )
 * @param[out] gain int ( default: 0x800000 )
 * @param[out] amixer7_port_index int := 7( same as amixer1_port_index )
 * @param[out] gain int ( default: 0x800000 )
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define GAIN_INPUT "Gain Input"

/**
 * @brief gain value for Audio description..
 * @li priority : 3
 *
 * Functions that put GAIN on Output Resource Normally we don't use gain for
 * optic in this function. MW use "Sndout Optic LG" function, if we need to
 * change the optic volumes.
 *
 * @b Pseudocode
 * @code
 * gain_audiodescription_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     ad_gain = ucontrol->value.integer.value[1];
 *     // set GAIN
 * }
 *
 * gain_audiodescription_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *     // get GAIN status
 *     ucontrol->value.integer.value[0] = ad_GAIN;
 * }
 * @endcode
 *
 * @param[in] ad_vol int
 * @param[out] ad_vol int ( default: 0x800000 )
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define GAIN_AUDIODESCRIPTION "Gain AudioDescription"

/**
 * @brief gain value for output.
 * @li priority : 3
 *
 * Functions that put GAIN on Output Resource Normally we don't use gain for
 * optic in this function. MW use "Sndout Optic LG" function, if we need to
 * change the optic volumes.
 *
 * @b Pseudocode
 * @code
 * gain_output_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *      output_type = ucontrol->value.integer.value[0];
 *      gain = ucontrol->value.integer.value[1];
 *      // set GAIN
 * }
 * gain_output_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
 * {
 *      // get GAIN status
 *      ucontrol->value.integer.value[0] = spk_GAIN;
 *      ucontrol->value.integer.value[1] = optic_GAIN;
 *      ucontrol->value.integer.value[2] = optic_lg_GAIN;
 *      ucontrol->value.integer.value[3] = bluetooth_GAIN;
 *      ucontrol->value.integer.value[4] = hp_GAIN;
 *      ucontrol->value.integer.value[5] = arc_GAIN;
 *      ucontrol->value.integer.value[6] = wisa_GAIN;
 *      ucontrol->value.integer.value[7] = se_bt_GAIN;
 * }
 * @endcode
 *
 * @param[in] output_type common_output_ext_type_t
 * @param[in] output_gain int
 * @param[out] spk_gain int ( default: 0x800000 )
 * @param[out] optic_gain int ( default: 0x800000 )
 * @param[out] optic_lg_gain int ( default: 0x800000 )
 * @param[out] bluetooth_gain int ( default: 0x800000 )
 * @param[out] hp_gain int ( default: 0x800000 )
 * @param[out] arc_gain int ( default: 0x800000 )
 * @param[out] wisa_gain int ( default: 0x800000 )
 * @param[out] se_bt_gain int ( default: 0x800000 )
 * @param[out] capture_gain int ( default: 0x800000 )
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define GAIN_OUTPUT "Gain Output"

#endif
