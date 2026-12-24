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



/** @file	audio_kdrv_master.c
 *
 *  main driver implementation for  audio master device.
 *  audio master device will teach you how to make device driver with new platform.
 *
 *  author	wonchang.shin (wonchang.shin@lge.com)
 *  version	0.1
 *  date		2012.04.25
 *  note		Additional information.
 *
 *  @addtogroup lg1150_audio
 *	@{
 */

#include <linux/mutex.h>

#include "audio_imc_func.h"
#include "audio_drv_master.h"
#include "audio_drv_decoder.h"
#include "audio_drv_renderer.h"
#include "audio_drv_hal_mixedIP.h"
#include "audio_drv_hal.h"

#include "log.h"

#define se_trace(fmt,args...)	logm_trace(aud_master,fmt,##args)
#define se_debug(fmt,args...)	logm_debug(aud_master,fmt,##args)
#define se_info(fmt,args...)	logm_info(aud_master,fmt,##args)
#define se_noti(fmt,args...)	logm_noti(aud_master,fmt,##args)
#define se_error(fmt,args...)	logm_error(aud_master,fmt,##args)

extern AUD_MASTER_INFO_T _gMasterInfo;
extern UINT32 g_DuringReset;
extern LX_AUD_KDRV_T g_AudKdrv;
extern ADEC_MODULE_ID gModSE;
extern ADEC_MODULE_ID gModBTSE;
extern ADEC_MODULE_ID gModDap;
extern AUD_SE_CONFIG gAudSeConfig;
extern ADEC_MODULE_ID gModAISE;

struct SE_FN_INFO
{
    LGSEFN_MODE_T seFnMode;
    UINT32 seInitParamSize;
    UINT32 seVarParamSize;

    struct
    {
        void *init_param;
        void *var_param;
    } param_set[LX_AUD_MASTER_SE_PARAM_MAX];
};

struct SE_FN_INFO g_SeFnInfo[LX_AUD_MASTER_SE_FN_MAX] = {
    /* *INDENT-OFF* */
    [LX_AUD_MASTER_SE_FN_000]   = { LGSEFN000  , LGSEFN000_SIZEOF_INIT  , LGSEFN000_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_000_1] = { LGSEFN000_1, LGSEFN000_1_SIZEOF_INIT, LGSEFN000_1_SIZEOF_VAR, },
    [LX_AUD_MASTER_SE_FN_001]   = { LGSEFN001  , LGSEFN001_SIZEOF_INIT  , LGSEFN001_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_001_1] = { LGSEFN001_1, LGSEFN001_1_SIZEOF_INIT, LGSEFN001_1_SIZEOF_VAR, },
    [LX_AUD_MASTER_SE_FN_002]   = { LGSEFN002  , LGSEFN002_SIZEOF_INIT  , LGSEFN002_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_002_1] = { LGSEFN002_1, LGSEFN002_1_SIZEOF_INIT, LGSEFN002_1_SIZEOF_VAR, },
    [LX_AUD_MASTER_SE_FN_003]   = { LGSEFN003  , LGSEFN003_SIZEOF_INIT  , LGSEFN003_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_004]   = { LGSEFN004  , LGSEFN004_SIZEOF_INIT  , LGSEFN004_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_004_1] = { LGSEFN004_1, LGSEFN004_1_SIZEOF_INIT, LGSEFN004_1_SIZEOF_VAR, },
    [LX_AUD_MASTER_SE_FN_005]   = { LGSEFN005  , LGSEFN005_SIZEOF_INIT  , LGSEFN005_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_006]   = { LGSEFN006  , LGSEFN006_SIZEOF_INIT  , LGSEFN006_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_007]   = { LGSEFN007  , LGSEFN007_SIZEOF_INIT  , LGSEFN007_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_008]   = { LGSEFN008  , LGSEFN008_SIZEOF_INIT  , LGSEFN008_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_008_1] = { LGSEFN008_1, LGSEFN008_1_SIZEOF_INIT, LGSEFN008_1_SIZEOF_VAR, },
    [LX_AUD_MASTER_SE_FN_009]   = { LGSEFN009  , LGSEFN009_SIZEOF_INIT  , LGSEFN009_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_010]   = { LGSEFN010  , LGSEFN010_SIZEOF_INIT  , LGSEFN010_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_011]   = { LGSEFN011  , LGSEFN011_SIZEOF_INIT  , LGSEFN011_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_012]   = { LGSEFN012  , LGSEFN012_SIZEOF_INIT  , LGSEFN012_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_013]   = { LGSEFN013  , LGSEFN013_SIZEOF_INIT  , LGSEFN013_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_014]   = { LGSEFN014  , LGSEFN014_SIZEOF_INIT  , LGSEFN014_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_015]   = { LGSEFN015  , LGSEFN015_SIZEOF_INIT  , LGSEFN015_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_016]   = { LGSEFN016  , LGSEFN016_SIZEOF_INIT  , LGSEFN016_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_017]   = { LGSEFN017  , LGSEFN017_SIZEOF_INIT  , LGSEFN017_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_017_1] = { LGSEFN017_1, LGSEFN017_SIZEOF_INIT  , LGSEFN017_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_017_2] = { LGSEFN017_2, LGSEFN017_2_SIZEOF_INIT, LGSEFN017_2_SIZEOF_VAR, },
    [LX_AUD_MASTER_SE_FN_017_3] = { LGSEFN017_3, LGSEFN017_3_SIZEOF_INIT, LGSEFN017_3_SIZEOF_VAR, },
    [LX_AUD_MASTER_SE_FN_018]   = { LGSEFN018  , LGSEFN018_SIZEOF_INIT  , LGSEFN018_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_019]   = { LGSEFN019  , LGSEFN019_SIZEOF_INIT  , LGSEFN019_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_019_1] = { LGSEFN019_1, LGSEFN019_1_SIZEOF_INIT, LGSEFN019_1_SIZEOF_VAR, },
    [LX_AUD_MASTER_SE_FN_020]   = { LGSEFN020  , LGSEFN020_SIZEOF_INIT  , LGSEFN020_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_021]   = { LGSEFN021  , LGSEFN021_SIZEOF_INIT  , LGSEFN021_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_022]   = { LGSEFN022  , LGSEFN022_SIZEOF_INIT  , LGSEFN022_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_022_1] = { LGSEFN022_1, LGSEFN022_1_SIZEOF_INIT, LGSEFN022_1_SIZEOF_VAR, },
    [LX_AUD_MASTER_SE_FN_022_2] = { LGSEFN022_2, LGSEFN022_2_SIZEOF_INIT, LGSEFN022_2_SIZEOF_VAR, },
    [LX_AUD_MASTER_SE_FN_023]   = { LGSEFN023  , LGSEFN023_SIZEOF_INIT  , LGSEFN023_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_024]   = { LGSEFN024  , LGSEFN024_SIZEOF_INIT  , LGSEFN024_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_025]   = { LGSEFN025  , LGSEFN025_SIZEOF_INIT  , LGSEFN025_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_026]   = { LGSEFN026  , LGSEFN026_SIZEOF_INIT  , LGSEFN026_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_027]   = { LGSEFN027  , LGSEFN027_SIZEOF_INIT  , LGSEFN027_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_028]   = { LGSEFN028  , LGSEFN028_SIZEOF_INIT  , LGSEFN028_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_029]   = { LGSEFN029  , LGSEFN029_SIZEOF_INIT  , LGSEFN029_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_030]   = { LGSEFN030  , LGSEFN030_SIZEOF_INIT  , LGSEFN030_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_030_1] = { LGSEFN030_1, LGSEFN030_1_SIZEOF_INIT, LGSEFN030_1_SIZEOF_VAR, },
    [LX_AUD_MASTER_SE_FN_031]   = { LGSEFN031  , LGSEFN031_SIZEOF_INIT  , LGSEFN031_SIZEOF_VAR  , },
    [LX_AUD_MASTER_SE_FN_032]   = { LGSEFN032  , LGSEFN032_SIZEOF_INIT  , LGSEFN032_SIZEOF_VAR  , },
    /* *INDENT-ON* */
};

