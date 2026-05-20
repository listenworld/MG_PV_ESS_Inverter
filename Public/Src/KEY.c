/**
  ******************************************************************************
  * @file    KEY.c
  * @brief   多功能按键实现
  * @version V1.2
  * @author lilang
  * @create  2023-12-15
  * @update	 2026-01-31
  ******************************************************************************
  * @attention		
  *   v1.0 (2023-12-15)
  *     - 实现基础按键功能（单击）
  * 
  *   v1.1 (2024-06-01)
  *     - 改成定时器触发扫描方式，提高按键响应速度和稳定性
  * 
  *   v1.2 (2026-01-31)
  *     - 全部重写，改成状态机方式实现，使用表驱动结构，支持多种按键事件（单击、双击、长按等），
  *       并支持每个按键独立配置参数和回调函数。
  *
  * 创建者: lilang
  * 维护者: lilang
  * 
  * 依赖库: 
  *     无
  * 
  ******************************************************************************
  */
#include "KEY.h"




// 全局按键数组
KEY_t key_handles[KEY_MAX_COUNT] ={0};
static uint8_t key_used[KEY_MAX_COUNT] = {0};
static uint8_t key_count = 0;

// 从X-Macros生成状态转移表
#define X_TRANSITION(cur, evt, next, act) \
    {KEY_STATE_##cur, KEY_EVT_##evt, KEY_STATE_##next, KEY_ACT_##act},


static const struct {
    KeyState cur_state;
    KeyEvent event;
    KeyState next_state;
    KeyAction action;
} state_transitions[] = {
    X_KEY_TRANSITION_TABLE
    {KEY_STATE_COUNT, KEY_EVT_NONE, KEY_STATE_COUNT, KEY_ACT_NONE}  // 结束标记
};

#undef X_TRANSITION


// 快速查找表
static KeyState next_state_map[KEY_STATE_COUNT][KEY_EVT_COUNT];     //通过此表定位下一个状态
static KeyAction action_map[KEY_STATE_COUNT][KEY_EVT_COUNT];        //通过此表定位动作ID
static uint8_t map_initialized = 0;

// 状态名称查找表
#define X_STATE(name, desc) desc,
static const char* state_names[] = {
    X_KEY_STATE_TABLE
};
#undef X_STATE

// 动作名称查找表
#define X_ACTION(name, desc) desc,
static const char* action_names[] = {
    X_KEY_ACTION_TABLE
};
#undef X_ACTION



static void Init_State_map(void) 
{
    if (map_initialized == 1) return;
    
    // 安全初始化：将所有位置设为无效状态
    for (int s = 0; s < KEY_STATE_COUNT; s++) 
    {
        for (int e = 0; e < KEY_EVT_COUNT; e++) 
        {
            next_state_map[s][e] = KEY_STATE_COUNT;
            action_map[s][e] = KEY_ACT_NONE;
        }
    }
    
    // 用有效数据覆盖部分位置
    for (int i = 0; i < sizeof(state_transitions)/sizeof(state_transitions[0]); i++) 
    {
        if (state_transitions[i].cur_state == KEY_STATE_COUNT) break;
        
        next_state_map[state_transitions[i].cur_state][state_transitions[i].event] = state_transitions[i].next_state;
        action_map[state_transitions[i].cur_state][state_transitions[i].event] = state_transitions[i].action;
    }
    
    map_initialized = 1;
}


// 获取系统时间
static inline uint32_t KEY_Get_tick(void) 
{
    return HAL_GetTick();
}


// 读取稳定状态
static uint8_t read_stable_state(const KEY_t* key) 
{
    if (!key->config.port) return 0xFF;
    
    GPIO_PinState pin_state = (HAL_GPIO_ReadPin(key->config.port, key->config.pin) == GPIO_PIN_SET);

    // active_level=1时取反，active_level=0时保持
    return pin_state ^ (key->config.active_level ^ 1);
}

// 生成事件
static KeyEvent generate_event(KEY_t* key) 
{
    uint32_t now = KEY_Get_tick();
    uint32_t state_duration = now - key->state_enter_time;
    uint8_t stable_state = read_stable_state(key);
    
    switch (key->state) 
    {
        case KEY_STATE_IDLE:
            if (stable_state == 1) 
            {
                return KEY_EVT_PRESS;
            }
            break;
            
        case KEY_STATE_DOWN:
            if (stable_state == 0) 
            {
                return KEY_EVT_RELEASE;
            } 
            else if (state_duration >= key->config.timing.long_press) 
            {
                return KEY_EVT_LONGPRESS;
            }
            break;
            
        case KEY_STATE_UP:
            if (stable_state == 1) 
            {
                return KEY_EVT_PRESS;
            } 
            else if (state_duration >= key->config.timing.click_timeout) 
            {
                return KEY_EVT_TIMEOUT;
            }
            break;
            
        case KEY_STATE_DOUBLE_DOWN:
            if (stable_state == 0) 
            {
                return KEY_EVT_RELEASE;
            } 
            else if (state_duration >= key->config.timing.long_press) 
            {
                return KEY_EVT_LONGPRESS;
            }
            break;
            
        case KEY_STATE_LONG_PRESS:
            if (stable_state == 0) 
            {
                return KEY_EVT_RELEASE;
            }
            break;
            
        default:
            break;
    }
    
    return KEY_EVT_NONE;
}

// 执行动作回调函数
static void execute_action(KeyID id, KeyAction action) 
{
    KEY_t* key = &key_handles[id];
    
    //如果存在回调函数则调用
    if (action < KEY_ACT_COUNT && key->action_cb[action]) 
    {
        key->action_cb[action](id);
    }
}


KeyID Key_Init(GPIO_TypeDef* port, uint16_t pin, uint8_t active_level) 
{
    if (key_count >= KEY_MAX_COUNT) return 0xFF;
    
    // 初始化状态转移表
    Init_State_map();

    // 查找空闲位置
    KeyID id = 0;
    for (; id < KEY_MAX_COUNT; id++) 
    {
        if (!key_used[id]) break;
    }
    if (id == KEY_MAX_COUNT) return 0xFF; // 未找到空闲位置
    
    KEY_t* key = &key_handles[id];
    
    // 设置port和pin
    key->config.port = port;
    key->config.pin = pin;
    key->config.active_level = active_level;  
    
    // 默认配置（可调整）
    
    // 默认时序参数（单位：ms）
    key->config.timing.long_press = 500;        // 长按500ms
    key->config.timing.click_timeout = 200;      // 单击超时200ms
    key->config.timing.double_click_gap = 300;   // 双击间隔300ms
    key->config.timing.long_repeat_rate = 150;   // 连击速率200ms
    
    // 默认功能配置
    key->config.feature.enable_click = 1;        // 启用单击
    key->config.feature.enable_double_click = 1; // 启用双击
    key->config.feature.enable_long_press = 1;   // 启用长按
    key->config.feature.enable_long_repeat = 1;  // 启用连击
    
    // 初始化状态机
    key->state = KEY_STATE_IDLE;
    key->state_enter_time = KEY_Get_tick();
    
    // 初始化时间记录
    key->last_press_time = 0;
    key->last_release_time = 0;
    key->click_count = 0;
    

    
    key_used[id] = 1;
    key_count++;
    
    return id;
}


// 设置回调函数
void Key_SetCallback(KeyID id, KeyAction action, void (*callback)(KeyID)) 
{
    if (id >= KEY_MAX_COUNT || !key_used[id]) return;
    
    KEY_t* key = &key_handles[id];
    if (action < KEY_ACT_COUNT) 
    {
        key->action_cb[action] = callback;
    }
}


// 处理单个按键
void Key_Process(KeyID id) 
{
    if (id >= KEY_MAX_COUNT || !key_used[id]) return;
    
    KEY_t* key = &key_handles[id];
    uint32_t now = KEY_Get_tick();
    
    // 生成事件
    KeyEvent event = generate_event(key);

    // 无事件时检查长按保持
    if (event == KEY_EVT_NONE) 
    {
        // 检查长按重复
        if (key->state == KEY_STATE_LONG_PRESS && 
            key->config.feature.enable_long_repeat &&
            key->config.timing.long_repeat_rate > 0) 
        {
            
            uint32_t repeat_duration = now - key->state_enter_time;
            if (repeat_duration >= key->config.timing.long_repeat_rate) 
            {
                execute_action(id, KEY_ACT_LONG_PRESS_HOLD);
                key->state_enter_time = now;  // 重置计时
            }
        }
        return;
    }
    
    // 使用查找表进行状态转移
    KeyState next_state = next_state_map[key->state][event];
    KeyAction action = action_map[key->state][event];
    
    // 检查是否是有效转移
    if (next_state != KEY_STATE_COUNT) 
    {
        // 执行动作
        if (action != KEY_ACT_NONE) 
        {
            // 检查功能是否启用
            uint8_t allow_action = 1;
            
            switch (action) {
                case KEY_ACT_CLICK:
                    allow_action = key->config.feature.enable_click;
                    break;
                case KEY_ACT_DOUBLE_CLICK:
                    allow_action = key->config.feature.enable_double_click;
                    break;
                case KEY_ACT_LONG_PRESS_START:
                    allow_action = key->config.feature.enable_long_press;
                    break;
                default:
                    break;
            }
            
            if (allow_action) 
            {
                execute_action(id, action);
            }
        }
        
        // 更新状态
        key->state = next_state;
        key->state_enter_time = now;
        
        // 记录时间信息
        if (event == KEY_EVT_PRESS) 
        {
            key->last_press_time = now;
            key->click_count++;
        } 
        else if (event == KEY_EVT_RELEASE) 
        {
            key->last_release_time = now;
        }
    }
}

// 处理所有按键
void Key_ALL_Scan(void) 
{
    for (KeyID i = 0; i < KEY_MAX_COUNT; i++) 
    {
        if (key_used[i]) 
        {
            Key_Process(i);
        }
    }
}





// 状态查询函数--暂时未使用
KeyState Key_GetState(KeyID id) 
{
    if (id >= KEY_MAX_COUNT || !key_used[id]) return KEY_STATE_COUNT;
    return key_handles[id].state;
}

uint8_t Key_IsPressed(KeyID id) 
{
    if (id >= KEY_MAX_COUNT || !key_used[id]) return 0;
    KeyState state = key_handles[id].state;
    return (state == KEY_STATE_DOWN || state == KEY_STATE_DOUBLE_DOWN || state == KEY_STATE_LONG_PRESS);
}

uint8_t Key_IsLongPress(KeyID id) 
{
    if (id >= KEY_MAX_COUNT || !key_used[id]) return 0;
    return (key_handles[id].state == KEY_STATE_LONG_PRESS);
}

const char* Key_GetStateName(KeyID id) 
{
    if (id >= KEY_MAX_COUNT || !key_used[id]) return "INVALID";
    KeyState state = key_handles[id].state;
    return (state < KEY_STATE_COUNT) ? state_names[state] : "UNKNOWN";
}

const char* Key_GetActionName(KeyAction action) 
{
    return (action < KEY_ACT_COUNT) ? action_names[action] : "UNKNOWN";
}