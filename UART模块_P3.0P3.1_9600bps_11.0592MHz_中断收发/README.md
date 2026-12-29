# UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发

串口驱动模块（服务层 + 自带硬件层）：**硬件 UART 方式 1（8 位 UART，10 位帧：1 起始 + 8 数据 + 1 停止），11.0592MHz 下 9600bps**；**Timer1 方式 2（8 位自动重装）做波特率发生器（`SMOD = 0`，`TH1 = 0xFD`，`TR1 = 1`，不开 ET1）**；串口中断（中断号 4 / 向量 0x23）处理 **RI（接收进 1 字节缓冲 `RxData` + 置 `RxFlag`）** 与 **TI（清 `TxBusy`）**。接收用 `UART_RxReady()` / `UART_GetByte()` 查询取走，发送 `UART_SendByte()` 阻塞到发完（约 1ms/字节）。

> ⚠ **四个必读注意点**：
> 1. **晶振必须是 11.0592MHz**（9600bps 时 `TH1 = 0xFD` 才能整除；**12MHz 跑 9600 实际是 10417bps，偏 +8.5%**，宏的 `#error` 拦不住——除数是 3，落在 1~255 内）。见第二节。
> 2. **占用 Timer1**：方式 2 自动重装做波特率发生器，`TR1 = 1` 常跑，**但没有开 ET1、也没有 Timer1 中断**。即便如此，它仍与 **Timer1·1ms / Timer1·50ms / Timer1·50µs 三个模块、Delay、ADC0808、矩阵键盘 MatrixKey 互斥**（同一份 `TMOD` 高半字节 / `TH1` / `TL1` / `TR1` 会被互相覆盖；若 Timer1 节拍模块的 ET1 开着，还会以 307.2kHz 的波特率溢出率狂进中断）。见第四节步骤 4。
> 3. **P3.0(RXD) / P3.1(TXD) 是硬件 UART 固定引脚**，不能像 GPIO 模块那样改 `#define` 换脚；它们同时就是 STC 下载脚——外接 USB-TTL 时 **TXD/RXD 交叉接、共地**；P3.0 还与 **PWM 默认输出脚**冲突（用 UART 时把 `Board.h` 的 `PWM_OUT` 改到空闲脚）。
> 4. **接收只有 1 字节缓冲，发送是阻塞的**：9600bps 约 **1.04ms/字节**，新字节到达会**直接覆盖**未取走的旧字节（无溢出标志）；`UART_SendByte()` 阻塞等 TI（不要在中断里、也不要在 `EA=0/ES=0` 时调用）；`UART_GetByte()` 结尾**无条件 `ES = 1`**（不保存/恢复）。见第六、八节。
>
> 配套文章：[51单片机UART串口_9600bps_11.0592MHz中断收发模块的设计与实现（CSDN）](https://blog.csdn.net/2503_93333717/article/details/173012637)

## 模块信息

| 项目 | 说明 |
|------|------|
| 对外接口 | `void UART_Init(void)` —— 9600bps、方式 1、`REN=1`、启动 Timer1 波特率、开 ES + **EA**；`void UART_SendByte(unsigned char dat)` —— 发送 1 字节并**阻塞到发完**（约 1ms/字节 @9600bps，**不要在中断里调用**）；`unsigned char UART_RxReady(void)` —— 是否收到新字节（1/0）；`unsigned char UART_GetByte(void)` —— 取走收到的字节（调用前先判 `UART_RxReady()`；内部 `ES=0 → 读 → RxFlag=0 → ES=1`） |
| 占用引脚 | **P3.0 = RXD（DIP40 第 10 脚）+ P3.1 = TXD（DIP40 第 11 脚）**，硬件 UART 固定引脚、**不可重映射**；与 STC 下载 / USB-TTL 共用同一对脚；**P3.0 与 PWM 默认输出脚冲突** |
| 占用片上资源 | **UART**（方式 1，中断号 4 / 向量 0x23，ES 中断）+ **Timer1**（方式 2，8 位自动重装，波特率发生器，`TR1 = 1`，**不开 ET1、无 Timer1 中断**）+ SCON/PCON/SBUF + ES/EA + **3B RAM**（`RxData` + `RxFlag` + `TxBusy`）+ 约 0.15~0.2KB ROM |
| 依赖 | 无（仅 `REGX51.H`）；**与 Timer1·1ms / Timer1·50ms / Timer1·50µs 模块、Delay、ADC0808、矩阵键盘 MatrixKey 互斥**（Timer1 被波特率发生器占用）；**P3.0 与 PWM 冲突**；与 Timer0 节拍 / Music / KEY / LED 均可同场（PWM 需改 `PWM_OUT`） |
| 前置条件 | ① 晶振 **11.0592MHz**（12MHz 不能跑 9600）；② `UART_Init()` 内部已开 ES + **EA**，初始化后串口中断即生效；③ 接收单字节缓冲——主循环须在约 **1.04ms** 内取走，否则被新字节覆盖；④ `UART_SendByte()` 阻塞且依赖 TI 中断清 `TxBusy`，**不能在中断里 / `EA=0` / `ES=0` 时调用**；⑤ `UART_GetByte()` 无条件 `ES=1`，不要在 `ES=0` 临界区里调用；⑥ 不要在工程里再放 Timer1 节拍模块 / ADC0808 / 矩阵键盘 MatrixKey |
| 时间基准 / 波特率 | **11.0592MHz / 12T，SMOD = 0**：`波特率 = FOSC / (12 × 32 × (256 − TH1))`；9600bps → `TH1 = 256 − 11059200/(12×32×9600) = 256 − 3 = 253 = 0xFD`（整除，误差 0） |
| 收发能力 | 方式 1，10 位/字节（1 起始 + 8 数据 + 1 停止），9600bps 下约 **960 字节/秒**、**1.04ms/字节**；**接收缓冲 1 字节**（无溢出标志）；**发送阻塞 1 字节**（无发送队列） |

配套模块：[Timer1模块_12MHz_1ms节拍](../Timer1模块_12MHz_1ms节拍/README.md)、[Timer1模块_12MHz_50ms节拍](../Timer1模块_12MHz_50ms节拍/README.md)、[Timer1模块_12MHz_50us节拍_10kHzADC时钟](../Timer1模块_12MHz_50us节拍_10kHzADC时钟/README.md)（**都占 Timer1，与本模块互斥**）；[ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE](../ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md)（Timer1 被 ADC 50µs ISR 占用，与本模块互斥）；[Delay模块_Timer1节拍驱动_差值毫秒延时](../Delay模块_Timer1节拍驱动_差值毫秒延时/README.md)（依赖 Timer1 1ms 节拍源，与本模块互斥）；[矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖](../矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖/README.md)（硬依赖 Timer1·1ms 版 `Timer1_GetTick()` + `TIMER_TICK_MS`，与本模块互斥）；[PWM模块_P3.0_500Hz_1us分辨率](../PWM模块_P3.0_500Hz_1us分辨率/README.md)（**P3.0 冲突**：PWM 默认输出正好是 UART 的 RXD 脚，同场需改 `Board.h` 的 `PWM_OUT`）。

---

## 一、接线与帧格式

### 1.1 接线（与 USB-TTL / 另一台单片机）

| 本机引脚 | 接 USB-TTL / 对端 | 说明 |
|----------|-------------------|------|
| **P3.0 (RXD)** | USB-TTL 的 **TXD** | 交叉接：接收端接发送端 |
| **P3.1 (TXD)** | USB-TTL 的 **RXD** | 交叉接 |
| GND | GND | **必须共地**（TTL 电平 5V） |

- 双机通信同理：A 的 RXD(P3.0) 接 B 的 TXD(P3.1)，A 的 TXD(P3.1) 接 B 的 RXD(P3.0)，GND 相连；
- P3.0/P3.1 同时也是 **STC 冷启动下载**用的脚：下载与串口调试共用同一对脚（USB-TTL 接法相同）；下载时冷启动由 ISP 接管，正常运行后才是本模块的 UART；若外接了对端 TXD，下载前注意别让对端驱动 P3.0 造成争用。

### 1.2 帧格式与时间

UART 方式 1：**1 个起始位（0）+ 8 个数据位（低位先发）+ 1 个停止位（1）= 10 位/字节**。

```text
9600bps：每位 ≈ 104.17µs，一字节 ≈ 1.04ms → 约 960 字节/秒
接收：每收到 1 字节，RI 置位 → 串口中断读 SBUF → 存 RxData、RxFlag = 1
发送：写 SBUF 启动 → 发完停止位时 TI 置位 → 串口中断清 TxBusy → UART_SendByte 返回
```

### 1.3 串口资源账（为什么它看起来"没用中断向量 3"却仍占 Timer1）

`UART_Init()` 里：`TMOD` 高半字节设为 `0x20`（Timer1 方式 2）、`TH1 = TL1 = 0xFD`、`TR1 = 1`、`SCON = 0x50`、`PCON = 0x00`、`ES = 1`、`EA = 1`——**没有 `ET1 = 1`**。Timer1 只负责按 9600×32 = 307.2kHz 的溢出率自动重装；它的溢出事件不需要 CPU 处理，所以不占 Timer1 中断向量（0x1B）。

但 Timer1 这个**外设**已经被 UART 独占配置：任何 Timer1·1ms / 50ms / 50µs 模块都要设同样的 `TMOD` 高半字节、`TH1/TL1`、`TR1`（并开 ET1），两者一起编译必然互相覆盖——不是波特率错，就是 ET1 打开后以 307.2kHz 进 Timer1 中断把系统拖死。**Delay 与 ADC0808 也依赖 Timer1**，所以一并互斥。

---

## 二、9600bps 是怎么算出来的

### 2.1 11.0592MHz（本模块默认）

方式 1 波特率公式（Timer1 方式 2 自动重装、`SMOD = 0`）：

```text
波特率 = (2^SMOD / 32) × (FOSC / (12 × (256 − TH1)))
SMOD = 0 时：波特率 = FOSC / (12 × 32 × (256 − TH1))
TH1 = 256 − FOSC / (12 × 32 × 波特率)
9600bps：TH1 = 256 − 11059200 / (12 × 32 × 9600) = 256 − 3 = 253 = 0xFD
反算：11059200 / (12 × 32 × 3) = 9600.00bps（整除，误差 0）
```

`TR1 = 1` 后 Timer1 以 307200Hz 溢出（每 3.25µs），UART 内部 32 分频（SMOD=0）得 9600Hz。源码用宏 `TH1_RELOAD = 256 − FOSC/12/32/BAUD` 编译期计算，`#error` 只检查结果在 1~255。

### 2.2 晶振与波特率的整除表（SMOD = 0）

| 晶振 | 目标波特率 | `FOSC/(12×32×BAUD)` | TH1 | 实际波特率 / 误差 |
|------|------------|----------------------|-----|-------------------|
| 11.0592MHz | **9600** | 3.000 | `0xFD` | **9600 / 0%** |
| 11.0592MHz | 4800 | 6.000 | `0xFA` | 4800 / 0% |
| 11.0592MHz | 2400 | 12.000 | `0xF4` | 2400 / 0% |
| 11.0592MHz | 1200 | 24.000 | `0xE8` | 1200 / 0% |
| 12MHz | 9600 | **3.255 → 截断 3** | `0xFD`（宏不报错） | **10417 / +8.5% ❌** |
| 11.0592MHz | 19200 | **1.500 → 截断 1** | `0xFF`（宏不报错） | **28800 / +50% ❌（需 SMOD=1）** |

- **12MHz 不能跑 9600**：除不尽、宏截断成 3 仍通过 `1..255` 检查，但 8.5% 的偏差远超 UART 容差（通常 ±2~3%），上位机会收不到/乱码；固定 12MHz 的板子要么换 11.0592MHz 晶振，要么只用能整除的波特率（12MHz 下 2400 误差 0.16% 可用）。
- **19200 需要 `SMOD = 1`**：`UART_Init()` 里 `PCON = 0x00`（SMOD=0）；要 19200 得改 `PCON = 0x80`，此时公式变成 `FOSC/(12×16×(256−TH1))`，11.0592MHz 下除数 3 → 同样 `TH1 = 0xFD`，得 19200 精确。

---

## 三、源码解析

### 3.1 UART.h（全文）

```c
#ifndef __UART_H__
#define __UART_H__

/* 串口驱动：方式1（8位UART），9600bps @ 11.0592MHz
 * 接收：中断收进 RxData，主循环用 UART_RxReady 查询
 * 发送：UART_SendByte 等待 TxBusy 清零（约 1ms/字节 @9600bps）
 */
void UART_Init(void);

/* 发送一个字节（阻塞到发送完成，不要在中断里调用） */
void UART_SendByte(unsigned char dat);

/* 是否收到新字节：1 = 有，0 = 没有 */
unsigned char UART_RxReady(void);

/* 取出收到的字节（调用前先判断 UART_RxReady） */
unsigned char UART_GetByte(void);

#endif
```

头文件把契约写得很清楚：**9600 @ 11.0592MHz**、接收查询式、发送阻塞且不能在中断里调用、取字节前先判就绪。

### 3.2 UART.c（全文）

```c
#include <REGX51.H>
#include "UART.h"

/* ---------- 硬件档案 ----------
 * 片内 UART，方式1（8位UART，可变波特率），中断号4（向量 0x0023）
 * P3.0 = RXD，P3.1 = TXD；双机通信时两台单片机的 RXD/TXD 交叉连接
 * 11.0592MHz / 12T：T1 方式2 自动重装，SMOD = 0
 * 波特率 = FOSC / (12 * 32 * (256 - TH1))
 * 9600bps -> TH1 = 256 - 11059200/(12*32*9600) = 253 = 0xFD
 * 换晶振只改 FOSC / BAUD 两个宏，重装值由编译期推算
 *-----------------------------------------------------*/

#define FOSC       11059200UL
#define BAUD       9600UL
#define TH1_RELOAD (256UL - (FOSC / 12UL / 32UL / BAUD))

#if (TH1_RELOAD < 1) || (TH1_RELOAD > 255)
#error "TH1_RELOAD out of range: check FOSC / BAUD"
#endif

static volatile unsigned char RxData;    /* 收到的字节 */
static volatile unsigned char RxFlag;    /* 收到新字节标志 */
static volatile unsigned char TxBusy;    /* 正在发送标志 */

void UART_Init(void)
{
    TMOD = (TMOD & 0x0F) | 0x20;   /* T1 方式2（8位自动重装），保留 T0 配置 */
    TH1  = (unsigned char)TH1_RELOAD;
    TL1  = (unsigned char)TH1_RELOAD;
    SCON = 0x50;                   /* 方式1，REN = 1 */
    PCON = 0x00;                   /* SMOD = 0 */

    RxFlag = 0;
    TxBusy = 0;

    TR1 = 1;                       /* 启动 T1 产生波特率 */
    ES  = 1;                       /* 允许串口中断 */
    EA  = 1;                       /* 开总中断（与其他模块重复置1也安全） */
}

/* 发送完成由串口中断清 TxBusy，这里只等标志，不做软件延时 */
void UART_SendByte(unsigned char dat)
{
    TxBusy = 1;
    SBUF   = dat;
    while (TxBusy);
}

unsigned char UART_RxReady(void)
{
    return RxFlag;
}

/* 取数时关一下串口中断，避免取到一半被新字节覆盖 */
unsigned char UART_GetByte(void)
{
    unsigned char dat;

    ES     = 0;
    dat    = RxData;
    RxFlag = 0;
    ES     = 1;

    return dat;
}

/* 串口中断：接收 + 发送完成；RI、TI 都要处理 */
void UART_Routine(void) interrupt 4
{
    if (RI)
    {
        RI     = 0;
        RxData = SBUF;
        RxFlag = 1;
    }

    if (TI)
    {
        TI     = 0;
        TxBusy = 0;
    }
}
```

八个设计点值得展开。

**① Timer1 方式 2 做波特率发生器，只开 `TR1` 不开 `ET1`。** `TMOD = (TMOD & 0x0F) | 0x20` 只动高半字节，保留 Timer0 的配置；`TH1 = TL1 = 0xFD`，溢出时硬件自动重装，无需软件干预。Timer1 的溢出事件不需要 CPU，所以**不设 ET1、没有 Timer1 ISR**——但 Timer1 外设被它独占（见 1.3）。

**② 波特率宏 + 编译期边界检查，但不检查精度。** `TH1_RELOAD = 256 − FOSC/12/32/BAUD` 用整数除法；`#if (TH1_RELOAD < 1) || (TH1_RELOAD > 255)` 只能拦"除数太大/太小"，拦不住 11.0592→12MHz 这种"截断后误差 8.5%"的情况。换晶振/波特率要自己核对整除性。

**③ `SCON = 0x50; PCON = 0x00;`：方式 1 + 允许接收 + SMOD = 0。** `0x50` = `SM0=0, SM1=1`（方式 1，8 位 UART）+ `REN=1`（允许接收），同时清 `TI/RI`；`PCON = 0x00` 设 `SMOD = 0`（波特率不倍增）并清空闲/掉电位——整字节写 PCON，若工程要用 IDL/PD，得在 `UART_Init()` 之后再设置。

**④ `UART_Init()` 直接开 ES 和 EA。** `TR1 = 1; ES = 1; EA = 1;` 一次性把波特率、串口中断、总中断打开——初始化返回后串口中断就可能进来。若工程要求"所有外设初始化完最后统一 `EA = 1`"，删掉 Init 里的 `EA = 1;` 由 main 最后开（ES 保留），或把 `UART_Init()` 放到初始化顺序最后。

**⑤ 串口中断：RI 和 TI 都要处理。** `if (RI) { RI=0; RxData=SBUF; RxFlag=1; }` 接收；`if (TI) { TI=0; TxBusy=0; }` 发送完成。两个 `if` 独立（不是 else-if）：一次中断里可能同时有接收和发送完成，两个标志都要清，否则会反复进中断。ISR 没写 `using`，使用默认寄存器组 0。

**⑥ 发送靠 `TxBusy` 握手，不用软件延时。** `UART_SendByte()` 置 `TxBusy = 1`、写 `SBUF` 启动发送，然后 `while (TxBusy);` 等 TI 中断把它清 0——等待时间由硬件波特率决定（约 1.04ms/字节），换晶振/波特率自动跟着变。**前提是 ES 和 EA 都开着**：TI 中断进不来，`TxBusy` 永远不清，函数会死等；所以不能在中断里调用（同优先级不能抢占自己，若被更高级中断调也阻塞）、也不能在 `EA=0/ES=0` 时调用。

**⑦ 接收只有 1 字节缓冲：`RxData` + `RxFlag`。** 新字节到达直接覆盖 `RxData` 并置 `RxFlag`——如果主循环还没取走旧字节，旧字节就丢了，且没有溢出标志。`UART_GetByte()` 用 `ES=0` 保护"读 RxData + 清 RxFlag"的原子性，但结尾**无条件 `ES = 1`**（不是保存/恢复）：在 `ES=0` 的临界区里调用它会把串口中断提前打开。

**⑧ P3.0 / P3.1 是硬件 UART 固定脚。** 没有引脚宏可改——`RXD`/`TXD` 由芯片硬件决定（与下载口同一对脚）。`.c` 直接 `#include <REGX51.H>`，不依赖 `Board.h`。

---

## 四、怎么用：收发、回显与接线

### 4.1 最小回显（收到什么发回什么）

```c
#include <REGX51.H>
#include "UART.h"

void main(void)
{
    unsigned char c;

    UART_Init();            /* 9600bps @11.0592MHz，内部已开 ES+EA */
    while (1)
    {
        if (UART_RxReady())          /* 有 1 个新字节 */
        {
            c = UART_GetByte();      /* 取走 */
            UART_SendByte(c);        /* 回显（阻塞约 1ms） */
        }
    }
}
```

### 4.2 发一帧应答 / 发送固定字节

```c
/* 例：收到命令 0x01 后回 3 字节 */
if (UART_RxReady())
{
    unsigned char cmd = UART_GetByte();
    if (cmd == 0x01)
    {
        UART_SendByte('O');
        UART_SendByte('K');
        UART_SendByte('\n');
    }
}
```

- 每字节发送约 1.04ms；连发 3 字节约 3.1ms，期间主循环阻塞——**别在接收高峰期长时间发送**（单字节接收缓冲会被覆盖）；
- 发送期间若串口正在接收，RI 仍会触发中断把字节收进 `RxData`（ISR 不受主循环阻塞影响），但只能存 1 个——超过 1 个就会丢。

### 4.3 接收轮询的节奏（单字节缓冲）

```text
上位机连续发 3 字节（每 1.04ms 一字节）：
t=0     字节1到 → ISR: RxData=字节1, RxFlag=1
t=1.04  ms 字节2到 → ISR: RxData=字节2（覆盖字节1！）, RxFlag 仍为 1
t=2.08  ms 字节3到 → ISR: RxData=字节3（覆盖字节2！）
主循环若在 t=2ms 才来 UART_GetByte()，只拿到字节3，前两个丢了。
```

主循环必须**每 <1.04ms 至少查一次** `UART_RxReady()` 并取走；不能有 `DelayMs(5)`、长循环、阻塞发送串等占住主循环的操作。要连续接收多字节，必须用环形缓冲改造（见第六节 6.1）。

### 4.4 接线与下载

```text
USB-TTL TXD ──> P3.0 (RXD，第 10 脚)
USB-TTL RXD <── P3.1 (TXD，第 11 脚)
USB-TTL GND ─── GND（共地）
```

- 本模块用 **P3.0/P3.1**，与 STC 下载共用同一对脚；下载与正常运行由冷启动进入 ISP 区分，通常无需改线；
- **P3.0 与 PWM 默认输出冲突**：同场用 UART 时必须把 `Board.h` 的 `PWM_OUT` 改到空闲脚；
- 与另一台单片机通信：RXD/TXD 交叉 + 共地。

### 4.5 硬件清单

| 部件 | 接法 |
|------|------|
| 主控 | STC89C52 / AT89S52，**11.0592MHz**（9600bps 必须） |
| 串口 | USB-TTL（TXD/RXD 交叉 + GND）或对端单片机 |
| 引脚 | P3.0 = RXD（第 10 脚）、P3.1 = TXD（第 11 脚） |

---

## 五、移植指南（怎么修改一下就能套用）

### 步骤 1：拷文件 + 接线 + 初始化

把 `UART.c/.h` 拖进工程（不依赖 `Board.h`，只包含 `<REGX51.H>`）；`main` 开头：

```c
UART_Init();        /* 9600bps@11.0592MHz：TMOD/TH1/TL1/SCON/PCON，TR1=1，ES=1，EA=1 */
```

`UART_Init()` 已开 ES + EA，不需要再补 `EA = 1;`；它会在初始化阶段就允许串口中断——要求"最后统一开 EA"的工程删掉 Init 里的 `EA = 1;`，由 main 最后统一开（ES 保留）。

### 步骤 2：换晶振 / 换波特率

改 `UART.c` 顶部的两个宏：

```c
#define FOSC 11059200UL
#define BAUD 9600UL
```

`TH1_RELOAD = 256 − FOSC/12/32/BAUD` 自动重算。**改之前先验证整除性**（见 2.2 的表）：

| 场景 | 结果 |
|------|------|
| 11.0592MHz、9600 | 除数 3，TH1 = `0xFD`，9600bps 误差 0% ✅ |
| 11.0592MHz、4800 / 2400 / 1200 | TH1 = `0xFA` / `0xF4` / `0xE8`，全部整除 ✅ |
| 11.0592MHz、19200 | 除数 1.5→截断 1，TH1 = `0xFF`，实际 28800bps ❌；需改 `PCON = 0x80`（SMOD=1），除数 3 → TH1 = `0xFD`，19200 精确 ✅ |
| 12MHz、9600 | 除数 3.255→截断 3，TH1 = `0xFD`，实际 10417bps（+8.5%）❌，`#error` 拦不住 |

改完后同步检查模块注释、上位机波特率、以及 19200 时 `PCON` 的 SMOD 位（`UART_Init()` 里写的是 `PCON = 0x00`，会清掉 SMOD）。

### 步骤 3：换引脚？——硬件 UART 不能换脚

- P3.0(RXD)/P3.1(TXD) 是硬件 UART 的固定引脚，本模块**没有引脚宏可改**；
- 只能交换接线（见 1.1）；如果非要用别的脚，只能改用软件模拟串口（不在本模块范围）；
- **P3.0 与 PWM 冲突**：用 UART 时把 `Board.h` 的 `PWM_OUT` 改到空闲脚（如 P2.x 未用脚 / P3.6 等），硬件 UART 本身不用改。

### 步骤 4：Timer1 只有一个主人——与 Timer1 三个模块、Delay、ADC0808、MatrixKey 互斥

本模块把 **Timer1** 配置成方式 2 波特率发生器（`TMOD |= 0x20`、`TH1 = TL1 = 0xFD`、`TR1 = 1`，虽然不开 ET1）。以下模块也占 Timer1，**不能一起编译**：

- **Timer1·1ms / 50ms / 50µs 三个模块**：它们都设 `TMOD` 高半字节、装自己的 `TH1/TL1`、开 `TR1` 和 `ET1`——和 UART 同编会互相覆盖配置；若节拍模块的 ET1 开着，Timer1 会以波特率溢出率（9600×32 = 307.2kHz）进中断，系统直接拖死；
- **Delay**：需要 Timer1 1ms 节拍（原生配 Timer1·1ms 模块）；
- **ADC0808**：需要 Timer1 50µs ISR 翻转 `ADC_CLK`（原生配 Timer1·50µs 模块）；
- **MatrixKey（矩阵键盘）**：硬依赖 Timer1·1ms 版 `Timer1.h` 的 `Timer1_GetTick()` + `TIMER_TICK_MS`（10ms 节拍戳判稳）。
- **不冲突的**：Timer0 三个节拍变体、Music、KEY、LED（它们用 Timer0 或 GPIO，且 Timer0 低半字节被 `TMOD & 0x0F` 保留）；**PWM** 用 Timer0 + P3.0，只与 UART 的 **P3.0** 冲突（把 `PWM_OUT` 改走即可同场）。
- 既要 UART 又要 ADC / Delay / MatrixKey：只能把波特率发生器改到 **Timer2**（很多 8052/STC89C52 支持 T2 做波特率发生器，需按芯片手册改 `T2CON/RCAP2H/RCAP2L` 与 `AUXR` 等），把 Timer1 让出来；或者只保留其一。后续不要再加依赖 Timer1 的模块。

### 步骤 5：中断优先级、临界区与调用上下文

- `UART_Init()` 里 `ES = 1; EA = 1;` 都做了；串口中断默认低优先级（`PS = 0`）。若项目有高优先级中断，ISR 要短：9600bps 下每 1.04ms 可能来一个接收字节，高优先级 ISR 过长会丢接收或让 `UART_SendByte` 久等；
- **`UART_SendByte()` 只能在主循环调用**：不要在中断里调（TI 中断进不来/同优先级不能嵌套 → `while (TxBusy);` 死等）；也不要在 `EA = 0` 或 `ES = 0` 时调用；
- `UART_GetByte()` 的 `ES = 0 ... ES = 1` 是**无条件重开 ES**：不要在 `ES = 0` 的临界区里调用；要兼容保存/恢复，把结尾改成 `ES = es_save;`（先存原 ES）；
- `UART_GetByte()` 只在 `UART_RxReady() == 1` 时调用；两次调用之间若新字节到达，旧字节已被覆盖（单缓冲固有限制）。

### 步骤 6：换编译器

- `interrupt 4` 在 SDCC 写作 `__interrupt(4)`；
- `volatile` 行为一致；`SBUF`、`SCON`、`PCON`、`TMOD`、`TH1`、`TL1`、`TR1`、`RI`、`TI`、`ES`、`EA` 在 `<8051.h>` 里都有；
- `<REGX51.H>` 换成 `<8051.h>`；`FOSC` / `BAUD` 宏与 `#error` 写法通用。

---

## 六、扩展路线（改哪里能得到什么）

### 6.1 接收环形缓冲（最值得做的升级）

当前只有 1 字节 `RxData`，每 1.04ms 必须取走。改成 16/32 字节环形缓冲（`code`/`data` 数组 + `head`/`tail` 索引）：

```c
#define RX_BUF_SIZE 16
static volatile unsigned char rx_buf[RX_BUF_SIZE];
static volatile unsigned char rx_head = 0, rx_tail = 0;

/* 在 UART_Routine() 的 if (RI) 里： */
RI = 0;
rx_buf[rx_head] = SBUF;
rx_head = (unsigned char)((rx_head + 1) % RX_BUF_SIZE);   /* 满时覆盖最旧或另设溢出标志 */

/* 主循环取数：rx_head != rx_tail 时取 rx_buf[rx_tail] 并推进 */
```

这样主循环不用每 1ms 查一次，只要平均消费速度跟得上即可；仍建议满时保留溢出标志并丢弃新字节或覆盖旧字节（二选一写清楚）。

### 6.2 发送缓冲 / 非阻塞发送

`UART_SendByte()` 每字节阻塞约 1.04ms。要边发边干别的：维护发送环形缓冲，写 SBUF 后立刻返回，在 TI 中断里从缓冲取下一字节继续发（`TxBusy` 只表示"发送移位寄存器忙"）。

### 6.3 命令帧 / 简单协议

在 6.1 的基础上加帧头 + 长度/校验（如 `0xAA 0x55 len data xor`）与超时（可用 Timer0 节拍）；本模块只负责字节收发，帧解析放应用层或独立协议模块。

### 6.4 把波特率发生器挪到 Timer2（让出 Timer1）

若工程同时要 ADC0808 / Delay / Timer1 节拍，保留 UART 的 P3.0/P3.1 但把波特率发生器改到 Timer2（8052/STC89C52 支持）；`UART_Init()` 里的 Timer1 配置删掉，改配 `T2CON/RCAP2H/RCAP2L`（具体按芯片手册）；`UART.c` 的 `TH1` 宏与 `TMOD` 行同步删改。这样 Timer1 可以留给 ADC 或 Timer1·1ms 等。

### 6.5 更高波特率 / 其他晶振

- 11.0592MHz 支持 19200：`PCON = 0x80`（SMOD=1）+ TH1 除数 3 → `0xFD`；更高如 57600 需 SMOD=1 且除数为 1 → 57600（`TH1=0xFF`，误差 0）；115200 在 11.0592 下除数为 0.5 不可整除，需换 22.1184MHz 等晶振；
- 12MHz 板子：9600 不可用（+8.5%）；只能选整除的 2400（+0.16%）等，或换晶振；
- 任何改动都要同步检查 `#error` 范围之外的**实际误差**（`实际波特率 = FOSC/(12×32×(256−TH1))`）。

---

## 七、资源占用

| 资源 | 占用情况 |
|------|----------|
| I/O | **P3.0（RXD，第 10 脚）+ P3.1（TXD，第 11 脚）**，硬件 UART 固定、与下载共用；**P3.0 与 PWM 冲突** |
| 定时器 | **Timer1**（方式 2，8 位自动重装，`TH1 = TL1 = 0xFD`，`TR1 = 1` 常跑；**不开 ET1，无 Timer1 中断**） |
| 中断 | **ES + EA**（`UART_Init()` 内都打开）；**中断号 4 / 向量 0x23**；默认低优先级（PS=0）；ISR 处理 RI + TI |
| RAM | **3B** 静态（`RxData` + `RxFlag` + `TxBusy`）+ 少量局部 |
| ROM | 约 0.15~0.2KB（初始化 + 发送 + 接收取数 + ISR） |
| 吞吐 / CPU | 9600bps 下约 **960 字节/秒、1.04ms/字节**；发送阻塞约 1ms/字节；接收 ISR 极短（读写 SBUF + 置标志） |
| 缓冲 | **接收 1 字节（无溢出标志）；发送 1 字节（阻塞）** |

与其他模块同时使用：本模块占 **P3.0/P3.1 + Timer1 外设 + ES 中断**。与 Timer1 三个节拍模块、Delay、ADC0808、矩阵键盘 MatrixKey 互斥（Timer1）；与 PWM 在 P3.0 冲突（改 `PWM_OUT` 可解）；与 Timer0 节拍 / Music / KEY / LED 均可同场；还剩 Timer2 可做波特率发生器替代 Timer1。

---

## 八、使用边界（防坑清单）

1. **晶振必须是 11.0592MHz（9600bps）**：12MHz 跑 9600 除数截断成 3，实际 10417bps（+8.5%），而 `#error` 只查 1~255 不会报——通信用 12MHz 会误码/失败；固定 12MHz 板子改用 2400bps（误差 0.16%）或换晶振。
2. **Timer1 被占用**：UART 把 Timer1 设为方式 2、`TH1 = TL1 = 0xFD`、`TR1 = 1`（不开 ET1、无 Timer1 中断），但与 **Timer1·1ms / 50ms / 50µs 模块、Delay、ADC0808、矩阵键盘 MatrixKey 互斥**——"没开 ET1"不代表能同编：同编会互相覆盖 `TH1/TL1/TMOD`，ET1 开着还会被 307.2kHz 溢出率拖死。要共存只能把波特率发生器换到 Timer2。
3. **P3.0/P3.1 固定 + 与下载 / PWM 共用**：硬件 UART 不能改脚；P3.0 与 PWM 默认输出冲突（用 UART 就把 `Board.h` 的 `PWM_OUT` 换脚）；P3.0/P3.1 同时是 STC 下载脚，USB-TTL 的 TXD/RXD 要交叉并共地，下载前避免外接对端驱动争用。
4. **`UART_Init()` 会开 ES 和 EA**：初始化返回后串口中断即生效；要"最后统一开 EA"就删掉 Init 里的 `EA = 1;` 由 main 开（ES 保留），或把 `UART_Init()` 放到初始化最后。
5. **接收只有 1 字节缓冲、无溢出标志**：新字节到达直接覆盖未取走的 `RxData` 并置 `RxFlag`；9600bps 约 1.04ms/字节，主循环必须每 <1ms 取一次，不能有阻塞发送/长延时/长循环；否则静默丢字节。要连续收发必须上环形缓冲（6.1）。
6. **`UART_SendByte()` 阻塞约 1ms/字节**：`TxBusy = 1` 后等 TI 中断清 0；**不要在中断里调用**（TI 进不来 → 死等）；**不要在 `EA=0` 或 `ES=0` 时调用**（同样死等）；一次只发 1 字节，没有发送队列。
7. **`UART_GetByte()` 结尾无条件 `ES = 1`**：不是保存/恢复；不要在 `ES = 0` 的临界区里调用（会把串口中断提前打开）；只应在 `UART_RxReady() == 1` 时调用（否则返回旧值并清标志）。要保留原 ES，可改成 `bit es_save = ES; ES = 0; ...; ES = es_save;`。
8. **`UART_RxReady()` 与 `UART_GetByte()` 之间也会丢字节**：判到 1 后、取之前若新字节到，`RxData` 被覆盖，取到的是新字节、旧字节丢——单缓冲固有限制；对连续数据流不可靠。
9. **不要绕过模块直接读写 `SBUF`/`RI`/`TI`**：`SBUF` 写=发送、读=接收；`RI`、`TI` 由 ISR 软件清零；主循环直接写 `SBUF` 会与 `TxBusy` 状态机冲突（TI 突然把 `TxBusy` 清 0，或发送被覆盖）。
10. **发送完成依赖 TI 中断**：别在初始化后长期关 ES/EA；高优先级中断别太长（9600bps 下 1.04ms 一个字节，单缓冲等不起）；ISR 里不要加耗时操作。
11. **改 `BAUD` 宏先算整除性**：宏是整数除法，除不尽时只要 TH1 落在 1~255 就不报错但波特率偏；11.0592 下 19200 会算成除数 1 → 28800bps（+50%），必须同时改 `PCON = 0x80`（SMOD=1，公式变 `FOSC/(12×16×(256−TH1))`）才得到精确 19200。
12. **`PCON = 0x00` 整字节写入**：会清 SMOD 以及 IDL/PD 位；若工程要用空闲/掉电模式或 SMOD，需在 `UART_Init()` 之后再设或修改这一行；改波特率后模块注释、上位机、对端设备都要同步。

> **模块定位**：仓库里第一个通信外设模块，也是第一个把 **Timer1 当波特率发生器（而不是节拍中断）** 的模块——硬件 UART 方式 1、11.0592MHz 下 9600bps（TH1 = 0xFD 整除无误差）、中断处理 RI/TI、接收 1 字节缓冲 + 阻塞发送。它自己只花 3B RAM 和约 0.2KB ROM，却把 **P3.0/P3.1（固定脚、与下载和 PWM 共用）与 Timer1 外设** 摆上了资源表：与 Timer1 三个节拍模块 / Delay / ADC0808 / 矩阵键盘 MatrixKey 互斥，用之前先做让位（Timer2 做波特率发生器是出路）——**通信模块的第一课是资源谈判，其次才是收发**。
