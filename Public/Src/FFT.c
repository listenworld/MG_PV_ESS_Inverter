/**
  ******************************************************************************
  * @file    FFT.c
  * @brief   快速傅里叶变换算法实现
	* @version V1.5
	* @author lilang
	* @create  2025-05-24
	* @update	 2026-02-01
  ******************************************************************************
  * @attention		如果单片机空间足够大，可以用dsp库提供的fft函数,运算更快。
  *   v1.0 (2025-05-24)
  *     - 实现基础DFT函数
  *     - 实现无预计算FFT函数
  *     - 实现带预计算FFT函数
	* 	@note 以16个采样点为例，经过测试，DFT函数运行一次要23393个时钟周期；不带预计算的FFT
	*					函数运行一次要5109个时钟周期；带有预计算的FFT函数运行一次要4609个时钟周期；DSP库
	*					的FFT函数运行一次要2230个时钟周期。
	* 
	*   v1.1 (2025-08-01)
  *     - 实现SDFT(基于滑窗的离散傅里叶变换)
	* 	@note 经过测试，每进行一次SDFT，只需1us以内。
  * 
	*   v1.2 (2025-08-20)
  *     - 将FFT的变量封装成结构体,将函数改成基于结构体实现的方式,本以为计算速度会更快，
	*			- 但在输入数组较多时，计算速度反而更慢,可能是由于单片机缓冲区不够大，导致的原因吧，这个问题暂时无法解决。
  * 	@note 本次以1024个采样点为例，DFT函数运行一次要554.662ms；不带预计算的FFT函数运行一次要2.860ms；
	*					带有预计算的FFT函数运行一次要3.050ms；结构体封装的FFT函数要3.212ms;	本次更新在STM32g474RBT6单片机上，由于
	*					ROM空间不足，无法使用DSP库的fft函数进行测试。
	*
	*		v1.3 (2025-08-21)
	*			- 加入了窗函数，添加了4中窗函数类型（汉宁窗，汉明窗，布莱克曼窗，平顶窗）。
  *   v1.4 (2026-01-29)
  *     - 优化窗函数计算过程。
	*
  *   v1.5 (2026-02-01)
  *     - 整体优化了FFT计算流程，梳理了FFT的代码架构，编写了谐波分析的代码，可以检测THD等谐波相关参数了。
  *
  * 创建者: lilang
  * 维护者: lilang
  * 
  * 依赖库: 
  *   arm_math.h
	*   Complex.h
  * 
  * 
  ******************************************************************************
  */

#include "FFT.h"
#include <stdint.h>



/**
  * @brief  初始化FFT位逆序索引表
  * @param  fft: FFT结构体指针
  * @retval 无
  * @note   生成按位反转的索引表，用于FFT计算中的数据重排
  */
static void FFT_Bit_Reverse_Table_Init(FFT_t *fft) 
{
		// 分配内存用于存储位反转索引
    fft->bit_reverse[0] = 0;//初值赋为0，防止影响后面结果
    
    // 生成逆序索引表
    for (uint16_t i = 1; i < fft->fft_size; i++) 
		{
        fft->bit_reverse[i] = fft->bit_reverse[i >> 1] >> 1;
        if (i & 1) 
				{
            fft->bit_reverse[i] |= fft->fft_size >> 1;
        }
    }

}

/**
  * @brief  应用位逆序重排数据
  * @param  fft: FFT结构体指针
  * @retval 无
  * @note   将数据按位反转顺序重新排列，为蝶形运算做准备
  */
static void FFT_Apply_Bit_Reversal(FFT_t *fft) 
{
		// 按位反转顺序交换元素
    uint16_t size = fft->fft_size;
    uint16_t *reverse = fft->bit_reverse;

    for (uint16_t i = 0; i < size; i++) 
		{
        if (i < reverse[i]) 
				{
            Complex temp = fft->data[i];
            fft->data[i] = fft->data[reverse[i]];
            fft->data[reverse[i]] = temp;
        }
    }

}

/**
  * @brief  初始化旋转因子表
  * @param  fft: FFT结构体指针
  * @retval 无
  * @note   预计算各层的旋转因子（Twiddle Factors），优化FFT计算性能
  */
static void FFT_twiddle_Table_Init(FFT_t *fft)
{
    // 预计算旋转因子表
    for (uint16_t h = 2, cnt = 0; h <= fft->fft_size; h <<= 1, cnt++) 
    {
        fft->twiddle_factors[cnt].x = arm_cos_f32(2 * PI / h);
        fft->twiddle_factors[cnt].y = arm_sin_f32(fft->direction * 2 * PI / h);  // 旋转因子的虚部，方向决定正负
    }
}

