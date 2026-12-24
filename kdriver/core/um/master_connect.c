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

#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/vmalloc.h>
#include <linux/wait.h>

#include "audio_cfg.h"
#include "audio_drv.h"
#include "hal.h"

#include "audio_imc_func.h"
#include "audio_buffer.h"

#include "master.h"
#include "debug.h"
#include "manager.h"
#include "decoder.h"
#include "renderer.h"
#include "hal_mixedIP.h"
#include "hdmi_kapi.h"

#include "log.h"

#define con_trace(fmt,args...)	logm_trace(aud_master,fmt,##args)
#define con_debug(fmt,args...)	logm_debug(aud_master,fmt,##args)
#define con_info(fmt,args...)	logm_info(aud_master,fmt,##args)
#define con_noti(fmt,args...)	logm_noti(aud_master,fmt,##args)
#define con_error(fmt,args...)	logm_error(aud_master,fmt,##args)

extern struct mutex _gMasterSema;       // Master semaphore
#define AUD_MAS_LOCK()			mutex_lock(&_gMasterSema)
#define AUD_MAS_UNLOCK()		mutex_unlock(&_gMasterSema)

#define	RET_OK_ALREADY_CONNECTED			1       ///< success
#define	RET_OK_ALREADY_DISCONNECTED			3       ///< success
#define	RET_OK_OTHER_CONNECTED				4       ///< success

#define ENCODER_CONNECTION_COUNT			0
#define ENCODER_DISCONNECTION_COUNT			1

/*----------------------------------------------------------------------------------------
	Extern Variables
----------------------------------------------------------------------------------------*/
extern LX_AUD_KDRV_T g_AudKdrv;
extern UINT32 g_DuringReset;
extern AUD_MASTER_INFO_T _gMasterInfo;

// DTO Rate
extern LX_AUD_CLOCK_SRC_T g_setSpdifClockSrc;
extern LX_AUD_CLOCK_SRC_T g_setArcClockSrc;
#ifdef SUPPORT_DTO_SPEAKER
extern LX_AUD_CLOCK_SRC_T g_setSpeakerClockSrc;
#endif

extern ADEC_MODULE_ID gModPcmRen;
extern ADEC_MODULE_ID gModDDPEnc;
extern ADEC_MODULE_ID gModAACEnc;
extern int gModMATEnc;
extern ADEC_MODULE_ID gModSpdifSelEnc;
extern ADEC_MODULE_ID gModArcSelEnc;
extern ADEC_MODULE_ID gModMixer0;
extern ADEC_MODULE_ID gModAISE;
extern ADEC_MODULE_ID gModSE;
extern ADEC_MODULE_ID gModESOutCtrlSpdif;
extern ADEC_MODULE_ID gModESOutCtrlArc;
extern ADEC_MODULE_ID gModPcmcvtDAP;

static LX_AUD_MASTER_IEC_OUT_ENCODED_T _gAudPreSpdifIecOutEncodedType =
    LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;
static LX_AUD_MASTER_IEC_OUT_ENCODED_T _gAudPreArcIecOutEncodedType =
    LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;

/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/
#ifdef CHIP_NAME_e60
bool gbConnectingOutput[LX_AUD_MASTER_OUTPUT_MAX];
#endif

extern SINT32 AUDIO_SetDelay (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_DELAY_T * pDelayConfig);
extern int KDRV_HDMI21_HAL_Rx_GetAudioChannelStatusInfo (UINT8 port,
    LX_HDMI_AUDIO_INFO_CHANNEL_STATUS_T * pHdmiAudioInfoChannelStatus, int size);
extern SINT32 AUDIO_SetEarcOnOff (AUD_MASTER_INFO_T * pMasterInfo, BOOLEAN bOnOff);
extern void _AUDIO_SetDdpEncoderParams (enum DDPENC_MODE encoderMode, UINT32 acmod, bool bIsATMOS);

static ADEC_MODULE_ID _AUDIO_DisconnectOutput_FindConnectModule (AUD_MASTER_INFO_T * pMasterInfo,
    AUD_DEV_INFO_T * connect_dev, LX_AUD_MASTER_OUTPUT_T output);
SINT32 AUDIO_DisconnectOutputIndex (AUD_DEV_INFO_T * connect_dev, UINT32 index,
    LX_AUD_MASTER_OUTPUT_T output);

/**
 * Force to Disconnect other device to Master Outputs.
 * @see
*/
SINT32 AUDIO_ForceDisconnectOutputIndex (AUD_DEV_INFO_T * connect_dev, UINT32 index,
    LX_AUD_MASTER_OUTPUT_T output, BOOLEAN bForce)
{
    AUD_MASTER_INFO_T *pMasterInfo = &_gMasterInfo;
    SINT32 retVal = RET_OK;

    if (bForce == TRUE)
        retVal = AUDIO_DisconnectOutputIndex (connect_dev, index, output);
    else
    {
        if (((output == LX_AUD_MASTER_OUTPUT_SPDIF)
                && (pMasterInfo->spdifOutputFormat == LX_AUD_MASTER_IEC_OUT_ES))
            || ((output == LX_AUD_MASTER_OUTPUT_ARC)
                && (pMasterInfo->arcOutputFormat == LX_AUD_MASTER_IEC_OUT_ES)))
            retVal = AUDIO_DisconnectOutputIndex (connect_dev, index, output);
    }

    return retVal;
}

/**
 * Check if Other Output uses SE module.
 * @param 	output			[in] setting output.
 * @return 	bUseSe.
 * @see		AUDIO_ConnectOutput(), AUDIO_DisconnectOutput()
 */
static bool _AUDIO_CheckUseSE (LX_AUD_MASTER_OUTPUT_T output)
{
    SINT32 i;
    bool bUseSe = FALSE;

    for (i = 0; i < LX_AUD_MASTER_OUTPUT_MAX; i++)
    {
        if (i != output)
        {
            if (_gMasterInfo.outCtrlMod[i].ui32UseSE == TRUE)
            {
                bUseSe = TRUE;
                break;
            }
        }
    }

    AUD_KDRV_DEBUG ("Other Output(%d) uses SE(bUseSe=%d)\n", i, bUseSe);

    return bUseSe;
}

/**
 * Check if Other Output uses DAP module.
 * @param 	output			[in] setting output.
 * @return 	bUseDAP.
 * @see		AUDIO_ConnectOutput(), AUDIO_DisconnectOutput()
 */
static bool _AUDIO_CheckUseDAP (LX_AUD_MASTER_OUTPUT_T output)
{
    SINT32 i;
    bool bUseDAP = FALSE;

    for (i = 0; i < LX_AUD_MASTER_OUTPUT_MAX; i++)
    {
        if (i != output)
        {
            if (_gMasterInfo.outCtrlMod[i].ui32UseDAP == TRUE)
            {
                bUseDAP = TRUE;
                break;
            }
        }
    }

    AUD_KDRV_DEBUG ("Other Output(%d) uses DAP(bUseDAP=%d).\n", i, bUseDAP);

    return bUseDAP;
}

/**
 * Check if Other Output uses AISE module.
 * @param 	output			[in] setting output.
 * @return 	bUseAISE.
 * @see		AUDIO_ConnectOutput(), AUDIO_DisconnectOutput()
 */
static bool _AUDIO_CheckUseAISE (LX_AUD_MASTER_OUTPUT_T output)
{
    SINT32 i;
    bool bUseAISE = FALSE;

    for (i = 0; i < LX_AUD_MASTER_OUTPUT_MAX; i++)
    {
        if (i != output)
        {
            if (_gMasterInfo.outCtrlMod[i].ui32UseAISE == TRUE)
            {
                bUseAISE = TRUE;
                break;
            }
        }
    }

    AUD_KDRV_DEBUG ("Other Output(%d) uses AISE(bUseAISE=%d)\n", i, bUseAISE);

    return bUseAISE;
}

SINT32 _AUDIO_ConnectOutput_Disconnect (AUD_MASTER_INFO_T * pMasterInfo,
    AUD_DEV_INFO_T * connect_dev, LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T * pConnectOutput)
{
    UINT32 index = pConnectOutput->ui32Index;
    LX_AUD_MASTER_OUTPUT_T output = pConnectOutput->output;
    UINT32 bUseSE = pConnectOutput->ui32UseSE;
    UINT32 bUseDAP = pConnectOutput->ui32UseDAP;
    UINT32 bUseVX = pConnectOutput->ui32UseVX;
    UINT32 bUseAISE = pConnectOutput->ui32UseAISE;
    AUD_OUT_CTRL_MODULE_T *pOutCtrlMod = &(pMasterInfo->outCtrlMod[output]);
    AUD_MOD_INFO_T *pOutCtrlModInfo = NULL;
    UINT32 i = 0;

    if (connect_dev == NULL)
    {
        AUD_KDRV_DEBUG_TMP ("connect_dev is NULL.\n");
        return RET_ERROR;
    }

    if (pOutCtrlMod->connect_dev != connect_dev)
    {
        AUD_KDRV_DEBUG_TMP ("Other device(%p.%d) is already connected to %d.\n",
            pOutCtrlMod->connect_dev, connect_dev->dev, output);

        // check if there is one or more module connected in input port.
        if (connect_dev->devOutType == LX_AUD_DEV_OUT_ES)
        {
            if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
                pOutCtrlModInfo = AUDIO_RM_GetModuleInfo (gModESOutCtrlSpdif);
            else                //if (output == LX_AUD_MASTER_OUTPUT_ARC)
                pOutCtrlModInfo = AUDIO_RM_GetModuleInfo (gModESOutCtrlArc);
        }
        else
            pOutCtrlModInfo = AUDIO_RM_GetModuleInfo (pOutCtrlMod->module);

        if (pOutCtrlModInfo == NULL)
        {
            AUD_KDRV_DEBUG_TMP ("pOutCtrlModInfo is NULL.\n");
            return RET_ERROR;
        }

        for (i = 0; i < pOutCtrlModInfo->numInPort; i++)
        {
            if (pOutCtrlModInfo->inPort[i].mod != ADEC_MODULE_NOT_DEF)
                break;
        }

        if ((i >= pOutCtrlModInfo->numInPort) ||        // there is no module connected in input port.
            (connect_dev->index == _gMasterInfo.mainAudioIndex
                && connect_dev->devType == LX_AUD_DEV_TYPE_REN)
            || (index == _gMasterInfo.mainAudioIndex))
        {
            //AUDIO_DisconnectOutputIndex(pOutCtrlMod->connect_dev, pOutCtrlMod->ui32ConnectIndex, output);
            AUDIO_ForceDisconnectOutputIndex (pOutCtrlMod->connect_dev,
                pOutCtrlMod->ui32ConnectIndex, output, TRUE);
        }
        else
        {
            AUD_KDRV_DEBUG_TMP ("main index(%d) is same(%d:%d).\n", _gMasterInfo.mainAudioIndex,
                connect_dev->index, connect_dev->index);
            return RET_ERROR;
        }
    }
    else
    {
        if (((output == LX_AUD_MASTER_OUTPUT_SPDIF)
                && (_gAudPreSpdifIecOutEncodedType !=
                    pMasterInfo->spdifIecOutEncodedType))
            || ((output == LX_AUD_MASTER_OUTPUT_ARC)
                && (_gAudPreArcIecOutEncodedType != pMasterInfo->arcIecOutEncodedType))
            || ((pOutCtrlMod->connect_dev == connect_dev)
                && (connect_dev->devOutType == LX_AUD_DEV_OUT_ES))
            || (pOutCtrlMod->ui32UseSE != bUseSE) || (pOutCtrlMod->ui32UseDAP != bUseDAP)
            || (pOutCtrlMod->ui32UseVX != bUseVX) || (pOutCtrlMod->ui32UseAISE != bUseAISE))
        {
            //AUDIO_DisconnectOutputIndex(pOutCtrlMod->connect_dev, pOutCtrlMod->ui32ConnectIndex, output);
            AUDIO_ForceDisconnectOutputIndex (pOutCtrlMod->connect_dev,
                pOutCtrlMod->ui32ConnectIndex, output, TRUE);
        }
    }
    return RET_OK;
}

