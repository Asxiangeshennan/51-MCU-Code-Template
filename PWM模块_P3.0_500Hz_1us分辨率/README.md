# PWM模块_P3.0_500Hz_1us分辨率

高精度软件 PWM 模块（中厚 · 自带硬件层）：**Timer0 方式 1，每个边沿只中断一次**，周期 2000µs（500Hz），高电平脉宽 0~2000µs，**分辨率 1µs（0.05%）**。`PWM_Init()` 启动 Timer0，`PWM_SetPulseUs()` 设置脉宽；0% / 100% 自动走"常低 / 常高"分支。输出脚由 `Board.h` 的 `PWM_OUT` 指定，当前为 **P3.0**。

> 配套文章：[51单片机500Hz软件PWM_P3.0_1us分辨率模块的设计与实现（CSDN）](https://blog.csdn.net/2503_93333717/article/details/172426083)

## 模块信息

| 项目 | 说明 |
|------|------|
| 对外接口 | `void PWM_Init(void)` —— 输出低、清状态、启动 Timer0；`void PWM_SetPulseUs(unsigned int pulse_us)` —— 设置高电平脉宽 0~2000µs（超出上限自动钳位） |
| 占用引脚 | **P3.0**（DIP40 第 10 脚，`Board.h` 的 `PWM_OUT`）；**该脚复用串口 RXD / 下载脚**，见使用边界 |
| 占用片上资源 | **Timer0**（方式 1，中断号 1 / 向量 0x0B）+ ET0/EA + **PT0（高优先级）** + 约 4B RAM + 约 0.3KB ROM |
| 依赖 | `Board.h`（`PWM_OUT` / `FOSC_HZ`；本仓库放在 ADC 目录，见步骤 1）；模块自带 `Timer0.c/.h`（初始化）+ `PWM.c` 内的 Timer0 ISR |
| 前置条件 | ① 先 `PWM_Init()`（它负责启动 Timer0）；② **EA 由系统初始化最后统一打开**；③ 不要在 ISR 里调用 `PWM_SetPulseUs()`；④ **12MHz、12T 定标**（1 计数 = 1µs）；⑤ P3.0 是逻辑输出，驱动 LED/电机要加驱动级 |
| 性能 | 500Hz，2000 级（1µs）分辨率；占空比 = `pulse_us / 2000`；ISR 频率 500~1000 次/秒（取决于占空比） |
| 冲突提醒 | **Timer0 与 Music、两个事件版 KEY 的毫秒时基互斥**；P3.0 与串口下载 / UART RXD 互斥（UART 固定用 P3.0/P3.1；同场把 `PWM_OUT` 改到空闲脚，见使用边界） |

配套模块：[Music模块_P3.7扬声器_12MHz方波发声](../Music模块_P3.7扬声器_12MHz方波发声/README.md)（同样占用 Timer0，**互斥**）；[ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE](../ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md)（提供 `Board.h`，Timer1 与 PWM 不冲突）；[KEY模块_P3.2~P3.5_4键定时消抖事件](../KEY模块_P3.2~P3.5_4键定时消抖事件/README.md)（毫秒时基同样盯着 Timer0）。

---

## 一、接线与 PWM 原理

### 1.1 输出引脚与示波器接法

PWM 输出是 `Board.h` 里的：

```c
#define PWM_OUT P3_0      /* DIP40 第 10 脚 */
```

P3.0 输出的是 **0~5V 逻辑方波**，最直接的用法是**送示波器**：

```text
P3.0（第 10 脚） ────── 示波器探头（1× 或 10×）
GND（第 20 脚） ─────── 探头地夹
```

- 探头地夹接板子 GND，探针接 P3.0；1× 探头看到 0~5V，10× 探头示波器上显示 0~0.5V（记得乘 10）；
- 示波器设 **DC 耦合**、1ms/div、2V/div 左右；触发选 **上升沿**、电平约 2.5V，波形稳定；
- 500Hz 周期 2ms，正好 2 格；高电平宽度 = `pulse_us`，低电平 = `2000 - pulse_us`，可以直接用光标量；
- 若波形有振铃/过冲，串一个 100Ω~1kΩ 电阻再进探头，或改用 10× 探头（输入电容更小）。

**P3.0 是逻辑输出，不是功率输出**：驱动 LED / 电机必须加三极管 / MOS 驱动级（见 6.2 / 6.3）；示波器输入是高阻，直接接没问题。

**P3.0 复用串口 RXD**：STC 冷启动下载时，下载工具会通过 P3.0/P3.1 握手；PWM 一直在 P3.0 上翻转可能干扰下载。处理办法见使用边界第 2 条。

### 1.2 周期、脉宽、占空比

```text
周期     = PWM_PERIOD_US = 2000µs   → 频率 500Hz
脉宽     = pulse_us，范围 0 ~ 2000µs
占空比   = pulse_us / 2000
分辨率   = 1µs / 2000µs = 0.05%
```

| `pulse_us` | 占空比 | 输出 |
|------------|--------|------|
| 0 | 0% | 常低 |
| 500 | 25% | 高 500µs / 低 1500µs |
| 1000 | 50% | 高 1000µs / 低 1000µs |
| 1500 | 75% | 高 1500µs / 低 500µs |
| 2000 | 100% | 常高 |

2000 级分辨率远高于 8 位 ADC 的 256 级——如果做"ADC 采样 → PWM 输出"的闭环，PWM 不会成为新的量化瓶颈（ADC 才是）。

### 1.3 为什么"一个边沿只中断一次"

朴素做法是"每 1µs 中断一次，软件计数到 2000 翻转"——500Hz 下就是 **50 万次中断/秒**，12MHz 的 51 根本跑不动。

本模块反过来：**只在输出需要翻转的那一刻中断**。

- 高电平持续 `pulse_us` → 高电平结束时中断一次，切低；
- 低电平持续 `2000 - pulse_us` → 低电平结束时中断一次，切高；
- 每个周期 2 次中断（0%/100% 时 1 次），即 **500~1000 次/秒**。

中断里做三件事：算下一段时长、重装 Timer0、翻转引脚。**1µs 的分辨率来自 16 位定时器的计数精度，不是来自中断频率**——这是本模块最核心的设计。

### 1.4 12MHz 定标

Timer0 方式 1 是 16 位定时器，12MHz、12T 下 1 个计数 = 1µs：

```text
重装值 = 65536 - 下一段微秒数
```

所以：

- 周期 2000 → 500Hz；
- 脉宽 1 → 1µs；
- 16 位上限 65535µs → **最低频率约 15.3Hz**；要更低的频率得降晶振或软件分频。

**11.0592MHz 板子**：1 个计数 ≈ 1.085µs。同样的 2000 计数，周期变成约 2.17ms（≈461Hz），脉宽分辨率变成 1.085µs。要维持 500Hz，把周期计数改成 `2000 × 12 / 11.0592 ≈ 2170`，`PWM_PERIOD_US` 同步改 2170（脉宽上限也变 2170）。

---

## 二、源码解析

### 2.1 PWM.h

```c
#ifndef PWM_H
#define PWM_H

/* 高精度软件 PWM：Timer0 方式1，1us 分辨率
   周期 2000us = 500Hz，脉宽 0~2000us（分辨率 1us）
   2000 级远高于 ADC 的 8 位（256 级），不会引入额外量化误差 */
#define PWM_PERIOD_US     2000U
#define PWM_MAX_PULSE_US  PWM_PERIOD_US

/* 初始化 PWM 状态并启动 Timer0 */
void PWM_Init(void);

/* 设置高电平脉宽，单位 us，范围 0 ~ PWM_MAX_PULSE_US */
void PWM_SetPulseUs(unsigned int pulse_us);

#endif
```

两个宏把"周期"和"最大脉宽"绑在一起：`PWM_MAX_PULSE_US = PWM_PERIOD_US`，改周期时上限自动跟着变。接口只有两个函数——初始化和设脉宽，没有"设占空比"的浮点接口，应用层要百分比就自己算 `pulse = duty * 2000 / 100`。

### 2.2 PWM.c（全文）

```c
#include "Board.h"
#include "PWM.h"
#include "Timer0.h"

static volatile unsigned int pwm_pulse_us = 0;   /* 高电平脉宽，0~2000us */
static bit pwm_high = 0;                         /* 当前输出状态 */

void PWM_Init(void)
{
    PWM_OUT      = 0;
    pwm_pulse_us = 0;
    pwm_high     = 0;

    Timer0_Init(PWM_PERIOD_US);   /* PWM 模块自己按周期启动 Timer0 */
}

void PWM_SetPulseUs(unsigned int pulse_us)
{
    bit ea_save;

    if (pulse_us > PWM_MAX_PULSE_US)
    {
        pulse_us = PWM_MAX_PULSE_US;
    }

    /* 16 位变量写入要关中断，防止主程序写一半被 PWM 中断打断 */
    ea_save = EA;
    EA = 0;
    pwm_pulse_us = pulse_us;
    EA = ea_save;
}

/* Timer0 溢出中断：每次只处理一个边沿
   高电平时间 = pulse_us，低电平时间 = PWM_PERIOD_US - pulse_us
   这样占空比分辨率就是 1us（0.05%），而不是 50us 节拍的 2% */
void Timer0_Routine(void) interrupt 1 using 1
{
    unsigned int pulse_us;
    unsigned int next;
    bit new_high;

    pulse_us = pwm_pulse_us;

    if (pulse_us == 0)                  /* 0%：一直低 */
    {
        new_high = 0;
        next = PWM_PERIOD_US;
    }
    else if (pulse_us >= PWM_PERIOD_US) /* 100%：一直高 */
    {
        new_high = 1;
        next = PWM_PERIOD_US;
    }
    else if (pwm_high)                  /* 高电平结束，切低 */
    {
        new_high = 0;
        next = PWM_PERIOD_US - pulse_us;
    }
    else                                /* 低电平结束，切高 */
    {
        new_high = 1;
        next = pulse_us;
    }

    next = (unsigned int)(0 - next);    /* 65536 - next */
    TR0 = 0;
    TF0 = 0;                            /* 清掉可能已经置位的溢出标志 */
    TH0 = (unsigned char)(next >> 8);
    TL0 = (unsigned char)next;
    TR0 = 1;

    /* 先装好下一段时间再翻转引脚：
       每次引脚翻转都在“启动定时器之后固定几拍”，
       前后两拍的固定延迟相互抵消，占空比更准。 */
    pwm_high = new_high;
    PWM_OUT  = new_high;
}
```

### 2.3 Timer0.c / Timer0.h

```c
/* Timer0.h */
#ifndef TIMER0_H
#define TIMER0_H

/* Timer0：方式1（16位定时），1us 分辨率
   中断服务程序在 PWM.c 中，每个边沿只中断一次。
   由 PWM_Init() 调用，主程序不需要单独初始化 Timer0。
   只初始化定时器，不打开 EA；系统初始化最后统一 EA=1。
   period_us：PWM 周期，单位 us（12MHz、12T 下 1 个计数 = 1us） */
void Timer0_Init(unsigned int period_us);

#endif
```

```c
/* Timer0.c */
#include "Board.h"
#include "Timer0.h"

void Timer0_Init(unsigned int period_us)
{
    unsigned int reload;

    if (period_us == 0U)
    {
        period_us = 1U;      /* 防止 65536 - 0 回绕成 0 */
    }

    TMOD &= 0xF0;            /* 保留 Timer1 的设置 */
    TMOD |= 0x01;            /* Timer0 方式1：16位定时 */
    PT0 = 1;                 /* PWM 用高优先级，保证边沿准时 */

    /* 先装一个完整周期：65536 - period_us */
    reload = (unsigned int)(0 - period_us);
    TH0 = (unsigned char)(reload >> 8);
    TL0 = (unsigned char)reload;

    TF0 = 0;
    ET0 = 1;
    TR0 = 1;
    /* EA 由系统初始化最后统一打开，避免初始化中途进中断 */
}
```

七个设计点值得展开。

**① 一个边沿一次中断：把"分辨率"和"中断频率"解耦。** 500Hz 下若每 1µs 中断，就是 50 万次/秒；本模块只在翻转时中断，500~1000 次/秒。**分辨率由 16 位定时器的计数精度保证，不由中断频率保证**——这是软件 PWM 能做到 1µs 的关键。

**② 每次中断重装"下一段"的时长。** 高电平结束装低电平时长，低电平结束装高电平时长；0% / 100% 两个特殊分支装整周期，避免除零/负值。`next` 永远在 1~2000 之间，不会出现 0 或回绕。

**③ 先停表、清标志、装值、再开表。** `TR0=0; TF0=0; TH0/TL0=...; TR0=1;` 保证重装过程不被新的溢出打断，也清掉进入 ISR 时可能已经挂起的 `TF0`，避免刚开表就再进一次中断。

**④ 装完下一段再翻转引脚。** 引脚翻转发生在 `TR0=1` 之后固定几拍；高、低两个边沿都带同样的固定偏移，做占空比时大部分抵消。如果先翻转再装表，高/低两段的偏移会不对称，占空比会随脉宽漂移。

**⑤ 16 位共享变量用"关中断写"保护。** `pwm_pulse_us` 被主循环写、ISR 读；8051 写 16 位要两条指令，写到一半被 ISR 读到就会拿到"半新半旧"的值。`PWM_SetPulseUs()` 用 `ea_save = EA; EA = 0; ...; EA = ea_save;` 保护，且**恢复原来的 EA**，不会把系统中断误打开。

**⑥ PT0=1：PWM 用高优先级。** 边沿时刻不能被其他中断拖长，否则占空比抖动。代价是 PWM ISR 可以打断其他 ISR——其他中断服务要短，且不能和 PWM 抢同一个寄存器组（见设计点 ⑦）。

**⑦ `using 1`：独立寄存器组。** ISR 用 bank 1，不破坏主程序和其他 ISR 的 bank 0 现场；但**其他 ISR 不要也用 `using 1`**，否则会互相覆盖。`Timer0.c` 只做初始化、ISR 放在 `PWM.c`，是因为 ISR 要访问 `pwm_pulse_us` / `pwm_high`——**硬件层与状态放在同一个编译单元**，比把状态 `extern` 出去更内聚。

---

## 三、移植指南（怎么修改一下就能套用）

### 步骤 1：拷文件 + 理清 Board.h / Timer0 的归属

把 `PWM.c/.h`、`Timer0.c/.h` 拖进工程。还需要 `Board.h`：

- 本仓库把 `Board.h` 放在 **ADC 模块目录**，PWM 模块通过 `#include "Board.h"` 使用它；
- 实际工程建议把 `Board.h` 放到工程根目录并加入 Include Paths，**它是全工程共用的板级配置**，不属于某一个模块；
- `Board.h` 里已有 `#define PWM_OUT P3_0`，换输出脚只改这一行。

`Timer0.c/.h` 是 PWM 模块自带的：`Timer0_Init()` 只初始化、不打开 EA；ISR 在 `PWM.c`。**主程序不要再写一个 Timer0 初始化**，否则会覆盖 PWM 的配置。

main 的初始化顺序：

```c
PWM_Init();      /* 配置 Timer0、输出低、启动 */
EA = 1;          /* 系统初始化最后统一开总中断（PWM_Init 不碰 EA） */
```

### 步骤 2：换输出引脚 —— 只改 `Board.h` 一行

```c
#define PWM_OUT P3_0    /* 换成 P1_2 / P2_0 ... */
```

选脚提示：

- **P3.0 是 RXD / 下载脚**，见使用边界第 2 条；能换就换到空闲脚；
- 避开 P3.1（TXD）、P3.2~P3.5（KEY 4 键事件版）、P3.7（Music）、P1（ADC 数据总线）、P2.4~P2.7（ADC 控制）；
- 换到 P0 时注意开漏：输出高是弱上拉，驱动能力更弱，必须加驱动级；
- 换脚后 `PWM.c` 不用改——它只用 `PWM_OUT` 宏。

### 步骤 3：改周期 / 频率

```c
#define PWM_PERIOD_US 2000U    /* 500Hz */
```

频率 = `1e6 / PWM_PERIOD_US`（12MHz）。改周期后 `PWM_MAX_PULSE_US` 自动跟着变，`PWM_SetPulseUs()` 的上限也变。常见值：

| 周期 | 频率 | 分辨率级数 | 说明 |
|------|------|------------|------|
| 20000µs | 50Hz | 20000 | 舵机/低频，ISR 很轻 |
| **2000µs** | **500Hz** | **2000** | 默认，LED/电机都够 |
| 200µs | 5kHz | 200 | 1% 分辨率，ISR 2 万次/秒 |
| 100µs | 10kHz | 100 | 1% 分辨率，ISR 4 万次/秒，CPU 压力明显 |
| 50µs | 20kHz | 50 | 2% 分辨率，接近 12MHz 软件 PWM 上限 |

周期上限 65535µs（约 15.3Hz）；周期越小频率越高，但级数越少、ISR 越密。

### 步骤 4：占空比换算

```c
/* 百分比 → 脉宽（整数运算，避免浮点） */
unsigned int pulse = (unsigned int)((unsigned long)duty_percent * PWM_PERIOD_US / 100UL);
PWM_SetPulseUs(pulse);

/* 或者直接给微秒 */
PWM_SetPulseUs(1500);      /* 75% */
```

`PWM_SetPulseUs()` 只接受微秒；超过 2000 会被钳位到 2000（100%），0 就是常低。**不要传负数**（形参是 `unsigned int`）。

### 步骤 5：换晶振（12MHz → 11.0592MHz）

两种做法：

1. **保持 500Hz**：周期计数改成 `2000 × 12 / 11.0592 ≈ 2170`，`PWM_PERIOD_US` 改 2170；脉宽上限同步变 2170，分辨率变成 1.085µs；
2. **保持 2000 计数**：频率变成约 461Hz，分辨率 1.085µs，代码不改但频率不再是 500Hz。

两种都要重新算"百分比 → 脉宽"的上限；`Board.h` 的 `FOSC_HZ` 改成 11059200UL，方便其他模块统一。

### 步骤 6：换编译器

- `bit`、`sbit`、`interrupt 1 using 1`、`PT0` 是 Keil C51 写法；SDCC 对应 `__bit`、`__interrupt(1)`、`__using(1)`，`PT0` 用 `<8051.h>` 的位定义；
- `TMOD`、`TH0`、`TL0`、`TR0`、`TF0`、`ET0` 在 SDCC 的 `<8051.h>` 里都有；
- `unsigned int` 两边都是 16 位；`0 - next` 的无符号回绕行为一致；
- 模块没有 `code` 表，移植成本主要在中断关键字和 `bit` 类型。

---

## 四、扩展路线（改哪里能得到什么）

### 4.1 多路 PWM：一个定时器，多个通道

当前是"单定时器单通道"。多路（RGB、双电机）有两条路：

- **同周期多通道**：Timer0 仍按"最近的下一个边沿"中断，ISR 里维护多个通道的 `pulse[]` / `high[]`，每次找最小剩余时间重装；中断次数随边沿数增加，但 500Hz 下仍可控；
- **Timer2 自动重装定时**：89C52 的 Timer2 支持 16 位自动重装，抖动更小；用它做 1 路更稳的软件 PWM，但寄存器组和 ISR 都要另写；

### 4.2 呼吸灯（可选：把 PWM 当功率控制）

```c
unsigned int p;
for (p = 0; p <= 2000; p += 10) { PWM_SetPulseUs(p); DelayMs(10); }
for (p = 2000; p > 0; p -= 10)  { PWM_SetPulseUs(p); DelayMs(10); }
```

`DelayMs` 来自 Delay 模块；主循环要干别的就改成非阻塞节拍。视觉上 500Hz 远高于人眼闪烁阈值，看到的是平均亮度。

### 4.3 电机调速（可选：把 PWM 当功率控制）

电机不要从 0 直接跳到 100%：加一个斜坡（每 10ms 增减 1%），并避开"低占空比起转不了"的死区（比如 0~15% 直接跳过）。这些都在应用层做，PWM 模块只负责"给脉宽"。

### 4.4 互补输出 / 死区

半桥/全桥需要一对互补 PWM，且死区时间不能重叠。当前单通道模块不提供；扩展方向：

- 加 `PWM_SetDeadTimeUs()`，在 ISR 里先关两路、再按死区延时开另一路；
- 或者用带互补输出的专用驱动芯片，PWM 只给一路信号。

### 4.5 占空比 API

当前是"微秒"接口；应用层如果天天算百分比，可以加一层：

```c
void PWM_SetDutyPermille(unsigned int permille)   /* 0~1000 */
{
    PWM_SetPulseUs((unsigned int)((unsigned long)permille * PWM_PERIOD_US / 1000UL));
}
```

旧接口保留，新接口另加——接口演进的老规矩。

### 4.6 PWM + ADC 闭环

ADC 采样 → PID/阈值 → PWM 脉宽，就是最简单的闭环（温控、光控、电机稳速）。ADC 用 Timer1、PWM 用 Timer0，硬件上不冲突；注意 ADC 的 `0xFFFF` 超时要处理，PWM 的 `PWM_SetPulseUs()` 要在主循环调用（不要在 ADC ISR 里调用，避免关中断影响 PWM 边沿）。

---

## 五、资源占用

| 资源 | 占用情况 |
|------|----------|
| I/O | **P3.0** × 1（DIP40 第 10 脚，复用 RXD）；逻辑输出，需驱动级 |
| 定时器 | **Timer0**（方式 1，16 位，中断号 1 / 向量 0x0B） |
| 中断 | **ET0 + EA**；**PT0 = 1（高优先级）** |
| RAM | 约 4B（`pwm_pulse_us` 2B + `pwm_high` 1B + 局部） |
| ROM | 约 0.3KB（PWM.c + Timer0.c，视编译器优化） |
| CPU | ISR 500~1000 次/秒；每次几十条指令，约占 CPU 3~5%（12MHz，视占空比） |
| 分辨率 | 1µs / 2000µs = **0.05%**；2000 级 |

与其他模块同时使用：PWM 占 **Timer0 + P3.0**。Timer0 与 Music、两个事件版 KEY 的毫秒时基**直接冲突**；P3.0 与串口下载 / UART RXD 冲突（UART 用 Timer1 做波特率，与 PWM 的 Timer0 不冲突；只要把 `PWM_OUT` 改到空闲脚即可与 UART 同场）。P1/P2/P3.2~P3.5/P3.7 都不碰，引脚上只多一个 P3.0。完整冲突表见仓库根 README「硬件资源速记」。

---

## 六、使用边界（防坑清单）

1. **Timer0 只能有一个主人**：Music 也占 Timer0，两个事件版 KEY 的毫秒时基也默认来自 Timer0；Music 与 PWM 本身不同时使用，所以实际是"PWM 或 Music"与"KEY 时基"之间的二选一/让位（见步骤 1 与根 README 冲突表）。
2. **P3.0 是 RXD / 下载脚**：PWM 持续翻转可能干扰 STC 冷启动下载。下载时先让 PWM 停（不调 `PWM_Init` 或把 `PWM_OUT` 改脚），或改用其他引脚；用 [UART 模块](../UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发/README.md) 时它固定占 P3.0(RXD)/P3.1(TXD)，同场必须先把 `Board.h` 的 `PWM_OUT` 改到空闲脚。
3. **EA 由 main 最后打开**：`PWM_Init()` 只开 ET0，不开 EA；忘了 `EA=1` 就永远没有 PWM 输出，且没有任何报错。
4. **不要在 ISR 里调 `PWM_SetPulseUs()`**：它会关 EA 写 16 位变量；在 ISR 里关中断会破坏 PWM 自己的边沿时序。
5. **12MHz 定标**：换 11.0592MHz 必须按步骤 5 重算周期/脉宽，否则频率和分辨率都变。
6. **P3.0 是逻辑信号**：接示波器 / 后级没问题；驱动 LED / 电机必须加三极管 / MOS / 驱动芯片。
7. **若接 LED 注意极性**：LED 接成"VCC→LED→P3.0"时，亮的时间是低电平，占空比要按 `1 - pulse/2000` 算。
8. **0% / 100% 是特殊分支**：`pulse=0` 常低、`pulse>=2000` 常高；不要指望 1µs 和 1999µs 之外还有更细的调节。
9. **高优先级会打断其他 ISR**：PT0=1 保证边沿准时，但其他中断服务必须短；`using 1` 不要和其他 ISR 共用。
10. **周期上限 65535µs**：16 位定时器，最低约 15.3Hz；要更低频得降晶振或软件分频。PWM 也没有互补/死区，半桥全桥要自己扩。

> **模块定位**：仓库里第二个**自带硬件配置层**的模块（Timer0 初始化 + ISR 都在模块内），也是第一个**高优先级中断**、第一个**微秒级 PWM 输出**。它把"软件 PWM 分辨率不够"的常见印象翻了过来：**中断只发生在边沿，分辨率由定时器计数决定**——500Hz 下也能做到 1µs、2000 级。默认用法是把 P3.0 的 0~5V 逻辑方波送示波器观察；功率驱动只是它的可选扩展。
