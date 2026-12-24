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
 *  Linux proc interface for pe device.
 *	pe device will teach you how to make device driver with new platform.
 *
 *  author		wonsik.do (wonsik.do@lge.com)
 *  version		1.0
 *  date		2018.05.30
 *  note		Additional information.
 *
 *  @addtogroup lg1150_pe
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
#include <linux/fs.h>
#include <linux/proc_fs.h>
#include "linux/linuxtv-ext-ver.h"
#include "linux/v4l2-ext/v4l2-controls-ext.h"
#include "os_util.h"
#include "proc_util.h"
#include "debug_util.h"
#include "pe_cfg.h"
#include "pe_def.h"
#include "pe_drv.h"
#include "pe_proc_dbg.h"
#include "pe_proc_chpi.h"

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
	PROC_ID_VERSION	= 0,
	PROC_ID_COMMAND,
	PROC_ID_DBG_WRAP_HELP,
	PROC_ID_DBG_WRAP_FUNC,
	PROC_ID_DBG_KDRV_HELP,
	PROC_ID_DBG_KDRV_FUNC,
	PROC_ID_DBG_KHDR_HELP,
	PROC_ID_DBG_KHDR_FUNC,
	PROC_ID_IOCT_BLOCKING,
	PROC_ID_CHIP_INFO_DBG,
	PROC_ID_MAX,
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

/*----------------------------------------------------------------------------------------
	Static Variables
----------------------------------------------------------------------------------------*/
static OS_PROC_DESC_TABLE_T	_g_pe_device_proc_table[] =
{
	{ "version",            PROC_ID_VERSION,            OS_PROC_FLAG_READ  },
	{ "command",            PROC_ID_COMMAND,            OS_PROC_FLAG_WRITE },
	{ "dbg_wrap_help",      PROC_ID_DBG_WRAP_HELP,      OS_PROC_FLAG_READ  },
	{ "dbg_wrap_func",      PROC_ID_DBG_WRAP_FUNC,      OS_PROC_FLAG_WRITE },
	{ "dbg_kdrv_help",      PROC_ID_DBG_KDRV_HELP,      OS_PROC_FLAG_READ  },
	{ "dbg_kdrv_func",      PROC_ID_DBG_KDRV_FUNC,      OS_PROC_FLAG_WRITE },
	{ "dbg_khdr_help",      PROC_ID_DBG_KHDR_HELP,      OS_PROC_FLAG_READ  },
	{ "dbg_khdr_func",      PROC_ID_DBG_KHDR_FUNC,      OS_PROC_FLAG_WRITE },
	{ "ioct_blocking",      PROC_ID_IOCT_BLOCKING,      OS_PROC_FLAG_WRITE },
	{ "chip_info_dbg",      PROC_ID_CHIP_INFO_DBG,      OS_PROC_FLAG_WRITE },
	{ NULL,                 PROC_ID_MAX,                0                  }
};

/*========================================================================================
	Implementation Group
========================================================================================*/
static int pe_proc_show_version(struct seq_file *m)
{
    char chip_name[8];

	if (!m)	return 0;

	seq_printf(m, "version=linuxtv-ext-header ver.%d.%d.%d (submissions/%d)\n",\
		LINUXTV_EXT_VER_MAJOR, LINUXTV_EXT_VER_MINOR, LINUXTV_EXT_VER_PATCH,LINUXTV_EXT_VER_SUBMISSION);

	memset(chip_name,0,8);
	if (PE_KDRV_VER_E60BX)		snprintf(chip_name, 8, "e60b0");
	else if (PE_KDRV_VER_E60AX)	snprintf(chip_name, 8, "e60a0");
	else if (PE_KDRV_VER_O20BX)	snprintf(chip_name, 8, "o20b0");
	else if (PE_KDRV_VER_O20AX)	snprintf(chip_name, 8, "o20a0");
	else if (PE_KDRV_VER_M19)	snprintf(chip_name, 8, "m16p3");
	seq_printf(m, "chip_name=%s\n",chip_name);

	return 0;
}

static int pe_proc_show(struct seq_file *m, void *v)
{
	if (!m)	return 0;

	pe_proc_show_version(m);

	pe_proc_show_status(m);

    return 0;
}

static int pe_proc_open(struct inode *inode, struct file *file)
{
	int ret;

	if (!file)	return 0;

	ret = single_open (file, pe_proc_show, NULL);
	if (ret < 0)
		return ret;

	return ret;
}

static struct file_operations pe_proc_fops = {
	.open = pe_proc_open,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = single_release,
};

/*
 * read_proc implementation of pe device
 *
*/
static int	_PE_ReadProcFunction(	UINT32 procId, char* buffer )
{
	int ret = RET_OK;;

	/* TODO: add your proc_write implementation */
	switch( procId )
	{
		case PROC_ID_VERSION:
		{
			ret = snprintf( buffer, 48, "%s\n", "20190325 14:30" );
		}break;
		case PROC_ID_DBG_WRAP_HELP:
		{
			pe_proc_dbg_wrap_help();
		}break;
		case PROC_ID_DBG_KDRV_HELP:
		{
			pe_proc_dbg_kdrv_help();
		}break;
		case PROC_ID_DBG_KHDR_HELP:
		{
			pe_proc_dbg_khdr_help();
		}break;
		case PROC_ID_IOCT_BLOCKING:
		{
			pe_proc_ioct_blocking(0);
		}break;
		case PROC_ID_CHIP_INFO_DBG:
		{
			pe_proc_chpi_func(0);
		}break;
		default:
		{
			ret = snprintf( buffer, 48, "%s(%d)\n", "unimplemented read proc", procId );
		}break;
	}

	return ret;
}

/*
 * write_proc implementation of pe device
 *
*/
static int _PE_WriteProcFunction( UINT32 procId, char* command )
{
	/* TODO: add your proc_write implementation */
	switch( procId )
	{
		case PROC_ID_COMMAND:
		{
			printk("command string : %s\n", command );
		}break;
		case PROC_ID_DBG_WRAP_FUNC:
		{
			pe_proc_dbg_wrap_func(command);
		}break;
		case PROC_ID_DBG_KDRV_FUNC:
		{
			pe_proc_dbg_kdrv_func(command);
		}break;
		case PROC_ID_DBG_KHDR_FUNC:
		{
			pe_proc_dbg_khdr_func(command);
		}break;
		case PROC_ID_IOCT_BLOCKING:
		{
			pe_proc_ioct_blocking(command);
		}break;
		case PROC_ID_CHIP_INFO_DBG:
		{
			pe_proc_chpi_func(command);
		}break;
		default:
		{
			/* do nothing */
		}break;
	}

	return strlen(command);
}

void	PE_PROC_Init (void)
{
	struct proc_dir_entry *proc_pe;

	proc_pe = OS_PROC_CreateEntryEx ( PE_MODULE, _g_pe_device_proc_table,
											_PE_ReadProcFunction,
											_PE_WriteProcFunction );

	if (!proc_pe)
	{
		PE_PRINT_ERROR("proc_pe is not ready\n");
		return;
	}

	proc_create_data("pe-status", 0440, proc_pe, &pe_proc_fops, NULL);

	pe_proc_chpi_init(proc_pe);

	return;
}

void	PE_PROC_Cleanup (void)
{
	OS_PROC_RemoveEntry( PE_MODULE );
}

/** @} */

