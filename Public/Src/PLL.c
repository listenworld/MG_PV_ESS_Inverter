#include "PLL.h"


//SOGI二阶广义积分器
void SOGI_Init(SOGI_t *sogi,float fo,float k, float Ts)
{
    sogi->k = k;
    sogi->wo = 2.0f * 3.141592f * fo;
    sogi->Ts = Ts;

	sogi->x = sogi->wo * sogi->Ts;

    sogi->alpha = 0.0f;
    sogi->beta = 0.0f;

}

void SOGI_Update(SOGI_t *sogi,float input)
{
	// alpha 超前 beta 90度
    sogi->alpha += ((input - sogi->alpha)* sogi->k - sogi->beta) * sogi->x;
    sogi->beta += sogi->alpha * sogi->x;
}



void SOGI_PLL_Init(SOGI_PLL_t *sogi_pll,float fo,float k, float Ts)	
{
	//SOGI初始化
    sogi_pll->k = k;
    sogi_pll->wo = 2.0f * 3.141592f * fo;
    sogi_pll->Ts = Ts;

	sogi_pll->x = sogi_pll->wo * sogi_pll->Ts;

    sogi_pll->alpha = 0.0f;
    sogi_pll->beta = 0.0f;


	//PLL锁相环初始化
	sogi_pll->q = 0.0f;

	sogi_pll->w = 2.0f * fo * 3.141592f;
	sogi_pll->theta = 0.0f;
	sogi_pll->f = 0.0f;
	sogi_pll->Ts = Ts;

	sogi_pll->kp = 0.8f;
	sogi_pll->ki = 100.0f;
	sogi_pll->err = 0.0f;
	sogi_pll->last_err = 0.0f;
	sogi_pll->delta_w = 0.0f;
}


void SOGI_PLL_Update(SOGI_PLL_t *sogi_pll,float input)	
{
	// alpha 超前 beta 90度
    sogi_pll->alpha += ((input - sogi_pll->alpha)* sogi_pll->k - sogi_pll->beta) * sogi_pll->x;
    sogi_pll->beta += sogi_pll->alpha * sogi_pll->x;

    float cos_theta = arm_cos_f32(sogi_pll->theta);
    float sin_theta = arm_sin_f32(sogi_pll->theta);

    sogi_pll->q = sogi_pll->alpha * cos_theta + sogi_pll->beta * sin_theta;
	
	//误差计算
    sogi_pll->err = 0 - sogi_pll->q;


	//增量式pi
	sogi_pll->delta_w = sogi_pll->kp * sogi_pll->err + sogi_pll->ki * (sogi_pll->err-sogi_pll->last_err);
	sogi_pll->w = sogi_pll->wo - sogi_pll->delta_w;
		
	//角速度限幅-即限制频率(45Hz~55Hz)
    if(sogi_pll->w >= 345.575191885f) sogi_pll->w = 345.575191885f;
    if(sogi_pll->w <= 282.743338815f)  sogi_pll->w = 282.743338815f;
    sogi_pll->last_err = sogi_pll->err;
    sogi_pll->theta += sogi_pll->w * sogi_pll->Ts;
    //角度周期性变化
    if(sogi_pll->theta > 6.283185307f)    sogi_pll->theta -=6.283185307f;
}

void SOGI_PLL_Frequency_Update(SOGI_PLL_t *sogi_pll)		
{
	//sogi->f = sogi->w/(2*PI);
	sogi_pll->f = sogi_pll->w*0.159154945806786f;
}



void SSRF_PLL_Init(SSRF_PLL_t *ssrf_pll,float fo, float Ts)	
{
	//SOGI初始化
    ssrf_pll->wo = 2.0f * 3.141592f * fo;
    ssrf_pll->Ts = Ts;

    ssrf_pll->alpha = 0.0f;
    ssrf_pll->beta = 0.0f;


	//PLL锁相环初始化
	ssrf_pll->q = 0.0f;

	ssrf_pll->w = 2.0f * fo * 3.141592f;
	ssrf_pll->theta = 0.0f;
	ssrf_pll->f = 0.0f;
	ssrf_pll->Ts = Ts;

	ssrf_pll->kp = 0.8f;
	ssrf_pll->ki = 100.0f;
	ssrf_pll->err = 0.0f;
	ssrf_pll->last_err = 0.0f;
	ssrf_pll->delta_w = 0.0f;

}


void SSRF_PLL_Update(SSRF_PLL_t *ssrf_pll,float a,float b,float c)
{
	Clark_Transform(a,b,c,&ssrf_pll->alpha,&ssrf_pll->beta);

    float cos_theta = arm_cos_f32(ssrf_pll->theta);
    float sin_theta = arm_sin_f32(ssrf_pll->theta);

    ssrf_pll->q = ssrf_pll->alpha * cos_theta + ssrf_pll->beta * sin_theta;
	
	//误差计算
    ssrf_pll->err = 0 - ssrf_pll->q;


	//增量式pi
	ssrf_pll->delta_w = ssrf_pll->kp * ssrf_pll->err + ssrf_pll->ki * (ssrf_pll->err-ssrf_pll->last_err);
	ssrf_pll->w = ssrf_pll->wo - ssrf_pll->delta_w;
		
	//角速度限幅-即限制频率(40Hz~60Hz)
    if(ssrf_pll->w >= 376.575191885f) ssrf_pll->w = 376.575191885f;
    if(ssrf_pll->w <= 251.743338815f)  ssrf_pll->w = 251.743338815f;
    ssrf_pll->last_err = ssrf_pll->err;
    ssrf_pll->theta += ssrf_pll->w * ssrf_pll->Ts;
    //角度周期性变化
    if(ssrf_pll->theta > 6.283185307f)    ssrf_pll->theta -=6.283185307f;
}

