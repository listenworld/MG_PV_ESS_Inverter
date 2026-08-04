#include "CTRL.h"


CCMRAM SENSOR_DATA sensor_data = {0};
CCMRAM StateMachine_t state_machine = {STATE_INIT};
CCMRAM Control_Param_t control_param = {0};	


CCMRAM QPR_t qpr_v;
CCMRAM PMR_t pmr_i;
CCMRAM VSG_t vsg;	
CCMRAM SOGI_PLL_t sogi_pll_UG;	
CCMRAM RMS_t rms_UO;
CCMRAM RMS_t rms_UG;	
CCMRAM RMS_t rms_IL;	
CCMRAM PQ_t pq;	


CCMRAM PI_Position_t pi_bat_v;
CCMRAM PI_Position_t pi_bat_i;

LPF_1st lpf_1st_BAT_I;

//MPPT相关
CCMRAM PI_Position_t pi_mppt_v;
MVF mvf_v;
MVF mvf_i;

// BMS 相关全局变量-----------------
CCMRAM static float battery_soc = 50.0f;          // 当前 SOC（%）
CCMRAM static float accumulated_Ah = 0.0f;        // 累积安时数（Ah）
// 预计算常数：100ms 内，1A 电流对应的 SOC 变化量 (%)
// 计算过程：1A * (0.1s / 3600s) / 6Ah * 100% = 2.7778e-4 %
CCMRAM static float SOC_DELTA_PER_AMP = (0.1f / 3600.0f) * (100.0f / BATTERY_CAPACITY_AH);
// 预计算安时累积常数（可选）
CCMRAM static float AH_DELTA_PER_AMP = 0.1f / 3600.0f; // = 2.7778e-5 Ah/A

//电量计
// 1ms 对应的小时数： 1 / (1000ms/s * 3600s/h) = 1 / 3,600,000
static const float MS_TO_HOURS = 1.0f / 3600000.0f; 


Harmonic_Analyzer_t harmonic_analyzer = {0};	



float bat_output_v = 0;
float bat_output_i = 0;
float mppt_output_v = 0;	
int32_t sin_data = 0 ;

void CTRL_Init(void)
{
	// 初始化状态机

	// 初始化控制参数
	control_param.BAT_V_set = 0.0f;
	control_param.BAT_I_set = 0.0f;
	control_param.BUS_V_set = BUS_V_TARGET;
	control_param.MPPT_V_set = 0.0f;		//MPPT参考电压设置
	control_param.MPPT_P = 0.0f;

	control_param.Pref = 50.0f;
	control_param.Qref = 0.0f;


	state_machine.flag_t.data_ui_flag = 0;	//默认不显示数据界面	
	state_machine.flag_t.auto_dispatch_en = 0;	//默认手动模式
	state_machine.flag_t.FFT_en = 0;		//默认禁用FFT分析

	/*-------------------------------------逆变器参数-------------------------------------*/	
	/* 初始化逆变器控制参数 */

	INV_Init();

	/*-------------------------------------电池参数-------------------------------------*/			
	/* 初始化电池控制参数 */
	PI_Position_Init(&pi_bat_v, 1.0f, 1.0f,0.00005f, BAT_CURRENT_MIN, BAT_CURRENT_MAX,BAT_CURRENT_MIN, BAT_CURRENT_MAX);
	PI_Position_Init(&pi_bat_i, 0.0055f, 7.0f,0.00005f, 0.0f, 0.95f,BAT_DUTY_MIN, BAT_DUTY_MAX);
		
	LPF_1st_Init(&lpf_1st_BAT_I,2.0f,0.00005f,0);


	/*-------------------------------------MPPT参数-------------------------------------*/			
	/* 初始化MPPT控制参数 */
	PI_Position_Init(&pi_mppt_v, 0.01f, 1.1f,0.00005f, 0.0f, 0.95f,MPPT_DUTY_MIN, MPPT_DUTY_MAX);	

	Moving_filter_init(&mvf_v,8);
	Moving_filter_init(&mvf_i,8);
	
	
	


}


