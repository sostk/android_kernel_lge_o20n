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
 *  Linux proc interface for audio device.
 *  audio device will teach you how to make device driver with new platform.
 *
 *  author  wonchang.shin (wonchang.shin@lge.com)
 *  version 1.0
 *  date    2016.03.02
 *  note    Additional information.
 *
 *  @addtogroup lg1150_audio
 *  @{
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
#include "hal.h"

#include "audio_reg_m19.h"

#include "hma_alloc.h"

#include "log.h"

logm_define (aud_chip, log_level_noti);
#define trace(fmt,args...)  logm_trace(aud_chip,fmt,##args)
#define debug(fmt,args...)  logm_debug(aud_chip,fmt,##args)
#define info(fmt,args...)   logm_info(aud_chip,fmt,##args)
#define noti(fmt,args...)   logm_noti(aud_chip,fmt,##args)
#define error(fmt,args...)  logm_error(aud_chip,fmt,##args)


extern int M19A0_ANALOG_ReadRegister (UINT32 addr, UINT32 * pValue);
extern int M19A0_ANALOG_WriteRegister (UINT32 addr, UINT32 value);


extern LX_AUD_KDRV_T g_AudKdrv;

//audio dsp monitor
extern bool aud_monitor_dsp;

/* define AUDIO register */
extern volatile AUD_REG_T *g_pRealRegAud;
extern AUD_REG_T *g_pTempRegAud;

static UINT32 _gAddrMemShareBase = 0;

/**
 * Set a GPIO Pin Mux for Speaker I2S Output.
 * @see AUDIO_InitModule, gpio_core.c file.
*/
SINT32 AUDIO_CHIP_GPIO_DevSetPinMux (UINT32 port, BOOLEAN enable)
{
    UINT32 mask = 0;
    UINT32 value;

    //else if (port <= 84)    /* 81 ~ 84 */
    if (port >= 81)             /* 81 ~ 84 */
    {
#ifndef _AUDIO_FPGA_TEST
        mask = 1 << (30 - (port - 81));
        value = CTOP_CTRL_M19Ax_READ (CTOP_FMS, 0x00);

        if (enable)
            value |= mask;
        else
            value &= (~mask);

        CTOP_CTRL_M19Ax_WRITE (CTOP_FMS, 0x00, value);
#endif
    }

    AUD_KDRV_PRINT ("AUDIO_CHIP_GPIO_DevSetPinMux\n");
    return RET_OK;
}

/**
 * Write a Audio HW Register.
 * @see
*/
SINT32 AUDIO_CHIP_WriteReg (LX_AUD_REG_ADDRESS_T addr, UINT32 data)
{
    SINT32 ret = RET_OK;

    //Write Register
    if (addr == LX_AUD_REG_DEBUG_PRINT_MASK)
    {
        AUD_Wr (aud_dbg_print_mask, data);
        AUD_WrFL (aud_dbg_print_mask);
    }
    else if (addr == LX_AUD_REG_INT0_CLR)
    {
        AUD_Wr (aud_int0_clr, data);
        AUD_WrFL (aud_int0_clr);
    }
    else if (addr == LX_AUD_REG_INT1_CLR)
    {
        AUD_Wr (aud_int1_clr, data);
        AUD_WrFL (aud_int1_clr);
    }
    else if (addr == LX_AUD_REG_DSP0_GSTC)
    {
        AUD_Wr (aud_dsp0_gstc, data);
        AUD_WrFL (aud_dsp0_gstc);
    }
    else if (addr == LX_AUD_REG_DSP1_GSTC)
    {
        AUD_Wr (aud_dsp1_gstc, data);
        AUD_WrFL (aud_dsp1_gstc);
    }
    else if (addr == LX_AUD_REG_DEBUG_DSP0_RESET)
    {
        AUD_Wr (aud_dbg_dsp0_reset, data);
        AUD_WrFL (aud_dbg_dsp0_reset);
    }
    else if (addr == LX_AUD_REG_DEBUG_DSP1_RESET)
    {
        AUD_Wr (aud_dbg_dsp1_reset, data);
        AUD_WrFL (aud_dbg_dsp1_reset);
    }
    else if (addr == LX_AUD_REG_GSTC_LOW)
    {
        AUD_Wr (aud_gstcc0lreg, data);
        AUD_WrFL (aud_gstcc0lreg);
    }
    else if (addr == LX_AUD_REG_LEVELMO_L)
    {
        AUD_Wr (aud_levelmo_l, data);
        AUD_WrFL (aud_levelmo_l);
    }
    else if (addr == LX_AUD_REG_LEVELMO_R)
    {
        AUD_Wr (aud_levelmo_r, data);
        AUD_WrFL (aud_levelmo_r);
    }
    else if (addr == LX_AUD_REG_AAD_BYPASS)
    {
        AUD_KDRV_DEBUG_TMP ("AUDIO_CHIP_WriteReg : SCART Not Supported!!!\n");
    }
    else if (addr == LX_AUD_REG_DSP0_IRQ)
    {
        AUD_Wr (aud_dirq0, data);
        AUD_WrFL (aud_dirq0);
    }
    else if (addr == LX_AUD_REG_DSP1_IRQ)
    {
        AUD_Wr (aud_dirq1, data);
        AUD_WrFL (aud_dirq1);
    }
    else if (addr == LX_AUD_REG_INT0_EN)
    {
        AUD_Wr (aud_int0_en, data);
        AUD_WrFL (aud_int0_en);
    }
    else if (addr == LX_AUD_REG_INT1_EN)
    {
        AUD_Wr (aud_int1_en, data);
        AUD_WrFL (aud_int1_en);
    }

    return ret;
}

/**
 * Read a Audio HW Register.
 * @see
*/
UINT32 AUDIO_CHIP_ReadReg (LX_AUD_REG_ADDRESS_T addr)
{
    UINT32 data = 0;

    //Read Register
    if (addr == LX_AUD_REG_DEBUG_PRINT_MASK)
    {
        AUD_RdFL (aud_dbg_print_mask);
        data = AUD_Rd (aud_dbg_print_mask);
    }
    else if (addr == LX_AUD_REG_INT0_CLR)
    {
        AUD_RdFL (aud_int0_clr);
        data = AUD_Rd (aud_int0_clr);
    }
    else if (addr == LX_AUD_REG_INT1_CLR)
    {
        AUD_RdFL (aud_int1_clr);
        data = AUD_Rd (aud_int1_clr);
    }
    else if (addr == LX_AUD_REG_DSP0_GSTC)
    {
        AUD_RdFL (aud_dsp0_gstc);
        data = AUD_Rd (aud_dsp0_gstc);
    }
    else if (addr == LX_AUD_REG_DSP1_GSTC)
    {
        AUD_RdFL (aud_dsp1_gstc);
        data = AUD_Rd (aud_dsp1_gstc);
    }
    else if (addr == LX_AUD_REG_DEBUG_DSP0_RESET)
    {
        AUD_RdFL (aud_dbg_dsp0_reset);
        data = AUD_Rd (aud_dbg_dsp0_reset);
    }
    else if (addr == LX_AUD_REG_DEBUG_DSP1_RESET)
    {
        AUD_RdFL (aud_dbg_dsp1_reset);
        data = AUD_Rd (aud_dbg_dsp1_reset);
    }
    else if (addr == LX_AUD_REG_PRESENTED_PTS0)
    {
        AUD_RdFL (aud_presented_pts_lip0);
        data = AUD_Rd (aud_presented_pts_lip0);
    }
    else if (addr == LX_AUD_REG_PRESENTED_PTS1)
    {
        AUD_RdFL (aud_presented_pts_lip1);
        data = AUD_Rd (aud_presented_pts_lip1);
    }
    else if (addr == LX_AUD_REG_PRESENTED_PTS2)
    {
        AUD_RdFL (aud_presented_pts_lip2);
        data = AUD_Rd (aud_presented_pts_lip2);
    }
    else if (addr == LX_AUD_REG_PRESENTED_PTS3)
    {
        AUD_RdFL (aud_presented_pts_lip3);
        data = AUD_Rd (aud_presented_pts_lip3);
    }
    else if (addr == LX_AUD_REG_GSTC_LOW)
    {
        AUD_RdFL (aud_gstcc0lreg);
        data = AUD_Rd (aud_gstcc0lreg);
    }
    else if (addr == LX_AUD_REG_LEVELMO_L)
    {
        AUD_RdFL (aud_levelmo_l);
        data = AUD_Rd (aud_levelmo_l);
    }
    else if (addr == LX_AUD_REG_LEVELMO_R)
    {
        AUD_RdFL (aud_levelmo_r);
        data = AUD_Rd (aud_levelmo_r);
    }
    else if (addr == LX_AUD_REG_AAD_BYPASS)
    {
        AUD_KDRV_DEBUG_TMP ("AUDIO_CHIP_ReadReg : SCART Not Supported!!!\n");
    }
    else if (addr == LX_AUD_REG_DSP0_IRQ)
    {
        AUD_RdFL (aud_dirq0);
        data = AUD_Rd (aud_dirq0);
    }
    else if (addr == LX_AUD_REG_DSP1_IRQ)
    {
        AUD_RdFL (aud_dirq1);
        data = AUD_Rd (aud_dirq1);
    }
    else if (addr == LX_AUD_REG_TPM_BUFSIZE)
    {
        AUD_RdFL (aud_tpm_bufsize);
        data = AUD_Rd (aud_tpm_bufsize);
    }
    else if (addr == LX_AUD_REG_TPA_BUFSIZE)
    {
        AUD_RdFL (aud_tpa_bufsize);
        data = AUD_Rd (aud_tpa_bufsize);
    }
    else if (addr == LX_AUD_REG_LIP0_STATE)
    {
        AUD_RdFL (aud_lip0_state);
        data = AUD_Rd (aud_lip0_state);
    }
    else if (addr == LX_AUD_REG_LIP1_STATE)
    {
        AUD_RdFL (aud_lip1_state);
        data = AUD_Rd (aud_lip1_state);
    }
    else if (addr == LX_AUD_REG_LIP2_STATE)
    {
        AUD_RdFL (aud_lip2_state);
        data = AUD_Rd (aud_lip2_state);
    }
    else if (addr == LX_AUD_REG_LIP3_STATE)
    {
        AUD_RdFL (aud_lip3_state);
        data = AUD_Rd (aud_lip3_state);
    }
    else if (addr == LX_AUD_REG_LIP10_STATE)
    {
        AUD_RdFL (aud_lip10_state);
        data = AUD_Rd (aud_lip10_state);
    }
    else if (addr == LX_AUD_REG_LIP11_STATE)
    {
        AUD_RdFL (aud_lip11_state);
        data = AUD_Rd (aud_lip11_state);
    }
    else if (addr == LX_AUD_REG_LIP12_STATE)
    {
        AUD_RdFL (aud_lip12_state);
        data = AUD_Rd (aud_lip12_state);
    }
    else if (addr == LX_AUD_REG_LIP13_STATE)
    {
        AUD_RdFL (aud_lip13_state);
        data = AUD_Rd (aud_lip13_state);
    }
    else if (addr == LX_AUD_REG_DSP_VER)
    {
        AUD_RdFL (aud_ver_dsp1);
        data = AUD_Rd (aud_ver_dsp1);
    }
    else if (addr == LX_AUD_REG_INPUTCTRL0_GAIN)
    {
        AUD_RdFL (aud_inputctrl0_ease_gain);
        data = AUD_Rd (aud_inputctrl0_ease_gain);
    }
    else if (addr == LX_AUD_REG_INPUTCTRL1_GAIN)
    {
        AUD_RdFL (aud_inputctrl1_ease_gain);
        data = AUD_Rd (aud_inputctrl1_ease_gain);
    }
    else if (addr == LX_AUD_REG_INPUTCTRL2_GAIN)
    {
        AUD_RdFL (aud_inputctrl2_ease_gain);
        data = AUD_Rd (aud_inputctrl2_ease_gain);
    }
    else if (addr == LX_AUD_REG_INPUTCTRL1_GAIN)
    {
        AUD_RdFL (aud_inputctrl3_ease_gain);
        data = AUD_Rd (aud_inputctrl3_ease_gain);
    }
    else if (addr == LX_AUD_REG_DSP0_MODULE)
    {
        AUD_RdFL (__rsvd_15[0]);
        data = AUD_Rd (__rsvd_15[0]);
    }
    else if (addr == LX_AUD_REG_DSP1_MODULE)
    {
        AUD_RdFL (__rsvd_15[1]);
        data = AUD_Rd (__rsvd_15[1]);
    }

    return data;
}

/**
 * Initialize Audio registers.
 * @see AUDIO_InitModule
*/
SINT32 AUDIO_CHIP_InitRegister (void)
{
    UINT64 start = 0, elapsed = 0;

    LX_AUD_REG_INFO_T regInfo;

    regInfo.mode = LX_AUD_REG_WRITE;
    regInfo.writedata = 0x0;

    //Get a current mili-second time
    start = jiffies;

    //Enable ARC Enable
    AUD_RdFL (aud_hdmi_arc_ctrl);
    AUD_Wr01 (aud_hdmi_arc_ctrl, hdmi_arc_sel, 0x1);
    AUD_WrFL (aud_hdmi_arc_ctrl);

    //Change SCART, HP Ouput Clock for 96Khz SPK output(2014.07.29)
    //Enable HP output bypass function for AUD reg.
    AUD_RdFL (aud_sct0bypasscmda);
    AUD_Wr01 (aud_sct0bypasscmda, sct0_bypass, 0x0);
    AUD_WrFL (aud_sct0bypasscmda);

    _gAddrMemShareBase = (UINT32) pstMemCfgAud->se_memory_base;

    //Set base address and size
    AUD_Wr (aud_mem_share_base, _gAddrMemShareBase);
    AUD_WrFL (aud_mem_share_base);

    //Set a DSP1 Share Memory Address
    g_AudKdrv.p_aud_mem_share_base = (void *) &g_pRealRegAud->aud_mem_share_base;

    // Basetime of Lipsync
    AUD_Wr (aud_dec0_cbt, 0xFFFFFFFF);  // Init DEC0 Clock Basetime
    AUD_WrFL (aud_dec0_cbt);
    AUD_Wr (aud_dec0_sbt, 0xFFFFFFFF);  // Init DEC0 Stream Basetime
    AUD_WrFL (aud_dec0_sbt);
    AUD_Wr (aud_dec1_cbt, 0xFFFFFFFF);  // Init DEC1 Clock Basetime
    AUD_WrFL (aud_dec1_cbt);
    AUD_Wr (aud_dec1_sbt, 0xFFFFFFFF);  // Init DEC1 Stream Basetime
    AUD_WrFL (aud_dec1_sbt);
    AUD_Wr (aud_basepts, 0xFFFFFFFF);   // Init MHEG Stream Basetime
    AUD_WrFL (aud_basepts);
    AUD_Wr (aud_basestc, 0xFFFFFFFF);   // Init MHEG Clock Basetime
    AUD_WrFL (aud_basestc);

    // Presented PTS at DEC0
    AUD_Wr (aud_presented_pts_lip0, 0xFFFFFFFF);        // Init Presented PTS at DEC0
    AUD_WrFL (aud_presented_pts_lip0);

    // Presented PTS at DEC1
    AUD_Wr (aud_presented_pts_lip1, 0xFFFFFFFF);        // Init Presented PTS at DEC1
    AUD_WrFL (aud_presented_pts_lip1);

    // TP Buffer size at DEC0
    AUD_Wr01 (aud_tpm_bufsize, max_size, 0x3A0);        // Init TP Buffer Max size at DEC0
    AUD_Wr01 (aud_tpm_bufsize, free_size, 0x380);       // Init TP Buffer Free size at DEC0
    AUD_WrFL (aud_tpm_bufsize);

    // TP Buffer size at DEC1
    AUD_Wr01 (aud_tpa_bufsize, max_size, 0x3A0);        // Init TP Buffer Max size at DEC1
    AUD_Wr01 (aud_tpa_bufsize, free_size, 0x380);       // Init TP Buffer Free size at DEC1
    AUD_WrFL (aud_tpa_bufsize);

    // Write a Main SOC Chip Version
    AUD_Wr (aud_ver_chip, lx_chip_rev ());      // Init Main SOC Chip Version
    //AUD_Wr(aud_ver_chip, 0x19A0); // Init Main SOC Chip Version
    AUD_WrFL (aud_ver_chip);

    //Get a elapsed mili-second time
    elapsed = (UINT32) jiffies_to_msecs (jiffies - start);

    AUD_KDRV_DEBUG_TMP ("ADEC_RegInit in %d ms.\n", (UINT32) elapsed);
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

        case LX_AUD_CTOP_REG_READ:
        {
#ifndef _AUDIO_FPGA_TEST
            if (pstRegInfo->addr <= sizeof (AUD_SYN_REG_M19_A0))
            {
                pstRegInfo->readdata = CTOP_CTRL_M19Ax_READ (AUD_SYN, pstRegInfo->addr);
            }

            AUD_KDRV_PRINT ("<<< CTOP_REG_READ  addr = 0x%2X, data = 0x%2X\n", pstRegInfo->addr,
                pstRegInfo->readdata);
#else
            ;
#endif
            break;
        }

        case LX_AUD_CTOP_REG_WRITE:
        {
#ifndef _AUDIO_FPGA_TEST
            if (pstRegInfo->addr <= sizeof (AUD_SYN_REG_M19_A0))
            {
                CTOP_CTRL_M19Ax_WRITE (AUD_SYN, pstRegInfo->addr, pstRegInfo->writedata);
            }

            AUD_KDRV_PRINT (">>> CTOP_REG_WRITE addr = 0x%2X, data = 0x%2X\n", pstRegInfo->addr,
                pstRegInfo->writedata);
#else
            ;
#endif
            break;
        }

        case LX_AUD_CTOP_REG_WRNRD:
        {
            if ((pstRegInfo->addr == 0x0014) && (pstRegInfo->writedata == 0x00010000))
            {
                aud_monitor_dsp = FALSE;
            }

            if ((pstRegInfo->addr == 0x0014) && (pstRegInfo->writedata == 0x00001100))
            {
                aud_monitor_dsp = TRUE;
            }

            AUD_KDRV_PRINT (">>> CTOP_REG_WRITE addr = 0x%2X, data = 0x%2X\n", pstRegInfo->addr,
                pstRegInfo->writedata);

#ifndef _AUDIO_FPGA_TEST
            if (pstRegInfo->addr <= sizeof (AUD_SYN_REG_M19_A0))
            {
                CTOP_CTRL_M19Ax_WRITE (AUD_SYN, pstRegInfo->addr, pstRegInfo->writedata);
                pstRegInfo->readdata = CTOP_CTRL_M19Ax_READ (AUD_SYN, pstRegInfo->addr);
            }

            AUD_KDRV_PRINT (">>> CTOP_REG_WRITE addr = 0x%2X, data = 0x%2X\n", pstRegInfo->addr,
                pstRegInfo->writedata);
            AUD_KDRV_PRINT ("<<< CTOP_REG_READ  addr = 0x%2X, data = 0x%2X\n", pstRegInfo->addr,
                pstRegInfo->readdata);
#else
            ;
#endif
            break;
        }

        case LX_AUD_CTOP_REG_GET_MAX_ADDR:
        {
#ifndef _AUDIO_FPGA_TEST
            //Add JTAG Address for sanity check.
            pstRegInfo->readdata = sizeof (AUD_SYN_REG_M19_A0) - 4 + 0x0014;

            AUD_KDRV_PRINT ("<<< LX_CTOP_REG_GET_MAX_ADDR    addr = 0x%2X\n", pstRegInfo->readdata);
#else
            ;
#endif
            break;
        }

        case LX_AUD_CTOP_REG_READ_ARRAY:
        case LX_AUD_CTOP_REG_READ_ALL:
            return RET_ERROR;
            break;


        case LX_AUD_ANALOG_REG_READ:
        case LX_AUD_ANALOG_REG_READ_ARRAY:
        {
#ifndef _AUDIO_FPGA_TEST
            M19A0_ANALOG_ReadRegister (pstRegInfo->addr, &pstRegInfo->readdata);
            AUD_KDRV_PRINT ("<<< ANALOG_REG_READ Addr = 0x%4X, data = 0x%08X\n", pstRegInfo->addr,
                pstRegInfo->readdata);
#else
            ;
#endif
            break;
        }

        case LX_AUD_ANALOG_REG_WRITE:
        {
#ifndef _AUDIO_FPGA_TEST
            M19A0_ANALOG_WriteRegister (pstRegInfo->addr, pstRegInfo->writedata);
            AUD_KDRV_PRINT ("<<< ANALOG_REG_WRITE Addr = 0x%04X, data = 0x%08X\n", pstRegInfo->addr,
                pstRegInfo->writedata);
#else
            ;
#endif
            break;
        }

        case LX_AUD_ANALOG_REG_WRNRD:
        {
#ifndef _AUDIO_FPGA_TEST
            M19A0_ANALOG_WriteRegister (pstRegInfo->addr, pstRegInfo->writedata);
            AUD_KDRV_PRINT ("<<< ANALOG_REG_WRITE Addr = 0x%04X, data = 0x%08X\n", pstRegInfo->addr,
                pstRegInfo->writedata);

            M19A0_ANALOG_ReadRegister (pstRegInfo->addr, &pstRegInfo->readdata);
            AUD_KDRV_PRINT ("<<< ANALOG_REG_READ  Addr = 0x%04X, data = 0x%08X\n", pstRegInfo->addr,
                pstRegInfo->readdata);
#else
            ;
#endif
            break;
        }

        default:
            return RET_ERROR;
    }

    return RET_OK;
}

/**
 * Get Memory Base Address.
 * @see
*/
UINT32 AUDIO_CHIP_GetMemBaseAddr (void)
{
    UINT32 addrMemBase = 0;

    addrMemBase = _gAddrMemShareBase;

    AUD_KDRV_PRINT ("%s : Memory Base Address(0x%0x)!!!\n", __F__, addrMemBase);

    return addrMemBase;
}