static struct SE_FN_INFO *_AUDIO_GetSeFnInfo (LX_AUD_MASTER_SE_FN_T seFnMode)
{
    if (seFnMode >= LX_AUD_MASTER_SE_FN_MAX)
    {
        se_error ("out of index: %d (0 ~ %d)\n", seFnMode, LX_AUD_MASTER_SE_FN_MAX);

        return NULL;
    }

    return &(g_SeFnInfo[seFnMode]);
}

int AUDIO_SE_GetParamSize (LX_AUD_MASTER_SE_FN_T seFnMode, LX_AUD_MASTER_SE_DATA_T dataOption)
{
    struct SE_FN_INFO *pSeFnInfo = _AUDIO_GetSeFnInfo (seFnMode);
    int param_length = 0;

    if (pSeFnInfo == NULL)
    {
        return -1;
    }

    if (dataOption == LX_AUD_MASTER_SE_DATA_INIT_ONLY)
        param_length = pSeFnInfo->seInitParamSize;
    else if (dataOption == LX_AUD_MASTER_SE_DATA_VARIABLES)
        param_length = pSeFnInfo->seVarParamSize;
    else
        param_length = pSeFnInfo->seInitParamSize + pSeFnInfo->seVarParamSize;

    return param_length * 4;
}

LGSEFN_MODE_T AUDIO_GetSeFnMode (LX_AUD_MASTER_SE_FN_T seFnMode)
{
    LGSEFN_MODE_T adecSeFnMode;

    if (seFnMode == LX_AUD_MASTER_SE_MAIN)
        adecSeFnMode = LGSEFN_MAIN;
    else if (seFnMode == LX_AUD_MASTER_SE_FN_UPDATE_PARAM)
        adecSeFnMode = LGSEFN_UPDATE_ALL;
    else
    {
        if (seFnMode >= LX_AUD_MASTER_SE_FN_MAX)
            adecSeFnMode = LGSEFN_MAX;
        else
        {
            struct SE_FN_INFO *pSeFnInfo = &(g_SeFnInfo[seFnMode]);

            adecSeFnMode = pSeFnInfo->seFnMode;
        }
    }

    return adecSeFnMode;
}

int AUDIO_SE_GetSEFunctionOut (LX_AUD_MASTER_SE_ID_T seID, LX_AUD_MASTER_SE_PARAM_T paramIndex,
    LX_AUD_MASTER_SE_FN_T seFnMode, void *param, unsigned int param_length)
{
    ADEC_MODULE_ID audioModule;
    struct aud_se_param *cmd_param = NULL;
    unsigned int cmd_length = 0;

    if (paramIndex >= LX_AUD_MASTER_SE_PARAM_MAX)
    {
        se_error ("out of i ndex: %d (0 ~ %d)\n", paramIndex, LX_AUD_MASTER_SE_PARAM_MAX);
        return RET_INVALID_PARAMS;
    }

    if (seFnMode >= LX_AUD_MASTER_SE_FN_MAX)
    {
        se_error ("out of index: %d (0 ~ %d)\n", seFnMode, LX_AUD_MASTER_SE_FN_MAX);
        return RET_INVALID_PARAMS;
    }

    if (param == NULL)
    {
        se_error ("param is NULL\n");
        return RET_ERROR;
    }

    if (seID == LX_AUD_MASTER_SE_ID_0)
        audioModule = gModSE;
    else if (seID == LX_AUD_MASTER_SE_ID_1)
        audioModule = gModBTSE;
    else
    {
        se_error ("seID(%d) is bigger than SE_ID_MAX(%d)!!!\n", seID, LX_AUD_MASTER_SE_ID_MAX);
        return RET_ERROR;
    }

    cmd_length = sizeof (struct aud_se_param) + param_length;
    cmd_param = kzalloc (cmd_length, GFP_KERNEL);

    if (cmd_param == NULL)
    {
        se_error ("can't alloc memory %d\n", cmd_length);
        return RET_OUT_OF_MEMORY;
    }

    cmd_param->fnnum = AUDIO_GetSeFnMode (seFnMode);
    cmd_param->type = 3;
    cmd_param->param_size = param_length;

    AUDIO_IMC_SendCmdParamReturn (AUD_SE_CMD_GET_PARAM, audioModule, cmd_length, cmd_param, NULL,
        true);

    memcpy (param, cmd_param->param, param_length);

    kfree (cmd_param);

    return RET_OK;
}

int AUDIO_SE_UpdateParam (LX_AUD_MASTER_SE_PARAM_T paramIndex, LX_AUD_MASTER_SE_FN_T seFnMode,
    LX_AUD_MASTER_SE_DATA_T dataOption, void *param, unsigned int param_length, unsigned int offset)
{
    struct SE_FN_INFO *pSeFnInfo = _AUDIO_GetSeFnInfo (seFnMode);

    if (pSeFnInfo == NULL)
    {
        return -EINVAL;
    }

    se_info ("paramIndex=%d, fnMode=%d, dataOption=%d, param=%p, param_length=%u, offset=%u\n",
        paramIndex, pSeFnInfo->seFnMode, dataOption, param, param_length, offset);

    if (dataOption == LX_AUD_MASTER_SE_DATA_INIT_ONLY)
    {
        unsigned int param_size = pSeFnInfo->seInitParamSize * 4;
        if (pSeFnInfo->seInitParamSize == 0 || offset + param_length > param_size)
        {
            se_error ("paramter error: offset=%d, param_length=%d, seInitParamSize=%d\n",
                offset, param_length, param_size);
            return -EINVAL;
        }

        // alloc memory
        if (pSeFnInfo->param_set[paramIndex].init_param == NULL && pSeFnInfo->seInitParamSize)
        {
            pSeFnInfo->param_set[paramIndex].init_param = kzalloc (param_size, GFP_KERNEL);
            if (pSeFnInfo->param_set[paramIndex].init_param == NULL)
            {
                se_error ("can't alloc memory %d\n", param_size);
                return -ENOMEM;
            }
        }

        if (pSeFnInfo->param_set[paramIndex].init_param)
        {
            memcpy (pSeFnInfo->param_set[paramIndex].init_param + offset, param, param_length);
        }
    }
    else if (dataOption == LX_AUD_MASTER_SE_DATA_VARIABLES)
    {
        unsigned int param_size = pSeFnInfo->seVarParamSize * 4;

        if (pSeFnInfo->seVarParamSize == 0 || offset + param_length > param_size)
        {
            se_error ("paramter error: offset=%d, param_length=%d, seVarParamSize=%d\n",
                offset, param_length, pSeFnInfo->seVarParamSize * 4);
            return -EINVAL;
        }

        if (pSeFnInfo->param_set[paramIndex].var_param == NULL && pSeFnInfo->seVarParamSize)
        {
            pSeFnInfo->param_set[paramIndex].var_param = kzalloc (param_size, GFP_KERNEL);
            if (pSeFnInfo->param_set[paramIndex].var_param == NULL)
            {
                se_error ("can't alloc memory %d\n", param_size);
                return -ENOMEM;
            }
        }

        if (pSeFnInfo->param_set[paramIndex].var_param)
        {
            memcpy (pSeFnInfo->param_set[paramIndex].var_param + offset, param, param_length);
        }
    }
    else
    {
        if (offset)
        {
            se_error ("offset error\n");
            return -EINVAL;
        }

        if (pSeFnInfo->seInitParamSize)
        {
            unsigned int param_size = pSeFnInfo->seInitParamSize * 4;

            if (pSeFnInfo->param_set[paramIndex].init_param == NULL)
            {
                pSeFnInfo->param_set[paramIndex].init_param = kzalloc (param_size, GFP_KERNEL);
                if (pSeFnInfo->param_set[paramIndex].init_param == NULL)
                {
                    se_error ("can't alloc memory %d\n", param_size);
                    return -ENOMEM;
                }
            }

            if (pSeFnInfo->param_set[paramIndex].init_param)
            {
                memcpy (pSeFnInfo->param_set[paramIndex].init_param, param, param_size);
            }
        }

        if (pSeFnInfo->seVarParamSize)
        {
            unsigned int param_size = pSeFnInfo->seVarParamSize * 4;
            unsigned int param_offset = pSeFnInfo->seInitParamSize * 4;

            if (pSeFnInfo->param_set[paramIndex].var_param == NULL)
            {
                pSeFnInfo->param_set[paramIndex].var_param = kzalloc (param_size, GFP_KERNEL);

                if (pSeFnInfo->param_set[paramIndex].var_param == NULL)
                {
                    se_error ("can't alloc memory %d\n", param_size);
                    return -ENOMEM;
                }
            }

            if (pSeFnInfo->param_set[paramIndex].var_param)
            {
                memcpy (pSeFnInfo->param_set[paramIndex].var_param, param + param_offset,
                    param_size);
            }
        }
    }

    return RET_OK;
}

