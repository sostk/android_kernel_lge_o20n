#ifndef _IPC_UART_H_
#define _IPC_UART_H_

#include "ipc_core.h"

int ipc_uart_init(struct dev *dev);
int ipc_uart_rx(struct dev *dev);
int ipc_uart_tx(struct dev *dev);

#endif
