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

#ifndef _FEEDTIMER_H_
#define _FEEDTIMER_H_

typedef void (*FEEDTIMER_CALLBACK_T)(void);

#define FEEDTIMER_ID (0)
#define FEEDTIMER_ISR_MASK (LQC0_ALMOST_EMPTY)
#define FEEDTIMER_PERIOD_MS (50) // ms

void feedtimer_init(FEEDTIMER_CALLBACK_T cb);
void feedtimer_stop(void);
void feedtimer_start(int value);
unsigned int feedtimer_get_status(void);

#endif /* _FEEDTIMER_H_ */
