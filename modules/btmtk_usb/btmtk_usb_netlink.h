/*
*  Copyright (c) 2016 MediaTek Inc.
*
*  This program is free software; you can redistribute it and/or modify
*  it under the terms of the GNU General Public License version 2 as
*  published by the Free Software Foundation.
*
*  This program is distributed in the hope that it will be useful,
*  but WITHOUT ANY WARRANTY; without even the implied warranty of
*  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
*  GNU General Public License for more details.
*/
#ifndef __BTMTK_USB_NETLINK_H__
#define __BTMTK_USB_NETLINK_H__

#define SUPPORT_NETLINK 1

/**
 * Extern functions
 */
void btmtk_nl_init(void);
void btmtk_nl_exit(void);
void btmtk_nl_unicast(int usb_state, int fops_state);
#endif /* __BTMTK_USB_NETLINK_H__ */
