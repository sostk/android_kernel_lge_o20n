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



/** @file alsa_platform.c
 *
 *  This is alsa platform driver.
 *
 *  @author	Won Chang Shin(wonchang.shin@lge.com)
 *  @version	0.1
 *  @date	2013.03.20
 *  @note	The functions for alsa platform driver.
 *
 *  @{
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/kthread.h>
#include <linux/sched.h>
#include <linux/workqueue.h>
#include <linux/proc_fs.h>
#include <asm/uaccess.h>
#include <sound/soc.h>
#include <sound/pcm.h>
#include <sound/pcm_params.h>

#include "os_util.h"
#include "base_device.h"
#include "debug_util.h"

#include "audio_drv.h"
#include "audio_kapi_decoder.h"
#include "audio_kapi_renderer.h"
#include "audio_kapi_capturer.h"
#include "audio_drv_manager.h"
#include "audio_drv_decoder.h"
#include "audio_drv_renderer.h"
#include "audio_drv_master.h"
#include "audio_drv_hal.h"
#include "audio_drv_capturer.h"
#include "audio_drv_encoder.h"

#include "alsa_platform.h"
#include "linux/linuxtv-ext-ver.h"
#include "linux/alsa-ext/alsa-ext-common.h"
#include "linux/alsa-ext/alsa-ext-direct.h"
#include "linux/alsa-ext/alsa-ext-aenc.h"
#include "linux/alsa-ext/alsa-ext-sndout.h"

#include "alsa_decoder.h"

#include "log.h"

logm_define (aud_alsa, log_level_noti);
#define trace(fmt,args...)  logm_trace(aud_alsa,fmt,##args)
#define debug(fmt,args...)  logm_debug(aud_alsa,fmt,##args)
#define info(fmt,args...)   logm_info(aud_alsa,fmt,##args)
#define noti(fmt,args...)   logm_noti(aud_alsa,fmt,##args)
#define warn(fmt,args...)   logm_info(aud_alsa,fmt,##args)
#define error(fmt,args...)  logm_error(aud_alsa,fmt,##args)

//define for audio ALSA Buffer size
#define ALSA_BUFFER_BYTES_MAX   (PAGE_SIZE * 4) //16384
#define ALSA_PERIOD_BYTES_MAX   (PAGE_SIZE)     // 4096

#define ALSA_PRINT_DURATION	    5   //seconds

#define MAX_COUNT_RECOVERY      3

#define ALSA_DEC_DEV_ID         8

#define SIZE_OF_AENC_DATA_T (sizeof (aenc_data_t))

#define ALSA_CAP_BT_HW_NUM      10
#define ALSA_CAP_FORMAT   SNDRV_PCM_FMTBIT_S16_LE
#define ALSA_CAP_CHANNEL  2
#define ALSA_CAP_FRAME_NUM (snd_pcm_format_width(ALSA_CAP_FORMAT) * 8 * ALSA_CAP_CHANNEL)

#ifndef __devinit
# define __devinit
#endif
#ifndef __devexit
# define __devexit
#endif
#ifndef __devexit_p
# define __devexit_p
#endif

extern LX_AUD_KDRV_T g_AudKdrv;

// ALSA dump
extern struct mutex _gAlsaSema;
extern UINT8 *gAlsaMemBuf;
extern BOOLEAN gbAlsaDumpEnable;
extern UINT32 gAlsaWriteSize;
extern UINT32 gAlsaDevice;
extern UINT32 gAlsaWriteOffset;

extern bool gbUseNewModule;
extern bool gbUseDsp0NewModule;
extern bool gbUseDsp1NewModule;

extern int AUDIO_OpenDecoder (struct aud_decoder_info *info, UINT32 devIndex);
extern int AUDIO_CloseDecoder (struct aud_decoder_info *info);
extern struct aud_decoder_info *kcontrol_decoder_open (int index);
extern SINT32 kcontrol_decoder_close (struct aud_decoder_info *decoder_info);
extern SINT32 AUDIO_SetDecoderParam (struct aud_decoder_info *info,
    LX_AUD_DECODER_PARAM_T * pDecParam);
extern SINT32 AUDIO_FeedDec (struct aud_decoder_info *info, LX_AUD_DECODER_FEED_T * pDecFeed);
extern bool sndout_output_connected_any (common_output_ext_type_t output);
extern int sndout_get_main_audio_master_index (void);
extern void sndout_adjust_audio_guidance_gain (int master_index);
extern int sndout_get_alsa_low_latencyinfo (common_input_ext_type_t input_type, int input_port);

static int lg115x_pcm_open (struct snd_pcm_substream *substream);
static int lg115x_pcm_close (struct snd_pcm_substream *substream);
static int lg115x_pcm_lib_ioctl (struct snd_pcm_substream *substream, unsigned int cmd, void *arg);
static int lg115x_pcm_hw_params (struct snd_pcm_substream *substream,
    struct snd_pcm_hw_params *params);
static int lg115x_pcm_hw_free (struct snd_pcm_substream *substream);
static int lg115x_pcm_prepare (struct snd_pcm_substream *substream);
static int lg115x_pcm_trigger (struct snd_pcm_substream *substream, int cmd);
static snd_pcm_uframes_t lg115x_pcm_pointer (struct snd_pcm_substream *substream);
static int lg115x_pcm_copy (struct snd_pcm_substream *substream,
    int channel, snd_pcm_uframes_t pos, void __user * buf, snd_pcm_uframes_t count);
static int lg115x_pcm_silence (struct snd_pcm_substream *substream, int channel,
    snd_pcm_uframes_t pos, snd_pcm_uframes_t count);
//struct page *(*page)(struct snd_pcm_substream *substream, unsigned long offset);
static int lg115x_pcm_mmap (struct snd_pcm_substream *substream, struct vm_area_struct *vma);
//int (*ack)(struct snd_pcm_substream *substream);

static int lg115x_pcm_new (struct snd_soc_pcm_runtime *rtd);
static void lg115x_pcm_free (struct snd_pcm *pcm);

static int __devinit lg115x_platform_probe (struct platform_device *pdev);
static int __devexit lg115x_platform_remove (struct platform_device *pdev);

static struct snd_pcm_hardware lg115x_pcm_hardware = {
    .info =
        SNDRV_PCM_INFO_PAUSE |
        SNDRV_PCM_INFO_RESUME | SNDRV_PCM_INFO_INTERLEAVED | SNDRV_PCM_INFO_DRAIN_TRIGGER,
    .formats = LG115x_SUPPORT_PLAYBACK_FORMAT,
    .rates = LG115x_SUPPORT_PLAYBACK_RATE,
    .rate_min = SNDRV_PCM_RATE_8000,
    .rate_max = SNDRV_PCM_RATE_192000,
    .channels_min = 1,
    .channels_max = 8,
    .buffer_bytes_max = ALSA_BUFFER_BYTES_MAX,  //32768
    .period_bytes_min = 256,
    .period_bytes_max = ALSA_PERIOD_BYTES_MAX,  //4096
    .periods_min = 2,
    .periods_max = 8,
    .fifo_size = 4,
};

static struct snd_pcm_hardware lg115x_cap_aac_hardware = {
    .info =
        SNDRV_PCM_INFO_PAUSE |
        SNDRV_PCM_INFO_RESUME | SNDRV_PCM_INFO_INTERLEAVED | SNDRV_PCM_INFO_DRAIN_TRIGGER,
    .formats = LG115x_SUPPORT_CAPTURE_FORMAT,
    .rates = LG115x_SUPPORT_CAPTURE_RATE,
    .rate_min = SNDRV_PCM_RATE_48000,
    .rate_max = SNDRV_PCM_RATE_48000,
    .channels_min = 2,
    .channels_max = 8,
    .buffer_bytes_max = SIZE_OF_AENC_DATA_T * 8,
    .period_bytes_min = SIZE_OF_AENC_DATA_T,
    .period_bytes_max = SIZE_OF_AENC_DATA_T,
    .periods_min = 8,
    .periods_max = 8,
    .fifo_size = 4,
};

#if 0                           // for test
static struct snd_pcm_hardware lg115x_cap_hardware = {
    .info =
        SNDRV_PCM_INFO_PAUSE |
        SNDRV_PCM_INFO_RESUME | SNDRV_PCM_INFO_INTERLEAVED | SNDRV_PCM_INFO_DRAIN_TRIGGER,
    .formats = LG115x_SUPPORT_CAPTURE_FORMAT,
    .rates = LG115x_SUPPORT_CAPTURE_RATE,
    .rate_min = SNDRV_PCM_RATE_8000,
    .rate_max = SNDRV_PCM_RATE_48000,
    .channels_min = 1,
    .channels_max = 8,
    .buffer_bytes_max = 4096 * 2,
    .period_bytes_min = 128,
    .period_bytes_max = 4096,
    .periods_min = 1,
    .periods_max = 4,
    .fifo_size = 2,
};
#else
static struct snd_pcm_hardware lg115x_cap_hardware = {
    .info =
        SNDRV_PCM_INFO_PAUSE |
        SNDRV_PCM_INFO_RESUME | SNDRV_PCM_INFO_INTERLEAVED | SNDRV_PCM_INFO_DRAIN_TRIGGER,
    .formats = LG115x_SUPPORT_CAPTURE_FORMAT,
    .rates = LG115x_SUPPORT_CAPTURE_RATE,
    .rate_min = SNDRV_PCM_RATE_48000,
    .rate_max = SNDRV_PCM_RATE_48000,
    .channels_min = 2,
    .channels_max = 8,
    .buffer_bytes_max = 0x20000,
    .period_bytes_min = 256,
    .period_bytes_max = ALSA_PERIOD_BYTES_MAX,
    .periods_min = 2,
    .periods_max = INT_MAX,
    .fifo_size = 4,
};
#endif

static struct snd_pcm_ops lg115x_pcm_ops = {
    .open = lg115x_pcm_open,
    .close = lg115x_pcm_close,
    .ioctl = lg115x_pcm_lib_ioctl,
    .hw_params = lg115x_pcm_hw_params,
    .hw_free = lg115x_pcm_hw_free,
    .prepare = lg115x_pcm_prepare,
    .trigger = lg115x_pcm_trigger,
    .pointer = lg115x_pcm_pointer,
    .copy = lg115x_pcm_copy,
    .silence = lg115x_pcm_silence,
    /*.page */
    .mmap = lg115x_pcm_mmap,
    /*.ack  */
};

static struct snd_soc_platform_driver lg115x_soc_platform_driver = {
    .ops = &lg115x_pcm_ops,
    .pcm_new = lg115x_pcm_new,
    .pcm_free = lg115x_pcm_free,
};

static struct platform_driver lg115x_platform_driver = {
    .driver = {
            .name = PLATFORM_NAME,
            .owner = THIS_MODULE,
        },
    .probe = lg115x_platform_probe,
    .remove = __devexit_p (lg115x_platform_remove),
};

static struct platform_device *lg115x_platform_device;

#define GAIN_0DB    (0x800000)
#define GAIN_MUTE   (0x000000)

struct alsa_capture_info _gAlsaCaptureInfo = {
    .enc_info = {
            .dec_idx = -1,
            .gain = GAIN_0DB,
        },
    .cap_output = CAP_OUTPUT_MUSIC,
};

#define ALSA_DIRECT_DEVICE_NUM  2

typedef struct
{
    int codec;
    int samplingFreq;
    int numOfChannel;
    int bitPerSample;
} ALSA_DIRECT_INFO_T;

ALSA_DIRECT_INFO_T gAlsaDirectInfo[ALSA_DIRECT_DEVICE_NUM] = {
    {DIRECT_CODEC_UNKNOWN, 0, 0, 0},
    {DIRECT_CODEC_UNKNOWN, 0, 0, 0},
};

int alsa_cap_set_gain (common_output_ext_type_t output, int gain)
{
    enum alsa_cap_output cap_output;
    struct aud_capturer_info *capturer = NULL;
    unsigned int mute;
    int ret;

    info ("set capturer gain: output=%d, gain=0x%X\n", output, gain);

    switch (output)
    {
        case COMMON_BLUETOOTH:
            cap_output = CAP_OUTPUT_BT;
            break;
        case COMMON_WISA:
            cap_output = CAP_OUTPUT_WISA;
            break;
        case COMMON_SE_BT:
            cap_output = CAP_OUTPUT_SE_BT;
            break;
        case COMMON_SE_BT_SUR:
            cap_output = CAP_OUTPUT_SE_BT_SUR;
            break;
        case COMMON_CAPTURE:
            cap_output = CAP_OUTPUT_COMMON;
            break;
        default:
            error ("invalid output(%d)\n", output);
            return -1;
            break;
    }

    _gAlsaCaptureInfo.cap_gain[cap_output] = gain;
    mute = _gAlsaCaptureInfo.cap_mute[cap_output];

    capturer = _gAlsaCaptureInfo.capturer;
    if (capturer)
    {
        if (mute == 1)
            gain = GAIN_MUTE;
        info ("set capture gain: mute=%u, gain=0x%X\n", mute, gain);

        ret = AUDIO_SetCaptureVolume (capturer, gain);
        if (ret != RET_OK)
        {
            noti ("AUDIO_SetCaptureVolume() is failed.\n");
        }
    }

    return 0;
}

int alsa_cap_set_mute (common_output_ext_type_t output, int mute)
{
    enum alsa_cap_output cap_output;
    struct aud_capturer_info *capturer = NULL;
    unsigned int gain;
    int ret;

    info ("set capturer mute: output=%d, mute=%d\n", output, mute);

    switch (output)
    {
        case COMMON_BLUETOOTH:
            cap_output = CAP_OUTPUT_BT;
            break;
        case COMMON_WISA:
            cap_output = CAP_OUTPUT_WISA;
            break;
        case COMMON_SE_BT:
            cap_output = CAP_OUTPUT_SE_BT;
            break;
        case COMMON_SE_BT_SUR:
            cap_output = CAP_OUTPUT_SE_BT_SUR;
            break;
        case COMMON_CAPTURE:
            cap_output = CAP_OUTPUT_COMMON;
            break;
        default:
            error ("invalid output(%d)\n", output);
            return -1;
            break;
    }

    if (_gAlsaCaptureInfo.cap_mute[cap_output] == mute)
    {
        debug ("same mute: %d\n", mute);
        return 0;
    }

    _gAlsaCaptureInfo.cap_mute[cap_output] = mute;
    gain = _gAlsaCaptureInfo.cap_gain[cap_output];

    capturer = _gAlsaCaptureInfo.capturer;
    if (capturer)
    {
        if (mute == 1)          // mute on
            gain = GAIN_MUTE;
        info ("set capture mute: mute=%d, gain=0x%X\n", mute, gain);

        ret = AUDIO_SetCaptureVolume (capturer, gain);
        if (ret != RET_OK)
        {
            noti ("AUDIO_SetCaptureVolume(mute:%d, gain:0x%X) is failed.\n", mute, gain);
        }
    }

    return 0;
}

int alsa_cap_set_resampling (unsigned int freq)
{
    int ret;

    if (sndout_output_connected_any (COMMON_WISA))
    {
        if (_gAlsaCaptureInfo.cap_out_freq[CAP_OUTPUT_WISA] == freq)
        {
            info ("same output freq (%u)\n", freq);
            return 0;
        }
        if (_gAlsaCaptureInfo.capturer == NULL)
        {
            info ("capture is null\n");
            return -1;
        }

        ret = AUDIO_SetCaptureOutSamplingFreq (_gAlsaCaptureInfo.capturer, freq);
        if (ret != RET_OK)
        {
            noti ("AUDIO_SetCaptureOutSamplingFreq(freq=%u) err\n", freq);
            return -1;
        }

        _gAlsaCaptureInfo.cap_out_freq[CAP_OUTPUT_WISA] = freq;
    }
    else
    {
        info ("WiSA is not connected\n");
        return -1;
    }

    return 0;
}

unsigned int alsa_cap_get_resampling (void)
{
    info ("wisa out freq = %u\n", _gAlsaCaptureInfo.cap_out_freq[CAP_OUTPUT_WISA]);
    return _gAlsaCaptureInfo.cap_out_freq[CAP_OUTPUT_WISA];
}

unsigned int alsa_cap_get_encoder_status (void)
{
    noti ("encoder status: %s\n", (_gAlsaCaptureInfo.enc_info.status) ? "ON" : "OFF");
    return _gAlsaCaptureInfo.enc_info.status;
}

