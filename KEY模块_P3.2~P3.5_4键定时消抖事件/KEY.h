#ifndef __KEY_H__
#define __KEY_H__

/* 按键引脚（REGX51.H 的下划线命名），均为低电平=按下 */
#define KEY1 P3_2    /* K1（P3.2/INT0，可同时作计数输入） */
#define KEY2 P3_3    /* K2（P3.3/INT1，可同时作计数输入） */
#define KEY3 P3_4    /* K3 */
#define KEY4 P3_5    /* K4 */

#define KEY_NUM 4    /* 实际键数 1~4：只用前 KEY_NUM 个键 */

/* 事件读取函数（Key_GetDown/GetLong/GetUp）返回的键号 */
#define KEY_K1 1
#define KEY_K2 2
#define KEY_K3 3
#define KEY_K4 4

#define KEY_DEBOUNCE_MS 10     /* 电平需稳定该毫秒数才被确认（消抖） */
#define KEY_LONG_MS     1000   /* 按住超过该毫秒数触发一次长按 */

/* 按键扫描：每轮主循环调用一次。
 * elapsed_ms = 距上次调用经过的毫秒数（直接传 Timer0_TakeTick() 的返回值）。
 * 内部完成消抖、按下/释放沿检测和长按计时。 */
void Key_Scan(unsigned int elapsed_ms);

/* 事件读取：返回键号（KEY_K1~KEY_K4），无事件返回 0；读到的键号对应的事件同时被清除。
 * 三个事件相互独立：短按 = GetDown + GetUp 各一次；
 * 长按 = GetDown + GetLong + GetUp 各一次。
 * 用不到的事件不读也没关系，事件不会堆积出错。 */
unsigned char Key_GetDown(void);   /* 新按下（相当于按键电平下降沿） */
unsigned char Key_GetLong(void);   /* 长按到时（每次按住只报一次） */
unsigned char Key_GetUp(void);     /* 新释放（相当于按键电平上升沿） */

#endif
