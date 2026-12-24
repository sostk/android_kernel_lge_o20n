/*
    SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
    Copyright(c) 2020 by LG Electronics Inc.

    This program is free software; you can redistribute it and/or
    modify it under the terms of the GNU General Public License
    version 2 as published by the Free Software Foundation.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
    GNU General Public License for more details.
*/

/** @file pdm.c
 *
 *  driver implementation for pdm device.
 *
 *  @author Youngwoo Jin (youngwoo.jin@lge.com)
 *  @version    0.1
 *  @date       2019.12.26
 */

/*------------------------------------------------------------------------------
    Control Constants
------------------------------------------------------------------------------*/
#define USE_HW_UPDATE

#if defined (USE_HW_UPDATE) && defined (CHIP_NAME_e60)
#define ENABLE_HW_UPDATE
#endif

/*------------------------------------------------------------------------------
    File Inclusions
------------------------------------------------------------------------------*/
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/dma-mapping.h>
#include <linux/delay.h>
#include <asm/io.h>
#include <asm/cacheflush.h>
#include <sound/soc.h>

#include "os_util.h"
#include "hma_alloc.h"
#include "fwload_wov.h"
#include "audio_drv_hal.h"

#if defined (CHIP_NAME_o20)
typedef unsigned int UINT32;
#include "chip/o20/sys/ctop_ctrl_reg_o20.h"
#elif defined (CHIP_NAME_e60)
typedef unsigned int UINT32;
#include "chip/e60/sys/ctop_ctrl_reg_e60.h"
#endif

#include "pdm.h"
#include "pdm_reg.h"
#include "log.h"

/*------------------------------------------------------------------------------
    Constant Definitions
------------------------------------------------------------------------------*/
#define PDM_CTRL                (0x0004/4)
#define PDM_INT                 (0x0008/4)
#define PDM_DMAC                (0x000C/4)
#define PDM_DMADSTADDR0         (0x0010/4)
#define PDM_DMADSTADDR1         (0x0014/4)
#define PDM_FIFO                (0x0018/4)
#define VAD_WAE_B_a1            (0x001C/4)
#define VAD_WAE_a2_c            (0x0020/4)
#define PDM_DMA_CNT             (0x0024/4)
#define PDM_ENG_ZCR_COEF01      (0x0028/4)
#define PDM_ENG_ZCR_COEF23      (0x002C/4)
#define PDM_ENG_ZCR_COEF4_QFOM  (0x0030/4)
#define PDM_CORE_CTRL           (0x0034/4)
#define PDM_FIFO_CNT            (0x0038/4)
#define PDM_FIFO_DATA           (0x003C/4)
#define PDM_VAD_SNR_TH          (0x0040/4)
#define PDM_NS_STEP_SIZE        (0x0054/4)
#define PDM_CORE_CTRL2          (0x0058/4)
#define VAD_INTR_ADDR           (0x0060/4)
#define VAD_INTR_ADDR_CLEAR     (0x0064/4)
#define VAD_INTR_NUM            (0x0068/4)
#define DMA_INTR_NUM            (0x0070/4)

#ifdef CHIP_NAME_e60
#define PCM_BUFFER_SIZE         (0x0140/4)
#define DMA0_ADDR_UPDATE        (0x0144/4)
#define DMA1_ADDR_UPDATE        (0x0148/4)
#endif

#define BYTES_PER_WORD          (4)
#define NUM_OF_CHANNEL          (2)
#define SAMPLES_IN_PERIOD       (256)
#define WORDS_IN_PERIOD         (SAMPLES_IN_PERIOD * NUM_OF_CHANNEL)
#define BYTES_IN_PERIOD         (WORDS_IN_PERIOD * BYTES_PER_WORD)
#define MAX_BUFFER_BYTES        (BYTES_IN_PERIOD * 32)

/*------------------------------------------------------------------------------
    Macro Definitions
------------------------------------------------------------------------------*/
logm_define (aud_pdm, log_level_noti);
#define trace(fmt,args...)	logm_trace(aud_pdm,fmt,##args)
#define debug(fmt,args...)	logm_debug(aud_pdm,fmt,##args)
#define info(fmt,args...)	logm_info(aud_pdm,fmt,##args)
#define noti(fmt,args...)	logm_noti(aud_pdm,fmt,##args)
#define warn(fmt,args...)	logm_warning(aud_pdm,fmt,##args)
#define error(fmt,args...)	logm_error(aud_pdm,fmt,##args)

#define get_tuning_data(type) ((mic_tuning_data[type] == -1)? \
                                default_mic_tuning_data[type] : mic_tuning_data[type])

/*------------------------------------------------------------------------------
    Type Definitions
------------------------------------------------------------------------------*/
struct pdm_priv
{
    struct snd_pcm_substream *substream;

    volatile uint32_t *reg;

    phys_addr_t dma_addr;
    void *dma_vaddr;
    unsigned int dma_size;
    unsigned int cur_dma_size;

    int cur_dma;
    int unit_size;

    int wr_off;
    int rd_off;

    int irq_num;
};

/*------------------------------------------------------------------------------
    External Function Prototype Declarations
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
    External Variables
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
    global Variables
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
    Static Function Prototypes Declarations
------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
    Static Variables
------------------------------------------------------------------------------*/
enum
{ HPGAIN, ADCHPD, SOFT_MUTE, SINC_SHIFT, S_CYCLES, DATA_VALID_DELAY };
static const int default_mic_tuning_data[] = {
#ifdef CHIP_NAME_e60
    [HPGAIN] = 0,
    [ADCHPD] = 0,
    [SOFT_MUTE] = 0,
    [SINC_SHIFT] = 16,
    [S_CYCLES] = 0,
    [DATA_VALID_DELAY] = 0,
#else
    [HPGAIN] = 3,
    [ADCHPD] = 1,
    [SOFT_MUTE] = 0,
    [SINC_SHIFT] = 12,
    [S_CYCLES] = 0,
    [DATA_VALID_DELAY] = 1,
#endif
};

