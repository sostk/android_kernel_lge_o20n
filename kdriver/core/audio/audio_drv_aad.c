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



/** @file	audio_drv_aad.c
 *
 *  main driver implementation for  analog audio decoder device.
 *  analog audio decoder device will teach you how to make device driver with new platform.
 *
 *  author	wonchang.shin (wonchang.shin@lge.com)
 *  version	0.1
 *  date	2015.12.17
 *  note	Additional information.
 *
 *  @addtogroup lg1150_audio
 *	@{
 */


/*----------------------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    File Inclusions
----------------------------------------------------------------------------------------*/
#include <linux/mutex.h>

#include "audio_cfg.h"
#include "audio_drv.h"

#include "audio_imc_func.h"
#include "audio_buffer.h"
#include "common/adec_media_type.h"
#include "buffer/adec_buf_helper.h"

#include "audio_drv_manager.h"
#include "aad/audio_aad_coredrv.h"

#include "log.h"

logm_define (aud_aad, log_level_noti);
#define trace(fmt,args...)	logm_trace(aud_aad,fmt,##args)
#define debug(fmt,args...)	logm_debug(aud_aad,fmt,##args)
#define info(fmt,args...)	logm_info(aud_aad,fmt,##args)
#define error(fmt,args...)	logm_error(aud_aad,fmt,##args)

/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/
static DEFINE_MUTEX (_aad_lock);

/* AAD Debug Print Number. */
#define NUM_OF_AUD_AAD_PRINT_TYPE		9
#define NUM_OF_AUD_AAD_PRINT_COLOR		8

/* AAD Debug Print Type */
UINT8 *ui8AudAadPrintType[NUM_OF_AUD_AAD_PRINT_TYPE] = {
    "AAD_ERROR", "AAD_WARN", "AAD_NOTI", "AAD_INFO", "AAD_DEBUG",
    "AAD_TRACE", "AAD_PRINT", "AAD_ISR_DEBUG", "AAD_DEBUG_TMP"
};

/* AAD Debug Print Color */
UINT8 *ui8AudAadPrintColor[NUM_OF_AUD_AAD_PRINT_COLOR] = { "COLOR_BLACK",
    "COLOR_RED",
    "COLOR_GREEN",
    "COLOR_YELLOW",
    "COLOR_BLUE",
    "COLOR_PURPLE",
    "COLOR_CYAN",
    "COLOR_GRAY",
};


/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/
#define AUD_AAD_LOCK()			mutex_lock(&_aad_lock)
#define AUD_AAD_UNLOCK()		mutex_unlock(&_aad_lock)


/*----------------------------------------------------------------------------------------
    Type Definitions
----------------------------------------------------------------------------------------*/
static AUD_AAD_INFO_T _gAudAadInfo;


/*----------------------------------------------------------------------------------------
	Extern Function Prototype Declaration
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
	Extern Variables
----------------------------------------------------------------------------------------*/
//define Audio AAD device info.
extern AUDIO_AAD_DEVICE_T g_audio_aad_device;

//This value is set by IOCTL function.
extern BOOLEAN g_bAudHighDevOnOff;      ///< The Status of High Deviation to setted

//This value is set by Suspend and Resume for Band Setup.
extern BOOLEAN g_bAudAadBandSetup;


/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/

/*========================================================================================
	Implementation Group
========================================================================================*/
/**
 * Init Analog Audio Decoder.
 *
 * @param 	allocDev		[in] a allocated aad device.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		.
 */
static SINT32 AUDIO_InitAad (AUD_DEV_INFO_T * alloc_dev)
{
    AUD_AAD_INFO_T *pAadInfo = NULL;

    AUD_AAD_LOCK ();

    //Init analog audio decoder
    pAadInfo = &(_gAudAadInfo);
    AUDIO_IMC_Command (alloc_dev, ADEC_CMD_INIT, ADEC_MOD_TYPE_SOURCE);
    pAadInfo->status = AUD_STATUS_INIT;

    AUD_AAD_UNLOCK ();

    AAD_TRACE ("Init Audio AAD device %d\n", alloc_dev->dev);
    return RET_OK;
}

/**
 * Start Analog Audio Decoder.
 *
 * @param 	allocDev		[in] a allocated device.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		.
 */
static SINT32 AUDIO_StartAad (AUD_DEV_INFO_T * alloc_dev)
{
    AUD_AAD_INFO_T *pAadInfo = NULL;

    AUD_AAD_LOCK ();

    pAadInfo = &(_gAudAadInfo);

    //Start analog audio decoder
    AUDIO_IMC_Command (alloc_dev, ADEC_CMD_START, ADEC_MOD_TYPE_SOURCE);

    //Update driver status.
    pAadInfo->status = AUD_STATUS_START;

    AUD_AAD_UNLOCK ();

    AAD_TRACE ("Start Audio AAD device %d\n", alloc_dev->dev);
    return RET_OK;
}

/**
 * Stop Analog Audio Decoder.
 *
 * @param 	allocDev		[in] a allocated device.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		.
 */
static SINT32 AUDIO_StopAad (AUD_DEV_INFO_T * alloc_dev)
{
    AUD_AAD_INFO_T *pAadInfo = NULL;

    AUD_AAD_LOCK ();

    pAadInfo = &(_gAudAadInfo);

    // Stop analog audio decoder
    AUDIO_IMC_Command (alloc_dev, ADEC_CMD_STOP, ADEC_MOD_TYPE_SOURCE);

    //Update driver status.
    pAadInfo->status = AUD_STATUS_STOP;

    AUD_AAD_UNLOCK ();

    AAD_TRACE ("Stop Audio AAD device %d\n", alloc_dev->dev);
    return RET_OK;
}

/**
 * Flush Analog Audio Decoder.
 *
 * @param 	allocDev		[in] a allocated device.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		.
 */
static SINT32 AUDIO_FlushAad (AUD_DEV_INFO_T * alloc_dev)
{
    AUD_AAD_INFO_T *pAadInfo = NULL;

    AUD_AAD_LOCK ();

    pAadInfo = &(_gAudAadInfo);

    // Flush analog audio decoder
    AUDIO_IMC_Command (alloc_dev, ADEC_CMD_FLUSH, ADEC_MOD_TYPE_SOURCE);

    AUD_AAD_UNLOCK ();

    AAD_TRACE ("Flush Audio AAD device %d\n", alloc_dev->dev);
    return RET_OK;
}

