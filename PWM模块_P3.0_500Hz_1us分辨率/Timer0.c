#include "Board.h"
#include "Timer0.h"

void Timer0_Init(unsigned int period_us)
{
    unsigned int reload;

    if (period_us == 0U)
    {
        period_us = 1U;      /* 防止 65536 - 0 回绕成 0 */
    }

    TMOD &= 0xF0;            /* 保留 Timer1 的设置 */
    TMOD |= 0x01;            /* Timer0 方式1：16位定时 */
    PT0 = 1;                 /* PWM 用高优先级，保证边沿准时 */

    /* 先装一个完整周期：65536 - period_us */
    reload = (unsigned int)(0 - period_us);
    TH0 = (unsigned char)(reload >> 8);
    TL0 = (unsigned char)reload;

    TF0 = 0;
    ET0 = 1;
    TR0 = 1;
    /* EA 由系统初始化最后统一打开，避免初始化中途进中断 */
}
