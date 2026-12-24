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
#include <linux/proc_fs.h>
#include <sound/soc.h>
#include <sound/pcm_params.h>
//#include <limits.h>

#include "os_util.h"
#include "base_device.h"
#include "debug_util.h"

#include "audio_drv.h"
#include "audio_drv_master.h"
#include "audio_drv_hal.h"
#include "audio_imc_func.h"
#include "log.h"
#include "linux/linuxtv-ext-ver.h"
#include "linux/alsa-ext/alsa-ext-lgse.h"
#include "linux/alsa-ext/alsa-ext-dap.h"
#include "linux/alsa-ext/alsa-ext-soundengine-common.h"
#include "linux/alsa-ext/alsa-ext-sndout.h"
#include "linux/alsa-ext/alsa-ext-common.h"
#include "alsa_support_se.h"
#include "alsa_decoder.h"

logm_define (alsa_se, log_level_noti);
#define trace(fmt,args...)  logm_trace(alsa_se,fmt,##args)
#define debug(fmt,args...)  logm_debug(alsa_se,fmt,##args)
#define info(fmt,args...)   logm_info(alsa_se,fmt,##args)
#define noti(fmt,args...)   logm_noti(alsa_se,fmt,##args)
#define warn(fmt,args...)   logm_warning(alsa_se,fmt,##args)
#define error(fmt,args...)  logm_error(alsa_se,fmt,##args)


#define LGSE_INT_MAX (0x7FFFFFFF)
#define LGSE_INT_MIN (0x80000000)
#define LGSE_VERSION_NUM (72)

// FunctionNum_Init/Var_Index
enum se_function_index
{
    // Fn000
    Fn000_Init_0,
    Fn000_Init_1,
    Fn000_Init_2,
    Fn000_Var_0,
    // Fn000_1
    Fn000_1_Var_0,
    // Fn001
    Fn001_Var_0,
    Fn001_Var_1,
    // Fn001_1
    Fn001_1_Var_0,
    Fn001_1_Var_1,
    // Fn002
    Fn002_Var_0,
    // Fn002_1
    Fn002_1_Var_0,
    // Fn004
    Fn004_Var_0,
    // Fn004_1
    Fn004_1_Var_0,
    // Fn008
    Fn008_Init_0,
    Fn008_Var_0,
    // Fn008_1
    Fn008_1_Var_0,
    // Fn009
    Fn009_Init_0,
    Fn009_Var_0,
    // Fn010
    Fn010_Init_0,
    Fn010_Var_0,
    // Fn014
    Fn014_Init_0,
    Fn014_Init_1,
    Fn014_Var_0,
    // Fn016
    Fn016_Var_0,
    // Fn017_2
    Fn017_2_Var_0,
    Fn017_2_Var_1,
    // Fn017_3
    Fn017_3_Var_0,
    Fn017_3_Var_1,
    // Fn019_1
    Fn019_1_Var_0,
    Fn019_1_Var_1,
    // Fn022_1
    Fn022_1_Var_0,
    Fn022_1_Var_1,
    Fn022_1_Var_2,
    Fn022_1_Var_3,
    // Fn022_2
    Fn022_2_Var_0,
    Fn022_2_Var_1,
    Fn022_2_Var_2,
    Fn022_2_Var_3,
    // Fn026
    Fn026_Var_0,
    Fn026_Var_1,
    // Fn031
    Fn031_Var_0,
    // Fn032
    Fn032_Var_0,
    // fnXXX_MAX
    FnXXX_MAX,
};

struct se_function_list
{
    LX_AUD_MASTER_SE_FN_T fnMode;
    LX_AUD_MASTER_SE_DATA_T dataOption;
    LX_AUD_MASTER_SE_VAR_T varOption;
    UINT32 index;
    UINT32 paramSize;
    BOOLEAN isSendCmd;
};

static struct se_function_list _g_se_function_list[FnXXX_MAX] = {
    /* *INDENT-OFF* */
    [Fn000_Init_0]   = { LX_AUD_MASTER_SE_FN_000, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_DATA_MAX_SIZE, FALSE },
    [Fn000_Init_1]   = { LX_AUD_MASTER_SE_FN_000, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 1, LGSE_DATA_MAX_SIZE, FALSE },
    [Fn000_Init_2]   = { LX_AUD_MASTER_SE_FN_000, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 2, LGSE_INIT_FN000_REMAIN_NUM, TRUE },

    [Fn000_Var_0]    = { LX_AUD_MASTER_SE_FN_000, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN000_NUM, TRUE },

    [Fn000_1_Var_0]  = { LX_AUD_MASTER_SE_FN_000_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN000_1_NUM, TRUE },

    [Fn001_Var_0]    = { LX_AUD_MASTER_SE_FN_001, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_DATA_MAX_SIZE, FALSE },
    [Fn001_Var_1]    = { LX_AUD_MASTER_SE_FN_001, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 1, LGSE_VAR_FN001_REMAIN_NUM, TRUE },

    [Fn001_1_Var_0]  = { LX_AUD_MASTER_SE_FN_001_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_DATA_MAX_SIZE, TRUE },
    [Fn001_1_Var_1]  = { LX_AUD_MASTER_SE_FN_001_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 1, LGSE_VAR_FN001_1_REMAIN_NUM, TRUE },

    [Fn002_Var_0]    = { LX_AUD_MASTER_SE_FN_002, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN002_NUM, TRUE },

    [Fn002_1_Var_0]  = { LX_AUD_MASTER_SE_FN_002_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN002_1_NUM, TRUE },

    [Fn004_Var_0]    = { LX_AUD_MASTER_SE_FN_004, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_ALL, 0, LGSE_VAR_FN004_NUM, TRUE },

    [Fn004_1_Var_0]  = { LX_AUD_MASTER_SE_FN_004_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_ALL, 0, LGSE_VAR_FN004_1_NUM, TRUE },

    [Fn008_Init_0]   = { LX_AUD_MASTER_SE_FN_008, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_INIT_FN008_NUM, TRUE },

    [Fn008_Var_0]    = { LX_AUD_MASTER_SE_FN_008, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN008_NUM, TRUE },

    [Fn008_1_Var_0]  = { LX_AUD_MASTER_SE_FN_008_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN008_1_NUM, TRUE },

    [Fn009_Init_0]   = { LX_AUD_MASTER_SE_FN_009, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_INIT_FN009_NUM, TRUE },

    [Fn009_Var_0]    = { LX_AUD_MASTER_SE_FN_009, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN009_NUM, TRUE },

    [Fn010_Init_0]   = { LX_AUD_MASTER_SE_FN_010, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_INIT_FN010_NUM, TRUE },

    [Fn010_Var_0]    = { LX_AUD_MASTER_SE_FN_010, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN010_NUM, TRUE },

    [Fn014_Init_0]   = { LX_AUD_MASTER_SE_FN_014, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_DATA_MAX_SIZE, FALSE },
    [Fn014_Init_1]   = { LX_AUD_MASTER_SE_FN_014, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 1, LGSE_INIT_FN014_REMAIN_NUM, TRUE },

    [Fn014_Var_0]    = { LX_AUD_MASTER_SE_FN_014, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN014_NUM, TRUE },

    [Fn016_Var_0]    = { LX_AUD_MASTER_SE_FN_016, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN016_NUM, TRUE },

    [Fn017_2_Var_0]  = { LX_AUD_MASTER_SE_FN_017_2, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_DATA_MAX_SIZE, FALSE },
    [Fn017_2_Var_1]  = { LX_AUD_MASTER_SE_FN_017_2, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 1, LGSE_VAR_FN017_2_REMAIN_NUM, TRUE },

    [Fn017_3_Var_0]  = { LX_AUD_MASTER_SE_FN_017_3, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_DATA_MAX_SIZE, FALSE },
    [Fn017_3_Var_1]  = { LX_AUD_MASTER_SE_FN_017_3, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 1, LGSE_VAR_FN017_3_REMAIN_NUM, TRUE },

    [Fn019_1_Var_0]  = { LX_AUD_MASTER_SE_FN_019_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_DATA_MAX_SIZE, FALSE },
    [Fn019_1_Var_1]  = { LX_AUD_MASTER_SE_FN_019_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 1, LGSE_VAR_FN019_1_REMAIN_NUM, TRUE },

    [Fn022_1_Var_0]  = { LX_AUD_MASTER_SE_FN_022_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_DATA_MAX_SIZE, FALSE },
    [Fn022_1_Var_1]  = { LX_AUD_MASTER_SE_FN_022_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 1, LGSE_DATA_MAX_SIZE, FALSE },
    [Fn022_1_Var_2]  = { LX_AUD_MASTER_SE_FN_022_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 2, LGSE_DATA_MAX_SIZE, FALSE },
    [Fn022_1_Var_3]  = { LX_AUD_MASTER_SE_FN_022_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 3, LGSE_VAR_FN022_1_REMAIN_NUM, TRUE },

    [Fn022_2_Var_0]  = { LX_AUD_MASTER_SE_FN_022_2, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_DATA_MAX_SIZE, FALSE },
    [Fn022_2_Var_1]  = { LX_AUD_MASTER_SE_FN_022_2, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 1, LGSE_DATA_MAX_SIZE, FALSE },
    [Fn022_2_Var_2]  = { LX_AUD_MASTER_SE_FN_022_2, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 2, LGSE_DATA_MAX_SIZE, FALSE },
    [Fn022_2_Var_3]  = { LX_AUD_MASTER_SE_FN_022_2, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 3, LGSE_VAR_FN022_2_REMAIN_NUM, TRUE },

    [Fn026_Var_0]    = { LX_AUD_MASTER_SE_FN_026, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_DATA_MAX_SIZE, FALSE },
    [Fn026_Var_1]    = { LX_AUD_MASTER_SE_FN_026, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 1, LGSE_VAR_FN026_REMAIN_NUM, TRUE },

    [Fn031_Var_0]    = { LX_AUD_MASTER_SE_FN_031, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN031_NUM, TRUE },

    [Fn032_Var_0]    = { LX_AUD_MASTER_SE_FN_032, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN032_NUM, TRUE },
    /* *INDENT-ON* */
};

extern AUD_MASTER_INFO_T _gMasterInfo;

