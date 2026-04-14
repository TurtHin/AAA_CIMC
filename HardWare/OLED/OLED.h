/************************************************************
 * 版权：2025CIMC Copyright。
 * 文件：OLED.h
 * 作者: Lingyu Meng
 * 平台: 2025CIMC IHD-V04
 * 说明: OLED 显示驱动接口（软件I2C）
************************************************************/

#ifndef __OLED_H
#define __OLED_H

/************************* 头文件 *************************/
#include "HeaderFiles.h"

/************************* 基础类型 *************************/
#define u8  unsigned char
#define u32 unsigned int

/************************* 引脚映射 *************************/
/* 引脚来自 Board_Pins.h，避免在驱动里硬编码 */
#define OLED_SCL_PORT    BOARD_OLED_SCL_PORT
#define OLED_SCL_PIN     BOARD_OLED_SCL_PIN
#define OLED_SDA_PORT    BOARD_OLED_SDA_PORT
#define OLED_SDA_PIN     BOARD_OLED_SDA_PIN

/* SCL/SDA 控制宏 */
#define OLED_SCLK_Set()  gpio_bit_set(OLED_SCL_PORT, OLED_SCL_PIN)
#define OLED_SCLK_Clr()  gpio_bit_reset(OLED_SCL_PORT, OLED_SCL_PIN)
#define OLED_SDIN_Set()  gpio_bit_set(OLED_SDA_PORT, OLED_SDA_PIN)
#define OLED_SDIN_Clr()  gpio_bit_reset(OLED_SDA_PORT, OLED_SDA_PIN)
#define IIC_READ_SDA     gpio_input_bit_get(OLED_SDA_PORT, OLED_SDA_PIN)

#define OLED_CMD   0
#define OLED_DATA  1

/************************* 低层接口 *************************/
void I2C_Start(void);
void I2C_Stop(void);
void I2C_WaitAck(void);
void Send_Byte(u8 dat);
void OLED_WR_Byte(u8 dat, u8 mode);
void OLED_DisPlay_On(void);
void OLED_DisPlay_Off(void);
void OLED_WR_BP(u8 x, u8 y);

/************************* 显示接口 *************************/
void OLED_Init(void);
void OLED_Refresh(void);
void OLED_Clear(void);
void OLED_ClearArea(int16_t X, int16_t Y, u8 Width, u8 Height);

void OLED_ShowChar(u8 x, u8 y, u8 chr, u8 size1);
void OLED_ShowChars(int16_t X, int16_t Y, char Char, uint8_t FontSize);
void OLED_ShowStrings(int16_t X, int16_t Y, char *String, uint8_t FontSize);
void OLED_ShowNum(u8 x, u8 y, u32 num, u8 len, u8 size1);
void OLED_ShowChinese(u8 x, u8 y, u8 num, u8 size1);
void OLED_ShowImage(int16_t X, int16_t Y, uint8_t Width, uint8_t Height, const uint8_t *Image);
void OLED_Printf(int16_t X, int16_t Y, uint8_t FontSize, char *format, ...);

/************************* 图形接口 *************************/
void OLED_DrawPoint(u8 x, u8 y);
void OLED_DrawLine(u8 x1, u8 y1, u8 x2, u8 y2);
void OLED_DrawCircle(u8 x, u8 y, u8 r);
void OLED_ClearPoint(u8 x, u8 y);

/************************* 特效接口 *************************/
void OLED_ColorTurn(u8 i);
void OLED_ReverseArea(int16_t X, int16_t Y, uint8_t Width, uint8_t Height);
void OLED_DisplayTurn(u8 i);
void OLED_ScrollDisplay(u8 num, u8 space);

#endif

/**************************** End *****************************/
