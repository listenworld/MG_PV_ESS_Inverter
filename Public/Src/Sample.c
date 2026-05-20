#include "stm32g4xx_hal.h"																				
#include "Sample.h"																														
#include "arm_math.h"
#include <stdlib.h>



/******************************************************************************************************************************************************/
/*--------------------------------------------------------------------直流采样部分--------------------------------------------------------------------*/
/******************************************************************************************************************************************************/

/**
 * @brief 初始化滑动平均滤波器
 * 
 * @param filter 滤波器结构体指针
 * @param shift_bits 移位位数
 */
void Moving_filter_init(MVF* filter, uint8_t shift_bits) 
{
    filter->sum = 0;
    filter->shift_bits = shift_bits;

}

/**
 * @brief 更新滤波器并获取平均值
 * 
 * @param filter 滤波器结构体指针
 * @param new_sample 新采样值
 * @return int32_t 当前平均值
 */
uint16_t Moving_filter_update(MVF* filter, uint16_t new_sample) 
{
    // 添加新采样值并减去旧平均值
    filter->sum += new_sample - (filter->sum >> filter->shift_bits);
   
    // 返回当前平均值
    return filter->sum >> filter->shift_bits;
}

/**
 * @brief 初始化均值滤波器
 * 
 * @param filter 滤波器指针
 * @param window_size 窗口大小
 * @return int 0:成功; -1:失败
 */
uint16_t mean_filter_init(MeanFilter *filter, uint16_t window_size) 
{
    // 检查窗口大小是否有效
    if (window_size <= 0)return 0;
    
    // 分配缓冲区内存
    filter->buffer = (float*)malloc(window_size * sizeof(float));
    if (filter->buffer == NULL) return 0;
    
    // 初始化结构体成员
    filter->window_size = window_size;
    filter->index = 0;
    filter->sum = 0.0f;
    filter->count = 0;
    
    // 将缓冲区初始化为0
    for (uint16_t i = 0; i < window_size; i++) 
		{
        filter->buffer[i] = 0.0f;
    }
    
    return 0;
}

/**
 * @brief 更新滤波器并获取平均值
 * 
 * @param filter 滤波器指针
 * @param input 新输入值
 * @return float 滤波后的输出值
 */
float mean_filter_update(MeanFilter *filter, float input) 
{
    // 如果窗口已满，减去即将被覆盖的值
    if (filter->count == filter->window_size) 
	{
        filter->sum -= filter->buffer[filter->index];
    } 
	else 
    {
        // 窗口未满，增加计数
        filter->count++;
    }
    
    // 更新缓冲区：保存新值并更新总和
    filter->buffer[filter->index] = input;
    filter->sum += input;
    
    // 更新索引（循环缓冲区）
    filter->index = (filter->index + 1) % filter->window_size;
    
    // 计算并返回平均值
    return filter->sum / filter->count;
}

/**
 * @brief 释放滤波器占用的内存
 * 
 * @param filter 滤波器指针
 */
void mean_filter_free(MeanFilter *filter) 
{
    if (filter->buffer != NULL)
		{
        free(filter->buffer);
        filter->buffer = NULL;
    }
    filter->window_size = 0;
}


/******************************************************************************************************************************************************/
/*--------------------------------------------------------------------交流采样部分--------------------------------------------------------------------*/
/******************************************************************************************************************************************************/



/**
 * @brief 初始化RMS有效值计算结构体
 * 
 * @param RMS_S RMS结构体指针
 * @param Cycle_Count 计算周期（采样点数）
 * @param gain 增益系数
 * @param mid_value 信号中值（零点偏移）
 */
void RMS_Init(RMS_t *rms,uint16_t Cycle_Count,float gain,uint16_t mid_value)
{
	rms->Cycle_Count = Cycle_Count;
	rms->Cycle_f =1.0f / Cycle_Count ;						
	rms->gain = gain;
	rms->mid_value = mid_value;
	rms->RMS_Cnt = 0;
	rms->RMS_Value = 0;
	rms->V_diff = 0;
	rms->V_sum = 0;

}

