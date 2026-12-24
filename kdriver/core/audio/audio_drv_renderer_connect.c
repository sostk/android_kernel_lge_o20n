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



/** @file	audio_kdrv_renderer.c
 *
 *  main driver implementation for  audio render device.
 *  audio render device will teach you how to make device driver with new platform.
 *
 *  author	wonchang.shin (wonchang.shin@lge.com)
 *  version	0.1
 *  date	2012.04.25
 *  note	Additional information.
 *
 *  @addtogroup lg1150_audio
 *  @{
 */

#include <linux/spinlock.h>
#include <linux/poll.h>

#include "base_drv.h"
#include "audio_cfg.h"
#include "audio_drv.h"

#include "buffer/adec_buf.h"
#include "buffer/adec_buf_helper.h"

#include "audio_imc_func.h"
#include "audio_drv_debug.h"
#include "audio_drv_manager.h"
#include "audio_drv_decoder.h"
#include "audio_drv_renderer.h"
#include "audio_drv_master.h"

#include "log.h"

#define trace(fmt,args...)	logm_trace(aud_render,fmt,##args)
#define debug(fmt,args...)	logm_debug(aud_render,fmt,##args)
#define info(fmt,args...)	logm_info(aud_render,fmt,##args)
#define error(fmt,args...)	logm_error(aud_render,fmt,##args)
#define noti(fmt,args...)	logm_noti(aud_render,fmt,##args)

extern struct mutex _renderer_lock;     // Master semaphore
#define AUD_REN_LOCK()			mutex_lock(&_renderer_lock)
#define AUD_REN_UNLOCK()		mutex_unlock(&_renderer_lock)

extern void AUDIO_RegisterRenderEvent (struct aud_renderer_info *info);
extern SINT32 _AUDIO_SetInputCtrlVolume (struct aud_renderer_info *info, UINT32 volume);
extern SINT32 _AUDIO_SetInputCtrlMute (struct aud_renderer_info *info, UINT32 mute);
extern SINT32 _AUDIO_SetInputCtrlDelay (struct aud_renderer_info *info, UINT32 delay);
extern SINT32 _AUDIO_SetOutputMute (struct aud_renderer_info *info, UINT32 mute);
extern SINT32 _AUDIO_SetRendererParam_ES (struct aud_renderer_info *pRenInfo,
    AUD_DEV_INFO_T * pRenDevInfo);
extern SINT32 _AUDIO_SetRendererParam_PCM (struct aud_renderer_info *pRenInfo,
    AUD_DEV_INFO_T * pRenDevInfo);
extern void _AUDIO_SetRendererAfterLip (ADEC_MODULE_ID allocMod_INPUTCTRL, UINT32 numOfChannel);
extern void _AUDIO_SetMixerConfig (UINT32 port, UINT32 fade_length, UINT32 wait_length,
    ADEC_MODULE_ID mixModule);
extern SINT32 AUDIO_RenDecInfoCb (void *_param, SINT32 _paramLen, void *_cbParam);
extern SINT32 _AUDIO_InsertNamedModuleLastRender (struct aud_renderer_info *pRenInfo,
    ADEC_MODULE_TYPE modType, const char *pModName);
extern void _AUDIO_SetSRCFormat (struct aud_renderer_info *pRenInfo, UINT32 allocMod,
    UINT32 sampleFreq, UINT32 numOfChannel, UINT32 bitPerSample, UINT32 endianType,
    UINT32 signedType);
extern void _AUDIO_SetPcmcvtRunningMode (ADEC_MODULE_ID module, UINT32 mode);

extern AUD_DECODER_ID_T _gMainAudioIndex;
extern AUD_RENDER_INPUT_CTRL_T _gInputCtrlInfo[NUM_OF_INPUTCTRL];

extern LX_AUD_MS12_VERSION_T gKdrvAudMS12Ver;
extern BOOLEAN gKdrvMS12Certi;  // for ms12 certification
extern BOOLEAN _AUDIO_IsMS12Codec (LX_AUD_CODEC_T codecType);
extern BOOLEAN _AUDIO_IsBlueToothOnOff (AUD_RENDER_INFO_T * pRenInfo);
extern BOOLEAN _AUDIO_IsDecDownmixOnOff (AUD_RENDER_INFO_T * pRenInfo);
extern void _AUDIO_UpdateDecInfo (LX_AUD_CODEC_T codecType, struct aud_renderer_info *pRenInfo,
    struct aud_decoder_info *pDecInfo);
extern bool gbUseNewModule;
extern bool gbUseDsp0NewModule;
extern bool gbUseDsp1NewModule;

extern ADEC_MODULE_ID gModADMixer;
extern ADEC_MODULE_ID gModSYSMixer;     // ADEC_MODULE_MIX_D1
extern ADEC_MODULE_ID gModMixer1;       // ADEC_MODULE_MIX_D2
extern ADEC_MODULE_ID gModMixer0;       // ADEC_MODULE_MIX_0
extern int gAutoDisconDetectMode;       // 0:PCM, 1:DC Value

ADEC_BUF_T *_AUDIO_GetRendererWriteStructure (struct aud_renderer_info *pRenInfo,
    AUD_DEV_INFO_T * alloc_dev)
{
    return AUDIO_SearchBufferWriter (alloc_dev, TRUE);
}

static void _AUDIO_SetLipsyncParam (ADEC_MODULE_ID allocMod_LIPSYNC)
{
    LipsyncCmdSetDatatype setLipsyncDataType;
    InputctrlCmdSetAutoTest setAutoTest;
    InputctrlCmdSetGainWithType setGainWithType;

    setAutoTest.test_mode = (unsigned int) gAutoDisconDetectMode;
    AUDIO_IMC_SendCmdParam (INPUTCTRL_CMD_SET_AUTOTEST,
        allocMod_LIPSYNC, sizeof (InputctrlCmdSetAutoTest), &setAutoTest);

    setLipsyncDataType.datatype = LIPSYNC_DATATYPE_PCM;
    AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_DATATYPE,
        allocMod_LIPSYNC, sizeof (LipsyncCmdSetDatatype), &setLipsyncDataType);

    // initialize ease volume
    setGainWithType.LeftGain = setGainWithType.RightGain = AUD_REN_GAIN_0DB;
    setGainWithType.GainEnable = TRUE;
    setGainWithType.FadeEnable = TRUE;
    setGainWithType.Type = LX_AUD_EASE_LINEAR;
    setGainWithType.FadeTime_In_ms = 0;
    AUDIO_IMC_SendCmdParam (INPUTCTRL_CMD_SET_GAIN_WITH_TYPE,
        allocMod_LIPSYNC, sizeof (InputctrlCmdSetGainWithType), &setGainWithType);
}

static SINT32 _AUDIO_SetMPB (struct aud_renderer_info *pRenInfo)
{
    SINT32 retVal = RET_OK;
    AUD_DEV_INFO_T *pRenDevInfo = pRenInfo->alloc_dev;
    ADEC_MODULE_ID allocMod_Head = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_Tail = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_MPB = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID managerModule = ADEC_MODULE_NOT_DEF;
    ADEC_BUF_T *pWriterStruct = NULL;
    UINT32 index = pRenDevInfo->index;

    // set MPB to lipsync module's reference port
    allocMod_Head = AUDIO_CM_FindHeadModule (pRenDevInfo);
    if (allocMod_Head == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_FindHeadModule(%d.%d) failed!!!\n", pRenDevInfo->dev,
            allocMod_Head);
        return RET_ERROR;
    }

    // get MBP
    allocMod_MPB = AUDIO_RM_FindModuleType (pRenDevInfo, ADEC_MOD_TYPE_EXT_BUF);
    if (allocMod_MPB == ADEC_MODULE_NOT_DEF)
    {
        allocMod_MPB =
            AUDIO_RM_AllocModule (ADEC_MOD_TYPE_EXT_BUF, ADEC_CORE_ARM, ADEC_MODULE_NOT_DEF);
        if (allocMod_MPB == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", ADEC_MOD_TYPE_EXT_BUF);
            return RET_ERROR;
        }

        if (index < DEV_DEC_NUM)
        {
            if (pRenDevInfo->devType == LX_AUD_DEV_TYPE_ESREN)
                retVal =
                    AUDIO_CM_ConnectModules (pRenDevInfo, allocMod_MPB, allocMod_Head,
                    AUD_BUFFER_TYPE_IEC);
            else
                retVal =
                    AUDIO_CM_ConnectModules (pRenDevInfo, allocMod_MPB, allocMod_Head,
                    AUD_BUFFER_TYPE_DPB);
        }
        else
        {
            retVal =
                AUDIO_CM_ConnectModules (pRenDevInfo, allocMod_MPB, allocMod_Head,
                AUD_BUFFER_TYPE_MPB);
        }

        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n", allocMod_MPB,
                allocMod_Head, retVal);

            return RET_ERROR;
        }
        retVal = AUDIO_RM_AddModule (pRenDevInfo, allocMod_MPB);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_AddModule(%d) failed(%d)!!!\n", allocMod_MPB, retVal);
            return RET_ERROR;
        }
    }

    pWriterStruct = _AUDIO_GetRendererWriteStructure (pRenInfo, pRenDevInfo);
    if (pWriterStruct == NULL)
    {
        AUD_KDRV_ERROR ("Feed : pWriterStruct is NULL !!!\n");
        return RET_ERROR;
    }

    pWriterStruct->init (pWriterStruct);
#if 0
    allocMod_Tail = AUDIO_CM_FindTailModule (pRenDevInfo);
    if (allocMod_Tail != ADEC_MODULE_NOT_DEF)
    {
        managerModule = AUDIO_RM_GetManagerModule (allocMod_Tail);
        if (managerModule != ADEC_MODULE_NOT_DEF)
        {
            CmCmdSetRefPorts setRefBufPort;

            setRefBufPort.ref_module = allocMod_Tail;
            setRefBufPort.num_of_ref = 1;
            setRefBufPort.ref_port[0] = MOD_REF_PORT (8);
            setRefBufPort.src_module[0] = allocMod_Head;
            setRefBufPort.src_port[0] = MOD_IN_PORT (0);
            AUDIO_IMC_SendCmdParam (CM_CMD_SET_REF_PORTS, managerModule,
                sizeof (CmCmdSetRefPorts), &setRefBufPort);
        }
    }
#else
    allocMod_Tail = AUDIO_RM_FindModuleType (pRenDevInfo, ADEC_MOD_TYPE_INPUTCTRL);
    if (allocMod_Tail != ADEC_MODULE_NOT_DEF)
    {
        allocMod_Head = AUDIO_CM_FindHeadModule (pRenDevInfo);
        if (allocMod_Head != ADEC_MODULE_NOT_DEF)
        {
            managerModule = AUDIO_RM_GetManagerModule (allocMod_Tail);
            if (managerModule != ADEC_MODULE_NOT_DEF)
            {
                CmCmdSetRefPorts setRefBufPort;

                setRefBufPort.ref_module = allocMod_Tail;
                setRefBufPort.num_of_ref = 1;
                setRefBufPort.ref_port[0] = MOD_REF_PORT (8);
                setRefBufPort.src_module[0] = allocMod_Head;
                setRefBufPort.src_port[0] = MOD_IN_PORT (0);
                AUDIO_IMC_SendCmdParam (CM_CMD_SET_REF_PORTS, managerModule,
                    sizeof (CmCmdSetRefPorts), &setRefBufPort);
            }
        }
    }
#endif
    return RET_OK;
}