/**
 * Close Analog Audio Decoder.
 *
 * @param 	allocDev		[in] a allocated device information.
 * @return 	if succeeded - RET_OK, else - RET_ERROR.
 * @see		KDRV_AUDIO_IoctlAad().
 */
static SINT32 AUDIO_CloseAad (AUD_DEV_INFO_T * alloc_dev)
{
    AUD_AAD_INFO_T *pAadInfo = NULL;

    pAadInfo = &_gAudAadInfo;

    if (pAadInfo->bClosed == TRUE)
        return RET_OK;

    AUDIO_IMC_RemoveAllEvent (alloc_dev);

    AUD_AAD_LOCK ();

    AUDIO_CM_DisconnectAllModules (alloc_dev);
    AUDIO_RM_ReleaseDev (alloc_dev);
    AUDIO_RM_FreeDev (alloc_dev);

    //Clear a Audio AAD resource.
    pAadInfo->bClosed = TRUE;
    pAadInfo->ui32AllocDev = 0;
    pAadInfo->alloc_dev = NULL;

    AUD_AAD_UNLOCK ();

    AAD_TRACE ("Close Device.\n");
    return RET_OK;
}

/**
 * Open Analog Audio Decoder.
 *
 * @param   void   [in]    None.
 * @return  a allocated device information.
 * @see     KDRV_AUDIO_IoctlAad().
 */
static AUD_DEV_INFO_T *AUDIO_OpenAad (void)
{
    SINT32 retVal = RET_OK;

    AUD_AAD_INFO_T *pAadInfo = NULL;
    ADEC_MODULE_ID aadMod = ADEC_MODULE_NOT_DEF;

    pAadInfo = &(_gAudAadInfo);

    AUD_AAD_LOCK ();

    pAadInfo->alloc_dev = AUDIO_RM_AllocDev (LX_AUD_DEV_TYPE_AAD, DEFAULT_DEV_INDEX);
    if (!pAadInfo->alloc_dev)
    {
        AUD_AAD_UNLOCK ();

        AAD_ERROR ("devType[%d] is not available \n", LX_AUD_DEV_TYPE_AAD);
        return LX_AUD_DEV_NONE;
    }

    aadMod = AUDIO_RM_AllocModule (ADEC_MOD_TYPE_SOURCE, ADEC_CORE_DSP0, ADEC_MODULE_AAD_IN);
    retVal = AUDIO_CM_InsertModuleLast (pAadInfo->alloc_dev, aadMod, AUD_BUFFER_TYPE_NONE);
    if (retVal < RET_OK)
    {
        AUD_AAD_UNLOCK ();

        AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", retVal);
        return LX_AUD_DEV_NONE;
    }

    //Set a AAD allocDev device.
    pAadInfo->ui32AllocDev = pAadInfo->alloc_dev->dev;
    pAadInfo->bClosed = FALSE;

    AUD_AAD_UNLOCK ();

    //Clears a Audio AAD information.
    pAadInfo->ui32DetectedSystem = 0xF;
    pAadInfo->bSetNicamSystem = 0;

    //Register a audio aad event.
    (void) AUD_AAD_RegisterEvent (pAadInfo);

    AAD_TRACE ("Open Audio AAD device %d\n", pAadInfo->alloc_dev->dev);
    return pAadInfo->alloc_dev;
}

/**
 * open handler for audio decoder device
 *
 */
SINT32 KDRV_AUDIO_OpenAad (struct inode * inode, struct file * filp)
{
    AUD_DEVICE_T *pDev = NULL;

    filp->private_data = kcalloc (1, sizeof (AUD_DEVICE_T), GFP_KERNEL);
    if (!filp->private_data)
    {
        error ("kmalloc failed.\n");
        return -ENOMEM;
    }

    pDev = (AUD_DEVICE_T *) filp->private_data;

    //Open Audio AAD Device
    pDev->alloc_dev = AUDIO_OpenAad ();
    if (!pDev->alloc_dev)
    {
        AUD_KDRV_ERROR ("KDRV_AUDIO_OpenAad : LX_AUD_DEV_TYPE_AAD is not available!!!\n");
        kfree (filp->private_data);
        return RET_ERROR;
    }

    //Init Audio AAD Device
    AUDIO_InitAad (pDev->alloc_dev);

    //Set a bIsOpened value.
    g_audio_aad_device.bIsOpened = TRUE;

    AAD_TRACE ("Open Audio AAD device\n");
    return RET_OK;
}

/**
 * close handler for audio decoder device
 *
 */
SINT32 KDRV_AUDIO_CloseAad (struct inode * inode, struct file * filp)
{
    SINT32 retVal = 0;

    AUD_DEVICE_T *pDev = NULL;
    AUD_AAD_INFO_T *pAadInfo = NULL;

    pDev = (AUD_DEVICE_T *) filp->private_data;
    if (pDev == NULL)
    {
        AAD_ERROR ("private_data is NULL\n");
        return RET_ERROR;
    }

    pAadInfo = &(_gAudAadInfo);

    if (pDev->alloc_dev)
    {
        if (pAadInfo->status == AUD_STATUS_START)
        {
            retVal = AUDIO_StopAad (pAadInfo->alloc_dev);
            if (retVal != RET_OK)
                AAD_TRACE ("AUDIO_StopAad() failed.\n");

            retVal = AUDIO_FlushAad (pAadInfo->alloc_dev);
            if (retVal != RET_OK)
                AAD_TRACE ("AUDIO_FlushAad() failed.\n");
        }

        retVal = AUDIO_CloseAad (pDev->alloc_dev);
        if (retVal != RET_OK)
            AAD_TRACE ("AUDIO_CloseAad() failed or already closed.\n");
    }

    kfree (pDev);

    //Set a bIsOpened value.
    g_audio_aad_device.bIsOpened = FALSE;

    AAD_TRACE ("Close Audio AAD device\n");
    return retVal;
}

/**
 * ioctl handler for audio decoder device.
 *
 *
 * note: if you have some critial data, you should protect them using semaphore or spin lock.
 */