static int mic_tuning_data[] = { -1, -1, -1, -1, -1, -1 };

static int mic_tuning_data_count = 0;
module_param_array (mic_tuning_data, int, &mic_tuning_data_count, 0644);
module_param (mic_tuning_data_count, int, 0644);

static bool pull_down = false;
module_param (pull_down, bool, 0644);

static int clock_source = -1;
module_param (clock_source, int, 0644);

static char *pdm_poolname = "audio_buffer";
module_param (pdm_poolname, charp, 0644);

/*------------------------------------------------------------------------------
    Static Function Implementation
 ------------------------------------------------------------------------------*/
static int set_fwloadwov_mic_tuning_data (void)
{
    struct fwload_wov_mic_tuning_data data[2] = { };

    data[0].highpass_filter_on_off = (unsigned int) default_mic_tuning_data[ADCHPD];
    data[0].highpass_filter_coeff = (unsigned int) default_mic_tuning_data[HPGAIN];
    data[0].gain_soft_mute = (unsigned int) default_mic_tuning_data[SOFT_MUTE];
    data[0].gain_sinc_shift = (unsigned int) default_mic_tuning_data[SINC_SHIFT];
    data[0].s_cycles = (unsigned int) default_mic_tuning_data[S_CYCLES];
    data[0].pdm_data_valid_delay = (unsigned int) default_mic_tuning_data[DATA_VALID_DELAY];

    data[1].highpass_filter_on_off = (unsigned int) mic_tuning_data[ADCHPD];
    data[1].highpass_filter_coeff = (unsigned int) mic_tuning_data[HPGAIN];
    data[1].gain_soft_mute = (unsigned int) mic_tuning_data[SOFT_MUTE];
    data[1].gain_sinc_shift = (unsigned int) mic_tuning_data[SINC_SHIFT];
    data[1].s_cycles = (unsigned int) mic_tuning_data[S_CYCLES];
    data[1].pdm_data_valid_delay = (unsigned int) mic_tuning_data[DATA_VALID_DELAY];

    fwload_wov_set_mic_tuning_data (data);

    return 0;
}

static struct snd_pcm_hardware pdm_pcm_hardware = {
    .info = SNDRV_PCM_INFO_INTERLEAVED | SNDRV_PCM_INFO_MMAP,
#ifdef CHIP_NAME_e60
    .formats = SNDRV_PCM_FMTBIT_S24_LE | SNDRV_PCM_FMTBIT_S32_LE,
#else
    .formats = SNDRV_PCM_FMTBIT_S16_LE | SNDRV_PCM_FMTBIT_S24_LE | SNDRV_PCM_FMTBIT_S32_LE,
#endif
    .rates = SNDRV_PCM_RATE_8000_48000,
    .rate_min = 8000,
    .rate_max = 48000,
    .channels_min = NUM_OF_CHANNEL,
    .channels_max = NUM_OF_CHANNEL,
    .period_bytes_min = BYTES_IN_PERIOD,
    .period_bytes_max = BYTES_IN_PERIOD,
    .periods_min = 2,
    .periods_max = MAX_BUFFER_BYTES / BYTES_IN_PERIOD * 8,
    .buffer_bytes_max = MAX_BUFFER_BYTES,
    .fifo_size = 4,
};

