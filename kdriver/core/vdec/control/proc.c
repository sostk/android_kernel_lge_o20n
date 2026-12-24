/*
 * SIC LABORATORY, LG ELECTRONICS INC., SEOUL, KOREA
 * Copyright(c) 2020 by LG Electronics Inc.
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
#include <linux/seq_file.h>
#include <linux/version.h>
#include <linux/file.h>
#include <linux/fs.h>
#include <linux/uaccess.h>

#include "log.h"
#include "control.h"
#include "proc.h"
#include "feeddump.h"
#include "debug.h"
#include "helper.h"

logm_define(ctrl_proc, log_level_warning);

extern struct mutex control_list_lock;
extern struct list_head control_list;

static struct proc_dir_entry *feeddump_proc_entry;
static struct proc_dir_entry *ctrl_proc_entry;
static struct proc_dir_entry *debug_proc_entry;
static struct proc_dir_entry *status_proc_entry;

#define CTRL_DPRINT(format, args...) seq_printf(file, format, ##args)
void status_proc_stat(struct seq_file *file)
{
	struct list_head *now;
	unsigned int average_dec_time = 0;
	unsigned long long diff_time;
	unsigned long long consumed_in_a_second;

	mutex_lock(&control_list_lock);
	list_for_each (now, &control_list) {
		control_t *control = list_entry(now, control_t, list);
		if (control) {
			diff_time =
					GET_DIFF(control->di.total_played_time, get_jiffies_64());
			do_div(diff_time, 100);
			consumed_in_a_second = control->di.total_consumed_size;
			if (diff_time > 0)
				do_div(consumed_in_a_second, diff_time);
			if (control->di.displayed_pic > 0) {
				average_dec_time = control->di.total_decoding_time /
								   (control->di.displayed_pic * 90);
			}
			CTRL_DPRINT("\n");
			CTRL_DPRINT("Channel ID, State            : %d, %s\n", control->id,
						get_state_str(control->state));
			CTRL_DPRINT("Total Playing Time           : %lld second\n",
						diff_time);
			CTRL_DPRINT("Codec Name                   : %s\n",
						control->di.codec);
			CTRL_DPRINT("Resolution                   : %dx%d\n",
						control->di.width, control->di.height);
			CTRL_DPRINT("Framerate, Display Scantype  : %2d.%2d%s\n",
						control->di.framerate / 100,
						control->di.framerate % 100, control->di.interlaced);
			CTRL_DPRINT("CPB Base / Size              : 0x%X / %d bytes\n",
						control->oi.cpb_addr, control->oi.cpb_size);
			CTRL_DPRINT("AUIB remained (CPB depth)    : %d (%d bytes)\n",
						ves_auib_num_active(control->oi.ves),
						ves_cpb_get_used_buffer(control->oi.ves));
			CTRL_DPRINT("CPB Read Pointer             : 0x%X\n",
						control->last_feed_ptr);
			CTRL_DPRINT("Decoder Read Pointer         : 0x%X\n",
						control->prev_read_ptr);
			CTRL_DPRINT("Decoder Remained ES          : %d bytes\n",
						GET_DIFF(control->last_feed_ptr,
								 control->prev_read_ptr));
			CTRL_DPRINT("DQ occupied / DPB total / fullness  : %d / %d / %d\n",
						control->num_of_dq_occupied, control->num_of_dpb,
						control->dpb_full);
			CTRL_DPRINT("DPB state(*:dec,#:dis,-:emp) : %s\n",
						control->di.dpb_state);
			if (control->use_pts) {
				CTRL_DPRINT("Last Report PTS               :%u\n",
							control->di.last_reported_pts);
			} else {
				CTRL_DPRINT("Last Report Timestamp         :%llu\n",
							control->di.last_reported_ts);
			}
			CTRL_DPRINT("Consumed ES                  : %lld bytes/second\n",
						consumed_in_a_second);
			CTRL_DPRINT("Average Decoding Time        : %d milli scond/frame\n",
						average_dec_time);
			CTRL_DPRINT("Total Consumed / Displayed   : %d / %d\n",
						control->di.total_consumed_au,
						control->di.total_displayed_pic);
			CTRL_DPRINT("Total Displayed with Errors  : %d\n",
						control->di.num_of_decoded_with_errors);
			CTRL_DPRINT("starved:%d flushed:%d feed_eos:%d \n",
						control->starved, control->flushed, control->feed_eos);
			CTRL_DPRINT("output_empty:%d skip_input:%d last_nal_fed:%d \n",
						control->output_empty, control->skip_input,
						control->last_nal_fed);
			CTRL_DPRINT("frame_cleared:%d force_schedule:%d\n",
						control->frame_cleared, control->force_schedule);
			CTRL_DPRINT("\n");
		} else {
			logm_warning(ctrl_proc, "control null\n");
		}
	}
	mutex_unlock(&control_list_lock);
}

static int status_proc_show(struct seq_file *file, void *data)
{
	status_proc_stat(file);

	return 0;
}

static int status_proc_open(struct inode *inode, struct file *file)
{
	int ret;

	ret = single_open(file, status_proc_show, NULL);

	return ret;
}

static int status_proc_release(struct inode *inode, struct file *file)
{
	int ret;

	ret = single_release(inode, file);

	return ret;
}

static struct file_operations status_proc_fops = {
	.open = status_proc_open,
	.read = seq_read,
	.release = status_proc_release,
};

static int debug_proc_show(struct seq_file *file, void *data)
{
	CTRL_DPRINT("\n\n");
	CTRL_DPRINT(
			"0                          :>>>>> Feeddump Ctrl Menu <<<<<\n\n");
	CTRL_DPRINT(
			"  c <0:disable,1:enable>   :enable/disable command dump [default:enabled]\n");
	CTRL_DPRINT(
			"1                          :>>>>> Debug Control Menu <<<<<\n\n");
	CTRL_DPRINT(
			"  f <codec_type>           :forced define video codec type(VDEC_CODEC_T)\n");
	CTRL_DPRINT("Usage: echo <Menu> <opt> <arg>\n");
	return 0;
}

static int debug_proc_open(struct inode *inode, struct file *file)
{
	int ret;

	ret = single_open(file, debug_proc_show, NULL);

	return ret;
}

static void debug_proc_parse_command(unsigned int param, char *buf[])
{
	unsigned int command_type;

	command_type = simple_strtol(buf[0], NULL, 0);

	switch (command_type) {
	case 0:
		feeddump_debug(param, buf);
		break;
	case 1:
		debug_ctrl_command(param, buf);
		break;
	default:
		logm_warning(ctrl_proc, "error: unknown command\n");
		break;
	}
}

static ssize_t debug_proc_write(struct file *file, const char __user *buf,
								size_t size, loff_t *off)
{
	unsigned int n = 0;
	char tmp[64], *t, *param[10];

	if (size == 0)
		return 0;

	/* we only allow single write */
	if (*off != 0)
		return -EINVAL;

	if (size > sizeof(tmp) - 1) {
		logm_warning(ctrl_proc, "too long string \n");
		return -EINVAL;
	}
	if (copy_from_user(tmp, buf, size) > 0)
		return -EFAULT;
	tmp[size - 1] = 0;
	t = tmp;
	while (t != NULL && n < ARRAY_SIZE(param)) {
		param[n++] = strsep(&t, " \t");
	}

	if (n > 2)
		debug_proc_parse_command(n, param);

	return size;
}

