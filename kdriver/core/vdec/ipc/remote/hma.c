
#include <linux/module.h>
#include <linux/kernel.h>

#define LOG_NAME vdec_hma
#include "log.h"

#include "call.h"

extern struct ipc *vdec_ipc;

unsigned int ipc_vdec_alloc(int size, unsigned int align, const char *name)
{
	uint32_t arg[2];
	int ret, call_ret;

	arg[0] = size;
	arg[1] = align;
	ret = 0;

	log_debug("vdec_alloc size:%d, align:%x, name:%s\n", size, align, name);
	call_ret = ipc_call(vdec_ipc, 0, ipc_hma_alloc_vdec, arg, sizeof(arg),
						IPC_CALL_DATA_DIR_WR, &ret);
	if (call_ret < 0) {
		log_error("call failed. %d\n", call_ret);
		return 0;
	}

	log_info("vdec_alloc size:%d, align:%x, name:%s, addr:%x\n", size, align,
			 name, ret);

	return (unsigned int)ret;
}
EXPORT_SYMBOL(ipc_vdec_alloc);

unsigned int ipc_vdec_alloc_dpb(int size, unsigned int align, const char *name)
{
	uint32_t arg[2];
	int ret, call_ret;

	arg[0] = size;
	arg[1] = align;
	ret = 0;

	log_debug("vdec_alloc_dpb size:%d, align:%x, name:%s\n", size, align, name);
	call_ret = ipc_call(vdec_ipc, 0, ipc_hma_alloc_dpb, arg, sizeof(arg),
						IPC_CALL_DATA_DIR_WR, &ret);
	if (call_ret < 0) {
		log_error("call failed. %d\n", call_ret);
		return 0;
	}

	log_info("vdec_alloc size:%d, align:%x, name:%s, addr:%x\n", size, align,
			 name, ret);

	return (unsigned int)ret;
}
EXPORT_SYMBOL(ipc_vdec_alloc_dpb);

unsigned int ipc_vdec_alloc_pool(const char *pool, int size, unsigned int align,
								 const char *name)
{
	int arglen;

	if (!pool) {
		log_warning("NULL pool. size %d(%x), name:%s\n", size, align, name);
		return 0;
	}

	arglen = sizeof(uint32_t) * 2;
	arglen += strlen(pool);
	arglen++;
	if (name)
		arglen += strlen(name);
	arglen++;

	{
		uint8_t arg_buf[arglen];
		uint32_t *arg = (uint32_t *)arg_buf;
		int ret, call_ret;
		int i;

		arg[0] = size;
		arg[1] = align;
		i = sizeof(uint32_t) * 2;
		strcpy(arg_buf + i, pool);
		i += strlen(pool);
		i++;
		if (name) {
			strcpy(arg_buf + i, name);
			i += strlen(name);
		} else
			arg_buf[i] = 0;
		i++;

		ret = 0;

		log_debug("vdec_alloc_pool pool:%s, "
				  "size:%d, align:%x, name:%s(arglen:%d)\n",
				  pool, size, align, name, i);
		call_ret = ipc_call(vdec_ipc, 0, ipc_hma_alloc_pool, arg, i,
							IPC_CALL_DATA_DIR_WR, &ret);
		if (call_ret < 0) {
			log_error("call failed. %d\n", call_ret);
			return 0;
		}

		log_info("vdec_alloc_pool pool:%s, "
				 "size:%d, align:%x, name:%s, addr:%x\n",
				 pool, size, align, name, ret);

		return (unsigned int)ret;
	}
}
EXPORT_SYMBOL(ipc_vdec_alloc_pool);

void ipc_vdec_free(unsigned int addr)
{
	uint32_t arg[1];
	int ret, call_ret;

	log_info("vdec_free addr:%x\n", addr);

	arg[0] = addr;
	ret = 0;
	call_ret = ipc_call(vdec_ipc, 0, ipc_hma_free_vdec, arg, sizeof(arg),
						IPC_CALL_DATA_DIR_WR, &ret);
	if (call_ret < 0) {
		log_error("call failed. %d\n", call_ret);
		return;
	}
}
EXPORT_SYMBOL(ipc_vdec_free);

void ipc_vdec_free_dpb(unsigned int addr)
{
	uint32_t arg[1];
	int ret, call_ret;

	log_info("vdec_free_dpb addr:%x\n", addr);

	arg[0] = addr;
	ret = 0;
	call_ret = ipc_call(vdec_ipc, 0, ipc_hma_free_dpb, arg, sizeof(arg),
						IPC_CALL_DATA_DIR_WR, &ret);
	if (call_ret < 0) {
		log_error("call failed. %d\n", call_ret);
		return;
	}
}
EXPORT_SYMBOL(ipc_vdec_free_dpb);

void ipc_vdec_free_pool(const char *pool, unsigned int addr)
{
	int arglen;

	if (!pool) {
		log_warning("NULL pool. addr %x\n", addr);
		return;
	}

	arglen = sizeof(uint32_t) * 1;
	arglen += strlen(pool);
	arglen++;

	{
		uint8_t arg_buf[arglen];
		uint32_t *arg = (uint32_t *)arg_buf;
		int ret, call_ret;
		int i;

		arg[0] = addr;
		i = sizeof(uint32_t) * 1;
		strcpy(arg_buf + i, pool);
		i += strlen(pool);
		i++;

		ret = 0;

		log_info("vdec_free_pool pool:%s, addr:%x(arglen:%d)\n", pool, addr,
				 arglen);

		call_ret = ipc_call(vdec_ipc, 0, ipc_hma_free_pool, arg, i,
							IPC_CALL_DATA_DIR_WR, &ret);
		if (call_ret < 0) {
			log_error("call failed. %d\n", call_ret);
			return;
		}
	}
}
EXPORT_SYMBOL(ipc_vdec_free_pool);
