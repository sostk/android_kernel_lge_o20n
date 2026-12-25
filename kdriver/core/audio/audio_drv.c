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



/** @file	audio_kdrv.c
 *
 *  main driver implementation for  audio device.
 *  audio device will teach you how to make device driver with new platform.
 *
 *  author	wonchang.shin (wonchang.shin@lge.com)
 *  version	0.1
 *  date	2012.04.24
 *  note	Additional information.
 *
 *  @addtogroup lg1150_audio
 *  @{
 */


#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/slab.h>
#include <linux/interrupt.h>    /**< For isr */
#include <linux/irq.h>                  /**< For isr */
#include <linux/ioport.h>               /**< For request_region, check_region etc */
#include <linux/rmap.h>
#include <linux/kthread.h>
#include <asm/io.h>                             /**< For ioremap_nocache */
#include <asm/memory.h>
#include <asm/uaccess.h>
#include <linux/poll.h>
#include <linux/version.h>

#ifdef KDRV_CONFIG_PM           // added by SC Jung for quick booting
#include <linux/platform_device.h>
#endif

#include "os_util.h"
#include "base_device.h"

#include "debug_util.h"
#include "audio_cfg.h"
#include "audio_drv.h"
#include "audio_imc_func.h"

#include "audio_drv_decoder.h"
#include "audio_drv_encoder.h"
#include "audio_drv_capturer.h"
#include "audio_drv_renderer.h"
#include "audio_drv_master.h"
#include "audio_drv_aad.h"
#include "audio_drv_hal.h"

#include "alsa/alsa_machine.h"

#include "aad/audio_aad_coredrv.h"
#include "proc.h"

#include "log.h"

logm_define (aud_drv, log_level_noti);
#define trace(fmt,args...)	logm_trace(aud_drv,fmt,##args)
#define debug(fmt,args...)	logm_debug(aud_drv,fmt,##args)
#define info(fmt,args...)	logm_info(aud_drv,fmt,##args)
#define noti(fmt,args...)	logm_noti(aud_drv,fmt,##args)
#define error(fmt,args...)	logm_error(aud_drv,fmt,##args)


#define AUDIO_MODULE                "audio"

#ifdef KDRV_CONFIG_PM
typedef struct
{
    // add here extra parameter
    bool is_suspended;
} AUD_DRVDATA_T;
#endif

extern irqreturn_t AUDIO_interrupt0 (int irq, void *dev_id, struct pt_regs *regs);
extern irqreturn_t AUDIO_interrupt1 (int irq, void *dev_id, struct pt_regs *regs);


extern LX_AUD_KDRV_T g_AudKdrv;


int g_AudDebugFd = 0;
int g_AudMajor = AUDIO_MAJOR;
int g_AudMinor = AUDIO_MINOR;
int g_AudIrq0Dev = 0;
int g_AudIrq1Dev = 0;

AUD_DEVICE_T *g_AudDev;

#ifdef KDRV_CONFIG_PM
bool g_audio_open_done = FALSE;
#endif

EXPORT_SYMBOL (g_AudDebugFd);

//local function
static int AUDIO_Init_Chip (void);
static unsigned int KDRV_AUDIO_PollMaster (struct file *filp, poll_table * wait);

extern struct file_operations aud_uimc_fops;

