//
// Created by 15594 on 2026/12/13.
//
#include "../inc/app_race.h"
#include "../inc/app_motor.h"            // Car_Stop
#include "../inc/app_grab.h"             // Task_GrabB
#include "../inc/app_place.h"           // Task_PlaceC
#include "../inc/app_line_tracking.h"    // Track_line
#include "../../bsp/inc/bsp_encoder.h"   // MotorSpeed_UpdateAll
#include "../../bsp/inc/bsp_vision.h"    // Vision_GetLatest, orderReady
#include "../../Core/Inc/main.h"         // HAL_Delay

/* 是否必须扫码才启动（1 = 比赛用；0 = 上电就跑，调试用） */
#define RACE_NEED_QR   1

/* 失败几次就放弃这一段 */
#define RACE_MAX_FAIL  2

/* 流程状态 */
#define RACE_QR        0    // 等扫码
#define RACE_TRACK_B   1    // 循迹，找 B 区物料
#define RACE_GRAB      2    // 对位 + 转盘 + 抓
#define RACE_TRACK_C   3    // 循迹，找 C 区圆环
#define RACE_PLACE     4    // 对位 + 转盘 + 放
#define RACE_DONE      5    // 结束

static uint8_t s_state = RACE_QR;
static uint8_t s_fail  = 0;

void Race_Reset(void)
{
    s_state = RACE_QR;
    s_fail  = 0;
    Car_Stop();
}

void Race_Run(void)
{
    VISIONFRAME *f = Vision_GetLatest();

    switch (s_state) {
    case RACE_QR:
        Car_Stop();                                 // 原地等二维码
        if (RACE_NEED_QR == 0 || orderReady) {
            s_state = RACE_TRACK_B;
        }
        break;

    case RACE_TRACK_B:
        if (f != 0 && f->type == 0x02) {            // 看到物料：停车准备抓
            Car_Stop();
            HAL_Delay(200);
            s_state = RACE_GRAB;
        } else {
            MotorSpeed_UpdateAll();
            Track_line();
        }
        break;

    case RACE_GRAB:
        if (Task_GrabB() == 1) {                    // 三个都抓完
            s_state = RACE_TRACK_C;
            s_fail  = 0;
        } else if (++s_fail >= RACE_MAX_FAIL) {     // 失败太多次，放弃剩下的
            s_state = RACE_TRACK_C;
            s_fail  = 0;
        }
        break;

    case RACE_TRACK_C:
        if (f != 0 && f->type == 0x03) {            // 看到圆环：停车准备放
            Car_Stop();
            HAL_Delay(200);
            s_state = RACE_PLACE;
        } else {
            MotorSpeed_UpdateAll();
            Track_line();
        }
        break;

    case RACE_PLACE:
        if (Task_PlaceC() == 1) {                   // 三个都放完
            s_state = RACE_DONE;
            s_fail  = 0;
        } else if (++s_fail >= RACE_MAX_FAIL) {
            s_state = RACE_DONE;
            s_fail  = 0;
        }
        break;

    case RACE_DONE:
    default:
        MotorSpeed_UpdateAll();                     // 放完了，继续循迹跑
        Track_line();
        break;
    }
}
