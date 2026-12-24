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
#include <linux/ioport.h>       /**< For request_region, check_region etc */
#include <linux/rmap.h>
#include <linux/kthread.h>
#include <asm/io.h>                     /**< For ioremap_nocache */
#include <asm/memory.h>
#include <asm/uaccess.h>
#include <linux/poll.h>
#include <linux/version.h>


#include <linux/list.h>

#include "os_util.h"
#include "base_device.h"

#include "debug_util.h"
#include "audio_cfg.h"
#include "audio_drv.h"
#include "audio_drv_manager.h"

#include "common/adec_config.h"


/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/


#define FINDMOD_STATE_MAX   4
/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
	External Function Prototype Declarations
----------------------------------------------------------------------------------------*/

extern struct device_desc *AUDIO_RM_GetDevDesc (LX_AUD_DEV_TYPE_T type);
extern struct list_head audio_mod_list;

/*----------------------------------------------------------------------------------------
	External Variables
----------------------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/

UINT8 *modStatusStr[AUD_STATUS_MAX] =   // device node(D) and module(M)
{
    "NONE",
    "INIT ",                    //56
    "START",                    //56
    "STOP",
    "FLUSH",
};

/**
 * Show alloc information of Device and Module
 *
 * @param 	: none
 * @return 	if succeeded -RET_OK , else - .
 * @see
 */

static void AUDIO_UpdateAllocInfo (void)
{
#if 1
    SINT32 i, j, k;

    AUD_DEV_INFO_T *pDevInfo = NULL;
    AUD_MOD_INFO_T *pModInfo = NULL;

    struct device_desc *desc;
    struct list_head *pos, *n;

    char strsum[25];
    char *tstrsum;
    char instr[8];
    char i_instr[8];
    char *tinstr;
    char outstr[8];
    char i_outstr[8];
    char *toutstr;

    char used[25];
    used[0] = '-';
    used[1] = '-';
    used[2] = '\0';

    strsum[0] = '\0';

    tstrsum = kzalloc ((32 * 8 + 1), GFP_KERNEL);
    if (!tstrsum)
    {
        AUD_KDRV_ERROR ("tstrsum is not allocated.\n");
        return;
    }
    tinstr = kzalloc ((32 * 8 + 1), GFP_KERNEL);
    if (!tinstr)
    {
        AUD_KDRV_ERROR ("tinstr is not allocated.\n");
        kfree (tstrsum);
        return;
    }
    toutstr = kzalloc ((32 * 8 + 1), GFP_KERNEL);
    if (!toutstr)
    {
        AUD_KDRV_ERROR ("toutstr is not allocated.\n");
        kfree (tstrsum);
        kfree (tinstr);
        return;
    }

    AUD_KDRV_PRINTF ("\n");
    AUD_KDRV_PRINTF
        ("========================================================= DEV INFO =======================================================\n");
    strsum[0] = '\0';
    tstrsum[0] = '\0';
    for (i = LX_AUD_DEV_TYPE_DEC; i < LX_AUD_DEV_TYPE_MAX; i++)
    {
        desc = AUDIO_RM_GetDevDesc (i);
        if (!desc)
        {
            AUD_KDRV_PRINTF ("unknown device type. %d\n", i);
            continue;
        }

        list_for_each_safe (pos, n, &(desc->devices))
        {
            k = 0;
            pDevInfo = list_entry (pos, struct aud_dev_info, list);
            if (pDevInfo->numMod > 0)
            {
                for (j = 0; j < MAX_OWN_MODULE; j++)
                {
                    if (pDevInfo->pModInfo[j] == NULL)
                        continue;

                    if (pDevInfo->pModInfo[j]->mod != ADEC_MODULE_NOT_DEF)
                    {
                        if (k == 8)
                        {
                            AUD_KDRV_PRINTF ("[%9s] : %s\n", pDevInfo->name, tstrsum);
                            strsum[0] = '\0';
                            tstrsum[0] = '\0';
                        }
                        else if ((k % 8) == 0 && (k > 8))
                        {
                            AUD_KDRV_PRINTF ("            : %s\n", tstrsum);
                            strsum[0] = '\0';
                            tstrsum[0] = '\0';
                        }
                        snprintf (strsum, sizeof (strsum), "[%9s] ",
                            pDevInfo->pModInfo[j]->modName);
                        strcat (tstrsum, strsum);
                        k++;
                    }
                }

                if (k < 8)
                {
                    AUD_KDRV_PRINTF ("[%9s] : %s\n", pDevInfo->name, tstrsum);
                    strsum[0] = '\0';
                    tstrsum[0] = '\0';
                }
                else
                {
                    AUD_KDRV_PRINTF ("            : %s\n", tstrsum);
                    strsum[0] = '\0';
                    tstrsum[0] = '\0';
                }
            }
        }
    }
    AUD_KDRV_PRINTF
        ("==========================================================================================================================\n");
    for (i = LX_AUD_DEV_TYPE_DEC; i < LX_AUD_DEV_TYPE_MAX; i++)
    {
        desc = AUDIO_RM_GetDevDesc (i);
        if (!desc)
        {
            AUD_KDRV_PRINTF ("unknown device type. %d\n", i);
            continue;
        }

        list_for_each_safe (pos, n, &(desc->devices))
        {
            pDevInfo = list_entry (pos, struct aud_dev_info, list);

            instr[0] = '\0';
            i_instr[0] = '\0';
            tstrsum[0] = '\0';

            for (j = 0; j < MAX_OWN_MODULE; j++)
            {
                if (pDevInfo->pModInfo[j] != NULL)
                {
                    if (pDevInfo->pModInfo[j]->mod != ADEC_MODULE_NOT_DEF)
                    {
                        sprintf (instr, "%8x", pDevInfo->pModInfo[j]->mod);
                        sprintf (i_instr, "%8s:", instr);
                        strcat (tstrsum, i_instr);
                    }
                }
            }

            if (pDevInfo->dev != LX_AUD_DEV_NONE)
            {
                AUD_KDRV_PRINTF
                    ("[%9s:%x] : modNum:%2d head[%9s] tail[%9s] own[%s]\n",
                    pDevInfo->name, pDevInfo->dev, pDevInfo->numMod,
                    pDevInfo->pHeadMod->modName, pDevInfo->pTailMod->modName, tstrsum);
            }
        }
    }

    AUD_KDRV_PRINTF
        ("========================================================= MOD INFO =======================================================\n");
    for (i = ADEC_MOD_TYPE_SOURCE; i < ADEC_MOD_TYPE_MAX; i++)
    {
        list_for_each_entry (pModInfo, &audio_mod_list, list)
        {
            if (pModInfo->modType != i)
                continue;

            instr[0] = '\0';
            i_instr[0] = '\0';
            tinstr[0] = '\0';
            outstr[0] = '\0';
            i_outstr[0] = '\0';
            toutstr[0] = '\0';
            strsum[0] = '\0';
            tstrsum[0] = '\0';

            for (j = 0; j < MAX_IN_PORT; j++)
            {
                if (pModInfo->inPort[j].mod != ADEC_MODULE_NOT_DEF)
                {
                    sprintf (instr, "%8x", pModInfo->inPort[j].mod);
                    sprintf (i_instr, "%8s", instr);
                    strcat (tinstr, i_instr);
                }
            }

            for (j = 0; j < MAX_OUT_PORT_CONNECT; j++)
            {
                if (pModInfo->outPort[j].mod != ADEC_MODULE_NOT_DEF)
                {
                    sprintf (outstr, "%8x", pModInfo->outPort[j].mod);
                    sprintf (i_outstr, "%8s", outstr);
                    strcat (toutstr, i_outstr);
                }
            }

            instr[0] = '\0';
            i_instr[0] = '\0';

            sprintf (instr, "%2x", pModInfo->mod);
            sprintf (i_instr, "%2s", (pModInfo->mod != ADEC_MODULE_NOT_DEF) ? instr : strsum);

            if (pModInfo->allocated == TRUE)
            {
                AUD_KDRV_PRINTF ("[%10s:%3d:%3x:%5s]Dev%x I[%s]O[%s]\n",
                    pModInfo->modName, pModInfo->mod, pModInfo->mod,
                    modStatusStr[pModInfo->status], pModInfo->dev, tinstr, toutstr);
            }
        }
    }
    AUD_KDRV_PRINTF
        ("==========================================================================================================================\n");
    kfree (tstrsum);
    kfree (tinstr);
    kfree (toutstr);
#else
    printk ("implementing...\n");
#endif
}