void INV_Init(void)
{
	/* 初始化逆变器控制参数 */
  	VSG_Init(&vsg,0.00005f);
  	QPR_Init(&qpr_v, 0.00969f, 0.00059f * 8692.55f, 0.00005f, 0.5f, 50.0f);
  	PMR_Init(&pmr_i);

	SOGI_PLL_Init(&sogi_pll_UG,50,1,0.00005f);
  	RMS_Init(&rms_UO,400,0.000805664f * UO_coefficient,0);
  	RMS_Init(&rms_UG,400,0.000805664f * UG_coefficient,0);
  	RMS_Init(&rms_IL,400,0.000805664f * IL_coefficient,0);	
  	PQ_Init(&pq,1,50,10,0.00005f);	
	
	
}

void task_main(void)
{
	switch(state_machine.current_state) 
	{
	case STATE_INIT:		//初始化阶段	
	{
		CTRL_Init();	//初始化控制参数	

		state_machine.flag_t.BUS_V_is_stable_flag = 0;		//母线电压稳定标志位为0	

		HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TA1|HRTIM_OUTPUT_TA2); //关闭TIMER_A的波形输出	
		HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TC1|HRTIM_OUTPUT_TC2); //关闭TIMER_C的波形输出			
		HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TD1|HRTIM_OUTPUT_TD2); //关闭TIMER_D的波形输出			
		HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TE1|HRTIM_OUTPUT_TE2); //关闭TIMER_E的波形输出				
		
		HAL_GPIO_WritePin(RELAY_GPIO_Port,RELAY_Pin,GPIO_PIN_RESET);//继电器关闭  	

		HRTIM1->sCommonRegs.ODISR &= ~(HRTIM_ODISR_TD1ODIS|HRTIM_ODISR_TD2ODIS); //清除输出禁止状态--光伏	
		HRTIM1->sCommonRegs.ODISR &= ~(HRTIM_ODISR_TC1ODIS|HRTIM_ODISR_TC2ODIS); //清除输出禁止状态--电池	
		HRTIM1->sCommonRegs.ODISR &= ~(HRTIM_ODISR_TA1ODIS|HRTIM_ODISR_TA2ODIS); //清除输出禁止状态--逆变器
		HRTIM1->sCommonRegs.ODISR &= ~(HRTIM_ODISR_TE1ODIS|HRTIM_ODISR_TE2ODIS); //清除输出禁止状态--逆变器

		state_machine.current_state=STATE_WAIT;			
		break;	
	}
	case STATE_WAIT:		//等待稳定阶段	
	{
		static uint16_t delay_cnt = 0;
		
		if(sensor_data.BAT_V > BAT_START_V)	delay_cnt++;	//电池电压达到启动阈值
		else 								delay_cnt=0;


		if(delay_cnt>1000) 
		{
			if(state_machine.flag_t.start_flag == 1)//开始标志位为1
			{
				HRTIM1->sCommonRegs.OENR |=HRTIM_OENR_TC1OEN |HRTIM_OENR_TC2OEN; //重新使能输出--电池
				HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_C].CMP1xR = (uint16_t)HRTIM_BAT_ARR*BAT_DUTY_MIN;


				delay_cnt = 0;
				control_param.BUS_V_set = sensor_data.BUS_V;	//母线电压目标值设置为当前母线电压,用于软启动初始值	
				state_machine.current_state=STATE_BAT_START;	//电池启动阶段-->稳定母线电压	
			}
		}		
		break;		
	}			
	case STATE_BAT_START://电池启动阶段-->稳定母线电压		
	{
		/* 软启动第二步：开启下管，稳定母线电压 */	
		if(control_param.BUS_V_set > BUS_V_TARGET)
		{
			control_param.BUS_V_set = BUS_V_TARGET;	
		}
		else		
		{
			control_param.BUS_V_set += 0.01f;
		}	


		/* 执行电池恒压控制任务 */


		/* 判断母线电压是否稳定 */
		static uint16_t Bus_V_cnt = 0;

		if((sensor_data.BUS_V > (BUS_V_TARGET - 2.0f)) && (sensor_data.BUS_V < (BUS_V_TARGET + 2.0f)))		//母线电压达到目标值
		{
			Bus_V_cnt++;
			if(Bus_V_cnt > 500)
			{
				Bus_V_cnt = 0;
				state_machine.flag_t.BUS_V_is_stable_flag = 1;		//母线电压稳定标志位为1
			}	
		}
		else
		{
			Bus_V_cnt = 0;
		}
	
		if(state_machine.flag_t.BUS_V_is_stable_flag == 1 && state_machine.flag_t.grid_flag == 1)	//母线电压稳定 and 网侧电压存在 and 并网标志位为1	
		{
			
			if(state_machine.run_mode == PV_MODE_ON_GRID && sensor_data.UG > 20.0f)	//并网运行 and 网侧电压存在
			{
				Bus_V_cnt = 0;
				HRTIM1->sCommonRegs.OENR |= HRTIM_OENR_TA1OEN | HRTIM_OENR_TA2OEN; //重新使能输出--逆变器
				HRTIM1->sCommonRegs.OENR |= HRTIM_OENR_TE1OEN | HRTIM_OENR_TE2OEN; //重新使能输出--逆变器
				state_machine.current_state=STATE_SYNC;

			}
			else if(state_machine.run_mode == PV_MODE_OFF_GRID)	//离网运行	
			{
				static uint16_t off_grid_cnt = 0;

				if(sensor_data.UG < 10.0f)	off_grid_cnt++;
				else						off_grid_cnt = 0;

				if(off_grid_cnt > 1000)
				{
					off_grid_cnt = 0;

					Bus_V_cnt = 0;
					HAL_GPIO_WritePin(RELAY_GPIO_Port,RELAY_Pin,GPIO_PIN_SET);//继电器打开  		
					HRTIM1->sCommonRegs.OENR |= HRTIM_OENR_TA1OEN | HRTIM_OENR_TA2OEN; //重新使能输出--逆变器
					HRTIM1->sCommonRegs.OENR |= HRTIM_OENR_TE1OEN | HRTIM_OENR_TE2OEN; //重新使能输出--逆变器
					state_machine.current_state=STATE_RUN;
				}


			}

		}

		break;
	}
	case STATE_SYNC://同步并网阶段
	{

		/* 执行并网同步任务 */


		/* 判断并网电压是否稳定 */
		static uint16_t sync_f_cnt = 0;		//并网频率

		if((sogi_pll_UG.f > (GRID_FREQUENCY - 1.0f)) && (sogi_pll_UG.f < (GRID_FREQUENCY + 1.0f)))		//并网频率达到目标值
		{
			sync_f_cnt++;
		}
		else
		{
			sync_f_cnt = 0;
		}
	
		if(sync_f_cnt > 1000)	//并网频率同步成功	
		{
			sync_f_cnt = 0;		

			HAL_GPIO_WritePin(RELAY_GPIO_Port,RELAY_Pin,GPIO_PIN_SET);//继电器打开  		
			state_machine.current_state=STATE_RUN;
		}		


		break;
	}	
	case STATE_RUN://正常运行阶段
	{
		/* 执行并网运行任务 */


		if(sensor_data.BAT_V < BAT_START_V || sensor_data.BUS_V < 42.0f)		//如果电池电压低于启动电压或母线电压低于42V,则关闭系统输出		
		{
			Shut_ALL();
			state_machine.current_state = STATE_INIT;
		}

		
		break;
	}
	case STATE_FAULT://故障阶段
	{	
		//等待复位指令
		if(state_machine.flag_t.fault_flag == 0)
		{
			state_machine.current_state = STATE_INIT;
		}
		break;

	}	
	default:
	{
		break;		
	}
	}

}








