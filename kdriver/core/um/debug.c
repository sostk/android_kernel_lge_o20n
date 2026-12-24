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

/** @file	audio_kdrv_master.c
 *
 *  main driver implementation for  audio master device.
 *  audio master device will teach you how to make device driver with new platform.
 *
 *  author	wonchang.shin (wonchang.shin@lge.com)
 *  version	0.1
 *  date		2012.04.25
 *  note		Additional information.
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
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/delay.h>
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
#include <linux/platform_device.h>

#include "os_util.h"
#include "base_device.h"

#include "debug_util.h"
#include "audio_cfg.h"
#include "audio_drv.h"
#include "sys_regs.h"           //for CTOP CTRL Reg. map

#include "audio_imc_func.h"
#include "audio_buffer.h"

#include "master.h"
#include "manager.h"
#include "decoder.h"
#include "renderer.h"
#include "capturer.h"
#include "encoder.h"

#include "aad_if.h"
#include "debug.h"
#include "hal_mixedIP.h"
#include "hal.h"

#include "buffer/adec_buf_monitor.h"

/*----------------------------------------------------------------------------------------
    Constant Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    Macro Definitions
----------------------------------------------------------------------------------------*/
#define NAME_LIST_OF_ENUM(_type) _name_list_of_##_type
#define DEFINE_NAME_LIST_OF_ENUM(_type) \
    static const char *NAME_LIST_OF_ENUM(_type)[]
#define TYPE_NAME_AND_LIST_PAIR(_type) { #_type, NAME_LIST_OF_ENUM(_type) }

/*----------------------------------------------------------------------------------------
    Type Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    External Function Prototype Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    External Variables
----------------------------------------------------------------------------------------*/
extern LX_AUD_KDRV_T g_AudKdrv;
extern AUD_MASTER_INFO_T _gMasterInfo;
extern UINT32 g_audModIpcPrint;
extern UINT32 g_audIpcPrintCheckErrorFlag;
extern UINT32 g_DuringReset;
extern BOOLEAN g_bEnableDecErrorCb;

/*----------------------------------------------------------------------------------------
    global Variables
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
    Static Variables
----------------------------------------------------------------------------------------*/
DEFINE_NAME_LIST_OF_ENUM (LX_AUD_DECODER_DRC_T) =
{
    /* *INDENT-OFF* */
    [LX_AUD_DECODER_DRC_LINE]       = "LINE",
    [LX_AUD_DECODER_DRC_RF]         = "RF",
    [LX_AUD_DECODER_DRC_OFF]        = "DRC_OFF",
    /* *INDENT-ON* */
};

DEFINE_NAME_LIST_OF_ENUM (LX_AUD_DECODER_DOWNMIX_T) =
{
    /* *INDENT-OFF* */
    [LX_AUD_DECODER_DOWNMIX_LORO]   = "LORO",
    [LX_AUD_DECODER_DOWNMIX_LTRT]   = "LTRT",
    [LX_AUD_DECODER_DOWNMIX_ARIB]   = "ARIB",
    /* *INDENT-ON* */
};

