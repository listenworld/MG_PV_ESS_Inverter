/**********************************************************************************************************************
 * \file log.h
 * \brief 运行日志接口：分级、带时间戳，通过串口输出。
 *********************************************************************************************************************/
#ifndef LOG_H
#define LOG_H

#include "Ifx_Types.h"

/* 日志级别 */
#define LOG_LEVEL_OFF       (0u)
#define LOG_LEVEL_ERROR     (1u)
#define LOG_LEVEL_WARN      (2u)
#define LOG_LEVEL_INFO      (3u)
#define LOG_LEVEL_DEBUG     (4u)

/* 编译期最大输出级别，Release 可改成 LOG_LEVEL_WARN 或 LOG_LEVEL_ERROR */
#ifndef LOG_MAX_LEVEL
#define LOG_MAX_LEVEL       (LOG_LEVEL_DEBUG)   /* 日志上报等级设置处 */
#endif

/* 单条日志的格式化缓冲区大小 */
#define LOG_BUFFER_SIZE     (128u)

/* 日志发送策略（编译期二选一） */
#define LOG_POLICY_BLOCK    (0u)    /* FIFO 满时阻塞等待 */
#define LOG_POLICY_DROP     (1u)    /* FIFO 满时丢弃当前日志 */

#ifndef LOG_POLICY
#define LOG_POLICY          LOG_POLICY_BLOCK    /* 策略选择更换处 */
#endif

/* 初始化串口和日志，默认输出级别为 INFO */
void Log_Init(uint32 baud);

/* 运行时修改输出级别（0~4） */
void Log_SetLevel(uint8 level);

/* 当前输出级别 */
uint8 Log_GetLevel(void);

/* 带格式的日志输出，一般不直接调用，使用下面的宏 */
void Log_Printf(uint8 level, const char *tag, const char *format, ...);

/* 丢弃计数（仅在 LOG_POLICY_DROP 下累加） */
uint32 Log_GetDroppedCount(void);
void Log_ResetDroppedCount(void);

#if (LOG_MAX_LEVEL >= LOG_LEVEL_ERROR)
#define LOG_E(tag, ...)     Log_Printf(LOG_LEVEL_ERROR, tag, __VA_ARGS__)
#else
#define LOG_E(tag, ...)     ((void)0)
#endif

#if (LOG_MAX_LEVEL >= LOG_LEVEL_WARN)
#define LOG_W(tag, ...)     Log_Printf(LOG_LEVEL_WARN, tag, __VA_ARGS__)
#else
#define LOG_W(tag, ...)     ((void)0)
#endif

#if (LOG_MAX_LEVEL >= LOG_LEVEL_INFO)
#define LOG_I(tag, ...)     Log_Printf(LOG_LEVEL_INFO, tag, __VA_ARGS__)
#else
#define LOG_I(tag, ...)     ((void)0)
#endif

#if (LOG_MAX_LEVEL >= LOG_LEVEL_DEBUG)
#define LOG_D(tag, ...)     Log_Printf(LOG_LEVEL_DEBUG, tag, __VA_ARGS__)
#else
#define LOG_D(tag, ...)     ((void)0)
#endif

#endif /* LOG_H */
