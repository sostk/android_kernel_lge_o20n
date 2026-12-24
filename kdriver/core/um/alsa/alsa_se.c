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
#include "master.h"
#include "hal.h"
#include "audio_imc_func.h"
#include "log.h"
#include "linux/linuxtv-ext-ver.h"
#include "linux/alsa-ext/alsa-ext-lgse7.0.h"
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
#define LGSE_VERSION_NUM (70)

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
    Fn001_Init_0,               //5
    Fn001_Var_0,
    Fn001_Var_1,
    // Fn002
    Fn002_Init_0,
    Fn002_Var_0,
    // Fn002_1
    Fn002_1_Var_0,              //10
    // Fn004
    Fn004_Var_0,
    // Fn004_1
    Fn004_1_Var_0,
    // Fn005
    Fn005_Var_0,
    // Fn008
    Fn008_Init_0,
    Fn008_Var_0,                //1 //15
    Fn008_1_Var_0,
    // Fn009
    Fn009_Init_0,
    Fn009_Var_0,
    // Fn010
    Fn010_Init_0,
    Fn010_Var_0,                //20
    // Fn014
    Fn014_Init_0,
    Fn014_Init_1,
    Fn014_Var_0,
    // Fn016
    Fn016_Init_0,
    Fn016_Var_0,                // 25
    // Fn017_2
    Fn017_2_Var_0,
    Fn017_2_Var_1,
    // Fn017_3
    Fn017_3_Var_0,
    Fn017_3_Var_1,
    // Fn019_1
    Fn019_1_Var_0,              //30
    Fn019_1_Var_1,
    // Fn022_1
    Fn022_1_Var_0,
    Fn022_1_Var_1,
    Fn022_1_Var_2,
    Fn022_1_Var_3,              // 35
    // Fn022_2
    Fn022_2_Var_0,
    Fn022_2_Var_1,
    Fn022_2_Var_2,
    Fn022_2_Var_3,
    // Fn023
    Fn023_Init_0,               // 40
    Fn023_Init_1,
    // Fn024
    Fn024_Init_0,
    // Fn026
    Fn026_Var_0,
    Fn026_Var_1,
    // Fn030
    Fn030_Init_0,               // 45
    Fn030_Var_0,
    // Fn030_1
    Fn030_1_Init_0,
    Fn030_1_Var_0,
    // Fn031
    Fn031_Var_0,
    // Fn032
    Fn032_Var_0,                // 50
    // fnXXX_MAX
    FnXXX_MAX,
};

struct se_function_list
{
    enum se_function_index fnIndex;
    LX_AUD_MASTER_SE_FN_T fnMode;
    LX_AUD_MASTER_SE_DATA_T dataOption;
    LX_AUD_MASTER_SE_VAR_T varOption;
    UINT32 index;
    UINT32 paramSize;
    BOOLEAN isSendCmd;
};

static struct se_function_list _g_se_function_list[FnXXX_MAX] = {
    /* *INDENT-OFF* */
    { Fn000_Init_0, LX_AUD_MASTER_SE_FN_000, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_DATA_MAX_SIZE, FALSE },
    { Fn000_Init_1, LX_AUD_MASTER_SE_FN_000, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 1, LGSE_DATA_MAX_SIZE, FALSE },
    { Fn000_Init_2, LX_AUD_MASTER_SE_FN_000, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 2, LGSE_INIT_FN000_REMAIN_NUM, TRUE },

    { Fn000_Var_0, LX_AUD_MASTER_SE_FN_000, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN000_NUM, TRUE },

    { Fn000_1_Var_0, LX_AUD_MASTER_SE_FN_000_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN000_1_NUM, TRUE },

    { Fn001_Init_0, LX_AUD_MASTER_SE_FN_001, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_INIT_FN001_NUM, TRUE },

    { Fn001_Var_0, LX_AUD_MASTER_SE_FN_001, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_DATA_MAX_SIZE, FALSE },
    { Fn001_Var_1, LX_AUD_MASTER_SE_FN_001, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 1, LGSE_VAR_FN001_REMAIN_NUM, TRUE },

    { Fn002_Init_0, LX_AUD_MASTER_SE_FN_002, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_INIT_FN002_NUM, TRUE },

    { Fn002_Var_0, LX_AUD_MASTER_SE_FN_002, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN002_NUM, TRUE },

    { Fn002_1_Var_0, LX_AUD_MASTER_SE_FN_002_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN002_1_NUM, TRUE },

    { Fn004_Var_0, LX_AUD_MASTER_SE_FN_004, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_ALL, 0, LGSE_VAR_FN004_NUM, TRUE },

    { Fn004_1_Var_0, LX_AUD_MASTER_SE_FN_004_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_ALL, 0, LGSE_VAR_FN004_1_NUM, TRUE },

    { Fn005_Var_0, LX_AUD_MASTER_SE_FN_005, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN005_NUM, TRUE },

    { Fn008_Init_0, LX_AUD_MASTER_SE_FN_008, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_INIT_FN008_NUM, TRUE },

    { Fn008_Var_0, LX_AUD_MASTER_SE_FN_008, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN008_NUM, TRUE },

    { Fn008_1_Var_0, LX_AUD_MASTER_SE_FN_008_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN008_1_NUM, TRUE },

    { Fn009_Init_0, LX_AUD_MASTER_SE_FN_009, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_INIT_FN009_NUM, TRUE },

    { Fn009_Var_0, LX_AUD_MASTER_SE_FN_009, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN009_NUM, TRUE },

    { Fn010_Init_0, LX_AUD_MASTER_SE_FN_010, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_INIT_FN010_NUM, TRUE },

    { Fn010_Var_0, LX_AUD_MASTER_SE_FN_010, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN010_NUM, TRUE },

    { Fn014_Init_0, LX_AUD_MASTER_SE_FN_014, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_DATA_MAX_SIZE, FALSE },
    { Fn014_Init_1, LX_AUD_MASTER_SE_FN_014, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 1, LGSE_INIT_FN014_REMAIN_NUM, TRUE },

    { Fn014_Var_0, LX_AUD_MASTER_SE_FN_014, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN014_NUM, TRUE },

    { Fn016_Init_0, LX_AUD_MASTER_SE_FN_016, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_INIT_FN016_NUM, TRUE },

