# Project Tree (简化视图)

```text
CIMC_DEMO/
├─ User/                 # main 与中断入口
├─ sysFunction/          # 系统初始化与命令分发
├─ HardWare/             # 外设驱动
│  ├─ KEY/
│  ├─ LED/
│  ├─ OLED/
│  ├─ RTC/
│  ├─ SPI_FLASH/
│  ├─ SDCARD/
│  ├─ BKP/
│  └─ timer/
├─ Protocol/             # 串口协议
├─ System/               # ADC 等系统服务
├─ ff_sd/ + Fatfs/       # 存储与文件系统
├─ HeaderFiles/          # 公共头与板级引脚配置
├─ CMSIS/ Library/       # 芯片库
├─ Startup/              # 启动文件
└─ project/              # Keil 工程与构建目录
```

## 构建入口
- 主入口：`User/main.c`
- 核心编排：`sysFunction/Function.c`

## 板级适配入口
- `HeaderFiles/Board_Pins.h`
