/*
SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
Copyright(c) 1998-2013 by LG Electronics Inc.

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
 *  Linux proc interface for mjpeg device.
 *	MJPEG device will teach you how to make device driver with new platform.
 *
 *  author		youngwoo.jin (youngwoo.jin@lge.com)
 *  version		1.0
 *  date		2011.04.09
 *  note		Additional information.
 *
 *  @addtogroup lg1152_mjpeg
 *	@{
 */

/*-----------------------------------------------------------------------------
	Control Constants
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	File Inclusions
-----------------------------------------------------------------------------*/
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>

#include <asm/io.h>

#include "mjpeg_drv.h"
#include "proc_util.h"
#include "debug_util.h"

#include "sys_io.h"             // for read physical memory

/*-----------------------------------------------------------------------------
	Constant Definitions
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	Macro Definitions
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	Type Definitions
-----------------------------------------------------------------------------*/
enum
{
    PROC_ID_AUTHOR = 0,
    PROC_ID_COMMAND,
    PROC_ID_REG_DUMP,
    PROC_ID_MAX,
};

enum
{
    PROC_MJPEG_REGDUMP = 0x1 << 0,
    PROC_MJPEG_CPBDUMP = 0x1 << 1,
    PROC_MJPEG_DPBDUMP = 0x1 << 2,
};

/*-----------------------------------------------------------------------------
	External Function Prototype Declarations
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	External Variables
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	global Variables
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	Static Function Prototypes Declarations
-----------------------------------------------------------------------------*/
static int mjpeg_dump_open (struct inode *inode, struct file *file);
static int mjpeg_dump_release (struct inode *inode, struct file *file);

/*-----------------------------------------------------------------------------
	Static Variables
-----------------------------------------------------------------------------*/

static struct file_operations proc_regdump_fops = {
    .open = mjpeg_dump_open,
    .read = seq_read,
    .llseek = seq_lseek,
    .release = mjpeg_dump_release,
};

static OS_PROC_DESC_TABLE_T _g_MJPEG_device_proc_table[] = {
    {"author", PROC_ID_AUTHOR, OS_PROC_FLAG_READ},
    {"command", PROC_ID_COMMAND, OS_PROC_FLAG_WRITE},
    {"regdump", PROC_ID_REG_DUMP, OS_PROC_FLAG_SEQRD, &proc_regdump_fops,
     (void *) PROC_MJPEG_REGDUMP},
    {"cpbdump", PROC_ID_REG_DUMP, OS_PROC_FLAG_SEQRD, &proc_regdump_fops,
     (void *) PROC_MJPEG_CPBDUMP},
    {"dpbdump", PROC_ID_REG_DUMP, OS_PROC_FLAG_SEQRD, &proc_regdump_fops,
     (void *) PROC_MJPEG_DPBDUMP},
    {NULL, PROC_ID_MAX, 0}
};

/*========================================================================================
	Implementation Group
========================================================================================*/

/*
 * read_proc implementation of MJPEG device
 *
*/
static int _MJPEG_ReadProcFunction (UINT32 procId, char *buffer)
{
    int ret;

    /* TODO: add your proc_write implementation */
    switch (procId)
    {
        case PROC_ID_AUTHOR:
        {
            ret = sprintf (buffer, "%s\n", "Jihoon Lee (gaius.lee@lge.com)");
        }
            break;

        default:
        {
            ret = sprintf (buffer, "%s(%d)\n", "unimplemented read proc", procId);
        }
    }

    return ret;
}

/*
 * write_proc implementation of MJPEG device
 *
*/
static int _MJPEG_WriteProcFunction (UINT32 procId, char *command)
{
    /* TODO: add your proc_write implementation */
    switch (procId)
    {
        case PROC_ID_COMMAND:
        {
            printk ("command string : %s\n", command);
        }
            break;

        default:
        {
            /* do nothing */
        }
            break;
    }

    return strlen (command);
}

