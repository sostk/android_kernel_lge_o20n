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



/** @file	audio_kdrv_master_.c
 *
 *  main driver implementation for  audio master device.
 *  audio master device will teach you how to make device driver with new platform.
 *
 *  author	wonchang.shin (wonchang.shin@lge.com)
 *  version	0.1
 *  date		2015.03.19
 *  note		Additional information.
 *
 *  @addtogroup lg1312_audio
 *	@{
 */

/**
 * Set Volume for output ports.
 * @see
*/
#include <linux/mutex.h>

#include "audio_cfg.h"
#include "audio_imc_func.h"
#include "master.h"
#include "decoder.h"
#include "renderer.h"
#include "hal_mixedIP.h"
#include "hal.h"

#include "log.h"

#define cfg_trace(fmt,args...)	logm_trace(aud_master,fmt,##args)
#define cfg_debug(fmt,args...)	logm_debug(aud_master,fmt,##args)
#define cfg_info(fmt,args...)	logm_info(aud_master,fmt,##args)
#define cfg_noti(fmt,args...)	logm_noti(aud_master,fmt,##args)
#define cfg_error(fmt,args...)	logm_error(aud_master,fmt,##args)

#define AUD_MAS_LOCK()			mutex_lock(&_gMasterSema)
#define AUD_MAS_UNLOCK()		mutex_unlock(&_gMasterSema)

extern AUD_MASTER_INFO_T _gMasterInfo;
extern struct mutex _gMasterSema;       // renderer semaphore

extern bool gbUseNewModule;
extern bool gbUseDsp0NewModule;
extern bool gbUseDsp1NewModule;

ADEC_MODULE_ID gModADMixer = ADEC_MODULE_MIX_D0;
ADEC_MODULE_ID gModSYSMixer = ADEC_MODULE_MIX_D1;
ADEC_MODULE_ID gModMixer1 = ADEC_MODULE_MIX_D2;
ADEC_MODULE_ID gModPcmRen = ADEC_MODULE_PCMREN_D0;
ADEC_MODULE_ID gModDDPEnc = ADEC_MODULE_ENC_P0;
ADEC_MODULE_ID gModAACEnc = ADEC_MODULE_AACENC_P0;
int gModMATEnc = ADEC_MODULE_MATENC_P0;
module_param_named (aud_module_matenc, gModMATEnc, int, 0644);
ADEC_MODULE_ID gModSpdifSelEnc = ADEC_MODULE_NOT_DEF;
ADEC_MODULE_ID gModArcSelEnc = ADEC_MODULE_NOT_DEF;
ADEC_MODULE_ID gModEarcSelEnc = ADEC_MODULE_NOT_DEF;
ADEC_MODULE_ID gModMixer0 = ADEC_MODULE_MIX_0;
ADEC_MODULE_ID gModMixer0Fader = ADEC_MODULE_NOT_DEF;
#ifdef CONNECT_PCMCVT_MIXER0
ADEC_MODULE_ID gModPcmcvtMixer = ADEC_MODULE_PCMCVT_MIXER;
ADEC_MODULE_ID gModPcmcvtDAP = ADEC_MODULE_PCMCVT_DAP;
#endif
ADEC_MODULE_ID gModAISE = ADEC_MODULE_NOT_DEF;
ADEC_MODULE_ID gModSE = ADEC_MODULE_SE_0;
ADEC_MODULE_ID gModBTSE = ADEC_MODULE_SE_1;
ADEC_MODULE_ID gModESOutCtrlArc = ADEC_MODULE_ESOUT_CTRL_ARC;
ADEC_MODULE_ID gModESOutCtrlSpdif = ADEC_MODULE_ESOUT_CTRL_IEC;
ADEC_MODULE_ID gModDap = ADEC_MODULE_DAP;

/**
 * Initialize master Information.
 * @param 	void
 * @return 	void
 * @see		KDRV_AUDIO_OpenMaster
 */
void AUDIO_InitMasterInfo (void)
{
    int i;

    AUD_OUT_CTRL_MODULE_T audOutCtrlMod[LX_AUD_MASTER_OUTPUT_MAX] = {
        // ADEC_MODULE_ID, vol, mute, delay, adjustDelay, balance, Fs, outMode, ConnectDev, useSE, useDAP, useVX, useAISE
        {ADEC_MODULE_OUT_CTRL_SPK, 0x800000, 0, 0, 0, 50,
                LX_AUD_SAMPLING_FREQ_48_KHZ,
                LX_AUD_MASTER_OUT_LR, LX_AUD_DEV_NONE, DEFAULT_DEV_INDEX, TRUE,
            FALSE, FALSE, FALSE},
        {ADEC_MODULE_OUT_CTRL_HP, 0x800000, 0, 0, 0, 50,
                LX_AUD_SAMPLING_FREQ_48_KHZ,
                LX_AUD_MASTER_OUT_LR, LX_AUD_DEV_NONE, DEFAULT_DEV_INDEX, FALSE,
            FALSE, FALSE, FALSE},
        {ADEC_MODULE_OUT_CTRL_IEC, 0x800000, 0, 0, 0, 50,
                LX_AUD_SAMPLING_FREQ_48_KHZ,
                LX_AUD_MASTER_OUT_LR, LX_AUD_DEV_NONE, DEFAULT_DEV_INDEX, FALSE,
            FALSE, FALSE, FALSE},
        {ADEC_MODULE_OUT_CTRL_ARC, 0x800000, 0, 0, 0, 50,
                LX_AUD_SAMPLING_FREQ_48_KHZ,
                LX_AUD_MASTER_OUT_LR, LX_AUD_DEV_NONE, DEFAULT_DEV_INDEX, FALSE,
            FALSE, FALSE, FALSE},
    };

    memset (&_gMasterInfo, 0, sizeof (AUD_MASTER_INFO_T));

    _gMasterInfo.ui32AllocDev = LX_AUD_DEV_NONE;
    _gMasterInfo.spdifSamplingFreq = LX_AUD_SAMPLING_FREQ_48_KHZ;
    _gMasterInfo.arcSamplingFreq = LX_AUD_SAMPLING_FREQ_48_KHZ;

    memcpy (&(_gMasterInfo.outCtrlMod[LX_AUD_MASTER_OUTPUT_SPEAKER]),
        &audOutCtrlMod[LX_AUD_MASTER_OUTPUT_SPEAKER],
        sizeof (AUD_OUT_CTRL_MODULE_T) * LX_AUD_MASTER_OUTPUT_MAX);

    _gMasterInfo.soundBarStatus.ui32SoundBarOnOff = FALSE;
    _gMasterInfo.soundBarStatus.ui32SoundFrameOnOff = FALSE;
    _gMasterInfo.soundBarStatus.ui32WisaSpkOnOff = FALSE;
    _gMasterInfo.soundBarStatus.ui32BlueToothOnOff = FALSE;

    _gMasterInfo.ui32I2SNum = DEFAULT_NUM_OF_I2S;
    _gMasterInfo.spdifCategoryCode = 0x00;

    _gMasterInfo.earcOnOff = FALSE;
    _gMasterInfo.setSeAcmod = 2;
    _gMasterInfo.arcEsOutCtrlCh = 2;
    _gMasterInfo.arcFrameRate = LX_AUD_SAMPLING_FREQ_48_KHZ;
    _gMasterInfo.arcOutputCodecType = LX_AUD_CODEC_PCM;
    _gMasterInfo.adMixMixingMode = 2;

    _gMasterInfo.ddpEncoderInChannel = 6;
    _gMasterInfo.ddpEncoderAcmod = 2;

    _gMasterInfo.ac3AtmosEncodeOn = true;

    for (i = 0; i < LX_AUD_MASTER_OUTPUT_MAX; i++)
        _gMasterInfo.preConnectIndex[i] = DEFAULT_DEV_INDEX;

    //Initialize AUDIO SPDIF semaphore
    mutex_init (&_gMasterInfo.spdifSemaphore);

    _gMasterInfo.seParamIndex[LX_AUD_MASTER_SE_ID_0] = LX_AUD_MASTER_SE_PARAM_0;
    _gMasterInfo.seParamIndex[LX_AUD_MASTER_SE_ID_1] = LX_AUD_MASTER_SE_PARAM_1;

    return;
}

/**
 * Dealloc Master's Modules.
 * @param 	void
 * @return 	void
 * @see		KDRV_AUDIO_OpenMaster
 */
