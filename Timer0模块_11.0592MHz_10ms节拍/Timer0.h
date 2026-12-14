#ifndef __TIMER0_H__
#define __TIMER0_H__

#define TIMER_TICK_MS 10     /* 节拍周期：10ms（按键消抖、闪烁、超时的时间单位） */

void Timer0_Init(void);                 /* 初始化：方式1、10ms中断、开中断 */

/* 取走自上次调用以来新增的节拍数
 * 返回 0 表示 10ms 还没到；返回 2 表示主程序来晚了，需要补做两次任务
 * 8位计数回绕（255 -> 0）由模块内部用无符号差值处理 */
unsigned char Timer0_TakeTicks(void);

#endif
