#include <STC15F2K60S2.H>
#include "OneWire.h"
#include "DS18B20.h"
void DS18B20_Convert(void){
	OneWire_Init();
	OneWire_SendByte(DS18B20_CMD_SKIP_ROM);
	OneWire_SendByte(DS18B20_CMD_CONVERT_T);
}
float DS18B20_Read(void){
	unsigned char TLSB,TMSB;
	int temp;
	float T;
	OneWire_Init();
	OneWire_SendByte(DS18B20_CMD_SKIP_ROM);
	OneWire_SendByte(DS18B20_CMD_READ_SCRATCHPAD);
	TLSB=OneWire_ReceiveByte();
	TMSB=OneWire_ReceiveByte();
	temp=(TMSB<<8)|TLSB;
	T=temp/16.0;
	return T;
}