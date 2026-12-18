//
// Created by 15594 on 2026/12/12.
//
#include "../inc/app_avoid.h"
#include "../inc/app_motor.h"
#include "../inc/app_align.h"             // Vision_Wait
#include "../inc/app_mileage.h"           // Car_GoDistance
#include "../../bsp/inc/bsp_vision.h"     // VISIONFRAME, Vision_GetLatest
#include "../../bsp/inc/bsp_motor.h"      // Motor_SetSpeed, Motor_StopAll
#include "../../bsp/inc/bsp_line_tracking.h"  // Read_Tracking
#include "../../Core/Inc/main.h"

#define AVOID_NEAR_CM    40     // 方块进到这个距离内才开始绕
#define AVOID_STRAFE_MS  500    // 横移让开的时间（要实测调）
#define AVOID_FWD_MM     300    // 越过方块往前走多远
#define AVOID_STRAFE_V   60     // 横移速度

// 绕完一个方块返回 1
uint8_t Task_AvoidA(void)
{
    VISIONFRAME *f;
    int8_t side;

    // 1. 等看到方块，而且要近到可以开始绕
    if (Vision_Wait(0x04, 0xFF, 5000) == 0) {
        return 0;
    }

    f = Vision_GetLatest();
    if (f == 0 || f->type != 0x04 || f->d0 > AVOID_NEAR_CM) {
        return 0;                       // 还没走近，下次再来
    }

    // 2. 红色(1) 从左绕，黄色(2) 从右绕
    if (f->d2 == 1)      side = -1;     // 红 -> 往左让
    else if (f->d2 == 2) side = 1;      // 黄 -> 往右让
    else                 return 0;

    Car_Stop();
    HAL_Delay(200);

    // 3. 横移让开
    Avoid_Strafe((int16_t)(side * AVOID_STRAFE_V));
    HAL_Delay(AVOID_STRAFE_MS);
    Avoid_Stop();
    HAL_Delay(200);

    // 4. 直行越过方块
    Car_GoDistance(AVOID_FWD_MM, 45);

    // 5. 横移回线（用五路探头找线，比定时靠得住）
    Avoid_StrafeToLine((int8_t)(-side), 3000);

    return 1;
}

// 横移：v > 0 向右
void Avoid_Strafe(int16_t v)
{
    Motor_SetSpeed(MOTOR_LF, (int16_t)(-v));
    Motor_SetSpeed(MOTOR_RF, v);
    Motor_SetSpeed(MOTOR_LB, v);
    Motor_SetSpeed(MOTOR_RB, (int16_t)(-v));
}

void Avoid_Stop(void)
{
    Motor_StopAll();
}

// 横移找线：往 dir 方向慢慢挪，直到中间探头压线
void Avoid_StrafeToLine(int8_t dir, uint16_t timeout_ms)
{
    uint32_t t0 = HAL_GetTick();

    while (HAL_GetTick() - t0 < timeout_ms) {
        if ((Read_Tracking() & 0b00100) != 0) {     // 中间压线了
            Motor_StopAll();
            return;
        }
        Avoid_Strafe((int16_t)(dir * 40));
        HAL_Delay(40);
        Motor_StopAll();
        HAL_Delay(20);
    }

    Motor_StopAll();
}