void SSRF_PLL_Frequency_Update(SSRF_PLL_t *ssrf_pll)			
{
	//sogi->f = sogi->w/(2*PI);
	ssrf_pll->f = ssrf_pll->w*0.159154945806786f;
}









/**
 * @brief 执行帕克变换（αβ到dq）
 * 
 * @param alpha α轴分量
 * @param beta β轴分量
 * @param theta 旋转角度（弧度）
 * @param[out] d d轴输出
 * @param[out] q q轴输出
 */
void Park_Transform(float alpha, float beta, float theta, float* d, float* q) 
{
	//当wt=0时，d轴滞后α轴90度
    float cos_theta = arm_cos_f32(theta);
    float sin_theta = arm_sin_f32(theta);
    *d = alpha * sin_theta - beta * cos_theta;
    *q = beta * sin_theta + alpha * cos_theta;
}

/**
 * @brief 执行逆帕克变换（dq到αβ）
 * 
 * @param d d轴分量
 * @param q q轴分量
 * @param theta 旋转角度（弧度）
 * @param[out] alpha α轴输出
 * @param[out] beta β轴输出
 */
void Invert_Park_Transform(float d, float q, float theta, float *alpha, float *beta)
{
	//当wt=0时，d轴滞后α轴90度

	// 计算角度的正弦和余弦值
	float sin_value = arm_sin_f32(theta);
	float cos_value = arm_cos_f32(theta);
	
	// 逆Park变换核心公式
	// 将dq坐标系的电压/电流转换回αβ坐标系
	*alpha = d * sin_value + q * cos_value;
	*beta = -d * cos_value + q * sin_value;
}

/**
 * @brief 宏定义：假设三相系统平衡
 * 
 * 当定义此宏时，使用简化的克拉克变换公式(i_alpha = ia, i_beta = (ia + 2*ib)/√3)，
 * 这假设系统是三相平衡的(ia + ib + ic = 0)。
 * 如果未定义此宏，则使用完整的克拉克变换公式。
 * 
 */
#define ASSUME_THREE_PHASE_BALANCE		1				// 如果三相平衡则使用1，否则定义0

/**
 * @brief Clark变换：将三相静止坐标系转换为两相静止坐标系
 * @note 根据ASSUME_THREE_PHASE_BALANCE宏选择不同的实现：
 *       - 简化版：假设ia + ib + ic = 0，计算效率更高
 *       - 完整版：适用于三相不平衡的情况
 * 
 * @note 变换公式说明：
 *       简化版：i_alpha = ia, i_beta = (ia + 2*ib)/√3
 *       完整版：i_alpha = (2/3)*(ia - 0.5*ib - 0.5*ic)
 *               i_beta = (1/√3)*(ib - ic)
 */
void Clark_Transform(float a, float b, float c, float *alpha, float *beta)
{
#if (ASSUME_THREE_PHASE_BALANCE == 1)	// 如果三相平衡使用下面这个简化公式

	// 三相平衡简化版Clark变换
	// 假设条件：ia + ib + ic = 0
	*alpha = a;  // α轴分量直接等于A相电流
	*beta = (a + 2.0f * b) * 0.577350269189f;  // 0.577350269189 = 1/√3

#else		// 如果三相不平衡使用下面这个完整公式
	
	// 完整版Clark变换，适用于三相不平衡的情况
	*alpha = (a - 0.5f * (b + c)) * 0.6666666666f;  // 0.6666666666 = 2/3
	*beta = (b - c) * 0.577350269189f;  // 0.577350269189 = 1/√3
	
#endif
}

/**
 * @brief 逆Clark变换：将两相静止坐标系转换回三相静止坐标系
 * 
 * @note 此变换假设三相系统平衡，即零序分量i0 = (ia + ib + ic)/3 = 0
 * 
 * @note 变换公式：
 *       ia = i_alpha
 *       ib = -0.5*i_alpha + (√3/2)*i_beta
 *       ic = -0.5*i_alpha - (√3/2)*i_beta
 *       其中0.8660254038是√3/2的近似值
 */
void Inverse_Clarke_Transform(float alpha, float beta, float *a, float *b, float *c) 
{
    // 逆Clark变换，假设三相平衡（零序分量为0）
    *a = alpha;  // A相直接等于α轴分量
    *b = -0.5f * alpha + 0.8660254038f * beta;  // 0.8660254038 = √3/2 ≈ 0.86602540378
    *c = -0.5f * alpha - 0.8660254038f * beta;
}


