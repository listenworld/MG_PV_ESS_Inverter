/*
 * PWM.c
 *
 *  Created on: June 10, 2025
 *      Author: lilang
 */

/**
  * @file    pwm.c
  * @brief   HRTIM高级PWM模块使用说明
  * @version V1.1
  * @date    2025-07-26
  *
  * @note    功能特性：
  *          - 支持四种SPWM调制模式：
  *              1. 双极性调制 (Bipolar)
  *              2. 单极性对称调制 (Unipolar Symmetric)
  *              3. 单极性不对称调制 (Unipolar Asymmetric)
  *              4. 单极倍频调制 (Unipolar Double Frequency)
  *
  * @section API说明
  * | 函数名称                               | 功能说明                         | 调用频率            |
  * |----------------------------------------|----------------------------------|---------------------|
  * | HRTIM_Bipolar_PWM()                    | 双极性SPWM调制                   | 每个PWM周期调用     |
  * | HRTIM_Unipolar_Symmetric_PWM()         | 单极性对称SPWM调制               | 每个PWM周期调用     |
  * | HRTIM_Unipolar_Asymmetric_PWM()        | 单极性不对称SPWM调制             | 每个PWM周期调用     |
  * | HRTIM_Unipolar_DoubleFrequency_PWM()   | 单极倍频SPWM调制                 | 每个PWM周期调用     |
	*
  */
/***********************************
	本文件仅适配HAL库版本
***********************************/
#include "stm32g4xx.h"                  // Device header
#include "PWM.h"

#if	(PWM_TEST_DEBUG == 1)
float test1=0,test2=0;
#endif	



/**
 * @brief 实现SPWM双极性调制
 * 
 * @param CCR 指向占空比值指针 (范围: CCR_MIN ~ CCR_MAX, ARR/2为0电平)
 * @param CCR_MAX 最大比较值 (对应最大占空比)
 * @param CCR_MIN 最小比较值 (对应最小占空比)
 * 
 * @note : TA1对应栅极驱动上管，TB2对应栅极驱动下管
 *       
 *       
 *       
 */
 void HRTIM_Bipolar_PWM(int32_t *CCR,uint16_t CCR_MAX,uint16_t CCR_MIN)
{
	if(*CCR>CCR_MAX) *CCR = CCR_MAX;
	if(*CCR<CCR_MIN) *CCR = CCR_MIN;

#if	(PWM_TEST_DEBUG == 1)
	test1 = *CCR;
	
#endif

#if (HRTIM_IMPLEMENTATION == 1)
	__HAL_HRTIM_SETCOMPARE(&hhrtim1, HRTIM_TIMER_1, HRTIM_COMPAREUNIT_1, (uint16_t)*CCR);
	__HAL_HRTIM_SETCOMPARE(&hhrtim1, HRTIM_TIMER_2, HRTIM_COMPAREUNIT_1, (uint16_t)*CCR);	
#elif (HRTIM_IMPLEMENTATION == 2)
	HRTIM1->sTimerxRegs[HRTIM_TIMER_1].CMP1xR = (uint16_t)*CCR;
	HRTIM1->sTimerxRegs[HRTIM_TIMER_2].CMP1xR = (uint16_t)*CCR;
	
#endif
}

/**
 * @brief 实现SPWM单极性对称调制
 * 
 * @param CCR 指向占空比值指针 (范围: CCR_MIN ~ CCR_MAX, ARR/2为0电平)
 * @param CCR_MAX 最大比较值  (对应最大占空比)
 * @param CCR_MIN 最小比较值  (对应最小占空比)
 * 
 * @note :TA1对应栅极驱动上管，TB2对应栅极驱动下管
 *       
 *       
 *       
 */
