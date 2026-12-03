#ifndef _SHELL_PORT_H
#define _SHELL_PORT_H

#include "stdbool.h"
#include "lwrb/lwrb.h"
#include "cmsis_os2.h"

bool shell_port_init(lwrb_t* rx_rb, lwrb_t* tx_rb, osSemaphoreId_t rx_notify_sem, osSemaphoreId_t tx_notify_sem);
bool shell_port_write_bytes(const char *data, size_t len);
bool shell_port_write_str(const char *str);

#define UART_RX_BUFFER_SIZE   (128)
#define RING_BUFFER_SIZE (2*UART_RX_BUFFER_SIZE)

#endif /* _SHELL_PORT_H */