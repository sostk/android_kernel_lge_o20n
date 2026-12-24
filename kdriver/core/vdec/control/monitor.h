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

#ifndef _MONITOR_H_
#define _MONITOR_H_

#include <linux/workqueue.h>

#include "control.h"

void init_monitor(void);
void setup_monitor(control_t *control);
void start_monitor(control_t *control, unsigned int second);
void stop_monitor(control_t *control);

#endif /* _MONITOR_H_ */
