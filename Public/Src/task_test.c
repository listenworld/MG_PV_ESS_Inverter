#include "main.h"                  // Device header
#include "Cordic_p.h"
#include <math.h>
#include "PLL.h"
#include "arm_math.h"
#include "Sample.h"

uint32_t time_count;		//任务时间计数器


uint32_t time_test(void (*task)(void))
{
	TIM7->CNT=0; 
	TIM7->CR1|=0x01;
	//任务区

	task();
	
	//---------------------------------------
	return TIM7->CNT ; 
}
