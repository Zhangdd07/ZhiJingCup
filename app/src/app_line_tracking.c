#include "../inc/app_line_tracking.h"
#include "../inc/app_motor.h"
#include "../../Core/Inc/main.h"

#define TRACK_SPEED    45     // 循迹基础速度（%）
#define TRACK_TURN     35     // 修正时左右轮的差速（%）
#define LOST_STOP_MS   3000    // 全白超过这么久就停车

static uint32_t lostTick = 0;   // 开始丢线的时刻，0 表示没丢线

void Track_line(void)
{
    uint8_t val = Read_Tracking();

    // ---------- 全白：丢线 ----------
    if (val == 0b11111) {
        if (lostTick == 0) lostTick = HAL_GetTick();

        if (HAL_GetTick() - lostTick > LOST_STOP_MS) {
            Car_Stop();                        // 真丢了，停车
        } else {
            Car_SetDiffSpeed(TRACK_SPEED, 0);  // 先往前走，等它重新压到线
        }
        return;
    }

    lostTick = 0;                              // 重新看到线，清掉丢线计时

    // ---------- 正常循迹 ----------
    if (val == 0b11011) {
        Car_SetDiffSpeed(TRACK_SPEED, 0);              // 正中 -> 直行
    }
    else if (val == 0b11001 || val == 0b11101 || val == 0b11110 || val == 0b11000) {
        Car_SetDiffSpeed(TRACK_SPEED, -TRACK_TURN);    // 线偏左 -> 往左修
    }
    else if (val == 0b10011 || val == 0b10111 || val == 0b01111) {
        Car_SetDiffSpeed(TRACK_SPEED, TRACK_TURN);     // 线偏右 -> 往右修
    }
    else {
        Car_SetDiffSpeed(TRACK_SPEED, 0);              // 其它组合先直行
    }
}