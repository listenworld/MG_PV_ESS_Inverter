/**********************************************************************************************************************
 * \file hal_uart.c
 * \brief 串口 HAL 层：把统一接口转给 BSP 层的默认串口实例。
 *********************************************************************************************************************/
#include "HalUart.h"

#include <string.h>

/*********************************************************************************************************************/
/*------------------------------------------------------全局变量------------------------------------------------------*/
/*********************************************************************************************************************/
static BspUart_Handle *s_handle = NULL_PTR;    /* 绑定板上默认串口实例 */

/*********************************************************************************************************************/
/*------------------------------------------------------函数实现------------------------------------------------------*/
/*********************************************************************************************************************/
boolean HalUart_Init(uint32 baud)
{
    s_handle = BspUart_GetDefault();

    if (BspUart_InitDefault(baud) != TRUE)
    {
        s_handle = NULL_PTR;
        return FALSE;
    }

    return TRUE;
}

uint32 HalUart_Write(const uint8 *data, uint32 len)
{
    if (s_handle == NULL_PTR)
    {
        return 0u;
    }

    return BspUart_Write(s_handle, data, len);
}

uint32 HalUart_WriteString(const char *str)
{
    if ((str == NULL_PTR) || (s_handle == NULL_PTR))
    {
        return 0u;
    }

    return BspUart_Write(s_handle, (const uint8 *)str, (uint32)strlen(str));
}

boolean HalUart_ReadByte(uint8 *byte, uint32 timeoutMs)
{
    if (s_handle == NULL_PTR)
    {
        return FALSE;
    }

    if (timeoutMs != HAL_UART_WAIT_FOREVER)
    {
        return BspUart_ReadByte(s_handle, byte, timeoutMs);
    }

    /* 无限等待拆成 100 ms 轮询，避免底层无限超时路径卡住 */
    while (BspUart_ReadByte(s_handle, byte, 100u) != TRUE)
    {
    }

    return TRUE;
}

uint32 HalUart_Read(uint8 *data, uint32 len, uint32 timeoutMs)
{
    if (s_handle == NULL_PTR)
    {
        return 0u;
    }

    return BspUart_Read(s_handle, data, len, timeoutMs);
}

boolean HalUart_CanWrite(uint32 len)
{
    if (s_handle == NULL_PTR)
    {
        return FALSE;
    }

    return BspUart_CanWrite(s_handle, len);
}
