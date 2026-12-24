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

#include <linux/module.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <sound/soc.h>
#include <sound/pcm_params.h>

#include "os_util.h"
#include "base_device.h"
#include "debug_util.h"

#include "audio_drv.h"
#include "audio_drv_hal.h"
#include "audio_drv_master.h"
#include "audio_drv_renderer.h"
#include "audio_drv_decoder.h"
#include "linux/linuxtv-ext-ver.h"
#include "linux/alsa-ext/alsa-ext-common.h"
#include "linux/alsa-ext/alsa-ext-delay.h"
#include "linux/alsa-ext/alsa-ext-gain.h"
#include "linux/alsa-ext/alsa-ext-mute.h"
#include "linux/alsa-ext/alsa-ext-sndout.h"
#include "linux/alsa-ext/alsa-ext-soundengine-common.h"
#include "alsa_decoder.h"
#include "hdmi_kapi.h"
#include "alsa_platform.h"
#include "alsa_support_sndout.h"
#include "audio_imc_func.h"

logm_define (alsa_sndout, log_level_noti);
#define trace(fmt,args...)  logm_trace(alsa_sndout,fmt,##args)
#define debug(fmt,args...)  logm_debug(alsa_sndout,fmt,##args)
#define info(fmt,args...)   logm_info(alsa_sndout,fmt,##args)
#define noti(fmt,args...)   logm_noti(alsa_sndout,fmt,##args)
#define warn(fmt,args...)   logm_warning(alsa_sndout,fmt,##args)
#define error(fmt,args...)  logm_error(alsa_sndout,fmt,##args)

#define GAIN_MIN 3              // when main dB Volume is 0x0 and fine dB Volume is 0x0
#define GAIN_PLUS_8DB 0x141857E
#define GAIN_MINUS_8DB 0x032F52C

#define COMMON_OUTPUT_MAX COMMON_MAX_OUTPUT

/**
 * ALSA SNDOUT Info.
 */
struct alsa_sndout_info
{
    struct list_head list;

    common_output_ext_type_t output;
};

static int alsa_sndout_main_audio_index;

/**
 * ALSA SNDOUT Connection Info.
 */
struct alsa_sndout_connect_info
{
    struct list_head list;

    common_output_ext_type_t output;
    common_input_ext_type_t input;
    int port_number;
};

static LIST_HEAD (alsa_sndout_list);
static LIST_HEAD (alsa_sndout_connect_list);

static common_output_ext_type_t _gSndOutOpenedOutput = COMMON_NO_OUTPUT;
static common_output_ext_type_t _gSndOutCloseOutput = COMMON_NO_OUTPUT;
static bool _gSndOutEarcOnOff = OFF;

static bool spdif_bypass = false;
static bool arc_bypass = false;
static int gAlsaAdGain = 0x800000;

static bool _gSndOuteAC3AtmosEncodeOnOff = ON;
static int _gSndOutSpkOutputNum = 1;

/**
 * ALSA SNDOUT EARC Output Type.
 */
struct alsa_sndout_earc_output_type
{
    sndout_earc_output_set_type_t set_type;
    sndout_earc_output_codec_type_t codec_type;
    sndout_earc_output_channel_num_t channel_num;
    sndout_earc_output_sample_rate_t sample_rate;
    sndout_earc_output_mix_option_t mix_option;
};

static struct alsa_sndout_earc_output_type _gSndOutEarcOutputType =
    { SNDOUT_EARC_OUTPUT_SET_NONE, SNDOUT_EARC_CODEC_PCM, SNDOUT_EARC_CHNUM_STEREO,
    SNDOUT_EARC_SAMPLERATE_48, SNDOUT_EARC_MIXOPTION_ALL
};

struct alsa_sndout_audio_latency
{
    common_input_ext_type_t input;
    int port;
    delay_input_src_type_t src;
    common_input_ext_type_t output;
};

static struct alsa_sndout_audio_latency _gSndoutAudioLatencyQuery = { 0, };

static int _gAlsaCaptureSource;
extern unsigned int gAlsaCaptureSource;

// refer to LX_AUD_MASTER_IEC_OUT_ENCODED_T
static const char *master_encoded_output_name[] = {
    "NONE",
    "DD",
    "DDP",
    "DTS",
    "AAC",
    "BYPASS",
    "MAT",
    "undefined"
};

extern ALSA_DECODER_INFO_T decoder_info[ALSA_ADEC_MAX];
extern ALSA_RENDERER_INFO_T renderer_info[ALSA_ADEC_MAX];
extern AUD_MASTER_INFO_T _gMasterInfo;
extern LX_AUD_MASTER_SOUNDBAR_PARAM_T gSoundbarParam;
extern LX_AUD_MS12_VERSION_T gKdrvAudMS12Ver;
extern UINT32 g_AudDDPEncoderInChannel;
extern AUD_RENDER_INPUT_CTRL_T _gInputCtrlInfo[NUM_OF_INPUTCTRL];
extern lgse_se_mode_ext_type_t _gLgseMode[LX_AUD_MASTER_SE_PARAM_MAX];
extern LX_AUD_MASTER_EARC_OUTPUT_INFO_T gEarcOutputType;
extern struct alsa_capture_info _gAlsaCaptureInfo;
extern bool gLgseDownmix[LX_AUD_MASTER_SE_PARAM_MAX];
extern bool alsa_decoder_ad_on_off;

extern void AUDIO_SetLGSEMode (LX_AUD_MASTER_LGSE_MODE_T * pLgseMode);
extern SINT32 AUDIO_ConnectOutputIndex (AUD_DEV_INFO_T * connect_dev,
    LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T * pConnectOutput);
extern SINT32 AUDIO_DisconnectOutputIndex (AUD_DEV_INFO_T * connect_dev, UINT32 index,
    LX_AUD_MASTER_OUTPUT_T output);
extern SINT32 AUDIO_SetOutputConnectConfig (LX_AUD_MASTER_OUTPUT_CONNECT_CONFIG_T *
    pOutputConnectConfig);
extern SINT32 AUDIO_SetSpeakerOutput (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_SPK_OUTPUT_T * pSpkOutputConfig);
extern SINT32 AUDIO_SetVolume (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_VOLUME_T * pVolumeConfig);
extern SINT32 AUDIO_GetMainAudioIndex (UINT32 * pMainAudioIdx);
extern SINT32 AUDIO_SetInputMute (UINT32 index, UINT32 mute, LX_AUD_DEV_OUT_TYPE_T outType);
extern SINT32 AUDIO_SetMute (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_MUTE_T * pMuteConfig);
extern SINT32 AUDIO_SetSpdifCategoryCode (AUD_MASTER_INFO_T * pMasterInfo, UINT32 categoryCode);
extern SINT32 AUDIO_SetArcCategoryCode (AUD_MASTER_INFO_T * pMasterInfo, UINT32 categoryCode);
extern SINT32 AUDIO_SetIecOutput (LX_AUD_MASTER_CONFIG_IEC_OUTPUT_T * pIecOutputConfig);
extern SINT32 AUDIO_GetIecOutput (LX_AUD_MASTER_CONFIG_IEC_OUTPUT_T * pIecOutputConfig);
extern SINT32 AUDIO_SetSpdifScms (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_SPDIF_SCMS_T spdifScms);
extern SINT32 AUDIO_SetArcScms (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_ARC_SCMS_T spdifScms);
extern SINT32 AUDIO_SetSpdifOnOff (AUD_MASTER_INFO_T * pMasterInfo, UINT32 bOnOff);
extern SINT32 AUDIO_EnableArcReceiver (AUD_MASTER_INFO_T * pMasterInfo, BOOLEAN bOnOff);
extern SINT32 AUDIO_SetInputDelay (UINT32 index, UINT32 delay, LX_AUD_DEV_OUT_TYPE_T outType);
extern SINT32 AUDIO_SetDelay (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_DELAY_T * pDelayConfig);
extern UINT32 AUDIO_GetInputDelay (UINT32 index);
extern SINT32 AUDIO_GetOutputDelay (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_OUTPUT_DELAY_T * pDelayConfig);
extern SINT32 AUDIO_EnableSoundBar (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_SOUNDBAR_T bOnOff);
extern SINT32 AUDIO_SetSoundBarCmd (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_SOUNDBAR_CMD_T * pSoundbarCmd);
extern SINT32 AUDIO_SetSoundBarParam (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_SOUNDBAR_PARAM_T * pSoundbarParam);
extern SINT32 AUDIO_SetSoundBarPower (AUD_MASTER_INFO_T * pMasterInfo, UINT32 bOnOff);
extern SINT32 AUDIO_SetIecOutEncodedType (LX_AUD_MASTER_OUTPUT_T output,
    LX_AUD_MASTER_IEC_OUT_ENCODED_T iecOutEncodedType);
extern SINT32 AUDIO_SetInputVolume (UINT32 index, UINT32 volume);
extern SINT32 AUDIO_SetDDPLockingMode (BOOLEAN bIsChannelLockingEnable);
extern SINT32 AUDIO_SetEarcOnOff (AUD_MASTER_INFO_T * pMasterInfo, BOOLEAN bOnOff);
extern SINT32 AUDIO_SetMainAudioIndex (UINT32 mainAudioIdx);
extern void AUDIO_GetOutputUnderflowCount (LX_AUD_MASTER_OUTPUT_T output,
    unsigned int *pUnderflowCount);
extern void AUDIO_GetPcmrenUnderflowCount (unsigned int *pUnderflowCount);
extern int _lgse_mode_connect_output (LX_AUD_MASTER_OUTPUT_T output, bool bDownmix,
    lgse_se_mode_ext_type_t seMode);

#ifdef INCLUDE_KDRV_HDMI20
#ifdef HAVE_EARC
extern int HDMI21_Rx_Set_ARC (UINT8 port, BOOLEAN bOnOff);
#else
extern int KDRV_HDMI20_HAL_Rx_Set_HDMIARC (UINT8 port, BOOLEAN bOnOff);
#endif
#endif

static int hdmi_set_hdmiarc (UINT8 port, BOOLEAN bOnOff)
{
#ifdef INCLUDE_KDRV_HDMI20
#ifdef HAVE_EARC
    return HDMI21_Rx_Set_ARC (port, bOnOff);
#else
    return KDRV_HDMI20_HAL_Rx_Set_HDMIARC (port, bOnOff);
#endif
#else
    return 0;
#endif
}

/**
 * AUDIO Sound Bar(Canvas) Command Get Info
 *
*/
typedef struct
{
    int barId;
    int volume;
    int bMuteOnOff;
    int bPowerOnOff;
} AUD_SOUNDBAR_INFO_T;

AUD_SOUNDBAR_INFO_T gSoundBarInfo = { 0xF048A6, };

#define ALSA_SNDOUT_DEC_NUM    4
#define ALSA_SNDOUT_MIX_NUM    8
#define ALSA_SNDOUT_INPUT_NUM  (ALSA_SNDOUT_DEC_NUM + ALSA_SNDOUT_MIX_NUM)
#define ALSA_DRV_DEC_NUM_OFFSET 2
#define ALSA_DELAY_MIN 0
#define ALSA_INPUT_DELAY_MAX 250
#define ALSA_OUTPUT_DELAY_MAX 400
#define ALSA_INTEGER_MAX 0x7FFFFFFF
#define ALSA_INTEGER_GAIN_MAX 0x0FFFFFFF        /* +30dB, 0xFCFB724 */

typedef enum
{
    ALSA_SNDOUT_OUTPUT_SPK,
    ALSA_SNDOUT_OUTPUT_OPTIC,
    ALSA_SNDOUT_OUTPUT_OPTIC_LG,
    ALSA_SNDOUT_OUTPUT_BLUETOOTH,
    ALSA_SNDOUT_OUTPUT_HP,
    ALSA_SNDOUT_OUTPUT_ARC,
    ALSA_SNDOUT_OUTPUT_WISA,
    ALSA_SNDOUT_OUTPUT_SE_BT,
    ALSA_SNDOUT_OUTPUT_CAPTURE,
    ALSA_SNDOUT_OUTPUT_SE_ARC,
    ALSA_SNDOUT_OUTPUT_SE_BT_SUR,
    ALSA_SNDOUT_OUTPUT_MAX
} ALSA_SNDOUT_OUTPUT_TYPE_T;

struct ALSA_SNDOUT_INFO
{
    int gain;
    int mute;
    int delay;
    int freq;
    int modGain;
    int modPcmcvt;
};

static struct ALSA_SNDOUT_INFO gAlsaSndoutInputInfo[ALSA_SNDOUT_INPUT_NUM];
static int gAlsaSndoutLowLatencyInfo[ALSA_SNDOUT_INPUT_NUM];
static struct ALSA_SNDOUT_INFO gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_MAX];

struct ALSA_SNDOUT_GAIN_DURATION_INFO
{
    int gain;
    int duration;
};

static struct ALSA_SNDOUT_GAIN_DURATION_INFO gAlsaSndoutGainDurationInfo[ALSA_SNDOUT_INPUT_NUM];

typedef struct
{
    int optic_output_type;
    int arc_output_type;
} ALSA_SNDOUT_SPDIF_OUTPUT_TYPE_T;

ALSA_SNDOUT_SPDIF_OUTPUT_TYPE_T gAlsaSndoutSpdifOutputType = { SNDOUT_OPTIC_NONE, SNDOUT_ARC_NONE };

struct sndout_convert
{
    int common_output;
    const char *common_name;
    int alsa_output;
    const char *alsa_name;
};

#define define_sndout_convert(common,sndout) {common, #common, sndout, #sndout}
const static struct sndout_convert table_common_to_alsa[] = {
    /* *INDENT-OFF* */
    define_sndout_convert (COMMON_SPK,          ALSA_SNDOUT_OUTPUT_SPK),
    define_sndout_convert (COMMON_OPTIC,        ALSA_SNDOUT_OUTPUT_OPTIC),
    define_sndout_convert (COMMON_OPTIC_LG,     ALSA_SNDOUT_OUTPUT_OPTIC_LG),
    define_sndout_convert (COMMON_BLUETOOTH,    ALSA_SNDOUT_OUTPUT_BLUETOOTH),
    define_sndout_convert (COMMON_HP,           ALSA_SNDOUT_OUTPUT_HP),
    define_sndout_convert (COMMON_ARC,          ALSA_SNDOUT_OUTPUT_ARC),
    define_sndout_convert (COMMON_WISA,         ALSA_SNDOUT_OUTPUT_WISA),
    define_sndout_convert (COMMON_SE_BT,        ALSA_SNDOUT_OUTPUT_SE_BT),
    define_sndout_convert (COMMON_SE_BT_SUR,    ALSA_SNDOUT_OUTPUT_SE_BT_SUR),
    define_sndout_convert (COMMON_CAPTURE,      ALSA_SNDOUT_OUTPUT_CAPTURE),
    define_sndout_convert (COMMON_SE_ARC,       ALSA_SNDOUT_OUTPUT_SE_ARC),
    define_sndout_convert (COMMON_NO_OUTPUT,    ALSA_SNDOUT_OUTPUT_MAX),
    {},
    /* *INDENT-ON* */
};

#define LX_AUD_MASTER_OUTPUT_OTHERS (LX_AUD_MASTER_OUTPUT_MAX + 1)
const static struct sndout_convert table_common_to_master[] = {
    /* *INDENT-OFF* */
    define_sndout_convert (COMMON_SPK,          LX_AUD_MASTER_OUTPUT_SPEAKER),
    define_sndout_convert (COMMON_OPTIC,        LX_AUD_MASTER_OUTPUT_SPDIF),
    define_sndout_convert (COMMON_OPTIC_LG,     LX_AUD_MASTER_OUTPUT_SPDIF),
    define_sndout_convert (COMMON_BLUETOOTH,    LX_AUD_MASTER_OUTPUT_OTHERS),
    define_sndout_convert (COMMON_HP,           LX_AUD_MASTER_OUTPUT_HP),
    define_sndout_convert (COMMON_ARC,          LX_AUD_MASTER_OUTPUT_ARC),
    define_sndout_convert (COMMON_WISA,         LX_AUD_MASTER_OUTPUT_OTHERS),
    define_sndout_convert (COMMON_SE_BT,        LX_AUD_MASTER_OUTPUT_OTHERS),
    define_sndout_convert (COMMON_SE_BT_SUR,    LX_AUD_MASTER_OUTPUT_OTHERS),
    define_sndout_convert (COMMON_CAPTURE,      LX_AUD_MASTER_OUTPUT_OTHERS),
    define_sndout_convert (COMMON_SE_ARC,       LX_AUD_MASTER_OUTPUT_ARC),
    {},
    /* *INDENT-ON* */
};

const static struct sndout_convert table_optic[] = {
    /* *INDENT-OFF* */
    define_sndout_convert (SNDOUT_OPTIC_PCM,            LX_AUD_MASTER_IEC_OUT_PCM),
    define_sndout_convert (SNDOUT_OPTIC_AUTO,           LX_AUD_MASTER_IEC_OUT_ES),
    define_sndout_convert (SNDOUT_OPTIC_AUTO_AAC,       LX_AUD_MASTER_IEC_OUT_ES),
    define_sndout_convert (SNDOUT_OPTIC_HALF_AUTO,      LX_AUD_MASTER_IEC_OUT_ES),
    define_sndout_convert (SNDOUT_OPTIC_HALF_AUTO_AAC,  LX_AUD_MASTER_IEC_OUT_ES),
    define_sndout_convert (SNDOUT_OPTIC_FORCED_AC3_5_1, LX_AUD_MASTER_IEC_OUT_FIXED_DD),
    define_sndout_convert (SNDOUT_OPTIC_BYPASS,         LX_AUD_MASTER_IEC_OUT_BYPASS),
    define_sndout_convert (SNDOUT_OPTIC_BYPASS_AAC,     LX_AUD_MASTER_IEC_OUT_BYPASS),
    {SNDOUT_OPTIC_NONE, "SNDOUT_OPTIC_NONE", -1, ""},
    {},
    /* *INDENT-ON* */
};

const static struct sndout_convert table_arc[] = {
    /* *INDENT-OFF* */
    define_sndout_convert (SNDOUT_ARC_PCM,                  LX_AUD_MASTER_IEC_OUT_PCM),
    define_sndout_convert (SNDOUT_ARC_AUTO,                 LX_AUD_MASTER_IEC_OUT_ES),
    define_sndout_convert (SNDOUT_ARC_AUTO_AAC,             LX_AUD_MASTER_IEC_OUT_ES),
    define_sndout_convert (SNDOUT_ARC_AUTO_EAC3,            LX_AUD_MASTER_IEC_OUT_DDP),
    define_sndout_convert (SNDOUT_ARC_AUTO_EAC3_AAC,        LX_AUD_MASTER_IEC_OUT_DDP),
    define_sndout_convert (SNDOUT_ARC_HALF_AUTO,            LX_AUD_MASTER_IEC_OUT_ES),
    define_sndout_convert (SNDOUT_ARC_HALF_AUTO_AAC,        LX_AUD_MASTER_IEC_OUT_ES),
    define_sndout_convert (SNDOUT_ARC_HALF_AUTO_EAC3,       LX_AUD_MASTER_IEC_OUT_DDP),
    define_sndout_convert (SNDOUT_ARC_HALF_AUTO_EAC3_AAC,   LX_AUD_MASTER_IEC_OUT_DDP),
    define_sndout_convert (SNDOUT_ARC_FORCED_AC3,           LX_AUD_MASTER_IEC_OUT_FIXED_DD),
    define_sndout_convert (SNDOUT_ARC_FORCED_EAC3,          LX_AUD_MASTER_IEC_OUT_FIXED_DDP),
    define_sndout_convert (SNDOUT_ARC_BYPASS,               LX_AUD_MASTER_IEC_OUT_BYPASS),
    define_sndout_convert (SNDOUT_ARC_BYPASS_AAC,           LX_AUD_MASTER_IEC_OUT_BYPASS),
    define_sndout_convert (SNDOUT_ARC_BYPASS_EAC3,          LX_AUD_MASTER_IEC_OUT_BYPASS_DDP),
    define_sndout_convert (SNDOUT_ARC_BYPASS_EAC3_AAC,      LX_AUD_MASTER_IEC_OUT_BYPASS_DDP),
    define_sndout_convert (SNDOUT_ARC_BYPASS_EAC3_MPEG4_AAC,LX_AUD_MASTER_IEC_OUT_BYPASS_MPEG4_AAC),
    {SNDOUT_ARC_NONE, "SNDOUT_ARC_NONE", -1, ""},
    {},
    /* *INDENT-ON* */
};

static int convert_master_to_alsa_index (int master_index)
{
    int alsa_index = 0;

    //for mixer index
    if (master_index >= (ALSA_SNDOUT_DEC_NUM - ALSA_DRV_DEC_NUM_OFFSET))
        alsa_index = master_index + ALSA_DRV_DEC_NUM_OFFSET;
    else                        //for decoder index
        alsa_index = master_index;

    return alsa_index;
}

static int convert_type (int from, const struct sndout_convert *table)
{
    for (; table->common_name; table++)
    {
        if (table->common_output == from)
        {
            if (table != table_common_to_alsa)
                noti ("from %s(0x%x) --> to %s(0x%x)\n", table->common_name,
                    table->common_output, table->alsa_name, table->alsa_output);
            return table->alsa_output;
        }
    }

    error ("invalid parameter: 0x%x\n", from);
    return -1;
}

static ALSA_SNDOUT_OUTPUT_TYPE_T alsa_convert_sndout_output (common_output_ext_type_t output)
{
    int ret;
    ret = convert_type (output, table_common_to_alsa);
    if (ret < 0)
        return ALSA_SNDOUT_OUTPUT_MAX;
    return ret;
}

static int sndout_convert_output (common_output_ext_type_t output)
{
    return convert_type (output, table_common_to_master);
}