SINT32 _AUDIO_ConnectRenderer_DecPCM_New (struct aud_renderer_info * pRenInfo,
    AUD_DEV_INFO_T * pRenDevInfo, AUD_DEV_INFO_T * connect_dev)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID allocMod_LIPSYNC = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_GAIN = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_SRC = ADEC_MODULE_NOT_DEF;
    AUD_BUFFER_TYPE_T bufType = AUD_BUFFER_TYPE_NONE;
    AUD_DEV_INFO_T *devDec;
    struct aud_decoder_info *pDecInfo = NULL;
    LX_AUD_RENDER_PARAM_T *pRenParam = &pRenInfo->renderParam;
    LX_AUD_RENDER_RTS_PARAM_T *pRtsParam = &pRenInfo->rtsParam;
    LX_AUD_CODEC_T codecType = LX_AUD_CODEC_UNKNOWN;

    devDec = AUDIO_RM_GetDeviceIndex (pRenDevInfo->index, LX_AUD_DEV_TYPE_DEC, LX_AUD_DEV_OUT_NONE);
    if (!devDec)
    {
        error ("no dec\n");
        return RET_ERROR;
    }

    pDecInfo = KDRV_AUDIO_GetDecoderInfo (devDec);
    if (pDecInfo == NULL)
    {
        AUD_KDRV_ERROR ("Check pDecInfo[%p] \n", pDecInfo);
        return RET_ERROR;
    }

    codecType = pDecInfo->decParam.codecType;
    pRenInfo->decCodecType = codecType;

    if ((_AUDIO_IsMS12Codec (codecType) == TRUE
            && (pRtsParam->bRTSOnOff != TRUE) && (_AUDIO_IsBlueToothOnOff (pRenInfo) != TRUE)
            && (_AUDIO_IsDecDownmixOnOff (pRenInfo) != TRUE)) || pRenInfo->bPcmMultiChannel)
    {
        ADEC_CORE_TYPE core_select = ADEC_CORE_DSP0;

        _AUDIO_UpdateDecInfo (codecType, pRenInfo, pDecInfo);

        if (pRenInfo->bPcmMultiChannel)
        {
            allocMod_SRC =
                AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP0, "pcmcvt");
            if (allocMod_SRC == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", ADEC_MOD_TYPE_PCMCVT);
                return RET_ERROR;
            }
        }
        else
        {
            allocMod_SRC =
                AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP0, "mssrc");
            if (allocMod_SRC == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", ADEC_MOD_TYPE_PCMCVT);
                return RET_ERROR;
            }
        }

        retVal = AUDIO_CM_InsertModuleLast (pRenDevInfo, allocMod_SRC, AUD_BUFFER_TYPE_NONE);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", allocMod_SRC);
            return RET_ERROR;
        }

        if (pRenInfo->bPcmMultiChannel)
        {
            _AUDIO_SetSRCFormat (pRenInfo, allocMod_SRC, pRenParam->samplingFreq,
                pRenParam->ui32NumOfChannel, pRenParam->ui32BitPerSample, pRenParam->endianType,
                pRenParam->signedType);

            if (pRenInfo->renderParam.bSetMainRen)
                _AUDIO_SetPcmcvtRunningMode (allocMod_SRC, 1);
            else
                _AUDIO_SetPcmcvtRunningMode (allocMod_SRC, 0);
        }
        else
        {
            MsSrcCmdSetParam setMsSrcParam;

            if (pRenParam->samplingFreq == LX_AUD_SAMPLING_FREQ_NONE)
                setMsSrcParam.sampling_rate = LX_AUD_SAMPLING_FREQ_48_KHZ;
            else
                setMsSrcParam.sampling_rate = pRenParam->samplingFreq;

            if ((gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20)
                || (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20_FLAVOR))
                setMsSrcParam.channel = 8;
            else
                setMsSrcParam.channel = 6;

            AUDIO_IMC_SendCmdParam (MSSRC_CMD_SET_PARAM, allocMod_SRC, sizeof (MsSrcCmdSetParam),
                &setMsSrcParam);
        }

        // set decoder core type to MSSRC
        {
            ADEC_CORE_TYPE decoderCoreType;

            decoderCoreType = AUDIO_RM_GetCoreType (ADEC_MOD_TYPE_DECODER);
            if (decoderCoreType != ADEC_CORE_NOT_DEF)
            {
                MsSrcCmdSetDecCoreType setMsSrcDecCoreType;

                setMsSrcDecCoreType.dec_core_type = decoderCoreType;

                AUDIO_IMC_SendCmdParam (MSSRC_CMD_SET_DEC_CORE, allocMod_SRC,
                    sizeof (MsSrcCmdSetDecCoreType), &setMsSrcDecCoreType);

            }
        }
        core_select = KDRV_AUDIO_GetRendererCore (pRenDevInfo);

        allocMod_LIPSYNC =
            AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_INPUTCTRL, core_select, "lipsync");
        if (allocMod_LIPSYNC == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", ADEC_MOD_TYPE_INPUTCTRL);
            return RET_ERROR;
        }

        retVal = AUDIO_CM_InsertModuleLast (pRenDevInfo, allocMod_LIPSYNC, AUD_BUFFER_TYPE_NONE);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }

        /* add gain */
        allocMod_GAIN = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_GAIN, core_select, "gain");
        if (allocMod_GAIN == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", ADEC_MOD_TYPE_GAIN);
            return RET_ERROR;
        }

        retVal = AUDIO_CM_InsertModuleLast (pRenDevInfo, allocMod_GAIN, AUD_BUFFER_TYPE_NONE);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }

        _AUDIO_SetLipsyncParam (allocMod_LIPSYNC);

        pRenDevInfo->devOutType = LX_AUD_DEV_OUT_PCM;
    }
    else
    {
        if (_AUDIO_IsMS12Codec (codecType) == TRUE)
        {
            _AUDIO_UpdateDecInfo (codecType, pRenInfo, pDecInfo);
        }

        retVal = _AUDIO_SetRendererParam_PCM (pRenInfo, pRenDevInfo);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("_AUDIO_SetRendererParam_PCM(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }
    }

    {
        ADEC_MODULE_ID queue;

        queue = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_FADER, ADEC_CORE_DSP0, "queue");
        if (queue != ADEC_MODULE_NOT_DEF)
            AUDIO_CM_InsertModuleFirst (pRenDevInfo, queue, AUD_BUFFER_TYPE_NONE);
    }

    retVal = AUDIO_CM_ConnectDevices (connect_dev, pRenDevInfo, bufType);
    if (retVal < RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_ConnectDevices(%d) failed!!!\n", retVal);
        return RET_ERROR;
    }

    return RET_OK;
}

SINT32 _AUDIO_ConnectRenderer_DecPCM (struct aud_renderer_info * pRenInfo,
    AUD_DEV_INFO_T * pRenDevInfo, AUD_DEV_INFO_T * connect_dev)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID managerModule = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_BypassDSP0 = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_SRC = ADEC_MODULE_NOT_DEF;
    AUD_BUFFER_TYPE_T bufType = AUD_BUFFER_TYPE_NONE;
    AUD_DEV_INFO_T *devDec;
    struct aud_decoder_info *pDecInfo = NULL;
    LX_AUD_RENDER_PARAM_T *pRenParam = &pRenInfo->renderParam;
    LX_AUD_RENDER_RTS_PARAM_T *pRtsParam = &pRenInfo->rtsParam;
    LX_AUD_CODEC_T codecType = LX_AUD_CODEC_UNKNOWN;

    devDec = AUDIO_RM_GetDeviceIndex (pRenDevInfo->index, LX_AUD_DEV_TYPE_DEC, LX_AUD_DEV_OUT_NONE);
    if (!devDec)
    {
        error ("no dec\n");
        return RET_ERROR;
    }

    pDecInfo = KDRV_AUDIO_GetDecoderInfo (devDec);
    if (pDecInfo == NULL)
    {
        AUD_KDRV_ERROR ("Check pDecInfo[%p] \n", pDecInfo);
        return RET_ERROR;
    }

    codecType = pDecInfo->decParam.codecType;
    pRenInfo->decCodecType = codecType;

    if ((_AUDIO_IsMS12Codec (codecType) == TRUE
            && (pRtsParam->bRTSOnOff != TRUE) && (_AUDIO_IsBlueToothOnOff (pRenInfo) != TRUE)
            && (_AUDIO_IsDecDownmixOnOff (pRenInfo) != TRUE)) || pRenInfo->bPcmMultiChannel)
    {
        _AUDIO_UpdateDecInfo (codecType, pRenInfo, pDecInfo);

        if (gbUseNewModule && gbUseDsp0NewModule)
        {
            if (pRenInfo->bPcmMultiChannel)
                allocMod_SRC =
                    AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP0, "pcmcvt");
            else
                allocMod_SRC =
                    AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP0, "mssrc");
        }
        else
        {
            if (pRenDevInfo->index < MAX_DEV_INDEX)
                allocMod_SRC = ADEC_MODULE_MSSRC_D0 + pRenDevInfo->index;
            else
                allocMod_SRC = ADEC_MODULE_NOT_DEF;

            allocMod_SRC =
                AUDIO_RM_AllocModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP0, allocMod_SRC);
        }
        if (allocMod_SRC == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", ADEC_MOD_TYPE_PCMCVT);
            return RET_ERROR;
        }

        retVal = AUDIO_CM_InsertModuleLast (pRenDevInfo, allocMod_SRC, AUD_BUFFER_TYPE_NONE);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", allocMod_SRC);
            return RET_ERROR;
        }

        if (pRenInfo->bPcmMultiChannel)
        {
            _AUDIO_SetSRCFormat (pRenInfo, allocMod_SRC, pRenParam->samplingFreq,
                pRenParam->ui32NumOfChannel, pRenParam->ui32BitPerSample, pRenParam->endianType,
                pRenParam->signedType);

            if (pRenInfo->renderParam.bSetMainRen)
                _AUDIO_SetPcmcvtRunningMode (allocMod_SRC, 1);
            else
                _AUDIO_SetPcmcvtRunningMode (allocMod_SRC, 0);
        }
        else
        {
            MsSrcCmdSetParam setMsSrcParam;

            if (pRenParam->samplingFreq == LX_AUD_SAMPLING_FREQ_NONE)
                setMsSrcParam.sampling_rate = LX_AUD_SAMPLING_FREQ_48_KHZ;
            else
                setMsSrcParam.sampling_rate = pRenParam->samplingFreq;

            if ((gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20)
                || (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20_FLAVOR))
                setMsSrcParam.channel = 8;
            else
                setMsSrcParam.channel = 6;

            AUDIO_IMC_SendCmdParam (MSSRC_CMD_SET_PARAM, allocMod_SRC, sizeof (MsSrcCmdSetParam),
                &setMsSrcParam);
        }

        // set decoder core type to MSSRC
        {
            ADEC_CORE_TYPE decoderCoreType;

            decoderCoreType = AUDIO_RM_GetCoreType (ADEC_MOD_TYPE_DECODER);
            if (decoderCoreType != ADEC_CORE_NOT_DEF)
            {
                MsSrcCmdSetDecCoreType setMsSrcDecCoreType;

                setMsSrcDecCoreType.dec_core_type = decoderCoreType;

                AUDIO_IMC_SendCmdParam (MSSRC_CMD_SET_DEC_CORE, allocMod_SRC,
                    sizeof (MsSrcCmdSetDecCoreType), &setMsSrcDecCoreType);

            }
        }

        if (!(gbUseNewModule && gbUseDsp0NewModule))
        {
            if (pRenDevInfo->index < MAX_DEV_INDEX)
                allocMod_INPUTCTRL = ADEC_MODULE_INPUTCTRL_D0 + pRenDevInfo->index;
            else
                allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;

            allocMod_INPUTCTRL =
                AUDIO_RM_AllocModule (ADEC_MOD_TYPE_INPUTCTRL, ADEC_CORE_DSP0, allocMod_INPUTCTRL);
        }
        else
        {
            if (pRenDevInfo->index < MAX_DEV_INDEX)
                allocMod_INPUTCTRL =
                    AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_INPUTCTRL, ADEC_CORE_DSP0, "lipsync");
            else
                allocMod_INPUTCTRL =
                    AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_INPUTCTRL, ADEC_CORE_DSP1, "lipsync");
        }

        if (allocMod_INPUTCTRL == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", ADEC_MOD_TYPE_INPUTCTRL);
            return RET_ERROR;
        }

        retVal = AUDIO_CM_InsertModuleLast (pRenDevInfo, allocMod_INPUTCTRL, AUD_BUFFER_TYPE_NONE);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }

        {
            LipsyncCmdSetDatatype setLipsyncDataType;
            InputctrlCmdSetAutoTest setAutoTest;
            InputctrlCmdSetGainWithType setGainWithType;

            setAutoTest.test_mode = (unsigned int) gAutoDisconDetectMode;
            AUDIO_IMC_SendCmdParam (INPUTCTRL_CMD_SET_AUTOTEST,
                allocMod_INPUTCTRL, sizeof (InputctrlCmdSetAutoTest), &setAutoTest);

            setLipsyncDataType.datatype = LIPSYNC_DATATYPE_PCM;
            AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_DATATYPE,
                allocMod_INPUTCTRL, sizeof (LipsyncCmdSetDatatype), &setLipsyncDataType);

            // initialize ease volume
            setGainWithType.LeftGain = setGainWithType.RightGain = AUD_REN_GAIN_0DB;
            setGainWithType.GainEnable = TRUE;
            setGainWithType.FadeEnable = TRUE;
            setGainWithType.Type = LX_AUD_EASE_LINEAR;
            setGainWithType.FadeTime_In_ms = 0;
            AUDIO_IMC_SendCmdParam (INPUTCTRL_CMD_SET_GAIN_WITH_TYPE,
                allocMod_INPUTCTRL, sizeof (InputctrlCmdSetGainWithType), &setGainWithType);
        }

        pRenDevInfo->devOutType = LX_AUD_DEV_OUT_PCM;
    }
    else
    {
        if (_AUDIO_IsMS12Codec (codecType) == TRUE)
        {
            _AUDIO_UpdateDecInfo (codecType, pRenInfo, pDecInfo);
        }

        retVal = _AUDIO_SetRendererParam_PCM (pRenInfo, pRenDevInfo);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("_AUDIO_SetRendererParam_PCM(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }

        if (!(gbUseNewModule && gbUseDsp0NewModule))
        {
            ADEC_MODULE_ID connectDevLastMod = ADEC_MODULE_NOT_DEF;
            ADEC_MODULE_ID allocDevFirstMod = ADEC_MODULE_NOT_DEF;
            ADEC_CORE_TYPE connectDevCoreType = ADEC_CORE_NOT_DEF;
            ADEC_CORE_TYPE allocDevCoreType = ADEC_CORE_NOT_DEF;

            connectDevLastMod = AUDIO_CM_FindTailModule (connect_dev);
            allocDevFirstMod = AUDIO_CM_FindHeadModule (pRenDevInfo);

            connectDevCoreType = AUDIO_RM_GetModuleCore (connectDevLastMod);
            allocDevCoreType = AUDIO_RM_GetModuleCore (allocDevFirstMod);

            if (connectDevCoreType != allocDevCoreType)
            {
                allocMod_BypassDSP0 = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_BYPASS);
                if (allocMod_BypassDSP0 == ADEC_MODULE_NOT_DEF)
                {
                    BypassCmdSetMode bypassMode;

                    allocMod_BypassDSP0 =
                        AUDIO_RM_AllocModule (ADEC_MOD_TYPE_BYPASS, ADEC_CORE_DSP0,
                        ADEC_MODULE_NOT_DEF);
                    if (allocMod_BypassDSP0 == ADEC_MODULE_NOT_DEF)
                    {
                        AUD_KDRV_ERROR ("AUDIO_RM_AllocModule(%d) failed \n", ADEC_MOD_TYPE_BYPASS);
                        return RET_ERROR;
                    }

                    bypassMode.mode = AU_BASED_MODE;
                    bypassMode.over_protect = NO_OVERFLOW_PROTECTION;
                    AUDIO_IMC_SendCmdParam (BYPASS_CMD_SET_MODE, allocMod_BypassDSP0,
                        sizeof (BypassCmdSetMode), &bypassMode);

                    retVal =
                        AUDIO_CM_InsertModuleLast (connect_dev, allocMod_BypassDSP0,
                        AUD_BUFFER_TYPE_NONE);
                    if (retVal < RET_OK)
                    {
                        AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", retVal);
                        return RET_ERROR;
                    }
                }
                bufType = AUD_BUFFER_TYPE_DPB;
            }
        }
    }

    if (gbUseNewModule && gbUseDsp0NewModule)
    {
        ADEC_MODULE_ID queue;

        queue = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_FADER, ADEC_CORE_DSP0, "queue");
        if (queue != ADEC_MODULE_NOT_DEF)
            AUDIO_CM_InsertModuleFirst (pRenDevInfo, queue, AUD_BUFFER_TYPE_NONE);
    }

    retVal = AUDIO_CM_ConnectDevices (connect_dev, pRenDevInfo, bufType);
    if (retVal < RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_ConnectDevices(%d) failed!!!\n", retVal);
        return RET_ERROR;
    }

    allocMod_INPUTCTRL = AUDIO_RM_FindModuleType (pRenDevInfo, ADEC_MOD_TYPE_INPUTCTRL);
    if (allocMod_INPUTCTRL == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_FindModuleType(%d.%d) failed!!!\n", pRenDevInfo->dev,
            ADEC_MOD_TYPE_INPUTCTRL);
        return RET_ERROR;
    }

    managerModule = AUDIO_RM_GetManagerModule (allocMod_INPUTCTRL);
    if (managerModule != ADEC_MODULE_NOT_DEF)
    {
        CmCmdSetRefPorts setRefBufPort;

        // set DPB to lipsync module's reference port
        allocMod_SRC = AUDIO_RM_FindModuleType (pRenDevInfo, ADEC_MOD_TYPE_PCMCVT);
        if (allocMod_SRC == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_FindModuleType(%d.%d) failed!!!\n", pRenDevInfo->dev,
                ADEC_MOD_TYPE_PCMCVT);
            return RET_ERROR;
        }

        setRefBufPort.ref_module = allocMod_INPUTCTRL;
        setRefBufPort.num_of_ref = 1;
        setRefBufPort.ref_port[0] = MOD_REF_PORT (8);
        setRefBufPort.src_module[0] = allocMod_SRC;
        setRefBufPort.src_port[0] = MOD_IN_PORT (0);
        AUDIO_IMC_SendCmdParam (CM_CMD_SET_REF_PORTS, managerModule, sizeof (CmCmdSetRefPorts),
            &setRefBufPort);
    }

    return RET_OK;
}