static LX_AUD_CODEC_T direct_convertLxCodec (direct_src_codec_ext_type_t direct_codec)
{
    LX_AUD_CODEC_T lxcodec;

    switch (direct_codec)
    {
        case DIRECT_CODEC_PCM:
            lxcodec = LX_AUD_CODEC_PCM;
            break;

        case DIRECT_CODEC_AC3:
            lxcodec = LX_AUD_CODEC_AC3;
            break;

        case DIRECT_CODEC_AAC:
            lxcodec = LX_AUD_CODEC_AAC;
            break;

        case DIRECT_CODEC_DRA:
            lxcodec = LX_AUD_CODEC_DRA;
            break;

        case DIRECT_CODEC_MP3:
            lxcodec = LX_AUD_CODEC_MP3;
            break;

        case DIRECT_CODEC_WMA_PRO:
            lxcodec = LX_AUD_CODEC_WMA_PRO;
            break;

        case DIRECT_CODEC_VORBIS:
            lxcodec = LX_AUD_CODEC_VORBIS;
            break;

        case DIRECT_CODEC_AMR_WB:
            lxcodec = LX_AUD_CODEC_AMR_WB;
            break;

        case DIRECT_CODEC_AMR_NB:
            lxcodec = LX_AUD_CODEC_AMR_NB;
            break;

        case DIRECT_CODEC_ADPCM:
            lxcodec = LX_AUD_CODEC_ADPCM;
            break;

        case DIRECT_CODEC_FLAC:
            lxcodec = LX_AUD_CODEC_FLAC;
            break;

        default:
            error ("codec (%d) is not supported\n", direct_codec);
            lxcodec = LX_AUD_CODEC_UNKNOWN;
            break;
    }

    info ("direct_codec(%d) is conveted to lx_codec(%d)\n", direct_codec, lxcodec);
    return lxcodec;
}

static void lg115x_cap_updated (struct work_struct *work)
{
    static int update_cnt = 0;
    struct runtime_data *prtd = container_of (work, struct runtime_data, updated_work);
    struct snd_pcm_substream *substream = prtd->substream;
    int frame_cnt = prtd->substream->runtime->period_size / ALSA_CAP_FRAME_NUM;
#ifdef HW_PTR_DEBUG
    struct snd_pcm_runtime *runtime = prtd->substream->runtime;
#endif

    if (substream->stream != SNDRV_PCM_STREAM_CAPTURE)
    {
        error ("this device is not capture\n");
        return;
    }

    if (prtd->running != ALSA_DEVICE_RUNNING)
    {
        warn ("not running (device:%d)\n", substream->pcm->device);
        return;
    }

    if (prtd->first_copy || prtd->write_bytes_total > prtd->bytes_per_sec * ALSA_PRINT_DURATION)
    {
        info ("updated (device:%d, first_copy:%d, write_bytes_total:%d)\n",
            substream->pcm->device, prtd->first_copy, prtd->write_bytes_total);
        prtd->write_bytes_total = 0;
        prtd->first_copy = FALSE;
    }

    debug ("updated (cap device:%d)\n", substream->pcm->device);
#ifdef HW_PTR_DEBUG
    info ("hw_ptr(%d) buffer_size(%d) appl_ptr(%d)\n",
        runtime->status->hw_ptr, runtime->buffer_size, runtime->control->appl_ptr);
    info ("pos(%d), hw_ptr_base(%d), hw_ptr_inter(%d), period_size(%d)\n",
        substream->ops->pointer (substream), runtime->hw_ptr_base,
        runtime->hw_ptr_interrupt, runtime->period_size);
    info ("no_period_wakeup(%d), min_align(%d), boundary(%d)\n", runtime->no_period_wakeup,
        runtime->min_align, runtime->boundary, runtime->delay);
    info ("delay(%d), rate(%d)\n", runtime->delay, runtime->rate);
#endif

    if (substream->pcm->device == ALSA_CAP_BT_HW_NUM)
    {
        update_cnt++;
        if (update_cnt % frame_cnt == 0)
        {
            snd_pcm_period_elapsed (substream);
            debug
                ("updated (device:%d, first_copy:%d, write_bytes_total:%d, updated_cnt = %d, frame_cnt = %d)\n",
                substream->pcm->device, prtd->first_copy, prtd->write_bytes_total, update_cnt,
                frame_cnt);
            trace ("buffer_size = %d, period_size = %d, frame_bits = %d, channels = %d\n",
                prtd->substream->runtime->buffer_size, prtd->substream->runtime->period_size,
                prtd->substream->runtime->frame_bits, prtd->substream->runtime->channels);

            update_cnt = 0;
        }
    }
    else
    {
        snd_pcm_period_elapsed (substream);
    }
}

static void lg115x_pcm_updated (struct work_struct *work)
{
    struct runtime_data *prtd = container_of (work, struct runtime_data, updated_work);
    struct snd_pcm_runtime *runtime = prtd->substream->runtime;

    int low_latency = 0;
    int start_threshold = 0;

    if (prtd->running != ALSA_DEVICE_RUNNING)
    {
        warn ("not running (device:%d)\n", prtd->substream->pcm->device);
        return;
    }

    if (prtd->first_copy || prtd->write_bytes_total > prtd->bytes_per_sec * ALSA_PRINT_DURATION)
    {
        info ("updated (device:%d, first_copy:%d, write_bytes_total:%d)\n",
            prtd->substream->pcm->device, prtd->first_copy, prtd->write_bytes_total);
        prtd->write_bytes_total = 0;
        prtd->first_copy = FALSE;
    }

    debug ("updated (device:%d)\n", prtd->substream->pcm->device);
#ifdef HW_PTR_DEBUG
    info ("hw_ptr(%d) buffer_size(%d) appl_ptr(%d)\n",
        runtime->status->hw_ptr, runtime->buffer_size, runtime->control->appl_ptr);
    info ("pos(%d), hw_ptr_base(%d), hw_ptr_inter(%d), period_size(%d)\n",
        prtd->substream->ops->pointer (prtd->substream), runtime->hw_ptr_base,
        runtime->hw_ptr_interrupt, runtime->period_size);
    info ("no_period_wakeup(%d), min_align(%d), boundary(%d)\n", runtime->no_period_wakeup,
        runtime->min_align, runtime->boundary, runtime->delay);
    info ("delay(%d), rate(%d)\n", runtime->delay, runtime->rate);
#endif

    low_latency =
        sndout_get_alsa_low_latencyinfo (COMMON_INPUT_AMIXER, prtd->substream->pcm->device);
    start_threshold = runtime->start_threshold;

    debug ("low_latency[%d] = %d\n", prtd->substream->pcm->device, low_latency ? "TRUE" : "FALSE");
    debug ("start_threshold = %d\n", start_threshold);
    if (low_latency && start_threshold == 480)
        debug ("Skip snd_pcm_period_elapsed()\n");
    else
        snd_pcm_period_elapsed (prtd->substream);
}

static int lg115x_cap_open (struct snd_pcm_substream *substream)
{
    int ret = RET_OK;

    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd;

    debug ("stream=%d, device=%d\n", substream->stream, substream->pcm->device);

    if (substream->stream != SNDRV_PCM_STREAM_CAPTURE)
    {
        error ("this device is not capture\n");
        return -EIO;
    }

    /* Check a Audio Driver Init Status */
    if (g_AudKdrv.bInitDone == FALSE)
    {
        info ("Audio Device is not initialized!!!(bInitDone = %d)\n", g_AudKdrv.bInitDone);
        return -EIO;
    }

    if (substream->pcm->device >= ALSA_DEVICE_NUM + ALSA_CAP_DEVICE_NUM)
    {
        error ("Device number is error!!!(device = %d)\n", substream->pcm->device);
        return -EIO;
    }

    prtd = kzalloc (sizeof (struct runtime_data), GFP_KERNEL);
    if (prtd == NULL)
    {
        error ("kzalloc is failed.\n");
        return -ENOMEM;
    }

    /* Copy a substream structure from app. */
    runtime->private_data = prtd;
    prtd->substream = substream;

    /* Set a HW params now that initialization is complete */
    if ((substream->pcm->device == ALAS_CAP_ENC_HW_NUM)
        && (_gAlsaCaptureInfo.enc_info.codec == AENC_ENCODE_AAC))
    {
        snd_soc_set_runtime_hwparams (substream, &lg115x_cap_aac_hardware);
    }
    else
    {
        snd_soc_set_runtime_hwparams (substream, &lg115x_cap_hardware);
    }

#if 0
    /* Ensure that period size is multiple of 8 */
    ret = snd_pcm_hw_constraint_step (runtime, 0, SNDRV_PCM_HW_PARAM_PERIOD_BYTES, 0x8);
    if (ret < RET_OK)
    {
        error ("SNDRV_PCM_HW_PARAM_PERIOD_BYTES(%d).\n", ret);
        return -EINVAL;
    }
#endif

    /* Ensure that buffer size is a multiple of period size */
    ret = snd_pcm_hw_constraint_integer (runtime, SNDRV_PCM_HW_PARAM_PERIODS);
    if (ret < RET_OK)
    {
        error ("SNDRV_PCM_HW_PARAM_PERIODS(%d).\n", ret);
        return -EINVAL;
    }

    /* Open a Audio Master Device and Initialize audio dsp firmware and hardware. */
    prtd->alloc_dev_master = AUDIO_OpenMaster ();
    if (IS_ERR_OR_NULL (prtd->alloc_dev_master))
    {
        error ("AUDIO_OpenMaster is failed.\n");
        kfree (prtd);
        return -EIO;
    }

    /* Open a Audio Capture Device. */
    prtd->capturer = AUDIO_OpenCapture (NULL);
    if (!prtd->capturer)
    {
        error ("AUDIO_OpenCapture is failed.\n");
        goto OPEN_ERR;
    }

    /* Open a Audio Encoder Device if encoding path. */
    if (substream->pcm->device == ALAS_CAP_ENC_HW_NUM)
    {
        if (_gAlsaCaptureInfo.enc_info.codec == AENC_ENCODE_AAC)
        {
            prtd->encoder = AUDIO_OpenEncoder (NULL);
            if (!prtd->encoder)
            {
                error ("AUDIO_OpenEncoder is failed.\n");
                goto OPEN_ERR;
            }
        }
        _gAlsaCaptureInfo.enc_info.status = 0;
        _gAlsaCaptureInfo.enc_info.pts = 0;
    }

    /* Initialize a running status. */
    prtd->running = ALSA_DEVICE_STOP;

    /* Initialize a buffer write pointer. */
    prtd->write_ptr = 0;
    prtd->read_ptr = 0;

    /* Initialize a connected status for render. */
    prtd->render_is_connected = 0;
    prtd->capture_is_connected = 0;
    prtd->master_is_connected = 0;
    prtd->wake_up_is_called = 0;
    prtd->old_free_size = 0;
    prtd->sampling_freq = 0;
    prtd->channels = 0;
    prtd->bits_per_sample = 0;
    prtd->sigend = 0;
    prtd->endian = 0;
    prtd->bytes_per_sec = 0;
    prtd->write_bytes_total = 0;
    prtd->fake_pointer = -1;
    prtd->first_copy = TRUE;

    INIT_WORK (&prtd->updated_work, lg115x_cap_updated);
    mutex_init (&prtd->write_lock);

    info ("completed.(cap device:%d, master:%p, capture:%p\n",
        substream->pcm->device, prtd->alloc_dev_master, prtd->capturer);

    return RET_OK;

  OPEN_ERR:
    if (prtd->alloc_dev_master)
    {
        (void) AUDIO_CloseMaster (prtd->alloc_dev_master);
        prtd->alloc_dev_master = NULL;
    }
    if (prtd->capturer)
    {
        (void) AUDIO_CloseCapture (prtd->capturer);
        prtd->capturer = NULL;
    }
    if (prtd->encoder)
    {
        (void) AUDIO_CloseEncoder (prtd->encoder);
        prtd->encoder = NULL;
    }

    return -EIO;
}

static int lg115x_pcm_open_locked (struct snd_pcm_substream *substream)
{
    int ret = RET_OK;

    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd;

    if (substream->stream == SNDRV_PCM_STREAM_CAPTURE)
        return lg115x_cap_open (substream);

    /*
     * webOS starts the DSPs through the master device before it plays anything.
     * Android only knows ALSA, so the first one who plays has to start them.
     */
    if (g_AudKdrv.bInitDone == FALSE && g_AudKdrv.bSuspended == FALSE)
    {
        struct aud_dev_info *master = AUDIO_OpenMaster ();

        if (IS_ERR_OR_NULL (master))
            pr_err ("audio: can't start the sound processors: %ld\n", PTR_ERR (master));
        else
            (void) AUDIO_CloseMaster (master);
    }

    /* Check a Audio Driver Init Status */
    if (g_AudKdrv.bInitDone == FALSE)
    {
        info ("Audio Device is not initialized!!!(bInitDone = %d)\n", g_AudKdrv.bInitDone);

        /* Wait for feed data to init dsp. */
        OS_MsecSleep (1000);

        return -EIO;
    }

    if (substream->pcm->device >= ALSA_DEVICE_NUM)
    {
        error ("Device number is error!!!(device = %d)\n", substream->pcm->device);
        return -EIO;
    }

    prtd = kzalloc (sizeof (struct runtime_data), GFP_KERNEL);
    if (prtd == NULL)
    {
        error ("kzalloc is failed.\n");
        return -ENOMEM;
    }

    /* Copy a substream structure from app. */
    runtime->private_data = prtd;
    prtd->substream = substream;

    /* Set a HW params now that initialization is complete */
    snd_soc_set_runtime_hwparams (substream, &lg115x_pcm_hardware);

    /* Ensure that period size is multiple of 8 */
    ret = snd_pcm_hw_constraint_step (runtime, 0, SNDRV_PCM_HW_PARAM_PERIOD_BYTES, 0x8);
    if (ret < RET_OK)
    {
        error ("SNDRV_PCM_HW_PARAM_PERIOD_BYTES(%d).\n", ret);
        kfree (prtd);
        return -EINVAL;
    }

    /* Ensure that buffer size is a multiple of period size */
    ret = snd_pcm_hw_constraint_integer (runtime, SNDRV_PCM_HW_PARAM_PERIODS);
    if (ret < RET_OK)
    {
        error ("SNDRV_PCM_HW_PARAM_PERIODS(%d).\n", ret);
        kfree (prtd);
        return -EINVAL;
    }

    /* Open a Audio Master Device and Initialize audio dsp firmware and hardware. */
    prtd->alloc_dev_master = AUDIO_OpenMaster ();
    if (IS_ERR (prtd->alloc_dev_master))
    {
        error ("AUDIO_OpenMaster is failed.\n");
        ret = PTR_ERR (prtd->alloc_dev_master);
        kfree (prtd);
        return ret;
    }

    /* Open a Audio Decoder Device. */
    /* Open a Audio Render Device. */
    if (substream->pcm->device >= ALSA_DEC_DEV_ID)
    {
        prtd->decoder = kcontrol_decoder_open (substream->pcm->device - ALSA_DEC_DEV_ID);
        if (!prtd->decoder)
        {
            error ("AUDIO_OpenDecoder is failed.\n");
            return -EIO;
        }
        AUDIO_OpenDecoder (prtd->decoder, substream->pcm->device - ALSA_DEC_DEV_ID);
        prtd->renderer = AUDIO_OpenRenderer (NULL, substream->pcm->device - ALSA_DEC_DEV_ID, FALSE);
    }
    else
        prtd->renderer = AUDIO_OpenRenderer (NULL, ALSA_GET_INDEX (substream->pcm->device), FALSE);
    if (!prtd->renderer)
    {
        error ("AUDIO_OpenRenderer is failed.\n");

        /* Close a Opened Master Device. */
        (void) AUDIO_CloseMaster (prtd->alloc_dev_master);

        error ("AUDIO_CloseMaster is failed.\n");
        kfree (prtd);
        return -EIO;
    }

    /* Initialize a running status. */
    prtd->running = ALSA_DEVICE_STOP;

    /* Initialize a buffer write pointer. */
    prtd->write_ptr = 0;
    prtd->prev_read_ptr_byte = 0;

    /* Initialize a connected status for render. */
    prtd->render_is_connected = 0;
    prtd->master_is_connected = 0;
    prtd->wake_up_is_called = 0;
    prtd->old_free_size = 0;
    prtd->sampling_freq = 0;
    prtd->channels = 0;
    prtd->bits_per_sample = 0;
    prtd->sigend = 0;
    prtd->endian = 0;
    prtd->bytes_per_sec = 0;
    prtd->write_bytes_total = 0;
    prtd->fake_pointer = -1;
    prtd->first_copy = TRUE;

    INIT_WORK (&prtd->updated_work, lg115x_pcm_updated);
    mutex_init (&prtd->write_lock);

    info ("completed.(device:%d, master:%p, decoder:%p, render:%p\n",
        substream->pcm->device, prtd->alloc_dev_master, prtd->decoder, prtd->renderer);

    return RET_OK;
}

static int lg115x_pcm_open (struct snd_pcm_substream *substream)
{
    int ret;

    AUDIO_RestartLock (__func__, __LINE__);
    ret = lg115x_pcm_open_locked (substream);
    AUDIO_RestartUnlock (__func__, __LINE__);

    return ret;
}

