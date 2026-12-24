#ifndef _IPC_CALL_LIST_H_
#define _IPC_CALL_LIST_H_

typedef int (*ipc_call_func_t)(unsigned int priv, unsigned int *arg, int size);

/* ARM to xtensa ipc calls */
#define CALL_LIST(c) ipc_local_call_##c,
enum {
#include "local/call_list.h"
	ipc_local_call_last,
};
#undef CALL_LIST

extern const char *_ipc_local_call_name[];
#define ipc_local_call_name(n) _ipc_local_call_name[n]

/* xtensa to ARM ipc calls */
#define CALL_LIST(c) ipc_remote_call_##c,
enum {
#include "remote/call_list.h"
	ipc_remote_call_last,
};
#undef CALL_LIST

extern const char *_ipc_remote_call_name[];
#define ipc_remote_call_name(n) _ipc_remote_call_name[n]

/* ipc call macro */
#include "ipc.h"
#ifdef __XTENSA__
extern ipc_call_func_t _ipc_local_call_func[];
#define ipc_local_call_func(n) _ipc_local_call_func[n]

#define ipc_call(ipc, priv, c, data, size, dir, ret)                           \
	_ipc_call(ipc, priv, ipc_remote_call_##c, #c, data, size, dir, ret, 0)

#define ipc_call_high_priority(ipc, priv, c, data, size, dir, ret)             \
	_ipc_call(ipc, priv, ipc_remote_call_##c, #c, data, size, dir, ret, 1)

#else
extern ipc_call_func_t _ipc_remote_call_func[];
#define ipc_remote_call_func(n) _ipc_remote_call_func[n]

#define ipc_call(ipc, priv, c, data, size, dir, ret)                           \
	_ipc_call(ipc, priv, ipc_local_call_##c, #c, data, size, dir, ret, 0)
#endif

#endif