extern ADEC_MODULE_ID gModSE;
extern ADEC_MODULE_ID gModBTSE;
extern ADEC_MODULE_ID gModAISE;
extern SINT32 AUDIO_GetMainAudioIndex (UINT32 * pMainAudioIdx);

extern void AUDIO_SetLGSEMode (LX_AUD_MASTER_LGSE_MODE_T * pLgseMode);
extern SINT32 AUDIO_ConnectOutputIndex (AUD_DEV_INFO_T * connect_dev,
    LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T * pConnectOutput);
extern SINT32 AUDIO_DisconnectOutputIndex (AUD_DEV_INFO_T * connect_dev, UINT32 index,
    LX_AUD_MASTER_OUTPUT_T output);
extern bool sndout_output_connected_any (common_output_ext_type_t output);

static lgse_se_init_ext_type_t _gLgseInit = LGSE_INIT_LGSE_ONLY;
lgse_se_mode_ext_type_t _gLgseMode[LX_AUD_MASTER_SE_PARAM_MAX] =
    { LGSE_MODE_LGSE_ONLY, LGSE_MODE_LGSE_ONLY, LGSE_MODE_LGSE_ONLY, LGSE_MODE_LGSE_ONLY,
    LGSE_MODE_LGSE_ONLY
};

static int _se_convert_index (unsigned int kcontrol_index, int *_param_index,
    LX_AUD_MASTER_SE_ID_T * _se_id)
{
    int param_index;
    LX_AUD_MASTER_SE_ID_T se_id;

    if (kcontrol_index >= 0 && kcontrol_index < 10)     // LGSE_SPK
    {
        param_index = LX_AUD_MASTER_SE_PARAM_SPK;
        se_id = LX_AUD_MASTER_SE_ID_0;
    }
    else if (kcontrol_index >= 10 && kcontrol_index < 20)       // LGSE_SPK_BTSUR
    {
        param_index = LX_AUD_MASTER_SE_PARAM_SPK_BT_SPK;
        se_id = LX_AUD_MASTER_SE_ID_0;
    }
    else if (kcontrol_index >= 20 && kcontrol_index < 30)       // LGSE_BT_BTSUR
    {
        param_index = LX_AUD_MASTER_SE_PARAM_SPK_BTSUR_BT;
        se_id = LX_AUD_MASTER_SE_ID_1;
    }
    else if (kcontrol_index >= 30 && kcontrol_index < 40)       // LGSE_ARC
    {
        param_index = LX_AUD_MASTER_SE_PARAM_SPK_ARC;
        se_id = LX_AUD_MASTER_SE_ID_0;
    }
    else if (kcontrol_index >= 40 && kcontrol_index < 50)       // LGSE_BT
    {
        param_index = LX_AUD_MASTER_SE_PARAM_SPK_BT_BT;
        se_id = LX_AUD_MASTER_SE_ID_1;
    }
    else
    {
        noti ("invalid kcontrol_index(%u)\n", kcontrol_index);
        return RET_ERROR;
    }

    info ("kcontrol_index(%u) -> param_index(%d), se_id(%d)\n", kcontrol_index, param_index, se_id);

    if (_param_index)
        *_param_index = param_index;
    if (_se_id)
        *_se_id = se_id;

    return RET_OK;
}

extern LGSEFN_MODE_T AUDIO_GetSeFnMode (LX_AUD_MASTER_SE_FN_T seFnMode);
static SINT32 _se_send_cmd (LX_AUD_MASTER_SE_ID_T seId, int paramIndex,
    LX_AUD_MASTER_SE_FN_T fnMode, LX_AUD_MASTER_SE_DATA_T dataOption)
{
    SINT32 retVal = RET_OK;

    if (paramIndex == _gMasterInfo.seParamIndex[seId])
    {
        ADEC_MODULE_ID se_module_id;
        if (seId == LX_AUD_MASTER_SE_ID_0)
            se_module_id = gModSE;
        else
            se_module_id = gModBTSE;

        info ("set mode to SE index=%d, id=%d\n", paramIndex, seId);
        AUDIO_SE_SendCommand (paramIndex, fnMode, dataOption, se_module_id);
    }

    if (fnMode == LX_AUD_MASTER_SE_FN_UPDATE_PARAM)
    {
        if (paramIndex == 0 && seId == LX_AUD_MASTER_SE_ID_0)
        {
            AisoundCmdFuncParam setAiseParam = { };

            info ("set mode to AISOUND module\n");
            setAiseParam.func_num = AUDIO_GetSeFnMode (fnMode);
            setAiseParam.data_option = dataOption;
            AUDIO_IMC_SendCmdParam (AISOUND_CMD_SET_PARAM, gModAISE, sizeof (AisoundCmdFuncParam),
                &setAiseParam);
        }
    }

    return retVal;
}

/**
 * Gets a Sound Engine(SE) Function mode and paramters.
 * The Function mode and each paramter size is defined.
 * @see
*/
static SINT32 _se_get_param (int param_index, LX_AUD_MASTER_SE_FN_T fnMode,
    LX_AUD_MASTER_SE_DATA_T dataOption, UINT32 index, UINT32 paramSize, void *pParam)
{
    SINT32 retVal = RET_OK;

    if ((pParam == NULL) || (paramSize == 0) || (paramSize > LGSE_DATA_MAX_SIZE))
    {
        error ("invalid param: pParams = %p, paramSize = %d\n", pParam, paramSize);
        return RET_ERROR;
    }

    info ("fnMode=%d, dataOption=%d, index=%d, paramSize=%d, pParam=%p\n",
        fnMode, dataOption, index, paramSize, pParam);

    if (fnMode < LX_AUD_MASTER_SE_FN_MAX)
    {
        retVal = AUDIO_SE_GetParam (param_index, fnMode, dataOption, pParam, paramSize);
        if (retVal != RET_OK)
        {
            error ("AUDIO_SE_GetParam() err\n");
            return RET_ERROR;
        }
    }
    else
    {
        error ("Not supported parameters(fnMode:%d)\n", fnMode);
        return RET_ERROR;
    }

    return RET_OK;
}

// LGSE_DOWNMIX
bool gLgseDownmix[LX_AUD_MASTER_SE_PARAM_MAX] = { };

extern ALSA_DECODER_INFO_T decoder_info[ALSA_ADEC_MAX];
extern int decoder_start (int index);
extern int decoder_stop (int index);

static int _lgse_downmix_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = LGSE_INT_MAX;
    return 0;
}

extern unsigned int alsa_cap_get_encoder_status (void);
static int _lgse_downmix_connect_output (bool bDownmix, lgse_se_mode_ext_type_t seMode)
{
    bool bAudioDecoderStopCalled = FALSE;
    int mainAudioIndex = 0;
    int index = 0;
    unsigned char restart_flag = 0;

    AUDIO_GetMainAudioIndex (&mainAudioIndex);

    if (mainAudioIndex < ALSA_ADEC_MAX)
    {
        bool curDownmix = KDRV_AUDIO_IsSetSEDownmix ();
        bool bDownmixed = KDRV_AUDIO_IsSEDownmixed ();

        info ("cur downmix = %d, new downmix = %d downmixed = %d\n", curDownmix, bDownmix,
            bDownmixed);

        if (curDownmix != bDownmix || bDownmixed == FALSE)
        {
            for (index = 0; index < ALSA_ADEC_MAX; index++)
            {
                if (index != mainAudioIndex && alsa_cap_get_encoder_status () == TRUE)
                    continue;

                if (decoder_stop (index) < 0)
                {
                    error ("decoder_stop failed, index: %d\n", index);
                }
                else
                {
                    restart_flag |= ((0x1) << index);
                    bAudioDecoderStopCalled = TRUE;
                }
            }
        }
    }

    KDRV_AUDIO_SetSeDownmix (bDownmix);

    if (mainAudioIndex < ALSA_ADEC_MAX)
    {
        if (bAudioDecoderStopCalled == TRUE)
        {
            for (index = 0; index < ALSA_ADEC_MAX; index++)
            {
                if (restart_flag & ((0x1) << index))
                {
                    if (decoder_start (index) < 0)
                        error ("decoder_start failed, index: %d\n", index);
                    else
                        info ("decoder_restarted, index: %d\n", index);
                }
            }
            bAudioDecoderStopCalled = FALSE;
        }
    }

    return 0;
}

/*
 * COMMON_SPK
 * LGSE_MODE_LGSE_ONLY
 * DOWNMIX off
 * MIX_0 -- SE -- OUT_SPK -- PCM
 * DOWNMIX on
 * PCMREN -- SE -- OUT_SPK -- PCM
 */
static int _lgse_downmix_put (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;

    if (_se_convert_index (ucontrol->id.index, &index, NULL) != RET_OK)
    {
        error ("invalid kcontrol_index(%u)\n", ucontrol->id.index);
        return RET_ERROR;
    }

    if (ucontrol->value.integer.value[0] != ON && ucontrol->value.integer.value[0] != OFF)
    {
        error ("lgse downmix(%ld) is invalid.\n", ucontrol->value.integer.value[0]);
        return RET_ERROR;
    }

    if (gLgseDownmix[index] == ucontrol->value.integer.value[0])
    {
        info ("gLgseDownmix(%d) is same(%d).\n", index, gLgseDownmix[index]);
        return 0;
    }

    gLgseDownmix[index] = ucontrol->value.integer.value[0];

    if (((index == LX_AUD_MASTER_SE_PARAM_SPK) || (index == LX_AUD_MASTER_SE_PARAM_SPK_BT_SPK))
        && sndout_output_connected_any (COMMON_SPK))
    {
        KDRV_AUDIO_SE_SetFade (SE_FADE_OUT, 0, 256);    // 256 samples
        msleep (6);             // 5.33 ms = 256 samples / 48 Khz
        if (sndout_output_connected_any (COMMON_SE_BT_SUR)
            || sndout_output_connected_any (COMMON_SE_BT))
        {
            if (_gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK_BT_SPK] == LGSE_MODE_LGSE_ONLY)
                _lgse_downmix_connect_output (gLgseDownmix[LX_AUD_MASTER_SE_PARAM_SPK_BT_SPK],
                    _gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK_BT_SPK]);
            else
                KDRV_AUDIO_SetSeDownmix (TRUE);
        }
        else
        {
            if (_gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK] == LGSE_MODE_LGSE_ONLY)
                _lgse_downmix_connect_output (gLgseDownmix[LX_AUD_MASTER_SE_PARAM_SPK],
                    _gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK]);
            else
                KDRV_AUDIO_SetSeDownmix (TRUE);
        }
        KDRV_AUDIO_SE_SetFade (SE_FADE_IN, 1762, 256);  // 1762 samples = 256 samples * 7 frames
    }

    if ((index == LX_AUD_MASTER_SE_PARAM_SPK_ARC) && sndout_output_connected_any (COMMON_SE_ARC))
    {
        KDRV_AUDIO_SE_SetFade (SE_FADE_OUT, 0, 256);    // 256 samples
        msleep (6);             // 5.33 ms = 256 samples / 48 Khz
        if (_gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK_ARC] == LGSE_MODE_LGSE_ONLY)
            _lgse_downmix_connect_output (gLgseDownmix[LX_AUD_MASTER_SE_PARAM_SPK_ARC],
                _gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK_ARC]);
        else
            KDRV_AUDIO_SetSeDownmix (TRUE);
        KDRV_AUDIO_SE_SetFade (SE_FADE_IN, 1762, 256);  // 1762 samples = 256 samples * 7 frames
    }

    noti ("LGSE DOWNMIX(%d)=%d\n", index, gLgseDownmix[index]);

    return 0;
}