SINT32 _AUDIO_ConnectOutput_CheckParams (AUD_MASTER_INFO_T * pMasterInfo,
    AUD_DEV_INFO_T * connect_dev, LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T * pConnectOutput)
{
    UINT32 index = pConnectOutput->ui32Index;
    LX_AUD_MASTER_OUTPUT_T output = pConnectOutput->output;
    SINT32 retVal = RET_OK;
    AUD_OUT_CTRL_MODULE_T *pOutCtrlMod = &(pMasterInfo->outCtrlMod[output]);

    if (connect_dev == NULL)
    {
        con_error ("AUDIO_RM_GetDevInfo failed.\n");
        return RET_ERROR;
    }

    if (index == DEFAULT_DEV_INDEX)
    {
        AUD_KDRV_DEBUG_TMP ("this index(%u) is default index. work old version.\n", index);
    }
    else if ((index != _gMasterInfo.mainAudioIndex && index != DEFAULT_IEC_OUTPUT_INDEX)
        && (output == LX_AUD_MASTER_OUTPUT_SPDIF || output == LX_AUD_MASTER_OUTPUT_ARC))
    {
        if (pMasterInfo->isOTTEnabled == FALSE)
        {
            con_error ("index(%u) is not main index(%d) nor defualt PCM index(%d)\n", index,
                _gMasterInfo.mainAudioIndex, DEFAULT_IEC_OUTPUT_INDEX);
            return RET_ERROR;
        }
    }
    else if ((index == DEFAULT_IEC_OUTPUT_INDEX) && (output == LX_AUD_MASTER_OUTPUT_SPDIF
            || output == LX_AUD_MASTER_OUTPUT_ARC))
    {
        if (pOutCtrlMod->connect_dev)
        {
            con_error ("Connect PCM(auto): Other device(%d.%d) is already connected to %d.\n",
                pOutCtrlMod->connect_dev->dev, connect_dev->dev, output);
            return RET_ERROR;
        }
    }

    if (pOutCtrlMod->connect_dev)
    {
        retVal = _AUDIO_ConnectOutput_Disconnect (pMasterInfo, connect_dev, pConnectOutput);
        if (retVal != RET_OK)
            return RET_ERROR;
    }
    if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
    {
        if (pOutCtrlMod->connect_dev &&
            pOutCtrlMod->connect_dev->dev == LX_AUD_DEV_MAS0
            && _gAudPreSpdifIecOutEncodedType == pMasterInfo->spdifIecOutEncodedType)
        {
            con_info ("SpdifIecOutEncodedType(Pre:%d, Cur:%d) \n",
                _gAudPreSpdifIecOutEncodedType, pMasterInfo->spdifIecOutEncodedType);
            return RET_OK_ALREADY_CONNECTED;
        }
    }
    else if (output == LX_AUD_MASTER_OUTPUT_ARC)
    {
        if (pOutCtrlMod->connect_dev &&
            pOutCtrlMod->connect_dev->dev == LX_AUD_DEV_MAS0
            && _gAudPreArcIecOutEncodedType == pMasterInfo->arcIecOutEncodedType)
        {
            con_info ("ArcIecOutEncodedType(Pre:%d,Cur:%d) \n",
                _gAudPreArcIecOutEncodedType, pMasterInfo->arcIecOutEncodedType);
            return RET_OK_ALREADY_CONNECTED;
        }
    }
    return RET_OK;
}

ADEC_MODULE_ID _AUDIO_ConnectOutput_FindOutModule (AUD_MASTER_INFO_T *
    pMasterInfo, AUD_DEV_INFO_T * connect_dev, LX_AUD_MASTER_OUTPUT_T output)
{
    ADEC_MODULE_ID outModule = _gMasterInfo.adecOutMod[LX_AUD_MASTER_OUTPUT_SPDIF];

    if (output >= LX_AUD_MASTER_OUTPUT_MAX)
    {
        AUD_KDRV_ERROR ("output(%d) is invalid.\n", output);
        return RET_ERROR;
    }

    outModule = _gMasterInfo.adecOutMod[output];

    if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
    {
        SpdifCmdSetIec958valid setIec958Valid = { };

        // Set Iec958 Valid
        if (connect_dev->devOutType == LX_AUD_DEV_OUT_ES)
        {
            setIec958Valid.value = 1;   //AC3, AAC audio codec.
        }
        else
        {
            if (connect_dev->devType == LX_AUD_DEV_TYPE_MAS)
            {
                if ((pMasterInfo->spdifIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DD)
                    || (pMasterInfo->spdifIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DDP)
                    || (pMasterInfo->spdifIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_AAC)
                    || (pMasterInfo->spdifIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_MAT))
                    setIec958Valid.value = 1;
                else
                    setIec958Valid.value = 0;
            }
        }
        AUDIO_IMC_SendCmdParam (SPDIF_CMD_SET_IEC958VALID, outModule,
            sizeof (SpdifCmdSetIec958valid), &setIec958Valid);
    }

    if (output == LX_AUD_MASTER_OUTPUT_ARC)
    {
        ArcCmdSetIec958valid setArcIec958Valid = { };
        ArcCmdSetbypass setArcBypass = { };
        ArcCmdSetIecChannel setArcIecChannel = { };

        // Set Iec958 Valid
        if (connect_dev->devOutType == LX_AUD_DEV_OUT_ES)
        {
            LX_AUD_GET_DECODED_INFO_T decInfo = { };

            setArcIec958Valid.value = 1;

            decInfo.ui32DecoderNum = connect_dev->index;

            KDRV_AUDIO_GetDecodedInfo (&decInfo);

#ifdef HAVE_EARC
            if (decInfo.input >= LX_AUD_INPUT_HDMI0 && decInfo.input <= LX_AUD_INPUT_HDMI3)
            {
                UINT8 port = 0;
                LX_HDMI_AUDIO_INFO_CHANNEL_STATUS_T hdmiAudioInfoChannelStatus = { };
                struct aud_decoder_info *pDecInfo = NULL;

                port = decInfo.input - LX_AUD_INPUT_HDMI0;
                KDRV_HDMI21_HAL_Rx_GetAudioChannelStatusInfo (port, &hdmiAudioInfoChannelStatus,
                    sizeof (LX_HDMI_AUDIO_INFO_CHANNEL_STATUS_T));
                MIXED_IP_AUDIO_SetEarcChannelStatus (&hdmiAudioInfoChannelStatus);

                pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (connect_dev->index);
                if (pDecInfo != NULL)
                {
                    if (pDecInfo->decParam.codecType == LX_AUD_CODEC_PCM)
                    {
                        if (pDecInfo->decParam.pcmInfo.ui32NumberOfChannel > 2)
                        {
                            setArcIecChannel.ch = 8;
                            pMasterInfo->arcEsOutCtrlCh = 8;
                        }
                        else
                        {
                            setArcIecChannel.ch = 2;
                            pMasterInfo->arcEsOutCtrlCh = 2;
                        }
                    }
                    else if (pDecInfo->decParam.codecType == LX_AUD_CODEC_MAT)
                    {
                        setArcIecChannel.ch = 8;
                        pMasterInfo->arcEsOutCtrlCh = 8;
                    }
                    else
                    {
                        setArcIecChannel.ch = 2;
                        pMasterInfo->arcEsOutCtrlCh = 2;
                    }

                    if (pDecInfo->decParam.codecType == LX_AUD_CODEC_PCM)
                        pMasterInfo->arcOutModeFormat = 0;      // PCM
                    else
                        pMasterInfo->arcOutModeFormat = 1;      // ES

                    if (pDecInfo->decParam.codecType == LX_AUD_CODEC_PCM)
                        setArcIec958Valid.value = 0;
                }

                setArcBypass.sw_bypass = 1;
                AUD_KDRV_DEBUG ("index:%d, input:%d, codec:%d, iec958:%d\n", connect_dev->index,
                    decInfo.input, pDecInfo->decParam.codecType, setArcIec958Valid.value);
            }
            else
            {
                setArcBypass.sw_bypass = 0;
                pMasterInfo->arcOutModeFormat = 1;      // ES
                setArcIecChannel.ch = 2;
                pMasterInfo->arcEsOutCtrlCh = 2;
                AUD_KDRV_DEBUG ("index:%d, input:%d, iec958:%d\n", connect_dev->index,
                    decInfo.input, setArcIec958Valid.value);
            }
#endif
        }
        else
        {
            if (connect_dev->devType == LX_AUD_DEV_TYPE_MAS)
            {
                if ((pMasterInfo->arcIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DD)
                    || (pMasterInfo->arcIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DDP)
                    || (pMasterInfo->arcIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_AAC)
                    || (pMasterInfo->arcIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_MAT))
                {
                    setArcIec958Valid.value = 1;
                    pMasterInfo->arcOutModeFormat = 1;  // ES
                }
                else
                {
                    setArcIec958Valid.value = 0;
                    pMasterInfo->arcOutModeFormat = 0;  // PCM
                }
            }
            else
            {
                setArcIec958Valid.value = 0;
                pMasterInfo->arcOutModeFormat = 0;      // PCM
            }

            setArcBypass.sw_bypass = 0;
            setArcIecChannel.ch = 2;
            pMasterInfo->arcEsOutCtrlCh = 2;
            AUD_KDRV_DEBUG ("iec958:%d\n", setArcIec958Valid.value);
        }

        AUD_KDRV_DEBUG ("iec958:%d bypass:%d setArcIecChannel.ch:%d\n", setArcIec958Valid.value,
            setArcBypass.sw_bypass, setArcIecChannel.ch);

        AUDIO_IMC_SendCmdParam (ARC_CMD_SET_IEC958VALID, outModule, sizeof (ArcCmdSetIec958valid),
            &setArcIec958Valid);
        AUDIO_IMC_SendCmdParam (ARC_CMD_SET_BYPASS, outModule, sizeof (ArcCmdSetbypass),
            &setArcBypass);
        AUDIO_IMC_SendCmdParam (ARC_CMD_SET_IEC_CHANNEL, outModule, sizeof (ArcCmdSetIecChannel),
            &setArcIecChannel);
#ifdef HAVE_EARC
        MIXED_IP_AUDIO_SetEarcChannel (setArcIecChannel.ch);
#endif
        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, outModule);
        AUDIO_IMC_SendCmd (ADEC_CMD_START, outModule);
    }

    return outModule;
}