DEFINE_NAME_LIST_OF_ENUM (LX_AUD_CODEC_T) =
{
    /* *INDENT-OFF* */
    [LX_AUD_CODEC_UNKNOWN]          = "UNKNOWN",
    [LX_AUD_CODEC_PCM]              = "PCM",
    [LX_AUD_CODEC_AC3]              = "AC3",
    [LX_AUD_CODEC_AAC]              = "AAC",
    [LX_AUD_CODEC_DRA]              = "DRA",
    [LX_AUD_CODEC_MP3]              = "MP3",
    [LX_AUD_CODEC_MPEG_H]           = "MPEG_H",
    [LX_AUD_CODEC_AC4]              = "AC4",
    [LX_AUD_CODEC_WMA_PRO]          = "WMA_PRO",
    [LX_AUD_CODEC_DTS_M6]           = "DTS_M6",
    [LX_AUD_CODEC_VORBIS]           = "VORBIS",
    [LX_AUD_CODEC_AMR_WB]           = "AMR_WB",
    [LX_AUD_CODEC_AMR_NB]           = "AMR_NB",
    [LX_AUD_CODEC_ADPCM]            = "ADPCM",
    [LX_AUD_CODEC_RA8]              = "FLAC",
    [LX_AUD_CODEC_FLAC]             = "FLAC",
    [LX_AUD_CODEC_OPUS]             = "OPUS",
    [LX_AUD_CODEC_AAC_ENC]          = "AAC_ENC",
    [LX_AUD_CODEC_AC3_ENC]          = "AC3_ENC",
    [LX_AUD_CODEC_MP3_ENC]          = "MP3_ENC",
    [LX_AUD_CODEC_DTS_ENC]          = "DTS_ENC",
    [LX_AUD_CODEC_MAT]              = "MAT",
    [LX_AUD_CODEC_AAC_BYPASS]       = "AAC_BYPASS",
    [LX_AUD_CODEC_AC3_IEC60958]     = "AC3_IEC60958",
    [LX_AUD_CODEC_DTS_CD]           = "DTS_CD",
    [LX_AUD_CODEC_EAC3_ATMOS]       = "EAC3_ATMOS",
    [LX_AUD_CODEC_AC4_ATMOS]        = "AC4_ATMOS",
    [LX_AUD_CODEC_DTS_HD]           = "DTS_HD",
    [LX_AUD_CODEC_DTS_EXPRESS]      = "DTS_EXPRESS",
    [LX_AUD_CODEC_DTS_HD_DTS]       = "DTS_HD_DTS",
    [LX_AUD_CODEC_AAC_ELD]          = "AAC_ELD",
    [LX_AUD_CODEC_EAC3_IEC60958]    = "EAC3_IEC60958",
    [LX_AUD_CODEC_DTS_IEC60958]     = "DTS_IEC60958",
    [LX_AUD_CODEC_DTS_HD_IEC60958]  = "DTS_HD_IEC60958",
    [LX_AUD_CODEC_AAC_IEC60958]     = "AAC_IEC60958",
    [LX_AUD_CODEC_MAT_IEC60958]     = "MAT_IEC60958",
    /* *INDENT-ON* */
};

DEFINE_NAME_LIST_OF_ENUM (LX_AUD_MASTER_OUTPUT_T) =
{
    /* *INDENT-OFF* */
    [LX_AUD_MASTER_OUTPUT_SPEAKER]  = "SPEAKER",
    [LX_AUD_MASTER_OUTPUT_HP]       = "HP",
    [LX_AUD_MASTER_OUTPUT_SPDIF]    = "SPDIF",
    [LX_AUD_MASTER_OUTPUT_ARC]      = "ARC",
    [LX_AUD_MASTER_OUTPUT_MAX]      = "MAX",
    /* *INDENT-ON* */
};

DEFINE_NAME_LIST_OF_ENUM (LX_AUD_MASTER_IEC_OUT_ENCODED_T) =
{
    /* *INDENT-OFF* */
    [LX_AUD_MASTER_IEC_OUT_ENCODED_NONE]    = "NONE",
    [LX_AUD_MASTER_IEC_OUT_ENCODED_DD]      = "DD",
    [LX_AUD_MASTER_IEC_OUT_ENCODED_DDP]     = "DDP",
    [LX_AUD_MASTER_IEC_OUT_ENCODED_DTS]     = "DTS",
    [LX_AUD_MASTER_IEC_OUT_ENCODED_AAC]     = "AAC",
    [LX_AUD_MASTER_IEC_OUT_ENCODED_BYPASS]  = "BYPASS",
    [LX_AUD_MASTER_IEC_OUT_ENCODED_MAT]     = "MAT",
    [LX_AUD_MASTER_IEC_OUT_ENCODED_MAX]     = "MAX",
    /* *INDENT-ON* */
};

DEFINE_NAME_LIST_OF_ENUM (LX_AUD_MASTER_SPDIF_SCMS_T) =
{
    /* *INDENT-OFF* */
    [LX_AUD_MASTER_SPDIF_COPY_FREE]     = "COPY_FREE",
    [LX_AUD_MASTER_SPDIF_COPY_NO_MORE]  = "COPY_NO_MORE",
    [LX_AUD_MASTER_SPDIF_COPY_ONCE]     = "COPY_ONCE",
    [LX_AUD_MASTER_SPDIF_COPY_NEVER]    = "COPY_NEVER",
    /* *INDENT-ON* */
};

DEFINE_NAME_LIST_OF_ENUM (LX_AUD_MASTER_ARC_SCMS_T) =
{
    /* *INDENT-OFF* */
    [LX_AUD_MASTER_ARC_COPY_FREE]       = "COPY_FREE",
    [LX_AUD_MASTER_ARC_COPY_NO_MORE]    = "COPY_NO_MORE",
    [LX_AUD_MASTER_ARC_COPY_ONCE]       = "COPY_ONCE",
    [LX_AUD_MASTER_ARC_COPY_NEVER]      = "COPY_NEVER",
    /* *INDENT-ON* */
};

