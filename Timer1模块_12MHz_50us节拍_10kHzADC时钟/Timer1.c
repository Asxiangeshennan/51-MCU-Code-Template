#include "Board.h"
#include "Timer1.h"

#define TMR_COUNTS  ((FOSC_HZ / 12UL) * TIMER1_TICK_US / 1000000UL)
#define TMR_RELOAD  (256UL - TMR_COUNTS)

#define TICKS_50MS  (50000U / TIMER1_TICK_US)    /* 1000 × 50us = 50ms */

#if (TMR_RELOAD > 255UL)
#error "TMR_RELOAD out of range: check FOSC_HZ / TIMER1_TICK_US"
#endif

static volatile unsigned char timer1_50ms_count = 0;
static volatile unsigned int  tick_50us = TICKS_50MS;
static volatile unsigned char timer1_tick_count = 0;

void Timer1_Init(void)
{
    TMOD &= 0x0F;           /* 保留 Timer0 的设置 */
    TMOD |= 0x20;           /* Timer1 方式2：8位自动重装（T1 的 M1M0=10） */

    TH1 = (unsigned char)TMR_RELOAD;    /* 256 - 50 = 206 */
    TL1 = (unsigned char)TMR_RELOAD;

    TF1 = 0;
    PT1 = 0;                /* 低优先级，PWM 可以抢占 */
    ET1 = 1;
    TR1 = 1;
    /* EA 由系统初始化最后统一打开，避免初始化中途进中断 */
}

/* 使用寄存器组 2：Timer0 用组 1，两者嵌套时不会互相破坏 */
void Timer1_Routine(void) interrupt 3 using 2
{
    ADC_CLK = ~ADC_CLK;     /* 10kHz ADC 时钟 */
    timer1_tick_count++;    /* 50us 自由计数器，供定时器延时使用 */

    if (--tick_50us == 0)   /* 16 位递减，不用 32 位比较库 */
    {
        tick_50us = TICKS_50MS;
        timer1_50ms_count++;    /* 50ms 计数器，主程序用差值判断 */
    }
}

/* 取走 50ms 事件：内部用 50ms 计数器比较，不需要“读标志再清零”，
   因此不存在读-清之间被中断插入导致丢事件的问题。
   计数器 8 位，约 12.75 秒回绕一次；主循环持续运行时不会漏。 */
unsigned char Timer1_Take50ms(void)
{
    static unsigned char last_count = 0;
    unsigned char now = timer1_50ms_count;

    if (now != last_count)
    {
        last_count = now;
        return 1;
    }

    return 0;
}

/* 返回 50us 自由计数器当前值 */
unsigned char Timer1_GetTicks(void)
{
    return timer1_tick_count;
}

/* 定时器延时：等待 ticks 个 50us 节拍
   8 位自由计数器回绕由无符号减法自动处理
   调用前必须保证 EA = 1，否则计数器不会更新 */
void Timer1_DelayTicks(unsigned char ticks)
{
    unsigned char start;

    if (ticks == 0)
    {
        return;
    }

    start = timer1_tick_count;
    while ((unsigned char)(timer1_tick_count - start) < ticks)
    {
        ;
    }
}
