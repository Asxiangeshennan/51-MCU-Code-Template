# ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE

ADC0808 并口采样模块（时序型中厚模块）：**P1 整口当 8 位数据总线**，P2.4~P2.7 走 START/EOC/OE 控制线，10kHz 时钟由 Timer1 中断翻转 P2.4 产生。`ADC0808_Read()` 阻塞完成一次转换，返回 0~255；等待超时返回 `0xFFFF`。引脚与晶振集中定义在 `Board.h` —— **换接线只改这一个头文件**。

> 配套文章：[51单片机ADC0808并口采样_P1数据总线与Timer1时钟驱动模块的设计与实现（CSDN）](https://blog.csdn.net/2503_93333717/article/details/171948557)

## 模块信息

| 项目 | 说明 |
|------|------|
| 对外接口 | `void ADC0808_Init(void)` —— 控制脚归零、P1 置输入态；`unsigned int ADC0808_Read(void)` —— 启动一次转换并等待完成，返回 0~255，超时返回 `0xFFFF` |
| 占用引脚 | **P1.0~P1.7**（DIP40 第 1~8 脚，8 位数据总线，OUT8~OUT1 → P1.0~P1.7）+ **P2.4**（CLK）、**P2.5**（START+ALE）、**P2.6**（EOC）、**P2.7**（OE），共 12 个 I/O |
| 占用片上资源 | **Timer1**（50µs 节拍，ISR 兼做 10kHz ADC 时钟）+ 约 2B RAM + 约 0.3KB ROM；**无自有中断向量**（借用 Timer1 的 ET1/EA） |
| 依赖 | `Timer1.h` —— 需要 `Timer1_GetTicks()`（50µs 计数）与 `Timer1_DelayTicks()`，且 **ISR 必须翻转 `ADC_CLK`**；**原生配套 `Timer1模块_12MHz_50us节拍_10kHzADC时钟`**（方式 2、`Timer1_GetTicks()` / `Timer1_DelayTicks()` + ISR 翻转 `ADC_CLK`，另送 50ms 事件 `Timer1_Take50ms()`）；`Board.h`（自带，两模块共用）；其它 Timer1 模块（1ms / 50ms）不满足 50µs 契约，不能替代；**UART 模块用 Timer1 做波特率，与 ADC 同样互斥**；**P1 整口与 KEY·4键电平 / KEY·单键 / 矩阵键盘 MatrixKey 硬冲突**（MatrixKey 占 P1 整口，且要求 Timer1·1ms，与 ADC 的 Timer1·50µs 也互斥）；另有 I²C 接口的 8 位 ADC **PCF8591**（`ADC模块_PCF8591_P2.0SCL_P2.1SDA_I2C_8位采样`，P2.0/P2.1，**不占定时器**，STC15F2K60S2 专用头文件），与 ADC0808 **引脚 / 定时器不冲突、可同场**，但两者都是 ADC、功能重叠，按需选一个 |
| 前置条件 | ① **先 `Timer1_Init()` 再读**（时钟与超时都靠它）；② `ADC0808_Init()` 调用一次；③ 模拟输入 0~VREF，`VREF+` 接 +5V；④ ADD A/B/C 接地 → 只采 IN0 |
| 性能 | 10kHz 时钟下单次转换约 6.4ms，整次读取约 6.5~6.7ms，**约 150 次/秒**；8 位分辨率，1 LSB ≈ 19.5mV（VREF=5V） |

配套模块：[Timer1模块_12MHz_50us节拍_10kHzADC时钟](../Timer1模块_12MHz_50us节拍_10kHzADC时钟/README.md)（**原生 Timer1 硬件层**：方式 2 50µs ISR 翻转 `ADC_CLK` + `Timer1_GetTicks()` / `Timer1_DelayTicks()` + 50ms 事件 `Timer1_Take50ms()`；`Timer1_Init()` 只开 ET1，main 仍要 `EA = 1`；与 ADC 共用 `Board.h`）；[Timer1模块_12MHz_1ms节拍](../Timer1模块_12MHz_1ms节拍/README.md)（**同为 Timer1，但它是 1ms 累计版、只配 Delay**：没有 `Timer1_GetTicks()` / `Timer1_DelayTicks()`、ISR 也不翻转 `ADC_CLK`，与本节拍的 50µs 契约互斥，不能直接同时编译 —— 合并方案见移植指南步骤 1）；[Timer1模块_12MHz_50ms节拍](../Timer1模块_12MHz_50ms节拍/README.md)（50ms 取走式秒表时基，同样与本节拍 50µs 契约互斥、不能直接用）；[Delay模块_Timer1节拍驱动_差值毫秒延时](../Delay模块_Timer1节拍驱动_差值毫秒延时/README.md)（**共用 Timer1，但要求 1ms 节拍，与本节拍的 50µs 基准不同** —— 共存方案见移植指南步骤 1）；[Music模块_P3.7扬声器_12MHz方波发声](../Music模块_P3.7扬声器_12MHz方波发声/README.md)（与 ADC **零引脚 / 零定时器冲突**，可同场工作）；[ADC模块_PCF8591_P2.0SCL_P2.1SDA_I2C_8位采样](../ADC模块_PCF8591_P2.0SCL_P2.1SDA_I2C_8位采样/README.md)（另一个 8 位 ADC：软件 I²C 占 P2.0/P2.1、**不占定时器**、依赖 `<STC15F2K60S2.H>` 与 NACK 错误标志；与 ADC0808 引脚 P1/P2.4~P2.7 和 Timer1·50µs 都不冲突，可同场，但两者都是 ADC，按需二选一）。

---

## 一、接线与转换原理

### 1.1 ADC0808 是什么

ADC0808 是 8 位逐次逼近型（SAR）A/D 转换器，片内带 **8 通道模拟多路开关**，并行输出、三态锁存，单 +5V 供电。关键参数：

- **分辨率**：8 位（0~255），1 LSB = VREF/256 ≈ 19.5mV（VREF=5V）；
- **转换时间**：约 64 个时钟周期（640kHz 时钟下约 100µs）；
- **时钟范围**：10kHz ~ 1280kHz（**片内无时钟，必须外部提供** —— 这是本模块所有设计的起点）；
- **模拟输入**：0 ~ VREF，单极性；8 通道由 ADD A/B/C 选择；
- **输出**：OUT1~OUT8（OUT1 为 MSB），OE 高电平时数据上总线。

### 1.2 接线

| ADC0808 引脚 | 接到 | 说明 |
|--------------|------|------|
| OUT1 ~ OUT8 | **P1.7 ~ P1.0** | OUT1=MSB → P1.7，OUT8=LSB → P1.0；整口读入即为二进制值 |
| IN0 | 模拟输入 0~5V | 电位器中间抽头 / 光敏电阻分压 / 传感器输出 |
| IN1 ~ IN7 | 悬空或接地 | 本模块只用 IN0 |
| ADD A / B / C | GND | 通道号 000 → IN0 |
| ALE + START | **P2.5** | 两脚并联；START 上升沿锁存通道并启动转换 |
| EOC | **P2.6** | 转换中为低，转换完成变高 |
| OE | **P2.7** | 输出允许，高有效 |
| CLK | **P2.4** | 10kHz 方波，由 Timer1 ISR 每 50µs 翻转 |
| VREF+ | +5V | 参考电压，决定满量程 |
| VREF− | GND | |
| VCC / GND | +5V / GND | 电源与地（与 MCU 共地） |

```text
                   +5V
                    │
         ┌──────────┴──────────┐
  0~5V ──┤ IN0            OUT1 ├── P1.7（MSB）
   GND ──┤ ADD A/B/C      OUT2 ├── P1.6
         │                  …   │
         │                OUT8 ├── P1.0（LSB）
  P2.5 ──┤ START + ALE         │
  P2.6 ──┤ EOC                 │
  P2.7 ──┤ OE                  │
  P2.4 ──┤ CLK                 │
   +5V ──┤ VREF+          VCC  ├── +5V
   GND ──┤ VREF−          GND  ├── GND
         └─────────────────────┘
```

三个接线要点：

1. **OUT 的位序不能反**。OUT1 是 MSB、接 P1.7；若把 OUT1 接到 P1.0，读数会变成"位镜像"（1.25V 本应读 0x40，会读成 0x02）。校准办法：IN0 接 1.25V（VREF/4），读数应为 64 左右；接 2.5V 应为 128 左右。
2. **START 和 ALE 并联**是 ADC0808 的常规接法：上升沿同时完成"锁存通道地址"和"启动转换"两件事。
3. **VREF 必须干净**。参考电压的纹波会原样进入读数 —— VREF 脚就近加 0.1µF 去耦，走线远离数字信号。

### 1.3 一次转换的六步时序

`ADC0808_Read()` 的流程与时间预算（10kHz 时钟，1 个时钟周期 = 100µs）：

| 步骤 | 动作 | 代码 | 时间 |
|------|------|------|------|
| ① | OE=0，START 拉低再拉高 | `ADC_OE=0; ADC_START=0; ADC_START=1;` | 上升沿瞬间 |
| ② | START 保持高电平 | `Timer1_DelayTicks(2);` | 100µs |
| ③ | START 拉低，等 EOC 变低（转换开始） | `WaitEOC(1, 20)` | ≤1ms |
| ④ | 等 EOC 变高（转换完成） | `WaitEOC(0, 200)` | 约 6.4ms |
| ⑤ | 再等数据稳定 | `Timer1_DelayTicks(2);` | 100µs |
| ⑥ | OE=1，等总线建立，读 P1，OE=0 | `Timer1_DelayTicks(2); dat=ADC_DATA;` | 100µs |

```text
START   __/‾‾‾‾‾\________________________________
EOC     ‾‾‾‾‾‾‾‾\__________________________/‾‾‾‾‾‾
OE      __________________________________/‾‾‾‾\__
P1      ----------<    高阻    >----------< 数据 >--
                 ① ②        ③        ④      ⑤ ⑥
```

**为什么第 ③ 步要等 EOC 变低？** 空闲时 EOC 是高电平。START 上升沿之后，ADC 要等内部时钟同步才真正开始转换，这期间 EOC 仍为高。如果只写"等 EOC 变高"，函数会在启动瞬间立刻通过，读到的还是上一次的旧数据（甚至总线高阻值）。**先等低、再等高，才完整对应"转换开始 → 转换结束"两件事** —— 这是本模块最容易被忽略的时序细节。

### 1.4 时钟从哪来：Timer1 的 50µs 与 10kHz

ADC0808 没有内部时钟。本模块的方案是**让 Timer1 每 50µs 中断一次，在 ISR 里翻转 P2.4**：

```text
Timer1 中断（每 50µs）
   ├── 重装初值
   ├── ADC_CLK = !ADC_CLK      → P2.4 上得到 100µs 周期、10kHz 方波
   └── tick++                  → 同时充当本模块的 50µs 节拍
```

一个中断同时干两件事：**给 ADC 供时钟 + 给模块供时基**。省掉了 555 或专用时钟芯片，代价是 20kHz 的中断率 —— 12MHz 下每 50µs 只有 50 个机器周期，ISR 本身要花掉其中相当一部分（见「资源占用」）。这也是本模块与 Delay 模块"抢 Timer1"的根源：Delay 要 1ms 节拍，ADC 要 50µs 节拍。

转换时间随之确定：约 64 个时钟 × 100µs ≈ **6.4ms**。超时预算 `ADC_EOC_HIGH_TIMEOUT = 200` ticks = 10ms，留了约 1.5 倍余量。

### 1.5 读数换算

8 位结果与输入电压的关系（理想）：

```text
code = Vin / VREF × 256
Vin  ≈ code × VREF / 256      （VREF = 5V 时，Vin ≈ code × 19.5mV）
```

| 输入电压 | 理论读数 | 十六进制 |
|----------|----------|----------|
| 0 V | 0 | `0x00` |
| 0.625 V | 32 | `0x20` |
| 1.25 V | 64 | `0x40` |
| 2.5 V | 128 | `0x80` |
| 3.75 V | 192 | `0xC0` |
| 5 V | 255 | `0xFF` |

实际精度受 VREF 精度、输入源阻抗、噪声影响，ADC0808 本身约 ±1 LSB。工程上按 256 算即可；若追求满量程末端更准，可用 255 作分母（差异 < 0.4%，通常小于其他误差）。

---

## 二、源码解析

### 2.1 Board.h（全文）：板级配置上收

```c
#ifndef BOARD_H
#define BOARD_H

/* 硬件与系统配置集中定义：改接线/晶振时只改这里 */
#include <REGX51.H>

#define FOSC_HZ     12000000UL

/* ADC0808 */
#define ADC_DATA    P1      /* OUT8~OUT1 -> P1.0~P1.7 */
#define ADC_CLK     P2_4    /* 10kHz 时钟，由 Timer1 中断翻转 */
#define ADC_START   P2_5    /* START 和 ALE 接在一起 */
#define ADC_EOC     P2_6
#define ADC_OE      P2_7

/* PWM 输出 */
#define PWM_OUT     P3_0

#endif
```

这是仓库里**第一个板级配置头**，也是 ADC 模块与前四个模块最大的结构差异：引脚宏不再写在模块 `.c` 里，而是上收到 `Board.h`。原因很实际 —— `ADC_CLK` 同时被两个文件使用：`ADC0808.c` 不需要它（它只读数据、控 START/EOC/OE），而 **Timer1·50µs 模块的 `Timer1.c`（或你的 Timer1 ISR）** 要翻转它。宏若留在 `ADC0808.c` 里，`Timer1.c` 就看不见了。

> **共享信号 → 共享头文件。** 一个引脚被两个模块/文件使用时，它的定义就必须搬到一个双方都能包含的地方。`Board.h` 就是这个"地方"，顺便把晶振频率 `FOSC_HZ` 也收了进来（后续 PWM、串口等模块会用到）。
>
> 提示：`Board.h` 概念上属于**整个工程**，不属于 ADC 模块。实际使用时建议放到工程根目录并加入 Include Paths；本仓库暂时放在 ADC 目录里，是因为 ADC 是第一个用它的模块。
>
> 另外注意 `Board.h` 末尾预留了 `PWM_OUT = P3_0` —— **P3.0 是串口下载 RXD**，启用 PWM 前先确认是否还要 UART 下载。

### 2.2 ADC0808.h（全文）

```c
#ifndef ADC0808_H
#define ADC0808_H

void ADC0808_Init(void);

/* 启动一次转换并等待完成。
   返回 0~255；返回 0xFFFF 表示等待 EOC 超时。 */
unsigned int ADC0808_Read(void);

#endif
```

两行声明，两个契约写在注释里：**返回值域 0~255** 与 **`0xFFFF` 超时哨兵**。用 `unsigned int`（16 位）而不是 `unsigned char`，就是为了给 8 位数据留出一个不会撞车的错误码 —— 这是"用类型域表达错误"的常见手法。

### 2.3 ADC0808.c（全文）

```c
#include "Board.h"
#include "ADC0808.h"
#include "Timer1.h"

/* 引脚定义见 Board.h：
   ADC_DATA  -> P1（OUT8~OUT1 接 P1.0~P1.7，直接读，不需要翻转）
   ADC_START -> P2.5（START 和 ALE 接在一起）
   ADC_EOC   -> P2.6
   ADC_OE    -> P2.7
   ADC_CLK   -> P2.4（由 Timer1 中断翻转，10kHz）
   ADD A/B/C 接地，固定选择 IN0 通道 */

/* EOC 超时：Timer1 节拍 50us
   第一个等待：START 后 EOC 应在 1ms 内变低
   第二个等待：转换时间约 6.3ms，留到 10ms */
#define ADC_EOC_LOW_TIMEOUT   20U    /* 20 × 50us = 1ms */
#define ADC_EOC_HIGH_TIMEOUT  200U   /* 200 × 50us = 10ms */

static unsigned char ADC0808_WaitEOC(unsigned char level, unsigned char timeout_ticks)
{
    unsigned char start = Timer1_GetTicks();

    while (ADC_EOC == level)
    {
        if ((unsigned char)(Timer1_GetTicks() - start) >= timeout_ticks)
        {
            return 0;       /* 超时 */
        }
    }

    return 1;
}

void ADC0808_Init(void)
{
    ADC_START = 0;
    ADC_OE    = 0;
    ADC_DATA  = 0xFF;       /* P1 作为输入口 */
}

unsigned int ADC0808_Read(void)
{
    unsigned char dat;

    ADC_OE    = 0;
    ADC_START = 0;
    ADC_START = 1;          /* 上升沿锁存地址并启动转换 */

    /* START 保持 2 个 Timer1 节拍（约 50~100us） */
    Timer1_DelayTicks(2);

    ADC_START = 0;

    /* 等待 EOC 变低：表示转换开始 */
    if (!ADC0808_WaitEOC(1, ADC_EOC_LOW_TIMEOUT))
    {
        ADC_OE = 0;
        return 0xFFFFU;
    }

    /* 等待 EOC 变高：表示转换完成 */
    if (!ADC0808_WaitEOC(0, ADC_EOC_HIGH_TIMEOUT))
    {
        ADC_OE = 0;
        return 0xFFFFU;
    }

    /* EOC 变高后再等 2 个 Timer1 节拍，让 ADC 内部数据稳定 */
    Timer1_DelayTicks(2);

    ADC_OE = 1;             /* 打开输出允许 */

    /* OE 打开后等 2 个 Timer1 节拍，再读 P1 */
    Timer1_DelayTicks(2);

    dat = ADC_DATA;

    ADC_OE = 0;

    return (unsigned int)dat;
}
```

去掉注释，核心就是"一个等待函数 + 一个初始化 + 一条六步时序"。六个设计点值得展开。

**① 整口读 P1：并行总线的最大红利。** `dat = ADC_DATA;` 一行取回 8 位，不需要像 ADC0832 那样逐位打时钟拼装。代码量与出错面都最小；代价是**整整 8 个 I/O**。位序已在硬件上排好（OUT1→P1.7），读进来就是二进制值，软件不做任何移位 —— **能用接线解决的事，不要留给代码**。

**② `ADC_DATA = 0xFF`：准双向口的"输入态"惯例。** 8051 的准双向口要作为输入，锁存器必须先写 1（关掉内部下拉管）。`ADC0808_Init()` 里这一行就是干这个的。漏掉它，外部器件拉高时读进来可能仍是 0 —— 这是 51 平台读并行器件的必备动作，和"P0 做输入要外接上拉"是同一类坑。

**③ EOC 双沿等待：先等低，再等高。** 只等高会读到旧数据（见 1.3 的时序分析）；只等低则在转换异常时永远等高不到。两次等待分别对应"转换已开始"和"转换已完成"，缺一不可。

**④ 双重超时 + `0xFFFF` 哨兵：不让硬件故障拖死主循环。** 1ms 与 10ms 两个预算都从"时钟频率 × 数据手册周期数"推出来，不是拍脑袋。超时返回 `0xFFFF`（永远大于 0xFF），调用方一句 `if (v <= 0xFF)` 就能分流。代价是**静默**：不检查就拿到 65535，会算出荒唐的电压值。

**⑤ 用 50µs tick，而不是 `DelayMs()`。** START 脉冲只要 100µs 级，1ms 粒度的 `DelayMs(1)` 既太粗又太贵；`Timer1_DelayTicks(2)` = 100µs，正好。**时序精度取决于你能拿到的最细时基** —— 这也是本模块必须要求 Timer1 提供 50µs tick、而不能沿用 Delay 的毫秒接口的原因。

**⑥ 阻塞但有界：最坏约 11ms。** 两次超时把最坏情况封顶（1ms + 10ms），正常路径约 6.5ms。对比 `Music_PlaySong()` 的几十秒，这是"可接受的人机交互级阻塞"；但它仍然会拖慢主循环 —— 需要连续高速采样时，走扩展路线 4.2 的非阻塞状态机。

---

## 三、移植指南（怎么修改一下就能套用）

### 步骤 1：拷文件 + 补齐 Timer1 契约（最关键的一步）

把 `ADC0808.c/.h` 与 `Board.h` 拖进工程（`Board.h` 建议放工程根目录并加入 Include Paths）。本模块**不自带定时器**——仓库的 [Timer1·50µs 模块](../Timer1模块_12MHz_50us节拍_10kHzADC时钟/README.md) 已原生实现下面三条（`Timer1_GetTicks()` / `Timer1_DelayTicks()` + ISR 翻转 `ADC_CLK` + 50ms 事件），把它的 `Timer1.c/.h` 一起加入即可（**`Timer1_Init()` 只开 ET1，main 里的 `EA = 1` 不能省**；`Board.h` 两模块共用）。下面列出契约供自写 / 改装参考；[Timer1·1ms 模块](../Timer1模块_12MHz_1ms节拍/README.md) 与 [Timer1·50ms 模块](../Timer1模块_12MHz_50ms节拍/README.md) 都不满足这三条，不能直接拿来用：

```c
/* Timer1.h 必须提供的接口（名字可按你的工程改，改完同步 ADC0808.c 顶部三处调用） */
void          Timer1_Init(void);          /* 启动 50µs 节拍：TMOD/TH1/TL1/ET1/TR1 */
unsigned char Timer1_GetTicks(void);      /* 50µs 计数，自由回绕（本模块只用低 8 位） */
void          Timer1_DelayTicks(unsigned char n);   /* 阻塞 n 个 50µs tick */
```

```c
/* Timer1.c 的 ISR 必须做两件事：翻转 ADC_CLK + 累加 tick */
void Timer1_ISR(void) interrupt 3
{
    TH1 = 0xFF;  TL1 = 0xCE;   /* 12MHz：50µs = 50 个机器周期，重装 65536-50 */
    ADC_CLK = !ADC_CLK;        /* 每 50µs 翻转 → 10kHz 方波 */
    tick50++;                  /* 50µs 计数（供 GetTicks 返回） */
}
```

12MHz 下 50µs = 50 个机器周期，重装值 `65536−50 = 65486 = 0xFFCE`；11.0592MHz 下 50µs ≈ 46 个机器周期，重装值 `65536−46 = 65490 = 0xFFD2`。若用 Timer1 模式 2（8 位自动重装），`TH1=TL1=0xCE`（或 `0xD2`），ISR 里省掉重装、抖动更小。

> **注意：`Timer1_DelayTicks()` 必须是"阻塞 n 个 tick"，不能是空循环。** 否则 START 脉宽和 OE 建立时间都不可控。实现上它就是 `start = GetTicks(); while ((unsigned char)(GetTicks()-start) < n);`。

main 里的初始化顺序：

```c
Timer1_Init();      /* ① 时钟 + 节拍，必须先跑起来 */
ADC0808_Init();     /* ② 控制脚归零、P1 置输入态 */
EA = 1;             /* ③ 总中断（若 Timer1_Init 里已开过，重复置 1 无害） */
```

**与 Delay 模块共用 Timer1 的推荐做法**：在同一个 50µs ISR 里再分频出 1ms 计数（20 次 tick 计 1 次毫秒），`Timer1_GetTick()` 返回毫秒、`Timer1_GetTicks()` 返回 50µs 计数，两个接口同时成立（合并时可直接沿用 Timer1·1ms 模块里 `Timer1_GetTick()` 的写法——保存/恢复 EA 读 16 位快照；**不要同时再编译其它 Timer1 模块**）。仓库的 Timer1·50µs 模块已经把 50µs 自由计数与 ÷1000 的 50ms 事件（`Timer1_Take50ms()`，可用作每 50ms 采样节拍）做好，要兼喂 Delay 只需在它的 50µs ISR 里加 ÷20 的 1ms 计数与 `Timer1_GetTick()`（见该模块 README 扩展路线 6.1）：

```c
void Timer1_ISR(void) interrupt 3
{
    static unsigned char div20 = 0;
    TH1 = 0xFF;  TL1 = 0xCE;
    ADC_CLK = !ADC_CLK;
    tick50++;                         /* 50µs 计数 */
    if (++div20 >= 20) { div20 = 0; msTick++; }   /* 20 × 50µs = 1ms */
}
```

### 步骤 2：换引脚 —— 只改 `Board.h` 的 5 行宏

数据口与控制脚全部集中在 `Board.h`：

```c
#define ADC_DATA    P1      /* 必须是"整口"：P0/P1/P2/P3 之一 */
#define ADC_CLK     P2_4
#define ADC_START   P2_5
#define ADC_EOC     P2_6
#define ADC_OE      P2_7
```

选口提示：

- **数据口必须是整口**（8 位并行），P1/P2 最省事（内部上拉，直接当输入）；换 **P0 必须外接 4.7k~10k 上拉排阻**（开漏无内部上拉）；**P3 含 P3.0/P3.1 下载脚**，整口做数据总线会顺带占用下载口，不建议；
- **数据口用 P1 时与矩阵键盘 MatrixKey 硬冲突**：MatrixKey 占 P1 整口（P1.0~P1.3 列线 + P1.4~P1.7 行线），不能与 ADC 的 P1 数据总线同场；要共存只能把 ADC 数据口改 P0 + 上拉排阻，或矩阵键盘改口（[MatrixKey README](../矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖/README.md) 步骤 2），且 Timer1 上 ADC 的 50µs 层与 MatrixKey 要的 Timer1·1ms 也要合并/让位；
- 控制脚选 4 个空闲脚即可，避开 P3.0/P3.1；用 P3.2/P3.3（INT0/INT1）或 P3.4/P3.5（T0/T1 引脚）时确认没开对应复用功能；
- **换 `ADC_CLK` 不用改 Timer1.c** —— 它引用的是同一个宏。这正是把引脚上收到 `Board.h` 的好处：改一处，两个文件同步生效；
- 注意 P2.4~P2.7 在总线模式下是 A8~A15，工程用外部 RAM 时要避开。

### 步骤 3：改时钟频率（10kHz → 其他）

时钟频率由 Timer1 的 tick 直接决定：**tick = 半个时钟周期**，`f_clk = 1/(2×tick)`。改频率等于改 Timer1 重装值，但**牵一发动全身**：

| 时钟 | 半周期（tick） | 转换时间（约 64 拍） | 单次读取 | 适用性 |
|------|----------------|----------------------|----------|--------|
| 10 kHz | 50µs | 6.4 ms | ~6.6 ms | 本模块默认，ISR 压力可接受 |
| 20 kHz | 25µs | 3.2 ms | ~3.4 ms | ISR 每 25µs 一次，12MHz 下已很吃力 |
| 50 kHz | 10µs | 1.28 ms | ~1.4 ms | 软件翻转基本做不到（ISR 来不及） |
| 100 kHz | 5µs | 640 µs | ~700µs | 必须换硬件时钟源 |
| 640 kHz | 0.78µs | 100 µs | ~150µs | 专用时钟（555/晶振），数据手册标称点 |

**为什么 10kHz 已接近上限**：12MHz 下一个机器周期 1µs，50µs 只有 50 个周期；ISR 进出 + 重装 + 翻转 + 计数通常要 20 个周期上下，tick 再短就没法在中断里干完活。想更快只能换时钟源（扩展路线 4.5）。

改频率时必须同步改三处：

1. `Timer1` 重装值（tick 变了）；
2. `ADC_EOC_LOW_TIMEOUT` / `ADC_EOC_HIGH_TIMEOUT` —— 按"新 tick 数"重算，且**必须 < 256**（8 位差值比较的回绕限制；50µs tick 下回绕周期 12.8ms）；
3. `Timer1_DelayTicks(2)` 这类固定 tick 数 —— 它们代表的是 µs 级脉宽，tick 变了实际时间就变了。

### 步骤 4：换通道（IN1~IN7）

本模块把 ADD A/B/C 接地，只采 IN0。要用多通道，把三根地址线接到 3 个空闲 I/O（示例用 P3.2~P3.4），在 `Board.h` 加宏、在启动转换**之前**写通道号：

```c
/* Board.h 追加 */
#define ADC_ADDA    P3_2
#define ADC_ADDB    P3_3
#define ADC_ADDC    P3_4
```

```c
/* ADC0808.c 追加 */
void ADC0808_SelectChannel(unsigned char ch)   /* ch = 0~7 */
{
    ADC_ADDA = ch & 0x01;
    ADC_ADDB = (ch >> 1) & 0x01;
    ADC_ADDC = (ch >> 2) & 0x01;
}

unsigned int ADC0808_ReadChannel(unsigned char ch)
{
    ADC0808_SelectChannel(ch);   /* 地址必须在 START 上升沿前稳定 */
    return ADC0808_Read();
}
```

因为 ALE 与 START 并联，**START 的上升沿会把当前地址锁进 ADC**，所以先写地址、再调 `ADC0808_Read()` 即可，`Read()` 本身一行不用改。切换通道后第一次采样建议丢弃（输入电容需要建立时间），或者按源阻抗加几十 µs 的稳定等待。

### 步骤 5：换晶振

时钟由 Timer1 产生，所以换晶振只影响 Timer1 重装值，不影响 ADC 本身的时序逻辑：

- **12MHz**：50µs = 50 周期 → 重装 `0xFFCE`（模式 2：`0xCE`）；
- **11.0592MHz**：50µs ≈ 46 周期 → 重装 `0xFFD2`（模式 2：`0xD2`）。

不改重装值的后果：11.0592MHz 板子套 12MHz 的 50 周期重装，实际 tick ≈ 54.25µs，时钟变成 9.2kHz，转换时间拉长到约 6.9ms（仍在 10ms 超时内，但所有 tick 计时整体偏慢 8.5%）。功能通常还能跑，时序预算已经变了 —— **要么改重装值，要么把超时和 tick 数按新比例重算**。`Board.h` 里的 `FOSC_HZ` 目前 ADC 不用，但后续 PWM/串口模块会依赖，换晶振时一并改。

### 步骤 6：换编译器

本模块没有 `code` 表、没有 `sbit`（都在 `Board.h`）、没有自己的中断函数，移植成本很低：

- `Board.h` 的 `<REGX51.H>` 在 SDCC 写作 `<8051.h>`；`sbit` 别名写法不变；
- `unsigned int` 在 Keil C51 与 SDCC 中都是 16 位，`0xFFFFU`、`(unsigned char)` 截断行为一致；
- 中断函数在**你的** `Timer1.c` 里：Keil `interrupt 3` → SDCC `__interrupt(3)`；
- `ADC_DATA` 这类整口宏在 SDCC 下可直接用 `P1`。

---

## 四、扩展路线（改哪里能得到什么）

### 4.1 多通道扫描：8 路轮流采

按步骤 4 接好 ADD A/B/C 后，循环采样 8 路：

```c
unsigned int adcVal[8];

void ADC0808_ScanAll(void)
{
    unsigned char ch;
    for (ch = 0; ch < 8; ch++)
        adcVal[ch] = ADC0808_ReadChannel(ch);
}
```

8 路 × 6.6ms ≈ 53ms 一轮，约 19 轮/秒。若通道间串扰明显（高阻源常见），每切一次通道先空采一次丢弃：

```c
ADC0808_ReadChannel(ch);              /* 丢弃：让输入电容建立 */
adcVal[ch] = ADC0808_ReadChannel(ch); /* 取第二次 */
```

### 4.2 非阻塞采样：主循环不再等 6.5ms

把"六步时序"拆成状态机，主循环每圈调一次 `ADC0808_Tick()`，到点自动推进（需 `Timer1_GetTicks()`）：

```c
/* ADC0808.h 追加 */
void          ADC0808_Start(void);     /* 启动一次转换（立即返回） */
unsigned char ADC0808_Tick(void);      /* 主循环每圈调：0=进行中，1=完成，2=超时 */
unsigned int  ADC0808_GetValue(void);  /* 取最近一次结果 */

/* ADC0808.c 追加 */
static unsigned char adcState = 0;     /* 0=空闲 1=START脉宽 2=等EOC低 3=等EOC高 4=数据稳定 5=OE建立 */
static unsigned char adcT0;
static unsigned int  adcResult;

void ADC0808_Start(void)
{
    ADC_OE    = 0;
    ADC_START = 0;
    ADC_START = 1;                     /* 上升沿：锁存地址 + 启动 */
    adcT0    = Timer1_GetTicks();
    adcState = 1;
}

unsigned char ADC0808_Tick(void)
{
    unsigned char now     = Timer1_GetTicks();
    unsigned char elapsed = (unsigned char)(now - adcT0);

    switch (adcState)
    {
    case 0:  return 0;                             /* 空闲 */

    case 1:                                        /* START 脉宽：2 tick */
        if (elapsed < 2) return 0;
        ADC_START = 0;
        adcT0 = now; adcState = 2;
        return 0;

    case 2:                                        /* 等 EOC 变低，超时 1ms */
        if (ADC_EOC == 0) { adcT0 = now; adcState = 3; return 0; }
        if (elapsed >= 20) { ADC_OE = 0; adcState = 0; return 2; }
        return 0;

    case 3:                                        /* 等 EOC 变高，超时 10ms */
        if (ADC_EOC != 0) { adcT0 = now; adcState = 4; return 0; }
        if (elapsed >= 200) { ADC_OE = 0; adcState = 0; return 2; }
        return 0;

    case 4:                                        /* 数据稳定：2 tick */
        if (elapsed < 2) return 0;
        ADC_OE = 1;
        adcT0 = now; adcState = 5;
        return 0;

    case 5:                                        /* OE 建立 2 tick 后读总线 */
        if (elapsed < 2) return 0;
        adcResult = ADC_DATA;
        ADC_OE    = 0;
        adcState  = 0;
        return 1;
    }

    return 0;
}

unsigned int ADC0808_GetValue(void) { return adcResult; }
```

要点：**条件每圈都查、超时只在预算耗尽时才判**（与阻塞版的循环语义一致）；阶段一多，`adcT0` 在每个阶段入口重置，8 位差值在 12.8ms 回绕内始终正确。收益是主循环响应时间从 6.5ms 降到微秒级；代价是多约 4B 状态变量与一个五状态机。

### 4.3 数字滤波：让读数不再跳

ADC 读数天然带 ±1 LSB 抖动。三种常用滤波，按代价从低到高：

```c
/* ① 8 次平均：最常用，压随机噪声，代价 8 次采样 */
unsigned int ADC0808_ReadAvg8(void)
{
    unsigned char i;
    unsigned int sum = 0;
    for (i = 0; i < 8; i++) sum += ADC0808_Read();
    return sum >> 3;
}

/* ② 中值滤波：专治偶发尖峰（工频干扰、开关噪声） */
unsigned int ADC0808_ReadMedian3(void)
{
    unsigned int a = ADC0808_Read(), b = ADC0808_Read(), c = ADC0808_Read();
    if (a > b) { unsigned int t = a; a = b; b = t; }
    if (b > c) { unsigned int t = b; b = c; c = t; }
    if (a > b) { unsigned int t = a; a = b; b = t; }
    return b;   /* 三数取中 */
}

/* ③ 一阶低通（指数平均）：省采样，适合连续跟踪 */
static unsigned int ema = 0;
unsigned int ADC0808_ReadEma(void)
{
    ema = (ema * 3 + ADC0808_Read()) / 4;   /* α = 1/4，越小越平滑、越滞后 */
    return ema;
}
```

注意 ① 的 `sum` 用 `unsigned int` 足够（8 × 255 = 2040），不会溢出。

### 4.4 显示与上报：把 0~255 变成人能看的东西

- **最快验证（不依赖任何显示模块）**：把 8 颗 LED 直接接 P0（低电平点亮），`P0 = ~(unsigned char)v;` —— 二进制读数一目了然。注意这是**裸端口操作**，绕过了 LED 模块；要和 LED 模块共存得先解决 P2.4~P2.7 冲突。
- **数码管**：`Nixie` 模块（待建）显示十进制电压；P0/P2 冲突同样要先让位。
- **串口**：`printf` 风格上报 `"ADC=%u\r\n"`，可配 [UART 模块](../UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发/README.md)（11.0592MHz、9600bps、P3.0/P3.1）；注意 UART 用 Timer1 做波特率发生器，**与 ADC 的 Timer1 50µs 契约互斥**（要同场需把 UART 波特率改到 Timer2，见 UART README 步骤 4）。
- **换算成毫伏**（整数运算，避免浮点）：

```c
unsigned int mv = (unsigned int)((unsigned long)v * 5000UL / 256UL);   /* 0~4990 mV */
```

`5000 × 255 = 1,275,000` 超出 16 位，所以必须转 `unsigned long`（32 位）再除 —— 这是 51 上做电压换算最常见的溢出坑。

### 4.5 提高采样率 / 换时钟源

10kHz 软时钟已接近 12MHz 下"ISR 翻转"的极限。要更快只有三条路：

1. **Timer2 硬件输出时钟**：89C52 的 Timer2 在波特率发生器模式下可从 T2 引脚（P1.0）输出 50% 占空比方波，频率由 RCAP2 决定，不占 CPU。代价：P1.0 正是数据总线 P1 的 bit0 —— 要么把数据口换到 P0/P2，要么放弃这种方法；
2. **555 / 晶振分频**：外接 100kHz~640kHz 时钟源接 CLK 脚，Timer1 回归纯节拍（不必每 50µs 翻转），CPU 立刻轻松；代价是多一个器件；
3. **换串行 ADC**（ADC0832、TLC549 等）：2~3 根线换 8 根数据线，但软件要逐位拼装，速度受 SPI 时钟限制。

选型原则：**并行 ADC 用 I/O 换代码简单，串行 ADC 用代码换 I/O**。8 位、150Hz 够用（电位器、光敏、热敏、电池电压监测）时，本模块的 10kHz 方案是器件最少的；要做音频采样或工频分析，直接换方案，别在软时钟上硬堆。

### 4.6 与 KEY / Music 组合：先解决"抢引脚"

- **ADC + Music**：零冲突（P1 + P2.4~P2.7 + Timer1 vs P3.7 + Timer0），可同场工作；
- **ADC + KEY**：KEY 的 P1.4~P1.7 在 ADC 数据总线里 —— 按 [KEY README](../KEY模块_P1.4~P1.7_按下为低/README.md) 步骤 2 把 4 行 `#define` 改到 P3.2~P3.5；
- **ADC + LED**：LED 整口占 P2.0~P2.7，与 ADC 的 P2.4~P2.7 重叠 —— 按 [LED README](../LED模块_P0P2_低电平点亮/README.md) 步骤 5 缩成 P0 单口 8 颗，或按本 README 步骤 2 把 ADC 控制脚挪到 P3.2~P3.5；
- **ADC + Delay**：都依赖 Timer1，按步骤 1 的"同一个 50µs ISR 分频出 1ms"共存；Delay 的节拍源用这个合并 ISR 时，**不要再单独编译其它 Timer1 模块（1ms / 50ms / 50µs 三个模块互斥）**。

### 4.7 模拟前端：分压、钳位、缓冲

- **超过 5V 的输入**：电阻分压到 0~VREF（如 0~10V 用两个 10k 等分），分压比要按实际电阻算，别信标称值；
- **可能过压/反接的场合**：IN0 串 1k 电阻 + 对 GND 并 5.1V 稳压管或肖特基钳位到 VCC，防止损坏 ADC；
- **高阻信号源**（热敏电阻、光敏电阻分压后仍偏高）：加一级运放跟随（如 LM358 射随），降低源阻抗；
- **抗干扰**：IN0 对 GND 并 0.1µF（形成 RC 低通，截止频率按信号带宽选），模拟地与数字地单点连接。

---

## 五、资源占用

| 资源 | 占用情况 |
|------|----------|
| I/O | **P1.0~P1.7**（8 个，DIP40 第 1~8 脚，数据总线）+ **P2.4~P2.7**（4 个，第 25~28 脚：CLK/START/EOC/OE），共 **12 个** |
| 定时器 | **Timer1**（50µs 节拍；ISR 每 50µs 翻转 `ADC_CLK`）—— 与 Delay 模块共用，节拍基准不同（见步骤 1） |
| 中断 | **无自有向量**；依赖 Timer1 的 ET1/EA（`EA` 必须为 1） |
| RAM | 约 2B（形参与局部变量；模块无静态状态） |
| ROM | 约 0.3KB（六步时序 + 等待函数，视编译器优化） |
| CPU | 单次读取阻塞 6.5~6.7ms；Timer1 ISR 20kHz 约占 CPU 三到四成（12MHz、50µs=50 周期，ISR 越长占比越高） |
| 采样率 | 约 **150 次/秒**（10kHz 时钟） |
| 模拟指标 | 8 位，0~VREF（默认 5V），1 LSB ≈ 19.5mV，精度约 ±1 LSB |

与仓库其他模块同时使用：ADC 是第一个引入**硬冲突**的模块 —— P1 与 KEY（4 键电平版 / 单键版）以及矩阵键盘 MatrixKey、P2.4~P2.7 与 LED、Timer1 上它与 Delay（需合并 50µs ISR）以及另外两个 Timer1 模块（1ms / 50ms）和 UART 模块（Timer1 波特率）互斥；50µs 契约由 [Timer1·50µs 模块](../Timer1模块_12MHz_50us节拍_10kHzADC时钟/README.md) 原生提供。完整冲突表与一组可行的让位方案见仓库根 README「硬件资源速记」；ADC 与既有模块的配对中，**ADC + Music 是唯一零冲突组合**。

---

## 六、使用边界（防坑清单）

1. **Timer1 必须真的在跑**：超时靠 tick 推进，Timer1 没 Init、`TR1=0` 或 `EA=0` 时 `Timer1_GetTicks()` 永远不变 —— 两次 EOC 等待会变成**死循环**，而不是返回 `0xFFFF`。这是本模块最危险的坑（用 Timer1·50µs 模块时它的 `Timer1_Init()` 只开 ET1，main 里的 `EA = 1` 仍不能忘）。
2. **`0xFFFF` 必须检查**：`ADC0808_Read()` 返回值先判 `<= 0xFF` 再用；直接当 8 位数据算电压会得到荒唐结果，且没有任何报错。
3. **P1 整口独占**：与 KEY 的 P1.4~P1.7（4 键电平版）、P1.0（单键版）以及矩阵键盘 MatrixKey（P1 整口）正面冲突；同场前让位（KEY 改 4 行 `#define` / 1 行 `sbit`，MatrixKey 换口或二选一）。PCF8591 走 P2.0/P2.1、不占 P1，与 ADC0808 不冲突（但两者都是 ADC，功能重叠）。
4. **P2.4~P2.7 与 LED 冲突**：LED 整口占 P2.0~P2.7；同场前缩口或换脚。
5. **10kHz 时钟是硬约束**：改 Timer1 tick 就会同时改时钟、转换时间和所有超时预算，三处必须一起重算（步骤 3）；超时值还要 < 256（8 位 tick 回绕）。
6. **模拟输入不得超出 0~VREF**：超压可能损坏芯片；不确定的场合按 4.7 加分压与钳位。输入与 MCU 必须共地。
7. **VREF 的质量就是精度的上限**：VREF 抖动 10mV，读数就抖约 0.5 LSB；VREF 脚就近 0.1µF 去耦。
8. **默认只采 IN0**：ADD A/B/C 接地。要采其他通道，硬件加 3 根地址线 + 软件按步骤 4 加通道选择。
9. **位序接反不会报错**：OUT1 必须接 P1.7。读数"怎么都不对"时，先用 1.25V/2.5V 两个点验证位序与量程。
10. **`Board.h` 的 `PWM_OUT = P3.0` 是预留项**：P3.0 是串口下载 RXD，启用 PWM 前确认是否还要 UART 下载；`Board.h` 概念上属于整个工程，不是 ADC 私有。

> **模块定位**：仓库里第一个**时序型中厚模块**（无状态、无自有 ISR，但有六步时序与双重超时），也是第一个**引入板级配置头 `Board.h`** 的模块，还是第一个**与既有模块产生硬冲突**的模块。它把"资源表"从"参考信息"变成了"施工图"—— 加模块不是加法，是谈判。
