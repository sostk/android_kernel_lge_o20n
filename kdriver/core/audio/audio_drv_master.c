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
#include <linux/firmware.h>

#include "audio_cfg.h"
#include "audio_drv.h"
#include "audio_drv_hal.h"

#include "audio_imc_func.h"
#include "hma_alloc.h"
#include "fwload_drv.h"
#include "audio_buffer.h"

#include "audio_drv_master.h"
#include "audio_drv_debug.h"
#include "audio_drv_manager.h"
#include "audio_drv_decoder.h"
#include "audio_drv_renderer.h"
#include "audio_drv_hal_mixedIP.h"
#include "audio_drv_capturer.h"

#include "log.h"

logm_define (aud_master, log_level_noti);
#define mas_trace(fmt,args...)	logm_trace(aud_master,fmt,##args)
#define mas_debug(fmt,args...)	logm_debug(aud_master,fmt,##args)
#define mas_info(fmt,args...)	logm_info(aud_master,fmt,##args)
#define mas_noti(fmt,args...)	logm_noti(aud_master,fmt,##args)
#define mas_error(fmt,args...)	logm_error(aud_master,fmt,##args)

#define NUM_OF_AUD_PRINT_TYPE	32
#define NUM_OF_AUD_PRINT_COLOR	8

#define DEFAULT_BYTE_PER_SEC		(48000 * 2 * 4)

DEFINE_MUTEX (_gMasterSema);

// ALSA dump
DEFINE_MUTEX (_gAlsaSema);
// Feed dump
DEFINE_MUTEX (_gFeedDumpSema);

#define AUD_MAS_LOCK()			mutex_lock(&_gMasterSema)
#define AUD_MAS_UNLOCK()		mutex_unlock(&_gMasterSema)

#define	RET_OK_ALREADY_CONNECTED			1       ///< success
#define	RET_OK_STILL_CONNECTED				2       ///< success
#define	RET_OK_ALREADY_DISCONNECTED			3       ///< success
#define	RET_OK_OTHER_CONNECTED				4       ///< success

#define ENCODER_CONNECTION_COUNT			0
#define ENCODER_DISCONNECTION_COUNT			1

//#define ENABLE_DAP_PARAM_DEBUG_PRINT

static int audio_reset = 1;
module_param (audio_reset, int, 0644);

static bool audio_auto_load_fw;
module_param (audio_auto_load_fw, bool, 0644);

static bool audio_use_new_delay = TRUE;
module_param (audio_use_new_delay, bool, 0644);

AUD_MIXER_CONNECT_INFO_T _gAudMixer0ConnectInfo[MAX_IN_PORT];
AUD_MIXER_CONNECT_INFO_T _gAudMixer1ConnectInfo[MAX_IN_PORT];
static AUD_MIXER_CONNECT_INFO_T _gAudAdMixerConnectInfo[MAX_IN_PORT];

/*----------------------------------------------------------------------------------------
	Extern Variables
----------------------------------------------------------------------------------------*/
//define register address
extern LX_AUD_MEM_CFG_S_T *pstMemCfgAud;
extern SINT32 g_AudDebugFd;

extern UINT32 g_DuringReset;
extern LX_AUD_KDRV_T g_AudKdrv;

// DTO Rate
extern LX_AUD_CLOCK_SRC_T g_setSpdifClockSrc;
extern LX_AUD_CLOCK_SRC_T g_setArcClockSrc;
extern LX_AUD_CLOCK_SRC_T g_setSpeakerClockSrc;

#ifdef KDRV_CONFIG_PM
extern bool g_audio_open_done;
#endif

extern ADEC_MODULE_ID gModMixer1;       // ADEC_MODULE_MIX_D2
extern ADEC_MODULE_ID gModMixer0;       // ADEC_MODULE_MIX_P0
extern LX_AUD_MASTER_IEC_OUT_ENCODED_T g_AudSpdifIecOutEncodedType;
extern LX_AUD_MASTER_IEC_OUT_ENCODED_T g_AudArcIecOutEncodedType;
UINT32 g_AudDDPEncoderInChannel = 6;
UINT32 g_AudDDPEncoderAcmod = 2;
bool g_AudDDPEncoderAtmos = false;      // DDP : false, ATMOS : true
enum DDPENC_MODE g_AudDDPEncoderMode = 0;       // DD : DDPENC_MODE_DD, DDP : DDPENC_MODE_DDP

extern BOOLEAN _gAudADMixPortEnable[DEV_DEC_NUM];

extern UINT32 _gSetSysMixMixingType;
extern ADEC_MODULE_ID gModADMixer;
extern ADEC_MODULE_ID gModSYSMixer;
extern ADEC_MODULE_ID gModPcmRen;
extern ADEC_MODULE_ID gModDDPEnc;
extern ADEC_MODULE_ID gModAACEnc;
extern int gModMATEnc;
extern ADEC_MODULE_ID gModSpdifSelEnc;
extern ADEC_MODULE_ID gModArcSelEnc;
extern ADEC_MODULE_ID gModEarcSelEnc;
extern ADEC_MODULE_ID gModSE;
extern ADEC_MODULE_ID gModDap;
extern LX_AUD_MASTER_SOUNDBAR_PARAM_T gSoundbarParam;
extern UINT32 gSoundBarPowerOnOff;
extern ADEC_MODULE_ID gModAISE;
extern LX_AUD_CODEC_T gArcOutputCodecType;
extern BOOLEAN gbIsOTTEnabled;
extern BOOLEAN gbIsATMOSLockingEnable;

extern SINT32 AUDIO_SetMixerMute (LX_AUD_MASTER_CONFIG_MIXER_MUTE_T * pMixerMuteConfig);
extern SINT32 AUDIO_SetMixerVolume (LX_AUD_MASTER_CONFIG_MIXER_VOLUME_T * pMixerVolumeConfig);

extern SINT32 AUDIO_GetSoundBarStatus (LX_AUD_MASTER_SOUNDBAR_STATUS_T * pSoundbarStatus);

#ifdef INCLUDE_KDRV_HDMI20
extern void HDMI21_ISRUNIT_Rx_Set_RegisterEarcDmacIsrCallBack (void (*function) (UINT32 intStatus));
#endif
extern bool AUDIO_IsDAPUsed (void);
extern bool AUDIO_WasDAPUsed (void);
extern bool AUDIO_IsAISEUsed (void);
extern bool AUDIO_WasAISEUsed (void);

/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/

// ALSA dump
UINT8 *gAlsaMemBuf;
BOOLEAN gbAlsaDumpEnable = FALSE;
UINT32 gAlsaWriteSize = 0;
UINT32 gAlsaDevice = 0;
UINT32 gAlsaWriteOffset = 0;
// Feed dump
LX_AUD_FEED_DUMP_PARAMS_T gFeedDumpParams;

AUD_MASTER_INFO_T _gMasterInfo;
AUD_DEVICE_T *_gMasterDev;

// For Main Decoder Index for Clock Setting and SPDIF ES Output
AUD_DECODER_ID_T _gMainAudioIndex = AUD_DECODER_0;

// For force disable ATMOS Decoding Notification for Non-ATMOS Model.
BOOLEAN gbDisabledATMOSNoti = FALSE;
LX_AUD_MASTER_EARC_OUTPUT_INFO_T gEarcOutputType;

LX_AUD_MASTER_AUDIO_PROCESSING_STATUS_T _gAudioProcessingStatus;
LX_AUD_MS12_VERSION_T gKdrvAudMS12Ver = LX_AUD_MS12_VERSION_NONE;
UINT32 gSysMixEnableSysPort = FALSE;    // TRUE when system input is enabled
BOOLEAN gKdrvMS12Certi = FALSE; // for ms12 certification
bool gbUseNewModule = TRUE;     // refer to bsp/hal/init/platform_init.default
bool gbUseDsp0NewModule = TRUE;
bool gbUseDsp1NewModule = FALSE;
bool gbUseNewSystemMixer = TRUE;
unsigned int gAlsaCaptureSource = 0;
module_param (gbUseNewModule, bool, 0644);
module_param (gbUseNewSystemMixer, bool, 0644);


ADEC_MODULE_ID gAdecOutMod[LX_AUD_MASTER_OUTPUT_MAX];

AUD_SE_CONFIG gAudSeConfig = {
    .in_ch = 2,
    .out_ch = 2,
    .acmod = 2,
};

UINT32 gArcOutModeFormat = 0;   // 0 : PCM 1 : ES

/* AUDIO Debug Print Type */
UINT8 *ui8AudPrintType[NUM_OF_AUD_PRINT_TYPE] =
    { "AUD_KDRV_ERROR", "AUD_KDRV_WARN", "AUD_KDRV_NOTI", "AUD_KDRV_INFO",
    "AUD_KDRV_DEBUG",
    "AUD_KDRV_TRACE", "AUD_KDRV_PRINT", "AUD_KDRV_ISR_DEBUG",
    "AUD_KDRV_MIP_DEBUG", "AUD_KDRV_DEBUG_TMP",
    "AUD_KDRV_ALSA_PRINT", "AUD_KDRV_ALSA_DEBUG", "AUD_KDRV_IPC_DEBUG",
    "AUD_KDRV_IPC_MSG0", "AUD_KDRV_IPC_MSG1",
    "AUD_KDRV_IPC_DBG_ERR", "AUD_KDRV_RM", "AUD_KDRV_RMD", "AUD_KDRV_MIP_I2C",
    "AUD_KDRV_IMC_NOTI",
    "AUD_KDRV_IMC_COM", "AUD_KDRV_IMC_DEBUG", "AUD_KDRV_PRINTF"
};

/* AUDIO Debug Print Color */
UINT8 *ui8AudPrintColor[NUM_OF_AUD_PRINT_COLOR] = {
    "COLOR_BLACK",
    "COLOR_RED",
    "COLOR_GREEN",
    "COLOR_YELLOW",
    "COLOR_BLUE",
    "COLOR_PURPLE",
    "COLOR_CYAN",
    "COLOR_GRAY",
};

LX_AUD_SAMPLING_FREQ_T g_arcFrameRate = LX_AUD_SAMPLING_FREQ_48_KHZ;
ArcCmdSetOutmode gPrevArcOutMode;

extern LX_AUD_MASTER_DAP_VIRTUALIZER_MODE_T gDapVirtualizerMode;

//This value is set by ADEC_DRV_InitModule function
static struct task_struct *_gpstAudioMonitorTask = NULL;        //Audio Monitor task

// For count of connnection of DD+ Encoder and DD Converter.
UINT32 _gCntConnectDDPEnc = 0;
UINT32 _gCntConnectAACEnc = 0;
UINT32 _gCntConnectMATEnc = 0;

// ResetConnect
extern UINT32 _gPreConnectDev[LX_AUD_MASTER_OUTPUT_MAX];
extern UINT32 _gPreConnectUseSE[LX_AUD_MASTER_OUTPUT_MAX];
extern UINT32 _gPreConnectUseDAP[LX_AUD_MASTER_OUTPUT_MAX];
extern UINT32 _gPreConnectUseAISE[LX_AUD_MASTER_OUTPUT_MAX];
extern UINT32 _gPreConnectIndex[LX_AUD_MASTER_OUTPUT_MAX];

static unsigned int wait_firmware = 3;
static DECLARE_WAIT_QUEUE_HEAD (firmware_loaded_wait);

AUD_MASTER_PCM_RENDERING_INFO_T _gAudPcmRenderingInfo[DEV_DEC_NUM];

bool gbSetSeDownmix = false;
bool gbSeDownmixed = false;
bool gbeAC3AtmosEncodeOn = ON;

extern void AUDIO_InitMasterInfo (void);
extern SINT32 AUDIO_DeallocMaster (AUD_DEV_INFO_T * alloc_dev);
extern SINT32 AUDIO_SetVolume (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_VOLUME_T * pVolumeConfig);
extern SINT32 AUDIO_SetMute (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_MUTE_T * pMuteConfig);
extern SINT32 AUDIO_SetDelay (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_DELAY_T * pDelayConfig);
extern SINT32 AUDIO_GetOutputDelay (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_OUTPUT_DELAY_T * pDelayConfig);
extern SINT32 AUDIO_SetOutputDelay (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_OUTPUT_DELAY_T * pDelayConfig);
extern SINT32 AUDIO_SetOutMode (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_OUT_MODE_T * pOutModeConfig);
extern SINT32 AUDIO_SetSpdifOutput (LX_AUD_MASTER_CONFIG_SPDIF_OUTPUT_T * pSpdifOutputConfig);
extern SINT32 AUDIO_GetSpdifOutput (LX_AUD_MASTER_CONFIG_SPDIF_OUTPUT_T * pSpdifOutputConfig);
extern SINT32 AUDIO_SetIecOutput (LX_AUD_MASTER_CONFIG_IEC_OUTPUT_T * pIecOutputConfig);
extern SINT32 AUDIO_GetIecOutput (LX_AUD_MASTER_CONFIG_IEC_OUTPUT_T * pIecOutputConfig);
extern SINT32 AUDIO_SetOutputConnectConfig (LX_AUD_MASTER_OUTPUT_CONNECT_CONFIG_T *
    pOutputConnectConfig);
extern SINT32 AUDIO_GetOutputConnectConfig (LX_AUD_MASTER_OUTPUT_CONNECT_CONFIG_T *
    pOutputConnectConfig);
extern SINT32 AUDIO_GetEarcOutputInfo (LX_AUD_MASTER_EARC_OUTPUT_INFO_T * pEarcOutputInfo);
extern SINT32 AUDIO_SetSpdifScms (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_SPDIF_SCMS_T spdifScms);
extern SINT32 AUDIO_SetArcScms (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_ARC_SCMS_T spdifScms);
extern SINT32 AUDIO_SetBalance (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_BALANCE_T * pBalanceConfig);
extern SINT32 AUDIO_SetBass (LX_AUD_MASTER_CONFIG_BASS_T * pBassConfig);
extern SINT32 AUDIO_SetTreble (LX_AUD_MASTER_CONFIG_TREBLE_T * pTrebleConfig);
extern SINT32 AUDIO_SetADCInputPort (UINT32 adcInputPort);
extern SINT32 AUDIO_SetAADSIFInputPort (LX_AUD_SIF_INPUT_T sifSource);
extern SINT32 AUDIO_SetSpeakerOutput (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_SPK_OUTPUT_T * pSpkOutputConfig);
extern SINT32 AUDIO_SetDacVolume (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_DAC_VOLUME_T * pDacVolumeConfig);
extern SINT32 AUDIO_SetDacMute (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_CONFIG_DAC_MUTE_T * pDacMuteConfig);
extern SINT32 AUDIO_EnableArcReceiver (AUD_MASTER_INFO_T * pMasterInfo, BOOLEAN bOnOff);
extern SINT32 AUDIO_EnableSoundBar (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_SOUNDBAR_T bOnOff);
extern SINT32 AUDIO_SetSoundBarParam (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_SOUNDBAR_PARAM_T * pSoundbarParam);
extern SINT32 AUDIO_SetSoundBarPower (AUD_MASTER_INFO_T * pMasterInfo, UINT32 bOnOff);
extern SINT32 AUDIO_SetSoundBarCmd (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_MASTER_SOUNDBAR_CMD_T * pSoundbarCmd);
extern SINT32 AUDIO_SetMainDecoderIndex (UINT32 mainDecoderIdx);
extern SINT32 AUDIO_GetMainDecoderIndex (UINT32 * pMainDecoderIdx);
extern SINT32 AUDIO_SetMainAudioIndex (UINT32 mainAudioIdx);
extern SINT32 AUDIO_GetMainAudioIndex (UINT32 * pMainAudioIdx);
extern SINT32 AUDIO_SetSpdifOnOff (AUD_MASTER_INFO_T * pMasterInfo, UINT32 bOnOff);
extern SINT32 AUDIO_SetSpdifCategoryCode (AUD_MASTER_INFO_T * pMasterInfo, UINT32 categoryCode);
extern SINT32 AUDIO_SetArcCategoryCode (AUD_MASTER_INFO_T * pMasterInfo, UINT32 categoryCode);
extern SINT32 AUDIO_SetSpeakerFreq (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_SAMPLING_FREQ_T samplingFreq);
extern SINT32 AUDIO_GetMasterDelay (AUD_MASTER_INFO_T * pMasterInfo, UINT32 allocDev,
    UINT32 * pDelay);
extern SINT32 AUDIO_GetIndexDelay (LX_AUD_GET_INDEX_DELAY_T * pGetIndexDelay);
extern SINT32 AUDIO_SetInputVolume (UINT32 index, UINT32 volume);
extern SINT32 AUDIO_SetInputMute (UINT32 index, UINT32 mute, LX_AUD_DEV_OUT_TYPE_T outType);
extern SINT32 AUDIO_SetInputDelay (UINT32 index, UINT32 delay, LX_AUD_DEV_OUT_TYPE_T outType);
extern UINT32 AUDIO_GetInputDelay (UINT32 index);
extern SINT32 AUDIO_SetSpdifFreq (AUD_MASTER_INFO_T * pMasterInfo,
    LX_AUD_SAMPLING_FREQ_T samplingFreq);
extern SINT32 _AUDIO_AllocMaster (AUD_MASTER_INFO_T * pMstInfo, AUD_DEV_INFO_T * alloc_dev);
extern SINT32 _AUDIO_MstSoundBarStatusCb (void *_param, int _paramLen, void *_cbParam);
extern SINT32 _AUDIO_MstSpdifDtoRateCb (void *_param, int _paramLen, void *_cbParam);
extern SINT32 _AUDIO_MstArcDtoRateCb (void *_param, int _paramLen, void *_cbParam);
extern SINT32 AUDIO_SetI2SNumber (AUD_MASTER_INFO_T * pMasterInfo, UINT32 number);
extern SINT32 AUDIO_SetIndexEaseVolume (UINT32 index, UINT32 volume, UINT32 duration,
    UINT32 easeType);
extern SINT32 _AUDIO_SeToneDetectCb (void *_param, SINT32 _paramLen, void *_cbParam);
extern SINT32 AUDIO_SetIecOutEncodedType (LX_AUD_MASTER_OUTPUT_T output,
    LX_AUD_MASTER_IEC_OUT_ENCODED_T iecOutEncodedType);
extern SINT32 _AUDIO_MixerUnderflowCb (void *_param, SINT32 _paramLen, void *_cbParam);
extern AUD_DAP_FN_INFO_T *AUDIO_GetDAPFnInfo (LX_AUD_MASTER_DAP_FN_T fnMode);
extern SINT32 AUDIO_SetDrcDownmixMode (void);
extern SINT32 AUDIO_SetDolbyOTTMode (LX_AUD_MASTER_DOLBY_OTT_MODE_T * setOTTMode);
extern SINT32 AUDIO_SetDolbyDRCCutBoostMode (LX_AUD_MASTER_DRC_CUT_BOOST_MODE_T * setDRCMode);

