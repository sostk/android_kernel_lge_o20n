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
#include <asm/string.h> // memset
#include <linux/delay.h>
#include <linux/interrupt.h>

#include "feedtimer.h"
#include "hal/vdec_base.h"
#include "hal/top_rc.h"
#include "log.h"

logm_define(feedtimer, log_level_warning);

static FEEDTIMER_CALLBACK_T feedtimer_cb;

static irqreturn_t feedtimer_isr(int irq, void *dev_id)
{
	irqreturn_t ret = IRQ_NONE;
	unsigned int reason;

	reason = TOP_HAL_GetIntrStatus();
	if (reason & (1 << BUFFER_STATUS)) {
		reason = TOP_HAL_GetBufIntrStatus();
		if (reason & (1 << FEEDTIMER_ISR_MASK)) {
			TOP_HAL_ClearBufIntrMsk(1 << FEEDTIMER_ISR_MASK);
			feedtimer_cb();
			ret = IRQ_HANDLED;
		}
	}

	return ret;
}

void feedtimer_init(FEEDTIMER_CALLBACK_T cb)
{
	TOP_HAL_EnableIntr(BUFFER_STATUS);
	feedtimer_stop();

	logm_noti(feedtimer, "feedtimer init \n");
	TOP_HAL_SetFeedTimerValue(FEEDTIMER_PERIOD_MS);
	TOP_HAL_EnableFeedTimer();

	feedtimer_cb = cb;

	if (request_irq(VDEC_IRQ_NUM_PDEC, feedtimer_isr,
#if defined(CONFIG_VDEC_ON_FPGA)
					IRQF_SHARED | IRQF_TRIGGER_HIGH,
#else
					IRQF_SHARED,
#endif
					"feedtimer", (void *)0xfeedef)) {
		logm_error(feedtimer, "request irq failed \n");
	}
}

void feedtimer_stop(void)
{
	if (TOP_HAL_IsBufIntrEnable(FEEDTIMER_ISR_MASK)) {
		TOP_HAL_DisableBufIntr(FEEDTIMER_ISR_MASK);
		TOP_HAL_ClearBufIntr(FEEDTIMER_ISR_MASK);
	}
}

void feedtimer_start(int value)
{
	if (!TOP_HAL_IsBufIntrEnable(FEEDTIMER_ISR_MASK)) {
		if (value > 0) {
			TOP_HAL_SetFeedTimerValue(value);
		}
		TOP_HAL_EnableBufIntr(FEEDTIMER_ISR_MASK);
	}
}

unsigned int feedtimer_get_status(void)
{
	return TOP_HAL_IsBufIntrEnable(FEEDTIMER_ISR_MASK);
}
