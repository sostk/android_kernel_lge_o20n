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
 *  proc file for BE device
 *
 *  author		dj911.kim
 *  version		1.0
 *  date		2015.05.28
 *  note		Additional information.
 *
 *  @addtogroup BE
 *	@{
 */


/*----------------------------------------------------------------------------------------
	Control Constants
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	File Inclusions
----------------------------------------------------------------------------------------*/
#include "os_util.h"
#include "proc_util.h"
#include "be_kapi.h"
#include "be_cfg.h"
#include "be_dbg.h"
#include "be_def.h"

#include "be_top_drv.h"
#include "fwl_drv.h"
#include "int_drv.h"
#include "ipc_drv.h"
#include "h3d_drv.h"
#include "frc_drv.h"
#include "led_drv.h"
#include "pwm_drv.h"

#include "ovi_hal.h"
#include "pwm_hal.h"
#include "be_top_hal.h"

/*----------------------------------------------------------------------------------------
	Constant Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------------------*/
enum {
	PROC_ID_AUTHOR	= 0,
	//PROC_ID_STATUS,
	PROC_ID_MAX,
};

enum {
	PROC_MOD_ID_FRC,	/* proc sub_module : FRC */
	PROC_MOD_ID_FWI,	/* proc sub_module : FWI */
	PROC_MOD_ID_PWM,	/* proc sub_module : PWM */
	PROC_MOD_ID_LED,	/* proc sub_module : LED */
	PROC_MOD_ID_TOP,	/* proc sub_module : TOP */
	PROC_MOD_ID_H3D,	/* proc sub_module : H3D */
};

/*----------------------------------------------------------------------------------------
	External Function Prototype Declarations
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	External Variables
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	global Variables
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Static Function Prototypes Declarations
----------------------------------------------------------------------------------------*/
static void _BE_PROC_PrintStatus(struct seq_file *m, void* data);

/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/
OS_PROC_SEQRD_DEFINE_EX(be_status_proc_fops, _BE_PROC_PrintStatus, -1)

static OS_PROC_DESC_TABLE_T _g_be_device_proc_table[] =
{
	{ "author",     PROC_ID_AUTHOR  , OS_PROC_FLAG_READ },
	//{ "status",     PROC_ID_STATUS,   OS_PROC_FLAG_SEQRD, (void*)&be_status_proc_fops },
	{ NULL,         PROC_ID_MAX     , 0 }
};

/* FRC sub_module proc definition */
OS_PROC_SEQRD_DEFINE_EX(be_frc_status_proc_fops, _BE_PROC_PrintStatus, PROC_MOD_ID_FRC)

const static OS_PROC_DESC_TABLE_T _be_frc_proc_table[] = {
    { "status", 0x0, OS_PROC_FLAG_SEQRD, (void*)&be_frc_status_proc_fops },
    { NULL,     0x1, 0 } };

/* FWI sub_module proc definition */
OS_PROC_SEQRD_DEFINE_EX(be_fwi_status_proc_fops, _BE_PROC_PrintStatus, PROC_MOD_ID_FWI)

const static OS_PROC_DESC_TABLE_T _be_fwi_proc_table[] = {
    { "status", 0x0, OS_PROC_FLAG_SEQRD, (void*)&be_fwi_status_proc_fops },
    { NULL,     0x1, 0 } };

/* PWM sub_module proc definition */
OS_PROC_SEQRD_DEFINE_EX(be_pwm_status_proc_fops, _BE_PROC_PrintStatus, PROC_MOD_ID_PWM)

const static OS_PROC_DESC_TABLE_T _be_pwm_proc_table[] = {
    { "status", 0x0, OS_PROC_FLAG_SEQRD, (void*)&be_pwm_status_proc_fops },
    { NULL,     0x1, 0 } };

/* LED sub_module proc definition */
OS_PROC_SEQRD_DEFINE_EX(be_led_status_proc_fops, _BE_PROC_PrintStatus, PROC_MOD_ID_LED)

const static OS_PROC_DESC_TABLE_T _be_led_proc_table[] = {
    { "status", 0x0, OS_PROC_FLAG_SEQRD, (void*)&be_led_status_proc_fops },
    { NULL,     0x1, 0 } };

/* TOP sub_module proc definition */
OS_PROC_SEQRD_DEFINE_EX(be_top_status_proc_fops, _BE_PROC_PrintStatus, PROC_MOD_ID_TOP)

const static OS_PROC_DESC_TABLE_T _be_top_proc_table[] = {
    { "status", 0x0, OS_PROC_FLAG_SEQRD, (void*)&be_top_status_proc_fops },
    { NULL,     0x1, 0 } };

/* H3D sub_module proc definition */
OS_PROC_SEQRD_DEFINE_EX(be_h3d_status_proc_fops, _BE_PROC_PrintStatus, PROC_MOD_ID_H3D)

const static OS_PROC_DESC_TABLE_T _be_h3d_proc_table[] = {
    { "status", 0x0, OS_PROC_FLAG_SEQRD, (void*)&be_h3d_status_proc_fops },
    { NULL,     0x1, 0 } };

static struct proc_dir_entry* be_proc_dir;

/*----------------------------------------------------------------------------------------
	Static Function Implementation
----------------------------------------------------------------------------------------*/
static int	_BE_PROC_SimpleReadProcHandler(UINT32 proc_id, char* buffer)
{
	int		ret;

	switch(proc_id)
	{
		case PROC_ID_AUTHOR:
		{
			ret = snprintf( buffer, 50, "%s\n", "dj911.kim@lge.com" );
		}
		break;

		default:
		{
			ret = snprintf( buffer, 50, "%s(%d)\n", "unimplemented proc", proc_id);
		}
	}

	return ret;
}

static int _BE_PROC_SimpleWriteProcHandler(UINT32 proc_id, char* cmd_buf)
{
	switch(proc_id)
	{
		default: /* do nothing */ break;
	}

	return strlen(cmd_buf);
}

/** print OVI kdriver status
 *
 */
static void _BE_PROC_PrintStatus(struct seq_file *m, void* data)
{
	int mod_id = (int)(uintptr_t)data;

	switch(mod_id)
	{
		case PROC_MOD_ID_FRC: BE_FRC_ProcHandler(BE_FRC_PROC_ID_DETAIL_INFO, m, data); break;
		case PROC_MOD_ID_FWI: BE_FW_ProcHandler (BE_FWI_PROC_ID_DETAIL_INFO, m, data); break;
		case PROC_MOD_ID_PWM: BE_PWM_ProcHandler(BE_PWM_PROC_ID_DETAIL_INFO, m, data); break;
		case PROC_MOD_ID_LED: BE_LED_ProcHandler(BE_LED_PROC_ID_DETAIL_INFO, m, data); break;
		case PROC_MOD_ID_TOP: BE_TOP_ProcHandler(BE_TOP_PROC_ID_DETAIL_INFO, m, data); break;
		case PROC_MOD_ID_H3D: BE_H3D_ProcHandler(BE_H3D_PROC_ID_DETAIL_INFO, m, data); break;

		default: /* do nothing */ break;
	}
}

/*========================================================================================
	Implementation Group
========================================================================================*/

static int vbe_proc_show(struct seq_file *m, void *v)
{
	if (!m)	return 0;

	OVI_HAL_ProcHandler(OVI_HAL_PROC_ID_DISP_OUTPUT_INFO,m,v);
	BE_PWM_HAL_ProcHandler(BE_PWM_PROC_ID_SIMPLE_INFO,m,v);
	BE_TOP_HAL_ProcHandler(BE_TOP_PROC_ID_ORBIT_INFO,m,v);
	BE_TOP_HAL_ProcHandler(BE_TOP_PROC_ID_LSR_INFO,m,v);
	BE_TOP_HAL_ProcHandler(BE_TOP_PROC_ID_GSR_INFO,m,v);
	BE_TOP_HAL_ProcHandler(BE_TOP_PROC_ID_OSDLVL_INFO,m,v);
	BE_TOP_HAL_ProcHandler(BE_TOP_PROC_ID_CPC_INFO,m,v);

    return 0;
}

static int vbe_proc_open(struct inode *inode, struct file *file)
{
	int ret;

	if (!file)	return 0;

	ret = single_open (file, vbe_proc_show, NULL);
	if (ret < 0)
		return ret;

	return ret;
}

static struct file_operations vbe_proc_fops = {
	.open = vbe_proc_open,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = single_release,
};
void	BE_PROC_Init (void)
{
	be_proc_dir = OS_PROC_CreateEntryEx(BE_MODULE, _g_be_device_proc_table, _BE_PROC_SimpleReadProcHandler, _BE_PROC_SimpleWriteProcHandler);

	OS_PROC_CreateEntry("frc", be_proc_dir, (OS_PROC_DESC_TABLE_T*)_be_frc_proc_table, NULL, NULL );
	OS_PROC_CreateEntry("fwi", be_proc_dir, (OS_PROC_DESC_TABLE_T*)_be_fwi_proc_table, NULL, NULL );
	OS_PROC_CreateEntry("pwm", be_proc_dir, (OS_PROC_DESC_TABLE_T*)_be_pwm_proc_table, NULL, NULL );
	OS_PROC_CreateEntry("led", be_proc_dir, (OS_PROC_DESC_TABLE_T*)_be_led_proc_table, NULL, NULL );
	OS_PROC_CreateEntry("top", be_proc_dir, (OS_PROC_DESC_TABLE_T*)_be_top_proc_table, NULL, NULL );
	OS_PROC_CreateEntry("h3d", be_proc_dir, (OS_PROC_DESC_TABLE_T*)_be_h3d_proc_table, NULL, NULL );

	{
		struct proc_dir_entry *proc_vbe;
		struct proc_dir_entry *proc_entry = OS_PROC_GetLinuxTvEntry();

		if (!proc_entry)
		{
			BE_PRINT("proc_entry is not ready\n");
			return;
		}

		proc_vbe = proc_mkdir ("vbe", proc_entry);

		proc_create_data("vbe-status", 0440, proc_vbe, &vbe_proc_fops, NULL);
	}
}

void	BE_PROC_Cleanup (void)
{
	OS_PROC_RemoveEntry(BE_MODULE);
}


/** @} */