    { Fn016_Var_0, LX_AUD_MASTER_SE_FN_016, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN016_NUM, TRUE },

    { Fn017_2_Var_0, LX_AUD_MASTER_SE_FN_017_2, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_DATA_MAX_SIZE, FALSE },
    { Fn017_2_Var_1, LX_AUD_MASTER_SE_FN_017_2, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 1, LGSE_VAR_FN017_2_REMAIN_NUM, TRUE },

    { Fn017_3_Var_0, LX_AUD_MASTER_SE_FN_017_3, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_DATA_MAX_SIZE, FALSE },
    { Fn017_3_Var_1, LX_AUD_MASTER_SE_FN_017_3, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 1, LGSE_VAR_FN017_3_REMAIN_NUM, TRUE },

    { Fn019_1_Var_0, LX_AUD_MASTER_SE_FN_019_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_DATA_MAX_SIZE, FALSE },
    { Fn019_1_Var_1, LX_AUD_MASTER_SE_FN_019_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 1, LGSE_VAR_FN019_1_REMAIN_NUM, TRUE },

    { Fn022_1_Var_0, LX_AUD_MASTER_SE_FN_022_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_DATA_MAX_SIZE, FALSE },
    { Fn022_1_Var_1, LX_AUD_MASTER_SE_FN_022_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 1, LGSE_DATA_MAX_SIZE, FALSE },
    { Fn022_1_Var_2, LX_AUD_MASTER_SE_FN_022_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 2, LGSE_DATA_MAX_SIZE, FALSE },
    { Fn022_1_Var_3, LX_AUD_MASTER_SE_FN_022_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 3, LGSE_VAR_FN022_1_REMAIN_NUM, TRUE },

    { Fn022_2_Var_0, LX_AUD_MASTER_SE_FN_022_2, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_DATA_MAX_SIZE, FALSE },
    { Fn022_2_Var_1, LX_AUD_MASTER_SE_FN_022_2, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 1, LGSE_DATA_MAX_SIZE, FALSE },
    { Fn022_2_Var_2, LX_AUD_MASTER_SE_FN_022_2, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 2, LGSE_DATA_MAX_SIZE, FALSE },
    { Fn022_2_Var_3, LX_AUD_MASTER_SE_FN_022_2, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 3, LGSE_VAR_FN022_2_REMAIN_NUM, TRUE },

    { Fn023_Init_0, LX_AUD_MASTER_SE_FN_023, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_DATA_MAX_SIZE, FALSE },
    { Fn023_Init_1, LX_AUD_MASTER_SE_FN_023, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 1, LGSE_INIT_FN023_REMAIN_NUM, TRUE },

    { Fn024_Init_0, LX_AUD_MASTER_SE_FN_024, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_INIT_FN024_NUM, TRUE },

    { Fn026_Var_0, LX_AUD_MASTER_SE_FN_026, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_DATA_MAX_SIZE, FALSE },
    { Fn026_Var_1, LX_AUD_MASTER_SE_FN_026, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 1, LGSE_VAR_FN026_REMAIN_NUM, TRUE },

    { Fn030_Init_0, LX_AUD_MASTER_SE_FN_030, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_INIT_FN030_NUM, TRUE },

    { Fn030_Var_0, LX_AUD_MASTER_SE_FN_030, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN030_NUM, TRUE },

    { Fn030_1_Init_0, LX_AUD_MASTER_SE_FN_030_1, LX_AUD_MASTER_SE_DATA_INIT_ONLY, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_INIT_FN030_1_NUM, TRUE },

    { Fn030_1_Var_0, LX_AUD_MASTER_SE_FN_030_1, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN030_1_NUM, TRUE },

    { Fn031_Var_0, LX_AUD_MASTER_SE_FN_031, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN031_NUM, TRUE },

    { Fn032_Var_0, LX_AUD_MASTER_SE_FN_032, LX_AUD_MASTER_SE_DATA_VARIABLES, LX_AUD_MASTER_SE_VAR_00, 0, LGSE_VAR_FN032_NUM, TRUE },
    /* *INDENT-ON* */
};

extern AUD_MASTER_INFO_T _gMasterInfo;

extern ADEC_MODULE_ID gModSE;
extern ADEC_MODULE_ID gModBTSE;
extern ADEC_MODULE_ID gModAISE;
extern SINT32 AUDIO_GetMainAudioIndex (UINT32 * pMainAudioIdx);

extern SINT32 AUDIO_ConnectOutputIndex (AUD_DEV_INFO_T * connect_dev,
    LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T * pConnectOutput);
extern SINT32 AUDIO_DisconnectOutputIndex (AUD_DEV_INFO_T * connect_dev, UINT32 index,
    LX_AUD_MASTER_OUTPUT_T output);
extern bool sndout_output_connected_any (common_output_ext_type_t output);

static lgse_se_init_ext_type_t _gLgseInit = LGSE_INIT_LGSE_ONLY;
lgse_se_mode_ext_type_t _gLgseMode[NUM_OF_LGSE_PARAM] =
    { LGSE_MODE_LGSE_ONLY, LGSE_MODE_LGSE_ONLY, LGSE_MODE_LGSE_ONLY };

