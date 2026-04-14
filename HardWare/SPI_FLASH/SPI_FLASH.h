#ifndef __SPI_FLASH_H
#define __SPI_FLASH_H

/************************* 头文件 *************************/
#include "HeaderFiles.h"

/************************* 基础配置 *************************/
#define SPI_FLASH_PAGE_SIZE           0x100

/* 引脚和外设来自 Board_Pins.h */
#define SPI_FLASH_SPI_PERIPH          BOARD_FLASH_SPI_PERIPH
#define SPI_FLASH_CS_PORT             BOARD_FLASH_CS_PORT
#define SPI_FLASH_CS_PIN              BOARD_FLASH_CS_PIN
#define SPI_FLASH_CS_LOW()            gpio_bit_reset(SPI_FLASH_CS_PORT, SPI_FLASH_CS_PIN)
#define SPI_FLASH_CS_HIGH()           gpio_bit_set(SPI_FLASH_CS_PORT, SPI_FLASH_CS_PIN)

/************************* 基础驱动接口 *************************/
void spi_flash_init(void);
void spi_flash_sector_erase(uint32_t sector_addr);
void spi_flash_bulk_erase(void);
void spi_flash_page_write(uint8_t *pbuffer, uint32_t write_addr, uint16_t num_byte_to_write);
void spi_flash_buffer_write(uint8_t *pbuffer, uint32_t write_addr, uint16_t num_byte_to_write);
void spi_flash_buffer_read(uint8_t *pbuffer, uint32_t read_addr, uint16_t num_byte_to_read);
uint32_t spi_flash_read_id(void);
void spi_flash_start_read_sequence(uint32_t read_addr);
uint8_t spi_flash_read_byte(void);
uint8_t spi_flash_send_byte(uint8_t byte);
uint16_t spi_flash_send_halfword(uint16_t half_word);
void spi_flash_write_enable(void);
void spi_flash_wait_for_write_end(void);

/************************* 业务封装接口 *************************/
int flash_write_float(uint32_t addr, float value);
float flash_read_float(uint32_t addr);

void write_uint32_to_flash(uint32_t value);
uint32_t read_uint32_from_flash(void);

void write_count_sample_to_flash(uint8_t value);
void write_over_limit_to_flash(uint8_t value);
void write_hide_to_flash(uint8_t value);
uint8_t read_count_sample_from_flash(void);
uint8_t read_over_limit_from_flash(void);
uint8_t read_hide_from_flash(void);

#endif
