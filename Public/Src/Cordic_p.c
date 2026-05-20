#include "stm32g4xx.h"                  // Device header

#include "Cordic_p.h"


/**
 * @brief 计算浮点格式的正弦值
 * @param 输入角度，输出正弦值,			输入角度范围缩小到[-π, π]
 * @retval 无
 */
void Calculate_Float_Sin(float angle, float *sin)
{
	/* Q31格式，两次写入，一次读取，正弦计算，精度为6 */
	CORDIC->CSR = 0x00100061;
	/* 将数据写入WDATA寄存器 */
	CORDIC->WDATA = (int32_t)(angle * RADIAN_Q31_F);
	/* 模数m=1 */
	CORDIC->WDATA = 0x7FFFFFFF;
	/* 获取浮点格式的正弦值 */
	*sin = ((int32_t)CORDIC->RDATA) * 1.0f / CORDIC_Q31;
}


/**
 * @brief 计算浮点格式的正弦和余弦值
 * @param 输入角度，输出正弦和余弦值
 * @retval 无
 */
void Calculate_Float_Sin_Cos(float angle, float *sin, float *cos)
{
	/* Q31格式，两次写入，两次读取，正弦和余弦计算，精度为6 */
	CORDIC->CSR = 0x00180061;
	/* 将数据写入WDATA寄存器 */
	CORDIC->WDATA = (int32_t)(angle * RADIAN_Q31_F);
	/* 模数m=1 */
	CORDIC->WDATA = 0x7FFFFFFF;
	/* 获取浮点格式的正弦值 */
	*sin = ((int32_t)CORDIC->RDATA) * 1.0f / CORDIC_Q31;
	/* 获取浮点格式的余弦值 */
	*cos = ((int32_t)CORDIC->RDATA) * 1.0f / CORDIC_Q31;
}



//输入的角度为归一化角度[0~1]<-->[0~2*pi]
void value_to_cordic31(float *value, int32_t *cordic31, uint8_t Length)
{
	for(uint8_t i = 0; i<Length; i++)
	{
		if(value[i] > 0.5f)								//将角度从[0, 1.0]转换到[-0.5, 0.5]
			value[i] -= 1.0f;
		
		cordic31[i] = (int32_t)((value[i])*0x100000000);
	}
}

void cordic31_to_value(int32_t *cordic31, float *res, uint8_t Length)
{
	for(uint8_t i = 0; i< Length; i++)
	{
		res[i] = (float)cordic31[i]/0x80000000;
	}
}


