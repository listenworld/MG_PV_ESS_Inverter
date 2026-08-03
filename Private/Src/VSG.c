#include "VSG.h"


void VSG_Init(VSG_t *vsg,float Ts)
{
    vsg->Sync_finish_flag = 0;

    /*VSG有功环初始化*/
    VSG_P_F_Init(&vsg->pf,5.0f,0.1f,2*PI*50,50,Ts);
    /*VSG无功环初始化*/
    VSG_Q_V_Init(&vsg->qv,24,5,3,Ts);

    /*VSG的PLL预同步初始化*/
    VSG_PLL_Sync_Init(&vsg->pll_sync,1.0f,0.1f,10,Ts);
    /*VSG的虚拟功率预同步初始化*/
    VSG_Pv_Sync_Init(&vsg->pv_sync,0.5f,0.001f,0.04f,Ts);

    /*VSG的虚拟阻抗初始化*/    
    VSG_VRL_Init(&vsg->vrl,1.0f,0.002f,50);
    SOGI_Init(&vsg->vrl.sogi,50.0f,1,Ts);

    /*VSG的虚拟阻抗1初始化*/
    VSG_VRL_V_Init(&vsg->v,1.0f,0.002f,Ts);
}

void VSG_P_F_Init(VSG_P_F_t *pf,float Dp, float J, float wn, float Kf,float Ts)
{
    pf->Dp = Dp;
    pf->J = J;
    pf->wn = wn;
    pf->Kf = Kf;
    pf->tau_n = 1.0f / wn;

    pf->E_1 = 0.0f;
    pf->E_2 = 0.0f;
    pf->Y_1 = 0.0f;
    pf->Y_2 = 0.0f;
    pf->A = (Ts * Dp - 2 * J)/(2 * J + Ts * Dp);
    pf->B = Ts / (2 * J + Ts * Dp);

    pf->w = 0.0f;
    pf->theta = 0.0f;

    pf->Ts = Ts;

}

float VSG_P_F_Updata(VSG_t *vsg ,float Pref,float Pe,float sync_w)
{
    vsg->pf.E_1 = ((vsg->pf.wn - vsg->pf.w) * vsg->pf.Kf + Pref - Pe) * vsg->pf.tau_n;

    vsg->pf.Y_1 = vsg->pf.B * (vsg->pf.E_1 + vsg->pf.E_2) - vsg->pf.A * vsg->pf.Y_2;

    vsg->pf.E_2 = vsg->pf.E_1;
    vsg->pf.Y_2 = vsg->pf.Y_1;

    vsg->pf.w = vsg->pf.Y_1 + vsg->pf.wn + sync_w;

    vsg->pf.theta += vsg->pf.w * vsg->pf.Ts;

    if (vsg->pf.theta > 2.0f * PI)
        vsg->pf.theta -= 2.0f * PI;    

    return vsg->pf.theta;
}

void VSG_Q_V_Init(VSG_Q_V_t *qv,float Uref,float Kv, float K,float Ts)
{
    qv->Uref_rms = Uref;
    qv->Kv = Kv;
    qv->K = K;
    qv->E = 0.0f;
    qv->E_Inte = 0.0f;  
    qv->Ts = Ts;


}

float VSG_Q_V_Updata(VSG_t *vsg ,float Qref,float Qe,float Uo_rms)
{
    float temp_1 = ((vsg->qv.Uref_rms - Uo_rms) * vsg->qv.Kv + Qref - Qe) * vsg->qv.K;
    vsg->qv.E_Inte += temp_1 * vsg->qv.Ts;

    vsg->qv.E = vsg->qv.E_Inte;

    if (vsg->qv.E >50)
    {
        vsg->qv.E = 50;
    }
    else if (vsg->qv.E < 0)
    {
        vsg->qv.E = 0;
    }

    return vsg->qv.E;
}