DEFINE_NAME_LIST_OF_ENUM (LX_HDMI_AUDIO_TYPE_T) =
{
    /* *INDENT-OFF* */
    [LX_HDMI_AUDIO_DVI]                 = "DVI",
    [LX_HDMI_AUDIO_NO_AUDIO]            = "NO_AUDIO",
    [LX_HDMI_AUDIO_PCM]                 = "PCM",
    [LX_HDMI_AUDIO_AC3]                 = "AC3",
    [LX_HDMI_AUDIO_DTS]                 = "DTS",
    [LX_HDMI_AUDIO_AAC]                 = "AAC",
    [LX_HDMI_AUDIO_DEFAULT]             = "DEFAULT",
    [LX_HDMI_AUDIO_MPEG]                = "MPEG",
    [LX_HDMI_AUDIO_DTS_HD_MA]           = "DTS_HD_MA",
    [LX_HDMI_AUDIO_DTS_EXPRESS]         = "DTS_EXPRESS",
    [LX_HDMI_AUDIO_DTS_CD]              = "DTS_CD",
    [LX_HDMI_AUDIO_EAC3]                = "EAC3",
    [LX_HDMI_AUDIO_EAC3_ATMOS]          = "EAC3_ATMOS",
    [LX_HDMI_AUDIO_MAT]                 = "MAT",
    [LX_HDMI_AUDIO_MAT_ATMOS]           = "MAT_ATMOS",
    [LX_HDMI_AUDIO_TRUE_HD]             = "TRUE_HD",
    [LX_HDMI_AUDIO_TRUE_HD_ATMOS]       = "TRUE_HD_ATMOS",
    [LX_HDMI_AUDIO_AC3_IEC60958]        = "AC3_IEC60958",
    [LX_HDMI_AUDIO_EAC3_IEC60958]       = "EAC3_IEC60958",
    [LX_HDMI_AUDIO_DTS_HD]              = "DTS_HD",
    [LX_HDMI_AUDIO_DTS_HD_HRA]          = "DTS_HD_HRA",
    [LX_HDMI_AUDIO_UNKNOWN_AC3]         = "UNKNOWN_AC3",
    [LX_HDMI_AUDIO_UNKNOWN_DTS]         = "UNKNOWN_DTS",
    [LX_HDMI_AUDIO_UNKNOWN_AAC]         = "UNKNOWN_AAC",
    [LX_HDMI_AUDIO_UNKNOWN_MPEG]        = "UNKNOWN_MPEG",
    [LX_HDMI_AUDIO_UNKNOWN_EAC3]        = "UNKNOWN_EAC3",
    [LX_HDMI_AUDIO_UNKNOWN_MAT]         = "UNKNOWN_MAT",
    [LX_HDMI_AUDIO_UNKNOWN_DTS_HD]      = "UNKNOWN_DTS_HD",
    [LX_HDMI_AUDIO_UNKNOWN_DTS_HD_HRA]  = "UNKNOWN_DTS_HD_HRA",
    /* *INDENT-ON* */
};

static const struct type_name_list
{
    const char *type_name;
    const char **name_list;
} _name_list_array[] =
{
TYPE_NAME_AND_LIST_PAIR (LX_AUD_DECODER_DRC_T),
        TYPE_NAME_AND_LIST_PAIR (LX_AUD_DECODER_DOWNMIX_T),
        TYPE_NAME_AND_LIST_PAIR (LX_AUD_CODEC_T),
        TYPE_NAME_AND_LIST_PAIR (LX_AUD_MASTER_OUTPUT_T),
        TYPE_NAME_AND_LIST_PAIR (LX_AUD_MASTER_IEC_OUT_ENCODED_T),
        TYPE_NAME_AND_LIST_PAIR (LX_AUD_MASTER_SPDIF_SCMS_T),
        TYPE_NAME_AND_LIST_PAIR (LX_AUD_MASTER_ARC_SCMS_T),
        TYPE_NAME_AND_LIST_PAIR (LX_HDMI_AUDIO_TYPE_T),};

