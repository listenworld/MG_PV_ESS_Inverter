#include "stm32g4xx_hal.h"
#include "Scope.h"
#include "OLED.h"

// 硬件参数
#define OLED_WIDTH     128
#define OLED_HEIGHT    64
#define SAMPLE_FREQ    20000   // 采样中断频率(Hz)---Scope_Record函数所在中断_中断频率要高于(信号频率 * 每周期采样数)
#define TARGET_FREQ    50      // 目标信号频率(Hz)
#define ADC_MAX_VALUE  4095    // ADC最大输入值

// 波形参数
#define POINTS_PER_CYCLE 32    // 每周期采样点---建议为2的次幂
#define DISPLAY_CYCLES   2     // 显示周期数
#define TOTAL_POINTS     (POINTS_PER_CYCLE * DISPLAY_CYCLES)
#define WAVEFORM_COUNT   2     // 波形数量

// 刷新率控制
#define REFRESH_RATE    5      // 屏幕刷新率(Hz)
#define RATE_DIVIDER    (SAMPLE_FREQ / REFRESH_RATE)

// 双缓冲区设计
#define BUFFER_SIZE     TOTAL_POINTS
volatile int16_t vol_buf[2][WAVEFORM_COUNT * BUFFER_SIZE] = {0};
volatile uint8_t active_buf = 0;
volatile uint8_t buf_ready[2] = {0};

// 控制变量
volatile uint16_t count_rate = 0;
volatile uint16_t flag_rate = 0;
volatile uint8_t flag_scope = 0;

// 静态常量
static const uint16_t SAMPLE_INTERVAL = SAMPLE_FREQ / (TARGET_FREQ * POINTS_PER_CYCLE);
static const uint16_t MAX_SAMPLE_COUNT = SAMPLE_INTERVAL * TOTAL_POINTS;
static const uint8_t DRAW_STEP = (OLED_WIDTH + TOTAL_POINTS - 1) / TOTAL_POINTS;
// 数据到屏幕坐标的转换因子（预计算避免重复计算）
static const uint32_t SCALE_FACTOR = (uint32_t)(OLED_HEIGHT - 1) * 1024 / ADC_MAX_VALUE;

extern float debug1;

/**
 * @brief 中断采样函数，优化0-4095数据到屏幕坐标的映射
 */
void Scope_Record(uint16_t value1, uint16_t value2)
{
    static uint16_t count = 0;
    static uint16_t trigger_lock = 0;
    static uint16_t no_trigger_count = 0;

    // 刷新标志生成
    if (++count_rate >= RATE_DIVIDER)
    {
        count_rate = 0;
        flag_rate = 1;
    }

    // 触发超时机制
    if (!flag_scope)
    {
        if (++no_trigger_count > (SAMPLE_FREQ / TARGET_FREQ) * 3)
        {
            flag_scope = 1;
            no_trigger_count = 0;
        }
    }

    // 信号触发逻辑（以接近满量程为触发点）
    if (!flag_scope && !trigger_lock)
    {
        // 当信号接近最大值时触发（4095的90%）
        if (value1 > ADC_MAX_VALUE * 0.9f)
        {
            flag_scope = 1;
            trigger_lock = POINTS_PER_CYCLE / 2;
            no_trigger_count = 0;
        }
    }
    if (trigger_lock > 0) trigger_lock--;

    // 数据采样与双缓冲写入
    if (flag_scope)
    {
        if ((count % SAMPLE_INTERVAL) == 0)
        {
            uint16_t index = count / SAMPLE_INTERVAL;
            if (index < TOTAL_POINTS)
            {
                // 优化的坐标转换：0-4095映射到0-(OLED_HEIGHT-1)
                // 使用定点运算提高精度和速度
                int16_t y1 = (int16_t)((value1 * SCALE_FACTOR) >> 10);
                int16_t y2 = (int16_t)((value2 * SCALE_FACTOR) >> 10);
                
                // 翻转Y轴（使0对应屏幕底部，4095对应屏幕顶部）
                y1 = (OLED_HEIGHT - 1) - y1;
                y2 = (OLED_HEIGHT - 1) - y2;

                // 确保坐标在有效范围内（冗余保护）
                y1 = (y1 < 0) ? 0 : (y1 >= OLED_HEIGHT ? OLED_HEIGHT-1 : y1);
                y2 = (y2 < 0) ? 0 : (y2 >= OLED_HEIGHT ? OLED_HEIGHT-1 : y2);

                // 写入缓冲区
                vol_buf[active_buf][index] = y1;
                vol_buf[active_buf][index + BUFFER_SIZE] = y2;
            }
        }

        // 采样完成：切换缓冲区
        if (++count >= MAX_SAMPLE_COUNT)
        {
            count = 0;
            flag_scope = 0;
            buf_ready[active_buf] = 1;
            active_buf ^= 1;
            buf_ready[active_buf] = 0;
        }

    }
}

/**
 * @brief 主循环显示函数
 */
void Scope_Refresh(void)
{
    static uint8_t last_ready_buf = 0;

    if (flag_rate && buf_ready[last_ready_buf ^ 1])
    {
        last_ready_buf ^= 1;
        OLED_Clear();

        uint16_t last_x = 0;
        uint16_t last_y1 = vol_buf[last_ready_buf][0];
        uint16_t last_y2 = vol_buf[last_ready_buf][BUFFER_SIZE];

        for (uint16_t i = 1; i < TOTAL_POINTS; i++)
        {
            uint16_t x = i * DRAW_STEP;
            if (x >= OLED_WIDTH) break;

            uint16_t curr_y1 = vol_buf[last_ready_buf][i];
            uint16_t curr_y2 = vol_buf[last_ready_buf][i + BUFFER_SIZE];

            OLED_DrawLine(last_x, last_y1, x, curr_y1);
            OLED_DrawLine(last_x, last_y2, x, curr_y2);

            last_x = x;
            last_y1 = curr_y1;
            last_y2 = curr_y2;
        }

        OLED_Update();
        flag_rate = 0;
    }
}