void VSG_Pv_Sync_Init(VSG_PV_Sync_t *vp_s,float Rv, float Lv, float gain, float Ts)
{
    vp_s->A1 = Ts/(2 * Lv + Rv * Ts);
    vp_s->B1 = (2 * Lv - Rv * Ts)/(2 * Lv + Rv * Ts);
    vp_s->E = 0.0f;
    vp_s->E_1 = 0.0f;
    vp_s->Y = 0.0f;
    vp_s->Y_1 = 0.0f;
    vp_s->Pv = 0.0f;
    vp_s->gain = gain;
}

float VSG_Pv_Update(VSG_PV_Sync_t *vp_s,float Ug,float Uo)
{
    // 虚拟功率同步逻辑实现
    vp_s->E = Ug - Uo;

    vp_s->Y = vp_s->A1 * (vp_s->E + vp_s->E_1) + vp_s->B1 * vp_s->Y_1;
    
    vp_s->E_1 = vp_s->E;
    vp_s->Y_1 = vp_s->Y;

    vp_s->Pv = vp_s->Y * Uo * vp_s->gain;
    return vp_s->Pv;
}

void VSG_PLL_Sync_Init(VSG_PLL_Sync_t *sync,float Kp,float Ki,float Inte_max,float Ts)
{
    sync->Kp = Kp;
    sync->Ki = Ki;
    sync->Inte = 0;
    sync->Inte_max = Inte_max;
    sync->Ts = Ts;
}

float VSG_PLL_Sync_Update(VSG_PLL_Sync_t * sync,float UO_alpha,float UO_beta,float UG_theta)
{
    float cos_theta = arm_cos_f32(UG_theta);
    float sin_theta = arm_sin_f32(UG_theta);

    float q = UO_alpha * cos_theta + UO_beta * sin_theta;

    float err = 0 - q;
    sync->Inte += err * sync->Ts;

    if(sync->Inte > sync->Inte_max) sync->Inte = sync->Inte_max;
    else if(sync->Inte < -sync->Inte_max) sync->Inte = -sync->Inte_max;

    float out = sync->Kp * err + sync->Ki * sync->Inte;
	
    return out;
}

void VSG_VRL_Init(VSG_VRL_t *vrl, float Rv, float Lv,float fo)
{
    // 初始化虚拟阻抗参数
    vrl->Rv = Rv;
    vrl->Lv = Lv;
    vrl->U_drop = 0.0f;
    vrl->wo = 2 * PI * fo;
}

float VSG_VRL_Update(VSG_VRL_t *vrl, SOGI_t *sogi, float Io)
{
    // 更新虚拟阻抗参数
    SOGI_Update(sogi, Io);
    vrl->U_drop = vrl->Rv * Io - vrl->Lv * sogi->beta * vrl->wo;

    return vrl->U_drop;
}

void VSG_VRL_V_Init(VSG_VRL_V_t *v,float Rv, float Lv, float Ts)
{
    v->A1 = Ts/(2 * Lv + Rv * Ts);
    v->B1 = (2 * Lv - Rv * Ts)/(2 * Lv + Rv * Ts);
    v->E = 0.0f;
    v->E_1 = 0.0f;
    v->Y = 0.0f;
    v->Y_1 = 0.0f;
}

float VSG_VRL_V_Update(VSG_VRL_V_t *v,float Uref,float Uo)
{
    // 虚拟功率同步逻辑实现
    v->E = Uref - Uo;

    v->Y = v->A1 * (v->E + v->E_1) + v->B1 * v->Y_1;
    
    v->E_1 = v->E;
    v->Y_1 = v->Y;

    return v->Y;
}

float VSG_Update(VSG_t *vsg, float rms_UO,float Pref,float Qref, float P_meas, float Q_meas,float sync_w)
{

    // 有功功率控制
    VSG_P_F_Updata(vsg,Pref,P_meas,sync_w);
    // 无功功率控制
    VSG_Q_V_Updata(vsg,Qref,Q_meas,rms_UO);
    // 更新瞬时电动势参考值
    return vsg->qv.E * arm_sin_f32(vsg->pf.theta);
    
}






