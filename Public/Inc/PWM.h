#ifndef _PWM_H_
#define _PWM_H_

#include "main.h"

/*-----------------------------------------------------预编译变量-----------------------------------------------------*/
#define		PWM_TEST_DEBUG						0					// 1: 为开启test1,test2变量，进行调试，0: 关闭
#define 	HRTIM_IMPLEMENTATION   		2   			// 1: 使用函数，2: 使用寄存器





/*-----------------------------------------------------程序运行需编写的宏定义-----------------------------------------------------*/
#define		HRTIM_ARR						34000			//ARR
#define		HRTIM_ARR_HALF			17000			//ARR/2

#define		HRTIM_TIMER_1			HRTIM_TIMERINDEX_TIMER_A			//HRTIM的定时器1
#define		HRTIM_TIMER_2			HRTIM_TIMERINDEX_TIMER_B			//HRTIM的定时器2






#if	(PWM_TEST_DEBUG == 1)
extern float test1,test2;
#endif	


void HRTIM_Bipolar_PWM(int32_t *CCR,uint16_t CCR_MAX,uint16_t CCR_MIN);
void HRTIM_Unipolar_Symmetric_PWM(int32_t *CCR,uint16_t CCR_MAX,uint16_t CCR_MIN);
void HRTIM_Unipolar_Asymmetric_PWM(int32_t *CCR,uint16_t CCR_MAX,uint16_t CCR_MIN);
void HRTIM_Unipolar_DoubleFrequency_PWM(int32_t *CCR,uint16_t CCR_MAX,uint16_t CCR_MIN);

uint16_t Get_HRTIM_Count(uint8_t HRTIM_TIMx);

#endif 

