# Timer1模块_12MHz_50ms节拍

纯时基模块（硬件层）：**Timer1，12MHz、50ms 中断一次**，ISR 只重装初值并累加 `tick_50ms`；`Timer1_TakeTick()` **取走并清零** 16 位计数，返回"自上次取走以来经过了几个 50ms"；`Timer1_Reload()` 停表 → 清节拍 → 重装 → 起表，把时基对齐到"从现在开始的下一个 50ms"。**不占任何 I/O、不做业务**，定位是**秒表 / 粗节拍时基**（1 秒 = 20 个 tick）。12MHz 定标：重装值 `65536 − 50000 = 15536 = 0x3CB0`。

> ⚠ **别和 Timer1·1ms / [Timer1·50µs](../Timer1模块_12MHz_50us节拍_10kHzADC时钟/README.md) 模块拷混**：三者同名 `Timer1.c/.h`、同 `Timer1_Init(void)`、同 `Timer1_Routine` 中断 3（1ms 与本模块还同 `__TIMER1_H__` 保护宏），但接口、EA 与依赖各不相同——
> - **Timer1·1ms**（[README](../Timer1模块_12MHz_1ms节拍/README.md)）：`Timer1_GetTick()`（**单数**）读**累计毫秒、不清零**（16 位，配 Delay），`Timer1_Init()` **只开 ET1、不碰 EA**，仅 `REGX51.H`；
> - **本模块（50ms）**：`Timer1_TakeTick()` 读**取走清零的 50ms 节拍数**，多了 `Timer1_Reload()` 对齐接口，**`Timer1_Init()` 会顺带 `EA = 1`**，仅 `REGX51.H`；
> - **Timer1·50µs**（[README](../Timer1模块_12MHz_50us节拍_10kHzADC时钟/README.md)）：方式 2、50µs 中断，**`Timer1_GetTicks()`（复数，8 位 50µs 自由计数）** / `Timer1_DelayTicks()` / `Timer1_Take50ms()`，ISR 翻转 `ADC_CLK`，只开 ET1、**依赖 `Board.h`**——ADC0808 的原生层。
>
> 同一工程只能编译其中一份；换模块时调用方代码、换算、`EA` 约定（甚至 `Board.h` 依赖）都要跟着改。
>
> 配套文章：[51单片机Timer1 50ms节拍_12MHz秒表时基模块的设计与实现（CSDN）](https://blog.csdn.net/2503_93333717/article/details/172944498)

## 模块信息

| 项目 | 说明 |
|------|------|
| 对外接口 | `void Timer1_Init(void)` —— Timer1 方式 1、50ms 中断、**清节拍并起表**、开 ET1 + **EA**；`void Timer1_Reload(void)` —— 停表 → 清节拍 → 重装 → 起表（对齐时基，丢弃未取走的旧节拍）；`unsigned int Timer1_TakeTick(void)` —— **取走并清零** 16 位计数，返回 **50ms 节拍数** |
| 占用引脚 | **无**（纯片上定时器） |
| 占用片上资源 | **Timer1**（方式 1，16 位，中断号 3 / 向量 0x1B）+ ET1/EA + 约 2B RAM + 约 0.2KB ROM；ISR 20 次/秒 |
| 依赖 | 无（仅 `REGX51.H`）；**与 Timer1·1ms、Timer1·50µs 模块互斥**（三者都占 Timer1 / 中断号 3；三者同名 `Timer1.c/.h`、`Timer1_Init()`、`Timer1_Routine`，1ms 与 50ms 还同 `__TIMER1_H__`；1ms 版 `Timer1_GetTick()` 累计毫秒 + 只开 ET1，50µs 版方式 2 + `Timer1_GetTicks()` / `Timer1_DelayTicks()` / `Timer1_Take50ms()` + ISR 翻转 `ADC_CLK` + 只开 ET1 + 依赖 `Board.h`）；与 Timer0 节拍 / Music / PWM / KEY / LED 不冲突（**UART 波特率也占 Timer1，互斥**） |
| 前置条件 | ① 先 `Timer1_Init()`（它已把 ET1、EA 打开）；② `Timer1_TakeTick()` 返回的是 **50ms 节拍数**（毫秒 = ×50，1s = 20 tick）；③ 至少每 **约 54.6 分钟** 取一次（16 位回绕）；④ `Timer1_Reload()` 会**丢弃未取走的旧节拍**并重启定时器；⑤ 不能与 Timer1·1ms / Timer1·50µs 模块同时编译 |
| 时间基准 | **12MHz / 12T**：50ms = 50000 个机器周期，重装值 `65536 − 50000 = 15536 = 0x3CB0`；11.0592MHz 改 `FOSC` 后正好 46080 个计数 = `0x4C00`（精确 50ms） |
| 节拍范围 | 16 位，0~65535 个 50ms ≈ **3276.8s ≈ 54.6 分钟** 回绕；取走即清零；50ms 粒度，秒表 1s = 20 tick |

配套模块：[Timer1模块_12MHz_1ms节拍](../Timer1模块_12MHz_1ms节拍/README.md)（同外设、同名文件的 1ms 累计变体，**互斥**；配 Delay）；[Timer1模块_12MHz_50us节拍_10kHzADC时钟](../Timer1模块_12MHz_50us节拍_10kHzADC时钟/README.md)（同外设、同名文件的 50µs ADC 时钟变体，**互斥**；`Timer1_GetTicks()` / `Timer1_DelayTicks()` / `Timer1_Take50ms()`，只开 ET1、依赖 `Board.h`）；[ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE](../ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md)（同为 Timer1 但要求 50µs 节拍 + ISR 翻转 `ADC_CLK`，**互斥**，现由 Timer1·50µs 模块原生提供）；[Timer0模块_11.0592MHz_10ms节拍](../Timer0模块_11.0592MHz_10ms节拍/README.md) / [Timer0模块_12MHz_1ms节拍](../Timer0模块_12MHz_1ms节拍/README.md)（Timer0 上的节拍变体，可同场）；[Delay模块_Timer1节拍驱动_差值毫秒延时](../Delay模块_Timer1节拍驱动_差值毫秒延时/README.md)（**不能**用本模块配 `DelayMs`，它要 1ms 累计 `Timer1_GetTick()`）；[矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖](../矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖/README.md)（硬依赖 Timer1·1ms 版 `Timer1.h` 的 `Timer1_GetTick()` + `TIMER_TICK_MS`，本模块头文件是 `TIMER1_TICK_MS` / `Timer1_TakeTick()` / `Timer1_Reload()`，**不能**替用）。

---

## 一、三个 Timer1 实现怎么选

仓库里 / 契约上占 **Timer1（中断号 3 / 向量 0x1B）** 的一共有三种实现，**同一工程只能有一个 Timer1 ISR**：

| 特征 | **Timer1·50ms（本模块）** | Timer1·1ms | Timer1·50µs（ADC 原生模块） |
|------|--------------------------|------------|------------------------------|
| 文件 | 自带 `Timer1.c/.h`（`__TIMER1_H__`） | 自带 `Timer1.c/.h`（同名同保护宏） | 自带 `Timer1.c/.h`（`TIMER1_H`，同 `Timer1_Init()` / ISR） |
| 定时方式 / 中断周期 / 重装值 | 方式 1、50ms / `0x3CB0`（12MHz） | 方式 1、1ms / `0xFC18`（12MHz） | 方式 2（8 位自动重装）、50µs / `0xCE`（12MHz） |
| 对外接口 | `Timer1_Init()` / `Timer1_Reload()` / `Timer1_TakeTick()` | `Timer1_Init()` / `Timer1_GetTick()`（**单数**） | `Timer1_Init()` / `Timer1_GetTicks()`（**复数**）/ `Timer1_DelayTicks(n)` / `Timer1_Take50ms()` |
| 返回单位 / 语义 | **50ms 节拍数，取走清零** | 毫秒，**累计只读** | 8 位 50µs 自由计数 + 50ms 事件（计数差值、会合并） |
| 谁开 EA | **`Timer1_Init()` 里 ET1 + EA 一起开** | 只开 ET1，**EA 由 main 开** | 只开 ET1，EA 由 main 开；ISR 翻转 `ADC_CLK` |
| 计数宽度 / 回绕 | **16 位 / 约 54.6 分钟** | 16 位 / 65.536s | 50µs 计数 12.8ms；50ms 事件计数 12.8s |
| 额外依赖 | 无（仅 `REGX51.H`） | 无（仅 `REGX51.H`） | **`Board.h`（`FOSC_HZ` / `ADC_CLK`）** |
| 原生搭档 | **秒表 / 粗节拍显示 / 50ms 级轮询** | Delay（差值法）、KEY 毫秒时基 | ADC0808（10kHz 时钟 + 50ms 采样节拍） |
| 互斥关系 | 与 1ms、50µs 互斥（同名文件 / 同 `Timer1_Init` / 同 ISR） | 与 50ms、50µs 互斥 | 与 1ms、50ms 互斥 |

和 Timer0 三个节拍模块及 Timer1·1ms 对照（Timer1·50µs 是后来加入的 ADC 时钟 / 50µs 时基模块，见上表）——本模块是粒度最粗、中断最省（20 次/秒）的一个：

| 特征 | **Timer1·50ms（本模块）** | Timer1·1ms | Timer0·10ms | Timer0·1ms | Timer0·2ms |
|------|--------------------------|------------|--------------|------------|------------|
| 定时器 / 中断号 | **Timer1 / 3** | Timer1 / 3 | Timer0 / 1 | Timer0 / 1 | Timer0 / 1 |
| 中断周期 | **50ms** | 1ms | 10ms | 1ms | 2ms |
| 取节拍接口 | `Timer1_TakeTick()` | `Timer1_GetTick()` | `Timer0_TakeTicks()` | `Timer0_TakeTick()` | `Timer0_TakeTick()` |
| 返回单位 | **50ms 节拍数** | 毫秒（累计） | 10ms 节拍数（差值） | 毫秒 | 2ms 节拍数 |
| 取走方式 | **取走清零**（另有 `Timer1_Reload()` 对齐） | 只读快照，不清零 | 差值，不清零 | 取走清零 | 取走清零 |
| 位宽 / 回绕 | **16 位 / 约 54.6 分钟** | 16 位 / 65.536s | 8 位 / 2.56s | 16 位 / 65.5s | 16 位 / 131.07s |
| 开 EA | **`Timer1_Init()` 内开** | 不碰 EA（main 开） | `Timer0_Init()` 内开 | 同左 | 同左 |
| 定位 | **秒表 / 粗节拍** | Delay / KEY 毫秒 | 单键 KEY | 4 键事件 KEY | KEY（×2 / ÷5） |

> **同名不是同一模块**：`Timer1_Init(void)` 在 1ms 版和 50ms 版里签名一模一样，但 50ms 版会**清 tick 并开 EA**，1ms 版**不清 tick、不碰 EA**；取数函数名也不同（`Timer1_TakeTick()` vs `Timer1_GetTick()`）。从 1ms 版换到 50ms 版不是"换一行参数"，而是换接口与 `EA` 约定。

---

## 二、50ms 是怎么算出来的

### 2.1 12MHz / 12T

```text
1 个机器周期 = 12 / 12MHz = 1µs
50ms = 50000 个机器周期
重装值 = 65536 − 50000 = 15536 = 0x3CB0
```

所以 `TH1 = 0x3C`、`TL1 = 0xB0`，每 50ms 溢出一次中断。

### 2.2 11.0592MHz 板子

```text
1 个机器周期 = 12 / 11.0592MHz ≈ 1.085069µs
50ms 需要 50000µs / 1.085069µs ≈ 46080 个计数（正好整除）
重装值 = 65536 − 46080 = 19456 = 0x4C00
```

源码用宏算：`TMR_RELOAD = 65536UL - (FOSC / 12UL) * TIMER1_TICK_MS / 1000UL`。把 `FOSC` 改成 `11059200UL` 自动得到 `0x4C00`，没有取整误差；编译期检查重装值是否落在 1~65535，越界直接 `#error`。

> 50ms 已经接近 16 位方式 1 的单次上限（12MHz 下最多 65.535ms）：**不要直接把 `TIMER1_TICK_MS` 改成 100**，会因重装值越界触发 `#error`；100ms 用软件数 2 个 tick，或换更粗的节拍源。

### 2.3 取走清零 + Reload 对齐

```c
static volatile unsigned int tick_50ms = 0;   /* 距上次取走经过了几个50ms */
```

- 16 位计数，0~65535 个 50ms，**约 54.6 分钟回绕**；
- `Timer1_TakeTick()` 把 `tick_50ms` 读走并清零，返回"这一轮过了几个 50ms"；
- `Timer1_Reload()`：关中断保存 EA → `TR1 = 0` → **`tick_50ms = 0`** → 装 `TH1/TL1` → `TF1 = 0` → `TR1 = 1` → 恢复 EA。它既把**相位**对齐（下一个 tick 是完整 50ms 之后），又把**未取走的旧节拍丢弃**——适合"秒表归零重新开始"。

---

## 三、源码解析

### 3.1 Timer1.h（全文）

```c
#ifndef __TIMER1_H__
#define __TIMER1_H__

#define TIMER1_TICK_MS 50   /* 节拍周期：50ms（秒表时基；换周期改这里，重装值自动重算） */

void Timer1_Init(void);              /* 初始化：方式1、50ms中断、开中断 */
void Timer1_Reload(void);            /* 重新对齐时基（同时丢弃未取走的旧节拍） */
unsigned int Timer1_TakeTick(void);  /* 取走本轮经过的50ms节拍数（内部清零） */

#endif
```

头文件把三件事写死：**节拍周期 50ms**、**初始化会开中断（含 EA）**、**有一个专门的 `Timer1_Reload()` 用来对齐/清零时基**。

### 3.2 Timer1.c（全文）

```c
#include <REGX51.H>
#include "Timer1.h"

/* ---------- 硬件档案 ----------
 * 片内 Timer1，方式1（16位定时），中断号3（向量 0x001B）
 * 12MHz 晶振 / 12T 模式：50ms = 50000 个机器周期
 * 重装值 = 65536 - 50000 = 15536 = 0x3CB0
 * Reload 用于“从现在重新计时”：停表 -> 装值 -> 清节拍 -> 起表
 *-----------------------------------------------------*/

#define FOSC 12000000UL
#define TMR_RELOAD (65536UL - (FOSC / 12UL) * TIMER1_TICK_MS / 1000UL)

#define TMR_HI     ((unsigned char)((TMR_RELOAD >> 8) & 0xFF))
#define TMR_LO     ((unsigned char)((TMR_RELOAD & 0xFF)))

#if (TMR_RELOAD <= 1) || (TMR_RELOAD >= 65536UL)
#error "TMR_RELOAD out of range: check FOSC / TIMER1_TICK_MS"
#endif

static volatile unsigned int tick_50ms = 0;   /* 距上次取走经过了几个50ms */

void Timer1_Reload(void)
{
    bit ea_save = EA;
    EA = 0;
    TR1 = 0;               /* 重装期间暂停计数，避免溢出竞争 */
    tick_50ms = 0;         /* 重启时丢弃未取走的旧节拍 */
    TH1 = TMR_HI;          /* 50ms = 50000个机器周期 */
    TL1 = TMR_LO;          /* 重装值 65536-50000 = 15536 = 0x3CB0 */
    TF1 = 0;
    TR1 = 1;
    EA = ea_save;
}

void Timer1_Init(void)
{
    TMOD &= 0x0F;          /* 只清定时器1的位，保留Timer0的方式 */
    TMOD |= 0x10;          /* 定时器1：方式1，16位定时 */
    Timer1_Reload();
    ET1 = 1;
    EA  = 1;               /* 开总中断（与其他模块重复置1也安全） */
}

void Timer1_Routine(void) interrupt 3
{
    TH1 = TMR_HI;          /* 方式1不自动重装，必须软件重装 */
    TL1 = TMR_LO;
    tick_50ms++;
}

unsigned int Timer1_TakeTick(void)
{
    unsigned int t;
    bit ea_save = EA;
    EA = 0;
    t = tick_50ms;
    tick_50ms = 0;
    EA = ea_save;
    return t;
}
```

七个设计点值得展开。

**① 中断只做两件事，而且很省。** 50ms 一次 = 20 次/秒（Timer1 1ms 版是 1000 次/秒）。ISR 里只重装 `TH1/TL1` 和 `tick_50ms++`，业务全部留在主循环——中断压力在仓库所有节拍模块里最小。

**② 取走清零，返回"本轮 50ms 节拍数"。** `Timer1_TakeTick()` 读走 `tick_50ms` 并写 0，调用者拿到"自上次取走以来过了几个 50ms"；16 位读写用"保存/恢复 EA"保护，临界区或别的 ISR 里调用也不会误开中断。

**③ `Timer1_Reload()`：停表 → 清节拍 → 重装 → 起表。** 先 `TR1 = 0` 再改计数器，防止重装中途恰好溢出；同时 `tick_50ms = 0` 把未取走的旧节拍丢掉——语义就是"**从现在重新计时**"。`Timer1_Init()` 里也是先调它，所以上电初始化完成后第一个 tick 是完整的 50ms，而不是某个被切碎的余数。

**④ EA 先存后恢复。** `Timer1_Reload()` 和 `Timer1_TakeTick()` 都用 `bit ea_save = EA; EA = 0; ...; EA = ea_save;`：在 `EA = 0` 的临界区里调用不会把中断提前打开；在 `EA = 1` 时调用则恢复为 1。

**⑤ `Timer1_Init()` 会开 ET1 和 EA（与 Timer1·1ms 版相反）。** 头文件注释写的是"开中断"。初始化中途就可能进 50ms 中断——通常无碍（50ms 才一次），但如果工程要求"所有外设初始化完最后统一 `EA = 1`"，注意本模块的 Init 已经把 EA 打开了。

**⑥ `TMOD &= 0x0F; TMOD |= 0x10;` 只动高半字节。** 低 4 位保留 Timer0 的配置；所以本模块与 Timer0 的三个节拍模块 / Music / PWM 可以同场（只要不碰 ADC 的 Timer1 契约）。

**⑦ 重装宏编译期自检。** `FOSC` / `TIMER1_TICK_MS` 算出的重装值必须在 1~65535 之间，否则 `#error`——这也是"50ms 再往上改 100ms 会编译失败"的守门员。

---

## 四、怎么用：50ms 节拍数 + 秒表换算

### 4.1 最小主循环

```c
#include <REGX51.H>
#include "Timer1.h"

void main(void)
{
    unsigned int n;

    Timer1_Init();          /* 方式1、50ms、清节拍起表，内部已开 ET1+EA */
    while (1)
    {
        n = Timer1_TakeTick();    /* 0、1、2… 个 50ms */
        while (n--)
        {
            /* 每 50ms 做一次的任务 */
        }
    }
}
```

`n == 0` 表示不到 50ms；`n == 3` 表示来晚了 150ms，补做 3 次。

### 4.2 秒表：每 20 个 tick 就是 1 秒

```c
#include <REGX51.H>
#include "Timer1.h"

void main(void)
{
    unsigned int n;
    unsigned int div20 = 0;
    unsigned int sec = 0;

    Timer1_Init();
    while (1)
    {
        n = Timer1_TakeTick();
        while (n--)
        {
            if (++div20 >= 20U)        /* 20 × 50ms = 1s */
            {
                div20 = 0;
                sec++;                 /* 秒数 +1（显示/串口上报） */
            }
        }
    }
}
```

常用换算：**1 秒 = 20 tick；1 分钟 = 1200 tick；毫秒 = tick 数 × 50**。

### 4.3 归零 / 重新对齐：`Timer1_Reload()`

```c
/* 假设已调用过 Timer1_Init()；比如按键触发"秒表清零重新开始" */
Timer1_Reload();        /* 停表→清掉未取走的旧节拍→重装→起表；保留 EA */
```

- 调用前若旧计数还要用，先 `Timer1_TakeTick()` 取走；
- `Timer1_Reload()` **不会重新配置 TMOD / ET1 / EA**，只负责停表、清节拍、重装、起表，所以必须在 `Timer1_Init()` 之后调用；
- 它等价于"把秒表按回 00:00 并立即重新走"。

### 4.4 秒表显示换算（tick → 秒 / 百分秒）

`Timer1_TakeTick()` 返回的 `t` 个 tick 对应 `t × 50ms`：

```c
unsigned int ms_part = t * 50U;       /* 毫秒（注意 t 大时用 32 位） */
unsigned int s        = t / 20U;      /* 整秒 */
unsigned int hundred  = (t % 20U) * 5U; /* 百分秒：1 tick = 0.05s = 5 个 1/100s */
```

例如 `t = 23` → 1150ms → `s = 1`、`hundred = 15`（1.15s）。

### 4.5 硬件清单

| 部件 | 接法 |
|------|------|
| 主控 | STC89C52 / AT89S52，12MHz（11.0592MHz 改 `FOSC`） |
| 节拍 | 片上 Timer1，无外部接线 |
| 下载 | P3.0/P3.1 接 USB-TTL |

---

## 五、移植指南（怎么修改一下就能套用）

### 步骤 1：拷文件 + 初始化

把 `Timer1.c/.h` 拖进工程（**确认目录是 `Timer1模块_12MHz_50ms节拍`，不是 1ms 版**）；`main` 开头：

```c
Timer1_Init();      /* 方式1、50ms 重装、清节拍起表、ET1=1、EA=1 */
```

✔ `Timer1_Init()` 已打开 EA，不需要再补 `EA = 1;`（再写一次无害）。
⚠ 它会在初始化阶段就开总中断；要"最后统一开 EA"的工程，把 `Timer1_Init()` 放初始化最后，或删掉 Init 里的 `EA = 1;` 由 main 统一开。

不占 I/O，不需要 `Board.h`；只依赖 `<REGX51.H>`。

### 步骤 2：换晶振（12MHz ↔ 11.0592MHz）

只改一行：

```c
#define FOSC 11059200UL     /* 11.0592MHz；12MHz 时写 12000000UL */
```

| 晶振 | 机器周期 | 50ms 计数 | 重装值 | 说明 |
|------|----------|-----------|--------|------|
| 12MHz | 1µs | 50000 | `0x3CB0` | 正好 50ms |
| 11.0592MHz | ≈1.085069µs | 46080 | `0x4C00` | 宏自动算得；46080 是整除，正好 50ms |

### 步骤 3：改节拍周期

```c
#define TIMER1_TICK_MS 50   /* 改成 10、20… */
```

12MHz 下：

- 10ms：10000 个计数 → `65536 − 10000 = 55536 = 0xD8F0`；
- 20ms：20000 个计数 → `65536 − 20000 = 45536 = 0xB1E0`；
- 25ms：25000 个计数 → `65536 − 25000 = 40536 = 0x9E58`；
- 65ms：65000 个计数 → `65536 − 65000 = 536 = 0x0218`（12MHz 方式 1 的上限附近）；
- 100ms：100000 个计数，超出 16 位方式 1 范围 → 编译 `#error`。

改周期后 `Timer1_TakeTick()` 返回的"1 个 tick"含义跟着变，所有换算（1s = 多少个 tick、`× 周期` 得毫秒）都要同步改。

### 步骤 4：Timer1 只有一个主人——与 Timer1·1ms、Timer1·50µs、UART 互斥

本模块、**Timer1·1ms 模块**、**Timer1·50µs 模块**都实现 Timer1 初始化 + ISR，中断号同为 3、向量同为 0x1B，三者**同名 `Timer1.c/.h`、`Timer1_Init(void)`、`Timer1_Routine` 中断**，只能选一个：

- 本模块与 Timer1·1ms：二者还同 `__TIMER1_H__`；`Timer1_Init()` 的 EA 行为相反（本模块开 EA，1ms 版不碰 EA），接口也不同（`Timer1_TakeTick()` / `Timer1_Reload()` vs `Timer1_GetTick()`）；
- 本模块与 Timer1·50µs：方式 2、50µs 中断，ISR 每 50µs 翻转 `ADC_CLK`（P2.4），用 `Timer1_GetTicks()`（复数）/ `Timer1_DelayTicks(n)` / `Timer1_Take50ms()`，**依赖 `Board.h`**、只开 ET1——这些本模块都没有；
- **UART 模块**（[README](../UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发/README.md)）用 Timer1 方式 2 做 9600bps 波特率（`TR1 = 1`、不开 ET1），同样独占 Timer1：与本模块、Timer1·1ms / 50µs、Delay、ADC0808 都互斥；
- **纯秒表 / 粗节拍工程**：直接用本模块；
- **纯 Delay / 要毫秒时基**：用 Timer1·1ms 模块（本模块没有 `Timer1_GetTick()`，也配不了 `DelayMs`）；
- **纯 ADC0808 / 要 50µs 延时与 50ms 采样事件**：用 Timer1·50µs 模块；
- **秒表 + ADC 同场**：用 Timer1·50µs 模块的 50µs ISR（已含 `Timer1_Take50ms()` 每 50ms 事件），把秒表所需的 `TakeTick` / `Reload` 语义并进去（50ms = 1000 个 50µs tick，参考本模块 6.3 与 [ADC README](../ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md) 步骤 1 的思路），或把其中一个迁到 Timer2；
- 与 Timer0 三个节拍变体、Music、PWM、KEY、LED **不冲突**；本模块也不动 Timer0 的 `TMOD` 低半字节；
- 仓库的 [UART 模块](../UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发/README.md) 用 Timer1 方式 2 做波特率（`TR1 = 1`、无 ET1）：同样独占 Timer1，与本模块二选一；要 UART + 秒表需把 UART 波特率改到 Timer2 或在 50µs ISR 里并秒表逻辑。

### 步骤 5：EA 的开关时机与临界区

- `Timer1_Init()` 里 `ET1 = 1; EA = 1;` 都做了；想晚点开中断就调整 Init 或把 Init 放到最后；
- `Timer1_Reload()` 和 `Timer1_TakeTick()` 都**先存后恢复 EA**：在临界区里调用不会提前开中断；在 ISR 里调用也不会破坏现场；
- `Timer1_Reload()` 会短暂 `TR1 = 0` 并在退出前恢复 `TR1 = 1`，调用它就是"从现在重新计时"，不要在其他中断里频繁调它，否则秒表永远走不过 50ms。

### 步骤 6：换编译器

- `interrupt 3` 在 SDCC 写作 `__interrupt(3)`；`bit` 类型写作 `__bit`；
- `volatile`、`unsigned int`（16 位）行为一致；
- `TMOD/TH1/TL1/TR1/TF1/ET1/EA` 在 `<8051.h>` 里都有；`<REGX51.H>` 换成 `<8051.h>`。

---

## 六、扩展路线（改哪里能得到什么）

### 6.1 秒表 mm:ss / 百分秒显示

按 4.4：`ms = tick × 50`、`s = tick / 20`、`百分秒 = (tick % 20) × 5`。`tick` 是 16 位，乘 50 可能超过 65535，做毫秒显示时用 `unsigned long` 或直接按秒/百分秒算；每 1 秒刷新一次显示也足够（或每 200ms 刷新，视觉更稳）。

### 6.2 只要毫秒 / 要配 Delay？换 Timer1·1ms 模块

本模块不提供 `Timer1_GetTick()`，粒度 50ms 也配不了 `DelayMs()` 或 KEY 的 `elapsed_ms`。工程需要 ms 级时基时，用 [Timer1·1ms 模块](../Timer1模块_12MHz_1ms节拍/README.md)（两者互斥，不能同编）；如果既想要 Delay 又想要秒表计数，用 Timer1·1ms 的 `Timer1_GetTick()` 在应用层按 50ms 差值自建秒表计数即可。

### 6.3 与 ADC0808 合并成一个 50µs ISR

见 [ADC README](../ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md) 步骤 1 与 [Timer1·50µs README](../Timer1模块_12MHz_50us节拍_10kHzADC时钟/README.md)：ADC0808 的 50µs ISR、翻转 `ADC_CLK`、50µs 自由计数和每 1000 次（50ms）的 `Timer1_Take50ms()` 事件已由 Timer1·50µs 模块原生实现；要秒表语义，就在它的 50µs ISR 里把 50ms 计数换成/加上 16 位 `tick_50ms++` 并保留 `Timer1_TakeTick()` / `Timer1_Reload()`（Reload 时清零 50µs 分频计数即可）。**不要同时编译两个 ISR（本模块与 Timer1·50µs 二选一，合并版算改造的 50µs 模块）**。

### 6.4 改周期换分辨率

`TIMER1_TICK_MS` 改成 10 → 秒表分辨率 10ms（ISR 100 次/秒，仍是 16 位方式 1 可容纳的 10000 个计数）；改成 20 → 20ms。改周期后所有换算按新周期重算，`Timer1_TakeTick()` 返回值不再代表 50ms。想比 50ms 更粗（100ms / 1s）不要直接改宏（会 `#error`），在应用层累加多个 tick。

### 6.5 超长计时（> 54.6 分钟）

16 位计数 65535 × 50ms ≈ 54.6 分钟回绕。要更长，在应用层维护"高 16 位"（例如每 50 分钟/每次检测到回绕加一次）组成 32 位 tick / 秒计数；或者保证主循环至少每 54 分钟取一次 `Timer1_TakeTick()` 并在软件里累加。

---

## 七、资源占用

| 资源 | 占用情况 |
|------|----------|
| I/O | **无** |
| 定时器 | **Timer1**（方式 1，16 位，中断号 3 / 向量 0x1B） |
| 中断 | **ET1 + EA**（`Timer1_Init()` 内全部打开） |
| RAM | 约 2B（`tick_50ms` 16 位）+ 少量局部 |
| ROM | 约 0.2KB（初始化 + ISR + 取节拍 + Reload） |
| CPU | ISR 20 次/秒；每次几条指令，CPU 占用可忽略（所有节拍模块里最省） |
| 节拍范围 | 16 位，0~65535 × 50ms ≈ 3276.8s ≈ 54.6 分钟；取走清零；50ms 粒度 |

与其他模块同时使用：本模块**不占 I/O**，但占 **Timer1 的中断向量**。纯秒表 / 粗节拍工程直接用它；要配 Delay / 毫秒时基就用 Timer1·1ms 模块（互斥）；与 ADC0808 同场时改用 Timer1·50µs 模块并把秒表逻辑并入它的 50µs ISR（或让位到 Timer2）；三个 Timer1 模块（1ms / 50ms / 50µs）三选一；与 Timer0 节拍 / Music / PWM / KEY / LED 均可同场。

---

## 八、使用边界（防坑清单）

1. **⚠ 别和 Timer1·1ms / Timer1·50µs 模块拷混**：三者同名 `Timer1.c/.h`、同 `Timer1_Init(void)`、同 `Timer1_Routine` 中断 3（1ms 与本模块还同 `__TIMER1_H__`），但 1ms 版是 `Timer1_GetTick()`（单数）累计毫秒 + 只开 ET1、本模块是 `Timer1_TakeTick()` 取走 50ms 节拍 + `Timer1_Reload()` + **Init 里开 EA**、50µs 版是 `Timer1_GetTicks()`（复数）8 位 50µs 自由计数 + `Timer1_DelayTicks()` / `Timer1_Take50ms()` + ISR 翻转 `ADC_CLK` + 只开 ET1 + 依赖 `Board.h`。同一工程只能选一个，拷文件前认准目录。矩阵键盘 MatrixKey 也要求 1ms 版 `Timer1.h` 的 `Timer1_GetTick()` + `TIMER_TICK_MS`，本模块头文件只有 `TIMER1_TICK_MS` / `Timer1_TakeTick()` / `Timer1_Reload()`，同样不能替用。
2. **返回单位是 50ms 节拍数**：毫秒 = 返回值 × 50，1s = 20 tick，1min = 1200 tick；别直接当成毫秒或秒。
3. **`Timer1_TakeTick()` 取走即清零**：不要连续调两次取"累计值"——第二次拿到的只是两次之间的新增；要累计就在应用层加。
4. **`Timer1_Reload()` 会丢弃未取走的旧节拍**：旧计数还要用就先 `TakeTick()` 再 Reload；Reload 后从 0 计时并重新对齐下一个 50ms；它不重新配置 TMOD/ET1，须在 `Timer1_Init()` 之后调用。
5. **`Timer1_Init()` 会开 EA**：初始化中途就可能进 50ms 中断；要求"最后统一开 EA"的工程把 Init 放最后，或删掉 Init 里的 `EA = 1` 由 main 统一开。
6. **与 Timer1·1ms、Timer1·50µs 模块互斥**：三者同中断号 3 / 向量 0x1B、同名 `Timer1.c/.h` / `Timer1_Init()` / 同 ISR；与 1ms 版还同 `__TIMER1_H__`；50µs 版方式 2、ISR 翻转 `ADC_CLK`、用 `Timer1_GetTicks()`（复数）/ `Timer1_DelayTicks()` / `Timer1_Take50ms()`、依赖 `Board.h`、只开 ET1。不能多份 ISR 同编；要 ADC + 秒表就改造 Timer1·50µs 的 50µs ISR，或迁 Timer2。
7. **不能配 `DelayMs()` / KEY 毫秒时基 / 矩阵键盘 MatrixKey**：Delay 与 MatrixKey 要 `Timer1_GetTick()` + `TIMER_TICK_MS`（1ms 累计），本模块没有这两个接口/宏、50ms 粒度也不够；需要毫秒请用 Timer1·1ms 或 Timer0 节拍模块。
8. **12MHz 定标，50ms 已接近 16 位上限**：12MHz 下方式 1 最长 65.535ms，`TIMER1_TICK_MS` 不能直接改 100（会 `#error`）；100ms 用软件数 2 个 tick。11.0592MHz 改 `FOSC` 自动得 `0x4C00`（46080 计数，正好 50ms）。
9. **16 位计数约 54.6 分钟回绕**：65535 × 50ms ≈ 3276.8s；至少每 54 分钟取一次 `Timer1_TakeTick()`，更长计时在应用层做 32 位累加。
10. **ISR 只重装 + `tick_50ms++`**；Timer1 是默认低优先级中断，被高优先级 ISR 长时间挡住或 `EA = 0` 期间 tick 不走——50ms 节拍会整体延后，秒表会有相应误差。

> **模块定位**：仓库里粒度最粗、ISR 最省（20 次/秒）的纯时基模块——**取走清零的 50ms 节拍数 + `Timer1_Reload()` 对齐清零**，服务的是秒表 / 粗节拍显示这类场景。它和 Timer1·1ms（累计只读、只开 ET1）共用 `Timer1.c/.h` 与 `Timer1_Init()` 却语义相反，还与 Timer1·50µs（ADC 原生 50µs 时钟 / 50µs / 50ms 节拍、同样只开 ET1 但依赖 `Board.h`）同名文件、同 `Timer1_Init()`、同中断 3——**Timer1 三个模块三选一，这个硬件只有一个主人，选型前先看资源表**。
