#include <REGX51.H>
#include "Timer0.h"

/* ---------- 硬件档案 ----------
 * 片内 Timer0，方式1（16位定时），中断号1（向量 0x000B）
 * 12MHz 晶振 / 12T 模式：1ms = 1000 个机器周期
 * 重装值 = 65536 - 1000 = 64536 = 0xFC18
 * 中断只重装初值并累加节拍，业务全部留在主循环
 *-----------------------------------------------------*/

/* 晶振频率：必须与 Proteus 中 AT89C51 的 Clock Frequency 属性一致（本电路为12MHz） */
#define FOSC 12000000UL
#define TMR_RELOAD (65536UL - (FOSC / 12UL) * TIMER_TICK_MS / 1000UL)

#define TMR_HI     ((unsigned char)((TMR_RELOAD >> 8) & 0xFF))
#define TMR_LO     ((unsigned char)(TMR_RELOAD & 0xFF))

#if (TMR_RELOAD <= 1) || (TMR_RELOAD >= 65536UL)
#error "TMR_RELOAD out of range: check FOSC / TIMER_TICK_MS"
#endif

static volatile unsigned int tick_1ms = 0;    /* 距上次取走经过了几个1ms */

void Timer0_Init(void)
{
    TMOD &= 0xF0;         /* 清定时器0的方式位（保留Timer1配置） */
    TMOD |= 0x01;         /* 定时器0：方式1，16位定时 */
    TL0 = TMR_LO;         /* 装1ms定时的初值（12MHz时重装值64536） */
    TH0 = TMR_HI;
    TF0 = 0;              /* 清溢出标志 */
    TR0 = 1;              /* 启动定时器0 */
    ET0 = 1;              /* 允许定时器0中断 */
    EA  = 1;              /* 开总中断（与其他模块重复置1也安全） */
}

/* 定时器0中断：1ms一次，只做重装初值和节拍计数 */
void Timer0_Routine(void) interrupt 1
{
    TL0 = TMR_LO;
    TH0 = TMR_HI;
    tick_1ms++;
}

/* 主循环取走节拍数并把计数清零（关中断保护，防止取数过程中被修改） */
unsigned int Timer0_TakeTick(void)
{
    unsigned int t;
    bit ea_save = EA;     /* 保存当前中断状态 */
    EA = 0;
    t = tick_1ms;
    tick_1ms = 0;
    EA = ea_save;         /* 恢复原状（而不是无条件重新开中断） */
    return t;
}