void HRTIM_Unipolar_Symmetric_PWM(int32_t *CCR,uint16_t CCR_MAX,uint16_t CCR_MIN)
{
	//*CCR以ARR/2为中点
	if(*CCR>CCR_MAX) *CCR = CCR_MAX;
	if(*CCR<CCR_MIN) *CCR = CCR_MIN;

	//CCR_temp以ARR为中点
	uint32_t CCR_temp = *CCR * 2;
	uint16_t CCR_1 = (CCR_temp >= HRTIM_ARR) ? HRTIM_ARR + 1 : CCR_temp;
	uint16_t CCR_2 = (CCR_temp <= HRTIM_ARR) ? 0 : CCR_temp - HRTIM_ARR;
	
#if	(PWM_TEST_DEBUG == 1)

	test1 = CCR_1;
	test2 = CCR_2;
#endif	
		

#if (HRTIM_IMPLEMENTATION == 1)
	__HAL_HRTIM_SETCOMPARE(&hhrtim1, HRTIM_TIMER_1, HRTIM_COMPAREUNIT_1, CCR_1);
	__HAL_HRTIM_SETCOMPARE(&hhrtim1, HRTIM_TIMER_2, HRTIM_COMPAREUNIT_1, CCR_2);	
#elif (HRTIM_IMPLEMENTATION == 2)
	HRTIM1->sTimerxRegs[HRTIM_TIMER_1].CMP1xR = CCR_1;
	HRTIM1->sTimerxRegs[HRTIM_TIMER_2].CMP1xR = CCR_2;
	
#endif

}

/**
 * @brief 实现SPWM单极性不对称调制
 * 
 * @param CCR 指向占空比值指针 (范围: CCR_MIN ~ CCR_MAX, ARR/2为0电平)
 * @param CCR_MAX 最大比较值  (对应最大占空比)
 * @param CCR_MIN 最小比较值  (对应最小占空比)
 * 
 * @note :TA1对应栅极驱动上管，TB2对应栅极驱动下管
 *       
 *       
 */
void HRTIM_Unipolar_Asymmetric_PWM(int32_t *CCR,uint16_t CCR_MAX,uint16_t CCR_MIN)
{
	//*CCR以ARR/2为中点
	if(*CCR>CCR_MAX) *CCR = CCR_MAX;
	if(*CCR<CCR_MIN) *CCR = CCR_MIN;

	//CCR_temp以ARR为中点
	uint32_t CCR_temp = *CCR * 2;
	uint16_t CCR_1,CCR_2;
	
	if(CCR_temp >= HRTIM_ARR)
	{
		CCR_1 = CCR_temp - HRTIM_ARR;
		CCR_2 = HRTIM_ARR + 1;
	}
	else
	{
		CCR_1 =  CCR_temp;
		CCR_2 = 0;		
		
	}
	
#if	(PWM_TEST_DEBUG == 1)
	test1 = CCR_1;
	test2 = CCR_2;
#endif	
	
	
#if (HRTIM_IMPLEMENTATION == 1)
	__HAL_HRTIM_SETCOMPARE(&hhrtim1, HRTIM_TIMER_1, HRTIM_COMPAREUNIT_1, CCR_1);
	__HAL_HRTIM_SETCOMPARE(&hhrtim1, HRTIM_TIMER_2, HRTIM_COMPAREUNIT_1, CCR_2);	
#elif (HRTIM_IMPLEMENTATION == 2)
	HRTIM1->sTimerxRegs[HRTIM_TIMER_1].CMP1xR = CCR_1;
	HRTIM1->sTimerxRegs[HRTIM_TIMER_2].CMP1xR = CCR_2;
	
#endif
	
}

/**
 * @brief 实现SPWM单极倍频调制
 * 
 * @param CCR 指向占空比值指针 (范围: CCR_MIN ~ CCR_MAX, ARR/2为0电平)
 * @param CCR_MAX 最大比较值  (对应最大占空比)
 * @param CCR_MIN 最小比较值  (对应最小占空比)
 * 
 * @note :TA1对应栅极驱动上管，TB2对应栅极驱动上管
 *       
 *       
 */
void HRTIM_Unipolar_DoubleFrequency_PWM(int32_t *CCR,uint16_t CCR_MAX,uint16_t CCR_MIN)
{
	//*CCR以ARR/2为中点
	if(*CCR>CCR_MAX) *CCR = CCR_MAX;
	if(*CCR<CCR_MIN) *CCR = CCR_MIN;


	uint16_t CCR_1 = HRTIM_ARR - *CCR;
	
#if	(PWM_TEST_DEBUG == 1)
	test1 = *CCR;
	test2 = CCR_1;	
#endif	
		
	
#if (HRTIM_IMPLEMENTATION == 1)
	__HAL_HRTIM_SETCOMPARE(&hhrtim1, HRTIM_TIMER_1, HRTIM_COMPAREUNIT_1, CCR_1);
	__HAL_HRTIM_SETCOMPARE(&hhrtim1, HRTIM_TIMER_2, HRTIM_COMPAREUNIT_1, (uint16_t)*CCR);	
#elif (HRTIM_IMPLEMENTATION == 2)
	HRTIM1->sTimerxRegs[HRTIM_TIMER_1].CMP1xR = CCR_1;
	HRTIM1->sTimerxRegs[HRTIM_TIMER_2].CMP1xR = (uint16_t)*CCR;
	
#endif
}

