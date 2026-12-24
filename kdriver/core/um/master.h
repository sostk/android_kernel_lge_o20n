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



/** @file master.h
 *
 *  driver interface header for audio device. ( used only within kdriver )
 *  audio device will teach you how to make device driver with new platform.
 *
 *  @author wonchang.shin (wonchang.shin@lge.com)
 *  @version    0.1
 *  @date       2012.04.25
 *
 *  @addtogroup lg1150_audio
 *  @{
 */

#ifndef _MASTER_H_
#define _MASTER_H_

#include <linux/mutex.h>

#include "audio_kapi_master.h"
#include "manager.h"
#include "module/adec_module_list.h"
#include "imc/cmd/module_cmd_ddpenc.h"

// for multichannel speakers
#define DEFAULT_I2S_CH      2
#define DEFAULT_NUM_OF_I2S  1
#define DEFAULT_SE_IN_8CH   8
#define DEFAULT_SE_IN_6CH   6
#define SE_DOWNMIX_IN_CH    2
#define DEFAULT_VX_OUT_CH   2

// Fade In/Out control - for RTS
#define FADE_IN_OUT_DISABLE                 0           // Disable
#define FADE_IN_OUT_ENABLE_DEFAULT          1           // Enable
#define FADE_LENGTH_DEFAULT                 8           // 9(512sample)->8(256smaple) for Reducing PCM Delay
#define FADE_LENGTH_RTS                     7
#define FADE_LENGTH_1                       1
#define FADE_LENGTH_0                       0

// MIX wait length
#define MIX_WAIT_LENGTH_DEFAULT             (256*3)     // 512->768 for audio discontinuity.
#define MIX_WAIT_LENGTH_RTS                 256
#define MIX_WAIT_LENGTH_HDMI                256
#define MIX_WAIT_LENGTH_EMP                 2048
#define MIX_WAIT_LENGTH_CLIP                512

#define MS12_ENC_DEFAULT_CHANNEL            2

#ifdef CONNECT_PCMCVT_MIXER0
#define ADEC_MODULE_PCMCVT_MIXER            ADEC_MODULE_PCMCVT_P12
#define ADEC_MODULE_PCMCVT_DAP              ADEC_MODULE_PCMCVT_P13
#define ADEC_MODULE_CTRLSRC_DAP             ADEC_MODULE_CTRLSRC_P3
#endif

#define ADEC_MODULE_ES_INPUTCTRL            ADEC_MODULE_INPUTCTRL_10

#define NUM_OF_LGSE_PARAM                   3
#define NUM_OF_LGSE_MODULE                  2
#define NUM_OF_SE_UPDATE_PARAM              2
#define SIZE_OF_LGSE_PARAM                  (1024 * 32)

/**
 * AUDIO Master Output Control Module.
 */
typedef struct {
    ADEC_MODULE_ID              module;
    UINT32                      ui32Volume;
    UINT32                      ui32Mute;
    UINT32                      ui32Delay;
    UINT32                      ui32AdjustDelay;
    UINT32                      ui32Balance;
    LX_AUD_SAMPLING_FREQ_T      samplingFreq;
    LX_AUD_MASTER_OUT_MODE_T    outMode;
    UINT32                      ui32ConnectDev;
    UINT32                      ui32ConnectIndex;
    UINT32                      ui32UseSE;
    UINT32                      ui32UseDAP;
    UINT32                      ui32UseVX;
    UINT32                      ui32UseAISE;
    struct aud_dev_info *connect_dev;
} AUD_OUT_CTRL_MODULE_T;

typedef struct
{
    LX_AUD_SAMPLING_FREQ_T  samplingFreq;
    UINT32                  decInputChannel;
    UINT32                  acmod;
    bool                    bIsATMOS;
} AUD_MASTER_PCM_RENDERING_INFO_T;

/**
 * AUDIO DECODER Decoding Parameter.
 */