static struct
{
    const char *name;
    struct file_operations fops;
    struct file_operations *fops_ptr;
} driver_descs[] =
{
    /* *INDENT-OFF* */
    {
        // audio decoder
        .name = "adec0",
        .fops =
        {
            .open = KDRV_AUDIO_OpenDecoder,
            .release = KDRV_AUDIO_CloseDecoder,
            .unlocked_ioctl = KDRV_AUDIO_IoctlDecoder,
#ifdef CONFIG_COMPAT
            .compat_ioctl = KDRV_AUDIO_CompatIoctlDecoder,
#endif
            .poll = KDRV_AUDIO_PollDecoder,
        },
    },
    {
        // audio encoder
        .name = "aenc0",
        .fops =
        {
            .open = KDRV_AUDIO_OpenEncoder,
            .release = KDRV_AUDIO_CloseEncoder,
            .unlocked_ioctl = KDRV_AUDIO_IoctlEncoder,
#ifdef CONFIG_COMPAT
            .compat_ioctl = KDRV_AUDIO_CompatIoctlEncoder,
#endif
        },
    },
    {
        // audio capturer
        .name = "acap0",
        .fops =
        {
            .open = KDRV_AUDIO_OpenCapture,
            .release = KDRV_AUDIO_CloseCapture,
            .unlocked_ioctl = KDRV_AUDIO_IoctlCapture,
#ifdef CONFIG_COMPAT
            .compat_ioctl = KDRV_AUDIO_CompatIoctlCapture,
#endif
            .read = KDRV_AUDIO_ReadCapture,
            .poll = KDRV_AUDIO_PollCapture,
        },
    },
    {
        // audio renderer
        .name = "aren0",
        .fops =
        {
            .open = KDRV_AUDIO_OpenRenderer,
            .release = KDRV_AUDIO_CloseRenderer,
            .unlocked_ioctl = KDRV_AUDIO_IoctlRenderer,
#ifdef CONFIG_COMPAT
            .compat_ioctl = KDRV_AUDIO_CompatIoctlRenderer,
#endif
            .poll = KDRV_AUDIO_PollRenderer,
        },
    },
    {
        // audio master
        .name = "amst0",
        .fops =
        {
            .open = KDRV_AUDIO_OpenMaster,
            .release = KDRV_AUDIO_CloseMaster,
            .unlocked_ioctl = KDRV_AUDIO_IoctlMaster,
#ifdef CONFIG_COMPAT
            .compat_ioctl = KDRV_AUDIO_CompatIoctlMaster,
#endif
            .poll = KDRV_AUDIO_PollMaster,
        },
    },
    {
        // audio aad
        .name = "aaad0",
        .fops =
        {
            .open = KDRV_AUDIO_OpenAad,
            .release = KDRV_AUDIO_CloseAad,
            .unlocked_ioctl = KDRV_AUDIO_IoctlAad,
#ifdef CONFIG_COMPAT
            .compat_ioctl = KDRV_AUDIO_CompatIoctlAad,
#endif
        },
    },
    {
        .name = "audio_uimc",
        .fops_ptr = &aud_uimc_fops,
    },
    /* *INDENT-ON* */
};


#define AUDIO_DEVICE_MAX        ARRAY_SIZE(driver_descs)

#ifdef KDRV_CONFIG_PM           // added by SC Jung for quick booting
/**
 * Run suspend the adec module.
 * ADEC module shall be suspend itself with pre-defined configuration value.
 * @see ADEC_suspend
*/
static int AUD_RunSuspend (void)
{
#ifdef KDRV_CONFIG_PM_AUDIO
    printk ("AUD - suspend START\n");

    //Reset Audio Resource.
    (void) KDRV_AUDIO_ResetCapturer ();
    (void) KDRV_AUDIO_ResetEncoder ();
    (void) KDRV_AUDIO_ResetDisconnectMaster ();
    (void) KDRV_AUDIO_ResetRenderer ();
    (void) KDRV_AUDIO_ResetDecoder ();
    (void) KDRV_AUDIO_ResetAad ();
    (void) KDRV_AUDIO_ResetMaster ();

    // Disable Audio DSP Interupt
    (void) KDRV_AUDIO_DisableDspInterrupt ();

    //Stall a DSP
    (void) AUDIO_StallDspToReset ();

    AUDIO_HAL_Suspend ();

    printk ("AUD - suspend OK\n");
#endif
    return 0;
}

