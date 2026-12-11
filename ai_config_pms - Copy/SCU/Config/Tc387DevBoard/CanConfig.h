/**********************************************************************************************************************
 * \file bsp_can_cfg.h
 * \brief CAN 中断的 CPU / 优先级 / 中断线配置。
 *
 * 迁移某个通道到其他 CPU 时，只改这里的宏；ISR 向量、SRC TOS、配置表会保持一致。
 *********************************************************************************************************************/
#ifndef BSP_CAN_CFG_H
#define BSP_CAN_CFG_H

#include "SCU/Config/Config.h"

/* 通道 0~7：CPU0，优先级 20~27，中断线 0~3 循环 */
#define BSP_CAN_0_CPU      0
#define BSP_CAN_0_PRIO     20
#define BSP_CAN_0_LINE     0

#define BSP_CAN_1_CPU      0
#define BSP_CAN_1_PRIO     21
#define BSP_CAN_1_LINE     1

#define BSP_CAN_2_CPU      0
#define BSP_CAN_2_PRIO     22
#define BSP_CAN_2_LINE     2

#define BSP_CAN_3_CPU      0
#define BSP_CAN_3_PRIO     23
#define BSP_CAN_3_LINE     3

#define BSP_CAN_4_CPU      0
#define BSP_CAN_4_PRIO     24
#define BSP_CAN_4_LINE     0

#define BSP_CAN_5_CPU      0
#define BSP_CAN_5_PRIO     25
#define BSP_CAN_5_LINE     1

#define BSP_CAN_6_CPU      0
#define BSP_CAN_6_PRIO     26
#define BSP_CAN_6_LINE     0

#define BSP_CAN_7_CPU      0
#define BSP_CAN_7_PRIO     27
#define BSP_CAN_7_LINE     1

#endif /* BSP_CAN_CFG_H */
