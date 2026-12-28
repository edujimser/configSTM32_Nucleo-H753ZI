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

// ==========================================================================================================================================
// INSTANCE
// ==========================================================================================================================================
struct TestUartInstance {
	E_Status_TestUart Status;
	bool Action;

};

I_TestUart TestUart_Init(bool Action){
	struct TestUartInstance  *TestUart = malloc(sizeof(struct TestUartInstance ));

	if (TestUart != NULL) {
		TestUart->Status = STATUS_STOP;
		TestUart->Action = Action;
	}

	return TestUart;
}


// ==========================================================================================================================================
// INSTANCE FUNCTIONS
// ==========================================================================================================================================
//GET -->
E_Status_TestUart TestUart_GetStatus(I_TestUart TestUart) {
    if (TestUart == NULL) {return STATUS_STOP;}
    return TestUart->Status;
}

bool TestUart_GetActivacion(I_TestUart TestUart){
	if (TestUart == NULL) {return false;};
	return TestUart->Action;
};


//SET -->
void TestUart_SetStatus(I_TestUart TestUart, E_Status_TestUart Status) {

    if (TestUart == NULL) {return;}
    TestUart->Status = Status;
}

void TestUart_SetAction(I_TestUart TestUart, bool Action) {

    if (TestUart == NULL) {return;}
    TestUart->Action = Action;
}


// ==========================================================================================================================================
// FUCTIONS
// ==========================================================================================================================================
void Test_TX(I_TestUart TestUart, bool Action)
{
	if(TestUart == NULL){
		return;
	}

	TestUart_SetAction(TestUart, Action);

	if(TestUart_GetActivacion(TestUart)){
		TestUart_SetStatus(TestUart, STATUS_RUN);
	}

	if (TestUart->Action && (TestUart->Status == STATUS_RUN))
	{
	    MSG_Send_Test(MSG_TEST,"\r\n\r\n");
	    MSG_Send_Test(MSG_TEST,"########################################################\r\n");
	    MSG_Send_Test(MSG_TEST,"###           STARTING ROBUSTNESS TEST SUITE         ###\r\n");
	    MSG_Send_Test(MSG_TEST,"########################################################\r\n");

	    vTaskDelay(pdMS_TO_TICKS(2000));

	    Test_Length_Max();
	    vTaskDelay(pdMS_TO_TICKS(3000));

	    Test_MSG_Empty();
	    vTaskDelay(pdMS_TO_TICKS(3000));

	    Test_Invalid_Characters();
	    vTaskDelay(pdMS_TO_TICKS(3000));

	    Test_Queue_Sature();
	    vTaskDelay(pdMS_TO_TICKS(3000));

	    Test_Concurrent_Time(20000);
	    vTaskDelay(pdMS_TO_TICKS(3000));

	    Test_Repeated_DMA_Aborts();
	    vTaskDelay(pdMS_TO_TICKS(2000));

	    MSG_Send_Test(MSG_TEST,"\r\n");
	    MSG_Send_Test(MSG_TEST,"########################################################\r\n");
	    MSG_Send_Test(MSG_TEST,"###        TEST SUITE COMPLETED SUCCESSFULLY         ###\r\n");
	    MSG_Send_Test(MSG_TEST,"####################################################\r\n\r\n");
	}

	TestUart_SetAction(TestUart, false);

	if(!TestUart_GetActivacion(TestUart)){
	    TestUart_SetStatus(TestUart, STATUS_STOP);
	}
}


void Test_Length_Max(void)
{
    MSG_Send_Test(MSG_TEST,"\r\n========================================================\r\n");
    MSG_Send_Test(MSG_TEST,"[TEST 1] START: Maximum Length Test\r\n");
    MSG_Send_Test(MSG_TEST,"========================================================\r\n");


    MSG_Send_Test(MSG_TEST,">> Info: Generating a huge buffer of 300 characters...\r\n");
    MSG_Send_Test(MSG_TEST,">> Expected: The system must reject the message for safety.\r\n");
    MSG_Send_Test(MSG_TEST,">> Expected: You should see an error message about the limit.\r\n");
    MSG_Send_Test(MSG_TEST,"--------------------------------------------------------\r\n");

    vTaskDelay(pdMS_TO_TICKS(100));

    char LongBuffer[200];
    memset(LongBuffer, 'A', sizeof(LongBuffer) - 1);
    LongBuffer[sizeof(LongBuffer) - 1] = '\0';

    MSG_Send_Test(MSG_TEST,LongBuffer);

    vTaskDelay(pdMS_TO_TICKS(500));

    MSG_Send_Test(MSG_TEST,"--------------------------------------------------------\r\n");
    MSG_Send_Test(MSG_TEST,"[TEST 1] FIN: Evaluacion completada.\r\n");
    MSG_Send_Test(MSG_TEST,"========================================================\r\n");
}

