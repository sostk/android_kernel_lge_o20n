/*
 * Asks the micom (the TV's small control chip) every 40 ms whether something happened, when no program does.
 *
 * On webOS this is micomservice's job. If nobody asks, the micom believes the TV is dead and switches it off.
 * The answer carries the buttons of the infrared remote and of the TV itself, they go out as a normal input device.
 * As soon as a program reads CP_READ_PERIODIC_CHK itself, this stays quiet.
 *
 * SPDX-License-Identifier: GPL-2.0
 */
#include <linux/delay.h>
#include <linux/err.h>
#include <linux/fs.h>
#include <linux/input.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/kthread.h>
#include <linux/module.h>
#include <linux/pm.h>
#include <linux/sched.h>

#include "ucom_o20_poll.h"

#define POLL_MS		40	/* same as micomservice */
#define USER_MS		1000	/* a program that asked this recently is still doing the job */
#define HOLD_MS		400	/* let go of a button when neither repeat nor release came */
#define LATE_MS		500	/* say so when the micom had to wait longer than this. After about 10 s it switches the TV off */
#define ERROR_MAX	5	/* messages about failed questions */
#define FORCE_MS	8000	/* power button held this long: Android hangs, let the micom reset the TV */
#define CMD_CANCEL_OFF	0x52	/* CP_WRITE_POWER_OFF_CANCEL */

static bool ucom_poll = true;
module_param(ucom_poll, bool, 0644);
MODULE_PARM_DESC(ucom_poll, "ask the micom when no program does");

/*
 * Android's "power off": 0x25 is the command micomservice switches the TV off with (mode 0: off, 2: standby, 3: on; reason 16: remote).
 * Without ucom_off the micom just gets no more answers, and resets the TV after about 10 s: it starts again, with webOS.
 */
static bool ucom_off;
module_param(ucom_off, bool, 0644);
MODULE_PARM_DESC(ucom_off, "tell the micom to switch the TV off at power off");

/*
 * The power button also starts a countdown of about 10 s in the micom, at its end the TV has no power any more. micomservice
 * sends 0x52, without data, when the button shouldn't switch the TV off. Android only goes to sleep with it, so do the same.
 */
static bool ucom_keep_on = true;
module_param(ucom_keep_on, bool, 0644);
MODULE_PARM_DESC(ucom_keep_on, "the power button is only a button, the micom must not switch the TV off with it");

static int (*poll_read)(u8 *answer);
static int (*poll_write)(u8 cmd, u8 *data, int size);
static int (*off_write)(u8 cmd, u8 *data, int size);
static bool asleep;		/* no questions around the sleep */
static struct input_dev *poll_input;
static struct task_struct *poll_task;
static unsigned long user_seen;
static bool user_ever;

/* button number of the remote -> Linux key. Numbers from LG's micomservice, its private key codes replaced by the usual ones */
static const unsigned short keymap[256] = {
	[0x00] = KEY_CHANNELUP,	[0x01] = KEY_CHANNELDOWN,
	[0x02] = KEY_VOLUMEUP,	[0x03] = KEY_VOLUMEDOWN,
	[0x06] = KEY_RIGHT,	[0x07] = KEY_LEFT,
	[0x08] = KEY_POWER,	[0x09] = KEY_MUTE,
	[0x0b] = KEY_VIDEO_NEXT,	/* input */
	[0x0f] = KEY_TV,
	[0x10] = KEY_0, [0x11] = KEY_1, [0x12] = KEY_2, [0x13] = KEY_3, [0x14] = KEY_4,
	[0x15] = KEY_5, [0x16] = KEY_6, [0x17] = KEY_7, [0x18] = KEY_8, [0x19] = KEY_9,
	[0x1a] = KEY_LAST,	/* last channel */
	[0x1e] = KEY_FAVORITES,
	[0x28] = KEY_BACK,
	[0x39] = KEY_SUBTITLE,
	[0x40] = KEY_UP,	[0x41] = KEY_DOWN,
	[0x43] = KEY_MENU,	/* settings */
	[0x44] = KEY_SELECT,	/* OK */
	[0x45] = KEY_CONTEXT_MENU,	/* Q.Menu */
	[0x5b] = KEY_BACK,	/* exit */
	[0x61] = KEY_BLUE,	[0x63] = KEY_YELLOW,
	[0x71] = KEY_GREEN,	[0x72] = KEY_RED,
	[0x78] = KEY_SEARCH,	[0x7c] = KEY_HOMEPAGE,
	[0x8e] = KEY_FASTFORWARD, [0x8f] = KEY_REWIND,
	[0xa9] = KEY_EPG,	[0xaa] = KEY_INFO,	[0xab] = KEY_EPG,
	[0xb0] = KEY_PLAY,	[0xb1] = KEY_STOP,
	[0xba] = KEY_PAUSE,	[0xbd] = KEY_RECORD,
};

