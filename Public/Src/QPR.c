#include "QPR.h"

void QPR_Init(QPR_t *qpr,float Kp,float Kr,float Ts,float fc, float fo) 
{
    float temp = 0;
    
    qpr->Ts = Ts;
    qpr->Kp = Kp;
    qpr->Kr = Kr;
    qpr->wc = 2 * 3.1415926f * fc;
    qpr->wo = 2 * 3.1415926f * fo;

    temp = 4 + 4 * qpr->wc * qpr->Ts + qpr->wo * qpr->wo * qpr->Ts * qpr->Ts;

    qpr->A1 = (2 * qpr->wo * qpr->wo * qpr->Ts * qpr->Ts - 8) / temp;
    qpr->A2 = (qpr->wo * qpr->wo * qpr->Ts * qpr->Ts - 4 * qpr->wc * qpr->Ts + 4) / temp;
    qpr->B0 = (4 * qpr->Kr * qpr->wc * qpr->Ts) / temp;
}

float QPR_Update(QPR_t *qpr,float err)
{
	qpr->E = err;
	qpr->Y = qpr->B0 * (qpr->E - qpr->E_2) - qpr->A1 * qpr->Y_1 - qpr->A2 * qpr->Y_2;
	
    //更新历史值
	qpr->Y_2 = qpr->Y_1;
	qpr->Y_1 = qpr->Y;
	qpr->E_2 = qpr->E_1;
	qpr->E_1 = qpr->E;

	float out = qpr->E * qpr->Kp + qpr->Y;
	
	return out;
}

void PMR_Init(PMR_t *pmr)   
{
    QPR_Init(&pmr->fo,4.3128f,183.24f,0.00005f,0.5f, 50.0f);
    QPR_Init(&pmr->fo_3,0,120,0.00005f,0.5f, 150.0f);
    QPR_Init(&pmr->fo_5,0,90,0.00005f,0.5f, 250.0f);
    QPR_Init(&pmr->fo_7,0,70,0.00005f,0.5f, 350.0f);
    QPR_Init(&pmr->fo_9,0,50,0.00005f,0.5f, 450.0f);

}

float PMR_Update(PMR_t *pmr,float ref,float feedback)   
{
	float out_1 = QPR_Update(&pmr->fo,ref - feedback);
	float out_3 = QPR_Update(&pmr->fo_3,0 - feedback);
	float out_5 = QPR_Update(&pmr->fo_5,0 - feedback);
	float out_7 = QPR_Update(&pmr->fo_7,0 - feedback);
	float out_9 = QPR_Update(&pmr->fo_9,0 - feedback);
    
	
	return out_1 + out_3 + out_5 + out_7 + out_9;
}
