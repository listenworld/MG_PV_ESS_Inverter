#ifndef _PLL_H
#define _PLL_H

#include "main.h"
#include "arm_math.h"


//SOGI结构体
typedef struct
{
    float k;            //增益系数
    float wo;           //角速度
    float Ts;           //周期时间	
    float x;            //角速度乘周期时间

    float alpha;        //alhfa轴分量
    float beta;         //beta轴分量

}SOGI_t;



//SOGI_PLL结构体
typedef struct
{
    //SOGI结构体部分
    float k;            //增益系数
    float wo;           //角速度
    float Ts;           //周期时间	
    float x;            //角速度乘周期时间

    float alpha;        //alhfa轴分量
    float beta;         //beta轴分量

    //PLL结构体部分
    float q;            //q轴分量
    float w;           //角速度
    float theta;        //角度
	float f;						//频率

/********pi控制环*************/
    float kp;           //比例系数
    float ki;           //积分系数
    float err;          //当前误差
    float last_err;     //上次误差
    float delta_w;      //调节量
}SOGI_PLL_t;

typedef struct
{
    //SOGI结构体部分
    float wo;           //角速度
    float Ts;           //周期时间	

    float alpha;        //alhfa轴分量
    float beta;         //beta轴分量

    //PLL结构体部分
    float q;            //q轴分量
    float w;           //角速度
    float theta;        //角度
	float f;						//频率

/********pi控制环*************/
    float kp;           //比例系数
    float ki;           //积分系数
    float err;          //当前误差
    float last_err;     //上次误差
    float delta_w;      //调节量
}SSRF_PLL_t;


void SOGI_Init(SOGI_t *sogi,float fo,float k, float Ts);
void SOGI_Update(SOGI_t *sogi,float input);

void SOGI_PLL_Init(SOGI_PLL_t *sogi_pll,float fo,float k, float Ts);
void SOGI_PLL_Update(SOGI_PLL_t *sogi_pll,float input);
void SOGI_PLL_Frequency_Update(SOGI_PLL_t *sogi_pll);   

void SSRF_PLL_Init(SSRF_PLL_t *ssrf_pll,float fo, float Ts);
void SSRF_PLL_Update(SSRF_PLL_t *ssrf_pll,float a,float b,float c);
void SSRF_PLL_Frequency_Update(SSRF_PLL_t *ssrf_pll);   


void Park_Transform(float alpha, float beta, float theta, float* d, float* q);
void Invert_Park_Transform(float d, float q, float theta, float *alpha, float *beta);
void Clark_Transform(float a, float b, float c, float *alpha, float *beta);
void Inverse_Clarke_Transform(float alpha, float beta, float *a, float *b, float *c);





#endif

