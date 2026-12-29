# DS18B20模块_CT107D_P1.4_单总线测温

DS18B20 单总线数字温度传感器模块（服务层 + 自带单总线硬件层）：**单总线数据线 DQ 接 P1.4**（`OneWire.h` 的 `ONEWIRE_DQ` 宏 = `P14`，CT107D 板载 DS18B20）；`OneWire.c/.h` 提供通用单总线软件时序（复位 / 写位 / 读位 / 写字节 / 读字节，**5 个固定软件延时均按 STC15 @11.0592MHz 标定**）；`DS18B20.c/.h` 在其上实现测温：`DS18B20_Convert()` 发 **Skip ROM(0xCC) + Convert T(0x44)** 启动转换后立即返回；`DS18B20_Read()` 发 **Skip ROM(0xCC) + Read Scratchpad(0xBE)** 读 Scratchpad 前两字节（LSB/MSB），按**有符号 16 位原始值 ÷ 16.0** 返回 `float` 温度（°C，分辨率 0.0625°C，范围 -55~+125°C）。**不占定时器、不占中断**，全靠 `_nop_()` 软件延时；**`DS18B20_Read()` 不启动转换、也不等 750ms**——必须先 `Convert()`，应用层等够转换时间（默认 12 位 ≥ 750ms）再 `Read()`。

