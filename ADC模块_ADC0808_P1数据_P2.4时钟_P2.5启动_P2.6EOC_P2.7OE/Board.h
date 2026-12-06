#ifndef BOARD_H
#define BOARD_H

/* 硬件与系统配置集中定义：改接线/晶振时只改这里 */
#include <REGX51.H>

#define FOSC_HZ     12000000UL

/* ADC0808 */
#define ADC_DATA    P1      /* OUT8~OUT1 -> P1.0~P1.7 */
#define ADC_CLK     P2_4    /* 10kHz 时钟，由 Timer1 中断翻转 */
#define ADC_START   P2_5    /* START 和 ALE 接在一起 */
#define ADC_EOC     P2_6
#define ADC_OE      P2_7

/* PWM 输出 */
#define PWM_OUT     P3_0

#endif
