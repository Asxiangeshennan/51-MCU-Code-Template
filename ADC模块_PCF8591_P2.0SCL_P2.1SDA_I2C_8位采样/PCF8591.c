#include <STC15F2K60S2.H>
#include "I2C.h"
#include "PCF8591.h"

static unsigned char PCF8591_Error = 0; // 0=本次通信正常，1=本次通信有无应答(NACK)

// 读取最近一次ADC通信是否出错：0=正常，1=无应答
unsigned char PCF8591_GetError(void){
	return PCF8591_Error;
}

// 读取PCF8591指定通道的ADC值（0~255）
// select：通道号0~3。CT107D板：1=光敏电阻，3=电位器Rb2
unsigned char PCF8591_Adc(unsigned char select){
	unsigned char dat;
	PCF8591_Error = 0;
	// 1) 写器件地址 + 控制字节，选择ADC通道
	I2C_Start();
	I2C_SendByte(PCF8591_ADDR_WRITE); // 写地址：1001 000 0（A2~A0接地）
	if(I2C_ReceiveAck() != 0){       // 0=从机应答(ACK)，1=无应答(NACK)
		PCF8591_Error = 1;
		I2C_Stop();
		return 0;
	}
	I2C_SendByte(select & PCF8591_CTRL_MASK); // 控制字节：D5D4=00四路单端，D6=0禁止DAC，D1D0=通道号
	if(I2C_ReceiveAck() != 0){
		PCF8591_Error = 1;
		I2C_Stop();
		return 0;
	}
	// 2) 空读一次：读回的是上一次转换的旧结果，直接丢弃；本次读周期会启动所选通道的新转换
	I2C_Start();
	I2C_SendByte(PCF8591_ADDR_READ);  // 读地址：1001 000 1
	if(I2C_ReceiveAck() != 0){
		PCF8591_Error = 1;
		I2C_Stop();
		return 0;
	}
	I2C_ReceiveByte();               // 空读，丢弃旧值
	I2C_SendAck(1);                  // 主机发非应答(NACK)，结束本次读
	I2C_Stop();
	// 3) 再读一次：拿到刚刚转换完成的新结果
	I2C_Start();
	I2C_SendByte(PCF8591_ADDR_READ);
	if(I2C_ReceiveAck() != 0){
		PCF8591_Error = 1;
		I2C_Stop();
		return 0;
	}
	dat = I2C_ReceiveByte();         // 新转换结果
	I2C_SendAck(1);                  // 主机发非应答(NACK)，结束读取
	I2C_Stop();
	return dat;
}