extern SINT32 AUDIO_SetEvent (LX_AUD_EVENT_TYPE_T * pEvent);
extern SINT32 AUDIO_GetEvent (LX_AUD_EVENT_TYPE_T * pEvent);
extern void AUDIO_GetAudioInfo (LX_AUD_GET_DECODED_INFO_T * pDecInfo);

extern SINT32 AUDIO_GetSEParam (LX_AUD_MASTER_SE_ID_T seID,
    LX_AUD_MASTER_PARAM_SE_FN_T * pSeFnParam);
extern SINT32 AUDIO_SetSEFunction (LX_AUD_MASTER_SE_ID_T seID,
    LX_AUD_MASTER_PARAM_SE_FN_T * pSeFnParam);
extern SINT32 AUDIO_GetSEFunction (LX_AUD_MASTER_PARAM_SE_FN_T * pSeFnParam);
extern int AUDIO_SetDAPFunction (enum LX_AUD_MASTER_DAP_PARAM paramIndex,
    enum LX_AUD_MASTER_DAP_FN fnMode, void *param, unsigned int size);
extern SINT32 AUDIO_GetDAPFunction (LX_AUD_MASTER_PARAM_DAP_FN_T * pDapFnParam);
extern SINT32 AUDIO_SetDAPVirtualizerMode (LX_AUD_MASTER_PARAM_DAP_VIRTUALIZER_MODE_T *
    pDapVirtualizerModeParam);
extern void AUDIO_SetLGSEMode (LX_AUD_MASTER_LGSE_MODE_T * pLgseMode);
extern SINT32 AUDIO_ConnectOutputIndex (AUD_DEV_INFO_T * connect_dev,
    LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T * pConnectOutput);
extern SINT32 AUDIO_DisconnectOutputIndex (AUD_DEV_INFO_T * connect_dev, UINT32 index,
    LX_AUD_MASTER_OUTPUT_T output);

extern LGSEFN_MODE_T _AUDIO_GetSeFnMode (LX_AUD_MASTER_SE_FN_T seFnMode);
static SINT32 AUDIO_GetVideoOutputInfo (LX_AUD_VIDEO_OUTPUT_STATUS_T * pVideoOutputInfo);

extern SINT32 AUDIO_ForceDisconnectOutputIndex (AUD_DEV_INFO_T * connect_dev, UINT32 index,
    LX_AUD_MASTER_OUTPUT_T output, BOOLEAN bForce);
extern SINT32 AUDIO_SetEarcOnOff (AUD_MASTER_INFO_T * pMasterInfo, BOOLEAN bOnOff);
extern SINT32 AUDIO_SetBypassFader (UINT32 bOnOFf);


/**
 * Set Dialog Enhancer Gain for AC4.
 * @see
*/
SINT32 AUDIO_SetDeGain (LX_AUD_SET_DE_GAIN_T * pSetDeGain)
{
    AUD_MASTER_INFO_T *pMasterInfo = NULL;

    KDRV_AUDIO_SetDecoderDeGain (pSetDeGain);

    pMasterInfo = &_gMasterInfo;
    pMasterInfo->deGain = pSetDeGain->deGain;

    AUD_KDRV_PRINT ("(DE Gain:%d)\n", pSetDeGain->deGain);

    return RET_OK;
}

/**
 * open handler for audio master device
 *
 */
SINT32 KDRV_AUDIO_OpenMaster (struct inode * inode, struct file * filp)
{
    UINT32 nMajor;
    UINT32 nMinor;

    struct cdev *pCdev;

    nMajor = imajor (inode);
    nMinor = iminor (inode);

    pCdev = inode->i_cdev;
    _gMasterDev = container_of (pCdev, AUD_DEVICE_T, cdev);
    filp->private_data = _gMasterDev;

    AUD_KDRV_PRINT ("Open Master device file (%d:%d)\n", nMajor, nMinor);

    return RET_OK;
}

/**
 * close handler for audio master device
 *
 */
SINT32 KDRV_AUDIO_CloseMaster (struct inode * inode, struct file * filp)
{
    _gMasterDev = (AUD_DEVICE_T *) filp->private_data;
    if (_gMasterDev == NULL)
    {
        AUD_KDRV_ERROR ("private_data is NULL\n");
        return RET_ERROR;
    }

    AUDIO_CloseMaster (_gMasterDev->alloc_dev);

    AUD_KDRV_PRINT ("Close Master device file\n");
    return 0;
}

static int save_fw_data (unsigned int dspnum, const void *data, int size, bool user)
{
    char mcu_name[8];
    int ret;

    snprintf (mcu_name, sizeof (mcu_name), "aud%d", dspnum);
    if (user)
        ret = fwload_backup_image2_user (mcu_name, "rom", data, size);
    else
        ret = fwload_backup_image2 (mcu_name, "rom", data, size);

    if (ret < 0)
    {
        mas_error ("fwload_backup(%s, \"rom\") failed. %d, %d\n", mcu_name, ret, size);
        return ret;
    }

    mas_info ("Download DSP%d is copied.\n", dspnum);

    wait_firmware &= ~(1 << dspnum);
    if (!wait_firmware)
        wake_up_interruptible_all (&firmware_loaded_wait);

    return ret;
}

static int load_fw (int dspnum, const char *name)
{
    const struct firmware *fw;
    int ret;

    mas_noti ("load firmware. %s for dsp%d\n", name, dspnum);
    ret = request_firmware (&fw, name, NULL);
    if (ret < 0)
    {
        mas_error ("request_firmware() failed. %d\n", ret);
        return ret;
    }

    ret = save_fw_data (dspnum, fw->data, fw->size, FALSE);
    release_firmware (fw);

    return ret;
}

/* returs
 * 0   : already loaded
 * 1   : load success
 * < 0 : load failed
 */
static int load_fws (void)
{
    int ret;

    if (!audio_auto_load_fw)
        return -1;

    if (!wait_firmware)
        return 0;

    ret = load_fw (0, "audio_dsp0.bin");
    if (ret < 0)
        return ret;
    ret = load_fw (1, "audio_dsp1.bin");
    if (ret < 0)
        return ret;

    gKdrvAudMS12Ver = LX_AUD_MS12_VERSION_V20;

    return 1;
}

AUD_DEV_INFO_T *AUDIO_OpenMaster (void)
{
    static BOOLEAN _gbMasterInit;
    AUD_DEV_INFO_T *alloc_dev;


    AUD_MAS_LOCK ();

    if (_gbMasterInit != TRUE)
    {
        int ret;

        /* wait firmware loading.. */
        mas_noti ("check firmware loaded..\n");
        ret = load_fws ();
        if (audio_auto_load_fw && ret < 0)
        {
            /* nobody else brings the files, waiting would block every program that plays sound */
            AUD_MAS_UNLOCK ();
            return ERR_PTR (ret);
        }

        ret = wait_event_interruptible (firmware_loaded_wait, !wait_firmware
            && gKdrvAudMS12Ver != LX_AUD_MS12_VERSION_NONE);
        if (ret < 0)
        {
            AUD_MAS_UNLOCK ();
            return ERR_PTR (ret);
        }

        //Initializes the audio module.
        mas_info ("initialize audio dsp..\n");
        ret = AUDIO_InitModule ();
        if (ret < 0)
        {
            AUD_MAS_UNLOCK ();
            mas_error ("cannot initialize audio block. %d\n", ret);
            return ERR_PTR (ret);
        }
        (void) AUDIO_RM_DevInfoInit ();
        AUDIO_InitMasterInfo ();

        alloc_dev = AUDIO_RM_AllocDev (LX_AUD_DEV_TYPE_MAS, DEFAULT_DEV_INDEX);
        if (!alloc_dev)
        {
            AUD_MAS_UNLOCK ();
            AUD_KDRV_ERROR ("AUDIO_AllocDev(%d) failed.\n", LX_AUD_DEV_TYPE_MAS);
            return ERR_PTR (-ENODEV);
        }

        _AUDIO_AllocMaster (&_gMasterInfo, alloc_dev);

        // create audio master monitor task
        if (audio_reset && _gpstAudioMonitorTask == NULL)
        {
            _gpstAudioMonitorTask = kthread_run (AUDIO_MonitorTask, NULL, "AUD-KDRV-TASK");

            if (_gpstAudioMonitorTask != NULL)
                AUD_KDRV_PRINT ("Monitor task is created\n");
            else
                AUD_KDRV_ERROR ("Monitor task creation ERR!!!\n");
        }

#ifndef _AUDIO_FPGA_TEST
        // register eARC Interrupt callback.
#ifdef INCLUDE_KDRV_HDMI20
        HDMI21_ISRUNIT_Rx_Set_RegisterEarcDmacIsrCallBack (KDRV_AUDIO_EarcDmacIrq);
#endif
#endif

        _gMasterInfo.ui32AllocDev = alloc_dev->dev;
        _gMasterInfo.alloc_dev = alloc_dev;

        _gbMasterInit = TRUE;
    }

    alloc_dev = _gMasterInfo.alloc_dev;

    _gMasterInfo.openCount++;

#ifdef KDRV_CONFIG_PM
    g_audio_open_done = TRUE;
#endif

    AUD_MAS_UNLOCK ();

    AUD_KDRV_PRINT ("openCount is %u\n", _gMasterInfo.openCount);

    return alloc_dev;
}

/**
 * Function for Close Master.
 * Close Master temporary.
 * @see
*/
SINT32 AUDIO_CloseMaster (AUD_DEV_INFO_T * alloc_dev)
{
    AUD_MAS_LOCK ();

    if (_gMasterInfo.openCount == 0)
    {
        mas_error ("not opened..\n");
        AUD_MAS_UNLOCK ();
        return RET_ERROR;
    }

    _gMasterInfo.openCount--;
    AUD_KDRV_PRINT ("openCount is %u\n", _gMasterInfo.openCount);

    if (_gMasterInfo.openCount > 0)
    {
        AUD_MAS_UNLOCK ();
        return RET_OK;
    }

#if 0
    AUDIO_DeallocMaster (alloc_dev);
    AUDIO_RM_FreeDev (alloc_dev);

    // release monitor task
    if (_gpstAudioMonitorTask != NULL)
    {
        kthread_stop (_gpstAudioMonitorTask);
        _gpstAudioMonitorTask = NULL;

        AUD_KDRV_PRINT ("Stop monitor task\n");
    }
#endif

    AUD_MAS_UNLOCK ();

    return RET_OK;
}


/**
 * ioctl handler for audio master device.
 *
 *
 * note: if you have some critial data, you should protect them using semaphore or spin lock.
 */
