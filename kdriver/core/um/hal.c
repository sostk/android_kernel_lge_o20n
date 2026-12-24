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
 *  version 0.1
 *  date        2012.05.03
 *  note        Additional information.
 *
 *  @addtogroup lg1150_audio
 *  @{
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/ioport.h>
#include <linux/rmap.h>
#include <linux/file.h>
#include <linux/syscalls.h>
#include <linux/fcntl.h>
#include <linux/mutex.h>

#include <asm/io.h>
#include <asm/uaccess.h>
#include "proc_util.h"
#include "debug_util.h"

#include "base_types.h"
#include "base_device.h"

#ifndef _AUDIO_FPGA_TEST
#include "lgbus_cfg.h"
#include "gpio_core.h"
#endif //#ifndef _AUDIO_FPGA_TEST

#include "os_util.h"
#include "base_drv.h"
#include "hma_alloc.h"

#include "audio_cfg.h"
#include "audio_drv.h"

#include "audio_buffer.h"
#include "audio_buffer_manager.h"
#include "hal.h"
#include "audio_imc_func.h"
#include "common/adec_common_version.h"

#include "decoder.h"
#include "renderer.h"
#include "master.h"
#include "encoder.h"
#include "capturer.h"
#include "aad_if.h"

#include "audio_kapi_master.h"

#ifdef CHIP_NAME_o18
#include "chip/o18/audio_reg_o18.h"

// http://clm.lge.com/issue/browse/SCDCR-1821
#define HAVE_GSTC_BUG
#endif

#ifdef CHIP_NAME_m19
#include "chip/m19/audio_reg_m19.h"

// http://clm.lge.com/issue/browse/SCDCR-1821
#define HAVE_GSTC_BUG
#endif

#ifdef CHIP_NAME_o20
#include "chip/o20/audio_reg_o20.h"

#define WOV_REG_BASE    0xf2203000
#define WOV_REG_SIZE    0x1000
#endif //#ifdef CHIP_NAME_o20

#ifdef CHIP_NAME_e60
#include "chip/e60/audio_reg_e60.h"

#define WOV_REG_BASE    0xf2203000
#define WOV_REG_SIZE    0x1000
#endif //#ifdef CHIP_NAME_e60

#include "hal_mixedIP.h"

#include "ipc_regs.h"
#include "proc.h"

#include "log.h"

logm_define (aud_hal, log_level_noti);
#define trace(fmt,args...)  logm_trace(aud_hal,fmt,##args)
#define debug(fmt,args...)  logm_debug(aud_hal,fmt,##args)
#define info(fmt,args...)   logm_info(aud_hal,fmt,##args)
#define noti(fmt,args...)   logm_noti(aud_hal,fmt,##args)
#define error(fmt,args...)  logm_error(aud_hal,fmt,##args)


//#define EVENT_DSP_HANG_UP
#define WAIT_MONOTOR_TASK_TIMEOUT   200 // Wait 200 ms for Monitor Task
#define DSP_AUTO_RECOVERY_COUNT     3   // 3 : 200 * 3 = 600 ms for ESD recovery, 2011.11.02 after reset, audio outputs 200ms.
                                                                                        //QE Spec. is 1 seconds.
//VDEC H/W Reg. Address for A/V lipsync basetime

static EXTERNAL_MODULE_INIT_FUNC _gExternalModuleInit;

/* define a audio reset semaphore */
static DEFINE_MUTEX (_gAudResetSemaphore);

UINT32 g_DuringReset = 0;

DECLARE_WAIT_QUEUE_HEAD (AudWaitDsp0Ready);
DECLARE_WAIT_QUEUE_HEAD (AudWaitDsp1Ready);

void *aud_rom_data[2];
int aud_rom_size[2];

//Audio Monitor Task status for checking DSP latch-up
static bool aud_monitor_dsp = TRUE;
module_param (aud_monitor_dsp, bool, 0644);

//ADEC KDRV Structure
LX_AUD_KDRV_T g_AudKdrv = {
    .EnableIMCDBG = FALSE,

    .bSuspended = FALSE,
};

EXPORT_SYMBOL (g_AudKdrv);

UINT32 gFwDebugMask = 0;

static SINT32 AUDIO_InitReg (void);

static void AUDIO_InitMemoryProtector (void);

#if defined(CHIP_NAME_o20)
#define AUD_REG_BASE                    0xc9a00000
#define ADEC_LIPSYNC_REG_MEMBASE        0xc9a011c0
#define VDEC_LIPSYNC_REG_MEMBASE        0xc9b008dc
#define HAVE_BC
#elif defined(CHIP_NAME_e60)
#define AUD_IPC_BASE                    0xf2202400
#define AUD_REG_BASE                    0xf2810000
#define ADEC_LIPSYNC_REG_MEMBASE        0xf28111c0
#define VDEC_LIPSYNC_REG_MEMBASE        0xc98008dc
#define HAVE_BC
#elif defined(CHIP_NAME_m19)
#define AUD_REG_BASE                    M19_AUD_BASE
#define ADEC_LIPSYNC_REG_MEMBASE        0xc9a011c0
#define VDEC_LIPSYNC_REG_MEMBASE        0xc9b008dc
#define HAVE_BC
#elif defined(CHIP_NAME_o18)
#define AUD_REG_BASE                    O18_AUD_BASE
#define AUD_REG_SIZE                    0x0600
#define ADEC_LIPSYNC_REG_MEMBASE        0xc98304c0
#define VDEC_LIPSYNC_REG_MEMBASE        0xc98008dc
#else
#error unknown chipset
#endif
#ifndef AUD_REG_SIZE
#define AUD_REG_SIZE                    0x4000
#endif

#define ADEC_LIPSYNC_REG_MEMSIZE        (0x24)
#define VDEC_LIPSYNC_REG_MEMSIZE        (0x24)

#ifdef HAVE_BC
#define TPIBC_DSPMODE                   0x060
#define TPIBC_SWRESET                   0x064
#define TPIBC_UIEN                      0x074
#define TPIBC_DATAFORMAT                0x084
#define TPMBC_SADDR                     0x090
#define TPABC_SADDR                     0x0b0

#define SAIBC_DSPMODE                   0x300
#define SAIBC_SWRESET                   0x304
#define SAIBC_UIEN                      0x314
#if defined(CHIP_NAME_e60)
#define SAIBC_DATAFORMAT                0x324
#else
#define SAIBC_DATAFORMAT                0x328
#endif
#define SAI0BC_SADDR                    0x330
#define SAI1BC_SADDR                    0x350
#define SAI2BC_SADDR                    0x370
#define SAI3BC_SADDR                    0x390
#define SAI4BC_SADDR                    0x3b0

#define AOCBC_DSPMODE                   0x900
#define AOCBC_SWRESET                   0x904
#define AOCBC_UIEN                      0x914
#if defined(CHIP_NAME_e60)
#define AOCBC_DATAFORMAT                0x924
#else
#define AOCBC_DATAFORMAT                0x928
#endif
#define MAINBC_SADDR                    0x930
#define SUBBC_SADDR                     0x950
#define SPDIFBC_SADDR                   0x970
#if defined(CHIP_NAME_e60)
#define MAINBC_CHNUM                    0x948
#define MAINBC_CHSET                    0x94c
#else
#define MAINBC_CHNUM                    0x9c8
#define MAINBC_CHSET                    0x9cc
#endif

#if !defined(CHIP_NAME_m19)
#define EXPANDED_EARC
#endif

#ifdef EXPANDED_EARC
#define EARCBC_I2S_SADDR                0xab0
#define EARCBC_IEC0_SADDR               0xb00
#define EARCBC_IEC1_SADDR               0xb20
#define EARCBC_IEC2_SADDR               0xb40
#define EARCBC_IEC3_SADDR               0xb60
#else
#define ARCBC_SADDR                     0x990
#define EARCBC_SADDR                    0x9B0
#endif
#endif

ADEC_LIPSYNC_REG_T *g_pADEC_LipsyncReg = NULL;  //ADEC H/W Reg. for Lip Sync Control with AVDEC H/W Reg.
VDEC_LIPSYNC_REG_T *g_pVDEC_LipsyncReg = NULL;  //VDEC H/W Reg. for Lip Sync Control with ADEC H/W Reg.

/* define AUDIO register */
volatile AUD_REG_T *g_pRealRegAud = NULL;
unsigned int aud_reg_size = AUD_REG_SIZE;
volatile unsigned int *aud_reg_ipc;
AUD_REG_T *g_pTempRegAud = NULL;

#ifdef HAVE_WOV

#include "wov_reg.h"

volatile uint32_t *wov_reg;


#define WOV_REG_NAME(name)              *(volatile uint32_t *)((void *)wov_reg + (WOVREG_##name))
#define WOV_OFFSET(offset)              *(volatile uint32_t *)((void *)wov_reg + offset)
#define WOV_REG_OFFSET(offset,value)    WOV_OFFSET(offset) = (value)
#define WOV_OFFSET(offset)    *(volatile uint32_t *)((void *)wov_reg + offset)
#define WOV_WR_NAME(name,value)         WOV_REG_NAME(name) = (value)
#define WOV_RD_NAME(name)               WOV_REG_NAME(name)
#define WOV_NAME(name)                  WOVREG_##name

//#define PRINT_WOV_REGISTER_WR
#ifdef PRINT_WOV_REGISTER_WR
static void _WOV_WriteReg (uint32_t offset, uint32_t val)
{
    printk ("%p + %4x (%p) = %08x\n", wov_reg, offset, &WOV_OFFSET (offset), WOV_OFFSET (offset));
    WOV_WriteReg (offset, val);
    printk ("%p + %4x (%p) = %08x\n", wov_reg, offset, &WOV_OFFSET (offset), WOV_OFFSET (offset));
}

#define WOV_WRITE_REG(name,val)     _WOV_WriteReg(WOV_NAME(name), val)
#else
#define WOV_WRITE_REG(name,val)     WOV_REG_NAME(name) = (val)
#endif

#endif

static const int offset_debugen[2] = {
    offsetof (AUD_REG_T, aud_debugen0),
#ifndef HAVE_WOV
    offsetof (AUD_REG_T, aud_debugen1),
#endif
};

static const int offset_prid[2] = {
    offsetof (AUD_REG_T, aud_dsp0prid),
#ifndef HAVE_WOV
    offsetof (AUD_REG_T, aud_dsp1prid),
#endif
};

static const int offset_runstall[2] = {
    offsetof (AUD_REG_T, aud_runstall0),
#ifndef HAVE_WOV
    offsetof (AUD_REG_T, aud_runstall1),
#endif
};

static const int offset_inten[2] = {
    offsetof (AUD_REG_T, aud_int0_en),
#ifndef HAVE_WOV
    offsetof (AUD_REG_T, aud_int1_en),
#endif
};

static const int ipcoffset_ver0[2] = {
    AUD_IPCOFFS_VER_DSP0,
    AUD_IPCOFFS_VER_DSP1,
};

static const int ipcoffset_ver1[2] = {
    AUD_IPCOFFS_VER_DSP0_COMMON,
    AUD_IPCOFFS_VER_DSP1_COMMON,
};

static const int offset_offset5[2] = {
    offsetof (AUD_REG_T, aud_dsp0offset5),
#ifndef HAVE_WOV
    offsetof (AUD_REG_T, aud_dsp1offset5),
#endif
};

static const int offset_offset6[2] = {
    offsetof (AUD_REG_T, aud_dsp0offset6),
#ifndef HAVE_WOV
    offsetof (AUD_REG_T, aud_dsp1offset6),
#endif
};

static const int offset_offset61[2] = {
    offsetof (AUD_REG_T, aud_dsp0offset61),
#ifndef HAVE_WOV
    offsetof (AUD_REG_T, aud_dsp1offset61),
#endif
};

static const int offset_offset8[2] = {
    offsetof (AUD_REG_T, aud_dsp0offset8),
#ifndef HAVE_WOV
    offsetof (AUD_REG_T, aud_dsp1offset8),
#endif
};

#define SWRESET_ARESETOUT               (1U<<0)
#define SWRESET_APBRESETOUT             (1U<<1)
#define SWRESET_AVERSETOUT              (1U<<2)

#define SWRESET_FS22RESETOUT            (1U<<3)
#define SWRESET_FS20RESETOUT            (1U<<4)
#define SWRESET_FS21RESETOUT            (1U<<5)
#define SWRESET_FS23RESETOUT            (1U<<6)
#define SWRESET_FS24RESETOUT            (1U<<7)
#define SWRESET_FS25RESETOUT            (1U<<8)
#define SWRESET_FS26RESETOUT            (1U<<9)

#define SWRESET_DSP0_OCDHALT            (1U<<10)
#define SWRESET_DSP1_OCDHALT            (1U<<11)
#define SWRESET_DSP0_BRESET             (1U<<12)
#if !defined(CHIP_NAME_e60)
#define SWRESET_DSP1_BRESET             (1U<<13)
#endif

#define SWRESET_AADRESETOUT             (1U<<14)
#define SWRESET_AADAPBRESETOUT          (1U<<15)
#define SWRESET_AADFERESETOUT           (1U<<16)

#define SWRESET_HMR0SPDIFRESETOUT       (1U<<17)
#define SWRESET_HMR1SPDIFRESETOUT       (1U<<18)
#define SWRESET_HMR2SPDIFRESETOUT       (1U<<19)
#define SWRESET_HMR3SPDIFRESETOUT       (1U<<20)

#define SWRESET_DSP0_DRESET             (1U<<21)
#if !defined(CHIP_NAME_e60)
#define SWRESET_DSP1_DRESET             (1U<<22)
#endif

#if defined(CHIP_NAME_o18)
#define SWRESET_AAD_TRESETOUT           (0)
#define SWRESET_AAD_I2S_RESETOUT        (0)
#else
#define SWRESET_AAD_TRESETOUT           (1U<<23)
#define SWRESET_AAD_I2S_RESETOUT        (1U<<24)
#endif

#if defined(CHIP_NAME_o20)
#define SWRESET_HMR4SPDIFRESETOUT       (1U<<25)
#endif

#if !defined(CHIP_NAME_e60)
#define SWRESET_HMR4SPDIFRESETOUT       (1U<<25)
#endif

//#define PRINT_REGISTER_WR
#ifdef PRINT_REGISTER_WR
static void _WR_OFFSET (const char *func, int line, unsigned int dspnum,
    unsigned int offset, const char *name, volatile uint32_t * reg, uint32_t val)
{
    printk ("%s.%d dsp%d %p+%4x(%p,%8s) = %08x\n", func, line, dspnum, g_pRealRegAud, offset, reg,
        name, val);
    *reg = val;
}

static void _WR_NAME (const char *func, int line,
    const char *name, volatile uint32_t * reg, uint32_t val)
{
    printk ("%s.%d      %p     (%p,%8s) = %08x\n", func, line, g_pRealRegAud, reg, name, val);
    *reg = val;
}
#endif

#define REG_OFFSET(num,name)        *(volatile unsigned int*)((void*)g_pRealRegAud + offset_##name[num])
#define REG_NAME(name)              *(volatile unsigned int*)(&g_pRealRegAud->aud_##name)
#define REG_NAME2(name)             *(volatile unsigned int*)((void*)g_pRealRegAud + (name))

#ifdef PRINT_REGISTER_WR
#define WR_OFFSET(num,name,val)         _WR_OFFSET(__func__,__LINE__,num,offset_##name[num],#name,&REG_OFFSET(num,name),val)
#define WR_NAME(name,val)               _WR_NAME(__func__,__LINE__,#name,&REG_NAME(name),val)
#define WR_NAME2(name,val)              _WR_NAME(__func__,__LINE__,#name,&REG_NAME2(name),val)
#else
#define WR_OFFSET(num,name,val)         REG_OFFSET(num,name) = val
#define WR_NAME(name,val)               REG_NAME(name) = val
#define WR_NAME2(name,val)              REG_NAME2(name) = val
#endif

#ifdef HAVE_GSTC_BUG
#define REG_ADDR_TE_GSTC        0xc9a12700
#define TE_GSTC_NUM             4
static uint32_t *te_reg_gstc;
#endif

static void reg_dump_control (void);

#ifdef _AUDIO_FPGA_TEST
static void reset_hw (bool set)
{
}
#else
static void reset_hw (bool set)
{
#if !defined(CHIP_NAME_o20)
#elif !defined(CHIP_NAME_e60)
    if (set)
    {
#if defined(CHIP_NAME_o18)
        CTOP_CTRL_O18A0_RdFL (CTRL_AUD, crg_aud01);
        CTOP_CTRL_O18A0_Wr01 (CTRL_AUD, crg_aud01, swrst_apb, 0x1);
        CTOP_CTRL_O18A0_WrFL (CTRL_AUD, crg_aud01);
#elif defined(CHIP_NAME_m19)
        CTOP_CTRL_M19Ax_RdFL (CTOP_GFX, ctop_gfx_r22);
        CTOP_CTRL_M19Ax_Wr01 (CTOP_GFX, ctop_gfx_r22, swrst_aud_d100, 0x1);
        CTOP_CTRL_M19Ax_WrFL (CTOP_GFX, ctop_gfx_r22);
#endif
    }
    else
    {
#if defined(CHIP_NAME_o18)
        CTOP_CTRL_O18A0_RdFL (CTRL_AUD, crg_aud01);
        CTOP_CTRL_O18A0_Wr01 (CTRL_AUD, crg_aud01, swrst_apb, 0x0);
        CTOP_CTRL_O18A0_WrFL (CTRL_AUD, crg_aud01);
#elif defined(CHIP_NAME_m19)
        CTOP_CTRL_M19Ax_RdFL (CTOP_GFX, ctop_gfx_r22);
        CTOP_CTRL_M19Ax_Wr01 (CTOP_GFX, ctop_gfx_r22, swrst_aud_d100, 0x0);
        CTOP_CTRL_M19Ax_WrFL (CTOP_GFX, ctop_gfx_r22);
#endif
    }

    udelay (5);
#endif
}
#endif

int AUDIO_HAL_ResetInitHW (void)
{
    uint32_t reg;
#ifdef HAVE_GSTC_BUG
    int i;
#endif

    info ("reset & init hardware.\n");
    reset_hw (TRUE);

#ifdef HAVE_GSTC_BUG
#ifndef _AUDIO_FPGA_TEST
    /* stop GSTC
     * GSTC should be stopped while audio APB reset
     * http://clm.lge.com/issue/browse/SCDCR-1821
     */
    debug ("stop GSTC. %d\n", TE_GSTC_NUM);
    for (i = 0; i < TE_GSTC_NUM; i++)
    {
        reg = te_reg_gstc[i * 0x20 / 4];
        reg &= ~(1U << 16);
        te_reg_gstc[i * 0x20 / 4] = reg;
    }
#endif
#else
    WR_NAME (gstccenable, 0x0);
#endif

    /* release reset aud */
    debug ("release audio reset\n");
    reset_hw (FALSE);

#define SWRESET_VAL     (0U \
                | SWRESET_ARESETOUT \
                | SWRESET_APBRESETOUT \
                | SWRESET_AVERSETOUT \
                | SWRESET_FS22RESETOUT \
                | SWRESET_FS20RESETOUT \
                | SWRESET_FS21RESETOUT \
                /*| SWRESET_FS23RESETOUT*/ \
                /*| SWRESET_FS24RESETOUT*/ \
                | SWRESET_FS25RESETOUT \
                /*| SWRESET_FS26RESETOUT*/ \
                /*| SWRESET_DSP0_OCDHALT*/ \
                /*| SWRESET_DSP1_OCDHALT*/ \
                /*| SWRESET_DSP0_BRESET*/ \
                /*| SWRESET_DSP1_BRESET*/ \
                | SWRESET_AADRESETOUT \
                | SWRESET_AADAPBRESETOUT \
                | SWRESET_AADFERESETOUT \
                | SWRESET_HMR0SPDIFRESETOUT \
                | SWRESET_HMR1SPDIFRESETOUT \
                | SWRESET_HMR2SPDIFRESETOUT \
                | SWRESET_HMR3SPDIFRESETOUT \
                /*| SWRESET_DSP0_DRESET*/ \
                /*| SWRESET_DSP1_DRESET*/ \
                | SWRESET_AAD_TRESETOUT \
                | SWRESET_AAD_I2S_RESETOUT \
                )
    /* release SWRESET */
    reg = REG_NAME (swreset);
    reg &= ~SWRESET_VAL;
    WR_NAME (swreset, reg);
    reg |= SWRESET_VAL;
    WR_NAME (swreset, reg);

#ifdef HAVE_GSTC_BUG
#ifndef _AUDIO_FPGA_TEST
    /* release GSTC */
    debug ("resume GSTC\n");
    for (i = 0; i < TE_GSTC_NUM; i++)
    {
        reg = te_reg_gstc[i * 0x20 / 4];
        reg |= 1U << 16;
        te_reg_gstc[i * 0x20 / 4] = reg;
    }
#endif
#else
    WR_NAME (gstccenable, 0xf);
#endif

    AUDIO_InitMemoryProtector ();

#ifndef _AUDIO_FPGA_TEST
    MIXED_IP_AUDIO_InitClockRegisters ();
    MIXED_IP_AUDIO_InitCodecRegisters ();
#endif

    info ("done.\n");

    return 0;
}

