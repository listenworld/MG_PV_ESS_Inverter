/**
	* FFT.c
	*
	*  Created on: May  24, 2025
	*      Founder: lilang
	*
	* @note 以16个采样点为例，经过测试，我写的DFT函数运行一次要23393个时钟周期；不带预计算的FFT
	*				函数运行一次要5109个时钟周期；带有预计算的FFT函数运行一次要4609个时钟周期；DSP库
	*				的FFT函数运行一次要2230个时钟周期。
	*/

/***********************************
	本驱动文件仅适配HAL库版本
***********************************/
#include "stm32g4xx_hal.h"
#include "arm_math.h"
#include "stdlib.h"
#include "FFT.h"
#include "FFT_TABLE.h"



//位逆序置换函数
CCMRAM void change(Complex *FFT_IN, uint16_t Len) 
{
    uint16_t* rev = (uint16_t*)malloc(Len * sizeof(uint16_t));
    rev[0] = 0;//初值赋为0，防止影响后面结果
    
    // 生成逆序索引
    for (uint16_t i = 1; i < Len; ++i) 
		{
        rev[i] = rev[i >> 1] >> 1;
        if (i & 1) 
				{
            rev[i] |= Len >> 1;
        }
    }
    
    // 交换元素
    for (uint16_t i = 0; i < Len; i++) 
		{
        if (i < rev[i]) 
				{
            Complex temp = FFT_IN[i];
            FFT_IN[i] = FFT_IN[rev[i]];
            FFT_IN[rev[i]] = temp;
        }
    }
		
    free(rev);
}
/**
  * @brief  DFT函数
  * @param  FFT_IN 采样数组
  * @param  FFT_RESULT 输出结果数组
  * @param  Len 数组长度
  * @note   DFT函数：时间复杂度（n_2)
  */
void DFT(Complex *FFT_IN,float *FFT_RESULT,uint16_t Len)
{
	uint16_t i,f;
	float a,b;
	for(f=0;f<Len/2;f++)
	{
		a=0;
		b=0;
		for(i=0;i<Len;i++)
		{
			a+=FFT_IN[i].x*arm_cos_f32((-2)*3.1415926f/Len*i*f);
			b+=FFT_IN[i].x*arm_sin_f32((-2)*3.1415926f/Len*i*f);		
		}	
		arm_sqrt_f32((a*a+b*b),&FFT_RESULT[f]);
	}
}


/**
  * @brief  不带旋转因子预计算的FFT函数
  * @param  FFT_IN 						采样数组
  * @param  FFT_RESULT 				输出结果数组
  * @param  Len 							数组长度
  * @param  On 								变换标志位
  *         @arg 1 		离散傅里叶逆变换
  *         @arg -1   离散傅里叶正变换
  * @note   FFT的递推形式函数:时间复杂度（nlog(n))
  */
void FFT_WithoutPreTwiddle(Complex *FFT_IN,float *FFT_RESULT, uint16_t Len, int8_t On) 
{
    change(FFT_IN, Len);//位逆序置换
    
    for (uint16_t h = 2; h <= Len; h <<= 1) 
		{
        Complex wn;										//wn：当前单位复根的间隔
        wn.x = arm_cos_f32(2 * PI / h);
        wn.y = arm_sin_f32(On * 2 * PI / h);  // 注意符号处理
        
        for (uint16_t j = 0; j < Len; j += h)
				{
            Complex w;			//计算当前单位复根，一开始是w,之后是以 wn 为间隔递增
            w.x = 1.0;
            w.y = 0.0;
					
            for (uint16_t k = j; k < j + h/2; k++)//蝶形运算
						{
                Complex u = FFT_IN[k];
                Complex t = complex_mul(w, FFT_IN[k + h/2]);
                
                FFT_IN[k] = complex_add(u, t);
                FFT_IN[k + h/2] = complex_sub(u, t);
                
                w = complex_mul(w, wn);//以 wn 为间隔递增
            }
        }
    }
    
//    if (On == -1) 
//		{
//        for (int i = 0; i < Len/2; i++) 
//				{
//            FFT_IN[i].x /= Len;
//						FFT_IN[i].y /= Len;
//        }
//    }
//		
		for(uint16_t i=0;i<Len/2;i++)
		{
			FFT_RESULT[i]=complex_mode(FFT_IN[i]);
		}
}



