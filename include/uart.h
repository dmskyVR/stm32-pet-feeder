#ifndef UART_H
#define UART_H

#include "bsp.h"

typedef enum
{
    UART_RX_NO_DATA,
    UART_RX_OK,
    UART_RX_ERROR
} UART_RxStatus;

void UART_sendChar(char c);
void UART_sendStr(const char *str);
void UART_sendTwoDigits(u8 value);
UART_RxStatus UART_readChar(char *c);
void UART_init(void);
void UART_sendi32(i32 value);

#endif