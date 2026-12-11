/**********************************************************************************************************************
 * \file bsp_stm.c
 * \brief STM BSP 层：系统时间基准，只读访问，不复位计数器。
 *********************************************************************************************************************/
#include "BspStm.h"

#include "IfxStm.h"

/*********************************************************************************************************************/
/*------------------------------------------------------全局变量------------------------------------------------------*/
/*********************************************************************************************************************/
static uint32 s_ticksPerMs = 1u;
static uint32 s_ticksPerUs = 1u;

/*********************************************************************************************************************/
/*------------------------------------------------------函数实现------------------------------------------------------*/
/*********************************************************************************************************************/
void BspStm_Init(void)
{
    /* STM 已由启动代码使能；这里只缓存频率换算系数，不复位计数器 */
    sint32 ticksPerMs = IfxStm_getTicksFromMilliseconds(&MODULE_STM0, 1u);
    sint32 ticksPerUs = IfxStm_getTicksFromMicroseconds(&MODULE_STM0, 1u);

    s_ticksPerMs = (ticksPerMs > 0) ? (uint32)ticksPerMs : 1u;
    s_ticksPerUs = (ticksPerUs > 0) ? (uint32)ticksPerUs : 1u;
}

uint64 BspStm_GetTicks(void)
{
    /* IfxStm_now 内部已关中断并屏蔽符号位，直接复用，避免高低字撕裂 */
    return (uint64)IfxStm_now();
}

uint32 BspStm_GetTicksPerMs(void)
{
    return s_ticksPerMs;
}

uint32 BspStm_GetTicksPerUs(void)
{
    return s_ticksPerUs;
}

float32 BspStm_GetFrequencyHz(void)
{
    return IfxStm_getFrequency(&MODULE_STM0);
}

void BspStm_DelayTicks(uint64 ticks)
{
    /* IfxStm_wait 内部用 IfxStm_now 计算截止时间，参数是“超时时长” */
    IfxStm_wait((sint64)ticks);
}