#ifdef CHIP_NAME_e60
static volatile uint32_t *micomgpio_reg;
#endif

int AUDIO_HAL_Initialize (void)
{
    info ("\n");

#ifdef CHIP_NAME_e60
    micomgpio_reg = ioremap (0xf3011400, 0x100);
    if (!micomgpio_reg)
        error ("ioremap() failed.\n");
#endif

#ifdef HAVE_WOV
    wov_reg = (volatile uint32_t *) ioremap (WOV_REG_BASE, WOV_REG_SIZE);
    if (!wov_reg)
    {
        error ("cannot map wov register.\n");
        return -EIO;
    }
#endif

#ifdef HAVE_GSTC_BUG
    te_reg_gstc = ioremap (REG_ADDR_TE_GSTC, 0x100);
    if (!te_reg_gstc)
        error ("cannot map TE GSTC register\n");
#endif

    //ioremap for HW register
    g_pRealRegAud = (volatile AUD_REG_T *) ioremap (AUD_REG_BASE, AUD_REG_SIZE);
    if (g_pRealRegAud == NULL)
    {
        error ("can't allocate for register\n");
        return -EIO;
    }

#ifdef CHIP_NAME_o20
    aud_reg_ipc = &g_pRealRegAud->_reserved_ipc[0];
#else
    aud_reg_ipc = ioremap (AUD_IPC_BASE, 0x400);
    if (!aud_reg_ipc)
    {
        error ("cannot ioremap(0x%x) ipc register\n", AUD_IPC_BASE);
        return -EIO;
    }
#endif

    //ioremap for HW register
    g_pTempRegAud = (AUD_REG_T *) kmalloc (sizeof (AUD_REG_T), GFP_KERNEL);
    if (g_pTempRegAud == NULL)
    {
        error ("can't allocate for register\n");
        return -EIO;
    }

    //ADEC's lipsync basetime register
    //Mapping virtual memory address for vdec lipsync reg
    //Check a chip revision
    g_pADEC_LipsyncReg =
        (ADEC_LIPSYNC_REG_T *) ioremap (ADEC_LIPSYNC_REG_MEMBASE, ADEC_LIPSYNC_REG_MEMSIZE);
    if (!g_pADEC_LipsyncReg)
    {
        error ("cannot ioremap\n");
        return -EINVAL;
    }

    //VDEC's lipsync basetime register
    //Mapping virtual memory address for vdec lipsync reg
    //Check a chip revision
    g_pVDEC_LipsyncReg =
        (VDEC_LIPSYNC_REG_T *) ioremap (VDEC_LIPSYNC_REG_MEMBASE, VDEC_LIPSYNC_REG_MEMSIZE);
    if (!g_pVDEC_LipsyncReg)
    {
        error ("cannot ioremap\n");
        return -EINVAL;
    }

#ifdef CHIP_NAME_e60
    //Initialize DTO
    AUD_Wr (dto0_add_value_pos, 0xfba);
    AUD_WrFL (dto0_add_value_pos);
    AUD_Wr (dto0_add_value_neg, 0xfbb);
    AUD_WrFL (dto0_add_value_neg);
    AUD_Wr (dto1_add_value_pos, 0xfba);
    AUD_WrFL (dto1_add_value_pos);
    AUD_Wr (dto1_add_value_neg, 0xfbb);
    AUD_WrFL (dto1_add_value_neg);

    AUD_Wr (dto_sync_update, 0x10001);
    AUD_WrFL (dto_sync_update);
    AUD_Wr (dto_sync_update, 0);
    AUD_WrFL (dto_sync_update);

    AUD_Wr (apll_fcw, 0x639D5E);
    AUD_WrFL (apll_fcw);

    AUD_Wr (earcpll_fcw, 0xCAAB8A);
    AUD_WrFL (earcpll_fcw);

#endif

    AUDIO_HAL_ResetInitHW ();
    info ("done.\n");

    return 0;
}

