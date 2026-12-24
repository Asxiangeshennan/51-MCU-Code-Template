#ifndef __UART_H__
#define __UART_H__

/* 串口驱动：方式1（8位UART），9600bps @ 11.0592MHz
 * 接收：中断收进 RxData，主循环用 UART_RxReady 查询
 * 发送：UART_SendByte 等待 TxBusy 清零（约 1ms/字节 @9600bps）
 */
void UART_Init(void);

/* 发送一个字节（阻塞到发送完成，不要在中断里调用） */
void UART_SendByte(unsigned char dat);

/* 是否收到新字节：1 = 有，0 = 没有 */
unsigned char UART_RxReady(void);

/* 取出收到的字节（调用前先判断 UART_RxReady） */
unsigned char UART_GetByte(void);

#endif
