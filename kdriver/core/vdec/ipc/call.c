
#include "call.h"

#define CALL_LIST(c) #c,
const char *_ipc_local_call_name[] = {
#include "local/call_list.h"
};
#undef CALL_LIST

#define CALL_LIST(c) #c,
const char *_ipc_remote_call_name[] = {
#include "remote/call_list.h"
};
#undef CALL_LIST

#define CALL_LIST(c)                                                           \
	extern int c(unsigned int priv, unsigned int *arg, int size);
#ifdef __XTENSA__
#include "local/call_list.h"
#else
#include "remote/call_list.h"
#endif
#undef CALL_LIST

#define CALL_LIST(c) &c,
#ifdef __XTENSA__
ipc_call_func_t _ipc_local_call_func[] = {
#include "local/call_list.h"
};
#else
ipc_call_func_t _ipc_remote_call_func[] = {
#include "remote/call_list.h"
};
#endif
#undef CALL_LIST
