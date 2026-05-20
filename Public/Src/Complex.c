/*
 * Complex.c
 *
 *  Created on: May  24, 2025
 *      Founder: lilang
 *
 */

/***********************************
	本驱动文件仅适配HAL库版本
***********************************/
#include "stm32g4xx_hal.h"
#include "Complex.h"
#include "arm_math.h"

// 复数加法
Complex complex_add(Complex a, Complex b) 
{
    Complex result;
    result.x = a.x + b.x;
    result.y = a.y + b.y;
    return result;
}

// 复数减法
Complex complex_sub(Complex a, Complex b) 
{
    Complex result;
    result.x = a.x - b.x;
    result.y = a.y - b.y;
    return result;
}

// 复数乘法
Complex complex_mul(Complex a, Complex b) 
{
    Complex result;
    result.x = a.x * b.x - a.y * b.y;
    result.y = a.x * b.y + a.y * b.x;
    return result;
}


// 复数取模
float complex_mode(Complex a) 
{
		float result;
		arm_sqrt_f32(a.x*a.x+a.y*a.y,&result);
	  return result;
}