void AUDIO_UpdateConnectionInfo (void)
{
    AUDIO_UpdateAllocInfo ();
}


/**
 * show Audio Device Manager Information for debug
 * @see
*/
void AUDIO_ShowDevManInfo (void)
{
#if 1
    SINT32 i;
    AUD_DEV_INFO_T *pDevInfo = NULL;
    AUD_MOD_INFO_T *pModInfo = NULL;
    struct device_desc *desc;
    struct list_head *pos, *n;

    for (i = LX_AUD_DEV_TYPE_DEC; i < LX_AUD_DEV_TYPE_MAX; i++)
    {
        desc = AUDIO_RM_GetDevDesc (i);
        if (!desc)
        {
            AUD_KDRV_PRINTF ("unknown device type. %d\n", i);
            continue;
        }

        list_for_each_safe (pos, n, &(desc->devices))
        {
            pDevInfo = list_entry (pos, struct aud_dev_info, list);
            if (pDevInfo == NULL)
                continue;
            AUD_KDRV_PRINTF ("dev(%x) devType(%d) index(%d)\n", pDevInfo->dev, pDevInfo->devType,
                pDevInfo->index);
        }
    }

    for (i = 1; i < ADEC_MODULE_MAX; i++)
    {
        pModInfo = AUDIO_RM_GetModuleInfo (i);
        if (pModInfo == NULL)
            continue;
        AUD_KDRV_PRINTF
            ("mod(%d) modType(%d) coreType(%d) allocated(%d) numInPort(%d) numOutPort(%d)\n",
            pModInfo->mod, pModInfo->modType, pModInfo->coreType, pModInfo->allocated,
            pModInfo->numInPort, pModInfo->numOutPort);
    }
#else
    printk ("impleminting..\n");
#endif
}