/**
  * @brief  初始化窗函数系数表
  * @param  fft: FFT结构体指针
  * @retval 无
  * @note   根据选择的窗类型生成对应的窗函数系数，支持矩形、汉宁、汉明等窗
  */
static void FFT_Window_Function_Init(FFT_t *fft) 
{
	switch(fft->window_type)
	{
		case FFT_WINDOW_RECTANGULAR:// 矩形窗
			for(uint16_t i=0;i<fft->fft_size;i++)
			{
				fft->window_coeffs[i] = 1.0f;
			}
			break;
		case FFT_WINDOW_HANNING:// 汉宁窗
			for(uint16_t i=0;i<fft->fft_size;i++)
			{
				fft->window_coeffs[i] = (0.5f-0.5f*arm_cos_f32((2*PI*i)/(fft->fft_size-1)));
			}
			break;
		case FFT_WINDOW_HAMMING:// 汉明窗
			for(uint16_t i=0;i<fft->fft_size;i++)
			{
				fft->window_coeffs[i] = (0.54f-0.46f*arm_cos_f32((2*PI*i)/(fft->fft_size-1)));
			}
			break;		
		case FFT_WINDOW_BLACKMAN:// 布莱克曼窗
			for(uint16_t i=0;i<fft->fft_size;i++)
			{
				float cos_theta = (2*PI*i)/(fft->fft_size-1);
				fft->window_coeffs[i] = (0.42f-0.5f*arm_cos_f32(cos_theta)+0.08f*arm_cos_f32(2*cos_theta));
			}
			break;		
		case FFT_WINDOW_FLATTOP:// 平顶窗
			for(uint16_t i=0;i<fft->fft_size;i++)
			{
				float cos_theta = (2*PI*i)/(fft->fft_size-1);
				fft->window_coeffs[i] = (0.215578948f - 0.41663158f * arm_cos_f32(cos_theta)		\
				+ 0.277263158f * arm_cos_f32(2 * cos_theta) - 0.083578947f * arm_cos_f32(3 * cos_theta)	\
				+ 0.006947368f * arm_cos_f32(4 * cos_theta));
			}
			break;		
		default:break;
	}

}

/**
  * @brief  对输入数据应用窗函数
  * @param  fft: FFT结构体指针
  * @retval 无
  * @note   将时域数据乘以窗系数，并初始化虚部为0，转换为复数格式
  */
static void FFT_Add_Window_Function(FFT_t *fft)
{
  uint16_t size = fft->fft_size;
  if(fft->window_type == FFT_WINDOW_RECTANGULAR)
  {
    // 应用窗函数并转换为复数
    for (uint16_t i = 0; i < size; i++) 
    {
        fft->data[i].y = 0.0f;  // 虚部为0
    } 
  }
  else 
  {
    // 应用窗函数并转换为复数
    for (uint16_t i = 0; i < size; i++) 
    {
        fft->data[i].x = fft->data[i].x * fft->window_coeffs[i];
        fft->data[i].y = 0.0f;  // 虚部为0
    }    
  }

}

/**
  * @brief  初始化FFT处理器
  * @param  fft: FFT结构体指针
  * @param  normalize: 是否归一化标志（0:不归一化, 1:归一化）
  * @param  direction: FFT方向（1:正变换, -1:逆变换）
  * @param  window_type: 窗函数类型
  * @retval 无
  * @note   配置FFT参数并初始化相关查找表，必须在FFT计算前调用
  */
void FFT_Init(FFT_t *fft, uint8_t normalize,int8_t direction, FFT_WindowType window_type)
{
#if ((FFT_MAX_SIZE & (FFT_MAX_SIZE - 1)) != 0)
    #error "FFT_MAX_SIZE must be a power of 2"
#endif
#if ((FFT_WORKING_SIZE & (FFT_WORKING_SIZE - 1)) != 0)
    #error "FFT_WORKING_SIZE must be a power of 2"
#endif
#if (FFT_WORKING_SIZE > FFT_MAX_SIZE)
    #error "FFT_WORKING_SIZE must be less than FFT_MAX_SIZE"
#endif

  fft->sample_counter = 0;
  fft->fft_size = FFT_WORKING_SIZE;
  fft->normalize = normalize;
  fft->direction = direction;
  fft->window_type = window_type;

  FFT_Bit_Reverse_Table_Init(fft);
  FFT_twiddle_Table_Init(fft);
  FFT_Window_Function_Init(fft);

  fft->initialized = 1;

}

