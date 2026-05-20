#ifndef INC_SAMPLE_H_
#define INC_SAMPLE_H_

#include "main.h"



// 定义均值滤波器结构体
typedef struct {
    float *buffer;          // 数据缓冲区
    uint16_t window_size;   // 窗口大小
    uint16_t index;         // 当前写入位置
    float sum;              // 当前窗口内数据的总和
    uint16_t count;         // 当前窗口内的数据个数（用于处理初始不满窗口的情况）
} MeanFilter;


// 滑动平均滤波器结构体
typedef struct 
{
    int32_t sum;            //< 当前累加和
    uint8_t shift_bits;     //< 移位位数
} MVF;




//有效值结构体
typedef struct
{
	 uint16_t RMS_Cnt;				//当前计数次数
	 uint16_t Cycle_Count;			//计数周期
	 float Cycle_f;					//1/计数周期
	 int32_t V_sum;					//过程和
	 int16_t V_diff;				//过程值
	 uint16_t mid_value;			//中值
	 float gain;					//增益系数
	 float RMS_Value;				//有效值
} RMS_t;		

// 峰值结构体
typedef struct
{
	 float Peak_Value_H;			//当前正峰值
	 float Peak_Value_L;			//当前负峰值
	 float final_peak_H;     	    //最终正峰值
	 float final_peak_L;			//最终负峰值
	 float mid_value;				//中值
	 float	gain;					//增益系数
	 uint16_t Cycle_Count;		    //周期数
	 uint16_t current_count;	    //当前次数
} PEAK_Struct;

// 中值结构体
typedef struct
{
	 uint32_t sum;					//累计和
	 uint16_t result;				//结果	
	 uint16_t Cycle_Count;		    //周期数
	 uint16_t current_count;	    //当前次数
	
} MID_S;


// 一阶低通滤波器
typedef struct 
{
	/*--------------------------------------------------------------------------------*/
//    float b0;          // 系数 b0
//    float a1;          // 系数 a1
//    float prev_x;      // 上一次输入值
//    float prev_y;      // 上一次输出值
	/*--------------------------------------------------------------------------------*/
	
	float alpha;       // 滤波系数 (0 < alpha < 1)
    float prev_output; // 上一次的输出值
} LPF_1st;


// 二阶低通滤波器
typedef struct 
{
    float fc;                   // 截至频率
    float Ts;                   // 采样时间
    float x0, x1, x2;           // 滤波输入/上次输入/上上次输入
    float y0, y1, y2;           // 滤波输出/上次输出/上上次输出
    float B0, B1, B2;           // 滤波器输入系数
    float A1, A2;               //滤波器输出系数
} LPF_2nd;

// 二阶全通滤波器
typedef struct
{
    // Low-pass filter parameters
    float FreqCutoff; // 截止频率
    float Ts;         // 采样时间
    float x0, x1, x2; // 输入信号缓存
    float y0, y1, y2; // 输出信号缓存
    float B0, B1, B2; // LPF 系数
    float A1, A2;     // LPF 系数

    // All-pass filter parameters
    float a;          // 全通滤波器的控制参数
    float w0, w1;     // 全通滤波器的状态变量
} LPF_2nd_APF;

// 二阶陷波滤波器（带阻滤波器）结构体
typedef struct 
{
    // 系数
    float b0, b1, b2;  // 分子系数
    float a1, a2;      // 分母系数（a0归一化为1）
    
    // 状态
    float x1, x2;      // 过去的输入状态
    float y1, y2;      // 过去的输出状态
} BSF_2nd;


/* 一阶全通滤波器 */
typedef struct 
{
    float a;        // 一阶滤波器系数
    float prev_x;   // 上一次输入
    float prev_y;   // 上一次输出
} APF_1st;

/* 一阶高通滤波器 */
typedef struct 
{
    float alpha;      // 滤波器系数
    float prev_in;    // 上一个输入值
    float prev_out;   // 上一个输出值
} HPF_1st;

/******************************************************************************************************************************************************/
/*--------------------------------------------------------------------直流采样部分--------------------------------------------------------------------*/
/******************************************************************************************************************************************************/

void Moving_filter_init(MVF* filter, uint8_t shift_bits); 
uint16_t Moving_filter_update(MVF* filter, uint16_t new_sample); 

uint16_t mean_filter_init(MeanFilter *filter, uint16_t window_size); 
float mean_filter_update(MeanFilter *filter, float input); 
void mean_filter_free(MeanFilter *filter); 

/******************************************************************************************************************************************************/
/*--------------------------------------------------------------------交流采样部分--------------------------------------------------------------------*/
/******************************************************************************************************************************************************/

void RMS_Init(RMS_t *rms,uint16_t Cycle_Count,float gain,uint16_t mid_value);
void RMS_Cal(RMS_t *rms,float input);

void peak_init(PEAK_Struct *Peak_S,float gain,uint16_t Cycle_Count);
void get_H_peak(PEAK_Struct *Peak_S,float adc_value,float mid_value);
void get_double_peak(PEAK_Struct *Peak_S,float adc_value);
void Mid_Value_Init(MID_S *Mid_S,uint16_t Cycle_Cnt);
void Get_Mid_Value(MID_S *Mid_S,uint16_t adc_value);

void LPF_1st_Init(LPF_1st* filter, float fc, float sample_time, float initial_value);
float LPF_1st_update(LPF_1st* filter, float new_input); 

void LPF_2nd_init(LPF_2nd *p, float FreqCutoff, float Ts);
void LPF_2nd_update(LPF_2nd *p);


void LPF_2nd_APF_init(LPF_2nd_APF *p, float FreqCutoff, float Ts, float PhaseComp);
float LPF_2nd_APF_update(LPF_2nd_APF *p, float input);
void BSF_2nd_init(BSF_2nd* filter,float sample_rate,float center_freq,float bandwidth,float initial_value); 
float BSF_2nd_update(BSF_2nd* filter, float new_input); 

void APF_1st_Init(APF_1st *filter, float phase_shift_deg, float target_freq, float sample_rate); 
float APF_1st_Update(APF_1st *filter, float input);

void HPF_1st_Init(HPF_1st *filter, float fc, float fs);
float HPF_1st_Update(HPF_1st *filter, float input); 


#endif 

