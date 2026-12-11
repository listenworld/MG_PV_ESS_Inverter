/**********************************************************************************************************************
 * \file log.c
 * \brief 运行日志实现：时间戳 + 级别 + 模块名，通过 HAL 串口输出。
 *
 *********************************************************************************************************************/
#include "log.h"

#include "HAL/HalUart.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "IfxStm.h"

/*********************************************************************************************************************/
/*------------------------------------------------------全局变量------------------------------------------------------*/
/*********************************************************************************************************************/
static uint8  g_logLevel  = LOG_LEVEL_INFO;
static uint32 g_dropped   = 0u;

/*********************************************************************************************************************/
/*------------------------------------------------------内部函数------------------------------------------------------*/
/*********************************************************************************************************************/
/* 上电以来的毫秒数 */
static uint32 log_TimeMs(void)
{
    uint32 ticksPerMs = (uint32)IfxStm_getTicksFromMilliseconds(&MODULE_STM0, 1u);

    if (ticksPerMs == 0u)
    {
        return 0u;
    }

    return (uint32)(IfxStm_get(&MODULE_STM0) / ticksPerMs);
}

/* 级别对应的单字符 */
static char log_LevelChar(uint8 level)
{
    switch (level)
    {
    case LOG_LEVEL_ERROR: return 'E';
    case LOG_LEVEL_WARN:  return 'W';
    case LOG_LEVEL_INFO:  return 'I';
    case LOG_LEVEL_DEBUG: return 'D';
    default:              return '?';
    }
}

/*********************************************************************************************************************/
/*------------------------------------------------------函数实现------------------------------------------------------*/
/*********************************************************************************************************************/
void Log_Init(uint32 baud)
{
    g_logLevel = LOG_LEVEL_INFO;

    (void)HalUart_Init(baud);
}

void Log_SetLevel(uint8 level)
{
    if (level > LOG_LEVEL_DEBUG)
    {
        level = LOG_LEVEL_DEBUG;
    }

    g_logLevel = level;
}

uint8 Log_GetLevel(void)
{
    return g_logLevel;
}

uint32 Log_GetDroppedCount(void)
{
    return g_dropped;
}

void Log_ResetDroppedCount(void)
{
    g_dropped = 0u;
}

void Log_Printf(uint8 level, const char *tag, const char *format, ...)
{
    char    buffer[LOG_BUFFER_SIZE];
    va_list args;
    int     len;
    size_t  used;

    if ((level == LOG_LEVEL_OFF) || (level > g_logLevel))
    {
        return;
    }

    /* 头部：[时间][级别][模块] */
    len = snprintf(buffer, sizeof(buffer), "[%6u ms][%c][%-4s] ",
                   (unsigned)log_TimeMs(), log_LevelChar(level), (tag != NULL_PTR) ? tag : "?");
    if (len < 0)
    {
        return;
    }
    if (len > (int)(sizeof(buffer) - 3u))
    {
        len = (int)(sizeof(buffer) - 3u);
    }

    /* 正文 */
    va_start(args, format);
    (void)vsnprintf(buffer + len, sizeof(buffer) - (size_t)len - 2u, format, args);
    va_end(args);

    /* 末尾补 \r\n */
    used = strlen(buffer);
    if (used < (sizeof(buffer) - 2u))
    {
        buffer[used]      = '\r';
        buffer[used + 1u] = '\n';
        buffer[used + 2u] = '\0';
        used += 2u;
    }

#if (LOG_POLICY == LOG_POLICY_DROP)
    /* 丢弃策略：FIFO 空间不够就整条丢弃，避免阻塞 */
    if (HalUart_CanWrite((uint32)used) != TRUE)
    {
        g_dropped++;
        return;
    }
#endif

    (void)HalUart_Write((const uint8 *)buffer, (uint32)used);
}
