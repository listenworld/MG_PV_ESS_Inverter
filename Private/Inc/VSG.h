#ifndef _VSG_H
#define _VSG_H

#include "main.h"
#include "arm_math.h"
#include "PLL.h"
#include "Sample.h"

/* 虚拟同步发电机（VSG）配置 */
typedef struct 
{
    float Dp;           /* 阻尼系数 */   
    float J;            /* 转动惯量 */    
    float wn;           /* 自然频率的角速度 */   
    float tau_n;        /* 自然时间常数 τn = 1/ωn */     
    float Kf;           /* 有功比例系数 */    

    float E_1,E_2;
    float Y_1,Y_2;
    float A;
    float B;

    float w;            /* 角速度 (rad/s) */
    float theta;        /* 电角度 (rad) */
    float Ts;

} VSG_P_F_t;

typedef struct 
{
    float Uref_rms;     /* 参考电压有效值 */   
    float Kv;           /* 无功比例系数 */  
    float K;            /* 增益系数*/
    float Qn;           /* 额定无功功率 (Var) */
    float U_ref;        /* 参考电压 (V) */
    float E;           /* 输出电动势幅值 (V) */
    float E_Inte;      /* 电动势积分项 (V) */
    float Ts;


} VSG_Q_V_t;

// 虚拟阻抗结构体
typedef struct 
{
    float Rv;          // 虚拟电阻 (Ω)
    float Lv;          // 虚拟电感 (H)
    float U_drop;      // 虚拟压降
    float wo;          // 额定角速度

    SOGI_t  sogi;          //用于计算电流的SOGI

} VSG_VRL_t;

// 虚拟阻抗电压环结构体
typedef struct 
{
    float A1,B1;        // 差分方程系数

    float E,E_1;        //输入误差变量
    float Y,Y_1;        //输出变量

} VSG_VRL_V_t;

//虚拟功率同步结构体
typedef struct 
{
    float Pv;           // 有功虚拟功率

    float A1,B1;        // 差分方程系数
    float E,E_1;        //输入误差变量
    float Y,Y_1;        //输出变量

    float gain;         //增益系数

} VSG_PV_Sync_t;

//锁相环预同步结构体
typedef struct 
{
    float Kp;
    float Ki;
    float Inte;
    float Inte_max;
    float Ts;

} VSG_PLL_Sync_t;

/* VSG 句柄 */
typedef struct 
{
    VSG_P_F_t pf;
    VSG_Q_V_t qv;
    VSG_VRL_t vrl;
    VSG_PV_Sync_t pv_sync; 
    VSG_PLL_Sync_t pll_sync;

    VSG_VRL_V_t v;
    float sync_w;
    uint8_t Sync_finish_flag;       // 并网完成标志位
} VSG_t;


extern VSG_t vsg;



void VSG_Init(VSG_t *vsg,float Ts);

void VSG_P_F_Init(VSG_P_F_t *pf,float Dp, float J, float wn, float Kf,float Ts);
float VSG_P_F_Updata(VSG_t *vsg ,float Pref,float Pe,float sync_w);

void VSG_Q_V_Init(VSG_Q_V_t *qv,float Uref,float Kv, float K,float Ts);
float VSG_Q_V_Updata(VSG_t *vsg ,float Qref,float Qe,float Uo_rms);

void VSG_Pv_Sync_Init(VSG_PV_Sync_t *vp_s,float Rv, float Lv, float gain, float Ts);
float VSG_Pv_Update(VSG_PV_Sync_t *vp_s,float Ug,float Uo);

void VSG_PLL_Sync_Init(VSG_PLL_Sync_t *sync,float Kp,float Ki,float Inte_max,float Ts);
float VSG_PLL_Sync_Update(VSG_PLL_Sync_t * sync,float UO_alpha,float UO_beta,float UG_theta);

void VSG_VRL_Init(VSG_VRL_t *vrl, float Rv, float Lv,float fo);
float VSG_VRL_Update(VSG_VRL_t *vrl, SOGI_t *sogi, float Io);

void VSG_VRL_V_Init(VSG_VRL_V_t *v,float Rv, float Lv, float Ts);
float VSG_VRL_V_Update(VSG_VRL_V_t *v,float Uref,float Uo);

float VSG_Update(VSG_t *vsg, float rms_UO,float Pref,float Qref, float P_meas, float Q_meas,float sync_w);


#endif /* VSG_H */
