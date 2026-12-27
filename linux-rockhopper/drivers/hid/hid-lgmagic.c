/*
 * LG's Magic Remote over Bluetooth: buttons, wheel and pointer. MR19 to MR25 talk the same way.
 *
 * With buttons only, the wheel is up and down and pressing it is OK. Shaking the remote from side
 * to side shows a mouse pointer, as in webOS: then the wheel scrolls and pressing it clicks. The
 * arrow buttons, or a while without moving it, bring the buttons back.
 *
 * What the packets and commands mean comes from lg-magic by Ilya Chelyadin and contributors
 * (https://github.com/brainrom/lg-magic, GPL v2) and from watching the TV's own software.
 * Never write to the remote's Bluetooth service d0ff, that starts its firmware update.
 *
 * This program is free software; you can redistribute it and/or modify it under the terms of the
 * GNU General Public License as published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 */
#include <linux/hid.h>
#include <linux/input.h>
#include <linux/jiffies.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/spinlock.h>
#include <linux/workqueue.h>

#include "hid-ids.h"
#include "lgmagic-motion.h"

static bool pointer = true;
module_param(pointer, bool, 0644);
MODULE_PARM_DESC(pointer, "a mouse pointer when the remote is shaken");
static int sensitivity = 2200;
module_param(sensitivity, int, 0644);
MODULE_PARM_DESC(sensitivity, "pixels the pointer moves when the remote turns by 1 rad (57 degrees)");
static int shake_speed = 60;
module_param(shake_speed, int, 0644);
MODULE_PARM_DESC(shake_speed, "how fast it has to be shaken, degrees per second");
static int shake_swings = 3;
module_param(shake_swings, int, 0644);
MODULE_PARM_DESC(shake_swings, "how many swings from side to side show the pointer");
static int pointer_timeout = 10;
module_param(pointer_timeout, int, 0644);
MODULE_PARM_DESC(pointer_timeout, "seconds without movement until the pointer goes away");

#define REPORT_COMMAND	0xf9
#define REPORT_MOTION	0xfd
#define MOTION_SIZE	20

#define COMMAND_MOTION	0x01	/* start sending movements */
#define COMMAND_VERSION	0x11
#define COMMAND_SCD	0x17	/* the calibration of the sensors */
#define ANSWER_VERSION	0x12
#define ANSWER_VERSION2	0x14

#define CODE_OK		0x8044
#define TRIES		5
#define CLICK_SLOP	48	/* 1/48 rad, 1.2 degrees: pressing the wheel shakes the remote a bit */

struct lgmagic {
	struct hid_device *hdev;
	struct input_dev *input;
	struct delayed_work setup;
	int tries;
	bool closing;
	spinlock_t lock;	/* scd*, version, battery */
	u8 scd[LGMAGIC_SCD_MAX];
	size_t scd_len;
	bool scd_wanted, scd_done, version_done;
	u8 version[16];
	u8 battery;

	struct lgmagic_motion motion;
	bool pointing;
	unsigned long last_used, last_wheel;
	u16 code, key;
	bool pressing;		/* the pointer stands still while OK is pressed */
	int pressed_move[2];
};

