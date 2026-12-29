/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _FBDEV_PANEL_H_
#define _FBDEV_PANEL_H_

#include <linux/ioctl.h>
#include <linux/types.h>

struct o20n_panel_picture
{
	__s64	time;		/* CLOCK_MONOTONIC, ns */
	__u32	count;
	__u32	unused;
};

#define O20N_PANEL_SET_RATE	_IO('F', 0xa0)

void FBDEV_PanelPicture(void);

#endif