/**
 * Run resume the adec module.
 * ADEC module shall be resumed itself with pre-defined configuration value.
 * @see ADEC_suspend
*/
static int AUD_RunResume (void)
{
#ifdef KDRV_CONFIG_PM_AUDIO
    int ret;

    printk ("AUD - resume START\n");

    AUDIO_HAL_Resume ();

    AUDIO_IMC_Close ();

    //Initializes the audio module.
    ret = AUDIO_InitModule ();
    if (ret < 0)
    {
        error ("cannot initialize audio block. %d\n", ret);
        return ret;
    }

    //Select LGAAD or THAT ADC input port.
#ifndef _AUDIO_FPGA_TEST
    (void) AUDIO_ResetAADModule ();
#endif

    //Restart
    (void) KDRV_AUDIO_ResetMasterParam ();
#ifndef _AUDIO_FPGA_TEST
    (void) KDRV_AUDIO_ResetAadParam ();
#endif
    (void) KDRV_AUDIO_ResetDecoderParam ();
    (void) KDRV_AUDIO_ResetRendererParam ();
    (void) KDRV_AUDIO_ResetConnectMaster ();
    (void) KDRV_AUDIO_ResetEncoderParam ();
    (void) KDRV_AUDIO_ResetCapturerParam ();

    (void) KDRV_AUDIO_RestartMaster ();
#ifndef _AUDIO_FPGA_TEST
    (void) KDRV_AUDIO_RestartAad ();
#endif
    (void) KDRV_AUDIO_RestartDecoder ();
    (void) KDRV_AUDIO_RestartRenderer ();
    (void) KDRV_AUDIO_RestartEncoder ();
    (void) KDRV_AUDIO_RestartCapturer ();

    printk ("AUD - resume OK\n");
#endif
    return 0;
}

/**
 *
 * suspending module.
 *
 * @param	struct platform_device *pdev pm_message_t state
 * @return	int 0 : OK , -1 : NOT OK
 *
 */
static int AUD_Suspend (struct platform_device *pdev, pm_message_t state)
{
    AUD_DRVDATA_T *drv_data;

    if (g_audio_open_done == FALSE)
    {
        AUD_KDRV_DEBUG ("[%s] AUDIO_Open is not done. Skip Suspend!!!\n", AUDIO_MODULE);
        return 0;
    }

    drv_data = platform_get_drvdata (pdev);

    // add here the suspend code
    if (drv_data->is_suspended == 1)
        return -1;

    drv_data->is_suspended = 1;

    /* Update Internal Status Value */
    g_AudKdrv.bSuspended = TRUE;
    g_AudKdrv.bInitDone = FALSE;

    // run to suspend mode
    AUD_RunSuspend ();

    AUD_KDRV_PRINT ("[%s] done suspend\n", AUDIO_MODULE);
    return 0;
}


/**
 *
 * resuming module.
 *
 * @param	struct platform_device *
 * @return	int 0 : OK , -1 : NOT OK
 *
 */
static int AUD_Resume (struct platform_device *pdev)
{
    AUD_DRVDATA_T *drv_data;

    if (g_audio_open_done == FALSE)
    {
        AUD_KDRV_DEBUG ("[%s] AUDIO_Open is not done. Skip Resume!!!\n", AUDIO_MODULE);
        return 0;
    }

    drv_data = platform_get_drvdata (pdev);

    if (drv_data->is_suspended == 0)
        return -1;

    // run to resume mode
    AUD_RunResume ();

    drv_data->is_suspended = 0;

    /* Update Internal Status Value */
    g_AudKdrv.bSuspended = FALSE;
    g_AudKdrv.bInitDone = TRUE;

    AUD_KDRV_PRINT ("[%s] done resume!!!\n", AUDIO_MODULE);
    return 0;
}

/**
 *
 * probing module.
 *
 * @param	struct platform_device *pdev
 * @return	int 0 : OK , -1 : NOT OK
 *
 */
