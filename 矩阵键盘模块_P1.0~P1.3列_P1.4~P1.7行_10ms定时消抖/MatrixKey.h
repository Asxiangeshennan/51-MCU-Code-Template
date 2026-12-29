#ifndef __MATRIXKEY_H__
#define __MATRIXKEY_H__

/* MatrixKey.c 矩阵键盘扫描模块
 * 电路连接（图1）：行线 ROW1~ROW4 = P1.4~P1.7，列线 COL1~COL4 = P1.0~P1.3
 * 键号编排：从左上角起 1~16 依次对应 K0、K1、…、KF
 *          即 键号 = 行序号×4 + 列序号 + 1
 * 多键同按：取先扫描到的键（编号最小者），结果确定
 * 消抖：不调用延时函数，用 Timer1 的 1ms 节拍做 10ms 稳定判定（非阻塞），
 *       抖动期间对外保持上一个确认值，判稳时长由 DEBOUNCE_MS 修改
 * 接口：对外只暴露 MatrixKeyState，底层单次扫描为模块私有（static）
 * 依赖：须先调用 Timer1_Init() 启动节拍，主循环持续轮询本接口 */

unsigned char MatrixKeyState(void);  /* 非阻塞消抖：返回最后一次确认的键号 */

#endif