SINT32 _AUDIO_ConnectRenderer_Decoder (struct aud_renderer_info * pRenInfo,
    AUD_DEV_INFO_T * connect_dev)
{
    SINT32 retVal = RET_OK;

    LX_AUD_RENDER_PARAM_T *pRenParam = &pRenInfo->renderParam;
    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_DEC = ADEC_MODULE_NOT_DEF;

    AUD_DEV_INFO_T *pRenDevInfo = pRenInfo->alloc_dev;

    if (pRenParam->lipsyncType == LX_AUD_RENDER_LIPSYNC_PCM)
    {
        if (gbUseNewModule && gbUseDsp0NewModule)
            retVal = _AUDIO_ConnectRenderer_DecPCM_New (pRenInfo, pRenDevInfo, connect_dev);
        else
            retVal = _AUDIO_ConnectRenderer_DecPCM (pRenInfo, pRenDevInfo, connect_dev);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("_AUDIO_ConnectRenderer_DecPCM(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }

        if (pRenDevInfo->index < MAX_DEV_INDEX)
        {
            _AUDIO_SetInputCtrlVolume (pRenInfo,
                _gInputCtrlInfo[pRenDevInfo->index].ui32InputCtrlVolume);
            _AUDIO_SetInputCtrlMute (pRenInfo,
                _gInputCtrlInfo[pRenDevInfo->index].ui32InputCtrlMute);
            if (pRenDevInfo->index < DEV_DEC_NUM)
                _AUDIO_SetInputCtrlDelay (pRenInfo,
                    _gInputCtrlInfo[pRenDevInfo->index].ui32InputCtrlDelay);
            _AUDIO_SetOutputMute (pRenInfo, _gInputCtrlInfo[pRenDevInfo->index].ui32OutputMute);
        }
    }
    else                        //if(pRenParam->lipsyncType == LX_AUD_RENDER_LIPSYNC_ES)
    {
        if ((pRenParam->input >= LX_AUD_INPUT_HDMI0) && (pRenParam->input <= LX_AUD_INPUT_HDMI3))
        {
            allocMod_DEC = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_SOURCE);
            if (allocMod_DEC == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_ERROR ("AUDIO_RM_FindModuleType(%d.%d) failed!!!\n", connect_dev->dev,
                    ADEC_MOD_TYPE_SOURCE);
                return RET_ERROR;
            }
        }
        else
        {
            allocMod_DEC = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_DECODER);
            if (allocMod_DEC == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_ERROR ("AUDIO_RM_FindModuleType(%d.%d) failed!!!\n", connect_dev->dev,
                    ADEC_MOD_TYPE_DECODER);
                return RET_ERROR;
            }
        }

        allocMod_INPUTCTRL = AUDIO_CM_FindHeadModule (pRenDevInfo);
        if (allocMod_INPUTCTRL == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_FindHeadModule failed!!!\n");
            return RET_ERROR;
        }

        retVal =
            AUDIO_CM_ConnectModulePortBufType (pRenInfo->alloc_dev, allocMod_DEC, MOD_OUT_PORT (1),
            allocMod_INPUTCTRL, MOD_IN_PORT (0), AUD_BUFFER_TYPE_IEC);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_ConnecModules(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }
    }

    return RET_OK;
}