/**
 * @brief 计算信号的有效值(RMS)
 * 
 * @param RMS_S RMS结构体指针
 * @param input 输入信号值
 * 
 * @note 此函数需要在每个采样周期调用一次
 */
inline void RMS_Cal(RMS_t *rms,float input)
{
	//计算有效值
	float final_value;
	rms->RMS_Cnt++;
	rms->V_diff = input-rms->mid_value;
	rms->V_sum += rms->V_diff * rms->V_diff;			

	if(rms->RMS_Cnt == rms->Cycle_Count)
	{
		rms->RMS_Cnt = 0;
		float temp = rms->V_sum * rms->Cycle_f;
		arm_sqrt_f32(temp,&final_value);
		rms->RMS_Value = final_value*rms->gain;
		rms->V_sum = 0;
	}	
}

/**
 * @brief 初始化峰值检测结构体
 * 
 * @param Peak_S 峰值检测结构体指针
 * @param gain 增益系数
 * @param Cycle_Count 检测周期（采样点数）
 */
void peak_init(PEAK_Struct *Peak_S,float gain,uint16_t Cycle_Count)
{
	Peak_S->current_count=0;
	Peak_S->Cycle_Count=Cycle_Count;
	Peak_S->final_peak_H=0;
	Peak_S->final_peak_L=0;
	Peak_S->gain=gain;
	Peak_S->mid_value=0;
	Peak_S->Peak_Value_H=0;
	Peak_S->Peak_Value_L=1e+30;
}

/**
 * @brief 获取信号的正峰值
 * 
 * @param Peak_S 峰值检测结构体指针
 * @param adc_value ADC采样值
 * @param mid_value 信号中值（零点偏移）
 */
void get_H_peak(PEAK_Struct *Peak_S,float adc_value,float mid_value)
{
		float current_sample;

    // 将 ADC 值转换为电压值
    current_sample = (adc_value-mid_value) * Peak_S->gain;

    // 更新当前周期的最大值
    if (current_sample > Peak_S->Peak_Value_H)
    {
        Peak_S->Peak_Value_H = current_sample;
    }
    // 更新采样点计数
    Peak_S->current_count++;

    // 如果完成一个周期（400 个采样点）
    if (Peak_S->current_count >= Peak_S->Cycle_Count)
    {
        // 重置峰值和采样点计数
				Peak_S->final_peak_H = Peak_S->Peak_Value_H;
        Peak_S->Peak_Value_H = 0;
        Peak_S->current_count = 0;
    }
	
}

/**
 * @brief 同时获取信号的正负峰值
 * 
 * @param Peak_S 峰值检测结构体指针
 * @param adc_value ADC采样值
 */
void get_double_peak(PEAK_Struct *Peak_S,float adc_value)
{
		float current_sample;

    // 将 ADC 值转换为电压值
    current_sample = adc_value * Peak_S->gain;

    // 更新当前周期的最大值
    if (current_sample > Peak_S->Peak_Value_H)
    {
        Peak_S->Peak_Value_H = current_sample;
    }
    // 更新当前周期的最小值
    else if (current_sample < Peak_S->Peak_Value_L)
    {
        Peak_S->Peak_Value_L = current_sample;
    }
    // 更新采样点计数
    Peak_S->current_count++;

    // 如果完成一个周期（400 个采样点）
    if (Peak_S->current_count >= Peak_S->Cycle_Count)
    {
				Peak_S->mid_value = (Peak_S->Peak_Value_H+Peak_S->Peak_Value_L)/2;
        // 重置峰值和采样点计数
				Peak_S->final_peak_H = Peak_S->Peak_Value_H-Peak_S->mid_value;
				Peak_S->final_peak_L = Peak_S->Peak_Value_L-Peak_S->mid_value;
        Peak_S->Peak_Value_H = 0;
        Peak_S->Peak_Value_L = 1e+30;
        Peak_S->current_count = 0;
    }
}

