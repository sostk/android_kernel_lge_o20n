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
#include "audio_drv_hal.h"

#include "audio_imc_func.h"
#include "audio_buffer.h"

#include "audio_drv_master.h"
#include "audio_drv_debug.h"
#include "audio_drv_manager.h"
#include "audio_drv_decoder.h"
#include "audio_drv_renderer.h"
#include "audio_drv_hal_mixedIP.h"
#include "hdmi_kapi.h"
#include "fwload_wov.h"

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
// For Main Decoder Index for Clock Setting and SPDIF ES Output
extern AUD_DECODER_ID_T _gMainAudioIndex;
// For force disconnecting SPDIF PCM Output

// DTO Rate
extern LX_AUD_CLOCK_SRC_T g_setSpdifClockSrc;
extern LX_AUD_CLOCK_SRC_T g_setArcClockSrc;
extern LX_AUD_CLOCK_SRC_T g_setSpeakerClockSrc;

extern LX_AUD_MS12_VERSION_T gKdrvAudMS12Ver;

// For count of connnection of DD+ Encoder and DD Converter.
extern UINT32 _gCntConnectDDPEnc;
extern UINT32 _gCntConnectAACEnc;
extern UINT32 _gCntConnectMATEnc;
extern LX_AUD_MASTER_IEC_OUT_ENCODED_T g_AudSpdifIecOutEncodedType;
extern LX_AUD_MASTER_IEC_OUT_ENCODED_T g_AudArcIecOutEncodedType;
extern UINT32 g_AudDDPEncoderInChannel;
extern UINT32 g_AudDDPEncoderAcmod;
extern bool g_AudDDPEncoderAtmos;
extern enum DDPENC_MODE g_AudDDPEncoderMode;

extern ADEC_MODULE_ID gAdecOutMod[LX_AUD_MASTER_OUTPUT_MAX];

extern ADEC_MODULE_ID gModPcmRen;
extern ADEC_MODULE_ID gModDDPEnc;
extern ADEC_MODULE_ID gModAACEnc;
extern int gModMATEnc;
extern ADEC_MODULE_ID gModSpdifSelEnc;
extern ADEC_MODULE_ID gModArcSelEnc;
extern ADEC_MODULE_ID gModEarcSelEnc;
extern ADEC_MODULE_ID gModMixer0;
extern ADEC_MODULE_ID gModAISE;
extern ADEC_MODULE_ID gModSE;
extern ADEC_MODULE_ID gModDap;
extern ADEC_MODULE_ID gModESOutCtrlSpdif;
extern ADEC_MODULE_ID gModESOutCtrlArc;

extern ADEC_MODULE_ID gModPcmcvtDAP;
extern AUD_SE_CONFIG gAudSeConfig;

extern LX_AUD_MASTER_DAP_VIRTUALIZER_MODE_T gDapVirtualizerMode;

extern bool gbSetSeDownmix;
extern bool gbSeDownmixed;
extern BOOLEAN gbIsOTTEnabled;

extern BOOLEAN gbDisabledATMOSNoti;
extern LX_AUD_SAMPLING_FREQ_T g_arcFrameRate;
extern UINT32 gArcOutModeFormat;
extern UINT32 gArcEsOutCtrlCh;

extern ADEC_MODULE_ID gModPcmcvtARC;

LX_AUD_MASTER_IEC_OUT_ENCODED_T _gAudPreSpdifIecOutEncodedType = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;
LX_AUD_MASTER_IEC_OUT_ENCODED_T _gAudPreArcIecOutEncodedType = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;

LX_AUD_CODEC_T gArcOutputCodecType = LX_AUD_CODEC_PCM;
// refer to SCDCR-4193
// use acmod to set channel allocation when earc pcm pass through
// 2 ch (acmod 2), 6ch (5.1ch acmod 7), 8ch (7.1ch acmod 21), others (acmod 21)
UINT32 gEarcOutputAcmod = 2;

/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/
#ifdef CHIP_NAME_e60
bool gbConnectingOutput[LX_AUD_MASTER_OUTPUT_MAX];
#endif

// AUDIO_OpenMaster can be called by ALSA

// ResetConnect
UINT32 _gPreConnectDev[LX_AUD_MASTER_OUTPUT_MAX] =
    { LX_AUD_DEV_NONE, LX_AUD_DEV_NONE, LX_AUD_DEV_NONE, LX_AUD_DEV_NONE };
UINT32 _gPreConnectUseSE[LX_AUD_MASTER_OUTPUT_MAX] = { FALSE, FALSE, FALSE, FALSE };
UINT32 _gPreConnectUseDAP[LX_AUD_MASTER_OUTPUT_MAX] = { FALSE, FALSE, FALSE, FALSE };
UINT32 _gPreConnectUseAISE[LX_AUD_MASTER_OUTPUT_MAX] = { FALSE, FALSE, FALSE, FALSE };


UINT32 _gPreConnectIndex[LX_AUD_MASTER_OUTPUT_MAX] =
    { DEFAULT_DEV_INDEX, DEFAULT_DEV_INDEX, DEFAULT_DEV_INDEX,
    DEFAULT_DEV_INDEX
};

extern SINT32 AUDIO_SetDelay (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_DELAY_T * pDelayConfig);
#ifdef INCLUDE_KDRV_HDMI20
extern int KDRV_HDMI21_HAL_Rx_GetAudioChannelStatusInfo (UINT8 port,
    LX_HDMI_AUDIO_INFO_CHANNEL_STATUS_T * pHdmiAudioInfoChannelStatus, int size);
#endif
extern SINT32 _SetEarcOnOff (AUD_MASTER_INFO_T * pMasterInfo, BOOLEAN bOnOff);
extern void _AUDIO_SetDdpEncoderParams (enum DDPENC_MODE encoderMode, UINT32 acmod, bool bIsATMOS);
extern SINT32 AUDIO_SetProtectMode (struct aud_renderer_info *info, UINT32 bOnOff);

static ADEC_MODULE_ID _AUDIO_DisconnectOutput_FindConnectModule (AUD_MASTER_INFO_T * pMasterInfo,
    AUD_DEV_INFO_T * connect_dev, LX_AUD_MASTER_OUTPUT_T output);
SINT32 AUDIO_DisconnectOutputIndex (AUD_DEV_INFO_T * connect_dev, UINT32 index,
    LX_AUD_MASTER_OUTPUT_T output);

