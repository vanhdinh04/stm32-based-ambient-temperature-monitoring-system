#ifndef GLOBAL_VARS_H
#define GLOBAL_VARS_H

#include "stm32f1xx_hal.h"
#include "cmsis_os.h"

/* Nhiet do chia se giua các task */
extern float      g_temperature;   // gia tri nhiet do hien tai (°C)
extern osMutexId  tempMutexHandle; // Mutex bao ve g_temperature

#endif

#define RX_BUF_SIZE  32

extern uint8_t  g_rxByte;            // Byte nhan tung lan qua ngat
extern uint8_t  g_rxBuf[RX_BUF_SIZE];// Buffer tich luy ky tu lenh
extern uint8_t  g_rxIdx;             // Vi tri ghi tiep theo
extern osSemaphoreId SimpleSemaphoreHandle;  // Semaphore tu CubeMX
extern osSemaphoreId UARTSemaphoreHandle;
