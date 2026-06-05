#include "main.h"
#include "usart.h"
#include <string.h>
#include "cmsis_os.h" 
#include <stdio.h>
#include "iwdg.h"
#include "semphr.h"
#include "ESP8266.h"

#define wifi_ssid "ruinb666"
#define wifi_pass "1234567890" 
#define PUBLISH_TEMP "AT+MQTTPUB=0,\"$sys/63AQ6Z7S9z/device/thing/property/post\",\"{\\\"id\\\":\\\"123\\\"\\,\\\"version\\\":\\\"1.0\\\"\\,\\\"params\\\":{\\\"Temp\\\":{\\\"value\\\":30.3}}}\",0,0\r\n"

#define PUBLISH_Humidity "AT+MQTTPUB=0,\"$sys/63AQ6Z7S9z/device/thing/property/post\",\"{\\\"id\\\":\\\"123\\\"\\,\\\"version\\\":\\\"1.0\\\"\\,\\\"params\\\":{\\\"RelativeHumidity\\\":{\\\"value\\\":.2f}}}\",0,0\r\n"

#define SUB "AT+MQTTSUB=0,\"$sys/63AQ6Z7S9z/device/thing/property/set\",0"


#define Reply  "AT+MQTTPUB=0,\"$sys/63AQ6Z7S9z/device/thing/property/set_reply\",\"{\\\"id\\\":\\\"123\\\"\\,\\\"code\\\":200\\,\\\"msg\\\":\\\"success\\\"}\",0,0"
unsigned char buf[256];
uint8_t RX_Data;
uint8_t RX_State;

void ESP8266_Send(const char* Arr)
{
	HAL_UART_Transmit(&huart3,(uint8_t*)Arr,strlen(Arr),100);
}



uint8_t ESP8266_SendCmdwaitOK(const char* Cmd, const char* expectrespond, uint16_t Timeout)
{
	uint32_t start = HAL_GetTick();			//超时时间
	uint8_t index = 0;
	uint8_t ret = 0;
	uint8_t buf[256];
	if(xSemaphoreTake(semaphore,pdMS_TO_TICKS(Timeout)) != pdPASS) {return 0;}	
	ESP8266_Send(Cmd);
	ESP8266_Send("\r\n");
	
	memset(buf,0,sizeof(buf)/sizeof (buf[0]));
	while((HAL_GetTick() - start) < Timeout )
	{
		HAL_IWDG_Refresh(&hiwdg);
		if(HAL_UART_Receive(&huart3,(uint8_t*) & buf[index],1,10) == HAL_OK)//将串口三接收到的消息存放在buf数组中
		{
			HAL_UART_Transmit(&huart1,(uint8_t*)&buf[index],1,10);//回传到串口1
			index++;
		}
		if(strstr((const char*)buf,expectrespond) != NULL)
		{
			ret = 1;
			break;
		}
	}
	xSemaphoreGive(semaphore);
	buf[index] = '\0';
	return ret;
}

void ESP8266_Init(void)
{
	vTaskDelay(200);	
	
  ESP8266_SendCmdwaitOK("AT+MQTTCLEAN=0", "OK", 2000); 
	vTaskDelay(2000);
	
	ESP8266_SendCmdwaitOK("AT","OK",500);
	
	ESP8266_SendCmdwaitOK("ATE0","OK",100);
	
  ESP8266_SendCmdwaitOK("AT+CWMODE=1", "OK", 1000);
  ESP8266_SendCmdwaitOK("AT+CWJAP=\"" wifi_ssid "\",\"" wifi_pass "\"", "OK", 15000);
  ESP8266_SendCmdwaitOK("AT+CIFSR", "OK", 1000);
	
	ESP8266_SendCmdwaitOK("AT+MQTTUSERCFG=0,1,\"device\",\"63AQ6Z7S9z\",\"version=2018-10-31&res=products%2F63AQ6Z7S9z%2Fdevices%2Fdevice&et=1830001080&method=md5&sign=QO65s8K8glHGqGG4uknlCg%3D%3D\",0,0,\"\"","OK",3000);//配置MQTT
	

	
	ESP8266_SendCmdwaitOK("AT+MQTTCONN=0,\"mqtts.heclouds.com\",1883,1","OK",5000);//连接到ONENET
	ESP8266_SendCmdwaitOK("AT+MQTTSUB=0,\"$sys/63AQ6Z7S9z/device/thing/property/set\",0","OK",500);
	HAL_UART_Receive_IT(&huart3,&RX_Data,1);
	vTaskDelay(2000);
}