long KDRV_AUDIO_IoctlAad (struct file *filp, unsigned int cmd, unsigned long arg)
{
    SINT32 retVal = 0;
    SINT32 err = 0;

    AUD_DEVICE_T *pDev = NULL;
    AUD_AAD_INFO_T *pAadInfo = NULL;

    pDev = (AUD_DEVICE_T *) filp->private_data;
    if (pDev == NULL)
        return RET_ERROR;

    /*
     * check if IOCTL command is valid or not.
     * - if magic value doesn't match, return error (-ENOTTY)
     * - if command is out of range, return error (-ENOTTY)
     *
     * note) -ENOTTY means "Inappropriate ioctl for device.
     */
    if (_IOC_TYPE (cmd) != AUD_AAD_IOC_MAGIC)
    {
        DBG_PRINT_WARNING ("invalid magic. magic=0x%02X, cmd=%08X\n", _IOC_TYPE (cmd), cmd);
        return -ENOTTY;
    }
    if (_IOC_NR (cmd) > AUD_AAD_IOC_MAXNR)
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

    AAD_TRACE ("cmd = %08X (cmd_idx=%d)\n", cmd, _IOC_NR (cmd));

    //Set a Audio AAD Module.
    pAadInfo = &(_gAudAadInfo);

    switch (cmd)
    {
        case AUD_AAD_IOR_GET_KDRV_HANDLE:
        {
            if (copy_to_user ((void *) arg, (void *) &(pDev->alloc_dev->dev), sizeof (UINT32)))
                return RET_ERROR;
            break;
        }

        case AUD_AAD_IO_START:
        {
            retVal = AUDIO_StartAad (pDev->alloc_dev);
            break;
        }

        case AUD_AAD_IO_STOP:
        {
            retVal = AUDIO_StopAad (pDev->alloc_dev);
            break;
        }

        case AUD_AAD_IO_FLUSH:
        {
            retVal = AUDIO_FlushAad (pDev->alloc_dev);
            break;
        }

        case AUD_AAD_IO_CLOSE_DEVICE:
        {
            retVal = AUDIO_CloseAad (pDev->alloc_dev);
            pDev->alloc_dev = NULL;
            break;
        }

        case AUD_AAD_IOW_INIT_MODULE:
        {
            LX_AAD_INIT_TYPE_T i_eInitType;

            AAD_TRACE ("AUD_AAD_IOW_INIT_MODULE...\n");

            if (copy_from_user (&i_eInitType, (void __user *) arg, sizeof (LX_AAD_INIT_TYPE_T)))
                return RET_ERROR;

            retVal = AUD_AAD_SIF_InitModule (i_eInitType);
            break;
        }

        case AUD_AAD_IOW_SIF_SET_HIGH_DEV_MODE:
        {
            LX_AAD_HIGH_DEV_SET_T i_eHighDevLevel;

            AAD_TRACE ("AUD_AAD_IOW_SIF_SET_HIGH_DEV_MODE...\n");

            if (copy_from_user (&i_eHighDevLevel, (void __user *) arg,
                    sizeof (LX_AAD_HIGH_DEV_SET_T)))
                return RET_ERROR;

            /* Set a g_bHighDevOnOff variable from app. call. */
            g_bAudHighDevOnOff = i_eHighDevLevel.bHighDevOnOff;
            AAD_WARN ("SET_HIGH_DEV_MODE : g_bHighDevOnOff = %d\n", g_bAudHighDevOnOff);

            retVal = AUD_AAD_SIF_SetHighDeviationMode (i_eHighDevLevel);
            break;
        }

        case AUD_AAD_IOW_SIF_SET_BAND_SETUP:
        {
            LX_AAD_SIF_SOUNDSYSTEM_T i_eSoundSystem;

            AAD_TRACE ("AUD_AAD_IOW_SIF_SET_BAND_SETUP...\n");

            if (copy_from_user (&i_eSoundSystem, (void __user *) arg,
                    sizeof (LX_AAD_SIF_SOUNDSYSTEM_T)))
                return RET_ERROR;

            //Re-Start Audio AAD Module.
            (void) AUDIO_StopAad (pDev->alloc_dev);
            (void) AUDIO_FlushAad (pDev->alloc_dev);

            (void) AUDIO_InitAad (pDev->alloc_dev);
            (void) AUDIO_StartAad (pDev->alloc_dev);

            retVal = AUD_AAD_SIF_SetBandSetup (i_eSoundSystem, pAadInfo);
            break;
        }

        case AUD_AAD_IOW_SIF_SET_MODE_SETUP:
        {
            LX_AAD_SIF_STANDARD_T i_eStandard;
            LX_AAD_SIF_SOUNDSYSTEM_T eSetSoundSystem;

            AAD_TRACE ("AUD_AAD_IOW_SIF_SET_MODE_SETUP...\n");

            if (copy_from_user (&i_eStandard, (void __user *) arg, sizeof (LX_AAD_SIF_STANDARD_T)))
                return RET_ERROR;

            //Set Mode using system select register based on the input parameter
            if ((i_eStandard >= LX_AAD_SIF_BG_NICAM && i_eStandard <= LX_AAD_SIF_BG_A2))
                eSetSoundSystem = LX_AAD_SIF_SYSTEM_BG;
            else if ((i_eStandard >= LX_AAD_SIF_I_NICAM && i_eStandard <= LX_AAD_SIF_I_FM))
                eSetSoundSystem = LX_AAD_SIF_SYSTEM_I;
            else if ((i_eStandard >= LX_AAD_SIF_DK_NICAM && i_eStandard <= LX_AAD_SIF_DK3_A2))
                eSetSoundSystem = LX_AAD_SIF_SYSTEM_DK;
            else if ((i_eStandard >= LX_AAD_SIF_L_NICAM && i_eStandard <= LX_AAD_SIF_L_AM))
                eSetSoundSystem = LX_AAD_SIF_SYSTEM_L;
            else if (i_eStandard == LX_AAD_SIF_MN_A2 || i_eStandard == LX_AAD_SIF_MN_BTSC
                || i_eStandard == LX_AAD_SIF_MN_EIAJ)
                eSetSoundSystem = LX_AAD_SIF_SYSTEM_MN;
            else
                eSetSoundSystem = LX_AAD_SIF_SYSTEM_UNKNOWN;

            //Check a audio sound system and standard.
            if (eSetSoundSystem != g_i_eAudSystem)
            {
                //Re-Start Audio AAD Module.
                (void) AUDIO_StopAad (pDev->alloc_dev);
                (void) AUDIO_FlushAad (pDev->alloc_dev);

                (void) AUDIO_InitAad (pDev->alloc_dev);
                (void) AUDIO_StartAad (pDev->alloc_dev);

                //Sets a SIF Band(B/G, I, DK, L, M).
                (void) AUD_AAD_SIF_SetBandSetup (eSetSoundSystem, pAadInfo);

                AAD_ERROR ("SIF_SET_MODE_SETUP : i_eStandard = %d => eSetSoundSystem = %d\n",
                    i_eStandard, eSetSoundSystem);
            }

            retVal = AUD_AAD_SIF_SetModeSetup (i_eStandard);
            break;
        }

        case AUD_AAD_IOW_SIF_SET_USER_ANALOG_MODE:
        {
            LX_ATV_AUDIO_MODE_SET_T i_eAudioModeSet;

            AAD_TRACE ("AUD_AAD_IOW_SIF_SET_USER_ANALOG_MODE...\n");

            if (copy_from_user (&i_eAudioModeSet, (void __user *) arg,
                    sizeof (LX_ATV_AUDIO_MODE_SET_T)))
                return RET_ERROR;

            retVal = AUD_AAD_SIF_SetUserAnalogMode (i_eAudioModeSet);
            break;
        }

        case AUD_AAD_IOW_SIF_SET_THRESHOLD_LEVEL:
        {
            LX_AAD_SIF_THRESHOLD_T i_stTresholdLevel;

            AAD_TRACE ("AUD_AAD_IOW_SIF_SET_THRESHOLD_LEVEL...\n");

            if (copy_from_user (&i_stTresholdLevel, (void __user *) arg,
                    sizeof (LX_AAD_SIF_THRESHOLD_T)))
                return RET_ERROR;

            retVal = AUD_AAD_SIF_SetThresholdLevel (i_stTresholdLevel);
            break;
        }

        case AUD_AAD_IORW_SIF_GET_BAND_DETECT:
        {
            LX_AAD_SIF_SYSTEM_INFO_T io_stSystemInfo;

            AAD_TRACE ("AUD_AAD_IORW_SIF_GET_BAND_DETECT...\n");

            if (copy_from_user (&io_stSystemInfo, (void __user *) arg,
                    sizeof (LX_AAD_SIF_SYSTEM_INFO_T)))
                return RET_ERROR;

            //Re-Start Audio AAD Module.
            (void) AUDIO_StopAad (pDev->alloc_dev);
            (void) AUDIO_FlushAad (pDev->alloc_dev);

            (void) AUDIO_InitAad (pDev->alloc_dev);
            (void) AUDIO_StartAad (pDev->alloc_dev);

            retVal = AUD_AAD_SIF_GetBandDetect (&io_stSystemInfo, pAadInfo);

            //Stop Audio AAD Module.
            (void) AUDIO_StopAad (pDev->alloc_dev);
            (void) AUDIO_FlushAad (pDev->alloc_dev);

            if (copy_to_user ((void *) arg, (void *) &io_stSystemInfo,
                    sizeof (LX_AAD_SIF_SYSTEM_INFO_T)))
                return RET_ERROR;
            break;
        }

        case AUD_AAD_IORW_SIF_CHECK_SOUND_MODE:
        {
            LX_AAD_SIF_STANDARD_INFO_T io_stStandardInfo;

            AAD_TRACE ("AUD_AAD_IORW_SIF_CHECK_SOUND_MODE...\n");

            if (copy_from_user (&io_stStandardInfo, (void __user *) arg,
                    sizeof (LX_AAD_SIF_STANDARD_INFO_T)))
                return RET_ERROR;

            retVal = AUD_AAD_SIF_CheckSoundMode (&io_stStandardInfo);

            if (copy_to_user ((void *) arg, (void *) &io_stStandardInfo,
                    sizeof (LX_AAD_SIF_STANDARD_INFO_T)))
                return RET_ERROR;
            break;
        }

        case AUD_AAD_IOR_SIF_GET_THRESHOLD_LEVEL:
        {
            LX_AAD_SIF_THRESHOLD_T io_stTresholdLevel;

            AAD_TRACE ("AUD_AAD_IOR_SIF_GET_THRESHOLD_LEVEL...\n");

            if (copy_from_user (&io_stTresholdLevel, (void __user *) arg,
                    sizeof (LX_AAD_SIF_THRESHOLD_T)))
                return RET_ERROR;

            retVal = AUD_AAD_SIF_GetThresholdLevel (&io_stTresholdLevel);

            if (copy_to_user ((void *) arg, (void *) &io_stTresholdLevel,
                    sizeof (LX_AAD_SIF_THRESHOLD_T)))
                return RET_ERROR;
            break;
        }

        case AUD_AAD_IOR_SIF_GET_CUR_ANALOG_MODE:
        {
            LX_ATV_AUDIO_MODE_GET_T eAudioMode;

            AAD_TRACE ("AUD_AAD_IOR_SIF_GET_CUR_ANALOG_MODE...\n");

            retVal = AUD_AAD_SIF_GetCurAnalogMode (&eAudioMode);

            if (copy_to_user ((void *) arg, (void *) &eAudioMode, sizeof (LX_ATV_AUDIO_MODE_GET_T)))
                return RET_ERROR;
            break;
        }

        case AUD_AAD_IOR_SIF_GET_SIF_STATUS:
        {
            BOOLEAN bSIFStatus;

            AAD_TRACE ("AUD_AAD_IOR_SIF_GET_SIF_STATUS...\n");

            retVal = AUD_AAD_SIF_GetSIFSatus (&bSIFStatus);

            if (copy_to_user ((void *) arg, (void *) &bSIFStatus, sizeof (BOOLEAN)))
                return RET_ERROR;
            break;
        }

        case AUD_AAD_IOW_SIF_SET_EQ_MODE:
        {
            UINT32 setEQMode;

            AAD_TRACE ("AUD_AAD_IOW_SIF_SET_EQ_MODE...\n");

            if (copy_from_user (&setEQMode, (void __user *) arg, sizeof (UINT32)))
                return RET_ERROR;

            retVal = AUD_AAD_SIF_SetAudioEQMode (setEQMode);

            AAD_WARN ("AUD_AAD_IOW_SIF_SET_EQ_MODE : setEQMode = %d\n", setEQMode);
            break;
        }

        case AUD_AAD_IORW_SIF_READ_AND_WRITE_REG:
        {
            LX_AAD_REG_INFO_T io_stRegInfo = { 0 };

            AAD_TRACE ("AUD_AAD_IORW_SIF_READ_AND_WRITE_REG...\n");

            if (copy_from_user (&io_stRegInfo, (void __user *) arg, sizeof (LX_AAD_REG_INFO_T)))
                return RET_ERROR;

            retVal = AUD_AAD_SIF_ReadAndWriteReg (&io_stRegInfo);

            if (copy_to_user ((void *) arg, (void *) &io_stRegInfo, sizeof (LX_AAD_REG_INFO_T)))
                return RET_ERROR;
            break;
        }

        case AUD_AAD_IOW_DEBUG_PRINT_CTRL:
        {
            LX_AAD_DEBUG_CTRL_T i_stDebugCtrl;

            AAD_TRACE ("AUD_AAD_IOW_DEBUG_PRINT_CTRL\n");

            if (copy_from_user (&i_stDebugCtrl, (void __user *) arg, sizeof (LX_AAD_DEBUG_CTRL_T)))
                return RET_ERROR;

            if ((i_stDebugCtrl.printType >= NUM_OF_AUD_AAD_PRINT_TYPE)
                || (i_stDebugCtrl.printColor >= NUM_OF_AUD_AAD_PRINT_COLOR))
            {
                AAD_ERROR ("Check Argument\n");
                return RET_ERROR;
            }

            if (i_stDebugCtrl.printColor == DBG_COLOR_NONE)
            {
                OS_DEBUG_DisableModuleByIndex (g_audio_aad_debug_fd, i_stDebugCtrl.printType);
                AAD_WARN ("AAD_PRINT_TYPE[%s] is disabled.\n",
                    ui8AudAadPrintType[i_stDebugCtrl.printType]);
            }
            else
            {
                OS_DEBUG_EnableModuleByIndex (g_audio_aad_debug_fd, i_stDebugCtrl.printType,
                    i_stDebugCtrl.printColor);
                AAD_WARN ("AAD_PRINT_TYPE[%s] is enabled Color is [%s].\n",
                    ui8AudAadPrintType[i_stDebugCtrl.printType],
                    ui8AudAadPrintColor[i_stDebugCtrl.printColor - 1]);
            }

            return RET_OK;
        }


        case AUD_AAD_IORW_SET_IMC_COMMAND:
        {
            LX_AAD_IMC_CMD_T imcCmd;

            AAD_TRACE ("AUD_AAD_IOW_SIF_SET_AAD_SIF_INPUT...\n");

            if (copy_from_user (&imcCmd, (void __user *) arg, sizeof (LX_AAD_IMC_CMD_T)))
                return RET_ERROR;

            retVal = AUD_AAD_SIF_SetImcCommand (&imcCmd);

            if (copy_to_user ((void *) arg, (void *) &imcCmd, sizeof (LX_AAD_IMC_CMD_T)))
                return RET_ERROR;
            break;
        }


        default:
        {
            /* redundant check but it seems more readable */
            DBG_PRINT_ERROR ("Invalid IOCTL Call!!!\n");
            retVal = RET_INVALID_IOCTL;
            break;
        }
    }

    AAD_TRACE ("cmd = %08X (cmd_idx=%d)\n", cmd, _IOC_NR (cmd));
    return retVal;
}

