# ifndef CTRL_H
# define CTRL_H

#include "main.h"
#include "Sample.h"
#include "arm_math.h"
#include "PLL.h"
#include "PID.h"
#include "QPR.h"
#include "VSG.h"
#include "PQ.h"
#include "FFT.h"



#define CCMRAM __attribute__((section("ccmram")))

/*-------------------------------------宏定义参数设置-------------------------------------*/
/*-------------------------------------采集量增益-------------------------------------*/
#define		BUS_V_coefficient			20.000f										//母线电压系数
#define		UG_coefficient				30.000f										//UG系数
#define		IL_coefficient				8.000f										//IL系数
#define		UO_coefficient				30.221f										//UO系数

#define		BAT_V_coefficient			8.200f										//电池电压系数
#define		BAT_I_coefficient			8.000f										//电池电流系数
#define		PV_V_coefficient			8.200f										//光伏电压系数
#define		PV_I_coefficient			8.000f										//光伏电流系数


/*-------------------------------------逆变器参数-------------------------------------*/	
#define		HRTIM_INVERTER_ARR			27200.0f									//逆变器ARR值	
#define 	HRTIM_INVERTER_HALF_ARR		HRTIM_INVERTER_ARR * 0.5f					//逆变器ARR值的一半
#define		INVERTER_CCR_MAX			HRTIM_INVERTER_ARR * 0.95f					//逆变器CCR最大值
#define		INVERTER_CCR_MIN			HRTIM_INVERTER_ARR * 0.05f					//逆变器CCR最小值

#define		GRID_FREQUENCY				50.0f										//电网频率	



/*-------------------------------------电池参数-------------------------------------*/		
#define		HRTIM_BAT_ARR				6800.0f										//电池ARR值		
#define		BAT_DUTY_MAX				0.95f										//电池占空比最大值
#define		BAT_DUTY_MIN				0.05f										//电池占空比最小值	

#define		BAT_START_V					15.0f										//电池输入端启动电压最小值

#define		BUS_V_TARGET				50.0f										//母线电压目标值	


#define		BAT_CURRENT_MAX				5.0f										//电池最大电流
#define		BAT_CURRENT_MIN				-5.0f										//电池最小电流

/*-------------------------------------MPPT参数-------------------------------------*/		
#define		HRTIM_MPPT_ARR				6800.0f										//MPPT参考ARR值		
#define		MPPT_DUTY_MAX				0.95f										//MPPT参考占空比最大值
#define		MPPT_DUTY_MIN				0.05f										//MPPT参考占空比最小值

/*-------------------------------------温度表参数-------------------------------------*/	
#define 	TABLE_SIZE 					100 										//温度表大小
#define 	ADC_STEP					31											//ADC步长	

#define		TEMP_THRESHOLD				40.0f										//温度阈值	
/*-------------------------------------BMS参数-------------------------------------*/	
#define BATTERY_CAPACITY_AH  6.0f													//电池额定容量（Ah）						


extern HRTIM_HandleTypeDef hhrtim1;
extern DAC_HandleTypeDef hdac1;
extern DAC_HandleTypeDef hdac3;


extern uint16_t AD1_Buf[];
extern uint16_t AD2_Buf[];
extern uint16_t AD3_Buf[];
extern int32_t sin_data ;

extern const float adc_to_temp_table[];


//ADC采样类型枚举
typedef enum
{
	ADC1_BUS_V,
	ADC1_IL,
	ADC1_UO,
	ADC1_UG

}ADC1_SAMPLE;

typedef enum
{
	ADC2_DC_TEMP,
	ADC2_BAT_V,
	ADC2_BAT_I,
	ADC2_AC_TEMP
	
}ADC2_SAMPLE;

typedef enum
{
	ADC3_PV_I,
	ADC3_PV_V	
	
}ADC3_SAMPLE;



//故障类型枚举
typedef enum
{
	OVP = 1,	//过压故障	
	UVP = 2,	//欠压故障	
	OCP = 3,	//过流故障	
	SCP = 4,	//短路故障	
	OTP = 5		//过温故障		
}FAULT_TYPE;



// 传感器数据结构体	
typedef struct
{
	float UO,UG,IL;										//逆变器电压电流				
	float BAT_V,BAT_I;									//电池电压电流
	float PV_V,PV_I;									//光伏电压电流
	float DC_TEMP,AC_TEMP;								//直流端温度|交流端温度
	float BUS_V;										//母线电压
	
}SENSOR_DATA;



