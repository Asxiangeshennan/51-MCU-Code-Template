# ADC模块_PCF8591_P2.0SCL_P2.1SDA_I2C_8位采样

PCF8591 8 位 I²C ADC 采样模块（服务层 + 自带软件 I²C 硬件层）：**软件模拟 I²C 只用两根线——P2.0 = SCL、P2.1 = SDA**（`I2C.c/.h`，可给其它 I²C 器件复用）；`PCF8591_Adc(select)` 读 **PCF8591 通道 0~3** 的 8 位 ADC 值（**0~255**），**D6 = 0 禁止 DAC、D5D4 = 00 四路单端**，地址 **写 `PCF8591_ADDR_WRITE` = 0x90 / 读 `PCF8591_ADDR_READ` = 0x91**（A2~A0 接地，宏在 `PCF8591.h`）；一次读取依次完成 **写控制字节 → 空读一次丢弃旧值（dummy read）→ 再读一次拿新转换结果**；**不占定时器、不占中断**，全靠 `_nop_()` 软件延时；`PCF8591_GetError()` 返回最近一次通信有无应答（**0 = 正常，1 = NACK**，NACK 时 `PCF8591_Adc()` 返回 0）。

> ⚠ **五个必读注意点**：
> 1. **头文件是 `<STC15F2K60S2.H>`，不是 `<REGX51.H>`**：`I2C.c` / `PCF8591.c` 直接 `#include <STC15F2K60S2.H>` 与 `<intrins.h>`，位名用 `P20`/`P21`（**P2.0 = SCL，P2.1 = SDA**），源码注释面向 **CT107D 板（STC15F2K60S2）**——这是仓库里第一个 **STC15（1T 8051）** 模块，与其它模块默认的 STC89C52/AT89S52（12T，`<REGX51.H>`）不同系列。移植到经典 51 要换头文件，并把 `I2C.h` 的 `I2C_SCL`/`I2C_SDA` 从 `P20/P21` 改为 `P2_0/P2_1`（或自建 `sbit`），`I2C_DELAY_TIME` 在 12T 芯片上会慢约 12 倍，需重算（见步骤 1 / 6）。**没有 `Board.h`，引脚宏 `I2C_SCL`/`I2C_SDA` 在 `I2C.h`（默认 `P20`/`P21`）**。
> 2. **通信失败与"读到 0"必须分开看**：`PCF8591_Adc()` 在地址/控制字节无应答时置 `PCF8591_Error = 1`、发 Stop、**返回 0**；而 0 本身也是合法 ADC 值。每次读完必须查 `PCF8591_GetError()`：`0` = 最近一次正常，`1` = 最近一次无应答（NACK）；错误标志在每次 `PCF8591_Adc()` 开头清零、只反映最近一次，**没有自动重试**。
> 3. **`select` 通道号只有低 2 位有效**：`I2C_SendByte(select & PCF8591_CTRL_MASK)`（`PCF8591_CTRL_MASK = 0x03` 在 `PCF8591.h`）——传 0~3；传 4~255 会被静默截断（4→0、5→1…），不报错。头文件还给了板载宏 `PCF8591_CH_LIGHT = 1`（光敏电阻）、`PCF8591_CH_RB2 = 3`（电位器 Rb2），来自 CT107D 板接线，**别的板子要按自己的原理图选通道**（0~3 四路单端）。
> 4. **一次读数 = 完整阻塞 I²C 事务，无超时**：`PCF8591_Adc()` 内含 **3 次 Start、2 次 Stop、4 字节发送、2 字节接收**（写地址 `PCF8591_ADDR_WRITE` = 0x90、控制字节、空读 `PCF8591_ADDR_READ` = 0x91 + 空读旧值、再读 0x91 + 新值），每字节 8 位 × 3 段软件延时 + 1 位 ACK，全程阻塞、**不要放中断里**，也没有超时/时钟延展/总线恢复机制；`I2C_DELAY_TIME = 10` 次 `_nop_()` 的注释称"约几微秒、SCL ≤ 100kHz"，实际 SCL 频率取决于主频与编译优化，换主频/换编译器要实测（步骤 4）。
> 5. **引脚冲突只在 P2.0/P2.1**：本模块占 **P2.0 = SCL、P2.1 = SDA**，与 **LED·16灯**（P0 + P2 整口）冲突；与 **LED·2灯**（P0.0/P0.3）、ADC0808（P1 + P2.4~P2.7）、KEY 三版 / MatrixKey / Counter（P1、P3）、Music（P3.7 + Timer0）、PWM（P3.0 + Timer0）、UART（P3.0/P3.1 + Timer1）、Timer0 / Timer1 节拍模块都**不冲突**；不占定时器和中断，可与 ADC0808 并存（但两者都是 ADC，按需二选一即可）。
>
> 配套文章：[51单片机PCF8591_I2C软件时序_8位AD采样模块的设计与实现（CSDN）](https://blog.csdn.net/2503_93333717/article/details/173255143)

## 模块信息

| 项目 | 说明 |
|------|------|
| 对外接口 | `unsigned char PCF8591_Adc(unsigned char select)` —— 阻塞读 PCF8591 指定通道（`select & PCF8591_CTRL_MASK`，0~3）的 8 位 ADC 值 0~255；无应答（NACK）时置错误标志并返回 0；`unsigned char PCF8591_GetError(void)` —— 最近一次 `PCF8591_Adc()` 是否出错：`0` = 正常，`1` = 无应答。底层 `I2C.h` 另暴露 6 个通用软件 I²C 接口：`I2C_Start` / `I2C_Stop` / `I2C_SendByte` / `I2C_ReceiveByte` / `I2C_SendAck` / `I2C_ReceiveAck`（可给其它 I²C 器件复用）；**无 `Init()`** |
| 占用引脚 | **P2.0 = SCL（时钟，输出）**、**P2.1 = SDA（数据，双向）**（引脚宏 `I2C_SCL = P20` / `I2C_SDA = P21` 在 `I2C.h`，改这两行即可换脚；无 `Board.h`；STC89C52 DIP40 对应第 21、22 脚；STC15 封装引脚以数据手册为准）；I²C 开漏/准双向依赖上拉：P2 内部弱上拉或外接 4.7k~10k（长线、较高速度建议外接） |
| 占用片上资源 | **不占定时器 / 不占中断**；约 **1B 静态 RAM**（`PCF8591_Error`）+ 少量局部；约 0.3~0.5KB ROM（I2C 6 个函数 + PCF8591 2 个函数，视编译器优化）；CPU：阻塞软件 I²C（_nop_() 空转），不阻塞外设但占满主循环期间 CPU |
| 依赖 | **`<STC15F2K60S2.H>`**（STC15 头文件，提供 `P20`/`P21` 位名）+ **`<intrins.h>`**（`_nop_()`）+ 同目录 `I2C.h`（`I2C_SCL`/`I2C_SDA` 引脚宏） / `PCF8591.h`（`PCF8591_ADDR_WRITE`/`PCF8591_ADDR_READ`/`PCF8591_CTRL_MASK` 协议宏）；不依赖 `Timer*` / `Board.h` / 其它模块 |
| 前置条件 | ① 无 `Init()`，上电后 I²C 引脚默认高阻/准双向即可用（`I2C.c` 通过 `I2C_SCL`/`I2C_SDA` 宏读写 P2.0/P2.1）；② 硬件：SCL→P2.0、SDA→P2.1、PCF8591 的 A2~A0 接地（地址 0x90/0x91），VREF/VCC 按模块电路接好；③ `select` 取 0~3（板载宏 1=光敏、3=电位器 Rb2）；④ 每次读后检查 `PCF8591_GetError()`；⑤ 只在主循环调用（阻塞、非可重入） |
| 器件 / 协议 | PCF8591：8 位 ADC、4 路单端模拟输入（控制字节 `D5D4 = 00`）、`D6 = 0` 禁止 DAC、`D7 = 0`；I²C 7 位从机地址 `1001 A2 A1 A0`（本模块 A2~A0=000 → 写 `PCF8591_ADDR_WRITE` = `0x90`、读 `PCF8591_ADDR_READ` = `0x91`）；软件 I²C（标准 Start / Stop / 应答，MSB 先行），`I2C_DELAY_TIME = 10` 次 `_nop_()` 延时；`I2C_ReceiveAck()` 返回 `0`=ACK、`1`=NACK，`I2C_SendAck(1)` 为主机发 NACK 结束读取 |
| 一次读取流程 | ① `Start` + 写 `PCF8591_ADDR_WRITE`(0x90) + ACK + 控制字节 `select & PCF8591_CTRL_MASK` + ACK；② 重复 `Start` + 读 `PCF8591_ADDR_READ`(0x91) + ACK + 读 1 字节（**旧值，丢弃**）+ 主机 `NACK` + `Stop`；③ 再 `Start` + 读 `PCF8591_ADDR_READ`(0x91) + ACK + 读 1 字节（**新转换结果**）+ 主机 `NACK` + `Stop` → 返回该字节；任一步 ACK 非 0 立即置错误、`Stop`、返回 0 |
| 采样范围 | 8 位，0~255；VREF 通常为 VCC（模块电路决定，CT107D 板通常 5V → 约 19.6mV/LSB）；4 通道单端（0~3），不支持差分/混合模式（控制字节固定 D5D4=00） |

配套模块：本模块**不硬依赖仓库其它模块**；可与 [LED模块_P0.0P0.3_位掩码低电平点亮](../LED模块_P0.0P0.3_位掩码低电平点亮/README.md)（P0.0/P0.3，不冲突）、[ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE](../ADC模块_ADC0808_P1数据_P2.4时钟_P2.5启动_P2.6EOC_P2.7OE/README.md)（另一个 ADC：P1 + P2.4~P2.7 + Timer1·50µs；引脚/定时器与本模块不冲突，可同场，但都是 ADC，按需选）、[KEY模块_P3.2~P3.5_4键定时消抖事件](../KEY模块_P3.2~P3.5_4键定时消抖事件/README.md) / [KEY模块_P1.0_单键定时消抖事件](../KEY模块_P1.0_单键定时消抖事件/README.md) / [KEY模块_P1.4~P1.7_按下为低](../KEY模块_P1.4~P1.7_按下为低/README.md)、[矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖](../矩阵键盘模块_P1.0~P1.3列_P1.4~P1.7行_10ms定时消抖/README.md)、[计数模块_INT0INT1_下降沿计数_999饱和](../计数模块_INT0INT1_下降沿计数_999饱和/README.md)、[Music模块_P3.7扬声器_12MHz方波发声](../Music模块_P3.7扬声器_12MHz方波发声/README.md)、[PWM模块_P3.0_500Hz_1us分辨率](../PWM模块_P3.0_500Hz_1us分辨率/README.md)（P3.7/P3.0）、[UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发](../UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发/README.md)（P3.0/P3.1 + Timer1，与本模块无冲突）同场；**与 [LED模块_P0P2_低电平点亮](../LED模块_P0P2_低电平点亮/README.md)（P2 整口含 P2.0/P2.1）硬冲突**，需二选一或让 LED 缩成 2 灯版/单口 P0。Timer0 / Timer1 三个节拍模块、Delay 均与 PCF8591 无引脚/定时器冲突（本模块不用任何定时器）。

---

## 一、接线、PCF8591 与软件 I²C 时序

### 1.1 接线（STC15F2K60S2 / CT107D 板约定）

| PCF8591 引脚 | 接单片机 | 说明 |
|--------------|----------|------|
| **SCL** | **P2.0**（`I2C_SCL`，默认 `P20`） | I²C 时钟，主机输出（`I2C.c` 写 `I2C_SCL` 宏，宏在 `I2C.h`） |
| **SDA** | **P2.1**（`I2C_SDA`，默认 `P21`） | I²C 数据，双向（写 1 释放后读回） |
| A2 / A1 / A0 | GND | 从机地址低 3 位 = 000 → 7 位地址 `0x48`，写字节 `PCF8591_ADDR_WRITE` = 0x90、读字节 `PCF8591_ADDR_READ` = 0x91（宏在 `PCF8591.h`） |
| VCC / GND | 5V / GND | 与单片机共地 |
| VREF | 按模块电路 | 常见接 VCC；ADC 满量程由 VREF 决定 |
| AIN0~AIN3 | 模拟输入 | 4 路单端；CT107D 板：**AIN1 = 光敏电阻（通道 1）**、**AIN3 = 电位器 Rb2（通道 3）**（见 `PCF8591.h` 宏与 `PCF8591.c` 注释） |

- **SCL = P2.0、SDA = P2.1**：`I2C_Start()` 里 `I2C_SDA=1; I2C_SCL=1; delay; I2C_SDA=0; delay; I2C_SCL=0;` —— SCL 为高时 SDA 由高变低是 Start；`SendByte()` 也是先在 SCL 低时改 `I2C_SDA`，再给 `I2C_SCL` 高脉冲；
- 引脚由 `I2C.h` 顶部的 `#define I2C_SCL P20` / `#define I2C_SDA P21` 给出，`I2C.c` 全部写宏名；**换脚只改 `I2C.h` 这两行**（仍没有 `Board.h` 统一管理）；
- P2 有内部弱上拉，源码靠"写 1 释放 SDA 再读"工作；长排线、较高 SCL 频率或器件多时建议 **SCL、SDA 各外接 4.7k~10k 上拉电阻到 VCC**（I²C 标准为开漏上拉）。

### 1.2 PCF8591 地址、控制字节与通道

- **7 位地址**：`1001 A2 A1 A0`。A2~A0 接地时 7 位地址 = `0x48`；I²C 写字节 = `(0x48 << 1) | 0 = 0x90`，读字节 = `0x91`。源码把这 3 处常量收在 `PCF8591.h`：`PCF8591_ADDR_WRITE = 0x90`、`PCF8591_ADDR_READ = 0x91`，`PCF8591.c` 全部用宏名（已无魔法数字）；换地址只改 `PCF8591.h` 两行；
- **控制字节**（`select & PCF8591_CTRL_MASK`，`PCF8591_CTRL_MASK = 0x03`）：
  - `D7 = 0`（固定）；
  - `D6 = 0`：**禁止 DAC**（模拟输出高阻，本模块只采 ADC）；
  - `D5 D4 = 00`：**四路单端输入**（AIN0~AIN3 各自对地）；
  - `D1 D0 = 通道号 00~11`：由 `select & PCF8591_CTRL_MASK` 给出；
- 所以控制字节就等于 `select & PCF8591_CTRL_MASK`（0x03）：0/1/2/3 分别选 AIN0/AIN1/AIN2/AIN3；**高 6 位恒为 0**。头文件宏：
  - `PCF8591_CH_LIGHT 1`（CT107D 板光敏电阻 = AIN1）
  - `PCF8591_CH_RB2 3`（CT107D 板电位器 Rb2 = AIN3）
  换板子按实际接线选通道，`select` 超出 0~3 会被 `& PCF8591_CTRL_MASK`（0x03）静默截断。

### 1.3 为什么一次 `PCF8591_Adc()` 要"写 + 空读 + 再读"

PCF8591 的 ADC 是**逐次转换、读周期触发**：每次进入读模式会启动一次新转换，但**紧接着读出的第一个字节是上一次转换的旧结果**，再读一次才是刚启动并转换完成的新值。源码按这个节奏做了三步：

```text
① 写控制字节选通道：
   START → PCF8591_ADDR_WRITE(0x90) → ACK → (select & PCF8591_CTRL_MASK) → ACK
        （不 STOP，直接重复 START）
② 空读一次，丢弃旧值、启动新转换：
   START(重复) → PCF8591_ADDR_READ(0x91) → ACK → 读 1 字节（丢弃旧值）→ 主机 NACK → STOP
③ 再读一次，拿刚转换完的新结果：
   START → PCF8591_ADDR_READ(0x91) → ACK → dat = 读 1 字节（新值）→ 主机 NACK → STOP
   return dat（若任一步 ACK 非 0：置 PCF8591_Error=1、STOP、返回 0）
```

- 第 ② 步的**空读**不能省：它换掉的是旧结果并触发所选通道的新转换；
- 第 ② 步与第 ③ 步之间有 **STOP + 新 START**（不是重复起始），每次调用完整走 3 次 Start、2 次 Stop；
- 主机读完最后一个字节发 **NACK（`I2C_SendAck(1)`）** 通知从机结束，再 Stop；
- 每次调用都重新选通道、重新触发转换；**换通道后第一次调用返回的就是新通道的新鲜值**（因为旧值在空读里被丢掉了）。

### 1.4 软件 I²C 位时序（`I2C.c`）

```text
I2C_Start(): SDA=1, SCL=1, delay, SDA=0, delay, SCL=0, delay
I2C_Stop():  SCL=0, delay, SDA=1, delay, SCL=1, delay
SendByte:    for i=0..7 (MSB first):
                 SDA = Byte & (0x80 >> i)
                 delay
                 SCL = 1; delay; SCL = 0; delay
ReceiveByte: SDA = 1 (release)
             for i=0..7:
                 SCL = 1; delay
                 if (SDA) Byte |= (0x80 >> i)
                 SCL = 0; delay
SendAck:     SDA = AckBit; delay; SCL = 1; delay; SCL = 0; delay
ReceiveAck:  SDA = 1; delay; SCL = 1; delay; AckBit = SDA; SCL = 0; delay
```

- 每段 `delay` 都是 `I2C_Delay(I2C_DELAY_TIME)`：`while (t--) _nop_()`，`I2C_DELAY_TIME = 10`；
- 标准 I²C 机制都用到了：SCL 高时 SDA 下降 = Start、上升 = Stop；数据在 SCL 低时变化、SCL 高时采样；ACK 位主机释放 SDA（写 1）后拉高 SCL 读取从机响应（**0=ACK，1=NACK**）；
- 没有时钟延展处理（主机固定节奏发时钟）、没有仲裁/多主机、没有超时、没有"总线卡死 9 脉冲恢复"；全部是固定位数循环，不会死等，但总线异常时可能读回错误数据；
- 源码注释称 `I2C_DELAY_TIME = 10` "约几微秒，保证 SCL 频率在 PCF8591 的 100kHz 以内"——实际由主频和编译结果决定（见步骤 4）。

---

## 二、源码解析

### 2.1 I2C.h（全文）

```c
#ifndef __I2C_H__
#define __I2C_H__

// I2C引脚：SCL接P2.0，SDA接P2.1（CT107D板载PCF8591）
#define I2C_SCL P20
#define I2C_SDA P21

void I2C_Start(void);
void I2C_Stop(void);
void I2C_SendByte(unsigned char Byte);
unsigned char I2C_ReceiveByte(void);
void I2C_SendAck(unsigned char AckBit);
unsigned char I2C_ReceiveAck(void);
#endif
```

### 2.2 I2C.c（全文）

```c
#include <STC15F2K60S2.H>
#include <intrins.h>
#include "I2C.h"

#define I2C_DELAY_TIME 10   // 约几微秒，保证SCL频率在PCF8591的100kHz以内

// 简单延时，满足I2C时序要求
static void I2C_Delay(unsigned char t){
	while(t--) _nop_();
}
void I2C_Start(void){
	I2C_SDA=1;
	I2C_SCL=1;
	I2C_Delay(I2C_DELAY_TIME);
	I2C_SDA=0;
	I2C_Delay(I2C_DELAY_TIME);
	I2C_SCL=0;
	I2C_Delay(I2C_DELAY_TIME);
}
void I2C_Stop(void){
	I2C_SDA=0;
	I2C_Delay(I2C_DELAY_TIME);
	I2C_SCL=1;
	I2C_Delay(I2C_DELAY_TIME);
	I2C_SDA=1;
	I2C_Delay(I2C_DELAY_TIME);
}
void I2C_SendByte(unsigned char Byte){
	unsigned char i;
	for(i=0;i<8;i++){
		I2C_SDA=Byte&(0x80>>i);
		I2C_Delay(I2C_DELAY_TIME);
		I2C_SCL=1;
		I2C_Delay(I2C_DELAY_TIME);
		I2C_SCL=0;
		I2C_Delay(I2C_DELAY_TIME);
	}
}
unsigned char I2C_ReceiveByte(void){
	unsigned char Byte=0x00;
	unsigned char i;
	I2C_SDA=1;
	for(i=0;i<8;i++){
		I2C_SCL=1;
		I2C_Delay(I2C_DELAY_TIME);
		if(I2C_SDA){
			Byte|=(0x80>>i);
		}
		I2C_SCL=0;
		I2C_Delay(I2C_DELAY_TIME);
	}
	return Byte;
}
void I2C_SendAck(unsigned char AckBit){
	I2C_SDA=AckBit;
	I2C_Delay(I2C_DELAY_TIME);
	I2C_SCL=1;
	I2C_Delay(I2C_DELAY_TIME);
	I2C_SCL=0;
	I2C_Delay(I2C_DELAY_TIME);
}
unsigned char I2C_ReceiveAck(void){
	unsigned char AckBit;
	I2C_SDA=1;
	I2C_Delay(I2C_DELAY_TIME);
	I2C_SCL=1;
	I2C_Delay(I2C_DELAY_TIME);
	AckBit=I2C_SDA;
	I2C_SCL=0;
	I2C_Delay(I2C_DELAY_TIME);
	return AckBit;
}
```

### 2.3 PCF8591.h（全文）

```c
#ifndef __PCF8591_H__
#define __PCF8591_H__

// PCF8591地址：A2~A0接地，写地址0x90，读地址0x91
#define PCF8591_ADDR_WRITE 0x90
#define PCF8591_ADDR_READ  0x91
#define PCF8591_CTRL_MASK  0x03  // 控制字节D1D0：通道号

#define PCF8591_CH_LIGHT 1   // 光敏电阻：通道1
#define PCF8591_CH_RB2   3   // 电位器Rb2：通道3
unsigned char PCF8591_GetError(void); // 0=最近一次通信正常，1=无应答
unsigned char PCF8591_Adc(unsigned char select);
#endif
```

### 2.4 PCF8591.c（全文）

```c
#include <STC15F2K60S2.H>
#include "I2C.h"
#include "PCF8591.h"

static unsigned char PCF8591_Error = 0; // 0=本次通信正常，1=本次通信有无应答(NACK)

// 读取最近一次ADC通信是否出错：0=正常，1=无应答
unsigned char PCF8591_GetError(void){
	return PCF8591_Error;
}

// 读取PCF8591指定通道的ADC值（0~255）
// select：通道号0~3。CT107D板：1=光敏电阻，3=电位器Rb2
unsigned char PCF8591_Adc(unsigned char select){
	unsigned char dat;
	PCF8591_Error = 0;
	// 1) 写器件地址 + 控制字节，选择ADC通道
	I2C_Start();
	I2C_SendByte(PCF8591_ADDR_WRITE); // 写地址：1001 000 0（A2~A0接地）
	if(I2C_ReceiveAck() != 0){       // 0=从机应答(ACK)，1=无应答(NACK)
		PCF8591_Error = 1;
		I2C_Stop();
		return 0;
	}
	I2C_SendByte(select & PCF8591_CTRL_MASK); // 控制字节：D5D4=00四路单端，D6=0禁止DAC，D1D0=通道号
	if(I2C_ReceiveAck() != 0){
		PCF8591_Error = 1;
		I2C_Stop();
		return 0;
	}
	// 2) 空读一次：读回的是上一次转换的旧结果，直接丢弃；本次读周期会启动所选通道的新转换
	I2C_Start();
	I2C_SendByte(PCF8591_ADDR_READ);  // 读地址：1001 000 1
	if(I2C_ReceiveAck() != 0){
		PCF8591_Error = 1;
		I2C_Stop();
		return 0;
	}
	I2C_ReceiveByte();               // 空读，丢弃旧值
	I2C_SendAck(1);                  // 主机发非应答(NACK)，结束本次读
	I2C_Stop();
	// 3) 再读一次：拿到刚刚转换完成的新结果
	I2C_Start();
	I2C_SendByte(PCF8591_ADDR_READ);
	if(I2C_ReceiveAck() != 0){
		PCF8591_Error = 1;
		I2C_Stop();
		return 0;
	}
	dat = I2C_ReceiveByte();         // 新转换结果
	I2C_SendAck(1);                  // 主机发非应答(NACK)，结束读取
	I2C_Stop();
	return dat;
}
```

八个设计点值得展开。

**① 软件 I²C 独立成层，PCF8591 只做器件协议。** `I2C.c/.h` 六个函数（Start / Stop / SendByte / ReceiveByte / SendAck / ReceiveAck）只依赖 `I2C_SCL`/`I2C_SDA` 两个宏（默认 `P20`/`P21`），不关心 PCF8591；`PCF8591.c` 通过 `I2C.h` 调用它们，只负责地址 0x90/0x91、控制字节、读节奏和错误标志。以后接 AT24C02 / OLED 等 I²C 器件可以复用同一个 `I2C.c/.h`。

**② 引脚宏集中在 `I2C.h`，没有 `Board.h`。** `I2C.h` 顶部 `#define I2C_SCL P20` / `#define I2C_SDA P21`，`I2C.c` 全部用宏名——换脚只改 `I2C.h` 两行，不必在每个函数里找 `P20`/`P21`；换到经典 51 时把头文件换成 `<REGX51.H>` 并把这俩宏改为 `P2_0`/`P2_1`（或自建 `sbit`）即可。和仓库 ADC / PWM / Timer1·50µs 走 `Board.h` 的约定仍不一致（不是板级配置头），但硬件绑定点已收敛到 `I2C.h` 两行宏。

**③ 延时不靠定时器，靠 `_nop_()` 空转。** `I2C_Delay(t)` 是 `while (t--) _nop_();`，`I2C_DELAY_TIME = 10`；每个数据位 3 段延时、ACK 位 2~3 段延时。好处是零定时器资源、任何工程都能直接跑；代价是 SCL 频率随主频/编译器变化、CPU 在通信期间空转（阻塞），且没有超时。STC15 是 1T 内核，这份延时是按 STC15 标定的；换到 12T 的 STC89C52，同一段循环约慢 12 倍（SCL 变慢，仍能通信但慢很多，需要减小 `I2C_DELAY_TIME` 重标）。

**④ `I2C_ReceiveAck()` 返回 0=ACK、1=NACK；`I2C_SendAck(1)` 是主机 NACK。** 命名容易看反：`ReceiveAck` 读从机拉低的位，0 表示从机应答；`SendAck(0)` 是主机 ACK（读多字节时用），`SendAck(1)` 是 NACK（读完最后一字节用）。源码两处读完都发 `I2C_SendAck(1)` 后 Stop——正确结束单字节读。

**⑤ 三步读法：写控制 → 空读丢弃 → 再读新值。** 第一步写地址/控制字节选中通道；第二步用重复 Start 读 0x91 并把第一个字节丢掉（它是上一次转换的旧值，同时启动新转换），发 NACK 后 Stop；第三步重新 Start 读 0x91，拿到的就是新转换结果。这是 PCF8591 "读周期触发转换、首字节为旧值" 特性的直接体现，**不能省略空读，也不能把第二次读的结果当旧值**。

**⑥ 错误处理：NACK 立即停、返回 0、置错误标志。** `PCF8591_Adc()` 在写地址、写控制字节、两次读地址这 4 个 ACK 检查点任一返回非 0，都 `PCF8591_Error = 1; I2C_Stop(); return 0;`；开头 `PCF8591_Error = 0` 清零。错误标志是 `static` 1B RAM，通过 `PCF8591_GetError()` 读取；`PCF8591_GetError()` 本身不做通信、不改标志。

**⑦ 返回 0 的二义性必须用错误标志消解。** `PCF8591_Adc()` 的返回类型是 `unsigned char`，没有 0xFFFF 之类哨兵；NACK 返回 0，真实采样值 0 也是 0。调用方必须按"先调用 `PCF8591_Adc()` → 再看 `PCF8591_GetError()`"使用：错误标志为 0 时返回值才有效。源码没有计数/重试；要重试在应用层做。

**⑧ 控制字节固定只选通道，不碰 DAC 与输入模式。** 控制字节直接写 `select & PCF8591_CTRL_MASK`（0x03）：D7=0、D6=0（禁止 DAC）、D5D4=00（四路单端）、D1D0=通道；因此本模块只支持 **4 路单端 ADC**，不能选差分/混合输入，也不能启用 DAC 输出；要 DAC 输出需另行把 D6 置 1 并写 D/A 寄存器（见扩展路线 5.2）。`select` 超范围被 `& PCF8591_CTRL_MASK`（0x03）截断也不报错，调用者要传 0~3。

---

## 三、怎么用：读光敏 / 电位器与错误判断

### 3.1 最小读取（读光敏电阻，带 NACK 检查）

```c
#include <STC15F2K60S2.H>
#include "PCF8591.h"

void main(void)
{
    unsigned char adc;

    while (1)
    {
        adc = PCF8591_Adc(PCF8591_CH_LIGHT);   /* 通道 1：光敏电阻（CT107D） */
        if (PCF8591_GetError() == 0)
        {
            /* 通信正常：adc = 0~255，对应 0~VREF（CT107D 通常 5V → 约 19.6mV/LSB） */
        }
        else
        {
            /* 无应答（NACK）：接线/上拉/地址检查；此时 adc 恒为 0，不能当采样值用 */
        }
    }
}
```

- 没有 `Init()`；`PCF8591_Adc()` 自己完成 Start/Stop 与通道选择；
- **一定要把 `PCF8591_GetError()` 放在 `PCF8591_Adc()` 之后立刻判断**（下一次读会清掉旧错误标志）；
- 读电位器 Rb2 用 `PCF8591_Adc(PCF8591_CH_RB2)`（通道 3）；其它通道直接传 0~2（或宏）。

### 3.2 电压换算与多次采样

```c
unsigned char raw = PCF8591_Adc(PCF8591_CH_RB2);
if (PCF8591_GetError() == 0)
{
    /* 8 位 ADC：电压(mV) ≈ raw * VREF(mV) / 255
       例：VREF = 5000mV，raw = 128 → 约 2510mV */
}
```

- `PCF8591` 是 8 位 ADC，分辨率 1/256（满量程 255 对应约 VREF）；公式里的系数按实际 VREF 与是否四舍五入调整；
- 读数会随电源/信号源噪声抖动，需要平稳数值时在应用层做均值/滑动滤波（多次 `PCF8591_Adc()` 累加），本模块不做滤波；
- 每次 `PCF8591_Adc()` 都是完整阻塞事务（约 6 字节 I²C 传输 + 3 次 Start/2 次 Stop），不要在中断或高频定时任务里调用，否则会撑爆时序。

### 3.3 让数值显示 / 上报

仓库暂无显示模块（`Seg.h` 由外部数码管模块提供）；要把读数送数码管/LED 显示，按各显示模块的接口传 `raw` 或换算后的电压值即可；要用 UART 上报，注意 UART 占 P3.0/P3.1 + Timer1，与 PCF8591（P2.0/P2.1，不占定时器）引脚/定时器不冲突，可同场（UART 代码与接线见 [UART README](../UART模块_P3.0P3.1_9600bps_11.0592MHz_中断收发/README.md)）。

### 3.4 硬件清单

| 部件 | 接法 |
|------|------|
| 主控 | STC15F2K60S2（CT107D 板；源码按 STC15 头文件与 1T 延时标定） |
| PCF8591 模块 | SCL → P2.0、SDA → P2.1、VCC/GND 接 5V/共地、A2~A0 接地；模拟输入接光敏电阻（AIN1）或电位器 Rb2（AIN3）等 |
| 上拉 | P2 内部弱上拉可工作；长线/可靠性优先时 SCL、SDA 各接 4.7k~10k 上拉到 VCC |

---

## 四、移植指南（怎么修改一下就能套用）

### 步骤 1：拷文件 + 确认芯片头文件 / 引脚

把 **`I2C.c/.h`、`PCF8591.c/.h` 四个文件**一起拖进工程（`PCF8591.c` 依赖 `I2C.h`），并确认：

- **STC15F2K60S2（CT107D 板）**：直接用 `<STC15F2K60S2.H>`，Keil C51 需安装 STC15 器件支持（`P20`/`P21` 位名由该头文件提供）；`_nop_()` 来自 `<intrins.h>`；
- **STC89C52 / AT89S52（仓库其它模块的默认芯片，`<REGX51.H>` / `<REGX52.H>`）**：把 `I2C.c` 和 `PCF8591.c` 里的 `#include <STC15F2K60S2.H>` 换成 `#include <REGX51.H>`（或 `REGX52.H`），并把 `I2C.h` 的 `#define I2C_SCL P20` / `#define I2C_SDA P21` 改成 `#define I2C_SCL P2_0` / `#define I2C_SDA P2_1`（或先 `sbit` 再让宏指向它）——`I2C.c` 已全部用宏名，无需逐处替换；`PCF8591.c` 其实没直接用到 STC15 寄存器（只用到 `unsigned char`），换头文件不影响逻辑；
- **12T 与 1T 的延时差异**：STC15 是 1T 内核，`I2C_DELAY_TIME = 10` 的 `_nop_()` 循环约几微秒；同样的循环在 12T 的 STC89C52 上约慢 12 倍，SCL 会降到只有几 kHz（仍能工作但很慢）——要么把 `I2C_DELAY_TIME` 减小（12T 下可试 1~2），要么按目标主频实测 SCL 频率后再定；
- 接线上 SCL→P2.0、SDA→P2.1，A2~A0 接地，VCC/GND 共地；若板子已有上拉可不加，否则建议加 4.7k~10k 上拉。

### 步骤 2：换 I²C 引脚 / 换器件地址

| 想改什么 | 改哪里 | 说明 |
|----------|--------|------|
| 换 I²C 引脚（P2.0/P2.1 → 其它脚） | `I2C.h` 顶部的 `I2C_SCL` / `I2C_SDA` 两行宏（默认 `P20` / `P21`） | **只改这两行即可**（`I2C.c` 全部使用宏名）；换到 P0 时外部必须加上拉排阻（开漏）；若换到 STC15 的其它端口，把宏值改成对应位名（如 `P30` 等）；若换到经典 51，同时把 `<STC15F2K60S2.H>` 换成 `<REGX51.H>` 并把宏值改成 `P2_0`/`P2_1` 之类的位名 |
| 换 PCF8591 从机地址（A2~A0 不接地） | `PCF8591.h` 的 `PCF8591_ADDR_WRITE` / `PCF8591_ADDR_READ` 两行宏（`PCF8591.c` 已用宏名） | 7 位地址 = `0x48 \| (A2<<2 \| A1<<1 \| A0)`；写字节 = `(addr << 1)`，读字节 = `(addr << 1) \| 1`；例如 A2A1A0=001 → `PCF8591_ADDR_WRITE` 改 `0x92`、`PCF8591_ADDR_READ` 改 `0x93`；只改这两行 |
| 换通道 / 换板子模拟输入 | `PCF8591.h` 的 `PCF8591_CH_LIGHT` / `PCF8591_CH_RB2`，或调用处直接传 0~3（`select & PCF8591_CTRL_MASK` 仍截到低 2 位） | 硬件 AIN0~AIN3 接什么由板子决定；本模块头文件的 1/3 是 CT107D 板约定；控制字节通道掩码为 `PCF8591_CTRL_MASK = 0x03` |
| 换上拉 / 改善波形 | 硬件上拉电阻、`I2C.c` 的 `I2C_DELAY_TIME` | 上拉小（4.7k）上升沿快、功耗大；长线/多器件建议 4.7k，短板载 10k 也可以 |

### 步骤 3：改软件 I²C 速度 / 时序

- **改 SCL 频率**：改 `I2C.c` 的 `#define I2C_DELAY_TIME 10`（延时次数）。源码注释称 10 次 `_nop_()` 把 SCL 控制在 PCF8591 的 **100kHz 上限**以内；
  - 想更慢：加大数值；想更快：减小数值，但**不得超过 PCF8591 的 100kHz 上限**；
  - 10 次 `_nop_()` 在 STC15 1T 下约几 µs，但具体 SCL 频率 = f(主频, `I2C_Delay` 编译后的指令数, 每 bit 的延时次数)：**换主频（如 11.0592 ↔ 12 ↔ 22.1184MHz）、换编译器/优化等级后必须重新用示波器或计算确认**，不要盲信注释；
  - 更精确的时序可改用定时器/延时函数，但本模块刻意不依赖定时器（不占 Timer0/1）。
- **不要**把 `I2C_Delay` 改成 `DelayMs()` 或大于毫秒级的等待——PCF8591 的 I²C 速率 100kHz 是上限，延时会拖慢整个读周期；
- 若通信不稳定：先查上拉和接线（SCL/SDA 是否接反、A2~A0 是否接地/地址是否匹配），再适当增大 `I2C_DELAY_TIME`（降低 SCL），并在示波器上确认 SCL/SDA 波形。

### 步骤 4：与其他模块的引脚 / 定时器冲突

| 模块 | 占用 | 是否冲突 | 让位方案 |
|------|------|----------|----------|
| **LED·16灯**（`LED模块_P0P2_低电平点亮`） | P0、P2 整口 | ❌ **硬冲突**（P2.0=SCL、P2.1=SDA 被 LED 占用） | 二选一；LED 换 2 灯版（P0.0/P0.3，[LED 2灯 README](../LED模块_P0.0P0.3_位掩码低电平点亮/README.md)）或缩成 P0 单口 8 颗；或改 `I2C.h` 的 `I2C_SCL`/`I2C_SDA` 两行宏把 I²C 换到空闲脚 |
| **LED·2灯** | P0.0、P0.3 | ✅ 不冲突 | 可同场 |
| **ADC0808** | P1.0~P1.7 + P2.4~P2.7 + Timer1·50µs | ✅ 引脚/定时器不冲突 | 可同场（P2.0/P2.1 不在 ADC 占用范围内）；但两者都是 ADC，功能重叠，按需选一个；ADC0808 需要 Timer1·50µs，PCF8591 不需要任何定时器 |
| **KEY·4键电平 / KEY·单键 / KEY·4键事件 / MatrixKey** | P1.4~P1.7 / P1.0 / P3.2~P3.5 / P1 整口 | ✅ 不冲突 | 可同场（PCF8591 不占 P1/P3） |
| **Counter** | P3.2/P3.3（INT0/INT1）+ `KEY.h` / `Seg.h` | ✅ 不冲突 | 可同场（PCF8591 不占 P3，INT0/INT1 无关） |
| **Music / PWM** | P3.7 + Timer0 / P3.0 + Timer0 | ✅ 不冲突 | 可同场（PCF8591 不占 P3，也不用 Timer0） |
| **UART** | P3.0/P3.1 + Timer1 | ✅ 不冲突 | 可同场（PCF8591 不占 P3，也不用 Timer1） |
| **Timer0 / Timer1 节拍模块、Delay** | Timer0 / Timer1 | ✅ 不冲突 | PCF8591 不占任何定时器/中断；只耗 CPU 做软件延时 |
| **STC15 vs 经典 51 头文件** | `<STC15F2K60S2.H>` vs `<REGX51.H>` | ⚠ 头文件/位名/延时不同 | 同工程若要同时用仓库其它 `REGX51.H` 模块，需按步骤 1 把 `I2C.c`/`PCF8591.c` 头文件换成 `REGX51.H` 并把 `I2C.h` 的 `I2C_SCL`/`I2C_SDA` 宏值从 `P20`/`P21` 改成 `P2_0`/`P2_1`；`P20/P21` 不能和 `REGX51.H` 直接混用（`REGX52.H` 无 `P20` 仅有 `P2_0` 等） |

### 步骤 5：EA / 中断 / 调用上下文

- 本模块**完全不用中断、不碰 EA**，不需要 `EA = 1`；即使 `EA = 0` 也能通信（纯查询位操作）；
- **只在主循环调用**：`PCF8591_Adc()` 全程阻塞（软件延时 + 固定字节传输），不要在定时器中断、串口中断等 ISR 里调用；和其它模块同场时注意它会让主循环停顿一段时间（SCL 100kHz 时 6 字节约 0.6ms 量级，加上 Start/Stop/延时，实际以实测为准），高频采样/按键扫描/数码管扫描要考虑这个阻塞；
- 多个上下文不要同时调用 `I2C_*` 或 `PCF8591_Adc()`：`I2C.c` 没有状态锁，`PCF8591_Error` 是全局单个标志——主循环和中断并发会拆坏时序/覆盖错误标志；若必须在中断里用 I²C，另做互斥或只在一处调用；
- `PCF8591_Error` 是 `static` 普通变量（非 `volatile`），只在调试器/`PCF8591_GetError()` 访问没问题；不要在中断里直接读写它。

### 步骤 6：换编译器

- `<STC15F2K60S2.H>` 与 `<intrins.h>` 是 Keil C51（STC 支持包）体系；SDCC 没有同名头文件：要换 `<8051.h>`/`<stdint.h>`、用 `__sbit`/`__sfr` 或让 `I2C.h` 的 `I2C_SCL`/`I2C_SDA` 指向自建位定义，`_nop_()` 改 `__asm nop`/`__nop()`（视版本）；
- `I2C.c` 的 `static void I2C_Delay(unsigned char t)` 与 `while(t--) _nop_();` 在 SDCC 下指令周期不同，需重新标定 `I2C_DELAY_TIME`；
- `PCF8591.c` 只用 `unsigned char`、`if`、`return`，无 Keil 专有语法（除头文件外）；`PCF8591_Error` 保持 `static` 即可；
- 12T 与 1T 差异同步骤 1：换编译器/芯片后第一件事是核对 SCL 频率是否 ≤100kHz（示波器或按指令周期计算）。

---

## 五、扩展路线（改哪里能得到什么）

### 5.1 加超时 / 重试 / 更明确的错误码

当前 `PCF8591_Error` 只有 0/1，且 `PCF8591_Adc()` 失败返回 0 没有区分是哪一步失败。要更健壮：

- 把错误码按失败步骤细分（如 1=写地址 NACK、2=控制字节 NACK、3=读地址 NACK）；
- 应用层重试 2~3 次（`for (i=0;i<3;i++) { v=PCF8591_Adc(ch); if(!PCF8591_GetError()) break; }`）；
- 加总线恢复：检测到异常后，在 SCL 上发 9 个脉冲 + Stop，让从机释放 SDA（需在 `I2C.c` 加 `I2C_Recover()`，本仓库未实现）；
- 需要非阻塞/超时的话，可把 `I2C_Delay` 换成定时器计数或状态机（要占 Timer2 或轮询时基，届时注意与现有 Timer0/Timer1 的冲突）。

### 5.2 启用 DAC 输出（PCF8591 的 D/A 通道）

本模块控制字节固定 D6=0（禁止 DAC），只采 ADC。PCF8591 自带 8 位 DAC（AOUT 脚）：把控制字节改成 `0x40 | (select & PCF8591_CTRL_MASK)`（D6=1 使能模拟输出，D5D4=00 单端，D1D0=通道），然后写一个字节到 PCF8591（地址 `PCF8591_ADDR_WRITE` = 0x90 + 数据字节）即可让 AOUT 输出对应电压；需要新增函数（如 `PCF8591_Dac(unsigned char val)`），放在 `PCF8591.c/.h` 并更新 README 即可。PCF8591 的 DAC 与 ADC 共用芯片，DAC 输出同时可作为 AIN 的参考/回读（按模块电路是否引出 AOUT 决定）。

### 5.3 多通道轮询与差分输入

- 4 路单端：循环 `select = 0..3` 每次调用 `PCF8591_Adc(select)` 即可；注意每个通道切换后第一次读都是新通道的新鲜值（空读已丢弃旧值）；
- 差分/混合输入：控制字节 D5D4 = 01（差分）/ 10（单端+差分混合）/ 11（差分混合），但通道选择与输入组合要按 PCF8591 数据手册修改控制字节；本模块当前把控制字节写死为 `select & PCF8591_CTRL_MASK`（0x03），不支持差分。

### 5.4 复用 `I2C.c/.h` 驱动其它 I²C 器件

`I2C.c/.h` 是通用软件 I²C（7 位地址、MSB 先行、阻塞、无超时）：可直接按同样"Start→SendByte(addrW)→ReceiveAck→…→Stop"模式写 AT24C02 EEPROM、0x3F/0x27 段码 LCD、I²C 传感器等驱动，只要器件地址、寄存器时序写在各自驱动里；注意它们共用 P2.0/P2.1 和同一套延时，同一时刻总线上可挂多个不同地址的 I²C 器件（上拉电阻共用一个即可）。

### 5.5 移到经典 STC89C52 / 更换引脚

按步骤 1 改头文件（`<REGX51.H>`）与位名（`P2_0`/`P2_1` 或自建 `sbit`），并按 12T 重新标定 `I2C_DELAY_TIME`；或者把 I²C 引脚换到其它空闲脚（见步骤 2），但 **P0 开漏需加上拉排阻**；换用 STC15 的其它端口时保留 `<STC15F2K60S2.H>` 的位名写法（如 `P30`/`P31`）。

### 5.6 连续采样 / 低通滤波

要平稳显示（如电位器电压、光照趋势），在主循环定时（例如每 50~100ms）调用一次 `PCF8591_Adc()`，对 4~8 次结果做滑动平均/一阶滤波；本模块无定时器，节拍可由 Timer0 节拍模块或 Timer1·1ms 差值提供（它们与 PCF8591 不冲突）。

---

## 六、资源占用

| 资源 | 占用情况 |
|------|----------|
| I/O | **P2.0 = SCL（输出）+ P2.1 = SDA（双向）** 共 2 个 I/O（STC89C52 DIP40 第 21、22 脚；STC15 封装引脚查手册）；引脚宏 `I2C_SCL`/`I2C_SDA` 在 `I2C.h`（默认 `P20`/`P21`，改两行即可换脚），无 `Board.h` 宏 |
| 定时器 | **不占用**（纯软件 `_nop_()` 延时，不配置 Timer0/Timer1/Timer2） |
| 中断 | **不占用**（不碰 EA，不需要 `EA = 1`，所有通信都是主循环查询式） |
| RAM | 约 **1B 静态**（`PCF8591_Error`）+ 少量局部（`dat`、I²C 的 `i`/`Byte` 等）；I2C.c 无静态变量 |
| ROM | 约 0.3~0.5KB（I2C 6 个函数 + PCF8591 2 个函数，视编译器优化） |
| CPU | 每次 `PCF8591_Adc()` 阻塞：3 次 Start、2 次 Stop、4 字节发送、2 字节接收，每位 3 段 `I2C_DELAY_TIME=10` 次 `_nop_()`；期间 CPU 空转；没有超时 |
| 采样能力 | 8 位 0~255，4 通道单端（AIN0~AIN3）；每次调用都重新选通道并触发新转换；无内部校准/滤波 |

与其他模块同时使用：本模块只占 **P2.0/P2.1**、不占定时器和中断。**与 LED·16灯（P2 整口）硬冲突**；与 LED·2灯（P0.0/P0.3）、ADC0808（P1 + P2.4~P2.7 + Timer1·50µs）、三版 KEY（P1/P3）、MatrixKey（P1 整口）、Counter（P3.2/P3.3）、Music（P3.7 + Timer0）、PWM（P3.0 + Timer0）、UART（P3.0/P3.1 + Timer1）、Timer0 / Timer1 节拍模块、Delay 都不冲突，可同场（与 PCF8591 同场时无需任何额外定时器）。需要换到经典 51 时注意头文件/位名/12T 延时差异（步骤 1 / 6）。

---

## 七、使用边界（防坑清单）

1. **先看 `PCF8591_GetError()` 再用返回值**：`PCF8591_Adc()` 在无应答时返回 0，而 0 也是合法采样值；错误标志在每次 `PCF8591_Adc()` 开头清零、只反映最近一次。正确顺序：`v = PCF8591_Adc(ch); if (PCF8591_GetError() == 0) { 用 v }`。不要只判断 `v == 0` 当出错。
2. **不是仓库默认的 STC89C52 / `<REGX51.H>` 体系**：`I2C.c` / `PCF8591.c` 直接包含 `<STC15F2K60S2.H>`，面向 STC15F2K60S2（CT107D 板），位名 `P20`/`P21`；在 STC89C52 工程里直接粘会编不过（没有 `P20`/`P21`），要改头文件并把 `I2C.h` 的 `I2C_SCL`/`I2C_SDA` 从 `P20`/`P21` 改为 `P2_0`/`P2_1`（或自建 `sbit`）（步骤 1 / 6），且 `I2C_DELAY_TIME` 在 12T 芯片上要减小重标（约慢 12 倍）。
3. **引脚宏在 `I2C.h`，仍无 `Board.h`**：`I2C_SCL`/`I2C_SDA` 两行宏（默认 `P20`/`P21`）就是硬件绑定点，`I2C.c` 全部写宏名——**换脚只改 `I2C.h` 这两行**；换到 P0 必须外接 4.7k~10k 上拉排阻；P2 内部弱上拉在短线/低速可用，长线或 100kHz 下建议外加 4.7k~10k 上拉；跨到经典 51 时还要改头文件与位名（`P2_0`/`P2_1` 或自建 `sbit`）。
4. **`select` 只取低 2 位**：`select & PCF8591_CTRL_MASK`（`PCF8591_CTRL_MASK = 0x03`），传 0~3；传 4~255 会被静默截断（4→0），不报错、不检查；`PCF8591_CH_LIGHT=1`（光敏）、`PCF8591_CH_RB2=3`（电位器 Rb2）是 CT107D 板约定，别的板子按实际 AIN 接线选通道；头文件宏只是通道号，不是自动识别。
5. **一次读包含"空读丢弃旧值"**：PCF8591 读周期第一个字节是上一次转换结果，源码用三步（写控制 → 空读丢弃 → 再读新值）解决；**不要删掉空读**（会读到旧值/其它通道值），也不要以为第 ② 步的读数是有效结果。第 ② 步结束有 Stop，第 ③ 步是全新的 Start，不是重复起始——按源码保留即可。
6. **全程阻塞、无超时、无时钟延展**：`PCF8591_Adc()` 在 SCL 100kHz 附近完成 6 字节左右传输 + 3 Start/2 Stop，时间约数百 µs~1ms 量级（取决于 SCL 频率与主频），期间 CPU 空转；不要放中断里、不要放在数码管动态扫描/按键消抖的关键实时路径；SCL 被从机拉低（时钟延展）或 SDA 卡死时，本模块不会等待/恢复，读回数据可能错误——长线/多器件系统要加上拉与总线恢复（5.1）。
7. **`I2C_DELAY_TIME = 10` 不是跨平台常数**：注释说"约几微秒、SCL≤100kHz"是针对 STC15 主频/Keil 优化说的；换晶振（11.0592/12/22.1184MHz）、换编译器、换芯片后必须重新核算/示波器确认 SCL 不超 PCF8591 的 100kHz 上限；`while (t--) _nop_()` 在 12T 单片机上约慢 12 倍。
8. **`I2C_ReceiveAck()` 返回 0=ACK、1=NACK；`I2C_SendAck(1)` = 主机 NACK**：不要把 `AckBit` 当成"1=应答"；读完最后一字节必须发 NACK（`I2C_SendAck(1)`）再 Stop，否则从机会继续占住 SDA；四个 NACK 检查点（写 `PCF8591_ADDR_WRITE`、写控制字节、两次 `PCF8591_ADDR_READ`）源码都查了，但**没有重试**，要重试在应用层做。
9. **NACK 时返回 0 前已发 Stop，总线空闲**：出错路径 `I2C_Stop()` 后返回，下一次调用会重新 Start；`PCF8591_Error` 只置 1 不清总线，若硬件上从机一直不响应（地址错/没接/没供电），每次调用都会失败并返回 0，不会卡死（没有等待循环，只有固定延时）。
10. **控制字节固定 D6=0（禁止 DAC）、D5D4=00（四路单端）**：本模块只能做 4 路单端 ADC，不支持差分/混合输入，也不会驱动 AOUT（DAC 输出高阻）；需要 DAC 或差分输入得改控制字节（扩展路线 5.2 / 5.3）。
11. **没有 `Init()`、没有 `volatile`、非可重入**：`PCF8591_Error` 是普通 `static` 全局错误标志；`I2C.c` 无状态、无锁，支持单主循环顺序调用，不支持主循环+中断并发调用；上电后可立即使用，不需要初始化序列（PCF8591 由写控制字节开始配置）。
12. **`PCF8591_Adc()` 与 `PCF8591_GetError()` 的调用顺序/时序**：`GetError()` 不做通信，随时可读，但读到的是**上次 `PCF8591_Adc()` 的结果**；下一次 `PCF8591_Adc()` 会先清零再执行——想在读完后保存错误状态就先保存/处理，别在两次 `Adc()` 之间才去判断；另外 `PCF8591.c` 包含 `<STC15F2K60S2.H>` 只是习惯，实际未直接用它寄存器，换头文件时两边一起改即可。

> **模块定位**：仓库里**第二个 ADC 模块**（第一个是并口 ADC0808），也是**第一个 I²C 器件驱动**和**第一个 STC15F2K60S2 专用模块**——它把软件 I²C 位时序（`I2C.c/.h`：Start/Stop/SendByte/ReceiveByte/SendAck/ReceiveAck，`I2C.h` 的 `I2C_SCL`/`I2C_SDA` 默认 P2.0=SCL / P2.1=SDA）与 PCF8591 器件协议（`PCF8591.c/.h`：`PCF8591_ADDR_WRITE`/`PCF8591_ADDR_READ` 默认 0x90/0x91、`select & PCF8591_CTRL_MASK` 选通道、写→空读丢弃→再读新值、NACK 错误标志）分成两层；不占定时器、不占中断，靠 `_nop_()` 延时，**只占 P2.0/P2.1 两个脚和一个错误标志**。它的三个诚实边界：**STC15 头文件/位名与仓库其它经典 51 模块不同**、**`PCF8591_Adc()` 失败返回 0 必须配 `PCF8591_GetError()` 判断**、**与 LED·16灯 在 P2.0/P2.1 硬冲突**——加 I²C 器件之前先把 P2 的主人和芯片头文件统一好。
