#ifndef __COUNTER_H__
#define __COUNTER_H__

/* 依赖：KEY.h（KEY1/KEY2 计数引脚、KEY_DEBOUNCE_MS）、Seg.h（SEG_DIGITS，3位=999） */

#define COUNTER_G1 1    /* 组1：K1(INT0)计数，显示在右边3只数码管 */
#define COUNTER_G2 2    /* 组2：K2(INT1)计数，显示在左边3只数码管 */

/* 初始化：两组清零，并把 INT0/INT1 配成下降沿触发、开中断 */
void Counter_Init(void);

/* 组清零：group 取 COUNTER_G1 或 COUNTER_G2 */
void Counter_Clear(unsigned char group);

/* 计数通道扫描（定时器消抖的另一半）：每轮主循环调用一次，
 * elapsed_ms 传 Timer0_TakeTick() 的返回值。
 * 与中断服务配合：中断只响应复臂后的第一个下降沿，
 * 本函数确认引脚稳定释放 KEY_DEBOUNCE_MS 后才复臂，
 * 保证一次按压（含抖动）只计一次。 */
void Counter_Scan(unsigned int elapsed_ms);

/* 原子读取两组计数值的快照（内部短暂关中断，防止拷贝过程中
 * 被计数中断改写产生"撕裂"数据）。
 * out1/out2 由调用方提供缓冲区，均为 [0]=个位，长度 SEG_DIGITS。 */
void Counter_Get(unsigned char data *out1, unsigned char data *out2);

#endif