//状态机枚举
typedef enum 
{
    STATE_INIT = 0,         // 初始化阶段	
    STATE_WAIT,          	// 等待命令阶段
    STATE_BAT_START,      	// 电池启动阶段-->稳定母线电压
	STATE_SYNC,				// 电网同步阶段
	STATE_RUN,				// 正常运行阶段
	STATE_FAULT				// 故障阶段
}State_t;

typedef enum 
{
    // 基本模式
    PV_MODE_OFF_GRID = 0,    // 离网运行	
    PV_MODE_ON_GRID  = 1,    // 并网运行   
}Run_Mode_t;

typedef struct
{
	uint8_t start_flag;					//开始标志位
	uint8_t PV_start_flag;				//光伏启动标志位	
	uint8_t grid_flag;					//并网标志位
	uint8_t BUS_V_is_stable_flag;		//母线电压是否稳定标志位	
	uint8_t fault_flag;					//故障标志位
	uint8_t temp_flag;					//温度标志位
	uint8_t data_ui_flag;				//数据界面标志位



	uint8_t start_fan_flag;				//启动风扇标志位	
	uint8_t auto_dispatch_en;   		// 0: 手动模式, 1: 自动调度使能
	uint8_t out_or_in_power_flag;		// 0: 输出, 1: 输入	
	uint8_t FFT_en;						// 0: 禁用, 1: 使能

}Flag_t;



// 状态机结构体
typedef struct
{
    State_t current_state;
	Flag_t flag_t;
	Run_Mode_t run_mode;					//运行模式选择:并网(1)/离网(0)
}StateMachine_t;




// 控制参数结构体
typedef struct
{
	/*可设置参数*/
	float Pref,Qref;				//参考目标值




	/*不可设置参数--由算法自动调整*/
	float MPPT_P;					//MPPT功率值
	float BAT_V_set,BAT_I_set;		//电池电压电流目标值
	float MPPT_V_set;				//MPPT电压目标值
	float BUS_V_set;				//母线电压目标值

	float RMS_IL;					//逆变器输出电流RMS值	
	float filter_BAT_I;				//滤波后的电池电流	

	float TEMP;						//温度	
	float SOC;						//电池SOC	
	float total_Wh;					//总计发电量（Wh）
	float current_Wh;				//本次运行发电量（Wh）
}Control_Param_t;



extern SENSOR_DATA sensor_data;
extern StateMachine_t state_machine;
extern Control_Param_t control_param;

extern QPR_t qpr_v;
extern PMR_t pmr_i;
extern VSG_t vsg;		
extern SOGI_PLL_t sogi_pll_UG;			
extern RMS_t rms_UO;
extern RMS_t rms_UG;		
extern RMS_t rms_IL;			
extern PQ_t pq;			



extern PI_Position_t pi_bat_v;
extern PI_Position_t pi_bat_i;
extern PI_Position_t pi_mppt_v;	

extern Harmonic_Analyzer_t harmonic_analyzer;	

extern float bat_output_v;
extern float bat_output_i;
extern LPF_1st lpf_1st_BAT_I;


extern float mppt_output_v;		

void CTRL_Init(void);	//初始化控制算法
void INV_Init(void);

void task_main(void);	//主任务循环状态机	

void Inverter_OFF_GRID_Loop_20kHz(void);			//离网运行循环	
void Inverter_Sync_Loop_20kHz(void);				//逆变器同步循环	
void Inverter_Run_Loop_20kHz(void);					//逆变器运行循环



void Bat_Loop_20kHz(void);			//电池循环	


void MPPT_REF_Loop_2Hz(void);		//MPPT参考电压更新
void MPPT_Loop_20kHz(void);			//MPPT循环	



void ADC1_to_value(void);
void ADC2_to_value(void);
void ADC3_to_value(void);	


void Set_Fault_Threshold(uint8_t type, float threshold);

void Shut_ALL(void);
void Shut_PV(void);
void Shut_INV(void);




float adc_to_temperature(uint16_t adc);

float ocv_to_soc(float ocv);		//根据电池电压计算SOC
void BMS_Init(void);				//初始化BMS参数
float Update_Soc_100ms(float current_A);	//更新电池SOC

float Power_Dispatch(float SOC,float MPPT_P_INPUT);

void EnergyMeter_Init(void);
void EnergyMeter_Accumulate_100ms(float power_w);	//100ms内累计电能

#endif