static int lg115x_cap_close (struct snd_pcm_substream *substream)
{
    int ret = RET_OK;

    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;

    if (substream->stream != SNDRV_PCM_STREAM_CAPTURE)
    {
        error ("this device is not capture\n");
        return -EIO;
    }

    if (prtd == NULL)
    {
        error ("runtime_data is NULL.\n");
        return EINVAL;
    }

    /* Close a Opened Audio Capture Device. */
    ret = AUDIO_CloseCapture (prtd->capturer);
    if (ret != RET_OK)
    {
        error ("AUDIO_CloseCapture is failed.\n");
    }
    prtd->capturer = NULL;
    /* Open a Audio Encoder Device if encoding path. */
    if (substream->pcm->device == ALAS_CAP_ENC_HW_NUM)
    {
        if (prtd->encoder)
        {
            ret = AUDIO_CloseEncoder (prtd->encoder);
            if (ret != RET_OK)
            {
                error ("AUDIO_CloseEncoder is failed.\n");
            }
        }
        prtd->encoder = NULL;
        _gAlsaCaptureInfo.encoder = NULL;
        _gAlsaCaptureInfo.enc_capturer = NULL;
        _gAlsaCaptureInfo.enc_info.pts = 0;
    }
    else
        _gAlsaCaptureInfo.capturer = NULL;

    prtd->capture_is_connected = 0;

    /* Close a Opened Master Device. */
    ret = AUDIO_CloseMaster (prtd->alloc_dev_master);
    if (ret != RET_OK)
    {
        error ("AUDIO_CloseMaster is failed.\n");
    }

    mutex_destroy (&prtd->write_lock);

    /* Free a local allocated memory. */
    kfree (prtd);

    info ("completed.(cap device:%d, state:%d)\n", substream->pcm->device, runtime->status->state);

    return ret;
}

static int lg115x_pcm_close_locked (struct snd_pcm_substream *substream)
{
    int ret = RET_OK;

    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;

    if (substream->stream == SNDRV_PCM_STREAM_CAPTURE)
        return lg115x_cap_close (substream);

    if (prtd == NULL)
    {
        error ("runtime_data is NULL.\n");
        return EINVAL;
    }

    if (prtd->decoder)
    {
        AUDIO_CloseDecoder (prtd->decoder);
        ret = kcontrol_decoder_close (prtd->decoder);
        if (ret != RET_OK)
        {
            error ("AUDIO_CloseRenderer is failed.\n");
        }
    }

    /* Close a Opened Audio Render Device. */
    ret = AUDIO_CloseRenderer (prtd->renderer);
    prtd->render_is_connected = 0;
    if (ret != RET_OK)
    {
        error ("AUDIO_CloseRenderer is failed.\n");
    }

    /* Close a Opened Master Device. */
    ret = AUDIO_CloseMaster (prtd->alloc_dev_master);
    if (ret != RET_OK)
    {
        error ("AUDIO_CloseMaster is failed.\n");
    }

    mutex_destroy (&prtd->write_lock);

    /* Free a local allocated memory. */
    kfree (prtd);

    info ("completed.(device:%d, state:%d)\n", substream->pcm->device, runtime->status->state);
    return ret;
}

static int lg115x_pcm_close (struct snd_pcm_substream *substream)
{
    int ret;

    AUDIO_RestartLock (__func__, __LINE__);
    ret = lg115x_pcm_close_locked (substream);
    AUDIO_RestartUnlock (__func__, __LINE__);

    return ret;
}

int lg115x_cap_lib_ioctl (struct snd_pcm_substream *substream, unsigned int cmd, void *arg)
{
    return snd_pcm_lib_ioctl (substream, cmd, arg);
}

int lg115x_pcm_lib_ioctl (struct snd_pcm_substream *substream, unsigned int cmd, void *arg)
{
    debug ("completed.(device:%d, cmd:%d)\n", substream->pcm->device, cmd);

    if (substream->stream == SNDRV_PCM_STREAM_CAPTURE)
        return lg115x_cap_lib_ioctl (substream, cmd, arg);

    return RET_OK;
}

static int lg115x_cap_hw_params (struct snd_pcm_substream *substream,
    struct snd_pcm_hw_params *params)
{
    info ("called..\n");
    return RET_OK;
}

static int lg115x_pcm_hw_params (struct snd_pcm_substream *substream,
    struct snd_pcm_hw_params *params)
{
    int ret = RET_OK;

    info ("completed.(device:%d, params:%d)\n", substream->pcm->device, params_format (params));

    if (substream->stream == SNDRV_PCM_STREAM_CAPTURE)
        return lg115x_cap_hw_params (substream, params);

    return ret;
}

static int lg115x_cap_hw_free (struct snd_pcm_substream *substream)
{
    int ret = RET_OK;

    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;

    if (substream->stream != SNDRV_PCM_STREAM_CAPTURE)
    {
        error ("this device is not capture\n");
        return -EIO;
    }

    /* Check a running status. */
    if (prtd->running != ALSA_DEVICE_STOP)
    {
        /* Flush a Audio Capture Device. */
        ret = AUDIO_StopCapturer (prtd->capturer);
        if (ret != RET_OK)
        {
            error ("AUDIO_StopCapturer is failed.\n");
        }
        if (substream->pcm->device == ALAS_CAP_ENC_HW_NUM)
        {
            if (prtd->encoder)
            {
                ret = AUDIO_StopEncoder (prtd->encoder);
                if (ret != RET_OK)
                {
                    error ("AUDIO_StopEncoder is failed.\n");
                }
                decoder_enable_atmos_decoding (true);
                info ("stop encoder. enable atmos decoding.\n");
            }
        }

        ret = AUDIO_FlushCapturer (prtd->capturer);
        if (ret != RET_OK)
        {
            error ("AUDIO_StopCapturer is failed.\n");
        }
        if (substream->pcm->device == ALAS_CAP_ENC_HW_NUM)
        {
            if (prtd->encoder)
            {
                ret = AUDIO_FlushEncoder (prtd->encoder);
                if (ret != RET_OK)
                {
                    error ("AUDIO_FlushEncoder is failed.\n");
                }
            }
        }
        prtd->running = ALSA_DEVICE_STOP;
    }

    /* Check a connected status for capture. */
    if (prtd->capture_is_connected == 1)
    {
        if (substream->pcm->device == ALAS_CAP_ENC_HW_NUM)
        {
            struct aud_decoder_info *pDecoderInfo;

            pDecoderInfo = KDRV_AUDIO_GetDecoderInfoIndex (_gAlsaCaptureInfo.enc_info.dec_idx);

            if (_gAlsaCaptureInfo.enc_info.codec == AENC_ENCODE_AAC)
            {
                /* Disconnects audio capture & encoder, encoder & decoder */
                ret = AUDIO_DisconnectCapturer (prtd->capturer, prtd->encoder->alloc_dev);
                if (ret != RET_OK)
                {
                    error ("AUDIO_DisconnectCapturer(encoder) is failed.\n");
                }

                if (pDecoderInfo)
                {
                    ret = AUDIO_DisconnectEncoder (prtd->encoder, pDecoderInfo->alloc_dev);
                    if (ret != RET_OK)
                    {
                        error ("AUDIO_DisconnectEncoder() is failed.\n");
                    }
                }
            }
            else                // PCM path
            {
                /* Disconnects a Audio capture & decoder device. */
                if (pDecoderInfo)
                {
                    ret = AUDIO_DisconnectCapturer (prtd->capturer, pDecoderInfo->alloc_dev);
                    if (ret != RET_OK)
                    {
                        error ("AUDIO_DisconnectCapturer(decoder) is failed.\n");
                    }
                }
            }
        }
        else
        {
            /* Disconnects a Audio Capture & Master Device. */
            ret = AUDIO_DisconnectCapturer (prtd->capturer, prtd->alloc_dev_master);
            if (ret != RET_OK)
            {
                error ("AUDIO_DisconnectCapturer(master) is failed.\n");
            }
        }

        /* Reset a connected status for capture. */
        prtd->capture_is_connected = 0;
    }

    info ("completed.(cap device:%d, connected:%d)\n", substream->pcm->device,
        prtd->capture_is_connected);

    return RET_OK;
}

static int lg115x_pcm_hw_free_locked (struct snd_pcm_substream *substream)
{
    int ret = RET_OK;

    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;

    if (substream->stream == SNDRV_PCM_STREAM_CAPTURE)
        return lg115x_cap_hw_free (substream);

    /* Check a running status. */
    if (prtd->running != ALSA_DEVICE_STOP)
    {
        /* Flush a Audio Render Device. */
        ret = AUDIO_StopRenderer (prtd->renderer);
        if (ret != RET_OK)
        {
            error ("AUDIO_StopRenderer is failed.\n");
        }
        else
        {
            ret = AUDIO_FlushRenderer (prtd->renderer);
            if (ret != RET_OK)
            {
                error ("AUDIO_FlushRenderer is failed.\n");
            }
            prtd->running = ALSA_DEVICE_STOP;
        }
    }

    /* Check a connected status for render. */
    if (prtd->render_is_connected == 1)
    {
        /* Disconnects a Audio Render & Render Device. */
        ret = AUDIO_DisconnectRenderer (prtd->renderer, prtd->renderer->alloc_dev);
        if (ret != RET_OK)
        {
            error ("AUDIO_DisconnectRenderer(render) is failed.\n");
            //return ret;
        }
        //prtd->render_is_connected = 0;

        /* Disconnects a Audio Render & Master Device. */
        ret = AUDIO_DisconnectRenderer (prtd->renderer, prtd->alloc_dev_master);
        if (ret != RET_OK)
        {
            error ("AUDIO_DisconnectRenderer(master) is failed.\n");
            //return ret;
        }

        /* Reset a connected status for render. */
        prtd->master_is_connected = 0;
    }

    info ("completed.(device:%d, connected:%d)\n", substream->pcm->device,
        prtd->render_is_connected);
    return RET_OK;
}

static int lg115x_pcm_hw_free (struct snd_pcm_substream *substream)
{
    int ret;

    AUDIO_RestartLock (__func__, __LINE__);
    ret = lg115x_pcm_hw_free_locked (substream);
    AUDIO_RestartUnlock (__func__, __LINE__);

    return ret;
}

