# Timer1模块_12MHz_50us节拍_10kHzADC时钟

纯时基 / 时钟模块（硬件层）：**Timer1 方式 2（8 位自动重装），12MHz 下 50µs 中断一次**。ISR 同时做三件事：**每 50µs 翻转一次 `ADC_CLK`（10kHz 方波）**、维护 8 位 **50µs 自由计数**（`Timer1_GetTicks()` / `Timer1_DelayTicks()`）、**1000 次分频出 50ms 事件**（`Timer1_Take50ms()`）。**不占专用 I/O**，但会翻转 `Board.h` 里的 `ADC_CLK`（默认 P2.4）。

> 本模块就是 [ADC0808 README](../ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md) 里一直要求"自备"的那个 **Timer1 50µs ISR + 10kHz 时钟 + `Timer1_GetTicks()` / `Timer1_DelayTicks()`** 的原生实现；还多送了一个 50ms 采样节拍 `Timer1_Take50ms()`。
>
> ⚠ **三个必读注意点**：
> 1. **依赖 `Board.h`**：`Timer1.c` 包含 `Board.h` 并使用其中的 `FOSC_HZ`（重装值计算）和 `ADC_CLK`（ISR 翻转的引脚）；仓库里的 `Board.h` 在 ADC 目录（默认 `ADC_CLK = P2.4`、`FOSC_HZ = 12000000UL`），只拷 `Timer1.c/.h` 不拷 `Board.h` 会编译失败。
> 2. **`Timer1_Init()` 只开 ET1，不碰 `EA`**（与 Timer1·1ms 模块一致、与 Timer1·50ms 模块相反）：`main` 里必须自己补 `EA = 1;`，否则 50µs 中断不进、`Timer1_DelayTicks()` 死等、ADC0808 等待 EOC 也会变成死循环。
> 3. **和另外两个 Timer1 模块三选一**：本模块与 [Timer1·1ms](../Timer1模块_12MHz_1ms节拍/README.md)、[Timer1·50ms](../Timer1模块_12MHz_50ms节拍/README.md) 同名 `Timer1.c/.h`、同 `Timer1_Init(void)`、同 `Timer1_Routine` 中断 3——接口却各不相同，尤其 **`Timer1_GetTick()`（1ms 版，16 位累计毫秒）与 `Timer1_GetTicks()`（本模块，8 位 50µs 自由计数）只差一个字母**。
>
> 配套文章：[51单片机Timer1 50us节拍_12MHz_10kHzADC时钟模块的设计与实现（CSDN）](https://blog.csdn.net/2503_93333717/article/details/173006364)

## 模块信息

| 项目 | 说明 |
|------|------|
| 对外接口 | `void Timer1_Init(void)` —— Timer1 方式 2（8 位自动重装）、50µs 中断、`ADC_CLK` 每 50µs 翻转、只开 ET1（**EA 由 main 开**）；`unsigned char Timer1_Take50ms(void)` —— 距上次返回 1 后计数变化则返回 `1`（50ms 事件，**合并**错过的多次）；`unsigned char Timer1_GetTicks(void)` —— 8 位 **50µs 自由计数**（回绕）；`void Timer1_DelayTicks(unsigned char ticks)` —— 阻塞等待 `ticks` 个 50µs 节拍 |
| 占用引脚 | **无专用 I/O**；ISR 每 50µs 翻转 `Board.h` 的 `ADC_CLK`（默认 **P2.4**，接 ADC0808 的 CLK）；换脚只改 `Board.h` |
| 占用片上资源 | **Timer1**（方式 2，8 位自动重装，中断号 3 / 向量 0x1B）+ ET1（EA 由 main 开）+ `PT1 = 0` 低优先级 + ISR `using 2`（寄存器组 2，8B RAM；嵌套时 PWM 可抢占）+ 约 5B 静态 RAM + 约 0.25KB ROM；ISR 20kHz |
| 依赖 | `Board.h`（`FOSC_HZ` / `ADC_CLK`，仓库中位于 ADC 目录，也可自建）；`Timer1.h`；**与 Timer1·1ms、Timer1·50ms 模块互斥**（同 Timer1 / 中断号 3 / 同 `Timer1_Routine` / 同名 `Timer1.c/.h` / 同 `Timer1_Init(void)`）；与 Timer0 节拍 / Music / PWM / KEY / LED 不冲突（`PT1 = 0` 低优先级，PWM 可抢占；**UART 波特率也占 Timer1，互斥**） |
| 前置条件 | ① 工程 Include Paths 里有 `Board.h`；② `Timer1_Init()` 后 **main 里 `EA = 1`**；③ `Timer1_GetTicks()` / `Timer1_DelayTicks()` 都要求 `EA = 1` 计数才会走；④ `Timer1_Take50ms()` 只在单一上下文（主循环）调用，且至少每 **12.8s** 调一次（8 位 50ms 计数回绕）；⑤ `Timer1_GetTicks()` 差值窗口 < 256 tick = **12.8ms**；⑥ 不要与另外两个 Timer1 模块同时编译 |
| 时间基准 | **12MHz / 12T**：50µs = 50 个机器周期，方式 2 重装值 `256 − 50 = 206 = 0xCE`（`TH1 = TL1 = 0xCE`）；改 `Board.h` 的 `FOSC_HZ` 为 11059200 自动得 46 计数 / `0xD2`（≈49.91µs，−0.17%） |
| 计数范围 | 50µs 自由计数：8 位，0~255，**12.8ms 回绕**；50ms 事件计数：8 位，**约 12.8s 回绕**（`timer1_50ms_count`）；50ms 分频：`TICKS_50MS = 50000 / 50 = 1000` 个 50µs |

配套模块：[ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE](../ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md)（原生搭档：本模块提供 `Timer1_GetTicks()` / `Timer1_DelayTicks()` 并翻转 `ADC_CLK`；`Board.h` 两模块共用）；[Timer1模块_12MHz_1ms节拍](../Timer1模块_12MHz_1ms节拍/README.md)（同名文件的 1ms 累计变体，**互斥**；配 Delay / KEY 毫秒时基）；[Timer1模块_12MHz_50ms节拍](../Timer1模块_12MHz_50ms节拍/README.md)（同名文件的 50ms 取走式秒表变体，**互斥**；`Timer1_TakeTick()` / `Timer1_Reload()`）；[Delay模块_Timer1节拍驱动_差值毫秒延时](../Delay模块_Timer1节拍驱动_差值毫秒延时/README.md)（要 `Timer1_GetTick()` 累计毫秒；本模块没有该接口，需在 ISR 里加 ÷20 的 1ms 计数才可共存，见扩展路线 6.1）；[矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖](../矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖/README.md)（硬依赖 Timer1·1ms 版 `Timer1_GetTick()` + `TIMER_TICK_MS`；本模块只有 `Timer1_GetTicks()`（复数）/ `Timer1_DelayTicks()` / `Timer1_Take50ms()` 与 `TIMER1_TICK_US`，不能直接替用，且它还要 P1 整口，与 ADC0808 冲突）。

---

## 一、三个 Timer1 模块怎么选

仓库现在在 **Timer1（中断号 3 / 向量 0x1B）** 上有三个互斥模块：都自带 `Timer1.c/.h`、同名 `Timer1_Init(void)`、同 `Timer1_Routine` 中断，**同一工程只能编译一个**：

| 特征 | **Timer1·50µs（本模块）** | Timer1·1ms | Timer1·50ms |
|------|--------------------------|------------|-------------|
| 中断周期 / 定时方式 | **50µs / 方式 2（8 位自动重装）** | 1ms / 方式 1（16 位软件重装） | 50ms / 方式 1（16 位软件重装） |
| 重装值（12MHz） | **`0xCE`（256−50）** | `0xFC18`（65536−1000） | `0x3CB0`（65536−50000） |
| 对外接口 | `Timer1_Init()` / `Timer1_GetTicks()` / `Timer1_DelayTicks()` / `Timer1_Take50ms()` | `Timer1_Init()` / `Timer1_GetTick()` | `Timer1_Init()` / `Timer1_Reload()` / `Timer1_TakeTick()` |
| 核心语义 | **50µs 自由计数（8 位）+ 50µs 阻塞延时 + 每 1000 次给一个 50ms 事件（8 位差值、会合并）**；ISR 翻转 `ADC_CLK` | 16 位累计毫秒、只读不清零（差值用） | 取走清零的 50ms 节拍数 + `Reload()` 对齐清零 |
| `Timer1_Init()` 与 EA | **只开 ET1，EA 由 main 开** | 只开 ET1，EA 由 main 开 | **ET1 + EA 一起开** |
| 回绕 | 50µs 计数 12.8ms；50ms 事件计数 12.8s | 65.536s | 约 54.6 分钟 |
| 额外依赖 | **`Board.h`（`FOSC_HZ` / `ADC_CLK`）** | 仅 `REGX51.H` | 仅 `REGX51.H` |
| 优先级 / 寄存器组 | `PT1 = 0` 低优先级；ISR `using 2`（寄存器组 2） | 默认低优先级 | 默认低优先级 |
| 原生搭档 | **ADC0808（10kHz 时钟 + 超时/建立时间延时 + 可选 50ms 采样节拍）** | Delay（差值法）、KEY 毫秒时基 | 秒表 / 粗节拍 |

> ⚠ **两个"一字之差"**：
> - **`Timer1_GetTick()`**（单数，1ms 版）= 16 位**累计毫秒**，只读不清零，给 Delay 做差值；
> - **`Timer1_GetTicks()`**（复数，本模块）= 8 位 **50µs 自由计数**，12.8ms 回绕，给 ADC 做短超时。
>
> 再加上三个模块的 `Timer1_Init(void)` 签名完全一样、文件名都是 `Timer1.c/.h`：**换模块不是改参数，而是换接口、换算、EA 约定，甚至换依赖（`Board.h`）**。拷文件前先认准目录。

**与 ADC0808 契约的对应关系**（[ADC README](../ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md) 步骤 1 要求的四件事，本模块全部提供）：

| ADC0808 的要求 | 本模块的对应实现 |
|----------------|------------------|
| `void Timer1_Init(void)` 启动 50µs 节拍，开 ET1/TR1 | `Timer1_Init()`：方式 2、`TH1 = TL1 = 0xCE`、`PT1 = 0`、`ET1 = 1`、`TR1 = 1`（EA 由 main 开） |
| `unsigned char Timer1_GetTicks(void)` 50µs 计数（只用低 8 位） | `Timer1_GetTicks()` 返回 8 位 `timer1_tick_count`（每个 50µs +1） |
| `void Timer1_DelayTicks(unsigned char n)` 阻塞 n 个 50µs | `Timer1_DelayTicks(n)`：`start = timer1_tick_count; while ((unsigned char)(timer1_tick_count - start) < n);` |
| ISR 每 50µs 翻转 `ADC_CLK` | `Timer1_Routine(void) interrupt 3 using 2` 首句 `ADC_CLK = ~ADC_CLK;` |
| （额外）50ms 周期采样节拍 | `Timer1_Take50ms()`：1000 次 × 50µs，8 位计数差值判断，无读-清竞争 |

---

## 二、50µs 与两个回绕周期怎么算

### 2.1 12MHz / 12T

```text
1 个机器周期 = 12 / 12MHz = 1µs
50µs = 50 个机器周期
方式 2 是 8 位自动重装：TMR_COUNTS = (FOSC_HZ / 12) × 50 / 1,000,000 = 50
重装值 TMR_RELOAD = 256 − 50 = 206 = 0xCE → TH1 = TL1 = 0xCE
```

方式 2 溢出时硬件自动把 `TH1` 装回 `TL1`，**不需要在 ISR 里重装**——比方式 1 少了指令、节拍抖动更小。头文件/源码里的 `#error` 只检查了 `TMR_RELOAD > 255`（方式 2 的 8 位上限；12MHz 下 `TIMER1_TICK_US` 最大 255µs）。

### 2.2 11.0592MHz 板子

把 `Board.h` 里的 `FOSC_HZ` 改成 `11059200UL`，宏自动算：

```text
TMR_COUNTS = (11,059,200 / 12) × 50 / 1,000,000 = 921,600 × 50 / 1,000,000 = 46.08 → 46（整数截断）
TMR_RELOAD = 256 − 46 = 210 = 0xD2
实际 50µs 节拍 = 46 × 12 / 11.0592µs ≈ 49.913µs（偏短 0.17%）
ADC_CLK = 1 / (2 × 49.913µs) ≈ 10.017kHz（目标 10kHz，偏差 0.17%）
```

0.17% 的误差对 ADC 转换时间和超时预算可以忽略；`Board.h` 的 `FOSC_HZ` 必须与板上晶振一致——本模块的重装值直接从它算，不是从 `Timer1.c` 里的宏算。

### 2.3 一条 50µs 中断，三路输出

```text
50µs 中断（方式 2 自动重装，20kHz）
  ├─> ADC_CLK = ~ADC_CLK     每 50µs 翻转 → 周期 100µs → 10kHz 方波
  ├─> timer1_tick_count++    8 位 50µs 自由计数（12.8ms 回绕）→ Timer1_GetTicks() / Timer1_DelayTicks()
  └─> if (--tick_50us == 0)  tick_50us 16 位递减（初值 1000 = 50000 / 50）
        ├─ tick_50us = 1000
        └─ timer1_50ms_count++  8 位 50ms 计数（约 12.8s 回绕）→ Timer1_Take50ms()
```

- **50µs 自由计数** `timer1_tick_count`：8 位，0~255，**12.8ms 回绕**；只适合做 < 12.8ms 的差值超时（ADC 的 20 tick = 1ms、200 tick = 10ms 都在范围内）。
- **50ms 计数** `timer1_50ms_count`：8 位，**约 12.8s 回绕**；`Timer1_Take50ms()` 用"当前值 ≠ 上次值"判断事件，不做读后清零，没有读-清竞争。

---

## 三、源码解析

### 3.1 Timer1.h（全文）

```c
#ifndef TIMER1_H
#define TIMER1_H

/* Timer1：方式2（8位自动重装），50us 中断一次
   同时完成三件事：
   1. ADC_CLK 每 50us 翻转一次，给 ADC0808 提供 10kHz 时钟；
   2. 累计 1000 次 = 50ms，置位内部标志通知主程序采样；
   3. 提供一个 50us 为单位的定时器延时接口。 */
#define TIMER1_TICK_US   50

/* 只初始化 Timer1，不打开 EA；系统初始化最后统一 EA=1 */
void Timer1_Init(void);

/* 取走 50ms 事件：返回 1 表示 50ms 到，返回 0 表示还没到。
   内部用 50ms 计数器差值判断，不做“读标志再清零”，无读-清竞争；
   主程序不需要直接操作中断里的变量。 */
unsigned char Timer1_Take50ms(void);

/* 返回 50us 自由计数器的当前值（8 位，回绕）。
   用于超时判断，调用前必须保证 EA = 1。 */
unsigned char Timer1_GetTicks(void);

/* 定时器延时：等待 ticks 个 50us 节拍（ticks=1 约 0~50us，ticks=2 约 50~100us）
   8 位计数器回绕由无符号减法自动处理；当前只用到 1~2 个节拍。
   调用前必须保证 EA = 1。 */
void Timer1_DelayTicks(unsigned char ticks);

#endif
```

> 头文件注释第 2 条写"置位内部标志通知主程序采样"——那是设计意图的简写；`.c` 里实际**没有标志位**，而是用 8 位计数器 `timer1_50ms_count` 与调用方保存的 `last_count` 比较（`Timer1_Take50ms()`）。以 `.c` 为准，这样反而避免了"读标志再清零"被中断打断的竞争。另外本模块用 `TIMER1_H` 保护宏，而 Timer1·1ms / 50ms 用的是 `__TIMER1_H__`——虽然文件名相同，保护宏不同；但 `Timer1.c` 重名，一样不能同时编译。

### 3.2 Timer1.c（全文）

```c
#include "Board.h"
#include "Timer1.h"

#define TMR_COUNTS  ((FOSC_HZ / 12UL) * TIMER1_TICK_US / 1000000UL)
#define TMR_RELOAD  (256UL - TMR_COUNTS)

#define TICKS_50MS  (50000U / TIMER1_TICK_US)    /* 1000 × 50us = 50ms */

#if (TMR_RELOAD > 255UL)
#error "TMR_RELOAD out of range: check FOSC_HZ / TIMER1_TICK_US"
#endif

static volatile unsigned char timer1_50ms_count = 0;
static volatile unsigned int  tick_50us = TICKS_50MS;
static volatile unsigned char timer1_tick_count = 0;

void Timer1_Init(void)
{
    TMOD &= 0x0F;           /* 保留 Timer0 的设置 */
    TMOD |= 0x20;           /* Timer1 方式2：8位自动重装（T1 的 M1M0=10） */

    TH1 = (unsigned char)TMR_RELOAD;    /* 256 - 50 = 206 */
    TL1 = (unsigned char)TMR_RELOAD;

    TF1 = 0;
    PT1 = 0;                /* 低优先级，PWM 可以抢占 */
    ET1 = 1;
    TR1 = 1;
    /* EA 由系统初始化最后统一打开，避免初始化中途进中断 */
}

/* 使用寄存器组 2：Timer0 用组 1，两者嵌套时不会互相破坏 */
void Timer1_Routine(void) interrupt 3 using 2
{
    ADC_CLK = ~ADC_CLK;     /* 10kHz ADC 时钟 */
    timer1_tick_count++;    /* 50us 自由计数器，供定时器延时使用 */

    if (--tick_50us == 0)   /* 16 位递减，不用 32 位比较库 */
    {
        tick_50us = TICKS_50MS;
        timer1_50ms_count++;    /* 50ms 计数器，主程序用差值判断 */
    }
}

/* 取走 50ms 事件：内部用 50ms 计数器比较，不需要“读标志再清零”，
   因此不存在读-清之间被中断插入导致丢事件的问题。
   计数器 8 位，约 12.75 秒回绕一次；主循环持续运行时不会漏。 */
unsigned char Timer1_Take50ms(void)
{
    static unsigned char last_count = 0;
    unsigned char now = timer1_50ms_count;

    if (now != last_count)
    {
        last_count = now;
        return 1;
    }

    return 0;
}

/* 返回 50us 自由计数器当前值 */
unsigned char Timer1_GetTicks(void)
{
    return timer1_tick_count;
}

/* 定时器延时：等待 ticks 个 50us 节拍
   8 位自由计数器回绕由无符号减法自动处理
   调用前必须保证 EA = 1，否则计数器不会更新 */
void Timer1_DelayTicks(unsigned char ticks)
{
    unsigned char start;

    if (ticks == 0)
    {
        return;
    }

    start = timer1_tick_count;
    while ((unsigned char)(timer1_tick_count - start) < ticks)
    {
        ;
    }
}
```

八个设计点值得展开。

**① 方式 2（8 位自动重装）。** 溢出时硬件自动从 `TH1` 重装 `TL1`，ISR 里**没有重装语句**——比方式 1 少几条指令、节拍抖动更小。代价是单次定时上限只有 255 个计数（12MHz 下 255µs），所以更长的 50ms 只能靠软件分频。

**② ISR 三件事，各司其职。** `ADC_CLK` 翻转（10kHz 时钟）+ 8 位 50µs 自由计数 + 16 位递减到 0 后 50ms 计数递增。用 **16 位递减**（`--tick_50us == 0`）而不是 32 位比较，避免把 32 位库函数拉进中断、拖长 ISR。ISR 里没有任何业务逻辑。

**③ `using 2`：ISR 独占寄存器组 2。** Keil C51 的 `using 2` 让 ISR 用 R0~R7 的组 2，与默认组 0 的 main / 其它 ISR 不共用寄存器，进出中断不用压栈保护，嵌套（比如高优先级 PWM 抢占）时不会互相破坏现场。代价是**固定占 8B RAM**。源注释写"Timer0 用组 1"——仓库里 Timer0 节拍模块的 ISR 实际没写 `using`（用默认组 0）；不管 Timer0 在哪一组，Timer1 独占组 2 都不会和它抢寄存器。

**④ `Timer1_Init()` 只开 ET1，不碰 EA；`PT1 = 0` 低优先级。** 总中断由 main 统一打开（`EA = 1`），初始化完成前不进中断；`PT1 = 0` 让 Timer1 保持低优先级，高优先级的 PWM（PT0）可以抢占它。`TMOD &= 0x0F; TMOD |= 0x20;` 只动高半字节，保留 Timer0 的方式配置。

**⑤ `Timer1_Take50ms()` 用"计数器差值"而不是"置位标志、读后清零"。** ISR 只 `timer1_50ms_count++`；函数比较 `now != last_count`，变了就更新 `last_count` 并返回 1。**不存在"读完标志还没清零就被中断置位"的竞争**，也不需要关中断。代价是**事件会合并**：主循环卡了 200ms 才来调，它只返回一次 1，不会告诉你"过了 4 个 50ms"。

**⑥ `Timer1_GetTicks()` / `Timer1_DelayTicks()` 是 8 位自由计数 + 无符号差值。** 8 位计数 12.8ms 回绕，`(unsigned char)(now - start)` 的差值在窗口 < 256 tick 时天然正确；`DelayTicks(1)` 是"等到下一个 tick 边界"（0~50µs），`DelayTicks(n)` 约 (n−1)×50µs ~ n×50µs。`ticks == 0` 直接返回；循环里只读 `timer1_tick_count`（volatile），要求 `EA = 1` 否则计数器不走。

**⑦ 依赖 `Board.h` 的 `FOSC_HZ` 与 `ADC_CLK`。** 重装值从 `Board.h` 的 `FOSC_HZ` 算（不是 `Timer1.c` 自己 define）；ISR 翻转的 `ADC_CLK` 也是 `Board.h` 的宏（默认 `P2_4`）。这样换晶振、换时钟脚都只改 `Board.h` 一处——与 ADC0808 共用同一份板级定义。

**⑧ 编译期检查 + 整数分频。** `#if (TMR_RELOAD > 255UL) #error` 守住方式 2 的 8 位上限（`TMR_COUNTS` 必须 ≥ 1 且 ≤ 255）；`TICKS_50MS = 50000U / TIMER1_TICK_US` 用整数除法，选 50 的约数（20 / 50 / 100 / 125 / 250）才能整除 50000 得到精确 50ms。

---

## 四、怎么用：ADC 时钟 + 50µs 延时 + 50ms 事件

### 4.1 最小主循环（50ms 事件）

```c
#include <REGX51.H>
#include "Timer1.h"

void main(void)
{
    Timer1_Init();          /* 方式2、50µs、只开 ET1 */
    EA = 1;                 /* ★ 必须：EA=1 后 50µs 中断才开始跑 */

    while (1)
    {
        if (Timer1_Take50ms())      /* 距上次返回 1 已过 50ms（可能合并了多次） */
        {
            /* 每 50ms 做一次的任务 */
        }
    }
}
```

### 4.2 配 ADC0808（本模块的原生用途）

把 `Timer1.c/.h`、`ADC0808.c/.h`、`Board.h` 一起加入工程（`Board.h` 只需一份）：

```c
#include <REGX51.H>
#include "Timer1.h"
#include "ADC0808.h"

void main(void)
{
    unsigned int v;

    Timer1_Init();          /* 只开 ET1：方式2、50µs、翻转 ADC_CLK 的准备 */
    ADC0808_Init();         /* 控制脚归零、P1 置输入态 */
    EA = 1;                 /* ★ 必须：EA=1 后 50µs 中断才开始翻转 ADC_CLK、计时 */

    while (1)
    {
        if (Timer1_Take50ms())          /* 每 50ms 采一次 */
        {
            v = ADC0808_Read();         /* 阻塞约 6.5ms；返回 0~255，0xFFFF = 超时 */
            if (v <= 0xFF)
            {
                /* 使用采样值 */
            }
        }
    }
}
```

> `ADC0808_Read()` 内部的 `Timer1_GetTicks()` / `Timer1_DelayTicks(2)` 都靠这个 50µs 中断；**`EA = 1` 漏掉时两次 EOC 等待都会变成死循环**，不会返回 `0xFFFF`。

### 4.3 50µs 延时与短超时（`Timer1_DelayTicks` / `Timer1_GetTicks`）

```c
/* START 脉冲保持 2 个 50µs 节拍：约 50~100µs */
Timer1_DelayTicks(2);

/* 自己写一个 < 12.8ms 的短超时：20 tick = 1ms */
unsigned char t0 = Timer1_GetTicks();
while ((unsigned char)(Timer1_GetTicks() - t0) < 20U)
{
    /* 等 1ms（期间 EA 必须为 1） */
}
```

- `Timer1_DelayTicks(0)` 立即返回；`DelayTicks(1)` 等到下一个 tick 边界（约 0~50µs）；`DelayTicks(n)` 约 (n−1)×50µs ~ n×50µs；
- `Timer1_GetTicks()` 是 8 位自由计数（50µs/个，12.8ms 回绕），差值必须用 `(unsigned char)(now - start)`；**只能在 < 256 tick（12.8ms）的窗口里用**。

### 4.4 50ms 事件的轮询语义（`Timer1_Take50ms`）

```c
if (Timer1_Take50ms()) { /* 距上次返回 1 至少 50ms */ }
```

- 每次调用只看"50ms 计数是否变过"：变了返回 1 并记住新值，否则返回 0；
- 主循环慢了（比如 200ms 才来一次）也只返回一次 1——**它是"到点事件"不是"节拍计数器"**；要计数/补偿多次，用软件累加或在应用层自己记时间；
- 8 位 50ms 计数约 **12.8s** 回绕：主循环必须至少每 12.8s 调一次；`Timer1_Take50ms()` 内部用静态 `last_count`，**只在主循环一处调用**，不要在主循环和中断里同时调。

### 4.5 硬件清单

| 部件 | 接法 |
|------|------|
| 主控 | STC89C52 / AT89S52，12MHz（11.0592MHz 改 `Board.h` 的 `FOSC_HZ`） |
| 节拍 / 时钟 | 片上 Timer1；`ADC_CLK`（`Board.h` 默认 P2.4）接 ADC0808 的 CLK |
| 下载 | P3.0/P3.1 接 USB-TTL |

---

## 五、移植指南（怎么修改一下就能套用）

### 步骤 1：拷文件 + 准备 `Board.h` + 初始化 + **main 里 `EA = 1`**

把 `Timer1.c/.h` 拖进工程；再准备一份 `Board.h`（可直接用 ADC 目录里那份，或自建至少含 `FOSC_HZ` 与 `ADC_CLK` 的头文件）：

```c
#include <REGX51.H>
#define FOSC_HZ     12000000UL
#define ADC_CLK     P2_4          /* ISR 里每 50µs 翻转的引脚 */
```

把 `Board.h` 所在目录加入 Include Paths；`main` 开头：

```c
Timer1_Init();      /* 方式2、TH1=TL1=0xCE、PT1=0、ET1=1、TR1=1；不碰 EA */
EA = 1;             /* ★ 总中断由 main 开关；漏了 50µs 中断不进、DelayTicks 死等 */
```

不占专用 I/O（只翻转 `ADC_CLK`），不需要其它源文件。

### 步骤 2：换晶振（12MHz ↔ 11.0592MHz）

只改 `Board.h` 一行：

```c
#define FOSC_HZ 11059200UL     /* 11.0592MHz；12MHz 时写 12000000UL */
```

| 晶振 | 机器周期 | 50µs 计数 | 重装值（方式 2） | 实际 50µs 节拍 / ADC 时钟 |
|------|----------|-----------|------------------|---------------------------|
| 12MHz | 1µs | 50 | `0xCE`（206） | 正好 50µs / 10kHz |
| 11.0592MHz | ≈1.085069µs | 46（46.08 截断） | `0xD2`（210） | ≈49.913µs（−0.17%）/ ≈10.017kHz |

0.17% 的偏差对 ADC 转换（约 6.4ms）和超时（1ms / 10ms）影响可忽略。

### 步骤 3：改 50µs 周期 / ADC 时钟频率

```c
#define TIMER1_TICK_US 50   /* Timer1.h；改成 20、100… */
```

- 12MHz 下 `TMR_COUNTS = 1.0 × TIMER1_TICK_US`（µs → 计数），重装值 `256 − TMR_COUNTS` 必须落在 1~255 → **12MHz 下 tick 最大 255µs**；
- 改成 100µs：重装 `0x9C`（156），`ADC_CLK` 变 5kHz，ADC 转换时间约 12.8ms、超时预算要同步 ×2（见 [ADC README](../ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md) 步骤 3）；
- 改成 20µs：重装 `0xEC`（236），`ADC_CLK` 变 25kHz，但 ISR 变 50kHz（12MHz 下每 20µs 只有 20 个机器周期）——**不现实**；
- `TICKS_50MS = 50000 / TIMER1_TICK_US` 是整数除法：想保持 50ms 事件精确，选 50000 的约数（20 / 50 / 100 / 125 / 250 µs）。

### 步骤 4：Timer1 只有一个主人——与 Timer1·1ms、Timer1·50ms、UART 互斥

三个节拍模块都实现 Timer1 初始化 + ISR，中断号同为 3、向量同为 0x1B，且**同名 `Timer1.c/.h`、同名 `Timer1_Init(void)`、同名 `Timer1_Routine` 中断**；此外 UART 也用 Timer1 做波特率发生器：

- 本模块：50µs、方式 2、`Timer1_GetTicks()` / `Timer1_DelayTicks()` / `Timer1_Take50ms()`、只开 ET1、依赖 `Board.h`；
- Timer1·1ms：1ms、方式 1、`Timer1_GetTick()`（累计毫秒、16 位）、只开 ET1、仅 `REGX51.H`；
- Timer1·50ms：50ms、方式 1、`Timer1_TakeTick()` + `Timer1_Reload()`、**Init 会开 EA**、仅 `REGX51.H`；
- **只能编译一个**。用 ADC0808 就必须用本模块（或自己写等价的 50µs ISR）；用 Delay 就用 Timer1·1ms；秒表用 Timer1·50ms；
- **要 ADC + Delay 同场**：按 [ADC README](../ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md) 步骤 1，在本模块的 50µs ISR 里加一个 ÷20 的 1ms 累计计数 + `Timer1_GetTick()`（接口照 1ms 版），一份 ISR 同时喂 ADC 与 Delay（见扩展路线 6.1）；
- **UART 模块**（[README](../UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发/README.md)）把 Timer1 设为方式 2、`TH1 = TL1 = 0xFD`、`TR1 = 1`（不开 ET1、无 Timer1 中断）做 9600bps 波特率：Timer1 外设被它独占，与本模块、Timer1·1ms / 50ms、Delay、ADC0808 全部互斥（若本模块 ET1 开着，307.2kHz 溢出率会拖死 CPU）；要 ADC + UART 同场，只能把 UART 波特率改到 Timer2（UART README 步骤 4）；
- 与 Timer0 三个节拍变体、Music、PWM、KEY、LED **不冲突**（`PT1 = 0` 低优先级，PWM 可抢占；`using 2` 避免嵌套抢寄存器）；本模块只动 `TMOD` 高半字节，保留 Timer0 配置。

### 步骤 5：EA 开关、优先级与寄存器组

- `Timer1_Init()` 只开 ET1，不碰 EA；`EA = 1` 放在所有外设初始化之后（尤其 `ADC0808_Init()` 之后），避免初始化中途进中断；
- `Timer1_GetTicks()` / `Timer1_DelayTicks()` 都要求 `EA = 1` 才会推进；`Timer1_Take50ms()` 只读 8 位变量，不需要关中断；
- `PT1 = 0`：Timer1 低优先级，高优先级的 PWM（PT0）可以抢占——`using 2` 让被抢占时现场不被破坏；
- `using 2` 固定占寄存器组 2（8B RAM）：RAM 很紧或工程中另有代码也用组 2 时检查一下；换编译器时要改写法（见步骤 6）。

### 步骤 6：换编译器

- `interrupt 3` 在 SDCC 写作 `__interrupt(3)`；`using 2` 在 SDCC 写作 `__using(2)`（或去掉 `using`，由编译器保存现场，少占 8B RAM 但 ISR 变长）；
- `volatile`、`unsigned char` / `unsigned int`（16 位）行为一致；
- `Board.h` 的 `<REGX51.H>` 换成 `<8051.h>`，`sbit` 写法按目标编译器改；`TMOD/TH1/TL1/TR1/TF1/ET1/PT1/EA` 都在 `<8051.h>` 里。

---

## 六、扩展路线（改哪里能得到什么）

### 6.1 同时喂 ADC0808 与 Delay：在 50µs ISR 里加 ÷20 的 1ms 计数

本模块没有 `Timer1_GetTick()`（16 位累计毫秒），不能直接配 `DelayMs()`。要 ADC + Delay 同场，在 Timer1.c 里加：

```c
static volatile unsigned int tick_1ms = 0;

/* 在 Timer1_Routine() 里 timer1_tick_count++ 之后加： */
static unsigned char div20 = 0;   /* 注意：静态局部放 ISR 会被编译器放静态区，建议提成文件级 static */
if (++div20 >= 20) { div20 = 0; tick_1ms++; }

unsigned int Timer1_GetTick(void)   /* 和 Timer1·1ms 模块同名同语义，供 Delay 差值 */
{
    unsigned int t;
    bit ea_backup = EA;
    EA = 0;
    t = tick_1ms;
    EA = ea_backup;
    return t;
}
```

这样一份 50µs ISR 同时提供 ADC 的 `Timer1_GetTicks()` / `Timer1_DelayTicks()`、Delay 的 `Timer1_GetTick()`（16 位累计毫秒，65.5s 回绕）和 `Timer1_Take50ms()`。**不要再另外编译 Timer1·1ms 模块**。

### 6.2 用 `Timer1_Take50ms()` 做 50ms 周期任务

每 50ms 读一次 ADC、刷新显示、上报串口等（见 4.2）。它只报"变过"一次、会合并错过的节拍——适合固定周期任务，不适合计数；要计数就自己累加或在主循环里读更多次。

### 6.3 改 ADC 时钟频率（放慢容易、加快难）

- 放慢到 100µs（`TIMER1_TICK_US 100`，`ADC_CLK` 5kHz）：ISR 从 20kHz 降到 10kHz，CPU 占用减半；ADC 转换时间约 12.8ms，超时预算要 ×2；
- 加快到 20µs：ISR 50kHz，12MHz 下每 20µs 只有 20 个机器周期，不可行；
- 任何改动都要把 ADC 的转换时间、`Timer1_DelayTicks(2)` 的脉宽、超时 tick 数三处一起重算（ADC README 步骤 3）。

### 6.4 8 位计数不够用

- `timer1_tick_count` 8 位 → **12.8ms** 回绕：超时窗口 < 12.8ms 才安全；要更长可把它改成 16 位（多 1B RAM，ISR 多几条指令）；
- `timer1_50ms_count` 8 位 → **约 12.8s** 回绕：主循环至少每 12.8s 调一次 `Timer1_Take50ms()`；长时间统计（如运行时计数）在应用层用 16/32 位累加。

### 6.5 不接 ADC，只借 50µs / 50ms 时基

本模块仍可当通用 50µs 延时 + 50ms 事件时基：但 ISR 仍会翻转 `ADC_CLK` 所在引脚——要么把 `Board.h` 的 `ADC_CLK` 指到一个空闲脚，要么删掉 ISR 里的 `ADC_CLK = ~ADC_CLK;`（那样就变成纯 50µs 定时器）。

---

## 七、资源占用

| 资源 | 占用情况 |
|------|----------|
| I/O | **无专用 I/O**；ISR 每 50µs 翻转 `ADC_CLK`（`Board.h` 默认 P2.4，接 ADC0808 CLK） |
| 定时器 | **Timer1**（方式 2，8 位自动重装，中断号 3 / 向量 0x1B）；`PT1 = 0` 低优先级 |
| 中断 | **ET1 + EA**（ET1 在 `Timer1_Init()` 内打开；**EA 由 main 打开**）；ISR `using 2` |
| RAM | 约 **5B** 静态（`timer1_50ms_count` 1B + `tick_50us` 2B + `timer1_tick_count` 1B + `Take50ms` 的 `last_count` 1B）+ **寄存器组 2 共 8B**（`using 2`）+ 栈开销 |
| ROM | 约 0.25KB（初始化 + ISR + 三个接口） |
| CPU | ISR 20kHz；12MHz 下每 50µs 只有 50 个机器周期，约占 CPU **三到四成**（与 ADC README 口径一致；`using 2` 减少了现场保护开销，ISR 本身只翻转 + 计数） |
| 计数范围 | 50µs 自由计数：8 位，**12.8ms 回绕**；50ms 事件计数：8 位，**约 12.8s 回绕**；50ms = 1000 × 50µs |

与其他模块同时使用：本模块**不占专用 I/O**，但占 **Timer1 的中断向量**并翻转 `ADC_CLK`。它是 ADC0808 的原生 Timer1 层；与 Timer1·1ms / Timer1·50ms 三选一（要共存只能把逻辑并进这一个 50µs ISR）；与 Timer0 三个节拍变体、Music、PWM、KEY、LED 均可同场（`PT1 = 0`，PWM 可抢占）。

---

## 八、使用边界（防坑清单）

1. **`EA = 1` 不能忘**：`Timer1_Init()` 只开 ET1、不碰 EA；不补 `EA = 1` 时 50µs 中断不进、`ADC_CLK` 不翻转、`Timer1_GetTicks()` 不动、`Timer1_DelayTicks()` 死等、ADC0808 的 EOC 超时变成死循环。
2. **必须带 `Board.h`**：`Timer1.c` 直接 `#include "Board.h"` 并用 `FOSC_HZ`（算重装值）与 `ADC_CLK`（ISR 翻转的脚）；仓库里 `Board.h` 在 ADC 目录（默认 `ADC_CLK = P2.4`、`FOSC_HZ = 12000000UL`）。只拷 `Timer1.c/.h` 会编译失败。
3. **与 Timer1·1ms、Timer1·50ms 三选一**：三者同名 `Timer1.c/.h`、同 `Timer1_Init(void)`、同 `Timer1_Routine` 中断 3；本模块是 `Timer1_GetTicks()`（**复数**，8 位 50µs 自由计数）——别和 1ms 版的 `Timer1_GetTick()`（**单数**，16 位累计毫秒）搞混；50ms 版 `Timer1_Init()` 还会开 EA。不能同编。
4. **`Timer1_GetTicks()` 是 8 位 50µs 自由计数**：12.8ms 回绕；只能配合 `(unsigned char)(now - start)` 做 < 12.8ms 的差值/超时，不能当累计毫秒或秒表用（Delay 要 1ms 版的 `Timer1_GetTick()`，秒表要 50ms 版的 `Timer1_TakeTick()`）。
5. **`Timer1_DelayTicks(n)` 是阻塞等待**：占 CPU；`EA = 1` 才走；`n = 0` 立即返回，`n = 1` 约 0~50µs（到下一个 tick 边界），`n` 个约 (n−1)×50µs ~ n×50µs；`n ≤ 255`；不要在中断服务里调用它。
6. **`Timer1_Take50ms()` 是"到点事件"且会合并**：距上次返回 1 至少 50ms；主循环被阻塞 200ms 也只返回一次 1，不会报"错过 4 次"；要计数自己累加；8 位 50ms 计数约 12.8s 回绕，主循环至少每 12.8s 调一次。
7. **`Timer1_Take50ms()` 只在主循环一处调用**：函数内用 `static unsigned char last_count` 记上次值，主循环与中断/其它上下文并发调用会乱；它不需要关中断，也不要在中断里调。
8. **8 位 50µs 计数 12.8ms 回绕**：任何 `Timer1_GetTicks()` 差值窗口必须 < 256 tick = 12.8ms（ADC 的 20 tick = 1ms、200 tick = 10ms 都在范围内）。
9. **`using 2` 占寄存器组 2（8B RAM）**：源注释写"Timer0 用组 1"，但仓库 Timer0 模块 ISR 未写 `using`、实际用默认组 0；Timer1 独占组 2 不会与默认组抢寄存器。工程里若另有代码也用组 2，需检查；换 SDCC 时改 `__using(2)` 或去掉。
10. **ISR 20kHz，占 CPU 三到四成（12MHz）**：每 50µs 只有 50 个机器周期，ISR 里只能翻转 + 计数，重活回主循环；`PT1 = 0` 低优先级，PWM 可抢占——不要改成高优先级去抢 PWM。
11. **改 `TIMER1_TICK_US` 牵一发动全身**：同时改 `ADC_CLK` 频率、ADC 转换时间、`Timer1_DelayTicks()` 的脉宽、超时 tick 数；方式 2 的 `TMR_RELOAD > 255` 会编译期 `#error`（12MHz 下 tick 最大 255µs）；`TICKS_50MS = 50000 / TIMER1_TICK_US` 是整数除法，选 50000 的约数才精确。
12. **不是 1ms / 50ms 时基的替代**：不能配 `DelayMs()`（没有 1ms 的 `Timer1_GetTick()`）；不能当 KEY 的毫秒时基；矩阵键盘 MatrixKey 同样要求 `Timer1_GetTick()` + `TIMER_TICK_MS`，本模块的 `Timer1_GetTicks()`（复数）/ `Timer1_DelayTicks()` / `Timer1_Take50ms()` / `TIMER1_TICK_US` 对它不兼容；要秒表用 Timer1·50ms；要 ADC + Delay 同场就在本模块 50µs ISR 里加 ÷20 的 1ms 计数（扩展路线 6.1，且要补 `TIMER_TICK_MS` 才能满足 MatrixKey，但 P1 与 ADC 仍冲突）。

> **模块定位**：Timer1 上的第三个互斥模块，也是 **ADC0808 的原生硬件层**——方式 2 自动重装、50µs 中断里同时翻转 `ADC_CLK`（10kHz）、维护 8 位 50µs 自由计数和 1000 分频的 50ms 事件；依赖 `Board.h`、只开 ET1、`PT1 = 0` 低优先级、ISR `using 2`。和 Timer1·1ms（累计毫秒）、Timer1·50ms（取走式秒表）同名 `Timer1.c/.h` / 同 `Timer1_Init()` / 同 ISR，三选一；要 ADC 与 Delay/毫秒时基共存，就在这一个 50µs ISR 里再加 ÷20 的 1ms 计数——**Timer1 只有一个主人，资源表就是用来做这种取舍的**。
