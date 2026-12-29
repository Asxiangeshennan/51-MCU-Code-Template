#ifndef __ONEWIRE_H__
#define __ONEWIRE_H__

// 单总线数据线DQ：接P1.4（CT107D板载DS18B20）
#define ONEWIRE_DQ P14

unsigned char OneWire_Init(void);
void OneWire_SendBit(unsigned char Bit);
unsigned char OneWire_ReceiveBit(void);
void OneWire_SendByte(unsigned char Byte);
unsigned char OneWire_ReceiveByte(void);
#endif
