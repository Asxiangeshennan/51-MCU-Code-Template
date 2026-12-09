#ifndef __LED_H__
#define __LED_H__

/* 位掩码：可以单独使用，也可以按位或组合 */
#define LED_1   0x01     /* bit0 -> D1/D2（P0.0） */
#define LED_2   0x02     /* bit1 -> D3/D4（P0.3） */

void LED_Init(void);                    /* 上电全灭 */

/* 按位掩码刷新两个 LED
 * LED_SetMask(LED_1 | LED_2) 两个都亮，LED_SetMask(0) 全灭
 * 掩码位为 1 时对应引脚写 0（低电平点亮） */
void LED_SetMask(unsigned char mask);

#endif
