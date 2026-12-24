#ifndef _IPC_UTIL_H_
#define _IPC_UTIL_H_

#include "ipc_core.h"

void ipc_dump(unsigned char *data, int len);
const char *ipc_type_name(enum argument_type t);

#endif
