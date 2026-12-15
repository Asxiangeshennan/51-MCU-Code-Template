#ifndef __TIMER0_H__
#define __TIMER0_H__

#define TIMER_TICK_MS 1     /* 节拍周期：1ms（按键消抖与长按计时的时间单位） */

void Timer0_Init(void);              /* 初始化：方式1、1ms中断、开中断 */
unsigned int Timer0_TakeTick(void);  /* 取走本轮经过的毫秒数（内部清零） */

#endif