static SINT32 _AUDIO_ConnectRenderer_RenderNew (struct aud_renderer_info *pRenInfo,
    AUD_DEV_INFO_T * connect_dev)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID allocMod_LIPSYNC = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_GAIN = ADEC_MODULE_NOT_DEF;
    AUD_DEV_INFO_T *pRenDevInfo = pRenInfo->alloc_dev;
    UINT32 index = pRenDevInfo->index;

    ADEC_MODULE_ID allocMod_SRC = ADEC_MODULE_NOT_DEF;
    AUD_DEV_INFO_T *devDec;
    struct aud_decoder_info *pDecInfo = NULL;
    LX_AUD_CODEC_T codecType = LX_AUD_CODEC_UNKNOWN;
    LX_AUD_RENDER_PARAM_T *pRenParam = &pRenInfo->renderParam;
    LX_AUD_RENDER_RTS_PARAM_T *pRtsParam = &pRenInfo->rtsParam;

    codecType = LX_AUD_CODEC_PCM;
    devDec = AUDIO_RM_GetDeviceIndex (index, LX_AUD_DEV_TYPE_DEC, LX_AUD_DEV_OUT_NONE);
    if (devDec)
    {
        pDecInfo = KDRV_AUDIO_GetDecoderInfo (devDec);
        if (pDecInfo)
            codecType = pDecInfo->decParam.codecType;
    }

    pRenInfo->decCodecType = codecType;

    if ((_AUDIO_IsMS12Codec (codecType) == TRUE
            && (pRtsParam->bRTSOnOff != TRUE) && (_AUDIO_IsBlueToothOnOff (pRenInfo) != TRUE)
            && (_AUDIO_IsDecDownmixOnOff (pRenInfo) != TRUE)) || pRenInfo->bPcmMultiChannel)
    {
        noti ("MS12?? devType [%d] LX_AUD_DEV_TYPE_ESREN [%d]\n", pRenDevInfo->devType,
            LX_AUD_DEV_TYPE_ESREN);

        _AUDIO_UpdateDecInfo (codecType, pRenInfo, pDecInfo);

        if (pRenDevInfo->devType != LX_AUD_DEV_TYPE_ESREN)
        {
            ADEC_CORE_TYPE core_select = ADEC_CORE_DSP0;
            if (pRenInfo->bPcmMultiChannel)
                allocMod_SRC =
                    AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP0, "pcmcvt");
            else
                allocMod_SRC =
                    AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP0, "mssrc");

            if (allocMod_SRC == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", ADEC_MOD_TYPE_PCMCVT);
                return RET_ERROR;
            }

            retVal = AUDIO_CM_InsertModuleLast (pRenDevInfo, allocMod_SRC, AUD_BUFFER_TYPE_NONE);
            if (retVal < RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", allocMod_SRC);
                return RET_ERROR;
            }

            if (pRenInfo->bPcmMultiChannel)
            {
                _AUDIO_SetSRCFormat (pRenInfo, allocMod_SRC, pRenParam->samplingFreq,
                    pRenParam->ui32NumOfChannel, pRenParam->ui32BitPerSample, pRenParam->endianType,
                    pRenParam->signedType);

                if (pRenInfo->renderParam.bSetMainRen)
                    _AUDIO_SetPcmcvtRunningMode (allocMod_SRC, 1);
                else
                    _AUDIO_SetPcmcvtRunningMode (allocMod_SRC, 0);
            }
            else
            {
                MsSrcCmdSetParam setMsSrcParam;

                if (pRenParam->samplingFreq == LX_AUD_SAMPLING_FREQ_NONE)
                    setMsSrcParam.sampling_rate = LX_AUD_SAMPLING_FREQ_48_KHZ;
                else
                    setMsSrcParam.sampling_rate = pRenParam->samplingFreq;

                if ((gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20)
                    || (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20_FLAVOR))
                    setMsSrcParam.channel = 8;
                else
                    setMsSrcParam.channel = 6;

                AUDIO_IMC_SendCmdParam (MSSRC_CMD_SET_PARAM, allocMod_SRC,
                    sizeof (MsSrcCmdSetParam), &setMsSrcParam);

                // set decoder core type to MSSRC
                {
                    ADEC_CORE_TYPE decoderCoreType;

                    decoderCoreType = AUDIO_RM_GetCoreType (ADEC_MOD_TYPE_DECODER);
                    if (decoderCoreType != ADEC_CORE_NOT_DEF)
                    {
                        MsSrcCmdSetDecCoreType setMsSrcDecCoreType;

                        setMsSrcDecCoreType.dec_core_type = decoderCoreType;

                        AUDIO_IMC_SendCmdParam (MSSRC_CMD_SET_DEC_CORE, allocMod_SRC,
                            sizeof (MsSrcCmdSetDecCoreType), &setMsSrcDecCoreType);

                    }
                }
            }


            // add SOLA module
            if (pRenParam->bSetTrickMode == TRUE)
            {
                ADEC_CORE_TYPE coreType;
                coreType = AUDIO_RM_GetModuleCore (allocMod_SRC);
                if ((coreType == ADEC_CORE_DSP0 && gbUseDsp0NewModule)
                    || (coreType == ADEC_CORE_DSP1 && gbUseDsp1NewModule))
                    _AUDIO_InsertNamedModuleLastRender (pRenInfo, ADEC_MOD_TYPE_SOLA, "sola");
            }

            core_select = KDRV_AUDIO_GetRendererCore (pRenDevInfo);

            allocMod_LIPSYNC =
                AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_INPUTCTRL, core_select, "lipsync");
            if (allocMod_LIPSYNC == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", ADEC_MOD_TYPE_INPUTCTRL);
                return RET_ERROR;
            }

            retVal =
                AUDIO_CM_InsertModuleLast (pRenDevInfo, allocMod_LIPSYNC, AUD_BUFFER_TYPE_NONE);
            if (retVal < RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", retVal);
                return RET_ERROR;
            }

            /* add gain */
            allocMod_GAIN = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_GAIN, core_select, "gain");
            if (allocMod_GAIN == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", ADEC_MOD_TYPE_GAIN);
                return RET_ERROR;
            }

            retVal = AUDIO_CM_InsertModuleLast (pRenDevInfo, allocMod_GAIN, AUD_BUFFER_TYPE_NONE);
            if (retVal < RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", retVal);
                return RET_ERROR;
            }

            _AUDIO_SetLipsyncParam (allocMod_LIPSYNC);
        }

        if (pRenDevInfo->devType == LX_AUD_DEV_TYPE_ESREN)
            pRenDevInfo->devOutType = LX_AUD_DEV_OUT_ES;
        else
            pRenDevInfo->devOutType = LX_AUD_DEV_OUT_PCM;
    }
    else
    {
        noti ("Non MS12??\n");
        if (pRenDevInfo->devType == LX_AUD_DEV_TYPE_ESREN)
        {
            retVal = _AUDIO_SetRendererParam_ES (pRenInfo, pRenDevInfo);
            if (retVal < RET_OK)
            {
                AUD_KDRV_ERROR ("_AUDIO_SetRendererParam_ES(%d) failed!!!\n", retVal);
                return RET_ERROR;
            }
        }
        else
        {
            if (_AUDIO_IsMS12Codec (codecType) == TRUE)
            {
                _AUDIO_UpdateDecInfo (codecType, pRenInfo, pDecInfo);
            }

            if (pRtsParam->bRTSOnOff == TRUE && (gbUseNewModule && gbUseDsp0NewModule))
            {
                _AUDIO_InsertNamedModuleLastRender (pRenInfo, ADEC_MOD_TYPE_RTS, "rts");
            }

            retVal = _AUDIO_SetRendererParam_PCM (pRenInfo, pRenDevInfo);
            if (retVal < RET_OK)
            {
                AUD_KDRV_ERROR ("_AUDIO_SetRendererParam_PCM(%d) failed!!!\n", retVal);
                return RET_ERROR;
            }
        }
    }

    if (index < MAX_DEV_INDEX)
    {
        _AUDIO_SetInputCtrlVolume (pRenInfo, _gInputCtrlInfo[index].ui32InputCtrlVolume);
        _AUDIO_SetInputCtrlMute (pRenInfo, _gInputCtrlInfo[index].ui32InputCtrlMute);
        if (index < DEV_DEC_NUM)
            _AUDIO_SetInputCtrlDelay (pRenInfo, _gInputCtrlInfo[index].ui32InputCtrlDelay);
        _AUDIO_SetOutputMute (pRenInfo, _gInputCtrlInfo[pRenDevInfo->index].ui32OutputMute);
    }

    _AUDIO_SetMPB (pRenInfo);

    return RET_OK;
}


