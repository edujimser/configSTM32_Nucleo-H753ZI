#include "MsgUart/TxUart/TxUart.h"

extern UART_HandleTypeDef huart3;

// THREAD -->
const osThreadAttr_t ThreadAttr_Uart_Tx = {
  .name       = "Task_UartTx",
  .stack_size = UART_STACK_SIZE_UART_TX,
  .priority   = (osPriority_t) osPriorityBelowNormal,
};

osThreadId_t ThreadId_Uart_Tx;

//QUEUE
osMessageQueueId_t Queue_Uart_Tx = NULL;

// CONFIG UART -->
const S_TxUartConfig TxUartCfg = {
    .huart = &huart3,
};

// PREFIJOS -->
const char MSG_TYPETEXT[TYPE_MSG_UART_COUNT][LONG_TYPE_COMAND] = {
    [MSG_GENERAL] = "[GEN]",
	[MSG_TEST]    = "[TES]",
    [MSG_FLASH_1] = "[FL1]",
    [MSG_WEB]     = "[WEB]",
    [MSG_ERROR]   = "[ERR]",
};
