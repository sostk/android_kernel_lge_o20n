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

#include <linux/module.h>
#include <linux/mutex.h>

#include "log.h"
#include "control.h"
#include "feeder.h"
#include "debug.h"
#include "vdec_internal_types.h"

static int _param_set_int_hook(const char *val, const struct kernel_param *kp);

static struct kernel_param_ops kp = {
	.set = _param_set_int_hook,
	.get = param_get_int,
};

static int step_dec_count = -1;

module_param_cb(vdec_step_decode, &kp, &step_dec_count, 0644);

logm_define(ctrl_debug, log_level_warning);

extern struct mutex control_list_lock;
extern struct list_head control_list;

static VDEC_CODEC_T debug_force_codec = VDEC_CODEC_INVALID;

static int _param_set_int_hook(const char *val, const struct kernel_param *kp)
{
	int ret = 0;
	ret = param_set_int(val, kp);
	if ((int *)(kp->arg) == &step_dec_count) {
		struct list_head *now;
		mutex_lock(&control_list_lock);
		list_for_each (now, &control_list) {
			control_t *control = list_entry(now, control_t, list);
			if (control) {
				control->di.step_count = step_dec_count;
				start_control(control);
				kick_control(control);
			}
		}
		mutex_unlock(&control_list_lock);
	}
	return ret;
}

int debug_ctrl_get_value(DEBUG_CTRL_TYPE_T type)
{
	int value = 0;

	if (type == DEBUG_CTRL_FORCE_CODEC_TYPE) {
		value = (int)debug_force_codec;
	} else if (type == DEBUG_CTRL_STEP_COUNT) {
		value = step_dec_count;
	}

	return value;
}

int debug_ctrl_set_value(DEBUG_CTRL_TYPE_T type, int value)
{
	int ret = 0;

	if (type == DEBUG_CTRL_FORCE_CODEC_TYPE) {
		debug_force_codec = (VDEC_CODEC_T)value;
	} else {
		ret = -1;
	}

	return ret;
}

static DEBUG_CTRL_CMD_T _debug_ctrl_cmd_parse_idle(char param)
{
	DEBUG_CTRL_CMD_T cur_state = DEBUG_CTRL_CMD_IDLE;

	switch (param) {
	case 'f': /* fall-through */
	case 'F':
		logm_debug(ctrl_debug, "force codec type\n");
		cur_state = DEBUG_CTRL_CMD_FORCE_CODEC;
		break;
	default:
		break;
	}

	return cur_state;
}

void debug_ctrl_command(unsigned int count, char *buf[])
{
	unsigned int i;
	DEBUG_CTRL_CMD_T cur_state = DEBUG_CTRL_CMD_IDLE;

	for (i = 0; i < count; i++) {
		unsigned int param = simple_strtol(buf[i], NULL, 0);
		switch (cur_state) {
		case DEBUG_CTRL_CMD_IDLE:
			cur_state = _debug_ctrl_cmd_parse_idle(*buf[i]);
			break;
		case DEBUG_CTRL_CMD_FORCE_CODEC:
			logm_debug(ctrl_debug, "force codec? %d\n", param);
			if (param < VDEC_CODEC_MIN || param > VDEC_CODEC_MAX) {
				logm_warning(ctrl_debug, "param invalid %d\n", param);
				param = VDEC_CODEC_INVALID;
			}
			debug_ctrl_set_value(DEBUG_CTRL_FORCE_CODEC_TYPE, param);
			break;
		default:
			logm_warning(ctrl_debug, "state error? %d\n", cur_state);
			break;
		}
	}
}