SINT32 _AUDIO_ConnectRenderer_RenderLegacy (struct aud_renderer_info * pRenInfo,
    AUD_DEV_INFO_T * connect_dev)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID managerModule = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_Head = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_MPB = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_SOLA = ADEC_MODULE_NOT_DEF;
    ADEC_BUF_T *pWriterStruct = NULL;
    AUD_DEV_INFO_T *pRenDevInfo = pRenInfo->alloc_dev;
    UINT32 index = pRenDevInfo->index;

    ADEC_MODULE_ID allocMod_SRC = ADEC_MODULE_NOT_DEF;
    AUD_DEV_INFO_T *devDec;
    struct aud_decoder_info *pDecInfo = NULL;
    LX_AUD_CODEC_T codecType = LX_AUD_CODEC_UNKNOWN;
    LX_AUD_RENDER_PARAM_T *pRenParam = &pRenInfo->renderParam;
    LX_AUD_RENDER_RTS_PARAM_T *pRtsParam = &pRenInfo->rtsParam;

    codecType = LX_AUD_CODEC_PCM;
    devDec = AUDIO_RM_GetDeviceIndex (index, LX_AUD_DEV_TYPE_DEC, LX_AUD_DEV_OUT_NONE);
    if (devDec)
    {
        pDecInfo = KDRV_AUDIO_GetDecoderInfo (devDec);
        if (pDecInfo)
            codecType = pDecInfo->decParam.codecType;
    }

    pRenInfo->decCodecType = codecType;

    if ((_AUDIO_IsMS12Codec (codecType) == TRUE
            && (pRtsParam->bRTSOnOff != TRUE) && (_AUDIO_IsBlueToothOnOff (pRenInfo) != TRUE)
            && (_AUDIO_IsDecDownmixOnOff (pRenInfo) != TRUE)) || pRenInfo->bPcmMultiChannel)
    {
        _AUDIO_UpdateDecInfo (codecType, pRenInfo, pDecInfo);

        if (pRenDevInfo->devType != LX_AUD_DEV_TYPE_ESREN)
        {
            if (gbUseNewModule && gbUseDsp0NewModule)
            {
                if (pRenInfo->bPcmMultiChannel)
                    allocMod_SRC =
                        AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP0, "pcmcvt");
                else
                    allocMod_SRC =
                        AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP0, "mssrc");
            }
            else
            {
                if (index < MAX_DEV_INDEX)
                    allocMod_SRC = ADEC_MODULE_MSSRC_D0 + index;
                else
                    allocMod_SRC = ADEC_MODULE_NOT_DEF;
                allocMod_SRC =
                    AUDIO_RM_AllocModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP0, allocMod_SRC);
            }
            if (allocMod_SRC == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", ADEC_MOD_TYPE_PCMCVT);
                return RET_ERROR;
            }

            retVal = AUDIO_CM_InsertModuleLast (pRenDevInfo, allocMod_SRC, AUD_BUFFER_TYPE_NONE);
            if (retVal < RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", allocMod_SRC);
                return RET_ERROR;
            }

            if (pRenInfo->bPcmMultiChannel)
            {
                _AUDIO_SetSRCFormat (pRenInfo, allocMod_SRC, pRenParam->samplingFreq,
                    pRenParam->ui32NumOfChannel, pRenParam->ui32BitPerSample, pRenParam->endianType,
                    pRenParam->signedType);

                if (pRenInfo->renderParam.bSetMainRen)
                    _AUDIO_SetPcmcvtRunningMode (allocMod_SRC, 1);
                else
                    _AUDIO_SetPcmcvtRunningMode (allocMod_SRC, 0);
            }
            else
            {
                MsSrcCmdSetParam setMsSrcParam;

                if (pRenParam->samplingFreq == LX_AUD_SAMPLING_FREQ_NONE)
                    setMsSrcParam.sampling_rate = LX_AUD_SAMPLING_FREQ_48_KHZ;
                else
                    setMsSrcParam.sampling_rate = pRenParam->samplingFreq;

                if ((gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20)
                    || (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20_FLAVOR))
                    setMsSrcParam.channel = 8;
                else
                    setMsSrcParam.channel = 6;

                AUDIO_IMC_SendCmdParam (MSSRC_CMD_SET_PARAM, allocMod_SRC,
                    sizeof (MsSrcCmdSetParam), &setMsSrcParam);

                // set decoder core type to MSSRC
                {
                    ADEC_CORE_TYPE decoderCoreType;

                    decoderCoreType = AUDIO_RM_GetCoreType (ADEC_MOD_TYPE_DECODER);
                    if (decoderCoreType != ADEC_CORE_NOT_DEF)
                    {
                        MsSrcCmdSetDecCoreType setMsSrcDecCoreType;

                        setMsSrcDecCoreType.dec_core_type = decoderCoreType;

                        AUDIO_IMC_SendCmdParam (MSSRC_CMD_SET_DEC_CORE, allocMod_SRC,
                            sizeof (MsSrcCmdSetDecCoreType), &setMsSrcDecCoreType);

                    }
                }
            }

            if (!(gbUseNewModule && gbUseDsp0NewModule))
            {
                // add SOLA module
                if (pRenParam->bSetTrickMode == TRUE)
                {
                    allocMod_SOLA = AUDIO_RM_FindModuleType (pRenDevInfo, ADEC_MOD_TYPE_SOLA);
                    if (allocMod_SOLA == ADEC_MODULE_NOT_DEF)
                    {
                        allocMod_SOLA =
                            AUDIO_RM_AllocModule (ADEC_MOD_TYPE_SOLA, ADEC_CORE_DSP0,
                            allocMod_SOLA);
                        retVal =
                            AUDIO_CM_InsertModuleLast (pRenDevInfo, allocMod_SOLA,
                            AUD_BUFFER_TYPE_NONE);
                        if (retVal < RET_OK)
                        {
                            AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast failed!!!(%d)\n", retVal);
                            return RET_ERROR;
                        }
                    }

                }

                if (index < MAX_DEV_INDEX)
                {
                    allocMod_INPUTCTRL = ADEC_MODULE_INPUTCTRL_D0 + index;
                }
                else
                {
                    allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
                }

                allocMod_INPUTCTRL =
                    AUDIO_RM_AllocModule (ADEC_MOD_TYPE_INPUTCTRL, ADEC_CORE_DSP0,
                    allocMod_INPUTCTRL);
            }
            else
            {
                // add SOLA module
                if (pRenParam->bSetTrickMode == TRUE)
                {
                    ADEC_CORE_TYPE coreType;
                    coreType = AUDIO_RM_GetModuleCore (allocMod_SRC);
                    if ((coreType == ADEC_CORE_DSP0 && gbUseDsp0NewModule)
                        || (coreType == ADEC_CORE_DSP1 && gbUseDsp1NewModule))
                        _AUDIO_InsertNamedModuleLastRender (pRenInfo, ADEC_MOD_TYPE_SOLA, "sola");
                }

                if (index < MAX_DEV_INDEX)
                    allocMod_INPUTCTRL =
                        AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_INPUTCTRL, ADEC_CORE_DSP0,
                        "lipsync");
                else
                    allocMod_INPUTCTRL =
                        AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_INPUTCTRL, ADEC_CORE_DSP1,
                        "lipsync");
            }

            if (allocMod_INPUTCTRL == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", ADEC_MOD_TYPE_INPUTCTRL);
                return RET_ERROR;
            }

            retVal =
                AUDIO_CM_InsertModuleLast (pRenDevInfo, allocMod_INPUTCTRL, AUD_BUFFER_TYPE_NONE);
            if (retVal < RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", retVal);
                return RET_ERROR;
            }

            {
                LipsyncCmdSetDatatype setLipsyncDataType;
                InputctrlCmdSetGainWithType setGainWithType;

                if (pRenDevInfo->devType == LX_AUD_DEV_TYPE_ESREN)
                    setLipsyncDataType.datatype = LIPSYNC_DATATYPE_ES;
                else
                {
                    InputctrlCmdSetAutoTest setAutoTest;

                    setAutoTest.test_mode = (unsigned int) gAutoDisconDetectMode;
                    AUDIO_IMC_SendCmdParam (INPUTCTRL_CMD_SET_AUTOTEST,
                        allocMod_INPUTCTRL, sizeof (InputctrlCmdSetAutoTest), &setAutoTest);

                    setLipsyncDataType.datatype = LIPSYNC_DATATYPE_PCM;
                }

                AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_DATATYPE,
                    allocMod_INPUTCTRL, sizeof (LipsyncCmdSetDatatype), &setLipsyncDataType);

                if (pRenDevInfo->devType != LX_AUD_DEV_TYPE_ESREN)
                {
                    // initialize ease volume
                    setGainWithType.LeftGain = setGainWithType.RightGain = AUD_REN_GAIN_0DB;
                    setGainWithType.GainEnable = TRUE;
                    setGainWithType.FadeEnable = TRUE;
                    setGainWithType.Type = LX_AUD_EASE_LINEAR;
                    setGainWithType.FadeTime_In_ms = 0;
                    AUDIO_IMC_SendCmdParam (INPUTCTRL_CMD_SET_GAIN_WITH_TYPE,
                        allocMod_INPUTCTRL, sizeof (InputctrlCmdSetGainWithType), &setGainWithType);
                }
            }
        }

        if (pRenDevInfo->devType == LX_AUD_DEV_TYPE_ESREN)
            pRenDevInfo->devOutType = LX_AUD_DEV_OUT_ES;
        else
            pRenDevInfo->devOutType = LX_AUD_DEV_OUT_PCM;
    }
    else
    {
        if (pRenDevInfo->devType == LX_AUD_DEV_TYPE_ESREN)
        {
            retVal = _AUDIO_SetRendererParam_ES (pRenInfo, pRenDevInfo);
            if (retVal < RET_OK)
            {
                AUD_KDRV_ERROR ("_AUDIO_SetRendererParam_ES(%d) failed!!!\n", retVal);
                return RET_ERROR;
            }

        }
        else
        {
            if (_AUDIO_IsMS12Codec (codecType) == TRUE)
            {
                _AUDIO_UpdateDecInfo (codecType, pRenInfo, pDecInfo);
            }

            retVal = _AUDIO_SetRendererParam_PCM (pRenInfo, pRenDevInfo);
            if (retVal < RET_OK)
            {
                AUD_KDRV_ERROR ("_AUDIO_SetRendererParam_PCM(%d) failed!!!\n", retVal);
                return RET_ERROR;
            }
        }
    }

    if (index < MAX_DEV_INDEX)
    {
        _AUDIO_SetInputCtrlVolume (pRenInfo, _gInputCtrlInfo[index].ui32InputCtrlVolume);
        _AUDIO_SetInputCtrlMute (pRenInfo, _gInputCtrlInfo[index].ui32InputCtrlMute);
        if (index < DEV_DEC_NUM)
            _AUDIO_SetInputCtrlDelay (pRenInfo, _gInputCtrlInfo[index].ui32InputCtrlDelay);
        _AUDIO_SetOutputMute (pRenInfo, _gInputCtrlInfo[pRenDevInfo->index].ui32OutputMute);
    }

    // set MPB to lipsync module's reference port
    allocMod_Head = AUDIO_CM_FindHeadModule (pRenDevInfo);
    if (allocMod_Head == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_FindHeadModule(%d.%d) failed!!!\n", pRenDevInfo->dev,
            allocMod_Head);
        return RET_ERROR;
    }

    // get MBP
    allocMod_MPB = AUDIO_RM_FindModuleType (pRenDevInfo, ADEC_MOD_TYPE_EXT_BUF);
    if (allocMod_MPB == ADEC_MODULE_NOT_DEF)
    {
        allocMod_MPB =
            AUDIO_RM_AllocModule (ADEC_MOD_TYPE_EXT_BUF, ADEC_CORE_ARM, ADEC_MODULE_NOT_DEF);
        if (allocMod_MPB == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", ADEC_MOD_TYPE_EXT_BUF);
            return RET_ERROR;
        }

        if (index < DEV_DEC_NUM)
        {
            if (pRenDevInfo->devType == LX_AUD_DEV_TYPE_ESREN)
                retVal =
                    AUDIO_CM_ConnectModules (pRenInfo->alloc_dev, allocMod_MPB, allocMod_Head,
                    AUD_BUFFER_TYPE_IEC);
            else
                retVal =
                    AUDIO_CM_ConnectModules (pRenInfo->alloc_dev, allocMod_MPB, allocMod_Head,
                    AUD_BUFFER_TYPE_DPB);
        }
        else
        {
            retVal =
                AUDIO_CM_ConnectModules (pRenInfo->alloc_dev, allocMod_MPB, allocMod_Head,
                AUD_BUFFER_TYPE_MPB);
        }

        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n", allocMod_MPB,
                allocMod_Head, retVal);
            return RET_ERROR;
        }
        retVal = AUDIO_RM_AddModule (pRenDevInfo, allocMod_MPB);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_AddModule(%d) failed(%d)!!!\n", allocMod_MPB, retVal);
            return RET_ERROR;
        }
    }

    pWriterStruct = _AUDIO_GetRendererWriteStructure (pRenInfo, pRenDevInfo);
    if (pWriterStruct == NULL)
    {
        AUD_KDRV_ERROR ("Feed : pWriterStruct is NULL !!!\n");
        return RET_ERROR;
    }

    pWriterStruct->init (pWriterStruct);

    allocMod_INPUTCTRL = AUDIO_RM_FindModuleType (pRenDevInfo, ADEC_MOD_TYPE_INPUTCTRL);
    if (allocMod_INPUTCTRL != ADEC_MODULE_NOT_DEF)
    {
        allocMod_Head = AUDIO_CM_FindHeadModule (pRenDevInfo);
        if (allocMod_Head != ADEC_MODULE_NOT_DEF)
        {
            managerModule = AUDIO_RM_GetManagerModule (allocMod_INPUTCTRL);
            if (managerModule != ADEC_MODULE_NOT_DEF)
            {
                CmCmdSetRefPorts setRefBufPort;

                setRefBufPort.ref_module = allocMod_INPUTCTRL;
                setRefBufPort.num_of_ref = 1;
                setRefBufPort.ref_port[0] = MOD_REF_PORT (8);
                setRefBufPort.src_module[0] = allocMod_Head;
                setRefBufPort.src_port[0] = MOD_IN_PORT (0);
                AUDIO_IMC_SendCmdParam (CM_CMD_SET_REF_PORTS, managerModule,
                    sizeof (CmCmdSetRefPorts), &setRefBufPort);
            }
        }
    }

    return RET_OK;
}

SINT32 _AUDIO_ConnectRenderer_Render (struct aud_renderer_info * pRenInfo,
    AUD_DEV_INFO_T * connect_dev)
{
    SINT32 retVal = RET_OK;

    noti ("called\n");

    if (gbUseNewModule && gbUseDsp0NewModule)
        retVal = _AUDIO_ConnectRenderer_RenderNew (pRenInfo, connect_dev);
    else
        retVal = _AUDIO_ConnectRenderer_RenderLegacy (pRenInfo, connect_dev);

    return retVal;
}

static void _AUDIO_ConnectRenderer_Master_SetRTS (struct aud_renderer_info *pRenInfo,
    AUD_DEV_INFO_T * alloc_dev, ADEC_MODULE_ID allocMod_RTS)
{
    ADEC_MODULE_ID allocMod_SRC = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID moduleManager = ADEC_MODULE_MAN_DSP0;
    RtsCmdSetSrcModule rtsSrcModule;
    CmCmdSetRefPorts rtsRefBuffer;

    moduleManager = AUDIO_RM_GetManagerModule (allocMod_RTS);

    // get RTS
    allocMod_SRC = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_PCMCVT);
    if (allocMod_SRC != ADEC_MODULE_NOT_DEF)
    {
        // set PCMCVT module
        rtsSrcModule.src_module_id = allocMod_SRC;
        AUDIO_IMC_SendCmdParam (RTS_CMD_SET_SRC_MODULE, allocMod_RTS, sizeof (RtsCmdSetSrcModule),
            &rtsSrcModule);

        // set reference buffer - PCMCVT's input buffer
        rtsRefBuffer.ref_module = allocMod_RTS;
        rtsRefBuffer.num_of_ref = 1;
        rtsRefBuffer.ref_port[0] = MOD_REF_PORT (0);
        rtsRefBuffer.src_module[0] = allocMod_SRC;
        rtsRefBuffer.src_port[0] = MOD_IN_PORT (0);
        AUDIO_IMC_SendCmdParam (CM_CMD_SET_REF_PORTS, moduleManager, sizeof (CmCmdSetRefPorts),
            &rtsRefBuffer);
    }

    allocMod_INPUTCTRL = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
    if (allocMod_INPUTCTRL != ADEC_MODULE_NOT_DEF)
    {
        // set reference buffer - LIP's input buffer
        rtsRefBuffer.ref_module = allocMod_RTS;
        rtsRefBuffer.num_of_ref = 1;
        rtsRefBuffer.ref_port[0] = MOD_REF_PORT (1);
        rtsRefBuffer.src_module[0] = allocMod_INPUTCTRL;
        rtsRefBuffer.src_port[0] = MOD_IN_PORT (0);
        AUDIO_IMC_SendCmdParam (CM_CMD_SET_REF_PORTS, moduleManager, sizeof (CmCmdSetRefPorts),
            &rtsRefBuffer);
    }

    if (0xFF != pRenInfo->ui32MixerPort)
    {
        // set reference buffer - MIX's input buffer
        rtsRefBuffer.ref_module = allocMod_RTS;
        rtsRefBuffer.num_of_ref = 1;
        rtsRefBuffer.ref_port[0] = MOD_REF_PORT (2);
        if (AUDIO_RM_GetModuleCore (allocMod_RTS) == ADEC_CORE_DSP0)
            rtsRefBuffer.src_module[0] = gModMixer1;
        else
            rtsRefBuffer.src_module[0] = gModMixer0;

        if (pRenInfo->ui32MixerPort < DEV_DEC_NUM)
        {
            if (_gMainAudioIndex == pRenInfo->ui32MixerPort)
                rtsRefBuffer.src_port[0] = MOD_IN_PORT (0);
            else
                rtsRefBuffer.src_port[0] = MOD_IN_PORT (1);
        }
        else
            rtsRefBuffer.src_port[0] = MOD_IN_PORT (pRenInfo->ui32MixerPort);

        AUDIO_IMC_SendCmdParam (CM_CMD_SET_REF_PORTS, moduleManager, sizeof (CmCmdSetRefPorts),
            &rtsRefBuffer);
    }

    return;
}

