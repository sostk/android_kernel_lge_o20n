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

/** @file alsa_debug.c
 *
 *  driver implementation for alsa audio device debug. ( used only within alsa driver )
 *  alsa audio device will teach you how to make device driver with new platform.
 *
 *  @author Youngwoo Jin (youngwoo.jin@lge.com)
 *  @version    0.1
 *  @date       2019.12.26
 *
 *  @addtogroup lg1150_audio
 *  @{
 */

/*----------------------------------------------------------------------------------------
    Control Constants
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    File Inclusions
----------------------------------------------------------------------------------------*/
#include <linux/module.h>
#include "alsa_debug.h"
#include "linux/alsa-ext/alsa-ext-adec.h"
#include "linux/alsa-ext/alsa-ext-sndout.h"
#include "linux/alsa-ext/alsa-ext-hdmi.h"

#include "debug.h"

/*----------------------------------------------------------------------------------------
    Constant Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    Macro Definitions
----------------------------------------------------------------------------------------*/
#define NAME_LIST_OF_ENUM(_type) _name_list_of_##_type
#define DEFINE_NAME_LIST_OF_ENUM(_type) \
    static const char *NAME_LIST_OF_ENUM(_type)[]
#define TYPE_NAME_AND_LIST_PAIR(_type) { #_type, NAME_LIST_OF_ENUM(_type) }

/*----------------------------------------------------------------------------------------
    Type Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    External Function Prototype Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    External Variables
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    global Variables
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    Static Variables
----------------------------------------------------------------------------------------*/
DEFINE_NAME_LIST_OF_ENUM (adec_src_port_index_ext_type_t) =
{
    /* *INDENT-OFF* */
    [ADEC_SRC_UNKNOWN]          = "UNKNOWN",
    [ADEC_SRC_ATP0]             = "ATP0",
    [ADEC_SRC_ATP1]             = "ATP1",
    [ADEC_SRC_ADC]              = "ADC",
    [ADEC_SRC_AAD]              = "AAD",
    [ADEC_SRC_HDMI_PORT0]       = "HDMI)_PORT0",
    [ADEC_SRC_HDMI_PORT1]       = "HDMI_PORT1",
    [ADEC_SRC_HDMI_PORT2]       = "HDMI_PORT2",
    [ADEC_SRC_HDMI_PORT3]       = "HDMI_PORT3",
    [ADEC_SRC_HDMI_DEFAULT]     = "HDMI_DEFAULT",
    /* *INDENT-ON* */
};

DEFINE_NAME_LIST_OF_ENUM (adec_dualmono_mode_ext_type_t) =
{
    /* *INDENT-OFF* */
    [ADEC_DUALMONO_MODE_LR]     = "LR",
    [ADEC_DUALMONO_MODE_LL]     = "LL",
    [ADEC_DUALMONO_MODE_RR]     = "RR",
    [ADEC_DUALMONO_MODE_MIX]    = "MIX",
    /* *INDENT-ON* */
};

DEFINE_NAME_LIST_OF_ENUM (adec_dolbydrc_mode_ext_type_t) =
{
    /* *INDENT-OFF* */
    [ADEC_DOLBY_LINE_MODE]  = "LINE",
    [ADEC_DOLBY_RF_MODE]    = "RF",
    [ADEC_DOLBY_DRC_OFF]    = "DRC_OFF",
    /* *INDENT-ON* */
};

DEFINE_NAME_LIST_OF_ENUM (adec_downmix_mode_ext_type_t) =
{
    /* *INDENT-OFF* */
    [ADEC_LORO_MODE]    = "LORO",
    [ADEC_LTRT_MODE]    = "LTRT",
    /* *INDENT-ON* */
};

DEFINE_NAME_LIST_OF_ENUM (adec_trick_mode_ext_type_t) =
{
    /* *INDENT-OFF* */
    [ADEC_TRICK_NONE]                   = "NONE",
    [ADEC_TRICK_PAUSE]                  = "PAUSE",
    [ADEC_TRICK_NORMAL_PLAY]            = "NORMAL_PLAY",
    [ADEC_TRICK_SLOW_MOTION_OP25X]      = "SLOW_0.25X",
    [ADEC_TRICK_SLOW_MOTION_OP50X]      = "SLOW_00.50X",
    [ADEC_TRICK_SLOW_MOTION_OP80X]      = "SLOW_0.80X",
    [ADEC_TRICK_FAST_FORWARD_1P20X]     = "FAST_1.20X",
    [ADEC_TRICK_FAST_FORWARD_1P50X]     = "FAST_1.50X",
    [ADEC_TRICK_FAST_FORWARD_2P00X]     = "FAST_2.00X",
    /* *INDENT-ON* */
};