int AUDIO_SE_GetParam (LX_AUD_MASTER_SE_PARAM_T paramIndex, LX_AUD_MASTER_SE_FN_T seFnMode,
    LX_AUD_MASTER_SE_DATA_T dataOption, void *param, unsigned int param_length)
{
    struct SE_FN_INFO *pSeFnInfo = _AUDIO_GetSeFnInfo (seFnMode);
    unsigned int offset = 0;
    unsigned int param_size = 0;

    if (pSeFnInfo == NULL)
    {
        return RET_ERROR;
    }

    if (param == NULL)
    {
        se_error ("param is NULL\n");
        return RET_ERROR;
    }

    se_info ("paramIndex=%d, seFnMode=%d, fnMode=%d, dataOption=%d, param=%p, param_length=%u\n",
        paramIndex, seFnMode, pSeFnInfo->seFnMode, dataOption, param, param_length);

    if (dataOption == LX_AUD_MASTER_SE_DATA_INIT_ONLY || dataOption == LX_AUD_MASTER_SE_DATA_ALL)
    {
        if (pSeFnInfo->param_set[paramIndex].init_param != NULL && pSeFnInfo->seInitParamSize)
        {
            param_size = pSeFnInfo->seInitParamSize * 4;

            if (param_length + offset > param_size)
            {
                se_error ("param_length error: %d, %d\n", param_length, param_size);
                return RET_ERROR;
            }

            memcpy (param + offset, pSeFnInfo->param_set[paramIndex].init_param, param_size);
            offset += param_size;
        }
    }

    if (dataOption == LX_AUD_MASTER_SE_DATA_VARIABLES || dataOption == LX_AUD_MASTER_SE_DATA_ALL)
    {
        if (pSeFnInfo->param_set[paramIndex].var_param != NULL && pSeFnInfo->seVarParamSize)
        {
            param_size = pSeFnInfo->seVarParamSize * 4;

            if (param_length + offset > param_size)
            {
                se_error ("param_length error: %d, %d\n", param_length, param_size);
                return RET_ERROR;
            }

            memcpy (param + offset, pSeFnInfo->param_set[paramIndex].var_param, param_length);
            offset += param_size;
        }
    }

    return RET_OK;
}

int AUDIO_SE_SendCommand (LX_AUD_MASTER_SE_PARAM_T paramIndex, LX_AUD_MASTER_SE_FN_T seFnMode,
    LX_AUD_MASTER_SE_DATA_T dataOption, ADEC_MODULE_ID module_id)
{
    struct aud_se_param *setParam = NULL;
    unsigned int cmd_length = 0;
    unsigned int param_length;
    int ret = 0;

    param_length = AUDIO_SE_GetParamSize (seFnMode, dataOption);
    cmd_length = sizeof (struct aud_se_param) + param_length;

    setParam = kzalloc (cmd_length, GFP_KERNEL);
    if (setParam)
    {
        ret = AUDIO_SE_GetParam (paramIndex, seFnMode, dataOption, setParam->param, param_length);
        if (ret == 0)
        {
            // convert from LX_AUD_MASTER_SE_FN_T to LGSEFN_MODE_T
            setParam->fnnum = AUDIO_GetSeFnMode (seFnMode);
            setParam->type = dataOption;
            setParam->param_size = param_length;

            ret = AUDIO_IMC_SendCmdParam (AUD_SE_CMD_SET_PARAM, module_id, cmd_length, setParam);
            if (ret != RET_OK)
                se_error ("send cmd err\n");
        }

        kfree (setParam);
    }
    else
    {
        se_error ("no memory. %d\n", cmd_length);
        return -ENOMEM;
    }

    return ret;
}

void AUDIO_SetSEFunctionAll (LX_AUD_MASTER_SE_ID_T seID, LX_AUD_MASTER_SE_PARAM_T paramIndex)
{
    ADEC_MODULE_ID audioModule;
    int i;

    if (seID == LX_AUD_MASTER_SE_ID_0)
        audioModule = gModSE;
    else if (seID == LX_AUD_MASTER_SE_ID_1)
        audioModule = gModBTSE;
    else
    {
        se_error ("seID(%d) is bigger than SE_ID_MAX(%d)!!!\n", seID, LX_AUD_MASTER_SE_ID_MAX);
        return;
    }

    if (paramIndex >= LX_AUD_MASTER_SE_PARAM_MAX)
    {
        se_error ("out of i ndex: %d (0 ~ %d)\n", paramIndex, LX_AUD_MASTER_SE_PARAM_MAX);
        return;
    }

    for (i = 0; i < LX_AUD_MASTER_SE_FN_MAX; i++)
    {
        struct SE_FN_INFO *pSeFnInfo = &(g_SeFnInfo[i]);

        if (pSeFnInfo->seFnMode != LGSEFN030 && pSeFnInfo->seFnMode != LGSEFN030_1 &&
            paramIndex == _gMasterInfo.seParamIndex[seID])
        {
            if (pSeFnInfo->param_set[paramIndex].init_param)
            {
                AUDIO_SE_SendCommand (paramIndex, i, LX_AUD_MASTER_SE_DATA_INIT_ONLY, audioModule);
            }
            if (pSeFnInfo->param_set[paramIndex].var_param)
            {
                AUDIO_SE_SendCommand (paramIndex, i, LX_AUD_MASTER_SE_DATA_VARIABLES, audioModule);
            }
        }

        if (paramIndex == 0 && seID == LX_AUD_MASTER_SE_ID_0)
        {
            //AI sound module of LGSE ver 7.1
            if (pSeFnInfo->seFnMode == LGSEFN031 || pSeFnInfo->seFnMode == LGSEFN032)
            {
                if (pSeFnInfo->param_set[paramIndex].init_param)
                {
                    AUDIO_SE_SendCommand (paramIndex, i, LX_AUD_MASTER_SE_DATA_INIT_ONLY, gModAISE);
                }
                if (pSeFnInfo->param_set[paramIndex].var_param)
                {
                    AUDIO_SE_SendCommand (paramIndex, i, LX_AUD_MASTER_SE_DATA_VARIABLES, gModAISE);
                }
            }
        }
    }
}