SINT32 _AUDIO_ConnectRenderer_Master (struct aud_renderer_info * pRenInfo,
    AUD_DEV_INFO_T * pRenDevInfo, AUD_DEV_INFO_T * connect_dev)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_MIXER = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_RTS = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_SOLA = ADEC_MODULE_NOT_DEF;
    LX_AUD_RENDER_PARAM_T *pRenParam = &pRenInfo->renderParam;
    UINT32 index = pRenDevInfo->index;
    LipsyncCmdSetChannel setLipChannel;
    LX_AUD_CODEC_T codecType = pRenInfo->decCodecType;
    LX_AUD_RENDER_RTS_PARAM_T *pRtsParam = &pRenInfo->rtsParam;
    UINT32 mixPort = 0;
    UINT32 numOfChannel = 0;

    if (_AUDIO_IsMS12Codec (codecType) == TRUE
        && (pRtsParam->bRTSOnOff != TRUE) && (_AUDIO_IsBlueToothOnOff (pRenInfo) != TRUE)
        && (_AUDIO_IsDecDownmixOnOff (pRenInfo) != TRUE))
    {
        allocMod_INPUTCTRL = AUDIO_CM_FindTailModule (pRenDevInfo);
        allocMod_MIXER = AUDIO_CM_FindHeadModule (connect_dev); // AD Mixer
    }
    else if (codecType == LX_AUD_CODEC_OPUS && pRtsParam->bRTSOnOff == TRUE)
    {
        allocMod_INPUTCTRL = AUDIO_CM_FindTailModule (pRenDevInfo);
        allocMod_MIXER = AUDIO_CM_FindHeadModule (connect_dev); // AD Mixer
    }
    else
    {
        allocMod_INPUTCTRL = AUDIO_CM_FindTailModule (pRenDevInfo);

        if (index < DEV_DEC_NUM)
        {
            if (AUDIO_RM_GetModuleCore (allocMod_INPUTCTRL) == ADEC_CORE_DSP0)
            {
                allocMod_MIXER = gModMixer1;
            }
            else
            {
                allocMod_MIXER = gModMixer0;
            }
        }
        else
        {
            if (gKdrvMS12Certi == TRUE)
            {
                if (index == UI_SOUND_INDEX)
                    allocMod_MIXER = gModADMixer;
                else if (index == SYSTEM_SOUND_INDEX)
                    allocMod_MIXER = gModSYSMixer;
                else
                    allocMod_MIXER = gModMixer1;
            }
            else
            {
                allocMod_MIXER = gModMixer1;
            }
        }
    }

    if (index < MAX_DEV_INDEX)
    {
        if (gKdrvMS12Certi == TRUE)
        {
            MSMixCmdSetEnable setMSMixEnable;

            if (index < DEV_DEC_NUM)
            {
                if (index == _gMainAudioIndex)
                    mixPort = 0;
                else
                {
                    if (_gMainAudioIndex < DEV_DEC_NUM)
                        mixPort = 1;
                    else
                        mixPort = index;
                }
                retVal = AUDIO_CM_ConnectModuleInPort (allocMod_INPUTCTRL, allocMod_MIXER, mixPort);
                if (retVal < RET_OK)
                {
                    AUD_KDRV_ERROR ("AUDIO_CM_ConnectModuleInPort(%d,%d,%d) failed!!!\n",
                        allocMod_INPUTCTRL, allocMod_MIXER, mixPort);
                    return RET_ERROR;
                }
            }
            else
            {
                if (index == UI_SOUND_INDEX || index == SYSTEM_SOUND_INDEX)
                {
                    retVal =
                        AUDIO_CM_ConnectModulePort (pRenInfo->alloc_dev, allocMod_INPUTCTRL,
                        MOD_OUT_PORT (0), allocMod_MIXER, MOD_IN_PORT (2));
                    if (retVal < RET_OK)
                    {
                        AUD_KDRV_ERROR ("AUDIO_CM_ConnectModulePort(%d,%d,%d) failed!!!\n",
                            allocMod_INPUTCTRL, allocMod_MIXER, mixPort);
                        return RET_ERROR;
                    }

                    setMSMixEnable.port = MOD_IN_PORT (2);
                    setMSMixEnable.enable = TRUE;
                    AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_ENABLE, allocMod_MIXER,
                        sizeof (MSMixCmdSetEnable), &setMSMixEnable);
                }
                else
                {
                    mixPort = index;
                    retVal =
                        AUDIO_CM_ConnectModuleInPort (allocMod_INPUTCTRL, allocMod_MIXER, mixPort);
                    if (retVal < RET_OK)
                    {
                        AUD_KDRV_ERROR ("AUDIO_CM_ConnectModuleInPort(%d,%d,%d) failed!!!\n",
                            allocMod_INPUTCTRL, allocMod_MIXER, mixPort);
                        return RET_ERROR;
                    }

                    setMSMixEnable.port = mixPort;
                    setMSMixEnable.enable = TRUE;
                    AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_ENABLE, allocMod_MIXER,
                        sizeof (MSMixCmdSetEnable), &setMSMixEnable);
                }
            }
        }
        else
        {
            if (index < DEV_DEC_NUM)
            {
                if (index == _gMainAudioIndex)
                    mixPort = 0;
                else
                {
                    if (_gMainAudioIndex < DEV_DEC_NUM)
                        mixPort = 1;
                    else
                        mixPort = index;
                }
            }
            else
                mixPort = index;

            if (gbUseNewModule && (((allocMod_MIXER == gModMixer0) && gbUseDsp1NewModule)
                    || ((allocMod_MIXER == gModMixer1) && gbUseDsp0NewModule)
                    || ((allocMod_MIXER == gModADMixer) && gbUseDsp0NewModule)))
            {
                retVal =
                    KDRV_AUDIO_ConnectInputCtrlMixer (allocMod_INPUTCTRL, allocMod_MIXER, mixPort);
                if (retVal == RET_OK)
                    KDRV_AUDIO_SetInputDelay (mixPort, _gInputCtrlInfo[index].ui32InputCtrlDelay);
            }
            else
                retVal = AUDIO_CM_ConnectModuleInPort (allocMod_INPUTCTRL, allocMod_MIXER, mixPort);

            if (retVal < RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_ConnectModuleInPort(%d,%d,%d) failed!!!\n",
                    allocMod_INPUTCTRL, allocMod_MIXER, mixPort);
                return RET_ERROR;
            }
        }

        pRenInfo->ui32MixerPort = index;
    }
    else
    {
        retVal = AUDIO_CM_ConnectDevices (pRenDevInfo, connect_dev, AUD_BUFFER_TYPE_NONE);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_ConnectDevices(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }

        retVal = AUDIO_CM_GetPort (allocMod_MIXER, IN_PORT, allocMod_INPUTCTRL);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_GetPort(%d.%d.%d) failed(%d)!!!\n", allocMod_MIXER, IN_PORT,
                allocMod_INPUTCTRL, retVal);
            return RET_ERROR;
        }

        pRenInfo->ui32MixerPort = (UINT32) retVal;
    }


    if (_AUDIO_IsMS12Codec (codecType) == TRUE && (pRtsParam->bRTSOnOff != TRUE)
        && (_AUDIO_IsBlueToothOnOff (pRenInfo) != TRUE)
        && (_AUDIO_IsDecDownmixOnOff (pRenInfo) != TRUE))
    {

        if (gKdrvAudMS12Ver != LX_AUD_MS12_VERSION_V13)
            numOfChannel = pRenParam->ui32NumOfChannel;
        else
            numOfChannel = 6;

        setLipChannel.channels = numOfChannel;
        AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_CHANNEL, allocMod_INPUTCTRL,
            sizeof (LipsyncCmdSetChannel), &setLipChannel);

        _AUDIO_SetRendererAfterLip (allocMod_INPUTCTRL, numOfChannel);

        KDRV_AUDIO_UpdatePcmRenderingInfo (index, pRenParam->samplingFreq,
            pRenInfo->decInputChannel, pRenInfo->decChannelMode, pRenInfo->decLfeEnable,
            pRenInfo->decATMOS);
    }
    else
    {
        numOfChannel = 2;
        setLipChannel.channels = numOfChannel;
        AUDIO_IMC_SendCmdParam (LIPSYNC_CMD_SET_CHANNEL, allocMod_INPUTCTRL,
            sizeof (LipsyncCmdSetChannel), &setLipChannel);

        if (pRenParam->input == LX_AUD_INPUT_SYSTEM)
        {
            // RTS setting
            if (pRenInfo->rtsParam.bRTSOnOff == TRUE)
                _AUDIO_SetMixerConfig (pRenInfo->ui32MixerPort,
                    pRenInfo->rtsParam.mixFadeLen, pRenInfo->rtsParam.mixWaitLen, allocMod_MIXER);
            else                // Other EMP
                _AUDIO_SetMixerConfig (pRenInfo->ui32MixerPort, FADE_LENGTH_DEFAULT,
                    MIX_WAIT_LENGTH_EMP, allocMod_MIXER);
        }                       // Others
        else if (pRenParam->input == LX_AUD_INPUT_SYSTEM_CLIP)
        {
            // RTS setting
            if (pRenInfo->rtsParam.bRTSOnOff == TRUE)
                _AUDIO_SetMixerConfig (pRenInfo->ui32MixerPort,
                    pRenInfo->rtsParam.mixFadeLen, pRenInfo->rtsParam.mixWaitLen, allocMod_MIXER);
            else                // Other EMP
                _AUDIO_SetMixerConfig (pRenInfo->ui32MixerPort, FADE_LENGTH_1, MIX_WAIT_LENGTH_CLIP,
                    allocMod_MIXER);
        }
        else if ((pRenParam->input >= LX_AUD_INPUT_HDMI0)
            && (pRenParam->input <= LX_AUD_INPUT_HDMI3))
        {
            struct aud_decoder_info *pDecInfo;

            pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (index);

            if (pDecInfo != NULL && pDecInfo->decParam.codecType == LX_AUD_CODEC_AC3)
                _AUDIO_SetMixerConfig (pRenInfo->ui32MixerPort, FADE_LENGTH_0, MIX_WAIT_LENGTH_HDMI,
                    allocMod_MIXER);
            else
                _AUDIO_SetMixerConfig (pRenInfo->ui32MixerPort, FADE_LENGTH_DEFAULT,
                    MIX_WAIT_LENGTH_DEFAULT, allocMod_MIXER);
        }
        else if (((pRenParam->input == LX_AUD_INPUT_TP0)
                || (pRenParam->input == LX_AUD_INPUT_TP1)) && (pRenInfo->bLipsyncOnOff == FALSE))
        {
            _AUDIO_SetMixerConfig (pRenInfo->ui32MixerPort, FADE_LENGTH_0, MIX_WAIT_LENGTH_HDMI,
                allocMod_MIXER);
        }
        //  TEAMFE-111 BSMI DTV(Agilent_EPG_Test.trp) 신호 재생시 음성 연속 끊김 발생 개선.
        else if (((pRenParam->input == LX_AUD_INPUT_TP0)
                || (pRenParam->input == LX_AUD_INPUT_TP1)) && (pRenInfo->bLipsyncOnOff == TRUE))
        {
            _AUDIO_SetMixerConfig (pRenInfo->ui32MixerPort, FADE_LENGTH_0, MIX_WAIT_LENGTH_DEFAULT,
                allocMod_MIXER);
        }                       // Others
        else
            _AUDIO_SetMixerConfig (pRenInfo->ui32MixerPort, FADE_LENGTH_DEFAULT,
                MIX_WAIT_LENGTH_DEFAULT, allocMod_MIXER);

        KDRV_AUDIO_UpdatePcmRenderingInfo (index, pRenParam->samplingFreq,
            pRenInfo->decInputChannel, pRenInfo->decChannelMode, FALSE, FALSE);
    }

    if (pRenParam->bSetTrickMode == TRUE)
    {
        allocMod_SOLA = AUDIO_RM_FindModuleType (pRenDevInfo, ADEC_MOD_TYPE_SOLA);
        if (allocMod_SOLA != ADEC_MODULE_NOT_DEF)
        {
            SolaCmdSetNumChannel setSolaNumChannel;

            setSolaNumChannel.numChannel = numOfChannel;
            AUDIO_IMC_SendCmdParam (SOLA_CMD_SET_NUMBER_OF_CHANNEL, allocMod_SOLA,
                sizeof (SolaCmdSetNumChannel), &setSolaNumChannel);
        }
    }

    // RTS setting
    if (pRenInfo->rtsParam.bRTSOnOff == TRUE && !(gbUseNewModule && gbUseDsp0NewModule))
    {
        allocMod_RTS = AUDIO_RM_FindModuleType (pRenDevInfo, ADEC_MOD_TYPE_RTS);
        if (allocMod_RTS == ADEC_MODULE_NOT_DEF)
        {
            if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20
                || gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V13)
            {
                allocMod_RTS =
                    AUDIO_RM_AllocModule (ADEC_MOD_TYPE_RTS, ADEC_CORE_DSP0, ADEC_MODULE_NOT_DEF);
            }
            else
            {
                allocMod_RTS =
                    AUDIO_RM_AllocModule (ADEC_MOD_TYPE_RTS, ADEC_CORE_DSP1, ADEC_MODULE_NOT_DEF);
            }

            retVal = AUDIO_RM_AddModule (pRenDevInfo, allocMod_RTS);
            if (retVal < RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_RM_AddModule(%d) failed(%d)!!!\n", allocMod_RTS, retVal);
                return RET_ERROR;
            }
        }

        if (allocMod_RTS != ADEC_MODULE_NOT_DEF)
            _AUDIO_ConnectRenderer_Master_SetRTS (pRenInfo, pRenDevInfo, allocMod_RTS);
    }

    return RET_OK;
}

