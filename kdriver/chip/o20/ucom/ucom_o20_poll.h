/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _UCOM_O20_POLL_H_
#define _UCOM_O20_POLL_H_

#include <linux/types.h>

int o20_ucom_poll_start(int (*read)(u8 *answer), int (*write)(u8 cmd, u8 *data, int size));	/* read: 3 bytes, below 0 when the micom didn't answer */
void o20_ucom_poll_stop(void);
void o20_ucom_poll_user(void);				/* a program asked by itself */

#endif
