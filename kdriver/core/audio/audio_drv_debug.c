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

#ifdef KDRV_CONFIG_PM           // added by SC Jung for quick booting
#include <linux/platform_device.h>
#endif

#include "os_util.h"
#include "base_device.h"

#include "debug_util.h"
#include "audio_cfg.h"
#include "audio_drv.h"
#include "sys_regs.h"           //for CTOP CTRL Reg. map

#include "audio_imc_func.h"
#include "audio_buffer.h"

#include "audio_drv_master.h"
#include "audio_drv_manager.h"
#include "audio_drv_decoder.h"
#include "audio_drv_renderer.h"
#include "audio_drv_capturer.h"
#include "audio_drv_encoder.h"

#include "audio_drv_aad.h"
#include "audio_drv_debug.h"
#include "audio_drv_hal_mixedIP.h"
#include "audio_drv_hal.h"

#include "buffer/adec_buf_monitor.h"

/*----------------------------------------------------------------------------------------
	Extern Variables
----------------------------------------------------------------------------------------*/
extern LX_AUD_KDRV_T g_AudKdrv;
extern AUD_MASTER_INFO_T _gMasterInfo;
extern UINT32 g_audModIpcPrint;
extern UINT32 g_audIpcPrintCheckErrorFlag;
extern UINT32 g_DuringReset;
extern BOOLEAN g_bEnableDecErrorCb;

UINT8 *strCodec[LX_AUD_CODEC_MAX] = {
    "AUD_CODEC_UNKNOWN",        ///< 0
    "AUD_CODEC_PCM",            ///< 1
    "AUD_CODEC_AC3",            ///< 2(AC3, E-AC3(DD+))
    "AUD_CODEC_AAC",            ///< 3(AAC, HE-AAC)
    "AUD_CODEC_DRA",            ///< 4
    "AUD_CODEC_MP3",            ///< 5
    "AUD_CODEC_WMA_PRO",        ///< 6
    "AUD_CODEC_DTS_M6",         ///< 7
    "AUD_CODEC_VORBIS",         ///< 8(OGG)
    "AUD_CODEC_AMR_WB",         ///< 9
    "AUD_CODEC_AMR_NB",         ///< 10
    "AUD_CODEC_ADPCM",          ///< 11
    "AUD_CODEC_RA8",            ///< 12
    "AUD_CODEC_FLAC",           ///< 13
    "AUD_CODEC_OPUS",           ///< 14
    "AUD_CODEC_AAC_ENC",        ///< 15
    "AUD_CODEC_AC3_ENC",        ///< 16
    "AUD_CODEC_AAC_BYPASS",     ///< 17 Virtual Codec Name
    "AUD_CODEC_AC3_IEC60958",   ///< 18(AC3 HDMI, IEC60958), Virtual Codec Name
    "AUD_CODEC_DTS_CD",         ///< 19(DTS HDMI), Virtual Codec Name
};

UINT8 *strInput[LX_AUD_INPUT_MAX] = {
    "AUD_INPUT_NONE",           ///< 0,
    "AUD_INPUT_TP0",            ///< 1,
    "AUD_INPUT_TP1",            ///< 2,
    "AUD_INPUT_SIF",            ///< 3,
    "AUD_INPUT_ADC",            ///< 4,
    "AUD_INPUT_HDMI0",          ///< 5,
    "AUD_INPUT_HDMI1",          ///< 6,
    "AUD_INPUT_HDMI2",          ///< 7,
    "AUD_INPUT_HDMI3",          ///< 8,
    "AUD_INPUT_I2S",            ///< 9,
    "AUD_INPUT_SYSTEM",         ///< 10,
    "AUD_INPUT_SYSTEM_CLIP",    ///< 11,
};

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
