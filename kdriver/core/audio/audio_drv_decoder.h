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



/** @file audio_drv_decoder.h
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

#ifndef _AUDIO_DRV_DECODER_H_
#define _AUDIO_DRV_DECODER_H_

#include <linux/kernel.h>

#include "audio_drv.h"
#include "audio_drv_hal_mixedIP.h"
#include "audio_kapi_decoder.h"
#include "audio_drv_manager.h"
#include "audio_buffer.h"

#define SIF_INPUT_ERROR_CHECK_COUNT         4   //32 * 4 = 128 samples.

/**
* MS10DDT Types of channel modes를 정의한 enum.
*/
typedef enum __MS10DDT_CHANNEL_MODE
{
    _MS10DDT_CHANNELMODE_UNDEFINED = 0,
    _MS10DDT_CHANNELMODE_MONO,
    _MS10DDT_CHANNELMODE_PARAMETRIC_STEREO,
    _MS10DDT_CHANNELMODE_DUAL_CHANNEL,
    _MS10DDT_CHANNELMODE_STEREO,
    _MS10DDT_CHANNELMODE_3_CHANNEL_FRONT,
    _MS10DDT_CHANNELMODE_3_CHANNEL_SURR,
    _MS10DDT_CHANNELMODE_4_CHANNEL_2SURR,
    _MS10DDT_CHANNELMODE_4_CHANNEL_1SURR,
    _MS10DDT_CHANNELMODE_5_CHANNEL,
    _MS10DDT_CHANNELMODE_6_CHANNEL,              ///< Not supported
    _MS10DDT_CHANNELMODE_7_CHANNEL,              ///< Not supported
    _MS10DDT_CHANNELMODE_2_1_STEREO,
    _MS10DDT_CHANNELMODE_3_1_CHANNEL_FRONT,
    _MS10DDT_CHANNELMODE_3_1_CHANNEL_SURR,
    _MS10DDT_CHANNELMODE_4_1_CHANNEL_2SURR,
    _MS10DDT_CHANNELMODE_4_1_CHANNEL_1SURR,
    _MS10DDT_CHANNELMODE_5_1_CHANNEL,
    _MS10DDT_CHANNELMODE_6_1_CHANNEL,             ///< Not supported
    _MS10DDT_CHANNELMODE_7_1_CHANNEL              ///< Not supported
} MS10DDT_CHANNEL_MODE_T;

/**
 * AUDIO DECODER Index.
 */
 typedef enum
{
    AUD_DECODER_0,
    AUD_DECODER_1,
} AUD_DECODER_ID_T;

/**
 * AUDIO DECODER Output Type.
 */
typedef enum
{
    DEC_OUT_TYPE_6CH_BYPASS         = 0,
    DEC_OUT_TYPE_6CH_DOWNMIX        = 1,
    DEC_OUT_TYPE_8CH_BYPASS_DOWNMIX = 2,
} AUD_DECODER_OUTPUT_TYPE_T;

/**
 * AUDIO DECODER Decoding Parameter.
 */
struct aud_decoder_info
{
    struct list_head                list;

    UINT32                          ui32AllocDev;
    LX_AUD_DECODER_PARAM_T          decParam;
    LX_AUD_DECODER_PARAM_EXT_T      decParamExt;
    LX_AUD_DECODER_MODE_T           decMode;
    LX_AUD_DECODED_INFO_T           decodedInfo;
    LX_AUD_DECODED_STATUS_T         decodedStatus;
    LX_AUD_DECODER_OUT_MODE_T       decOutMode;
    UINT64                          ui64Timestamp[CPB_AUI_INDEX_COUNT];
    AUD_STATUS_T                    status;
    UINT32                          bClosed;
    UINT32                          bResetting;
    UINT32                          decIsDecodable;
    BOOLEAN                         bBufferRepeat;      ///< The status of buffer repeat is set previously.
    UINT32                          ui32ChannelNum;     ///< The decoded number of channel of original ES.
    BOOLEAN                         bSpdifESAvail;      ///< Whether SPDIF ES output is available or not.
    LX_AUD_CODEC_DETAIL_T           codecDetailType;    ///< Audio Codec Type Detail Info.
    UINT32                          ui32SifInputError;  ///< The SIF Input Data Error Count.
    LX_AUD_DEC_MEDIA_INFO_T         decMediaInfo;       ///< for debuging gstreamer.
    UINT32                          acmod;              ///< audio codec mode.
    LX_AUD_DEC_SET_LANG_CODE_T      firstLang;          ///< first audio language code for AC4
    LX_AUD_DEC_SET_LANG_CODE_T      secondLang;         ///< secodn audio language code for AC4
    LX_AUD_AD_TYPE_T                adType;             ///< audio description type for AC4
    BOOLEAN                         adEnable;           ///< audio description enable for AC4
    BOOLEAN                         priorAdType;        ///< prioritize audio description type for AC4
    UINT32                          presGroupIndex;     ///< presentation group index for AC4
    UINT32                          default_prl;        ///< default prl for AAC/HE-AAC
    UINT32                          dolby_drc_mode;
#define MAX_LENGTH_OF_DSI	64
    UINT8                           DSI[MAX_LENGTH_OF_DSI];

#ifdef SUPPORT_MPEGH_UI_PARAM
    phys_addr_t                     physAddrMpeghUI;
    void                            *virtAddrMpeghUI;
    UINT32                          offsetOfSetMpeghUI;
    UINT32                          sizeOfGetMpeghUI;
#endif
    LX_AUD_SAMPLING_FREQ_T          hdmiInputClock;
    int                             hdmiOutputDataDropPort;
    BOOLEAN                         hdmiOutputDataDropOnOff;
    LX_AUD_CLOCK_SRC_T              inputClockSrc;
    AUD_INT_T                       inputInt;

