#ifndef __I2C_H__
#define __I2C_H__

// I2C引脚：SCL接P2.0，SDA接P2.1（CT107D板载PCF8591）
#define I2C_SCL P20
#define I2C_SDA P21

void I2C_Start(void);
void I2C_Stop(void);
void I2C_SendByte(unsigned char Byte);
unsigned char I2C_ReceiveByte(void);
void I2C_SendAck(unsigned char AckBit);
unsigned char I2C_ReceiveAck(void);
#endif
