/*
 * SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 * Copyright(c) 2013 by LG Electronics Inc.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#include <linux/proc_fs.h>
#include <linux/module.h>
#include <linux/vmalloc.h>
#include <linux/seq_file.h>
#include <linux/version.h>

#include "hal/vdec_base.h"
#include "ves/ves.h"
#include "ves/ves_auib.h"
#include "ves/ves_cpb.h"
#include "log.h"

static struct proc_dir_entry *ves_proc_entry;
static struct proc_dir_entry *status_proc_entry;

extern struct mutex ves_list_lock;
extern struct list_head ves_list;

#define VES_PROC_PRINT(frm, args...) seq_printf(file, frm, ##args)
static int ves_proc_show(struct seq_file *file, void *data)
{
	char *buf;
	int size = 2048;
	int len = 0;
	ves_t *ves = NULL;
	struct list_head *now;

	buf = vmalloc(size);
	if (buf == NULL) {
		logm_warning(ves, "Can't alloc a buffer in proc\n");
		return 0;
	}

	mutex_lock(&ves_list_lock);

	list_for_each (now, &ves_list) {
		ves = list_entry(now, ves_t, list);

		memset(buf, 0x0, size);
		len = ves_auib_report_status(ves, buf, size);
		if (len > 0) {
			VES_PROC_PRINT("%s", buf);
			VES_PROC_PRINT("\n");
		}

		memset(buf, 0x0, size);
		len = ves_cpb_report_status(ves, buf, size);
		if (len > 0) {
			VES_PROC_PRINT("%s", buf);
			VES_PROC_PRINT("\n");
		}
	}

	vfree(buf);

	mutex_unlock(&ves_list_lock);

	return 0;
}

static int ves_proc_open(struct inode *inode, struct file *file)
{
	int ret;

	ret = single_open(file, ves_proc_show, NULL);

	return ret;
}

static int ves_proc_release(struct inode *inode, struct file *file)
{
	int ret;

	ret = single_release(inode, file);

	return ret;
}

static struct file_operations ves_proc_fops = {
	.open = ves_proc_open,
	.read = seq_read,
	.release = ves_proc_release,
};

void VES_ProcInit(struct proc_dir_entry *vdec_proc_root_entry)
{
	if (vdec_proc_root_entry == NULL)
		return;

	ves_proc_entry = proc_mkdir("ves", vdec_proc_root_entry);
	status_proc_entry =
			proc_create("status", 0440, ves_proc_entry, &ves_proc_fops);
	if (!status_proc_entry)
		logm_warning(ves, "status_proc create failed\n");
}

void VES_ProcCleanup(void)
{
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3, 10, 0))
	struct proc_dir_entry *vdec_proc_root_entry = ves_proc_entry->parent;

	remove_proc_entry("status", ves_proc_entry);
	remove_proc_entry("vdc", vdec_proc_root_entry);
#else
	proc_remove(status_proc_entry); //status
	proc_remove(ves_proc_entry); //vdc
#endif
}
