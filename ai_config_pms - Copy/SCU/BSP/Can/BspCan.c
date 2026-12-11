/**********************************************************************************************************************
 * \file bsp_can.c
 * \brief CAN BSP 参考实现：FIFO0/FIFO1/RxBuffer 共用 RX 中断，TX 使用 Queue + 软件队列。
 *********************************************************************************************************************/
#include "BspCan.h"

#include "IfxCan.h"
#include "IfxCpu.h"
#include "IfxCpu_Irq.h"

/*
 * 【实现清单 · 李浪】
 * 1. 按 g_canChannelCfg[instance] 配置 MCMCAN module/node、PIN、时钟、位时序
 * 2. MessageRAM 布局：RX FIFO / TX Buffer / Filter，按 8 路预算表整体规划
 *      —— 单通道实现也必须按 8 路规划布局，避免后期重排
 * 3. 内部静态 RX/TX 环形队列，队列深度取 CAN_RX_QUEUE_SIZE / CAN_TX_QUEUE_SIZE
 *      —— ISR 只写 RX 队列，主循环只读；共享索引必须做临界区保护
 * 4. ISR 内禁止：printf、调用 HAL/Comm、业务处理
 * 5. TEC/REC、ErrorPassive、Bus-off 状态读取，如实反映硬件，不做防抖
 * 6. RX 队列溢出计数 BspCan_GetRxOverflowCnt 必须真实累加
 */
 
/*********************************************************************************************************************/
/*------------------------------------------------------宏定义-------------------------------------------------------*/
/*********************************************************************************************************************/
#define BSP_CAN_ELEMENT_SIZE    (8u + BSP_CAN_MAX_DATA)   /* 帧元素：8 字节头 + 64 字节数据 */

#define BSP_CAN_INIT_FAIL(code) do { s_initError[instance] = (uint8)(code); return FALSE; } while (0)

/*********************************************************************************************************************/
/*------------------------------------------------------内部数据------------------------------------------------------*/
/*********************************************************************************************************************/
typedef struct
{
    uint16 stdStart;
    uint16 extStart;
    uint16 fifo0;
    uint16 fifo1;
    uint16 rxBuffers;
    uint16 txEvent;
    uint16 txQueue;
    uint16 end;
} BspCan_Layout;

static IfxCan_Can  s_canModule[IFXCAN_NUM_MODULES];
static boolean     s_canModuleReady[IFXCAN_NUM_MODULES];
static BspCan_Handle s_canHandle[BSP_CAN_CHANNEL_COUNT];
static uint8       s_initError[BSP_CAN_CHANNEL_COUNT];

/*********************************************************************************************************************/
/*------------------------------------------------------内部函数------------------------------------------------------*/
/*********************************************************************************************************************/
static uint16 bspCan_Align8(uint32 value)
{
    return (uint16)((value + 7u) & ~7u);
}

static IfxCan_FrameType bspCan_ToFrameType(BspCan_FrameType type)
{
    switch (type)
    {
    case BSP_CAN_ROLE_TX:   return IfxCan_FrameType_transmit;
    case BSP_CAN_ROLE_RX:   return IfxCan_FrameType_receive;
    default:                return IfxCan_FrameType_transmitAndReceive;
    }
}

static IfxCan_FrameMode bspCan_ToFrameMode(BspCan_FrameMode mode)
{
    switch (mode)
    {
    case BSP_CAN_FRAME_FD:     return IfxCan_FrameMode_fdLong;
    case BSP_CAN_FRAME_FD_BRS: return IfxCan_FrameMode_fdLongAndFast;
    default:                   return IfxCan_FrameMode_standard;
    }
}

static uint32 bspCan_GetModuleRamSize(Ifx_CAN *module)
{
    switch ((uint32)IfxCan_getIndex(module))
    {
    case 0u: return BSP_CAN0_RAM_SIZE;
    case 1u: return BSP_CAN1_RAM_SIZE;
    case 2u: return BSP_CAN2_RAM_SIZE;
    default: return 0u;
    }
}

static IfxCan_Can *bspCan_GetModule(Ifx_CAN *module)
{
    IfxCan_Index index = IfxCan_getIndex(module);

    if ((uint32)index >= (uint32)IFXCAN_NUM_MODULES)
    {
        return NULL_PTR;
    }

    if (s_canModuleReady[index] == FALSE)
    {
        IfxCan_Can_Config config;

        IfxCan_Can_initModuleConfig(&config, module);
        IfxCan_Can_initModule(&s_canModule[index], &config);
        s_canModuleReady[index] = TRUE;
    }

    return &s_canModule[index];
}

