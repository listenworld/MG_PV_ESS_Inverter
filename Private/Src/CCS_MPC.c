#include "CCS_MPC.h"


void CCS_MPC_Init(CCS_MPC_t * mpc,float R,float L,float Ts)
{
    mpc->R = R;
    mpc->L = L;
    mpc->Ts = Ts;

    mpc->A = 1 - (R * Ts) / L;
    mpc->B = Ts / L;

    mpc->U_g_k_1 = 0.0f;
    mpc->U_g_k_2 = 0.0f;
    mpc->U_g_pred_k1 = 0.0f;

    mpc->I_ref_k_1 = 0.0f;
    mpc->I_ref_k_2 = 0.0f;
    mpc->I_ref_pred_k2 = 0.0f;

    mpc->C = 0;
    mpc->D = 0;
    mpc->Duty = 0;
}

float CCS_MPC_Update(CCS_MPC_t *mpc,float I_ref,float IL,float Ug,float Udc)
{
    mpc->U_g_pred_k1 = 3 * (Ug - mpc->U_g_k_1) + mpc->U_g_k_2;

    mpc->I_ref_pred_k2 = 6 * I_ref - 8 * mpc->I_ref_k_1 + 3 * mpc->I_ref_k_2;

    mpc->C = mpc->A * mpc->A * IL - mpc->A * mpc->B * Ug - mpc->B * mpc->U_g_pred_k1;

    mpc->D = mpc->B * (mpc->A + 1) * Udc;

    mpc->Duty = (mpc->I_ref_pred_k2 - mpc->C) / mpc->D;

    mpc->U_g_k_2 = mpc->U_g_k_1;
    mpc->U_g_k_1 = Ug;

    mpc->I_ref_k_2 = mpc->I_ref_k_1;
    mpc->I_ref_k_1 = I_ref;
    
    if(mpc->Duty>1)mpc->Duty =1;
    if(mpc->Duty<-1)mpc->Duty =-1;

    return mpc->Duty;
}

