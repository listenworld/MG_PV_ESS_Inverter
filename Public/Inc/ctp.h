#ifndef __CTP_H
#define __CTP_H

#include "stm32g4xx_hal.h"               // Device header

// --- 触摸芯片控制引脚 (复位与中断) ---
#define FT_RST(n)       HAL_GPIO_WritePin(GPIOA, GPIO_PIN_12, (n ? GPIO_PIN_SET : GPIO_PIN_RESET))
#define FT_INT          HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_11)

// --- 硬件 I2C 句柄声明 ---
extern I2C_HandleTypeDef hi2c4; // 引用 CubeMX 生成的 I2C4 句柄

// --- FT6336 设备地址与寄存器 ---
// FT6336U 7位地址为 0x38，HAL库要求左移1位，即 0x70
#define FT_DEV_ADDR             0x70    

#define FT_REG_NUM_FINGER       0x02    // 触摸状态寄存器
#define FT_TP1_REG              0x03    // 第一个触摸点数据地址

// --- 函数声明 ---
uint8_t FT6336_WR_Reg(uint16_t reg, uint8_t *buf, uint8_t len);
uint8_t FT6336_RD_Reg(uint16_t reg, uint8_t *buf, uint8_t len);
void FT6336_Init(void);
uint8_t FT6336_Scan(uint8_t mode);

#endif