static boolean bspCan_CountFilters(const BspCan_FilterList *list, uint16 *stdCount, uint16 *extCount)
{
    uint8 i;

    *stdCount = 0u;
    *extCount = 0u;

    if (list->count == 0u)
    {
        return TRUE;
    }
    if (list->items == NULL_PTR)
    {
        return FALSE;
    }

    for (i = 0u; i < list->count; i++)
    {
        if (list->items[i].extended == TRUE)
        {
            (*extCount)++;
        }
        else
        {
            (*stdCount)++;
        }
    }

    return (boolean)((*stdCount <= BSP_CAN_FILTER_MAX_STD) && (*extCount <= BSP_CAN_FILTER_MAX_EXT));
}

static boolean bspCan_CalcLayout(const BspCan_Config *cfg, uint16 stdCount, uint16 extCount, BspCan_Layout *layout)
{
    uint32 pos = ((uint32)stdCount * 4u) + ((uint32)extCount * 8u);
    uint32 fifo0;
    uint32 fifo1;
    uint32 rxBuffers;
    uint32 txEvent;
    uint32 txQueue;

    pos = ((pos + 7u) & ~7u);
    fifo0 = pos;
    pos += ((uint32)cfg->ram.rxFifo0Size * BSP_CAN_ELEMENT_SIZE);

    fifo1 = pos;
    pos += ((uint32)cfg->ram.rxFifo1Size * BSP_CAN_ELEMENT_SIZE);

    rxBuffers = pos;
    pos += ((uint32)cfg->ram.rxBufferCount * BSP_CAN_ELEMENT_SIZE);

    txEvent = pos;
    pos += ((uint32)cfg->ram.txEventSize * 8u);

    txQueue = pos;
    pos += ((uint32)cfg->ram.txQueueSize * BSP_CAN_ELEMENT_SIZE);

    layout->stdStart  = 0u;
    layout->extStart  = (uint16)((uint32)stdCount * 4u);
    layout->fifo0     = (uint16)fifo0;
    layout->fifo1     = (uint16)fifo1;
    layout->rxBuffers = (uint16)rxBuffers;
    layout->txEvent   = (uint16)txEvent;
    layout->txQueue   = (uint16)txQueue;
    layout->end       = (uint16)pos;

    return (boolean)(pos <= cfg->ram.ramSize);
}

static IfxCan_RxMode bspCan_GetRxMode(boolean hasFifo0, boolean hasFifo1, boolean hasBuffers)
{
    if ((hasFifo0 == TRUE) && (hasFifo1 == TRUE))
    {
        return IfxCan_RxMode_sharedAll;
    }
    if (hasFifo0 == TRUE)
    {
        return (hasBuffers == TRUE) ? IfxCan_RxMode_sharedFifo0 : IfxCan_RxMode_fifo0;
    }
    if (hasFifo1 == TRUE)
    {
        return (hasBuffers == TRUE) ? IfxCan_RxMode_sharedFifo1 : IfxCan_RxMode_fifo1;
    }

    return IfxCan_RxMode_dedicatedBuffers;
}

static IfxCan_DataLengthCode bspCan_DlcFromLen(uint8 len)
{
    if (len <= 8u)
    {
        return (IfxCan_DataLengthCode)len;
    }
    if (len <= 12u) { return IfxCan_DataLengthCode_12; }
    if (len <= 16u) { return IfxCan_DataLengthCode_16; }
    if (len <= 20u) { return IfxCan_DataLengthCode_20; }
    if (len <= 24u) { return IfxCan_DataLengthCode_24; }
    if (len <= 32u) { return IfxCan_DataLengthCode_32; }
    if (len <= 48u) { return IfxCan_DataLengthCode_48; }

    return IfxCan_DataLengthCode_64;
}

static uint8 bspCan_LenFromDlc(uint8 dlc)
{
    static const uint8 table[16] = {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 12u, 16u, 20u, 24u, 32u, 48u, 64u};

    return (dlc <= 15u) ? table[dlc] : 0u;
}

