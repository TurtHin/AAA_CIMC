#include "tim.h"

 int timecount = 0;         // 定时器中断计数器
 uint8_t refresh_interval = 5; // 默认刷新周期5秒（单位：秒）

void timer0_config(void)//定时器
{
    // 开启时钟
    rcu_periph_clock_enable(RCU_TIMER0);
    
    // 配置定时器参数
    timer_parameter_struct timer_initpara;
    timer_struct_para_init(&timer_initpara);
    
    // 系统主频240MHz，定时器输入时钟240MHz（APB1总线）
    // 分频系数 = 24000 - 1（将240MHz分频成10kHz）
    // 计数周期 = 10000 - 1（10kHz计数10000次 = 1秒）
    timer_initpara.prescaler         = 24000 - 1;       // 预分频值
    timer_initpara.alignedmode       = TIMER_COUNTER_EDGE; // 边沿对齐
    timer_initpara.counterdirection  = TIMER_COUNTER_UP;   // 向上计数
    timer_initpara.period            = 10000 - 1;        // 自动重装载值
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1; // 时钟分频因子
    timer_initpara.repetitioncounter = 0;                // 重复计数器值
    timer_init(TIMER0, &timer_initpara);
    
    // 使能更新中断
    timer_interrupt_enable(TIMER0, TIMER_INT_UP);
    
    // 配置NVIC
    nvic_irq_enable(TIMER0_UP_TIMER9_IRQn, 1, 1); // 优先级1，子优先级1
    
    // 使能定时器
    timer_enable(TIMER0);
}
void update_display()
{
    while(SET != adc_flag_get(ADC0, ADC_FLAG_EOC)) {} // 等待转换完成
    (void)ADC_RDATA(ADC0);                   // 读取并丢弃原始ADC数据（值由Vol_Value统一管理）
		printf("%2.2f",Vol_Value);
    OLED_Clear();
    OLED_Printf(0, 16, 8, "%2.2fV", Vol_Value);     // 显示电压值
    OLED_Printf(1, 0, 8, "%s", rtc_read_time()); // 显示当前周期
    rtc_show_time();                                // 显示RTC时间
    OLED_Refresh();
    adc_flag_clear(ADC0, ADC_FLAG_EOC); // 清除ADC标志
}








void timer1_config(void){
	// 开启时钟
    rcu_periph_clock_enable(RCU_TIMER1);
    
    // 配置定时器参数
    timer_parameter_struct timer1_initpara;
    timer_struct_para_init(& timer1_initpara);
    
    // 系统主频240MHz，定时器输入时钟240MHz（APB1总线）
    // 分频系数 = 24000 - 1（将240MHz分频成10kHz）
    // 计数周期 = 10000 - 1（10kHz计数10000次 = 1秒）
    timer1_initpara.prescaler         = 12000 - 1;       // 预分频值
    timer1_initpara.alignedmode       = TIMER_COUNTER_EDGE; // 边沿对齐
    timer1_initpara.counterdirection  = TIMER_COUNTER_UP;   // 向上计数
    timer1_initpara.period            = 5000 - 1;        // 自动重装载值
    timer1_initpara.clockdivision     = TIMER_CKDIV_DIV1; // 时钟分频因子
    timer1_initpara.repetitioncounter = 0;                // 重复计数器值
    timer_init(TIMER1, & timer1_initpara);
    
    // 使能更新中断
    timer_interrupt_enable(TIMER1, TIMER_INT_UP);
    
    // 配置NVIC
    nvic_irq_enable(TIMER1_IRQn, 2, 1); // 优先级2，子优先级1
    
    // 使能定时器
    timer_enable(TIMER1);

	
}
void TIMER1_IRQHandler()
{
	if(timer_interrupt_flag_get(TIMER1, TIMER_INT_UP) != RESET){

			if(sampling_enabled){
				
		  gpio_bit_toggle(LED1_PORT,LED1_PIN);
	
			
		}else{
			gpio_bit_reset(GPIOA, GPIO_PIN_4);  
		}

		timer_interrupt_flag_clear(TIMER1, TIMER_INT_UP);

	}
}



