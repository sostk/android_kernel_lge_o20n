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

#include <linux/kernel.h>
#include <linux/workqueue.h>
#include <linux/mutex.h>
#include <linux/list.h>

#include "log.h"
#include "hal/top_rc.h"
#include "control.h"
#include "monitor.h"

logm_define(monitor, log_level_warning);

static struct workqueue_struct *monitor_wq;

static void monitor_ws(struct work_struct *work)
{
	unsigned long long diff;
	control_t *control = container_of(work, control_t, monitor_work);

	if (control->state == CONTROL_NULL) {
		return;
	}

	mutex_lock(&control->monitor_cb_lock);

	diff = GET_DIFF(control->di.total_played_time, get_jiffies_64());
	do_div(diff, 100);

	if (control->oi.config & CONTROL_HFR_2PID) {
		logm_noti(monitor,
				  "ch:%d %llds,%s|%dx%d@%2d.%02d%s|AU%03d|CPB:%06X|"
				  "AU2:%03d|CPB2:%06X|"
				  "rd:%06X|DQ%2d/%2d|ptsL%9lld|in%02dout%02d|con:%06X\n",
				  control->id, diff, control->di.codec, control->di.width,
				  control->di.height, control->di.framerate / 100,
				  control->di.framerate % 100, control->di.interlaced,
				  ves_auib_num_active(control->oi.ves),
				  ves_cpb_get_used_buffer(control->oi.ves),
				  ves_auib_num_active(control->oi.ves2),
				  ves_cpb_get_used_buffer(control->oi.ves2),
				  GET_DIFF(control->last_feed_ptr, control->prev_read_ptr),
				  control->num_of_dq_occupied, control->num_of_dpb,
				  control->di.last_pts, control->di.consumed_au,
				  control->di.displayed_pic, control->di.consumed_size);
	} else {
		logm_noti(monitor,
				  "ch:%d %llds,%s|%dx%d@%2d.%02d%s|AU%03d|CPB:%06X|"
				  "rd:%06X|DQ%2d/%2d|ptsL%9lld|in%02dout%02d|con:%06X\n",
				  control->id, diff, control->di.codec, control->di.width,
				  control->di.height, control->di.framerate / 100,
				  control->di.framerate % 100, control->di.interlaced,
				  ves_auib_num_active(control->oi.ves),
				  ves_cpb_get_used_buffer(control->oi.ves),
				  GET_DIFF(control->last_feed_ptr, control->prev_read_ptr),
				  control->num_of_dq_occupied, control->num_of_dpb,
				  control->di.last_pts, control->di.consumed_au,
				  control->di.displayed_pic, control->di.consumed_size);
	}

	control->di.consumed_au = 0;
	control->di.displayed_pic = 0;
	control->di.consumed_size = 0;

	mutex_unlock(&control->monitor_cb_lock);

	start_monitor(control, 1);
}

static void schedule_monitor(unsigned long data)
{
	control_t *control = (control_t *)data;
	if (!control)
		return;
	if (control->state == CONTROL_NULL) {
		return;
	}
	queue_work(monitor_wq, &control->monitor_work);
}

void init_monitor(void)
{
	monitor_wq = alloc_workqueue("monitor", CONTROL_WQ_TYPE, 0);
	BUG_ON(!monitor_wq);
}

void setup_monitor(control_t *control)
{
	INIT_WORK(&control->monitor_work, monitor_ws);
	init_timer(&control->ch_timer);
	control->ch_timer.function = schedule_monitor;
	control->ch_timer.data = (unsigned long)control;
}

void start_monitor(control_t *control, unsigned int second)
{
	del_timer(&control->ch_timer);
	mod_timer(&control->ch_timer, get_jiffies_64() + second * HZ);
}

void stop_monitor(control_t *control)
{
	del_timer(&control->ch_timer);
	cancel_work_sync(&control->monitor_work);
	flush_work(&control->monitor_work);
	logm_noti(monitor, "ch:%d stop monitor done\n", control->id);
}