static boolean bspCan_ValidateFilterTargets(const BspCan_Config *cfg, const BspCan_FilterList *list)
{
    uint8 i;

    for (i = 0u; i < list->count; i++)
    {
        const BspCan_Filter *item = &list->items[i];

        if ((item->target == BSP_CAN_FILTER_TO_FIFO0) && (cfg->ram.rxFifo0Size == 0u))
        {
            return FALSE;
        }
        if ((item->target == BSP_CAN_FILTER_TO_FIFO1) && (cfg->ram.rxFifo1Size == 0u))
        {
            return FALSE;
        }
        if (item->target == BSP_CAN_FILTER_TO_RXBUFFER)
        {
            if ((cfg->ram.rxBufferCount == 0u) || (item->rxBuffer >= cfg->ram.rxBufferCount))
            {
                return FALSE;
            }
        }
    }

    return TRUE;
}

static void bspCan_ClearRxFlags(IfxCan_Can_Node *node)
{
    IfxCan_Node_clearInterruptFlag(node->node, IfxCan_Interrupt_rxFifo0NewMessage);
    IfxCan_Node_clearInterruptFlag(node->node, IfxCan_Interrupt_rxFifo1NewMessage);
    IfxCan_Node_clearInterruptFlag(node->node, IfxCan_Interrupt_messageStoredToDedicatedRxBuffer);
    IfxCan_Node_clearInterruptFlag(node->node, IfxCan_Interrupt_rxFifo0MessageLost);
    IfxCan_Node_clearInterruptFlag(node->node, IfxCan_Interrupt_rxFifo1MessageLost);
    IfxCan_Node_clearInterruptFlag(node->node, IfxCan_Interrupt_transmissionCompleted);
    IfxCan_Node_clearInterruptFlag(node->node, IfxCan_Interrupt_transmissionCancellationFinished);
}

static void bspCan_PushRx(BspCan_Handle *handle, uint32 id, uint8 len, boolean extended, const uint32 *words)
{
    uint16 next;
    uint8 i;

    if (len > BSP_CAN_MAX_DATA)
    {
        len = BSP_CAN_MAX_DATA;
    }

    next = (uint16)((handle->rxHead + 1u) % BSP_CAN_RX_QUEUE_MAX);
    if (next == handle->rxTail)
    {
        handle->rxOverflowCnt++;
        return;
    }

    handle->rxId[handle->rxHead]       = id;
    handle->rxLen[handle->rxHead]      = len;
    handle->rxExtended[handle->rxHead] = (extended == TRUE) ? 1u : 0u;

    for (i = 0u; i < len; i++)
    {
        handle->rxData[handle->rxHead][i] = (uint8)(words[i / 4u] >> ((i % 4u) * 8u));
    }

    handle->rxHead = next;
}

static void bspCan_TxDrain(BspCan_Handle *handle)
{
    while (handle->txTail != handle->txHead)
    {
        BspCan_Frame *frame = &handle->txQueue[handle->txTail];
        uint32 words[BSP_CAN_MAX_DATA / 4u] = {0u};
        IfxCan_Message msg;
        uint8 i;

        for (i = 0u; i < frame->len; i++)
        {
            words[i / 4u] |= ((uint32)frame->data[i]) << ((i % 4u) * 8u);
        }

        IfxCan_Can_initMessage(&msg);
        msg.storeInTxFifoQueue = TRUE;
        msg.messageId          = frame->id;
        msg.messageIdLength    = (frame->extended == TRUE) ? IfxCan_MessageIdLength_extended : IfxCan_MessageIdLength_standard;
        msg.frameMode          = bspCan_ToFrameMode(handle->cfg->hw.frameMode);
        msg.dataLengthCode     = bspCan_DlcFromLen(frame->len);

        if (IfxCan_Can_sendMessage(&handle->node, &msg, words) != IfxCan_Status_ok)
        {
            break;
        }

        handle->txTail = (uint16)((handle->txTail + 1u) % BSP_CAN_TX_QUEUE_MAX);
    }
}

