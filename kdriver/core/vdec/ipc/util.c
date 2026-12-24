#include <linux/kernel.h>

#include "ipc_core.h"

void ipc_dump(unsigned char *data, int len)
{
	int a, b;

#define dump_wrap 16
	for (a = 0, b = 0; a < len;) {
		if (a % dump_wrap == 0)
			printk("%08zx:", (uintptr_t)(data + a));
		printk(" %02x", data[a]);
		a++;
		if (a % dump_wrap == 0) {
			printk("  ");
			for (; b < a; b++)
				printk("%c",
					   (' ' <= data[b] && data[b] <= '~') ? data[b] : '.');
			printk("\n");
		}
	}

	if (a % dump_wrap != 0) {
		for (; a % dump_wrap != 0; a++)
			printk("   ");

		printk("  ");
		for (; b < len; b++)
			printk("%c", (' ' <= data[b] && data[b] <= '~') ? data[b] : '.');
		printk("\n");
	}

	return;
}

const char *ipc_type_name(enum argument_type t)
{
	switch (t) {
	case type_new:
		return "new";
	case type_kill:
		return "kill";
	case type_return:
		return "return";
	case type_pipe:
		return "pipe";
	case type_log:
		return "log";
	case type_ioctl:
		return "ioctl";
	case type_new_high_priority:
		return "new_high";
	}

	return "unknown";
}