/*========================================================================================
    Implementation Group
========================================================================================*/
/**
 * show Audio Modulesfor debug
 * @see KDRV_AUDIO_CustomImc
*/
static void AUDIO_ShowModules (void)
{
    int i;
    ModuleInfo moduleInfo0, moduleInfo1;

    AUD_KDRV_PRINTF ("\n");
    for (i = 1; i < ADEC_MODULE_MAX; i = i + 2)
    {
        ModuleList_GetModuleInfo (i, &moduleInfo0);
        ModuleList_GetModuleInfo (i + 1, &moduleInfo1);
        AUD_KDRV_PRINTF ("%02d : 0x%02X : %10s\t%02d : 0x%02X : %10s\n",
            moduleInfo0.module, moduleInfo0.module, moduleInfo0.name, moduleInfo1.module,
            moduleInfo1.module, moduleInfo1.name);
    }
    AUD_KDRV_PRINTF ("\n");
}

/**
 * Set Firmware Debug Mask
 * @param 	mask		[in] mask.
 * @see KDRV_AUDIO_CustomImc
*/
void KDRV_AUDIO_SetFwDebugMask (UINT32 mask)
{
    if (mask == 0)
    {
        g_audModIpcPrint = 0;
        OS_DEBUG_DisableModuleByIndex (g_AudDebugFd, KDRV_AUD_IPC_MSG0);
        OS_DEBUG_DisableModuleByIndex (g_AudDebugFd, KDRV_AUD_IPC_MSG1);
        OS_DEBUG_DisableModuleByIndex (g_AudDebugFd, KDRV_AUD_IPC_ERR);
    }
    else
    {
        g_audModIpcPrint = 1;
        OS_DEBUG_EnableModuleByIndex (g_AudDebugFd, KDRV_AUD_IPC_MSG0, DBG_COLOR_CYAN);
        OS_DEBUG_EnableModuleByIndex (g_AudDebugFd, KDRV_AUD_IPC_MSG1, DBG_COLOR_GREEN);
        OS_DEBUG_EnableModuleByIndex (g_AudDebugFd, KDRV_AUD_IPC_ERR, DBG_COLOR_RED);
    }

    AUDIO_WriteDebugMask (mask);
}