static void bspCan_RxHandler(uint8_t instance)
{
    BspCan_Handle *handle = &s_canHandle[instance];
    Ifx_CAN_N *node;
    IfxCan_Message msg;
    uint32 words[BSP_CAN_MAX_DATA / 4u];
    uint8 i;

    if (handle->initialized == FALSE)
    {
        return;
    }

    node = handle->node.node;

    if (node->IR.B.RF0N != 0u)
    {
        IfxCan_Node_clearInterruptFlag(node, IfxCan_Interrupt_rxFifo0NewMessage);

        while (IfxCan_Node_getRxFifo0FillLevel(node) > 0u)
        {
            IfxCan_Can_initMessage(&msg);
            msg.readFromRxFifo0 = TRUE;
            IfxCan_Can_readMessage(&handle->node, &msg, words);
            bspCan_PushRx(handle, msg.messageId, bspCan_LenFromDlc((uint8)msg.dataLengthCode),
                          (msg.messageIdLength == IfxCan_MessageIdLength_extended) ? TRUE : FALSE, words);
        }
    }

    if (node->IR.B.RF1N != 0u)
    {
        IfxCan_Node_clearInterruptFlag(node, IfxCan_Interrupt_rxFifo1NewMessage);

        while (IfxCan_Node_getRxFifo1FillLevel(node) > 0u)
        {
            IfxCan_Can_initMessage(&msg);
            msg.readFromRxFifo1 = TRUE;
            IfxCan_Can_readMessage(&handle->node, &msg, words);
            bspCan_PushRx(handle, msg.messageId, bspCan_LenFromDlc((uint8)msg.dataLengthCode),
                          (msg.messageIdLength == IfxCan_MessageIdLength_extended) ? TRUE : FALSE, words);
        }
    }

    if (node->IR.B.DRX != 0u)
    {
        IfxCan_Node_clearInterruptFlag(node, IfxCan_Interrupt_messageStoredToDedicatedRxBuffer);

        for (i = 0u; i < handle->cfg->ram.rxBufferCount; i++)
        {
            if (IfxCan_Can_isNewDataReceived(&handle->node, (IfxCan_RxBufferId)i) == TRUE)
            {
                IfxCan_Can_initMessage(&msg);
                msg.bufferNumber = i;
                IfxCan_Can_readMessage(&handle->node, &msg, words);
                bspCan_PushRx(handle, msg.messageId, bspCan_LenFromDlc((uint8)msg.dataLengthCode),
                              (msg.messageIdLength == IfxCan_MessageIdLength_extended) ? TRUE : FALSE, words);
            }
        }
    }

    if (node->IR.B.RF0L != 0u)
    {
        handle->rxOverflowCnt++;
        IfxCan_Node_clearInterruptFlag(node, IfxCan_Interrupt_rxFifo0MessageLost);
    }
    if (node->IR.B.RF1L != 0u)
    {
        handle->rxOverflowCnt++;
        IfxCan_Node_clearInterruptFlag(node, IfxCan_Interrupt_rxFifo1MessageLost);
    }

    if (node->IR.B.TC != 0u)
    {
        IfxCan_Node_clearInterruptFlag(node, IfxCan_Interrupt_transmissionCompleted);
        bspCan_TxDrain(handle);
    }
}

