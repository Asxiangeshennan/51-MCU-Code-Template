#include <REGX51.H>
#include "KEY.h"

/* ---------- 硬件档案 ----------
 * K1~K4 依次接 P3.2~P3.5，另一端接 GND，低电平 = 按下
 * 非阻塞扫描：elapsed_ms 传 Timer0_TakeTick() 的返回值
 * 每个键独立产生 按下/长按/释放 三种事件，事件由读取函数取走
 *-----------------------------------------------------*/

/* 每个键的状态（下标 0~3 对应键 1~4） */
static unsigned char stable[KEY_NUM];      /* 消抖后的稳定电平：1=按下 */
static unsigned int  cand_ms[KEY_NUM];     /* 电平偏离稳定态已持续的时间 */
static unsigned int  hold_ms[KEY_NUM];     /* 按住已持续的时间 */
static unsigned char long_fired[KEY_NUM];  /* 本次按住是否已报过长按 */
static unsigned char ev_down;              /* 待读"按下"事件位图：bit0~3=键1~4 */
static unsigned char ev_long;              /* 待读"长按"事件位图 */
static unsigned char ev_up;                /* 待读"释放"事件位图 */

/* 读全部按键电平：bit n = 键 n+1 当前是否按下 */
static unsigned char ReadAll(void)
{
    unsigned char bits = 0;
    if (KEY1 == 0) bits |= 0x01;
#if KEY_NUM >= 2
    if (KEY2 == 0) bits |= 0x02;
#endif
#if KEY_NUM >= 3
    if (KEY3 == 0) bits |= 0x04;
#endif
#if KEY_NUM >= 4
    if (KEY4 == 0) bits |= 0x08;
#endif
    return bits;
}

/* 取走一个事件：返回最低位的待处理事件对应的键号，并清除该位 */
static unsigned char TakeEvent(unsigned char data *events)
{
    unsigned char i, mask;
    for (i = 0; i < KEY_NUM; i++) {
        mask = (unsigned char)(1 << i);
        if (*events & mask) {
            *events &= (unsigned char)~mask;
            return (unsigned char)(i + 1);
        }
    }
    return 0;
}

/* 按键扫描：消抖 + 边沿检测 + 长按计时，每轮主循环调用一次 */
void Key_Scan(unsigned int elapsed_ms)
{
    unsigned char bits = ReadAll();
    unsigned char i, mask, level;

    for (i = 0; i < KEY_NUM; i++) {
        mask  = (unsigned char)(1 << i);
        level = (bits & mask) ? 1 : 0;

        if (level != stable[i]) {
            /* 电平与稳定态不同：持续 KEY_DEBOUNCE_MS 才确认（消抖） */
            cand_ms[i] += elapsed_ms;
            if (cand_ms[i] >= KEY_DEBOUNCE_MS) {
                cand_ms[i] = 0;
                stable[i]  = level;
                if (level) {              /* 确认按下（电平下降沿） */
                    hold_ms[i]    = 0;
                    long_fired[i] = 0;
                    ev_down      |= mask;
                } else {                  /* 确认释放（电平上升沿） */
                    ev_up |= mask;
                }
            }
        } else {
            cand_ms[i] = 0;
        }

        if (stable[i]) {
            if (hold_ms[i] < KEY_LONG_MS) hold_ms[i] += elapsed_ms;  /* 封顶防溢出 */
            if (hold_ms[i] >= KEY_LONG_MS && !long_fired[i]) {
                long_fired[i] = 1;
                ev_long |= mask;
            }
        } else {
            hold_ms[i] = 0;
        }
    }
}

unsigned char Key_GetDown(void) { return TakeEvent(&ev_down); }
unsigned char Key_GetLong(void) { return TakeEvent(&ev_long); }
unsigned char Key_GetUp(void)   { return TakeEvent(&ev_up);   }
