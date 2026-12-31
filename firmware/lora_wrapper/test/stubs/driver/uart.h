#pragma once
enum { UART_NUM_1 = 1, UART_NUM_2 = 2 };
inline int uart_wait_tx_done(int, int) { return 0; }