static int _lgse_downmix_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;

    if (_se_convert_index (ucontrol->id.index, &index, NULL) != RET_OK)
    {
        error ("invalid kcontrol_index(%u)\n", ucontrol->id.index);
        return -EINVAL;
    }

    ucontrol->value.integer.value[0] = gLgseDownmix[index];

    info ("LGSE DOWNMIX=0x%lX\n", ucontrol->value.integer.value[0]);
    return 0;
}

// LGSE_SOUNDENGINE_INIT
static int _lgse_init_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = LGSE_INT_MAX;
    return 0;
}

static int _lgse_init_put (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    if (ucontrol->value.integer.value[0] > LGSE_INIT_LGSE_AISOUND)
    {
        error ("lgse init(%ld) is LGSE_INIT_LGSE_AISOUND(%d).\n",
            ucontrol->value.integer.value[0], LGSE_INIT_LGSE_AISOUND);
        return RET_ERROR;
    }

    _gLgseInit = ucontrol->value.integer.value[0];
    info ("LGSE SOUNDENGINE INIT=%d\n", _gLgseInit);

    return 0;
}

static int _lgse_init_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    ucontrol->value.integer.value[0] = _gLgseInit;

    info ("LGSE SOUNDENGINE INIT=0x%lX\n", ucontrol->value.integer.value[0]);
    return 0;
}

// LGSE_SOUNDENGINE_MODE
static int _lgse_mode_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = LGSE_INT_MAX;
    return 0;
}

int _lgse_mode_connect_output (LX_AUD_MASTER_OUTPUT_T output, bool bDownmix,
    lgse_se_mode_ext_type_t seMode)
{
    int retVal = RET_OK;
    LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T connectOutput = { };
    LX_AUD_MASTER_LGSE_MODE_T lgseMode = { };

    bool bAudioDecoderStopCalled = FALSE;
    int mainAudioIndex = 0;
    int index = 0;
    unsigned char restart_flag = 0;

    AUDIO_GetMainAudioIndex (&mainAudioIndex);

    KDRV_AUDIO_SE_SetFade (SE_FADE_OUT, 0, 256);        // 256 samples
    msleep (6);                 // 5.33 ms = 256 samples / 48 Khz

    if (mainAudioIndex < ALSA_ADEC_MAX)
    {
        bool curDownmix = KDRV_AUDIO_IsSetSEDownmix ();
        bool bDownmixed = KDRV_AUDIO_IsSEDownmixed ();

        info ("cur downmix = %d, new downmix = %d downmixed = %d\n", curDownmix, bDownmix,
            bDownmixed);

        if (curDownmix != bDownmix || bDownmixed == FALSE)
        {
            for (index = 0; index < ALSA_ADEC_MAX; index++)
            {
                if (index != mainAudioIndex && alsa_cap_get_encoder_status () == TRUE)
                    continue;

                if (decoder_stop (index) < 0)
                {
                    error ("decoder_stop failed, index: %d\n", index);
                }
                else
                {
                    restart_flag |= ((0x1) << index);
                    bAudioDecoderStopCalled = TRUE;
                }
            }
        }
    }

    retVal = AUDIO_DisconnectOutputIndex (_gMasterInfo.alloc_dev, DEFAULT_DEV_INDEX, output);
    if (retVal != RET_OK)
    {
        error ("AUDIO_DisconnectOutputIndex() err\n");
    }

    lgseMode.output = output;
    lgseMode.bUseSE = true;
    lgseMode.bUseVX = false;
    if (seMode == LGSE_MODE_LGSE_ATMOS)
        lgseMode.bUseDAP = true;
    else if (seMode == LGSE_MODE_LGSE_AISOUND)
        lgseMode.bUseAISE = true;

    AUDIO_SetLGSEMode (&lgseMode);

    connectOutput.output = output;
    AUDIO_ConnectOutputIndex (_gMasterInfo.alloc_dev, &connectOutput);
    if (retVal != RET_OK)
    {
        error ("AUDIO_ConnectOutputIndex() err\n");
    }

    KDRV_AUDIO_SetSeDownmix (bDownmix);

    if (mainAudioIndex < ALSA_ADEC_MAX)
    {
        if (bAudioDecoderStopCalled == TRUE)
        {
            for (index = 0; index < ALSA_ADEC_MAX; index++)
            {
                if (restart_flag & ((0x1) << index))
                {
                    if (decoder_start (index) < 0)
                        error ("decoder_start failed, index: %d\n", index);
                    else
                        info ("decoder_restarted, index: %d\n", index);
                }
            }
            bAudioDecoderStopCalled = FALSE;
        }
    }

    KDRV_AUDIO_SE_SetFade (SE_FADE_IN, 1762, 256);      // 1762 samples = 256 samples * 7 frames

    return 0;
}

/*
 * COMMON_SPK_OUT, COMMON_SE_ARC
 * DOWNMIX off
 * MIX_0 -- SE -- OUT_SPK -- PCM
 * DOWNMIX on
 * LGSE_OLNY
 * PCMREN -- SE -- OUT_SPK -- PCM
 * LGSE_DAP
 * PCMREN -- DAP -- SE -- OUT_SPK -- PCM
 * LGSE_AISOUND
 * PCMREN -- AISE -- SE -- OUT_SPK -- PCM
 */
static int _lgse_mode_put (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;
    bool is_changed_se_mode = false;
    lgse_se_mode_ext_type_t se_mode = ucontrol->value.integer.value[0];
    bool is_bt_connected = false;

    if (_se_convert_index (ucontrol->id.index, &index, NULL) != RET_OK)
    {
        error ("invalid kcontrol_index(%u)\n", ucontrol->id.index);
        return RET_ERROR;
    }

    if (se_mode == LGSE_MODE_LGSE_VX)
    {
        noti ("LGSE_MODE_LGSE_VX is not supported, set LGSE_MODE_LGSE_ONLY\n");
        se_mode = LGSE_MODE_LGSE_ONLY;
    }

    if (se_mode > LGSE_MODE_LGSE_AISOUND)
    {
        error ("lgse mode(%d) is LGSE_MODE_LGSE_AISOUND(%d).\n", se_mode, LGSE_MODE_LGSE_AISOUND);
        return RET_ERROR;
    }

    if (se_mode == _gLgseMode[index])
    {
        info ("LGSE SOUNDENGINE MODE is same: _gLgseMode(%d) (idx=%d)\n", _gLgseMode[index], index);
        return 0;
    }
    else if (se_mode == LGSE_MODE_UNKNOWN)
    {
        error ("SE mode is invalid (LGSE_MODE_UNKNOWN)\n");
        return -1;
    }
    else if (sndout_output_connected_any (COMMON_SPK))
    {
        // connected SE_BT_SUR/SE_BT
        if (sndout_output_connected_any (COMMON_SE_BT_SUR)
            || sndout_output_connected_any (COMMON_SE_BT))
        {
            is_bt_connected = true;

            if (index == LX_AUD_MASTER_SE_PARAM_SPK_BT_SPK)
            {
                is_changed_se_mode = true;
                info ("SE_BT: changed se mode (0x%X -> 0x%X) (idx=%d)\n", _gLgseMode[index],
                    se_mode, index);
            }
        }
        else                    // disconnected SE_BT_SUR/SE_BT
        {
            if (index == LX_AUD_MASTER_SE_PARAM_SPK)
            {
                is_changed_se_mode = true;
                info ("SPK: changed se mode (0x%X -> 0x%X) (idx=%d)\n", _gLgseMode[index], se_mode,
                    index);
            }
        }

        if (is_changed_se_mode == true)
        {
            if ((se_mode == LGSE_MODE_LGSE_ATMOS) || (se_mode == LGSE_MODE_LGSE_AISOUND))
                _lgse_mode_connect_output (LX_AUD_MASTER_OUTPUT_SPEAKER, TRUE, se_mode);
            else if (is_bt_connected)
                _lgse_mode_connect_output (LX_AUD_MASTER_OUTPUT_SPEAKER,
                    gLgseDownmix[LX_AUD_MASTER_SE_PARAM_SPK_BT_SPK], se_mode);
            else
                _lgse_mode_connect_output (LX_AUD_MASTER_OUTPUT_SPEAKER,
                    gLgseDownmix[LX_AUD_MASTER_SE_PARAM_SPK], se_mode);
        }
    }
    else if (sndout_output_connected_any (COMMON_SE_ARC))
    {
        if (index == LX_AUD_MASTER_SE_PARAM_SPK_ARC)
        {
            is_changed_se_mode = true;
            info ("SE_ARC: changed se mode (0x%X -> 0x%X) (idx=%d)\n", _gLgseMode[index],
                se_mode, index);
        }

        if (is_changed_se_mode == true)
        {
            if ((se_mode == LGSE_MODE_LGSE_ATMOS) || (se_mode == LGSE_MODE_LGSE_AISOUND))
                _lgse_mode_connect_output (LX_AUD_MASTER_OUTPUT_ARC, TRUE, se_mode);
            else
                _lgse_mode_connect_output (LX_AUD_MASTER_OUTPUT_ARC,
                    gLgseDownmix[LX_AUD_MASTER_SE_PARAM_SPK_ARC], se_mode);
        }
    }

    _gLgseMode[index] = se_mode;
    noti ("LGSE SOUNDENGINE MODE=0x%X (idx=%d)\n", _gLgseMode[index], index);

    return 0;
}

