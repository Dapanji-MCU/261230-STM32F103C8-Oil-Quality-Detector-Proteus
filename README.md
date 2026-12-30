# 基于 STM32F103C8 的食用油品质检测仪（Proteus 8.17 仿真）

![效果图](preview.png)

读取 DS18B20 温度、MQ-135 气体百分比与 RGB 三通道 AD 值，按可设阈值判定食用油品质并给出声光提示，配套 Keil MDK-ARM 源码与 Proteus 仿真工程。

## 1. 运行环境

| 项 | 版本 / 参数 | 依据 |
|---|---|---|
| 仿真 | Proteus 8.17（`PROJECT.XML` 中 `RELEASE="817"`、`FILEVER="847"`） | `1 Proteus/食用油品质.pdsprj` |
| 编译 | Keil μVision V5.37.0.0 / MDK-ARM Plus 5.37.0.0，Armcc V5.06 update 7 (build 960)，AC5（`uAC6=0`） | `Project.uvprojx`；编译日志版本来自原始素材 `Objects/Project.build_log.htm` |
| 器件支持包 | `Keil.STM32F1xx_DFP.2.3.0` | `Project.uvprojx` |
| 主控 | STM32F103C8（Cortex-M3），72 MHz（`SYSCLK_FREQ_72MHz`，仿真 `OSC=72MHZ`） | `Project.uvprojx`、`Start/system_stm32f10x.c`、仿真原理图 |
| 固件输出 | `Project.hex` / `Project.axf`，`CreateHexFile=1` | `Project.uvprojx` |

编译版本未随上传包附带日志文件，如需核对可从原始素材的 `Objects/Project.build_log.htm` 查看；Keil 具体小版本以本机安装为准。

## 2. 快速复现

1. 用 Keil 打开 `2 Code/stm32/Project.uvprojx`。工程保留原目录结构（`.\Start;.\Library;.\User;.\System;.\Hardware`），可直接编译；包内已附最终版 `2 Code/stm32/Objects/Project.hex`。
2. 打开 `1 Proteus/食用油品质.pdsprj`。仿真中 MCU 的 `PROGRAM` 字段原指向 `..\2 code\7-1 AD单通道\Objects\Project.hex`，需手动改为 `..\2 Code\stm32\Objects\Project.hex` 后运行。
3. 上电后若 DS18B20 未就绪，OLED 会循环显示 `DS18B20 Error!`；就绪后进入实时数据页，每 500 ms 刷新一次。
4. 数据页按 `K1` 启动一次检测：继电器吸合搅拌 3 s → 继电器释放静置 3 s → 采样判定 → 自动跳到结果页并点亮对应 LED（变质时蜂鸣器响）。
5. 按 `K2` 切换页面（数据页 ↔ 设置页；结果页按 `K2` 关闭蜂鸣器并回到数据页）。设置页用 `K1` 切换设置项、`K3` 加 1、`K4` 减 1。

## 3. 功能一览

| 功能 | 实现（对应源码） |
|---|---|
| 三页 OLED 显示 | `2 Code/stm32/User/main.c` 中 `PAGE_DATA` / `PAGE_SETTING` / `PAGE_RESULT`，由 `Display_Page()` 渲染 |
| 实时数据 | 温度 `temperature/10`；MQ-135 百分比 `AD(CH0)/4094*100`；RGB 各通道 `AD(CHx)/4094*255` |
| 检测流程 | `Start_Detection()`：继电器搅拌 3 s、静置 3 s 后重新采样判定 |
| 品质分级 | `MQ135 >= Thresh_MQ_Bad` 或 `R >= Thresh_R_Bad` → 变质（红灯 + 蜂鸣器）；`MQ135 >= Thresh_MQ_Warn` → 劣化（黄灯）；其余 → 合格（绿灯） |
| 默认阈值 | `Thresh_MQ_Warn=30`、`Thresh_MQ_Bad=60`、`Thresh_R_Bad=180`，设置页可调（前两项 0~100，颜色项 0~255） |
| 周期刷新 | TIM2 每 10 ms 中断一次，累计 50 次置 `Flag_500ms_Update`，主循环在数据页刷新采集与显示 |

## 4. 硬件与引脚 / 关键参数

以下源码路径均相对 `2 Code/stm32/`。

