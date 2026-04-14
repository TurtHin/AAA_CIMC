# 架构与模块职责

## 分层原则
- `User` 层：只做系统启动与主循环入口
- `sysFunction` 层：业务编排与命令服务
- `HardWare` 层：外设驱动，不直接耦合业务逻辑
- `Protocol` 层：通信编解码/收发管理
- `Storage`（Flash/SD）层：统一持久化读写接口

## 启动时序
1. `System_Init()`
2. 时钟/串口/ADC/OLED/定时器/SD/Flash/按键初始化
3. 参数恢复与日志目录准备
4. 进入命令循环

## 外部 Flash 设计
- 驱动文件：`HardWare/SPI_FLASH/`
- 硬件接口：`SPI0`
- 引脚映射来自 `Board_Pins.h`
- 业务封装：`float` 参数、`uint32_t` 设备ID、计数字段读写

## KEY 与 Flash 冲突策略（V2.0）
- `PB3` 复用于 Flash SCK，不再配置为 `EXTI3`
- `EXTI_PIN_Init3()` 保留空实现以兼容旧调用路径

## 注释规范（本工程）
- 文件头：版权/文件名/平台/职责
- 函数头：Function/Brief/Notes（关键函数必须）
- 复杂逻辑前可加 1~2 行解释性注释
- 避免“变量赋值型”无效注释
