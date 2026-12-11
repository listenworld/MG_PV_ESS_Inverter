/**********************************************************************************************************************
 * \file bsp_uart.c
 * \brief 串口 BSP 层：ASCLIN4（TX = P22.5，RX = P22.6），115200 8N1，中断收发。
 *
 *********************************************************************************************************************/
#include "BspUart.h"

#include "IfxAsclin_Asc.h"
#include "IfxCpu_Irq.h"
#include "IfxCpu.h"
#include "IfxPort.h"
#include "IfxStm.h"

/*********************************************************************************************************************/
/*------------------------------------------------------实例----------------------------------------------------------*/
/*********************************************************************************************************************/
static uint8 s_uartTxBuffer[BSP_UART_TX_BUFFER_SIZE + sizeof(Ifx_Fifo) + 8];
static uint8 s_uartRxBuffer[BSP_UART_RX_BUFFER_SIZE + sizeof(Ifx_Fifo) + 8];

static BspUart_Handle s_uart4;              /* ASCLIN4 实例 */

static const BspUart_Config s_uart4Config =
{
    &IfxAsclin4_TX_P22_5_OUT,
    &IfxAsclin4_RXC_P22_6_IN,
    IfxPort_OutputMode_pushPull,
    IfxPort_InputMode_pullUp,
    IfxPort_PadDriver_cmosAutomotiveSpeed1,
    BSP_UART_DEFAULT_BAUD,
    BSP_UART_INTPRIO_TX,
    BSP_UART_INTPRIO_RX,
    BSP_UART_INTPRIO_ER,
    IfxSrc_Tos_cpu0,
    s_uartTxBuffer,
    BSP_UART_TX_BUFFER_SIZE,
    s_uartRxBuffer,
    BSP_UART_RX_BUFFER_SIZE
};

/*********************************************************************************************************************/
/*------------------------------------------------------中断服务------------------------------------------------------*/
/*********************************************************************************************************************/
IFX_INTERRUPT(bspUartTxIsr, 0, BSP_UART_INTPRIO_TX);
void bspUartTxIsr(void)
{
    IfxAsclin_Asc_isrTransmit(&s_uart4.asc);
}

IFX_INTERRUPT(bspUartRxIsr, 0, BSP_UART_INTPRIO_RX);
void bspUartRxIsr(void)
{
    IfxAsclin_Asc_isrReceive(&s_uart4.asc);
}

IFX_INTERRUPT(bspUartErIsr, 0, BSP_UART_INTPRIO_ER);
void bspUartErIsr(void)
{
    IfxAsclin_Asc_isrError(&s_uart4.asc);
}

/*********************************************************************************************************************/
/*------------------------------------------------------内部函数------------------------------------------------------*/
/*********************************************************************************************************************/
/* 毫秒超时转 STM tick */
static Ifx_TickTime bspUart_timeout(uint32 timeoutMs)
{
    if (timeoutMs == BSP_UART_WAIT_FOREVER)
    {
        return TIME_INFINITE;
    }

    return (Ifx_TickTime)IfxStm_getTicksFromMilliseconds(&MODULE_STM0, timeoutMs);
}

