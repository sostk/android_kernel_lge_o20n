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

#include <linux/vmalloc.h>
#include <linux/uaccess.h>
#include <linux/seq_file.h>
#include <linux/mutex.h>
#include <linux/wait.h>
#include <linux/module.h>
#include <linux/workqueue.h>
#include <linux/kfifo.h>
#include <linux/slab.h>

#include "log.h"
#include "feeddump.h"
#include "control.h"

#define FIFO_MAX 1024

logm_define(feeddump, log_level_warning);

enum _FEED_CMD_STATE {
	FEED_CMD_IDLE,
	FEED_CMD_DUMP_CMD,
};
typedef enum _FEED_CMD_STATE FEED_CMD_STATE_T;

enum _FEED_DUMP_MODE {
	ON,
	O1,
	O2,
};

struct feeddump_buffer {
	unsigned char *data1;
	unsigned char *data2;
	unsigned int size1;
	unsigned int size2;
};
typedef struct feeddump_buffer feeddump_buffer_t;

struct feeddump_chunk {
	union {
		unsigned char *data;
		unsigned int value;
	};
	int size;
};

static int feeddump_dumpcmd = 1;
module_param(feeddump_dumpcmd, int, 0644);

static void _feeddump_worker(struct work_struct *data);

static unsigned char *feeddump_buf;
static int feeddump_buf_size = 4 * 1024 * 1024;
module_param(feeddump_buf_size, int, 0644);
static int feeddump_buf_head, feeddump_buf_tail;
static DEFINE_MUTEX(feeddump_lock);
static DECLARE_WAIT_QUEUE_HEAD(feeddump_wq);
static DECLARE_WORK(feeddump_work, _feeddump_worker);
static DECLARE_KFIFO(feeddump_fifo, struct feeddump_chunk *, FIFO_MAX);

static int feeddump_mode;

extern int ipc_vdec_queue_write(void *src, size_t len);

static void _feeddump_worker(struct work_struct *data)
{
	struct feeddump_chunk *chunk;

	while (kfifo_get(&feeddump_fifo, &chunk)) {
		if (chunk) {
			if (chunk->size == 4)
				ipc_vdec_queue_write(&chunk->value, chunk->size);
			else
				ipc_vdec_queue_write(chunk->data, chunk->size);
			logm_trace(feeddump, "data:%p value:%d size:%d\n", chunk->data,
					   chunk->value, chunk->size);
			kfree(chunk);
		}
	}
}

static int _feeddump_dump(unsigned char *data, int size, int head)
{
	int count1, count2;

	logm_trace(feeddump, "head %d, size %d\n", head, size);

	if (feeddump_mode == ON && head + size > feeddump_buf_size) {
		/* wraped */
		count1 = feeddump_buf_size - head;
		count2 = head + size - feeddump_buf_size;
	} else {
		count1 = size;
		count2 = 0;
	}

	logm_trace(feeddump, "count1 %d, count2 %d\n", count1, count2);

	if (count1) {
		if (feeddump_mode == O2) {
			if (ipc_vdec_queue_write(data, count1))
				feeddump_mode = ON;
		} else if (feeddump_mode == O1) {
			struct feeddump_chunk *chunk = kzalloc(sizeof(*chunk), GFP_KERNEL);
			if (!chunk)
				return -1;
			/* workaround for command */
			if (count1 == 4)
				memcpy(&chunk->value, data, count1);
			else
				chunk->data = data;
			chunk->size = count1;
			kfifo_put(&feeddump_fifo, chunk);
			queue_work(system_highpri_wq, &feeddump_work);
		} else
			memcpy(feeddump_buf + head, data, count1);
	}
	if (count2)
		memcpy(feeddump_buf, data + count1, count2);

	return 0;
}