/**
  * @brief  执行蝶形运算
  * @param  fft: FFT结构体指针
  * @retval 无
  * @note   实现基2时间抽取（DIT）FFT算法的蝶形运算核心部分
  */
static void FFT_butterfly_Calc(FFT_t *fft)
{
    uint16_t cnt = 0;
    uint16_t size = fft->fft_size;
    // 迭代进行蝶形运算		
	  for (uint16_t h = 2; h <= size; h <<= 1) 
		{  
        uint16_t half_h = h >> 1;

				// 计算当前层的旋转因子
				Complex wn;										//wn：当前单位复根的间隔
        wn = fft->twiddle_factors[cnt];// 旋转因子

        cnt++;

				for (uint16_t j = 0; j < size; j += h)
				{
            Complex w;			//计算当前单位复根，一开始是w,之后是以 wn 为间隔递增
            w.x = 1.0f;
            w.y = 0.0f;

            uint16_t k_max = j + half_h;
            for (uint16_t k = j; k < k_max; k++)//蝶形运算
						{
                uint16_t tk = k + half_h;
                // 蝶形运算：U + W*T 和 U - W*T
                Complex u = fft->data[k];
                Complex t = complex_mul(w, fft->data[tk]);
                
                fft->data[k] = complex_add(u, t);
                // if(h != size)
                  fft->data[tk] = complex_sub(u, t);
                
                // 更新旋转因子
                if(k != (k_max-1))
                  w = complex_mul(w, wn);//以 wn 为间隔递增

            }
        }
    }


}

/**
  * @brief  执行FFT计算
  * @param  fft: FFT结构体指针
  * @retval 无
  * @note   完整的FFT计算流程：加窗 → 位逆序重排 → 蝶形运算
  */
void FFT_Calc(FFT_t *fft)
{
  //添加窗函数
  FFT_Add_Window_Function(fft);

  // 位逆序置换 - 将数据按位反转顺序重新排列
  FFT_Apply_Bit_Reversal(fft);	

  // 迭代进行蝶形运算		
	FFT_butterfly_Calc(fft);

}



/**
  * @brief  计算FFT结果的幅度谱
  * @param  fft: FFT结构体指针
  * @retval 无
  * @note   计算前N/2个点的幅度谱，考虑窗函数的幅度校正系数
  */
void FFT_magnitude(FFT_t* fft) 
{
  float Cn = 0;

  if(fft->normalize == 1)
  {
    switch(fft->window_type)
    {
      case FFT_WINDOW_RECTANGULAR:// 矩形窗
        Cn = 2.0f / fft->fft_size;
        break;
      case FFT_WINDOW_HANNING:// 汉宁窗
        Cn = 4.0f / fft->fft_size;
        break;
      case FFT_WINDOW_HAMMING:// 汉明窗
        Cn = 3.7036f / fft->fft_size;
        break;		
      case FFT_WINDOW_BLACKMAN:// 布莱克曼窗
        Cn = 4.762 / fft->fft_size;
        break;		
      case FFT_WINDOW_FLATTOP:// 平顶窗
        Cn = 9.281f / fft->fft_size;
        break;		
      default:break;
    }

		for(uint16_t i = 0;i < (fft->fft_size>>1);i++)
    {
      fft->magnitude[i] = Cn * complex_mode(fft->data[i]);
    }	

  }
  else 
  {
    switch(fft->window_type)
    {
      case FFT_WINDOW_RECTANGULAR:// 矩形窗
        Cn = 1.0f;
        break;
      case FFT_WINDOW_HANNING:// 汉宁窗
        Cn = 2.0f;
        break;
      case FFT_WINDOW_HAMMING:// 汉明窗
        Cn = 1.8518f;
        break;		
      case FFT_WINDOW_BLACKMAN:// 布莱克曼窗
        Cn = 2.3810f;
        break;		
      case FFT_WINDOW_FLATTOP:// 平顶窗
        Cn = 4.6405f;
        break;		
      default:break;
    }

		for(uint16_t i = 0;i < (fft->fft_size>>1);i++)
		{
			fft->magnitude[i] = Cn * complex_mode(fft->data[i]);
		}	  
  }

}

/**
  * @brief  初始化谐波分析器
  * @param  proc: 谐波分析器结构体指针
  * @param  fo: 基波频率（Hz）
  * @param  fs: 采样频率（Hz）
  * @param  max_harmonics: 最大分析的谐波次数
  * @param  window_type: 窗函数类型
  * @retval 无
  * @note   配置谐波分析参数并初始化内部FFT处理器
  */