/**
  * @brief  具有旋转因子预计算的FFT函数
  * @param  FFT_IN 					采样数组
  * @param  FFT_RESULT 			输出结果数组
  * @param  Len 						数组长度
  * @note   FFT的递推形式函数:时间复杂度（nlog(n))
  */
void FFT_WithPreTwiddle(Complex *FFT_IN,float *FFT_RESULT, uint16_t Len) 
{
    change(FFT_IN, Len);//位逆序置换
    uint8_t cnt=0;
	
    for (uint16_t h = 2; h <= Len; h <<= 1) 
		{
        Complex wn;										//wn：当前单位复根的间隔
				wn.x = FFT_wn_Table[cnt].x;
        wn.y = FFT_wn_Table[cnt].y;  // 注意符号处理
				cnt++;
        for (uint16_t j = 0; j < Len; j += h)
				{
            Complex w;			//计算当前单位复根，一开始是w,之后是以 wn 为间隔递增
            w.x = 1.0;
            w.y = 0.0;
					
            for (uint16_t k = j; k < j + h/2; k++)//蝶形运算
						{
                Complex u = FFT_IN[k];
                Complex t = complex_mul(w, FFT_IN[k + h/2]);
                
                FFT_IN[k] = complex_add(u, t);
                FFT_IN[k + h/2] = complex_sub(u, t);
                
                w = complex_mul(w, wn);//以 wn 为间隔递增

            }
        }
    }
    

//		for (int i = 0; i < Len/2; i++) 
//		{
//				FFT_IN[i].x /= Len;
//				FFT_IN[i].y /= Len;
//		}
//		
		for(uint16_t i=0;i<Len/2;i++)
		{
			FFT_RESULT[i]=complex_mode(FFT_IN[i]);
		}
}


void SDFT_Init(SDFT* sdft, uint16_t M, uint16_t k,float *buffer,float *sin_table,float *cos_table) 
{
    sdft->M = M;
    sdft->k = k;
		sdft->Cn = 2.0f / M;
    sdft->A_n = 0;
		sdft->B_n = 0;
		sdft->index = 0;
		sdft->buffer = buffer;
	
    for (uint16_t m = 0; m < M; m++) 
		{
        float theta = (2.0f * 3.1415926f * k * m) / M;
        cos_table[m] = arm_cos_f32(theta);
        sin_table[m] = arm_sin_f32(theta);
    }
		
		sdft->sin_table = sin_table;
		sdft->cos_table = cos_table;

    // 清空缓冲区
    for (uint16_t i = 0; i < M; i++) 
		{
        sdft->buffer[i] = 0.0f;
    }		

}

void SDFT_update(SDFT* sdft, float input_new) 
{
    // 保存旧值用于更新
    float data_old = sdft->buffer[sdft->index];

    // 更新缓冲区 
    sdft->buffer[sdft->index] = input_new;
    sdft->index = (sdft->index + 1) % sdft->M;

		// 递推更新
		sdft->A_n += (sdft->Cn) * ((input_new - data_old) * sdft->cos_table[sdft->index]);
		sdft->B_n += (sdft->Cn) * ((input_new - data_old) * sdft->sin_table[sdft->index]);
		
}


float SDFT_magnitude(SDFT* sdft) 
{
		Complex temp ;
		temp.x = sdft->A_n;
		temp.y = sdft->B_n;
    return complex_mode(temp);
}


float SDFT_phase(SDFT sdft) 
{
    return atan2f(sdft.A_n, sdft.B_n);
}