/* first byte of the answer */
enum {
	REMOTE_PRESS = 2, REMOTE_REPEAT = 3, LOCAL_PRESS = 4, LOCAL_REPEAT = 5,
	REMOTE_RELEASE = 10, LOCAL_RELEASE = 14, LOCAL_CLICK = 16, REMOTE_CLICK = 17,
};

void o20_ucom_poll_user(void)
{
	user_seen = jiffies;
	user_ever = true;
}

static void send_key(unsigned int key, int down)
{
	input_report_key(poll_input, key, down);
	input_sync(poll_input);
}

/* the micom counts from the press on, so tell it with everything that comes from the button */
static void power_button(bool new_press)
{
	int ret;

	if (!ucom_keep_on)
		return;
	ret = poll_write(CMD_CANCEL_OFF, NULL, 0);
	if (new_press || ret < 0)
		pr_info("ucom: power button, told the micom to stay on: %d\n", ret);
}

static int poll_thread(void *unused)
{
	unsigned long power_since = jiffies;
	unsigned int held = 0, errors = 0, key, late = LATE_MS, waited;
	unsigned long last = jiffies, answered = jiffies;
	struct sched_param first = { .sched_priority = 1 };
	bool asking = false;
	u8 a[3];

	/* a busy system must not keep the micom waiting */
	sched_setscheduler(current, SCHED_FIFO, &first);
	while (!kthread_should_stop()) {
		bool ask = ucom_poll && !READ_ONCE(asleep) && !(user_ever && time_before(jiffies, user_seen + msecs_to_jiffies(USER_MS)));

		if (ask != asking)
			pr_info("ucom: %s\n", ask ? "no program asks the micom, the kernel does" : "the kernel stopped asking the micom");
		asking = ask;
		memset(a, 0, sizeof(a));	/* also goes out with the question, micomservice sends zeros */
		if (ask && poll_read(a) < 0) {
			a[0] = 0xff;
			if (errors < ERROR_MAX && ++errors)
				pr_warn("ucom: the micom did not answer\n");
		} else {
			waited = jiffies_to_msecs(jiffies - answered);
			if (ask && waited > late) {	/* only a new longest time, so this can't flood the log */
				late = waited;
				pr_warn("ucom: the micom had to wait %u ms\n", waited);
			}
			answered = jiffies;
		}
		key = keymap[a[1]];
		if (key == KEY_POWER && (a[0] == REMOTE_PRESS || a[0] == REMOTE_REPEAT || a[0] == LOCAL_PRESS || a[0] == LOCAL_REPEAT ||
					 a[0] == REMOTE_CLICK || a[0] == LOCAL_CLICK || a[0] == REMOTE_RELEASE || a[0] == LOCAL_RELEASE)) {
			bool click = a[0] == REMOTE_CLICK || a[0] == LOCAL_CLICK;

			if (held != KEY_POWER)
				power_since = jiffies;
			power_button(click || held != KEY_POWER);
		}
		switch (a[0]) {
		case REMOTE_PRESS:
		case LOCAL_PRESS:
		case REMOTE_REPEAT:
		case LOCAL_REPEAT:
			if (held && held != key)
				send_key(held, 0);
			if (!key)
				pr_info("ucom: button %02x has no key\n", a[1]);
			else if (held != key)
				send_key(key, 1);
			held = key;
			last = jiffies;
			break;
		case REMOTE_CLICK:
		case LOCAL_CLICK:
			if (held)
				send_key(held, 0);
			held = 0;
			if (key) {
				send_key(key, 1);
				send_key(key, 0);
			}
			break;
		case REMOTE_RELEASE:
		case LOCAL_RELEASE:
			if (held)
				send_key(held, 0);
			held = 0;
			break;
		default:
			if (held && time_after(jiffies, last + msecs_to_jiffies(HOLD_MS))) {
				send_key(held, 0);
				held = 0;
			}
		}
		if (ucom_keep_on && held == KEY_POWER && time_after(jiffies, power_since + msecs_to_jiffies(FORCE_MS))) {
			pr_emerg("ucom: power button held, no more answers for the micom, it resets the TV\n");
			ucom_poll = false;
			emergency_sync();
			send_key(held, 0);
			held = 0;
		}
		msleep(POLL_MS);
	}
	return 0;
}

