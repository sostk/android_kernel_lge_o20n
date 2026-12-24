
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/sched.h>
#include <linux/wait.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/list.h>
#include <linux/slab.h>
#include <linux/poll.h>
#include <linux/dma-mapping.h>
#include <linux/proc_fs.h>
#ifdef __XTENSA__
#include <linux/pci.h>
#include <linux/dma-mapping.h>
#endif

#include "ves/ves_cpb.h"
#include "ves/ves_auib.h"
#include "decoder.h"
#include "vo.h"
#include "hal/vdec_base.h"

#include "ipc.h"
#include "ipc_vdec.h"
#include "ipc_util.h"
#include "call.h"
#include "remote/ipc_remote_common.h"

#include "log.h"

#include "include/lxipc.h"

#define log_error(format, args...) logm_error(ipc_vinf, format, ##args)
#define log_warning(format, args...) logm_warning(ipc_vinf, format, ##args)
#define log_noti(format, args...) logm_noti(ipc_vinf, format, ##args)
#define log_info(format, args...) logm_info(ipc_vinf, format, ##args)
#define log_debug(format, args...) logm_debug(ipc_vinf, format, ##args)
#define log_trace(format, args...) logm_trace(ipc_vinf, format, ##args)
#define log_user1(format, args...) logm_user(ipc_vinf, 1, format, ##args)
#define log_user2(format, args...) logm_user(ipc_vinf, 2, format, ##args)
#define log_user3(format, args...) logm_user(ipc_vinf, 3, format, ##args)
#define log_enabled(level) logm_enabled(ipc_vinf, level)

#ifdef __XTENSA__
#define cache_sync(p, s, d) consistent_sync(p, s, d)
//#define cache_sync(p,s,d)	do{}while(0)
#else
#define cache_sync(p, s, d)                                                    \
	do {                                                                       \
	} while (0)
#endif

extern struct ipc *vdec_ipc;

int ipc_vdec_queue_write(void *src, size_t len)
{
	ssize_t written;
	struct dev *dev = container_of(vdec_ipc, struct dev, ipc);
	struct queues *pipe = &dev->pipe;
	struct queue *s = pipe->send;

	written = 0;
	while (len > 0) {
		int ret;
		int c;
		int h, t;

		ret = wait_event_interruptible_timeout(
				pipe->wait, s->tail != (s->head + 1) % s->size, HZ);
		if (ret <= 0) {
			log_warning("ret:%d written:%d\n", ret, written);
			return -1;
		}

		h = s->head;
		t = s->tail;

		if (t <= h) {
			if (h == 0 || t == 0)
				c = s->size - h - 1;
			else
				c = s->size - h;
		} else
			c = t - h - 1;

		if (c > len)
			c = len;

		log_debug("tail:%05x, head:%05x, c:%d\n", t, h, c);

		memcpy(vdec_ipc->arg_base + s->addr + h, src + written, c);
		cache_sync(vdec_ipc->arg_base + s->addr + h, c, PCI_DMA_TODEVICE);

		written += c;
		h += c;
		h %= s->size;
		len -= c;

		s->head = h;
		vdec_ipc->irq_send(vdec_ipc);
	}

	log_debug("written %zd\n", written);

	return 0;
}
EXPORT_SYMBOL(ipc_vdec_queue_write);

int ipc_vdec_map_grain_block_mem(phys_addr_t info)
{
	uint32_t arg[1];
	int ret, call_ret;

	info -= VDEC_ROM_OFFSET;

	log_trace("ipc_vdec_map_grain_block_mem:%x\n", info);

	arg[0] = (unsigned int)info;
	ret = 0;
	call_ret = ipc_call(vdec_ipc, 0, ipc_map_grain_block_mem, arg, sizeof(arg),
						IPC_CALL_DATA_DIR_WR, &ret);
	if (call_ret < 0)
		log_warning("call failed %d\n", call_ret);

	return ret;
}
EXPORT_SYMBOL(ipc_vdec_map_grain_block_mem);

int ipc_vdec_generate_grain_block(void)
{
	int ret, call_ret;

	log_trace("ipc_vdec_generate_grain_block\n");

	ret = 0;
	call_ret = ipc_call_high_priority(vdec_ipc, 0, ipc_generate_grain_block,
									  NULL, 0, IPC_CALL_DATA_DIR_WR, &ret);
	if (call_ret < 0)
		log_warning("call failed %d\n", call_ret);

	return ret;
}
EXPORT_SYMBOL(ipc_vdec_generate_grain_block);

