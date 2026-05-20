#ifndef _CORDIC_P_H
#define _CORDIC_P_H

#include "main.h"																				

/* 定义圆周率 PI */
#define 			CORDIC_PI 								3.1415926536f
/* 定义Q31格式 */
#define 			CORDIC_Q31 							0x80000000
/* 定义从弧度转换到Q31格式的系数，即 RADIAN = Q31/PI */
#define 			RADIAN_Q31_F 			683565275.6f



void Calculate_Float_Sin(float angle, float *sin);
void Calculate_Float_Sin_Cos(float angle, float *sin, float *cos);






#endif