/* programs are gone, but the other CPUs still run: let the last question end */
static void off_prepare(void)
{
	ucom_poll = false;
	msleep(10 * POLL_MS);
}

/* only this CPU is left, without interrupts */
static void off(void)
{
	u8 data[2] = { 0, 16 };
	int i;

	for (i = 0; ucom_off && i < 3; i++) {
		pr_emerg("ucom: switching the TV off: %d\n", off_write(0x25, data, sizeof(data)));
		mdelay(2000);
	}
	pr_emerg("ucom: no more answers for the micom, it resets the TV\n");
}

/* while the TV sleeps nobody may ask. Waits for the last question to end */
void o20_ucom_poll_pause(bool pause)
{
	WRITE_ONCE(asleep, pause);
	if (pause)
		msleep(10 * POLL_MS);
}

void o20_ucom_poll_wake_key(void)
{
	if (!poll_task)
		return;
	send_key(KEY_WAKEUP, 1);
	send_key(KEY_WAKEUP, 0);
}

/* does "power off" really switch the TV off, or does it start again with webOS */
bool o20_ucom_poll_can_off(void)
{
	return ucom_off;
}

int o20_ucom_poll_start(int (*read)(u8 *answer), int (*write)(u8 cmd, u8 *data, int size), int (*last_write)(u8 cmd, u8 *data, int size))
{
	int i, ret;

	if (poll_task)
		return 0;
	poll_read = read;
	poll_write = write;
	off_write = last_write;
	poll_input = input_allocate_device();
	if (!poll_input)
		return -ENOMEM;
	poll_input->name = "LG remote and TV buttons";
	poll_input->phys = "ucom/input0";
	poll_input->id.bustype = BUS_HOST;
	__set_bit(EV_KEY, poll_input->evbit);
	__set_bit(EV_REP, poll_input->evbit);
	for (i = 0; i < ARRAY_SIZE(keymap); i++)
		if (keymap[i])
			__set_bit(keymap[i], poll_input->keybit);
	__set_bit(KEY_WAKEUP, poll_input->keybit);
	ret = input_register_device(poll_input);
	if (ret) {
		input_free_device(poll_input);
		return ret;
	}
	poll_task = kthread_run(poll_thread, NULL, "ucom-poll");
	if (IS_ERR(poll_task)) {
		ret = PTR_ERR(poll_task);
		poll_task = NULL;
		input_unregister_device(poll_input);
		return ret;
	}
	pm_power_off_prepare = off_prepare;
	pm_power_off = off;
	return 0;
}

void o20_ucom_poll_stop(void)
{
	if (!poll_task)
		return;
	pm_power_off_prepare = NULL;
	pm_power_off = NULL;
	kthread_stop(poll_task);
	poll_task = NULL;
	input_unregister_device(poll_input);
}
