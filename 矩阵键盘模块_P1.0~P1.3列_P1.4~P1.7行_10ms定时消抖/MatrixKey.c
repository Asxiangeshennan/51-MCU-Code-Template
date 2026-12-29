#include "MatrixKey.h"
#include <REGX51.H>
#include "Timer1.h"

/* ---------- 硬件映射（图1，低电平=按下） ----------
 * 行线输出：P1.4~P1.7，由 RowPlan 行掩码表逐行拉低
 * 列线读取：P1.0~P1.3（低半字节），该行有键按下时对应列线被拉低
 * 俯视位置：第1行=K0~K3，第2行=K4~K7，第3行=K8~KB，第4行=KC~KF
 *-----------------------------------------------------*/
#define COL_MASK 0x0F     /* 列线 = P1 低半字节 */

/* 行掩码表：扫描第 r 行时写入 P1 的整字节值
 * （本行行线写0拉低、其余行线和列脚均写1，列脚为准双向输入态；
 *   扩展/更换键盘行数只需改此表，扫描逻辑不变） */
static code unsigned char RowPlan[4] = {
    0xEF,    /* P1.4 低：第1行 K0~K3  */
    0xDF,    /* P1.5 低：第2行 K4~K7  */
    0xBF,    /* P1.6 低：第3行 K8~KB  */
    0x7F     /* P1.7 低：第4行 KC~KF  */
};

static unsigned char MatrixKey(void)
/* 底层扫描：0=无按键，1~16=K0~KF；键号=行序×4+列序+1
 * 多键同按时返回先扫到的（编号最小的）键，结果确定 */
{
    unsigned char r, c, pins;

    for (r = 0; r < 4; r++)
    {
        P1   = RowPlan[r];          /* 拉低第 r 行，其余行保持高 */
        pins = P1;                  /* 读回列位（写后隔一条指令，线已稳定） */
        if ((pins & COL_MASK) == COL_MASK)
            continue;               /* 本行列线全高：无键按下，扫下一行 */
        for (c = 0; c < 4; c++)
        {
            if ((pins & (0x01 << c)) == 0)              /* 本列被按键拉低 */
                return (unsigned char)(r * 4 + c + 1);  /* 命中，返回键号 */
        }
    }
    return 0;                       /* 四行皆无按键 */
}

/* ---------- 非阻塞消抖（节拍戳记法，消抖不用延时函数） ----------
 * 原始扫描键号连续稳定 DEBOUNCE_MS 才对外确认一次；
 * 键号一有变化就立刻重新计时，抖动期对外维持上一个确认值，
 * 因此按/松都不产生误触发，主循环任意节奏轮询都不被阻塞。
 *------------------------------------------------------------------*/
#define DEBOUNCE_MS    10                              /* 判稳时长：10ms */
#define DEBOUNCE_TICKS (DEBOUNCE_MS / TIMER_TICK_MS)   /* 折算成节拍数 */

static unsigned char raw_code     = 0;    /* 上轮原始扫描键号 */
static unsigned char stable_code  = 0;    /* 当前对外确认键号 */
static unsigned int  stable_since = 0;    /* 原始键号开始稳定的节拍戳 */

unsigned char MatrixKeyState(void)
{
    unsigned char raw = MatrixKey();
    unsigned int  now = Timer1_GetTick();

    if (raw != raw_code)             /* 键号发生变化 */
    {
        raw_code = raw;
        stable_since = now;          /* 从变化时刻重新计时 */
    }
    else if ((unsigned int)(now - stable_since) >= DEBOUNCE_TICKS)
    {
        stable_code = raw;           /* 稳定已满判稳时长，对外确认 */
    }
    return stable_code;              /* 差值法在节拍回绕时自动正确 */
}
