#include <REGX51.H>
#include "UART.h"

/* ---------- 硬件档案 ----------
 * 片内 UART，方式1（8位UART，可变波特率），中断号4（向量 0x0023）
 * P3.0 = RXD，P3.1 = TXD；双机通信时两台单片机的 RXD/TXD 交叉连接
 * 11.0592MHz / 12T：T1 方式2 自动重装，SMOD = 0
 * 波特率 = FOSC / (12 * 32 * (256 - TH1))
 * 9600bps -> TH1 = 256 - 11059200/(12*32*9600) = 253 = 0xFD
 * 换晶振只改 FOSC / BAUD 两个宏，重装值由编译期推算
 *-----------------------------------------------------*/

#define FOSC       11059200UL
#define BAUD       9600UL
#define TH1_RELOAD (256UL - (FOSC / 12UL / 32UL / BAUD))

#if (TH1_RELOAD < 1) || (TH1_RELOAD > 255)
#error "TH1_RELOAD out of range: check FOSC / BAUD"
#endif

static volatile unsigned char RxData;    /* 收到的字节 */
static volatile unsigned char RxFlag;    /* 收到新字节标志 */
static volatile unsigned char TxBusy;    /* 正在发送标志 */

void UART_Init(void)
{
    TMOD = (TMOD & 0x0F) | 0x20;   /* T1 方式2（8位自动重装），保留 T0 配置 */
    TH1  = (unsigned char)TH1_RELOAD;
    TL1  = (unsigned char)TH1_RELOAD;
    SCON = 0x50;                   /* 方式1，REN = 1 */
    PCON = 0x00;                   /* SMOD = 0 */

    RxFlag = 0;
    TxBusy = 0;

    TR1 = 1;                       /* 启动 T1 产生波特率 */
    ES  = 1;                       /* 允许串口中断 */
    EA  = 1;                       /* 开总中断（与其他模块重复置1也安全） */
}

/* 发送完成由串口中断清 TxBusy，这里只等标志，不做软件延时 */
void UART_SendByte(unsigned char dat)
{
    TxBusy = 1;
    SBUF   = dat;
    while (TxBusy);
}

unsigned char UART_RxReady(void)
{
    return RxFlag;
}

/* 取数时关一下串口中断，避免取到一半被新字节覆盖 */
unsigned char UART_GetByte(void)
{
    unsigned char dat;

    ES     = 0;
    dat    = RxData;
    RxFlag = 0;
    ES     = 1;

    return dat;
}

/* 串口中断：接收 + 发送完成；RI、TI 都要处理 */
void UART_Routine(void) interrupt 4
{
    if (RI)
    {
        RI     = 0;
        RxData = SBUF;
        RxFlag = 1;
    }

    if (TI)
    {
        TI     = 0;
        TxBusy = 0;
    }
}