void Inverter_OFF_GRID_Loop_20kHz(void)
{
	// 逆变器循环
    PQ_Update(&pq,sensor_data.UO,sensor_data.IL);   //更新PQ值  

	
    RMS_Cal(&rms_UO, (int16_t)AD1_Buf[ADC1_UO]);
	
	
	// 并网电压参考值	
	vsg.qv.Uref_rms = 24;

	
	// 并网频率参考值	
	vsg.pf.wn = 2*PI*50;
    // 锁相环预同步模块
    vsg.sync_w = VSG_PLL_Sync_Update(&vsg.pll_sync,pq.sogi_U.alpha,pq.sogi_U.beta,sogi_pll_UG.theta);

	float ref_E = VSG_Update(&vsg,rms_UO.RMS_Value,control_param.Pref,control_param.Qref,pq.state.P,pq.state.Q,0);	

	float U_drop = VSG_VRL_Update(&vsg.vrl,&vsg.vrl.sogi,sensor_data.IL);

	float ref_U = ref_E - U_drop;

	float ref_I = QPR_Update(&qpr_v,ref_U - sensor_data.UO);
	float out = PMR_Update(&pmr_i, ref_I, sensor_data.IL);

	out = out / 50.0f * HRTIM_INVERTER_HALF_ARR + HRTIM_INVERTER_HALF_ARR;

    uint16_t ccr_val = (uint16_t)out;
    ccr_val = (ccr_val > INVERTER_CCR_MAX) ? INVERTER_CCR_MAX : (ccr_val < INVERTER_CCR_MIN) ? INVERTER_CCR_MIN : ccr_val;
    uint16_t ccr1 = HRTIM_INVERTER_ARR - ccr_val;
    HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_A].CMP1xR = ccr1;
    HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_E].CMP1xR = ccr_val;	


}