static int sndout_convert_index (common_input_ext_type_t input, int port_num)
{
    int alsa_index = -1;

    switch (input)
    {
        case COMMON_INPUT_ADEC:
            if (port_num >= ALSA_DRV_DEC_NUM_OFFSET)
                return -1;
            alsa_index = port_num;
            break;
        case COMMON_INPUT_AMIXER:
            alsa_index = port_num + ALSA_SNDOUT_DEC_NUM;
            if (alsa_index >= ALSA_SNDOUT_INPUT_NUM)
                return -1;
            break;
        case COMMON_NO_INPUT:
        default:
            error ("input number wrong [0x%x] !!!\n", input);
            return -1;
    }

    if (input == COMMON_INPUT_ADEC)
        info ("COMMON_INPUT_ADEC port %d --> alsa_index %d\n", port_num, alsa_index);
    else if (input == COMMON_INPUT_AMIXER)
        info ("COMMON_INPUT_AMIXER port %d --> alsa_index %d\n", port_num, alsa_index);

    return alsa_index;
}

static int sndout_convert_input (common_input_ext_type_t input, int port_num)
{
    int master_index = -1;

    switch (input)
    {
        case COMMON_INPUT_ADEC:
            if (port_num >= ALSA_DRV_DEC_NUM_OFFSET)
                return -1;
            master_index = port_num;
            break;
        case COMMON_INPUT_AMIXER:
            master_index = port_num + ALSA_SNDOUT_DEC_NUM - ALSA_DRV_DEC_NUM_OFFSET;
            if (master_index >= ALSA_SNDOUT_INPUT_NUM)
                return -1;
            break;
        case COMMON_NO_INPUT:
        default:
            error ("input number wrong [0x%x] !!!\n", input);
            return -1;
    }

    if (input == COMMON_INPUT_ADEC)
        info ("COMMON_INPUT_ADEC port %d --> master_index %d\n", port_num, master_index);
    else if (input == COMMON_INPUT_AMIXER)
        info ("COMMON_INPUT_AMIXER port %d --> master_index %d\n", port_num, master_index);

    return master_index;
}

static SINT32 sndout_convert_optic_output_type (int optic_output_type)
{
    return convert_type (optic_output_type, table_optic);
}

static LX_AUD_MASTER_IEC_OUT_ENCODED_T _encoderoutput_optic_auto (LX_AUD_INPUT_T input,
    LX_AUD_CODEC_T codec)
{
    LX_AUD_MASTER_IEC_OUT_ENCODED_T encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;

    switch (codec)
    {
        case LX_AUD_CODEC_AAC:
        case LX_AUD_CODEC_AC3:
        case LX_AUD_CODEC_EAC3_ATMOS:
        case LX_AUD_CODEC_AC4:
        case LX_AUD_CODEC_MPEG_H:
        case LX_AUD_CODEC_OPUS:
        case LX_AUD_CODEC_MAT:
            encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_DD;
            break;

        case LX_AUD_CODEC_DTS_M6:
            encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_DTS;
            break;

        default:
            encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;
            break;
    }

    return encoderOutput;
}

static LX_AUD_MASTER_IEC_OUT_ENCODED_T _encoderoutput_optic_bypass (LX_AUD_INPUT_T input,
    LX_AUD_CODEC_T codec)
{
    LX_AUD_MASTER_IEC_OUT_ENCODED_T encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;

    switch (codec)
    {
        case LX_AUD_CODEC_AC3:
        case LX_AUD_CODEC_DTS_M6:
            encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS;
            break;

        case LX_AUD_CODEC_AAC:
        case LX_AUD_CODEC_EAC3_ATMOS:
        case LX_AUD_CODEC_AC4:
        case LX_AUD_CODEC_MPEG_H:
        case LX_AUD_CODEC_OPUS:
        case LX_AUD_CODEC_MAT:
            encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_DD;
            break;

        default:
            encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;
            break;
    }

    return encoderOutput;
}

static LX_AUD_MASTER_IEC_OUT_ENCODED_T sndout_convert_optic_encoder_type (int optic_output_type,
    LX_AUD_INPUT_T input, LX_AUD_CODEC_T codec)
{
    LX_AUD_MASTER_IEC_OUT_ENCODED_T encoderOutput;

    switch (optic_output_type)
    {
        case SNDOUT_OPTIC_AUTO:
        case SNDOUT_OPTIC_HALF_AUTO:
            encoderOutput = _encoderoutput_optic_auto (input, codec);
            break;
        case SNDOUT_OPTIC_AUTO_AAC:
        case SNDOUT_OPTIC_HALF_AUTO_AAC:
            if (codec == LX_AUD_CODEC_AAC && input != LX_AUD_INPUT_SYSTEM)
                encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_AAC;
            else
                encoderOutput = _encoderoutput_optic_auto (input, codec);
            break;

        case SNDOUT_OPTIC_FORCED_AC3_5_1:
            encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_DD;
            break;
        case SNDOUT_OPTIC_BYPASS:
            encoderOutput = _encoderoutput_optic_bypass (input, codec);
            break;

        case SNDOUT_OPTIC_BYPASS_AAC:
            if (codec == LX_AUD_CODEC_AAC && input != LX_AUD_INPUT_SYSTEM)
                encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS;
            else
                encoderOutput = _encoderoutput_optic_bypass (input, codec);
            break;

        case SNDOUT_OPTIC_PCM:
        default:
            encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;
            break;
    }

    info ("done. optic_output_type %d codec %d encoderOutput %d\n", optic_output_type, codec,
        encoderOutput);

    return encoderOutput;
}

static SINT32 sndout_convert_arc_output_type (int arc_output_type)
{
    return convert_type (arc_output_type, table_arc);
}

static LX_AUD_MASTER_IEC_OUT_ENCODED_T _encoderoutput_arc_auto_eac3 (LX_AUD_INPUT_T input,
    LX_AUD_CODEC_T codec)
{
    LX_AUD_MASTER_IEC_OUT_ENCODED_T encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;

    if (codec == LX_AUD_CODEC_EAC3_ATMOS || codec == LX_AUD_CODEC_AC4 || codec == LX_AUD_CODEC_MAT)
        encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_DDP;
    else
        encoderOutput = _encoderoutput_optic_auto (input, codec);

    return encoderOutput;
}

static LX_AUD_MASTER_IEC_OUT_ENCODED_T _encoderoutput_arc_bypass_eac3 (LX_AUD_INPUT_T input,
    LX_AUD_CODEC_T codec)
{
    LX_AUD_MASTER_IEC_OUT_ENCODED_T encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;

    if (codec == LX_AUD_CODEC_EAC3_ATMOS)
        encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS;
    else if (codec == LX_AUD_CODEC_AC4 || codec == LX_AUD_CODEC_MAT)
        encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_DDP;
    else
        encoderOutput = _encoderoutput_optic_bypass (input, codec);

    return encoderOutput;
}

static LX_AUD_MASTER_IEC_OUT_ENCODED_T sndout_convert_arc_encoder_type (int arc_output_type,
    LX_AUD_INPUT_T input, LX_AUD_CODEC_T codec)
{
    LX_AUD_MASTER_IEC_OUT_ENCODED_T encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;

    switch (arc_output_type)
    {
        case SNDOUT_ARC_AUTO:
        case SNDOUT_ARC_HALF_AUTO:
            encoderOutput = _encoderoutput_optic_auto (input, codec);
            break;
        case SNDOUT_ARC_AUTO_EAC3:
        case SNDOUT_ARC_HALF_AUTO_EAC3:
            encoderOutput = _encoderoutput_arc_auto_eac3 (input, codec);
            break;

        case SNDOUT_ARC_AUTO_AAC:
        case SNDOUT_ARC_HALF_AUTO_AAC:
            if (codec == LX_AUD_CODEC_AAC && input != LX_AUD_INPUT_SYSTEM)
                encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_AAC;
            else
                encoderOutput = _encoderoutput_optic_auto (input, codec);
            break;

        case SNDOUT_ARC_AUTO_EAC3_AAC:
        case SNDOUT_ARC_HALF_AUTO_EAC3_AAC:
            if (codec == LX_AUD_CODEC_AAC && input != LX_AUD_INPUT_SYSTEM)
                encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_AAC;
            else
                encoderOutput = _encoderoutput_arc_auto_eac3 (input, codec);
            break;

        case SNDOUT_ARC_FORCED_AC3:
            encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_DD;
            break;

        case SNDOUT_ARC_FORCED_EAC3:
            encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_DDP;
            break;

        case SNDOUT_ARC_BYPASS:
            encoderOutput = _encoderoutput_optic_bypass (input, codec);
            break;

        case SNDOUT_ARC_BYPASS_AAC:
        case SNDOUT_ARC_BYPASS_EAC3_MPEG4_AAC:
            if (codec == LX_AUD_CODEC_AAC && input != LX_AUD_INPUT_SYSTEM)
                encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS;
            else
                encoderOutput = _encoderoutput_optic_bypass (input, codec);
            break;

        case SNDOUT_ARC_BYPASS_EAC3:
            encoderOutput = _encoderoutput_arc_bypass_eac3 (input, codec);
            break;

        case SNDOUT_ARC_BYPASS_EAC3_AAC:
            if (codec == LX_AUD_CODEC_AAC && input != LX_AUD_INPUT_SYSTEM)
                encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS;
            else
                encoderOutput = _encoderoutput_arc_bypass_eac3 (input, codec);
            break;

        case SNDOUT_ARC_PCM:
        default:
            encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;
            break;
    }

    info ("done. arc_output_type %d codec %d encoderOutput %d\n", arc_output_type, codec,
        encoderOutput);

    return encoderOutput;
}

void sndout_disconnect_pass_through (int master_index, LX_AUD_MASTER_OUTPUT_T master_output)
{
    AUD_OUT_CTRL_MODULE_T *pOutCtrlMod = &(_gMasterInfo.outCtrlMod[master_output]);
    int mainoutput = 0;

    AUDIO_GetMainAudioIndex (&mainoutput);

    if (master_index != mainoutput)
        return;

    if ((spdif_bypass == true && master_output == LX_AUD_MASTER_OUTPUT_SPDIF)
        || (arc_bypass == true && master_output == LX_AUD_MASTER_OUTPUT_ARC))
    {
        info ("master_index(%d), master_output(%s), spdif_bypass(%s), arc_bypass(%s)\n",
            master_index,
            (master_output == LX_AUD_MASTER_OUTPUT_SPDIF) ? "LX_AUD_MASTER_OUTPUT_SPDIF" :
            "LX_AUD_MASTER_OUTPUT_ARC",
            (spdif_bypass == true) ? "ON" : "OFF", (arc_bypass == true) ? "ON" : "OFF");

        AUDIO_DisconnectOutputIndex (pOutCtrlMod->connect_dev, master_index, master_output);

        if (spdif_bypass == true && master_output == LX_AUD_MASTER_OUTPUT_SPDIF)
            spdif_bypass = false;

        if (arc_bypass == true && master_output == LX_AUD_MASTER_OUTPUT_ARC)
            arc_bypass = false;
    }
}

void sndout_adjust_audio_guidance_gain (int master_index)
{
    bool drc_rf_mode = false;
    unsigned int volume = 0x800000;

    if (master_index < 0 || master_index > AUDIO_GUIDANCE_MASTER_INDEX)
    {
        error ("invalid audio master index %d .\n", master_index);
        return;
    }

    if (master_index >= 0)
        volume =
            gAlsaSndoutInputInfo[convert_master_to_alsa_index (AUDIO_GUIDANCE_MASTER_INDEX)].gain;

    drc_rf_mode = decoder_get_drc_rf_mode ();

    if (drc_rf_mode)
    {
        if (volume <= GAIN_MIN)
            volume = GAIN_MIN;
        else
            volume = ((unsigned long long) volume * (unsigned long long) GAIN_MINUS_8DB) >> 23;
    }

    AUDIO_SetInputVolume (AUDIO_GUIDANCE_MASTER_INDEX, volume);

    info ("Audio Guidance Gain : index %d gain %d \n", AUDIO_GUIDANCE_MASTER_INDEX, volume);
    return;
}

int sndout_get_main_audio_master_index (void)
{
    return alsa_sndout_main_audio_index;
}

int sndout_get_alsa_low_latencyinfo (common_input_ext_type_t input_type, int input_port)
{
    int alsa_index = 0;
    alsa_index = sndout_convert_index (input_type, input_port);
    if (alsa_index < 0)
    {
        error ("invalid alsa index(%d)\n", alsa_index);
        return -1;
    }

    debug ("low_latency_mode[0x%d:%d] = %d\n", input_type, input_port,
        gAlsaSndoutLowLatencyInfo[alsa_index]);
    return gAlsaSndoutLowLatencyInfo[alsa_index];
}

static int sndout_open_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = COMMON_OUTPUT_MAX;
    return 0;
}

static int sndout_open (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    struct alsa_sndout_info *sndoutInfo;
    common_output_ext_type_t output = COMMON_NO_OUTPUT;
    int master_output;

    output = ucontrol->value.integer.value[0];

    master_output = sndout_convert_output (output);
    if (master_output < 0)
    {
        error ("invalid output(0x%x)\n", output);
        return -(EINVAL);
    }

    list_for_each_entry (sndoutInfo, &alsa_sndout_list, list)
    {
        if (sndoutInfo->output == output)
        {
            error ("sndout_open failed. already used output 0x%x.", output);
            return -(EALREADY);
        }
    }

    sndoutInfo = kcalloc (1, sizeof (struct alsa_sndout_info), GFP_KERNEL);
    if (!sndoutInfo)
    {
        error ("no mem\n");
        return -(EBUSY);
    }

    sndoutInfo->output = output;

    list_add_tail (&sndoutInfo->list, &alsa_sndout_list);

    _gSndOutOpenedOutput |= output;
    _gSndOutCloseOutput = COMMON_NO_OUTPUT;

    noti ("output 0x%x opened.\n", sndoutInfo->output);

    return 0;
}

static int sndout_open_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    ucontrol->value.integer.value[0] = _gSndOutOpenedOutput;

    noti ("opened output 0x%lx.\n", ucontrol->value.integer.value[0]);

    return 0;
}

static int sndout_close (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    common_output_ext_type_t output = COMMON_NO_OUTPUT;
    int master_output = 0;
    struct alsa_sndout_info *sndoutInfo = NULL;
    bool isOutput = FALSE;
    struct alsa_sndout_connect_info *sndoutConnectInfo = NULL, *nextSndoutConnectInfo = NULL;

    output = ucontrol->value.integer.value[0];

    master_output = sndout_convert_output (output);
    if (master_output < 0)
    {
        error ("invalid output(0x%x)\n", output);
        return -(EINVAL);
    }

    list_for_each_entry (sndoutInfo, &alsa_sndout_list, list)
    {
        if (sndoutInfo->output == output)
        {
            isOutput = TRUE;
            break;
        }
    }

    if (!isOutput)
    {
        error ("can not find output\n");
        return -(EALREADY);
    }

    AUDIO_RestartLock (__func__, __LINE__);

    list_for_each_entry_safe (sndoutConnectInfo, nextSndoutConnectInfo, &alsa_sndout_connect_list,
        list)
    {
        int master_index = 0;

        if (sndoutConnectInfo->output == output)
        {
            int mainoutput = 0;

            AUDIO_GetMainAudioIndex (&mainoutput);

            master_index =
                sndout_convert_input (sndoutConnectInfo->input, sndoutConnectInfo->port_number);

            if (master_output < LX_AUD_MASTER_OUTPUT_MAX)
            {
                AUD_OUT_CTRL_MODULE_T *pOutCtrlMod = &(_gMasterInfo.outCtrlMod[master_output]);

                AUDIO_DisconnectOutputIndex (pOutCtrlMod->connect_dev, master_index, master_output);
                if (output == COMMON_OPTIC)
                {
                    if (arc_bypass == false)
                        decoder_config_output (mainoutput, ON);

                    spdif_bypass = false;
                }
                else if (output == COMMON_ARC)
                {
                    if (spdif_bypass == false)
                        decoder_config_output (mainoutput, ON);

                    arc_bypass = false;
                }
            }

            list_del (&sndoutConnectInfo->list);
            kfree (sndoutConnectInfo);
        }
    }

    list_del (&sndoutInfo->list);
    kfree (sndoutInfo);

    AUDIO_RestartUnlock (__func__, __LINE__);

    _gSndOutOpenedOutput &= ~output;
    _gSndOutCloseOutput |= output;

    noti ("output 0x%x closed.\n", output);

    return 0;
}

static int sndout_close_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    ucontrol->value.integer.value[0] = _gSndOutCloseOutput;

    noti ("closed output 0x%lx.\n", ucontrol->value.integer.value[0]);

    return 0;
}

static void sndout_lgse_downmix_decoder (bool bDownmix)
{
    bool bAudioDecoderStopCalled[ALSA_ADEC_MAX] = { FALSE, FALSE };
    int i;

    {
        bool curDownmix = KDRV_AUDIO_IsSetSEDownmix ();
        bool bDownmixed = KDRV_AUDIO_IsSEDownmixed ();

        info ("cur downmix = %d, new downmix = %d downmixed = %d\n", curDownmix, bDownmix,
            bDownmixed);
        info ("enc_status(%d), enc_dec_idx(%d)\n", _gAlsaCaptureInfo.enc_info.status,
            _gAlsaCaptureInfo.enc_info.dec_idx);

        if (curDownmix != bDownmix || bDownmixed == FALSE)
        {
            for (i = 0; i < ALSA_ADEC_MAX; i++)
            {
                if ((decoder_info[i].is_started) == TRUE &&
                    ((_gAlsaCaptureInfo.enc_info.status != 1)
                        || (_gAlsaCaptureInfo.enc_info.dec_idx != i)))
                {
                    decoder_stop (i);
                    bAudioDecoderStopCalled[i] = TRUE;
                }
            }
        }
    }

    KDRV_AUDIO_SetSeDownmix (bDownmix);

    {
        for (i = 0; i < ALSA_ADEC_MAX; i++)
        {
            if (bAudioDecoderStopCalled[i] == TRUE)
            {
                decoder_start (i);
                bAudioDecoderStopCalled[i] = FALSE;
            }
        }
    }
}

static int sndout_connect_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 9;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = COMMON_OUTPUT_MAX;
    return 0;
}

bool _gbDefaultConnectHP = FALSE;

static bool sndout_input_connected_any (common_input_ext_type_t input, int portnumber)
{
    struct alsa_sndout_connect_info *sndoutConnectInfo = NULL;
    list_for_each_entry (sndoutConnectInfo, &alsa_sndout_connect_list, list)
    {
        if (sndoutConnectInfo->input == input && sndoutConnectInfo->port_number == portnumber)
            return true;
    }
    return false;
}

bool sndout_output_connected_any (common_output_ext_type_t output)
{
    struct alsa_sndout_connect_info *sndoutConnectInfo = NULL;
    list_for_each_entry (sndoutConnectInfo, &alsa_sndout_connect_list, list)
    {
        if (sndoutConnectInfo->output == output)
            return true;
    }
    return false;
}

static void sndout_default_settings (void)
{
#define DEFAULT_MIXER_VOLUME 0

    int i;
    LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T connectOutput = { };
    LX_AUD_MASTER_CONFIG_SPK_OUTPUT_T spkOutputConfig = { };
    LX_AUD_MASTER_LGSE_MODE_T lgseMode = { };

    spkOutputConfig.samplingFreq = 48000;
    spkOutputConfig.spkOutput = LX_AUD_MASTER_SPK_PCM;
    spkOutputConfig.ui32I2SNum = _gSndOutSpkOutputNum;

    AUDIO_SetSpeakerOutput (&_gMasterInfo, &spkOutputConfig);

    lgseMode.output = LX_AUD_MASTER_OUTPUT_HP;
    AUDIO_SetLGSEMode (&lgseMode);

    connectOutput.output = LX_AUD_MASTER_OUTPUT_HP;
    (void) AUDIO_ConnectOutputIndex (_gMasterInfo.alloc_dev, &connectOutput);
    _gbDefaultConnectHP = TRUE;

    for (i = 0; i < MAX_IN_PORT; i++)
    {
        // input
        LX_AUD_MASTER_CONFIG_MIXER_VOLUME_T mixerVolumeConfig = { };

        AUDIO_SetInputMute (i, gAlsaSndoutInputInfo[i].mute, LX_AUD_DEV_OUT_PCM);

        if (i < DEV_DEC_NUM)
            AUDIO_SetInputMute (i, gAlsaSndoutInputInfo[i].mute, LX_AUD_DEV_OUT_ES);

        // mixer
        mixerVolumeConfig.mixer = LX_AUD_MASTER_MIXER_0;
        mixerVolumeConfig.ui32Port = i;
        mixerVolumeConfig.ui32Volume = DEFAULT_MIXER_VOLUME;
        AUDIO_SetMixerVolume (&mixerVolumeConfig);
    }

    for (i = 0; i < LX_AUD_MASTER_OUTPUT_MAX; i++)
    {
        // output
        LX_AUD_MASTER_CONFIG_MUTE_T muteConfig;
        muteConfig.output = i;
        muteConfig.ui32Mute = gAlsaSndoutOutputInfo[i].mute;
        AUDIO_SetMute (&_gMasterInfo, &muteConfig);
    }

    AUDIO_SetSeParamIndex (LX_AUD_MASTER_SE_ID_1, LX_AUD_MASTER_SE_PARAM_SPK_BTSUR_BT);
}

static void sndout_es_input_mute (int master_index, bool bConnected, bool bMuteOn)
{
    if (bConnected && !bMuteOn)
        AUDIO_SetInputMute (master_index, FALSE, LX_AUD_DEV_OUT_ES);
    else
        AUDIO_SetInputMute (master_index, TRUE, LX_AUD_DEV_OUT_ES);
}

