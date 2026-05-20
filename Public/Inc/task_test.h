#ifndef _TASK_TEST_H
#define	_TASK_TEST_H

#include "main.h"


extern uint32_t time_count;		//任务时间计数器



uint32_t time_test(void (*task)(void));
	


#endif


