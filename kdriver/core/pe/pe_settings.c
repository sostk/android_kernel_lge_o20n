// SPDX-License-Identifier: GPL-2.0
/*
 * Contrast, brightness, colour and tint of the video picture for Android's settings:
 *   /sys/module/o20n_picture/parameters/{contrast,brightness,saturation,hue}
 * The same four values that webOS sets with V4L2_CID_EXT_VPQ_PICTURE_CTRL. They change the video window only, not the
 * menus and not the panel. -1: nobody has set it, the chip still has its own value. "neutral" lists the values that
 * change nothing.
 *
 * "resets" counts how often the driver went back to its own sharpness and noise values. It does that by itself when another
 * kind of picture comes in; hwcomposer then sends LG's tables again.
 */
#include <linux/atomic.h>
#include <linux/kernel.h>
#include <linux/moduleparam.h>
#include <linux/mutex.h>

#include "base_types.h"
#include "os_util.h"
#include "pe_kapi.h"
#include "pe_def.h"
#include "pe_cmn.h"

#undef MODULE_PARAM_PREFIX
#define MODULE_PARAM_PREFIX "o20n_picture."

enum { CONTRAST, BRIGHTNESS, SATURATION, HUE, NUM };

static const int picture_max[NUM] = { 1023, 1023, 255, 255 };
static int picture[NUM] = { -1, -1, -1, -1 };
static DEFINE_MUTEX(picture_lock);

static int picture_write(int what, int value)
{
	switch (what)
	{
	case CONTRAST:
	{
		LX_PE_CMN_CONTRAST_T p = { .win_id = LX_PE_WIN_0, .contrast = value };
		return PE_CMN_SetContrast(&p);
	}
	case BRIGHTNESS:
	{
		LX_PE_CMN_BRIGHTNESS_T p = { .win_id = LX_PE_WIN_0, .brightness = value };
		return PE_CMN_SetBrightness(&p);
	}
	case SATURATION:
	{
		LX_PE_CMN_SATURATION_T p = { .win_id = LX_PE_WIN_0, .saturation = value };
		return PE_CMN_SetSaturation(&p);
	}
	default:
	{
		LX_PE_CMN_HUE_T p = { .win_id = LX_PE_WIN_0, .hue = value };
		return PE_CMN_SetHue(&p);
	}
	}
}

static int picture_set(const char* text, const struct kernel_param* kp)
{
	int what = (int*)kp->arg - picture;
	int value, rc = kstrtoint(text, 0, &value);

	if (rc) return rc;
	if (value < 0 || value > picture_max[what]) return -ERANGE;
	/* the picture driver isn't there yet when the kernel command line is read */
	if (system_state != SYSTEM_RUNNING) return -EAGAIN;
	mutex_lock(&picture_lock);
	rc = picture_write(what, value) == RET_OK ? 0 : -EIO;
	if (!rc) picture[what] = value;
	mutex_unlock(&picture_lock);
	return rc;
}

static const struct kernel_param_ops picture_ops = { .set = picture_set, .get = param_get_int };

module_param_cb(contrast, &picture_ops, &picture[CONTRAST], 0644);
module_param_cb(brightness, &picture_ops, &picture[BRIGHTNESS], 0644);
module_param_cb(saturation, &picture_ops, &picture[SATURATION], 0644);
module_param_cb(hue, &picture_ops, &picture[HUE], 0644);

static char* neutral = "512 512 128 128";
module_param(neutral, charp, 0444);

static atomic_t resets = ATOMIC_INIT(0);

void pe_settings_count_reset(void)
{
	atomic_inc(&resets);
}

static int resets_get(char* text, const struct kernel_param* kp)
{
	return scnprintf(text, PAGE_SIZE, "%d", atomic_read(&resets));
}

static const struct kernel_param_ops resets_ops = { .get = resets_get };
module_param_cb(resets, &resets_ops, NULL, 0444);
