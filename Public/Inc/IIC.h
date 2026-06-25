//#ifndef __IIC_H
//#define __IIC_H

//#include "stm32g4xx_hal.h"               // Device header

//// 1. 引脚定义映射
//#define CT_SCL_PORT     GPIOC
//#define CT_SCL_PIN      GPIO_PIN_6
//#define CT_SDA_PORT     GPIOC
//#define CT_SDA_PIN      GPIO_PIN_7

//// 2. IO操作宏定义 
//#define CT_IIC_SCL(n)   HAL_GPIO_WritePin(CT_SCL_PORT, CT_SCL_PIN, (n ? GPIO_PIN_SET : GPIO_PIN_RESET))
//#define CT_IIC_SDA(n)   HAL_GPIO_WritePin(CT_SDA_PORT, CT_SDA_PIN, (n ? GPIO_PIN_SET : GPIO_PIN_RESET))
//#define CT_READ_SDA     HAL_GPIO_ReadPin(CT_SDA_PORT, CT_SDA_PIN)

//// 3. 触摸芯片控制引脚 (PA11, PA12)
//#define FT_RST(n)       HAL_GPIO_WritePin(GPIOA, GPIO_PIN_12, (n ? GPIO_PIN_SET : GPIO_PIN_RESET))
//#define FT_INT          HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_11)

//// IIC所有操作函数
//void CT_IIC_Init(void);                	 
//void CT_IIC_Start(void);				
//void CT_IIC_Stop(void);	  				
//void CT_IIC_Send_Byte(uint8_t txd);			
//uint8_t CT_IIC_Read_Byte(uint8_t ack);	
//uint8_t CT_IIC_Wait_Ack(void); 				
//void CT_IIC_Ack(void);					
//void CT_IIC_NAck(void);					

//#endif
