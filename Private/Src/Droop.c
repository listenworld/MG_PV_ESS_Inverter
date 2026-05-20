#include "Droop.h"


void DROOP_Init(DROOP_t *droop,float Uref,float wref,float m,float n,float Kp,float Ki,float Ts)
{
    droop->Uref = Uref;
    droop->wref = wref;
    droop->m = m;
    droop->n = n;

    droop->k = 0.1f;
    droop->K_Inte = 0;


    droop->Kp = Kp;
    droop->Ki = Ki;
    droop->Inte = 0;

    droop->w = 0;
    droop->theta = 0;
    droop->U = 0;
    droop->Ts = Ts;

}


float DROOP_Update(DROOP_t *droop,float Pref,float Pe,float Qref,float Qe,float delta_w)
{
    droop->w = ((Pref - Pe) * droop->m +droop->wref + delta_w);

    droop->theta += droop->w * droop->Ts;

    if (droop->theta > 2.0f * PI)
        droop->theta -= 2.0f * PI;   
    
    float err = Qref - Qe;
    if(vsg.Sync_finish_flag == 1)
        droop->K_Inte += err * droop->Ts;

    droop->U = (err * droop->n + droop->k * droop->K_Inte + droop->Uref) * arm_sin_f32(droop->theta);
    
    return droop->U;
}

float DROOP_Sync_Update(DROOP_t *droop,float UO_alpha,float UO_beta,float theta)
{
    float cos_theta = arm_cos_f32(theta);
    float sin_theta = arm_sin_f32(theta);

    float q = UO_alpha * cos_theta + UO_beta * sin_theta;

    float err = 0 - q;
    droop->Inte += err * droop->Ts;

    if(droop->Inte > 10) droop->Inte = 10;
    else if(droop->Inte < -10) droop->Inte = -10;


    float out = droop->Kp * err + droop->Ki * droop->Inte;
	
    return out;
}
