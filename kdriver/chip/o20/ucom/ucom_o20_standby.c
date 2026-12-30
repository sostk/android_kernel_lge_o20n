/*
 * What the power button does with the TV: /sys/module/o20n_standby/parameters/
 *   mode		0: nothing, 1: Android's picture service makes the panel black, 2: 1 and then the real standby
 *   can_sleep		is 2 allowed (o20n_standby.allow_sleep=1 on the command line)
 *   can_off		does a power off switch the TV off (lg1k.ucom_off=1), or does it start again with webOS
 *   sleep		write 1 to sleep right away, for tests. Comes back after the TV woke up
 *   wakes		how often the TV has slept. Android sends its picture and sound values again when it changed
 *   panel		write 1 to switch only the panel off and on again after 5 s, for tests before the first sleep
 *
 * In the real standby only the memory keeps its power. The micom waits for the remote and wakes the processor. Bytes and order are
 * those of LG's tvpowerd and micomservice. The micom may cut the power when something goes wrong, the TV then starts with webOS.
 * Android decides when nobody needs the processor any more and writes "mem" to /sys/power/state. Without can_sleep that does nothing.
 *
 * The panel goes off before and on after it (ucom_o20_panel.c). If that fails, or the sleep, Android is switched off: the panel stays
 * dark then and the TV starts with webOS. Not tried on the TV yet, so it needs allow_sleep.
 *
 * SPDX-License-Identifier: GPL-2.0
 */
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/reboot.h>
#include <linux/suspend.h>

#include "ucom_o20_poll.h"

#ifndef MODULE
#undef MODULE_PARAM_PREFIX
#define MODULE_PARAM_PREFIX "o20n_standby."
#endif

#define SLEEP_TIMEOUT	40	/* as micomservice */
#define SLEEP_TRIES	20	/* LG tries for ever while something is busy */
#define AWAKE_MS	15000	/* after waking up, time for Android to switch the screen on */

static const struct o20_ucom_sleep_ops *sleep_ops;
static DEFINE_MUTEX(sleep_lock);
static struct wakeup_source *stay, *woken;
static int mode;
static int wakes;
static bool allow_sleep;

extern void pe_settings_count_reset(void);	/* core/pe/pe_settings.c */

static bool can_sleep(void)
{
	return allow_sleep && sleep_ops;
}

/* as long as this is held Android doesn't even try */
static void hold(void)
{
	if (!stay)
		return;
	if (can_sleep() && mode == 2)
		__pm_relax(stay);
	else if (!stay->active)
		__pm_stay_awake(stay);
}

/* the panel is off and must stay off, nobody could see anything */
static void give_up(void)
{
	pr_err("standby: switching Android off\n");
	orderly_poweroff(true);
}

static int go_to_sleep(void)
{
	u8 timeout = SLEEP_TIMEOUT, sleep[3] = { 7, 16, 1 }, reason = 0xff;	/* 16: the remote, 1: a real one */
	int ret, i;

	ret = o20_panel_off(sleep_ops);
	if (ret) {
		if (o20_panel_on(sleep_ops))
			give_up();
		return ret;
	}

	/* from here on nothing may stop it: the micom doesn't expect a TV that changes its mind */
	events_check_enabled = false;
	o20_ucom_poll_pause(true);
	ret = sleep_ops->write(0xd5, &timeout, 1);
	if (!ret)
		ret = sleep_ops->write(0x26, sleep, sizeof(sleep));
	if (ret) {
		o20_ucom_poll_pause(false);
		pr_err("standby: the micom doesn't take the command: %d\n", ret);
		if (o20_panel_on(sleep_ops))
			give_up();
		return -EIO;
	}
	for (i = 0; i < SLEEP_TRIES; i++) {
		ret = pm_suspend(PM_SUSPEND_MEM);
		if (ret != -EBUSY)
			break;
		msleep(500);
	}
	__pm_wakeup_event(woken, AWAKE_MS);
	if (!ret) {
		wakes++;
		pe_settings_count_reset();
	}
	if (ret)	/* same as LG: the micom switches the TV off by itself */
		pr_err("standby: no sleep: %d after %d tries\n", ret, i + 1);
	else if (sleep_ops->read(0x9a, &reason, 1) || sleep_ops->write(0x23, NULL, 0))
		pr_err("standby: the micom doesn't answer after the sleep\n");
	else
		pr_info("standby: awake, reason %u\n", reason);
	/* the panel needs seconds, so the micom gets its questions again before that */
	o20_ucom_poll_pause(false);
	if (!ret)
		ret = o20_panel_on(sleep_ops);
	if (ret)
		give_up();
	else
		o20_ucom_poll_wake_key();
	return ret;
}

static int try_to_sleep(void)
{
	int ret;

	if (!can_sleep())
		return -EPERM;
	if (!mutex_trylock(&sleep_lock))
		return -EBUSY;
	ret = go_to_sleep();
	mutex_unlock(&sleep_lock);
	return ret;
}

/* instead of the kernel's own way for "mem" in /sys/power/state */
static int android_sleep(void)
{
	if (mode != 2)
		return -EPERM;
	return pm_wakeup_pending() ? -EBUSY : try_to_sleep();
}

static int mode_set(const char *val, const struct kernel_param *kp)
{
	int n, ret = kstrtoint(val, 0, &n);

	if (ret)
		return ret;
	if (n < 0 || n > 2)
		return -EINVAL;
	if (n == 2 && !can_sleep())
		return -EPERM;
	mode = n;
	hold();
	return 0;
}
static const struct kernel_param_ops mode_ops = { .set = mode_set, .get = param_get_int };
module_param_cb(mode, &mode_ops, &mode, 0644);
module_param(allow_sleep, bool, 0444);
module_param(wakes, int, 0444);

static int can_sleep_get(char *b, const struct kernel_param *kp)
{
	return sprintf(b, "%d", can_sleep());
}
static const struct kernel_param_ops can_sleep_ops = { .get = can_sleep_get };
module_param_cb(can_sleep, &can_sleep_ops, NULL, 0444);

static int can_off_get(char *b, const struct kernel_param *kp)
{
	return sprintf(b, "%d", o20_ucom_poll_can_off());
}
static const struct kernel_param_ops can_off_ops = { .get = can_off_get };
module_param_cb(can_off, &can_off_ops, NULL, 0444);

static int sleep_set(const char *val, const struct kernel_param *kp)
{
	return try_to_sleep();
}
static const struct kernel_param_ops sleep_param_ops = { .set = sleep_set };
module_param_cb(sleep, &sleep_param_ops, NULL, 0200);

static int panel_set(const char *val, const struct kernel_param *kp)
{
	int ret;

	if (!can_sleep())
		return -EPERM;
	if (!mutex_trylock(&sleep_lock))
		return -EBUSY;
	ret = o20_panel_off(sleep_ops);
	msleep(5000);
	if (o20_panel_on(sleep_ops)) {
		give_up();
		ret = -EIO;
	}
	mutex_unlock(&sleep_lock);
	return ret;
}
static const struct kernel_param_ops panel_param_ops = { .set = panel_set };
module_param_cb(panel, &panel_param_ops, NULL, 0200);

void o20_ucom_standby_register(const struct o20_ucom_sleep_ops *ops)
{
	if (!stay)
		stay = wakeup_source_register("o20n_standby");
	if (!woken)
		woken = wakeup_source_register("o20n_awake");
	sleep_ops = ops;
	hold();
	lg_mem_sleep = android_sleep;
}
