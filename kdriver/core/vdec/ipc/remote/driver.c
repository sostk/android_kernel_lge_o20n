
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

#include "ves/ves_cpb.h"
#include "ves/ves_auib.h"
#include "decoder.h"
#include "vo.h"

#include "ipc.h"
#include "ipc_vdec.h"
#include "ipc_util.h"
#include "call.h"
#include "remote/ipc_remote_common.h"

//#define LOG_PRINTK
//#define LOG_NAME ipc_vinf
//#define LOG_LEVEL log_level_warning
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

logm_define(ipc_vinf, log_level_warning);

struct ipc *vdec_ipc;

static int ipc_handler(struct ipc *ipc, void *data, int size)
{
	struct ipc_param_arg *arg = data;

	if (size < sizeof(struct ipc_param_arg)) {
		log_error("Oops? size %d\n", size);
		return -1;
	}

	log_debug("got %c%c%c%c(%x), priv %x, size %d\n", (arg->call >> 0) & 0xff,
			  (arg->call >> 8) & 0xff, (arg->call >> 16) & 0xff,
			  (arg->call >> 24) & 0xff, arg->call, arg->priv, size);

	if (arg->call < ipc_local_call_last) {
		ipc_call_func_t func;
		unsigned int *ipc_arg = (unsigned int *)(arg + 1);
		int ret;

		func = ipc_local_call_func(arg->call);

		log_debug("call %s()\n", ipc_local_call_name(arg->call));
		ret = func(arg->priv, ipc_arg, size - sizeof(uint32_t) * 2);
		log_debug("call %s(). ret:%x\n", ipc_local_call_name(arg->call), ret);

		return ret;
	}

#define C(a, b, c, d) ((a << 0) | (b << 8) | (c << 16) | (d << 24))
	/* some others... */
	if (arg->call == C('u', 'c', 'o', 'm')) {
		const char *command = (unsigned char *)(arg + 1);

		log_info("user command\n");
		log_info("command string : %s\n", command);
		return ipc_user_command(ipc, command);
	}

	log_warning("unknown argument\n");
	ipc_dump(data, size);

	return 0;
}

static int vdec_status(struct ipc *ipc, uint32_t type, uint32_t target_number,
					   uint32_t offs, uint32_t size)
{
	char *proc_name;
	char command[128];

	proc_name = NULL;
	if (type == ipc_vdec_type_proc_vdec_status) {
		struct handle *h;

		h = search_handle((void *)target_number, NULL);
		if (!h)
			return 0;

		if (h->dec)
			proc_name = h->dec->proc_name;

		snprintf(command, sizeof(command),
				 "read:/proc/lxvdec/%s/status:ENDOFREAD_%04d", proc_name,
				 offs % 10000);
		command[sizeof(command) - 1] = 0;
	} else if (type == ipc_vdec_type_proc_vout_status) {
		struct handle *h;

		h = search_handle(NULL, (void *)target_number);
		if (!h)
			return 0;

		if (h->out)
			proc_name = h->out->proc_name;

		snprintf(command, sizeof(command),
				 "read:/proc/lxvo/%s/status:ENDOFREAD_%04d", proc_name,
				 offs % 10000);
		command[sizeof(command) - 1] = 0;
	} else if (type == ipc_vdec_type_proc_vdisp) {
		switch (target_number) {
		case 1:
			proc_name = "deif";
			break;
		case 2:
			proc_name = "rate";
			break;
		case 3:
			proc_name = "sync";
			break;
		case 4:
			proc_name = "vdisp";
			break;
		case 5:
			proc_name = "vsync";
			break;
		}

		snprintf(command, sizeof(command),
				 "read:/proc/lxvo/vdisp/%s:ENDOFREAD_%04d", proc_name,
				 offs % 10000);
		command[sizeof(command) - 1] = 0;
	} else
		log_warning("Oops %d\n", type);

	ipc_user_command(ipc, command);

	return 0;
}

static int ping_number;
static void got_ping(struct work_struct *work)
{
	log_debug("got ping. %d\n", ping_number);
	ipc_send(vdec_ipc, ipc_vdec_type_pong, 0, ping_number, 0, NULL);
}

static DECLARE_WORK(ping_work, got_ping);

static int ipc_handler_irq(struct ipc *ipc, uint32_t type,
						   uint32_t target_number, uint32_t offs, uint32_t size)
{
	log_noti("got %d\n", type);

	switch (type) {
	case ipc_vdec_type_suspend:
		log_noti("suspend...\n");
		ipc_user_command(ipc, "suspend");
		break;

	case ipc_vdec_type_proc_vdec_status:
	case ipc_vdec_type_proc_vout_status:
	case ipc_vdec_type_proc_vdisp:
		log_noti("read proc...\n");
		vdec_status(ipc, type, target_number, offs, size);
		break;

	case ipc_vdec_type_ping:
		ping_number = offs;
		queue_work(system_wq, &ping_work);
		break;

	default:
		log_warning("unknown type. %d\n", type);
		return -1;
	}

	return 0;
}

static int ipc_ioctl(unsigned int cmd, unsigned long arg)
{
	if (cmd == LXIPC_IO_UART)
		return ipc_send_ioctl(vdec_ipc, C('u', 'a', 'r', 't'), arg);

	if (cmd == LXIPC_IO_JTAG)
		return ipc_send_ioctl(vdec_ipc, C('j', 't', 'a', 'g'), arg);

	return -ENOIOCTLCMD;
}

static int init_driver(void)
{
	printk("vdec ipc interface\n");

	vdec_ipc = ipc_vdec_init(ipc_handler, ipc_handler_irq, NULL, ipc_ioctl);
	if (!vdec_ipc) {
		log_error("Oops\n");
		return -1;
	}

	return 0;
}

static void exit_driver(void)
{
	ipc_vdec_exit();
}

module_init(init_driver);
module_exit(exit_driver);

MODULE_AUTHOR("LGE");
MODULE_DESCRIPTION("LG IPC driver");
MODULE_LICENSE("GPL");
