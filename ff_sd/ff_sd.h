#ifndef __FF_SD_H
#define __FF_SD_H


/********************头文件********************/
#include "diskio.h"
#include "sdcard.h"
#include "ff.h"
#include "HeaderFiles.h"



/********************用户函数*******************/

int ff_sd_init(void);

//fatfs_sdcard_createfile("sample/sampledatetime.txt")
FRESULT fatfs_sdcard_createfile(const TCHAR *FileName);

void append_write_file(const TCHAR *FileName, const void *write_buffer, size_t size);

void sd_card_printf(const TCHAR *FileName, char *format, ...);

FRESULT sd_card_read(const TCHAR *FileName);

//float read_ratio_value(const TCHAR *FileName, float default_value);

//FRESULT write_ratio_value(const char* filename, float new_ratio);

//float read_limit_value(const char* filename, float default_value);

/* 创建目录函数声明 */
FRESULT fatfs_sdcard_mkdir(const TCHAR *DirName);

//FRESULT write_limit_value(const char* filename, float new_limit);

float read_config_float(const char* filename, const char* section, const char* key, float default_value);

FRESULT write_config_value(const char* filename, const char* section, const char* key, float new_value);

int find_conf(void);

uint32_t get_total_space_kb(void);

void craet_log_file(void);

#endif