/**
 * initialize proc utility for MJPEG device
 *
 * @see MJPEG_Init
*/
void MJPEG_PROC_Init (void)
{
    OS_PROC_CreateEntryEx (MJPEG_MODULE, _g_MJPEG_device_proc_table,
                           _MJPEG_ReadProcFunction, _MJPEG_WriteProcFunction);
}

/**
 * cleanup proc utility for MJPEG device
 *
 * @see MJPEG_Cleanup
*/
void MJPEG_PROC_Cleanup (void)
{
    OS_PROC_RemoveEntry (MJPEG_MODULE);
}

/** @} */

/** REG DUMP **/
static void mjpeg_dump (const char *title, struct seq_file *m, UINT32 addr, UINT32 size)
{
    UINT32 offset, value;

    seq_printf (m, "%s", title);
    for (offset = 0; offset < size; offset += 4)
    {
        SYS_IO_ReadRegArray (addr + offset, 4, &value);
        if ((offset % 16) == 0)
            seq_printf (m, "\n%04x : ", offset);
        seq_printf (m, "%08x ", value);
    }
    seq_printf (m, "\n\n");
}

static int mjpeg_dump_reg (struct seq_file *m)
{
    UINT32 max_size;
    ULONG base_addr;
    LX_MJPEG_DEF_T *mjpeg_def = NULL;

    mjpeg_def = MJPEG_GetDef ();

    base_addr = (ULONG) mjpeg_def->jpeg_reg_base;
    max_size = 0x120;

    mjpeg_dump ("REGISTER", m, base_addr, max_size);

    return 0;
}

//efine MEMORY_SIZE 0x00100000 // 1MB
#define MEMORY_SIZE 0x00200000  // 2MB

static int mjpeg_dump_cpb (struct seq_file *m)
{
    UINT32 max_size;
    ULONG base_addr_cpb;
    MJPEG_MEM_CFG_T *mjpeg_mem_cfg = &gMemCfgMjpeg;

    base_addr_cpb = (ULONG) mjpeg_mem_cfg->ui32Memory_base;
    max_size = MEMORY_SIZE / 4;

    mjpeg_dump ("CPB", m, base_addr_cpb, max_size);

    return 0;
}

static int mjpeg_dump_dpb (struct seq_file *m)
{
    UINT32 size;
    ULONG base_addr_cpb;
    ULONG base_addr_dpb;
    MJPEG_MEM_CFG_T *mjpeg_mem_cfg = &gMemCfgMjpeg;

    size = MEMORY_SIZE / 4;     // size of CPB & DPB_Y, DPB_Cb, DPB_Cr

    base_addr_cpb = (ULONG) mjpeg_mem_cfg->ui32Memory_base;     // base_addr of cpb
    base_addr_dpb = base_addr_cpb + size;

    mjpeg_dump ("DPB Y", m, base_addr_dpb, size);
    mjpeg_dump ("DPB Cb", m, base_addr_dpb + size, size);
    mjpeg_dump ("DPB Cr", m, base_addr_dpb + (size * 2), size);

    return 0;
}

static int mjpeg_dump_show (struct seq_file *m, void *data)
{
    unsigned long flag = (unsigned long) m->private;

    if (flag & PROC_MJPEG_REGDUMP)
    {
        mjpeg_dump_reg (m);
    }

    if (flag & PROC_MJPEG_CPBDUMP)
    {
        mjpeg_dump_cpb (m);
    }

    if (flag & PROC_MJPEG_DPBDUMP)
    {
        mjpeg_dump_dpb (m);
    }

    return 0;
}

static int mjpeg_dump_open (struct inode *inode, struct file *file)
{
    unsigned long flag;
    int ret;
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3,10,0))
    struct proc_dir_entry *dp;

    dp = PDE (inode);
    flag = dp->data;
#else
    flag = (unsigned long) PDE_DATA (inode);
#endif

    ret = single_open (file, mjpeg_dump_show, (void *) flag);

    return ret;
}

static int mjpeg_dump_release (struct inode *inode, struct file *file)
{
    return single_release (inode, file);
}