typedef struct
{
    UINT32                          ui32AllocDev;
    AUD_OUT_CTRL_MODULE_T           outCtrlMod[LX_AUD_MASTER_OUTPUT_MAX];
    LX_AUD_MASTER_SOUNDBAR_STATUS_T soundBarStatus;
    LX_AUD_MASTER_SOUNDBAR_PARAM_T  soundbarParam;
    LX_AUD_MASTER_IEC_OUT_T         spdifOutputFormat;  // 0 : PCM, 1 : ES
    LX_AUD_MASTER_IEC_OUT_T         arcOutputFormat;    // 0 : PCM, 1 : ES
    LX_AUD_SAMPLING_FREQ_T          spdifSamplingFreq;
    LX_AUD_SAMPLING_FREQ_T          arcSamplingFreq;
    LX_AUD_MASTER_IEC_OUT_ENCODED_T spdifIecOutEncodedType;
    LX_AUD_MASTER_IEC_OUT_ENCODED_T arcIecOutEncodedType;
    LX_AUD_MASTER_IEC_OUT_T         spdifOutputType;
    LX_AUD_MASTER_IEC_OUT_T         arcOutputType;
    UINT32                          seModeParam[NUM_OF_LGSE_PARAM][3];
    UINT32                          seParamIndex[NUM_OF_LGSE_MODULE];
    UINT32                          spdifOnOff;         // 0 : OFF, 1 : ON
    LX_AUD_MASTER_SPDIF_SCMS_T      spdifScms;
    UINT32                          spdifCategoryCode;  // US : 0x64, EU : 0x0C, JP : 0x04
    LX_AUD_MASTER_ARC_SCMS_T        arcScms;
    UINT32                          arcCategoryCode;    // US : 0x64, EU : 0x0C, JP : 0x04
    UINT32                          arcOnOff;           // 0 : OFF, 1 : ON
    BOOLEAN                         earcOnOff;          // 0 : ARC Output, 1 : EARC Output
    UINT32                          ui32I2SNum;         // 2CH : 1, 4CH : 2,... for multichannel speakers
    struct mutex                    spdifSemaphore;
    UINT32                          ui32Delay;          ///< delay ms.
    UINT32                          mixerInPortVolume[MAX_IN_PORT];     ///< volume for mixer0 input port.
    UINT32                          msmixerInPortMute[DEV_DEC_NUM];     ///< mute for MS12 Mixer input port.
    UINT32                          openCount;          ///< device open count (reference count)
    UINT32                          deGain;             ///< dialog enhancer gain

    AUD_MASTER_PCM_RENDERING_INFO_T pcmRenderingInfo[DEV_DEC_NUM];
    UINT32                          arcEsOutCtrlCh;
    UINT32                          arcOutModeFormat;   // 0 : PCM 1 : ES
    LX_AUD_SAMPLING_FREQ_T          arcFrameRate;
    LX_AUD_CODEC_T                  arcOutputCodecType;
    LX_AUD_MASTER_EARC_OUTPUT_INFO_T        earcOutputType;

    UINT32                          cntConnectDDPEnc;   // For count of connnection of DD+ Encoder and DD Converter.
    UINT32                          cntConnectAACEnc;
    UINT32                          cntConnectMATEnc;

    // For force disable ATMOS Decoding Notification for Non-ATMOS Model.
    BOOLEAN                         disabledATMOSNoti;
    BOOLEAN                         isOTTEnabled;
    BOOLEAN                         isATMOSLockingEnable;
    bool                            ac3AtmosEncodeOn;

    // Set Mixing Type to fix audio mute on playing non-MS12 codecs after playing MS12 codec with mono.
    UINT32                          sysMixMixingType;
    UINT32                          adMixMixingMode;
    UINT32                          sysMixEnableSysPort;

    bool                            ddpEncoderAtmos;    // DDP : false, ATMOS : true
    UINT32                          ddpEncoderInChannel;
    UINT32                          ddpEncoderAcmod;
    enum DDPENC_MODE                ddpEncoderMode;     // DD : DDPENC_MODE_DD, DDP : DDPENC_MODE_DDP

    // For Main Decoder Index for Clock Setting and SPDIF ES Output
    UINT32                          mainAudioIndex;
    BOOLEAN                         ms12Certi;          // for ms12 certification

    UINT32                          setSeAcmod;
    bool                            setSeDownmix;
    bool                            seDownmixed;
    LX_AUD_MASTER_DAP_VIRTUALIZER_MODE_T    dapVirtualizerMode;

    ADEC_MODULE_ID                  adecOutMod[LX_AUD_MASTER_OUTPUT_MAX];
    UINT32                          outputConnectConfig[LX_AUD_MASTER_OUTPUT_MAX][DEV_DEC_NUM];
    UINT32                          preConnectDev[LX_AUD_MASTER_OUTPUT_MAX];
    UINT32                          preConnectUseSE[LX_AUD_MASTER_OUTPUT_MAX];
    UINT32                          preConnectUseDAP[LX_AUD_MASTER_OUTPUT_MAX];
    UINT32                          preConnectUseAISE[LX_AUD_MASTER_OUTPUT_MAX];
    UINT32                          preConnectIndex[LX_AUD_MASTER_OUTPUT_MAX];
    LX_AUD_MASTER_AUDIO_PROCESSING_STATUS_T processingStatus;

    struct aud_dev_info             *alloc_dev;
} AUD_MASTER_INFO_T;