static SINT32 _DisconnectOutputIndex (AUD_DEV_INFO_T * connect_dev, UINT32 index,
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
            if (_gMasterInfo.outCtrlMod[i].bUseSE == TRUE)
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
            if (_gMasterInfo.outCtrlMod[i].bUseDAP == TRUE)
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
            if (_gMasterInfo.outCtrlMod[i].bUseAISE == TRUE)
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
    AUD_OUT_CTRL_MODULE_T *pOutCtrlMod = &(pMasterInfo->outCtrlMod[output]);
    AUD_MOD_INFO_T *pOutCtrlModInfo = NULL;
    UINT32 i = 0;

    if (connect_dev == NULL)
    {
        con_debug ("connect_dev is NULL.\n");
        return RET_ERROR;
    }

    if (pOutCtrlMod->connect_dev != connect_dev)
    {
        if (pOutCtrlMod->connect_dev)
            con_debug ("Other device(0x%x.0x%x) is already connected to %d.\n",
                pOutCtrlMod->connect_dev->dev, connect_dev->dev, output);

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
            con_debug ("pOutCtrlModInfo is NULL.\n");
            return RET_ERROR;
        }

        for (i = 0; i < pOutCtrlModInfo->numInPort; i++)
        {
            if (pOutCtrlModInfo->inPort[i].mod != ADEC_MODULE_NOT_DEF)
                break;
        }

        if ((i >= pOutCtrlModInfo->numInPort) ||        // there is no module connected in input port.
            (connect_dev->index == _gMainAudioIndex
                && connect_dev->devType == LX_AUD_DEV_TYPE_REN) || (index == _gMainAudioIndex))
        {
            if (pOutCtrlMod->connect_dev)
            {
                con_noti ("disconnecting current output. connect_dev:0x%x output:%d",
                    pOutCtrlMod->connect_dev->dev, output);
                _DisconnectOutputIndex (pOutCtrlMod->connect_dev,
                    pOutCtrlMod->ui32ConnectIndex, output);
            }
        }
        else
        {
            con_debug ("main index(%d) is same(%d).\n", _gMainAudioIndex, connect_dev->index);
            return RET_ERROR;
        }
    }
    else
    {
        if (((output == LX_AUD_MASTER_OUTPUT_SPDIF)
                && (_gAudPreSpdifIecOutEncodedType != g_AudSpdifIecOutEncodedType))
            || ((output == LX_AUD_MASTER_OUTPUT_ARC)
                && (_gAudPreArcIecOutEncodedType != g_AudArcIecOutEncodedType)))
        {
            if (pOutCtrlMod->connect_dev)
            {
                con_noti ("disconnecting current output. connect_dev:0x%x output:%d",
                    pOutCtrlMod->connect_dev->dev, output);
                _DisconnectOutputIndex (pOutCtrlMod->connect_dev,
                    pOutCtrlMod->ui32ConnectIndex, output);
            }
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
    else if ((index != _gMainAudioIndex && index != DEFAULT_IEC_OUTPUT_INDEX)
        && (((output == LX_AUD_MASTER_OUTPUT_SPDIF)
                && (g_AudSpdifIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS))
            || ((output == LX_AUD_MASTER_OUTPUT_ARC)
                && (g_AudArcIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS))))
    {
        con_error ("index(%u) is not main index(%d) nor defualt PCM index(%d)\n", index,
            _gMainAudioIndex, DEFAULT_IEC_OUTPUT_INDEX);
        return RET_ERROR;
    }
    else if ((index == DEFAULT_IEC_OUTPUT_INDEX) && (output == LX_AUD_MASTER_OUTPUT_SPDIF
            || output == LX_AUD_MASTER_OUTPUT_ARC))
    {
        if (pOutCtrlMod->connect_dev)
        {
            con_error ("Connect PCM(auto): Other device(%#x.%#x) is already connected to %d.\n",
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
            && _gAudPreSpdifIecOutEncodedType == g_AudSpdifIecOutEncodedType)
        {
            con_info ("SpdifIecOutEncodedType(Pre:%d, Cur:%d) \n",
                _gAudPreSpdifIecOutEncodedType, g_AudSpdifIecOutEncodedType);
            return RET_OK_ALREADY_CONNECTED;
        }
    }
    else if (output == LX_AUD_MASTER_OUTPUT_ARC)
    {
        if (pOutCtrlMod->connect_dev &&
            pOutCtrlMod->connect_dev->dev == LX_AUD_DEV_MAS0
            && _gAudPreArcIecOutEncodedType == g_AudArcIecOutEncodedType)
        {
            con_info ("ArcIecOutEncodedType(Pre:%d,Cur:%d) \n",
                _gAudPreArcIecOutEncodedType, g_AudArcIecOutEncodedType);
            return RET_OK_ALREADY_CONNECTED;
        }
    }

    con_debug ("ArcIecOutEncodedType(Pre:%d,Cur:%d) \n",
        _gAudPreArcIecOutEncodedType, g_AudArcIecOutEncodedType);

    return RET_OK;
}

ADEC_MODULE_ID _AUDIO_ConnectOutput_FindOutModule (AUD_MASTER_INFO_T *
    pMasterInfo, AUD_DEV_INFO_T * connect_dev, LX_AUD_MASTER_OUTPUT_T output)
{
    ADEC_MODULE_ID outModule = gAdecOutMod[LX_AUD_MASTER_OUTPUT_SPDIF];

    if (output >= LX_AUD_MASTER_OUTPUT_MAX)
    {
        AUD_KDRV_ERROR ("output(%d) is invalid.\n", output);
        return RET_ERROR;
    }

    outModule = gAdecOutMod[output];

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
                if ((g_AudSpdifIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DD)
                    || (g_AudSpdifIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DDP)
                    || (g_AudSpdifIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_AAC)
                    || (g_AudSpdifIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_MAT))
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

        gEarcOutputAcmod = 2;   // default setting stereo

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
#ifdef INCLUDE_KDRV_HDMI20
                KDRV_HDMI21_HAL_Rx_GetAudioChannelStatusInfo (port, &hdmiAudioInfoChannelStatus,
                    sizeof (LX_HDMI_AUDIO_INFO_CHANNEL_STATUS_T));
#endif
                MIXED_IP_AUDIO_SetEarcChannelStatus (&hdmiAudioInfoChannelStatus);

                pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (connect_dev->index);
                if (pDecInfo != NULL)
                {
                    if (pDecInfo->decParam.codecType == LX_AUD_CODEC_PCM)
                    {
                        if (pDecInfo->decParam.pcmInfo.ui32NumberOfChannel == 2)
                        {
                            setArcIecChannel.ch = 2;
                            gArcEsOutCtrlCh = 2;
                        }
                        else if (pDecInfo->decParam.pcmInfo.ui32NumberOfChannel == 6)
                        {
                            setArcIecChannel.ch = 8;
                            gArcEsOutCtrlCh = 8;
                            gEarcOutputAcmod = 7;
                        }
                        else
                        {
                            setArcIecChannel.ch = 8;
                            gArcEsOutCtrlCh = 8;
                            gEarcOutputAcmod = 21;
                        }
                    }
                    else if (pDecInfo->decParam.codecType == LX_AUD_CODEC_MAT)
                    {
                        setArcIecChannel.ch = 8;
                        gArcEsOutCtrlCh = 8;
                    }
                    else
                    {
                        setArcIecChannel.ch = 2;
                        gArcEsOutCtrlCh = 2;
                    }

                    if (pDecInfo->decParam.codecType == LX_AUD_CODEC_PCM)
                        gArcOutModeFormat = 0;  // PCM
                    else
                        gArcOutModeFormat = 1;  // ES

                    if (pDecInfo->decParam.codecType == LX_AUD_CODEC_PCM)
                        setArcIec958Valid.value = 0;
                }

                setArcBypass.sw_bypass = 1;
                AUD_KDRV_DEBUG ("index:%d, input:%d, codec:%d, iec958:%d\n", connect_dev->index,
                    decInfo.input, pDecInfo->decParam.codecType, setArcIec958Valid.value);
            }
            else
            {
                AUD_RENDER_INFO_T *pRenderInfo = NULL;

                pRenderInfo = KDRV_AUDIO_GetRendererInfoIndex (connect_dev->index);
                if (pRenderInfo && pRenderInfo->bPcmMultiChannel)
                {
                    setArcIecChannel.ch = 8;
                    gArcEsOutCtrlCh = 8;
                    if (pRenderInfo->renderParam.ui32NumOfChannel == 2)
                        gEarcOutputAcmod = 2;
                    else if (pRenderInfo->renderParam.ui32NumOfChannel == 6)
                        gEarcOutputAcmod = 7;
                    else
                        gEarcOutputAcmod = 21;
                    gArcOutModeFormat = 0;      // PCM
                    setArcIec958Valid.value = 0;
                    setArcBypass.sw_bypass = 0;
                    AUD_KDRV_DEBUG ("index:%d, bPcmMultiChannel:%d, NumOfChannel:%d\n",
                        connect_dev->index, pRenderInfo->bPcmMultiChannel,
                        pRenderInfo->renderParam.ui32NumOfChannel);
                }
                else
                {
                    setArcBypass.sw_bypass = 0;
                    gArcOutModeFormat = 1;      // ES
                    setArcIecChannel.ch = 2;
                    gArcEsOutCtrlCh = 2;
                    AUD_KDRV_DEBUG ("index:%d, input:%d, iec958:%d\n", connect_dev->index,
                        decInfo.input, setArcIec958Valid.value);
                }
            }
#endif
        }
        else
        {
            if (connect_dev->devType == LX_AUD_DEV_TYPE_MAS)
            {
                if ((g_AudArcIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DD)
                    || (g_AudArcIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DDP)
                    || (g_AudArcIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_AAC)
                    || (g_AudArcIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_MAT))
                {
                    setArcIec958Valid.value = 1;
                    gArcOutModeFormat = 1;      // ES
                }
                else
                {
                    setArcIec958Valid.value = 0;
                    gArcOutModeFormat = 0;      // PCM
                }
            }
            else
            {
                setArcIec958Valid.value = 0;
                gArcOutModeFormat = 0;  // PCM
            }

            setArcBypass.sw_bypass = 0;
            if (g_AudArcIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_PCM)
            {
                AUD_RENDER_INFO_T *pRenderInfo = NULL;

                pRenderInfo = KDRV_AUDIO_GetRendererInfoIndex (connect_dev->index);
                if (pRenderInfo && pRenderInfo->bPcmMultiChannel)
                {
                    if (pRenderInfo->renderParam.ui32NumOfChannel == 2)
                        gEarcOutputAcmod = 2;
                    else if (pRenderInfo->renderParam.ui32NumOfChannel == 6)
                        gEarcOutputAcmod = 7;
                    else
                        gEarcOutputAcmod = 21;

                    AUD_KDRV_DEBUG ("index:%d, PcmMultiChannel:%d, acmod:%d\n", connect_dev->index,
                        pRenderInfo->bPcmMultiChannel, gEarcOutputAcmod);
                }
                else
                    gEarcOutputAcmod = 2;
                setArcIecChannel.ch = 8;
                gArcEsOutCtrlCh = 8;
            }
            else
            {
                setArcIecChannel.ch = 2;
                gArcEsOutCtrlCh = 2;
            }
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
        MIXED_IP_AUDIO_SetEarcChannel (setArcIecChannel.ch, gEarcOutputAcmod);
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
        || (output == LX_AUD_MASTER_OUTPUT_SPEAKER) || (output == LX_AUD_MASTER_OUTPUT_HP))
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
            pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (_gMainAudioIndex);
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
            AUD_RENDER_INFO_T *pRenderInfo = NULL;

            pRenderInfo = KDRV_AUDIO_GetRendererInfoIndex (connect_dev->index);
            if (pRenderInfo == NULL)
            {
                AUD_KDRV_ERROR ("GetRendererInfo(%d) error\n", connect_dev->index);
                return ADEC_MODULE_NOT_DEF;
            }

            outputSamplingFreq = inputSamplingFreq;

            if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
                outCtrlModule = gModESOutCtrlSpdif;
            else
            {
                outCtrlModule = gModESOutCtrlArc;
                gArcOutputCodecType = pRenderInfo->decCodecType;
            }

            outputFormat = LX_AUD_MASTER_IEC_OUT_ES;
        }
        else
        {
            LX_AUD_MASTER_IEC_OUT_ENCODED_T outEncodedType = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;

            switch (output)
            {
                case LX_AUD_MASTER_OUTPUT_SPDIF:
                    outEncodedType = g_AudSpdifIecOutEncodedType;
                    outCtrlModule = gModESOutCtrlSpdif;
                    break;

                case LX_AUD_MASTER_OUTPUT_ARC:
                    outEncodedType = g_AudArcIecOutEncodedType;
                    outCtrlModule = gModESOutCtrlArc;
                    break;
                case LX_AUD_MASTER_OUTPUT_SPEAKER:
                case LX_AUD_MASTER_OUTPUT_HP:
                    outCtrlModule = pOutCtrlMod->module;
                    break;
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

                case LX_AUD_MASTER_IEC_OUT_ENCODED_PCM:
                    outputFormat = LX_AUD_MASTER_IEC_OUT_PCM;
                    outputSamplingFreq = LX_AUD_SAMPLING_FREQ_48_KHZ;
                    arcOutputCodecType = LX_AUD_CODEC_PCM;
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
                gArcOutputCodecType = arcOutputCodecType;

                pMasterInfo->arcOutputFormat = outputFormat;
                pMasterInfo->arcSamplingFreq = outputSamplingFreq;

                MIXED_IP_AUDIO_SetArcFreq (outputSamplingFreq);
                KDRV_AUDIO_UpdateArcSamplingFreq (inputSamplingFreq, outputSamplingFreq,
                    pMasterInfo->arcOutputFormat);
                break;
            case LX_AUD_MASTER_OUTPUT_SPEAKER:
            case LX_AUD_MASTER_OUTPUT_HP:
                outputFormat = LX_AUD_MASTER_IEC_OUT_PCM;
                outputSamplingFreq = pOutCtrlMod->samplingFreq;

                MIXED_IP_AUDIO_SetSpeakerFreq (outputSamplingFreq);
                KDRV_AUDIO_UpdateSpeakerSamplingFreq (inputSamplingFreq, outputSamplingFreq,
                    outputFormat);
                break;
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
        iecOutEncodedType = g_AudSpdifIecOutEncodedType;
    }
    else if (pConnectOutput->output == LX_AUD_MASTER_OUTPUT_ARC)
    {
        encoderModule = gModArcSelEnc;
        iecOutEncodedType = g_AudArcIecOutEncodedType;
    }
    else
    {
        AUD_KDRV_ERROR ("Output (%d) is invalid!!!\n", pConnectOutput->output);
        return ADEC_MODULE_NOT_DEF;
    }

    if (((_gCntConnectDDPEnc == ENCODER_CONNECTION_COUNT)
            && ((iecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DDP)
                || (iecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DD)))
        || ((_gCntConnectAACEnc == ENCODER_CONNECTION_COUNT)
            && (iecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_AAC))
        || ((_gCntConnectMATEnc == ENCODER_CONNECTION_COUNT)
            && (iecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_MAT)))
    {
        if (gKdrvAudMS12Ver != LX_AUD_MS12_VERSION_V20)
        {
            retVal =
                AUDIO_CM_ConnectModules (pMasterInfo->alloc_dev, bypassModule,
                encoderModule, AUD_BUFFER_TYPE_ENC);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n",
                    bypassModule, encoderModule, retVal);
                return ADEC_MODULE_NOT_DEF;
            }

            retVal =
                AUDIO_CM_ConnectModulePort (pMasterInfo->alloc_dev, pcmRenModule,
                MOD_OUT_PORT (1), bypassModule, MOD_IN_PORT (0));
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n",
                    pcmRenModule, bypassModule, retVal);
                return ADEC_MODULE_NOT_DEF;
            }

            AUDIO_IMC_SendCmd (ADEC_CMD_INIT, bypassModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_START, bypassModule);
        }
        else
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
        }

        // set ddp encoder.
        if ((pConnectOutput->output == LX_AUD_MASTER_OUTPUT_ARC)
            && (g_AudArcIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DDP))
            _AUDIO_SetDdpEncoderParams (DDPENC_MODE_DDP, g_AudDDPEncoderAcmod,
                g_AudDDPEncoderAtmos);
        else
            _AUDIO_SetDdpEncoderParams (DDPENC_MODE_DD, g_AudDDPEncoderAcmod, g_AudDDPEncoderAtmos);

        if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20)
        {
            PcmRenCmdSetArcAtmosOut setAtmosOut = { };

            if ((g_AudDDPEncoderAtmos == TRUE) && (g_AudDDPEncoderMode == DDPENC_MODE_DDP))
                setAtmosOut.atmos_out = 1;
            else
                setAtmosOut.atmos_out = 0;

            AUDIO_IMC_SendCmdParam (PCMREN_CMD_SET_ARC_ATMOS_OUT, gModPcmRen,
                sizeof (PcmRenCmdSetArcAtmosOut), &setAtmosOut);
        }

        // Set downmix mode in PCM_RENDERER module
        {
            PcmRenCmdSetDownmixMcRaw setPcmRenDownmixMcRaw = { };

            if (g_AudDDPEncoderMode == DDPENC_MODE_DD)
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
            setAacEncParam.i_ch_mode = (g_AudDDPEncoderAcmod > 7) ? 7 : g_AudDDPEncoderAcmod;

            AUDIO_IMC_SendCmdParam (AACENC_CMD_SET_PARAM, gModAACEnc,
                sizeof (AacEncCmdSetParam), &setAacEncParam);
        }