static int _se_convert_index (unsigned int kcontrol_index, int *_param_index,
    LX_AUD_MASTER_SE_ID_T * _se_id)
{
    int param_index;
    LX_AUD_MASTER_SE_ID_T se_id;

    if (kcontrol_index >= 0 && kcontrol_index < 10)
    {
        param_index = 0;
        se_id = LX_AUD_MASTER_SE_ID_0;
    }
    else if (kcontrol_index >= 10 && kcontrol_index < 20)
    {
        param_index = 1;
        se_id = LX_AUD_MASTER_SE_ID_0;
    }
    else if (kcontrol_index >= 20 && kcontrol_index < 29)
    {
        param_index = 2;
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

        AUDIO_SE_SendCommand (paramIndex, fnMode, dataOption, se_module_id);
    }

    if (fnMode == LX_AUD_MASTER_SE_FN_UPDATE_PARAM)
    {
        if (paramIndex == 0 && seId == LX_AUD_MASTER_SE_ID_0)
        {
            AisoundCmdFuncParam setAiseParam = { };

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
bool gLgseDownmix = FALSE;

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

static int _lgse_downmix_connect_output (bool bDownmix, lgse_se_mode_ext_type_t seMode)
{
    LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T connectOutput = { };
    bool bAudioDecoderStopCalled = FALSE;
    bool bAudioDisconnectOutputCalled = FALSE;
    int mainAudioIndex = 0;
    SINT32 retVal = RET_OK;

    connectOutput.output = LX_AUD_MASTER_OUTPUT_SPEAKER;
    connectOutput.ui32UseSE = TRUE;
    connectOutput.ui32UseDAP = FALSE;
    connectOutput.ui32UseVX = FALSE;
    connectOutput.ui32UseAISE = FALSE;

    if (seMode == LGSE_MODE_LGSE_ATMOS)
        connectOutput.ui32UseDAP = TRUE;
    else if (seMode == LGSE_MODE_LGSE_AISOUND)
        connectOutput.ui32UseAISE = TRUE;

    if (sndout_output_connected_any (COMMON_SPK))
    {
        AUDIO_GetMainAudioIndex (&mainAudioIndex);

        if (mainAudioIndex < ALSA_ADEC_MAX)
        {
            bool curDownmix = KDRV_AUDIO_IsSetSEDownmix ();
            bool bDownmixed = KDRV_AUDIO_IsSEDownmixed ();

            info ("cur downmix = %d, new downmix = %d downmixed = %d\n", curDownmix, bDownmix,
                bDownmixed);

            if (decoder_info[mainAudioIndex].is_started == TRUE && (curDownmix != bDownmix
                    || bDownmixed == FALSE))
            {
                decoder_stop (mainAudioIndex);
                bAudioDecoderStopCalled = TRUE;
            }
        }

        retVal =
            AUDIO_DisconnectOutputIndex (_gMasterInfo.alloc_dev, mainAudioIndex,
            LX_AUD_MASTER_OUTPUT_SPEAKER);
        if (retVal != RET_OK)
        {
            error ("AUDIO_DisconnectOutputIndex() err\n");
            return -1;
        }
        bAudioDisconnectOutputCalled = TRUE;
    }

    KDRV_AUDIO_SetSeDownmix (bDownmix);

    if (bAudioDisconnectOutputCalled == TRUE)
    {
        retVal = AUDIO_ConnectOutputIndex (_gMasterInfo.alloc_dev, &connectOutput);
        if (retVal != RET_OK)
        {
            error ("AUDIO_ConnectOutputIndex() err\n");
            return -1;
        }

        if (mainAudioIndex < ALSA_ADEC_MAX)
        {
            if (bAudioDecoderStopCalled == TRUE)
            {
                decoder_start (mainAudioIndex);
                bAudioDecoderStopCalled = FALSE;
            }
        }
    }

    return 0;
}

static int _lgse_downmix_put (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    if (ucontrol->value.integer.value[0] != ON && ucontrol->value.integer.value[0] != OFF)
    {
        error ("lgse downmix(%ld) is invalid.\n", ucontrol->value.integer.value[0]);
        return RET_ERROR;
    }

    if (gLgseDownmix == ucontrol->value.integer.value[0])
    {
        info ("gLgseDownmix(%d) is same.\n", gLgseDownmix);
        return 0;
    }

    gLgseDownmix = ucontrol->value.integer.value[0];

    if (_gLgseMode[LX_AUD_MASTER_SE_PARAM_0] == LGSE_MODE_LGSE_ONLY)
        _lgse_downmix_connect_output (gLgseDownmix, _gLgseMode[LX_AUD_MASTER_SE_PARAM_0]);

    noti ("LGSE DOWNMIX=%d\n", gLgseDownmix);

    return 0;
}

static int _lgse_downmix_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    ucontrol->value.integer.value[0] = gLgseDownmix;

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
    if (ucontrol->value.integer.value[0] > LGSE_INIT_LGSE_ATMOS_AISOUND)
    {
        error ("lgse init(%ld) is LGSE_INIT_LGSE_ATMOS_AISOUND(%d).\n",
            ucontrol->value.integer.value[0], LGSE_INIT_LGSE_ATMOS_AISOUND);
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

static int _lgse_mode_put (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;
    bool is_changed_se_mode = false;
    lgse_se_mode_ext_type_t se_mode = ucontrol->value.integer.value[0];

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
        // connected SE_BT
        if (sndout_output_connected_any (COMMON_SE_BT))
        {
            if (index == LX_AUD_MASTER_SE_PARAM_1)
            {
                is_changed_se_mode = true;
                info ("SE_BT: changed se mode (0x%X -> 0x%X) (idx=%d)\n", _gLgseMode[index],
                    se_mode, index);
            }
        }
        else                    // disconnected SE_BT
        {
            if (index == LX_AUD_MASTER_SE_PARAM_0)
            {
                is_changed_se_mode = true;
                info ("SPK: changed se mode (0x%X -> 0x%X) (idx=%d)\n", _gLgseMode[index], se_mode,
                    index);
            }
        }

        if (is_changed_se_mode == true)
        {
            SINT32 retVal = RET_OK;

            if (se_mode == LGSE_MODE_LGSE_ONLY)
            {
                _lgse_downmix_connect_output (gLgseDownmix, se_mode);
            }
            else if (((se_mode == LGSE_MODE_LGSE_ATMOS) ||
                    (se_mode == LGSE_MODE_LGSE_AISOUND))
                && (_gLgseMode[index] == LGSE_MODE_LGSE_ONLY))
            {
                _lgse_downmix_connect_output (TRUE, se_mode);
            }
            else
            {
                LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T connectOutput = { };

                retVal =
                    AUDIO_DisconnectOutputIndex (_gMasterInfo.alloc_dev, DEFAULT_DEV_INDEX,
                    LX_AUD_MASTER_OUTPUT_SPEAKER);
                if (retVal != RET_OK)
                {
                    error ("AUDIO_DisconnectOutputIndex() err\n");
                    return -1;
                }

                memset (&connectOutput, 0, sizeof (LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T));
                connectOutput.output = LX_AUD_MASTER_OUTPUT_SPEAKER;
                connectOutput.ui32UseSE = TRUE;
                connectOutput.ui32UseVX = FALSE;
                if (se_mode == LGSE_MODE_LGSE_ATMOS)
                    connectOutput.ui32UseDAP = TRUE;
                else if (se_mode == LGSE_MODE_LGSE_AISOUND)
                    connectOutput.ui32UseAISE = TRUE;

                AUDIO_ConnectOutputIndex (_gMasterInfo.alloc_dev, &connectOutput);
                if (retVal != RET_OK)
                {
                    error ("AUDIO_ConnectOutputIndex() err\n");
                    return -1;
                }
            }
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

    if (param_index == _gMasterInfo.seParamIndex[se_id])
    {
        if (se_id == LX_AUD_MASTER_SE_ID_0)
            se_module_id = gModSE;
        else
            se_module_id = gModBTSE;

        AUDIO_IMC_SendCmdParam (SE_CMD_SET_MODE, se_module_id, sizeof (SeCmdSetMode), &setSeMode);

        if (se_id == LX_AUD_MASTER_SE_ID_0 && param_index == LX_AUD_MASTER_SE_PARAM_0)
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

// LGSE_OUT_FN010
static int _se_fn010_out_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_BYTES;
    //uinfo->access = SNDRV_CTL_ELEM_ACCESS_READ;
    uinfo->count = LGSE_OUT_FN010_NUM;

    return 0;
}

static int _se_fn010_out (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    void *pParam;
    unsigned int *levelLeft;
    unsigned int *levelRight;

    pParam = (void *) ucontrol->value.bytes.data;
    levelLeft = (unsigned int *) pParam;
    levelRight = (unsigned int *) (pParam + 4);

    //Read the sound level for left and right channel
#if 0                           // for test
    *levelLeft = 0x12345678;
    *levelRight = 0x90abcdef;
#else
    // TODO: read from shared memory instead of regitser for multi SE (BT_SE)
    *levelLeft = AUDIO_ReadReg (LX_AUD_REG_LEVELMO_L);
    *levelRight = AUDIO_ReadReg (LX_AUD_REG_LEVELMO_R);
#endif

    return RET_OK;
}

// LGSE_OUT_FN014
static int _se_fn014_out_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_BYTES;
    //uinfo->access = SNDRV_CTL_ELEM_ACCESS_READ;
    uinfo->count = LGSE_OUT_FN014_NUM;

    return 0;
}

static int _se_fn014_out (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int param_index;
    void *pParam;
    LX_AUD_MASTER_SE_ID_T se_id;

    if (_se_convert_index (ucontrol->id.index, &param_index, &se_id) != RET_OK)
    {
        error ("invalid kcontrol_index(%u)\n", ucontrol->id.index);
        return RET_ERROR;
    }

    pParam = (void *) ucontrol->value.bytes.data;

    return AUDIO_SE_GetSEFunctionOut (se_id, param_index, LX_AUD_MASTER_SE_FN_014, pParam,
        LGSE_OUT_FN014_NUM);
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
    if (kcontrol->private_value == Fn009_Var_0 && se_id == LX_AUD_MASTER_SE_ID_0
        && param_index == 0)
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
            if (se_id == LX_AUD_MASTER_SE_ID_0 && param_index == LX_AUD_MASTER_SE_PARAM_0)
            {
                AUDIO_SE_SendCommand (param_index, fnMode, dataOption, gModAISE);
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
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_OUT_FN010,
        .access = SNDRV_CTL_ELEM_ACCESS_READ,
        .info = _se_fn010_out_info,
        .get = _se_fn010_out,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_OUT_FN014,
        .access = SNDRV_CTL_ELEM_ACCESS_READ,
        .info = _se_fn014_out_info,
        .get = _se_fn014_out,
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
    DEFINE_SE_KCONTROL (LGSE_INIT_FN001,    0,  Fn001_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001,     0,  Fn001_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001,     1,  Fn001_Var_1),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN002,    0,  Fn002_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN002,     0,  Fn002_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN002_1,   0,  Fn002_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN004,     0,  Fn004_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN004_1,   0,  Fn004_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN005,     0,  Fn005_Var_0),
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
    DEFINE_SE_KCONTROL (LGSE_INIT_FN016,    0,  Fn016_Init_0),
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
    DEFINE_SE_KCONTROL (LGSE_INIT_FN023,    0,  Fn023_Init_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN023,    1,  Fn023_Init_1),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN024,    0,  Fn024_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN026,     0,  Fn026_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN026,     1,  Fn026_Var_1),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN030,    0,  Fn030_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN030,     0,  Fn030_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN030_1,  0,  Fn030_1_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN030_1,   0,  Fn030_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN031,     0,  Fn031_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN032,     0,  Fn032_Var_0),
    // SE-SPK_BT (index: 10 ~ 19)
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
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_OUT_FN010,
        .index = 10,
        .access = SNDRV_CTL_ELEM_ACCESS_READ,
        .info = _se_fn010_out_info,
        .get = _se_fn010_out,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_OUT_FN014,
        .index = 10,
        .access = SNDRV_CTL_ELEM_ACCESS_READ,
        .info = _se_fn014_out_info,
        .get = _se_fn014_out,
    },
    DEFINE_SE_KCONTROL (LGSE_INIT_FN000,    10,  Fn000_Init_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN000,    11,  Fn000_Init_1),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN000,    12,  Fn000_Init_2),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN000,     10,  Fn000_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN000_1,   10,  Fn000_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN001,    10,  Fn001_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001,     10,  Fn001_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001,     11,  Fn001_Var_1),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN002,    10,  Fn002_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN002,     10,  Fn002_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN002_1,   10,  Fn002_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN004,     10,  Fn004_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN004_1,   10,  Fn004_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN005,     10,  Fn005_Var_0),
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
    DEFINE_SE_KCONTROL (LGSE_INIT_FN016,    10,  Fn016_Init_0),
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
    DEFINE_SE_KCONTROL (LGSE_INIT_FN023,    10,  Fn023_Init_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN023,    11,  Fn023_Init_1),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN024,    10,  Fn024_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN026,     10,  Fn026_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN026,     11,  Fn026_Var_1),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN030,    10,  Fn030_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN030,     10,  Fn030_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN030_1,  10,  Fn030_1_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN030_1,   10,  Fn030_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN031,     10,  Fn031_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN032,     10,  Fn032_Var_0),
    // SE-BT (index: 20 ~ 29)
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
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_OUT_FN010,
        .index = 20,
        .access = SNDRV_CTL_ELEM_ACCESS_READ,
        .info = _se_fn010_out_info,
        .get = _se_fn010_out,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_OUT_FN014,
        .index = 20,
        .access = SNDRV_CTL_ELEM_ACCESS_READ,
        .info = _se_fn014_out_info,
        .get = _se_fn014_out,
    },
    DEFINE_SE_KCONTROL (LGSE_INIT_FN000,    20,  Fn000_Init_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN000,    21,  Fn000_Init_1),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN000,    22,  Fn000_Init_2),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN000,     20,  Fn000_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN000_1,   20,  Fn000_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN001,    20,  Fn001_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001,     20,  Fn001_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN001,     21,  Fn001_Var_1),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN002,    20,  Fn002_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN002,     20,  Fn002_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN002_1,   20,  Fn002_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN004,     20,  Fn004_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN004_1,   20,  Fn004_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN005,     20,  Fn005_Var_0),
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
    DEFINE_SE_KCONTROL (LGSE_INIT_FN016,    20,  Fn016_Init_0),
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
    DEFINE_SE_KCONTROL (LGSE_INIT_FN023,    20,  Fn023_Init_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN023,    21,  Fn023_Init_1),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN024,    20,  Fn024_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN026,     20,  Fn026_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN026,     21,  Fn026_Var_1),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN030,    20,  Fn030_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN030,     20,  Fn030_Var_0),
    DEFINE_SE_KCONTROL (LGSE_INIT_FN030_1,  20,  Fn030_1_Init_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN030_1,   20,  Fn030_1_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN031,     20,  Fn031_Var_0),
    DEFINE_SE_KCONTROL (LGSE_VAR_FN032,     20,  Fn032_Var_0),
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