static int AUD_Probe (struct platform_device *pdev)
{

    AUD_DRVDATA_T *drv_data;

    drv_data = (AUD_DRVDATA_T *) kmalloc (sizeof (AUD_DRVDATA_T), GFP_KERNEL);

    // add here driver registering code & allocating resource code

    drv_data->is_suspended = 0;
    platform_set_drvdata (pdev, drv_data);

    AUD_KDRV_PRINT ("[%s] done probe\n", AUDIO_MODULE);

    return 0;
}


/**
 *
 * module remove function. this function will be called in rmmod fbdev module.
 *
 * @param	struct platform_device
 * @return	int 0 : OK , -1 : NOT OK
 *
 */
static int AUD_Remove (struct platform_device *pdev)
{
    AUD_DRVDATA_T *drv_data;

    // add here driver unregistering code & deallocating resource code

    drv_data = platform_get_drvdata (pdev);
    kfree (drv_data);

    AUD_KDRV_PRINT ("[%s] done removed\n", AUDIO_MODULE);

    return 0;
}

/**
 *
 * module release function. this function will be called in rmmod module.
 *
 * @param	struct device *dev
 * @return	int 0 : OK , -1 : NOT OK
 *
 */
static void AUD_Release (struct device *dev)
{
    AUD_KDRV_PRINT ("[%s] device released\n", AUDIO_MODULE);
}

static int aud_prepare (struct device *dev)
{
    printk ("%s\n", __func__);
    return 0;
}

static int aud_freeze (struct device *dev)
{
    printk ("%s\n", __func__);
    return AUD_Suspend (to_platform_device (dev), PMSG_FREEZE);
}

static int aud_freeze_late (struct device *dev)
{
    printk ("%s\n", __func__);
    return 0;
}

static int aud_freeze_noirq (struct device *dev)
{
    printk ("%s\n", __func__);
    return 0;
}

static int aud_thaw_noirq (struct device *dev)
{
    printk ("%s\n", __func__);
    return 0;
}

static int aud_thaw_early (struct device *dev)
{
    printk ("%s\n", __func__);
    return 0;
}

static int aud_thaw (struct device *dev)
{
    printk ("%s\n", __func__);
    return AUD_Resume (to_platform_device (dev));
}

static void aud_complete (struct device *dev)
{
    printk ("%s\n", __func__);
    return;
}

static int aud_suspend (struct device *dev)
{
    printk ("%s\n", __func__);
    return AUD_Suspend (to_platform_device (dev), PMSG_SUSPEND);
}

static int aud_suspend_late (struct device *dev)
{
    printk ("%s\n", __func__);
    return 0;
}

static int aud_suspend_noirq (struct device *dev)
{
    printk ("%s\n", __func__);
    return 0;
}

static int aud_resume_noirq (struct device *dev)
{
    printk ("%s\n", __func__);
    return 0;
}

static int aud_resume_early (struct device *dev)
{
    printk ("%s\n", __func__);
    return 0;
}

static int aud_resume (struct device *dev)
{
    printk ("%s\n", __func__);
    AUDIO_HAL_ResetInitHW ();
    return AUD_Resume (to_platform_device (dev));
}

static int aud_poweroff (struct device *dev)
{
    printk ("%s\n", __func__);
    return 0;
}

static int aud_restore_noirq (struct device *dev)
{
    printk ("%s\n", __func__);
    return 0;
}

static int aud_restore_early (struct device *dev)
{
    printk ("%s\n", __func__);
    return 0;
}

static int aud_restore (struct device *dev)
{
    printk ("%s\n", __func__);
    AUDIO_HAL_ResetInitHW ();
    return AUD_Resume (to_platform_device (dev));
}

static int aud_poweroff_late (struct device *dev)
{
    printk ("%s\n", __func__);
    return 0;
}

static int aud_poweroff_noirq (struct device *dev)
{
    printk ("%s\n", __func__);
    return 0;
}

static int aud_runtime_suspend (struct device *dev)
{
    printk ("%s\n", __func__);
    return 0;
}

