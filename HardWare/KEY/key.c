/************************************************************
 * 版权：2025CIMC Copyright。
 * 文件：key.c
 * 作者: Lingyu Meng
 * 平台: 2025CIMC IHD-V04
 * 说明: 按键输入与 EXTI 中断处理
************************************************************/

#include "key.h"

/************************ 全局状态 ************************/
_Bool sampling_enabled = 0;
uint8_t key_press = 0;

/************************************************************
 * Function : key_Init
 * Brief    : 初始化按键GPIO输入
 * Notes    : V2.0 板卡仅启用 KEY1/KEY2/KEY3
************************************************************/
void key_Init(void)
{
    rcu_periph_clock_enable(RCU_SYSCFG);
    rcu_periph_clock_enable(RCU_GPIOB);
    rcu_periph_clock_enable(RCU_GPIOC);

    gpio_mode_set(KEY1_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, KEY1_PIN | KEY2_PIN);
    gpio_mode_set(KEY3_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, KEY3_PIN);
}

/************************************************************
 * Function : key_stat
 * Brief    : 读取按键状态（按下返回1，松开返回0）
************************************************************/
uint8_t key_stat(uint32_t port, uint16_t pin)
{
    if (RESET == gpio_input_bit_get(port, pin)) {
        delay_1ms(100);
        if (RESET == gpio_input_bit_get(port, pin)) {
            while (RESET == gpio_input_bit_get(port, pin)) {}
            return 1;
        }
    }
    return 0;
}

/************************************************************
 * EXTI line init
************************************************************/
void EXTI_PIN_Init0(void)
{
    nvic_irq_enable(EXTI0_IRQn, 1, 0);
    syscfg_exti_line_config(EXTI_SOURCE_GPIOB, EXTI_SOURCE_PIN0);
    exti_init(EXTI_0, EXTI_INTERRUPT, EXTI_TRIG_FALLING);
    exti_interrupt_enable(EXTI_0);
    exti_interrupt_flag_clear(EXTI_0);
}

void EXTI_PIN_Init1(void)
{
    nvic_irq_enable(EXTI1_IRQn, 1, 0);
    syscfg_exti_line_config(EXTI_SOURCE_GPIOB, EXTI_SOURCE_PIN1);
    exti_init(EXTI_1, EXTI_INTERRUPT, EXTI_TRIG_FALLING);
    exti_interrupt_enable(EXTI_1);
    exti_interrupt_flag_clear(EXTI_1);
}

void EXTI_PIN_Init2(void)
{
    nvic_irq_enable(EXTI2_IRQn, 1, 0);
    syscfg_exti_line_config(EXTI_SOURCE_GPIOC, EXTI_SOURCE_PIN2);
    exti_init(EXTI_2, EXTI_INTERRUPT, EXTI_TRIG_FALLING);
    exti_interrupt_enable(EXTI_2);
    exti_interrupt_flag_clear(EXTI_2);
}

void EXTI_PIN_Init3(void)
{
    /*
     * V2.0 schematic: PB3 is used by SPI Flash SCK.
     * Do not configure EXTI3 to avoid pin conflict with external flash.
     */
}

/************************************************************
 * EXTI IRQ handlers used by sample-cycle shortcut keys
************************************************************/
void EXTI1_IRQHandler(void)
{
    if (RESET != exti_interrupt_flag_get(EXTI_1)) {
        delay_1ms(20);
        key_press = 1;
        printf("sample cycle adjust:5 \r\n");
        timecount = 0;
        exti_interrupt_flag_clear(EXTI_1);
    }
}

void EXTI2_IRQHandler(void)
{
    if (RESET != exti_interrupt_flag_get(EXTI_2)) {
        delay_1ms(20);
        key_press = 2;
        printf("sample cycle adjust:10 \r\n");
        timecount = 0;
        exti_interrupt_flag_clear(EXTI_2);
    }
}

void EXTI3_IRQHandler(void)
{
    if (RESET != exti_interrupt_flag_get(EXTI_3)) {
        delay_1ms(20);
        key_press = 3;
        printf("sample cycle adjust:15 \r\n");
        timecount = 0;
        exti_interrupt_flag_clear(EXTI_3);
    }
}

/**************************** End *****************************/
