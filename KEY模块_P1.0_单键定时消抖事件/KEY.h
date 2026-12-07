#ifndef __KEY_H__
#define __KEY_H__

/* K1 接 P1.0，另一端接 GND，按下 = 低电平
 * 消抖在 10ms 节拍上完成（配合 Timer0 10ms 模块） */
void KEY_Init(void);

/* 每 10ms 调用一次；返回 1 表示检测到一次新的按下
 * 按住不放不会重复返回 1，松开后才重新武装 */
unsigned char KEY_Scan(void);

#endif
