/**********************************************************************************************************************
 * \file bsp_can.h
 * \brief CAN BSP 参考实现：每通道一个大配置结构体 + 独立滤波器表。
 *
 *********************************************************************************************************************/
#ifndef BSP_CAN_BSP_H
#define BSP_CAN_BSP_H

#ifdef __cplusplus
extern "C" {
#endif


#include "Ifx_Types.h"
#include "IfxCan_Can.h"
#include "IfxCan_PinMap.h"

#include "SCU/Config/Config.h"

#include <stdbool.h>
#include <stdint.h>

#define BSP_CAN_CHANNEL_COUNT       (8u)
#define BSP_CAN_MAX_DATA            (64u)

#define BSP_CAN_RX_QUEUE_MAX        (64u)
#define BSP_CAN_TX_QUEUE_MAX        (32u)

#define BSP_CAN_FILTER_MAX_STD      (128u)
#define BSP_CAN_FILTER_MAX_EXT      (64u)

/* 通道编号：避免在代码里直接写 0~7 */
typedef enum
{
    BSP_CAN_CH_1 = 0,
    BSP_CAN_CH_2,
    BSP_CAN_CH_3,
    BSP_CAN_CH_4,
    BSP_CAN_CH_5,
    BSP_CAN_CH_6,
    BSP_CAN_CH_7,
    BSP_CAN_CH_8,
    BSP_CAN_CH_COUNT          /* = 8 */
} BspCan_Channel;

#define BSP_CAN0_RAM_SIZE           (0x8000u)
#define BSP_CAN1_RAM_SIZE           (0x4000u)
#define BSP_CAN2_RAM_SIZE           (0x4000u)

/* 统一CAN帧：经典CAN与CAN-FD共用 */
typedef struct
{
    uint32  id;
    uint8   len;
    uint8   data[BSP_CAN_MAX_DATA];
    boolean extended;
    boolean fd;
    boolean brs;
} BspCan_Frame;

typedef enum
{
    BSP_CAN_FRAME_CLASSIC = 0,
    BSP_CAN_FRAME_FD,
    BSP_CAN_FRAME_FD_BRS
} BspCan_FrameMode;

typedef enum
{
    BSP_CAN_ROLE_TX = 0,
    BSP_CAN_ROLE_RX,
    BSP_CAN_ROLE_TXRX
} BspCan_FrameType;

typedef enum
{
    BSP_CAN_STATE_UNINIT = 0,
    BSP_CAN_STATE_STOPPED,
    BSP_CAN_STATE_STARTED,
    BSP_CAN_STATE_ERROR_PASSIVE,
    BSP_CAN_STATE_BUS_OFF
} BspCan_State;

typedef enum
{
    BSP_CAN_FILTER_TO_FIFO0 = 0,
    BSP_CAN_FILTER_TO_FIFO1,
    BSP_CAN_FILTER_TO_RXBUFFER
} BspCan_FilterTarget;

typedef struct
{
    uint32               id;
    uint32               mask;
    boolean              extended;
    BspCan_FilterTarget  target;
    uint8                rxBuffer;
} BspCan_Filter;

typedef struct
{
    const BspCan_Filter *items;
    uint8                count;
} BspCan_FilterList;

typedef struct
{
    Ifx_CAN              *module;
    uint8                 nodeId;
    const IfxCan_Txd_Out *txPin;
    const IfxCan_Rxd_In  *rxPin;
    IfxPort_OutputMode    txOutputMode;
    IfxPort_PadDriver     padDriver;
    BspCan_FrameType      frameType;
    BspCan_FrameMode      frameMode;
    boolean               loopback;
} BspCan_HwConfig;

typedef struct
{
    uint32 baudrate;
    uint32 fastBaudrate;
    uint16 samplePoint;
    uint16 fastSamplePoint;
    uint8  sjw;
    uint8  fastSjw;
} BspCan_TimingConfig;

typedef struct
{
    uint16 ramOffset;
    uint16 ramSize;
    uint8  rxFifo0Size;
    uint8  rxFifo1Size;
    uint8  rxBufferCount;
    uint8  txQueueSize;
    uint8  txEventSize;
} BspCan_RamConfig;

typedef struct
{
    uint16 rxQueueSize;
    uint16 txQueueSize;
} BspCan_QueueConfig;

typedef struct
{
    uint8 cpu;       /* 0=CPU0, 1=CPU1, 2=CPU2, 3=CPU3 */
    uint8 priority;
    uint8 line;      /* 0~3 */
} BspCan_IrqConfig;

typedef struct
{
    BspCan_HwConfig     hw;
    BspCan_TimingConfig timing;
    BspCan_RamConfig    ram;
    BspCan_QueueConfig  queue;
    BspCan_IrqConfig    irq;
} BspCan_Config;

typedef struct
{
    IfxCan_Can_Node      node;
    const BspCan_Config *cfg;
    boolean              initialized;
    BspCan_State         state;

    uint32               rxId[BSP_CAN_RX_QUEUE_MAX];
    uint8                rxLen[BSP_CAN_RX_QUEUE_MAX];
    uint8                rxExtended[BSP_CAN_RX_QUEUE_MAX];
    uint8                rxData[BSP_CAN_RX_QUEUE_MAX][BSP_CAN_MAX_DATA];
    volatile uint16      rxHead;
    volatile uint16      rxTail;
    volatile uint32      rxOverflowCnt;

    BspCan_Frame         txQueue[BSP_CAN_TX_QUEUE_MAX];
    volatile uint16      txHead;
    volatile uint16      txTail;
} BspCan_Handle;

extern const BspCan_Config      g_canCfg[BSP_CAN_CHANNEL_COUNT];
extern const BspCan_FilterList  g_canFilterList[BSP_CAN_CHANNEL_COUNT];

/**
 * @brief 初始化指定CAN通道硬件：MCMCAN module/node、PIN、时钟、MessageRAM、位时序
 * @param instance 通道号 0~7
 * @return true 成功；false 失败（含该通道未配置）
 * @note 只做初始化，不启动总线；仅主循环调用
 */
bool         BspCan_Init(uint8_t instance);

/**
 * @brief 启动通道，进入 Normal 模式
 * @note 仅主循环调用
 */
bool         BspCan_Start(uint8_t instance);

/**
 * @brief 提交一帧到发送资源
 * @return true 已写入发送缓存，**不代表总线已发送成功**
 * @note 禁止在ISR调用；队列满返回 false
 */
bool         BspCan_Write(uint8_t instance, const BspCan_Frame *frame);

/**
 * @brief 从BSP软件RX队列取一帧
 * @return true 取到；false 队列空
 * @note 仅主循环调用；不直接访问MCMCAN硬件FIFO
 */
bool         BspCan_Read(uint8_t instance, BspCan_Frame *frame);

/**
 * @brief 读取通道硬件状态
 */
BspCan_State BspCan_GetState(uint8_t instance);

/**
 * @brief 读取发送/接收错误计数器
 */
void         BspCan_GetErrorCounter(uint8_t instance, uint8_t *tec, uint8_t *rec);

/**
 * @brief 读取RX队列溢出计数（调试用）
 */
uint32_t     BspCan_GetRxOverflowCnt(uint8_t instance);

/**
 * @brief 读取初始化错误
 */
uint8_t      BspCan_GetInitError(uint8_t instance);


#ifdef __cplusplus
}
#endif

#endif /* BSP_CAN_BSP_H */