/*********************************************************************************************************************/
/*------------------------------------------------------公共接口------------------------------------------------------*/
/*********************************************************************************************************************/
bool BspCan_Init(uint8_t instance)
{
    const BspCan_Config *cfg;
    const BspCan_FilterList *filterList;
    BspCan_Handle *handle;
    BspCan_Layout layout;
    IfxCan_Can *module;
    IfxCan_Can_NodeConfig nodeConfig;
    IfxCan_Can_Pins pins;
    IfxSrc_Tos tos;
    uint16 stdCount;
    uint16 extCount;
    uint16 stdIndex;
    uint16 extIndex;
    uint8 i;
    boolean hasFifo0;
    boolean hasFifo1;
    boolean hasBuffers;

    if (instance >= BSP_CAN_CHANNEL_COUNT)
    {
        return FALSE;
    }

    cfg        = &g_canCfg[instance];
    filterList = &g_canFilterList[instance];
    handle     = &s_canHandle[instance];

    s_initError[instance] = 0u;
    handle->initialized = FALSE;

    if ((cfg->hw.module == NULL_PTR) || (cfg->hw.txPin == NULL_PTR) || (cfg->hw.rxPin == NULL_PTR))
    {
        BSP_CAN_INIT_FAIL(2u);
    }
    if ((cfg->hw.nodeId > 3u) || (cfg->irq.cpu > 3u) || (cfg->irq.line > 3u) || (cfg->irq.priority == 0u))
    {
        BSP_CAN_INIT_FAIL(3u);
    }
    if ((cfg->ram.rxFifo0Size > 64u) || (cfg->ram.rxFifo1Size > 64u) ||
        (cfg->ram.rxBufferCount > 64u) || (cfg->ram.txQueueSize > 32u))
    {
        BSP_CAN_INIT_FAIL(4u);
    }
    if ((cfg->queue.rxQueueSize > BSP_CAN_RX_QUEUE_MAX) || (cfg->queue.txQueueSize > BSP_CAN_TX_QUEUE_MAX))
    {
        BSP_CAN_INIT_FAIL(5u);
    }
    if ((uint32)cfg->ram.ramOffset + (uint32)cfg->ram.ramSize > bspCan_GetModuleRamSize(cfg->hw.module))
    {
        BSP_CAN_INIT_FAIL(6u);
    }

    if (bspCan_CountFilters(filterList, &stdCount, &extCount) != TRUE)
    {
        BSP_CAN_INIT_FAIL(7u);
    }
    if (bspCan_ValidateFilterTargets(cfg, filterList) != TRUE)
    {
        BSP_CAN_INIT_FAIL(8u);
    }
    if ((cfg->hw.frameType != BSP_CAN_ROLE_RX) && (cfg->ram.txQueueSize == 0u))
    {
        BSP_CAN_INIT_FAIL(9u);
    }
    if (bspCan_CalcLayout(cfg, stdCount, extCount, &layout) != TRUE)
    {
        BSP_CAN_INIT_FAIL(10u);
    }

    module = bspCan_GetModule(cfg->hw.module);
    if (module == NULL_PTR)
    {
        BSP_CAN_INIT_FAIL(11u);
    }

    IfxCan_Can_initNodeConfig(&nodeConfig, module);

    nodeConfig.nodeId                = (IfxCan_NodeId)cfg->hw.nodeId;
    nodeConfig.frame.type            = bspCan_ToFrameType(cfg->hw.frameType);
    nodeConfig.frame.mode            = bspCan_ToFrameMode(cfg->hw.frameMode);
    nodeConfig.baudRate.baudrate     = cfg->timing.baudrate;
    nodeConfig.fastBaudRate.baudrate = cfg->timing.fastBaudrate;
    nodeConfig.busLoopbackEnabled    = cfg->hw.loopback;
    nodeConfig.calculateBitTimingValues = TRUE;

    if (cfg->timing.samplePoint != 0u)
    {
        nodeConfig.baudRate.samplePoint = cfg->timing.samplePoint;
    }
    if (cfg->timing.sjw != 0u)
    {
        nodeConfig.baudRate.syncJumpWidth = cfg->timing.sjw;
    }
    if (cfg->timing.fastSamplePoint != 0u)
    {
        nodeConfig.fastBaudRate.samplePoint = cfg->timing.fastSamplePoint;
    }
    if (cfg->timing.fastSjw != 0u)
    {
        nodeConfig.fastBaudRate.syncJumpWidth = cfg->timing.fastSjw;
    }

    pins.txPin      = cfg->hw.txPin;
    pins.txPinMode  = cfg->hw.txOutputMode;
    pins.rxPin      = cfg->hw.rxPin;
    pins.rxPinMode  = IfxPort_InputMode_pullUp;
    pins.padDriver  = cfg->hw.padDriver;
    nodeConfig.pins = &pins;

    hasFifo0  = (cfg->ram.rxFifo0Size > 0u) ? TRUE : FALSE;
    hasFifo1  = (cfg->ram.rxFifo1Size > 0u) ? TRUE : FALSE;
    hasBuffers = (cfg->ram.rxBufferCount > 0u) ? TRUE : FALSE;

    nodeConfig.rxConfig.rxMode                = bspCan_GetRxMode(hasFifo0, hasFifo1, hasBuffers);
    nodeConfig.rxConfig.rxBufferDataFieldSize = IfxCan_DataFieldSize_64;
    nodeConfig.rxConfig.rxFifo0DataFieldSize  = IfxCan_DataFieldSize_64;
    nodeConfig.rxConfig.rxFifo1DataFieldSize  = IfxCan_DataFieldSize_64;
    nodeConfig.rxConfig.rxFifo0Size           = cfg->ram.rxFifo0Size;
    nodeConfig.rxConfig.rxFifo1Size           = cfg->ram.rxFifo1Size;

    nodeConfig.txConfig.txMode                = IfxCan_TxMode_queue;
    nodeConfig.txConfig.txFifoQueueSize       = cfg->ram.txQueueSize;
    nodeConfig.txConfig.txEventFifoSize       = cfg->ram.txEventSize;
    nodeConfig.txConfig.txBufferDataFieldSize = IfxCan_DataFieldSize_64;

    nodeConfig.filterConfig.messageIdLength                    = IfxCan_MessageIdLength_both;
    nodeConfig.filterConfig.standardListSize                   = stdCount;
    nodeConfig.filterConfig.extendedListSize                   = extCount;
    nodeConfig.filterConfig.standardFilterForNonMatchingFrames = IfxCan_NonMatchingFrame_reject;
    nodeConfig.filterConfig.extendedFilterForNonMatchingFrames = IfxCan_NonMatchingFrame_reject;
    nodeConfig.filterConfig.rejectRemoteFramesWithStandardId   = TRUE;
    nodeConfig.filterConfig.rejectRemoteFramesWithExtendedId   = TRUE;

    tos = IfxCpu_Irq_getTos((IfxCpu_ResourceCpu)cfg->irq.cpu);

    nodeConfig.interruptConfig.rxFifo0NewMessageEnabled           = hasFifo0;
    nodeConfig.interruptConfig.rxFifo1NewMessageEnabled           = hasFifo1;
    nodeConfig.interruptConfig.messageStoredToDedicatedRxBufferEnabled = hasBuffers;
    nodeConfig.interruptConfig.transmissionCompletedEnabled       = TRUE;

    nodeConfig.interruptConfig.rxf0n.priority      = cfg->irq.priority;
    nodeConfig.interruptConfig.rxf0n.interruptLine = (IfxCan_InterruptLine)cfg->irq.line;
    nodeConfig.interruptConfig.rxf0n.typeOfService = tos;

    nodeConfig.interruptConfig.rxf1n.priority      = cfg->irq.priority;
    nodeConfig.interruptConfig.rxf1n.interruptLine = (IfxCan_InterruptLine)cfg->irq.line;
    nodeConfig.interruptConfig.rxf1n.typeOfService = tos;

    nodeConfig.interruptConfig.reint.priority      = cfg->irq.priority;
    nodeConfig.interruptConfig.reint.interruptLine = (IfxCan_InterruptLine)cfg->irq.line;
    nodeConfig.interruptConfig.reint.typeOfService = tos;

    nodeConfig.interruptConfig.traq.priority      = cfg->irq.priority;
    nodeConfig.interruptConfig.traq.interruptLine = (IfxCan_InterruptLine)cfg->irq.line;
    nodeConfig.interruptConfig.traq.typeOfService = tos;

    nodeConfig.messageRAM.baseAddress                    = (uint32)cfg->hw.module;
    nodeConfig.messageRAM.standardFilterListStartAddress = (uint16)(cfg->ram.ramOffset + layout.stdStart);
    nodeConfig.messageRAM.extendedFilterListStartAddress = (uint16)(cfg->ram.ramOffset + layout.extStart);
    nodeConfig.messageRAM.rxFifo0StartAddress            = (uint16)(cfg->ram.ramOffset + layout.fifo0);
    nodeConfig.messageRAM.rxFifo1StartAddress            = (uint16)(cfg->ram.ramOffset + layout.fifo1);
    nodeConfig.messageRAM.rxBuffersStartAddress          = (uint16)(cfg->ram.ramOffset + layout.rxBuffers);
    nodeConfig.messageRAM.txEventFifoStartAddress        = (uint16)(cfg->ram.ramOffset + layout.txEvent);
    nodeConfig.messageRAM.txBuffersStartAddress          = (uint16)(cfg->ram.ramOffset + layout.txQueue);

    if (IfxCan_Can_initNode(&handle->node, &nodeConfig) != TRUE)
    {
        handle->initialized = FALSE;
        BSP_CAN_INIT_FAIL(12u);
    }

    stdIndex = 0u;
    extIndex = 0u;

    for (i = 0u; i < filterList->count; i++)
    {
        const BspCan_Filter *item = &filterList->items[i];
        IfxCan_Filter filter;

        filter.number               = item->extended ? (uint8)extIndex++ : (uint8)stdIndex++;
        filter.id1                  = item->id;
        filter.id2                  = item->mask;
        filter.type                 = IfxCan_FilterType_classic;
        filter.rxBufferOffset       = (IfxCan_RxBufferId)item->rxBuffer;

        if (item->target == BSP_CAN_FILTER_TO_FIFO0)
        {
            filter.elementConfiguration = IfxCan_FilterElementConfiguration_storeInRxFifo0;
        }
        else if (item->target == BSP_CAN_FILTER_TO_FIFO1)
        {
            filter.elementConfiguration = IfxCan_FilterElementConfiguration_storeInRxFifo1;
        }
        else
        {
            filter.elementConfiguration = IfxCan_FilterElementConfiguration_storeInRxBuffer;
        }

        if (item->extended == TRUE)
        {
            IfxCan_Can_setExtendedFilter(&handle->node, &filter);
        }
        else
        {
            IfxCan_Can_setStandardFilter(&handle->node, &filter);
        }
    }

    bspCan_ClearRxFlags(&handle->node);

    handle->cfg          = cfg;
    handle->state        = BSP_CAN_STATE_STOPPED;
    handle->initialized  = TRUE;
    handle->rxHead       = 0u;
    handle->rxTail       = 0u;
    handle->rxOverflowCnt = 0u;
    handle->txHead       = 0u;
    handle->txTail       = 0u;

    return TRUE;
}

