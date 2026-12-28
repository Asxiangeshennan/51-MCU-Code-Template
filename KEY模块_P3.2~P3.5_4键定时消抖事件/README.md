# KEY模块_P3.2~P3.5_4键定时消抖事件

四键定时消抖事件模块（中厚 · 事件型）：K1~K4 接 **P3.2~P3.5**，每轮主循环调一次 `Key_Scan(elapsed_ms)`，每个键独立完成**消抖 + 按下/长按/释放三种事件**。消抖时间由传入的 `elapsed_ms` 累积，**不依赖固定调用周期**；长按 1000ms 只报一次；事件用位图暂存，读取即清除。**模块自身不调用任何定时器函数** —— 时间由调用者传入，`KEY.c` 是纯状态机。

> 配套文章：[51单片机四键定时消抖事件_P3.2~P3.5扫描模块的设计与实现（CSDN）](https://blog.csdn.net/2503_93333717/article/details/172126551)
>
> **与计数模块 Counter 共用 P3.2/P3.3**：[计数模块_INT0INT1_下降沿计数_999饱和](../计数模块_INT0INT1_下降沿计数_999饱和/README.md) 直接 `#include "KEY.h"`，复用本模块的 `KEY1`/`KEY2`/`KEY_DEBOUNCE_MS`，把 K1/K2 同时作为 **INT0/INT1 下降沿计数输入**。两模块共用同一个 `elapsed_ms`（`Key_Scan(elapsed)` 与 `Counter_Scan(elapsed)` 只取一次 `Timer0_TakeTick()` 存变量再分别传）；K3/K4 的"新按下"由应用层映射到 `Counter_Clear()`。所以本模块的 `KEY.h` 的 `KEY1/KEY2/KEY_DEBOUNCE_MS` 是 Counter 的编译前置条件，改这三项会同时影响 Counter。

## 模块信息

| 项目 | 说明 |
|------|------|
| 对外接口 | `void Key_Scan(unsigned int elapsed_ms)` —— 每轮主循环调一次，传入距上次调用的毫秒数；`unsigned char Key_GetDown(void)` / `Key_GetLong(void)` / `Key_GetUp(void)` —— 取走一个事件，返回键号 1~4，无事件返回 0 |
| 占用引脚 | **P3.2~P3.5**（DIP40 第 12~15 脚），K1~K4 另一端接 GND，**低电平 = 按下**；P3 有内部上拉，无需外接电阻；其中 **K1(P3.2)/K2(P3.3) 与计数模块 Counter 的 INT0/INT1 计数输入共用**（Counter 依赖本模块 `KEY.h`，见下文） |
| 占用片上资源 | 无定时器 / 无中断；**约 27B RAM**（4 键 × 4 组状态 + 3 个事件位图）+ 约 1KB ROM |
| 依赖 | **无代码依赖**（`KEY.c` 不调用任何外部函数）；调用者需提供 `elapsed_ms`（12MHz 1ms 版：`Timer0_TakeTick()` 直接是毫秒；12MHz 2ms 版：`Timer0_TakeTick() × 2`，同名不同单位且先补 `TMOD \|= 0x01`；11.0592MHz 10ms 版：`Timer0_TakeTicks() × 10`；Timer1·1ms 版：`Timer1_GetTick()` 是累计毫秒，须取差值 `(unsigned int)(now - last)` 且 main 要 `EA = 1`） |
| 前置条件 | ① 每轮主循环调一次 `Key_Scan()`；② `elapsed_ms` = **距上次调用经过的毫秒数**（差值法，回绕正确），不是绝对时间；③ 建议调用周期 1~5ms，10ms 为上限（精度受周期限制）；④ 上电默认全部释放，无需 Init |
| 事件语义 | **短按** = `GetDown` + `GetUp` 各一次；**长按** = `GetDown` + `GetLong` + `GetUp` 各一次（按住满 1000ms 只报一次长按） |
| 互斥提醒 | 与 4 键电平版、单键事件版共用 `KEY.c/.h` 与 `__KEY_H__`，**三个版本只能选一个**（见步骤 5） |

配套模块：[KEY模块_P1.4~P1.7_按下为低](../KEY模块_P1.4~P1.7_按下为低/README.md)（电平扫描版，无消抖/无长按）；[KEY模块_P1.0_单键定时消抖事件](../KEY模块_P1.0_单键定时消抖事件/README.md)（单键事件版，固定 10ms 调用）；[Delay模块_Timer1节拍驱动_差值毫秒延时](../Delay模块_Timer1节拍驱动_差值毫秒延时/README.md)（本模块不需要它，但可共用毫秒时基）；[LED模块_P0P2_低电平点亮](../LED模块_P0P2_低电平点亮/README.md)、[Music模块_P3.7扬声器_12MHz方波发声](../Music模块_P3.7扬声器_12MHz方波发声/README.md)（事件消费者）；[Timer1模块_12MHz_1ms节拍](../Timer1模块_12MHz_1ms节拍/README.md)（Timer1 空闲时的累计毫秒时基，方案 D：取差值喂 `Key_Scan`，不占 Timer0）；[计数模块_INT0INT1_下降沿计数_999饱和](../计数模块_INT0INT1_下降沿计数_999饱和/README.md)（直接复用本模块 `KEY.h` 的 `KEY1/KEY2/KEY_DEBOUNCE_MS`，K1/K2 兼作 INT0/INT1 下降沿计数输入，共用同一 `elapsed_ms`）。

---

## 一、接线与时间参数化消抖

### 1.1 接线

K1~K4 一端分别接 **P3.2 / P3.3 / P3.4 / P3.5**，另一端接 **GND**：

```text
VCC ──[芯片内部弱上拉]── P3.2 ──┐
                                 ├── K1 ──┐
GND ─────────────────────────────┴────────┘
（K2~K4 同理，依次接 P3.3 / P3.4 / P3.5）
```

- 按下：引脚被拉到 GND，读到 **0**；
- 松开：P3 准双向口内部弱上拉把引脚拉高，读到 **1**。

所以约定是"**低电平 = 按下**"。P3 自带弱上拉，**按键不需要外接上拉电阻**。

引脚复用要留意（当 GPIO 用没问题，但别同时开对应功能）：

| 引脚 | DIP40 | 复用 | 注意 |
|------|-------|------|------|
| P3.2 | 第 12 脚 | **INT0** | 可同时作外部中断 0 计数输入（Counter 模块的 K1，与 `Key_Scan()` 共用本键；`EA = 1` 后按下沿进 INT0 ISR） |
| P3.3 | 第 13 脚 | **INT1** | 同上（Counter 模块的 K2） |
| P3.4 | 第 14 脚 | **T0** | Timer0 用外部计数时冲突（内部定时不冲突） |
| P3.5 | 第 15 脚 | **T1** | 同上 |

### 1.2 从"固定 10ms"到"传入 elapsed_ms"

单键版的契约是"每 10ms 调一次"——周期变了，消抖时间就变。本模块换了个思路：**不规定调用周期，只要求你告诉我"距上次调用过了多少毫秒"**。

```c
/* 12MHz 1ms 版：Timer0_TakeTick() 直接返回毫秒 */
unsigned int elapsed = Timer0_TakeTick();
Key_Scan(elapsed);
```

消抖不再数"调用了几次"，而是数"电平偏离稳定态持续了多少毫秒"：

```text
cand_ms += elapsed_ms;
if (cand_ms >= KEY_DEBOUNCE_MS) { 确认翻转; cand_ms = 0; }
```

好处是：消抖窗口按毫秒计，不再随"调用次数"漂移；但**精度受调用周期限制** —— `elapsed_ms` 覆盖的是整个调用间隔，按键若在间隔中途变化，模块会把整段间隔都记到新电平上，所以消抖窗口可能偏短。周期越短越准，建议 1~5ms，10ms 是上限（误差可达一个周期）。代价是调用者要提供"经过了多少毫秒"——这正是 Timer0 节拍模块的角色：12MHz 1ms 版直接给毫秒，12MHz 2ms 版 ×2 换算（同名 `Timer0_TakeTick()`，返回 2ms 节拍数），11.0592MHz 10ms 版 ×10 换算。

### 1.3 每个键独立的状态机

每个键有 4 组状态，互不影响：

| 状态 | 作用 |
|------|------|
| `stable[i]` | 消抖后的稳定电平：1=按下，0=释放 |
| `cand_ms[i]` | 当前电平**偏离稳定态**已持续的毫秒数 |
| `hold_ms[i]` | 本次按住已持续的毫秒数（封顶 1000，防溢出） |
| `long_fired[i]` | 本次按住是否已报过长按（保证只报一次） |

一次扫描对每个键做三件事：

1. **消抖**：`level != stable` 就累加 `cand_ms`，达到 `KEY_DEBOUNCE_MS`（10ms）才把 `stable` 翻成新电平；中途电平回到稳定态，`cand_ms` 清零。
2. **边沿事件**：`stable` 由 0→1 产生 `ev_down`；由 1→0 产生 `ev_up`。
3. **长按计时**：`stable == 1` 时累加 `hold_ms`，达到 `KEY_LONG_MS`（1000ms）且 `long_fired == 0` 时产生 `ev_long`，并置 `long_fired` 锁存。

```text
按下           抖动           稳定按住                    松开
KEY      ‾‾╲_╱‾╲___╱‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾╲___╱‾‾
cand_ms      10ms 确认 → stable=1
hold_ms     0 ────────── 1000ms ──────────→ 长按事件
ev_down     ■（一次）                       
ev_long                          ■（一次）
ev_up                                            ■（一次）
```

### 1.4 三种事件与位图

事件不是"当前状态"，而是"发生过什么"。三个位图各 8 位，bit0~3 对应键 1~4：

| 位图 | 事件 | 产生时机 |
|------|------|----------|
| `ev_down` | 新按下 | 消抖确认 0→1 |
| `ev_long` | 长按 | 按住满 1000ms，每次按住只报一次 |
| `ev_up` | 新释放 | 消抖确认 1→0 |

读取函数 `Key_GetDown/GetLong/GetUp()` 每次**取走一个事件**：返回最低位的键号并把该位清零；没有事件返回 0。

```c
unsigned char k;
while ((k = Key_GetDown()) != 0) { /* 处理 k 号键的按下 */ }
while ((k = Key_GetLong()) != 0) { /* 处理 k 号键的长按 */ }
while ((k = Key_GetUp())   != 0) { /* 处理 k 号键的释放 */ }
```

三个事件相互独立：**短按 = Down + Up；长按 = Down + Long + Up**。只读 Down 就当成短按，会把长按也误判成短按——这是使用本模块最容易犯的错。

未读的事件会保持置位。位图只有一位，所以同一键的同类事件在未读时再次发生仍是 1（**合并，不计数**，也不会溢出）——要精确计数就得及时读，或扩展成队列。

### 1.5 三个 KEY 变体怎么选

| 特征 | KEY·4键（P1.4~P1.7） | KEY·单键（P1.0） | **KEY·4键事件（P3.2~P3.5）** |
|------|----------------------|------------------|------------------------------|
| 语义 | 电平（当前键号） | 单键事件（按下） | **每键 Down/Long/Up** |
| 消抖 | 无（调用者自己做） | 内置，固定 10ms 调用 | **内置，按 elapsed_ms 累积** |
| 长按 | 无 | 无 | **1000ms，只报一次** |
| 调用契约 | 随时调用 | **必须每 10ms** | **每轮主循环 + 传入 elapsed** |
| 状态 | 无 | 2B | **约 27B** |
| 适配 | 多键手柄、方向键 | 单键开关、计数 | **需要长按/释放/多键事件** |

三者共用 `KEY.c/.h` 与 `__KEY_H__`，**同一工程只能选一个**。

---

## 二、源码解析

### 2.1 KEY.h（全文）

```c
#ifndef __KEY_H__
#define __KEY_H__

/* 按键引脚（REGX51.H 的下划线命名），均为低电平=按下 */
#define KEY1 P3_2    /* K1（P3.2/INT0，可同时作计数输入） */
#define KEY2 P3_3    /* K2（P3.3/INT1，可同时作计数输入） */
#define KEY3 P3_4    /* K3 */
#define KEY4 P3_5    /* K4 */

#define KEY_NUM 4    /* 实际键数 1~4：只用前 KEY_NUM 个键 */

/* 事件读取函数（Key_GetDown/GetLong/GetUp）返回的键号 */
#define KEY_K1 1
#define KEY_K2 2
#define KEY_K3 3
#define KEY_K4 4

#define KEY_DEBOUNCE_MS 10     /* 电平需稳定该毫秒数才被确认（消抖） */
#define KEY_LONG_MS     1000   /* 按住超过该毫秒数触发一次长按 */

/* 按键扫描：每轮主循环调用一次。
 * elapsed_ms = 距上次调用经过的毫秒数（直接传 Timer0_TakeTick() 的返回值）。
 * 内部完成消抖、按下/释放沿检测和长按计时。 */
void Key_Scan(unsigned int elapsed_ms);

/* 事件读取：返回键号（KEY_K1~KEY_K4），无事件返回 0；读到的键号对应的事件同时被清除。
 * 三个事件相互独立：短按 = GetDown + GetUp 各一次；
 * 长按 = GetDown + GetLong + GetUp 各一次。
 * 用不到的事件不读也没关系，事件不会堆积出错。 */
unsigned char Key_GetDown(void);   /* 新按下（相当于按键电平下降沿） */
unsigned char Key_GetLong(void);   /* 长按到时（每次按住只报一次） */
unsigned char Key_GetUp(void);     /* 新释放（相当于按键电平上升沿） */

#endif
```

头文件把**引脚、键数、时间常数、调用契约、事件语义**全部写清。两个细节值得注意：

- 引脚用 `#define KEY1 P3_2` 而不是 `sbit`——因为 4 个键要统一在 `ReadAll()` 里按位读，宏更顺手；换引脚只改这 4 行。
- `KEY_NUM` 是编译期裁剪开关：只用 2 个键就改成 2，`ReadAll()` 里的 `#if` 会自动去掉多余引脚。

### 2.2 KEY.c（全文）

```c
#include <REGX51.H>
#include "KEY.h"

/* ---------- 硬件档案 ----------
 * K1~K4 依次接 P3.2~P3.5，另一端接 GND，低电平 = 按下
 * 非阻塞扫描：elapsed_ms 传 Timer0_TakeTick() 的返回值
 * 每个键独立产生 按下/长按/释放 三种事件，事件由读取函数取走
 *-----------------------------------------------------*/

/* 每个键的状态（下标 0~3 对应键 1~4） */
static unsigned char stable[KEY_NUM];      /* 消抖后的稳定电平：1=按下 */
static unsigned int  cand_ms[KEY_NUM];     /* 电平偏离稳定态已持续的时间 */
static unsigned int  hold_ms[KEY_NUM];     /* 按住已持续的时间 */
static unsigned char long_fired[KEY_NUM];  /* 本次按住是否已报过长按 */
static unsigned char ev_down;              /* 待读"按下"事件位图：bit0~3=键1~4 */
static unsigned char ev_long;              /* 待读"长按"事件位图 */
static unsigned char ev_up;                /* 待读"释放"事件位图 */

/* 读全部按键电平：bit n = 键 n+1 当前是否按下 */
static unsigned char ReadAll(void)
{
    unsigned char bits = 0;
    if (KEY1 == 0) bits |= 0x01;
#if KEY_NUM >= 2
    if (KEY2 == 0) bits |= 0x02;
#endif
#if KEY_NUM >= 3
    if (KEY3 == 0) bits |= 0x04;
#endif
#if KEY_NUM >= 4
    if (KEY4 == 0) bits |= 0x08;
#endif
    return bits;
}

/* 取走一个事件：返回最低位的待处理事件对应的键号，并清除该位 */
static unsigned char TakeEvent(unsigned char data *events)
{
    unsigned char i, mask;
    for (i = 0; i < KEY_NUM; i++) {
        mask = (unsigned char)(1 << i);
        if (*events & mask) {
            *events &= (unsigned char)~mask;
            return (unsigned char)(i + 1);
        }
    }
    return 0;
}

/* 按键扫描：消抖 + 边沿检测 + 长按计时，每轮主循环调用一次 */
void Key_Scan(unsigned int elapsed_ms)
{
    unsigned char bits = ReadAll();
    unsigned char i, mask, level;

    for (i = 0; i < KEY_NUM; i++) {
        mask  = (unsigned char)(1 << i);
        level = (bits & mask) ? 1 : 0;

        if (level != stable[i]) {
            /* 电平与稳定态不同：持续 KEY_DEBOUNCE_MS 才确认（消抖） */
            cand_ms[i] += elapsed_ms;
            if (cand_ms[i] >= KEY_DEBOUNCE_MS) {
                cand_ms[i] = 0;
                stable[i]  = level;
                if (level) {              /* 确认按下（电平下降沿） */
                    hold_ms[i]    = 0;
                    long_fired[i] = 0;
                    ev_down      |= mask;
                } else {                  /* 确认释放（电平上升沿） */
                    ev_up |= mask;
                }
            }
        } else {
            cand_ms[i] = 0;
        }

        if (stable[i]) {
            if (hold_ms[i] < KEY_LONG_MS) hold_ms[i] += elapsed_ms;  /* 封顶防溢出 */
            if (hold_ms[i] >= KEY_LONG_MS && !long_fired[i]) {
                long_fired[i] = 1;
                ev_long |= mask;
            }
        } else {
            hold_ms[i] = 0;
        }
    }
}

unsigned char Key_GetDown(void) { return TakeEvent(&ev_down); }
unsigned char Key_GetLong(void) { return TakeEvent(&ev_long); }
unsigned char Key_GetUp(void)   { return TakeEvent(&ev_up);   }
```

核心是"**一个 O(4) 的扫描 + 三个位图**"，没有延时、没有外部调用。七个设计点值得展开。

> 源码注释里的 `Timer0_TakeTick()` 正是 12MHz 1ms 版模块的接口（直接返回毫秒）；若用 12MHz 2ms 版，同名函数返回的是 2ms 节拍数，要 ×2 换毫秒（且先补 `TMOD |= 0x01`）；若用 11.0592MHz 10ms 版，则是 `Timer0_TakeTicks()`，要 ×10 或逐 tick 调用。`KEY.c` 本身不需要改。

**① `elapsed_ms` 参数化：模块不碰定时器。** `KEY.c` 里没有 Timer0 函数的调用，时间由 `Key_Scan()` 的形参传进来。这让模块**零代码依赖**、可单独测试，也让"调用周期"从契约变成参数——主循环快慢变了，消抖和长按的毫秒数仍然对。

**② 时间累积消抖，而不是数调用次数。** `cand_ms` 累加的是"电平偏离稳定态的持续时间"，达到 10ms 才确认。中途电平回到稳定态，`cand_ms` 清零。这比"连续 N 次采样"更抗调用周期变化，也比 `DelayMs(10)` 非阻塞。

**③ 每键四组状态，互不干扰。** `stable` / `cand_ms` / `hold_ms` / `long_fired` 都是按 `KEY_NUM` 展开的数组，4 个键可以同时按下、同时计时，互不覆盖。代价是 RAM：约 27B。

**④ 双边沿 + 长按三种事件。** `stable` 的 0→1 产生 Down，1→0 产生 Up；按住期间 `hold_ms` 到 1000ms 产生 Long（`long_fired` 保证只报一次）。调用者拿到的是完整的事件序列，而不是某一瞬间的电平。

**⑤ 位图 + 读取即清除：事件不丢、不重。** 三个 `unsigned char` 位图，每键一位；`TakeEvent()` 返回最低位键号并清位。多键同时事件时按"低位优先"依次取走，顺序确定。位图只有一位，所以未读的同类事件会合并（不计数、不溢出）——这是空间与语义的取舍。

**⑥ 免初始化：`static` 零初始化 + 上电默认释放。** 没有 `Key_Init()`：C 启动代码把 `static` 清零，`stable` 全 0（释放）、事件位图全 0。上电时如果某个键正被按住，10ms 后会被当成一次按下——这通常是合理的；要"上电忽略按住"，见扩展路线 4.6。

**⑦ 可裁剪键数 + 封顶防溢出。** `KEY_NUM` 1~4 用 `#if` 裁剪，少用键不编译多余引脚；`hold_ms` 累加到 1000 就停（`if (hold_ms[i] < KEY_LONG_MS)`），16 位不会溢出，也不会因为长时间按住而回绕。

---

## 三、移植指南（怎么修改一下就能套用）

### 步骤 1：拷文件 + 提供 elapsed_ms（最关键的一步）

把 `KEY.c/.h` 拖进工程。本模块**不调用任何定时器函数**，但调用者必须在每轮主循环告诉它"过了多少毫秒"。仓库有三个 Timer0 节拍变体；若 Timer1 空闲（没接 ADC0808），还可以用 Timer1·1ms 模块（Timer1·50ms / 50µs 模块都不行：50ms 取走式秒表、8 位 50µs 自由计数，都没有 `Timer1_GetTick()`）。任选其一：

**方案 A（12MHz，原生匹配）：Timer0·1ms 版**

```c
void         Timer0_Init(void);          /* 1ms 节拍启动 */
unsigned int Timer0_TakeTick(void);      /* 取走本轮毫秒数（清零） */
```

```c
/* 返回值就是毫秒，直接传给 Key_Scan —— 与源码注释的原生写法一致 */
Key_Scan(Timer0_TakeTick());
```

标准主循环：

```c
void main(void)
{
    unsigned char k;

    Timer0_Init();                 /* 1ms 节拍，Timer0_Init 内已开 EA */

    while (1)
    {
        Key_Scan(Timer0_TakeTick());   /* 每轮一次，传入经过的 ms */

        while ((k = Key_GetDown()) != 0) { /* 处理按下 */ }
        while ((k = Key_GetLong()) != 0) { /* 处理长按 */ }
        while ((k = Key_GetUp())   != 0) { /* 处理释放 */ }
    }
}
```

若同时使用 [计数模块 Counter](../计数模块_INT0INT1_下降沿计数_999饱和/README.md)：**每轮只调一次 `Timer0_TakeTick()` 存到变量**，再把同一个毫秒增量分别传给 `Key_Scan(elapsed)` 与 `Counter_Scan(elapsed)`（`Timer0_TakeTick()` 取走即清零，调两次第二次就是 0）；`Counter_Init()` 本身不开 EA，但本方案的 `Timer0_Init()` 已开 EA。

**方案 B（11.0592MHz）：Timer0·10ms 版**

```c
void          Timer0_Init(void);          /* 10ms 节拍启动 */
unsigned char Timer0_TakeTicks(void);     /* 返回自上次调用以来新增的 10ms 节拍数 */
```

`Key_Scan()` 要毫秒，10ms 节拍数必须换算：

```c
/* ×10 得毫秒 */
Key_Scan((unsigned int)Timer0_TakeTicks() * 10U);

/* 或每个 tick 调一次 */
unsigned char n = Timer0_TakeTicks();
while (n--) Key_Scan(10);
```

**不要写 `Key_Scan(Timer0_TakeTicks())`** —— 把 1 个 10ms 当成 1ms，消抖 10ms 变 100ms、长按 1000ms 变 10s。

**方案 C（12MHz，2ms 版）：Timer0·2ms 版**

```c
void         Timer0_Init(void);          /* 2ms 节拍启动（先补 TMOD |= 0x01） */
unsigned int Timer0_TakeTick(void);      /* 同名，但返回 2ms 节拍数（清零） */
```

`Key_Scan()` 要毫秒，2ms 节拍数必须 ×2：

```c
/* ×2 得毫秒 */
Key_Scan(Timer0_TakeTick() * 2U);

/* 或每个 tick 调一次 */
unsigned int n = Timer0_TakeTick();
while (n--) Key_Scan(2);
```

**不要写 `Key_Scan(Timer0_TakeTick())`** —— 那会把 2ms 当成 1ms，消抖 10ms 变 5ms、长按 1000ms 变 500ms（1ms 版才是直接传）。另外源码 `Timer0_Init()` 漏了 `TMOD |= 0x01;`，先按 [Timer0·2ms README](../Timer0模块_12MHz_2ms节拍/README.md) 步骤 1 补上。

**方案 D（Timer1 空闲时，例如 Timer0 被 Music/PWM 占用）：Timer1·1ms 模块**

```c
void         Timer1_Init(void);          /* 只开 ET1，EA 由 main 开 */
unsigned int Timer1_GetTick(void);       /* 累计毫秒，不清零 */
```

`Timer1_GetTick()` 是**累计值**，不能直接传，必须取两次调用之间的差值：

```c
static unsigned int last;
unsigned int now;

Timer1_Init();
EA = 1;                      /* ★ 必须 */
last = Timer1_GetTick();
while (1)
{
    now = Timer1_GetTick();
    Key_Scan((unsigned int)(now - last));   /* 传差值 */
    last = now;
    /* ... 取事件 ... */
}
```

**不要写 `Key_Scan(Timer1_GetTick())`** —— 那是开机至今的绝对毫秒，不是 `elapsed_ms` 增量（开机 1 秒后传进去就是 1000ms，消抖/长按会瞬间误触发）。另外 `Timer1_Init()` 不碰 `EA`，main 要自己 `EA = 1`；与 ADC0808 的 Timer1 50µs ISR、UART 波特率互斥（都占 Timer1，见 [Timer1·1ms README](../Timer1模块_12MHz_1ms节拍/README.md)）；别拿同名的 Timer1·50ms / Timer1·50µs 模块——它们都没有 `Timer1_GetTick()`，50ms / 8 位 50µs 粒度也喂不了 `Key_Scan`。

> **Timer0 与 Music/PWM 冲突**：三个节拍变体（10ms/1ms/2ms 三选一；1ms 与 2ms 还同名 `Timer0_TakeTick()`、单位不同）、Music、PWM 同中断向量（PWM 与三个节拍模块都自带同名 `Timer0.c/.h`），只能选一个。用节拍模块时 Music/PWM 当前项目不加入（或把其中一个迁 Timer2）；不用节拍模块时：Timer1 空闲用 Timer1·1ms 按方案 D 取差值；Timer1 归 ADC 时用 Timer1·50µs 模块，或在它的 50µs ISR 里 ÷20 分频出 1ms 再用差值。
>
> 源码注释里的 `Timer0_TakeTick()` 正是 12MHz 1ms 版的接口（直接返回毫秒）；若用 12MHz 2ms 版按方案 C ×2 换算，若用 11.0592MHz 10ms 版则按方案 B 换算。

### 步骤 2：换引脚 / 裁剪键数

引脚在 `KEY.h` 顶部：

```c
#define KEY1 P3_2
#define KEY2 P3_3
#define KEY3 P3_4
#define KEY4 P3_5
#define KEY_NUM 4      /* 只用前 N 个键，1~4 */
```

换引脚只改这 4 行；少用键就把 `KEY_NUM` 改小，`ReadAll()` 里的 `#if` 会自动裁掉多余引脚。

选脚提示：

- 避开 **P3.0/P3.1**（串口下载）；
- **P3.2/P3.3 是 INT0/INT1**、**P3.4/P3.5 是 T0/T1**：当 GPIO 用没问题；与 Counter 同用时 K1/K2 **必须留在 P3.2/P3.3**（INT0/INT1 固定脚，`Counter.c` 的 `Released()` 用 `KEY1`/`KEY2` 读电平，且 `KEY_DEBOUNCE_MS` 必须保留），K3/K4 可任意换脚；纯本模块使用时别同时开对应外部中断/外部计数；
- 换到 **P0** 时必须外接 4.7k~10k 上拉（开漏无内部上拉）；
- 换到 P1 时注意 ADC0808 整口占用（见根 README 冲突表）。

### 步骤 3：改消抖 / 长按时间

```c
#define KEY_DEBOUNCE_MS 10     /* 消抖窗口 */
#define KEY_LONG_MS     1000   /* 长按阈值 */
```

- 消抖 10ms 覆盖大多数机械按键；抖动特别长可加到 15~20ms，但响应变慢；
- 长按 1000ms 是常见"长按"手感；改 800/1500 只动这一个宏；
- 两个值都以**毫秒**为单位，和调用周期无关（周期影响精度，误差上限一个周期）。

### 步骤 4：事件读取的三种姿势

```c
/* 只关心短按（按下 + 释放都到齐） */
unsigned char k;
while ((k = Key_GetDown()) != 0) pendingDown |= (1 << (k - 1));
while ((k = Key_GetUp())   != 0) {
    if (pendingDown & (1 << (k - 1))) { /* 短按 */ }
    pendingDown &= ~(1 << (k - 1));
}

/* 只关心长按 */
while ((k = Key_GetLong()) != 0) { /* 长按动作 */ }

/* 不关心的事件也要读掉吗？不读不会出错，但会合并；要精确序列就及时读 */
```

短按判定必须同时看 Down 和 Up；长按会先有 Down、再有 Long、最后 Up——**不要只读 Down 就执行短按动作**，否则长按会被误触发成短按（除非你的业务就是"按下即响应"）。

### 步骤 5：与另外两个 KEY 版本互斥

三个 KEY 模块目录不同，但**文件名完全相同**：都是 `KEY.c` / `KEY.h`，头文件都用 `__KEY_H__`。同一工程只能加一个；要共存必须先重命名文件与保护宏，并把函数名区分开（例如 `KEY4L_*` / `KEY1E_*` / `KEY4E_*`）。

选型建议：

- 多键手柄、方向键、只要当前键号 → **KEY·4键（P1.4~P1.7）**；
- 单键开关、计数、按下即触发 → **KEY·单键（P1.0）**；
- 需要**长按、释放沿、多键独立事件** → **本模块（P3.2~P3.5）**。

### 步骤 6：换编译器

- 引脚宏 `P3_2` 等在 SDCC 的 `<8051.h>` 里通常写作 `P3_2`（或 `P3_2` 位寻址宏），若名字不同，改成 `P3^2` 的 `__sbit` 写法或对应宏；
- `unsigned int` 在 Keil C51 与 SDCC 中都是 16 位；
- `unsigned char data *events` 的 `data` 是 Keil 的存储器限定符，SDCC 下去掉（或改写 `__data`）；模块没有中断函数、没有 `code` 表、没有 `sbit`，其余可原样编译。

---

## 四、扩展路线（改哪里能得到什么）

### 4.1 双击 / 多击

用 Down 事件的时间间隔判定：

```c
static unsigned int appMs;                 /* 应用层自己累计的毫秒数 */
static unsigned int lastDownMs;
static unsigned char clickCnt;

appMs += elapsed;                          /* 每轮主循环，和 Key_Scan 用同一个 elapsed */

if (Key_GetDown()) {
    if (clickCnt == 0 || (unsigned int)(appMs - lastDownMs) > 400) clickCnt = 1;
    else clickCnt++;
    lastDownMs = appMs;
}
```

需要"窗口结束才结算"的完整写法，参考单键版 README 的双击小节；核心是**两次 Down 的间隔小于阈值**。

### 4.2 组合键（两键同按）

`stable[]` 就是消抖后的电平，直接组合判断：

```c
if (stable[0] && stable[1]) { /* K1+K2 同按 */ }
```

注意：组合键通常要"先判定单键、再判定组合"，否则单键动作会先触发；可以在 Down 事件里延迟一个短窗口再结算。

### 4.3 连发（按住后周期触发）

`hold_ms[]` 已经记录了按住时长，在 `Key_Scan()` 之后加一段：按住超过 1s 后每 100ms 产生一次"连发"事件。或者不改模块，在应用层用 `Key_GetLong()` + 自己的计时器实现。

### 4.4 事件队列（需要计数/不合并时）

当前位图对同类事件会合并。要保留每一次事件（比如快速连按计数），把 `unsigned char` 位图换成小环形队列：

```c
#define EVQ_SIZE 8
static unsigned char evq[EVQ_SIZE];
static unsigned char evqHead, evqTail;
```

入队/出队各几行，RAM 多 8B；`Key_GetDown()` 改成从队列取。适合"按键次数必须精确"的场合。

### 4.5 与 LED / Music 联动：事件驱动

```c
unsigned char k;
while ((k = Key_GetDown()) != 0) {
    Music_Note(k);                 /* 按下：发对应音 */
    LED_SetPattern(k);             /* 同时亮对应图案 */
}
while ((k = Key_GetLong()) != 0) {
    LED_SetPattern(LED_PAT_OFF);   /* 长按：全灭 */
}
```

事件读取即清除，业务层不需要再判断"是否还在按住"；长按和短按也不会打架——只要按 1.4 的语义分别处理 Down/Long/Up。

### 4.6 上电忽略"已按住"的键

模块没有 Init，上电时按住的键会被当成一次按下。要忽略，加一个显式初始化：上电后先等所有键释放（或延时 50ms）再开始扫描；或者在 `Key_Init()` 里把 `stable[]` 预置为当前电平，并清事件位图。

### 4.7 低功耗：扫描与睡眠配合

主循环可以"扫描→睡眠→定时唤醒"：只要保证 `elapsed_ms` 反映真实经过时间，消抖和长按仍然正确。若用外部中断唤醒，注意 P3.2/P3.3 的 INT0/INT1 复用（见 1.1）。

---

## 五、资源占用

| 资源 | 占用情况 |
|------|----------|
| I/O | **P3.2~P3.5** × 4（DIP40 第 12~15 脚），低电平 = 按下；P3 内部上拉，无需外部电阻 |
| 定时器 | **不占用**（但调用者需提供 `elapsed_ms`，原生来自 Timer0 1ms 时基） |
| 中断 | **不占用** |
| RAM | **约 27B**：`stable[4]` 4B + `cand_ms[4]` 8B + `hold_ms[4]` 8B + `long_fired[4]` 4B + 三个事件位图 3B |
| ROM | 约 1KB（4 键扫描 + 事件读取，视编译器优化） |
| CPU | 每次 `Key_Scan()` 对 4 个键各做一次判断，几十条指令；**永不阻塞** |

与仓库其他模块同时使用：本模块占 P3.2~P3.5，**不与 ADC0808 的 P1 数据总线、LED 的 P0/P2、Music 的 P3.7 冲突**——它是三个 KEY 变体里最适合当前仓库全模块组合的一个。真正的冲突只有两处：**与另外两个 KEY 版本的文件名互斥**，以及**毫秒时基与 Music/PWM 抢 Timer0**（可让位，或改用 Timer1 的累计毫秒取差值——Timer1 空闲用 Timer1·1ms 模块，Timer1 归 ADC 时在 Timer1·50µs 模块的 50µs ISR 里 ÷20 分频）。**与 [Counter](../计数模块_INT0INT1_下降沿计数_999饱和/README.md) 同时使用**：Counter 直接包含本模块 `KEY.h`（`KEY1/KEY2/KEY_DEBOUNCE_MS`），K1/K2 同时接 INT0/INT1 作下降沿计数输入——不额外占脚、不占定时器；K3/K4 按下事件可由应用层映射到 `Counter_Clear()`，两模块共用同一 `elapsed_ms`。完整冲突表见仓库根 README「硬件资源速记」。

---

## 六、使用边界（防坑清单）

1. **`elapsed_ms` 必须是"增量"**：返回距上次调用经过的毫秒数，不是绝对时间。传错会让消抖和长按全部失准。
2. **调用周期就是分辨率**：建议 1~5ms，10ms 是上限；周期过大时消抖窗口会偏短，甚至漏掉短于周期的按键动作。
3. **不要只读 Down 就当短按**：长按会先有 Down、再有 Long、最后 Up；短按判定要 Down + Up 配对。
4. **未读事件会合并**：位图每键每类只有一位，未读时同类事件再次发生仍是 1（不计数、不溢出）；要精确次数走 4.4 的队列。
5. **多键同时事件按低位优先**：`Key_GetDown()` 每次取一个，必须循环取到返回 0。
6. **三个 KEY 版本互斥**：同名 `KEY.c/.h` + 同一个 `__KEY_H__`，同一工程只能选一个。
7. **P3.2/P3.3/P3.4/P3.5 有复用**：INT0/INT1/T0/T1；当 GPIO 用没问题，别同时开对应中断/外部计数。**与 Counter 同用时** K1/K2 就是计数输入（`Counter_Init()` 会置 `IT0/IT1/EX0/EX1`，`EA = 1` 后每次按下沿计一次并锁定，同时本模块照常产生 K1/K2 的 Down/Long/Up 事件——应用只取 K3/K4 的 Down 事件清零即可）；此时 `KEY1/KEY2` 必须保持 P3.2/P3.3、`KEY_DEBOUNCE_MS` 不可删（Counter 依赖）。
8. **上电时按住会被当成一次按下**：没有 Init；要忽略见 4.6。
9. **长按只报一次**：`long_fired` 锁存，松开后重新武装；不要指望按住每 100ms 报一次（那是连发，走 4.3）。
10. **Timer0 与 Music 冲突**：Music 静音时 `TR0=0` 停表，不能既放歌又当毫秒时基；同场时让 Music 迁 Timer2，或 1ms 从 Timer1 的 50µs tick ÷20。

> **模块定位**：仓库里第三个 KEY 变体，也是第一个**时间参数化**的模块——不规定调用周期，只要求传入经过的毫秒数；第一个把"按下/长按/释放"三种事件做成位图队列的模块。它用约 27B RAM 换来了完整的事件语义，也第一次让 KEY 变体避开了 ADC 的 P1 总线。三个 KEY 版本没有"谁更好"，只有"谁更适合当前的业务语义"。它的 `KEY.h` 也被计数模块 Counter 直接复用（`KEY1/KEY2/KEY_DEBOUNCE_MS`；K1/K2 兼作 INT0/INT1 下降沿计数输入，共用同一个 `elapsed_ms`）——改这三项宏会同时影响 Counter。
