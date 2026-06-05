#include "tim.h"

void Delay_us(uint32_t us)
{
    __HAL_TIM_SET_COUNTER(&htim3, 0);   //清零计数器
    while(__HAL_TIM_GET_COUNTER(&htim3) < us);  //只轮询，不用启停
}
