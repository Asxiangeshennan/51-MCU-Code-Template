#include <STC15F2K60S2.H>
#include "intrins.h"
#include "OneWire.h"
static void Delay500us()		//@11.0592MHz
{
	unsigned char i, j;
	_nop_();
	_nop_();
	i = 6;
	j = 93;
	do
	{
		while (--j);
	} while (--i);
}
static void Delay70us()		//@11.0592MHz
{
	unsigned char i, j;

	_nop_();
	_nop_();
	i = 1;
	j = 189;
	do
	{
		while (--j);
	} while (--i);
}
static void Delay10us()		//@11.0592MHz
{
	unsigned char i;

	_nop_();
	i = 25;
	while (--i);
}
static void Delay50us()		//@11.0592MHz
{
	unsigned char i, j;

	_nop_();
	i = 1;
	j = 134;
	do
	{
		while (--j);
	} while (--i);
}
static void Delay5us()		//@11.0592MHz
{
	unsigned char i;

	_nop_();
	i = 11;
	while (--i);
}
unsigned char OneWire_Init(void){
	unsigned char AckBit;
	ONEWIRE_DQ=1;
	ONEWIRE_DQ=0;
	Delay500us();	
	ONEWIRE_DQ=1;
	Delay70us();
	AckBit=ONEWIRE_DQ;
	Delay500us();	
	return AckBit;
}
void OneWire_SendBit(unsigned char Bit){
	ONEWIRE_DQ=0;
	Delay10us();
	ONEWIRE_DQ=Bit;
	Delay50us();
	ONEWIRE_DQ=1;
}
unsigned char OneWire_ReceiveBit(void){
	unsigned char Bit;
	ONEWIRE_DQ=0;
	Delay5us();
	ONEWIRE_DQ=1;
	Delay5us();
	Bit=ONEWIRE_DQ;
	Delay50us();
	return Bit;
}
void OneWire_SendByte(unsigned char Byte){
	unsigned char i;
	for(i=0;i<8;i++){
	OneWire_SendBit(Byte&(0x01<<i));
	}
}
unsigned char OneWire_ReceiveByte(void){
	unsigned char i;
	unsigned char Byte=0x00;
	for(i=0;i<8;i++){
	if(OneWire_ReceiveBit()){
		Byte|=(0x01<<i);
	}
	}
	return Byte;
}