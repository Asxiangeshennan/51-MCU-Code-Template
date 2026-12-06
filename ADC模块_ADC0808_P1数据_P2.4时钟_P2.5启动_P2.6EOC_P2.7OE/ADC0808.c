#include "Board.h"
#include "ADC0808.h"
#include "Timer1.h"

/* 引脚定义见 Board.h：
   ADC_DATA  -> P1（OUT8~OUT1 接 P1.0~P1.7，直接读，不需要翻转）
   ADC_START -> P2.5（START 和 ALE 接在一起）
   ADC_EOC   -> P2.6
   ADC_OE    -> P2.7
   ADC_CLK   -> P2.4（由 Timer1 中断翻转，10kHz）
   ADD A/B/C 接地，固定选择 IN0 通道 */

/* EOC 超时：Timer1 节拍 50us
   第一个等待：START 后 EOC 应在 1ms 内变低
   第二个等待：转换时间约 6.3ms，留到 10ms */
#define ADC_EOC_LOW_TIMEOUT   20U    /* 20 × 50us = 1ms */
#define ADC_EOC_HIGH_TIMEOUT  200U   /* 200 × 50us = 10ms */

static unsigned char ADC0808_WaitEOC(unsigned char level, unsigned char timeout_ticks)
{
    unsigned char start = Timer1_GetTicks();

    while (ADC_EOC == level)
    {
        if ((unsigned char)(Timer1_GetTicks() - start) >= timeout_ticks)
        {
            return 0;       /* 超时 */
        }
    }

    return 1;
}

void ADC0808_Init(void)
{
    ADC_START = 0;
    ADC_OE    = 0;
    ADC_DATA  = 0xFF;       /* P1 作为输入口 */
}

unsigned int ADC0808_Read(void)
{
    unsigned char dat;

    ADC_OE    = 0;
    ADC_START = 0;
    ADC_START = 1;          /* 上升沿锁存地址并启动转换 */

    /* START 保持 2 个 Timer1 节拍（约 50~100us） */
    Timer1_DelayTicks(2);

    ADC_START = 0;

    /* 等待 EOC 变低：表示转换开始 */
    if (!ADC0808_WaitEOC(1, ADC_EOC_LOW_TIMEOUT))
    {
        ADC_OE = 0;
        return 0xFFFFU;
    }

    /* 等待 EOC 变高：表示转换完成 */
    if (!ADC0808_WaitEOC(0, ADC_EOC_HIGH_TIMEOUT))
    {
        ADC_OE = 0;
        return 0xFFFFU;
    }

    /* EOC 变高后再等 2 个 Timer1 节拍，让 ADC 内部数据稳定 */
    Timer1_DelayTicks(2);

    ADC_OE = 1;             /* 打开输出允许 */

    /* OE 打开后等 2 个 Timer1 节拍，再读 P1 */
    Timer1_DelayTicks(2);

    dat = ADC_DATA;

    ADC_OE = 0;

    return (unsigned int)dat;
}
