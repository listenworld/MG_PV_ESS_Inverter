#ifndef _QPR_H
#define _QPR_H

#include "main.h"


typedef struct
{
    float Kp;					//比例系数
    float Kr;					//谐振系数
    float wo;					//谐振频率
    float wc;					//谐振带宽
    float Ts;					//采样时间
    float A1, A2, B0;		    //差分系数
    float Y, Y_1, Y_2;		    //输出变量
    float E, E_1, E_2;		    //输入误差变量
} QPR_t;

/*3-5-7次谐波抑制*/
typedef struct
{
    QPR_t fo;                     //基波
    QPR_t fo_3;                   //3次谐波
    QPR_t fo_5;                   //5次谐波
    QPR_t fo_7;                   //7次谐波
    QPR_t fo_9;                   //9次谐波
} PMR_t;

void QPR_Init(QPR_t *qpr,float Kp,float Kr,float Ts,float fc, float fo);
float QPR_Update(QPR_t *qpr,float err);

void PMR_Init(PMR_t *pmr);  
float PMR_Update(PMR_t *pmr,float ref,float feedback);  

#endif
