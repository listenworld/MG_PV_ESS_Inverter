#ifndef HAL_CAN_H
#define HAL_CAN_H

#include <stdint.h>
#include <stdbool.h>
#include "SCU/Config/Config.h"

#include "BSP/Can/BspCan.h"

#ifdef __cplusplus
extern "C" {
#endif


/* 通配符：注册回调时表示"所有通道"，仅用于注册键，不作为真实通道使用 */
#define HAL_CAN_CH_ENABLE_MASK      0xFF


typedef BspCan_Frame HalCan_Frame;


/* 通道枚举：一次性定义满8路，实际使能由 CAN_CH_ENABLE_MASK 控制 */
typedef enum
{
    HAL_CAN_CH_1 = 0U,
    HAL_CAN_CH_2,
    HAL_CAN_CH_3,
    HAL_CAN_CH_4,
    HAL_CAN_CH_5,
    HAL_CAN_CH_6,
    HAL_CAN_CH_7,
    HAL_CAN_CH_8,
    HAL_CAN_CH_COUNT          /* = 8 */
} HalCan_Channel;

/* 通道状态 */
typedef enum
{
    HAL_CAN_STATE_UNINIT = 0U,
    HAL_CAN_STATE_STOPPED,
    HAL_CAN_STATE_STARTED,
    HAL_CAN_STATE_ERROR_PASSIVE,
    HAL_CAN_STATE_BUS_OFF
} HalCan_State;




/**
 * @brief 初始化通道（过滤未使能通道）
 * @note 仅主循环调用；对 CAN_CH_ENABLE_MASK 未置位的通道返回 false
 */
bool HalCan_Init(HalCan_Channel channel);

/**
 * @brief 启动通道
 */
bool HalCan_Start(HalCan_Channel channel);

/**
 * @brief 发送一帧
 * @return true 已提交底层发送缓存，不代表总线发送完成
 * @note 禁止在ISR调用
 */
bool HalCan_Send(HalCan_Channel channel, const HalCan_Frame *frame);

/**
 * @brief 从软件接收队列取一帧
 * @note 仅主循环调用；Comm 是主要使用者
 */
bool HalCan_Receive(HalCan_Channel channel, HalCan_Frame *frame);

/**
 * @brief 读取通道状态
 */
HalCan_State HalCan_GetState(HalCan_Channel channel);

/**
 * @brief 读取TEC/REC
 */
void HalCan_GetErrorCounter(HalCan_Channel channel, uint8_t *tec, uint8_t *rec);

#ifdef __cplusplus
}
#endif

#endif /* HAL_CAN_H */