static int lg115x_cap_prepare (struct snd_pcm_substream *substream)
{
    int ret = RET_OK;
    enum alsa_cap_output cap_output = CAP_OUTPUT_MUSIC;
    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;

    LX_AUD_CAPTURE_PARAM_T captureParam = { };
    LX_AUD_CAPTURE_CAPTURED_INFO_T capInfo;

    if (substream->stream != SNDRV_PCM_STREAM_CAPTURE)
    {
        error ("this device is not capture\n");
        return -EIO;
    }

    prtd->bytes_per_sec = runtime->rate * runtime->channels * runtime->sample_bits / 8;
    runtime->status->hw_ptr = 0;

    // codec type
    captureParam.codecType = LX_AUD_CODEC_PCM;

    // input of capture
    captureParam.capInput = LX_AUD_CAPTURE_INPUT_MIXER;

    // input PCM format
    captureParam.inPcmFormat.samplingFreq = LX_AUD_SAMPLING_FREQ_48_KHZ;
    captureParam.inPcmFormat.ui32NumOfChannel = 2;
    captureParam.inPcmFormat.ui32BitPerSample = 32;
    captureParam.inPcmFormat.endianType = LX_AUD_LITTLE_ENDIAN;
    captureParam.inPcmFormat.signedType = LX_AUD_SIGNED;

    // output PCM format
    captureParam.outPcmFormat.samplingFreq = runtime->rate;
    captureParam.outPcmFormat.ui32NumOfChannel = runtime->channels;
    captureParam.outPcmFormat.ui32BitPerSample = runtime->sample_bits;
    captureParam.outPcmFormat.endianType = LX_AUD_LITTLE_ENDIAN;
    captureParam.outPcmFormat.signedType = LX_AUD_SIGNED;
    captureParam.ui32InputI2SMask = 1;

    /* Set a capture parameters. */
    if (substream->pcm->device == ALAS_CAP_ENC_HW_NUM)
    {
        if (_gAlsaCaptureInfo.enc_info.codec == AENC_ENCODE_AAC)        // AAC encoder path
        {
            // codec type
            captureParam.codecType = LX_AUD_CODEC_AAC_ENC;
            // input of capture
            captureParam.capInput = LX_AUD_CAPTURE_INPUT_ENCODER;
        }
        else                    // PCM
        {
            // input of capture
            captureParam.capInput = LX_AUD_CAPTURE_INPUT_DECODER_PCM;
        }
    }
    else
    {
        if (sndout_output_connected_any (COMMON_SE_BT))
        {
            info ("Capture SE_BT\n");
            cap_output = CAP_OUTPUT_SE_BT;
            captureParam.capInput = LX_AUD_CAPTURE_INPUT_BTSE;
        }
        else if (sndout_output_connected_any (COMMON_SE_BT_SUR))
        {
            info ("Capture SE_BT_SUR\n");
            cap_output = CAP_OUTPUT_SE_BT_SUR;
            captureParam.capInput = LX_AUD_CAPTURE_INPUT_BTSE;
        }
        else if (sndout_output_connected_any (COMMON_BLUETOOTH))
        {
            info ("Capture for BT\n");
            cap_output = CAP_OUTPUT_BT;
        }
        else if (sndout_output_connected_any (COMMON_WISA))
        {
            info ("Capture for WiSA\n");
            cap_output = CAP_OUTPUT_WISA;
            // 5.1 channels
            if (runtime->channels > 3)
            {
                captureParam.capInput = LX_AUD_CAPTURE_INPUT_PCMREN;
                captureParam.inPcmFormat.ui32NumOfChannel = 6;
                info ("Capture multi-channel\n");
            }
            // 2 channels, 2.1 channels
            else
            {
                info ("Capture stereo\n");
            }
        }
        else if (sndout_output_connected_any (COMMON_CAPTURE))
        {
            info ("Capture for Capture Device\n");
            cap_output = CAP_OUTPUT_COMMON;
        }
        else
        {
            info ("Capture for Music recognition\n");
            cap_output = CAP_OUTPUT_MUSIC;
        }

        _gAlsaCaptureInfo.cap_out_channel[cap_output] = runtime->channels;
        _gAlsaCaptureInfo.cap_out_freq[cap_output] = runtime->rate;
    }

    info ("runtime(cap) param: rate=%u, channels=%u, bps=%u\n",
        runtime->rate, runtime->channels, runtime->sample_bits);
    debug
        ("runtime param2: delay=%ld, access=%d, format=0x%08X, buffer_size=%lu, frame_bits=%u, dma_bytes=%lu\n",
        runtime->delay, runtime->access, runtime->format, runtime->buffer_size, runtime->frame_bits,
        runtime->dma_bytes);

    /* if changed PCM format, restart capture device */
    if ((captureParam.codecType != prtd->codec_type)
        || (captureParam.outPcmFormat.samplingFreq != prtd->sampling_freq)
        || (captureParam.outPcmFormat.ui32NumOfChannel != prtd->channels)
        || (captureParam.outPcmFormat.ui32BitPerSample != prtd->bits_per_sample))
    {
        info ("capture format is changed. Re-config capture device\n");

        /* save capture format */
        prtd->codec_type = captureParam.codecType;
        prtd->sampling_freq = captureParam.outPcmFormat.samplingFreq;
        prtd->channels = captureParam.outPcmFormat.ui32NumOfChannel;
        prtd->bits_per_sample = captureParam.outPcmFormat.ui32BitPerSample;
    }
    else
    {
        info ("Same capture format\n");
    }

    if (prtd->capture_is_connected == 1)
    {
        if (substream->pcm->device == ALAS_CAP_ENC_HW_NUM)
        {
            struct aud_decoder_info *pDecoderInfo;

            pDecoderInfo = KDRV_AUDIO_GetDecoderInfoIndex (_gAlsaCaptureInfo.enc_info.dec_idx);

            /* Disconnects audio capture & encoder, encoder & decoder */
            if (_gAlsaCaptureInfo.enc_info.codec == AENC_ENCODE_AAC)
            {
                ret = AUDIO_DisconnectCapturer (prtd->capturer, prtd->encoder->alloc_dev);
                if (ret != RET_OK)
                {
                    error ("AUDIO_DisconnectCapturer(encoder) is failed.\n");
                }

                if (pDecoderInfo)
                {
                    ret = AUDIO_DisconnectEncoder (prtd->encoder, pDecoderInfo->alloc_dev);
                    if (ret != RET_OK)
                    {
                        error ("AUDIO_DisconnectEncoder() is failed.\n");
                    }
                }
            }
            else
            {
                /* Disconnects a Audio Capture & Decoder Device. */
                if (pDecoderInfo)
                {
                    ret = AUDIO_DisconnectCapturer (prtd->capturer, pDecoderInfo->alloc_dev);
                }
            }
        }
        else
        {
            /* Disconnects a Audio Capture & Master Device. */
            ret = AUDIO_DisconnectCapturer (prtd->capturer, prtd->alloc_dev_master);
        }

        prtd->capture_is_connected = 0;

        if (substream->pcm->device == ALAS_CAP_ENC_HW_NUM)
        {
            if (prtd->encoder)
            {
                ret = AUDIO_CloseEncoder (prtd->encoder);
                if (ret != RET_OK)
                {
                    error ("AUDIO_CloseEncoder is failed.\n");
                }
            }
            prtd->encoder = NULL;
        }

        /* Close a Opened Audio Render Device. */
        ret = AUDIO_CloseCapture (prtd->capturer);
        if (ret != RET_OK)
        {
            error ("AUDIO_CloseCapture is failed.\n");
        }
        prtd->capturer = NULL;

        if (substream->pcm->device == ALAS_CAP_ENC_HW_NUM)
        {
            _gAlsaCaptureInfo.encoder = NULL;
            _gAlsaCaptureInfo.enc_capturer = NULL;
            _gAlsaCaptureInfo.enc_info.pts = 0;
        }
        else
            _gAlsaCaptureInfo.capturer = NULL;

        prtd->capturer = AUDIO_OpenCapture (NULL);
        if (!prtd->capturer)
        {
            error ("AUDIO_OpenCapture is failed.\n");

            /* Close a Opened Master Device. */
            (void) AUDIO_CloseMaster (prtd->alloc_dev_master);
            return -EIO;
        }

        /* Open a Audio Encoder Device if encoding path. */
        if (substream->pcm->device == ALAS_CAP_ENC_HW_NUM)
        {
            if (_gAlsaCaptureInfo.enc_info.codec == AENC_ENCODE_AAC)
            {
                prtd->encoder = AUDIO_OpenEncoder (NULL);
                if (!prtd->encoder)
                {
                    error ("AUDIO_OpenEncoder is failed.\n");
                    (void) AUDIO_CloseMaster (prtd->alloc_dev_master);
                    prtd->alloc_dev_master = NULL;
                    (void) AUDIO_CloseCapture (prtd->capturer);
                    prtd->capturer = NULL;
                    return -EIO;
                }
            }
        }
    }

    if (substream->pcm->device == ALAS_CAP_ENC_HW_NUM)
    {
        _gAlsaCaptureInfo.encoder = prtd->encoder;
        _gAlsaCaptureInfo.enc_capturer = prtd->capturer;
    }
    else
        _gAlsaCaptureInfo.capturer = prtd->capturer;

    /* Set a Capture Parameter Setting. */
    ret = AUDIO_SetCaptureParam (prtd->capturer, &captureParam);
    if (ret != RET_OK)
    {
        error ("AUDIO_SetCaptureParam is failed.\n");
        return ret;
    }

    /* Set a Encoder Parameter Setting. */
    if (substream->pcm->device == ALAS_CAP_ENC_HW_NUM)
    {
        if (_gAlsaCaptureInfo.enc_info.codec == AENC_ENCODE_AAC)
        {
            LX_AUD_ENCODER_PARAM_T encoderParam =
                { LX_AUD_CODEC_AAC_ENC, 2, LX_AUD_ENCODER_BITRATE_128K, GAIN_0DB };

            // support on AAC encoder and 128K
            //encoderParam.codecType = _gAlsaCaptureInfo.enc_info.codec;
            encoderParam.ui32NumOfChannel = 2;
            //encoderParam.bitRate = _gAlsaCaptureInfo.enc_info.bitrate;
            encoderParam.ui32Volume = _gAlsaCaptureInfo.enc_info.gain;
            info ("set encoder gain: %u\n", _gAlsaCaptureInfo.enc_info.gain);

            ret = AUDIO_SetEncoderParam (prtd->encoder, &encoderParam);
            if (ret != RET_OK)
            {
                error ("AUDIO_SetEncoderParam is failed.\n");
                return ret;
            }
        }
    }

    /* Connect a Audio Render & Render Device. */
    if (prtd->capture_is_connected == 0)
    {
        if (substream->pcm->device == ALAS_CAP_ENC_HW_NUM)
        {
            struct aud_decoder_info *pDecoderInfo;

            pDecoderInfo = KDRV_AUDIO_GetDecoderInfoIndex (_gAlsaCaptureInfo.enc_info.dec_idx);
            if (!pDecoderInfo)
            {
                error ("get decoder info is NULL (index = %d)\n",
                    _gAlsaCaptureInfo.enc_info.dec_idx);
                return -EIO;
            }

            if (_gAlsaCaptureInfo.enc_info.codec == AENC_ENCODE_AAC)
            {
                struct aud_renderer_info *pRendererInfo;

                pRendererInfo =
                    KDRV_AUDIO_GetRendererInfoIndex (_gAlsaCaptureInfo.enc_info.dec_idx);
                if (!pRendererInfo)
                {
                    error ("get renderer info is NULL (index = %d)\n",
                        _gAlsaCaptureInfo.enc_info.dec_idx);
                    return -EIO;
                }

                // connect encoder and decoder
                ret = AUDIO_ConnectEncoder (prtd->encoder, pDecoderInfo->alloc_dev);
                if (ret != RET_OK)
                {
                    error ("AUDIO_ConnectEncoder() is failed.\n");
                }

                // connect capturer and encoder
                ret = AUDIO_ConnectCapturer (prtd->capturer, prtd->encoder->alloc_dev);
                if (ret != RET_OK)
                {
                    error ("AUDIO_ConnectCapturer(encoder) is failed.\n");
                }

                AUDIO_StopRenderer (pRendererInfo);
                AUDIO_FlushRenderer (pRendererInfo);
                AUDIO_DisconnectRenderer (pRendererInfo, pDecoderInfo->alloc_dev);
            }
            else
            {
                ret = AUDIO_ConnectCapturer (prtd->capturer, pDecoderInfo->alloc_dev);
                if (ret != RET_OK)
                {
                    error ("AUDIO_ConnectCapturer(master) is failed.\n");
                    return ret;
                }

                info ("set enc_pcm_cap vol: gain=0x%X\n", _gAlsaCaptureInfo.enc_info.gain);
                ret = AUDIO_SetCaptureVolume (prtd->capturer, _gAlsaCaptureInfo.enc_info.gain);
                if (ret != RET_OK)
                {
                    noti ("AUDIO_SetCaptureVolume(enc) is failed.\n");
                }
            }
        }
        else
        {
            unsigned int gain = GAIN_0DB;
            unsigned int mute;


            ret = AUDIO_ConnectCapturer (prtd->capturer, prtd->alloc_dev_master);
            if (ret != RET_OK)
            {
                error ("AUDIO_ConnectCapturer(master) is failed.\n");
                return ret;
            }

            // set gain
            gain = _gAlsaCaptureInfo.cap_gain[cap_output];
            mute = _gAlsaCaptureInfo.cap_mute[cap_output];

            if (mute == 1)
                gain = GAIN_MUTE;

            info ("set cap vol: output=%d, mute=%u, gain=0x%X\n", cap_output, mute, gain);
            ret = AUDIO_SetCaptureVolume (prtd->capturer, gain);
            if (ret != RET_OK)
            {
                noti ("AUDIO_SetCaptureVolume() is failed.\n");
            }

            if (sndout_output_connected_any (COMMON_WISA)
                && _gAlsaCaptureInfo.cap_out_channel[CAP_OUTPUT_WISA] == 3)
            {
                ret = AUDIO_SetCaptureGenerateLFE (prtd->capturer, TRUE);

                if (ret != RET_OK)
                {
                    noti ("AUDIO_SetCaptureGenerateLFE() is failed.\n");
                }
            }
        }

        /* Set a connected status for capture. */
        prtd->capture_is_connected = 1;
    }

    ret = AUDIO_GetCapturedInfo (prtd->capturer, &capInfo);
    if (ret != RET_OK)
    {
        error ("AUDIO_GetCapturedInfo is failed.\n");
        return ret;
    }

    /* Set a default buffer location. */
    prtd->buffer_size_diff =
        capInfo.ui32UsedSize + capInfo.ui32FreeSize - frames_to_bytes (runtime,
        runtime->buffer_size);
    prtd->read_ptr = prtd->write_ptr = 0;

    debug ("usedsize=%u, freesize=%u, buffer_size=%lu, frames_to_bytes=%lu\n", capInfo.ui32UsedSize,
        capInfo.ui32FreeSize, runtime->buffer_size, frames_to_bytes (runtime,
            runtime->buffer_size));
    info ("completed.(cap device:%d)(used:%d)(free:%d)(diff:%d)(format:%d)(connected:%d)\n",
        substream->pcm->device, capInfo.ui32UsedSize, capInfo.ui32FreeSize, prtd->buffer_size_diff,
        runtime->format, prtd->capture_is_connected);

    return RET_OK;
}

static int _prepare_renderer (struct snd_pcm_substream *substream)
{
    int ret = RET_OK;
    LX_AUD_RENDERED_STATUS_T renderedStatus;
    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;

    ret = AUDIO_GetRenderedStatus (prtd->renderer, &renderedStatus);
    if (ret != RET_OK)
    {
        error ("AUDIO_GetRenderedStatus is failed.\n");
        return ret;
    }

    /* Set a default buffer location. */
    //prtd->buffer_size_diff = renderedStatus.ui32FreeMemSize - frames_to_bytes(runtime, runtime->buffer_size);
    //prtd->buffer_size_diff = 0;
    prtd->buffer_size_diff =
        renderedStatus.ui32MaxMemSize - frames_to_bytes (runtime, runtime->buffer_size);
    prtd->read_ptr = prtd->write_ptr = 0;

    info ("completed.(device:%d)(free:%d)(diff:%d)(format:%d)(connected:%d)\n",
        substream->pcm->device, (renderedStatus.ui32FreeMemSize + 4), prtd->buffer_size_diff,
        runtime->format, prtd->render_is_connected);
    return ret;
}

static int _prepare_decoder (struct snd_pcm_substream *substream)
{
    int ret = RET_OK;
    LX_AUD_DECODED_STATUS_T decodedStatus;
    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;

    ret = AUDIO_GetDecodedStatus (prtd->decoder, &decodedStatus);
    if (ret != RET_OK)
    {
        error ("AUDIO_GetDecodedStatus is failed.\n");
        return ret;
    }

    /* Set a default buffer location. */
    //prtd->buffer_size_diff = decodedStatus.ui32FreeMemSize - frames_to_bytes(runtime, runtime->buffer_size);
    //prtd->buffer_size_diff = 0;
    prtd->buffer_size_diff =
        decodedStatus.ui32MaxMemSize - frames_to_bytes (runtime, runtime->buffer_size);

    info ("completed.(device:%d)(free:%d)(diff:%d)(format:%d)(connected:%d)\n",
        substream->pcm->device, (decodedStatus.ui32FreeMemSize + 4), prtd->buffer_size_diff,
        runtime->format, prtd->render_is_connected);
    return ret;
}

static int lg115x_dec_prepare (struct snd_pcm_substream *substream)
{
    int ret = RET_OK;

    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;

    LX_AUD_RENDER_PARAM_T paramCodec =
        { LX_AUD_INPUT_SYSTEM, LX_AUD_RENDER_LIPSYNC_PCM, 2, 32, LX_AUD_SAMPLING_FREQ_48_KHZ,
        LX_AUD_RENDER_LITTLE_ENDIAN, LX_AUD_RENDER_SIGNED, FALSE, FALSE
    };

    /* Set a renderer parameters. */
    paramCodec.input = LX_AUD_INPUT_SYSTEM;
    paramCodec.lipsyncType = LX_AUD_RENDER_LIPSYNC_PCM;
    paramCodec.ui32NumOfChannel =
        gAlsaDirectInfo[substream->pcm->device - ALSA_DEC_DEV_ID].numOfChannel;
    paramCodec.ui32BitPerSample =
        gAlsaDirectInfo[substream->pcm->device - ALSA_DEC_DEV_ID].bitPerSample;
    paramCodec.samplingFreq =
        gAlsaDirectInfo[substream->pcm->device - ALSA_DEC_DEV_ID].samplingFreq;
    paramCodec.endianType = LX_AUD_RENDER_LITTLE_ENDIAN;        ///< the endian of PCM, 0 is little, 1 is big
    paramCodec.signedType = LX_AUD_RENDER_SIGNED;       ///< the signed of PCM, 0 is signed, 1 is unsigned
    paramCodec.bSetMainRen = FALSE;     ///< Main Render mode for Main SRC control.(Main : SIF, HDMI Input Only)
    paramCodec.bSetTrickMode = FALSE;   ///< Render mode for trick play control.(TRUE : Decoder, FALSE : Mixer)
    prtd->bytes_per_sec =
        paramCodec.samplingFreq * paramCodec.ui32NumOfChannel * paramCodec.ui32BitPerSample / 8;

    runtime->status->hw_ptr = 0;

    /* save PCM format */
    prtd->sampling_freq = paramCodec.samplingFreq;
    prtd->channels = paramCodec.ui32NumOfChannel;
    prtd->bits_per_sample = paramCodec.ui32BitPerSample;
    prtd->sigend = paramCodec.signedType;
    prtd->endian = paramCodec.endianType;

    info ("Params(ch:%d)(bs:%d)(sr:%d)(big-endian:%d)(un-signed:%d)\n",
        paramCodec.ui32NumOfChannel, paramCodec.ui32BitPerSample, paramCodec.samplingFreq,
        paramCodec.endianType, paramCodec.signedType);

    if (prtd->render_is_connected == 1)
    {
        (void) AUDIO_DisconnectRenderer (prtd->renderer, prtd->decoder->alloc_dev);

        /* Disconnects a Audio Render & Master Device. */
        (void) AUDIO_DisconnectRenderer (prtd->renderer, prtd->alloc_dev_master);
        prtd->master_is_connected = 0;

        /* Close a Opened Audio Render Device. */
        AUDIO_CloseDecoder (prtd->decoder);
        ret = kcontrol_decoder_close (prtd->decoder);
        if (ret != RET_OK)
        {
            error ("decoder close is failed.\n");
        }

        ret = AUDIO_CloseRenderer (prtd->renderer);
        prtd->render_is_connected = 0;
        if (ret != RET_OK)
        {
            error ("AUDIO_CloseRenderer is failed.\n");
        }

        /* Open a Audio Decoder Device. */
        prtd->decoder = kcontrol_decoder_open (substream->pcm->device - ALSA_DEC_DEV_ID);
        if (!prtd->decoder)
            error ("AUDIO_OpenDecoder is failed.\n");
        AUDIO_OpenDecoder (prtd->decoder, substream->pcm->device - ALSA_DEC_DEV_ID);
        prtd->renderer = AUDIO_OpenRenderer (NULL, substream->pcm->device - ALSA_DEC_DEV_ID, FALSE);
        if (!prtd->renderer)
        {
            error ("AUDIO_OpenRenderer is failed.\n");

            /* Close a Opened Master Device. */
            (void) AUDIO_CloseMaster (prtd->alloc_dev_master);

            error ("AUDIO_CloseMaster is failed.\n");
            return -EIO;
        }
    }

    {
        LX_AUD_DECODER_PARAM_T decParam;

        decParam.input = LX_AUD_INPUT_SYSTEM;
        decParam.codecType =
            direct_convertLxCodec (gAlsaDirectInfo[substream->pcm->device - ALSA_DEC_DEV_ID].codec);
        if (decParam.codecType == LX_AUD_CODEC_PCM)
        {
            decParam.samplingFreq =
                gAlsaDirectInfo[substream->pcm->device - ALSA_DEC_DEV_ID].samplingFreq;
            decParam.pcmInfo.ui32NumberOfChannel =
                gAlsaDirectInfo[substream->pcm->device - ALSA_DEC_DEV_ID].numOfChannel;
            decParam.pcmInfo.ui32PcmBitsPerSample =
                gAlsaDirectInfo[substream->pcm->device - ALSA_DEC_DEV_ID].bitPerSample;
        }
        decParam.ui32LengthOfDSI = 0;
        ret = AUDIO_SetDecoderParam (prtd->decoder, &decParam);
        if (ret != RET_OK)
        {
            error ("AUDIO_SetDecoderParam is failed.\n");
            return ret;
        }
    }

    /* Set a Render Parameter Setting. */
    ret = AUDIO_SetRendererParam (prtd->renderer, &paramCodec);
    if (ret != RET_OK)
    {
        error ("AUDIO_SetRendererParam is failed.\n");
        return ret;
    }

    /* Disables a audio Lip Sync Mode by default because of calling this function for audio only play. */
    ret = AUDIO_EnableLipsync (prtd->renderer, FALSE);
    if (ret != RET_OK)
    {
        error ("AUDIO_EnableLipsync is failed.\n");
        return ret;
    }

    /* Connect a Audio Render & Render Device. */
    if (prtd->render_is_connected != 1)
    {
        ret = AUDIO_ConnectRenderer (prtd->renderer, prtd->decoder->alloc_dev);
        if (ret != RET_OK)
        {
            error ("AUDIO_ConnectRenderer(render) is failed.\n");
            return ret;
        }

        /* Set a connected status for render. */
        prtd->render_is_connected = 1;
    }

    /* Connect a Audio Render & Master Device. */
    if (prtd->master_is_connected != 1)
    {
        ret = AUDIO_ConnectRenderer (prtd->renderer, prtd->alloc_dev_master);
        if (ret != RET_OK)
        {
            error ("AUDIO_ConnectRenderer(master) is failed.\n");

            /* Disconnects a Audio Render & Render Device. */
            ret = AUDIO_DisconnectRenderer (prtd->renderer, prtd->renderer->alloc_dev);
            if (ret != RET_OK)
            {
                error ("AUDIO_DisconnectRenderer(render) is failed.\n");
            }
            return ret;
        }

        prtd->master_is_connected = 1;
    }

    /* Check a current clip buffer size. */
    ret = _prepare_decoder (substream);

    return ret;

}

