/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "global_vars.h"
#include "lcd_i2c.h"
#include <stdio.h>
#include <string.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
extern UART_HandleTypeDef huart3;
extern I2C_HandleTypeDef  hi2c1;  // Khai báo cho LCD
extern RTC_HandleTypeDef  hrtc;   // Khai báo cho Dong ho RTC
extern ADC_HandleTypeDef   hadc1;
/* USER CODE END Variables */
osThreadId defaultTaskHandle;
osThreadId Measure_TempHandle;
osThreadId Display_LCDHandle;
osThreadId Warning_TaskHandle;
osThreadId Setup_Time_TaskHandle;
osMutexId tempMutexHandle;
osSemaphoreId SimpleSemaphoreHandle;
osSemaphoreId UARTSemaphoreHandle;

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
extern float Read_LM35(void);
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void const * argument);
extern void MeasureTemp(void const * argument);
extern void DisplayLCD(void const * argument);
extern void WarningTask(void const * argument);
extern void SetupTimeTask(void const * argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/* GetIdleTaskMemory prototype (linked to static allocation support) */
void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer, StackType_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize );

/* USER CODE BEGIN GET_IDLE_TASK_MEMORY */
static StaticTask_t xIdleTaskTCBBuffer;
static StackType_t xIdleStack[configMINIMAL_STACK_SIZE];

void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer, StackType_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize )
{
  *ppxIdleTaskTCBBuffer = &xIdleTaskTCBBuffer;
  *ppxIdleTaskStackBuffer = &xIdleStack[0];
  *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
  /* place for user code */
}
/* USER CODE END GET_IDLE_TASK_MEMORY */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */
  /* Create the mutex(es) */
  /* definition and creation of tempMutex */
  osMutexDef(tempMutex);
  tempMutexHandle = osMutexCreate(osMutex(tempMutex));

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* Create the semaphores(s) */
  /* definition and creation of SimpleSemaphore */
  osSemaphoreDef(SimpleSemaphore);
  SimpleSemaphoreHandle = osSemaphoreCreate(osSemaphore(SimpleSemaphore), 1);

  /* definition and creation of UARTSemaphore */
  osSemaphoreDef(UARTSemaphore);
  UARTSemaphoreHandle = osSemaphoreCreate(osSemaphore(UARTSemaphore), 1);

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* definition and creation of defaultTask */
  osThreadDef(defaultTask, StartDefaultTask, osPriorityIdle, 0, 128);
  defaultTaskHandle = osThreadCreate(osThread(defaultTask), NULL);

  /* definition and creation of Measure_Temp */
  osThreadDef(Measure_Temp, MeasureTemp, osPriorityNormal, 0, 256);
  Measure_TempHandle = osThreadCreate(osThread(Measure_Temp), NULL);

  /* definition and creation of Display_LCD */
  osThreadDef(Display_LCD, DisplayLCD, osPriorityNormal, 0, 256);
  Display_LCDHandle = osThreadCreate(osThread(Display_LCD), NULL);

  /* definition and creation of Warning_Task */
  osThreadDef(Warning_Task, WarningTask, osPriorityAboveNormal, 0, 256);
  Warning_TaskHandle = osThreadCreate(osThread(Warning_Task), NULL);

  /* definition and creation of Setup_Time_Task */
  osThreadDef(Setup_Time_Task, SetupTimeTask, osPriorityNormal, 0, 256);
  Setup_Time_TaskHandle = osThreadCreate(osThread(Setup_Time_Task), NULL);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void const * argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartDefaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */
void MeasureTemp(void const * argument)
{
	float raw = 0.0f;
  for(;;)
  {
    /* USER CODE BEGIN MeasureTempTask */
    // 1. Ðoc ADC — hàm Read_LM35() viet tu tuan 5
    raw = Read_LM35();

    // 2. Ghi vào bien toàn cuc — dùng mutex tránh xung dot
    if (osMutexWait(tempMutexHandle, 50) == osOK)
    {
        g_temperature = raw;
        osMutexRelease(tempMutexHandle);
    }

    /* USER CODE END MeasureTempTask */
		osDelay(400);   // Cho 400ms roi doc lai
  }
}

void DisplayLCD(void const * argument)
{
	char line1[17], line2[17];
  float localTemp = 0.0f;
  RTC_TimeTypeDef sTime;
  RTC_DateTypeDef sDate;

	// Khoi tao LCD lan dau (chuyen tu main sang dây)
  LCD_Init(&hi2c1);
  LCD_Clear();

  for(;;)
  {
    /* USER CODE BEGIN DisplayLCDTask */
    // 1. Lay nhiet do tu bien toàn cuc (có mutex)
    if (osMutexWait(tempMutexHandle, 10) == osOK)
    {
        localTemp = g_temperature;
        osMutexRelease(tempMutexHandle);
    }
		
		if (osSemaphoreWait(UARTSemaphoreHandle, 50) == osOK)
		{
				char uBuf[40];
				snprintf(uBuf, 40, "Nhiet do: %.1f C\r\n", localTemp);
				HAL_UART_Transmit(&huart3,(uint8_t*)uBuf, strlen(uBuf), 100);
				osSemaphoreRelease(UARTSemaphoreHandle);
		}

    // 2. Lay gio tu RTC
    HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN); // BAT BUOC goi GetDate sau GetTime

    // 3. Ðinh dang chuoi
    snprintf(line1, 17, "Temp:%.1fC      ", localTemp);
    snprintf(line2, 17, "Time:%02d:%02d:%02d  ",
             sTime.Hours, sTime.Minutes, sTime.Seconds);

    // 4. Hien thi lên LCD
    LCD_SetCursor(0, 0);
    LCD_Print(line1);
    LCD_SetCursor(1, 0);
    LCD_Print(line2);

    /* USER CODE END DisplayLCDTask */
		osDelay(50);   // Cap nhat moi 50ms
  }
}

