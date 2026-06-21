#ifndef _USER_UPDATE_H
#define _USER_UPDATE_H

#include "lvgl.h"
#include <math.h>
#include "string.h"
#include <stdlib.h> //测试使用  后续可注释

void user_chart2_create(void);
void buf_push2(int32_t value);
void buf_get_latest2(int32_t *dst, uint32_t count);
void add_data2(lv_timer_t * t);
void add_fft_data(lv_timer_t * t);

#endif