long KDRV_AUDIO_IoctlMaster (struct file *filp, unsigned int cmd, unsigned long arg)
{
    SINT32 retVal = 0;
    SINT32 err = 0;
    AUD_DEVICE_T *pDev;

    pDev = (AUD_DEVICE_T *) filp->private_data;

    /*
     * check if IOCTL command is valid or not.
     * - if magic value doesn't match, return error (-ENOTTY)
     * - if command is out of range, return error (-ENOTTY)
     *
     * note) -ENOTTY means "Inappropriate ioctl for device.
     */
    if (_IOC_TYPE (cmd) != AUD_MASTER_IOC_MAGIC)
    {
        DBG_PRINT_WARNING ("invalid magic. magic=0x%02X, cmd=%08X\n", _IOC_TYPE (cmd), cmd);
        return -ENOTTY;
    }
    if (_IOC_NR (cmd) > AUD_MASTER_IOC_MAXNR)
    {
        DBG_PRINT_WARNING ("out of ioctl command. cmd_idx=%d, cmd=%08X\n", _IOC_NR (cmd), cmd);
        return -ENOTTY;
    }

    /*
     * check if user memory is valid or not.
     * if memory can't be accessed from kernel, return error (-EFAULT)
     */
    if (_IOC_DIR (cmd) & _IOC_READ)
        err = !access_ok (VERIFY_WRITE, (void __user *) arg, _IOC_SIZE (cmd));
    else if (_IOC_DIR (cmd) & _IOC_WRITE)
        err = !access_ok (VERIFY_READ, (void __user *) arg, _IOC_SIZE (cmd));
    if (err)
    {
        DBG_PRINT_WARNING
            ("memory access error. cmd_idx=%d, rw=%c%c, memptr=%p\n",
            _IOC_NR (cmd), (_IOC_DIR (cmd) & _IOC_READ) ? 'r' : '-',
            (_IOC_DIR (cmd) & _IOC_WRITE) ? 'w' : '-', (void *) arg);
        return -EFAULT;
    }

    AUD_KDRV_TRACE ("cmd = %08X (cmd_idx=%d)\n", cmd, _IOC_NR (cmd));

    switch (cmd)
    {
        case AUD_MASTER_IOW_SET_VOLUME:
        {
            LX_AUD_MASTER_CONFIG_VOLUME_T volumeConfig;

            if (copy_from_user (&volumeConfig, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_CONFIG_VOLUME_T)))
                return RET_ERROR;

            retVal = AUDIO_SetVolume (&_gMasterInfo, &volumeConfig);
            break;
        }

        case AUD_MASTER_IOW_SET_DAC_VOLUME:
        {
            LX_AUD_MASTER_CONFIG_DAC_VOLUME_T dacVolumeConfig;

            if (copy_from_user (&dacVolumeConfig, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_CONFIG_DAC_VOLUME_T)))
                return RET_ERROR;

            retVal = AUDIO_SetDacVolume (&_gMasterInfo, &dacVolumeConfig);
            break;
        }

        case AUD_MASTER_IOW_SET_MUTE:
        {
            LX_AUD_MASTER_CONFIG_MUTE_T muteConfig;

            if (copy_from_user (&muteConfig, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_CONFIG_MUTE_T)))
                return RET_ERROR;

            retVal = AUDIO_SetMute (&_gMasterInfo, &muteConfig);
            break;
        }

        case AUD_MASTER_IOW_SET_DAC_MUTE:
        {
            LX_AUD_MASTER_CONFIG_DAC_MUTE_T dacMuteConfig;

            if (copy_from_user (&dacMuteConfig, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_CONFIG_DAC_MUTE_T)))
                return RET_ERROR;

            retVal = AUDIO_SetDacMute (&_gMasterInfo, &dacMuteConfig);
            break;
        }

        case AUD_MASTER_IOW_SET_DELAY:
        {
            LX_AUD_MASTER_CONFIG_DELAY_T delayConfig;

            if (copy_from_user (&delayConfig, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_CONFIG_DELAY_T)))
                return RET_ERROR;

            retVal = AUDIO_SetDelay (&_gMasterInfo, &delayConfig);
            break;
        }

        case AUD_MASTER_IOWR_GET_OUTPUT_DELAY:
        {
            LX_AUD_MASTER_CONFIG_OUTPUT_DELAY_T delayConfig;

            if (copy_from_user (&delayConfig, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_CONFIG_OUTPUT_DELAY_T)))
                return RET_ERROR;

            retVal = AUDIO_GetOutputDelay (&_gMasterInfo, &delayConfig);

            if (copy_to_user ((void *) arg, (void *) &delayConfig,
                    sizeof (LX_AUD_MASTER_CONFIG_OUTPUT_DELAY_T)))
                return RET_ERROR;
            break;
        }

        case AUD_MASTER_IOW_SET_OUTPUT_DELAY:
        {
            LX_AUD_MASTER_CONFIG_OUTPUT_DELAY_T delayConfig;

            if (copy_from_user (&delayConfig, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_CONFIG_OUTPUT_DELAY_T)))
                return RET_ERROR;

            retVal = AUDIO_SetOutputDelay (&_gMasterInfo, &delayConfig);
            break;
        }

        case AUD_MASTER_IOW_SET_OUT_MODE:
        {
            LX_AUD_MASTER_CONFIG_OUT_MODE_T outModeConfig;

            if (copy_from_user (&outModeConfig, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_CONFIG_OUT_MODE_T)))
                return RET_ERROR;

            retVal = AUDIO_SetOutMode (&_gMasterInfo, &outModeConfig);
            break;
        }

        case AUD_MASTER_IOW_SET_SPK_OUTPUT:
        {
            LX_AUD_MASTER_CONFIG_SPK_OUTPUT_T spkOutputConfig;

            if (copy_from_user (&spkOutputConfig, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_CONFIG_SPK_OUTPUT_T)))
                return RET_ERROR;

            retVal = AUDIO_SetSpeakerOutput (&_gMasterInfo, &spkOutputConfig);
            break;
        }

        case AUD_MASTER_IOW_SET_SPDIF_OUTPUT:
        {
            LX_AUD_MASTER_CONFIG_SPDIF_OUTPUT_T spdifOutputConfig;

            if (copy_from_user (&spdifOutputConfig, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_CONFIG_SPDIF_OUTPUT_T)))
                return RET_ERROR;

            retVal = AUDIO_SetSpdifOutput (&spdifOutputConfig);
            break;
        }

        case AUD_MASTER_IOW_SET_IEC_OUTPUT:
        {
            LX_AUD_MASTER_CONFIG_IEC_OUTPUT_T iecOutputConfig;

            if (copy_from_user (&iecOutputConfig, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_CONFIG_IEC_OUTPUT_T)))
                return RET_ERROR;

            retVal = AUDIO_SetIecOutput (&iecOutputConfig);
            break;
        }

        case AUD_MASTER_IOR_GET_SPDIF_OUTPUT:
        {
            LX_AUD_MASTER_CONFIG_SPDIF_OUTPUT_T spdifOutputConfig;

            retVal = AUDIO_GetSpdifOutput (&spdifOutputConfig);

            if (copy_to_user ((void *) arg, (void *) &spdifOutputConfig,
                    sizeof (LX_AUD_MASTER_CONFIG_SPDIF_OUTPUT_T)))
                return RET_ERROR;
            break;
        }

        case AUD_MASTER_IOWR_GET_IEC_OUTPUT:
        {
            LX_AUD_MASTER_CONFIG_IEC_OUTPUT_T iecOutputConfig;

            if (copy_from_user (&iecOutputConfig, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_CONFIG_IEC_OUTPUT_T)))
                return RET_ERROR;

            retVal = AUDIO_GetIecOutput (&iecOutputConfig);

            if (copy_to_user ((void *) arg, (void *) &iecOutputConfig,
                    sizeof (LX_AUD_MASTER_CONFIG_IEC_OUTPUT_T)))
                return RET_ERROR;
            break;
        }

        case AUD_MASTER_IOW_SET_OUTPUT_CONNECT_CONFIG:
        {
            LX_AUD_MASTER_OUTPUT_CONNECT_CONFIG_T outputConnectConfig;

            if (copy_from_user (&outputConnectConfig, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_OUTPUT_CONNECT_CONFIG_T)))
                return RET_ERROR;

            retVal = AUDIO_SetOutputConnectConfig (&outputConnectConfig);
            break;
        }

        case AUD_MASTER_IOWR_GET_OUTPUT_CONNECT_CONFIG:
        {
            LX_AUD_MASTER_OUTPUT_CONNECT_CONFIG_T outputConnectConfig;

            if (copy_from_user (&outputConnectConfig, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_OUTPUT_CONNECT_CONFIG_T)))
                return RET_ERROR;

            retVal = AUDIO_GetOutputConnectConfig (&outputConnectConfig);

            if (copy_to_user ((void *) arg, (void *) &outputConnectConfig,
                    sizeof (LX_AUD_MASTER_OUTPUT_CONNECT_CONFIG_T)))
                return RET_ERROR;
            break;
        }

        case AUD_MASTER_IOR_GET_EARC_OUTPUT_INFO:
        {
            LX_AUD_MASTER_EARC_OUTPUT_INFO_T earcOutputInfo;

            retVal = AUDIO_GetEarcOutputInfo (&earcOutputInfo);

            if (copy_to_user ((void *) arg, (void *) &earcOutputInfo,
                    sizeof (LX_AUD_MASTER_EARC_OUTPUT_INFO_T)))
                return -EFAULT;
            break;
        }

        case AUD_MASTER_IOW_SET_SPDIF_SCMS:
        {
            LX_AUD_MASTER_CONFIG_SPDIF_SCMS_T spdifScmsConfig;

            if (copy_from_user (&spdifScmsConfig, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_CONFIG_SPDIF_SCMS_T)))
                return RET_ERROR;

            retVal = AUDIO_SetSpdifScms (&_gMasterInfo, spdifScmsConfig.spdifScms);
            break;
        }

        case AUD_MASTER_IOW_SET_SPDIF_ONOFF:
        {
            UINT32 setSpdifOnOff;

            if (copy_from_user (&setSpdifOnOff, (void __user *) arg, sizeof (UINT32)))
                return RET_ERROR;

            retVal = AUDIO_SetSpdifOnOff (&_gMasterInfo, setSpdifOnOff);
            break;
        }

        case AUD_MASTER_IOW_SET_SPDIF_CATEGORY_CODE:
        {
            UINT32 categoryCode;

            if (copy_from_user (&categoryCode, (void __user *) arg, sizeof (UINT32)))
                return RET_ERROR;

            retVal = AUDIO_SetSpdifCategoryCode (&_gMasterInfo, categoryCode);
            break;
        }

        case AUD_MASTER_IOW_SET_ARC_SCMS:
        {
            LX_AUD_MASTER_CONFIG_ARC_SCMS_T arcScmsConfig;

            if (copy_from_user (&arcScmsConfig, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_CONFIG_ARC_SCMS_T)))
                return RET_ERROR;

            retVal = AUDIO_SetArcScms (&_gMasterInfo, arcScmsConfig.arcScms);
            break;
        }

        case AUD_MASTER_IOW_SET_ARC_CATEGORY_CODE:
        {
            UINT32 categoryCode;

            if (copy_from_user (&categoryCode, (void __user *) arg, sizeof (UINT32)))
                return RET_ERROR;

            retVal = AUDIO_SetArcCategoryCode (&_gMasterInfo, categoryCode);
            break;
        }

        case AUD_MASTER_IOW_SET_ARC_ONOFF:
        {
            UINT32 setARCOnOff;

            if (copy_from_user (&setARCOnOff, (void __user *) arg, sizeof (UINT32)))
                return RET_ERROR;

            retVal = AUDIO_EnableArcReceiver (&_gMasterInfo, setARCOnOff);

            AUD_KDRV_NOTI ("ARC_ONOFF : %s\n", (setARCOnOff == ON) ? "ON" : "OFF");
            break;
        }

        case AUD_MASTER_IOR_GET_CONFIG:
        {
            LX_AUD_MASTER_GET_CONFIG_T getConfig;
            AUD_DEV_INFO_T *pEncDevInfo = NULL;
            getConfig.ms12Ver = gKdrvAudMS12Ver;
            getConfig.arcOnOff = _gMasterInfo.arcOnOff;

            pEncDevInfo = AUDIO_RM_GetDevInfo (LX_AUD_DEV_ENC0);
            if (pEncDevInfo)
                getConfig.isOpenEncoder = TRUE;
            else
            {
                pEncDevInfo = AUDIO_RM_GetDevInfo (LX_AUD_DEV_ENC1);
                if (pEncDevInfo)
                    getConfig.isOpenEncoder = TRUE;
                else
                    getConfig.isOpenEncoder = FALSE;
            }

            getConfig.isNewModule = gbUseNewModule;

            if (copy_to_user ((void *) arg, (void *) &getConfig,
                    sizeof (LX_AUD_MASTER_GET_CONFIG_T)))
                return RET_ERROR;
            break;
        }

        case AUD_MASTER_IOR_GET_ARC_OUTPUT_INFO:
        {
            LX_AUD_MASTER_ARC_OUTPUT_INFO_T getArcOutputInfo;

            if (_gMasterInfo.arcOutputFormat == LX_AUD_MASTER_IEC_OUT_PCM)
            {
                getArcOutputInfo.codecType = LX_AUD_CODEC_PCM;
                getArcOutputInfo.ui32AudioClock = LX_AUD_SAMPLING_FREQ_48_KHZ;
                getArcOutputInfo.ui32ChannelNum = 2;
                getArcOutputInfo.isAtmos = FALSE;
            }
            else
            {
                getArcOutputInfo.codecType = gArcOutputCodecType;
                getArcOutputInfo.ui32AudioClock = _gMasterInfo.arcSamplingFreq;
                if (_gMainAudioIndex < DEV_REN_NUM_DEC_IN)
                {
                    if (gbIsOTTEnabled == TRUE || gbIsATMOSLockingEnable == TRUE)
                        getArcOutputInfo.ui32ChannelNum = 6;
                    else if (_gAudPcmRenderingInfo[_gMainAudioIndex].bIsATMOS == TRUE)
                        getArcOutputInfo.ui32ChannelNum = 6;
                    else
                        getArcOutputInfo.ui32ChannelNum =
                            _gAudPcmRenderingInfo[_gMainAudioIndex].decInputChannel;

                    if (gbIsATMOSLockingEnable == TRUE)
                        getArcOutputInfo.isAtmos = TRUE;
                    else
                        getArcOutputInfo.isAtmos = _gAudPcmRenderingInfo[_gMainAudioIndex].bIsATMOS;
                }
                else
                {
                    getArcOutputInfo.ui32ChannelNum = 2;
                    getArcOutputInfo.isAtmos = FALSE;
                }

            }
            if (copy_to_user ((void *) arg, (void *) &getArcOutputInfo,
                    sizeof (LX_AUD_MASTER_ARC_OUTPUT_INFO_T)))
                return RET_ERROR;
            break;
        }

        case AUD_MASTER_IOW_SET_BALANCE:
        {
            LX_AUD_MASTER_CONFIG_BALANCE_T balancesConfig;

            if (copy_from_user (&balancesConfig, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_CONFIG_BALANCE_T)))
                return RET_ERROR;

            retVal = AUDIO_SetBalance (&_gMasterInfo, &balancesConfig);
            break;
        }

        case AUD_MASTER_IOW_SET_BASS:
        {
            LX_AUD_MASTER_CONFIG_BASS_T bassConfig;

            if (copy_from_user (&bassConfig, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_CONFIG_BASS_T)))
                return RET_ERROR;

            retVal = AUDIO_SetBass (&bassConfig);
            break;
        }

        case AUD_MASTER_IOW_SET_TREBLE:
        {
            LX_AUD_MASTER_CONFIG_TREBLE_T trebleConfig;

            if (copy_from_user (&trebleConfig, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_CONFIG_TREBLE_T)))
                return RET_ERROR;

            retVal = AUDIO_SetTreble (&trebleConfig);
            break;
        }

        case AUD_MASTER_IOW_SET_ADC_INPUT_PORT:
        {
            UINT32 adcInputPort;

            if (copy_from_user (&adcInputPort, (void __user *) arg, sizeof (UINT32)))
                return RET_ERROR;

            retVal = AUDIO_SetADCInputPort (adcInputPort);
            break;
        }

        case AUD_MASTER_IOW_SET_MIXER_VOLUME:
        {
            LX_AUD_MASTER_CONFIG_MIXER_VOLUME_T mixerVolumeConfig;

            if (copy_from_user (&mixerVolumeConfig, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_CONFIG_MIXER_VOLUME_T)))
                return RET_ERROR;

            retVal = AUDIO_SetMixerVolume (&mixerVolumeConfig);
            break;
        }

        case AUD_MASTER_IOW_SET_MIXER_MUTE:
        {
            LX_AUD_MASTER_CONFIG_MIXER_MUTE_T mixerMuteConfig;

            if (copy_from_user (&mixerMuteConfig, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_CONFIG_MIXER_MUTE_T)))
                return RET_ERROR;
            retVal = AUDIO_SetMixerMute (&mixerMuteConfig);
            break;
        }

        case AUD_MASTER_IOW_SET_SE_FN:
        {
            LX_AUD_MASTER_PARAM_SE_FN_T seFnParam;

            if (copy_from_user (&seFnParam, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_PARAM_SE_FN_T)))
                return RET_ERROR;
            retVal = AUDIO_SetSEFunction (LX_AUD_MASTER_SE_ID_0, &seFnParam);
            break;
        }

        case AUD_MASTER_IOWR_GET_SE_FN:
        {
            LX_AUD_MASTER_PARAM_SE_FN_T seFnParam;

            if (copy_from_user (&seFnParam, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_PARAM_SE_FN_T)))
                return RET_ERROR;

            retVal = AUDIO_GetSEFunction (&seFnParam);

            if (copy_to_user ((void *) arg, (void *) &seFnParam,
                    sizeof (LX_AUD_MASTER_PARAM_SE_FN_T)))
                return RET_ERROR;
            break;
        }

        case AUD_MASTER_IOWR_GET_SE_PARAM:
        {
            LX_AUD_MASTER_PARAM_SE_FN_T seFnParam;

            if (copy_from_user (&seFnParam, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_PARAM_SE_FN_T)))
                return RET_ERROR;

            retVal = AUDIO_GetSEParam (LX_AUD_MASTER_SE_ID_0, &seFnParam);

            if (copy_to_user ((void *) arg, (void *) &seFnParam,
                    sizeof (LX_AUD_MASTER_PARAM_SE_FN_T)))
                return RET_ERROR;
            break;
        }

        case AUD_MASTER_IOW_SET_SE_PARAM_INDEX:
        {
            LX_AUD_MASTER_SE_PARAM_T seParamIndex;

            if (copy_from_user (&seParamIndex, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_SE_PARAM_T)))
                return RET_ERROR;

            retVal = AUDIO_SetSeParamIndex (LX_AUD_MASTER_SE_ID_0, seParamIndex);
            break;
        }

        case AUD_MASTER_IOW_SET_SE_DOWNMIX:
        {
            BOOLEAN bSetSeDownmix;

            if (copy_from_user (&bSetSeDownmix, (void __user *) arg, sizeof (BOOLEAN)))
                return RET_ERROR;

            KDRV_AUDIO_SetSeDownmix (bSetSeDownmix);

            break;
        }

        case AUD_MASTER_IOW_SET_DAP_FN:
        {
            LX_AUD_MASTER_PARAM_DAP_FN_T dapFnParam;

            if (copy_from_user (&dapFnParam, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_PARAM_DAP_FN_T)))
                return RET_ERROR;
            retVal =
                AUDIO_SetDAPFunction (0, dapFnParam.fnMode, dapFnParam.pParam,
                dapFnParam.ui32SizeOfParam);
            break;
        }

        case AUD_MASTER_IOWR_GET_DAP_FN:
        {
            LX_AUD_MASTER_PARAM_DAP_FN_T dapFnParam;

            if (copy_from_user (&dapFnParam, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_PARAM_DAP_FN_T)))
                return RET_ERROR;
            retVal = AUDIO_GetDAPFunction (&dapFnParam);
            if (copy_to_user ((void __user *) arg, &dapFnParam,
                    sizeof (LX_AUD_MASTER_PARAM_DAP_FN_T)))
                return RET_ERROR;
            break;
        }

        case AUD_MASTER_IOW_SET_DAP_VIRTUALIZER_MODE:
        {
            LX_AUD_MASTER_PARAM_DAP_VIRTUALIZER_MODE_T dapVirtualizerModeParam;

            if (copy_from_user (&dapVirtualizerModeParam, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_PARAM_DAP_VIRTUALIZER_MODE_T)))
                return RET_ERROR;
            retVal = AUDIO_SetDAPVirtualizerMode (&dapVirtualizerModeParam);
            break;
        }

        case AUD_MASTER_IOR_GET_DAP_VIRTUALIZER_MODE:
        {
            if (copy_to_user ((void __user *) arg, &gDapVirtualizerMode,
                    sizeof (LX_AUD_MASTER_PARAM_DAP_VIRTUALIZER_MODE_T)))
                return RET_ERROR;
            break;
        }

        case AUD_MASTER_IOW_SET_AUDIO_PROCESSING_STATUS:
        {
            if (copy_from_user (&_gAudioProcessingStatus, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_AUDIO_PROCESSING_STATUS_T)))
                return RET_ERROR;
            break;
        }

        case AUD_MASTER_IOR_GET_AUDIO_PROCESSING_STATUS:
        {
            if (copy_to_user ((void __user *) arg, &_gAudioProcessingStatus,
                    sizeof (LX_AUD_MASTER_AUDIO_PROCESSING_STATUS_T)))
                return RET_ERROR;
            break;
        }

        case AUD_MASTER_IOW_ENABLE_SOUNDBAR:
        {
            LX_AUD_MASTER_SOUNDBAR_T enableSoundBar;

            if (copy_from_user (&enableSoundBar, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_SOUNDBAR_T)))
                return RET_ERROR;

            retVal = AUDIO_EnableSoundBar (&_gMasterInfo, enableSoundBar);
            break;
        }

        case AUD_MASTER_IOW_SET_SOUNDBAR_PARAM:
        {
            LX_AUD_MASTER_SOUNDBAR_PARAM_T soundBarParam;

            if (copy_from_user (&soundBarParam, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_SOUNDBAR_PARAM_T)))
                return RET_ERROR;

            retVal = AUDIO_SetSoundBarParam (&_gMasterInfo, &soundBarParam);
            break;
        }

        case AUD_MASTER_IOR_GET_SOUNDBAR_STATUS:
        {
            LX_AUD_MASTER_SOUNDBAR_STATUS_T soundBarStatus;

            retVal = AUDIO_GetSoundBarStatus (&soundBarStatus);

            if (copy_to_user ((void *) arg, (void *) &soundBarStatus,
                    sizeof (LX_AUD_MASTER_SOUNDBAR_STATUS_T)))
                return RET_ERROR;
            break;
        }

        case AUD_MASTER_IOW_SET_SOUNDBAR_POWER:
        {
            UINT32 setSoundBarPower;

            if (copy_from_user (&setSoundBarPower, (void __user *) arg, sizeof (UINT32)))
                return RET_ERROR;

            retVal = AUDIO_SetSoundBarPower (&_gMasterInfo, setSoundBarPower);
            break;
        }

        case AUD_MASTER_IOW_SET_SOUNDBAR_CMD:
        {
            LX_AUD_MASTER_SOUNDBAR_CMD_T setSoundBarCmd;

            if (copy_from_user (&setSoundBarCmd, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_SOUNDBAR_CMD_T)))
                return RET_ERROR;

            retVal = AUDIO_SetSoundBarCmd (&_gMasterInfo, &setSoundBarCmd);
            break;
        }

        case AUD_MASTER_IOW_SET_MAIN_DECODER:  /* not used */
        {
            UINT32 mainDecoderIdx;

            if (copy_from_user (&mainDecoderIdx, (void __user *) arg, sizeof (UINT32)))
                return RET_ERROR;

            retVal = AUDIO_SetMainDecoderIndex (mainDecoderIdx);
            break;
        }

        case AUD_MASTER_IOR_GET_MAIN_DECODER:
        {
            UINT32 mainDecoderIdx;

            retVal = AUDIO_GetMainDecoderIndex (&mainDecoderIdx);

            if (copy_to_user ((void *) arg, (void *) &mainDecoderIdx, sizeof (UINT32)))
                return RET_ERROR;
            break;
        }

        case AUD_MASTER_IOW_SET_MAIN_OUTPUT:
        {
            UINT32 mainAudioIdx;

            if (copy_from_user (&mainAudioIdx, (void __user *) arg, sizeof (UINT32)))
                return RET_ERROR;

            retVal = AUDIO_SetMainAudioIndex (mainAudioIdx);
            break;
        }

        case AUD_MASTER_IOR_GET_MAIN_OUTPUT:
        {
            UINT32 mainAudioIdx;

            retVal = AUDIO_GetMainAudioIndex (&mainAudioIdx);

            if (copy_to_user ((void *) arg, (void *) &mainAudioIdx, sizeof (UINT32)))
                return RET_ERROR;
            break;
        }


        case AUD_MASTER_IOW_SET_EVENT:
        {
            LX_AUD_EVENT_TYPE_T event;

            if (copy_from_user (&event, (void __user *) arg, sizeof (LX_AUD_EVENT_TYPE_T)))
                return RET_ERROR;

            retVal = AUDIO_SetEvent (&event);
            break;
        }

        case AUD_MASTER_IORW_GET_EVENT:
        {
            LX_AUD_EVENT_TYPE_T event;

            if (copy_from_user (&event, (void __user *) arg, sizeof (LX_AUD_EVENT_TYPE_T)))
                return RET_ERROR;

            retVal = AUDIO_GetEvent (&event);

            if (copy_to_user ((void *) arg, (void *) &event, sizeof (LX_AUD_EVENT_TYPE_T)))
                return RET_ERROR;
            break;
        }

        case AUD_MASTER_IOW_SET_I2S_NUM:
        {
            UINT32 i2sNum;

            if (copy_from_user (&i2sNum, (void __user *) arg, sizeof (UINT32)))
                return RET_ERROR;

            retVal = AUDIO_SetI2SNumber (&_gMasterInfo, i2sNum);
            break;
        }

        case AUD_MASTER_IOR_GET_GSTC:
        {
            UINT64 gstc = 0;

            /* Read a audio gstc reg. */
            gstc = (UINT64) AUDIO_ReadReg (LX_AUD_REG_GSTC_LOW);

            if (copy_to_user ((void *) arg, (void *) &gstc, sizeof (UINT64)))
                return RET_ERROR;
            break;
        }


        case AUD_MASTER_IO_RESET_AAD_MODULE:
        {
            retVal = AUDIO_ResetAADModule ();
            break;
        }

        case AUD_MASTER_IO_SET_AAD_SIF_INPUT:
        {
            break;
        }

        case AUD_IOW_CUSTOM_IMC:
        {
            LX_AUD_CUSTOM_IMC_T customImc;

            if (copy_from_user (&customImc, (void __user *) arg, sizeof (LX_AUD_CUSTOM_IMC_T)))
                return RET_ERROR;

            (void) KDRV_AUDIO_CustomImc (&customImc);

            if (copy_to_user ((void *) arg, (void *) &customImc, sizeof (LX_AUD_CUSTOM_IMC_T)))
                return RET_ERROR;
            break;
        }

        case AUD_IOWR_READ_AND_WRITE_REG:
        {
            LX_AUD_REG_INFO_T regInfo;

            memset (&regInfo, 0x0, sizeof (LX_AUD_REG_INFO_T));

            if (copy_from_user (&regInfo, (void __user *) arg, sizeof (LX_AUD_REG_INFO_T)))
                return RET_ERROR;

            (void) AUDIO_ReadAndWriteReg (&regInfo);

            if (copy_to_user ((void *) arg, (void *) &regInfo, sizeof (LX_AUD_REG_INFO_T)))
                return RET_ERROR;
            break;
        }

        case AUD_IOW_DEBUG_PRINT_CTRL:
        {
            LX_AUD_DEBUG_CTRL_T debugCtrl;

            memset (&debugCtrl, 0x0, sizeof (LX_AUD_DEBUG_CTRL_T));

            if (copy_from_user (&debugCtrl, (void __user *) arg, sizeof (LX_AUD_DEBUG_CTRL_T)))
                return RET_ERROR;


            if ((debugCtrl.printType >= NUM_OF_AUD_PRINT_TYPE)
                || (debugCtrl.printColor >= NUM_OF_AUD_PRINT_COLOR))
            {
                AUD_KDRV_ERROR ("Check Argument\n");
                return RET_ERROR;
            }

            if (debugCtrl.printColor == DBG_COLOR_NONE)
            {
                OS_DEBUG_DisableModuleByIndex (g_AudDebugFd, debugCtrl.printType);
                AUD_KDRV_ERROR ("AUD_PRINT_TYPE[%s] is disabled.\n",
                    ui8AudPrintType[debugCtrl.printType]);
            }
            else
            {
                OS_DEBUG_EnableModuleByIndex (g_AudDebugFd, debugCtrl.printType,
                    debugCtrl.printColor);
                AUD_KDRV_ERROR ("AUD_PRINT_TYPE[%s] is enabled Color is [%s].\n",
                    ui8AudPrintType[debugCtrl.printType],
                    ui8AudPrintColor[debugCtrl.printColor - 1]);
            }

            return RET_OK;
            break;
        }

            /* Download DSP Image for test */
        case AUD_MASTER_DOWNLOAD_DSP0:
        case AUD_MASTER_DOWNLOAD_DSP1:
        {
            int dspnum;

            dspnum = 0;
            if (cmd == AUD_MASTER_DOWNLOAD_DSP1)
                dspnum = 1;

            mas_info ("IOCTL Download DSP%d Image!!!\n", dspnum);

            retVal = AUDIO_LoadDSPCodec (dspnum);
            if (retVal >= 0)
                wait_firmware &= ~(1 << dspnum);
            if (!wait_firmware)
                wake_up_interruptible_all (&firmware_loaded_wait);
            break;
        }

        case AUD_MASTER_WAIT_FIRMWARE_LOAD:
            retVal = wait_event_interruptible (firmware_loaded_wait, !wait_firmware
                && gKdrvAudMS12Ver != LX_AUD_MS12_VERSION_NONE);
            break;

        case AUD_MASTER_DOWNLOAD_DSP:
        {
            LX_AUD_DOWNLOAD_DSP_T downloadDSP;

            AUD_KDRV_TRACE ("IOCTL Download DSP Image!!!\n");

            if (copy_from_user (&downloadDSP, (void __user *) arg, sizeof (LX_AUD_DOWNLOAD_DSP_T)))
                return -EINVAL;

            retVal = save_fw_data (downloadDSP.dsp, downloadDSP.data, downloadDSP.size, TRUE);
            break;
        }

        case AUD_IO_DEBUG_ALLOC_INFO:
        {
            AUDIO_UpdateConnectionInfo ();
            break;
        }

        case AUD_IO_DEBUG_DEV_INFO:
        {
            AUDIO_ShowDevManInfo ();
            break;
        }

        case AUD_IOWR_DEBUG_GET_MOD_INFO:
        {
            LX_AUD_DEBUG_MOD_INFO_T modInfo;

            memset (&modInfo, 0x0, sizeof (LX_AUD_DEBUG_MOD_INFO_T));

            if (copy_from_user (&modInfo, (void __user *) arg, sizeof (LX_AUD_DEBUG_MOD_INFO_T)))
                return RET_ERROR;

            (void) KDRV_AUDIO_GetModIdFromStr (&modInfo);

            if (copy_to_user ((void *) arg, (void *) &modInfo, sizeof (LX_AUD_DEBUG_MOD_INFO_T)))
                return RET_ERROR;
            break;
        }

        case AUD_MASTER_IOR_GET_KDRV_HANDLE:
        {
            AUD_DEV_INFO_T *alloc_dev;

            mas_debug ("[AUD_REN_IOW_GET_KDRV_HANDLE] Called\n");

            alloc_dev = AUDIO_OpenMaster ();
            if (IS_ERR (alloc_dev))
            {
                mas_error ("cannot open master. %ld\n", PTR_ERR (alloc_dev));
                return PTR_ERR (alloc_dev);
            }

            _gMasterDev->alloc_dev = alloc_dev;

            if (copy_to_user ((void *) arg, (void *) &(pDev->alloc_dev->dev), sizeof (UINT32)))
                return RET_ERROR;
            break;
        }

        case AUD_MASTER_IOW_SET_MS12_VERSION:
        {
            LX_AUD_MS12_VERSION_T ms12Ver = LX_AUD_MS12_VERSION_NONE;

            if (copy_from_user (&ms12Ver, (void __user *) arg, sizeof (LX_AUD_MS12_VERSION_T)))
                return RET_ERROR;

            if (ms12Ver == LX_AUD_MS12_VERSION_NONE || ms12Ver >= LX_AUD_MS12_VERSION_MAX)
                return RET_ERROR;
            else
            {
                gKdrvAudMS12Ver = ms12Ver;
                if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20)
                    g_AudDDPEncoderInChannel = 8;
                else            // if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V13)
                    g_AudDDPEncoderInChannel = 6;
            }
            AUD_KDRV_NOTI ("MS12 Version : %s\n",
                (ms12Ver == LX_AUD_MS12_VERSION_V13) ? "V13" : "V20");

            if (!wait_firmware)
                wake_up_interruptible_all (&firmware_loaded_wait);
            break;
        }

        case AUD_MASTER_IOW_SET_MS12_CERTI:
        {
            BOOLEAN ms12Certi = FALSE;

            if (copy_from_user (&ms12Certi, (void __user *) arg, sizeof (BOOLEAN)))
                return RET_ERROR;

            gKdrvMS12Certi = ms12Certi;
            AUD_KDRV_NOTI ("MS12 Certi : %s\n", (ms12Certi == TRUE) ? "TRUE" : "FALSE");

            break;
        }

        case AUD_MASTER_IOW_SET_LGSE_MODE:
        {
            LX_AUD_MASTER_LGSE_MODE_T lgseMode = { };

            mas_debug ("[AUD_MASTER_IOW_SET_LGSE_MODE] Called\n");

            if (copy_from_user (&lgseMode, (void __user *) arg, sizeof (LX_AUD_MASTER_LGSE_MODE_T)))
                return -EFAULT;

            AUDIO_SetLGSEMode (&lgseMode);
            break;
        }

        case AUD_MASTER_IOW_CONNECT_OUTPUT:
        {
            LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T connect;
            AUD_DEV_INFO_T *connect_dev;

            mas_debug ("[AUD_MASTER_IOW_CONNECT_OUTPUT] Called\n");

            if (copy_from_user (&connect, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T)))
                return RET_ERROR;

            connect_dev = AUDIO_RM_GetDevInfo (connect.ui32KdrHandler);
            if (!connect_dev)
            {
                mas_error ("unknown dev. %x\n", connect.ui32KdrHandler);
                return RET_ERROR;
            }

            retVal = AUDIO_ConnectOutputIndex (connect_dev, &connect);
            break;
        }

        case AUD_MASTER_IOW_DISCONNECT_OUTPUT:
        {
            // NOT USED
            break;
        }

        case AUD_IOR_GET_FW_DEBUG_PRINT_INFO:
        {
            LX_AUD_FW_DEBUG_INFO_T debug_info;

            if (KDRV_AUDIO_GetFwDebugInfo (&debug_info) < 0)
                return RET_ERROR;

            if (copy_to_user ((void *) arg, (void *) &debug_info, sizeof (LX_AUD_FW_DEBUG_INFO_T)))
                return RET_ERROR;
            break;
        }

        case AUD_IOW_SET_FW_DEBUG_MASK:
        {
            UINT32 debug_mask;

            if (copy_from_user (&debug_mask, (void __user *) arg, sizeof (UINT32)))
                return RET_ERROR;

            KDRV_AUDIO_SetFwDebugMask (debug_mask);
            break;
        }

        case AUD_IOWR_GET_DECODED_INFO:
        {
            LX_AUD_GET_DECODED_INFO_T decInfo;

            if (copy_from_user (&decInfo, (void __user *) arg, sizeof (LX_AUD_GET_DECODED_INFO_T)))
                return RET_ERROR;

            AUDIO_GetAudioInfo (&decInfo);

            if (copy_to_user ((void *) arg, (void *) &decInfo, sizeof (LX_AUD_GET_DECODED_INFO_T)))
                return RET_ERROR;
            break;
        }

        case AUD_MASTER_IOR_GET_DELAY:
        {
            UINT32 delay;

            retVal = AUDIO_GetMasterDelay (&_gMasterInfo, pDev->allocDev, &delay);

            if (copy_to_user ((void *) arg, (void *) &delay, sizeof (UINT32)))
                return RET_ERROR;
            break;
        }

        case AUD_IOWR_GET_INDEX_DELAY:
        {
            LX_AUD_GET_INDEX_DELAY_T getIndexDelay;

            if (copy_from_user (&getIndexDelay, (void __user *) arg,
                    sizeof (LX_AUD_GET_INDEX_DELAY_T)))
                return RET_ERROR;

            retVal = AUDIO_GetIndexDelay (&getIndexDelay);

            if (copy_to_user ((void *) arg, (void *) &getIndexDelay,
                    sizeof (LX_AUD_GET_INDEX_DELAY_T)))
                return RET_ERROR;
            break;
        }

        case AUD_IOW_SET_INPUT_VOLUME:
        {
            LX_AUD_SET_INPUT_VOLUME_T setInputVolume;

            if (copy_from_user (&setInputVolume, (void __user *) arg,
                    sizeof (LX_AUD_SET_INPUT_VOLUME_T)))
                return RET_ERROR;

            if (setInputVolume.ui32EaseType == NO_EASE_TYPE)
                retVal = AUDIO_SetInputVolume (setInputVolume.ui32Index, setInputVolume.ui32Volume);
            else
                retVal =
                    AUDIO_SetIndexEaseVolume (setInputVolume.ui32Index,
                    setInputVolume.ui32Volume, setInputVolume.ui32Duration,
                    setInputVolume.ui32EaseType);
            break;
        }

        case AUD_IOW_SET_INPUT_MUTE:
        {
            LX_AUD_SET_INPUT_MUTE_T setInputMute;

            if (copy_from_user (&setInputMute, (void __user *) arg,
                    sizeof (LX_AUD_SET_INPUT_MUTE_T)))
                return RET_ERROR;

            retVal =
                AUDIO_SetInputMute (setInputMute.ui32Index, setInputMute.ui32Mute,
                setInputMute.outType);
            break;
        }

        case AUD_IOW_SET_INPUT_DELAY:
        {
            LX_AUD_INPUT_DELAY_T setInputDelay;

            if (copy_from_user (&setInputDelay, (void __user *) arg, sizeof (LX_AUD_INPUT_DELAY_T)))
                return RET_ERROR;

            retVal =
                AUDIO_SetInputDelay (setInputDelay.ui32Index, setInputDelay.ui32Delay,
                setInputDelay.outType);
            break;
        }

        case AUD_IOWR_GET_INPUT_DELAY:
        {
            LX_AUD_INPUT_DELAY_T getInputDelay;

            if (copy_from_user (&getInputDelay, (void __user *) arg, sizeof (LX_AUD_INPUT_DELAY_T)))
                return RET_ERROR;

            getInputDelay.ui32Delay = AUDIO_GetInputDelay (getInputDelay.ui32Index);

            if (copy_to_user ((void *) arg, (void *) &getInputDelay, sizeof (LX_AUD_INPUT_DELAY_T)))
                return RET_ERROR;

            break;
        }

        case AUD_IOW_SET_BYPASS_FADER:
        {
            UINT32 bOnOff;

            if (copy_from_user (&bOnOff, (void __user *) arg, sizeof (UINT32)))
                return RET_ERROR;

            retVal = AUDIO_SetBypassFader (bOnOff);
            break;
        }

        case AUD_MASTER_IOW_SET_IEC_OUT_ENCODED_TYPE:
        {
            LX_AUD_MASTER_CONFIG_IEC_OUT_ENCODED_T configIecOutEncoded;

            if (copy_from_user (&configIecOutEncoded, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_CONFIG_IEC_OUT_ENCODED_T)))
                return RET_ERROR;

            retVal =
                AUDIO_SetIecOutEncodedType (configIecOutEncoded.output,
                configIecOutEncoded.iecOutEncodedType);
            break;
        }

        case AUD_IOR_GET_VIDEO_OUTPUT_INFO:
        {
            LX_AUD_VIDEO_OUTPUT_STATUS_T videoOutputInfo;

            retVal = AUDIO_GetVideoOutputInfo (&videoOutputInfo);

            if (copy_to_user ((void *) arg, (void *) &videoOutputInfo,
                    sizeof (LX_AUD_VIDEO_OUTPUT_STATUS_T)))
                return RET_ERROR;
            break;
        }

        case AUD_MASTER_IOW_SET_EARC_ONOFF:
        {
            BOOLEAN setEARCOnOff;

            if (copy_from_user (&setEARCOnOff, (void __user *) arg, sizeof (BOOLEAN)))
                return RET_ERROR;

            retVal = AUDIO_SetEarcOnOff (&_gMasterInfo, setEARCOnOff);

            AUD_KDRV_NOTI ("EARC_ONOFF : %s\n", (setEARCOnOff == ON) ? "ON" : "OFF");
            break;
        }

        case AUD_IOW_DEBUG_ALSA_MEM_DUMP_START:
        {
            LX_AUD_MASTER_ALSA_DUMP_PARAMS_T params;
            mutex_lock (&_gAlsaSema);

            if (copy_from_user (&params, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_ALSA_DUMP_PARAMS_T)))
            {
                mutex_unlock (&_gAlsaSema);
                return RET_ERROR;
            }

            gAlsaDevice = params.device;
            gAlsaWriteSize = params.dumpSize;

            if (gAlsaMemBuf != NULL)
            {
                AUD_KDRV_ERROR ("gAlsaMemBuf is not NULL, freeing\n");
                vfree (gAlsaMemBuf);
            }

            gAlsaMemBuf = vzalloc (gAlsaWriteSize);
            if (gAlsaMemBuf == NULL)
            {
                mutex_unlock (&_gAlsaSema);
                return RET_ERROR;
            }

            gAlsaWriteOffset = 0;
            gbAlsaDumpEnable = TRUE;

            mutex_unlock (&_gAlsaSema);
            break;
        }

        case AUD_IO_DEBUG_ALSA_MEM_DUMP_STOP:
        {
            mutex_lock (&_gAlsaSema);
            gbAlsaDumpEnable = FALSE;

            if (gAlsaMemBuf == NULL)
            {
                mutex_unlock (&_gAlsaSema);
                return -EINVAL;
            }

            if (copy_to_user ((void *) arg, (void *) gAlsaMemBuf, gAlsaWriteSize))
            {
                mutex_unlock (&_gAlsaSema);
                return RET_ERROR;
            }
            else
                retVal = gAlsaWriteSize;

            gAlsaWriteSize = 0;
            gAlsaWriteOffset = 0;
            gAlsaDevice = 0;

            vfree (gAlsaMemBuf);
            gAlsaMemBuf = NULL;

            mutex_unlock (&_gAlsaSema);
            break;
        }

        case AUD_IOW_DEBUG_FEED_DUMP_START:
        {
            mutex_lock (&_gFeedDumpSema);

            if (copy_from_user (&gFeedDumpParams, (void __user *) arg,
                    sizeof (LX_AUD_FEED_DUMP_PARAMS_T)))
            {
                mutex_unlock (&_gFeedDumpSema);
                return -EINVAL;
            }

            if (gFeedDumpParams.feedBuf != NULL)
            {
                AUD_KDRV_ERROR ("gAlsaMemBuf is not NULL, freeing\n");
                vfree (gFeedDumpParams.feedBuf);
            }

            gFeedDumpParams.feedBuf = vzalloc (gFeedDumpParams.feedWriteSize);
            if (gFeedDumpParams.feedBuf == NULL)
            {
                mutex_unlock (&_gFeedDumpSema);
                AUD_KDRV_ERROR ("vzalloc failed!\n");
                vfree (gFeedDumpParams.feedBuf);
                return -ENOMEM;
            }

            gFeedDumpParams.feedWriteOffset = 0;
            gFeedDumpParams.enableFeedDump = TRUE;

            mutex_unlock (&_gFeedDumpSema);
            break;
        }

        case AUD_IO_DEBUG_FEED_DUMP_STOP:
        {
            mutex_lock (&_gFeedDumpSema);
            gFeedDumpParams.enableFeedDump = FALSE;

            if (gFeedDumpParams.feedBuf == NULL)
            {
                mutex_unlock (&_gFeedDumpSema);
                return -EINVAL;
            }

            if (copy_to_user ((void *) arg, (void *) gFeedDumpParams.feedBuf,
                    gFeedDumpParams.feedWriteSize))
            {
                mutex_unlock (&_gFeedDumpSema);
                return -EINVAL;
            }
            else
                retVal = gFeedDumpParams.feedWriteSize;

            gFeedDumpParams.feedWriteSize = 0;
            gFeedDumpParams.feedWriteOffset = 0;
            gFeedDumpParams.device = 0;
            gFeedDumpParams.devType = LX_AUD_DEV_TYPE_NONE;

            vfree (gFeedDumpParams.feedBuf);
            gFeedDumpParams.feedBuf = NULL;

            mutex_unlock (&_gFeedDumpSema);
            break;
        }

        case AUD_MASTER_IO_SET_DRC_DOWNMIX_MODE:
        {
            retVal = AUDIO_SetDrcDownmixMode ();
            break;
        }

        case AUD_MASTER_IOW_SET_DOLBY_OTT_MODE:
        {
            LX_AUD_MASTER_DOLBY_OTT_MODE_T setOTTMode;

            if (copy_from_user (&setOTTMode, (void __user *) arg,
                    sizeof (LX_AUD_MASTER_DOLBY_OTT_MODE_T)))
                return RET_ERROR;

            retVal = AUDIO_SetDolbyOTTMode (&setOTTMode);
            break;
        }

        case AUD_MASTER_IOW_SET_DRC_CUT_BOOST_MODE:
        {
            LX_AUD_MASTER_DRC_CUT_BOOST_MODE_T setDRCMode = { };

            if (copy_from_user (&setDRCMode, (void __user *) arg, sizeof (setDRCMode)))
                return RET_ERROR;

            retVal = AUDIO_SetDolbyDRCCutBoostMode (&setDRCMode);
            break;
        }

        case AUD_MASTER_IOW_DISABLE_ATMOS_NOTI:
        {
            UINT32 disabledATMOSNoti;

            if (copy_from_user (&disabledATMOSNoti, (void __user *) arg, sizeof (UINT32)))
                return RET_ERROR;

            // Set force disable ATMOS Decoding Notification for Non-ATMOS Model.
            if (disabledATMOSNoti)
            {
                gbDisabledATMOSNoti = TRUE;

                AUD_KDRV_NOTI ("gbDisabledATMOSNoti(Noti:%d, Ver:%d)\n", gbDisabledATMOSNoti,
                    gKdrvAudMS12Ver);
            }
            break;
        }

        case AUD_MASTER_IOW_SET_DE_GAIN:
        {
            LX_AUD_SET_DE_GAIN_T setDeGain;

            if (copy_from_user (&setDeGain, (void __user *) arg, sizeof (LX_AUD_SET_DE_GAIN_T)))
                return RET_ERROR;

            retVal = AUDIO_SetDeGain (&setDeGain);
            break;
        }

        case AUD_IO_RESTART:
        {
            AUDIO_Restart ();
            break;
        }