static int _lgse_mode_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;

    if (_se_convert_index (ucontrol->id.index, &index, NULL) != RET_OK)
    {
        error ("invalid kcontrol_index(%u)\n", ucontrol->id.index);
        return RET_ERROR;
    }

    ucontrol->value.integer.value[0] = _gLgseMode[index];

    info ("LGSE SOUNDENGINE MODE=0x%lX (idx=%d)\n", ucontrol->value.integer.value[0], index);
    return 0;
}

// LGSE_VERSION
static int _lgse_version_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = LGSE_INT_MAX;
    return 0;
}

static int _lgse_version_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    ucontrol->value.integer.value[0] = LGSE_VERSION_NUM;

    info ("LGSE Version=%ld\n", ucontrol->value.integer.value[0]);
    return 0;
}

// LGSE_MODE
static int _se_mode_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = LGSE_MODE_NUM;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = LGSE_INT_MAX;
    return 0;
}

static int _se_mode_put (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int param_index;
    LX_AUD_MASTER_SE_ID_T se_id;
    ADEC_MODULE_ID se_module_id;
    SeCmdSetMode setSeMode;

    if (_se_convert_index (ucontrol->id.index, &param_index, &se_id) != RET_OK)
    {
        error ("invalid kcontrol_index(%u)\n", ucontrol->id.index);
        return RET_ERROR;
    }

    setSeMode.Mode = ucontrol->value.integer.value[0];
    setSeMode.DeqMode = ucontrol->value.integer.value[1];
    setSeMode.PeqMode = ucontrol->value.integer.value[2];

    if (!memcmp (&_gMasterInfo.seModeParam[param_index][0], &setSeMode, sizeof (SeCmdSetMode)))
    {
        info ("same se mode, skip\n");
        return 0;
    }

    if (param_index == _gMasterInfo.seParamIndex[se_id])
    {
        if (se_id == LX_AUD_MASTER_SE_ID_0)
            se_module_id = gModSE;
        else
            se_module_id = gModBTSE;

        info ("set mode to SE index=%d, id=%d\n", param_index, se_id);
        AUDIO_IMC_SendCmdParam (SE_CMD_SET_MODE, se_module_id, sizeof (SeCmdSetMode), &setSeMode);

        if (se_id == LX_AUD_MASTER_SE_ID_0 && (param_index == LX_AUD_MASTER_SE_PARAM_SPK
                || param_index == LX_AUD_MASTER_SE_PARAM_SPK_ARC))
        {
            AisoundCmdSetMode aiseMode;

            info ("set mode to AISOUND module\n");
            aiseMode.func_mode = ucontrol->value.integer.value[0];
            AUDIO_IMC_SendCmdParam (AISOUND_CMD_SET_MODE, gModAISE, sizeof (AisoundCmdSetMode),
                &aiseMode);
        }
    }
    memcpy (&(_gMasterInfo.seModeParam[param_index][0]), &setSeMode, sizeof (SeCmdSetMode));

    info ("idx=%d, Mode=0x%x, Deq=0x%x, Peq=0x%x.\n", param_index, setSeMode.Mode,
        setSeMode.DeqMode, setSeMode.PeqMode);

    return 0;
}

static int _se_mode_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;

    if (_se_convert_index (ucontrol->id.index, &index, NULL) != RET_OK)
    {
        error ("invalid kcontrol_index(%u)\n", ucontrol->id.index);
        return RET_ERROR;
    }

    ucontrol->value.integer.value[0] = _gMasterInfo.seModeParam[index][0];
    ucontrol->value.integer.value[1] = _gMasterInfo.seModeParam[index][1];
    ucontrol->value.integer.value[2] = _gMasterInfo.seModeParam[index][2];

    info ("idx=%d, Mode=0x%X, Deq=0x%X, Peq=0x%X\n", index, _gMasterInfo.seModeParam[index][0],
        _gMasterInfo.seModeParam[index][1], _gMasterInfo.seModeParam[index][2]);
    return 0;
}

static int _se_func_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    info ("function index = %lu\n", kcontrol->private_value);

    if (kcontrol->private_value >= FnXXX_MAX)
    {
        error ("invalid function index: %lu\n", kcontrol->private_value);
        return RET_ERROR;
    }

    uinfo->type = SNDRV_CTL_ELEM_TYPE_BYTES;
    uinfo->count = _g_se_function_list[kcontrol->private_value].paramSize;

    return RET_OK;
}

static int _se_func_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    LX_AUD_MASTER_SE_FN_T fnMode;
    LX_AUD_MASTER_SE_DATA_T dataOption;
    UINT32 index;
    int param_index;
    UINT32 paramSize;
    void *pParam;
    SINT32 retVal = RET_OK;

    info ("function index = %lu\n", kcontrol->private_value);

    if (kcontrol->private_value >= FnXXX_MAX)
    {
        error ("invalid function index: %lu\n", kcontrol->private_value);
        return RET_ERROR;
    }
    if (_se_convert_index (ucontrol->id.index, &param_index, NULL) != RET_OK)
    {
        error ("invalid kcontrol_index(%u)\n", ucontrol->id.index);
        return RET_ERROR;
    }

    fnMode = _g_se_function_list[kcontrol->private_value].fnMode;
    dataOption = _g_se_function_list[kcontrol->private_value].dataOption;
    index = _g_se_function_list[kcontrol->private_value].index;
    paramSize = _g_se_function_list[kcontrol->private_value].paramSize;
    pParam = (void *) ucontrol->value.bytes.data;
    debug ("fnMode=%d, dataOption=%d, index=%u, paramSize=%u\n", fnMode, dataOption, index,
        paramSize);

    retVal = _se_get_param (param_index, fnMode, dataOption, index, paramSize, pParam);
    if (retVal != RET_OK)
    {
        error ("_se_get_param() err\n");
    }

    return retVal;
}

static int _se_func_put (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    LX_AUD_MASTER_SE_FN_T fnMode;
    LX_AUD_MASTER_SE_DATA_T dataOption;
    LX_AUD_MASTER_SE_VAR_T varOption;
    UINT32 index;
    int param_index;
    LX_AUD_MASTER_SE_ID_T se_id;
    UINT32 paramSize;
    void *pParam;
    SINT32 retVal = RET_OK;
    unsigned int offset = 0;

    info ("function index = %lu\n", kcontrol->private_value);

    if (kcontrol->private_value >= FnXXX_MAX)
    {
        error ("invalid function index: %lu\n", kcontrol->private_value);
        return RET_ERROR;
    }
    if (_se_convert_index (ucontrol->id.index, &param_index, &se_id) != RET_OK)
    {
        error ("invalid kcontrol_index(%u)\n", ucontrol->id.index);
        return RET_ERROR;
    }

    fnMode = _g_se_function_list[kcontrol->private_value].fnMode;
    dataOption = _g_se_function_list[kcontrol->private_value].dataOption;
    varOption = _g_se_function_list[kcontrol->private_value].varOption;
    index = _g_se_function_list[kcontrol->private_value].index;
    paramSize = _g_se_function_list[kcontrol->private_value].paramSize;
    pParam = (void *) ucontrol->value.bytes.data;
    debug ("fnMode=%d, dataOption=%d, varOption=%d, index=%u, paramSize=%u\n", fnMode, dataOption,
        varOption, index, paramSize);

    // print OSD volume
    if (kcontrol->private_value == Fn009_Var_0 && se_id == LX_AUD_MASTER_SE_ID_0)
    {
        unsigned int *vol = (unsigned int *) ucontrol->value.bytes.data;

        noti ("Fn009_Var(OSD Volume): SE_ID=%d, Index=%d, Gain=0x%X, UI Vol=%d\n", se_id,
            param_index, vol[0], vol[1]);
    }

    if (varOption == LX_AUD_MASTER_SE_VAR_ALL)
        offset = 0;
    else
        offset = index * LGSE_DATA_MAX_SIZE;

    AUDIO_SE_UpdateParam (param_index, fnMode, dataOption, pParam, paramSize, offset);

    if (_g_se_function_list[kcontrol->private_value].isSendCmd)
    {
        // AI sound module of LGSE ver 7.0
        if (fnMode == LX_AUD_MASTER_SE_FN_030 || fnMode == LX_AUD_MASTER_SE_FN_030_1)
        {
            debug ("AISE of ARM is not supported this fnMode(%d)\n", fnMode);
        }
        // AI sound module of LGSE ver 7.1
        else if (fnMode == LX_AUD_MASTER_SE_FN_031 || fnMode == LX_AUD_MASTER_SE_FN_032)
        {
            if (param_index == _gMasterInfo.seParamIndex[se_id])
            {
                if (se_id == LX_AUD_MASTER_SE_ID_0 && (param_index == LX_AUD_MASTER_SE_PARAM_SPK
                        || param_index == LX_AUD_MASTER_SE_PARAM_SPK_ARC))
                {
                    info ("set mode to AISOUND module\n");
                    AUDIO_SE_SendCommand (param_index, fnMode, dataOption, gModAISE);
                }
            }
            // Fn032: set param to SPK's SE module
            if (fnMode == LX_AUD_MASTER_SE_FN_032 && se_id == LX_AUD_MASTER_SE_ID_0)
            {
                retVal = _se_send_cmd (se_id, param_index, fnMode, dataOption);
                if (retVal != RET_OK)
                {
                    error ("_se_send_cmd(Fn032) err\n");
                }
            }
        }
        else
        {
            retVal = _se_send_cmd (se_id, param_index, fnMode, dataOption);
            if (retVal != RET_OK)
            {
                error ("_se_send_cmd() err\n");
            }
        }
    }

    return retVal;
}