static irqreturn_t handle_irq (int irq, void *dev)
{
    struct pdm_priv *p = dev;
    REG_MMR_PDM_INT_T pdm_int;
    REG_MMR_DMA_INTR_NUM_T dma_intr_num;

    // Read PDM interrupt status
    pdm_int.w = p->reg[PDM_INT];

    // Read DMA interrupt status
    dma_intr_num.w = p->reg[DMA_INTR_NUM];

    // Clear PDM interrupt status
    p->reg[PDM_INT] = pdm_int.w;

    debug ("irq %d 0x%08X 0x%08X\n", irq, dma_intr_num.f.dma_intr_num, pdm_int.f.raw_status_clear);

    // Process DMA interrupt
    if (pdm_int.f.raw_status_clear & 0x01)
    {
#ifdef ENABLE_HW_UPDATE
#define INVALID_ADDRESS     (0xFFFFFFFF)
        const unsigned int start_addr = AUDIO_GetLgbusAddr (p->dma_addr);
        const unsigned int end_addr = start_addr + p->dma_size;
        const unsigned int last_addr = end_addr - p->unit_size;
        unsigned int wr_addrs[2] = { INVALID_ADDRESS, INVALID_ADDRESS };
        int i;

        for (i = 0; i < 2; i++)
        {
            if (dma_intr_num.f.dma_intr_num & (1 << i))
            {
                unsigned int wr_addr = p->reg[(i == 0) ? DMA0_ADDR_UPDATE : DMA1_ADDR_UPDATE];

                if ((wr_addr < start_addr) || (end_addr <= wr_addr))
                {
                    error ("Wrong write address [%d]0x%08X\n", i, wr_addr);
                    continue;
                }

                // DMAx_ADDR_UPDATE is current writing start address. So calculating written end address
                wr_addrs[i] = (wr_addr == start_addr) ? last_addr : wr_addr - p->unit_size;
            }
        }

        if (wr_addrs[0] == INVALID_ADDRESS && wr_addrs[1] == INVALID_ADDRESS)
        {
            error ("All write address are invalid\n");
        }
        else
        {
            unsigned int wr_addr;
            unsigned int wr_offset;

            // Find last written address
            if ((wr_addrs[0] == INVALID_ADDRESS) || (wr_addrs[1] == INVALID_ADDRESS))
            {
                wr_addr = (wr_addrs[0] == INVALID_ADDRESS) ? wr_addrs[1] : wr_addrs[0];
            }
            else if (((wr_addrs[0] == start_addr) && (wr_addrs[1] == last_addr)) ||
                ((wr_addrs[1] == start_addr) && (wr_addrs[0] == last_addr)))
            {
                wr_addr = start_addr;
            }
            else
            {
                wr_addr = (wr_addrs[0] < wr_addrs[1]) ? wr_addrs[1] : wr_addrs[0];
            }

            wr_offset = wr_addr - AUDIO_GetLgbusAddr (p->dma_addr);

            if (wr_offset < p->wr_off)
            {
                __dma_map_area (p->dma_vaddr + p->wr_off, p->dma_size - p->wr_off, DMA_FROM_DEVICE);
                __dma_map_area (p->dma_vaddr, wr_offset, DMA_FROM_DEVICE);
            }
            else
            {
                __dma_map_area (p->dma_vaddr + p->wr_off, wr_offset - p->wr_off, DMA_FROM_DEVICE);
            }

            p->wr_off = wr_offset;

            debug ("Update write offset 0x%08X\n", p->wr_off);
        }
#else
        int next_wroff;

        if (dma_intr_num.f.dma_intr_num & (1 << (p->cur_dma ^ 1)))
        {
            error ("ISR skipped %d! 0x%08X\n", p->cur_dma, dma_intr_num.f.dma_intr_num);

            __dma_map_area (p->dma_vaddr + p->wr_off, p->unit_size, DMA_FROM_DEVICE);

            p->wr_off += p->unit_size;
            if (p->wr_off >= p->cur_dma_size)
                p->wr_off = 0;
            next_wroff = p->wr_off + p->unit_size;
            if (next_wroff >= p->cur_dma_size)
                next_wroff = 0;

            p->cur_dma ^= 1;
        }

        if (dma_intr_num.f.dma_intr_num & (1 << p->cur_dma))
        {
            __dma_map_area (p->dma_vaddr + p->wr_off, p->unit_size, DMA_FROM_DEVICE);

            p->wr_off += p->unit_size;
            if (p->wr_off >= p->cur_dma_size)
                p->wr_off = 0;
            next_wroff = p->wr_off + p->unit_size;
            if (next_wroff >= p->cur_dma_size)
                next_wroff = 0;

            p->reg[PDM_DMADSTADDR0 + p->cur_dma] = AUDIO_GetLgbusAddr (p->dma_addr) + next_wroff;
            p->cur_dma ^= 1;
        }
        else
        {
            error ("Lost ISR %d!! 0x%08X\n", p->cur_dma, dma_intr_num.f.dma_intr_num);
        }
#endif
    }

    if (pdm_int.f.raw_status_clear & ~0x01)
    {
        warn ("Unexpected interrupt status 0x%08X\n", pdm_int.w);
    }

    snd_pcm_period_elapsed (p->substream);

    return IRQ_HANDLED;
}

static int pdm_hw_load_filter (struct pdm_priv *p)
{
    static const struct
    {
        int offs;
        uint32_t value;
    } filters[] =
    {
        /* *INDENT-OFF* */
        { 0x080/4, 0x001fffff, },
        { 0x084/4, 0x00f6a701, },
        { 0x088/4, 0x00179be5, },
        { 0x08c/4, 0x000cfdc0, },
        { 0x090/4, 0x00095536, },
        { 0x094/4, 0x000cfdc0, },
        { 0x098/4, 0x001fffff, },
        { 0x09c/4, 0x00ed294f, },
        { 0x0a0/4, 0x000fba2a, },
        { 0x0a4/4, 0x000e74c8, },
        { 0x0a8/4, 0x0011bcb6, },
        { 0x0ac/4, 0x000e74c8, },
        { 0x0b0/4, 0x001fffff, },
        { 0x0b4/4, 0x00e37a7b, },
        { 0x0b8/4, 0x00085757, },
        { 0x0bc/4, 0x000e30d7, },
        { 0x0c0/4, 0x001a977d, },
        { 0x0c4/4, 0x000e30d7, },
        { 0x0c8/4, 0x001fffff, },
        { 0x0cc/4, 0x00fb6fd7, },
        { 0x0d0/4, 0x001d7237, },
        { 0x0d4/4, 0x0003ed6b, },
        { 0x0d8/4, 0x0001f3ed, },
        { 0x0dc/4, 0x0003ed6b, },
        { 0x0e0/4, 0x001fffff, },
        { 0x0e4/4, 0x001b6694, },
        { 0x0e8/4, 0x00023a09, },
        { 0x0ec/4, 0x00f9e93f, },
        { 0x0f0/4, 0x00fc58cc, },
        { 0x0f4/4, 0x00000000, },
        { 0x100/4, 0x0042958c, },
        { 0x104/4, 0x00fc80b3, },
        { 0x108/4, 0x00fc56be, },
        { 0x10c/4, 0x00f67c12, },
        { 0x110/4, 0x00021114, },
        { 0x114/4, 0x00000000, },
        { 0x120/4, 0x00134646, },
        { 0x128/4, 0x001fffff, },
        { 0x12c/4, 0x00fc0b3a, },
        { 0x130/4, 0x001785cc, },
        { 0x134/4, 0x000da716, },
        { 0x138/4, 0x000c0f52, },
        { 0x13c/4, 0x000da716, },
        /* *INDENT-ON* */
    };
    int i;

#ifdef CHIP_NAME_o20
    if (lx_chip_rev () < LX_CHIP_REV (O20, B0))
    {
        return 0;
    }
#endif

    for (i = 0; i < ARRAY_SIZE (filters); i++)
        p->reg[filters[i].offs] = filters[i].value;

    return 0;
}

