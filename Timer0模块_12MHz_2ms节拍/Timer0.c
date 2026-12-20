#include "Timer0.h"
#include <REGX51.H>

/* ---------- 时基参数：换晶振只改 FOSC ---------- */
#define FOSC       12000000UL   /* 晶振频率 Hz */
                               /* 装载值 = 65536 - 机器周期数，12MHz/2ms 时 = 0xF830 */
#define TMR_RELOAD (65536UL - (FOSC / 12UL) * TIMER_TICK_MS / 1000UL)

#define TMR_HI     ((unsigned char)((TMR_RELOAD >> 8) & 0xFF))
#define TMR_LO     ((unsigned char)(TMR_RELOAD & 0xFF))

#if (TMR_RELOAD <= 1) || (TMR_RELOAD >= 65536UL)
#error "TMR_RELOAD out of range: check FOSC / TIMER_TICK_MS"
#endif

static volatile unsigned int tick_2ms = 0;   /* 节拍计数（模块私有） */

void Timer0_Init(void)
{
    TMOD &= 0xF0;        /* 定时器0，方式1（16位） */
    TL0 = TMR_LO;
    TH0 = TMR_HI;
    TF0 = 0;             /* 清溢出标志 */
    TR0 = 1;             /* 启动定时器 */
    ET0 = 1;             /* 允许定时器0中断 */
    EA  = 1;             /* 开总中断 */
}

void Timer0_Routine(void) interrupt 1
{
    TL0 = TMR_LO;        /* 方式1不自动重装，中断内补装 */
    TH0 = TMR_HI;
    tick_2ms++;          /* 中断只管节拍，显示逻辑全部留在主循环 */
}

/* 原子读取并清零节拍计数：16 位读写在 8051 上非原子，关中断保护 */
unsigned int Timer0_TakeTick(void)
{
    unsigned int t;
    EA = 0;
    t = tick_2ms;
    tick_2ms = 0;
    EA = 1;
    return t;
}
