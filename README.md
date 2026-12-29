# 51-MCU-Code-Template

这是一个用来存放 **51 单片机（STC89C52 / AT89S52 等 8051 内核）** 代码模板的仓库。

所有模板都遵循同一个目标：**把"能跑就行"的代码，拆成"换个工程就能直接套用"的模块**。

**每个模块的详细文档都放在各自目录的 `README.md` 里**（实现解析、移植指南、扩展路线、资源占用、使用边界）。本文件只做三件事：**模块索引**——仓库里有什么、各占什么资源，一张总表说清，避免新工程里撞车；**快速上手**——想干什么、去查哪一节；**写法约定**——贯穿所有模块的分层与命名规则，贡献新模块时照此对齐。

> **平台说明（真实单片机 vs 仿真）**：仓库有两套互不混用的平台——
> - **真实单片机平台**：**STC15F2K60S2**（CT107D 实板），代码直接 `#include <STC15F2K60S2.H>`。目前包括 **PCF8591**（P2.0/P2.1 软件 I²C）和 **DS18B20**（P1.4 单总线）两个模块；两者同属该平台，**互不冲突**（引脚不重叠、都不占定时器/中断）。
> - **仿真平台**：**STC89C52 / AT89S52**（Proteus 等仿真），代码使用 `<REGX51.H>` / `<REGX52.H>` / `Board.h`。仓库其余 **18 个模块**（Delay、Timer0 ×3、Timer1 ×3、KEY ×3、LED ×2、Music、ADC0808、PWM、UART、Counter、MatrixKey）都属于这个平台。
>
> **两套平台的代码/引脚/定时器不在同一运行环境，跨平台不比较资源与冲突**；只有把代码从一个平台迁移到另一个平台时，才需按各模块 README 的移植步骤改头文件 / 引脚宏 / 延时。

---

## 模块索引

