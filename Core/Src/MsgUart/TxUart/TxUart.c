#include "MsgUart/TxUart/TxUart.h"
#include "MsgUart/TestUart/TestUart.h"
#include <string.h>
#include "main.h"
#include <stdint.h>
#include <stdlib.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "usart.h"




#define FLAG_TX_DONE   (1U << 0)   // lo activa HAL_UART_TxCpltCallback
#define FLAG_TX_ERR    (1U << 1)   // lo activa HAL_UART_ErrorCallback

// ==========================================================================================
// INTERNAL FUCTIONS
// ==========================================================================================
static void MSG_UpdateStatusStatic(void);
static void MSG_UpdateStatusDinamic(void);
static void MSG_UpdateStatusState(HAL_UART_StateTypeDef st);
static void MSG_UART_Recovery(UART_HandleTypeDef *huart);

// ==========================================================================================
// VARS
// ==========================================================================================
uint32_t Stack_libre_uarth;
volatile S_StatusUartMsg StatusUartMsg = {0};
extern I_TestUart Uart1;

// ==========================================================================================
// TRANSMISIÓN
// ==========================================================================================


void MSG_Send(E_TYPE_MSG_UART typeMSG, const char *texto, I_TestUart TestUart) {

	//SECURITY ---->
	if(TestUart_GetStatus(TestUart) == STATUS_RUN ||
	   osKernelGetState() != osKernelRunning		    ||
	   Queue_Uart_Tx == NULL                            ||
	   texto == NULL                                    ||
	   uxQueueSpacesAvailable(Queue_Uart_Tx) == 0        ) return;


    if (MSG_Send_Length_Limit(texto)) {
    	MSG_Send(MSG_ERROR,"Maximum text length exceeded\r\n", Uart1);
        return;
    }

    if (MSG_Enviar_Caract_Valid(texto)) {
    	MSG_Send(MSG_ERROR,"Character out of range\r\n", Uart1);
        return;

    }


    //PREFIJO + TEXT ---->
    const char *prefijo;
    if(typeMSG >= TYPE_MSG_UART_COUNT){
    	 prefijo  = "???";
    }else{
    	 prefijo  = MSG_TYPETEXT[typeMSG];
    }

    char textBuf[LONG_MAX_UART_TX] ;
    uint16_t size_len = snprintf(textBuf,sizeof(textBuf),"%s %s", prefijo,texto) + 1;


    //SECURITY ---->
    if (MSG_Send_Length_LimitBuf(textBuf)) {
    	MSG_Send(MSG_ERROR,"Maximum text length exceeded Buff\r\n", Uart1);
	   return;
   }

    //QUEUE ---->
    MSG_Enqueue(textBuf, size_len);

}


void MSG_Send_Test(E_TYPE_MSG_UART typeMSG, const char *texto) {

	//SECURITY ---->
	if(osKernelGetState() != osKernelRunning		    ||
	   Queue_Uart_Tx == NULL                            ||
	   texto == NULL                                    ||
	   uxQueueSpacesAvailable(Queue_Uart_Tx) == 0        ) return;

    //PREFIJO + TEXT ---->
    const char *prefijo;
    if(typeMSG >= TYPE_MSG_UART_COUNT){
    	 prefijo  = "???";
    }else{
    	 prefijo  = MSG_TYPETEXT[typeMSG];
    }

    char textBuf[LONG_MAX_UART_TX] ;
    uint16_t size_len = snprintf(textBuf,sizeof(textBuf),"%s %s", prefijo,texto) + 1;

    //QUEUE ---->
    MSG_Enqueue(textBuf, size_len);
}


void MSG_Enqueue(const char *texto, uint16_t len){

    //RESERVE MEMORY HEAP ---->
    S_UartMsg *msg = pvPortMalloc(sizeof(S_UartMsg));
    if (msg == NULL) return;


    msg->len = len;

    msg->Ptr = pvPortMalloc(msg->len);

    if (msg->Ptr == NULL) {

        vPortFree(msg);
        return;
    }

    strncpy(msg->Ptr, texto, msg->len - 1);


    msg->Ptr[msg->len - 1] = '\0';


    if (osMessageQueuePut(Queue_Uart_Tx, &msg, 0, UART_QUEUE_TIMEOUT_TICKS) != osOK) {

        vPortFree(msg->Ptr);
        vPortFree(msg);
        StatusUartMsg.Queue.Msg_Queue_discarded ++;
    }
}


// ==========================================================================================
// FUCTIONS
// ==========================================================================================
char MSG_Send_Length_Limit(const char *texto){

	size_t len = strlen(texto) + 1;

	if(len > LONG_TYPE_TEXT){
		return true;
	}
	 return false;
}

char MSG_Send_Length_LimitBuf(const char *texto){

	size_t len = strlen(texto) + 1;

	if(len > LONG_TYPE_TEXT){
		return true;
	}
	 return false;
}

char MSG_Enviar_Caract_Valid(const char *texto){
	size_t size = strlen(texto);

    for (size_t i = 0; i < size; i++) {
        if ((unsigned char)texto[i] < 32 && texto[i] != '\n' && texto[i] != '\r') {
        	return true;
        }
    }
    return false;
}

// ==========================================================================================
// HILO FUCTIONS
// ==========================================================================================
void ThreadFunc_Uart_TX(void *argument) {
	(void)argument;

    S_UartMsg *msg = {0};
    UART_HandleTypeDef *huart = TxUartCfg.huart;



    MSG_UpdateStatusStatic();


    for (;;) {

    	MSG_UpdateStatusDinamic();

    	//NO MSGQUEUE ---->
    	if (osMessageQueueGet(Queue_Uart_Tx, &msg, NULL, osWaitForever) != osOK) {
			continue;
		}

    	//YES MSGQUEUE ---->
		if(msg == NULL){
			StatusUartMsg.Queue.Msg_Queue_Invalid ++ ;
			continue;
		}

		if(msg->Ptr == NULL){
			vPortFree(msg);
			msg = NULL;
			StatusUartMsg.Queue.Msg_Queue_Invalid ++ ;
			continue;
		}

		if(msg->len == 0 || msg->len > LONG_MAX_UART_TX){
			vPortFree(msg->Ptr);
			vPortFree(msg);
			msg = NULL;
			StatusUartMsg.Queue.Msg_Queue_NoLen ++ ;
			continue;
		}


        //MSG VALID -->
        char     *msgPtr = msg->Ptr;
        uint16_t  len    = (uint16_t)msg->len;
        bool      send   = false;              // se reinicia en CADA mensaje

        //CACHE: el DMA lee de RAM -->
        SCB_CleanDCache_by_Addr((uint32_t *)msgPtr, (int32_t)len);

        //ESTADO HUART -->
        HAL_UART_StateTypeDef st = huart->gState;
        MSG_UpdateStatusState(st);


        switch (st) {

            case HAL_UART_STATE_READY:break;
            case HAL_UART_STATE_BUSY:
            case HAL_UART_STATE_BUSY_TX:
                HAL_UART_AbortTransmit(huart);
                break;

            case HAL_UART_STATE_RESET:
            case HAL_UART_STATE_ERROR:
            default:
            {
            	MSG_UART_Recovery(huart);
            	break;
            }
        }


        if (huart->gState == HAL_UART_STATE_READY) {

            osThreadFlagsClear(FLAG_TX_DONE | FLAG_TX_ERR);
            uint32_t t0 = osKernelGetTickCount();

            HAL_StatusTypeDef res = HAL_UART_Transmit_DMA(huart, (uint8_t *)msgPtr, len);

            if (res == HAL_OK) {

                uint32_t timeout = (((uint32_t)len * 10U * 1000U) / huart->Init.BaudRate) + UART_TX_MARGEN_MS;
                uint32_t flags   = osThreadFlagsWait(FLAG_TX_DONE | FLAG_TX_ERR, osFlagsWaitAny, timeout);
                uint32_t dt      = osKernelGetTickCount() - t0;

                if (flags & osFlagsError) {                         // TIMEOUT
                    StatusUartMsg.TX.Msg_TX_Timeout++;
                    HAL_UART_AbortTransmit(huart);
                }
                else if (flags & FLAG_TX_ERR) {
                    StatusUartMsg.TX.Msg_TX_Error++;
                    if (huart->gState != HAL_UART_STATE_READY) {
                        HAL_UART_AbortTransmit(huart);
                    }
                }
                else {
                    StatusUartMsg.TX.Msg_TX_Ok++;
                    StatusUartMsg.TX.Msg_TX_LenBytes += len;
                    StatusUartMsg.TX.Msg_TX_LastTime  = dt;
                    if (dt > StatusUartMsg.TX.Msg_TX_TimeMax) {
                        StatusUartMsg.TX.Msg_TX_TimeMax = dt;
                    }
                    send = true;
                }
            }
            else if (res == HAL_BUSY) {
                StatusUartMsg.TX.Msg_TX_Busy++;
            }
            else {
                StatusUartMsg.TX.Msg_TX_Error++;
            }
        }


        if (!send) {
            StatusUartMsg.TX.Msg_TX_Discarded++;
        }


        vPortFree(msgPtr);
        msgPtr = NULL;
        vPortFree(msg);
        msg = NULL;
    }
}