static int sndout_connect (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    common_output_ext_type_t output = COMMON_NO_OUTPUT;
    common_input_ext_type_t input = COMMON_NO_INPUT;
    int portnumber = 0;
    struct alsa_sndout_info *sndoutInfo = NULL;
    bool isOutputOpen = FALSE;
    int ret = 0;

    struct alsa_sndout_connect_info *sndoutConnectInfo = NULL;

    int master_output = LX_AUD_MASTER_OUTPUT_MAX;
    LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T outputConnectIndex = { };
    LX_AUD_MASTER_LGSE_MODE_T lgseMode = { };
    int master_index = 0;
    UINT32 useSE = 0;

    LX_AUD_MASTER_SOUNDBAR_T soundbarparam = { FALSE, FALSE, FALSE, FALSE, FALSE };

    output = ucontrol->value.integer.value[0];
    input = ucontrol->value.integer.value[1];
    portnumber = ucontrol->value.integer.value[2];

    master_index = sndout_convert_input (input, portnumber);
    master_output = sndout_convert_output (output);
    if (!_gbDefaultConnectHP)
        sndout_default_settings ();

    if (master_output < 0)
    {
        error ("invalid output(0x%x)\n", output);
        return -(EINVAL);
    }
    if (master_index < 0)
    {
        error ("invalid input(input:0x%x, port:%d)\n", input, portnumber);
        return -(EINVAL);
    }

    // check if master_index or master_output is not open
    list_for_each_entry (sndoutInfo, &alsa_sndout_list, list)
    {
        if (sndoutInfo->output == output)
        {
            isOutputOpen = TRUE;
            break;
        }
    }

    if (!isOutputOpen)
    {
        error ("can not find output\n");
        return -(EACCES);
    }

    AUDIO_RestartLock (__func__, __LINE__);

    // if SE_BT output is connected first time, then set SE param index
    if ((output == COMMON_SE_BT || output == COMMON_SE_BT_SUR)
        && !sndout_output_connected_any (output))
    {
        noti ("set SPK's SE param index to %d\n", LX_AUD_MASTER_SE_PARAM_SPK_BT_SPK);
        AUDIO_SetSeParamIndex (LX_AUD_MASTER_SE_ID_0, LX_AUD_MASTER_SE_PARAM_SPK_BT_SPK);
        if (output == COMMON_SE_BT)
            AUDIO_SetSeParamIndex (LX_AUD_MASTER_SE_ID_1, LX_AUD_MASTER_SE_PARAM_SPK_BT_BT);
        else
            AUDIO_SetSeParamIndex (LX_AUD_MASTER_SE_ID_1, LX_AUD_MASTER_SE_PARAM_SPK_BTSUR_BT);

        // if speaker output is connected, reconnect speaker output
        if (sndout_output_connected_any (COMMON_SPK) && (master_index >= 0))
        {
            noti ("re-connect SPK output\n");
            _lgse_mode_connect_output (LX_AUD_MASTER_OUTPUT_SPEAKER,
                gLgseDownmix[LX_AUD_MASTER_SE_PARAM_SPK_BT_SPK],
                _gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK_BT_SPK]);
        }

        soundbarparam.ui32BTSurroundOnOff = TRUE;
        AUDIO_EnableSoundBar (&_gMasterInfo, soundbarparam);
    }

    if (master_output == LX_AUD_MASTER_OUTPUT_SPEAKER)
    {
        int se_param_index = LX_AUD_MASTER_SE_PARAM_SPK;
        lgseMode.bUseSE = true;

        if (!sndout_output_connected_any (COMMON_SE_BT)
            && !sndout_output_connected_any (COMMON_SE_BT_SUR))
            se_param_index = LX_AUD_MASTER_SE_PARAM_SPK;
        else
            se_param_index = LX_AUD_MASTER_SE_PARAM_SPK_BT_SPK;
        noti ("se param index is %d\n", se_param_index);

        if (_gLgseMode[se_param_index] == LGSE_MODE_LGSE_ATMOS)
            lgseMode.bUseDAP = true;
        else if (_gLgseMode[se_param_index] == LGSE_MODE_LGSE_AISOUND)
            lgseMode.bUseAISE = true;
    }

    // if OPTIC LG output is connected first time, then enable sound bar mode
    if (output == COMMON_OPTIC_LG && !sndout_output_connected_any (output))
    {
        soundbarparam.ui32SoundBarOnOff = TRUE;
        AUDIO_EnableSoundBar (&_gMasterInfo, soundbarparam);
    }

    // if BLUETOOTH/CAPTURE output is connected first time, then enable sound bar mode
    if ((output == COMMON_BLUETOOTH || output == COMMON_CAPTURE)
        && !sndout_output_connected_any (output))
    {
        soundbarparam.ui32BlueToothOnOff = TRUE;
        AUDIO_EnableSoundBar (&_gMasterInfo, soundbarparam);
    }

    // if WISA output is connected first time, then enable sound bar mode
    if (output == COMMON_WISA && !sndout_output_connected_any (output))
    {
        soundbarparam.ui32WisaSpkOnOff = TRUE;
        AUDIO_EnableSoundBar (&_gMasterInfo, soundbarparam);
    }

    // if SE_ARC output is connected first time, then set SE param index
    if (output == COMMON_SE_ARC && !sndout_output_connected_any (output))
    {
        info ("set ARC's SE param index to %d\n", LX_AUD_MASTER_SE_PARAM_SPK_ARC);
        AUDIO_SetSeParamIndex (LX_AUD_MASTER_SE_ID_0, LX_AUD_MASTER_SE_PARAM_SPK_ARC);
        AUDIO_SetDapParamIndex (LX_AUD_MASTER_DAP_PARAM_SPK_ARC);

        lgseMode.output = LX_AUD_MASTER_OUTPUT_ARC;
        lgseMode.bUseSE = true;
        if (_gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK_ARC] == LGSE_MODE_LGSE_ATMOS)
            lgseMode.bUseDAP = true;
        else if (_gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK_ARC] == LGSE_MODE_LGSE_AISOUND)
            lgseMode.bUseAISE = true;

        AUDIO_SetLGSEMode (&lgseMode);
    }

    // if ARC output, set LGSEMode as default.
    if (output == COMMON_ARC)
    {
        lgseMode.output = LX_AUD_MASTER_OUTPUT_ARC;

        AUDIO_SetLGSEMode (&lgseMode);
    }

    if ((master_output <= LX_AUD_MASTER_OUTPUT_OTHERS) && (master_index >= 0))
    {
        LX_AUD_MASTER_OUTPUT_CONNECT_CONFIG_T outputConnectConfig = { };

        list_for_each_entry (sndoutConnectInfo, &alsa_sndout_connect_list, list)
        {
            if (sndoutConnectInfo->output == output
                && sndoutConnectInfo->input == input
                && sndoutConnectInfo->port_number == portnumber)
            {
                error ("already connected (output:0x%x, input:0x%x, port:0x%x).", output, input,
                    portnumber);
                ret = -(EALREADY);
                goto exit;
            }
        }

        if (output == COMMON_SPK && !sndout_output_connected_any (output))
        {
            if (_gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK] == LGSE_MODE_LGSE_ONLY)
                sndout_lgse_downmix_decoder (gLgseDownmix[LX_AUD_MASTER_SE_PARAM_SPK]);
            else
                sndout_lgse_downmix_decoder (TRUE);
        }
        else if (output == COMMON_SE_ARC && !sndout_output_connected_any (output))
        {
            if (_gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK_ARC] == LGSE_MODE_LGSE_ONLY)
                sndout_lgse_downmix_decoder (gLgseDownmix[LX_AUD_MASTER_SE_PARAM_SPK_ARC]);
            else
                sndout_lgse_downmix_decoder (TRUE);
        }
        else if ((output == COMMON_BLUETOOTH || output == COMMON_CAPTURE)
            && !sndout_output_connected_any (output))
            sndout_lgse_downmix_decoder (FALSE);

        sndoutConnectInfo = kcalloc (1, sizeof (struct alsa_sndout_connect_info), GFP_KERNEL);
        if (!sndoutConnectInfo)
        {
            error ("no mem\n");
            ret = -(EBUSY);
            goto exit;
        }

        sndoutConnectInfo->output = output;
        sndoutConnectInfo->input = input;
        sndoutConnectInfo->port_number = portnumber;

        list_add_tail (&sndoutConnectInfo->list, &alsa_sndout_connect_list);

        if (sndout_input_connected_any (input, portnumber))
        {
            LX_AUD_MASTER_CONFIG_MIXER_VOLUME_T mixerVolumeConfig = { 0, };
            mixerVolumeConfig.mixer = LX_AUD_MASTER_MIXER_0;
            mixerVolumeConfig.ui32Port = master_index;
            mixerVolumeConfig.ui32Volume = 0x800000;
            AUDIO_SetMixerVolume (&mixerVolumeConfig);

            if (input == COMMON_INPUT_ADEC)
                sndout_es_input_mute (master_index, TRUE,
                    gAlsaSndoutInputInfo[convert_master_to_alsa_index (master_index)].mute);
        }

        if (master_output < LX_AUD_MASTER_OUTPUT_MAX)
        {
            if (master_index < DEV_DEC_NUM)
            {
                outputConnectConfig.output = master_output;
                outputConnectConfig.ui32Index = master_index;
                outputConnectConfig.ui32IsConnect = 1;
                AUDIO_SetOutputConnectConfig (&outputConnectConfig);
            }

            /* SPDIF/ARC output */
            if (master_output > LX_AUD_MASTER_OUTPUT_HP)
            {
                sndout_connect_output (master_index);
            }
            /* SPK/HP output */
            else
            {
                lgseMode.output = master_output;
                AUDIO_SetLGSEMode (&lgseMode);
                outputConnectIndex.output = master_output;
                outputConnectIndex.ui32Index = master_index;
                AUDIO_ConnectOutputIndex (_gMasterInfo.alloc_dev, &outputConnectIndex);
            }
        }
    }
    else
    {
        error (" wrong output 0x%x (mst_output=%d), input 0x%x \n", output, master_output, input);
        ret = -(EINVAL);
        goto exit;
    }

    noti ("output 0x%x input 0x%x portnumber %d .\n", output, input, portnumber);
    noti ("master_output %d master_index %d useSE %d .\n", master_output, master_index, useSE);

  exit:
    AUDIO_RestartUnlock (__func__, __LINE__);

    return ret;
}

static int sndout_connect_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    struct alsa_sndout_connect_info *sndoutConnectInfo;
    int index = 1;

    list_for_each_entry_reverse (sndoutConnectInfo, &alsa_sndout_connect_list, list)
    {
        if (sndoutConnectInfo->output != COMMON_NO_OUTPUT
            && sndoutConnectInfo->input != COMMON_NO_INPUT)
        {
            ucontrol->value.integer.value[0] |= sndoutConnectInfo->output;
            ucontrol->value.integer.value[index++] = sndoutConnectInfo->input;
            ucontrol->value.integer.value[index++] = sndoutConnectInfo->port_number;
            noti ("output 0x%x input 0x%x portnumber %d .\n", sndoutConnectInfo->output,
                sndoutConnectInfo->input, sndoutConnectInfo->port_number);
        }
    }

    return 0;
}

struct alsa_sndout_connect_info gPreSndoutDisconnect;

static int sndout_disconnect_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 3;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = COMMON_OUTPUT_MAX;
    return 0;
}

static int sndout_disconnect_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
#if 0
    struct alsa_sndout_connect_info *sndoutConnectInfo;
    int index = 1;

    list_for_each_entry (sndoutConnectInfo, &alsa_sndout_connect_list, list)
    {
        if (sndoutConnectInfo->output != COMMON_NO_OUTPUT
            && sndoutConnectInfo->input != COMMON_NO_INPUT)
        {
            ucontrol->value.integer.value[0] |= sndoutConnectInfo->output;
            ucontrol->value.integer.value[index++] = sndoutConnectInfo->input;
            ucontrol->value.integer.value[index++] = sndoutConnectInfo->port_number;
            noti ("output %d input %d portnumber %d .\n", sndoutConnectInfo->output,
                sndoutConnectInfo->input, sndoutConnectInfo->port_number);
        }
    }
#else
    ucontrol->value.integer.value[0] = gPreSndoutDisconnect.output;
    ucontrol->value.integer.value[1] = gPreSndoutDisconnect.input;
    ucontrol->value.integer.value[2] = gPreSndoutDisconnect.port_number;
    noti ("output 0x%lx input 0x%lx portnumber %ld.\n", ucontrol->value.integer.value[0],
        ucontrol->value.integer.value[1], ucontrol->value.integer.value[2]);
#endif
    return 0;
}

static int sndout_disconnect (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    common_output_ext_type_t output = COMMON_NO_OUTPUT;
    common_input_ext_type_t input = COMMON_NO_INPUT;
    struct alsa_sndout_info *sndoutInfo = NULL;
    bool isOutputOpen = FALSE;
    int portnumber = 0;
    bool isConnect = FALSE;

    struct alsa_sndout_connect_info *sndoutConnectInfo = NULL;

    int master_output = LX_AUD_MASTER_OUTPUT_MAX;
    int master_index = 0;

    LX_AUD_MASTER_SOUNDBAR_T soundbarparam = { FALSE, FALSE, FALSE, FALSE, FALSE };

    output = ucontrol->value.integer.value[0];
    input = ucontrol->value.integer.value[1];
    portnumber = ucontrol->value.integer.value[2];

    master_output = sndout_convert_output (output);
    if (master_output < 0)
    {
        error ("invalid output(0x%x)\n", output);
        return -(EINVAL);
    }

    master_index = sndout_convert_input (input, portnumber);
    if (master_index < 0)
    {
        error ("invalid input(input:0x%x, port:%d)\n", input, portnumber);
        return -(EINVAL);
    }

    // check if master_index or master_output is not open
    list_for_each_entry (sndoutInfo, &alsa_sndout_list, list)
    {
        if (sndoutInfo->output == output)
        {
            isOutputOpen = TRUE;
            break;
        }
    }

    if (!isOutputOpen)
    {
        error ("can not find output\n");
        return -(EACCES);
    }

    list_for_each_entry (sndoutConnectInfo, &alsa_sndout_connect_list, list)
    {
        if (sndoutConnectInfo->output == output
            && sndoutConnectInfo->input == input && sndoutConnectInfo->port_number == portnumber)
        {
            isConnect = TRUE;

            list_del (&sndoutConnectInfo->list);
            kfree (sndoutConnectInfo);

            break;
        }
    }

    if (!isConnect)
    {
        error ("can not find sndoutConnectInfo (output:0x%x, input:0x%x, port:0x%x).", output,
            input, portnumber);
        return -(EALREADY);
    }

    AUDIO_RestartLock (__func__, __LINE__);

    if (!sndout_input_connected_any (input, portnumber))
    {
        LX_AUD_MASTER_CONFIG_MIXER_VOLUME_T mixerVolumeConfig = { 0, };
        mixerVolumeConfig.mixer = LX_AUD_MASTER_MIXER_0;
        mixerVolumeConfig.ui32Port = master_index;
        mixerVolumeConfig.ui32Volume = 0;
        AUDIO_SetMixerVolume (&mixerVolumeConfig);

        if (input == COMMON_INPUT_ADEC)
        {
            sndout_es_input_mute (master_index, FALSE,
                gAlsaSndoutInputInfo[convert_master_to_alsa_index (master_index)].mute);
            sndout_disconnect_pass_through (master_index, master_output);
        }
    }

    // if OPTIC LG or BLUETOOTH or WISA or SE BT or CAPTURE output is not connected with any input,
    // then disable sound bar mode
    if (!sndout_output_connected_any (output) &&
        (output == COMMON_OPTIC_LG || output == COMMON_BLUETOOTH || output == COMMON_WISA ||
            output == COMMON_SE_BT || output == COMMON_SE_BT_SUR || output == COMMON_CAPTURE))
        AUDIO_EnableSoundBar (&_gMasterInfo, soundbarparam);

    if (output != COMMON_HP && !sndout_output_connected_any (output)
        && master_output < LX_AUD_MASTER_OUTPUT_MAX)
    {
        AUD_OUT_CTRL_MODULE_T *pOutCtrlMod = &(_gMasterInfo.outCtrlMod[master_output]);
        int mainoutput = 0;

        AUDIO_GetMainAudioIndex (&mainoutput);

        AUDIO_DisconnectOutputIndex (pOutCtrlMod->connect_dev, master_index, master_output);

        if (output == COMMON_SPK)
            sndout_lgse_downmix_decoder (TRUE);
        else if (output == COMMON_SE_ARC)
            sndout_lgse_downmix_decoder (TRUE);
        else if (output == COMMON_OPTIC)
        {
            if (arc_bypass == false)
                decoder_config_output (mainoutput, ON);

            spdif_bypass = false;
        }
        else if (output == COMMON_ARC)
        {
            if (spdif_bypass == false)
                decoder_config_output (mainoutput, ON);

            arc_bypass = false;
        }
    }
    else
    {
        if ((output == COMMON_BLUETOOTH || output == COMMON_CAPTURE)
            && !sndout_output_connected_any (output))
            sndout_lgse_downmix_decoder (TRUE);
    }

    if ((output == COMMON_SE_BT || output == COMMON_SE_BT_SUR)
        && !sndout_output_connected_any (output))
    {
        info ("set SPK's SE param index to %d\n", LX_AUD_MASTER_SE_PARAM_SPK);
        AUDIO_SetSeParamIndex (LX_AUD_MASTER_SE_ID_0, LX_AUD_MASTER_SE_PARAM_SPK);
        AUDIO_SetDapParamIndex (LX_AUD_MASTER_DAP_PARAM_SPK);

        if (sndout_output_connected_any (COMMON_SPK) && (master_index >= 0))
        {
            noti ("re-connect SPK output\n");

            _lgse_mode_connect_output (LX_AUD_MASTER_OUTPUT_SPEAKER,
                gLgseDownmix[LX_AUD_MASTER_SE_PARAM_SPK], _gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK]);
        }
    }

    if ((output == COMMON_SE_ARC) && !sndout_output_connected_any (output))
    {
        info ("set SPK's SE param index to %d\n", LX_AUD_MASTER_SE_PARAM_SPK);
        AUDIO_SetSeParamIndex (LX_AUD_MASTER_SE_ID_0, LX_AUD_MASTER_SE_PARAM_SPK);
        AUDIO_SetDapParamIndex (LX_AUD_MASTER_DAP_PARAM_SPK);
    }

    if (master_output < LX_AUD_MASTER_OUTPUT_MAX)
    {
        if (master_index < DEV_DEC_NUM)
        {
            LX_AUD_MASTER_OUTPUT_CONNECT_CONFIG_T outputConnectConfig = { };

            outputConnectConfig.output = master_output;
            outputConnectConfig.ui32Index = master_index;
            outputConnectConfig.ui32IsConnect = 0;
            AUDIO_SetOutputConnectConfig (&outputConnectConfig);
        }
    }

    gPreSndoutDisconnect.output = output;
    gPreSndoutDisconnect.input = input;
    gPreSndoutDisconnect.port_number = portnumber;

    noti ("output 0x%x input 0x%x portnumber %d .\n", output, input, portnumber);

    AUDIO_RestartUnlock (__func__, __LINE__);

    return 0;
}

static int sndout_mainaudio_output_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_INTEGER_MAX;
    return 0;
}

static int sndout_mainaudio_output_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int mainoutput = 0;

    AUDIO_GetMainAudioIndex (&mainoutput);

    if (mainoutput < ALSA_DRV_DEC_NUM_OFFSET)
    {
        ucontrol->value.integer.value[0] = COMMON_INPUT_ADEC;
        ucontrol->value.integer.value[1] = mainoutput;
    }
    else
    {
        ucontrol->value.integer.value[0] = COMMON_INPUT_AMIXER;
        ucontrol->value.integer.value[1] = mainoutput - ALSA_DRV_DEC_NUM_OFFSET;
    }

    noti ("mainoutput %s portnum %d .\n", mainoutput < ALSA_DRV_DEC_NUM_OFFSET ? "ADEC" : "AMIXER",
        mainoutput);
    return 0;
}

static int sndout_mainaudio_output (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int master_index = 0;
    common_input_ext_type_t input = COMMON_NO_INPUT;
    int portnumber = 0;

    input = ucontrol->value.integer.value[0];
    portnumber = ucontrol->value.integer.value[1];

    master_index = sndout_convert_input (input, portnumber);

    if (master_index < 0)
    {
        error ("invalid master_index %d\n", master_index);
        return -1;
    }

    if (alsa_sndout_main_audio_index != master_index)
        AUDIO_SetMainAudioIndex (master_index);

    decoder_set_main_audio_index (master_index);

    //Adjust a Audio Guidance mixer gain
    sndout_adjust_audio_guidance_gain (master_index);

    alsa_sndout_main_audio_index = master_index;

    sndout_connect_output (master_index);

    noti ("master_index %d.\n", master_index);
    return 0;
}

static int sndout_ms12version_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = LX_AUD_MS12_VERSION_MAX;
    return 0;
}

static int sndout_ms12version_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    ucontrol->value.integer.value[0] = gKdrvAudMS12Ver;

    noti ("gKdrvAudMS12Ver %d .\n", gKdrvAudMS12Ver);
    return 0;
}

static int sndout_ms12version (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    LX_AUD_MS12_VERSION_T ms12Ver = LX_AUD_MS12_VERSION_NONE;

    ms12Ver = ucontrol->value.integer.value[0];

    if (ms12Ver == LX_AUD_MS12_VERSION_NONE || ms12Ver >= LX_AUD_MS12_VERSION_MAX)
        return RET_ERROR;
    else
    {
        gKdrvAudMS12Ver = ms12Ver;
        if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20)
            g_AudDDPEncoderInChannel = 8;
        else
            g_AudDDPEncoderInChannel = 6;
    }

    noti ("ms12Ver %d .\n", ms12Ver);
    return 0;
}

static int sndout_gain_output_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_SNDOUT_OUTPUT_MAX;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_INTEGER_GAIN_MAX;
    return 0;
}

static int sndout_gain_output_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int i;

    for (i = 0; i < ALSA_SNDOUT_OUTPUT_MAX; i++)
        ucontrol->value.integer.value[i] = gAlsaSndoutOutputInfo[i].gain;

    return 0;
}