static void _AUDIO_SetSEFunction_Set (LX_AUD_MASTER_SE_ID_T seID, AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_PARAM_SE_FN_T * pSeFnParam)
{
    SeCmdSetMode setSeMode;
    ADEC_MODULE_ID audioModule;

    if (seID == LX_AUD_MASTER_SE_ID_0)
        audioModule = gModSE;
    else if (seID == LX_AUD_MASTER_SE_ID_1)
        audioModule = gModBTSE;
    else
    {
        se_error ("seID(%d) is bigger than SE_ID_MAX(%d)!!!\n", seID, LX_AUD_MASTER_SE_ID_MAX);
        return;
    }

    //Set SE Function Mode.
#ifdef CONFIG_COMPAT
    if (is_compat_task ())
    {
        unsigned long ret;

        ret = 0;
        ret |=
            copy_from_user ((void *) &setSeMode.Mode,
            (void __user *) &(((UINT32 *) compat_ptr (pSeFnParam->compat_ui32Param))[0]),
            sizeof (UINT32));
        ret |=
            copy_from_user ((void *) &setSeMode.DeqMode,
            (void __user *) &(((UINT32 *) compat_ptr (pSeFnParam->compat_ui32Param))[1]),
            sizeof (UINT32));
        ret |=
            copy_from_user ((void *) &setSeMode.PeqMode,
            (void __user *) &(((UINT32 *) compat_ptr (pSeFnParam->compat_ui32Param))[2]),
            sizeof (UINT32));
        if (ret)
            se_error ("Oops\n");
    }
    else
#endif
    {
        get_user (setSeMode.Mode, &pSeFnParam->ui32Param[0]);
        get_user (setSeMode.DeqMode, &pSeFnParam->ui32Param[1]);
        get_user (setSeMode.PeqMode, &pSeFnParam->ui32Param[2]);
    }

    if (pSeFnParam->index == _gMasterInfo.seParamIndex[seID])
        AUDIO_IMC_SendCmdParam (SE_CMD_SET_MODE, audioModule, sizeof (SeCmdSetMode), &setSeMode);

    memcpy (&(pMasterInfo->seModeParam[pSeFnParam->index]), &setSeMode, sizeof (SeCmdSetMode));

    AUD_KDRV_SE ("SE mode : %x, Deq : %x, Peq : %x.\n", setSeMode.Mode, setSeMode.DeqMode,
        setSeMode.PeqMode);

    return;
}

/**
 * Sets a Sound Engine(SE) Function mode and paramters.
 * The Function mode and each paramter size is defined.
 * @see
*/
SINT32 AUDIO_SetSEFunction (LX_AUD_MASTER_SE_ID_T seID, LX_AUD_MASTER_PARAM_SE_FN_T * pSeFnParam)
{
    UINT32 seParamSize = 0;
    ADEC_MODULE_ID audioModule;

    //Sanity check
    if ((pSeFnParam->ui32Param == NULL) || (pSeFnParam->ui32NoParam == 0)
        || (pSeFnParam->ui32NoParam >= 1024))
    {
        AUD_KDRV_ERROR ("pParams = %p, noParam = %d.\n", pSeFnParam->ui32Param,
            pSeFnParam->ui32NoParam);
        return RET_ERROR;
    }

    if (pSeFnParam->index >= LX_AUD_MASTER_SE_PARAM_MAX)
    {
        AUD_KDRV_ERROR ("index(%d) is bigger than SE_PARAM_MAX(%d)!!!\n", pSeFnParam->index,
            LX_AUD_MASTER_SE_PARAM_MAX);
        return RET_ERROR;
    }

    if (seID == LX_AUD_MASTER_SE_ID_0)
        audioModule = gModSE;
    else if (seID == LX_AUD_MASTER_SE_ID_1)
        audioModule = gModBTSE;
    else
    {
        se_error ("seID(%d) is bigger than SE_ID_MAX(%d)!!!\n", seID, LX_AUD_MASTER_SE_ID_MAX);
        return RET_ERROR;
    }

    /* Set a SE function mode */
    if (pSeFnParam->fnMode == LX_AUD_MASTER_SE_FN_SET)
    {
        _AUDIO_SetSEFunction_Set (seID, &_gMasterInfo, pSeFnParam);
        return RET_OK;
    }

    if (pSeFnParam->fnMode == LX_AUD_MASTER_SE_MAIN)
    {
        // not used function

        return RET_ERROR;
    }
    else if (pSeFnParam->fnMode == LX_AUD_MASTER_SE_FN_UPDATE_PARAM)
    {
        AUDIO_SetSEFunctionAll (seID, pSeFnParam->index);
        return RET_OK;
    }
    else
    {
        if (pSeFnParam->fnMode >= LX_AUD_MASTER_SE_FN_MAX)
        {
            AUD_KDRV_ERROR ("Function Mode Error!!!(%d)\n", pSeFnParam->fnMode);
            return RET_ERROR;
        }

        seParamSize = AUDIO_SE_GetParamSize (pSeFnParam->fnMode, pSeFnParam->dataOption);
    }

    AUD_KDRV_SE ("size = %d\n", seParamSize);

    //Copy Sound Engine(SE)  parameters
    if (seParamSize != 0)
    {
        void *param = kzalloc (seParamSize, GFP_KERNEL);
        if (param == NULL)
        {
            se_error ("alloc failed\n");
            return -ENOMEM;
        }

#ifdef CONFIG_COMPAT
        if (is_compat_task ())
        {
            if (copy_from_user (param, compat_ptr (pSeFnParam->compat_ui32Param), seParamSize))
            {
                AUD_KDRV_ERROR ("copy_from_user error!!!\n");
                kfree (param);
                return RET_ERROR;
            }
        }
        else
#endif
        {
            if (copy_from_user (param, pSeFnParam->ui32Param, seParamSize))
            {
                AUD_KDRV_ERROR ("copy_from_user error!!!\n");
                kfree (param);
                return RET_ERROR;
            }
        }

        AUDIO_SE_UpdateParam (pSeFnParam->index, pSeFnParam->fnMode, pSeFnParam->dataOption, param,
            seParamSize, 0);
        kfree (param);
    }

    if (pSeFnParam->fnMode == LX_AUD_MASTER_SE_FN_031
        || pSeFnParam->fnMode == LX_AUD_MASTER_SE_FN_032)
    {
        AUDIO_SE_SendCommand (pSeFnParam->index, pSeFnParam->fnMode, pSeFnParam->dataOption,
            gModAISE);
    }
    // FN_030, FN_030_1 is for AISE.
    else if ((pSeFnParam->fnMode != LX_AUD_MASTER_SE_FN_030
            && pSeFnParam->fnMode != LX_AUD_MASTER_SE_FN_030_1)
        && pSeFnParam->index == _gMasterInfo.seParamIndex[seID])
    {
        AUDIO_SE_SendCommand (pSeFnParam->index, pSeFnParam->fnMode, pSeFnParam->dataOption,
            audioModule);
    }

    AUD_KDRV_SE ("index = %d FN_MODE_FN%03d data option = %d param size = %d.\n",
        pSeFnParam->index, pSeFnParam->fnMode, pSeFnParam->dataOption, seParamSize);
    return RET_OK;
}

