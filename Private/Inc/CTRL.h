# ifndef CTRL_H
# define CTRL_H

#include "main.h"
#include "Sample.h"
#include "arm_math.h"
#include "PLL.h"
#include "SVPWM.h"
#include "PID.h"

#define CCMRAM __attribute__((section("ccmram")))


#define		BUS_V_coefficient		20.000f					//母线电压系数
#define		UG_coefficient			1.000f					//UG系数
#define		IL_coefficient			8.000f					//IL系数
#define		UO_coefficient			1.000f					//UO系数

#define		BAT_V_coefficient		8.200f					//电池电压系数
#define		BAT_I_coefficient		8.000f					//电池电流系数
#define		PV_V_coefficient		8.200f					//光伏电压系数
#define		PV_I_coefficient		8.000f					//光伏电流系数




extern HRTIM_HandleTypeDef hhrtim1;
extern DAC_HandleTypeDef hdac1;
extern DAC_HandleTypeDef hdac3;


extern uint16_t AD1_Buf[];
extern uint16_t AD2_Buf[];
extern uint16_t AD3_Buf[];

extern PI_Position_t pi_bat_v;
extern PI_Position_t pi_bat_i;

//ADC采样类型枚举
typedef enum
{
	ADC1_BUS_V,
	ADC1_IL,
	ADC1_UG,
	ADC1_UO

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

// 传感器数据结构体	
typedef struct
{
	float UO,UG,IL;										//逆变器电压电流				
	float BAT_V,BAT_I;									//电池电压电流
	float PV_V,PV_I;									//光伏电压电流
	float DC_TEMP,AC_TEMP;								//直流端温度|交流端温度
	float BUS_V;										//母线电压

	float UO_offest,UG_offest,IL_offest,BUS_V_offest;	//逆变器电压电流偏移
	float BAT_V_offest,BAT_I_offest;					//电池电压电流偏移
	float PV_V_offest,PV_I_offest;						//光伏电压电流偏移
	float DC_TEMP_offest,AC_TEMP_offest;				//直流端温度|交流端温度偏移
	
}SENSOR_DATA;



//状态机枚举
typedef enum 
{
    STATE_Init = 0,         // 初始化阶段
    STATE_Wait,          	// 等待命令阶段
    STATE_Start,      		// 启动阶段
	STATE_Grid_Sync,		// 电网同步阶段
	STATE_Running,			// 正常运行阶段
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
	uint8_t init_finish_flag;			//初始化完成标志位
	uint8_t grid_flag;					//并网标志位
	uint8_t fault_flag;					//故障标志位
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
	float BAT_V_set,BAT_I_set;		//电池电压电流目标值
	float PV_V_set,PV_I_set;		//光伏电压电流目标值
	float BUS_V_set;				//母线电压目标值
}Control_Param_t;



extern SENSOR_DATA sensor_data;
extern StateMachine_t state_machine;
extern Control_Param_t control_param;

void CTRL_Init(void);	//初始化控制算法


void MG_Loop(void);	//逆逆变器循环	
void Bat_Loop(void);	//电池循环	
void MPPT_Loop(void);	//MPPT循环	



void ADC1_to_value(void);
void ADC2_to_value(void);
void ADC3_to_value(void);	


void Set_Fault_Threshold(uint8_t type, float threshold);


#endif
