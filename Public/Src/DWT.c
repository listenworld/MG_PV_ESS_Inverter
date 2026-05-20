/**
  ******************************************************************************
  * @file    DWT.c
  * @brief   DWT相关函数库
	* @version V1.0
	* @author lilang
	* @create  2025-08-21
	* @update	 2025-08-21
  ******************************************************************************
  * @attention		
  *   v1.0 (2025-08-21)
  *     - 实现基本的任务时间测量函数，可以测试执行一个任务所需要花费的时钟周期。
  *     - 将任务时间测量函数的调用方式改为了函数指针的方式，方便后续使用。
	*			- 单次最长测试时间约为25s。
	*			- 添加了DWT内核定时器的任务时间测量函数,无需HAL库外设配置，只需在初始化时，调用DWT
	*			- 初始化函数即可。
	*		@note DWT_time_test优势：不占用外设资源，测量开销更小。
	*					time_test优势：在不支持DWT的芯片上使用，当同时需要DWT进行其他功能时。
	*
	*
  *   v1.1 (2025-08-29)
	*			-	添加了us，ms,s三种堵塞式延时函数。
	*
	*
  * 创建者: lilang
  * 维护者: lilang
  * 
  * 依赖: 需内核中有DWT
  * 
  * 
  ******************************************************************************
  */
#include "DWT.h"                  

static uint32_t DWT_sys_frequency;      // 存储当前系统主频，用于时间计算

/**
  * @brief  初始化DWT单元
  * @note   此函数启用对DWT内核调试组件的访问权限，是使用DWT周期计数器前的必要步骤
  * @retval 无
  */
void DWT_Init(void) 
{
    // 获取当前系统时钟频率（Hz），用于后续时间计算
    DWT_sys_frequency = HAL_RCC_GetSysClockFreq();
    
    // 启用DWT等内核调试组件的全局访问权限
    // CoreDebug_DEMCR_TRCENA_Msk是跟踪使能位，必须置1才能使用DWT
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	
    // 启动DWT周期计数器
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;	
}

/**
  * @brief  使用DWT周期计数器测量任务执行时间
  * @param  task: 要测量执行时间的函数指针
  * @retval 任务执行时间，单位为微秒(μs)
  * @note   此函数使用ARM Cortex-M内核的DWT周期计数器进行高精度时间测量，
  *         精度达到单个CPU时钟周期，且不占用外设定时器资源
  */
float DWT_time_test(void (*task)(void))
{
    // 清零周期计数器
    DWT->CYCCNT = 0;

    // 执行待测任务
    task();
    
		//获取当前计数器值
    uint32_t DWT_CNT = DWT->CYCCNT;
    
    // 计算并返回执行时间（微秒）
    // 公式：时间(μs) = (周期数 * 10^6) / 系统时钟频率(Hz)
    return (float)(DWT_CNT) * 1000000.0f / (float)DWT_sys_frequency; 	
}

/**
  * @brief  使用DWT实现微秒级延时
  * @param  xus: 延时时长，单位微秒(μs)
  * @retval 无
  * @note   基于DWT周期计数器的精确延时，适用于短时间延时需求
  */
void DWT_Delay_us(uint32_t xus)
{
    // 计算需要等待的时钟周期数
    // 公式：周期数 = (系统频率 / 10^6) * 微秒数 - 1
    uint32_t cycles = DWT_sys_frequency / 1000000 * xus - 1;
    
    // 清零周期计数器
    DWT->CYCCNT = 0;

    // 等待周期计数器达到目标值
    while(DWT->CYCCNT < cycles);
}

/**
  * @brief  使用DWT实现毫秒级延时
  * @param  xms: 延时时长，单位毫秒(ms)
  * @retval 无
  * @note   基于DWT周期计数器的精确延时，适用于中等时间延时需求
  */
void DWT_Delay_ms(uint32_t xms) 
{
    // 计算需要等待的时钟周期数
    // 公式：周期数 = (系统频率 / 10^3) * 毫秒数 - 1
    uint32_t cycles = DWT_sys_frequency / 1000 * xms - 1;
    
    // 清零周期计数器
    DWT->CYCCNT = 0;

    // 等待周期计数器达到目标值
    while(DWT->CYCCNT < cycles);
}

/**
  * @brief  使用DWT实现秒级延时
  * @param  xs: 延时时长，单位秒(s)
  * @retval 无
  * @note   通过循环调用毫秒延时实现秒级延时，适用于长时间延时需求
  */
void DWT_Delay_s(uint32_t xs) 
{
    // 循环调用毫秒延时函数实现秒级延时
    while(xs--) {
        DWT_Delay_ms(1000);  // 1秒 = 1000毫秒
    }
}


uint32_t DWT_Get_Delta_Cnt(void)
{
    static uint32_t pre_cnt = 0;
    uint32_t cur_cnt = DWT->CYCCNT;
    uint32_t delta;
    
    if(pre_cnt == 0)
    {
        pre_cnt = cur_cnt;
        return 0;
    }
    
    // 直接相减，无符号整数的溢出处理是自动的
    delta = cur_cnt - pre_cnt;
    
    pre_cnt = cur_cnt;
    return delta;
}







