#include "Board.h"
#include "PWM.h"
#include "Timer0.h"

static volatile unsigned int pwm_pulse_us = 0;   /* 高电平脉宽，0~2000us */
static bit pwm_high = 0;                         /* 当前输出状态 */

void PWM_Init(void)
{
    PWM_OUT      = 0;
    pwm_pulse_us = 0;
    pwm_high     = 0;

    Timer0_Init(PWM_PERIOD_US);   /* PWM 模块自己按周期启动 Timer0 */
}

void PWM_SetPulseUs(unsigned int pulse_us)
{
    bit ea_save;

    if (pulse_us > PWM_MAX_PULSE_US)
    {
        pulse_us = PWM_MAX_PULSE_US;
    }

    /* 16 位变量写入要关中断，防止主程序写一半被 PWM 中断打断 */
    ea_save = EA;
    EA = 0;
    pwm_pulse_us = pulse_us;
    EA = ea_save;
}

/* Timer0 溢出中断：每次只处理一个边沿
   高电平时间 = pulse_us，低电平时间 = PWM_PERIOD_US - pulse_us
   这样占空比分辨率就是 1us（0.05%），而不是 50us 节拍的 2% */
void Timer0_Routine(void) interrupt 1 using 1
{
    unsigned int pulse_us;
    unsigned int next;
    bit new_high;

    pulse_us = pwm_pulse_us;

    if (pulse_us == 0)                  /* 0%：一直低 */
    {
        new_high = 0;
        next = PWM_PERIOD_US;
    }
    else if (pulse_us >= PWM_PERIOD_US) /* 100%：一直高 */
    {
        new_high = 1;
        next = PWM_PERIOD_US;
    }
    else if (pwm_high)                  /* 高电平结束，切低 */
    {
        new_high = 0;
        next = PWM_PERIOD_US - pulse_us;
    }
    else                                /* 低电平结束，切高 */
    {
        new_high = 1;
        next = pulse_us;
    }

    next = (unsigned int)(0 - next);    /* 65536 - next */
    TR0 = 0;
    TF0 = 0;                            /* 清掉可能已经置位的溢出标志 */
    TH0 = (unsigned char)(next >> 8);
    TL0 = (unsigned char)next;
    TR0 = 1;

    /* 先装好下一段时间再翻转引脚：
       每次引脚翻转都在“启动定时器之后固定几拍”，
       前后两拍的固定延迟相互抵消，占空比更准。 */
    pwm_high = new_high;
    PWM_OUT  = new_high;
}