#if 1                           // TODO: remove Virtual-X code
static BOOLEAN _gVxCertParamEnabled = FALSE;

static SINT32 gSetVxParam[LX_AUD_VX_FN_MAX] = {
    1,                          //  0 DTS_PARAM_VX_ENABLE_I32
    4,                          //  1 DTS_PARAM_VX_INPUT_MODE_I32
    0,                          //  2 DTS_PARAM_VX_OUTPUT_MODE_I32
    1073741824,                 //  3 DTS_PARAM_VX_HEADROOM_GAIN_I32
    268435456,                  //  4 DTS_PARAM_VX_PROC_OUTPUT_GAIN_I32
    0,                          //  5 DTS_PARAM_VX_REFERENCE_LEVEL_I32
    1,                          //  6 DTS_PARAM_TSX_ENABLE_I32
    1,                          //  7 DTS_PARAM_TSX_PASSIVEMATRIXUPMIX_ENABLE_I32
    0,                          //  8 DTS_PARAM_TSX_HEIGHT_UPMIX_ENABLE_I32
    536870912,                  //  9 DTS_PARAM_TSX_LPR_GAIN_I32
    536870912,                  // 10 DTS_PARAM_TSX_CENTER_GAIN_I32
    0,                          // 11 DTS_PARAM_TSX_HORIZ_VIR_EFF_CTRL_I32
    536870912,                  // 12 DTS_PARAM_TSX_HEIGHTMIX_COEFF_I32
    0,                          // 13 DTS_PARAM_TSX_PROCESS_DISCARD_I32
    0,                          // 14 DTS_PARAM_VX_DC_ENABLE_I32
    429496730,                  // 15 DTS_PARAM_VX_DC_CONTROL_I32
    0,                          // 16 DTS_PARAM_VX_DEF_ENABLE_I32
    429496730,                  // 17 DTS_PARAM_VX_DEF_CONTROL_I32
    0,                          // 18 DTS_PARAM_TSX_HORIZ_VIR_EFF_CTRL_2CH_I32
    0,                          // 19 DTS_PARAM_TSX_HORIZ_VIR_EFF_CTRL_MULTICH_I32
    536870912,                  // 20 DTS_PARAM_TSX_HEIGHTMIX_COEFF_2CH_I32
    536870912,                  // 21 DTS_PARAM_TSX_HEIGHTMIX_COEFF_MULTICH_I32
    536870912,                  // 22 DTS_PARAM_TSX_LPR_GAIN_2CH_I32
    536870912,                  // 23 DTS_PARAM_TSX_LPR_GAIN_MULTICH_I32
};