static int lg115x_pcm_prepare_locked (struct snd_pcm_substream *substream)
{
    int ret = RET_OK;

    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;
    snd_pcm_format_t pcm_format = runtime->format;      /* SNDRV_PCM_FORMAT_* */

    LX_AUD_RENDER_PARAM_T paramCodec =
        { LX_AUD_INPUT_SYSTEM, LX_AUD_RENDER_LIPSYNC_PCM, 2, 32, LX_AUD_SAMPLING_FREQ_48_KHZ,
        LX_AUD_RENDER_LITTLE_ENDIAN, LX_AUD_RENDER_SIGNED, FALSE, FALSE
    };

    if (substream->stream == SNDRV_PCM_STREAM_CAPTURE)
        return lg115x_cap_prepare (substream);
    else if (prtd->decoder)
        return lg115x_dec_prepare (substream);

    /* Set a renderer parameters. */
    paramCodec.input = LX_AUD_INPUT_SYSTEM;
    paramCodec.lipsyncType = LX_AUD_RENDER_LIPSYNC_PCM;
    paramCodec.ui32NumOfChannel = runtime->channels;
    paramCodec.ui32BitPerSample = runtime->sample_bits;
    paramCodec.samplingFreq = runtime->rate;
    paramCodec.endianType = LX_AUD_RENDER_LITTLE_ENDIAN;        ///< the endian of PCM, 0 is little, 1 is big
    paramCodec.signedType = LX_AUD_RENDER_SIGNED;       ///< the signed of PCM, 0 is signed, 1 is unsigned
    paramCodec.bSetMainRen = FALSE;     ///< Main Render mode for Main SRC control.(Main : SIF, HDMI Input Only)
    paramCodec.bSetTrickMode = FALSE;   ///< Render mode for trick play control.(TRUE : Decoder, FALSE : Mixer)
    prtd->bytes_per_sec = runtime->rate * runtime->channels * runtime->sample_bits / 8;

    runtime->status->hw_ptr = 0;

    /* Set a endian and signed type for PCM data. */
    switch (pcm_format)
    {
        case SNDRV_PCM_FORMAT_S8:
        case SNDRV_PCM_FORMAT_S16_LE:
        case SNDRV_PCM_FORMAT_S24_LE:
        case SNDRV_PCM_FORMAT_S32_LE:
        case SNDRV_PCM_FORMAT_S24_3LE:
            paramCodec.endianType = LX_AUD_RENDER_LITTLE_ENDIAN;        ///< the endian of PCM, 0 is little, 1 is big
            paramCodec.signedType = LX_AUD_RENDER_SIGNED;       ///< the signed of PCM, 0 is signed, 1 is unsigned
            break;

        case SNDRV_PCM_FORMAT_U8:
        case SNDRV_PCM_FORMAT_U16_LE:
        case SNDRV_PCM_FORMAT_U24_LE:
        case SNDRV_PCM_FORMAT_U32_LE:
        case SNDRV_PCM_FORMAT_U24_3LE:
            paramCodec.endianType = LX_AUD_RENDER_LITTLE_ENDIAN;        ///< the endian of PCM, 0 is little, 1 is big
            paramCodec.signedType = LX_AUD_RENDER_UNSIGNED;     ///< the signed of PCM, 0 is signed, 1 is unsigned
            break;

        case SNDRV_PCM_FORMAT_S16_BE:
        case SNDRV_PCM_FORMAT_S24_BE:
        case SNDRV_PCM_FORMAT_S32_BE:
        case SNDRV_PCM_FORMAT_S24_3BE:
            paramCodec.endianType = LX_AUD_RENDER_BIG_ENDIAN;   ///< the endian of PCM, 0 is little, 1 is big
            paramCodec.signedType = LX_AUD_RENDER_SIGNED;       ///< the signed of PCM, 0 is signed, 1 is unsigned
            break;

        case SNDRV_PCM_FORMAT_U16_BE:
        case SNDRV_PCM_FORMAT_U24_BE:
        case SNDRV_PCM_FORMAT_U32_BE:
        case SNDRV_PCM_FORMAT_U24_3BE:
            paramCodec.endianType = LX_AUD_RENDER_BIG_ENDIAN;   ///< the endian of PCM, 0 is little, 1 is big
            paramCodec.signedType = LX_AUD_RENDER_UNSIGNED;     ///< the signed of PCM, 0 is signed, 1 is unsigned
            break;

        default:
            paramCodec.endianType = LX_AUD_RENDER_LITTLE_ENDIAN;        ///< the endian of PCM, 0 is little, 1 is big
            paramCodec.signedType = LX_AUD_RENDER_SIGNED;       ///< the signed of PCM, 0 is signed, 1 is unsigned
            break;
    }

    info ("Params(ch:%d)(bs:%d)(sr:%d)(big-endian:%d)(un-signed:%d)\n",
        paramCodec.ui32NumOfChannel, paramCodec.ui32BitPerSample, paramCodec.samplingFreq,
        paramCodec.endianType, paramCodec.signedType);

    /* if changed PCM foramt, restart render device */
    if ((paramCodec.samplingFreq != prtd->sampling_freq)
        || (paramCodec.ui32NumOfChannel != prtd->channels)
        || (paramCodec.ui32BitPerSample != prtd->bits_per_sample)
        || (paramCodec.signedType != prtd->sigend) || (paramCodec.endianType != prtd->endian))
    {
        info ("PCM format is changed. Re-config renderer device\n");

        /* save PCM format */
        prtd->sampling_freq = paramCodec.samplingFreq;
        prtd->channels = paramCodec.ui32NumOfChannel;
        prtd->bits_per_sample = paramCodec.ui32BitPerSample;
        prtd->sigend = paramCodec.signedType;
        prtd->endian = paramCodec.endianType;
    }
    else
    {
        info ("Same PCM format\n");

        return ret;
    }

    if (prtd->render_is_connected == 1)
    {
        /* Disconnects a Audio Render & Render Device. */
        ret = AUDIO_DisconnectRenderer (prtd->renderer, prtd->renderer->alloc_dev);

        /* Disconnects a Audio Render & Master Device. */
        ret = AUDIO_DisconnectRenderer (prtd->renderer, prtd->alloc_dev_master);
        prtd->master_is_connected = 0;

        /* Close a Opened Audio Render Device. */
        ret = AUDIO_CloseRenderer (prtd->renderer);
        prtd->render_is_connected = 0;
        if (ret != RET_OK)
        {
            error ("AUDIO_CloseRenderer is failed.\n");
        }

        /* Open a Audio Decoder Device. */
        prtd->renderer = AUDIO_OpenRenderer (NULL, ALSA_GET_INDEX (substream->pcm->device), FALSE);
        if (!prtd->renderer)
        {
            error ("AUDIO_OpenRenderer is failed.\n");

            /* Close a Opened Master Device. */
            (void) AUDIO_CloseMaster (prtd->alloc_dev_master);

            error ("AUDIO_CloseMaster is failed.\n");
            return -EIO;
        }
    }

    /* Set a Render Parameter Setting. */
    ret = AUDIO_SetRendererParam (prtd->renderer, &paramCodec);
    if (ret != RET_OK)
    {
        error ("AUDIO_SetRendererParam is failed.\n");
        return ret;
    }

    /* Disables a audio Lip Sync Mode by default because of calling this function for audio only play. */
    ret = AUDIO_EnableLipsync (prtd->renderer, FALSE);
    if (ret != RET_OK)
    {
        error ("AUDIO_EnableLipsync is failed.\n");
        return ret;
    }

    /* Connect a Audio Render & Render Device. */
    if (prtd->render_is_connected != 1)
    {
        if (gbUseNewModule && gbUseDsp0NewModule)
        {
            ret =
                AUDIO_ConnectRenderer_Bypass (prtd->renderer, prtd->renderer->alloc_dev,
                1024, 2048);
            if (ret != RET_OK)
            {
                error ("AUDIO_ConnectRenderer_Bypass() failed.\n");
                return ret;
            }
        }
        ret = AUDIO_ConnectRenderer (prtd->renderer, prtd->renderer->alloc_dev);
        if (ret != RET_OK)
        {
            error ("AUDIO_ConnectRenderer(render) is failed.\n");
            return ret;
        }

        /* Set a connected status for render. */
        prtd->render_is_connected = 1;
    }

    /* Connect a Audio Render & Master Device. */
    if (prtd->master_is_connected != 1)
    {
        ret = AUDIO_ConnectRenderer (prtd->renderer, prtd->alloc_dev_master);
        if (ret != RET_OK)
        {
            error ("AUDIO_ConnectRenderer(master) is failed.\n");

            /* Disconnects a Audio Render & Render Device. */
            ret = AUDIO_DisconnectRenderer (prtd->renderer, prtd->renderer->alloc_dev);
            if (ret != RET_OK)
            {
                error ("AUDIO_DisconnectRenderer(render) is failed.\n");
            }
            return ret;
        }

        prtd->master_is_connected = 1;
    }

    //Adjust a Audio Guidance mixer gain for main audio decoder
    if (substream->pcm->device == AUDIO_GUIDANCE_MIXER_INDEX)
        sndout_adjust_audio_guidance_gain (sndout_get_main_audio_master_index ());

    /* Check a current clip buffer size. */
    ret = _prepare_renderer (substream);

    return ret;
}

static int lg115x_pcm_prepare (struct snd_pcm_substream *substream)
{
    int ret;

    AUDIO_RestartLock (__func__, __LINE__);
    ret = lg115x_pcm_prepare_locked (substream);
    AUDIO_RestartUnlock (__func__, __LINE__);

    return ret;
}

static int lg115x_cap_trigger (struct snd_pcm_substream *substream, int cmd)
{
    int ret = RET_OK;

    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;

    debug ("cap cmd = %d\n", cmd);

    if (substream->stream != SNDRV_PCM_STREAM_CAPTURE)
    {
        error ("this device is not capture\n");
        return -EIO;
    }

    switch (cmd)
    {
        case SNDRV_PCM_TRIGGER_START:
        case SNDRV_PCM_TRIGGER_PAUSE_RELEASE:
        case SNDRV_PCM_TRIGGER_RESUME:
            /* Start a Audio Capture. */
            info ("start..\n");

            AUDIO_CapSetUpdatedWork (prtd->capturer, &prtd->updated_work);

            if (substream->pcm->device == ALAS_CAP_ENC_HW_NUM)
            {
                if (prtd->encoder)
                {
                    ret = AUDIO_StartEncoder (prtd->encoder);
                    if (ret != RET_OK)
                    {
                        error ("AUDIO_StartEncoder() is failed.\n");
                        break;
                    }
                    else
                    {
                        decoder_enable_atmos_decoding (false);
                        info ("start encoder. disable atmos decoding.\n");
                    }
                }
                _gAlsaCaptureInfo.enc_info.status = 1;  // running
            }

            ret = AUDIO_StartCapturer (prtd->capturer);
            if (ret != RET_OK)
            {
                error ("AUDIO_StartCapturer is failed.\n");
                break;
            }
            else
            {
                info ("start capturer\n");
            }

            /* Update a running status. */
            prtd->running = ALSA_DEVICE_RUNNING;

            /* Check a max mixer deice number. */
            if (substream->pcm->device >= ALSA_DEVICE_NUM + ALSA_CAP_DEVICE_NUM)
            {
                error ("Device number is error!!!(device = %d)\n", substream->pcm->device);
                return -EIO;
            }

            if (cmd == SNDRV_PCM_TRIGGER_RESUME)
                queue_work (system_wq, &prtd->updated_work);
            break;

        case SNDRV_PCM_TRIGGER_STOP:
        case SNDRV_PCM_TRIGGER_SUSPEND:
        case SNDRV_PCM_TRIGGER_PAUSE_PUSH:
            /* Stop a Audio Capture. */
            info ("stop..\n");
            ret = AUDIO_StopCapturer (prtd->capturer);
            if (ret != RET_OK)
            {
                error ("AUDIO_StopCapturer is failed.\n");
            }

            if (substream->pcm->device == ALAS_CAP_ENC_HW_NUM)
            {
                if (prtd->encoder)
                {
                    ret = AUDIO_StopEncoder (prtd->encoder);
                    if (ret != RET_OK)
                    {
                        error ("AUDIO_StopEncoder() is failed.\n");
                    }

                    decoder_enable_atmos_decoding (true);
                    info ("stop encoder. enable atmos decoding.\n");
                }
                _gAlsaCaptureInfo.enc_info.status = 0;  // idle
            }

            /* Update a running status. */
            prtd->running = ALSA_DEVICE_STOP;
            break;

        default:
            return -EINVAL;
    }

    info ("completed.(cap device:%d)(cmd:%d)(running:%d)(state:%d)\n",
        substream->pcm->device, cmd, prtd->running, runtime->status->state);

    return RET_OK;
}

static int _trigger_renderer (struct snd_pcm_substream *substream, int cmd)
{
    int ret = RET_OK;
    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;
    unsigned int free_size = 0;
    LX_AUD_RENDERED_STATUS_T renderedStatus;

    /* Check a Audio Render Buffer Status. */
    ret = AUDIO_GetRenderedStatus (prtd->renderer, &renderedStatus);
    if (ret != RET_OK)
        error ("AUDIO_GetRenderedStatus is failed.\n");

    /* Compute a free render buffer size. */
    free_size = (renderedStatus.ui32FreeMemSize + 4) - prtd->buffer_size_diff;

    info ("completed.(device:%d)(cmd:%d)(running:%d)(free_size:%d)(state:%d)\n",
        substream->pcm->device, cmd, prtd->running, free_size, runtime->status->state);
    return ret;
}

static int _trigger_decoder (struct snd_pcm_substream *substream, int cmd)
{
    int ret = RET_OK;
    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;
    unsigned int free_size = 0;
    LX_AUD_DECODED_STATUS_T decodedStatus;

    /* Check a Audio Decoder Buffer Status. */
    ret = AUDIO_GetDecodedStatus (prtd->decoder, &decodedStatus);
    if (ret != RET_OK)
        error ("AUDIO_GetDecodedStatus is failed.\n");

    /* Compute a free decoder buffer size. */
    free_size = (decodedStatus.ui32FreeMemSize + 4) - prtd->buffer_size_diff;

    info ("completed.(device:%d)(cmd:%d)(running:%d)(free_size:%d)(state:%d)\n",
        substream->pcm->device, cmd, prtd->running, free_size, runtime->status->state);
    return ret;
}

static int lg115x_pcm_trigger (struct snd_pcm_substream *substream, int cmd)
{
    int ret = RET_OK;

    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;

    if (substream->stream == SNDRV_PCM_STREAM_CAPTURE)
        return lg115x_cap_trigger (substream, cmd);

    switch (cmd)
    {
        case SNDRV_PCM_TRIGGER_START:
        case SNDRV_PCM_TRIGGER_PAUSE_RELEASE:
        case SNDRV_PCM_TRIGGER_RESUME:
            /* Start a Audio Render. */
            info ("start..\n");

            if (prtd->decoder)
                AUDIO_DecSetUpdatedWork (prtd->decoder, &prtd->updated_work);
            else
                AUDIO_RenSetUpdatedWork (prtd->renderer, &prtd->updated_work);

            if (prtd->decoder)
                ret = AUDIO_StartDecoder (prtd->decoder);

            ret = AUDIO_StartRenderer (prtd->renderer);
            if (ret != RET_OK)
            {
                error ("AUDIO_StartRenderer is failed.\n");
                break;
            }

            /* Update a running status. */
            prtd->running = ALSA_DEVICE_RUNNING;

            /* Check a max mixer deice number. */
            if (substream->pcm->device >= ALSA_DEVICE_NUM)
            {
                error ("Device number is error!!!(device = %d)\n", substream->pcm->device);
                return -EIO;
            }

            if (cmd == SNDRV_PCM_TRIGGER_RESUME)
                queue_work (system_wq, &prtd->updated_work);
            break;

        case SNDRV_PCM_TRIGGER_DRAIN:
        {
            info ("draining..\n");
            /* send EOS to DSP */
            if (prtd->decoder)
            {
                LX_AUD_DECODER_FEED_T decFeed = { 0, };

                decFeed.pBuffer = 0;
                decFeed.statusBuffer = LX_AUD_BUFFER_END;
                decFeed.ui32BufferSize = 0;
                decFeed.ui64TimeStamp = 0;
                decFeed.ui32RepeatNumber = 1;
                decFeed.bUseGstcClock = FALSE;
                ret = AUDIO_FeedDec (prtd->decoder, &decFeed);
            }
            else
            {
                LX_AUD_RENDER_FEED_T renFeed = { 0, };

                renFeed.pBuffer = 0;
                renFeed.statusBuffer = LX_AUD_BUFFER_END;
                renFeed.ui32BufferSize = 0;
                renFeed.ui64TimeStamp = 0;
                renFeed.ui32RepeatNumber = 1;
                renFeed.bUseGstcClock = FALSE;
                renFeed.dataType = LX_AUD_DATA_PCM;
                ret = AUDIO_FeedRen (prtd->renderer, &renFeed);
            }
            if (ret != RET_OK)
                error ("feed failed\n");

            break;
        }

        case SNDRV_PCM_TRIGGER_STOP:
        case SNDRV_PCM_TRIGGER_SUSPEND:
        case SNDRV_PCM_TRIGGER_PAUSE_PUSH:
            /* Stop a Audio Render. */
            info ("stop..\n");
            if (prtd->decoder)
                ret = AUDIO_StopDecoder (prtd->decoder);
            ret = AUDIO_StopRenderer (prtd->renderer);
            if (ret != RET_OK)
            {
                error ("AUDIO_StopRenderer is failed.\n");
            }
            else
            {
                /* Update a running status. */
                prtd->running = ALSA_DEVICE_STOP;
            }
            break;

        default:
            return -EINVAL;
    }

    /* Check a Audio Render Buffer Status. */
    if (prtd->decoder)
        ret = _trigger_decoder (substream, cmd);
    else
        ret = _trigger_renderer (substream, cmd);

    return ret;
}

