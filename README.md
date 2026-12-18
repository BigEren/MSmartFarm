# MSmartFarm · FreeRTOS 智慧农场监测终端

基于 **STM32F103C8T6 + FreeRTOS（CMSIS-RTOS v2）+ 128×64 OLED** 的农场环境监测终端。

系统周期性采集空气温湿度、土壤湿度、降雨量与光照强度，在 OLED 上分页显示实时数据与历史曲线；
按可编辑的安全阈值本地判断越限，越限时蜂鸣器间歇报警，并通过蓝牙串口把 JSON 报警消息推给上位机；
同时根据土壤湿度自动开关水泵。

---

## 功能特性

- **多传感器采集**：AHT20（空气温湿度）+ 3 路 ADC（土壤湿度 / 降雨量 / 光照强度），1 s 周期更新
- **四页面 OLED 界面**：万年历、环境首页、阈值设置、历史曲线
- **阈值报警**：温度、湿度、土壤湿度、光照强度支持上下限；降雨量只判上限
- **自动灌溉**：土壤湿度低于下限自动开泵，高于下限关泵
- **本地声响提示**：蜂鸣器 500 ms 开 / 500 ms 关的间歇报警
- **蓝牙上报**：报警消息以 JSON 字符串经 UART3 + DMA 发送
- **旋钮 + 按键交互**：编码器浏览 / 调值，按键切页与确认
- **RTC 万年历**：LSE 掉电走时，支持年 / 月 / 日 / 时 / 分 / 秒逐项设置
- **开机动画**：图标 + 标题 + 进度条，仅上电执行一次

---

## 硬件平台

| 项目 | 说明 |
| --- | --- |
| 主控 | STM32F103C8T6（LQFP48，64 KB Flash / 20 KB SRAM） |
| 系统时钟 | HSE 8 MHz × PLL9 = **72 MHz** |
| 操作系统 | FreeRTOS，CMSIS-RTOS v2 封装，heap_4，tick 1000 Hz |

### 引脚分配

| 功能 | 接口 / 引脚 | 说明 |
| --- | --- | --- |
| AHT20 温湿度 | I2C1：PB6(SCL) / PB7(SDA) | 7 位地址 0x38，400 kHz |
| OLED SSD1306 | 同一 I2C1 | 8 位地址 0x78，128×64，页地址模式 |
| 土壤湿度 | ADC1_IN0（PA0） | 扫描 + DMA 循环采集 |
| 降雨量 | ADC1_IN8（PB0） | 同上 |
| 光照强度 | ADC1_IN9（PB1） | 同上 |
| 水泵 | PA12 | GPIO 推挽输出，高电平开泵 |
| 蜂鸣器 | PB9（TIM4_CH4 PWM） | 20 kHz PWM（PSC=71, ARR=49），软件定时器控制通断 |
| 按键 KEY1 / KEY2 / KEY3 | PB12 / PB13 / PB15 | 上拉输入，低电平按下；KEY2 暂未使用 |
| 旋转编码器 | PA8 / PA9（TIM1 编码器模式） | 计数值 vs 中值 32767 判断方向 |
| 蓝牙串口模块 | USART3：PB10(TX) / PB11(RX) | 9600 8N1，TX 走 DMA |
| RTC | LSE 32.768 kHz | 日历 + 掉电走时 |

> HAL 的时基被改为 **TIM3**（`stm32f1xx_hal_timebase_tim.c`），因为 SysTick 已交给 FreeRTOS 调度器。

---

## 软件架构

### FreeRTOS 资源

| 类型 | 名称 | 配置 | 职责 |
| --- | --- | --- | --- |
| 任务 | `SensorTask` | Normal / 512 B / 1 s | 传感器采集、历史缓存、自动灌溉、阈值判断、报警入队 |
| 任务 | `InputTask` | High / 512 B / 10 ms | 按键与编码器扫描，页面切换、阈值编辑、时间设置 |
| 任务 | `ScreenTask` | BelowNormal5 / 512 B / 10 ms | 按页面渲染 OLED，双缓冲刷新 |
| 任务 | `BLETask` | Low / 512 B / 事件阻塞 | 取队列消息 → UART3 DMA 发送 → 释放内存 |
| 队列 | `BLEQueue` | 16 × `char*` | SensorTask 投递，BLETask 消费并 `vPortFree` |
| 互斥量 | `i2c1Mutex` | — | 保护 I2C1（AHT20 与 OLED 共用总线） |
| 软件定时器 | `BeepTimer` | 500 ms 周期 | 回调内切换蜂鸣器 PWM 开关，形成间歇鸣叫 |

堆：`heap_4`，`configTOTAL_HEAP_SIZE = 10240` 字节。

### 数据流

```
AHT20 / ADC ──► SensorTask ──► farmState（全局状态） ──► ScreenTask（显示）
                    │
                    ├──► 阈值比较 ──► BeepTimer（蜂鸣器）
                    └──► pvPortMalloc(JSON) ──► BLEQueue ──► BLETask ──► USART3(DMA) ──► 蓝牙
```

### 模块划分

| 目录 | 内容 |
| --- | --- |
| `Core/App/Tasks` | 4 个任务 + 蜂鸣器软件定时器 |
| `Core/App/global` | `farmState`（环境状态 / 阈值 / 历史缓存）、`screen`（页面与编辑状态机） |
| `Core/App` | `kk_rtc`（RTC 读写封装）、`utils`（浮点拆分等工具） |
| `Core/BSP` | `aht20` `oled` `font` `key` `knob` `light` `rain` `soil_moisture` `pump` |
| `Core/Src` `Core/Inc` | CubeMX 生成的 HAL 初始化（ADC/DMA/I2C/RTC/TIM/USART/GPIO/FreeRTOS） |
| `cmake/` | 工具链文件与 `stm32cubemx` 子构建 |

