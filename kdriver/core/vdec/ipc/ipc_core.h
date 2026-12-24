#ifndef _IPC_CORE_H_
#define _IPC_CORE_H_

#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/wait.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/mutex.h>
#include <linux/serial_core.h>

#include "ipc.h"

enum argument_type {
	type_new,
	type_kill,
	type_return,

	type_pipe,
	type_log,
	type_ioctl,

	type_new_high_priority,
};

struct queue {
	volatile uint32_t addr;
	volatile uint32_t size;
	volatile uint32_t head;
	volatile uint32_t tail;
};

struct queue2 {
	void *base;
	uint32_t size;
	struct {
		volatile uint32_t head;
		volatile uint32_t tail;
	} * reg;
};

struct dev;
struct queues {
	struct queue *send;
	struct queue *receive;
	wait_queue_head_t wait;

	struct dev *dev;

	struct mutex lock;
};

/* structure that will be stored in queue area */
struct q_argument {
	uint32_t target_number;
	uint32_t type;
	uint32_t size;
	uint32_t offs;

	/* ?? */
	uint32_t ipc_number;
};

struct arg_index_info {
	uint32_t size;
	uint32_t index;
	bool *used;
};

struct waiting {
	struct list_head list;

	wait_queue_head_t waiting_wq;

	int ipc_number;
	int got_return;
	int return_value;
};

struct working {
	struct list_head list;

	struct work_struct work;
	struct dev *dev;
	struct q_argument arg;
	int killed;

	struct task_struct *worker;
};

struct dev {
	/* hardware specific interface informations */
	struct ipc ipc;

	/* IPC algorithm private members */

	struct list_head dev_list;

	char *name;
	char *name_param;

	struct queue *send_queue;
	struct queue *receive_queue;
	struct mutex send_queue_lock;
	spinlock_t send_head_lock;

	struct queue2 uart_send;
	struct queue2 uart_receive;

	struct queues pipe;
	struct queues log;

	struct list_head wait_list_head;
	spinlock_t wait_list_lock;

	struct list_head work_list_head;
	struct working *working_dump;
	int working_dump_num;
	spinlock_t work_list_lock;

	wait_queue_head_t connection_changed;
	struct proc_dir_entry *proc_entry;

	struct list_head user_command_head;
	spinlock_t user_command_head_lock;
	wait_queue_head_t user_command_wait;

	int ipc_count;

	int expected_ipc_number;
	int halt;
	int error_count;

	wait_queue_head_t irqed_wq;

	struct arg_index_info arg_index;
	spinlock_t arg_index_lock;

	/* uart */
	struct uart_driver uart_driver;
	struct uart_port uart_port;
	unsigned int uart_flags;
#define UART_FLAGS_TX_PENDING (1 << 0)
#define UART_FLAGS_RX_RUNNING (1 << 1)
};

#endif //_IPC_CORE_H_
