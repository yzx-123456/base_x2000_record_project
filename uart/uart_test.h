#ifndef _UART_TEST_H_
#define _UART_TEST_H_
int send_data(const char *uart_name, char *uart_send,int uart_send_size);
void *uart_init(void *Pdata);
#endif