#ifdef CONFIG_COMPAT
long KDRV_AUDIO_CompatIoctlAad (struct file *filp, unsigned int cmd, unsigned long arg)
{
    long ret;

    ret = KDRV_AUDIO_IoctlAad (filp, cmd, arg);

    return ret;
}
#endif

void KDRV_AUDIO_ResetAad (void)
{
    SINT32 retVal = RET_OK;
    SINT32 i = 0;

    AUD_DEV_INFO_T *pDevInfo = NULL;
    AUD_AAD_INFO_T *pAadInfo = NULL;

    pAadInfo = &_gAudAadInfo;
    pAadInfo->bResetting = TRUE;

    pDevInfo = pAadInfo->alloc_dev;
    if (pDevInfo == NULL)
    {
        AUD_KDRV_DEBUG ("pDevInfo is NULL.\n");
        return;
    }

    //Check a Audio AAD Module Status.
    if (pAadInfo->status == AUD_STATUS_START)
    {
        //Stop & Flush Audio AAD Module.
        AUDIO_StopAad (pDevInfo);
        AUDIO_FlushAad (pDevInfo);
    }

    AUDIO_CM_DisconnectAllModules (pDevInfo);

    for (i = (pDevInfo->numMod - 1); i >= 0; i--)
    {
        ADEC_MODULE_ID modId = ADEC_MODULE_NOT_DEF;
#if 0
        modId = pDevInfo->allocModInfo[i].modId;
#else
        if (pDevInfo->pModInfo[i] != NULL)
            modId = pDevInfo->pModInfo[i]->mod;
#endif
        if (modId == ADEC_MODULE_NOT_DEF)
            continue;

        retVal = AUDIO_RM_RemoveModule (pAadInfo->alloc_dev, modId);
        if (retVal < RET_OK)
        {
            AUD_KDRV_DEBUG ("AUDIO_RM_RemoveModule(%p, %d) failed(%d)!!!\n", pAadInfo->alloc_dev,
                modId, retVal);
            continue;
        }

        AUDIO_RM_FreeModule (modId);
    }

    AUDIO_IMC_RemoveAllEvent (pAadInfo->alloc_dev);
}

