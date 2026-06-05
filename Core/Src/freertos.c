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
#include "OLED.h"
#include "DS18B20.h"
#include <stdio.h>
#include "ESP8266.h"
#include <string.h>
#include "queue.h"
#include "iwdg.h"
#include "DTH11.h"
#include "timers.h"
#include "semphr.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef struct
{
	float temp;
	float temp1;
	float humidity;
}SensorData_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
TaskHandle_t Task1_Handle = NULL;
TaskHandle_t Task2_Handle = NULL;
TaskHandle_t Task3_Handle = NULL;
QueueHandle_t Get_temp = NULL;
TimerHandle_t timer1 = NULL;
SemaphoreHandle_t semaphore = NULL;
/* USER CODE END Variables */
osThreadId defaultTaskHandle;

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
void Task1_LED1(void const* pr);
void Task2_Sensor(void const* pr);
void Task3_Onenet(void const* pr);
void Task4_humitity(void *pr);
void time1_callback(TimerHandle_t xTimer);
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void const * argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/* GetIdleTaskMemory prototype (linked to static allocation support) */
void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer, StackType_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize );

/* GetTimerTaskMemory prototype (linked to static allocation support) */
void vApplicationGetTimerTaskMemory( StaticTask_t **ppxTimerTaskTCBBuffer, StackType_t **ppxTimerTaskStackBuffer, uint32_t *pulTimerTaskStackSize );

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

/* USER CODE BEGIN GET_TIMER_TASK_MEMORY */
static StaticTask_t xTimerTaskTCBBuffer;
static StackType_t xTimerStack[configTIMER_TASK_STACK_DEPTH];

void vApplicationGetTimerTaskMemory( StaticTask_t **ppxTimerTaskTCBBuffer, StackType_t **ppxTimerTaskStackBuffer, uint32_t *pulTimerTaskStackSize )
{
  *ppxTimerTaskTCBBuffer = &xTimerTaskTCBBuffer;
  *ppxTimerTaskStackBuffer = &xTimerStack[0];
  *pulTimerTaskStackSize = configTIMER_TASK_STACK_DEPTH;
  /* place for user code */
}
/* USER CODE END GET_TIMER_TASK_MEMORY */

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
	 semaphore =  xSemaphoreCreateMutex();
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
//	timer1 = xTimerCreate(
//	"goudan", 				//定时器的名字
//	(TickType_t)500,		//时钟溢出节拍数目
//	pdTRUE,					//是否循环
//	(void*)1,				//定时器ID
//	time1_callback);
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
	Get_temp = xQueueCreate(10,sizeof(SensorData_t));
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* definition and creation of defaultTask */
  osThreadDef(defaultTask, StartDefaultTask, osPriorityNormal, 0, 128);
  defaultTaskHandle = osThreadCreate(osThread(defaultTask), NULL);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
	xTaskCreate((TaskFunction_t)Task1_LED1,"Task1_LED1",256,NULL,4,&Task1_Handle);
	xTaskCreate((TaskFunction_t)Task2_Sensor,"Task2_LED2",256,NULL,2,&Task2_Handle);
	xTaskCreate((TaskFunction_t)Task3_Onenet,"Task3_DELTask1",1024,NULL,3,&Task3_Handle);
	//xTaskCreate((TaskFunction_t)Task4_humitity,"Task4_humitity",128,NULL,3,&Task4_Handle);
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
void Task1_LED1(void const* pr)
{
	while(1)
	{
		ESP8266_SUB();
		vTaskDelay(10);
	}
}

void time1_callback(TimerHandle_t xTimer)
{
	HAL_IWDG_Refresh(&hiwdg);
}


void Task2_Sensor(void const* pr)
{
	SensorData_t SensorData; 	
	printf("TASK2任务运行\r\n");
	while(1)
	{
		SensorData.temp = DS18B20_Gettemp();
		if(DHT11_Get_Result(&SensorData.temp1,&SensorData.humidity) == 0)
		{
			xQueueSend(Get_temp,&SensorData,portMAX_DELAY);
		}
		else
		{
			printf("失败\r\n");
		}
			
//		SensorData.temp = DS18B20_Gettemp();		
//		if( DHT11_Get_Result(&SensorData.temp1,&SensorData.humidity) == 0) 	
//		{			
//			xQueueSend(Get_temp,&SensorData,portMAX_DELAY);
//		}
//		else
//		{
//			SensorData.temp1 = 50;
//			SensorData.humidity = 0;
//			xQueueSend(Get_temp,&SensorData,portMAX_DELAY);
//		}
		
  }
}

void Task3_Onenet(void const* pr)
{
	OLED_Init();
	SensorData_t SensorData;
	static uint8_t state = 0;
	printf("TASK3任务运行\r\n");
	ESP8266_Init();	
	while(1)
	{
			if(xQueueReceive(Get_temp,&SensorData,portMAX_DELAY) == pdTRUE)
			{
					OLED_ShowFloatNum(0,0,SensorData.temp,2,2,OLED_8X16);
					OLED_ShowFloatNum(0,16,SensorData.temp1,2,2,OLED_8X16);
					OLED_ShowFloatNum(0,32,SensorData.humidity,2,2,OLED_8X16);
					OLED_Update();
				
					ESP8266_Publish_Temp(SensorData.temp,&state);
					ESP8266_Publish_Temp1(SensorData.temp1,&state);
					ESP8266_Publish_Humidity(SensorData.humidity,&state);
					if(state>= 3)
					{
						SensorData_t dummy = {0};
						while( xQueueReceive(Get_temp,&dummy,0) == pdTRUE);
						ESP8266_Init();
						state = 0;
					}
			}
			
		
			
 }
}


/* USER CODE END Application */