static void MSG_UART_Recovery(UART_HandleTypeDef *huart){
	StatusUartMsg.TX.Msg_TX_Recovery++;
	StatusUartMsg.TX.Msg_TX_Recovery_LastTick = osKernelGetTickCount();
	bool rec_ok = true;


	if (HAL_UART_Abort(huart) != HAL_OK) {
		StatusUartMsg.TX.Msg_TX_Recovery_AbortFail++;
	}


	if (HAL_UART_DeInit(huart) != HAL_OK) {
		rec_ok = false;
	}


	osDelay(1);


	if (rec_ok && HAL_UART_Init(huart) != HAL_OK) {
		rec_ok = false;
	}

	#if defined(USART_CR1_FIFOEN)
		if (rec_ok &&
		   (HAL_UARTEx_SetTxFifoThreshold(huart, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK ||
			HAL_UARTEx_SetRxFifoThreshold(huart, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK ||
			HAL_UARTEx_DisableFifoMode(huart)                               != HAL_OK)) {
			rec_ok = false;
		}
	#endif

	if (rec_ok) {

		__HAL_UART_CLEAR_PEFLAG(huart);
		__HAL_UART_CLEAR_FEFLAG(huart);
		__HAL_UART_CLEAR_NEFLAG(huart);
		__HAL_UART_CLEAR_OREFLAG(huart);
		__HAL_UART_CLEAR_IDLEFLAG(huart);
		__HAL_UART_FLUSH_DRREGISTER(huart);


		if (huart->gState != HAL_UART_STATE_READY ||
			huart->RxState != HAL_UART_STATE_READY) {
			rec_ok = false;
		}
	}

	if (rec_ok) {

		StatusUartMsg.TX.Msg_TX_Recovery_FailsContinues = 0;
	}
	else {

		uint32_t n = ++StatusUartMsg.TX.Msg_TX_Recovery_FailsContinues;
		uint32_t espera = (n < 7U) ? (10U << (n - 1U)) : 1000U;
		osDelay(espera);
	}


	osThreadFlagsClear(FLAG_TX_DONE | FLAG_TX_ERR);

}

static void MSG_UpdateStatusDinamic(void){
	uint32_t now   = osKernelGetTickCount();
	uint32_t free  = osThreadGetStackSpace(osThreadGetId());
	uint32_t use   = osMessageQueueGetCount(Queue_Uart_Tx);
	uint32_t space = osMessageQueueGetSpace(Queue_Uart_Tx);

	//STACK -->
	StatusUartMsg.Thread.Thread_Stack_Uart_TX_Free = free;
	StatusUartMsg.Thread.Thread_Stack_Uart_TX_Use  = StatusUartMsg.Thread.Thread_Stack_Uart_TX - free;

	//VIDA -->
	StatusUartMsg.Thread.Thread_Heartbeat_Uart_TX++;
	StatusUartMsg.Thread.Thread_Ticks_Last   = now;
	StatusUartMsg.Thread.Thread_Ticks_Uptime = now - StatusUartMsg.Thread.Thread_Ticks_T0;

	//QUEUE -->
	StatusUartMsg.Queue.Msg_Queue_Use  = use;
	StatusUartMsg.Queue.Msg_Queue_Free = space;
	if (use > StatusUartMsg.Queue.Msg_Queue_Use_Max) {
		StatusUartMsg.Queue.Msg_Queue_Use_Max = use;
	}
}

static void MSG_UpdateStatusStatic(void){

	//STACK -->
	StatusUartMsg.Thread.Thread_ID            = osThreadGetId();
	StatusUartMsg.Thread.Thread_Stack_Uart_TX = UART_STACK_SIZE_UART_TX;
	StatusUartMsg.Thread.Thread_Ticks_T0      = osKernelGetTickCount();
	//QUEUE
	StatusUartMsg.Queue.Msg_Queue             = UART_QUEUE_UART_TX_SIZE;

}

static void MSG_UpdateStatusState(HAL_UART_StateTypeDef st)
{
    const char *data;


    switch (st) {
        case HAL_UART_STATE_READY:
        	StatusUartMsg.State.Msg_GetState_Count_Ready++;
            data = "STATE READY";
            break;

        case HAL_UART_STATE_BUSY:
        case HAL_UART_STATE_BUSY_TX:
        case HAL_UART_STATE_BUSY_RX:
        case HAL_UART_STATE_BUSY_TX_RX:
        	StatusUartMsg.State.Msg_GetState_Count_Busy++;
            data = "STATE BUSY";
            break;

        case HAL_UART_STATE_TIMEOUT:
        	StatusUartMsg.State.Msg_GetState_Count_Timeout++;
            data = "STATE TIMEOUT";
            break;

        case HAL_UART_STATE_ERROR:
        	StatusUartMsg.State.Msg_GetState_Count_Error++;
            data = "STATE ERROR";
            break;

        case HAL_UART_STATE_RESET:
        default:
        	StatusUartMsg.State.Msg_GetState_Count_Error++;
            data = "STATE UNKNOWN";
            break;
    }

    /* Historial circular */
    uint16_t pos = StatusUartMsg.State.Msg_GetSate_Count_List_Position;

    if (pos >= UART_STATE_LIST_HISTORY) {
        pos = 0;
    }

    StatusUartMsg.State.Msg_GetState_List_history[pos] = data;
    StatusUartMsg.State.Msg_GetSate_Count_List_Position = pos + 1;
}
