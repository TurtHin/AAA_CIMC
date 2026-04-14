/************************************************************
 * 版权：2025CIMC Copyright。
 * 文件：key.h
 * 作者: Lingyu Meng
 * 平台: 2025CIMC IHD-V04
 * 说明: 按键驱动与外部中断接口
************************************************************/

#ifndef __KEY_H
#define __KEY_H

#include "HeaderFiles.h"

/************************ 共享状态 ************************/
extern uint8_t key_press;
extern _Bool sampling_enabled;

/************************ 引脚映射 ************************/
#define KEY1_PORT BOARD_KEY1_PORT
#define KEY1_PIN  BOARD_KEY1_PIN

#define KEY2_PORT BOARD_KEY2_PORT
#define KEY2_PIN  BOARD_KEY2_PIN

#define KEY3_PORT BOARD_KEY3_PORT
#define KEY3_PIN  BOARD_KEY3_PIN

/* PB3 在 V2.0 板上复用为 SPI_SCK，KEY4 逻辑保留但默认不启用 */
#define KEY4_PORT BOARD_KEY4_PORT
#define KEY4_PIN  BOARD_KEY4_PIN

/************************ 接口定义 ************************/
void key_Init(void);
uint8_t key_stat(uint32_t port, uint16_t pin);

void EXTI_PIN_Init0(void);
void EXTI_PIN_Init1(void);
void EXTI_PIN_Init2(void);
void EXTI_PIN_Init3(void);

#endif

/**************************** End *****************************/
