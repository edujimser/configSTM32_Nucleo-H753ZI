#ifndef TESTGUART_H
#define TESTGUART_H

#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "queue.h"
#include "task.h"
#include <stdbool.h>
#include <stdio.h>

typedef enum {
	FAIL_NULL = 0,
    STATUS_STOP,
    STATUS_RUN,
} E_Status_TestUart;

// ==========================================================================================================================================
// INSTANCE
// ==========================================================================================================================================
typedef struct TestUartInstance* I_TestUart;
I_TestUart TestUart_Init(bool Action);

// ==========================================================================================================================================
// INSTANCE FUNCTIONS
// ==========================================================================================================================================
//GET -->
E_Status_TestUart TestUart_GetStatus(I_TestUart TestUart);
bool TestUart_GetActivacion(I_TestUart TestUart);
//SET -->
void TestUart_SetStatus(I_TestUart TestUart, E_Status_TestUart status);
void TestUart_SetAction(I_TestUart TestUart, bool Action);




void Test_TX(I_TestUart TestUart, bool Action);
void Test_Length_Max(void);
void Test_MSG_Empty(void);
void Test_Invalid_Characters(void);
void Test_Queue_Sature(void);
void Test_Concurrent_Time(uint32_t time_ms);
void Test_Repeated_DMA_Aborts(void);
void Test_Corrupted_FIFO(void);
void Test_Reused_Pointer(void);


#endif /* TESTGUART_H */