| 引脚 | 用途 | 说明（对应源码） |
|---|---|---|
| PA0 ~ PA3 | ADC1 IN0 ~ IN3 | `Hardware/AD.c`：`GPIO_Mode_AIN`，`RCC_PCLK2_Div6`，55.5 周期采样，软件触发单次转换；CH0 对应 MQ-135 百分比，CH1/CH2/CH3 对应 R/G/B |
| PA4 | 蜂鸣器 `BEEP` | `Hardware/LED.c`：高电平开、低电平关 |
| PA5 | 绿色 LED | 低电平点亮 |
| PA6 | 红色 LED | 低电平点亮 |
| PA7 | 黄色 LED | 低电平点亮 |
| PA8 | 继电器 `RELAY` | 高电平吸合（搅拌电机） |
| PB0 | DS18B20 数据线 DQ | `Hardware/ds18b20.h`：单总线，宏 `PBout(0)` / `PBin(0)` |
| PB1 | `K2` 切页 | `Hardware/Key.c`：上拉输入，按下为低 |
| PB2 | `K3` 阈值 +1 | 同上 |
| PB3 | `K4` 阈值 -1 | 同上 |
| PB4 | `K1` 开始检测 / 切换设置项 | 同上 |
| PB6 / PB7 | OLED I2C `SCL` / `SDA` | `Hardware/OLED.c`：开漏输出，从机地址 `0x78`，SSD1306 128×64 |

其他参数：TIM2 时基 `Period=100-1`、`Prescaler=7200-1`，即 72 MHz 下 10 ms 中断；`System/Delay.c` 使用 SysTick 实现 us/ms 延时；仿真原理图包含 `STM32F103C8`、`DS18B20`、`OLED12864I2C`、`ACTVRLY`、`L298` + `MOTOR`、`BUZZER`、`LEDA` 与 `POT-HG` 电位器。

## 5. 核心逻辑

- `System_Init()` 先关闭 LED、蜂鸣器与继电器，再初始化 OLED、按键、ADC1、TIM2，并阻塞等待 `DS18B20_Init()` 成功。
- 主循环两条驱动线：`Key_GetNum()` 非阻塞读键处理页面与阈值；`Flag_500ms_Update` 到点时调用 `Update_Sensor_Data()` 与 `Display_Page()`。
- `Start_Detection()` 用 `Delay_ms()` 顺序完成 3 s 搅拌与 3 s 静置，随后重新采集、按三条阈值比较得出 `Oil_Quality`（0 合格 / 1 劣化 / 2 变质），设置声光输出并切至结果页。
- 阈值与页面状态均为全局变量，未写入 Flash 或 EEPROM。

## 6. 目录结构与局限

```
├── 1 Proteus/
│   └── 食用油品质.pdsprj             # Proteus 8.17 仿真工程
├── 2 Code/stm32/
│   ├── Project.uvprojx / .uvoptx     # Keil MDK-ARM 工程与选项
│   ├── Start/                        # 内核与启动文件（工程引用 startup_stm32f10x_md.s）
│   ├── Library/                      # STM32F10x 标准外设库
│   ├── System/                       # SysTick 延时
│   ├── Hardware/                     # AD、Key、LED、OLED、DS18B20、sys
│   ├── User/                         # main.c、中断与配置
│   └── Objects/Project.hex           # 最终版可执行文件，供烧录与仿真
├── .gitignore
├── LICENSE.md
└── README.md
```

局限：

- 仿真工程内 MCU 的 `PROGRAM` 路径仍为原目录的 `..\2 code\7-1 AD单通道\Objects\Project.hex`，未改动原 `.pdsprj`，打开后需手动重指到包内 `2 Code/stm32/Objects/Project.hex`。
- 仿真中没有 MQ-135 与 RGB 传感器模型，四路 AD 由 `POT-HG` 电位器提供模拟电压；阈值为原始 AD 归一化数值比较，未做传感器标定或浓度换算。
- 阈值存于 RAM，复位或掉电后恢复默认 30 / 60 / 180；无数据存储、串口通信或上位机。
- 素材仅含仿真与代码，无原理图、PCB、BOM、接线说明和实物照片，未做实物验证。
- `2 Code/stm32/Start/` 保留了全部 8 个 `startup_stm32f10x_*.s`，当前工程仅引用 `startup_stm32f10x_md.s`。
- 许可：源码采用 MIT，文档与仿真工程禁止转售，详见 `LICENSE.md`。

仓库：[GitHub](https://github.com/Dapanji-MCU/261230-STM32F103C8-Oil-Quality-Detector-Proteus) ｜ [Gitee](https://gitee.com/dapanji-mcu/261230-stm32-f103-c8-oil-quality-detector-proteus)
