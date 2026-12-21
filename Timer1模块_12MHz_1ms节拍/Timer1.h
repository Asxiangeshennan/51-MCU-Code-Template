#ifndef __TIMER1_H__
#define __TIMER1_H__

#define TIMER_TICK_MS 1     /* 定时节拍周期：1ms（12MHz 晶振，装载值见 Timer1.c） */

void Timer1_Init(void);              /* 定时器1初始化（方式1，开ET1；EA由main开） */
unsigned int Timer1_GetTick(void);   /* 原子读取累计节拍数（不清零），供延时模块算时长 */

#endif
