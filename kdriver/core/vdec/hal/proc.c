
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

/** @file
 *
 * Video decoding driver implementation for VDEC device.
 * VDEC device will teach you how to make device driver with lg115x platform.
 *
 * @author     Junghyun Son(junghyun.son@lge.com)
 * @version    1.0
 * @date       2013.11.20
 * @note       Additional information.
 *
 */

#include <linux/version.h>
#include <linux/proc_fs.h>
#include <linux/module.h>
#include <linux/sched.h>
#include <linux/vmalloc.h>
#include <linux/uaccess.h> // copy_to_user
#include <linux/seq_file.h>

#include "hal/vdec_base.h"
#include "log.h"

logm_define(hal_proc, log_level_warning);

static struct proc_dir_entry *hal_proc_entry;

static void reg_dump(struct seq_file *file, unsigned int addr,
					 unsigned int size)
{
	int i;
	unsigned int *pReg;

	pReg = (unsigned int *)ioremap(addr, size);

	for (i = 0; i < size / 4;) {
		if (i % 4 == 0)
			seq_printf(file, "%08X: ", i * 4 + addr);
		seq_printf(file, " %08X ", pReg[i]);
		i++;
		if (i % 4 == 0)
			seq_printf(file, "\n");
	}

	if (pReg)
		iounmap(pReg);
}

static void reg_write(unsigned int addr, unsigned int value, unsigned int base,
					  unsigned int size)
{
	unsigned int *pReg;

	pReg = (unsigned int *)ioremap(base, size);

	if (pReg) {
		pReg[addr - base] = value;
		iounmap(pReg);
	}
}

static ssize_t parse_command(const char __user *buf, loff_t *off, size_t size,
							 unsigned int *addr, unsigned int *val)
{
	unsigned int n = 0;
	char tmp[64], *t, *param[10];

	if (size == 0)
		return 0;

	/* we only allow single write */
	if (*off != 0)
		return -EINVAL;

	if (size > sizeof(tmp) - 1) {
		logm_warning(hal_proc, "too long string \n");
		return -EINVAL;
	}
	if (copy_from_user(tmp, buf, size) > 0)
		return -EFAULT;
	tmp[size - 1] = 0;
	t = tmp;
	while (t != NULL && n < ARRAY_SIZE(param)) {
		param[n++] = strsep(&t, " \t");
	}

	if (n > 1) {
		*addr = simple_strtoul(param[0], NULL, 0);
		*val = simple_strtoul(param[1], NULL, 0);
	}

	return size;
}

/* hevc */
static void hevc_reg_show(struct seq_file *file)
{
	int i;
	for (i = 0; i < HEVC_NUM_OF_CORE; i++) {
		seq_printf(file, "\nhevc%d \n", i);
		reg_dump(file, HEVC_REG_BASE(i), 0x200);
	}
}

static ssize_t hevc_reg_proc_write(struct file *file, const char __user *buf,
								   size_t size, loff_t *off)
{
	int i;
	unsigned int addr, val;

	size = parse_command(buf, off, size, &addr, &val);

	logm_noti(hal_proc, "addr:%x value:%x \n", addr, val);

	for (i = 0; i < HEVC_NUM_OF_CORE; i++) {
		if (addr >= HEVC_REG_BASE(i) && addr <= HEVC_REG_BASE(i) + 128) {
			reg_write(addr, val, HEVC_REG_BASE(i), 0x200);
			return size;
		}
	}
	return -EINVAL;
}

/* msvc */
static void msvc_reg_show(struct seq_file *file)
{
	seq_printf(file, "\nmsvc \n");
	reg_dump(file, VDEC_REG_MSVC_BASE, 0x200);
}

static ssize_t msvc_reg_proc_write(struct file *file, const char __user *buf,
								   size_t size, loff_t *off)
{
	unsigned int addr, val;

	size = parse_command(buf, off, size, &addr, &val);

	logm_noti(hal_proc, "addr:%x value:%x \n", addr, val);

	if (addr >= VDEC_REG_MSVC_BASE && addr <= VDEC_REG_MSVC_BASE + 896) {
		reg_write(addr, val, VDEC_REG_MSVC_BASE, 0xe00);
		return size;
	}
	return -EINVAL;
}

/* deipc */
static void deipc_reg_show(struct seq_file *file)
{
	int i;
	unsigned int chip, rev, base;

	chip = vdec_chip_rev();
	rev = chip & 0xFF;

	for (i = 0; i < DE_IPC_NUM_OF_CH; i++) {
		VDEC_GET_DE_IF_BASE(rev, i, base);
		seq_printf(file, "\ndeipc%d \n", i);
		reg_dump(file, base, 0x40);
	}
}

static ssize_t deipc_reg_proc_write(struct file *file, const char __user *buf,
									size_t size, loff_t *off)
{
	int i;
	unsigned int addr, val, chip, rev, base;

	size = parse_command(buf, off, size, &addr, &val);

	logm_noti(hal_proc, "addr:%x value:%x \n", addr, val);

	chip = vdec_chip_rev();
	rev = chip & 0xFF;

	for (i = 0; i < DE_IPC_NUM_OF_CH; i++) {
		VDEC_GET_DE_IF_BASE(rev, i, base);
		if (addr >= base && addr <= base + 16) {
			reg_write(addr, val, base, 0x40);
			return size;
		}
	}
	return -EINVAL;
}

/* vsync */
static void vsync_reg_show(struct seq_file *file)
{
	seq_printf(file, "\nsync \n");
	reg_dump(file, VDEC_REG_SYNC_BASE, 0x100);
}