> ⚠ **五个必读注意点**：
> 1. **本模块是真实单片机平台（STC15F2K60S2 / CT107D 实板），且延时按 11.0592MHz 标定**：`OneWire.c` / `DS18B20.c` 直接 `#include <STC15F2K60S2.H>`（`OneWire.c` 还 `#include "intrins.h"`），位名用 `P14`；`OneWire.c` 的 **5 个 Delay 函数注释全是 `//@11.0592MHz`**（STC15 1T 内核的软件循环延时）——**换晶振（12MHz 等）或换 12T 的 STC89C52 时，同样循环的时长会变（12T 约慢 12 倍），单总线时序会直接失效**，必须用 STC-ISP 延时生成/实测重新标定这 5 个函数（或改用定时器延时）。仓库其它模块使用 `<REGX51.H>` / `<REGX52.H>` / `Board.h`，是**仿真平台**（STC89C52/AT89S52）代码——**两套平台不在同一运行环境，不混用、不做跨平台冲突对比**；只有跨平台迁移到经典 51 仿真时才需换头文件、把 `ONEWIRE_DQ` 从 `P14` 改成 `P1_4`（或自建 `sbit`）并重标延时（见步骤 1 / 3 / 6）。
> 2. **`DS18B20_Convert()` 与 `DS18B20_Read()` 是分开的两步，中间必须等转换完成**：`Convert()` 只发 0xCC + 0x44 就返回，**不等转换**；`Read()` 只发 0xCC + 0xBE 读 Scratchpad，**不启动转换、也不等待**。DS18B20 上电默认 12 位分辨率，转换最长 **750ms**（9/10/11 位分别为 93.75/187.5/375ms）；不等就 `Read()` 读到的是上一次结果（上电默认寄存器值是 **+85.0°C / 0x0550**）。典型流程：先 `DS18B20_Convert();`，在应用层等 ≥750ms（**用实板工程自己的定时器/软件延时/状态机，不用仿真平台的 Delay/Timer 模块**），再 `DS18B20_Read();`——DS18B20 驱动本身**不用定时器/中断、不碰 EA**。
> 3. **没有应答/CRC 错误检查，读回值必须应用层判断**：`OneWire_Init()` 返回采样到的 DQ 电平（**0 = 有 presence 应答，1 = 无应答**），但 `DS18B20.c` 两次调用都**丢弃了返回值**；`DS18B20_Read()` **不校验 CRC、只读前 2 字节**。传感器没接/接错/掉线时总线被上拉拉高，`OneWire_ReceiveByte()` 读到全 1，原始值 `0xFFFF` = -1 → 返回 **-0.0625°C**；未转换或上电时则是 **85.0°C**；这些都不是报错。应用层要按合理范围（-55~+125°C）或连续异常值判断，**别把异常值直接当温度显示/控制**。只支持**单个传感器**（Skip ROM 0xCC 不寻址，总线上挂多个会冲突）。
> 4. **`DS18B20_Read()` 返回 `float`，会引入 C51 浮点库**：`temp = (TMSB<<8) | TLSB; T = temp / 16.0;` 在 8051 上会链接 Keil C51 浮点运算/除法库，**ROM 会明显增加（约 1KB 量级，视编译器与优化）**；模块本身 0B 静态 RAM，局部 `TLSB/TMSB`、`int temp`、`float T` 约 8B 栈/寄存器开销。对 Flash 敏感可用整数 `temp`（0.0625°C/LSB）显示或自行换算；需要打印/比较 `float` 时注意 Keil 的浮点支持选项。
> 5. **引脚只占真实平台的 P1.4**：`OneWire.h` 的 `ONEWIRE_DQ` 是一行宏（默认 `P14` = **P1.4**，改这一行即可换脚，但跨平台到经典 51 还要换头文件/位名）。在真实单片机平台（STC15F2K60S2 / CT107D 实板）内，本模块与 **PCF8591（P2.0/P2.1 软件 I²C）互不冲突、可同场**；不占任何定时器/中断。仓库其余模块（ADC0808、KEY、MatrixKey、LED、Music、PWM、UART、Counter、Timer0/Timer1、Delay）是 `<REGX51.H>` / `<REGX52.H>` 的**仿真平台代码**，与本模块不在同一运行环境，**不列跨平台冲突/共存对比**。单总线 DQ 必须上拉到 VCC（典型 4.7k~10k；CT107D 板载通常已有，自行接线/模块无上拉时必须外加）。
>
> 配套文章：[51单片机DS18B20_单总线测温_CT107D_P1.4模块的设计与实现（CSDN）](https://blog.csdn.net/2503_93333717/article/details/173256349)

## 模块信息

| 项目 | 说明 |
|------|------|
| 对外接口 | `void DS18B20_Convert(void)` —— 复位 + 发 `DS18B20_CMD_SKIP_ROM`(0xCC) + `DS18B20_CMD_CONVERT_T`(0x44) 启动温度转换，**立即返回、不等转换**；`float DS18B20_Read(void)` —— 复位 + 发 0xCC + `DS18B20_CMD_READ_SCRATCHPAD`(0xBE)，读 Scratchpad 第 1、2 字节（温度 LSB、MSB），按有符号 16 位 ÷ 16.0 返回 °C。底层 `OneWire.h` 另暴露 5 个通用单总线接口：`OneWire_Init()`（返回 0=有应答 / 1=无应答）、`OneWire_SendBit` / `OneWire_ReceiveBit` / `OneWire_SendByte` / `OneWire_ReceiveByte`（字节 LSB 先行）；**无 `Init()`** |
| 占用引脚 | **P1.4 = DQ（单总线数据线，1 个 I/O）**：`OneWire.h` 顶部 `#define ONEWIRE_DQ P14`（`P14` 是 STC15 头文件的位名；STC89C52 DIP40 对应第 5 脚，STC15 封装引脚以数据手册为准）；单总线需 **4.7k~10k 上拉到 VCC**（CT107D 板载通常已有，自接/模块无上拉时务必外加）；换脚只改 `ONEWIRE_DQ` 一行宏 |
| 占用片上资源 | **不占定时器 / 不占中断**；**0B 静态 RAM**（无 `static` 变量；局部 `TLSB`/`TMSB` 2B + `int temp` 2B + `float T` 4B ≈ 8B 栈/寄存器）；ROM 约 0.5~1KB+（5 个软件延时 + OneWire/DS18B20 逻辑 + **Keil C51 浮点库**，视编译器优化）；CPU：`Convert()`/`Read()` 全程阻塞（复位 + 字节收发 + 延时约数 ms），***750ms 转换等待由应用层负责*** |
| 依赖 | **`<STC15F2K60S2.H>`**（STC15 头文件，提供 `P14` 位名；`OneWire.c` 另含 `"intrins.h"` 的 `_nop_()`）+ 同目录 `OneWire.h`（`ONEWIRE_DQ` 引脚宏）/ `DS18B20.h`（命令宏 `DS18B20_CMD_SKIP_ROM`/`DS18B20_CMD_CONVERT_T`/`DS18B20_CMD_READ_SCRATCHPAD`）；不依赖 `Timer*` / `Board.h` / 其它模块；**驱动不占定时器/中断，750ms 转换等待由实板应用层自行实现** |
| 前置条件 | ① 无 `Init()`，`DS18B20_Convert()` / `DS18B20_Read()` 内部自己发复位；② **先 `DS18B20_Convert()`，等 ≥750ms（默认 12 位），再 `DS18B20_Read()`**；③ DQ 接 P1.4 并上拉 4.7k~10k；④ 单总线只有 1 个 DS18B20（Skip ROM 0xCC 不寻址）；⑤ 读回 `float` 由应用层做范围/异常判断；⑥ 只能在主循环调用（阻塞、非可重入） |
| 器件 / 协议 | DS18B20：1-Wire 单总线数字温度传感器；**复位**：主机拉低 500µs → 释放 → 70µs 采样应答（0=存在）→ 再等 500µs；**写位**：拉低 10µs → 输出位 → 保持 50µs → 释放；**读位**：拉低 5µs → 释放 → 5µs 后采样 → 等 50µs；字节 LSB 先行；真实时隙宽度由 `OneWire.c` 5 个 `@11.0592MHz` 软件延时决定 |
| 命令宏 | `DS18B20_CMD_SKIP_ROM = 0xCC`（跳过 ROM，单传感器专用）、`DS18B20_CMD_CONVERT_T = 0x44`（启动温度转换）、`DS18B20_CMD_READ_SCRATCHPAD = 0xBE`（读 Scratchpad，本模块只读前 2 字节 LSB/MSB） |
| 测温范围 / 精度 | 原始数据为 16 位有符号（高字节 MSB 在前、低字节 LSB 在后，两字节小端）：温度(°C) = `raw / 16.0`，**分辨率 0.0625°C/LSB**，范围 **-55~+125°C**；只读 Scratchpad 前 2 字节，不读配置寄存器/CRC/剩余 7 字节；未配置分辨率时上电默认 12 位（转换最长 750ms），未转换时寄存器默认 +85.0°C（0x0550） |

配套模块：本模块**不硬依赖仓库其它模块**；同属真实单片机平台（STC15F2K60S2 / CT107D 实板）的 [ADC模块_PCF8591_P2.0SCL_P2.1SDA_I2C_8位采样](../ADC模块_PCF8591_P2.0SCL_P2.1SDA_I2C_8位采样/README.md) 可与本模块同场（PCF8591 占 P2.0/P2.1，DS18B20 占 P1.4，互不重叠；两者都不占定时器/中断）。仓库其它 REGX51.H / REGX52.H 模块（Delay、Timer0/Timer1、KEY、LED、Music、PWM、UART、Counter、MatrixKey、ADC0808 等）属于**仿真平台**，与本模块不在同一运行环境，不比较跨平台引脚/定时器冲突、不做同场组合；750ms 转换等待由实板应用层自己实现（实板定时器/软件延时/状态机）。

---

## 一、接线、单总线时隙与测温流程

### 1.1 接线（CT107D 板 / 自接 DS18B20）

| DS18B20 引脚 | 接法 | 说明 |
|--------------|------|------|
| **DQ** | **P1.4**（`OneWire.h` 的 `ONEWIRE_DQ` = `P14`） | 单总线数据线，开漏/准双向；**必须上拉到 VCC**（4.7k~10k；CT107D 板载通常已有，自接/模块无上拉时外加） |
| VDD | +5V（或 3.0~5.5V） | 与单片机共地；寄生供电模式本模块未使用（按外部 VDD 接法） |
| GND | GND | 与单片机共地 |

- 单总线只有 **DQ 一根信号线**（外加 VDD/GND）；`OneWire.h` 里只有一行引脚宏 `#define ONEWIRE_DQ P14`，换脚改这一行即可（换到 P0 时要加上拉排阻；换到经典 51 还要把 `P14` 改成 `P1_4` 或自建 `sbit`）；
- 真实单片机平台（CT107D 实板）上 P1.4 接 DS18B20、P2.0/P2.1 接 PCF8591，两者互不冲突；仓库其它用到 P1 的模块（ADC0808、KEY·4键电平、MatrixKey）是 REGX51.H 仿真平台代码，不在同一环境、不比较冲突。若在 CT107D 实板上自行扩展，注意 P1.4 已被 DS18B20 占用。

### 1.2 单总线基本时隙（`OneWire.c` 的软件延时）

`OneWire.c` 用 5 个固定软件延时函数拼出 1-Wire 时隙（全部注释 `//@11.0592MHz`，针对 STC15 1T 内核）：

| 函数 | 延时标称 | 用在哪 |
|------|----------|--------|
| `Delay500us()` | 500µs | 复位：拉低 500µs、复位结束再等 500µs |
| `Delay70us()` | 70µs | 复位：释放后 70µs 采样从机应答脉冲 |
| `Delay50us()` | 50µs | 写位 / 读位时隙的后半段保持 |
| `Delay10us()` | 10µs | 写位：拉低 10µs 后输出数据位 |
| `Delay5us()` | 5µs | 读位：拉低 5µs 后释放、再等 5µs 采样 |

```text
OneWire_Init():   DQ=1 → DQ=0 → Delay500us → DQ=1 → Delay70us → 读 DQ（应答位，0=有器件）
                  → Delay500us → 返回采样值（0=有应答，1=无应答）
OneWire_SendBit:  DQ=0 → Delay10us → DQ=Bit → Delay50us → DQ=1
OneWire_ReceiveBit: DQ=0 → Delay5us → DQ=1 → Delay5us → 读 DQ → Delay50us → 返回
OneWire_SendByte/ReceiveByte: 8 位循环，LSB 先行（0x01<<i）
```

- 复位时序：主机拉低 ≥480µs（源码 500µs）→ 释放 → 从机若存在会在 15~60µs 内拉低应答 → 主机 70µs 时采样到 0 → 再等 500µs 完成复位；**返回值 0 表示有 DS18B20 应答，1 表示没有**；
- 写时隙：拉低 10µs 后在时隙内输出 0/1，保持 50µs 再释放；读时隙：拉低 5µs 释放，5µs 后采样，再等 50µs 结束；
- 所有延时的实际长度由主频、编译器生成的指令周期决定——**源码只对 STC15 @11.0592MHz 标定**；换 12MHz（偏差约 8.5%）已可能越出 DS18B20 时隙容差，换 12T 的 STC89C52 则慢约 12 倍、完全不能通信，必须重新生成/标定。

### 1.3 DS18B20 命令与测温流程

| 命令 | 宏（DS18B20.h） | 值 | 作用 |
|------|-----------------|----|------|
| Skip ROM | `DS18B20_CMD_SKIP_ROM` | `0xCC` | 跳过 64 位 ROM 匹配（**单传感器专用**；多传感器需 Search/Match ROM，本模块不支持） |
| Convert T | `DS18B20_CMD_CONVERT_T` | `0x44` | 启动一次温度转换（随后需等待转换完成） |
| Read Scratchpad | `DS18B20_CMD_READ_SCRATCHPAD` | `0xBE` | 读 9 字节 Scratchpad；本模块只读前 2 字节（温度 LSB、MSB） |

```text
典型流程（必须分两步，中间等够转换时间）：
① DS18B20_Convert():  OneWire_Init() → 0xCC → 0x44 → 立即返回
② 应用层等待：≥750ms（默认 12 位分辨率最长 750ms；9/10/11 位分别 ≥93.75/187.5/375ms）——用实板工程自己的定时器/软件延时/状态机
③ DS18B20_Read():     OneWire_Init() → 0xCC → 0xBE → 读 LSB → 读 MSB
                       raw = (MSB << 8) | LSB（有符号 16 位）
                       T = raw / 16.0   （°C，分辨率 0.0625°C/LSB）
```

温度原始值换算示例（16 位有符号二补码）：

| MSB | LSB | raw（有符号） | `raw / 16.0` | 含义 |
|-----|-----|---------------|--------------|------|
| `0x07` | `0xD0` | +2000 | **+125.0°C** | 量程上限 |
| `0x01` | `0x91` | +401 | **+25.0625°C** | 室温附近 |
| `0x00` | `0x00` | 0 | **0.0°C** | 0°C |
| `0xFF` | `0x5E` | -162 | **-10.125°C** | 零下 |
| `0xFC` | `0x90` | -880 | **-55.0°C** | 量程下限 |
| `0x05` | `0x50` | +1360 | **+85.0°C** | 上电默认寄存器值（未转换时常见） |
| `0xFF` | `0xFF` | -1 | **-0.0625°C** | 总线全 1（无器件/掉线时常见） |

- **`DS18B20_Convert()` 不等转换**、**`DS18B20_Read()` 不启动转换也不等**：这是本模块最需要记住的分工；
- `DS18B20_Read()` 只读 Scratchpad 前 2 字节：不读 TH/TL 报警阈值与配置字节（第 3~5 字节），也不读 CRC（第 9 字节），所以**没有数据校验**；
- 上电默认分辨率 12 位，转换时间最长 750ms；本模块没有写配置寄存器的函数，分辨率保持默认 12 位（除非别的代码改了配置寄存器）；
- 上电后/未执行 Convert 时寄存器默认值是 **+85.0°C（0x0550）**，`Read()` 会老老实实返回 85.0——看到这个值先检查是不是漏了 Convert 或等待时间不够。

### 1.4 源码延时与主频依赖

`OneWire.c` 顶部 5 个 `static` 延时函数是 STC-ISP 风格生成的固定循环（`unsigned char i, j` 空循环 + `_nop_()`），**注释全部标 `//@11.0592MHz`**：

- STC15F2K60S2 是 **1T 内核**（一个机器周期 ≈ 一个时钟周期，无 12 分频）；这些循环在 11.0592MHz 下的设计值就是注释里的 5/10/50/70/500µs；
- 换 **12MHz 晶振**：同样循环约变长/变短约 8.5%，500µs 变约 541µs、5µs 变约 5.4µs 等，虽然 1-Wire 对复位/读写时隙有一定容差，但源码只按 11.0592MHz 标定，**换晶振应重算**；
- 换 **STC89C52 / AT89S52（12T，12 个时钟一个机器周期）**：同样晶振下循环耗时约是 STC15 的 **12 倍**（500µs→约 6ms、70µs→约 0.84ms、10µs→约 120µs、5µs→约 60µs），1-Wire 时隙完全被破坏，**必须用 STC-ISP 延时生成器按目标芯片/主频/12T 重新生成这 5 个函数**（或改用定时器产生 µs 延时，本模块未实现）；
- 延时函数是 `static`（只在 `OneWire.c` 内可见），改时长直接改这些循环体/初值。

---

## 二、源码解析

### 2.1 OneWire.h（全文）

```c
#ifndef __ONEWIRE_H__
#define __ONEWIRE_H__

// 单总线数据线DQ：接P1.4（CT107D板载DS18B20）
#define ONEWIRE_DQ P14

unsigned char OneWire_Init(void);
void OneWire_SendBit(unsigned char Bit);
unsigned char OneWire_ReceiveBit(void);
void OneWire_SendByte(unsigned char Byte);
unsigned char OneWire_ReceiveByte(void);
#endif
```

### 2.2 OneWire.c（全文）

```c
#include <STC15F2K60S2.H>
#include "intrins.h"
#include "OneWire.h"
static void Delay500us()		//@11.0592MHz
{
	unsigned char i, j;
	_nop_();
	_nop_();
	i = 6;
	j = 93;
	do
	{
		while (--j);
	} while (--i);
}
static void Delay70us()		//@11.0592MHz
{
	unsigned char i, j;

	_nop_();
	_nop_();
	i = 1;
	j = 189;
	do
	{
		while (--j);
	} while (--i);
}
static void Delay10us()		//@11.0592MHz
{
	unsigned char i;

	_nop_();
	i = 25;
	while (--i);
}
static void Delay50us()		//@11.0592MHz
{
	unsigned char i, j;

	_nop_();
	i = 1;
	j = 134;
	do
	{
		while (--j);
	} while (--i);
}
static void Delay5us()		//@11.0592MHz
{
	unsigned char i;

	_nop_();
	i = 11;
	while (--i);
}
unsigned char OneWire_Init(void){
	unsigned char AckBit;
	ONEWIRE_DQ=1;
	ONEWIRE_DQ=0;
	Delay500us();	
	ONEWIRE_DQ=1;
	Delay70us();
	AckBit=ONEWIRE_DQ;
	Delay500us();	
	return AckBit;
}
void OneWire_SendBit(unsigned char Bit){
	ONEWIRE_DQ=0;
	Delay10us();
	ONEWIRE_DQ=Bit;
	Delay50us();
	ONEWIRE_DQ=1;
}
unsigned char OneWire_ReceiveBit(void){
	unsigned char Bit;
	ONEWIRE_DQ=0;
	Delay5us();
	ONEWIRE_DQ=1;
	Delay5us();
	Bit=ONEWIRE_DQ;
	Delay50us();
	return Bit;
}
void OneWire_SendByte(unsigned char Byte){
	unsigned char i;
	for(i=0;i<8;i++){
	OneWire_SendBit(Byte&(0x01<<i));
	}
}
unsigned char OneWire_ReceiveByte(void){
	unsigned char i;
	unsigned char Byte=0x00;
	for(i=0;i<8;i++){
	if(OneWire_ReceiveBit()){
		Byte|=(0x01<<i);
	}
	}
	return Byte;
}
```

### 2.3 DS18B20.h（全文）

```c
#ifndef __DS18B20_H__
#define __DS18B20_H__

// DS18B20单总线命令
#define DS18B20_CMD_SKIP_ROM       0xCC
#define DS18B20_CMD_CONVERT_T      0x44
#define DS18B20_CMD_READ_SCRATCHPAD 0xBE

void DS18B20_Convert(void);
float DS18B20_Read(void);
#endif
```

### 2.4 DS18B20.c（全文）

```c
#include <STC15F2K60S2.H>
#include "OneWire.h"
#include "DS18B20.h"
void DS18B20_Convert(void){
	OneWire_Init();
	OneWire_SendByte(DS18B20_CMD_SKIP_ROM);
	OneWire_SendByte(DS18B20_CMD_CONVERT_T);
}
float DS18B20_Read(void){
	unsigned char TLSB,TMSB;
	int temp;
	float T;
	OneWire_Init();
	OneWire_SendByte(DS18B20_CMD_SKIP_ROM);
	OneWire_SendByte(DS18B20_CMD_READ_SCRATCHPAD);
	TLSB=OneWire_ReceiveByte();
	TMSB=OneWire_ReceiveByte();
	temp=(TMSB<<8)|TLSB;
	T=temp/16.0;
	return T;
}
```

八个设计点值得展开。

**① 两层拆分：`OneWire.c/.h` 单总线时序层 + `DS18B20.c/.h` 器件协议层。** `OneWire` 五个函数只依赖 `ONEWIRE_DQ` 和 5 个延时，不关心 DS18B20 命令，理论上可给其它 1-Wire 器件复用；`DS18B20.c` 只负责 0xCC/0x44/0xBE 三个命令、两字节温度读取与换算。和 PCF8591 的 `I2C.c/.h + PCF8591.c/.h` 是同一套"通用总线层 + 器件层"组织方式。

**② 引脚宏收敛在 `OneWire.h` 一行。** `#define ONEWIRE_DQ P14` 是唯一硬件绑定点，`OneWire.c` 全部使用 `ONEWIRE_DQ`；换脚只改这一行宏。但 `P14` 是 STC15 头文件（`<STC15F2K60S2.H>`）的位名，和仓库经典 51 的 `<REGX51.H>`（`P1_4`）不同名——换经典 51 时这一行要改成 `P1_4` 或自建 `sbit`；仍没有走 `Board.h`。

**③ 五个软件延时按 STC15 @11.0592MHz 硬编码，纯阻塞不占定时器。** `Delay500us / Delay70us / Delay10us / Delay50us / Delay5us` 是 `static` 固定循环（`_nop_()` + 空循环），把 1-Wire 的 500µs/70µs/10µs/50µs/5µs 时隙拼出来，不配置任何定时器；好处是零资源依赖，代价是**完全绑死主频与内核**（STC15 1T @11.0592MHz），换晶振/换 12T 芯片必须重新标定，且 `Convert()`/`Read()` 调用期间 CPU 全程阻塞。

**④ 复位时序返回应答位，但 DS18B20.c 丢掉了它。** `OneWire_Init()` 拉低 500µs → 释放 → 70µs 后读 DQ（0=从机拉低应答，1=无应答）→ 等 500µs 后返回采样值。单独用 OneWire 层时可以用返回值判断传感器是否存在；但 `DS18B20_Convert()` / `DS18B20_Read()` 直接忽略它继续发命令——**没有"传感器不在"的错误标志**，读回值只能靠应用层判断。

**⑤ 写/读时隙结构：写 10µs 后送位、读 5µs 后采样，字节 LSB 先行。** `OneWire_SendBit()`：拉低 10µs → `ONEWIRE_DQ = Bit` → 保持 50µs → 释放；`OneWire_ReceiveBit()`：拉低 5µs → 释放 → 等 5µs 采样 → 再等 50µs；`SendByte`/`ReceiveByte` 都是 `for(i=0;i<8;i++)` 用 `0x01<<i` 位掩码（`SendByte` 传 `Byte & (0x01<<i)`，`ReceiveByte` 用 `Byte |= (0x01<<i)`）——**LSB 先行**，符合 DS18B20 1-Wire 低位先行的要求。

**⑥ 命令字节收在 `DS18B20.h` 三个宏。** `DS18B20_CMD_SKIP_ROM 0xCC`、`DS18B20_CMD_CONVERT_T 0x44`、`DS18B20_CMD_READ_SCRATCHPAD 0xBE`；`DS18B20.c` 不再出现魔法数字，改命令/查协议只需看头文件。命令用 `Skip ROM` 而不是 `Match ROM`：**总线上只能挂 1 个 DS18B20**。

**⑦ Convert 与 Read 分离，Read 只读前两字节。** `DS18B20_Convert()` 只发 `0xCC` + `0x44`，不等转换；`DS18B20_Read()` 只发 `0xCC` + `0xBE` 后连续 `OneWire_ReceiveByte()` 两次（TLSB、TMSB），不读 Scratchpad 剩余 7 字节（TH/TL/配置/保留/CRC），也不发复位结束（下一次调用开头会重新复位）；**转换等待 750ms 由实板应用层用自备定时器/软件延时/状态机完成**。

**⑧ 温度换算用有符号 16 位整数 + `float` 除法。** `temp = (TMSB << 8) | TLSB;` 把两字节拼成 16 位有符号原始值（C51 的 `int` 为 16 位；负温度如 0xFF5E → -162），`T = temp / 16.0;` 得到 °C（0.0625°C/LSB）。**代价是 `float` 除法会链接 C51 浮点库**，ROM 比整数版本大；另外 `temp` 只用了前两字节，没有 CRC/应答校验，读到全 1（0xFFFF → -0.0625°C）或未转换默认值（+85.0°C）时也不会报错。

---

## 三、怎么用：Convert → 等待 → Read

### 3.1 最小测温（驱动调用顺序；750ms 等待由实板应用层实现）

```c
#include <STC15F2K60S2.H>
#include "DS18B20.h"

void main(void)
{
    float t;

    while (1)
    {
        DS18B20_Convert();      /* 发 0xCC + 0x44，启动转换，立即返回 */
        /* 等待 ≥750ms（默认 12 位转换时间）：
           在实板工程里用你自己的定时器 / 软件延时 / 状态机完成；
           本驱动本身不占定时器/中断，也不依赖仿真平台的 Delay/Timer 模块 */
        t = DS18B20_Read();     /* 发 0xCC + 0xBE，读 LSB/MSB，返回 float °C */
        /* t 正常范围 -55.0 ~ +125.0；85.0 / -0.0625 等异常值要应用层判断 */
    }
}
```

- **DS18B20 驱动本身不调用定时器、不碰 EA**；`Convert()` 与 `Read()` 都是查询式阻塞单总线操作；
- **750ms 等待由实板应用层实现**：可用实板工程自己的定时器、软件延时或非阻塞状态机；仓库的 `Delay` / `Timer0` / `Timer1` 模块是 `<REGX51.H>` 仿真平台代码，不在 STC15 实板工程里直接混用；
- `DS18B20_Convert()` 与 `DS18B20_Read()` 各自约 1~3ms 的阻塞单总线延时（复位 500+70+500µs + 两个字节收发），不要放中断里；750ms 阻塞等待期间主循环会停摆，需要边等边干别的就改成非阻塞状态机（扩展路线 5.1）。

### 3.2 异常值判断与简单滤波

```c
#define TEMP_MIN  (-55.0f)
#define TEMP_MAX  (125.0f)

float t = DS18B20_Read();
if (t >= TEMP_MIN && t <= TEMP_MAX)
{
    /* 合理范围：可以使用（按需做滑动平均/一阶滤波） */
}
else
{
    /* 超范围：接线/上拉/传感器异常，或刚上电/未转换（如 85.0°C 在范围内需额外判断！） */
}
```

- **85.0°C 在 -55~+125 范围内**，只靠范围判断拦不住"没转换就 Read"——要确认流程是 `Convert → 等够 → Read`，或把 85.0 当作上电/未转换的可疑值（真实环境达到 85°C 时才不是异常）；
- 无传感器/掉线读到全 1 → `0xFFFF` → `-0.0625°C`（在范围内，同样是可疑值）；更稳妥的做法：多次采样做中值/均值，或改用扩展路线 5.2 的 CRC 校验；
- 需要 0.1°C 显示且不想用浮点库：直接用整数 `raw × 625 / 10000` 或 `raw / 16` 与 `(raw % 16) * 625` 自行换算。

### 3.3 显示 / 上报

- 仓库暂无显示模块（`Seg.h` 由外部数码管模块提供）；把 `t` 换算成显示格式即可；
- 串口上报：实板工程用自己的 STC15 串口驱动上报；仓库 UART 模块是 `<REGX51.H>` 仿真平台代码，不在本实板工程里直接混用；`printf` 打印 `float` 需 Keil 浮点格式化支持，ROM 占用会进一步增加。

### 3.4 硬件清单

| 部件 | 接法 |
|------|------|
| 主控 | STC15F2K60S2（CT107D 板；源码按 STC15 头文件与 11.0592MHz 1T 延时标定） |
| DS18B20 | VDD → 5V、GND → GND、**DQ → P1.4**；DQ 与 VDD 之间接 **4.7k~10k 上拉电阻**（CT107D 板载已有；自接/无上拉模块必加） |
| 750ms 转换等待 | 由实板工程自己的定时器/软件延时/状态机实现（本模块不占定时器/中断，不用仿真平台 Delay/Timer 模块） |

---

## 四、移植指南（怎么修改一下就能套用）

### 步骤 1：拷文件 + 确认芯片头文件 / 引脚

把 **`OneWire.c/.h`、`DS18B20.c/.h` 四个文件**一起拖进工程（`DS18B20.c` 依赖 `OneWire.h`）：`OneWire.c` 依赖 `OneWire.h` 与 `<intrins.h>`，`DS18B20.c` 依赖 `OneWire.h`、`DS18B20.h` 与 `<STC15F2K60S2.H>`；并确认：

- **STC15F2K60S2（CT107D 板）**：直接用 `<STC15F2K60S2.H>`（Keil C51 需安装 STC15 器件支持，`P14` 位名由该头文件提供）；`OneWire.c` 的 `#include "intrins.h"` 提供 `_nop_()`；**主频必须是 11.0592MHz**（延时按它标定）；
- **STC89C52 / AT89S52（仓库其它模块默认芯片，`<REGX51.H>` / `<REGX52.H>`）**：把 `OneWire.c` 和 `DS18B20.c` 的 `#include <STC15F2K60S2.H>` 换成 `#include <REGX51.H>`，并把 `OneWire.h` 的 `#define ONEWIRE_DQ P14` 改成 `#define ONEWIRE_DQ P1_4`（或自建 `sbit DQ = P1^4;` 再让宏指向它）；**然后必须按 12T 目标重写 `OneWire.c` 的 5 个延时函数**——原循环在 12T 下约慢 12 倍，不重标 DS18B20 完全无法通信（用 STC-ISP 延时生成器选择 STC89C52/12T/11.0592MHz 生成 500/70/10/50/5µs 延时替换）；
- 接线：DQ → P1.4，VDD → 5V，GND → GND，DQ 上拉到 VCC（4.7k~10k，板载已有可省）；CT107D 板上 DS18B20 已接好 P1.4。

### 步骤 2：换引脚 / 多传感器 / 换芯片

| 想改什么 | 改哪里 | 说明 |
|----------|--------|------|
| 换 DQ 引脚（P1.4 → 其它脚） | `OneWire.h` 的 `#define ONEWIRE_DQ P14` 一行 | 只改这一行（`OneWire.c` 全部用宏）；换 P0 时外部必须接 4.7k~10k 上拉排阻；换 P1/P2/P3 的其它脚需确认不与其它模块冲突；换到经典 51 还要同时改头文件与位名（`P1_4` 等） |
| 换晶振（11.0592 ↔ 12MHz） | `OneWire.c` 的 5 个 `Delay*()` 函数初值 | 源码只标 11.0592MHz；12MHz 时 5/10/50/70/500µs 全部偏约 8.5%，建议用 STC-ISP 按 12MHz 重新生成延时（或改定时器延时）；**仅改 `Delay` 里循环初值即可，不动协议层** |
| 多个 DS18B20 挂同一条总线 | 不支持（当前 `Skip ROM 0xCC`） | 需改成 `Search ROM (0xF0)` 枚举 64 位 ROM 地址 + `Match ROM (0x55)` 选器件，再读各自 Scratchpad；本模块未实现（扩展路线 5.2） |
| 换分辨率 / 报警阈值 | 当前未实现 | 需发 `Write Scratchpad (0x4E)` 写 TH/TL/Config（配置字节 R1R0 选 9/10/11/12 位）并按新分辨率缩短等待时间（扩展路线 5.3） |

### 步骤 3：改转换等待 / 重标延时

| 想改什么 | 改哪里 | 说明 |
|----------|--------|------|
| 转换等待时间（默认 750ms） | 实板应用层的定时器/软件延时/状态机 | DS18B20 上电默认 12 位：最长 750ms；若改成 9/10/11 位（需写配置寄存器），分别最短 93.75/187.5/375ms 量级；粗表可多留余量（如 12 位取 800ms）；等待不足会读到上一次结果（上电默认 85.0°C） |
| 750ms 等待方式 | 实板工程自备定时器或状态机 | 软件循环会占用 CPU；状态机可边等边干别的（扩展路线 5.1）；仓库 Timer/Delay 模块属仿真平台，不在本实板环境混用 |
| 软件延时重标（换主频/换 12T） | `OneWire.c` 的 `Delay500us/70us/10us/50us/5us` | 用 STC-ISP「软件延时计算器」按目标芯片内核/主频生成 5 个函数替换；`Delay500us` 等函数是 `static`，只在 OneWire.c 内用；改完用示波器/逻辑分析仪看 DQ 波形确认复位 500µs、读时隙 5+5µs、写时隙 10+50µs |

### 步骤 4：真实单片机平台（CT107D 实板）与其他模块的关系

本模块用 `<STC15F2K60S2.H>`，属于**真实单片机平台（STC15F2K60S2 / CT107D 实板）**；仓库其余模块（ADC0808、KEY、MatrixKey、LED、Music、PWM、UART、Counter、Timer0/Timer1、Delay 等）都是 `<REGX51.H>` / `<REGX52.H>` 的**仿真平台**代码——**两套平台不在同一运行环境，不要混在同一工程，也不做跨平台引脚/定时器冲突对比**。

| 关系 | 说明 |
|------|------|
| 同平台 **PCF8591**（`ADC模块_PCF8591_P2.0SCL_P2.1SDA_I2C_8位采样`） | ✅ 不冲突：PCF8591 占 P2.0/P2.1、DS18B20 占 P1.4，两者都不占定时器/中断，可在 CT107D 实板上同场 |
| 仿真平台模块（REGX51.H / REGX52.H） | 不比较：不同 MCU / 不同环境；只有跨平台迁移（实板 → 经典 51 等）时才按步骤 1 / 3 / 6 换头文件、改 `ONEWIRE_DQ` 宏值并重标 5 个延时 |

### 步骤 5：EA / 中断 / 调用上下文

- 本模块**完全不用中断、不碰 EA**，`EA = 0` 也能测温；驱动本身不需要任何定时器/中断；
- **只在主循环调用** `DS18B20_Convert()` / `DS18B20_Read()`：单总线时序靠软件空转延时，且要求不能被中断打断太久（1-Wire 读时隙只有几 µs~几十 µs，高优先级长 ISR 会采错位；本模块没有关中断保护）；不要把单总线函数放中断里；
- 多上下文不要同时调用 `OneWire_*` / `DS18B20_*`：`OneWire.c` 无状态、无锁，`DS18B20.c` 无状态，同一时刻只允许一个调用者；主循环+中断并发会拆坏时隙；
- 应用层若用阻塞方式等 750ms，主循环会停摆 750ms：按键扫描、显示刷新、串口接收等都会受影响——要么用非阻塞状态机（5.1），要么确认 750ms 内不需要响应其它任务。

### 步骤 6：换编译器

- `OneWire.c` 的 `while (--j);` 空循环与 `_nop_()` 依赖 Keil C51 的代码生成与 STC15 时序，**换 SDCC 后必须完全重新标定 5 个延时**（甚至改用示波器/逻辑分析仪测）；`<STC15F2K60S2.H>` 与 `"intrins.h"` 在 SDCC 下要换成 `<8051.h>` 与 `__nop()`/`__asm nop`，`P14` 需要自己定义位/宏；
- `DS18B20.c` 只用 `unsigned char`、`int`、`float`、`return`；`float` 的支持与代码大小取决于编译器/库（SDCC 的 float 支持/库与 Keil 不同），返回类型 `float` 两边保持一致；
- `OneWire_SendByte` 里 `OneWire_SendBit(Byte & (0x01 << i))` 实参是 `unsigned char` 表达式，`OneWire_SendBit` 参数也是 `unsigned char`；`ONEWIRE_DQ = Bit;` 赋值给 1 位位变量时非 0 视为 1，行为各编译器一致；
- 若为省 ROM 改成整数返回，记得同步改 `.h`/`.c` 与文档里 `raw/16.0` 的换算说明。

---

## 五、扩展路线（改哪里能得到什么）

### 5.1 非阻塞温度采集（状态机，不再阻塞等 750ms）

当前应用层通常阻塞等 750ms。改为状态机：主循环定时调用 `DS18B20_Task()`，用实板工程自己的毫秒节拍戳（自备定时器或系统时基）记录 Convert 时刻，到 750ms 再调用 `DS18B20_Read()`；等待期间主循环照常扫键/刷新显示/收发串口。需要新增状态变量（`STATE_IDLE → CONVERTING → READY`）与 `DS18B20_GetTemp(&t)` 之类接口，`OneWire/DS18B20` 的底层函数不用改；注意 `DS18B20_Read()` 本身仍阻塞约几 ms。

### 5.2 多传感器：Search ROM + Match ROM + CRC 校验

当前固定 `Skip ROM (0xCC)`，一条总线只能挂 1 个 DS18B20。多传感器扩展：`Search ROM (0xF0)` 枚举 64 位 ROM（含家族码 0x28 + 序列号 + CRC8），保存地址表后用 `Match ROM (0x55)` + 64 位地址选中某个传感器再发 `0x44/0xBE`；同时把 `DS18B20_Read()` 改成读满 9 字节 Scratchpad 并用 Dallas CRC8（多项式 X^8+X^5+X^4+1，初值 0）校验第 9 字节。改动集中在 `DS18B20.c/.h`，`OneWire` 层可复用。

### 5.3 分辨率与报警配置（Write Scratchpad 0x4E / Copy 0x48 / Recall 0xB8）

DS18B20 的 Scratchpad 第 2~4 字节是 TH（高温报警）、TL（低温报警）、Config（R1R0 选择 9/10/11/12 位分辨率、默认 0x7F 表示 12 位）；可新增 `DS18B20_WriteConfig(th, tl, config)` 发 `0x4E` 写 3 字节，再 `0x48` 复制到 EEPROM；改变分辨率后转换时间变短（9 位 93.75ms / 10 位 187.5ms / 11 位 375ms / 12 位 750ms），等待时间可同步缩短。注意写配置后需重新按分辨率计算等待时间。

### 5.4 异常检测与整数化显示（省浮点库）

- 在 `DS18B20_Read()` 里读满 9 字节并校验 CRC8；检查 `OneWire_Init()` 返回值（无应答直接标记错误）；`DS18B20_Convert()` 也检查复位应答；提供错误码或有效标志，避免把 85.0 / -0.0625 当真实温度；
- 不用 `float`：`int16 raw` 直接表示 0.0625°C/LSB，显示时 `整数部分 = raw / 16`、`小数部分 = (abs(raw) % 16) * 625 / 100`（或 `* 625 / 1000` 得 3 位小数），比较/报警都在整数域做；去掉 `float` 可省掉浮点库的 ROM。

### 5.5 换引脚 / 移到经典 STC89C52 / 换晶振

- 换 DQ 脚：只改 `OneWire.h` 的 `ONEWIRE_DQ` 一行；换到 P0 需外部上拉排阻；
- 换到 STC89C52（12T）：换 `<REGX51.H>`、`ONEWIRE_DQ` 改成 `P1_4`（或自建 `sbit`），并用 STC-ISP 延时生成器按 12T/目标晶振重新生成 `Delay500us/70us/10us/50us/5us`；否则 1-Wire 时隙慢 12 倍直接失效；
- 换晶振：按新主频重生成 5 个延时；若保留 11.0592MHz STC15 则不用动。

### 5.6 与显示 / 串口 / 按键联动

- 显示：用实板工程的数码管/LED 显示 `t`（如 `int(raw*10/16)` 得 0.1°C 整数再送显示）；
- 串口上报：实板工程用 STC15 自己的串口驱动上报；打印 `float` 需 Keil 浮点格式化支持，ROM 占用会进一步增加；
- 按键：实板工程自己的按键扫描若在主循环里轮询，阻塞等 750ms 会推迟/丢失按键；建议用 5.1 的状态机边等边扫。

---

## 六、资源占用

| 资源 | 占用情况 |
|------|----------|
| I/O | **P1.4 = DQ（单总线，1 个 I/O）**（`OneWire.h` 的 `ONEWIRE_DQ` = `P14`，STC89C52 DIP40 第 5 脚；STC15 封装引脚以数据手册为准）；DQ 需 4.7k~10k 上拉到 VCC（CT107D 板载已有） |
| 定时器 | **不占用**（5 个固定软件延时循环，纯 `_nop_()` 空转；不配置 Timer0/Timer1/Timer2） |
| 中断 | **不占用**（不碰 EA；`DS18B20_Convert()` / `DS18B20_Read()` 查询式；驱动不需要任何定时器/中断，750ms 等待由应用层自行实现） |
| RAM | **0B 静态**（无 `static` 变量）+ 局部/栈：`OneWire` 的 `i`、`Byte`、`AckBit` 等；`DS18B20_Read()` 的 `TLSB/TMSB` 2B + `int temp` 2B + `float T` 4B ≈ 8B（视优化/浮点库调用） |
| ROM | 约 **0.5~1KB+**：5 个延时 + OneWire 收发 + Read/Convert + **C51 浮点库（`temp / 16.0`）**；实测视编译器优化与是否已有其它浮点调用 |
| CPU | 阻塞：复位/读写字节按软件延时执行（`Convert()` 约 1ms 级、`Read()` 约数 ms 级，按 11.0592MHz STC15 估算）；**750ms 转换等待不计入驱动内，由实板应用层的定时器/软件延时/状态机负责** |
| 测温能力 | 单传感器（Skip ROM）；8 位小数原始值 → 0.0625°C/LSB，范围 -55~+125°C；不读 CRC/配置；不写配置寄存器 |

与其他模块同时使用：本模块只占 **P1.4**、不占定时器和中断，属**真实单片机平台（STC15F2K60S2 / CT107D 实板）**；同平台只有 PCF8591（P2.0/P2.1），两者互不冲突、可同场。仓库其它 REGX51.H/REGX52.H 模块（ADC0808、KEY、MatrixKey、LED、Music、PWM、UART、Counter、Timer0/Timer1、Delay 等）是**仿真平台**代码，与本模块不在同一运行环境，跨平台不比较资源/冲突；只有跨平台迁移到经典 51 时才需注意头文件/位名/12T 延时差异（步骤 1 / 3 / 6）。

---

## 七、使用边界（防坑清单）

1. **顺序不能错：先 `DS18B20_Convert()`，等够（默认 12 位 ≥750ms），再 `DS18B20_Read()`**：`Read()` 不启动转换也不等待；不转换直接读会拿到上次结果（上电默认 +85.0°C / 0x0550），等待不足会读到上一次转换结果（温度变化慢时不易发现，快速升温时明显滞后）。
2. **没有应答/CRC 检查**：`OneWire_Init()` 的返回值（0=有应答 / 1=无应答）在 `DS18B20_Convert()` / `DS18B20_Read()` 里被丢弃；`DS18B20_Read()` 不读 Scratchpad 的 CRC 字节、不校验数据。无传感器/接错/掉线可能读到全 1（`0xFFFF` → **-0.0625°C**）；要可靠必须应用层做范围/变化率判断，或按扩展路线 5.2/5.4 加 CRC 与应答检查。
3. **头文件/位名是 STC15 体系，不是仓库默认的 STC89C52 `<REGX51.H>`**：`OneWire.c` / `DS18B20.c` 直接 `#include <STC15F2K60S2.H>`，`OneWire.h` 的 `ONEWIRE_DQ` 默认是 `P14`；在 STC89C52 工程里直接粘会因没有 `P14` 编不过——要换头文件并把宏值改成 `P1_4`（或自建 `sbit`）。
4. **5 个软件延时只对 STC15 @11.0592MHz 成立**：换 12MHz 晶振延时会整体偏约 8.5%；换 12T 的 STC89C52 同样循环约慢 12 倍（500µs→约 6ms、5µs→约 60µs），1-Wire 时序直接失效。换晶振/换芯片必须用 STC-ISP 延时生成器或实测重新生成 `Delay500us/70us/10us/50us/5us`，或改用定时器延时（需自己实现）。
5. **真实平台上 P1.4 归 DS18B20，同平台只与 PCF8591 共存且互不冲突**：CT107D 实板上 P1.4 接 DS18B20、P2.0/P2.1 接 PCF8591，两者都不占定时器/中断，可同场；实板上若自行扩展，注意 P1.4 已被 DS18B20 占用。仓库的 ADC0808 / KEY·4键电平 / MatrixKey 是 `<REGX51.H>` 仿真平台代码，不在同一环境，不比较跨平台冲突；需要跨平台迁移时按步骤 1 / 3 / 6 改头文件、改引脚宏、重标延时。
6. **只支持单个 DS18B20（Skip ROM 0xCC）**：`0xCC` 不比较 64 位 ROM 地址，总线上挂两个传感器会同时应答造成冲突/读数错乱；需要多传感器必须改 Search ROM + Match ROM（本模块未实现）。
7. **单总线 DQ 必须上拉**：典型 4.7k~10k 到 VCC；CT107D 板载通常已有，自己搭电路/用无上拉模块时必须外加，否则读回全 1（-0.0625°C）或时序不稳；`ONEWIRE_DQ` 写 1 只是释放总线，靠上拉拉高。
8. **`DS18B20_Read()` 返回 `float`，会拉入 C51 浮点库**：ROM 会明显增加（约 1KB 量级，视编译器/优化）；如果同时用了 `printf("%f")` 还会再增加。Flash 紧的工程建议改成整数返回（`int raw`，0.0625°C/LSB）或用定点数显示；RAM 只占局部约 8B，没有静态变量。
9. **驱动本身不占定时器/中断，但 750ms 等待由应用层负责**：典型流程 `DS18B20_Convert();` → 实板工程用自己的定时器 / 软件延时 / 状态机等 ≥750ms → `DS18B20_Read();`。仓库的 Delay / Timer0 / Timer1 模块是 `<REGX51.H>` 仿真平台代码，不在本实板工程里直接混用。不要误以为 DS18B20 模块自己需要 `EA = 1`（不需要，驱动不碰 EA）。
10. **阻塞与中断敏感**：`OneWire_Init`/`SendBit`/`ReceiveBit` 的执行不能被长中断打断——1-Wire 读时隙采样点只有 5µs 级，高优先级长 ISR 会导致读位错误；`DS18B20_Convert()`/`Read()` 也不要放中断里；应用层阻塞等 750ms 期间按键/显示/串口都会停摆，需要并发就改非阻塞状态机（5.1）。
11. **温度原始值是有符号 16 位、0.0625°C/LSB**：`temp=(TMSB<<8)|TLSB` 在 C51 的 16 位 `int` 下负温度正确（如 0xFF5E → -162 → -10.125°C）；范围 -55~+125°C（raw -880~+2000）。`raw=0x0550`（+85.0°C）是上电默认寄存器值；`raw=0xFFFF`（-0.0625°C）常见于总线全 1，二者在有效范围内，只能靠流程/合理性判断。
12. **没有 `Init()`、没有状态、非可重入；`DS18B20_Read()` 只读前 2 字节**：不读 TH/TL/Config/保留/CRC，不写配置寄存器，不会结束复位（下一次调用开头重新复位）；`DS18B20.c` 包含 `<STC15F2K60S2.H>` 只是习惯，实际未直接用寄存器，但 `OneWire.c` 的 `P14` 位名与延时强依赖该头文件；换头文件时两处一起改。运行中想重新开始/切换分辨率需自行加接口。

> **模块定位**：仓库里**第一个单总线器件模块**、**第一个温度传感器模块**，也是**第二个 STC15F2K60S2（CT107D）专用模块**（前一个是 I²C 的 PCF8591 8 位 ADC）——它把单总线位时序（`OneWire.c/.h`：复位/写位/读位/写字节/读字节，`OneWire.h` 一行 `ONEWIRE_DQ` 宏默认 `P14`，5 个 `@11.0592MHz` 软件延时）与 DS18B20 器件协议（`DS18B20.c/.h`：`0xCC/0x44/0xBE` 命令宏、Convert 与 Read 分离、`raw/16.0` 浮点换算）分成两层；不占定时器/中断，只占 P1.4 一个脚。它的三个诚实边界：**真实 STC15 实板平台（`<STC15F2K60S2.H>` + 5 个 @11.0592MHz 延时）与 REGX51.H 仿真平台不混用，跨平台迁移要换头文件/位名/重标延时**、**无应答/CRC 检查且 Read 不转换（必须应用层等 750ms 并判断 85.0/-0.0625 异常值）**、**真实平台上只占 P1.4、与同平台 PCF8591（P2.0/P2.1）互不冲突可同场，仓库仿真平台模块不比较跨平台冲突**——加单总线传感器之前先把头文件、主频和等待时基谈清楚。
