/******************************************************************************
*   TV LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
*   Copyright(c) 2019 by LG Electronics Inc.
*
*   All rights reserved. No part of this work may be reproduced, stored in a
*   retrieval system, or transmitted by any means without prior written
*   permission of LG Electronics Inc.
*****************************************************************************/

#ifndef _VOICE_EXT_H
#define _VOICE_EXT_H

#include <linux/linuxtv-ext-ver.h>

#define VOICE_DEVICE_PATH "/dev/voice0"
#define VOICE_SET_DATA 0
#define VOICE_GET_DATA 1
#define VOICE_SET_MIC_TUNING 2
#define VOICE_GET_MIC_TUNING 3
#define VOICE_SET_DFT_MODE   4

typedef enum {
    VOICE_ONOFF = 0,
    VOICE_TRIGGER_AUDIO_DATA,
    VOICE_TRIGGER_AUDIO_DATA_SIZE,
    VOICE_MODEL_DB_DATA,
    VOICE_MODEL_DB_DATA_DSP_SEARCH,
    VOICE_MODEL_DB_DATA_DSP_ACOUSTIC,
    VOICE_ENROLL_MODEL_DB_DATA_DSP_SEARCH,
    VOICE_ENROLL_MODEL_DB_DATA_DSP_ACOUSTIC,
    VOICE_ENROLL_MODEL_DB_DATA_UNSET,
    VOICE_MODEL_DB_VERSION
} voice_data_type;

typedef enum {
    VOICE_PREPROCESSOR_LGAI = 0,
    VOICE_PREPROCESSOR_DSPC
} voice_preprocessor_type;

typedef struct {
    voice_data_type data_type;
    unsigned int wake_on_voice_on_off;
    char *data_ptr;
    unsigned int data_size;
    unsigned int version_major;
    unsigned int version_minor;
    unsigned int trigger_from_enrolled;
    voice_preprocessor_type preprocessor_type;
} voice_trans_data;

typedef struct {
	unsigned int highpass_filter_on_off;
	unsigned int highpass_filter_coeff;
	unsigned int gain_soft_mute;
	unsigned int gain_sinc_shift;
	unsigned int s_cycles;
	unsigned int pdm_data_valid_delay;
} voice_mic_tuning_data_t;

#define VOICE_IOCTL_MAGIC 'v'

#define VOICE_EXT_S_CTL                                                        \
    _IOW(VOICE_IOCTL_MAGIC, VOICE_SET_DATA, voice_trans_data)
#define VOICE_EXT_G_CTL                                                        \
    _IOWR(VOICE_IOCTL_MAGIC, VOICE_GET_DATA, voice_trans_data)
#define VOICE_EXT_SET_MIC_TUNING                                                        \
    _IOW(VOICE_IOCTL_MAGIC, VOICE_SET_MIC_TUNING, voice_mic_tuning_data_t)
#define VOICE_EXT_GET_MIC_TUNING                                                        \
    _IOWR(VOICE_IOCTL_MAGIC, VOICE_GET_MIC_TUNING, voice_mic_tuning_data_t)
#define VOICE_EXT_SET_DFT_MODE                                                        \
    _IOW(VOICE_IOCTL_MAGIC, VOICE_SET_DFT_MODE, unsigned int)

#endif