int AUDIO_HAL_Suspend (void)
{
#ifdef CHIP_NAME_e60
    uint32_t tmp;

    tmp = micomgpio_reg[0x7c / 4];
    tmp &= 0xf000ffff;
    tmp |= 0x01110000;
    micomgpio_reg[0x7c / 4] = tmp;
#endif

    return 0;
}

int AUDIO_HAL_Resume (void)
{
#ifdef CHIP_NAME_e60
    uint32_t tmp;

    tmp = micomgpio_reg[0x7c / 4];
    tmp &= 0xf000ffff;
    tmp |= 0x02220000;
    micomgpio_reg[0x7c / 4] = tmp;
#endif

    return 0;
}

static SINT32 AUDIO_EnableI2SOutput (void);

static int init_dsp (void)
{
    /* stall both dsp */
    WR_OFFSET (0, runstall, 1);
    WR_OFFSET (0, inten, 0);
#ifdef HAVE_WOV
    WOV_WRITE_REG (RUNSTALL, 1);
    WOV_WRITE_REG (CPU_INT_EN, 0);
    WOV_WRITE_REG (DSP_INT_EN, 0);
#else
    WR_OFFSET (1, runstall, 1);
    WR_OFFSET (1, inten, 0);
#endif

    if (AUDIO_LoadDSP1Codec () < 0)
    {
        error ("audio: dsp1 boot failed.\n");
        return -EIO;
    }

    if (AUDIO_LoadDSP0Codec () < 0)
    {
        error ("audio: dsp0 boot failed.\n");
        return -EIO;
    }

    return 0;
}

/**
 * Initializes the audio module.
 * Audio module shall be initialized itself with pre-defined configuration value.
 * Audio module includes audio codec, post-processing, SPDIF parts
 * @see AUDIO_Init
*/
int AUDIO_InitModule (void)
{
    volatile uint32_t gstc0, gstc1;

    //Enable a Speaker I2S Output.
    AUDIO_EnableI2SOutput ();

#ifndef _AUDIO_FPGA_TEST
    //Resets the Clock Source and Mixed IP Registers.
    MIXED_IP_AUDIO_SetClockSource (LX_AUD_SAMPLING_FREQ_48_KHZ, LX_AUD_CLOCK_GSTC0,
        LX_AUD_MASTER_SPDIF_ES);
#endif

    // Initialize register
    AUDIO_InitReg ();

    // Initialize IMC & IPC DBUG Module.
    AUDIO_IMC_Open ();

    // Initialize Buffer manager
    AUDIO_InitBufferManager ();

    //Write gFwDebugMask.
    AUDIO_WriteDebugMask (gFwDebugMask);

    gstc0 = g_pRealRegAud->aud_gstcc0lreg;

    if (init_dsp () < 0)
    {
        error ("failed to initialize dsp\n");
        return -EIO;
    }

    gstc1 = g_pRealRegAud->aud_gstcc0lreg;
    if (gstc0 == gstc1)
        error ("audio: GSTC not changes.. %08x, %08x\n", gstc0, gstc1);

#ifndef _AUDIO_FPGA_TEST
    //Start-up the CODEC IP for mute on.
    (void) MIXED_IP_AUDIO_StartCodec ();
#endif

    //init external module such as audfw
    if (_gExternalModuleInit)
        _gExternalModuleInit ();

    /* Update Internal Status Value */
    g_AudKdrv.bInitDone = TRUE;

    info ("Done!\n");
    return 0;
}


EXPORT_SYMBOL (AUDIO_RegisterExternalModuleInit);

void AUDIO_RegisterExternalModuleInit (EXTERNAL_MODULE_INIT_FUNC func)
{
    _gExternalModuleInit = func;
}