SINT32 AUDIO_DeallocMaster (AUD_DEV_INFO_T * alloc_dev)
{
    SINT32 i = 0;
    SINT32 retVal = 0;

    retVal = AUDIO_CM_DisconnectAllModules (alloc_dev);
    if (retVal == RET_ERROR)
    {
        AUD_KDRV_DEBUG ("AUDIO_CM_DisconnectAllModules(%d) failed.\n", alloc_dev->dev);
    }

    for (i = (alloc_dev->numMod - 1); i >= 0; i--)
    {
        ADEC_MODULE_ID modId = ADEC_MODULE_NOT_DEF;

        if (alloc_dev->pModInfo[i] != NULL)
            modId = alloc_dev->pModInfo[i]->mod;

        if (modId == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_DEBUG ("modId[%d] is NULL.\n", alloc_dev->dev);
            continue;
        }

        retVal = AUDIO_RM_RemoveModule (alloc_dev, modId);
        if (retVal < RET_OK)
        {
            AUD_KDRV_DEBUG ("AUDIO_RM_RemoveModule(%p, %d) failed(%d)!!!\n", alloc_dev,
                modId, retVal);
            continue;
        }

        AUDIO_RM_FreeModule (modId);
    }

    // Initialize Event
    AUDIO_IMC_RemoveAllEvent (alloc_dev);

    return RET_OK;
}

void AUDIO_NotifyEvent (struct aud_dev_info *alloc_dev, LX_AUD_EVENT_MSG_T eventMsg)
{
    mutex_lock (&alloc_dev->event_lock);
    if (!(alloc_dev->event_mask & eventMsg))
    {
        mutex_unlock (&alloc_dev->event_lock);
        return;
    }

    alloc_dev->event_msg |= eventMsg;
    wake_up_all (&alloc_dev->event_wq);
    mutex_unlock (&alloc_dev->event_lock);

    return;
}

void AUDIO_NotifyEvent_ (LX_AUD_DEV_T allocDev, LX_AUD_EVENT_MSG_T eventMsg)
{
    struct aud_dev_info *dev;

    dev = AUDIO_RM_GetDevInfo (allocDev);
    if (!dev)
        return;

    AUDIO_NotifyEvent (dev, eventMsg);
}

/**
 * Tone Detect Callback function.
 * @param 	_param			[out] parameters.
 * @param 	_paramLen		[out] length of parameters.
 * @param 	_cbParam		[in] callback parameters.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		AUDIO_SetRendererParam
 */
SINT32 _AUDIO_SeToneDetectCb (void *_param, SINT32 _paramLen, void *_cbParam)
{
    SeEvtDetectTone *pToneDetect = (SeEvtDetectTone *) _param;
    AUD_MASTER_INFO_T *pMasterInfo = (AUD_MASTER_INFO_T *) _cbParam;
    struct aud_dev_info *alloc_dev;

    alloc_dev = AUDIO_RM_GetDevInfo (pMasterInfo->ui32AllocDev);
    if (!alloc_dev)
    {
        cfg_error ("no dev\n");
        return RET_ERROR;
    }

    if (pToneDetect->istone == 1)
        AUDIO_NotifyEvent (alloc_dev, LX_AUD_EVENT_1KHZ_TONE_ON);
    else
        AUDIO_NotifyEvent (alloc_dev, LX_AUD_EVENT_1KHZ_TONE_OFF);

    AUD_KDRV_IMC_NOTI ("Master(%d) isTone : %x.\n", alloc_dev->dev, pToneDetect->istone);
    return RET_OK;
}

/**
 * Underflow Callback function.
 * @param 	_param			[out] parameters.
 * @param 	_paramLen		[out] length of parameters.
 * @param 	_cbParam		[in] callback parameters.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		AUDIO_SetRendererParam
 */
SINT32 _AUDIO_MixerUnderflowCb (void *_param, SINT32 _paramLen, void *_cbParam)
{
    AUD_DEV_INFO_T *dev_info;
    int index;

    MixerEvtUnderflow *pUnderflow = (MixerEvtUnderflow *) _param;

    index = pUnderflow->portNum;

    if (index == MS12_RENDERER_MIXER0_IN_PORT)
        index = _gMasterInfo.mainAudioIndex;

    dev_info = AUDIO_RM_GetDeviceIndex (index, LX_AUD_DEV_TYPE_REN, LX_AUD_DEV_OUT_PCM);
    if (dev_info)
    {
        // temporary comment-out fix not playing emp after underflow.
        // AUDIO_NotifyEvent(dev_info, LX_AUD_EVENT_UNDERFLOW);
    }
    AUD_KDRV_IMC_NOTI ("Mixer Port(%d) Underflow : temp %x.\n", pUnderflow->portNum,
        pUnderflow->tmp);

    return RET_OK;
}

/**
 * DTO_A Rate Callback function for SPDIF output.
 * @param 	_param			[out] parameters.
 * @param 	_paramLen		[out] length of parameters.
 * @param 	_cbParam		[in] callback parameters.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_OpenMaster
 */
SINT32 _AUDIO_MstSpdifDtoRateCb (void *_param, int _paramLen, void *_cbParam)
{
    DtoEvtChangeDtoRate *pDtoRate = NULL;
    AUD_MASTER_INFO_T *pMasterInfo = (AUD_MASTER_INFO_T *) _cbParam;

    pDtoRate = (DtoEvtChangeDtoRate *) _param;

    if (_paramLen != sizeof (DtoEvtChangeDtoRate))
    {
        AUD_KDRV_ERROR ("Param Length Error : [Expected:%zd][Input:%d]\n",
            sizeof (DtoEvtChangeDtoRate), _paramLen);
        return RET_ERROR;
    }

    //Lock a AUDIO SPDIF Semaphore, Do not use spin lock
    mutex_lock (&pMasterInfo->spdifSemaphore);

#ifndef _AUDIO_FPGA_TEST
    //Set a decoder sampling frequency and DTO rate
    (void) MIXED_IP_AUDIO_SetSPDIFSamplingFreq (pMasterInfo->spdifSamplingFreq, pDtoRate->dto_rate);
#endif

    AUD_KDRV_DEBUG ("SPDIF DTO Rate(%d)\n", pDtoRate->dto_rate);

    //Unlock a AUDIO SPDIF Semaphore
    mutex_unlock (&pMasterInfo->spdifSemaphore);

    return RET_OK;
}

/**
 * DTO_A Rate Callback function for ARC output.
 * @param 	_param			[out] parameters.
 * @param 	_paramLen		[out] length of parameters.
 * @param 	_cbParam		[in] callback parameters.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_OpenMaster
 */
SINT32 _AUDIO_MstArcDtoRateCb (void *_param, int _paramLen, void *_cbParam)
{
    DtoEvtChangeDtoRate *pDtoRate = NULL;
    AUD_MASTER_INFO_T *pMasterInfo = (AUD_MASTER_INFO_T *) _cbParam;

    pDtoRate = (DtoEvtChangeDtoRate *) _param;

    if (_paramLen != sizeof (DtoEvtChangeDtoRate))
    {
        AUD_KDRV_ERROR ("Param Length Error : [Expected:%zd][Input:%d]\n",
            sizeof (DtoEvtChangeDtoRate), _paramLen);
        return RET_ERROR;
    }

    //Lock a AUDIO SPDIF Semaphore, Do not use spin lock
    mutex_lock (&pMasterInfo->spdifSemaphore);

#ifndef _AUDIO_FPGA_TEST
    //Set a decoder sampling frequency and DTO rate
    (void) MIXED_IP_AUDIO_SetARCSamplingFreq (pMasterInfo->arcFrameRate, pDtoRate->dto_rate);
#endif

    AUD_KDRV_DEBUG ("ARC DTO Rate(%d)\n", pDtoRate->dto_rate);

    //Unlock a AUDIO SPDIF Semaphore
    mutex_unlock (&pMasterInfo->spdifSemaphore);

    return RET_OK;
}

#ifdef SUPPORT_DTO_SPEAKER
/**
 * DTO_A Rate Callback function for SPEAKER output.
 * @param 	_param			[out] parameters.
 * @param 	_paramLen		[out] length of parameters.
 * @param 	_cbParam		[in] callback parameters.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_OpenMaster
 */
