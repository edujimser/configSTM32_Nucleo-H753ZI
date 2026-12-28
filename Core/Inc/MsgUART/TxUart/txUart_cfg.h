#ifndef TXUART_CFG_H
#define TXUART_CFG_H

//SIZE MSG
#define LONG_MAX_UART_TX            256U
#define LONG_TYPE_COMAND            6U
#define LONG_RESERVE_SPACE          2U
#define LONG_TYPE_TEXT              (LONG_MAX_UART_TX - LONG_TYPE_COMAND - LONG_RESERVE_SPACE)

//QUEUE
#define UART_STACK_SIZE_UART_TX    (LONG_MAX_UART_TX * 8)
#define UART_QUEUE_UART_TX_SIZE     15U

//TIMES
#define UART_QUEUE_TIMEOUT_TICKS    80U
#define UART_TX_MARGEN_MS           50U

// DIAG -->
#define UART_STATE_LIST_HISTORY     30U

//THREAD -->
extern const osThreadAttr_t ThreadAttr_Uart_Tx;
extern       osThreadId_t   ThreadId_Uart_Tx;

typedef enum {
    MSG_GENERAL,
	MSG_TEST,
    MSG_FLASH_1,
    MSG_WEB,
    MSG_ERROR,
    TYPE_MSG_UART_COUNT
} E_TYPE_MSG_UART;

#endif /* TXUART_CFG_H */
