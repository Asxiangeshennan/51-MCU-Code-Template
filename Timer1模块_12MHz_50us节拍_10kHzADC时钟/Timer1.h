#ifndef TIMER1_H
#define TIMER1_H

/* Timer1：方式2（8位自动重装），50us 中断一次
   同时完成三件事：
   1. ADC_CLK 每 50us 翻转一次，给 ADC0808 提供 10kHz 时钟；
   2. 累计 1000 次 = 50ms，置位内部标志通知主程序采样；
   3. 提供一个 50us 为单位的定时器延时接口。 */
#define TIMER1_TICK_US   50

/* 只初始化 Timer1，不打开 EA；系统初始化最后统一 EA=1 */
void Timer1_Init(void);

/* 取走 50ms 事件：返回 1 表示 50ms 到，返回 0 表示还没到。
   内部用 50ms 计数器差值判断，不做“读标志再清零”，无读-清竞争；
   主程序不需要直接操作中断里的变量。 */
unsigned char Timer1_Take50ms(void);

/* 返回 50us 自由计数器的当前值（8 位，回绕）。
   用于超时判断，调用前必须保证 EA = 1。 */
unsigned char Timer1_GetTicks(void);

/* 定时器延时：等待 ticks 个 50us 节拍（ticks=1 约 0~50us，ticks=2 约 50~100us）
   8 位计数器回绕由无符号减法自动处理；当前只用到 1~2 个节拍。
   调用前必须保证 EA = 1。 */
void Timer1_DelayTicks(unsigned char ticks);

#endif
