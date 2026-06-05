#ifndef __ESP8266_H
#define __ESP8266_H

extern SemaphoreHandle_t semaphore;


void ESP8266_Init(void);
void ESP_ForwardToDebug(void);
void ESP_Task(void *pvParameters);
void ESP8266_Publish_Temp(float Temp,uint8_t* state);
void ESP8266_Publish_Humidity(float Humidity,uint8_t* state);
void ESP8266_Publish_Temp1(float temp1,uint8_t* state);
void ESP8266_SUB(void);
//void ESP8266_Watch_Rx(void);

#endif
