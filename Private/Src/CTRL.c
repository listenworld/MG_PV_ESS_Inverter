#include "CTRL.h"


CCMRAM SENSOR_DATA sensor_data = {0};
CCMRAM StateMachine_t state_machine = {STATE_Init};
CCMRAM Control_Param_t control_param = {0};	



void CTRL_Init(void)
{
	// 初始化状态机

	// 初始化控制参数
	control_param.BAT_V_set = 0.0f;
	control_param.BAT_I_set = 3.0f;
	control_param.PV_V_set = 0.0f;
	control_param.PV_I_set = 0.0f;
	control_param.BUS_V_set = 13.0f;	


	PI_Position_Init(&pi_bat_v, 0.5f, 3.0f,0.00005f, 0.0f, 3.0f,0.0f, 3.0f);
	PI_Position_Init(&pi_bat_i, 0.0055f, 7.0f,0.00005f, 0.0f, 0.95f,0.05f, 0.95f);




}














void MG_Loop(void)
{
	// 逆变器循环
	//处理ADC1的转换完成
	ADC1_to_value(); 

}

void Bat_Loop(void)
{
	// 电池循环
	//处理ADC2的转换完成
	ADC2_to_value();  

	if(sensor_data.BAT_V > 8)
	{
		float bat_err_v = control_param.BUS_V_set - sensor_data.BUS_V;
		float bat_output_v = PI_Position_Update(&pi_bat_v, bat_err_v);
		float bat_err_i = bat_output_v - sensor_data.BAT_I;
		float bat_output_i = PI_Position_Update(&pi_bat_i, bat_err_i);

		bat_output_i = bat_output_i * 6800;

		HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_C].CMP1xR = (uint16_t)bat_output_i;
	}


}

void MPPT_Loop(void)
{
	// MPPT循环
	//处理ADC3的转换完成
	ADC3_to_value();  



	

}








/**
 * @brief ADC采样值转换为实际物理量
 * 
 * 此函数将三个ADC模块的原始采样值转换为实际物理量值。
 * 转换公式: 实际值 = (ADC原始值 - 偏移量) * 电压转换系数 * 硬件系数
 * 其中 0.000805664f = 3.3V / 4096 (12位ADC参考电压转换系数)
 * 
 * @note 需确保ADC缓冲区和偏移量已在其他地方正确初始化
 */
void ADC1_to_value(void)
{
	// ADC1通道: 逆变器母线电压、电网电压、电感电流、输出电压
	sensor_data.BUS_V = ((float)AD1_Buf[ADC1_BUS_V] - sensor_data.BUS_V_offest) * 0.000805664f * BUS_V_coefficient;  // 母线电压
	sensor_data.UG = ((float)AD1_Buf[ADC1_UG] - sensor_data.UG_offest) * 0.000805664f * UG_coefficient;              // 电网电压
	sensor_data.IL = ((float)AD1_Buf[ADC1_IL] - sensor_data.IL_offest) * 0.000805664f * IL_coefficient;              // 电感电流
	sensor_data.UO = ((float)AD1_Buf[ADC1_UO] - sensor_data.UO_offest) * 0.000805664f * UO_coefficient;              // 输出电压

}

void ADC2_to_value(void)
{
	// ADC2通道: 电池电压、电池电流
	sensor_data.BAT_V = (float)AD2_Buf[ADC2_BAT_V] * 0.000805664f * BAT_V_coefficient;  // 电池电压
	sensor_data.BAT_I = -(float)((int16_t)AD2_Buf[ADC2_BAT_I]) * 0.000805664f * BAT_I_coefficient;  // 电池电流

}

void ADC3_to_value(void)
{
	// ADC3通道: 光伏电压、光伏电流
	sensor_data.PV_V = (float)AD3_Buf[ADC3_PV_V] * 0.000805664f * PV_V_coefficient;      // 光伏电压
	sensor_data.PV_I = (float)AD3_Buf[ADC3_PV_I] * 0.000805664f * PV_I_coefficient;      // 光伏电流
	
}







void Set_Fault_Threshold(uint8_t type, float threshold)
{
	// 设置故障阈值
	switch(type)
	{
		case ADC1_BUS_V: //母线电压过压
		{
			uint32_t dac_value = (uint32_t)(threshold / BUS_V_coefficient / 3.3f * 4096.0f);
			dac_value = dac_value > 4095 ? 4095 : dac_value;
		    HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, dac_value);
			break;			
		}
		case ADC1_IL: //电感电流过流
		{
			uint32_t dac_value = (uint32_t)(threshold / IL_coefficient / 3.3f * 4096.0f) + 2045;
			dac_value = dac_value > 4095 ? 4095 : dac_value;
		    HAL_DAC_SetValue(&hdac3, DAC_CHANNEL_1, DAC_ALIGN_12B_R, dac_value);	
			break;
		}
		case ADC2_BAT_I: //电池电流过流
		{
			uint32_t dac_value = (uint32_t)(threshold / BAT_I_coefficient / 3.3f * 4096.0f) + 2030;
			dac_value = dac_value > 4095 ? 4095 : dac_value;
		    HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_2, DAC_ALIGN_12B_R, dac_value);	
			break;
		}
		default:
		{
			break;
		}
	}
}