static int _feeddump_get_buffer_info(ves_t *ves, unsigned int addr,
									 unsigned char *data, int size,
									 feeddump_buffer_t *buffer)
{
	unsigned long cpb_base;
	unsigned char *cpb_base_virt;
	int cpb_size;
	unsigned char *data1, *data2;
	int size1, size2;

	if (buffer == NULL) {
		logm_warning(feeddump, "Oops\n");
		return -1;
	}

	/* get CPB information */
	cpb_base = ves->cpb.base;
	cpb_size = ves->cpb.size;
	cpb_base_virt = ves->cpb.virt_base;
	if (!cpb_base || !cpb_base_virt) {
		logm_warning(feeddump, "Oops\n");
		return -1;
	}

	if (addr) {
		int offset;

		offset = addr - cpb_base;
		if (size + offset > cpb_size) {
			size1 = cpb_size - offset;
			size2 = size - size1;
		} else {
			size1 = size;
			size2 = 0;
		}
		data1 = cpb_base_virt + offset;
		data2 = cpb_base_virt;
		logm_trace(feeddump, "size1 0x%X, size2 0x%X from offset 0x%X(0x%lx)\n",
				   size1, size2, offset, cpb_base);
	} else if (data) {
		data1 = data;
		size1 = size;

		data2 = NULL;
		size2 = 0;

		logm_trace(feeddump, "data %p, size %d from data\n", data, size);
	} else {
		data1 = data2 = NULL;
		size1 = size2 = 0;
	}

	buffer->data1 = data1;
	buffer->data2 = data2;
	buffer->size1 = size1;
	buffer->size2 = size2;

	return 0;
}

int feeddump_dump(ves_t *ves, unsigned int control, unsigned int cmd,
				  unsigned int addr, unsigned char *data, int size)
{
	unsigned char *data1, *data2;
	int head, tail;
	int free;
	int size1, size2;
	int ret = 0;
	feeddump_buffer_t buffer = { 0 };
	mutex_lock(&feeddump_lock);
	if (!feeddump_buf && feeddump_mode == ON)
		goto done;

	if (feeddump_dumpcmd == 0 && cmd != FEED_DATA)
		goto done;

	if (_feeddump_get_buffer_info(ves, addr, data, size, &buffer) != 0)
		goto done;
	else {
		data1 = buffer.data1;
		data2 = buffer.data2;
		size1 = buffer.size1;
		size2 = buffer.size2;
	}

	/* get local temporal buffer information */
	head = feeddump_buf_head;
	tail = feeddump_buf_tail;

	logm_trace(feeddump, "before copy tail %d, head %d, size %d\n", tail, head,
			   size);

	if (feeddump_mode == ON) {
		/* check we have enough free space */
		free = tail - head;
		if (free <= 0) {
			free += feeddump_buf_size;
		}
		logm_trace(feeddump, "free %d\n", free);

		if (free <= size + 12) {
			logm_warning(feeddump, "queue full\n");
			ret = -1;
			goto done;
		}
	}

	if (feeddump_dumpcmd) {
		/* put stream length */
		_feeddump_dump((unsigned char *)&size, 4, head);
		head += 4;
		head %= feeddump_buf_size;

		/* put control ch */
		_feeddump_dump((unsigned char *)&control, 4, head);
		head += 4;
		head %= feeddump_buf_size;

		/* put command */
		_feeddump_dump((unsigned char *)&cmd, 4, head);
		head += 4;
		head %= feeddump_buf_size;
	}

	/* put stream or argument */
	if (size1) {
		_feeddump_dump(data1, size1, head);
		head += size1;
		head %= feeddump_buf_size;
	}
	if (size2) {
		_feeddump_dump(data2, size2, head);
		head += size2;
		head %= feeddump_buf_size;
	}

	/* update head pointer */
	feeddump_buf_head = head;

	wake_up(&feeddump_wq);
	logm_debug(feeddump, "after copy tail %d, head %d, written %d\n", tail,
			   head, size);

done:
	mutex_unlock(&feeddump_lock);

	return ret;
}

int feeddump_open(struct inode *inode, struct file *file)
{
	logm_noti(feeddump, "open..\n");

	mutex_lock(&feeddump_lock);

	INIT_KFIFO(feeddump_fifo);

	mutex_unlock(&feeddump_lock);
	return 0;
}