/* The names on the right are LG's, from the TV's input program */
static const struct {
	u16 code, key;
} buttons[] = {
	{ CODE_OK, KEY_ENTER },
	{ 0x8000, KEY_CHANNELUP }, { 0x8001, KEY_CHANNELDOWN },
	{ 0x8002, KEY_VOLUMEUP }, { 0x8003, KEY_VOLUMEDOWN }, { 0x8009, KEY_MUTE },
	{ 0x8006, KEY_RIGHT }, { 0x8007, KEY_LEFT }, { 0x8040, KEY_UP }, { 0x8041, KEY_DOWN },
	{ 0x8028, KEY_BACK }, { 0x807c, KEY_HOMEPAGE },
	{ 0x8010, KEY_0 }, { 0x8011, KEY_1 }, { 0x8012, KEY_2 }, { 0x8013, KEY_3 }, { 0x8014, KEY_4 },
	{ 0x8015, KEY_5 }, { 0x8016, KEY_6 }, { 0x8017, KEY_7 }, { 0x8018, KEY_8 }, { 0x8019, KEY_9 },
	{ 0x8043, KEY_SETUP },		/* SETTINGS */
	{ 0x8045, KEY_CONTEXT_MENU },	/* SCREEN_REMOTE, the "..." or 123 button */
	{ 0x80de, KEY_CONTEXT_MENU },	/* SCREEN_REMOTE */
	{ 0x800b, KEY_SWITCHVIDEOMODE },	/* INPUT */
	{ 0x80a1, KEY_SWITCHVIDEOMODE },	/* HOMEDASHBOARD */
	{ 0x80b9, KEY_SWITCHVIDEOMODE },	/* INPUTHUB */
	{ 0x808b, KEY_VOICECOMMAND },	/* VOICE, the AI button */
	{ 0x8005, KEY_VOICECOMMAND },	/* GOOGLEVOICE */
	{ 0x800c, KEY_VOICECOMMAND },	/* ALEXAVOICE */
	{ 0x8078, KEY_SEARCH },
	{ 0x80ab, KEY_EPG },		/* GUIDE */
	{ 0x804c, KEY_LIST }, { 0x8053, KEY_LIST },
	{ 0x801e, KEY_FAVORITES }, { 0x8029, KEY_FAVORITES },
	{ 0x80aa, KEY_INFO }, { 0x807a, KEY_HELP },
	{ 0x8039, KEY_SUBTITLE }, { 0x80a9, KEY_LANGUAGE }, { 0x8020, KEY_TEXT }, { 0x8079, KEY_ZOOM },
	{ 0x800f, KEY_TV }, { 0x805b, KEY_TV },
	{ 0x8048, KEY_CHANNEL },	/* LGCHANNELS */
	{ 0x8042, KEY_APPSELECT }, { 0x80b5, KEY_APPSELECT },	/* LAUNCHER or APPS, RECENT */
	{ 0x807e, KEY_SLEEP },
	{ 0x80b0, KEY_PLAY }, { 0x80ba, KEY_PAUSE }, { 0x80b1, KEY_STOP }, { 0x80bd, KEY_RECORD },
	{ 0x808e, KEY_FASTFORWARD }, { 0x808f, KEY_REWIND },
	{ 0x80b2, KEY_PREVIOUSSONG }, { 0x80b3, KEY_NEXTSONG }, { 0x8090, KEY_PVR },
	{ 0x8072, KEY_RED }, { 0x8071, KEY_GREEN }, { 0x8063, KEY_YELLOW }, { 0x8061, KEY_BLUE },
	{ 0x80c1, KEY_RED }, { 0x80c0, KEY_GREEN }, { 0x80c2, KEY_YELLOW }, { 0x80c3, KEY_BLUE },
	{ 0x8056, KEY_PROG1 },		/* NETFLIX */
	{ 0x805c, KEY_PROG2 },		/* AMAZON */
	{ 0x8031, KEY_PROG3 },		/* DISNEY */
	{ 0x8024, KEY_PROG4 },		/* YOUTUBE */
};

static int command(struct lgmagic *m, u8 what)
{
	/* the Bluetooth program reads this buffer, not the hardware, but keep it off the stack anyway */
	u8 *buf = kmalloc(2, GFP_KERNEL);
	int ret;

	if (!buf)
		return -ENOMEM;
	buf[0] = REPORT_COMMAND;
	buf[1] = what;
	ret = hid_hw_raw_request(m->hdev, buf[0], buf, 2, HID_FEATURE_REPORT, HID_REQ_SET_REPORT);
	kfree(buf);
	if (ret < 0)
		hid_warn(m->hdev, "command %02x not taken: %d\n", what, ret);
	return ret < 0 ? ret : 0;
}

/* The remote doesn't answer every time, so ask again. Runs in its own time: a command waits for the
 * Bluetooth program, which may be waiting for us in probe. */
