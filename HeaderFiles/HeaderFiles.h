/************************************************************
 * 版权：2025CIMC Copyright。
 * 文件：HeaderFiles.h
 * 作者: Lingyu Meng
 * 平台: 2025 CIMC IHD V04
 * 说明: 工程统一头文件，聚合芯片库、标准库和本工程模块头
************************************************************/

#ifndef __HEADERFILES_H
#define __HEADERFILES_H

/************************* 芯片与外设库 *************************/
#include "gd32f4xx.h"
#include "gd32f4xx_libopt.h"
#include "gd32f4xx_rcu.h"
#include "gd32f4xx_gpio.h"
#include "gd32f4xx_adc.h"
#include "gd32f4xx_misc.h"
#include "gd32f4xx_usart.h"
#include "gd32f4xx_rtc.h"
#include "gd32f4xx_pmu.h"

/* 统一板级引脚配置 */
#include "Board_Pins.h"

/************************* 标准库 *************************/
#include "systick.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>
#include <time.h>
#include <stdarg.h>

/************************* 工程模块头 *************************/
#include "Function.h"
#include "led.h"
#include "key.h"
#include "usart0.h"
#include "ADC.h"
#include "OLED.h"
#include "OLED_Data.h"
#include "RTC.h"
#include "tim.h"
#include "ff_sd.h"
#include "BKP.h"
#include "SPI_FLASH.h"

#endif

/**************************** End *****************************/
