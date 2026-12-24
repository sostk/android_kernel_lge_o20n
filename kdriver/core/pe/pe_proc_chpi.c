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
#define PE_PROC_CHPI_PATH		"/proc/lg/pe/chip_info_dbg"

/* ver, yyyy/mm/dd/hh:mm */
#define PE_PROC_CHPI_VER		"2020/05/20/19:20"

/*----------------------------------------------------------------------------------------
	Macro Definitions
----------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------
	Type Definitions
----------------------------------------------------------------------------------------*/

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
static UINT32 _g_pe_proc_chpi_val[4];

/*========================================================================================
	Implementation Group
========================================================================================*/
static int pe_proc_chpi_show_version(struct seq_file *m)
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

	seq_printf(m, "dbg version=%s\n", PE_PROC_CHPI_VER);
	seq_printf(m, "---- menu ----\n");
	seq_printf(m, "usage : echo [opt0] [opt1] [opt2] > %s\n",PE_PROC_CHPI_PATH);
	seq_printf(m, "info only                 : echo 0 > %s\n",PE_PROC_CHPI_PATH);
	seq_printf(m, "read register number      : echo 1 0x95e3c000 50 > %s\n",PE_PROC_CHPI_PATH);
	seq_printf(m, "block settings(buf1,4)    : echo 2 0 0xff > %s\n",PE_PROC_CHPI_PATH);
	seq_printf(m, "block settings(buf2,5)    : echo 2 1 0xff > %s\n",PE_PROC_CHPI_PATH);

	return 0;
}

static int pe_proc_chpi_show_status(struct seq_file *m)
{
	int cmd[4],size;
	if (!m)	return 0;

	seq_printf(m, "---- curr ----\n");
	seq_printf(m, "[0]:%d, [1]:0x%08x(%d), [2]:0x%08x(%d)\n",\
		_g_pe_proc_chpi_val[0],_g_pe_proc_chpi_val[1],_g_pe_proc_chpi_val[1],_g_pe_proc_chpi_val[2],_g_pe_proc_chpi_val[2]);

	size = (int)(sizeof(int)*4);

	seq_printf(m, "---- info ----\n");
	cmd[0] = 6;
	cmd[1] = 0;
	cmd[2] = 0;
	cmd[3] = 0;
	pe_proc_dbg_printmisctable(2,cmd,size,m);

	seq_printf(m, "---- cmd result ----\n");
	if (_g_pe_proc_chpi_val[0]!=0)
	{
		cmd[0] = 6;
		cmd[1] = (int)_g_pe_proc_chpi_val[0];
		cmd[2] = (int)_g_pe_proc_chpi_val[1];
		cmd[3] = (int)_g_pe_proc_chpi_val[2];
		pe_proc_dbg_printmisctable(2,cmd,size,m);
	}

	return 0;
}

static int pe_proc_chpi_show(struct seq_file *m, void *v)
{
	if (!m)	return 0;

	pe_proc_chpi_show_version(m);

	pe_proc_chpi_show_status(m);

    return 0;
}

static int pe_proc_chpi_open(struct inode *inode, struct file *file)
{
	int ret;

	if (!file)	return 0;

	ret = single_open (file, pe_proc_chpi_show, NULL);
	if (ret < 0)
		return ret;

	return ret;
}

static struct file_operations pe_proc_chpi_fops = {
	.open = pe_proc_chpi_open,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = single_release,
};

void pe_proc_chpi_init(struct proc_dir_entry *entry)
{
	if (!entry)
	{
		PE_PRINT_ERROR("entry is not ready\n");
		return;
	}

	proc_create_data("chip_info-status", 0440, entry, &pe_proc_chpi_fops, NULL);

	memset(_g_pe_proc_chpi_val,0,sizeof(_g_pe_proc_chpi_val));

	return;
}

void pe_proc_chpi_func(char *command)
{
	UINT32 val[3] = {0,0,0};

	if (command == NULL)
	{
		printk("usage : echo [opt0] [opt1] [opt2] > %s\n",PE_PROC_CHPI_PATH);
		printk("info only                 : echo 0 > %s\n",PE_PROC_CHPI_PATH);
		printk("read register number      : echo 1 0x95e3c000 50 > %s\n",PE_PROC_CHPI_PATH);
		printk("block settings(buf1,4)    : echo 2 0 0xff > %s\n",PE_PROC_CHPI_PATH);
		printk("block settings(buf2,5)    : echo 2 1 0xff > %s\n",PE_PROC_CHPI_PATH);
		printk("[0]:%d, [1]:0x%08x(%d), [2]:0x%08x(%d)\n",\
			_g_pe_proc_chpi_val[0],_g_pe_proc_chpi_val[1],_g_pe_proc_chpi_val[1],_g_pe_proc_chpi_val[2],_g_pe_proc_chpi_val[2]);
		return;
	}

	sscanf(command," %d",&val[0]);
	switch (val[0])
	{
		case 1:
			sscanf(command," %d 0x%x %d",&val[0],&val[1], &val[2]);
			break;
		case 2:
			sscanf(command," %d %d 0x%x",&val[0],&val[1], &val[2]);
			break;
		default:
			break;
	}
	_g_pe_proc_chpi_val[0] = val[0];
	_g_pe_proc_chpi_val[1] = val[1];
	_g_pe_proc_chpi_val[2] = val[2];

	return;
}

/** @} */