DEFINE_NAME_LIST_OF_ENUM (adec_ac4_lang_code_ext_type_t) =
{
    /* *INDENT-OFF* */
    [ADEC_AC4_LANG_CODE_ISO639_1]   = "ISO639_1",
    [ADEC_AC4_LANG_CODE_ISO639_2]   = "ISO639_2",
    /* *INDENT-ON* */
};

DEFINE_NAME_LIST_OF_ENUM (adec_ac4_ad_ext_type_t) =
{
    /* *INDENT-OFF* */
    [ADEC_AC4_AD_TYPE_NONE]     = "NONE",
    [ADEC_AC4_AD_TYPE_VI]       = "VI (Visually Impaired)",
    [ADEC_AC4_AD_TYPE_HI]       = "HI (Hearing Impaired)",
    [ADEC_AC4_AD_TYPE_C]        = "C (Commentary)",
    [ADEC_AC4_AD_TYPE_E]        = "E (Emergency)",
    [ADEC_AC4_AD_TYPE_VO]       = "VO (Voice Over)",
    /* *INDENT-ON* */
};

DEFINE_NAME_LIST_OF_ENUM (adec_src_codec_ext_type_t) =
{
    /* *INDENT-OFF* */
    [ADEC_SRC_CODEC_UNKNOWN]        = "UNKNOWN",
    [ADEC_SRC_CODEC_PCM]            = "PCM",
    [ADEC_SRC_CODEC_AC3]            = "AC3",
    [ADEC_SRC_CODEC_EAC3]           = "EAC3",
    [ADEC_SRC_CODEC_EAC3_ATMOS]     = "EAC3_ATMOS",
    [ADEC_SRC_CODEC_AC4]            = "AC4",
    [ADEC_SRC_CODEC_AC4_ATMOS]      = "AC4_ATMOS",
    [ADEC_SRC_CODEC_MAT]            = "MAT",
    [ADEC_SRC_CODEC_MAT_ATMOS]      = "MAT_ATMOS",
    [ADEC_SRC_CODEC_TRUEHD]         = "TRUEHD",
    [ADEC_SRC_CODEC_AAC]            = "AAC",
    [ADEC_SRC_CODEC_HEAAC]          = "HEAAC",
    [ADEC_SRC_CODEC_MPEG]           = "MPEG",
    [ADEC_SRC_CODEC_MPEG_H]         = "MPEG_H",
    [ADEC_SRC_CODEC_DRA]            = "DRA",
    [ADEC_SRC_CODEC_DTS]            = "DTS",
    [ADEC_SRC_CODEC_DTS_HD_MA]      = "DTS_HD_MA",
    [ADEC_SRC_CODEC_DTS_EXPRESS]    = "DTS_EXPRESS",
    [ADEC_SRC_CODEC_DTS_CD]         = "DTS_CD",
    [ADEC_SRC_CODEC_SIF]            = "SIF",
    [ADEC_SRC_CODEC_SIF_BTSC]       = "SIF_BTSC",
    [ADEC_SRC_CODEC_SIF_A2]         = "SIC_A2",
    /* *INDENT-ON* */
};

DEFINE_NAME_LIST_OF_ENUM (sndout_optic_mode_ext_type_t) =
{
    /* *INDENT-OFF* */
    [SNDOUT_OPTIC_NONE]             = "NONE",
    [SNDOUT_OPTIC_PCM]              = "PCM",
    [SNDOUT_OPTIC_AUTO]             = "AUTO",
    [SNDOUT_OPTIC_AUTO_AAC]         = "AUTO_AAC",
    [SNDOUT_OPTIC_HALF_AUTO]        = "HALF_AUTO",
    [SNDOUT_OPTIC_HALF_AUTO_AAC]    = "HALF_AUTO_AAC",
    [SNDOUT_OPTIC_FORCED_AC3_5_1]   = "FORCE_AC3_5_1",
    [SNDOUT_OPTIC_BYPASS]           = "BYPASS",
    [SNDOUT_OPTIC_BYPASS_AAC]       = "BYPASS_AAC",
    /* *INDENT-ON* */
};