#ifdef SUPPORT_MPEGH_UI_PARAM
        case AUD_DEBUG_IOW_SET_UI_PARAM:
        {
            LX_AUD_DEBUG_UI_PARAM_T setUIParam;
            LX_AUD_DECODER_UI_PARAM_T *pSetUIParam;

            if (copy_from_user (&setUIParam, (void __user *) arg, sizeof (LX_AUD_DEBUG_UI_PARAM_T)))
                return RET_ERROR;

            pSetUIParam = &(setUIParam.decUIParam);

            retVal = KDRV_AUDIO_SetUIParam_MPEGH (setUIParam.index, pSetUIParam);
            break;
        }

        case AUD_DEBUG_IOR_GET_UI_PARAM:
        {
            LX_AUD_DEBUG_UI_PARAM_T getUIParam;
            LX_AUD_DECODER_UI_PARAM_T *pGetUIParam;

            if (copy_from_user (&getUIParam, (void __user *) arg, sizeof (LX_AUD_DEBUG_UI_PARAM_T)))
                return RET_ERROR;

            pGetUIParam = &(getUIParam.decUIParam);

            retVal = KDRV_AUDIO_GetUIParam_MPEGH (getUIParam.index, pGetUIParam);

            if (copy_to_user ((void __user *) arg, &getUIParam, sizeof (LX_AUD_DEBUG_UI_PARAM_T)))
                return RET_ERROR;

            break;
        }
