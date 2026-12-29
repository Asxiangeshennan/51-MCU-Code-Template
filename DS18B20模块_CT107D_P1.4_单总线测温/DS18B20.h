#ifndef __DS18B20_H__
#define __DS18B20_H__

// DS18B20单总线命令
#define DS18B20_CMD_SKIP_ROM       0xCC
#define DS18B20_CMD_CONVERT_T      0x44
#define DS18B20_CMD_READ_SCRATCHPAD 0xBE

void DS18B20_Convert(void);
float DS18B20_Read(void);
#endif
