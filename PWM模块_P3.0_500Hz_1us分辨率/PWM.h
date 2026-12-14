#ifndef PWM_H
#define PWM_H

/* 高精度软件 PWM：Timer0 方式1，1us 分辨率
   周期 2000us = 500Hz，脉宽 0~2000us（分辨率 1us）
   2000 级远高于 ADC 的 8 位（256 级），不会引入额外量化误差 */
#define PWM_PERIOD_US     2000U
#define PWM_MAX_PULSE_US  PWM_PERIOD_US

/* 初始化 PWM 状态并启动 Timer0 */
void PWM_Init(void);

/* 设置高电平脉宽，单位 us，范围 0 ~ PWM_MAX_PULSE_US */
void PWM_SetPulseUs(unsigned int pulse_us);

#endif
