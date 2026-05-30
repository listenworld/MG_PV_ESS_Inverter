#ifndef _PQ_H
#define _PQ_H

#include "main.h"
#include "arm_math.h"
#include "Sample.h"
#include "PLL.h"

typedef struct
{
    float P;		        //有功功率
    float Q;			    //无功功率
    float S;                //视在功率
    float PF;               //功率因数
}PQ_State_t;

//交流功率结构体
typedef struct
{
    PQ_State_t state;       //有功、无功、视在功率及功率因数

    SOGI_t sogi_U;            //电压SOGI
    SOGI_t sogi_I;            //电流SOGI    

    LPF_1st lpf_1st_P;      //有功低通滤波器
    LPF_1st lpf_1st_Q;      //无功低通滤波器

}PQ_t;


void PQ_Init(PQ_t *pq,float k,float fo,float fc,float Ts);
void PQ_Update(PQ_t *pq,float U_ac,float I_ac);
void PQ_S_Update(PQ_t *pq);
void PQ_PF_Update(PQ_t *pq);

#endif
