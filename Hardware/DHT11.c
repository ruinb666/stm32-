#include "main.h"
#include "cmsis_os.h"
#include "delay.h"
void DHT11_W(uint8_t Value)
{
	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_3,(GPIO_PinState)Value); 
}

uint8_t DHT11_R()
{
	return HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_3);
}


void DHT11_Set_Output(void)
{
	GPIO_InitTypeDef GPIO_Initstruct = {0};
	GPIO_Initstruct.Pin = GPIO_PIN_3;
	GPIO_Initstruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_Initstruct.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(GPIOA,&GPIO_Initstruct);
}

void DHT11_Set_Intput(void)
{
	GPIO_InitTypeDef GPIO_Initstruct = {0};
	GPIO_Initstruct.Pin = GPIO_PIN_3;
	GPIO_Initstruct.Mode = GPIO_MODE_INPUT;
	GPIO_Initstruct.Pull = GPIO_PULLUP;
	GPIO_Initstruct.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(GPIOA,&GPIO_Initstruct);
}

uint8_t DHT11_Start(void)
{
	uint32_t timeout;
	DHT11_Set_Output();
	DHT11_W(0);
	HAL_Delay(20);
	DHT11_W(1);
	Delay_us(30);
	DHT11_Set_Intput();
	
	timeout = 30000;
	while(DHT11_R() == GPIO_PIN_SET && (--timeout));
	if(timeout == 0) return 1;
	
	timeout = 30000;
	while(DHT11_R() == GPIO_PIN_RESET &&(--timeout));
	if(timeout == 0) return 2;

	timeout = 30000;
	while(DHT11_R() == GPIO_PIN_SET && (--timeout));
	if(timeout == 0) return 3;
	
	
	return 0;
}

uint8_t DHT11_Sead_Byte(uint8_t* data)
{
	uint8_t Byte = 0x00;
	uint32_t timeout;
	for(uint8_t i = 0;i<8;i++)
	{
		
		timeout = 30000;
		while(DHT11_R() == GPIO_PIN_SET && (--timeout));
		if(timeout == 0) return 4;
		
		timeout = 30000;
		while(DHT11_R() == GPIO_PIN_RESET && (--timeout));
		if(timeout == 0) return 1;
		
		timeout = 30000;
		Delay_us(30);
		if(DHT11_R())
		{
			Byte |= (0x80>>i);
			while(DHT11_R() == GPIO_PIN_SET && (--timeout));
			if(timeout == 0) return 2;
		}
	}
	*data = Byte;
	return 0;
}

uint8_t DHT11_Get_Result(float* Temp,float* Humidity)
{
	uint8_t DHT11_Data[5];
	if(DHT11_Start()) 
	{
		return 1;
	}
		for(uint8_t i = 0;i<5;i++)
	{
		if(DHT11_Sead_Byte(&DHT11_Data[i])) 
		{
			return 2;	
		}
		}
	if(DHT11_Data[4] == (uint8_t)(DHT11_Data[0]+DHT11_Data[1]+DHT11_Data[2]+DHT11_Data[3]))
	{
		*Humidity = DHT11_Data[0];
		*Temp = DHT11_Data[2];
	}
	else
	{
		return 3;
	}

	return 0;
}