void Mid_Value_Init(MID_S *Mid_S,uint16_t Cycle_Cnt)
{
	Mid_S->current_count = 0;
	Mid_S->Cycle_Count = Cycle_Cnt;
	Mid_S->result = 0;
	Mid_S->sum = 0;
}

inline void Get_Mid_Value(MID_S *Mid_S,uint16_t adc_value)
{
	Mid_S->sum += adc_value;
	
	Mid_S->current_count++;

	if(Mid_S->current_count >= Mid_S->Cycle_Count)
	{
		Mid_S->current_count = 0;
		
		Mid_S->result = Mid_S->sum / Mid_S->Cycle_Count; 
		Mid_S->sum = 0;
	}
}



/**
 * @brief 初始化一阶低通滤波器
 * 
 * @param filter 滤波器结构体指针
 * @param cutoff_freq 截止频率 (Hz)
 * @param sample_time 采样时间 (秒)
 * @param initial_value 初始输出值
 */
void LPF_1st_Init(LPF_1st* filter, float fc, float sample_time, float initial_value)
{
	/*--------------------------------------------------------------------------------*/
//    //双线性变换
//    // 计算时间常数 τ = 1/(2πf_c)
//    float tau = 1.0f / (2 * 3.1415926f * cutoff_freq);
//    
//    // 计算参数 a = 2τ/T
//    float a = (2.0 * tau) / sample_time;

//    // 计算滤波器系数
//    filter->b0 = 1.0 / (1.0 + a);
//    filter->a1 = (1.0 - a) / (1.0 + a);
//    
//    // 初始化状态
//    filter->prev_x = initial_value;
//    filter->prev_y = initial_value;
	
	/*--------------------------------------------------------------------------------*/
	
    // 计算时间常数 τ = 1/(2πf_c)
    float tau = 1.0f / (2 * 3.1415926535f * fc);
    
    // 计算滤波系数 α = T_s / (T_s + τ)
    filter->alpha = sample_time / (sample_time + tau);
    
    // 设置初始输出值
    filter->prev_output = initial_value;
}


/**
 * @brief 更新一阶低通滤波器并获取输出
 * 
 * @param filter 滤波器结构体指针
 * @param new_input 新的输入值
 * @return float 滤波后的输出值
 */
float LPF_1st_update(LPF_1st* filter, float new_input) 
{
	/*--------------------------------------------------------------------------------*/
//    // 计算当前输出: y[n] = b0*x[n] + b0*x[n-1] - a1*y[n-1]
//    float new_output = filter->b0 * new_input 
//                      + filter->b0 * filter->prev_x 
//                      - filter->a1 * filter->prev_y;
//    
//    // 更新状态
//    filter->prev_x = new_input;
//    filter->prev_y = new_output;
//    
//    return new_output;
	
	/*--------------------------------------------------------------------------------*/	
    // 一阶低通滤波公式: y[n] = α * x[n] + (1 - α) * y[n-1]
    float new_output = filter->alpha * new_input + (1 - filter->alpha) * filter->prev_output;
    
    // 更新状态
    filter->prev_output = new_output;
    
    return new_output;
}

/**
 * @brief 初始化二阶低通滤波器
 * 
 * @param p 滤波器结构体指针
 * @param FreqCutoff 截止频率 (Hz)
 * @param Ts 采样时间 (秒)
 */
void LPF_2nd_init(LPF_2nd *p, float fc, float Ts)
{
    p->fc = fc;
    p->Ts = Ts;
    p->x0 = 0;
    p->x1 = 0;
    p->x2 = 0;
    p->y0 = 0;
    p->y1 = 0;
    p->y2 = 0;
    float ohm = tanf(3.14159f * p->fc * p->Ts);
    float c = 1 + 1.414f * ohm + ohm * ohm;
    p->B0 = ohm * ohm / c;
    p->B1 = 2 * ohm * ohm / c;
    p->B2 = ohm * ohm / c;
    p->A1 = 2 * (ohm * ohm - 1) / c;
    p->A2 = (1 - 1.414f * ohm + ohm * ohm) / c;
}
/**
 * @brief 更新二阶低通滤波器状态
 * 
 * @param p 滤波器结构体指针
 * 
 * @note 调用前需先设置p->x0为当前输入值
 *       调用后可从p->y0获取当前输出值
 */
