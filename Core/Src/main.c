/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "comp.h"
#include "dac.h"
#include "dma.h"
#include "hrtim.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"
#include "fmc.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "DWT.h"
#include "CTRL.h"
#include "UART.h"
#include "PID.h"
#include "FFT.h"
#include "LCD.h"
#include "ctp.h"
#include "IIC.h"
#include "touch.h"
#include "math.h"
#include "lvgl.h"
#include "lv_port_disp_template.h"
#include "lv_port_indev.h"
#include "user_update.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
uint16_t AD1_Buf[4];
uint16_t AD2_Buf[4];
uint16_t AD3_Buf[2];


float task_time = 0.0f;	// 任务执行时间，单位为微秒(μs)


/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_HRTIM1_Init();
  MX_USART1_UART_Init();
  MX_ADC1_Init();
  MX_ADC2_Init();
  MX_ADC3_Init();
  MX_TIM6_Init();
  MX_COMP1_Init();
  MX_COMP2_Init();
  MX_COMP3_Init();
  MX_DAC1_Init();
  MX_DAC3_Init();
  MX_FMC_Init();
  MX_I2C4_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
  /*-----------------------------初始化风扇------------------------------*/
	HAL_GPIO_WritePin(FAN_GPIO_Port,FAN_Pin,GPIO_PIN_RESET);//风扇默认关闭  
  /*-----------------------------初始化继电器------------------------------*/
	HAL_GPIO_WritePin(RELAY_GPIO_Port,RELAY_Pin,GPIO_PIN_RESET);//继电器默认关闭  	
  /*-----------------------------初始化DWT------------------------------*/
  DWT_Init();
  /*-----------------------------初始化定时器-----------------------------*/
	HAL_TIM_Base_Start_IT(&htim6);
  /*-----------------------------初始化ADC-------------------------------*/
	HAL_ADCEx_Calibration_Start(&hadc1,ADC_SINGLE_ENDED);		//ADC1校准
	HAL_ADC_Start_DMA(&hadc1,(uint32_t*)AD1_Buf,4);				//开启ADC1的DMA模式	

	HAL_ADCEx_Calibration_Start(&hadc2,ADC_SINGLE_ENDED);		//ADC2校准
	HAL_ADC_Start_DMA(&hadc2,(uint32_t*)AD2_Buf,4);				//开启ADC2的DMA模式	

	HAL_ADCEx_Calibration_Start(&hadc3,ADC_SINGLE_ENDED);		//ADC3校准
	HAL_ADC_Start_DMA(&hadc3,(uint32_t*)AD3_Buf,2);				//开启ADC3的DMA模式	
  /*-----------------------------初始化DAC-------------------------------*/
	HAL_DAC_Start(&hdac1, DAC_CHANNEL_1); //开启DAC1通道1---comp1
	HAL_DAC_Start(&hdac1, DAC_CHANNEL_2); //开启DAC1通道2---comp2
	HAL_DAC_Start(&hdac3, DAC_CHANNEL_1); //开启DAC3通道1---comp3
  /*-----------------------------设置故障阈值-----------------------------*/
	Set_Fault_Threshold(ADC1_BUS_V, 58.0f); 	//母线电压过压阈值---comp1
	Set_Fault_Threshold(ADC1_IL, 8.0f);     	//电感电流过流阈值---comp3
	Set_Fault_Threshold(ADC2_BAT_I, 8.0f);   	//电池电流过流阈值---comp2
  
  /*-----------------------------初始化比较器-----------------------------*/
	HAL_COMP_Start(&hcomp1); //启动比较器1---flt4
	HAL_COMP_Start(&hcomp2); //启动比较器2---flt1
	HAL_COMP_Start(&hcomp3); //启动比较器3---flt5
  
  /*-----------------------------初始化故障中断-----------------------------*/
	__HAL_HRTIM_ENABLE_IT(&hhrtim1, HRTIM_IT_FLT1); //使能故障1中断
	__HAL_HRTIM_ENABLE_IT(&hhrtim1, HRTIM_IT_FLT4); //使能故障4中断
	__HAL_HRTIM_ENABLE_IT(&hhrtim1, HRTIM_IT_FLT5); //使能故障5中断
  
  /*-----------------------------初始化HRTIM-----------------------------*/
	HAL_HRTIM_WaveformCounterStart(&hhrtim1, HRTIM_TIMERID_TIMER_A|HRTIM_TIMERID_TIMER_C|HRTIM_TIMERID_TIMER_D|HRTIM_TIMERID_TIMER_E); //启动TIMER_A,C,D,E的计数器

	HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TA1|HRTIM_OUTPUT_TA2); //关闭TIMER_A的波形输出	
	HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TC1|HRTIM_OUTPUT_TC2); //关闭TIMER_C的波形输出	
	HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TD1|HRTIM_OUTPUT_TD2); //关闭TIMER_D的波形输出	
	HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TE1|HRTIM_OUTPUT_TE2); //关闭TIMER_E的波形输出	

  /*-----------------------------初始化控制算法-----------------------------*/
  BMS_Init(); 
  EnergyMeter_Init();
	CTRL_Init();	
  Harmonic_Analyzer_Init(&harmonic_analyzer, 50, 20000, 25, FFT_WINDOW_HANNING); 
	state_machine.flag_t.start_flag = 0;
	state_machine.flag_t.grid_flag = 0;
  state_machine.flag_t.PV_start_flag = 0; 

  state_machine.run_mode = PV_MODE_ON_GRID;	//默认并网运行	

	/*-----------------------------启动lvgl初始化-----------------------------*/
	lvgl_turn_on();
	
	