bool BspCan_Start(uint8_t instance)
{
    BspCan_Handle *handle;

    if (instance >= BSP_CAN_CHANNEL_COUNT)
    {
        return FALSE;
    }

    handle = &s_canHandle[instance];
    if (handle->initialized == FALSE)
    {
        return FALSE;
    }

    /* Bus-Off：清 INIT，让 M_CAN 按 128×11 隐性位自动恢复 */
    if (handle->node.node->PSR.B.BO != 0u)
    {
        IfxCan_Node_disableConfigurationChange(handle->node.node);
        IfxCan_Node_clearInterruptFlag(handle->node.node, IfxCan_Interrupt_busOffStatus);
    }

    bspCan_ClearRxFlags(&handle->node);
    handle->state = BSP_CAN_STATE_STARTED;

    return TRUE;
}

bool BspCan_Write(uint8_t instance, const BspCan_Frame *frame)
{
    BspCan_Handle *handle;
    uint16 next;

    if ((instance >= BSP_CAN_CHANNEL_COUNT) || (frame == NULL_PTR))
    {
        return FALSE;
    }

    handle = &s_canHandle[instance];
    if ((handle->initialized == FALSE) || (handle->state != BSP_CAN_STATE_STARTED))
    {
        return FALSE;
    }
    if (handle->cfg->hw.frameType == BSP_CAN_ROLE_RX)
    {
        return FALSE;
    }
    if (frame->len > BSP_CAN_MAX_DATA)
    {
        return FALSE;
    }
    if ((handle->cfg->hw.frameMode == BSP_CAN_FRAME_CLASSIC) && (frame->len > 8u))
    {
        return FALSE;
    }

    /* 主循环与 TC ISR 都会排空 TX 队列，这里临时关闭 TC 中断防重入 */
    IfxCan_Node_disableInterrupt(handle->node.node, IfxCan_Interrupt_transmissionCompleted);

    bspCan_TxDrain(handle);

    next = (uint16)((handle->txHead + 1u) % BSP_CAN_TX_QUEUE_MAX);
    if (next == handle->txTail)
    {
        IfxCan_Node_enableInterrupt(handle->node.node, IfxCan_Interrupt_transmissionCompleted);
        return FALSE;
    }

    handle->txQueue[handle->txHead] = *frame;
    handle->txHead = next;

    bspCan_TxDrain(handle);

    IfxCan_Node_enableInterrupt(handle->node.node, IfxCan_Interrupt_transmissionCompleted);

    return TRUE;
}