void KDRV_AUDIO_ResetAadParam (void)
{
    SINT32 retVal = RET_OK;
    ADEC_MODULE_ID aadMod = ADEC_MODULE_NOT_DEF;

    AUD_AAD_INFO_T *pAadInfo = NULL;

    pAadInfo = &_gAudAadInfo;
    if (!pAadInfo->alloc_dev)
        return;

    aadMod = AUDIO_RM_AllocModule (ADEC_MOD_TYPE_SOURCE, ADEC_CORE_DSP0, ADEC_MODULE_AAD_IN);

    retVal = AUDIO_CM_InsertModuleLast (pAadInfo->alloc_dev, aadMod, AUD_BUFFER_TYPE_NONE);
    if (retVal < RET_OK)
    {
        AUD_KDRV_ERROR ("AUDIO_CM_InsertModuleLast(%d) failed!!!\n", retVal);
        return;
    }

    //Clears a Audio AAD information.
    pAadInfo->ui32DetectedSystem = 0xF;
    pAadInfo->bSetNicamSystem = 0;

    //Register a audio aad event.
    AUD_AAD_RegisterEvent (pAadInfo);
}

/**
 * Restart Capture.
 *
 * @see		AUDIO_Restart().
 */
void KDRV_AUDIO_RestartAad (void)
{
    AUD_AAD_INFO_T *pAadInfo = NULL;

    pAadInfo = &_gAudAadInfo;
    if (!pAadInfo->alloc_dev)
        return;

    //Re-Start Audio AAD Module.
    (void) AUDIO_InitAad (pAadInfo->alloc_dev);
    (void) AUDIO_StartAad (pAadInfo->alloc_dev);

    /* Set a AAD band setup by saved value. */
    (void) AUD_AAD_ResumeBandSetup (g_i_eAudSystem);

    /* Set a AAD audio output mode by saved value. */
    (void) AUD_AAD_SIF_SetUserAnalogMode (g_i_eAudAudioModeSet);

    pAadInfo->bResetting = FALSE;
}

