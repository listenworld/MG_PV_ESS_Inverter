/**********************************************************************************************************************
 * \file hal_stm.h
 * \brief STM HAL 层：统一的时间接口（毫秒/微秒/延时）。
 *********************************************************************************************************************/
#ifndef HAL_STM_H
#define HAL_STM_H

#include "Ifx_Types.h"

#include "BSP/BspStm.h"

/* 初始化时间基准，不复位 STM */
void HalStm_Init(void);

/* 上电以来的毫秒数 */
uint32 HalStm_GetMs(void);

/* 上电以来的微秒数 */
uint64 HalStm_GetUs(void);

/* 忙等延时：仅初始化/极短硬件时序使用，不要放在主循环里 */
void HalStm_DelayMs(uint32 ms);
void HalStm_DelayUs(uint32 us);

#endif /* HAL_STM_H */
