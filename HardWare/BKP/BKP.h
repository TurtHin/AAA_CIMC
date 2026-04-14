

#ifndef __BKP_H
#define __BKP_H

#include "HeaderFiles.h"

// BKPSRAM基础地址
#define BKPSRAM_BASE 0x40024000
// 定义计数器存储地址和魔术字
#define COUNTER_ADDR     0x0000   // 计数器存储地址
#define MAGIC_ADDR       0x0001   // 魔术字存储地址
#define MAGIC_WORD       0xA5A5   // 魔术字值


// 函数声明
void BKPSRAM_init(void);
uint16_t Rd_s16_BKPSRAM(uint16_t add);
void Write_s16_BKPSRAM(uint16_t add, uint16_t d);
void BKP_Counter_Update(void);
uint16_t BKP_Get_Counter(void);

#endif