static void _adjust_output_gain (LX_AUD_MASTER_IEC_OUT_ENCODED_T encoderOutput,
    ALSA_SNDOUT_OUTPUT_TYPE_T sndout_output)
{
    int mainAudioIndex = 0;

    LX_AUD_MASTER_CONFIG_VOLUME_T volumeConfig = { 0, };

    AUDIO_GetMainAudioIndex (&mainAudioIndex);

    if (sndout_output == ALSA_SNDOUT_OUTPUT_OPTIC)
    {
        volumeConfig.output = LX_AUD_MASTER_OUTPUT_SPDIF;
        volumeConfig.ui32Volume = gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_OPTIC].gain;
    }
    else if (sndout_output == ALSA_SNDOUT_OUTPUT_ARC)
    {
        volumeConfig.output = LX_AUD_MASTER_OUTPUT_ARC;
        volumeConfig.ui32Volume = gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_ARC].gain;
    }
    else
        return;

    // Input : DTV, DRC Mode : RF, SPDIF/ARC/E-ARC : PCM
    if (mainAudioIndex < ALSA_ADEC_MAX)
    {
        if ((decoder_info[mainAudioIndex].input == ADEC_SRC_ATP0
                || decoder_info[mainAudioIndex].input == ADEC_SRC_ATP1)
            && decoder_info[mainAudioIndex].dec_mode.drc == ADEC_DOLBY_RF_MODE
            && encoderOutput == LX_AUD_MASTER_IEC_OUT_ENCODED_NONE)
        {
            if (volumeConfig.ui32Volume <= GAIN_MIN)
                volumeConfig.ui32Volume = GAIN_MIN;
            else
                volumeConfig.ui32Volume =
                    ((unsigned long long) volumeConfig.ui32Volume *
                    (unsigned long long) GAIN_MINUS_8DB) >> 23;

            AUDIO_SetVolume (&_gMasterInfo, &volumeConfig);
            info ("SPDIF/ARC PCM Gain -8dB Adjust : output %d gain 0x%06X\n",
                volumeConfig.output, volumeConfig.ui32Volume);
        }
        else
        {
            AUDIO_SetVolume (&_gMasterInfo, &volumeConfig);
            info ("SPDIF/ARC PCM Gain : mainIdx %d input %d drc %d encoderOutput %d\n",
                mainAudioIndex, decoder_info[mainAudioIndex].input,
                decoder_info[mainAudioIndex].dec_mode.drc, encoderOutput);
        }
    }
    else
    {
        AUDIO_SetVolume (&_gMasterInfo, &volumeConfig);
        info ("SPDIF/ARC PCM Gain : mainIdx %d\n", mainAudioIndex);
    }

    return;
}

static int sndout_gain_output (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    common_output_ext_type_t output = COMMON_NO_OUTPUT;
    int gain = 0;
    LX_AUD_MASTER_OUTPUT_T master_output = LX_AUD_MASTER_OUTPUT_MAX;
    ALSA_SNDOUT_OUTPUT_TYPE_T sndout_output = ALSA_SNDOUT_OUTPUT_MAX;

    output = ucontrol->value.integer.value[0];
    gain = ucontrol->value.integer.value[1];

    if (gain > ALSA_INTEGER_GAIN_MAX)
    {
        error ("invalid parameter: gain(%d)\n", gain);
        return -1;
    }

    sndout_output = alsa_convert_sndout_output (output);
    if (sndout_output >= ALSA_SNDOUT_OUTPUT_MAX)
    {
        error (" wrong sndout_output 0x%x \n", output);
        return -1;
    }

    gAlsaSndoutOutputInfo[sndout_output].gain = gain;

    if (output == COMMON_OPTIC_LG)
    {
        // if not opened then no action, else set gain of SPDIF
        if (!(_gSndOutOpenedOutput & COMMON_OPTIC_LG))
        {
            noti ("OPTIC LG is not opened(gain=0x%X)\n", gain);
            return 0;
        }
    }
    else if (output == COMMON_BLUETOOTH || output == COMMON_WISA || output == COMMON_CAPTURE)
    {
        extern int alsa_cap_set_gain (common_output_ext_type_t output, int gain);
        alsa_cap_set_gain (output, gain);
        info ("output 0x%x gain 0x%x .\n", output, gain);
        return 0;
    }
    else if (output == COMMON_SE_BT || output == COMMON_SE_BT_SUR)
    {
        extern int alsa_cap_set_gain (common_output_ext_type_t output, int gain);
        alsa_cap_set_gain (output, gain);
        info ("output 0x%x gain 0x%x .\n", output, gain);
        if (gAlsaSndoutOutputInfo[sndout_output].modGain)
            AUDIO_IMC_SetParam (gAlsaSndoutOutputInfo[sndout_output].modGain, "gain=%d", gain);
        return 0;
    }

    master_output = sndout_convert_output (output);

    if (master_output < LX_AUD_MASTER_OUTPUT_MAX)
    {
        LX_AUD_MASTER_CONFIG_VOLUME_T volumeConfig = { 0, };

        volumeConfig.output = master_output;
        volumeConfig.ui32Volume = gain;

        AUDIO_SetVolume (&_gMasterInfo, &volumeConfig);

        // Adjust SPDIF/ARC Output PCM Volume for for DVB EBU r128 Spec.
        if (_gSndOutOpenedOutput & COMMON_OPTIC)
            _adjust_output_gain (LX_AUD_MASTER_IEC_OUT_ENCODED_NONE, ALSA_SNDOUT_OUTPUT_OPTIC);

        if (_gSndOutOpenedOutput & COMMON_ARC)
            _adjust_output_gain (LX_AUD_MASTER_IEC_OUT_ENCODED_NONE, ALSA_SNDOUT_OUTPUT_ARC);
    }
    else
    {
        error (" wrong master_output 0x%x \n", output);
        return -1;
    }

    noti ("output 0x%x gain 0x%x .\n", output, gain);
    return 0;
}

static int sndout_gain_duration_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_SNDOUT_INPUT_NUM * 3;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_INTEGER_GAIN_MAX;
    return 0;
}

static int sndout_gain_duration_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int i = 0;

    for (i = 0; i < ALSA_SNDOUT_INPUT_NUM; i++)
    {
        if (i < ALSA_SNDOUT_DEC_NUM)
            ucontrol->value.integer.value[i * 3] = i;
        else
            ucontrol->value.integer.value[i * 3] = i - ALSA_SNDOUT_DEC_NUM;

        //ucontrol->value.integer.value[i * 3 + 1] = gAlsaSndoutGainDurationInfo[i].gain;
        ucontrol->value.integer.value[i * 3 + 1] = KDRV_AUDIO_GetEaseVolume (i);
        ucontrol->value.integer.value[i * 3 + 2] = gAlsaSndoutGainDurationInfo[i].duration;
    }

    return 0;
}

static int sndout_gain_duration (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int input = 0, port = 0, gain = 0, duration = 0;
    int master_index = 0;
    int alsa_index = 0;

    input = ucontrol->value.integer.value[0];
    port = ucontrol->value.integer.value[1];
    gain = ucontrol->value.integer.value[2];
    duration = ucontrol->value.integer.value[3];

    if (gain > ALSA_INTEGER_GAIN_MAX)
    {
        error ("invalid parameter: gain(%d)\n", gain);
        return -1;
    }

    master_index = sndout_convert_input (input, port);
    alsa_index = sndout_convert_index (input, port);

    if (master_index >= 0)
    {
        gAlsaSndoutGainDurationInfo[alsa_index].gain = gain;
        gAlsaSndoutGainDurationInfo[alsa_index].duration = duration;

        KDRV_AUDIO_SetEaseVolume (master_index, gain, duration, LX_AUD_EASE_LINEAR);
    }
    else
    {
        error ("wrong input 0x%x, port %d \n", input, port);
        return -1;
    }

    noti ("input 0x%x Port %d Gain %d Duration %d.\n", input, port, gain, duration);
    return 0;
}

static int sndout_gain_input_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 24;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_INTEGER_GAIN_MAX;
    return 0;
}

static int sndout_gain_input_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int i = 0;

    for (i = 0; i < ALSA_SNDOUT_INPUT_NUM; i++)
    {
        if (i < ALSA_SNDOUT_DEC_NUM)
            ucontrol->value.integer.value[i * 2] = i;
        else
            ucontrol->value.integer.value[i * 2] = i - ALSA_SNDOUT_DEC_NUM;

        ucontrol->value.integer.value[i * 2 + 1] = gAlsaSndoutInputInfo[i].gain;
    }

    return 0;
}

static unsigned int modify_input_ad_gain (int master_index)
{
    unsigned int volume = 0x800000;
    unsigned int input_gain =
        gAlsaSndoutInputInfo[convert_master_to_alsa_index (master_index)].gain;

    if (input_gain <= GAIN_MIN || gAlsaAdGain <= GAIN_MIN)
        volume = GAIN_MIN;
    else
        volume = ((unsigned long long) input_gain * (unsigned long long) gAlsaAdGain) >> 23;

    return volume;
}

void adjust_input_ad_gain (int master_index, bool prev_ad_on, bool ad_on)
{
    bool should_set = false;
    UINT32 volume = 0x800000;

    if (master_index < ALSA_ADEC_MAX)
    {
        if (prev_ad_on == false && ad_on == true)
        {
            should_set = true;
            volume = modify_input_ad_gain (master_index);
        }
        else if (prev_ad_on == true && ad_on == false)
        {
            should_set = true;
            volume = gAlsaSndoutInputInfo[convert_master_to_alsa_index (master_index)].gain;
        }

        if (should_set)
        {
            AUDIO_SetInputVolume (master_index, volume);
            info ("AD Gain Adjust : index %d gain %d\n", master_index, volume);
        }
    }
    else
        error ("invalid audio decoder index, master_index %d .\n", master_index);
}

void adjust_input_bt_gain (int master_index)
{
    int mainAudioIdx = 0;
    UINT32 volume = 0x800000;

    if (master_index >= 0)
    {
        volume = gAlsaSndoutInputInfo[convert_master_to_alsa_index (master_index)].gain;
    }

    // Check a Audio Decoder
    if (master_index < ALSA_ADEC_MAX)
    {
        AUDIO_GetMainAudioIndex (&mainAudioIdx);

        if (master_index != mainAudioIdx)
        {
            if (alsa_decoder_ad_on_off)
                volume = modify_input_ad_gain (master_index);
        }

        // Input : DTV, Audio Codec : AC3/AAC, DRC Mode : RF
        if ((decoder_info[master_index].input == ADEC_SRC_ATP0
                || decoder_info[master_index].input == ADEC_SRC_ATP1)
            && (decoder_info[master_index].codec == ADEC_SRC_CODEC_AC3
                || decoder_info[master_index].codec == ADEC_SRC_CODEC_EAC3
                || decoder_info[master_index].codec == ADEC_SRC_CODEC_AAC
                || decoder_info[master_index].codec == ADEC_SRC_CODEC_HEAAC)
            && decoder_info[master_index].dec_mode.drc == ADEC_DOLBY_RF_MODE)
        {
            if (volume <= GAIN_MIN)
                volume = GAIN_MIN;
            else
                volume = ((unsigned long long) volume * (unsigned long long) GAIN_PLUS_8DB) >> 23;

            AUDIO_SetInputVolume (master_index, volume);
            info ("BT Gain +8dB Adjust : index %d gain %d\n", master_index, volume);
        }
        else
        {
            AUDIO_SetInputVolume (master_index, volume);
            info ("BT Gain : mainIdx %d input %d codec %d drc %d\n",
                master_index, decoder_info[master_index].input,
                decoder_info[master_index].codec, decoder_info[master_index].dec_mode.drc);
        }
    }
    else
    {
        //Adjust a Audio Guidance mixer gain
        if (master_index == AUDIO_GUIDANCE_MASTER_INDEX)
            sndout_adjust_audio_guidance_gain (alsa_sndout_main_audio_index);
        else
            AUDIO_SetInputVolume (master_index, volume);
    }

    info ("master_index %d alsa_index %d volume %d.\n", master_index,
        convert_master_to_alsa_index (master_index), volume);
    return;
}

static int sndout_gain_input (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int input = 0, port = 0, gain = 0;
    int master_index = 0;
    int alsa_index = 0;

    input = ucontrol->value.integer.value[0];
    port = ucontrol->value.integer.value[1];
    gain = ucontrol->value.integer.value[2];

    if (gain > ALSA_INTEGER_GAIN_MAX)
    {
        error ("invalid parameter: gain(%d)\n", gain);
        return -1;
    }

    master_index = sndout_convert_input (input, port);
    alsa_index = sndout_convert_index (input, port);

    if (master_index >= 0)
    {
        info ("input 0x%x ui32Port %d ui32Volume %d.\n", input, port, gain);

        gAlsaSndoutInputInfo[alsa_index].gain = gain;

        // Adjust BT Output for MS12 Audio Codec.
        if (_gSndOutOpenedOutput & COMMON_BLUETOOTH || _gSndOutOpenedOutput & COMMON_CAPTURE)
            adjust_input_bt_gain (master_index);
        else
        {
            // Check a Audio Decoder
            if (master_index < ALSA_ADEC_MAX)
            {
                if (alsa_decoder_ad_on_off && (master_index != alsa_sndout_main_audio_index))
                {
                    gain = modify_input_ad_gain (master_index);
                    info ("AD Gain Adjust : index %d gain %d\n", master_index, gain);
                }
                AUDIO_SetInputVolume (master_index, gain);
            }
            else
            {
                //Adjust a Audio Guidance mixer gain
                if (master_index == AUDIO_GUIDANCE_MASTER_INDEX)
                    sndout_adjust_audio_guidance_gain (alsa_sndout_main_audio_index);
                else
                    AUDIO_SetInputVolume (master_index, gain);
            }
        }
    }
    else
    {
        error (" wrong input 0x%x, port %d \n", input, port);
        return -1;
    }

    noti ("input 0x%x Port %d Gain %d.\n", input, port, gain);

    return 0;
}

static int sndout_mute_input_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 24;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = 0xFFFFFF;
    return 0;
}

static int sndout_mute_input_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int i = 0;

    for (i = 0; i < ALSA_SNDOUT_INPUT_NUM; i++)
    {
        if (i < ALSA_SNDOUT_DEC_NUM)
            ucontrol->value.integer.value[i * 2] = i;
        else
            ucontrol->value.integer.value[i * 2] = i - ALSA_SNDOUT_DEC_NUM;

        ucontrol->value.integer.value[i * 2 + 1] = gAlsaSndoutInputInfo[i].mute;
    }

    return 0;
}

static int sndout_mute_input (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int input = 0, port = 0, mute = 0;
    int master_index = 0;
    int alsa_index = 0;

    input = ucontrol->value.integer.value[0];
    port = ucontrol->value.integer.value[1];
    mute = ucontrol->value.integer.value[2];

    if (mute > 1 || mute < 0)
    {
        error ("invalid parameter: mute(%d)\n", mute);
        return -1;
    }

    master_index = sndout_convert_input (input, port);
    alsa_index = sndout_convert_index (input, port);

    if (master_index >= 0)
    {
        gAlsaSndoutInputInfo[alsa_index].mute = mute;

        AUDIO_SetInputMute (master_index, mute, LX_AUD_DEV_OUT_PCM);

        if (input == COMMON_INPUT_ADEC)
            sndout_es_input_mute (master_index, sndout_input_connected_any (input, port), mute);
    }
    else
    {
        error (" wrong input 0x%x, port %d \n", input, port);
        return -1;
    }

    noti ("input 0x%x port %d mute %d.\n", input, port, mute);
    return 0;
}

static int sndout_mute_output_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = ALSA_SNDOUT_OUTPUT_MAX;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = 0xFFFFFF;
    return 0;
}

static int sndout_mute_output_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int i;

    for (i = 0; i < ALSA_SNDOUT_OUTPUT_MAX; i++)
        ucontrol->value.integer.value[i] = gAlsaSndoutOutputInfo[i].mute;

    return 0;
}

static int sndout_mute_output (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int output = 0, mute = 0;
    LX_AUD_MASTER_OUTPUT_T master_output = LX_AUD_MASTER_OUTPUT_MAX;
    ALSA_SNDOUT_OUTPUT_TYPE_T sndout_output = ALSA_SNDOUT_OUTPUT_MAX;

    output = ucontrol->value.integer.value[0];
    mute = ucontrol->value.integer.value[1];

    if (mute > 1 || mute < 0)
    {
        error ("invalid parameter: mute(%d)\n", mute);
        return -1;
    }

    sndout_output = alsa_convert_sndout_output (output);
    if (sndout_output >= ALSA_SNDOUT_OUTPUT_MAX)
    {
        error (" wrong sndout_output 0x%x \n", output);
        return -1;
    }

    gAlsaSndoutOutputInfo[sndout_output].mute = mute;

    if (output == COMMON_OPTIC_LG)
    {
        // if not opened then no action, else set mute of SPDIF
        if (!(_gSndOutOpenedOutput & COMMON_OPTIC_LG))
        {
            noti ("OPTIC LG is not opened(mute=%d)\n", mute);
            return 0;
        }
    }
    else if (output == COMMON_BLUETOOTH || output == COMMON_WISA || output == COMMON_CAPTURE)
    {
        extern int alsa_cap_set_mute (common_output_ext_type_t output, int mute);
        alsa_cap_set_mute (output, mute);
        noti ("output 0x%x mute %d.\n", output, mute);
        return 0;
    }
    else if (output == COMMON_SE_BT || output == COMMON_SE_BT_SUR)
    {
        extern int alsa_cap_set_mute (common_output_ext_type_t output, int mute);
        alsa_cap_set_mute (output, mute);
        noti ("output 0x%x mute %d.\n", output, mute);
        if (gAlsaSndoutOutputInfo[sndout_output].modGain)
            AUDIO_IMC_SetParam (gAlsaSndoutOutputInfo[sndout_output].modGain, "mute-output=%d",
                mute);
        return 0;
    }

    master_output = sndout_convert_output (output);

    if (master_output < LX_AUD_MASTER_OUTPUT_MAX)
    {
        LX_AUD_MASTER_CONFIG_MUTE_T muteConfig;

        muteConfig.output = master_output;
        muteConfig.ui32Mute = mute;
        AUDIO_SetMute (&_gMasterInfo, &muteConfig);
    }
    else
    {
        error (" wrong master_output 0x%x \n", output);
        return -1;
    }

    noti ("output 0x%x mute %d.\n", output, mute);
    return 0;
}

static int sndout_delay_inoutput_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 32;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = 0xFFFFFF;
    return 0;
}

static int sndout_delay_inoutput_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int i = 0;

    for (i = 0; i < ALSA_SNDOUT_INPUT_NUM; i++)
    {
        if (i < ALSA_SNDOUT_DEC_NUM)
            ucontrol->value.integer.value[i * 2] = i;
        else
            ucontrol->value.integer.value[i * 2] = i - ALSA_SNDOUT_DEC_NUM;

        ucontrol->value.integer.value[i * 2 + 1] = gAlsaSndoutInputInfo[i].delay;
    }

    for (i = 0; i < ALSA_SNDOUT_OUTPUT_MAX; i++)
        ucontrol->value.integer.value[ALSA_SNDOUT_INPUT_NUM * 2 + i] =
            gAlsaSndoutOutputInfo[i].delay;

    return 0;
}

static int sndout_delay_inoutput (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    common_input_ext_type_t input = COMMON_NO_INPUT;
    int port_num = 0;
    int input_delay = 0;
    common_output_ext_type_t output = COMMON_NO_OUTPUT;
    int output_delay = 0;

    LX_AUD_MASTER_OUTPUT_T master_output = LX_AUD_MASTER_OUTPUT_MAX;
    int master_index = 0;
    int alsa_index = 0;

    ALSA_SNDOUT_OUTPUT_TYPE_T sndout_output = ALSA_SNDOUT_OUTPUT_MAX;

    input = ucontrol->value.integer.value[0];
    port_num = ucontrol->value.integer.value[1];
    input_delay = ucontrol->value.integer.value[2];
    output = ucontrol->value.integer.value[3];
    output_delay = ucontrol->value.integer.value[4];

    master_output = sndout_convert_output (output);
    master_index = sndout_convert_input (input, port_num);
    alsa_index = sndout_convert_index (input, port_num);
    sndout_output = alsa_convert_sndout_output (output);

    if (input_delay < ALSA_DELAY_MIN || input_delay > ALSA_INPUT_DELAY_MAX
        || output_delay < ALSA_DELAY_MIN || output_delay > ALSA_OUTPUT_DELAY_MAX)
    {
        error ("invalid parameter: input_delay(%d), output_delay(%d)\n", input_delay, output_delay);
        return -1;
    }

    if (master_index >= 0)
    {

        if (input_delay != gAlsaSndoutInputInfo[alsa_index].delay)
        {
            gAlsaSndoutInputInfo[alsa_index].delay = input_delay;

            if (master_index < ALSA_DRV_DEC_NUM_OFFSET)
            {
                LX_AUD_INPUT_DELAY_T setInputDelay = { };

                setInputDelay.ui32Index = master_index;
                setInputDelay.ui32Delay = input_delay;

                setInputDelay.outType = LX_AUD_DEV_OUT_PCM;
                AUDIO_SetInputDelay (setInputDelay.ui32Index, setInputDelay.ui32Delay,
                    setInputDelay.outType);

                setInputDelay.outType = LX_AUD_DEV_OUT_ES;
                AUDIO_SetInputDelay (setInputDelay.ui32Index, setInputDelay.ui32Delay,
                    setInputDelay.outType);
            }
        }
    }

    if (sndout_output < ALSA_SNDOUT_OUTPUT_MAX)
    {
        gAlsaSndoutOutputInfo[sndout_output].delay = output_delay;
    }

    if (!(_gSndOutOpenedOutput & output))
        return 0;

    if (master_output < LX_AUD_MASTER_OUTPUT_MAX)
    {
        LX_AUD_MASTER_CONFIG_DELAY_T delayConfig;

        delayConfig.output = master_output;
        delayConfig.ui32Delay = output_delay;
        AUDIO_SetDelay (&_gMasterInfo, &delayConfig);
    }

    noti ("input 0x%x port %d input_delay %d.\n", input, port_num, input_delay);
    noti ("output 0x%x output_delay %d.\n", output, output_delay);
    return 0;
}