static snd_pcm_uframes_t lg115x_cap_pointer (struct snd_pcm_substream *substream)
{
    int ret = RET_OK;

    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;

    unsigned int used_size = 0, read_ptr_byte = 0;
    LX_AUD_CAPTURE_CAPTURED_INFO_T capInfo;
#ifdef HW_PTR_DEBUG
    static int hw_ptr = 0, appl_ptr = 0, state = 0;
#endif

    if (substream->stream != SNDRV_PCM_STREAM_CAPTURE)
    {
        error ("this device is not capture\n");
        return -EIO;
    }

    mutex_lock (&prtd->write_lock);

    /* Check a Audio Capture Buffer Status. */
    ret = AUDIO_GetCapturedInfo (prtd->capturer, &capInfo);
    if (ret != RET_OK)
    {
        error ("AUDIO_GetCapturedInfo is failed.\n");
        mutex_unlock (&prtd->write_lock);
        return ret;
    }
    if ((substream->pcm->device == ALAS_CAP_ENC_HW_NUM)
        && (_gAlsaCaptureInfo.enc_info.codec == AENC_ENCODE_AAC))
    {
        used_size = capInfo.ui32RemainIndex * SIZE_OF_AENC_DATA_T;
        debug ("au_count=%u, used_size=%u\n", capInfo.ui32RemainIndex, used_size);
    }
    else
    {
        used_size = capInfo.ui32UsedSize;       // - prtd->buffer_size_diff;    }
    }

    /* Compute a PCM buffer write pointer. */
    read_ptr_byte = (prtd->read_ptr + used_size) % frames_to_bytes (runtime, runtime->buffer_size);

    debug ("completed.(cap device:%d)(read_ptr:%d)(ret_read_ptr:%d)(used_size:%d)(state:%d)\n",
        substream->pcm->device, prtd->read_ptr, read_ptr_byte, used_size, runtime->status->state);

#ifdef HW_PTR_DEBUG
    //if (prtd->first_copy || prtd->write_bytes_total > prtd->bytes_per_sec * ALSA_PRINT_DURATION)
    if (hw_ptr != runtime->status->hw_ptr || appl_ptr != runtime->control->appl_ptr
        || state != runtime->status->state)
        info ("hw_ptr(%d) buffer_size(%d) appl_ptr(%d) state(%d)\n", runtime->status->hw_ptr,
            runtime->buffer_size, runtime->control->appl_ptr, runtime->status->state);

    hw_ptr = runtime->status->hw_ptr;
    appl_ptr = runtime->control->appl_ptr;
    state = runtime->status->state;
#endif
    mutex_unlock (&prtd->write_lock);

    return bytes_to_frames (runtime, read_ptr_byte);
}

static snd_pcm_uframes_t _pointer_renderer (struct snd_pcm_substream *substream)
{
    int ret = RET_OK;
    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;
    unsigned int free_size = 0, read_ptr_byte = 0;
#ifdef HW_PTR_DEBUG
    static int hw_ptr = 0, appl_ptr = 0, state = 0;
#endif
    LX_AUD_RENDERED_STATUS_T renderedStatus;

    mutex_lock (&prtd->write_lock);
    /* Check a Audio Render Buffer Status. */
    ret = AUDIO_GetRenderedStatus (prtd->renderer, &renderedStatus);
    if (ret != RET_OK)
    {
        error ("AUDIO_GetRenderedStatus is failed.\n");
        mutex_unlock (&prtd->write_lock);
        return RET_OK;
    }

    /* Compute a free render buffer size. */
    free_size = (renderedStatus.ui32FreeMemSize + 4) - prtd->buffer_size_diff;

    /* Compute a PCM buffer read pointer. */
    read_ptr_byte = (prtd->write_ptr + free_size) % frames_to_bytes (runtime, runtime->buffer_size);

    debug ("completed.(device:%d)(write_ptr:%d)(read_ptr:%d)(free_size:%d)(state:%d)\n",
        substream->pcm->device, prtd->write_ptr, read_ptr_byte, free_size, runtime->status->state);
#ifdef HW_PTR_DEBUG
    //if (prtd->first_copy || prtd->write_bytes_total > prtd->bytes_per_sec * ALSA_PRINT_DURATION)
    if (hw_ptr != runtime->status->hw_ptr || appl_ptr != runtime->control->appl_ptr
        || state != runtime->status->state)
        info ("hw_ptr(%d) buffer_size(%d) appl_ptr(%d) state(%d)\n", runtime->status->hw_ptr,
            runtime->buffer_size, runtime->control->appl_ptr, runtime->status->state);

    hw_ptr = runtime->status->hw_ptr;
    appl_ptr = runtime->control->appl_ptr;
    state = runtime->status->state;
#endif
    mutex_unlock (&prtd->write_lock);

    /* buffer empty, but read pointer is not moved */
    if (free_size == snd_pcm_lib_buffer_bytes (substream)
        && prtd->prev_read_ptr_byte == read_ptr_byte)
    {
        int inc_unit = snd_pcm_lib_buffer_bytes (substream) / 4;

        if (prtd->fake_pointer < 0)
            prtd->fake_pointer = read_ptr_byte;
        prtd->fake_pointer = (prtd->fake_pointer + inc_unit) % snd_pcm_lib_buffer_bytes (substream);
        read_ptr_byte = prtd->fake_pointer;
        info ("advanced read_ptr_byte falsely to %d", read_ptr_byte);
    }
    else
    {
        if (prtd->fake_pointer >= 0)
        {
            info ("fake advance end. read_ptr_byte %d fake_pointer %d free_size %d", read_ptr_byte,
                prtd->fake_pointer, free_size);
            prtd->fake_pointer = -1;
        }
        prtd->prev_read_ptr_byte = read_ptr_byte;
    }
    return bytes_to_frames (runtime, read_ptr_byte);

}

static snd_pcm_uframes_t _pointer_decoder (struct snd_pcm_substream *substream)
{
    int ret = RET_OK;
    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;
    unsigned int free_size = 0, read_ptr_byte = 0;
#ifdef HW_PTR_DEBUG
    static int hw_ptr = 0, appl_ptr = 0, state = 0;
#endif
    LX_AUD_DECODED_STATUS_T decodedStatus;

    mutex_lock (&prtd->write_lock);
    /* Check a Audio Decoder Buffer Status. */
    ret = AUDIO_GetDecodedStatus (prtd->decoder, &decodedStatus);
    if (ret != RET_OK)
    {
        error ("AUDIO_GetDecodedStatus is failed.\n");
        mutex_unlock (&prtd->write_lock);
        return RET_OK;
    }

    /* Compute a free decoder buffer size. */
    free_size = (decodedStatus.ui32FreeMemSize + 4) - prtd->buffer_size_diff;

    /* Compute a PCM buffer read pointer. */
    read_ptr_byte = (prtd->write_ptr + free_size) % frames_to_bytes (runtime, runtime->buffer_size);

    debug ("completed.(device:%d)(write_ptr:%d)(read_ptr:%d)(free_size:%d)(state:%d)\n",
        substream->pcm->device, prtd->write_ptr, read_ptr_byte, free_size, runtime->status->state);
#ifdef HW_PTR_DEBUG
    //if (prtd->first_copy || prtd->write_bytes_total > prtd->bytes_per_sec * ALSA_PRINT_DURATION)
    if (hw_ptr != runtime->status->hw_ptr || appl_ptr != runtime->control->appl_ptr
        || state != runtime->status->state)
        info ("hw_ptr(%d) buffer_size(%d) appl_ptr(%d) state(%d)\n", runtime->status->hw_ptr,
            runtime->buffer_size, runtime->control->appl_ptr, runtime->status->state);

    hw_ptr = runtime->status->hw_ptr;
    appl_ptr = runtime->control->appl_ptr;
    state = runtime->status->state;
#endif
    mutex_unlock (&prtd->write_lock);

    return bytes_to_frames (runtime, read_ptr_byte);

}

static snd_pcm_uframes_t lg115x_pcm_pointer (struct snd_pcm_substream *substream)
{
    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;

    if (substream->stream == SNDRV_PCM_STREAM_CAPTURE)
        return lg115x_cap_pointer (substream);

    if (prtd->decoder)
        return _pointer_decoder (substream);
    else
        return _pointer_renderer (substream);
}

static int lg115x_cap_copy (struct snd_pcm_substream *substream,
    int channel, snd_pcm_uframes_t pos, void __user * buf, snd_pcm_uframes_t count)
{
    int ret = RET_OK;

    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;

    unsigned long long pts;
    unsigned int dataLen;
    unsigned int used_size = 0;
    unsigned long byte_size = 0;

    LX_AUD_CAPTURE_CAPTURED_INFO_T capInfo;
    LX_AUD_CAPTURE_CAPTURED_DATA_T capData;

    if (substream->stream != SNDRV_PCM_STREAM_CAPTURE)
    {
        error ("this device is not capture\n");
        return -EIO;
    }

    /* Check a Audio Capture Buffer Status. */
    ret = AUDIO_GetCapturedInfo (prtd->capturer, &capInfo);
    if (ret != RET_OK)
    {
        error ("AUDIO_GetCapturedInfo is failed.\n");
        return ret;
    }

    /* Compute a used capture buffer size. */
    if ((substream->pcm->device == ALAS_CAP_ENC_HW_NUM)
        && (_gAlsaCaptureInfo.enc_info.codec == AENC_ENCODE_AAC))
    {
        used_size = capInfo.ui32RemainIndex * SIZE_OF_AENC_DATA_T;      // - prtd->buffer_size_diff;
    }
    else
    {
        used_size = capInfo.ui32UsedSize;       // - prtd->buffer_size_diff;
    }

    /* Compute a PCM buffer read bytes. */
    byte_size = frames_to_bytes (runtime, count);

    debug ("used_size=%u, pos=%lu, count=%lu, runtime->frame_bits=%u, byte_size=%lu\n",
        used_size, pos, count, runtime->frame_bits, byte_size);

    /* Check a Audio capture Buffer Status. */
    if (used_size < (unsigned int) byte_size)
    {
        info ("used_size is small.(used_size:%d)(byte_size:%d)\n", used_size,
            (unsigned int) byte_size);

        return ret;
    }

    /* Capture data */
    if (substream->pcm->device == ALAS_CAP_ENC_HW_NUM)  // encoder path
    {
        LX_AUD_CAPTURE_CAPTURED_INFO_T auinfo = { 0, };

        if (_gAlsaCaptureInfo.enc_info.codec == AENC_ENCODE_AAC)
        {
            ret = AUDIO_GetCapturedInfo (prtd->capturer, &auinfo);
            if (ret != RET_OK)
            {
                //mutex_unlock (&prtd->write_lock);
                error ("AUDIO_GetCapturedInfo() err\n");
                return ret;
            }

            // capture in AU
            capData.pBuffer = ((aenc_data_t *) buf)->pData;
            capData.ui32BufSize = auinfo.ui32SizeOfAu;
            dataLen = auinfo.ui32SizeOfAu;
            if (copy_to_user ((void __user *) (&(((aenc_data_t *) buf)->dataLen)), &dataLen,
                    sizeof (unsigned int)))
                debug ("copy_to_user(dataLen) err\n");

            debug ("cap buf: ausize=%d, remainidx=%d, usedsize=%d, freesize=%d\n",
                auinfo.ui32SizeOfAu, auinfo.ui32RemainIndex, auinfo.ui32UsedSize,
                auinfo.ui32FreeSize);
        }
        else
        {
            capData.pBuffer = buf;
            capData.ui32BufSize = byte_size;
        }
    }
    else                        // pcm path
    {
        capData.pBuffer = buf;
        capData.ui32BufSize = byte_size;
    }
    mutex_lock (&prtd->write_lock);
    ret = AUDIO_GetCapturedData (prtd->capturer, &capData);
    if (ret != RET_OK)
    {
        mutex_unlock (&prtd->write_lock);
        error ("AUDIO_GetCapturedData is failed.\n");
        return ret;
    }
    debug ("cap buf: size=%llu, pts=%u, gstc=%u\n", capData.auInfo.ui64Size,
        capData.auInfo.ui32TimeStamp, capData.auInfo.ui32Gstc);

    if (_gAlsaCaptureInfo.cap_disable && (substream->pcm->device != ALAS_CAP_ENC_HW_NUM))
    {
        debug ("capture disabled. send null data\n");
        memset (buf, 0x0, byte_size);
    }

    /* Updates a buffer write pointer. */
    if ((substream->pcm->device == ALAS_CAP_ENC_HW_NUM)
        && (_gAlsaCaptureInfo.enc_info.codec == AENC_ENCODE_AAC))
    {
        prtd->read_ptr =
            (prtd->read_ptr + SIZE_OF_AENC_DATA_T) % frames_to_bytes (runtime,
            runtime->buffer_size);
        pts = capData.auInfo.ui32Gstc;
        if (copy_to_user (&((aenc_data_t *) buf)->pts, &pts, sizeof (unsigned long long)))
            debug ("copy_to_user(pts) err\n");

        _gAlsaCaptureInfo.enc_info.pts = pts;
    }
    else
    {
        prtd->read_ptr =
            (prtd->read_ptr + byte_size) % frames_to_bytes (runtime, runtime->buffer_size);
    }
    prtd->write_bytes_total += byte_size;
    mutex_unlock (&prtd->write_lock);

    /* Check a Audio Capture Buffer Status. */
    ret = AUDIO_GetCapturedInfo (prtd->capturer, &capInfo);
    if (ret != RET_OK)
    {
        error ("AUDIO_GetCapturedInfo is failed.\n");
        return ret;
    }

    /* Compute a used capture buffer size. */
    used_size = capInfo.ui32UsedSize;   // - prtd->buffer_size_diff;

    if (prtd->first_copy || prtd->write_bytes_total > prtd->bytes_per_sec * ALSA_PRINT_DURATION)
    {
        info ("completed.(device:%d)(cnt:%lu)(read:%u)(free:%d)(ch:%d)(pos:%lu)(state:%d)\n",
            substream->pcm->device, count, prtd->read_ptr, used_size, channel, pos,
            runtime->status->state);
    }

    debug ("completed.(device:%d)(cnt:%lu)(read:%u)(used:%d)(ch:%d)(pos:%lu)(state:%d)\n",
        substream->pcm->device, count, prtd->read_ptr, used_size, channel, pos,
        runtime->status->state);
    return ret;
}

