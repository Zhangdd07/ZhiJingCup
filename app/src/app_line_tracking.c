#include "../inc/app_line_tracking.h"
#include "../inc/app_motor.h"
#include "../../Core/Inc/main.h"

#define TRACK_SPEED    60     // 循迹基础速度（%）
#define TRACK_TURN     35     // 修正时左右轮的差速（%）
#define SEARCH_SPEED   45     // 丢线后找线的速度（%）
#define LOST_STOP_MS   2000   // 全白超过这么久就停车

#define CROSS_MS       200    // 到直角后先直行这么久再转
#define TURN_POWER     60     // 原地旋转的差速（%）
#define TURN_MAX_MS    2500   // 最多转这么久

static uint32_t lostTick    = 0;   // 开始丢线的时刻，0 表示没丢线
static uint8_t  turning     = 0;   // 1 = 正在过直角
static uint32_t turnTick    = 0;   // 开始过直角的时刻
static uint32_t turnEndTick = 0;   // 上一次直角结束的时刻
static int8_t   turnDir     = 1;   // 转弯方向：+1 右，-1 左

void Track_line(void)
{
    uint8_t val = Read_Tracking();     // 1 = 压黑线

    // ---------- 正在过直角 ----------
    if (turning == 1) {
        if (HAL_GetTick() - turnTick < CROSS_MS) {
            Car_SetDiffSpeed(TRACK_SPEED, 0);              // 先直行越过拐角
            return;
        }
        if ((val & 0b00100) != 0 && val != 0b11111) {      // 中间看到线 -> 转准了
            turning = 0;
            turnEndTick = HAL_GetTick();
        }
        else if (HAL_GetTick() - turnTick > CROSS_MS + TURN_MAX_MS) {
            turning = 0;
            turnEndTick = HAL_GetTick();
            Car_Stop();                                    // 转太久，停车
            return;
        }
        else {
            Car_SetDiffSpeed(0, turnDir * TURN_POWER);     // 原地转
            return;
        }
    }

    // ---------- 直角：一侧三路全黑 ----------
    if (HAL_GetTick() - turnEndTick > 300) {               // 刚转完 300ms 内不重复触发
        if ((val & 0b00111) == 0b00111) {                  // 左边三路黑 -> 左转
            turning  = 1;
            turnTick = HAL_GetTick();
            turnDir  = -1;
            Car_SetDiffSpeed(TRACK_SPEED, 0);
            return;
        }
        if ((val & 0b11100) == 0b11100) {                  // 右边三路黑 -> 右转
            turning  = 1;
            turnTick = HAL_GetTick();
            turnDir  = 1;
            Car_SetDiffSpeed(TRACK_SPEED, 0);
            return;
        }
    }

    // ---------- 全白：丢线 ----------
    if (val == 0b00000) {
        if (lostTick == 0) lostTick = HAL_GetTick();

        if (HAL_GetTick() - lostTick > LOST_STOP_MS) {
            Car_Stop();                                // 找不回来了，停
        } else {
            Car_SetDiffSpeed(SEARCH_SPEED, 0);         // 低速往前爬，找线
        }
        return;
    }

    lostTick = 0;                              // 重新看到线，清掉丢线计时

    // ---------- 正常循迹 ----------
    if (val == 0b00100) {
        Car_SetDiffSpeed(TRACK_SPEED, 0);              // 正中 -> 直行
    }
    else if (val == 0b00110 || val == 0b00010 || val == 0b00001) {
        Car_SetDiffSpeed(TRACK_SPEED, -TRACK_TURN);    // 线偏左 -> 往左修
    }
    else if (val == 0b01100 || val == 0b01000 || val == 0b10000) {
        Car_SetDiffSpeed(TRACK_SPEED, TRACK_TURN);     // 线偏右 -> 往右修
    }
    else {
        Car_SetDiffSpeed(TRACK_SPEED, 0);              // 其它组合先直行
    }
}
