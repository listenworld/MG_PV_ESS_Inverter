/*
 * Complex.h
 *
 *  Created on: May 24, 2025
 *      Author: lilang
 */

#ifndef INC_COMPLEX_H_
#define INC_COMPLEX_H_

#include "main.h"

typedef struct {
    float x;  // 实部
    float y;  // 虚部
} Complex;

Complex complex_add(Complex a, Complex b);//加法
Complex complex_sub(Complex a, Complex b);//减法
Complex complex_mul(Complex a, Complex b);//乘法
float complex_mode(Complex a);//取模

#endif /* INC_COMPLEX_H_ */