static int sndout_spdif_output_type_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = 0xFFFFFF;
    return 0;
}

static int sndout_spdif_output_type_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    sndout_optic_mode_ext_type_t optic_output_type = 0;
    sndout_arc_mode_ext_type_t arc_output_type = 0;

    optic_output_type = gAlsaSndoutSpdifOutputType.optic_output_type;
    arc_output_type = gAlsaSndoutSpdifOutputType.arc_output_type;

    ucontrol->value.integer.value[0] = optic_output_type;
    ucontrol->value.integer.value[1] = arc_output_type;

    noti ("optic_output_type %d arc_output_type %d.\n", optic_output_type, arc_output_type);
    return 0;
}

static bool _is_decinfo_eac3 (struct aud_decoder_info *pDecInfo)
{
    LX_AUD_DECODER_PARAM_EXT_T *pDecInfoParamExt = NULL;
    pDecInfoParamExt = &pDecInfo->decParamExt;

    if (pDecInfoParamExt->codecType == LX_AUD_CODEC_AC3
        && (pDecInfoParamExt->param[1] == LX_AUD_CODEC_DETAIL_EAC3
            || pDecInfoParamExt->param[1] == LX_AUD_CODEC_DETAIL_ATMOS))
        return true;
    return false;
}

static void _spdif_connect_output (sndout_optic_mode_ext_type_t optic_output_type)
{
    LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T outputConnectIndex = { };
    LX_AUD_MASTER_IEC_OUT_ENCODED_T encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;
    int mainoutput = 0;
    struct aud_dev_info *connectDev = NULL;
    struct aud_decoder_info *pDecInfo = NULL;
    bool should_connect = false;

    AUDIO_GetMainAudioIndex (&mainoutput);
    pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (mainoutput);

    // ddp locking mode
    if (optic_output_type == SNDOUT_OPTIC_FORCED_AC3_5_1)
        AUDIO_SetDDPLockingMode (TRUE);
    else
        AUDIO_SetDDPLockingMode (FALSE);

    // if no system input -> connect
    if (pDecInfo && pDecInfo->decParam.input != LX_AUD_INPUT_SYSTEM)
    {
        if (_is_decinfo_eac3 (pDecInfo))
            encoderOutput =
                sndout_convert_optic_encoder_type (optic_output_type, pDecInfo->decParam.input,
                LX_AUD_CODEC_EAC3_ATMOS);
        else
            encoderOutput =
                sndout_convert_optic_encoder_type (optic_output_type, pDecInfo->decParam.input,
                pDecInfo->decParam.codecType);

        should_connect = true;
    }
    else if (!pDecInfo)
    {
        if (optic_output_type == SNDOUT_OPTIC_FORCED_AC3_5_1
            || optic_output_type == SNDOUT_OPTIC_PCM)
        {
            encoderOutput =
                sndout_convert_optic_encoder_type (optic_output_type, LX_AUD_INPUT_NONE,
                LX_AUD_CODEC_PCM);
            should_connect = true;
        }
        else if (sndout_output_connected_any (COMMON_OPTIC))
        {
            should_connect = true;
        }
    }
    else if (optic_output_type == SNDOUT_OPTIC_FORCED_AC3_5_1)
    {
        encoderOutput =
            sndout_convert_optic_encoder_type (optic_output_type, LX_AUD_INPUT_NONE,
            LX_AUD_CODEC_PCM);
        should_connect = true;
    }

    // set delay when output OPTIC or OPTIC_LG
    {
        LX_AUD_MASTER_CONFIG_DELAY_T delayConfig = { };
        ALSA_SNDOUT_OUTPUT_TYPE_T sndout_output = ALSA_SNDOUT_OUTPUT_MAX;

        if (_gSndOutOpenedOutput & COMMON_OPTIC)
            sndout_output = ALSA_SNDOUT_OUTPUT_OPTIC;
        else                    //if (_gSndOutOpenedOutput & COMMON_OPTIC_LG)
            sndout_output = ALSA_SNDOUT_OUTPUT_OPTIC_LG;

        delayConfig.output = LX_AUD_MASTER_OUTPUT_SPDIF;
        delayConfig.ui32Delay = gAlsaSndoutOutputInfo[sndout_output].delay;
        AUDIO_SetDelay (&_gMasterInfo, &delayConfig);
    }

    if (should_connect)
    {
        if (encoderOutput == LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS)
            connectDev =
                AUDIO_RM_GetDeviceIndex (mainoutput, LX_AUD_DEV_TYPE_ESREN, LX_AUD_DEV_OUT_ES);

        AUDIO_SetIecOutEncodedType (LX_AUD_MASTER_OUTPUT_SPDIF, encoderOutput);

        // Adjust SPDIF Output PCM Volume for for DVB EBU r128 Spec.
        if (_gSndOutOpenedOutput & COMMON_OPTIC)
            _adjust_output_gain (encoderOutput, ALSA_SNDOUT_OUTPUT_OPTIC);

        outputConnectIndex.output = LX_AUD_MASTER_OUTPUT_SPDIF;
        outputConnectIndex.ui32Index = mainoutput;

        if ((encoderOutput != LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS)
            || ((encoderOutput == LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS) && (connectDev == NULL)))
            connectDev = _gMasterInfo.alloc_dev;

        AUDIO_ConnectOutputIndex (connectDev, &outputConnectIndex);

        if ((encoderOutput == LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS) && (connectDev != NULL))
        {
            decoder_config_output (mainoutput, OFF);
            spdif_bypass = true;
        }
        else
        {
            if (arc_bypass == false)
                decoder_config_output (mainoutput, ON);
            spdif_bypass = false;
        }
    }

    noti ("done. should_connect %d optic_output_type %d encoderOutput %s(%d) spdif_bypass %d mainaudio %d\n", should_connect, optic_output_type, master_encoded_output_name[encoderOutput], encoderOutput, spdif_bypass, mainoutput);
}

static void _arc_connect_output (sndout_arc_mode_ext_type_t arc_output_type)
{
    LX_AUD_MASTER_IEC_OUT_ENCODED_T encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;
    int mainoutput = 0;
    struct aud_decoder_info *pDecInfo = NULL;
    bool should_connect = false;

    AUDIO_GetMainAudioIndex (&mainoutput);
    pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (mainoutput);

    // ddp locking mode
    if (arc_output_type == SNDOUT_ARC_FORCED_EAC3 || arc_output_type == SNDOUT_ARC_FORCED_AC3)
        AUDIO_SetDDPLockingMode (TRUE);
    else
        AUDIO_SetDDPLockingMode (FALSE);

    // if no system input -> connect
    if (pDecInfo && pDecInfo->decParam.input != LX_AUD_INPUT_SYSTEM)
    {
        if (_is_decinfo_eac3 (pDecInfo))
            encoderOutput =
                sndout_convert_arc_encoder_type (arc_output_type, pDecInfo->decParam.input,
                LX_AUD_CODEC_EAC3_ATMOS);
        else
            encoderOutput =
                sndout_convert_arc_encoder_type (arc_output_type, pDecInfo->decParam.input,
                pDecInfo->decParam.codecType);
        should_connect = true;
    }
    else if (!pDecInfo)
    {
        if (arc_output_type == SNDOUT_ARC_FORCED_EAC3 || arc_output_type == SNDOUT_ARC_FORCED_AC3
            || arc_output_type == SNDOUT_ARC_PCM)
        {
            encoderOutput =
                sndout_convert_arc_encoder_type (arc_output_type, LX_AUD_INPUT_NONE,
                LX_AUD_CODEC_PCM);
            should_connect = true;
        }
        else if (sndout_output_connected_any (COMMON_ARC))
        {
            should_connect = true;
        }
    }
    else if (arc_output_type == SNDOUT_ARC_FORCED_EAC3 || arc_output_type == SNDOUT_ARC_FORCED_AC3)
    {
        encoderOutput =
            sndout_convert_arc_encoder_type (arc_output_type, LX_AUD_INPUT_NONE, LX_AUD_CODEC_PCM);
        should_connect = true;
    }

    if (should_connect)
    {
        LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T outputConnectIndex = { };
        struct aud_dev_info *connectDev = NULL;

        if (encoderOutput == LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS)
            connectDev =
                AUDIO_RM_GetDeviceIndex (mainoutput, LX_AUD_DEV_TYPE_ESREN, LX_AUD_DEV_OUT_ES);

        AUDIO_SetIecOutEncodedType (LX_AUD_MASTER_OUTPUT_ARC, encoderOutput);

        // Adjust ARC Output PCM Volume for for DVB EBU r128 Spec.
        if (_gSndOutOpenedOutput & COMMON_ARC)
            _adjust_output_gain (encoderOutput, ALSA_SNDOUT_OUTPUT_ARC);

        if ((encoderOutput != LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS)
            || ((encoderOutput == LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS) && (connectDev == NULL)))
            connectDev = _gMasterInfo.alloc_dev;

        outputConnectIndex.output = LX_AUD_MASTER_OUTPUT_ARC;
        outputConnectIndex.ui32Index = mainoutput;
        AUDIO_ConnectOutputIndex (connectDev, &outputConnectIndex);

        if ((encoderOutput == LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS) && (connectDev != NULL))
        {
            decoder_config_output (mainoutput, OFF);
            arc_bypass = true;
        }
        else
        {
            if (spdif_bypass == false)
                decoder_config_output (mainoutput, ON);

            arc_bypass = false;
        }
    }

    noti ("done. should_connect %d arc_output_type %d encoderOutput %s(%d) arc_bypass %d mainaudio %d\n", should_connect, arc_output_type, master_encoded_output_name[encoderOutput], encoderOutput, arc_bypass, mainoutput);
}

static int _convert_aud_codec_tb35 (LX_AUD_CODEC_T real, struct aud_decoder_info *pDecInfo)
{
    int tier;

    switch (real)
    {
        case LX_AUD_CODEC_MAT:
            tier = 3;
            break;
        case LX_AUD_CODEC_EAC3_ATMOS:
        case LX_AUD_CODEC_AC4:
            tier = 2;
            break;
        case LX_AUD_CODEC_AC3:
            if (_is_decinfo_eac3 (pDecInfo))
                tier = 2;
            else
                tier = 1;
            break;
        case LX_AUD_CODEC_AAC:
        case LX_AUD_CODEC_MPEG_H:
            tier = 1;
            break;
        default:
            tier = 0;
            break;
    }

    return tier;
}

static int _convert_earc_codec_tb35 (sndout_earc_output_codec_type_t capa)
{
    int tier;

    switch (capa)
    {
        case SNDOUT_EARC_CODEC_TRUEHD:
        case SNDOUT_EARC_CODEC_MAT2PCM:
            tier = 3;
            break;
        case SNDOUT_EARC_CODEC_EAC3:
            tier = 2;
            break;
        case SNDOUT_EARC_CODEC_AC3:
        case SNDOUT_EARC_CODEC_AAC:
        case SNDOUT_EARC_CODEC_MPEG4_AAC:
            tier = 1;
            break;
        default:
            tier = 0;
            break;
    }

    return tier;
}

static LX_AUD_MASTER_IEC_OUT_ENCODED_T _convert_earc_codec_type (sndout_earc_output_codec_type_t
    capa)
{
    LX_AUD_MASTER_IEC_OUT_ENCODED_T encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;

    switch (capa)
    {
        case SNDOUT_EARC_CODEC_PCM:
            if ((_gSndOutEarcOutputType.codec_type == SNDOUT_EARC_CODEC_PCM)
                && ((_gSndOutEarcOutputType.channel_num == SNDOUT_EARC_CHNUM_6)
                    || (_gSndOutEarcOutputType.channel_num == SNDOUT_EARC_CHNUM_8))
                && (_gSndOutEarcOutputType.mix_option == SNDOUT_EARC_MIXOPTION_ALL))
                encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_PCM;
            else
                encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;
            break;
        case SNDOUT_EARC_CODEC_AC3:
            encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_DD;
            break;
        case SNDOUT_EARC_CODEC_AAC:
        case SNDOUT_EARC_CODEC_MPEG4_AAC:
            encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_AAC;
            break;
        case SNDOUT_EARC_CODEC_EAC3:
            encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_DDP;
            break;
        case SNDOUT_EARC_CODEC_TRUEHD:
        case SNDOUT_EARC_CODEC_MAT2PCM:
            encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_MAT;
            break;

        case SNDOUT_EARC_CODEC_DTS:
        case SNDOUT_EARC_CODEC_DTSHD:
        default:
            break;
    }

    return encoderOutput;
}

static LX_AUD_MASTER_IEC_OUT_ENCODED_T _select_earc_use_encoded_output (struct aud_decoder_info
    *pDecInfo, sndout_earc_output_codec_type_t capa, int mixing)
{
    LX_AUD_MASTER_IEC_OUT_ENCODED_T encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;
    LX_AUD_CODEC_T real = pDecInfo->decParam.codecType;

    if (mixing)
    {
        encoderOutput = _convert_earc_codec_type (capa);
    }
    else
    {
        if (_convert_aud_codec_tb35 (real, pDecInfo) == _convert_earc_codec_tb35 (capa))
        {
            //TODO: AAC only for japan
            encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS;
        }
        else if (_convert_aud_codec_tb35 (real, pDecInfo) > _convert_earc_codec_tb35 (capa))
        {
            encoderOutput = _convert_earc_codec_type (capa);
        }
        else
        {
            encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS;
        }
    }

    return encoderOutput;
}

static LX_AUD_MASTER_IEC_OUT_ENCODED_T _select_earc_org_encoded_output (struct aud_decoder_info
    *pDecInfo, int mixing)
{
    LX_AUD_MASTER_IEC_OUT_ENCODED_T encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;
    LX_AUD_CODEC_T codec = pDecInfo->decParam.codecType;

    if (mixing)
    {
        if (codec == LX_AUD_CODEC_MAT)
            encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_MAT;
        else
            encoderOutput = _encoderoutput_arc_auto_eac3 (0, pDecInfo->decParam.codecType);
    }
    else
    {
        if (codec == LX_AUD_CODEC_MAT || codec == LX_AUD_CODEC_EAC3_ATMOS)
            encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS;
        else
            encoderOutput = _encoderoutput_optic_bypass (0, pDecInfo->decParam.codecType);
    }

    return encoderOutput;
}

static void _earc_connect_output (struct alsa_sndout_earc_output_type
    *pEarcOutput, sndout_arc_mode_ext_type_t arc_output_type)
{
    LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T outputConnectIndex = { };
    LX_AUD_MASTER_IEC_OUT_ENCODED_T encoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;
    int mainoutput = 0;
    struct aud_decoder_info *pDecInfo = NULL;
    struct aud_dev_info *connectDev = NULL;
    bool should_connect = false;

    if (pEarcOutput->set_type == SNDOUT_EARC_OUTPUT_SET_NONE)
    {
        _arc_connect_output (arc_output_type);
        return;
    }

    // ddp locking mode
    if (arc_output_type == SNDOUT_ARC_FORCED_EAC3 || arc_output_type == SNDOUT_ARC_FORCED_AC3)
        AUDIO_SetDDPLockingMode (TRUE);
    else
        AUDIO_SetDDPLockingMode (FALSE);

    AUDIO_GetMainAudioIndex (&mainoutput);
    pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (mainoutput);

    // if no system input -> connect
    if (pDecInfo && pDecInfo->decParam.input != LX_AUD_INPUT_SYSTEM)
    {
        if (pEarcOutput->set_type == SNDOUT_EARC_OUTPUT_SET_USE)
        {
            encoderOutput =
                _select_earc_use_encoded_output (pDecInfo, pEarcOutput->codec_type,
                pEarcOutput->mix_option);
        }
        else
        {
            encoderOutput = _select_earc_org_encoded_output (pDecInfo, pEarcOutput->mix_option);
        }
        should_connect = true;
    }
    else if (!pDecInfo)
    {
        if (pEarcOutput->mix_option)
        {
            encoderOutput = _convert_earc_codec_type (pEarcOutput->codec_type);
            should_connect = true;
        }
        else if (mainoutput >= ALSA_SNDOUT_DEC_NUM)
        {
            should_connect = true;
        }
    }
    else if (arc_output_type == SNDOUT_ARC_FORCED_EAC3 || arc_output_type == SNDOUT_ARC_FORCED_AC3)
    {
        encoderOutput = _convert_earc_codec_type (pEarcOutput->codec_type);
        should_connect = true;
    }

    if (should_connect)
    {
        if (encoderOutput == LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS)
            connectDev =
                AUDIO_RM_GetDeviceIndex (mainoutput, LX_AUD_DEV_TYPE_ESREN, LX_AUD_DEV_OUT_ES);

        AUDIO_SetIecOutEncodedType (LX_AUD_MASTER_OUTPUT_ARC, encoderOutput);

        // Adjust E-ARC Output PCM Volume for for DVB EBU r128 Spec.
        if (_gSndOutOpenedOutput & COMMON_ARC)
            _adjust_output_gain (encoderOutput, ALSA_SNDOUT_OUTPUT_ARC);

        if ((encoderOutput != LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS)
            || ((encoderOutput == LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS) && (connectDev == NULL)))
            connectDev = _gMasterInfo.alloc_dev;

        outputConnectIndex.output = LX_AUD_MASTER_OUTPUT_ARC;
        outputConnectIndex.ui32Index = mainoutput;
        AUDIO_ConnectOutputIndex (connectDev, &outputConnectIndex);

        if ((encoderOutput == LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS) && (connectDev != NULL))
        {
            decoder_config_output (mainoutput, OFF);
            arc_bypass = true;
        }
        else
        {
            if (spdif_bypass == false)
                decoder_config_output (mainoutput, ON);

            arc_bypass = false;
        }
    }

    noti ("done. should_connect %d codec %d earc_codec_type %d mixing %d encoderOutput %s(%d) arc_bypass %d mainaudio %d\n", should_connect, pDecInfo ? pDecInfo->decParam.codecType : -1, pEarcOutput->codec_type, pEarcOutput->mix_option, master_encoded_output_name[encoderOutput], encoderOutput, arc_bypass, mainoutput);
}

static void _set_spdif_arc_iec_output (sndout_optic_mode_ext_type_t optic_output_type,
    sndout_arc_mode_ext_type_t arc_output_type)
{
    LX_AUD_MASTER_CONFIG_IEC_OUTPUT_T IecOutputConfig = { };
    IecOutputConfig.output = LX_AUD_MASTER_OUTPUT_SPDIF;
    IecOutputConfig.iecOutput = sndout_convert_optic_output_type (optic_output_type);
    AUDIO_SetIecOutput (&IecOutputConfig);

    IecOutputConfig.output = LX_AUD_MASTER_OUTPUT_ARC;
    IecOutputConfig.iecOutput = sndout_convert_arc_output_type (arc_output_type);
    AUDIO_SetIecOutput (&IecOutputConfig);
}

void sndout_connect_output (int index)
{
    if (_gSndOutOpenedOutput & COMMON_SE_ARC)
        _set_spdif_arc_iec_output (gAlsaSndoutSpdifOutputType.optic_output_type, SNDOUT_ARC_PCM);
    else
        _set_spdif_arc_iec_output (gAlsaSndoutSpdifOutputType.optic_output_type,
            gAlsaSndoutSpdifOutputType.arc_output_type);

    if (_gSndOutOpenedOutput & COMMON_OPTIC)
        _spdif_connect_output (gAlsaSndoutSpdifOutputType.optic_output_type);

    if (_gSndOutOpenedOutput & COMMON_OPTIC_LG)
        _spdif_connect_output (SNDOUT_OPTIC_PCM);

    if (_gSndOutOpenedOutput & COMMON_BLUETOOTH || _gSndOutOpenedOutput & COMMON_CAPTURE)
        adjust_input_bt_gain (index);

    if (_gSndOutOpenedOutput & COMMON_ARC)
    {
        if (_gSndOutEarcOnOff)
            _earc_connect_output (&_gSndOutEarcOutputType,
                gAlsaSndoutSpdifOutputType.arc_output_type);
        else
            _arc_connect_output (gAlsaSndoutSpdifOutputType.arc_output_type);
    }

    if (_gSndOutOpenedOutput & COMMON_SE_ARC)
        _arc_connect_output (SNDOUT_ARC_PCM);

    // TODO: E60A0 SPDIF+ARC 동시출력시 DTO rate control 이 중복되는 문제 확인필요...
}

static int sndout_spdif_output_type (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    sndout_optic_mode_ext_type_t optic_output_type = 0;
    sndout_optic_mode_ext_type_t pre_optic_output_type = 0;
    sndout_arc_mode_ext_type_t arc_output_type = 0;
    sndout_arc_mode_ext_type_t pre_arc_output_type = 0;

    optic_output_type = ucontrol->value.integer.value[0];
    arc_output_type = ucontrol->value.integer.value[1];

    // validation check
    if (optic_output_type > SNDOUT_OPTIC_BYPASS_AAC)
    {
        error ("optic_output_type %d is invalid.\n", optic_output_type);
        return -1;
    }

    if (arc_output_type > SNDOUT_ARC_BYPASS_EAC3_MPEG4_AAC)
    {
        error ("arc_output_type %d is invalid.\n", arc_output_type);
        return -1;
    }

    pre_optic_output_type = gAlsaSndoutSpdifOutputType.optic_output_type;
    pre_arc_output_type = gAlsaSndoutSpdifOutputType.arc_output_type;

    gAlsaSndoutSpdifOutputType.optic_output_type = optic_output_type;
    gAlsaSndoutSpdifOutputType.arc_output_type = arc_output_type;

    if (((pre_optic_output_type != optic_output_type) && (_gSndOutOpenedOutput & COMMON_OPTIC))
        || ((pre_arc_output_type != arc_output_type) && (_gSndOutOpenedOutput & COMMON_ARC)))
    {
        int mainAudioIdx = 0;
        AUDIO_GetMainAudioIndex (&mainAudioIdx);

        sndout_connect_output (mainAudioIdx);
    }

    noti ("optic_output_type %d arc_output_type %d.\n", optic_output_type, arc_output_type);
    return 0;
}

static int sndout_spdif_category_code_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = 0xFFFFFF;
    return 0;
}