SINT32 _AUDIO_ConnectRenderer_Encoder (struct aud_renderer_info * pRenInfo,
    AUD_DEV_INFO_T * pRenDevInfo, AUD_DEV_INFO_T * connect_dev)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID allocMod_ENC = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;

    if (pRenInfo->renderParam.lipsyncType == LX_AUD_RENDER_LIPSYNC_ES)
    {
        allocMod_ENC = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_ENCODER);
        if (allocMod_ENC == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_FindModuleType(%d.%d) failed!!!\n", connect_dev->dev,
                ADEC_MOD_TYPE_ENCODER);
            return RET_ERROR;
        }

        allocMod_INPUTCTRL = AUDIO_CM_FindHeadModule (pRenDevInfo);
        if (allocMod_INPUTCTRL == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_FindHeadModule failed!!!\n");
            return RET_ERROR;
        }

        retVal =
            AUDIO_CM_ConnectModules (pRenInfo->alloc_dev, allocMod_ENC, allocMod_INPUTCTRL,
            AUD_BUFFER_TYPE_IEC);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_ConnecModules(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }
    }

    return RET_OK;
}

/**
 * Connect other device to renderer.
 * @see
*/
SINT32 _AUDIO_ConnectRenderer (struct aud_renderer_info * info, AUD_DEV_INFO_T * connect_dev)
{
    SINT32 retVal = RET_OK;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    // if connect with DEC, connect DPB with SRC
    // else if connect with REN, connect MPB with SRC

    if (!connect_dev)
    {
        info ("no connect_dev, search decoder index %d.\n", alloc_dev->index);
        connect_dev =
            AUDIO_RM_GetDeviceIndex (alloc_dev->index, LX_AUD_DEV_TYPE_DEC, LX_AUD_DEV_OUT_PCM_ES);
    }

    if (!connect_dev)
    {
        error ("no connect_dev\n");
        return RET_ERROR;
    }

    info ("%s, connect dev %s(%x) devType[%d]\n", alloc_dev->name, connect_dev->name,
        connect_dev->dev, connect_dev->devType);

    if (connect_dev->devType == LX_AUD_DEV_TYPE_DEC)
    {
        retVal = _AUDIO_ConnectRenderer_Decoder (info, connect_dev);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("_AUDIO_ConnectRenderer_Decoder(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }
    }
    else if (connect_dev->devType == LX_AUD_DEV_TYPE_REN
        || connect_dev->devType == LX_AUD_DEV_TYPE_ESREN)
    {
        retVal = _AUDIO_ConnectRenderer_Render (info, connect_dev);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("_AUDIO_ConnectRenderer_Render(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }
    }
    else if (connect_dev->devType == LX_AUD_DEV_TYPE_MAS)
    {
        retVal = _AUDIO_ConnectRenderer_Master (info, alloc_dev, connect_dev);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("_AUDIO_ConnectRenderer_Master(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }
    }
    else if (connect_dev->devType == LX_AUD_DEV_TYPE_ENC)
    {
        retVal = _AUDIO_ConnectRenderer_Encoder (info, alloc_dev, connect_dev);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("_AUDIO_ConnectRenderer_Encoder(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }
    }
    else
    {
        AUD_KDRV_ERROR ("NOT valid connection. name %s, type %d\n", connect_dev->name,
            connect_dev->devType);
        return RET_ERROR;
    }

    if (info->bResetting == FALSE)
    {
        info->renderConnect[info->ui32ConnectNum].devType = connect_dev->devType;
        info->renderConnect[info->ui32ConnectNum].connect_dev = connect_dev;
        info->ui32ConnectNum++;
    }

    info ("%s(%x) connected with %s(%x) connect num %d\n",
        alloc_dev->name, alloc_dev->dev, connect_dev->name, connect_dev->dev, info->ui32ConnectNum);

    return RET_OK;
}

SINT32 AUDIO_ConnectRenderer (struct aud_renderer_info * info, AUD_DEV_INFO_T * connect_dev)
{
    SINT32 retVal = RET_OK;
    LX_AUD_RENDER_PARAM_T *pRenParam = NULL;

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    retVal = _AUDIO_ConnectRenderer (info, connect_dev);
    AUD_REN_UNLOCK ();

    // to prevent deadlock
    if (connect_dev->devType == LX_AUD_DEV_TYPE_DEC)
    {
        ADEC_MODULE_ID allocMod_DEC = ADEC_MODULE_NOT_DEF;

        allocMod_DEC = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_DECODER);
        if (allocMod_DEC != ADEC_MODULE_NOT_DEF)
        {
            if (IS_NEW_MODULE (allocMod_DEC))
            {
                AUDIO_IMC_RegisterNamedEvent (info->alloc_dev, info,
                    AUDIO_RenDecInfoCb, allocMod_DEC, "dec_info", IMC_ACTION_REPEAT);
            }
            else
            {
                AUDIO_IMC_RegisterEvent (info->alloc_dev, info,
                    AUDIO_RenDecInfoCb, allocMod_DEC, DEC_EVT_ES_DEC_INFO, IMC_ACTION_REPEAT, 1);
            }
            (void) AUDIO_IMC_SendCmd (ADEC_CMD_GET_DECINFO, allocMod_DEC);
        }
    }

    pRenParam = &(info->renderParam);
    if (((connect_dev->devType == LX_AUD_DEV_TYPE_REN) ||
            (connect_dev->devType == LX_AUD_DEV_TYPE_ESREN) ||
            (connect_dev->devType == LX_AUD_DEV_TYPE_DEC)) &&
        (pRenParam->lipsyncType == LX_AUD_RENDER_LIPSYNC_PCM))
    {
        AUDIO_RegisterRenderEvent (info);
    }

    return retVal;
}

SINT32 AUDIO_ConnectRenderer_Bypass (struct aud_renderer_info * pRenDevInfo,
    AUD_DEV_INFO_T * connect_dev, SINT32 size, SINT32 transbyte)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID allocMod_BypassDSP0 = ADEC_MODULE_NOT_DEF;

    allocMod_BypassDSP0 = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_BYPASS);
    if (allocMod_BypassDSP0 == ADEC_MODULE_NOT_DEF)
    {
        BypassCmdSetMode bypassMode;
        BypassCmdSetTransbyte bypassTransbyte;
        int max_outbuf_size = size;

        allocMod_BypassDSP0 =
            AUDIO_RM_AllocModule (ADEC_MOD_TYPE_BYPASS, ADEC_CORE_DSP0, ADEC_MODULE_NOT_DEF);
        if (allocMod_BypassDSP0 == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_AllocModule(%d) failed \n", ADEC_MOD_TYPE_BYPASS);
            return RET_ERROR;
        }

        bypassMode.mode = BYTE_BASED_MODE;
        bypassMode.over_protect = NO_OVERFLOW_PROTECTION;
        AUDIO_IMC_SendCmdParam (BYPASS_CMD_SET_MODE, allocMod_BypassDSP0,
            sizeof (BypassCmdSetMode), &bypassMode);

        AUDIO_IMC_SendCmdParam (BYPASS_CMD_SET_MAX_OUTBUF, allocMod_BypassDSP0,
            sizeof (unsigned int), &max_outbuf_size);

        bypassTransbyte.bytes = transbyte;
        AUDIO_IMC_SendCmdParam (BYPASS_CMD_SET_TRANSBYTE, allocMod_BypassDSP0,
            sizeof (BypassCmdSetTransbyte), &bypassTransbyte);

        AUDIO_CM_InsertModuleFirst (connect_dev, allocMod_BypassDSP0, AUD_BUFFER_TYPE_NONE);
    }

    return retVal;
}

SINT32 _AUDIO_DisconnectRenderer_Decoder (struct aud_renderer_info * pRenInfo,
    AUD_DEV_INFO_T * alloc_dev, AUD_DEV_INFO_T * connect_dev)
{
    SINT32 retVal = RET_OK;

    LX_AUD_RENDER_PARAM_T *pRenParam = &pRenInfo->renderParam;
    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_DEC = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID managerModule = ADEC_MODULE_NOT_DEF;

    // if this dev is not a lip ES render
    if (pRenInfo->renderParam.lipsyncType == LX_AUD_RENDER_LIPSYNC_PCM)
    {
        retVal = AUDIO_CM_DisconnectDevices (connect_dev, alloc_dev);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_DisconnectDevices(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }

        // clear DPB from lipsync module's reference port
        allocMod_INPUTCTRL = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_INPUTCTRL);
        if (allocMod_INPUTCTRL == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_FindModuleType(%d.%d) failed!!!\n", alloc_dev->dev,
                ADEC_MOD_TYPE_INPUTCTRL);
            return RET_ERROR;
        }

        managerModule = AUDIO_RM_GetManagerModule (allocMod_INPUTCTRL);
        if (managerModule != ADEC_MODULE_NOT_DEF)
        {
            CmCmdClrRefPorts clearRefBufPort;

            clearRefBufPort.module = allocMod_INPUTCTRL;
            clearRefBufPort.num_of_ref = 1;
            clearRefBufPort.ref_port[0] = MOD_REF_PORT (8);
            AUDIO_IMC_SendCmdParam (CM_CMD_CLR_REF_PORTS, managerModule, sizeof (CmCmdClrRefPorts),
                &clearRefBufPort);
        }
    }
    else
    {
        if ((pRenParam->input >= LX_AUD_INPUT_HDMI0) && (pRenParam->input <= LX_AUD_INPUT_HDMI3))
        {
            allocMod_DEC = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_SOURCE);
            if (allocMod_DEC == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_ERROR ("AUDIO_RM_FindModuleType(%d.%d) failed!!!\n", connect_dev->dev,
                    ADEC_MOD_TYPE_SOURCE);
                return RET_ERROR;
            }
        }
        else
        {
            allocMod_DEC = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_DECODER);
            if (allocMod_DEC == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_ERROR ("AUDIO_RM_FindModuleType(%d.%d) failed!!!\n", connect_dev->dev,
                    ADEC_MOD_TYPE_DECODER);
                return RET_ERROR;
            }
        }

        allocMod_INPUTCTRL = AUDIO_CM_FindHeadModule (alloc_dev);
        if (allocMod_INPUTCTRL == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_FindHeadModule failed!!!\n");
            return RET_ERROR;
        }

        retVal = AUDIO_CM_DisconnectModules (allocMod_DEC, allocMod_INPUTCTRL);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }
    }

    return retVal;
}