/**
 * Gets a Sound Engine(SE) Function mode and paramters.
 * The Function mode and each paramter size is defined.
 * @see
*/
SINT32 AUDIO_GetSEFunction (LX_AUD_MASTER_PARAM_SE_FN_T * pSeFnParam)
{
    UINT32 seParamAddr = 0;
    UINT32 seParamSize = 0;

    UINT32 param[7];

    if (pSeFnParam->index >= LX_AUD_MASTER_SE_PARAM_MAX)
    {
        AUD_KDRV_ERROR ("index(%d) is bigger than SE_PARAM_MAX(%d)!!!\n", pSeFnParam->index,
            LX_AUD_MASTER_SE_PARAM_MAX);
        return RET_ERROR;
    }

    if (pSeFnParam->fnMode == LX_AUD_MASTER_SE_FN_010)
    {
        /* Set a SE parameter address and size */
        if (pSeFnParam->accessMode == LX_AUD_MASTER_SE_ACCESS_READ)
        {
            //Read the sound level for left and right channel
#ifdef CONFIG_COMPAT
            if (is_compat_task ())
            {
                UINT32 buf;
                unsigned long ret = 0;

                buf = AUDIO_ReadReg (LX_AUD_REG_LEVELMO_L);
                ret |=
                    copy_to_user ((void __user *) &(((UINT32 *)
                            compat_ptr (pSeFnParam->compat_ui32Param))[0]), (void *) &buf,
                    sizeof (UINT32));
                buf = AUDIO_ReadReg (LX_AUD_REG_LEVELMO_R);
                ret |=
                    copy_to_user ((void __user *) &(((UINT32 *)
                            compat_ptr (pSeFnParam->compat_ui32Param))[1]), (void *) &buf,
                    sizeof (UINT32));

                if (ret)
                    se_error ("Oops\n");
            }
            else
#endif
            {
                put_user (AUDIO_ReadReg (LX_AUD_REG_LEVELMO_L), &(pSeFnParam->ui32Param[0]));
                put_user (AUDIO_ReadReg (LX_AUD_REG_LEVELMO_R), &(pSeFnParam->ui32Param[1]));
            }
        }
        else
        {
#ifdef CONFIG_COMPAT
            if (is_compat_task ())
            {
                UINT32 buf;
                unsigned long ret = 0;

                buf = 0;
                ret |=
                    copy_to_user ((void __user *) &(((UINT32 *)
                            compat_ptr (pSeFnParam->compat_ui32Param))[0]), (void *) &buf,
                    sizeof (UINT32));
                ret |=
                    copy_to_user ((void __user *) &(((UINT32 *)
                            compat_ptr (pSeFnParam->compat_ui32Param))[1]), (void *) &buf,
                    sizeof (UINT32));
                if (ret)
                    se_error ("Oops\n");
            }
            else
#endif
            {
                put_user (0, &(pSeFnParam->ui32Param[0]));
                put_user (0, &(pSeFnParam->ui32Param[1]));
            }

            AUD_KDRV_ERROR ("FN_FN010 access = %d.\n", pSeFnParam->accessMode);
            return RET_ERROR;
        }
#ifdef ENABLE_SE_PARAM_DEBUG_PRINT
        {
#ifdef CONFIG_COMPAT
            if (is_compat_task ())
            {
                copy_from_user ((void *) &param[0],
                    (void __user *) &(((UINT32 *) compat_ptr (pSeFnParam->compat_ui32Param))[0]),
                    sizeof (UINT32));
                copy_from_user ((void *) &param[1],
                    (void __user *) &(((UINT32 *) compat_ptr (pSeFnParam->compat_ui32Param))[1]),
                    sizeof (UINT32));
            }
            else
#endif
            {
                get_user (param[0], &(pSeFnParam->ui32Param[0]));
                get_user (param[1], &(pSeFnParam->ui32Param[1]));
            }
            AUD_KDRV_DEBUG_TMP ("L(0x%x), R(0x%x)\n", param[0], param[1]);
        }
#endif
    }
    else if (pSeFnParam->fnMode == LX_AUD_MASTER_SE_FN_014)
    {
        seParamAddr = ADDR_OF_LGSEFN014_OUT;
        seParamSize = pSeFnParam->ui32NoParam;

        /* Set a SE parameter address and size */
        if ((pSeFnParam->accessMode == LX_AUD_MASTER_SE_ACCESS_READ)
            && (seParamSize == LGSEFN014_SIZEOF_OUT))
        {
            AUDIO_SE_GetSEFunctionOut (LX_AUD_MASTER_SE_ID_0, pSeFnParam->index, pSeFnParam->fnMode,
                param, sizeof (UINT32) * seParamSize);

#ifdef CONFIG_COMPAT
            if (is_compat_task ())
            {
                if (copy_to_user ((void *) &(((UINT32 *)
                                compat_ptr (pSeFnParam->compat_ui32Param))[0]),
                        (void *) &(param[0]), sizeof (UINT32) * seParamSize))
                {
                    AUD_KDRV_ERROR ("copy_to_user error!!!\n");
                    return RET_ERROR;
                }
            }
            else
#endif
            {
                if (copy_to_user ((void *) &(pSeFnParam->ui32Param[0]), (void *) &(param[0]),
                        sizeof (UINT32) * seParamSize))
                {
                    AUD_KDRV_ERROR ("copy_to_user error!!!\n");
                    return RET_ERROR;
                }
            }
        }
        else
        {
            AUD_KDRV_ERROR ("FN_FN014 access = %d, Out size = %d.\n", pSeFnParam->accessMode,
                seParamSize);
            return RET_ERROR;
        }
#ifdef ENABLE_SE_PARAM_DEBUG_PRINT
        {
            get_user (param[0], &(pSeFnParam->ui32Param[0]));
            get_user (param[1], &(pSeFnParam->ui32Param[1]));
            get_user (param[2], &(pSeFnParam->ui32Param[2]));
            get_user (param[3], &(pSeFnParam->ui32Param[3]));
            get_user (param[4], &(pSeFnParam->ui32Param[4]));
            get_user (param[5], &(pSeFnParam->ui32Param[5]));
            get_user (param[6], &(pSeFnParam->ui32Param[6]));

            AUD_KDRV_DEBUG_TMP
                ("P0(0x%x), P1(0x%x), P2(0x%x), P3(0x%x), P4(0x%x), P5(0x%x), P6(0x%x)\n",
                param[0], param[1], param[2], param[3], param[4], param[5], param[6]);
        }
#endif
    }
    else
    {
        AUD_KDRV_ERROR ("Not supported parameters.\n");
        return RET_ERROR;
    }

    return RET_OK;
}

