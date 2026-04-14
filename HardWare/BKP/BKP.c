
#include "BKP.h"


// BKPSRAM初始化
void BKPSRAM_init(void)
{
    rcu_periph_clock_enable(RCU_BKPSRAM);
    pmu_backup_ldo_config(PMU_BLDOON_ON);
    pmu_backup_write_enable();
    pmu_lowdriver_mode_enable();
    while(pmu_flag_get(PMU_FLAG_BLDORF) == RESET) {} // 等待稳压器就绪
}

// BKPSRAM数据读取
uint16_t Rd_s16_BKPSRAM(uint16_t add)
{
    uint32_t offset = (0x07ff & add) * 2;
    return *(__IO uint16_t *)(BKPSRAM_BASE + offset);
}

// BKPSRAM数据写入
void Write_s16_BKPSRAM(uint16_t add, uint16_t d)
{
    uint32_t offset = (0x07ff & add) * 2;
    *(__IO uint16_t *)(BKPSRAM_BASE + offset) = d;
}

// 初始化或更新计数器
void BKP_Counter_Update(void)
{
    // 检查魔术字是否存在（判断是否为首次使用）
    if(Rd_s16_BKPSRAM(MAGIC_ADDR) != MAGIC_WORD) {
        // 首次使用：写入魔术字并初始化计数器
        Write_s16_BKPSRAM(MAGIC_ADDR, MAGIC_WORD);
        Write_s16_BKPSRAM(COUNTER_ADDR, 0);
    }
    
    // 读取当前计数值并加1
    uint16_t count = Rd_s16_BKPSRAM(COUNTER_ADDR);
    count++;
    
    // 写回新的计数值
    Write_s16_BKPSRAM(COUNTER_ADDR, count);
}

// 获取当前计数值
uint16_t BKP_Get_Counter(void)
{
    return Rd_s16_BKPSRAM(COUNTER_ADDR);
}


