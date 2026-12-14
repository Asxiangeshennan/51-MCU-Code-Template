#ifndef TIMER0_H
#define TIMER0_H

/* Timer0：方式1（16位定时），1us 分辨率
   中断服务程序在 PWM.c 中，每个边沿只中断一次。
   由 PWM_Init() 调用，主程序不需要单独初始化 Timer0。
   只初始化定时器，不打开 EA；系统初始化最后统一 EA=1。
   period_us：PWM 周期，单位 us（12MHz、12T 下 1 个计数 = 1us） */
void Timer0_Init(unsigned int period_us);

#endif
