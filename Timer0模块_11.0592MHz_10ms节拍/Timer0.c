#include <REGX51.H>
#include "Timer0.h"

/* ---------- 硬件档案 ----------
 * 片内 Timer0，方式1（16位定时），中断号1（向量 0x000B）
 * 11.0592MHz / 12T：10ms = 9216 个机器周期
 * 重装值 = 65536 - 9216 = 56320 = 0xDC00
 * 中断只重装初值并累加节拍，业务全部留在主循环
 *-----------------------------------------------------*/

#define FOSC       11059200UL
#define TMR_RELOAD (65536UL - (FOSC / 12UL) * TIMER_TICK_MS / 1000UL)

#define TMR_HI     ((unsigned char)((TMR_RELOAD >> 8) & 0xFF))
#define TMR_LO     ((unsigned char)(TMR_RELOAD & 0xFF))

#if (TMR_RELOAD <= 1) || (TMR_RELOAD >= 65536UL)
#error "TMR_RELOAD out of range: check FOSC / TIMER_TICK_MS"
#endif

static volatile unsigned char tick_10ms;   /* 10ms 节拍计数（2.55s 回绕） */
static unsigned char last_tick;            /* 上次被主程序取走的节拍 */

void Timer0_Init(void)
{
    TMOD &= 0xF0;         /* 清定时器0的方式位（保留 Timer1 配置） */
    TMOD |= 0x01;         /* 定时器0：方式1，16位定时 */
    TH0 = TMR_HI;
    TL0 = TMR_LO;
    TF0 = 0;              /* 清溢出标志 */

    tick_10ms = 0;
    last_tick = 0;

    ET0 = 1;              /* 允许定时器0中断 */
    TR0 = 1;              /* 启动定时器0 */
    EA  = 1;              /* 开总中断（与其他模块重复置1也安全） */
}

/* 取走节拍：返回自上次调用以来新增的节拍数
 * 主程序来晚了也不会漏任务；无符号减法在 255 -> 0 回绕时仍然正确 */
unsigned char Timer0_TakeTicks(void)
{
    unsigned char now;
    unsigned char ticks;

    now      = tick_10ms;
    ticks    = (unsigned char)(now - last_tick);
    last_tick = now;

    return ticks;
}

/* 定时器0中断：10ms 一次，只重装初值和累加节拍 */
void Timer0_Routine(void) interrupt 1
{
    TH0 = TMR_HI;
    TL0 = TMR_LO;
    tick_10ms++;
}
