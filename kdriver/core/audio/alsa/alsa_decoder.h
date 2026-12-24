/*
    SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
    Copyright(c) 2013 by LG Electronics Inc.

    This program is free software; you can redistribute it and/or
    modify it under the terms of the GNU General Public License
    version 2 as published by the Free Software Foundation.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
    GNU General Public License for more details.
*/


#ifndef _lg115x_ALSA_DECODER_KCONTROL_H_
#define _lg115x_ALSA_DECODER_KCONTROL_H_

#include "linux/alsa-ext/alsa-ext-adec.h"

#define ALSA_ADEC_MAX 2
#define ALSA_AMIXER_MAX 8
#define AUDIO_GUIDANCE_MIXER_INDEX 7      //mixer7
#define AUDIO_GUIDANCE_MASTER_INDEX (ALSA_ADEC_MAX + AUDIO_GUIDANCE_MIXER_INDEX)

typedef struct
{
    adec_ac4_lang_code_ext_type_t iso_type;
    int lang;
} AC4_LANG_INFO_T;

typedef struct
{
    adec_dolbydrc_mode_ext_type_t drc;
    adec_downmix_mode_ext_type_t downmix;
    int aac_bypass;
    int tp_timer_interval;
} ALSA_DECODER_MODE_T;

typedef struct
{
    struct aud_decoder_info *dec_info;

    int is_open;
    int is_main_dec;
    int is_started;
    adec_src_port_index_ext_type_t input;
    adec_src_port_index_ext_type_t prev_input;
    adec_src_codec_ext_type_t codec;
    adec_src_codec_ext_type_t src_format;
    AC4_LANG_INFO_T first_lang;
    AC4_LANG_INFO_T second_lang;
    adec_ac4_ad_ext_type_t ad_type;
    adec_ac4_ad_ext_type_t prio_ad_type;
    int ac4_group_index;
    int dialog_gain;
    adec_dualmono_mode_ext_type_t dualmono_mode;
    ALSA_DECODER_MODE_T dec_mode;
    int ac4_ad_on_off;
    bool input_drop;
    int default_prl;
    int associate_audio_volume;

} ALSA_DECODER_INFO_T;

typedef struct
{
    struct aud_renderer_info *ren_info;
    int sync;
    adec_trick_mode_ext_type_t trick;
} ALSA_RENDERER_INFO_T;

typedef struct
{
    int is_opened;
    int adc_port_index;
    int is_closed;
} ALSA_ADC_INFO_T;

int decoder_start (int index);
int decoder_stop (int index);
int decoder_enable_atmos_decoding (bool enable);
int decoder_set_main_audio_index (int index);
int decoder_config_output (int index, int protect_mode);
bool decoder_get_drc_rf_mode (void);

adec_src_codec_ext_type_t decoder_convert_lxcodec_mainaudio (void);
adec_src_codec_ext_type_t decoder_convert_lxcodec (int index);

#endif /* _lg115x_ALSA_DECODER_KCONTROL_H_ */
