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

#ifndef _AUDIO_DRV_RENDERER_H_
#define _AUDIO_DRV_RENDERER_H_

#include <linux/kernel.h>

#include "audio_kapi_renderer.h"
#include "audio_drv_manager.h"


#define AUD_RENDER_CONNECT_NUM  5

#undef AUD_RENDER_TIME_STAMP

#define AUD_INPUTCTRL_DEFAULT_VOLUME    0x00800000
#define AUD_INPUTCTRL_DEFAULT_DELAY     0

#define SYSTEM_SOUND_INDEX			3       // for MS12 certification
#define UI_SOUND_INDEX			    4       // for MS12 certification

#define AUD_REN_GAIN_0DB			0x00800000

// A/V Lipsync
#define TIMESTAMP_MASK			0x0FFFFFFF
#define TIMESTAMP_MASK_NO_PCR		0x7FFFFFFF

/**
 * AUDIO Renderer Connect Information.
 */
typedef struct
{
    LX_AUD_DEV_TYPE_T   devType;
    struct aud_dev_info *connect_dev;
} AUD_RENDER_CONNECT_T;

/**
 * AUDIO Renderer Information.
 */
struct aud_renderer_info {
    struct list_head                    list;
    bool                                free_on_close;          ///< used in alsa driver
    UINT32                              ui32AllocDev;

    LX_AUD_RENDER_PARAM_T               renderParam;
    LX_AUD_RENDER_PARAM_LIPSYNC_T       renderLipsync;
    LX_AUD_RENDERED_STATUS_T            renderStatus;
    LX_AUD_RENDER_CLK_TYPE_T            renderClockType;
    LX_AUD_RENDER_PARAM_BASETIME_T      renderBasetime;         ///< basetime for lipsync

    AUD_RENDER_CONNECT_T                renderConnect[AUD_RENDER_CONNECT_NUM];  ///< For Reset Recovery

    UINT32                              ui32MixerPort;          ///< mixer port
    AUD_STATUS_T                        status;                 ///< AUD_STATUS_T
    BOOLEAN                             bStartCalled;
    UINT32                              bClosed;
    UINT32                              bResetting;
    UINT32                              bLipsyncOnOff;
    UINT32                              ui32Volume;
    UINT32                              ui32LeftVolume;
    UINT32                              ui32RightVolume;
    UINT32                              ui32ConnectNum;         ///< For Reset Recovery

    BOOLEAN                             bBufferRepeat;          ///< The status of buffer repeat is set previously.
    LX_AUD_RENDER_PARAM_NODELAY_T       renderNodelay;
    UINT32                              ui32Delay;              ///< delay ms.
    LX_AUD_RENDER_RTS_PARAM_T           rtsParam;               ///< the setting of RTS module
    UINT32                              ui32InputCtrlDelay;     ///< input control delay
    LX_AUD_TRICK_MODE_T                 trickMode;              ///< trick mode
    UINT32                              trickSpeed;             ///< trick speed

#ifdef AUD_RENDER_TIME_STAMP
    UINT64                              ui64Timestamp[MPB_AUI_INDEX_COUNT];
#endif
    UINT32                              bProtectMode;           ///< input control protect mode for ES lipsync.
    LX_AUD_REN_MEDIA_INFO_T             renMediaInfo;           ///< for debuging gstreamer.
    LX_AUD_CODEC_T                      decCodecType;           ///< decoder codec for MS12.
    UINT32                              decChannelMode;         ///< decoder acmod for MS12.
    UINT32                              decLfeEnable;           ///< decoder lfe_enable.
    UINT32                              decInputChannel;        ///< decoder input channel number.
    UINT32                              decATMOS;               ///< decoder ATMOS for MS12.
    UINT32                              bPresentStart;          ///< Render Present Start Flag.
    UINT32                              bStartedCtrlSrcDAP;     ///< CtrlSrc for DAP is started or not.
    BOOLEAN                             bPcmMultiChannel;
    struct aud_dev_info                 *alloc_dev;
};
typedef struct aud_renderer_info AUD_RENDER_INFO_T;

/**
 * AUDIO Renderer Input Control Information.
 */
struct aud_renderer_input_ctrl {
    UINT32              ui32InputCtrlVolume;
    UINT32              ui32InputCtrlMute;
    UINT32              ui32InputCtrlDelay;
    UINT32              ui32OutputMute;
};
typedef struct aud_renderer_input_ctrl AUD_RENDER_INPUT_CTRL_T;

int     KDRV_AUDIO_OpenRenderer(struct inode *inode, struct file *filp);
int     KDRV_AUDIO_CloseRenderer(struct inode *inode, struct file *filp);
long    KDRV_AUDIO_IoctlRenderer(struct file *filp, unsigned int cmd, unsigned long arg );
#ifdef CONFIG_COMPAT
long    KDRV_AUDIO_CompatIoctlRenderer(struct file *filp, unsigned int cmd, unsigned long arg );
#endif
unsigned int KDRV_AUDIO_PollRenderer (struct file *filp, struct poll_table_struct *pt);

void    KDRV_AUDIO_ResetRenderer(void);
void    KDRV_AUDIO_ResetRendererParam(void);
void    KDRV_AUDIO_RestartRenderer(void);
void    KDRV_AUDIO_RedemandDecodedNotiRenderer(void);

int AUDIO_RenSetUpdatedWork (struct aud_renderer_info * info, struct work_struct * work);