/**
 * Gets a Sound Engine(SE) Function mode and paramters.
 * The Function mode and each paramter size is defined.
 * @see
*/
SINT32 AUDIO_GetSEParam (LX_AUD_MASTER_SE_ID_T seID, LX_AUD_MASTER_PARAM_SE_FN_T * pSeFnParam)
{
    ADEC_MODULE_ID audioModule;

    UINT32 seParamSize = 0;
    unsigned int param_len = 0;
    unsigned int cmd_length = 0;
    struct aud_se_param *cmd_param = NULL;

    if (pSeFnParam->index >= LX_AUD_MASTER_SE_PARAM_MAX)
    {
        AUD_KDRV_ERROR ("index(%d) is bigger than SE_PARAM_MAX(%d)!!!\n", pSeFnParam->index,
            LX_AUD_MASTER_SE_PARAM_MAX);
        return RET_ERROR;
    }

    if (seID == LX_AUD_MASTER_SE_ID_0)
        audioModule = gModSE;
    else if (seID == LX_AUD_MASTER_SE_ID_1)
        audioModule = gModBTSE;
    else
    {
        se_error ("seID(%d) is bigger than SE_ID_MAX(%d)!!!\n", seID, LX_AUD_MASTER_SE_ID_MAX);
        return RET_ERROR;
    }

    param_len = AUDIO_SE_GetParamSize (pSeFnParam->fnMode, pSeFnParam->dataOption);
    cmd_length = sizeof (struct aud_se_param) + param_len;

    cmd_param = kzalloc (cmd_length, GFP_KERNEL);
    if (cmd_param == NULL)
    {
        se_error ("can't alloc memory %d\n", cmd_length);
        return -ENOMEM;
    }

    cmd_param->fnnum = AUDIO_GetSeFnMode (pSeFnParam->fnMode);
    cmd_param->type = pSeFnParam->dataOption;
    cmd_param->param_size = param_len;

    AUDIO_IMC_SendCmdParamSync (AUD_SE_CMD_GET_PARAM, audioModule, cmd_length, cmd_param);

    seParamSize = pSeFnParam->ui32NoParam;

    if (seParamSize <= MAX_LGSEFN_SIZEOF)
    {
        //Copy a from smart sound data from buffer to user memory
#ifdef CONFIG_COMPAT
        if (is_compat_task ())
        {
            if (copy_to_user ((void *) &(((UINT32 *)
                            compat_ptr (pSeFnParam->compat_ui32Param))[0]),
                    (void *) cmd_param->param, sizeof (UINT32) * seParamSize))
            {
                AUD_KDRV_ERROR ("copy_to_user error!!!\n");
                kfree (cmd_param);
                return RET_ERROR;
            }
        }
        else
#endif
        {
            if (copy_to_user ((void *) pSeFnParam->ui32Param, (void *) cmd_param->param,
                    sizeof (UINT32) * seParamSize))
            {
                AUD_KDRV_ERROR ("copy_to_user error!!!\n");
                kfree (cmd_param);
                return RET_ERROR;
            }
        }
    }
    else
    {
        AUD_KDRV_ERROR ("seParamSize(%d) is bigger than MAX_LGSEFN_SIZEOF(%d)!!!\n",
            seParamSize, MAX_LGSEFN_SIZEOF);
        kfree (cmd_param);
        return RET_ERROR;
    }

    kfree (cmd_param);

    AUD_KDRV_PRINT ("AUDIO_GetSEParam(%d, %d, %d, %d, %d)!!!\n", seID, pSeFnParam->index,
        pSeFnParam->fnMode, pSeFnParam->dataOption, pSeFnParam->ui32NoParam);

    return RET_OK;
}

/**
 * Set a DAP(Dolby Audio Processing) Function mode and paramters.
 * The Function mode and each paramter size is defined.
 * @see
*/
static struct AUD_DAP_FN_INFO _gAudDapFnInfo[LX_AUD_MASTER_DAP_PARAM_MAX][MAX_DAP_ID_FUNCTION_API] = {
    /* *INDENT-OFF* */
    {
        { DAP_ID_DIALOG_ENHANCER,           sizeof (DapSetDialogEnhancer),          NULL },
        { DAP_ID_VOLUME_LEVELER,            sizeof (DapSetVolumeLeveler),           NULL },
        { DAP_ID_VOLUME_MODELER,            sizeof (DapSetVolumeModeler),           NULL },
        { DAP_ID_VOLUME_MAXIMIZER,          sizeof (DapSetVolumeMaximizer),         NULL },
        { DAP_ID_AUDIO_OPTIMIZER,           sizeof (DapSetAudioOptimizer),          NULL },
        { DAP_ID_PROCESS_OPTIMIZER,         sizeof (DapSetProcessOptimizer),        NULL },
        { DAP_ID_SURROUND_DECODER,          sizeof (DapSetSurroundDecoder),         NULL },
        { DAP_ID_SURROUND_COMPRESSOR,       sizeof (DapSetSurroundCompressor),      NULL },
        { DAP_ID_SPEAKER_VIRTUALIZER,       sizeof (DapSetSpeakerVirtualizer),      NULL },
        { DAP_ID_INTELLIGENT_EQUALIZER,     sizeof (DapSetIntelligentEqualizer),    NULL },
        { DAP_ID_MEDIA_INTELLIGENCE,        sizeof (DapSetMediaIntelligence),       NULL },
        { DAP_ID_GRAPHIC_EQUALIZER,         sizeof (DapSetGraphicEqualizer),        NULL },
        { DAP_ID_PERCEPTUAL_HEIGHT_FILTER,  sizeof (DapSetPerceptualHeightFilter),  NULL },
        { DAP_ID_BASS_ENHANCER,             sizeof (DapSetBassEnhancer),            NULL },
        { DAP_ID_BASS_EXTRACTION,           sizeof (DapSetBassExtraction),          NULL },
        { DAP_ID_AUDIO_REGULATOR,           sizeof (DapSetAudioRegulator),          NULL },
        { DAP_ID_VIRTUAL_BASS,              sizeof (DapSetVirtualBass),             NULL }
    },
    {
        { DAP_ID_DIALOG_ENHANCER,           sizeof (DapSetDialogEnhancer),          NULL },
        { DAP_ID_VOLUME_LEVELER,            sizeof (DapSetVolumeLeveler),           NULL },
        { DAP_ID_VOLUME_MODELER,            sizeof (DapSetVolumeModeler),           NULL },
        { DAP_ID_VOLUME_MAXIMIZER,          sizeof (DapSetVolumeMaximizer),         NULL },
        { DAP_ID_AUDIO_OPTIMIZER,           sizeof (DapSetAudioOptimizer),          NULL },
        { DAP_ID_PROCESS_OPTIMIZER,         sizeof (DapSetProcessOptimizer),        NULL },
        { DAP_ID_SURROUND_DECODER,          sizeof (DapSetSurroundDecoder),         NULL },
        { DAP_ID_SURROUND_COMPRESSOR,       sizeof (DapSetSurroundCompressor),      NULL },
        { DAP_ID_SPEAKER_VIRTUALIZER,       sizeof (DapSetSpeakerVirtualizer),      NULL },
        { DAP_ID_INTELLIGENT_EQUALIZER,     sizeof (DapSetIntelligentEqualizer),    NULL },
        { DAP_ID_MEDIA_INTELLIGENCE,        sizeof (DapSetMediaIntelligence),       NULL },
        { DAP_ID_GRAPHIC_EQUALIZER,         sizeof (DapSetGraphicEqualizer),        NULL },
        { DAP_ID_PERCEPTUAL_HEIGHT_FILTER,  sizeof (DapSetPerceptualHeightFilter),  NULL },
        { DAP_ID_BASS_ENHANCER,             sizeof (DapSetBassEnhancer),            NULL },
        { DAP_ID_BASS_EXTRACTION,           sizeof (DapSetBassExtraction),          NULL },
        { DAP_ID_AUDIO_REGULATOR,           sizeof (DapSetAudioRegulator),          NULL },
        { DAP_ID_VIRTUAL_BASS,              sizeof (DapSetVirtualBass),             NULL }
    },
    /* *INDENT-ON* */
};