void Harmonic_Analyzer_Init(Harmonic_Analyzer_t *proc,float fo,float fs,uint8_t max_harmonics ,FFT_WindowType window_type)
{
  FFT_Init(&proc->fft,1,1,window_type);
  
  proc->fo = fo;
  proc->fs = fs;
  proc->delta_f = fs / proc->fft.fft_size;

  proc->max_harmonics = max_harmonics;

  if(proc->max_harmonics > FFT_MAX_HARMONICS)
  {
    proc->max_harmonics = FFT_MAX_HARMONICS;
  }

  proc->state = HAS_STATE_IDLE;

  for(uint8_t i = 0;i<proc->max_harmonics;i++)
  {
    proc->result.harmonics[i] = 0.0f;
  }


  proc->result.detected_freq = 0.0f;
  proc->result.amplitude = 0.0f;
  proc->result.THD = 0.0f;
  proc->result.harmonics_count = 0;

  proc->fft.sample_counter = 0;


}

/**
  * @brief  计算总谐波畸变率（THD）
  * @param  magnitude: 幅度谱数组指针
  * @param  max_bin: 最大频点索引
  * @param  fundamental_bin: 基波频点索引
  * @param  max_harmonics: 最大谐波次数
  * @retval THD百分比值
  * @note   计算从2次到max_harmonics次谐波的THD，采用峰值搜索增强抗干扰能力
  */
static float THD_Calc(const float *magnitude,float *harmonics, uint16_t max_bin,uint16_t fundamental_bin, uint8_t max_harmonics)
{

    float fundamental_power = magnitude[fundamental_bin];
    float harmonic_power = 0.0f;
    if(fundamental_power > 0.1f)
    {
      harmonics[0] = magnitude[0]/fundamental_power;  
      harmonics[1] = 1;
    }
    else
    {
      harmonics[0] = 0.0f;
      harmonics[1] = 0.0f;
    }
    // 计算谐波功率（2次到max_harmonics次）
    for (int h = 2; h <= max_harmonics; h++) 
    {
        uint16_t harmonic_bin = fundamental_bin * h;
        if (harmonic_bin < max_bin) 
        {
            // 取谐波周围3个bin的最大值（抗干扰）
            float harmonic_value = 0;
            for (int offset = -1; offset <= 1; offset++)
            {
                uint16_t idx = harmonic_bin + offset;
                if (idx < max_bin && magnitude[idx] > harmonic_value) 
                {
                    harmonic_value = magnitude[idx];
                    if(harmonic_value > 0.1f)
                    {
                      harmonics[h] = harmonic_value/fundamental_power;  //更新谐波幅度
                    }
                    else
                    {
                      harmonics[h] = 0.0f;
                    }
                }
            }
            harmonic_power += harmonic_value * harmonic_value;
        }
    }
    
    return (fundamental_power > 0.1f) ? sqrtf(harmonic_power) / fundamental_power * 100.0f : 0.0f;
}


/**
  * @brief  执行谐波分析处理
  * @param  proc: 谐波分析器结构体指针
  * @retval 无
  * @note   基于FFT结果计算基波频率、幅度和各次谐波信息，最后计算THD
  */
void Harmonic_process(Harmonic_Analyzer_t *proc)
{   
    // 1. 准备数据
    uint16_t size = proc->fft.fft_size;
    uint16_t max_bin = size >> 1;  // 有效频点数
    float *magnitude = proc->fft.magnitude;
    float sample_rate = proc->fs;
    float expected_freq = proc->fo;
    
    // 2. 查找基波频率的数组位数
    uint16_t fundamental_bin = (uint16_t)(expected_freq / proc->delta_f + 0.5f); //四舍五入
    
    // 3. 计算基波信息    
    proc->result.detected_freq = (float)fundamental_bin * sample_rate / size;
    proc->result.amplitude = magnitude[fundamental_bin];

    uint16_t max_possible_harmonics = max_bin / fundamental_bin;
    proc->result.harmonics_count = (max_possible_harmonics < proc->max_harmonics) ? max_possible_harmonics : proc->max_harmonics;
    // 4. 计算THD
    proc->result.THD = THD_Calc(magnitude,proc->result.harmonics, max_bin, fundamental_bin, proc->max_harmonics);
    
}

/**
  * @brief  采集时域数据样本
  * @param  proc: 谐波分析器结构体指针
  * @param  input: 输入采样值
  * @retval 无
  * @note   在采样状态下将输入数据填充到FFT缓冲区，通常由定时器中断调用
  */
void FFT_Sample(Harmonic_Analyzer_t *proc,float input)
{
  if(proc->state == HAS_STATE_SAMPLING) //当处于采样状态时，开始采样填充数组
  {
    if(proc->fft.sample_counter < proc->fft.fft_size)
    {
      proc->fft.data[proc->fft.sample_counter].x = input;

      proc->fft.sample_counter++;          
    }
  }
}