bool BspCan_Read(uint8_t instance, BspCan_Frame *frame)
{
    BspCan_Handle *handle;
    uint16 index;

    if ((instance >= BSP_CAN_CHANNEL_COUNT) || (frame == NULL_PTR))
    {
        return FALSE;
    }

    handle = &s_canHandle[instance];
    if (handle->initialized == FALSE)
    {
        return FALSE;
    }

    /* 单生产者（ISR）/单消费者（本函数）的 SPSC 队列，不需要关中断 */
    if (handle->rxTail == handle->rxHead)
    {
        return FALSE;
    }

    index = handle->rxTail;
    frame->id        = handle->rxId[index];
    frame->len       = handle->rxLen[index];
    frame->extended  = (handle->rxExtended[index] != 0u) ? TRUE : FALSE;
    frame->fd        = (handle->cfg->hw.frameMode != BSP_CAN_FRAME_CLASSIC) ? TRUE : FALSE;
    frame->brs       = (handle->cfg->hw.frameMode == BSP_CAN_FRAME_FD_BRS) ? TRUE : FALSE;

    {
        uint8 i;
        for (i = 0u; i < frame->len; i++)
        {
            frame->data[i] = handle->rxData[index][i];
        }
    }

    handle->rxTail = (uint16)((index + 1u) % BSP_CAN_RX_QUEUE_MAX);

    return TRUE;
}

