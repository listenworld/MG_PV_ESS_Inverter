#include "SVPWM.h"
#include <stdint.h>

uint8_t SVPWM(float u_alpha, float u_beta, uint16_t arr, float udc, uint16_t pwm_duty[3])
{

	uint8_t A , B , C , N;
	float Uref1 , Uref2 , Uref3;
	float X , Y , Z;
	float T1 , T2;
	float Ta , Tb , Tc;

	// 缩放因子：√3 / Udc
  const float scale_factor = 1.732050807f / udc;  // √3的近似值
	
	Uref1 = u_beta;
	Uref2 = u_alpha*0.866f - u_beta/2.0f;
	Uref3 = -u_alpha*0.866f - u_beta/2.0f;
	A = Uref1 >= 0;
	B = Uref2 >= 0;
	C = Uref3 >= 0;
	N = 4*C + 2*B + A;

	// 中间变量计算
	X = u_beta * scale_factor;
	Y = (0.86602540378f * u_alpha + 0.5f * u_beta) * scale_factor;    // 0.86602540378 = √3/2
	Z = (-0.86602540378f * u_alpha + 0.5f * u_beta) * scale_factor;
	
	switch(N)
	{
		case 1:T1 = Z;T2 = Y;break;
		case 2:T1 = Y;T2 = -X;break;
		case 3:T1 = -Z;T2 = X;break;
		case 4:T1 = -X;T2 = Z;break;
		case 5:T1 = X;T2 = -Y;break;
		case 6:T1 = -Y;T2 = -Z;break;
		default:break;
	}
	if(T1+T2 > 1)
	{
		T1 = T1/(T1+T2);
		T2 = 1-T1;
	}
	Ta = (1-T1-T2)/4.0f;
	Tb = Ta + T1/2.0f;
	Tc = Tb + T2/2.0f;
	
	Ta = Ta*arr;
	Tb = Tb*arr;
	Tc = Tc*arr;
	
	switch(N)
	{
		case 1:pwm_duty[0] = Tb;pwm_duty[1] = Ta;pwm_duty[2] = Tc;break;
		case 2:pwm_duty[0] = Ta;pwm_duty[1] = Tc;pwm_duty[2] = Tb;break;
		case 3:pwm_duty[0] = Ta;pwm_duty[1] = Tb;pwm_duty[2] = Tc;break;
		case 4:pwm_duty[0] = Tc;pwm_duty[1] = Tb;pwm_duty[2] = Ta;break;
		case 5:pwm_duty[0] = Tc;pwm_duty[1] = Ta;pwm_duty[2] = Tb;break;
		case 6:pwm_duty[0] = Tb;pwm_duty[1] = Tc;pwm_duty[2] = Ta;break;
	 default:pwm_duty[0] = 0; pwm_duty[1] = 0; pwm_duty[2] = 0;break;
	}

    return 0;
}

void THIPWM(float *a, float *b, float *c)
{
	float V3 = 0;
	float temp_a = *a;
	float temp_b = *b;
	float temp_c = *c;
    // 比较a和b
    if (temp_a > temp_b) 
	{
        // a > b，再比较b和c
        if (temp_b > temp_c) 
		{
			V3 = 0.5f * (temp_a + temp_c);
			*a = temp_a - V3;
			*b = temp_b - V3;
			*c = temp_c - V3;
			
			return;      // a > b > c			
		}
        else if (temp_a > temp_c)
		{
			V3 = 0.5f * (temp_a + temp_b);
			*a = temp_a - V3;
			*b = temp_b - V3;
			*c = temp_c - V3;

		 	return; // a > c > b			
		}
        else
		{
			V3 = 0.5f * (temp_b + temp_c);
			*a = temp_a - V3;
			*b = temp_b - V3;
			*c = temp_c - V3;

			return;            // c > a > b			
		} 
    } 
	else 
	{
        // a <= b，再比较a和c
        if (temp_a > temp_c)
		{
			V3 = 0.5f * (temp_b + temp_c);
			*a = temp_a - V3;
			*b = temp_b - V3;
			*c = temp_c - V3;

		 	return;      // b > a > c			
		}
        else if (temp_b > temp_c) 
		{
			V3 = 0.5f * (temp_a + temp_b);
			*a = temp_a - V3;
			*b = temp_b - V3;
			*c = temp_c - V3;

			return; // b > c > a			
		}
        else
		{
			V3 = 0.5f * (temp_a + temp_c);
			*a = temp_a - V3;
			*b = temp_b - V3;
			*c = temp_c - V3;

			return;            // c > b > a			
		} 
    }

}