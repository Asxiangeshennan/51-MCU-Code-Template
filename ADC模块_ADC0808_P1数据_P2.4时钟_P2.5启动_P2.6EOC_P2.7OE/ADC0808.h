#ifndef ADC0808_H
#define ADC0808_H

void ADC0808_Init(void);

/* 启动一次转换并等待完成。
   返回 0~255；返回 0xFFFF 表示等待 EOC 超时。 */
unsigned int ADC0808_Read(void);

#endif