static int pdm_hw_init (struct pdm_priv *p, struct snd_pcm_runtime *runtime)
{
    PDM_REG_T rv;

    if (pull_down)
    {
#ifdef CHIP_NAME_e60
        CTOP_CTRL_E60Ax_RdFL (CTOP_SYN_WOV, syn_wov31);
        CTOP_CTRL_E60Ax_Wr01 (CTOP_SYN_WOV, syn_wov31, reg_pad_wov_pdm0_datain__pd, 1);
        CTOP_CTRL_E60Ax_WrFL (CTOP_SYN_WOV, syn_wov31);
#else
        CTOP_CTRL_O20Ax_RdFL (CTOP_WOV, ioctrl_55);
        CTOP_CTRL_O20Ax_Wr01 (CTOP_WOV, ioctrl_55, reg_pad_wov_pdm0_datain__pd, 1);
        CTOP_CTRL_O20Ax_WrFL (CTOP_WOV, ioctrl_55);
#endif
    }

#ifdef CHIP_NAME_e60
    if (0 <= clock_source && clock_source < 4)
    {
        CTOP_CTRL_E60Ax_RdFL (CRG_SUB_WOV, crg_wov04);
        CTOP_CTRL_E60Ax_Wr01 (CRG_SUB_WOV, crg_wov04, reg_wov__pdm_clk_sel, clock_source);
        CTOP_CTRL_E60Ax_WrFL (CRG_SUB_WOV, crg_wov04);
    }
    else
    {
        if (lx_chip_rev () < LX_CHIP_REV (E60, B0))
        {
            CTOP_CTRL_E60Ax_RdFL (CRG_SUB_WOV, crg_wov04);
            CTOP_CTRL_E60Ax_Wr01 (CRG_SUB_WOV, crg_wov04, reg_wov__pdm_clk_sel, 1);
            CTOP_CTRL_E60Ax_WrFL (CRG_SUB_WOV, crg_wov04);
        }
    }

    switch (clock_source)
    {
        case 0:
            CTOP_CTRL_E60Ax_RdFL (CTOP_SYN_WOV, syn_wov17);
            CTOP_CTRL_E60Ax_Wr01 (CTOP_SYN_WOV, syn_wov17, reg_wov__sel0_aclk_div, 0);
            CTOP_CTRL_E60Ax_Wr01 (CTOP_SYN_WOV, syn_wov17, reg_wov__sel0_aclk_src, 0);
            CTOP_CTRL_E60Ax_WrFL (CTOP_SYN_WOV, syn_wov17);
            break;

        case 1:
            CTOP_CTRL_E60Ax_RdFL (CTOP_SYN_WOV, syn_wov17);
            CTOP_CTRL_E60Ax_Wr01 (CTOP_SYN_WOV, syn_wov17, reg_wov__sel1_aclk_div, 0);
            CTOP_CTRL_E60Ax_Wr01 (CTOP_SYN_WOV, syn_wov17, reg_wov__sel1_aclk_src, 0);
            CTOP_CTRL_E60Ax_WrFL (CTOP_SYN_WOV, syn_wov17);
            break;

        case 2:
            CTOP_CTRL_E60Ax_RdFL (CTOP_SYN_WOV, syn_wov17);
            CTOP_CTRL_E60Ax_Wr01 (CTOP_SYN_WOV, syn_wov17, reg_wov__sel2_aclk_div, 0);
            CTOP_CTRL_E60Ax_Wr01 (CTOP_SYN_WOV, syn_wov17, reg_wov__sel2_aclk_src, 0);
            CTOP_CTRL_E60Ax_WrFL (CTOP_SYN_WOV, syn_wov17);
            break;

        case 3:
            CTOP_CTRL_E60Ax_RdFL (CTOP_SYN_WOV, syn_wov17);
            CTOP_CTRL_E60Ax_Wr01 (CTOP_SYN_WOV, syn_wov17, reg_wov__sel3_aclk_div, 0);
            CTOP_CTRL_E60Ax_Wr01 (CTOP_SYN_WOV, syn_wov17, reg_wov__sel3_aclk_src, 0);
            CTOP_CTRL_E60Ax_WrFL (CTOP_SYN_WOV, syn_wov17);
            break;
        default:
            break;
    }
#endif

    rv.w = 0;
    rv.pdm_ctrl.f.mic_channel = 3;
    if (runtime->format == SNDRV_PCM_FORMAT_S24_LE || runtime->format == SNDRV_PCM_FORMAT_S32_LE)
    {
        /* physical 4byte per sample, 24bit data + sign extension
         *
         * S32_LE 에 대해서도 테스트를 위해 S32_LE 포멧도 함께 설정한다.
         */
        rv.pdm_ctrl.f.pdm_wordlen = 3;
    }
    else
    {
        rv.pdm_ctrl.f.pdm_wordlen = 0;
    }

#ifdef CHIP_NAME_o20
    if (lx_chip_rev () >= LX_CHIP_REV (O20, B0))
    {
        if (runtime->format == SNDRV_PCM_FORMAT_S16_LE)
            rv.pdm_ctrl.f.dma_pcmdata_ctrl = 1;
    }
#endif

#ifdef ENABLE_HW_UPDATE
    rv.pdm_ctrl.f.dma_detec_monitor_enable = 1;
#endif

    rv.pdm_ctrl.f.soft_reset = 1;
    p->reg[PDM_CTRL] = rv.w;
    rv.pdm_ctrl.f.soft_reset = 0;
    p->reg[PDM_CTRL] = rv.w;

    rv.w = 0;
#ifdef CHIP_NAME_e60
    rv.pdm_core_ctrl2.f.sinc_rate = 1536000 / runtime->rate;
    rv.pdm_core_ctrl2.f.mclkdiv = 4;
#else
    if (lx_chip_rev () >= LX_CHIP_REV (O20, B0))
    {
        rv.pdm_core_ctrl2.f.sinc_rate = 1200000 / runtime->rate;
    }
    else
    {
        rv.pdm_core_ctrl2.f.sinc_rate = 2400000 / runtime->rate;
    }
    rv.pdm_core_ctrl2.f.mclkdiv = 5;
#endif
    p->reg[PDM_CORE_CTRL2] = rv.w;

    p->reg[PDM_DMADSTADDR0] = AUDIO_GetLgbusAddr (p->dma_addr);
    p->reg[PDM_DMADSTADDR1] = AUDIO_GetLgbusAddr (p->dma_addr) + p->unit_size;

#ifdef ENABLE_HW_UPDATE
    p->reg[PCM_BUFFER_SIZE] = p->dma_size / BYTES_PER_WORD;
#endif

    rv.w = 0;
    rv.pdm_fifo.f.fifo_flush = 1;
#ifdef CHIP_NAME_o20
    if (lx_chip_rev () >= LX_CHIP_REV (O20, B0))
    {
        if (runtime->format == SNDRV_PCM_FORMAT_S16_LE)
            rv.pdm_fifo.f.fifo_mode = 1;
    }
    else
        rv.pdm_fifo.f.fifo_mode = 1;
#endif
    p->reg[PDM_FIFO] = rv.w;

    rv.w = 0;
    rv.pdm_core_ctrl.f.hpgain = get_tuning_data (HPGAIN);
    rv.pdm_core_ctrl.f.adchpd = get_tuning_data (ADCHPD);
    rv.pdm_core_ctrl.f.soft_mute = get_tuning_data (SOFT_MUTE);
    rv.pdm_core_ctrl.f.sinc_shift = get_tuning_data (SINC_SHIFT);
    rv.pdm_core_ctrl.f.s_cycles = get_tuning_data (S_CYCLES);
    rv.pdm_core_ctrl.f.pdm_data_valid_delay = get_tuning_data (DATA_VALID_DELAY);
    p->reg[PDM_CORE_CTRL] = rv.w;

    pdm_hw_load_filter (p);

    rv.w = 0;
    rv.pdm_int.f.trigger_interrupt_mask = 1;
    rv.pdm_int.f.interrupt_enable = 1;
    rv.pdm_int.f.destination = 1;
#ifdef CHIP_NAME_e60
    rv.pdm_int.f.dma_mask = 0xE;
#else
    rv.pdm_int.f.dma_mask = 0x6;
#endif
    p->reg[PDM_INT] = rv.w;

    rv.w = 0;
#ifdef CHIP_NAME_e60
#ifdef ENABLE_HW_UPDATE
    rv.pdm_dmac.f.dma_controll_mode = 0;
#else
    rv.pdm_dmac.f.dma_controll_mode = 1;
#endif
#endif
    rv.pdm_dmac.f.total_length = p->unit_size / 4;
    rv.pdm_dmac.f.transfer_size = 16;
#ifdef CHIP_NAME_e60
    rv.pdm_dmac.f.dma0_start_addr_set_enable = 1;
    rv.pdm_dmac.f.dma1_start_addr_set_enable = 1;
#endif
    rv.pdm_dmac.f.dma_channel = 3;
    rv.pdm_dmac.f.burst_length_32_bit_fixed_word_size = 2;
    rv.pdm_dmac.f.transfer_mode = 1;
    p->reg[PDM_DMAC] = rv.w;

    p->cur_dma = 0;
    p->wr_off = 0;
    p->rd_off = 0;

    return 0;
}