SINT32 AUDIO_StartRenderer (struct aud_renderer_info * info);
SINT32 AUDIO_StopRenderer (struct aud_renderer_info * info);
SINT32 AUDIO_FlushRenderer (struct aud_renderer_info * info);
SINT32 AUDIO_FeedRen (struct aud_renderer_info * info, LX_AUD_RENDER_FEED_T * pRenFeed);
SINT32 AUDIO_FeedRenBlocking (struct aud_renderer_info * info, LX_AUD_RENDER_FEED_T * pRenFeed);
SINT32 AUDIO_SetRendererParam (struct aud_renderer_info * info, LX_AUD_RENDER_PARAM_T * pParamCodec);
SINT32 AUDIO_ConnectRenderer (struct aud_renderer_info * info, struct aud_dev_info * connect_dev);
SINT32 AUDIO_ConnectRenderer_Bypass (struct aud_renderer_info * info, struct aud_dev_info * connect_dev, SINT32 size, SINT32 transbyte);
SINT32 AUDIO_DisconnectRenderer (struct aud_renderer_info * info, struct aud_dev_info * connect_dev);
struct aud_renderer_info *AUDIO_OpenRenderer (struct aud_renderer_info * info, UINT32 devIndex, bool es_ren);
SINT32 AUDIO_CloseRenderer (struct aud_renderer_info * info);
SINT32 AUDIO_GetRenderedStatus (struct aud_renderer_info * info, LX_AUD_RENDERED_STATUS_T * pRenderedStatus);
SINT32 AUDIO_GetUnlockedRenderedStatus (struct aud_renderer_info * info, LX_AUD_RENDERED_STATUS_T * pRenderedStatus);
SINT32 AUDIO_EnableLipsync (struct aud_renderer_info * info, UINT32 bOnOff);
SINT32 AUDIO_GetRenderDelay (struct aud_dev_info * dev, UINT32 *pDelay);
SINT32 AUDIO_SetInputCtrlVolume (struct aud_renderer_info * info, UINT32 volume);
SINT32 AUDIO_SetInputCtrlVolumeWithDb (struct aud_renderer_info * info, UINT32 volume, SINT32 dbVolume);
SINT32 AUDIO_SetInputCtrlMute (struct aud_renderer_info * info, UINT32 mute);
SINT32 AUDIO_SetInputCtrlDelay (struct aud_renderer_info * info, UINT32 delay);
SINT32 AUDIO_GetLipsyncOnOff (struct aud_dev_info * dev, BOOLEAN *pbLipsyncOnOff);
SINT32 AUDIO_GetRenStartInfo (struct aud_dev_info * dev, UINT32 *pStarted);
SINT32 AUDIO_SetEaseVolume (struct aud_renderer_info * info, UINT32 volume, UINT32 duration, UINT32 easeType);
SINT32 KDRV_AUDIO_BufferInitRen (struct aud_renderer_info * info);

struct aud_renderer_info * KDRV_AUDIO_GetRendererInfo(struct aud_dev_info *dev);
struct aud_renderer_info * KDRV_AUDIO_GetRendererInfoIndex(int index);
AUD_RENDER_INPUT_CTRL_T  * KDRV_AUDIO_GetInputCtrl(unsigned int index);

void    KDRV_AUDIO_EnableMSMixer(UINT32 index, BOOLEAN bEnable);
void    KDRV_AUDIO_ConnectRenderer_Master(UINT32 index, struct aud_dev_info * connect_dev);
void    KDRV_AUDIO_DisconnectRenderer_Master(UINT32 index, struct aud_dev_info * connect_dev);
void    KDRV_AUDIO_StartCtrlSrcDAP (UINT32 index);
void    KDRV_AUDIO_StopCtrlSrcDAP (UINT32 index);
void KDRV_AUDIO_UpdateRendererDecInfo (UINT32 index);

void KDRV_AUDIO_StopRenderer (UINT32 index, LX_AUD_DEV_OUT_TYPE_T devOutType);
void KDRV_AUDIO_FlushRenderer (UINT32 index, LX_AUD_DEV_OUT_TYPE_T devOutType);
void KDRV_AUDIO_StartRenderer (UINT32 index, LX_AUD_DEV_OUT_TYPE_T devOutType);
void KDRV_AUDIO_SetInputCtrlVolume (UINT32 index, UINT32 volume);
void KDRV_AUDIO_SetInputCtrlVolumeWithDb (UINT32 index, UINT32 volume, SINT32 dbVolume);
int KDRV_AUDIO_GetEaseVolume (int index);
void KDRV_AUDIO_SetEaseVolume (UINT32 index, UINT32 volume, UINT32 duration, UINT32 easeType);
void KDRV_AUDIO_SetInputCtrlMute (UINT32 index, UINT32 mute, LX_AUD_DEV_OUT_TYPE_T devOutType);
void KDRV_AUDIO_SetInputCtrlDelay (UINT32 index, UINT32 delay, LX_AUD_DEV_OUT_TYPE_T devOutType);
void KDRV_AUDIO_SetRenBypassFader (UINT32 bOnOff);
SINT32 KDRV_AUDIO_GetRenderDecodedInfo (LX_AUD_GET_DECODED_INFO_T * pDecodedInfo);
void KDRV_AUDIO_SetOutputMute (UINT32 index, UINT32 mute);
ADEC_CORE_TYPE KDRV_AUDIO_GetRendererCore (struct aud_dev_info *alloc_dev);
void KDRV_AUDIO_SetLowLatencyMode (UINT32 index, UINT32 bOnOff);

SINT32 AUDIO_GetPresentedPTS (struct aud_renderer_info *info, UINT32 * pPresentedPTS);
SINT32 AUDIO_SetRendererGapInfo (struct aud_renderer_info *info, LX_AUD_GAP_INFO_T * pGapInfo);

void AUDIO_RenSetBasetime_Ipc(unsigned int index, unsigned int clockBaseTime, unsigned int streamBaseTime, bool isSet);
#endif /* _AUDIO_DRV_RENDERER_H_ */