SINT32 _AUDIO_MstSpeakerDtoRateCb (void *_param, int _paramLen, void *_cbParam)
{
    DtoEvtChangeDtoRate *pDtoRate = NULL;
    AUD_MASTER_INFO_T *pMasterInfo = (AUD_MASTER_INFO_T *) _cbParam;

    pDtoRate = (DtoEvtChangeDtoRate *) _param;

    if (_paramLen != sizeof (DtoEvtChangeDtoRate))
    {
        AUD_KDRV_ERROR ("Param Length Error : [Expected:%zu][Input:%d]\n",
            sizeof (DtoEvtChangeDtoRate), _paramLen);
        return RET_ERROR;
    }

    //Lock a AUDIO SPDIF Semaphore, Do not use spin lock
    mutex_lock (&pMasterInfo->spdifSemaphore);

    //Set a decoder sampling frequency and DTO rate
    (void)
        MIXED_IP_AUDIO_SetSpeakerSamplingFreq (pMasterInfo->outCtrlMod
        [LX_AUD_MASTER_OUTPUT_SPEAKER].samplingFreq, pDtoRate->dto_rate);

    AUD_KDRV_DEBUG ("SPEAKER DTO Rate(%d)\n", pDtoRate->dto_rate);

    //Unlock a AUDIO SPDIF Semaphore
    mutex_unlock (&pMasterInfo->spdifSemaphore);

    return RET_OK;
}
#endif

static SINT32 _AUDIO_InsertModuleLastMaster (AUD_DEV_INFO_T * alloc_dev, ADEC_MODULE_TYPE modType,
    ADEC_CORE_TYPE coreType, ADEC_MODULE_ID allocMod)
{
    SINT32 retVal = RET_OK;

    cfg_info ("insert %s to %s\n", ModuleList_GetModuleName (allocMod), alloc_dev->name);

    allocMod = AUDIO_RM_AllocModule (modType, coreType, allocMod);
    if (allocMod == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", modType);
        return RET_ERROR;
    }

    retVal = AUDIO_CM_InsertModuleLast (alloc_dev, allocMod, AUD_BUFFER_TYPE_NONE);
    if (retVal < RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%s(%x)) failed(%d)!!!\n",
            ModuleList_GetModuleName (allocMod), allocMod, retVal);
        return RET_ERROR;
    }

    return retVal;
}

static SINT32 _AUDIO_AddModuleMaster (AUD_DEV_INFO_T * alloc_dev, ADEC_MODULE_TYPE modType,
    ADEC_CORE_TYPE coreType, ADEC_MODULE_ID allocMod)
{
    SINT32 retVal = RET_OK;

    retVal = AUDIO_RM_AddModule (alloc_dev, allocMod);
    if (retVal != 0)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_AddModule(%x) failed(%d)!!!\n", allocMod, retVal);
        return RET_ERROR;
    }

    allocMod = AUDIO_RM_AllocModule (modType, coreType, allocMod);
    if (allocMod == ADEC_MODULE_NOT_DEF)
    {
        AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", modType);
        return RET_ERROR;
    }

    return allocMod;
}


/**
 * Alloc Master's Modules.
 * @param 	void
 * @return 	void
 * @see		KDRV_AUDIO_OpenMaster
 */
SINT32 _AUDIO_AllocMaster (AUD_MASTER_INFO_T * pMstInfo, AUD_DEV_INFO_T * alloc_dev)
{
    SINT32 retVal = 0;
    UINT32 i;
    ADEC_MODULE_ID modOutputCtrl0 = ADEC_MODULE_OUT_CTRL_SPK;
    ADEC_MODULE_ID modOutputCtrl1 = ADEC_MODULE_OUT_CTRL_HP;
    ADEC_MODULE_ID modOutputCtrl3 = ADEC_MODULE_OUT_CTRL_IEC;
    ADEC_MODULE_ID modESOutCtrlSpdif = ADEC_MODULE_ESOUT_CTRL_IEC;
    ADEC_MODULE_ID modOutSpdif = ADEC_MODULE_OUT_SPDIF;
#ifdef SUPPORT_DTO_SPEAKER
    ADEC_MODULE_ID modDTO1 = ADEC_MODULE_DTO_1;
#endif
    ADEC_MODULE_ID modOutCtrlArc = ADEC_MODULE_OUT_CTRL_ARC;
    ADEC_MODULE_ID modESOutCtrlArc = ADEC_MODULE_ESOUT_CTRL_ARC;
    ADEC_MODULE_ID modOutArc = ADEC_MODULE_OUT_ARC;
    ADEC_MODULE_ID modDTO2 = ADEC_MODULE_DTO_2;
    ADEC_MODULE_ID modOutPCM = ADEC_MODULE_OUT_PCM;
    ADEC_MODULE_ID modOutPCMSUB = ADEC_MODULE_OUT_PCMSUB;

    ADEC_MODULE_ID modDTO0 = ADEC_MODULE_DTO_0;
#ifdef SUPPORT_HPX
    ADEC_MODULE_ID modHPX = ADEC_MODULE_HPX;
#endif
    ADEC_MODULE_ID modManager = ADEC_MODULE_NOT_DEF;
    CmCmdCreateModule createModule;
    MixCmdSetGain setMixGain;
    ADEC_MODULE_ID modDapBypass = ADEC_MODULE_BYPASS_D1;
    ADEC_MODULE_ID modEncBypass = ADEC_MODULE_BYPASS_D2;
#ifdef CONNECT_PCMCVT_MIXER0
    ADEC_MODULE_ID modPcmcvtDAP = ADEC_MODULE_PCMCVT_DAP;
    ADEC_MODULE_ID modCtrlSrcDAP = ADEC_MODULE_CTRLSRC_DAP;
    ADEC_MODULE_ID modPcmcvtMixer = ADEC_MODULE_PCMCVT_MIXER;
#endif
    ADEC_MODULE_ID modADMixer = ADEC_MODULE_MIX_D0;
    ADEC_MODULE_ID modSYSMixer = ADEC_MODULE_MIX_D1;
    ADEC_MODULE_ID modMixer1 = ADEC_MODULE_MIX_D2;
    ADEC_MODULE_ID modPcmRen = ADEC_MODULE_PCMREN_D0;
    ADEC_MODULE_ID modDDPEnc = ADEC_MODULE_ENC_P0;
    ADEC_MODULE_ID modAACEnc = ADEC_MODULE_AACENC_P0;
    ADEC_MODULE_ID modMixer0 = ADEC_MODULE_MIX_0;
    ADEC_MODULE_ID modMixer0Fader = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID modSE = ADEC_MODULE_SE_0;
    ADEC_MODULE_ID modBTSE = ADEC_MODULE_SE_1;
    ADEC_MODULE_ID modDap = ADEC_MODULE_DAP;

    gModPcmRen = ADEC_MODULE_PCMREN_P0;
    modPcmRen = ADEC_MODULE_PCMREN_P0;

    if (gbUseNewModule && gbUseDsp1NewModule)
    {
        modMixer0 = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_MIXER, ADEC_CORE_DSP1, "mixer");
        retVal = AUDIO_RM_AddModule (alloc_dev, modMixer0);

        modMixer0Fader = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_FADER, ADEC_CORE_DSP1, "fader");
        retVal = AUDIO_RM_AddModule (alloc_dev, modMixer0Fader);

        if (retVal < RET_OK)
            AUD_KDRV_ERROR ("AUDIO_RM_AddModule(0x%x) failed(0x%x)!!!\n", modMixer0Fader, retVal);
        else
            gModMixer0Fader = modMixer0Fader;

        retVal =
            AUDIO_CM_ConnectModulePort (alloc_dev, modMixer0Fader, MOD_OUT_PORT (0),
            modMixer0, MOD_IN_PORT (MS12_RENDERER_MIXER0_IN_PORT));

        AUDIO_IMC_SendCmd (ADEC_CMD_INIT, modMixer0Fader);
        AUDIO_IMC_SendCmd (ADEC_CMD_START, modMixer0Fader);
    }
    else
        retVal = _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_MIXER, ADEC_CORE_DSP1, modMixer0);

    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev, modMixer0);
    else
        gModMixer0 = modMixer0;

    if (gbUseNewModule && gbUseDsp0NewModule)
    {
        modADMixer = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_MIXER, ADEC_CORE_DSP0, "msmixer");
        retVal = AUDIO_CM_InsertModuleLast (alloc_dev, modADMixer, AUD_BUFFER_TYPE_NONE);
    }
    else
        retVal =
            _AUDIO_InsertModuleLastMaster (alloc_dev, ADEC_MOD_TYPE_MIXER, ADEC_CORE_DSP0,
            modADMixer);

    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_InsertModuleLastMaster(%x, %x) failed!!!\n", alloc_dev->dev,
            modADMixer);
    else
        gModADMixer = modADMixer;

    if (gbUseNewModule && gbUseDsp0NewModule)
    {
        modSYSMixer = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_MIXER, ADEC_CORE_DSP0, "msmixer");
        retVal = AUDIO_CM_InsertModuleLast (alloc_dev, modSYSMixer, AUD_BUFFER_TYPE_NONE);
    }
    else
        retVal =
            _AUDIO_InsertModuleLastMaster (alloc_dev, ADEC_MOD_TYPE_MIXER, ADEC_CORE_DSP0,
            modSYSMixer);

    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_InsertModuleLastMaster(%x, %x) failed!!!\n", alloc_dev->dev,
            modSYSMixer);
    else
        gModSYSMixer = modSYSMixer;

    if (gbUseNewModule)
    {
        if (gbUseDsp1NewModule)
        {
            modPcmRen =
                AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_RENDERER, ADEC_CORE_DSP1, "pcmren");
            retVal = AUDIO_CM_InsertModuleLast (alloc_dev, modPcmRen, AUD_BUFFER_TYPE_NONE);
        }
        else
            retVal =
                _AUDIO_InsertModuleLastMaster (alloc_dev, ADEC_MOD_TYPE_RENDERER,
                ADEC_CORE_DSP1, modPcmRen);
    }
    else
    {
        retVal =
            _AUDIO_InsertModuleLastMaster (alloc_dev, ADEC_MOD_TYPE_RENDERER, ADEC_CORE_DSP1,
            modPcmRen);
    }

    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_InsertModuleLastMaster(%x, %s(%x)) failed!!!\n", alloc_dev->dev,
            ModuleList_GetModuleName (modPcmRen), modPcmRen);
    else
        gModPcmRen = modPcmRen;