ADEC_MODULE_ID _AUDIO_ConnectOutput_FindOutCtrlModule (AUD_MASTER_INFO_T * pMasterInfo,
    AUD_DEV_INFO_T * connect_dev, LX_AUD_MASTER_OUTPUT_T output)
{
    ADEC_MODULE_ID outCtrlModule = ADEC_MODULE_NOT_DEF;
    AUD_OUT_CTRL_MODULE_T *pOutCtrlMod = &(pMasterInfo->outCtrlMod[output]);
    LX_AUD_SAMPLING_FREQ_T inputSamplingFreq = LX_AUD_SAMPLING_FREQ_48_KHZ;

    if ((output == LX_AUD_MASTER_OUTPUT_SPDIF) || (output == LX_AUD_MASTER_OUTPUT_ARC)
#ifdef SUPPORT_DTO_SPEAKER
        || (output == LX_AUD_MASTER_OUTPUT_SPEAKER) || (output == LX_AUD_MASTER_OUTPUT_HP)
#endif
        )
    {
        LX_AUD_MASTER_IEC_OUT_T outputFormat = LX_AUD_MASTER_IEC_OUT_PCM;
        LX_AUD_SAMPLING_FREQ_T outputSamplingFreq = LX_AUD_SAMPLING_FREQ_48_KHZ;
        LX_AUD_CODEC_T arcOutputCodecType = LX_AUD_CODEC_UNKNOWN;
        LX_AUD_CLOCK_SRC_T clockSrc = MIXED_IP_AUDIO_GetClockSource ();
        struct aud_decoder_info *pDecInfo;

        if (connect_dev == NULL)
        {
            AUD_KDRV_ERROR ("Check pConnectDevInfo[%p] \n", connect_dev);
            return ADEC_MODULE_NOT_DEF;
        }

        if (connect_dev->devType == LX_AUD_DEV_TYPE_MAS)
            pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (_gMasterInfo.mainAudioIndex);
        else
            pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (connect_dev->index);

        if (pDecInfo != NULL)
        {
            if (pDecInfo->decParam.input == LX_AUD_INPUT_SYSTEM)
            {
                if (pDecInfo->decParam.codecType == LX_AUD_CODEC_AC3
                    && (pDecInfo->decodedInfo.esInfo.ac3ESInfo.EAC3 == 1
                        || pDecInfo->decodedInfo.esInfo.ac3ESInfo.ATMOS == 1))
                    inputSamplingFreq = pDecInfo->decodedInfo.samplingFreq * OVERCLOCK_SUPPORT_DDP;
                else
                    inputSamplingFreq = pDecInfo->decodedInfo.samplingFreq;
            }
            else if ((pDecInfo->decParam.input >= LX_AUD_INPUT_HDMI0)
                && (pDecInfo->decParam.input <= LX_AUD_INPUT_HDMI3))
                inputSamplingFreq = pDecInfo->hdmiInputClock;
            else
            {
                if (pDecInfo->decParam.codecType == LX_AUD_CODEC_AC3
                    && (pDecInfo->decParamExt.param[1] == LX_AUD_CODEC_DETAIL_EAC3
                        || pDecInfo->decParamExt.param[1] == LX_AUD_CODEC_DETAIL_ATMOS))
                {
                    if (pDecInfo->decodedInfo.samplingFreq == 0)
                        inputSamplingFreq = LX_AUD_SAMPLING_FREQ_192_KHZ;
                    else
                        inputSamplingFreq =
                            pDecInfo->decodedInfo.samplingFreq * OVERCLOCK_SUPPORT_DDP;
                }
                else
                    inputSamplingFreq = pDecInfo->decodedInfo.samplingFreq;
            }
            AUD_KDRV_DEBUG ("input:%d, inputSamplingFreq:%d\n", pDecInfo->decParam.input,
                inputSamplingFreq);
        }

        if (connect_dev->devType == LX_AUD_DEV_TYPE_ESREN)
        {
            if (pDecInfo == NULL)
            {
                AUD_KDRV_ERROR ("GetDecoderInfo(%d) error\n", connect_dev->index);
                return ADEC_MODULE_NOT_DEF;
            }

            outputSamplingFreq = inputSamplingFreq;

            if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
                outCtrlModule = gModESOutCtrlSpdif;
            else
            {
                outCtrlModule = gModESOutCtrlArc;
                _gMasterInfo.arcOutputCodecType = pDecInfo->decParam.codecType;
            }

            outputFormat = LX_AUD_MASTER_IEC_OUT_ES;
        }
        else
        {
            LX_AUD_MASTER_IEC_OUT_ENCODED_T outEncodedType = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;

            switch (output)
            {
                case LX_AUD_MASTER_OUTPUT_SPDIF:
                    outEncodedType = pMasterInfo->spdifIecOutEncodedType;
                    outCtrlModule = gModESOutCtrlSpdif;
                    break;

                case LX_AUD_MASTER_OUTPUT_ARC:
                    outEncodedType = pMasterInfo->arcIecOutEncodedType;
                    outCtrlModule = gModESOutCtrlArc;
                    break;
#ifdef SUPPORT_DTO_SPEAKER
                case LX_AUD_MASTER_OUTPUT_SPEAKER:
                case LX_AUD_MASTER_OUTPUT_HP:
                    outCtrlModule = pOutCtrlMod->module;
                    break;
#endif
                default:
                    AUD_KDRV_ERROR ("Opps! unknown output %d\n", output);
                    break;
            }

            switch (outEncodedType)
            {
                case LX_AUD_MASTER_IEC_OUT_ENCODED_DD:
                    outputFormat = LX_AUD_MASTER_IEC_OUT_ES;
                    outputSamplingFreq = LX_AUD_SAMPLING_FREQ_48_KHZ;
                    arcOutputCodecType = LX_AUD_CODEC_AC3;
                    break;

                case LX_AUD_MASTER_IEC_OUT_ENCODED_DDP:
                    outputFormat = LX_AUD_MASTER_IEC_OUT_ES;
                    outputSamplingFreq = LX_AUD_SAMPLING_FREQ_192_KHZ;
                    arcOutputCodecType = LX_AUD_CODEC_AC3;
                    break;

                case LX_AUD_MASTER_IEC_OUT_ENCODED_DTS:
                    outputFormat = LX_AUD_MASTER_IEC_OUT_ES;
                    outputSamplingFreq = LX_AUD_SAMPLING_FREQ_48_KHZ;
                    arcOutputCodecType = LX_AUD_CODEC_DTS_M6;
                    break;

                case LX_AUD_MASTER_IEC_OUT_ENCODED_AAC:
                    outputFormat = LX_AUD_MASTER_IEC_OUT_ES;
                    outputSamplingFreq = LX_AUD_SAMPLING_FREQ_48_KHZ;
                    arcOutputCodecType = LX_AUD_CODEC_AAC;
                    break;

                case LX_AUD_MASTER_IEC_OUT_ENCODED_MAT:
                    outputFormat = LX_AUD_MASTER_IEC_OUT_ES;
                    outputSamplingFreq = LX_AUD_SAMPLING_FREQ_192_KHZ;
                    arcOutputCodecType = LX_AUD_CODEC_MAT;
                    break;

                default:
                    outCtrlModule = pOutCtrlMod->module;
                    outputFormat = LX_AUD_MASTER_IEC_OUT_PCM;
                    outputSamplingFreq = LX_AUD_SAMPLING_FREQ_48_KHZ;
                    arcOutputCodecType = LX_AUD_CODEC_PCM;
                    break;
            }
        }

        MIXED_IP_AUDIO_SetOutputClockSource (output, clockSrc);

        switch (output)
        {
            case LX_AUD_MASTER_OUTPUT_SPDIF:
                pMasterInfo->spdifOutputFormat = outputFormat;
                pMasterInfo->spdifSamplingFreq = outputSamplingFreq;

                MIXED_IP_AUDIO_SetSpdifFreq (outputSamplingFreq);
                KDRV_AUDIO_UpdateSpdifSamplingFreq (inputSamplingFreq, outputSamplingFreq,
                    pMasterInfo->spdifOutputFormat);
                break;

            case LX_AUD_MASTER_OUTPUT_ARC:
                _gMasterInfo.arcOutputCodecType = arcOutputCodecType;

                pMasterInfo->arcOutputFormat = outputFormat;
                pMasterInfo->arcSamplingFreq = outputSamplingFreq;

                MIXED_IP_AUDIO_SetArcFreq (outputSamplingFreq);
                KDRV_AUDIO_UpdateArcSamplingFreq (inputSamplingFreq, outputSamplingFreq,
                    pMasterInfo->arcOutputFormat);
                break;
#ifdef SUPPORT_DTO_SPEAKER
            case LX_AUD_MASTER_OUTPUT_SPEAKER:
            case LX_AUD_MASTER_OUTPUT_HP:
                outputFormat = LX_AUD_MASTER_IEC_OUT_PCM;
                outputSamplingFreq = pOutCtrlMod->samplingFreq;

                MIXED_IP_AUDIO_SetSpeakerFreq (outputSamplingFreq);
                KDRV_AUDIO_UpdateSpeakerSamplingFreq (inputSamplingFreq, outputSamplingFreq,
                    outputFormat);
                break;
#endif
            default:
                AUD_KDRV_ERROR ("Opps! unknown output %d\n", output);
                break;
        }
    }
    else                        // if(output != LX_AUD_MASTER_OUTPUT_SPDIF)
    {
        outCtrlModule = pOutCtrlMod->module;
    }

    AUD_KDRV_DEBUG ("output:%d, outCtrlModule:%d\n", output, pOutCtrlMod->module);

    return outCtrlModule;
}

