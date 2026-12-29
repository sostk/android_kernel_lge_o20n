/*
 * SPDX-License-Identifier: GPL-2.0
 *
 * /dev/o20n_panel: when the panel starts a new picture, and how many it shows a second. 50 is for videos with 25 or 50
 * pictures a second. Not a command of /dev/fb0, because those hold its lock, and nothing could be drawn during the wait.
 *
 * read:  waits for the next picture and gives its time
 * ioctl: 48, 50 or 60, what LG's driver sets by itself for HDMI. The panel shows each picture twice, so it runs at 96, 100 or 120
 */
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/jiffies.h>
#include <linux/ktime.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/sched.h>
#include <linux/spinlock.h>
#include <linux/uaccess.h>
#include <linux/wait.h>

#ifdef PANEL_TEST	/* test module for the emulator, see there */
#include "panel_test.h"
#else
extern int de_kwrap_setfrrate(unsigned char force_free_run, unsigned short rate);
#endif
#include "fbdev_panel.h"

#define PANEL_NORMAL	60

static DEFINE_SPINLOCK(panel_lock);
static DECLARE_WAIT_QUEUE_HEAD(panel_wq);
static struct o20n_panel_picture panel_last;

static DEFINE_MUTEX(panel_rate_mutex);
static struct file* panel_owner;		/* who set the rate */

/** from the interrupt */
void FBDEV_PanelPicture(void)
{
	unsigned long flags;

	spin_lock_irqsave(&panel_lock, flags);
	panel_last.time = ktime_to_ns(ktime_get());
	panel_last.count++;
	spin_unlock_irqrestore(&panel_lock, flags);
	wake_up_interruptible_all(&panel_wq);
}

static struct o20n_panel_picture panel_now(void)
{
	struct o20n_panel_picture p;
	unsigned long flags;

	spin_lock_irqsave(&panel_lock, flags);
	p = panel_last;
	spin_unlock_irqrestore(&panel_lock, flags);
	return p;
}

static ssize_t panel_read(struct file* f, char __user* to, size_t size, loff_t* pos)
{
	struct o20n_panel_picture p = panel_now();
	u32 before = p.count;
	long rc;

	if (size < sizeof(p)) return -EINVAL;
	rc = wait_event_interruptible_timeout(panel_wq, (p = panel_now()).count != before, msecs_to_jiffies(100));
	if (rc < 0) return rc;
	if (!rc) return -ETIMEDOUT;
	return copy_to_user(to, &p, sizeof(p)) ? -EFAULT : sizeof(p);
}

static long panel_ioctl(struct file* f, unsigned int cmd, unsigned long rate)
{
	int rc;

	if (cmd != O20N_PANEL_SET_RATE) return -ENOTTY;
	if (rate != 48 && rate != 50 && rate != 60) return -EINVAL;
	mutex_lock(&panel_rate_mutex);
	rc = de_kwrap_setfrrate(0, rate);
	if (!rc) panel_owner = rate == PANEL_NORMAL ? NULL : f;
	mutex_unlock(&panel_rate_mutex);
	return rc ? -EIO : 0;
}

static int panel_release(struct inode* i, struct file* f)
{
	mutex_lock(&panel_rate_mutex);
	if (panel_owner == f)
	{
		de_kwrap_setfrrate(0, PANEL_NORMAL);
		panel_owner = NULL;
	}
	mutex_unlock(&panel_rate_mutex);
	return 0;
}

static const struct file_operations panel_ops =
{
	.owner			= THIS_MODULE,
	.release		= panel_release,
	.read			= panel_read,
	.unlocked_ioctl	= panel_ioctl,
	.compat_ioctl	= panel_ioctl,
	.llseek			= noop_llseek,
};

static struct miscdevice panel_dev =
{
	.minor	= MISC_DYNAMIC_MINOR,
	.name	= "o20n_panel",
	.fops	= &panel_ops,
};

#ifndef PANEL_TEST
static int __init panel_init(void)
{
	return misc_register(&panel_dev);
}
device_initcall(panel_init);
#endif
