#include <STC15F2K60S2.H>
#include <intrins.h>
#include "I2C.h"

#define I2C_DELAY_TIME 10   // 约几微秒，保证SCL频率在PCF8591的100kHz以内

// 简单延时，满足I2C时序要求
static void I2C_Delay(unsigned char t){
	while(t--) _nop_();
}
void I2C_Start(void){
	P21=1;
	P20=1;
	I2C_Delay(I2C_DELAY_TIME);
	P21=0;
	I2C_Delay(I2C_DELAY_TIME);
	P20=0;
	I2C_Delay(I2C_DELAY_TIME);
}
void I2C_Stop(void){
	P21=0;
	I2C_Delay(I2C_DELAY_TIME);
	P20=1;
	I2C_Delay(I2C_DELAY_TIME);
	P21=1;
	I2C_Delay(I2C_DELAY_TIME);
}
void I2C_SendByte(unsigned char Byte){
	unsigned char i;
	for(i=0;i<8;i++){
		P21=Byte&(0x80>>i);
		I2C_Delay(I2C_DELAY_TIME);
		P20=1;
		I2C_Delay(I2C_DELAY_TIME);
		P20=0;
		I2C_Delay(I2C_DELAY_TIME);
	}
}
unsigned char I2C_ReceiveByte(void){
	unsigned char Byte=0x00;
	unsigned char i;
	P21=1;
	for(i=0;i<8;i++){
		P20=1;
		I2C_Delay(I2C_DELAY_TIME);
		if(P21){
			Byte|=(0x80>>i);
		}
		P20=0;
		I2C_Delay(I2C_DELAY_TIME);
	}
	return Byte;
}
void I2C_SendAck(unsigned char AckBit){
	P21=AckBit;
	I2C_Delay(I2C_DELAY_TIME);
	P20=1;
	I2C_Delay(I2C_DELAY_TIME);
	P20=0;
	I2C_Delay(I2C_DELAY_TIME);
}
unsigned char I2C_ReceiveAck(void){
	unsigned char AckBit;
	P21=1;
	I2C_Delay(I2C_DELAY_TIME);
	P20=1;
	I2C_Delay(I2C_DELAY_TIME);
	AckBit=P21;
	P20=0;
	I2C_Delay(I2C_DELAY_TIME);
	return AckBit;
}