ssize_t feeddump_read(struct file *file, char __user *data, size_t size,
					  loff_t *off)
{
	int count1, count2;
	int ret;
	int head, tail;
	unsigned char *buf;

	mutex_lock(&feeddump_lock);

	if (!feeddump_buf) {
		/* TODO: use vheap allocator later */
		buf = vmalloc(feeddump_buf_size);
		if (!buf) {
			logm_warning(feeddump, "no memory\n");
			mutex_unlock(&feeddump_lock);
			return -ENOMEM;
		}

		feeddump_buf = buf;
		feeddump_buf_head = feeddump_buf_tail = 0;
	}

	mutex_unlock(&feeddump_lock);

	logm_trace(feeddump, "reading %zu bytes\n", size);

	ret = wait_event_interruptible(feeddump_wq,
								   feeddump_buf_head != feeddump_buf_tail);
	if (ret < 0)
		return ret;

	head = feeddump_buf_head;
	tail = feeddump_buf_tail;

	logm_trace(feeddump, "before copy tail %d, head %d\n", tail, head);

	count1 = head - tail;
	if (count1 < 0)
		count1 += feeddump_buf_size;
	if (count1 > size)
		count1 = size;

	if (tail + count1 > feeddump_buf_size) {
		count2 = tail + count1 - feeddump_buf_size;
		count1 = feeddump_buf_size - tail;
	} else
		count2 = 0;

	if (count1) {
		ret = copy_to_user(data, feeddump_buf + tail, count1);
		if (ret)
			return -EFAULT;
	}

	if (count2) {
		ret = copy_to_user(data + count1, feeddump_buf, count2);
		if (ret)
			return -EFAULT;
	}

	tail += count1 + count2;
	tail %= feeddump_buf_size;
	feeddump_buf_tail = tail;

	logm_debug(feeddump, "after copy tail %d, head %d, read %d\n", tail, head,
			   count1 + count2);

	return count1 + count2;
}

ssize_t feeddump_write(struct file *file, const char __user *data, size_t size,
					   loff_t *off)
{
	char tmp[64];

	if (size <= 0 || size > sizeof(tmp) - 1 || *off)
		return -EINVAL;
	if (copy_from_user(tmp, data, size) > 0)
		return -EFAULT;

	tmp[size - 1] = 0;

	feeddump_mode = simple_strtol(tmp, NULL, 0);

	return size;
}

int feeddump_release(struct inode *inode, struct file *file)
{
	logm_noti(feeddump, "close feeddump\n");

	mutex_lock(&feeddump_lock);
	if (feeddump_buf) {
		vfree(feeddump_buf);
		feeddump_buf = NULL;
	}
	mutex_unlock(&feeddump_lock);

	return 0;
}

static FEED_CMD_STATE_T _feeddump_parse_cmd_state(char param)
{
	FEED_CMD_STATE_T state = FEED_CMD_IDLE;

	switch (param) {
	case 'c': /* fall-through */
	case 'C':
		logm_debug(feeddump, "cmd dump\n");
		state = FEED_CMD_DUMP_CMD;
		break;
	default:
		break;
	}

	return state;
}

void feeddump_debug(unsigned int count, char *buf[])
{
	unsigned int i;
	FEED_CMD_STATE_T cur_state = FEED_CMD_IDLE;

	for (i = 0; i < count; i++) {
		unsigned int param = simple_strtoul(buf[i], NULL, 0);
		switch (cur_state) {
		case FEED_CMD_IDLE:
			cur_state = _feeddump_parse_cmd_state(*buf[i]);
			break;
		case FEED_CMD_DUMP_CMD:
			logm_debug(feeddump, "dump cmd? %d\n", param);
			feeddump_dumpcmd = param;
			cur_state = FEED_CMD_IDLE;
			break;
		default:
			logm_warning(feeddump, "%d: state error? %d \n", i, cur_state);
			break;
		}
	}
}