void ESP8266_Publish_Temp(float Temp,uint8_t* state)
{
	uint8_t msg[256];
	sprintf((char*)msg,"AT+MQTTPUB=0,\"$sys/63AQ6Z7S9z/device/thing/property/post\",\"{\\\"id\\\":\\\"123\\\"\\,\\\"version\\\":\\\"1.0\\\"\\,\\\"params\\\":{\\\"Temp\\\":{\\\"value\\\":%.2f}}}\",0,0\r\n",Temp);
	ESP8266_Send((char*)msg);
	
}

void ESP8266_Publish_Humidity(float Humidity,uint8_t* state)
{
	uint8_t msg[256];
	sprintf((char*)msg,"AT+MQTTPUB=0,\"$sys/63AQ6Z7S9z/device/thing/property/post\",\"{\\\"id\\\":\\\"123\\\"\\,\\\"version\\\":\\\"1.0\\\"\\,\\\"params\\\":{\\\"RelativeHumidity\\\":{\\\"value\\\":%.2f}}}\",0,0\r\n",Humidity);
	ESP8266_Send((char*)msg);

	
}

void ESP8266_Publish_Temp1(float temp1,uint8_t* state)
{
	uint8_t msg[256];
	sprintf((char*)msg,"AT+MQTTPUB=0,\"$sys/63AQ6Z7S9z/device/thing/property/post\",\"{\\\"id\\\":\\\"123\\\"\\,\\\"version\\\":\\\"1.0\\\"\\,\\\"params\\\":{\\\"CurrentTemperature\\\":{\\\"value\\\":%.2f}}}\",0,0\r\n",temp1);
	ESP8266_Send((char*)msg);

}

void ESP8266_SUB(void)
{
	uint8_t local_msg[256];
			 if(RX_State)
			{
				if(xSemaphoreTake(semaphore,pdMS_TO_TICKS(50)) == pdTRUE)
				{
					RX_State = 0;
					strcpy((char*)local_msg, (char*)buf);
					xSemaphoreGive(semaphore);
				}
				else
					return;
					
					if((strstr((char*)local_msg,"LED")) != NULL)
					{
						printf("调试信息\r\n");
						
						char cmd_id[16] = {0};
						char *id_start = strstr((char*)local_msg, "\"id\":\"");
						if(id_start != NULL)
						{
							id_start += 6; // 跳过 "id":"
							uint8_t i=0;
							while(id_start[i] != '"' && i<15) 
							{ 
								cmd_id[i] = id_start[i]; 
								i++;
							}
							//HAL_UART_Transmit(&huart1,(uint8_t*)cmd_id,strlen(cmd_id),10);
						}
						
						char reply_local_msg[256];
						sprintf(reply_local_msg,
							"AT+MQTTPUB=0,\"$sys/63AQ6Z7S9z/device/thing/property/set_reply\",\"{\\\"id\\\":\\\"%s\\\"\\,\\\"code\\\":200\\,\\\"msg\\\":\\\"success\\\"}\",0,0\r\n",
							cmd_id);
						if(xSemaphoreTake(semaphore,pdMS_TO_TICKS(50)) == pdTRUE)
						{
							ESP8266_Send((char*)reply_local_msg);
							xSemaphoreGive(semaphore);
						}
						HAL_GPIO_TogglePin(GPIOA,GPIO_PIN_1);
					}
				}
						
}	



void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	static uint16_t idx = 0;
	if(huart->Instance == USART3)
	{
		if(RX_Data == '\n')
		{
			buf[idx] = '\0';
			RX_State = 1;
			idx = 0;
		}
		else if(idx < 255)
		{
			buf[idx++] = RX_Data;
			buf[idx] = '\0';
		}
		HAL_UART_Receive_IT(&huart3,&RX_Data,1);
	}
}


