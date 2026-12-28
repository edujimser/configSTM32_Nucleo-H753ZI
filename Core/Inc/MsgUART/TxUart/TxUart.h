#ifndef TXUART_H
#define TXUART_H

#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "queue.h"
#include "task.h"
#include <stdbool.h>
#include <stdio.h>
#include "main.h"
#include "MsgUart/TestUart/TestUart.h"
#include "MsgUart/TxUart/TxUart_Cfg.h"

// ==========================================================================================
// CONFIGURACION
// ==========================================================================================
typedef struct {
    UART_HandleTypeDef *huart;
} S_TxUartConfig;

extern const S_TxUartConfig TxUartCfg;
extern const char MSG_TYPETEXT[TYPE_MSG_UART_COUNT][LONG_TYPE_COMAND];

// ==========================================================================================
// TRANSMISION UART
// ===================================================================================
typedef struct {
    char *Ptr;
    size_t len;
}S_UartMsg;

// ==========================================================================================
// STATUS UART
// ===================================================================================
typedef struct {
	osThreadId_t Thread_ID;
    uint32_t Thread_Stack_Uart_TX;
    uint32_t Thread_Stack_Uart_TX_Use;
    uint32_t Thread_Stack_Uart_TX_Free;
    uint32_t Thread_Heartbeat_Uart_TX;
    uint32_t Thread_Ticks_T0;
    uint32_t Thread_Ticks_Last;
    uint32_t Thread_Ticks_Uptime;

} S_UartMsgThread;

typedef struct {
    uint32_t Msg_Queue;          
    uint32_t Msg_Queue_Use;
    uint32_t Msg_Queue_Free;
    uint32_t Msg_Queue_Use_Max;
    uint32_t Msg_Queue_Invalid;
    uint32_t Msg_Queue_NoLen;
    uint32_t Msg_Queue_discarded;

} S_UartMsgQueue;

typedef struct {
	uint32_t Msg_GetState_Count_Ready;
	uint32_t Msg_GetState_Count_Busy;
	uint32_t Msg_GetState_Count_Timeout;
	uint32_t Msg_GetState_Count_Error;
	uint16_t Msg_GetSate_Count_List_Position;
	const char *   Msg_GetState_List_history[UART_STATE_LIST_HISTORY];
}S_GetState;

typedef struct {
	uint32_t Msg_TX_Ok;
	uint32_t Msg_TX_Timeout;
	uint32_t Msg_TX_Error;
	uint32_t Msg_TX_LenBytes;
	uint32_t Msg_TX_LastTime;
	uint32_t Msg_TX_TimeMax;
	uint32_t Msg_TX_Recovery;
	uint32_t Msg_TX_Busy;
	uint32_t Msg_TX_Discarded;
	uint32_t Msg_TX_Recovery_AbortFail;
	uint32_t Msg_TX_Recovery_LastTick;
	uint32_t Msg_TX_Recovery_FailsContinues;

}S_TX;

typedef struct {
    S_UartMsgThread Thread;
    S_UartMsgQueue  Queue;
    S_GetState      State;
    S_TX            TX;
} S_StatusUartMsg;

extern volatile S_StatusUartMsg StatusUartMsg;


extern uint32_t Stack_libre_uarth_critic;
extern osMessageQueueId_t Queue_Uart_Tx;


// ==========================================================================================
// PTR FUCTIONS
// ==========================================================================================
void ThreadFunc_Uart_TX(void *argument);
void MSG_Send(E_TYPE_MSG_UART typeMSG, const char *texto, I_TestUart TestUart);
void MSG_Send_Test(E_TYPE_MSG_UART typeMSG, const char *texto);
void MSG_Enqueue(const char *texto, uint16_t len);
char MSG_Send_Length_Limit(const char *texto);
char MSG_Send_Length_LimitBuf(const char *texto);
char MSG_Enviar_Caract_Valid(const char *texto);

#endif /* TXUART_H */