static void setup_work(struct work_struct *work)
{
	struct lgmagic *m = container_of(work, struct lgmagic, setup.work);
	unsigned long flags;
	bool scd;

	if (m->closing)
		return;
	command(m, COMMAND_MOTION);
	if (!m->closing && !m->version_done)
		command(m, COMMAND_VERSION);
	spin_lock_irqsave(&m->lock, flags);
	scd = !m->scd_done;
	if (scd) {
		m->scd_len = 0;
		m->scd_wanted = true;
	}
	spin_unlock_irqrestore(&m->lock, flags);
	if (!m->closing && scd)
		command(m, COMMAND_SCD);
	if (!m->closing && scd && ++m->tries < TRIES)
		schedule_delayed_work(&m->setup, 2 * HZ);
	else if (!m->closing && scd)
		hid_info(m->hdev, "no calibration from the remote, using the usual one\n");
}

static void got_scd(struct lgmagic *m, const u8 *data, int size)
{
	unsigned long flags;
	size_t len = min_t(size_t, data[3], size - 4);
	bool last = !data[2];

	spin_lock_irqsave(&m->lock, flags);
	if (!m->scd_wanted) {
		spin_unlock_irqrestore(&m->lock, flags);
		return;
	}
	len = min_t(size_t, len, sizeof(m->scd) - m->scd_len);
	memcpy(m->scd + m->scd_len, data + 4, len);
	m->scd_len += len;
	if (last)
		m->scd_wanted = false;
	spin_unlock_irqrestore(&m->lock, flags);
	if (!last)
		return;
	/* the movements come through the same path as this, so nobody uses the numbers right now */
	if (lgmagic_motion_calibrate(&m->motion, m->scd, m->scd_len)) {
		hid_warn(m->hdev, "calibration not understood, %zu bytes: %*ph\n", m->scd_len,
			 (int)min_t(size_t, m->scd_len, 16), m->scd);
		return;
	}
	m->scd_done = true;
	hid_info(m->hdev, "calibration taken from the remote, %zu bytes\n", m->scd_len);
}

static void got_answer(struct lgmagic *m, const u8 *data, int size)
{
	unsigned long flags;

	if (size < 5)
		return;
	if (data[1] == COMMAND_SCD) {
		got_scd(m, data, size);
	} else if (data[1] == ANSWER_VERSION || data[1] == ANSWER_VERSION2) {
		spin_lock_irqsave(&m->lock, flags);
		memcpy(m->version, data + 2, min_t(size_t, size - 2, sizeof(m->version)));
		m->version_done = true;
		spin_unlock_irqrestore(&m->lock, flags);
	}
}

static void set_pointing(struct lgmagic *m, bool on)
{
	m->pointing = on;
	m->pressing = false;
	m->motion.rest[0] = m->motion.rest[1] = 0;
	m->last_used = jiffies;
}

static void press(struct lgmagic *m, u16 key, int down)
{
	input_report_key(m->input, key, down);
	input_sync(m->input);
}

static void got_button(struct lgmagic *m, u16 code)
{
	int i;

	if (code == m->code)
		return;
	m->code = code;
	if (m->key) {
		press(m, m->key, 0);
		m->key = 0;
		m->pressing = false;
	}
	if (!code)
		return;
	for (i = 0; i < ARRAY_SIZE(buttons) && buttons[i].code != code; i++)
		;
	/* the raw code too, to find out what an unknown button is */
	input_event(m->input, EV_MSC, MSC_SCAN, code);
	if (i == ARRAY_SIZE(buttons)) {
		input_sync(m->input);
		hid_dbg(m->hdev, "unknown button %04x\n", code);
		return;
	}
	m->key = buttons[i].key;
	switch (m->key) {
	case KEY_ENTER:
		if (m->pointing) {
			m->key = BTN_LEFT;
			m->pressing = true;
			m->pressed_move[0] = m->pressed_move[1] = 0;
		}
		break;
	case KEY_UP: case KEY_DOWN: case KEY_LEFT: case KEY_RIGHT:
		if (m->pointing)
			set_pointing(m, false);
		break;
	}
	m->last_used = jiffies;
	press(m, m->key, 1);
}

