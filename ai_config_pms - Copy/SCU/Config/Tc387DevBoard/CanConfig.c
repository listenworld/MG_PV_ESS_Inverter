/**********************************************************************************************************************
 * \file bsp_can_cfg.c
 * \brief CAN BSP 参考配置：8 路，当前 0~3 使用 CAN0 节点 0~3；4~7 为 CAN1/CAN2 预留。
 *********************************************************************************************************************/
#include "BspCan.h"

/* 通道 0：三个滤波器分别进 FIFO0/FIFO1/RxBuffer */
static const BspCan_Filter s_canFilters0[] =
{
    { 0x100u, 0x7FFu, FALSE, BSP_CAN_FILTER_TO_FIFO0,    0u },
    { 0x200u, 0x7FFu, FALSE, BSP_CAN_FILTER_TO_FIFO1,    0u },
    { 0x300u, 0x000u, FALSE, BSP_CAN_FILTER_TO_RXBUFFER, 0u }
};

/* 通道 1~3：单个滤波器进 FIFO0 */
static const BspCan_Filter s_canFilters1[] =
{
    { 0x123u, 0x7FFu, FALSE, BSP_CAN_FILTER_TO_FIFO0, 0u }
};

static const BspCan_Filter s_canFilters2[] =
{
    { 0x123u, 0x7FFu, FALSE, BSP_CAN_FILTER_TO_FIFO0, 0u }
};

static const BspCan_Filter s_canFilters3[] =
{
    { 0x123u, 0x7FFu, FALSE, BSP_CAN_FILTER_TO_FIFO0, 0u }
};

