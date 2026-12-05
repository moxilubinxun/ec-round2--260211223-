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
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "usb_device.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
#include <stdio.h>
#include "bsp_pwm.h"
#include "app_t2.h"
#include "app_t3.h"
#include "app_t4.h"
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

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
//printf 重定向串口1
int _write(int file, char *ptr, int len)
{
  HAL_UART_Transmit(&huart1, (uint8_t*)ptr, len, HAL_MAX_DELAY);
  return len;
}
// 获取复位原因
const char* Get_Reset_Cause(void)
{
  if (__HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST) != RESET)
  {
    return "Independent Watchdog Reset";
  }
  else if (__HAL_RCC_GET_FLAG(RCC_FLAG_WWDGRST) != RESET)
  {
    return "Window Watchdog Reset";
  }
  else if (__HAL_RCC_GET_FLAG(RCC_FLAG_SFTRST) != RESET)
  {
    return "Software Reset";
  }
  else if (__HAL_RCC_GET_FLAG(RCC_FLAG_PORRST) != RESET)
  {
    return "Power-On Reset";
  }
  else if (__HAL_RCC_GET_FLAG(RCC_FLAG_PINRST) != RESET)
  {
    return "External Pin Reset";
  }
  else
  {
    return "Unknown Reset Cause";
  }
}
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
uint8_t led_toggle_enable = 1; //允许自动闪烁
uint32_t led_tick =0; //闪烁计时器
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
  MX_I2C1_Init();
  MX_USB_DEVICE_Init();
  MX_TIM3_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
BSP_PWM_Init(); // 初始化PWM（必须在 MX_TIM3_Init() 之后）
T2_Init(); // 初始化任务2（必须在 BSP_PWM_Init() 之后）
T3_init(); // 初始化任务3（必须在 T2_Init() 之后）
T3_set_gohome(); // 回零（必须在 T3_Init() 之后）
T4_Init();
HAL_Delay(1000);      /* ← 等舵机从 0 走到 120 停稳 */
T4_SetZero();

const char*project_name = "ec-round2-<260211223>";
printf("Project Name: %s,SYSCLK: %luHZ,Reset Cause: %s\n", project_name, HAL_RCC_GetSysClockFreq(), Get_Reset_Cause());

__HAL_RCC_CLEAR_RESET_FLAGS();//清除复位标志 

printf("System initialized successfully.& GoHome Start\n");

uint8_t step = 0;//状态机步骤
int16_t target_angle[4];//目标角度
uint8_t last_t3_status = 0;//上一次状态
uint32_t t3_tick = 0;//5ms调度计时
bool start_flag = false; //开始标志
bool stop_flag = false; //停止标志
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    if(led_toggle_enable && (HAL_GetTick() - led_tick >= 500)) //每500ms切换一次LED状态
    {
      HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
      led_tick = HAL_GetTick();
    }
    /* 按键检测：仅在一次"按下"时触发，按住不会连续翻转 */
    static uint8_t key_last_pressed = 0;
    uint8_t key_pressed = (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET); //按键接在PA0，低电平按下

    if(key_pressed && !key_last_pressed) //按下沿
    {
      HAL_Delay(20); //消抖延时
      if(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET)
      {
        led_toggle_enable = !led_toggle_enable; //切换LED自动闪烁开关
        if(led_toggle_enable)
        {
          led_tick = HAL_GetTick(); //恢复闪烁时重新计时
        }
        HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5); //立即切换一次LED状态，给用户反馈
      }
    }
    key_last_pressed = key_pressed;
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    
    if (HAL_GetTick() - t3_tick >= 5) //严格按5ms节拍推进插补和状态机
    {
      t3_tick = HAL_GetTick();

   if (!T4_IsSafe()) {
          T3_update_5ms();
      }
    T4_Update_5ms();
    uint8_t t3_status = T3_get_status();
    if(t3_status != last_t3_status) //状态变化时打印
    {
      printf("T3 Status Changed: 0x%02X\n", t3_status);
      if(t3_status & bit2_FAULT) //如果进入故障状态
      {
        printf("Fault Detected! Please check the system.\n");
      }
      else if(t3_status & bit1_HOMING) //如果进入回零状态
      {
        printf("Homing in progress...\n");
      }
      else if(t3_status & bit3_MOVING) //如果进入运动状态
      {
        printf("Movement in progress...\n");
      }
      else //如果没有任何状态位被设置
      {
        printf("System is idle.\n");
      }
      last_t3_status = t3_status;
    }
    if(!start_flag && !(T3_get_status() & bit1_HOMING) && !(T3_get_status() & bit3_MOVING)){
      if(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1) == GPIO_PIN_RESET){ //PA1按下
        HAL_Delay(20); //消抖
        if(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1) == GPIO_PIN_RESET)
        {
          start_flag = true;
          stop_flag = false;
          step = 0; //重置状态机
          printf("Start button pressed. Starting T3 operation.\n");
        }
      }
    }
    if(start_flag && !stop_flag){
      if (!T2_IsMoving()){
      if(step == 0){
        if(!(T3_get_status() & bit1_HOMING)){
          printf("GoHome completed. Starting 1t.\n");

          target_angle[0] = 0; target_angle[1] = 800; target_angle[2] = 900; target_angle[3] = 0;
          T3_set_target(target_angle, 2000, 2);//2秒，S形曲线
          printf("T3 Status: 0x%02X, pitch=%d\r\n", t3_status, (int)T4_GetPitch01());
          step = 1;
          
        }
      }else if (step == 1){
        printf("1t completed. Starting 2t.\n");
        target_angle[0] = 0; target_angle[1] = 9000; target_angle[2] = 1200; target_angle[3] = 900;
        T3_set_target(target_angle, 2000, 2); //2秒，S形曲线
        printf("T3 Status: 0x%02X, pitch=%d\r\n", t3_status, (int)T4_GetPitch01());
        step = 2;
          
      }else if (step == 2){
        if(T3_get_status() & bit2_FAULT){
        printf("2t completed. Starting 3t.\n");
        //清除故障状态
        T3_clear_fault();
        //设置回零状态
        T3_set_gohome();
        step = 3;
      }
     }else if (step == 3){
        if(!(T3_get_status() & bit1_HOMING)){

          step =0;
          start_flag = false;
          stop_flag = true;
          printf("3t completed.\n");
      }
    }
   }
  }
    } // 5ms节拍结束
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

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 25;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 7;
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