void Inverter_Sync_Loop_20kHz(void)
{
	// 逆变器循环
    PQ_Update(&pq,sensor_data.UO,sensor_data.IL);   //更新PQ值  

	SOGI_PLL_Update(&sogi_pll_UG,sensor_data.UG);
	SOGI_PLL_Frequency_Update(&sogi_pll_UG);
	
    RMS_Cal(&rms_UO, (int16_t)AD1_Buf[ADC1_UO]);
    RMS_Cal(&rms_UG, (int16_t)AD1_Buf[ADC1_UG]);
	
	
	// 并网电压参考值	
	vsg.qv.Uref_rms = rms_UG.RMS_Value;
	if(vsg.qv.Uref_rms >= 29)vsg.qv.Uref_rms =29;
	else if(vsg.qv.Uref_rms <= 21)vsg.qv.Uref_rms = 21;
	
	// 并网频率参考值	
	vsg.pf.wn = sogi_pll_UG.w;
    // 锁相环预同步模块
    vsg.sync_w = VSG_PLL_Sync_Update(&vsg.pll_sync,pq.sogi_U.alpha,pq.sogi_U.beta,sogi_pll_UG.theta);

	float ref_E = VSG_Update(&vsg,rms_UO.RMS_Value,control_param.Pref,control_param.Qref,pq.state.P,pq.state.Q,vsg.sync_w);	

	float U_drop = VSG_VRL_Update(&vsg.vrl,&vsg.vrl.sogi,sensor_data.IL);

	float ref_U = ref_E - U_drop;

	float ref_I = QPR_Update(&qpr_v,ref_U - sensor_data.UO);
	float out = PMR_Update(&pmr_i, ref_I, sensor_data.IL);

	out = out / 50.0f * HRTIM_INVERTER_HALF_ARR + HRTIM_INVERTER_HALF_ARR;

    uint16_t ccr_val = (uint16_t)out;
    ccr_val = (ccr_val > INVERTER_CCR_MAX) ? INVERTER_CCR_MAX : (ccr_val < INVERTER_CCR_MIN) ? INVERTER_CCR_MIN : ccr_val;
    uint16_t ccr1 = HRTIM_INVERTER_ARR - ccr_val;
    HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_A].CMP1xR = ccr1;
    HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_E].CMP1xR = ccr_val;	


}

void Inverter_Run_Loop_20kHz(void)
{
	// 逆变器循环
    PQ_Update(&pq,sensor_data.UO,sensor_data.IL);   //更新PQ值  


	SOGI_PLL_Update(&sogi_pll_UG,sensor_data.UG);
	
    RMS_Cal(&rms_UO, (int16_t)AD1_Buf[ADC1_UO]);

	vsg.pf.wn = sogi_pll_UG.w;
//	if(vsg.pf.wn >= 2*PI*50.5f)vsg.pf.wn = 2*PI*50.5f;
//	else if(vsg.pf.wn <= 2*PI*49.5f)vsg.pf.wn = 2*PI*49.5f;

	float ref_E = VSG_Update(&vsg,rms_UO.RMS_Value,control_param.Pref,control_param.Qref,pq.state.P,pq.state.Q,0);	

	float U_drop = VSG_VRL_Update(&vsg.vrl,&vsg.vrl.sogi,sensor_data.IL);

	float ref_U = ref_E - U_drop;

	float ref_I = QPR_Update(&qpr_v,ref_U - sensor_data.UO);
	float out = PMR_Update(&pmr_i, ref_I, sensor_data.IL);

	out = out / 50.0f * HRTIM_INVERTER_HALF_ARR + HRTIM_INVERTER_HALF_ARR;

    uint16_t ccr_val = (uint16_t)out;
    ccr_val = (ccr_val > INVERTER_CCR_MAX) ? INVERTER_CCR_MAX : (ccr_val < INVERTER_CCR_MIN) ? INVERTER_CCR_MIN : ccr_val;
    uint16_t ccr1 = HRTIM_INVERTER_ARR - ccr_val;
    HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_A].CMP1xR = ccr1;
    HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_E].CMP1xR = ccr_val;	


}

