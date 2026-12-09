#include <REGX51.H>
#include "LED.h"

/* ---------- 硬件档案 ----------
 * D1/D2 -> P0.0（引脚39），D3/D4 -> P0.3（引脚36）
 * 低电平点亮：LED 阳极经 220Ω 限流电阻接 VCC，阴极接引脚
 * 掩码位为 1 时对应引脚写 0
 * 注意：第二颗灯在 P0.3，不是 P0.1；接错会出现“切到 LED2 后全灭”
 *-----------------------------------------------------*/

sbit LED1 = P0^0;      /* 甲机 D1 / 乙机 D2 */
sbit LED2 = P0^3;      /* 甲机 D3 / 乙机 D4 */

void LED_Init(void)
{
    LED_SetMask(0);
}

void LED_SetMask(unsigned char mask)
{
    LED1 = (mask & LED_1) ? 0 : 1;
    LED2 = (mask & LED_2) ? 0 : 1;
}
