#ifndef _SVPWM_H
#define _SVPWM_H

#include "main.h"


uint8_t SVPWM(float u_alpha, float u_beta, uint16_t arr, float udc, uint16_t pwm_duty[3]);

void THIPWM(float *a, float *b, float *c);



#endif
