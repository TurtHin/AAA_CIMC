/************************************************************
 * 版权：2025CIMC Copyright。
 * 文件：main.c
 * 作者: Lingyu Meng
 * 平台: 2025 CIMC IHD V04
 * 说明: 程序主入口
************************************************************/

#include "HeaderFiles.h"

int main(void)
{
    /* 1. 初始化外设与系统状态 */
    System_Init();

    /* 2. 启动信息 */
    printf("====system init====\r\n");
    printf("Device_ID:2025-CIMC-%d\r\n", read_uint32_from_flash());
    printf("====system ready====\r\n");

    /* 3. OLED 初始界面 */
    OLED_Printf(0, 0, 8, "system idle");
    OLED_Refresh();

    /* 4. 命令循环（常驻） */
    UsrFunction();
}

/**************************** End *****************************/
