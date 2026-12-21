#include "Timer1.h"
#include <REGX51.H>

/* ---------- 时基参数：换晶振只改 FOSC ---------- */
#define FOSC       12000000UL   /* 晶振频率 Hz */
                               /* 装载值 = 65536 - 机器周期数，12MHz/1ms 时 = 0xFC18 */
#define TMR_RELOAD (65536UL - (FOSC / 12UL) * TIMER_TICK_MS / 1000UL)

#define TMR_HI     ((unsigned char)((TMR_RELOAD >> 8) & 0xFF))
#define TMR_LO     ((unsigned char)(TMR_RELOAD & 0xFF))

#if (TMR_RELOAD <= 1) || (TMR_RELOAD >= 65536UL)
#error "TMR_RELOAD out of range: check FOSC / TIMER_TICK_MS"
#endif

static volatile unsigned int tick_1ms = 0;   /* 节拍累计（模块私有，不清零） */

void Timer1_Init(void)
{
    TMOD = (TMOD & 0x0F) | 0x10;   /* 定时器1，方式1（16位）；低半字节保留定时器0配置 */
    TL1 = TMR_LO;
    TH1 = TMR_HI;
    TF1 = 0;             /* 清溢出标志 */
    TR1 = 1;             /* 启动定时器 */
    ET1 = 1;             /* 允许定时器1中断（EA总开关由 main 打开） */
}

void Timer1_Routine(void) interrupt 3
{
    TL1 = TMR_LO;        /* 方式1不自动重装，中断内补装 */
    TH1 = TMR_HI;
    tick_1ms++;          /* 中断只管节拍，延时逻辑全部留在主循环 */
}

/* 原子读取累计节拍（不清零）：16 位读写在 8051 上非原子，关中断保护；
 * EA 用先存后恢复来关，本函数即使在其他中断服务里被调用也不会误开中断 */
unsigned int Timer1_GetTick(void)
{
    unsigned int t;
    bit ea_backup;

    ea_backup = EA;
    EA = 0;
    t = tick_1ms;
    EA = ea_backup;
    return t;
}
