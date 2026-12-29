# Timer0模块_12MHz_1ms节拍

纯时基模块（硬件层）：**Timer0 方式 1，1ms 中断一次**，ISR 只重装初值并累加 `tick_1ms`；`Timer0_TakeTick()` **取走并清零** 16 位毫秒计数，返回"自上次调用以来经过了多少毫秒"。**不占任何 I/O、不做业务**。12MHz 定标：重装值 `65536 − 1000 = 64536 = 0xFC18`。

> 配套文章：[51单片机Timer0 1ms节拍_12MHz系统时基模块的设计与实现（CSDN）](https://blog.csdn.net/2503_93333717/article/details/172510839)

## 模块信息

| 项目 | 说明 |
|------|------|
| 对外接口 | `void Timer0_Init(void)` —— 方式 1、1ms 中断、开 ET0/EA/TR0；`unsigned int Timer0_TakeTick(void)` —— **取走本轮经过的毫秒数并清零**（16 位，0~65535ms） |
| 占用引脚 | **无**（纯片上定时器） |
| 占用片上资源 | **Timer0**（方式 1，16 位，中断号 1 / 向量 0x0B）+ ET0/EA + 约 2B RAM + 约 0.2KB ROM；ISR 1000 次/秒 |
| 依赖 | 无（仅 `REGX51.H`）；**与 Timer0·10ms、Timer0·2ms、Music、PWM 的 Timer0 实现互斥**（同向量 / 同文件名 / 同 `Timer0_Init` / 同 ISR 名；2ms 版还同名 `Timer0_TakeTick()` 但单位是 2ms 节拍数） |
| 前置条件 | ① `Timer0_Init()` 调用一次；② **至少每 65.5s 调一次 `Timer0_TakeTick()`**（16 位计数回绕）；③ 返回单位是 **毫秒**；④ 取走即清零，不要连续调用两次取"累计值"；⑤ 与另外四个 Timer0 实现不能同时编译 |
| 时间基准 | **12MHz / 12T**：1ms = 1000 个机器周期，重装值 `65536 − 1000 = 64536 = 0xFC18`；11.0592MHz 时重装值 `65536 − 921 = 64615 = 0xFC67`（改 `FOSC` 自动算） |
| 节拍范围 | 16 位计数，0~65535，未取走时最长 **65.5s** 回绕；取走即清零 |

配套模块：[Timer0模块_11.0592MHz_10ms节拍](../Timer0模块_11.0592MHz_10ms节拍/README.md)（10ms 节拍版，**互斥**）；[Timer0模块_12MHz_2ms节拍](../Timer0模块_12MHz_2ms节拍/README.md)（2ms 节拍版，**同名 `Timer0_TakeTick()` 但返回 2ms 节拍数**，**互斥**）；[KEY模块_P3.2~P3.5_4键定时消抖事件](../KEY模块_P3.2~P3.5_4键定时消抖事件/README.md)（`Key_Scan(elapsed_ms)` 直接吃本模块的返回值）；[KEY模块_P1.0_单键定时消抖事件](../KEY模块_P1.0_单键定时消抖事件/README.md)（要 10ms 调用，用本模块需 ÷10）；[Delay模块_Timer1节拍驱动_差值毫秒延时](../Delay模块_Timer1节拍驱动_差值毫秒延时/README.md)（Delay 要的是**绝对**毫秒计数，本模块是"取走清零"，不能直接替换）；[计数模块_INT0INT1_下降沿计数_999饱和](../计数模块_INT0INT1_下降沿计数_999饱和/README.md)（`Counter_Scan(elapsed_ms)` 的原生毫秒时基；与 4 键事件 KEY 同用时只取一次 `Timer0_TakeTick()` 存变量，再分别传 `Key_Scan` 与 `Counter_Scan`）。

---

## 一、为什么现在有三个 Timer0 节拍模块

仓库里现在有三个纯节拍模块，都是 Timer0、设计上都是方式 1（2ms 版源码漏了 `TMOD |= 0x01;`，见 [Timer0·2ms README](../Timer0模块_12MHz_2ms节拍/README.md) 步骤 1）、都叫 `Timer0.c/.h`、都只有一个 `Timer0_Init()` + ISR：

| 特征 | Timer0·10ms（11.0592MHz） | **Timer0·1ms（12MHz）** | Timer0·2ms（12MHz） |
|------|---------------------------|--------------------------|--------------------------|
| 晶振 | 11.0592MHz | **12MHz** | 12MHz |
| 中断周期 | 10ms | **1ms** | 2ms |
| 重装值 | `0xDC00`（65536−9216） | **`0xFC18`（65536−1000）** | `0xF830`（65536−2000） |
| 取节拍函数 | `Timer0_TakeTicks()` | **`Timer0_TakeTick()`** | `Timer0_TakeTick()`（同名） |
| 返回单位 | **10ms 节拍数** | **毫秒** | **2ms 节拍数**（毫秒 = 返回值 × 2） |
| 返回方式 | 差值（`now - last`，不丢计数） | **取走清零**（`tick_1ms = 0`） | 取走清零（`tick_2ms = 0`） |
| 计数位宽 | 8 位（2.56s 回绕） | **16 位（65.5s 回绕）** | 16 位（131.07s 回绕） |
| 原生适配 | 单键 KEY（每 tick 调一次） | **4 键事件 KEY（直接传 ms）；单键 ÷10** | 4 键事件 KEY（×2 换 ms）；单键 ÷5 |

4 键事件 KEY 的源码注释写的是 `Timer0_TakeTick()`（单数、毫秒）——**正是这个 12MHz 1ms 模块的接口**。之前用 11.0592MHz 10ms 模块时要做 `×10` 换算；换成本模块后可以直接 `Key_Scan(Timer0_TakeTick())`。

⚠ **2ms 版也叫 `Timer0_TakeTick()`，但返回 2ms 节拍数**：喂 4 键事件 KEY 要 `Key_Scan(Timer0_TakeTick() * 2U)`，喂单键 KEY 每 5 个 tick 调一次（且先补 `TMOD |= 0x01;`）——**同名不同单位，换模块必须同时换换算**。

三个模块代价不同：1ms 中断 1000 次/秒（ISR 最密），但返回毫秒、16 位计数、直接喂 KEY；10ms 中断 100 次/秒（最省），但返回 10ms 节拍数、要换算；2ms 中断 500 次/秒，返回 2ms 节拍数、要 ×2 换算。**按晶振和精度选一个，不要同时加**（同名文件 + 同向量）。

---

## 二、1ms 是怎么算出来的

### 2.1 12MHz / 12T

```text
1 个机器周期 = 12 / 12MHz = 1µs
1ms = 1000 个机器周期
重装值 = 65536 − 1000 = 64536 = 0xFC18
```

所以 `TH0 = 0xFC`、`TL0 = 0x18`，每 1ms 溢出一次中断。

### 2.2 11.0592MHz 板子

```text
1 个机器周期 = 12 / 11.0592MHz ≈ 1.085069µs
1ms 需要 1000µs / 1.085069µs ≈ 921.6 → 取 921 或 922
重装值 = 65536 − 921 = 64615 = 0xFC67
```

源码用宏计算，换晶振只改 `FOSC`：

```c
#define FOSC 12000000UL
#define TMR_RELOAD (65536UL - (FOSC / 12UL) * TIMER_TICK_MS / 1000UL)
```

编译期检查结果是否落在 1~65535，越界直接 `#error`。

### 2.3 16 位计数与"取走清零"

```c
static volatile unsigned int tick_1ms = 0;    /* 距上次取走经过了几个1ms */
```

- 16 位计数，0~65535，**最长 65.5s 回绕**；
- `Timer0_TakeTick()` 把 `tick_1ms` 读走并**清零**——返回的是"这一轮过了多少毫秒"；
- 清零用 `EA=0` 保护：读 16 位变量、写 0 这两步不能被 1ms 中断打断（否则可能丢掉一次计数或读到半新半旧的值）；
- 保护结束**恢复原来的 EA**，而不是无条件 `EA=1`。

---

## 三、源码解析

### 3.1 Timer0.h（全文）

```c
#ifndef __TIMER0_H__
#define __TIMER0_H__

#define TIMER_TICK_MS 1     /* 节拍周期：1ms（按键消抖与长按计时的时间单位） */

void Timer0_Init(void);              /* 初始化：方式1、1ms中断、开中断 */
unsigned int Timer0_TakeTick(void);  /* 取走本轮经过的毫秒数（内部清零） */

#endif
```

头文件把两件事写死：**节拍周期 1ms**、**返回值是"本轮经过的毫秒数"（内部清零）**。

### 3.2 Timer0.c（全文）

```c
#include <REGX51.H>
#include "Timer0.h"

/* ---------- 硬件档案 ----------
 * 片内 Timer0，方式1（16位定时），中断号1（向量 0x000B）
 * 12MHz 晶振 / 12T 模式：1ms = 1000 个机器周期
 * 重装值 = 65536 - 1000 = 64536 = 0xFC18
 * 中断只重装初值并累加节拍，业务全部留在主循环
 *-----------------------------------------------------*/

/* 晶振频率：必须与 Proteus 中 AT89C51 的 Clock Frequency 属性一致（本电路为12MHz） */
#define FOSC 12000000UL
#define TMR_RELOAD (65536UL - (FOSC / 12UL) * TIMER_TICK_MS / 1000UL)

#define TMR_HI     ((unsigned char)((TMR_RELOAD >> 8) & 0xFF))
#define TMR_LO     ((unsigned char)(TMR_RELOAD & 0xFF))

#if (TMR_RELOAD <= 1) || (TMR_RELOAD >= 65536UL)
#error "TMR_RELOAD out of range: check FOSC / TIMER_TICK_MS"
#endif

static volatile unsigned int tick_1ms = 0;    /* 距上次取走经过了几个1ms */

void Timer0_Init(void)
{
    TMOD &= 0xF0;         /* 清定时器0的方式位（保留Timer1配置） */
    TMOD |= 0x01;         /* 定时器0：方式1，16位定时 */
    TL0 = TMR_LO;         /* 装1ms定时的初值（12MHz时重装值64536） */
    TH0 = TMR_HI;
    TF0 = 0;              /* 清溢出标志 */
    TR0 = 1;              /* 启动定时器0 */
    ET0 = 1;              /* 允许定时器0中断 */
    EA  = 1;              /* 开总中断（与其他模块重复置1也安全） */
}

/* 定时器0中断：1ms一次，只做重装初值和节拍计数 */
void Timer0_Routine(void) interrupt 1
{
    TL0 = TMR_LO;
    TH0 = TMR_HI;
    tick_1ms++;
}

/* 主循环取走节拍数并把计数清零（关中断保护，防止取数过程中被修改） */
unsigned int Timer0_TakeTick(void)
{
    unsigned int t;
    bit ea_save = EA;     /* 保存当前中断状态 */
    EA = 0;
    t = tick_1ms;
    tick_1ms = 0;
    EA = ea_save;         /* 恢复原状（而不是无条件重新开中断） */
    return t;
}
```

六个设计点值得展开。

**① 中断只做两件事。** 1ms 一次就是 1000 次/秒；ISR 里只重装、`tick_1ms++`，几条指令。业务全部留在主循环——**中断打拍子，主循环干活**。这是 1ms 高频率下控制 CPU 占用的关键。

**② 取走即清零，返回"本轮毫秒数"。** `Timer0_TakeTick()` 读走 `tick_1ms` 并写 0，调用者拿到的是"自上次调用以来过了多少毫秒"。天然适合 `elapsed_ms` 类的接口（4 键事件 KEY、软定时器）。

**③ 16 位读-清必须关中断。** `t = tick_1ms; tick_1ms = 0;` 是两条语句；若中间被 1ms ISR 打断并 `tick_1ms++`，清零会把它一起抹掉，或者读到"半新半旧"的 16 位值。`EA = 0 ... EA = ea_save` 把这段做成原子操作，并且**恢复原 EA**——不会把系统中断误打开。

**④ `volatile` 不能省。** `tick_1ms` 被 ISR 写、主循环读；不加 `volatile`，编译器可能把读取缓存成常量。

**⑤ `TMOD &= 0xF0; TMOD |= 0x01;` 只动 Timer0 半字节。** 保留 Timer1 配置。但 **TMOD 不冲突不代表定时器不冲突**：本模块和 10ms、2ms 节拍模块、Music、PWM 都占 Timer0 的中断向量，见使用边界。

**⑥ `Timer0_Init()` 直接开 EA。** 头文件写明"开中断"，它把 ET0、TR0、EA 一次开齐；初始化中途就可能进中断。要求"最后统一开 EA"的工程，删掉这一行由 main 统一开。

---

## 四、怎么用：毫秒节拍直接喂给 `elapsed_ms`

### 4.1 最小主循环

```c
#include <REGX52.H>
#include "Timer0.h"

void main(void)
{
    unsigned int n;

    Timer0_Init();          /* 1ms 节拍启动，EA 已开 */
    while (1)
    {
        n = Timer0_TakeTick();    /* 0、1、2… 毫秒 */
        while (n--)
        {
            /* 每 1ms 做一次的任务 */
        }
    }
}
```

`n == 0` 表示不到 1ms；`n == 5` 表示来晚了 5ms，补做 5 次。

### 4.2 直接喂 4 键事件 KEY（毫秒，无需换算）

```c
Timer0_Init();
while (1)
{
    Key_Scan(Timer0_TakeTick());   /* 返回就是毫秒，直接传 */

    k = Key_GetDown();             /* 取事件…… */
    ...
}
```

这正是 4 键事件 KEY 源码注释里的 `Timer0_TakeTick()` 原生写法——**不用 ×10**。

若同时使用计数模块 [Counter](../计数模块_INT0INT1_下降沿计数_999饱和/README.md)（`Counter_Scan(elapsed_ms)` 也要毫秒增量）：**只调一次 `Timer0_TakeTick()` 存到变量**（取走即清零，调两次第二次是 0），同一个 `elapsed` 分别传：

```c
Timer0_Init();
Counter_Init();                 /* 不开 EA；Timer0_Init 已开 */
while (1)
{
    unsigned int elapsed = Timer0_TakeTick();  /* 取一次，两处共用 */
    Key_Scan(elapsed);                          /* 4 键事件 KEY（可选） */
    Counter_Scan(elapsed);                      /* 计数复臂：释放稳定 10ms 后才允许下一次 */
    /* Counter_Get(...) 取两组 BCD 快照 */
}
```

### 4.3 喂单键 KEY（10ms 调用 ÷10）

单键版要求每 10ms 调一次 `KEY_Scan()`；1ms 节拍要自己分频：

```c
unsigned char div10 = 0;
unsigned int n = Timer0_TakeTick();
while (n--)
{
    if (++div10 >= 10)
    {
        div10 = 0;
        if (KEY_Scan()) { /* 一次新的按下 */ }
    }
}
```

如果只做单键 KEY、不需要 1ms 精度，直接用 10ms 节拍模块更省（ISR 100 次/秒 vs 1000 次/秒）。

### 4.4 软定时器 / 多任务

```c
static unsigned int cnt100ms;

while (1)
{
    unsigned int n = Timer0_TakeTick();
    while (n--)
    {
        if (++cnt100ms >= 100) { cnt100ms = 0; /* 100ms 任务 */ }
        /* 其他 1ms/10ms 任务 */
    }
}
```

1ms 是可分频的最小粒度：10ms、100ms、1s 都能用软件计数器得到。

---

## 五、移植指南（怎么修改一下就能套用）

### 步骤 1：拷文件 + 初始化

把 `Timer0.c/.h` 拖进工程，`main` 开头调用一次 `Timer0_Init()`。不占 I/O，不需要 `Board.h`。

### 步骤 2：换晶振（12MHz ↔ 11.0592MHz）

只改一行：

```c
#define FOSC 11059200UL     /* 11.0592MHz；12MHz 时写 12000000UL */
```

重装值自动算：12MHz → `0xFC18`，11.0592MHz → `0xFC67`（921 个计数 ≈ 0.9994ms，误差可忽略）。

### 步骤 3：改节拍周期

```c
#define TIMER_TICK_MS 1     /* 改成 10、20… */
```

- 10ms：`65536 − 10000 = 55536 = 0xD8F0`（12MHz）；
- 20ms：`65536 − 20000 = 45536 = 0xB1E0`（12MHz）；
- 周期越大 ISR 越省，但 `Timer0_TakeTick()` 返回的单位跟着变成"几个 10ms/20ms"，业务换算要同步。

> 如果只是想要 10ms 时基，直接用 [Timer0·10ms 模块](../Timer0模块_11.0592MHz_10ms节拍/README.md) 更合适（它本来就是 10ms 节拍数）；本模块的定位是"要毫秒"的场合。

### 步骤 4：与另外四个 Timer0 实现互斥

本模块和 **Timer0·10ms**、**Timer0·2ms**、**Music**、**PWM** 都实现 Timer0 初始化 + ISR：

- Timer0·10ms：同名 `Timer0.c/.h`、同 `Timer0_Init()`、同 `Timer0_Routine` 中断——全部冲突；
- Timer0·2ms：同名 `Timer0.c/.h`、同 `Timer0_Init()`、同 `Timer0_Routine` 中断，还同名 `Timer0_TakeTick()`（但返回 2ms 节拍数而非毫秒）——全部冲突；
- PWM：同名 `Timer0.c/.h`，`Timer0_Init(unsigned int period_us)` 参数不同——冲突；
- Music：`Music.c` 里有 `Timer0_Routine(void) interrupt 1`——同向量冲突；
- **只能编译一个**。Music 和 PWM 本身不同时使用，三个节拍变体之间三选一；它们和 Music/PWM 之间是二选一。要用本模块，就不放其他节拍变体与 Music/PWM，或把 Music/PWM 中的一个迁 Timer2（需另写 Timer2 的 ISR）。

### 步骤 5：EA 的开关时机

`Timer0_Init()` 会置 `EA=1`。怕初始化被中断打断就把 `Timer0_Init()` 放到所有外设初始化之后，或删掉里面的 `EA=1` 由 main 统一开。

### 步骤 6：换编译器

- `interrupt 1` 在 SDCC 写作 `__interrupt(1)`；`bit` 类型写作 `__bit`；
- `volatile`、`unsigned int`（16 位）、`EA` 行为一致；
- `TMOD/TH0/TL0/TR0/TF0/ET0` 在 `<8051.h>` 里都有。

---

## 六、扩展路线（改哪里能得到什么）

### 6.1 作为 Delay 的时基？先补"绝对计数"

Delay 模块要的是 `Timer1_GetTick()` 这种**绝对毫秒计数**（`while (Timer1_GetTick() - start < ms)`），而本模块的 `Timer0_TakeTick()` 是"取走清零"——**不能直接替换**。要用，得在模块里增加一个自由运行的 16 位毫秒计数 + `Timer0_GetMs()`，或者把 Delay 改成取走式。改之前先想清楚。

### 6.2 多速率任务

1ms 分频出 10ms / 100ms / 1s（见 4.4）；比 10ms 节拍更细，适合需要毫秒响应的软定时器。

### 6.3 软定时器数组

把到期时间存进数组，每个 1ms tick 比较一次，可实现多个非阻塞定时器（菜单超时、闪烁、通信重试）。

### 6.4 低功耗

1ms 中断会把 MCU 每 1ms 唤醒一次（1000 次/秒），低功耗场景不合适；改用 10ms/100ms 节拍，或让定时器只在需要时启动。

### 6.5 事件标志

ISR 只 `tick_1ms++`，主循环取走后置标志；不要在 ISR 里做业务。

---

## 七、资源占用

| 资源 | 占用情况 |
|------|----------|
| I/O | **无** |
| 定时器 | **Timer0**（方式 1，16 位，中断号 1 / 向量 0x0B） |
| 中断 | **ET0 + EA**（`Timer0_Init()` 内打开） |
| RAM | 约 2B（`tick_1ms` 16 位）+ 少量局部 |
| ROM | 约 0.2KB（初始化 + ISR + 取节拍） |
| CPU | ISR 1000 次/秒；每次几条指令，约占 CPU 1~2%（12MHz，视编译器） |
| 节拍范围 | 16 位，0~65535ms，最长 65.5s 回绕；取走清零 |

与其他模块同时使用：本模块**不占 I/O**，但占 **Timer0 的中断向量**。它与 Timer0·10ms、Timer0·2ms、Music、PWM 只能选一个；与 Delay/ADC（Timer1）、KEY/LED（GPIO）不冲突。

---

## 八、使用边界（防坑清单）

1. **返回单位是毫秒**：`Timer0_TakeTick()` 返回 1 就是 1ms；4 键事件 KEY 与 Counter 的 `Counter_Scan(elapsed_ms)` 都可直接传（同用时只取一次存变量再分别传），单键 KEY 要 ÷10 调一次。
2. **取走即清零**：不要连续调两次取"累计值"——第二次拿到的是两次调用之间的新增毫秒。要累计就在应用层加。
3. **至少每 65.5s 取一次**：16 位计数回绕；超过 65.5s 会丢计数。
4. **清零过程关 EA**：`Timer0_TakeTick()` 内部 `EA=0` 再恢复；不要在 ISR 里调用它（会打乱嵌套/时序），也不要在它前后依赖"EA 一定为 1"。
5. **与 Timer0·10ms / Timer0·2ms / Music / PWM 互斥**：同向量；其中三个节拍模块与 PWM 还同名 `Timer0.c/.h`，编译会直接冲突；1ms 与 2ms 版还同名 `Timer0_TakeTick()`，但单位不同（毫秒 vs 2ms 节拍数）。
6. **12MHz 定标**：11.0592MHz 板子必须改 `FOSC`，否则 1ms 变成约 1.085ms（慢 8.5%）。
7. **`Timer0_Init()` 会开 EA**：初始化中途可能进中断；怕打断就删掉 `EA=1` 由 main 统一开。
8. **不能直接给 Delay 当绝对时基**：Delay 要绝对 ms 计数；本模块是取走清零（见 6.1）。
9. **1ms 中断比 10ms 密 10 倍**：CPU 占用和功耗都更高；不需要毫秒精度就用 10ms 模块。
10. **`TMOD` 只动低半字节**：保留 Timer1 配置；但别因此误以为可以和其它 Timer0 实现共存——向量冲突是另一回事。
11. **`TIMER_TICK_MS` 与 Timer1·1ms 的 `Timer1.h` 同名**：两边 1ms 版都定义为 1，同一 `.c` 同时包含两本头文件不会因值冲突；但矩阵键盘 `MatrixKey.c` 靠 `Timer1.h` 的 `TIMER_TICK_MS` 算 `DEBOUNCE_TICKS = DEBOUNCE_MS / TIMER_TICK_MS`，别在 main 里把 `TIMER_TICK_MS` 重定义成别的值或同时包含 Timer0·2ms/10ms 的 `Timer0.h`（值 2/10 会重定义覆盖）。

> **模块定位**：仓库里第二个**纯时基模块**（第三个是 2ms 版），和 10ms 版、2ms 版是同一角色的三种取舍——**1ms 换精度、直接返回毫秒、原生适配 4 键事件 KEY 的 `Timer0_TakeTick()`**；10ms 版换低中断率、返回 10ms 节拍数；2ms 版 ISR 减半、16 位回绕拉长到 131s，但同名 `Timer0_TakeTick()` 返回的是 2ms 节拍数（且源码漏方式位）。三者共用 `Timer0.c/.h` 名字，和 Music/PWM 一起构成 Timer0 的五选一：**同一时刻只留一个 Timer0 主人**。