static SINT32 AUDIO_EnableI2SOutput (void)
{
    extern SINT32 AUDIO_CHIP_GPIO_DevSetPinMux (UINT32 port, BOOLEAN enable);
    SINT32 retVal = RET_OK;

//Enable I2S Ouput for D-AMP.(I2S output is disabled in Boot-Code.)
#ifndef _AUDIO_FPGA_TEST
#if defined(CHIP_NAME_o18)
    AUDIO_CHIP_GPIO_DevSetPinMux (81, 0);
    //AUDIO_CHIP_GPIO_DevSetPinMux(82, 0);       //Disable AUDCLK_OUT(GPIO82).
    //AUDIO_CHIP_GPIO_DevSetPinMux(83, 0);       //Disable DACCLFCH(GPIO83).
    AUDIO_CHIP_GPIO_DevSetPinMux (84, 0);
#elif defined(CHIP_NAME_m19)
    AUDIO_CHIP_GPIO_DevSetPinMux (81, 0);
    //AUDIO_CHIP_GPIO_DevSetPinMux(82, 0);       //Disable AUDCLK_OUT(GPIO82).
    AUDIO_CHIP_GPIO_DevSetPinMux (83, 0);
    AUDIO_CHIP_GPIO_DevSetPinMux (84, 0);
#elif defined(CHIP_NAME_o20)
    AUDIO_CHIP_GPIO_DevSetPinMux (81, 0);
    //AUDIO_CHIP_GPIO_DevSetPinMux(82, 0);       //Disable AUDCLK_OUT(GPIO82).
    //AUDIO_CHIP_GPIO_DevSetPinMux(83, 0);       //Disable DACCLFCH(GPIO83).
    AUDIO_CHIP_GPIO_DevSetPinMux (84, 0);
#elif defined(CHIP_NAME_e60)
    AUDIO_CHIP_GPIO_DevSetPinMux (81, 0);
    //AUDIO_CHIP_GPIO_DevSetPinMux(82, 0);       //Disable AUDCLK_OUT(GPIO82).
    //AUDIO_CHIP_GPIO_DevSetPinMux(83, 0);       //Disable DACCLFCH(GPIO83).
    AUDIO_CHIP_GPIO_DevSetPinMux (84, 0);
#else
#error unknown chip name
#endif
#endif //#ifndef _AUDIO_FPGA_TEST

    AUD_KDRV_DEBUG ("%s!!!\n", __F__);
    return retVal;
}

#if defined(CHIP_NAME_o18)
static SINT32 AUDIO_SetReset (UINT8 ui8ResetFlag)
{
    extern SINT32 AUDIO_CHIP_SetReset (UINT8 ui8ResetFlag);
    SINT32 retVal = RET_OK;

    retVal = AUDIO_CHIP_SetReset (ui8ResetFlag);

    AUD_KDRV_DEBUG ("%s : ui8ResetFlag(%d)!!!\n", __F__, ui8ResetFlag);
    return retVal;
}

static SINT32 AUDIO_ClearReset (UINT8 ui8ResetFlag)
{
    extern SINT32 AUDIO_CHIP_ClearReset (UINT8 ui8ResetFlag);
    SINT32 retVal = RET_OK;

    retVal = AUDIO_CHIP_ClearReset (ui8ResetFlag);

    AUD_KDRV_DEBUG ("%s : ui8ResetFlag(%d)!!!\n", __F__, ui8ResetFlag);
    return retVal;

}
#endif

/**
 *  Resets a AAD Module using H/W reset signal.
 *  This function resets a AAD module to clear previous setting.
 * @see
*/
SINT32 AUDIO_ResetAADModule (void)
{
#if defined(CHIP_NAME_o18)
    //Reset Low : AAD Module
    AUDIO_ClearReset (AUD_OPTION_AAD);

    //Reset High : AAD Module
    AUDIO_SetReset (AUD_OPTION_AAD);

    AUD_KDRV_DEBUG ("AUDIO_ResetAADModule\n");
#endif
    return RET_OK;
}

struct dsp_ready_param
{
    int dspnum;
    wait_queue_head_t wq;
    bool ready;
};

static int dsp_ready (void *_param, int _paramLen, void *_cbParam)
{
    struct dsp_ready_param *param = _cbParam;

    info ("dsp%d ready.\n", param->dspnum);

    param->ready = TRUE;
    wake_up (&param->wq);

    return 0;
}

static void reg_dump (unsigned int *addr, unsigned int size)
{
    int i;
    char buf[10 + 9 * 8], *b;

    b = buf;
    for (i = 0; i < size / 4;)
    {
        if (i % 8 == 0)
            b += sprintf (b, "%08x:", i * 4);
        b += sprintf (b, " %08x", addr[i]);
        i++;
        if (i % 8 == 0)
        {
            printk ("%s\n", buf);
            b = buf;
        }
    }
    if (i % 8 != 0)
        printk ("%s\n", buf);
}

static void reg_dump_control (void)
{
    reg_dump ((void *) &g_pRealRegAud->aud_int0_id, 0x100);
}

/* rom 은 초기 code relocation 용도로 쓰고 더이상 사용하지 않으므로 다음과 같이
 * ram 의 뒷 부분을 rom 으로 할당한다.
 *
 * |<------------ ram size ------------>|
 * |           <------ rom size ------->|
 * |                                    |
 * |<--------- hma allocation size ---->|
 */
static phys_addr_t hw_ram_paddr[2];
static const unsigned int hw_ram_size[2] = {
#ifdef CHIP_NAME_m19
    0x1a00000,
    0x0f00000,
#else
    0x1a00000,
    0x1100000,
#endif
};

static void *hw_rom_addr[2];
static const unsigned int hw_rom_size[2] = {
    0x700000,
    0x500000,
};

#define hw_rom_paddr(num)       (hw_ram_paddr[num] + hw_ram_size[num] - hw_rom_size[num])

static int map_rom (unsigned int dspnum)
{
    const char *name[] = { "dsp0", "dsp1", };

    if (hw_rom_addr[dspnum])
        return 0;

    hw_ram_paddr[dspnum] = hma_alloc_user ("audio_buffer", hw_ram_size[dspnum], 4096, name[dspnum]);
    if (!hw_ram_paddr[dspnum])
    {
        error ("no mem for dsp%d, size %d\n", dspnum, hw_ram_size[dspnum]);
        return -ENOMEM;
    }

    hw_rom_addr[dspnum] = hma_map (hw_rom_paddr (dspnum), hw_rom_size[dspnum]);

    return 0;
}

static int boot_dsp (unsigned int dspnum, const char *init_cmds, ...)
{
    const int mask_reset[2] = {
        SWRESET_DSP0_BRESET | SWRESET_DSP0_DRESET,
#if !defined(CHIP_NAME_e60)
        SWRESET_DSP1_BRESET | SWRESET_DSP1_DRESET,
#endif
    };
    const int mask_ocdhalt[2] = {
        SWRESET_DSP0_OCDHALT,
        SWRESET_DSP1_OCDHALT,
    };

    unsigned int tmp;

    if (dspnum >= ARRAY_SIZE (hw_rom_addr))
    {
        error ("dsp%d: wrong dspnum.\n", dspnum);
        return -EINVAL;
    }

    if (aud_rom_data[dspnum] == NULL)
    {
        error ("dsp%d: no fw.\n", dspnum);
        return -EINVAL;
    }

    if (aud_rom_size[dspnum] > hw_rom_size[dspnum])
    {
        error ("dsp%d: big fw size.(%d>%d)\n", dspnum, aud_rom_size[dspnum], hw_rom_size[dspnum]);
        return -EINVAL;
    }

    map_rom (dspnum);

    WR_OFFSET (dspnum, runstall, 1);
    WR_OFFSET (dspnum, inten, 0);

    tmp = REG_NAME (swreset);
    tmp &= ~mask_reset[dspnum];
    tmp |= mask_ocdhalt[dspnum];
    WR_NAME (swreset, tmp);

    AUD_IPCREG_OFFS (ipcoffset_ver0[dspnum]) = 0;
    AUD_IPCREG_OFFS (ipcoffset_ver1[dspnum]) = 0;
    WR_OFFSET (dspnum, debugen, 1);
    WR_OFFSET (dspnum, prid, dspnum);
    WR_OFFSET (dspnum, offset5, hw_rom_paddr (dspnum));
    WR_OFFSET (dspnum, offset6, hw_ram_paddr[dspnum]);
    WR_OFFSET (dspnum, offset61, pstMemCfgAud->se_memory_base);
    WR_OFFSET (dspnum, offset8, pstMemCfgAud->se_memory_base);

    AUDIO_WriteReg (LX_AUD_REG_DSP0_IRQ, 0x0);

    info ("dsp%d: copy fw. %p, size %d\n", dspnum, hw_rom_addr[dspnum], aud_rom_size[dspnum]);
    memcpy (hw_rom_addr[dspnum], aud_rom_data[dspnum], aud_rom_size[dspnum]);
    wmb ();

    /* register dsp ready event */
    {
        struct dsp_ready_param ready_param = { };
        unsigned int event_id;

        if (init_cmds)
        {
            va_list vargs;

            va_start (vargs, init_cmds);
            aud_call_funcsv (dspnum, init_cmds, vargs);
            va_end (vargs);
        }

        init_waitqueue_head (&ready_param.wq);
        ready_param.ready = FALSE;
        ready_param.dspnum = dspnum;
        event_id = AUDIO_IMC_RegisterEvent (NULL, &ready_param, dsp_ready,
            ADEC_MODULE_MAN_DSP0 + dspnum, ADEC_EVT_DSP_DN_DONE, IMC_ACTION_ONCE, 1);

        info ("dsp%d: reset dsp..\n", dspnum);
#if defined(CHIP_NAME_o20)
        // ???
        WR_NAME (swreset, 0x3FFFFFFF);
#endif
#if defined(CHIP_NAME_e60)
        // ???
        WR_NAME (swreset, 0xffffdfff);
#endif
        tmp = REG_NAME (swreset);
        tmp |= mask_reset[dspnum];
        WR_NAME (swreset, tmp);
        WR_OFFSET (dspnum, inten, 1);
        WR_OFFSET (dspnum, runstall, 0);

        /* wait dsp boot */
        wait_event_timeout (ready_param.wq, ready_param.ready, msecs_to_jiffies (3000));
        if (!ready_param.ready)
        {
            error ("dsp%d: audio boot failure.. event_id %d\n", dspnum, event_id);
            AUDIO_IMC_RemoveEvent (NULL, event_id);
            reg_dump_control ();
            return -EIO;
        }
    }

    noti ("dsp%d: ready\n", dspnum);
    return 0;
}

