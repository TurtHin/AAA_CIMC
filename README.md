# CIMC_DEMO 项目说明

## 1. 工程定位
本工程基于 GD32F470，完成 ADC 采样、OLED 显示、串口命令交互、SD 卡文件记录、外部 SPI Flash 参数存储等功能。

## 2. 当前结构（按层划分）
- `User/`: 程序入口与中断框架（`main.c`、`gd32f4xx_it.c`）
- `sysFunction/`: 系统初始化与业务命令调度（`Function.c`）
- `HardWare/`: 板级外设驱动（LED/KEY/OLED/RTC/SPI_FLASH/SDCARD/timer/BKP）
- `Protocol/`: 通信协议与串口收发
- `System/`: ADC 等系统服务模块
- `ff_sd/`, `Fatfs/`: 文件系统与 SD 适配
- `HeaderFiles/`: 统一公共头与板级引脚配置
- `CMSIS/`, `Library/`, `Startup/`: 芯片与外设库
- `project/`: Keil 工程与构建输出

## 3. 关键流程
1. `main()` 调用 `System_Init()` 完成硬件初始化。
2. 初始化后进入 `UsrFunction()` 命令循环。
3. 定时器中断驱动采样/显示/记录。

## 4. 板级引脚统一管理
新增 `HeaderFiles/Board_Pins.h`，集中管理板级引脚，驱动侧只引用宏，避免硬编码分散。

当前重点映射（V2.0）：
- 外部 Flash: `SPI0` + `PB3/PB4/PB5` + `PA15(CS)`
- OLED(I2C模拟): `PB8(SCL)` + `PB9(SDA)`

## 5. 本次框架优化点
- 新增统一板级引脚配置：`Board_Pins.h`
- SPI Flash、OLED 驱动改为引用统一引脚宏
- 清理 `key.c` 冗余注释和重复逻辑，修正 `PC2` 初始化端口
- 关闭与 Flash SCK 冲突的 `EXTI3(PB3)` 初始化
- 清理公共头冗余 include，补充标准注释

## 6. 维护建议
- 新增硬件版本时，仅在 `Board_Pins.h` 扩展宏映射
- 业务代码禁止直接写死 GPIO 引脚
- 所有模块头文件保持“职责单一 + 注释标准化”
