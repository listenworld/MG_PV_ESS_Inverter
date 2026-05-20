#ifndef INC_PID_H_
#define INC_PID_H_

#include "main.h"


typedef struct 
{
    float Kp;           // 比例系数
    float Ki;
    float Inte;
    
    // 限幅参数
    float inte_min;    // 积分最小值
    float inte_max;    // 积分最大值
    float output_min;   // 输出最小值
    float output_max;   // 输出最大值
    
} PI_Position_t;

typedef struct 
{  
    // 离散化系数
    float A1,A2;        // 当前误差系数
    
    // 状态变量
    float E_1,E_2;      // 上一时刻误差
    float Y;    		// 当前时刻输出
    
    // 限幅参数
    float delta_output_max;   // 输出增量最大值
    
} PI_Incremental_t;


void PI_Position_Init(PI_Position_t *pi, float Kp, float Ki, float Ts, 
             float inte_min, float inte_max, float output_min, float output_max);
float PI_Position_Update(PI_Position_t *pi, float err);

void PI_Incremental_Init(PI_Incremental_t *pi, float Kp, float Ki, float Ts, float delta_output_max); 
float PI_Incremental_Update(PI_Incremental_t *pi, float err);


#endif 