void WarningTask(void const * argument)
{
	float localTemp     = 0.0f;
  char  lastColor     = 0;      // Màu LED hien tai — tránh ghi GPIO liên tuc
  char  warnMsg[64];	
  uint8_t warnSent    = 0;      // Tránh gui canh báo lap liên tuc

  for(;;)
  {
    /* USER CODE BEGIN WarningTask */
    // 1. Lay nhiet do (có mutex)
    if (osMutexWait(tempMutexHandle, 10) == osOK)
    {
        localTemp = g_temperature;
        osMutexRelease(tempMutexHandle);
    }

    // 2. Ðieu khien LED theo nguong (chi ghi GPIO khi màu thay doi)
    char newColor;
    if      (localTemp < 30.0f)  newColor = 'G';
    else if (localTemp < 40.0f)  newColor = 'Y';
    else                         newColor = 'R';

    if (newColor != lastColor)
    {
        RGB_SetColor(newColor);
        lastColor = newColor;
    }

    // 3. Gui canh báo UART khi vuot nguong (chi gui 1 lan moi lan vuot)
    if (localTemp >= 40.0f && warnSent == 0)
    {
        warnSent = 1;
        // Xin semaphore UART truoc khi gui
        if (osSemaphoreWait(UARTSemaphoreHandle, 200) == osOK)
        {
            snprintf(warnMsg, 64, ">>> CANH BAO: %.1f C - Nhiet qua cao!\r\n", localTemp);
            HAL_UART_Transmit(&huart3,(uint8_t*)warnMsg, strlen(warnMsg), 200);
            osSemaphoreRelease(UARTSemaphoreHandle);
        }
    }
    else if (localTemp < 38.0f)
    {
        warnSent = 0; // Reset de gui lai lan sau neu nhiet lai tang
    }

    /* USER CODE END WarningTask */
		osDelay(200);   // Kiem tra moi 200ms
  }
}

void SetupTimeTask(void const * argument)
{
	RTC_TimeTypeDef newTime = {0};
  char reply[64];
  int h, m, s;

  for(;;)
  {
    /* USER CODE BEGIN SetupTimeTask */
    // 1. Cho semaphore tu ISR UART (cho vô han — portMAX_DELAY)
    //    Task này ngu hoàn toàn cho den khi nhan duoc lenh tu PC
    osSemaphoreWait(SimpleSemaphoreHandle, osWaitForever);

    // 2. Ðoc lenh tu buffer (g_rxBuf dã duoc ISR ghi xong)
    char *cmd = (char*)g_rxBuf;

    // 3. Phân tích lenh
    if (strncmp(cmd, "T:", 2) == 0)
    {
        // Lenh cài gio: T:HH:MM:SS
        if (sscanf(cmd+2, "%d:%d:%d", &h, &m, &s) == 3
            && h>=0 && h<24 && m>=0 && m<60 && s>=0 && s<60)
        {
            newTime.Hours   = (uint8_t)h;
            newTime.Minutes = (uint8_t)m;
            newTime.Seconds = (uint8_t)s;
            HAL_RTC_SetTime(&hrtc, &newTime, RTC_FORMAT_BIN);

            // Phan hoi lai PC
            snprintf(reply,64,"OK: Da cai gio %02d:%02d:%02d\r\n",h,m,s);
        }
        else
        {
            snprintf(reply,64,"LOI: Dinh dang sai. Dung T:HH:MM:SS\r\n");
        }
    }
    else if (strcmp(cmd, "STATUS") == 0)
    {
        // Lenh STATUS: gui nhiet do và gio hien tai
        RTC_TimeTypeDef t; RTC_DateTypeDef d;
        HAL_RTC_GetTime(&hrtc,&t,RTC_FORMAT_BIN);
        HAL_RTC_GetDate(&hrtc,&d,RTC_FORMAT_BIN);
        snprintf(reply,64,"STATUS: Nhiet=%.1fC Gio=%02d:%02d:%02d\r\n",
                 g_temperature, t.Hours, t.Minutes, t.Seconds);
    }
    else
    {
        snprintf(reply,64,"LOI: Lenh khong xac dinh: %s\r\n",cmd);
    }

    // 4. Gui phan hoi ve PC (dùng UARTSemaphore)
    if (osSemaphoreWait(UARTSemaphoreHandle, 200) == osOK)
    {
        HAL_UART_Transmit(&huart3,(uint8_t*)reply,strlen(reply),200);
        osSemaphoreRelease(UARTSemaphoreHandle);
    }

    /* USER CODE END SetupTimeTask */
  }
}
/* USER CODE END Application */