/**
  * @brief  获取指定HRTIM定时器的当前计数值
  * @param  HRTIM_TIMx: 定时器索引，用于选择具体的HRTIM定时器通道
  *         该参数可以是以下值之一：
  *         - HRTIM_TIMERINDEX_TIMER_A
  *         - HRTIM_TIMERINDEX_TIMER_B  
  *         - HRTIM_TIMERINDEX_TIMER_C
  *         - HRTIM_TIMERINDEX_TIMER_D
  *         - HRTIM_TIMERINDEX_TIMER_E
  *         - HRTIM_TIMERINDEX_TIMER_F
  * @retval 当前计数值（16位无符号整数）
  */ 
uint16_t Get_HRTIM_Count(uint8_t HRTIM_TIMx)
{
    // 从指定HRTIM定时器的CNTxR寄存器中读取当前计数值
    // HRTIM1 是HRTIM外设的基地址
    uint16_t currentCount = HRTIM1->sTimerxRegs[HRTIM_TIMx].CNTxR;
    return currentCount;
}

/**
	* @brief  开启指定 HRTIM 定时器的计数器
  * 
  * @param  Start_id : 要开启的计数器标识符，使用以下宏定义：
  *         @arg HRTIM_MCR_MCEN   定时器master的计数器
  *         @arg HRTIM_MCR_TACEN  定时器A的计数器
  *         @arg HRTIM_MCR_TBCEN  定时器B的计数器
  *         @arg HRTIM_MCR_TCCEN  定时器C的计数器
  *         @arg HRTIM_MCR_TDCEN  定时器D的计数器
  *         @arg HRTIM_MCR_TECEN  定时器E的计数器
  *         @arg HRTIM_MCR_TFCEN  定时器F的计数器
  * 
  * @note  - 置位后立即触发计数器复位
  *        - 复位完成后硬件自动清除标志位
  *        - 复位操作不影响定时器配置和预装载值
  * 
  * @warning 使用此函数前必须开启对应的定时器！
	*
  * @example 
  *   // 开启定时器A和C的计数器
  *   HRTIM_ResetTimerCounter(HRTIM_MCR_TACEN | HRTIM_MCR_TCCEN);
  */
void HRTIM_StartTimerCounter(uint32_t Start_id)
{
		HRTIM1->sMasterRegs.MCR |= Start_id;
}

/**
	* @brief  复位指定 HRTIM 定时器的计数器
  * 
  * @param  Reset_id : 要复位的计数器标识符，使用以下宏定义：
  *         @arg HRTIM_CR2_MRST   定时器master的计数器
  *         @arg HRTIM_CR2_TARST  定时器A的计数器
  *         @arg HRTIM_CR2_TBRST  定时器B的计数器
  *         @arg HRTIM_CR2_TCRST  定时器C的计数器
  *         @arg HRTIM_CR2_TDRST  定时器D的计数器
  *         @arg HRTIM_CR2_TERST  定时器E的计数器
  *         @arg HRTIM_CR2_TFRST  定时器F的计数器
  * 
  * @note  - 在开启对应的定时器后，此函数才能正常使用
	*  			 - 置位后立即触发计数器复位
  *        - 复位完成后硬件自动清除标志位
  *        - 复位操作不影响定时器配置和预装载值
 	*
  * @example 
  *   // 复位定时器C和D的计数器
  *   HRTIM_ResetTimerCounter(HRTIM_CR2_TCRST | HRTIM_CR2_TDRST);
  */
void HRTIM_ResetTimerCounter(uint32_t Reset_id)
{
		HRTIM1->sCommonRegs.CR2 |= Reset_id;
}



