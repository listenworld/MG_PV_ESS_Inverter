#ifndef INC_DWT_H_
#define INC_DWT_H_

#include "main.h"

void DWT_Init(void);
float DWT_time_test(void (*task)(void));
void DWT_Delay_us(uint32_t xus);
void DWT_Delay_ms(uint32_t xms);
void DWT_Delay_s(uint32_t xs);
uint32_t DWT_Get_Delta_Cnt(void);


#endif 