#if 0
        // set mat encoder.
        {
            MatEncCmdSetParam setMatEncParam = { };
            setMatEncParam.mat_mode = 1;
            AUDIO_IMC_SendCmdParam (MATENC_CMD_SET_PARAM, gModMATEnc,
                sizeof (MatEncCmdSetParam), &setMatEncParam);
        }
#endif

        AUDIO_IMC_SendCmd (ADEC_CMD_INIT, encoderModule);
        AUDIO_IMC_SendCmd (ADEC_CMD_START, encoderModule);
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, pcmRenModule);
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, encoderModule);

        KDRV_AUDIO_SetDolbyDecoderParam ();
    }

    if (iecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_AAC)
        _gCntConnectAACEnc++;
    else if (iecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_MAT)
        _gCntConnectMATEnc++;
    else
        _gCntConnectDDPEnc++;

    AUD_KDRV_DEBUG ("_gCntConnectDDPEnc(%d) _gCntConnectMATEnc(%d) _gCntConnectAACEnc(%d).\n",
            _gCntConnectDDPEnc, _gCntConnectMATEnc, _gCntConnectAACEnc);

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

/**
 *  Connect PCMREN or MIX_0 to bypass to DAP or AISE to SE with SE DOWNMIX MODE, MS12 V13
 *  and LGSE_MODE.
 *      SE DOWNMIX MODE     MS12 V13            LGSE MODE
 *      PCMREN              true : Bypass       DAP + SE
 *      PCMREN              true : Bypass       AISE + SE
 *      true:PCMREN         true : Bypass       SE
 *      false:MIX_0                             SE
 *      MIX_0                                   NONE
 *   @return : if LGSE_MODE is NONE, MIX_0, otherwise SE.
 */
