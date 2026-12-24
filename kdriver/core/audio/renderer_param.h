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

/** @file audio_drv_renderer.h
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

#ifndef _RENDERER_PARAM_H_
#define _RENDERER_PARAM_H_

SINT32 AUDIO_InitRendererParam (AUD_RENDER_INFO_T * pRenInfo);
ADEC_MODULE_ID AUDIO_StartRenderer_InputCtrl (AUD_RENDER_INFO_T * pRenInfo,
    AUD_DEV_INFO_T * alloc_dev);
void AUDIO_StartRenderer_SetRTSMode (AUD_RENDER_INFO_T * pRenInfo,
    AUD_DEV_INFO_T * alloc_dev);
void AUDIO_StartRenderer_NoDelay (AUD_RENDER_INFO_T * pRenInfo, AUD_DEV_INFO_T * alloc_dev);
SINT32 AUDIO_StopRenderer_ClearLipsyncRegister (AUD_RENDER_INFO_T * pRenInfo,
    AUD_DEV_INFO_T * alloc_dev);
SINT32 _AUDIO_SetRendererParam_ES (AUD_RENDER_INFO_T * pRenInfo,
    AUD_DEV_INFO_T * pRenDevInfo);
SINT32 _AUDIO_SetRendererParam_PCM (AUD_RENDER_INFO_T * pRenInfo,
    AUD_DEV_INFO_T * pRenDevInfo);
BOOLEAN _AUDIO_IsMS12Codec (LX_AUD_CODEC_T codecType);
BOOLEAN _AUDIO_IsBlueToothOnOff (AUD_RENDER_INFO_T * pRenInfo);
BOOLEAN _AUDIO_IsDecDownmixOnOff (AUD_RENDER_INFO_T * pRenInfo);
void _AUDIO_UpdateDecInfo (LX_AUD_CODEC_T codecType, struct aud_renderer_info * pRenInfo,
    struct aud_decoder_info * pDecInfo);
void _AUDIO_EnableMSMixer (struct aud_renderer_info * info, BOOLEAN bEnable);
SINT32 _AUDIO_SetInputCtrlMute (struct aud_renderer_info * info, UINT32 mute);
SINT32 _AUDIO_SetOutputMute (struct aud_renderer_info * info, UINT32 mute);
SINT32 _AUDIO_SetBypassFader (struct aud_renderer_info * info, UINT32 bOnOff);
SINT32 _AUDIO_SetProtectMode (struct aud_renderer_info * info, UINT32 bOnOff);

SINT32 _AUDIO_SetBasetime (struct aud_renderer_info * info,
    LX_AUD_RENDER_PARAM_BASETIME_T * pParamBasetime);
SINT32 AUDIO_SetBasetime (struct aud_renderer_info * info,
    LX_AUD_RENDER_PARAM_BASETIME_T * pParamBasetime);
SINT32 _AUDIO_SetEaseVolume (struct aud_renderer_info * info, UINT32 volume, UINT32 duration,
    LX_AUD_EASE_TYPE_T easeType);
SINT32 AUDIO_SetEaseVolume (struct aud_renderer_info * info, UINT32 volume, UINT32 duration,
    LX_AUD_EASE_TYPE_T easeType);
SINT32 AUDIO_SetLipsync (struct aud_renderer_info * info,
    LX_AUD_RENDER_PARAM_LIPSYNC_T * pParamLipsync);
SINT32 AUDIO_SetLipsyncConfig (struct aud_renderer_info * info,
    LX_AUD_RENDER_CONFIG_LIPSYNC_T * pConfigLipsync);
SINT32 AUDIO_SetClockType (struct aud_renderer_info * info,
    LX_AUD_RENDER_CLK_TYPE_T clockType);
SINT32 AUDIO_SetRTSParam (struct aud_renderer_info * info,
    LX_AUD_RENDER_RTS_PARAM_T * pRTSParam);
SINT32 AUDIO_SetTrickPlayMode (struct aud_renderer_info * info, UINT32 trickSpeed);
SINT32 AUDIO_SetNodelayParam (struct aud_renderer_info * info,
    LX_AUD_RENDER_PARAM_NODELAY_T * pParamNodelay);
SINT32 AUDIO_SetProtectMode (struct aud_renderer_info * info, UINT32 bOnOff);
SINT32 AUDIO_SetChannelVolume (struct aud_renderer_info * info,
    LX_AUD_RENDER_CH_VOLUME_T * pChVol);
SINT32 _AUDIO_GetEaseVolume (struct aud_renderer_info * info, UINT32 * pEaseVolume);
SINT32 AUDIO_GetEaseVolume (struct aud_renderer_info * info, UINT32 * pEaseVolume);
SINT32 AUDIO_SetMixerAcmod (struct aud_renderer_info * info, UINT32 * pAcmod);
SINT32 _AUDIO_SetRendererParam (struct aud_renderer_info * info,
    LX_AUD_RENDER_PARAM_T * pParamCodec);
SINT32 _AUDIO_SetLipsync (struct aud_renderer_info * info,
    LX_AUD_RENDER_PARAM_LIPSYNC_T * pParamLipsync);
SINT32 _AUDIO_SetClockType (struct aud_renderer_info * info,
    LX_AUD_RENDER_CLK_TYPE_T clockType);
SINT32 _AUDIO_EnableLipsync (struct aud_renderer_info * info, UINT32 bOnOff);
SINT32 _AUDIO_SetTrickPlayMode (struct aud_renderer_info * info, UINT32 trickMode);

SINT32 _AUDIO_SetInputCtrlVolume (struct aud_renderer_info * info, UINT32 volume);
SINT32 AUDIO_SetInputCtrlVolume (struct aud_renderer_info * info, UINT32 volume);
SINT32 _AUDIO_SetInputCtrlDelay (struct aud_renderer_info * info, UINT32 delay);
SINT32 AUDIO_SetInputCtrlMute (struct aud_renderer_info * info, UINT32 mute);
SINT32 AUDIO_SetInputCtrlDelay (struct aud_renderer_info * info, UINT32 delay);

SINT32 AUDIO_GetRtsQueueInfo (struct aud_renderer_info * info, LX_AUD_RENDER_RTS_QUEUE_INFO_T *pRtsQueuedByte);

SINT32 AUDIO_SetPcmMultiChannel (struct aud_renderer_info * info, UINT32 multi_ch);

#endif /* _RENDERER_PARAM_H_ */

