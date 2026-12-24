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



/** @file
 *
 *  driver interface header for audio device. ( used only within kdriver )
 *  audio device will teach you how to make device driver with new platform.
 *
 *  @author wonchang.shin (wonchang.shin@lge.com)
 *  @version    0.1
 *  @date       2012.04.23
 *
 *  @addtogroup lg1150_audio
 *  @{
 */

#ifndef _AUDIO_DRV_H_
#define _AUDIO_DRV_H_

/*----------------------------------------------------------------------------------------
    Control Constants
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    File Inclusions
----------------------------------------------------------------------------------------*/
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/slab.h>
#include <linux/interrupt.h>    /**< For isr */
#include <linux/irq.h>          /**< For isr */
#include <linux/ioport.h>       /**< For request_region, check_region etc */
#include <linux/rmap.h>
#include <linux/kthread.h>
#include <asm/memory.h>
#include <asm/uaccess.h>
#include <linux/poll.h>

#ifdef KDRV_CONFIG_PM   // added by SC Jung for quick booting
#include <linux/platform_device.h>
#endif

#include "debug_util.h"

#include "audio_kapi.h"
#include "audio_cfg.h"

extern  int     g_AudDebugFd;


/*----------------------------------------------------------------------------------------
    Constant Definitions
----------------------------------------------------------------------------------------*/
#define NORMAL      0
#define _TRACE      1
#define NORMAL1     2
#define NORMAL2     3
#define ERROR       4
#define WARNING     5
#define NORMAL3     6
#define NORMAL4     7
#define NORMAL5     8
#define NORMAL6     9

//Define Debug Print
#define ADEC_OPT_USE_DEBUG          1
#define ADEC_OPT_USE_ASSERT         1

//Define a overflow protection
#define NOT_USE_OVERFLOW_PROTECTION 0
#define USE_OVERFLOW_PROTECTION     1

/*----------------------------------------------------------------------------------------
    Macro Definitions
----------------------------------------------------------------------------------------*/
#define AUD_KDRV_ERROR(format, args...)             DBG_PRINT( g_AudDebugFd, LX_LOGM_LEVEL_ERROR, format, ##args)
#define AUD_KDRV_WARN(format, args...)              DBG_PRINT( g_AudDebugFd, LX_LOGM_LEVEL_WARNING, format, ##args)
#define AUD_KDRV_NOTI(format, args...)              DBG_PRINT( g_AudDebugFd, LX_LOGM_LEVEL_NOTI, format, ##args)
#define AUD_KDRV_INFO(format, args...)              DBG_PRINT( g_AudDebugFd, LX_LOGM_LEVEL_INFO, format, ##args)
#define AUD_KDRV_DEBUG(format, args...)             DBG_PRINT( g_AudDebugFd, LX_LOGM_LEVEL_DEBUG, format, ##args)
#define AUD_KDRV_TRACE(format, args...)             DBG_PRINT( g_AudDebugFd, LX_LOGM_LEVEL_TRACE, format, ##args)

typedef enum {
    KDRV_AUD_PRINT_NONE,
    KDRV_AUD_ERROR          = LX_LOGM_LEVEL_ERROR,
    KDRV_AUD_WARN           = LX_LOGM_LEVEL_WARNING,
    KDRV_AUD_NOTI           = LX_LOGM_LEVEL_NOTI,
    KDRV_AUD_INFO           = LX_LOGM_LEVEL_INFO,
    KDRV_AUD_DEBUG          = LX_LOGM_LEVEL_DEBUG,
    KDRV_AUD_TRACE          = LX_LOGM_LEVEL_TRACE,
    KDRV_AUD_PRINT,
    KDRV_AUD_ISR_DEBUG,
    KDRV_AUD_MIP_DEBUG,
    KDRV_AUD_DEBUG_TMP,
    KDRV_AUD_ALSA_PRINT,
    KDRV_AUD_ALSA_DEBUG,
    KDRV_AUD_IPC_DEBUG,
    KDRV_AUD_IPC_MSG0,
    KDRV_AUD_IPC_MSG1,
    KDRV_AUD_IPC_ERR,
    KDRV_AUD_RM,
    KDRV_AUD_RMD,
    KDRV_AUD_MIP_I2C,
    KDRV_AUD_IMC_NOTI,
    KDRV_AUD_IMC_COM,
    KDRV_AUD_IMC_DEBUG,
    KDRV_AUD_PRINTF,
    KDRV_AUD_DEC_FEED,
    KDRV_AUD_REN_FEED,
    KDRV_AUD_SE,
    KDRV_AUD_CAP,
    KDRV_AUD_PRINT_MAX,
} KDRV_AUD_PRINT_T;