static struct _check_func vx_check_param[LX_AUD_VX_FN_MAX] = {
    {_check_param, 0, 1, 0},    // LGSE_VX_STATUS
    {NULL, 0, 0, 0},
    {NULL, 0, 0, 0},
    {NULL, 0, 0, 0},
    {_check_param, 536870912, 1518270976, 0},   // LGSE_VX_PROCOUTPUTGAIN
    {NULL, 0, 0, 0},
    {NULL, 0, 0, 0},
    {_check_param, 0, 1, 0},    // LGSE_VX_TSXPASSIVEMATRIXUPMIX
    {NULL, 0, 0, 0},
    {_check_param, 0, 1073741824, 0},   // LGSE_VX_TSXLPRGAIN
    {_check_param, 0, 1073741824, 0},   // LGSE_VX_CENTERGAIN
    {NULL, 0, 0, 0},
    {NULL, 0, 0, 0},
    {NULL, 0, 0, 0},
    {NULL, 0, 0, 0},
    {NULL, 0, 0, 0},
    {NULL, 0, 0, 0},
    {NULL, 0, 0, 0},
    {NULL, 0, 0, 0},
    {NULL, 0, 0, 0},
    {NULL, 0, 0, 0},
    {NULL, 0, 0, 0},
    {NULL, 0, 0, 0},
    {NULL, 0, 0, 0},
};

static int _vx_param_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = LGSE_INT_MAX;
    return 0;
}

static int _vx_param_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    unsigned int fnMode = kcontrol->private_value;

    info ("function index = %u\n", fnMode);

    if (fnMode >= LX_AUD_VX_FN_MAX || fnMode < LX_AUD_VX_FIRST_FN)
    {
        error ("invalid fnMode = %d\n", fnMode);
        return -1;
    }

    ucontrol->value.integer.value[0] = gSetVxParam[fnMode];
    info ("fnMode=%d, param=%d\n", fnMode, gSetVxParam[fnMode]);

    return 0;
}