static int debug_proc_release(struct inode *inode, struct file *file)
{
	int ret;

	ret = single_release(inode, file);

	return ret;
}

static struct file_operations debug_proc_fops = {
	.open = debug_proc_open,
	.read = seq_read,
	.write = debug_proc_write,
	.llseek = seq_lseek,
	.release = debug_proc_release,
};

static struct file_operations feeddump_fops = {
	.open = feeddump_open,
	.read = feeddump_read,
	.write = feeddump_write,
	.release = feeddump_release,
};

int init_proc(void)
{
	if (vdec_proc_root_entry == NULL) {
		logm_warning(ctrl_proc, "vdec proc root entry is null \n");
		return -1;
	}

	feeddump_proc_entry =
			proc_create("feeddump", 0640, vdec_proc_root_entry, &feeddump_fops);
	if (!feeddump_proc_entry) {
		logm_warning(ctrl_proc, "feeddump create failed\n");
		return -1;
	}

	ctrl_proc_entry = proc_mkdir("control", vdec_proc_root_entry);
	debug_proc_entry =
			proc_create("debug", 0640, ctrl_proc_entry, &debug_proc_fops);
	if (!debug_proc_entry) {
		logm_warning(ctrl_proc, "debug proc create failed\n");
		return -1;
	}

	status_proc_entry =
			proc_create("status", 0440, ctrl_proc_entry, &status_proc_fops);
	if (!status_proc_entry) {
		logm_warning(ctrl_proc, "status proc create failed\n");
		return -1;
	}

	return 0;
}

void cleanup_proc(void)
{
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3, 10, 0))
	struct proc_dir_entry *vdec_proc_root_entry = ctrl_proc_entry->parent;

	remove_proc_entry("status", ctrl_proc_entry);
	remove_proc_entry("debug", ctrl_proc_entry);
	remove_proc_entry("control", vdec_proc_root_entry);
	remove_proc_entry("feeddump", vdec_proc_root_entry);
#else
	proc_remove(status_proc_entry);
	proc_remove(debug_proc_entry);
	proc_remove(ctrl_proc_entry);
	proc_remove(feeddump_proc_entry);
#endif
}