#define AUD_KDRV_PRINT(format, args...)             DBG_PRINT( g_AudDebugFd, KDRV_AUD_PRINT, format, ##args)
#define AUD_KDRV_ISR_DEBUG(format, args...)         DBG_PRINT( g_AudDebugFd, KDRV_AUD_ISR_DEBUG, format, ##args)
#define AUD_KDRV_MIP_DEBUG(format, args...)         DBG_PRINT( g_AudDebugFd, KDRV_AUD_MIP_DEBUG, format, ##args)
#define AUD_KDRV_DEBUG_TMP(format, args...)         DBG_PRINT( g_AudDebugFd, KDRV_AUD_DEBUG_TMP, format, ##args)
#define AUD_KDRV_ALSA_PRINT(format, args...)        DBG_PRINT( g_AudDebugFd, KDRV_AUD_ALSA_PRINT, format, ##args)
#define AUD_KDRV_ALSA_DEBUG(format, args...)        DBG_PRINT( g_AudDebugFd, KDRV_AUD_ALSA_DEBUG, format, ##args)
#define AUD_KDRV_IPC_DEBUG(format, args...)         DBG_PRINT( g_AudDebugFd, KDRV_AUD_IPC_DEBUG, format, ##args)
#define AUD_KDRV_IPC_MSG0(format, args...)          DBG_PRINT( g_AudDebugFd, KDRV_AUD_IPC_MSG0, format, ##args)
#define AUD_KDRV_IPC_MSG1(format, args...)          DBG_PRINT( g_AudDebugFd, KDRV_AUD_IPC_MSG1, format, ##args)
#define AUD_KDRV_IPC_DBG_ERR(format, args...)       DBG_PRINT( g_AudDebugFd, KDRV_AUD_IPC_ERR, format, ##args)
#define AUD_KDRV_RM(format, args...)                DBG_PRINT( g_AudDebugFd, KDRV_AUD_RM, format, ##args)
#define AUD_KDRV_RMD(format, args...)               DBG_PRINT( g_AudDebugFd, KDRV_AUD_RMD, format, ##args)
#define AUD_KDRV_MIP_I2C(format, args...)           DBG_PRINT( g_AudDebugFd, KDRV_AUD_MIP_I2C, format, ##args)
#define AUD_KDRV_IMC_NOTI(format, args...)          DBG_PRINT( g_AudDebugFd, KDRV_AUD_IMC_NOTI, format, ##args)
#define AUD_KDRV_IMC_COM(format, args...)           DBG_PRINT( g_AudDebugFd, KDRV_AUD_IMC_COM, format, ##args)
#define AUD_KDRV_IMC_DEBUG(format, args...)         DBG_PRINT( g_AudDebugFd, KDRV_AUD_IMC_DEBUG, format, ##args)
#define AUD_KDRV_PRINTF(format, args...)            DBG_PRINT( g_AudDebugFd, KDRV_AUD_PRINTF, format, ##args)
#define AUD_KDRV_DEC_FEED(format, args...)          DBG_PRINT( g_AudDebugFd, KDRV_AUD_DEC_FEED, format, ##args)
#define AUD_KDRV_REN_FEED(format, args...)          DBG_PRINT( g_AudDebugFd, KDRV_AUD_REN_FEED, format, ##args)
#define AUD_KDRV_SE(format, args...)                DBG_PRINT( g_AudDebugFd, KDRV_AUD_SE, format, ##args)
#define AUD_KDRV_CAP(format, args...)               DBG_PRINT( g_AudDebugFd, KDRV_AUD_CAP, format, ##args)

#define AUD_KDRV_TRACE_BEGIN()                      AUD_KDRV_TRACE("[AUDIO] BEGIN -- %s:%d\n", __FUNCTION__, __LINE__ )
#define AUD_KDRV_TRACE_END()                        AUD_KDRV_TRACE("[AUDIO] END   -- %s:%d\n", __FUNCTION__, __LINE__ )
#define AUD_KDRV_TRACE_MARK()                       AUD_KDRV_TRACE("[AUDIO] %s:%d\n -- TRACING...", __FUNCTION__, __LINE__ )

#define AUD_KDRV_Message(level, format, args...)    DBG_PRINT( g_AudDebugFd, level, format "\n", ##args)

#if (ADEC_OPT_USE_DEBUG == 1)
#define AUD_DEBUG_PRINT                             AUD_KDRV_PRINT
#define AUD_DEBUG_LOW                               AUD_KDRV_DEBUG
#define AUD_DEBUG_ERR                               AUD_KDRV_ERROR
#else
#define AUD_DEBUG_PRINT(...)
#define AUD_DEBUG_LOW(...)
#define AUD_DEBUG_ERR(...)
#endif

#if (ADEC_OPT_USE_ASSERT == 1)
#define AUD_ASSERT(_COND, _RETVAL, ...)             if((_COND) == 0){AUD_DEBUG_ERR(__VA_ARGS__);return _RETVAL; }
#else
#define AUD_ASSERT(...)
#endif

#define USE_BUF_LOCK

/*----------------------------------------------------------------------------------------
    Type Definitions
----------------------------------------------------------------------------------------*/
/**
 * AUDIO Device Information.
 */
typedef struct
{
    LX_AUD_DEV_T        allocDev;   /* alloc device*/
    dev_t               devNo;      /* device number */
    struct cdev         cdev;       /* charactor device struct */
    void*               devInfo;    /* device info */

    struct aud_dev_info *alloc_dev;
} AUD_DEVICE_T;

/**
 * AUDIO Event Information.
 */
typedef struct
{
    UINT32  event;
    UINT32  actionID;
    UINT32  moduleID;       // ADEC_MODULE_ID
} AUD_EVENT_T;

/**
 * AUDIO Connect Information.
 */
typedef struct
{
    LX_AUD_DEV_TYPE_T   devType;
    struct aud_dev_info *connect_dev;
} AUD_CONNECT_T;

/**
 * Interrupt Index.
 * Audio DTO Interrupt Index is defined.
 *
 */
typedef enum
{
    AUD_INT_NOTDEF,
    AUD_INT_PCM,
    AUD_INT_PCMSUB,
    AUD_INT_SPDIF,
    AUD_INT_ARC,
#ifdef SUPPORT_EARC
    AUD_INT_EARC,
#endif
    AUD_INT_HWSRCI,
    AUD_INT_HWSRCO,
    AUD_INT_HDMIIN0,
    AUD_INT_HDMIIN1,
    AUD_INT_ADCIN,
    AUD_INT_AADIN,
    AUD_INT_FS23,
    AUD_INT_FS24,
    AUD_INT_MAX,
} AUD_INT_T;


int KDRV_AUDIO_Suspend (void);
int KDRV_AUDIO_Resume (void);

#endif /* _AUDIO_DRV_H_ */

/** @} */