static ADEC_MODULE_ID _ConnectOutput_FindConnectModule_ENC_OUTPUT (AUD_MASTER_INFO_T * pMasterInfo,
    AUD_DEV_INFO_T * connect_dev, LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T * pConnectOutput)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID pcmRenModule = gModPcmRen;
    ADEC_MODULE_ID bypassModule = ADEC_MODULE_BYPASS_D2;
    ADEC_MODULE_ID encoderModule = ADEC_MODULE_NOT_DEF;
    LX_AUD_MASTER_IEC_OUT_ENCODED_T iecOutEncodedType = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;

    if (pConnectOutput->output == LX_AUD_MASTER_OUTPUT_SPDIF)
    {
        encoderModule = gModSpdifSelEnc;
        iecOutEncodedType = pMasterInfo->spdifIecOutEncodedType;
    }
    else if (pConnectOutput->output == LX_AUD_MASTER_OUTPUT_ARC)
    {
        encoderModule = gModArcSelEnc;
        iecOutEncodedType = pMasterInfo->arcIecOutEncodedType;
    }
    else
    {
        AUD_KDRV_ERROR ("Output (%d) is invalid!!!\n", pConnectOutput->output);
        return ADEC_MODULE_NOT_DEF;
    }

    if (((pMasterInfo->cntConnectDDPEnc == ENCODER_CONNECTION_COUNT)
            && ((iecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DDP)
                || (iecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DD)))
        || ((pMasterInfo->cntConnectAACEnc == ENCODER_CONNECTION_COUNT)
            && (iecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_AAC))
        || ((pMasterInfo->cntConnectMATEnc == ENCODER_CONNECTION_COUNT)
            && (iecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_MAT)))
    {
        retVal =
            AUDIO_CM_ConnectModulePort (pMasterInfo->alloc_dev, pcmRenModule,
            MOD_OUT_PORT (1), encoderModule, MOD_IN_PORT (0));
        if (retVal != RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n",
                pcmRenModule, encoderModule, retVal);
            return ADEC_MODULE_NOT_DEF;
        }

        // set ddp encoder.
        if ((pConnectOutput->output == LX_AUD_MASTER_OUTPUT_ARC)
            && (pMasterInfo->arcIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DDP))
            _AUDIO_SetDdpEncoderParams (DDPENC_MODE_DDP, _gMasterInfo.ddpEncoderAcmod,
                _gMasterInfo.ddpEncoderAtmos);
        else
            _AUDIO_SetDdpEncoderParams (DDPENC_MODE_DD, _gMasterInfo.ddpEncoderAcmod,
                _gMasterInfo.ddpEncoderAtmos);

        {
            PcmRenCmdSetArcAtmosOut setAtmosOut = { };

            if ((_gMasterInfo.ddpEncoderAtmos == TRUE)
                && (_gMasterInfo.ddpEncoderMode == DDPENC_MODE_DDP))
                setAtmosOut.atmos_out = 1;
            else
                setAtmosOut.atmos_out = 0;

            AUDIO_IMC_SendCmdParam (PCMREN_CMD_SET_ARC_ATMOS_OUT, gModPcmRen,
                sizeof (PcmRenCmdSetArcAtmosOut), &setAtmosOut);
        }

        // Set downmix mode in PCM_RENDERER module
        {
            PcmRenCmdSetDownmixMcRaw setPcmRenDownmixMcRaw = { };

            if (_gMasterInfo.ddpEncoderMode == DDPENC_MODE_DD)
                setPcmRenDownmixMcRaw.modeDownmixMcRaw = ON;
            else
                setPcmRenDownmixMcRaw.modeDownmixMcRaw = OFF;

            AUDIO_IMC_SendCmdParam (PCMREN_CMD_SET_DOWNMIX_MCRAW,
                gModPcmRen, sizeof (PcmRenCmdSetDownmixMcRaw), &setPcmRenDownmixMcRaw);
        }

        // set aac encoder.
        {
            AacEncCmdSetParam setAacEncParam = { };

            setAacEncParam.i_samp_freq = LX_AUD_SAMPLING_FREQ_48_KHZ;
            setAacEncParam.i_pcm_wd_sz = 24;    // encoder output 24 bit per sample
            setAacEncParam.i_num_chan = 10;     // encoder input 10 channels(PCMREN Encoder Output).
            setAacEncParam.i_bitrate = 72000;
            setAacEncParam.i_ch_mode =
                (_gMasterInfo.ddpEncoderAcmod > 7) ? 7 : _gMasterInfo.ddpEncoderAcmod;

            AUDIO_IMC_SendCmdParam (AACENC_CMD_SET_PARAM, gModAACEnc,
                sizeof (AacEncCmdSetParam), &setAacEncParam);
        }

        AUDIO_IMC_SendCmd (ADEC_CMD_INIT, encoderModule);
        AUDIO_IMC_SendCmd (ADEC_CMD_START, encoderModule);
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, pcmRenModule);
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, encoderModule);

        KDRV_AUDIO_SetDolbyDecoderParam ();
    }

    if (iecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_AAC)
        pMasterInfo->cntConnectAACEnc++;
    else if (iecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_MAT)
        pMasterInfo->cntConnectMATEnc++;
    else
        pMasterInfo->cntConnectDDPEnc++;

    // set output controller delay for encoder start time.
    {
        LX_AUD_MASTER_CONFIG_DELAY_T setDelayConfig;
        LX_AUD_MASTER_OUTPUT_T output = pConnectOutput->output;

        setDelayConfig.output = output;
        setDelayConfig.ui32Delay = pMasterInfo->outCtrlMod[output].ui32Delay;
        AUDIO_SetDelay (pMasterInfo, &setDelayConfig);
    }

    return encoderModule;
}

static ADEC_MODULE_ID _ConnectOutput_FindConnectModule_SE (AUD_MASTER_INFO_T * pMasterInfo,
    AUD_DEV_INFO_T * connect_dev, LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T * pConnectOutput)
{
    SINT32 retVal = RET_OK;
    bool bOtherOutUseSE = FALSE;
    bool bOtherOutUseDAP = FALSE;
    bool bOtherOutUseAISE = FALSE;
    ADEC_MODULE_ID seModule = gModSE;
    ADEC_MODULE_ID dapModule = ADEC_MODULE_DAP;
    ADEC_MODULE_ID bypassModule = ADEC_MODULE_BYPASS_D1;
    ADEC_MODULE_ID connectModule = gModMixer0;
    LX_AUD_MASTER_OUTPUT_T output = pConnectOutput->output;
    UINT32 bUseSE = pConnectOutput->ui32UseSE;
    UINT32 bUseDAP = pConnectOutput->ui32UseDAP;
    UINT32 bUseAISE = pConnectOutput->ui32UseAISE;
    SeCmdSetBypass setSeBypass = { };
    AUD_OUT_CTRL_MODULE_T *pOutCtrlMod = NULL;

    pOutCtrlMod = &(pMasterInfo->outCtrlMod[output]);

    if ((bUseSE == TRUE) && (bUseDAP == TRUE))
    {
#ifdef CONNECT_PCMCVT_MIXER0
        ADEC_MODULE_ID pcmcvtModule = gModPcmcvtDAP;
#endif
        dapModule = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_DAP);
        if (dapModule == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("dapModule is invalid\n");
            return ADEC_MODULE_NOT_DEF;
        }

        seModule = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_SE);
        if (seModule == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("seModule is invalid\n");
            return ADEC_MODULE_NOT_DEF;
        }

        // Set SE Bypass Mode for saving Mips.
        {
            setSeBypass.bypass = 1;     // 0 is bypass disabled.
            AUDIO_IMC_SendCmdParam (SE_CMD_SET_BYPASS, seModule, sizeof (SeCmdSetBypass),
                &setSeBypass);
        }

        bOtherOutUseSE = _AUDIO_CheckUseSE (output);
        bOtherOutUseDAP = _AUDIO_CheckUseDAP (output);
        if ((bOtherOutUseDAP != TRUE) && (bOtherOutUseSE != TRUE))
        {
#ifdef CONNECT_PCMCVT_MIXER0
            retVal =
                AUDIO_CM_ConnectModules (pMasterInfo->alloc_dev, dapModule, pcmcvtModule,
                AUD_BUFFER_TYPE_NONE);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n", dapModule,
                    pcmcvtModule, retVal);
                return ADEC_MODULE_NOT_DEF;
            }
            retVal =
                AUDIO_CM_ConnectModules (pMasterInfo->alloc_dev, pcmcvtModule, seModule,
                AUD_BUFFER_TYPE_NONE);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n",
                    pcmcvtModule, seModule, retVal);
                return ADEC_MODULE_NOT_DEF;
            }

            {
                PcmcvtCmdSetAllfmt setPcmcvtAllfmt = { };

                setPcmcvtAllfmt.InFs = LX_AUD_SAMPLING_FREQ_48_KHZ;
                setPcmcvtAllfmt.InCh = 2;
                setPcmcvtAllfmt.InFormat = 32;
                setPcmcvtAllfmt.InEndian = 0;
                setPcmcvtAllfmt.InSigned = 0;
                setPcmcvtAllfmt.OutFs = LX_AUD_SAMPLING_FREQ_48_KHZ;
                setPcmcvtAllfmt.OutCh = 2;
                setPcmcvtAllfmt.OutFormat = 32;

                AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_ALLFMT, pcmcvtModule,
                    sizeof (PcmcvtCmdSetAllfmt), &setPcmcvtAllfmt);
            }
            AUDIO_IMC_SendCmd (ADEC_CMD_INIT, pcmcvtModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_START, pcmcvtModule);
            KDRV_AUDIO_StartCtrlSrcDAP (_gMasterInfo.mainAudioIndex);
#else
            retVal =
                AUDIO_CM_ConnectModules (pMasterInfo->alloc_dev, dapModule, seModule,
                AUD_BUFFER_TYPE_NONE);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n", dapModule,
                    seModule, retVal);
                return ADEC_MODULE_NOT_DEF;
            }
#endif
            {
                SeCmdSetInpChannelConfig setSeInChannelConfig = { };

                if (_gMasterInfo.dapVirtualizerMode == LX_AUD_MASTER_DAP_VIRTUALIZER_ON_2_0_2)
                    setSeInChannelConfig.num_input_channels = 4;
                else
                    setSeInChannelConfig.num_input_channels = 2;

                setSeInChannelConfig.input_acmod = pMasterInfo->setSeAcmod;
                AUDIO_IMC_SendCmdParam (SE_CMD_SET_INP_CH_CONFIG, seModule,
                    sizeof (SeCmdSetInpChannelConfig), &setSeInChannelConfig);
            }
            AUDIO_IMC_SendCmd (ADEC_CMD_START, seModule);

            // connect PCMREN to DAP
            connectModule = gModPcmRen;
            retVal =
                AUDIO_CM_ConnectModulePort (pMasterInfo->alloc_dev, connectModule,
                MOD_OUT_PORT (2), dapModule, MOD_IN_PORT (0));
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n",
                    connectModule, dapModule, retVal);
                return ADEC_MODULE_NOT_DEF;
            }

            AUDIO_IMC_SendCmd (ADEC_CMD_INIT, dapModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_START, dapModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, connectModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, dapModule);

            pOutCtrlMod->ui32UseSE = bUseSE;
            pOutCtrlMod->ui32UseDAP = bUseDAP;
            pOutCtrlMod->ui32UseVX = FALSE;
            pOutCtrlMod->ui32UseAISE = bUseAISE;
        }
        else
        {
            pOutCtrlMod->ui32UseSE = _AUDIO_CheckUseSE (output);
            pOutCtrlMod->ui32UseDAP = _AUDIO_CheckUseDAP (output);
            pOutCtrlMod->ui32UseVX = FALSE;
            pOutCtrlMod->ui32UseAISE = _AUDIO_CheckUseAISE (output);
        }

        connectModule = seModule;
    }
    else if ((bUseSE == TRUE) && (bUseAISE == TRUE))
    {
#ifdef CONNECT_PCMCVT_MIXER0
        ADEC_MODULE_ID pcmcvtModule = gModPcmcvtDAP;
#endif
        seModule = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_SE);
        if (seModule == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("seModule is invalid\n");
            return ADEC_MODULE_NOT_DEF;
        }

        // Set SE Bypass Mode for saving Mips.
        {
            setSeBypass.bypass = 0;     // 1 is bypass
            AUDIO_IMC_SendCmdParam (SE_CMD_SET_BYPASS, seModule, sizeof (SeCmdSetBypass),
                &setSeBypass);
        }

        bOtherOutUseSE = _AUDIO_CheckUseSE (output);
        bOtherOutUseAISE = _AUDIO_CheckUseAISE (output);
        if ((bOtherOutUseAISE != TRUE) && (bOtherOutUseSE != TRUE))
        {
#ifdef CONNECT_PCMCVT_MIXER0
            retVal =
                AUDIO_CM_ConnectModules (pMasterInfo->alloc_dev, gModAISE, seModule,
                AUD_BUFFER_TYPE_NONE);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n", gModAISE,
                    seModule, retVal);
                return ADEC_MODULE_NOT_DEF;
            }
            retVal =
                AUDIO_CM_ConnectModules (pMasterInfo->alloc_dev, seModule, pcmcvtModule,
                AUD_BUFFER_TYPE_NONE);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n",
                    seModule, pcmcvtModule, retVal);
                return ADEC_MODULE_NOT_DEF;
            }

            {
                PcmcvtCmdSetAllfmt setPcmcvtAllfmt = { };

                setPcmcvtAllfmt.InFs = LX_AUD_SAMPLING_FREQ_48_KHZ;
                setPcmcvtAllfmt.InCh = 2;
                setPcmcvtAllfmt.InFormat = 32;
                setPcmcvtAllfmt.InEndian = 0;
                setPcmcvtAllfmt.InSigned = 0;
                setPcmcvtAllfmt.OutFs = LX_AUD_SAMPLING_FREQ_48_KHZ;
                setPcmcvtAllfmt.OutCh = 2;
                setPcmcvtAllfmt.OutFormat = 32;

                AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_ALLFMT, pcmcvtModule,
                    sizeof (PcmcvtCmdSetAllfmt), &setPcmcvtAllfmt);
            }
            AUDIO_IMC_SendCmd (ADEC_CMD_INIT, pcmcvtModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_START, pcmcvtModule);
            KDRV_AUDIO_StartCtrlSrcDAP (_gMasterInfo.mainAudioIndex);