static int pdm_hw_start (struct pdm_priv *p)
{
    PDM_REG_T rv;

    rv.w = p->reg[PDM_DMAC];
    rv.pdm_dmac.f.dma_enable = 1;
    p->reg[PDM_DMAC] = rv.w;

    rv.w = p->reg[PDM_CTRL];
    rv.pdm_ctrl.f.pdm_demodulator_enable = 1;
    p->reg[PDM_CTRL] = rv.w;

    return 0;
}

static int pdm_hw_stop (struct pdm_priv *p)
{
    PDM_REG_T rv;

    rv.w = p->reg[PDM_CTRL];
    rv.pdm_ctrl.f.pdm_demodulator_enable = 0;
    p->reg[PDM_CTRL] = rv.w;

    rv.w = p->reg[PDM_DMAC];
    rv.pdm_dmac.f.dma_enable = 0;
    p->reg[PDM_DMAC] = rv.w;

    return 0;
}

static int pdm_open (struct snd_pcm_substream *substream)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct pdm_priv *p = dev_get_drvdata (soc_pcm_rtd->platform->dev);
    int ret;

    info ("\n");
    info ("name %s\n", substream->name);
    info ("pcm name %s\n", substream->pcm->name);
    info ("pcm card name %s\n", substream->pcm->card->shortname);
    info ("cpu dai name %s -> %s\n", soc_pcm_rtd->cpu_dai->name, soc_pcm_rtd->codec_dai->name);
    info ("reg %p\n", p->reg);
    info ("irq %d\n", p->irq_num);

    snd_soc_set_runtime_hwparams (substream, &pdm_pcm_hardware);

    p->substream = substream;
    ret =
        request_irq (p->irq_num, handle_irq, IRQF_SHARED | IRQF_TRIGGER_HIGH,
        soc_pcm_rtd->cpu_dai->name, p);
    if (ret < 0)
    {
        error ("cannot register irq. %d\n", p->irq_num);
        return ret;
    }

    /* hardware parameters */
    p->unit_size = BYTES_IN_PERIOD;
    p->cur_dma = 0;
    p->wr_off = 0;
    p->rd_off = 0;

    return 0;
}

