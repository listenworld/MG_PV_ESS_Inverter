/*
 * FFT.h
 *
 *  Created on: May 24, 2025
 *      Author: lilang
 */

#ifndef INC_FFT_H_
#define INC_FFT_H_

#include "main.h"
#include "Complex.h"
#include "arm_math.h"


#define CCMRAM __attribute__((section("ccmram")))


/*----------------------------------FFT结构体定义----------------------------------*/
// 配置参数
#define FFT_MAX_SIZE            2048      // 最大支持的FFT点数
#define FFT_MAX_HARMONICS       50        // 最大分析谐波数量
#define FFT_WORKING_SIZE        2048      // 实际使用的FFT点数（可配置）

// 计算log2
#define LOG2_POWER_OF_2(x) ( \
    (x) == 1 ? 0 : \
    (x) == 2 ? 1 : \
    (x) == 4 ? 2 : \
    (x) == 8 ? 3 : \
    (x) == 16 ? 4 : \
    (x) == 32 ? 5 : \
    (x) == 64 ? 6 : \
    (x) == 128 ? 7 : \
    (x) == 256 ? 8 : \
    (x) == 512 ? 9 : \
    (x) == 1024 ? 10 : \
    (x) == 2048 ? 11 : \
    (x) == 4096 ? 12 : \
    (x) == 8192 ? 13 : \
    (x) == 16384 ? 14 : \
    (x) == 32768 ? 15 : 0)

#define MAX_FFT_LOG2 LOG2_POWER_OF_2(FFT_MAX_SIZE)

// 窗函数类型
typedef enum {
    FFT_WINDOW_RECTANGULAR = 0,  // 矩形窗/无窗 - 主瓣宽:4π/N 旁瓣:-13dB
    FFT_WINDOW_HANNING,          // 汉宁窗 - 主瓣宽:8π/N 旁瓣:-32dB
    FFT_WINDOW_HAMMING,          // 海明窗 - 主瓣宽:8π/N 旁瓣:-43dB
    FFT_WINDOW_BLACKMAN,         // 布莱克曼窗 - 主瓣宽:12π/N 旁瓣:-58dB
    FFT_WINDOW_FLATTOP           // 平顶窗 - 主瓣宽:16π/N 旁瓣:-70dB
} FFT_WindowType;

// FFT处理器结构体
typedef struct {
    // 配置参数
    uint16_t fft_size;              // FFT点数:2^n个
    uint16_t sample_counter;        // 采样计数器
    FFT_WindowType window_type;     // 窗函数类型
    
    // 数据缓冲区
    Complex data[FFT_MAX_SIZE];                     // 输入/输出数据
    Complex twiddle_factors[MAX_FFT_LOG2];          // 旋转因子表
    float magnitude[FFT_MAX_SIZE>>1];               // 幅值谱
    float window_coeffs[FFT_MAX_SIZE];              // 窗函数系数
    uint16_t bit_reverse[FFT_MAX_SIZE];             // 位反转表
    
    // 状态标志
    int8_t direction;              // 变换方向:1:FFT, -1:IFFT
    uint8_t normalize;             // 是否归一化输出
    uint8_t initialized;           // 是否已初始化
} FFT_t;



// FFT处理状态机
typedef enum {
    HAS_STATE_IDLE = 0,      // 空闲状态
    HAS_STATE_SAMPLING,      // 采样中
    HAS_STATE_BUFFER_READY,  // 缓冲区就绪
    HAS_STATE_PROCESSING,    // 处理中
    HAS_STATE_COMPLETE       // 处理完成
} Harmonic_Analyzer_State;


// 谐波分析器（负责谐波计算）

typedef struct 
{
    // 谐波分析配置
    float fs;                      // 采样频率(Hz)
    float fo;                      // 预期基波频率(Hz)
    float delta_f;                 // 频率分辨率(Hz)
    uint8_t max_harmonics;         // 最大分析谐波次数
    
    uint8_t start_flag;                  // 标志位

    Harmonic_Analyzer_State state; //状态
    FFT_t fft;                     //FFT计算结构体


    // 谐波分析结果
    struct 
    {
        float detected_freq;       // 基波频率(Hz)  
        float amplitude;           // 基波幅度  
        float THD;                 // 总谐波失真率(%)
        uint8_t harmonics_count;   // 检测到的谐波数量
        float harmonics[FFT_MAX_HARMONICS+1]; // 谰波幅度数组 
        
    } result;
    
} Harmonic_Analyzer_t;


void FFT_Init(FFT_t *fft, uint8_t normalize,int8_t direction, FFT_WindowType window_type);
void FFT_Calc(FFT_t *fft);
void FFT_magnitude(FFT_t* fft); 

void Harmonic_Analyzer_Init(Harmonic_Analyzer_t *proc,float fo,float fs,uint8_t max_harmonics ,FFT_WindowType window_type);
void Harmonic_process(Harmonic_Analyzer_t *proc);
void FFT_Sample(Harmonic_Analyzer_t *proc,float input);
void Harmonic_Analyzer_execute(Harmonic_Analyzer_t *proc);




// SDFT结构体
typedef struct 
{
    uint16_t M;          		// 窗口长度
    uint16_t k;          		// 目标频点索引
	float Cn;					// 幅值系数
    float A_n;           		// 余弦项系数 
    float B_n;           		// 正弦项系数 
    float* buffer;       		// 循环缓冲区指针
    uint16_t index;      		// 当前缓冲区索引
    const float* cos_table;     // 余弦查找表
    const float* sin_table;     // 正弦查找表
} SDFT;


void DFT(Complex *FFT_IN,float *FFT_RESULT,uint16_t Len);

void SDFT_Init(SDFT* sdft, uint16_t M, uint16_t k,float *buffer,float *sin_table,float *cos_table); 
void SDFT_update(SDFT* sdft, float input_new);
float SDFT_magnitude(SDFT* sdft); 
float SDFT_phase(SDFT sdft);



#endif /* INC_FFT_H_ */


