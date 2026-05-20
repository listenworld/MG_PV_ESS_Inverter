#ifndef DROOP_H
#define DROOP_H

#include "main.h"
#include "arm_math.h"
#include "VSG.h"


typedef struct
{
    float wref;     //参考角速度
    float Uref;     //参考电压幅值
    float m;        //有功系数
    float n;        //无功系数

    float k;        //无功积分系数
    float K_Inte;   //无功积分累计

    float w;        //当前角速度
    float theta;    //当前角度
    float U;        //当前电压瞬时值

    //预同步环节
    float Kp;
    float Ki;
    float Inte;

    float Ts;       //周期时间
}DROOP_t;

void DROOP_Init(DROOP_t *droop,float Uref,float wref,float m,float n,float Kp,float Ki,float Ts);
float DROOP_Update(DROOP_t *droop,float Pref,float Pe,float Qref,float Qe,float delta_w);
float DROOP_Sync_Update(DROOP_t *droop,float UO_alpha,float UO_beta,float theta);

#endif /* Droop_H */