static int sndout_spdif_category_code_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int optic_category_code = 0;
    int arc_category_code = 0;

    optic_category_code = _gMasterInfo.spdifCategoryCode;
    arc_category_code = _gMasterInfo.arcCategoryCode;

    ucontrol->value.integer.value[0] = optic_category_code;
    ucontrol->value.integer.value[1] = arc_category_code;

    noti ("optic_category_code %d arc_category_code %d.\n", optic_category_code, arc_category_code);
    return 0;
}

static int sndout_spdif_category_code (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int optic_category_code = 0;
    int arc_category_code = 0;

    optic_category_code = ucontrol->value.integer.value[0];
    arc_category_code = ucontrol->value.integer.value[1];

    if (optic_category_code < 0 || arc_category_code < 0)
    {
        error ("invalid parameter: optic_category_code(%d), arc_category_code(%d)\n",
            optic_category_code, arc_category_code);
        return -1;
    }

    AUDIO_SetSpdifCategoryCode (&_gMasterInfo, optic_category_code);
    AUDIO_SetArcCategoryCode (&_gMasterInfo, arc_category_code);

    info ("optic_category_code %d arc_category_code %d.\n", optic_category_code, arc_category_code);
    return 0;
}

static int sndout_spdif_copy_protection_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = 0xFFFFFF;
    return 0;
}

static int sndout_spdif_copy_protection_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int optic_copy_protection = 0;
    int arc_copy_protection = 0;
    int convert_copy_protection[LX_AUD_MASTER_SPDIF_COPY_NEVER + 1] = {
        SNDOUT_OPTIC_COPY_FREE, SNDOUT_OPTIC_COPY_NO_MORE, SNDOUT_OPTIC_COPY_ONCE,
        SNDOUT_OPTIC_COPY_NEVER,
    };

    optic_copy_protection = _gMasterInfo.spdifScms;
    arc_copy_protection = _gMasterInfo.arcScms;

    if (optic_copy_protection < LX_AUD_MASTER_SPDIF_COPY_FREE
        || optic_copy_protection > LX_AUD_MASTER_SPDIF_COPY_NEVER)
    {
        noti ("invalid optic copy protection mode(%d)\n", optic_copy_protection);
        optic_copy_protection = SNDOUT_OPTIC_COPY_UNKNOWN;
    }
    else
    {
        optic_copy_protection = convert_copy_protection[optic_copy_protection];
    }

    if (arc_copy_protection < LX_AUD_MASTER_ARC_COPY_FREE
        || arc_copy_protection > LX_AUD_MASTER_ARC_COPY_NEVER)
    {
        noti ("invalid arc copy protection mode(%d)\n", arc_copy_protection);
        arc_copy_protection = SNDOUT_ARC_COPY_UNKNOWN;
    }
    else
    {
        arc_copy_protection = convert_copy_protection[arc_copy_protection];
    }

    ucontrol->value.integer.value[0] = optic_copy_protection;
    ucontrol->value.integer.value[1] = arc_copy_protection;

    noti ("optic_copy_protection %d arc_copy_protection %d.\n", optic_copy_protection,
        arc_copy_protection);
    return 0;
}

static int sndout_spdif_copy_protection (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    sndout_optic_copyprotection_ext_type_t optic_copy_protection = 0;
    sndout_arc_copyprotection_ext_type_t arc_copy_protection = 0;
    LX_AUD_MASTER_CONFIG_SPDIF_SCMS_T spdifScmsConfig;
    LX_AUD_MASTER_CONFIG_ARC_SCMS_T arcScmsConfig;
    int convert_copy_protection[LX_AUD_MASTER_SPDIF_COPY_NEVER + 1] = {
        SNDOUT_OPTIC_COPY_FREE, SNDOUT_OPTIC_COPY_NO_MORE, SNDOUT_OPTIC_COPY_ONCE,
        SNDOUT_OPTIC_COPY_NEVER,
    };
    int i;

    optic_copy_protection = ucontrol->value.integer.value[0];
    arc_copy_protection = ucontrol->value.integer.value[1];
    info ("optic_copy_protection %d arc_copy_protection %d.\n", optic_copy_protection,
        arc_copy_protection);

    for (i = 0; i < LX_AUD_MASTER_SPDIF_COPY_NEVER + 1; i++)
    {
        if (convert_copy_protection[i] == optic_copy_protection)
            break;
    }
    if (i < LX_AUD_MASTER_SPDIF_COPY_NEVER + 1)
        optic_copy_protection = i;
    else
    {
        error ("invalid optic copy protection(%d)\n", optic_copy_protection);
        return -1;
    }

    for (i = 0; i < LX_AUD_MASTER_SPDIF_COPY_NEVER + 1; i++)
    {
        if (convert_copy_protection[i] == arc_copy_protection)
            break;
    }
    if (i < LX_AUD_MASTER_SPDIF_COPY_NEVER + 1)
        arc_copy_protection = i;
    else
    {
        error ("invalid arc copy protection(%d)\n", arc_copy_protection);
        return -1;
    }

    spdifScmsConfig.spdifScms = optic_copy_protection;
    arcScmsConfig.arcScms = arc_copy_protection;

    AUDIO_SetSpdifScms (&_gMasterInfo, spdifScmsConfig.spdifScms);
    AUDIO_SetArcScms (&_gMasterInfo, arcScmsConfig.arcScms);

    info ("optic_copy_protection %d arc_copy_protection %d.\n", optic_copy_protection,
        arc_copy_protection);
    return 0;
}

static int sndout_optic_light_onoff_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = 1;
    return 0;
}

static int sndout_optic_light_onoff_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int light_onoff = 0;

    light_onoff = _gMasterInfo.spdifOnOff;

    ucontrol->value.integer.value[0] = light_onoff;

    noti ("light_onoff %d .\n", light_onoff);
    return 0;
}

static int sndout_optic_light_onoff (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int optic_light_onoff = 0;

    optic_light_onoff = ucontrol->value.integer.value[0];

    if (optic_light_onoff < 0)
    {
        error ("invalid parameter: optic_light_onoff(%d)\n", optic_light_onoff);
        return -1;
    }

    AUDIO_SetSpdifOnOff (&_gMasterInfo, optic_light_onoff);

    noti ("optic_light_onoff %d \n", optic_light_onoff);
    return 0;
}

static int sndout_arc_onoff_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = 1;
    return 0;
}

static int sndout_arc_onoff_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int arc_onoff = 0;

    arc_onoff = _gMasterInfo.arcOnOff;

    ucontrol->value.integer.value[0] = arc_onoff;

    noti ("arc_onoff %d .\n", arc_onoff);
    return 0;
}

static int sndout_arc_onoff (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int arc_onoff = 0;

    arc_onoff = ucontrol->value.integer.value[0];

    if (arc_onoff < 0)
    {
        error ("invalid parameter: arc_onoff(%d)\n", arc_onoff);
        return -1;
    }

    hdmi_set_hdmiarc (0, arc_onoff);
    AUDIO_EnableArcReceiver (&_gMasterInfo, arc_onoff);

    noti ("arc_onoff %d \n", arc_onoff);
    return 0;
}

static int sndout_optic_lg_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 4;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = 0xFFFFFF;
    return 0;
}

static int sndout_optic_lg_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    ucontrol->value.integer.value[0] = gSoundBarInfo.barId;
    ucontrol->value.integer.value[1] = gSoundBarInfo.volume;
    ucontrol->value.integer.value[2] = gSoundBarInfo.bMuteOnOff;
    ucontrol->value.integer.value[3] = gSoundBarInfo.bPowerOnOff;

    noti ("sndout_optic_lg_get  0x%lx 0x%lx 0x%lx 0x%lx.\n", ucontrol->value.integer.value[0],
        ucontrol->value.integer.value[1], ucontrol->value.integer.value[2],
        ucontrol->value.integer.value[3]);
    return 0;
}

static int sndout_optic_lg (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int barId = ucontrol->value.integer.value[0];
    int volume = ucontrol->value.integer.value[1];
    int bMuteOnOff = ucontrol->value.integer.value[2];
    int bPowerOnOff = ucontrol->value.integer.value[3];

    if (volume > 100 || bMuteOnOff > 1 || bMuteOnOff < 0 || bPowerOnOff > 1 || bPowerOnOff < 0)
    {
        error ("invalid parameter: volume(%d), bMuteOnOff(%d), bPowerOnOff(%d)\n", volume,
            bMuteOnOff, bPowerOnOff);
        return -1;
    }

    gSoundBarInfo.barId = barId;
    gSoundBarInfo.volume = volume;
    gSoundBarInfo.bMuteOnOff = bMuteOnOff;
    gSoundBarInfo.bPowerOnOff = bPowerOnOff;

    if (_gSndOutOpenedOutput & COMMON_OPTIC_LG)
    {
        LX_AUD_MASTER_SOUNDBAR_PARAM_T setSoundBarParam;

        /* Set a sound bar ID and Data */
        setSoundBarParam.ui32ID = (UINT32) gSoundBarInfo.barId;
        setSoundBarParam.ui32Data =
            (UINT32) ((gSoundBarInfo.volume & 0x7F) | ((UINT32) gSoundBarInfo.bMuteOnOff << 7));

        AUDIO_SetSoundBarParam (&_gMasterInfo, &setSoundBarParam);
        AUDIO_SetSoundBarPower (&_gMasterInfo, gSoundBarInfo.bPowerOnOff);
    }
    else
    {
        noti ("OPTIC_LG output is not opend\n");
        return -1;
    }

    noti ("sndout_optic_lg barID(%x) volume(%d) bMute(%x) bPower(%x).\n", gSoundBarInfo.barId,
        gSoundBarInfo.volume, gSoundBarInfo.bMuteOnOff, gSoundBarInfo.bPowerOnOff);
    return 0;
}

static int sndout_gain_audio_desc_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_INTEGER_GAIN_MAX;
    return 0;
}

static int sndout_gain_audio_desc_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    ucontrol->value.integer.value[0] = gAlsaAdGain;

    noti ("ui32Volume %d.\n", gAlsaAdGain);

    return 0;
}

static int sndout_gain_audio_desc (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    ALSA_RENDERER_INFO_T *ren = NULL;
    int gain = 0;
    int index = 0;

    gain = ucontrol->value.integer.value[0];

    if (gain > ALSA_INTEGER_GAIN_MAX)
    {
        error ("invalid parameter: gain(%d)\n", gain);
        return -1;
    }

    index = !alsa_sndout_main_audio_index;
    ren = &renderer_info[index];

    gAlsaAdGain = gain;
    gain = modify_input_ad_gain (index);

    if (ren->ren_info != NULL)
    {
        // Adjust BT Output for MS12 Audio Codec.
        if (_gSndOutOpenedOutput & COMMON_BLUETOOTH || _gSndOutOpenedOutput & COMMON_CAPTURE)
            adjust_input_bt_gain (index);
        else
            AUDIO_SetInputVolume (index, gain);
    }

    noti ("audio description gain : %d (input_gain:%d, ad_gain: %d), index : %d.\n", gAlsaAdGain,
        gAlsaSndoutInputInfo[index].gain, gain, index);

    return 0;
}

static int sndout_spk_output_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 4;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = 0xFFFFFF;
    return 0;
}

static int sndout_spk_output_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    ucontrol->value.integer.value[0] = _gSndOutSpkOutputNum;

    noti ("ui32I2SNum %d\n", _gSndOutSpkOutputNum);

    return 0;
}

static int sndout_spk_output (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    LX_AUD_MASTER_CONFIG_SPK_OUTPUT_T setSpeakerOutput = { };
    int spk_output_number = ucontrol->value.integer.value[0];

    if (spk_output_number < 0)
    {
        error ("invalid parameter: spk_output_number(%d)\n", spk_output_number);
        return -1;
    }

    setSpeakerOutput.spkOutput = LX_AUD_MASTER_SPK_PCM;
    setSpeakerOutput.ui32I2SNum = spk_output_number;
    setSpeakerOutput.samplingFreq = 48000;
    AUDIO_SetSpeakerOutput (&_gMasterInfo, &setSpeakerOutput);

    _gSndOutSpkOutputNum = spk_output_number;

    noti ("spk_output_number(%d)\n", spk_output_number);

    return 0;
}

static int sndout_earc_onoff_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = 0xFFFFFF;
    return 0;
}

static int sndout_earc_onoff_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    ucontrol->value.integer.value[0] = _gSndOutEarcOnOff;

    noti ("_gSndOutEarcOnOff %d\n", _gSndOutEarcOnOff);

    return 0;
}

static int sndout_earc_onoff (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    bool earcOnOff = false;
    bool preEarcOnOff = _gSndOutEarcOnOff;

    if (ucontrol->value.integer.value[0] < 0 || ucontrol->value.integer.value[0] > 1)
    {
        error ("invalid parameter: earcOnOff (%ld)\n", ucontrol->value.integer.value[0]);
        return -1;
    }

    earcOnOff = ucontrol->value.integer.value[0];
    _gSndOutEarcOnOff = earcOnOff;

    if (preEarcOnOff != earcOnOff)
    {
        int mainAudioIdx = 0;

        AUDIO_SetEarcOnOff (&_gMasterInfo, (BOOLEAN) earcOnOff);

        AUDIO_GetMainAudioIndex (&mainAudioIdx);

        sndout_connect_output (mainAudioIdx);
    }

    noti ("earcOnOff (%d)\n", earcOnOff);

    return 0;
}

static int sndout_earc_output_type_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 5;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = 0xFFFFFF;
    return 0;
}

static int sndout_earc_output_type_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    ucontrol->value.integer.value[0] = _gSndOutEarcOutputType.set_type;
    ucontrol->value.integer.value[1] = _gSndOutEarcOutputType.codec_type;
    ucontrol->value.integer.value[2] = _gSndOutEarcOutputType.channel_num;
    ucontrol->value.integer.value[3] = _gSndOutEarcOutputType.sample_rate;
    ucontrol->value.integer.value[4] = _gSndOutEarcOutputType.mix_option;

    noti ("Earc Output Type : st(%d), ct(%d), cn(%d), sr(%d), mo(%d).\n",
        _gSndOutEarcOutputType.set_type, _gSndOutEarcOutputType.codec_type,
        _gSndOutEarcOutputType.channel_num, _gSndOutEarcOutputType.sample_rate,
        _gSndOutEarcOutputType.mix_option);

    return 0;
}

static int sndout_earc_output_type (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    sndout_earc_output_set_type_t set_type = ucontrol->value.integer.value[0];
    sndout_earc_output_codec_type_t codec_type = ucontrol->value.integer.value[1];
    sndout_earc_output_channel_num_t channel_num = ucontrol->value.integer.value[2];
    sndout_earc_output_sample_rate_t sample_rate = ucontrol->value.integer.value[3];
    sndout_earc_output_mix_option_t mix_option = ucontrol->value.integer.value[4];
    bool bChanged = false;

    if (set_type > SNDOUT_EARC_OUTPUT_SET_USE || codec_type > SNDOUT_EARC_CODEC_MPEG4_AAC ||
        channel_num > SNDOUT_EARC_CHNUM_8 || sample_rate > SNDOUT_EARC_SAMPLERATE_192 ||
        mix_option > SNDOUT_EARC_MIXOPTION_ALL)
    {
        error ("invalid parameter: st(%d), ct(%d), cn(%d), sr(%d), mo(%d).\n", set_type, codec_type,
            channel_num, sample_rate, mix_option);
        return -1;
    }

    _gSndOutEarcOutputType.set_type = set_type;
    _gSndOutEarcOutputType.codec_type = codec_type;
    _gSndOutEarcOutputType.channel_num = channel_num;
    _gSndOutEarcOutputType.sample_rate = sample_rate;
    _gSndOutEarcOutputType.mix_option = mix_option;

    if ((gEarcOutputType.set_type != _gSndOutEarcOutputType.set_type) ||
        (gEarcOutputType.codec_type != _gSndOutEarcOutputType.codec_type) ||
        (gEarcOutputType.channel_num != _gSndOutEarcOutputType.channel_num) ||
        (gEarcOutputType.sample_rate != _gSndOutEarcOutputType.sample_rate) ||
        (gEarcOutputType.mix_option != _gSndOutEarcOutputType.mix_option))
        bChanged = true;

    // media인 경우 sndout_connect_output()에서 spdif changed evnet를 받아서 처리하는데
    // 아래 변수 설정보다 먼저 처리되는 경우가 있어 수정.
    gEarcOutputType.set_type = _gSndOutEarcOutputType.set_type;
    gEarcOutputType.codec_type = _gSndOutEarcOutputType.codec_type;
    gEarcOutputType.channel_num = _gSndOutEarcOutputType.channel_num;
    gEarcOutputType.sample_rate = _gSndOutEarcOutputType.sample_rate;
    gEarcOutputType.mix_option = _gSndOutEarcOutputType.mix_option;

    if (bChanged)
    {
        int mainAudioIdx = 0;

        AUDIO_GetMainAudioIndex (&mainAudioIdx);

        sndout_connect_output (mainAudioIdx);
    }

    noti ("Earc Output Type: st(%d), ct(%d), cn(%d), sr(%d), mo(%d).\n", set_type, codec_type,
        channel_num, sample_rate, mix_option);

    return 0;
}

static int sndout_timecount_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_INTEGER_MAX;
    return 0;
}

static int sndout_timecount_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    LX_AUD_INPUT_INT_COUNT_T getInputIntCount = { 0, 0 };

    AUDIO_GetInputIntCount (&getInputIntCount);

    ucontrol->value.integer.value[0] = getInputIntCount.ui32InputIntCount;
    ucontrol->value.integer.value[1] = getInputIntCount.ui32UnitClockCount;

    info ("TimeCount=%u, TimeBase=%u\n", getInputIntCount.ui32InputIntCount,
        getInputIntCount.ui32UnitClockCount);

    return 0;
}

static int sndout_resampling_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_INTEGER_MAX;
    return 0;
}

extern int alsa_cap_set_resampling (unsigned int freq);
extern unsigned int alsa_cap_get_resampling (void);
static int sndout_resampling_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    unsigned int outputFreq = 0;

    if (gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_WISA].modPcmcvt)
    {
        ucontrol->value.integer.value[0] = gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_WISA].freq;
        info ("get output freq=%u\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_WISA].freq);
        return 0;
    }

    outputFreq = alsa_cap_get_resampling ();

    ucontrol->value.integer.value[0] = outputFreq;
    info ("get output freq=%u\n", outputFreq);

    return 0;
}

static int sndout_resampling_put (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    unsigned int outputFreq;

    outputFreq = ucontrol->value.integer.value[0];
    noti ("set output freq=%u\n", outputFreq);

    if (gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_WISA].modPcmcvt)
    {
        gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_WISA].freq = outputFreq;
        AUDIO_IMC_SetParam (gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_WISA].modPcmcvt,
            "out-sampling-rate=%d", outputFreq);
        return 0;
    }

    if (alsa_cap_set_resampling (outputFreq) != 0)
    {
        noti ("alsa_cap_set_resampling(%u) err\n", outputFreq);
        return -1;
    }

    return 0;
}

// http://collab.lge.com/main/pages/viewpage.action?pageId=940358726#id-[ALSA]SNDOUT(ENG)-%22SndouteAC3ATMOSEncodeOnOff%22
static int sndout_eac3_atmos_encode_onoff_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_INTEGER_MAX;
    return 0;
}

static int sndout_eac3_atmos_encode_onoff_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    ucontrol->value.integer.value[0] = _gSndOuteAC3AtmosEncodeOnOff;
    info ("get beAC3AtmosEncodeOn=%d\n", _gSndOuteAC3AtmosEncodeOnOff);

    return 0;
}

static int sndout_eac3_atmos_encode_onoff_put (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int beAC3AtmosEncodeOn = ucontrol->value.integer.value[0];

    if (beAC3AtmosEncodeOn < OFF || beAC3AtmosEncodeOn > ON)
    {
        error ("invalid parameter: beAC3AtmosEncodeOn (%d)\n", beAC3AtmosEncodeOn);
        return -1;
    }

    if (_gSndOuteAC3AtmosEncodeOnOff == beAC3AtmosEncodeOn)
    {
        noti ("beAC3AtmosEncodeOn(%d) is the same as current(%d)\n", beAC3AtmosEncodeOn,
            _gSndOuteAC3AtmosEncodeOnOff);
        return 0;
    }

    KDRV_AUDIO_SeteAC3AtmosEncodeOn (beAC3AtmosEncodeOn);
    _gSndOuteAC3AtmosEncodeOnOff = beAC3AtmosEncodeOn;

    noti ("set beAC3AtmosEncodeOn(%d)\n", beAC3AtmosEncodeOn);

    return 0;
}

#include "audio_delay_table.h"
static int _lookup_delay_table (int src, int codec, int type)
{
    int delay = 0;
    int i = 0;
    for (i = 0; i < ARRAY_SIZE (delay_table_ms); i++)
    {
        if (src == delay_table_ms[i].src && codec == delay_table_ms[i].codec
            && type == delay_table_ms[i].type)
            return delay_table_ms[i].delay;
    }

    return delay;
}

static void _get_spdif_arc_output_type_index (int index,
    sndout_optic_mode_ext_type_t optic_output_type, sndout_arc_mode_ext_type_t arc_output_type,
    LX_AUD_MASTER_IEC_OUT_ENCODED_T * optic_output, LX_AUD_MASTER_IEC_OUT_ENCODED_T * arc_output,
    unsigned int *optic_ch_num, unsigned int *arc_ch_num);

