/************************************************************
 * 版权：2025CIMC Copyright。 
 * 文件：RTC.c
 * 作者: Qiao Qin @ GigaDevice
 * 平台: 2025CIMC IHD-V04
 * 版本: Qiao Qin     2025/4/20     V0.01    original
************************************************************/


#include "RTC.h"

#define RTC_CLOCK_SOURCE_LXTAL		// 配置RTC时钟源
#define BKP_VALUE    0x32F0

rtc_parameter_struct   rtc_initpara;
rtc_alarm_struct  rtc_alarm;
__IO uint32_t prescaler_a = 0, prescaler_s = 0;
uint32_t RTCSRC_FLAG = 0;



/*!
    \brief      main function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void RTC_Init(void)
{
    /* enable PMU clock */
    rcu_periph_clock_enable(RCU_PMU);
    /* enable the access of the RTC registers */
    pmu_backup_write_enable();
	
    rtc_pre_config();
    /* get RTC clock entry selection */
    RTCSRC_FLAG = GET_BITS(RCU_BDCTL, 8, 9);
	
		rtc_setup();

    /* check if RTC has aready been configured */
//    if((BKP_VALUE != RTC_BKP0) || (0x00 == RTCSRC_FLAG)){
//        /* backup data register value is not correct or not yet programmed
//        or RTC clock source is not configured (when the first time the program 
//        is executed or data in RCU_BDCTL is lost due to Vbat feeding) */
//        rtc_setup();
//    }else{
//        /* detect the reset source */
//        if (RESET != rcu_flag_get(RCU_FLAG_PORRST)){
//            printf("power on reset occurred....\n\r");
//        }else if (RESET != rcu_flag_get(RCU_FLAG_EPRST)){
//            printf("external reset occurred....\n\r");
//        }
//        printf("no need to configure RTC....\n\r");

//        rtc_show_time();
//    }
    rcu_all_reset_flag_clear();
		
		
}

/*!
    \brief      RTC configuration function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void rtc_pre_config(void)
{
    #if defined (RTC_CLOCK_SOURCE_IRC32K)
          rcu_osci_on(RCU_IRC32K);
          rcu_osci_stab_wait(RCU_IRC32K);
          rcu_rtc_clock_config(RCU_RTCSRC_IRC32K);

          prescaler_s = 0x13F;
          prescaler_a = 0x63;
    #elif defined (RTC_CLOCK_SOURCE_LXTAL)
          rcu_osci_on(RCU_LXTAL);
          rcu_osci_stab_wait(RCU_LXTAL);
          rcu_rtc_clock_config(RCU_RTCSRC_LXTAL);

          prescaler_s = 0xFF;
          prescaler_a = 0x7F;
    #else
    #error RTC clock source should be defined.
    #endif /* RTC_CLOCK_SOURCE_IRC32K */

    rcu_periph_clock_enable(RCU_RTC);
    rtc_register_sync_wait();
}