#endif
        case AUD_IOR_GET_INPUT_INT_COUNT:
        {
            LX_AUD_INPUT_INT_COUNT_T getInputIntCount;

            AUDIO_GetInputIntCount (&getInputIntCount);

            if (copy_to_user ((void *) arg, (void *) &getInputIntCount,
                    sizeof (LX_AUD_INPUT_INT_COUNT_T)))
                return RET_ERROR;

            break;
        }

        default:
        {
            /* redundant check but it seems more readable */
            AUD_KDRV_ERROR ("Invalid IOCTL Call!!!\n");
            retVal = RET_INVALID_IOCTL;
            break;
        }
    }

    return retVal;
}

#ifdef CONFIG_COMPAT
long KDRV_AUDIO_CompatIoctlMaster (struct file *filp, unsigned int cmd, unsigned long arg)
{
    long ret;

    switch (cmd)
    {
        case AUD_MASTER_DOWNLOAD_DSP:
        {
            LX_AUD_DOWNLOAD_DSP_T arg_buf;

            ret = copy_from_user (&arg_buf, (void __user *) arg, sizeof (LX_AUD_DOWNLOAD_DSP_T));
            if (ret)
            {
                return -EINVAL;
            }

            arg_buf.data = compat_ptr (arg_buf.compat_data);

            ret = copy_to_user ((void __user *) arg, &arg_buf, sizeof (LX_AUD_DOWNLOAD_DSP_T));
            if (ret)
            {
                return -EINVAL;
            }

            break;
        }

        case AUD_MASTER_IOW_SET_DAP_FN:
        {
            LX_AUD_MASTER_PARAM_DAP_FN_T arg_buf;

            ret =
                copy_from_user (&arg_buf, (void __user *) arg,
                sizeof (LX_AUD_MASTER_PARAM_DAP_FN_T));
            if (ret)
            {
                return -EINVAL;
            }

            arg_buf.pParam = compat_ptr (arg_buf.compat_pParam);

            ret =
                copy_to_user ((void __user *) arg, &arg_buf, sizeof (LX_AUD_MASTER_PARAM_DAP_FN_T));
            if (ret)
            {
                return -EINVAL;
            }

            break;
        }

        case AUD_MASTER_IOWR_GET_DAP_FN:
        {
            LX_AUD_MASTER_PARAM_DAP_FN_T arg_buf;

            ret =
                copy_from_user (&arg_buf, (void __user *) arg,
                sizeof (LX_AUD_MASTER_PARAM_DAP_FN_T));
            if (ret)
            {
                return -EINVAL;
            }

            arg_buf.pParam = compat_ptr (arg_buf.compat_pParam);

            ret =
                copy_to_user ((void __user *) arg, &arg_buf, sizeof (LX_AUD_MASTER_PARAM_DAP_FN_T));
            if (ret)
            {
                return -EINVAL;
            }

            break;
        }
#ifdef SUPPORT_MPEGH_UI_PARAM
        case AUD_DEBUG_IOW_SET_UI_PARAM:
        {
            LX_AUD_DEBUG_UI_PARAM_T setUIParam;
            LX_AUD_DECODER_UI_PARAM_T *pSetUIParam;

            if (copy_from_user (&setUIParam, (void __user *) arg, sizeof (LX_AUD_DEBUG_UI_PARAM_T)))
                return -EINVAL;

            pSetUIParam = &(setUIParam.decUIParam);
            pSetUIParam->pParam = compat_ptr (pSetUIParam->compat_pParam);

            if (copy_to_user ((void __user *) arg, &setUIParam, sizeof (LX_AUD_DEBUG_UI_PARAM_T)))
                return -EINVAL;

            break;
        }

        case AUD_DEBUG_IOR_GET_UI_PARAM:
        {
            LX_AUD_DEBUG_UI_PARAM_T getUIParam;
            LX_AUD_DECODER_UI_PARAM_T *pGetUIParam;

            if (copy_from_user (&getUIParam, (void __user *) arg, sizeof (LX_AUD_DEBUG_UI_PARAM_T)))
                return -EINVAL;

            pGetUIParam = &(getUIParam.decUIParam);
            pGetUIParam->pParam = compat_ptr (pGetUIParam->compat_pParam);

            if (copy_to_user ((void __user *) arg, &getUIParam, sizeof (LX_AUD_DEBUG_UI_PARAM_T)))
                return -EINVAL;

            break;
        }
#endif
        default:
            break;
    }

    ret = KDRV_AUDIO_IoctlMaster (filp, cmd, arg);

    return ret;
}
#endif

/**
 * Set Volume for output ports.
 * @see
*/
SINT32 _AUDIO_SetOutCtrlAll (AUD_OUT_CTRL_MODULE_T * pOutCtrlConfig)
{
    ADEC_MODULE_ID audioModule;
    OutctrlCmdSetAll setOutCtrlAll;

    if (pOutCtrlConfig == NULL)
    {
        AUD_KDRV_ERROR ("output is out of range!!!\n");
        return RET_ERROR;
    }

    if (IS_NEW_MODULE (pOutCtrlConfig->module))
        return RET_OK;

    audioModule = pOutCtrlConfig->module;
    setOutCtrlAll.Delay = pOutCtrlConfig->ui32Delay + pOutCtrlConfig->ui32AdjustDelay;
    setOutCtrlAll.Fs = pOutCtrlConfig->samplingFreq;
    setOutCtrlAll.Gain = pOutCtrlConfig->ui32Volume;
    setOutCtrlAll.GainEnable = 1;
    setOutCtrlAll.Mute = pOutCtrlConfig->ui32Mute;
    setOutCtrlAll.Balanced = pOutCtrlConfig->ui32Balance - 50;
    setOutCtrlAll.OutMode = pOutCtrlConfig->outMode;
    AUDIO_IMC_SendCmdParam (OUTCTRL_CMD_SET_ALL, audioModule, sizeof (OutctrlCmdSetAll),
        &setOutCtrlAll);

    AUD_KDRV_PRINT ("(Module:%d)\n", pOutCtrlConfig->module);

    return RET_OK;
}

/**
 * Update a input sampling frequency for SPDIF.
 * @see
*/
SINT32 KDRV_AUDIO_UpdateSpdifSamplingFreq (LX_AUD_SAMPLING_FREQ_T
    inputSamplingFreq, LX_AUD_SAMPLING_FREQ_T outputSamplingFreq,
    LX_AUD_MASTER_IEC_OUT_T spdifOutputType)
{
    UINT32 dtoRate;
    LX_AUD_CLOCK_SRC_T clockSrc = LX_AUD_CLOCK_UNKNOWN;

    SpdifCmdSetOutmode setSpdifOutpMode;

    if ((spdifOutputType == LX_AUD_MASTER_IEC_OUT_ES)
        && (_gMasterInfo.spdifOutputFormat == LX_AUD_MASTER_IEC_OUT_ES))
    {
        /* Update a global SPDIF sampling frequency */
        if (outputSamplingFreq > LX_AUD_SAMPLING_FREQ_96_KHZ)
            _gMasterInfo.spdifSamplingFreq = outputSamplingFreq / 4;
        else
            _gMasterInfo.spdifSamplingFreq = outputSamplingFreq;

        setSpdifOutpMode.out_format = LX_AUD_MASTER_IEC_OUT_ES;
        setSpdifOutpMode.Fs = _gMasterInfo.spdifSamplingFreq;

        clockSrc = MIXED_IP_AUDIO_GetOutputClockSource (LX_AUD_MASTER_OUTPUT_SPDIF);
    }
    else if ((spdifOutputType == LX_AUD_MASTER_IEC_OUT_PCM)
        && (_gMasterInfo.spdifOutputFormat == LX_AUD_MASTER_IEC_OUT_PCM))
    {
        outputSamplingFreq = LX_AUD_SAMPLING_FREQ_48_KHZ;

        setSpdifOutpMode.out_format = LX_AUD_MASTER_IEC_OUT_PCM;
        setSpdifOutpMode.Fs = LX_AUD_SAMPLING_FREQ_48_KHZ;

        _gMasterInfo.spdifSamplingFreq = LX_AUD_SAMPLING_FREQ_48_KHZ;
    }
    else
        return RET_OK;

    AUDIO_IMC_SendCmdParam (SPDIF_CMD_SET_OUTFORMAT, gAdecOutMod[LX_AUD_MASTER_OUTPUT_SPDIF],
        sizeof (SpdifCmdSetOutmode), &setSpdifOutpMode);

    // Set DTO Int Sampling Frequency
    MIXED_IP_AUDIO_SetDTOIntSamplingFreq (LX_AUD_MASTER_OUTPUT_SPDIF, clockSrc,
        _gMasterInfo.spdifOutputFormat, inputSamplingFreq, _gMasterInfo.spdifSamplingFreq);

    //Lock a AUDIO SPDIF Semaphore, Do not use spin lock
    mutex_lock (&_gMasterInfo.spdifSemaphore);

    //Set a decoder sampling frequency and normal DTO rate
    dtoRate = MIXED_IP_AUDIO_GetDTORate (LX_AUD_MASTER_OUTPUT_SPDIF);

#ifndef _AUDIO_FPGA_TEST
    (void) MIXED_IP_AUDIO_SetSPDIFSamplingFreq (_gMasterInfo.spdifSamplingFreq, dtoRate);
#endif

    //Unlock a AUDIO SPDIF Semaphore
    mutex_unlock (&_gMasterInfo.spdifSemaphore);

    AUD_KDRV_INFO ("iFs(%d), oFs(%d), SpdifOutputType(%s), SpdifOutputFormat(%s).\n",
        inputSamplingFreq, outputSamplingFreq,
        (spdifOutputType == LX_AUD_MASTER_IEC_OUT_ES ? "ES" : "PCM"),
        (_gMasterInfo.spdifOutputFormat == LX_AUD_MASTER_IEC_OUT_ES ? "ES" : "PCM"));

    return RET_OK;
}

/**
 * Update a input sampling frequency for ARC.
 * @see
*/
SINT32 KDRV_AUDIO_UpdateArcSamplingFreq (LX_AUD_SAMPLING_FREQ_T
    inputSamplingFreq, LX_AUD_SAMPLING_FREQ_T outputSamplingFreq,
    LX_AUD_MASTER_IEC_OUT_T spdifOutputType)
{
    UINT32 dtoRate;
    LX_AUD_CLOCK_SRC_T clockSrc = LX_AUD_CLOCK_UNKNOWN;

    ArcCmdSetOutmode setArcOutMode = { };

    if ((spdifOutputType == LX_AUD_MASTER_IEC_OUT_ES)
        && (_gMasterInfo.arcOutputFormat == LX_AUD_MASTER_IEC_OUT_ES))
    {
        setArcOutMode.out_format = gArcOutModeFormat;
        setArcOutMode.Fs = outputSamplingFreq;
        if (_gMasterInfo.earcOnOff == ON)
            setArcOutMode.out_port = 2; // EARC_SPDIF
        else
            setArcOutMode.out_port = 0; // ARC

        g_arcFrameRate = outputSamplingFreq;

        /* Update a global SPDIF sampling frequency */
        if (outputSamplingFreq > LX_AUD_SAMPLING_FREQ_96_KHZ)
            _gMasterInfo.arcSamplingFreq = outputSamplingFreq / 4;
        else
            _gMasterInfo.arcSamplingFreq = outputSamplingFreq;

        clockSrc = MIXED_IP_AUDIO_GetOutputClockSource (LX_AUD_MASTER_OUTPUT_ARC);
    }
    else if ((spdifOutputType == LX_AUD_MASTER_IEC_OUT_PCM)
        && (_gMasterInfo.arcOutputFormat == LX_AUD_MASTER_IEC_OUT_PCM))
    {
        outputSamplingFreq = LX_AUD_SAMPLING_FREQ_48_KHZ;

        setArcOutMode.out_format = LX_AUD_MASTER_IEC_OUT_PCM;
        setArcOutMode.Fs = LX_AUD_SAMPLING_FREQ_48_KHZ;

        _gMasterInfo.arcSamplingFreq = LX_AUD_SAMPLING_FREQ_48_KHZ;
        g_arcFrameRate = LX_AUD_SAMPLING_FREQ_48_KHZ;
    }
    else
    {
        AUD_KDRV_PRINT ("spdifOutputType(%d), arcOutputFormat(%d).\n", spdifOutputType,
            _gMasterInfo.arcOutputFormat);
        return RET_OK;
    }

    if (memcmp (&setArcOutMode, &gPrevArcOutMode, sizeof (ArcCmdSetOutmode)) != 0)
    {
        AUD_MOD_INFO_T *pModInfo;
        AUD_STATUS_T prevStatus = AUD_STATUS_NONE;

        pModInfo = AUDIO_RM_GetModuleInfo (gAdecOutMod[LX_AUD_MASTER_OUTPUT_ARC]);
        if (pModInfo != NULL)
        {
            if (pModInfo->status == AUD_STATUS_START)
            {
                prevStatus = AUD_STATUS_START;
                AUDIO_IMC_SendCmd (ADEC_CMD_STOP, gAdecOutMod[LX_AUD_MASTER_OUTPUT_ARC]);
            }

            AUDIO_IMC_SendCmdParam (ARC_CMD_SET_OUTFORMAT, gAdecOutMod[LX_AUD_MASTER_OUTPUT_ARC],
                sizeof (ArcCmdSetOutmode), &setArcOutMode);

            if (prevStatus == AUD_STATUS_START)
                AUDIO_IMC_SendCmd (ADEC_CMD_START, gAdecOutMod[LX_AUD_MASTER_OUTPUT_ARC]);
        }
    }
    memcpy (&gPrevArcOutMode, &setArcOutMode, sizeof (ArcCmdSetOutmode));

#ifdef HAVE_EARC
    MIXED_IP_AUDIO_SetEarcOutputFormat (setArcOutMode.out_format, outputSamplingFreq);
#endif

    // Set DTO Int Sampling Frequency
    MIXED_IP_AUDIO_SetDTOIntSamplingFreq (LX_AUD_MASTER_OUTPUT_ARC, clockSrc,
        _gMasterInfo.arcOutputFormat, inputSamplingFreq, outputSamplingFreq);

    //Lock a AUDIO SPDIF Semaphore, Do not use spin lock
    mutex_lock (&_gMasterInfo.spdifSemaphore);

    dtoRate = MIXED_IP_AUDIO_GetDTORate (LX_AUD_MASTER_OUTPUT_ARC);

#ifndef _AUDIO_FPGA_TEST
    (void) MIXED_IP_AUDIO_SetARCSamplingFreq (outputSamplingFreq, dtoRate);
#endif

    //Unlock a AUDIO SPDIF Semaphore
    mutex_unlock (&_gMasterInfo.spdifSemaphore);

    AUD_KDRV_INFO ("iFs(%d), oFs(%d), ArcOutputType(%s), arcOutputFormat(%s).\n",
        inputSamplingFreq, outputSamplingFreq,
        (spdifOutputType == LX_AUD_MASTER_IEC_OUT_ES ? "ES" : "PCM"),
        (_gMasterInfo.arcOutputFormat == LX_AUD_MASTER_IEC_OUT_ES ? "ES" : "PCM"));

    return RET_OK;
}

