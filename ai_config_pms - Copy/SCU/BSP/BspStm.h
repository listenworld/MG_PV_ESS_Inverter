/**********************************************************************************************************************
 * \file bsp_stm.h
 * \brief STM BSP 层：系统时间基准（只读，不复位计数器）。
 *********************************************************************************************************************/
#ifndef BSP_STM_H
#define BSP_STM_H

#include "Ifx_Types.h"

/* 初始化：缓存频率换算系数，不复位 STM */
void BspStm_Init(void);

/* 原始计数（64 位，只读） */
uint64 BspStm_GetTicks(void);

/* 每毫秒/每微秒对应的 tick 数 */
uint32 BspStm_GetTicksPerMs(void);
uint32 BspStm_GetTicksPerUs(void);

/* STM 频率（Hz） */
float32 BspStm_GetFrequencyHz(void);

/* 忙等指定 tick 数（仅初始化/极短时序使用） */
void BspStm_DelayTicks(uint64 ticks);

#endif /* BSP_STM_H */