/*!
    \brief      use hyperterminal to setup RTC time and alarm
    \param[in]  none
    \param[out] none
    \retval     none
*/
void rtc_setup(void)
{
	char time_str[20] = {0}; // 存储输入的时间字符串
	printf("\r\nInput time: %s\r\n", time_str);

	
	// 读取完整的时间字符串
	usart_interrupt_disable(USART0, USART_INT_RBNE);
	nvic_irq_disable(USART0_IRQn);
	
	int index = 0;
	while(index < 19) {
			while(RESET == usart_flag_get(USART0, USART_FLAG_RBNE));
			char c = usart_data_receive(USART0);
			
			// 回显输入字符
			usart_data_transmit(USART0, c);
			
			// 回车或换行结束输入
			if(c == '\r' || c == '\n') {
					time_str[index] = '\0';
					break;
			}
			
			time_str[index++] = c;
			
			// 防止溢出
			if(index >= 19) {
					time_str[19] = '\0';
					break;
			}
	}
	
	// 恢复中断
	nvic_irq_enable(USART0_IRQn, 0, 0);
	usart_interrupt_enable(USART0, USART_INT_RBNE);
	
	
	// 解析时间字符串
	int year, month, day, hour, minute, second;
	int parsed = sscanf(time_str, "%d-%d-%d %d:%d:%d", 
											&year, &month, &day, &hour, &minute, &second);
	
	// 验证解析结果
	if(parsed != 6) {
			printf("Error: Invalid time format. Please use 'YYYY-MM-DD HH:MM:SS'\r\n");
			return;
	}
	
	// 验证时间范围
	if(year < 2000 || year > 2099) {
			printf("Error: Year must be between 2000-2099\r\n");
			return;
	}
	if(month < 1 || month > 12) {
			printf("Error: Month must be between 1-12\r\n");
			return;
	}
	if(day < 1 || day > 31) {
			printf("Error: Day must be between 1-31\r\n");
			return;
	}
	if(hour < 0 || hour > 23) {
			printf("Error: Hour must be between 0-23\r\n");
			return;
	}
	if(minute < 0 || minute > 59) {
			printf("Error: Minute must be between 0-59\r\n");
			return;
	}
	if(second < 0 || second > 59) {
			printf("Error: Second must be between 0-59\r\n");
			return;
	}
	
	// 将十进制值转换为BCD格式
	rtc_initpara.factor_asyn = prescaler_a;
			rtc_initpara.factor_syn = prescaler_s;
	rtc_initpara.year = ((year % 100) / 10) << 4 | (year % 10); // 后两位BCD
	rtc_initpara.month = (month / 10) << 4 | (month % 10);
	rtc_initpara.date = (day / 10) << 4 | (day % 10);
	rtc_initpara.hour = (hour / 10) << 4 | (hour % 10);
	rtc_initpara.minute = (minute / 10) << 4 | (minute % 10);
	rtc_initpara.second = (second / 10) << 4 | (second % 10);
	rtc_initpara.day_of_week = RTC_SATURDAY; // 默认值
	rtc_initpara.display_format = RTC_24HOUR;
	rtc_initpara.am_pm = RTC_AM;
	
	/* RTC当前时间配置 */
	if(ERROR == rtc_init(&rtc_initpara)) {
			printf("\n\r** RTC时间配置失败! **\n\r");
	} else {
			printf("\n\rRTC Config success\n\r");
			rtc_show_time();
			RTC_BKP0 = BKP_VALUE;
	}
}

/*!
    \brief      display the current time
    \param[in]  none
    \param[out] none
    \retval     none
*/
void rtc_show_time(void)
{
//    uint32_t time_subsecond = 0;
//    uint8_t subsecond_ss = 0,subsecond_ts = 0,subsecond_hs = 0;

    rtc_current_time_get(&rtc_initpara);

    /* get the subsecond value of current time, and convert it into fractional format */
//    time_subsecond = rtc_subsecond_get();
//    subsecond_ss=(1000-(time_subsecond*1000+1000)/400)/100;
//    subsecond_ts=(1000-(time_subsecond*1000+1000)/400)%100/10;
//    subsecond_hs=(1000-(time_subsecond*1000+1000)/400)%10;

    printf("Time:20%0.2x-%0.2x-%0.2x", 
           rtc_initpara.year, rtc_initpara.month, rtc_initpara.date);

    printf(" %0.2x:%0.2x:%0.2x \r\n", 
           rtc_initpara.hour, rtc_initpara.minute, rtc_initpara.second);
}

/*!
    \brief      return the current time
    \param[in]  none
    \param[out] none
    \retval     none
*/
const char* rtc_read_time(void) {
    static char time_str[20]; // 静态缓冲区存储时间字符串 "YYYY-MM-DD HH:MM:SS"
    
    // 获取当前时间（假设这个函数填充 rtc_initpara）
    rtc_current_time_get(&rtc_initpara);

    // 格式化为 "2025-01-01 12:30:45" 格式
    snprintf(time_str, sizeof(time_str), "20%.2x-%.2x-%.2x %.2x:%.2x:%.2x",
             rtc_initpara.year,
             rtc_initpara.month,
             rtc_initpara.date,
             rtc_initpara.hour,
             rtc_initpara.minute,
             rtc_initpara.second);

    return time_str;
}