static int pdm_close (struct snd_pcm_substream *substream)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct pdm_priv *p = dev_get_drvdata (soc_pcm_rtd->platform->dev);

    pdm_hw_stop (p);

    info ("\n");
    free_irq (p->irq_num, p);

    return 0;
}

static int pdm_hw_params (struct snd_pcm_substream *substream, struct snd_pcm_hw_params *params)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct pdm_priv *p = dev_get_drvdata (soc_pcm_rtd->platform->dev);
    const struct snd_interval *intv;

    /* dma buffer */
    p->dma_size = pdm_pcm_hardware.buffer_bytes_max;
    p->dma_addr = hma_alloc_user (pdm_poolname, p->dma_size, 1024, "cap_pdm");
    if (!p->dma_addr)
    {
        error ("no mem for dma\n");
        return -ENOMEM;
    }
    p->dma_vaddr = hma_map_cache (p->dma_addr, p->dma_size);
    if (!p->dma_vaddr)
    {
        error ("cannot map dma buffer\n");
        hma_free (pdm_poolname, p->dma_addr);
        return -EIO;
    }

    substream->dma_buffer.addr = p->dma_addr;
    substream->dma_buffer.area = p->dma_vaddr;
    substream->dma_buffer.bytes = p->dma_size;

    info ("\n");
    info ("substream->dma_buffer.dev.type %d\n", substream->dma_buffer.dev.type);
    info ("substream->dma_buffer.dev.dev %p(%s)\n",
        substream->dma_buffer.dev.dev,
        substream->dma_buffer.dev.dev ? dev_name (substream->dma_buffer.dev.dev) : "NULL");
    info ("substream->dma_buffer.area %p\n", substream->dma_buffer.area);
    info ("substream->dma_buffer.addr %pad\n", &substream->dma_buffer.addr);
    info ("substream->dma_buffer.bytes %zu\n", substream->dma_buffer.bytes);
    info ("substream->dma_buffer.private_data %p\n", &substream->dma_buffer.private_data);

    intv = hw_param_interval_c (params, SNDRV_PCM_HW_PARAM_BUFFER_SIZE);
    info ("buffer_size min %d - max %d\n", intv->min, intv->max);

    snd_pcm_set_runtime_buffer (substream, &substream->dma_buffer);

    return 0;
}

static int pdm_hw_free (struct snd_pcm_substream *substream)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct pdm_priv *p = dev_get_drvdata (soc_pcm_rtd->platform->dev);

    info ("\n");
    snd_pcm_set_runtime_buffer (substream, NULL);

    hma_unmap (p->dma_vaddr);
    hma_free (pdm_poolname, p->dma_addr);

    return 0;
}

static int pdm_prepare (struct snd_pcm_substream *substream)
{
    struct snd_pcm_runtime *runtime = substream->runtime;
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct pdm_priv *p = dev_get_drvdata (soc_pcm_rtd->platform->dev);

    p->cur_dma_size = frames_to_bytes (runtime, runtime->buffer_size);
    info ("prepare... sample rate %dHz, dma_size %d\n", runtime->rate, p->cur_dma_size);
    pdm_hw_init (p, runtime);

#ifdef CHIP_NAME_o20
    if (runtime->format == SNDRV_PCM_FORMAT_S16_LE)
    {
        p->unit_size = BYTES_IN_PERIOD / 2;
    }
#endif

    if (p->cur_dma_size % p->unit_size)
    {
        error ("Buffer size should multiple of unit size(0x%08X)\n", p->unit_size);
        return -EINVAL;
    }

    msleep (10);

    return 0;
}

static int pdm_trigger (struct snd_pcm_substream *substream, int cmd)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct pdm_priv *p = dev_get_drvdata (soc_pcm_rtd->platform->dev);

    info ("\n");
    switch (cmd)
    {
        case SNDRV_PCM_TRIGGER_STOP:
            info ("stop\n");
            pdm_hw_stop (p);
            break;

        case SNDRV_PCM_TRIGGER_START:
            info ("start\n");
            pdm_hw_start (p);
            break;

        case SNDRV_PCM_TRIGGER_PAUSE_PUSH:
            info ("pause_push\n");
            break;

        case SNDRV_PCM_TRIGGER_PAUSE_RELEASE:
            info ("pause_release\n");
            break;

        case SNDRV_PCM_TRIGGER_SUSPEND:
            info ("suspend\n");
            break;

        case SNDRV_PCM_TRIGGER_RESUME:
            info ("resume\n");
            break;

        case SNDRV_PCM_TRIGGER_DRAIN:
            info ("drain\n");
            break;

        default:
            error ("unknown command. %d\n", cmd);
            return -EINVAL;
    }

    return 0;
}