static ADEC_MODULE_ID _ConnectOutput_DAP_SE (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T * pConnectOutput)
{
    SINT32 retVal = RET_OK;
    LX_AUD_MASTER_OUTPUT_T output = pConnectOutput->output;
    ADEC_MODULE_ID bypassModule = ADEC_MODULE_BYPASS_D1;
    ADEC_MODULE_ID connectInModule = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID connectOutModule = ADEC_MODULE_NOT_DEF;
    bool bOtherOutUseDAP = false;
    bool bOtherOutUseSE = false;

    bOtherOutUseDAP = _AUDIO_CheckUseDAP (output);
    bOtherOutUseSE = _AUDIO_CheckUseSE (output);

    con_noti ("UseDAP:%d UseSE:%d.\n", bOtherOutUseDAP, bOtherOutUseSE);

    if ((bOtherOutUseDAP != true) && (bOtherOutUseSE != true))
    {
        // connect DAP to SE
        connectOutModule = gModSE;
        connectInModule = gModDap;
        retVal =
            AUDIO_CM_ConnectModules (pMasterInfo->alloc_dev, connectInModule, connectOutModule,
            AUD_BUFFER_TYPE_NONE);
        if (retVal != RET_OK)
        {
            con_error ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n", connectInModule,
                connectOutModule, retVal);
            return ADEC_MODULE_NOT_DEF;
        }

        // Set SE Bypass Mode for saving Mips.
        {
            SeCmdSetBypass setSeBypass = { };

            setSeBypass.bypass = 1;     // 0 is bypass disabled.
            AUDIO_IMC_SendCmdParam (SE_CMD_SET_BYPASS, gModSE, sizeof (SeCmdSetBypass),
                &setSeBypass);
        }

        {
            SeCmdSetInpChannelConfig setSeInChannelConfig = { };

            if (gDapVirtualizerMode == LX_AUD_MASTER_DAP_VIRTUALIZER_ON_2_0_2)
                setSeInChannelConfig.num_input_channels = 4;
            else
                setSeInChannelConfig.num_input_channels = 2;

            setSeInChannelConfig.input_acmod = gAudSeConfig.acmod;
            AUDIO_IMC_SendCmdParam (SE_CMD_SET_INP_CH_CONFIG, gModSE,
                sizeof (SeCmdSetInpChannelConfig), &setSeInChannelConfig);

            gAudSeConfig.in_ch = setSeInChannelConfig.num_input_channels;
        }

        AUDIO_IMC_SendCmd (ADEC_CMD_START, gModSE);

        // connect Bypass to DAP
        connectOutModule = connectInModule;
        if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V13)
        {
            connectInModule = bypassModule;
            retVal =
                AUDIO_CM_ConnectModules (pMasterInfo->alloc_dev, connectInModule,
                connectOutModule, AUD_BUFFER_TYPE_NONE);
            if (retVal != RET_OK)
            {
                con_error ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n",
                    connectInModule, connectOutModule, retVal);
                return ADEC_MODULE_NOT_DEF;
            }

            connectOutModule = connectInModule;
        }

        // connect PCMREN to DAP or Bypass
        connectInModule = gModPcmRen;
        retVal =
            AUDIO_CM_ConnectModulePort (pMasterInfo->alloc_dev, connectInModule,
            MOD_OUT_PORT (2), connectOutModule, MOD_IN_PORT (0));
        if (retVal != RET_OK)
        {
            con_error ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n",
                connectInModule, connectOutModule, retVal);
            return ADEC_MODULE_NOT_DEF;
        }

        connectInModule = connectOutModule;

        AUDIO_IMC_SendCmd (ADEC_CMD_INIT, gModDap);
        AUDIO_IMC_SendCmd (ADEC_CMD_START, gModDap);
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, gModPcmRen);
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, gModDap);

        if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V13)
        {
            AUDIO_IMC_SendCmd (ADEC_CMD_INIT, bypassModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_START, bypassModule);
        }
    }

    return gModSE;
}

static ADEC_MODULE_ID _ConnectOutput_AISE_SE (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T * pConnectOutput)
{
    SINT32 retVal = RET_OK;
    LX_AUD_MASTER_OUTPUT_T output = pConnectOutput->output;
    ADEC_MODULE_ID bypassModule = ADEC_MODULE_BYPASS_D1;
    ADEC_MODULE_ID connectInModule = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID connectOutModule = ADEC_MODULE_NOT_DEF;
    bool bOtherOutUseAISE = false;
    bool bOtherOutUseSE = false;

    bOtherOutUseAISE = _AUDIO_CheckUseAISE (output);
    bOtherOutUseSE = _AUDIO_CheckUseSE (output);

    con_noti ("UseAISE:%d UseSE:%d.\n", bOtherOutUseAISE, bOtherOutUseSE);

    if ((bOtherOutUseAISE != true) && (bOtherOutUseSE != true))
    {
        // connect AISE to SE
        connectInModule = gModAISE;
        connectOutModule = gModSE;
        retVal =
            AUDIO_CM_ConnectModules (pMasterInfo->alloc_dev, connectInModule, connectOutModule,
            AUD_BUFFER_TYPE_NONE);
        if (retVal != RET_OK)
        {
            con_error ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n", connectInModule,
                connectOutModule, retVal);
            return ADEC_MODULE_NOT_DEF;
        }

        // Set SE Bypass Mode for saving Mips.
        {
            SeCmdSetBypass setSeBypass = { };

            setSeBypass.bypass = 0;     // 1 is bypass
            AUDIO_IMC_SendCmdParam (SE_CMD_SET_BYPASS, gModSE, sizeof (SeCmdSetBypass),
                &setSeBypass);
        }

        {
            SeCmdSetInpChannelConfig setSeInChannelConfig = { };

            if (gbDisabledATMOSNoti == TRUE)
                setSeInChannelConfig.num_input_channels = DEFAULT_SE_IN_6CH;
            else
                setSeInChannelConfig.num_input_channels = DEFAULT_SE_IN_8CH;
            setSeInChannelConfig.input_acmod = gAudSeConfig.acmod;
            AUDIO_IMC_SendCmdParam (SE_CMD_SET_INP_CH_CONFIG, gModSE,
                sizeof (SeCmdSetInpChannelConfig), &setSeInChannelConfig);

            gAudSeConfig.in_ch = setSeInChannelConfig.num_input_channels;
        }

        AUDIO_IMC_SendCmd (ADEC_CMD_START, gModSE);

        // connect Bypass to AISE
        connectOutModule = connectInModule;
        if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V13)
        {
            connectInModule = bypassModule;
            retVal =
                AUDIO_CM_ConnectModules (pMasterInfo->alloc_dev, connectInModule,
                connectOutModule, AUD_BUFFER_TYPE_NONE);
            if (retVal != RET_OK)
            {
                con_error ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n",
                    connectInModule, connectOutModule, retVal);
                return ADEC_MODULE_NOT_DEF;
            }
            connectOutModule = connectInModule;
        }

        // connect PCMREN to Bypass
        connectInModule = gModPcmRen;
        if (gbDisabledATMOSNoti == TRUE)
            retVal =
                AUDIO_CM_ConnectModulePort (pMasterInfo->alloc_dev, connectInModule,
                MOD_OUT_PORT (3), connectOutModule, MOD_IN_PORT (0));
        else
            retVal =
                AUDIO_CM_ConnectModulePort (pMasterInfo->alloc_dev, connectInModule,
                MOD_OUT_PORT (2), connectOutModule, MOD_IN_PORT (0));
        if (retVal != RET_OK)
        {
            con_error ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n",
                connectInModule, connectOutModule, retVal);
            return ADEC_MODULE_NOT_DEF;
        }

        connectInModule = connectOutModule;

        {
            AisoundCmdSetModel aiseModel;
            AisoundCmdSetWeight aiseWeight;
            struct fwload_wov_image_info img_info;

            if (fwload_wov_get_image_info ("model", &img_info) != 0)
                con_error ("_AUDIO_AddModuleMaster(AISE, %x) failed!!!\n", gModAISE);

            con_noti ("Load LNE model %pap 0x%08X\n", &img_info.phys_addr, img_info.size);

            aiseModel.gen_flags = AISOUND_CMD_GEN1_FLAG | AISOUND_CMD_GEN2_FLAG;
            aiseModel.addr = img_info.phys_addr;
            aiseModel.size = img_info.size;
            AUDIO_IMC_SendCmdParam (AISOUND_CMD_SET_MODEL, gModAISE,
                sizeof (AisoundCmdSetModel), &aiseModel);

            if (fwload_wov_get_image_info ("weight1", &img_info) != 0)
                con_error ("_AUDIO_AddModuleMaster(AISE, %x) failed!!!\n", gModAISE);

            con_noti ("Load LNE weight1 %pap 0x%08X\n", &img_info.phys_addr, img_info.size);

            aiseWeight.gen_flags = AISOUND_CMD_GEN1_FLAG;
            aiseWeight.addr = img_info.phys_addr;
            aiseWeight.size = img_info.size;
            AUDIO_IMC_SendCmdParam (AISOUND_CMD_SET_WEIGHT, gModAISE,
                sizeof (AisoundCmdSetModel), &aiseWeight);

            if (fwload_wov_get_image_info ("weight2", &img_info) != 0)
                con_error ("_AUDIO_AddModuleMaster(AISE, %x) failed!!!\n", gModAISE);

            con_noti ("Load LNE weight2 %pap 0x%08X\n", &img_info.phys_addr, img_info.size);

            aiseWeight.gen_flags = AISOUND_CMD_GEN2_FLAG;
            aiseWeight.addr = img_info.phys_addr;
            aiseWeight.size = img_info.size;
            AUDIO_IMC_SendCmdParam (AISOUND_CMD_SET_WEIGHT, gModAISE,
                sizeof (AisoundCmdSetModel), &aiseWeight);
        }

        AUDIO_IMC_SendCmd (ADEC_CMD_INIT, gModAISE);
        AUDIO_IMC_SendCmd (ADEC_CMD_START, gModAISE);
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, gModPcmRen);

        if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V13)
        {
            AUDIO_IMC_SendCmd (ADEC_CMD_INIT, bypassModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_START, bypassModule);
        }
    }

    return gModSE;
}