/**
 * Send custom IPC command.
 * @see
*/
SINT32 KDRV_AUDIO_CustomImc (LX_AUD_CUSTOM_IMC_T * pstCustomImc)
{
    UINT32 dbgMask;

    AUD_KDRV_TRACE ("%s func started\r\n", __F__);
    AUD_KDRV_PRINT ("HDR : %d, SIZE : %d\r\n", pstCustomImc->hdr, pstCustomImc->bodySize);

    if ((pstCustomImc->hdr == 0x01) || (pstCustomImc->hdr == 0x02))
    {
        AUDIO_Restart ();
    }
    else if ((pstCustomImc->hdr == 0x03) || (pstCustomImc->hdr == 0x04))
    {
    }
    else if (pstCustomImc->hdr == 0x05)
    {
        g_audIpcPrintCheckErrorFlag = pstCustomImc->param[0];
    }
    else if (pstCustomImc->hdr == 0x06)
    {
        /* Update Internal Status Value */
        g_AudKdrv.bSuspended = TRUE;
        g_AudKdrv.bInitDone = FALSE;

        // run to suspend mode
        KDRV_AUDIO_Suspend ();
    }
    else if (pstCustomImc->hdr == 0x07)
    {
        // run to resume mode
        KDRV_AUDIO_Resume ();

        /* Update Internal Status Value */
        g_AudKdrv.bSuspended = FALSE;
        g_AudKdrv.bInitDone = TRUE;
    }
    else if (pstCustomImc->hdr == 0x08)
    {
        AUD_KDRV_INFO ("AUDIO_Restart is Called!!!\n");
        AUDIO_Restart ();
    }
    else if (pstCustomImc->hdr == 0x10)
    {
        AUDIO_ShowModules ();
    }
    else if (pstCustomImc->hdr == 0x11)
    {
        ADEC_MODULE_ID audioModule;

        audioModule = pstCustomImc->param[0];
        AUDIO_IMC_SendCmd (ADEC_CMD_INIT, audioModule);
    }
    else if (pstCustomImc->hdr == 0x12)
    {
        ADEC_MODULE_ID audioModule;

        audioModule = pstCustomImc->param[0];
        AUDIO_IMC_SendCmd (ADEC_CMD_START, audioModule);
    }
    else if (pstCustomImc->hdr == 0x13)
    {
        ADEC_MODULE_ID audioModule;

        audioModule = pstCustomImc->param[0];
        AUDIO_IMC_SendCmd (ADEC_CMD_STOP, audioModule);
    }
    else if (pstCustomImc->hdr == 0x14)
    {
        ADEC_MODULE_ID audioModule;
        ImcCmdFlushParam flushParam;

        audioModule = pstCustomImc->param[0];
        memset (&flushParam, 0, sizeof (ImcCmdFlushParam));
        flushParam.num_of_port = 1;
        flushParam.port_list[0] = MOD_IN_PORT (0);
        AUDIO_IMC_SendCmdParam (ADEC_CMD_FLUSH, audioModule, sizeof (ImcCmdFlushParam),
            &flushParam);
    }
    else if (pstCustomImc->hdr == 0x16)
    {
        g_bEnableDecErrorCb = pstCustomImc->param[0];
    }
    else if (pstCustomImc->hdr == 0x20)
    {
        dbgMask = AUDIO_ReadDebugMask ();

        if ((dbgMask & (1 << ADEC_DBG_INDEX_MODULE_MOR)) == 0)
        {
            dbgMask |= 1 << ADEC_DBG_INDEX_MODULE_MOR;
            KDRV_AUDIO_SetFwDebugMask (dbgMask);
        }

        AUDIO_IMC_SendCmd (ADEC_CMD_MODULE_STATUS, pstCustomImc->param[0]);
    }
    else if (pstCustomImc->hdr == 0x21)
    {
        ADEC_MODULE_ID modId = ADEC_MODULE_NOT_DEF;
        AUD_MOD_INFO_T *pModInfo = NULL;

        dbgMask = AUDIO_ReadDebugMask ();

        if ((dbgMask & (1 << ADEC_DBG_INDEX_MODULE_MOR)) == 0)
        {
            dbgMask |= 1 << ADEC_DBG_INDEX_MODULE_MOR;
            KDRV_AUDIO_SetFwDebugMask (dbgMask);
        }

        for (modId = ADEC_MODULE_NOT_DEF; modId < ADEC_MODULE_MAX; modId++)
        {
            pModInfo = AUDIO_RM_GetModuleInfo (modId);
            if (pModInfo != NULL)
            {
                if (pModInfo->allocated == TRUE)
                    AUDIO_IMC_SendCmd (ADEC_CMD_MODULE_STATUS, modId);
                OS_MsecSleep (30);
            }
        }
    }
    else if (pstCustomImc->hdr == 0x23)
    {
        dbgMask = AUDIO_ReadDebugMask ();

        if ((dbgMask & (1 << ADEC_DBG_INDEX_MODULE_MOR)) == 0)
        {
            dbgMask |= 1 << ADEC_DBG_INDEX_MODULE_MOR;
            KDRV_AUDIO_SetFwDebugMask (dbgMask);
        }

        AUDIO_IMC_SendCmd (ADEC_CMD_SHOW_METADATA, pstCustomImc->param[0]);
    }
    else if (pstCustomImc->hdr == 0x24)
    {
        ADEC_MODULE_ID modId = ADEC_MODULE_NOT_DEF;
        AUD_MOD_INFO_T *pModInfo = NULL;

        dbgMask = AUDIO_ReadDebugMask ();

        if ((dbgMask & (1 << ADEC_DBG_INDEX_MODULE_MOR)) == 0)
        {
            dbgMask |= 1 << ADEC_DBG_INDEX_MODULE_MOR;
            KDRV_AUDIO_SetFwDebugMask (dbgMask);
        }

        for (modId = ADEC_MODULE_NOT_DEF; modId < ADEC_MODULE_MAX; modId++)
        {
            pModInfo = AUDIO_RM_GetModuleInfo (modId);
            if (pModInfo != NULL)
            {
                if (pModInfo->allocated == TRUE)
                    AUDIO_IMC_SendCmd (ADEC_CMD_SHOW_METADATA, modId);
                OS_MsecSleep (30);
            }
        }
    }
    else if (pstCustomImc->hdr == 0x33)
    {
        AUDIO_ShowIoremap ();
    }
    else if (pstCustomImc->hdr == 0x45)
    {
        if (g_AudKdrv.bInitDone == TRUE)
        {
            AUD_KDRV_PRINTF ("#####MIXED_IP_AUDIO_ResetClockRegisters######\n");

#ifndef _AUDIO_FPGA_TEST
            //Reset a clockregisters if DSP checks a abnormal state for clock interrupt.
            (void) MIXED_IP_AUDIO_ResetClockRegisters ();
#endif
        }
    }
    else if (pstCustomImc->hdr == 0x46 || pstCustomImc->hdr == 0x47)
    {
#ifndef _AUDIO_FPGA_TEST
        (void) MIXED_IP_AUDIO_SetSPDIFSamplingFreq (_gMasterInfo.spdifSamplingFreq,
            pstCustomImc->param[0]);
#endif
    }
    else if (pstCustomImc->hdr == 0x48)
    {
        if (g_AudKdrv.bInitDone == TRUE)
        {
            AUD_KDRV_PRINTF ("#####MIXED_IP_AUDIO_ResetAADClockRegisters######\n");

#ifndef _AUDIO_FPGA_TEST
            //Reset a clockregisters if DSP checks a abnormal state for clock interrupt.
            (void) MIXED_IP_AUDIO_ResetAADClockRegisters ();
#endif
        }
    }
    else if (pstCustomImc->hdr == 0x49)
    {
        if (g_AudKdrv.bInitDone == TRUE)
        {
            AUD_KDRV_PRINTF ("#####Re-RegisterMasterNoti after FW re-loading######\n");

            //Re-Register Master Notification after FW re-loading.
            g_DuringReset = TRUE;

            (void) KDRV_AUDIO_ResetCapturer ();
            (void) KDRV_AUDIO_ResetEncoder ();
            (void) KDRV_AUDIO_ResetDisconnectMaster ();
            (void) KDRV_AUDIO_ResetRenderer ();
            (void) KDRV_AUDIO_ResetDecoder ();
            (void) KDRV_AUDIO_ResetAad ();
            (void) KDRV_AUDIO_ResetMaster ();

            OS_MsecSleep (30);

            (void) KDRV_AUDIO_ResetMasterParam ();
            (void) KDRV_AUDIO_ResetAadParam ();
            (void) KDRV_AUDIO_ResetDecoderParam ();
            (void) KDRV_AUDIO_ResetRendererParam ();
            (void) KDRV_AUDIO_ResetConnectMaster ();
            (void) KDRV_AUDIO_ResetEncoderParam ();
            (void) KDRV_AUDIO_ResetCapturerParam ();
            (void) KDRV_AUDIO_RestartMaster ();
            (void) KDRV_AUDIO_RestartAad ();
            (void) KDRV_AUDIO_RestartDecoder ();
            (void) KDRV_AUDIO_RestartRenderer ();
            (void) KDRV_AUDIO_RestartEncoder ();
            (void) KDRV_AUDIO_RestartCapturer ();
        }
    }
    else if (pstCustomImc->hdr == 0x51)
    {
    }
    else if (pstCustomImc->hdr == 0x52)
    {
        AUD_KDRV_INFO ("AUDIO_StallDspToReset is Called!!!\n");
        (void) AUDIO_StallDspToReset ();
    }
    else if (pstCustomImc->hdr == 0x55)
    {
        if (g_AudKdrv.bInitDone == TRUE)
        {
            AUD_KDRV_PRINTF ("#####MIXED_IP_AUDIO_InitClockRegisters######\n");

#ifndef _AUDIO_FPGA_TEST
            //Reset a clockregisters if DSP checks a abnormal state for clock interrupt.
            (void) MIXED_IP_AUDIO_InitClockRegisters ();
#endif
        }
    }
    else if ((pstCustomImc->hdr & 0xFFFFFFF0) == 0xB0)
    {
        dbgMask = AUDIO_ReadDebugMask ();

        if ((dbgMask & (1 << ADEC_DBG_INDEX_BUF_MOR)) == 0)
        {
            dbgMask |= 1 << ADEC_DBG_INDEX_BUF_MOR;
            KDRV_AUDIO_SetFwDebugMask (dbgMask);
        }

        if (pstCustomImc->hdr == 0xB0)
        {
            AUDIO_IMC_SendCmd (DBG_CMD_BUF_REPORT, ADEC_MODULE_DBG_DSP0);
        }
        else if (pstCustomImc->hdr == 0xB1)
        {
            AUDIO_IMC_SendCmd (DBG_CMD_BUF_REPORT, ADEC_MODULE_DBG_DSP1);
        }
        else if (pstCustomImc->hdr == 0xB2)
        {
            BufMonitor_Report ();
        }
        else if (pstCustomImc->hdr == 0xBB)
        {
            AUDIO_IMC_SendCmd (DBG_CMD_BUF_REPORT, ADEC_MODULE_DBG_DSP0);
            OS_MsecSleep (500);
            AUDIO_IMC_SendCmd (DBG_CMD_BUF_REPORT, ADEC_MODULE_DBG_DSP1);
            OS_MsecSleep (500);
            BufMonitor_Report ();
        }
    }
    else if ((pstCustomImc->hdr & 0xFFFFFFF0) == 0xC0)
    {
        dbgMask = AUDIO_ReadDebugMask ();

        if ((dbgMask & (1 << ADEC_DBG_INDEX_PROFILER)) == 0)
        {
            dbgMask |= 1 << ADEC_DBG_INDEX_PROFILER;
            KDRV_AUDIO_SetFwDebugMask (dbgMask);
        }

        if (pstCustomImc->hdr == 0xC0)
        {
            AUDIO_IMC_SendCmd (DBG_CMD_PROF_REPORT, ADEC_MODULE_DBG_DSP0);
        }
        else if (pstCustomImc->hdr == 0xC1)
        {
            AUDIO_IMC_SendCmd (DBG_CMD_PROF_REPORT, ADEC_MODULE_DBG_DSP1);
        }
        else if (pstCustomImc->hdr == 0xCC)
        {
            AUDIO_IMC_SendCmd (DBG_CMD_PROF_REPORT, ADEC_MODULE_DBG_DSP0);
            OS_MsecSleep (500);
            AUDIO_IMC_SendCmd (DBG_CMD_PROF_REPORT, ADEC_MODULE_DBG_DSP1);
        }
    }
    else if ((pstCustomImc->hdr & 0xFFFFFFF0) == 0xD0)
    {
        dbgMask = AUDIO_ReadDebugMask ();

        if ((dbgMask & (1 << ADEC_DBG_INDEX_BUF_MOR)) == 0)
        {
            dbgMask |= 1 << ADEC_DBG_INDEX_BUF_MOR;
            KDRV_AUDIO_SetFwDebugMask (dbgMask);
        }

        if (pstCustomImc->hdr == 0xD0)
        {
            AUDIO_IMC_SendCmd (DBG_CMD_BUF_INDEX_REPORT, ADEC_MODULE_DBG_DSP0);
        }
        else if (pstCustomImc->hdr == 0xD1)
        {
            AUDIO_IMC_SendCmd (DBG_CMD_BUF_INDEX_REPORT, ADEC_MODULE_DBG_DSP1);
        }
        else if (pstCustomImc->hdr == 0xD2)
        {
            BufMonitor_ReportIndex ();
        }
        else if (pstCustomImc->hdr == 0xDD)
        {
            AUDIO_IMC_SendCmd (DBG_CMD_BUF_INDEX_REPORT, ADEC_MODULE_DBG_DSP0);
            OS_MsecSleep (500);
            AUDIO_IMC_SendCmd (DBG_CMD_BUF_INDEX_REPORT, ADEC_MODULE_DBG_DSP1);
            OS_MsecSleep (500);
            BufMonitor_ReportIndex ();
        }
    }
    else if ((pstCustomImc->hdr & 0xFFFFFFF0) == 0xE0)
    {
        dbgMask = AUDIO_ReadDebugMask ();

        if ((dbgMask & (1 << ADEC_DBG_INDEX_PROFILER)) == 0)
        {
            dbgMask |= 1 << ADEC_DBG_INDEX_PROFILER;
            KDRV_AUDIO_SetFwDebugMask (dbgMask);
        }

        if (pstCustomImc->hdr == 0xE0)
        {
            AUDIO_IMC_SendCmd (DBG_CMD_PROF_RESULT_REPORT, ADEC_MODULE_DBG_DSP0);
        }
        else if (pstCustomImc->hdr == 0xE1)
        {
            AUDIO_IMC_SendCmd (DBG_CMD_PROF_RESULT_REPORT, ADEC_MODULE_DBG_DSP1);
        }
        else if (pstCustomImc->hdr == 0xEE)
        {
            AUDIO_IMC_SendCmd (DBG_CMD_PROF_RESULT_REPORT, ADEC_MODULE_DBG_DSP0);
            OS_MsecSleep (500);
            AUDIO_IMC_SendCmd (DBG_CMD_PROF_RESULT_REPORT, ADEC_MODULE_DBG_DSP1);
        }
    }
    else
    {
        if (pstCustomImc->bodySize == 0)
        {
            AUDIO_IMC_SendCmd (pstCustomImc->hdr, pstCustomImc->param[0]);
            AUD_KDRV_PRINTF ("AUDIO_IMC_SendCmd(%d)\n", pstCustomImc->bodySize);
        }
        else
        {
            int i;

            if (pstCustomImc->hdr == 0x62)
                pstCustomImc->hdr = DBG_CMD_MMR_REPORT;
            else if (pstCustomImc->hdr == 0x63)
                pstCustomImc->hdr = DBG_CMD_WRITE_MMR;

            AUDIO_IMC_SendCmdParam (pstCustomImc->hdr, pstCustomImc->param[0],
                pstCustomImc->bodySize, &(pstCustomImc->param[1]));
            for (i = 0; i < (pstCustomImc->bodySize / sizeof (UINT32)); i++)
                AUD_KDRV_PRINTF ("AUDIO_IMC_SendCmdParam(%x %d %x)\n",
                    pstCustomImc->hdr, pstCustomImc->bodySize, pstCustomImc->param[i + 1]);
        }
    }

    return RET_OK;
}