int ipc_vdec_unmap_grain_block_mem(void)
{
	int ret, call_ret;

	log_trace("ipc_vdec_unmap_grain_block_mem\n");

	ret = 0;
	call_ret =
			ipc_call(vdec_ipc, 0, ipc_unmap_grain_block_mem, NULL, 0, 0, &ret);
	if (call_ret < 0)
		log_warning("call failed %d\n", call_ret);

	return ret;
}
EXPORT_SYMBOL(ipc_vdec_unmap_grain_block_mem);

int ipc_vdec_kick_te(unsigned int pdec)
{
	uint32_t arg[1];
	int ret, call_ret;

	log_info("ipc_kick_te for pdec%d\n", pdec);

	arg[0] = pdec;
	ret = 0;
	call_ret = ipc_call(vdec_ipc, 0, ipc_kick_te, arg, sizeof(arg),
						IPC_CALL_DATA_DIR_WR, &ret);
	if (call_ret < 0)
		log_warning("call failed %d\n", call_ret);

	return ret;
}
EXPORT_SYMBOL(ipc_vdec_kick_te);

int ipc_vdec_bus_port_set(unsigned int on)
{
	uint32_t arg[1];
	int ret, call_ret;

	log_info("ipc_vdec_bus_port_set on%d\n", on);

	arg[0] = on;
	ret = 0;
	call_ret = ipc_call(vdec_ipc, 0, ipc_bus_port_set, arg, sizeof(arg),
						IPC_CALL_DATA_DIR_WR, &ret);
	if (call_ret < 0)
		log_warning("call failed %d\n", call_ret);

	return ret;
}
EXPORT_SYMBOL(ipc_vdec_bus_port_set);

int ipc_vdec_syntop_set(unsigned int num, int on, unsigned int offset)
{
	uint32_t arg[3];
	int ret, call_ret;

	log_info("ipc_vdec_syntop_set vdec%d on:%d offset:%d\n", num, on, offset);

	arg[0] = num;
	arg[1] = on;
	arg[2] = offset;
	ret = 0;
	call_ret = ipc_call(vdec_ipc, 0, ipc_clockgate, arg, sizeof(arg),
						IPC_CALL_DATA_DIR_WR, &ret);
	if (call_ret < 0)
		log_warning("call failed %d\n", call_ret);

	return ret;
}
EXPORT_SYMBOL(ipc_vdec_syntop_set);

int ipc_vdec_update_poll(struct handle *h, vdec_t *d, int noirq)
{
	unsigned int poll;
	unsigned long flag;

	if (!h) {
		h = search_handle(d, NULL);
		if (h == NULL)
			return -1;
	}

	spin_lock_irqsave(&h->dec_poll_lock, flag);

	poll = vdec_poll(d, NULL, NULL);

	if ((poll & POLLIN) || (poll != h->dec_poll)) {
		log_debug("set decoder poll. %x->%x(%s%s%s%s%s)\n", h->dec_poll, poll,
				  (poll & POLLIN) ? "IN" : "",
				  (poll & POLLIN) && (poll & POLLOUT) ? "," : "",
				  (poll & POLLOUT) ? "OUT" : "",
				  (poll & POLLOUT) && (poll & POLLERR) ? "," : "",
				  (poll & POLLERR) ? "ERR" : "");

		if (noirq)
			ipc_send_noirq(vdec_ipc, ipc_vdec_type_poll_vdec, (uint32_t)d, poll,
						   0, NULL);
		else
			ipc_send(vdec_ipc, ipc_vdec_type_poll_vdec, (uint32_t)d, poll, 0,
					 NULL);
		h->dec_poll = poll;
	}
	spin_unlock_irqrestore(&h->dec_poll_lock, flag);

	return 0;
}

