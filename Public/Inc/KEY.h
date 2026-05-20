/*
 * KEY.h
 *
 *  Created on: 2023-12-15
 *      Author: lilang
 *  revised on: 2026-01-31
 */
#ifndef _KEY_H
#define _KEY_H

#include "main.h"


// 按键最大数量
#define KEY_MAX_COUNT   4



// X-Macros: 统一管理状态、事件和状态转移表
// 格式: STATE(状态名, 状态描述), EVENT(事件名, 事件描述), TRANSITION(当前状态, 事件, 下一状态, 动作ID)

/*---------------------------------------------- 可修改参数 ----------------------------------------------*/
#define X_KEY_STATE_TABLE \
    X_STATE(IDLE, "空闲状态") \
    X_STATE(DOWN, "按键按下") \
    X_STATE(UP, "按键释放等待确认") \
    X_STATE(DOUBLE_DOWN, "第二次按下") \
    X_STATE(LONG_PRESS, "长按状态") 


#define X_KEY_EVENT_TABLE \
    X_EVENT(NONE, "无事件") \
    X_EVENT(PRESS, "按下事件") \
    X_EVENT(RELEASE, "释放事件") \
    X_EVENT(TIMEOUT, "超时事件") \
    X_EVENT(LONGPRESS, "长按事件")

#define X_KEY_ACTION_TABLE \
    X_ACTION(NONE, "无动作") \
    X_ACTION(DOWN, "按下动作") \
    X_ACTION(UP, "释放动作") \
    X_ACTION(CLICK, "单击动作") \
    X_ACTION(DOUBLE_CLICK, "双击动作") \
    X_ACTION(LONG_PRESS_START, "长按开始") \
    X_ACTION(LONG_PRESS_HOLD, "长按保持")

#define X_KEY_TRANSITION_TABLE \
    /*           当前状态,       事件,            下一状态,          动作ID */ \
    X_TRANSITION(IDLE,          PRESS,            DOWN,             DOWN) \
    X_TRANSITION(DOWN,          RELEASE,          UP,               UP) \
    X_TRANSITION(DOWN,          LONGPRESS,        LONG_PRESS,       LONG_PRESS_START) \
    X_TRANSITION(LONG_PRESS,    RELEASE,          IDLE,             UP) \
    X_TRANSITION(UP,            TIMEOUT,          IDLE,             CLICK) \
    X_TRANSITION(UP,            PRESS,            DOUBLE_DOWN,      DOWN) \
    X_TRANSITION(DOUBLE_DOWN,   RELEASE,          IDLE,             DOUBLE_CLICK) \
    X_TRANSITION(DOUBLE_DOWN,   LONGPRESS,        LONG_PRESS,       LONG_PRESS_START)




/*---------------------------------------------- 不可修改参数 ----------------------------------------------*/
// 从X-Macros生成枚举
#define X_STATE(name, desc) KEY_STATE_##name,
#define X_EVENT(name, desc) KEY_EVT_##name,
#define X_ACTION(name, desc) KEY_ACT_##name,

typedef enum 
{
    X_KEY_STATE_TABLE
    KEY_STATE_COUNT

} KeyState;

typedef enum 
{
    X_KEY_EVENT_TABLE
    KEY_EVT_COUNT

} KeyEvent;

typedef enum 
{
    X_KEY_ACTION_TABLE
    KEY_ACT_COUNT

} KeyAction;

#undef X_STATE
#undef X_EVENT
#undef X_ACTION


// 按键ID
typedef uint8_t KeyID;

// 按键配置结构体（每个按键独立配置）
typedef struct {
    // 硬件配置
    GPIO_TypeDef* port;
    uint16_t pin;
    uint8_t active_level;      // 0:低电平有效, 1:高电平有效
    
    // 时间参数（单位ms）- 每个按键可以不同
    struct {
        uint16_t long_press;       // 长按判定时间
        uint16_t click_timeout;    // 单击超时时间
        uint16_t double_click_gap; // 双击间隔最大时间
        uint16_t long_repeat_rate;      // 长按重复触发速率（0=不重复）
    } timing;
    
    // 功能使能
    struct {
        uint8_t enable_click : 1;
        uint8_t enable_double_click : 1;
        uint8_t enable_long_press : 1;
        uint8_t enable_long_repeat : 1;
        uint8_t reserved : 4;  //保留
    } feature;
    

} KEY_Config_t;

// 按键句柄结构体
typedef struct {
    KEY_Config_t config;
    
    // 状态机
    KeyState state;
    uint32_t  state_enter_time;
    
    // 事件记录
    uint32_t last_press_time;
    uint32_t last_release_time;
    uint8_t click_count;
    
    // 动作回调函数表
    void (*action_cb[KEY_ACT_COUNT])(KeyID);
} KEY_t;


// 快速状态转移查找表
typedef struct {
    KeyState next_state;
    KeyAction action;
} StateTransition;


extern KEY_t key_handles[];



KeyID Key_Init(GPIO_TypeDef* port, uint16_t pin, uint8_t active_level); 
void Key_SetCallback(KeyID id, KeyAction action, void (*callback)(KeyID)); 
void Key_Process(KeyID id); 
void Key_ALL_Scan(void); 



#endif /* _KEY_H */