static ADEC_MODULE_ID _ConnectOutput_SE (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T * pConnectOutput)
{
    SINT32 retVal = RET_OK;
    LX_AUD_MASTER_OUTPUT_T output = pConnectOutput->output;
    ADEC_MODULE_ID connectInModule = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID connectOutModule = ADEC_MODULE_NOT_DEF;
    bool bOtherOutUseSE = false;

    bOtherOutUseSE = _AUDIO_CheckUseSE (output);

    con_noti ("UseSE:%d\n", bOtherOutUseSE);

    if (bOtherOutUseSE != true)
    {
        // Disconnect MIX_0 or PCMREN to SE
        connectOutModule = gModSE;
        if (gbSetSeDownmix == true)
        {
            connectInModule = gModPcmRen;

            if (gbDisabledATMOSNoti == TRUE)
            {
                retVal =
                    AUDIO_CM_ConnectModulePort (pMasterInfo->alloc_dev, connectInModule,
                    MOD_OUT_PORT (3), connectOutModule, MOD_IN_PORT (0));
            }
            else
            {
                retVal =
                    AUDIO_CM_ConnectModulePort (pMasterInfo->alloc_dev, connectInModule,
                    MOD_OUT_PORT (2), connectOutModule, MOD_IN_PORT (0));
            }
        }
        else
        {
            connectInModule = gModMixer0;

            retVal =
                AUDIO_CM_ConnectModules (pMasterInfo->alloc_dev, connectInModule, connectOutModule,
                AUD_BUFFER_TYPE_NONE);
        }

        if (retVal != RET_OK)
        {
            con_error ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n",
                connectInModule, connectOutModule, retVal);
            return ADEC_MODULE_NOT_DEF;
        }

        connectInModule = connectOutModule;

        {
            SeCmdSetInpChannelConfig setSeInChannelConfig = { };

            if (gbSetSeDownmix == true)
            {
                if (gbDisabledATMOSNoti == TRUE)
                    setSeInChannelConfig.num_input_channels = DEFAULT_SE_IN_6CH;
                else
                    setSeInChannelConfig.num_input_channels = DEFAULT_SE_IN_8CH;
            }
            else
                setSeInChannelConfig.num_input_channels = SE_DOWNMIX_IN_CH;
            setSeInChannelConfig.input_acmod = gAudSeConfig.acmod;
            AUDIO_IMC_SendCmdParam (SE_CMD_SET_INP_CH_CONFIG, gModSE,
                sizeof (SeCmdSetInpChannelConfig), &setSeInChannelConfig);

            gAudSeConfig.in_ch = setSeInChannelConfig.num_input_channels;
        }

        AUDIO_IMC_SendCmd (ADEC_CMD_START, gModSE);
    }

    return gModSE;
}

static ADEC_MODULE_ID _ConnectOutput_FindConnectModule_SE (AUD_MASTER_INFO_T * pMasterInfo,
    AUD_DEV_INFO_T * connect_dev, LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T * pConnectOutput)
{
    LX_AUD_MASTER_OUTPUT_T output = pConnectOutput->output;
    AUD_OUT_CTRL_MODULE_T *pOutCtrlMod = &(pMasterInfo->outCtrlMod[output]);
    bool bUseSE = pOutCtrlMod->bUseSE;
    bool bUseDAP = pOutCtrlMod->bUseDAP;
    bool bUseAISE = pOutCtrlMod->bUseAISE;

    con_noti ("bUseDAP:%d, bUseAISE:%d, bUseSE:%d.\n", bUseDAP, bUseAISE, bUseSE);

    if (bUseDAP)
        return _ConnectOutput_DAP_SE (pMasterInfo, pConnectOutput);
    else if (bUseAISE)
        return _ConnectOutput_AISE_SE (pMasterInfo, pConnectOutput);
    else if (bUseSE)
        return _ConnectOutput_SE (pMasterInfo, pConnectOutput);

    return gModMixer0;
}