void Test_MSG_Empty(void)
{
    MSG_Send_Test(MSG_TEST,"\r\n========================================================\r\n");
    MSG_Send_Test(MSG_TEST,"[TEST 2] START: Empty and NULL Messages Test\r\n");
    MSG_Send_Test(MSG_TEST,"========================================================\r\n");

    MSG_Send_Test(MSG_TEST,">> Info: Injecting an empty string (\"\") and a NULL pointer...\r\n");
    MSG_Send_Test(MSG_TEST,">> Expected: The system must discard them internally for safety.\r\n");
    MSG_Send_Test(MSG_TEST,">> Expected: The microcontroller must NOT crash (HardFault).\r\n");
    MSG_Send_Test(MSG_TEST,"--------------------------------------------------------\r\n");

    vTaskDelay(pdMS_TO_TICKS(100));

    MSG_Send_Test(MSG_TEST,"");
    vTaskDelay(pdMS_TO_TICKS(100));

    MSG_Send_Test(MSG_TEST,NULL);
    vTaskDelay(pdMS_TO_TICKS(500));

    MSG_Send_Test(MSG_TEST,"--------------------------------------------------------\r\n");
    MSG_Send_Test(MSG_TEST,"[TEST 2] END: Evaluation completed.\r\n");
    MSG_Send_Test(MSG_TEST,"========================================================\r\n");
}

void Test_Invalid_Characters(void)
{
    MSG_Send_Test(MSG_TEST,"\r\n========================================================\r\n");
    MSG_Send_Test(MSG_TEST,"[TEST 3] START: Invalid Characters Test\r\n");
    MSG_Send_Test(MSG_TEST,"========================================================\r\n");

    MSG_Send_Test(MSG_TEST,">> Info: Injecting non-printable control characters (0x01, 0x02)...\r\n");
    MSG_Send_Test(MSG_TEST,">> Expected: The UART filter must reject the string to protect the terminal.\r\n");
    MSG_Send_Test(MSG_TEST,">> Expected: You should see a character out of range error message.\r\n");
    MSG_Send_Test(MSG_TEST,"--------------------------------------------------------\r\n");

    vTaskDelay(pdMS_TO_TICKS(100));

    char invalidBuffer[] = {0x01, 0x02, '\r', '\n', '\0'};

    MSG_Send_Test(MSG_TEST,invalidBuffer);

    vTaskDelay(pdMS_TO_TICKS(500));

    MSG_Send_Test(MSG_TEST,"--------------------------------------------------------\r\n");
    MSG_Send_Test(MSG_TEST,"[TEST 3] END: Evaluation completed.\r\n");
    MSG_Send_Test(MSG_TEST,"========================================================\r\n");
}

void Test_Queue_Sature(void)
{
    MSG_Send_Test(MSG_TEST,"\r\n========================================================\r\n");
    MSG_Send_Test(MSG_TEST,"[TEST 4] START: Queue Saturation Test\r\n");
    MSG_Send_Test(MSG_TEST,"========================================================\r\n");

    MSG_Send_Test(MSG_TEST,">> Info: Flooding the queue with 200 messages in 200 ms...\r\n");
    MSG_Send_Test(MSG_TEST,">> Expected: The queue will fill up. Some messages will be rejected.\r\n");
    MSG_Send_Test(MSG_TEST,">> Expected: The system must not leak memory from dropped messages.\r\n");
    MSG_Send_Test(MSG_TEST,">> Expected: Once emptied, the system must recover and keep transmitting.\r\n");
    MSG_Send_Test(MSG_TEST,"--------------------------------------------------------\r\n");

    vTaskDelay(pdMS_TO_TICKS(100));

    for (int i = 0; i < 200; i++)
    {
        MSG_Send_Test(MSG_TEST,"Queue filler message...\r\n");
        vTaskDelay(pdMS_TO_TICKS(1));
    }

    MSG_Send_Test(MSG_TEST,">>> FORCED ERROR: Trying to send with a full queue <<<\r\n");
    MSG_Send_Test(MSG_TEST,">>> FORCED ERROR: Message with a full queue <<<\r\n");

    vTaskDelay(pdMS_TO_TICKS(1500));

    MSG_Send_Test(MSG_TEST,">> INFO: The queue should be empty and the system recovered.\r\n");
    vTaskDelay(pdMS_TO_TICKS(1000));

    MSG_Send_Test(MSG_TEST,"\r\n--------------------------------------------------------\r\n");
    MSG_Send_Test(MSG_TEST,"[TEST 4] END: Evaluation completed.\r\n");
    MSG_Send_Test(MSG_TEST,"========================================================\r\n");
}