#ifdef CONNECT_PCMCVT_MIXER0
    if (gbUseNewModule && gbUseDsp1NewModule)
    {
        modPcmcvtMixer = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP1, "pcmcvt");
        retVal = AUDIO_CM_InsertModuleLast (alloc_dev, modPcmcvtMixer, AUD_BUFFER_TYPE_NONE);
    }
    else
        retVal =
            _AUDIO_InsertModuleLastMaster (alloc_dev, ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP1,
            modPcmcvtMixer);

    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_InsertModuleLastMaster(%x, %x) failed!!!\n", alloc_dev->dev,
            modPcmcvtMixer);
    else
        gModPcmcvtMixer = modPcmcvtMixer;

    if (gbUseNewModule && gbUseDsp1NewModule)
        retVal =
            AUDIO_CM_ConnectModulePort (alloc_dev, modPcmcvtMixer, MOD_OUT_PORT (0),
            modMixer0Fader, MOD_IN_PORT (0));
    else
        retVal =
            AUDIO_CM_ConnectModulePort (alloc_dev, modPcmcvtMixer, MOD_OUT_PORT (0),
            modMixer0, MOD_IN_PORT (MS12_RENDERER_MIXER0_IN_PORT));
    if (retVal < RET_OK)
        AUD_KDRV_ERROR
            ("AUDIO_CM_ConnectModulePort(om(%d), op(%d), im(%d), ip(%d)) failed!!!\n",
            modPcmcvtMixer, MOD_OUT_PORT (0), modMixer0,
            MOD_IN_PORT (MS12_RENDERER_MIXER0_IN_PORT));
#else
    retVal =
        AUDIO_CM_ConnectModulePort (alloc_dev, modPcmRen, MOD_OUT_PORT (0), modMixer0,
        MOD_IN_PORT (MS12_RENDERER_MIXER0_IN_PORT));
    if (retVal < RET_OK)
        AUD_KDRV_ERROR
            ("AUDIO_CM_ConnectModulePort(om(%d), op(%d), im(%d), ip(%d)) failed!!!\n",
            modPcmRen, MOD_OUT_PORT (0), modMixer0, MOD_IN_PORT (MS12_RENDERER_MIXER0_IN_PORT));
#endif
    if (gbUseNewModule && gbUseDsp0NewModule)
    {
        modMixer1 = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_MIXER, ADEC_CORE_DSP0, "mixer");
        retVal = AUDIO_RM_AddModule (alloc_dev, modMixer1);
    }
    else
        retVal = _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_MIXER, ADEC_CORE_DSP0, modMixer1);

    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev, modMixer1);
    else
        gModMixer1 = modMixer1;

    if (_gMasterInfo.ms12Certi == TRUE)
    {
        retVal =
            AUDIO_CM_ConnectModulePort (alloc_dev, modMixer1, MOD_OUT_PORT (0), modSYSMixer,
            MOD_IN_PORT (1));
    }
    else
    {
        retVal =
            AUDIO_CM_ConnectModulePort (alloc_dev, modMixer1, MOD_OUT_PORT (0), modSYSMixer,
            MOD_IN_PORT (2));
    }

    if (retVal < RET_OK)
        AUD_KDRV_ERROR
            ("AUDIO_CM_ConnectModulePort(om(%d), op(%d), im(%d), ip(%d)) failed!!!\n",
            modMixer1, MOD_OUT_PORT (0), modSYSMixer, MOD_IN_PORT (1));

    if (gbUseNewModule && gbUseDsp1NewModule)
    {
        modSE = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_SE, ADEC_CORE_DSP1, "se");
        retVal = AUDIO_RM_AddModule (alloc_dev, modSE);
    }
    else
        retVal = _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_SE, ADEC_CORE_DSP1, modSE);

    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev, modSE);
    else
        gModSE = modSE;

    if (gbUseNewModule && gbUseDsp1NewModule)
    {
        modBTSE = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_SE, ADEC_CORE_DSP1, "se");
        retVal = AUDIO_RM_AddModule (alloc_dev, modBTSE);
    }
    else
        retVal = _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_SE, ADEC_CORE_DSP1, modBTSE);

    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev, modBTSE);
    else
        gModBTSE = modBTSE;

    {
        SeCmdSetOutCh setSeOutCh = { };

        setSeOutCh.ch = DEFAULT_I2S_CH;
        AUDIO_IMC_SendCmdParam (SE_CMD_SET_OUTCH, gModBTSE, sizeof (SeCmdSetOutCh), &setSeOutCh);
    }

    AUDIO_SetDefaultSeParamIndex (LX_AUD_MASTER_SE_ID_0,
        _gMasterInfo.seParamIndex[LX_AUD_MASTER_SE_ID_0]);
    AUDIO_SetDefaultSeParamIndex (LX_AUD_MASTER_SE_ID_1,
        _gMasterInfo.seParamIndex[LX_AUD_MASTER_SE_ID_1]);

    if (gbUseNewModule && gbUseDsp1NewModule)
    {
        modDap = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_DAP, ADEC_CORE_DSP1, "dap");
        retVal = AUDIO_RM_AddModule (alloc_dev, modDap);
    }
    else
        retVal = _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_DAP, ADEC_CORE_DSP1, modDap);

    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev, modDap);
    else
        gModDap = modDap;

#ifdef CONNECT_PCMCVT_MIXER0
    if (gbUseNewModule && gbUseDsp1NewModule)
    {
        modPcmcvtDAP = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP1, "pcmcvt");
        retVal = AUDIO_RM_AddModule (alloc_dev, modPcmcvtDAP);
    }
    else
        retVal =
            _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_PCMCVT, ADEC_CORE_DSP1, modPcmcvtDAP);

    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev, modPcmcvtDAP);
    else
        gModPcmcvtDAP = modPcmcvtDAP;

    retVal =
        _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_CTRLSRC, ADEC_CORE_DSP1, modCtrlSrcDAP);
    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev,
            modCtrlSrcDAP);
#endif
#ifdef SUPPORT_HPX
    retVal = _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_HPX, ADEC_CORE_DSP1, modHPX);
    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev, modHPX);
