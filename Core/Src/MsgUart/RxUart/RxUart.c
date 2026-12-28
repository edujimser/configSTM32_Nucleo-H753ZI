
#include "MsgUart/TxUart/TxUart.h"
#include <string.h>
#include "main.h"
#include <stdint.h>
#include <stdlib.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "usart.h"
#include "stm32h7xx_hal_uart.h"
#include "MsgUart/TestUart/TestUart.h"
#include "MsgUart/RxUart/RxUart.h"
#include "SPI_Flash_Memory/SPI_Flash_Memory.h"
#include "SPI_Flash_Memory/SPI_Flash_Sections/SPI_flash_section_log_monitor/SPI_Flash_Logs_Monitor.h"

osMessageQueueId_t Queue_Uart_Rx = NULL;
ALIGN_32BYTES(uint8_t rxDmaBuffer[LONG_TYPE_TEXT_RX]);
ALIGN_32BYTES(uint8_t processingBuffer[LONG_TYPE_TEXT_RX]);
uint16_t receivedDataSize = 0;
extern I_TestUart Uart1;

const osThreadAttr_t ThreadAttr_Uart_Rx = {
  .name       = "Task_UartRx",
  .stack_size = STACK_SIZE_UART_RX,
  .priority   = (osPriority_t) osPriorityBelowNormal,
};

extern osThreadId_t ThreadId_InitTask;
extern osThreadId_t ThreadId_StatusSystem;
extern osThreadId_t ThreadId_Uart_Tx;
extern osThreadId_t ThreadId_Uart_Rx;
extern osThreadId_t defaultTaskHandle;


void ThreadFunc_Uart_Rx (void *argument)
{
    vTaskDelay(pdMS_TO_TICKS(100));

    if (huart3.hdmarx != NULL) {
        HAL_UARTEx_ReceiveToIdle_DMA(&huart3, rxDmaBuffer, LONG_TYPE_TEXT_RX);
        __HAL_DMA_DISABLE_IT(huart3.hdmarx, DMA_IT_HT);
    }

    for (;;) {
        uint32_t notifiedValue = ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        if (notifiedValue > 0 && receivedDataSize > 0) {

    	    vTaskSuspend(defaultTaskHandle);

        	/* ==============================================================================
        	 * TEST --->
        	 * ============================================================================== */


        	if (strncmp((char *)processingBuffer, "TEST_TX", 7) == 0) {
        		Test_TX(Uart1, true);
        	}
			else
			{
        	    MSG_Send(MSG_GENERAL,"COMANDO DESCONOCIDO EN RX", Uart1);
        	}


    	    vTaskResume(defaultTaskHandle);

            receivedDataSize = 0;
        }
    }
}