LX_AUD_MASTER_DAP_VIRTUALIZER_MODE_T gDapVirtualizerMode = LX_AUD_MASTER_DAP_VIRTUALIZER_OFF;

/**
 * Get DAP Function Information.
 * @see
*/
struct AUD_DAP_FN_INFO *AUDIO_GetDAPFnInfo (enum LX_AUD_MASTER_DAP_PARAM paramIndex,
    LX_AUD_MASTER_DAP_FN_T fnMode)
{
    if ((paramIndex >= LX_AUD_MASTER_DAP_PARAM_MAX) || (fnMode >= LX_AUD_MASTER_DAP_FN_MAX))
    {
        se_error ("paramIndex(%d), fnMode(%d) is invalid.\n", paramIndex, fnMode);
        return NULL;
    }

    return &_gAudDapFnInfo[paramIndex][fnMode];
}

void *AUDIO_GetDAPParamAddr (enum LX_AUD_MASTER_DAP_PARAM paramIndex,
    enum LX_AUD_MASTER_DAP_FN fnMode)
{
    struct AUD_DAP_FN_INFO *pDapFnInfo;

    pDapFnInfo = AUDIO_GetDAPFnInfo (paramIndex, fnMode);
    if (pDapFnInfo == NULL)
    {
        se_error ("pDapParams is NULL.\n");
        return NULL;
    }

    if (pDapFnInfo->dapParam == NULL)
    {
        pDapFnInfo->dapParam = kzalloc (pDapFnInfo->dapSizeOfParam, GFP_KERNEL);
        if (pDapFnInfo->dapParam == NULL)
        {
            se_error ("alloc failed\n");
            return NULL;
        }
    }

    return pDapFnInfo->dapParam;
}

void AUDIO_SetDAPFunctionAll (enum LX_AUD_MASTER_DAP_PARAM paramIndex)
{
    int i;

    for (i = 0; i < MAX_DAP_ID_FUNCTION_API; i++)
    {
        struct AUD_DAP_FN_INFO *pDapFnInfo = &(_gAudDapFnInfo[paramIndex][i]);

        if (pDapFnInfo->dapParam)
        {
            AUDIO_SetDAPFunction (paramIndex, pDapFnInfo->dapFnMode, NULL, 0);
        }
    }

    return;
}

int AUDIO_SetDAPFunction (enum LX_AUD_MASTER_DAP_PARAM paramIndex, enum LX_AUD_MASTER_DAP_FN fnMode,
    void *param, unsigned int size)
{
    unsigned int setDapSizeOfParam;
    struct AUD_DAP_FN_INFO *pDapFnInfo;

    ADEC_MODULE_ID audioModule = gModDap;

    static uint32_t enabled_mode;

    if (fnMode >= LX_AUD_MASTER_DAP_FN_MAX)
    {
        se_error ("fnMode = %d\n", fnMode);
        return RET_ERROR;
    }

    /* Set a DAP function mode */
    pDapFnInfo = AUDIO_GetDAPFnInfo (paramIndex, fnMode);
    if (pDapFnInfo == NULL)
    {
        se_error ("pDapParams is NULL.\n");
        return RET_ERROR;
    }

    setDapSizeOfParam = pDapFnInfo->dapSizeOfParam;

    if (pDapFnInfo->dapParam)
    {
        struct aud_se_param *cmd_param = NULL;
        int cmd_length = sizeof (struct aud_se_param) + setDapSizeOfParam;

        cmd_param = kzalloc (cmd_length, GFP_KERNEL);
        if (cmd_param)
        {
            cmd_param->fnnum = fnMode;
            cmd_param->param_size = setDapSizeOfParam;

            if (param && g_DuringReset != TRUE && g_AudKdrv.bSuspended != TRUE)
            {
                if (copy_from_user (pDapFnInfo->dapParam, param, setDapSizeOfParam))
                {
                    se_error ("copy_from_user error!!!\n");
                    kfree (cmd_param);
                    return RET_ERROR;
                }
            }

            memcpy (cmd_param->param, pDapFnInfo->dapParam, setDapSizeOfParam);

            AUDIO_IMC_SendCmdParam (AUD_SE_CMD_SET_PARAM, audioModule, cmd_length, cmd_param);

            kfree (cmd_param);
        }
    }

    // Update Enabled Mode
    enabled_mode |= 1 << fnMode;
    se_info ("DAP_ENABLE_MODE = 0x%08x.\n", enabled_mode);

#ifdef ENABLE_DAP_PARAM_DEBUG_PRINT
    {
        //Read parameter value for debug
        UINT32 count = 0;
        se_noti ("DAP Param Start...\n", fnMode, setDapSizeOfParam);
        for (count = 0; count < setDapSizeOfParam; count += 4)
        {
            se_noti ("Param[%3d] = 0x%8X\n", count + 1, *((uint32_t *) pSetDapParam + count));
        }
        se_noti ("DAP Param End...\n");
    }
#endif //#ifdef ENABLE_SE_PARAM_DEBUG_PRINT

    se_info ("DAP_FN_MODE = %03d sizeOfParam = %d.\n", fnMode, size);

    return RET_OK;
}

/**
 * Get DAP(Dolby Audio Processing) Function mode and paramters.
 * The Function mode and each paramter size is defined.
 * @see
*/
SINT32 AUDIO_GetDAPFunction (enum LX_AUD_MASTER_DAP_PARAM paramIndex,
    LX_AUD_MASTER_PARAM_DAP_FN_T * pDapFnParam)
{
    UINT32 setDapSizeOfParam = 0;
    UINT8 *pSetDapParam = NULL;
    AUD_DAP_FN_INFO_T *pDapFnInfo = NULL;

    if ((pDapFnParam->pParam == NULL) || (paramIndex >= LX_AUD_MASTER_DAP_PARAM_MAX)
        || (pDapFnParam->fnMode >= LX_AUD_MASTER_DAP_FN_MAX))
    {
        se_error ("pParams = %p, paramIndex(%d), fnMode(%d).\n", pDapFnParam->pParam, paramIndex,
            pDapFnParam->fnMode);
        return RET_ERROR;
    }

    /* Set a DAP function mode */
    pDapFnInfo = AUDIO_GetDAPFnInfo (paramIndex, pDapFnParam->fnMode);
    if (pDapFnInfo == NULL)
    {
        se_error ("pDapParams is NULL.\n");
        return RET_ERROR;
    }

    if (pDapFnParam->ui32SizeOfParam >= pDapFnInfo->dapSizeOfParam)
    {
        setDapSizeOfParam = pDapFnInfo->dapSizeOfParam;
        pDapFnParam->ui32SizeOfParam = pDapFnInfo->dapSizeOfParam;
    }
    else
    {
        se_error ("sizeOfParam(%d) is bigger than dapSizeOfParam(%d)!!!\n",
            pDapFnParam->ui32SizeOfParam, pDapFnInfo->dapSizeOfParam);
        return RET_ERROR;
    }

    if (pDapFnInfo->dapParam == NULL)
    {
        se_error ("dapParam is NULL\n");
        return RET_ERROR;
    }
    pSetDapParam = pDapFnInfo->dapParam;

#ifdef CONFIG_COMPAT
    if (is_compat_task ())
    {
        if (copy_to_user ((void *) &(((UINT32 *)
                        compat_ptr (pDapFnParam->compat_pParam))[0]),
                (void *) (pSetDapParam), setDapSizeOfParam))
        {
            se_error ("copy_to_user error!!!\n");
            return RET_ERROR;
        }
    }
    else
#endif
    {
        if (copy_to_user (pDapFnParam->pParam, pSetDapParam, setDapSizeOfParam))
        {
            se_error ("copy_to_user error!!!\n");
            return RET_ERROR;
        }
    }

    return RET_OK;
}