static int _vx_param_put (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    SINT32 retVal = RET_OK;
    unsigned int fnMode = kcontrol->private_value;

    info ("function index = %u\n", fnMode);

    if (fnMode >= LX_AUD_VX_FN_MAX || fnMode < LX_AUD_VX_FIRST_FN)
    {
        error ("invalid fnMode = %d\n", fnMode);
        return -1;
    }

    if (ucontrol->value.integer.value[0] < 0)
    {
        error ("value(%ld) is invalid.\n", ucontrol->value.integer.value[0]);
        return -1;
    }

    if (vx_check_param[fnMode].func != NULL)
    {
        retVal = vx_check_param[fnMode].func (vx_check_param[fnMode].min,
            vx_check_param[fnMode].max,
            ucontrol->value.integer.value[vx_check_param[fnMode].order]);
        if (retVal != RET_OK)
        {
            error ("vx_check_param[%d].func (%d, %d, %ld) err.\n", fnMode,
                vx_check_param[fnMode].min,
                vx_check_param[fnMode].max,
                ucontrol->value.integer.value[vx_check_param[fnMode].order]);
            return -1;
        }
    }

    gSetVxParam[fnMode] = ucontrol->value.integer.value[0];
    info ("fnMode=%d, param=%ld\n", fnMode, ucontrol->value.integer.value[0]);

    return 0;
}

static int _vx_param2_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 2;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = LGSE_INT_MAX;
    return 0;
}

static int _vx_param2_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    unsigned int fnMode = kcontrol->private_value;

    info ("function index = %u\n", fnMode);

    if (fnMode >= LX_AUD_VX_FN_MAX || fnMode < LX_AUD_VX_FIRST_FN)
    {
        error ("invalid fnMode = %d\n", fnMode);
        return -1;
    }
    ucontrol->value.integer.value[0] = gSetVxParam[fnMode];

    fnMode = kcontrol->private_value + 1;
    if (fnMode >= LX_AUD_VX_FN_MAX || fnMode < LX_AUD_VX_FIRST_FN)
    {
        error ("invalid fnMode = %d\n", fnMode);
        return -1;
    }
    ucontrol->value.integer.value[1] = gSetVxParam[fnMode];

    info ("fnMode=%d, param(%d, %d\n", fnMode, gSetVxParam[fnMode - 1], gSetVxParam[fnMode]);

    return 0;
}

static int _vx_param2_put (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    unsigned int fnMode;

    if (ucontrol->value.integer.value[0] < 0 || ucontrol->value.integer.value[1] < 0)
    {
        error ("value0(%ld) value1(%ld)is invalid.\n", ucontrol->value.integer.value[0],
            ucontrol->value.integer.value[1]);
        return -1;
    }

    if (ucontrol->value.integer.value[0] == LGSE_VX_INPUT_CHANNEL_20)
        fnMode = kcontrol->private_value;
    else
        fnMode = kcontrol->private_value + 1;

    info ("function index = %u\n", fnMode);

    if (fnMode >= LX_AUD_VX_FN_MAX)
    {
        error ("fnMod(%d) is invalid.\n", fnMode);
        return -1;
    }

    gSetVxParam[fnMode] = ucontrol->value.integer.value[1];
    info ("fnMode=%d, param=%ld\n", fnMode, ucontrol->value.integer.value[1]);

    return 0;
}

static int _vx_certparam_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    SINT32 retVal = RET_OK;

    ucontrol->value.integer.value[0] = _gVxCertParamEnabled;
    debug ("CertParamEnabled=%d\n", _gVxCertParamEnabled);

    return retVal;
}

static int _vx_certparam_put (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    SINT32 retVal = RET_OK;

    if (ucontrol->value.integer.value[0] < 0)
    {
        error ("value(%ld) is invalid.\n", ucontrol->value.integer.value[0]);
        return -1;
    }

    _gVxCertParamEnabled = ucontrol->value.integer.value[0];

    debug ("bEnableCertParam=%d\n", _gVxCertParamEnabled);

    return retVal;
}

static const struct snd_kcontrol_new vx_controls[] = {
    /* *INDENT-OFF* */
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_VX_STATUS,
        .info = _vx_param_info,
        .get = _vx_param_get,
        .put = _vx_param_put,
        .private_value = LX_AUD_VX_ENABLE_I32,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_VX_PROCOUTPUTGAIN,
        .info = _vx_param_info,
        .get = _vx_param_get,
        .put = _vx_param_put,
        .private_value = LX_AUD_VX_PROC_OUTPUT_GAIN_I32,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_VX_TSX,
        .info = _vx_param_info,
        .get = _vx_param_get,
        .put = _vx_param_put,
        .private_value = LX_AUD_VX_TSX_ENABLE_I32,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_VX_TSXPASSIVEMATRIXUPMIX,
        .info = _vx_param_info,
        .get = _vx_param_get,
        .put = _vx_param_put,
        .private_value = LX_AUD_VX_TSX_PASSIVEMATRIXUPMIX_ENABLE_I32,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_VX_TSXHEIGHTUPMIX,
        .info = _vx_param_info,
        .get = _vx_param_get,
        .put = _vx_param_put,
        .private_value = LX_AUD_VX_TSX_HEIGHT_UPMIX_ENABLE_I32,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_VX_TSXLPRGAIN,
        .info = _vx_param_info,
        .get = _vx_param_get,
        .put = _vx_param_put,
        .private_value = LX_AUD_VX_TSX_LPR_GAIN_I32,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_VX_TSXLPRGAINASINPUTCHANNEL,
        .info = _vx_param2_info,
        .get = _vx_param2_get,
        .put = _vx_param2_put,
        .private_value = LX_AUD_VX_TSX_LPR_GAIN_2CH_I32,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_VX_TSXHORIZVIREFF,
        .info = _vx_param_info,
        .get = _vx_param_get,
        .put = _vx_param_put,
        .private_value = LX_AUD_VX_TSX_HORIZ_VIR_EFF_CTRL_I32,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_VX_TSXHORIZVIREFFASINPUTCHANNEL,
        .info = _vx_param2_info,
        .get = _vx_param2_get,
        .put = _vx_param2_put,
        .private_value = LX_AUD_VX_TSX_HORIZ_VIR_EFF_CTRL_2CH_I32,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_VX_TSXHEIGHTMIXCOEF,
        .info = _vx_param_info,
        .get = _vx_param_get,
        .put = _vx_param_put,
        .private_value = LX_AUD_VX_TSX_HEIGHTMIX_COEFF_I32,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_VX_TSXHEIGHTMIXCOEFASINPUTCHANNEL,
        .info = _vx_param2_info,
        .get = _vx_param2_get,
        .put = _vx_param2_put,
        .private_value = LX_AUD_VX_TSX_HEIGHTMIX_COEFF_2CH_I32,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_VX_CERTPARAM,
        .info = _vx_param_info,
        .get = _vx_certparam_get,
        .put = _vx_certparam_put,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_VX_CENTERGAIN,
        .info = _vx_param_info,
        .get = _vx_param_get,
        .put = _vx_param_put,
        .private_value = LX_AUD_VX_TSX_CENTER_GAIN_I32,
    },
    /* *INDENT-ON* */
};
#endif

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