static snd_pcm_uframes_t pdm_pointer (struct snd_pcm_substream *substream)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct pdm_priv *p = dev_get_drvdata (soc_pcm_rtd->platform->dev);
    snd_pcm_uframes_t ret;

    ret = bytes_to_frames (substream->runtime, p->wr_off);
    debug ("hw_ptr 0x%04x, frames %5ld/%ld\n", p->wr_off, ret, substream->runtime->buffer_size);

    return ret;
}

static int pdm_mmap (struct snd_pcm_substream *substream, struct vm_area_struct *vma)
{
    int ret;

    info ("\n");
    vma->vm_flags |= VM_DONTEXPAND | VM_DONTDUMP;

    ret = remap_pfn_range (vma, vma->vm_start,
        substream->dma_buffer.addr >> PAGE_SHIFT, vma->vm_end - vma->vm_start, vma->vm_page_prot);

    return ret;
}

static int pdm_ack (struct snd_pcm_substream *substream)
{
    struct snd_soc_pcm_runtime *soc_pcm_rtd = substream->pcm->private_data;
    struct snd_pcm_runtime *runtime = substream->runtime;
    struct pdm_priv *p = dev_get_drvdata (soc_pcm_rtd->platform->dev);
    uint32_t sw_ptr;

    sw_ptr = runtime->control->appl_ptr % runtime->buffer_size;
    p->rd_off = sw_ptr;
    debug ("sw_ptr %5d/%ld\n", sw_ptr, runtime->buffer_size);

    return 0;
}

static const struct snd_pcm_ops pdm_pcm_ops = {
    .open = pdm_open,
    .close = pdm_close,
    .ioctl = snd_pcm_lib_ioctl,
    .hw_params = pdm_hw_params,
    .hw_free = pdm_hw_free,
    .prepare = pdm_prepare,
    .trigger = pdm_trigger,
    .pointer = pdm_pointer,
    .mmap = pdm_mmap,
    .ack = pdm_ack,
};

static int pdm_pcm_new (struct snd_soc_pcm_runtime *soc_pcm_rtd)
{
    info ("\n");
    info ("dai_link %p\n", soc_pcm_rtd->dai_link);
    if (soc_pcm_rtd->dai_link)
        info ("dai_link name %s(%s)\n", soc_pcm_rtd->dai_link->name,
            soc_pcm_rtd->dai_link->stream_name);
    info ("cpu_dai name %s(%p)\n", soc_pcm_rtd->cpu_dai->name,
        snd_soc_dai_get_drvdata (soc_pcm_rtd->cpu_dai));
    info ("codec_dai name %s\n", soc_pcm_rtd->codec_dai->name);
    info ("device name %s\n", dev_name (soc_pcm_rtd->dev));
    info ("card name %s\n", soc_pcm_rtd->card->name);

    return 0;
}

static void pdm_pcm_free (struct snd_pcm *pcm)
{
    info ("\n");
}

static int pdm_probe (struct snd_soc_platform *platform)
{
    struct platform_device *pdev = to_platform_device (platform->dev);
    struct resource *res;
    struct pdm_priv *p;
    int size;

    info ("pdev name %s.%d\n", pdev->name, pdev->id);

    p = kzalloc (sizeof (struct pdm_priv), GFP_KERNEL);
    if (!p)
        return -ENOMEM;

    p->irq_num = platform_get_irq (pdev, 0);
    info ("irq %d\n", p->irq_num);

    /* register mapping */
    res = platform_get_resource_byname (pdev, IORESOURCE_MEM, "reg");
    if (!res)
    {
        error ("no \"reg\" resource\n");
        return -EINVAL;
    }
    info ("reg start %pap -> %pap\n", &res->start, &res->end);
    size = res->end - res->start + 1;
    p->reg = ioremap (res->start, size);
    if (!p->reg)
    {
        error ("cannot remap reg. %pap(0x%x)\n", &res->start, size);
        return -EIO;
    }
    info ("reg %p\n", p->reg);

    dev_set_drvdata (&pdev->dev, p);

    return 0;
}

static int pdm_remove (struct snd_soc_platform *platform)
{
    struct pdm_priv *p = dev_get_drvdata (platform->dev);

    info ("\n");

    iounmap (p->reg);

    kfree (p);
    info ("\n");

    return 0;
}

static const struct snd_soc_platform_driver pdm_platform = {
    .probe = pdm_probe,
    .remove = pdm_remove,
    .pcm_new = pdm_pcm_new,
    .pcm_free = pdm_pcm_free,
    .ops = &pdm_pcm_ops,
    .compr_ops = NULL,          //pdm_compr_ops,
};

static int pdm_dai_set_fmt (struct snd_soc_dai *dai, unsigned int fmt)
{
    info ("\n");
    return 0;
}

static int pdm_dai_startup (struct snd_pcm_substream *substream, struct snd_soc_dai *dai)
{
    info ("dai name %s\n", dai->name);
    return 0;
}

static void pdm_dai_shutdown (struct snd_pcm_substream *substream, struct snd_soc_dai *dai)
{
    info ("dai name %s\n", dai->name);
}

static int pdm_dai_hw_params (struct snd_pcm_substream *substream,
    struct snd_pcm_hw_params *hw_params, struct snd_soc_dai *dai)
{
    info ("\n");
    return 0;
}