static int aud_runtime_resume (struct device *dev)
{
    printk ("%s\n", __func__);
    return 0;
}

static int aud_runtime_idle (struct device *dev)
{
    printk ("%s\n", __func__);
    return 0;
}

static struct dev_pm_ops pm_ops = {
    .prepare = aud_prepare,
    .complete = aud_complete,
    .suspend = aud_suspend,
    .resume = aud_resume,
    .freeze = aud_freeze,
    .thaw = aud_thaw,
    .poweroff = aud_poweroff,
    .restore = aud_restore,
    .suspend_late = aud_suspend_late,
    .resume_early = aud_resume_early,
    .freeze_late = aud_freeze_late,
    .thaw_early = aud_thaw_early,
    .poweroff_late = aud_poweroff_late,
    .restore_early = aud_restore_early,
    .suspend_noirq = aud_suspend_noirq,
    .resume_noirq = aud_resume_noirq,
    .freeze_noirq = aud_freeze_noirq,
    .thaw_noirq = aud_thaw_noirq,
    .poweroff_noirq = aud_poweroff_noirq,
    .restore_noirq = aud_restore_noirq,
    .runtime_suspend = aud_runtime_suspend,
    .runtime_resume = aud_runtime_resume,
    .runtime_idle = aud_runtime_idle,
};

/*
 *	module platform driver structure
 */
static struct platform_driver aud_platform_driver = {
    .probe = AUD_Probe,
    .remove = AUD_Remove,
    .driver = {
            .name = AUDIO_MODULE,
            .pm = &pm_ops,
        },
};

static struct platform_device aud_platform_device = {
    .name = AUDIO_MODULE,
    .id = -1,
    .dev = {
            .release = AUD_Release,
        },
};
#endif