/**
 * set a hdev level for audio sif(aad) device
 *
 */
static SINT32 kcontrol_hdevlevel (SIF_DEVICE_T * sif_dev, SINT32 hdevlevel)
{
    SINT32 retVal = 0;

    LX_AAD_HIGH_DEV_SET_T eHighDevMode = { FALSE, LX_AAD_HIGH_DEV_LEVEL_OFF };

    /* Change High Deviation Level Value */
    eHighDevMode.bHighDevOnOff = hdevlevel;

    if (hdevlevel)
    {
        /* To eliminate audio noise in sweep test, default value is changed from 50Khz and to 100 Khz. */
        if (sif_dev->countryext & LX_AAD_KOREA_A2_SELECT)
            eHighDevMode.highDevLevel = LX_AAD_HIGH_DEV_LEVEL_2;        //200Khz
        else if (sif_dev->countryext & LX_AAD_DVB_AJJA_SELECT)
            eHighDevMode.highDevLevel = LX_AAD_HIGH_DEV_LEVEL_4;        //540Khz, 2012.03.28
        else if (sif_dev->countryext & LX_AAD_DVB_IN_SELECT)
            eHighDevMode.highDevLevel = LX_AAD_HIGH_DEV_LEVEL_4;        //540Khz, 2014.03.26
        else if (sif_dev->countryext & LX_AAD_DVB_SELECT
            || sif_dev->countryext & LX_AAD_DVB_CN_SELECT)
            eHighDevMode.highDevLevel = LX_AAD_HIGH_DEV_LEVEL_3;        //384Khz
        else if (sif_dev->countryext & LX_AAD_DVB_ID_SELECT)
            eHighDevMode.highDevLevel = LX_AAD_HIGH_DEV_LEVEL_3;        //384Khz, 2014.04.03
        else
            eHighDevMode.highDevLevel = LX_AAD_HIGH_DEV_LEVEL_2;        //200Khz, 2018.12.14
    }
    else
    {
        if (sif_dev->countryext & LX_AAD_KOREA_A2_SELECT)
            eHighDevMode.highDevLevel = LX_AAD_HIGH_DEV_LEVEL_1;        //100Khz
        else if (sif_dev->countryext & LX_AAD_DVB_AJJA_SELECT)
            eHighDevMode.highDevLevel = LX_AAD_HIGH_DEV_LEVEL_1;        //100kHz
        else if (sif_dev->countryext & LX_AAD_DVB_IN_SELECT)
            eHighDevMode.highDevLevel = LX_AAD_HIGH_DEV_LEVEL_1;        //100Khz, 2018.12.14
        else if (sif_dev->countryext & LX_AAD_DVB_SELECT
            || sif_dev->countryext & LX_AAD_DVB_CN_SELECT)
            eHighDevMode.highDevLevel = LX_AAD_HIGH_DEV_LEVEL_1;        //100Khz
        else if (sif_dev->countryext & LX_AAD_DVB_ID_SELECT)
            eHighDevMode.highDevLevel = LX_AAD_HIGH_DEV_LEVEL_1;        //100Khz, 2018.12.14
        else
            eHighDevMode.highDevLevel = LX_AAD_HIGH_DEV_LEVEL_1;        //100Khz, 2018.12.14
    }

    retVal = AUD_AAD_SIF_SetHighDeviationMode (eHighDevMode);

    return retVal;
}

/**
 * set a a2 threshold level for audio sif(aad) device
 *
 */
static SINT32 kcontrol_a2thresholdlevel (SIF_DEVICE_T * sif_dev, SINT32 a2thdlevel)
{
    SINT32 retVal = 0;

    LX_AAD_SIF_THRESHOLD_T level = { 0, };

    if (sif_dev->countryext & LX_AAD_KOREA_A2_SELECT
        || sif_dev->countryext & LX_AAD_DVB_AJJA_SELECT)
    {
        /* Set threshold mode and level. */
        level.mode = LX_AAD_THRES_CAR2_MAGITUDE;
        level.carrier2Magitude = 0;

        //Set a minimum value to 11 from UI memu.
        if (a2thdlevel <= 11)
            a2thdlevel = 11;

        //Set a stereo threshold.
        level.mode |= LX_AAD_THRES_ID_MAGNITUDE;
        level.stereoIDMagHigh = a2thdlevel;     //UI : 11
        level.stereoIDMagLow = a2thdlevel;      //UI : 11

        retVal = AUD_AAD_SIF_SetThresholdLevel (level);
    }

    return retVal;
}


/**
 * open handler for audio sif(aad) device
 *
 */
SIF_DEVICE_T *kcontrol_sif_open (void)
{
    SIF_DEVICE_T *sif_dev = NULL;

    sif_dev = kcalloc (1, sizeof (SIF_DEVICE_T), GFP_KERNEL);
    if (!sif_dev)
    {
        AUD_KDRV_ERROR ("no mem\n");
        return NULL;
    }

    //Open Audio AAD Device
    sif_dev->alloc_dev = AUDIO_OpenAad ();
    if (!sif_dev->alloc_dev)
    {
        AUD_KDRV_ERROR ("KDRV_AUDIO_OpenSif : LX_AUD_DEV_TYPE_AAD is not available!!!\n");
        kfree (sif_dev);
        return NULL;
    }

    //Init Audio AAD Device
    AUDIO_InitAad (sif_dev->alloc_dev);

    //Set a bIsOpened value.
    g_audio_aad_device.bIsOpened = TRUE;

    //Set a system default value.
    sif_dev->hdevlevel = 0;
    sif_dev->a2thdlevel = 0;
    sif_dev->countryext = LX_AAD_TYPE_NONE;
    sif_dev->soundsystem = LX_AAD_SIF_SYSTEM_UNKNOWN;

    AAD_TRACE ("Open Audio SIF device\n");
    return sif_dev;
}