#ifdef HAVE_WOV
static int boot_dsp_wov (int dspnum, const char *init_cmds, ...)
{
    dspnum = 1;

    if (aud_rom_data[dspnum] == NULL)
    {
        error ("dsp%d: no fw.\n", dspnum);
        return -EINVAL;
    }

    if (aud_rom_size[dspnum] > hw_rom_size[dspnum])
    {
        error ("dsp%d: big fw size.(%d>%d)\n", dspnum, aud_rom_size[dspnum], hw_rom_size[dspnum]);
        return -EINVAL;
    }

    map_rom (dspnum);

    WOV_WRITE_REG (RUNSTALL, 1);
    WOV_WRITE_REG (CPU_INT_EN, 0);
    WOV_WRITE_REG (DSP_INT_EN, 0);

    WOV_WRITE_REG (DSP_DRESET, 0);
    WOV_WRITE_REG (DSP_BRESET, 0);
    WOV_WRITE_REG (OCDHALTONRESET, 1);

    WOV_WRITE_REG (PDEBUGENABLE, 1);
    WOV_WRITE_REG (PRID, 1);
    WOV_WRITE_REG (OFFSET5, hw_rom_paddr (dspnum));
    WOV_WRITE_REG (OFFSET6, hw_ram_paddr[dspnum]);
    WOV_WRITE_REG (OFFSET68, pstMemCfgAud->se_memory_base);
    WOV_WRITE_REG (OFFSET8, pstMemCfgAud->se_memory_base);

    info ("dsp%d: copy fw. %p, size %d\n", dspnum, hw_rom_addr[dspnum], aud_rom_size[dspnum]);
    memcpy (hw_rom_addr[dspnum], aud_rom_data[dspnum], aud_rom_size[dspnum]);
    wmb ();

    /* register dsp ready event */
    {
        struct dsp_ready_param ready_param = { };
        unsigned int event_id;

        if (init_cmds)
        {
            va_list vargs;

            va_start (vargs, init_cmds);
            aud_call_funcsv (dspnum, init_cmds, vargs);
            va_end (vargs);
        }

        init_waitqueue_head (&ready_param.wq);
        ready_param.ready = FALSE;
        ready_param.dspnum = dspnum;
        event_id = AUDIO_IMC_RegisterEvent (NULL, &ready_param, dsp_ready,
            ADEC_MODULE_MAN_DSP0 + dspnum, ADEC_EVT_DSP_DN_DONE, IMC_ACTION_ONCE, 1);

        info ("dsp%d: reset dsp..\n", dspnum);
        WOV_WRITE_REG (DSP_DRESET, 1);
        WOV_WRITE_REG (DSP_BRESET, 1);

        WOV_WRITE_REG (CPU_INT_EN, 1);
        WOV_WRITE_REG (DSP_INT_EN, 1);
        WOV_WRITE_REG (RUNSTALL, 0);

        /* wait dsp boot */
        wait_event_timeout (ready_param.wq, ready_param.ready, msecs_to_jiffies (3000));
        if (!ready_param.ready)
        {
            error ("dsp%d: audio boot failure.. event_id %d\n", dspnum, event_id);
            AUDIO_IMC_RemoveEvent (NULL, event_id);
            reg_dump_control ();
            return -EIO;
        }
    }

    noti ("dsp%d: ready\n", dspnum);
    return 0;
}
#endif

static char *aud_dsp0_init_cmds;
static char *aud_dsp1_init_cmds;
module_param (aud_dsp0_init_cmds, charp, 0644);
module_param (aud_dsp1_init_cmds, charp, 0644);

/**
 * Load a DSP1 codec firmware.
 * @see
*/
SINT32 AUDIO_LoadDSP1Codec (void)
{
    static phys_addr_t bc_base;
    const unsigned int bc_size =
#ifdef CHIP_NAME_o20
        0x6c000
#elif defined(CHIP_NAME_e60)
        0x6c000
#else
        0x6c000
#endif
        ;

    if (!bc_base)
    {

        bc_base = hma_alloc_user ("audio_buffer", bc_size, 256, "bc");
        info ("bc base %pap, size 0x%x\n", &bc_base, bc_size);
    }

    return
#ifdef HAVE_WOV
        boot_dsp_wov
#else
        boot_dsp
#endif
        (1, "%s", aud_dsp1_init_cmds ? aud_dsp1_init_cmds : "");
}

/* returns
 *  0 : boot success
 * <0 : boot failed
 */
int AUDIO_LoadDSP0Codec (void)
{
    return boot_dsp (0, "%s", aud_dsp0_init_cmds ? aud_dsp0_init_cmds : "");
}

/**
 * Read debug mask for debug
 * @see
*/
UINT32 AUDIO_ReadDebugMask (void)
{
    UINT32 mask = 0;

    /* Read a audio debug mask reg. */
    mask = AUD_IPCREG (DBG_PRINT_MASK);

    return mask;
}

/**
 * Write debug mask for debug
 * @see
*/
void AUDIO_WriteDebugMask (unsigned int mask)
{
    /* Write a audio debug mask reg. */
    AUD_IPCREG (DBG_PRINT_MASK) = mask;

    /* Copy gFwDebugMask value. */
    gFwDebugMask = mask;

    return;
}

void AUDIO_RestartLock (const char *func, int line)
{
    info ("try lock (%s:%d)\n", func, line);
    mutex_lock (&_gAudResetSemaphore);
    info ("locked (%s:%d)\n", func, line);
}

void AUDIO_RestartUnlock (const char *func, int line)
{
    info ("unlocked (%s:%d)\n", func, line);
    mutex_unlock (&_gAudResetSemaphore);
}

extern void AUDIO_IMC_SyncWakeupAll (void);
void AUDIO_Restart (void)
{
    g_DuringReset = 1;

    //Lock a AUDIO Reset Semaphore
    //mutex_lock (&_gAudResetSemaphore);
    AUDIO_RestartLock (__func__, __LINE__);

    KDRV_AUDIO_ResetCapturer ();
    KDRV_AUDIO_ResetEncoder ();
    KDRV_AUDIO_ResetDisconnectMaster ();
    KDRV_AUDIO_ResetRenderer ();
    KDRV_AUDIO_ResetDecoder ();
    (void) KDRV_AUDIO_ResetAad ();

    KDRV_AUDIO_ResetMaster ();

    //Stall a DSP
    (void) AUDIO_StallDspToReset ();

    //Buffer Manager Finalize
    AUDIO_FinalizeBufferManager ();

    //IMC Finalize
    AUDIO_IMC_Close ();

    //IMC Re-Init
    AUDIO_IMC_Open ();

    //Buffer Manager Re-Init
    AUDIO_InitBufferManager ();

    //Write gFwDebugMask.
    (void) AUDIO_WriteDebugMask (gFwDebugMask);

    //Download dsp codec
    if (init_dsp () < 0)
        error ("failed to initialize dsp\n");

    KDRV_AUDIO_ResetMasterParam ();
    (void) KDRV_AUDIO_ResetAadParam ();
    KDRV_AUDIO_ResetDecoderParam ();
    KDRV_AUDIO_ResetRendererParam ();
    KDRV_AUDIO_ResetConnectMaster ();
    KDRV_AUDIO_ResetEncoderParam ();
    KDRV_AUDIO_ResetCapturerParam ();

    KDRV_AUDIO_RestartMaster ();
    (void) KDRV_AUDIO_RestartAad ();

    KDRV_AUDIO_RestartDecoder ();
    KDRV_AUDIO_RestartRenderer ();
    KDRV_AUDIO_RestartEncoder ();
    KDRV_AUDIO_RestartCapturer ();

    //Unlock a AUDIO Reset Semaphore
    //mutex_unlock (&_gAudResetSemaphore);
    AUDIO_RestartUnlock (__func__, __LINE__);

    g_DuringReset = 0;

    //Set a audio GET event type for next event.
    AUDIO_RM_BroadcastEvent (LX_AUD_EVENT_DSP_RESET);

    return;
}

static unsigned int read_debugpc (int dspnum)
{
    uint32_t debugpc = 0;

    if (dspnum == 0)
        debugpc = REG_NAME (debugpc0);
    else if (dspnum == 1)
    {
#ifdef HAVE_WOV
        debugpc = WOV_RD_NAME (PDEBUGPC);
#else
        debugpc = REG_NAME (debugpc1);
#endif
    }

    return debugpc;
}

static bool aud_bt_on_stalled_heartbeat;
module_param (aud_bt_on_stalled_heartbeat, bool, 0644);

static int aud_dsp_reset_count;
module_param (aud_dsp_reset_count, int, 0444);