//	HRTIM1->sCommonRegs.OENR |=HRTIM_OENR_TD1OEN | HRTIM_OENR_TD2OEN; //重新使能输出--光伏
//  HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_D].CMP1xR = 3000;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
		lv_timer_handler();

		control_param.TEMP = (sensor_data.DC_TEMP > sensor_data.AC_TEMP) ? sensor_data.DC_TEMP : sensor_data.AC_TEMP; 
    if(control_param.TEMP > TEMP_THRESHOLD)
    {
      state_machine.flag_t.temp_flag = 1; 
    } 


    if(state_machine.flag_t.temp_flag == 1)//温度标志位或启动风扇标志位为1时，风扇关闭  
    {
	    HAL_GPIO_WritePin(FAN_GPIO_Port,FAN_Pin,GPIO_PIN_SET);//风扇开启 
    }
    else   
    {
	    HAL_GPIO_WritePin(FAN_GPIO_Port,FAN_Pin,GPIO_PIN_RESET);//风扇关闭   
    }

    if(state_machine.flag_t.FFT_en == 1)  //如果FFT分析使能为1
    {
      Harmonic_Analyzer_execute(&harmonic_analyzer);  
    } 
//    Vofa_JustFloat_Send(
////      sensor_data.BUS_V,
////      sensor_data.IL,
////      sensor_data.UO,
////      sensor_data.UG,
//////			vsg.pf.wn,
//////			pq.state.Q
////      sensor_data.BAT_V,
////      sensor_data.BAT_I,
////		
////      sensor_data.PV_V,
////      sensor_data.PV_I
//		//      sensor_data.DC_TEMP,
////      sensor_data.AC_TEMP,
//		// control_param.MPPT_V_set,
////      mppt_output_v,
////			control_param.MPPT_V_set,
////			bat_output_v,
//			// (float)state_machine.current_state,
////			control_param.BUS_V_set,
////			bat_output_i,
//			// harmonic_analyzer.result.THD,
//      // control_param.SOC,

//      // control_param.MPPT_P
//		// harmonic_analyzer.result.harmonics[1],
//		// harmonic_analyzer.result.harmonics[2],
//		// harmonic_analyzer.result.harmonics[3],
//		// harmonic_analyzer.result.harmonics[4],
//		// harmonic_analyzer.result.harmonics[5]
//		(float)AD1_Buf[ADC1_BUS_V],
//    (float)(int16_t)AD1_Buf[ADC1_IL],
//    (float)(int16_t)AD1_Buf[ADC1_UO],
//    (float)(int16_t)AD1_Buf[ADC1_UG],
//    (float)AD2_Buf[ADC2_BAT_V],
//    (float)(int16_t)AD2_Buf[ADC2_BAT_I],
//    (float)AD3_Buf[ADC3_PV_V],
//    (float)AD3_Buf[ADC3_PV_I]
//      

