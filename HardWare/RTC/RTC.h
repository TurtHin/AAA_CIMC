/************************************************************
 * 版权：2025CIMC Copyright。 
 * 文件：RTC.h
 * 作者: Qiao Qin @ GigaDevice
 * 平台: 2025CIMC IHD-V04
 * 版本: Qiao Qin     2025/4/20     V0.01    original
************************************************************/

#ifndef __RTC_H
#define __RTC_H
#include "HeaderFiles.h"

//宏定义
#define RTC_SECOND_INTERRUPT 1 //选择RTC中断的模式，1：每秒产生一个中断；0：按照闹钟配置产生一个中断

void RTC_Init(void);	// RTC初始化
void rtc_setup(void);	// RTC时钟设置
const char* rtc_read_time(void);	// 返回时间戳字符串
const char* rtc_read_time_coh(void);  //返回连续的时间戳字符串
void rtc_show_time(void);  //串口输出实时时间
void rtc_show_alarm(void);	// RTC闹钟
uint8_t usart_input_threshold(uint32_t value);  // 用作输入值有效校验
void rtc_pre_config(void);
volatile uint32_t get_beijing_unixtime(void);
void get_beijing_hidetime(char *output);
void decToHex(int n, char* output);


#endif
