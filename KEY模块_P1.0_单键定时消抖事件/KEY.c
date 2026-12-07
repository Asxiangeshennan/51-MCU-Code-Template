#include <REGX51.H>
#include "KEY.h"

/* ---------- 硬件档案 ----------
 * K1：P1.0 与 GND 之间，按下 = P1.0 低电平
 * 消抖：连续 2 次（2 x 10ms = 20ms）采样为低才确认
 * 确认后 Pressed 锁存，按住不放不会重复触发；松开后清零重新武装
 * 调用周期：必须由 10ms 节拍驱动（Timer0 模块），不要在里面加软件延时
 *-----------------------------------------------------*/

#define KEY_DEBOUNCE_TICKS 2      /* 2 * 10ms = 20ms */

sbit KEY1 = P1^0;                 /* K1 */

static unsigned char stable_cnt;  /* 连续为低的次数 */
static unsigned char pressed;     /* 已确认按下，防止按住重复触发 */

void KEY_Init(void)
{
    KEY1       = 1;               /* P1.0 作输入 */
    stable_cnt = 0;
    pressed    = 0;
}

unsigned char KEY_Scan(void)
{
    if (KEY1 == 0)
    {
        if (stable_cnt < KEY_DEBOUNCE_TICKS)
            stable_cnt++;

        if (stable_cnt >= KEY_DEBOUNCE_TICKS && pressed == 0)
        {
            pressed = 1;
            return 1;
        }
    }
    else
    {
        stable_cnt = 0;
        pressed    = 0;
    }

    return 0;
}