static int check_heartbeat (void)
{
    static struct
    {
        uint32_t hb;
        uint32_t pre_hb;

        unsigned int same_cnt;
    } dsp_hb_status[2];
    static const unsigned int ipcoffs_hb_cnt[2] = {
        AUD_IPCOFFS_DSP0_GSTC,
        AUD_IPCOFFS_DSP1_GSTC,
    };
    static const unsigned int ipcoffs_reset_count[2] = {
        AUD_IPCOFFS_DBG_DSP0_RESET,
        AUD_IPCOFFS_DBG_DSP1_RESET,
    };
    static const unsigned int ipcoffs_runmod[2] = {
        AUD_IPCOFFS_DSP0_RUNMOD,
        AUD_IPCOFFS_DSP1_RUNMOD,
    };

    int i;
    bool reset_required;

    if (g_DuringReset)
    {
        info ("DuringReset: abort to check heartbeat\n");
        return 0;
    }

    /* check dsp heartbeat */
    reset_required = FALSE;
    for (i = 0; i < 2; i++)
    {
        dsp_hb_status[i].hb = AUD_IPCREG_OFFS (ipcoffs_hb_cnt[i]);
        trace ("hb count %08x, %08x\n", dsp_hb_status[i].hb, dsp_hb_status[i].pre_hb);

        if (dsp_hb_status[i].hb == dsp_hb_status[i].pre_hb)
        {
            uint32_t runmod;
            uint32_t debugpc;

            runmod = AUD_IPCREG_OFFS (ipcoffs_runmod[i]);
            debugpc = read_debugpc (i);

            noti ("dsp%d heartbeat count not changed. %08x, runmod 0x%x(%s), debugpc 0x%08x\n", i,
                dsp_hb_status[i].hb, runmod, ModuleList_GetModuleName (runmod), debugpc);

            dsp_hb_status[i].same_cnt++;
            if (dsp_hb_status[i].same_cnt < DSP_AUTO_RECOVERY_COUNT)
            {
                if (aud_bt_on_stalled_heartbeat)
                    aud_send_irq_cmd (i, 3);
            }
            else
            {
                uint32_t reg_reset_count;

                reg_reset_count = AUD_IPCREG_OFFS (ipcoffs_reset_count[i]);
                AUD_IPCREG_OFFS (ipcoffs_reset_count[i]) = reg_reset_count + 1;

                if (aud_bt_on_stalled_heartbeat)
                    aud_send_irq_cmd (i, 0);

                error ("reset... dsp%d\n", i);
                reset_required = TRUE;
            }
        }
        else
            dsp_hb_status[i].same_cnt = 0;

        dsp_hb_status[i].pre_hb = dsp_hb_status[i].hb;
    }

    if (reset_required)
    {
        error ("Reset Audio(count = %d)\n", aud_dsp_reset_count);
        aud_dsp_reset_count++;

#ifdef EVENT_DSP_HANG_UP
        //Notify DSP Hang-Up Event.
        AUDIO_NotifyEvent_ (LX_AUD_DEV_MAS0, LX_AUD_EVENT_DSP_HANG_UP);
#else
        //Restart audio decoder and renderer after DSP H/W Reset
        AUDIO_Restart ();
#endif

        for (i = 0; i < 2; i++)
            dsp_hb_status[i].same_cnt = 0;
    }

    return 0;
}

SINT32 AUDIO_MonitorTask (void *pParam)
{
    info ("Audio Monitor Task is created\n");

    while (!kthread_should_stop ())
    {
        msleep (WAIT_MONOTOR_TASK_TIMEOUT);
        if (g_AudKdrv.bSuspended != FALSE)
            continue;

        //Check Audio Notification Status.
        KDRV_AUDIO_RedemandDecodedNotiRenderer ();
        KDRV_AUDIO_RedemandDecodedNotiEncoder ();

        if (aud_monitor_dsp)
            check_heartbeat ();
    }

    info ("Audio Monitor Task - exit!\n");

    return 0;
}

void WOV_WriteReg (uint32_t offset, uint32_t val)
{
#ifdef HAVE_WOV
    WOV_REG_OFFSET (offset, val);
#else
    error ("register access of wov, 0x%x = 0x%x\n", offset, val);
#endif
}

const static struct ipc_reg_offs
{
    enum LX_AUD_REG_ADDRESS number;
    int offset;

#define IPC_REG_FLAG_RO         (1<<0)
    uint32_t flags;
} ipc_reg_offsets[] =
{
    /* *INDENT-OFF* */
    { LX_AUD_REG_DEBUG_PRINT_MASK,      AUD_IPCOFFS_DBG_PRINT_MASK, },
    { LX_AUD_REG_DSP0_GSTC,             AUD_IPCOFFS_DSP0_GSTC, },
    { LX_AUD_REG_DSP1_GSTC,             AUD_IPCOFFS_DSP1_GSTC, },
    { LX_AUD_REG_DEBUG_DSP0_RESET,      AUD_IPCOFFS_DBG_DSP0_RESET, },
    { LX_AUD_REG_DEBUG_DSP1_RESET,      AUD_IPCOFFS_DBG_DSP1_RESET, },
    { LX_AUD_REG_LEVELMO_L,             AUD_IPCOFFS_LEVELMO_L, },
    { LX_AUD_REG_LEVELMO_R,             AUD_IPCOFFS_LEVELMO_R, },

    { LX_AUD_REG_PRESENTED_PTS0,        AUD_IPCOFFS_PRESENTED_PTS_LIP0,         IPC_REG_FLAG_RO, },
    { LX_AUD_REG_PRESENTED_PTS1,        AUD_IPCOFFS_PRESENTED_PTS_LIP1,         IPC_REG_FLAG_RO, },
    { LX_AUD_REG_PRESENTED_PTS2,        AUD_IPCOFFS_PRESENTED_PTS_LIP2,         IPC_REG_FLAG_RO, },
    { LX_AUD_REG_PRESENTED_PTS3,        AUD_IPCOFFS_PRESENTED_PTS_LIP3,         IPC_REG_FLAG_RO, },
    { LX_AUD_REG_TPM_BUFSIZE,           AUD_IPCOFFS_TPM_BUFSIZE,                IPC_REG_FLAG_RO, },
    { LX_AUD_REG_TPA_BUFSIZE,           AUD_IPCOFFS_TPA_BUFSIZE,                IPC_REG_FLAG_RO, },
    { LX_AUD_REG_LIP0_STATE,            AUD_IPCOFFS_LIP0_STATE,                 IPC_REG_FLAG_RO, },
    { LX_AUD_REG_LIP1_STATE,            AUD_IPCOFFS_LIP1_STATE,                 IPC_REG_FLAG_RO, },
    { LX_AUD_REG_LIP2_STATE,            AUD_IPCOFFS_LIP2_STATE,                 IPC_REG_FLAG_RO, },
    { LX_AUD_REG_LIP3_STATE,            AUD_IPCOFFS_LIP3_STATE,                 IPC_REG_FLAG_RO, },
    { LX_AUD_REG_LIP10_STATE,           AUD_IPCOFFS_LIP10_STATE,                IPC_REG_FLAG_RO, },
    { LX_AUD_REG_LIP11_STATE,           AUD_IPCOFFS_LIP11_STATE,                IPC_REG_FLAG_RO, },
    { LX_AUD_REG_LIP12_STATE,           AUD_IPCOFFS_LIP12_STATE,                IPC_REG_FLAG_RO, },
    { LX_AUD_REG_LIP13_STATE,           AUD_IPCOFFS_LIP13_STATE,                IPC_REG_FLAG_RO, },
    { LX_AUD_REG_DSP_VER,               AUD_IPCOFFS_VER_DSP1,                   IPC_REG_FLAG_RO, },
    { LX_AUD_REG_INPUTCTRL0_GAIN,       AUD_IPCOFFS_INPUTCTRL0_EASE_GAIN,       IPC_REG_FLAG_RO, },
    { LX_AUD_REG_INPUTCTRL1_GAIN,       AUD_IPCOFFS_INPUTCTRL1_EASE_GAIN,       IPC_REG_FLAG_RO, },
    { LX_AUD_REG_INPUTCTRL2_GAIN,       AUD_IPCOFFS_INPUTCTRL2_EASE_GAIN,       IPC_REG_FLAG_RO, },
    { LX_AUD_REG_INPUTCTRL1_GAIN,       AUD_IPCOFFS_INPUTCTRL3_EASE_GAIN,       IPC_REG_FLAG_RO, },
    { LX_AUD_REG_DSP0_MODULE,           AUD_IPCOFFS_DSP0_RUNMOD,                IPC_REG_FLAG_RO, },
    { LX_AUD_REG_DSP1_MODULE,           AUD_IPCOFFS_DSP1_RUNMOD,                IPC_REG_FLAG_RO, },
    /* *INDENT-ON* */
};

/**
 * Write a Audio HW Register.
 * @see
*/
SINT32 AUDIO_WriteReg (enum LX_AUD_REG_ADDRESS addr, UINT32 data)
{
    if (addr == LX_AUD_REG_INT0_CLR)
    {
        AUD_Wr (aud_int0_clr, data);
        AUD_WrFL (aud_int0_clr);
    }
    else if (addr == LX_AUD_REG_INT1_CLR)
    {
#ifdef HAVE_WOV
        WOV_WR_NAME (CPU_INT, data);
#else
        AUD_Wr (aud_int1_clr, data);
        AUD_WrFL (aud_int1_clr);
#endif
    }
    else if (addr == LX_AUD_REG_GSTC_LOW)
    {
        AUD_Wr (aud_gstcc0lreg, data);
        AUD_WrFL (aud_gstcc0lreg);
    }
    else if (addr == LX_AUD_REG_DSP0_IRQ)
    {
        AUD_Wr (aud_dirq0, data);
        AUD_WrFL (aud_dirq0);
    }
    else if (addr == LX_AUD_REG_DSP1_IRQ)
    {
#ifdef HAVE_WOV
        WOV_WR_NAME (DSP_INT, data);
#else
        AUD_Wr (aud_dirq1, data);
        AUD_WrFL (aud_dirq1);
#endif
    }
    else if (addr == LX_AUD_REG_INT0_EN)
    {
        AUD_Wr (aud_int0_en, data);
        AUD_WrFL (aud_int0_en);
    }
    else if (addr == LX_AUD_REG_INT1_EN)
    {
#ifdef HAVE_WOV
        WOV_WR_NAME (CPU_INT_EN, data);
#else
        AUD_Wr (aud_int1_en, data);
        AUD_WrFL (aud_int1_en);
#endif
    }
    else
    {
        int i;

        for (i = 0; i < ARRAY_SIZE (ipc_reg_offsets); i++)
        {
            if (!(ipc_reg_offsets[i].flags & IPC_REG_FLAG_RO) && ipc_reg_offsets[i].number == addr)
            {
                AUD_IPCREG_OFFS (ipc_reg_offsets[i].offset) = data;
                return 0;
            }
        }
    }

    return 0;
}