static void got_wheel(struct lgmagic *m, s8 wheel)
{
	int i;

	if (!wheel)
		return;
	m->last_used = m->last_wheel = jiffies;
	if (m->pointing) {
		input_report_rel(m->input, REL_WHEEL, wheel);
		input_sync(m->input);
		return;
	}
	for (i = 0; i < min(abs(wheel), 4); i++) {
		press(m, wheel > 0 ? KEY_UP : KEY_DOWN, 1);
		press(m, wheel > 0 ? KEY_UP : KEY_DOWN, 0);
	}
}

static void got_motion(struct lgmagic *m, const u8 *data)
{
	s16 gyro[3], accel[3];
	int i, move[2];

	for (i = 0; i < 3; i++) {
		gyro[i] = data[5 + 2 * i] << 8 | data[6 + 2 * i];
		accel[i] = data[11 + 2 * i] << 8 | data[12 + 2 * i];
	}
	lgmagic_motion_feed(&m->motion, gyro, accel, clamp(sensitivity, 1, 20000), move);
	if (!m->pointing) {
		if (!m->key && lgmagic_motion_shaken(&m->motion, gyro, clamp(shake_speed, 1, 2000),
						     max(shake_swings, 1)))
			set_pointing(m, true);
		return;
	}
	if (!move[0] && !move[1])
		return;
	m->last_used = jiffies;
	/* turning or pressing the wheel moves the remote too, that isn't meant */
	if (time_before(jiffies, m->last_wheel + HZ / 7))
		return;
	if (m->pressing) {
		m->pressed_move[0] += move[0];
		m->pressed_move[1] += move[1];
		if ((abs(m->pressed_move[0]) + abs(m->pressed_move[1])) * CLICK_SLOP < sensitivity)
			return;
		m->pressing = false;	/* it is dragging something */
		move[0] = m->pressed_move[0];
		move[1] = m->pressed_move[1];
	}
	input_report_rel(m->input, REL_X, move[0]);
	input_report_rel(m->input, REL_Y, move[1]);
	input_sync(m->input);
}

static int lgmagic_raw_event(struct hid_device *hdev, struct hid_report *report, u8 *data, int size)
{
	struct lgmagic *m = hid_get_drvdata(hdev);

	if (!m || size < 2)
		return 0;
	if (data[0] == REPORT_COMMAND) {
		got_answer(m, data, size);
		return 0;
	}
	if (data[0] != REPORT_MOTION || size < MOTION_SIZE)
		return 0;
	m->battery = data[3] >> 2;
	if (m->pointing && (!pointer || time_after(jiffies, m->last_used +
						   max(pointer_timeout, 1) * HZ)))
		set_pointing(m, false);
	got_button(m, data[17] << 8 | data[18]);
	got_wheel(m, data[19]);
	/* 1 = there are movements in it, 2 = it is listening to a voice */
	if (pointer && (data[3] & 3) == 1)
		got_motion(m, data);
	return 0;
}

/* For the settings app: "name|firmware|battery" of the remote that is connected, or nothing. The
 * battery is LG's number, webOS asks for new ones below 36. */
static struct lgmagic *connected;
static DEFINE_MUTEX(connected_lock);

static int remote_get(char *buf, const struct kernel_param *kp)
{
	int n = 0;

	mutex_lock(&connected_lock);
	if (connected)
		n = snprintf(buf, PAGE_SIZE, "%s|%u.%u.%u.%u|%u", connected->hdev->name,
			     connected->version[0], connected->version[1], connected->version[2],
			     connected->version[3], connected->battery);
	mutex_unlock(&connected_lock);
	return n;
}
static const struct kernel_param_ops remote_ops = { .get = remote_get };
module_param_cb(remote, &remote_ops, NULL, 0444);

static ssize_t firmware_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct lgmagic *m = dev_get_drvdata(dev);

	return sprintf(buf, "%*phN\n", (int)sizeof(m->version), m->version);
}
static DEVICE_ATTR_RO(firmware);

