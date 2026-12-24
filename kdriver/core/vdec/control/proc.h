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

#ifndef _CTRL_PROC_H_
#define _CTRL_PROC_H_

#include <linux/proc_fs.h>

extern struct proc_dir_entry *vdec_proc_root_entry;

int init_proc(void);
void cleanup_proc(void);

#endif /* _CTRL_PROC_H_ */
