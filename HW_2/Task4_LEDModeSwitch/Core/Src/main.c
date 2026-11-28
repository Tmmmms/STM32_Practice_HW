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
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "math.h"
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
uint32_t PressedTime;
uint8_t ButtonPressed = 0;
volatile uint8_t PWM_UpdateFlag = 0;
volatile uint8_t DebounceEnabled = 0;
volatile uint8_t LEDMode = 0;
volatile uint8_t LEDMode_1_DutyListIndx = 3;
volatile uint32_t Switch_Time;
volatile float Delta;
const uint16_t LongPressCountDown = 1000;
float Duty[4]={0.25, 0.5, 0.75, 1.0};
float DeltaLUT[4]={2.094395, 1.570796, 1.047198, 0};
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	if(GPIO_Pin == GPIO_PIN_2 && DebounceEnabled == 0)
	{
		DebounceEnabled = 1;
		__HAL_TIM_CLEAR_FLAG(&htim1, TIM_FLAG_UPDATE);
		__HAL_TIM_SET_COUNTER(&htim1, 0);
		HAL_TIM_Base_Start_IT(&htim1);
	}
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if (htim == &htim3 && LEDMode == 1)
  {
    PWM_UpdateFlag = 1;
  }
  else if (htim == &htim1)
  {
    HAL_TIM_Base_Stop_IT(&htim1);
    GPIO_PinState PinState = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2);
    if (ButtonPressed == 0 && PinState == GPIO_PIN_RESET)
    {
      ButtonPressed = 1;
      PressedTime = HAL_GetTick();
    }
    if (ButtonPressed == 1 && PinState == GPIO_PIN_SET)
    {
      ButtonPressed = 0;
      if((HAL_GetTick() - PressedTime) >= LongPressCountDown )
      {
        LEDMode = (1 - LEDMode);
        if (LEDMode == 1)
        {
          Switch_Time = HAL_GetTick();
          Delta = DeltaLUT[LEDMode_1_DutyListIndx];
        }
      }
      else if (LEDMode == 0)
      {
        LEDMode_1_DutyListIndx = (LEDMode_1_DutyListIndx + 1) % 4;
      }      
      PWM_UpdateFlag = 1;
    }
    DebounceEnabled = 0;//防止在检测处理期间再次触发，发生中断，再过20ms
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
  MX_TIM1_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */
  HAL_TIM_Base_Start_IT(&htim3);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  uint16_t PWM_ARR = __HAL_TIM_GET_AUTORELOAD(&htim2);
  uint16_t CCR_LED = Duty[LEDMode_1_DutyListIndx] * (PWM_ARR + 1);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, CCR_LED);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);//填入后再开始输出PWM
  while (1)
  {
    if (PWM_UpdateFlag == 1)
    {
      PWM_UpdateFlag = 0;
      if (LEDMode == 1)
      {
        float t = 0.001f * ((HAL_GetTick() - Switch_Time)%2000);
        float Duty_LED = (0.5f)*cosf(3.14159265f*t - Delta) + 0.5f;//假如在这里发生中断（模式切换），中断结束后回到此处可能会写入不匹配的CCR（虽然只有1帧）
        CCR_LED = Duty_LED * (PWM_ARR + 1);
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, CCR_LED);
      }
      else
      {
        CCR_LED = Duty[LEDMode_1_DutyListIndx] * (PWM_ARR + 1);
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, CCR_LED);
      }
      //PWM_UpdateFlag = 0;//若当主循环执行CCR更新时出现了新的更新请求（切换），此处重置将会丢弃该请求，因此应放在开头
    }    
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

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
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
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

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
