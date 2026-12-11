/**********************************************************************************************************************
 * \file hal_stm.c
 * \brief STM HAL 层：把 BSP 的 tick 换算成毫秒/微秒，并提供有限延时。
 *********************************************************************************************************************/
#include "HalStm.h"


/*********************************************************************************************************************/
/*------------------------------------------------------函数实现------------------------------------------------------*/
/*********************************************************************************************************************/
void HalStm_Init(void)
{
    BspStm_Init();
}

uint32 HalStm_GetMs(void)
{
    uint32 ticksPerMs = BspStm_GetTicksPerMs();

    if (ticksPerMs == 0u)
    {
        return 0u;
    }

    return (uint32)(BspStm_GetTicks() / ticksPerMs);
}

uint64 HalStm_GetUs(void)
{
    uint32 ticksPerUs = BspStm_GetTicksPerUs();

    if (ticksPerUs == 0u)
    {
        return 0u;
    }

    return BspStm_GetTicks() / ticksPerUs;
}

void HalStm_DelayMs(uint32 ms)
{
    BspStm_DelayTicks((uint64)ms * BspStm_GetTicksPerMs());
}

void HalStm_DelayUs(uint32 us)
{
    BspStm_DelayTicks((uint64)us * BspStm_GetTicksPerUs());
}
