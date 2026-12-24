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

#ifndef _FEEDDUMP_H_
#define _FEEDDUMP_H_

#include "ves/ves.h"

#define FSTR(s0, s1, s2, s3) ((s0 << 0) | (s1 << 8) | (s2 << 16) | (s3 << 24))

enum _FEEDDUMP_CMD {
	FEED_DATA = 0,
	FEED_CMD_FLUSH = FSTR('F', 'L', 'S', 'H'),
	FEED_CMD_SCAN_ALL = FSTR('S', 'C', 'N', 'A'),
	FEED_CMD_SCAN_I = FSTR('S', 'C', 'N', 'I'),
	FEED_CMD_SKIP_B = FSTR('S', 'K', 'P', 'B'),
	FEED_CMD_SKIP_DISH = FSTR('S', 'K', 'P', 'D'),
	FEED_CMD_OPEN = FSTR('O', 'P', 'E', 'N'),
	FEED_CMD_CLOSE = FSTR('C', 'L', 'O', 'S'),
	FEED_TIMESTAMP = FSTR('T', 'I', 'M', 'E'),
	FEED_CMD_EOS = FSTR('E', 'O', 'S', 'D'),
	FEED_CMD_INVALID,
};
typedef enum _FEEDDUMP_CMD FEEDDUMP_CMD_T;

int feeddump_dump(ves_t *ves, unsigned int control, unsigned int cmd,
				  unsigned int addr, unsigned char *data, int size);
int feeddump_open(struct inode *inode, struct file *file);
ssize_t feeddump_read(struct file *file, char __user *data, size_t size,
					  loff_t *off);
ssize_t feeddump_write(struct file *file, const char __user *data, size_t size,
					   loff_t *off);
int feeddump_release(struct inode *inode, struct file *file);
void feeddump_debug(unsigned int count, char *buf[]);

#endif /* _FEEDDUMP_H_ */
