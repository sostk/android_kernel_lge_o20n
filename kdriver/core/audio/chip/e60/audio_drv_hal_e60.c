/*
    SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
    Copyright(c) 2019 by LG Electronics Inc.

    This program is free software; you can redistribute it and/or
    modify it under the terms of the GNU General Public License
    version 2 as published by the Free Software Foundation.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
    GNU General Public License for more details.
*/

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/ioport.h>   /**< For request_region, check_region etc */
#include <linux/rmap.h>
#include <linux/file.h>     /** < For Audio Memory debug */
#include <linux/syscalls.h>
#include <linux/fcntl.h>

#include <asm/io.h>         /**< For ioremap_nocache */
#include <asm/uaccess.h>
#include "proc_util.h"
#include "debug_util.h"

#include "base_types.h"
#include "base_device.h"
#include "os_util.h"

#include "audio_cfg.h"
#include "audio_drv.h"
#include "audio_buffer.h"
#include "audio_drv_hal.h"

#include "audio_reg_e60.h"

#ifdef HAVE_WOV
#include "wov_reg.h"
extern volatile uint32_t *wov_reg;
#define WOV_REG_NAME(name)              *(wov_reg + (WOVREG_##name)/4)
#define WOV_WR_NAME(name,value)         WOV_REG_NAME(name) = (value)
#define WOV_RD_NAME(name)               WOV_REG_NAME(name)
#endif

#include "hma_alloc.h"

#include "log.h"

logm_define (aud_chip, log_level_noti);
#define trace(fmt,args...)  logm_trace(aud_chip,fmt,##args)
#define debug(fmt,args...)  logm_debug(aud_chip,fmt,##args)
#define info(fmt,args...)   logm_info(aud_chip,fmt,##args)
#define noti(fmt,args...)   logm_noti(aud_chip,fmt,##args)
#define error(fmt,args...)  logm_error(aud_chip,fmt,##args)

//#define PRINT_REG_DEBUG

#ifdef PRINT_REG_DEBUG
#undef AUD_Wr
#define AUD_Wr(_r,_v)            do { \
                                 printk ("%s %p = 0x%x\n", #_r, &(AUD_Rd(_r)), ((UINT32)(_v))); \
                                 ((AUD_Rd(_r))=((UINT32)(_v))); \
                                 }while(0)
#undef AUD_RdFL
#define AUD_RdFL(_r)            do { \
                                ((g_pTempRegAud->_r)=(g_pRealRegAud->_r)); \
                                 printk ("read %s %p(0x%x)\n", #_r, &(g_pRealRegAud->_r), (g_pRealRegAud->_r)); \
                                 }while(0)
#endif

extern int E60A0_ANALOG_ReadRegister (UINT32 addr, UINT32 * pValue);
extern int E60A0_ANALOG_WriteRegister (UINT32 addr, UINT32 value);


extern LX_AUD_KDRV_T g_AudKdrv;

//audio dsp monitor
extern bool aud_monitor_dsp;

/* define AUDIO register */
extern volatile AUD_REG_T *g_pRealRegAud;
extern AUD_REG_T *g_pTempRegAud;

/**
 * Set a GPIO Pin Mux for Speaker I2S Output.
 * @see AUDIO_InitModule, gpio_core.c file.
*/
SINT32 AUDIO_CHIP_GPIO_DevSetPinMux (UINT32 port, BOOLEAN enable)
{
//TODO:????
#if 0
    UINT32 mask = 0;
    UINT32 value;

#ifndef _AUDIO_FPGA_TEST
    if (port == 81)             /* gpio81  CTOP_VD1 0xc9c71604 10_01 case */
    {
        //CTOP_CTRL_E60Ax_READ 및 CTOP_VD1 이름 , offset 필요
        value = CTOP_CTRL_E60Ax_READ (CTOP_VD1, 0x04);
        mask = 1 << 8;          //0x00000100;
        if (enable)
            value |= mask;
        else
            value &= (~mask);
        CTOP_CTRL_E60Ax_WRITE (CTOP_VD1, 0x04, value);
    }
    else if (port == 84)        /* gpio84 CTOP_FME1 0xc930b460 10_04 case */
    {
        //CTOP_CTRL_E60Ax_READ 및 CTOP_FME1 이름 , offset 필요
        value = CTOP_CTRL_E60Ax_READ (CTOP_FME1, 0x60);
        mask = 1 << 12;         //0x00001000;
        if (enable)
            value |= mask;
        else
            value &= (~mask);
        CTOP_CTRL_E60Ax_WRITE (CTOP_FME1, 0x60, value);
    }
    AUD_KDRV_PRINT ("AUDIO_CHIP_GPIO_DevSetPinMux\n");
#endif
#endif

    return RET_OK;
}

