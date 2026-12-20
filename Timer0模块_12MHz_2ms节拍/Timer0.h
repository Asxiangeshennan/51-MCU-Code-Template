#ifndef __TIMER0_H__
#define __TIMER0_H__

#define TIMER_TICK_MS 2     /* 定时节拍周期：2ms（对应 12MHz 晶振，见 Timer0.c） */

void Timer0_Init(void);
unsigned int Timer0_TakeTick(void);  /* 原子读取自上次调用以来的节拍数并清零 */

#endif
