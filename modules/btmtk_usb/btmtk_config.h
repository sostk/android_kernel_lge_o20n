/*
 *  Copyright (c) 2016~2018 MediaTek Inc.
*
*  This program is free software; you can redistribute it and/or modify
*  it under the terms of the GNU General Public License version 2 as
*  published by the Free Software Foundation.
*
*  This program is distributed in the hope that it will be useful,
*  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *  See http://www.gnu.org/licenses/gpl-2.0.html for more details.
*/

#ifndef __BTMTK_CONFIG_H__
#define __BTMTK_CONFIG_H__

#include <linux/usb.h>
#include <linux/version.h>

/**
 * Kernel configuration check
 */
#ifndef CONFIG_PM
    #error "ERROR : CONFIG_PM should be turn on."
#endif

/**
 * Support IC configuration
 */
#define SUPPORT_MT7662 1
#define SUPPORT_MT7668 1
#define SUPPORT_MT7663 1


/**
  * Support Feature configuration
  */
#define SUPPORT_DISABLE_USB_PHY_WHEN_SUSPEND 1  //LG WebOS
#define SUPPORT_DISABLE_USB_WAKEUP 1  //LG WebOS

#define USB_CTRL_IO_TIMO        5000  //LG WebOS
#define USB_INTR_MSG_TIMO       5000  //LG WebOS

/**
 * Debug Level Configureation
 */
#define ENABLE_BT_FIFO_THREAD   1

/**
 * BTMTK LOG location, last char must be '/'
 */
/* #define BTMTK_LOG_PATH  "/data/misc/bluedroid/" */
#define BTMTK_LOG_PATH  "/tmp/var/log/"  //LG WebOS

/**
 * USB device ID configureation
 */
static struct usb_device_id btmtk_usb_table[] = {
#if SUPPORT_MT7662
	{USB_DEVICE_AND_INTERFACE_INFO(0x0e8d, 0x7662, 0xe0, 0x01, 0x01), .bInterfaceNumber = 0}, /* MT7662U */
	{USB_DEVICE_AND_INTERFACE_INFO(0x0e8d, 0x76a0, 0xe0, 0x01, 0x01), .bInterfaceNumber = 0}, /* MT7662T */
	{USB_DEVICE_AND_INTERFACE_INFO(0x043e, 0x3106, 0xe0, 0x01, 0x01), .bInterfaceNumber = 0}, /* MT7662TU  LGIT */
#endif

#if SUPPORT_MT7668
	{USB_DEVICE_AND_INTERFACE_INFO(0x0e8d, 0x7668, 0xe0, 0x01, 0x01), .bInterfaceNumber = 0}, /* MT7668U  */
	{USB_DEVICE_AND_INTERFACE_INFO(0x043e, 0x3109, 0xe0, 0x01, 0x01), .bInterfaceNumber = 0}, /* MT7668U LGIT or Arcadyan */
	{USB_DEVICE_AND_INTERFACE_INFO(0x043e, 0x310B, 0xe0, 0x01, 0x01), .bInterfaceNumber = 0}, /* MT7668U LGIT or Arcadyan */
	{USB_DEVICE_AND_INTERFACE_INFO(0x043e, 0x310e, 0xe0, 0x01, 0x01), .bInterfaceNumber = 0}, /* MT7668U LGIT or Arcadyan */
	{USB_DEVICE_AND_INTERFACE_INFO(0x043e, 0x3110, 0xe0, 0x01, 0x01), .bInterfaceNumber = 0}, /* MT7668U Markone */
#endif

#if SUPPORT_MT7663
	{USB_DEVICE_AND_INTERFACE_INFO(0x0e8d, 0x7663, 0xe0, 0x01, 0x01), .bInterfaceNumber = 0}, /* MT7663U */
	{USB_DEVICE_AND_INTERFACE_INFO(0x043e, 0x310c, 0xe0, 0x01, 0x01), .bInterfaceNumber = 0}, /* MT7663U LG IT or Arcadyan */
	{USB_DEVICE_AND_INTERFACE_INFO(0x043e, 0x310f, 0xe0, 0x01, 0x01), .bInterfaceNumber = 0}, /* MT7663U LG IT or Arcadyan */
#endif
    {}
};

/**
 * Fixed STPBT Major Device Id
 */
#define FIXED_STPBT_MAJOR_DEV_ID 111

/**
 * GPIO PIN configureation
 */
#define BT_DONGLE_RESET_GPIO_PIN	220

/**
 * WoBLE by BLE RC
 */
#define SUPPORT_ANDROID 0 /*Linux build fail due to wake_lock, please set SUPPORT_ANDROID 0 for Linux*/
#define SUPPORT_UNIFY_WOBLE 1  //LG WebOS
#define SUPPORT_LEGACY_WOBLE 1  //LG WebOS
#define BT_RC_VENDOR_DEFAULT 0  //LG WebOS
#define BT_RC_VENDOR_S0 0

/**
 * ISOC support
 */
#define ISOC_IF_ALT_MSBC		4
#define ISOC_IF_ALT_CVSD		2
#define ISOC_IF_ALT_DEFAULT		ISOC_IF_ALT_CVSD
#define ISOC_HCI_PKT_SIZE_MSBC	(33 * 3)
#define ISOC_HCI_PKT_SIZE_CVSD	(17 * 3)
#define ISOC_HCI_PKT_SIZE_DEFAULT	ISOC_HCI_PKT_SIZE_CVSD

/**
 * Support reset stack
 */
#define SUPPORT_RESET_STACK 0

#endif /* __BTMTK_CONFIG_H__ */