static const struct snd_kcontrol_new se_controls[] = {
    /* *INDENT-OFF* */
    // SE-SPK (index: 0 ~ 9)
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DOWNMIX,
        .info = _lgse_downmix_info,
        .get = _lgse_downmix_get,
        .put = _lgse_downmix_put,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_SOUNDENGINE_INIT,
        .info = _lgse_init_info,
        .get = _lgse_init_get,
        .put = _lgse_init_put,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_SOUNDENGINE_MODE,
        .info = _lgse_mode_info,
        .get = _lgse_mode_get,
        .put = _lgse_mode_put,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_VERSION,
        .access = SNDRV_CTL_ELEM_ACCESS_READ,
        .info = _lgse_version_info,
        .get = _lgse_version_get,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_MODE,
        .info = _se_mode_info,
        .get = _se_mode_get,
        .put = _se_mode_put,
    },
    /* *INDENT-ON* */
};

#define DEFINE_SE_KCONTROL(k_name, k_index, private_val) \
{ \
    .iface = SNDRV_CTL_ELEM_IFACE_MIXER, \
    .name = k_name, \
    .index = k_index, \
    .info = _se_func_info, \
    .get = _se_func_get, \
    .put = _se_func_put, \
    .private_value = private_val, \
}

static const struct snd_kcontrol_new se_func_controls[] = {
    /* *INDENT-OFF* */
    // SE-SPK (index: 0 ~ 9)
    DEFINE_SE_KCONTROL (LGSE_INIT_FN000,    0,  Fn000_Init_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN000,    1,  Fn000_Init_1),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN000,    2,  Fn000_Init_2),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN000,     0,  Fn000_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN000_1,   0,  Fn000_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001,     0,  Fn001_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001,     1,  Fn001_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001_1,   0,  Fn001_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001_1,   1,  Fn001_1_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN002,     0,  Fn002_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN002_1,   0,  Fn002_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN004,     0,  Fn004_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN004_1,   0,  Fn004_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN008,    0,  Fn008_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN008,     0,  Fn008_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN008_1,   0,  Fn008_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN009,    0,  Fn009_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN009,     0,  Fn009_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN010,    0,  Fn010_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN010,     0,  Fn010_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN014,    0,  Fn014_Init_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN014,    1,  Fn014_Init_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN014,     0,  Fn014_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN016,     0,  Fn016_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN017_2,   0,  Fn017_2_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN017_2,   1,  Fn017_2_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN017_3,   0,  Fn017_3_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN017_3,   1,  Fn017_3_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN019_1,   0,  Fn019_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN019_1,   1,  Fn019_1_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_1,   0,  Fn022_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_1,   1,  Fn022_1_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_1,   2,  Fn022_1_Var_2),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_1,   3,  Fn022_1_Var_3),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_2,   0,  Fn022_2_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_2,   1,  Fn022_2_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_2,   2,  Fn022_2_Var_2),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_2,   3,  Fn022_2_Var_3),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN026,     0,  Fn026_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN026,     1,  Fn026_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN031,     0,  Fn031_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN032,     0,  Fn032_Var_0),
    // SE-SPK_BT (index: 10 ~ 19)
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DOWNMIX,
        .index = 10,
        .info = _lgse_downmix_info,
        .get = _lgse_downmix_get,
        .put = _lgse_downmix_put,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_SOUNDENGINE_MODE,
        .index = 10,
        .info = _lgse_mode_info,
        .get = _lgse_mode_get,
        .put = _lgse_mode_put,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_MODE,
        .index = 10,
        .info = _se_mode_info,
        .get = _se_mode_get,
        .put = _se_mode_put,
    },
    DEFINE_SE_KCONTROL (LGSE_INIT_FN000,    10,  Fn000_Init_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN000,    11,  Fn000_Init_1),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN000,    12,  Fn000_Init_2),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN000,     10,  Fn000_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN000_1,   10,  Fn000_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001,     10,  Fn001_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001,     11,  Fn001_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001_1,   10,  Fn001_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001_1,   11,  Fn001_1_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN002,     10,  Fn002_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN002_1,   10,  Fn002_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN004,     10,  Fn004_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN004_1,   10,  Fn004_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN008,    10,  Fn008_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN008,     10,  Fn008_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN008_1,   10,  Fn008_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN009,    10,  Fn009_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN009,     10,  Fn009_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN010,    10,  Fn010_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN010,     10,  Fn010_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN014,    10,  Fn014_Init_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN014,    11,  Fn014_Init_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN014,     10,  Fn014_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN016,     10,  Fn016_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN017_2,   10,  Fn017_2_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN017_2,   11,  Fn017_2_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN017_3,   10,  Fn017_3_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN017_3,   11,  Fn017_3_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN019_1,   10,  Fn019_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN019_1,   11,  Fn019_1_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_1,   10,  Fn022_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_1,   11,  Fn022_1_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_1,   12,  Fn022_1_Var_2),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_1,   13,  Fn022_1_Var_3),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_2,   10,  Fn022_2_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_2,   11,  Fn022_2_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_2,   12,  Fn022_2_Var_2),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_2,   13,  Fn022_2_Var_3),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN026,     10,  Fn026_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN026,     11,  Fn026_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN031,     10,  Fn031_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN032,     10,  Fn032_Var_0),
    // SE-BTSUR (index: 20 ~ 29)
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DOWNMIX,
        .index = 20,
        .info = _lgse_downmix_info,
        .get = _lgse_downmix_get,
        .put = _lgse_downmix_put,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_SOUNDENGINE_MODE,
        .index = 20,
        .info = _lgse_mode_info,
        .get = _lgse_mode_get,
        .put = _lgse_mode_put,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_MODE,
        .index = 20,
        .info = _se_mode_info,
        .get = _se_mode_get,
        .put = _se_mode_put,
    },
    DEFINE_SE_KCONTROL (LGSE_INIT_FN000,    20,  Fn000_Init_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN000,    21,  Fn000_Init_1),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN000,    22,  Fn000_Init_2),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN000,     20,  Fn000_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN000_1,   20,  Fn000_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001,     20,  Fn001_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001,     21,  Fn001_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001_1,   20,  Fn001_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001_1,   21,  Fn001_1_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN002,     20,  Fn002_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN002_1,   20,  Fn002_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN004,     20,  Fn004_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN004_1,   20,  Fn004_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN008,    20,  Fn008_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN008,     20,  Fn008_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN008_1,   20,  Fn008_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN009,    20,  Fn009_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN009,     20,  Fn009_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN010,    20,  Fn010_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN010,     20,  Fn010_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN014,    20,  Fn014_Init_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN014,    21,  Fn014_Init_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN014,     20,  Fn014_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN016,     20,  Fn016_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN017_2,   20,  Fn017_2_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN017_2,   21,  Fn017_2_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN017_3,   20,  Fn017_3_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN017_3,   21,  Fn017_3_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN019_1,   20,  Fn019_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN019_1,   21,  Fn019_1_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_1,   20,  Fn022_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_1,   21,  Fn022_1_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_1,   22,  Fn022_1_Var_2),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_1,   23,  Fn022_1_Var_3),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_2,   20,  Fn022_2_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_2,   21,  Fn022_2_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_2,   22,  Fn022_2_Var_2),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_2,   23,  Fn022_2_Var_3),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN026,     20,  Fn026_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN026,     21,  Fn026_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN031,     20,  Fn031_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN032,     20,  Fn032_Var_0),
    // SE-ARC (index: 30 ~ 39)
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DOWNMIX,
        .index = 30,
        .info = _lgse_downmix_info,
        .get = _lgse_downmix_get,
        .put = _lgse_downmix_put,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_SOUNDENGINE_MODE,
        .index = 30,
        .info = _lgse_mode_info,
        .get = _lgse_mode_get,
        .put = _lgse_mode_put,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_MODE,
        .index = 30,
        .info = _se_mode_info,
        .get = _se_mode_get,
        .put = _se_mode_put,
    },
    DEFINE_SE_KCONTROL (LGSE_INIT_FN000,    30,  Fn000_Init_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN000,    31,  Fn000_Init_1),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN000,    32,  Fn000_Init_2),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN000,     30,  Fn000_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN000_1,   30,  Fn000_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001,     30,  Fn001_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001,     31,  Fn001_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001_1,   30,  Fn001_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001_1,   31,  Fn001_1_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN002,     30,  Fn002_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN002_1,   30,  Fn002_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN004,     30,  Fn004_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN004_1,   30,  Fn004_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN008,    30,  Fn008_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN008,     30,  Fn008_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN008_1,   30,  Fn008_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN009,    30,  Fn009_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN009,     30,  Fn009_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN010,    30,  Fn010_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN010,     30,  Fn010_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN014,    30,  Fn014_Init_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN014,    31,  Fn014_Init_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN014,     30,  Fn014_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN016,     30,  Fn016_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN017_2,   30,  Fn017_2_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN017_2,   31,  Fn017_2_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN017_3,   30,  Fn017_3_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN017_3,   31,  Fn017_3_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN019_1,   30,  Fn019_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN019_1,   31,  Fn019_1_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_1,   30,  Fn022_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_1,   31,  Fn022_1_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_1,   32,  Fn022_1_Var_2),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_1,   33,  Fn022_1_Var_3),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_2,   30,  Fn022_2_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_2,   31,  Fn022_2_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_2,   32,  Fn022_2_Var_2),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_2,   33,  Fn022_2_Var_3),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN026,     30,  Fn026_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN026,     31,  Fn026_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN031,     30,  Fn031_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN032,     30,  Fn032_Var_0),
    // SE-BT (index: 40 ~ 49)
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DOWNMIX,
        .index = 40,
        .info = _lgse_downmix_info,
        .get = _lgse_downmix_get,
        .put = _lgse_downmix_put,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_SOUNDENGINE_MODE,
        .index = 40,
        .info = _lgse_mode_info,
        .get = _lgse_mode_get,
        .put = _lgse_mode_put,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_MODE,
        .index = 40,
        .info = _se_mode_info,
        .get = _se_mode_get,
        .put = _se_mode_put,
    },
    DEFINE_SE_KCONTROL (LGSE_INIT_FN000,    40,  Fn000_Init_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN000,    41,  Fn000_Init_1),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN000,    42,  Fn000_Init_2),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN000,     40,  Fn000_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN000_1,   40,  Fn000_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001,     40,  Fn001_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001,     41,  Fn001_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001_1,   40,  Fn001_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001_1,   41,  Fn001_1_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN002,     40,  Fn002_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN002_1,   40,  Fn002_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN004,     40,  Fn004_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN004_1,   40,  Fn004_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN008,    40,  Fn008_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN008,     40,  Fn008_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN008_1,   40,  Fn008_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN009,    40,  Fn009_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN009,     40,  Fn009_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN010,    40,  Fn010_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN010,     40,  Fn010_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN014,    40,  Fn014_Init_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN014,    41,  Fn014_Init_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN014,     40,  Fn014_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN016,     40,  Fn016_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN017_2,   40,  Fn017_2_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN017_2,   41,  Fn017_2_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN017_3,   40,  Fn017_3_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN017_3,   41,  Fn017_3_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN019_1,   40,  Fn019_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN019_1,   41,  Fn019_1_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_1,   40,  Fn022_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_1,   41,  Fn022_1_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_1,   42,  Fn022_1_Var_2),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_1,   43,  Fn022_1_Var_3),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_2,   40,  Fn022_2_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_2,   41,  Fn022_2_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_2,   42,  Fn022_2_Var_2),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN022_2,   43,  Fn022_2_Var_3),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN026,     40,  Fn026_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN026,     41,  Fn026_Var_1),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN031,     40,  Fn031_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN032,     40,  Fn032_Var_0),
    /* *INDENT-ON* */
};