static ModuleInfo gModInfo[ADEC_MODULE_MAX] = {
    {
            ADEC_MODULE_NOT_DEF,
            "NOT_DEF",
            ADEC_CORE_NOT_DEF,
            0,
            0,
        },
#ifdef ADEC_MODULE_DEF
#undef ADEC_MODULE_DEF
#endif
#ifdef __BUF_END
#undef __BUF_END
#endif
#define __BUF_END()	ADEC_BUF_NOT_DEF,ADEC_BUF_NOT_DEF, ADEC_BUF_NOT_DEF, ADEC_BUF_NOT_DEF,
#define __MOD_DECL(__MODULE, __MODULE_NAME, __MODULE_TYPE, __LOCATION, __NUM_IN, __NUM_OUT, __PORT_0_TYPE, __PORT_1_TYPE, __PORT_2_TYPE, __PORT_3_TYPE, ...) \
	{\
		__MODULE,\
		__MODULE_NAME,\
		__MODULE_TYPE,\
		__LOCATION,\
		__NUM_IN,\
		__NUM_OUT,\
		{\
			__PORT_0_TYPE,\
			__PORT_1_TYPE,\
			__PORT_2_TYPE,\
			__PORT_3_TYPE,\
		},\
	},
#define ADEC_MODULE_DEF(__MODULE, __MODULE_NAME, __LOCATION, __NUM_IN, __NUM_OUT, ...)\
	__MOD_DECL(__MODULE,__MODULE_NAME, __LOCATION, __NUM_IN, __NUM_OUT, __VA_ARGS__)
#include "module/adec_module_def.h"
#undef ADEC_MODULE_DEF

};