typedef struct AUD_DAP_FN_INFO {
    UINT32              dapFnMode;
    UINT32              dapSizeOfParam;
    void*               dapParam;
}   AUD_DAP_FN_INFO_T;

/**
 * AUDIO Mixer Connection Information.
 */
typedef struct
{
    ADEC_MODULE_ID modInputCtrl;
    ADEC_MODULE_ID modFader;
    ADEC_MODULE_ID modDelay;
} AUD_MIXER_CONNECT_INFO_T;

int KDRV_AUDIO_MasterInit (void);
SINT32  KDRV_AUDIO_OpenMaster(struct inode *inode, struct file *filp);
SINT32  KDRV_AUDIO_CloseMaster(struct inode *inode, struct file *filp);
long KDRV_AUDIO_IoctlMaster(struct file *filp, unsigned int cmd, unsigned long arg);
#ifdef CONFIG_COMPAT
long KDRV_AUDIO_CompatIoctlMaster(struct file *filp, unsigned int cmd, unsigned long arg);
#endif

SINT32 AUDIO_SetMixerVolume(LX_AUD_MASTER_CONFIG_MIXER_VOLUME_T *pMixerVolumeConfig);
SINT32 KDRV_AUDIO_UpdateSpdifSamplingFreq(LX_AUD_SAMPLING_FREQ_T inputSamplingFreq, LX_AUD_SAMPLING_FREQ_T outputSamplingFreq, LX_AUD_MASTER_IEC_OUT_T spdifOutputType);
SINT32 KDRV_AUDIO_UpdateArcSamplingFreq(LX_AUD_SAMPLING_FREQ_T inputSamplingFreq, LX_AUD_SAMPLING_FREQ_T outputSamplingFreq, LX_AUD_MASTER_IEC_OUT_T spdifOutputType);
#ifdef SUPPORT_DTO_SPEAKER
SINT32 KDRV_AUDIO_UpdateSpeakerSamplingFreq(LX_AUD_SAMPLING_FREQ_T inputSamplingFreq, LX_AUD_SAMPLING_FREQ_T outputSamplingFreq, LX_AUD_MASTER_IEC_OUT_T spdifOutputType);
#endif

void    AUDIO_SE_CopyFrom(void);
void    AUDIO_SE_CopyTo(void);

void KDRV_AUDIO_DisableDspInterrupt(void);

void KDRV_AUDIO_ResetMaster(void);
void KDRV_AUDIO_ResetMasterParam(void);
void KDRV_AUDIO_RestartMaster(void);
void KDRV_AUDIO_ResetDisconnectMaster(void);
void KDRV_AUDIO_ResetConnectMaster(void);

struct aud_dev_info * AUDIO_OpenMaster(void);
SINT32 AUDIO_CloseMaster(struct aud_dev_info *dev);

void AUDIO_NotifyEvent(struct aud_dev_info * dev, LX_AUD_EVENT_MSG_T eventMsg);
void AUDIO_NotifyEvent_(LX_AUD_DEV_T allocDev, LX_AUD_EVENT_MSG_T eventMsg);