static int AUDIO_Init (void)
{
    SINT32 retVal = 0;
    SINT32 i;
    dev_t dev;

    g_AudDebugFd = DBG_OPEN (AUDIO_MODULE);

    if (g_AudDebugFd < 0)
    {
        DBG_PRINT_ERROR ("debug system shutdowned.\n");
        return -EIO;
    }

    OS_DEBUG_EnableModule (g_AudDebugFd);
    OS_DEBUG_EnableModuleByIndex (g_AudDebugFd, LX_LOGM_LEVEL_ERROR, DBG_COLOR_RED);    //AUD_KDRV_ERROR
    //OS_DEBUG_DisableModuleByIndex(g_AudDebugFd, LX_LOGM_LEVEL_WARNING);               //AUD_KDRV_WARN
    //OS_DEBUG_DisableModuleByIndex(g_AudDebugFd, LX_LOGM_LEVEL_NOTI);                  //AUD_KDRV_NOTI
    OS_DEBUG_EnableModuleByIndex (g_AudDebugFd, LX_LOGM_LEVEL_INFO, DBG_COLOR_GREEN);   //AUD_KDRV_INFO
    //OS_DEBUG_DisableModuleByIndex(g_AudDebugFd, LX_LOGM_LEVEL_DEBUG);                 //AUD_KDRV_DEBUG
    //OS_DEBUG_DisableModuleByIndex(g_AudDebugFd, LX_LOGM_LEVEL_TRACE);                 //AUD_KDRV_TRACE
    //OS_DEBUG_DisableModuleByIndex(g_AudDebugFd, KDRV_AUD_PRINT);                      //AUD_KDRV_PRINT
    //OS_DEBUG_DisableModuleByIndex(g_AudDebugFd, KDRV_AUD_ISR_DEBUG);                  //AUD_KDRV_ISR_DEBUG
    //OS_DEBUG_DisableModuleByIndex(g_AudDebugFd, KDRV_AUD_MIP_DEBUG);                  //AUD_KDRV_MIP_DEBUG
    //OS_DEBUG_DisableModuleByIndex(g_AudDebugFd, KDRV_AUD_DEBUG_TMP);                  //AUD_KDRV_DEBUG_TMP
    //OS_DEBUG_DisableModuleByIndex(g_AudDebugFd, KDRV_AUD_ALSA_PRINT);                 //AUD_KDRV_ALSA_PRINT
    //OS_DEBUG_DisableModuleByIndex(g_AudDebugFd, KDRV_AUD_ALSA_DEBUG);                 //AUD_KDRV_ALSA_DEBUG
    //OS_DEBUG_DisableModuleByIndex(g_AudDebugFd, KDRV_AUD_IPC_DEBUG);                  //AUD_KDRV_IPC_DEBUG
    //OS_DEBUG_DisableModuleByIndex(g_AudDebugFd, KDRV_AUD_IPC_MSG0);                   //AUD_KDRV_IPC_MSG0
    //OS_DEBUG_DisableModuleByIndex(g_AudDebugFd, KDRV_AUD_IPC_MSG1);                   //AUD_KDRV_IPC_MSG1
    //OS_DEBUG_DisableModuleByIndex(g_AudDebugFd, KDRV_AUD_IPC_DBG_ERR);                //AUD_KDRV_IPC_DBG_ERR
    //OS_DEBUG_DisableModuleByIndex(g_AudDebugFd, KDRV_AUD_RM);                         //AUD_KDRV_RM
    //OS_DEBUG_DisableModuleByIndex(g_AudDebugFd, KDRV_AUD_RMD);                        //AUD_KDRV_RMD
    //OS_DEBUG_DisableModuleByIndex(g_AudDebugFd, KDRV_AUD_MIP_I2C);                    //AUD_KDRV_MIP_I2C
    //OS_DEBUG_EnableModuleByIndex(g_AudDebugFd, KDRV_AUD_PRINTF, DBG_COLOR_RED);       //AUD_KDRV_PRINTF
    //OS_DEBUG_DisableModuleByIndex(g_AudDebugFd, KDRV_AUD_DEC_FEED);                   //AUD_KDRV_DEC_FEED
    //OS_DEBUG_DisableModuleByIndex(g_AudDebugFd, KDRV_AUD_REN_FEED);                   //AUD_KDRV_REN_FEED

#ifdef _AUDIO_FPGA_TEST
    //OS_DEBUG_EnableModuleByIndex(g_AudDebugFd, KDRV_AUD_MIP_DEBUG, DBG_COLOR_GREEN);  //AUD_KDRV_MIP_DEBUG
#endif //#ifdef _AUDIO_FPGA_TEST

    LOGM_REG_CUS_BIT_NAME (g_AudDebugFd, KDRV_AUD_PRINT);
    LOGM_REG_CUS_BIT_NAME (g_AudDebugFd, KDRV_AUD_ISR_DEBUG);
    LOGM_REG_CUS_BIT_NAME (g_AudDebugFd, KDRV_AUD_MIP_DEBUG);
    LOGM_REG_CUS_BIT_NAME (g_AudDebugFd, KDRV_AUD_DEBUG_TMP);
    LOGM_REG_CUS_BIT_NAME (g_AudDebugFd, KDRV_AUD_ALSA_PRINT);
    LOGM_REG_CUS_BIT_NAME (g_AudDebugFd, KDRV_AUD_ALSA_DEBUG);
    LOGM_REG_CUS_BIT_NAME (g_AudDebugFd, KDRV_AUD_IPC_DEBUG);
    LOGM_REG_CUS_BIT_NAME (g_AudDebugFd, KDRV_AUD_IPC_MSG0);
    LOGM_REG_CUS_BIT_NAME (g_AudDebugFd, KDRV_AUD_IPC_MSG1);
    LOGM_REG_CUS_BIT_NAME (g_AudDebugFd, KDRV_AUD_IPC_ERR);
    LOGM_REG_CUS_BIT_NAME (g_AudDebugFd, KDRV_AUD_RM);
    LOGM_REG_CUS_BIT_NAME (g_AudDebugFd, KDRV_AUD_RMD);
    LOGM_REG_CUS_BIT_NAME (g_AudDebugFd, KDRV_AUD_MIP_I2C);
    LOGM_REG_CUS_BIT_NAME (g_AudDebugFd, KDRV_AUD_IMC_NOTI);
    LOGM_REG_CUS_BIT_NAME (g_AudDebugFd, KDRV_AUD_IMC_COM);
    LOGM_REG_CUS_BIT_NAME (g_AudDebugFd, KDRV_AUD_IMC_DEBUG);
    LOGM_REG_CUS_BIT_NAME (g_AudDebugFd, KDRV_AUD_PRINTF);
    LOGM_REG_CUS_BIT_NAME (g_AudDebugFd, KDRV_AUD_DEC_FEED);
    LOGM_REG_CUS_BIT_NAME (g_AudDebugFd, KDRV_AUD_REN_FEED);
    LOGM_REG_CUS_BIT_NAME (g_AudDebugFd, KDRV_AUD_SE);
    LOGM_REG_CUS_BIT_NAME (g_AudDebugFd, KDRV_AUD_CAP);

#ifdef KDRV_CONFIG_PM
    // added by SC Jung for quick booting
    retVal = platform_driver_register (&aud_platform_driver);
    if (retVal < 0)
    {
        error ("platform driver register failed. %d\n", retVal);
        return retVal;

    }

    retVal = platform_device_register (&aud_platform_device);
    if (retVal < 0)
    {
        platform_driver_unregister (&aud_platform_driver);
        error ("platform device register failed. %d\n", retVal);
    }

    //Enable async suspend and resume.
    device_enable_async_suspend (&((&aud_platform_device)->dev));
#endif

    g_AudDev = (AUD_DEVICE_T *) OS_KMalloc (sizeof (AUD_DEVICE_T) * AUDIO_DEVICE_MAX);
    if (g_AudDev == NULL)
    {
        AUD_KDRV_ERROR ("out of memory. can't allocate %zd bytes\n",
            sizeof (AUD_DEVICE_T) * AUDIO_DEVICE_MAX);
        return -ENOMEM;
    }

    memset (g_AudDev, 0x0, sizeof (AUD_DEVICE_T) * AUDIO_DEVICE_MAX);

    if (g_AudMajor)
    {
        dev = MKDEV (g_AudMajor, g_AudMinor);
        retVal = register_chrdev_region (dev, AUDIO_DEVICE_MAX, AUDIO_MODULE);
    }
    else
    {
        retVal = alloc_chrdev_region (&dev, g_AudMinor, AUDIO_DEVICE_MAX, AUDIO_MODULE);
        g_AudMajor = MAJOR (dev);
    }

    if (retVal < 0)
    {
        AUD_KDRV_ERROR ("can't register audio device\n");
        return -EIO;
    }

    for (i = 0; i < AUDIO_DEVICE_MAX; i++)
    {
        /* initialize cdev structure with predefined variable */
        dev = MKDEV (g_AudMajor, g_AudMinor + i);
        cdev_init (&(g_AudDev[i].cdev), &driver_descs[i].fops);

        g_AudDev[i].devNo = dev;
        g_AudDev[i].cdev.owner = THIS_MODULE;
        if (driver_descs[i].fops_ptr)
            g_AudDev[i].cdev.ops = driver_descs[i].fops_ptr;
        else
            g_AudDev[i].cdev.ops = &driver_descs[i].fops;

        retVal = cdev_add (&g_AudDev[i].cdev, dev, 1);
        if (retVal)
        {
            AUD_KDRV_ERROR ("error (%d) while adding audio capture device (%d.%d)\n", retVal,
                MAJOR (dev), MINOR (dev));
            return -EIO;
        }

        OS_CreateDeviceClass (dev, "%s", driver_descs[i].name);
    }
    aproc_init ();
    {
        extern int aud_uimc_init (void);
        aud_uimc_init ();
    }

    KDRV_AUDIO_DecoderInit ();
    KDRV_AUDIO_CapturerInit ();

    /* Init Chip. */
    retVal = AUDIO_Init_Chip ();
    if (retVal < 0)
    {
        DBG_PRINT_ERROR ("can't init audio device\n");
        return -EIO;
    }

    if (AUDIO_HAL_Initialize () == 0)
        AUDIO_IMC_StartIrq ();

    //L18F Ddoes not support ALSA Module
    //Initializes ALSA Machine driver.
    retVal = ALSA_MACHINE_Init ();
    if (retVal != RET_OK)
    {
        return retVal;
    }

    //Audio AAD device function
#ifndef _AUDIO_FPGA_TEST
    (void) AUD_AAD_Init ();
#endif
    printk ("audio driver initialized\n");
    return retVal;
}

