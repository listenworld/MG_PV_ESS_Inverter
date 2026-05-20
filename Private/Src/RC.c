#include "RC.h"

// 初始化重复控制器
void RC_Init(RC_S *rc_s, int N, int K, float Kr, float Q, float max_out) 
{
  
    rc_s->N = N;
    rc_s->K = K;
    rc_s->Kr = Kr;
    rc_s->Q = Q;
    rc_s->max_output = max_out;
    rc_s->index = 0;
    
}


// 执行重复控制计算
float RC_Update(RC_S *rc_s, float err) 
{
    int current_idx = rc_s->index;
    
    // ===== 1. 计算历史数据索引 =====
    // y(m-N) 的索引：就是 current_idx
    int n_index = current_idx;
    
    // e(m-N+K) 的索引：从 y(m-N) 往后推K个采样
    // 注意：往后推是减法！因为缓冲区是循环的
    int k_index = (current_idx - rc_s->K + rc_s->N) % rc_s->N;
    
    // ===== 2. 重复控制核心公式 =====
    float y_current = rc_s->Q * rc_s->buf_y[n_index] + rc_s->Kr * rc_s->buf_e[k_index];
    
    // ===== 3. 限幅 =====
    if (y_current > rc_s->max_output) 
        y_current = rc_s->max_output;
    else if (y_current < -rc_s->max_output) 
        y_current = -rc_s->max_output;
    
    // ===== 4. 存储当前值 =====
    rc_s->buf_e[current_idx] = err;
    rc_s->buf_y[current_idx] = y_current;
    
    // ===== 5. 更新索引 =====
    rc_s->index = (current_idx + 1) % rc_s->N;
    
    return y_current;
}