BspCan_State BspCan_GetState(uint8_t instance)
{
    BspCan_Handle *handle;
    Ifx_CAN_N *node;

    if (instance >= BSP_CAN_CHANNEL_COUNT)
    {
        return BSP_CAN_STATE_UNINIT;
    }

    handle = &s_canHandle[instance];
    if (handle->initialized == FALSE)
    {
        return BSP_CAN_STATE_UNINIT;
    }

    node = handle->node.node;

    if (node->PSR.B.BO != 0u)
    {
        return BSP_CAN_STATE_BUS_OFF;
    }
    if ((node->PSR.B.EW != 0u) || (node->PSR.B.EP != 0u))
    {
        return BSP_CAN_STATE_ERROR_PASSIVE;
    }

    return handle->state;
}

void BspCan_GetErrorCounter(uint8_t instance, uint8_t *tec, uint8_t *rec)
{
    BspCan_Handle *handle;

    if (tec != NULL_PTR)
    {
        *tec = 0u;
    }
    if (rec != NULL_PTR)
    {
        *rec = 0u;
    }

    if ((instance >= BSP_CAN_CHANNEL_COUNT) || (tec == NULL_PTR) || (rec == NULL_PTR))
    {
        return;
    }

    handle = &s_canHandle[instance];
    if (handle->initialized == FALSE)
    {
        return;
    }

    *tec = (uint8)handle->node.node->ECR.B.TEC;
    *rec = (uint8)handle->node.node->ECR.B.REC;
}

uint32_t BspCan_GetRxOverflowCnt(uint8_t instance)
{
    if (instance >= BSP_CAN_CHANNEL_COUNT)
    {
        return 0u;
    }

    return s_canHandle[instance].rxOverflowCnt;
}

uint8_t BspCan_GetInitError(uint8_t instance)
{
    if (instance >= BSP_CAN_CHANNEL_COUNT)
    {
        return 1u;
    }

    return s_initError[instance];
}

/*********************************************************************************************************************/
/*------------------------------------------------------中断入口------------------------------------------------------*/
/*********************************************************************************************************************/
IFX_INTERRUPT(BspCan_RxIsr0, BSP_CAN_0_CPU, BSP_CAN_0_PRIO);
void BspCan_RxIsr0(void) { bspCan_RxHandler(BSP_CAN_CH_1); }

IFX_INTERRUPT(BspCan_RxIsr1, BSP_CAN_1_CPU, BSP_CAN_1_PRIO);
void BspCan_RxIsr1(void) { bspCan_RxHandler(BSP_CAN_CH_2); }

IFX_INTERRUPT(BspCan_RxIsr2, BSP_CAN_2_CPU, BSP_CAN_2_PRIO);
void BspCan_RxIsr2(void) { bspCan_RxHandler(BSP_CAN_CH_3); }

IFX_INTERRUPT(BspCan_RxIsr3, BSP_CAN_3_CPU, BSP_CAN_3_PRIO);
void BspCan_RxIsr3(void) { bspCan_RxHandler(BSP_CAN_CH_4); }

IFX_INTERRUPT(BspCan_RxIsr4, BSP_CAN_4_CPU, BSP_CAN_4_PRIO);
void BspCan_RxIsr4(void) { bspCan_RxHandler(BSP_CAN_CH_5); }

IFX_INTERRUPT(BspCan_RxIsr5, BSP_CAN_5_CPU, BSP_CAN_5_PRIO);
void BspCan_RxIsr5(void) { bspCan_RxHandler(BSP_CAN_CH_6); }

IFX_INTERRUPT(BspCan_RxIsr6, BSP_CAN_6_CPU, BSP_CAN_6_PRIO);
void BspCan_RxIsr6(void) { bspCan_RxHandler(BSP_CAN_CH_7); }

IFX_INTERRUPT(BspCan_RxIsr7, BSP_CAN_7_CPU, BSP_CAN_7_PRIO);
void BspCan_RxIsr7(void) { bspCan_RxHandler(BSP_CAN_CH_8); }