//    );
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV5;
  RCC_OscInitStruct.PLL.PLLN = 68;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if(htim->Instance==TIM6)		//1ms
  {	
    static uint16_t cnt_100ms = 0;
    static uint16_t cnt_500ms = 0;
    static uint16_t cnt_60s = 0;


    task_main();	//主任务循环状态机

		
		get_ADC_data(_index);
		
			
		if(++cnt_100ms >= 100)			//10Hz
    {
				control_param.SOC = Update_Soc_100ms(sensor_data.BAT_I); //更新电池SOC 
        EnergyMeter_Accumulate_100ms(pq.state.P); //更新发电量 

        control_param.MPPT_P = sensor_data.PV_I * sensor_data.PV_V; //更新MPPT功率  
        if(state_machine.flag_t.auto_dispatch_en == 1)//自动功率调度使能
        {
          control_param.Pref = Power_Dispatch(control_param.SOC, control_param.MPPT_P);
        }


        sensor_data.DC_TEMP = adc_to_temperature(AD2_Buf[ADC2_DC_TEMP]);
        sensor_data.AC_TEMP = adc_to_temperature(AD2_Buf[ADC2_AC_TEMP]);

		    if(state_machine.flag_t.BUS_V_is_stable_flag == 1 && state_machine.flag_t.PV_start_flag == 1)//母线电压稳定且光伏电压大于10V且光伏启动标志位为1 
        {
						HRTIM1->sCommonRegs.OENR |=HRTIM_OENR_TD1OEN | HRTIM_OENR_TD2OEN; //重新使能输出--光伏
          	MPPT_REF_Loop_2Hz();		//更新MPPT参考电压

        }	
        
    		cnt_100ms = 0;	
    }


    	if(++cnt_500ms >= 500)			//2Hz
    	{
        harmonic_analyzer.start_flag = 1;   //启动谐波分析器  
        if(++cnt_60s >= 120)    //风扇控制
        {
          cnt_60s = 0;
          if(control_param.TEMP <= TEMP_THRESHOLD)  
          {
            state_machine.flag_t.temp_flag = 0;
          }
        } 


    		cnt_500ms = 0;	
    	}
  	}

}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)//ADC规则组 50us
{
	if (hadc == &hadc1)
	{
		ADC1_to_value(); 
    if(state_machine.flag_t.data_ui_flag == 1)  //如果数据界面标志位为1
    {
      RMS_Cal(&rms_IL, (int16_t)AD1_Buf[ADC1_IL]);
      control_param.RMS_IL = rms_IL.RMS_Value;
      control_param.filter_BAT_I = LPF_1st_update(&lpf_1st_BAT_I, sensor_data.BAT_I);
    }
    if(state_machine.flag_t.FFT_en == 1)  //如果FFT分析使能为1
    {
      FFT_Sample(&harmonic_analyzer, sensor_data.IL);   //采集时域数据样本  
    }   

		if(state_machine.current_state == STATE_SYNC)
		{
			task_time = DWT_time_test(Inverter_Sync_Loop_20kHz);
			// Inverter_Sync_Loop_20kHz();
		}	
		else if(state_machine.current_state == STATE_RUN)  
		{
      if(state_machine.run_mode == PV_MODE_ON_GRID)
      {
			  task_time = DWT_time_test(Inverter_Run_Loop_20kHz);
      }
      else
      {
        task_time = DWT_time_test(Inverter_OFF_GRID_Loop_20kHz);
      }

			// Inverter_Run_Loop_20kHz();
		}	   

	}
	else if (hadc == &hadc2)
	{
		ADC2_to_value();  
		if(state_machine.current_state == STATE_BAT_START || state_machine.current_state == STATE_SYNC || state_machine.current_state == STATE_RUN )
		{
			// task_time = DWT_time_test(Bat_Loop_20kHz);
			Bat_Loop_20kHz();	//电池循环

		}	


	}
	else if (hadc == &hadc3)
	{

		ADC3_to_value();  
		if(state_machine.flag_t.BUS_V_is_stable_flag == 1 && state_machine.flag_t.PV_start_flag == 1)//母线电压稳定且光伏电压大于10V且光伏启动标志位为1 
		{

			// task_time = DWT_time_test(MPPT_Loop_20kHz);
			MPPT_Loop_20kHz();	//MPPT循环


		}	


	}
}

void HAL_HRTIM_Fault1Callback(HRTIM_HandleTypeDef *hhrtim)//电池电流过流故障
{
  if (hhrtim == &hhrtim1) 
  {      
	  state_machine.flag_t.fault_flag = 1;
	  HAL_GPIO_WritePin(RELAY_GPIO_Port,RELAY_Pin,GPIO_PIN_RESET);//继电器关闭  	

	  state_machine.current_state=STATE_FAULT;

  }

}
void HAL_HRTIM_Fault4Callback(HRTIM_HandleTypeDef *hhrtim)//母线电压过压故障
{
  if (hhrtim == &hhrtim1) 
  {      
	  state_machine.flag_t.fault_flag = 2;
    HAL_GPIO_WritePin(RELAY_GPIO_Port,RELAY_Pin,GPIO_PIN_RESET);//继电器关闭  	
    
	  state_machine.current_state=STATE_FAULT;

  }

}

void HAL_HRTIM_Fault5Callback(HRTIM_HandleTypeDef *hhrtim)//电感电流短路故障
{
  if (hhrtim == &hhrtim1) 
  {    
	  state_machine.flag_t.fault_flag = 3;
    HAL_GPIO_WritePin(RELAY_GPIO_Port,RELAY_Pin,GPIO_PIN_RESET);//继电器关闭  	

	  state_machine.current_state=STATE_FAULT;
  }

}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
