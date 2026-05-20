#include "PID.h"


/**
 * @brief 初始化PI控制器
 * @param pi PI控制器结构体指针
 * @param Kp 比例系数
 * @param Ki 积分系数
 * @param Ts 采样时间 [s]
 * @param output_min 输出最小值
 * @param output_max 输出最大值
 */
void PI_Position_Init(PI_Position_t *pi, float Kp, float Ki, float Ts, 
             float inte_min, float inte_max, float output_min, float output_max) 
{
    pi->Kp = Kp;
    pi->Ki = Ki * Ts;
    
    pi->Inte = 0;

    // 设置限幅
    pi->inte_min = inte_min;
    pi->inte_max = inte_max;
    pi->output_min = output_min;
    pi->output_max = output_max;

}

/**
 * @brief 更新PI控制器计算
 * @param pi PI控制器结构体指针
 * @param err 当前误差
 * @return PI控制器输出
 */
float PI_Position_Update(PI_Position_t *pi, float err)
{
    pi->Inte += pi->Ki * err;
    
    // 积分限幅
    if (pi->Inte > pi->inte_max) 
	{
        pi->Inte = pi->inte_max;
    } 
    else if(pi->Inte < pi->inte_min) 
	{
        pi->Inte = pi->inte_min;
    }
    

    // 计算最终输出
    float output = pi->Inte + pi->Kp * err;
    // 输出限幅
    if (output > pi->output_max) 
    {
        output = pi->output_max;
    } 
    else if(output < pi->output_min) 
    {
        output = pi->output_min;
    }

    return output;
}


void PI_Incremental_Init(PI_Incremental_t *pi, float Kp, float Ki, float Ts, float delta_output_max) 
{
    
    pi->A1 = Kp;
    pi->A2 = Ki * Ts / 2.0f;
    
    // 初始化状态
    pi->E_1 = 0.0f;
    pi->E_2 = 0.0f;
    pi->Y = 0.0f;
    
    // 设置限幅
    pi->delta_output_max = delta_output_max;
}

float PI_Incremental_Update(PI_Incremental_t *pi, float err)
{
    pi->E_1 = err;
    // 使用双线性变换的差分方程:
    pi->Y = pi->A1 * (pi->E_1 - pi->E_2) + pi->A2 * (pi->E_1 + pi->E_2);
    
    // 更新状态变量
    pi->E_2 = pi->E_1;


    // 输出增量限幅
    if (pi->Y > pi->delta_output_max) 
    {
        pi->Y = pi->delta_output_max;
    } 
    else if(pi->Y < -pi->delta_output_max) 
    {
        pi->Y = -pi->delta_output_max;
    }

    return pi->Y;
}