/**
 * Update a input sampling frequency for SPEAKER.
 * @see
*/
SINT32 KDRV_AUDIO_UpdateSpeakerSamplingFreq (LX_AUD_SAMPLING_FREQ_T
    inputSamplingFreq, LX_AUD_SAMPLING_FREQ_T outputSamplingFreq,
    LX_AUD_MASTER_IEC_OUT_T spdifOutputType)
{
    UINT32 dtoRate;
    LX_AUD_CLOCK_SRC_T clockSrc = LX_AUD_CLOCK_UNKNOWN;
    AUD_MASTER_INFO_T *pMasterInfo = &_gMasterInfo;

    AUD_KDRV_INFO ("iFs(%d), oFs(%d->%d).\n", inputSamplingFreq, outputSamplingFreq,
        pMasterInfo->outCtrlMod[LX_AUD_MASTER_OUTPUT_SPEAKER].samplingFreq);

    outputSamplingFreq = pMasterInfo->outCtrlMod[LX_AUD_MASTER_OUTPUT_SPEAKER].samplingFreq;

    clockSrc = MIXED_IP_AUDIO_GetOutputClockSource (LX_AUD_MASTER_OUTPUT_SPEAKER);

    // Set DTO Int Sampling Frequency
    MIXED_IP_AUDIO_SetDTOIntSamplingFreq (LX_AUD_MASTER_OUTPUT_SPEAKER, clockSrc,
        LX_AUD_MASTER_SPDIF_PCM, inputSamplingFreq, outputSamplingFreq);

    //Lock a AUDIO SPDIF Semaphore, Do not use spin lock
    mutex_lock (&_gMasterInfo.spdifSemaphore);

    dtoRate = MIXED_IP_AUDIO_GetDTORate (LX_AUD_MASTER_OUTPUT_SPEAKER);
    MIXED_IP_AUDIO_SetSpeakerSamplingFreq (outputSamplingFreq, dtoRate);

    //Unlock a AUDIO SPDIF Semaphore
    mutex_unlock (&_gMasterInfo.spdifSemaphore);

    return RET_OK;
}

/**
 * Disable a audio dsp interrupt.
 * @see
*/
void KDRV_AUDIO_DisableDspInterrupt (void)
{
    //Disable CPU interrupt for audio dsp0 interrupt.
    (void) AUDIO_WriteReg (LX_AUD_REG_INT0_EN, 0x0);

    //Disable CPU interrupt for audio dsp1 interrupt.
    (void) AUDIO_WriteReg (LX_AUD_REG_INT1_EN, 0x0);

    AUD_KDRV_DEBUG ("KDRV_AUDIO_DisableDspInterrupt\n");
    return;
}

void KDRV_AUDIO_ResetDisconnectMaster (void)
{
    SINT32 i = 0;

    for (i = 0; i < LX_AUD_MASTER_OUTPUT_MAX; i++)
    {
        if (_gMasterInfo.outCtrlMod[i].connect_dev)
        {
            AUDIO_DisconnectOutputIndex (_gMasterInfo.outCtrlMod[i].connect_dev,
                _gMasterInfo.outCtrlMod[i].ui32ConnectIndex, i);
        }
    }
}

void KDRV_AUDIO_ResetMaster (void)
{
    AUD_DEV_INFO_T *master;
    int i;

    master = AUDIO_RM_GetDevInfo (LX_AUD_DEV_MAS0);
    if (master)
        AUDIO_DeallocMaster (master);

    // remove fader
    for (i = 0; i < MAX_IN_PORT; i++)
    {
        _gAudMixer0ConnectInfo[i].modInputCtrl = ADEC_MODULE_NOT_DEF;
        _gAudMixer0ConnectInfo[i].modFader = ADEC_MODULE_NOT_DEF;

        _gAudMixer1ConnectInfo[i].modInputCtrl = ADEC_MODULE_NOT_DEF;
        _gAudMixer1ConnectInfo[i].modFader = ADEC_MODULE_NOT_DEF;

        _gAudAdMixerConnectInfo[i].modInputCtrl = ADEC_MODULE_NOT_DEF;
        _gAudAdMixerConnectInfo[i].modFader = ADEC_MODULE_NOT_DEF;
    }
}

void KDRV_AUDIO_ResetMasterParam (void)
{
    UINT32 i;
    LX_AUD_MASTER_CONFIG_MIXER_VOLUME_T mixerVolumeConfig;
    LX_AUD_MASTER_CONFIG_MIXER_MUTE_T mixerMuteConfig;
    AUD_MASTER_INFO_T *pMasterInfo = &_gMasterInfo;
    UINT32 seID;

    (void) _AUDIO_AllocMaster (&_gMasterInfo, _gMasterInfo.alloc_dev);

    for (seID = 0; seID < LX_AUD_MASTER_SE_ID_MAX; seID++)
    {
        UINT32 paramIndex;

        paramIndex = _gMasterInfo.seParamIndex[seID];

        AUDIO_SetSeParamIndex (seID, paramIndex);
    }

    // set mode of AI SOUND module
    {
        AisoundCmdSetMode aiseMode;

        aiseMode.func_mode = pMasterInfo->seModeParam[0][0];
        AUDIO_IMC_SendCmdParam (AISOUND_CMD_SET_MODE, gModAISE, sizeof (AisoundCmdSetMode),
            &aiseMode);
    }

    if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20)
    {
        LX_AUD_MASTER_PARAM_DAP_VIRTUALIZER_MODE_T dapVirtualizerModeParam = { };
        enum LX_AUD_MASTER_DAP_PARAM paramIndex;

        paramIndex = _gMasterInfo.dapParamIndex;

        AUDIO_SetDapParamIndex (paramIndex);

        dapVirtualizerModeParam.virtualizerMode = gDapVirtualizerMode;
        AUDIO_SetDAPVirtualizerMode (&dapVirtualizerModeParam);
    }

    AUDIO_SetSpdifOnOff (pMasterInfo, pMasterInfo->spdifOnOff);
    AUDIO_SetI2SNumber (pMasterInfo, pMasterInfo->ui32I2SNum);
    AUDIO_SetSpeakerFreq (pMasterInfo,
        pMasterInfo->outCtrlMod[LX_AUD_MASTER_OUTPUT_SPEAKER].samplingFreq);

    AUDIO_SetSpdifScms (pMasterInfo, pMasterInfo->spdifScms);
    AUDIO_SetSpdifCategoryCode (pMasterInfo, pMasterInfo->spdifCategoryCode);

    AUDIO_SetArcScms (pMasterInfo, pMasterInfo->spdifScms);
    AUDIO_SetArcCategoryCode (pMasterInfo, pMasterInfo->arcCategoryCode);

    if (pMasterInfo->soundBarStatus.ui32SoundBarOnOff == ON)
    {
        AUDIO_SetSoundBarParam (pMasterInfo, &gSoundbarParam);
        AUDIO_SetSoundBarPower (pMasterInfo, ON);
    }

    for (i = 0; i < MAX_IN_PORT; i++)
    {
        mixerVolumeConfig.mixer = LX_AUD_MASTER_MIXER_0;
        mixerVolumeConfig.ui32Port = i;
        mixerVolumeConfig.ui32Volume = pMasterInfo->mixerInPortVolume[i];
        AUDIO_SetMixerVolume (&mixerVolumeConfig);
    }

    for (i = 0; i < DEV_DEC_NUM; i++)
    {
        mixerMuteConfig.ui32Port = i;
        mixerMuteConfig.ui32Mute = pMasterInfo->msmixerInPortMute[i];
        mixerMuteConfig.ui32Duration = 6;
        mixerMuteConfig.ui32EaseType = LX_AUD_EASE_LINEAR;
        AUDIO_SetMixerMute (&mixerMuteConfig);
    }

    /* Recovery for Channel Locking Mode. */
    {
        extern LX_AUD_MASTER_IEC_OUT_T g_AudSpdifOutputType;
        extern LX_AUD_MASTER_IEC_OUT_T g_AudArcOutputType;

        DdpEncCmdSetChLockingMode setDdpEncChLockingMode;

        if ((g_AudSpdifOutputType == LX_AUD_MASTER_IEC_OUT_FIXED_DD)
            || (g_AudArcOutputType == LX_AUD_MASTER_IEC_OUT_FIXED_DD)
            || (g_AudSpdifOutputType == LX_AUD_MASTER_IEC_OUT_FIXED_DDP)
            || (g_AudArcOutputType == LX_AUD_MASTER_IEC_OUT_FIXED_DDP))
        {
            setDdpEncChLockingMode.ch_lock_mode = 1;    // 5.1 Locked
            AUDIO_IMC_SendCmdParam (DDPENC_CMD_SET_CH_LOCKING_MODE, ADEC_MODULE_ENC_P0,
                sizeof (DdpEncCmdSetChLockingMode), &setDdpEncChLockingMode);

            AUD_KDRV_INFO ("DDPENC_CMD_SET_CH_LOCKING_MODE is %d.\n",
                setDdpEncChLockingMode.ch_lock_mode);
        }
    }

    return;
}

void KDRV_AUDIO_ResetConnectMaster (void)
{
    AUD_OUT_CTRL_MODULE_T *pOutCtrlMod = NULL;
    SINT32 i = 0;

    for (i = 0; i < LX_AUD_MASTER_OUTPUT_MAX; i++)
    {
        pOutCtrlMod = &(_gMasterInfo.outCtrlMod[i]);
        _AUDIO_SetOutCtrlAll (pOutCtrlMod);
        if (_gPreConnectDev[i] != LX_AUD_DEV_NONE)
        {
            AUD_DEV_INFO_T *dev_info;
            LX_AUD_MASTER_CONNECT_OUTPUT_INDEX_T preConnectOutput = { };
            LX_AUD_MASTER_LGSE_MODE_T lgseMode = { };

            dev_info = AUDIO_RM_GetDevInfo (_gPreConnectDev[i]);
            if (!dev_info)
                mas_error ("Oops?\n");

            lgseMode.output = i;
            lgseMode.bUseSE = _gPreConnectUseSE[i];
            lgseMode.bUseDAP = _gPreConnectUseDAP[i];
            lgseMode.bUseVX = FALSE;
            lgseMode.bUseAISE = _gPreConnectUseAISE[i];
            AUDIO_SetLGSEMode (&lgseMode);

            preConnectOutput.ui32Index = _gPreConnectIndex[i];
            preConnectOutput.output = i;
            AUDIO_ConnectOutputIndex (dev_info, &preConnectOutput);
        }
    }
}

void KDRV_AUDIO_RestartMaster (void)
{
    //Send a IMC command for DTO setting
    if (g_AudKdrv.bInitDone == TRUE || g_AudKdrv.bSuspended == TRUE)
    {
        MIXED_IP_AUDIO_SetDTOIntSrc (LX_AUD_MASTER_OUTPUT_SPDIF, g_setSpdifClockSrc,
            _gMasterInfo.spdifOutputFormat);
        MIXED_IP_AUDIO_SetDTOIntSrc (LX_AUD_MASTER_OUTPUT_ARC, g_setArcClockSrc,
            _gMasterInfo.arcOutputFormat);
        MIXED_IP_AUDIO_SetDTOIntSrc (LX_AUD_MASTER_OUTPUT_SPEAKER, g_setSpeakerClockSrc,
            LX_AUD_MASTER_SPDIF_PCM);
    }
}

/**
 * Get a master Information for debug.
 *
 * @see	_AUDIO_MOD_PrintStatus().
 */
AUD_MASTER_INFO_T *KDRV_AUDIO_GetMasterInfo (void)
{
    return &_gMasterInfo;
}

/**
 * Get Main Decoder Index  for debug.
 *
 * @see	_AUDIO_MOD_PrintStatus().
 */
SINT32 KDRV_AUDIO_GetMainAudioIndex (UINT32 * pMainDecIndex)
{
    return AUDIO_GetMainAudioIndex (pMainDecIndex);
}

void KDRV_AUDIO_SetInputDelay (UINT32 mixerPort, UINT32 delay)
{
    ADEC_MODULE_ID modDelay0, modDelay1, modDelayAD;

    if (mixerPort >= MAX_IN_PORT)
    {
        AUD_KDRV_NOTI ("Invalid mixer's input port(%d)\n", mixerPort);
        return;
    }

    if (!audio_use_new_delay)
        return;

    modDelay0 = _gAudMixer0ConnectInfo[mixerPort].modDelay;
    modDelay1 = _gAudMixer1ConnectInfo[mixerPort].modDelay;
    modDelayAD = _gAudAdMixerConnectInfo[mixerPort].modDelay;

    mas_debug ("delay:0x%x. mixport : %d\n", delay, mixerPort);
    mas_debug ("0[0x%x] 1[0x%x] AD[0x%x]\n", modDelay0, modDelay1, modDelayAD);

    if (modDelay0)
        AUDIO_IMC_SetParam (modDelay0, "delay=%d", delay);
    if (modDelay1)
        AUDIO_IMC_SetParam (modDelay1, "delay=%d", delay);
    if (modDelayAD)
        AUDIO_IMC_SetParam (modDelayAD, "delay=%d", delay);

    return;
}

void _AUDIO_SetDdpEncoderParams (enum DDPENC_MODE encoderMode, UINT32 acmod, bool bIsATMOS)
{
    DdpEncCmdSetParam setDdpEncParam = { };

    if (encoderMode == DDPENC_MODE_DDP)
    {
        setDdpEncParam.enc_mode = DDPENC_MODE_DDP;
        if (bIsATMOS && gbeAC3AtmosEncodeOn)
            setDdpEncParam.ddp_mode = DDPENC_DDP_MODE_ATMOS;
        else
            setDdpEncParam.ddp_mode = DDPENC_DDP_MODE_DDP;
    }
    else
    {
        setDdpEncParam.enc_mode = DDPENC_MODE_DD;
        setDdpEncParam.ddp_mode = DDPENC_DDP_MODE_DDP;
    }

    setDdpEncParam.inp_channel = g_AudDDPEncoderInChannel;

    if ((acmod > 7) && (setDdpEncParam.enc_mode == DDPENC_MODE_DD))
        setDdpEncParam.acmod = 7;
    else
        setDdpEncParam.acmod = acmod;

    AUDIO_IMC_SendCmdParam (DDPENC_CMD_SET_PARAM, gModDDPEnc, sizeof (DdpEncCmdSetParam),
        &setDdpEncParam);

    // Update Encoder Info.
    g_AudDDPEncoderMode = encoderMode;
    g_AudDDPEncoderAcmod = acmod;
    g_AudDDPEncoderAtmos = bIsATMOS;

    AUD_KDRV_DEBUG ("enc_mode:%d, inchannel:%d, acmod:%d, ddp_mode:%d.\n", setDdpEncParam.enc_mode,
        setDdpEncParam.inp_channel, setDdpEncParam.acmod, setDdpEncParam.ddp_mode);
}

SINT32 _AUDIO_SetEncoderParams (UINT32 acmod, bool bIsATMOS)
{
    // set DDP encoder.
    _AUDIO_SetDdpEncoderParams (g_AudDDPEncoderMode, acmod, bIsATMOS);

    // set AAC encoder.
    if (g_AudDDPEncoderAcmod != acmod)
    {
        AacEncCmdSetParam setAacEncParam;
        AUD_MOD_INFO_T *pModInfo;

        pModInfo = AUDIO_RM_GetModuleInfo (gModAACEnc);
        if (pModInfo != NULL)
        {
            setAacEncParam.i_samp_freq = LX_AUD_SAMPLING_FREQ_48_KHZ;
            setAacEncParam.i_pcm_wd_sz = 24;    // encoder output 24 bit per sample
            setAacEncParam.i_num_chan = 10;     // encoder input 10 channels(PCMREN Encoder Output).
            setAacEncParam.i_bitrate = 72000;
            setAacEncParam.i_ch_mode = (acmod > 7) ? 7 : acmod;

            AUDIO_IMC_SendCmdParam (AACENC_CMD_SET_PARAM, gModAACEnc,
                sizeof (AacEncCmdSetParam), &setAacEncParam);

            // AAC Encoder's acmod doesn't change immediately.
            if (pModInfo->status == AUD_STATUS_START)
            {
                AUDIO_IMC_SendCmd (ADEC_CMD_STOP, gModAACEnc);
                AUDIO_IMC_SendCmd (ADEC_CMD_INIT, gModAACEnc);
                AUDIO_IMC_SendCmd (ADEC_CMD_START, gModAACEnc);
            }
        }
    }

#if 0
    // set mat encoder.
    {
        MatEncCmdSetParam setMatEncParam = { };
        AUD_MOD_INFO_T *pModInfo;

        pModInfo = AUDIO_RM_GetModuleInfo (gModMATEnc);
        if (pModInfo != NULL)
        {
            setMatEncParam.mat_mode = 1;
            AUDIO_IMC_SendCmdParam (MATENC_CMD_SET_PARAM, gModMATEnc,
                sizeof (MatEncCmdSetParam), &setMatEncParam);
        }
    }
#endif

    return RET_OK;
}

static void _AUDIO_SetPcmrendererParams (bool bIsATMOS)
{
    PcmRenCmdSetArcAtmosOut setAtmosOut = { };

    if ((g_AudDDPEncoderAtmos == TRUE) && (g_AudDDPEncoderMode == DDPENC_MODE_DDP))
        setAtmosOut.atmos_out = bIsATMOS;
    else
        setAtmosOut.atmos_out = 0;


    AUDIO_IMC_SendCmdParam (PCMREN_CMD_SET_ARC_ATMOS_OUT, gModPcmRen,
        sizeof (PcmRenCmdSetArcAtmosOut), &setAtmosOut);
}

/**
 * Update PCM Rendering info for MS12.
 * @see
*/
SINT32 KDRV_AUDIO_UpdatePcmRenderingInfo (UINT32 index,
    LX_AUD_SAMPLING_FREQ_T samplingFreq, UINT32 decInputChannel, UINT32 acmod, UINT32 bLfeEnable,
    bool bIsATMOS)
{
    ADEC_MODULE_ID allocMod_ADMixer = gModADMixer;
    ADEC_MODULE_ID allocMod_SYSMixer = gModSYSMixer;
    ADEC_MODULE_ID allocMod_PCMRenderer = gModPcmRen;
    ADEC_MODULE_ID allocMod_DAP = gModDap;
    UINT32 inputChannel;
    UINT32 outputChannel;
    UINT32 mixPort = 0;
    LX_AUD_CODEC_T audioCodec = LX_AUD_CODEC_UNKNOWN;
    MSMixCmdSetConfig setMSMixConfig = { };
    MSMixCmdSetLfeEnable setADMixLfeEnable = { };

    if (gbUseNewModule)
    {
        // set PCM Renderer
        if (index == _gMainAudioIndex)
        {
            struct aud_decoder_info *pDecInfo;
            PcmRenCmdSetMDType setPcmRenMDType = { };

            pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (_gMainAudioIndex);
            if (pDecInfo != NULL)
            {
                if (pDecInfo->decParam.codecType == LX_AUD_CODEC_AC3)
                    setPcmRenMDType.metadata_type = 0;  // 0 : DD or DD+
                else if (pDecInfo->decParam.codecType == LX_AUD_CODEC_AAC)
                    setPcmRenMDType.metadata_type = 1;  // 1 : AAC
                else if (pDecInfo->decParam.codecType == LX_AUD_CODEC_AC4)
                    setPcmRenMDType.metadata_type = 2;  // 2 : AC4
                else if (pDecInfo->decParam.codecType == LX_AUD_CODEC_MAT)
                    setPcmRenMDType.metadata_type = 3;  // 3 : MAT(Expected Schedule)
                else
                    setPcmRenMDType.metadata_type = 4;  // 4 : ETC(wav, nonMS12)
                AUDIO_IMC_SendCmdParam (PCMREN_CMD_SET_MD_TYPE,
                    allocMod_PCMRenderer, sizeof (PcmRenCmdSetMDType), &setPcmRenMDType);
            }

            _AUDIO_SetEncoderParams (acmod, bIsATMOS);

            _AUDIO_SetPcmrendererParams (bIsATMOS);
        }

        return 0;
    }

    if (samplingFreq == LX_AUD_SAMPLING_FREQ_NONE)
        return RET_OK;

    if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20)
        inputChannel = 8;
    else
        inputChannel = 6;

    outputChannel = inputChannel;

    // fix not mixed on acmod 4, 5.
    if (acmod == 0)
        acmod = 2;
    else if (acmod == 4)
        acmod = 6;
    else if (acmod == 5)
        acmod = 7;

    // initialize setMSMixConfig.acmod.
    setMSMixConfig.acmod = acmod;

    // Get Audio Codec
    {
        struct aud_decoder_info *pDecInfo;

        pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (index);
        if (pDecInfo != NULL)
            audioCodec = pDecInfo->decParam.codecType;
    }

    if (index == _gMainAudioIndex)
    {
        if (audioCodec != LX_AUD_CODEC_AAC)
        {
#ifdef MS12_RESTART_MIXER_RENDERER
            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, allocMod_ADMixer);
            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, allocMod_SYSMixer);
            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, allocMod_PCMRenderer);
