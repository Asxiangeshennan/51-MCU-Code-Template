#ifndef __TIMER1_H__
#define __TIMER1_H__

#define TIMER1_TICK_MS 50   /* 节拍周期：50ms（秒表时基；换周期改这里，重装值自动重算） */

void Timer1_Init(void);              /* 初始化：方式1、50ms中断、开中断 */
void Timer1_Reload(void);            /* 重新对齐时基（同时丢弃未取走的旧节拍） */
unsigned int Timer1_TakeTick(void);  /* 取走本轮经过的50ms节拍数（内部清零） */

#endif
