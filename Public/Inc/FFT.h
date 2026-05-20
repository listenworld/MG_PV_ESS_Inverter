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

#define CCMRAM __attribute__((section("ccmram")))

// SDFT结构体
typedef struct 
{
    uint16_t M;          		// 窗口长度
    uint16_t k;          		// 目标频点索引
	  float Cn;								// 幅值系数
    float A_n;           		// 余弦项系数 
    float B_n;           		// 正弦项系数 
    float* buffer;       		// 循环缓冲区指针
    uint16_t index;      		// 当前缓冲区索引
    const float* cos_table; // 余弦查找表
    const float* sin_table; // 正弦查找表
} SDFT;

//位逆序置换函数
void change(Complex *FFT_IN, uint16_t Len);
void DFT(Complex *FFT_IN,float *FFT_RESULT,uint16_t Len);
void FFT_WithoutPreTwiddle(Complex *FFT_IN,float *FFT_RESULT, uint16_t Len, int8_t On);
void FFT_WithPreTwiddle(Complex *FFT_IN,float *FFT_RESULT, uint16_t Len); 

void SDFT_Init(SDFT* sdft, uint16_t M, uint16_t k,float *buffer,float *sin_table,float *cos_table); 
void SDFT_update(SDFT* sdft, float input_new);
float SDFT_magnitude(SDFT* sdft); 
float SDFT_phase(SDFT sdft);



#endif /* INC_FFT_H_ */