ADEC_MODULE_ID _AUDIO_ConnectOutput_FindConnectModule (AUD_MASTER_INFO_T * pMasterInfo,
    AUD_DEV_INFO_T * connect_dev, LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T * pConnectOutput)
{
    ADEC_MODULE_ID connectModule = ADEC_MODULE_NOT_DEF;
    LX_AUD_MASTER_OUTPUT_T output = pConnectOutput->output;

    if (connect_dev->devType == LX_AUD_DEV_TYPE_MAS)
    {
        if ((output == LX_AUD_MASTER_OUTPUT_SPDIF) || (output == LX_AUD_MASTER_OUTPUT_ARC))
        {
            ADEC_MODULE_ID selEnc = ADEC_MODULE_NOT_DEF;
            LX_AUD_MASTER_IEC_OUT_ENCODED_T iecOutEncodedType = LX_AUD_MASTER_IEC_OUT_ENCODED_NONE;

            if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
                iecOutEncodedType = g_AudSpdifIecOutEncodedType;
            else
                iecOutEncodedType = g_AudArcIecOutEncodedType;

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
                    ADEC_MODULE_ID outModule = gAdecOutMod[LX_AUD_MASTER_OUTPUT_ARC];
                    ArcCmdSetIecChannel setArcIecChannel = { };

                    gEarcOutputAcmod = 2;

                    if (gModArcSelEnc == gModMATEnc)
                    {
                        setArcIecChannel.ch = 8;
                        gArcEsOutCtrlCh = 8;
                    }
                    else
                    {
                        setArcIecChannel.ch = 2;
                        gArcEsOutCtrlCh = 2;
                    }

                    MIXED_IP_AUDIO_SetEarcOutputFormat (_gMasterInfo.arcOutputFormat,
                        g_arcFrameRate);
                    MIXED_IP_AUDIO_SetEarcChannel (setArcIecChannel.ch, gEarcOutputAcmod);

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
            else if (iecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_PCM)
            {
                if (output == LX_AUD_MASTER_OUTPUT_ARC)
                {
                    ADEC_MODULE_ID outModule = gAdecOutMod[LX_AUD_MASTER_OUTPUT_ARC];
                    ArcCmdSetIecChannel setArcIecChannel = { };

                    connectModule = gModPcmRen;
                    setArcIecChannel.ch = 8;

                    MIXED_IP_AUDIO_SetEarcOutputFormat (_gMasterInfo.arcOutputFormat,
                        g_arcFrameRate);
                    MIXED_IP_AUDIO_SetEarcChannel (setArcIecChannel.ch, gEarcOutputAcmod);

                    AUDIO_IMC_SendCmdParam (ARC_CMD_SET_IEC_CHANNEL, outModule,
                        sizeof (ArcCmdSetIecChannel), &setArcIecChannel);
                    AUDIO_IMC_SendCmd (ADEC_CMD_STOP, outModule);
                    AUDIO_IMC_SendCmd (ADEC_CMD_START, outModule);

                    con_debug ("ch %d, acmod %d.\n", setArcIecChannel.ch, gEarcOutputAcmod);
                }
            }
            else
            {
                AUD_OUT_CTRL_MODULE_T *pOutCtrlMod = &(pMasterInfo->outCtrlMod[output]);
                bool bUseSE = pOutCtrlMod->bUseSE;

                connectModule =
                    _ConnectOutput_FindConnectModule_SE (pMasterInfo, connect_dev, pConnectOutput);

                if ((output == LX_AUD_MASTER_OUTPUT_ARC) && (gAudSeConfig.out_ch == 4) && bUseSE)
                {
                    SINT32 retVal = RET_OK;

                    retVal =
                        AUDIO_CM_ConnectModules (NULL, connectModule, gModPcmcvtARC,
                        AUD_BUFFER_TYPE_NONE);
                    if (retVal != RET_OK)
                    {
                        con_error ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n", connectModule,
                            gModPcmcvtARC, retVal);
                    }

                    connectModule = gModPcmcvtARC;

                    AUDIO_IMC_SendCmd (ADEC_CMD_INIT, gModPcmcvtARC);
                    AUDIO_IMC_SendCmd (ADEC_CMD_START, gModPcmcvtARC);
                }
            }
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

void AUDIO_SetLGSEMode (LX_AUD_MASTER_LGSE_MODE_T * pLgseMode)
{
    LX_AUD_MASTER_OUTPUT_T output;
    AUD_OUT_CTRL_MODULE_T *pOutCtrlMod;

    if (!pLgseMode)
    {
        con_error ("pLgseMode is NULL.\n");
        return;
    }

    output = pLgseMode->output;
    pOutCtrlMod = &(_gMasterInfo.outCtrlMod[output]);

    if ((pOutCtrlMod->bUseSE != pLgseMode->bUseSE)
        || (pOutCtrlMod->bUseDAP != pLgseMode->bUseDAP)
        || (pOutCtrlMod->bUseVX != pLgseMode->bUseVX)
        || (pOutCtrlMod->bUseAISE != pLgseMode->bUseAISE))
    {
        if (pOutCtrlMod->connect_dev)
        {
            con_noti ("disconnecting current output. connect_dev:%#x output:%d",
                pOutCtrlMod->connect_dev->dev, output);
            AUDIO_DisconnectOutputIndex (pOutCtrlMod->connect_dev, pOutCtrlMod->ui32ConnectIndex,
                output);
        }
    }

    AUD_MAS_LOCK ();

    pOutCtrlMod->bUseSE = pLgseMode->bUseSE;
    pOutCtrlMod->bUseDAP = pLgseMode->bUseDAP;
    pOutCtrlMod->bUseVX = pLgseMode->bUseVX;
    pOutCtrlMod->bUseAISE = pLgseMode->bUseAISE;

    AUD_MAS_UNLOCK ();

    con_noti ("output:%d, SE:%d, DAP:%d, VX:%d, AISE:%d\n", output, pOutCtrlMod->bUseSE,
        pOutCtrlMod->bUseDAP, pOutCtrlMod->bUseVX, pOutCtrlMod->bUseAISE);
}

SINT32 _ConnectOutputIndex (AUD_DEV_INFO_T * connect_dev,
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

    if (output >= LX_AUD_MASTER_OUTPUT_MAX)
    {
        AUD_KDRV_ERROR ("Invalid Connection Trial(output:%d)\n", output);
        return RET_ERROR;
    }

    gbSeDownmixed = true;

    pOutCtrlMod = &(pMasterInfo->outCtrlMod[output]);

    retVal = _AUDIO_ConnectOutput_CheckParams (pMasterInfo, connect_dev, pConnectOutput);
    if (retVal < RET_OK)
        return RET_ERROR;
    else if (retVal > RET_OK)
    {
        pOutCtrlMod->ui32ConnectIndex = index;
        return RET_OK;
    }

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
    else if (output == LX_AUD_MASTER_OUTPUT_SPEAKER || output == LX_AUD_MASTER_OUTPUT_HP)
        MIXED_IP_AUDIO_SetDTOIntSrc (output, g_setSpeakerClockSrc, LX_AUD_MASTER_SPDIF_PCM);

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

    if ((output == LX_AUD_MASTER_OUTPUT_ARC)
        && (g_AudArcIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_PCM))
    {
        connectModule = gModPcmRen;

        retVal =
            AUDIO_CM_ConnectModulePort (pMasterInfo->alloc_dev, connectModule,
            MOD_OUT_PORT (2), outCtrlModule, MOD_IN_PORT (0));
        if (retVal != RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n", connectModule,
                outCtrlModule, retVal);
            goto error_connect_connect;
        }
    }
    else
    {
        retVal =
            AUDIO_CM_ConnectModules (pMasterInfo->alloc_dev, connectModule, outCtrlModule,
            AUD_BUFFER_TYPE_NONE);
        if (retVal != RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n", connectModule,
                outCtrlModule, retVal);
            goto error_connect_connect;
        }
    }

    pOutCtrlMod->connect_dev = connect_dev;
    pOutCtrlMod->ui32ConnectIndex = index;
    _gPreConnectDev[output] = LX_AUD_DEV_NONE;
    _gPreConnectUseSE[output] = FALSE;
    _gPreConnectUseDAP[output] = FALSE;
    _gPreConnectUseAISE[output] = FALSE;
    _gPreConnectIndex[output] = DEFAULT_DEV_INDEX;

    if (output == LX_AUD_MASTER_OUTPUT_SPDIF)
        _gAudPreSpdifIecOutEncodedType = g_AudSpdifIecOutEncodedType;
    else if (output == LX_AUD_MASTER_OUTPUT_ARC)
        _gAudPreArcIecOutEncodedType = g_AudArcIecOutEncodedType;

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

#ifdef HAVE_EARC
    if (pMasterInfo->earcOnOff == ON)
       _SetEarcOnOff (&_gMasterInfo, pMasterInfo->earcOnOff);
    //MIXED_IP_AUDIO_ClearEarcInterrupt ();
#endif

    con_noti ("connectDev:%s(%x), output:%d\n", connect_dev->name, connect_dev->dev, output);

    return RET_OK;

  error_connect_connect:
    (void) _AUDIO_DisconnectOutput_FindConnectModule (pMasterInfo, connect_dev, output);

  error_connect_outctrl:
    (void) AUDIO_CM_DisconnectModules (outCtrlModule, outModule);

  error_connect:
#ifdef CHIP_NAME_e60
    gbConnectingOutput[output] = false;
#endif

    return RET_ERROR;
}