void Bat_Loop_20kHz(void)
{
	// 电池循环

	if(sensor_data.BAT_V > 8)
	{
		float bat_err_v = control_param.BUS_V_set - sensor_data.BUS_V;
		bat_output_v = PI_Position_Update(&pi_bat_v, bat_err_v);
		float bat_err_i = bat_output_v - sensor_data.BAT_I;
		bat_output_i = PI_Position_Update(&pi_bat_i, bat_err_i);

		bat_output_i = bat_output_i * HRTIM_BAT_ARR;

		HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_C].CMP1xR = (uint16_t)bat_output_i;
	}


}




void MPPT_REF_Loop_2Hz(void)
{
	static float mppt_step = 0.1f;
	static float mppt_old_v = 0.0f, mppt_old_i = 0.0f;
	
	
	float delta_v = sensor_data.PV_V - mppt_old_v;
	float delta_i = sensor_data.PV_I - mppt_old_i;

	if(fabsf(delta_v) < 0.01f)
	{
		if(fabsf(delta_i) < 0.01f)
		{
			/* 不变 */
		}
		else
		{
			if(delta_i > 0.0f)
			{
				control_param.MPPT_V_set += mppt_step;
			}
			else
			{
				control_param.MPPT_V_set -= mppt_step;	
			}
		}
	}
	else
	{
		float num = delta_i * sensor_data.PV_V + sensor_data.PV_I * delta_v;
		if((num > 0.0f && delta_v > 0.0f)||(num < 0.0f && delta_v < 0.0f))	
		{
			control_param.MPPT_V_set += mppt_step;
		}
		else
		{
			control_param.MPPT_V_set -= mppt_step;
		}	
	}		
	mppt_old_v = sensor_data.PV_V;
	mppt_old_i = sensor_data.PV_I;

	if(control_param.MPPT_V_set > 22.0f)
	{
		control_param.MPPT_V_set = 22.0f;
	}
	else if(control_param.MPPT_V_set < 10.0f)
	{
		control_param.MPPT_V_set = 10.0f;	
	}	


	
}

/**
 * @brief MPPT（最大功率点跟踪）主循环函数
 * 
 * 该函数负责光伏系统的最大功率点跟踪控制，通过PI控制器调节光伏侧DC/DC变换器的占空比，
 * 使光伏组件工作在最大功率点附近，最大化能量采集效率。
 */
void MPPT_Loop_20kHz(void)
{
	// MPPT循环


	float mppt_err_v = sensor_data.PV_V - control_param.MPPT_V_set;	
	mppt_output_v = PI_Position_Update(&pi_mppt_v, mppt_err_v);

	mppt_output_v = mppt_output_v * HRTIM_MPPT_ARR;
	HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_D].CMP1xR = (uint16_t)mppt_output_v;


	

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
	sensor_data.BUS_V = (float)((int16_t)AD1_Buf[ADC1_BUS_V]) * 0.000805664f * BUS_V_coefficient;  		// 母线电压
	sensor_data.UG = 	(float)((int16_t)AD1_Buf[ADC1_UG]) * 0.000805664f * UG_coefficient;             // 电网电压
	sensor_data.IL = 	(float)((int16_t)AD1_Buf[ADC1_IL]) * 0.000805664f * IL_coefficient;             // 电感电流
	sensor_data.UO =   -(float)((int16_t)AD1_Buf[ADC1_UO]) * 0.000805664f * UO_coefficient;             // 输出电压

}