#else
            retVal =
                AUDIO_CM_ConnectModules (pMasterInfo->alloc_dev, gModAISE, seModule,
                AUD_BUFFER_TYPE_NONE);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n", gModAISE,
                    seModule, retVal);
                return ADEC_MODULE_NOT_DEF;
            }
#endif
            {
                SeCmdSetInpChannelConfig setSeInChannelConfig = { };

                if (_gMasterInfo.disabledATMOSNoti == TRUE)
                    setSeInChannelConfig.num_input_channels = DEFAULT_SE_IN_6CH;
                else
                    setSeInChannelConfig.num_input_channels = DEFAULT_SE_IN_8CH;
                setSeInChannelConfig.input_acmod = pMasterInfo->setSeAcmod;
                AUDIO_IMC_SendCmdParam (SE_CMD_SET_INP_CH_CONFIG, seModule,
                    sizeof (SeCmdSetInpChannelConfig), &setSeInChannelConfig);

            }
            AUDIO_IMC_SendCmd (ADEC_CMD_START, seModule);

            // connect pcmren to AISE
            connectModule = gModPcmRen;
            if (_gMasterInfo.disabledATMOSNoti == TRUE)
                retVal =
                    AUDIO_CM_ConnectModulePort (pMasterInfo->alloc_dev, connectModule,
                    MOD_OUT_PORT (3), gModAISE, MOD_IN_PORT (0));
            else
                retVal =
                    AUDIO_CM_ConnectModulePort (pMasterInfo->alloc_dev, connectModule,
                    MOD_OUT_PORT (2), gModAISE, MOD_IN_PORT (0));
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n",
                    connectModule, gModAISE, retVal);
                return ADEC_MODULE_NOT_DEF;
            }

            AUDIO_IMC_SendCmd (ADEC_CMD_INIT, gModAISE);
            AUDIO_IMC_SendCmd (ADEC_CMD_START, gModAISE);
            AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, connectModule);

            pOutCtrlMod->ui32UseSE = bUseSE;
            pOutCtrlMod->ui32UseDAP = bUseDAP;
            pOutCtrlMod->ui32UseVX = FALSE;
            pOutCtrlMod->ui32UseAISE = bUseAISE;
        }
        else
        {
            pOutCtrlMod->ui32UseSE = _AUDIO_CheckUseSE (output);
            pOutCtrlMod->ui32UseDAP = _AUDIO_CheckUseDAP (output);
            pOutCtrlMod->ui32UseVX = FALSE;
            pOutCtrlMod->ui32UseAISE = _AUDIO_CheckUseAISE (output);
        }

#ifdef CONNECT_PCMCVT_MIXER0
        connectModule = pcmcvtModule;
#else
        connectModule = seModule;
#endif
    }
    else if (bUseSE == TRUE)
    {
#ifdef CONNECT_PCMCVT_MIXER0
        ADEC_MODULE_ID pcmcvtModule = gModPcmcvtDAP;
#endif
        if (_gMasterInfo.setSeDownmix == true)
            connectModule = gModPcmRen;
        else
            connectModule = gModMixer0;

        seModule = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_SE);
        if (seModule == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("seModule is invalid\n");
            return ADEC_MODULE_NOT_DEF;
        }

        bOtherOutUseSE = _AUDIO_CheckUseSE (output);
        if (bOtherOutUseSE != TRUE)
        {
            if (_gMasterInfo.setSeDownmix == true)
            {
                if (_gMasterInfo.disabledATMOSNoti == TRUE)
                {
                    retVal =
                        AUDIO_CM_ConnectModulePort (pMasterInfo->alloc_dev, connectModule,
                        MOD_OUT_PORT (3), seModule, MOD_IN_PORT (0));
                }
                else
                {
                    retVal =
                        AUDIO_CM_ConnectModulePort (pMasterInfo->alloc_dev, connectModule,
                        MOD_OUT_PORT (2), seModule, MOD_IN_PORT (0));
                }
#ifdef CONNECT_PCMCVT_MIXER0
                retVal =
                    AUDIO_CM_ConnectModules (pMasterInfo->alloc_dev, seModule, pcmcvtModule,
                    AUD_BUFFER_TYPE_NONE);
                if (retVal != RET_OK)
                {
                    AUD_KDRV_ERROR ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n",
                        seModule, pcmcvtModule, retVal);
                    return ADEC_MODULE_NOT_DEF;
                }

                {
                    PcmcvtCmdSetAllfmt setPcmcvtAllfmt = { };

                    setPcmcvtAllfmt.InFs = LX_AUD_SAMPLING_FREQ_48_KHZ;
                    setPcmcvtAllfmt.InCh = 2;
                    setPcmcvtAllfmt.InFormat = 32;
                    setPcmcvtAllfmt.InEndian = 0;
                    setPcmcvtAllfmt.InSigned = 0;
                    setPcmcvtAllfmt.OutFs = LX_AUD_SAMPLING_FREQ_48_KHZ;
                    setPcmcvtAllfmt.OutCh = 2;
                    setPcmcvtAllfmt.OutFormat = 32;

                    AUDIO_IMC_SendCmdParam (PCMCVT_CMD_SET_ALLFMT, pcmcvtModule,
                        sizeof (PcmcvtCmdSetAllfmt), &setPcmcvtAllfmt);
                }
                AUDIO_IMC_SendCmd (ADEC_CMD_INIT, pcmcvtModule);
                AUDIO_IMC_SendCmd (ADEC_CMD_START, pcmcvtModule);
                KDRV_AUDIO_StartCtrlSrcDAP (_gMasterInfo.mainAudioIndex);
#endif
            }
            else
                retVal =
                    AUDIO_CM_ConnectModules (pMasterInfo->alloc_dev, connectModule, seModule,
                    AUD_BUFFER_TYPE_NONE);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n",
                    connectModule, seModule, retVal);
                return ADEC_MODULE_NOT_DEF;
            }

            {
                SeCmdSetInpChannelConfig setSeInChannelConfig = { };

                if (_gMasterInfo.setSeDownmix == true)
                {
                    if (_gMasterInfo.disabledATMOSNoti == TRUE)
                        setSeInChannelConfig.num_input_channels = DEFAULT_SE_IN_6CH;
                    else
                        setSeInChannelConfig.num_input_channels = DEFAULT_SE_IN_8CH;
                }
                else
                    setSeInChannelConfig.num_input_channels = SE_DOWNMIX_IN_CH;
                setSeInChannelConfig.input_acmod = pMasterInfo->setSeAcmod;
                AUDIO_IMC_SendCmdParam (SE_CMD_SET_INP_CH_CONFIG, seModule,
                    sizeof (SeCmdSetInpChannelConfig), &setSeInChannelConfig);
            }

            AUDIO_IMC_SendCmd (ADEC_CMD_START, seModule);

            pOutCtrlMod->ui32UseSE = bUseSE;
            pOutCtrlMod->ui32UseDAP = bUseDAP;
            pOutCtrlMod->ui32UseVX = FALSE;
            pOutCtrlMod->ui32UseAISE = bUseAISE;
        }
        else
        {
            pOutCtrlMod->ui32UseSE = _AUDIO_CheckUseSE (output);
            pOutCtrlMod->ui32UseDAP = _AUDIO_CheckUseDAP (output);
            pOutCtrlMod->ui32UseVX = FALSE;
            pOutCtrlMod->ui32UseAISE = _AUDIO_CheckUseAISE (output);
        }

#ifdef CONNECT_PCMCVT_MIXER0
        if (_gMasterInfo.setSeDownmix == true)
            connectModule = pcmcvtModule;
        else
            connectModule = seModule;
#else
        connectModule = seModule;
#endif
    }

    return connectModule;
}

ADEC_MODULE_ID _AUDIO_ConnectOutput_FindConnectModule (AUD_MASTER_INFO_T * pMasterInfo,
    AUD_DEV_INFO_T * connect_dev, LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T * pConnectOutput)
{
    ADEC_MODULE_ID connectModule = ADEC_MODULE_NOT_DEF;
    LX_AUD_MASTER_OUTPUT_T output = pConnectOutput->output;

    if (connect_dev->devType == LX_AUD_DEV_TYPE_MAS)
    {
#ifdef SUPPORT_HPX
        if (output == LX_AUD_MASTER_OUTPUT_HP)
        {
            connectModule = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_HPX);
            if (connectModule == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_ERROR ("connectModule is invalid\n");
                return ADEC_MODULE_NOT_DEF;
            }

            retVal =
                AUDIO_CM_ConnectModules (pMasterInfo->alloc_dev, mixerModule, connectModule,
                AUD_BUFFER_TYPE_NONE);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n", mixerModule,
                    connectModule, retVal);
                return ADEC_MODULE_NOT_DEF;
            }

            AUDIO_IMC_SendCmd (ADEC_CMD_START, connectModule);
        }
        else
