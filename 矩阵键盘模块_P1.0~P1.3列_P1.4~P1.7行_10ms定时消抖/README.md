# 矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖

4×4 矩阵键盘扫描模块（服务层 + 自带扫描硬件层）：**列线 COL1~COL4 = P1.0~P1.3（输入，低电平被按键拉低），行线 ROW1~ROW4 = P1.4~P1.7（逐行输出低电平）**，**P1 整口 8 个脚**读出 16 个键；**不调用 DelayMs**，用 **Timer1·1ms 的节拍戳**（`Timer1_GetTick()` 差值法）做 **10ms 非阻塞消抖**；`MatrixKeyState()` 每轮主循环调一次，返回最后一次确认的键号：**`0`=无键，`1~16` 对应左上角起 K0、K1、…、KF（标签 = 键号 − 1）**；多键同按取编号最小者（扫描顺序确定）。

> ⚠ **五个必读注意点**：
> 1. **必须先 `Timer1_Init()` 且 main 里 `EA = 1`**：模块**不自带定时器**，只调用 `Timer1.h` 的 `Timer1_GetTick()` 和 `TIMER_TICK_MS`；`Timer1_Init()` 只开 `ET1/TR1`、**不碰 EA**，`EA = 0` 时 `Timer1_GetTick()` 永远不前进，`MatrixKeyState()` 就永远返回 0（键确认不了）。`MatrixKey.h` 注释只写了"须先调用 Timer1_Init()"——**`EA = 1` 是头文件没写、源码硬要求的**。
> 2. **`Timer1.h` 必须是 Timer1·1ms 版**：`Timer1_GetTick()`（16 位累计节拍，默认 1ms）与 `TIMER_TICK_MS = 1` **只有 [Timer1·1ms 模块](../Timer1模块_12MHz_1ms节拍/README.md) 的 `Timer1.h` 有**；Timer1·50ms 版是 `Timer1_TakeTick()` / `Timer1_Reload()` / `TIMER1_TICK_MS`，Timer1·50µs 版是 `Timer1_GetTicks()` / `Timer1_DelayTicks()` / `Timer1_Take50ms()` / `TIMER1_TICK_US`——拿错 `Timer1.h` 会因 `TIMER_TICK_MS`、`Timer1_GetTick` 未定义而编译失败；**UART 占 Timer1 做波特率时同样不可用**。
> 3. **P1 整口独占，三处硬冲突**：`MatrixKey.c` 直接 `P1 = RowPlan[r]` 写整字节、读整口，**P1.0~P1.7 全占**。与 **ADC0808（P1 整口数据总线）**、**KEY·4键电平（P1.4~P1.7）**、**KEY·单键（P1.0）** 都正面冲突（后三者与 MatrixKey 文件/保护宏不同名，编译不报错，但引脚打架）；与 **KEY·4键事件（P3.2~P3.5）**、**Counter（P3.2/P3.3 + KEY.h）**、**LED（P0/P2）**、**Music / PWM（Timer0 + P3.x）** 无引脚 / 定时器冲突。
> 4. **返回的是"最后一次确认的电平键号"，不是按下事件**：按住不放会持续返回同一键号；松开稳定 10ms 后才返回 0；抖动期间返回**上一个确认值**（不是立即变 0）。"新按下 / 松开 / 长按 / 连发"要在应用层比较前后两次返回值或自己用 `Timer1_GetTick()` 计时；**多键同按只报编号最小者**（行优先、列优先）。
> 5. **键号 1~16 对应 K0~KF（标签 = 键号 − 1）**：1=左上角 K0，4=第 1 行最右 K3，5=第 2 行最左 K4，…，16=右下角 KF——不是 1~16 对应 K1~K16。消抖时长 `DEBOUNCE_MS`（默认 10ms）在 `MatrixKey.c` 内、不在 `.h`；`DEBOUNCE_TICKS = DEBOUNCE_MS / TIMER_TICK_MS` 是整数除法。
>
> 配套文章：[51单片机4x4矩阵键盘_P1整口行列扫描_10ms定时消抖模块的设计与实现（CSDN）](https://blog.csdn.net/2503_93333717/article/details/173230415)

## 模块信息

| 项目 | 说明 |
|------|------|
| 对外接口 | `unsigned char MatrixKeyState(void)` —— 每轮主循环调用一次；非阻塞扫描 4×4 键盘 + 节拍戳消抖；返回最后一次确认的键号：`0`=无键，`1~16` 对应 K0~KF（1=左上角 K0，16=右下角 KF）。**无 `Init()`**，静态状态上电清零 |
| 占用引脚 | **P1 整口 8 个脚（DIP40 第 1~8 脚）**：**P1.0~P1.3 = 列线 COL1~COL4（输入）**、**P1.4~P1.7 = 行线 ROW1~ROW4（逐行输出低）**；P1 有内部上拉，按键无需外接电阻；引脚硬编码在 `RowPlan[4]` / `COL_MASK` / `P1`，**没有宏可改** |
| 占用片上资源 | **不占定时器 / 不占中断**（只读 `Timer1_GetTick()`，Timer1·1ms 的 Timer1/ET1/EA/中断 3 归 Timer1 模块）+ **约 4B 静态 RAM**（`raw_code` 1B + `stable_code` 1B + `stable_since` 2B）+ **4B `code` 行掩码表 `RowPlan[4]`** + 少量局部 + 约 0.3KB ROM；需**每轮主循环调用** |
| 依赖 | `Timer1.h`（**必须 Timer1·1ms 版**：`Timer1_GetTick()` + `TIMER_TICK_MS = 1`；原生配套 [Timer1·1ms 模块](../Timer1模块_12MHz_1ms节拍/README.md) 的 `Timer1.c/.h`）；`<REGX51.H>`；**未走 `Board.h`**，无其它依赖。与 Timer1·50ms / 50µs 版 `Timer1.h` 不兼容（缺符号，编译失败）；与 UART 的 Timer1 波特率互斥；与 ADC0808（P1 整口）、KEY·4键电平（P1.4~P1.7）、KEY·单键（P1.0）引脚冲突 |
| 前置条件 | ① 先调 `Timer1_Init()` 启动 Timer1·1ms 节拍，**main 必须 `EA = 1`**（`Timer1_Init()` 只开 ET1/TR1）；② 每轮主循环调 `MatrixKeyState()`（非阻塞）；③ 无 `Init()`；④ `DEBOUNCE_MS`（默认 10ms）在 `MatrixKey.c` 内；⑤ `Timer1_GetTick()` 是 16 位累计节拍（默认 1ms，65.536s 回绕），差值法跨回绕正确 |
| 消抖语义 | 原始扫描键号 `raw` **连续稳定 `DEBOUNCE_MS`（10ms）**才写入 `stable_code` 对外返回；`raw` 一变化立刻重新计时；判稳期间返回**上一个确认值**；返回的是**电平确认值**（按住持续返回），不是 Down/Up 事件；多键同按取扫描顺序中编号最小者 |
| 键号对照 | `键号 = 行序号(0~3)×4 + 列序号(0~3) + 1`；**1~4 = K0~K3（第 1 行）、5~8 = K4~K7（第 2 行）、9~12 = K8~KB（第 3 行）、13~16 = KC~KF（第 4 行）**；图上标签 = 键号 − 1（十六进制数字 0~F） |

配套模块：[Timer1模块_12MHz_1ms节拍](../Timer1模块_12MHz_1ms节拍/README.md)（**硬依赖**：`Timer1_GetTick()` + `TIMER_TICK_MS` 的唯一来源，`Timer1_Init()` 只开 ET1、main 补 `EA = 1`；与 Delay 共用同一份 Timer1·1ms）；[Delay模块_Timer1节拍驱动_差值毫秒延时](../Delay模块_Timer1节拍驱动_差值毫秒延时/README.md)（同样只消费 `Timer1_GetTick()`，可与本模块共用同一 Timer1·1ms，不额外占资源）；[Timer1模块_12MHz_50ms节拍](../Timer1模块_12MHz_50ms节拍/README.md) / [Timer1模块_12MHz_50us节拍_10kHzADC时钟](../Timer1模块_12MHz_50us节拍_10kHzADC时钟/README.md)（同名 `Timer1.h` 但接口不同，**不能直接替用**）；[KEY模块_P3.2~P3.5_4键定时消抖事件](../KEY模块_P3.2~P3.5_4键定时消抖事件/README.md)（P3 上的另一套按键，可与本模块同场；它要的 `elapsed_ms` 可由本模块已启用的 Timer1·1ms 取差值提供）；[计数模块_INT0INT1_下降沿计数_999饱和](../计数模块_INT0INT1_下降沿计数_999饱和/README.md)（P3.2/P3.3 外部中断计数，可与本模块同场，`Counter_Scan` 可用 Timer1·1ms 差值供毫秒）；显示 / 数码管模块（`Seg.h`，**尚未入库**）。

---

## 一、接线、扫描原理与键号编排

### 1.1 接线与引脚分配

| 键盘线 | 单片机引脚 | DIP40 | 方向 | 作用 |
|--------|------------|-------|------|------|
| COL1 | **P1.0** | 第 1 脚 | 输入（写 1 靠内部上拉） | 第 1 列；该列键按下时被拉低 |
| COL2 | **P1.1** | 第 2 脚 | 输入 | 第 2 列 |
| COL3 | **P1.2** | 第 3 脚 | 输入 | 第 3 列 |
| COL4 | **P1.3** | 第 4 脚 | 输入 | 第 4 列 |
| ROW1 | **P1.4** | 第 5 脚 | 输出（逐行拉低） | 第 1 行（K0~K3） |
| ROW2 | **P1.5** | 第 6 脚 | 输出 | 第 2 行（K4~K7） |
| ROW3 | **P1.6** | 第 7 脚 | 输出 | 第 3 行（K8~KB） |
| ROW4 | **P1.7** | 第 8 脚 | 输出 | 第 4 行（KC~KF） |

- **低电平 = 按下**：行线写 0 拉低，列线写 1 作准双向输入（P1 有内部上拉）；某行有键按下时，该键所在列线被行线拉低，读 P1 低 4 位就能知道哪一列；
- 接线按 `MatrixKey.h` 注释的"图1"约定：**行线 ROW1~ROW4 = P1.4~P1.7，列线 COL1~COL4 = P1.0~P1.3**（仓库里没有附原理图文件，以上表为准）；
- 行线是输出、列线是输入，**不要接反**；如果键盘排线顺序与上表不同，要么按实际画 PCB 连线，要么按第四节步骤 2 改 `RowPlan` / `COL_MASK`；
- P1 自带弱上拉，**行列线都不需要外接上拉电阻**（换到 P0 才必须加 4.7k~10k 排阻）。

### 1.2 键号对照（返回 1~16 ↔ 图上 K0~KF）

`MatrixKey()` 返回 `r * 4 + c + 1`（`r`=行 0~3，`c`=列 0~3）：

| 行 \ 列 | COL1 = P1.0 | COL2 = P1.1 | COL3 = P1.2 | COL4 = P1.3 |
|---------|-------------|-------------|-------------|-------------|
| **ROW1 = P1.4** | 1 = **K0** | 2 = **K1** | 3 = **K2** | 4 = **K3** |
| **ROW2 = P1.5** | 5 = **K4** | 6 = **K5** | 7 = **K6** | 8 = **K7** |
| **ROW3 = P1.6** | 9 = **K8** | 10 = **K9** | 11 = **KA** | 12 = **KB** |
| **ROW4 = P1.7** | 13 = **KC** | 14 = **KD** | 15 = **KE** | 16 = **KF** |

- **返回键号 1~16，不是标签本身**：图上丝印的 K0~KF 是十六进制 0~F，`标签值 = 返回键号 − 1`（1→0=K0，16→15=F=KF）；
- 如果应用只要"第几个键"（1~16），直接用返回值；要显示成 K0~KF / 0~F，用 `key - 1` 再查 `"0123456789ABCDEF"` 之类的表；
- 多键同按：按 `r = 0→3`、`c = 0→3` 顺序找到的第一个键返回——即**编号最小者**；同时按 K0 和 K5 返回 1（K0），K5 先松不会"补报"，要等原始键号变化并稳定 10ms 后才确认新键。

### 1.3 逐行拉低扫描（`RowPlan` 行掩码表）

```text
MatrixKey():
  for r = 0..3:
      P1 = RowPlan[r]         // 第 r 行写 0 拉低，其余行线写 1；列线也写 1（输入态）
      pins = P1               // 读回整口（低 4 位是列线）
      if (pins & 0x0F) == 0x0F: continue   // 本行列线全高 → 本行无键
      for c = 0..3:
          if (pins & (0x01 << c)) == 0: return r*4 + c + 1   // 第 c 列被拉低
  四行都无键 → return 0
```

`RowPlan[4]` = `{0xEF, 0xDF, 0xBF, 0x7F}`：

| r | 写入 P1 | 拉低的行线 | 说明 |
|---|---------|------------|------|
| 0 | `0xEF` = `1110 1111` | P1.4 | 高 4 位里只有 bit4=0；低 4 位全 1（列输入）；高 4 位其余行线全 1 |
| 1 | `0xDF` = `1101 1111` | P1.5 | bit5=0 |
| 2 | `0xBF` = `1011 1111` | P1.6 | bit6=0 |
| 3 | `0x7F` = `0111 1111` | P1.7 | bit7=0 |

- 每次只拉低一行（其余行线写 1 保持高），逐行轮询 4 行；某行读到低 4 位不是 `0x0F`（有列线被拉低）就命中；
- 同行多键时 `c` 从 0 开始，返回最小列号的键；跨行多键时 `r` 从上到下，返回最小行号的键；
- **无键时最坏扫完 4 行**（每行一次整口写 + 一次读，开销很小）；有键时命中即返回（平均更少）；
- 扫描结束 **不恢复 `P1 = 0xFF`**：返回时 P1 停在命中行（无键时停在最后一行 `0x7F`）——P1 被本模块独占，别在 `MatrixKeyState()` 之后把 P1 当别的用途。

### 1.4 非阻塞 10ms 消抖（节拍戳记法）

源码不调用 `DelayMs()`、也不在扫描循环里等待，而是记"原始键号从什么时候开始没变"：

```c
#define DEBOUNCE_MS    10                              /* 判稳时长：10ms */
#define DEBOUNCE_TICKS (DEBOUNCE_MS / TIMER_TICK_MS)   /* 折算成节拍数：10/1 = 10 */

static unsigned char raw_code     = 0;    /* 上轮原始扫描键号 */
static unsigned char stable_code  = 0;    /* 当前对外确认键号 */
static unsigned int  stable_since = 0;    /* 原始键号开始稳定的节拍戳 */

unsigned char MatrixKeyState(void)
{
    unsigned char raw = MatrixKey();
    unsigned int  now = Timer1_GetTick();

    if (raw != raw_code)             /* 键号发生变化 */
    {
        raw_code = raw;
        stable_since = now;          /* 从变化时刻重新计时 */
    }
    else if ((unsigned int)(now - stable_since) >= DEBOUNCE_TICKS)
    {
        stable_code = raw;           /* 稳定已满判稳时长，对外确认 */
    }
    return stable_code;              /* 差值法在节拍回绕时自动正确 */
}
```

```text
例：K0（键号 1）按下 → 抖动 10ms 内 raw 可能 0/1 反复跳：
t=0ms    raw=1（第一次看到） → raw_code=1, stable_since=0；stable_code 仍 0 → 返回 0
t=2ms    raw=0（抖回）       → raw_code=0, stable_since=2；stable_code 仍 0 → 返回 0
t=3ms    raw=1               → raw_code=1, stable_since=3；stable_code 仍 0 → 返回 0
… 之后 raw 一直稳定为 1：
t=13ms   raw=1 == raw_code，now-stable_since = 10 ≥ 10 → stable_code = 1 → 返回 1
按住期间每次调用都返回 1
松开抖动结束 raw 稳定为 0 → 10ms 后 stable_code = 0 → 返回 0
```

- **抖期间对外保持上一个确认值**：如果之前确认的是 K0（1），松手抖动期间仍返回 1，直到 raw 稳定为 0 满 10ms 才变 0；如果从 K0 切到 K1，K0 会多保持最多 10ms 然后直接变 K1；
- **非阻塞**：每次 `MatrixKeyState()` 只做 1~4 次整口写读 + 一次 `Timer1_GetTick()`，不 `while` 等、不 `DelayMs`；主循环任意节奏轮询都不会被卡；
- **差值法**：`(unsigned int)(now - stable_since)` 在 16 位节拍回绕时仍然正确（`stable_since` 与 `now` 都来自同一个 `Timer1_GetTick()` 时间轴）；
- **不是事件**：返回值是"当前确认键号"这一状态，按住会持续返回同一键号；应用层需要边沿（新按下/松开）就自己保存上次返回值比较（见第三节 3.2）。

---

## 二、源码解析

### 2.1 MatrixKey.h（全文）

```c
#ifndef __MATRIXKEY_H__
#define __MATRIXKEY_H__

/* MatrixKey.c 矩阵键盘扫描模块
 * 电路连接（图1）：行线 ROW1~ROW4 = P1.4~P1.7，列线 COL1~COL4 = P1.0~P1.3
 * 键号编排：从左上角起 1~16 依次对应 K0、K1、…、KF
 *          即 键号 = 行序号×4 + 列序号 + 1
 * 多键同按：取先扫描到的键（编号最小者），结果确定
 * 消抖：不调用延时函数，用 Timer1 的 1ms 节拍做 10ms 稳定判定（非阻塞），
 *       抖动期间对外保持上一个确认值，判稳时长由 DEBOUNCE_MS 修改
 * 接口：对外只暴露 MatrixKeyState，底层单次扫描为模块私有（static）
 * 依赖：须先调用 Timer1_Init() 启动节拍，主循环持续轮询本接口 */

unsigned char MatrixKeyState(void);  /* 非阻塞消抖：返回最后一次确认的键号 */

#endif
```

头文件把契约写了大半：**接线、1~16 ↔ K0~KF、多键取编号最小、10ms 非阻塞判稳、只暴露 `MatrixKeyState()`、须先 `Timer1_Init()`**。但有两处要对照 `.c` 才完整：① `Timer1_Init()` 来自 Timer1·1ms 模块、**只开 ET1 不开 EA，main 还必须 `EA = 1`**；② 依赖的是 `Timer1.h` 的 `Timer1_GetTick()` 与 `TIMER_TICK_MS`，**换成 Timer1·50ms / 50µs 版的 `Timer1.h` 缺这两个符号，编译不过**。

### 2.2 MatrixKey.c（全文）

```c
#include "MatrixKey.h"
#include <REGX51.H>
#include "Timer1.h"

/* ---------- 硬件映射（图1，低电平=按下） ----------
 * 行线输出：P1.4~P1.7，由 RowPlan 行掩码表逐行拉低
 * 列线读取：P1.0~P1.3（低半字节），该行有键按下时对应列线被拉低
 * 俯视位置：第1行=K0~K3，第2行=K4~K7，第3行=K8~KB，第4行=KC~KF
 *-----------------------------------------------------*/
#define COL_MASK 0x0F     /* 列线 = P1 低半字节 */

/* 行掩码表：扫描第 r 行时写入 P1 的整字节值
 * （本行行线写0拉低、其余行线和列脚均写1，列脚为准双向输入态；
 *   扩展/更换键盘行数只需改此表，扫描逻辑不变） */
static code unsigned char RowPlan[4] = {
    0xEF,    /* P1.4 低：第1行 K0~K3  */
    0xDF,    /* P1.5 低：第2行 K4~K7  */
    0xBF,    /* P1.6 低：第3行 K8~KB  */
    0x7F     /* P1.7 低：第4行 KC~KF  */
};

static unsigned char MatrixKey(void)
/* 底层扫描：0=无按键，1~16=K0~KF；键号=行序×4+列序+1
 * 多键同按时返回先扫到的（编号最小的）键，结果确定 */
{
    unsigned char r, c, pins;

    for (r = 0; r < 4; r++)
    {
        P1   = RowPlan[r];          /* 拉低第 r 行，其余行保持高 */
        pins = P1;                  /* 读回列位（写后隔一条指令，线已稳定） */
        if ((pins & COL_MASK) == COL_MASK)
            continue;               /* 本行列线全高：无键按下，扫下一行 */
        for (c = 0; c < 4; c++)
        {
            if ((pins & (0x01 << c)) == 0)              /* 本列被按键拉低 */
                return (unsigned char)(r * 4 + c + 1);  /* 命中，返回键号 */
        }
    }
    return 0;                       /* 四行皆无按键 */
}

/* ---------- 非阻塞消抖（节拍戳记法，消抖不用延时函数） ----------
 * 原始扫描键号连续稳定 DEBOUNCE_MS 才对外确认一次；
 * 键号一有变化就立刻重新计时，抖动期对外维持上一个确认值，
 * 因此按/松都不产生误触发，主循环任意节奏轮询都不被阻塞。
 *------------------------------------------------------------------*/
#define DEBOUNCE_MS    10                              /* 判稳时长：10ms */
#define DEBOUNCE_TICKS (DEBOUNCE_MS / TIMER_TICK_MS)   /* 折算成节拍数 */

static unsigned char raw_code     = 0;    /* 上轮原始扫描键号 */
static unsigned char stable_code  = 0;    /* 当前对外确认键号 */
static unsigned int  stable_since = 0;    /* 原始键号开始稳定的节拍戳 */

unsigned char MatrixKeyState(void)
{
    unsigned char raw = MatrixKey();
    unsigned int  now = Timer1_GetTick();

    if (raw != raw_code)             /* 键号发生变化 */
    {
        raw_code = raw;
        stable_since = now;          /* 从变化时刻重新计时 */
    }
    else if ((unsigned int)(now - stable_since) >= DEBOUNCE_TICKS)
    {
        stable_code = raw;           /* 稳定已满判稳时长，对外确认 */
    }
    return stable_code;              /* 差值法在节拍回绕时自动正确 */
}
```

八个设计点值得展开。

**① P1 整口分时复用：行线输出拉低 + 列线写 1 当输入。** 8051 的 P1 是准双向口，写 1 后引脚可被外部拉低；`P1 = RowPlan[r]` 一条指令同时完成"拉低第 r 行、其余行线写 1、列线写 1 作输入"。读取时 `pins = P1` 读的是引脚电平（不是输出锁存），列线被按键拉低就对应位为 0。P1 有内部弱上拉，列线不被拉低时默认读 1，无需外接电阻。

**② `RowPlan[4]` 行掩码表 + `COL_MASK`：扫描逻辑与行码分离。** 四行码 `0xEF/0xDF/0xBF/0x7F` 收在 `code` 表里（4B 占 ROM 不占 RAM）；循环固定 4 行，每行写码、读口、判 `(pins & COL_MASK) == COL_MASK`（低 4 位全高 = 本行无键）。注释说"扩展/更换键盘行数只需改此表"是**方向性提示**：真要加/减行，还要同步改 `RowPlan` 数组长度、`for (r = 0; r < 4; r++)` 的上限，以及键号公式 `r * 4 + c + 1` 里的列数 4（见第四节步骤 2 与第五节 5.3）。

**③ 键号 = `r * 4 + c + 1`：1~16 对应 K0~KF，标签要减 1。** `r`、`c` 都是 0 起算，所以返回 1~16；头文件注释里的"K0、K1、…、KF"是十六进制标号（0~F），**返回 1 对应 K0、返回 16 对应 KF**。代码注释与键号表一致，但应用层如果按"1 号键 = K1"理解就会整体错一位——README 1.2 的 4×4 表可直接对照。

**④ 不调用延时函数：节拍戳 + `Timer1_GetTick()` 差值判稳。** `DEBOUNCE_MS = 10`，`DEBOUNCE_TICKS = DEBOUNCE_MS / TIMER_TICK_MS`（配 Timer1·1ms 时 `10 / 1 = 10` 个节拍）；`raw` 一旦与 `raw_code` 不同，就把 `stable_since` 重置为 `now` 立即重新计时；只有 `raw` 连续不变满 10ms，才把 `raw` 写进 `stable_code`。**消抖不占用 CPU 等 10ms**，主循环每轮调用一下即可。

**⑤ 抖动期保持上一个确认值，而不是清 0。** `stable_code` 只在判稳条件满足时更新，其它时刻原样返回。结果是：按下抖动期间不会误报、松开抖动期间也不会提前回到 0；从 K0 切到 K1 时 K0 最多多保持 10ms 再跳变。代价是应用层看到的"键号变化"时刻比真实动作晚最多 10ms（判稳时长），这是消抖的固有延迟。

**⑥ 纯节拍消费方：不调 `Timer1_Init()`、不碰 ET1/EA/TR1。** `MatrixKey.c` 只 `#include "Timer1.h"` 并调用 `Timer1_GetTick()` 读累计节拍（函数内部保存/恢复 EA 取 16 位快照），不初始化 Timer1、不改中断寄存器；Timer1 的 1ms ISR 完全归 Timer1·1ms 模块。反过来说，**调用者必须先 `Timer1_Init()` 并且 `EA = 1`**，否则节拍不走、`now` 永远不变，`stable_since` 到 `now` 的差值永远为 0，键永远确认不了——`MatrixKey.h` 注释只提前半句（`Timer1_Init()`），**没提 `EA = 1`**，这是最容易踩的坑。

**⑦ 引脚 / 端口硬编码，没走 `Board.h`。** 与 ADC / PWM / Timer1·50µs 把引脚收进 `Board.h` 不同，`MatrixKey.c` 直接在扫描函数里写 `P1`，行码写在 `RowPlan`，列掩码写在 `COL_MASK`，列位判断写死 `0x01 << c`。好处是文件自包含、一眼看完；代价是换端口/换行列方向要改多处（见第四节步骤 2）。另外 `MatrixKey.c` 直接包含 `<REGX51.H>` 与 `Timer1.h`，属于仓库后期"推荐 Board.h"约定的例外。

**⑧ 三个源码细节：扫描后 P1 不复位、写后读无显式 NOP、只支持 4×4 固定布局。** ① `MatrixKey()` 返回时 P1 停在最后写入的行码（命中行或第 4 行 `0x7F`），不恢复 `0xFF`——P1 既然独占就无所谓，但别再拿 P1 做别的；② `P1 = RowPlan[r]; pins = P1;` 之间没有 `_nop_()`，源码注释认为"隔一条指令线已稳定"；短排线通常没问题，长线/高电容若出现按一行读到别列（串扰、鬼键），可在两者之间加 1~2 个 `_nop_()`；③ `static code RowPlan[4]` 与 `r < 4`、`c < 4`、`r * 4 + c + 1` 共同写死了 4×4（P1 8 个脚最多也就 4×4），多键同按只返回最小键号，不返回位图。

---

## 三、怎么用：初始化、轮询、判边沿

### 3.1 最小系统（Timer1·1ms + MatrixKey）

```c
#include <REGX51.H>
#include "Timer1.h"
#include "MatrixKey.h"

void main(void)
{
    unsigned char key, last = 0;

    Timer1_Init();          /* Timer1 1ms 节拍：开 ET1/TR1，只开 ET1，不碰 EA */
    EA = 1;                 /* ★ 必须：EA=0 时 Timer1_GetTick() 不前进，键永远确认不了 */

    while (1)
    {
        key = MatrixKeyState();     /* 每轮调一次：扫描 + 10ms 判稳，非阻塞 */
        if (key != last)            /* 返回值是电平确认值，自己比较出变化沿 */
        {
            last = key;
            if (key != 0)
            {
                /* 新确认的键：key = 1~16，对应图上 K0~KF（标签 = key - 1） */
            }
        }
    }
}
```

- **初始化只有两步**：`Timer1_Init()` + `EA = 1`（`MatrixKey` 没有 `Init()`）；
- **`key != last` 判变化**：返回的是确认后的电平键号，按住期间 `key == last` 不会重复触发；`key == 0` 是松开（稳定 10ms 后）；由于抖动期间保持上一个确认值，按 A 后松手再按 B 时你可能依次看到 `A → 0 → B`，也可能看到 `A → B`，按 `key != 0` 处理新键即可；
- 如果把 `MatrixKeyState()` 放进一个耗时任务之后，只要主循环每轮都能回来看一次，10ms 判稳仍然按真实毫秒数算；但轮询间隔内的短按（按下并松开都在两次调用之间完成）会漏掉。

### 3.2 键号换算：1~16 → K0~KF / 0~F

```c
unsigned char key = MatrixKeyState();     /* 1~16；0=无键 */
if (key != 0)
{
    unsigned char label = key - 1;        /* 0~15，对应 K0~KF */
    /* 需要字符显示：static code char HEX[] = "0123456789ABCDEF"; char ch = HEX[label]; */
}
```

- 图上标 K0~KF，值的范围是 0~15；`key - 1` 直接得到标签值（0→K0，15→KF/0xF）；
- 若应用只需要"第几个键"（1~16），不用减；只要统一约定，别混用两套编号。

### 3.3 和另一套按键 / 计数模块同场（KEY·4键事件 / Counter）

本模块已经被迫使用 Timer1·1ms（`Timer1_GetTick()` 累计节拍），顺手就能给其他需要毫秒增量的模块供时基：

```c
unsigned int now, elapsed, last_tick;
unsigned char  k;

Timer1_Init();
EA = 1;
last_tick = Timer1_GetTick();

while (1)
{
    now     = Timer1_GetTick();
    elapsed = (unsigned int)(now - last_tick);   /* 距上次调用的毫秒增量 */
    last_tick = now;

    Key_Scan(elapsed);          /* KEY·4键事件版（P3.2~P3.5）：可选 */
    Counter_Scan(elapsed);      /* Counter（P3.2/P3.3）：可选；Counter_Init() 不开 EA，这里已由 main 开 */
    k = MatrixKeyState();       /* P1 整口 4×4 矩阵键盘 */
    /* ... */
}
```

- 两套按键 **互不冲突**：MatrixKey 占 P1 整口，KEY·4键事件占 P3.2~P3.5；文件也不同名（`MatrixKey.c/.h` vs `KEY.c/.h`，保护宏 `__MATRIXKEY_H__` vs `__KEY_H__`），可以同工程；
- 同理 Counter（P3.2/P3.3 + INT0/INT1 + `KEY.h`/`Seg.h`）也可与 MatrixKey 同场：Timer1 给 MatrixKey 做 10ms 判稳，也给 `Key_Scan` / `Counter_Scan` 供毫秒增量；Timer0 仍空闲；
- `elapsed` 一次算好给所有消费者用；`MatrixKeyState()` 自己内部读 `Timer1_GetTick()`，不消耗增量；
- 不能同场的是 **KEY·4键电平（P1.4~P1.7）**、**KEY·单键（P1.0）**、**ADC0808（P1 整口）**——它们和 MatrixKey 抢 P1。

### 3.4 硬件清单

| 部件 | 接法 |
|------|------|
| 主控 | STC89C52 / AT89S52（12MHz，配 Timer1·1ms 模块） |
| 4×4 矩阵键盘 | 8 根线：COL1~COL4 → P1.0~P1.3；ROW1~ROW4 → P1.4~P1.7；无需外接上拉 |
| Timer1 节拍 | 不加外部器件（Timer1·1ms 模块，定时器片内） |

---

## 四、移植指南（怎么修改一下就能套用）

### 步骤 1：拷文件 + 放 Timer1·1ms 模块 + main 初始化

把 `MatrixKey.c/.h` 拖进工程，同时把 **[Timer1模块_12MHz_1ms节拍](../Timer1模块_12MHz_1ms节拍/README.md) 的 `Timer1.c/.h`** 加入（**不要放 Timer1·50ms / Timer1·50µs 的 `Timer1.c/.h`**，同名文件只能留一份，且它们的 `Timer1.h` 没有 `TIMER_TICK_MS` / `Timer1_GetTick()`，编译直接报错）；`main` 开头：

```c
Timer1_Init();      /* 1ms 节拍：开 ET1/TR1；不碰 EA */
EA = 1;             /* ★ 必须：Timer1·1ms 的 Init 不开总中断 */
/* 然后每轮主循环调 MatrixKeyState()；没有 MatrixKey_Init() */
```

若工程里还有 UART / ADC0808 等也占 Timer1 的模块：**两者不能同时编译**（见步骤 4）；UART 要留就必须把波特率发生器改到 Timer2（[UART README](../UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发/README.md) 步骤 4），或者不用 MatrixKey。

### 步骤 2：换引脚 / 换行列方向 / 换端口

本模块没有 `#define MATRIX_PORT P1` 这样的集中宏，换线要改 `MatrixKey.c` 里多处：

| 想改什么 | 改哪里 | 说明 |
|----------|--------|------|
| P1 上行列高低半字节互换（行线改 P1.0~P1.3、列线改 P1.4~P1.7） | `RowPlan[4]`、`COL_MASK`、列位判断 `0x01 << c` | 行码改 `{0xFE, 0xFD, 0xFB, 0xF7}`（P1.0~P1.3 逐行拉低，列 P1.4~P1.7 写 1）；`COL_MASK` 改 `0xF0`（`(pins & COL_MASK) == COL_MASK` 判空一行不用改，自动跟着走）；列位判断改 `(pins & (0x10 << c)) == 0` |
| 换到 P2 口 | `MatrixKey.c` 中全部 `P1`（`P1 = RowPlan[r]; pins = P1;` 两处）改 `P2`；`RowPlan` 的行位掩码按 P2 对应脚重算 | P2 有内部上拉；但 P2 整口被 LED·16灯占用、P2.4~P2.7 被 ADC 控制脚占用，换前先让位 |
| 换到 P3 口 | 同上改 `P3` | P3 的 P3.0/P3.1 是下载/UART、P3.2~P3.5 是 4 键事件/Counter、P3.7 是 Music——只剩 8 个脚全被占满，实际不可行（除非工程里不用这些模块） |
| 换到 P0 口 | 同上改 `P0`，且**必须外接 4.7k~10k 上拉排阻**（P0 开漏无内部上拉） | 8 根线都要上拉，否则列线读不到高电平、行线也拉不高 |

> 换端口时别忘了 `RowPlan` 的掩码是按"行线所在位 + 列线写 1"算的：若行线在 bit4~bit7，行码 `0xEF/0xDF/0xBF/0x7F` 可直接用；若行线在别的位段，按 `~(1 << 行位)` 重算 4 个字节（列线所在位必须写 1）。
>
> 还需要同步改：`MatrixKey.c` 顶部注释里的"P1.4~P1.7 / P1.0~P1.3"、`MatrixKey.h` 的接线注释、以及本 README 的 1.1 表——否则下一个看代码的人会按旧脚接线。

### 步骤 3：改消抖时长 / 节拍周期

| 想改什么 | 改哪里 | 影响 |
|----------|--------|------|
| 判稳时长（默认 10ms） | `MatrixKey.c` 的 `#define DEBOUNCE_MS 10`（不在 `.h`） | `DEBOUNCE_TICKS = DEBOUNCE_MS / TIMER_TICK_MS`，配 Timer1·1ms 时 1ms→1 tick；改 20 就 20 ticks；**不要设 0**（0 会立即确认、失去消抖） |
| Timer1 节拍周期（默认 1ms） | `Timer1.h`（Timer1·1ms 版）的 `TIMER_TICK_MS` | 同时影响 Timer1 重装值、Delay 的毫秒换算、`Key_Scan` 的 `elapsed_ms` 换算；MatrixKey 的 `DEBOUNCE_TICKS` 会自动按 `DEBOUNCE_MS / TIMER_TICK_MS` 折算，但整数除法会向下取整（如 10ms / 4ms tick = 2 tick = 8ms），要选能整除的值 |
| 换 12MHz → 11.0592MHz | `Timer1.c` 的 `FOSC` 宏（见 Timer1·1ms README 步骤 2） | 节拍周期仍是 1ms，MatrixKey.c 不用改 |
| 按键布局 / 键值重映射 | 应用层做 `code` 映射表（键号 1~16 → 自己定义的键值） | 不改扫描；适合计算器/密码盘布局 |

> 注意：若换用 11.0592MHz，Timer1·1ms 模块按 `TIMER_TICK_MS` 自动重算重装值（约 `0xFC67`，0.9994ms/tick），MatrixKey 不需要改代码。

### 步骤 4：资源冲突与让位

**（A）Timer1 只有一个主人**

| 模块 | 关系 | 说明 |
|------|------|------|
| **Timer1·1ms** | ✅ 必须 | 唯一同时提供 `Timer1_GetTick()` 与 `TIMER_TICK_MS` 的 `Timer1.h`；MatrixKey 的硬依赖 |
| **Delay** | ✅ 可同场 | 同样只消费 `Timer1_GetTick()`，共用同一份 Timer1·1ms（`EA = 1` 已由 main 开） |
| **Timer1·50ms** | ❌ | 同名 `Timer1.c/.h` / `Timer1_Init()` / 同中断 3；其 `Timer1.h` 是 `Timer1_TakeTick()` / `Timer1_Reload()` / `TIMER1_TICK_MS`，**没有 `Timer1_GetTick()` 和 `TIMER_TICK_MS`** → MatrixKey.c 编译失败 |
| **Timer1·50µs** | ❌ | 同上；其 `Timer1.h` 是 `Timer1_GetTicks()`（复数，8 位 50µs）/ `Timer1_DelayTicks()` / `Timer1_Take50ms()` / `TIMER1_TICK_US`，也缺 `TIMER_TICK_MS` 与 `Timer1_GetTick()`；且 ADC0808 与 MatrixKey 还抢 P1（见 B） |
| **UART（Timer1 波特率）** | ❌ | UART 独占 Timer1 外设（`TMOD/TH1/TL1/TR1`），Timer1·1ms 模块无法同场 → 本模块没节拍可用；要 UART 必须把波特率发生改到 Timer2 或放弃本模块 |
| ADC0808 合并 50µs ISR 路线 | ⚠ 也不解决 P1 | 若按 ADC README 步骤 1 在 50µs ISR 里补 ÷20 的 `Timer1_GetTick()`，还要在合并版 `Timer1.h` 补 `TIMER_TICK_MS 1` 才满足 MatrixKey 的接口契约，但 **ADC 与 MatrixKey 仍抢 P1 整口**，必须先让 P1 |

**（B）P1 整口独占**

| 模块 | 占用 | 冲突 | 让位方案 |
|------|------|------|----------|
| **ADC0808** | P1.0~P1.7 数据总线（+P2.4~P2.7 控制） | ❌ 硬冲突（P1 整口） | 二选一；或把 ADC 数据口改到 P0（需 4.7k~10k 上拉排阻，见 ADC README 步骤 2），或把矩阵键盘改到 P2/P0（见步骤 2） |
| **KEY·4键电平** | P1.4~P1.7 | ❌ 硬冲突（正好是 ROW1~ROW4） | 二选一；矩阵键盘换端口（改 `P1`/`RowPlan`/注释）或改用 KEY·4键事件版（P3.2~P3.5） |
| **KEY·单键** | P1.0 | ❌ 硬冲突（正好是 COL1） | 二选一；单键 KEY 换脚（单键 README 步骤 2 改 `sbit`），或矩阵键盘换端口 |
| **KEY·4键事件** | P3.2~P3.5 | ✅ 无冲突 | 可同场；共享 Timer1·1ms 时基：`Timer1_GetTick()` 差值给 `Key_Scan(elapsed_ms)` |
| **Counter** | P3.2/P3.3（INT0/INT1）+ `KEY.h`/`Seg.h` | ✅ 无引脚冲突 | 可同场；`Counter_Scan(elapsed_ms)` 用 Timer1·1ms 差值；`Counter_Init()` 不开 EA，main 必须 `EA = 1` |
| **LED·16灯 / LED·2灯** | P0、P2 / P0.0、P0.3 | ✅ 无冲突 | 可同场（P1 不被 LED 用） |
| **Music / PWM** | Timer0 + P3.7 / P3.0 | ✅ 无冲突 | Timer1 与 Timer0 独立；Music/PWM 占 Timer0，不影响 Timer1·1ms |
| **Timer0 节拍模块（1ms/2ms/10ms）** | Timer0 | ✅ 硬件不冲突 | 可与 Timer1·1ms 同场；⚠ 但 `Timer1.h` 与 `Timer0.h` **都定义 `TIMER_TICK_MS`**（1ms 版都为 1，2ms 版为 2、10ms 版为 10）：同一 `.c` 同时 `#include "Timer0.h"` 与 `"Timer1.h"` 会宏重定义（值不同时告警/顺序覆盖）；`MatrixKey.c` 只包含 `Timer1.h` 自身没问题，`main.c` 同时用两套节拍模块时注意别把 `TIMER_TICK_MS` 当作其中一个的周期用 |
| **PWM** | Timer0 + P3.0 | ✅ 无冲突 | MatrixKey 不碰 P3.0；只要 Timer1 不被 UART 占，MatrixKey 与 PWM 可同场（PWM 占 Timer0 + P3.0） |

**（C）`Timer1_GetTick()` 的 16 位回绕**：默认 1ms 节拍、65536ms（65.5s）回绕；`MatrixKeyState()` 用 `(unsigned int)(now - stable_since)` 无符号差值，回绕仍正确；只要两次调用间隔远小于 65.5s 就没事（主循环正常跑不可能超）。前提仍是 **Timer1 节拍在跑（`EA = 1`）**。

### 步骤 5：EA、临界区与调用约定

- `Timer1_Init()` 只开 ET1/TR1，**不开 EA**：main 必须 `EA = 1`；`Timer1_GetTick()` 内部保存/恢复 EA 读 16 位快照，不会永久关中断；
- `MatrixKeyState()` **只在主循环调用**：不要放在 ISR 里（扫描 4 行 + 读节拍虽短，但中断里改 P1 可能打断主循环正在进行的 P1 访问；本模块独占 P1 时影响小，但仍不建议）；不要和 `DelayMs()` 长阻塞/`UART_SendByte()` 连发/`ADC0808_Read()` 长等待混在按键响应关键路径上——轮询间隔太长会漏短按；
- 本模块**不关中断、不改 P1 中断配置**；`stable_code` / `raw_code` / `stable_since` 是普通 `static`（未加 `volatile`），只由 `MatrixKeyState()` 访问，不要在中断里直接读/改这三个变量；
- 上电时按住的键：第一次调用看到 `raw != 0`，`stable_since` 从此刻计时，10ms 后同样确认并持续返回该键号——如果不想把上电已按住的键当成新按，应用开机先丢弃前 10ms 的返回值或等一次 `key == 0` 再启用按键逻辑；
- 主循环每轮调一次 `MatrixKeyState()` 即可，不需要定时器中断里调用；没有 `Timer1_GetTick()` 的时间基准（例如 Timer1 被 UART 占、且没换 Timer2）时本模块不可用。

### 步骤 6：换编译器

- `static code unsigned char RowPlan[4]` 里的 `code` 是 Keil C51 存储区限定符：SDCC 写 `__code`（或 `const __code`）；不改也能把表放进普通 RAM/ROM，只是多占 4B RAM；
- `MatrixKey.c` 无 `interrupt` 函数、无 `sbit`；`<REGX51.H>` 换成 `<8051.h>` 时 `P1` 名称两边一致；`Timer1.h` 的 `TIMER_TICK_MS` / `Timer1_GetTick()` 与编译器无关；
- 若为扫描稳定性加 `_nop_()`：Keil `<intrins.h>`，SDCC `<intrins.h>` 里也有 `__nop()` / `NOP()`，按工具链选择；仓库源码当前没用到。

---

## 五、扩展路线（改哪里能得到什么）

### 5.1 按键事件化（按下 / 松开 / 长按 / 连发）

当前 `MatrixKeyState()` 返回的是**确认后的电平键号**，按住持续返回。加一层事件就能拿到"新按下 / 松开"：

```c
static unsigned char last_key = 0;
unsigned char key = MatrixKeyState();
if (key != last_key) {
    if (key != 0) {
        /* 新按下：key = 1~16 */
    } else {
        /* 松开：last_key 是刚松开的那一个 */
    }
    last_key = key;
}
```

长按/连发用 `Timer1_GetTick()` 记录按下时刻（`down_tick = Timer1_GetTick()`），在 `key == last_key && key != 0` 时用差值判 500ms/1000ms；不需要额外定时器。

### 5.2 多键同按 / 组合键：从"返回 1 个键号"改为"返回 16 位位图"

当前 `MatrixKey()` 命中第一个键就 `return`，`stable_code` 也只有一个字节。要真正的多键/组合键，把底层扫描改成收集位图：

```c
/* 位图版底层扫描：bit = r*4 + c（0~15），返回 16 位键位图 */
static unsigned int MatrixKeyMap(void)
{
    unsigned int map = 0;
    unsigned char r, c, pins;
    for (r = 0; r < 4; r++) {
        P1 = RowPlan[r];
        pins = P1;
        for (c = 0; c < 4; c++)
            if ((pins & (0x01 << c)) == 0)
                map |= (unsigned int)1 << (r * 4 + c);
    }
    return map;
}
```

再用 `raw_map` / `stable_map`（2B + 2B）替换 `raw_code` / `stable_code` 做同样的 10ms 判稳；应用层用移位/`&` 判断组合键，或者从位图取最小键号兼容旧语义。注意 16 位运算比 8 位多花几十字节 ROM，但 8 个脚读出全部 16 键是对矩阵键盘最自然的使用方式。

### 5.3 换键盘尺寸 / 引脚（4×3、4×4 以外）

- **改尺寸**：行数 `R`、列数 `C` 改变时，要同步改 `RowPlan` 数组（长度 `R`、每字节按行位算且列位写 1）、扫描循环上限 `r < R`、键号公式 `r * C + c + 1`、返回范围（`1..R*C`）、`COL_MASK`（列线位段）、列位判断 `0x01 << c`；`MatrixKey.h` 的"1~16 / K0~KF"注释、README 表也要改；
- **加行列数**：一个 8 位口最多 4×4=16 键；超过要换更大端口、外扩移位寄存器/74HC138 行列驱动，或直接用 I2C 矩阵键盘芯片（如 PCF8574，需要先有 I2C 模块，本仓库尚无）；
- **纯改布局不改尺寸**（比如把计算器布局映射到 1~16）：不要动 `RowPlan`，在应用层加 `code unsigned char KeyMap[16]` 做键号重映射。

### 5.4 与显示 / 串口联动

- **显示**：仓库目前没有显示模块（`Seg.h` 由外部数码管模块提供，Counter 也依赖它）；矩阵键号 1~16 可直接转为 K0~KF 或 0~F 送显示缓存（见 3.2）；
- **串口上报**：需先解决 Timer1 冲突——本模块已经占 Timer1·1ms，UART 波特率发生器若也放 Timer1 会互相覆盖；要同时用，只能把 UART 波特率迁到 Timer2（见 UART README 步骤 4），Timer0 可留给节拍/Music/PWM；
- **数码管动态扫描**：如后续新增 Nixie 模块占 Timer0 扫描，本模块（Timer1·1ms）与 Timer0 扫描可并行，不抢定时器；但显示若用 P1 则与矩阵键盘冲突，需换口。

### 5.5 低功耗 / 非持续轮询

矩阵键盘没有外部中断脚（P1 无 INTx），只能轮询；主循环可以"扫描→睡眠→定时醒来再扫描"，但醒来间隔要小于最短按键持续时间（否则漏按），且 Timer1 若也停止，`Timer1_GetTick()` 不前进，10ms 判稳需要补足时间或保证定时器在睡眠中仍走（8051 空闲模式定时器继续走、掉电模式不走）。按键按下期间 `stable_code` 保持上一个确认值，醒来第一次读可能还没确认，需再过 10ms 才会确认——这是节拍戳法在低功耗下的固有延迟。

---

## 六、资源占用

| 资源 | 占用情况 |
|------|----------|
| I/O | **P1 整口 8 个脚**：P1.0~P1.3 列线（输入，COL1~COL4）+ P1.4~P1.7 行线（逐行输出低，ROW1~ROW4）；P1 内部上拉，无需外部电阻 |
| 定时器 | **自身不占**；**依赖 Timer1·1ms**（Timer1 方式 1，中断号 3 / 向量 0x1B，ET1/EA）提供 `Timer1_GetTick()` 与 `TIMER_TICK_MS` |
| 中断 | **自身不占**；Timer1·1ms 的 Timer1 中断属于 Timer1 模块；`EA = 1` 由 main 开 |
| RAM | 约 **4B 静态**（`raw_code` 1B + `stable_code` 1B + `stable_since` 2B）+ 少量局部（`raw` / `now` 等可由编译器复用寄存器） |
| ROM | 约 0.3KB（行掩码表 4B `code` + 扫描 + 消抖） |
| CPU | 每次 `MatrixKeyState()` 最多 4 次整口写 + 4 次读（无键时最坏 4 行；命中则提前返回）+ 一次 `Timer1_GetTick()`，纯轮询不阻塞；轮询频率决定响应分辨率 |
| 键数 / 消抖 | 4×4 = 16 键；判稳 `DEBOUNCE_MS = 10ms`（按 `TIMER_TICK_MS` 折算成 tick）；多键同按取编号最小者 |

与其他模块同时使用：本模块占 **P1 整口**、依赖 **Timer1·1ms**（不新增定时器/中断）。与 **ADC0808（P1）、KEY·4键电平（P1.4~P1.7）、KEY·单键（P1.0）** 引脚冲突；与 **Timer1·50ms / Timer1·50µs 模块、UART 波特率、ADC0808 原生 50µs 层** 互斥（Timer1 / 头文件接口）；与 **KEY·4键事件、Counter、LED、Music、PWM、Delay、Timer0 节拍** 可同场（Delay 与 Key/Counter 共享同一个 Timer1·1ms 节拍）。

---

## 七、使用边界（防坑清单）

1. **`Timer1_Init()` 后 main 必须 `EA = 1`**：`MatrixKey.h` 注释只说"须先调用 Timer1_Init()"，但 Timer1·1ms 的 `Timer1_Init()` 只开 `ET1/TR1`、不开总中断；`EA = 0` 时 `Timer1_GetTick()` 永远不变，`now - stable_since` 永远 0，`MatrixKeyState()` 永远返回 0，看起来就像"键盘没接好"。
2. **`Timer1.h` 必须是 Timer1·1ms 版**：`TIMER_TICK_MS` 与 `Timer1_GetTick()` 只有 1ms 版 `Timer1.h` 提供；Timer1·50ms 的 `Timer1.h` 只有 `TIMER1_TICK_MS` / `Timer1_TakeTick()` / `Timer1_Reload()`，Timer1·50µs 的只有 `TIMER1_TICK_US` / `Timer1_GetTicks()` / `Timer1_DelayTicks()` / `Timer1_Take50ms()`——拿错头文件编译报 `TIMER_TICK_MS`、`Timer1_GetTick` 未定义。三个 `Timer1.h` 同名，同一工程只能放 1ms 版（若同时要 50µs/50ms 功能只能用合并 ISR，并自己补 `TIMER_TICK_MS` 和 `Timer1_GetTick()`，还要解决 P1 冲突）。
3. **P1 整口独占，与三个模块硬冲突**：`MatrixKey.c` 的 `P1 = RowPlan[r]` 会改写整个 P1 口；与 **ADC0808（P1.0~P1.7 数据总线）**、**KEY·4键电平（P1.4~P1.7）**、**KEY·单键（P1.0）** 不能同工程。这几种模块与 MatrixKey 的文件名/保护宏不同（`MatrixKey.c/.h` / `__MATRIXKEY_H__` vs `KEY.c/.h` / `__KEY_H__`），**编译和链接都不会报错，只会在硬件上打架**——必须自己让位（换端口或二选一）。
4. **返回的是"确认电平值"，不是事件**：按住持续返回同一键号，松开稳定 10ms 后返回 0；按 A 松手再按 B 可能依次看到 `A → 0 → B` 或直接 `A → B`（取决于 10ms 内中间是否扫到 0）；应用层要新按下/松开边沿就保存上次返回值比较（3.1），要长按/连发自己用 `Timer1_GetTick()` 计时。若直接把 `MatrixKeyState()` 每轮结果丢进"每轮触发一次"的逻辑，按住期间会重复触发。
5. **键号 1~16 对应 K0~KF，标签 = 键号 − 1**：1=左上角 K0、4=第 1 行最右 K3、5=第 2 行最左 K4、16=右下角 KF。别当成"1=K1"、"16=K16"；要显示十六进制 0~F 用 `key - 1` 查表（3.2）。键号公式 `r*4 + c + 1` 中 `r` 行、`c` 列，列从 P1.0 到 P1.3 递增（左→右），行从 P1.4 到 P1.7 递增（上→下）。
6. **多键同按只报编号最小者**：`MatrixKey()` 命中第一个键就返回，`stable_code` 只存一个键号；同时按 K0+K5 只会返回 1（K0），不会返回组合；在两键同时按下时释放其中一键，若剩下的键号与原来不同，也要等 raw 稳定 10ms 后才切换到剩下的键。要组合键/多键必须改位图版（5.2）。
7. **`DEBOUNCE_MS` 在 `.c` 里、`DEBOUNCE_TICKS` 是整数除法**：默认 `10 / 1 = 10` tick；改成小于 `TIMER_TICK_MS` 或 0 会得到 0 tick → 立即确认、无消抖；改 Timer1 的 `TIMER_TICK_MS` 为 4/3 等不能整除 10 的值时，判稳时间是 `floor(10/tick) * tick`（10/4=2 tick=8ms）。另外 `DEBOUNCE_MS` 没有暴露在 `.h`，别的模块/文件看不到它。
8. **轮询间隔决定响应分辨率，长阻塞会漏按**：本模块不阻塞，但两次调用之间如果按下又松开（短按 < 轮询间隔），`MatrixKey()` 永远看不到那个键；`DelayMs(500)`、`UART_SendByte()` 多字节连发、`ADC0808_Read()`（约 6.5ms/次）等都会拉长间隔。10ms 判稳按真实节拍计时，不会因轮询慢而变长，但会出现"延迟一个轮询周期才确认"的现象。建议主循环每轮都调一次 `MatrixKeyState()`。
9. **`Timer1_GetTick()` 是 16 位累计节拍（默认 1ms、65.536s 回绕）**：本模块用无符号差值 `(unsigned int)(now - stable_since)`，跨回绕正确（回绕后差值仍对）；但它是**绝对累计值**，不要把它直接当"过了多少毫秒"传给 `Key_Scan()`（Key_Scan 要增量，需两次相减）；若工程把 Timer1 节拍改成 2ms/10ms，它返回的是节拍数不是毫秒，且 `TIMER_TICK_MS` 会同步影响 `DEBOUNCE_TICKS` 换算。
10. **扫描细节与 P1 残留状态**：`MatrixKey()` 写 `P1 = RowPlan[r]` 后立即读 `pins = P1`，源码没有插入 `_nop_()`/延时，注释假设"隔一条指令线已稳定"——面包板短线一般可用，若长排线/高电容导致误判（读到了别的列），在写后加 1~2 个 `_nop_()`；扫描结束后 **P1 不会恢复成 `0xFF`**（无键时停在最后一行 `0x7F`，有键时停在命中行），不要把 P1 再用于其它外设（本模块本来就独占 P1）。另外，`RowPlan` 注释说"扩展行数只需改此表"并不完整：还要改循环上限 `r < 4`、列数/键号公式 `r * 4 + c + 1`、`COL_MASK`。
11. **上电状态与无 `Init()`**：模块没有 `MatrixKey_Init()`，三个静态变量靠 C 启动清零；上电时若某键正被按住，第一次调用 `raw != 0` 会从此刻开始计时，稳定 10ms 后照样确认并返回该键号（不会自动忽略）；要忽略上电已按住的键，应用层开机先等一次 `key == 0` 再启用。运行中想清空判稳状态，只能加初始化函数/直接改三个 static（源码未提供复位接口）。
12. **`TIMER_TICK_MS` 宏与 Timer0 节拍模块重名**：Timer1·1ms 的 `Timer1.h` 与 Timer0 三个节拍模块的 `Timer0.h` 都定义 `TIMER_TICK_MS`（1ms 版都 =1；Timer0·2ms =2、Timer0·10ms =10）。`MatrixKey.c` 只包含 `Timer1.h` 自身没问题；但 `main.c` 若同时包含 `Timer1.h` 与 Timer0·2ms/10ms 的 `Timer0.h`，会出现宏重定义（值不同时告警，后包含的覆盖先包含的）。要避免：同一 `.c` 只包含需要的节拍头（或改宏名/改用 Timer0·1ms 这种值同为 1 的组合），并且在 main 里不要用 `TIMER_TICK_MS` 代表"当前系统节拍"。

> **模块定位**：仓库里第一个**矩阵键盘输入模块**，也是第一个用一个 8 位口分时复用读出 16 键的输入模块——把 4×4 键盘接到 P1 整口，行线逐行拉低、列线读回，用 `RowPlan` 一张 4B 掩码表代替 4 行硬编码；消抖不调用 `DelayMs`、不占定时器中断，只借 Timer1·1ms 的累计节拍戳做 10ms 非阻塞判稳；对外只有一个 `MatrixKeyState()`（返回 1~16 ↔ K0~KF 的确认电平值）。它不是"KEY 的第四版"：`MatrixKey.c/.h` 与 `KEY.c/.h` 不同名、不同保护宏，但**P1 整口与 ADC0808 / KEY·4键电平 / KEY·单键 硬冲突**，Timer1 上又和 Timer1·50ms / 50µs / UART 互斥——加矩阵键盘之前，先把 P1 和 Timer1 的主人谈清楚。