/**
 * close handler for audio sif device
 *
 */
SINT32 kcontrol_sif_close (SIF_DEVICE_T * sif_dev)
{
    SINT32 retVal = 0;

    AUD_AAD_INFO_T *pAadInfo = NULL;

    if (sif_dev == NULL)
    {
        AAD_ERROR ("sif_dev is NULL\n");
        return RET_ERROR;
    }

    pAadInfo = &(_gAudAadInfo);

    if (sif_dev->alloc_dev)
    {
        if (pAadInfo->status == AUD_STATUS_START)
        {
            retVal = AUDIO_StopAad (pAadInfo->alloc_dev);
            if (retVal != RET_OK)
                AAD_TRACE ("AUDIO_StopAad() failed.\n");

            retVal = AUDIO_FlushAad (pAadInfo->alloc_dev);
            if (retVal != RET_OK)
                AAD_TRACE ("AUDIO_FlushAad() failed.\n");
        }

        retVal = AUDIO_CloseAad (sif_dev->alloc_dev);
        if (retVal != RET_OK)
            AAD_TRACE ("AUDIO_CloseAad() failed or already closed.\n");
    }

    kfree (sif_dev);

    //Set a bIsOpened value.
    g_audio_aad_device.bIsOpened = FALSE;

    AAD_TRACE ("Close Audio AAD device\n");
    return retVal;
}

/**
 * detect sound system for audio sif device
 *
 */
SINT32 kcontrol_sif_detectsoundsystem (SIF_DEVICE_T * sif_dev)
{
    SINT32 retVal = 0;

    AUD_AAD_INFO_T *pAadInfo = &(_gAudAadInfo);
    LX_AAD_SIF_SYSTEM_INFO_T io_stSystemInfo;

    if (sif_dev == NULL)
    {
        AAD_ERROR ("sif_dev is NULL\n");
        return RET_ERROR;
    }

    //Re-Start Audio AAD Module.
    (void) AUDIO_StopAad (sif_dev->alloc_dev);
    (void) AUDIO_FlushAad (sif_dev->alloc_dev);

    (void) AUDIO_InitAad (sif_dev->alloc_dev);
    (void) AUDIO_StartAad (sif_dev->alloc_dev);

    /* Set sound system value */
    io_stSystemInfo.setSystem = sif_dev->detectsoundsystem;
    io_stSystemInfo.bManualMode = FALSE;

    retVal = AUD_AAD_SIF_GetBandDetect (&io_stSystemInfo, pAadInfo);

    if (retVal == RET_OK)
        sif_dev->detectedsoundsystem = io_stSystemInfo.detectedSystem;
    else
        sif_dev->detectedsoundsystem = LX_AAD_SIF_SYSTEM_UNKNOWN;

    sif_dev->band_strength = io_stSystemInfo.bandStrength;

    AAD_TRACE ("kcontrol_sif_detectsoundsystem\n");
    return retVal;
}

/**
 * set sound system for audio sif device
 *
 */
SINT32 kcontrol_sif_bandsetup (SIF_DEVICE_T * sif_dev)
{
    SINT32 retVal = 0;

    AUD_AAD_INFO_T *pAadInfo = &(_gAudAadInfo);

    if (sif_dev == NULL)
    {
        AAD_ERROR ("sif_dev is NULL\n");
        return RET_ERROR;
    }

    if (sif_dev->countryext & SIF_AAD_ATSC_A2_ALL_MASK)
        g_eAudAadInitType = LX_AAD_INIT_ATSC_A2_SELECT;
    else if (sif_dev->countryext & SIF_AAD_BTSC_ALL_MASK)
        g_eAudAadInitType = LX_AAD_INIT_ATSC_BTSC_SELECT;
    else if (sif_dev->countryext == LX_AAD_DVB_ID_SELECT)
        g_eAudAadInitType = LX_AAD_INIT_DVB_ID_SELECT;
    else if (sif_dev->countryext == LX_AAD_DVB_IN_SELECT)
        g_eAudAadInitType = LX_AAD_INIT_DVB_IN_SELECT;
    else if (sif_dev->countryext == LX_AAD_DVB_CN_SELECT)
        g_eAudAadInitType = LX_AAD_INIT_DVB_CN_SELECT;
    else if (sif_dev->countryext == LX_AAD_DVB_AJJA_SELECT)
        g_eAudAadInitType = LX_AAD_INIT_DVB_AJJA_SELECT;
    else
        g_eAudAadInitType = LX_AAD_INIT_DVB_SELECT;

    //Re-Start Audio AAD Module.
    (void) AUDIO_StopAad (sif_dev->alloc_dev);
    (void) AUDIO_FlushAad (sif_dev->alloc_dev);

    (void) AUDIO_InitAad (sif_dev->alloc_dev);
    (void) AUDIO_StartAad (sif_dev->alloc_dev);

    //Set a High Deviation Level.
    (void) kcontrol_hdevlevel (sif_dev, sif_dev->hdevlevel);

    //Set a A2 Threshold Level
    if (sif_dev->a2thdlevel == 0)
        sif_dev->a2thdlevel = 11;
    (void) kcontrol_a2thresholdlevel (sif_dev, sif_dev->a2thdlevel);

    //Set a Band Setup
    retVal = AUD_AAD_SIF_SetBandSetup (sif_dev->soundsystem, pAadInfo);

    AAD_TRACE ("kcontrol_sif_detectsoundsystem\n");
    return retVal;
}

/**
 * set sound standard for audio sif device
 *
 */