#endif
        if ((output == LX_AUD_MASTER_OUTPUT_SPDIF) || (output == LX_AUD_MASTER_OUTPUT_ARC))
        {
            ADEC_MODULE_ID selEnc = ADEC_MODULE_NOT_DEF;
            LX_AUD_MASTER_IEC_OUT_ENCODED_T iecOutEncodedType = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;

            if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
                iecOutEncodedType = pMasterInfo->spdifIecOutEncodedType;
            else
                iecOutEncodedType = pMasterInfo->arcIecOutEncodedType;

            if ((iecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DD)
                || (iecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DDP)
                || (iecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_AAC)
                || (iecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_MAT))
            {
                if (iecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_AAC)
                    selEnc = gModAACEnc;
                else if (iecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_MAT)
                    selEnc = gModMATEnc;
                else
                    selEnc = gModDDPEnc;

                if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
                    gModSpdifSelEnc = selEnc;
                else
                    gModArcSelEnc = selEnc;

#ifdef HAVE_EARC
                if (output == LX_AUD_MASTER_OUTPUT_ARC)
                {
                    ADEC_MODULE_ID outModule = _gMasterInfo.adecOutMod[LX_AUD_MASTER_OUTPUT_ARC];
                    ArcCmdSetIecChannel setArcIecChannel = { };

                    if (gModArcSelEnc == gModMATEnc)
                    {
                        setArcIecChannel.ch = 8;
                        pMasterInfo->arcEsOutCtrlCh = 8;
                    }
                    else
                    {
                        setArcIecChannel.ch = 2;
                        pMasterInfo->arcEsOutCtrlCh = 2;
                    }

                    MIXED_IP_AUDIO_SetEarcOutputFormat (_gMasterInfo.arcOutputFormat,
                        pMasterInfo->arcFrameRate);
                    MIXED_IP_AUDIO_SetEarcChannel (setArcIecChannel.ch);

                    AUDIO_IMC_SendCmdParam (ARC_CMD_SET_IEC_CHANNEL, outModule,
                        sizeof (ArcCmdSetIecChannel), &setArcIecChannel);
                    AUDIO_IMC_SendCmd (ADEC_CMD_STOP, outModule);
                    AUDIO_IMC_SendCmd (ADEC_CMD_START, outModule);
                }
#endif
                connectModule =
                    _ConnectOutput_FindConnectModule_ENC_OUTPUT (pMasterInfo, connect_dev,
                    pConnectOutput);
            }
            else
                connectModule =
                    _ConnectOutput_FindConnectModule_SE (pMasterInfo, connect_dev, pConnectOutput);
        }
        else
        {
            connectModule =
                _ConnectOutput_FindConnectModule_SE (pMasterInfo, connect_dev, pConnectOutput);
        }
    }
    else if (connect_dev->devType == LX_AUD_DEV_TYPE_REN ||
        connect_dev->devType == LX_AUD_DEV_TYPE_ESREN)
    {
        //lipes
        connectModule = AUDIO_CM_FindTailModule (connect_dev);
        if (connectModule == ADEC_MODULE_NOT_DEF)
            AUD_KDRV_ERROR ("connectModule is invalid \n");

        // set output controller delay for bypass.
        {
            LX_AUD_MASTER_CONFIG_DELAY_T setDelayConfig = { };

            setDelayConfig.output = output;
            setDelayConfig.ui32Delay = pMasterInfo->outCtrlMod[output].ui32Delay;
            AUDIO_SetDelay (pMasterInfo, &setDelayConfig);
        }
    }
    else
        AUD_KDRV_ERROR ("devType(%d) is invalid.\n", connect_dev->devType);

    return connectModule;
}

/**
 * Connect other device to Master Outputs with index.
 * @see
*/
SINT32 AUDIO_ConnectOutputIndex (AUD_DEV_INFO_T * connect_dev,
    LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T * pConnectOutput)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID connectModule = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID outCtrlModule = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID outModule = ADEC_MODULE_NOT_DEF;
    AUD_MASTER_INFO_T *pMasterInfo = &_gMasterInfo;
    AUD_OUT_CTRL_MODULE_T *pOutCtrlMod = NULL;
    UINT32 i;
    UINT32 index = pConnectOutput->ui32Index;
    LX_AUD_MASTER_OUTPUT_T output = pConnectOutput->output;
    UINT32 bUseSE = pConnectOutput->ui32UseSE;
    UINT32 bUseDAP = pConnectOutput->ui32UseDAP;
    UINT32 bUseVX = pConnectOutput->ui32UseVX;
    UINT32 bUseAISE = pConnectOutput->ui32UseAISE;

    if (output >= LX_AUD_MASTER_OUTPUT_MAX)
    {
        AUD_KDRV_ERROR ("Invalid Connection Trial(output:%d)\n", output);
        return RET_ERROR;
    }

    _gMasterInfo.seDownmixed = true;

    pOutCtrlMod = &(pMasterInfo->outCtrlMod[output]);

    retVal = _AUDIO_ConnectOutput_CheckParams (pMasterInfo, connect_dev, pConnectOutput);
    if (retVal < RET_OK)
        return RET_ERROR;
    else if (retVal > RET_OK)
    {
        pOutCtrlMod->ui32ConnectIndex = index;
        return RET_OK;
    }

    AUD_MAS_LOCK ();
#ifdef CHIP_NAME_e60
    gbConnectingOutput[output] = true;
#endif

    // Connect outCtrlModule to outModule
    outModule = _AUDIO_ConnectOutput_FindOutModule (pMasterInfo, connect_dev, output);
    if (outModule == ADEC_MODULE_NOT_DEF)
    {
        con_error ("no output module\n");
        goto error_connect;
    }

    outCtrlModule = _AUDIO_ConnectOutput_FindOutCtrlModule (pMasterInfo, connect_dev, output);
    if (outCtrlModule == ADEC_MODULE_NOT_DEF)
    {
        con_error ("no ctrl module\n");
        goto error_connect;
    }

    retVal = AUDIO_CM_ConnectModules (NULL, outCtrlModule, outModule, AUD_BUFFER_TYPE_NONE);
    if (retVal != RET_OK)
    {
        con_error ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n", outCtrlModule, outModule,
            retVal);
        goto error_connect;
    }

#ifdef CHIP_NAME_e60
    // E60A0
    if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
    {
        MIXED_IP_AUDIO_SwitchSpdifClock (true);
    }
#endif

    // Set DTO Config
    if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
        MIXED_IP_AUDIO_SetDTOIntSrc (output, g_setSpdifClockSrc, pMasterInfo->spdifOutputFormat);
    else if (output == LX_AUD_MASTER_OUTPUT_ARC)
        MIXED_IP_AUDIO_SetDTOIntSrc (output, g_setArcClockSrc, pMasterInfo->arcOutputFormat);
#ifdef SUPPORT_DTO_SPEAKER
    else if (output == LX_AUD_MASTER_OUTPUT_SPEAKER || output == LX_AUD_MASTER_OUTPUT_HP)
        MIXED_IP_AUDIO_SetDTOIntSrc (output, g_setSpeakerClockSrc, LX_AUD_MASTER_SPDIF_PCM);
#endif

    // must start out module after seting out format.
    AUDIO_IMC_SendCmd (ADEC_CMD_START, outModule);

    // must start outctrl module after connecting out.
    AUDIO_IMC_SendCmd (ADEC_CMD_START, outCtrlModule);

    // Connect connectModule to outCtrlModule
    connectModule =
        _AUDIO_ConnectOutput_FindConnectModule (pMasterInfo, connect_dev, pConnectOutput);
    if (connectModule == ADEC_MODULE_NOT_DEF)
    {
        con_error ("no output\n");
        goto error_connect_outctrl;
    }

    retVal =
        AUDIO_CM_ConnectModules (pMasterInfo->alloc_dev, connectModule, outCtrlModule,
        AUD_BUFFER_TYPE_NONE);
    if (retVal != RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n", connectModule,
            outCtrlModule, retVal);
        goto error_connect_connect;
    }

    pOutCtrlMod->connect_dev = connect_dev;
    pOutCtrlMod->ui32ConnectIndex = index;
    _gMasterInfo.preConnectDev[output] = LX_AUD_DEV_NONE;
    _gMasterInfo.preConnectUseSE[output] = FALSE;
    _gMasterInfo.preConnectUseDAP[output] = FALSE;
    _gMasterInfo.preConnectUseAISE[output] = FALSE;
    _gMasterInfo.preConnectIndex[output] = DEFAULT_DEV_INDEX;

    if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
        _gAudPreSpdifIecOutEncodedType = pMasterInfo->spdifIecOutEncodedType;
    else if (output == LX_AUD_MASTER_OUTPUT_ARC)
        _gAudPreArcIecOutEncodedType = pMasterInfo->arcIecOutEncodedType;

//    if (output == LX_AUD_MASTER_OUTPUT_SPEAKER)
    {
        for (i = 0; i < DEV_DEC_NUM; i++)
        {
            AUD_RENDER_INFO_T *pRenderInfo = NULL;

            KDRV_AUDIO_UpdateRendererDecInfo (i);
            pRenderInfo = KDRV_AUDIO_GetRendererInfoIndex (i);
            if (pRenderInfo == NULL)
                continue;

            KDRV_AUDIO_UpdatePcmRenderingInfo (i, pRenderInfo->renderParam.samplingFreq,
                pRenderInfo->decInputChannel, pRenderInfo->decChannelMode,
                pRenderInfo->decLfeEnable, pRenderInfo->decATMOS);
        }
    }

#ifdef HAVE_EARC
    if (pMasterInfo->earcOnOff == ON)
        AUDIO_SetEarcOnOff (&_gMasterInfo, pMasterInfo->earcOnOff);
    //MIXED_IP_AUDIO_ClearEarcInterrupt ();
#endif

    AUD_MAS_UNLOCK ();

    con_noti ("connectDev:%s(%x), output:%d, SE:%d, DAP:%d, VX:%d, AISE:%d\n", connect_dev->name,
        connect_dev->dev, output, bUseSE, bUseDAP, bUseVX, bUseAISE);

    return RET_OK;

  error_connect_connect:
    (void) _AUDIO_DisconnectOutput_FindConnectModule (pMasterInfo, connect_dev, output);

  error_connect_outctrl:
    (void) AUDIO_CM_DisconnectModules (outCtrlModule, outModule);

  error_connect:
#ifdef CHIP_NAME_e60
    gbConnectingOutput[output] = false;
#endif
    AUD_MAS_UNLOCK ();

    return RET_ERROR;
}

SINT32 _AUDIO_DisconnectOutput_CheckParams (AUD_MASTER_INFO_T * pMasterInfo,
    AUD_DEV_INFO_T * connect_dev, UINT32 index, LX_AUD_MASTER_OUTPUT_T output)
{
    AUD_OUT_CTRL_MODULE_T *pOutCtrlMod = NULL;

    if (output >= LX_AUD_MASTER_OUTPUT_MAX)
    {
        AUD_KDRV_ERROR ("Invalid Disconnection Trial \n");
        AUDIO_UpdateConnectionInfo ();
        return RET_INVALID_PARAMS;
    }

    if (connect_dev == NULL)
    {
        AUD_KDRV_ERROR ("Check pConnectDevInfo \n");
        return RET_ERROR;
    }

    pOutCtrlMod = &(pMasterInfo->outCtrlMod[output]);
    if (!pOutCtrlMod->connect_dev)
    {
        AUD_KDRV_DEBUG_TMP ("%d is already disconnected to %d.\n", connect_dev->dev, output);
        return RET_OK_ALREADY_DISCONNECTED;
    }

    if (index == _gMasterInfo.mainAudioIndex)
    {
        AUD_KDRV_DEBUG_TMP ("this index(%u) is main index(%d)\n", index,
            _gMasterInfo.mainAudioIndex);

        if (pOutCtrlMod->connect_dev != connect_dev)
        {
            AUD_KDRV_DEBUG_TMP ("Other device(%d.%d) is connected to %d.\n",
                pOutCtrlMod->connect_dev->dev, connect_dev->dev, output);
            return RET_OK_OTHER_CONNECTED;
        }
        return RET_OK;
    }
    else if (index == DEFAULT_DEV_INDEX)
    {
        AUD_KDRV_DEBUG_TMP ("this index(%u) is default index. work old version.\n", index);

        if (pOutCtrlMod->connect_dev != connect_dev)
        {
            AUD_KDRV_DEBUG_TMP ("Other device(%d.%d) is connected to %d.\n",
                pOutCtrlMod->connect_dev->dev, connect_dev->dev, output);
            return RET_OK_OTHER_CONNECTED;
        }
    }
    else if (index == pOutCtrlMod->ui32ConnectIndex)
    {
        AUD_KDRV_DEBUG_TMP
            ("this index(%u) is not main index(%d) but is same with connected index(%u)\n",
            index, _gMasterInfo.mainAudioIndex, pOutCtrlMod->ui32ConnectIndex);
        return RET_OK;
    }
    else
    {
        AUD_KDRV_DEBUG_TMP
            ("this index(%u) is not main index(%d) nor connected index(%u)\n",
            index, _gMasterInfo.mainAudioIndex, pOutCtrlMod->ui32ConnectIndex);
        return RET_OK;
    }

    return RET_OK;
}

