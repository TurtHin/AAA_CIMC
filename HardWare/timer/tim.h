#ifndef __TIM_H
#define __TIM_H

/***************头文件*********************/
#include "HeaderFiles.h"


/****************宏定义********************/
extern int timecount;
extern uint8_t refresh_interval;




/****************用户函数******************/
void timer0_config(void);
void update_display(void);
void timer1_config(void);
void TIMER1_IRQHandler(void);


#endif