    UINT32                          decodedCount;
    UINT32                          overflowCount;
    BOOLEAN                         bFlushing;

    struct aud_dev_info             *alloc_dev;
};

int     KDRV_AUDIO_DecoderInit (void);

int     KDRV_AUDIO_OpenDecoder (struct inode *inode, struct file *filp);
int     KDRV_AUDIO_CloseDecoder (struct inode *inode, struct file *filp);
long    KDRV_AUDIO_IoctlDecoder (struct file *filp, unsigned int cmd, unsigned long arg);
#ifdef CONFIG_COMPAT
long    KDRV_AUDIO_CompatIoctlDecoder(struct file *filp, unsigned int cmd, unsigned long arg);
#endif
unsigned int KDRV_AUDIO_PollDecoder (struct file *, struct poll_table_struct *);

void    KDRV_AUDIO_ResetDecoder(void);
void    KDRV_AUDIO_ResetDecoderParam(void);
void    KDRV_AUDIO_RestartDecoder(void);
SINT32  KDRV_AUDIO_GetDecodedInfo(LX_AUD_GET_DECODED_INFO_T *pDecodedInfo);
void    KDRV_AUDIO_DestroyDecLib(void);
struct aud_decoder_info * KDRV_AUDIO_GetDecoderInfo(struct aud_dev_info *alloc_dev);
struct aud_decoder_info * KDRV_AUDIO_GetDecoderInfoIndex(int index);
SINT32 KDRV_AUDIO_BufferInitDec (struct aud_decoder_info * info);
SINT32 AUDIO_DecSetUpdatedWork (struct aud_decoder_info *info, struct work_struct *work);


SINT32 AUDIO_InitDecoder(struct aud_decoder_info * info);
SINT32 AUDIO_StartDecoder(struct aud_decoder_info * info);
SINT32 AUDIO_StopDecoder(struct aud_decoder_info * info);
SINT32 AUDIO_FlushDecoder(struct aud_decoder_info * info);

SINT32 AUDIO_GetDecStartInfo(AUD_DEV_INFO_T * alloc_dev, UINT32 *pStarted);
BOOLEAN KDRV_AUDIO_GetDecoderSpdifBypass(UINT32 index);

SINT32 KDRV_AUDIO_SetDecoderDeGain (LX_AUD_SET_DE_GAIN_T * pDeGain);
#ifdef SUPPORT_MPEGH_UI_PARAM
SINT32 KDRV_AUDIO_SetUIParam_MPEGH (UINT32 index, LX_AUD_DECODER_UI_PARAM_T * pUIParam);
SINT32 KDRV_AUDIO_GetUIParam_MPEGH (UINT32 index, LX_AUD_DECODER_UI_PARAM_T * pUIParam);
#endif
SINT32 KDRV_AUDIO_SetInputClockSrc (UINT32 index, BOOLEAN useWallClock);
SINT32 AUDIO_SetDecoderMode (struct aud_decoder_info *info, LX_AUD_DECODER_MODE_T * pDecMode);
SINT32 AUDIO_SetDecoderPresentFirstLang (struct aud_decoder_info *info,
    LX_AUD_DEC_SET_LANG_CODE_T * pLangCode);
SINT32 AUDIO_SetDecoderPresentSecondLang (struct aud_decoder_info *info,
    LX_AUD_DEC_SET_LANG_CODE_T * pLangCode);
SINT32 AUDIO_SetDecoderAdEnable (struct aud_decoder_info *info,
    LX_AUD_DEC_SET_AD_ENABLE_T * pAdEnable);
SINT32 AUDIO_SetDecoderAdType (struct aud_decoder_info *info, LX_AUD_DEC_SET_AD_TYPE_T * pAdType);
SINT32 AUDIO_SetDecoderPriorAdType (struct aud_decoder_info *info, LX_AUD_DEC_SET_PRIOR_AD_TYPE_T * pPriorAdType);
SINT32 AUDIO_SetDecoderPresentGroupIndex (struct aud_decoder_info *info, UINT32 group_index);
SINT32 AUDIO_SetDecoderOutMode (struct aud_decoder_info *info,
    LX_AUD_DECODER_OUT_MODE_T outMode);
SINT32 AUDIO_GetDecodedStatus (struct aud_decoder_info *info,
    LX_AUD_DECODED_STATUS_T * pDecodedStatus);

SINT32 AUDIO_SetDecoderParamExt (struct aud_decoder_info *info,
    LX_AUD_DECODER_PARAM_EXT_T * pDecParamExt);
SINT32 AUDIO_SetDecoderGapInfo (struct aud_decoder_info *info, LX_AUD_GAP_INFO_T * pGapInfo);
SINT32 AUDIO_SetDefaultPrl (struct aud_decoder_info *info, UINT32 default_prl);
SINT32 AUDIO_SetDolbyDrcMode (struct aud_decoder_info * info, UINT32 drc_mode);
void AUDIO_SetTPOutputDataDrop (struct aud_decoder_info *info, BOOLEAN on_off);
void KDRV_AUDIO_SetHDMIOutputDataDrop (UINT32 index, BOOLEAN bOnOff, int outputPort);
void KDRV_AUDIO_SetDolbyDecoderParam (void);
void AUDIO_SetDecoderAssociateAudioVolume (struct aud_decoder_info * info, int mix_balance);
#endif /* _AUDIO_DRV_DECODER_H_ */

