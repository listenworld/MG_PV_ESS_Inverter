#include "PQ.h"

void PQ_Init(PQ_t *pq,float k,float fo,float fc,float Ts)
{
    pq->state.P = 0;
    pq->state.Q = 0;
    pq->state.S = 0;
    pq->state.PF = 0;

    SOGI_Init(&pq->sogi_U,fo,1,Ts);
    SOGI_Init(&pq->sogi_I,fo,1,Ts);

    LPF_1st_Init(&pq->lpf_1st_P,fc,Ts,0);
    LPF_1st_Init(&pq->lpf_1st_Q,fc,Ts,0);
}

void PQ_Update(PQ_t *pq,float U_ac,float I_ac)
{
    SOGI_Update(&pq->sogi_U, U_ac);
    SOGI_Update(&pq->sogi_I, I_ac);

    float temp_P = (pq->sogi_U.alpha * pq->sogi_I.alpha + pq->sogi_U.beta * pq->sogi_I.beta) * 0.5f;
    float temp_Q = (pq->sogi_U.beta * pq->sogi_I.alpha - pq->sogi_U.alpha * pq->sogi_I.beta) * 0.5f;

    // 有功功率低通滤波
    pq->state.P = LPF_1st_update(&pq->lpf_1st_P, temp_P);
    // 无功功率低通滤波
    pq->state.Q = LPF_1st_update(&pq->lpf_1st_Q, temp_Q);

}

void PQ_S_Update(PQ_t *pq)
{
    arm_sqrt_f32(pq->state.P * pq->state.P + pq->state.Q * pq->state.Q, &pq->state.S);
}

void PQ_PF_Update(PQ_t *pq)
{
    if (pq->state.S != 0)
    {
        pq->state.PF = pq->state.P / pq->state.S;
    }
    else
    {
        pq->state.PF = 0;
    }
}