/**
 * Read a Audio HW Register.
 * @see
*/
UINT32 AUDIO_ReadReg (LX_AUD_REG_ADDRESS_T addr)
{
    UINT32 data = 0;

    //Read Register
    if (addr == LX_AUD_REG_INT0_CLR)
    {
        AUD_RdFL (aud_int0_clr);
        data = AUD_Rd (aud_int0_clr);
    }
    else if (addr == LX_AUD_REG_INT1_CLR)
    {
#ifdef HAVE_WOV
        data = WOV_RD_NAME (CPU_INT);
#else
        AUD_RdFL (aud_int1_clr);
        data = AUD_Rd (aud_int1_clr);
#endif
    }
    else if (addr == LX_AUD_REG_GSTC_LOW)
    {
        AUD_RdFL (aud_gstcc0lreg);
        data = AUD_Rd (aud_gstcc0lreg);
    }
    else if (addr == LX_AUD_REG_DSP0_IRQ)
    {
        AUD_RdFL (aud_dirq0);
        data = AUD_Rd (aud_dirq0);
    }
    else if (addr == LX_AUD_REG_DSP1_IRQ)
    {
#ifdef HAVE_WOV
        data = WOV_RD_NAME (DSP_INT);
#else
        AUD_RdFL (aud_dirq1);
        data = AUD_Rd (aud_dirq1);
#endif
    }
    else
    {
        int i;

        for (i = 0; i < ARRAY_SIZE (ipc_reg_offsets); i++)
        {
            if (ipc_reg_offsets[i].number == addr)
            {
                data = AUD_IPCREG_OFFS (ipc_reg_offsets[i].offset);
                break;
            }
        }
    }

    return data;
}

/**
 * Read write to registers.
 * This function is used for verification.
 * @see
*/
SINT32 AUDIO_ReadAndWriteReg (LX_AUD_REG_INFO_T * pstRegInfo)
{
    extern SINT32 AUDIO_CHIP_ReadAndWriteReg (LX_AUD_REG_INFO_T * pstRegInfo);
    SINT32 retVal = RET_OK;

    retVal = AUDIO_CHIP_ReadAndWriteReg (pstRegInfo);

    AUD_KDRV_PRINT ("%s is called!!!\n", __F__);
    return retVal;
}

static int init_bc_size_regs (void)
{
#ifdef HAVE_BC
    static struct bc_setting
    {
        const char *name;
        uint32_t reg_offs;
        int size;
        int ul;

        uint32_t paddr;
    } bc_settings[] =
    {
        /* *INDENT-OFF* */
        { "bc-aadi0", AUD_IPCOFFS_IPC_AADI0BC_BASE,     0x1F800,           0x0900,},
        { "bc-aadi1", AUD_IPCOFFS_IPC_AADI1BC_BASE,     0x1F800,           0x0900,},
        { "bc-aadi2", AUD_IPCOFFS_IPC_AADI1NBC_BASE,    0x9F40,            0x02D8,},
        { "bc-aadi3", AUD_IPCOFFS_IPC_AADI2BC_BASE,     0x1F800,           0x0900,},
        /* *INDENT-ON* */
    };
    int i;

    for (i = 0; i < ARRAY_SIZE (bc_settings); i++)
    {
        struct bc_setting *s = bc_settings + i;

        if (!s->paddr)
        {
            s->paddr = hma_alloc_user ("audio_buffer", s->size, 256, s->name);
            if (!s->paddr)
            {
                error ("cannot allocate \"%s\". size %d\n", s->name, s->size);
                continue;
            }
        }

        AUD_IPCREG_OFFS (s->reg_offs + 0x0) = s->paddr;
        AUD_IPCREG_OFFS (s->reg_offs + 0x4) = s->size;
        AUD_IPCREG_OFFS (s->reg_offs + 0x8) = 0;
        AUD_IPCREG_OFFS (s->reg_offs + 0xc) = s->ul;
    }
#endif

    return 0;
}

#ifdef HAVE_BC
struct bc_conf
{
    const char *name;
    int reg_bit_offs;           // bit offset in _DSPMODE, _SWRESET, _UIEN
    int reg_datafmt_offs;
    unsigned int regoff_base;   // base of _START, _END, _HW_UPDATE, _SW_UPDATE address
    unsigned int regoff_dspmode;
    unsigned int regoff_swreset;
    unsigned int regoff_uien;
    unsigned int regoff_datafmt;
    unsigned int datafmt_mask;
    unsigned int datafmt;
    unsigned int size;
    unsigned int unit_size;
    unsigned int flags;
    phys_addr_t bc_base;
};

static struct bc_conf bc_confs_dsp0[] = {
    /* *INDENT-OFF* */
    // name          reg_bit_offs
    //                   reg_datafmt_offs
    //                       regoff_base                                                                    datafmt_mask
    //                                                                                                         datafmt
    //                                                                                                            size  unit_size
    //                                                                                                                        flags
    // dsp0
    { "bc_tp0",      0,  0,  TPMBC_SADDR,       TPIBC_DSPMODE, TPIBC_SWRESET, TPIBC_UIEN, TPIBC_DATAFORMAT, 1, 0, 8192,  256, 0, },
    { "bc_tp1",      4,  4,  TPABC_SADDR,       TPIBC_DSPMODE, TPIBC_SWRESET, TPIBC_UIEN, TPIBC_DATAFORMAT, 1, 0, 8192,  256, 0, },
    { "bc_sai0",     0,  0,  SAI0BC_SADDR,      SAIBC_DSPMODE, SAIBC_SWRESET, SAIBC_UIEN, SAIBC_DATAFORMAT, 7, 3,65536, 1024, 0, },
    { "bc_sai1",     4,  4,  SAI1BC_SADDR,      SAIBC_DSPMODE, SAIBC_SWRESET, SAIBC_UIEN, SAIBC_DATAFORMAT, 7, 3,65536, 1024, 0, },
//  { "bc_sai2",     8,  8,  SAI2BC_SADDR,      SAIBC_DSPMODE, SAIBC_SWRESET, SAIBC_UIEN, SAIBC_DATAFORMAT, 7, 3,  512,  256, 0, },
    { "bc_sai3",     12, 12, SAI3BC_SADDR,      SAIBC_DSPMODE, SAIBC_SWRESET, SAIBC_UIEN, SAIBC_DATAFORMAT, 7, 3,  512,  256, 0, },
//  { "bc_sai4",     16, 16, SAI4BC_SADDR,      SAIBC_DSPMODE, SAIBC_SWRESET, SAIBC_UIEN, SAIBC_DATAFORMAT, 7, 3,  512,  256, 0, },
    /* *INDENT-ON* */
};

static struct bc_conf bc_confs_dsp1[] = {
    /* *INDENT-OFF* */
    { "bc_spk",      0,  0,  MAINBC_SADDR,      AOCBC_DSPMODE, AOCBC_SWRESET, AOCBC_UIEN, AOCBC_DATAFORMAT, 7, 3, 1024,  512, 0, },
    { "bc_hp",       4,  4,  SUBBC_SADDR,       AOCBC_DSPMODE, AOCBC_SWRESET, AOCBC_UIEN, AOCBC_DATAFORMAT, 7, 3,  512,  256, 0, },
    { "bc_spdif",    8,  8,  SPDIFBC_SADDR,     AOCBC_DSPMODE, AOCBC_SWRESET, AOCBC_UIEN, AOCBC_DATAFORMAT, 7, 3,  512,  256, 0, },
#ifdef EXPANDED_EARC
    { "bc_earc_s0",  20, 20, EARCBC_IEC0_SADDR, AOCBC_DSPMODE, AOCBC_SWRESET, AOCBC_UIEN, AOCBC_DATAFORMAT, 7, 3, 2048, 1024, 0, },
    { "bc_earc_s1",  21, 23, EARCBC_IEC1_SADDR, AOCBC_DSPMODE, AOCBC_SWRESET, AOCBC_UIEN, AOCBC_DATAFORMAT, 7, 3, 2048, 1024, 0, },
    { "bc_earc_s2",  22, 26, EARCBC_IEC2_SADDR, AOCBC_DSPMODE, AOCBC_SWRESET, AOCBC_UIEN, AOCBC_DATAFORMAT, 7, 3, 2048, 1024, 0, },
    { "bc_earc_s3",  23, 29, EARCBC_IEC3_SADDR, AOCBC_DSPMODE, AOCBC_SWRESET, AOCBC_UIEN, AOCBC_DATAFORMAT, 7, 3, 2048, 1024, 0, },
    { "bc_earc_i2s", 16, 16, EARCBC_I2S_SADDR,  AOCBC_DSPMODE, AOCBC_SWRESET, AOCBC_UIEN, AOCBC_DATAFORMAT, 7, 3, 2048, 1024, 0, },
#else
    { "bc_arc",      12, 12, ARCBC_SADDR,       AOCBC_DSPMODE, AOCBC_SWRESET, AOCBC_UIEN, AOCBC_DATAFORMAT, 7, 3, 2048, 1024, 0, },
    { "bc_earc",     16, 16, EARCBC_SADDR,      AOCBC_DSPMODE, AOCBC_SWRESET, AOCBC_UIEN, AOCBC_DATAFORMAT, 7, 3, 2048, 1024, 0, },
#endif
    /* *INDENT-ON* */
};

static phys_addr_t bc_base[2];