/**
 * Set DAP(Dolby Audio Processing) virtualizer mode.
 * @see
*/
SINT32 AUDIO_SetDAPVirtualizerMode (LX_AUD_MASTER_PARAM_DAP_VIRTUALIZER_MODE_T *
    pDapVirtualizerModeParam)
{
    DapCmdSetVirtualizerMode setDapVirtualizerMode;
    DapCmdSetSpeakerConfig setDapSpeakerConfig;
    ADEC_MODULE_ID dapModule = gModDap;

    if (pDapVirtualizerModeParam == NULL)
    {
        AUD_KDRV_ERROR ("pDapVirtualizerModeParam is NULL.\n");
        return RET_ERROR;
    }

    if (pDapVirtualizerModeParam->virtualizerMode == LX_AUD_MASTER_DAP_VIRTUALIZER_ON_2_0_2)
    {
        setDapVirtualizerMode.modeVirtualizer = LX_AUD_MASTER_DAP_VIRTUALIZER_ON;
        setDapSpeakerConfig.speakerConfig = 1;
    }
    else
    {
        setDapVirtualizerMode.modeVirtualizer = pDapVirtualizerModeParam->virtualizerMode;
        setDapSpeakerConfig.speakerConfig = 0;
    }

    AUDIO_IMC_SendCmdParam (DAP_CMD_SET_VIRTUALIZER_MODE, dapModule,
        sizeof (DapCmdSetVirtualizerMode), &setDapVirtualizerMode);

    AUDIO_IMC_SendCmdParam (DAP_CMD_SET_SPEAKER_CONFIG, dapModule, sizeof (DapCmdSetSpeakerConfig),
        &setDapSpeakerConfig);

    gDapVirtualizerMode = pDapVirtualizerModeParam->virtualizerMode;

    return RET_OK;
}

/**
 * Set the index of parameters to the SE module.
 * @see LX_AUD_MASTER_SE_PARAM
*/
SINT32 AUDIO_SetSeParamIndex (LX_AUD_MASTER_SE_ID_T seID, LX_AUD_MASTER_SE_PARAM_T paramIndex)
{
    ADEC_MODULE_ID modSE;
    SeCmdSetMode setSeMode;
    AUD_MASTER_INFO_T *pMasterInfo = &_gMasterInfo;

    if (seID == LX_AUD_MASTER_SE_ID_0)
        modSE = gModSE;
    else if (seID == LX_AUD_MASTER_SE_ID_1)
        modSE = gModBTSE;
    else
    {
        se_error ("seID(%d) is bigger than SE_ID_MAX(%d)!!!\n", seID, LX_AUD_MASTER_SE_ID_MAX);
        return RET_ERROR;
    }

    pMasterInfo->seParamIndex[seID] = paramIndex;

    AUDIO_SetSEFunctionAll (seID, paramIndex);

    //Set SE Function Mode.
    setSeMode.Mode = pMasterInfo->seModeParam[paramIndex][0];
    setSeMode.DeqMode = pMasterInfo->seModeParam[paramIndex][1];
    setSeMode.PeqMode = pMasterInfo->seModeParam[paramIndex][2];
    AUDIO_IMC_SendCmdParam (SE_CMD_SET_MODE, modSE, sizeof (SeCmdSetMode), &setSeMode);

    if (seID == LX_AUD_MASTER_SE_ID_0 && (paramIndex == LX_AUD_MASTER_SE_PARAM_SPK
            || paramIndex == LX_AUD_MASTER_SE_PARAM_SPK_ARC))
    {
        AisoundCmdSetMode aiseMode;

        aiseMode.func_mode = pMasterInfo->seModeParam[paramIndex][0];
        AUDIO_IMC_SendCmdParam (AISOUND_CMD_SET_MODE, gModAISE, sizeof (AisoundCmdSetMode),
            &aiseMode);
    }

    se_noti ("set SE param index %d to %d\n", paramIndex, seID);

    return RET_OK;
}

/**
 * Set the index of parameters to the DAP module.
 *   LX_AUD_MASTER_DAP_PARAM_SPK,                           ///< speaker only for speaker.
 *   LX_AUD_MASTER_DAP_PARAM_SPK_ARC,                       ///< speaker + arc for speaker/arc.
 * @see LX_AUD_MASTER_DAP_PARAM
*/
SINT32 AUDIO_SetDapParamIndex (enum LX_AUD_MASTER_DAP_PARAM paramIndex)
{
    ADEC_MODULE_ID modDAP;
    AUD_MASTER_INFO_T *pMasterInfo = &_gMasterInfo;

    modDAP = gModDap;

    pMasterInfo->dapParamIndex = paramIndex;

    AUDIO_SetDAPFunctionAll (paramIndex);

    se_noti ("set DAP param index %d", paramIndex);

    return RET_OK;
}

/**
 * Set the index of parameters to the default SE module.
 * index 0 : SE only, 1 : SE for Speaker on BT Surround mode, 2 : SE for BT on BT Surround Mode.
 * @see
*/
SINT32 AUDIO_SetDefaultSeParamIndex (LX_AUD_MASTER_SE_ID_T seID,
    LX_AUD_MASTER_SE_PARAM_T paramIndex)
{
    SeCmdSetBaseAddrParam setSeBaseAddrParam;
    ADEC_MODULE_ID modSE;
    AUD_MASTER_INFO_T *pMasterInfo = &_gMasterInfo;

    if (seID == LX_AUD_MASTER_SE_ID_0)
        modSE = gModSE;
    else if (seID == LX_AUD_MASTER_SE_ID_1)
        modSE = gModBTSE;
    else
    {
        se_error ("seID(%d) is bigger than SE_ID_MAX(%d)!!!\n", seID, LX_AUD_MASTER_SE_ID_MAX);
        return RET_ERROR;
    }

    setSeBaseAddrParam.base_addr_param =
        AUDIO_GetLgbusAddr (pstMemCfgAud->se_memory_base + SIZE_OF_LGSE_PARAM * paramIndex);
    AUDIO_IMC_SendCmdParam (SE_CMD_SET_ADDR_BASE_PARAM, modSE, sizeof (SeCmdSetBaseAddrParam),
        &setSeBaseAddrParam);

    pMasterInfo->seParamIndex[seID] = paramIndex;

    AUD_KDRV_INFO ("seID(%d) paramIndex(%d)!!!\n", seID, paramIndex);
    return RET_OK;
}