void LPF_2nd_update(LPF_2nd *p)
{
    p->y0 = p->B0 * p->x0 + p->B1 * p->x1 + p->B2 * p->x2 - p->A1 * p->y1
            - p->A2 * p->y2;
    p->y2 = p->y1;
    p->y1 = p->y0;
    p->x2 = p->x1;
    p->x1 = p->x0;
}


/**
 * @brief 初始化二阶全通滤波器
 * 
 * @param p 滤波器结构体指针
 * @param FreqCutoff 截止频率 (Hz)
 * @param Ts 采样时间 (秒)
 * @param PhaseComp 相位补偿参数 (通常为1)
 */
void LPF_2nd_APF_init(LPF_2nd_APF *p, float FreqCutoff, float Ts, float PhaseComp)
{
    // Initialize low-pass filter
    p->FreqCutoff = FreqCutoff;
    p->Ts = Ts;
    p->x0 = p->x1 = p->x2 = 0;
    p->y0 = p->y1 = p->y2 = 0;

    float ohm = tanf(3.1415926f * p->FreqCutoff * p->Ts);
    float c = 1 + 1.414f * ohm + ohm * ohm;
    p->B0 = ohm * ohm / c;
    p->B1 = 2 * ohm * ohm / c;
    p->B2 = ohm * ohm / c;
    p->A1 = 2 * (ohm * ohm - 1) / c;
    p->A2 = (1 - 1.414f * ohm + ohm * ohm) / c;

    // Initialize all-pass filter
    p->a = PhaseComp; // 控制相位补偿的参数
    p->w0 = p->w1 = 0;
}

/**
 * @brief 更新二阶全通滤波器并获取输出
 * 
 * @param p 滤波器结构体指针
 * @param input 输入值
 * @return float 滤波后的输出值
 */
float LPF_2nd_APF_update(LPF_2nd_APF *p, float input)
{
    // Step 1: Apply low-pass filter
    p->x0 = input;
    p->y0 = p->B0 * p->x0 + p->B1 * p->x1 + p->B2 * p->x2
            - p->A1 * p->y1 - p->A2 * p->y2;
    p->y2 = p->y1;
    p->y1 = p->y0;
    p->x2 = p->x1;
    p->x1 = p->x0;

    // Step 2: Apply all-pass filter for phase compensation
    float apf_output = p->a * p->y0 + p->w1 - p->a * p->w0;
    p->w1 = p->w0;
    p->w0 = p->y0;

    return apf_output;
}


/**
 * @brief 初始化二阶陷波滤波器（带阻滤波器）
 * 
 * @param filter 滤波器结构体指针
 * @param sample_rate 采样率 (Hz)
 * @param center_freq 中心频率（要抑制的频率）(Hz)
 * @param bandwidth 带宽（抑制频带宽度）(Hz)
 * @param initial_value 初始输出值
 */
void BSF_2nd_init(BSF_2nd* filter,float sample_rate,float center_freq,float bandwidth,float initial_value) 
{
    // 重置状态
    filter->x1 = filter->x2 = initial_value;
    filter->y1 = filter->y2 = initial_value;
    
    // 计算数字角频率
    float omega = 2 * 3.1415926f * center_freq / sample_rate;
    float alpha = sin(omega) * sinh(log(2.0f)/2 * bandwidth * omega / sin(omega));
    
    // 计算中间变量
    float cos_omega = cos(omega);
    float scale = 1.0f / (1.0f + alpha);
    
    // 设置滤波器系数（归一化形式）
    filter->b0 = scale;
    filter->b1 = -2 * cos_omega * scale;
    filter->b2 = scale;
    filter->a1 = -2 * cos_omega * scale;
    filter->a2 = (1 - alpha) * scale;
}