DEFINE_NAME_LIST_OF_ENUM (sndout_arc_mode_ext_type_t) =
{
    /* *INDENT-OFF* */
    [SNDOUT_ARC_NONE]                   = "NONE",
    [SNDOUT_ARC_PCM]                    = "PCM",
    [SNDOUT_ARC_AUTO]                   = "AUTO",
    [SNDOUT_ARC_AUTO_AAC]               = "AUTO_AAC",
    [SNDOUT_ARC_AUTO_EAC3]              = "AUTO_EAC3",
    [SNDOUT_ARC_AUTO_EAC3_AAC]          = "AUTO_EAC3_AAC",
    [SNDOUT_ARC_HALF_AUTO]              = "HALF_AUTO",
    [SNDOUT_ARC_HALF_AUTO_AAC]          = "HALF_AUTO_AAC",
    [SNDOUT_ARC_HALF_AUTO_EAC3]         = "HALF_AUTO_EAC3",
    [SNDOUT_ARC_HALF_AUTO_EAC3_AAC]     = "HALF_AUTO_EAC3_AAC",
    [SNDOUT_ARC_FORCED_AC3]             = "FORCED_AC3",
    [SNDOUT_ARC_FORCED_EAC3]            = "FORCED_EAC3",
    [SNDOUT_ARC_BYPASS]                 = "BYPASS",
    [SNDOUT_ARC_BYPASS_AAC]             = "BYPASS_AAC",
    [SNDOUT_ARC_BYPASS_EAC3]            = "BYPASS_EAC3",
    [SNDOUT_ARC_BYPASS_EAC3_AAC]        = "BYPASS_EAC3_AAC",
    /* *INDENT-ON* */
};

DEFINE_NAME_LIST_OF_ENUM (sndout_earc_output_set_type_t) =
{
    /* *INDENT-OFF* */
    [SNDOUT_EARC_OUTPUT_SET_NONE]   = "NONE",
    [SNDOUT_EARC_OUTPUT_SET_ORG]    = "ORG",
    [SNDOUT_EARC_OUTPUT_SET_USE]    = "USE",
    /* *INDENT-ON* */
};

DEFINE_NAME_LIST_OF_ENUM (sndout_earc_output_codec_type_t) =
{
    /* *INDENT-OFF* */
    [SNDOUT_EARC_CODEC_PCM]         = "PCM",
    [SNDOUT_EARC_CODEC_AC3]         = "AC3",
    [SNDOUT_EARC_CODEC_AAC]         = "AAC",
    [SNDOUT_EARC_CODEC_DTS]         = "DTS",
    [SNDOUT_EARC_CODEC_EAC3]        = "EAC3",
    [SNDOUT_EARC_CODEC_TRUEHD]      = "TRUEHD",
    [SNDOUT_EARC_CODEC_MAT2PCM]     = "MAT2PCM",
    [SNDOUT_EARC_CODEC_DTSHD]       = "DTSHD",
    /* *INDENT-ON* */
};

DEFINE_NAME_LIST_OF_ENUM (sndout_earc_output_channel_num_t) =
{
    /* *INDENT-OFF* */
    [SNDOUT_EARC_CHNUM_NONE]    = "NONE",
    [SNDOUT_EARC_CHNUM_MONO]    = "MONO",
    [SNDOUT_EARC_CHNUM_STEREO]  = "STEREO",
    [SNDOUT_EARC_CHNUM_3]       = "3",
    [SNDOUT_EARC_CHNUM_4]       = "4",
    [SNDOUT_EARC_CHNUM_5]       = "5",
    [SNDOUT_EARC_CHNUM_6]       = "6",
    [SNDOUT_EARC_CHNUM_7]       = "7",
    [SNDOUT_EARC_CHNUM_8]       = "8",
    /* *INDENT-ON* */
};

DEFINE_NAME_LIST_OF_ENUM (sndout_earc_output_mix_option_t) =
{
    /* *INDENT-OFF* */
    [SNDOUT_EARC_MIXOPTION_NONE]    = "NONE",
    [SNDOUT_EARC_MIXOPTION_ALL]     = "ALL",
    /* *INDENT-ON* */
};