static ADEC_MODULE_ID _DisconnectOutput_FindConnectModule_ENC_OUTPUT (AUD_MASTER_INFO_T *
    pMasterInfo, AUD_DEV_INFO_T * connect_dev, LX_AUD_MASTER_OUTPUT_T output)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID pcmRenModule = gModPcmRen;
    ADEC_MODULE_ID bypassModule = ADEC_MODULE_BYPASS_D2;
    ADEC_MODULE_ID encoderModule = ADEC_MODULE_NOT_DEF;
    LX_AUD_MASTER_IEC_OUT_ENCODED_T preIecOutEncodedType = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;

    if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
    {
        preIecOutEncodedType = _gAudPreSpdifIecOutEncodedType;
        encoderModule = gModSpdifSelEnc;
    }
    else
    {
        preIecOutEncodedType = _gAudPreArcIecOutEncodedType;
        encoderModule = gModArcSelEnc;
    }

    if (((pMasterInfo->cntConnectDDPEnc == ENCODER_DISCONNECTION_COUNT)
            && ((preIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DDP)
                || (preIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DD)))
        || ((pMasterInfo->cntConnectAACEnc == ENCODER_DISCONNECTION_COUNT)
            && (preIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_AAC))
        || ((pMasterInfo->cntConnectMATEnc == ENCODER_DISCONNECTION_COUNT)
            && (preIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_MAT)))
    {
        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, encoderModule);
        AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, encoderModule);

        KDRV_AUDIO_SetDolbyDecoderParam ();

        retVal = AUDIO_CM_DisconnectModules (pcmRenModule, encoderModule);

        if (retVal != RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
            return ADEC_MODULE_NOT_DEF;
        }

        {
            PcmRenCmdSetArcAtmosOut setAtmosOut;

            setAtmosOut.atmos_out = 0;

            AUDIO_IMC_SendCmdParam (PCMREN_CMD_SET_ARC_ATMOS_OUT,
                pcmRenModule, sizeof (PcmRenCmdSetArcAtmosOut), &setAtmosOut);
        }
    }

    if (preIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_AAC)
    {
        if (pMasterInfo->cntConnectAACEnc > 0)
            pMasterInfo->cntConnectAACEnc--;
        else
            AUD_KDRV_DEBUG ("cntConnectAACEnc(%d) is not greater than 0.\n",
                pMasterInfo->cntConnectAACEnc);
    }
    else if (preIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_MAT)
    {
        if (pMasterInfo->cntConnectMATEnc > 0)
            pMasterInfo->cntConnectMATEnc--;
        else
            AUD_KDRV_DEBUG ("cntConnectMATEnc(%d) is not greater than 0.\n",
                pMasterInfo->cntConnectMATEnc);
    }
    else
    {
        if (pMasterInfo->cntConnectDDPEnc > 0)
            pMasterInfo->cntConnectDDPEnc--;
        else
            AUD_KDRV_DEBUG ("cntConnectDDPEnc(%d) is not greater than 0.\n",
                pMasterInfo->cntConnectDDPEnc);
    }

    // set output controller delay for encoder start time.
    {
        LX_AUD_MASTER_CONFIG_DELAY_T setDelayConfig;

        setDelayConfig.output = output;
        setDelayConfig.ui32Delay = pMasterInfo->outCtrlMod[output].ui32Delay;
        AUDIO_SetDelay (pMasterInfo, &setDelayConfig);
    }
    // Check connection between Encoder and PCM Renderer and disconnect meta data.
    AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, pcmRenModule);
    return encoderModule;
}

static ADEC_MODULE_ID _DisconnectOutput_FindConnectModule_SE (AUD_MASTER_INFO_T * pMasterInfo,
    AUD_DEV_INFO_T * connect_dev, LX_AUD_MASTER_OUTPUT_T output)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID seModule = gModSE;
#ifdef CONNECT_PCMCVT_MIXER0
    ADEC_MODULE_ID pcmcvtModule = gModPcmcvtDAP;
#endif
    ADEC_MODULE_ID dapModule = ADEC_MODULE_DAP;
    ADEC_MODULE_ID bypassModule = ADEC_MODULE_BYPASS_D1;
    ADEC_MODULE_ID connectModule = gModMixer0;
    AUD_OUT_CTRL_MODULE_T *pOutCtrlMod = &(pMasterInfo->outCtrlMod[output]);
    SeCmdSetBypass setSeBypass;

    if ((pOutCtrlMod->ui32UseSE == TRUE) && (pOutCtrlMod->ui32UseDAP == TRUE))
    {
        dapModule = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_DAP);
        if (dapModule == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("dapModule is invalid.\n");
            return ADEC_MODULE_NOT_DEF;
        }

        seModule = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_SE);
        if (seModule == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("seModule is invalid.\n");
            return ADEC_MODULE_NOT_DEF;
        }

        if ((_AUDIO_CheckUseSE (output) != TRUE) && (_AUDIO_CheckUseDAP (output) != TRUE))
        {
            connectModule = gModPcmRen;

            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, dapModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, dapModule);

            retVal = AUDIO_CM_DisconnectModules (connectModule, dapModule);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
                return ADEC_MODULE_NOT_DEF;
            }
            // Check connection between DAP and PCM Renderer and disconnect meta data.
            AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, connectModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, seModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, seModule);

#ifdef CONNECT_PCMCVT_MIXER0
            KDRV_AUDIO_StopCtrlSrcDAP (_gMasterInfo.mainAudioIndex);
            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, pcmcvtModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, pcmcvtModule);

            retVal = AUDIO_CM_DisconnectModules (dapModule, pcmcvtModule);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
                return ADEC_MODULE_NOT_DEF;
            }
            retVal = AUDIO_CM_DisconnectModules (pcmcvtModule, seModule);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
                return ADEC_MODULE_NOT_DEF;
            }
#else
            retVal = AUDIO_CM_DisconnectModules (dapModule, seModule);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
                return ADEC_MODULE_NOT_DEF;
            }
#endif
            // Set SE Bypass Mode for saving Mips.
            if (_AUDIO_CheckUseDAP (output) != TRUE)
            {
                setSeBypass.bypass = 0; // 1 is bypass
                AUDIO_IMC_SendCmdParam (SE_CMD_SET_BYPASS, seModule,
                    sizeof (SeCmdSetBypass), &setSeBypass);
            }
        }

        connectModule = seModule;
    }
    else if ((pOutCtrlMod->ui32UseSE == TRUE) && (pOutCtrlMod->ui32UseAISE == TRUE))
    {
        connectModule = gModPcmRen;

        seModule = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_SE);
        if (seModule == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("seModule is invalid.\n");
            return ADEC_MODULE_NOT_DEF;
        }

        if (_AUDIO_CheckUseSE (output) != TRUE)
        {
            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, gModAISE);
            AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, gModAISE);

            retVal = AUDIO_CM_DisconnectModules (connectModule, gModAISE);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
                return ADEC_MODULE_NOT_DEF;
            }
            // Check connection between DAP and PCM Renderer and disconnect meta data.
            AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, connectModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, seModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, seModule);
#ifdef CONNECT_PCMCVT_MIXER0
            KDRV_AUDIO_StopCtrlSrcDAP (_gMasterInfo.mainAudioIndex);
            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, pcmcvtModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, pcmcvtModule);

            retVal = AUDIO_CM_DisconnectModules (gModAISE, seModule);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
                return ADEC_MODULE_NOT_DEF;
            }
            retVal = AUDIO_CM_DisconnectModules (seModule, pcmcvtModule);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
                return ADEC_MODULE_NOT_DEF;
            }
#else
            retVal = AUDIO_CM_DisconnectModules (gModAISE, seModule);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
                return ADEC_MODULE_NOT_DEF;
            }
#endif
            // Set SE Bypass Mode for saving Mips.
            setSeBypass.bypass = 0;     // 1 is bypass
            AUDIO_IMC_SendCmdParam (SE_CMD_SET_BYPASS, seModule,
                sizeof (SeCmdSetBypass), &setSeBypass);
        }
#ifdef CONNECT_PCMCVT_MIXER0
        connectModule = pcmcvtModule;
#else
        connectModule = seModule;
#endif
    }
    else if (pOutCtrlMod->ui32UseSE == TRUE)
    {
        if (_gMasterInfo.setSeDownmix == true)
            connectModule = gModPcmRen;
        else
            connectModule = gModMixer0;

        seModule = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_SE);
        if (seModule == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("seModule is invalid.\n");
            return ADEC_MODULE_NOT_DEF;
        }

        if (_AUDIO_CheckUseSE (output) != TRUE)
        {
            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, seModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, seModule);
#ifdef CONNECT_PCMCVT_MIXER0
            KDRV_AUDIO_StopCtrlSrcDAP (_gMasterInfo.mainAudioIndex);
            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, pcmcvtModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, pcmcvtModule);

            retVal = AUDIO_CM_DisconnectModules (connectModule, seModule);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
                return ADEC_MODULE_NOT_DEF;
            }
            retVal = AUDIO_CM_DisconnectModules (seModule, pcmcvtModule);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
                return ADEC_MODULE_NOT_DEF;
            }
#else
            retVal = AUDIO_CM_DisconnectModules (connectModule, seModule);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
                return ADEC_MODULE_NOT_DEF;
            }
#endif
        }

#ifdef CONNECT_PCMCVT_MIXER0
        if (_gMasterInfo.setSeDownmix == true)
            connectModule = pcmcvtModule;
        else
            connectModule = seModule;
#else
        connectModule = seModule;
#endif
    }

    return connectModule;
}

ADEC_MODULE_ID _AUDIO_DisconnectOutput_FindConnectModule (AUD_MASTER_INFO_T * pMasterInfo,
    AUD_DEV_INFO_T * connect_dev, LX_AUD_MASTER_OUTPUT_T output)
{
    ADEC_MODULE_ID connectModule = gModMixer0;

    if (connect_dev->devType == LX_AUD_DEV_TYPE_MAS)
    {
#ifdef SUPPORT_HPX
        if (output == LX_AUD_MASTER_OUTPUT_HP)
        {
            ADEC_MODULE_ID mixerModule = gModMixer0;

            connectModule = AUDIO_RM_FindModuleType (connect_dev, ADEC_MOD_TYPE_HPX);
            if (connectModule == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_ERROR ("connectModule is invalid.\n");
                return ADEC_MODULE_NOT_DEF;
            }

            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, connectModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, connectModule);

            retVal = AUDIO_CM_DisconnectModules (mixerModule, connectModule);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
                return ADEC_MODULE_NOT_DEF;
            }
        }
        else
