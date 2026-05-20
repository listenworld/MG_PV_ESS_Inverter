#ifndef _RC_H
#define _RC_H

#include "main.h"

#define RC_BUFFER_SIZE  400


// 重复控制器配置结构体
typedef struct 
{
    uint16_t N;           // 基波周期的采样点数
    uint16_t K;           // 相位补偿参数（0 ≤ K < N）
    float Kr;             // 重复控制增益（0.5-1.0）
    float Q;              // 遗忘因子/滤波器系数（0.9-0.99）
    float buf_y[RC_BUFFER_SIZE];         // 输出历史缓冲区
    float buf_e[RC_BUFFER_SIZE];         // 误差历史缓冲区
    uint16_t index;       // 当前缓冲区索引
    float max_output;     // 输出限幅值
} RC_S;


void RC_Init(RC_S *rc_s, int N, int K, float Kr, float Q, float max_out); 
float RC_Update(RC_S *rc_s, float err); 



#endif