static int _check_param (int min, int max, int param)
{
    if (param < min || param > max)
        return -1;
    else
        return 0;
}

struct _check_func
{
    int (*func) (int, int, int);
    int min;
    int max;
    int order;
};

static struct _check_func dap_check_param[LX_AUD_MASTER_DAP_FN_MAX] = {
    {_check_param, 0, LGSE_INT_MAX, 0}, // LX_AUD_MASTER_DAP_FN_DIALOG_ENHANCER
    {_check_param, 0, LGSE_INT_MAX, 0}, // LX_AUD_MASTER_DAP_FN_VOLUME_LEVELER
    {_check_param, 0, LGSE_INT_MAX, 0}, // LX_AUD_MASTER_DAP_FN_VOLUME_MODELER
    {_check_param, 0, 192, 0},  // LGSE_DAP_VOLUMEMAXIMIZER
    {_check_param, 1, 20, 1},   // LX_AUD_MASTER_DAP_FN_AUDIO_OPTIMIZER
    {_check_param, 0, LGSE_INT_MAX, 0}, // LX_AUD_MASTER_DAP_FN_PROCESS_OPTIMIZER
    {_check_param, 0, LGSE_INT_MAX, 0}, // LX_AUD_MASTER_DAP_FN_SURROUND_DECODER
    {_check_param, 0, 96, 0},   // LGSE_DAP_SURROUNDCOMPRESSOR
    {_check_param, 0, 30, 0},   // LGSE_DAP_VIRTUALIZERSPEAKERANGLE
    {_check_param, 1, 20, 1},   // LGSE_DAP_INTELLIGENCEEQ
    {NULL, 0, 0, 0},
    {_check_param, 1, 20, 1},   // LGSE_DAP_GRAPHICALEQ
    {_check_param, 0, 2, 0},    // LGSE_DAP_PERCEPTUALHEIGHTFILTER
    {_check_param, 0, 24, 1},   // LGSE_DAP_BASSENHANCER
    {_check_param, 45, 200, 1}, // LGSE_DAP_BASSEXTRACTION
    {_check_param, 0, 20, 1},   // LGSE_DAP_REGULATOR
    {_check_param, 0, 3, 0},    // LGSE_DAP_VIRTUALBASS
    {NULL, 0, 0, 0},
    {NULL, 0, 0, 0},
};

extern AUD_DAP_FN_INFO_T *AUDIO_GetDAPFnInfo (enum LX_AUD_MASTER_DAP_PARAM paramIndex,
    enum LX_AUD_MASTER_DAP_FN fnMode);
extern ADEC_MODULE_ID gModDap;

static int _64bit_to_32bit (long *input, int *output, int count)
{
    int i;

    for (i = 0; i < count; i++)
    {
        output[i] = (int) input[i];
    }

    return 0;
}

static int _32bit_to_64bit (int *input, long *output, int count)
{
    int i;

    for (i = 0; i < count; i++)
    {
        output[i] = (long) input[i];
    }

    return 0;
}

#define ALSA_MAX_INFO_COUNT 128
#define DAP_PARAM_MAX_SIZE (ALSA_MAX_INFO_COUNT * sizeof (int))

static int _dap_convert_index (unsigned int kcontrol_index, int *_param_index)
{
    int param_index;
    LX_AUD_MASTER_SE_ID_T se_id;

    if (kcontrol_index >= 0 && kcontrol_index < 10)     // LGSE_SPK
        param_index = LX_AUD_MASTER_DAP_PARAM_SPK;
    else if (kcontrol_index >= 30 && kcontrol_index < 40)       // LGSE_ARC
        param_index = LX_AUD_MASTER_DAP_PARAM_SPK_ARC;
    else
    {
        noti ("invalid kcontrol_index(%u)\n", kcontrol_index);
        return RET_ERROR;
    }

    info ("kcontrol_index(%u) -> param_index(%d), se_id(%d)\n", kcontrol_index, param_index, se_id);

    if (_param_index)
        *_param_index = param_index;

    return RET_OK;
}

static int _dap_param_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    AUD_DAP_FN_INFO_T *pDapFnInfo = NULL;
    SINT32 index = 0;
    struct snd_kcontrol_new *pSndkcontrolNew = kcontrol->private_data;
    int param_index;

    if (pSndkcontrolNew)
        index = pSndkcontrolNew->index;

    if (_dap_convert_index (index, &param_index) != RET_OK)
    {
        error ("invalid kcontrol_index(%u)\n", index);
        return RET_ERROR;
    }

    pDapFnInfo = AUDIO_GetDAPFnInfo (param_index, (LX_AUD_MASTER_DAP_FN_T) kcontrol->private_value);
    if (pDapFnInfo == NULL)
    {
        error ("pDapParams is NULL.\n");
        return -1;
    }

    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = (pDapFnInfo->dapSizeOfParam - DAP_PARAM_MAX_SIZE * (index % 10)) / sizeof (int);
    if (uinfo->count > ALSA_MAX_INFO_COUNT)
    {
        info ("uinfo->count(%d) is greater thant ALSA_MAX_INFO_COUNT(%d).\n", uinfo->count,
            ALSA_MAX_INFO_COUNT);
        uinfo->count = ALSA_MAX_INFO_COUNT;
    }
    uinfo->value.integer.min = LGSE_INT_MIN;
    uinfo->value.integer.max = LGSE_INT_MAX;
    return 0;
}

SINT32 _dap_get_func_param (LX_AUD_MASTER_PARAM_DAP_FN_T * pDapFnParam, SINT32 index)
{
    UINT32 setDapSizeOfParam = 0;
    UINT8 *pSetDapParam = NULL;
    AUD_DAP_FN_INFO_T *pDapFnInfo = NULL;
    SINT32 dapSizeOfParam = 0;
    int param_index;

    if ((pDapFnParam->pParam == NULL) || (pDapFnParam->fnMode > LX_AUD_MASTER_DAP_FN_MAX))
    {
        error ("pParams = %p, fnMode = %d\n", pDapFnParam->pParam, pDapFnParam->fnMode);
        return -1;
    }

    /* Set a DAP function mode */
    if (_dap_convert_index (index, &param_index) != RET_OK)
    {
        error ("invalid kcontrol_index(%u)\n", index);
        return RET_ERROR;
    }

    pDapFnInfo = AUDIO_GetDAPFnInfo (param_index, pDapFnParam->fnMode);
    if (pDapFnInfo == NULL)
    {
        error ("pDapParams is NULL.\n");
        return -1;
    }

    dapSizeOfParam = pDapFnInfo->dapSizeOfParam - DAP_PARAM_MAX_SIZE * (index % 10);
    if (pDapFnParam->ui32SizeOfParam <= dapSizeOfParam)
    {
        setDapSizeOfParam = dapSizeOfParam;
    }
    else
    {
        error
            ("sizeOfParam(%d) is greater than dapSizeOfParam(%d)!!!\n",
            pDapFnParam->ui32SizeOfParam, dapSizeOfParam);
        return -1;
    }

    if (pDapFnInfo->dapParam == NULL)
    {
        error ("dapParam is NULL!!!\n");
        return RET_ERROR;
    }

    pSetDapParam = pDapFnInfo->dapParam + DAP_PARAM_MAX_SIZE * (index % 10);

    _32bit_to_64bit ((int *) pSetDapParam, pDapFnParam->pParam, setDapSizeOfParam / sizeof (int));

    return RET_OK;
}

static int _dap_param_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    LX_AUD_MASTER_PARAM_DAP_FN_T dapFnParam;
    AUD_DAP_FN_INFO_T *pDapFnInfo = NULL;
    SINT32 retVal = RET_OK;
    SINT32 index = 0;
    UINT32 dapSizeOfParam;
    struct snd_kcontrol_new *pSndkcontrolNew = kcontrol->private_data;
    int param_index;

    info ("func id = %lu\n", kcontrol->private_value);

    if (pSndkcontrolNew)
        index = pSndkcontrolNew->index;

    if (_dap_convert_index (index, &param_index) != RET_OK)
    {
        error ("invalid kcontrol_index(%u)\n", ucontrol->id.index);
        return RET_ERROR;
    }

    pDapFnInfo = AUDIO_GetDAPFnInfo (param_index, (LX_AUD_MASTER_DAP_FN_T) kcontrol->private_value);
    if (pDapFnInfo == NULL)
    {
        error ("pDapParams is NULL.\n");
        return -1;
    }

    dapFnParam.fnMode = pDapFnInfo->dapFnMode;
    dapSizeOfParam = pDapFnInfo->dapSizeOfParam - DAP_PARAM_MAX_SIZE * (index % 10);
    if (dapSizeOfParam < DAP_PARAM_MAX_SIZE)
        dapFnParam.ui32SizeOfParam = dapSizeOfParam;
    else
        dapFnParam.ui32SizeOfParam = DAP_PARAM_MAX_SIZE;
    dapFnParam.pParam = &(ucontrol->value.integer.value[0]);

    info ("index=%d, fnMode=%d, paramSize=%d, param=%ld\n", index, dapFnParam.fnMode,
        dapFnParam.ui32SizeOfParam, ucontrol->value.integer.value[0]);

    retVal = _dap_get_func_param (&dapFnParam, index);
    if (retVal != RET_OK)
    {
        error ("_dap_get_func_param () err\n");
        return -1;
    }

    return retVal;
}