void Test_Concurrent_Time(uint32_t time_ms)
{

	MSG_Send_Test(MSG_TEST,"\r\n========================================================\r\n");
	MSG_Send_Test(MSG_TEST,"[TEST 5] START: Concurrent Continuous Load Test\r\n");
	MSG_Send_Test(MSG_TEST,"========================================================\r\n");

	MSG_Send_Test(MSG_TEST,">> Info: Injecting messages continuously for 20 seconds...\r\n");
	MSG_Send_Test(MSG_TEST,">> Expected: UART and FreeRTOS must remain stable under constant load.\r\n");
	MSG_Send_Test(MSG_TEST,">> Expected: The microcontroller must not hang.\r\n");
	MSG_Send_Test(MSG_TEST,"--------------------------------------------------------\r\n");

    vTaskDelay(pdMS_TO_TICKS(100));

    uint32_t start = HAL_GetTick();

    while ((HAL_GetTick() - start) < time_ms)
    {
        MSG_Send_Test(MSG_TEST,">> Concurrent load: validating RTOS stability...\r\n");

        vTaskDelay(pdMS_TO_TICKS(10));
    }

    vTaskDelay(pdMS_TO_TICKS(1000));

    MSG_Send_Test(MSG_TEST,"--------------------------------------------------------\r\n");
    MSG_Send_Test(MSG_TEST,"[TEST 5] END: Concurrent evaluation completed.\r\n");
    MSG_Send_Test(MSG_TEST,"========================================================\r\n");
}

void Test_Repeated_DMA_Aborts(void)
{
    MSG_Send_Test(MSG_TEST,"[TEST 6] START: Repeated DMA Aborts Test\r\n");
    MSG_Send_Test(MSG_TEST,"========================================================\r\n");

    MSG_Send_Test(MSG_TEST,">> Info: Starting and aborting 20 quick DMA transfers...\r\n");
    MSG_Send_Test(MSG_TEST,">> Expected: The HAL driver and DMA hardware must withstand abrupt aborts.\r\n");
    MSG_Send_Test(MSG_TEST,">> Expected: Afterwards, the UART must recover and print the end of this test.\r\n");
    MSG_Send_Test(MSG_TEST,"--------------------------------------------------------\r\n");

    vTaskDelay(pdMS_TO_TICKS(100));

    ALIGN_32BYTES(static char buffer[64]);
    strcpy(buffer, "DMA message to abort repeatedly\r\n");

    for (int i = 0; i < 20; i++)
    {
        SCB_CleanDCache_by_Addr((uint32_t*)buffer, 64);

        if (huart3.gState == HAL_UART_STATE_READY)
        {
            HAL_UART_Transmit_DMA(&huart3, (uint8_t*)buffer, strlen(buffer));

            vTaskDelay(pdMS_TO_TICKS(1));
        }

        HAL_UART_AbortTransmit(&huart3);

        vTaskDelay(pdMS_TO_TICKS(10));
    }

    vTaskDelay(pdMS_TO_TICKS(100));

    MSG_Send_Test(MSG_TEST,"--------------------------------------------------------\r\n");
    MSG_Send_Test(MSG_TEST,"[TEST 6] END: Hardware evaluation completed.\r\n");
    MSG_Send_Test(MSG_TEST,"========================================================\r\n");
}