static int _copy2ren (struct snd_pcm_substream *substream,
    int channel, snd_pcm_uframes_t pos, void __user * buf, snd_pcm_uframes_t count)
{
    int ret = RET_OK;
    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;
    unsigned int free_size = 0;
    unsigned long byte_size = 0;
    unsigned int count_recovery = 0;
    LX_AUD_RENDER_FEED_T renFeed;
    LX_AUD_RENDERED_STATUS_T renderedStatus;

#ifdef ENABLE_ALSA_DUMP
    unsigned char *pMemBuf;
#endif

    /* Check a Audio Render Buffer Status. */
    ret = AUDIO_GetRenderedStatus (prtd->renderer, &renderedStatus);
    if (ret != RET_OK)
    {
        error ("AUDIO_GetRenderedStatus is failed.\n");
        return RET_OK;
    }

    /* Compute a free render buffer size. */
    free_size = (renderedStatus.ui32FreeMemSize + 4) - prtd->buffer_size_diff;

    /* Compute a PCM buffer write bytes. */
    byte_size = frames_to_bytes (runtime, count);

    /* Check a Audio Render Buffer Status. */
    if (free_size < (unsigned int) byte_size)
    {
        info ("free_size is small.(free_size:%d)(byte_size:%d)\n", free_size,
            (unsigned int) byte_size);

        return ret;
    }

    /* Set a PCM buffer size and buffer address pointer . */
    renFeed.pBuffer = buf;
    renFeed.statusBuffer = LX_AUD_BUFFER_START;
    renFeed.ui32BufferSize = byte_size;
    renFeed.ui64TimeStamp = 0;
    renFeed.ui32RepeatNumber = 1;
    renFeed.bUseGstcClock = FALSE;
    renFeed.dataType = LX_AUD_DATA_PCM;

    mutex_lock (&_gAlsaSema);
    if (gbAlsaDumpEnable == TRUE && substream->pcm->device == gAlsaDevice)
    {
        if (gAlsaWriteOffset + byte_size < gAlsaWriteSize)
        {
            if (copy_from_user (gAlsaMemBuf + gAlsaWriteOffset, (void __user *) buf, byte_size))
            {
                mutex_unlock (&_gAlsaSema);
                return RET_ERROR;
            }
            gAlsaWriteOffset += byte_size;
            info ("Alsa mem copied: device: %d\t  byte_size: %ld\t gAlsaWriteOffset: %d\n",
                substream->pcm->device, byte_size, gAlsaWriteOffset);
        }
    }
    mutex_unlock (&_gAlsaSema);

    mutex_lock (&prtd->write_lock);
    /* Feeds a audio PCM data. */
    ret = AUDIO_FeedRen (prtd->renderer, &renFeed);
    if (ret != RET_OK)
    {
        error ("Err : init -> feed.\n");

        /* Buffer Recovery */
        for (count_recovery = 0; count_recovery < MAX_COUNT_RECOVERY; count_recovery++)
        {
            ret = KDRV_AUDIO_BufferInitRen (prtd->renderer);
            if (ret != RET_OK)
            {
                error ("KDRV_AUDIO_BufferInitRen is failed.\n");
                continue;
            }

            /* Feeds a audio PCM data. */
            ret = AUDIO_FeedRen (prtd->renderer, &renFeed);
            if (ret != RET_OK)
            {
                error ("AUDIO_FeedRen is failed.\n");
                continue;
            }
            else
            {
                error ("Buffer recoverying is successed(count_recovery = %d).\n", count_recovery);
                break;
            }
        }

        if (ret != RET_OK)
        {
            error ("Buffer recoverying is failed.\n");
            ret = RET_OK;
        }
    }

    /* Updates a buffer write pointer. */
    prtd->write_ptr =
        (prtd->write_ptr + byte_size) % frames_to_bytes (runtime, runtime->buffer_size);
    prtd->write_bytes_total += byte_size;
    mutex_unlock (&prtd->write_lock);

    /* Check a Audio Render Buffer Status. */
    ret = AUDIO_GetRenderedStatus (prtd->renderer, &renderedStatus);
    if (ret != RET_OK)
    {
        error ("AUDIO_GetRenderedStatus is failed.\n");
        return RET_OK;
    }

    /* Compute a free render buffer size. */
    free_size = (renderedStatus.ui32FreeMemSize + 4) - prtd->buffer_size_diff;

    if (prtd->first_copy || prtd->write_bytes_total > prtd->bytes_per_sec * ALSA_PRINT_DURATION)
    {
        info ("completed.(device:%d)(cnt:%lu)(write:%u)(free:%d)(ch:%d)(pos:%lu)(state:%d)\n",
            substream->pcm->device, count, prtd->write_ptr, free_size, channel, pos,
            runtime->status->state);
    }

    debug ("completed.(device:%d)(cnt:%lu)(write:%u)(free:%d)(ch:%d)(pos:%lu)(state:%d)\n",
        substream->pcm->device, count, prtd->write_ptr, free_size, channel, pos,
        runtime->status->state);
    return ret;
}

static int _copy2dec (struct snd_pcm_substream *substream,
    int channel, snd_pcm_uframes_t pos, void __user * buf, snd_pcm_uframes_t count)
{
    int ret = RET_OK;
    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;
    unsigned int free_size = 0;
    unsigned long byte_size = 0;
    unsigned int count_recovery = 0;
    LX_AUD_DECODER_FEED_T decFeed;
    LX_AUD_DECODED_STATUS_T decodedStatus;

#ifdef ENABLE_ALSA_DUMP
    unsigned char *pMemBuf;
#endif

    /* Check a Audio Render Buffer Status. */
    ret = AUDIO_GetDecodedStatus (prtd->decoder, &decodedStatus);
    if (ret != RET_OK)
    {
        error ("AUDIO_GetDecodedStatus is failed.\n");
        return RET_OK;
    }

    /* Compute a free render buffer size. */
    free_size = (decodedStatus.ui32FreeMemSize + 4) - prtd->buffer_size_diff;

    /* Compute a PCM buffer write bytes. */
    byte_size = frames_to_bytes (runtime, count);

    /* Check a Audio Render Buffer Status. */
    if (free_size < (unsigned int) byte_size)
    {
        info ("free_size is small.(free_size:%d)(byte_size:%d)\n", free_size,
            (unsigned int) byte_size);

        return ret;
    }

    /* Set a PCM buffer size and buffer address pointer . */
    decFeed.pBuffer = buf;
    decFeed.statusBuffer = LX_AUD_BUFFER_START;
    decFeed.ui32BufferSize = byte_size;
    decFeed.ui64TimeStamp = 0;
    decFeed.ui32RepeatNumber = 1;
    decFeed.bUseGstcClock = FALSE;

    mutex_lock (&_gAlsaSema);
    if (gbAlsaDumpEnable == TRUE && substream->pcm->device == gAlsaDevice)
    {
        if (gAlsaWriteOffset + byte_size < gAlsaWriteSize)
        {
            if (copy_from_user (gAlsaMemBuf + gAlsaWriteOffset, (void __user *) buf, byte_size))
            {
                mutex_unlock (&_gAlsaSema);
                return RET_ERROR;
            }
            gAlsaWriteOffset += byte_size;
            info ("Alsa mem copied: device: %d\t  byte_size: %d\t gAlsaWriteOffset: %d\n",
                substream->pcm->device, (unsigned int) byte_size, gAlsaWriteOffset);
        }
    }
    mutex_unlock (&_gAlsaSema);

    mutex_lock (&prtd->write_lock);
    /* Feeds a audio PCM data. */
    ret = AUDIO_FeedDec (prtd->decoder, &decFeed);
    if (ret != RET_OK)
    {
        error ("Err : init -> feed.\n");

        /* Buffer Recovery */
        for (count_recovery = 0; count_recovery < MAX_COUNT_RECOVERY; count_recovery++)
        {
            ret = KDRV_AUDIO_BufferInitDec (prtd->decoder);
            if (ret != RET_OK)
            {
                error ("KDRV_AUDIO_BufferInitDec is failed.\n");
                continue;
            }

            /* Feeds a audio PCM data. */
            ret = AUDIO_FeedDec (prtd->decoder, &decFeed);
            if (ret != RET_OK)
            {
                error ("AUDIO_FeedDec is failed.\n");
                continue;
            }
            else
            {
                error ("Buffer recoverying is successed(count_recovery = %d).\n", count_recovery);
                break;
            }
        }

        if (ret != RET_OK)
        {
            error ("Buffer recoverying is failed.\n");
            ret = RET_OK;
        }
    }

    /* Updates a buffer write pointer. */
    prtd->write_ptr =
        (prtd->write_ptr + byte_size) % frames_to_bytes (runtime, runtime->buffer_size);
    prtd->write_bytes_total += byte_size;
    mutex_unlock (&prtd->write_lock);

    /* Check a Audio Decoder Buffer Status. */
    ret = AUDIO_GetDecodedStatus (prtd->decoder, &decodedStatus);
    if (ret != RET_OK)
    {
        error ("AUDIO_GetDecodedStatus is failed.\n");
        return RET_OK;
    }

    /* Compute a free decoder buffer size. */
    free_size = (decodedStatus.ui32FreeMemSize + 4) - prtd->buffer_size_diff;

    if (prtd->first_copy || prtd->write_bytes_total > prtd->bytes_per_sec * ALSA_PRINT_DURATION)
    {
        info ("completed.(device:%d)(cnt:%lu)(write:%u)(free:%d)(ch:%d)(pos:%lu)(state:%d)\n",
            substream->pcm->device, count, prtd->write_ptr, free_size, channel, pos,
            runtime->status->state);
    }

    debug ("completed.(device:%d)(cnt:%lu)(write:%u)(free:%d)(ch:%d)(pos:%lu)(state:%d)\n",
        substream->pcm->device, count, prtd->write_ptr, free_size, channel, pos,
        runtime->status->state);
    return ret;
}

static int lg115x_pcm_copy (struct snd_pcm_substream *substream,
    int channel, snd_pcm_uframes_t pos, void __user * buf, snd_pcm_uframes_t count)
{
    int ret = RET_OK;
    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;

    if (substream->stream == SNDRV_PCM_STREAM_CAPTURE)
        return lg115x_cap_copy (substream, channel, pos, buf, count);

    if (prtd->decoder)
        ret = _copy2dec (substream, channel, pos, buf, count);
    else
        ret = _copy2ren (substream, channel, pos, buf, count);
    return ret;
}

static int lg115x_cap_silence (struct snd_pcm_substream *substream, int channel,
    snd_pcm_uframes_t pos, snd_pcm_uframes_t count)
{
    info ("called..\n");
    return RET_OK;
}

static int _silence_renderer (struct snd_pcm_substream *substream, int channel,
    snd_pcm_uframes_t pos, snd_pcm_uframes_t count)
{
    int ret = RET_OK;
    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;
    char *temp_buf;
    unsigned int free_size = 0;
    unsigned long byte_size = 0;
    LX_AUD_RENDER_FEED_T renFeed;
    LX_AUD_RENDERED_STATUS_T renderedStatus;

    /* Check a Audio Render Buffer Status. */
    ret = AUDIO_GetRenderedStatus (prtd->renderer, &renderedStatus);
    if (ret != RET_OK)
    {
        error ("AUDIO_GetRenderedStatus is failed.\n");
        return ret;
    }

    /* Compute a free render buffer size. */
    free_size = (renderedStatus.ui32FreeMemSize + 4) - prtd->buffer_size_diff;

    /* Compute a PCM buffer write bytes. */
    byte_size = frames_to_bytes (runtime, count);

    /* Check a Audio Render Buffer Status. */
    if (free_size < (unsigned int) byte_size)
    {
        error ("free_size is small.(free_size:%d)(byte_size:%d)\n", free_size,
            (unsigned int) byte_size);
        return ret;
    }

    /* Set a PCM buffer write data to zero. */
    temp_buf = kzalloc (byte_size, GFP_KERNEL);
    if (temp_buf == NULL)
    {
        error ("kzalloc is failed.\n");
        return -ENOMEM;
    }

    /* Set a PCM buffer size and buffer address pointer . */
    renFeed.pBuffer = temp_buf;
    renFeed.statusBuffer = LX_AUD_BUFFER_START;
    renFeed.ui32BufferSize = byte_size;
    renFeed.ui64TimeStamp = 0;
    renFeed.ui32RepeatNumber = 1;
    renFeed.bUseGstcClock = FALSE;
    renFeed.dataType = LX_AUD_DATA_PCM;

    mutex_lock (&prtd->write_lock);
    /* Feeds a audio PCM data. */
    ret = AUDIO_FeedRen (prtd->renderer, &renFeed);
    if (ret != RET_OK)
    {
        error ("AUDIO_FeedRen is failed.\n");
        mutex_unlock (&prtd->write_lock);
        return ret;
    }

    /* Updates a buffer write pointer. */
    prtd->write_ptr =
        (prtd->write_ptr + byte_size) % frames_to_bytes (runtime, runtime->buffer_size);
    mutex_unlock (&prtd->write_lock);

    /* Wait for feed data to play dsp. */
    //OS_MsecSleep(6);

    /* Free a local allocated memory. */
    if (temp_buf != NULL)
    {
        kfree (temp_buf);
    }

    /* Check a Audio Render Buffer Status. */
    ret = AUDIO_GetRenderedStatus (prtd->renderer, &renderedStatus);
    if (ret != RET_OK)
    {
        error ("AUDIO_GetRenderedStatus is failed.\n");
        return ret;
    }

    /* Compute a free render buffer size. */
    free_size = (renderedStatus.ui32FreeMemSize + 4) - prtd->buffer_size_diff;

    info ("completed.(device:%d)(cnt:%lu)(write:%u)(free:%d)(ch:%d)(pos:%lu)\n",
        substream->pcm->device, count, prtd->write_ptr, free_size, channel, pos);
    return ret;
}

static int _silence_decoder (struct snd_pcm_substream *substream, int channel,
    snd_pcm_uframes_t pos, snd_pcm_uframes_t count)
{
    int ret = RET_OK;
    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;
    char *temp_buf;
    unsigned int free_size = 0;
    unsigned long byte_size = 0;
    LX_AUD_DECODER_FEED_T decFeed;
    LX_AUD_DECODED_STATUS_T decodedStatus;

    /* Check a Audio Decoder Buffer Status. */
    ret = AUDIO_GetDecodedStatus (prtd->decoder, &decodedStatus);
    if (ret != RET_OK)
    {
        error ("AUDIO_GetRenderedStatus is failed.\n");
        return ret;
    }

    /* Compute a free decoder buffer size. */
    free_size = (decodedStatus.ui32FreeMemSize + 4) - prtd->buffer_size_diff;

    /* Compute a ES buffer write bytes. */
    byte_size = frames_to_bytes (runtime, count);

    /* Check a Audio decoder Buffer Status. */
    if (free_size < (unsigned int) byte_size)
    {
        error ("free_size is small.(free_size:%d)(byte_size:%d)\n", free_size,
            (unsigned int) byte_size);
        return ret;
    }

    /* Set a ES buffer write data to zero. */
    temp_buf = kzalloc (byte_size, GFP_KERNEL);
    if (temp_buf == NULL)
    {
        error ("kzalloc is failed.\n");
        return -ENOMEM;
    }

    /* Set a CPB buffer size and buffer address pointer . */
    decFeed.pBuffer = temp_buf;
    decFeed.statusBuffer = LX_AUD_BUFFER_START;
    decFeed.ui32BufferSize = byte_size;
    decFeed.ui64TimeStamp = 0;
    decFeed.ui32RepeatNumber = 1;
    decFeed.bUseGstcClock = FALSE;

    mutex_lock (&prtd->write_lock);
    /* Feeds a audio CPB data. */
    ret = AUDIO_FeedDec (prtd->decoder, &decFeed);
    if (ret != RET_OK)
    {
        error ("AUDIO_FeedDec is failed.\n");
        mutex_unlock (&prtd->write_lock);
        return ret;
    }

    /* Updates a buffer write pointer. */
    prtd->write_ptr =
        (prtd->write_ptr + byte_size) % frames_to_bytes (runtime, runtime->buffer_size);
    mutex_unlock (&prtd->write_lock);

    /* Wait for feed data to play dsp. */
    //OS_MsecSleep(6);

    /* Free a local allocated memory. */
    if (temp_buf != NULL)
    {
        kfree (temp_buf);
    }

    /* Check a Audio Decoder Buffer Status. */
    ret = AUDIO_GetDecodedStatus (prtd->decoder, &decodedStatus);
    if (ret != RET_OK)
    {
        error ("AUDIO_GetDecodedStatus is failed.\n");
        return ret;
    }

    /* Compute a free render buffer size. */
    free_size = (decodedStatus.ui32FreeMemSize + 4) - prtd->buffer_size_diff;

    info ("completed.(device:%d)(cnt:%lu)(write:%u)(free:%d)(ch:%d)(pos:%lu)\n",
        substream->pcm->device, count, prtd->write_ptr, free_size, channel, pos);
    return ret;

}

static int lg115x_pcm_silence (struct snd_pcm_substream *substream, int channel,
    snd_pcm_uframes_t pos, snd_pcm_uframes_t count)
{
    int ret = RET_OK;
    struct snd_pcm_runtime *runtime = substream->runtime;
    struct runtime_data *prtd = runtime->private_data;

    if (substream->stream == SNDRV_PCM_STREAM_CAPTURE)
        return lg115x_cap_silence (substream, channel, pos, count);

    if (prtd->decoder)
        ret = _silence_decoder (substream, channel, pos, count);
    else
        ret = _silence_renderer (substream, channel, pos, count);

    return ret;
}

static int lg115x_cap_mmap (struct snd_pcm_substream *substream, struct vm_area_struct *vma)
{
    info ("called..\n");
    return RET_OK;
}

static int lg115x_pcm_mmap (struct snd_pcm_substream *substream, struct vm_area_struct *vma)
{
    info ("completed.\n");

    if (substream->stream == SNDRV_PCM_STREAM_CAPTURE)
        return lg115x_cap_mmap (substream, vma);

    return RET_OK;
}

static int lg115x_pcm_new (struct snd_soc_pcm_runtime *rtd)
{
    debug ("completed.\n");
    return RET_OK;
}