static void AUDIO_Cleanup (void)
{
    SINT32 i;

    dev_t dev = MKDEV (g_AudMajor, g_AudMinor);

#ifdef KDRV_CONFIG_PM
    // added by SC Jung for quick booting
    platform_driver_unregister (&aud_platform_driver);
    platform_device_unregister (&aud_platform_device);
#endif

    //L18F Ddoes not support ALSA Module
    //Uninitializes ALSA Machine driver.
    (void) ALSA_MACHINE_Cleanup ();

    /* remove all minor devicies and unregister current device */
    for (i = 0; i < AUDIO_DEVICE_MAX; i++)
    {
        cdev_del (&(g_AudDev[i].cdev));
    }

    //Audio AAD device function
    (void) AUD_AAD_Cleanup ();

    /* END */

    unregister_chrdev_region (dev, AUDIO_DEVICE_MAX);
    OS_Free (g_AudDev);

    return;
}

static int AUDIO_Init_Chip (void)
{
    if (gMemCfgAud[0].hma_memory_base != 0)
    {
        AUD_KDRV_INFO ("gMemCfgAud[0] is alloc.\n");
        pstMemCfgAud = &gMemCfgAud[0];
    }
    else if (gMemCfgAud[1].hma_memory_base != 0)
    {
        AUD_KDRV_INFO ("gMemCfgAud[1] is alloc.\n");
        pstMemCfgAud = &gMemCfgAud[1];
    }
    else
    {
        AUD_KDRV_ERROR ("gMemCfgAud is not alloc.\n");
        return -EIO;
    }

    AUDIO_IMC_Init ();

    return RET_OK;
}