#endif
    if (gbUseNewModule && gbUseDsp1NewModule)
    {
        modDDPEnc = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_ENCODER, ADEC_CORE_DSP1, "enc_ddp");
        retVal = AUDIO_RM_AddModule (alloc_dev, modDDPEnc);
    }
    else
    {
        modManager = AUDIO_RM_GetManagerModule (modDDPEnc);
        if (modManager != ADEC_MODULE_NOT_DEF)
        {
            createModule.module_id = modDDPEnc;
            createModule.module_param.codec_param.media_type = ADEC_MEDIA_UNKNOWN;

            AUDIO_IMC_SendCmdParam (CM_CMD_CREATE_MODULE, modManager, sizeof (CmCmdCreateModule),
                &createModule);
        }

        modDDPEnc = AUDIO_RM_AllocModule (ADEC_MOD_TYPE_ENCODER, ADEC_CORE_DSP1, modDDPEnc);
        if (modDDPEnc == ADEC_MODULE_NOT_DEF)
            AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", ADEC_MOD_TYPE_ENCODER);

        retVal = AUDIO_RM_AddModule (alloc_dev, modDDPEnc);
    }

    if (retVal != 0)
        AUD_KDRV_ERROR ("AUDIO_RM_AddModule(%d) failed(%d)!!!\n", modDDPEnc, retVal);
    else
        gModDDPEnc = modDDPEnc;

    {
        DdpEncCmdSetLegacyDDPOut setLegacyDDPOut = { };

        setLegacyDDPOut.b_legacy_ddplus_out =
            _gMasterInfo.ac3AtmosEncodeOn ? DDPENC_LEGACY_DDPOUT_OFF : DDPENC_LEGACY_DDPOUT_ON;
        AUDIO_IMC_SendCmdParam (DDPENC_CMD_SET_LEGACY_DDPLUS_OUT, gModDDPEnc,
            sizeof (DdpEncCmdSetLegacyDDPOut), &setLegacyDDPOut);
    }

    gModSpdifSelEnc = gModDDPEnc;
    gModArcSelEnc = gModDDPEnc;
    gModEarcSelEnc = gModDDPEnc;

    modManager = AUDIO_RM_GetManagerModule (modAACEnc);
    if (modManager != ADEC_MODULE_NOT_DEF)
    {
        createModule.module_id = modAACEnc;
        createModule.module_param.codec_param.media_type = ADEC_MEDIA_UNKNOWN;

        AUDIO_IMC_SendCmdParam (CM_CMD_CREATE_MODULE, modManager, sizeof (CmCmdCreateModule),
            &createModule);
    }

    modAACEnc = AUDIO_RM_AllocModule (ADEC_MOD_TYPE_ENCODER, ADEC_CORE_DSP1, modAACEnc);
    if (modAACEnc == ADEC_MODULE_NOT_DEF)
        AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", ADEC_MOD_TYPE_ENCODER);

    retVal = AUDIO_RM_AddModule (alloc_dev, modAACEnc);
    if (retVal != 0)
        AUD_KDRV_ERROR ("AUDIO_RM_AddModule(%d) failed(%d)!!!\n", modAACEnc, retVal);
    else
        gModAACEnc = modAACEnc;

    {
        AacEncCmdSetParam setAacEncParam;

        setAacEncParam.i_samp_freq = LX_AUD_SAMPLING_FREQ_48_KHZ;
        setAacEncParam.i_pcm_wd_sz = 24;        // encoder output 24 bit per sample
        setAacEncParam.i_num_chan = 10; // encoder input 10 channels(PCMREN Encoder Output).
        setAacEncParam.i_bitrate = 72000;
        setAacEncParam.i_ch_mode = 2;

        AUDIO_IMC_SendCmdParam (AACENC_CMD_SET_PARAM, modAACEnc, sizeof (AacEncCmdSetParam),
            &setAacEncParam);
    }

    // mat encoder
    {
        ADEC_MODULE_ID modMATEnc = gModMATEnc;

        modManager = AUDIO_RM_GetManagerModule (modMATEnc);
        if (modManager != ADEC_MODULE_NOT_DEF)
        {
            createModule.module_id = modMATEnc;
            createModule.module_param.codec_param.media_type = ADEC_MEDIA_UNKNOWN;

            AUDIO_IMC_SendCmdParam (CM_CMD_CREATE_MODULE, modManager, sizeof (CmCmdCreateModule),
                &createModule);
        }

        modMATEnc = AUDIO_RM_AllocModule (ADEC_MOD_TYPE_ENCODER, ADEC_CORE_DSP1, modMATEnc);
        if (modMATEnc == ADEC_MODULE_NOT_DEF)
            AUD_KDRV_ERROR ("AUDIO_RM_AllocModule[%d] failed \n", ADEC_MOD_TYPE_ENCODER);

        retVal = AUDIO_RM_AddModule (alloc_dev, modMATEnc);
        if (retVal != 0)
            AUD_KDRV_ERROR ("AUDIO_RM_AddModule(%d) failed(%d)!!!\n", modMATEnc, retVal);
        else
            gModMATEnc = modMATEnc;
    }

    if (gbUseNewModule && gbUseDsp1NewModule)
    {
        modOutputCtrl0 = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_FADER, ADEC_CORE_DSP1, "fader");
        retVal = AUDIO_RM_AddModule (alloc_dev, modOutputCtrl0);
    }
    else
        retVal =
            _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_OUTCTRL, ADEC_CORE_DSP1,
            modOutputCtrl0);
    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev,
            modOutputCtrl0);
    else
        _gMasterInfo.outCtrlMod[LX_AUD_MASTER_OUTPUT_SPEAKER].module = modOutputCtrl0;


    if (gbUseNewModule && gbUseDsp1NewModule)
    {
        modOutputCtrl1 = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_FADER, ADEC_CORE_DSP1, "fader");
        retVal = AUDIO_RM_AddModule (alloc_dev, modOutputCtrl1);
    }
    else
        retVal =
            _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_OUTCTRL, ADEC_CORE_DSP1,
            modOutputCtrl1);

    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev,
            modOutputCtrl1);
    else
        _gMasterInfo.outCtrlMod[LX_AUD_MASTER_OUTPUT_HP].module = modOutputCtrl1;

    if (gbUseNewModule && gbUseDsp1NewModule)
    {
        modOutputCtrl3 = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_FADER, ADEC_CORE_DSP1, "fader");
        retVal = AUDIO_RM_AddModule (alloc_dev, modOutputCtrl3);
    }
    else
        retVal =
            _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_OUTCTRL, ADEC_CORE_DSP1,
            modOutputCtrl3);

    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev,
            modOutputCtrl3);
    else
        _gMasterInfo.outCtrlMod[LX_AUD_MASTER_OUTPUT_SPDIF].module = modOutputCtrl3;

    if (gbUseNewModule && gbUseDsp1NewModule)
    {
        modESOutCtrlSpdif =
            AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_FADER, ADEC_CORE_DSP1, "delay");
        retVal = AUDIO_RM_AddModule (alloc_dev, modESOutCtrlSpdif);
    }
    else
        retVal =
            _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_ESOUTCTRL, ADEC_CORE_DSP1,
            modESOutCtrlSpdif);

    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev,
            modESOutCtrlSpdif);
    else
        gModESOutCtrlSpdif = modESOutCtrlSpdif;

    if (gbUseNewModule && gbUseDsp1NewModule)
    {
        modOutCtrlArc = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_FADER, ADEC_CORE_DSP1, "fader");
        retVal = AUDIO_RM_AddModule (alloc_dev, modOutCtrlArc);
    }
    else
        retVal =
            _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_OUTCTRL, ADEC_CORE_DSP1,
            modOutCtrlArc);

    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev,
            modOutCtrlArc);
    else
        _gMasterInfo.outCtrlMod[LX_AUD_MASTER_OUTPUT_ARC].module = modOutCtrlArc;

    if (gbUseNewModule && gbUseDsp1NewModule)
    {
        modESOutCtrlArc = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_FADER, ADEC_CORE_DSP1, "delay");
        retVal = AUDIO_RM_AddModule (alloc_dev, modESOutCtrlArc);
    }
    else
        retVal =
            _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_ESOUTCTRL, ADEC_CORE_DSP1,
            modESOutCtrlArc);

    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev,
            modESOutCtrlArc);
    else
        gModESOutCtrlArc = modESOutCtrlArc;

    if (gbUseNewModule && gbUseDsp1NewModule)
    {
        modOutArc = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_SINK, ADEC_CORE_DSP1, "output_arc");
        retVal = AUDIO_RM_AddModule (alloc_dev, modOutArc);
    }
    else
        retVal = _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_SINK, ADEC_CORE_DSP1, modOutArc);
    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev, modOutArc);
    else
        _gMasterInfo.adecOutMod[LX_AUD_MASTER_OUTPUT_ARC] = modOutArc;

    retVal = _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_SINK, ADEC_CORE_DSP1, modDTO2);
    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev, modDTO2);
#ifdef SUPPORT_DTO_SPEAKER
    retVal = _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_SINK, ADEC_CORE_DSP1, modDTO1);
    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev, modDTO1);