static int init_bc_hw (struct bc_conf *conf, unsigned int ddr_base)
{
    unsigned int value;

    noti ("init %s on 0x%x\n", conf->name, ddr_base);

    value = REG_NAME2 (conf->regoff_dspmode);
    value &= ~(1U << conf->reg_bit_offs);
    WR_NAME2 (conf->regoff_dspmode, value);

    value = REG_NAME2 (conf->regoff_swreset);
    value |= 0x1 << conf->reg_bit_offs;
    WR_NAME2 (conf->regoff_swreset, value);     //swreset set

    value = REG_NAME2 (conf->regoff_uien);
    value |= 0x1 << conf->reg_bit_offs;
    WR_NAME2 (conf->regoff_uien, value);

    value = REG_NAME2 (conf->regoff_datafmt);
    value &= ~(conf->datafmt_mask << conf->reg_datafmt_offs);
    value |= conf->datafmt << conf->reg_datafmt_offs;
    WR_NAME2 (conf->regoff_datafmt, value);
    AUD_Wr (aud_pwaitmode0, 0x0);
    AUD_WrFL (aud_pwaitmode0);

    WR_NAME2 (conf->regoff_base + 0, ddr_base); // start address
    WR_NAME2 (conf->regoff_base + 4, ddr_base + conf->size);    // end address
    WR_NAME2 (conf->regoff_base + 8, ddr_base); // hw update address
    WR_NAME2 (conf->regoff_base + 12, ddr_base);        // sw update address
    WR_NAME2 (conf->regoff_base + 16, conf->size / 2);  // almest full/empty level
    WR_NAME2 (conf->regoff_base + 20, conf->unit_size); // unit size

    if (!strcmp (conf->name, "bc_spk"))
    {
        // 4-channels
        /* ***************************************************************
         * 0: 1ch, 1: 2ch, ~ 7: 8ch
         * ***************************************************************/
        WR_NAME2 (MAINBC_CHNUM, 0x3);
        /* ***************************************************************
         * HW: L(0) R(1) Ls(2) Rs(3) C(4) LF(5) Lr(6) Rr(7) = 0x76543210
         * FW: L(0) R(1) Ls(2) Rs(3) Lr(6) Rr(7) C(4) LF(5) = 0x54763210
         * ***************************************************************/
        WR_NAME2 (MAINBC_CHSET, 0x3210);
    }

    value = REG_NAME2 (conf->regoff_swreset);
    value &= ~(0x1 << conf->reg_bit_offs);
    WR_NAME2 (conf->regoff_swreset, value);     //swreset set free

    return 0;
}

static unsigned int get_bc_mem_size (struct bc_conf *conf, int num)
{
    int i;
    unsigned int mem_size = 0;

    for (i = 0; i < num; i++)
        mem_size += conf[i].size;

    return mem_size;
}

static int init_bc_regs (struct bc_conf *conf, int num, int dsp, const char *name)
{
    unsigned int ddr_base;
    unsigned int mem_size = 0;
    int i;

    if (conf == NULL || dsp > 1)
        return 0;

    mem_size = get_bc_mem_size (conf, num);

    if (!bc_base[dsp])
    {
        bc_base[dsp] = hma_alloc_user ("audio_buffer", mem_size, 256, name);
        noti ("bc base %pap, size 0x%x\n", &bc_base[dsp], mem_size);
    }

    ddr_base = bc_base[dsp];
    for (i = 0; i < num; i++)
    {
        if (ddr_base + conf[i].size > bc_base[dsp] + mem_size)
        {
            error ("no ddr memory for %s\n", conf[i].name);
            return -1;
        }

        init_bc_hw (conf + i, ddr_base);

        ddr_base += conf[i].size;
    }

    noti ("0x%x ramains\n", (unsigned int) (bc_base[dsp] + mem_size - ddr_base));

    return 0;
}

#endif

/**
 * Initialize Audio registers.
 * @see AUDIO_InitModule
*/
static SINT32 AUDIO_InitReg (void)
{
    extern SINT32 AUDIO_CHIP_InitRegister (void);
    SINT32 retVal = RET_OK;
    int i;

    /* clear general IPC registers */
    for (i = 0; i < 0x400 / 4; i++)
        aud_reg_ipc[i] = 0;

    AUD_IPCREG (MEM_SHARE_BASE) = pstMemCfgAud->se_memory_base;

    retVal = AUDIO_CHIP_InitRegister ();

    AUD_IPCREG (DEC0_CBT) = 0xFFFFFFFF;
    AUD_IPCREG (DEC0_SBT) = 0xFFFFFFFF;
    AUD_IPCREG (DEC1_CBT) = 0xFFFFFFFF;
    AUD_IPCREG (DEC1_SBT) = 0xFFFFFFFF;
    AUD_IPCREG (BASEPTS) = 0xFFFFFFFF;
    AUD_IPCREG (BASESTC) = 0xFFFFFFFF;
    AUD_IPCREG (PRESENTED_PTS_LIP0) = 0xFFFFFFFF;
    AUD_IPCREG (PRESENTED_PTS_LIP1) = 0xFFFFFFFF;
    AUD_IPCREG (TPM_BUFSIZE) = 0x03A00380;
    AUD_IPCREG (TPA_BUFSIZE) = 0x03A00380;

    AUD_IPCREG (VER_CHIP) = lx_chip_rev ();

#ifdef SUPPORT_ATMOS
    AUD_IPCREG (OFF_SCHEDULER) = 0x10001;
#endif

    AUD_IPCREG (MEM_SE_PARAM_BASE) = pstMemCfgAud->se_memory_base;
    AUD_IPCREG (MEM_SE_PARAM_SIZE) = pstMemCfgAud->se_memory_size;

    init_bc_size_regs ();
#ifdef HAVE_BC
    init_bc_regs (bc_confs_dsp0, sizeof (bc_confs_dsp0) / sizeof (bc_confs_dsp0[0]), 0, "bc_in");
    init_bc_regs (bc_confs_dsp1, sizeof (bc_confs_dsp1) / sizeof (bc_confs_dsp1[0]), 1, "bc_out");
#endif

    AUD_KDRV_PRINT ("%s is called!!!\n", __F__);
    return retVal;
}

/**
 * Enable a SPDIF Output.(Turn on/off for SPDIF light.)
 * @see AUDIO_InitModule
*/
SINT32 AUDIO_EnableSPDIFOutput (BOOLEAN bEnable)
{
    SINT32 retVal = RET_OK;

    //Set SPDIF Control Bit
    AUD_RdFL (aud_spdifout_sel);

#if defined(CHIP_NAME_o20)
    AUD_Wr01 (aud_spdifout_sel, spdifoutsel_dsp, bEnable << 1);
#elif defined(CHIP_NAME_e60)
    AUD_Wr01 (aud_spdifout_sel, spdifoutsel_dsp, bEnable << 1);
#else
    AUD_Wr01 (aud_spdifout_sel, spdifout_enable, bEnable);
#endif
    AUD_WrFL (aud_spdifout_sel);

    AUD_KDRV_PRINT ("%s is called!!!\n", __F__);
    return retVal;
}

/**
 * Stall a audio DSP module to reset.
 * @see
*/
SINT32 AUDIO_StallDspToReset (void)
{
    SINT32 retVal = RET_OK;

#ifdef HAVE_WOV
    WOV_WR_NAME (RUNSTALL, 0x1);
#else
    AUD_Wr (aud_runstall1, 0x1);
    AUD_WrFL (aud_runstall1);
#endif

    //Stop AUD DSP 0
    AUD_Wr (aud_runstall0, 0x1);
    AUD_WrFL (aud_runstall0);

    AUD_KDRV_PRINT ("\n");
    return retVal;
}


/**
 * Get Memory Base Address.
 * @see
*/
UINT32 AUDIO_GetMemBaseAddr (void)
{
    return pstMemCfgAud->se_memory_base;
}

static void AUDIO_InitMemoryProtector (void)
{
#ifndef _AUDIO_FPGA_TEST
    UINT32 i = 0;
    UINT32 memSize = 0;
    LX_MEMCFG_T *mem = (LX_MEMCFG_T *) pstMemCfgAud;
    UINT64 memStartAddr, memEndAddr;
    lgbus_mpro_range_t mpro;

    memset (&mpro, 0, sizeof (lgbus_mpro_range_t));

#if defined(CHIP_NAME_m19)
    mpro.port = M19_MPRO_PORT_AUD;
#elif defined(CHIP_NAME_o18)
    //mpro.port = O18_MPRO_PORT_AUD;
    return;
#else
    //mpro.port = O20_MPRO_PORT_AUD;
    return;
#endif

    memStartAddr = pstMemCfgAud->se_memory_base;

    for (i = 0; i < sizeof (LX_AUD_MEM_CFG_S_T) / sizeof (LX_MEMCFG_T); i++)
    {
        memSize += ((LX_MEMCFG_T *) (mem + i))->size;
    }

    memEndAddr = pstMemCfgAud->se_memory_base + memSize;

    /* from physial address to DDR address */
    memStartAddr = LGBUS_GetDDRAddr (memStartAddr);
    memEndAddr = LGBUS_GetDDRAddr (memEndAddr);

    mpro.range[0].start = 0x0;
    mpro.range[0].end = memStartAddr - 1;

    mpro.range[1].start = memEndAddr;
    mpro.range[1].end = 0xffffffff;

    LGBUS_SetMproRange (&mpro);

    info ("range[0].start(0x%010llx), range[0].end(0x%010llx)\n", mpro.range[0].start,
        mpro.range[0].end);
    info ("range[1].start(0x%010llx), range[1].end(0x%010llx)\n", mpro.range[1].start,
        mpro.range[1].end);
#endif //#ifndef _AUDIO_FPGA_TEST

    return;
}


EXPORT_SYMBOL (AUDIO_GetMemBaseAddr);