void KDRV_AUDIO_GetModIdFromStr (LX_AUD_DEBUG_MOD_INFO_T * pModInfo)
{
    UINT32 i;

    for (i = 1; i < ADEC_MODULE_MAX; i++)
    {
        if (!strcmp (pModInfo->name, gModInfo[i].name))
        {
            pModInfo->module = gModInfo[i].module;
            AUD_KDRV_PRINTF ("0x%02X : 0x%08X %s\n", i, pModInfo->module, pModInfo->name);
            break;
        }
    }
}

SINT32 KDRV_AUDIO_GetFwDebugInfo (LX_AUD_FW_DEBUG_INFO_T * pDebugInfo)
{
    SINT32 i;
    SINT32 max;
    UINT32 mask;

    if (pDebugInfo == NULL)
    {
        return -1;
    }

    mask = AUDIO_ReadDebugMask ();
    max = ADEC_DBG_INDEX_MAX > 32 ? 32 : ADEC_DBG_INDEX_MAX;
    pDebugInfo->mask_value = mask;
    pDebugInfo->num_of_index = max;

    for (i = 0; i < max; i++)
    {
        pDebugInfo->nodes[i].debug_level = 0;
        pDebugInfo->nodes[i].index = 0;
        pDebugInfo->nodes[i].enable = (mask >> i) & 0x01;
        strncpy (pDebugInfo->nodes[i].index_name, DbgIndex_GetIndexName (i), 11);
    }

    return max;
}

const char *KDRV_AUDIO_GetNameString (const char *type, int value)
{
    static char strName[100];
    const struct type_name_list *name_list = NULL;
    int i;

    for (i = 0; i < ARRAY_SIZE (_name_list_array); i++)
    {
        if (!strcmp (type, _name_list_array[i].type_name))
        {
            name_list = _name_list_array + i;
            break;
        }
    }

    if (name_list == NULL)
    {
        snprintf (strName, sizeof (strName), "[Undefined name(%s:%d)]", type, value);
        return strName;
    }

    if (value >= (sizeof (name_list->name_list) / sizeof (name_list->name_list[0])))
    {
        snprintf (strName, sizeof (strName), "[Unknown name(%s:%d)]", type, value);
        return strName;
    }

    snprintf (strName, sizeof (strName), "%s(%d)", name_list->name_list[value], value);
    return strName;
}
