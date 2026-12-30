/*
 * Switches the C1's OLED panel off before the real standby and on again after it. Order, commands and waits are those of LG's
 * panelcontroller (its values "qsm+" for this panel). Not for "Screen off": that only makes the picture black.
 *
 * The micom switches the supplies: 0x3a the panel's own, 0x81 the 24 V for the pixels, 0x36 and 0x37 the panel's driver stage.
 * GPIOs: 16 the panel says that it is ready, 17 allows its control lines (I2C), 58 "DPC".
 *
 * SPDX-License-Identifier: GPL-2.0
 */
#include <linux/delay.h>
#include <linux/gpio.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/mutex.h>

#include "ucom_o20_poll.h"

#define READY_MS	7000	/* then LG switches the TV off */
#define I2C_MS		500	/* from the panel's supply on */
#define STABLE_MS	300	/* from "ready" on */

enum { READY, I2C, DPC };
static struct gpio pins[] = {
	[READY]	= { 16, GPIOF_IN, "panel ready" },
	[I2C]	= { 17, 0, "panel i2c" },
	[DPC]	= { 58, 0, "panel dpc" },
};
static int before[ARRAY_SIZE(pins)];	/* what webOS had set */
static bool have_pins, touched;

/* kdriver/core: 0 when it worked */
extern int OVI_HAL_SetChannelPower(unsigned char on);
extern int vbe_set_black(bool black);

static DEFINE_MUTEX(black_lock);
static bool black_wanted, black_held;

/* Android's wish. While the panel isn't ready it stays black */
int o20_panel_black(bool black)
{
	int ret;

	mutex_lock(&black_lock);
	black_wanted = black;
	ret = vbe_set_black(black || black_held);
	mutex_unlock(&black_lock);
	return ret;
}

static void hold_black(bool hold)
{
	mutex_lock(&black_lock);
	black_held = hold;
	if (vbe_set_black(hold || black_wanted))
		pr_err("panel: black %d doesn't work\n", hold);
	mutex_unlock(&black_lock);
}

static int get_pins(void)
{
	int i, ret;

	if (have_pins)
		return 0;
	for (i = 0; i < ARRAY_SIZE(pins); i++) {
		ret = gpio_request(pins[i].gpio, pins[i].label);
		if (ret) {
			pr_err("panel: no GPIO %u: %d\n", pins[i].gpio, ret);
			while (i--)
				gpio_free(pins[i].gpio);
			return ret;
		}
		before[i] = !!gpio_get_value_cansleep(pins[i].gpio);
	}
	gpio_direction_input(pins[READY].gpio);
	have_pins = true;
	return 0;
}

static int supply(const struct o20_ucom_sleep_ops *ops, u8 cmd, u8 on)
{
	int ret = ops->write(cmd, &on, 1);

	if (ret)
		pr_err("panel: the micom doesn't take %02x %u: %d\n", cmd, on, ret);
	return ret;
}

/* After the 24 V, which nothing glows without. From there on it goes on when something fails */
static int switch_rest_off(const struct o20_ucom_sleep_ops *ops)
{
	int ret = ops->write(0x37, NULL, 0);

	gpio_direction_output(pins[DPC].gpio, 0);
	gpio_direction_output(pins[I2C].gpio, 0);
	msleep(10 + 5);
	ret |= OVI_HAL_SetChannelPower(0);
	msleep(30);
	ret |= supply(ops, 0x3a, 0);
	return ret ? -EIO : 0;
}

/* After an error o20_panel_on() is right, too: it does nothing if nothing was changed here */
int o20_panel_off(const struct o20_ucom_sleep_ops *ops)
{
	int ret = get_pins();

	if (ret)
		return ret;
	if (!gpio_get_value_cansleep(pins[READY].gpio)) {
		pr_err("panel: doesn't say that it is ready although it is on, not switched off\n");
		return -ENODEV;
	}
	hold_black(true);
	msleep(30);
	ret = supply(ops, 0x81, 0);
	if (ret) {	/* still on */
		hold_black(false);
		return ret;
	}
	touched = true;
	ret = switch_rest_off(ops);
	pr_info("panel: off: %d, ready %d, i2c was %d, dpc was %d\n", ret, gpio_get_value_cansleep(pins[READY].gpio), before[I2C], before[DPC]);
	return ret;
}

/* Takes up to 8 s, the micom must get its questions meanwhile. After an error the panel is off */
int o20_panel_on(const struct o20_ucom_sleep_ops *ops)
{
	unsigned long start;
	int ret, i;

	if (!touched)
		return 0;
	hold_black(true);	/* the chip has forgotten it */
	ret = supply(ops, 0x3a, 1);
	start = jiffies;
	msleep(10);
	ret |= OVI_HAL_SetChannelPower(1);
	msleep(360);
	if (!ret)
		ret = supply(ops, 0x81, 1);
	if (!ret)
		ret = ops->write(0x36, NULL, 0);
	if (ret) {
		ret = -EIO;
		goto off;
	}
	i = I2C_MS - (int)jiffies_to_msecs(jiffies - start);
	if (i > 0)
		msleep(i);
	gpio_direction_output(pins[I2C].gpio, before[I2C]);
	for (i = 0; !gpio_get_value_cansleep(pins[READY].gpio); i += 100) {
		if (i >= READY_MS) {
			ret = -ETIMEDOUT;
			goto off;
		}
		msleep(100);
	}
	hold_black(false);
	msleep(STABLE_MS);
	gpio_direction_output(pins[DPC].gpio, before[DPC]);
	touched = false;
	pr_info("panel: on after %u ms\n", jiffies_to_msecs(jiffies - start));
	return 0;
off:
	pr_err("panel: didn't come on: %d, switching it off\n", ret);
	supply(ops, 0x81, 0);
	switch_rest_off(ops);
	return ret;
}
