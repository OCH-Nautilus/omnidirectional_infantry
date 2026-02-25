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
#include "ins_task.h"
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

/* USER CODE END Variables */
osThreadId gimbalTaskHandle;
osThreadId INSTaskHandle;
osThreadId chassisTaskHandle;
osThreadId shootTaskHandle;
osThreadId current_send_TaHandle;
osThreadId State_change_TaHandle;
osThreadId VisionTaskHandle;
osThreadId REFEREETaskHandle;
osThreadId tirggertaskHandle;
osThreadId detect_taskHandle;
osThreadId VOFATaskHandle;
osThreadId UITaskHandle;

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void gimbal_test(void const * argument);
void StartINSTask(void const * argument);
void chassis_test(void const * argument);
void shoot_test(void const * argument);
void Overall_Ctrl(void const * argument);
void Sys_state_change(void const * argument);
void vision_start(void const * argument);
void REFEREE_Task(void const * argument);
void tirgger_test(void const * argument);
void DETECT_task(void const * argument);
void StartVOFATask(void const * argument);
void UI_Task(void const * argument);

extern void MX_USB_DEVICE_Init(void);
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
  /* definition and creation of gimbalTask */
  osThreadDef(gimbalTask, gimbal_test, osPriorityHigh, 0, 256);
  gimbalTaskHandle = osThreadCreate(osThread(gimbalTask), NULL);

  /* definition and creation of INSTask */
  osThreadDef(INSTask, StartINSTask, osPriorityHigh, 0, 1024);
  INSTaskHandle = osThreadCreate(osThread(INSTask), NULL);

  /* definition and creation of chassisTask */
  osThreadDef(chassisTask, chassis_test, osPriorityAboveNormal, 0, 256);
  chassisTaskHandle = osThreadCreate(osThread(chassisTask), NULL);

  /* definition and creation of shootTask */
  osThreadDef(shootTask, shoot_test, osPriorityAboveNormal, 0, 256);
  shootTaskHandle = osThreadCreate(osThread(shootTask), NULL);

  /* definition and creation of current_send_Ta */
  osThreadDef(current_send_Ta, Overall_Ctrl, osPriorityAboveNormal, 0, 256);
  current_send_TaHandle = osThreadCreate(osThread(current_send_Ta), NULL);

  /* definition and creation of State_change_Ta */
  osThreadDef(State_change_Ta, Sys_state_change, osPriorityAboveNormal, 0, 256);
  State_change_TaHandle = osThreadCreate(osThread(State_change_Ta), NULL);

  /* definition and creation of VisionTask */
  osThreadDef(VisionTask, vision_start, osPriorityAboveNormal, 0, 256);
  VisionTaskHandle = osThreadCreate(osThread(VisionTask), NULL);

  /* definition and creation of REFEREETask */
  osThreadDef(REFEREETask, REFEREE_Task, osPriorityAboveNormal, 0, 512);
  REFEREETaskHandle = osThreadCreate(osThread(REFEREETask), NULL);

  /* definition and creation of tirggertask */
  osThreadDef(tirggertask, tirgger_test, osPriorityAboveNormal, 0, 256);
  tirggertaskHandle = osThreadCreate(osThread(tirggertask), NULL);

  /* definition and creation of detect_task */
  osThreadDef(detect_task, DETECT_task, osPriorityAboveNormal, 0, 256);
  detect_taskHandle = osThreadCreate(osThread(detect_task), NULL);

  /* definition and creation of VOFATask */
  osThreadDef(VOFATask, StartVOFATask, osPriorityAboveNormal, 0, 256);
  VOFATaskHandle = osThreadCreate(osThread(VOFATask), NULL);

  /* definition and creation of UITask */
  osThreadDef(UITask, UI_Task, osPriorityAboveNormal, 0, 256);
  UITaskHandle = osThreadCreate(osThread(UITask), NULL);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

}

/* USER CODE BEGIN Header_gimbal_test */
/**
  * @brief  Function implementing the gimbalTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_gimbal_test */
__weak void gimbal_test(void const * argument)
{
  /* init code for USB_DEVICE */
  MX_USB_DEVICE_Init();
  /* USER CODE BEGIN gimbal_test */
//  /* Infinite loop */
//	
//	 
//  for(;;)
//  {
//		
//    osDelay(1);
//  }
  /* USER CODE END gimbal_test */
}

/* USER CODE BEGIN Header_StartINSTask */
/**
* @brief Function implementing the INSTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartINSTask */
int tt=0;
void StartINSTask(void const * argument)
{
  /* USER CODE BEGIN StartINSTask */
  /* Infinite loop */
	INS_Init();
  for(;;)
  {
		tt++;
		INS_Task();
    osDelay(1);
  }
  /* USER CODE END StartINSTask */
}

/* USER CODE BEGIN Header_chassis_test */
/**
* @brief Function implementing the chassisTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_chassis_test */
__weak void chassis_test(void const * argument)
{
  /* USER CODE BEGIN chassis_test */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END chassis_test */
}

/* USER CODE BEGIN Header_shoot_test */
/**
* @brief Function implementing the shootTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_shoot_test */
__weak void shoot_test(void const * argument)
{
  /* USER CODE BEGIN shoot_test */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END shoot_test */
}

/* USER CODE BEGIN Header_Overall_Ctrl */
/**
* @brief Function implementing the current_send_Ta thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_Overall_Ctrl */
__weak void Overall_Ctrl(void const * argument)
{
  /* USER CODE BEGIN Overall_Ctrl */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END Overall_Ctrl */
}

/* USER CODE BEGIN Header_Sys_state_change */
/**
* @brief Function implementing the State_change_Ta thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_Sys_state_change */
__weak void Sys_state_change(void const * argument)
{
  /* USER CODE BEGIN Sys_state_change */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END Sys_state_change */
}

/* USER CODE BEGIN Header_vision_start */
/**
* @brief Function implementing the VisionTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_vision_start */
__weak void vision_start(void const * argument)
{
  /* USER CODE BEGIN vision_start */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END vision_start */
}

/* USER CODE BEGIN Header_REFEREE_Task */
/**
* @brief Function implementing the REFEREETask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_REFEREE_Task */
__weak void REFEREE_Task(void const * argument)
{
  /* USER CODE BEGIN REFEREE_Task */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END REFEREE_Task */
}

/* USER CODE BEGIN Header_tirgger_test */
/**
* @brief Function implementing the tirggertask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_tirgger_test */
__weak void tirgger_test(void const * argument)
{
  /* USER CODE BEGIN tirgger_test */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END tirgger_test */
}

/* USER CODE BEGIN Header_DETECT_task */
/**
* @brief Function implementing the detect_task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_DETECT_task */
__weak void DETECT_task(void const * argument)
{
  /* USER CODE BEGIN DETECT_task */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END DETECT_task */
}

/* USER CODE BEGIN Header_StartVOFATask */
/**
* @brief Function implementing the VOFATask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartVOFATask */
__weak void StartVOFATask(void const * argument)
{
  /* USER CODE BEGIN StartVOFATask */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartVOFATask */
}

/* USER CODE BEGIN Header_UI_Task */
/**
* @brief Function implementing the UITask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_UI_Task */
__weak void UI_Task(void const * argument)
{
  /* USER CODE BEGIN UI_Task */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END UI_Task */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */
