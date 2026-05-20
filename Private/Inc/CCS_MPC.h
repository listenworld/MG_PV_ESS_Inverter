#ifndef _CCS_MPC_H
#define _CCS_MPC_H

#include "main.h"

typedef struct
{
    float R;
    float L;
    float Ts;

    float U_g_k_1,U_g_k_2;
    float I_ref_k_1,I_ref_k_2;
    float U_g_pred_k1;
    float I_ref_pred_k2;

    float A,B,C,D;

    float Duty;

}CCS_MPC_t;


void CCS_MPC_Init(CCS_MPC_t * mpc,float R,float L,float Ts);
float CCS_MPC_Update(CCS_MPC_t *mpc,float I_ref,float IL,float Ug,float Udc);

#endif /* CCS_MPC_H */