#endif
    if (gbUseNewModule && gbUseDsp1NewModule)
    {
        modOutSpdif =
            AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_SINK, ADEC_CORE_DSP1, "output_spdif");
        retVal = AUDIO_RM_AddModule (alloc_dev, modOutSpdif);
    }
    else
        retVal =
            _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_SINK, ADEC_CORE_DSP1, modOutSpdif);

    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev, modOutSpdif);
    else
        _gMasterInfo.adecOutMod[LX_AUD_MASTER_OUTPUT_SPDIF] = modOutSpdif;

    // alloc speaker output module.
    if (gbUseNewModule && gbUseDsp1NewModule)
    {
        modOutPCM =
            AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_SINK, ADEC_CORE_DSP1, "output_speaker");
        retVal = AUDIO_RM_AddModule (alloc_dev, modOutPCM);
    }
    else
        retVal = _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_SINK, ADEC_CORE_DSP1, modOutPCM);

    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev, modOutPCM);
    else
        _gMasterInfo.adecOutMod[LX_AUD_MASTER_OUTPUT_SPEAKER] = modOutPCM;

    // alloc headphone output module.
    if (gbUseNewModule && gbUseDsp1NewModule)
    {
        modOutPCMSUB = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_SINK, ADEC_CORE_DSP1, "output_hp");
        retVal = AUDIO_RM_AddModule (alloc_dev, modOutPCMSUB);
    }
    else
        retVal =
            _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_SINK, ADEC_CORE_DSP1, modOutPCMSUB);

    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev, modOutPCMSUB);
    else
        _gMasterInfo.adecOutMod[LX_AUD_MASTER_OUTPUT_HP] = modOutPCMSUB;

    retVal = _AUDIO_AddModuleMaster (alloc_dev, ADEC_MOD_TYPE_SINK, ADEC_CORE_DSP1, modDTO0);
    if (retVal < RET_OK)
        AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(%x, %x) failed!!!\n", alloc_dev->dev, modDTO0);

    //Default MIX_0 Volume is Mute On.
    if (!(gbUseNewModule && gbUseDsp1NewModule))
    {
        for (i = 0; i < MAX_IN_PORT; i++)
        {
            setMixGain.port = i;
            setMixGain.gain = 0x0;
            AUDIO_IMC_SendCmdParam (MIX_CMD_SET_GAIN, modMixer0, sizeof (MixCmdSetGain),
                &setMixGain);
        }
    }

    if (!(gbUseNewModule && gbUseDsp0NewModule))
    {
        for (i = 0; i < MAX_IN_PORT; i++)
        {
            ADEC_MODULE_ID mixer1Module = ADEC_MODULE_MIX_D2;

            setMixGain.port = i;
            setMixGain.gain = 0x0;
            AUDIO_IMC_SendCmdParam (MIX_CMD_SET_GAIN, mixer1Module, sizeof (MixCmdSetGain),
                &setMixGain);
        }
    }

    AUDIO_IMC_RegisterEvent (alloc_dev, pMstInfo, _AUDIO_MixerUnderflowCb,
        modMixer0, MIXER_EVT_UNDERFLOW, IMC_ACTION_REPEAT, 1);

    AUDIO_IMC_RegisterEvent (alloc_dev, pMstInfo, _AUDIO_SeToneDetectCb, modSE,
        SE_EVT_DETECT_TONE, IMC_ACTION_REPEAT, 1);

    // Register DTO Rate Callback function
    AUDIO_IMC_RegisterEvent (alloc_dev, pMstInfo, _AUDIO_MstSpdifDtoRateCb,
        modDTO0, DTO_EVT_CHANGE_DTO_RATE, IMC_ACTION_REPEAT, 1);
#ifdef SUPPORT_DTO_SPEAKER
    AUDIO_IMC_RegisterEvent (alloc_dev, pMstInfo, _AUDIO_MstSpeakerDtoRateCb,
        modDTO1, DTO_EVT_CHANGE_DTO_RATE, IMC_ACTION_REPEAT, 1);
#endif
    AUDIO_IMC_RegisterEvent (alloc_dev, pMstInfo, _AUDIO_MstArcDtoRateCb,
        modDTO2, DTO_EVT_CHANGE_DTO_RATE, IMC_ACTION_REPEAT, 1);

    // set Mixer D2
    {
        MixCmdSetGenMuteSignal setMixGenMuteSignal;

        setMixGenMuteSignal.enable_mute_signal_generation = 0;  // 0:disable

        AUDIO_IMC_SendCmdParam (MIX_CMD_SET_GEN_MUTE_SIGNAL, modMixer1,
            sizeof (MixCmdSetGenMuteSignal), &setMixGenMuteSignal);
    }

    //Default MIX_D2 Volume is Mute On.
    if (!(gbUseNewModule && gbUseDsp0NewModule))
    {
        for (i = 0; i < MAX_IN_PORT; i++)
        {
            setMixGain.port = i;
            setMixGain.gain = 0x0;
            AUDIO_IMC_SendCmdParam (MIX_CMD_SET_GAIN, modMixer1, sizeof (MixCmdSetGain),
                &setMixGain);
        }
    }

    AUDIO_IMC_SendCmd (ADEC_CMD_START, modMixer1);

    // initialize ad mixer port
    {
        MSMixCmdSetConfig setMSMixConfig;
        MSMixCmdSetMixingMode setMSMixMixingMode;
        MSMixCmdSetGenMuteSignal setMSMixGenMuteSignal;
        MSMixCmdSetLimiterEnable setMSMixLimiterEnable = { };

        setMSMixGenMuteSignal.enable_mute_signal_generation = 0;
        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_GEN_MUTE_SIGNAL, modADMixer,
            sizeof (MSMixCmdSetGenMuteSignal), &setMSMixGenMuteSignal);

        //Mixing mode. 0 : Stringent mode, 1 : Lenient mode, 2 : Aggregate mode
        setMSMixMixingMode.mixingMode = 2;
        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_MIXING_MODE, modADMixer,
            sizeof (MSMixCmdSetMixingMode), &setMSMixMixingMode);

        _gMasterInfo.adMixMixingMode = setMSMixMixingMode.mixingMode;

        setMSMixLimiterEnable.limiter_enable = 0;
        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_LIMITER_ENABLE, gModADMixer,
            sizeof (MSMIX_CMD_SET_LIMITER_ENABLE), &setMSMixLimiterEnable);

        setMSMixConfig.port = MOD_IN_PORT (0);
        setMSMixConfig.enable = FALSE;
        setMSMixConfig.sampling_frequency = LX_AUD_SAMPLING_FREQ_48_KHZ;
        setMSMixConfig.num_of_channel = 8;
        setMSMixConfig.bit_per_sample = 32;
        setMSMixConfig.acmod = 2;
        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_CONFIG, modADMixer, sizeof (MSMixCmdSetConfig),
            &setMSMixConfig);

        setMSMixConfig.port = MOD_IN_PORT (1);
        setMSMixConfig.enable = FALSE;
        setMSMixConfig.sampling_frequency = LX_AUD_SAMPLING_FREQ_48_KHZ;
        setMSMixConfig.num_of_channel = 8;
        setMSMixConfig.bit_per_sample = 32;
        setMSMixConfig.acmod = 0;
        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_CONFIG, modADMixer, sizeof (MSMixCmdSetConfig),
            &setMSMixConfig);
    }

    AUDIO_IMC_SendCmd (ADEC_CMD_INIT, modADMixer);
    AUDIO_IMC_SendCmd (ADEC_CMD_START, modADMixer);

#ifdef USE_MSSRC_D2
    // initialize MS12 SRC
    {
        MsSrcCmdSetParam setMsSrcParam;

        setMsSrcParam.sampling_rate = LX_AUD_SAMPLING_FREQ_48_KHZ;
        setMsSrcParam.channel = 8;
        AUDIO_IMC_SendCmdParam (MSSRC_CMD_SET_PARAM, modMSSRC, sizeof (MsSrcCmdSetParam),
            &setMsSrcParam);
    }

    AUDIO_IMC_SendCmd (ADEC_CMD_INIT, modMSSRC);
    AUDIO_IMC_SendCmd (ADEC_CMD_START, modMSSRC);