static ssize_t vsync_reg_proc_write(struct file *file, const char __user *buf,
									size_t size, loff_t *off)
{
	unsigned int addr, val;

	size = parse_command(buf, off, size, &addr, &val);

	logm_noti(hal_proc, "addr:%x value:%x \n", addr, val);

	if (addr >= VDEC_REG_SYNC_BASE && addr <= VDEC_REG_SYNC_BASE + 64) {
		reg_write(addr, val, VDEC_REG_SYNC_BASE, 0x100);
		return size;
	}

	return -EINVAL;
}

/* pdec */
static void pdec_reg_show(struct seq_file *file)
{
	int i;
	for (i = 0; i < NUM_OF_PDEC_HW; i++) {
		seq_printf(file, "\npdec%d \n", i);
		reg_dump(file, PDEC_BASE(i), 0x100);
	}
}

static ssize_t pdec_reg_proc_write(struct file *file, const char __user *buf,
								   size_t size, loff_t *off)
{
	int i;
	unsigned int addr, val;

	size = parse_command(buf, off, size, &addr, &val);

	logm_noti(hal_proc, "addr:%x value:%x \n", addr, val);

	for (i = 0; i < NUM_OF_PDEC_HW; i++) {
		if (addr >= PDEC_BASE(i) && addr <= PDEC_BASE(i) + 64) {
			reg_write(addr, val, PDEC_BASE(i), 0x100);
			return size;
		}
	}

	return -EINVAL;
}

/* top */
static void top_reg_show(struct seq_file *file)
{
	seq_printf(file, "\nrc0 \n");
	reg_dump(file, VDEC_REG_RC0_BASE, 0x100);
}

static ssize_t top_reg_proc_write(struct file *file, const char __user *buf,
								  size_t size, loff_t *off)
{
	unsigned int addr, val;

	size = parse_command(buf, off, size, &addr, &val);

	logm_noti(hal_proc, "addr:%x value:%x \n", addr, val);

	if (addr >= VDEC_REG_RC0_BASE && addr <= VDEC_REG_RC0_BASE + 64) {
		reg_write(addr, val, VDEC_REG_RC0_BASE, 0x100);
		return size;
	}
	return -EINVAL;
}

/* all */
static void all_reg_show(struct seq_file *m);

static struct reg {
	const char *name;
	void (*show)(struct seq_file *);
	ssize_t (*write)(struct file *file, const char __user *buf, size_t size,
					 loff_t *off);
	struct proc_dir_entry *entry;
} regs[] = {
	{
			"top",
			top_reg_show,
			top_reg_proc_write,
	},
	{
			"pdec",
			pdec_reg_show,
			pdec_reg_proc_write,
	},
	{
			"vsync",
			vsync_reg_show,
			vsync_reg_proc_write,
	},
	{
			"deipc",
			deipc_reg_show,
			deipc_reg_proc_write,
	},
	{
			"msvc",
			msvc_reg_show,
			msvc_reg_proc_write,
	},
	{
			"hevc",
			hevc_reg_show,
			hevc_reg_proc_write,
	},
	{
			"all",
			all_reg_show,
			NULL,
	},
};

static void all_reg_show(struct seq_file *m)
{
	int a;

	for (a = 0; a < ARRAY_SIZE(regs); a++) {
		regs[a].show(m);
	}
}

static int reg_show(struct seq_file *m, void *data)
{
	struct reg *reg = m->private;

	logm_debug(hal_proc, "type %s\n", reg->name);
	reg->show(m);

	return 0;
}

static int reg_open(struct inode *inode, struct file *file)
{
	int ret;
	struct reg *reg;
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3, 10, 0))
	struct proc_dir_entry *dp;

	dp = PDE(inode);
	reg = dp->data;

#else
	reg = PDE_DATA(inode);
#endif

	ret = single_open(file, reg_show, reg);
	if (ret < 0)
		return ret;

	return ret;
}

static ssize_t reg_proc_write(struct file *file, const char __user *data,
							  size_t size, loff_t *off)
{
	struct reg *reg = ((struct seq_file *)file->private_data)->private;

	if (reg->write)
		return reg->write(file, data, size, off);

	return -EINVAL;
}

static struct file_operations reg_proc_fops = {
	.open = reg_open,
	.read = seq_read,
	.write = reg_proc_write,
	.llseek = seq_lseek,
	.release = single_release,
};

void hal_proc_init(struct proc_dir_entry *vdec_proc_root_entry)
{
	int a;

	if (vdec_proc_root_entry == NULL)
		return;

	hal_proc_entry = proc_mkdir("reg", vdec_proc_root_entry);

	/* make each register file */
	for (a = 0; a < ARRAY_SIZE(regs); a++) {
		regs[a].entry = proc_create_data(regs[a].name, 0640, hal_proc_entry,
										 &reg_proc_fops, &regs[a]);
		if (!regs[a].entry)
			logm_warning(hal_proc, "%s create failed\n", regs[a].name);
	}
}

void hal_proc_cleanup(void)
{
	int a;
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3, 10, 0))
	struct proc_dir_entry *vdec_proc_root_entry = hal_proc_entry->parent;
#endif

	for (a = 0; a < ARRAY_SIZE(regs); a++) {
		remove_proc_entry(regs[a].name, hal_proc_entry);
	}

#if (LINUX_VERSION_CODE < KERNEL_VERSION(3, 10, 0))
	remove_proc_entry("reg", vdec_proc_root_entry);
#else
	proc_remove(hal_proc_entry);
#endif
}