static int _ipc_vdec_ioctl(struct handle *h, unsigned int cmd,
						   unsigned long arg)
{
	vdec_t *d = h->dec;
	int ret;
	//union ioctl_args *a = (void*)arg;

	log_debug("vdec ioctl(%p, %x, %lx)\n", d, cmd, arg);

	ret = vdec_ioctl(d, cmd, arg, 0);

	log_debug("vdec ioctl(%p, %x, %lx) = %d\n", d, cmd, arg, ret);

	switch (cmd) {
#if 0
		/* control cache */
	case LX_VDEC_GET_NOTI_INFO:
	case LX_VDEC_GET_NOTI_INFO_WAIT: {
		void *start;
		int size1, size2;
		dma_addr_t da;

		if (a->buffer_info.read_offset <=
				a->buffer_info.write_offset)
		{
			size1 = a->buffer_info.write_offset -
				a->buffer_info.read_offset;
			size2 = 0;
		}
		else
		{
			size1 = a->buffer_info.size -
				a->buffer_info.read_offset;
			size2 = a->buffer_info.write_offset;
		}

		printk ("noti info. %d, %d\n",
				a->buffer_info.read_offset,
				a->buffer_info.write_offset
				);
		start = (void*)a->buffer_info.addr+a->buffer_info.read_offset;
		if (size1 > 0)
		{
			printk ("map1 %p(%d)\n",
					start,
					size1);
			da = dma_map_single (NULL,
					start,
					size1,
					DMA_TO_DEVICE
					);
			dma_unmap_single (NULL,
					da, size1, DMA_TO_DEVICE);

			{
				int size = size1;
				static int diffcnt;

				if (size > 0x80)
					size = 0x80;

				*(uint32_t*)0xf0000870 = start;
				*(uint32_t*)0xf0000874 = size;

				ipc_call (vdec_ipc, NULL, 0);

				if (memcmp (0xf0000880, start, size))
				{
					diffcnt++;

					if (diffcnt < 16)
					{
						printk ("diff %d\n", diffcnt);
						dump (start, size);
						dump (0xf0000880, size);
					}
				}
			}
		}
		if (size2 > 0)
		{
			printk ("map2 %lx(%d)\n",
					a->buffer_info.addr,
					size2);
			da = dma_map_single (NULL,
					a->buffer_info.addr,
					size2,
					DMA_TO_DEVICE
				       );
			dma_unmap_single (NULL,
					da, size2, DMA_TO_DEVICE);
		}

		break;
	}
#endif

		/* update poll status */
	case LX_VDEC_SET_NOTI_TAIL:
	case LX_VDEC_PUT_ES_BUFFER:
	case LX_VDEC_SET_DECODING_QUEUE_SIZE:
		ipc_vdec_update_poll(h, h->dec, 1);
		break;

	default:
		break;
	}

	return ret;
}

int ipc_vdec_open(unsigned int *priv, unsigned int *arg, int size)
{
	vdec_t *d;

	log_info("vdec open()\n");
	d = vdec_open(NULL);
	if (d) {
		struct handle *h;

		h = new_handle();
		if (h == NULL) {
			vdec_close(d);
			return -ENOMEM;
		}

		h->dec = d;
	}

	return (int)d;
}

int ipc_vdec_close(unsigned int *priv, unsigned int *arg, int size)
{
	vdec_t *d = (void *)priv;

	if (del_handle(d, NULL) < 0) {
		log_error("vdec close() failed for %p\n", d);
		return -EIO;
	}

	log_info("vdec close()\n");
	return vdec_close(d);
}

typedef int (*get_func)(int type, unsigned char *in, unsigned char *out,
						int size);
static get_func get_result = NULL;

void ipc_register_get_result(get_func a)
{
	get_result = a;
}
EXPORT_SYMBOL(ipc_register_get_result);

int ipc_vdec_ioctl(unsigned int *priv, unsigned int *arg, int size)
{
	vdec_t *d = (void *)priv;
	struct handle *h = NULL;

	unsigned int ioctl_cmd = arg[0];
	unsigned long ioctl_arg = (unsigned long)arg[1];

	h = search_handle(d, NULL);
	if (h == NULL)
		return -EIO;

	if (_IOC_SIZE(ioctl_cmd) > 0)
		ioctl_arg = (unsigned long)(arg + 2);

	return _ipc_vdec_ioctl(h, ioctl_cmd, ioctl_arg);
}

int ipc_get_ta_vdec_info(unsigned int *priv, unsigned int *arg, int size)
{
	unsigned int *te_ta_mem = NULL;

	te_ta_mem = (unsigned int *)vdec_remap(arg[0], 12);
	arg[1] = te_ta_mem[0];
	arg[2] = te_ta_mem[1];
	arg[3] = te_ta_mem[2];
	vdec_unmap(te_ta_mem);

	return 0;
}

int ipc_get_vdec_info(unsigned int *priv, unsigned int *arg, int size)
{
	if (get_result && arg) {
		unsigned int *buf;
		buf = arg;

		get_result(*buf, (unsigned char *)(buf + 1), (unsigned char *)(buf + 5),
				   16);
	}

	return 0;
}