static ssize_t battery_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct lgmagic *m = dev_get_drvdata(dev);

	return sprintf(buf, "%u\n", m->battery);
}
static DEVICE_ATTR_RO(battery);

static struct attribute *lgmagic_attrs[] = { &dev_attr_firmware.attr, &dev_attr_battery.attr, NULL };
static const struct attribute_group lgmagic_group = { .attrs = lgmagic_attrs };

static int lgmagic_probe(struct hid_device *hdev, const struct hid_device_id *id)
{
	struct lgmagic *m = devm_kzalloc(&hdev->dev, sizeof(*m), GFP_KERNEL);
	struct input_dev *in;
	int ret, i;

	if (!m)
		return -ENOMEM;
	m->hdev = hdev;
	spin_lock_init(&m->lock);
	INIT_DELAYED_WORK(&m->setup, setup_work);
	lgmagic_motion_init(&m->motion);
	m->last_wheel = m->last_used = jiffies - HZ;

	in = m->input = devm_input_allocate_device(&hdev->dev);
	if (!in)
		return -ENOMEM;
	in->name = "LG Magic Remote";	/* Android finds the key layout by this, see LG_Magic_Remote.kl */
	in->phys = hdev->phys;
	in->uniq = hdev->uniq;
	in->id.bustype = hdev->bus;
	in->id.vendor = hdev->vendor;
	in->id.product = hdev->product;
	in->id.version = hdev->version;
	for (i = 0; i < ARRAY_SIZE(buttons); i++)
		input_set_capability(in, EV_KEY, buttons[i].key);
	input_set_capability(in, EV_KEY, BTN_LEFT);
	input_set_capability(in, EV_REL, REL_X);
	input_set_capability(in, EV_REL, REL_Y);
	input_set_capability(in, EV_REL, REL_WHEEL);
	input_set_capability(in, EV_MSC, MSC_SCAN);
	__set_bit(INPUT_PROP_POINTER, in->propbit);

	hid_set_drvdata(hdev, m);
	ret = hid_parse(hdev);
	if (ret)
		return ret;
	ret = hid_hw_start(hdev, HID_CONNECT_HIDRAW);
	if (ret)
		return ret;
	ret = input_register_device(in);
	if (ret)
		goto stop;
	ret = sysfs_create_group(&hdev->dev.kobj, &lgmagic_group);
	if (ret)
		goto stop;
	/* Android sends nothing, and disconnects, until somebody has opened it */
	ret = hid_hw_open(hdev);
	if (ret)
		goto remove;
	mutex_lock(&connected_lock);
	connected = m;
	mutex_unlock(&connected_lock);
	schedule_delayed_work(&m->setup, HZ / 2);
	hid_info(hdev, "Magic Remote \"%s\"\n", hdev->name);
	return 0;
remove:
	sysfs_remove_group(&hdev->dev.kobj, &lgmagic_group);
stop:
	hid_hw_stop(hdev);
	return ret;
}

static void lgmagic_remove(struct hid_device *hdev)
{
	struct lgmagic *m = hid_get_drvdata(hdev);

	mutex_lock(&connected_lock);
	if (connected == m)
		connected = NULL;
	mutex_unlock(&connected_lock);
	m->closing = true;
	cancel_delayed_work_sync(&m->setup);
	sysfs_remove_group(&hdev->dev.kobj, &lgmagic_group);
	hid_hw_close(hdev);
	hid_hw_stop(hdev);
}

/* hid_add_device() puts remotes into this group by their name or number */
static const struct hid_device_id lgmagic_devices[] = {
	{ HID_DEVICE(BUS_BLUETOOTH, HID_GROUP_LGMAGIC, HID_ANY_ID, HID_ANY_ID) },
	{ }
};
MODULE_DEVICE_TABLE(hid, lgmagic_devices);

static struct hid_driver lgmagic_driver = {
	.name = "lgmagic",
	.id_table = lgmagic_devices,
	.raw_event = lgmagic_raw_event,
	.probe = lgmagic_probe,
	.remove = lgmagic_remove,
};
module_hid_driver(lgmagic_driver);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("LG Magic Remote");
