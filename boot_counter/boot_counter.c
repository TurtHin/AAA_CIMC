#include "gd32f4xx.h"
#include <stdint.h>

// 宏定义
#define BOOT_COUNT_ADDR_BASE   0x0807F000  // 使用Bank0最后一个扇区(0.5KB空间)
#define BOOT_COUNT_KEY         0xAA55AA55  // 数据有效标识
#define BOOT_COUNT_MAX_INDEX   128         // 最大存储位置数

// 上电计数数据结构(确保4字节对齐)
typedef struct {
    uint32_t magic;     // 标识有效数据的魔数
    uint32_t count;      // 实际上电次数
} BootCountType;

/* 初始化Flash控制器 */
void flash_init(void) {
    rcu_periph_clock_enable(RCU_FMC);
    fmc_unlock();
}

/* 擦除指定扇区 */
void flash_erase_sector(void) {
    fmc_flag_clear(FMC_FLAG_BANK0_END | FMC_FLAG_BANK0_WPERR | FMC_FLAG_BANK0_PGERR);
    
    fmc_page_erase(BOOT_COUNT_ADDR_BASE);
    fmc_flag_clear(FMC_FLAG_BANK0_END | FMC_FLAG_BANK0_WPERR | FMC_FLAG_BANK0_PGERR);
}

/* 写入单个32位数据到指定地址 */
void flash_write_word(uint32_t addr, uint32_t data) {
    fmc_word_program(addr, data);
    fmc_flag_clear(FMC_FLAG_BANK0_END | FMC_FLAG_BANK0_WPERR | FMC_FLAG_BANK0_PGERR);
}

/* 主功能函数：记录并返回上电次数 */
uint32_t record_boot_count(void) {
    static uint32_t boot_count = 0;
    BootCountType *pBoot;
    uint32_t next_index = 0;
    uint32_t valid_found = 0;
    uint32_t new_count = 1;
    
    // 初始化Flash
    flash_init();
    
    // 在保留区域搜索最新有效数据
    for (uint32_t i = 0; i < BOOT_COUNT_MAX_INDEX; i++) {
        pBoot = (BootCountType*)(BOOT_COUNT_ADDR_BASE + i * sizeof(BootCountType));
        
        if (pBoot->magic == BOOT_COUNT_KEY) {
            valid_found = 1;
            boot_count = pBoot->count;
            next_index = i + 1;  // 指向下一个可用位置
        }
        else {
            // 遇到无效数据停止搜索
            break;
        }
    }
    
    // 计算新计数值
    if (valid_found) {
        new_count = boot_count + 1;
    }
    
    // 处理空间已满的情况
    if (next_index >= BOOT_COUNT_MAX_INDEX) {
        flash_erase_sector();
        next_index = 0;
    }
    
    // 准备写入新数据
    uint32_t write_addr = BOOT_COUNT_ADDR_BASE + next_index * sizeof(BootCountType);
    
    // 创建新数据结构
    BootCountType new_data = {
        .magic = BOOT_COUNT_KEY,
        .count = new_count
    };
    
    // 写入Flash
    flash_write_word(write_addr, new_data.magic);
    flash_write_word(write_addr + 4, new_data.count);
    
    // 完成操作
    fmc_lock();
    
    return new_count;
}

/*
使用说明：
1. 在main函数初始化后立即调用此函数
2. 推荐在SystemInit()之后立即调用
3. 函数返回值为当前上电次数
4. 实际使用时建议添加Flash操作超时处理

注意：
1. BOOT_COUNT_ADDR_BASE需要根据实际工程调整
2. 工程配置需保留Flash最后扇区不被程序占用
3. 每次上电调用会消耗约0.1ms~10ms（主要取决于擦除时间）
*/