/* alsa 에서는 parameter 를 다음과 같이 64bit 변수로 받는다. 32bit 값으로 바꿔
 * DAP 에 전달한다.
 *
 * parameter 크기가 큰 function 에 대해 parameter 를 여러개로 나눠 전달하기
 * 위해 index 를 추가한다. 하나의 function 에 대해 index 0 이 마지막으로
 * 전달되도록 약속하며, index 0 이 전달되었을 때 해당 paramter 를 DAP 에
 * 설정한다.
 */
static int _dap_param_put (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    enum LX_AUD_MASTER_DAP_FN fnMode;

    struct AUD_DAP_FN_INFO *pDapFnInfo;
    int retVal = 0;
    int index = 0;
    unsigned int dapSizeOfParam;
    struct snd_kcontrol_new *pSndkcontrolNew = kcontrol->private_data;
    int param_index;

    fnMode = (enum LX_AUD_MASTER_DAP_FN) kcontrol->private_value;
    info ("func id = %d, %s\n", fnMode, kcontrol->id.name);

    if (pSndkcontrolNew)
        index = pSndkcontrolNew->index;

    if (_dap_convert_index (index, &param_index) != RET_OK)
    {
        error ("invalid kcontrol_index(%u)\n", index);
        return RET_ERROR;
    }

    pDapFnInfo = AUDIO_GetDAPFnInfo (param_index, fnMode);
    if (pDapFnInfo == NULL)
    {
        error ("pDapParams is NULL.\n");
        return -1;
    }

    info ("fnMode=%d, paramSize=%d, param=%ld\n", fnMode,
        pDapFnInfo->dapSizeOfParam, ucontrol->value.integer.value[0]);

    if (dap_check_param[pDapFnInfo->dapFnMode].func != NULL && (index % 10) == 0)
    {
        retVal =
            dap_check_param[pDapFnInfo->dapFnMode].func (dap_check_param[pDapFnInfo->dapFnMode].min,
            dap_check_param[pDapFnInfo->dapFnMode].max,
            ucontrol->value.integer.value[dap_check_param[pDapFnInfo->dapFnMode].order]);
        if (retVal != RET_OK)
        {
            error ("dap_check_param[%d].func (%d, %d, %ld) err\n", pDapFnInfo->dapFnMode,
                dap_check_param[pDapFnInfo->dapFnMode].min,
                dap_check_param[pDapFnInfo->dapFnMode].max,
                ucontrol->value.integer.value[dap_check_param[pDapFnInfo->dapFnMode].order]);
            return -1;
        }
    }

    dapSizeOfParam = pDapFnInfo->dapSizeOfParam - DAP_PARAM_MAX_SIZE * (index % 10);
    if (dapSizeOfParam >= DAP_PARAM_MAX_SIZE)
        dapSizeOfParam = DAP_PARAM_MAX_SIZE;

    info ("index=%d, fnMode=%d, paramSize=(%d/%d), param=0x%lx\n", index, fnMode,
        dapSizeOfParam, pDapFnInfo->dapSizeOfParam, ucontrol->value.integer.value[0]);

    /* copy params to ddr */
    {
        void *params_at_ddr;
        void *alsa_param;

        params_at_ddr = AUDIO_GetDAPParamAddr (param_index, fnMode);
        if (params_at_ddr == NULL)
        {
            error ("AUDIO_SetDAPFunction () err\n");
            return -1;
        }

        params_at_ddr += DAP_PARAM_MAX_SIZE * (index % 10);
        alsa_param = &(ucontrol->value.integer.value[0]);

        _64bit_to_32bit (alsa_param, (int *) params_at_ddr, dapSizeOfParam / sizeof (uint32_t));
    }

    /* send IMC to DAP */
    if ((index % 10) == 0)
    {
        extern int AUDIO_SetDAPFunction (enum LX_AUD_MASTER_DAP_PARAM paramIndex,
            enum LX_AUD_MASTER_DAP_FN fnMode, void *param, unsigned int size);

        retVal = AUDIO_SetDAPFunction (param_index, fnMode, NULL, 0);
        if (retVal != RET_OK)
        {
            error ("AUDIO_SetDAPFunction () err\n");
            return -1;
        }
    }

    return retVal;
}

static int _dap_status_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = sizeof (lgse_postproc_mode_ext_type_t) / sizeof (int);
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = LGSE_INT_MAX;
    return 0;
}

extern LX_AUD_MASTER_AUDIO_PROCESSING_STATUS_T _gAudioProcessingStatus;

static int _dap_status_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    SINT32 retVal = RET_OK;

    ucontrol->value.integer.value[0] = _gAudioProcessingStatus.stPostProcMode;

    info ("PostProcMode=%ld\n", ucontrol->value.integer.value[0]);

    return retVal;
}

static int _dap_status_put (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    SINT32 retVal = RET_OK;

    if (ucontrol->value.integer.value[0] < 0
        || ucontrol->value.integer.value[0] > LGSE_POSTPROC_DAP_MODE)
    {
        error ("value(%ld) is invalid.\n", ucontrol->value.integer.value[0]);
        return -1;
    }

    noti ("PostProcMode=%ld\n", ucontrol->value.integer.value[0]);

    _gAudioProcessingStatus.stPostProcMode = ucontrol->value.integer.value[0];

    return retVal;
}

static int _dap_virtualizer_mode_info (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = sizeof (lgse_dap_surround_virtualizer_mode_t) / sizeof (int);
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = LGSE_INT_MAX;
    return 0;
}

extern LX_AUD_MASTER_DAP_VIRTUALIZER_MODE_T gDapVirtualizerMode;
static int _dap_virtualizer_mode_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    SINT32 retVal = RET_OK;

    ucontrol->value.integer.value[0] = gDapVirtualizerMode;
    info ("Dap Virtualizer Mode=%ld\n", ucontrol->value.integer.value[0]);

    return retVal;
}

extern SINT32 AUDIO_SetDAPVirtualizerMode (LX_AUD_MASTER_PARAM_DAP_VIRTUALIZER_MODE_T *
    pDapVirtualizerModeParam);
static int _dap_virtualizer_mode_put (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    LX_AUD_MASTER_PARAM_DAP_VIRTUALIZER_MODE_T dapVirtualizerModeParam;
    SINT32 retVal = RET_OK;

    if (ucontrol->value.integer.value[0] < 0
        || ucontrol->value.integer.value[0] > LGSE_DAP_SURROUND_VIRTUALIZER_ON_2_0_2)
    {
        error ("value(%ld) is invalid.\n", ucontrol->value.integer.value[0]);
        return -1;
    }

    dapVirtualizerModeParam.virtualizerMode = ucontrol->value.integer.value[0];
    retVal = AUDIO_SetDAPVirtualizerMode (&dapVirtualizerModeParam);
    if (retVal != RET_OK)
    {
        error ("AUDIO_SetDAPVirtualizerMode() err\n");
    }

    info ("virtualizer mode=%ld\n", ucontrol->value.integer.value[0]);

    return retVal;
}

#define DEFINE_DAP_KCONTROL(k_name, k_index, private_val) \
{ \
    .iface = SNDRV_CTL_ELEM_IFACE_MIXER, \
    .name = k_name, \
    .index = k_index, \
    .info = _dap_param_info, \
    .get = _dap_param_get, \
    .put = _dap_param_put, \
    .private_value = private_val, \
}

