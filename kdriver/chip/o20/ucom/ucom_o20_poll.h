/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _UCOM_O20_POLL_H_
#define _UCOM_O20_POLL_H_

#include <linux/types.h>

int o20_ucom_poll_start(int (*read)(u8 *answer), int (*write)(u8 cmd, u8 *data, int size), int (*last_write)(u8 cmd, u8 *data, int size));	/* read: 3 bytes, below 0 when the micom didn't answer */
void o20_ucom_poll_stop(void);

void o20_ucom_poll_pause(bool pause);
void o20_ucom_poll_wake_key(void);
bool o20_ucom_poll_can_off(void);

/* ucom_o20_standby.c. One command with its data, 0 when the micom took it */
struct o20_ucom_sleep_ops {
	int (*read)(u8 cmd, u8 *data, int size);
	int (*write)(u8 cmd, u8 *data, int size);
};
/* ucom_o20_panel.c, 0 when it worked */
int o20_panel_off(const struct o20_ucom_sleep_ops *ops);
int o20_panel_on(const struct o20_ucom_sleep_ops *ops);
int o20_panel_black(bool black);

void o20_ucom_standby_register(const struct o20_ucom_sleep_ops *ops);
void o20_ucom_poll_user(void);				/* a program asked by itself */

#endif