static void lg115x_pcm_free (struct snd_pcm *pcm)
{
    info ("completed.\n");
    return;
}

static int direct_codec_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 10;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = 192000;
    return 0;
}

static int direct_codec_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;

    for (index = 0; index < ALSA_DIRECT_DEVICE_NUM; index++)
    {
        ucontrol->value.integer.value[index * 5] = index;
        ucontrol->value.integer.value[index * 5 + 1] = gAlsaDirectInfo[index].codec;
        ucontrol->value.integer.value[index * 5 + 2] = gAlsaDirectInfo[index].samplingFreq;
        ucontrol->value.integer.value[index * 5 + 3] = gAlsaDirectInfo[index].numOfChannel;
        ucontrol->value.integer.value[index * 5 + 4] = gAlsaDirectInfo[index].bitPerSample;
        info ("direct index(%ld), codec(%ld), freq(%ld), ch(%ld), bps(%ld)\n",
            ucontrol->value.integer.value[index * 5],
            ucontrol->value.integer.value[index * 5 + 1],
            ucontrol->value.integer.value[index * 5 + 2],
            ucontrol->value.integer.value[index * 5 + 3],
            ucontrol->value.integer.value[index * 5 + 4]);
    }

    return 0;
}

static int direct_codec_put (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int index;

    index = ucontrol->value.integer.value[0];

    if (index >= ALSA_DIRECT_DEVICE_NUM)
    {
        error ("index(%ld) is invalid\n", ucontrol->value.integer.value[0]);
        return -1;
    }

    if (ucontrol->value.integer.value[1] >= DIRECT_CODEC_MAX)
    {
        error ("codec(%ld) is invalid\n", ucontrol->value.integer.value[1]);
        return -1;
    }
    if (ucontrol->value.integer.value[1] == DIRECT_CODEC_DTS
        || ucontrol->value.integer.value[1] == DIRECT_CODEC_RA8)
    {
        error ("codec(%ld) is not supported\n", ucontrol->value.integer.value[1]);
        return -1;
    }

    gAlsaDirectInfo[index].codec = ucontrol->value.integer.value[1];
    gAlsaDirectInfo[index].samplingFreq = ucontrol->value.integer.value[2];
    gAlsaDirectInfo[index].numOfChannel = ucontrol->value.integer.value[3];
    gAlsaDirectInfo[index].bitPerSample = ucontrol->value.integer.value[4];

    info ("idx=%d, codec=%d, freq=%d, ch=%d, bps=%d\n", index, gAlsaDirectInfo[index].codec,
        gAlsaDirectInfo[index].samplingFreq, gAlsaDirectInfo[index].numOfChannel,
        gAlsaDirectInfo[index].bitPerSample);
    return 0;
}

static const struct snd_kcontrol_new direct_audio_controls[] = {
    {
            .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
            .name = DIRECT_CODEC,
            .info = direct_codec_info,
            .get = direct_codec_get,
            .put = direct_codec_put,
        },
};

static int _cap_enc_parm_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 3;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = 1000;
    return 0;
}

static int _cap_enc_parm_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    ucontrol->value.integer.value[0] = _gAlsaCaptureInfo.enc_info.dec_idx;
    ucontrol->value.integer.value[1] = _gAlsaCaptureInfo.enc_info.codec;
    ucontrol->value.integer.value[2] = _gAlsaCaptureInfo.enc_info.bitrate;

    info ("Get encoding info: dec_index=%d, codec=%d, bitrate=%d\n",
        _gAlsaCaptureInfo.enc_info.dec_idx, _gAlsaCaptureInfo.enc_info.codec,
        _gAlsaCaptureInfo.enc_info.bitrate);

    return 0;
}

static int _cap_enc_parm_put (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int decoder_index;
    int codec;
    int bitrate;

    decoder_index = ucontrol->value.integer.value[0];
    codec = ucontrol->value.integer.value[1];
    bitrate = ucontrol->value.integer.value[2];

    if (decoder_index >= 2 || decoder_index < 0)
    {
        error ("index(%d) is invalid\n", decoder_index);
        return -1;
    }
    if (codec < AENC_ENCODE_MP3 || codec > AENC_ENCODE_PCM)
    {
        error ("encoding codec(%d) is invalid\n", codec);
        return -1;
    }
    if (bitrate < AENC_BIT_48K || bitrate > AENC_BIT_320K)
    {
        error ("encoding bitrate(%d) is invalid\n", bitrate);
        return -1;
    }

    _gAlsaCaptureInfo.enc_info.dec_idx = decoder_index;
    _gAlsaCaptureInfo.enc_info.codec = codec;
    _gAlsaCaptureInfo.enc_info.bitrate = bitrate;

    info ("Set encoding info: dec_index=%d, codec=%d, bitrate=%d\n", decoder_index, codec, bitrate);

    return 0;
}

#define ALSA_INTEGER_GAIN_MAX 0x0FFFFFFF
static int _cap_enc_volume_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = ALSA_INTEGER_GAIN_MAX;

    return 0;
}

static int _cap_enc_volume_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    ucontrol->value.integer.value[0] = _gAlsaCaptureInfo.enc_info.gain;
    info ("enc volume = %u\n", _gAlsaCaptureInfo.enc_info.gain);

    return 0;
}

static int _cap_enc_volume_put (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int volume;
    int ret;

    volume = ucontrol->value.integer.value[0];
    info ("set encoder gain: %d\n", volume);

    if (volume < 0 || volume > ALSA_INTEGER_GAIN_MAX)
    {
        error ("volume(%d) is invalid\n", volume);
        return -1;
    }

    if (_gAlsaCaptureInfo.enc_info.gain != volume)
    {
        _gAlsaCaptureInfo.enc_info.gain = volume;

        if (_gAlsaCaptureInfo.enc_info.codec == AENC_ENCODE_AAC)
        {
            if (_gAlsaCaptureInfo.encoder)
            {
                LX_AUD_ENCODER_PARAM_T encoderParam =
                    { LX_AUD_CODEC_AAC_ENC, 2, LX_AUD_ENCODER_BITRATE_128K, GAIN_0DB };

                // support on AAC encoder and 128K
                //encoderParam.codecType = _gAlsaCaptureInfo.enc_info.codec;
                encoderParam.ui32NumOfChannel = 2;
                //encoderParam.bitRate = _gAlsaCaptureInfo.enc_info.bitrate;
                encoderParam.ui32Volume = _gAlsaCaptureInfo.enc_info.gain;
                info ("set encoder gain: %u\n", _gAlsaCaptureInfo.enc_info.gain);

                ret = AUDIO_SetEncoderParam (_gAlsaCaptureInfo.encoder, &encoderParam);
                if (ret != RET_OK)
                {
                    error ("AUDIO_SetEncoderParam is failed.\n");
                    return ret;
                }
            }
        }
        else
        {
            if (_gAlsaCaptureInfo.enc_capturer)
            {
                info ("set enc_pcm_cap vol: gain=0x%X\n", _gAlsaCaptureInfo.enc_info.gain);
                ret =
                    AUDIO_SetCaptureVolume (_gAlsaCaptureInfo.enc_capturer,
                    _gAlsaCaptureInfo.enc_info.gain);
                if (ret != RET_OK)
                {
                    noti ("AUDIO_SetCaptureVolume(enc) is failed.\n");
                }
            }
        }
    }

    return 0;
}

static int _cap_enc_pts_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER64;
    uinfo->count = 1;
    uinfo->value.integer64.min = 0;
    uinfo->value.integer64.max = 0x7FFFFFFFFFFFFFFF;

    return 0;
}

static int _cap_enc_pts_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int ret;
    LX_AUD_AU_INFO_T auInfo = { };

    if (_gAlsaCaptureInfo.enc_capturer == NULL)
    {
        noti ("capturer is not open\n");
        return -1;
    }

    ret = AUDIO_GetCapturedFirstAuInfo (_gAlsaCaptureInfo.enc_capturer, &auInfo);
    if (ret != RET_OK)
    {
        noti ("AUDIO_GetCapturedFirstAuInfo is failed\n");
        return -1;
    }

    ucontrol->value.integer64.value[0] = auInfo.ui32TimeStamp;

    trace ("au info: size=%llu, ts64=%llu, ts=%u, gstc=%u, idx=%u\n",
        auInfo.ui64Size, auInfo.ui64TimeStamp, auInfo.ui32TimeStamp, auInfo.ui32Gstc,
        auInfo.ui32Index);
    debug ("PTS = %llu\n", ucontrol->value.integer64.value[0]);

    return 0;
}

static int _cap_disable_info (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_info *uinfo)
{
    uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = 1;

    return 0;
}

static int _cap_disable_get (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    ucontrol->value.integer.value[0] = _gAlsaCaptureInfo.cap_disable;
    info ("cap disable = %d\n", _gAlsaCaptureInfo.cap_disable);

    return 0;
}

static int _cap_disable_put (struct snd_kcontrol *kcontrol, struct snd_ctl_elem_value *ucontrol)
{
    int cap_disable;

    cap_disable = ucontrol->value.integer.value[0];
    info ("set capture disable: %d\n", cap_disable);

    if (cap_disable < 0 || cap_disable > 1)
    {
        error ("cap_disable (%d) is invalid\n", cap_disable);
        return -1;
    }

    _gAlsaCaptureInfo.cap_disable = cap_disable;

    return 0;
}

static int _proc_aenc_status_show (struct seq_file *m, void *data)
{
    char *aencFormat = "UNKNOWN";
    char *aencBitrate = "0k";
    unsigned long long pts = 0;
    int i;

    struct aenc_format
    {
        aenc_encoding_format_t format;
        char *name;
    } aenc_format_info[] =
    {
        /* *INDENT-OFF* */
        { AENC_ENCODE_UNKNOWN, "UNKNOWN" },
        { AENC_ENCODE_MP3, "MP3" },
        { AENC_ENCODE_AAC, "AAC" },
        { AENC_ENCODE_PCM, "PCM" },
        /* *INDENT-ON* */
    };
    struct aenc_bitrate
    {
        aenc_bitrate_t bitrate;
        char *name;
    } aenc_bitrate_info[] =
    {
        /* *INDENT-OFF* */
        { AENC_BIT_UNKNOWN, "0k" },
        { AENC_BIT_48K, "48k" },
        { AENC_BIT_56K, "56k" },
        { AENC_BIT_64K, "64k" },
        { AENC_BIT_80K, "80k" },
        { AENC_BIT_112K, "112k" },
        { AENC_BIT_128K, "128k" },
        { AENC_BIT_160K, "160k" },
        { AENC_BIT_192K, "192k" },
        { AENC_BIT_224K, "224k" },
        { AENC_BIT_256K, "256k" },
        { AENC_BIT_320K, "320k" },
        /* *INDENT-ON* */
    };

    for (i = 0; i < sizeof (aenc_format_info) / sizeof (aenc_format_info[0]); i++)
    {
        if (aenc_format_info[i].format == _gAlsaCaptureInfo.enc_info.codec)
            aencFormat = aenc_format_info[i].name;
    }
    for (i = 0; i < sizeof (aenc_bitrate_info) / sizeof (aenc_bitrate_info[0]); i++)
    {
        if (aenc_bitrate_info[i].bitrate == _gAlsaCaptureInfo.enc_info.bitrate)
            aencBitrate = aenc_bitrate_info[i].name;
    }

    if (_gAlsaCaptureInfo.enc_info.status == 1) // running
    {
        if (_gAlsaCaptureInfo.enc_info.codec == AENC_ENCODE_AAC)
            pts = _gAlsaCaptureInfo.enc_info.pts;
        else
        {
            if (_gAlsaCaptureInfo.enc_capturer != NULL)
            {
                int ret;
                LX_AUD_AU_INFO_T auInfo = { };

                ret = AUDIO_GetCapturedFirstAuInfo (_gAlsaCaptureInfo.enc_capturer, &auInfo);
                if (ret == RET_OK)
                    pts = auInfo.ui32TimeStamp;
            }
        }
    }

    seq_printf (m, "version=linuxtv-ext-header ver.%d.%d.%d (submissions/%d)\n",
        LINUXTV_EXT_VER_MAJOR, LINUXTV_EXT_VER_MINOR, LINUXTV_EXT_VER_PATCH,
        LINUXTV_EXT_VER_SUBMISSION);
    seq_printf (m, "status : %s\n", _gAlsaCaptureInfo.enc_info.status ? "playing" : "idle");
    seq_printf (m, "pts : 0x%llX\n", pts);
    seq_printf (m, "decoder index : %d\n", _gAlsaCaptureInfo.enc_info.dec_idx);
    seq_printf (m, "volume gain : %d dB\n", _gAlsaCaptureInfo.enc_info.gain);
    seq_printf (m, "format : %s\n", aencFormat);
    seq_printf (m, "bitrate : %s\n", aencBitrate);

    return 0;
}

static int _proc_aenc_status_open (struct inode *inode, struct file *file)
{
    int ret;

    ret = single_open (file, _proc_aenc_status_show, NULL);
    if (ret < 0)
        return ret;

    return ret;
}

static struct file_operations _proc_aenc_status_fops = {
    .open = _proc_aenc_status_open,
    .read = seq_read,
    .llseek = seq_lseek,
    .release = single_release,
};

extern struct proc_dir_entry *aproc_seetv;

static const struct snd_kcontrol_new capture_audio_controls[] = {
    /* *INDENT-OFF* */
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = AENC_INFO,
        .info = _cap_enc_parm_info,
        .get = _cap_enc_parm_get,
        .put = _cap_enc_parm_put,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = AENC_VOLUME,
        .info = _cap_enc_volume_info,
        .get = _cap_enc_volume_get,
        .put = _cap_enc_volume_put,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = AENC_PTS,
        .access = SNDRV_CTL_ELEM_ACCESS_READ,
        .info = _cap_enc_pts_info,
        .get = _cap_enc_pts_get,
    },
    {
        .iface = SNDRV_CTL_ELEM_IFACE_MIXER,
        .name = SNDOUT_CAPTURE_DISABLE,
        .info = _cap_disable_info,
        .get = _cap_disable_get,
        .put = _cap_disable_put,
    },
    /* *INDENT-ON* */
};

static int __devinit lg115x_platform_probe (struct platform_device *pdev)
{
    int ret = RET_OK;

    ret = snd_soc_register_platform (&pdev->dev, &lg115x_soc_platform_driver);
    if (ret != RET_OK)
    {
        ret = -ENOMEM;
        error ("Could not register Platform: %d.\n", ret);
        goto err_register;
    }

    debug ("completed.\n");
    return RET_OK;

  err_register:
    error ("Return Value(%d).\n", ret);
    return ret;
}

static int __devexit lg115x_platform_remove (struct platform_device *pdev)
{
    snd_soc_unregister_platform (&pdev->dev);

    info ("completed.\n");
    return RET_OK;
}

int ALSA_PLATFORM_PCM_Init (void)
{
    int i = 0;
    int ret = RET_OK;

    /* Add and Register a Platform driver. */
    ret = platform_driver_register (&lg115x_platform_driver);
    if (ret != RET_OK)
    {
        error ("Can not register platform driver.\n");
        goto out;
    }

    lg115x_platform_device = platform_device_alloc (PLATFORM_NAME, -1);
    if (!lg115x_platform_device)
    {
        error ("Can not allocate platform device.\n");
        ret = -ENOMEM;
        goto out;
    }

    ret = platform_device_add (lg115x_platform_device);
    if (ret != RET_OK)
    {
        error ("Can not register platform device.\n");
        goto out;
    }

    for (i = 0; i < CAP_OUTPUT_MAX; i++)
    {
        _gAlsaCaptureInfo.cap_gain[i] = GAIN_0DB;
    }

    info ("completed.\n");
    return ret;

  out:
    error ("Error Return Value(%d).\n", ret);
    return ret;
}

void ALSA_PLATFORM_PCM_Cleanup (void)
{
    /* Delete and unregister a Platform PCM driver. */
    platform_device_del (lg115x_platform_device);
    platform_driver_unregister (&lg115x_platform_driver);

    info ("completed.\n");
    return;
}

int register_direct_audio_kcontrols (struct snd_soc_card *card)
{
    int ret = 0;

    ret =
        snd_soc_add_card_controls (card, direct_audio_controls, ARRAY_SIZE (direct_audio_controls));
    if (ret != RET_OK)
    {
        error ("add control is failed (ret %d)\n", ret);
        return ret;
    }

    info ("completed \n");
    return ret;
}

int register_aenc_audio_kcontrols (struct snd_soc_card *card)
{
    int ret = 0;

    ret =
        snd_soc_add_card_controls (card, capture_audio_controls,
        ARRAY_SIZE (capture_audio_controls));
    if (ret != RET_OK)
    {
        error ("add aenc control is failed (ret %d)\n", ret);
        return ret;
    }

    // create proc node for debug status
    proc_create_data ("aenc", 0440, aproc_seetv, &_proc_aenc_status_fops, NULL);

    info ("completed \n");
    return ret;
}