| 模块 | 目录 | 对外接口 | 占用引脚 | 占用片上资源 | 依赖 | 详细文档 | 配套文章 |
|------|------|----------|----------|--------------|------|----------|----------|
| **Delay** | `Delay模块_Timer1节拍驱动_差值毫秒延时/` | `void DelayMs(unsigned int ms)` | **无** | Timer1 + ET1/EA + 约 5B RAM（节拍源） | `Timer1.h`（原生配套 **Timer1·1ms** 模块：`Timer1_Init` / `Timer1_GetTick`，只认这两个接口）；**UART 占 Timer1 做波特率时不可用** | [README](./Delay模块_Timer1节拍驱动_差值毫秒延时/README.md) | [CSDN：差值法毫秒延时](https://blog.csdn.net/2503_93333717/article/details/170548684) |
| **Timer0·10ms** | `Timer0模块_11.0592MHz_10ms节拍/` | `unsigned char Timer0_TakeTicks(void)`（配 `Timer0_Init`） | **无** | **Timer0**（方式 1，中断号 1 / 向量 0x0B）+ ET0/EA + 约 2B RAM + 约 0.2KB ROM | 无（仅 `REGX51.H`）；**与 Timer0·1ms、Timer0·2ms、Music、PWM 的 Timer0 互斥** | [README](./Timer0模块_11.0592MHz_10ms节拍/README.md) | [CSDN：Timer0 10ms节拍](https://blog.csdn.net/2503_93333717/article/details/172444760) |
| **Timer0·1ms** | `Timer0模块_12MHz_1ms节拍/` | `unsigned int Timer0_TakeTick(void)`（配 `Timer0_Init`） | **无** | **Timer0**（方式 1，中断号 1 / 向量 0x0B）+ ET0/EA + 约 2B RAM + 约 0.2KB ROM；ISR 1000 次/秒 | 无（仅 `REGX51.H`）；**与 Timer0·10ms、Timer0·2ms、Music、PWM 的 Timer0 互斥**；也是 `Counter_Scan(elapsed_ms)` 的原生毫秒时基 | [README](./Timer0模块_12MHz_1ms节拍/README.md) | [CSDN：Timer0 1ms节拍](https://blog.csdn.net/2503_93333717/article/details/172510839) |
| **Timer0·2ms** | `Timer0模块_12MHz_2ms节拍/` | `unsigned int Timer0_TakeTick(void)`（配 `Timer0_Init`；**返回 2ms 节拍数**） | **无** | **Timer0**（方式 1，中断号 1 / 向量 0x0B）+ ET0/EA + 约 2B RAM + 约 0.2KB ROM；ISR 约 500 次/秒（补方式位后） | 无（仅 `REGX51.H`）；**与 Timer0·10ms、Timer0·1ms、Music、PWM 的 Timer0 互斥**；⚠ **源码 `Timer0_Init()` 漏 `TMOD \|= 0x01;`（实际落在方式 0），移植前必须补**；**与 1ms 版同名 `Timer0_TakeTick()`，但单位是 2ms 节拍数** | [README](./Timer0模块_12MHz_2ms节拍/README.md) | [CSDN：Timer0 2ms节拍](https://blog.csdn.net/2503_93333717/article/details/172801396) |
| **Timer1·1ms** | `Timer1模块_12MHz_1ms节拍/` | `unsigned int Timer1_GetTick(void)`（配 `Timer1_Init`；返回**累计毫秒、不清零**） | **无** | **Timer1**（方式 1，中断号 3 / 向量 0x1B）+ ET1（**EA 由 main 开**）+ 约 2B RAM + 约 0.2KB ROM；ISR 1000 次/秒 | 无（仅 `REGX51.H`）；**与 Timer1·50ms、Timer1·50µs 模块互斥**（同外设 / 同中断号 3；三者同名 `Timer1.c/.h`、`Timer1_Init()`、同 ISR；与 50µs 合并方案见 ADC README 步骤 1）；与 Timer0 节拍 / Music / PWM / KEY / LED 不冲突（**UART 波特率也占 Timer1，互斥**）；⚠ **`Timer1_Init()` 只开 ET1，main 必须补 `EA = 1`** | [README](./Timer1模块_12MHz_1ms节拍/README.md) | [CSDN：Timer1 1ms节拍](https://blog.csdn.net/2503_93333717/article/details/172846584) |
| **Timer1·50ms** | `Timer1模块_12MHz_50ms节拍/` | `unsigned int Timer1_TakeTick(void)`（配 `Timer1_Init` / `Timer1_Reload`；返回**取走清零的 50ms 节拍数**） | **无** | **Timer1**（方式 1，中断号 3 / 向量 0x1B）+ ET1/EA（**`Timer1_Init()` 内开 EA**）+ 约 2B RAM + 约 0.2KB ROM；ISR 20 次/秒 | 无（仅 `REGX51.H`）；**与 Timer1·1ms、Timer1·50µs 模块互斥**（同中断号 3、同 ISR 名；三者同名 `Timer1.c/.h` / `Timer1_Init()`，本版 Init 会开 EA 并清节拍）；与 Timer0 节拍 / Music / PWM / KEY / LED 不冲突（**UART 波特率也占 Timer1，互斥**）；⚠ **不能配 DelayMs（要 1ms 累计）** | [README](./Timer1模块_12MHz_50ms节拍/README.md) | [CSDN：Timer1 50ms节拍](https://blog.csdn.net/2503_93333717/article/details/172944498) |
| **Timer1·50µs** | `Timer1模块_12MHz_50us节拍_10kHzADC时钟/` | `Timer1_Init` / `unsigned char Timer1_GetTicks(void)`（8 位 50µs 自由计数）/ `void Timer1_DelayTicks(unsigned char ticks)` / `unsigned char Timer1_Take50ms(void)`（50ms 事件） | **无专用 I/O**；ISR 翻转 `Board.h` 的 `ADC_CLK`（默认 **P2.4**，接 ADC0808 的 CLK） | **Timer1**（方式 2，8 位自动重装，中断号 3 / 向量 0x1B）+ ET1（**EA 由 main 开**）+ `PT1 = 0` 低优先级 + `using 2`（寄存器组 2，8B RAM）+ 约 5B 静态 RAM + 约 0.25KB ROM；ISR 20kHz（约占 CPU 三到四成） | `Board.h`（`FOSC_HZ` / `ADC_CLK`，仓库中位于 ADC 目录）；`Timer1.h`；**与 Timer1·1ms、Timer1·50ms 模块互斥**（同 Timer1 / 中断号 3 / 同名 `Timer1.c/.h`、`Timer1_Init()`、同 ISR）；与 Timer0 节拍 / Music / PWM / KEY / LED 不冲突（`PT1 = 0`，PWM 可抢占；**UART 波特率也占 Timer1，互斥**）；⚠ **`Timer1_GetTicks()`（复数）≠ 1ms 版的 `Timer1_GetTick()`（单数）** | [README](./Timer1模块_12MHz_50us节拍_10kHzADC时钟/README.md) | [CSDN：Timer1 50us节拍](https://blog.csdn.net/2503_93333717/article/details/173006364) |
| **KEY·4键电平** | `KEY模块_P1.4~P1.7_按下为低/` | `unsigned char Key(void)` | **P1.4 ~ P1.7**（DIP40 第 5~8 脚） | 无定时器 / 无中断 / 约 1B RAM | 无（仅 `REGX51.H`） | [README](./KEY模块_P1.4~P1.7_按下为低/README.md) | [CSDN：独立按键扫描](https://blog.csdn.net/2503_93333717/article/details/170598453) |
| **KEY·单键** | `KEY模块_P1.0_单键定时消抖事件/` | `unsigned char KEY_Scan(void)`（配 `KEY_Init`） | **P1.0**（DIP40 第 1 脚） | 无定时器 / 无中断 / **2B RAM 状态** + 约 100B ROM；需 **10ms 调用节拍** | 无（仅 `REGX51.H`），但**必须每 10ms 调一次**（原生 **Timer0 10ms** 中断） | [README](./KEY模块_P1.0_单键定时消抖事件/README.md) | [CSDN：单键定时消抖事件](https://blog.csdn.net/2503_93333717/article/details/172003765) |
| **KEY·4键事件** | `KEY模块_P3.2~P3.5_4键定时消抖事件/` | `unsigned char Key_GetDown(void)`（另配 `Key_Scan(elapsed_ms)` / `Key_GetLong` / `Key_GetUp`） | **P3.2~P3.5**（DIP40 第 12~15 脚） | 无定时器 / 无中断 / **约 27B RAM** + 约 1KB ROM；需 **每轮主循环 + `elapsed_ms`** | 无代码依赖；需调用者提供毫秒增量（原生 `Timer0_TakeTicks() × 10`）；其 **`KEY.h` 的 `KEY1/KEY2/KEY_DEBOUNCE_MS` 被计数模块 Counter 复用**（K1/K2 兼作 INT0/INT1 计数） | [README](./KEY模块_P3.2~P3.5_4键定时消抖事件/README.md) | [CSDN：四键定时消抖事件](https://blog.csdn.net/2503_93333717/article/details/172126551) |
| **LED·16灯** | `LED模块_P0P2_低电平点亮/` | `void LED_SetPattern(unsigned char pat)` | **P0.0~P0.7 + P2.0~P2.7**（DIP40 第 32~39、21~28 脚） | 无定时器 / 无中断 / 约 12B ROM 图案表 | 无（仅 `REGX51.H`） | [README](./LED模块_P0P2_低电平点亮/README.md) | [CSDN：LED图案查表驱动](https://blog.csdn.net/2503_93333717/article/details/170602400) |
| **LED·2灯** | `LED模块_P0.0P0.3_位掩码低电平点亮/` | `void LED_SetMask(unsigned char mask)`（配 `LED_Init`） | **P0.0 + P0.3**（DIP40 第 39、36 脚） | 无定时器 / 无中断 / 约 1B RAM + 约 100B ROM | 无（仅 `REGX51.H`） | [README](./LED模块_P0.0P0.3_位掩码低电平点亮/README.md) | [CSDN：两位LED位掩码](https://blog.csdn.net/2503_93333717/article/details/172126895) |
| **Music** | `Music模块_P3.7扬声器_12MHz方波发声/` | `void Music_Note(unsigned char n)`（配 `Music_Init` / `Music_PlaySong`） | **P3.7**（DIP40 第 17 脚） | **Timer0**（模式 1）+ ET0/EA + 约 4B RAM + 约 100B ROM 表 | `Delay.h`（仅整曲播放需要） | [README](./Music模块_P3.7扬声器_12MHz方波发声/README.md) | [CSDN：定时器中断方波发声](https://blog.csdn.net/2503_93333717/article/details/170719104) |
| **ADC0808** | `ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/` | `unsigned int ADC0808_Read(void)`（配 `ADC0808_Init`） | **P1.0~P1.7**（DIP40 第 1~8 脚，数据总线）+ **P2.4~P2.7**（第 25~28 脚：CLK/START/EOC/OE） | **Timer1**（50µs 节拍，ISR 兼做 10kHz ADC 时钟）+ 约 2B RAM + 约 0.3KB ROM | `Timer1.h`（`Timer1_GetTicks` / `Timer1_DelayTicks`，ISR 翻转 `ADC_CLK`；**原生配套 Timer1·50µs 模块**，`Timer1·1ms` / `Timer1·50ms` 模块不能替代）；自带 `Board.h`（与 Timer1·50µs 模块共用）；**UART 波特率同样占 Timer1，互斥**；**P1 整口与 KEY·4键电平 / KEY·单键 / 矩阵键盘 MatrixKey 硬冲突** | [README](./ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md) | [CSDN：ADC0808并口采样](https://blog.csdn.net/2503_93333717/article/details/171948557) |
| **PWM** | `PWM模块_P3.0_500Hz_1us分辨率/` | `void PWM_SetPulseUs(unsigned int pulse_us)`（配 `PWM_Init`） | **P3.0**（DIP40 第 10 脚，复用 RXD / 下载脚；0~5V 逻辑信号，可直接送示波器） | **Timer0**（方式 1，中断号 1）+ ET0/EA + **PT0 高优先级** + 约 4B RAM + 约 0.3KB ROM | `Board.h`（`PWM_OUT`；本仓库放在 ADC 目录）+ 自带 `Timer0.c/.h`；**P3.0 与 UART RXD 冲突（同场需改 `PWM_OUT`）** | [README](./PWM模块_P3.0_500Hz_1us分辨率/README.md) | [CSDN：500Hz软件PWM](https://blog.csdn.net/2503_93333717/article/details/172426083) |
| **UART** | `UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发/` | `void UART_SendByte(unsigned char dat)`（另配 `UART_Init` / `UART_RxReady` / `UART_GetByte`） | **P3.0 = RXD（第 10 脚）+ P3.1 = TXD（第 11 脚）**，硬件 UART 固定不可重映射；与下载共用；**P3.0 与 PWM 冲突** | **UART**（方式 1，中断号 4 / 向量 0x23）+ **Timer1**（方式 2 波特率发生器，`TR1 = 1`，**无 ET1 中断**）+ ES/EA（**`UART_Init()` 内开 EA**）+ **3B RAM** + 约 0.15~0.2KB ROM；9600bps@11.0592MHz（**12MHz 不可用**） | 无（仅 `REGX51.H`）；**与 Timer1·1ms / 50ms / 50µs 模块、Delay、ADC0808 互斥**（Timer1 被波特率发生器占用）；**P3.0 与 PWM 冲突**（改 `PWM_OUT` 可解）；与 Timer0 节拍 / Music / KEY / LED 可同场；⚠ **接收单字节缓冲、发送阻塞约 1ms/字节** | [README](./UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发/README.md) | [CSDN：UART 9600bps 中断收发](https://blog.csdn.net/2503_93333717/article/details/173012637) |
| **Counter** | `计数模块_INT0INT1_下降沿计数_999饱和/` | `void Counter_Scan(unsigned int elapsed_ms)`（另配 `Counter_Init` / `Counter_Clear` / `Counter_Get`） | **P3.2（INT0，K1）+ P3.3（INT1，K2）**（DIP40 第 12、13 脚，低电平按下→下降沿；与 KEY·4键事件共用 K1/K2） | **INT0**（中断号 0 / 向量 0x03）+ **INT1**（中断号 2 / 向量 0x13）+ EX0/EX1（**`Counter_Init()` 不开 EA，main 必须 `EA = 1`**）+ **不占定时器** + 约 12B RAM（`SEG_DIGITS = 3`：`bcd[2][3]` 6B + `armed[2]` 2B + `high_ms[2]` 4B）+ 约 0.2KB ROM | `KEY.h`（**必须 KEY·4键事件版**：`KEY1=P3.2` / `KEY2=P3.3` / `KEY_DEBOUNCE_MS=10`）；`Seg.h`（`SEG_DIGITS`，**不在本仓库**，自备 3 位→999 饱和）；`Counter_Scan()` 需毫秒增量（原生配 Timer0·1ms `Timer0_TakeTick()`）；与 KEY·4键事件共用 P3.2~P3.5（K3/K4 清零由应用层 `Key_GetDown()` 映射）；与其它模块无引脚 / 定时器冲突 | [README](./计数模块_INT0INT1_下降沿计数_999饱和/README.md) | [CSDN：INT0/INT1 下降沿计数](https://blog.csdn.net/2503_93333717/article/details/173185151) |
| **MatrixKey** | `矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖/` | `unsigned char MatrixKeyState(void)` | **P1 整口 8 脚**：**P1.0~P1.3 = 列线 COL1~COL4（输入）** + **P1.4~P1.7 = 行线 ROW1~ROW4（逐行输出低）**（DIP40 第 1~8 脚） | **不占定时器 / 不占中断**（只读 `Timer1_GetTick()` + `TIMER_TICK_MS`，Timer1 归 Timer1·1ms 模块）+ 约 4B 静态 RAM + 4B `code` 行掩码表 + 约 0.3KB ROM；需每轮主循环轮询 | `Timer1.h`（**必须 Timer1·1ms 版**：`Timer1_GetTick()` + `TIMER_TICK_MS = 1`；**`Timer1_Init()` 只开 ET1、main 必须 `EA = 1`**）；Timer1·50ms / 50µs 版 `Timer1.h` 缺这两个符号会编译失败；**UART 波特率占 Timer1 时互斥**；**P1 整口 ↔ ADC0808（P1 数据总线）、KEY·4键电平（P1.4~P1.7）、KEY·单键（P1.0）硬冲突** | [README](./矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖/README.md) | [CSDN：4×4 矩阵键盘 10ms 定时消抖](https://blog.csdn.net/2503_93333717/article/details/173230415) |
| **PCF8591** | `ADC模块_PCF8591_P2.0SCL_P2.1SDA_I2C_8位采样/` | `unsigned char PCF8591_Adc(unsigned char select)`（另配 `PCF8591_GetError`；底层 `I2C.h` 另暴露 6 个软件 I²C 函数） | **P2.0 = SCL + P2.1 = SDA**（STC15F2K60S2 / CT107D 板约定；STC89C52 DIP40 第 21、22 脚，STC15 封装以手册为准） | **不占定时器 / 不占中断**（纯软件 `_nop_()` I²C，阻塞、无超时、无时钟延展）+ 约 **1B 静态 RAM**（`PCF8591_Error`）+ 约 0.3~0.5KB ROM | **`<STC15F2K60S2.H>`** + `<intrins.h>` + 同目录 `I2C.h` / `PCF8591.h`（**不是 `<REGX51.H>` 体系、无 `Board.h`**；引脚宏 `I2C_SCL`/`I2C_SDA` 在 `I2C.h` 默认 `P20`/`P21`）；A2~A0=000 → 写 `PCF8591_ADDR_WRITE`(0x90) / 读 `PCF8591_ADDR_READ`(0x91)（宏在 `PCF8591.h`）；**NACK 时 `PCF8591_Adc()` 返回 0，必须查 `PCF8591_GetError()`**；**真实单片机平台（STC15F2K60S2 / CT107D 实板）模块**，与同平台 DS18B20（P1.4）互不冲突、可同场；与 REGX51.H 仿真平台模块不在同一环境，不列跨平台冲突 | [README](./ADC模块_PCF8591_P2.0SCL_P2.1SDA_I2C_8位采样/README.md) | [CSDN：PCF8591 软件 I²C 采样](https://blog.csdn.net/2503_93333717/article/details/173255143) |
| **DS18B20** | `DS18B20模块_CT107D_P1.4_单总线测温/` | `float DS18B20_Read(void)`（另配 `DS18B20_Convert`；底层 `OneWire.h` 另暴露 5 个单总线函数） | **P1.4 = DQ（单总线，1 个 I/O）**（`OneWire.h` 的 `ONEWIRE_DQ` = `P14`；STC89C52 DIP40 第 5 脚，STC15 封装以手册为准；DQ 需 4.7k~10k 上拉） | **不占定时器 / 不占中断**（5 个 `@11.0592MHz` STC15 软件延时；`Convert()`/`Read()` 阻塞约数 ms；**750ms 转换等待由应用层负责**）+ **0B 静态 RAM** + 约 0.5~1KB+ ROM（含 C51 浮点库）；`Read()` 返回 `float` °C（0.0625°C/LSB，-55~+125°C） | **`<STC15F2K60S2.H>`** + `"intrins.h"` + 同目录 `OneWire.h`（`ONEWIRE_DQ` 宏）/ `DS18B20.h`（命令宏 0xCC/0x44/0xBE）（**不是 `<REGX51.H>` 体系、无 `Board.h`**）；**`Convert()` 不等转换，必须应用层等 ≥750ms 再 `Read()`**；**无应答/CRC 检查**（无传感器常见 -0.0625°C，未转换默认 85.0°C）；**750ms 转换等待由应用层负责**（实板工程自己的定时器/软件延时）；**真实单片机平台（STC15F2K60S2 / CT107D 实板）模块**，与同平台 PCF8591（P2.0/P2.1）互不冲突、可同场；与 REGX51.H 仿真平台模块不在同一环境，不列跨平台冲突 | [README](./DS18B20模块_CT107D_P1.4_单总线测温/README.md) | [CSDN：DS18B20 单总线测温](https://blog.csdn.net/2503_93333717/article/details/173256349) |

二十个模块目录（KEY 有三个、LED 有两个、Timer0 节拍有三个互斥变体、Timer1 节拍有三个互斥变体、UART 一个、计数一个、矩阵键盘一个、PCF8591 一个、DS18B20 一个）**可以独立使用，也可以组合使用**：4 键电平版 KEY 返回当前键号，消抖靠 Delay（见 [KEY README](./KEY模块_P1.4~P1.7_按下为低/README.md) 的「扩展路线 · 加消抖」）；单键事件版 KEY 每 10ms 调一次 `KEY_Scan()`，按住只报一次（见 [KEY 单键 README](./KEY模块_P1.0_单键定时消抖事件/README.md)）；**4 键事件版 KEY** 每轮主循环调一次 `Key_Scan(elapsed_ms)`，每个键独立产生**按下 / 长按 / 释放**三种事件，消抖按毫秒累积、不依赖固定周期（见 [KEY 4键事件 README](./KEY模块_P3.2~P3.5_4键定时消抖事件/README.md)）。三个 KEY 版本**共用 `KEY.c/.h` 文件名与 `__KEY_H__` 保护宏，同一工程只能选一个**。LED 的两个版本也互斥：**16 灯图案版整口占 P0/P2**，适合画面；**2 灯位掩码版只占 P0.0/P0.3**、不碰 P2，适合状态指示（见 [LED 2灯 README](./LED模块_P0.0P0.3_位掩码低电平点亮/README.md)）。**PWM** 输出 500Hz、1µs（0.05%）分辨率的 **0~5V 逻辑方波**，可直接送示波器观察，占 **Timer0 + P3.0**（见 [PWM README](./PWM模块_P3.0_500Hz_1us分辨率/README.md)）。**Timer0 节拍**有三个互斥变体：**10ms 版**（11.0592MHz，`Timer0_TakeTicks()` 返回 10ms 节拍数，配单键 KEY）、**1ms 版**（12MHz，`Timer0_TakeTick()` 直接返回毫秒，配 4 键事件 KEY）与 **2ms 版**（12MHz，同名 `Timer0_TakeTick()` 但返回 2ms 节拍数，毫秒要 ×2；源码漏 `TMOD |= 0x01`，移植前必补）；三者都与 Music/PWM 争 Timer0（见 [Timer0·10ms README](./Timer0模块_11.0592MHz_10ms节拍/README.md)、[Timer0·1ms README](./Timer0模块_12MHz_1ms节拍/README.md)、[Timer0·2ms README](./Timer0模块_12MHz_2ms节拍/README.md)）。**Timer1 节拍**有三个互斥模块：**Timer1·1ms**（12MHz，`Timer1_Init()` + `Timer1_GetTick()` 累计毫秒、不清零，原生配套 Delay（见 [Timer1·1ms README](./Timer1模块_12MHz_1ms节拍/README.md)））；**Timer1·50ms**（12MHz，`Timer1_TakeTick()` 取走清零的 50ms 节拍数 + `Timer1_Reload()` 对齐，`Timer1_Init()` 内会开 EA，秒表 / 粗节拍时基（见 [Timer1·50ms README](./Timer1模块_12MHz_50ms节拍/README.md)））；**Timer1·50µs**（方式 2、50µs 中断，ISR 翻转 `ADC_CLK` 供 10kHz 时钟 + `Timer1_GetTicks()` / `Timer1_DelayTicks()` / `Timer1_Take50ms()`，只开 ET1、依赖 `Board.h`——ADC0808 的原生 Timer1 层（见 [Timer1·50µs README](./Timer1模块_12MHz_50us节拍_10kHzADC时钟/README.md)））。三者同名 `Timer1.c/.h` / `Timer1_Init()` / 同 `Timer1_Routine` 中断 3，**只能选一个**（要 ADC 与 1ms/50ms 共存，就在 50µs ISR 里加软件分频合并；见下文「关于 Timer1」）。**UART**（9600bps@11.0592MHz，硬件 P3.0/P3.1，Timer1 方式 2 做波特率发生器但**不设 ET1**，`UART_Init()` 内开 ES+EA，接收单字节缓冲、发送阻塞约 1ms/字节——见 [UART README](./UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发/README.md)）把冲突推进到 **Timer1 外设、P3.0/P3.1 与下载 / PWM**：它与 Timer1 三个节拍模块、Delay、ADC0808 互斥，P3.0 与 PWM 冲突，12MHz 下 9600 不可用。**Counter**（`计数模块_INT0INT1_下降沿计数_999饱和`：K1/K2 接 P3.2/INT0、P3.3/INT1 下降沿计数，ISR 计一次即锁定、`Counter_Scan(elapsed_ms)` 释放稳定 `KEY_DEBOUNCE_MS` 后复臂，BCD 逐位进位 999 饱和，`Counter_Get()` 关中断取两组快照——见 [Counter README](./计数模块_INT0INT1_下降沿计数_999饱和/README.md)）依赖 **KEY·4键事件版的 `KEY.h`**（`KEY1/KEY2/KEY_DEBOUNCE_MS`）和**自备 `Seg.h`**（`SEG_DIGITS`，不在本仓库）；**`Counter_Init()` 不开 EA（main 必须 `EA = 1`）**；`Counter_Scan` 的毫秒增量原生配 Timer0·1ms；不占定时器，与 KEY·4键事件共用 P3.2/P3.3（K3/K4 清零由应用层映射）。**MatrixKey**（`矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖`：P1 整口 8 脚——P1.0~P1.3 列线读回、P1.4~P1.7 行线经 `RowPlan` 逐行拉低，`MatrixKeyState()` 非阻塞扫描 + 节拍戳 10ms 判稳，返回确认**电平键号** `0`=无键 / `1~16` = K0~KF（标签 = 键号 − 1），多键取编号最小者——见 [MatrixKey README](./矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖/README.md)）硬依赖 **Timer1·1ms 版的 `Timer1.h`**（`Timer1_GetTick()` + `TIMER_TICK_MS = 1`，main 必须 `EA = 1`）；**P1 整口与 ADC0808（数据总线）、KEY·4键电平（P1.4~P1.7）、KEY·单键（P1.0）正面冲突**（`MatrixKey.c/.h` 与 `KEY.c/.h` 不同名，编译不报错但引脚打架）；与 KEY·4键事件、Counter、LED、Music、PWM 无引脚 / 定时器冲突；与 Timer1·50ms / 50µs / UART 在 Timer1 上互斥。**PCF8591**（`ADC模块_PCF8591_P2.0SCL_P2.1SDA_I2C_8位采样`：软件 I²C —— P2.0 = SCL、P2.1 = SDA，`PCF8591_Adc(select)` 读 8 位 ADC 值 0~255，通道 `select & PCF8591_CTRL_MASK`（=0x03），板载宏 `PCF8591_CH_LIGHT = 1` 光敏 / `PCF8591_CH_RB2 = 3` 电位器 Rb2；内部"写控制 → 空读丢弃旧值 → 再读新值"，见 [PCF8591 README](./ADC模块_PCF8591_P2.0SCL_P2.1SDA_I2C_8位采样/README.md)）是仓库**第一个 I²C 器件驱动 + 第一个 STC15F2K60S2 专用模块**（`<STC15F2K60S2.H>` + `<intrins.h>`；`I2C.h` 收引脚宏 `I2C_SCL`/`I2C_SDA` 默认 `P20`/`P21`，`PCF8591.h` 收地址/掩码宏 `PCF8591_ADDR_WRITE`/`PCF8591_ADDR_READ`/`PCF8591_CTRL_MASK`；无 `Board.h`；换经典 `<REGX51.H>` 要改头文件、把 `I2C_SCL`/`I2C_SDA` 宏值改成 `P2_0`/`P2_1` 并按 12T 重算 `I2C_DELAY_TIME`）；**不占定时器、不占中断**、只占 P2.0/P2.1；**`PCF8591_Adc()` 在 NACK 时返回 0，必须用 `PCF8591_GetError()` 区分有效 0 与出错**；它属于**真实单片机平台（STC15F2K60S2 / CT107D 实板）**，与 REGX51.H 的仿真平台模块不在同一环境，不列跨平台冲突。**DS18B20**（`DS18B20模块_CT107D_P1.4_单总线测温`：单总线 DQ 接 P1.4（`OneWire.h` 的 `ONEWIRE_DQ` = `P14`），`OneWire.c/.h` 5 个 `@11.0592MHz` STC15 软件延时 + 复位/读写位/读写字节，`DS18B20.c/.h` 用命令宏 0xCC/0x44/0xBE：`DS18B20_Convert()` 发 0xCC+0x44 立即返回，应用层等 ≥750ms（默认 12 位）后 `DS18B20_Read()` 发 0xCC+0xBE 读 LSB/MSB，返回 `float` °C（0.0625°C/LSB，-55~+125°C）——见 [DS18B20 README](./DS18B20模块_CT107D_P1.4_单总线测温/README.md)）同属**真实单片机平台（STC15F2K60S2 / CT107D 实板）**（`<STC15F2K60S2.H>` + `"intrins.h"`，无 `Board.h`）；**不占定时器/中断**，只占 P1.4；注意 **`Read()` 不转换不等 750ms、不检查应答/CRC**（无传感器常读 -0.0625°C、未转换默认 85.0°C），**换晶振/换 12T 芯片必须重新标定 5 个软件延时**；**与同平台 PCF8591（P2.0/P2.1）互不冲突、可同场**；与仿真平台模块不在同一环境，不列跨平台冲突。KEY 选图案、LED 出画面是三模块联动的最小示范，KEY 当琴键、Music 发声是"输入→音效"的两模块最小组——两个示范都见下文「模块组合」。但要先记住一点：**ADC0808 是第一个与既有模块产生硬冲突的模块**（P1 整口 ↔ 4 键电平版的 P1.4~P1.7 与单键版的 P1.0、P2.4~P2.7 ↔ 16 灯 LED 版、Timer1 ↔ 三个互斥模块（Timer1·1ms / Timer1·50ms / Timer1·50µs）三选一 + UART 波特率，且 ADC 时钟只能来自 Timer1·50µs 或等价 50µs ISR）；**4 键事件版在 P3.2~P3.5、2 灯 LED 版在 P0.0/P0.3，都不占 P1/P2，是各自版本里最适合全组合的**。PWM 和 Timer0 节拍则把冲突推进到 **Timer0 和下载脚**：Timer0 现在有五个实现——10ms 节拍、1ms 节拍、2ms 节拍、Music、PWM（Music 与 PWM 不同时使用，三个节拍变体也不同时使用）；P3.0 又是 RXD，UART 也固定用 P3.0(RXD)/P3.1(TXD)，与 PWM 抢 P3.0（P3.1 无其它模块占用）。多模块同场前先做让位，冲突清单与让位方案见「硬件资源速记」。细节另见 [LED README](./LED模块_P0P2_低电平点亮/README.md)、[Music README](./Music模块_P3.7扬声器_12MHz方波发声/README.md) 的「扩展路线 · 与按键联动」与 [ADC README](./ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md) 的「扩展路线 · 与 KEY / Music 组合」。

> **关于 Timer1**：仓库现在有**三个互斥的 Timer1 节拍模块**（都同名 `Timer1.c/.h`、同 `Timer1_Init(void)`、同 `Timer1_Routine` 中断号 3 / 向量 0x1B，同一工程只能有一个 Timer1 ISR），再加上占 Timer1 外设的 **UART 波特率发生器**，Timer1 这个硬件只能有一个主人：
> - **Timer1·1ms**（`Timer1模块_12MHz_1ms节拍/`）：`Timer1_GetTick()` **累计毫秒、不清零**（16 位），**`Timer1_Init()` 只开 ET1、EA 由 main 开**——Delay 的差值法节拍源（纯 Delay 工程直接把它和 `Delay.c/.h` 一起加入即可），也可给 KEY 供毫秒差值；**矩阵键盘 MatrixKey 也硬依赖它的 `Timer1.h`（`Timer1_GetTick()` + `TIMER_TICK_MS`）**，与 Delay 共用同一份 Timer1·1ms；
> - **Timer1·50ms**（`Timer1模块_12MHz_50ms节拍/`）：`Timer1_TakeTick()` **取走清零的 50ms 节拍数** + `Timer1_Reload()` 对齐清零，**`Timer1_Init()` 会开 ET1 + EA**——秒表 / 粗节拍时基（1s = 20 tick），**不能配 `DelayMs()`**；
> - **Timer1·50µs**（`Timer1模块_12MHz_50us节拍_10kHzADC时钟/`）：**方式 2（8 位自动重装）、50µs 中断**，ISR **每 50µs 翻转 `ADC_CLK`（默认 P2.4，10kHz）**，提供 `Timer1_GetTicks()`（**复数：8 位 50µs 自由计数，12.8ms 回绕**）/ `Timer1_DelayTicks(n)` / `Timer1_Take50ms()`（50ms 事件，8 位计数差值、会合并）；**只开 ET1、EA 由 main 开**；依赖 `Board.h` 的 `FOSC_HZ` / `ADC_CLK`——**它就是 ADC0808 一直要求"自备"的原生 50µs ISR 层**；
> - **UART 的波特率发生器（不是节拍模块）**：[UART 模块](./UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发/README.md) 把 Timer1 设为方式 2、`TH1 = TL1 = 0xFD`、`TR1 = 1`（**不开 ET1、没有 Timer1 中断**）给硬件 UART 供 9600bps（11.0592MHz）。Timer1 外设因此被它独占：**UART 与上面三个节拍模块、Delay、ADC0808、矩阵键盘 MatrixKey 都互斥**（配置互相覆盖；若节拍模块 ET1 开着，307.2kHz 的溢出率会拖死 CPU）。要 UART 与 ADC / Delay 同场，只能把波特率发生器改到 Timer2（见 UART README 步骤 4）。
> ⚠ **`Timer1_GetTick()`（1ms 版，16 位累计毫秒）与 `Timer1_GetTicks()`（50µs 版，8 位 50µs 自由计数）只差一个字母**；三个节拍模块的接口、EA 行为、依赖各不相同（50ms 版 Init 连 EA 一起开；50µs 版还要 `Board.h`），换模块必须同时换接口 / 换算 / EA 约定。
> ⚠ **`TIMER_TICK_MS` 宏重名**：Timer1·1ms 的 `Timer1.h` 与三个 Timer0 节拍模块的 `Timer0.h` 都定义 `TIMER_TICK_MS`（1ms 版都为 1；Timer0·2ms 为 2、Timer0·10ms 为 10）——同一 `.c` 同时包含 `Timer1.h` 与 Timer0·2ms/10ms 的 `Timer0.h` 会宏重定义（值不同，顺序覆盖）；`MatrixKey.c` 只包含 `Timer1.h` 自身不受影响，但 `main.c` 同场用两套节拍时别依赖 `TIMER_TICK_MS` 表示"当前系统节拍"（详见 [MatrixKey README](./矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖/README.md) 边界 12）。
> 要同时用 ADC0808 与 1ms 或 50ms 时基，就在 50µs ISR 里再加 ÷20 的 1ms 计数（50ms 已有 ÷1000），合并成一个 ISR，见 [ADC README](./ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md)「移植指南」步骤 1 与 [Timer1·50µs README](./Timer1模块_12MHz_50us节拍_10kHzADC时钟/README.md) 扩展路线 6.1。寄存器级配置见三个节拍模块 README、[UART README](./UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发/README.md) 与 [Delay README → 寄存器速查](./Delay模块_Timer1节拍驱动_差值毫秒延时/README.md)。
>
> **关于寄存器头文件**：`KEY.c`、`LED.c`、`Music.c`、`UART.c`、`Counter.c`、`MatrixKey.c` 与 Timer0 节拍、Timer1·1ms / Timer1·50ms 模块用 `<REGX51.H>`（MatrixKey.c 还包含 `Timer1.h`）；Timer1·50µs 模块与 ADC 一样通过 `Board.h` 间接包含 `<REGX51.H>`；Delay 示例用 `<REGX52.H>`。二者都能编译通过
> （`REGX52.H` = `REGX51.H` + Timer2 寄存器），但同一工程内建议**统一成一个**，避免混用带来的困惑。
> 从 ADC 模块起，PWM、Timer1·50µs 等模块通过板级配置头 **`Board.h`**
> （内部包含 `<REGX51.H>`，并集中定义晶振频率与全部引脚宏）间接包含寄存器头—— 推荐后续模块沿用这个做法。PWM 模块沿用了 `Board.h`（`PWM_OUT`），Timer1·50µs 模块通过 `Board.h` 取 `FOSC_HZ` / `ADC_CLK`；**但 `Counter.c`（直接 `<REGX51.H>` + `KEY.h`/`Seg.h`）、`MatrixKey.c`（直接 `<REGX51.H>` + `Timer1.h`，P1 引脚硬编码在 `RowPlan`/`COL_MASK`）是例外，没有走 `Board.h`**。
> **真实单片机平台的头文件（与仿真平台分开）**：`I2C.c` / `PCF8591.c` / `OneWire.c` / `DS18B20.c` 面向**真实单片机 STC15F2K60S2（CT107D 实板）**，直接 `#include <STC15F2K60S2.H>`（`I2C.c` 另含 `<intrins.h>`，`OneWire.c` 含 `"intrins.h"`），位名用 `P20`/`P21`/`P14`（**不是** `<REGX51.H>` 的 `P2_0`/`P2_1`/`P1_4`），也没有走 `Board.h`；两个模块都把硬件绑定点收成宏（`I2C.h` 的 `I2C_SCL`/`I2C_SDA` 默认 `P20`/`P21`、`PCF8591.h` 的地址/控制掩码宏、`OneWire.h` 的 `ONEWIRE_DQ` 默认 `P14` = P1.4、`DS18B20.h` 的命令宏）。**这两套平台（STC15 实板 vs REGX51 仿真）不要混在同一工程/环境里**，因此不比较跨平台冲突；只有做**跨平台迁移**时才按各自 README（[PCF8591 README](./ADC模块_PCF8591_P2.0SCL_P2.1SDA_I2C_8位采样/README.md) / [DS18B20 README](./DS18B20模块_CT107D_P1.4_单总线测温/README.md)）步骤 1 / 6 换头文件、改引脚宏值（`P2_0`/`P2_1` 或 `P1_4`）并按 12T 重算延时。
>
> **关于 Timer0**：Timer0 现在有**五个实现**：`Timer0·10ms`（11.0592MHz 节拍）、`Timer0·1ms`（12MHz 节拍）、`Timer0·2ms`（12MHz 节拍）、Music 发声（音乐 ISR）、PWM（500Hz 边沿 ISR，自带 `Timer0.c/.h`）。五者**同中断向量 / 同 ISR 名 / 同名文件**，只能编译一个。但 **Music 和 PWM 不会同时使用，三个节拍变体也不会同时使用**，所以实际只需二选一：
> - 用 Timer0 节拍（10ms / 1ms / 2ms 三选一）→ 当前项目不放 Music/PWM（或把其中一个迁到 Timer2；Timer2 只有一个）；
> - 用 Music 或 PWM → Timer0 归它，节拍改由 Timer1 提供：Timer1 空闲时可用 **Timer1·1ms** 模块（`Timer1_GetTick()` 累计毫秒，配 KEY 需取差值；Timer1·50ms 秒表、Timer1·50µs ADC 时钟模块都不提供 `Timer1_GetTick()`，不能替代毫秒时基）；Timer1 归 ADC 时用 **Timer1·50µs** 模块，或在它的 50µs ISR 里再加 ÷20 的 1ms 计数（1ms ÷20 / 2ms ÷40 / 10ms ÷200）。**若 Timer1 被 UART 波特率占用**，Timer1·1ms / 50µs 都不可用，KEY 毫秒时基只能靠 Timer0 节拍模块（或把 UART 波特率改到 Timer2）。
> 另外，三个节拍模块与 PWM 都自带 `Timer0.c/.h`（三个节拍的 `Timer0_Init` 同名同签名，PWM 的带 period 参数），同工程只能留一份或重命名。
> ⚠ **1ms 版与 2ms 版共用 `Timer0_TakeTick()` 函数名，但 1ms 版返回毫秒、2ms 版返回 2ms 节拍数**——换模块必须同时换换算。**2ms 版的 `Timer0_Init()` 源码只写了 `TMOD &= 0xF0;`、漏了 `TMOD |= 0x01;`**，实际落在方式 0（13 位，约 240µs 溢出），移植前必须先补这一行（见 [Timer0·2ms README](./Timer0模块_12MHz_2ms节拍/README.md) 步骤 1）。
> 本仓库当前只剩 **Timer2** 一个空位；PWM 还额外占用 **P3.0**（RXD / 下载脚，见下）。
>
> **关于 P0 口**：16 灯 LED 版整口占 P0；2 灯版只占 **P0.0 / P0.3**，不碰 P0 其他脚。P0 是开漏输出、**没有内部上拉**，接 LED 时建议外接 4.7k~10k 上拉排阻，否则"写 1 熄灭"的电平不确定 —— 详见 [LED 16灯 README](./LED模块_P0P2_低电平点亮/README.md) 与 [LED 2灯 README](./LED模块_P0.0P0.3_位掩码低电平点亮/README.md)。
>
> **关于两个 LED 版本**：`LED模块_P0P2_低电平点亮` 是 **16 灯图案查表版**（整口 P0/P2，`LED_SetPattern`）；
> `LED模块_P0.0P0.3_位掩码低电平点亮` 是 **2 灯位掩码版**（P0.0/P0.3，`LED_SetMask`，bit0→P0.0、bit1→P0.3）。
> 两者共用 `LED.c/.h` 与 `__LED_H__`，同一工程只能选一个；即使重命名，P0.0/P0.3 也重叠，不能同时驱动同一组灯。选型：画面 → 16 灯；状态指示 → 2 灯。
>
> **关于 P3.7**：Music 模块占用了 P3.7（DIP40 第 17 脚）。该脚复用外部总线的 **WR** 信号，
> 常规最小系统无碍；工程里要用外部 RAM / 总线扩展时请先让位（见 [Music README](./Music模块_P3.7扬声器_12MHz方波发声/README.md)）。
>
> **关于 P3.0**：PWM 输出在 **P3.0**（DIP40 第 10 脚），该脚就是串口 **RXD / 下载脚**。PWM 持续翻转可能干扰 STC 冷启动下载 ——
> 下载前先停 PWM（不调 `PWM_Init`），或把 `Board.h` 的 `PWM_OUT` 改到空闲脚。P3.0 输出的是 **0~5V 逻辑信号**，
> 直接接示波器探头即可观察（探头地夹接板子 GND）；若要驱动 LED / 电机，必须另加三极管 / MOS 驱动级（见 [PWM README](./PWM模块_P3.0_500Hz_1us分辨率/README.md)）。
>
> 另外 **UART 模块固定使用 P3.0(RXD) / P3.1(TXD)**（与下载共用同一对脚，USB-TTL 的 TXD/RXD 交叉接 + 共地）：用 UART 时 PWM 不能再占 P3.0（把 `Board.h` 的 `PWM_OUT` 改到空闲脚）；下载时也不要让外接对端同时驱动 P3.0。
>
> **关于 P1 口**：ADC0808 把 **P1 整口**当 8 位数据总线（OUT1~OUT8 → P1.7~P1.0），与 KEY 的 P1.4~P1.7（4 键电平版）、P1.0（单键版）、**MatrixKey 矩阵键盘（P1 整口：P1.0~P1.3 列线、P1.4~P1.7 行线）都正面冲突**；4 键事件版在 P3.2~P3.5，**不冲突**。以上是仿真平台（REGX51.H）内部的 P1 分配；真实单片机平台的 DS18B20 虽也用 P1.4，但那是 STC15F2K60S2/CT107D 实板环境，不与仿真平台模块对比。
> P1 有内部上拉，做输入可直接读（`ADC0808_Init()` 里的 `P1 = 0xFF` 就是"写 1 当输入"的准双向口惯例）；
> 若把数据口换到 P0，则必须外接 4.7k~10k 上拉排阻。
>
> **关于 ADC0808**：时钟由 Timer1 ISR 翻转 P2.4 产生（10kHz），一次转换约 6.4ms，单次 `ADC0808_Read()` 约 150 次/秒。
> 等待 EOC 的超时**靠 Timer1 节拍计时** —— Timer1 没跑起来时超时会失效（变成死等），
> 且 `0xFFFF` 是"超时"哨兵、不是有效数据，详见 [ADC README](./ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md)。
>
> **关于 PCF8591**：`ADC模块_PCF8591_P2.0SCL_P2.1SDA_I2C_8位采样` 是 **I²C 接口的 8 位 ADC**（PCF8591，4 路单端，0~255），用**软件 I²C** 驱动：**P2.0 = SCL、P2.1 = SDA**（`I2C.h` 的引脚宏 `I2C_SCL`/`I2C_SDA` 默认 `P20`/`P21`，`I2C.c` 全部用宏名、改两行即可换脚；无 `Board.h`），**不占定时器、不占中断**，全靠 `_nop_()` 延时（`I2C_DELAY_TIME = 10`，源码注释称 SCL ≤ PCF8591 的 100kHz；实际随主频/编译变化，换主频要重算）。`PCF8591_Adc(select)` 读通道 0~3（`select & PCF8591_CTRL_MASK`，`PCF8591_CTRL_MASK = 0x03`，越界静默截断；CT107D 板宏 `PCF8591_CH_LIGHT = 1` 光敏、`PCF8591_CH_RB2 = 3` 电位器 Rb2）：**写 `PCF8591_ADDR_WRITE`(0x90) + 控制字节 → 读 `PCF8591_ADDR_READ`(0x91) 空读一次丢弃旧值 → 再读 0x91 拿新结果**（PCF8591 读周期首字节是上次转换的旧值，空读不能省）；A2~A0 接地（`PCF8591_ADDR_WRITE` = 0x90 / `PCF8591_ADDR_READ` = 0x91，宏在 `PCF8591.h`）。**NACK 时 `PCF8591_Adc()` 返回 0，与有效值 0 无法区分——每次读完必须查 `PCF8591_GetError()`（0=最近一次正常，1=无应答）**；无重试、无超时、无总线恢复，阻塞式，只在主循环调用。**头文件是 `<STC15F2K60S2.H>`（真实单片机 STC15 / CT107D 实板，1T 内核）**，不是仿真平台的 `<REGX51.H>`/`<REGX52.H>`；跨平台迁移到经典 51 要改头文件、把 `I2C.h` 的 `I2C_SCL`/`I2C_SDA` 宏值从 `P20`/`P21` 改为 `P2_0`/`P2_1` 并按 12T 重算延时。本模块属**真实单片机平台**，与同平台 DS18B20（P1.4，不冲突、可同场）；与 REGX51.H 仿真平台模块不在同一环境，**不列跨平台冲突**。详见 [PCF8591 README](./ADC模块_PCF8591_P2.0SCL_P2.1SDA_I2C_8位采样/README.md)。
>
> **关于 DS18B20**：`DS18B20模块_CT107D_P1.4_单总线测温` 是 **1-Wire 单总线数字温度传感器**（DS18B20），**DQ 接 P1.4**（`OneWire.h` 的 `ONEWIRE_DQ` 宏 = `P14`，换脚只改这一行宏）；`OneWire.c/.h` 是通用单总线软件时序（复位/写位/读位/写字节/读字节，5 个 `@11.0592MHz` STC15 软件延时），`DS18B20.c/.h` 用命令宏 `0xCC`（Skip ROM，单传感器）/ `0x44`（Convert T）/ `0xBE`（Read Scratchpad）：`DS18B20_Convert()` 发 0xCC+0x44 **立即返回**，`DS18B20_Read()` 发 0xCC+0xBE 读前 2 字节并返回 `temp/16.0`（`float` °C，0.0625°C/LSB，-55~+125°C）。三个前提：① **先 Convert，等 ≥750ms（默认 12 位）再 Read**（Read 不转换不等，不等读到旧值/上电默认 85.0°C；等待由应用层在实板工程里用定时器/软件延时/状态机实现，不用仿真平台的 Delay/Timer 模块）；② **无应答/CRC 检查**（`OneWire_Init()` 返回 0=有应答/1=无应答但被 DS18B20.c 忽略；无传感器常读到全 1 → -0.0625°C），应用层要做范围判断，只支持单个传感器（Skip ROM）；③ **头文件是 `<STC15F2K60S2.H>` + `"intrins.h"`（STC15F2K60S2 / CT107D，1T），5 个延时只标定 @11.0592MHz**——换晶振要重标，换 12T 的 STC89C52 还要换头文件、把 `ONEWIRE_DQ` 改为 `P1_4` 并按 12T 重算延时，否则 1-Wire 时隙直接失效。**不占定时器/中断**，只占 P1.4（需 4.7k~10k 上拉）；本模块属**真实单片机平台（STC15F2K60S2 / CT107D 实板）**，与同平台 PCF8591（P2.0/P2.1）互不冲突、可同场；与 REGX51.H 仿真平台模块不在同一环境，**不列跨平台冲突**；`DS18B20_Read()` 返回 `float` 会引入 C51 浮点库（ROM 约 0.5~1KB+）。详见 [DS18B20 README](./DS18B20模块_CT107D_P1.4_单总线测温/README.md)。
>
> **关于 UART**：`UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发` 是硬件 UART 方式 1、**9600bps @ 11.0592MHz**（`SMOD = 0`、`TH1 = 0xFD` 整除；**12MHz 下 9600 实际 10417bps，偏 +8.5%，不可用**）。它占 **P3.0(RXD) / P3.1(TXD)**（与下载同一对脚、硬件固定不可改脚）和 **Timer1 方式 2 波特率发生器**（`TR1 = 1`，**不开 ET1、无 Timer1 中断**，但与 Timer1 三个节拍模块 / Delay / ADC0808 互斥）；`UART_Init()` 直接开 **ES + EA**，接收只有 **1 字节缓冲**（约 1.04ms/字节须取走，否则被新字节覆盖且无溢出标志），`UART_SendByte()` 阻塞约 1ms/字节（不要在中断 / `EA=0` / `ES=0` 时调用），`UART_GetByte()` 结尾无条件 `ES = 1`。P3.0 与 PWM 默认输出冲突（用 UART 时把 `Board.h` 的 `PWM_OUT` 改到空闲脚）。详见 [UART README](./UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发/README.md)。
>
> **关于计数模块**：`计数模块_INT0INT1_下降沿计数_999饱和` 用 **INT0(P3.2/K1) + INT1(P3.3/K2)** 下降沿计数、**BCD 逐位进位 + 满 999 饱和**（不回绕），`Counter_Scan(elapsed_ms)` 每轮主循环调一次做"释放稳定 `KEY_DEBOUNCE_MS` 才复臂"的定时消抖，`Counter_Get()` 保存/恢复 EA 取两组原子快照。三个前提：① **`Counter_Init()` 不开总中断**（只配 `IT0/IT1`、开 `EX0/EX1`），main 必须自己 `EA = 1`（或由 Timer0 节拍模块的 `Timer0_Init()` 顺带开）；② 依赖 **`KEY.h` 必须是 KEY·4键事件版的**（`KEY1 = P3.2`、`KEY2 = P3.3`、`KEY_DEBOUNCE_MS = 10`；另两个 KEY 变体的 `KEY.h` 没有这些宏，会编译失败），还要自备 **`Seg.h`** 定义 `SEG_DIGITS = 3`（**不在本仓库**，3 位对应 999 饱和）；③ `Counter_Scan()` 要**毫秒增量**（原生配 `Timer0·1ms` 的 `Timer0_TakeTick()`；2ms 版 ×2、10ms 版 ×10；若同一轮还要喂 `Key_Scan()`，**只取一次 `Timer0_TakeTick()` 存变量**再分别传）。不占定时器中断；与 KEY·4键事件共用 P3.2~P3.5（K1/K2 兼作计数输入，K3/K4 的"新按下"由应用层 `Key_GetDown()` 映射到 `Counter_Clear()`）；与其它模块无引脚 / 定时器冲突。详见 [Counter README](./计数模块_INT0INT1_下降沿计数_999饱和/README.md)。
>
> **关于矩阵键盘模块**：`矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖` 用 **P1 整口 8 脚**接 4×4 键盘（**P1.0~P1.3 列线 COL1~COL4 输入、P1.4~P1.7 行线 ROW1~ROW4 逐行输出低**），`MatrixKeyState()` 每轮主循环调一次：行码表 `RowPlan[4]`（0xEF/0xDF/0xBF/0x7F）逐行拉低 → 读回低 4 位 → 键号 `r*4+c+1`（**1~16 对应 K0~KF，标签 = 键号 − 1**；多键同按取编号最小者）；**不调用 DelayMs**，用 **Timer1·1ms 的 `Timer1_GetTick()` 节拍戳 + `TIMER_TICK_MS`** 做 **10ms 非阻塞判稳**（`DEBOUNCE_TICKS = DEBOUNCE_MS / TIMER_TICK_MS`，`DEBOUNCE_MS` 在 `MatrixKey.c` 内），抖动期保持上一个确认值；**返回的是确认电平值（按住持续返回同一键号），不是事件**，新按下/松开/长按由应用层比较或计时。三个前提：① **先 `Timer1_Init()` 且 main 必须 `EA = 1`**（Timer1·1ms 的 Init 只开 ET1，**`MatrixKey.h` 注释没写 `EA = 1`**；EA=0 时 tick 不走，永远返回 0）；② `Timer1.h` **必须是 Timer1·1ms 版**（`Timer1_GetTick()` + `TIMER_TICK_MS` 只有它有；Timer1·50ms / 50µs 版头文件缺这两个符号会编译失败，三版同名互斥）；③ **P1 整口独占**：与 ADC0808（P1 数据总线）、KEY·4键电平（P1.4~P1.7）、KEY·单键（P1.0）正面冲突（`MatrixKey.c/.h` 与 `KEY.c/.h` 不同名，编译不报错但引脚打架）；与 KEY·4键事件、Counter、LED、Music、PWM 可同场；⚠ `TIMER_TICK_MS` 与 Timer0 三个节拍模块 `Timer0.h` 的宏重名（1ms 同为 1，2ms/10ms 为 2/10），同一 `.c` 同时包含 `Timer1.h` 与 Timer0·2ms/10ms 的 `Timer0.h` 会重定义。详见 [MatrixKey README](./矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖/README.md)。
>
> **关于三个 KEY 版本**：`KEY模块_P1.4~P1.7_按下为低` 是**电平扫描**（返回当前键号 1~4，按住持续返回）；
> `KEY模块_P1.0_单键定时消抖事件` 是**单键事件**（按下确认后返回一次 1，按住不重复）；
> `KEY模块_P3.2~P3.5_4键定时消抖事件` 是**4 键三事件**（每键 Down/Long/Up，长按 1000ms）。三者共用 `KEY.c/.h` 与 `__KEY_H__` 保护宏，
> 不能同时加入一个工程；要共存必须先重命名文件与保护宏。选型：电平 → 4 键电平版；单键触发 → 单键版；长按/释放/多键事件 → 4 键事件版。
>
> **关于毫秒时基**：两个事件版 KEY 都需要时间，但契约不同 —— 单键版要求**每 10ms 调一次** `KEY_Scan()`；4 键事件版要求 `Key_Scan(elapsed_ms)`，单位是**毫秒**；计数模块 `Counter_Scan(elapsed_ms)` 也要同一个毫秒增量（`Key_Scan()` 与 `Counter_Scan()` 共用一次取出的值）；矩阵键盘 `MatrixKeyState()` 不走 `elapsed_ms`，直接读 Timer1·1ms 的累计节拍戳 `Timer1_GetTick()`（配合 `TIMER_TICK_MS`）做 10ms 判稳，**只能用 Timer1·1ms 版 `Timer1.h`，同样要求 main 里 `EA = 1`**。仓库有三个 Timer0 节拍变体 + Timer1·1ms 模块（另有 Timer1·50ms 秒表、Timer1·50µs ADC 时钟模块，都不提供毫秒累计接口，不能当毫秒时基；**UART 波特率占用 Timer1 时 Timer1·1ms 也不可用**），按晶振 / 精度 / 定时器空闲情况选：
> - **12MHz 1ms 版（Timer0）**：`Timer0_TakeTick()` 直接返回毫秒 —— 4 键事件版 `Key_Scan(Timer0_TakeTick())`（正是源码注释的原生写法）；单键版每 10 个 tick 调一次 `KEY_Scan()`；
> - **12MHz 2ms 版（Timer0）**：同名 `Timer0_TakeTick()` 但返回 **2ms 节拍数**，毫秒 = 返回值 × 2 —— 4 键事件版 `Key_Scan(Timer0_TakeTick() * 2U)`；单键版每 5 个 tick 调一次 `KEY_Scan()`；源码漏方式位，先补 `TMOD |= 0x01`；
> - **11.0592MHz 10ms 版（Timer0）**：`Timer0_TakeTicks()` 返回 10ms 节拍数 —— 单键版每个 tick 调一次 `KEY_Scan()`；4 键事件版 `Key_Scan((unsigned int)Timer0_TakeTicks() * 10U)` 或每个 tick 调 `Key_Scan(10)`；**不要直接传 `Timer0_TakeTicks()`**（慢 10 倍）。
> - **Timer1·1ms（Timer1 空闲，或 Timer0 被 Music/PWM 占用时）**：`Timer1_GetTick()` 返回**累计毫秒且不清零** —— 4 键事件版要传**差值**：`now = Timer1_GetTick(); Key_Scan((unsigned int)(now - last)); last = now;`（**不要直接传 `Timer1_GetTick()`**，那是绝对时间不是增量）；单键版按累计差值每满 10ms 调一次 `KEY_Scan()`；**矩阵键盘 MatrixKey 也直接消费 `Timer1_GetTick()` 的节拍戳（+ `TIMER_TICK_MS`）判 10ms 稳**，与它们共用同一个 Timer1·1ms 即可；`Timer1_Init()` 只开 ET1，main 必须 `EA = 1`；与 ADC0808 的 Timer1 50µs ISR 互斥（也别拿同为 Timer1 的 50ms / 50µs 模块——都没有 `Timer1_GetTick()`：50ms 是取走式秒表，50µs 是 8 位 50µs 自由计数）；UART 波特率也占 Timer1，同样不可用。
> 三个 Timer0 节拍变体与 Music/PWM 互斥；若 Timer0 被 Music 或 PWM 占用：没有 ADC 时直接用 Timer1·1ms；接了 ADC 时从它的 50µs tick 分频（1ms ÷20 / 2ms ÷40 / 10ms ÷200，合并 ISR 同时可提供 `Timer1_GetTick()`）；**UART 占用 Timer1 时，Timer1 两条路都不可用**——只能靠 Timer0 节拍，或把 UART 波特率改到 Timer2。Music 的 Timer0 静音时会停表，不能兼任系统时基。
> 单键版调用周期不是 10ms、或 4 键事件版调用周期过大时，消抖时间 / 分辨率都会变（见各自 README 步骤 3/4）。

---

## 目录结构

```text
51-MCU-Code-Template/
├── README.md                         # 本文件：仓库索引与写法约定
├── Delay模块_Timer1节拍驱动_差值毫秒延时/
│   ├── README.md                     # Delay 模块详细文档
│   ├── Delay.h                       # 对外接口：只暴露一个函数
│   └── Delay.c                       # 实现：依赖 Timer1 节拍，不含任何硬件寄存器操作
├── Timer0模块_11.0592MHz_10ms节拍/
│   ├── README.md                     # Timer0 10ms 节拍模块详细文档
│   ├── Timer0.h                      # 对外接口：初始化 + 取走新增 10ms 节拍数
│   └── Timer0.c                      # 实现：方式1 10ms 中断，只重装 + tick++
├── Timer0模块_12MHz_1ms节拍/
│   ├── README.md                     # Timer0 1ms 节拍模块详细文档
│   ├── Timer0.h                      # 对外接口：初始化 + 取走本轮毫秒数
│   └── Timer0.c                      # 实现：方式1 1ms 中断，16 位计数取走清零
├── Timer0模块_12MHz_2ms节拍/
│   ├── README.md                     # Timer0 2ms 节拍模块详细文档
│   ├── Timer0.h                      # 对外接口：初始化 + 取走本轮 2ms 节拍数
│   └── Timer0.c                      # 实现：方式1 2ms 中断（源码漏 TMOD 方式位，移植前必补），16 位计数取走清零
├── Timer1模块_12MHz_1ms节拍/
│   ├── README.md                     # Timer1 1ms 节拍模块详细文档
│   ├── Timer1.h                      # 对外接口：初始化（只开 ET1，EA 由 main 开）+ 读取累计毫秒
│   └── Timer1.c                      # 实现：方式1 1ms 中断，累计计数不清零，关 EA 读快照后恢复
├── Timer1模块_12MHz_50ms节拍/
│   ├── README.md                     # Timer1 50ms 节拍模块详细文档
│   ├── Timer1.h                      # 对外接口：初始化（开 EA）+ Reload 对齐 + 取走 50ms 节拍数
│   └── Timer1.c                      # 实现：方式1 50ms 中断，取走清零，Reload 清节拍并重启时基
├── Timer1模块_12MHz_50us节拍_10kHzADC时钟/
│   ├── README.md                     # Timer1 50µs 节拍 / 10kHz ADC 时钟模块详细文档
│   ├── Timer1.h                      # 对外接口：初始化（只开 ET1）+ GetTicks / DelayTicks / Take50ms
│   └── Timer1.c                      # 实现：方式2 50µs 中断，翻转 ADC_CLK + 50µs 自由计数 + 1000 分频 50ms 事件
├── KEY模块_P1.4~P1.7_按下为低/
│   ├── README.md                     # 4 键扫描版详细文档
│   ├── KEY.h                         # 对外接口：只暴露一个函数
│   └── KEY.c                         # 实现：直接读 P1.4~P1.7，硬件绑定收敛在 4 行 #define
├── KEY模块_P1.0_单键定时消抖事件/
│   ├── README.md                     # 单键事件版详细文档
│   ├── KEY.h                         # 对外接口：初始化 + 每 10ms 扫描一次
│   └── KEY.c                         # 实现：20ms 定时确认 + pressed 锁存，按住只报一次
├── KEY模块_P3.2~P3.5_4键定时消抖事件/
│   ├── README.md                     # 4 键事件版详细文档
│   ├── KEY.h                         # 对外接口：4 键引脚/时间常数 + 扫描 + 三种事件读取
│   └── KEY.c                         # 实现：elapsed_ms 累积消抖 + 每键 Down/Long/Up 事件位图
├── LED模块_P0P2_低电平点亮/
│   ├── README.md                     # 16 灯图案版详细文档
│   ├── LED.h                         # 对外接口：一个图案枚举 + 一个显示函数
│   └── LED.c                         # 实现：两张 code 图案表 + 两行整口赋值，新增图案只改数据
├── LED模块_P0.0P0.3_位掩码低电平点亮/
│   ├── README.md                     # 2 灯位掩码版详细文档
│   ├── LED.h                         # 对外接口：两个掩码宏 + 初始化 + 掩码刷新
│   └── LED.c                         # 实现：两个 sbit 逐位写，只动 P0.0/P0.3
├── Music模块_P3.7扬声器_12MHz方波发声/
│   ├── README.md                     # Music 模块详细文档
│   ├── Music.h                       # 对外接口：初始化 + 发音阶 + 播内置乐曲
│   └── Music.c                       # 实现：Timer0 中断半周期翻转 P3.7，音准/乐谱各一张 code 表
├── ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/
│   ├── README.md                     # ADC0808 模块详细文档
│   ├── Board.h                       # 板级配置：晶振 + 全部引脚宏（工程唯一的硬件定义处）
│   ├── ADC0808.h                     # 对外接口：初始化 + 读一次转换（0xFFFF = 超时）
│   └── ADC0808.c                     # 实现：整口读 P1，P2.4~P2.7 走六步时序，双重超时保护
├── ADC模块_PCF8591_P2.0SCL_P2.1SDA_I2C_8位采样/
│   ├── README.md                     # PCF8591 / 软件 I²C 模块详细文档
│   ├── I2C.h                         # 通用软件 I²C 接口 + 引脚宏 I2C_SCL/I2C_SDA（默认 P20/P21）
│   ├── I2C.c                         # 实现：I2C_SCL/I2C_SDA 位时序，I2C_DELAY_TIME=10 次 _nop_()，STC15 头文件
│   ├── PCF8591.h                     # 对外接口：PCF8591_GetError() + PCF8591_Adc(select)；地址/控制掩码/通道宏
│   └── PCF8591.c                     # 实现：PCF8591_ADDR_WRITE/READ 地址 + 写控制/空读丢弃/再读新值 + NACK 错误标志
├── DS18B20模块_CT107D_P1.4_单总线测温/
│   ├── README.md                     # DS18B20 / 单总线模块详细文档
│   ├── OneWire.h                     # 通用单总线接口 + 引脚宏 ONEWIRE_DQ（默认 P14 = P1.4）
│   ├── OneWire.c                     # 实现：5 个 11.0592MHz 软件延时 + 复位/写位/读位/写字节/读字节（STC15 头文件）
│   ├── DS18B20.h                     # 对外接口：DS18B20_Convert() + DS18B20_Read()；命令宏 0xCC/0x44/0xBE
│   └── DS18B20.c                     # 实现：Skip ROM + Convert T / Read Scratchpad，读 LSB/MSB 换算 float 温度
├── PWM模块_P3.0_500Hz_1us分辨率/
│   ├── README.md                     # PWM 模块详细文档
│   ├── PWM.h                         # 对外接口：初始化 + 设置脉宽（µs）
│   ├── PWM.c                         # 实现：Timer0 边沿中断，重装下一段时间并翻转 P3.0
│   ├── Timer0.h                      # 硬件层：Timer0 方式1 初始化（不碰 EA）
│   └── Timer0.c                      # 实现：TMOD/PT0/TH0/TL0/ET0，周期由 PWM 传入
├── UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发/
│   ├── README.md                     # UART 模块详细文档
│   ├── UART.h                        # 对外接口：初始化 + 发送字节 + 接收就绪/取字节
│   └── UART.c                        # 实现：方式1 9600bps，Timer1 方式2 波特率，ES 中断收发（单字节缓冲）
├── 计数模块_INT0INT1_下降沿计数_999饱和/
│   ├── README.md                     # 计数模块详细文档
│   ├── Counter.h                     # 对外接口：Init / Clear / Scan / Get（依赖 KEY.h、Seg.h）
│   └── Counter.c                     # 实现：INT0/INT1 下降沿计数 + 定时复臂消抖 + BCD 999 饱和 + 原子快照
└── 矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖/
    ├── README.md                     # 矩阵键盘模块详细文档
    ├── MatrixKey.h                   # 对外接口：MatrixKeyState()（返回确认键号 0 / 1~16 ↔ K0~KF；依赖 Timer1.h）
    └── MatrixKey.c                   # 实现：P1 整口 4×4 行列扫描（RowPlan 行掩码）+ Timer1 节拍戳 10ms 非阻塞消抖
```

命名规则：`功能模块_所用外设/引脚_核心算法/特性`，一眼即可看出模块的**依赖**与**实现方式**。

---

## 快速上手（TL;DR）

| 我想做什么 | 去看哪里 |
|-----------|---------|
| 把 Delay 搬进新工程 | [Delay README → 移植指南](./Delay模块_Timer1节拍驱动_差值毫秒延时/README.md) |
| 把 Timer0 10ms 节拍搬进新工程 | [Timer0·10ms README → 移植指南](./Timer0模块_11.0592MHz_10ms节拍/README.md) |
| Timer0 10ms 换晶振（11.0592M ↔ 12M） | Timer0·10ms README「移植指南」步骤 2 |
| 改 Timer0 10ms 节拍周期 | Timer0·10ms README「移植指南」步骤 3 |
| 用 Timer0 10ms 驱动单键 KEY | Timer0·10ms README「怎么用」4.2 |
| 用 Timer0 10ms 驱动 4 键事件 KEY（×10） | Timer0·10ms README「怎么用」4.3 |
| 把 Timer0 1ms 节拍搬进新工程 | [Timer0·1ms README → 移植指南](./Timer0模块_12MHz_1ms节拍/README.md) |
| Timer0 1ms 换晶振（12M ↔ 11.0592M） | Timer0·1ms README「移植指南」步骤 2 |
| 改 Timer0 1ms 节拍周期 | Timer0·1ms README「移植指南」步骤 3 |
| 用 Timer0 1ms 驱动 4 键事件 KEY（直接传 ms） | Timer0·1ms README「怎么用」4.2 |
| 用 Timer0 1ms 驱动单键 KEY（÷10） | Timer0·1ms README「怎么用」4.3 |
| 把 Timer0 2ms 节拍搬进新工程（⚠ 先补 `TMOD \|= 0x01`） | [Timer0·2ms README → 移植指南](./Timer0模块_12MHz_2ms节拍/README.md) |
| Timer0 2ms 补 `TMOD \|= 0x01` 方式位 | Timer0·2ms README「移植指南」步骤 1 |
| Timer0 2ms 换晶振（12M ↔ 11.0592M） | Timer0·2ms README「移植指南」步骤 2 |
| 改 Timer0 2ms 节拍周期 | Timer0·2ms README「移植指南」步骤 3 |
| 用 Timer0 2ms 驱动 4 键事件 KEY（×2 换毫秒） | Timer0·2ms README「怎么用」4.2 |
| 用 Timer0 2ms 驱动单键 KEY（÷5） | Timer0·2ms README「怎么用」4.3 |
| 三个 Timer0 节拍模块怎么选 | Timer0·2ms README「三个 Timer0 节拍变体怎么选」 |
| Timer0 1ms / 2ms 同名 `Timer0_TakeTick()` 单位不同 | 上文「关于 Timer0」/「关于毫秒时基」 |
| Timer0 和 Music / PWM 冲突 | 上文「关于 Timer0」 |
| 把 Timer1 1ms 节拍搬进新工程（⚠ main 里补 `EA = 1`） | [Timer1·1ms README → 移植指南](./Timer1模块_12MHz_1ms节拍/README.md) |
| Timer1 1ms 换晶振（12M ↔ 11.0592M） | Timer1·1ms README「移植指南」步骤 2 |
| 改 Timer1 1ms 节拍周期 | Timer1·1ms README「移植指南」步骤 3 |
| 用 Timer1 1ms 驱动 DelayMs | Timer1·1ms README「怎么用」4.2 |
| 用 Timer1 1ms 给 4 键事件 KEY 传差值毫秒 | Timer1·1ms README「怎么用」4.3 |
| 用 Timer1 1ms 给单键 KEY 供 10ms 节拍 | Timer1·1ms README「怎么用」4.4 |
| Timer1·1ms 和 ADC0808 抢 Timer1 | 上文「关于 Timer1」/ Timer1·1ms README「移植指南」步骤 4 |
| 把 Timer1 50ms 节拍搬进新工程（⚠ Init 会开 EA） | [Timer1·50ms README → 移植指南](./Timer1模块_12MHz_50ms节拍/README.md) |
| Timer1 50ms 换晶振（12M ↔ 11.0592M，自动 `0x4C00`） | Timer1·50ms README「移植指南」步骤 2 |
| 改 Timer1 50ms 节拍周期（12MHz 上限约 65ms） | Timer1·50ms README「移植指南」步骤 3 |
| 秒表归零 / 重新对齐时基（`Timer1_Reload`） | Timer1·50ms README「怎么用」4.3 |
| 秒表换算：tick → 秒 / 百分秒 | Timer1·50ms README「怎么用」4.4 |
| Timer1 三个模块（1ms / 50ms / 50µs）怎么选 | Timer1·50µs README「三个 Timer1 模块怎么选」 |
| Timer1 三个模块同名文件 / Init / ISR | 上文「关于 Timer1」/ Timer1·50µs README「使用边界」 |
| Timer1 三个模块互斥（1ms / 50ms / 50µs） | 上文「关于 Timer1」/ Timer1·50µs README「移植指南」步骤 4 |
| 把 Timer1 50µs 节拍搬进新工程（⚠ 需要 `Board.h`，main 补 `EA = 1`） | [Timer1·50µs README → 移植指南](./Timer1模块_12MHz_50us节拍_10kHzADC时钟/README.md) |
| Timer1 50µs 配 ADC0808（原生 50µs ISR + 10kHz 时钟） | Timer1·50µs README「怎么用」4.2 / ADC README「移植指南」步骤 1 |
| Timer1 50µs 换晶振（12M ↔ 11.0592M，改 `Board.h` 的 `FOSC_HZ`） | Timer1·50µs README「移植指南」步骤 2 |
| 改 Timer1 50µs 周期 / ADC 时钟频率（20µs / 100µs） | Timer1·50µs README「移植指南」步骤 3 |
| 取 50ms 采样事件（`Timer1_Take50ms`） | Timer1·50µs README「怎么用」4.4 |
| 50µs 延时 / 短超时（`DelayTicks` / `GetTicks`） | Timer1·50µs README「怎么用」4.3 |
| ADC + Delay 同场（在 50µs ISR 里加 ÷20 的 1ms 计数） | Timer1·50µs README「扩展路线」6.1 |
| 把 4 键扫描 KEY 搬进新工程 | [KEY README → 移植指南](./KEY模块_P1.4~P1.7_按下为低/README.md) |
| 把单键消抖事件 KEY 搬进新工程 | [KEY 单键 README → 移植指南](./KEY模块_P1.0_单键定时消抖事件/README.md) |
| 按键"按一下只触发一次" | KEY 单键 README「事件语义」 |
| 单键 KEY 换引脚 | KEY 单键 README「移植指南」步骤 2 |
| 10ms 节拍从哪来 / 怎么调 `KEY_Scan` | KEY 单键 README「移植指南」步骤 1 |
| 把 4 键定时消抖事件 KEY 搬进新工程 | [KEY 4键事件 README → 移植指南](./KEY模块_P3.2~P3.5_4键定时消抖事件/README.md) |
| 按键长按 / 释放事件 | KEY 4键事件 README「事件语义」 |
| 4 键事件 KEY 换引脚 / 裁剪键数 | KEY 4键事件 README「移植指南」步骤 2 |
| 毫秒增量怎么给 `Key_Scan` | KEY 4键事件 README「移植指南」步骤 1 |
| 三个 KEY 版本怎么选 | 上文「关于三个 KEY 版本」 |
| 按住要连发 / 双击 | KEY 单键 README「扩展路线」 |
| 把 16 灯图案 LED 搬进新工程 | [LED 16灯 README → 移植指南](./LED模块_P0P2_低电平点亮/README.md) |
| 把 2 灯位掩码 LED 搬进新工程 | [LED 2灯 README → 移植指南](./LED模块_P0.0P0.3_位掩码低电平点亮/README.md) |
| LED 位掩码怎么组合（`LED_1 \| LED_2`） | LED 2灯 README「位掩码原理」 |
| 2 灯 LED 换引脚 / 加灯 | LED 2灯 README「移植指南」步骤 2 / 3 |
| 两个 LED 版本怎么选 | 上文「关于两个 LED 版本」 |
| Delay 换用 Timer0 提供节拍 | Delay README「移植指南」步骤 2 |
| Delay 换晶振（12M ↔ 11.0592M） | Delay README「移植指南」步骤 3 |
| KEY 换引脚 | KEY README「移植指南」步骤 2 |
| KEY 改成"按下为高"电路 | KEY README「移植指南」步骤 3 |
| LED·16灯 新增一种图案 | [LED README → 扩展路线 · 新增图案](./LED模块_P0P2_低电平点亮/README.md) |
| LED·16灯 换到别的端口 | LED README「移植指南」步骤 2 |
| 板子 LED 位序对不上 | LED README「移植指南」步骤 3 |
| LED 电路是"高电平点亮" | LED README「移植指南」步骤 4 |
| 做流水灯 / 闪烁 / 呼吸灯 | LED README「扩展路线」4.2 / 4.3 |
| LED 要和数码管共用 P0/P2 | LED README「扩展路线 · 端口让位」 |
| 把 Music 搬进新工程 | [Music README → 移植指南](./Music模块_P3.7扬声器_12MHz方波发声/README.md) |
| Music 换引脚 | Music README「移植指南」步骤 2 |
| 换晶振后音要准（12M ↔ 11.0592M） | Music README「移植指南」步骤 3 |
| 发低音 / 高音 / 半音 | Music README「扩展路线 · 音阶扩展」 |
| 换曲子、做多曲曲库 | Music README「移植指南」步骤 5 /「扩展路线 · 曲库」 |
| 播歌时按键也要有效 | Music README「扩展路线 · 非阻塞点歌」 |
| 把 ADC0808 搬进新工程 | [ADC README → 移植指南](./ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md) |
| ADC 换引脚 / 换数据口 | ADC README「移植指南」步骤 2 |
| 提高 ADC 采样率 / 换时钟频率 | ADC README「移植指南」步骤 3 |
| 读 IN1~IN7 多个通道 | ADC README「扩展路线 · 多通道扫描」 |
| ADC 读数抖动、要滤波 | ADC README「扩展路线 · 数字滤波」 |
| 采样时不卡主循环 | ADC README「扩展路线 · 非阻塞采样」 |
| ADC 和 KEY / LED 引脚打架 | 下方「硬件资源速记」的冲突表 |
| 把 ADC 的值显示出来 | ADC README「扩展路线 · 显示与上报」 |
| 把 PWM 搬进新工程 | [PWM README → 移植指南](./PWM模块_P3.0_500Hz_1us分辨率/README.md) |
| PWM 换输出脚 | PWM README「移植指南」步骤 2 / `Board.h` 的 `PWM_OUT` |
| 改 PWM 频率 / 周期 | PWM README「移植指南」步骤 3 |
| 改占空比 / 脉宽 | PWM README「移植指南」步骤 4 |
| 换晶振后 PWM 还准吗 | PWM README「移植指南」步骤 5 |
| PWM 和 Music / KEY 抢 Timer0 | 上文「关于 Timer0」 |
| PWM 影响串口下载 | 上文「关于 P3.0」 |
| 把 UART 搬进新工程 | [UART README → 移植指南](./UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发/README.md) |
| UART 接线（USB-TTL 交叉接 + 共地，与下载脚共用） | UART README「一、接线与帧格式」1.1 /「怎么用」4.4 |
| UART 换波特率 / 换晶振（⚠ 12MHz 9600 不可用） | UART README「移植指南」步骤 2 |
| UART 收到什么发回什么（最小回显） | UART README「怎么用」4.1 |
| 查是否收到字节 / 取字节（单字节缓冲） | UART README「模块信息」/「怎么用」4.3 |
| UART 连续收多字节丢数据 / 加环形缓冲 | UART README「扩展路线」6.1 /「使用边界」5、8 |
| UART 发送阻塞 / 非阻塞发送 | UART README「扩展路线」6.2 |
| UART 和 Timer1 / Delay / ADC0808 冲突 | 上文「关于 UART」/「关于 Timer1」/ UART README「移植指南」步骤 4 |
| UART 和 PWM 抢 P3.0 | 上文「关于 P3.0」/ UART README「移植指南」步骤 3 |
| UART 上 19200 / 更高波特率（SMOD=1） | UART README「扩展路线」6.5 /「移植指南」步骤 2 |
| 把计数模块搬进新工程 | [Counter README → 移植指南](./计数模块_INT0INT1_下降沿计数_999饱和/README.md) |
| 计数模块接线（K1→P3.2/INT0，K2→P3.3/INT1） | Counter README「一、接线与计数原理」1.1 /「怎么用」3.4 |
| Counter 依赖的 KEY.h / Seg.h 从哪来 | Counter README「模块信息」/「移植指南」步骤 1 |
| Counter 计数不准 / 按一次多计 / 只计 1 次 | Counter README「接线与计数原理」1.2 /「使用边界」4、5、6 |
| K3/K4 清零怎么接（`Key_GetDown` → `Counter_Clear`） | Counter README「怎么用」3.2 |
| 两组计数值怎么显示（BCD 逐位，`Counter_Get`） | Counter README「怎么用」3.3 |
| Counter 到 999 还按会怎样（饱和不回绕） | Counter README「接线与计数原理」1.3 /「使用边界」9 |
| Counter 的 `elapsed_ms` 从哪来 | Counter README「怎么用」3.1 /「移植指南」步骤 4 |
| Counter 不开 EA / 与 KEY·4键事件共用按键 | 上文「关于计数模块」/ Counter README「使用边界」1、2 |
| 把矩阵键盘搬进新工程（⚠ 要 Timer1·1ms + `EA = 1`） | [MatrixKey README → 移植指南](./矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖/README.md) |
| 4×4 矩阵键盘接线（列 P1.0~P1.3、行 P1.4~P1.7） | MatrixKey README「一、接线、扫描原理与键号编排」1.1 /「怎么用」3.4 |
| 矩阵键盘键号怎么对（1~16 = K0~KF，标签 = 键号 − 1） | MatrixKey README 1.2 /「使用边界」5 |
| 矩阵键盘返回的是电平值，怎么判新按下/松开 | MatrixKey README「怎么用」3.1 / 3.2 |
| 矩阵键盘多键同按为什么只报一个键 | MatrixKey README 1.2 /「使用边界」6 /「扩展路线」5.2 |
| 矩阵键盘按了没反应 / 永远返回 0（EA / Timer1） | 上文「关于矩阵键盘模块」/ MatrixKey README「使用边界」1、2 |
| 矩阵键盘和 ADC / KEY 电平版 / 单键版抢 P1 | 上文「关于 P1 口」/ MatrixKey README「移植指南」步骤 4 |
| 矩阵键盘消抖 10ms 怎么改 / `TIMER_TICK_MS` 重名 | MatrixKey README「移植指南」步骤 3 /「使用边界」7、12 |
| 把 PCF8591 搬进新工程（⚠ STC15F2K60S2 头文件、P2.0/P2.1） | [PCF8591 README → 移植指南](./ADC模块_PCF8591_P2.0SCL_P2.1SDA_I2C_8位采样/README.md) |
| PCF8591 接线（SCL→P2.0，SDA→P2.1，A2~A0 接地 0x90/0x91） | PCF8591 README「一、接线、PCF8591 与软件 I²C 时序」1.1 /「怎么用」3.4 |
| PCF8591 读光敏 / 电位器（通道宏 1 / 3） | PCF8591 README「模块信息」/ 1.2 |
| PCF8591 返回 0 是有效值还是出错（NACK） | PCF8591 README 1.3 / 3.1 /「使用边界」1 |
| PCF8591 一次读为什么要写 + 空读 + 再读 | PCF8591 README 1.3 /「源码解析」2.4 /「使用边界」5 |
| PCF8591 改 SCL 速度 / 跨平台迁移到经典 51（12T、REGX51.H） | PCF8591 README「移植指南」步骤 1、3、6 |
| 真实单片机平台（PCF8591 / DS18B20）和仿真平台怎么区分 | 上文「平台说明」/「关于寄存器头文件」 |
| 把 DS18B20 搬进新工程（⚠ STC15F2K60S2 头文件、P1.4、11.0592MHz 延时） | [DS18B20 README → 移植指南](./DS18B20模块_CT107D_P1.4_单总线测温/README.md) |
| DS18B20 接线（DQ→P1.4，4.7k~10k 上拉） | DS18B20 README「一、接线、单总线时隙与测温流程」1.1 /「怎么用」3.4 |
| DS18B20 正确测温流程（Convert → 等 ≥750ms → Read） | DS18B20 README 1.3 /「怎么用」3.1 /「使用边界」1 |
| DS18B20 为什么读到 85.0°C / -0.0625°C | DS18B20 README 1.3 / 3.2 /「使用边界」2、11 |
| DS18B20 返回值为什么是 float / 怎么省 ROM | DS18B20 README「模块信息」/「扩展路线」5.4 /「使用边界」8 |
| DS18B20 换晶振 / 跨平台迁移到经典 51（12T）重标 5 个延时 | DS18B20 README「移植指南」步骤 1、3、6 |
| DS18B20 与 PCF8591 同场（CT107D 实板） | 上文「关于 DS18B20」/ DS18B20 README「模块信息」 |
| 按键老是"一按跳好几格" | KEY·4键电平 README「扩展路线 · 加消抖」 |
| 按键"按住会连续触发" | KEY·4键电平 README「扩展路线 · 边沿检测」 |
| 要区分短按 / 长按 | KEY·4键电平 README「扩展路线 · 短按/长按判定」 |
| 4 个键不够用，要 16 键 | KEY·4键电平 README「扩展路线 · 矩阵键盘」 |
| 让延时期间不卡死主循环 | Delay README「扩展路线 · 非阻塞软定时器」 |
| 做 µs 级延时（单总线等） | DS18B20 README「一、接线、单总线时隙与测温流程」1.2 / Delay README「扩展路线 · 微秒级延时」 |
| 查引脚 / 片上资源占用 | 各模块 README「资源占用」，或下方「硬件资源速记」 |

**硬件资源速记**

- **Delay**：不占 I/O、本体不碰寄存器；依赖的 Timer1 1ms 节拍源（Timer1 模式 1，16 位定时，中断号 3 / 向量 0x1B，ET1/EA）现由 **Timer1·1ms** 模块提供；约 5B RAM；**GPIO 占用为零**；**UART 占 Timer1 做波特率时不可用**。
- **Timer0·10ms**：无 I/O；**Timer0**（方式 1，中断号 1 / 向量 0x0B）+ ET0/EA + 约 2B RAM + 约 0.2KB ROM；11.0592MHz、10ms 节拍，8 位计数回绕 2.56s；`Timer0_TakeTicks()` 返回 **10ms 节拍数（不是毫秒）**。**与 Timer0·1ms、Timer0·2ms、Music、PWM 的 Timer0 互斥**。
- **Timer0·1ms**：无 I/O；**Timer0**（方式 1，中断号 1 / 向量 0x0B）+ ET0/EA + 约 2B RAM + 约 0.2KB ROM；12MHz、1ms 节拍，16 位计数取走清零（最长 65.5s）；`Timer0_TakeTick()` 直接返回**毫秒**，原生适配 4 键事件 KEY。**与 Timer0·10ms、Timer0·2ms、Music、PWM 的 Timer0 互斥**（同名 `Timer0.c/.h`）；与 2ms 版同函数名但单位不同（1ms 版返回毫秒，2ms 版返回 2ms 节拍数）。
- **Timer0·2ms**：无 I/O；**Timer0**（方式 1，中断号 1 / 向量 0x0B）+ ET0/EA + 约 2B RAM + 约 0.2KB ROM；12MHz、2ms 节拍，16 位计数取走清零（最长 131.07s）；`Timer0_TakeTick()` 返回 **2ms 节拍数（毫秒 = 返回值 × 2）**。⚠ **源码 `Timer0_Init()` 只写了 `TMOD &= 0xF0;`、漏 `TMOD |= 0x01;`，实际落在方式 0（约 240µs 溢出），移植前必补**。**与 Timer0·10ms、Timer0·1ms、Music、PWM 的 Timer0 互斥**（同名 `Timer0.c/.h`）。
- **Timer1·1ms**：无 I/O；**Timer1**（方式 1，中断号 3 / 向量 0x1B）+ ET1（**`Timer1_Init()` 不开 EA，main 必须 `EA = 1`**）+ 约 2B RAM + 约 0.2KB ROM；12MHz、1ms 节拍，16 位**累计**计数（不清零，65.536s 回绕），`Timer1_GetTick()` 原子读快照（保存/恢复 EA）；原生配套 Delay（差值法）。**与 Timer1·50ms、Timer1·50µs 模块互斥**（同外设 / 同向量；三者同名 `Timer1.c/.h`、`Timer1_Init()`、同 ISR；50µs 合并方案见 ADC README 步骤 1）；与 Timer0 节拍 / Music / PWM / KEY / LED 不冲突（**UART 波特率也占 Timer1，互斥**）。
- **Timer1·50ms**：无 I/O；**Timer1**（方式 1，中断号 3 / 向量 0x1B）+ ET1/EA（**`Timer1_Init()` 内开 EA**）+ 约 2B RAM + 约 0.2KB ROM；12MHz、50ms 节拍，16 位计数**取走清零**（`Timer1_TakeTick()`，约 54.6 分钟回绕），`Timer1_Reload()` 停表→清节拍→重装→起表对齐时基；ISR 20 次/秒；秒表 1s = 20 tick（毫秒 = tick × 50）。**与 Timer1·1ms、Timer1·50µs 模块互斥**（三选一）；与 Timer0 节拍 / Music / PWM / KEY / LED 不冲突（**UART 波特率也占 Timer1，互斥**）；**不能配 `DelayMs()`**。
- **Timer1·50µs**：**无专用 I/O**（ISR 翻转 `Board.h` 的 `ADC_CLK`，默认 P2.4 接 ADC0808 CLK）；**Timer1**（方式 2，8 位自动重装，中断号 3 / 向量 0x1B）+ ET1（**`Timer1_Init()` 不开 EA，main 必须 `EA = 1`**）+ `PT1 = 0` 低优先级 + `using 2`（寄存器组 2，8B RAM）+ 约 5B 静态 RAM + 约 0.25KB ROM；12MHz、50µs 中断，ISR **20kHz 约占 CPU 三到四成**；`Timer1_GetTicks()` 是 8 位 **50µs 自由计数**（12.8ms 回绕），`Timer1_DelayTicks(n)` 阻塞 n 个 50µs 节拍，`Timer1_Take50ms()` 是 **50ms 事件**（8 位 50ms 计数差值，12.8s 回绕、会合并错过的节拍）。依赖 `Board.h`（`FOSC_HZ` / `ADC_CLK`）与 `Timer1.h`；**ADC0808 的原生 Timer1 层**；**与 Timer1·1ms、Timer1·50ms 模块互斥**（三者同名 `Timer1.c/.h`、`Timer1_Init()`、同 ISR）；与 Timer0 节拍 / Music / PWM / KEY / LED 不冲突（PWM 可抢占；**UART 波特率也占 Timer1，互斥**）。
- **KEY·4键电平**：P1.4~P1.7 共 4 个 I/O，**低电平 = 按下**；不占定时器、不占中断、约 1B RAM。
- **KEY·单键**：P1.0 共 1 个 I/O（DIP40 第 1 脚），**低电平 = 按下**；不占定时器、不占中断，但**必须每 10ms 调用一次 `KEY_Scan()`**；约 2B RAM（`stable_cnt` + `pressed`）+ 约 100B ROM。P1.0 复用 Timer2 的 T2 引脚，Timer2 用内部时钟计时时不冲突；只有外部计数 / 时钟输出才占用该引脚功能。
- **KEY·4键事件**：P3.2~P3.5 共 4 个 I/O（DIP40 第 12~15 脚），**低电平 = 按下**；不占定时器、不占中断，但**每轮主循环要传入 `elapsed_ms`**（原生 `Timer0_TakeTicks() × 10`）；约 **27B RAM**（4 键状态 + 3 个事件位图）+ 约 1KB ROM。**不与 ADC 的 P1、LED 的 P0/P2、Music 的 P3.7 冲突**。
- **LED·16灯**：P0.0~P0.7 + P2.0~P2.7 共 16 个 I/O（DIP40 第 32~39、21~28 脚），**低电平 = 点亮（写 0 亮）**；不占定时器、不占中断；两张图案表约 12B ROM（`code` 区）+ 约 1B RAM。**P0 必须外接 4.7k~10k 上拉排阻**（开漏无内部上拉）。
- **LED·2灯**：P0.0 + P0.3 共 2 个 I/O（DIP40 第 39、36 脚），**低电平 = 点亮**；不占定时器、不占中断；约 1B RAM + 约 100B ROM；无 `code` 表。**只写两个 `sbit`，不碰 P0 其他脚**；P0 开漏，建议上拉保证熄灭电平。
- **Music**：P3.7 共 1 个 I/O（DIP40 第 17 脚），**接扬声器 / 无源蜂鸣器**；**Timer0**（模式 1，中断号 1 / 向量 0x0B）+ ET0/EA + 约 4B RAM + 约 100B ROM（音阶初值表 16B + 乐谱表 86B）；`Delay.h` 依赖仅整曲播放需要。**12MHz 定标**，换晶振必须重算初值表。
- **ADC0808**：**P1.0~P1.7（8 个，第 1~8 脚，数据总线）+ P2.4~P2.7（4 个，第 25~28 脚：CLK/START/EOC/OE）**共 12 个 I/O；**Timer1**（50µs 节拍，ISR 兼做 10kHz ADC 时钟）+ 约 2B RAM + 约 0.3KB ROM；模拟输入 0~VREF（默认 5V），单次转换约 6.4ms。**本模块不自带定时器**，Timer1 50µs 契约现由 [Timer1·50µs 模块](./Timer1模块_12MHz_50us节拍_10kHzADC时钟/README.md) 原生实现（`Timer1_GetTicks` / `Timer1_DelayTicks` + ISR 翻转 `ADC_CLK`；`Timer1_Init()` 只开 ET1，main 仍要 `EA = 1`）；Timer1·1ms / 50ms 模块不能替代，**UART 波特率同样占 Timer1，互斥**，契约见 [ADC README](./ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md)。
- **PWM**：P3.0 共 1 个 I/O（DIP40 第 10 脚，复用 RXD / 下载脚）；**Timer0**（方式 1，中断号 1）+ ET0/EA + **PT0 高优先级** + 约 4B RAM + 约 0.3KB ROM；500Hz、1µs（0.05%）分辨率，2000 级；**0~5V 逻辑方波，可直接送示波器**；ISR 500~1000 次/秒。**与 Music、Timer0 节拍（10ms/1ms/2ms 三选一）争 Timer0**（Music 与 PWM 本身不同时使用）；**P3.0 与串口下载 / UART RXD 冲突**。
- **UART**：**P3.0(RXD，第 10 脚) + P3.1(TXD，第 11 脚)** 共 2 个 I/O（硬件 UART 固定不可改脚，与下载共用；**P3.0 与 PWM 冲突**）；**UART**（方式 1，中断号 4 / 向量 0x23）+ **Timer1**（方式 2 波特率发生器，`TR1 = 1`，**不开 ET1、无 Timer1 中断**）+ ES/EA（**`UART_Init()` 内开 EA**）+ **3B RAM** + 约 0.15~0.2KB ROM；**11.0592MHz、9600bps**（`TH1 = 0xFD` 整除；**12MHz 跑 9600 会偏 +8.5%，不可用**）；接收 **1 字节缓冲**（无溢出标志，约 1.04ms/字节须取走）、发送 **阻塞约 1ms/字节**；**与 Timer1 三个节拍模块、Delay、ADC0808 互斥**（Timer1 被波特率发生器占用）；与 Timer0 节拍 / Music / KEY / LED 可同场（PWM 需改 `PWM_OUT`）。
- **Counter**：**P3.2(INT0/K1，第 12 脚) + P3.3(INT1/K2，第 13 脚)** 共 2 个 I/O（外部中断固定脚）；**INT0**（中断号 0 / 向量 0x03）+ **INT1**（中断号 2 / 向量 0x13）+ EX0/EX1（**`Counter_Init()` 不开 EA，main 必须 `EA = 1`**）+ **不占定时器** + **约 12B RAM**（`SEG_DIGITS = 3` 时：`bcd[2][3]` 6B + `armed[2]` 2B + `high_ms[2]` 4B）+ 约 0.2KB ROM；**K1/K2 下降沿计数、BCD 逐位进位、满 999 饱和**；`Counter_Scan(elapsed_ms)` 等引脚释放稳定 `KEY_DEBOUNCE_MS`(10ms) 后复臂；`Counter_Get()` 保存/恢复 EA 取两组原子快照；依赖 **KEY·4键事件版 `KEY.h`** + 自备 **`Seg.h`（`SEG_DIGITS=3`）**；`Counter_Scan` 需毫秒增量（原生 Timer0·1ms）；与 KEY·4键事件共用 P3.2~P3.5（K3/K4 清零由应用层映射）；与其它模块无引脚 / 定时器冲突。
- **MatrixKey**：**P1 整口 8 脚**（DIP40 第 1~8 脚）：**P1.0~P1.3 = 列线 COL1~COL4（输入）**、**P1.4~P1.7 = 行线 ROW1~ROW4（逐行输出低）**；**不占定时器 / 不占中断**（只读 `Timer1_GetTick()` + `TIMER_TICK_MS`，Timer1 归 Timer1·1ms 模块）+ **约 4B 静态 RAM**（`raw_code` 1B + `stable_code` 1B + `stable_since` 2B）+ **4B `code` 行码表 `RowPlan[4]`** + 约 0.3KB ROM；**4×4=16 键**，`MatrixKeyState()` 每轮主循环轮询，返回确认**电平键号** `0`=无键 / `1~16`=K0~KF（标签 = 键号−1），**10ms 非阻塞节拍戳消抖**（`DEBOUNCE_MS = 10` 在 `MatrixKey.c`，`DEBOUNCE_TICKS = DEBOUNCE_MS / TIMER_TICK_MS`），抖动期保持上一个确认值，多键同按取编号最小者；依赖 **Timer1·1ms 版 `Timer1.h`**（`Timer1_GetTick()` + `TIMER_TICK_MS = 1`；`Timer1_Init()` 只开 ET1，**main 必须 `EA = 1`**）；Timer1·50ms / 50µs 版 `Timer1.h` 缺这两个符号编译失败，UART 波特率占 Timer1 时互斥；**P1 整口与 ADC0808（数据总线）、KEY·4键电平（P1.4~P1.7）、KEY·单键（P1.0）硬冲突**（文件不同名，编译不报错但引脚打架）；与 KEY·4键事件 / Counter / LED / Music / PWM 无冲突；⚠ `TIMER_TICK_MS` 与 Timer0 `Timer0.h` 宏重名。
- **PCF8591**：**P2.0（SCL，输出）+ P2.1（SDA，双向）** 共 2 个 I/O（STC89C52 DIP40 第 21、22 脚；STC15 封装以手册为准）；**不占定时器 / 不占中断**（纯软件 `_nop_()` I²C，`I2C_DELAY_TIME = 10`，阻塞、无超时、无时钟延展）+ **约 1B 静态 RAM**（`PCF8591_Error`）+ 约 0.3~0.5KB ROM；**8 位 ADC 0~255**，4 路单端通道 0~3（CT107D 宏 `PCF8591_CH_LIGHT = 1` 光敏 / `PCF8591_CH_RB2 = 3` 电位器 Rb2），A2~A0=000 → `PCF8591_ADDR_WRITE`(0x90) / `PCF8591_ADDR_READ`(0x91)（宏在 `PCF8591.h`）；一次读取 = 写控制字节 → 空读 `PCF8591_ADDR_READ` 丢弃旧值 → 再读拿新值；**NACK 时 `PCF8591_Adc()` 返回 0，必须查 `PCF8591_GetError()`**；依赖 **`<STC15F2K60S2.H>` + `<intrins.h>`**（真实单片机 STC15/CT107D 实板，1T；**不是 `REGX51.H` 体系、无 `Board.h`**，引脚宏 `I2C_SCL`/`I2C_SDA` 在 `I2C.h` 默认 `P20`/`P21`，地址/掩码宏在 `PCF8591.h`）；**真实单片机平台（STC15F2K60S2 / CT107D 实板）模块**：与同平台 DS18B20（P1.4）互不冲突、可同场；与 REGX51.H 仿真平台模块不在同一环境，不列跨平台冲突。
- **DS18B20**：**P1.4 = DQ（单总线，1 个 I/O）**（`OneWire.h` 的 `ONEWIRE_DQ` 宏 = `P14`；STC89C52 DIP40 第 5 脚，STC15 封装以手册为准；DQ 需 4.7k~10k 上拉到 VCC）；**不占定时器 / 不占中断**（5 个 `@11.0592MHz` STC15 软件延时；`Convert()`/`Read()` 阻塞约数 ms；**750ms 转换等待在应用层**）+ **0B 静态 RAM**（局部/栈约 8B）+ 约 0.5~1KB+ ROM（含 C51 浮点库）；**单传感器**（Skip ROM `0xCC` 0x44 Convert T / 0xBE Read Scratchpad），只读 Scratchpad 前 2 字节并返回 `float` °C（`raw/16.0`，0.0625°C/LSB，-55~+125°C）；**无应答/CRC 检查**（无传感器常读 -0.0625°C、未转换默认 85.0°C）；依赖 **`<STC15F2K60S2.H>` + `"intrins.h"`**（真实单片机 STC15/CT107D 实板，1T；**不是 `REGX51.H` 体系、无 `Board.h`**，`ONEWIRE_DQ` 宏在 `OneWire.h` 默认 `P14`，命令宏在 `DS18B20.h`）；**真实单片机平台（STC15F2K60S2 / CT107D 实板）模块**：与同平台 PCF8591（P2.0/P2.1）互不冲突、可同场；与 REGX51.H 仿真平台模块不在同一环境，不列跨平台冲突。

**多模块同场的冲突与让位（仿真平台：KEY 三选一 + MatrixKey / LED 二选一 / Timer0 五选一 / Timer1 三选一 + UART 波特率）**

KEY 三个版本互斥：两个 4 键版各占 4 个脚（一个在 P1.4~P1.7、一个在 P3.2~P3.5），单键版占 1 个脚，同一工程只算一个；LED 两个版本也互斥：16 灯版占 16 个脚，2 灯版只占 2 个脚。取 4 键电平版 + 16 灯版照原样叠加：LED 16 + KEY 4 + Music 1 + ADC0808 12 = **33 个功能位**，物理并集却只有 25 个脚 —— 其中 8 个脚被两个模块重复占用；若 KEY 取单键版，则是 30 个功能位、5 个脚重复占用；**若 KEY 取 4 键事件版，33 个功能位落在 29 个脚上，只有 P2.4~P2.7 的 4 个脚重复占用（KEY 在 P3，不与 P1 打架）；若 KEY 取 4 键事件版、LED 取 2 灯版，19 个功能位正好落在 19 个脚上，零重复**。加上 PWM 后功能位 +1、引脚 +1（P3.0）；**Counter** 复用 KEY·4键事件版的 K1/K2（P3.2/P3.3），不新增引脚，但占用 INT0/INT1 外部中断、需 4 键事件版 `KEY.h` + 自备 `Seg.h` + 毫秒增量（`EA = 1` 由 main 开）。**矩阵键盘 MatrixKey** 用 P1 整口 8 脚换 16 键（P1 以外不新增脚），但 P1 与 ADC0808 的数据总线（以及 KEY·4键电平 / KEY·单键）硬冲突，且硬依赖 Timer1·1ms 版 `Timer1.h`（`Timer1_GetTick()` + `TIMER_TICK_MS`，`EA = 1` 由 main 开）——加入它就必须让 ADC0808 或矩阵键盘换口，和"ADC 占 P1"的省脚组合正面二选一。但 **Timer0 的归属更紧**：节拍（10ms/1ms/2ms 三选一）、Music 发声、PWM 的 500Hz 边沿共用同一中断向量，只能选一个主人（Music 与 PWM 本身不同时使用）。**下表只列仿真平台（REGX51.H / REGX52.H）模块的冲突**；真实单片机平台（STC15F2K60S2 / CT107D 实板）的 PCF8591（P2.0/P2.1）与 DS18B20（P1.4）互不冲突、都不占定时器/中断，不参与下表对比：

| 冲突资源 | 谁和谁 | 让位方案 |
|----------|--------|----------|
| P1.4~P1.7（4 脚） | KEY·4键电平 ↔ ADC0808 数据总线 | KEY 挪到 P3.2~P3.5（[KEY README](./KEY模块_P1.4~P1.7_按下为低/README.md) 步骤 2，改 4 行 `#define`） |
| P1.0（1 脚） | KEY·单键 ↔ ADC0808 数据总线 bit0 | 单键挪到 P3.x（[KEY 单键 README](./KEY模块_P1.0_单键定时消抖事件/README.md) 步骤 2，改 1 行 `sbit`），或 ADC 换数据口 |
| **P1.0~P1.7（P1 整口 8 脚）** | **MatrixKey**（P1.0~P1.3 列 + P1.4~P1.7 行）↔ **ADC0808**（P1 数据总线）↔ **KEY·4键电平**（P1.4~P1.7）↔ **KEY·单键**（P1.0） | 四者两两硬冲突，且 `MatrixKey.c/.h` 与 `KEY.c/.h` 不同名——编译/链接不报错，只在硬件上打架：① 用 ADC0808 就别用 MatrixKey（或 ADC 数据口改 P0+4.7k~10k 上拉排阻，[ADC README](./ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md) 步骤 2）；② 用 MatrixKey 就不能再用 KEY·4键电平/单键（改用 P3.2~P3.5 的 [KEY·4键事件版](./KEY模块_P3.2~P3.5_4键定时消抖事件/README.md)），或把 MatrixKey 改到 P2/P0（改 `P1`/`RowPlan`/`COL_MASK`，P0 需上拉排阻，[MatrixKey README](./矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖/README.md) 步骤 2） |
| P2.4~P2.7（4 脚） | LED·16灯 ↔ ADC0808 控制脚 | LED 缩成 P0 单口 8 颗（[LED README](./LED模块_P0P2_低电平点亮/README.md) 步骤 5），或 ADC 控制脚挪到 P3.2~P3.5（[ADC README](./ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md) 步骤 2） |
| Timer1 | **Timer1·1ms（累计毫秒，配 Delay / KEY / MatrixKey）↔ Timer1·50ms（取走清零 50ms + Reload，配秒表）↔ Timer1·50µs（ADC 时钟 + 50µs / 50ms 节拍，ADC0808 原生层）** | 纯 Delay / KEY 毫秒 / MatrixKey 节拍戳：用 [Timer1·1ms 模块](./Timer1模块_12MHz_1ms节拍/README.md)；纯秒表 / 粗节拍：用 [Timer1·50ms 模块](./Timer1模块_12MHz_50ms节拍/README.md)；配 ADC0808：用 [Timer1·50µs 模块](./Timer1模块_12MHz_50us节拍_10kHzADC时钟/README.md)（三者同名文件 / 同 `Timer1_Init()` / 同 ISR，三选一）；要 ADC 与 1ms / 50ms 共存：合并成一个 50µs ISR，在 50µs ISR 里加 ÷20 的 1ms 计数（50ms 已有 ÷1000，见 [ADC README](./ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md) 步骤 1 / Timer1·50µs README 扩展路线 6.1）；或把其中一个迁到 Timer2。**MatrixKey 只认 Timer1·1ms 版 `Timer1.h`**（`Timer1_GetTick()` + `TIMER_TICK_MS`） |
| Timer1.c/h、`Timer1_Init()` 与 `Timer1_GetTick(s)`（同名） | Timer1·1ms / Timer1·50ms / Timer1·50µs 三个模块同名 `Timer1.c/.h`、同 `Timer1_Init(void)`、同 `Timer1_Routine` 中断 3；1ms 与 50ms 还同 `__TIMER1_H__`；1ms 版 `Timer1_GetTick()`（单数）与 50µs 版 `Timer1_GetTicks()`（复数）只差一个字母 | 同工程只能留一份：1ms 版 `Timer1_GetTick()` 累计毫秒（16 位、只开 ET1、仅 `REGX51.H`）；50ms 版 `Timer1_TakeTick()` + `Timer1_Reload()`（取走 50ms、Init 开 EA）；50µs 版 `Timer1_GetTicks()` + `Timer1_DelayTicks()` + `Timer1_Take50ms()`（8 位 50µs 自由计数、只开 ET1、依赖 `Board.h`）——换模块必须同时换接口、换算、EA 约定和依赖 |
| Timer1（UART 波特率） | **UART（T1 方式 2，`TH1 = 0xFD` @11.0592MHz/9600bps，`TR1 = 1`，无 ET1 中断）↔ Timer1·1ms / 50ms / 50µs 模块、Delay、ADC0808、MatrixKey** | UART 用 Timer1 时：三个 Timer1 节拍模块与 Delay、ADC0808、MatrixKey 都不能加入（配置互相覆盖；节拍模块 ET1 开着还会被 307.2kHz 溢出率拖死）；要同场只能把波特率发生器改到 Timer2（见 [UART README](./UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发/README.md) 步骤 4），或放弃其一 |
| `Timer1.h` 接口 / 宏 | **MatrixKey** 要 Timer1·1ms 版 `Timer1.h`（`Timer1_GetTick()` + `TIMER_TICK_MS = 1`）↔ Timer1·50ms 版（`Timer1_TakeTick()` / `Timer1_Reload()` / `TIMER1_TICK_MS`）↔ Timer1·50µs 版（`Timer1_GetTicks()` / `Timer1_DelayTicks()` / `Timer1_Take50ms()` / `TIMER1_TICK_US`） | 三者同名 `Timer1.h` / `Timer1.c` 只能留一份：MatrixKey 只能配 Timer1·1ms 模块；50ms / 50µs 版头文件缺 `Timer1_GetTick()` 与 `TIMER_TICK_MS`，换过去编译失败；Timer1·1ms 的 `Timer1_Init()` 只开 ET1，main 必须 `EA = 1` |
| `TIMER_TICK_MS`（宏名） | Timer1·1ms 的 `Timer1.h`（=1）↔ 三个 Timer0 节拍模块的 `Timer0.h`（1ms=1 / 2ms=2 / 10ms=10） | 同名宏值不同：同一 `.c` 同时包含 `Timer1.h` 与 Timer0·2ms/10ms 的 `Timer0.h` 会宏重定义（告警、后包含覆盖先包含）；`MatrixKey.c` 只包含 `Timer1.h` 自身不受影响；`main.c` 别用 `TIMER_TICK_MS` 代表"当前系统节拍"，同场建议用 Timer0·1ms（=1）或分开翻译单元 |
| 毫秒时基 | 单键版 / 4 键事件版 ↔ Music 或 PWM 占用的 Timer0 | ① 让 Music/PWM 迁到 Timer2，Timer0 留给节拍（10ms / 1ms / 2ms 三选一）（[KEY 单键 README](./KEY模块_P1.0_单键定时消抖事件/README.md) 步骤 1 / [KEY 4键事件 README](./KEY模块_P3.2~P3.5_4键定时消抖事件/README.md) 步骤 1）；② Timer0 留给 Music/PWM：Timer1 空闲时用 Timer1·1ms 模块（`Timer1_GetTick()` 取差值）；Timer1 归 ADC 时从 50µs tick 分频（1ms ÷20 / 2ms ÷40 / 10ms ÷200） |
| Timer0（节拍 vs Music/PWM） | **Timer0 节拍（10ms / 1ms / 2ms 三选一）** ↔ Music 或 PWM（Music 与 PWM 不同时用） | 二选一：① 节拍用 Timer0 → 当前项目不放 Music/PWM（或把其中一个迁 Timer2）；② Music 或 PWM 用 Timer0 → 节拍改由 Timer1 提供：Timer1 空闲时用 Timer1·1ms（KEY 取差值）；Timer1 归 ADC 时从 50µs tick 分频（1ms ÷20 / 2ms ÷40 / 10ms ÷200） |
| Timer0.c/h 与 `Timer0_TakeTick()`（函数名） | Timer0·10ms / Timer0·1ms / Timer0·2ms / PWM 四个模块同名 `Timer0.c/.h`；1ms 与 2ms 还同名 `Timer0_TakeTick()` | 四个模块都自带 `Timer0.c/.h`（三个节拍的 `Timer0_Init` 同签名，PWM 带 period 参数）；同工程只能留一份，或重命名。1ms 版返回毫秒、2ms 版返回 2ms 节拍数（毫秒 = 返回值 × 2）——换模块必须同时改换算 |
| P3.0 / P3.1（第 10、11 脚） | PWM（P3.0）↔ UART RXD(P3.0) / 串口下载（RXD/TXD 同一对脚） | 用 UART 时把 `Board.h` 的 `PWM_OUT` 改到空闲脚；下载前停 PWM（不调 `PWM_Init`）；USB-TTL 的 TXD/RXD 与 P3.0/P3.1 交叉接并共地 |
| P3.2 / P3.3（INT0 / INT1）与 `KEY.h` 宏 | **Counter**（K1→P3.2/INT0、K2→P3.3/INT1 下降沿计数）↔ **KEY·4键事件**（K1=P3.2 / K2=P3.3，同一组按键，`KEY.h` 的 `KEY1`/`KEY2`/`KEY_DEBOUNCE_MS` 被 Counter 复用） | 两模块本就是**协同关系**：K1/K2 同时产生外部中断计数与 KEY 按下/长按/释放事件，应用层只取 K3/K4 的 `Key_GetDown()` 映射到 `Counter_Clear()`（[Counter README](./计数模块_INT0INT1_下降沿计数_999饱和/README.md) 3.2）；Counter 的 `KEY.h` 必须是 4 键事件版（另两版缺 `KEY1/KEY2/KEY_DEBOUNCE_MS` 会编译失败）；`Seg.h` 不在本仓库，需自备 `SEG_DIGITS`（3→999 饱和）；`Counter_Init()` 不开 EA，main 必须 `EA = 1`；`Counter_Scan(elapsed_ms)` 与 `Key_Scan(elapsed_ms)` 共用一次取出的毫秒增量 |

> KEY·4键事件版（P3.2~P3.5）与 ADC、LED、Music 都**没有引脚冲突**；LED·2灯版（P0.0/P0.3）同样不碰 P2.4~P2.7、P1、P3.2~P3.5。两者只受"同类变体文件名互斥"和"毫秒时基"两条约束 —— **4 键事件 + 2 灯是当前仓库引脚最省的全组合**。**Counter** 只占 P3.2/P3.3（INT0/INT1）、不占定时器，与 KEY·4键事件共用 K1/K2 与同一 `elapsed_ms`（`KEY.h` + 自备 `Seg.h` 是前置依赖、`EA=1` 由 main 开）；与 ADC、LED、Music、UART 无引脚 / 定时器冲突。**MatrixKey** 占 P1 整口 8 脚、依赖 Timer1·1ms 的 `Timer1_GetTick()` + `TIMER_TICK_MS`（main 必须 `EA = 1`）：不与 KEY·4键事件 / Counter / LED / Music / PWM 抢脚或抢定时器（Counter 需外部毫秒增量、`Key_Scan()` 需 `elapsed_ms`，都可从同一个 Timer1·1ms 取差值），但与 ADC0808、KEY·4键电平、KEY·单键 在 P1 硬冲突，也与 Timer1·50ms / 50µs 模块、UART 互斥。**PCF8591 与 DS18B20** 属于真实单片机平台（STC15F2K60S2 / CT107D 实板），不参与上面仿真平台的组合与冲突对比；二者之间互不冲突（PCF8591 占 P2.0/P2.1、DS18B20 占 P1.4，均不占定时器/中断）、可同场。

一组最省的组合（KEY 取 4 键事件版、LED 取 2 灯版、加 Timer0 节拍）：**P0.0/P0.3（2 灯）+ P1（ADC 数据）+ P2.4~P2.7（ADC 控制）+ P3.2~P3.5（4 键事件）= 19 个脚**；**Timer0 归节拍（10ms / 1ms / 2ms 三选一）**、Timer1 归 ADC（兼喂 Delay 的 1ms），**Timer2 空闲**。**若当前项目要用 Music 或 PWM（二者不会同时使用）**：把其中一个迁到 Timer2，Timer2 刚好容纳；Timer0 仍归节拍。**若坚持它占 Timer0**：则不加入 Timer0 节拍模块，KEY 的时基改由 Timer1 提供——Timer1 空闲时用 Timer1·1ms（取差值），Timer1 归 ADC 时从 50µs tick 分频（1ms ÷20 / 2ms ÷40 / 10ms ÷200）。**若加 PWM（20 个脚，P3.0）**：PWM 迁 Timer2（Music 不在场），Timer0 仍归节拍。剩余空闲（不含 PWM）：P0.1/P0.2/P0.4~P0.7、P2.0~P2.3、P3.6。若 LED 取 16 灯版，则按上表把 P2.4~P2.7 让给 ADC（LED 缩成 P0 单口 8 颗），全组合 25 个脚；若 KEY 取 4 键电平版或单键版，则要按上表把 KEY 从 P1 挪走。三种 KEY × 两种 LED 的组合里，**4 键事件 + 2 灯**是引脚最省的一组；Timer0 则是"节拍（10ms/1ms/2ms 三选一）vs Music/PWM 之一"的硬约束，Timer1 则是"三个互斥模块（Timer1·1ms 累计 / Timer1·50ms 取走 / Timer1·50µs ADC 时钟）三选一 + UART 波特率；要 ADC 与 1ms / 50ms 共存就在 50µs ISR 里加 ÷20 的 1ms 计数"的硬约束。UART 则把 **P3.0/P3.1 与 Timer1** 摆上谈判桌：与 Timer1 三个模块 / Delay / ADC0808 互斥，P3.0 与 PWM 冲突；要 UART + ADC / Delay 同场，只能把波特率发生器挪到 Timer2（P3.0 让给 UART、PWM 改脚）。**若把矩阵键盘 MatrixKey 加入**：它独占 P1 整口，与上面"ADC 占 P1 数据"的组合正面冲突——要么去掉 ADC（有 ADC 就不能用 MatrixKey），要么把 ADC 数据口改到 P0 并同时换掉占用 P0 的 LED、外接 4.7k~10k 上拉排阻，再让矩阵键盘继续用 P1（或矩阵键盘改口，但 P2/P3 也都被占/复用）；Timer1 上 MatrixKey 要 Timer1·1ms（与 Delay 共用），ADC 的原生 Timer1·50µs 路线也不相容；所以"4 键事件 + 2 灯 + ADC"的 19 脚最省组合里塞不进矩阵键盘，矩阵键盘是拿 P1 整口和 Timer1·1ms 去换 16 键的另一种取舍。真实单片机平台（STC15F2K60S2 / CT107D 实板）另算：PCF8591 占 P2.0/P2.1、DS18B20 占 P1.4，二者互不冲突、都不占定时器/中断，可同场（不参与上面仿真平台的组合与冲突表）。这就是资源表存在的意义：加模块不是加法，是**谈判**。

---

## 芯片与最小系统

| 项目 | 说明 |
|------|------|
| 主控（仿真平台） | STC89C52 / AT89S52（8051 内核，DIP40；`<REGX51.H>` / `<REGX52.H>` / `Board.h`，Proteus 等仿真）——其余 18 个模块都属这个平台 |
| 主控（真实单片机平台） | **STC15F2K60S2**（1T 8051，CT107D 开发板；`<STC15F2K60S2.H>`）：**PCF8591**（P2.0/P2.1 软件 I²C，`I2C.c`/`PCF8591.c`）+ **DS18B20**（P1.4 单总线，`OneWire.c`/`DS18B20.c`，5 个延时按 11.0592MHz 标定）；两者同平台、互不冲突、均不占定时器/中断。与仿真平台不混用；跨平台迁移见各自 README（[PCF8591 README](./ADC模块_PCF8591_P2.0SCL_P2.1SDA_I2C_8位采样/README.md) / [DS18B20 README](./DS18B20模块_CT107D_P1.4_单总线测温/README.md)）步骤 1 / 3 / 6 |
| 晶振 | 11.0592 MHz 或 12 MHz（决定定时器初值，见 Delay README「移植指南」步骤 3；**UART 9600bps 必须 11.0592MHz**） |
| 复位 | RST（Pin 9），上电 RC 复位电路 |
| 供电 | VCC = +5V（Pin 40），GND（Pin 20） |
| 下载 | RXD(P3.0，Pin 10) / TXD(P3.1，Pin 11) 接 USB-TTL；STC 系列冷启动下载。**这两个脚已被下载占用，不要拿来做按键**；UART 模块也固定用这两个脚（RXD/TXD），与下载共用同一对脚 |

---

## 一、写法约定（所有模块共同遵守）

### 1. 三层分工

| 层次 | 职责 | 本仓库示例 |
|------|------|-----------|
| 应用层 | 业务逻辑（点灯、菜单、游戏控制…） | `main.c`（由使用者自建） |
| 驱动 / 服务层 | 把硬件能力封装成纯软件接口 | `Delay.c`：`DelayMs(500)`<br>`KEY.c`（4 键电平版）：`Key()` → 键号<br>`KEY.c`（单键版）：`KEY_Scan()` → 按下事件<br>`KEY.c`（4 键事件版）：`Key_Scan(elapsed)` + `GetDown/GetLong/GetUp` → 三种事件<br>`LED.c`（16 灯版）：`LED_SetPattern(LED_PAT_A)` → 图案画面<br>`LED.c`（2 灯版）：`LED_SetMask(LED_1 \| LED_2)` → 两灯亮灭<br>`Music.c`：`Music_Note(5)` → 发 so 音<br>`ADC0808.c`：`ADC0808_Read()` → 0~255<br>`PWM.c`：`PWM_SetPulseUs(1000)` → 50% 占空比<br>`UART.c`：`UART_SendByte(0x55)` 发一字节 / `UART_RxReady()` + `UART_GetByte()` 收一字节<br>`Counter.c`：`Counter_Scan(elapsed)` 定时复臂 + `Counter_Clear(G1/G2)` 清零 + `Counter_Get(g1, g2)` → 两组 BCD 快照<br>`MatrixKey.c`：`MatrixKeyState()` → 确认键号 0 / 1~16（K0~KF，电平值；按住持续返回）<br>`PCF8591.c`：`PCF8591_Adc(select)` → 通道 0~3 的 8 位 ADC 值（0~255）+ `PCF8591_GetError()` → 最近一次 NACK 标志<br>`DS18B20.c`：`DS18B20_Convert()` 启动转换 + `DS18B20_Read()` → float °C（raw/16.0） |
| 硬件配置层 | 寄存器级初始化与中断服务 | `Timer1.c`（Timer1·1ms 模块）：`Timer1_Init()` + 1ms ISR + `Timer1_GetTick()`（只开 ET1，EA 由 main 开）<br>`Timer1.c`（Timer1·50ms 模块）：`Timer1_Init()` + 50ms ISR + `Timer1_TakeTick()` / `Timer1_Reload()`（Init 内会开 EA）<br>`Timer1.c`（Timer1·50µs 模块）：`Timer1_Init()` + 50µs ISR（翻转 `ADC_CLK`）+ `Timer1_GetTicks()` / `Timer1_DelayTicks()` / `Timer1_Take50ms()`（只开 ET1，EA 由 main 开；依赖 `Board.h`）<br>合并版 `Timer1.c`（ADC + Delay）：同一个 50µs ISR 里再 ÷20 出 1ms 计数的 `Timer1_GetTick()`<br>`Timer0.c`（10ms 版）：`Timer0_Init()` + 10ms ISR + `Timer0_TakeTicks()`<br>`Timer0.c`（1ms 版）：`Timer0_Init()` + 1ms ISR + `Timer0_TakeTick()`<br>`Timer0.c`（2ms 版）：`Timer0_Init()` + 2ms ISR + `Timer0_TakeTick()`（⚠ 源码漏 `TMOD \|= 0x01`，移植前必补）<br>`Music.c`：`Music_Init()` + Timer0 ISR（硬件层自带在模块内）<br>`PWM.c` + `Timer0.c`：Timer0 初始化 + 边沿 ISR（硬件层自带在模块内）<br>`UART.c`：`UART_Init()` + 串口 ISR（RI/TI）+ Timer1 方式 2 波特率（`TR1 = 1`，无 ET1；ES/EA 在 Init 内开）<br>`Counter.c`：`Counter_Init()`（IT0/IT1/EX0/EX1，不开 EA）+ INT0/INT1 下降沿 ISR（计一次即锁定；硬件层自带在模块内，依赖 `KEY.h` / `Seg.h`）<br>`MatrixKey.c`：内置 4×4 行列扫描（`RowPlan[4]` 行码表 + `P1` 整口写读）+ 基于 `Timer1_GetTick()` 节拍戳的非阻塞 10ms 消抖（硬件层自带在模块内，依赖 Timer1·1ms 的 `Timer1.h`）<br>`I2C.c`（PCF8591 目录）：软件 I²C 位时序（Start / Stop / SendByte / ReceiveByte / SendAck / ReceiveAck，P2.0=SCL / P2.1=SDA，`_nop_()` 延时，`<STC15F2K60S2.H>`）<br>`OneWire.c`（DS18B20 目录）：单总线软件时序（复位 / 写位 / 读位 / 写字节 / 读字节，`ONEWIRE_DQ` 宏默认 `P14` = P1.4，5 个 `@11.0592MHz` 延时，`<STC15F2K60S2.H>`）<br>`Board.h`：板级引脚 / 晶振定义（ADC 模块起引入） |

模块之间**只通过 .h 中声明的函数通信**，绝不跨模块直接读写寄存器或共享全局变量。

### 2. 接口最小化

二十个模块目录的对外声明一共四十九行（KEY 三选一、LED 二选一、Timer0 三个节拍版三选一——1ms 与 2ms 共用 `Timer0_TakeTick()` 签名、Timer1 三个模块三选一（UART 波特率也占 Timer1）——共用 `Timer1_Init()` 但接口、EA 行为、依赖各不同，同一工程最多二十行；外加 LED 的图案编号枚举、PCF8591 的通道宏、DS18B20 的命令宏）：

```c
void          DelayMs(unsigned int ms);           /* Delay.h：阻塞延时约 ms 毫秒 */
void          Timer1_Init(void);                  /* Timer1.h：Timer1 初始化（1ms / 50ms / 50µs 三版同名；50ms 版会开 EA） */
unsigned int  Timer1_GetTick(void);               /* Timer1.h（1ms 版）：原子读取累计毫秒数（不清零） */
void          Timer1_Reload(void);                /* Timer1.h（50ms 版）：重新对齐时基（清节拍并重启） */
unsigned int  Timer1_TakeTick(void);              /* Timer1.h（50ms 版）：取走本轮 50ms 节拍数（清零） */
unsigned char Timer1_GetTicks(void);              /* Timer1.h（50µs 版）：读取 8 位 50µs 自由计数（回绕） */
void          Timer1_DelayTicks(unsigned char ticks); /* Timer1.h（50µs 版）：阻塞等待 ticks 个 50µs 节拍 */
unsigned char Timer1_Take50ms(void);              /* Timer1.h（50µs 版）：50ms 事件，计数变化返回 1（会合并） */
void          Timer0_Init(void);                  /* Timer0.h：节拍初始化（10ms / 1ms / 2ms 三版同名） */
unsigned char Timer0_TakeTicks(void);             /* Timer0.h（10ms 版）：取走新增节拍数（10ms/个） */
unsigned int  Timer0_TakeTick(void);              /* Timer0.h（1ms / 2ms 版同名）：1ms 取走毫秒；2ms 取走 2ms 节拍数 */
unsigned char Key(void);                          /* KEY.h（4 键电平版）：扫一次，返回当前键号 0~4 */
void          KEY_Init(void);                     /* KEY.h（单键版）：P1.0 配置为输入 */
unsigned char KEY_Scan(void);                     /* KEY.h（单键版）：每 10ms 调一次，1=一次新按下 */
void          Key_Scan(unsigned int elapsed_ms);  /* KEY.h（4 键事件版）：每轮主循环调一次，传入毫秒增量 */
unsigned char Key_GetDown(void);                  /* KEY.h（4 键事件版）：取一个按下事件，返回 1~4 */
unsigned char Key_GetLong(void);                  /* KEY.h（4 键事件版）：取一个长按事件 */
unsigned char Key_GetUp(void);                    /* KEY.h（4 键事件版）：取一个释放事件 */
void          LED_SetPattern(unsigned char pat);  /* LED.h（16 灯版）：显示编号 pat 的图案 */
void          LED_Init(void);                     /* LED.h（2 灯版）：上电全灭 */
void          LED_SetMask(unsigned char mask);    /* LED.h（2 灯版）：按位掩码刷新两灯 */
void          Music_Note(unsigned char n);        /* Music.h：发 n 号音阶，0=静音 */
unsigned int  ADC0808_Read(void);                 /* ADC0808.h：读一次转换，0~255；0xFFFF=超时 */
void          PWM_Init(void);                     /* PWM.h：输出低、启动 Timer0 */
void          PWM_SetPulseUs(unsigned int pulse_us); /* PWM.h：高电平脉宽 0~2000µs */
void          UART_Init(void);                    /* UART.h：9600bps@11.0592MHz，内部开 ES+EA */
void          UART_SendByte(unsigned char dat);   /* UART.h：发送 1 字节（阻塞约 1ms，勿在中断调用） */
unsigned char UART_RxReady(void);                 /* UART.h：是否收到新字节（1=有） */
unsigned char UART_GetByte(void);                 /* UART.h：取走收到的字节（先判 RxReady） */
void          Counter_Init(void);                 /* Counter.h：两组清零 + INT0/INT1 下降沿 + 开 EX0/EX1（不开 EA） */
void          Counter_Clear(unsigned char group); /* Counter.h：清一组（COUNTER_G1=1 / COUNTER_G2=2；其它值都清组 2） */
void          Counter_Scan(unsigned int elapsed_ms); /* Counter.h：每轮主循环调一次，传毫秒增量（释放稳定 KEY_DEBOUNCE_MS 后复臂） */
void          Counter_Get(unsigned char data *out1, unsigned char data *out2); /* Counter.h：原子读两组 BCD 快照（[0]=个位，长度 SEG_DIGITS） */
unsigned char MatrixKeyState(void);               /* MatrixKey.h：4×4 矩阵键盘非阻塞消抖，返回确认键号 0=无键 / 1~16=K0~KF（电平值） */
void          I2C_Start(void);                    /* I2C.h：软件 I²C 起始（P2.0=SCL / P2.1=SDA，阻塞） */
void          I2C_Stop(void);                     /* I2C.h：软件 I²C 停止 */
void          I2C_SendByte(unsigned char Byte);   /* I2C.h：发送 1 字节（MSB 先行，不含应答位） */
unsigned char I2C_ReceiveByte(void);              /* I2C.h：接收 1 字节（MSB 先行） */
void          I2C_SendAck(unsigned char AckBit);  /* I2C.h：主机发应答位（0=ACK / 1=NACK） */
unsigned char I2C_ReceiveAck(void);               /* I2C.h：读从机应答（返回 0=ACK / 1=NACK） */
unsigned char PCF8591_GetError(void);             /* PCF8591.h：最近一次通信是否 NACK（0=正常 / 1=无应答） */
unsigned char PCF8591_Adc(unsigned char select);  /* PCF8591.h：读通道 select & PCF8591_CTRL_MASK（0~3）的 8 位 ADC（0~255；NACK 返回 0，须查 GetError） */
unsigned char OneWire_Init(void);                 /* OneWire.h：单总线复位，返回采样电平（0=有应答 / 1=无应答） */
void          OneWire_SendBit(unsigned char Bit); /* OneWire.h：写 1 位（11.0592MHz 软件延时） */
unsigned char OneWire_ReceiveBit(void);           /* OneWire.h：读 1 位 */
void          OneWire_SendByte(unsigned char Byte); /* OneWire.h：写 1 字节（LSB 先行） */
unsigned char OneWire_ReceiveByte(void);          /* OneWire.h：读 1 字节（LSB 先行） */
void          DS18B20_Convert(void);              /* DS18B20.h：发 0xCC+0x44 启动转换，立即返回、不等 750ms */
float         DS18B20_Read(void);                 /* DS18B20.h：读 Scratchpad 前 2 字节，返回 raw/16.0 °C（float） */
```

调用者不需要知道节拍从哪来、误差多大、按键接在哪个引脚、是高有效还是低有效、是电平还是事件、事件有几种、消抖怎么算、时间增量怎么给、LED 接在哪两个口、是高电平还是低电平点亮、掩码位对应哪个脚、扬声器接在哪个脚、方波怎么生成、PWM 用哪个定时器、模拟量怎么接、六步时序怎么走、EOC 什么时候该高该低 —— 这正是"可套用"的前提：**接口越窄，被替换 / 升级时波及的代码越少。**（十四个例外需要调用者配合：ADC 的 `0xFFFF` 超时哨兵、单键 KEY 的 10ms 调用周期、4 键事件 KEY 的 `elapsed_ms`、2 灯 LED 的掩码位与引脚对应关系、PWM 的微秒脉宽范围、Timer0 三个节拍版的"10ms 节拍数 / 毫秒 / 2ms 节拍数"单位差异（1ms 与 2ms 还同名 `Timer0_TakeTick()`）、Timer1·1ms 的"`EA` 由 main 开 + `Timer1_GetTick()` 是累计值（差值用）"、Timer1·50ms 的"`Timer1_TakeTick()` 返回 50ms 节拍数（×50 才是毫秒）+ `Timer1_Reload()` 会清掉未取走节拍并重启"、Timer1·50µs 的"`EA` 由 main 开 + `Timer1_GetTicks()` 是 8 位 50µs 自由计数（差值窗口 <12.8ms）+ `Timer1_Take50ms()` 会合并错过的 50ms 事件 + 依赖 `Board.h`"、UART 的"`UART_SendByte()` 阻塞约 1ms/字节且依赖 TI 中断（勿在中断 / `EA=0` / `ES=0` 时调用）+ 单字节接收缓冲（约 1.04ms 内取走，否则覆盖）+ `UART_GetByte()` 无条件 `ES=1`"、Counter 的"依赖 `KEY.h`（须 KEY·4键事件版）/ 自备 `Seg.h`（`SEG_DIGITS`）+ `Counter_Init()` 不开 EA（main 开 EA）+ `Counter_Scan()` 每轮主循环传毫秒增量 + `Counter_Clear()` 非 `COUNTER_G1` 一律清组 2 + 999 饱和不回绕"、MatrixKey 的"依赖 Timer1·1ms 版 `Timer1.h`（`Timer1_GetTick()` + `TIMER_TICK_MS`；`Timer1_Init()` 只开 ET1，main 必须 `EA = 1`；50ms / 50µs 头文件缺这两个符号会编译失败）+ 返回电平确认值而非事件（按住持续返回，自己比较前后值判按下/松开）+ 1~16 对应 K0~KF（标签 = 键号 − 1）+ 多键同按只报编号最小者 + P1 整口独占（与 ADC / KEY 电平版 / 单键版硬冲突）+ `DEBOUNCE_MS` 在 `.c` 内"、PCF8591 的"`select` 只取低 2 位 0~3（`PCF8591_CTRL_MASK = 0x03`，越界静默截断）+ 读一次 = 写控制 → 空读丢弃旧值 → 再读新值（阻塞、无超时）+ NACK 时返回 0 必须用 `PCF8591_GetError()` 区分 + 依赖 `<STC15F2K60S2.H>`（非 REGX51 体系；`I2C_SCL`/`I2C_SDA` 引脚宏在 `I2C.h` 默认 `P20`/`P21`，`PCF8591_ADDR_WRITE`/`READ`/`PCF8591_CTRL_MASK` 在 `PCF8591.h`）+ `I2C_DELAY_TIME` 随主频/编译器变化"、DS18B20 的"Convert 后必须应用层等 ≥750ms 再 Read（Read 不转换不等；不等读到 85.0°C 或旧值）+ 无应答/CRC 检查（无传感器常读 -0.0625°C）+ 依赖 `<STC15F2K60S2.H>` 与 `OneWire.h` 的 `ONEWIRE_DQ` 宏（默认 `P14` = P1.4）+ 5 个软件延时只标定 STC15 @11.0592MHz（换晶振/12T 重标）+ 返回 float 引入 C51 浮点库"。）

### 3. 单向依赖

```text
                      ┌──> Delay（服务层）──> Timer1·1ms（硬件层）──> Timer1_Init + 1ms ISR + Timer1_GetTick
                      │        不回调            不认识 Delay；EA 由 main 开
                      ├──> Timer1·50ms（秒表时基）（硬件层）──> Timer1_Init + 50ms ISR + TakeTick / Reload（Init 开 EA）
                      │        三个 Timer1 模块共用 Timer1（中断 3），三选一
                      ├──> Timer1·50µs（ADC 时钟）（硬件层）──> 翻转 ADC_CLK + GetTicks / DelayTicks / Take50ms（ET1，依赖 Board.h）
                      │        与 Timer1·1ms / 50ms 互斥；ADC + Delay 时在此 50µs ISR 里加 ÷20 的 1ms 计数
                      ├──> Timer0节拍（10ms/1ms/2ms 三选一）（硬件层）──> 10ms/1ms/2ms ISR + tick 计数
                      │        供 KEY / 软定时器；与 Music/PWM 争 Timer0
应用层 main.c ────────┼──> KEY（4 键电平版）──> P1.4~P1.7（直接寄存器）
                      │        电平扫描，不认识 Delay，也不认识 main
                      ├──> KEY（单键版）──> P1.0 + 10ms 调用节拍
                      │        定时采样，不依赖 Delay；按住只报一次
                      ├──> KEY（4 键事件版）──> P3.2~P3.5 + 毫秒增量
                      │        时间参数化，不调用定时器；Down/Long/Up 三种事件
                      ├──> LED（16 灯版）──> P0、P2 整口（直接寄存器）
                      │        不认识 KEY，也不认识 main
                      ├──> LED（2 灯版）──> P0.0、P0.3（sbit 逐位）
                      │        只动两个脚，不碰 P0 其他位
                      ├──> Music（服务层）──> Timer0 ISR + P3.7（自带硬件层）
                      │        发声零依赖；只有整曲播放（PlaySong）这一处调 DelayMs
                      ├──> ADC0808（服务层）──> P1、P2.4~P2.7 + Timer1·50µs 模块（时钟＋节拍；与 1ms / 50ms 互斥／可合并）
                      │        不回调；整口读数据，六步时序全部收在模块内
                      ├──> PWM（服务层）──> Timer0 ISR + P3.0（自带硬件层）
                      │        500Hz/1µs；与 Music、Timer0 节拍（10ms/1ms/2ms）共用 Timer0
                      ├──> UART（服务层，自带硬件层）──> P3.0/P3.1 + Timer1 波特率（TR1=1，无 ET1）+ ES 中断
                      │        Timer1 外设被占 → 与 Timer1 三个模块 / Delay / ADC0808 互斥；P3.0 与 PWM 冲突
                      ├──> Counter（服务层，自带硬件层）──> INT0(P3.2/K1) + INT1(P3.3/K2) 下降沿 ISR + BCD 999 饱和
                      │        依赖 KEY·4键事件版 KEY.h（KEY1/KEY2/KEY_DEBOUNCE_MS）+ 自备 Seg.h（SEG_DIGITS）+ 外部毫秒增量；EA 由 main 开
                      ├──> MatrixKey（服务层，自带硬件层）──> P1 整口 4×4 行列扫描（RowPlan）+ Timer1·1ms 的 Timer1_GetTick() / TIMER_TICK_MS
                      │        不回调；节拍戳差值 10ms 非阻塞消抖；EA 由 main 开；与 ADC / KEY 电平版 / 单键版抢 P1，与 Timer1·50ms/50µs/UART 互斥
                      ├──> PCF8591（服务层，真实单片机平台）──> I2C.c/.h（软件 I²C 硬件层：P2.0=SCL / P2.1=SDA，_nop_() 延时，STC15F2K60S2.H）
                      │        PCF8591 → I2C（同目录两层）；不占定时器/中断，阻塞、无超时；NACK 返回 0 + PCF8591_GetError()；与同平台 DS18B20 互不冲突
                      └──> DS18B20（服务层，真实单片机平台）──> OneWire.c/.h（单总线硬件层：ONEWIRE_DQ=P14=P1.4，5 个 @11.0592MHz 延时，STC15F2K60S2.H）+ DS18B20.c/.h（0xCC/0x44/0xBE）
                               Convert() 不等转换、Read() 只读 2 字节返回 float；应用层等 ≥750ms；无应答/CRC 检查；不占定时器/中断；与同平台 PCF8591 互不冲突
```

下层永远不知道上层的存在。因此同一个 `Timer1_GetTick()`（Timer1·1ms 模块）可以同时喂给 Delay、按键延时判定、矩阵键盘 MatrixKey（节拍戳判稳）、软定时器、串口超时等任意多个软件模块（前提是只保留一个 Timer1 ISR）；`KEY` 的三个版本、`LED` 的两个版本也可以被任意业务调用，且**删掉 Delay 模块，KEY、LED 照常工作**（4 键电平版只是失去消抖手段，两个事件版本本来就不依赖它；LED 也不依赖它），`Music` 的单音发声也照常 —— 只有 `Music_PlaySong()` 这一处会失效，因为它的乐句节奏要靠 `DelayMs()` 打拍子。

注意：**依赖单向不等于资源不打架**。`ADC0808` 与 `KEY` 都"不认识对方"，却同时伸向 P1.0 / P1.4~P1.7（4 键事件版在 P3.2~P3.5，不冲突）；`ADC0808` 与 `LED` 也互不相识，却都要用 P2.4~P2.7；`ADC0808` / `KEY`（P1 两版）与 `MatrixKey`（P1 整口）更是互不认识却共用同一个 8 位口。分层解决的是"代码耦合"，引脚与定时器的**物理冲突**只能靠资源表和让位方案解决 —— 见「硬件资源速记」的冲突表（仿真平台）；真实单片机平台的 PCF8591/DS18B20 是同一 CT107D 实板上的两个模块，彼此不冲突，也不参与仿真平台的冲突表。

### 4. 厚模块 vs 薄模块：允许合并层次

| | **Delay**（厚模块） | **Timer0·10ms**（硬件层） | **Timer0·1ms**（硬件层） | **Timer0·2ms**（硬件层） | **Timer1·1ms**（硬件层） | **Timer1·50ms**（硬件层） | **Timer1·50µs**（硬件层） | **KEY·4键电平**（薄模块） | **KEY·单键**（薄 · 有状态） | **KEY·4键事件**（中厚 · 事件） | **LED·16灯**（薄模块） | **LED·2灯**（薄模块） | **Music**（中厚模块） | **ADC0808**（中厚 · 时序型） | **PWM**（中厚 · 自带硬件） | **UART**（中厚 · 自带硬件） | **Counter**（中厚 · 自带硬件 · 外部中断） | **MatrixKey**（中厚 · 自带硬件 · 矩阵键盘） | **PCF8591**（中厚 · 软件 I²C + 8 位 ADC） | **DS18B20**（中厚 · 单总线 + 浮点换算） |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 是否依赖其他模块 | 是，依赖 Timer1 节拍 | 否 | 否 | 否 | 否 | 否 | 否（需 `Board.h`） | 否，自给自足 | 否，但需 10ms 调用节拍 | 否，但需 `elapsed_ms` 时基 | 否，自给自足 | 否，自给自足 | 是，仅 `PlaySong` 依赖 Delay | 是，Timer1（节拍 + 时钟），且时钟必须由 ISR 翻转引脚 | 否（自带 Timer0.c/h；需 `Board.h`） | 否（自带 Timer1 波特率 + ES ISR；仅 `REGX51.H`；P3.0/P3.1 固定） | 是，复用 KEY·4键事件版 `KEY.h`（`KEY1/KEY2/KEY_DEBOUNCE_MS`）+ 自备 `Seg.h`（`SEG_DIGITS`），且需外部毫秒增量 | 是，Timer1·1ms 的 `Timer1.h`（`Timer1_GetTick` + `TIMER_TICK_MS`；50ms/50µs 头文件缺这两个符号） | 否（自带 `I2C.c/.h` 通用软件 I²C 层；仅 `<STC15F2K60S2.H>` + `<intrins.h>` / 同目录 `I2C.h`、`PCF8591.h`） | 否（自带 `OneWire.c/.h` 通用单总线层；仅 `<STC15F2K60S2.H>` + `"intrins.h"` / 同目录 `OneWire.h`、`DS18B20.h`） |
| 是否操作寄存器 | **完全不操作**（纯算法） | 配 TMOD/TH0/TL0/ET0/EA | 配 TMOD/TH0/TL0/ET0/EA | 配 TMOD/TH0/TL0/ET0/EA（**源码漏方式位，需补**） | 配 TMOD/TH1/TL1/ET1/TR1（不碰 EA） | 配 TMOD/TH1/TL1/ET1/TR1/EA（Reload 停表/清节拍/重装） | 配 TMOD/TH1/TL1/ET1/PT1/TR1 + 翻转 `ADC_CLK`（不碰 EA，ISR `using 2`） | 直接读 `P1_4~P1_7` | 读 `P1_0`（`sbit`） | 读 `P3_2~P3_5` | 直接写 `P0`、`P2` 整口 | 直接写 `P0_0` / `P0_3`（`sbit`） | 自带 TMOD 配置 + Timer0 ISR + `P3_7` 翻转 | 整口读 `P1` + 写 `P2_4~P2_7`；引脚宏全在 `Board.h` | 配 TMOD/TH0/TL0/PT0 + 翻转 `P3_0` | 配 TMOD/TH1/TL1/SCON/PCON + 读写 SBUF；ISR 处理 RI/TI | 配 IT0/IT1/EX0/EX1（不碰 EA）+ 读 `KEY1`/`KEY2` 电平；INT0/INT1 两个 ISR 各 `Inc()` + 锁定 | 写 `P1` 整口（`RowPlan` 逐行拉低）+ 读 `P1` 低 4 位列线；不碰定时器 / 中断寄存器 | bit-bang `P2.0`(SCL)/`P2.1`(SDA)（`I2C_SCL`/`I2C_SDA` 宏，默认 `P20`/`P21`）+ `_nop_()` 延时；不碰定时器 / 中断寄存器 | 读/写 `P1.4`（`ONEWIRE_DQ` 宏默认 `P14`）；`_nop_()` 延时；不碰定时器 / 中断寄存器 |
| 硬件绑定点 | 收敛在 `Timer1_GetTick()` 这一个函数名 | 收敛在重装宏 + 一个 ISR | 收敛在重装宏 + 一个 ISR + 取走清零 | 收敛在重装宏 + 一个 ISR + 取走清零（`EA` 直接置位） | 收敛在重装宏 + 一个 ISR + 累计快照（保存/恢复 EA） | 收敛在重装宏 + 一个 ISR + 取走清零 / Reload 对齐 | 收敛在 `Board.h` 的 `FOSC_HZ` / `ADC_CLK` + 重装宏 + 一个 ISR | 收敛在顶部 4 行 `#define` | 收敛在 1 行 `sbit` + 1 个消抖次数宏 | 收敛在 4 行 `#define` + 3 个时间/键数宏 | 收敛在两张图案表 + 函数内两行赋值 | 收敛在 2 行 `sbit` + 2 个掩码宏 | 收敛在 `SPEAKER` 宏 + 初值表 + 一个 ISR | 收敛在 `Board.h` 的 5 行宏 + 六步时序 | 收敛在 `Board.h` 的 `PWM_OUT` + 周期宏 + 一个 ISR | 收敛在 P3.0/P3.1（硬件 UART 固定）+ TH1_RELOAD 宏 + 一个 ISR | 收敛在 `KEY.h` 的 `KEY1`/`KEY2` + `KEY_DEBOUNCE_MS` + `Seg.h` 的 `SEG_DIGITS` + 两个 ISR | 收敛在 `RowPlan[4]` 行掩码表 + `COL_MASK` + `P1`（硬编码，无 `Board.h` 宏） | 收敛在 `I2C.h` 的 `I2C_SCL`/`I2C_SDA` 引脚宏（默认 `P20`/`P21`）+ `PCF8591.h` 的 `PCF8591_ADDR_WRITE`/`PCF8591_ADDR_READ`/`PCF8591_CTRL_MASK` 协议宏 | 收敛在 `OneWire.h` 的 `ONEWIRE_DQ` 宏（默认 `P14`）+ `OneWire.c` 5 个 `@11.0592MHz` 延时 + `DS18B20.h` 3 个命令宏 |
| 分层是否完整 | 服务层 / 硬件层严格分离 | 纯硬件层（无业务、无状态机） | 纯硬件层（无业务、无状态机） | 纯硬件层（无业务、无状态机） | 纯硬件层（无业务、无状态机） | 纯硬件层（无业务、无状态机） | 纯硬件层（无业务、无状态机） | 两层合并（模块太薄，分开反而累赘） | 两层合并，但保留 2B 状态（`stable_cnt` / `pressed`） | 两层合并，保留约 27B 状态 + 3 个事件位图 | 两层合并，且多一层"数据表"间接 | 两层合并，无状态 | 服务层 + 自带硬件层（有状态、有 ISR，不宜再拆） | 服务层 + 外部硬件层（Timer1 ISR 供时钟），契约写在 `.h`、时序写在 README | 服务层 + 自带硬件层（Timer0 初始化 + 边沿 ISR，高优先级） | 服务层 + 自带硬件层（有状态 3B；单字节接收缓冲 + 阻塞发送） | 服务层 + 自带硬件层（有状态约 12B；ISR 只管计数锁定，`Counter_Scan` 管复臂，`Counter_Get` 关中断取快照） | 服务层 + 自带硬件层（4×4 扫描 + 节拍戳非阻塞消抖；约 4B 静态 RAM + 4B `code` 行表） | 两层：`I2C.c/.h` 软件 I²C 硬件层 + `PCF8591.c/.h` 器件驱动（1B 错误标志）；阻塞、无超时 | 两层：`OneWire.c/.h` 单总线时序层 + `DS18B20.c/.h` 器件协议（Convert/Read，float 换算）；阻塞、无应答/CRC 检查 |

`Timer0.c`（10ms 版）、`Timer0.c`（1ms 版）与 `Timer0.c`（2ms 版）是仓库里三个**纯时基模块**：不占 I/O、不做业务——10ms 版返回 10ms 节拍数（11.0592MHz，8 位计数，配单键 KEY）；1ms 版直接返回毫秒（12MHz，16 位取走清零，配 4 键事件 KEY）；2ms 版返回 2ms 节拍数（12MHz，16 位取走清零，毫秒 = 返回值 × 2；与 1ms 版同名 `Timer0_TakeTick()`，且源码漏 `TMOD |= 0x01`、移植前必补）。它们补上了 KEY 注释里一直提到的"Timer0 10ms/1ms/2ms 模块"，也把 Timer0 的争用摆到明面上——**三个节拍变体三选一，再与 Music/PWM（二者不同时用）二选一**。详见 [Timer0·10ms README](./Timer0模块_11.0592MHz_10ms节拍/README.md)、[Timer0·1ms README](./Timer0模块_12MHz_1ms节拍/README.md) 与 [Timer0·2ms README](./Timer0模块_12MHz_2ms节拍/README.md)。

`Timer1.c`（Timer1·1ms 模块）是 Timer1 上的纯时基模块，也是 Delay 的原生节拍源：**只读累计值、不清零**（`Timer1_GetTick()`），正好配合 Delay 的差值法——与 Timer0 三个节拍模块的"取走清零 / 差值计数"形成对照。两个细节值得记：`Timer1_Init()` 只开 ET1、**EA 明确留给 main**（忘开 EA 就死等）；`Timer1_GetTick()` 的原子保护用"先存后恢复 EA"，即使从别的 ISR 里调用也不会误开总中断。它与 Timer1·50ms、Timer1·50µs 两个模块（三者同名文件 / 同 `Timer1_Init()` / 同 ISR）共用中断号 3：同一工程三选一；要同时用 ADC 与 Delay，就按 [ADC README](./ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md) 步骤 1 在 Timer1·50µs 的 50µs ISR 里加 ÷20 的 1ms 计数并补 `Timer1_GetTick()`。详见 [Timer1·1ms README](./Timer1模块_12MHz_1ms节拍/README.md)。

`Timer1.c`（Timer1·50ms 模块）是同一个外设的另一种节拍变体，也是仓库里粒度最粗（50ms、20 次/秒）的纯时基模块：取走清零 + `Timer1_Reload()` 停表→清节拍→重装→起表，为秒表 / 粗节拍显示而生（1s = 20 tick）；`Timer1_Init()` 连 ET1 + EA 一起开，`Reload()` / `TakeTick()` 都用保存/恢复 EA。它和 Timer1·1ms、Timer1·50µs 两个模块同名 `Timer1.c/.h`、`Timer1_Init()`、同中断 3——同名不同语义（1ms 累计只读、只开 ET1；50µs 是 ADC 时钟 + 8 位 50µs 计数，也只开 ET1 但依赖 `Board.h`；本模块取走清零 50ms 节拍且 Init 开 EA），三选一。详见 [Timer1·50ms README](./Timer1模块_12MHz_50ms节拍/README.md)。

`Timer1.c`（Timer1·50µs 模块）是 Timer1 上的第三个互斥模块，也是 ADC0808 的原生硬件层：**方式 2（8 位自动重装）、50µs 中断**，ISR 每 50µs 翻转一次 `ADC_CLK`（10kHz）、维护 8 位 50µs 自由计数（`Timer1_GetTicks()`，12.8ms 回绕）并把 1000 次分频成 50ms 事件（`Timer1_Take50ms()`，8 位计数差值、会合并、约 12.8s 回绕）；`Timer1_Init()` 只开 ET1（EA 由 main 开）、`PT1 = 0` 低优先级让 PWM 可抢占、ISR 用 `using 2` 占 8B 寄存器组 RAM；依赖 `Board.h` 的 `FOSC_HZ` / `ADC_CLK`。它和 Timer1·1ms / 50ms 同名 `Timer1.c/.h`、`Timer1_Init()`、同 ISR——尤其注意 `Timer1_GetTick()`（1ms 版，16 位累计毫秒）与 `Timer1_GetTicks()`（本模块，8 位 50µs 自由计数）只差一个字母。详见 [Timer1·50µs README](./Timer1模块_12MHz_50us节拍_10kHzADC时钟/README.md)。

`KEY.c`（4 键电平版）同时扮演服务层和硬件层，按纯粹的分层原则它应该再拆一层（例如 `GPIO_ReadPort1()`）。但对于只有十几行、没有初始化、没有状态的模块，**强行拆层只会增加文件数量，不会增加可维护性**。判断标准是：*硬件绑定点是否收敛在一处、是否能一眼改完*。模块变厚（要加消抖、边沿检测、矩阵扫描）时，再把引脚读写下沉到独立的 GPIO 层也不迟 —— 详见 [KEY README 的扩展路线](./KEY模块_P1.4~P1.7_按下为低/README.md)。

`KEY.c`（单键版）是同一个外设的另一种模块形态：**有状态、时间驱动**。它把消抖从调用者的 `DelayMs` 里搬进模块内部的连续采样计数，把"按下"从电平翻译成一次性事件。代价是**调用契约变严** —— 必须每 10ms 调一次，周期变了消抖时间就变。它也是仓库里第一个"行为依赖调用节拍"的模块：接口没变复杂，但对调用时机提出了硬要求 —— 详见 [KEY 单键 README](./KEY模块_P1.0_单键定时消抖事件/README.md)。

`KEY.c`（4 键事件版）是第三个 KEY 形态，也是仓库里第一个**时间参数化**模块：它不规定调用周期，只要求调用者把"经过了多少毫秒"传进来。消抖/长按以毫秒累积，所以主循环快慢变化不会改变"毫秒数"（精度随周期，误差上限一个周期）；代价是调用者要提供 `elapsed_ms`（原生 `Timer0_TakeTicks() × 10`），并且事件读取要按 Down/Long/Up 分别处理。它还把 KEY 从 P1 挪到 P3.2~P3.5，第一次让 KEY 与 ADC 的 P1 总线不再冲突 —— 详见 [KEY 4键事件 README](./KEY模块_P3.2~P3.5_4键定时消抖事件/README.md)。

`LED.c`（16 灯版）是薄模块的另一种形态：它把"新图案"从**改代码**变成**改数据** —— 显示逻辑（两行整口赋值）永远不变，图案全部长在两张 `code` 表里，加一种图案只是表尾各添一个字节。数据驱动让"薄"和"可扩展"不再矛盾，越界保护则收敛成统一出口（越界一律回退全灭）—— 详见 [LED README](./LED模块_P0P2_低电平点亮/README.md)。

`LED.c`（2 灯版）是同一个外设的另一种薄形态：两个 `sbit`、一个掩码，只动 P0.0/P0.3。掩码是逻辑通道号（bit1→P0.3），不是端口位号；换引脚只改 `sbit`，换通道只改宏。它和 16 灯版共用 `LED.c/.h` 与 `__LED_H__`，二选一 —— 详见 [LED 2灯 README](./LED模块_P0.0P0.3_位掩码低电平点亮/README.md)。

`Music.c` 是仓库里第一个**自带硬件配置层**的模块：初始化（`Music_Init()`）与中断服务（Timer0 ISR）收在模块内部，不再要求使用者自备一个"定时器文件"。它同时是第一个**服务层依赖服务层**的模块 —— 但依赖被刻意压到最小：发声本体 `Music_Note()` 零依赖，摘掉 Delay 只损失"整曲播放"一个能力 —— 详见 [Music README](./Music模块_P3.7扬声器_12MHz方波发声/README.md)。

`ADC0808.c` 是仓库里第一个**时序型中厚模块**：没有自己的 ISR、也不保存状态，但一次读取要走六步硬件时序、两个超时窗口，代码量与"薄模块"已不在一个量级。它第一次把**板级配置**从模块里抽出来 —— `Board.h` 集中定义晶振与全部引脚，模块 `.c` 只引用宏、不写裸引脚；也第一次**必须与外部硬件层协同**（Timer1 ISR 每 50µs 翻转 P2.4 供时钟）：能用 `.h` 说清的契约写进 `.h`，时序细节写进 README 的移植步骤 —— 详见 [ADC README](./ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md)。

`PWM.c` 是仓库里第二个**自带硬件配置层**的模块（Timer0 初始化 + 边沿 ISR 都在模块内），也是第一个**高优先级中断**、第一个**微秒级输出**。它把"软件 PWM 分辨率不够"翻了过来：中断只发生在边沿，分辨率由 16 位计数决定，500Hz 下仍有 2000 级。代价是 **Timer0 独占**和 **P3.0 下载脚冲突** —— 详见 [PWM README](./PWM模块_P3.0_500Hz_1us分辨率/README.md)。

`UART.c` 是仓库里第一个**通信外设模块**，也是第一个把 **Timer1 当波特率发生器（而不是节拍中断）** 用的模块：硬件 UART 方式 1、11.0592MHz 下 9600bps（`SMOD = 0`、`TH1 = 0xFD` 整除）、ES 中断同时处理 RI/TI——接收进 1 字节缓冲 `RxData` + `RxFlag`，发送靠 `TxBusy` 握手阻塞等 TI 清标志。它的分层是"服务层 + 自带硬件层"：`UART_Init()` 一家配完 `TMOD/TH1/TL1/SCON/PCON/TR1/ES/EA`，不依赖 `Board.h`，只包含 `<REGX51.H>`。三个代价要记牢：**晶振必须 11.0592MHz**（12MHz 跑 9600 偏 +8.5%，`#error` 拦不住）、**Timer1 被独占**（与 Timer1 三个节拍模块 / Delay / ADC0808 互斥，虽然它没开 ET1）、**接收只有 1 字节缓冲**（约 1.04ms 必须取走，否则静默覆盖）。详见 [UART README](./UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发/README.md)。

`Counter.c` 是仓库里第一个**外部中断型**中厚模块，也是第一个**依赖另一个模块的 `.h` 宏 + 尚未入库的外部头文件**的模块：`Counter_Init()` 只配置 `IT0/IT1/EX0/EX1`、**不开 EA**；INT0/INT1 下降沿 ISR 只在 `armed` 时 `Inc()` 一次便锁定，`Counter_Scan(elapsed_ms)` 等引脚释放稳定 `KEY_DEBOUNCE_MS`（复用 4 键事件版 `KEY.h` 的 10ms）才复臂——"中断只管数、主循环只管复臂"把消抖拆成两半；BCD 逐位进位、满 999 饱和不回绕，`Counter_Get()` 保存/恢复 EA 取两组原子快照。它**不占定时器**（只占外部中断 0/2），却把 `EA=1`、`KEY.h`（必须 4 键事件版）、`Seg.h`（`SEG_DIGITS`，本仓库没有）和毫秒增量四件事留给调用者。详见 [Counter README](./计数模块_INT0INT1_下降沿计数_999饱和/README.md)。

`MatrixKey.c` 是仓库里第一个**矩阵键盘**模块，也是第一个**用一个 8 位口分时复用读出 16 键**的输入模块：`P1` 整口按行写 `RowPlan`（`0xEF/0xDF/0xBF/0x7F`）逐行拉低，读回低 4 位列线判断键号 `r*4+c+1`（1~16 ↔ K0~KF，标签 = 键号 − 1）；消抖不调用 `DelayMs`、不占中断，只借 `Timer1_GetTick()` 的累计节拍戳与 `TIMER_TICK_MS` 把 10ms 折算成 `DEBOUNCE_TICKS`，原始键号一变就重置 `stable_since`，稳定满 10ms 才更新 `stable_code`——"主循环轮询 + 节拍戳"让消抖完全非阻塞，代价是返回的是电平确认值（按住持续返回）而不是事件、多键只取最小编号。它没有走 `Board.h`（`P1` / `RowPlan` / `COL_MASK` 硬编码），且把 P1 整口、Timer1·1ms（`Timer1_GetTick()` + `TIMER_TICK_MS`）和 `EA = 1` 三件事同时摆上桌面：与 ADC0808 / KEY·4键电平 / KEY·单键 抢 P1，与 Timer1·50ms / 50µs / UART 抢 Timer1 头文件。详见 [MatrixKey README](./矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖/README.md)。

`PCF8591.c`（与 `I2C.c`）是仓库里**第二个 ADC 模块**、**第一个 I²C 器件驱动**，也是**第一个 STC15F2K60S2 专用模块**：`I2C.c/.h` 把软件 I²C 的 Start / Stop / SendByte / ReceiveByte / SendAck / ReceiveAck 收成通用硬件层（`I2C.h` 的 `I2C_SCL`/`I2C_SDA` 宏默认 `P20`/`P21` = P2.0/P2.1，换脚只改两行；`_nop_()` 软件延时 `I2C_DELAY_TIME=10`，无定时器/中断），`PCF8591.c/.h` 在其上实现器件协议——地址宏 `PCF8591_ADDR_WRITE`/`PCF8591_ADDR_READ`（默认 0x90/0x91，A2~A0=000）、控制字节 `select & PCF8591_CTRL_MASK`（0x03）选 4 路单端通道、按 PCF8591 "读周期首字节为旧值"的特性走"写控制 → 空读丢弃 → 再读新值"三步，NACK 时置 1B 错误标志并返回 0（必须用 `PCF8591_GetError()` 与有效 0 区分）。它**不占定时器和中断**、只占 P2.0/P2.1，属**真实单片机平台（STC15F2K60S2 / CT107D 实板）**：与同平台 DS18B20（P1.4）互不冲突、可同场；与 REGX51.H 仿真平台模块不在同一环境。它直接 `#include <STC15F2K60S2.H>`（非 `REGX51.H` 体系），只有跨平台迁移到经典 51 时才需改头文件、把 `I2C.h` 的 `I2C_SCL`/`I2C_SDA` 宏值改为 `P2_0`/`P2_1` 并按 12T 重算延时。详见 [PCF8591 README](./ADC模块_PCF8591_P2.0SCL_P2.1SDA_I2C_8位采样/README.md)。

`DS18B20.c`（与 `OneWire.c`）是仓库里**第一个单总线器件模块**、**第一个温度传感器模块**、**第二个 STC15F2K60S2 专用模块**：`OneWire.c/.h` 用 5 个固定延时函数（`Delay500us/70us/10us/50us/5us`，全部注释 `@11.0592MHz`）拼出 1-Wire 复位/写位/读位，`OneWire.h` 用一行 `ONEWIRE_DQ` 宏（默认 `P14` = P1.4）收引脚；`DS18B20.c/.h` 用命令宏 `0xCC/0x44/0xBE` 实现 `DS18B20_Convert()`（发 Skip ROM + Convert T，立即返回）与 `DS18B20_Read()`（发 Skip ROM + Read Scratchpad，读前 2 字节并返回 `temp/16.0` 的 `float` °C，0.0625°C/LSB，-55~+125°C）。它**不占定时器/中断**、只占 P1.4；三个诚实边界：**Convert 与 Read 分离，读数前应用层必须等 ≥750ms（Read 不转换不等，不等读 85.0°C/旧值）**、**无应答/CRC 检查（无传感器常读 -0.0625°C）且 `float` 引入 C51 浮点库**、**STC15 头文件 + 5 个 @11.0592MHz 延时（换晶振/12T 要重标）**；同属真实单片机平台（CT107D 实板）的 PCF8591（P2.0/P2.1）与它互不冲突、可同场，与 REGX51.H 仿真平台模块不在同一环境。详见 [DS18B20 README](./DS18B20模块_CT107D_P1.4_单总线测温/README.md)。

---

## 二、模块组合：两个典型 main.c

### 场景 1：按键切图案（Delay + KEY + LED）

```c
#include <REGX52.H>
#include "Timer1.h"
#include "Delay.h"
#include "KEY.h"
#include "LED.h"

void main()
{
    unsigned char key;
    unsigned char pat = LED_PAT_ON;

    Timer1_Init();          // 启动 Timer1 1ms 节拍（Timer1·1ms 模块只开 ET1，不碰 EA）
    EA = 1;                 // ★ 总中断由 main 打开；漏了这行 tick 不走、DelayMs 永不返回
    LED_SetPattern(pat);    // 开机先给一个确定画面（P0 记得接上拉排阻）
    while (1)
    {
        key = Key();        // 扫一次按键：0=无键，1~4=键号
        if (key != 0)
        {
            DelayMs(20);    // 消抖：跨过机械触点的抖动窗口
            if (Key() == key)   // 复查：20ms 后仍是同一个键才算真按下
            {
                pat = (unsigned char)((pat + 1) % LED_PAT_NUM); // 切到下一个图案
                LED_SetPattern(pat);   // KEY 负责输入，LED 负责输出，main 只做翻译
                while (Key() != 0); // 等松手，避免一次按下被重复计数
                DelayMs(20);        // 松手也抖，同样消抖一次
            }
        }
    }
}
```

> 这段代码演示的是**最朴素的阻塞式按键处理**，胜在直观。它会占用 CPU（`while(Key()!=0)` 期间主循环停摆），
> 若主循环还要刷数码管 / 跑串口，请改用非阻塞扫描，见 [Delay README 的 DelayCheck()](./Delay模块_Timer1节拍驱动_差值毫秒延时/README.md) 与 [KEY README 的非阻塞定时扫描](./KEY模块_P1.4~P1.7_按下为低/README.md)
> （刷数码管前记得先解决 P0/P2 与 LED 模块的端口冲突，见 [LED README「扩展路线 · 端口让位」](./LED模块_P0P2_低电平点亮/README.md)）。

硬件上：KEY 占 P1.4~P1.7，LED 占 P0、P2 两个整口（P0 需上拉排阻），Delay 靠 Timer1·1ms 模块出 1ms 节拍（记得 main 里 `EA = 1`）—— 三个模块拼在一起仍无资源竞争。

### 场景 2：四个键当琴键（KEY + Music）

```c
#include <REGX52.H>
#include "KEY.h"
#include "Music.h"

void main()
{
    unsigned char key;

    Music_Init();       // Timer0 方波发声初始化（模式 1、开 ET0）
    EA = 1;             // 总中断：Music.h 注释写明由 main 打开
    while (1)
    {
        key = Key();        // 0=无键，1~4=键号
        if (key != 0)
            Music_Note(key);    // KEY1~KEY4 = do re mi fa，按下即响
        else
            Music_Note(0);      // 松手即停
    }
}
```

> 这个 demo 只用了两个模块 —— 组合本来就是随取随用的。值得留意的是它**连消抖都省了**：
> `Music_Note()` 对"重复发同一个音"是幂等的（音阶没变就不重启波形），按键抖动、反复调用
> 都不会改变听感。想后台循环放歌、播放期间还能扫按键，见
> [Music README 的非阻塞点歌](./Music模块_P3.7扬声器_12MHz方波发声/README.md)；
> Delay + KEY + LED + Music 四模块同场时，Timer0 归 Music、Timer1 归 Delay 节拍，互不相干。

---

## 三、贡献模板的规范（供后续新增模块参考）

- 一个模块一个目录：一对或多对 `.c/.h` **+ 一份模块级 `README.md`**（写清实现解析、移植指南、扩展路线、资源占用、使用边界，可参照现有二十个模块目录的 README —— KEY 三个、LED 两个、Timer0 节拍三个互斥变体、Timer1 节拍三个互斥变体、UART 一个、计数一个、矩阵键盘一个、PCF8591 一个、DS18B20 一个；PCF8591 把通用软件 I²C 拆成 `I2C.c/.h` + 器件驱动 `PCF8591.c/.h` 两对文件，DS18B20 把单总线拆成 `OneWire.c/.h` + 器件驱动 `DS18B20.c/.h` 两对文件）；
- 目录名沿用 `功能_外设或引脚_特性` 格式；
- `.h` 中写清**前置条件**（如"须先 Init"、"EA 由 main 开"）、**资源占用**与**调用周期**（如单键 KEY 的"每 10ms 调一次"）；
- **硬件绑定点必须收敛**：要么只出现在硬件配置层（如 Delay 只认 `Timer1_GetTick()` 一个函数名），要么集中在文件顶部连续的几行 `#define`（如 KEY 的 4 行引脚定义）、一两处数据表 + 赋值（如 LED 的两张图案表 + 两行整口写）、一张初值表 + 一个自带 ISR（如 Music 的 `SPEAKER` 宏 + `NoteReload` 表）、1~2 行 `sbit`（如单键 KEY 的 P1.0 / 2 灯 LED 的 P0.0+P0.3），或收进板级配置头 `Board.h`（如 ADC 的 5 行引脚宏，模块与 Timer1 ISR 共用同一份定义）；服务层其余代码不得出现寄存器名；
- **同一外设的多个变体必须声明互斥**：如 KEY 的 4 键电平版 / 单键版 / 4 键事件版共用 `KEY.c/.h` 与 `__KEY_H__`，LED 的 16 灯版 / 2 灯版共用 `LED.c/.h` 与 `__LED_H__`；同一工程只能各选一个，要共存必须先重命名文件与保护宏。变体不是"多一个模块"，是"同一模块的另一种取舍"；
- **一个定时器只能有一个硬件层主人**：Timer0 有三个节拍变体（10ms / 1ms / 2ms）+ Music + PWM 五个实现，都实现 Timer0 初始化 + ISR（PWM 与三个节拍模块都自带同名 `Timer0.c/.h`；1ms 与 2ms 还同名 `Timer0_TakeTick()`、单位不同），同一工程不能同时编译两个 Timer0 ISR；三个节拍变体本身三选一，Music 与 PWM 不同时用，所以任一时刻只需在"节拍（10ms / 1ms / 2ms 三选一）"与"Music/PWM 之一"之间二选一。两个模块都"自带硬件层"时，冲突不再只是引脚，而是**中断向量**；**Timer1 同理**：Timer1·1ms（累计毫秒、只开 ET1、仅 `REGX51.H`）、Timer1·50ms（取走 50ms + Reload、Init 开 EA、仅 `REGX51.H`）、Timer1·50µs（方式 2 50µs、ISR 翻转 `ADC_CLK` + `GetTicks` / `DelayTicks` / `Take50ms`、只开 ET1、依赖 `Board.h`）三者同名 `Timer1.c/.h` / `Timer1_Init()` / `Timer1_Routine` 中断 3，同一工程只能有一个 Timer1 ISR；要 ADC 与 1ms / 50ms 共存时在 50µs ISR 里加 ÷20 的 1ms 计数（50ms 已有 ÷1000，见 ADC README 步骤 1）。**UART 的波特率发生器也占 Timer1**：它只开 `TR1`、不开 ET1（方式 2 自动重装，无 Timer1 中断），但仍独占 Timer1 的 `TMOD/TH1/TL1/TR1`，与上述三个节拍模块、Delay、ADC0808、矩阵键盘 MatrixKey 互斥；要同场只能把波特率改到 Timer2；**矩阵键盘 MatrixKey 不自带硬件层，但硬依赖 Timer1·1ms 版 `Timer1.h` 的 `Timer1_GetTick()` + `TIMER_TICK_MS`**（50ms / 50µs 头文件缺这两个符号，换不了头文件就换不了模块）；**外部中断同理**：INT0/INT1（P3.2/P3.3）按硬件固定，被 KEY·4键事件版的 K1/K2 与 Counter 共用——二者是协同（同一组按键既被 `Key_Scan()` 扫也被下降沿计数），Counter 直接复用该版 `KEY.h` 的 `KEY1/KEY2/KEY_DEBOUNCE_MS`，不额外占脚；
- **依赖其它模块头文件 / 外部头文件的模块要把来源和开关分界写清**：如 Counter 复用 KEY·4键事件版的 `KEY.h`（`KEY1/KEY2/KEY_DEBOUNCE_MS`），另需自备 `Seg.h`（`SEG_DIGITS`）；`Counter_Init()` 只开 EX0/EX1、`EA = 1` 留给 main，`elapsed_ms` 由调用者按毫秒传入——这类前置条件必须写进 `.h` 与 README；又如 MatrixKey 依赖 Timer1·1ms 版 `Timer1.h`（`Timer1_GetTick()` + `TIMER_TICK_MS`；`Timer1_Init()` 只开 ET1，main 必须 `EA = 1`），且键号 1~16 对应 K0~KF（标签 = 键号 − 1）、返回的是电平确认值而非事件——这些也都写进了 `.h` 注释与 README；又如 PCF8591 模块面向 STC15F2K60S2（`<STC15F2K60S2.H>` + `<intrins.h>`，非 `REGX51.H` 体系），引脚宏 `I2C_SCL`/`I2C_SDA`（默认 `P20`/`P21`）在 `I2C.h`、地址/掩码宏在 `PCF8591.h`（仍无 `Board.h`），NACK 返回 0 必须配 `PCF8591_GetError()` 区分，`I2C_DELAY_TIME` 依赖主频/编译——这些也都写进了 README；又如 DS18B20 模块面向 STC15F2K60S2（`<STC15F2K60S2.H>` + `"intrins.h"`，非 `REGX51.H` 体系），`OneWire.h` 的 `ONEWIRE_DQ` 宏默认 `P14`（P1.4），5 个软件延时只标定 @11.0592MHz，`DS18B20_Convert()` 后必须应用层等 ≥750ms 再 `DS18B20_Read()`，且无应答/CRC 检查、返回 `float`——这些也都写进了 README；
- **软件时序延时必须标明标定条件**：像 `OneWire.c` 五个 `Delay*()` 函数注释 `@11.0592MHz`，换晶振/换 12T 芯片必须重新标定（或改用定时器延时）；PWM 的 1µs 分辨率、I²C 的 `I2C_DELAY_TIME`、Timer0/1 的重装值也都要在 README 写清主频/内核前提；
- **中断只做最短的事**：像 Counter 的 INT0/INT1 ISR 只 `Inc()` + 锁定，消抖复臂留给主循环 `Counter_Scan()`；占用外部中断（EX0/EX1、向量 0x03/0x13）的模块也要在资源表登记；
- **有状态的模块要把状态和契约写清**：`static` 变量多少字节、谁在什么时候调用、调用周期变了会怎样（单键版看调用周期，4 键事件版看 `elapsed_ms` 语义）；
- **事件型模块要写清事件语义**：有几种事件、读取是否清除、多事件同时发生怎么取、未读会不会丢 / 合并（4 键事件版就是典型）；
- **跨文件共用的硬件信号要写成契约**：像 `ADC_CLK` 这样"模块用它、定时器 ISR 翻转它"的信号，引脚宏进 `Board.h`、时序要求进 README 的移植步骤，不能只活在某一处注释里；
- 模块足够薄时（无初始化、无状态、十几行），允许服务层与硬件层合并，不必强行拆分 —— 判据是"改起来是否一目了然"；
- 每个模块的 README 必须附带一节"改哪里能得到什么"的移植 / 扩展说明；
- 新增模块后，同步更新**本文件**的模块索引、目录结构、TL;DR 表与硬件资源速记；**同平台内与既有模块的引脚 / 定时器冲突必须显式登记**（宁可写清"要先让位"，不要假装能共存）；真实单片机平台与仿真平台分属两套环境，**不登记跨平台冲突**，只保留跨平台迁移说明。

### 建议的后续模块

| 模块 | 目录名建议 | 占用的新资源 |
|------|-----------|-------------|
| 数码管动态扫描 | `Nixie模块_P0段选_P2位选_Timer0扫描` | P0、P2、Timer0（**P0/P2 被 LED 占用、P2.4~P2.7 又被 ADC 占用、Timer0 被节拍模块 / Music / PWM 占用，四处都得让位**：LED 缩口/换口见 LED README「扩展路线 · 端口让位」，ADC 控制脚按 ADC README 步骤 2 迁走，Timer0 可改 Timer2 扫描或让占 Timer0 的模块迁走）；Counter 已依赖它的 `Seg.h`（`SEG_DIGITS` = 每组位数，3 位 → 999 饱和） |
| AT24C02 EEPROM（复用现有 I²C 层） | `AT24C02模块_I2C复用_EEPROM读写` | 复用 PCF8591 目录下的通用软件 I²C（`I2C.c/.h`，P2.0/P2.1，STC15F2K60S2 头文件，真实单片机平台/CT107D 实板）；只需新增 EEPROM 器件驱动（页写 / 随机读 / ACK 轮询）；与 PCF8591 共用同一总线时注意多器件地址与上拉；不参与仿真平台冲突对比 |
| PCF8591 DAC 输出 / 差分输入 | `ADC模块_PCF8591_DAC输出_差分输入` | 复用 PCF8591 与 I2C 层，不新占引脚；控制字节 D6=1 使能 DAC + 写 D/A 寄存器，D5D4≠00 切换差分/混合输入（见 PCF8591 README「扩展路线」5.2 / 5.3） |
| DS18B20 扩展（多传感器 / 非阻塞） | `DS18B20模块_多路搜索_非阻塞测温` | 复用 OneWire/DS18B20 层与 P1.4；当前只支持单传感器 Skip ROM、阻塞 750ms 等待、只读 2 字节无 CRC，可加 Search ROM/Match ROM + CRC8、分辨率/报警配置、定时器节拍状态机（见 DS18B20 README「扩展路线」5.1~5.4） |
| ADC 多通道 / 更高速率 | `ADC0808模块_多通道_ADD接P3.x` | 3 个 I/O（ADD A/B/C）+ 更高时钟源（Timer2 时钟输出或外部振荡器）；10kHz 软时钟已接近 12MHz 下 ISR 翻转的极限（见 ADC README 步骤 3） |
| 双击 / 组合键 / 连发 | `KEY模块_4键事件_双击组合键` | 复用 4 键事件版的 `elapsed_ms` 扫描与 Down/Up 位图；长按已由 4 键事件版实现，剩余双击 / 组合键 / 连发 |
| 计数扩展（溢出标志 / 掉电保存） | `计数模块_INT0INT1_溢出标志_掉电保存` | 不改 INT0/INT1（P3.2/P3.3）与现有 2 组；`Inc()` 进位溢出分支加 1B 溢出标志并补清除接口；掉电保存需再配 I2C / AT24C02（见 Counter README「扩展路线」5.3 / 5.4） |
| 矩阵键盘扩展（多键 / 事件 / 长按） | `MatrixKey模块_4x4_多键事件` | 复用 P1 整口与 Timer1·1ms 节拍戳；把扫描改成 16 位键位图并加 Down / Up / 长按事件（见 MatrixKey README「扩展路线」5.1 / 5.2）；P1 仍与 ADC0808 / KEY·4键电平 / KEY·单键冲突 |

> 注意定时器冲突：Timer1 上 **Timer1·1ms（累计毫秒，配 Delay / KEY 差值）、Timer1·50ms（取走 50ms + Reload，配秒表）、Timer1·50µs（方式 2 50µs，ISR 翻转 ADC_CLK、`GetTicks` / `DelayTicks` / `Take50ms`，ADC0808 的原生层）三者只能选一个 ISR**——三者同名 `Timer1.c/.h` / `Timer1_Init()` / 同 ISR（1ms 与 50µs 的 `GetTick()` / `GetTicks()` 只差一个字母）；**UART 的 9600bps 波特率发生器（T1 方式 2、`TH1 = 0xFD`、`TR1 = 1`、无 ET1 中断）也占 Timer1，与它们以及 Delay、ADC0808 互斥**——要同场只能把波特率改到 Timer2。要 ADC 与 1ms / 50ms 共存就在 50µs ISR 里加 ÷20 的 1ms 计数（÷1000 的 50ms 已有，见 ADC README 步骤 1 与 Timer1·50µs README 6.1）；两个事件版 KEY 的毫秒差值也可来自 Timer1·1ms 或合并 ISR 的 1ms 计数。Timer0 上 **节拍（10ms / 1ms / 2ms 三选一）、Music、PWM 只能选一个主人**（Music 与 PWM 不同时用）；PWM 的 P3.0 还要与 UART RXD 二选一（改 `PWM_OUT` 可解）。Counter 不占定时器，但占 **INT0/INT1（P3.2/P3.3，与 KEY·4键事件版的 K1/K2 共用）**，并复用其 `KEY.h` + 自备 `Seg.h`；`Counter_Init()` 不开 EA（main 必须 `EA = 1`），`Counter_Scan(elapsed_ms)` 要毫秒增量（与 `Key_Scan()` 共用一次取出的值；Timer0 节拍 / Timer1·1ms 的来源与冲突同上）。MatrixKey 不占定时器中断，但硬依赖 **Timer1·1ms 版 `Timer1.h`**（`Timer1_GetTick()` + `TIMER_TICK_MS`；`Timer1_Init()` 只开 ET1，main 必须 `EA = 1`），并占 **P1 整口**（与 ADC0808 / KEY·4键电平 / KEY·单键互斥，与 KEY·4键事件 / Counter / LED / Music / PWM 可同场）；其 `TIMER_TICK_MS` 宏与 Timer0 的 `Timer0.h` 重名，同一 `.c` 混包含时注意重定义。PCF8591 与 DS18B20 属于**真实单片机平台（STC15F2K60S2 / CT107D 实板）**：PCF8591 占 P2.0(SCL)/P2.1(SDA)、DS18B20 占 P1.4（DQ，`ONEWIRE_DQ` 默认 `P14`），二者互不冲突、都不占定时器/中断，可同场；它们与本文其它 REGX51.H / REGX52.H 仿真平台模块不在同一环境，**跨平台不比较资源与冲突**（跨平台迁移时再按各自 README 改头文件/引脚宏/延时）。各自注意点：PCF8591 依赖 `<STC15F2K60S2.H>`、NACK 返回 0 要查 `PCF8591_GetError()`、`I2C_DELAY_TIME` 随主频变化；DS18B20 依赖 `<STC15F2K60S2.H>` + `"intrins.h"`、5 个延时标定 @11.0592MHz、Convert 后应用层等 ≥750ms 再 Read、无应答/CRC 检查、返回 `float` 引入浮点库。
> 两条路：① 节拍用 Timer0 → 当前项目不放 Music/PWM（或把其中一个迁 Timer2）；② Music 或 PWM 用 Timer0 → 节拍改由 Timer1 提供：Timer1 空闲时用 Timer1·1ms（KEY 取差值；秒表场景用 Timer1·50ms），Timer1 归 ADC 时用 Timer1·50µs 或在其 50µs ISR 里分频（1ms ÷20 / 2ms ÷40 / 10ms ÷200 / 50ms ÷1000）；**UART 占 Timer1 时 Timer1 路不可用**，需把 UART 波特率改到 Timer2 或节拍留在 Timer0。Timer2 现在是唯一空闲定时器：UART 波特率、Music/PWM 让位、节拍迁让都在排队，用时只能选一个。
