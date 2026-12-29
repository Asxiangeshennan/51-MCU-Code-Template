#ifndef __PCF8591_H__
#define __PCF8591_H__
#define PCF8591_CH_LIGHT 1   // 光敏电阻：通道1
#define PCF8591_CH_RB2   3   // 电位器Rb2：通道3
unsigned char PCF8591_GetError(void); // 0=最近一次通信正常，1=无应答
unsigned char PCF8591_Adc(unsigned char select);
#endif