/* 按配置初始化一个实例 */
static boolean bspUart_Init(BspUart_Handle *handle, const BspUart_Config *config)
{
    IfxAsclin_Asc_Config ascConfig;

    if ((handle == NULL_PTR) || (config == NULL_PTR))
    {
        return FALSE;
    }

    if ((config->txPin == NULL_PTR) || (config->rxPin == NULL_PTR) ||
        (config->txBuffer == NULL_PTR) || (config->rxBuffer == NULL_PTR) ||
        (config->txBufferSize == 0u) || (config->rxBufferSize == 0u))
    {
        return FALSE;
    }

    /* 配置存副本，避免句柄引用局部变量 */
    handle->config = *config;

    if (handle->config.baudrate == 0u)
    {
        handle->config.baudrate = BSP_UART_DEFAULT_BAUD;
    }

    /* 默认 8N1、ASC 模式、4 倍过采样 */
    IfxAsclin_Asc_initModuleConfig(&ascConfig, handle->config.txPin->module);

    ascConfig.baudrate.baudrate = handle->config.baudrate;

    ascConfig.interrupt.txPriority    = handle->config.txPriority;
    ascConfig.interrupt.rxPriority    = handle->config.rxPriority;
    ascConfig.interrupt.erPriority    = handle->config.erPriority;
    ascConfig.interrupt.typeOfService = handle->config.tos;

    ascConfig.txBuffer     = handle->config.txBuffer;
    ascConfig.txBufferSize = handle->config.txBufferSize;
    ascConfig.rxBuffer     = handle->config.rxBuffer;
    ascConfig.rxBufferSize = handle->config.rxBufferSize;

    /* 不用 CTS/RTS；RX 输入，TX 输出 */
    const IfxAsclin_Asc_Pins pins =
    {
        NULL_PTR,              IfxPort_InputMode_pullUp,
        handle->config.rxPin,  handle->config.rxMode,
        NULL_PTR,              IfxPort_OutputMode_pushPull,
        handle->config.txPin,  handle->config.txMode,
        handle->config.padDriver
    };
    ascConfig.pins = &pins;

    handle->initialized = (IfxAsclin_Asc_initModule(&handle->asc, &ascConfig) == IfxAsclin_Status_noError);

    return handle->initialized;
}

/*********************************************************************************************************************/
/*------------------------------------------------------函数实现------------------------------------------------------*/
/*********************************************************************************************************************/
BspUart_Handle *BspUart_GetDefault(void)
{
    return &s_uart4;
}

boolean BspUart_InitDefault(uint32 baud)
{
    BspUart_Config config = s_uart4Config;

    if (baud != 0u)
    {
        config.baudrate = baud;
    }

    return bspUart_Init(&s_uart4, &config);
}

uint32 BspUart_Write(BspUart_Handle *handle, const uint8 *data, uint32 len)
{
    Ifx_SizeT count;

    if ((handle == NULL_PTR) || (handle->initialized == FALSE) ||
        (data == NULL_PTR) || (len == 0u))
    {
        return 0u;
    }

    count = (Ifx_SizeT)len;

    /* 写入软件 FIFO，实际发送由 TX 中断完成 */
    (void)IfxAsclin_Asc_write(&handle->asc, data, &count, TIME_INFINITE);

    return (uint32)count;
}

boolean BspUart_ReadByte(BspUart_Handle *handle, uint8 *byte, uint32 timeoutMs)
{
    Ifx_SizeT count = 1;

    if ((handle == NULL_PTR) || (handle->initialized == FALSE) || (byte == NULL_PTR))
    {
        return FALSE;
    }

    return (IfxAsclin_Asc_read(&handle->asc, byte, &count, bspUart_timeout(timeoutMs)) == TRUE);
}

uint32 BspUart_Read(BspUart_Handle *handle, uint8 *data, uint32 len, uint32 timeoutMs)
{
    Ifx_SizeT count;

    if ((handle == NULL_PTR) || (handle->initialized == FALSE) ||
        (data == NULL_PTR) || (len == 0u))
    {
        return 0u;
    }

    count = (Ifx_SizeT)len;

    (void)IfxAsclin_Asc_read(&handle->asc, data, &count, bspUart_timeout(timeoutMs));

    /* 读完后 count 即为实际收到的字节数 */
    return (uint32)count;
}

boolean BspUart_CanWrite(BspUart_Handle *handle, uint32 len)
{
    if ((handle == NULL_PTR) || (handle->initialized == FALSE) || (len == 0u))
    {
        return FALSE;
    }

    return IfxAsclin_Asc_canWriteCount(&handle->asc, (Ifx_SizeT)len, TIME_NULL);
}
