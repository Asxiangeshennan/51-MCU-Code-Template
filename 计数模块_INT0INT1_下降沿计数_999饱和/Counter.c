#include <REGX51.H>
#include "Counter.h"
#include "KEY.h"        /* KEY1/KEY2 引脚映射、KEY_DEBOUNCE_MS 消抖时长 */
#include "Seg.h"        /* SEG_DIGITS：计数器宽度 = 每组数码管位数 */

/* ---------- 硬件档案 ----------
 * 计数输入：K1 -> P3.2/INT0，K2 -> P3.3/INT1，下降沿触发
 * 清零：由应用层把 K3/K4 的“新按下”映射到 Counter_Clear()
 * 消抖：ISR 计一次后立即锁定；主循环确认引脚释放稳定
 *       KEY_DEBOUNCE_MS 后由 Counter_Scan 复臂
 * 计数：BCD 逐位进位，满 999 饱和；Counter_Get 关中断取原子快照
 * 依赖：KEY.h（KEY1/KEY2、KEY_DEBOUNCE_MS）、Seg.h（SEG_DIGITS）
 *-----------------------------------------------------*/

/* 两组计数的BCD状态：[0][]=组1，[1][]=组2；[*][0]=个位 */
static unsigned char data bcd[2][SEG_DIGITS];

/* 定时器消抖状态：
 * armed   —— 复臂标志：1=允许响应下一个下降沿并计数；计数一次立即清0
 *            进入锁定，锁定期间（含机械抖动串）的所有边沿一律忽略。
 * high_ms —— 引脚已持续为高（释放）的时间，稳定超过 KEY_DEBOUNCE_MS
 *            后由 Counter_Scan 复臂。 */
static volatile unsigned char armed[2];
static unsigned int  high_ms[2];

/* BCD加1：逐位进位，计满999后保持999（饱和，不回绕） */
static void Inc(unsigned char data *p)
{
    unsigned char i, carry = 1;
    for (i = 0; i < SEG_DIGITS && carry; i++) {
        if (++p[i] == 10) p[i] = 0; else carry = 0;
    }
    if (carry) for (i = 0; i < SEG_DIGITS; i++) p[i] = 9;
}

static void ClearRow(unsigned char row)
{
    unsigned char i;
    for (i = 0; i < SEG_DIGITS; i++) {
        bcd[row][i] = 0;
    }
}

void Counter_Init(void)
{
    ClearRow(0);
    ClearRow(1);
    armed[0]  = 1;        /* 上电复臂，允许计数 */
    armed[1]  = 1;
    high_ms[0] = 0;
    high_ms[1] = 0;
    IT0 = 1;              /* INT0：下降沿触发（按下K1产生一个计数脉冲） */
    IT1 = 1;              /* INT1：下降沿触发（按下K2产生一个计数脉冲） */
    EX0 = 1;              /* 允许外部中断0 */
    EX1 = 1;              /* 允许外部中断1 */
}

void Counter_Clear(unsigned char group)
{
    if (group == COUNTER_G1) ClearRow(0);
    else                     ClearRow(1);
}

void Counter_Get(unsigned char data *out1, unsigned char data *out2)
{
    unsigned char i;
    bit ea_save = EA;     /* 保存当前中断状态 */
    EA = 0;               /* 原子快照：拷贝期间不允许计数中断改写 */
    for (i = 0; i < SEG_DIGITS; i++) {
        out1[i] = bcd[0][i];
        out2[i] = bcd[1][i];
    }
    EA = ea_save;         /* 恢复原状（而不是无条件重新开中断） */
}

/* 通道 ch 的引脚是否已释放（高电平） */
static unsigned char Released(unsigned char ch)
{
    if (ch == 0) return (KEY1 != 0);      /* K1 -> P3.2 */
    return (KEY2 != 0);                   /* K2 -> P3.3 */
}

/* 计数通道扫描：每轮主循环调用一次，elapsed_ms 传 Timer0_TakeTick() 的返回值。
 * 与中断配合完成"定时器消抖"：
 *   - ISR 只在复臂状态下响应第一个下降沿（计数并立即锁定）；
 *   - 锁定期间的所有边沿（机械抖动串）都被忽略；
 *   - 本函数检测到引脚稳定为高超过 KEY_DEBOUNCE_MS 后才复臂，
 *     因此一次按压（无论抖动多久）只计一次，且必须松开后才能再次计数。 */
void Counter_Scan(unsigned int elapsed_ms)
{
    unsigned char ch;
    for (ch = 0; ch < 2; ch++) {
        if (armed[ch]) continue;                  /* 已复臂，无需处理 */
        if (!Released(ch)) {
            high_ms[ch] = 0;                      /* 仍按住：释放计时清零 */
            continue;
        }
        high_ms[ch] += elapsed_ms;                /* 已松开：累计稳定时长 */
        if (high_ms[ch] >= KEY_DEBOUNCE_MS) {
            high_ms[ch] = 0;
            armed[ch] = 1;                        /* 复臂，准备下一次计数 */
        }
    }
}

/* INT0 外部中断0（P3.2，K1计数1）：复臂状态下的第一个下降沿组1加1并锁定 */
void Int0_Routine(void) interrupt 0
{
    if (armed[0]) {
        Inc(bcd[0]);
        armed[0] = 0;     /* 锁定：等待 Counter_Scan 确认释放稳定后再复臂 */
    }
}

/* INT1 外部中断1（P3.3，K2计数2）：复臂状态下的第一个下降沿组2加1并锁定 */
void Int1_Routine(void) interrupt 2
{
    if (armed[1]) {
        Inc(bcd[1]);
        armed[1] = 0;
    }
}
