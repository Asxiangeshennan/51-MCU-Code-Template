# 计数模块_INT0INT1_下降沿计数_999饱和

双路外部中断计数器（服务层 + 自带硬件层）：**K1 → P3.2/INT0、K2 → P3.3/INT1，下降沿触发**；每个通道用外部中断 0 / 2 计数、**BCD 逐位进位、到 999 保持（饱和不回绕）**；`Counter_Scan(elapsed_ms)` 每轮主循环调一次，等引脚**释放稳定 `KEY_DEBOUNCE_MS`** 后复臂——与 ISR 的"计一次立即锁定"配合，**一次按压（无论抖动多久）只计一次，且必须松开后才能再计**。`Counter_Get()` 关中断拷贝两组 BCD 快照，`Counter_Clear()` 清指定组。

> ⚠ **五个必读注意点**：
> 1. **依赖两个外部头文件**：`Counter.c` 包含 `"KEY.h"` 和 `"Seg.h"`。`KEY.h` **必须是 [KEY·4键事件版](../KEY模块_P3.2~P3.5_4键定时消抖事件/README.md) 的那份**（提供 `KEY1 = P3_2`、`KEY2 = P3_3`、`KEY_DEBOUNCE_MS = 10`；另外两个 KEY 变体的 `KEY.h` 没有这些宏）；`Seg.h` **不在本仓库**，需自备并定义 `SEG_DIGITS`（`#define SEG_DIGITS 3` → 3 位、满 999 饱和；`Counter.c` 的 `bcd[2][SEG_DIGITS]` 与 `Inc()` 宽度全由它决定）。
> 2. **`Counter_Init()` 不开 EA**：它只设 `IT0 = IT1 = 1`（下降沿）、`EX0 = EX1 = 1`（允许外部中断 0/1）；**main 必须自己 `EA = 1`**（或由同时使用的 Timer0 节拍模块 `Timer0_Init()` 顺带打开）。忘开 EA，计数永远 0。
> 3. **`Counter_Scan(elapsed_ms)` 必须每轮主循环调用**，且传**毫秒增量**（原生配 `Timer0模块_12MHz_1ms节拍` 的 `Timer0_TakeTick()`；2ms 版要 ×2、10ms 版要 ×10、Timer1·1ms 要取差值）。不调用或单位给错：按下锁定后**永不复臂**（每个键只计 1 次）或释放消抖时间被放大/缩小。
> 4. **P3.2/P3.3 是 INT0/INT1 固定脚**，不能换脚；它与 **KEY·4键事件版共用 K1/K2**（同一组按键既被外部中断计数、也可被 `Key_Scan()` 扫描）。本模块只 `#include "KEY.h"` 取引脚宏与 `KEY_DEBOUNCE_MS`，**不调用任何 KEY 函数**；K3/K4 的清零由应用层把 `Key_GetDown()` 映射到 `Counter_Clear()`。
> 5. **`Counter_Init()` 不配置定时器**；本模块**不占任何定时器 / 定时器中断**，只占 INT0、INT1 两个外部中断。`elapsed_ms` 的时基冲突（Timer0 节拍 vs Music/PWM 等）见下文「移植指南」步骤 4。
>
> 配套文章：[51单片机INT0INT1下降沿计数_999饱和计数模块的设计与实现（CSDN）](https://blog.csdn.net/2503_93333717/article/details/173185151)

## 模块信息

| 项目 | 说明 |
|------|------|
| 对外接口 | `void Counter_Init(void)` —— 两组清零、`armed = 1`、INT0/INT1 下降沿触发、开 EX0/EX1（**不开 EA**）；`void Counter_Clear(unsigned char group)` —— `COUNTER_G1`(1) 清组 1，其它值清组 2；`void Counter_Scan(unsigned int elapsed_ms)` —— 每轮主循环调一次，锁定的通道在释放稳定 `KEY_DEBOUNCE_MS` 后复臂；`void Counter_Get(unsigned char data *out1, unsigned char data *out2)` —— 保存/恢复 EA 原子拷贝两组 BCD 快照（`[0]` = 个位，长度 `SEG_DIGITS`） |
| 占用引脚 | **P3.2 = INT0（K1，计数 1）** + **P3.3 = INT1（K2，计数 2）**（DIP40 第 12、13 脚；K1/K2 另一端接 GND，**低电平按下 → 下降沿**）；引脚来自 `KEY.h` 的 `KEY1` / `KEY2` 宏；若与 KEY·4键事件版同用，K3/K4 在 P3.4/P3.5 仅作清键 |
| 占用片上资源 | **INT0**（外部中断 0，中断号 0 / 向量 0x03）+ **INT1**（外部中断 1，中断号 2 / 向量 0x13）+ EX0/EX1（**EA 由 main 开**）+ **不占定时器** + 约 **12B RAM**（`SEG_DIGITS = 3` 时：`bcd[2][3]` 6B + `armed[2]` 2B + `high_ms[2]` 4B）+ 约 0.2KB ROM |
| 依赖 | `KEY.h`（**必须 KEY·4键事件版**：`KEY1 = P3_2`、`KEY2 = P3_3`、`KEY_DEBOUNCE_MS = 10`）；`Seg.h`（`SEG_DIGITS`，**不在本仓库**，自备 3 位 → 999）；`Counter_Scan()` 需外部毫秒增量（原生配 **Timer0·1ms** 的 `Timer0_TakeTick()`）；与 KEY·4键事件版共用 P3.2~P3.5（K1/K2 兼作计数输入）；与其它模块无引脚 / 定时器冲突 |
| 前置条件 | ① **main 里 `EA = 1`**（`Counter_Init()` 不开 EA）；② 准备好 `KEY.h`（4 键事件版）与 `Seg.h`（`SEG_DIGITS = 3`）；③ **每轮主循环调用 `Counter_Scan(elapsed_ms)`**，`elapsed_ms` 是距上次调用的毫秒增量（同一值若还要喂 `Key_Scan()`，只取一次 `Timer0_TakeTick()` 存变量再分别传）；④ 两组计数 0~999（`SEG_DIGITS = 3`）饱和不回绕；⑤ `Counter_Clear()` 允许 `group = COUNTER_G1` 或 `COUNTER_G2` |
| 时间基准 | **无内部时基**：外部中断下降沿计数；消抖复臂用 `KEY_DEBOUNCE_MS`（KEY·4键事件版 `KEY.h` 里为 10ms，靠 `Counter_Scan` 传入的 `elapsed_ms` 累计"释放为高"的时长） |
| 计数范围 | 每组 `SEG_DIGITS` 位 BCD；`SEG_DIGITS = 3` 时 **000~999，满 999 后继续按仍保持 999**（`Inc()` 进位溢出后全写 9）；两组独立（组 1 = K1/INT0，组 2 = K2/INT1） |

配套模块：[KEY模块_P3.2~P3.5_4键定时消抖事件](../KEY模块_P3.2~P3.5_4键定时消抖事件/README.md)（提供 `KEY.h` 的 `KEY1/KEY2/KEY_DEBOUNCE_MS`；K1/K2 兼作外部中断计数，K3/K4 的"新按下"由应用层映射到 `Counter_Clear()`）；[Timer0模块_12MHz_1ms节拍](../Timer0模块_12MHz_1ms节拍/README.md)（`Counter_Scan()` 的原生毫秒来源 `Timer0_TakeTick()`）；[Timer0模块_12MHz_2ms节拍](../Timer0模块_12MHz_2ms节拍/README.md) / [Timer0模块_11.0592MHz_10ms节拍](../Timer0模块_11.0592MHz_10ms节拍/README.md)（备选时基，需换算成 ms）；[Timer1模块_12MHz_1ms节拍](../Timer1模块_12MHz_1ms节拍/README.md)（Timer1 空闲时可用 `Timer1_GetTick()` 差值供时基）；数码管显示模块（`Seg.h` 的来源，**尚未入库**，`SEG_DIGITS` 与显示函数由它提供）。

---

## 一、接线与计数原理

### 1.1 接线与两组分配

| 计数通道 | 按键 | 引脚 | 触发方式 | BCD 状态 | 显示约定（`Counter.h` 注释） |
|----------|------|------|----------|----------|------------------------------|
| 组 1（`COUNTER_G1 = 1`） | K1 | **P3.2 / INT0**（第 12 脚） | 下降沿 | `bcd[0][SEG_DIGITS]` | 显示在右边 3 只数码管 |
| 组 2（`COUNTER_G2 = 2`） | K2 | **P3.3 / INT1**（第 13 脚） | 下降沿 | `bcd[1][SEG_DIGITS]` | 显示在左边 3 只数码管 |
| 清零键（可选） | K3 / K4 | P3.4 / P3.5（KEY·4键事件版） | 应用层 `Key_GetDown()` → `Counter_Clear()` | — | — |

- K1 / K2 一端接 P3.2 / P3.3，另一端接 GND；P3 有内部上拉，**按下 = 低电平**，松开 = 高电平；按下瞬间产生下降沿触发外部中断；
- K1/K2 与 KEY·4键事件版是**同一组按键**：`KEY.h` 的 `KEY1` / `KEY2` 宏就是 P3.2 / P3.3（`KEY3` / `KEY4` 是 P3.4 / P3.5）。Counter 只用 `KEY1` / `KEY2` 宏读电平做释放确认，不调用 `Key_Scan()` / `Key_GetDown()`；
- K3/K4 的清零不是 Counter 内部完成的：应用层把 KEY 模块产生的"新按下"事件映射到 `Counter_Clear(COUNTER_G1)` / `Counter_Clear(COUNTER_G2)`（见第三节 3.2）。

### 1.2 外部中断 + 定时复臂的消抖

机械按键按下/松开都会抖动（几 ms~十几 ms），如果外部中断直接计数，按一次会加好几下。本模块的做法是**中断与主循环分工**：

```text
上电 Counter_Init(): armed = 1（复臂），两组清零
   │
   ▼
K1 按下 → 第一个下降沿 → INT0 ISR:
   if (armed[0]) { Inc(bcd[0]); armed[0] = 0; }   ← 计 1 次后立即锁定
   │
   ├─ 抖动串里的其余边沿：armed[0] == 0 → 全部忽略
   │
   ▼（主循环每轮 Counter_Scan(elapsed_ms)）
   引脚还是低（仍按住） → high_ms[0] = 0（释放计时清零）
   引脚已变高（松开）   → high_ms[0] += elapsed_ms
   高电平累计 ≥ KEY_DEBOUNCE_MS（10ms） → high_ms[0] = 0; armed[0] = 1（复臂）
   │
   ▼
   下一次按下（且释放稳定 ≥10ms 后）才会计为第 2 次
```

- **中断只管"数"**：短、无延时、无循环；锁定期间（包括抖动的所有下降沿、按住期间的杂波）一律忽略；
- **主循环只管"复臂"**：`Counter_Scan()` 只要发现某通道被锁定（`armed == 0`），就等它变高并**连续累计** `elapsed_ms` 到 `KEY_DEBOUNCE_MS` 才复臂；
- 结果：一次按压只计 1 次；**必须松开稳定 ≥ 10ms** 才能再计；`high_ms` 用 `unsigned int` 累加，主循环来晚了（比如一次传入 30ms）会一次加到 ≥10ms 立即复臂（前提是那时引脚已经是高）。
- 上电时若 K1/K2 正被按住：`Counter_Init()` 已设 `armed = 1`，但没有新的下降沿，不会误计；松开后再按才计。

### 1.3 BCD 逐位进位与 999 饱和

```c
/* bcd[row][0] = 个位，bcd[row][SEG_DIGITS-1] = 最高位 */
static unsigned char data bcd[2][SEG_DIGITS];

static void Inc(unsigned char data *p)
{
    unsigned char i, carry = 1;
    for (i = 0; i < SEG_DIGITS && carry; i++) {
        if (++p[i] == 10) p[i] = 0; else carry = 0;
    }
    if (carry) for (i = 0; i < SEG_DIGITS; i++) p[i] = 9;   /* 全 9 再进位 → 保持全 9 */
}
```

- 每来一个计数脉冲，从个位开始 +1；某位由 9→10 就变 0 并向前进位；否则停止；
- 所有位都是 9 时再加 1：`carry` 仍为 1 → 末尾循环把每位重新写成 9，**结果保持 999（饱和，不回绕成 000）**；
- 饱和值由 `SEG_DIGITS` 决定：3 位 → 999（本模块命名来源）；若把 `Seg.h` 的 `SEG_DIGITS` 改成 2 / 4，则饱和于 99 / 9999，`bcd` 数组也自动按新宽度分配；
- 到 999 后继续按**没有溢出标志 / 没有回绕**，要重新计必须 `Counter_Clear()`。

### 1.4 两组原子快照 `Counter_Get()`

```c
void Counter_Get(unsigned char data *out1, unsigned char data *out2)
{
    unsigned char i;
    bit ea_save = EA;     /* 保存当前中断状态 */
    EA = 0;               /* 原子快照：拷贝期间不允许计数中断改写 */
    for (i = 0; i < SEG_DIGITS; i++) {
        out1[i] = bcd[0][i];
        out2[i] = bcd[1][i];
    }
    EA = ea_save;         /* 恢复原状 */
}
```

- 两组在同一临界区里拷贝，拿到的是**同一时刻**的组 1 + 组 2 快照；不会出现某位刚被 ISR 改了一半的"撕裂"数字；
- 用保存/恢复 EA，不在中途无条件开中断（在 ISR 或其它临界区里调用也安全）；
- `out1` / `out2` 由调用方提供，**长度必须 ≥ `SEG_DIGITS`，`[0]` 是个位**；参数是 C51 的 `data` 指针，缓冲区放 `data` 区（默认 small 模型的普通数组）。

---

## 二、源码解析

### 2.1 Counter.h（全文）

```c
#ifndef __COUNTER_H__
#define __COUNTER_H__

/* 依赖：KEY.h（KEY1/KEY2 计数引脚、KEY_DEBOUNCE_MS）、Seg.h（SEG_DIGITS，3位=999） */

#define COUNTER_G1 1    /* 组1：K1(INT0)计数，显示在右边3只数码管 */
#define COUNTER_G2 2    /* 组2：K2(INT1)计数，显示在左边3只数码管 */

/* 初始化：两组清零，并把 INT0/INT1 配成下降沿触发、开中断 */
void Counter_Init(void);

/* 组清零：group 取 COUNTER_G1 或 COUNTER_G2 */
void Counter_Clear(unsigned char group);

/* 计数通道扫描（定时器消抖的另一半）：每轮主循环调用一次，
 * elapsed_ms 传 Timer0_TakeTick() 的返回值。
 * 与中断服务配合：中断只响应复臂后的第一个下降沿，
 * 本函数确认引脚稳定释放 KEY_DEBOUNCE_MS 后才复臂，
 * 保证一次按压（含抖动）只计一次。 */
void Counter_Scan(unsigned int elapsed_ms);

/* 原子读取两组计数值的快照（内部短暂关中断，防止拷贝过程中
 * 被计数中断改写产生"撕裂"数据）。
 * out1/out2 由调用方提供缓冲区，均为 [0]=个位，长度 SEG_DIGITS。 */
void Counter_Get(unsigned char data *out1, unsigned char data *out2);

#endif
```

头文件把契约写全了：**0 号外部中断、2 号外部中断**、**组 1 = K1/INT0，组 2 = K2/INT1**、**`Counter_Scan(elapsed_ms)` 传 `Timer0_TakeTick()` 的毫秒值**、**`out1/out2` 是长度 `SEG_DIGITS` 的 `data` 数组**。

### 2.2 Counter.c（全文）

```c
#include <REGX51.H>
#include "Counter.h"
#include "KEY.h"        /* KEY1/KEY2 引脚映射、KEY_DEBOUNCE_MS 消抖时长 */
#include "Seg.h"        /* SEG_DIGITS：计数器宽度 = 每组数码管位数 */

/* ---------- 硬件档案 ----------
 * 计数输入：K1 -> P3.2/INT0，K2 -> P3.3/INT1，下降沿触发
 * 清零：由应用层把 K3/K4 的“新按下”映射到 Counter_Clear()
 * 消抖：ISR 计一次后立即锁定；主循环确认引脚释放稳定
 *       KEY_DEBOUNCE_MS 后由 Counter_Scan 复臂
 * 计数：BCD 逐位进位，满 999 饱和；Counter_Get 关中断取原子快照
 * 依赖：KEY.h（KEY1/KEY2、KEY_DEBOUNCE_MS）、Seg.h（SEG_DIGITS）
 *-----------------------------------------------------*/

/* 两组计数的BCD状态：[0][]=组1，[1][]=组2；[*][0]=个位 */
static unsigned char data bcd[2][SEG_DIGITS];

/* 定时器消抖状态：
 * armed   —— 复臂标志：1=允许响应下一个下降沿并计数；计数一次立即清0
 *            进入锁定，锁定期间（含机械抖动串）的所有边沿一律忽略。
 * high_ms —— 引脚已持续为高（释放）的时间，稳定超过 KEY_DEBOUNCE_MS
 *            后由 Counter_Scan 复臂。 */
static volatile unsigned char armed[2];
static unsigned int  high_ms[2];

/* BCD加1：逐位进位，计满999后保持999（饱和，不回绕） */
static void Inc(unsigned char data *p)
{
    unsigned char i, carry = 1;
    for (i = 0; i < SEG_DIGITS && carry; i++) {
        if (++p[i] == 10) p[i] = 0; else carry = 0;
    }
    if (carry) for (i = 0; i < SEG_DIGITS; i++) p[i] = 9;
}

static void ClearRow(unsigned char row)
{
    unsigned char i;
    for (i = 0; i < SEG_DIGITS; i++) {
        bcd[row][i] = 0;
    }
}

void Counter_Init(void)
{
    ClearRow(0);
    ClearRow(1);
    armed[0]  = 1;        /* 上电复臂，允许计数 */
    armed[1]  = 1;
    high_ms[0] = 0;
    high_ms[1] = 0;
    IT0 = 1;              /* INT0：下降沿触发（按下K1产生一个计数脉冲） */
    IT1 = 1;              /* INT1：下降沿触发（按下K2产生一个计数脉冲） */
    EX0 = 1;              /* 允许外部中断0 */
    EX1 = 1;              /* 允许外部中断1 */
}

void Counter_Clear(unsigned char group)
{
    if (group == COUNTER_G1) ClearRow(0);
    else                     ClearRow(1);
}

void Counter_Get(unsigned char data *out1, unsigned char data *out2)
{
    unsigned char i;
    bit ea_save = EA;     /* 保存当前中断状态 */
    EA = 0;               /* 原子快照：拷贝期间不允许计数中断改写 */
    for (i = 0; i < SEG_DIGITS; i++) {
        out1[i] = bcd[0][i];
        out2[i] = bcd[1][i];
    }
    EA = ea_save;         /* 恢复原状（而不是无条件重新开中断） */
}

/* 通道 ch 的引脚是否已释放（高电平） */
static unsigned char Released(unsigned char ch)
{
    if (ch == 0) return (KEY1 != 0);      /* K1 -> P3.2 */
    return (KEY2 != 0);                   /* K2 -> P3.3 */
}

/* 计数通道扫描：每轮主循环调用一次，elapsed_ms 传 Timer0_TakeTick() 的返回值。
 * 与中断配合完成"定时器消抖"：
 *   - ISR 只在复臂状态下响应第一个下降沿（计数并立即锁定）；
 *   - 锁定期间的所有边沿（机械抖动串）都被忽略；
 *   - 本函数检测到引脚稳定为高超过 KEY_DEBOUNCE_MS 后才复臂，
 *     因此一次按压（无论抖动多久）只计一次，且必须松开后才能再次计数。 */
void Counter_Scan(unsigned int elapsed_ms)
{
    unsigned char ch;
    for (ch = 0; ch < 2; ch++) {
        if (armed[ch]) continue;                  /* 已复臂，无需处理 */
        if (!Released(ch)) {
            high_ms[ch] = 0;                      /* 仍按住：释放计时清零 */
            continue;
        }
        high_ms[ch] += elapsed_ms;                /* 已松开：累计稳定时长 */
        if (high_ms[ch] >= KEY_DEBOUNCE_MS) {
            high_ms[ch] = 0;
            armed[ch] = 1;                        /* 复臂，准备下一次计数 */
        }
    }
}

/* INT0 外部中断0（P3.2，K1计数1）：复臂状态下的第一个下降沿组1加1并锁定 */
void Int0_Routine(void) interrupt 0
{
    if (armed[0]) {
        Inc(bcd[0]);
        armed[0] = 0;     /* 锁定：等待 Counter_Scan 确认释放稳定后再复臂 */
    }
}

/* INT1 外部中断1（P3.3，K2计数2）：复臂状态下的第一个下降沿组2加1并锁定 */
void Int1_Routine(void) interrupt 2
{
    if (armed[1]) {
        Inc(bcd[1]);
        armed[1] = 0;
    }
}
```

八个设计点值得展开。

**① 外部中断 0/1 下降沿触发 + `KEY.h` 引脚宏。** `IT0 = 1; IT1 = 1;` 把 INT0/INT1 设为下降沿触发（IT=0 是低电平触发，按住会反复进中断，绝对不行）；下降沿来自"低电平按下"的按钮电路。引脚没写死在 `Counter.c`，而是由 `KEY.h` 的 `KEY1` / `KEY2` 宏给出——`Released()` 用它们读电平，硬件绑定点收敛在 `KEY.h`（同时要求 `KEY_DEBOUNCE_MS`）。

**② `Counter_Scan()` 是消抖的另一半，只负责"复臂"。** 中断在 `armed == 1` 时计一次就立刻 `armed = 0` 锁定；`Counter_Scan()` 对锁定通道检查 `Released()`：仍按住就把 `high_ms` 清零；已松开就累加 `elapsed_ms`，达到 `KEY_DEBOUNCE_MS`（10ms）才 `armed = 1`。**中断不延时、不循环；主循环不做计数**——两边各做一半，配合出"计一次、松开稳定后才允许下一次"的语义。

**③ 消抖时间复用 `KEY_DEBOUNCE_MS`，不另设宏。** 模块没有自己的消抖宏，直接用 KEY·4键事件版 `KEY.h` 的 `KEY_DEBOUNCE_MS`（10ms）——改按键消抖时长只改一处，KEY 与 Counter 同步；如果换了别版 `KEY.h`（没有这个宏）或自定义 `KEY.h`，必须自己定义 `KEY_DEBOUNCE_MS`（单位 ms）。

**④ BCD 存 `data` 区 + 逐位进位 + 999 饱和。** `static unsigned char data bcd[2][SEG_DIGITS]` 直接存每位十进制数字（`[0]` 个位），显示时不用再做二进制转十进制除法；`Inc()` 从个位进位，全 9 再进位时把每位写回 9（饱和）。计数上限 = `SEG_DIGITS` 位全 9（3 位即 999）。

**⑤ 中断极短：只 `Inc()` + 锁定。** `Int0_Routine` / `Int1_Routine` 只判断 `armed`、`Inc()` 一家、`armed = 0`，没有 `delay` 也没有 `while`；整个 ISR 几微秒~十几微秒，不会因按键抖动拖慢主循环或其它中断。

**⑥ `Counter_Get()` 保存/恢复 EA 的原子快照。** 拷贝 `2 × SEG_DIGITS` 字节期间 `EA = 0`，防止计数中断在拷贝组 1 和组 2 之间改写 `bcd`；结束用 `EA = ea_save` 恢复原值而不是硬置 1——在中断或别的临界区里调用也不会误开总中断。

**⑦ `Counter_Init()` 只开 EX0/EX1，不开 EA。** 它初始化 `armed = 1`、`high_ms = 0`、清零两组、设 `IT0/IT1`、`EX0/EX1`，但**没有 `EA = 1`**——总中断开关留给 main（或 Timer0 节拍模块的 Init 顺带打开）。这也是 `Counter_Init()` 可以先于其他外设初始化、不怕中途进中断的原因。

**⑧ `Counter_Clear()` 不清中断、无参数校验。** `if (group == COUNTER_G1) ClearRow(0); else ClearRow(1);`——传 `COUNTER_G1` 清组 1，**任何其它值都清组 2**；清零在主循环执行、没有关 EA，若清零瞬间恰好有计数下降沿，ISR 可能把结果置为 1（该脉冲算清零后第一次）。需要严格原子清零可临时关 EA（见使用边界 8）。

---

## 三、怎么用：初始化、与 KEY 共用、读两组 BCD

### 3.1 最小系统（Timer0·1ms + KEY·4键事件 + Counter）

```c
#include <REGX51.H>
#include "Timer0.h"
#include "KEY.h"
#include "Seg.h"
#include "Counter.h"

void main(void)
{
    unsigned int elapsed;
    unsigned char data d1[SEG_DIGITS], d2[SEG_DIGITS];

    Timer0_Init();          /* 1ms 节拍，Timer0_Init 内部会开 EA（12MHz） */
    Counter_Init();         /* 两组清零、INT0/INT1 下降沿、开 EX0/EX1（不开 EA） */
    /* KEY 4键事件版无需 Init */

    while (1)
    {
        elapsed = Timer0_TakeTick();   /* 取一次毫秒增量，两个模块共用 */
        Key_Scan(elapsed);             /* KEY·4键事件版（K3/K4 清零用，可选） */
        Counter_Scan(elapsed);         /* 计数复臂：释放稳定 10ms 才允许下一次 */

        /* 读两组快照 */
        Counter_Get(d1, d2);
        /* d1[0..SEG_DIGITS-1]、d2[...] 交给显示模块（Seg）显示 */
    }
}
```

- **`elapsed` 只取一次**：`Timer0_TakeTick()` 是取走清零的，若分别调用 `Key_Scan(Timer0_TakeTick())` 和 `Counter_Scan(Timer0_TakeTick())`，第二次会拿到 0——必须先存到变量再分别传入；
- 必须**每轮主循环**都调用 `Counter_Scan(elapsed)`（K1/K2 被锁定后要等它复臂）；
- 若工程没用 Timer0 节拍模块，也可以由别的节拍源提供毫秒增量：Timer1·1ms 用 `(unsigned int)(now - last)`；Timer0·2ms 乘 2、10ms 乘 10；
- 注意 `Timer0_Init()` 会开 EA；如果只调 `Counter_Init()`（不配 Timer0 节拍模块、自己造时基），**main 里必须自己写 `EA = 1;`**。

### 3.2 与 KEY·4键事件版共用：K1/K2 计数，K3/K4 清零

```c
/* 每轮主循环：先取毫秒增量，再分别扫描 */
elapsed = Timer0_TakeTick();
Key_Scan(elapsed);          /* 更新 K1~K4 的消抖/长按/按下释放事件 */
Counter_Scan(elapsed);      /* 计数通道复臂 */

/* 只把 K3/K4 的“新按下”映射到清零；K1/K2 的按键事件忽略即可 */
while ((k = Key_GetDown()) != 0)
{
    if (k == KEY_K3) Counter_Clear(COUNTER_G1);   /* K3 清组 1（右边 3 位） */
    if (k == KEY_K4) Counter_Clear(COUNTER_G2);   /* K4 清组 2（左边 3 位） */
}
```

- K1/K2 同时连到 INT0/INT1 与 KEY·4键事件版的扫描脚：**同一对按键既能被外部中断计数，也能被 `Key_Scan()` 扫到**（`Key_GetDown()` 也会对 K1/K2 产生按下事件——不用就忽略，清键事件只取 K3/K4）；
- 两个模块用同一个 `elapsed_ms` 来源，主循环每轮都调 `Key_Scan` 与 `Counter_Scan`；
- K3/K4 的清零映射（哪只键清哪一组）是**应用层约定**，`Counter.c` 里没有写死——要反过来也可以。

### 3.3 读取与显示（BCD 直接送数码管）

```c
unsigned char data g1[SEG_DIGITS], g2[SEG_DIGITS];

Counter_Get(g1, g2);        /* 原子快照：[0]=个位 */
/* 例：g1 = {5, 2, 0} 表示 025；g2 = {9, 9, 9} 表示 999 */
/* 显示模块（Seg.h 的实现）按位查段码即可；组 1 显示右边 3 位、组 2 左边 3 位 */
```

- `Counter_Get()` 拷贝的是**两组同一时刻**的快照；主循环边读边显示不会读到"半新半旧"；
- 输出是 BCD 数字数组而不是整数：不需要 `/` `%` 转十进制，直接每一位查 7 段码；
- 显示扫描/缓冲区由应用层及数码管模块负责，本模块不碰任何显示端口。

### 3.4 硬件清单

| 部件 | 接法 |
|------|------|
| 主控 | STC89C52 / AT89S52（12MHz 配 Timer0·1ms 时基） |
| 计数键 K1 | P3.2（INT0，第 12 脚）— 按键 — GND |
| 计数键 K2 | P3.3（INT1，第 13 脚）— 按键 — GND |
| 清零键 K3/K4（可选） | P3.4 / P3.5（KEY·4键事件版，第 14、15 脚） |
| 显示 | 6 位数码管（左边 3 位 = 组 2，右边 3 位 = 组 1；显示模块自备） |

---

## 四、移植指南（怎么修改一下就能套用）

### 步骤 1：拷文件 + 准备 `KEY.h` 和 `Seg.h` + 初始化 + main 里 `EA = 1`

把 `Counter.c/.h` 拖进工程，再准备两个头文件（都必须在 Include Paths 里）：

1. **`KEY.h`**：直接用 [KEY·4键事件版的 `KEY.h`](../KEY模块_P3.2~P3.5_4键定时消抖事件/README.md)（含 `KEY1 = P3_2`、`KEY2 = P3_3`、`KEY_DEBOUNCE_MS = 10`）——单独用 Counter 时只需保留这几行宏，也可以自建一个最小 `KEY.h`；
2. **`Seg.h`**：本仓库没有，自备（数码管模块落地后由它提供），至少定义：

```c
#ifndef __SEG_H__
#define __SEG_H__
#define SEG_DIGITS 3        /* 每组位数：3 位 → 999 饱和 */
#endif
```

`main` 开头：

```c
Counter_Init();     /* 两组清零、armed=1、IT0/IT1=1、EX0/EX1=1；不开 EA */
EA = 1;             /* ★ 必须：Counter_Init() 不碰 EA；不写外部中断不进、计数恒 0 */
```

如果同时还调用了会开 EA 的模块（如 `Timer0_Init()`、`UART_Init()`），EA 已被它们打开，重复 `EA = 1;` 无害；但不要依赖别人替你开。

### 步骤 2：换引脚？——INT0/INT1 固定 P3.2/P3.3

- INT0 固定 P3.2、INT1 固定 P3.3，**不能通过 `#define` 换到别的脚**；K1/K2 必须接这两个脚（低电平按下、下降沿）；
- `KEY.h` 的 `KEY1` / `KEY2` 就是这两个脚（且与 KEY·4键事件版一致）；如果你只自建最小 `KEY.h`，也必须把 `KEY1`/`KEY2` 定义成 `P3_2`/`P3_3`，否则中断脚与 `Released()` 读的脚不一致（永远不复臂或误复臂）；
- K3/K4 清零键可以任意选（应用层映射），不一定非要用 P3.4/P3.5。

### 步骤 3：改消抖时长 / 计数宽度

| 想改什么 | 改哪里 | 影响 |
|----------|--------|------|
| 释放复臂消抖时长 | `KEY.h` 的 `KEY_DEBOUNCE_MS`（默认 10ms） | KEY 模块与 Counter 共用，一起变；只影响"释放稳定多久才允许下一次计数"（按住时不管多久都不会重复计） |
| 计数位数 / 饱和值 | `Seg.h` 的 `SEG_DIGITS`（默认 3 → 999） | `bcd[2][SEG_DIGITS]`、`Inc()` 宽度、`Counter_Get` 缓冲区长度全跟着变；N 位饱和值 = 10^N − 1；显示模块也要同步支持 N 位 |
| 清零映射键 | 应用层 `Key_GetDown()` 判断 | 改 K3/K4 与 `COUNTER_G1/G2` 的对应，或加长按清零 |

### 步骤 4：毫秒时基与其它模块共存

`Counter` 自己不占定时器，但 **`Counter_Scan(elapsed_ms)` 需要毫秒增量**，`Key_Scan(elapsed_ms)`（若用 KEY 4键事件版）也要同一个值：

| 时基来源 | 传给 `Counter_Scan()` | 备注 |
|----------|------------------------|------|
| **Timer0·1ms**（原生） | `Timer0_TakeTick()` 直接是 ms | 最省心；`Timer0_Init()` 会开 EA；与 Music/PWM 互斥（Timer0） |
| Timer0·2ms | `Timer0_TakeTick() * 2U` | 12MHz；源码漏 `TMOD \|= 0x01`，先补 |
| Timer0·10ms | `Timer0_TakeTicks() * 10U` | 11.0592MHz；或每 tick 调 `Counter_Scan(10)` |
| Timer1·1ms | `now = Timer1_GetTick(); d = now - last; last = now;` | Timer1 空闲时；`Timer1_Init()` 后 main 要 `EA = 1`；与 ADC/UART 互斥 |
| 合并 50µs ISR（ADC） | 在 50µs ISR 里 ÷20 出 1ms 计数取差值 | 参考 ADC/Timer1·50µs README |

- **Timer0 被 Music 或 PWM 占用、Timer1 被 ADC 或 UART 占用时**，就没有现成毫秒时基了：需要把 Timer1/2 腾出来（UART 波特率迁 Timer2 等）或改用其它带时基的方案；
- 与 KEY·4键事件版共用 P3.2/P3.3 按键与同一个 `elapsed`；与 LED / Music 单音 / UART（若时基不在 Timer1）等无引脚冲突；
- `Counter` 不配置 Timer0/Timer1，不会覆盖其它模块的定时器寄存器。

### 步骤 5：EA、临界区与中断优先级

- `Counter_Init()` 只开 EX0/EX1，**不开 EA**；`EA = 1` 由 main 或带 EA 的模块负责；
- `Counter_Get()` 内部 `bit ea_save = EA; EA = 0; ...; EA = ea_save;`：保存/恢复，安全；
- `Counter_Clear()` **没有** 关中断：清零瞬间若恰有计数脉冲，结果可能为 0 或 1；要严格清零可自己做 `EA=0` 临界区（时间要短）或临时关 EX0/EX1；
- 外部中断 0（INT0）优先级低（`PX0 = 0`，默认）；INT1（`PX1 = 0`）同样；ISR 只有 `Inc()` + `armed = 0`，不用改优先级也够短；
- 不要在其他 ISR 里长时间关 EA（例如 `UART_SendByte()` 不能在 ISR 里调、PWM 的 `EA=0` 写 16 位很短）——否则按键下降沿被延后甚至漏计；仓库模块中 PWM 与 UART 也会短暂关 EA，但都是微秒级临界区。

### 步骤 6：换编译器

- `interrupt 0` / `interrupt 2` 在 SDCC 写作 `__interrupt(0)` / `__interrupt(2)`；
- `unsigned char data *p` 中的 `data` 是 Keil C51 存储区限定符：SDCC 用 `__data` 或按目标内存模型改写函数签名（`Counter_Get` 的参数指针类型需两边一致）；
- `bit ea_save` 在 SDCC 写作 `__bit`；
- `KEY1` / `KEY2` 在 `<REGX51.H>` 里是 `sbit`（`P3_2` / `P3_3`），换 `<8051.h>` 时注意端口位命名（如 `P3_2` 写法差异）；
- `IT0/IT1/EX0/EX1/EA` 与 `KEY_DEBOUNCE_MS`、`SEG_DIGITS` 宏在两个编译器下都通用。

---

## 五、扩展路线（改哪里能得到什么）

### 5.1 清零键改成"长按清零 / 双键清零"

应用层拿 `Key_GetLong()`（KEY·4键事件版）而不是 `Key_GetDown()` 映射 `Counter_Clear()`，避免误触清零；或者在 `Counter_Scan` 外再判两键同时按下。

### 5.2 更多组计数（3 组以上）

当前 `bcd[2][SEG_DIGITS]`、`armed[2]`、`high_ms[2]` 都按 2 组写死（INT0/INT1 只有两个硬件外部中断）；第 3 路可以放 Timer0 计数脚（T0/P3.4）或普通 GPIO 轮询（借用 KEY 模块的事件），但要自己扩状态数组与 ISR/扫描逻辑。

### 5.3 加溢出标志 / 更大范围

`SEG_DIGITS = 3` 时满 999 保持 999；要更大范围改 `Seg.h` 的 `SEG_DIGITS`（4 位→9999，显示模块同步改），或加一个 `overflow` 标志在 `Inc()` 的 `if (carry)` 分支里置位，再由 `Counter_Clear()` 清除。

### 5.4 掉电保存 / 计数不丢

外部中断计数在 `EA=1` 期间不丢脉冲（ISR 几 µs）；掉电保存需另配 EEPROM（I2C/AT24C02，仓库尚未有模块）在清零/上电时读写，注意 EEPROM 写寿命——别每个脉冲都写。

### 5.5 与数码管模块（`Seg.h`）联动

本模块只给 BCD 数组；数码管模块入库后，把 `Counter_Get()` 的两组 `SEG_DIGITS` 位数组传给显示扫描函数即可（组 1 右边 3 位、组 2 左边 3 位）。届时 `Seg.h` 同时提供 `SEG_DIGITS` 与显示接口，Counter 的 `Seg.h` 依赖也就落地了。

### 5.6 高速脉冲计数

外部中断 0/1 在 12MHz 下响应 + ISR 约几 µs，可测数 kHz 级脉冲；更高频率（几十 kHz 以上）请改用硬件计数器（Timer0/Timer1 计数模式，T0/P3.4、T1/P3.5 引脚），不要再加外部中断。

---

## 六、资源占用

| 资源 | 占用情况 |
|------|----------|
| I/O | **P3.2（INT0，K1，第 12 脚）+ P3.3（INT1，K2，第 13 脚）**；可选 K3/K4（P3.4/P3.5）由 KEY 模块扫描 |
| 定时器 | **不占用**（只借外部毫秒增量给 `Counter_Scan`） |
| 中断 | **INT0**（中断号 0 / 向量 0x03）+ **INT1**（中断号 2 / 向量 0x13）+ EX0/EX1；**EA 由 main 开**（`Counter_Init()` 不开 EA） |
| RAM | 约 **12B**（`SEG_DIGITS = 3`：`bcd[2][3]` 6B（`data` 区）+ `armed[2]` 2B（volatile）+ `high_ms[2]` 4B）+ 少量局部 |
| ROM | 约 0.2KB（初始化 + 两个 ISR + `Inc` + `Counter_Scan` + `Counter_Get`） |
| CPU | 中断仅在计数沿触发，ISR 几 µs；`Counter_Scan()` 每轮主循环 2 次通道检查，开销可忽略；主循环禁止长时间阻塞（否则复臂延迟） |
| 计数范围 | 每组 `SEG_DIGITS` 位 BCD；3 位 = 000~999，饱和不回绕；两组独立 |

与其他模块同时使用：本模块**不占定时器**、只占 INT0/INT1 两个外部中断和 P3.2/P3.3 两个脚。与 KEY·4键事件版**共用同一对引脚/按键**（并依赖其 `KEY.h`），K3/K4 用来清零；与 LED、Music 单音、ADC、PWM、UART 等无引脚/定时器冲突（前提是 `elapsed_ms` 有来源）。需要特别注意的是**毫秒时基的归属**（Timer0 vs Music/PWM、Timer1 vs ADC/UART）以及 **`EA = 1`**。

---

## 七、使用边界（防坑清单）

1. **`Counter_Init()` 不开 EA**：它只设 `IT0 = IT1 = 1`、`EX0 = EX1 = 1`；main 必须自己 `EA = 1`（或由 Timer0 节拍模块 `Timer0_Init()` 顺带开），否则外部中断永远不进、两组计数恒为 0。这是本模块最容易踩的坑。
2. **`KEY.h` 必须是 KEY·4键事件版的**：`Counter.c` 要 `KEY1 = P3_2`、`KEY2 = P3_3`、`KEY_DEBOUNCE_MS`；另两个 KEY 变体的 `KEY.h`（电平版只有 `Key()`、单键版只有 `KEY_Init`/`KEY_Scan`）没有这些宏，会编译失败。三个 KEY 变体的 `KEY.h` 同名互斥——工程里放一份 4 键事件版即可，Counter 不与它冲突。
3. **`Seg.h` 不在本仓库**：必须自备并定义 `SEG_DIGITS`（3 → 999）；`SEG_DIGITS` 同时决定 `bcd` 数组大小、`Inc()` 宽度、`Counter_Get()` 的缓冲区长度与饱和值（N 位 → 10^N − 1）。没放 `Seg.h` 在 Include Paths 里会直接编译不过。
4. **`Counter_Scan(elapsed_ms)` 必须每轮主循环调用、传毫秒增量**：不调用 → 按键按下后 `armed = 0` 永远不复臂，每个键只能计 1 次；传的单位不对（2ms tick 当 ms、10ms tick 当 ms）→ 释放消抖从 10ms 变成 20ms / 100ms；若用 `Timer0_TakeTick()` 且同时调 `Key_Scan()`，**先取一次存变量**再分别传，别调两次（第二次为 0）。
5. **主循环别长时间阻塞**：复臂要求"引脚为高持续累计 ≥ `KEY_DEBOUNCE_MS`（10ms）"；`DelayMs()`、`ADC0808_Read()`（约 6.5ms）、`UART_SendByte()` 连续发多字节（约 1ms/字节）、`Music_PlaySong()` 等会推迟复臂；虽然按下/抖动期间 ISR 已锁定不会多计，但松开后等不到复臂时紧接着的第二次按可能不被计。
6. **一次按压只计一次，不需要也不应该加延时**：ISR 计后原子锁定，抖动边沿全被忽略；主循环确认释放稳定才复臂。不要在 `Int0_Routine`/`Int1_Routine` 里加 `DelayMs` 或循环（会让 ISR 变长、丢其它中断）。
7. **P3.2/P3.3 是 INT0/INT1 固定脚**：不能改宏换脚；K1/K2 必须接 P3.2/P3.3（低电平按下→下降沿）。如果自建最小 `KEY.h`，`KEY1` / `KEY2` 必须与中断脚一致（都是 P3.2 / P3.3），否则 `Released()` 读错脚、永远不复臂或乱复臂。
8. **`Counter_Clear(group)` 没有参数校验、也没有关中断**：`COUNTER_G1` 清组 1，**其它任何值都清组 2**；清零瞬间若恰有计数下降沿，结果可能是 0 或 1（该脉冲算清零后第一次）。要严格原子清零可调用前临时 `EA = 0` / 只关 EX0、EX1 后恢复（临界区要短）。
9. **计数饱和在 999（`SEG_DIGITS = 3`），不回绕**：到 999 后再按保持 999，没有溢出标志；要重新计先 `Counter_Clear()`；要更大范围改 `SEG_DIGITS` 或加溢出标志（改 `Inc()`）。
10. **`Counter_Get()` 的参数是 `unsigned char data *`**：`out1` / `out2` 必须是长度 ≥ `SEG_DIGITS` 的 `data` 区数组（`[0]` 个位）；别传 `xdata` 指针或长度不足的缓冲区。它用保存/恢复 EA 的临界区，可安全在主循环/中断里调用，但拷贝期间外部计数会被推迟（只有几 µs）。
11. **K1/K2 的按键事件也会被 KEY·4键事件版产生**：两个模块共用 P3.2/P3.3 与同一 `elapsed`；应用层只把 K3/K4 的 `Key_GetDown()` 拿去清零即可，K1/K2 的 Down/Long/Up 事件忽略；反过来若不想 KEY 模块处理 K1/K2，可把 KEY 模块的 `KEY_NUM` 裁剪——但 Counter 依赖 `KEY1`/`KEY2` 宏仍要保留。
12. **极窄竞争窗口与上电状态**：`Counter_Scan()` 刚判完"释放已稳定"、置 `armed = 1` 之前到来的下降沿会被当作锁定态忽略（几 µs 级窗口，机械按键几乎不可能撞上）；上电时 K1/K2 若正被按住，因无新下降沿不会误计，松开再按才计；`EA = 0` 期间到来的下降沿会挂在 IE0/IE1 标志里（每通道最多挂一个），`EA = 1` 后补进一次，连续多个边沿不会排队。

> **模块定位**：仓库里第一个**计模型**模块，也是第一个依赖"另一个模块的 `KEY.h` 宏 + 尚未入库的 `Seg.h`"的模块——**中断只负责数、主循环只负责复臂**：外部中断 0/1 下降沿在 `armed` 时计一次并立即锁定，`Counter_Scan(elapsed_ms)` 等引脚释放稳定 `KEY_DEBOUNCE_MS` 后才允许下一次；BCD 逐位进位、999 饱和；`Counter_Get()` 保存/恢复 EA 取两组原子快照。它不占定时器、不改 Timer0/Timer1 格局，只把 **P3.2/P3.3（INT0/INT1）与 KEY·4键事件的 K1/K2** 绑定在一起，再把 `EA = 1` 和 `elapsed_ms` 两件事留给调用者——**小模块也有硬契约**。