AUD_MASTER_INFO_T* KDRV_AUDIO_GetMasterInfo(void);
SINT32 KDRV_AUDIO_GetMainAudioIndex(UINT32 *pMainDecIndex);

void KDRV_AUDIO_SetInputDelay (UINT32 mixerPort, UINT32 delay);

SINT32 KDRV_AUDIO_UpdatePcmRenderingInfo(UINT32 index, LX_AUD_SAMPLING_FREQ_T samplingFreq, UINT32 decInputChannel, UINT32 acmod, UINT32 bLfeEnable, bool bIsATMOS);
void KDRV_AUDIO_StartPcmRendering(void);
void KDRV_AUDIO_StopPcmRendering(void);
void KDRV_AUDIO_FlushPcmRendering(void);
BOOLEAN KDRV_AUDIO_GetDAPOnOff(void);
void KDRV_AUDIO_SetAllDelay(void);
SINT32 KDRV_AUDIO_ConnectInputCtrlMixer (ADEC_MODULE_ID modInputCtrl, ADEC_MODULE_ID modMixer,
    UINT32 mixer1Port);
SINT32 KDRV_AUDIO_DisconnectInputCtrlMixer (ADEC_MODULE_ID modInputCtrl, ADEC_MODULE_ID modMixer);
BOOLEAN KDRV_AUDIO_GetWiSAOnOff (void);
bool KDRV_AUDIO_IsSetSEDownmix (void);
bool KDRV_AUDIO_IsSEDownmixed (void);
void KDRV_AUDIO_SetSeDownmix(BOOLEAN bSetSeDownmix);

SINT32 AUDIO_SetDeGain (LX_AUD_SET_DE_GAIN_T * pSetDeGain);
SINT32 AUDIO_SetSeParamIndex (LX_AUD_MASTER_SE_ID_T seID, UINT32 paramIndex);
SINT32 AUDIO_SetDefaultSeParamIndex (LX_AUD_MASTER_SE_ID_T seID, LX_AUD_MASTER_SE_PARAM_T paramIndex);
void AUDIO_GetInputIntCount (LX_AUD_INPUT_INT_COUNT_T * pInputIntCount);
void KDRV_AUDIO_EarcDmacIrq (UINT32 intStatus);
void KDRV_AUDIO_SeteAC3AtmosEncodeOn (bool bOn);
bool KDRV_AUDIO_IseAC3AtmosEncodeOn (void);

int AUDIO_SetDAPFunction (enum LX_AUD_MASTER_DAP_FN fnMode, void *param, unsigned int size);

int AUDIO_SE_UpdateParam (LX_AUD_MASTER_SE_PARAM_T paramIndex, LX_AUD_MASTER_SE_FN_T seFnMode,
    LX_AUD_MASTER_SE_DATA_T dataOption, void *param, unsigned int param_length, unsigned int offset);
int AUDIO_SE_GetParam (LX_AUD_MASTER_SE_PARAM_T paramIndex, LX_AUD_MASTER_SE_FN_T seFnMode,
    LX_AUD_MASTER_SE_DATA_T dataOption, void *param, unsigned int param_length);
int AUDIO_SE_SendCommand (LX_AUD_MASTER_SE_PARAM_T paramIndex, LX_AUD_MASTER_SE_FN_T seFnMode,
    LX_AUD_MASTER_SE_DATA_T dataOption, ADEC_MODULE_ID module_id);
void AUDIO_SetSEFunctionAll (LX_AUD_MASTER_SE_ID_T seID, LX_AUD_MASTER_SE_PARAM_T paramIndex);
void *AUDIO_GetDAPParamAddr (enum LX_AUD_MASTER_DAP_FN fnMode);
void AUDIO_SetDAPFunctionAll (void);
int AUDIO_SE_GetSEFunctionOut (LX_AUD_MASTER_SE_ID_T seID, LX_AUD_MASTER_SE_PARAM_T paramIndex,
    LX_AUD_MASTER_SE_FN_T seFnMode, void *param, unsigned int param_length);

#endif /* _MASTER_H_ */