#endif
        }
#ifdef RESTART_DDP_ENCODER
        if (_gCntConnectDDPEnc != 0)
            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, gModDDPEnc);
        if (_gCntConnectAACEnc != 0)
            AUDIO_IMC_SendCmd (ADEC_CMD_STOP, gModAACEnc);
#endif
    }

    // flush ADMixer Port
    if (audioCodec != LX_AUD_CODEC_AAC)
    {
#ifdef MS12_RESTART_MIXER_RENDERER
        ImcCmdFlushParam flushParam = { };

        memset (&flushParam, 0, sizeof (ImcCmdFlushParam));
        flushParam.num_of_port = 1;
        flushParam.port_list[0] = MOD_IN_PORT (0);

        AUDIO_IMC_SendCmdParam (ADEC_CMD_FLUSH, allocMod_ADMixer, sizeof (ImcCmdFlushParam),
            &flushParam);
#endif
    }

    if (index == _gMainAudioIndex)
    {
        if (audioCodec != LX_AUD_CODEC_AAC)
        {
#ifdef MS12_RESTART_MIXER_RENDERER
            {
                ImcCmdFlushParam flushParam = { };

                memset (&flushParam, 0, sizeof (ImcCmdFlushParam));
                flushParam.num_of_port = 1;
                flushParam.port_list[0] = MOD_IN_PORT (0);

                AUDIO_IMC_SendCmdParam (ADEC_CMD_FLUSH, allocMod_SYSMixer,
                    sizeof (ImcCmdFlushParam), &flushParam);
            }
#endif
        }
#ifdef RESTART_DDP_ENCODER
        if (gKdrvMS12Certi == FALSE)
        {
            if (_gCntConnectDDPEnc != 0)
                AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, gModDDPEnc);
            if (_gCntConnectAACEnc != 0)
                AUDIO_IMC_SendCmd (ADEC_CMD_FLUSH, gModAACEnc);
        }
#endif
        // set ad mixer port
        if (index < DEV_REN_NUM_DEC_IN)
        {
            mixPort = 0;

            setMSMixConfig.port = mixPort;
            setMSMixConfig.enable = _gAudADMixPortEnable[index];
            setMSMixConfig.sampling_frequency = LX_AUD_SAMPLING_FREQ_48_KHZ;
            setMSMixConfig.num_of_channel = inputChannel;
            setMSMixConfig.bit_per_sample = 32;
            if (_gAudADMixPortEnable[index] == TRUE)
                setMSMixConfig.acmod = acmod;
            else
                setMSMixConfig.acmod = 2;
            AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_CONFIG, allocMod_ADMixer,
                sizeof (MSMixCmdSetConfig), &setMSMixConfig);

            // TODO: check LFE info
            setADMixLfeEnable.port = mixPort;
            setADMixLfeEnable.lfe_enable = bLfeEnable;
            AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_LFE_ENABLE, allocMod_ADMixer,
                sizeof (MSMixCmdSetLfeEnable), &setADMixLfeEnable);
        }

        // set system mixer
        if (index < DEV_REN_NUM_DEC_IN)
        {
            MSMixCmdSetConfig mixSetConfig = { };
            MSMixCmdSetMixingType setMSMixMixingType = { };
            MSMixCmdSetLfeEnable setSysMixLfeEnable = { };

            mixSetConfig.port = MOD_IN_PORT (0);
            if (_gMainAudioIndex < DEV_REN_NUM_DEC_IN)
            {
                if ((_gAudADMixPortEnable[0] == FALSE) && (_gAudADMixPortEnable[1] == FALSE)
                    && (gSysMixEnableSysPort == TRUE))
                    mixSetConfig.enable = FALSE;
                else
                    mixSetConfig.enable = TRUE;
            }
            else
            {
                if (gSysMixEnableSysPort == TRUE)
                    mixSetConfig.enable = FALSE;
                else
                    mixSetConfig.enable = TRUE;
            }
            mixSetConfig.sampling_frequency = LX_AUD_SAMPLING_FREQ_48_KHZ;
            mixSetConfig.num_of_channel = outputChannel;
            mixSetConfig.bit_per_sample = 32;
            if (_gAudADMixPortEnable[index] == TRUE)
                mixSetConfig.acmod = acmod;
            else
                mixSetConfig.acmod = 2;
            AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_CONFIG, allocMod_SYSMixer,
                sizeof (MSMixCmdSetConfig), &mixSetConfig);

            // set mixing type
            if ((_gAudADMixPortEnable[0] == TRUE) || (_gAudADMixPortEnable[1] == TRUE)
                || (gSysMixEnableSysPort == FALSE))
                setMSMixMixingType.mixingType = OFF;
            else
                setMSMixMixingType.mixingType = ON;

            AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_MIXING_TYPE, allocMod_SYSMixer,
                sizeof (MSMixCmdSetMixingType), &setMSMixMixingType);

            if (setMSMixMixingType.mixingType == ON)
            {
                setSysMixLfeEnable.port = MOD_IN_PORT (0);
                setSysMixLfeEnable.lfe_enable = FALSE;  // 0:FALSE
                AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_LFE_ENABLE, allocMod_SYSMixer,
                    sizeof (MSMixCmdSetLfeEnable), &setSysMixLfeEnable);
            }

            // should connect_metadata again to make changes applied.
            if (_gSetSysMixMixingType != setMSMixMixingType.mixingType)
            {
                AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, allocMod_SYSMixer);
                AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, allocMod_PCMRenderer);
            }
            _gSetSysMixMixingType = setMSMixMixingType.mixingType;
        }

        // set PCM Renderer
        {
            struct aud_decoder_info *pDecInfo;
            PcmRenCmdSetMDType setPcmRenMDType = { };
            PcmRenCmdSetChannelConfig setPcmRenChannelConfig = { };

            setPcmRenChannelConfig.inp_channel = outputChannel;
            setPcmRenChannelConfig.out_channel = outputChannel;
            AUDIO_IMC_SendCmdParam (PCMREN_CMD_SET_CHANNEL_CONFIG,
                allocMod_PCMRenderer, sizeof (PcmRenCmdSetChannelConfig), &setPcmRenChannelConfig);

            pDecInfo = KDRV_AUDIO_GetDecoderInfoIndex (_gMainAudioIndex);
            if (pDecInfo != NULL)
            {
                if (pDecInfo->decParam.codecType == LX_AUD_CODEC_AC3)
                    setPcmRenMDType.metadata_type = 0;  // 0 : DD or DD+
                else if (pDecInfo->decParam.codecType == LX_AUD_CODEC_AAC)
                    setPcmRenMDType.metadata_type = 1;  // 1 : AAC
                else if (pDecInfo->decParam.codecType == LX_AUD_CODEC_AC4)
                    setPcmRenMDType.metadata_type = 2;  // 2 : AC4
                else if (pDecInfo->decParam.codecType == LX_AUD_CODEC_MAT)
                    setPcmRenMDType.metadata_type = 3;  // 3 : MAT(Expected Schedule)
                else
                    setPcmRenMDType.metadata_type = 4;  // 4 : ETC(wav, nonMS12)
                AUDIO_IMC_SendCmdParam (PCMREN_CMD_SET_MD_TYPE,
                    allocMod_PCMRenderer, sizeof (PcmRenCmdSetMDType), &setPcmRenMDType);
            }
        }

        _AUDIO_SetEncoderParams (acmod, bIsATMOS);

        // set dap.
        if (gKdrvAudMS12Ver == LX_AUD_MS12_VERSION_V20)
        {
            DapCmdSetChannel setDapChannel;

            setDapChannel.nChannelInBuf = outputChannel;
            if (gDapVirtualizerMode == LX_AUD_MASTER_DAP_VIRTUALIZER_ON_2_0_2)
                setDapChannel.nChannelOutBuf = 4;
            else
                setDapChannel.nChannelOutBuf = 2;
            if (gbIsOTTEnabled == TRUE)
            {
                if (setMSMixConfig.acmod == DAP_ACMOD_5_1_2)
                    setDapChannel.ACModeInput = DAP_ACMOD_5_1_2;
                else
                    setDapChannel.ACModeInput = DAP_ACMOD_5_1;
            }
            else
                setDapChannel.ACModeInput = setMSMixConfig.acmod;

            AUDIO_IMC_SendCmdParam (DAP_CMD_SET_CHANNEL, allocMod_DAP, sizeof (DapCmdSetChannel),
                &setDapChannel);

            AUD_KDRV_DEBUG ("DAP inchannel:%d, acmod:%d.\n", setDapChannel.nChannelInBuf,
                setDapChannel.ACModeInput);
        }

        // set se.
        {
            SeCmdSetInpChannelConfig setSeInpChannelConfig = { };

            setSeInpChannelConfig.num_input_channels = gAudSeConfig.in_ch;

            if (gbDisabledATMOSNoti == TRUE)    // for LX_AUD_MS12_VERSION_V20_FLAVOR
            {
                if (setMSMixConfig.acmod > 7)
                    setSeInpChannelConfig.input_acmod = 7;
                else
                    setSeInpChannelConfig.input_acmod = setMSMixConfig.acmod;
            }
            else
                setSeInpChannelConfig.input_acmod = setMSMixConfig.acmod;
            AUDIO_IMC_SendCmdParam (SE_CMD_SET_INP_CH_CONFIG, gModSE,
                sizeof (SeCmdSetInpChannelConfig), &setSeInpChannelConfig);

            gAudSeConfig.acmod = setSeInpChannelConfig.input_acmod;

        }
        KDRV_AUDIO_SetAcmodPcmcvtPcmRen (setMSMixConfig.acmod);
    }
    else
    {
        if (index < DEV_REN_NUM_DEC_IN)
        {
            MSMixCmdSetConfig setMSMixConfig = { };
            if (_gMainAudioIndex < DEV_REN_NUM_DEC_IN)
                mixPort = 1;
            else
                mixPort = index;

            setMSMixConfig.port = mixPort;
            setMSMixConfig.enable = _gAudADMixPortEnable[index];
            setMSMixConfig.sampling_frequency = LX_AUD_SAMPLING_FREQ_48_KHZ;
            setMSMixConfig.num_of_channel = inputChannel;
            setMSMixConfig.bit_per_sample = 32;
            setMSMixConfig.acmod = acmod;
            if (_gAudADMixPortEnable[index] == TRUE)
                AUDIO_IMC_SendCmdParam (MSMIX_CMD_SET_CONFIG, allocMod_ADMixer,
                    sizeof (MSMixCmdSetConfig), &setMSMixConfig);
        }
    }

    if (index == _gMainAudioIndex)
    {
#ifdef RESTART_DDP_ENCODER
        if (_gCntConnectDDPEnc != 0)
        {
            AUDIO_IMC_SendCmd (ADEC_CMD_INIT, gModDDPEnc);
            AUDIO_IMC_SendCmd (ADEC_CMD_START, gModDDPEnc);
            AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, gModDDPEnc);
        }
        if (_gCntConnectAACEnc != 0)
        {
            AUDIO_IMC_SendCmd (ADEC_CMD_INIT, gModAACEnc);
            AUDIO_IMC_SendCmd (ADEC_CMD_START, gModAACEnc);
        }
#endif
        if (audioCodec != LX_AUD_CODEC_AAC)
        {
#ifdef MS12_RESTART_MIXER_RENDERER
            AUDIO_IMC_SendCmd (ADEC_CMD_INIT, allocMod_PCMRenderer);
            AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_PCMRenderer);
            AUDIO_IMC_SendCmd (ADEC_CMD_INIT, allocMod_SYSMixer);
            AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_SYSMixer);
            AUDIO_IMC_SendCmd (ADEC_CMD_INIT, allocMod_ADMixer);
            AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_ADMixer);
#endif
        }

#ifdef MS12_RESTART_MIXER_RENDERER
        if (_gCntConnectDDPEnc != 0)
            AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, allocMod_PCMRenderer);

        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, allocMod_SYSMixer);
        AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, allocMod_ADMixer);
#endif
    }

    if (index < DEV_REN_NUM_DEC_IN)
    {
        _gAudPcmRenderingInfo[index].samplingFreq = samplingFreq;
        _gAudPcmRenderingInfo[index].decInputChannel = decInputChannel;
        _gAudPcmRenderingInfo[index].acmod = acmod;
        _gAudPcmRenderingInfo[index].bIsATMOS = bIsATMOS;
    }

    AUD_KDRV_NOTI ("id:%d, sf:%d, inCh:%d, acmod:%d, ATMOS:%d.\n", index, samplingFreq,
        decInputChannel, acmod, bIsATMOS);

    return RET_OK;
}

/**
 * Start PCM Rendering for MS12.
 * @see
*/
void KDRV_AUDIO_StartPcmRendering (void)
{
    ADEC_MODULE_ID allocMod_ADMixer = gModADMixer;
    ADEC_MODULE_ID allocMod_SYSMixer = gModSYSMixer;
    ADEC_MODULE_ID allocMod_PCMRenderer = gModPcmRen;

#ifdef START_MSMIMXER_PCMREN
    AUDIO_IMC_SendCmd (ADEC_CMD_INIT, allocMod_PCMRenderer);
    AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_PCMRenderer);
    AUDIO_IMC_SendCmd (ADEC_CMD_INIT, allocMod_SYSMixer);
    AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_SYSMixer);
#endif // #ifdef START_MSMIMXER_PCMREN
    AUDIO_IMC_SendCmd (ADEC_CMD_INIT, allocMod_ADMixer);
    AUDIO_IMC_SendCmd (ADEC_CMD_START, allocMod_ADMixer);

    AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, allocMod_PCMRenderer);
    AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, allocMod_SYSMixer);
    AUDIO_IMC_SendCmd (ADEC_CMD_CONNECT_METADATA, allocMod_ADMixer);

    return;
}

/**
 * Stop PCM Rendering for MS12.
 * @see
*/
void KDRV_AUDIO_StopPcmRendering (void)
{
    ADEC_MODULE_ID allocMod_ADMixer = gModADMixer;
#ifdef START_MSMIMXER_PCMREN
    ADEC_MODULE_ID allocMod_SYSMixer = gModSYSMixer;
    ADEC_MODULE_ID allocMod_PCMRenderer = gModPcmRen;
#endif

    AUDIO_IMC_SendCmd (ADEC_CMD_STOP, allocMod_ADMixer);
#ifdef START_MSMIMXER_PCMREN
    AUDIO_IMC_SendCmd (ADEC_CMD_STOP, allocMod_SYSMixer);
    AUDIO_IMC_SendCmd (ADEC_CMD_STOP, allocMod_PCMRenderer);
#endif // #ifdef START_MSMIMXER_PCMREN
    return;
}

/**
 * Flush PCM Rendering for MS12.
 * @see
*/
void KDRV_AUDIO_FlushPcmRendering (void)
{
    ADEC_MODULE_ID allocMod_ADMixer = gModADMixer;
#ifdef START_MSMIMXER_PCMREN
    ADEC_MODULE_ID allocMod_SYSMixer = gModSYSMixer;
#endif

    ImcCmdFlushParam flushParam;

    memset (&flushParam, 0, sizeof (ImcCmdFlushParam));
    flushParam.num_of_port = 1;
    flushParam.port_list[0] = MOD_IN_PORT (0);

    AUDIO_IMC_SendCmdParam (ADEC_CMD_FLUSH, allocMod_ADMixer, sizeof (ImcCmdFlushParam),
        &flushParam);

#ifdef START_MSMIMXER_PCMREN
    AUDIO_IMC_SendCmdParam (ADEC_CMD_FLUSH, allocMod_SYSMixer, sizeof (ImcCmdFlushParam),
        &flushParam);
#endif //#ifdef START_MSMIMXER_PCMREN
    return;
}

BOOLEAN KDRV_AUDIO_GetDAPOnOff (void)
{
    if (g_DuringReset == TRUE || g_AudKdrv.bSuspended == TRUE)
    {
        if (AUDIO_WasDAPUsed () || AUDIO_WasAISEUsed ())
            return TRUE;
        else
            return FALSE;
    }
    else
    {
        if (AUDIO_IsDAPUsed () || AUDIO_IsAISEUsed ())
            return TRUE;
        else
            return FALSE;
    }
}

/** Get Video Output Info.
 *
 *  This function is used by lip sync control for Dolby Vision Certification.
 *
 */
static SINT32 AUDIO_GetVideoOutputInfo (LX_AUD_VIDEO_OUTPUT_STATUS_T * pVideoOutputInfo)
{
    /* Sanity Check */
    if (pVideoOutputInfo == NULL)
        return RET_ERROR;

    /* Set a default setting. */
    pVideoOutputInfo->stVideoOutputMode = LX_AUD_VIDEO_OUTPUT_60HZ_MODE;
    pVideoOutputInfo->bOLEDModel = FALSE;

    /* 60Hz 코드  */
    if (lx_board_opt () & LX_BOARD_OPT_DISP_60HZ)
        pVideoOutputInfo->stVideoOutputMode = LX_AUD_VIDEO_OUTPUT_60HZ_MODE;

    /* 120Hz 특화 코드 */
    if (lx_board_opt () & LX_BOARD_OPT_DISP_120HZ)
        pVideoOutputInfo->stVideoOutputMode = LX_AUD_VIDEO_OUTPUT_120HZ_MODE;

    /* OLED 특화 코드 */
    if (lx_board_opt () & LX_BOARD_OPT_OLED)
        pVideoOutputInfo->bOLEDModel = TRUE;
    else
        pVideoOutputInfo->bOLEDModel = FALSE;

    /* debug board option */
    AUD_KDRV_DEBUG ("BOARD OPTION\n");
    AUD_KDRV_DEBUG ("Panel : %s\n",
        (pVideoOutputInfo->stVideoOutputMode == LX_AUD_VIDEO_OUTPUT_60HZ_MODE) ? "60HZ" : "120HZ");
    AUD_KDRV_DEBUG ("OLED  : %d\n", pVideoOutputInfo->bOLEDModel);

    return RET_OK;
}