SINT32 _AUDIO_DisconnectRenderer_Renderer (struct aud_renderer_info * pRenInfo,
    AUD_DEV_INFO_T * pDevInfo, AUD_DEV_INFO_T * connect_dev)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID managerModule = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_MPB = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_Head = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;

    allocMod_MPB = AUDIO_RM_FindModuleType (pDevInfo, ADEC_MOD_TYPE_EXT_BUF);
    if (allocMod_MPB == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_DEBUG ("AUDIO_RM_FindModuleType(%d.%d) failed!!!\n", pDevInfo->dev,
            ADEC_MOD_TYPE_EXT_BUF);
        return RET_OK;
    }

    allocMod_Head = AUDIO_CM_FindHeadModule (pDevInfo);
    if (allocMod_Head == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_DEBUG ("AUDIO_CM_FindHeadModule(%d) failed!!!\n", pDevInfo->dev);
        return RET_OK;
    }

    // disconnect MBP to SRC module
    retVal = AUDIO_CM_DisconnectModules (allocMod_MPB, allocMod_Head);
    if (retVal < RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d,%d) failed(%d)!!!\n", allocMod_MPB,
            allocMod_Head, retVal);
        return RET_ERROR;
    }

    retVal = AUDIO_RM_RemoveModule (pDevInfo, allocMod_MPB);
    if (retVal < RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_RemoveModule(%d,%d) failed(%d)!!!\n", pDevInfo->dev, allocMod_MPB,
            retVal);
        return RET_ERROR;
    }

    AUDIO_RM_FreeModule (allocMod_MPB);

    // clear MPB from lipsync module's reference port
    allocMod_INPUTCTRL = AUDIO_RM_FindModuleType (pDevInfo, ADEC_MOD_TYPE_INPUTCTRL);
    if (allocMod_INPUTCTRL != ADEC_MODULE_NOT_DEF)
    {
        managerModule = AUDIO_RM_GetManagerModule (allocMod_INPUTCTRL);
        if (managerModule != ADEC_MODULE_NOT_DEF)
        {
            CmCmdClrRefPorts clearRefBufPort;

            clearRefBufPort.module = allocMod_INPUTCTRL;
            clearRefBufPort.num_of_ref = 1;
            clearRefBufPort.ref_port[0] = MOD_REF_PORT (8);
            AUDIO_IMC_SendCmdParam (CM_CMD_CLR_REF_PORTS, managerModule, sizeof (CmCmdClrRefPorts),
                &clearRefBufPort);
        }
    }

    return retVal;
}

SINT32 _AUDIO_DisconnectRenderer_Master (struct aud_renderer_info * pRenInfo,
    AUD_DEV_INFO_T * alloc_dev, AUD_DEV_INFO_T * connect_dev)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID allocMod_RTS = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_INPUTCTRL = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID allocMod_MIXER = ADEC_MODULE_NOT_DEF;
    LX_AUD_RENDER_RTS_PARAM_T *pRtsParam = &pRenInfo->rtsParam;
    LX_AUD_CODEC_T codecType = pRenInfo->decCodecType;
    AUD_DEV_INFO_T *pRenDevInfo = NULL;
    LX_AUD_RENDER_PARAM_T *pRenParam = &pRenInfo->renderParam;

    pRenDevInfo = AUDIO_RM_GetDevInfo (pRenInfo->ui32AllocDev);
    if (pRenDevInfo == NULL)
    {
        AUD_KDRV_DEBUG ("pRenDevInfo[%d] is NULL.\n", pRenInfo->ui32AllocDev);
        return RET_ERROR;
    }

    if (_AUDIO_IsMS12Codec (codecType) == TRUE && (pRtsParam->bRTSOnOff != TRUE)
        && (_AUDIO_IsBlueToothOnOff (pRenInfo) != TRUE)
        && (_AUDIO_IsDecDownmixOnOff (pRenInfo) != TRUE))
    {
        allocMod_INPUTCTRL = AUDIO_CM_FindTailModule (alloc_dev);
        allocMod_MIXER = AUDIO_CM_FindHeadModule (connect_dev);
    }
    else if (codecType == LX_AUD_CODEC_OPUS && pRtsParam->bRTSOnOff == TRUE)
    {
        allocMod_INPUTCTRL = AUDIO_CM_FindTailModule (pRenDevInfo);
        allocMod_MIXER = AUDIO_CM_FindHeadModule (connect_dev); // AD Mixer
    }
    else
    {
        allocMod_INPUTCTRL = AUDIO_CM_FindTailModule (alloc_dev);
        if (pRenDevInfo->index < DEV_DEC_NUM)
        {
            if (AUDIO_RM_GetModuleCore (allocMod_INPUTCTRL) == ADEC_CORE_DSP0)
            {
                allocMod_MIXER = gModMixer1;
            }
            else
            {
                allocMod_MIXER = gModMixer0;
            }
        }
        else
        {
            if (gKdrvMS12Certi == TRUE)
            {
                if (pRenDevInfo->index == UI_SOUND_INDEX)
                    allocMod_MIXER = ADEC_MODULE_MIX_D0;
                else if (pRenDevInfo->index == SYSTEM_SOUND_INDEX)
                    allocMod_MIXER = gModSYSMixer;
                else
                    allocMod_MIXER = gModMixer1;
            }
            else
                allocMod_MIXER = gModMixer1;
        }
    }

    // RTS setting
    if (pRtsParam->bRTSOnOff == TRUE)
    {
        CmCmdClrRefPorts rtsRefBuffer;
        ADEC_MODULE_ID moduleManager = ADEC_MODULE_NOT_DEF;

        if (AUDIO_RM_GetModuleCore (allocMod_INPUTCTRL) == ADEC_CORE_DSP0)
        {
            moduleManager = ADEC_MODULE_MAN_DSP0;
        }
        else
        {
            moduleManager = ADEC_MODULE_MAN_DSP1;
        }

        allocMod_RTS = AUDIO_RM_FindModuleType (alloc_dev, ADEC_MOD_TYPE_RTS);
        if (allocMod_RTS != ADEC_MODULE_NOT_DEF)
        {
            rtsRefBuffer.module = allocMod_RTS;
            rtsRefBuffer.num_of_ref = 1;
            rtsRefBuffer.ref_port[0] = MOD_REF_PORT (0);
            AUDIO_IMC_SendCmdParam (CM_CMD_CLR_REF_PORTS, moduleManager, sizeof (CmCmdClrRefPorts),
                &rtsRefBuffer);
        }

        rtsRefBuffer.ref_port[0] = MOD_REF_PORT (1);
        AUDIO_IMC_SendCmdParam (CM_CMD_CLR_REF_PORTS, moduleManager, sizeof (CmCmdClrRefPorts),
            &rtsRefBuffer);

        rtsRefBuffer.ref_port[0] = MOD_REF_PORT (2);
        AUDIO_IMC_SendCmdParam (CM_CMD_CLR_REF_PORTS, moduleManager, sizeof (CmCmdClrRefPorts),
            &rtsRefBuffer);

        rtsRefBuffer.ref_port[0] = MOD_REF_PORT (3);
        AUDIO_IMC_SendCmdParam (CM_CMD_CLR_REF_PORTS, moduleManager, sizeof (CmCmdClrRefPorts),
            &rtsRefBuffer);
    }

    if (gbUseNewModule && (((allocMod_MIXER == gModMixer0) && gbUseDsp1NewModule)
            || ((allocMod_MIXER == gModMixer1) && gbUseDsp0NewModule)
            || ((allocMod_MIXER == gModADMixer) && gbUseDsp0NewModule)))
        retVal = KDRV_AUDIO_DisconnectInputCtrlMixer (allocMod_INPUTCTRL, allocMod_MIXER);
    else
        retVal = AUDIO_CM_DisconnectModules (allocMod_INPUTCTRL, allocMod_MIXER);

    if (retVal < RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed!!!\n", retVal);
        return RET_ERROR;
    }

    AUD_KDRV_PRINT
        ("AUDIO_DisconnectRenderer_Master(codecType:%d, bSetTrickMode:%d, bRTSOnOff:%d)!!!\n",
        codecType, pRenParam->bSetTrickMode, pRtsParam->bRTSOnOff);

    return retVal;
}

/**
 * Disconnect other device to renderer.
 * @see
*/
SINT32 _AUDIO_DisconnectRenderer (struct aud_renderer_info * info, AUD_DEV_INFO_T * connect_dev)
{
    SINT32 retVal = RET_OK;
    AUD_DEV_INFO_T *alloc_dev = info->alloc_dev;

    if (!connect_dev)
        connect_dev =
            AUDIO_RM_GetDeviceIndex (alloc_dev->index, LX_AUD_DEV_TYPE_DEC, LX_AUD_DEV_OUT_PCM_ES);

    if (connect_dev == NULL)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_GetDeviceIndex\n");
        return RET_ERROR;
    }

    if (info->ui32ConnectNum == 0)
    {
        AUD_KDRV_ERROR ("ConnectNum is zero!!\n");
        return RET_ERROR;
    }

    if (connect_dev->devType == LX_AUD_DEV_TYPE_DEC)
        retVal = _AUDIO_DisconnectRenderer_Decoder (info, alloc_dev, connect_dev);
    else if ((connect_dev->devType == LX_AUD_DEV_TYPE_REN)
        || (connect_dev->devType == LX_AUD_DEV_TYPE_ESREN))
        retVal = _AUDIO_DisconnectRenderer_Renderer (info, alloc_dev, connect_dev);
    else if (connect_dev->devType == LX_AUD_DEV_TYPE_MAS)
        retVal = _AUDIO_DisconnectRenderer_Master (info, alloc_dev, connect_dev);
    else
        AUD_KDRV_ERROR ("devType(%d)is invalid.\n", connect_dev->devType);

    return retVal;
}

SINT32 AUDIO_DisconnectRenderer (struct aud_renderer_info * info, AUD_DEV_INFO_T * connect_dev)
{
    SINT32 retVal = RET_OK;

    AUD_REN_LOCK ();
    retVal = _AUDIO_DisconnectRenderer (info, connect_dev);
    AUD_REN_UNLOCK ();

    return retVal;
}

/**
 * Auto connect master and self to renderer.
 * @see
*/
SINT32 AUDIO_AutoConnectRenderer (struct aud_renderer_info * info)
{
    SINT32 retVal = RET_OK;
    AUD_DEV_INFO_T *master_dev;

    master_dev = AUDIO_RM_GetDeviceIndex (0, LX_AUD_DEV_TYPE_MAS, LX_AUD_DEV_OUT_NONE);
    if (!master_dev)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_GetDeviceIndex failed!!!\n");
        return RET_ERROR;
    }

    AUD_REN_LOCK ();
    if (info->alloc_dev == NULL)
    {
        AUD_REN_UNLOCK ();
        return RET_OK;
    }

    // For renderer self
    retVal = _AUDIO_ConnectRenderer_Render (info, info->alloc_dev);
    if (retVal < RET_OK)
    {
        AUD_REN_UNLOCK ();
        AUD_KDRV_ERROR ("_AUDIO_ConnectRenderer_Render(%d) failed!!!\n", retVal);
        return RET_ERROR;
    }

    // For master
    if (info->alloc_dev->devType != LX_AUD_DEV_TYPE_ESREN)
    {
        retVal = _AUDIO_ConnectRenderer_Master (info, info->alloc_dev, master_dev);
        if (retVal < RET_OK)
        {
            _AUDIO_DisconnectRenderer_Renderer (info, info->alloc_dev, info->alloc_dev);

            AUD_REN_UNLOCK ();
            AUD_KDRV_ERROR ("_AUDIO_ConnectRenderer_Master(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }
    }
    AUD_REN_UNLOCK ();

    // to prevent deadlock
    AUDIO_RegisterRenderEvent (info);

    return retVal;
}

/**
 * Auto disconnect all device connected renderer.
 * @see
*/
SINT32 AUDIO_AutoDisconnectRenderer (struct aud_renderer_info * info)
{
    int i;

    for (i = 0; i < info->ui32ConnectNum; i++)
    {
        int ret;

        ret = AUDIO_DisconnectRenderer (info, info->renderConnect[i].connect_dev);
        if (ret != RET_OK)
        {
            error ("cannot disconnect.\n");
            break;
        }
    }

    return 0;
}