#endif
        if ((output == LX_AUD_MASTER_OUTPUT_SPDIF) || (output == LX_AUD_MASTER_OUTPUT_ARC))
        {
            LX_AUD_MASTER_IEC_OUT_ENCODED_T preIecOutEncodedType =
                LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;

            if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
                preIecOutEncodedType = _gAudPreSpdifIecOutEncodedType;
            else
                preIecOutEncodedType = _gAudPreArcIecOutEncodedType;

            if ((preIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DD)
                || (preIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DDP)
                || (preIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_AAC)
                || (preIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_MAT))
            {
                connectModule =
                    _DisconnectOutput_FindConnectModule_ENC_OUTPUT (pMasterInfo, connect_dev,
                    output);
            }
            else
                connectModule =
                    _DisconnectOutput_FindConnectModule_SE (pMasterInfo, connect_dev, output);
        }
        else
        {
            connectModule =
                _DisconnectOutput_FindConnectModule_SE (pMasterInfo, connect_dev, output);
        }
    }
    else if (connect_dev->devType == LX_AUD_DEV_TYPE_REN ||
        connect_dev->devType == LX_AUD_DEV_TYPE_ESREN)
    {
        //lipes
        connectModule = AUDIO_CM_FindTailModule (connect_dev);
        if (connectModule == ADEC_MODULE_NOT_DEF)
            AUD_KDRV_ERROR ("connectModule is invalid \n");
    }
    else
        AUD_KDRV_ERROR ("devType(%d) is invalid.\n", connect_dev->devType);

    return connectModule;
}

ADEC_MODULE_ID _AUDIO_DisconnectOutput_FindOutCtrlModule (AUD_MASTER_INFO_T * pMasterInfo,
    AUD_DEV_INFO_T * connect_dev, LX_AUD_MASTER_OUTPUT_T output)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID outModule = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID outCtrlModule = ADEC_MODULE_NOT_DEF;
    AUD_OUT_CTRL_MODULE_T *pOutCtrlMod = &(pMasterInfo->outCtrlMod[output]);

    if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
    {
        outModule = _gMasterInfo.adecOutMod[LX_AUD_MASTER_OUTPUT_SPDIF];

        if (pMasterInfo->spdifOutputFormat == LX_AUD_MASTER_IEC_OUT_ES)
        {
            LX_AUD_GET_DECODED_INFO_T decInfo;

            if (connect_dev == NULL)
            {
                AUD_KDRV_ERROR ("Check pConnectDevInfo \n");
                return RET_ERROR;
            }

            decInfo.ui32DecoderNum = connect_dev->index;
            KDRV_AUDIO_GetDecodedInfo (&decInfo);

#ifndef _AUDIO_FPGA_TEST
            MIXED_IP_AUDIO_SetSpdifFreq (LX_AUD_SAMPLING_FREQ_48_KHZ);
#endif
            outCtrlModule = gModESOutCtrlSpdif;
        }
        else
            outCtrlModule = pOutCtrlMod->module;
    }
    else if (output == LX_AUD_MASTER_OUTPUT_ARC)
    {
        outModule = _gMasterInfo.adecOutMod[LX_AUD_MASTER_OUTPUT_ARC];

        if (pMasterInfo->arcOutputFormat == LX_AUD_MASTER_IEC_OUT_ES)
        {
            LX_AUD_GET_DECODED_INFO_T decInfo;

            if (connect_dev == NULL)
            {
                AUD_KDRV_ERROR ("Check pConnectDevInfo \n");
                return RET_ERROR;
            }

            decInfo.ui32DecoderNum = connect_dev->index;
            KDRV_AUDIO_GetDecodedInfo (&decInfo);
#ifdef CHIP_NAME_m19
            if (pMasterInfo->earcOnOff == ON)
                MIXED_IP_AUDIO_SetArcClockSrc (AUD_ARC_CLOCK_SRC_FRPLL);
            else
                MIXED_IP_AUDIO_SetArcClockSrc (AUD_ARC_CLOCK_SRC_DTO);
#endif
            MIXED_IP_AUDIO_SetArcFreq (LX_AUD_SAMPLING_FREQ_48_KHZ);
            outCtrlModule = gModESOutCtrlArc;
        }
        else
            outCtrlModule = pOutCtrlMod->module;
    }
    else
    {
        outModule = _gMasterInfo.adecOutMod[output];

        outCtrlModule = pOutCtrlMod->module;
    }

    // Flush & Disconnect Modules
    AUDIO_IMC_SendCmd (ADEC_CMD_STOP, outModule);
    AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, outModule);

    retVal = AUDIO_CM_DisconnectModules (outCtrlModule, outModule);
    if (retVal != RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed!!!\n", retVal);
        return ADEC_MODULE_NOT_DEF;
    }

    AUDIO_IMC_SendCmd (ADEC_CMD_STOP, outCtrlModule);
    AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, outCtrlModule);

    return outCtrlModule;
}

/**
 * enable/disable mute of the output control module for the speaker.
 * @param   outCtrlModule   [in] output control module id.
 * @param   mute            [in] enable/disable mute
 * @see     AUDIO_DisconnectOutputIndex()
 */
static void _AUDIO_SetOutCtrlMute (ADEC_MODULE_ID outCtrlModule, int mute)
{
    OutctrlCmdSetMute setOutCtrlMute = { };

    if (outCtrlModule == ADEC_MODULE_NOT_DEF)
        return;

    setOutCtrlMute.Mute = mute;
    AUDIO_IMC_SendCmdParam (OUTCTRL_CMD_SET_MUTE, outCtrlModule,
        sizeof (setOutCtrlMute), &setOutCtrlMute);

    return;
}

/**
 * Disconnect other device to Master Outputs.
 * @see
*/
SINT32 AUDIO_DisconnectOutputIndex (AUD_DEV_INFO_T * connect_dev, UINT32 index,
    LX_AUD_MASTER_OUTPUT_T output)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID connectModule = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID outCtrlModule = ADEC_MODULE_NOT_DEF;
    AUD_MASTER_INFO_T *pMasterInfo = &_gMasterInfo;
    AUD_OUT_CTRL_MODULE_T *pOutCtrlMod = NULL;

    retVal = _AUDIO_DisconnectOutput_CheckParams (pMasterInfo, connect_dev, index, output);
    if (retVal < RET_OK)
        return RET_ERROR;
    else if (retVal > RET_OK)
        return RET_OK;

    AUD_MAS_LOCK ();

    pOutCtrlMod = &(pMasterInfo->outCtrlMod[output]);

    // Enable internal mute
    if (output == LX_AUD_MASTER_OUTPUT_SPEAKER && pOutCtrlMod->ui32Mute == 0)
    {
        _AUDIO_SetOutCtrlMute (pOutCtrlMod->module, TRUE);
        // OUT_SPK에 mute 설정 후에 OUT_SPK에서 PCM으로 mute가 깔리기 전에 fadeout
        // 처리된 pcm데이터가 지나갈 수 있도록 해당 시간만큼 sleep으로 기다림 (약 20ms정도됨)
        // fadeout이 충분히 지나가도록 25ms sleep 추가함
        msleep (25);
    }

    if (connect_dev->devType == LX_AUD_DEV_TYPE_MAS)
    {
        connectModule =
            _AUDIO_DisconnectOutput_FindConnectModule (pMasterInfo, connect_dev, output);
        if (connectModule == ADEC_MODULE_NOT_DEF)
        {
            // Disable internal mute
            if (output == LX_AUD_MASTER_OUTPUT_SPEAKER && pOutCtrlMod->ui32Mute == 0)
                _AUDIO_SetOutCtrlMute (pOutCtrlMod->module, FALSE);

            AUD_MAS_UNLOCK ();
            AUD_KDRV_ERROR ("AUDIO_DisconnectOutput_FindConnectModule failed.\n");
            return RET_ERROR;
        }
    }
    else if ((connect_dev->devType == LX_AUD_DEV_TYPE_ESREN) &&
        ((connect_dev->devOutType == LX_AUD_DEV_OUT_ES
                && pMasterInfo->spdifOutputFormat == LX_AUD_MASTER_IEC_OUT_ES)
            || (connect_dev->devOutType == LX_AUD_DEV_OUT_ES
                && pMasterInfo->arcOutputFormat == LX_AUD_MASTER_IEC_OUT_ES)
            || (connect_dev->devOutType == LX_AUD_DEV_OUT_PCM
                && pMasterInfo->spdifOutputFormat == LX_AUD_MASTER_IEC_OUT_PCM)
            || (connect_dev->devOutType == LX_AUD_DEV_OUT_PCM
                && pMasterInfo->arcOutputFormat == LX_AUD_MASTER_IEC_OUT_PCM)))
    {
        connectModule = AUDIO_CM_FindTailModule (connect_dev);
    }
    else
        connectModule = ADEC_MODULE_NOT_DEF;

    // Disconnect outCtrlModule to outModule
    outCtrlModule = _AUDIO_DisconnectOutput_FindOutCtrlModule (pMasterInfo, connect_dev, output);
    if (outCtrlModule == ADEC_MODULE_NOT_DEF)
    {
        // Disable internal mute
        if (output == LX_AUD_MASTER_OUTPUT_SPEAKER && pOutCtrlMod->ui32Mute == 0)
            _AUDIO_SetOutCtrlMute (pOutCtrlMod->module, FALSE);

        AUD_MAS_UNLOCK ();
        AUD_KDRV_ERROR ("_AUDIO_DisconnectOutput_FindOutCtrlModule(%d) failed!!!\n", retVal);
        return RET_ERROR;
    }

    // Disable internal mute
    if (output == LX_AUD_MASTER_OUTPUT_SPEAKER && pOutCtrlMod->ui32Mute == 0)
        _AUDIO_SetOutCtrlMute (pOutCtrlMod->module, FALSE);

    // Disconnect connectModule to outCtrlModule
    if (connectModule != ADEC_MODULE_NOT_DEF)
    {
        retVal = AUDIO_CM_DisconnectModules (connectModule, outCtrlModule);
        if (retVal != RET_OK)
        {
            AUD_MAS_UNLOCK ();
            AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }
    }
    else
        AUDIO_CM_DisconnectInputModules (outCtrlModule);

    // for ResetConnectMaster : fix SPDIF connect error after reume
    if (g_DuringReset == TRUE || g_AudKdrv.bSuspended == TRUE)
    {
        if (pOutCtrlMod->connect_dev)
            _gMasterInfo.preConnectDev[output] = pOutCtrlMod->connect_dev->dev;
        else
            _gMasterInfo.preConnectDev[output] = LX_AUD_DEV_NONE;
        _gMasterInfo.preConnectUseSE[output] = pOutCtrlMod->ui32UseSE;
        _gMasterInfo.preConnectUseDAP[output] = pOutCtrlMod->ui32UseDAP;
        _gMasterInfo.preConnectUseAISE[output] = pOutCtrlMod->ui32UseAISE;
        _gMasterInfo.preConnectIndex[output] = pOutCtrlMod->ui32ConnectIndex;
    }

    pOutCtrlMod->ui32UseSE = FALSE;
    pOutCtrlMod->ui32UseDAP = FALSE;
    pOutCtrlMod->ui32UseVX = FALSE;
    pOutCtrlMod->ui32UseAISE = FALSE;
    pOutCtrlMod->connect_dev = NULL;
    pOutCtrlMod->ui32ConnectIndex = DEFAULT_DEV_INDEX;

#ifdef CHIP_NAME_e60
    // E60A0
    if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
    {
        MIXED_IP_AUDIO_SwitchSpdifClock (false);
    }

    gbConnectingOutput[output] = false;
#endif

    AUD_MAS_UNLOCK ();

    con_noti ("DisconnectDev:%x, output:%d\n", connect_dev->dev, output);

    return RET_OK;
}