static struct snd_kcontrol_new dap_controls[] = {
    /* *INDENT-OFF* */
    /* 0 ~ 9 */
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_POSTPROCESS,
        .info = _dap_status_info,
        .get = _dap_status_get,
        .put = _dap_status_put,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DAP_SURROUNDVIRTUALIZERMODE,
        .info = _dap_virtualizer_mode_info,
        .get = _dap_virtualizer_mode_get,
        .put = _dap_virtualizer_mode_put,
    },
    DEFINE_DAP_KCONTROL(LGSE_DAP_DIALOGUEENHANCER, 0, LX_AUD_MASTER_DAP_FN_DIALOG_ENHANCER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_VOLUMELEVELER, 0, LX_AUD_MASTER_DAP_FN_VOLUME_LEVELER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_VOLUMEMODELER, 0, LX_AUD_MASTER_DAP_FN_VOLUME_MODELER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_VOLUMEMAXIMIZER, 0, LX_AUD_MASTER_DAP_FN_VOLUME_MAXIMIZER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_OPTIMIZER, 0, LX_AUD_MASTER_DAP_FN_AUDIO_OPTIMIZER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_OPTIMIZER, 1, LX_AUD_MASTER_DAP_FN_AUDIO_OPTIMIZER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_PROCESSOPTIMIZER, 0, LX_AUD_MASTER_DAP_FN_PROCESS_OPTIMIZER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_PROCESSOPTIMIZER, 1, LX_AUD_MASTER_DAP_FN_PROCESS_OPTIMIZER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_SURROUNDDECODER, 0, LX_AUD_MASTER_DAP_FN_SURROUND_DECODER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_SURROUNDCOMPRESSOR, 0, LX_AUD_MASTER_DAP_FN_SURROUND_COMPRESSOR),
    DEFINE_DAP_KCONTROL(LGSE_DAP_VIRTUALIZERSPEAKERANGLE, 0, LX_AUD_MASTER_DAP_FN_SPEAKER_VIRTUALIZER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_INTELLIGENCEEQ, 0, LX_AUD_MASTER_DAP_FN_INTELLIGENT_EQUALIZER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_MEIDAINTELLIGENCE, 0, LX_AUD_MASTER_DAP_FN_MEDIA_INTELLIGENCE),
    DEFINE_DAP_KCONTROL(LGSE_DAP_GRAPHICALEQ, 0, LX_AUD_MASTER_DAP_FN_GRAPHIC_EQUALIZER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_PERCEPTUALHEIGHTFILTER, 0, LX_AUD_MASTER_DAP_FN_PERCEPTUAL_HEIGHT_FILTER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_BASSENHANCER, 0, LX_AUD_MASTER_DAP_FN_BASS_ENHANCER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_BASSEXTRACTION, 0, LX_AUD_MASTER_DAP_FN_BASS_EXTRACTION),
    DEFINE_DAP_KCONTROL(LGSE_DAP_VIRTUALBASS, 0, LX_AUD_MASTER_DAP_FN_VIRTUAL_BASS),
    DEFINE_DAP_KCONTROL(LGSE_DAP_REGULATOR, 0, LX_AUD_MASTER_DAP_FN_AUDIO_REGULATOR),
    /* 30 ~ 40 */
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_POSTPROCESS,
        .index = 30,
        .info = _dap_status_info,
        .get = _dap_status_get,
        .put = _dap_status_put,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DAP_SURROUNDVIRTUALIZERMODE,
        .index = 30,
        .info = _dap_virtualizer_mode_info,
        .get = _dap_virtualizer_mode_get,
        .put = _dap_virtualizer_mode_put,
    },
    DEFINE_DAP_KCONTROL(LGSE_DAP_DIALOGUEENHANCER, 30, LX_AUD_MASTER_DAP_FN_DIALOG_ENHANCER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_VOLUMELEVELER, 30, LX_AUD_MASTER_DAP_FN_VOLUME_LEVELER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_VOLUMEMODELER, 30, LX_AUD_MASTER_DAP_FN_VOLUME_MODELER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_VOLUMEMAXIMIZER, 30, LX_AUD_MASTER_DAP_FN_VOLUME_MAXIMIZER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_OPTIMIZER, 30, LX_AUD_MASTER_DAP_FN_AUDIO_OPTIMIZER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_OPTIMIZER, 31, LX_AUD_MASTER_DAP_FN_AUDIO_OPTIMIZER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_PROCESSOPTIMIZER, 30, LX_AUD_MASTER_DAP_FN_PROCESS_OPTIMIZER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_PROCESSOPTIMIZER, 31, LX_AUD_MASTER_DAP_FN_PROCESS_OPTIMIZER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_SURROUNDDECODER, 30, LX_AUD_MASTER_DAP_FN_SURROUND_DECODER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_SURROUNDCOMPRESSOR, 30, LX_AUD_MASTER_DAP_FN_SURROUND_COMPRESSOR),
    DEFINE_DAP_KCONTROL(LGSE_DAP_VIRTUALIZERSPEAKERANGLE, 30, LX_AUD_MASTER_DAP_FN_SPEAKER_VIRTUALIZER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_INTELLIGENCEEQ, 30, LX_AUD_MASTER_DAP_FN_INTELLIGENT_EQUALIZER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_MEIDAINTELLIGENCE, 30, LX_AUD_MASTER_DAP_FN_MEDIA_INTELLIGENCE),
    DEFINE_DAP_KCONTROL(LGSE_DAP_GRAPHICALEQ, 30, LX_AUD_MASTER_DAP_FN_GRAPHIC_EQUALIZER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_PERCEPTUALHEIGHTFILTER, 30, LX_AUD_MASTER_DAP_FN_PERCEPTUAL_HEIGHT_FILTER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_BASSENHANCER, 30, LX_AUD_MASTER_DAP_FN_BASS_ENHANCER),
    DEFINE_DAP_KCONTROL(LGSE_DAP_BASSEXTRACTION, 30, LX_AUD_MASTER_DAP_FN_BASS_EXTRACTION),
    DEFINE_DAP_KCONTROL(LGSE_DAP_VIRTUALBASS, 30, LX_AUD_MASTER_DAP_FN_VIRTUAL_BASS),
    DEFINE_DAP_KCONTROL(LGSE_DAP_REGULATOR, 30, LX_AUD_MASTER_DAP_FN_AUDIO_REGULATOR),
    /* *INDENT-ON* */
};

#define LGSE_MODE_NAME(id)  {LGSE_MODE_##id, #id}
struct str_table
{
    int id;
    const char *name;
};

static const struct str_table _se_mode_name[] = {
    LGSE_MODE_NAME (UNKNOWN),
    LGSE_MODE_NAME (LGSE_ONLY),
    LGSE_MODE_NAME (LGSE_VX),
    LGSE_MODE_NAME (LGSE_ATMOS),
    LGSE_MODE_NAME (LGSE_AISOUND),
};

static const char *_get_se_mode_name (lgse_se_mode_ext_type_t mode)
{
    int i;

    for (i = 0; i < sizeof (_se_mode_name) / sizeof (_se_mode_name[0]); i++)
    {
        if (_se_mode_name[i].id == mode)
            return _se_mode_name[i].name;
    }
    return _se_mode_name[0].name;
}

static int _proc_se_status_show (struct seq_file *m, void *data)
{
    int outputConnect = 0;

    if (sndout_output_connected_any (COMMON_SPK))
        outputConnect = 1;
    else
        outputConnect = 0;

    seq_printf (m, "version=linuxtv-ext-header ver.%d.%d.%d (submissions/%d)\n",
        LINUXTV_EXT_VER_MAJOR, LINUXTV_EXT_VER_MINOR, LINUXTV_EXT_VER_PATCH,
        LINUXTV_EXT_VER_SUBMISSION);
    seq_printf (m, "[LGSE_SPK]\n");
    seq_printf (m, "seMode=%s\n", _get_se_mode_name (_gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK]));
    seq_printf (m, "seDownmix=%d\n", gLgseDownmix[LX_AUD_MASTER_SE_PARAM_SPK]);
    seq_printf (m, "lgseModeFlag=0x%08X\n",
        _gMasterInfo.seModeParam[LX_AUD_MASTER_SE_PARAM_SPK][0]);
    seq_printf (m, "connected=%d\n", outputConnect);
    seq_printf (m, "[LGSE_SPK_BTSUR]\n");
    seq_printf (m, "seMode=%s\n",
        _get_se_mode_name (_gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK_BT_SPK]));
    seq_printf (m, "seDownmix=%d\n", gLgseDownmix[LX_AUD_MASTER_SE_PARAM_SPK_BT_SPK]);
    seq_printf (m, "lgseModeFlag=0x%08X\n",
        _gMasterInfo.seModeParam[LX_AUD_MASTER_SE_PARAM_SPK_BT_SPK][0]);
    seq_printf (m, "connected=%d\n", outputConnect);
    seq_printf (m, "[LGSE_ARC]\n");
    seq_printf (m, "seMode=%s\n", _get_se_mode_name (_gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK_ARC]));
    seq_printf (m, "seDownmix=%d\n", gLgseDownmix[LX_AUD_MASTER_SE_PARAM_SPK_ARC]);
    seq_printf (m, "lgseModeFlag=0x%08X\n",
        _gMasterInfo.seModeParam[LX_AUD_MASTER_SE_PARAM_SPK_ARC][0]);
    if (sndout_output_connected_any (COMMON_SE_ARC))
        outputConnect = 1;
    else
        outputConnect = 0;
    seq_printf (m, "connected=%d\n", outputConnect);
    seq_printf (m, "[LGSE_BT]\n");
    seq_printf (m, "seMode=%s\n", _get_se_mode_name (_gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK_BT_BT]));
    seq_printf (m, "seDownmix=%d\n", gLgseDownmix[LX_AUD_MASTER_SE_PARAM_SPK_BT_BT]);
    seq_printf (m, "lgseModeFlag=0x%08X\n",
        _gMasterInfo.seModeParam[LX_AUD_MASTER_SE_PARAM_SPK_BT_BT][0]);
    if (sndout_output_connected_any (COMMON_SE_BT))
        outputConnect = 1;
    else
        outputConnect = 0;
    seq_printf (m, "connected=%d\n", outputConnect);
    seq_printf (m, "[LGSE_BT_BTSUR]\n");
    seq_printf (m, "seMode=%s\n",
        _get_se_mode_name (_gLgseMode[LX_AUD_MASTER_SE_PARAM_SPK_BTSUR_BT]));
    seq_printf (m, "seDownmix=%d\n", gLgseDownmix[LX_AUD_MASTER_SE_PARAM_SPK_BTSUR_BT]);
    seq_printf (m, "lgseModeFlag=0x%08X\n",
        _gMasterInfo.seModeParam[LX_AUD_MASTER_SE_PARAM_SPK_BTSUR_BT][0]);
    if (sndout_output_connected_any (COMMON_SE_BT_SUR))
        outputConnect = 1;
    else
        outputConnect = 0;
    seq_printf (m, "connected=%d\n", outputConnect);
    seq_printf (m, "[Misc]\n");
    seq_printf (m, "seDownmix=%d\n", gLgseDownmix[LX_AUD_MASTER_SE_PARAM_SPK]);

    return 0;
}

static int _proc_se_status_open (struct inode *inode, struct file *file)
{
    int ret;

    ret = single_open (file, _proc_se_status_show, NULL);
    if (ret < 0)
        return ret;

    return ret;
}

static struct file_operations _proc_se_status_fops = {
    .open = _proc_se_status_open,
    .read = seq_read,
    .llseek = seq_lseek,
    .release = single_release,
};

extern struct proc_dir_entry *aproc_seetv;

int register_se_kcontrols (struct snd_soc_card *card)
{
    int controlCount;
    int ret = 0;
    int dapControlMax;

    ret = snd_soc_add_card_controls (card, se_controls, ARRAY_SIZE (se_controls));
    if (ret != RET_OK)
    {
        error ("add se control is failed (ret %d)\n", ret);
        return ret;
    }

    for (controlCount = 0; controlCount < ARRAY_SIZE (se_func_controls); controlCount++)
    {
        ret = snd_ctl_add (card->snd_card, snd_ctl_new1 (&se_func_controls[controlCount], NULL));
        if (ret != RET_OK)
        {
            error ("add se_func_controls[%d] is failed (ret %d)\n", controlCount, ret);
            return ret;
        }
    }

    dapControlMax = ARRAY_SIZE (dap_controls);
    for (controlCount = 0; controlCount < dapControlMax; controlCount++)
    {
        ret =
            snd_ctl_add (card->snd_card, snd_ctl_new1 (&dap_controls[controlCount],
                &dap_controls[controlCount]));
        if (ret != RET_OK)
        {
            error ("add dap_controls[%d] is failed (ret %d)\n", controlCount, ret);
            return ret;
        }
    }

    // create proc node for debug status
    proc_create_data ("lgse", 0440, aproc_seetv, &_proc_se_status_fops, NULL);

    info ("completed \n");

    return ret;
}