static delay_output_type_t _get_current_output (common_input_ext_type_t input, int port,
    common_output_ext_type_t output)
{
    delay_output_type_t ret = DELAY_OUTPUT_MAX;

    if (output == COMMON_SPK)
    {
        ret = DELAY_OUTPUT_SPK;
        //TODO: BT surround ?
        if (_gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK] == LGSE_MODE_LGSE_ONLY)
            ret = DELAY_OUTPUT_SPK;
        else if (_gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK] == LGSE_MODE_LGSE_ATMOS)
            ret = DELAY_OUTPUT_SPK_DAP;
        else if (_gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK] == LGSE_MODE_LGSE_AISOUND)
        {
            ret = DELAY_OUTPUT_SPK_AISE_BYPASS;
            //TODO: AISE gen ?
            if (_gMasterInfo.seModeParam[LX_AUD_MASTER_SE_PARAM_SPK][LX_AUD_MASTER_SE_ID_0] ==
                0x6409C647)
                ret = DELAY_OUTPUT_SPK_AISE_GEN_1_2;
            else if (_gMasterInfo.seModeParam[LX_AUD_MASTER_SE_PARAM_SPK][LX_AUD_MASTER_SE_ID_0] ==
                0x24090E47)
                ret = DELAY_OUTPUT_SPK_AISE_GEN_1;
            else if (_gMasterInfo.seModeParam[LX_AUD_MASTER_SE_PARAM_SPK][LX_AUD_MASTER_SE_ID_0] ==
                0x4409C64F)
                ret = DELAY_OUTPUT_SPK_AISE_GEN_2;
            //TODO: multichannel -> BYPASS
        }
    }
    else if (output == COMMON_OPTIC || output == COMMON_ARC)
    {
        LX_AUD_MASTER_IEC_OUT_ENCODED_T opticEncoderOutput;
        LX_AUD_MASTER_IEC_OUT_ENCODED_T arcEncoderOutput;
        unsigned int opticCh;
        unsigned int arcCh;
        int dec_info_index = 0;

        if (input == COMMON_INPUT_ADEC)
            dec_info_index = port;
        else
            dec_info_index = -1;

        _get_spdif_arc_output_type_index (dec_info_index,
            gAlsaSndoutSpdifOutputType.optic_output_type,
            gAlsaSndoutSpdifOutputType.arc_output_type, &opticEncoderOutput, &arcEncoderOutput,
            &opticCh, &arcCh);

        if (output == COMMON_OPTIC)
        {
            switch (opticEncoderOutput)
            {
                case LX_AUD_MASTER_IEC_OUT_ENCODED_NONE:
                    ret = DELAY_OUTPUT_SPDIF_PCM;
                    break;
                case LX_AUD_MASTER_IEC_OUT_ENCODED_DD:
                case LX_AUD_MASTER_IEC_OUT_ENCODED_DDP:
                    ret = DELAY_OUTPUT_SPDIF_DD;
                    break;
                case LX_AUD_MASTER_IEC_OUT_ENCODED_AAC:
                    ret = DELAY_OUTPUT_SPDIF_AAC;
                    break;
                case LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS:
                    ret = DELAY_OUTPUT_SPDIF_PASSTHRU;
                    break;
                default:
                    ret = DELAY_OUTPUT_MAX;
                    break;
            }
        }

        if (output == COMMON_ARC)
        {
            switch (arcEncoderOutput)
            {
                case LX_AUD_MASTER_IEC_OUT_ENCODED_NONE:
                    ret = DELAY_OUTPUT_ARC_PCM;
                    break;
                case LX_AUD_MASTER_IEC_OUT_ENCODED_DD:
                case LX_AUD_MASTER_IEC_OUT_ENCODED_DDP:
                    ret = DELAY_OUTPUT_ARC_DDP;
                    break;
                case LX_AUD_MASTER_IEC_OUT_ENCODED_AAC:
                    ret = DELAY_OUTPUT_ARC_AAC;
                    break;
                case LX_AUD_MASTER_IEC_OUT_ENCODED_MAT:
                    ret = DELAY_OUTPUT_ARC_MAT;
                    break;
                case LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS:
                    ret = DELAY_OUTPUT_ARC_PASSTHRU;
                    break;
                default:
                    ret = DELAY_OUTPUT_MAX;
                    break;
            }
        }
    }
    else if (output == COMMON_OPTIC_LG)
    {
        ret = DELAY_OUTPUT_SPDIF_PCM;
    }
    else if (output == COMMON_BLUETOOTH || output == COMMON_WISA || output == COMMON_SE_BT
        || output == COMMON_CAPTURE)
    {
        ret = DELAY_OUTPUT_BT;
    }
    else if (output == COMMON_HP)
    {
        ret = DELAY_OUTPUT_HP;
    }

    return ret;
}

static int sndout_audio_latency_time_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 8;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_INTEGER_MAX;
    return 0;
}

static int sndout_audio_latency_time_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int delay;
    delay_output_type_t output;

    int master_output = LX_AUD_MASTER_OUTPUT_MAX;
    int master_index = 0;
    int codec = ADEC_SRC_CODEC_PCM;

    master_index =
        sndout_convert_input (_gSndoutAudioLatencyQuery.input, _gSndoutAudioLatencyQuery.port);
    master_output = sndout_convert_output (_gSndoutAudioLatencyQuery.output);

    // decoder codec info
    if (_gSndoutAudioLatencyQuery.input == COMMON_INPUT_ADEC)
    {
        codec = decoder_convert_lxcodec (_gSndoutAudioLatencyQuery.port);
        if (codec == -1)
            codec = decoder_convert_lxcodec_mainaudio ();
    }
    else
    {
        codec = ADEC_SRC_CODEC_PCM;
    }

    // output info
    output =
        _get_current_output (_gSndoutAudioLatencyQuery.input, _gSndoutAudioLatencyQuery.port,
        _gSndoutAudioLatencyQuery.output);

    noti ("src:%d, codec:0x%x, output:%d", _gSndoutAudioLatencyQuery.src, codec, output);

    delay = _lookup_delay_table (_gSndoutAudioLatencyQuery.src, codec, output);

    ucontrol->value.integer.value[0] = _gSndoutAudioLatencyQuery.input;
    ucontrol->value.integer.value[1] = _gSndoutAudioLatencyQuery.port;
    ucontrol->value.integer.value[2] = _gSndoutAudioLatencyQuery.src;
    ucontrol->value.integer.value[3] = _gSndoutAudioLatencyQuery.output;
    ucontrol->value.integer.value[4] = 0;
    ucontrol->value.integer.value[5] = 0;
    ucontrol->value.integer.value[6] = 0;
    ucontrol->value.integer.value[7] = delay;
    return 0;
}

static int sndout_audio_latency_time_put (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int input_type = ucontrol->value.integer.value[0];
    int port_index = ucontrol->value.integer.value[1];
    int input_source = ucontrol->value.integer.value[2];
    int output_type = ucontrol->value.integer.value[3];

    int master_output = LX_AUD_MASTER_OUTPUT_MAX;
    int master_index = 0;

    master_index = sndout_convert_input (input_type, port_index);
    if (master_index < 0)
    {
        error ("invalid input(input:0x%x, port:%d)\n", input_type, port_index);
        return -(EINVAL);
    }
    master_output = sndout_convert_output (output_type);
    if (master_output < 0)
    {
        error ("invalid output(0x%x)\n", output_type);
        return -(EINVAL);
    }
    if (input_source < DELAY_INPUT_SRC_UNKNOWN || input_source >= DELAY_INPUT_SRC_MAX)
    {
        error ("invalid input_source(0x%x)\n", input_source);
        return -(EINVAL);
    }

    _gSndoutAudioLatencyQuery.input = input_type;
    _gSndoutAudioLatencyQuery.port = port_index;
    _gSndoutAudioLatencyQuery.src = input_source;
    _gSndoutAudioLatencyQuery.output = output_type;

    noti ("input 0x%x portnumber %d input_source %d output 0x%x .\n", input_type, port_index,
        input_source, output_type);

    return 0;
}

static int sndout_capture_path_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_INTEGER_MAX;
    return 0;
}

static int sndout_capture_path_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    ucontrol->value.integer.value[0] = _gAlsaCaptureSource;

    return 0;
}

static int sndout_capture_path_put (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
/*
 * SNDOUT_CAPTURE_PATH_ADEC0 = 0x01
Set capture path to ADEC0

SNDOUT_CAPTURE_PATH_ADEC1 = 0x02
Set capture path to ADEC1

SNDOUT_CAPTURE_PATH_MIXER = 0x03
Set capture path to mixer output ( SE output)

SNDOUT_CAPTURE_PATH_OUT_SPK = 0x04
Set capture path to Speaker output (SE output)

SNDOUT_CAPTURE_PATH_OUT_OPTICAL = 0x05
Set capture path to Optical output

SNDOUT_CAPTURE_PATH_OUT_ARC = 0x06
Set capture path to ARC output

SNDOUT_CAPTURE_PATH_OUT_HP = 0x07
Set capture path to HP output
*/
    int capture_source = ucontrol->value.integer.value[0];
    if (capture_source < 0)
    {
        error ("invalid capture source:%d", capture_source);
        return -(EINVAL);
    }
    _gAlsaCaptureSource = capture_source;

    if (capture_source < 3)
        capture_source = 0;
    else if (capture_source == 0x3)
        capture_source = ADEC_MODULE_MIX_0;
    else if (capture_source == 0x4)
        capture_source = ADEC_MODULE_OUT_PCM;
    else if (capture_source == 0x5)
        capture_source = ADEC_MODULE_OUT_SPDIF;
    else if (capture_source == 0x6)
        capture_source = ADEC_MODULE_OUT_ARC;
    else if (capture_source == 0x7)
        capture_source = ADEC_MODULE_OUT_PCMSUB;

    gAlsaCaptureSource = capture_source;

    return 0;
}

static int sndout_low_latency_mode_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 24;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_INTEGER_MAX;
    return 0;
}

static int sndout_low_latency_mode_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    int i = 0;

    for (i = 0; i < ALSA_SNDOUT_INPUT_NUM; i++)
    {
        if (i < ALSA_SNDOUT_DEC_NUM)
            ucontrol->value.integer.value[i * 2] = i;
        else
            ucontrol->value.integer.value[i * 2] = i - ALSA_SNDOUT_DEC_NUM;

        ucontrol->value.integer.value[i * 2 + 1] = gAlsaSndoutLowLatencyInfo[i];
    }

    return 0;
}

static int sndout_low_latency_mode_put (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    common_input_ext_type_t input_type = COMMON_NO_INPUT;
    int input_port_num = 0;
    low_latency_mode_type_t low_latency_mode = LOW_LATENCY_MODE_OFF;
    int master_index = 0;
    int alsa_index = 0;

    input_type = ucontrol->value.integer.value[0];
    input_port_num = ucontrol->value.integer.value[1];
    low_latency_mode = ucontrol->value.integer.value[2];

    if (low_latency_mode < LOW_LATENCY_MODE_OFF || low_latency_mode > LOW_LATENCY_MODE_BYPASS_FADER)
    {
        error ("invalid parameter: low_latency_mode(%d)\n", low_latency_mode);
        return -1;
    }

    master_index = sndout_convert_input (input_type, input_port_num);
    alsa_index = sndout_convert_index (input_type, input_port_num);
    if (alsa_index < 0)
    {
        error ("invalid alsa index(%d)\n", alsa_index);
        return -1;
    }

    KDRV_AUDIO_SetLowLatencyMode (master_index, low_latency_mode);
    gAlsaSndoutLowLatencyInfo[alsa_index] = low_latency_mode;

    noti ("low_latency_mode[%d] = %d\n", input_port_num, low_latency_mode);

    return 0;
}


static const struct snd_kcontrol_new sndout_controls[] = {
    /* *INDENT-OFF* */
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = SNDOUT_OPEN,
            .info = sndout_open_info,
            .get = sndout_open_get,
            .put = sndout_open,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = SNDOUT_CLOSE,
            .info = sndout_open_info,
            .get = sndout_close_get,
            .put = sndout_close,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = SNDOUT_CONNECT,
            .info = sndout_connect_info,
            .get = sndout_connect_get,
            .put = sndout_connect,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = SNDOUT_DISCONNECT,
            .info = sndout_disconnect_info,
            .get = sndout_disconnect_get,
            .put = sndout_disconnect,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = GAIN_INPUT_DURATION,
            .info = sndout_gain_duration_info,
            .get = sndout_gain_duration_get,
            .put = sndout_gain_duration,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = GAIN_INPUT,
            .info = sndout_gain_input_info,
            .get = sndout_gain_input_get,
            .put = sndout_gain_input,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = GAIN_OUTPUT,
            .info = sndout_gain_output_info,
            .get = sndout_gain_output_get,
            .put = sndout_gain_output,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = GAIN_AUDIODESCRIPTION,
            .info = sndout_gain_audio_desc_info,
            .get = sndout_gain_audio_desc_get,
            .put = sndout_gain_audio_desc,
        },

    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = MUTE_INPUT,
            .info = sndout_mute_input_info,
            .get = sndout_mute_input_get,
            .put = sndout_mute_input,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = MUTE_OUTPUT,
            .info = sndout_mute_output_info,
            .get = sndout_mute_output_get,
            .put = sndout_mute_output,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = DELAY_INPUTOUTPUT,
            .info = sndout_delay_inoutput_info,
            .get = sndout_delay_inoutput_get,
            .put = sndout_delay_inoutput,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = SNDOUT_MAINAUDIO_OUTPUT,
            .info = sndout_mainaudio_output_info,
            .get = sndout_mainaudio_output_get,
            .put = sndout_mainaudio_output,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = SNDOUT_SPDIF_OUTPUTTYPE,
            .info = sndout_spdif_output_type_info,
            .get = sndout_spdif_output_type_get,
            .put = sndout_spdif_output_type,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = SNDOUT_SPDIF_CATERGORYCODE,
            .info = sndout_spdif_category_code_info,
            .get = sndout_spdif_category_code_get,
            .put = sndout_spdif_category_code,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = SNDOUT_SPDIF_COPYPROTECTIONINFO,
            .info = sndout_spdif_copy_protection_info,
            .get = sndout_spdif_copy_protection_get,
            .put = sndout_spdif_copy_protection,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = SNDOUT_OPTIC_LIGHTONOFF,
            .info = sndout_optic_light_onoff_info,
            .get = sndout_optic_light_onoff_get,
            .put = sndout_optic_light_onoff,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = SNDOUT_ARC_ONOFF,
            .info = sndout_arc_onoff_info,
            .get = sndout_arc_onoff_get,
            .put = sndout_arc_onoff,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = SNDOUT_OPTIC_LG,
            .info = sndout_optic_lg_info,
            .get = sndout_optic_lg_get,
            .put = sndout_optic_lg,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = SNDOUT_SPK_OUTPUT,
            .info = sndout_spk_output_info,
            .get = sndout_spk_output_get,
            .put = sndout_spk_output,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = SNDOUT_EARC_ONOFF,
            .info = sndout_earc_onoff_info,
            .get = sndout_earc_onoff_get,
            .put = sndout_earc_onoff,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = SNDOUT_EARC_OUTPUT_TYPE,
            .info = sndout_earc_output_type_info,
            .get = sndout_earc_output_type_get,
            .put = sndout_earc_output_type,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = "Ms12 Version",
            .info = sndout_ms12version_info,
            .get = sndout_ms12version_get,
            .put = sndout_ms12version,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = SNDOUT_CAPTURE_INPUT_TIMECLOCK,
            .info = sndout_timecount_info,
            .get = sndout_timecount_get,
            .access = SNDRV_CTL_ELEM_ACCESS_READ,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = SNDOUT_CAPTURE_OUTPUT_RESAMPLING,
            .info = sndout_resampling_info,
            .get = sndout_resampling_get,
            .put = sndout_resampling_put,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = SNDOUT_EAC3_ATMOS_ENCODE_ONOFF,
            .info = sndout_eac3_atmos_encode_onoff_info,
            .get = sndout_eac3_atmos_encode_onoff_get,
            .put = sndout_eac3_atmos_encode_onoff_put,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = AUDIO_LATENCY_TIME,
            .info = sndout_audio_latency_time_info,
            .get = sndout_audio_latency_time_get,
            .put = sndout_audio_latency_time_put,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
#ifndef SNDOUT_AUDIO_CAPTURE_PATH
#define SNDOUT_AUDIO_CAPTURE_PATH "Sndout Audio Capture Path"
#endif
            .name = SNDOUT_AUDIO_CAPTURE_PATH,
            .info = sndout_capture_path_info,
            .get = sndout_capture_path_get,
            .put = sndout_capture_path_put,
        },
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = LOW_LATENCY_MODE,
            .info = sndout_low_latency_mode_info,
            .get = sndout_low_latency_mode_get,
            .put = sndout_low_latency_mode_put,
        },
    /* *INDENT-ON* */
};

int sndout_get_input_info (int index, int *gain, int *mute, int *delay)
{
    if (index < 0 || index >= ALSA_SNDOUT_INPUT_NUM)
    {
        noti ("invalid index(%d)\n", index);
        return -1;
    }

    if (gain)
        *gain = gAlsaSndoutInputInfo[index].gain;
    if (mute)
        *mute = gAlsaSndoutInputInfo[index].mute;
    if (delay)
        *delay = gAlsaSndoutInputInfo[index].delay;

    return 0;
}

int sndout_get_gain_duration_info (int index, int *gain, int *duration)
{
    if (index < 0 || index >= ALSA_SNDOUT_INPUT_NUM)
    {
        error ("invalid index(%d)\n", index);
        return -1;
    }

    if (gain)
        *gain = gAlsaSndoutGainDurationInfo[index].gain;
    if (duration)
        *duration = gAlsaSndoutGainDurationInfo[index].duration;

    return 0;
}

static int _proc_amixer_status_show (struct seq_file *m, void *data)
{
    char renOpened[64];
    char openedIndex[8];
    int i;

    renOpened[0] = '\0';
    openedIndex[0] = '\0';

    // check render opend
    for (i = 0; i < DEV_REN_NUM_MPB_IN; i++)
    {
        struct aud_renderer_info *info;

        info = KDRV_AUDIO_GetRendererInfoIndex (i + DEV_REN_NUM_DEC_IN);
        if (!info)
            continue;
        if (!info->alloc_dev)
            continue;

        if (renOpened[0] != '\0')
            sprintf (openedIndex, ",%d", i);
        else
            sprintf (openedIndex, "%d", i);

        strcat (renOpened, openedIndex);
    }

    seq_printf (m, "version=linuxtv-ext-header ver.%d.%d.%d (submissions/%d)\n",
        LINUXTV_EXT_VER_MAJOR, LINUXTV_EXT_VER_MINOR, LINUXTV_EXT_VER_PATCH,
        LINUXTV_EXT_VER_SUBMISSION);
    seq_printf (m, "openedPort %s\n", renOpened);

    return 0;
}

static int _proc_amixer_status_open (struct inode *inode, struct file *file)
{
    int ret;

    ret = single_open (file, _proc_amixer_status_show, NULL);
    if (ret < 0)
        return ret;

    return ret;
}

static void _get_spdif_arc_output_type_index (int index,
    sndout_optic_mode_ext_type_t optic_output_type, sndout_arc_mode_ext_type_t arc_output_type,
    LX_AUD_MASTER_IEC_OUT_ENCODED_T * optic_output, LX_AUD_MASTER_IEC_OUT_ENCODED_T * arc_output,
    unsigned int *optic_ch_num, unsigned int *arc_ch_num)
{
    LX_AUD_MASTER_IEC_OUT_ENCODED_T opticEncoderOutput;
    LX_AUD_MASTER_IEC_OUT_ENCODED_T arcEncoderOutput;
    unsigned int opticCh;
    unsigned int arcCh;
    struct aud_decoder_info *pDecInfo = NULL;

    pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (index);
    if (pDecInfo != NULL)
    {
        if (_is_decinfo_eac3 (pDecInfo))
        {
            // SDPIF
            opticEncoderOutput =
                sndout_convert_optic_encoder_type (optic_output_type, pDecInfo->decParam.input,
                LX_AUD_CODEC_EAC3_ATMOS);

            // ARC
            arcEncoderOutput =
                sndout_convert_arc_encoder_type (arc_output_type, pDecInfo->decParam.input,
                LX_AUD_CODEC_EAC3_ATMOS);
        }
        else
        {
            // SDPIF
            opticEncoderOutput =
                sndout_convert_optic_encoder_type (optic_output_type, pDecInfo->decParam.input,
                pDecInfo->decParam.codecType);

            // ARC
            arcEncoderOutput =
                sndout_convert_arc_encoder_type (arc_output_type, pDecInfo->decParam.input,
                pDecInfo->decParam.codecType);
        }

        // EARC
        if (_gSndOutEarcOnOff)
        {
            if (_gSndOutEarcOutputType.set_type == SNDOUT_EARC_OUTPUT_SET_NONE)
            {
                // use ARC encoder output
            }
            else if (_gSndOutEarcOutputType.set_type == SNDOUT_EARC_OUTPUT_SET_USE)
            {
                arcEncoderOutput =
                    _select_earc_use_encoded_output (pDecInfo, _gSndOutEarcOutputType.codec_type,
                    _gSndOutEarcOutputType.mix_option);
            }
            else
            {
                arcEncoderOutput =
                    _select_earc_org_encoded_output (pDecInfo, _gSndOutEarcOutputType.mix_option);
            }
        }

        opticCh = pDecInfo->ui32ChannelNum;
        arcCh = pDecInfo->ui32ChannelNum;
    }
    else
    {
        // SPDIF
        if (optic_output_type == SNDOUT_OPTIC_FORCED_AC3_5_1)
        {
            opticEncoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_DD;
            opticCh = 6;
        }
        else
        {
            opticEncoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;
            opticCh = 2;
        }

        // ARC
        if (arc_output_type == SNDOUT_ARC_FORCED_AC3)
        {
            arcEncoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_DD;
            arcCh = 6;
        }
        else if (arc_output_type == SNDOUT_ARC_FORCED_EAC3)
        {
            arcEncoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_DDP;
            arcCh = 8;
        }
        else
        {
            arcEncoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;
            arcCh = 2;
        }
    }

    if (opticEncoderOutput == LX_AUD_MASTER_IEC_OUT_ENCODED_NONE)
        opticCh = 2;
    if (arcEncoderOutput == LX_AUD_MASTER_IEC_OUT_ENCODED_NONE)
        arcCh = 2;

    if (optic_output)
        *optic_output = opticEncoderOutput;
    if (arc_output)
        *arc_output = arcEncoderOutput;
    if (optic_ch_num)
        *optic_ch_num = opticCh;
    if (arc_ch_num)
        *arc_ch_num = arcCh;
}

