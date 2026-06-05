#include "main.h"
#include "delay.h"
#include "cmsis_os.h" 
/*主机通过拉高拉低DQ电平 实现通信协议里面的主机动作->拉高电平 交出控制权 拉低电平->给予从机前置命令*/
void DQ_W(uint8_t Value)
{
	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,(GPIO_PinState)Value);
}

uint8_t DQ_R(void)
{
	return HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_4);
}

void DS18B20_Init(void)
{
	DQ_W(1);
}

uint8_t DS18B20_Start(void)
{
	uint8_t ack = 1;
	DQ_W(0);//主机拉低总线
	Delay_us(480);//此时如果有从机接在通信线上时会意识到主机想要进行通信
	
	DQ_W(1);//主机拉高总线 松手 让出控制权
	Delay_us(60);//监听从机 如果有从机 从机会拉低通信线
	ack = DQ_R();
	Delay_us(420);
	return ack;
}

void Send_Byte(uint8_t Byte)
{
	for(uint8_t i = 0;i<8;i++)
	{
		if(Byte & (0x01<<i))
		{
			DQ_W(0);
			Delay_us(2);
			DQ_W(1);
			Delay_us(58);
		}
		else
		{
			DQ_W(0);
			Delay_us(60);
			DQ_W(1);
			Delay_us(2);
		}
	}
}

uint8_t Receive_Byte(void)
{
	uint8_t Byte = 0x00;
	for(uint8_t i = 0;i<8;i++)
	{
		DQ_W(0);
		Delay_us(2);
		DQ_W(1);
		Delay_us(8);
		if(DQ_R() == 1)
		{
			Byte |= (0x01 <<i);
		}
		Delay_us(50);
	}
	return Byte;
}

float DS18B20_Gettemp(void)
{
	
	uint8_t ack;
	uint8_t HT;
	uint8_t LT;
	uint16_t temp;

	DS18B20_Init();
	DS18B20_Start();
	Send_Byte(0xCC);
	
	Send_Byte(0x44);
	HAL_Delay(750);
	
	DS18B20_Start();
	
	Send_Byte(0xCC);
	Send_Byte(0xBE);
	LT = Receive_Byte();
	HT  = Receive_Byte();
	
	temp = (HT<<8) | LT;
	
	return temp / 16.0f;
}
