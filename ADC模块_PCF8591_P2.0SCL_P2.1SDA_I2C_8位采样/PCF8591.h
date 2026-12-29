#ifndef __PCF8591_H__
#define __PCF8591_H__

// PCF8591地址：A2~A0接地，写地址0x90，读地址0x91
#define PCF8591_ADDR_WRITE 0x90
#define PCF8591_ADDR_READ  0x91
#define PCF8591_CTRL_MASK  0x03  // 控制字节D1D0：通道号

#define PCF8591_CH_LIGHT 1   // 光敏电阻：通道1
#define PCF8591_CH_RB2   3   // 电位器Rb2：通道3
unsigned char PCF8591_GetError(void); // 0=最近一次通信正常，1=无应答
unsigned char PCF8591_Adc(unsigned char select);
#endif
