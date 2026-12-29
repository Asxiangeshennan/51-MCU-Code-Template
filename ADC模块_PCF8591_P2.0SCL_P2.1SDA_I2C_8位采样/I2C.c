#include <STC15F2K60S2.H>
#include <intrins.h>
#include "I2C.h"

#define I2C_DELAY_TIME 10   // 约几微秒，保证SCL频率在PCF8591的100kHz以内

// 简单延时，满足I2C时序要求
static void I2C_Delay(unsigned char t){
	while(t--) _nop_();
}
void I2C_Start(void){
	I2C_SDA=1;
	I2C_SCL=1;
	I2C_Delay(I2C_DELAY_TIME);
	I2C_SDA=0;
	I2C_Delay(I2C_DELAY_TIME);
	I2C_SCL=0;
	I2C_Delay(I2C_DELAY_TIME);
}
void I2C_Stop(void){
	I2C_SDA=0;
	I2C_Delay(I2C_DELAY_TIME);
	I2C_SCL=1;
	I2C_Delay(I2C_DELAY_TIME);
	I2C_SDA=1;
	I2C_Delay(I2C_DELAY_TIME);
}
void I2C_SendByte(unsigned char Byte){
	unsigned char i;
	for(i=0;i<8;i++){
		I2C_SDA=Byte&(0x80>>i);
		I2C_Delay(I2C_DELAY_TIME);
		I2C_SCL=1;
		I2C_Delay(I2C_DELAY_TIME);
		I2C_SCL=0;
		I2C_Delay(I2C_DELAY_TIME);
	}
}
unsigned char I2C_ReceiveByte(void){
	unsigned char Byte=0x00;
	unsigned char i;
	I2C_SDA=1;
	for(i=0;i<8;i++){
		I2C_SCL=1;
		I2C_Delay(I2C_DELAY_TIME);
		if(I2C_SDA){
			Byte|=(0x80>>i);
		}
		I2C_SCL=0;
		I2C_Delay(I2C_DELAY_TIME);
	}
	return Byte;
}
void I2C_SendAck(unsigned char AckBit){
	I2C_SDA=AckBit;
	I2C_Delay(I2C_DELAY_TIME);
	I2C_SCL=1;
	I2C_Delay(I2C_DELAY_TIME);
	I2C_SCL=0;
	I2C_Delay(I2C_DELAY_TIME);
}
unsigned char I2C_ReceiveAck(void){
	unsigned char AckBit;
	I2C_SDA=1;
	I2C_Delay(I2C_DELAY_TIME);
	I2C_SCL=1;
	I2C_Delay(I2C_DELAY_TIME);
	AckBit=I2C_SDA;
	I2C_SCL=0;
	I2C_Delay(I2C_DELAY_TIME);
	return AckBit;
}