/**
 * @brief 更新二阶陷波滤波器并获取输出
 * 
 * @param filter 滤波器结构体指针
 * @param new_input 新的输入值
 * @return float 滤波后的输出值
 */
float BSF_2nd_update(BSF_2nd* filter, float new_input) 
{
    // 计算当前输出: y[n] = b0*x[n] + b1*x[n-1] + b2*x[n-2] - a1*y[n-1] - a2*y[n-2]
    float new_output = filter->b0 * new_input 
                    + filter->b1 * filter->x1 
                    + filter->b2 * filter->x2
                    - filter->a1 * filter->y1 
                    - filter->a2 * filter->y2;
    
    // 更新状态
    filter->x2 = filter->x1;  // 将n-1时刻输入移动到n-2
    filter->x1 = new_input;   // 保存当前输入作为n-1时刻值
    filter->y2 = filter->y1;  // 将n-1时刻输出移动到n-2
    filter->y1 = new_output;  // 保存当前输出作为n-1时刻值
    
    return new_output;
}

/**
 * @brief 初始化一阶全通滤波器
 * 
 * @param filter 滤波器结构体指针
 * @param phase_shift_deg 期望的相位偏移角度(度)，正值表示延迟
 * @param target_freq 目标频率(Hz)，在此频率处产生指定相移
 * @param sample_rate 采样率(Hz)
 */
void APF_1st_Init(APF_1st *filter, float phase_shift_deg, float fo, float sample_rate) 
{
    // 将角度转换为弧度 (注意：相移方向)
    float theta_rad = -phase_shift_deg * 3.1415926f / 180.0f;
    
    // 计算数字角频率
    float omega0 = 2 * 3.1415926f * fo / sample_rate;
    
    // 正确计算系数a的公式
    // 基于：θ(ω0) = -2 arctan[sin(ω0)/(a + cos(ω0))]
    // 推导：a = sin(ω0)/tan(-θ/2) - cos(ω0)
    float tan_half_theta = tanf(-theta_rad / 2.0f);
    float sin_omega0 = sinf(omega0);
    float cos_omega0 = cosf(omega0);
    
    filter->a = sin_omega0 / tan_half_theta - cos_omega0;
    
    // 确保稳定性 (|a| < 1)
    if (filter->a > 0.999999f) filter->a = 0.999999f;
    if (filter->a < -0.999999f) filter->a = -0.999999f;
    

		// 初始化状态变量
    filter->prev_x = 0.0f;
    filter->prev_y = 0.0f;
}


/**
 * @brief 更新一阶全通滤波器并获取输出
 * 
 * @param filter 滤波器结构体指针
 * @param input 输入值
 * @return float 滤波后的输出值
 */
float APF_1st_Update(APF_1st *filter, float input) 
{
    // 差分方程: y[n] = a * x[n] + x[n-1] - a * y[n-1]
    float output = filter->a * input + filter->prev_x - filter->a * filter->prev_y;
    
    // 更新状态
    filter->prev_x = input;
    filter->prev_y = output;
    
    return output;
}

// 初始化高通滤波器
// fc: 截止频率(Hz), fs: 采样频率(Hz)
void HPF_1st_Init(HPF_1st *filter, float fc, float fs) 
{
    // 计算时间常数 (RC = 1/(2*pi*fc))
    float rc = 1.0f / (2.0f * 3.1415926f * fc);
    
    // 计算滤波器系数 (alpha = RC / (RC + 1/fs))
    filter->alpha = rc / (rc + 1.0f / fs);
    
    // 初始化状态变量
    filter->prev_in = 0.0f;
    filter->prev_out = 0.0f;
}

// 执行高通滤波
float HPF_1st_Update(HPF_1st *filter, float input) 
{
    // 一阶高通滤波算法: y[n] = alpha * (y[n-1] + x[n] - x[n-1])
    float output = filter->alpha * (filter->prev_out + input - filter->prev_in);
    
    // 更新状态变量
    filter->prev_in = input;
    filter->prev_out = output;
    
    return output;
}