const char* rtc_read_time_coh(void) {
    static char time_str[20]; // 静态缓冲区存储时间字符串 "YYYY-MM-DD HH:MM:SS"
    
    // 获取当前时间（假设这个函数填充 rtc_initpara）
    rtc_current_time_get(&rtc_initpara);

    // 格式化为 "20250101123045" 格式
    snprintf(time_str, sizeof(time_str), "20%.2x%.2x%.2x%.2x%.2x%.2x",
             rtc_initpara.year,
             rtc_initpara.month,
             rtc_initpara.date,
             rtc_initpara.hour,
             rtc_initpara.minute,
             rtc_initpara.second);

    return time_str;
}


/*!
    \brief      display the alram value
    \param[in]  none
    \param[out] none
    \retval     none
*/
void rtc_show_alarm(void)
{
    rtc_alarm_get(RTC_ALARM0,&rtc_alarm);
    printf("The alarm: %0.2x:%0.2x:%0.2x \n\r", rtc_alarm.alarm_hour, rtc_alarm.alarm_minute,\
           rtc_alarm.alarm_second);
}

/*!
    \brief      get the input character string and check if it is valid
    \param[in]  none
    \param[out] none
    \retval     input value in BCD mode
*/
uint8_t usart_input_threshold(uint32_t value)
{
	uint32_t index = 0;
    uint32_t tmp[2] = {0, 0};
    
    // 禁用USART0中断
    usart_interrupt_disable(USART0, USART_INT_RBNE);
    nvic_irq_disable(USART0_IRQn);
    
    while (index < 2){
        while (RESET == usart_flag_get(USART0, USART_FLAG_RBNE));
        tmp[index++] = usart_data_receive(USART0);
        
        if ((tmp[index - 1] < 0x30) || (tmp[index - 1] > 0x39)){
            printf("\n\r please input a valid number between 0 and 9 \n\r");
            index--;
        }
    }
    
    index = (tmp[1] - 0x30) + ((tmp[0] - 0x30) * 10);
    if (index > value){
        printf("\n\r please input a valid number between 0 and %d \n\r", value);
        // 恢复中断
        nvic_irq_enable(USART0_IRQn, 0, 0);
        usart_interrupt_enable(USART0, USART_INT_RBNE);
        return 0xFF;
    }
    
    index = (tmp[1] - 0x30) + ((tmp[0] - 0x30) <<4);
    
    // 恢复中断
    nvic_irq_enable(USART0_IRQn, 0, 0);
    usart_interrupt_enable(USART0, USART_INT_RBNE);
    
    return index;
}


volatile uint32_t get_beijing_unixtime(void)
{
	time_t time_cnt;		//定义秒计数器数据类型
	struct tm time_date;	//定义日期时间数据类型
	
	time_date.tm_year = rtc_initpara.year/16 * 10 + rtc_initpara.year % 16+ 2000 - 1900 ;		//将数组的时间赋值给日期时间结构体
	time_date.tm_mon = rtc_initpara.month /16 * 10 + rtc_initpara.month  % 16 - 1;
	time_date.tm_mday = rtc_initpara.date/16 * 10 + rtc_initpara.date % 16;
	time_date.tm_hour = rtc_initpara.hour/16 * 10 + rtc_initpara.hour % 16;
	time_date.tm_min = rtc_initpara.minute /16 * 10 + rtc_initpara.minute  % 16 ;
	time_date.tm_sec = rtc_initpara.second /16 * 10 + rtc_initpara.second  % 16;
	
	time_cnt = mktime(&time_date) - 8 * 60 * 60;	//调用mktime函数，将日期时间转换为秒计数器格式
													//- 8 * 60 * 60为东八区的时区调整
	return time_cnt;
}

void decToHex(int n, char* output) {
    if (n == 0) {
        strcpy(output, "0");
        return;
    }
    char hexDigits[] = "0123456789ABCDEF";
    char buffer[20];
    int i = 0;
    
    while (n > 0) {
        buffer[i++] = hexDigits[n % 16];
        n /= 16;
    }
    
    // 反转字符串
    for (int j = 0; j < i; j++) {
        output[j] = buffer[i - j - 1];
    }
    output[i] = '\0'; // 字符串结束符
}


/*将转化为16进制的隐藏时间戳存到数组里*/
void get_beijing_hidetime(char *output){
    decToHex(get_beijing_unixtime (), output);  
}