const BspCan_Config g_canCfg[BSP_CAN_CHANNEL_COUNT] =
{
    /* 通道 1：CAN0 节点 0，U5 */
    [BSP_CAN_CH_1] =
    {
        .hw =
        {
            .module       = &MODULE_CAN0,
            .nodeId       = 0u,
            .txPin        = &IfxCan_TXD00_P20_8_OUT,
            .rxPin        = &IfxCan_RXD00B_P20_7_IN,
            .txOutputMode = IfxPort_OutputMode_pushPull,
            .padDriver    = IfxPort_PadDriver_cmosAutomotiveSpeed1,
            .frameType    = BSP_CAN_ROLE_TXRX,
            .frameMode    = BSP_CAN_FRAME_FD_BRS,
            .loopback     = FALSE
        },
        .timing =
        {
            .baudrate        = 500000u,
            .fastBaudrate    = 4000000u,
            .samplePoint     = 8000u,
            .fastSamplePoint = 8000u,
            .sjw             = 3u,
            .fastSjw         = 3u
        },
        .ram =
        {
            .ramOffset     = 0x0000u,
            .ramSize       = 0x2000u,
            .rxFifo0Size   = 32u,
            .rxFifo1Size   = 32u,
            .rxBufferCount = 8u,
            .txQueueSize   = 16u,
            .txEventSize   = 0u
        },
        .queue =
        {
            .rxQueueSize = 64u,
            .txQueueSize = 16u
        },
        .irq =
        {
            .cpu      = BSP_CAN_0_CPU,
            .priority = BSP_CAN_0_PRIO,
            .line     = BSP_CAN_0_LINE
        }
    },

    /* 通道 2：CAN0 节点 1，U6 */
    [BSP_CAN_CH_2] =
    {
        .hw =
        {
            .module       = &MODULE_CAN0,
            .nodeId       = 1u,
            .txPin        = &IfxCan_TXD01_P15_2_OUT,
            .rxPin        = &IfxCan_RXD01A_P15_3_IN,
            .txOutputMode = IfxPort_OutputMode_pushPull,
            .padDriver    = IfxPort_PadDriver_cmosAutomotiveSpeed1,
            .frameType    = BSP_CAN_ROLE_TXRX,
            .frameMode    = BSP_CAN_FRAME_FD_BRS,
            .loopback     = FALSE
        },
        .timing =
        {
            .baudrate        = 500000u,
            .fastBaudrate    = 4000000u,
            .samplePoint     = 8000u,
            .fastSamplePoint = 8000u,
            .sjw             = 3u,
            .fastSjw         = 3u
        },
        .ram =
        {
            .ramOffset     = 0x2000u,
            .ramSize       = 0x2000u,
            .rxFifo0Size   = 32u,
            .rxFifo1Size   = 32u,
            .rxBufferCount = 8u,
            .txQueueSize   = 8u,
            .txEventSize   = 0u
        },
        .queue =
        {
            .rxQueueSize = 64u,
            .txQueueSize = 8u
        },
        .irq =
        {
            .cpu      = BSP_CAN_1_CPU,
            .priority = BSP_CAN_1_PRIO,
            .line     = BSP_CAN_1_LINE
        }
    },

    /* 通道 3：CAN0 节点 2，U8 */
    [BSP_CAN_CH_3] =
    {
        .hw =
        {
            .module       = &MODULE_CAN0,
            .nodeId       = 2u,
            .txPin        = &IfxCan_TXD02_P10_3_OUT,
            .rxPin        = &IfxCan_RXD02E_P10_2_IN,
            .txOutputMode = IfxPort_OutputMode_pushPull,
            .padDriver    = IfxPort_PadDriver_cmosAutomotiveSpeed1,
            .frameType    = BSP_CAN_ROLE_TXRX,
            .frameMode    = BSP_CAN_FRAME_FD_BRS,
            .loopback     = FALSE
        },
        .timing =
        {
            .baudrate        = 500000u,
            .fastBaudrate    = 4000000u,
            .samplePoint     = 8000u,
            .fastSamplePoint = 8000u,
            .sjw             = 3u,
            .fastSjw         = 3u
        },
        .ram =
        {
            .ramOffset     = 0x4000u,
            .ramSize       = 0x2000u,
            .rxFifo0Size   = 32u,
            .rxFifo1Size   = 32u,
            .rxBufferCount = 8u,
            .txQueueSize   = 8u,
            .txEventSize   = 0u
        },
        .queue =
        {
            .rxQueueSize = 64u,
            .txQueueSize = 8u
        },
        .irq =
        {
            .cpu      = BSP_CAN_2_CPU,
            .priority = BSP_CAN_2_PRIO,
            .line     = BSP_CAN_2_LINE
        }
    },

    /* 通道 4：CAN0 节点 3，U9 */
    [BSP_CAN_CH_4] =
    {
        .hw =
        {
            .module       = &MODULE_CAN0,
            .nodeId       = 3u,
            .txPin        = &IfxCan_TXD03_P20_3_OUT,
            .rxPin        = &IfxCan_RXD03C_P20_0_IN,
            .txOutputMode = IfxPort_OutputMode_pushPull,
            .padDriver    = IfxPort_PadDriver_cmosAutomotiveSpeed1,
            .frameType    = BSP_CAN_ROLE_TXRX,
            .frameMode    = BSP_CAN_FRAME_FD_BRS,
            .loopback     = FALSE
        },
        .timing =
        {
            .baudrate        = 500000u,
            .fastBaudrate    = 4000000u,
            .samplePoint     = 8000u,
            .fastSamplePoint = 8000u,
            .sjw             = 3u,
            .fastSjw         = 3u
        },
        .ram =
        {
            .ramOffset     = 0x6000u,
            .ramSize       = 0x2000u,
            .rxFifo0Size   = 32u,
            .rxFifo1Size   = 32u,
            .rxBufferCount = 8u,
            .txQueueSize   = 30u,
            .txEventSize   = 0u
        },
        .queue =
        {
            .rxQueueSize = 64u,
            .txQueueSize = 30u
        },
        .irq =
        {
            .cpu      = BSP_CAN_3_CPU,
            .priority = BSP_CAN_3_PRIO,
            .line     = BSP_CAN_3_LINE
        }
    },

    /* 通道 5：CAN1 节点 0，引脚待板级确认（当前 NULL，Init 会返回 false） */
    [BSP_CAN_CH_5] =
    {
        .hw =
        {
            .module       = &MODULE_CAN1,
            .nodeId       = 0u,
            .txPin        = NULL_PTR,
            .rxPin        = NULL_PTR,
            .txOutputMode = IfxPort_OutputMode_pushPull,
            .padDriver    = IfxPort_PadDriver_cmosAutomotiveSpeed1,
            .frameType    = BSP_CAN_ROLE_TXRX,
            .frameMode    = BSP_CAN_FRAME_FD_BRS,
            .loopback     = FALSE
        },
        .timing = { 500000u, 4000000u, 8000u, 8000u, 3u, 3u },
        .ram    = { 0x0000u, 0x2000u, 32u, 32u, 8u, 8u, 0u },
        .queue  = { 64u, 8u },
        .irq    = { BSP_CAN_4_CPU, BSP_CAN_4_PRIO, BSP_CAN_4_LINE }
    },

    /* 通道 6：CAN1 节点 1，引脚待板级确认 */
    [BSP_CAN_CH_6] =
    {
        .hw =
        {
            .module       = &MODULE_CAN1,
            .nodeId       = 1u,
            .txPin        = NULL_PTR,
            .rxPin        = NULL_PTR,
            .txOutputMode = IfxPort_OutputMode_pushPull,
            .padDriver    = IfxPort_PadDriver_cmosAutomotiveSpeed1,
            .frameType    = BSP_CAN_ROLE_TXRX,
            .frameMode    = BSP_CAN_FRAME_FD_BRS,
            .loopback     = FALSE
        },
        .timing = { 500000u, 4000000u, 8000u, 8000u, 3u, 3u },
        .ram    = { 0x2000u, 0x2000u, 32u, 32u, 8u, 8u, 0u },
        .queue  = { 64u, 8u },
        .irq    = { BSP_CAN_5_CPU, BSP_CAN_5_PRIO, BSP_CAN_5_LINE }
    },

    /* 通道 7：CAN2 节点 0，引脚待板级确认 */
    [BSP_CAN_CH_7] =
    {
        .hw =
        {
            .module       = &MODULE_CAN2,
            .nodeId       = 0u,
            .txPin        = NULL_PTR,
            .rxPin        = NULL_PTR,
            .txOutputMode = IfxPort_OutputMode_pushPull,
            .padDriver    = IfxPort_PadDriver_cmosAutomotiveSpeed1,
            .frameType    = BSP_CAN_ROLE_TXRX,
            .frameMode    = BSP_CAN_FRAME_FD_BRS,
            .loopback     = FALSE
        },
        .timing = { 500000u, 4000000u, 8000u, 8000u, 3u, 3u },
        .ram    = { 0x0000u, 0x2000u, 32u, 32u, 8u, 8u, 0u },
        .queue  = { 64u, 8u },
        .irq    = { BSP_CAN_6_CPU, BSP_CAN_6_PRIO, BSP_CAN_6_LINE }
    },

    /* 通道 8：CAN2 节点 1，引脚待板级确认 */
    [BSP_CAN_CH_8] =
    {
        .hw =
        {
            .module       = &MODULE_CAN2,
            .nodeId       = 1u,
            .txPin        = NULL_PTR,
            .rxPin        = NULL_PTR,
            .txOutputMode = IfxPort_OutputMode_pushPull,
            .padDriver    = IfxPort_PadDriver_cmosAutomotiveSpeed1,
            .frameType    = BSP_CAN_ROLE_TXRX,
            .frameMode    = BSP_CAN_FRAME_FD_BRS,
            .loopback     = FALSE
        },
        .timing = { 500000u, 4000000u, 8000u, 8000u, 3u, 3u },
        .ram    = { 0x2000u, 0x2000u, 32u, 32u, 8u, 8u, 0u },
        .queue  = { 64u, 8u },
        .irq    = { BSP_CAN_7_CPU, BSP_CAN_7_PRIO, BSP_CAN_7_LINE }
    }
};

const BspCan_FilterList g_canFilterList[BSP_CAN_CHANNEL_COUNT] =
{
    [BSP_CAN_CH_1] = { s_canFilters0, 3u },
    [BSP_CAN_CH_2] = { s_canFilters1, 1u },
    [BSP_CAN_CH_3] = { s_canFilters2, 1u },
    [BSP_CAN_CH_4] = { s_canFilters3, 1u },
    [BSP_CAN_CH_5] = { NULL_PTR, 0u },
    [BSP_CAN_CH_6] = { NULL_PTR, 0u },
    [BSP_CAN_CH_7] = { NULL_PTR, 0u },
    [BSP_CAN_CH_8] = { NULL_PTR, 0u }
};