static int pdm_dai_hw_free (struct snd_pcm_substream *substream, struct snd_soc_dai *dai)
{
    info ("\n");
    return 0;
}

static int pdm_dai_prepare (struct snd_pcm_substream *substream, struct snd_soc_dai *dai)
{
    info ("\n");
    return 0;
}

static const struct snd_soc_dai_ops pdm_dai_ops = {
    .set_fmt = pdm_dai_set_fmt,
    .startup = pdm_dai_startup,
    .shutdown = pdm_dai_shutdown,
    .hw_params = pdm_dai_hw_params,
    .hw_free = pdm_dai_hw_free,
    .prepare = pdm_dai_prepare,
};

static const struct snd_soc_component_driver pdm_component = {
    .name = "lgsic-pdm",
};

static struct snd_soc_dai_driver pdm_dai[] = {
    {
            .name = "lgsic-pdm",
            .id = 0,
            .capture = {
                    .channels_min = 2,
                    .channels_max = 2,
                    .rates = SNDRV_PCM_RATE_8000_48000,
                    .formats =
                    SNDRV_PCM_FMTBIT_S16_LE | SNDRV_PCM_FMTBIT_S24_LE | SNDRV_PCM_FMTBIT_S32_LE,
                },
            .ops = &pdm_dai_ops,
        },
};

static int pdev_probe (struct platform_device *pdev)
{
    int ret;

    info ("probe.. %s\n", pdev->name);
    set_fwloadwov_mic_tuning_data ();

    ret = snd_soc_register_platform (&pdev->dev, &pdm_platform);
    if (ret < 0)
    {
        error ("cannot register_platform(). %d\n", ret);
        return ret;
    }

    ret = snd_soc_register_component (&pdev->dev, &pdm_component, pdm_dai, ARRAY_SIZE (pdm_dai));
    if (ret < 0)
    {
        error ("cannot register component. %d\n", ret);
        return ret;
    }

    return 0;
}

static int pdev_remove (struct platform_device *pdev)
{
    snd_soc_unregister_platform (&pdev->dev);

    info ("done.\n");
    return 0;
}

static struct platform_driver pdev_driver = {
    .driver = {
            .name = "lgsic-pdm",
        },
    .probe = pdev_probe,
    .remove = pdev_remove,
};

/*==============================================================================
    Implementation Group
==============================================================================*/
int pdm_set_mic_tuning_data (struct pdm_mic_tuning_data *tuning_data)
{
    if (mic_tuning_data_count > 0)
    {
        noti ("Already set by module_param\n");
        return -1;
    }
    else
    {
#ifdef CHIP_NAME_o20
        // SW work-around for O20Ax
        if (lx_chip_rev () < LX_CHIP_REV (O20, B0))
        {
            tuning_data->pdm_data_valid_delay = 2;
        }
#endif
        mic_tuning_data[HPGAIN] = (int) tuning_data->highpass_filter_coeff;
        mic_tuning_data[ADCHPD] = (int) tuning_data->highpass_filter_on_off;
        mic_tuning_data[SOFT_MUTE] = (int) tuning_data->gain_soft_mute;
        mic_tuning_data[SINC_SHIFT] = (int) tuning_data->gain_sinc_shift;
        mic_tuning_data[S_CYCLES] = (int) tuning_data->s_cycles;
        mic_tuning_data[DATA_VALID_DELAY] = (int) tuning_data->pdm_data_valid_delay;
    }

    set_fwloadwov_mic_tuning_data ();

    return 0;
}

EXPORT_SYMBOL (pdm_set_mic_tuning_data);

int pdm_get_mic_tuning_data (struct pdm_mic_tuning_data tuning_data[])
{
    tuning_data[0].highpass_filter_on_off = (unsigned int) default_mic_tuning_data[ADCHPD];
    tuning_data[0].highpass_filter_coeff = (unsigned int) default_mic_tuning_data[HPGAIN];
    tuning_data[0].gain_soft_mute = (unsigned int) default_mic_tuning_data[SOFT_MUTE];
    tuning_data[0].gain_sinc_shift = (unsigned int) default_mic_tuning_data[SINC_SHIFT];
    tuning_data[0].s_cycles = (unsigned int) default_mic_tuning_data[S_CYCLES];
    tuning_data[0].pdm_data_valid_delay = (unsigned int) default_mic_tuning_data[DATA_VALID_DELAY];

    tuning_data[1].highpass_filter_on_off = (unsigned int) mic_tuning_data[ADCHPD];
    tuning_data[1].highpass_filter_coeff = (unsigned int) mic_tuning_data[HPGAIN];
    tuning_data[1].gain_soft_mute = (unsigned int) mic_tuning_data[SOFT_MUTE];
    tuning_data[1].gain_sinc_shift = (unsigned int) mic_tuning_data[SINC_SHIFT];
    tuning_data[1].s_cycles = (unsigned int) mic_tuning_data[S_CYCLES];
    tuning_data[1].pdm_data_valid_delay = (unsigned int) mic_tuning_data[DATA_VALID_DELAY];

    return 0;
}

EXPORT_SYMBOL (pdm_get_mic_tuning_data);

int pdm_set_pull_down (bool on)
{
    pull_down = on;

    return 0;
}

EXPORT_SYMBOL (pdm_set_pull_down);

////////////////////////////////////////////////////////////////////////////////

module_platform_driver (pdev_driver);

MODULE_AUTHOR ("LGE");
MODULE_DESCRIPTION ("LG SIC PDM alsa driver");
MODULE_LICENSE ("GPL");