void ADC2_to_value(void)
{
	// ADC2通道: 电池电压、电池电流
	sensor_data.BAT_V = (float)AD2_Buf[ADC2_BAT_V] * 0.000805664f * BAT_V_coefficient;  				// 电池电压
	sensor_data.BAT_I = (float)((int16_t)AD2_Buf[ADC2_BAT_I]) * 0.000805664f * BAT_I_coefficient;  	// 电池电流

}

void ADC3_to_value(void)
{
	// ADC3通道: 光伏电压、光伏电流
	sensor_data.PV_V = (float)Moving_filter_update(&mvf_v,AD3_Buf[ADC3_PV_V]) * 0.000805664f * PV_V_coefficient;  					// 光伏电压
	sensor_data.PV_I = (float)Moving_filter_update(&mvf_i,AD3_Buf[ADC3_PV_I]) * 0.000805664f * PV_I_coefficient;  					// 光伏电流	
	
	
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
			uint32_t dac_value = (uint32_t)(threshold / IL_coefficient / 3.3f * 4096.0f) + 2049;
			dac_value = dac_value > 4095 ? 4095 : dac_value;
		    HAL_DAC_SetValue(&hdac3, DAC_CHANNEL_1, DAC_ALIGN_12B_R, dac_value);	
			break;
		}
		case ADC2_BAT_I: //电池电流过流
		{
			uint32_t dac_value = (uint32_t)(threshold / BAT_I_coefficient / 3.3f * 4096.0f) + 2054;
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



void Shut_ALL(void)
{
			HAL_GPIO_WritePin(RELAY_GPIO_Port,RELAY_Pin,GPIO_PIN_RESET);//继电器关闭  		
			HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TA1|HRTIM_OUTPUT_TA2); //关闭TIMER_A的波形输出	
			HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TC1|HRTIM_OUTPUT_TC2); //关闭TIMER_C的波形输出			
			HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TD1|HRTIM_OUTPUT_TD2); //关闭TIMER_D的波形输出			
			HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TE1|HRTIM_OUTPUT_TE2); //关闭TIMER_E的波形输出	
	
}


void Shut_PV(void)
{
		HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TD1|HRTIM_OUTPUT_TD2); //关闭TIMER_D的波形输出			
	
}

void Shut_INV(void)
{
		HAL_GPIO_WritePin(RELAY_GPIO_Port,RELAY_Pin,GPIO_PIN_RESET);//继电器关闭  		

		HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TA1|HRTIM_OUTPUT_TA2); //关闭TIMER_A的波形输出	
		HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TE1|HRTIM_OUTPUT_TE2); //关闭TIMER_E的波形输出	
	
	
}

/**
 * @brief 根据ADC值查表得到温度（线性插值，返回float）
 * @param adc  ADC采样值，范围 615 ~ 3684（超出有效范围会钳位）
 * @return     温度值，单位摄氏度（float）
 */
float adc_to_temperature(uint16_t adc) 
{
    // 计算区间索引和偏移
    uint16_t idx = adc / ADC_STEP;
    uint16_t offset = adc % ADC_STEP;

    // 防止越界
    if (idx >= TABLE_SIZE - 1) {
        idx = TABLE_SIZE - 2;
        offset = ADC_STEP - 1;
    }

    // 线性插值（浮点运算）
    float t_high  = adc_to_temp_table[idx];
    float t_low = adc_to_temp_table[idx + 1];
    float temp = t_high - (t_high - t_low) * offset / ADC_STEP;
    return temp;
}


/*-----------------------------------------BMS管理--------------------------------------------------------------*/
/**
 * @brief 根据开路电压 (OCV) 计算电池荷电状态 (SOC)
 * @param ocv 开路电压 (单位: V)，范围在 22.3 ~ 23.3 之间
 * @return 对应的 SOC (单位: %)，范围限制在 10 ~ 90 之间
 * 
 * 拟合模型: 6 次多项式，x 已归一化（均值 22.96，标准差 0.2774）
 * 系数由 MATLAB 拟合得到
 */