static void _get_spdif_arc_output_type (sndout_optic_mode_ext_type_t optic_output_type,
    sndout_arc_mode_ext_type_t arc_output_type, LX_AUD_MASTER_IEC_OUT_ENCODED_T * optic_output,
    LX_AUD_MASTER_IEC_OUT_ENCODED_T * arc_output, unsigned int *optic_ch_num,
    unsigned int *arc_ch_num)
{
    int mainoutput = 0;

    AUDIO_GetMainAudioIndex (&mainoutput);

    _get_spdif_arc_output_type_index (mainoutput, optic_output_type,
        arc_output_type, optic_output, arc_output, optic_ch_num, arc_ch_num);
}

static int encoder_processing_delay[LX_AUD_MASTER_IEC_OUT_ENCODED_MAX] = {
    [LX_AUD_MASTER_IEC_OUT_ENCODED_DD] = 30,
    [LX_AUD_MASTER_IEC_OUT_ENCODED_DDP] = 30,
    [LX_AUD_MASTER_IEC_OUT_ENCODED_DTS] = 0,
    [LX_AUD_MASTER_IEC_OUT_ENCODED_AAC] = 20,
    [LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS] = 0,
    [LX_AUD_MASTER_IEC_OUT_ENCODED_MAT] = 20,
};

module_param_array (encoder_processing_delay, int, NULL, 0644);

static int speaker_processing_delay[] = {
    [LGSE_MODE_LGSE_ONLY] = 10,
    [LGSE_MODE_LGSE_ATMOS] = 15,
    [LGSE_MODE_LGSE_AISOUND] = 20,
};

module_param_array (speaker_processing_delay, int, NULL, 0644);

static int _proc_sndout_status_show (struct seq_file *m, void *data)
{
    int mainOutputIndex = 0;
    char mainOutput[64];
    char decConnected[64];
    char renConnected[64];
    char connectedIndex[8];
    LX_AUD_MASTER_IEC_OUT_ENCODED_T opticEncoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;
    LX_AUD_MASTER_IEC_OUT_ENCODED_T arcEncoderOutput = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;
    unsigned int opticCh = 0;
    unsigned int arcCh = 0;
    int i;
    const char *opticOutType[SNDOUT_OPTIC_BYPASS_AAC + 1] = {
        "NONE", "PCM", "AUTO", "AUTO_AAC", "HALF_AUTO", "HALF_AUTO_AAC", "FORCED_AC3_5_1", "BYPASS",
        "BYPASS_AAC"
    };
    const char *arcOutType[SNDOUT_ARC_BYPASS_EAC3_MPEG4_AAC + 1] = {
        "NONE", "PCM", "AUTO", "AUTO_AAC", "AUTO_EAC3", "AUTO_EAC3_AAC", "HALF_AUTO",
        "HALF_AUTO_AAC", "HALF_AUTO_EAC3", "HALF_AUTO_EAC3_AAC", "FORCED_AC3", "FORCED_EAC3",
        "BYPASS", "BYPASS_AAC", "BYPASS_EAC3", "BYPASS_EAC3_AAC", "BYPASS_EAC3_MPEG4_AAC"
    };
    const char *copyProtection[LX_AUD_MASTER_SPDIF_COPY_NEVER + 1] = {
        "FREE", "NO_MORE", "ONCE", "NEVER"
    };
    const char *opticArcOuputCode[LX_AUD_MASTER_IEC_OUT_ENCODED_MAX] = {
        "PCM", "DD", "DDP", "DTS", "AAC", "Pass-Through", "MAT"
    };
    int mainInputDelay = 0;
    unsigned int underflowCount = 0;
    LX_AUD_MASTER_OUTPUT_T master_output = LX_AUD_MASTER_OUTPUT_MAX;

    _get_spdif_arc_output_type (gAlsaSndoutSpdifOutputType.optic_output_type,
        gAlsaSndoutSpdifOutputType.arc_output_type, &opticEncoderOutput, &arcEncoderOutput,
        &opticCh, &arcCh);

    AUDIO_GetMainAudioIndex (&mainOutputIndex);
    sndout_get_input_info (mainOutputIndex, NULL, NULL, &mainInputDelay);
    info ("main input index %d, delay %d\n", mainOutputIndex, mainInputDelay);

    seq_printf (m, "version=linuxtv-ext-header ver.%d.%d.%d (submissions/%d)\n",
        LINUXTV_EXT_VER_MAJOR, LINUXTV_EXT_VER_MINOR, LINUXTV_EXT_VER_PATCH,
        LINUXTV_EXT_VER_SUBMISSION);

    master_output = sndout_convert_output (COMMON_SPK);
    underflowCount = 0;
    AUDIO_GetOutputUnderflowCount (master_output, &underflowCount);

    seq_printf (m, "[SPK]\n");
    seq_printf (m, "Open=%d\n", _gSndOutOpenedOutput & COMMON_SPK ? 1 : 0);
    seq_printf (m, "Connect=%d\n", sndout_output_connected_any (COMMON_SPK) ? 1 : 0);
    seq_printf (m, "SpkOutputChannel=%u\n", _gMasterInfo.ui32I2SNum);
    seq_printf (m, "Gain=0x%X\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_SPK].gain);
    seq_printf (m, "Mute=%d\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_SPK].mute);
    seq_printf (m, "Delay=%d\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_SPK].delay);
    seq_printf (m, "ProcessingDelay=%d\n",
        mainInputDelay + gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_SPK].delay +
        _gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK] <
        ARRAY_SIZE (speaker_processing_delay) ?
        speaker_processing_delay[_gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK]] : 0);
    seq_printf (m, "I2SNumber=%d\n", _gSndOutSpkOutputNum);
    seq_printf (m, "Underflow=%d\n", underflowCount);
    seq_printf (m, "\n");

    master_output = sndout_convert_output (COMMON_OPTIC);
    underflowCount = 0;
    AUDIO_GetOutputUnderflowCount (master_output, &underflowCount);

    seq_printf (m, "[OPTIC]\n");
    seq_printf (m, "Open=%d\n", _gSndOutOpenedOutput & COMMON_OPTIC ? 1 : 0);
    seq_printf (m, "Connect=%d\n", sndout_output_connected_any (COMMON_OPTIC) ? 1 : 0);
    seq_printf (m, "Light=%d\n", _gMasterInfo.spdifOnOff);
    seq_printf (m, "OpticMode=%s\n", opticOutType[gAlsaSndoutSpdifOutputType.optic_output_type]);
    seq_printf (m, "OutputCodec=%s\n", opticArcOuputCode[opticEncoderOutput]);
    seq_printf (m, "OutputChannel=%u\n", opticCh);
    seq_printf (m, "SrcCopyProtection=%s\n", copyProtection[_gMasterInfo.spdifScms]);
    seq_printf (m, "OutputCopyProtection=%s\n", copyProtection[_gMasterInfo.spdifScms]);
    seq_printf (m, "Gain=0x%X\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_OPTIC].gain);
    seq_printf (m, "Mute=%d\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_OPTIC].mute);
    seq_printf (m, "Delay=%d\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_OPTIC].delay);
    seq_printf (m, "ProcessingDelay=%d\n",
        mainInputDelay + gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_OPTIC].delay +
        encoder_processing_delay[opticEncoderOutput]);
    seq_printf (m, "Underflow=%d\n", underflowCount);
    seq_printf (m, "\n");

    master_output = sndout_convert_output (COMMON_OPTIC_LG);
    underflowCount = 0;
    AUDIO_GetOutputUnderflowCount (master_output, &underflowCount);

    seq_printf (m, "[OPTIC_LG]\n");
    seq_printf (m, "Open=%d\n", _gSndOutOpenedOutput & COMMON_OPTIC_LG ? 1 : 0);
    seq_printf (m, "Connect=%d\n", sndout_output_connected_any (COMMON_OPTIC_LG) ? 1 : 0);
    seq_printf (m, "Light=%d\n", _gMasterInfo.spdifOnOff);
    seq_printf (m, "OutputCodec=%s\n", "PCM");
    seq_printf (m, "OutputChannel=%d\n", 2);
    seq_printf (m, "SrcCopyProtection=%s\n", copyProtection[_gMasterInfo.spdifScms]);
    seq_printf (m, "OutputCopyProtection=%s\n", copyProtection[_gMasterInfo.spdifScms]);
    seq_printf (m, "SoundBarID=0x%X\n", gSoundBarInfo.barId);
    seq_printf (m, "SoundBarVolume=%d\n", gSoundBarInfo.volume);
    seq_printf (m, "SoundBarMute=%d\n", gSoundBarInfo.bMuteOnOff);
    seq_printf (m, "SoundBarPower=%d\n", gSoundBarInfo.bPowerOnOff);
    seq_printf (m, "Gain=0x%X\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_OPTIC_LG].gain);
    seq_printf (m, "Mute=%d\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_OPTIC_LG].mute);
    seq_printf (m, "Delay=%d\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_OPTIC_LG].delay);
    seq_printf (m, "ProcessingDelay=%d\n",
        mainInputDelay + gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_OPTIC_LG].delay +
        encoder_processing_delay[opticEncoderOutput]);
    seq_printf (m, "Underflow=%d\n", underflowCount);
    seq_printf (m, "\n");

    master_output = sndout_convert_output (COMMON_OPTIC_LG);
    underflowCount = 0;
    AUDIO_GetOutputUnderflowCount (master_output, &underflowCount);

    seq_printf (m, "[ARC]\n");
    seq_printf (m, "Open=%d\n", _gSndOutOpenedOutput & COMMON_ARC ? 1 : 0);
    seq_printf (m, "Connect=%d\n", sndout_output_connected_any (COMMON_ARC) ? 1 : 0);
    seq_printf (m, "ArcOnOff=%d\n", _gMasterInfo.arcOnOff);
    seq_printf (m, "ArcMode=%s\n", arcOutType[gAlsaSndoutSpdifOutputType.arc_output_type]);
    seq_printf (m, "OutputCodec=%s\n", opticArcOuputCode[arcEncoderOutput]);
    seq_printf (m, "OutputChannel=%u\n", arcCh);
    seq_printf (m, "SrcCopyProtection=%s\n", copyProtection[_gMasterInfo.arcScms]);
    seq_printf (m, "OutputCopyProtection=%s\n", copyProtection[_gMasterInfo.arcScms]);
    seq_printf (m, "Gain=0x%X\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_ARC].gain);
    seq_printf (m, "Mute=%d\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_ARC].mute);
    seq_printf (m, "Delay=%d\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_ARC].delay);
    seq_printf (m, "ProcessingDelay=%d\n",
        mainInputDelay + gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_ARC].delay +
        encoder_processing_delay[arcEncoderOutput]);
    seq_printf (m, "Underflow=%d\n", underflowCount);
    seq_printf (m, "\n");

    master_output = sndout_convert_output (COMMON_ARC);
    underflowCount = 0;
    AUDIO_GetOutputUnderflowCount (master_output, &underflowCount);

    seq_printf (m, "[EARC]\n");
    seq_printf (m, "EArcOnOff=%s\n", _gSndOutEarcOnOff ? "On" : "Off");
    seq_printf (m, "Set_type=%d\n", _gSndOutEarcOutputType.set_type);
    seq_printf (m, "Codec_type=%d\n", _gSndOutEarcOutputType.codec_type);
    seq_printf (m, "Channel_num=%d\n", _gSndOutEarcOutputType.channel_num);
    seq_printf (m, "Sample_rate=%d\n", _gSndOutEarcOutputType.sample_rate);
    seq_printf (m, "Mix_option=%d\n", _gSndOutEarcOutputType.mix_option);
    seq_printf (m, "Underflow=%d\n", underflowCount);
    seq_printf (m, "\n");

    seq_printf (m, "[BLUETOOTH]\n");
    seq_printf (m, "Open=%d\n", _gSndOutOpenedOutput & COMMON_BLUETOOTH ? 1 : 0);
    seq_printf (m, "Connect=%d\n", sndout_output_connected_any (COMMON_BLUETOOTH) ? 1 : 0);
    seq_printf (m, "Gain=0x%X\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_BLUETOOTH].gain);
    seq_printf (m, "Mute=%d\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_BLUETOOTH].mute);
    seq_printf (m, "Delay=NA\n");
    seq_printf (m, "ProcessingDelay=%d\n", mainInputDelay);
    seq_printf (m, "\n");

    master_output = sndout_convert_output (COMMON_HP);
    underflowCount = 0;
    AUDIO_GetOutputUnderflowCount (master_output, &underflowCount);

    seq_printf (m, "[HP]\n");
    seq_printf (m, "Open=%d\n", _gSndOutOpenedOutput & COMMON_HP ? 1 : 0);
    seq_printf (m, "Connect=%d\n", sndout_output_connected_any (COMMON_HP) ? 1 : 0);
    seq_printf (m, "Gain=0x%X\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_HP].gain);
    seq_printf (m, "Mute=%d\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_HP].mute);
    seq_printf (m, "Delay=%d\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_HP].delay);
    seq_printf (m, "ProcessingDelay=%d\n",
        mainInputDelay + gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_HP].delay);
    seq_printf (m, "Underflow=%d\n", underflowCount);
    seq_printf (m, "\n");

    seq_printf (m, "[WISA]\n");
    seq_printf (m, "Open=%d\n", _gSndOutOpenedOutput & COMMON_WISA ? 1 : 0);
    seq_printf (m, "Connect=%d\n", sndout_output_connected_any (COMMON_WISA) ? 1 : 0);
    seq_printf (m, "OutputChannel=%d\n", _gSndOutOpenedOutput & COMMON_WISA ? 6 : 0);
    seq_printf (m, "Gain=0x%X\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_WISA].gain);
    seq_printf (m, "Mute=%d\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_WISA].mute);
    seq_printf (m, "Delay=NA\n");
    seq_printf (m, "ProcessingDelay=%d\n", mainInputDelay);
    seq_printf (m, "\n");

    seq_printf (m, "[SE_BT]\n");
    seq_printf (m, "Open=%d\n", _gSndOutOpenedOutput & COMMON_SE_BT ? 1 : 0);
    seq_printf (m, "Connect=%d\n", sndout_output_connected_any (COMMON_SE_BT) ? 1 : 0);
    seq_printf (m, "Gain=0x%X\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_SE_BT].gain);
    seq_printf (m, "Mute=%d\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_SE_BT].mute);
    seq_printf (m, "Delay=NA\n");
    seq_printf (m, "ProcessingDelay=%d\n", mainInputDelay);
    seq_printf (m, "\n");

    seq_printf (m, "[SE_BT_SUR]\n");
    seq_printf (m, "Open=%d\n", _gSndOutOpenedOutput & COMMON_SE_BT_SUR ? 1 : 0);
    seq_printf (m, "Connect=%d\n", sndout_output_connected_any (COMMON_SE_BT_SUR) ? 1 : 0);
    seq_printf (m, "Gain=0x%X\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_SE_BT_SUR].gain);
    seq_printf (m, "Mute=%d\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_SE_BT_SUR].mute);
    seq_printf (m, "Delay=NA\n");
    seq_printf (m, "ProcessingDelay=%d\n", mainInputDelay);
    seq_printf (m, "\n");

    seq_printf (m, "[COMMON_CAPTURE]\n");
    seq_printf (m, "Open=%d\n", _gSndOutOpenedOutput & COMMON_CAPTURE ? 1 : 0);
    seq_printf (m, "Connect=%d\n", sndout_output_connected_any (COMMON_CAPTURE) ? 1 : 0);
    seq_printf (m, "Gain=0x%X\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_CAPTURE].gain);
    seq_printf (m, "Mute=%d\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_CAPTURE].mute);
    seq_printf (m, "Delay=NA\n");
    seq_printf (m, "ProcessingDelay=%d\n", mainInputDelay);
    seq_printf (m, "\n");

    seq_printf (m, "[SE_ARC]\n");
    seq_printf (m, "Open=%d\n", _gSndOutOpenedOutput & COMMON_SE_ARC ? 1 : 0);
    seq_printf (m, "Connect=%d\n", sndout_output_connected_any (COMMON_SE_ARC) ? 1 : 0);
    seq_printf (m, "ArcOnOff=%d\n", _gMasterInfo.arcOnOff);
    seq_printf (m, "ArcMode=%s\n", arcOutType[gAlsaSndoutSpdifOutputType.arc_output_type]);
    seq_printf (m, "OutputCopyProtection=%s\n", copyProtection[_gMasterInfo.arcScms]);
    seq_printf (m, "Gain=0x%X\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_SE_ARC].gain);
    seq_printf (m, "Mute=%d\n", gAlsaSndoutOutputInfo[ALSA_SNDOUT_OUTPUT_SE_ARC].mute);
    seq_printf (m, "Delay=NA\n");
    seq_printf (m, "ProcessingDelay=%d\n", mainInputDelay);
    seq_printf (m, "\n");

    decConnected[0] = '\0';
    renConnected[0] = '\0';
    connectedIndex[0] = '\0';

    // check if decoder is connected
    for (i = 0; i < DEV_DEC_NUM; i++)
    {
        if (sndout_input_connected_any (COMMON_INPUT_ADEC, i) == true)
        {
            if (decConnected[0] != '\0')
                sprintf (connectedIndex, ",%d", i);
            else
                sprintf (connectedIndex, "%d", i);

            strcat (decConnected, connectedIndex);
        }
    }
    // check if renderer is connected
    for (i = 0; i < DEV_REN_NUM_MPB_IN; i++)
    {
        if (sndout_input_connected_any (COMMON_INPUT_AMIXER, i) == true)
        {
            if (renConnected[0] != '\0')
                sprintf (connectedIndex, ",%d", i);
            else
                sprintf (connectedIndex, "%d", i);

            strcat (renConnected, connectedIndex);
        }
    }

    // get main output port
    if (mainOutputIndex < ALSA_DRV_DEC_NUM_OFFSET)
        sprintf (mainOutput, "ADEC%d", mainOutputIndex);
    else
        sprintf (mainOutput, "AMIXER%d", mainOutputIndex - ALSA_DRV_DEC_NUM_OFFSET);

    underflowCount = 0;
    AUDIO_GetPcmrenUnderflowCount (&underflowCount);

    seq_printf (m, "[Misc]\n");
    seq_printf (m, "eAC3 ATMOS Encode On=%d\n", _gSndOuteAC3AtmosEncodeOnOff);
    seq_printf (m, "ConnectedAdec=%s\n", decConnected);
    seq_printf (m, "ConnectedAmixer=%s\n", renConnected);
    seq_printf (m, "MainAudioOutput=%s\n", mainOutput);
    seq_printf (m, "Underflow=%d\n", underflowCount);
    seq_printf (m, "\n");

    return 0;
}

static int _proc_sndout_status_open (struct inode *inode, struct file *file)
{
    int ret;

    ret = single_open (file, _proc_sndout_status_show, NULL);
    if (ret < 0)
        return ret;

    return ret;
}

static struct file_operations _proc_amixer_status_fops = {
    .open = _proc_amixer_status_open,
    .read = seq_read,
    .llseek = seq_lseek,
    .release = single_release,
};

static struct file_operations _proc_sndout_status_fops = {
    .open = _proc_sndout_status_open,
    .read = seq_read,
    .llseek = seq_lseek,
    .release = single_release,
};

extern struct proc_dir_entry *aproc_seetv;

int register_sndout_kcontrols (struct snd_soc_card *card)
{
    int ret = 0;
    int i = 0;

    ret = snd_soc_add_card_controls (card, sndout_controls, ARRAY_SIZE (sndout_controls));
    if (ret != RET_OK)
    {
        error ("add control is failed (ret %d)\n", ret);
        return ret;
    }

    for (i = 0; i < ALSA_SNDOUT_INPUT_NUM; i++)
    {
        gAlsaSndoutInputInfo[i].gain = 0x800000;
        gAlsaSndoutInputInfo[i].mute = 0;
        gAlsaSndoutInputInfo[i].delay = 0;

    }

    for (i = 0; i < ALSA_SNDOUT_OUTPUT_MAX; i++)
    {
        gAlsaSndoutOutputInfo[i].gain = 0x800000;
        gAlsaSndoutOutputInfo[i].mute = 1;
        gAlsaSndoutOutputInfo[i].delay = 0;

    }

    // create proc node for debug status
    proc_create_data ("amixer", 0440, aproc_seetv, &_proc_amixer_status_fops, NULL);
    proc_create_data ("sndout", 0440, aproc_seetv, &_proc_sndout_status_fops, NULL);

    noti ("completed \n");
    return ret;
}

void sndout_update_capture_info (ADEC_MODULE_ID modGain, ADEC_MODULE_ID modPcmcvt)
{
    // find connected index
    int alsa_capture_index = 0;
    if (sndout_output_connected_any (COMMON_SE_BT))
    {
        alsa_capture_index = alsa_convert_sndout_output (COMMON_SE_BT);
        info ("Capture SE_BT\n");
    }
    else if (sndout_output_connected_any (COMMON_BLUETOOTH))
    {
        alsa_capture_index = alsa_convert_sndout_output (COMMON_BLUETOOTH);
        info ("Capture for BT\n");
    }
    else if (sndout_output_connected_any (COMMON_WISA))
    {
        alsa_capture_index = alsa_convert_sndout_output (COMMON_WISA);
        info ("Capture for WiSA\n");
    }
    else if (sndout_output_connected_any (COMMON_CAPTURE))
    {
        alsa_capture_index = alsa_convert_sndout_output (COMMON_CAPTURE);
        info ("Capture for Capture Device\n");
    }
    else
    {
        debug ("No capture output connected!\n");
        return;
    }

    // set module id
    // 현재 dsnoop 에 대해 gain, sampleing rate 요구사항이 없어 주석처리함.
    //gAlsaSndoutOutputInfo[alsa_capture_index].modGain = modGain;
    //gAlsaSndoutOutputInfo[alsa_capture_index].modPcmcvt = modPcmcvt;
}


EXPORT_SYMBOL (sndout_update_capture_info);
