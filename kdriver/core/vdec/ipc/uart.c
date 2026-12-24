
#include <linux/module.h>
#include <linux/serial_core.h>
#include <linux/tty_flip.h>

#include "uart.h"

#define debug(f, a...)                                                         \
	do {                                                                       \
		if (debug_level > 0)                                                   \
			printk(KERN_DEBUG "%s, %s.%d: " f, dev->name, __func__, __LINE__,  \
				   ##a);                                                       \
	} while (0)
#define error(f, a...)                                                         \
	do {                                                                       \
		printk(KERN_ERR "%s, %s.%d: " f, dev->name, __func__, __LINE__, ##a);  \
	} while (0)

static int debug_level;
module_param_named(debug_uart, debug_level, int, 0644);

int ipc_uart_tx(struct dev *dev)
{
	struct uart_port *port = &dev->uart_port;
	struct circ_buf *xmit = &port->state->xmit;
	int space;
	int buffered;
	int count1, count2;
	uint32_t head, tail;
	int copied = 0;

	debug("tx...\n");

	if (!xmit->buf)
		return 0;

	head = dev->uart_send.reg->head;
	tail = dev->uart_send.reg->tail;

check_again:
	/* transmit buffer size */
	if (xmit->tail <= xmit->head)
		buffered = xmit->head - xmit->tail;
	else
		buffered = UART_XMIT_SIZE - xmit->tail;

	/* queue empty size */
	space = tail - 1 - head;
	if (space < 0)
		space += dev->uart_send.size;
	if (buffered > space)
		buffered = space;

	if (!buffered) {
		debug("sent %d bytes\n", copied);
		if (copied > 0) {
			dev->uart_send.reg->head = head;
			dev->ipc.irq_send(&dev->ipc);
		}

		return copied;
	}

	/* copy byte counts */
	count1 = buffered;
	count2 = 0;
	if (tail < head) {
		if (count1 > dev->uart_send.size - head) {
			count1 = dev->uart_send.size - head;
			count2 = buffered - count1;
		}
	}

	/* copy the buffer */
	debug("uart h%d  t%d, copy %d %d, xmit h%d t%d\n", head, tail, count1,
		  count2, xmit->head, xmit->tail);
	if (count1 > 0)
		memcpy(dev->uart_send.base + head, xmit->buf + xmit->tail, count1);
	if (count2 > 0)
		memcpy(dev->uart_send.base, xmit->buf + xmit->tail, count2);

	xmit->tail = (xmit->tail + buffered) % UART_XMIT_SIZE;
	head = (head + buffered) % dev->uart_send.size;
	;
	copied += buffered;

	goto check_again;
}

int ipc_uart_rx(struct dev *dev)
{
	struct uart_port *port = &dev->uart_port;
	uint32_t head, tail;
	int buffered;
	int moved;
	int copied = 0;

	head = dev->uart_receive.reg->head;
	tail = dev->uart_receive.reg->tail;

	if (head == tail)
		return 0;

	debug("rx...\n");

	if (!(dev->uart_flags & UART_FLAGS_RX_RUNNING)) {
		debug("no rx..\n");

		dev->uart_receive.reg->tail = head;
		dev->ipc.irq_send(&dev->ipc);

		if (tail <= head)
			return head - tail;
		else
			return head - tail + dev->uart_receive.size;
	}

check_again:
	if (tail <= head)
		buffered = head - tail;
	else
		buffered = dev->uart_receive.size - tail;
	if (!buffered) {
		debug("received %d bytes\n", copied);
		if (copied > 0) {
			tty_flip_buffer_push(&port->state->port);

			dev->uart_receive.reg->tail = tail;
			dev->ipc.irq_send(&dev->ipc);
		}

		return copied;
	}

	moved = tty_insert_flip_string(&port->state->port,
								   dev->uart_receive.base + tail, buffered);
	debug("uart h%d  t%d, %d buffered, %d moved\n", head, tail, buffered,
		  moved);

	tail += moved;
	tail %= dev->uart_receive.size;
	copied += moved;

	goto check_again;
}

static unsigned int tx_empty(struct uart_port *port)
{
	struct dev *dev = container_of(port, struct dev, uart_port);

	debug("head %d, tail %d\n", dev->uart_send.reg->head,
		  dev->uart_send.reg->tail);

	if (dev->uart_send.reg->head == dev->uart_send.reg->tail)
		return TIOCSER_TEMT;

	return 0;
}

static void set_mctrl(struct uart_port *port, unsigned int mctrl)
{
	struct dev *dev = container_of(port, struct dev, uart_port);

	debug("%x\n", mctrl);
}

static unsigned int get_mctrl(struct uart_port *port)
{
	return TIOCM_CAR | TIOCM_CTS | TIOCM_DSR;
}

static void stop_tx(struct uart_port *port)
{
	struct dev *dev = container_of(port, struct dev, uart_port);

	debug("\n");
}

static inline bool queue_full(struct dev *dev)
{
	return ((dev->uart_send.reg->head + 1) % dev->uart_send.size) ==
		   dev->uart_send.reg->tail;
}

static void start_tx(struct uart_port *port)
{
	struct dev *dev = container_of(port, struct dev, uart_port);

	if (port->x_char) {
		int head;
		unsigned char *queue = dev->uart_send.base;

		while (queue_full(dev))
			barrier();

		head = dev->uart_send.reg->head;
		queue[head] = port->x_char;
		head++;
		head %= dev->uart_send.size;
		dev->uart_send.reg->head = head;

		port->x_char = 0;

		dev->ipc.irq_send(&dev->ipc);

		return;
	}

	ipc_uart_tx(dev);
}

static void stop_rx(struct uart_port *port)
{
	struct dev *dev = container_of(port, struct dev, uart_port);

	debug("\n");
	dev->uart_flags &= ~UART_FLAGS_RX_RUNNING;
}

static void break_ctl(struct uart_port *port, int ctl)
{
	struct dev *dev = container_of(port, struct dev, uart_port);

	debug("\n");
}

static int startup(struct uart_port *port)
{
	struct dev *dev = container_of(port, struct dev, uart_port);

	debug("\n");

	dev->uart_flags = UART_FLAGS_RX_RUNNING;

	return 0;
}

static void shutdown(struct uart_port *port)
{
	struct dev *dev = container_of(port, struct dev, uart_port);

	debug("\n");
	dev->uart_flags &= ~UART_FLAGS_RX_RUNNING;
}

static void set_termios(struct uart_port *port, struct ktermios *new,
						struct ktermios *old)
{
	struct dev *dev = container_of(port, struct dev, uart_port);

	debug("\n");
}

#ifdef __XTENSA__
static void set_ldisc(struct uart_port *port, int new)
#else
static void set_ldisc(struct uart_port *port, struct ktermios *t)
#endif
{
	struct dev *dev = container_of(port, struct dev, uart_port);

	debug("\n");
}

static void release_port(struct uart_port *port)
{
	struct dev *dev = container_of(port, struct dev, uart_port);

	debug("\n");
}

static int request_port(struct uart_port *port)
{
	struct dev *dev = container_of(port, struct dev, uart_port);

	debug("\n");

	return 0;
}

static void config_port(struct uart_port *port, int type)
{
	struct dev *dev = container_of(port, struct dev, uart_port);

	debug("\n");
}

static struct uart_ops ops = {
	.tx_empty = tx_empty,
	.set_mctrl = set_mctrl,
	.get_mctrl = get_mctrl,
	.stop_tx = stop_tx,
	.start_tx = start_tx,
	.stop_rx = stop_rx,
	.break_ctl = break_ctl,
	.startup = startup,
	.shutdown = shutdown,
	.set_termios = set_termios,
	.set_ldisc = set_ldisc,
	.release_port = release_port,
	.request_port = request_port,
	.config_port = config_port,
};

int ipc_uart_init(struct dev *dev)
{
	int ret;

	dev->uart_driver.owner = THIS_MODULE;
	dev->uart_driver.driver_name = "lxipc";
	dev->uart_driver.dev_name = "ttyLXIPC";
	dev->uart_driver.nr = 1;
	dev->uart_port.ops = &ops;
	dev->uart_port.type = 999;

	/* make virtual serial device for tty */
	ret = uart_register_driver(&dev->uart_driver);
	if (ret < 0) {
		printk(KERN_ERR "cannot register uart driver. %d\n", ret);
		return ret;
	}
	//dev->uart_driver.tty_driver->init_termios.c_oflag &= ~OPOST;

	ret = uart_add_one_port(&dev->uart_driver, &dev->uart_port);
	if (ret < 0) {
		printk(KERN_ERR "cannot add uart port. %d\n", ret);
		return ret;
	}

	return 0;
}