static unsigned int KDRV_AUDIO_PollMaster (struct file *filp, poll_table * wait)
{
    return 0;
}

int KDRV_AUDIO_Suspend (void)
{
    return AUD_RunSuspend ();
}

int KDRV_AUDIO_Resume (void)
{
    return AUD_RunResume ();
}

#if defined(CONFIG_LG_BUILTIN_KDRIVER) && defined(CONFIG_LGSNAP)
user_initcall_grp ("kdrv", AUDIO_Init);
#else
module_init (AUDIO_Init);
#endif
module_exit (AUDIO_Cleanup);

EXPORT_SYMBOL (AUDIO_OpenMaster);
EXPORT_SYMBOL (AUDIO_CloseMaster);
EXPORT_SYMBOL (AUDIO_RM_AllocNamedModule);
EXPORT_SYMBOL (AUDIO_RM_AllocModule);
EXPORT_SYMBOL (AUDIO_CM_ConnectModules);
EXPORT_SYMBOL (AUDIO_CM_DisconnectModules);
EXPORT_SYMBOL (AUDIO_RM_RemoveModule);
EXPORT_SYMBOL (AUDIO_IMC_SetParam);
EXPORT_SYMBOL (AUDIO_IMC_SendCmd);
EXPORT_SYMBOL (AUDIO_IMC_RegisterNamedEvent);
MODULE_AUTHOR ("LGE");
MODULE_DESCRIPTION ("base driver");
MODULE_LICENSE ("GPL");

/** @} */
