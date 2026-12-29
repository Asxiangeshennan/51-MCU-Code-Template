# Timer0模块_11.0592MHz_10ms节拍

纯时基模块（硬件层）：**Timer0 方式 1，10ms 中断一次**，ISR 只重装初值并累加节拍；`Timer0_TakeTicks()` 返回"自上次调用以来新增的节拍数"，主程序来晚了可以补做、8 位回绕也正确。**不占任何 I/O、不做业务**，是单键 KEY、4 键事件 KEY、软定时器、数码管扫描等"周期任务"的公共时间基准。

> 配套文章：[51单片机Timer0 10ms节拍_11.0592MHz系统时基模块的设计与实现（CSDN）](https://blog.csdn.net/2503_93333717/article/details/172444760)

## 模块信息

| 项目 | 说明 |
|------|------|
| 对外接口 | `void Timer0_Init(void)` —— 方式 1、10ms 中断、开 ET0/EA/TR0；`unsigned char Timer0_TakeTicks(void)` —— 取走自上次调用以来新增的 **10ms 节拍数**（0、1、2…） |
| 占用引脚 | **无**（纯片上定时器） |
| 占用片上资源 | **Timer0**（方式 1，16 位，中断号 1 / 向量 0x0B）+ ET0/EA + 约 2B RAM + 约 0.2KB ROM |
| 依赖 | 无（仅 `REGX51.H`）；**与 Timer0·1ms、Timer0·2ms、Music、PWM 的 Timer0 实现互斥**（同向量 / 同文件名；Music 与 PWM 本身不同时使用，见使用边界） |
| 前置条件 | ① `Timer0_Init()` 调用一次；② **至少每 2.55s 调一次 `Timer0_TakeTicks()`**（8 位计数回绕）；③ 返回单位是 **10ms 节拍**，不是毫秒；④ 与另外四个 Timer0 实现不能同时编译（Music 与 PWM 本身不同时用） |
| 时间基准 | **11.0592MHz / 12T**：10ms = 9216 个机器周期，重装值 `65536 − 9216 = 56320 = 0xDC00`；换 12MHz 重装值 `0xD8F0`（改 `FOSC` 即可） |
| 节拍范围 | 8 位计数，0~255，回绕周期 **2.56s**；单次最多返回 255 个节拍 |

---

## 一、为什么需要"纯节拍"模块

单键 KEY 的注释里一直写着"配合 Timer0 10ms 模块"，4 键事件 KEY 要 `elapsed_ms`，软定时器/数码管扫描也要"每 10ms 来一次"。这些需求本质相同：**一个稳定、常驻、与业务无关的时间基准**。

本模块就是那个基准：

- 中断里**只做两件事**：重装初值、`tick_10ms++`；
- 业务全部留在主循环，通过 `Timer0_TakeTicks()` 取"过了几个 10ms"；
- 不占 I/O、不碰任何外设、不认识 KEY/LED/Music。

它和 Delay 模块的区别：Delay 是"阻塞等 N 毫秒"，本模块是"非阻塞地告诉你过了几个 10ms"——一个消耗时间，一个提供时间。

---

## 二、10ms 是怎么算出来的

### 2.1 11.0592MHz / 12T

```text
1 个机器周期 = 12 / 11.0592MHz = 1.085069...µs
10ms 需要 10000µs / 1.085069µs ≈ 9216 个机器周期
重装值 = 65536 − 9216 = 56320 = 0xDC00
```

所以 `TH0 = 0xDC`、`TL0 = 0x00`，每 10ms 溢出一次中断。

### 2.2 12MHz 板子

```text
1 个机器周期 = 1µs
10ms = 10000 个机器周期
重装值 = 65536 − 10000 = 55536 = 0xD8F0
```

源码用宏计算，不写死：

```c
#define FOSC       11059200UL
#define TMR_RELOAD (65536UL - (FOSC / 12UL) * TIMER_TICK_MS / 1000UL)
```

换晶振只改 `FOSC`（11.0592MHz → 12000000UL），重装值自动重算；编译期还会检查结果是否落在 1~65535，越界直接 `#error`。

### 2.3 节拍计数与回绕

```c
static volatile unsigned char tick_10ms;   /* 10ms 节拍计数（2.55s 回绕） */
```

- 8 位计数，0~255，**每 2.56s 回绕一次**；
- `Timer0_TakeTicks()` 用无符号差值 `now - last_tick`，255→0 回绕时仍然正确；
- 单次最多返回 255（2.55s）；主程序超过 2.55s 才来取，就无法区分"过了 2.56s"还是"过了 5.12s"——**要保证调用间隔 < 2.55s**。

---

## 三、源码解析

### 3.1 Timer0.h（全文）

```c
#ifndef __TIMER0_H__
#define __TIMER0_H__

#define TIMER_TICK_MS 10     /* 节拍周期：10ms（按键消抖、闪烁、超时的时间单位） */

void Timer0_Init(void);                 /* 初始化：方式1、10ms中断、开中断 */

/* 取走自上次调用以来新增的节拍数
 * 返回 0 表示 10ms 还没到；返回 2 表示主程序来晚了，需要补做两次任务
 * 8位计数回绕（255 -> 0）由模块内部用无符号差值处理 */
unsigned char Timer0_TakeTicks(void);

#endif
```

头文件把三件事写死了：**节拍周期 10ms**、**返回值是"新增节拍数"不是绝对计数**、**回绕由模块内部处理**。调用者只需要"取走并补做"。

### 3.2 Timer0.c（全文）

```c
#include <REGX51.H>
#include "Timer0.h"

/* ---------- 硬件档案 ----------
 * 片内 Timer0，方式1（16位定时），中断号1（向量 0x000B）
 * 11.0592MHz / 12T：10ms = 9216 个机器周期
 * 重装值 = 65536 - 9216 = 56320 = 0xDC00
 * 中断只重装初值并累加节拍，业务全部留在主循环
 *-----------------------------------------------------*/

#define FOSC       11059200UL
#define TMR_RELOAD (65536UL - (FOSC / 12UL) * TIMER_TICK_MS / 1000UL)

#define TMR_HI     ((unsigned char)((TMR_RELOAD >> 8) & 0xFF))
#define TMR_LO     ((unsigned char)(TMR_RELOAD & 0xFF))

#if (TMR_RELOAD <= 1) || (TMR_RELOAD >= 65536UL)
#error "TMR_RELOAD out of range: check FOSC / TIMER_TICK_MS"
#endif

static volatile unsigned char tick_10ms;   /* 10ms 节拍计数（2.55s 回绕） */
static unsigned char last_tick;            /* 上次被主程序取走的节拍 */

void Timer0_Init(void)
{
    TMOD &= 0xF0;         /* 清定时器0的方式位（保留 Timer1 配置） */
    TMOD |= 0x01;         /* 定时器0：方式1，16位定时 */
    TH0 = TMR_HI;
    TL0 = TMR_LO;
    TF0 = 0;              /* 清溢出标志 */

    tick_10ms = 0;
    last_tick = 0;

    ET0 = 1;              /* 允许定时器0中断 */
    TR0 = 1;              /* 启动定时器0 */
    EA  = 1;              /* 开总中断（与其他模块重复置1也安全） */
}

/* 取走节拍：返回自上次调用以来新增的节拍数
 * 主程序来晚了也不会漏任务；无符号减法在 255 -> 0 回绕时仍然正确 */
unsigned char Timer0_TakeTicks(void)
{
    unsigned char now;
    unsigned char ticks;

    now      = tick_10ms;
    ticks    = (unsigned char)(now - last_tick);
    last_tick = now;

    return ticks;
}

/* 定时器0中断：10ms 一次，只重装初值和累加节拍 */
void Timer0_Routine(void) interrupt 1
{
    TH0 = TMR_HI;
    TL0 = TMR_LO;
    tick_10ms++;
}
```

六个设计点值得展开。

**① 中断只做两件事，越短越好。** 10ms 一次就是 100 次/秒；ISR 里只重装、`tick++`，几条指令，CPU 占用可以忽略。业务全部留在主循环——**中断是"打拍子"，不是"干活"**。

**② `Timer0_TakeTicks()` 返回"增量"，不是绝对计数。** 主程序每次取走"自上次以来过了几个 10ms"，天然支持"来晚了补做"：返回 2 就做两次任务。这和 Delay 模块的差值法同一个思想。

**③ 8 位无符号差值处理回绕。** `(unsigned char)(now - last_tick)` 在 255→0 时仍然正确；计数只占 1B，代价是 2.56s 回绕，必须保证调用间隔小于它。

**④ `tick_10ms` 用 `volatile`。** ISR 写、主循环读；不加 `volatile`，编译器可能把主循环里的读取优化成常量。`last_tick` 只被主循环读写，不需要 `volatile`。

**⑤ `TMOD &= 0xF0; TMOD |= 0x01;` 只动 Timer0 的半字节。** 保留 Timer1 的配置——和 Music/PWM/Delay 的 TMOD 写法互补。**但 TMOD 不冲突不代表定时器不冲突**：本模块和 Music/PWM 都占 Timer0 的中断向量，见使用边界。

**⑥ `Timer0_Init()` 直接开 EA。** 头文件写明"开中断"；它把 ET0、TR0、EA 一次开齐。好处是调用者不会忘；代价是**初始化中途就可能进中断**，后面的外设初始化要保证不被 10ms 中断破坏（只读/只写自己的寄存器一般没事）。如果工程要求"最后统一开 EA"，把这一行删掉、由 main 统一开。

---

## 四、怎么用：给周期任务发"节拍"

### 4.1 最小主循环

```c
#include <REGX52.H>
#include "Timer0.h"

void main(void)
{
    unsigned char n;

    Timer0_Init();          /* 10ms 节拍启动，EA 已开 */
    while (1)
    {
        n = Timer0_TakeTicks();   /* 0、1、2… 个 10ms */
        while (n--)
        {
            /* 每 10ms 做一次的任务 */
        }
    }
}
```

`n == 0` 表示还没到 10ms，主循环直接空转；`n == 2` 表示来晚了，补做两次。

### 4.2 驱动单键 KEY（10ms 调用）

单键版 `KEY_Scan()` 的契约是"每 10ms 调一次"，正好一个 tick 一次：

```c
Timer0_Init();
KEY_Init();

while (1)
{
    unsigned char n = Timer0_TakeTicks();
    while (n--)
    {
        if (KEY_Scan())        /* 每 10ms 扫一次，20ms 消抖 */
        {
            /* 一次新的按下 */
        }
    }
}
```

**注意要 `while (n--)` 补做**：如果只 `if (n) KEY_Scan();`，来晚时少调几次，消抖时间会被拉长。

### 4.3 驱动 4 键事件 KEY（要毫秒，不是 tick）

4 键事件版的 `Key_Scan(unsigned int elapsed_ms)` 要的是**毫秒**，而 `Timer0_TakeTicks()` 返回的是**10ms 节拍数**。两种正确接法：

```c
/* 接法 A（推荐）：每个 tick 当成 10ms，逐次调用 */
unsigned char n = Timer0_TakeTicks();
while (n--) Key_Scan(10);

/* 接法 B：一次传入总毫秒数 */
unsigned char n = Timer0_TakeTicks();
if (n) Key_Scan((unsigned int)n * 10U);
```

> **最常见的错**：`Key_Scan(Timer0_TakeTicks())`——把 1 个 tick 当成 1ms，消抖 10ms 变 100ms，长按 1000ms 变 10s。**必须 ×10 或逐 tick 调用。**

计数模块 [Counter](../计数模块_INT0INT1_下降沿计数_999饱和/README.md) 的 `Counter_Scan(elapsed_ms)` 也要**毫秒增量**，换算规则完全相同（原生配 12MHz 1ms 版；这里必须把 10ms 节拍 ×10 或逐 tick 传 10）。与 4 键事件 KEY 同用时只取一次 `Timer0_TakeTicks()`，按同一种方式换算后分别传给 `Key_Scan` 与 `Counter_Scan`：

```c
unsigned char n = Timer0_TakeTicks();
while (n--) { Key_Scan(10); Counter_Scan(10); }   /* 或一次传 n * 10U */
```

> 直接把 `Timer0_TakeTicks()` 传给 `Counter_Scan()`：释放复臂窗口从 10ms 被放大成 100ms（松开后很久才允许下一次计数，快速连按会丢计）。

### 4.4 软定时器 / 多任务

```c
static unsigned char cnt100ms;

while (1)
{
    unsigned char n = Timer0_TakeTicks();
    while (n--)
    {
        if (++cnt100ms >= 10) { cnt100ms = 0; /* 100ms 任务 */ }
        /* 其他 10ms 任务 */
    }
}
```

数码管扫描、LED 闪烁、超时计时都可以挂在这个 10ms 节拍上——**一个时基，多个任务**。

---

## 五、移植指南（怎么修改一下就能套用）

### 步骤 1：拷文件 + 初始化

把 `Timer0.c/.h` 拖进工程，`main` 开头调用一次 `Timer0_Init()`。它不占 I/O，不需要 `Board.h`。

### 步骤 2：换晶振（11.0592MHz ↔ 12MHz）

只改一行：

```c
#define FOSC 12000000UL     /* 12MHz；11.0592MHz 时写 11059200UL */
```

重装值由宏自动算：11.0592MHz → `0xDC00`，12MHz → `0xD8F0`。改完编译期会检查范围。

### 步骤 3：改节拍周期

```c
#define TIMER_TICK_MS 10     /* 改成 1、5、20… */
```

- 1ms：`65536 − 921.6 ≈ 64614`（11.0592MHz，取整误差会累积，1ms 不是精确值）；
- 5ms：`65536 − 4608 = 60928`；
- 20ms：`65536 − 18432 = 47104`。

周期越短，ISR 越密；10ms 是"按键消抖、闪烁、超时"都够用的折中。改周期后所有 `Timer0_TakeTicks()` 的"1 个 tick"含义跟着变，业务换算要同步。

### 步骤 4：与其余四个 Timer0 实现互斥

这是本模块最重要的边界：

- **Timer0·1ms** 与 **Timer0·2ms**：都同名 `Timer0.c/.h`、同 `Timer0_Init()`、同 `Timer0_Routine` 中断——与本模块全部冲突；1ms 与 2ms 还共用 `Timer0_TakeTick()`（毫秒 vs 2ms 节拍数），三个节拍变体只能选一个；
- **Music** 在 `Music.c` 里有 `Timer0_Routine(void) interrupt 1`，也占 Timer0；
- **PWM** 在 `PWM.c` 里有 `Timer0_Routine(void) interrupt 1`，并且自带一份 **`Timer0.c/.h`**（`Timer0_Init(unsigned int period_us)`）——与本模块**文件名、函数名、中断向量全部冲突**；
- 五个实现只能编译一个。**Music 和 PWM 本身不会同时使用，三个节拍变体之间也三选一**，所以实际只需二选一：要用本模块，就不要放其他节拍变体与 Music/PWM（或把 Music/PWM 其中一个迁 Timer2）；要放 Music 或 PWM，就让出 Timer0 给节拍（10ms 从 Timer1 的 50µs tick ÷200 分频）。Timer2 只需容纳其中一个。

### 步骤 5：EA 的开关时机

`Timer0_Init()` 会置 `EA=1`。如果工程里其他外设初始化怕被中断打断（例如正在写多字节时序），可以：

- 把 `Timer0_Init()` 放到所有外设初始化之后；
- 或者删掉 `Timer0_Init()` 里的 `EA=1`，由 main 最后统一开。

### 步骤 6：换编译器

- `interrupt 1` 在 SDCC 写作 `__interrupt(1)`；`volatile`、`unsigned char` 行为一致；
- `TMOD/TH0/TL0/TR0/TF0/ET0` 在 `<8051.h>` 里都有；
- 编译期 `#if` 检查在 SDCC 下也成立（宏是常量表达式）。

---

## 六、扩展路线（改哪里能得到什么）

### 6.1 1ms 节拍：给 Delay 换时基

把 `TIMER_TICK_MS` 改 1，`Timer0_TakeTicks()` 就变成 1ms 增量。可以据此实现一个 `Timer0_GetMs()`：

```c
unsigned int ms;
unsigned char n;

n = Timer0_TakeTicks();
ms += n;             /* 1 tick = 1ms */
```

但 1ms 中断 1000 次/秒，ISR 开销明显上升；能用 10ms 就别用 1ms。

### 6.2 多速率任务：10ms 分频出 100ms / 1s

```c
static unsigned char d10, d100;

n = Timer0_TakeTicks();
while (n--)
{
    if (++d10 >= 10)  { d10 = 0;  /* 100ms */ }
    if (++d100 >= 100){ d100 = 0; /* 1s */ }
}
```

### 6.3 软定时器数组

把"到期时间"存进数组，每个 tick 比较一次，就能做多个非阻塞定时器（Delay 模块的 `DelayCheck` 思路）。适合菜单超时、闪烁、通信重试。

### 6.4 事件标志

ISR 里只 `tick++`，主循环取走后置标志；不要在 ISR 里做业务。这是"中断打拍子、主循环干活"的标准分工。

### 6.5 与低功耗配合

主循环可以"取 tick → 没事就睡眠 → 定时器唤醒"；注意 10ms 中断会把 MCU 频繁唤醒，低功耗场景要把节拍放宽（如 100ms）。

---

## 七、资源占用

| 资源 | 占用情况 |
|------|----------|
| I/O | **无** |
| 定时器 | **Timer0**（方式 1，16 位，中断号 1 / 向量 0x0B） |
| 中断 | **ET0 + EA**（`Timer0_Init()` 内打开） |
| RAM | 约 2B（`tick_10ms` + `last_tick`） |
| ROM | 约 0.2KB（初始化 + ISR + 取节拍） |
| CPU | ISR 100 次/秒，每次几条指令；CPU 占用可忽略 |
| 节拍范围 | 8 位，0~255，回绕 2.56s |

与其他模块同时使用：本模块**不占 I/O**，但占 **Timer0 的中断向量**。它与另外两个节拍变体、Music/PWM（Music 与 PWM 不同时用）互斥；与 Delay/ADC（Timer1）、KEY/LED（GPIO）不冲突。

---

## 八、使用边界（防坑清单）

1. **返回单位是 10ms 节拍，不是毫秒**：`Timer0_TakeTicks()` 返回 1 表示 10ms；给 `Key_Scan(elapsed_ms)` 或 `Counter_Scan(elapsed_ms)` 必须 `×10` 或逐 tick 传 10（同用时只取一次、同一种换算分别传）。
2. **至少每 2.55s 取一次**：8 位计数回绕，超过 2.56s 无法区分过了几个周期，任务会丢。
3. **与其余 Timer0 实现互斥**：1ms / 2ms 节拍变体同中断向量且同名 `Timer0.c/.h`；Music/PWM 同中断向量（PWM 还自带同名 `Timer0.c/.h`）。Music 与 PWM 本身不同时用，三个节拍变体也只选一个，所以实际是"节拍 vs 其中之一"的二选一。
4. **`Timer0_Init()` 会开 EA**：初始化中途可能进中断；怕打断就把 `EA=1` 删掉、由 main 最后统一开。
5. **11.0592MHz 定标**：12MHz 板子必须改 `FOSC`，否则 10ms 变成约 9.2ms（快 8.5%）。
6. **`tick_10ms` 是 8 位**：不要拿它做长时间计时（>2.55s），要长计时用 16 位软件累加。
7. **不要只 `if (n)` 不补做**：来晚时 `n>1`，只做一次会让周期任务变慢；要 `while (n--)`。
8. **不要在 ISR 里加业务**：10ms 中断里做耗时操作会拖累所有依赖它的任务；业务放主循环。
9. **`TMOD` 只动低半字节**：保留 Timer1 配置；但别因此误以为可以和 Music/PWM 共存——向量冲突是另一回事。
10. **文件名冲突**：本模块的 `Timer0.c/.h` 与 1ms、2ms 节拍模块及 PWM 模块的 `Timer0.c/.h` 同名；同工程只能留一份，或重命名。
11. **`TIMER_TICK_MS` 宏与 Timer1·1ms 的 `Timer1.h` 重名**：本模块的 `Timer0.h` 定义 `TIMER_TICK_MS 10`，Timer1·1ms 的 `Timer1.h` 定义 `TIMER_TICK_MS 1`（矩阵键盘 MatrixKey 依赖后者算 10ms 判稳）；同一个 `.c` 同时 `#include "Timer0.h"` 和 `"Timer1.h"` 会宏重定义（后包含的覆盖先包含的）——两套节拍模块同场时把包含拆到各自 `.c`，或改用 Timer0·1ms（值也为 1），并在 main 里别把 `TIMER_TICK_MS` 当"系统节拍"用。

> **模块定位**：仓库里第一个**纯时基模块**（后来补了 1ms、2ms 两个变体）——不占 I/O、不做业务，只提供 10ms 节拍和"取走增量"的接口。它补上了单键 KEY 注释里一直提到的"Timer0 10ms 模块"，也把 Timer0 的争用摆到了明面上：**三个节拍变体三选一，再与 Music/PWM（二者不同时用）二选一**。这不是模块的缺陷，而是 8051 只有三个定时器的现实——**资源表就是用来做这种取舍的**。
