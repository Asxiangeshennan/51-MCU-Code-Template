# Timer1模块_12MHz_1ms节拍

纯时基模块（硬件层）：**Timer1，12MHz、1ms 中断一次**，ISR 只重装初值并累加 `tick_1ms`；`Timer1_GetTick()` **原子读取累计毫秒数（不清零）**，供 Delay 的差值法使用。**不占任何 I/O、不做业务**。12MHz 定标：重装值 `65536 − 1000 = 64536 = 0xFC18`。

> 本模块就是 [Delay模块_Timer1节拍驱动_差值毫秒延时](../Delay模块_Timer1节拍驱动_差值毫秒延时/README.md) 一直要求"自备"的那个 Timer1 硬件层：接口 `Timer1_Init()` + `Timer1_GetTick()` 与 `Delay.c` 的契约完全对上。
>
> ⚠ **最容易被绊倒的一点：`Timer1_Init()` 只开 ET1，不碰 `EA`**（头文件注释写明"EA 由 main 开"）。`main` 里必须自己补 `EA = 1;`——漏了这一行，`tick_1ms` 永远是 0，`DelayMs()` 会卡死。
>
> 矩阵键盘 [MatrixKey](../矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖/README.md) 也硬依赖本模块：它用本模块的 `Timer1_GetTick()` + `TIMER_TICK_MS` 做 10ms 非阻塞判稳，与 Delay 共用同一份 Timer1·1ms（同样需要 main 里 `EA = 1`）。
>
> 配套文章：[51单片机Timer1 1ms节拍_12MHz系统时基模块的设计与实现（CSDN）](https://blog.csdn.net/2503_93333717/article/details/172846584)

## 模块信息

| 项目 | 说明 |
|------|------|
| 对外接口 | `void Timer1_Init(void)` —— Timer1 方式 1、1ms 中断、开 ET1/TR1（**不碰 EA，main 需自行 `EA = 1`**）；`unsigned int Timer1_GetTick(void)` —— **原子读取累计毫秒数（不清零）**，16 位，0~65535ms |
| 占用引脚 | **无**（纯片上定时器） |
| 占用片上资源 | **Timer1**（方式 1，16 位，中断号 3 / 向量 0x1B）+ ET1（EA 由 main 开）+ 约 2B RAM + 约 0.2KB ROM；ISR 1000 次/秒 |
| 依赖 | 无（仅 `REGX51.H`）；**与 Timer1·50ms、Timer1·50µs 模块互斥**（同为 Timer1 / 中断号 3；三者同名 `Timer1.c/.h`、`Timer1_Init()`、同 ISR，1ms 与 50ms 还同 `__TIMER1_H__`，但接口、EA 行为和依赖不同：50ms 版 `Timer1_TakeTick()` / `Timer1_Reload()` + Init 开 EA；50µs 版 `Timer1_GetTicks()` / `Timer1_DelayTicks()` / `Timer1_Take50ms()` + ISR 翻转 `ADC_CLK` + 只开 ET1 + 依赖 `Board.h`；两者都没有 `Timer1_GetTick()`）；与 Timer0 节拍 / Music / PWM / KEY / LED 不冲突（**UART 波特率也占 Timer1，互斥**） |
| 前置条件 | ① `Timer1_Init()` 后 **main 里 `EA = 1`**（只开 ET1 不会进中断）；② 返回的是**累计值、不清零**——要算流逝时间必须用差值 `(unsigned int)(now - start)`；③ 两次差值间隔 / 单次延时 ≤ 65.535s（16 位回绕）；④ 不要与 Timer1·50ms / Timer1·50µs 模块（同名 `Timer1.c/.h` / `Timer1_Init()`）同时编译；要 ADC + Delay 共存就按 ADC README 步骤 1 在 50µs ISR 里加 ÷20 的 1ms 计数 |
| 时间基准 | **12MHz / 12T**：1ms = 1000 个机器周期，重装值 `65536 − 1000 = 64536 = 0xFC18`；改 `FOSC` 为 11059200 自动算得 `0xFC67`（921 计数 ≈ 999.4µs；手工取整 922 为 `0xFC66` ≈ 1000.6µs） |
| 节拍范围 | 16 位累计，0~65535ms，**65.536s 回绕**；只读快照、不清零 |

配套模块：[Delay模块_Timer1节拍驱动_差值毫秒延时](../Delay模块_Timer1节拍驱动_差值毫秒延时/README.md)（直接消费本模块的 `Timer1_GetTick()`，差值法延时）；[Timer1模块_12MHz_50ms节拍](../Timer1模块_12MHz_50ms节拍/README.md)（**同外设、同名 `Timer1.c/.h` / `Timer1_Init()` / 同 ISR 的 50ms 秒表变体**：`Timer1_TakeTick()` 取走清零 + `Timer1_Reload()` 对齐、Init 开 EA——**互斥，二选一**）；[Timer1模块_12MHz_50us节拍_10kHzADC时钟](../Timer1模块_12MHz_50us节拍_10kHzADC时钟/README.md)（**同外设、同名文件 / Init / ISR 的 50µs ADC 时钟 + 50µs/50ms 时基变体**：`Timer1_GetTicks()`（复数，8 位 50µs 自由计数）/ `Timer1_DelayTicks()` / `Timer1_Take50ms()`，方式 2、只开 ET1、依赖 `Board.h`——**互斥，三选一**）；[ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE](../ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md)（**同为 Timer1 但契约不同**：50µs 节拍 + ISR 翻转 `ADC_CLK`，由 Timer1·50µs 模块原生提供；与本模块互斥，共存要合并 ISR）；[Timer0模块_12MHz_1ms节拍](../Timer0模块_12MHz_1ms节拍/README.md)（Timer0 上的 1ms 取走式节拍，可同场）；[KEY模块_P3.2~P3.5_4键定时消抖事件](../KEY模块_P3.2~P3.5_4键定时消抖事件/README.md) / [KEY模块_P1.0_单键定时消抖事件](../KEY模块_P1.0_单键定时消抖事件/README.md)（Timer0 被 Music/PWM 占用时，可借本模块的毫秒差值当时基）；[矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖](../矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖/README.md)（硬依赖本模块的 `Timer1_GetTick()` + `TIMER_TICK_MS` 做 10ms 节拍戳判稳，与 Delay 共用同一份 Timer1·1ms）。

---

## 一、为什么还需要一个 Timer1 节拍模块

仓库里已有三个 Timer0 节拍变体（10ms / 1ms / 2ms），它们都挂在 **Timer0** 上；而 Delay 用的是 **Timer1**，从第一天起就要求使用者"自备 `Timer1.c/.h`"，只约定了两个函数名：

```c
void         Timer1_Init(void);      /* 启动 1ms 节拍 */
unsigned int Timer1_GetTick(void);   /* 读"开机至今"的毫秒数（累计，不清零） */
```

本模块把这个缺口补上：**它就是 Delay 的原生节拍源**，也是 Timer1 空闲时通用的 1ms 累计时基。和 Timer0 三个变体对照：

| 特征 | **Timer1·1ms（本模块）** | Timer0·10ms | Timer0·1ms | Timer0·2ms |
|------|--------------------------|--------------|------------|------------|
| 定时器 / 中断号 | **Timer1 / 3（向量 0x1B）** | Timer0 / 1（0x0B） | Timer0 / 1（0x0B） | Timer0 / 1（0x0B） |
| 中断周期 / 重装值 | **1ms / `0xFC18`** | 10ms / `0xDC00` | 1ms / `0xFC18` | 2ms / `0xF830` |
| 取节拍接口 | `Timer1_GetTick()` | `Timer0_TakeTicks()` | `Timer0_TakeTick()` | `Timer0_TakeTick()` |
| 返回单位 | **毫秒（累计）** | 10ms 节拍数（差值） | 毫秒（取走清零） | 2ms 节拍数（取走清零） |
| 取走方式 | **只读快照，不清零** | 差值，不清零 | 取走清零 | 取走清零 |
| 位宽 / 回绕 | 16 位 / 65.536s | 8 位 / 2.56s | 16 位 / 65.5s | 16 位 / 131.07s |
| 开总中断 EA | **不碰（main 自己开）** | 由 `Timer0_Init` 开 | 由 `Timer0_Init` 开 | 由 `Timer0_Init` 开 |
| 原生搭档 | **Delay（差值法）** | 单键 KEY | 4 键事件 KEY | 4 键事件 KEY / 单键 KEY |

> 命名提醒：本模块叫 **`Timer1_GetTick()`**（`Get`，累计只读），和 Timer0 1ms 版的 **`Timer0_TakeTick()`**（`Take`，取走清零）语义相反——前者配合 Delay 的差值法，后者配合"本轮新增"式消费。两者可以同时存在（Timer0 与 Timer1 是两个独立硬件），不会冲突。

**与 ADC0808 的 Timer1 契约对照**（同一个定时器、同一中断号，只能有一个 ISR）：

| 项目 | 本模块（Timer1·1ms） | Timer1·50µs（ADC 原生模块） |
|------|----------------------|------------------------------|
| 中断周期 | 1ms（1000 次/秒） | **50µs**（20kHz 中断率；12MHz 下每个中断只有 50 个机器周期） |
| 接口 | `Timer1_Init()` / `Timer1_GetTick()`（**单数：16 位累计毫秒**） | `Timer1_Init()` / `Timer1_GetTicks()`（**复数：8 位 50µs 自由计数**）/ `Timer1_DelayTicks(n)` / `Timer1_Take50ms()` |
| ISR 额外工作 | 只重装 + `tick_1ms++` | **每 50µs 翻转 `ADC_CLK`（P2.4）** + 50µs 计数 + ÷1000 出 50ms 事件 |
| 返回单位 | 毫秒（16 位累计） | 50µs 节拍（8 位回绕，12.8ms）/ 50ms 事件（8 位计数，12.8s） |
| 能否直接互换 | ❌ 互斥 | ❌ 互斥 |
| 共存办法 | 用 [Timer1·50µs 模块](../Timer1模块_12MHz_50us节拍_10kHzADC时钟/README.md) 的 50µs ISR，再按 [ADC README](../ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md) 步骤 1 加 20 次分频的 `tick_1ms` 计数 + `Timer1_GetTick()` | 同左 |

**同外设的另外两个节拍变体**：

- **Timer1·50ms**（[README](../Timer1模块_12MHz_50ms节拍/README.md)）：同样占 Timer1 / 中断号 3，也自带同名 `Timer1.c/.h`、`__TIMER1_H__`、`Timer1_Init(void)`、`Timer1_Routine` 中断——但它走"**取走清零的 50ms 节拍数 + `Timer1_Reload()` 对齐**"路线（`Timer1_TakeTick()`），`Timer1_Init()` 连 ET1 + EA 一起开，定位是秒表 / 粗节拍（1s = 20 tick），**不能配 `DelayMs()`**。
- **Timer1·50µs**（[README](../Timer1模块_12MHz_50us节拍_10kHzADC时钟/README.md)）：方式 2（8 位自动重装）、50µs 中断，ISR **每 50µs 翻转 `ADC_CLK`（10kHz）**，提供 `Timer1_GetTicks()`（**复数：8 位 50µs 自由计数，12.8ms 回绕**）/ `Timer1_DelayTicks(n)` / `Timer1_Take50ms()`（50ms 事件，8 位计数差值、会合并）；`Timer1_Init()` 同样只开 ET1、EA 由 main 开，但**依赖 `Board.h`** 的 `FOSC_HZ` / `ADC_CLK`，`PT1 = 0`、ISR `using 2`——它是 ADC0808 的原生 50µs 层，**没有 `Timer1_GetTick()`**，不能配 Delay。

三个模块互斥、同名不同语义：换模块必须同时换接口、换算、EA 约定，甚至换依赖（`Board.h`）；尤其 **`Timer1_GetTick()`（单数，本模块）与 `Timer1_GetTicks()`（复数，50µs 版）只差一个字母**。

---

## 二、1ms 是怎么算出来的

### 2.1 12MHz / 12T

```text
1 个机器周期 = 12 / 12MHz = 1µs
1ms = 1000 个机器周期
重装值 = 65536 − 1000 = 64536 = 0xFC18
```

所以 `TH1 = 0xFC`、`TL1 = 0x18`，每 1ms 溢出一次中断。

### 2.2 11.0592MHz 板子

```text
1 个机器周期 = 12 / 11.0592MHz ≈ 1.085069µs
1ms 需要 1000µs / 1.085069µs ≈ 921.6 个计数
取整 922 → 重装值 65536 − 922 = 64614 = 0xFC66（≈ 1000.6µs，偏慢 0.06%）
取整 921 → 重装值 65536 − 921 = 64615 = 0xFC67（≈ 999.4µs，偏快 0.06%）
```

源码用宏 `TMR_RELOAD = 65536UL - (FOSC / 12UL) * TIMER_TICK_MS / 1000UL` 计算。把 `FOSC` 改成 `11059200UL` 后，因为整数除法截断会得到 **`0xFC67`**（921 个计数）；差 0.06% 对毫秒级延时无感，若想按四舍五入取 922，可直接在宏里加 `+ 500UL` 或手动填 `0xFC66`。

### 2.3 累计计数与"只读快照"

```c
static volatile unsigned int tick_1ms = 0;   /* 节拍累计（模块私有，不清零） */
```

- 16 位累计，0~65535ms，**65.536s 回绕**；
- `Timer1_GetTick()` 只读快照、**不清零**——这是和 Timer0 三个变体最大的语义差异：Delay 的差值法需要"同一个时间轴上的两个绝对值"，每次都清零反而没法比；
- 读 16 位用 `EA = 0` 保护、读完**恢复调用前的 EA**（保存/恢复，不是无条件 `EA=1`），所以即使从另一个 ISR 里调用也不会误开中断。

---

## 三、源码解析

### 3.1 Timer1.h（全文）

```c
#ifndef __TIMER1_H__
#define __TIMER1_H__

#define TIMER_TICK_MS 1     /* 定时节拍周期：1ms（12MHz 晶振，装载值见 Timer1.c） */

void Timer1_Init(void);              /* 定时器1初始化（方式1，开ET1；EA由main开） */
unsigned int Timer1_GetTick(void);   /* 原子读取累计节拍数（不清零），供延时模块算时长 */

#endif
```

头文件把两件事写死：**节拍周期 1ms**、**`Timer1_Init()` 只开 ET1、EA 由 main 开**。第二点直接写在接口注释里，是本模块最需要遵守的调用约定。

### 3.2 Timer1.c（全文）

```c
#include "Timer1.h"
#include <REGX51.H>

/* ---------- 时基参数：换晶振只改 FOSC ---------- */
#define FOSC       12000000UL   /* 晶振频率 Hz */
                               /* 装载值 = 65536 - 机器周期数，12MHz/1ms 时 = 0xFC18 */
#define TMR_RELOAD (65536UL - (FOSC / 12UL) * TIMER_TICK_MS / 1000UL)

#define TMR_HI     ((unsigned char)((TMR_RELOAD >> 8) & 0xFF))
#define TMR_LO     ((unsigned char)(TMR_RELOAD & 0xFF))

#if (TMR_RELOAD <= 1) || (TMR_RELOAD >= 65536UL)
#error "TMR_RELOAD out of range: check FOSC / TIMER_TICK_MS"
#endif

static volatile unsigned int tick_1ms = 0;   /* 节拍累计（模块私有，不清零） */

void Timer1_Init(void)
{
    TMOD = (TMOD & 0x0F) | 0x10;   /* 定时器1，方式1（16位）；低半字节保留定时器0配置 */
    TL1 = TMR_LO;
    TH1 = TMR_HI;
    TF1 = 0;             /* 清溢出标志 */
    TR1 = 1;             /* 启动定时器 */
    ET1 = 1;             /* 允许定时器1中断（EA总开关由 main 打开） */
}

void Timer1_Routine(void) interrupt 3
{
    TL1 = TMR_LO;        /* 方式1不自动重装，中断内补装 */
    TH1 = TMR_HI;
    tick_1ms++;          /* 中断只管节拍，延时逻辑全部留在主循环 */
}

/* 原子读取累计节拍（不清零）：16 位读写在 8051 上非原子，关中断保护；
 * EA 用先存后恢复来关，本函数即使在其他中断服务里被调用也不会误开中断 */
unsigned int Timer1_GetTick(void)
{
    unsigned int t;
    bit ea_backup;

    ea_backup = EA;
    EA = 0;
    t = tick_1ms;
    EA = ea_backup;
    return t;
}
```

六个设计点值得展开，其中 **③ 和 ④ 是本模块和"随手抄的参考实现"最容易抄错的两处**。

**① 中断只做两件事。** 1ms 一次 = 1000 次/秒；ISR 里只重装、`tick_1ms++`，几条指令。业务全部留在主循环——**中断打拍子，主循环干活**。ISR 名 `Timer1_Routine`、中断号 3（向量 0x1B），和 Timer0 节拍模块的 `Timer0_Routine`（中断号 1）一一对应。

**② 累计只读、不清零。** `Timer1_GetTick()` 不修改 `tick_1ms`，每次调用都是"开机至今的毫秒数"。消费方要自己用差值：`(unsigned int)(Timer1_GetTick() - start)`。这正是 **Delay 差值法**需要的语义，也是它和 `Timer0_TakeTick()`（取走清零）不能混用的原因。

**③ 原子保护的写法是"保存/恢复 EA"。** `bit ea_backup = EA; EA = 0; ...; EA = ea_backup;` 读完把 EA 还原成进入前的状态：主循环里调用（EA=1）会恢复成 1；在别的 ISR 里调用（EA 此时通常为 0）也不会把总中断误打开。很多随手写的参考实现是 `EA = 0; ...; EA = 1;`，在 ISR 里调用会埋雷——本模块避开了。

**④ `Timer1_Init()` 只开 ET1，不碰 EA。** 这是与 Delay README 旧参考实现（在 `Timer1_Init()` 里连 `EA = 1` 一起开）最大的差别。头文件已注明"EA 由 main 开"，`main` 必须自己 `EA = 1`：

```c
Timer1_Init();      /* 只开 ET1、TR1=1 */
EA = 1;             /* ★ 必须：漏了这行 tick_1ms 永远是 0，DelayMs 卡死 */
```

**⑤ `TMOD = (TMOD & 0x0F) | 0x10;` 只动高半字节。** 低 4 位原样保留，所以不会破坏 Timer0 的配置（和 Timer0 节拍模块的 `TMOD &= 0xF0` 正好互补）；配合"一个定时器一个主人"的约定，Timer0 与 Timer1 的模块可以同场。

**⑥ 重装宏编译期自检。** `FOSC` / `TIMER_TICK_MS` 算出的重装值必须在 1~65535 之间，否则 `#error`；换晶振或改周期只动宏，不手算字节。

---

## 四、怎么用：累计毫秒 + 差值

### 4.1 最小主循环

```c
#include <REGX51.H>
#include "Timer1.h"

void main(void)
{
    unsigned int now, last;

    Timer1_Init();          /* 只开 ET1 */
    EA = 1;                 /* ★ 总中断由 main 打开 */
    last = Timer1_GetTick();

    while (1)
    {
        now = Timer1_GetTick();
        if ((unsigned int)(now - last) >= 500U)   /* 每 500ms */
        {
            last = now;
            /* 500ms 任务 */
        }
    }
}
```

### 4.2 驱动 DelayMs（本模块的原生用途）

`Delay.c` 只认 `Timer1_GetTick()` 一个函数，把 `Delay.c/.h` 与本模块一起加入工程即可：

```c
#include <REGX51.H>
#include "Timer1.h"
#include "Delay.h"

void main(void)
{
    Timer1_Init();          /* 只开 ET1 */
    EA = 1;                 /* ★ 必须：否则 tick_1ms 永远 0，DelayMs 永不返回 */

    while (1)
    {
        DelayMs(500);       /* 约 500ms；误差 ±1ms */
        /* ... */
    }
}
```

> 若先调用了会开 EA 的定时器模块（如 Timer0 三个节拍模块的 `Timer0_Init()`；`Music_Init()` / `PWM_Init()` 不碰 EA），EA 已经是 1，不会卡死；但**不要依赖别人替你开**——初始化顺序一变就是死循环。

### 4.3 给 4 键事件 KEY 提供 `elapsed_ms`（**传差值，不要传绝对值**）

4 键事件 KEY 要的是"距上次调用的毫秒增量"，而 `Timer1_GetTick()` 返回的是累计值——必须自己作差：

```c
#include <REGX51.H>
#include "Timer1.h"
#include "KEY.h"

void main(void)
{
    unsigned int last, now;
    unsigned char k;

    Timer1_Init();          /* 只开 ET1 */
    EA = 1;                 /* ★ 必须 */
    last = Timer1_GetTick();

    while (1)
    {
        now = Timer1_GetTick();
        Key_Scan((unsigned int)(now - last));   /* 差值才是 elapsed_ms */
        last = now;

        while ((k = Key_GetDown()) != 0) { /* 处理按下 */ }
        while ((k = Key_GetLong()) != 0) { /* 处理长按 */ }
        while ((k = Key_GetUp())   != 0) { /* 处理释放 */ }
    }
}
```

> **不要写 `Key_Scan(Timer1_GetTick())`** —— `Timer1_GetTick()` 是"开机至今的绝对毫秒"，不是增量；开机 1 秒后传进去的就是 1000ms，消抖/长按会瞬间误触发。这是累计式时基与取走式 `Timer0_TakeTick()` 最直观的区别。

### 4.4 给单键 KEY 供 10ms 调用节拍

单键版要求**每 10ms 调一次** `KEY_Scan()`；累计毫秒要自己累加、每满 10ms 调一次（来晚了就按 10ms 补调）：

```c
#include <REGX51.H>
#include "Timer1.h"
#include "KEY.h"

void main(void)
{
    unsigned int last, now, acc = 0;

    Timer1_Init();          /* 只开 ET1 */
    EA = 1;                 /* ★ 必须 */
    KEY_Init();
    last = Timer1_GetTick();

    while (1)
    {
        now = Timer1_GetTick();
        acc += (unsigned int)(now - last);
        last = now;
        while (acc >= 10U)        /* 每累计 10ms 扫一次 */
        {
            acc -= 10U;
            if (KEY_Scan()) { /* 一次新的按下 */ }
        }
    }
}
```

### 4.5 硬件清单

| 部件 | 接法 |
|------|------|
| 主控 | STC89C52 / AT89S52，12MHz（11.0592MHz 改 `FOSC`） |
| 节拍 | 片上 Timer1，无外部接线 |
| 下载 | P3.0/P3.1 接 USB-TTL |

---

## 五、移植指南（怎么修改一下就能套用）

### 步骤 1：拷文件 + 初始化 + **main 里 `EA = 1`**

把 `Timer1.c/.h` 拖进工程；`main` 开头：

```c
Timer1_Init();      /* 方式1、1ms 重装、TF1=0、TR1=1、ET1=1 */
EA = 1;             /* ★ 总中断由 main 开关；本模块不碰 EA */
```

不占 I/O，不需要 `Board.h`；只依赖 `<REGX51.H>`。

### 步骤 2：换晶振（12MHz ↔ 11.0592MHz）

只改一行：

```c
#define FOSC 11059200UL     /* 11.0592MHz；12MHz 时写 12000000UL */
```

| 晶振 | 机器周期 | 1ms 计数 | 手工重装值 | 本模块宏自动算 |
|------|----------|----------|------------|----------------|
| 12MHz | 1µs | 1000 | `0xFC18` | `0xFC18` |
| 11.0592MHz | ≈1.085069µs | ≈921.6（取 922 或 921） | `0xFC66`（922，≈1000.6µs） | `0xFC67`（921，≈999.4µs，整数截断） |

两种取整相差 0.06%，都远小于 1ms 节拍本身的量化误差；要严格四舍五入可写 `((FOSC / 12UL) * TIMER_TICK_MS + 500UL) / 1000UL`。

### 步骤 3：改节拍周期

```c
#define TIMER_TICK_MS 1     /* 改成 2、5、10… */
```

12MHz 下：2ms → `0xF830`；5ms → `0xEC78`；10ms → `0xD8F0`。

⚠ 改周期后 `Timer1_GetTick()` 的**单位跟着变成"几个 2/5/10ms"**：

- `DelayMs()` 内部比较的是 tick 数，`TIMER_TICK_MS != 1` 时它不再等于毫秒——按 [Delay README](../Delay模块_Timer1节拍驱动_差值毫秒延时/README.md) 步骤 4 改成 `(ms + TIMER_TICK_MS - 1) / TIMER_TICK_MS`，或保持 1ms 不动；
- 给 `Key_Scan(elapsed_ms)` 时要乘回 `TIMER_TICK_MS`（2ms 版 ×2、10ms 版 ×10）；
- 如果只是要毫秒时基，保持 `TIMER_TICK_MS = 1` 最省心。

### 步骤 4：Timer1 只有一个主人——与 Timer1·50ms、Timer1·50µs、UART 互斥

本模块、**Timer1·50ms 模块**、**Timer1·50µs 模块**都实现 Timer1 初始化 + ISR，中断号同为 3、向量同为 0x1B，三者**同名 `Timer1.c/.h`、`Timer1_Init(void)`、`Timer1_Routine` 中断**，只能选一个：

- 本模块与 Timer1·50ms：二者还同 `__TIMER1_H__`；`Timer1_Init()` 的 EA 行为相反（本模块只开 ET1，50ms 版会连 EA 一起开），接口也不同（`Timer1_GetTick()` vs `Timer1_TakeTick()` / `Timer1_Reload()`）；
- 本模块与 Timer1·50µs：`Timer1_Routine` 不能同时存在，编译会直接冲突；50µs 版用 `Timer1_GetTicks()`（**复数，8 位 50µs 自由计数**）/ `Timer1_DelayTicks(n)` / `Timer1_Take50ms()`，ISR **每 50µs 翻转 `ADC_CLK`（P2.4）**，依赖 `Board.h`、方式 2、`using 2`——这些本模块都没有，**不能直接拿来喂 ADC**；
- **UART 模块**（[README](../UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发/README.md)）用 Timer1 方式 2 做 9600bps 波特率（`TH1 = 0xFD`、`TR1 = 1`，**不开 ET1**），同样独占 Timer1：与本模块、50ms、50µs 三个节拍模块以及 Delay、ADC0808 都互斥（配置互相覆盖；若本模块 ET1 开着还会被 307.2kHz 溢出率拖死）；要 UART + Delay 只能把 UART 波特率改到 Timer2；
- **纯 Delay 工程**：直接用本模块；
- **纯 ADC0808 工程**：用 Timer1·50µs 模块；
- **Delay + ADC 同场**：用 Timer1·50µs 模块的 50µs ISR，按 [ADC README](../ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md) 步骤 1（及 Timer1·50µs README 扩展路线 6.1）在里面加 20 次分频的 `tick_1ms` + `Timer1_GetTick()`；或把其中一个迁到 Timer2；
- 与 Timer0 三个节拍变体、Music、PWM、KEY、LED **不冲突**（它们占的是 Timer0 或 GPIO）；本模块也不会去动 Timer0 的 `TMOD` 低半字节。
- 仓库的 [UART 模块](../UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发/README.md) 就用 Timer1 方式 2 做波特率发生器（`TH1 = 0xFD`、`TR1 = 1`，不开 ET1）：与本模块互斥（配置互相覆盖；若本模块 ET1 开着还会被 307.2kHz 溢出率拖死）；要 UART + Delay 只能把波特率改到 Timer2。

### 步骤 5：EA 的开关时机与临界区

`Timer1_Init()` 只开 ET1，不碰 EA；`Timer1_GetTick()` 保存并恢复 EA，所以：

- 想避免初始化中途进中断：先调 `Timer1_Init()`（此时 EA 还没开），把其它外设初始化完，再 `EA = 1`；
- 若初始化顺序里已有别的模块提前开了 EA，`Timer1_Init()` 末尾 `ET1 = 1` 后 1ms 就会开始进中断，属正常；
- 不要在 `EA = 0` 的临界区里等 `Timer1_GetTick()` 变化（tick 不走，会死等）；`Timer1_GetTick()` 自身可以在临界区/其它 ISR 里安全调用。

### 步骤 6：换编译器

- `interrupt 3` 在 SDCC 写作 `__interrupt(3)`；`bit` 类型写作 `__bit`；
- `volatile`、`unsigned int`（16 位）行为一致；
- `TMOD/TH1/TL1/TR1/TF1/ET1/EA` 在 `<8051.h>` 里都有；`<REGX51.H>` 换成 `<8051.h>`。

---

## 六、扩展路线（改哪里能得到什么）

### 6.1 非阻塞软定时器

Delay README 的 `DelayCheck(start, ms)` 直接基于本模块：

```c
unsigned char DelayCheck(unsigned int start, unsigned int ms)
{
    return (unsigned int)(Timer1_GetTick() - start) >= ms;
}
```

### 6.2 Timer0 被 Music/PWM 占用时，用它当 KEY 的毫秒时基

Timer0 上 Music、PWM 与节拍模块互斥（Music 与 PWM 本身不同时使用）。若当前工程要让 Timer0 归 Music 或 PWM，而 Timer1 又空闲（没有 ADC0808）：

- 4 键事件 KEY：按 4.3 用 `(unsigned int)(now - last)` 喂 `Key_Scan()`；
- 单键 KEY：按 4.4 每累计 10ms 调一次 `KEY_Scan()`；
- 注意 `Timer1_Init()` 后仍要 `EA = 1`。

若 Timer1 归 ADC，则按 ADC README 步骤 1 的合并 ISR 分频出 1ms 再取差值。

### 6.3 与 ADC0808 合并成一个 50µs ISR

见 [ADC README](../ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md) 步骤 1：同一个 ISR 里翻转 `ADC_CLK`、累加 50µs 计数，每 20 次给 `tick_1ms++`，对外同时暴露 `Timer1_GetTick()` 与 `Timer1_GetTicks()` / `Timer1_DelayTicks()`。本模块的 `Timer1_GetTick()` 实现（保存/恢复 EA）可原样搬过去。

### 6.4 降中断率：把 `TIMER_TICK_MS` 改成 10

10ms 中断 100 次/秒比 1ms 省 CPU/功耗，但 tick 单位变成 10ms，所有消费方都要换算（见步骤 3）；Delay 要按 `(ms + TICK_MS - 1) / TICK_MS` 改。**如果主控只是跑 Delay 毫秒级延时，不建议改**。

### 6.5 超过 65.5s 的长计时

`tick_1ms` 是 16 位，65.536s 回绕。要更长计时，在应用层再维护一个"高 16 位"（每检测到回绕/每 30s 加一次）组成 32 位毫秒；或改 `TIMER_TICK_MS = 10` 把单次回绕拉长到 655.36s。差值法只要两次间隔 < 一个回绕周期就自动正确。

---

## 七、资源占用

| 资源 | 占用情况 |
|------|----------|
| I/O | **无** |
| 定时器 | **Timer1**（方式 1，16 位，中断号 3 / 向量 0x1B） |
| 中断 | **ET1 + EA**（ET1 在 `Timer1_Init()` 内打开；**EA 由 main 打开**） |
| RAM | 约 2B（`tick_1ms` 16 位）+ 少量局部 |
| ROM | 约 0.2KB（初始化 + ISR + 取节拍） |
| CPU | ISR 1000 次/秒；每次几条指令，约占 CPU 1~2%（12MHz，视编译器） |
| 节拍范围 | 16 位，0~65535ms，65.536s 回绕；只读快照、不清零 |

与其他模块同时使用：本模块**不占 I/O**，但占 **Timer1 的中断向量**。纯 Delay 工程直接用它；与 Timer1·50ms / Timer1·50µs 模块三选一（同名文件 / 同名 `Timer1_Init()` / 同 ISR）；与 ADC0808 同场时改用 Timer1·50µs 模块并在其 50µs ISR 里加 1ms 计数（或让位到 Timer2）；与 Timer0 节拍 / Music / PWM / KEY / LED 均可同场。

---

## 八、使用边界（防坑清单）

1. **`EA = 1` 不能忘**：`Timer1_Init()` 只开 ET1、不碰 EA；漏了这行 `Timer1_GetTick()` 恒为 0，`DelayMs()` 永不返回（直接把"忘了开 EA"变成死循环）。
2. **`Timer1_GetTick()` 是累计值，不清零**：只能用差值 `(unsigned int)(now - start)`；**不要直接写 `Key_Scan(Timer1_GetTick())`**（那是开机至今的绝对毫秒，不是 `elapsed_ms`）。
3. **与 Timer1·50ms、Timer1·50µs 模块互斥**：三者同中断号 3 / 向量 0x1B、同名 `Timer1.c/.h`、`Timer1_Init()`、同 ISR；1ms 与 50ms 还同 `__TIMER1_H__`（50ms 版 `Timer1_Init()` 会开 EA、用 `Timer1_TakeTick()` / `Timer1_Reload()`）；50µs 版方式 2、ISR 翻转 `ADC_CLK`、用 `Timer1_GetTicks()`（复数）/ `Timer1_DelayTicks()` / `Timer1_Take50ms()`、依赖 `Board.h`；三者不能同编；与 ADC 共存按 ADC README 步骤 1 用 50µs 模块并加 1ms 计数。
4. **16 位 65.536s 回绕**：单次延时 ≤ 65535ms；两次差值间隔必须小于一个回绕周期；更长请外层累加。
5. **12MHz 定标**：11.0592MHz 板子必须改 `FOSC`，否则 1ms 变成约 1.085ms（慢 8.5%）；改后自动得 `0xFC67`（921 计数 ≈999.4µs），手工取整 922 是 `0xFC66`。
6. **改 `TIMER_TICK_MS` 会改单位**：`DelayMs()` 的"tick 数 = 毫秒"前提只在 `TIMER_TICK_MS = 1` 时成立；改成 2/10ms 后 `Delay.c`、`Key_Scan()` 的换算都要跟着改。
7. **`Timer1_Init()` 只动 `TMOD` 高半字节**：保留 Timer0 配置，所以能和 Timer0 节拍模块同场；但这不代表能和 ADC 的 Timer1 ISR 共存——向量冲突是另一回事。
8. **`Timer1_GetTick()` 可在临界区 / 其它 ISR 里调用**：它先存后恢复 EA，不会误开中断；但如果你在 `EA = 0` 期间死等 tick 变化，tick 永远不会变。
9. **`Timer1_Init()` 不清零 `tick_1ms`**：`tick_1ms` 只在启动时由 C 启动代码清一次；重复初始化只重装计数器、继续累加。要"从零开始计时"就在 main 里记下 `start = Timer1_GetTick()`。
10. **文件名 / 函数名约定**：`Timer1.c/.h`、`Timer1_Init()`、`Timer1_Routine(void) interrupt 3`、`Timer1_GetTick()`；同一工程不要再放另一个 `Timer1_Init()` / 另一个 Timer1 ISR（包括 Timer1·50ms / Timer1·50µs 模块与 [UART 模块](../UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发/README.md) 的 Timer1 波特率配置）。
11. **矩阵键盘 MatrixKey 也消费 `Timer1_GetTick()` + `TIMER_TICK_MS`**：它硬依赖本模块的 `Timer1.h`（Timer1·50ms / 50µs 版缺这两个符号）；`MatrixKey.c` 只包含 `Timer1.h` 没问题，但 `TIMER_TICK_MS` 与 Timer0 节拍模块的 `Timer0.h` 宏重名（1ms 版同为 1，Timer0·2ms 是 2、10ms 是 10）——同一 `.c` 同时包含 `Timer1.h` 与 Timer0·2ms/10ms 的 `Timer0.h` 会宏重定义；改 `TIMER_TICK_MS` 还会同步影响 MatrixKey 的 `DEBOUNCE_TICKS = DEBOUNCE_MS / TIMER_TICK_MS` 换算。

> **模块定位**：仓库里第四个纯时基模块（Timer0 三个取走/差值式 + Timer1 这一个累计式；同外设另有 50ms 秒表、50µs ADC 时钟变体），补上了 Delay 一直要求"自备"的 Timer1 硬件层。它的三个取舍：**累计只读**（配差值法，不配"取走清零"的消费方式）、**只开 ET1 / EA 留给 main**（初始化顺序可控，但忘开 EA 会死等）、**保存/恢复 EA 读快照**（临界区、ISR 里调用都安全）。Timer1 这个硬件只有一个主人：纯 Delay / KEY 毫秒时基 / 矩阵键盘 MatrixKey（节拍戳判稳）用它；秒表 / 粗节拍用 Timer1·50ms；ADC0808 的 50µs 时钟与 50ms 采样节拍用 Timer1·50µs（三者同名文件 / 同 `Timer1_Init()`，三选一）；要 ADC + Delay 共存就在 50µs ISR 里加 1ms 计数——**资源表就是用来做这种取舍的**。