#endif
    // initialize system mixer port
    {
        MSMixCmdSetConfig setMSMixConfig;
        MSMixCmdSetMixingMode setMSMixMixingMode;

        _gMasterInfo.sysMixMixingType = 0;

        //Mixing mode. 0 : Stringent mode, 1 : Lenient mode, 2 : Aggregate mode
        setMSMixMixingMode.mixingMode = 1;
        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_MIXING_MODE, modSYSMixer,
            sizeof (MSMixCmdSetMixingMode), &setMSMixMixingMode);

        setMSMixConfig.port = MOD_IN_PORT (0);
        setMSMixConfig.enable = TRUE;
        setMSMixConfig.sampling_frequency = LX_AUD_SAMPLING_FREQ_48_KHZ;
        setMSMixConfig.num_of_channel = 8;
        setMSMixConfig.bit_per_sample = 32;
        setMSMixConfig.acmod = 7;
        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_CONFIG, modSYSMixer, sizeof (MSMixCmdSetConfig),
            &setMSMixConfig);

        setMSMixConfig.port = MOD_IN_PORT (1);
        setMSMixConfig.enable = FALSE;
        setMSMixConfig.sampling_frequency = LX_AUD_SAMPLING_FREQ_48_KHZ;
        setMSMixConfig.num_of_channel = 2;
        setMSMixConfig.bit_per_sample = 32;
        setMSMixConfig.acmod = 2;
        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_CONFIG, modSYSMixer, sizeof (MSMixCmdSetConfig),
            &setMSMixConfig);

        setMSMixConfig.port = MOD_IN_PORT (2);
        setMSMixConfig.enable = FALSE;
        setMSMixConfig.sampling_frequency = LX_AUD_SAMPLING_FREQ_48_KHZ;
        setMSMixConfig.num_of_channel = 2;
        setMSMixConfig.bit_per_sample = 32;
        setMSMixConfig.acmod = 2;
        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_CONFIG, modSYSMixer, sizeof (MSMixCmdSetConfig),
            &setMSMixConfig);
    }

    AUDIO_IMC_SendCmd (ADEC_CMD_INIT, modSYSMixer);
    AUDIO_IMC_SendCmd (ADEC_CMD_START, modSYSMixer);

    // initialize PCM Renderer
    {
        PcmRenCmdSetParam setPcmRenParam;

        setPcmRenParam.inp_channel = 8;
        setPcmRenParam.out_channel = 8;
        setPcmRenParam.drc_mode = 0;
        setPcmRenParam.dmx_mode = 0;
        AUDIO_IMC_SendCmdParam (PCMREN_CMD_SET_PARAM, modPcmRen, sizeof (PcmRenCmdSetParam),
            &setPcmRenParam);
    }

    AUDIO_IMC_SendCmd (ADEC_CMD_INIT, modPcmRen);
    AUDIO_IMC_SendCmd (ADEC_CMD_START, modPcmRen);
#ifdef CONNECT_PCMCVT_MIXER0
    {
        PcmcvtCmdSetAllfmt setPcmcvtAllfmt;

        setPcmcvtAllfmt.InFs = LX_AUD_SAMPLING_FREQ_48_KHZ;
        setPcmcvtAllfmt.InCh = 2;
        setPcmcvtAllfmt.InFormat = 32;
        setPcmcvtAllfmt.InEndian = 0;
        setPcmcvtAllfmt.InSigned = 0;
        setPcmcvtAllfmt.OutFs = LX_AUD_SAMPLING_FREQ_48_KHZ;
        setPcmcvtAllfmt.OutCh = 2;
        setPcmcvtAllfmt.OutFormat = 32;

        AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_ALLFMT, modPcmcvtMixer, sizeof (PcmcvtCmdSetAllfmt),
            &setPcmcvtAllfmt);
    }
    AUDIO_IMC_SendCmd (ADEC_CMD_INIT, modPcmcvtMixer);
    AUDIO_IMC_SendCmd (ADEC_CMD_START, modPcmcvtMixer);
#endif
    // initialize mixer port
    {
        MixCmdEnablePort mixEnable = { 0, };
        MixCmdSetExt mixSetExt = { 0, };

        mixSetExt.port = MOD_IN_PORT (MS12_RENDERER_MIXER0_IN_PORT);
        mixSetExt.wait_length = 0;

        mixSetExt.initial_mute_length = 0;

        mixSetExt.enable_auto_fade_in = FADE_IN_OUT_DISABLE;
        mixSetExt.enable_auto_fade_out = FADE_IN_OUT_DISABLE;

        mixSetExt.fade_length_in_bit = FADE_LENGTH_DEFAULT;
        mixSetExt.init_delay_length = 0;

        AUDIO_IMC_SendCmdParam (MIX_CMD_SET_EXT, modMixer0, sizeof (MixCmdSetExt), &mixSetExt);

        if (!(gbUseNewModule && gbUseDsp1NewModule))
        {
            setMixGain.port = MOD_IN_PORT (MS12_RENDERER_MIXER0_IN_PORT);
            setMixGain.gain = 0x800000;

            AUDIO_IMC_SendCmdParam (MIX_CMD_SET_GAIN, modMixer0, sizeof (MixCmdSetGain),
                &setMixGain);
        }

        mixEnable.port = MOD_IN_PORT (MS12_RENDERER_MIXER0_IN_PORT);
        mixEnable.enable = TRUE;

        AUDIO_IMC_SendCmdParam (MIX_CMD_ENABLE_PORT, modMixer0, sizeof (MixCmdEnablePort),
            &mixEnable);
    }

    // set dap.
    {
        DapCmdSetChannel setDapChannel;

        setDapChannel.nChannelInBuf = 8;
        setDapChannel.nChannelOutBuf = 2;
        setDapChannel.ACModeInput = DAP_ACMOD_STEREO;
        AUDIO_IMC_SendCmdParam (DAP_CMD_SET_CHANNEL, modDap, sizeof (DapCmdSetChannel),
            &setDapChannel);

        AUD_KDRV_DEBUG ("inchannel:%d.\n", setDapChannel.nChannelInBuf);
    }
    AUDIO_IMC_SendCmd (ADEC_CMD_START, modMixer0);

    {
        AisoundCmdSetBaseAddr aiseParamAddr;
        AisoundCmdSetNumInpCh aiseChConfig;

        gModAISE =
            AUDIO_RM_AllocModule (ADEC_MOD_TYPE_AISOUND, ADEC_CORE_DSP1, ADEC_MODULE_AISOUND);
        retVal = AUDIO_RM_AddModule (alloc_dev, gModAISE);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("_AUDIO_AddModuleMaster(AISE, %x) failed!!!\n", gModAISE);
            return ADEC_MODULE_NOT_DEF;
        }

        // set base address of parameters
        aiseParamAddr.addr = pstMemCfgAud->se_memory_base;
        AUDIO_IMC_SendCmdParam (AISOUND_CMD_SET_ADDR_BASE_PARAM, gModAISE,
            sizeof (AisoundCmdSetBaseAddr), &aiseParamAddr);

        // set input channels
        if (_gMasterInfo.disabledATMOSNoti == TRUE)
            aiseChConfig.num_channels = 6;
        else
            aiseChConfig.num_channels = 8;
        AUDIO_IMC_SendCmdParam (AISOUND_CMD_SET_NUM_INP_CH, gModAISE,
            sizeof (AisoundCmdSetNumInpCh), &aiseChConfig);
    }

    return RET_OK;
}

