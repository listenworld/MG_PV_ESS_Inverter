#ifndef _USER_UPDATE_H
#define _USER_UPDATE_H

#include "lvgl.h"
#include <math.h>
#include "string.h"
#include "CTRL.h"
#include "main.h"

extern StateMachine_t state_machine;




void user_chart2_create(void);
void buf_push2(int32_t value);
void buf_get_latest2(int32_t *dst, uint32_t count);
void add_data2(lv_timer_t * t);
void add_fft_data(lv_timer_t * t);

extern void get_ADC_data(uint8_t index);
extern uint8_t _index ;
#endif
