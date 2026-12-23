#include <REGX51.H>
#include "Timer1.h"

/* ---------- 硬件档案 ----------
 * 片内 Timer1，方式1（16位定时），中断号3（向量 0x001B）
 * 12MHz 晶振 / 12T 模式：50ms = 50000 个机器周期
 * 重装值 = 65536 - 50000 = 15536 = 0x3CB0
 * Reload 用于“从现在重新计时”：停表 -> 装值 -> 清节拍 -> 起表
 *-----------------------------------------------------*/

#define FOSC 12000000UL
#define TMR_RELOAD (65536UL - (FOSC / 12UL) * TIMER1_TICK_MS / 1000UL)

#define TMR_HI     ((unsigned char)((TMR_RELOAD >> 8) & 0xFF))
#define TMR_LO     ((unsigned char)((TMR_RELOAD & 0xFF)))

#if (TMR_RELOAD <= 1) || (TMR_RELOAD >= 65536UL)
#error "TMR_RELOAD out of range: check FOSC / TIMER1_TICK_MS"
#endif

static volatile unsigned int tick_50ms = 0;   /* 距上次取走经过了几个50ms */

void Timer1_Reload(void)
{
    bit ea_save = EA;
    EA = 0;
    TR1 = 0;               /* 重装期间暂停计数，避免溢出竞争 */
    tick_50ms = 0;         /* 重启时丢弃未取走的旧节拍 */
    TH1 = TMR_HI;          /* 50ms = 50000个机器周期 */
    TL1 = TMR_LO;          /* 重装值 65536-50000 = 15536 = 0x3CB0 */
    TF1 = 0;
    TR1 = 1;
    EA = ea_save;
}

void Timer1_Init(void)
{
    TMOD &= 0x0F;          /* 只清定时器1的位，保留Timer0的方式 */
    TMOD |= 0x10;          /* 定时器1：方式1，16位定时 */
    Timer1_Reload();
    ET1 = 1;
    EA  = 1;               /* 开总中断（与其他模块重复置1也安全） */
}

void Timer1_Routine(void) interrupt 3
{
    TH1 = TMR_HI;          /* 方式1不自动重装，必须软件重装 */
    TL1 = TMR_LO;
    tick_50ms++;
}

unsigned int Timer1_TakeTick(void)
{
    unsigned int t;
    bit ea_save = EA;
    EA = 0;
    t = tick_50ms;
    tick_50ms = 0;
    EA = ea_save;
    return t;
}