extern AUD_DAP_FN_INFO_T *AUDIO_GetDAPFnInfo (LX_AUD_MASTER_DAP_FN_T fnMode);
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

static int _dap_param_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    AUD_DAP_FN_INFO_T *pDapFnInfo = NULL;
    SINT32 index = 0;
    struct snd_kcontrol_new *pSndkcontrolNew = kcontrol->private_data;

    pDapFnInfo = AUDIO_GetDAPFnInfo ((LX_AUD_MASTER_DAP_FN_T) kcontrol->private_value);
    if (pDapFnInfo == NULL)
    {
        error ("pDapParams is NULL.\n");
        return -1;
    }

    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    if (pSndkcontrolNew)
        index = pSndkcontrolNew->index;
    uinfo->count = (pDapFnInfo->dapSizeOfParam - DAP_PARAM_MAX_SIZE * index) / sizeof (int);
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

    if ((pDapFnParam->pParam == NULL) || (pDapFnParam->fnMode > LX_AUD_MASTER_DAP_FN_MAX))
    {
        error ("pParams = %p, fnMode = %d\n", pDapFnParam->pParam, pDapFnParam->fnMode);
        return -1;
    }

    /* Set a DAP function mode */
    pDapFnInfo = AUDIO_GetDAPFnInfo (pDapFnParam->fnMode);
    if (pDapFnInfo == NULL)
    {
        error ("pDapParams is NULL.\n");
        return -1;
    }

    dapSizeOfParam = pDapFnInfo->dapSizeOfParam - DAP_PARAM_MAX_SIZE * index;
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

    pSetDapParam = pDapFnInfo->dapParam + DAP_PARAM_MAX_SIZE * index;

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

    info ("func id = %lu\n", kcontrol->private_value);

    pDapFnInfo = AUDIO_GetDAPFnInfo ((LX_AUD_MASTER_DAP_FN_T) kcontrol->private_value);
    if (pDapFnInfo == NULL)
    {
        error ("pDapParams is NULL.\n");
        return -1;
    }

    dapFnParam.fnMode = pDapFnInfo->dapFnMode;
    if (pSndkcontrolNew)
        index = pSndkcontrolNew->index;
    dapSizeOfParam = pDapFnInfo->dapSizeOfParam - DAP_PARAM_MAX_SIZE * index;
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

    fnMode = (enum LX_AUD_MASTER_DAP_FN) kcontrol->private_value;
    info ("func id = %d, %s\n", fnMode, kcontrol->id.name);

    pDapFnInfo = AUDIO_GetDAPFnInfo (fnMode);
    if (pDapFnInfo == NULL)
    {
        error ("pDapParams is NULL.\n");
        return -1;
    }

    info ("fnMode=%d, paramSize=%d, param=%ld\n", fnMode,
        pDapFnInfo->dapSizeOfParam, ucontrol->value.integer.value[0]);

    if (pSndkcontrolNew)
        index = pSndkcontrolNew->index;

    if (dap_check_param[pDapFnInfo->dapFnMode].func != NULL && index == 0)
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

    dapSizeOfParam = pDapFnInfo->dapSizeOfParam - DAP_PARAM_MAX_SIZE * index;
    if (dapSizeOfParam >= DAP_PARAM_MAX_SIZE)
        dapSizeOfParam = DAP_PARAM_MAX_SIZE;

    info ("index=%d, fnMode=%d, paramSize=(%d/%d), param=0x%lx\n", index, fnMode,
        dapSizeOfParam, pDapFnInfo->dapSizeOfParam, ucontrol->value.integer.value[0]);

    /* copy params to ddr */
    {
        void *params_at_ddr;
        void *alsa_param;

        params_at_ddr = AUDIO_GetDAPParamAddr (fnMode);
        if (params_at_ddr == NULL)
        {
            error ("AUDIO_SetDAPFunction () err\n");
            return -1;
        }

        params_at_ddr += DAP_PARAM_MAX_SIZE * index;
        alsa_param = &(ucontrol->value.integer.value[0]);

        _64bit_to_32bit (alsa_param, (int *) params_at_ddr, dapSizeOfParam / sizeof (uint32_t));
    }

    /* send IMC to DAP */
    if (index == 0)
    {
        extern int AUDIO_SetDAPFunction (enum LX_AUD_MASTER_DAP_FN fnMode, void *param,
            unsigned int size);

        retVal = AUDIO_SetDAPFunction (fnMode, NULL, 0);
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

static int _dap_status_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    SINT32 retVal = RET_OK;

    ucontrol->value.integer.value[0] = _gMasterInfo.processingStatus.stPostProcMode;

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

    _gMasterInfo.processingStatus.stPostProcMode = ucontrol->value.integer.value[0];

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

static int _dap_virtualizer_mode_get (struct snd_kcontrol *kcontrol,
    struct snd_ctl_elem_value *ucontrol)
{
    SINT32 retVal = RET_OK;

    ucontrol->value.integer.value[0] = _gMasterInfo.dapVirtualizerMode;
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

static struct snd_kcontrol_new dap_controls[] = {
    /* *INDENT-OFF* */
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
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DAP_DIALOGUEENHANCER,
        .info = _dap_param_info,
        .get = _dap_param_get,
        .put = _dap_param_put,
        .private_value = LX_AUD_MASTER_DAP_FN_DIALOG_ENHANCER,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DAP_VOLUMELEVELER,
        .info = _dap_param_info,
        .get = _dap_param_get,
        .put = _dap_param_put,
        .private_value = LX_AUD_MASTER_DAP_FN_VOLUME_LEVELER,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DAP_VOLUMEMODELER,
        .info = _dap_param_info,
        .get = _dap_param_get,
        .put = _dap_param_put,
        .private_value = LX_AUD_MASTER_DAP_FN_VOLUME_MODELER,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DAP_VOLUMEMAXIMIZER,
        .info = _dap_param_info,
        .get = _dap_param_get,
        .put = _dap_param_put,
        .private_value = LX_AUD_MASTER_DAP_FN_VOLUME_MAXIMIZER,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DAP_OPTIMIZER,
        .index = 0,
        .info = _dap_param_info,
        .get = _dap_param_get,
        .put = _dap_param_put,
        .private_value = LX_AUD_MASTER_DAP_FN_AUDIO_OPTIMIZER,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DAP_OPTIMIZER,
        .index = 1,
        .info = _dap_param_info,
        .get = _dap_param_get,
        .put = _dap_param_put,
        .private_value = LX_AUD_MASTER_DAP_FN_AUDIO_OPTIMIZER,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DAP_PROCESSOPTIMIZER,
        .index = 0,
        .info = _dap_param_info,
        .get = _dap_param_get,
        .put = _dap_param_put,
        .private_value = LX_AUD_MASTER_DAP_FN_PROCESS_OPTIMIZER,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DAP_PROCESSOPTIMIZER,
        .index = 1,
        .info = _dap_param_info,
        .get = _dap_param_get,
        .put = _dap_param_put,
        .private_value = LX_AUD_MASTER_DAP_FN_PROCESS_OPTIMIZER,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DAP_SURROUNDDECODER,
        .info = _dap_param_info,
        .get = _dap_param_get,
        .put = _dap_param_put,
        .private_value = LX_AUD_MASTER_DAP_FN_SURROUND_DECODER,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DAP_SURROUNDCOMPRESSOR,
        .info = _dap_param_info,
        .get = _dap_param_get,
        .put = _dap_param_put,
        .private_value = LX_AUD_MASTER_DAP_FN_SURROUND_COMPRESSOR,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DAP_VIRTUALIZERSPEAKERANGLE,
        .info = _dap_param_info,
        .get = _dap_param_get,
        .put = _dap_param_put,
        .private_value = LX_AUD_MASTER_DAP_FN_SPEAKER_VIRTUALIZER,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DAP_INTELLIGENCEEQ,
        .info = _dap_param_info,
        .get = _dap_param_get,
        .put = _dap_param_put,
        .private_value = LX_AUD_MASTER_DAP_FN_INTELLIGENT_EQUALIZER,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DAP_MEIDAINTELLIGENCE,
        .info = _dap_param_info,
        .get = _dap_param_get,
        .put = _dap_param_put,
        .private_value = LX_AUD_MASTER_DAP_FN_MEDIA_INTELLIGENCE,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DAP_GRAPHICALEQ,
        .info = _dap_param_info,
        .get = _dap_param_get,
        .put = _dap_param_put,
        .private_value = LX_AUD_MASTER_DAP_FN_GRAPHIC_EQUALIZER,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DAP_PERCEPTUALHEIGHTFILTER,
        .info = _dap_param_info,
        .get = _dap_param_get,
        .put = _dap_param_put,
        .private_value = LX_AUD_MASTER_DAP_FN_PERCEPTUAL_HEIGHT_FILTER,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DAP_BASSENHANCER,
        .info = _dap_param_info,
        .get = _dap_param_get,
        .put = _dap_param_put,
        .private_value = LX_AUD_MASTER_DAP_FN_BASS_ENHANCER,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DAP_BASSEXTRACTION,
        .info = _dap_param_info,
        .get = _dap_param_get,
        .put = _dap_param_put,
        .private_value = LX_AUD_MASTER_DAP_FN_BASS_EXTRACTION,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DAP_VIRTUALBASS,
        .info = _dap_param_info,
        .get = _dap_param_get,
        .put = _dap_param_put,
        .private_value = LX_AUD_MASTER_DAP_FN_VIRTUAL_BASS,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = LGSE_DAP_REGULATOR,
        .info = _dap_param_info,
        .get = _dap_param_get,
        .put = _dap_param_put,
        .private_value = LX_AUD_MASTER_DAP_FN_AUDIO_REGULATOR,
    },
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
    int spkConnected = 0;

    if (sndout_output_connected_any (COMMON_SPK))
        spkConnected = 1;
    else
        spkConnected = 0;

    seq_printf (m, "version=linuxtv-ext-header ver.%d.%d.%d (submissions/%d)\n",
        LINUXTV_EXT_VER_MAJOR, LINUXTV_EXT_VER_MINOR, LINUXTV_EXT_VER_PATCH,
        LINUXTV_EXT_VER_SUBMISSION);
    seq_printf (m, "[LGSE_SPK]\n");
    seq_printf (m, "seMode=%s\n", _get_se_mode_name (_gLgseMode[LX_AUD_MASTER_SE_PARAM_0]));
    seq_printf (m, "lgseModeFlag=0x%08X\n", _gMasterInfo.seModeParam[LX_AUD_MASTER_SE_PARAM_0][0]);
    seq_printf (m, "connected=%d\n", spkConnected);
    seq_printf (m, "[LGSE_SPK_BTSUR]\n");
    seq_printf (m, "seMode=%s\n", _get_se_mode_name (_gLgseMode[LX_AUD_MASTER_SE_PARAM_1]));
    seq_printf (m, "lgseModeFlag=0x%08X\n", _gMasterInfo.seModeParam[LX_AUD_MASTER_SE_PARAM_1][0]);
    seq_printf (m, "connected=%d\n", !spkConnected);
    seq_printf (m, "[LGSE_BT_BTSUR]\n");
    seq_printf (m, "seMode=%s\n", _get_se_mode_name (_gLgseMode[LX_AUD_MASTER_SE_PARAM_2]));
    seq_printf (m, "lgseModeFlag=0x%08X\n", _gMasterInfo.seModeParam[LX_AUD_MASTER_SE_PARAM_2][0]);
    seq_printf (m, "connected=%d\n", !spkConnected);
    seq_printf (m, "[Misc]\n");
    seq_printf (m, "seDownmix=%d\n", gLgseDownmix);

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

    ret = snd_soc_add_card_controls (card, vx_controls, ARRAY_SIZE (vx_controls));
    if (ret != RET_OK)
    {
        error ("add se control is failed (ret %d)\n", ret);
        return ret;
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