DEFINE_NAME_LIST_OF_ENUM (ahdmi_type_ext_type_t) =
{
    /* *INDENT-OFF* */
    [AHDMI_UNKNOWN]             = "UNKNOWN",
    [AHDMI_PCM]                 = "PCM",
    [AHDMI_AC3]                 = "AC3",
    [AHDMI_EAC3]                = "EAC3",
    [AHDMI_EAC3_ATMOS]          = "EAC3_ATMOS",
    [AHDMI_MAT]                 = "MAT",
    [AHDMI_MAT_ATMOS]           = "MAT_ATMOS",
    [AHDMI_TRUEHD]              = "TRUEHD",
    [AHDMI_TRUEHD_ATMOS]        = "TRUEHD_ATMOS",
    [AHDMI_AAC]                 = "AAC",
    [AHDMI_AC3_CH_MODE_5_1]     = "AC3_CH_MODE_5_1",
    [AHDMI_EAC3_CH_MODE_5_1]    = "EAC3_CH_MODE_5_1",
    [AHDMI_MPEG]                = "MPEG",
    [AHDMI_DTS]                 = "DTS",
    [AHDMI_DTS_HD_MA]           = "DTS_HD_MA",
    [AHDMI_DTS_EXPRESS]         = "DTS_EXPRESS",
    [AHDMI_DTS_CD]              = "DTS_CD",
    [AHDMI_DVI]                 = "DVI",
    [AHDMI_NO_AUDIO]            = "NO_AUDIO",
    /* *INDENT-ON* */
};

static const struct type_name_list
{
    const char *type_name;
    const char **name_list;
} _name_list_array[] =
{
/* *INDENT-OFF* */
    TYPE_NAME_AND_LIST_PAIR (adec_src_port_index_ext_type_t),
    TYPE_NAME_AND_LIST_PAIR (adec_dualmono_mode_ext_type_t),
    TYPE_NAME_AND_LIST_PAIR (adec_dolbydrc_mode_ext_type_t),
    TYPE_NAME_AND_LIST_PAIR (adec_downmix_mode_ext_type_t),
    TYPE_NAME_AND_LIST_PAIR (adec_trick_mode_ext_type_t),
    TYPE_NAME_AND_LIST_PAIR (adec_ac4_lang_code_ext_type_t),
    TYPE_NAME_AND_LIST_PAIR (adec_ac4_ad_ext_type_t),
    TYPE_NAME_AND_LIST_PAIR (adec_src_codec_ext_type_t),
    TYPE_NAME_AND_LIST_PAIR (sndout_optic_mode_ext_type_t),
    TYPE_NAME_AND_LIST_PAIR (sndout_arc_mode_ext_type_t),
    TYPE_NAME_AND_LIST_PAIR (sndout_earc_output_set_type_t),
    TYPE_NAME_AND_LIST_PAIR (sndout_earc_output_codec_type_t),
    TYPE_NAME_AND_LIST_PAIR (sndout_earc_output_channel_num_t),
    TYPE_NAME_AND_LIST_PAIR (sndout_earc_output_mix_option_t),
    TYPE_NAME_AND_LIST_PAIR (ahdmi_type_ext_type_t),
    /* *INDENT-ON* */
};

/*========================================================================================
    Implementation Group
========================================================================================*/
const char *alsa_debug_get_name_string (const char *type, int value)
{
    static char strName[100];
    const struct type_name_list *name_list = NULL;
    int i;

    for (i = 0; i < ARRAY_SIZE (_name_list_array); i++)
    {
        if (!strcmp (type, _name_list_array[i].type_name))
        {
            name_list = _name_list_array + i;
            break;
        }
    }

    if (name_list == NULL)
    {
        return KDRV_AUDIO_GetNameString (type, value);
    }

    if (value >= (sizeof (name_list->name_list) / sizeof (name_list->name_list[0])))
    {
        snprintf (strName, sizeof (strName), "[Unknown name(%s:%d)]", type, value);
        return strName;
    }

    snprintf (strName, sizeof (strName), "%s(%d)", name_list->name_list[value], value);
    return strName;
}

const char *alsa_debug_get_ac4_lang_name (int lang)
{
    static char lang_name[20];

    snprintf (lang_name, sizeof (lang_name), "%c%c%c(0x%08X)",
        (lang >> 24) & 0xFF, (lang >> 16) & 0xFF, (lang >> 8) & 0xFF, lang);
    return lang_name;
}
