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

#ifndef _CTRL_DEBUG_H_
#define _CTRL_DEBUG_H_

#include "control.h"

enum _DEBUG_CTRL_TYPE {
	DEBUG_CTRL_NONE,
	DEBUG_CTRL_FORCE_CODEC_TYPE,
	DEBUG_CTRL_STEP_COUNT,
};
typedef enum _DEBUG_CTRL_TYPE DEBUG_CTRL_TYPE_T;

enum _DEBUG_CTRL_CMD {
	DEBUG_CTRL_CMD_IDLE,
	DEBUG_CTRL_CMD_FORCE_CODEC,
};
typedef enum _DEBUG_CTRL_CMD DEBUG_CTRL_CMD_T;

int debug_ctrl_get_value(DEBUG_CTRL_TYPE_T type);
int debug_ctrl_set_value(DEBUG_CTRL_TYPE_T type, int value);
void debug_ctrl_command(unsigned int count, char *buf[]);

#endif /* _CTRL_DEBUG_H_ */