SINT32 kcontrol_sif_standardsetup (SIF_DEVICE_T * sif_dev)
{
    SINT32 retVal = 0;

    LX_AAD_SIF_SOUNDSYSTEM_T eSetSoundSystem;

    AUD_AAD_INFO_T *pAadInfo = &(_gAudAadInfo);

    if (sif_dev == NULL)
    {
        AAD_ERROR ("sif_dev is NULL\n");
        return RET_ERROR;
    }

    //Set Mode using system select register based on the input parameter
    if ((sif_dev->setsoundstandard >= LX_AAD_SIF_BG_NICAM
            && sif_dev->setsoundstandard <= LX_AAD_SIF_BG_A2))
        eSetSoundSystem = LX_AAD_SIF_SYSTEM_BG;
    else if ((sif_dev->setsoundstandard >= LX_AAD_SIF_I_NICAM
            && sif_dev->setsoundstandard <= LX_AAD_SIF_I_FM))
        eSetSoundSystem = LX_AAD_SIF_SYSTEM_I;
    else if ((sif_dev->setsoundstandard >= LX_AAD_SIF_DK_NICAM
            && sif_dev->setsoundstandard <= LX_AAD_SIF_DK3_A2))
        eSetSoundSystem = LX_AAD_SIF_SYSTEM_DK;
    else if ((sif_dev->setsoundstandard >= LX_AAD_SIF_L_NICAM
            && sif_dev->setsoundstandard <= LX_AAD_SIF_L_AM))
        eSetSoundSystem = LX_AAD_SIF_SYSTEM_L;
    else if (sif_dev->setsoundstandard == LX_AAD_SIF_MN_A2
        || sif_dev->setsoundstandard == LX_AAD_SIF_MN_BTSC
        || sif_dev->setsoundstandard == LX_AAD_SIF_MN_EIAJ)
        eSetSoundSystem = LX_AAD_SIF_SYSTEM_MN;
    else
        eSetSoundSystem = LX_AAD_SIF_SYSTEM_UNKNOWN;

    //Check a audio sound system and standard.
    if (eSetSoundSystem != g_i_eAudSystem)
    {
        //Re-Start Audio AAD Module.
        (void) AUDIO_StopAad (sif_dev->alloc_dev);
        (void) AUDIO_FlushAad (sif_dev->alloc_dev);

        (void) AUDIO_InitAad (sif_dev->alloc_dev);
        (void) AUDIO_StartAad (sif_dev->alloc_dev);

        //Sets a SIF Band(B/G, I, DK, L, M).
        (void) AUD_AAD_SIF_SetBandSetup (eSetSoundSystem, pAadInfo);
    }

    retVal = AUD_AAD_SIF_SetModeSetup (sif_dev->setsoundstandard);

    AAD_TRACE ("kcontrol_sif_standardsetup\n");
    return retVal;
}

/**
 * get sound standard for audio sif device
 *
 */
SINT32 kcontrol_sif_getsoundstandard (SIF_DEVICE_T * sif_dev)
{
    SINT32 retVal = 0;

    LX_AAD_SIF_STANDARD_T standardMode;

    if (sif_dev == NULL)
    {
        AAD_ERROR ("sif_dev is NULL\n");
        return RET_ERROR;
    }

    retVal = AUD_AAD_SIF_GetSoundStandardMode (&standardMode);
    sif_dev->getsoundstandard = standardMode;

    AAD_TRACE ("kcontrol_sif_getsoundstandard\n");
    return retVal;
}

/**
 * get current analog mode for audio sif device
 *
 */
SINT32 kcontrol_sif_curanalogmode (SIF_DEVICE_T * sif_dev)
{
    SINT32 retVal = 0;

    LX_ATV_AUDIO_MODE_GET_T eAudioMode;

    if (sif_dev == NULL)
    {
        AAD_ERROR ("sif_dev is NULL\n");
        return RET_ERROR;
    }

    retVal = AUD_AAD_SIF_GetCurAnalogMode (&eAudioMode);
    sif_dev->getaudiomode = eAudioMode;

    AAD_TRACE ("kcontrol_sif_curanalogmode\n");
    return retVal;
}

/**
 * set user analog mode for audio sif device
 *
 */
SINT32 kcontrol_sif_useranalogmode (SIF_DEVICE_T * sif_dev)
{
    SINT32 retVal = 0;

    LX_ATV_AUDIO_MODE_SET_T i_eAudioModeSet;

    if (sif_dev == NULL)
    {
        AAD_ERROR ("sif_dev is NULL\n");
        return RET_ERROR;
    }

    i_eAudioModeSet = sif_dev->setaudiomode;

    retVal = AUD_AAD_SIF_SetUserAnalogMode (i_eAudioModeSet);

    AAD_TRACE ("kcontrol_sif_useranalogmode\n");
    return retVal;
}

/**
 * get sif status for audio sif device
 *
 */
SINT32 kcontrol_sif_sifexist (SIF_DEVICE_T * sif_dev)
{
    SINT32 retVal = 0;

    BOOLEAN bSIFStatus;

    if (sif_dev == NULL)
    {
        AAD_ERROR ("sif_dev is NULL\n");
        return RET_ERROR;
    }

    retVal = AUD_AAD_SIF_GetSIFSatus (&bSIFStatus);
    sif_dev->sifstatus = bSIFStatus;

    AAD_TRACE ("kcontrol_sif_sifexist\n");
    return retVal;
}

/**
 * set high deviation level for audio sif device
 *
 */
SINT32 kcontrol_sif_hdevlevel (SIF_DEVICE_T * sif_dev)
{
    SINT32 retVal = 0;

    if (sif_dev == NULL)
    {
        AAD_ERROR ("sif_dev is NULL\n");
        return RET_ERROR;
    }

    retVal = kcontrol_hdevlevel (sif_dev, sif_dev->hdevlevel);
    g_bAudHighDevOnOff = sif_dev->hdevlevel;

    AAD_TRACE ("kcontrol_sif_hdevlevel\n");
    return retVal;
}

/**
 * set a2 threshold level for audio sif device
 *
 */
SINT32 kcontrol_sif_a2thresholdlevel (SIF_DEVICE_T * sif_dev)
{
    SINT32 retVal = 0;

    if (sif_dev == NULL)
    {
        AAD_ERROR ("sif_dev is NULL\n");
        return RET_ERROR;
    }

    retVal = kcontrol_a2thresholdlevel (sif_dev, sif_dev->a2thdlevel);

    AAD_TRACE ("kcontrol_sif_a2thresholdlevel\n");
    return retVal;
}

SINT32 kcontrol_sif_set_data_drop (SIF_DEVICE_T * sif_dev, bool on_off)
{
    return AUD_AAD_SIF_SetDataDrop (on_off);
}
