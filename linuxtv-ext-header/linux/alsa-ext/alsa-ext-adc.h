/******************************************************************************
 *   TV LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 *   Copyright(c) 2018-2020 by LG Electronics Inc.
 *
 *   All rights reserved. No part of this work may be reproduced, stored in a
 *   retrieval system, or transmitted by any means without prior written
 *   permission of LG Electronics Inc.
 *****************************************************************************/

#ifndef _ALSA_EXT_ADC_H
#define _ALSA_EXT_ADC_H

#include <linux/linuxtv-ext-ver.h>

/**
 * @brief ADC device open
 * @li priority : 2
 *
 * @b Pseudocode
 * @code
 * adc_open_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol) {
 *     int open_status = ucontrol->value.integer.value[0]; // Open Adc Resource
 * }
 * adc_open_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol) {
 *     // Get Adc Open Status
 *     ucontrol->value.integer.value[0] = open_status;
 * }
 * @endcode
 *
 * @param[in] not_used int (dummy)
 * @param[out] openedStatus int opened status (default:0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define ADC_OPEN "Adc Open"

/**
 * @brief ADC device close
 * @li priority : 2
 *
 * @b Pseudocode
 * @code
 * adc_close_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol) {
 *     int close_status = ucontrol->value.integer.value[0]; // Close Adc Resource
 * }
 * adc_close_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol) {
 *     // Get Adc Close Status
 *     ucontrol->value.integer.value[0] = close_status;
 * }
 * @endcode
 *
 * @param[in] not_used int (dummy)
 * @param[out] closedStatus int closed status (default:0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define ADC_CLOSE "Adc Close"

/**
 * @brief ADC device Connect
 * @li priority : 2
 *
 * if we call "Adc Close", this value should be default.
 *
 * @b Pseudocode
 * @code
 * adc_connect_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol) {
 *     int connect_hw_port = ucontrol->value.integer.value[0]; // Connect Adc hw port
 * }
 * adc_connect_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol) {
 *     // Get Adc Connected Port
 *     ucontrol->value.integer.value[0] = connected_hw_port;
 * }
 * @endcode
 *
 * @param[in] hw_port int hw adc port number
 * @param[out] hw_port int (default:0xff)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define ADC_CONNECT "Adc Connect"

/**
 * @brief ADC device disconnect
 * @li priority : 2
 *
 * if we call "Adc Close", this value should be default.
 *
 * @b Pseudocode
 * @code
 * adc_disconnect_put(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol) {
 *     int disconnect_status = ucontrol->value.integer.value[0]; // Disconnect Adc hw port
 * }
 * adc_disconnect_get(struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol) {
 *     // Get Adc disconnected status
 *     ucontrol->value.integer.value[0] = disconnect_status;
 * }
 * @endcode
 *
 * @param[in] not_used int (dummy)
 * @param[out] disconnected_status int disconnected status (default:0)
 *
 * @return 0 if it success. Otherwise:
 * @li -EBUSY       Internal driver error happened
 * @li -EINVAL      Invalid argument
 * @li -EALREADY    Operation already in progress
 */
#define ADC_DISCONNECT "Adc Disconnect"

#endif