/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "main.h"
#include "cmsis_os.h"
#include "adc.h"
#include "i2c.h"
#include "rtc.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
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

/* USER CODE BEGIN PV */
uint32_t adcRaw   = 0;     // Giá trị ADC (0 đến 4095)
float    voltage  = 0.0f;  // Điện áp (0 đến 3.3)
float    tempC    = 0.0f;  // Nhiệt độ 
extern float tempC; // Biến nhiệt độ

/* Biến xử lý UART */
uint8_t  rxByte   = 0;      /* 1 byte nhận từng lần qua ngắt */
uint8_t  rxBuf[32];         /* Buffer tích lũy từng ký tự */
uint8_t  rxIdx    = 0;      /* Vị trí ghi tiếp theo trong buffer */
uint8_t  cmdReady = 0;      /* = 1 khi nhận xong 1 lệnh (kết thúc bằng \n) */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void MX_FREERTOS_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
float Read_LM35(void)
{
    HAL_ADC_Start(&hadc1);
    if (HAL_ADC_PollForConversion(&hadc1, 100) == HAL_OK)
    {
        adcRaw  = HAL_ADC_GetValue(&hadc1);
        voltage = (float)adcRaw * 3300.0f / 4095.0f; // mV
        tempC   = voltage / 10.0f;                    // 10mV/C
    }
    HAL_ADC_Stop(&hadc1);
    return tempC;
}

/* Tắt tất cả màu LED */
void RGB_Off(void)
{
   HAL_GPIO_WritePin(GPIOA, LED_R_Pin, GPIO_PIN_RESET); /* Tắt R */
   HAL_GPIO_WritePin(GPIOA, LED_G_Pin, GPIO_PIN_RESET); /* Tắt G */
   HAL_GPIO_WritePin(GPIOA, LED_B_Pin, GPIO_PIN_RESET); /* Tắt B */
}

/* Bật LED một màu: 'R'=đỏ, 'G'=xanh lá, 'Y'=vàng (R+G), 'B'=xanh dương */
void RGB_SetColor(char color)
{
    RGB_Off(); /* Tắt hết trước để tránh pha màu ngoài ý muốn */
    switch(color)
    {
        case 'G': /* Xanh lá — bình thường */
            HAL_GPIO_WritePin(GPIOA, LED_G_Pin, GPIO_PIN_SET);
            break;
        case 'Y': /* Vàng = Đỏ + Xanh lá */
            HAL_GPIO_WritePin(GPIOA, LED_R_Pin, GPIO_PIN_SET);
            HAL_GPIO_WritePin(GPIOA, LED_G_Pin, GPIO_PIN_SET);
            break;
        case 'R': /* Đỏ — nguy hiểm */
            HAL_GPIO_WritePin(GPIOA, LED_R_Pin, GPIO_PIN_SET);
            break;
        default: break;
    }
}

/* Cảnh báo LED theo 3 ngưỡng nhiệt độ */
void Warning_LED(float temp)
{
    if (temp >= 0.0f && temp <= 30.0f)
			{
				RGB_SetColor('G'); /* Bình thường: Xanh lá */
			}
    else if (temp > 30.0f && temp < 40.0f) 
			{
				RGB_SetColor('Y'); /* Hơi ấm: Vàng*/
			}
    else if (temp >= 40.0f)
			{
				RGB_SetColor('R'); /* Nóng cao: Đỏ*/
			}
		else
			{
				RGB_Off();
			}
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_ADC1_Init();
  MX_I2C1_Init();
  MX_USART3_UART_Init();
  MX_RTC_Init();
  /* USER CODE BEGIN 2 */
	LCD_Init(&hi2c1);        /* Khởi động LCD qua I2C1 */
  LCD_Clear();
  LCD_SetCursor(0, 0);     /* Dòng 0, cột 0 */
  LCD_Print("Do An II");
  HAL_Delay(1500);         /* Hiện tiêu đề 1.5 giây */
  LCD_Clear();

  /* Kích hoạt nhận ngắt UART: đọc 1 byte, lưu vào rxByte */
  HAL_UART_Receive_IT(&huart3, &rxByte, 1);

  /* Thông báo khởi động lên PC */
  char startMsg[] = "=== He Thong Do Nhiet Do ===\r\n";
  HAL_UART_Transmit(&huart3, (uint8_t*)startMsg, sizeof(startMsg)-1, 100);

  /* USER CODE END 2 */

  /* Call init function for freertos objects (in cmsis_os2.c) */
  MX_FREERTOS_Init();

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
{
	char uartBuf[64];
  char lcdBuf[16];

  /* Đọc nhiệt độ */
  tempC = Read_LM35();
	Warning_LED(tempC);
	
  /* Gửi nhiệt độ lên PC qua UART */
  sprintf(uartBuf, "Nhiet do: %.1f C\r\n", tempC);
  HAL_UART_Transmit(&huart3, (uint8_t*)uartBuf, strlen(uartBuf), 100);

  /* Gửi cảnh báo nếu vượt ngưỡng */
  if (tempC >= 40.0f)
  {
      char warn[] = ">>> CANH BAO: Nhiet do cao! <<<\r\n";
      HAL_UART_Transmit(&huart3, (uint8_t*)warn, sizeof(warn)-1, 100);
  }

  /* Xử lý lệnh nhận từ Hercules */
  if (cmdReady == 1)
  {
      cmdReady = 0;
      if      (strcmp((char*)rxBuf, "LED_ON" ) == 0) { RGB_SetColor('G'); HAL_UART_Transmit(&huart3,(uint8_t*)"OK: LED On\r\n", 12, 100); }
      else if (strcmp((char*)rxBuf, "LED_OFF") == 0) { RGB_Off();         HAL_UART_Transmit(&huart3,(uint8_t*)"OK: LED Off\r\n",13, 100); }
      else if (strcmp((char*)rxBuf, "RESET"  ) == 0) { HAL_NVIC_SystemReset(); } /* Reset board */
      else
      {
          char unk[40];
          sprintf(unk, "Lenh khong ro: %s\r\n", rxBuf);
          HAL_UART_Transmit(&huart3,(uint8_t*)unk, strlen(unk), 100);
      }
  }

  /* Cập nhật LCD */
  sprintf(lcdBuf, "Temp:%.1f C  ", tempC);
  LCD_SetCursor(0, 0);
  LCD_Print(lcdBuf);

  HAL_Delay(400);

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_LSI|RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_RTC|RCC_PERIPHCLK_ADC;
  PeriphClkInit.RTCClockSelection = RCC_RTCCLKSOURCE_LSI;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
#include "global_vars.h"
#include "cmsis_os.h"

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART3) return;

    if (g_rxByte == '\n' || g_rxByte == '\r')
    {
        // Kết thúc một lệnh
        if (g_rxIdx > 0)
        {
            g_rxBuf[g_rxIdx] = '\0';
            g_rxIdx = 0;
            // Give semaphore để Setup_Time_Task xử lý
            osSemaphoreRelease(SimpleSemaphoreHandle);
        }
    }
    else if (g_rxIdx < RX_BUF_SIZE - 1)
    {
        g_rxBuf[g_rxIdx++] = g_rxByte;
    }

    // Kích hoạt lại ngắt — BẮT BUỘC
    HAL_UART_Receive_IT(&huart3, &g_rxByte, 1);
}

/* USER CODE END 4 */

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM1 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM1)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