/**
 * Connect other device to Master Outputs with index.
 * SE -> 4ch -> PCMCVT -> 2ch -> OUT_ARC -> ARC for Q-Symphony.
 * @see
*/
SINT32 AUDIO_ConnectOutputIndex (AUD_DEV_INFO_T * connect_dev,
    LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T * pConnectOutput)
{
    SINT32 retVal = RET_OK;

    AUD_MAS_LOCK ();

    retVal =  _ConnectOutputIndex (connect_dev, pConnectOutput);
    if (retVal < RET_OK)
    {
        AUD_MAS_UNLOCK ();
        return RET_ERROR;
    }

    AUD_MAS_UNLOCK ();

    return RET_OK;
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

    if (index == _gMainAudioIndex)
    {
        AUD_KDRV_DEBUG_TMP ("this index(%u) is main index(%d)\n", index, _gMainAudioIndex);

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
            index, _gMainAudioIndex, pOutCtrlMod->ui32ConnectIndex);
        return RET_OK;
    }
    else
    {
        AUD_KDRV_DEBUG_TMP
            ("this index(%u) is not main index(%d) nor connected index(%u)\n",
            index, _gMainAudioIndex, pOutCtrlMod->ui32ConnectIndex);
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

    if (((_gCntConnectDDPEnc == ENCODER_DISCONNECTION_COUNT)
            && ((preIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DDP)
                || (preIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_DD)))
        || ((_gCntConnectAACEnc == ENCODER_DISCONNECTION_COUNT)
            && (preIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_AAC))
        || ((_gCntConnectMATEnc == ENCODER_DISCONNECTION_COUNT)
            && (preIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_MAT)))
    {
        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, encoderModule);
        AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, encoderModule);

        KDRV_AUDIO_SetDolbyDecoderParam ();

        if (gKdrvAudMS12Ver != LX_AUD_MS12_VERSION_V20)
        {
            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, bypassModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, bypassModule);

            retVal = AUDIO_CM_DisconnectModules (bypassModule, encoderModule);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
                return ADEC_MODULE_NOT_DEF;
            }

            retVal = AUDIO_CM_DisconnectModules (pcmRenModule, bypassModule);
        }
        else
            retVal = AUDIO_CM_DisconnectModules (pcmRenModule, encoderModule);

        if (retVal != RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
            return ADEC_MODULE_NOT_DEF;
        }

        if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20)
        {
            PcmRenCmdSetArcAtmosOut setAtmosOut;

            setAtmosOut.atmos_out = 0;

            AUDIO_IMC_SendCmdParam (PCMREN_CMD_SET_ARC_ATMOS_OUT,
                pcmRenModule, sizeof (PcmRenCmdSetArcAtmosOut), &setAtmosOut);
        }
    }

    if (preIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_AAC)
    {
        if (_gCntConnectAACEnc > 0)
            _gCntConnectAACEnc--;
        else
            AUD_KDRV_DEBUG ("_gCntConnectAACEnc(%d) is not greater than 0.\n", _gCntConnectAACEnc);
    }
    else if (preIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_MAT)
    {
        if (_gCntConnectMATEnc > 0)
            _gCntConnectMATEnc--;
        else
            AUD_KDRV_DEBUG ("_gCntConnectMATEnc(%d) is not greater than 0.\n", _gCntConnectMATEnc);
    }
    else
    {
        if (_gCntConnectDDPEnc > 0)
            _gCntConnectDDPEnc--;
        else
            AUD_KDRV_DEBUG ("_gCntConnectDDPEnc(%d) is not greater than 0.\n", _gCntConnectDDPEnc);
    }

    AUD_KDRV_DEBUG ("_gCntConnectDDPEnc(%d) _gCntConnectMATEnc(%d) _gCntConnectAACEnc(%d).\n",
            _gCntConnectDDPEnc, _gCntConnectMATEnc, _gCntConnectAACEnc);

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

static ADEC_MODULE_ID _DisconnectOutput_DAP_SE (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_OUTPUT_T output)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID bypassModule = ADEC_MODULE_BYPASS_D1;
    ADEC_MODULE_ID connectInModule = gModMixer0;
    ADEC_MODULE_ID connectOutModule = gModMixer0;
    bool bOtherOutUseDAP = false;

    bOtherOutUseDAP = _AUDIO_CheckUseDAP (output);

    con_noti ("UseDAP:%d.\n", bOtherOutUseDAP);

    if (bOtherOutUseDAP != true)
    {
        // Disconnect PCMREN to bypass
        connectInModule = gModPcmRen;

        if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V13)
        {
            connectOutModule = bypassModule;

            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, connectOutModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, connectOutModule);

            retVal = AUDIO_CM_DisconnectModules (connectInModule, connectOutModule);
            if (retVal != RET_OK)
            {
                con_error ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
                return ADEC_MODULE_NOT_DEF;
            }

            connectInModule = connectOutModule;
        }

        // Disconnect PCMREN or bypass to DAP
        connectOutModule = gModDap;

        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, gModDap);
        AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, gModDap);

        retVal = AUDIO_CM_DisconnectModules (connectInModule, connectOutModule);
        if (retVal != RET_OK)
        {
            con_error ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
            return ADEC_MODULE_NOT_DEF;
        }

        connectInModule = connectOutModule;

        // Check connection between DAP and PCM Renderer and disconnect meta data.
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, gModPcmRen);
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, gModDap);

        // Disconnect DAP to SE
        connectOutModule = gModSE;

        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, gModSE);
        AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, gModSE);

        retVal = AUDIO_CM_DisconnectModules (connectInModule, connectOutModule);
        if (retVal != RET_OK)
        {
            con_error ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
            return ADEC_MODULE_NOT_DEF;
        }

        // Set SE Bypass Mode for saving Mips.
        {
            SeCmdSetBypass setSeBypass = { };

            setSeBypass.bypass = 0;     // 1 is bypass
            AUDIO_IMC_SendCmdParam (SE_CMD_SET_BYPASS, gModSE,
                sizeof (SeCmdSetBypass), &setSeBypass);
        }

        connectInModule = connectOutModule;
    }

    return gModSE;
}

static ADEC_MODULE_ID _DisconnectOutput_AISE_SE (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_OUTPUT_T output)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID bypassModule = ADEC_MODULE_BYPASS_D1;
    ADEC_MODULE_ID connectInModule = gModMixer0;
    ADEC_MODULE_ID connectOutModule = gModMixer0;
    bool bOtherOutUseAISE = false;

    bOtherOutUseAISE = _AUDIO_CheckUseAISE (output);

    con_noti ("UseAISE:%d.\n", bOtherOutUseAISE);

    if (bOtherOutUseAISE != true)
    {
        // Disconnect PCMREN to bypass
        connectInModule = gModPcmRen;

        if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V13)
        {
            connectOutModule = gModPcmRen;

            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, bypassModule);
            AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, bypassModule);

            retVal = AUDIO_CM_DisconnectModules (connectInModule, connectOutModule);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
                return ADEC_MODULE_NOT_DEF;
            }

            retVal = AUDIO_CM_DisconnectModules (bypassModule, gModAISE);
            if (retVal != RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
                return ADEC_MODULE_NOT_DEF;
            }

            connectInModule = connectOutModule;
        }

        // Disconnect PCMREN or bypass to AISE
        connectOutModule = gModAISE;

        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, gModAISE);
        AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, gModAISE);

        retVal = AUDIO_CM_DisconnectModules (connectInModule, connectOutModule);
        if (retVal != RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
            return ADEC_MODULE_NOT_DEF;
        }

        connectInModule = connectOutModule;

        // Check connection between DAP and PCM Renderer and disconnect meta data.
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, gModPcmRen);

        // Disconnect AISE to SE
        connectOutModule = gModSE;

        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, gModSE);
        AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, gModSE);

        retVal = AUDIO_CM_DisconnectModules (connectInModule, connectOutModule);
        if (retVal != RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
            return ADEC_MODULE_NOT_DEF;
        }

        connectInModule = connectOutModule;

        // Set SE Bypass Mode for saving Mips.
        {
            SeCmdSetBypass setSeBypass = { };

            setSeBypass.bypass = 0;     // 1 is bypass
            AUDIO_IMC_SendCmdParam (SE_CMD_SET_BYPASS, gModSE,
                sizeof (SeCmdSetBypass), &setSeBypass);

            fwload_wov_free_image ("model");
            fwload_wov_free_image ("weight1");
            fwload_wov_free_image ("weight2");
        }
    }

    return gModSE;
}

static ADEC_MODULE_ID _DisconnectOutput_SE (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_OUTPUT_T output)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID connectInModule = gModMixer0;
    ADEC_MODULE_ID connectOutModule = gModMixer0;
    bool bOtherOutUseSE = false;

    bOtherOutUseSE = _AUDIO_CheckUseSE (output);

    con_noti ("UseSE:%d\n", bOtherOutUseSE);

    if (bOtherOutUseSE != true)
    {
        // Disconnect PCMREN or MIX_0 to SE
        if (gbSetSeDownmix == true)
            connectInModule = gModPcmRen;
        else
            connectInModule = gModMixer0;

        con_noti ("SeDownmix:%d\n", gbSetSeDownmix);

        connectOutModule = gModSE;

        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, gModSE);
        AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, gModSE);

        retVal = AUDIO_CM_DisconnectModules (connectInModule, connectOutModule);
        if (retVal != RET_OK)
        {
            con_error ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);
            return ADEC_MODULE_NOT_DEF;
        }

        connectInModule = connectOutModule;
    }

    return gModSE;
}

