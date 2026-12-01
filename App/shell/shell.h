#ifndef _SHELL_H
#define _SHELL_H

typedef struct {
  uint8_t* buffer;
  uint8_t len;
} UART_MSGQUEUE_OBJ_t;
#define UART_MSGQUEUE_OBJECTS 16

void shell_init();

#endif /* _SHELL_H */