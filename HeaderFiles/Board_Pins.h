#ifndef __BOARD_PINS_H
#define __BOARD_PINS_H

/*
 * Board_Pins.h
 *
 * Centralized board pin mapping for CIMC_DEMO.
 *
 * Notes:
 * 1) Keep all hardware pin assignments in this file.
 * 2) Driver modules should reference these macros instead of hardcoded pins.
 * 3) Current mapping follows GD32F470 Development Kit V2.0 schematic.
 */

#include "gd32f4xx.h"

/* =========================
 * OLED (software I2C)
 * ========================= */
#define BOARD_OLED_SCL_PORT        GPIOB
#define BOARD_OLED_SCL_PIN         GPIO_PIN_8
#define BOARD_OLED_SDA_PORT        GPIOB
#define BOARD_OLED_SDA_PIN         GPIO_PIN_9

/* =========================
 * External SPI Flash (GD25Q40E)
 * V2.0 schematic mapping:
 * SCK  -> PB3
 * MISO -> PB4
 * MOSI -> PB5
 * CS   -> PA15
 * ========================= */
#define BOARD_FLASH_SPI_PERIPH     SPI0
#define BOARD_FLASH_SCK_PORT       GPIOB
#define BOARD_FLASH_SCK_PIN        GPIO_PIN_3
#define BOARD_FLASH_MISO_PORT      GPIOB
#define BOARD_FLASH_MISO_PIN       GPIO_PIN_4
#define BOARD_FLASH_MOSI_PORT      GPIOB
#define BOARD_FLASH_MOSI_PIN       GPIO_PIN_5
#define BOARD_FLASH_CS_PORT        GPIOA
#define BOARD_FLASH_CS_PIN         GPIO_PIN_15

/* =========================
 * Keys
 * ========================= */
#define BOARD_KEY1_PORT            GPIOB
#define BOARD_KEY1_PIN             GPIO_PIN_0
#define BOARD_KEY2_PORT            GPIOB
#define BOARD_KEY2_PIN             GPIO_PIN_1
#define BOARD_KEY3_PORT            GPIOC
#define BOARD_KEY3_PIN             GPIO_PIN_2

/* PB3 is occupied by SPI flash SCK on V2.0, KEY4 is disabled. */
#define BOARD_KEY4_PORT            GPIOB
#define BOARD_KEY4_PIN             GPIO_PIN_3

#endif