void KDRV_AUDIO_SetAllDelay (void)
{
    AUD_OUT_CTRL_MODULE_T *pOutCtrlMod = NULL;
    LX_AUD_MASTER_CONFIG_DELAY_T setDelayConfig;
    LX_AUD_MASTER_OUTPUT_T output = 0;

    for (output = 0; output < LX_AUD_MASTER_OUTPUT_MAX; output++)
    {
        setDelayConfig.output = output;
        pOutCtrlMod = &(_gMasterInfo.outCtrlMod[output]);
        setDelayConfig.ui32Delay = pOutCtrlMod->ui32Delay;
        AUDIO_SetDelay (&_gMasterInfo, &setDelayConfig);
    }

    return;
}

SINT32 _AUDIO_FaderUnderflowCb (void *_param, SINT32 _paramLen, void *_cbParam)
{
    int ren_port = MAX_IN_PORT;
    unsigned int mixer_port;
    unsigned int fader_uid = *(unsigned int *) _param;

    for (mixer_port = 0; mixer_port < MAX_IN_PORT; mixer_port++)
    {
        // admixer
        if (_gAudAdMixerConnectInfo[mixer_port].modFader == fader_uid)
        {
            mas_info ("find mixer port(%u) of underflow (fader=0x%X)\n", mixer_port, fader_uid);
            break;
        }
        // mix_d2
        if (_gAudMixer1ConnectInfo[mixer_port].modFader == fader_uid)
        {
            mas_info ("find mixer port(%u) of underflow (fader=0x%X)\n", mixer_port, fader_uid);
            break;
        }
    }
    if (mixer_port == MAX_IN_PORT)
    {
        mas_info ("not found mixer mort: fader=0x%X\n", fader_uid);
        return RET_ERROR;
    }

    if (mixer_port < DEV_DEC_NUM)
    {
        if (mixer_port == _gMainAudioIndex)
            ren_port = 0;
        else
        {
            if (_gMainAudioIndex < DEV_DEC_NUM)
                ren_port = 1;
            else
                ren_port = mixer_port;
        }
    }
    else
        ren_port = mixer_port;

    if (ren_port < DEV_DEC_NUM)
    {
        AUD_DEV_INFO_T *dev_info;

        dev_info = AUDIO_RM_GetDeviceIndex (ren_port, LX_AUD_DEV_TYPE_REN, LX_AUD_DEV_OUT_PCM);
        if (dev_info)
        {
            AUDIO_NotifyEvent (dev_info, LX_AUD_EVENT_UNDERFLOW);
        }
    }

    mas_noti ("Underflow: mixer_port=%u, ren_port=%d\n", mixer_port, ren_port);

    return RET_OK;
}

SINT32 KDRV_AUDIO_ConnectInputCtrlMixer (ADEC_MODULE_ID modInputCtrl, ADEC_MODULE_ID modMixer,
    UINT32 mixerPort)
{
    ADEC_MODULE_ID modFader = ADEC_MODULE_NOT_DEF;
    ADEC_MODULE_ID modDelay = ADEC_MODULE_NOT_DEF;
    int isNew = 0;
    SINT32 retVal;

    if (mixerPort >= MAX_IN_PORT)
    {
        AUD_KDRV_NOTI ("Invalid mixer's input port(%d)\n", mixerPort);
        return RET_INVALID_PARAMS;
    }

    if (modMixer == gModMixer0)
    {
        modFader = _gAudMixer0ConnectInfo[mixerPort].modFader;
        modDelay = _gAudMixer0ConnectInfo[mixerPort].modDelay;
    }
    else if (modMixer == gModMixer1)
    {
        modFader = _gAudMixer1ConnectInfo[mixerPort].modFader;
        modDelay = _gAudMixer1ConnectInfo[mixerPort].modDelay;
    }
    else if (modMixer == gModADMixer)
    {
        modFader = _gAudAdMixerConnectInfo[mixerPort].modFader;
        modDelay = _gAudAdMixerConnectInfo[mixerPort].modDelay;
    }
    else
    {
        AUD_KDRV_ERROR ("Unknown Mixer(%d)\n", modMixer);
        return RET_ERROR;
    }

    if (modFader == ADEC_MODULE_NOT_DEF)
        isNew = 1;
    else
        isNew = 0;

    if (isNew)
    {
        if (audio_use_new_delay)
        {
            if (modMixer == gModMixer0)
                modDelay = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_DELAY, ADEC_CORE_DSP1, "delay");
            else
                modDelay = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_DELAY, ADEC_CORE_DSP0, "delay");
            if (modDelay == ADEC_MODULE_NOT_DEF)
            {
                AUD_KDRV_ERROR ("AUDIO_RM_AllocNamedModule[%d] failed \n", ADEC_MOD_TYPE_DELAY);
                return RET_ERROR;
            }

            retVal = AUDIO_RM_AddModule (_gMasterInfo.alloc_dev, modDelay);
            if (retVal < RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_RM_AddModule(0x%x) failed(0x%x)!!!\n", modDelay, retVal);
                return RET_ERROR;
            }
        }

        if (modMixer == gModMixer0)
            modFader = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_FADER, ADEC_CORE_DSP1, "fader");
        else
            modFader = AUDIO_RM_AllocNamedModule (ADEC_MOD_TYPE_FADER, ADEC_CORE_DSP0, "fader");
        if (modFader == ADEC_MODULE_NOT_DEF)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_AllocNamedModule[%d] failed \n", ADEC_MOD_TYPE_FADER);
            return RET_ERROR;
        }

        /* register underflow event on fader module */
        AUDIO_IMC_RegisterNamedEvent (_gMasterInfo.alloc_dev, &_gMasterInfo,
            _AUDIO_FaderUnderflowCb, modFader, "underflow", IMC_ACTION_REPEAT);

        retVal = AUDIO_RM_AddModule (_gMasterInfo.alloc_dev, modFader);
        if (retVal < RET_OK)
        {
            AUD_KDRV_ERROR ("AUDIO_RM_AddModule(0x%x) failed(0x%x)!!!\n", modFader, retVal);
            return RET_ERROR;
        }

        if (audio_use_new_delay)
        {
            retVal =
                AUDIO_CM_ConnectModulePort (_gMasterInfo.alloc_dev, modDelay, MOD_OUT_PORT (0),
                modMixer, mixerPort);
            if (retVal < RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_ConnectModulePort(0x%x,0x%x) failed!!!\n", modDelay,
                    modMixer);
                return RET_ERROR;
            }

            retVal =
                AUDIO_CM_ConnectModulePort (_gMasterInfo.alloc_dev, modFader, MOD_OUT_PORT (0),
                modDelay, MOD_IN_PORT (0));
            if (retVal < RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_ConnectModulePort(0x%x,0x%x) failed!!!\n", modFader,
                    modMixer);
                return RET_ERROR;
            }
        }
        else
        {
            retVal =
                AUDIO_CM_ConnectModulePort (_gMasterInfo.alloc_dev, modFader, MOD_OUT_PORT (0),
                modMixer, mixerPort);
            if (retVal < RET_OK)
            {
                AUD_KDRV_ERROR ("AUDIO_CM_ConnectModulePort(0x%x,0x%x) failed!!!\n", modFader,
                    modMixer);
                return RET_ERROR;
            }
        }
    }

    retVal =
        AUDIO_CM_ConnectModulePort (_gMasterInfo.alloc_dev, modInputCtrl, MOD_OUT_PORT (0),
        modFader, MOD_IN_PORT (0));
    if (retVal < RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_ConnectModulePort(0x%x,0x%x) failed!!!\n", modInputCtrl,
            modFader);
        return RET_ERROR;
    }

    if (isNew && modFader != ADEC_MODULE_NOT_DEF)
    {
        AUDIO_IMC_SendCmd (ADEC_CMD_INIT, modFader);
        AUDIO_IMC_SendCmd (ADEC_CMD_START, modFader);
    }

    if (modMixer == gModMixer0)
    {
        _gAudMixer0ConnectInfo[mixerPort].modInputCtrl = modInputCtrl;
        _gAudMixer0ConnectInfo[mixerPort].modFader = modFader;
        _gAudMixer0ConnectInfo[mixerPort].modDelay = modDelay;
    }
    else if (modMixer == gModMixer1)
    {
        _gAudMixer1ConnectInfo[mixerPort].modInputCtrl = modInputCtrl;
        _gAudMixer1ConnectInfo[mixerPort].modFader = modFader;
        _gAudMixer1ConnectInfo[mixerPort].modDelay = modDelay;
    }
    else if (modMixer == gModADMixer)
    {
        _gAudAdMixerConnectInfo[mixerPort].modInputCtrl = modInputCtrl;
        _gAudAdMixerConnectInfo[mixerPort].modFader = modFader;
        _gAudAdMixerConnectInfo[mixerPort].modDelay = modDelay;
    }

    AUDIO_IMC_SetParam (modFader, "bypass=%d", false);

    return RET_OK;
}

SINT32 KDRV_AUDIO_DisconnectInputCtrlMixer (ADEC_MODULE_ID modInputCtrl, ADEC_MODULE_ID modMixer)
{
    ADEC_MODULE_ID modFader = ADEC_MODULE_NOT_DEF;
    UINT32 mixerPort;
    SINT32 retVal;

    if (modMixer == gModMixer0)
    {
        for (mixerPort = 0; mixerPort < MAX_IN_PORT; mixerPort++)
        {
            if (_gAudMixer0ConnectInfo[mixerPort].modInputCtrl == modInputCtrl)
                break;
        }

        if (mixerPort >= MAX_IN_PORT)
            return RET_ERROR;

        modFader = _gAudMixer0ConnectInfo[mixerPort].modFader;
    }
    else if (modMixer == gModMixer1)
    {
        for (mixerPort = 0; mixerPort < MAX_IN_PORT; mixerPort++)
        {
            if (_gAudMixer1ConnectInfo[mixerPort].modInputCtrl == modInputCtrl)
                break;
        }

        if (mixerPort >= MAX_IN_PORT)
            return RET_ERROR;

        modFader = _gAudMixer1ConnectInfo[mixerPort].modFader;
    }
    else if (modMixer == gModADMixer)
    {
        for (mixerPort = 0; mixerPort < MAX_IN_PORT; mixerPort++)
        {
            if (_gAudAdMixerConnectInfo[mixerPort].modInputCtrl == modInputCtrl)
                break;
        }

        if (mixerPort >= MAX_IN_PORT)
            return RET_ERROR;

        modFader = _gAudAdMixerConnectInfo[mixerPort].modFader;
    }
    else
    {
        AUD_KDRV_ERROR ("Unknown Mixer(%d)\n", modMixer);
        return RET_ERROR;
    }

    retVal = AUDIO_CM_DisconnectModules (modInputCtrl, modFader);
    if (retVal < RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_DisconnectModules(0x%x,0x%x) failed!!!\n", modInputCtrl,
            modFader);
        return RET_ERROR;
    }

    if (modMixer == gModMixer0)
        _gAudMixer0ConnectInfo[mixerPort].modInputCtrl = ADEC_MODULE_NOT_DEF;
    else if (modMixer == gModMixer1)
        _gAudMixer1ConnectInfo[mixerPort].modInputCtrl = ADEC_MODULE_NOT_DEF;
    else if (modMixer == gModADMixer)
        _gAudAdMixerConnectInfo[mixerPort].modInputCtrl = ADEC_MODULE_NOT_DEF;

    return RET_OK;
}

BOOLEAN KDRV_AUDIO_GetWiSAOnOff (void)
{
    return _gMasterInfo.soundBarStatus.ui32WisaSpkOnOff;
}


bool KDRV_AUDIO_IsSetSEDownmix (void)
{
    AUD_KDRV_NOTI ("gbSetSeDownmix : %s\n", (gbSetSeDownmix == true) ? "true" : "false");
    return gbSetSeDownmix;
}

extern bool AUDIO_IsSEUsed (void);
void KDRV_AUDIO_SetSeDownmix (BOOLEAN bSetSeDownmix)
{
    AUD_MASTER_INFO_T *pMasterInfo = &_gMasterInfo;
    ADEC_MODULE_ID connectModule;
    ADEC_MODULE_ID seModule = gModSE;

    AUD_MAS_LOCK ();

    if (gbSetSeDownmix != bSetSeDownmix)
        gbSeDownmixed = false;

    if (!AUDIO_IsDAPUsed () && !AUDIO_IsAISEUsed () && AUDIO_IsSEUsed ())
    {
        int retVal;
        SeCmdSetInpChannelConfig setSeInpChannelConfig = { };

        // Disconnect MIX or PCMREN to SE
        if (gbSetSeDownmix == true)
            connectModule = gModPcmRen;
        else
            connectModule = gModMixer0;

        retVal = AUDIO_CM_DisconnectModules (connectModule, seModule);
        if (retVal != RET_OK)
            mas_error ("AUDIO_CM_DisconnectModules(%d) failed\n", retVal);

        // Connect MIX or PCMREN to SE
        if (bSetSeDownmix == true)
        {
            connectModule = gModPcmRen;

            if (gbDisabledATMOSNoti == TRUE)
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
        }
        else
        {
            connectModule = gModMixer0;
            retVal =
                AUDIO_CM_ConnectModules (pMasterInfo->alloc_dev, connectModule, seModule,
                AUD_BUFFER_TYPE_NONE);
        }
        if (retVal != RET_OK)
            mas_error ("AUDIO_CM_ConnectModules(%d,%d) failed(%d)!!!\n",
                connectModule, seModule, retVal);

        if (bSetSeDownmix == true)
        {
            if (gbDisabledATMOSNoti == TRUE)
                setSeInpChannelConfig.num_input_channels = DEFAULT_SE_IN_6CH;
            else
                setSeInpChannelConfig.num_input_channels = DEFAULT_SE_IN_8CH;
        }
        else
            setSeInpChannelConfig.num_input_channels = SE_DOWNMIX_IN_CH;

        setSeInpChannelConfig.input_acmod = gAudSeConfig.acmod;
        AUDIO_IMC_SendCmdParam (SE_CMD_SET_INP_CH_CONFIG, gModSE,
            sizeof (SeCmdSetInpChannelConfig), &setSeInpChannelConfig);

        gAudSeConfig.in_ch = setSeInpChannelConfig.num_input_channels;
    }

    gbSetSeDownmix = bSetSeDownmix;
    AUD_MAS_UNLOCK ();

    mas_noti ("gbSetSeDownmix : %s\n", (gbSetSeDownmix == true) ? "true" : "false");
    return;
}

bool KDRV_AUDIO_IsSEDownmixed (void)
{
    AUD_KDRV_NOTI ("gbSEDownmixed : %s\n", (gbSeDownmixed == true) ? "true" : "false");
    return gbSeDownmixed;
}

void KDRV_AUDIO_EarcDmacIrq (UINT32 intStatus)
{
#ifdef HAVE_EARC
    MIXED_IP_AUDIO_ClearEarcInterrupt (intStatus);
#endif
    return;
}

EXPORT_SYMBOL (KDRV_AUDIO_EarcDmacIrq);

void KDRV_AUDIO_SeteAC3AtmosEncodeOn (bool bOn)
{
    DdpEncCmdSetLegacyDDPOut setLegacyDDPOut = { };

    setLegacyDDPOut.b_legacy_ddplus_out = bOn ? DDPENC_LEGACY_DDPOUT_OFF : DDPENC_LEGACY_DDPOUT_ON;
    AUDIO_IMC_SendCmdParam (DDPENC_CMD_SET_LEGACY_DDPLUS_OUT, gModDDPEnc,
        sizeof (DdpEncCmdSetLegacyDDPOut), &setLegacyDDPOut);

    gbeAC3AtmosEncodeOn = bOn;

    KDRV_AUDIO_SetDolbyDecoderParam ();

    _AUDIO_SetDdpEncoderParams (g_AudDDPEncoderMode, g_AudDDPEncoderAcmod, g_AudDDPEncoderAtmos);

    AUD_KDRV_NOTI ("gbeAC3AtmosEncodeOn : %s\n", gbeAC3AtmosEncodeOn ? "ON" : "OFF");
    return;
}

bool KDRV_AUDIO_IseAC3AtmosEncodeOn (void)
{
    AUD_MOD_INFO_T *pModInfo;
    AUD_STATUS_T status = AUD_STATUS_NONE;

    AUD_KDRV_NOTI ("gbeAC3AtmosEncodeOn : %s\n", gbeAC3AtmosEncodeOn ? "ON" : "OFF");

    pModInfo = AUDIO_RM_GetModuleInfo (gModDDPEnc);
    if (pModInfo != NULL)
        status = pModInfo->status;

    if (status == AUD_STATUS_START && g_AudDDPEncoderMode == DDPENC_MODE_DDP
        && gbeAC3AtmosEncodeOn == OFF)
        return false;
    else
        return true;
}

void KDRV_AUDIO_SE_SetFade (enum SE_FADE_MODE mode, unsigned int delay, unsigned int duration)
{
    SeCmdFade setSeFade = { };

    setSeFade.delay = delay;
    setSeFade.duration = duration;
    if (mode == SE_FADE_IN)
        AUDIO_IMC_SendCmdParam (SE_CMD_SET_FADE_IN, gModSE, sizeof (SeCmdFade), &setSeFade);
    else
        AUDIO_IMC_SendCmdParam (SE_CMD_SET_FADE_OUT, gModSE, sizeof (SeCmdFade), &setSeFade);

    return;
}

void KDRV_AUDIO_SetBypassFader (UINT32 mixerPort, UINT32 bOnOff)
{
    ADEC_MODULE_ID modFader0, modFader1, modFaderAD;

    if (mixerPort >= MAX_IN_PORT)
    {
        AUD_KDRV_NOTI ("Invalid mixer's input port(%d)\n", mixerPort);
        return;
    }

    modFader0 = _gAudMixer0ConnectInfo[mixerPort].modFader;
    modFader1 = _gAudMixer1ConnectInfo[mixerPort].modFader;
    modFaderAD = _gAudAdMixerConnectInfo[mixerPort].modFader;

    mas_debug ("fader:0x%x. mixport : %d\n", bOnOff, mixerPort);
    mas_debug ("0[0x%x] 1[0x%x] AD[0x%x]\n", modFader0, modFader1, modFaderAD);

    if (modFader0)
        AUDIO_IMC_SetParam (modFader0, "bypass=%d", bOnOff);
    if (modFader1)
        AUDIO_IMC_SetParam (modFader1, "bypass=%d", bOnOff);
    if (modFaderAD)
        AUDIO_IMC_SetParam (modFaderAD, "bypass=%d", bOnOff);

    return;
}