/**
 * Initialize Audio registers.
 * @see AUDIO_InitModule
*/
SINT32 AUDIO_CHIP_InitRegister (void)
{
    //Enable ARC Enable
    AUD_RdFL (aud_hdmi_arc_ctrl);
    AUD_Wr01 (aud_hdmi_arc_ctrl, host_hmrarcctrl, 0x1 << 1);
    AUD_WrFL (aud_hdmi_arc_ctrl);

    //Change SCART, HP Ouput Clock for 96Khz SPK output(2014.07.29)
    //Enable HP output bypass function for AUD reg.
    AUD_RdFL (aud_sct0bypasscmda);
    AUD_Wr (aud_sct0bypasscmda, 0x0);
    AUD_WrFL (aud_sct0bypasscmda);

    return RET_OK;
}

/**
 * Read write to registers.
 * This function is used for verification.
 * @see
*/
SINT32 AUDIO_CHIP_ReadAndWriteReg (LX_AUD_REG_INFO_T * pstRegInfo)
{
    switch (pstRegInfo->mode)
    {
        case LX_AUD_REG_READ:
        {
            pstRegInfo->readdata = ioread32 ((void *) g_pRealRegAud + pstRegInfo->addr);

            AUD_KDRV_PRINT ("<<< AUD_REG_READ  addr = 0x%2X, data = 0x%2X\n", pstRegInfo->addr,
                pstRegInfo->readdata);
            break;
        }

        case LX_AUD_REG_WRITE:
        {
            AUD_KDRV_PRINT (">>> AUD_REG_WRITE addr = 0x%2X, data = 0x%2X\n", pstRegInfo->addr,
                pstRegInfo->writedata);

            iowrite32 (pstRegInfo->writedata, (void *) g_pRealRegAud + pstRegInfo->addr);
            break;
        }

        case LX_AUD_REG_WRNRD:
        {
            AUD_KDRV_PRINT (">>> AUD_REG_WRITE addr = 0x%2X, data = 0x%2X\n", pstRegInfo->addr,
                pstRegInfo->writedata);

            iowrite32 (pstRegInfo->writedata, (void *) g_pRealRegAud + pstRegInfo->addr);
            pstRegInfo->readdata = ioread32 ((void *) g_pRealRegAud + pstRegInfo->addr);

            AUD_KDRV_PRINT ("<<< AUD_REG_READ  addr = 0x%2X, data = 0x%2X\n", pstRegInfo->addr,
                pstRegInfo->readdata);
            break;
        }

        case LX_AUD_REG_READ_ARRAY:
        case LX_AUD_REG_READ_ALL:
            return RET_ERROR;
            break;

        case LX_AUD_CTOP_REG_READ:
        case LX_AUD_CTOP_REG_WRITE:
        case LX_AUD_CTOP_REG_WRNRD:
        case LX_AUD_CTOP_REG_GET_MAX_ADDR:
            break;

        case LX_AUD_CTOP_REG_READ_ARRAY:
        case LX_AUD_CTOP_REG_READ_ALL:
            return RET_ERROR;
            break;

        case LX_AUD_ANALOG_REG_READ:
        case LX_AUD_ANALOG_REG_READ_ARRAY:
        case LX_AUD_ANALOG_REG_WRITE:
        case LX_AUD_ANALOG_REG_WRNRD:
            break;

        default:
            return RET_ERROR;
    }

    return RET_OK;
}