float ocv_to_soc(float ocv) 
{
    // 归一化参数
    const float mean_x = 22.96f;
    const float std_x  = 0.2774f;
    
    // 多项式系数 (p1 ~ p7)
    const float p1 =  1.6462f;
    const float p2 =  5.1806f;
    const float p3 = -3.6038f;
    const float p4 = -16.627f;
    const float p5 =  8.4193f;
    const float p6 =  38.986f;
    const float p7 =  43.31f;
    
    // 1. 归一化
    float x_norm = (ocv - mean_x) / std_x;
    
    // 2. 计算多项式：p1*x^6 + p2*x^5 + p3*x^4 + p4*x^3 + p5*x^2 + p6*x + p7
	// 优化写法：减少乘法次数
	float soc = (((((p1*x_norm + p2)*x_norm + p3)*x_norm + p4)*x_norm + p5)*x_norm + p6)*x_norm + p7;
    // 3. 限制 SOC 在 10% ~ 100% 之间
    if (soc < 10.0f) soc = 0.0f;
    else if (soc > 10000.0f) soc = 0.0f;
		else if(soc > 100.0f) soc = 100.0f;
    
    return soc;
}


/**
 * @brief BMS初始化函数，仅在上电时调用一次
 */
void BMS_Init(void) 
{
    // 【1】关键时刻：必须先确保HRTIM的PWM输出处于完全禁用状态！
    // 必须保证负载断开，或者PWM占空比强制为0，否则测到的是带载电压(CCV)，OCV将完全失效。
    
    // 【2】延时等待电压稳定（规避电源启动纹波）
    HAL_Delay(1000); // 等待1秒	
    
    // 【3】多次采样取平均（提高精度）
    float ocv = 0.0f;
    for(int i=0; i<16; i++) 
	{
        ocv += sensor_data.BAT_V; 
        HAL_Delay(1);
    }
    ocv /= 16.0f;
    
    // 【4】仅在此刻调用一次你的多项式函数
    battery_soc = ocv_to_soc(ocv);
    
    
    // 【5】重置累积安时数
    accumulated_Ah = 0.0f;
}

/**
 * @brief 基于实时电流更新 SOC（安时积分法）
 * @param current_A  当前实时电流（单位：A，放电为正，充电为负）
 * @param dt_sec     时间间隔（单位：秒），例如 0.001f 表示 1ms
 * @return 更新后的 SOC（%），也直接修改了全局变量 battery_soc
 */
float Update_Soc_100ms(float current_A)
{
    // 累积安时数
    accumulated_Ah += current_A * AH_DELTA_PER_AMP;
    
    // 更新 SOC（放电时 current_A > 0，SOC 下降；充电时 current_A < 0，SOC 上升）
    battery_soc -= current_A * SOC_DELTA_PER_AMP;
    
    // 限幅保护
    if (battery_soc > 100.0f) battery_soc = 100.0f;
    if (battery_soc < 0.0f)   battery_soc = 0.0f;
    
    return battery_soc;
}

/*-----------------------------------------自动功率分配--------------------------------------------------------------*/
float Power_Dispatch(float SOC,float MPPT_P_INPUT)
{
	if(SOC < 40.0f)
	{
		// 充电模式
		return MPPT_P_INPUT - 20;
	}
	else if(SOC > 80.0f)
	{
		// 放电模式
		return MPPT_P_INPUT + 30;
	}
	else
	{
		// 平衡模式
		return MPPT_P_INPUT-3;
	}

}


/*-----------------------------------------发电量计算部分--------------------------------------------------------------*/
/**
 * @brief 初始化电量累计器
 */
void EnergyMeter_Init(void)
{
    control_param.total_Wh = 0.0f;
	control_param.current_Wh = 0.0f;	
}

/**
 * @brief 100ms周期累加函数（必须在严格的100ms中断或定时器回调中调用）
 * @param meter     累计器指针
 * @param power_w   当前实测功率 (单位: W)，正数表示发电，负数表示消耗
 * @note  调用频率必须精确为 100ms/次，否则累计值会偏大或偏小
 */
inline void EnergyMeter_Accumulate_100ms(float power_w) 
{
    // 核心公式：1ms内产生的电能(Wh) = 功率(W) × (1/3600000)小时
    control_param.total_Wh += power_w * MS_TO_HOURS;
	control_param.current_Wh += power_w * MS_TO_HOURS;	
}