/**
 * Set output connect config.
 * @see
*/
SINT32 AUDIO_SetOutputConnectConfig (LX_AUD_MASTER_OUTPUT_CONNECT_CONFIG_T * pOutputConnectConfig)
{
    BOOLEAN isConfigChanged;

    if (pOutputConnectConfig == NULL)
    {
        AUD_KDRV_ERROR ("pOutputConnectIndexConfig is NULL\n");
        return RET_ERROR;
    }

    // SPDIF only
#ifndef ENABLE_NETFLIX_DELAY_ADJUST     //SPDIF, ARC Decoder Offset Setting(2017.07.21)
    if (pOutputConnectConfig->output != LX_AUD_MASTER_OUTPUT_SPDIF)
    {
        AUD_KDRV_ERROR ("Invalid Output(%d)\n", pOutputConnectConfig->output);
        return RET_ERROR;
    }
#endif

    // decoder path only
    if (pOutputConnectConfig->ui32Index >= DEV_DEC_NUM)
    {
        AUD_KDRV_ERROR ("Invalid index(%u)\n", pOutputConnectConfig->ui32Index);
        return RET_ERROR;
    }

    AUD_MAS_LOCK ();

    if (_gMasterInfo.outputConnectConfig[pOutputConnectConfig->output]
        [pOutputConnectConfig->ui32Index] != pOutputConnectConfig->ui32IsConnect)
        isConfigChanged = TRUE;
    else
        isConfigChanged = FALSE;

    _gMasterInfo.outputConnectConfig[pOutputConnectConfig->
        output][pOutputConnectConfig->ui32Index] = pOutputConnectConfig->ui32IsConnect;

    if (isConfigChanged == TRUE)
    {
        /* If SPDIF output connect index is changed, notify media framework */
        // SPDIF only
#ifndef ENABLE_NETFLIX_DELAY_ADJUST     //SPDIF, ARC Decoder Offset Setting(2017.07.21)
        if (pOutputConnectConfig->output == LX_AUD_MASTER_OUTPUT_SPDIF)
#endif
        {
            struct aud_renderer_info *info =
                KDRV_AUDIO_GetRendererInfoIndex (pOutputConnectConfig->ui32Index);

            if (info && info->alloc_dev && (info->renderParam.input == LX_AUD_INPUT_SYSTEM))
            {
                AUDIO_NotifyEvent (info->alloc_dev, LX_AUD_EVENT_OUTPUT_CONNECT_CHANGED);
            }
        }
    }

    AUD_MAS_UNLOCK ();

    AUD_KDRV_PRINT
        ("AUDIO_SetOutputConnectConfig(output:%d, index:%u, isConnect:%u)\n",
        pOutputConnectConfig->output, pOutputConnectConfig->ui32Index,
        pOutputConnectConfig->ui32IsConnect);

    return RET_OK;
}

/**
 * Get output connect config.
 * @see
*/
SINT32 AUDIO_GetOutputConnectConfig (LX_AUD_MASTER_OUTPUT_CONNECT_CONFIG_T * pOutputConnectConfig)
{
    if (pOutputConnectConfig == NULL)
    {
        AUD_KDRV_ERROR ("pOutputConnectIndexConfig is NULL\n");
        return RET_ERROR;
    }

    // SPDIF only
#ifndef ENABLE_NETFLIX_DELAY_ADJUST     //SPDIF, ARC Decoder Offset Setting(2017.07.21)
    if (pOutputConnectConfig->output != LX_AUD_MASTER_OUTPUT_SPDIF)
    {
        AUD_KDRV_ERROR ("Invalid Output(%d)\n", pOutputConnectConfig->output);
        return RET_ERROR;
    }
#endif

    // decoder path only
    if (pOutputConnectConfig->ui32Index >= DEV_DEC_NUM)
    {
        AUD_KDRV_ERROR ("Invalid index(%u)\n", pOutputConnectConfig->ui32Index);
        return RET_ERROR;
    }

    pOutputConnectConfig->ui32IsConnect =
        _gMasterInfo.outputConnectConfig[pOutputConnectConfig->
        output][pOutputConnectConfig->ui32Index];

    return RET_OK;
}

/**
 * Get EARC output info.
 * @see
*/
SINT32 AUDIO_GetEarcOutputInfo (LX_AUD_MASTER_EARC_OUTPUT_INFO_T * pEarcOutputInfo)
{
    AUD_MASTER_INFO_T *pMasterInfo = NULL;

    if (pEarcOutputInfo == NULL)
    {
        AUD_KDRV_ERROR ("pEarcOutputInfo is NULL\n");
        return RET_ERROR;
    }

    pMasterInfo = &_gMasterInfo;

    pEarcOutputInfo->earc_onoff = pMasterInfo->earcOnOff;
    pEarcOutputInfo->set_type = pMasterInfo->earcOutputType.set_type;
    pEarcOutputInfo->codec_type = pMasterInfo->earcOutputType.codec_type;
    pEarcOutputInfo->channel_num = pMasterInfo->earcOutputType.channel_num;
    pEarcOutputInfo->sample_rate = pMasterInfo->earcOutputType.sample_rate;
    pEarcOutputInfo->mix_option = pMasterInfo->earcOutputType.mix_option;

    return RET_OK;
}

void AUDIO_SetDDPLockingMode_Locked (BOOLEAN bIsChannelLockingEnable)
{
    DdpEncCmdSetChLockingMode setDdpEncChLockingMode = { 0, };

    setDdpEncChLockingMode.ch_lock_mode = bIsChannelLockingEnable;      // 5.1 Locked
    AUDIO_IMC_SendCmdParam (DDPENC_CMD_SET_CH_LOCKING_MODE, ADEC_MODULE_ENC_P0,
        sizeof (DdpEncCmdSetChLockingMode), &setDdpEncChLockingMode);
}

void AUDIO_SetATMOSLockingMode_Locked (BOOLEAN bIsATMOSLockingEnable)
{
    DdpEncCmdSetAtmosLockingMode setDdpEncAtmosLockingMode = { 0, };

    setDdpEncAtmosLockingMode.atmos_lock_mode = bIsATMOSLockingEnable;  // ATMOS Locked
    AUDIO_IMC_SendCmdParam (DDPENC_CMD_SET_ATMOS_LOCKING_MODE, ADEC_MODULE_ENC_P0,
        sizeof (DdpEncCmdSetAtmosLockingMode), &setDdpEncAtmosLockingMode);
    _gMasterInfo.isATMOSLockingEnable = bIsATMOSLockingEnable;
}

/**
 * Set Dolby OTT Mode for Encoder Module.
 * @see
*/
SINT32 AUDIO_SetDDPLockingMode (BOOLEAN bIsChannelLockingEnable)
{
    AUD_MAS_LOCK ();

    AUDIO_SetDDPLockingMode_Locked (bIsChannelLockingEnable);

    AUD_MAS_UNLOCK ();

    AUD_KDRV_DEBUG ("AUDIO_SetDDPLockingMode(ChannelLocking:%d)\n", bIsChannelLockingEnable);

    return RET_OK;
}

/**
 * Set Dolby OTT Mode.
 * @see
*/
SINT32 AUDIO_SetDolbyOTTMode (LX_AUD_MASTER_DOLBY_OTT_MODE_T * setOTTMode)
{
    MSMixCmdSetLimiterEnable setMsMixLimiterEnable;
    MSMixCmdSetMixingMode setMSMixMixingMode;

    AUD_MAS_LOCK ();

    if (!setOTTMode->bIsOTTEnable && setOTTMode->bIsATMOSLockingEnable)
    {
        AUD_KDRV_ERROR ("Invalid param(ch_lock:%d, atmos_lock:%d)\n", setOTTMode->bIsOTTEnable,
            setOTTMode->bIsATMOSLockingEnable);

        AUD_MAS_UNLOCK ();

        return RET_ERROR;
    }

    if (setOTTMode->bIsOTTEnable)
    {
        // initialize ddp encoder.
        _gMasterInfo.ddpEncoderAcmod = 2;
        _gMasterInfo.ddpEncoderAtmos = false;

        AUDIO_SetDDPLockingMode_Locked (TRUE);
        AUDIO_SetATMOSLockingMode_Locked (setOTTMode->bIsATMOSLockingEnable);

        // limiter On시 ADMIXER내부에 buffering된 data로 Pop Noise 출력됨.
        // OTTMODE가 아니면 설정이 되지 않도록 수정.
        // 2018.09.05 by wonchang.shin
        setMsMixLimiterEnable.limiter_enable = 1;
        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_LIMITER_ENABLE, gModADMixer,
            sizeof (MSMIX_CMD_SET_LIMITER_ENABLE), &setMsMixLimiterEnable);
    }
    else
    {
        AUDIO_SetDDPLockingMode_Locked (FALSE);
        AUDIO_SetATMOSLockingMode_Locked (FALSE);

        setMsMixLimiterEnable.limiter_enable = 0;
        AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_LIMITER_ENABLE, gModADMixer,
            sizeof (MSMIX_CMD_SET_LIMITER_ENABLE), &setMsMixLimiterEnable);
    }

    setMSMixMixingMode.mixingMode = _gMasterInfo.adMixMixingMode;
    AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_MIXING_MODE, gModADMixer,
        sizeof (MSMixCmdSetMixingMode), &setMSMixMixingMode);

    _gMasterInfo.isOTTEnabled = setOTTMode->bIsOTTEnable;

    AUD_MAS_UNLOCK ();

    AUD_KDRV_DEBUG ("AUDIO_SetDolbyOTTMode(OTT:%d, ATMOS:%d)\n", setOTTMode->bIsOTTEnable,
        setOTTMode->bIsATMOSLockingEnable);

    return RET_OK;
}