---

## 界面与操作

页面顺序（KEY1 循环切换）：**万年历 → 环境首页 → 阈值设置 → 历史曲线**，上电默认停在万年历页。

| 页面 | 内容 | 操作 |
| --- | --- | --- |
| 万年历 `PAGE_TIME` | 日期、时间（大号字）、星期 | KEY3 进入设置 → 旋钮调值 → KEY3 依次确认年/月/日/时/分/秒 → 最后一项写入 RTC |
| 环境首页 `PAGE_HOME` | 温度 / 湿度 / 光照、土壤 / 降雨 / 水泵状态 | 仅显示 |
| 阈值设置 `PAGE_RANGE` | 上下限数值，选中项带下划线 | KEY3 切换浏览 / 编辑；浏览时旋钮切换条目，编辑时旋钮 ±0.1（温湿度）或 ±1（其余） |
| 历史曲线 `PAGE_HISTORY` | 32 点温度、湿度曲线 + 图例 | 仅显示 |

编辑模式下下划线闪烁（每 10 次刷新翻转一次），浏览模式常亮。

### 默认安全阈值

| 参数 | 默认范围 |
| --- | --- |
| 温度 | 15 ~ 30 ℃ |
| 湿度 | 20 ~ 70 % |
| 土壤湿度 | 20 ~ 80 % |
| 光照强度 | 30 ~ 800 lx |
| 降雨量 | < 80 %（仅上限） |

### 报警消息格式

```json
{"type":"warning", "reason":"temperature_high", "value":35.5}
```

`reason` 取值：`temperature_low/high`、`humidity_low/high`、`rain_gauge_high`、
`soil_moisture_low/high`、`light_intensity_low/high`。
发送缓冲区由 `pvPortMalloc` 申请、`BLETask` 发送完成后 `vPortFree` 释放。

### 传感器换算

- 土壤湿度 / 降雨量：`100 - adc/40`，ADC 先限幅到 4000，结果 0~100 %
- 光照强度：`powf(8.8334 * (4095 - adc) / adc, 1.25)`，结果单位 lx
- 温度 / 湿度：AHT20 原始数据按数据手册公式换算，保留 1 位小数显示

---

## 目录结构

```
MSmartFarm/
├── Core/
│   ├── App/
│   │   ├── Tasks/        SensorTask.c / InputTask.c / ScreenTask.c / BleTask.c / BeepTimer.c
│   │   ├── global/       farmState.c(.h) / screen.c(.h)
│   │   ├── kk_rtc.c(.h)
│   │   └── utils.c(.h)
│   ├── BSP/              aht20 / oled / key / knob / light / rain / soil_moisture / pump
│   ├── Inc/ Src/         CubeMX 生成的 HAL 与 FreeRTOS 初始化
├── Drivers/              CMSIS + STM32F1xx HAL
├── Middlewares/          FreeRTOS（含 CMSIS_RTOS_V2、heap_4）
├── cmake/                gcc-arm-none-eabi.cmake、stm32cubemx/CMakeLists.txt
├── CMakeLists.txt
├── CMakePresets.json
├── MSmartFarm.ioc        CubeMX 工程
├── STM32F103XX_FLASH.ld
└── startup_stm32f103xb.s
```

---

## 构建与烧录

依赖：CMake ≥ 3.22、Ninja、`arm-none-eabi-gcc`（需在 PATH 中）。

```powershell
cd C:\FreeRTOS\MSmartFarm
cmake --preset Debug        # 或 Release
cmake --build --preset Debug
```

- 工具链：`cmake/gcc-arm-none-eabi.cmake`，`-mcpu=cortex-m3`
- Debug 使用 `-Os -g`（原 `-O0 -g3` 会超出 64 KB Flash），链接加 `--gc-sections`
- 产物：`build/Debug/MSmartFarm.elf`（无自动 bin/hex 步骤，可自行转换）

```powershell
arm-none-eabi-objcopy -O binary build\Debug\MSmartFarm.elf MSmartFarm.bin
```

烧录：STM32CubeProgrammer / ST-Link 直接下载 `.elf`，或烧写上面生成的 `.bin`（起始地址 0x08000000）。
`build/`、`cmake-build-debug-stm32/` 为 IDE / 构建临时目录，可安全删除。

---

## 已知限制 / 可继续完善

- 阈值、时间设置只存在 RAM 中，掉电后阈值恢复默认值（可扩展 Flash / EEPROM 保存）
- 蓝牙通道目前仅上行报警，未实现下行指令解析（远程改阈值、远程开泵）
- 水泵为单阈值开关，无回差与最短运行时间保护，临界湿度下可能频繁启停
- 降雨报警上报的 `value` 是阈值而非实测降雨量
- `KEY2` 预留未使用；`pageIndex` 等界面状态为全局变量，无临界区保护
- 光照换算 `(4095 - adc) / adc` 在 ADC 读数接近 0 时会除零，建议加下限保护
- OLED 每 10 ms 刷新一轮，实际帧率受 I2C 400 kHz 带宽限制
- `ScreenTask` 的开机动画约 3.3 s（93 帧 × 35 ms）再停 600 ms，期间不响应输入

---

## 作者

agiao · 2026
