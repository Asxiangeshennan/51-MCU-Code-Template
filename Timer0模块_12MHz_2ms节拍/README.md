# Timer0模块_12MHz_2ms节拍

纯时基模块（硬件层）：**Timer0，12MHz、2ms 中断一次**，ISR 只重装初值并累加 `tick_2ms`；`Timer0_TakeTick()` **取走并清零** 16 位计数，返回"自上次调用以来经过了几个 2ms"。**不占任何 I/O、不做业务**。12MHz 定标：重装值 `65536 − 2000 = 63536 = 0xF830`。

> ⚠️ **移植前必改（源码少了一行）**：`Timer0_Init()` 里只有 `TMOD &= 0xF0;`，**缺 `TMOD |= 0x01;`** —— 清完低半字节后 Timer0 实际落在**方式 0（13 位定时）**，不是注释写的"方式 1（16 位）"。按现状编译，`0xF830` 只计约 240µs 就溢出，2ms 会变成约 **240µs（快 8 倍多）**。修复：在该行后补 `TMOD |= 0x01;`（见移植步骤 1）。
>
> 配套文章：[51单片机Timer0 2ms节拍_12MHz系统时基模块的设计与实现（CSDN）](https://blog.csdn.net/2503_93333717/article/details/172801396)

## 模块信息

| 项目 | 说明 |
|------|------|
| 对外接口 | `void Timer0_Init(void)` —— 方式 1、2ms 中断、开 ET0/EA/TR0（**需补 `TMOD \|= 0x01`**）；`unsigned int Timer0_TakeTick(void)` —— **原子读取并清零** 16 位计数，返回自上次调用以来的 **2ms 节拍数** |
| 占用引脚 | **无**（纯片上定时器） |
| 占用片上资源 | **Timer0**（方式 1，16 位，中断号 1 / 向量 0x0B）+ ET0/EA + 约 2B RAM + 约 0.2KB ROM；ISR 约 500 次/秒（修复后） |
| 依赖 | 无（仅 `REGX51.H`）；**与 Timer0·10ms、Timer0·1ms、Music、PWM 的 Timer0 实现互斥**（同向量；三个节拍模块与 PWM 四个模块都自带同名 `Timer0.c/.h`，Music 的 ISR 在 `Music.c`） |
| 前置条件 | ① **先补 `TMOD \|= 0x01;`** 再调 `Timer0_Init()`；② 至少每 **131s** 调一次 `Timer0_TakeTick()`（16 位计数回绕）；③ 返回单位是 **2ms 节拍数**，毫秒 = 返回值 × 2；④ `Timer0_TakeTick()` 结束时**无条件 `EA=1`**，不要在关中断临界区里调用；⑤ 与另外四个 Timer0 实现不能同时编译 |
| 时间基准 | **12MHz / 12T**：2ms = 2000 个机器周期，重装值 `65536 − 2000 = 63536 = 0xF830`；11.0592MHz 时 `65536 − 1843 = 63693 = 0xF8CD`（改 `FOSC` 自动算） |
| 节拍范围 | 16 位计数，0~65535 个 2ms = **最长 131.07s** 回绕；取走即清零 |

配套模块：[Timer0模块_12MHz_1ms节拍](../Timer0模块_12MHz_1ms节拍/README.md)（1ms 版，**同名 `Timer0_TakeTick()` 但返回毫秒**，互斥）；[Timer0模块_11.0592MHz_10ms节拍](../Timer0模块_11.0592MHz_10ms节拍/README.md)（10ms 版，返回节拍数，互斥）；[KEY模块_P3.2~P3.5_4键定时消抖事件](../KEY模块_P3.2~P3.5_4键定时消抖事件/README.md)（`elapsed_ms` 要毫秒 → 本模块 ×2）；[KEY模块_P1.0_单键定时消抖事件](../KEY模块_P1.0_单键定时消抖事件/README.md)（10ms 调用 → 本模块每 5 个 tick 调一次）；[计数模块_INT0INT1_下降沿计数_999饱和](../计数模块_INT0INT1_下降沿计数_999饱和/README.md)（`Counter_Scan(elapsed_ms)` 要毫秒 → 同样 `Timer0_TakeTick() * 2U`，与 `Key_Scan` 共用一次取出的值）。

---

## 一、三个 Timer0 节拍变体怎么选

仓库现在有三个纯节拍模块，都是 Timer0、设计上都是方式 1（**2ms 版源码漏了方式位，见下**）、都叫 `Timer0.c/.h`、都只有一个 `Timer0_Init()` + ISR + 取节拍函数——**只能选一个编译**：

| 特征 | Timer0·10ms（11.0592MHz） | Timer0·1ms（12MHz） | **Timer0·2ms（12MHz）** |
|------|---------------------------|---------------------|--------------------------|
| 中断周期 | 10ms | 1ms | **2ms** |
| 重装值 | `0xDC00` | `0xFC18` | **`0xF830`** |
| 取节拍函数 | `Timer0_TakeTicks()` | `Timer0_TakeTick()` | **`Timer0_TakeTick()`（同名！）** |
| 返回单位 | **10ms 节拍数** | **毫秒** | **2ms 节拍数** |
| 取走方式 | 差值（不丢计数） | 取走清零 | **取走清零** |
| 位宽 / 最长 | 8 位 / 2.56s | 16 位 / 65.5s | **16 位 / 131s** |
| 喂 4 键事件 KEY | ×10 | 直接传 | **×2** |
| 喂单键 KEY | 每 tick 一次 | ÷10 | **÷5** |
| 备注 | 最省中断 | 直接出毫秒 | 字节数同 1ms、周期长一倍；**注意同名不同单位** |

**最大的坑：1ms 版和 2ms 版函数同名 `Timer0_TakeTick()`，但一个返回毫秒、一个返回 2ms 节拍数。** 把 2ms 版当 1ms 版用，`Key_Scan(Timer0_TakeTick())` 传进去的"毫秒"只有实际的一半——消抖 10ms 变 5ms、长按 1000ms 变 500ms。**换模块必须同时换换算。**

---

## 二、2ms 是怎么算出来的

### 2.1 12MHz / 12T

```text
1 个机器周期 = 12 / 12MHz = 1µs
2ms = 2000 个机器周期
重装值 = 65536 − 2000 = 63536 = 0xF830
```

所以 `TH0 = 0xF8`、`TL0 = 0x30`，每 2ms 溢出一次中断。

### 2.2 11.0592MHz 板子

```text
1 个机器周期 = 12 / 11.0592MHz ≈ 1.085069µs
2ms 需要 2000µs / 1.085069µs ≈ 1843.2 → 取 1843
重装值 = 65536 − 1843 = 63693 = 0xF8CD
```

源码用宏算，换晶振只改 `FOSC`：

```c
#define FOSC       12000000UL
#define TMR_RELOAD (65536UL - (FOSC / 12UL) * TIMER_TICK_MS / 1000UL)
```

编译期检查结果是否在 1~65535，越界直接 `#error`。

### 2.3 16 位计数与"取走清零"

```c
static volatile unsigned int tick_2ms = 0;   /* 节拍计数（模块私有） */
```

- 16 位计数，0~65535 个 2ms，**最长 131.07s 回绕**；
- `Timer0_TakeTick()` 把 `tick_2ms` 读走并清零，返回"这一轮过了几个 2ms"；
- 读 16 位 + 写 0 用 `EA=0` 保护，防止被 2ms 中断打断。

---

## 三、源码解析

### 3.1 Timer0.h（全文）

```c
#ifndef __TIMER0_H__
#define __TIMER0_H__

#define TIMER_TICK_MS 2     /* 定时节拍周期：2ms（对应 12MHz 晶振，见 Timer0.c） */

void Timer0_Init(void);
unsigned int Timer0_TakeTick(void);  /* 原子读取自上次调用以来的节拍数并清零 */

#endif
```

头文件把两件事写死：**节拍周期 2ms**、**返回值是"自上次调用以来的节拍数"（清零）**。函数名 `Timer0_TakeTick` 与 1ms 版相同，**单位看 `TIMER_TICK_MS`**。

### 3.2 Timer0.c（全文）

```c
#include "Timer0.h"
#include <REGX51.H>

/* ---------- 时基参数：换晶振只改 FOSC ---------- */
#define FOSC       12000000UL   /* 晶振频率 Hz */
                               /* 装载值 = 65536 - 机器周期数，12MHz/2ms 时 = 0xF830 */
#define TMR_RELOAD (65536UL - (FOSC / 12UL) * TIMER_TICK_MS / 1000UL)

#define TMR_HI     ((unsigned char)((TMR_RELOAD >> 8) & 0xFF))
#define TMR_LO     ((unsigned char)(TMR_RELOAD & 0xFF))

#if (TMR_RELOAD <= 1) || (TMR_RELOAD >= 65536UL)
#error "TMR_RELOAD out of range: check FOSC / TIMER_TICK_MS"
#endif

static volatile unsigned int tick_2ms = 0;   /* 节拍计数（模块私有） */

void Timer0_Init(void)
{
    TMOD &= 0xF0;        /* 定时器0，方式1（16位） */
    TL0 = TMR_LO;
    TH0 = TMR_HI;
    TF0 = 0;             /* 清溢出标志 */
    TR0 = 1;             /* 启动定时器 */
    ET0 = 1;             /* 允许定时器0中断 */
    EA  = 1;             /* 开总中断 */
}

void Timer0_Routine(void) interrupt 1
{
    TL0 = TMR_LO;        /* 方式1不自动重装，中断内补装 */
    TH0 = TMR_HI;
    tick_2ms++;          /* 中断只管节拍，显示逻辑全部留在主循环 */
}

/* 原子读取并清零节拍计数：16 位读写在 8051 上非原子，关中断保护 */
unsigned int Timer0_TakeTick(void)
{
    unsigned int t;
    EA = 0;
    t = tick_2ms;
    tick_2ms = 0;
    EA = 1;
    return t;
}
```

六个设计点值得展开，其中 **③ 和 ④ 是两个必须知道的差异/问题**。

**① 中断只做两件事。** ISR 只重装和 `tick_2ms++`，业务全部留主循环。修复后 2ms 一次 = 500 次/秒，中断压力只有 1ms 版的一半。

**② 取走即清零，返回"本轮 2ms 节拍数"。** `Timer0_TakeTick()` 读走并写 0，调用者拿到"自上次调用以来过了几个 2ms"。毫秒 = 返回值 × 2。

**③ 保护中断的方式是"无条件 EA=1"，不是保存/恢复。** 1ms 版用 `bit ea_save = EA; EA=0; ...; EA=ea_save;`，本模块直接 `EA=0; ...; EA=1;`。区别只在一个场景暴露：**调用前 EA 本来是 0（关中断临界区）时，本模块会把它重新打开**。所以：不要在临界区里调用 `Timer0_TakeTick()`；要统一风格可改成保存/恢复版本。

**④ ⚠️ `Timer0_Init()` 少了 `TMOD |= 0x01;`（模式位）。** `TMOD &= 0xF0;` 把 Timer0 的低 4 位清成 `0000` —— 这是 **方式 0（13 位定时）**，不是注释里的方式 1。方式 0 只用 `TL0` 低 5 位 + `TH0` 8 位，`0xF830` 的初值只计约 240 个计数就溢出：

```text
方式0 初值 = (TH0 << 5) | (TL0 & 0x1F) = 0xF8 << 5 | 0x10 = 7952
溢出计数 = 8192 − 7952 = 240 → 约 240µs，而不是 2ms（快 8.3 倍）
```

修复只加一行：

```c
TMOD &= 0xF0;        /* 清 Timer0 方式位（保留 Timer1 配置） */
TMOD |= 0x01;        /* 补上这一行：Timer0 方式1（16位定时） */
```

**⑤ `volatile` 不能省。** `tick_2ms` 被 ISR 写、主循环读；不加 `volatile`，编译器可能把读取缓存成常量。

**⑥ `Timer0_Init()` 直接开 EA。** 头文件没写"EA 由 main 开"；它把 ET0、TR0、EA 一次开齐。初始化中途就可能进中断——但注意在第 ④ 点修复前，这个中断是 240µs 一次。

---

## 四、怎么用：2ms 节拍要 ×2 / ÷5

### 4.1 最小主循环

```c
#include <REGX52.H>
#include "Timer0.h"

void main(void)
{
    unsigned int n;

    Timer0_Init();          /* 修复 TMOD 后：2ms 节拍启动，EA 已开 */
    while (1)
    {
        n = Timer0_TakeTick();    /* 0、1、2… 个 2ms */
        while (n--)
        {
            /* 每 2ms 做一次的任务 */
        }
    }
}
```

### 4.2 喂 4 键事件 KEY（`×2` 换毫秒）

4 键事件 KEY 的 `Key_Scan(elapsed_ms)` 要**毫秒**，本模块返回的是 **2ms 节拍数**：

```c
Key_Scan(Timer0_TakeTick() * 2U);   /* 2ms × 2 = 毫秒，直接传 */
```

> **不要写 `Key_Scan(Timer0_TakeTick())`** —— 那会把 2ms 当成 1ms，消抖 10ms 变 5ms、长按 1000ms 变 500ms（1ms 版才是直接传）。

计数模块 [Counter](../计数模块_INT0INT1_下降沿计数_999饱和/README.md) 的 `Counter_Scan(elapsed_ms)` 同样要毫秒：与 4 键事件 KEY 同用时**只取一次** `Timer0_TakeTick()` 存变量，乘 2 后分别传：

```c
unsigned int elapsed = Timer0_TakeTick() * 2U;  /* 2ms 节拍 → 毫秒，取一次两处共用 */
Key_Scan(elapsed);
Counter_Scan(elapsed);
```

> 不传 `elapsed_ms` 或把 2ms 节拍当毫秒传：Counter 的释放复臂窗口会从 10ms 变成 5ms（及时复臂、抗抖变差）或永远等不到（不复臂，每键只计 1 次）。

### 4.3 喂单键 KEY（每 5 个 tick 调一次）

单键版要求每 10ms 调一次 `KEY_Scan()`；2ms 节拍 → **每 5 个 tick**：

```c
unsigned char div5 = 0;
unsigned int n = Timer0_TakeTick();
while (n--)
{
    if (++div5 >= 5)
    {
        div5 = 0;
        if (KEY_Scan()) { /* 一次新的按下 */ }
    }
}
```

### 4.4 多速率任务

```c
static unsigned int cnt100ms;     /* 100ms = 50 个 2ms */

while (1)
{
    unsigned int n = Timer0_TakeTick();
    while (n--)
    {
        if (++cnt100ms >= 50) { cnt100ms = 0; /* 100ms 任务 */ }
        /* 其他 2ms 任务 */
    }
}
```

### 4.5 硬件清单

| 部件 | 接法 |
|------|------|
| 主控 | STC89C52 / AT89S52，12MHz（11.0592MHz 改 `FOSC`） |
| 节拍 | 片上 Timer0，无外部接线 |
| 下载 | P3.0/P3.1 接 USB-TTL |

---

## 五、移植指南（怎么修改一下就能套用）

### 步骤 1：拷文件 + **补 TMOD 方式位** + 初始化

把 `Timer0.c/.h` 拖进工程。**先修 `Timer0_Init()`**（否则不是 2ms）：

```c
void Timer0_Init(void)
{
    TMOD &= 0xF0;        /* 清 Timer0 方式位（保留 Timer1 配置） */
    TMOD |= 0x01;        /* ★ 补上：方式1，16 位定时 */
    TL0 = TMR_LO;
    TH0 = TMR_HI;
    TF0 = 0;
    TR0 = 1;
    ET0 = 1;
    EA  = 1;
}
```

`main` 开头调用一次 `Timer0_Init()`。不占 I/O，不需要 `Board.h`。

### 步骤 2：换晶振（12MHz ↔ 11.0592MHz）

只改一行：

```c
#define FOSC 11059200UL     /* 11.0592MHz；12MHz 时写 12000000UL */
```

重装值自动算：12MHz → `0xF830`，11.0592MHz → `0xF8CD`（1843 个计数 ≈ 1999µs，误差可忽略）。

### 步骤 3：改节拍周期

```c
#define TIMER_TICK_MS 2     /* 改成 1、5、10… */
```

- 1ms：12MHz 下 `0xFC18`；
- 5ms：`65536 − 5000 = 60536 = 0xEC78`；
- 10ms：`0xD8F0`。

改周期后 `Timer0_TakeTick()` 返回的"1 个 tick"含义跟着变，所有 ×2 / ÷5 的换算都要同步。**如果只是要 1ms/10ms，直接用仓库的对应模块，别改这个**。

### 步骤 4：与另外四个 Timer0 实现互斥

本模块和 **Timer0·10ms**、**Timer0·1ms**、**Music**、**PWM** 都实现 Timer0 初始化 + ISR：

- 三个 Timer0 节拍模块**都同名 `Timer0.c/.h`**、同 `Timer0_Init()`、同 `Timer0_Routine` 中断——互相全冲突；
- 1ms 版与 2ms 版还**同函数名 `Timer0_TakeTick()`**，只是单位不同（毫秒 vs 2ms 节拍数）；
- PWM 同名 `Timer0.c/.h`，`Timer0_Init(unsigned int period_us)` 带参数；Music 在 `Music.c` 里有 `Timer0_Routine(void) interrupt 1`；
- **只能编译一个**。Music 与 PWM 本身不同时使用；三个节拍变体也只能选一个。

### 步骤 5：EA 的开关时机与临界区

`Timer0_Init()` 会置 `EA=1`；`Timer0_TakeTick()` 结尾也无条件 `EA=1`。怕初始化被中断打断就把 `Timer0_Init()` 放到所有外设初始化之后，或把两处 `EA=1` 都去掉由 main 统一开。**不要在关中断临界区里调用 `Timer0_TakeTick()`**（会把 EA 打开）。

### 步骤 6：换编译器

- `interrupt 1` 在 SDCC 写作 `__interrupt(1)`；`volatile`、`unsigned int`（16 位）行为一致；
- `TMOD/TH0/TL0/TR0/TF0/ET0/EA` 在 `<8051.h>` 里都有。

---

## 六、扩展路线（改哪里能得到什么）

### 6.1 作为 Delay 的时基？先补"绝对计数"

Delay 模块要的是 `Timer1_GetTick()` 这种**绝对毫秒计数**；本模块的 `Timer0_TakeTick()` 是"取走清零"的 2ms 节拍数——**不能直接替换**。要用，得加自由运行的 16 位毫秒计数 + `Timer0_GetMs()`，或把 Delay 改成取走式。

### 6.2 2ms 分频出 10ms / 100ms / 1s

100ms = 50 tick，1s = 500 tick（见 4.4）；比 1ms 版 ISR 少一半。

### 6.3 软定时器数组

把到期时间存成"2ms tick 数"放进数组，每个 tick 比较一次，可实现多个非阻塞定时器。

### 6.4 事件标志

ISR 只 `tick_2ms++`，主循环取走后置标志；不要在 ISR 里做业务。

### 6.5 低功耗

2ms 中断 500 次/秒，仍不适合低功耗；需要睡眠时改用 10ms/100ms 节拍或按需启动定时器。

---

## 七、资源占用

| 资源 | 占用情况 |
|------|----------|
| I/O | **无** |
| 定时器 | **Timer0**（方式 1，16 位，中断号 1 / 向量 0x0B） |
| 中断 | **ET0 + EA**（`Timer0_Init()` 内打开） |
| RAM | 约 2B（`tick_2ms` 16 位）+ 少量局部 |
| ROM | 约 0.2KB（初始化 + ISR + 取节拍） |
| CPU | ISR 约 500 次/秒（**修复 TMOD 后**）；每次几条指令，约占 CPU 1% 量级（12MHz） |
| 节拍范围 | 16 位，0~65535 × 2ms ≈ 131.07s；取走清零 |

与其他模块同时使用：本模块**不占 I/O**，但占 **Timer0 的中断向量**。与另外两个节拍变体、Music、PWM 只能选一个；与 Delay/ADC（Timer1）、KEY/LED（GPIO）不冲突。

---

## 八、使用边界（防坑清单）

1. **⚠️ 先修 `TMOD |= 0x01;`**：源码只做了 `TMOD &= 0xF0;`，落在方式 0（13 位），2ms 会变成约 240µs；不修则所有定时都不对。
2. **返回单位是 2ms 节拍数**：毫秒 = 返回值 × 2；喂 4 键事件 KEY 要 `Key_Scan(Timer0_TakeTick() * 2U)`，喂 Counter 的 `Counter_Scan()` 同样 ×2（同用时只取一次存变量，分别传），喂单键 KEY 每 5 个 tick 调一次。
3. **同名不同单位**：1ms 版和 2ms 版都叫 `Timer0_TakeTick()`，一个返回毫秒、一个返回 2ms 节拍数；换模块必须同时换换算。
4. **`Timer0_TakeTick()` 无条件 `EA=1`**：不是保存/恢复；不要在关中断临界区里调用，也不要指望它保持 EA=0。
5. **至少每 131s 取一次**：16 位计数回绕；超过 131s 会丢计数。
6. **与另外四个 Timer0 实现互斥**：三个节拍变体、Music、PWM 同向量；四个模块都同名 `Timer0.c/.h`，编译会直接冲突。
7. **不能直接给 Delay 当绝对时基**：Delay 要绝对 ms 计数；本模块是取走清零（见 6.1）。
8. **12MHz 定标**：11.0592MHz 必须改 `FOSC`，否则 2ms 变约 2.17ms（慢 8.5%）。
9. **`Timer0_Init()` 会开 EA**：初始化中途可能进中断；怕打断就放最后或删掉 `EA=1`。
10. **`TMOD` 只动低半字节**：保留 Timer1 配置；但别因此误以为可以和其它 Timer0 实现共存——向量冲突是另一回事。
11. **`TIMER_TICK_MS` 宏与 Timer1·1ms 的 `Timer1.h` 重名**：本模块的 `Timer0.h` 定义 `TIMER_TICK_MS 2`，Timer1·1ms 的 `Timer1.h` 定义 `TIMER_TICK_MS 1`（矩阵键盘 MatrixKey 依赖后者算 10ms 判稳）；同一个 `.c` 同时 `#include "Timer0.h"` 和 `"Timer1.h"` 会宏重定义（后包含的覆盖先包含的）——两套节拍模块同场时把包含拆到各自 `.c`，或改用 Timer0·1ms（值也为 1），并在 main 里别把 `TIMER_TICK_MS` 当"系统节拍"用。

> **模块定位**：仓库里第三个纯时基模块——和 1ms 版同为 12MHz、同为 16 位取走清零，只是把周期换成 2ms（ISR 少一半、回绕拉长到 131s、返回值变成 2ms 节拍数）。它的价值是"比 10ms 细、比 1ms 省"，代价是**多一层 ×2 换算**和**一个必须先修的 TMOD 方式位**。三个节拍变体、Music、PWM 共五个 Timer0 实现，同一时刻只能有一个主人——**资源表就是用来做这种取舍的**。
