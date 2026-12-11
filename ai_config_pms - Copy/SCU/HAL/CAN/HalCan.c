#include "HalCan.h"

#include <string.h>

/* 每通道状态缓存，初值 HAL_CAN_STATE_UNINIT(=0) */
static HalCan_State s_halCanState[HAL_CAN_CH_COUNT];

static bool HalCan_IsChannelEnabled(HalCan_Channel channel)
{
    if((uint8_t)channel >= (uint8_t)HAL_CAN_CH_COUNT)
    {
        return false;
    }
    return ((HAL_CAN_CH_ENABLE_MASK & (1UL << (uint8_t)channel)) != 0UL);
}

static HalCan_State HalCan_ConvertBspState(BspCan_State bspState)
{
    switch(bspState)
    {
        case BSP_CAN_STATE_UNINIT:        return HAL_CAN_STATE_UNINIT;
        case BSP_CAN_STATE_STOPPED:       return HAL_CAN_STATE_STOPPED;
        case BSP_CAN_STATE_STARTED:       return HAL_CAN_STATE_STARTED;
        case BSP_CAN_STATE_ERROR_PASSIVE: return HAL_CAN_STATE_ERROR_PASSIVE;
        case BSP_CAN_STATE_BUS_OFF:       return HAL_CAN_STATE_BUS_OFF;
        default:                          return HAL_CAN_STATE_UNINIT;
    }
}

bool HalCan_Init(HalCan_Channel channel)
{
    if(false == HalCan_IsChannelEnabled(channel))
    {
        return false;
    }
    if(false == BspCan_Init((uint8_t)channel))
    {
        return false;
    }
    s_halCanState[channel] = HAL_CAN_STATE_STOPPED;
    return true;
}

bool HalCan_Start(HalCan_Channel channel)
{
    if(false == HalCan_IsChannelEnabled(channel))
    {
        return false;
    }
    if(false == BspCan_Start((uint8_t)channel))
    {
        return false;
    }
    s_halCanState[channel] = HAL_CAN_STATE_STARTED;
    return true;
}

bool HalCan_Send(HalCan_Channel channel, const HalCan_Frame *frame)
{
    if((NULL == frame) || (false == HalCan_IsChannelEnabled(channel)))
    {
        return false;
    }
    if(frame->len > 64U)
    {
        return false;
    }
    return BspCan_Write((uint8_t)channel, frame);
}

bool HalCan_Receive(HalCan_Channel channel, HalCan_Frame *frame)
{
    if((NULL == frame) || (false == HalCan_IsChannelEnabled(channel)))
    {
        return false;
    }
    return BspCan_Read((uint8_t)channel, frame);
}

HalCan_State HalCan_GetState(HalCan_Channel channel)
{
    if(false == HalCan_IsChannelEnabled(channel))
    {
        return HAL_CAN_STATE_UNINIT;
    }
    s_halCanState[channel] = HalCan_ConvertBspState(BspCan_GetState((uint8_t)channel));
    return s_halCanState[channel];
}

void HalCan_GetErrorCounter(HalCan_Channel channel, uint8_t *tec, uint8_t *rec)
{
    if((NULL == tec) || (NULL == rec))
    {
        return;
    }
    *tec = 0U;
    *rec = 0U;
    if(false == HalCan_IsChannelEnabled(channel))
    {
        return;
    }
    BspCan_GetErrorCounter((uint8_t)channel, tec, rec);
}
