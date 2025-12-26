/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "led_app.h" //LED应用
#include "ebtn_app.h" //按键应用
#include "uart_app.h" //UART应用
#include "adc_app.h" //ADC应用
#include "selftest_app.h" //采样任务
#include "oled_app.h" //OLED显示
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
osThreadId ledTaskHandle; //LED任务句柄(1ms周期)
osThreadId buttonTaskHandle; //按键任务句柄(1ms周期)
osThreadId uartTaskHandle; //UART任务句柄(10ms周期)
osThreadId adcTaskHandle; //ADC任务句柄(10ms周期)
osThreadId samplingTaskHandle; //采样任务句柄(100ms周期)
osThreadId oledTaskHandle; //OLED任务句柄(500ms周期)
/* USER CODE END Variables */
osThreadId defaultTaskHandle;

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
void LedTask(void const * argument); //LED任务函数声明
void ButtonTask(void const * argument); //按键任务函数声明
void UartTask(void const * argument); //UART任务函数声明
void AdcTask(void const * argument); //ADC任务函数声明
void SamplingTask(void const * argument); //采样任务函数声明
void OledTask(void const * argument); //OLED任务函数声明
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void const * argument);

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

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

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
  osThreadDef(defaultTask, StartDefaultTask, osPriorityNormal, 0, 128);
  defaultTaskHandle = osThreadCreate(osThread(defaultTask), NULL);

  /* USER CODE BEGIN RTOS_THREADS */
  /* 创建工业电压系统任务 */
  osThreadDef(ledTask, LedTask, osPriorityHigh, 0, 128); //LED任务(高优先级)
  ledTaskHandle = osThreadCreate(osThread(ledTask), NULL);
  
  osThreadDef(buttonTask, ButtonTask, osPriorityHigh, 0, 256); //按键任务(高优先级)
  buttonTaskHandle = osThreadCreate(osThread(buttonTask), NULL);
  
  osThreadDef(uartTask, UartTask, osPriorityNormal, 0, 512); //UART任务(普通优先级)
  uartTaskHandle = osThreadCreate(osThread(uartTask), NULL);
  
  osThreadDef(adcTask, AdcTask, osPriorityNormal, 0, 256); //ADC任务(普通优先级)
  adcTaskHandle = osThreadCreate(osThread(adcTask), NULL);
  
  osThreadDef(samplingTask, SamplingTask, osPriorityBelowNormal, 0, 1024); //采样任务(低优先级)
  samplingTaskHandle = osThreadCreate(osThread(samplingTask), NULL);
  
  osThreadDef(oledTask, OledTask, osPriorityBelowNormal, 0, 256); //OLED任务(低优先级)
  oledTaskHandle = osThreadCreate(osThread(oledTask), NULL);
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

/**
 * @brief LED任务 - 1ms周期扫描LED状态
 */
void LedTask(void const * argument)
{
  for(;;)
  {
    led_proc(); //LED处理函数
    osDelay(1); //1ms延时
  }
}

/**
 * @brief 按键任务 - 1ms周期扫描按键
 */
void ButtonTask(void const * argument)
{
  for(;;)
  {
    ebtn_task(); //按键扫描函数
    osDelay(1); //1ms延时
  }
}

/**
 * @brief UART任务 - 10ms周期处理串口命令
 */
void UartTask(void const * argument)
{
  for(;;)
  {
    uart_proc(); //UART命令处理函数
    osDelay(10); //10ms延时
  }
}

/**
 * @brief ADC任务 - 10ms周期处理ADC数据
 */
void AdcTask(void const * argument)
{
  for(;;)
  {
    adc_task(); //ADC数据处理函数
    osDelay(10); //10ms延时
  }
}

/**
 * @brief 采样任务 - 100ms周期执行采样和存储
 */
void SamplingTask(void const * argument)
{
  for(;;)
  {
    sampling_task_handler(); //采样处理函数
    osDelay(100); //100ms延时
  }
}

/**
 * @brief OLED任务 - 500ms周期更新显示(预留)
 */
void OledTask(void const * argument)
{
  for(;;)
  {
    // OLED显示更新(当前未实现，预留功能)
    osDelay(500); //500ms延时
  }
}

/* USER CODE END Application */