/**
  * @brief  谐波分析器状态机执行函数
  * @param  proc: 谐波分析器结构体指针
  * @retval 无
  * @note   主循环中周期性调用的状态机，管理采样、处理、结果输出的完整流程
  */
void Harmonic_Analyzer_execute(Harmonic_Analyzer_t *proc)
{
    switch (proc->state) {
        case HAS_STATE_IDLE:
            // 等待启动信号
            if (proc->start_flag == 1) 
            {
                proc->start_flag = 0; 
                proc->state = HAS_STATE_SAMPLING;
                proc->fft.sample_counter = 0;
            }
            break;
            
        case HAS_STATE_SAMPLING:
            // 采样过程（在定时器中断中完成）
            // 主循环只需检查是否完成
            if (proc->fft.sample_counter >= proc->fft.fft_size) 
            {
                proc->state = HAS_STATE_BUFFER_READY;
            }
            break;
            
        case HAS_STATE_BUFFER_READY:
            // 开始处理
            proc->state = HAS_STATE_PROCESSING;
            break;
            
        case HAS_STATE_PROCESSING:
            // 执行FFT处理
            FFT_Calc(&proc->fft);
            FFT_magnitude(&proc->fft); 
            Harmonic_process(proc);
            proc->state = HAS_STATE_COMPLETE;
            break;
            
        case HAS_STATE_COMPLETE:
            proc->state = HAS_STATE_IDLE;
            
            // 处理完成，可以读取结果
            // if (results_read_complete()) {
            //     proc->state = HAS_STATE_IDLE;  // 回到空闲状态
            // }
            break;
    }
}

















/**
  * @brief  离散傅里叶变换(DFT)函数
  * @param  FFT_IN: 输入复数数组
  * @param  FFT_RESULT: 输出幅度谱数组
  * @param  Len: 数组长度
  * @retval 无
  * @note   直接实现DFT算法，时间复杂度O(N^2)
  */
void DFT(Complex *FFT_IN,float *FFT_RESULT,uint16_t Len)
{
	uint16_t i,f;
	float a,b;
	
  // 对每个频率点计算DFT
	for(f=0;f<Len/2;f++)
	{
		a=0;
		b=0;
    // 计算实部和虚部
		for(i=0;i<Len;i++)
		{
			a+=FFT_IN[i].x*arm_cos_f32((-2)*3.1415926f/Len*i*f);
			b+=FFT_IN[i].x*arm_sin_f32((-2)*3.1415926f/Len*i*f);		
		}	

    // 计算幅度
		arm_sqrt_f32((a*a+b*b),&FFT_RESULT[f]);
	}
}


/**
  * @brief  初始化滑动DFT(SDFT)结构体
  * @param  sdft: SDFT结构体指针
  * @param  M: 窗口大小
  * @param  k: 要分析的频率bin索引
  * @param  buffer: 数据缓冲区指针
  * @param  sin_table: 正弦表指针
  * @param  cos_table: 余弦表指针
  * @retval 无
  * @note   SDFT适用于实时处理，每次只处理一个新样本
  */
void SDFT_Init(SDFT* sdft, uint16_t M, uint16_t k,float *buffer,float *sin_table,float *cos_table) 
{
    sdft->M = M;
    sdft->k = k;
		sdft->Cn = 2.0f / M;					// 归一化系数
    sdft->A_n = 0;								// 实部初始值
		sdft->B_n = 0;								// 虚部初始值
		sdft->index = 0;							// 缓冲区索引初始值
		sdft->buffer = buffer;
	
		// 预计算正弦和余弦表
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

/**
  * @brief  更新SDFT计算
  * @param  sdft: SDFT结构体指针
  * @param  input_new: 新输入样本
  * @retval 无
  * @note   使用递推公式更新DFT结果，效率高于重复计算完整DFT
  */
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

/**
  * @brief  计算SDFT结果的幅度
  * @param  sdft: SDFT结构体指针
  * @retval 当前频率bin的幅度
  */
float SDFT_magnitude(SDFT* sdft) 
{
		Complex temp ;
		temp.x = sdft->A_n;
		temp.y = sdft->B_n;
    return complex_mode(temp);
}

/**
  * @brief  计算SDFT结果的相位
  * @param  sdft: SDFT结构体
  * @retval 当前频率bin的相位(弧度)
  */
float SDFT_phase(SDFT sdft) 
{
    return atan2f(sdft.A_n, sdft.B_n);
}