static ADEC_MODULE_ID _DisconnectOutput_FindConnectModule_SE (AUD_MASTER_INFO_T * pMasterInfo,
    AUD_DEV_INFO_T * connect_dev, LX_AUD_MASTER_OUTPUT_T output)
{
    AUD_OUT_CTRL_MODULE_T *pOutCtrlMod = &(pMasterInfo->outCtrlMod[output]);
    bool bUseSE = pOutCtrlMod->bUseSE;
    bool bUseDAP = pOutCtrlMod->bUseDAP;
    bool bUseAISE = pOutCtrlMod->bUseAISE;

    if (bUseDAP == TRUE)
        return _DisconnectOutput_DAP_SE (pMasterInfo, output);
    else if (bUseAISE)
        return _DisconnectOutput_AISE_SE (pMasterInfo, output);
    else if (bUseSE)
        return _DisconnectOutput_SE (pMasterInfo, output);

    return gModMixer0;
}

ADEC_MODULE_ID _AUDIO_DisconnectOutput_FindConnectModule (AUD_MASTER_INFO_T * pMasterInfo,
    AUD_DEV_INFO_T * connect_dev, LX_AUD_MASTER_OUTPUT_T output)
{
    ADEC_MODULE_ID connectModule = gModMixer0;

    if (connect_dev->devType == LX_AUD_DEV_TYPE_MAS)
    {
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
            else if (preIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_PCM)
                connectModule = gModPcmRen;
            else
            {
                AUD_OUT_CTRL_MODULE_T *pOutCtrlMod = &(pMasterInfo->outCtrlMod[output]);
                bool bUseSE = pOutCtrlMod->bUseSE;

                connectModule =
                    _DisconnectOutput_FindConnectModule_SE (pMasterInfo, connect_dev, output);

                if ((output == LX_AUD_MASTER_OUTPUT_ARC) && (gAudSeConfig.out_ch == 4) && bUseSE)
                {
                    SINT32 retVal = RET_OK;

                    retVal = AUDIO_CM_DisconnectModules (connectModule, gModPcmcvtARC);
                    if (retVal != RET_OK)
                    {
                        con_error ("AUDIO_CM_DisconnectModules(%d,%d) failed(%d)!!!\n",
                            connectModule, gModPcmcvtARC, retVal);
                    }

                    connectModule = gModPcmcvtARC;

                    AUDIO_IMC_SendCmd (ADEC_CMD_STOP, gModPcmcvtARC);
                    AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, gModPcmcvtARC);
                }
            }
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
        outModule = gAdecOutMod[LX_AUD_MASTER_OUTPUT_SPDIF];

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
        outModule = gAdecOutMod[LX_AUD_MASTER_OUTPUT_ARC];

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
            MIXED_IP_AUDIO_SetArcFreq (LX_AUD_SAMPLING_FREQ_48_KHZ);
            outCtrlModule = gModESOutCtrlArc;
        }
        else
        {
            if (_gAudPreArcIecOutEncodedType == LX_AUD_MASTER_IEC_OUT_ENCODED_PCM)
                outCtrlModule = gModESOutCtrlArc;
            else
                outCtrlModule = pOutCtrlMod->module;
        }
    }
    else
    {
        outModule = gAdecOutMod[output];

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

static SINT32 _DisconnectOutputIndex (AUD_DEV_INFO_T * connect_dev, UINT32 index,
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
            AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(%d) failed!!!\n", retVal);
            return RET_ERROR;
        }
    }
    else
        AUDIO_CM_DisconnectInputModules (outCtrlModule);

    if (connect_dev->devOutType == LX_AUD_DEV_OUT_ES)
    {
        struct aud_renderer_info *info;

        info = KDRV_AUDIO_GetRendererInfo (connect_dev);
        if (info)
            AUDIO_SetProtectMode (info, TRUE);
    }

    // for ResetConnectMaster : fix SPDIF connect error after reume
    if (g_DuringReset == TRUE || g_AudKdrv.bSuspended == TRUE)
    {
        if (pOutCtrlMod->connect_dev)
            _gPreConnectDev[output] = pOutCtrlMod->connect_dev->dev;
        else
            _gPreConnectDev[output] = LX_AUD_DEV_NONE;
        _gPreConnectUseSE[output] = pOutCtrlMod->bUseSE;
        _gPreConnectUseDAP[output] = pOutCtrlMod->bUseDAP;
        _gPreConnectUseAISE[output] = pOutCtrlMod->bUseAISE;
        _gPreConnectIndex[output] = pOutCtrlMod->ui32ConnectIndex;
        con_noti ("SE:%d, DAP:%d, AISE:%d\n", _gPreConnectUseSE[output], _gPreConnectUseDAP[output],
            _gPreConnectUseAISE[output]);
    }

    pOutCtrlMod->bUseSE = FALSE;
    pOutCtrlMod->bUseDAP = FALSE;
    pOutCtrlMod->bUseVX = FALSE;
    pOutCtrlMod->bUseAISE = FALSE;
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

    con_noti ("DisconnectDev:%x, output:%d\n", connect_dev->dev, output);

    return RET_OK;
}
/**
 * Disconnect other device to Master Outputs.
 * @see
*/
SINT32 AUDIO_DisconnectOutputIndex (AUD_DEV_INFO_T * connect_dev, UINT32 index,
    LX_AUD_MASTER_OUTPUT_T output)
{
    SINT32 retVal = RET_OK;

    AUD_MAS_LOCK ();

    retVal = _DisconnectOutputIndex (connect_dev, index, output);
    if (retVal < RET_OK)
    {
        AUD_MAS_UNLOCK ();
        return RET_ERROR;
    }

    AUD_MAS_UNLOCK ();
    return RET_OK;
}

bool AUDIO_IsSEUsed (void)
{
    int i;
    bool bUseSE = false;

    for (i = 0; i < LX_AUD_MASTER_OUTPUT_MAX; i++)
    {
        if (_gMasterInfo.outCtrlMod[i].bUseSE == TRUE)
        {
            bUseSE = true;
            break;
        }
    }

    con_debug ("SE is %s.\n", bUseSE ? "used" : "not used");

    return bUseSE;
}

bool AUDIO_IsDAPUsed (void)
{
    int i;
    bool bUseDAP = false;

    for (i = 0; i < LX_AUD_MASTER_OUTPUT_MAX; i++)
    {
        if (_gMasterInfo.outCtrlMod[i].bUseDAP == TRUE)
        {
            bUseDAP = true;
            break;
        }
    }

    con_debug ("DAP is %s.\n", bUseDAP ? "used" : "not used");

    return bUseDAP;
}

bool AUDIO_WasDAPUsed (void)
{
    SINT32 i;
    bool bUseDAP = false;

    for (i = 0; i < LX_AUD_MASTER_OUTPUT_MAX; i++)
    {
        if (_gPreConnectUseDAP[i] == TRUE)
        {
            bUseDAP = true;
            break;
        }
    }

    con_debug ("DAP was %s.\n", bUseDAP ? "used" : "not used");

    return bUseDAP;
}

bool AUDIO_IsAISEUsed (void)
{
    int i;
    bool bUseAISE = false;

    for (i = 0; i < LX_AUD_MASTER_OUTPUT_MAX; i++)
    {
        if (_gMasterInfo.outCtrlMod[i].bUseAISE == TRUE)
        {
            bUseAISE = true;
            break;
        }
    }

    con_debug ("AISE is %s.\n", bUseAISE ? "used" : "not used");

    return bUseAISE;
}

bool AUDIO_WasAISEUsed (void)
{
    SINT32 i;
    bool bUseAISE = false;

    for (i = 0; i < LX_AUD_MASTER_OUTPUT_MAX; i++)
    {
        if (_gPreConnectUseAISE[i] == TRUE)
        {
            bUseAISE = true;
            break;
        }
    }

    con_debug ("AISE was %s.\n", bUseAISE ? "used" : "not used");

    return bUseAISE;
}
